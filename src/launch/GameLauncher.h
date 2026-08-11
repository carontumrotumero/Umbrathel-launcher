#pragma once
#include <QObject>
#include <QProcess>
#include "VersionJson.h"
#include "../core/Instance.h"
#include "../core/Account.h"

class GameLauncher : public QObject {
    Q_OBJECT
public:
    explicit GameLauncher(QObject *parent = nullptr);
    ~GameLauncher() override;

    void launch(const Instance &instance, const ResolvedVersion &version, const Account &account,
                const QString &javaPath, int memoryMb);
    void stop();
    bool isRunning() const;

signals:
    void logLine(const QString &line, bool isError);
    void started();
    void finished(int exitCode);
    void launchError(const QString &message);

private:
    QString buildClasspath(const ResolvedVersion &version) const;
    QStringList substituteArgs(const QStringList &args, const Instance &instance, const ResolvedVersion &version,
                                const Account &account) const;

    QProcess *m_process = nullptr;
};
