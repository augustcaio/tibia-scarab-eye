#include "PlasmaTimer.h"

namespace PlasmaInfo {
QString name(PlasmaItem item) { return item == PlasmaItem::Collar ? "Collar of Red Plasma" : "Ring of Red Plasma"; }
QString spriteResource(PlasmaItem item) { return QString(":/Sprites/%1.gif").arg(item == PlasmaItem::Collar ? "Collar_of_Red_Plasma" : "Ring_of_Red_Plasma"); }
QString soundPrefix(PlasmaItem item) { return item == PlasmaItem::Collar ? "collar" : "ring"; }
}

const char *phaseName(PlasmaPhase p) { return p == PlasmaPhase::Idle ? "Idle" : p == PlasmaPhase::Equipped ? "Equipped" : "Paused"; }

Ms PlasmaTimer::remaining(Ms now) const {
    if (!running_) return left_;
    Ms value = left_ - (now - anchor_);
    return value < Ms::zero() ? Ms::zero() : value;
}

PlasmaEvent PlasmaTimer::update(bool present, Ms now) {
    PlasmaEvent result = PlasmaNone;
    if (running_) {
        left_ -= now - anchor_; anchor_ = now;
        if (left_ <= Ms::zero()) { reset(); blocked_ = true; return PlasmaExpired; }
        if (!warned_ && left_ <= WarnAt) { warned_ = true; result |= PlasmaWarning; }
        if (!present) { running_ = false; if (left_ <= WarnAt) reset(); }
    } else if (present) {
        // Logo depois de vencer o sprite ainda pode estar na tela por um instante: so vale um novo depois de sumir.
        if (blocked_) return PlasmaNone;
        running_ = true; anchor_ = now; used_ = true; result |= PlasmaEquipped;
    } else blocked_ = false;
    return result;
}

PlasmaEvent PlasmaTimer::observeGame(const TimerReading &reading, Ms now) {
    if (!reading.valid() || !running_) return PlasmaNone;
    if (reading.exact) { left_ = Ms(reading.seconds * 1000); anchor_ = now; }
    else if (!synced_) { Ms upper((reading.seconds + 59) * 1000); if (left_ > upper) { left_ = upper; anchor_ = now; } }
    synced_ = true;
    if (!warned_ && left_ <= WarnAt) { warned_ = true; return PlasmaWarning; }
    return PlasmaNone;
}

void PlasmaTimer::reset() { left_ = Duration; running_ = false; warned_ = false; used_ = false; synced_ = false; }

void PlasmaTimer::restart(Ms now) {
    const bool was = running_;
    reset(); blocked_ = false;
    if (was) { running_ = true; used_ = true; anchor_ = now; }
}
