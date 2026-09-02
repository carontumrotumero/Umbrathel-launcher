#include "Settings.h"
#include "Paths.h"
#include "JsonStore.h"
#include <QJsonObject>

Settings::Settings(QObject *parent) : QObject(parent) {
    load();
}

void Settings::load() {
    QJsonObject o = JsonStore::read(Paths::settingsFile());
    m_javaPath = o["javaPath"].toString();
    m_defaultMemoryMb = o["defaultMemoryMb"].toInt(4096);
    m_curseForgeApiKey = o["curseForgeApiKey"].toString();
    m_microsoftClientId = o["microsoftClientId"].toString();
    m_closeOnLaunch = o["closeOnLaunch"].toBool(false);
}

void Settings::save() {
    QJsonObject o;
    o["javaPath"] = m_javaPath;
    o["defaultMemoryMb"] = m_defaultMemoryMb;
    o["curseForgeApiKey"] = m_curseForgeApiKey;
    o["microsoftClientId"] = m_microsoftClientId;
    o["closeOnLaunch"] = m_closeOnLaunch;
    JsonStore::write(Paths::settingsFile(), o);
}
