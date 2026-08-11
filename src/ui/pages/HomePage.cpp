#include "HomePage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <algorithm>

HomePage::HomePage(AccountManager *accounts, InstanceManager *instances, QWidget *parent)
    : QWidget(parent), m_accounts(accounts), m_instances(instances) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(16);

    auto *title = new QLabel("Umbrathel Launcher");
    title->setStyleSheet("font-size: 28px; font-weight: 700;");
    layout->addWidget(title);

    m_greeting = new QLabel;
    m_greeting->setStyleSheet("font-size: 14px; color: #aaa;");
    layout->addWidget(m_greeting);

    auto *btnRow = new QHBoxLayout;
    auto *playBtn = new QPushButton("Ir a Instancias");
    auto *accBtn = new QPushButton("Cuentas");
    connect(playBtn, &QPushButton::clicked, this, &HomePage::goToInstances);
    connect(accBtn, &QPushButton::clicked, this, &HomePage::goToAccounts);
    btnRow->addWidget(playBtn);
    btnRow->addWidget(accBtn);
    btnRow->addStretch();
    layout->addLayout(btnRow);

    auto *recentTitle = new QLabel("Instancias recientes");
    recentTitle->setStyleSheet("font-size: 16px; font-weight: 600; margin-top: 12px;");
    layout->addWidget(recentTitle);

    m_recent = new QLabel;
    m_recent->setWordWrap(true);
    layout->addWidget(m_recent);

    layout->addStretch();

    connect(accounts, &AccountManager::accountsChanged, this, &HomePage::refresh);
    connect(instances, &InstanceManager::instancesChanged, this, &HomePage::refresh);
    refresh();
}

void HomePage::refresh() {
    Account *acc = m_accounts->activeAccount();
    m_greeting->setText(acc ? QString("Sesion activa: %1").arg(acc->username)
                             : "No hay sesion activa. Anda a Cuentas para iniciar sesion.");

    auto list = m_instances->instances();
    std::sort(list.begin(), list.end(),
              [](const Instance &a, const Instance &b) { return a.lastPlayedAt > b.lastPlayedAt; });

    if (list.isEmpty()) {
        m_recent->setText("Todavia no creaste ninguna instancia.");
        return;
    }
    QStringList lines;
    for (int i = 0; i < qMin(5, list.size()); ++i)
        lines << QString("• %1 (%2 %3)").arg(list[i].name, list[i].mcVersion, modLoaderToString(list[i].loader));
    m_recent->setText(lines.join('\n'));
}
