#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QTimer>
#include <QDateTime>
#include "../core/Account.h"

// Flujo device-code de Microsoft + Xbox Live + XSTS + Minecraft Services.
// Mismo protocolo publico que usan los launchers open-source (Prism Launcher, etc).
class MicrosoftAuth : public QObject {
    Q_OBJECT
public:
    explicit MicrosoftAuth(QObject *parent = nullptr);

    void setClientId(const QString &clientId) { m_clientId = clientId; }

    void start();
    void refresh(const QString &msRefreshToken);
    void cancel();

signals:
    void progress(const QString &stage, const QString &message, const QString &userCode,
                   const QString &verificationUri);
    void success(const Account &account);
    void failure(const QString &error);

private:
    void requestDeviceCode();
    void pollToken();
    void onMsToken(const QJsonObject &tokenObj);
    void authenticateXboxLive(const QString &msAccessToken);
    void authenticateXsts(const QString &xblToken, const QString &uhs);
    void loginWithXbox(const QString &uhs, const QString &xstsToken);
    void checkEntitlements(const QString &mcAccessToken);
    void fetchProfile(const QString &mcAccessToken);
    void emitProgress(const QString &stage, const QString &message, const QString &userCode = {},
                       const QString &verificationUri = {});

    QNetworkAccessManager m_nam;
    QTimer m_pollTimer;
    QString m_clientId;
    QString m_deviceCode;
    int m_pollIntervalSec = 5;
    qint64 m_pollDeadlineMs = 0;
    QString m_refreshTokenPending;
    bool m_cancelled = false;
};
