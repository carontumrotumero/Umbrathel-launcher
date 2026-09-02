#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QRadioButton>
#include <QCheckBox>
#include <QLabel>
#include <QDialogButtonBox>
#include "../../core/Instance.h"
#include "../../net/MojangApi.h"
#include "../../net/FabricApi.h"
#include "../../net/ForgeApi.h"

class NewInstanceDialog : public QDialog {
    Q_OBJECT
public:
    explicit NewInstanceDialog(QWidget *parent = nullptr);

    QString instanceName() const { return m_name->text(); }
    QString mcVersion() const { return m_mcVersion->currentText(); }
    ModLoader loader() const;
    QString loaderVersion() const;

private:
    void refreshMcVersions();
    void onLoaderChanged();
    void refreshLoaderVersions();
    void tryAccept();

    QLineEdit *m_name;
    QComboBox *m_mcVersion;
    QCheckBox *m_showSnapshots = nullptr;
    QRadioButton *m_vanilla;
    QRadioButton *m_fabric;
    QRadioButton *m_forge;
    QComboBox *m_loaderVersion;
    QLabel *m_status;
    QDialogButtonBox *m_buttons;

    MojangApi m_mojang;
    FabricApi m_fabricApi;
    ForgeApi m_forgeApi;
};
