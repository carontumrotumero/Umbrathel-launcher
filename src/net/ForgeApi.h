#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QStringList>
#include <functional>

class ForgeApi : public QObject {
    Q_OBJECT
public:
    explicit ForgeApi(QObject *parent = nullptr);

    // Versiones de Forge publicadas para esa version de Minecraft, mas nueva primero.
    // Lista vacia (ok=true) significa que Forge no publico builds para esa version.
    using VersionsCallback = std::function<void(bool ok, const QStringList &versions, const QString &err)>;
    void fetchVersionsFor(const QString &mcVersion, VersionsCallback cb);

private:
    QNetworkAccessManager m_nam;
};
