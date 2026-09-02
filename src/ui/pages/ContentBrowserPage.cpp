#include "ContentBrowserPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QIcon>
#include <QSize>

static QString kindTitle(const QString &kind) {
    if (kind == "shader") return "Shaders";
    if (kind == "resourcepack") return "Resource Packs";
    return "Mods";
}

static QString kindIconFile(const QString &kind) {
    if (kind == "shader") return "shaders";
    if (kind == "resourcepack") return "resourcepacks";
    return "mods";
}

ContentBrowserPage::ContentBrowserPage(const QString &kind, InstanceManager *instances, ContentManager *content,
                                        Settings *settings, QWidget *parent)
    : QWidget(parent), m_kind(kind), m_instances(instances), m_content(content), m_settings(settings) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(14);

    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(10);
    auto *titleIcon = new QLabel;
    titleIcon->setPixmap(
        QIcon(QString(":/icons/accent/%1.svg").arg(kindIconFile(kind))).pixmap(22, 22));
    auto *title = new QLabel(kindTitle(kind));
    title->setObjectName("pageTitle");
    titleRow->addWidget(titleIcon);
    titleRow->addWidget(title);
    titleRow->addStretch();
    layout->addLayout(titleRow);

    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(8);
    m_instanceCombo = new QComboBox;
    m_instanceCombo->setMinimumWidth(160);
    m_providerCombo = new QComboBox;
    m_providerCombo->addItem("Modrinth", "modrinth");
    m_providerCombo->addItem("CurseForge", "curseforge");
    m_searchBox = new QLineEdit;
    m_searchBox->setPlaceholderText(QString("Buscar %1...").arg(kindTitle(kind).toLower()));
    auto *searchBtn = new QPushButton(QIcon(":/icons/search.svg"), "  Buscar");

    auto *instLabel = new QLabel("Instancia:");
    instLabel->setObjectName("pageSubtitle");
    topRow->addWidget(instLabel);
    topRow->addWidget(m_instanceCombo);
    topRow->addWidget(m_providerCombo);
    topRow->addWidget(m_searchBox, 1);
    topRow->addWidget(searchBtn);
    layout->addLayout(topRow);

    m_results = new QListWidget;
    m_results->setIconSize(QSize(28, 28));
    layout->addWidget(m_results, 1);

    auto *installBtn = new QPushButton(QIcon(":/icons/accent/download.svg"), "  Instalar en instancia seleccionada");
    installBtn->setProperty("accent", true);
    installBtn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(installBtn);

    m_status = new QLabel;
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    connect(searchBtn, &QPushButton::clicked, this, &ContentBrowserPage::onSearch);
    connect(m_searchBox, &QLineEdit::returnPressed, this, &ContentBrowserPage::onSearch);
    connect(m_results, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) { installResult(item->data(Qt::UserRole).toInt()); });
    connect(installBtn, &QPushButton::clicked, this, [this]() {
        auto *item = m_results->currentItem();
        if (item) installResult(item->data(Qt::UserRole).toInt());
    });
    connect(m_instances, &InstanceManager::instancesChanged, this, &ContentBrowserPage::refreshInstanceCombo);

    refreshInstanceCombo();
    onSearch();
}

void ContentBrowserPage::refreshInstanceCombo() {
    QString previous = m_instanceCombo->currentData().toString();
    m_instanceCombo->clear();
    for (const auto &inst : m_instances->instances()) m_instanceCombo->addItem(inst.name, inst.id);
    int idx = m_instanceCombo->findData(previous);
    if (idx >= 0) m_instanceCombo->setCurrentIndex(idx);
}

void ContentBrowserPage::onSearch() {
    m_status->setText("Buscando...");
    m_results->clear();
    m_lastResults.clear();

    QString mcVersion, loader;
    Instance *inst = m_instances->find(m_instanceCombo->currentData().toString());
    if (inst) {
        mcVersion = inst->mcVersion;
        loader = modLoaderToString(inst->loader);
    }

    auto cb = [this](bool ok, const QVector<ContentSearchResult> &results, const QString &err) {
        if (!ok) {
            m_status->setText("Error: " + err);
            return;
        }
        m_lastResults = results;
        for (int i = 0; i < results.size(); ++i) {
            const auto &r = results[i];
            auto *item = new QListWidgetItem(
                QIcon(QString(":/icons/%1.svg").arg(kindIconFile(m_kind))),
                QString("%1  —  %2  (%3 descargas)").arg(r.name, r.author).arg(r.downloads));
            item->setToolTip(r.description);
            item->setData(Qt::UserRole, i);
            m_results->addItem(item);
        }
        m_status->setText(QString("%1 resultados").arg(results.size()));
    };

    if (m_providerCombo->currentData().toString() == "curseforge") {
        m_content->curseforge().setApiKey(m_settings->curseForgeApiKey());
        m_content->curseforge().search(m_searchBox->text(), m_kind, mcVersion, loader, cb);
    } else {
        m_content->modrinth().search(m_searchBox->text(), m_kind, mcVersion, loader, cb);
    }
}

void ContentBrowserPage::installResult(int index) {
    if (index < 0 || index >= m_lastResults.size()) return;
    const ContentSearchResult result = m_lastResults[index];

    QString instanceId = m_instanceCombo->currentData().toString();
    Instance *inst = m_instances->find(instanceId);
    if (!inst) {
        QMessageBox::information(this, "Elegi una instancia", "Selecciona una instancia para instalar el contenido");
        return;
    }

    m_status->setText("Buscando version compatible...");
    const QString mcVersion = inst->mcVersion;
    const QString loader = modLoaderToString(inst->loader);

    auto onVersions = [this, result, instanceId](bool ok, const QVector<ContentVersion> &versions,
                                                   const QString &err) {
        if (!ok || versions.isEmpty()) {
            m_status->setText(ok ? "No hay versiones compatibles con esta instancia" : ("Error: " + err));
            return;
        }
        m_status->setText("Instalando " + result.name + "...");
        m_content->install(instanceId, result, versions.first(), [this, result](bool iok, const QString &ierr) {
            m_status->setText(iok ? ("Instalado: " + result.name) : ("Error al instalar: " + ierr));
        });
    };

    if (result.provider == "curseforge") {
        m_content->curseforge().setApiKey(m_settings->curseForgeApiKey());
        m_content->curseforge().getVersions(result.projectId, m_kind, mcVersion, loader, onVersions);
    } else {
        m_content->modrinth().getVersions(result.projectId, m_kind, mcVersion, loader, onVersions);
    }
}
