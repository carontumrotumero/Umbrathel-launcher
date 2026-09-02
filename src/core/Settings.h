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

    // ID que se usa en el login: el que puso el usuario, o el incluido en el build si no
    // puso ninguno (ver DEFAULT_MS_CLIENT_ID en CMakeLists.txt).
    QString microsoftClientId() const;
    // Solo el override manual del usuario (para mostrar/editar en Ajustes).
    QString userMicrosoftClientId() const { return m_microsoftClientId; }
    void setMicrosoftClientId(const QString &id) { m_microsoftClientId = id; save(); }
    static bool hasBuiltInMicrosoftClientId();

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
