#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QJsonObject>
#include <QVector>

struct MojangVersionInfo {
    QString id;
    QString type; // release | snapshot | old_beta | old_alpha
    QString url;
};

class MojangApi : public QObject {
    Q_OBJECT
public:
    explicit MojangApi(QObject *parent = nullptr);

    void fetchManifest();
    void fetchVersionJson(const QString &url);

signals:
    void manifestReady(const QVector<MojangVersionInfo> &versions);
    void versionJsonReady(const QJsonObject &versionJson);
    void error(const QString &message);

private:
    QNetworkAccessManager m_nam;
};
