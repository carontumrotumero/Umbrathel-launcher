#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <functional>
#include "ContentTypes.h"

// Requiere API key propia del usuario (Settings -> CurseForge API Key), obtenible en
// https://console.curseforge.com/. Los IDs de clase/loader de abajo son los publicados
// por CurseForge para Minecraft (gameId 432); si CurseForge los cambia, ajustar aca.
class CurseForgeApi : public QObject {
    Q_OBJECT
public:
    explicit CurseForgeApi(QObject *parent = nullptr);

    void setApiKey(const QString &key) { m_apiKey = key; }
    bool hasApiKey() const { return !m_apiKey.isEmpty(); }

    using SearchCallback = std::function<void(bool ok, const QVector<ContentSearchResult> &, const QString &err)>;
    using VersionsCallback = std::function<void(bool ok, const QVector<ContentVersion> &, const QString &err)>;
    using DownloadCallback = std::function<void(bool ok, const QString &savedPath, const QString &err)>;
    using ProjectsCallback = std::function<void(bool ok, const QVector<ContentProjectInfo> &, const QString &err)>;

    void search(const QString &query, const QString &kind, const QString &mcVersion, const QString &loader,
                SearchCallback cb);
    void getVersions(const QString &projectId, const QString &kind, const QString &mcVersion,
                      const QString &loader, VersionsCallback cb);
    void getProjectsByIds(const QStringList &ids, ProjectsCallback cb);
    void download(const QString &url, const QString &destPath, DownloadCallback cb);

private:
    static int classIdFor(const QString &kind);
    static int loaderTypeFor(const QString &loader);
    QNetworkAccessManager m_nam;
    QString m_apiKey;
};
