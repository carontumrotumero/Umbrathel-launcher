#pragma once
#include <QObject>
#include <QVector>
#include "Account.h"

class AccountManager : public QObject {
    Q_OBJECT
public:
    explicit AccountManager(QObject *parent = nullptr);

    const QVector<Account> &accounts() const { return m_accounts; }
    Account *activeAccount();
    QString activeId() const { return m_activeId; }

    void upsert(const Account &account);
    void remove(const QString &uuid);
    void setActive(const QString &uuid);
    void save();

signals:
    void accountsChanged();

private:
    void load();
    QVector<Account> m_accounts;
    QString m_activeId;
};
