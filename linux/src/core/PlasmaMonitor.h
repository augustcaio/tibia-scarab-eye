#pragma once
#include "AlertSound.h"
#include "PixelBuffer.h"
#include "PlasmaTimer.h"
#include "SpriteTemplate.h"
#include <QString>
#include <array>
#include <functional>
#include <memory>

// Por que o monitor esta (ou nao) enxergando os itens. No Linux a imagem vem direto da captura da janela (no app Windows vinha do
// OBS, dai o nome NoObs: "sem imagem", com a captura parada ou o jogo minimizado).
enum class PlasmaSource { NoTibia, NoObs, NoAreas, Reading };

struct PlasmaReading {
    bool enabled = false, present = false;
    PlasmaPhase phase = PlasmaPhase::Idle;
    Ms remaining{0};
    QString gameText; // o tempo como o jogo o mostra ("1m28"), nulo enquanto nao foi lido
};

// Um quadro: as imagens das areas recortadas do preset ativo. O mesmo ponteiro de novo e o mesmo quadro (nao conta como outra leitura).
using AreaFrame = std::shared_ptr<const QList<PixelBuffer>>;

class PlasmaMonitor {
public:
    static constexpr int HitsToEquip = 2, MissesToRemove = 3;
    // Dois itens que avisam com ate 10 s de diferenca recebem o audio dos dois em vez de dois avisos seguidos.
    static constexpr Ms CombineWithin{10000};
    using Clock = std::function<Ms()>;
    using Sprites = std::function<std::shared_ptr<SpriteTemplate>(PlasmaItem)>;
    using Log = std::function<void(const QString &)>;
    // Chamado com a imagem da area quando o sprite esta la mas o texto do tempo nao e legivel (na primeira vez e a cada 60 s):
    // serve para guardar o desenho e acrescentar o caractere que falta a tabela de glifos.
    using UnreadableSink = std::function<void(PlasmaItem, const PixelBuffer &)>;
    void setUnreadableSink(UnreadableSink sink) { unreadable_ = std::move(sink); }

    PlasmaMonitor(IAlertSound *sound, Clock clock, Sprites sprites, Log log = {});

    PlasmaSource source() const { return source_; }
    bool anyEnabled() const;
    bool isEnabled(PlasmaItem item) const { return track(item).enabled; }
    void setEnabled(PlasmaItem item, bool enabled);
    PlasmaReading read(PlasmaItem item) const;
    void restart(PlasmaItem item) { track(item).timer.restart(clock_()); }
    void preview(PlasmaItem item, AlertKind kind) { sound_->play(item, kind); }
    void previewCombinedWarning() { sound_->playCombinedWarning(); }
    // O jogo fechou ou saiu do ar: as contagens pausam.
    void pause();
    // frame nulo: sem imagem (o estado fica como estava e as contagens seguem).
    void tick(const AreaFrame &frame);

private:
    struct Track {
        PlasmaItem item{};
        std::shared_ptr<SpriteTemplate> sprite;
        PlasmaTimer timer;
        bool enabled = false, present = false;
        int hits = 0, misses = 0, unread = 0;
        QString gameText;
    };
    Track &track(PlasmaItem i) { return tracks_[int(i)]; }
    const Track &track(PlasmaItem i) const { return tracks_[int(i)]; }
    PlasmaEvent game(Track &t, const TimerReading &reading, const PixelBuffer *seenIn, Ms now);
    void warn(Track &t, Ms now);
    static bool observe(Track &t, bool found);
    static void forget(Track &t);
    void log(const QString &m) const { if (log_) log_(m); }

    IAlertSound *sound_;
    Clock clock_;
    Log log_;
    UnreadableSink unreadable_;
    std::array<Track, 2> tracks_;
    PlasmaSource source_ = PlasmaSource::NoTibia;
    AreaFrame lastFrame_;
};
