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

void ContentManager::install(const QString &instanceId, const ContentSearchResult &result,
                              const ContentVersion &version, InstallCallback done) {
    Instance *inst = m_instances->find(instanceId);
    if (!inst) {
        done(false, "Instancia no encontrada");
        return;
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
