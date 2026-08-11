#pragma once
#include <QString>
#include <QStringList>
#include <QVector>
#include <QJsonObject>

struct LibraryEntry {
    QString name;
    QString artifactPath;
    QString artifactUrl;
    QString artifactSha1;
    bool hasNatives = false;
    QString nativesPath;
    QString nativesUrl;
    QString nativesSha1;
};

struct ResolvedVersion {
    QString id;
    QString inheritsFrom;
    QString mainClass;
    QString type;
    QStringList gameArgs;
    QVector<LibraryEntry> libraries;
    QString assetIndexId;
    QString assetIndexUrl;
    QString clientUrl;
    QString clientSha1;
    qint64 clientSize = 0;
};

namespace VersionJson {

QString currentOsName();
bool evaluateRules(const QJsonArray &rules);
ResolvedVersion parse(const QJsonObject &json);
ResolvedVersion mergeChildOverParent(const ResolvedVersion &child, const ResolvedVersion &parent);

} // namespace VersionJson
