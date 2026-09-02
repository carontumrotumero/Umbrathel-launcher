#include "ContentManager.h"
#include "Paths.h"
#include <QFile>
#include <QDir>
#include <memory>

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

// Resuelve la cola de dependencias obligatorias de forma recursiva: cada dependencia
// instalada aporta sus propias dependencias obligatorias (encoladas) y opcionales
// (juntadas para preguntar despues), con un set de "visitados" que evita ciclos y
// reinstalar lo mismo dos veces.
void ContentManager::processRequiredQueue(const QString &instanceId, const QString &provider,
                                           std::shared_ptr<DepQueueState> state,
                                           std::function<void(std::shared_ptr<DepQueueState>)> onDone) {
    while (!state->queue.isEmpty() && state->visited.contains(state->queue.head().projectId)) {
        state->queue.dequeue();
    }
    if (state->queue.isEmpty()) {
        onDone(state);
        return;
    }

    ContentDependency dep = state->queue.dequeue();
    state->visited.insert(dep.projectId);

    Instance *inst = m_instances->find(instanceId);
    if (!inst) {
        onDone(state);
        return;
    }
    const QString loaderStr = modLoaderToString(inst->loader);
    const QString mcVersion = inst->mcVersion;

    auto onVersions = [this, instanceId, provider, dep, state, onDone](bool ok, const QVector<ContentVersion> &versions,
                                                                         const QString &) {
        if (!ok || versions.isEmpty()) {
            // Dependencia puntual no resoluble: seguimos con el resto de la cola igual.
            processRequiredQueue(instanceId, provider, state, onDone);
            return;
        }
        Instance *inst2 = m_instances->find(instanceId);
        ContentVersion chosen = versions.first();
        if (inst2) {
            for (const auto &v : versions) {
                if (isCompatible(*inst2, v, "mod")) {
                    chosen = v;
                    break;
                }
            }
        }

        auto proceedInstall = [this, instanceId, provider, dep, chosen, state, onDone](const QString &name,
                                                                                          const QString &iconUrl) {
            ContentSearchResult synth;
            synth.provider = provider;
            synth.projectId = dep.projectId;
            synth.slug = dep.projectId;
            synth.name = name.isEmpty() ? dep.projectId : name;
            synth.iconUrl = iconUrl;
            synth.kind = "mod";

            const QString displayName = synth.name;
            install(instanceId, synth, chosen,
                    [this, instanceId, provider, chosen, state, onDone, displayName](bool iok, const QString &) {
                        if (iok) {
                            state->installedNames.append(displayName);
                            for (const auto &d2 : chosen.dependencies) {
                                if (state->visited.contains(d2.projectId)) continue;
                                if (d2.type == "required") {
                                    state->queue.enqueue(d2);
                                } else if (d2.type == "optional" && !state->optionalSeen.contains(d2.projectId)) {
                                    state->optionalSeen.insert(d2.projectId);
                                    ContentProjectInfo info;
                                    info.provider = provider;
                                    info.projectId = d2.projectId;
                                    state->optionalCandidates.append(info);
                                }
                            }
                        }
                        processRequiredQueue(instanceId, provider, state, onDone);
                    });
        };

        auto onProjectInfo = [proceedInstall](bool pok, const QVector<ContentProjectInfo> &infos, const QString &) {
            if (pok && !infos.isEmpty())
                proceedInstall(infos.first().name, infos.first().iconUrl);
            else
                proceedInstall({}, {});
        };

        if (provider == "curseforge") {
            m_curseforge.getProjectsByIds({dep.projectId}, onProjectInfo);
        } else {
            m_modrinth.getProjectsByIds({dep.projectId}, onProjectInfo);
        }
    };

    if (provider == "curseforge") {
        m_curseforge.getVersions(dep.projectId, "mod", mcVersion, loaderStr, onVersions);
    } else {
        m_modrinth.getVersions(dep.projectId, "mod", mcVersion, loaderStr, onVersions);
    }
}

void ContentManager::finishWithOptionalPrompt(const QString &instanceId, const QString &provider,
                                               std::shared_ptr<DepQueueState> state, AskOptionalCallback askOptional,
                                               InstallReportCallback done) {
    if (state->optionalCandidates.isEmpty()) {
        done(true, {}, state->installedNames);
        return;
    }

    QStringList ids;
    for (const auto &c : state->optionalCandidates) ids << c.projectId;

    auto onNames = [this, instanceId, provider, state, askOptional, done](bool ok,
                                                                            const QVector<ContentProjectInfo> &infos,
                                                                            const QString &) {
        QVector<ContentProjectInfo> display = (ok && !infos.isEmpty()) ? infos : state->optionalCandidates;
        askOptional(display, [this, instanceId, provider, state, done](const QSet<QString> &chosen) {
            if (chosen.isEmpty()) {
                done(true, {}, state->installedNames);
                return;
            }
            auto next = std::make_shared<DepQueueState>();
            next->visited = state->visited;
            next->installedNames = state->installedNames;
            for (const auto &id : chosen) {
                if (next->visited.contains(id)) continue;
                ContentDependency d;
                d.projectId = id;
                d.type = "required"; // el usuario ya eligio instalarla
                next->queue.enqueue(d);
            }
            processRequiredQueue(instanceId, provider, next,
                                  [done](std::shared_ptr<DepQueueState> finalState) {
                                      done(true, {}, finalState->installedNames);
                                  });
        });
    };

    if (provider == "curseforge") {
        m_curseforge.getProjectsByIds(ids, onNames);
    } else {
        m_modrinth.getProjectsByIds(ids, onNames);
    }
}

void ContentManager::installWithDependencies(const QString &instanceId, const ContentSearchResult &result,
                                              const ContentVersion &version, AskOptionalCallback askOptional,
                                              InstallReportCallback done) {
    install(instanceId, result, version, [this, instanceId, result, version, askOptional, done](bool ok,
                                                                                                    const QString &err) {
        if (!ok) {
            done(false, err, {});
            return;
        }

        auto state = std::make_shared<DepQueueState>();
        state->visited.insert(result.projectId);
        for (const auto &d : version.dependencies) {
            if (state->visited.contains(d.projectId)) continue;
            if (d.type == "required") {
                state->queue.enqueue(d);
            } else if (d.type == "optional" && !state->optionalSeen.contains(d.projectId)) {
                state->optionalSeen.insert(d.projectId);
                ContentProjectInfo info;
                info.provider = result.provider;
                info.projectId = d.projectId;
                state->optionalCandidates.append(info);
            }
        }

        const QString provider = result.provider;
        processRequiredQueue(instanceId, provider, state,
                              [this, instanceId, provider, askOptional, done](std::shared_ptr<DepQueueState> s) {
                                  finishWithOptionalPrompt(instanceId, provider, s, askOptional, done);
                              });
    });
}
