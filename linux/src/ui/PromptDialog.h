#pragma once
#include <QCheckBox>
#include <QDialog>
#include <QLineEdit>

// Pergunta curta: um nome e, quando faz sentido, se vale para todos os personagens (porte de PromptForm.cs).
class PromptDialog : public QDialog {
    Q_OBJECT
public:
    PromptDialog(const QString &title, const QString &label, const QString &initial, bool offerEveryone, bool everyoneChecked, QWidget *parent = nullptr);
    QString value() const { return input_->text().trimmed(); }
    bool forEveryone() const { return everyone_ && everyone_->isChecked(); }
    // false se o usuario cancelou.
    static bool ask(QWidget *parent, const QString &title, const QString &label, QString *value, bool offerEveryone, bool *everyone);

private:
    QLineEdit *input_;
    QCheckBox *everyone_ = nullptr;
};
