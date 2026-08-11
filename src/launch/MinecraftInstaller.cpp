#include "MinecraftInstaller.h"
#include "DownloadQueue.h"
#include "../core/Paths.h"
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QDir>

MinecraftInstaller::MinecraftInstaller(QObject *parent) : QObject(parent) {}

void MinecraftInstaller::fetchVanillaJson(const QString &mcVersion,
                                           std::function<void(bool, ResolvedVersion, QJsonObject)> cb) {
    emit stage(QString("Buscando version %1...").arg(mcVersion));
    connect(&m_mojang, &MojangApi::manifestReady, this,
            [this, mcVersion, cb](const QVector<MojangVersionInfo> &versions) {
                QString url;
                for (const auto &v : versions)
                    if (v.id == mcVersion) { url = v.url; break; }
                if (url.isEmpty()) {
                    cb(false, {}, {});
                    return;
                }
                connect(&m_mojang, &MojangApi::versionJsonReady, this, [this, cb](const QJsonObject &json) {
                    cb(true, VersionJson::parse(json), json);
                });
                m_mojang.fetchVersionJson(url);
            });
    m_mojang.fetchManifest();
}

void MinecraftInstaller::installForInstance(const Instance &instance, InstallCallback done) {
    fetchVanillaJson(instance.mcVersion, [this, instance, done](bool ok, ResolvedVersion vanilla, QJsonObject) {
        if (!ok) {
            done(false, {}, QString("No se encontro la version %1").arg(instance.mcVersion));
            return;
        }

        if (instance.loader == ModLoader::Fabric && !instance.loaderVersion.isEmpty()) {
            emit stage("Resolviendo perfil de Fabric...");
            m_fabric.fetchProfileJson(instance.mcVersion, instance.loaderVersion,
                                       [this, vanilla, done](bool fok, const QJsonObject &profile, QString ferr) {
                                           if (!fok) {
                                               done(false, {}, "Fallo al resolver Fabric: " + ferr);
                                               return;
                                           }
                                           ResolvedVersion child = VersionJson::parse(profile);
                                           ResolvedVersion merged = VersionJson::mergeChildOverParent(child, vanilla);
                                           downloadAll(merged, done);
                                       });
            return;
        }

        downloadAll(vanilla, done);
    });
}

void MinecraftInstaller::downloadAll(const ResolvedVersion &version, InstallCallback done) {
    if (version.assetIndexUrl.isEmpty()) {
        buildQueueAndRun(version, QJsonObject(), done);
        return;
    }

    emit stage("Descargando indice de assets...");
    auto *reply = new QNetworkAccessManager(this);
    auto *r = reply->get(QNetworkRequest(QUrl(version.assetIndexUrl)));
    connect(r, &QNetworkReply::finished, this, [this, r, reply, version, done]() {
        r->deleteLater();
        reply->deleteLater();
        QJsonObject index;
        if (r->error() == QNetworkReply::NoError) {
            index = QJsonDocument::fromJson(r->readAll()).object();
            QDir().mkpath(Paths::assetsDir() + "/indexes");
            QFile f(Paths::assetsDir() + QString("/indexes/%1.json").arg(version.assetIndexId));
            if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(index).toJson());
        }
        buildQueueAndRun(version, index, done);
    });
}

void MinecraftInstaller::buildQueueAndRun(const ResolvedVersion &version, const QJsonObject &assetIndex,
                                           InstallCallback done) {
    emit stage("Descargando archivos del juego...");
    auto *queue = new DownloadQueue(this);

    if (!version.clientUrl.isEmpty()) {
        DownloadQueue::Item client;
        client.url = version.clientUrl;
        client.destPath = QString("%1/%2/%2.jar").arg(Paths::versionsMetaDir(), version.id);
        client.expectedSize = version.clientSize;
        queue->enqueue(client);
    }

    for (const auto &lib : version.libraries) {
        if (!lib.artifactPath.isEmpty() && !lib.artifactUrl.isEmpty()) {
            DownloadQueue::Item it;
            it.url = lib.artifactUrl;
            it.destPath = Paths::librariesDir() + "/" + lib.artifactPath;
            queue->enqueue(it);
        }
        if (lib.hasNatives && !lib.nativesPath.isEmpty() && !lib.nativesUrl.isEmpty()) {
            DownloadQueue::Item it;
            it.url = lib.nativesUrl;
            it.destPath = Paths::librariesDir() + "/" + lib.nativesPath;
            queue->enqueue(it);
        }
    }

    for (const auto &key : assetIndex["objects"].toObject().keys()) {
        auto obj = assetIndex["objects"].toObject()[key].toObject();
        const QString hash = obj["hash"].toString();
        if (hash.size() < 2) continue;
        DownloadQueue::Item it;
        it.url = QString("https://resources.download.minecraft.net/%1/%2").arg(hash.left(2), hash);
        it.destPath = QString("%1/objects/%2/%3").arg(Paths::assetsDir(), hash.left(2), hash);
        it.expectedSize = static_cast<qint64>(obj["size"].toDouble());
        queue->enqueue(it);
    }

    connect(queue, &DownloadQueue::overallProgress, this, &MinecraftInstaller::progress);
    connect(queue, &DownloadQueue::finished, this, [this, queue, version, done](int failedCount) {
        queue->deleteLater();
        if (failedCount > 0) {
            done(false, version, QString("%1 archivo(s) fallaron al descargar").arg(failedCount));
        } else {
            done(true, version, {});
        }
    });
    queue->start();
}
