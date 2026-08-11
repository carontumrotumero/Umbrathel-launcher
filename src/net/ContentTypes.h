#pragma once
#include <QString>
#include <QStringList>

struct ContentSearchResult {
    QString provider;    // "modrinth" | "curseforge"
    QString projectId;
    QString slug;
    QString name;
    QString description;
    QString iconUrl;
    qint64 downloads = 0;
    QString author;
    QString kind;         // "mod" | "shader" | "resourcepack"
};

struct ContentVersion {
    QString provider;
    QString versionId;
    QString name;
    QStringList mcVersions;
    QStringList loaders;
    QString fileName;
    QString downloadUrl;
    qint64 size = 0;
    QString datePublished;
};
