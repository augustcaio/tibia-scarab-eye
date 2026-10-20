#pragma once
#include "TimerReader.h"
#include <chrono>

// Porte de PlasmaTimer.cs. O relogio vem de fora (tempo monotonico), entao a logica nao depende da tela.
using Ms = std::chrono::milliseconds;

enum class PlasmaItem { Collar, Ring };

namespace PlasmaInfo {
inline constexpr PlasmaItem All[] = {PlasmaItem::Collar, PlasmaItem::Ring};
QString name(PlasmaItem item);
QString spriteResource(PlasmaItem item); // recurso Qt (":/Sprites/...")
QString soundPrefix(PlasmaItem item);    // collar-on.wav, ring-warning.wav...
}

enum PlasmaEvent { PlasmaNone = 0, PlasmaEquipped = 1, PlasmaWarning = 2, PlasmaExpired = 4 };
inline PlasmaEvent operator|(PlasmaEvent a, PlasmaEvent b) { return PlasmaEvent(int(a) | int(b)); }
inline PlasmaEvent &operator|=(PlasmaEvent &a, PlasmaEvent b) { return a = a | b; }

enum class PlasmaPhase { Idle, Equipped, Paused };
const char *phaseName(PlasmaPhase p);

class PlasmaTimer {
public:
    static constexpr Ms Duration{30 * 60 * 1000};
    static constexpr Ms WarnAt{90 * 1000};

    bool warned() const { return warned_; }
    void markWarned() { warned_ = true; }
    PlasmaPhase phase() const { return running_ ? PlasmaPhase::Equipped : used_ ? PlasmaPhase::Paused : PlasmaPhase::Idle; }
    Ms remaining(Ms now) const;
    // 'present': o sprite esta a vista agora. Devolve o que aconteceu.
    PlasmaEvent update(bool present, Ms now);
    // O tempo que o proprio jogo mostra embaixo do item: fonte de verdade para a contagem e para o aviso.
    PlasmaEvent observeGame(const TimerReading &reading, Ms now);
    void reset();
    void restart(Ms now);
    void pause(Ms now) { if (running_) update(false, now); }

private:
    Ms left_ = Duration, anchor_{0};
    bool running_ = false, warned_ = false, used_ = false, blocked_ = false, synced_ = false;
};
