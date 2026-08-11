#include "AccountManager.h"
#include "Paths.h"
#include "JsonStore.h"
#include <QJsonObject>
#include <QJsonArray>

AccountManager::AccountManager(QObject *parent) : QObject(parent) {
    load();
}

void AccountManager::load() {
    QJsonObject root = JsonStore::read(Paths::accountsFile());
    m_accounts.clear();
    for (const auto &v : root["accounts"].toArray()) m_accounts.append(Account::fromJson(v.toObject()));
    m_activeId = root["activeId"].toString();
}

void AccountManager::save() {
    QJsonArray arr;
    for (const auto &a : m_accounts) arr.append(a.toJson());
    QJsonObject root;
    root["accounts"] = arr;
    root["activeId"] = m_activeId;
    JsonStore::write(Paths::accountsFile(), root);
    emit accountsChanged();
}

Account *AccountManager::activeAccount() {
    for (auto &a : m_accounts)
        if (a.uuid == m_activeId) return &a;
    return m_accounts.isEmpty() ? nullptr : &m_accounts.first();
}

void AccountManager::upsert(const Account &account) {
    for (auto &a : m_accounts) {
        if (a.uuid == account.uuid) {
            a = account;
            if (m_activeId.isEmpty()) m_activeId = a.uuid;
            save();
            return;
        }
    }
    m_accounts.append(account);
    if (m_activeId.isEmpty()) m_activeId = account.uuid;
    save();
}

void AccountManager::remove(const QString &uuid) {
    for (int i = 0; i < m_accounts.size(); ++i) {
        if (m_accounts[i].uuid == uuid) {
            m_accounts.remove(i);
            break;
        }
    }
    if (m_activeId == uuid) m_activeId = m_accounts.isEmpty() ? QString() : m_accounts.first().uuid;
    save();
}

void AccountManager::setActive(const QString &uuid) {
    m_activeId = uuid;
    save();
}
