#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <functional>
#include "ContentTypes.h"

class ModrinthApi : public QObject {
    Q_OBJECT
public:
    explicit ModrinthApi(QObject *parent = nullptr);

    using SearchCallback = std::function<void(bool ok, const QVector<ContentSearchResult> &, const QString &err)>;
    using VersionsCallback = std::function<void(bool ok, const QVector<ContentVersion> &, const QString &err)>;
    using DownloadCallback = std::function<void(bool ok, const QString &savedPath, const QString &err)>;
    using ProjectsCallback = std::function<void(bool ok, const QVector<ContentProjectInfo> &, const QString &err)>;

    void search(const QString &query, const QString &kind, const QString &mcVersion, const QString &loader,
                SearchCallback cb);
    // mcVersion/loader vacios = todas las versiones publicadas (para chequear compatibilidad por instancia)
    void getVersions(const QString &projectId, const QString &kind, const QString &mcVersion,
                      const QString &loader, VersionsCallback cb);
    void getProjectsByIds(const QStringList &ids, ProjectsCallback cb);
    void download(const QString &url, const QString &destPath, DownloadCallback cb);

private:
    static QString projectTypeFor(const QString &kind);
    QNetworkAccessManager m_nam;
};
