#include "OptionalDependenciesDialog.h"
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QLabel>
#include <QIcon>
#include <QPushButton>

OptionalDependenciesDialog::OptionalDependenciesDialog(const QString &contentName,
                                                         const QVector<ContentProjectInfo> &candidates,
                                                         QWidget *parent)
    : QDialog(parent), m_candidates(candidates) {
    setWindowTitle("Dependencias opcionales");
    resize(400, 340);

    auto *layout = new QVBoxLayout(this);
    auto *label = new QLabel(
        QString("%1 tiene dependencias opcionales. Marca las que quieras instalar tambien:").arg(contentName));
    label->setWordWrap(true);
    layout->addWidget(label);

    m_list = new QListWidget;
    for (const auto &info : m_candidates) {
        auto *item = new QListWidgetItem(QIcon(":/icons/mods.svg"), info.name.isEmpty() ? info.projectId : info.name);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
        item->setData(Qt::UserRole, info.projectId);
        m_list->addItem(item);
    }
    layout->addWidget(m_list, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Continuar");
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

QSet<QString> OptionalDependenciesDialog::chosenProjectIds() const {
    QSet<QString> chosen;
    for (int i = 0; i < m_list->count(); ++i) {
        auto *item = m_list->item(i);
        if (item->checkState() == Qt::Checked) chosen.insert(item->data(Qt::UserRole).toString());
    }
    return chosen;
}
