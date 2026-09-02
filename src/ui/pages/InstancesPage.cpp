#include "InstancesPage.h"
#include "../widgets/NewInstanceDialog.h"
#include "../../launch/MinecraftInstaller.h"
#include "../../launch/ForgeInstaller.h"
#include "../../core/Paths.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QDateTime>
#include <QIcon>
#include <QSize>

InstancesPage::InstancesPage(InstanceManager *instances, AccountManager *accounts, Settings *settings,
                              QWidget *parent)
    : QWidget(parent), m_instances(instances), m_accounts(accounts), m_settings(settings) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(14);

    auto *title = new QLabel("Instancias");
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(8);
    auto *newBtn = new QPushButton(QIcon(":/icons/instances.svg"), "  Nueva instancia");
    m_launchBtn = new QPushButton(QIcon(":/icons/accent/play.svg"), "  Jugar");
    m_launchBtn->setProperty("accent", true);
    m_launchBtn->setCursor(Qt::PointingHandCursor);
    auto *deleteBtn = new QPushButton(QIcon(":/icons/trash.svg"), "  Eliminar");
    deleteBtn->setProperty("danger", true);
    auto *folderBtn = new QPushButton(QIcon(":/icons/folder.svg"), "  Abrir carpeta");
    topRow->addWidget(newBtn);
    topRow->addWidget(m_launchBtn);
    topRow->addWidget(deleteBtn);
    topRow->addWidget(folderBtn);
    topRow->addStretch();
    layout->addLayout(topRow);

    auto *splitter = new QSplitter(Qt::Vertical);
    m_list = new QListWidget;
    m_list->setIconSize(QSize(20, 20));
    m_log = new QPlainTextEdit;
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(5000);
    splitter->addWidget(m_list);
    splitter->addWidget(m_log);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);
    layout->addWidget(splitter, 1);

    m_progress = new QProgressBar;
    m_progress->setVisible(false);
    layout->addWidget(m_progress);

    m_statusLabel = new QLabel;
    layout->addWidget(m_statusLabel);

    connect(newBtn, &QPushButton::clicked, this, &InstancesPage::onNewInstance);
    connect(m_launchBtn, &QPushButton::clicked, this, &InstancesPage::onLaunch);
    connect(deleteBtn, &QPushButton::clicked, this, &InstancesPage::onDelete);
    connect(folderBtn, &QPushButton::clicked, this, &InstancesPage::onOpenFolder);

    m_launcher = new GameLauncher(this);
    connect(m_launcher, &GameLauncher::logLine, this, [this](const QString &line, bool) {
        m_log->appendPlainText(line.trimmed());
    });
    connect(m_launcher, &GameLauncher::started, this, [this]() {
        setBusy(false, "Minecraft en ejecucion");
        if (m_settings->closeOnLaunch()) window()->showMinimized();
    });
    connect(m_launcher, &GameLauncher::finished, this, [this](int exitCode) {
        m_statusLabel->setText(QString("Minecraft se cerro (codigo %1)").arg(exitCode));
    });
    connect(m_launcher, &GameLauncher::launchError, this, [this](const QString &err) {
        setBusy(false);
        QMessageBox::warning(this, "Error al lanzar", err);
    });

    refreshList();
}

void InstancesPage::refreshList() {
    m_list->clear();
    for (const auto &inst : m_instances->instances()) {
        QString label = QString("%1  —  %2 %3").arg(inst.name, inst.mcVersion, modLoaderToString(inst.loader));
        auto *item = new QListWidgetItem(QIcon(":/icons/instances.svg"), label);
        item->setData(Qt::UserRole, inst.id);
        m_list->addItem(item);
    }
}

void InstancesPage::onNewInstance() {
    NewInstanceDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;
    if (dlg.instanceName().isEmpty() || dlg.mcVersion().isEmpty()) {
        QMessageBox::warning(this, "Datos incompletos", "Ingresa un nombre y elegi una version");
        return;
    }
    m_instances->create(dlg.instanceName(), dlg.mcVersion(), dlg.loader(), dlg.loaderVersion());
    refreshList();
}

