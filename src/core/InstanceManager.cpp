#include "InstanceManager.h"
#include "Paths.h"
#include "JsonStore.h"
#include <QJsonObject>
#include <QJsonArray>
#include <QUuid>
#include <QDateTime>

InstanceManager::InstanceManager(QObject *parent) : QObject(parent) {
    load();
}

void InstanceManager::load() {
    QJsonObject root = JsonStore::read(Paths::instancesFile());
    m_instances.clear();
    for (const auto &v : root["instances"].toArray()) {
        m_instances.append(Instance::fromJson(v.toObject()));
    }
}

void InstanceManager::save() {
    QJsonArray arr;
    for (const auto &i : m_instances) arr.append(i.toJson());
    QJsonObject root;
    root["instances"] = arr;
    JsonStore::write(Paths::instancesFile(), root);
    emit instancesChanged();
}

Instance *InstanceManager::find(const QString &id) {
    for (auto &i : m_instances)
        if (i.id == id) return &i;
    return nullptr;
}

Instance &InstanceManager::create(const QString &name, const QString &mcVersion, ModLoader loader,
                                   const QString &loaderVersion) {
    Instance inst;
    inst.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    inst.name = name;
    inst.mcVersion = mcVersion;
    inst.loader = loader;
    inst.loaderVersion = loaderVersion;
    inst.createdAt = QDateTime::currentMSecsSinceEpoch();
    m_instances.append(inst);
    save();
    return m_instances.last();
}

void InstanceManager::remove(const QString &id) {
    for (int i = 0; i < m_instances.size(); ++i) {
        if (m_instances[i].id == id) {
            m_instances.remove(i);
            break;
        }
    }
    save();
}

void InstanceManager::touchLastPlayed(const QString &id) {
    if (auto *inst = find(id)) {
        inst->lastPlayedAt = QDateTime::currentMSecsSinceEpoch();
        save();
    }
}
