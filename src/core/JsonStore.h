#pragma once
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace JsonStore {

inline QJsonObject read(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QJsonObject();
    auto doc = QJsonDocument::fromJson(f.readAll());
    return doc.object();
}

inline bool write(const QString &path, const QJsonObject &obj) {
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    return f.commit();
}

} // namespace JsonStore
