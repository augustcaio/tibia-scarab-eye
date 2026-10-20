#pragma once
#include <QJsonObject>
#include <QRect>
#include <QSize>
#include <QString>
#include <optional>

// Porte de RegionSpec.cs. O JSON usa os mesmos nomes de campo do DataContract do app Windows
// (Name, ObsId, X, Y, W, H, Left, Top, Width, Height, Opacity, Hidden, Locked), para os presets serem trocaveis.
struct RegionSpec {
    QString name;
    QString obsId;
    QString obsTitle;
    double x = 0, y = 0, w = 0, h = 0; // recorte normalizado (0..1) sobre a janela do jogo
    int left = 0, top = 0, width = 0, height = 0; // posicao e tamanho da overlay na tela
    int opacity = 100;
    bool hidden = false, locked = false;

    bool sameAs(const RegionSpec &o) const;
    // Recorte em pixels de uma fonte com o tamanho dado (sempre com pelo menos 1x1 dentro da fonte).
    QRect crop(QSize size) const;
    // Falso quando a area e invalida (mesmas regras do original).
    bool isValid() const;

    QJsonObject toJson() const;
    static std::optional<RegionSpec> fromJson(const QJsonObject &o);
};
