#pragma once
#include <QWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QNetworkAccessManager>
#include <QHash>
#include <QPixmap>
#include "../../core/InstanceManager.h"
#include "../../core/ContentManager.h"
#include "../../core/Settings.h"

class ContentBrowserPage : public QWidget {
    Q_OBJECT
public:
    ContentBrowserPage(const QString &kind, InstanceManager *instances, ContentManager *content, Settings *settings,
                        QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void refreshInstanceCombo();
    void refreshProviderOptions();
    void onSearch();
    void installResult(int index);
    void loadThumbnail(int row, int generation, const QString &iconUrl);
    void startInstall(const QString &instanceId, const ContentSearchResult &result, const ContentVersion &version);

    QString m_kind;
    InstanceManager *m_instances;
    ContentManager *m_content;
    Settings *m_settings;

    QComboBox *m_instanceCombo;
    QComboBox *m_providerCombo;
    QLineEdit *m_searchBox;
    QListWidget *m_results;
    QLabel *m_status;

    QVector<ContentSearchResult> m_lastResults;

    QNetworkAccessManager m_iconNam;
    QHash<QString, QPixmap> m_iconCache;
    int m_searchGeneration = 0;
};