void InstancesPage::onDelete() {
    auto *item = m_list->currentItem();
    if (!item) return;
    if (QMessageBox::question(this, "Eliminar instancia", "Se borrara la configuracion de esta instancia (los "
                                                            "archivos del mundo quedan en disco). Continuar?") !=
        QMessageBox::Yes)
        return;
    m_instances->remove(item->data(Qt::UserRole).toString());
    refreshList();
}

void InstancesPage::onOpenFolder() {
    auto *item = m_list->currentItem();
    if (!item) return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(Paths::instanceMinecraftDir(item->data(Qt::UserRole).toString())));
}

void InstancesPage::setBusy(bool busy, const QString &status) {
    m_launchBtn->setEnabled(!busy);
    m_progress->setVisible(busy);
    if (busy) m_progress->setRange(0, 0);
    if (!status.isEmpty()) m_statusLabel->setText(status);
}

void InstancesPage::onLaunch() {
    auto *item = m_list->currentItem();
    if (!item) {
        QMessageBox::information(this, "Elegi una instancia", "Selecciona una instancia de la lista");
        return;
    }
    Instance *inst = m_instances->find(item->data(Qt::UserRole).toString());
    if (!inst) return;

    Account *acc = m_accounts->activeAccount();
    if (!acc) {
        QMessageBox::information(this, "Inicia sesion", "Anda a la pestana Cuentas e inicia sesion con Microsoft "
                                                          "antes de jugar");
        return;
    }

    m_log->clear();
    setBusy(true, "Preparando instalacion...");

    auto *installer = new MinecraftInstaller(this);
    connect(installer, &MinecraftInstaller::stage, this, [this](const QString &s) { m_statusLabel->setText(s); });
    connect(installer, &MinecraftInstaller::progress, this, [this](int cur, int total) {
        if (total > 0) {
            m_progress->setRange(0, total);
            m_progress->setValue(cur);
        }
    });

    const Instance instCopy = *inst;
    installer->installForInstance(instCopy, [this, installer, instCopy](bool ok, const ResolvedVersion &version,
                                                                          const QString &err) {
        installer->deleteLater();
        if (!ok) {
            setBusy(false);
            QMessageBox::warning(this, "Error de instalacion", err);
            return;
        }

        if (instCopy.loader == ModLoader::Forge) {
            if (instCopy.loaderVersion.trimmed().isEmpty()) {
                setBusy(false);
                QMessageBox::warning(this, "Falta version de Forge",
                                      "Esta instancia no tiene una version de Forge asignada. Elimina y crea de "
                                      "nuevo la instancia eligiendo una version del loader.");
                return;
            }
            setBusy(true, "Instalando Forge...");
            auto *forge = new ForgeInstaller(this);
            connect(forge, &ForgeInstaller::stage, this, [this](const QString &s) { m_statusLabel->setText(s); });
            forge->install(instCopy, version, instCopy.loaderVersion, m_settings->javaPath(),
                           [this, forge, instCopy](bool fok, const ResolvedVersion &merged, const QString &ferr) {
                               forge->deleteLater();
                               if (!fok) {
                                   setBusy(false);
                                   QMessageBox::warning(this, "Error instalando Forge", ferr);
                                   return;
                               }
                               startGame(instCopy, merged);
                           });
            return;
        }

        startGame(instCopy, version);
    });
}

void InstancesPage::startGame(const Instance &inst, const ResolvedVersion &version) {
    Account *acc = m_accounts->activeAccount();
    if (!acc) {
        setBusy(false);
        return;
    }
    setBusy(true, "Iniciando Minecraft...");
    m_instances->touchLastPlayed(inst.id);
    int memory = inst.memoryMb > 0 ? inst.memoryMb : m_settings->defaultMemoryMb();
    m_launcher->launch(inst, version, *acc, m_settings->javaPath(), memory);
}
