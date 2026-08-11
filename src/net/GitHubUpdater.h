#pragma once
#include <QObject>
#include <QNetworkAccessManager>

class GitHubUpdater : public QObject {
    Q_OBJECT
public:
    explicit GitHubUpdater(QObject *parent = nullptr);

    void checkForUpdates();
    void downloadAndInstall(const QString &assetUrl, const QString &assetName);

signals:
    void upToDate();
    void updateAvailable(const QString &version, const QString &releaseUrl, const QString &assetUrl,
                          const QString &assetName);
    void downloadProgress(qint64 received, qint64 total);
    void downloadFinished(const QString &savedPath);
    void error(const QString &message);

private:
    QNetworkAccessManager m_nam;
};
