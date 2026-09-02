#include "ContentBrowserPage.h"
#include "../widgets/InstallTargetDialog.h"
#include "../widgets/OptionalDependenciesDialog.h"
#include "../widgets/NewInstanceDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "../widgets/AppDialog.h"
#include <QIcon>
#include <QSize>
#include <QNetworkRequest>
#include <QNetworkReply>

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
    m_results->setIconSize(QSize(32, 32));
    layout->addWidget(m_results, 1);

    auto *installBtn = new QPushButton(QIcon(":/icons/accent/download.svg"), "  Instalar...");
    installBtn->setProperty("accent", true);
    installBtn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(installBtn);

    m_status = new QLabel;
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    connect(searchBtn, &QPushButton::clicked, this, &ContentBrowserPage::onSearch);
    connect(m_searchBox, &QLineEdit::returnPressed, this, &ContentBrowserPage::onSearch);
    connect(m_providerCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &ContentBrowserPage::onSearch);
    connect(m_results, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) { installResult(item->data(Qt::UserRole).toInt()); });
    connect(installBtn, &QPushButton::clicked, this, [this]() {
        auto *item = m_results->currentItem();
        if (item)
            installResult(item->data(Qt::UserRole).toInt());
        else
            AppDialog::information(this, "Elegi un resultado", "Selecciona algo de la lista primero");
    });
    connect(m_instances, &InstanceManager::instancesChanged, this, &ContentBrowserPage::refreshInstanceCombo);

    refreshInstanceCombo();
    refreshProviderOptions();
    onSearch();
}

void ContentBrowserPage::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    refreshProviderOptions();
}

void ContentBrowserPage::refreshProviderOptions() {
    const bool hasCurseForgeKey = !m_settings->curseForgeApiKey().trimmed().isEmpty();
    const bool alreadyHasCf = m_providerCombo->findData("curseforge") >= 0;
    if (m_providerCombo->count() > 0 && hasCurseForgeKey == alreadyHasCf) return;

    QString previous = m_providerCombo->currentData().toString();
    m_providerCombo->clear();
    m_providerCombo->addItem("Modrinth", "modrinth");
    if (hasCurseForgeKey) m_providerCombo->addItem("CurseForge", "curseforge");
    int idx = m_providerCombo->findData(previous);
    m_providerCombo->setCurrentIndex(idx >= 0 ? idx : 0);
}

void ContentBrowserPage::refreshInstanceCombo() {
    QString previous = m_instanceCombo->currentData().toString();
    m_instanceCombo->clear();
    m_instanceCombo->addItem("Todas (sin filtrar)", QString());
    for (const auto &inst : m_instances->instances()) m_instanceCombo->addItem(inst.name, inst.id);
    int idx = m_instanceCombo->findData(previous);
    m_instanceCombo->setCurrentIndex(idx >= 0 ? idx : 0);
}

