#include "ForgeApi.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>

ForgeApi::ForgeApi(QObject *parent) : QObject(parent) {
    m_nam.setTransferTimeout(30000);
}

void ForgeApi::fetchVersionsFor(const QString &mcVersion, PromosCallback cb) {
    QNetworkRequest req(QUrl("https://maven.minecraftforge.net/net/minecraftforge/forge/promotions_slim.json"));
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [reply, mcVersion, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, {}, reply->errorString());
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object()["promos"].toObject();
        const QString recommended = obj[QString("%1-recommended").arg(mcVersion)].toString();
        const QString latest = obj[QString("%1-latest").arg(mcVersion)].toString();
        if (recommended.isEmpty() && latest.isEmpty()) {
            cb(false, {}, {}, QString("Forge no publica versiones para Minecraft %1").arg(mcVersion));
            return;
        }
        cb(true, recommended, latest, {});
    });
}
