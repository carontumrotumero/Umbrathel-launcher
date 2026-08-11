#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QJsonObject>
#include <functional>

class FabricApi : public QObject {
    Q_OBJECT
public:
    explicit FabricApi(QObject *parent = nullptr);

    using LoaderVersionsCallback = std::function<void(bool ok, const QStringList &versions, const QString &err)>;
    using ProfileCallback = std::function<void(bool ok, const QJsonObject &profile, const QString &err)>;

    void fetchLoaderVersions(const QString &mcVersion, LoaderVersionsCallback cb);
    void fetchProfileJson(const QString &mcVersion, const QString &loaderVersion, ProfileCallback cb);

private:
    QNetworkAccessManager m_nam;
};
