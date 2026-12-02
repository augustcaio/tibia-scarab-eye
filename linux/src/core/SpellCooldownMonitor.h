#pragma once
#include "PlasmaMonitor.h"
#include "TimerReader.h"
#include <functional>
#include <optional>

// Avisa quando uma magia volta da recarga, olhando o icone dela no slot da barra de acoes: o icone claro e "pronta"; durante a
// recarga o Tibia escurece o icone e escreve os segundos por cima, e o sprite deixa de bater. Toca uma vez na passagem de
// recarga (confirmada) para pronta (confirmada); nao toca ao abrir o programa nem na primeira vez que ve o icone. Nao precisa de area:
// procura o icone no quadro inteiro (no maximo a cada ~2 s) e, depois de ve-lo pronto, olha so em volta daquele ponto.
class SpellCooldownMonitor {
public:
    enum class State { Unknown, Ready, Cooldown };
    using Ready = std::function<void()>;
    using Log = std::function<void(const QString &)>;
    using Frame = std::shared_ptr<const PixelBuffer>;
    // Leituras (de 500 ms) entre duas buscas no quadro inteiro enquanto o icone nao esta no ponto lembrado.
    static constexpr int SearchEvery = 4;
    // Como no PlasmaMonitor: a imagem em volta do icone quando o icone esta em recarga mas o tempo nao e legivel (primeira vez e a cada 120 leituras).
    using UnreadableSink = std::function<void(const PixelBuffer &)>;
    void setUnreadableSink(UnreadableSink sink) { unreadable_ = std::move(sink); }
    static inline const QString Name = QStringLiteral("Exori Amp Kor");
    // O icone do Exori Amp Kor (Executioner's Throw) como aparece na barra de acoes, e o sprite feito dele (nullptr se nao carrega).
    static QImage icon();
    static std::shared_ptr<SpriteTemplate> executionersThrow();

    SpellCooldownMonitor(std::shared_ptr<SpriteTemplate> sprite, Ready ready, Log log = {});

    bool isEnabled() const { return enabled_; }
    // Desligar esquece o estado; ligar de novo comeca do zero (sem som na primeira leitura).
    void setEnabled(bool enabled);
    State state() const { return state_; }
    // O tempo que o jogo escreve no slot durante a recarga ("12", "1m05"); nulo se pronta, ilegivel ou sem leitura ainda.
    QString gameText() const { return state_ == State::Cooldown ? gameText_ : QString(); }
    // O jogo saiu do ar: esquece o estado (ao voltar, a primeira leitura nao toca).
    void pause();
    // O quadro inteiro do jogo; nulo ou vazio: nada muda. O mesmo ponteiro de novo e o mesmo quadro.
    void tick(const Frame &frame);

private:
    void forget() { state_ = State::Unknown; hits_ = misses_ = unread_ = searchIn_ = 0; lastFrame_.reset(); spot_.reset(); gameText_ = QString(); }
    void readGame(const PixelBuffer &frame);
    void log(const QString &m) const { if (log_) log_(m); }

    std::shared_ptr<SpriteTemplate> sprite_;
    Ready ready_;
    Log log_;
    bool enabled_ = false;
    State state_ = State::Unknown;
    UnreadableSink unreadable_;
    int hits_ = 0, misses_ = 0, unread_ = 0, searchIn_ = 0;
    Frame lastFrame_;
    // Onde o icone foi visto pela ultima vez (canto do icone no quadro): ali se procura a cada leitura e se le o tempo da recarga.
    std::optional<QPoint> spot_;
    QString gameText_;
};
