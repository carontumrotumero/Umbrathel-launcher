#include "ForgeInstaller.h"
#include "../core/Paths.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QDir>
#include <QStandardPaths>

ForgeInstaller::ForgeInstaller(QObject *parent) : QObject(parent) {
    m_nam.setTransferTimeout(60000);
}

void ForgeInstaller::install(const Instance &instance, const ResolvedVersion &vanilla, const QString &forgeVersion,
                              const QString &javaPath, Callback done) {
    const QString mcVersion = instance.mcVersion;
    const QString installerUrl = QString("https://maven.minecraftforge.net/net/minecraftforge/forge/%1-%2/"
                                          "forge-%1-%2-installer.jar")
                                      .arg(mcVersion, forgeVersion);

    QString tmpDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/umbrathel-forge";
    QDir().mkpath(tmpDir);
    QString installerPath = tmpDir + QString("/forge-%1-%2-installer.jar").arg(mcVersion, forgeVersion);

    emit stage("Descargando instalador de Forge...");
    auto *reply = m_nam.get(QNetworkRequest(QUrl(installerUrl)));
    connect(reply, &QNetworkReply::finished, this, [this, reply, installerPath, instance, vanilla, forgeVersion,
                                                      javaPath, mcVersion, done]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            done(false, {}, "No se pudo descargar el instalador de Forge: " + reply->errorString());
            return;
        }
        QFile f(installerPath);
        if (!f.open(QIODevice::WriteOnly)) {
            done(false, {}, "No se pudo guardar el instalador de Forge");
            return;
        }
        f.write(reply->readAll());
        f.close();

        emit stage("Ejecutando instalador de Forge (puede tardar unos minutos)...");
        m_process = new QProcess(this);
        m_process->setProgram(javaPath.isEmpty() ? "java" : javaPath);
        m_process->setArguments({"-jar", installerPath, "--installClient", Paths::sharedMetaRoot()});

        connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
                [this, vanilla, forgeVersion, mcVersion, done](int exitCode, QProcess::ExitStatus) {
                    QString stderrOut = QString::fromUtf8(m_process->readAllStandardError());
                    m_process->deleteLater();
                    m_process = nullptr;

                    if (exitCode != 0) {
                        done(false, {}, "El instalador de Forge fallo: " + stderrOut);
                        return;
                    }

                    const QString forgeId = QString("%1-forge-%2").arg(mcVersion, forgeVersion);
                    const QString jsonPath =
                        QString("%1/%2/%2.json").arg(Paths::versionsMetaDir(), forgeId);
                    QFile jf(jsonPath);
                    if (!jf.open(QIODevice::ReadOnly)) {
                        done(false, {}, "Instalacion de Forge completa pero no se encontro " + jsonPath);
                        return;
                    }
                    auto childJson = QJsonDocument::fromJson(jf.readAll()).object();
                    ResolvedVersion child = VersionJson::parse(childJson);
                    ResolvedVersion merged = VersionJson::mergeChildOverParent(child, vanilla);
                    done(true, merged, {});
                });

        QProcess *procPtr = m_process;
        connect(procPtr, &QProcess::errorOccurred, this, [procPtr, done](QProcess::ProcessError) {
            done(false, {}, "No se pudo ejecutar Java para el instalador de Forge: " + procPtr->errorString());
        });

        m_process->start();
    });
}
