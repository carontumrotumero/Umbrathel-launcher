#include "InstallTargetDialog.h"
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QIcon>
#include <QSize>

InstallTargetDialog::InstallTargetDialog(const QString &contentName, const QVector<CompatibleTarget> &targets,
                                          QWidget *parent)
    : QDialog(parent), m_targets(targets) {
    setWindowTitle("Instalar " + contentName);
    resize(420, 380);

    auto *layout = new QVBoxLayout(this);

    auto *label = new QLabel(targets.isEmpty()
                                  ? "Ninguna de tus instancias es compatible. Creá una nueva:"
                                  : "Elegí en qué instancia instalarlo:");
    label->setWordWrap(true);
    layout->addWidget(label);

    m_list = new QListWidget;
    m_list->setIconSize(QSize(20, 20));
    for (const auto &t : m_targets) {
        auto *item = new QListWidgetItem(
            QIcon(":/icons/instances.svg"),
            QString("%1  —  %2 %3").arg(t.instanceName, t.matchedVersion.mcVersions.join('/'),
                                         t.matchedVersion.loaders.join('/')));
        m_list->addItem(item);
    }
    m_createNewRow = m_list->count();
    auto *createItem = new QListWidgetItem(QIcon(":/icons/accent/instances.svg"), "+  Crear nueva instancia...");
    m_list->addItem(createItem);
    m_list->setCurrentRow(0);

    layout->addWidget(m_list, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        int row = m_list->currentRow();
        m_choice = (row == m_createNewRow) ? Choice::CreateNew : Choice::Existing;
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_list, &QListWidget::itemDoubleClicked, buttons, &QDialogButtonBox::accepted);
    layout->addWidget(buttons);
}

CompatibleTarget InstallTargetDialog::selectedTarget() const {
    int row = m_list->currentRow();
    if (row < 0 || row >= m_targets.size()) return {};
    return m_targets[row];
}
