#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QVector>
#include <QQueue>

class DownloadQueue : public QObject {
    Q_OBJECT
public:
    struct Item {
        QString url;
        QString destPath;
        qint64 expectedSize = 0;
    };

    explicit DownloadQueue(QObject *parent = nullptr);

    void enqueue(const Item &item);
    void start();

signals:
    void itemFinished(const QString &destPath, bool ok, const QString &err);
    void overallProgress(int completed, int total);
    void finished(int failedCount);

private:
    void startNextIfPossible();
    void startItem(const Item &item);
    bool isAlreadyValid(const Item &item) const;

    QNetworkAccessManager m_nam;
    QQueue<Item> m_queue;
    int m_active = 0;
    int m_maxConcurrent = 8;
    int m_completed = 0;
    int m_total = 0;
    int m_failed = 0;
};
