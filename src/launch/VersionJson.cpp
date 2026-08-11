#include "VersionJson.h"
#include <QJsonArray>
#include <QJsonValue>

namespace VersionJson {

QString currentOsName() {
#if defined(Q_OS_WIN)
    return "windows";
#elif defined(Q_OS_MAC)
    return "osx";
#else
    return "linux";
#endif
}

bool evaluateRules(const QJsonArray &rules) {
    if (rules.isEmpty()) return true;
    bool allowed = false;
    const QString os = currentOsName();
    for (const auto &rv : rules) {
        auto r = rv.toObject();
        if (r.contains("features")) continue; // no soportamos demo/resolution/quickplay
        bool matchesOs = true;
        if (r.contains("os")) {
            const QString ruleOs = r["os"].toObject()["name"].toString();
            matchesOs = ruleOs.isEmpty() || ruleOs == os;
        }
        if (matchesOs) allowed = (r["action"].toString() == "allow");
    }
    return allowed;
}

static QString mavenPath(const QString &name) {
    const QStringList parts = name.split(':');
    if (parts.size() < 3) return QString();
    QString group = parts[0];
    group.replace('.', '/');
    const QString artifact = parts[1];
    const QString version = parts[2];
    const QString classifier = parts.size() > 3 ? parts[3] : QString();
    QString fileName = artifact + "-" + version + (classifier.isEmpty() ? "" : "-" + classifier) + ".jar";
    return group + "/" + artifact + "/" + version + "/" + fileName;
}

static QVector<LibraryEntry> parseLibraries(const QJsonArray &arr) {
    QVector<LibraryEntry> libs;
    const QString os = currentOsName();

    for (const auto &lv : arr) {
        auto lo = lv.toObject();
        if (lo.contains("rules") && !evaluateRules(lo["rules"].toArray())) continue;

        LibraryEntry lib;
        lib.name = lo["name"].toString();

        auto downloads = lo["downloads"].toObject();
        if (downloads.contains("artifact")) {
            auto art = downloads["artifact"].toObject();
            lib.artifactPath = art["path"].toString();
            lib.artifactUrl = art["url"].toString();
            lib.artifactSha1 = art["sha1"].toString();
        } else if (!lib.name.isEmpty()) {
            const QString path = mavenPath(lib.name);
            QString base = lo["url"].toString();
            if (base.isEmpty()) base = "https://repo1.maven.org/maven2/";
            if (!base.endsWith('/')) base += '/';
            lib.artifactPath = path;
            lib.artifactUrl = base + path;
        }

        if (lo.contains("natives")) {
            QString classifierKey = lo["natives"].toObject()[os].toString();
            classifierKey.replace("${arch}", "64");
            if (!classifierKey.isEmpty() && downloads.contains("classifiers")) {
                auto nat = downloads["classifiers"].toObject()[classifierKey].toObject();
                if (!nat.isEmpty()) {
                    lib.hasNatives = true;
                    lib.nativesPath = nat["path"].toString();
                    lib.nativesUrl = nat["url"].toString();
                    lib.nativesSha1 = nat["sha1"].toString();
                }
            }
        }

        if (!lib.artifactPath.isEmpty() || lib.hasNatives) libs.append(lib);
    }
    return libs;
}

ResolvedVersion parse(const QJsonObject &json) {
    ResolvedVersion rv;
    rv.id = json["id"].toString();
    rv.inheritsFrom = json["inheritsFrom"].toString();
    rv.mainClass = json["mainClass"].toString();
    rv.type = json["type"].toString();

    if (json.contains("arguments")) {
        for (const auto &v : json["arguments"].toObject()["game"].toArray()) {
            if (v.isString()) rv.gameArgs << v.toString();
        }
    } else if (json.contains("minecraftArguments")) {
        rv.gameArgs = json["minecraftArguments"].toString().split(' ', Qt::SkipEmptyParts);
    }

    auto assetIndex = json["assetIndex"].toObject();
    rv.assetIndexId = assetIndex.contains("id") ? assetIndex["id"].toString() : json["assets"].toString();
    rv.assetIndexUrl = assetIndex["url"].toString();

    auto client = json["downloads"].toObject()["client"].toObject();
    rv.clientUrl = client["url"].toString();
    rv.clientSha1 = client["sha1"].toString();
    rv.clientSize = static_cast<qint64>(client["size"].toDouble());

    rv.libraries = parseLibraries(json["libraries"].toArray());
    return rv;
}

ResolvedVersion mergeChildOverParent(const ResolvedVersion &child, const ResolvedVersion &parent) {
    ResolvedVersion result = parent;
    result.id = child.id;
    if (!child.mainClass.isEmpty()) result.mainClass = child.mainClass;
    if (!child.type.isEmpty()) result.type = child.type;
    result.gameArgs = parent.gameArgs + child.gameArgs;
    result.libraries = parent.libraries + child.libraries;
    if (!child.assetIndexId.isEmpty()) {
        result.assetIndexId = child.assetIndexId;
        result.assetIndexUrl = child.assetIndexUrl;
    }
    if (!child.clientUrl.isEmpty()) {
        result.clientUrl = child.clientUrl;
        result.clientSha1 = child.clientSha1;
        result.clientSize = child.clientSize;
    }
    return result;
}

} // namespace VersionJson
