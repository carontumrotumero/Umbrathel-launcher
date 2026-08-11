#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <functional>

class ForgeApi : public QObject {
    Q_OBJECT
public:
    explicit ForgeApi(QObject *parent = nullptr);

    using PromosCallback = std::function<void(bool ok, const QString &recommended, const QString &latest,
                                                const QString &err)>;
    void fetchVersionsFor(const QString &mcVersion, PromosCallback cb);

private:
    QNetworkAccessManager m_nam;
};
