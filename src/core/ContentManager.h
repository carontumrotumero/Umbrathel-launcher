#pragma once
#include <QObject>
#include <QSet>
#include <QQueue>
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
    // Reporta, ademas de exito/error, los nombres de las dependencias que se terminaron
    // instalando (para que la UI le diga al usuario que se instalo y por que).
    using InstallReportCallback =
        std::function<void(bool ok, const QString &err, const QStringList &installedDependencyNames)>;

    // Instala el contenido principal y resuelve TODA la cadena de dependencias obligatorias
    // de forma recursiva (las dependencias de las dependencias tambien se resuelven, no solo
    // un nivel). Las opcionales encontradas en cualquier nivel se juntan y se preguntan una
    // sola vez via askOptional antes de instalarlas.
    void installWithDependencies(const QString &instanceId, const ContentSearchResult &result,
                                  const ContentVersion &version, AskOptionalCallback askOptional,
                                  InstallReportCallback done);

private:
    struct DepQueueState {
        QQueue<ContentDependency> queue;
        QSet<QString> visited;
        QStringList installedNames;
        QVector<ContentProjectInfo> optionalCandidates;
        QSet<QString> optionalSeen;
    };

    void processRequiredQueue(const QString &instanceId, const QString &provider,
                               std::shared_ptr<DepQueueState> state,
                               std::function<void(std::shared_ptr<DepQueueState>)> onDone);
    void finishWithOptionalPrompt(const QString &instanceId, const QString &provider,
                                   std::shared_ptr<DepQueueState> state, AskOptionalCallback askOptional,
                                   InstallReportCallback done);

    InstanceManager *m_instances;
    ModrinthApi m_modrinth;
    CurseForgeApi m_curseforge;
};
