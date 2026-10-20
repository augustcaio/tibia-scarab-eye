#include "PlasmaMonitor.h"

namespace {
QString clockText(Ms t) {
    const int totalSeconds = int(t.count() / 1000);
    return QString("%1:%2").arg(totalSeconds / 60).arg(totalSeconds % 60, 2, 10, QChar('0'));
}
QString describe(PlasmaSource s) {
    switch (s) {
    case PlasmaSource::NoObs: return "sem imagem do jogo";
    case PlasmaSource::NoAreas: return "o preset não tem áreas";
    case PlasmaSource::NoTibia: return "sem Tibia";
    default: return "lendo a captura do jogo";
    }
}
}

QString alertSoundFileName(PlasmaItem item, AlertKind kind) {
    return PlasmaInfo::soundPrefix(item) + "-" + (kind == AlertKind::Equipped ? "on" : kind == AlertKind::Warning ? "warning" : "off") + ".wav";
}

PlasmaMonitor::PlasmaMonitor(IAlertSound *sound, Clock clock, Sprites sprites, Log log)
    : sound_(sound), clock_(std::move(clock)), log_(std::move(log)) {
    for (PlasmaItem item : PlasmaInfo::All) { track(item).item = item; track(item).sprite = sprites(item); }
}

bool PlasmaMonitor::anyEnabled() const {
    for (const Track &t : tracks_) if (t.enabled) return true;
    return false;
}

// Desligar esquece a contagem e a leitura; ligar de novo comeca do zero.
void PlasmaMonitor::setEnabled(PlasmaItem item, bool enabled) {
    Track &t = track(item);
    if (t.enabled == enabled) return;
    t.enabled = enabled;
    if (!enabled) forget(t);
}

void PlasmaMonitor::forget(Track &t) { t.timer.reset(); t.present = false; t.hits = t.misses = t.unread = 0; t.gameText = QString(); }

PlasmaReading PlasmaMonitor::read(PlasmaItem item) const {
    const Track &t = track(item);
    return {t.enabled, t.present, t.timer.phase(), t.timer.remaining(clock_()), t.present ? t.gameText : QString()};
}

void PlasmaMonitor::pause() {
    if (source_ != PlasmaSource::NoTibia) log("fonte: Tibia fora do ar, contagens pausadas");
    source_ = PlasmaSource::NoTibia;
    const Ms now = clock_();
    for (Track &t : tracks_) { t.timer.pause(now); t.present = false; t.hits = t.misses = t.unread = 0; t.gameText = QString(); }
    lastFrame_.reset();
}

void PlasmaMonitor::tick(const AreaFrame &frame) {
    const Ms now = clock_();
    const PlasmaSource src = !frame ? PlasmaSource::NoObs : frame->isEmpty() ? PlasmaSource::NoAreas : PlasmaSource::Reading;
    if (src != source_) log("fonte: " + describe(src));
    source_ = src;
    const bool sameFrame = frame && frame == lastFrame_;
    lastFrame_ = frame;
    for (Track &t : tracks_) {
        if (!t.enabled) continue;
        // Em cada imagem nova: o sprite do item (as 22 linhas de cima) e o tempo que o jogo escreve embaixo dele.
        const bool fresh = source_ == PlasmaSource::Reading && !sameFrame;
        bool removed = false;
        TimerReading reading;
        const PixelBuffer *seenIn = nullptr;
        if (fresh) {
            bool found = false;
            for (const PixelBuffer &area : *frame) {
                QPoint at;
                if (!t.sprite->locate(area, &at)) continue;
                found = true; seenIn = &area;
                const TimerReading r = TimerReader::read(area, at);
                if (r.valid() && (!reading.valid() || (r.exact && !reading.exact))) reading = r;
            }
            removed = observe(t, found);
        }
        PlasmaEvent events = t.timer.update(t.present, now);
        if (fresh && t.present) events |= game(t, reading, seenIn, now);
        const QString name = PlasmaInfo::name(t.item);
        if (events & PlasmaEquipped) { log(name + ": equipado (restam " + clockText(t.timer.remaining(now)) + ")"); sound_->play(t.item, AlertKind::Equipped); }
        if (events & PlasmaWarning) { log(name + ": aviso (restam " + clockText(t.timer.remaining(now)) + ")"); warn(t, now); }
        if (events & PlasmaExpired) log(name + ": venceu");
        if (removed) { log(name + ": retirado (" + phaseName(t.timer.phase()) + ", restam " + clockText(t.timer.remaining(now)) + ")"); sound_->play(t.item, AlertKind::Removed); }
    }
}

// O tempo lido do jogo guia a contagem; o texto e anotado no registro quando muda e, se o sprite esta la mas o texto nao e
// legivel por um tempo, o desenho da area vai para o registro (para ajustar a leitura depois).
PlasmaEvent PlasmaMonitor::game(Track &t, const TimerReading &reading, const PixelBuffer *seenIn, Ms now) {
    if (!reading.valid()) {
        if (seenIn && unreadable_ && (t.unread == 0 || t.unread % 120 == 0)) unreadable_(t.item, *seenIn);
        if (seenIn && ++t.unread % 300 == 30) log(PlasmaInfo::name(t.item) + ": texto do tempo ilegível; desenho da área:\n" + TimerReader::describe(*seenIn));
        return PlasmaNone;
    }
    t.unread = 0;
    if (t.gameText != reading.text) { t.gameText = reading.text; log(PlasmaInfo::name(t.item) + ": tempo do jogo " + reading.text); }
    return t.timer.observeGame(reading, now);
}

// Um unico aviso quando o outro item esta equipado e chega ao seu aviso em ate CombineWithin: o audio dos dois, e o outro nao repete.
void PlasmaMonitor::warn(Track &t, Ms now) {
    for (Track &other : tracks_) {
        if (&other == &t || !other.enabled || other.timer.phase() != PlasmaPhase::Equipped || other.timer.warned()) continue;
        if (other.timer.remaining(now) > PlasmaTimer::WarnAt + CombineWithin) continue;
        other.timer.markWarned();
        log("aviso combinado com " + PlasmaInfo::name(other.item));
        sound_->playCombinedWarning();
        return;
    }
    sound_->play(t.item, AlertKind::Warning);
}

// true quando o sprite acabou de sumir (o item foi tirado do slot).
bool PlasmaMonitor::observe(Track &t, bool found) {
    if (found) { t.misses = 0; if (++t.hits >= HitsToEquip) t.present = true; return false; }
    t.hits = 0;
    if (++t.misses >= MissesToRemove && t.present) { t.present = false; return true; }
    return false;
}
