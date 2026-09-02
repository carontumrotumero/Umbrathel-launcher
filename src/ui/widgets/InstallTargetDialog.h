#pragma once
#include <QDialog>
#include <QListWidget>
#include <QLabel>
#include "../../core/ContentManager.h"

class InstallTargetDialog : public QDialog {
    Q_OBJECT
public:
    enum class Choice { None, Existing, CreateNew };

    InstallTargetDialog(const QString &contentName, const QVector<CompatibleTarget> &targets,
                         QWidget *parent = nullptr);

    Choice choice() const { return m_choice; }
    CompatibleTarget selectedTarget() const;

private:
    QListWidget *m_list;
    QVector<CompatibleTarget> m_targets;
    Choice m_choice = Choice::None;
    int m_createNewRow = -1;
};
