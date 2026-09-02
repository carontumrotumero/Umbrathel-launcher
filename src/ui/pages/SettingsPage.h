#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>
#include "../../core/Settings.h"
#include "../../net/GitHubUpdater.h"

class SettingsPage : public QWidget {
    Q_OBJECT
public:
    SettingsPage(Settings *settings, GitHubUpdater *updater, QWidget *parent = nullptr);

private:
    Settings *m_settings;
    GitHubUpdater *m_updater;
    QLineEdit *m_javaPath;
    QSpinBox *m_memory;
    QLineEdit *m_curseForgeKey;
    QLineEdit *m_microsoftClientId;
    QCheckBox *m_closeOnLaunch;
    QLabel *m_updateStatus;
};
