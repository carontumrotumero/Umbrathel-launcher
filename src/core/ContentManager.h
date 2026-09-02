#pragma once
#include <QObject>
#include <QSet>
#include <functional>
#include "Instance.h"
#include "InstanceManager.h"
#include "../net/ModrinthApi.h"
#include "../net/CurseForgeApi.h"
#include "../net/ContentTypes.h"

struct CompatibleTarget {
    QString instanceId;
    QString instanceName;
    ContentVersion matchedVersion;
};

class ContentManager : public QObject {
    Q_OBJECT
public:
    ContentManager(InstanceManager *instances, QObject *parent = nullptr);

    ModrinthApi &modrinth() { return m_modrinth; }
    CurseForgeApi &curseforge() { return m_curseforge; }
    InstanceManager *instances() { return m_instances; }

    static bool isCompatible(const Instance &inst, const ContentVersion &version, const QString &kind);
    static QString folderFor(const QString &kind);

    using InstallCallback = std::function<void(bool ok, const QString &err)>;
    void install(const QString &instanceId, const ContentSearchResult &result, const ContentVersion &version,
                 InstallCallback done);
    void remove(const QString &instanceId, const InstalledContent &entry);

    using CompatibilityCallback =
        std::function<void(bool ok, const QVector<CompatibleTarget> &targets, const QString &err)>;
    // Trae TODAS las versiones publicadas del proyecto y las cruza contra cada instancia existente.
    void checkCompatibility(const ContentSearchResult &result, CompatibilityCallback cb);

    using OptionalDecisionCallback = std::function<void(const QSet<QString> &chosenProjectIds)>;
    using AskOptionalCallback =
        std::function<void(const QVector<ContentProjectInfo> &candidates, OptionalDecisionCallback resolve)>;
    // Instala el contenido principal, resuelve dependencias obligatorias en cadena y
    // pregunta (via askOptional) por las opcionales antes de instalarlas.
    void installWithDependencies(const QString &instanceId, const ContentSearchResult &result,
                                  const ContentVersion &version, AskOptionalCallback askOptional,
                                  InstallCallback done);

private:
    void installDependencyChain(const QString &instanceId, const QVector<ContentDependency> &deps,
                                 const QString &provider, int index, InstallCallback done);

    InstanceManager *m_instances;
    ModrinthApi m_modrinth;
    CurseForgeApi m_curseforge;
};
