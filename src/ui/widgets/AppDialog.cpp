#include "AppDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QIcon>
#include <QPixmap>

namespace {

class InnerDialog : public QDialog {
public:
    InnerDialog(QWidget *parent, const QString &iconRes, const QString &title, const QString &text)
        : QDialog(parent) {
        setWindowTitle(title);
        setMinimumWidth(420);
        setMaximumWidth(520);

        auto *root = new QVBoxLayout(this);
        root->setContentsMargins(24, 22, 24, 18);
        root->setSpacing(16);

        auto *row = new QHBoxLayout;
        row->setSpacing(16);

        auto *icon = new QLabel;
        icon->setPixmap(QIcon(iconRes).pixmap(48, 48));
        icon->setFixedSize(48, 48);
        row->addWidget(icon, 0, Qt::AlignTop);

        auto *titleLabel = new QLabel(title);
        titleLabel->setStyleSheet("font-size: 16px; font-weight: 700; color: #f4f6fa;");
        titleLabel->setWordWrap(true);

        auto *textLabel = new QLabel(text);
        textLabel->setWordWrap(true);
        textLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        textLabel->setStyleSheet("color: #c3c9d4; font-size: 13px;");

        auto *textCol = new QVBoxLayout;
        textCol->setSpacing(8);
        textCol->addWidget(titleLabel);
        textCol->addWidget(textLabel);

        auto *scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setMaximumHeight(320);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto *scrollContent = new QWidget;
        scrollContent->setLayout(textCol);
        scroll->setWidget(scrollContent);

        row->addWidget(scroll, 1);
        root->addLayout(row);

        buttonRow = new QHBoxLayout;
        buttonRow->addStretch();
        root->addLayout(buttonRow);
    }

    QHBoxLayout *buttonRow;
};

QPushButton *addButton(QHBoxLayout *row, const QString &text, bool accent, bool danger = false) {
    auto *btn = new QPushButton(text);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumWidth(88);
    if (accent) btn->setProperty("accent", true);
    if (danger) btn->setProperty("danger", true);
    row->addWidget(btn);
    return btn;
}

} // namespace

void AppDialog::information(QWidget *parent, const QString &title, const QString &text) {
    InnerDialog dlg(parent, ":/icons/dialog-info.svg", title, text);
    auto *ok = addButton(dlg.buttonRow, "OK", true);
    QObject::connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    dlg.exec();
}

void AppDialog::warning(QWidget *parent, const QString &title, const QString &text) {
    InnerDialog dlg(parent, ":/icons/dialog-warning.svg", title, text);
    auto *ok = addButton(dlg.buttonRow, "OK", true);
    QObject::connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    dlg.exec();
}

void AppDialog::critical(QWidget *parent, const QString &title, const QString &text) {
    InnerDialog dlg(parent, ":/icons/dialog-error.svg", title, text);
    auto *ok = addButton(dlg.buttonRow, "OK", true);
    QObject::connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    dlg.exec();
}

bool AppDialog::question(QWidget *parent, const QString &title, const QString &text, const QString &yesText,
                          const QString &noText) {
    InnerDialog dlg(parent, ":/icons/dialog-question.svg", title, text);
    auto *no = addButton(dlg.buttonRow, noText, false);
    auto *yes = addButton(dlg.buttonRow, yesText, true);
    QObject::connect(no, &QPushButton::clicked, &dlg, &QDialog::reject);
    QObject::connect(yes, &QPushButton::clicked, &dlg, &QDialog::accept);
    return dlg.exec() == QDialog::Accepted;
}
