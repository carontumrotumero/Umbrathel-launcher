#pragma once
#include <QObject>
#include <functional>
#include "VersionJson.h"
#include "../core/Instance.h"
#include "../net/MojangApi.h"
#include "../net/FabricApi.h"

class MinecraftInstaller : public QObject {
    Q_OBJECT
public:
    explicit MinecraftInstaller(QObject *parent = nullptr);

    using InstallCallback = std::function<void(bool ok, const ResolvedVersion &version, const QString &err)>;

    // Resuelve version.json (vanilla [+fabric]) y descarga client jar + libraries + assets.
    // Para Forge, usar ForgeInstaller aparte despues de este paso base.
    void installForInstance(const Instance &instance, InstallCallback done);

signals:
    void stage(const QString &label);
    void progress(int completed, int total);

private:
    void fetchVanillaJson(const QString &mcVersion, std::function<void(bool, ResolvedVersion, QJsonObject)> cb);
    void downloadAll(const ResolvedVersion &version, InstallCallback done);
    void buildQueueAndRun(const ResolvedVersion &version, const QJsonObject &assetIndex, InstallCallback done);

    MojangApi m_mojang;
    FabricApi m_fabric;
};
