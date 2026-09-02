#include "GitHubUpdater.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QVersionNumber>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif
#ifndef GITHUB_OWNER_REPO
#define GITHUB_OWNER_REPO "carontumrotumero/Umbrathel-launcher"
#endif

GitHubUpdater::GitHubUpdater(QObject *parent) : QObject(parent) {
    m_nam.setTransferTimeout(30000);
}

static QString pickAssetForPlatform(const QJsonArray &assets, QString &outName) {
#if defined(Q_OS_WIN)
    const QStringList markers = {".exe", "win", "windows"};
#elif defined(Q_OS_LINUX)
    const QStringList markers = {".deb", ".tar.gz", ".AppImage", "linux"};
#else
    const QStringList markers = {".dmg", "mac", "darwin"};
#endif
    for (const auto &a : assets) {
        auto ao = a.toObject();
        const QString name = ao["name"].toString();
        for (const auto &marker : markers) {
            if (name.contains(marker, Qt::CaseInsensitive)) {
                outName = name;
                return ao["browser_download_url"].toString();
            }
        }
    }
    return {};
}

void GitHubUpdater::checkForUpdates() {
    QNetworkRequest req(QUrl(QString("https://api.github.com/repos/%1/releases/latest").arg(GITHUB_OWNER_REPO)));
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setRawHeader("User-Agent", "UmbrathelLauncher");

    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 404) {
            emit upToDate(); // repo sin releases publicados todavia
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            emit error(reply->errorString());
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        QString tag = obj["tag_name"].toString();
        if (tag.startsWith('v') || tag.startsWith('V')) tag.remove(0, 1);

        auto latest = QVersionNumber::fromString(tag);
        auto current = QVersionNumber::fromString(APP_VERSION);

        if (latest.isNull() || QVersionNumber::compare(latest, current) <= 0) {
            emit upToDate();
            return;
        }

        QString assetName;
        QString assetUrl = pickAssetForPlatform(obj["assets"].toArray(), assetName);
        emit updateAvailable(tag, obj["html_url"].toString(), assetUrl, assetName);
    });
}

void GitHubUpdater::downloadAndInstall(const QString &assetUrl, const QString &assetName) {
    if (assetUrl.isEmpty()) {
        emit error("No hay instalador disponible para esta plataforma en el ultimo release");
        return;
    }
    QString destDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/umbrathel-update";
    QDir().mkpath(destDir);
    QString destPath = destDir + "/" + assetName;

    QNetworkRequest req((QUrl(assetUrl)));
    req.setRawHeader("User-Agent", "UmbrathelLauncher");
    auto *reply = m_nam.get(req);

    connect(reply, &QNetworkReply::downloadProgress, this, &GitHubUpdater::downloadProgress);
    connect(reply, &QNetworkReply::finished, this, [this, reply, destPath]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit error(reply->errorString());
            return;
        }
        QFile f(destPath);
        if (!f.open(QIODevice::WriteOnly)) {
            emit error("No se pudo guardar el instalador descargado");
            return;
        }
        f.write(reply->readAll());
        f.close();
        emit downloadFinished(destPath);
    });
}
