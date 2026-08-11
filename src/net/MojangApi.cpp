#include "MojangApi.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

MojangApi::MojangApi(QObject *parent) : QObject(parent) {}

void MojangApi::fetchManifest() {
    QNetworkRequest req(QUrl("https://piston-meta.mojang.com/mc/game/version_manifest_v2.json"));
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit error(reply->errorString());
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        QVector<MojangVersionInfo> versions;
        for (const auto &v : obj["versions"].toArray()) {
            auto vo = v.toObject();
            MojangVersionInfo info;
            info.id = vo["id"].toString();
            info.type = vo["type"].toString();
            info.url = vo["url"].toString();
            versions.append(info);
        }
        emit manifestReady(versions);
    });
}

void MojangApi::fetchVersionJson(const QString &url) {
    auto *reply = m_nam.get(QNetworkRequest(QUrl(url)));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit error(reply->errorString());
            return;
        }
        emit versionJsonReady(QJsonDocument::fromJson(reply->readAll()).object());
    });
}
