#include "ForgeInstaller.h"
#include "../core/Paths.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QStringList>

ForgeInstaller::ForgeInstaller(QObject *parent) : QObject(parent) {
    m_nam.setTransferTimeout(60000);
}

// El log del instalador puede tener cientos de lineas (y un QMessageBox con texto asi de
// largo pierde el boton OK fuera de pantalla). Nos quedamos con el final, que es donde
// esta el error real, y agregamos una pista si huele a incompatibilidad de version de Java.
static QString summarizeInstallerOutput(const QString &output) {
    QStringList lines = output.trimmed().split('\n');
    const int maxLines = 12;
    QString tail = lines.mid(qMax(0, lines.size() - maxLines)).join('\n');
    if (tail.size() > 1500) tail = "..." + tail.right(1500);

    QString hint;
    if (output.contains("UnsupportedClassVersionError") || output.contains("NoClassDefFoundError") ||
        output.contains("has been compiled by a more recent version")) {
        hint = "\n\nEsto suele pasar cuando la version de Java instalada no es compatible "
               "(recomendado: Java 21 LTS). Cambiala en Ajustes -> Ruta de Java.";
    }
    return tail + hint;
}

void ForgeInstaller::install(const Instance &instance, const ResolvedVersion &vanilla, const QString &forgeVersion,
                              const QString &javaPath, Callback done) {
    const QString mcVersion = instance.mcVersion;

    // Si esta build de Forge ya se instalo antes (mismo cache compartido meta/), no hace
    // falta correr el instalador de nuevo cada vez que se juega esta instancia.
    const QString forgeId = QString("%1-forge-%2").arg(mcVersion, forgeVersion);
    const QString cachedJsonPath = QString("%1/%2/%2.json").arg(Paths::versionsMetaDir(), forgeId);
    QFile cachedJson(cachedJsonPath);
    if (cachedJson.open(QIODevice::ReadOnly)) {
        auto childJson = QJsonDocument::fromJson(cachedJson.readAll()).object();
        cachedJson.close();
        if (!childJson.isEmpty()) {
            ResolvedVersion child = VersionJson::parse(childJson);
            done(true, VersionJson::mergeChildOverParent(child, vanilla), {});
            return;
        }
    }

    const QString installerUrl = QString("https://maven.minecraftforge.net/net/minecraftforge/forge/%1-%2/"
                                          "forge-%1-%2-installer.jar")
                                      .arg(mcVersion, forgeVersion);

    // Se usa nuestra propia carpeta de datos (no el temp del sistema): en algunos entornos
    // sandboxeados el temp del SO es de solo lectura para el proceso hijo de Java, y el
    // instalador de Forge necesita poder escribir su propio log junto al jar.
    QString tmpDir = Paths::dataRoot() + "/forge-installers";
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

        // El instalador oficial de Forge exige que el directorio destino tenga un
        // launcher_profiles.json (el del launcher oficial de Mojang) para detectar que
        // ahi vive una instalacion valida. Como no usamos el launcher oficial, se crea
        // uno minimo si todavia no existe.
        const QString profilesPath = Paths::sharedMetaRoot() + "/launcher_profiles.json";
        if (!QFile::exists(profilesPath)) {
            QJsonObject profiles;
            profiles["profiles"] = QJsonObject();
            profiles["settings"] = QJsonObject{{"enableAdvanced", false}, {"keepLauncherOpen", false}};
            profiles["version"] = 3;
            QFile pf(profilesPath);
            if (pf.open(QIODevice::WriteOnly)) {
                pf.write(QJsonDocument(profiles).toJson());
                pf.close();
            }
        }

        emit stage("Ejecutando instalador de Forge (puede tardar unos minutos)...");
        m_process = new QProcess(this);
        // El instalador de Forge escribe su log ("installer.log") relativo al directorio
        // de trabajo del proceso. Sin esto hereda el cwd de la app (a menudo "/" al
        // abrirla normalmente en macOS), que no es escribible.
        m_process->setWorkingDirectory(QFileInfo(installerPath).absolutePath());
        m_process->setProgram(javaPath.isEmpty() ? "java" : javaPath);
        m_process->setArguments({"-jar", installerPath, "--installClient", Paths::sharedMetaRoot()});

        connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
                [this, vanilla, forgeVersion, mcVersion, done](int exitCode, QProcess::ExitStatus) {
                    QString output = QString::fromUtf8(m_process->readAllStandardOutput()) +
                                      QString::fromUtf8(m_process->readAllStandardError());
                    m_process->deleteLater();
                    m_process = nullptr;

                    if (exitCode != 0) {
                        done(false, {}, "El instalador de Forge fallo:\n" + summarizeInstallerOutput(output));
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
