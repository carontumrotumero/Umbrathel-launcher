#include "HomePage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPixmap>
#include <QIcon>
#include <QSize>
#include <QFrame>
#include <QAbstractItemView>
#include <algorithm>

HomePage::HomePage(AccountManager *accounts, InstanceManager *instances, QWidget *parent)
    : QWidget(parent), m_accounts(accounts), m_instances(instances) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(36, 36, 36, 28);
    layout->setSpacing(6);

    auto *heroRow = new QHBoxLayout;
    heroRow->setSpacing(16);
    auto *logo = new QLabel;
    logo->setPixmap(QPixmap(":/icons/app-icon.png").scaled(56, 56, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    auto *heroText = new QVBoxLayout;
    heroText->setSpacing(2);
    auto *title = new QLabel("Umbrathel Launcher");
    title->setObjectName("heroTitle");
    m_greeting = new QLabel;
    m_greeting->setObjectName("pageSubtitle");
    heroText->addWidget(title);
    heroText->addWidget(m_greeting);
    heroRow->addWidget(logo);
    heroRow->addLayout(heroText);
    heroRow->addStretch();
    layout->addLayout(heroRow);

    layout->addSpacing(20);

    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(10);
    auto *playBtn = new QPushButton(QIcon(":/icons/accent/instances.svg"), "  Ir a Instancias");
    playBtn->setProperty("accent", true);
    playBtn->setCursor(Qt::PointingHandCursor);
    playBtn->setMinimumHeight(38);
    auto *accBtn = new QPushButton(QIcon(":/icons/accounts.svg"), "  Cuentas");
    accBtn->setMinimumHeight(38);
    accBtn->setCursor(Qt::PointingHandCursor);
    connect(playBtn, &QPushButton::clicked, this, &HomePage::goToInstances);
    connect(accBtn, &QPushButton::clicked, this, &HomePage::goToAccounts);
    btnRow->addWidget(playBtn);
    btnRow->addWidget(accBtn);
    btnRow->addStretch();
    layout->addLayout(btnRow);

    layout->addSpacing(28);

    auto *recentTitle = new QLabel("Instancias recientes");
    recentTitle->setObjectName("sectionTitle");
    layout->addWidget(recentTitle);

    m_recent = new QListWidget;
    m_recent->setIconSize(QSize(22, 22));
    m_recent->setFrameShape(QFrame::NoFrame);
    m_recent->setSelectionMode(QAbstractItemView::NoSelection);
    m_recent->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(m_recent, 1);

    connect(accounts, &AccountManager::accountsChanged, this, &HomePage::refresh);
    connect(instances, &InstanceManager::instancesChanged, this, &HomePage::refresh);
    refresh();
}

void HomePage::refresh() {
    Account *acc = m_accounts->activeAccount();
    m_greeting->setText(acc ? QString("Conectado como %1").arg(acc->username)
                             : "Sin sesion activa — anda a Cuentas para iniciar sesion");

    auto list = m_instances->instances();
    std::sort(list.begin(), list.end(),
              [](const Instance &a, const Instance &b) { return a.lastPlayedAt > b.lastPlayedAt; });

    m_recent->clear();
    if (list.isEmpty()) {
        auto *item = new QListWidgetItem("Todavia no creaste ninguna instancia");
        item->setFlags(Qt::NoItemFlags);
        m_recent->addItem(item);
        return;
    }
    for (int i = 0; i < qMin(6, list.size()); ++i) {
        const auto &inst = list[i];
        auto *item = new QListWidgetItem(QIcon(":/icons/instances.svg"),
                                          QString("%1    ·    %2  %3")
                                              .arg(inst.name, inst.mcVersion, modLoaderToString(inst.loader)));
        m_recent->addItem(item);
    }
}
