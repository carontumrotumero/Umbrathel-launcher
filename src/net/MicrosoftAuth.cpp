#include "MicrosoftAuth.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

static const char *kScope = "XboxLive.signin offline_access";

MicrosoftAuth::MicrosoftAuth(QObject *parent) : QObject(parent) {
    m_pollTimer.setSingleShot(false);
    connect(&m_pollTimer, &QTimer::timeout, this, &MicrosoftAuth::pollToken);
}

void MicrosoftAuth::emitProgress(const QString &stage, const QString &message, const QString &userCode,
                                  const QString &verificationUri) {
    emit progress(stage, message, userCode, verificationUri);
}

void MicrosoftAuth::start() {
    m_cancelled = false;
    if (m_clientId.trimmed().isEmpty()) {
        emit failure("Falta configurar el Microsoft Client ID en Ajustes (es gratis, "
                     "ver instrucciones en el README, seccion 'Login con Microsoft')");
        return;
    }
    requestDeviceCode();
}

void MicrosoftAuth::cancel() {
    m_cancelled = true;
    m_pollTimer.stop();
}

void MicrosoftAuth::requestDeviceCode() {
    emitProgress("device_code", "Solicitando codigo de dispositivo...", {}, {});

    QUrlQuery q;
    q.addQueryItem("client_id", m_clientId);
    q.addQueryItem("scope", kScope);

    QNetworkRequest req(QUrl("https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    auto *reply = m_nam.post(req, q.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit failure(QString("No se pudo iniciar login: %1").arg(reply->errorString()));
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        m_deviceCode = obj["device_code"].toString();
        m_pollIntervalSec = qMax(1, obj["interval"].toInt(5));
        m_pollDeadlineMs = QDateTime::currentMSecsSinceEpoch() + obj["expires_in"].toInt(900) * 1000;

        emitProgress("device_code", obj["message"].toString(), obj["user_code"].toString(),
                     obj["verification_uri"].toString());

        m_pollTimer.start(m_pollIntervalSec * 1000);
    });
}

