#include "DownloadQueue.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QFile>
#include <QFileInfo>
#include <QDir>

DownloadQueue::DownloadQueue(QObject *parent) : QObject(parent) {
    m_nam.setTransferTimeout(60000);
}

bool DownloadQueue::isAlreadyValid(const Item &item) const {
    QFileInfo fi(item.destPath);
    if (!fi.exists() || fi.size() <= 0) return false;
    if (item.expectedSize > 0) return fi.size() == item.expectedSize;
    return true;
}

void DownloadQueue::enqueue(const Item &item) {
    m_queue.enqueue(item);
    m_total++;
}

void DownloadQueue::start() {
    if (m_total == 0) {
        emit finished(0);
        return;
    }
    for (int i = 0; i < m_maxConcurrent; ++i) startNextIfPossible();
}

void DownloadQueue::startNextIfPossible() {
    if (m_queue.isEmpty()) {
        if (m_active == 0 && m_completed >= m_total) emit finished(m_failed);
        return;
    }
    Item item = m_queue.dequeue();

    if (isAlreadyValid(item)) {
        m_completed++;
        emit itemFinished(item.destPath, true, {});
        emit overallProgress(m_completed, m_total);
        startNextIfPossible();
        return;
    }

    startItem(item);
}

void DownloadQueue::startItem(const Item &item) {
    m_active++;
    QDir().mkpath(QFileInfo(item.destPath).absolutePath());

    auto *reply = m_nam.get(QNetworkRequest(QUrl(item.url)));
    connect(reply, &QNetworkReply::finished, this, [this, reply, item]() {
        reply->deleteLater();
        m_active--;
        m_completed++;

        bool ok = reply->error() == QNetworkReply::NoError;
        QString err;
        if (ok) {
            QFile f(item.destPath + ".part");
            if (f.open(QIODevice::WriteOnly)) {
                f.write(reply->readAll());
                f.close();
                QFile::remove(item.destPath);
                ok = f.rename(item.destPath);
                if (!ok) err = "No se pudo escribir el archivo final";
            } else {
                ok = false;
                err = "No se pudo crear archivo temporal de descarga";
            }
        } else {
            err = reply->errorString();
        }

        if (!ok) m_failed++;
        emit itemFinished(item.destPath, ok, err);
        emit overallProgress(m_completed, m_total);
        startNextIfPossible();
    });
}
