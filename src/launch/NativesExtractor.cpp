#include "NativesExtractor.h"
#include <QProcess>
#include <QDir>
#include <QFileInfo>

namespace NativesExtractor {

static bool extractOne(const QString &jarPath, const QString &destDir, QString *errorOut) {
    QDir().mkpath(destDir);
    QProcess proc;

#if defined(Q_OS_WIN)
    proc.setProgram("powershell.exe");
    proc.setArguments({"-NoProfile", "-NonInteractive", "-Command",
                        QString("Expand-Archive -LiteralPath '%1' -DestinationPath '%2' -Force")
                            .arg(jarPath, destDir)});
#else
    proc.setProgram("unzip");
    proc.setArguments({"-o", "-q", jarPath, "-d", destDir});
#endif

    proc.start();
    if (!proc.waitForStarted(5000) || !proc.waitForFinished(30000)) {
        if (errorOut) *errorOut = "No se pudo ejecutar la herramienta de extraccion (" + proc.errorString() + ")";
        return false;
    }
    if (proc.exitCode() != 0) {
        if (errorOut) *errorOut = QString::fromUtf8(proc.readAllStandardError());
        return false;
    }
    return true;
}

bool extractAll(const ResolvedVersion &version, const QString &librariesDir, const QString &destDir,
                 QString *errorOut) {
    QDir().mkpath(destDir);
    for (const auto &lib : version.libraries) {
        if (!lib.hasNatives || lib.nativesPath.isEmpty()) continue;
        const QString jar = librariesDir + "/" + lib.nativesPath;
        if (!QFileInfo::exists(jar)) continue;
        if (!extractOne(jar, destDir, errorOut)) return false;
    }
    return true;
}

} // namespace NativesExtractor
