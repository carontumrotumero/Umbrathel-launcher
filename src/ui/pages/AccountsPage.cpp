#include "AccountsPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QDesktopServices>
#include <QApplication>
#include <QClipboard>
#include <QIcon>
#include <QSize>

AccountsPage::AccountsPage(AccountManager *accounts, Settings *settings, QWidget *parent)
    : QWidget(parent), m_accounts(accounts), m_settings(settings) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(14);

    auto *title = new QLabel("Cuentas de Microsoft");
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto *clientIdHint = new QLabel(
        "Necesitas un Microsoft Client ID propio (gratis) para iniciar sesion — "
        "<a href=\"#\" style=\"color:#4fd8ec;\">configuralo en Ajustes</a>, instrucciones en el README.");
    clientIdHint->setObjectName("pageSubtitle");
    clientIdHint->setWordWrap(true);
    clientIdHint->setOpenExternalLinks(false);
    clientIdHint->setTextFormat(Qt::RichText);
    connect(clientIdHint, &QLabel::linkActivated, this, &AccountsPage::goToSettingsRequested);
    clientIdHint->setVisible(m_settings->microsoftClientId().trimmed().isEmpty());
    m_clientIdHint = clientIdHint;
    layout->addWidget(clientIdHint);

    m_loginBtn = new QPushButton(QIcon(":/icons/accent/accounts.svg"), "  Iniciar sesion con Microsoft");
    m_loginBtn->setProperty("accent", true);
    m_loginBtn->setCursor(Qt::PointingHandCursor);
    m_loginBtn->setMinimumHeight(36);
    connect(m_loginBtn, &QPushButton::clicked, this, &AccountsPage::startLogin);
    layout->addWidget(m_loginBtn);

    m_status = new QLabel;
    m_status->setWordWrap(true);
    m_status->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_status->setObjectName("pageSubtitle");
    layout->addWidget(m_status);

    m_list = new QListWidget;
    m_list->setIconSize(QSize(22, 22));
    layout->addWidget(m_list, 1);

    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    auto *setActiveBtn = new QPushButton("Usar esta cuenta");
    auto *removeBtn = new QPushButton(QIcon(":/icons/trash.svg"), "  Eliminar");
    removeBtn->setProperty("danger", true);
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

void AccountsPage::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    m_clientIdHint->setVisible(m_settings->microsoftClientId().trimmed().isEmpty());
}

void AccountsPage::refreshList() {
    m_list->clear();
    for (const auto &a : m_accounts->accounts()) {
        const bool active = a.uuid == m_accounts->activeId();
        auto *item = new QListWidgetItem(QIcon(active ? ":/icons/accent/accounts.svg" : ":/icons/accounts.svg"),
                                          active ? QString("%1  ·  activa").arg(a.username) : a.username);
        item->setData(Qt::UserRole, a.uuid);
        m_list->addItem(item);
    }
}

void AccountsPage::startLogin() {
    m_loginBtn->setEnabled(false);
    m_status->setText("Iniciando sesion...");

    m_auth = new MicrosoftAuth(this);
    m_auth->setClientId(m_settings->microsoftClientId().trimmed());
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
