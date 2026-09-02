#include "SettingsPage.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QDesktopServices>
#include <QIcon>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

SettingsPage::SettingsPage(Settings *settings, GitHubUpdater *updater, QWidget *parent)
    : QWidget(parent), m_settings(settings), m_updater(updater) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(16);

    auto *title = new QLabel("Ajustes");
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto *form = new QFormLayout;

    auto *javaRow = new QWidget;
    auto *javaLayout = new QHBoxLayout(javaRow);
    javaLayout->setContentsMargins(0, 0, 0, 0);
    m_javaPath = new QLineEdit(settings->javaPath());
    m_javaPath->setPlaceholderText("java (usar el del PATH)");
    auto *browseBtn = new QPushButton("Elegir...");
    javaLayout->addWidget(m_javaPath);
    javaLayout->addWidget(browseBtn);
    form->addRow("Ruta de Java:", javaRow);

    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "Seleccionar ejecutable de Java");
        if (!path.isEmpty()) {
            m_javaPath->setText(path);
            m_settings->setJavaPath(path);
        }
    });
    connect(m_javaPath, &QLineEdit::editingFinished, this,
            [this]() { m_settings->setJavaPath(m_javaPath->text()); });

    m_memory = new QSpinBox;
    m_memory->setRange(1024, 32768);
    m_memory->setSingleStep(512);
    m_memory->setSuffix(" MB");
    m_memory->setValue(settings->defaultMemoryMb());
    connect(m_memory, &QSpinBox::valueChanged, this,
            [this](int v) { m_settings->setDefaultMemoryMb(v); });
    form->addRow("Memoria asignada:", m_memory);

    m_curseForgeKey = new QLineEdit(settings->curseForgeApiKey());
    m_curseForgeKey->setPlaceholderText("Obtene la tuya en console.curseforge.com");
    connect(m_curseForgeKey, &QLineEdit::editingFinished, this,
            [this]() { m_settings->setCurseForgeApiKey(m_curseForgeKey->text()); });
    form->addRow("CurseForge API Key:", m_curseForgeKey);

    m_closeOnLaunch = new QCheckBox("Minimizar el launcher al iniciar el juego");
    m_closeOnLaunch->setChecked(settings->closeOnLaunch());
    connect(m_closeOnLaunch, &QCheckBox::toggled, this,
            [this](bool v) { m_settings->setCloseOnLaunch(v); });
    form->addRow("", m_closeOnLaunch);

    layout->addLayout(form);

    auto *updateRow = new QHBoxLayout;
    auto *checkBtn = new QPushButton(QIcon(":/icons/accent/refresh.svg"), "  Buscar actualizaciones");
    checkBtn->setProperty("accent", true);
    checkBtn->setCursor(Qt::PointingHandCursor);
    m_updateStatus = new QLabel(QString("Version actual: %1").arg(APP_VERSION));
    m_updateStatus->setObjectName("pageSubtitle");
    updateRow->addWidget(checkBtn);
    updateRow->addWidget(m_updateStatus, 1);
    layout->addLayout(updateRow);

    connect(checkBtn, &QPushButton::clicked, this, [this]() {
        m_updateStatus->setText("Buscando actualizaciones...");
        m_updater->checkForUpdates();
    });
    connect(m_updater, &GitHubUpdater::upToDate, this,
            [this]() { m_updateStatus->setText(QString("Estas al dia (v%1)").arg(APP_VERSION)); });
    connect(m_updater, &GitHubUpdater::updateAvailable, this,
            [this](const QString &version, const QString &releaseUrl, const QString &, const QString &) {
                m_updateStatus->setText(QString("Nueva version disponible: v%1").arg(version));
                QDesktopServices::openUrl(QUrl(releaseUrl));
            });
    connect(m_updater, &GitHubUpdater::error, this,
            [this](const QString &err) { m_updateStatus->setText("Error al buscar actualizaciones: " + err); });

    layout->addStretch();
}
