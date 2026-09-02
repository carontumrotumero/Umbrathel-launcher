#pragma once
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include "../../core/AccountManager.h"
#include "../../core/InstanceManager.h"

class HomePage : public QWidget {
    Q_OBJECT
public:
    HomePage(AccountManager *accounts, InstanceManager *instances, QWidget *parent = nullptr);

signals:
    void goToInstances();
    void goToAccounts();

private:
    void refresh();
    AccountManager *m_accounts;
    InstanceManager *m_instances;
    QLabel *m_greeting;
    QLabel *m_avatarDot;
    QListWidget *m_recent;
};
