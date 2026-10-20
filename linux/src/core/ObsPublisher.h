#pragma once
#include "RegionSpec.h"
#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QPoint>
#include <QSize>
#include <QString>

// Porte de Obs/ObsBridge.cs, ObsState.cs, ObsRegion.cs e ObsPacket.cs. So a GEOMETRIA e publicada (posicao, tamanho, recorte e
// opacidade): o script do OBS desenha as overlays reaproveitando a imagem que o proprio OBS ja captura. Mesmo JSON do app Windows.
//
// No Linux o "cliente" do Windows e o quadro capturado (a janela com a decoracao do KWin): a captura de janela do OBS pelo portal
// entrega a mesma imagem que este app captura, entao posicoes e recortes sao relativos a ela.
struct ObsRegion {
    QString id;
    int left = 0, top = 0, width = 0, height = 0, opacity = 100;
    double cropX = 0, cropY = 0, cropW = 0, cropH = 0, contentX = 0, contentY = 0, contentW = 0, contentH = 0;
    bool visible = false;
};

struct ObsState {
    bool enabled = false;
    int width = 0, height = 0;
    QList<ObsRegion> regions;
    QJsonObject toJson() const;
};

struct ObsOverlay {
    RegionSpec spec;
    bool visible = false; // aparecendo na tela agora (modo jogo, nao escondida, nao ocultada)
};

struct ObsInput {
    bool enabled = false;      // o Tibia existe, nao esta minimizado e ha imagem
    QSize frame;               // tamanho do quadro capturado
    QPoint windowOrigin;       // onde o quadro esta na tela (as overlays guardam coordenadas de tela)
    QList<ObsOverlay> overlays;
};

namespace Obs {
constexpr int Border = 3; // a borda das overlays (Overlay::Border)
ObsState buildState(const ObsInput &input);
}

// Escreve obs-layout.json: um pacote com revisao (muda so quando o conteudo muda) e heartbeat em segundos, que o script usa para
// saber se o programa continua vivo.
class ObsPublisher {
public:
    explicit ObsPublisher(QString path);
    static QString defaultPath();

    // Publica o estado. 'now' em segundos Unix (injetavel nos testes). false se nao conseguiu gravar (error recebe o motivo).
    bool publish(const ObsState &state, qint64 now, QString *error = nullptr);
    // Ao parar de sincronizar: grava o estado desligado, para as overlays sairem da cena do OBS.
    bool publishDisabled(qint64 now, QString *error = nullptr);
    int revision() const { return revision_; }
    const QString &path() const { return path_; }

private:
    QString path_, session_;
    QByteArray previous_;
    qint64 lastWrite_ = -1;
    int revision_ = 0;
};
