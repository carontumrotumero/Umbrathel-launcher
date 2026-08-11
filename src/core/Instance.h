#pragma once
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QJsonArray>

enum class ModLoader { Vanilla, Fabric, Forge, Quilt, NeoForge };

inline QString modLoaderToString(ModLoader l) {
    switch (l) {
        case ModLoader::Fabric: return "fabric";
        case ModLoader::Forge: return "forge";
        case ModLoader::Quilt: return "quilt";
        case ModLoader::NeoForge: return "neoforge";
        default: return "vanilla";
    }
}

inline ModLoader modLoaderFromString(const QString &s) {
    if (s == "fabric") return ModLoader::Fabric;
    if (s == "forge") return ModLoader::Forge;
    if (s == "quilt") return ModLoader::Quilt;
    if (s == "neoforge") return ModLoader::NeoForge;
    return ModLoader::Vanilla;
}

struct InstalledContent {
    QString provider;   // "modrinth" | "curseforge"
    QString projectId;
    QString versionId;
    QString fileName;
    QString kind;        // "mod" | "shader" | "resourcepack"
    QString name;
    QString iconUrl;

    QJsonObject toJson() const {
        QJsonObject o;
        o["provider"] = provider;
        o["projectId"] = projectId;
        o["versionId"] = versionId;
        o["fileName"] = fileName;
        o["kind"] = kind;
        o["name"] = name;
        o["iconUrl"] = iconUrl;
        return o;
    }
    static InstalledContent fromJson(const QJsonObject &o) {
        InstalledContent c;
        c.provider = o["provider"].toString();
        c.projectId = o["projectId"].toString();
        c.versionId = o["versionId"].toString();
        c.fileName = o["fileName"].toString();
        c.kind = o["kind"].toString();
        c.name = o["name"].toString();
        c.iconUrl = o["iconUrl"].toString();
        return c;
    }
};

struct Instance {
    QString id;
    QString name;
    QString mcVersion;
    ModLoader loader = ModLoader::Vanilla;
    QString loaderVersion;
    qint64 createdAt = 0;
    qint64 lastPlayedAt = 0;
    int memoryMb = 4096;
    QString javaArgs;
    QVector<InstalledContent> content;

    QJsonObject toJson() const {
        QJsonObject o;
        o["id"] = id;
        o["name"] = name;
        o["mcVersion"] = mcVersion;
        o["loader"] = modLoaderToString(loader);
        o["loaderVersion"] = loaderVersion;
        o["createdAt"] = createdAt;
        o["lastPlayedAt"] = lastPlayedAt;
        o["memoryMb"] = memoryMb;
        o["javaArgs"] = javaArgs;
        QJsonArray arr;
        for (const auto &c : content) arr.append(c.toJson());
        o["content"] = arr;
        return o;
    }

    static Instance fromJson(const QJsonObject &o) {
        Instance i;
        i.id = o["id"].toString();
        i.name = o["name"].toString();
        i.mcVersion = o["mcVersion"].toString();
        i.loader = modLoaderFromString(o["loader"].toString());
        i.loaderVersion = o["loaderVersion"].toString();
        i.createdAt = static_cast<qint64>(o["createdAt"].toDouble());
        i.lastPlayedAt = static_cast<qint64>(o["lastPlayedAt"].toDouble());
        i.memoryMb = o["memoryMb"].toInt(4096);
        i.javaArgs = o["javaArgs"].toString();
        for (const auto &v : o["content"].toArray()) i.content.append(InstalledContent::fromJson(v.toObject()));
        return i;
    }
};
