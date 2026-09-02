#include "ModrinthApi.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QFile>
#include <QDir>
#include <QFileInfo>

static const char *kBase = "https://api.modrinth.com/v2";

ModrinthApi::ModrinthApi(QObject *parent) : QObject(parent) {
    m_nam.setTransferTimeout(30000);
}

QString ModrinthApi::projectTypeFor(const QString &kind) {
    if (kind == "shader") return "shader";
    if (kind == "resourcepack") return "resourcepack";
    return "mod";
}

void ModrinthApi::search(const QString &query, const QString &kind, const QString &mcVersion,
                          const QString &loader, SearchCallback cb) {
    QJsonArray facets;
    facets.append(QJsonArray{QString("project_type:%1").arg(projectTypeFor(kind))});
    if (!mcVersion.isEmpty()) facets.append(QJsonArray{QString("versions:%1").arg(mcVersion)});
    if (!loader.isEmpty() && kind == "mod") facets.append(QJsonArray{QString("categories:%1").arg(loader)});

    QUrlQuery q;
    q.addQueryItem("query", query);
    q.addQueryItem("limit", "40");
    q.addQueryItem("facets", QJsonDocument(facets).toJson(QJsonDocument::Compact));

    QUrl url(QString("%1/search").arg(kBase));
    url.setQuery(q);

    auto *reply = m_nam.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        QVector<ContentSearchResult> results;
        for (const auto &h : obj["hits"].toArray()) {
            auto ho = h.toObject();
            ContentSearchResult r;
            r.provider = "modrinth";
            r.projectId = ho["project_id"].toString();
            r.slug = ho["slug"].toString();
            r.name = ho["title"].toString();
            r.description = ho["description"].toString();
            r.iconUrl = ho["icon_url"].toString();
            r.downloads = static_cast<qint64>(ho["downloads"].toDouble());
            r.author = ho["author"].toString();
            r.kind = ho["project_type"].toString();
            results.append(r);
        }
        cb(true, results, {});
    });
}

void ModrinthApi::getVersions(const QString &projectId, const QString &kind, const QString &mcVersion,
                               const QString &loader, VersionsCallback cb) {
    QUrlQuery q;
    if (!mcVersion.isEmpty()) q.addQueryItem("game_versions", QString("[\"%1\"]").arg(mcVersion));
    if (!loader.isEmpty() && kind == "mod") q.addQueryItem("loaders", QString("[\"%1\"]").arg(loader));

    QUrl url(QString("%1/project/%2/version").arg(kBase, projectId));
    url.setQuery(q);

    auto *reply = m_nam.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }
        QVector<ContentVersion> versions;
        for (const auto &v : QJsonDocument::fromJson(reply->readAll()).array()) {
            auto vo = v.toObject();
            ContentVersion cv;
            cv.provider = "modrinth";
            cv.versionId = vo["id"].toString();
            cv.name = vo["name"].toString();
            for (const auto &gv : vo["game_versions"].toArray()) cv.mcVersions << gv.toString();
            for (const auto &l : vo["loaders"].toArray()) cv.loaders << l.toString();
            cv.datePublished = vo["date_published"].toString();

            for (const auto &d : vo["dependencies"].toArray()) {
                auto depObj = d.toObject();
                ContentDependency dep;
                dep.projectId = depObj["project_id"].toString();
                dep.versionId = depObj["version_id"].toString();
                dep.type = depObj["dependency_type"].toString();
                if (!dep.projectId.isEmpty()) cv.dependencies.append(dep);
            }

            for (const auto &f : vo["files"].toArray()) {
                auto fo = f.toObject();
                if (fo["primary"].toBool() || cv.downloadUrl.isEmpty()) {
                    cv.fileName = fo["filename"].toString();
                    cv.downloadUrl = fo["url"].toString();
                    cv.size = static_cast<qint64>(fo["size"].toDouble());
                }
            }
            versions.append(cv);
        }
        cb(true, versions, {});
    });
}

void ModrinthApi::getProjectsByIds(const QStringList &ids, ProjectsCallback cb) {
    if (ids.isEmpty()) {
        cb(true, {}, {});
        return;
    }
    QJsonArray arr;
    for (const auto &id : ids) arr.append(id);

    QUrlQuery q;
    q.addQueryItem("ids", QJsonDocument(arr).toJson(QJsonDocument::Compact));
    QUrl url(QString("%1/projects").arg(kBase));
    url.setQuery(q);

    auto *reply = m_nam.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }
        QVector<ContentProjectInfo> infos;
        for (const auto &p : QJsonDocument::fromJson(reply->readAll()).array()) {
            auto po = p.toObject();
            ContentProjectInfo info;
            info.provider = "modrinth";
            info.projectId = po["id"].toString();
            info.name = po["title"].toString();
            info.iconUrl = po["icon_url"].toString();
            info.kind = po["project_type"].toString();
            infos.append(info);
        }
        cb(true, infos, {});
    });
}

void ModrinthApi::download(const QString &url, const QString &destPath, DownloadCallback cb) {
    QDir().mkpath(QFileInfo(destPath).absolutePath());
    auto *reply = m_nam.get(QNetworkRequest(QUrl(url)));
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
