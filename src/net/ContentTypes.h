#pragma once
#include <QString>
#include <QStringList>
#include <QVector>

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

struct ContentDependency {
    QString projectId;
    QString versionId;    // puede venir vacio (se resuelve por mcVersion/loader)
    QString type;          // "required" | "optional" | "incompatible" | "embedded"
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
    QVector<ContentDependency> dependencies;
};

struct ContentProjectInfo {
    QString provider;
    QString projectId;
    QString name;
    QString iconUrl;
    QString kind;
};
