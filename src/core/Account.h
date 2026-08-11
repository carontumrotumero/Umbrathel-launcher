#pragma once
#include <QString>
#include <QJsonObject>
#include <QDateTime>

struct Account {
    QString uuid;
    QString username;
    QString skinUrl;
    QString accessToken;
    QString msRefreshToken;
    qint64 expiresAtMs = 0;

    bool isExpired() const { return QDateTime::currentMSecsSinceEpoch() >= expiresAtMs; }

    QJsonObject toJson() const {
        QJsonObject o;
        o["uuid"] = uuid;
        o["username"] = username;
        o["skinUrl"] = skinUrl;
        o["accessToken"] = accessToken;
        o["msRefreshToken"] = msRefreshToken;
        o["expiresAtMs"] = expiresAtMs;
        return o;
    }

    static Account fromJson(const QJsonObject &o) {
        Account a;
        a.uuid = o["uuid"].toString();
        a.username = o["username"].toString();
        a.skinUrl = o["skinUrl"].toString();
        a.accessToken = o["accessToken"].toString();
        a.msRefreshToken = o["msRefreshToken"].toString();
        a.expiresAtMs = static_cast<qint64>(o["expiresAtMs"].toDouble());
        return a;
    }
};
