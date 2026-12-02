#include "SpellCooldownMonitor.h"

namespace {
// Conferido numa captura real (tests/data/real-action-bar.png): o slot mostra o miolo 32x32 do GIF do TibiaWiki (moldura de 3 px)
// em 1:1, igual ao jogo (diferenca media 0,3 por canal). O Tibia desenha por cima o atalho (canto de cima a direita), barrinhas de
// carga (em cima a esquerda) e a quantidade (embaixo): so o miolo (sem as 9 linhas de cima e 4 px de cada lado) e comparado.
const QRect IconCore(4, 9, 24, 13);
// Folga em volta do ponto lembrado para o icone que se mexe uns pixels, e a janela lida para o tempo (o icone e mais 14 linhas embaixo).
constexpr int SpotMargin = 4, ReadMargin = 6;
}

// Tolerancia 20 e nao os 40 dos plasmas: aqui o "sumir" e o mesmo icone escurecido (x0.4 fica a ~42 por canal).
QImage SpellCooldownMonitor::icon() { return QImage(":/Sprites/Executioners_Throw.gif").copy(3, 3, 32, 32); }
std::shared_ptr<SpriteTemplate> SpellCooldownMonitor::executionersThrow() { return SpriteTemplate::fromImage(icon(), 20, IconCore); }

SpellCooldownMonitor::SpellCooldownMonitor(std::shared_ptr<SpriteTemplate> sprite, Ready ready, Log log)
    : sprite_(std::move(sprite)), ready_(std::move(ready)), log_(std::move(log)) {}

void SpellCooldownMonitor::setEnabled(bool enabled) {
    if (enabled_ == enabled) return;
    enabled_ = enabled;
    forget();
}

void SpellCooldownMonitor::pause() { forget(); }

void SpellCooldownMonitor::tick(const Frame &frame) {
    if (!enabled_ || !sprite_ || !frame || frame->isNull() || frame == lastFrame_) return;
    lastFrame_ = frame;
    QPoint at;
    bool seen = spot_ && sprite_->locateQuick(*frame, QRect(*spot_ - QPoint(SpotMargin, SpotMargin), QSize(sprite_->width(), sprite_->height()) + QSize(2, 2) * SpotMargin), &at);
    // Fora do ponto lembrado (ou sem ponto): o quadro inteiro, mas so a cada ~2 s.
    if (!seen && searchIn_-- <= 0) {
        searchIn_ = SearchEvery - 1;
        seen = sprite_->locateQuick(*frame, QRect(0, 0, frame->width(), frame->height()), &at);
    }
    // Mesma folga dos itens de plasma: uma leitura ruim nao muda o estado.
    if (seen) {
        spot_ = at;
        searchIn_ = 0; // se sumir do ponto, a primeira falta ja olha o quadro inteiro (o icone pode ter mudado de slot)
        misses_ = 0;
        if (++hits_ >= PlasmaMonitor::HitsToEquip && state_ != State::Ready) {
            const bool wasCooldown = state_ == State::Cooldown;
            state_ = State::Ready;
            gameText_ = QString();
            unread_ = 0;
            log(Name + (wasCooldown ? ": pronta" : ": vista pronta"));
            if (wasCooldown && ready_) ready_();
        }
    } else {
        hits_ = 0;
        // Recarga so depois de ver o icone pronto: sem isso nao se sabe onde ele esta nem se esta na tela.
        if (state_ == State::Unknown) return;
        if (++misses_ >= PlasmaMonitor::MissesToRemove && state_ != State::Cooldown) { state_ = State::Cooldown; log(Name + ": em recarga"); }
        if (state_ == State::Cooldown) readGame(*frame);
    }
}

// Como nos plasmas: o texto vai para o registro quando muda; ilegivel, a imagem em volta do icone vai para o sink e, de vez em
// quando, o desenho dela para o registro.
void SpellCooldownMonitor::readGame(const PixelBuffer &frame) {
    if (!spot_) return;
    const QRect window = QRect(*spot_ - QPoint(ReadMargin, ReadMargin), QSize(32 + 2 * ReadMargin, 32 + 14 + 2 * ReadMargin)).intersected(QRect(0, 0, frame.width(), frame.height()));
    const PixelBuffer area = frame.crop(window);
    const TimerReading reading = TimerReader::readCooldown(area, *spot_ - window.topLeft());
    if (!reading.valid()) {
        if (unreadable_ && (unread_ == 0 || unread_ % 120 == 0)) unreadable_(area);
        if (++unread_ % 300 == 30) log(Name + ": texto do tempo ilegível; desenho da área:\n" + TimerReader::describe(area));
        return;
    }
    unread_ = 0;
    if (gameText_ != reading.text) { gameText_ = reading.text; log(Name + ": tempo do jogo " + reading.text); }
}
