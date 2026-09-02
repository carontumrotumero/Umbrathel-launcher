#include "ContentManager.h"
#include "Paths.h"
#include <QFile>
#include <QDir>

ContentManager::ContentManager(InstanceManager *instances, QObject *parent)
    : QObject(parent), m_instances(instances) {}

QString ContentManager::folderFor(const QString &kind) {
    if (kind == "shader") return "shaderpacks";
    if (kind == "resourcepack") return "resourcepacks";
    return "mods";
}

bool ContentManager::isCompatible(const Instance &inst, const ContentVersion &version, const QString &kind) {
    if (!version.mcVersions.contains(inst.mcVersion)) return false;
    if (kind != "mod") return true; // resourcepacks/shaders no dependen del mod loader
    if (inst.loader == ModLoader::Vanilla) return false; // los mods siempre necesitan un loader
    return version.loaders.contains(modLoaderToString(inst.loader), Qt::CaseInsensitive);
}

void ContentManager::install(const QString &instanceId, const ContentSearchResult &result,
                              const ContentVersion &version, InstallCallback done) {
    Instance *inst = m_instances->find(instanceId);
    if (!inst) {
        done(false, "Instancia no encontrada");
        return;
    }

    for (const auto &c : inst->content) {
        if (c.provider == result.provider && c.projectId == result.projectId) {
            done(true, {}); // ya instalado (comun al resolver dependencias compartidas)
            return;
        }
    }

    const QString destDir = Paths::instanceMinecraftDir(instanceId) + "/" + folderFor(result.kind);
    QDir().mkpath(destDir);
    const QString destPath = destDir + "/" + version.fileName;

    auto onDownloaded = [this, instanceId, result, version, destPath, done](bool ok, const QString &, const QString &err) {
        if (!ok) {
            done(false, err);
            return;
        }
        Instance *inst = m_instances->find(instanceId);
        if (inst) {
            InstalledContent entry;
            entry.provider = result.provider;
            entry.projectId = result.projectId;
            entry.versionId = version.versionId;
            entry.fileName = version.fileName;
            entry.kind = result.kind;
            entry.name = result.name;
            entry.iconUrl = result.iconUrl;
            inst->content.append(entry);
            m_instances->save();
        }
        done(true, {});
    };

    if (result.provider == "curseforge") {
        m_curseforge.download(version.downloadUrl, destPath, onDownloaded);
    } else {
        m_modrinth.download(version.downloadUrl, destPath, onDownloaded);
    }
}

void ContentManager::remove(const QString &instanceId, const InstalledContent &entry) {
    Instance *inst = m_instances->find(instanceId);
    if (!inst) return;

    const QString path = Paths::instanceMinecraftDir(instanceId) + "/" + folderFor(entry.kind) + "/" + entry.fileName;
    QFile::remove(path);

    for (int i = 0; i < inst->content.size(); ++i) {
        if (inst->content[i].versionId == entry.versionId && inst->content[i].fileName == entry.fileName) {
            inst->content.remove(i);
            break;
        }
    }
    m_instances->save();
}

void ContentManager::checkCompatibility(const ContentSearchResult &result, CompatibilityCallback cb) {
    auto onVersions = [this, result, cb](bool ok, const QVector<ContentVersion> &versions, const QString &err) {
        if (!ok) {
            cb(false, {}, err);
            return;
        }
        QVector<CompatibleTarget> targets;
        for (const auto &inst : m_instances->instances()) {
            for (const auto &v : versions) {
                if (isCompatible(inst, v, result.kind)) {
                    targets.append({inst.id, inst.name, v});
                    break; // Modrinth/CurseForge devuelven las mas nuevas primero
                }
            }
        }
        cb(true, targets, {});
    };

    if (result.provider == "curseforge") {
        m_curseforge.getVersions(result.projectId, result.kind, QString(), QString(), onVersions);
    } else {
        m_modrinth.getVersions(result.projectId, result.kind, QString(), QString(), onVersions);
    }
}

void ContentManager::installDependencyChain(const QString &instanceId, const QVector<ContentDependency> &deps,
                                             const QString &provider, int index, InstallCallback done) {
    if (index >= deps.size()) {
        done(true, {});
        return;
    }
    Instance *inst = m_instances->find(instanceId);
    if (!inst) {
        done(false, "Instancia no encontrada");
        return;
    }

    const ContentDependency dep = deps[index];
    for (const auto &c : inst->content) {
        if (c.projectId == dep.projectId) {
            installDependencyChain(instanceId, deps, provider, index + 1, done);
            return;
        }
    }

    auto proceedNext = [this, instanceId, deps, provider, index, done](bool, const QString &) {
        installDependencyChain(instanceId, deps, provider, index + 1, done);
    };

    auto onVersions = [this, instanceId, dep, provider, proceedNext](bool ok, const QVector<ContentVersion> &versions,
                                                                       const QString &err) {
        if (!ok || versions.isEmpty()) {
            proceedNext(false, err); // dependencia no resoluble: seguimos con el resto igual
            return;
        }
        Instance *inst2 = m_instances->find(instanceId);
        if (!inst2) {
            proceedNext(false, "Instancia no encontrada");
            return;
        }
        ContentVersion chosen = versions.first();
        for (const auto &v : versions) {
            if (isCompatible(*inst2, v, "mod")) {
                chosen = v;
                break;
            }
        }
        ContentSearchResult synth;
        synth.provider = provider;
        synth.projectId = dep.projectId;
        synth.slug = dep.projectId;
        synth.name = dep.projectId;
        synth.kind = "mod";
        install(instanceId, synth, chosen, proceedNext);
    };

    const QString loaderStr = modLoaderToString(inst->loader);
    if (provider == "curseforge") {
        m_curseforge.getVersions(dep.projectId, "mod", inst->mcVersion, loaderStr, onVersions);
    } else {
        m_modrinth.getVersions(dep.projectId, "mod", inst->mcVersion, loaderStr, onVersions);
    }
}

void ContentManager::installWithDependencies(const QString &instanceId, const ContentSearchResult &result,
                                              const ContentVersion &version, AskOptionalCallback askOptional,
                                              InstallCallback done) {
    install(instanceId, result, version, [this, instanceId, version, askOptional, done](bool ok, const QString &err) {
        if (!ok) {
            done(false, err);
            return;
        }

        QVector<ContentDependency> required, optional;
        for (const auto &d : version.dependencies) {
            if (d.type == "required") required.append(d);
            else if (d.type == "optional") optional.append(d);
        }

        installDependencyChain(
            instanceId, required, version.provider, 0,
            [this, instanceId, optional, version, askOptional, done](bool ok2, const QString &err2) {
                if (!ok2) {
                    done(false, err2);
                    return;
                }
                if (optional.isEmpty() || version.provider != "modrinth") {
                    done(true, {});
                    return;
                }
                QStringList ids;
                for (const auto &d : optional) ids << d.projectId;
                m_modrinth.getProjectsByIds(
                    ids, [this, instanceId, optional, askOptional, done](bool ok3,
                                                                          const QVector<ContentProjectInfo> &infos,
                                                                          const QString &) {
                        if (!ok3 || infos.isEmpty()) {
                            done(true, {});
                            return;
                        }
                        askOptional(infos, [this, instanceId, optional, done](const QSet<QString> &chosen) {
                            QVector<ContentDependency> chosenDeps;
                            for (const auto &d : optional)
                                if (chosen.contains(d.projectId)) chosenDeps.append(d);
                            installDependencyChain(instanceId, chosenDeps, "modrinth", 0, done);
                        });
                    });
            });
    });
}
