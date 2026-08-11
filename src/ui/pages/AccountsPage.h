#pragma once
#include <QWidget>
#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include "../../core/AccountManager.h"
#include "../../net/MicrosoftAuth.h"

class AccountsPage : public QWidget {
    Q_OBJECT
public:
    explicit AccountsPage(AccountManager *accounts, QWidget *parent = nullptr);

signals:
    void accountsUpdated();

private:
    void refreshList();
    void startLogin();

    AccountManager *m_accounts;
    QListWidget *m_list;
    QLabel *m_status;
    QPushButton *m_loginBtn;
    MicrosoftAuth *m_auth = nullptr;
};
