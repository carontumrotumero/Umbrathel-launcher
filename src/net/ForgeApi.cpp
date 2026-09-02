#include "ForgeApi.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QXmlStreamReader>
#include <QVersionNumber>
#include <algorithm>

ForgeApi::ForgeApi(QObject *parent) : QObject(parent) {
    m_nam.setTransferTimeout(30000);
}

// promotions_slim.json fue dado de baja por Forge; maven-metadata.xml es la fuente
// estable (formato Maven estandar) con todos los builds publicados.
void ForgeApi::fetchVersionsFor(const QString &mcVersion, VersionsCallback cb) {
    QNetworkRequest req(QUrl("https://maven.minecraftforge.net/net/minecraftforge/forge/maven-metadata.xml"));
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [reply, mcVersion, cb]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            cb(false, {}, reply->errorString());
            return;
        }

        const QString prefix = mcVersion + "-";
        QStringList builds;
        QXmlStreamReader xml(reply->readAll());
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement() && xml.name() == QStringLiteral("version")) {
                const QString v = xml.readElementText();
                if (v.startsWith(prefix)) builds << v.mid(prefix.size());
            }
        }
        if (xml.hasError()) {
            cb(false, {}, "No se pudo leer la lista de versiones de Forge");
            return;
        }

        std::sort(builds.begin(), builds.end(), [](const QString &a, const QString &b) {
            return QVersionNumber::fromString(a) > QVersionNumber::fromString(b);
        });
        cb(true, builds, {});
    });
}
