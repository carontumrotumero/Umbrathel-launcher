#include "MainWindow.h"
#include "pages/HomePage.h"
#include "pages/InstancesPage.h"
#include "pages/ContentBrowserPage.h"
#include "pages/AccountsPage.h"
#include "pages/SettingsPage.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QPixmap>
#include <QSize>
#include <QFrame>

#ifndef APP_NAME
#define APP_NAME "Voxelix"
#endif

static QListWidgetItem *addNavItem(QListWidget *list, const QString &iconName, const QString &text) {
    auto *item = new QListWidgetItem(QIcon(QString(":/icons/%1.svg").arg(iconName)), text);
    list->addItem(item);
    return item;
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle(APP_NAME);
    resize(1180, 740);
    setMinimumSize(920, 600);

    auto *central = new QWidget;
    central->setObjectName("rootShell");
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *sidebarPanel = new QWidget;
    sidebarPanel->setObjectName("sidebarPanel");
    sidebarPanel->setFixedWidth(212);
    auto *sidebarLayout = new QVBoxLayout(sidebarPanel);
    sidebarLayout->setContentsMargins(18, 20, 18, 16);
    sidebarLayout->setSpacing(14);

    auto *brandRow = new QHBoxLayout;
    brandRow->setSpacing(10);
    auto *brandIcon = new QLabel;
    brandIcon->setPixmap(QPixmap(":/icons/app-icon.png")
                              .scaled(34, 34, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    auto *brandText = new QVBoxLayout;
    brandText->setSpacing(0);
    auto *brandTitle = new QLabel("Voxelix");
    brandTitle->setObjectName("brandTitle");
    auto *brandSubtitle = new QLabel("LAUNCHER");
    brandSubtitle->setObjectName("brandSubtitle");
    brandText->addWidget(brandTitle);
    brandText->addWidget(brandSubtitle);
    brandRow->addWidget(brandIcon);
    brandRow->addLayout(brandText);
    brandRow->addStretch();
    sidebarLayout->addLayout(brandRow);

    m_sidebar = new QListWidget;
    m_sidebar->setObjectName("sidebar");
    m_sidebar->setIconSize(QSize(18, 18));
    m_sidebar->setFrameShape(QFrame::NoFrame);
    m_sidebar->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    addNavItem(m_sidebar, "home", "Inicio");
    addNavItem(m_sidebar, "instances", "Instancias");
    addNavItem(m_sidebar, "mods", "Mods");
    addNavItem(m_sidebar, "shaders", "Shaders");
    addNavItem(m_sidebar, "resourcepacks", "Resource Packs");
    addNavItem(m_sidebar, "accounts", "Cuentas");
    addNavItem(m_sidebar, "settings", "Ajustes");
    sidebarLayout->addWidget(m_sidebar, 1);

    auto *rightPane = new QWidget;
    auto *rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    m_updateBanner = new QLabel;
    m_updateBanner->setObjectName("updateBanner");
    m_updateBanner->setVisible(false);
    rightLayout->addWidget(m_updateBanner);

    m_stack = new QStackedWidget;
    rightLayout->addWidget(m_stack, 1);

    root->addWidget(sidebarPanel);
    root->addWidget(rightPane, 1);
    setCentralWidget(central);

    m_homePage = new HomePage(&m_accounts, &m_instances);
    m_instancesPage = new InstancesPage(&m_instances, &m_accounts, &m_settings);
    m_modsPage = new ContentBrowserPage("mod", &m_instances, &m_content, &m_settings);
    m_shadersPage = new ContentBrowserPage("shader", &m_instances, &m_content, &m_settings);
    m_resourcePacksPage = new ContentBrowserPage("resourcepack", &m_instances, &m_content, &m_settings);
    m_accountsPage = new AccountsPage(&m_accounts, &m_settings);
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
    connect(m_accountsPage, &AccountsPage::goToSettingsRequested, this,
            [this]() { m_sidebar->setCurrentRow(6); });

    connect(&m_updater, &GitHubUpdater::updateAvailable, this,
            [this](const QString &version, const QString &, const QString &, const QString &) {
                m_updateBanner->setText(QString("✨  Hay una nueva version disponible: v%1 — revisa Ajustes")
                                             .arg(version));
                m_updateBanner->setVisible(true);
            });

    checkUpdatesOnStartup();
}

void MainWindow::checkUpdatesOnStartup() {
    m_updater.checkForUpdates();
}
