#pragma once
#include "AlertStorage.h"
#include "FileAlertSound.h"
#include "PlasmaMonitor.h"
#include "SpellCooldownMonitor.h"
#include "RegionSpec.h"
#include <QImage>
#include <QObject>
#include <QTimer>
#include <chrono>
#include <functional>

// Liga a captura aos alertas de plasma e do Exori Amp Kor: a cada 500 ms recorta as areas do preset ativo do ultimo quadro e entrega ao
// PlasmaMonitor; o SpellCooldownMonitor recebe o quadro inteiro. No app Windows essas imagens vinham do OBS; aqui vem direto da captura da janela.
class AlertController : public QObject {
    Q_OBJECT
public:
    explicit AlertController(QObject *parent = nullptr);

    PlasmaMonitor &monitor() { return monitor_; }
    void setEnabled(PlasmaItem item, bool enabled);
    SpellCooldownMonitor &spell() { return spell_; }
    void setSpellEnabled(bool enabled);
    void previewSpell() { sound_.playFile(SpellReadySoundFile); }
    // De onde ler: o ultimo quadro (nulo = sem imagem) e as areas do preset ativo.
    void setProviders(std::function<QImage()> frame, std::function<QList<RegionSpec>()> regions);
    // O jogo saiu do ar (fechou ou minimizou): as contagens pausam; com 'false' voltam a ler.
    void setPaused(bool paused);

signals:
    void updated();

private:
    void tick();
    Ms now() const { return std::chrono::duration_cast<Ms>(std::chrono::steady_clock::now().time_since_epoch()); }

    AlertSettings settings_;
    AlertLog log_;
    FileAlertSound sound_;
    PlasmaMonitor monitor_;
    SpellCooldownMonitor spell_;
    QTimer timer_;
    std::function<QImage()> frame_;
    std::function<QList<RegionSpec>()> regions_;
    bool paused_ = true;
};
