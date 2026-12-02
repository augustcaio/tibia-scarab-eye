#pragma once
#include "AlertSound.h"
#include <QHash>
#include <QSoundEffect>
#include <QStringList>
#include <memory>

// Toca os WAV dos alertas (collar-on.wav, collar-warning.wav, ...). Procura primeiro na pasta do usuario (para trocar um
// som) e depois na instalada. Sem o arquivo, toca o beep do sistema: o alerta nunca fica mudo.
class FileAlertSound : public IAlertSound {
public:
    explicit FileAlertSound(QStringList folders);
    void play(PlasmaItem item, AlertKind kind) override;
    void playCombinedWarning() override;
    QString find(const QString &fileName) const;
    // Carrega tudo ja na abertura: o primeiro alerta tambem sai sem atraso.
    void preload();
    void playFile(const QString &fileName);

private:
    QStringList folders_;
    QHash<QString, std::shared_ptr<QSoundEffect>> effects_;
    QSoundEffect *current_ = nullptr;
};