void ContentBrowserPage::onSearch() {
    m_status->setText("Buscando...");
    m_results->clear();
    m_lastResults.clear();
    const int generation = ++m_searchGeneration;

    QString mcVersion, loader;
    Instance *inst = m_instances->find(m_instanceCombo->currentData().toString());
    if (inst) {
        mcVersion = inst->mcVersion;
        loader = modLoaderToString(inst->loader);
    }

    auto cb = [this, generation](bool ok, const QVector<ContentSearchResult> &results, const QString &err) {
        if (generation != m_searchGeneration) return;
        if (!ok) {
            m_status->setText("Error: " + err);
            return;
        }
        m_lastResults = results;
        for (int i = 0; i < results.size(); ++i) {
            const auto &r = results[i];
            auto *item = new QListWidgetItem(QIcon(QString(":/icons/%1.svg").arg(kindIconFile(m_kind))),
                                              QString("%1  —  %2  (%3 descargas)").arg(r.name, r.author).arg(
                                                  r.downloads));
            item->setToolTip(r.description);
            item->setData(Qt::UserRole, i);
            m_results->addItem(item);
            if (!r.iconUrl.isEmpty()) loadThumbnail(i, generation, r.iconUrl);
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

void ContentBrowserPage::loadThumbnail(int row, int generation, const QString &iconUrl) {
    auto cached = m_iconCache.constFind(iconUrl);
    if (cached != m_iconCache.constEnd()) {
        if (generation == m_searchGeneration && row < m_results->count()) m_results->item(row)->setIcon(*cached);
        return;
    }
    auto *reply = m_iconNam.get(QNetworkRequest(QUrl(iconUrl)));
    connect(reply, &QNetworkReply::finished, this, [this, reply, row, generation, iconUrl]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) return;
        QPixmap pix;
        if (!pix.loadFromData(reply->readAll())) return;
        pix = pix.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        m_iconCache.insert(iconUrl, pix);
        if (generation == m_searchGeneration && row < m_results->count()) m_results->item(row)->setIcon(pix);
    });
}

void ContentBrowserPage::installResult(int index) {
    if (index < 0 || index >= m_lastResults.size()) return;
    const ContentSearchResult result = m_lastResults[index];

    m_status->setText("Buscando instancias compatibles...");
    m_content->checkCompatibility(result, [this, result](bool ok, const QVector<CompatibleTarget> &targets,
                                                           const QString &err) {
        if (!ok) {
            m_status->setText("Error: " + err);
            return;
        }
        m_status->clear();

        InstallTargetDialog dlg(result.name, targets, this);
        if (dlg.exec() != QDialog::Accepted) return;

        if (dlg.choice() == InstallTargetDialog::Choice::Existing) {
            auto target = dlg.selectedTarget();
            startInstall(target.instanceId, result, target.matchedVersion);
            return;
        }

        // Crear nueva instancia y validar que sea compatible con este contenido
        NewInstanceDialog newDlg(this);
        if (newDlg.exec() != QDialog::Accepted) return;
        if (newDlg.instanceName().isEmpty() || newDlg.mcVersion().isEmpty()) {
            AppDialog::warning(this, "Datos incompletos", "Ingresa un nombre y elegi una version");
            return;
        }
        Instance &created = m_instances->create(newDlg.instanceName(), newDlg.mcVersion(), newDlg.loader(),
                                                  newDlg.loaderVersion());

        m_content->checkCompatibility(result, [this, result, created](bool ok2, const QVector<CompatibleTarget> &t2,
                                                                        const QString &) {
            if (!ok2) return;
            for (const auto &t : t2) {
                if (t.instanceId == created.id) {
                    startInstall(t.instanceId, result, t.matchedVersion);
                    return;
                }
            }
            AppDialog::warning(this, "No compatible",
                                  QString("La instancia creada (%1 %2) no es compatible con %3. "
                                          "La instancia queda creada, pero elegi otra version/loader.")
                                      .arg(created.mcVersion, modLoaderToString(created.loader), result.name));
        });
    });
}

void ContentBrowserPage::startInstall(const QString &instanceId, const ContentSearchResult &result,
                                       const ContentVersion &version) {
    m_status->setText("Instalando " + result.name + "...");

    auto askOptional = [this, result](const QVector<ContentProjectInfo> &candidates,
                                       ContentManager::OptionalDecisionCallback resolve) {
        OptionalDependenciesDialog dlg(result.name, candidates, this);
        if (dlg.exec() == QDialog::Accepted)
            resolve(dlg.chosenProjectIds());
        else
            resolve({});
    };

    m_content->installWithDependencies(
        instanceId, result, version, askOptional,
        [this, result](bool ok, const QString &err, const QStringList &installedDeps) {
            if (!ok) {
                m_status->setText("Error al instalar: " + err);
                return;
            }
            QString msg = "Instalado: " + result.name;
            if (!installedDeps.isEmpty())
                msg += QString("  —  tambien se instalaron sus dependencias: %1").arg(installedDeps.join(", "));
            m_status->setText(msg);
        });
}