void MicrosoftAuth::pollToken() {
    if (m_cancelled) return;
    if (QDateTime::currentMSecsSinceEpoch() > m_pollDeadlineMs) {
        m_pollTimer.stop();
        emit failure("Tiempo de espera agotado para el login de Microsoft");
        return;
    }

    QUrlQuery q;
    q.addQueryItem("grant_type", "urn:ietf:params:oauth:grant-type:device_code");
    q.addQueryItem("client_id", m_clientId);
    q.addQueryItem("device_code", m_deviceCode);

    QNetworkRequest req(QUrl("https://login.microsoftonline.com/consumers/oauth2/v2.0/token"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    auto *reply = m_nam.post(req, q.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();

        if (reply->error() != QNetworkReply::NoError) {
            const QString code = obj["error"].toString();
            if (code == "authorization_pending") return; // keep polling
            m_pollTimer.stop();
            if (code == "authorization_declined" || code == "expired_token" || code == "bad_verification_code") {
                emit failure(QString("Login cancelado/expirado (%1)").arg(code));
            } else {
                emit failure(QString("Error de autenticacion: %1").arg(reply->errorString()));
            }
            return;
        }

        m_pollTimer.stop();
        onMsToken(obj);
    });
}

void MicrosoftAuth::onMsToken(const QJsonObject &tokenObj) {
    m_refreshTokenPending = tokenObj["refresh_token"].toString();
    emitProgress("xbox_live", "Autenticando con Xbox Live...", {}, {});
    authenticateXboxLive(tokenObj["access_token"].toString());
}

void MicrosoftAuth::refresh(const QString &msRefreshToken) {
    m_cancelled = false;
    QUrlQuery q;
    q.addQueryItem("grant_type", "refresh_token");
    q.addQueryItem("client_id", m_clientId);
    q.addQueryItem("refresh_token", msRefreshToken);
    q.addQueryItem("scope", kScope);

    QNetworkRequest req(QUrl("https://login.microsoftonline.com/consumers/oauth2/v2.0/token"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    auto *reply = m_nam.post(req, q.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit failure(QString("No se pudo refrescar la sesion: %1").arg(reply->errorString()));
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        onMsToken(obj);
    });
}

void MicrosoftAuth::authenticateXboxLive(const QString &msAccessToken) {
    QJsonObject body{
        {"Properties", QJsonObject{{"AuthMethod", "RPS"},
                                    {"SiteName", "user.auth.xboxlive.com"},
                                    {"RpsTicket", QString("d=%1").arg(msAccessToken)}}},
        {"RelyingParty", "http://auth.xboxlive.com"},
        {"TokenType", "JWT"}};

    QNetworkRequest req(QUrl("https://user.auth.xboxlive.com/user/authenticate"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    auto *reply = m_nam.post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit failure(QString("Fallo autenticacion Xbox Live: %1").arg(reply->errorString()));
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        const QString token = obj["Token"].toString();
        const QString uhs = obj["DisplayClaims"].toObject()["xui"].toArray()[0].toObject()["uhs"].toString();
        emitProgress("xsts", "Obteniendo token XSTS...", {}, {});
        authenticateXsts(token, uhs);
    });
}

void MicrosoftAuth::authenticateXsts(const QString &xblToken, const QString &uhs) {
    QJsonObject body{{"Properties", QJsonObject{{"SandboxId", "RETAIL"}, {"UserTokens", QJsonArray{xblToken}}}},
                      {"RelyingParty", "rp://api.minecraftservices.com/"},
                      {"TokenType", "JWT"}};

    QNetworkRequest req(QUrl("https://xsts.auth.xboxlive.com/xsts/authorize"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    auto *reply = m_nam.post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply, uhs]() {
        reply->deleteLater();
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply->error() != QNetworkReply::NoError) {
            qint64 xErr = static_cast<qint64>(obj["XErr"].toDouble());
            QString msg = "Fallo autenticacion XSTS";
            if (xErr == 2148916233) msg = "Esta cuenta Microsoft no tiene perfil de Xbox. Cree uno en xbox.com";
            else if (xErr == 2148916235) msg = "Xbox Live no esta disponible en tu region";
            else if (xErr == 2148916238) msg = "Cuenta infantil: necesita estar en un grupo familiar";
            emit failure(msg);
            return;
        }
        const QString token = obj["Token"].toString();
        emitProgress("minecraft", "Iniciando sesion en Minecraft...", {}, {});
        loginWithXbox(uhs, token);
    });
}

void MicrosoftAuth::loginWithXbox(const QString &uhs, const QString &xstsToken) {
    QJsonObject body{{"identityToken", QString("XBL3.0 x=%1;%2").arg(uhs, xstsToken)}};

    QNetworkRequest req(QUrl("https://api.minecraftservices.com/authentication/login_with_xbox"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    auto *reply = m_nam.post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit failure(QString("Fallo login Minecraft: %1").arg(reply->errorString()));
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        checkEntitlements(obj["access_token"].toString());
    });
}

void MicrosoftAuth::checkEntitlements(const QString &mcAccessToken) {
    QNetworkRequest req(QUrl("https://api.minecraftservices.com/entitlements/mcstore"));
    req.setRawHeader("Authorization", QString("Bearer %1").arg(mcAccessToken).toUtf8());

    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, mcAccessToken]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit failure(QString("No se pudo verificar la licencia: %1").arg(reply->errorString()));
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        if (obj["items"].toArray().isEmpty()) {
            emit failure("Esta cuenta no tiene una licencia de Minecraft Java Edition");
            return;
        }
        emitProgress("profile", "Cargando perfil...", {}, {});
        fetchProfile(mcAccessToken);
    });
}

void MicrosoftAuth::fetchProfile(const QString &mcAccessToken) {
    QNetworkRequest req(QUrl("https://api.minecraftservices.com/minecraft/profile"));
    req.setRawHeader("Authorization", QString("Bearer %1").arg(mcAccessToken).toUtf8());

    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, mcAccessToken]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit failure(QString("No se pudo cargar el perfil: %1").arg(reply->errorString()));
            return;
        }
        auto obj = QJsonDocument::fromJson(reply->readAll()).object();

        Account acc;
        acc.uuid = obj["id"].toString();
        acc.username = obj["name"].toString();
        for (const auto &s : obj["skins"].toArray()) {
            auto so = s.toObject();
            if (so["state"].toString() == "ACTIVE") { acc.skinUrl = so["url"].toString(); break; }
        }
        acc.accessToken = mcAccessToken;
        acc.msRefreshToken = m_refreshTokenPending;
        acc.expiresAtMs = QDateTime::currentMSecsSinceEpoch() + 24LL * 3600 * 1000;

        emitProgress("done", QString("Sesion iniciada como %1").arg(acc.username), {}, {});
        emit success(acc);
    });
}
