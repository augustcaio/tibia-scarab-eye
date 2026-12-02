#pragma once
#include "PlasmaTimer.h"

// Equipped: o item foi equipado. Warning: faltam 1:30. Removed: o item saiu do slot (trocado ou vencido).
enum class AlertKind { Equipped, Warning, Removed };

class IAlertSound {
public:
    virtual ~IAlertSound() = default;
    virtual void play(PlasmaItem item, AlertKind kind) = 0;
    // Os dois itens chegam ao aviso quase juntos: um unico audio no lugar de dois.
    virtual void playCombinedWarning() = 0;
};

// Nome do arquivo de som (collar-on.wav, ring-warning.wav, ...): a convencao do app Windows.
QString alertSoundFileName(PlasmaItem item, AlertKind kind);
inline const QString CombinedSoundFile = QStringLiteral("plasmas-warning.wav");
// O Exori Amp Kor voltou da recarga.
inline const QString SpellReadySoundFile = QStringLiteral("exori-amp-kor-ready.wav");
