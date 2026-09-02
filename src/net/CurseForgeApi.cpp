#include "CurseForgeApi.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QFile>
#include <QDir>
#include <QFileInfo>

static const char *kBase = "https://api.curseforge.com/v1";
static const int kGameId = 432; // Minecraft

CurseForgeApi::CurseForgeApi(QObject *parent) : QObject(parent) {
    m_nam.setTransferTimeout(30000);
}

int CurseForgeApi::classIdFor(const QString &kind) {
    if (kind == "resourcepack") return 12;
    if (kind == "shader") return 6552;
    return 6; // mod
}

int CurseForgeApi::loaderTypeFor(const QString &loader) {
    if (loader == "forge") return 1;
    if (loader == "fabric") return 4;
    if (loader == "quilt") return 5;
    if (loader == "neoforge") return 6;
    return 0; // any
}

void CurseForgeApi::search(const QString &query, const QString &kind, const QString &mcVersion,
                            const QString &loader, SearchCallback cb) {
    if (!hasApiKey()) {
        cb(false, {}, "Falta configurar la API key de CurseForge en Ajustes");
        return;
    }
    QUrlQuery q;
    q.addQueryItem("gameId", QString::number(kGameId));
    q.addQueryItem("classId", QString::number(classIdFor(kind)));
    if (!query.isEmpty()) q.addQueryItem("searchFilter", query);
    if (!mcVersion.isEmpty()) q.addQueryItem("gameVersion", mcVersion);
    if (kind == "mod" && !loader.isEmpty()) q.addQueryItem("modLoaderType", QString::number(loaderTypeFor(loader)));
    q.addQueryItem("pageSize", "40");
    q.addQueryItem("sortField", "2");
    q.addQueryItem("sortOrder", "desc");

    QUrl url(QString("%1/mods").arg(kBase));
    url.setQuery(q);

    QNetworkRequest req(url);
    req.setRawHeader("x-api-key", m_apiKey.toUtf8());
    req.setRawHeader("Accept", "application/json");

    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        QVector<ContentSearchResult> results;
        for (const auto &m : obj["data"].toArray()) {
            auto mo = m.toObject();
            ContentSearchResult r;
            r.provider = "curseforge";
            r.projectId = QString::number(static_cast<qint64>(mo["id"].toDouble()));
            r.slug = mo["slug"].toString();
            r.name = mo["name"].toString();
            r.description = mo["summary"].toString();
            r.iconUrl = mo["logo"].toObject()["thumbnailUrl"].toString();
            r.downloads = static_cast<qint64>(mo["downloadCount"].toDouble());
            auto authors = mo["authors"].toArray();
            if (!authors.isEmpty()) r.author = authors[0].toObject()["name"].toString();
            results.append(r);
        }
        cb(true, results, {});
    });
}

void CurseForgeApi::getVersions(const QString &projectId, const QString &kind, const QString &mcVersion,
                                 const QString &loader, VersionsCallback cb) {
    if (!hasApiKey()) {
        cb(false, {}, "Falta configurar la API key de CurseForge en Ajustes");
        return;
    }
    QUrlQuery q;
    if (!mcVersion.isEmpty()) q.addQueryItem("gameVersion", mcVersion);
    if (kind == "mod" && !loader.isEmpty()) q.addQueryItem("modLoaderType", QString::number(loaderTypeFor(loader)));
    q.addQueryItem("pageSize", "50");

    QUrl url(QString("%1/mods/%2/files").arg(kBase, projectId));
    url.setQuery(q);

    QNetworkRequest req(url);
    req.setRawHeader("x-api-key", m_apiKey.toUtf8());
    req.setRawHeader("Accept", "application/json");

    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        QVector<ContentVersion> versions;
        for (const auto &f : obj["data"].toArray()) {
            auto fo = f.toObject();
            ContentVersion cv;
            cv.provider = "curseforge";
            cv.versionId = QString::number(static_cast<qint64>(fo["id"].toDouble()));
            cv.name = fo["displayName"].toString();
            cv.fileName = fo["fileName"].toString();
            cv.downloadUrl = fo["downloadUrl"].toString();
            cv.size = static_cast<qint64>(fo["fileLength"].toDouble());
            cv.datePublished = fo["fileDate"].toString();
            for (const auto &gv : fo["gameVersions"].toArray()) cv.mcVersions << gv.toString();

            // relationType de CurseForge: 1=EmbeddedLibrary 2=Optional 3=Required 4=Tool
            // 5=Incompatible 6=Include. Solo nos interesan 2 y 3 para auto-instalar.
            for (const auto &d : fo["dependencies"].toArray()) {
                auto depObj = d.toObject();
                int relationType = depObj["relationType"].toInt();
                if (relationType != 2 && relationType != 3) continue;
                ContentDependency dep;
                dep.projectId = QString::number(static_cast<qint64>(depObj["modId"].toDouble()));
                dep.type = relationType == 3 ? "required" : "optional";
                if (!dep.projectId.isEmpty()) cv.dependencies.append(dep);
            }

            versions.append(cv);
        }
        cb(true, versions, {});
    });
}

void CurseForgeApi::getProjectsByIds(const QStringList &ids, ProjectsCallback cb) {
    if (!hasApiKey()) {
        cb(false, {}, "Falta configurar la API key de CurseForge en Ajustes");
        return;
    }
    if (ids.isEmpty()) {
        cb(true, {}, {});
        return;
    }
    QJsonArray modIds;
    for (const auto &id : ids) modIds.append(id.toLongLong());
    QJsonObject body{{"modIds", modIds}};

    QNetworkRequest req(QUrl(QString("%1/mods").arg(kBase)));
    req.setRawHeader("x-api-key", m_apiKey.toUtf8());
    req.setRawHeader("Accept", "application/json");
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    auto *reply = m_nam.post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        QVector<ContentProjectInfo> infos;
        for (const auto &m : obj["data"].toArray()) {
            auto mo = m.toObject();
            ContentProjectInfo info;
            info.provider = "curseforge";
            info.projectId = QString::number(static_cast<qint64>(mo["id"].toDouble()));
            info.name = mo["name"].toString();
            info.iconUrl = mo["logo"].toObject()["thumbnailUrl"].toString();
            infos.append(info);
        }
        cb(true, infos, {});
    });
}

void CurseForgeApi::download(const QString &url, const QString &destPath, DownloadCallback cb) {
    if (url.isEmpty()) {
        cb(false, {}, "CurseForge no permite descarga directa para este archivo (mod excluido por el autor)");
        return;
    }
    QDir().mkpath(QFileInfo(destPath).absolutePath());
    QNetworkRequest req((QUrl(url)));
    req.setRawHeader("x-api-key", m_apiKey.toUtf8());
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [reply, destPath, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }
        QFile f(destPath);
        if (!f.open(QIODevice::WriteOnly)) {
            cb(false, {}, "No se pudo escribir el archivo destino");
            return;
        }
        f.write(reply->readAll());
        f.close();
        cb(true, destPath, {});
    });
}
