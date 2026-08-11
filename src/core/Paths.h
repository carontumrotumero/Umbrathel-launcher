#pragma once
#include <QStandardPaths>
#include <QDir>
#include <QString>

namespace Paths {

inline QString dataRoot() {
    QString p = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(p);
    return p;
}

inline QString instancesRoot() {
    QString p = dataRoot() + "/instances";
    QDir().mkpath(p);
    return p;
}

inline QString instanceDir(const QString &instanceId) {
    QString p = instancesRoot() + "/" + instanceId;
    QDir().mkpath(p);
    return p;
}

inline QString instanceMinecraftDir(const QString &instanceId) {
    QString p = instanceDir(instanceId) + "/.minecraft";
    QDir().mkpath(p);
    return p;
}

inline QString sharedMetaRoot() {
    QString p = dataRoot() + "/meta";
    QDir().mkpath(p);
    return p;
}

inline QString librariesDir() {
    QString p = sharedMetaRoot() + "/libraries";
    QDir().mkpath(p);
    return p;
}

inline QString assetsDir() {
    QString p = sharedMetaRoot() + "/assets";
    QDir().mkpath(p);
    return p;
}

inline QString versionsMetaDir() {
    QString p = sharedMetaRoot() + "/versions";
    QDir().mkpath(p);
    return p;
}

inline QString accountsFile() { return dataRoot() + "/accounts.json"; }
inline QString instancesFile() { return dataRoot() + "/instances.json"; }
inline QString settingsFile() { return dataRoot() + "/settings.json"; }

} // namespace Paths
