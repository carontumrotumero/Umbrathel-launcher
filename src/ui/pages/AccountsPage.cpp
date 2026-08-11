#include "AccountsPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QDesktopServices>
#include <QApplication>
#include <QClipboard>

AccountsPage::AccountsPage(AccountManager *accounts, QWidget *parent) : QWidget(parent), m_accounts(accounts) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);

    auto *title = new QLabel("Cuentas de Microsoft");
    title->setStyleSheet("font-size: 20px; font-weight: 600;");
    layout->addWidget(title);

    m_loginBtn = new QPushButton("Iniciar sesion con Microsoft");
    connect(m_loginBtn, &QPushButton::clicked, this, &AccountsPage::startLogin);
    layout->addWidget(m_loginBtn);

    m_status = new QLabel;
    m_status->setWordWrap(true);
    m_status->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_status);

    m_list = new QListWidget;
    layout->addWidget(m_list, 1);

    auto *btnRow = new QHBoxLayout;
    auto *setActiveBtn = new QPushButton("Usar esta cuenta");
    auto *removeBtn = new QPushButton("Eliminar");
    btnRow->addWidget(setActiveBtn);
    btnRow->addWidget(removeBtn);
    btnRow->addStretch();
    layout->addLayout(btnRow);

    connect(setActiveBtn, &QPushButton::clicked, this, [this]() {
        auto *item = m_list->currentItem();
        if (!item) return;
        m_accounts->setActive(item->data(Qt::UserRole).toString());
        refreshList();
        emit accountsUpdated();
    });
    connect(removeBtn, &QPushButton::clicked, this, [this]() {
        auto *item = m_list->currentItem();
        if (!item) return;
        m_accounts->remove(item->data(Qt::UserRole).toString());
        refreshList();
        emit accountsUpdated();
    });

    refreshList();
}

void AccountsPage::refreshList() {
    m_list->clear();
    for (const auto &a : m_accounts->accounts()) {
        const bool active = a.uuid == m_accounts->activeId();
        auto *item = new QListWidgetItem(active ? QString("%1  (activa)").arg(a.username) : a.username);
        item->setData(Qt::UserRole, a.uuid);
        m_list->addItem(item);
    }
}

void AccountsPage::startLogin() {
    m_loginBtn->setEnabled(false);
    m_status->setText("Iniciando sesion...");

    m_auth = new MicrosoftAuth(this);
    connect(m_auth, &MicrosoftAuth::progress, this,
            [this](const QString &, const QString &message, const QString &userCode, const QString &verificationUri) {
                if (!userCode.isEmpty()) {
                    m_status->setText(QString("%1\n\nCodigo: %2\nURL: %3\n(codigo copiado al portapapeles, "
                                               "se abrio el navegador)")
                                           .arg(message, userCode, verificationUri));
                    QApplication::clipboard()->setText(userCode);
                    QDesktopServices::openUrl(QUrl(verificationUri));
                } else {
                    m_status->setText(message);
                }
            });
    connect(m_auth, &MicrosoftAuth::success, this, [this](const Account &account) {
        m_accounts->upsert(account);
        m_status->setText(QString("Sesion iniciada como %1").arg(account.username));
        m_loginBtn->setEnabled(true);
        refreshList();
        emit accountsUpdated();
        m_auth->deleteLater();
        m_auth = nullptr;
    });
    connect(m_auth, &MicrosoftAuth::failure, this, [this](const QString &err) {
        m_status->setText("Error: " + err);
        m_loginBtn->setEnabled(true);
        m_auth->deleteLater();
        m_auth = nullptr;
    });

    m_auth->start();
}
