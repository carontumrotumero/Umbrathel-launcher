#include "MainWindow.h"
#include "pages/HomePage.h"
#include "pages/InstancesPage.h"
#include "pages/ContentBrowserPage.h"
#include "pages/AccountsPage.h"
#include "pages/SettingsPage.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>

#ifndef APP_NAME
#define APP_NAME "Umbrathel Launcher"
#endif

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle(APP_NAME);
    resize(1100, 720);

    auto *central = new QWidget;
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_sidebar = new QListWidget;
    m_sidebar->setFixedWidth(180);
    m_sidebar->addItem("Inicio");
    m_sidebar->addItem("Instancias");
    m_sidebar->addItem("Mods");
    m_sidebar->addItem("Shaders");
    m_sidebar->addItem("Resource Packs");
    m_sidebar->addItem("Cuentas");
    m_sidebar->addItem("Ajustes");

    auto *rightPane = new QWidget;
    auto *rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    m_updateBanner = new QLabel;
    m_updateBanner->setStyleSheet("background: #2d6a4f; color: white; padding: 6px 12px;");
    m_updateBanner->setVisible(false);
    rightLayout->addWidget(m_updateBanner);

    m_stack = new QStackedWidget;
    rightLayout->addWidget(m_stack, 1);

    root->addWidget(m_sidebar);
    root->addWidget(rightPane, 1);
    setCentralWidget(central);

    m_homePage = new HomePage(&m_accounts, &m_instances);
    m_instancesPage = new InstancesPage(&m_instances, &m_accounts, &m_settings);
    m_modsPage = new ContentBrowserPage("mod", &m_instances, &m_content, &m_settings);
    m_shadersPage = new ContentBrowserPage("shader", &m_instances, &m_content, &m_settings);
    m_resourcePacksPage = new ContentBrowserPage("resourcepack", &m_instances, &m_content, &m_settings);
    m_accountsPage = new AccountsPage(&m_accounts);
    m_settingsPage = new SettingsPage(&m_settings, &m_updater);

    m_stack->addWidget(m_homePage);
    m_stack->addWidget(m_instancesPage);
    m_stack->addWidget(m_modsPage);
    m_stack->addWidget(m_shadersPage);
    m_stack->addWidget(m_resourcePacksPage);
    m_stack->addWidget(m_accountsPage);
    m_stack->addWidget(m_settingsPage);

    connect(m_sidebar, &QListWidget::currentRowChanged, m_stack, &QStackedWidget::setCurrentIndex);
    m_sidebar->setCurrentRow(0);

    connect(m_homePage, &HomePage::goToInstances, this, [this]() { m_sidebar->setCurrentRow(1); });
    connect(m_homePage, &HomePage::goToAccounts, this, [this]() { m_sidebar->setCurrentRow(5); });

    connect(&m_updater, &GitHubUpdater::updateAvailable, this,
            [this](const QString &version, const QString &, const QString &, const QString &) {
                m_updateBanner->setText(QString("Hay una nueva version disponible: v%1  —  revisa Ajustes")
                                             .arg(version));
                m_updateBanner->setVisible(true);
            });

    checkUpdatesOnStartup();
}

void MainWindow::checkUpdatesOnStartup() {
    m_updater.checkForUpdates();
}
