#pragma once
#include <QObject>
#include <QString>

class Settings : public QObject {
    Q_OBJECT
public:
    explicit Settings(QObject *parent = nullptr);

    QString javaPath() const { return m_javaPath; }
    void setJavaPath(const QString &p) { m_javaPath = p; save(); }

    int defaultMemoryMb() const { return m_defaultMemoryMb; }
    void setDefaultMemoryMb(int mb) { m_defaultMemoryMb = mb; save(); }

    QString curseForgeApiKey() const { return m_curseForgeApiKey; }
    void setCurseForgeApiKey(const QString &k) { m_curseForgeApiKey = k; save(); }

    QString microsoftClientId() const { return m_microsoftClientId; }
    void setMicrosoftClientId(const QString &id) { m_microsoftClientId = id; save(); }

    bool closeOnLaunch() const { return m_closeOnLaunch; }
    void setCloseOnLaunch(bool v) { m_closeOnLaunch = v; save(); }

    void save();

private:
    void load();
    QString m_javaPath;
    int m_defaultMemoryMb = 4096;
    QString m_curseForgeApiKey;
    QString m_microsoftClientId;
    bool m_closeOnLaunch = false;
};
