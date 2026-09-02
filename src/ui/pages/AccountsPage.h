#pragma once
#include <QWidget>
#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QShowEvent>
#include "../../core/AccountManager.h"
#include "../../core/Settings.h"
#include "../../net/MicrosoftAuth.h"

class AccountsPage : public QWidget {
    Q_OBJECT
public:
    explicit AccountsPage(AccountManager *accounts, Settings *settings, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

signals:
    void accountsUpdated();
    void goToSettingsRequested();

private:
    void refreshList();
    void startLogin();

    AccountManager *m_accounts;
    Settings *m_settings;
    QListWidget *m_list;
    QLabel *m_status;
    QLabel *m_clientIdHint;
    QPushButton *m_loginBtn;
    MicrosoftAuth *m_auth = nullptr;
};
