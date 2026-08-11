#include "FabricApi.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

static const char *kBase = "https://meta.fabricmc.net/v2";

FabricApi::FabricApi(QObject *parent) : QObject(parent) {
    m_nam.setTransferTimeout(30000);
}

void FabricApi::fetchLoaderVersions(const QString &mcVersion, LoaderVersionsCallback cb) {
    auto *reply = m_nam.get(QNetworkRequest(QUrl(QString("%1/versions/loader/%2").arg(kBase, mcVersion))));
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }
        QStringList versions;
        for (const auto &v : QJsonDocument::fromJson(reply->readAll()).array()) {
            versions << v.toObject()["loader"].toObject()["version"].toString();
        }
        cb(true, versions, {});
    });
}

void FabricApi::fetchProfileJson(const QString &mcVersion, const QString &loaderVersion, ProfileCallback cb) {
    QUrl url(QString("%1/versions/loader/%2/%3/profile/json").arg(kBase, mcVersion, loaderVersion));
    auto *reply = m_nam.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }
        cb(true, QJsonDocument::fromJson(reply->readAll()).object(), {});
    });
}
