#pragma once
#include <QObject>
#include <functional>
#include "Instance.h"
#include "InstanceManager.h"
#include "../net/ModrinthApi.h"
#include "../net/CurseForgeApi.h"
#include "../net/ContentTypes.h"

class ContentManager : public QObject {
    Q_OBJECT
public:
    ContentManager(InstanceManager *instances, QObject *parent = nullptr);

    ModrinthApi &modrinth() { return m_modrinth; }
    CurseForgeApi &curseforge() { return m_curseforge; }

    using InstallCallback = std::function<void(bool ok, const QString &err)>;
    void install(const QString &instanceId, const ContentSearchResult &result, const ContentVersion &version,
                 InstallCallback done);
    void remove(const QString &instanceId, const InstalledContent &entry);

    static QString folderFor(const QString &kind);

private:
    InstanceManager *m_instances;
    ModrinthApi m_modrinth;
    CurseForgeApi m_curseforge;
};
