#include "NewInstanceDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QPushButton>

NewInstanceDialog::NewInstanceDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Nueva instancia");
    resize(420, 380);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;

    m_name = new QLineEdit;
    m_name->setPlaceholderText("Mi mundo survival");
    form->addRow("Nombre:", m_name);

    m_mcVersion = new QComboBox;
    m_mcVersion->addItem("Cargando versiones...");
    form->addRow("Version de Minecraft:", m_mcVersion);

    m_showSnapshots = new QCheckBox("Mostrar snapshots");
    form->addRow("", m_showSnapshots);

    auto *loaderRow = new QWidget;
    auto *loaderLayout = new QHBoxLayout(loaderRow);
    loaderLayout->setContentsMargins(0, 0, 0, 0);
    m_vanilla = new QRadioButton("Vanilla");
    m_fabric = new QRadioButton("Fabric");
    m_forge = new QRadioButton("Forge");
    m_vanilla->setChecked(true);
    loaderLayout->addWidget(m_vanilla);
    loaderLayout->addWidget(m_fabric);
    loaderLayout->addWidget(m_forge);
    form->addRow("Mod loader:", loaderRow);

    m_loaderVersion = new QComboBox;
    m_loaderVersion->setEnabled(false);
    form->addRow("Version del loader:", m_loaderVersion);

    layout->addLayout(form);

    m_status = new QLabel;
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_showSnapshots, &QCheckBox::toggled, this, &NewInstanceDialog::refreshMcVersions);
    connect(m_vanilla, &QRadioButton::toggled, this, &NewInstanceDialog::onLoaderChanged);
    connect(m_fabric, &QRadioButton::toggled, this, &NewInstanceDialog::onLoaderChanged);
    connect(m_forge, &QRadioButton::toggled, this, &NewInstanceDialog::onLoaderChanged);
    connect(m_mcVersion, &QComboBox::currentTextChanged, this, &NewInstanceDialog::refreshLoaderVersions);

    refreshMcVersions();
}

void NewInstanceDialog::refreshMcVersions() {
    connect(&m_mojang, &MojangApi::manifestReady, this, [this](const QVector<MojangVersionInfo> &versions) {
        m_mcVersion->clear();
        for (const auto &v : versions) {
            if (v.type == "release" || m_showSnapshots->isChecked()) m_mcVersion->addItem(v.id);
        }
    });
    m_mojang.fetchManifest();
}

QString NewInstanceDialog::loaderVersion() const {
    if (m_forge->isChecked()) {
        QVariant data = m_loaderVersion->currentData();
        return data.isValid() ? data.toString() : m_loaderVersion->currentText();
    }
    return m_loaderVersion->currentText();
}

ModLoader NewInstanceDialog::loader() const {
    if (m_fabric->isChecked()) return ModLoader::Fabric;
    if (m_forge->isChecked()) return ModLoader::Forge;
    return ModLoader::Vanilla;
}

void NewInstanceDialog::onLoaderChanged() {
    m_loaderVersion->setEnabled(!m_vanilla->isChecked());
    refreshLoaderVersions();
}

void NewInstanceDialog::refreshLoaderVersions() {
    m_loaderVersion->clear();
    if (m_mcVersion->currentText().isEmpty()) return;

    if (m_fabric->isChecked()) {
        m_fabricApi.fetchLoaderVersions(m_mcVersion->currentText(),
                                         [this](bool ok, const QStringList &versions, const QString &err) {
                                             if (ok)
                                                 m_loaderVersion->addItems(versions);
                                             else
                                                 m_status->setText("Fabric: " + err);
                                         });
    } else if (m_forge->isChecked()) {
        m_forgeApi.fetchVersionsFor(m_mcVersion->currentText(), [this](bool ok, const QString &recommended,
                                                                         const QString &latest, const QString &err) {
            if (!ok) {
                m_status->setText("Forge: " + err);
                return;
            }
            if (!recommended.isEmpty()) m_loaderVersion->addItem(recommended + " (recomendada)", recommended);
            if (!latest.isEmpty() && latest != recommended) m_loaderVersion->addItem(latest + " (ultima)", latest);
        });
    }
}
