#pragma once
#include <QMainWindow>
#include <QListWidget>
#include <QStackedWidget>
#include <QLabel>
#include "../core/InstanceManager.h"
#include "../core/AccountManager.h"
#include "../core/Settings.h"
#include "../core/ContentManager.h"
#include "../net/MicrosoftAuth.h"
#include "../net/GitHubUpdater.h"
#include "../net/ForgeApi.h"
#include "../net/FabricApi.h"
#include "../net/MojangApi.h"
#include "../launch/MinecraftInstaller.h"
#include "../launch/ForgeInstaller.h"
#include "../launch/GameLauncher.h"

class HomePage;
class InstancesPage;
class ContentBrowserPage;
class AccountsPage;
class SettingsPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);

private:
    void buildSidebar();
    void checkUpdatesOnStartup();

    InstanceManager m_instances;
    AccountManager m_accounts;
    Settings m_settings;
    ContentManager m_content{&m_instances};
    GitHubUpdater m_updater;

    QListWidget *m_sidebar = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_updateBanner = nullptr;

    HomePage *m_homePage = nullptr;
    InstancesPage *m_instancesPage = nullptr;
    ContentBrowserPage *m_modsPage = nullptr;
    ContentBrowserPage *m_shadersPage = nullptr;
    ContentBrowserPage *m_resourcePacksPage = nullptr;
    AccountsPage *m_accountsPage = nullptr;
    SettingsPage *m_settingsPage = nullptr;
};
