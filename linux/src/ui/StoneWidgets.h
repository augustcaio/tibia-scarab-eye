#pragma once
#include "AlertSound.h"
#include "Theme.h"
#include <QImage>
#include <QPushButton>
#include <QWidget>

// Os controles desenhados a mao da interface de pedra (porte de StoneButton, CaptionButton, TestButton, AlertSwitch, StatusLamp e
// AlertRow de UI/): mesmas medidas, cores e relevo do app Windows.

class StoneButton : public QPushButton {
    Q_OBJECT
public:
    explicit StoneButton(const QString &text = {}, bool primary = false, QWidget *parent = nullptr);
    void setPrimary(bool primary) { primary_ = primary; update(); }
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;
    void enterEvent(QEnterEvent *) override { hover_ = true; update(); }
    void leaveEvent(QEvent *) override { hover_ = false; update(); }
    void focusInEvent(QFocusEvent *e) override;
    void focusOutEvent(QFocusEvent *e) override { keyboardFocus_ = false; QPushButton::focusOutEvent(e); }

private:
    bool primary_, hover_ = false, keyboardFocus_ = false; // o contorno de foco so aparece quando o foco veio do teclado
};

enum class CaptionGlyph { Minimize, Close };
class CaptionButton : public QPushButton {
    Q_OBJECT
public:
    CaptionButton(CaptionGlyph glyph, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *) override;
    void enterEvent(QEnterEvent *) override { hover_ = true; update(); }
    void leaveEvent(QEvent *) override { hover_ = false; update(); }

private:
    CaptionGlyph glyph_;
    bool hover_ = false;
};

// Botao so com icone que toca um alerta para teste: triangulo (equipado), exclamacao (aviso dos 1:30) e X (retirado).
class TestButton : public QPushButton {
    Q_OBJECT
public:
    TestButton(AlertKind kind, const QString &tip, QWidget *parent = nullptr);
    AlertKind kind() const { return kind_; }

protected:
    void paintEvent(QPaintEvent *) override;
    void enterEvent(QEnterEvent *) override { hover_ = true; update(); }
    void leaveEvent(QEvent *) override { hover_ = false; update(); }

private:
    AlertKind kind_;
    bool hover_ = false;
};

// Interruptor ON/OFF: trilho afundado, botao de pedra e o dourado do tema quando ligado. Clique ou Espaco alternam.
class AlertSwitch : public QWidget {
    Q_OBJECT
public:
    explicit AlertSwitch(QWidget *parent = nullptr);
    bool isChecked() const { return checked_; }
    void setChecked(bool on);
    QSize sizeHint() const override { return QSize(58, 26); }

signals:
    void toggled(bool checked);

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void keyReleaseEvent(QKeyEvent *) override;
    void enterEvent(QEnterEvent *) override { hover_ = true; update(); }
    void leaveEvent(QEvent *) override { hover_ = false; update(); }
    void focusInEvent(QFocusEvent *e) override;
    void focusOutEvent(QFocusEvent *e) override { keyboardFocus_ = false; QWidget::focusOutEvent(e); update(); }

private:
    bool checked_ = false, hover_ = false, keyboardFocus_ = false;
};

enum class LampState { Searching, Reading, Minimized };
// Placa com uma lampada que mostra se o Tibia esta sendo lido: vermelha procurando, verde lendo, ambar se a janela esta minimizada.
class StatusLamp : public QWidget {
    Q_OBJECT
public:
    explicit StatusLamp(QWidget *parent = nullptr);
    void set(LampState state, const QString &headline, const QString &detail);
    LampState state() const { return state_; }
    QSize sizeHint() const override { return QSize(260, 36); }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    LampState state_ = LampState::Searching;
    QString headline_, detail_;
};

// Uma linha de alerta: o sprite do item num encaixe, o nome com o estado da contagem e, a direita, os ícones de teste e o interruptor.
class AlertRow : public QWidget {
    Q_OBJECT
public:
    static constexpr int RowHeight = 46, SlotSize = 38, SpriteSize = 32;
    AlertRow(const QString &title, const QImage &sprite, QWidget *parent = nullptr);
    // Linha com um unico icone de teste (triangulo) e a dica dada, em vez dos tres dos itens de plasma.
    AlertRow(const QString &title, const QImage &sprite, const QString &testTip, QWidget *parent = nullptr);
    AlertSwitch *toggle() const { return toggle_; }
    void setDetail(const QString &detail);
    QSize sizeHint() const override { return QSize(260, RowHeight); }

signals:
    void testRequested(AlertKind kind);

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;

private:
    AlertSwitch *toggle_;
    QList<TestButton *> tests_;
    QImage sprite_;
    QString title_, detail_;
};
