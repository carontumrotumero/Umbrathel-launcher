#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QProcess>
#include <functional>
#include "VersionJson.h"
#include "../core/Instance.h"

// Descarga el instalador oficial de Forge y lo ejecuta en modo --installClient contra
// nuestro directorio compartido meta/ (mismo layout libraries/versions que usamos para
// vanilla y Fabric). Solo soporta el esquema de id moderno "<mc>-forge-<forge>" (Forge
// 1.13+); versiones 1.12 e inferiores usan otro formato de id y no estan soportadas aca.
class ForgeInstaller : public QObject {
    Q_OBJECT
public:
    explicit ForgeInstaller(QObject *parent = nullptr);

    using Callback = std::function<void(bool ok, const ResolvedVersion &merged, const QString &err)>;
    void install(const Instance &instance, const ResolvedVersion &vanilla, const QString &forgeVersion,
                 const QString &javaPath, Callback done);

signals:
    void stage(const QString &label);

private:
    QNetworkAccessManager m_nam;
    QProcess *m_process = nullptr;
};
