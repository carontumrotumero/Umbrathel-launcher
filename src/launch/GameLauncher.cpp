#include "GameLauncher.h"
#include "NativesExtractor.h"
#include "../core/Paths.h"
#include <QDir>
#include <QHash>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

GameLauncher::GameLauncher(QObject *parent) : QObject(parent) {}

GameLauncher::~GameLauncher() {
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_process->kill();
        m_process->waitForFinished(3000);
    }
}

bool GameLauncher::isRunning() const {
    return m_process && m_process->state() != QProcess::NotRunning;
}

void GameLauncher::stop() {
    if (isRunning()) m_process->kill();
}

QString GameLauncher::buildClasspath(const ResolvedVersion &version) const {
#if defined(Q_OS_WIN)
    const QChar sep = ';';
#else
    const QChar sep = ':';
#endif
    QStringList paths;
    for (const auto &lib : version.libraries) {
        if (!lib.artifactPath.isEmpty()) paths << Paths::librariesDir() + "/" + lib.artifactPath;
    }
    paths << QString("%1/%2/%2.jar").arg(Paths::versionsMetaDir(), version.id);
    return paths.join(sep);
}

QStringList GameLauncher::substituteArgs(const QStringList &args, const Instance &instance,
                                          const ResolvedVersion &version, const Account &account) const {
    QHash<QString, QString> map;
    map["${auth_player_name}"] = account.username;
    map["${version_name}"] = version.id;
    map["${game_directory}"] = Paths::instanceMinecraftDir(instance.id);
    map["${assets_root}"] = Paths::assetsDir();
    map["${assets_index_name}"] = version.assetIndexId;
    map["${auth_uuid}"] = QString(account.uuid).remove('-');
    map["${auth_access_token}"] = account.accessToken;
    map["${auth_xuid}"] = QString(account.uuid).remove('-');
    map["${clientid}"] = "";
    map["${user_type}"] = "msa";
    map["${version_type}"] = version.type.isEmpty() ? "release" : version.type;
    map["${user_properties}"] = "{}";

    QStringList out;
    for (const auto &a : args) {
        QString s = a;
        for (auto it = map.constBegin(); it != map.constEnd(); ++it) s.replace(it.key(), it.value());
        out << s;
    }
    return out;
}

void GameLauncher::launch(const Instance &instance, const ResolvedVersion &version, const Account &account,
                           const QString &javaPath, int memoryMb) {
    if (isRunning()) {
        emit launchError("Ya hay una instancia en ejecucion");
        return;
    }

    const QString nativesDir = Paths::instanceDir(instance.id) + "/natives";
    QString extractErr;
    if (!NativesExtractor::extractAll(version, Paths::librariesDir(), nativesDir, &extractErr)) {
        emit launchError("No se pudieron extraer las librerias nativas: " + extractErr);
        return;
    }

    QDir().mkpath(Paths::instanceMinecraftDir(instance.id));

    QStringList jvmArgs;
#if defined(Q_OS_MAC)
    // macOS: AppKit/Cocoa (y por lo tanto GLFW) solo puede usarse desde el primer hilo
    // del proceso, o LWJGL crashea al abrir la ventana con IllegalStateException.
    jvmArgs << "-XstartOnFirstThread";
#endif
    jvmArgs << QString("-Xmx%1M").arg(memoryMb);
    jvmArgs << QString("-Djava.library.path=%1").arg(nativesDir);
    jvmArgs << "-Dminecraft.launcher.brand=voxelix";
    jvmArgs << QString("-Dminecraft.launcher.version=%1").arg(APP_VERSION);
    jvmArgs << "-cp" << buildClasspath(version);
    jvmArgs << version.mainClass;
    jvmArgs << substituteArgs(version.gameArgs, instance, version, account);

    m_process = new QProcess(this);
    m_process->setWorkingDirectory(Paths::instanceMinecraftDir(instance.id));
    m_process->setProgram(javaPath.isEmpty() ? "java" : javaPath);
    m_process->setArguments(jvmArgs);

    connect(m_process, &QProcess::readyReadStandardOutput, this, [this]() {
        emit logLine(QString::fromUtf8(m_process->readAllStandardOutput()), false);
    });
    connect(m_process, &QProcess::readyReadStandardError, this, [this]() {
        emit logLine(QString::fromUtf8(m_process->readAllStandardError()), true);
    });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        emit launchError("No se pudo iniciar Java: " + m_process->errorString());
    });
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this](int exitCode, QProcess::ExitStatus) { emit finished(exitCode); });

    m_process->start();
    if (m_process->waitForStarted(5000)) emit started();
}
