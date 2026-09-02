#pragma once
#include <QDialog>
#include <QListWidget>
#include <QSet>
#include "../../net/ContentTypes.h"

class OptionalDependenciesDialog : public QDialog {
    Q_OBJECT
public:
    OptionalDependenciesDialog(const QString &contentName, const QVector<ContentProjectInfo> &candidates,
                                QWidget *parent = nullptr);

    QSet<QString> chosenProjectIds() const;

private:
    QListWidget *m_list;
    QVector<ContentProjectInfo> m_candidates;
};
