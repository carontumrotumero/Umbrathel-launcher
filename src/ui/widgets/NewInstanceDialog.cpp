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

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(m_buttons, &QDialogButtonBox::accepted, this, &NewInstanceDialog::tryAccept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(m_buttons);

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
    m_status->clear();
    if (m_mcVersion->currentText().isEmpty()) return;

    if (m_fabric->isChecked()) {
        const QString mcVersion = m_mcVersion->currentText();
        m_fabricApi.fetchLoaderVersions(mcVersion, [this, mcVersion](bool ok, const QStringList &versions,
                                                                       const QString &err) {
            if (mcVersion != m_mcVersion->currentText() || !m_fabric->isChecked()) return; // el usuario ya cambio de seleccion
            if (!ok) {
                m_status->setText("Fabric: " + err);
            } else if (versions.isEmpty()) {
                m_status->setText(QString("Fabric no publica versiones para Minecraft %1").arg(mcVersion));
            } else {
                m_loaderVersion->addItems(versions);
            }
        });
    } else if (m_forge->isChecked()) {
        const QString mcVersion = m_mcVersion->currentText();
        m_forgeApi.fetchVersionsFor(mcVersion, [this, mcVersion](bool ok, const QStringList &versions,
                                                                    const QString &err) {
            if (mcVersion != m_mcVersion->currentText() || !m_forge->isChecked()) return;
            if (!ok) {
                m_status->setText("Forge: " + err);
            } else if (versions.isEmpty()) {
                m_status->setText(QString("Forge no publica versiones para Minecraft %1").arg(mcVersion));
            } else {
                m_loaderVersion->addItems(versions);
            }
        });
    }
}

void NewInstanceDialog::tryAccept() {
    if (instanceName().isEmpty() || mcVersion().isEmpty()) {
        m_status->setText("Ingresa un nombre y elegi una version de Minecraft");
        return;
    }
    if (loader() != ModLoader::Vanilla && loaderVersion().isEmpty()) {
        m_status->setText("Todavia no hay una version de loader elegida — esperá a que cargue o probá otra "
                           "version de Minecraft");
        return;
    }
    accept();
}
