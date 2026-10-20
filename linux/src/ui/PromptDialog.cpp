#include "PromptDialog.h"
#include <QHBoxLayout>
#include <QLabel>
#include "StoneWidgets.h"
#include <QVBoxLayout>

PromptDialog::PromptDialog(const QString &title, const QString &label, const QString &initial, bool offerEveryone, bool everyoneChecked, QWidget *parent) : QDialog(parent) {
    setWindowTitle(title);
    setModal(true);
    auto *root = new QVBoxLayout(this);
    root->addWidget(new QLabel(label));
    input_ = new QLineEdit(initial);
    input_->setMaxLength(80);
    input_->setMinimumWidth(380);
    root->addWidget(input_);
    if (offerEveryone) {
        everyone_ = new QCheckBox(tr("Disponível para todos os personagens"));
        everyone_->setChecked(everyoneChecked);
        root->addWidget(everyone_);
    }
    auto *buttons = new QHBoxLayout;
    auto *ok = new StoneButton(tr("Salvar"), true), *cancel = new StoneButton(tr("Cancelar"));
    ok->setDefault(true);
    buttons->addWidget(ok); buttons->addWidget(cancel); buttons->addStretch();
    root->addLayout(buttons);
    connect(ok, &QPushButton::clicked, this, [this] { if (!value().isEmpty()) accept(); });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    input_->selectAll();
}

bool PromptDialog::ask(QWidget *parent, const QString &title, const QString &label, QString *value, bool offerEveryone, bool *everyone) {
    PromptDialog dialog(title, label, *value, offerEveryone, *everyone, parent);
    if (dialog.exec() != QDialog::Accepted) return false;
    *value = dialog.value();
    *everyone = offerEveryone && dialog.forEveryone();
    return true;
}
