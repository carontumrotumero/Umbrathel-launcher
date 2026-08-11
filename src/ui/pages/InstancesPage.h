#pragma once
#include <QWidget>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include "../../core/InstanceManager.h"
#include "../../core/AccountManager.h"
#include "../../core/Settings.h"
#include "../../launch/GameLauncher.h"

class InstancesPage : public QWidget {
    Q_OBJECT
public:
    InstancesPage(InstanceManager *instances, AccountManager *accounts, Settings *settings,
                  QWidget *parent = nullptr);

private:
    void refreshList();
    void onNewInstance();
    void onLaunch();
    void onDelete();
    void onOpenFolder();
    void startGame(const Instance &inst, const ResolvedVersion &version);
    void setBusy(bool busy, const QString &status = {});

    InstanceManager *m_instances;
    AccountManager *m_accounts;
    Settings *m_settings;

    QListWidget *m_list;
    QPlainTextEdit *m_log;
    QPushButton *m_launchBtn;
    QLabel *m_statusLabel;
    QProgressBar *m_progress;

    GameLauncher *m_launcher;
};
