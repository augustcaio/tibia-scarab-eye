#pragma once
#include "PixelBuffer.h"
#include <QPoint>
#include <QString>
#include <QStringList>

// O que o Tibia mostra embaixo de um item com duracao: "30m", "11m" (minutos) e, a partir de 2 minutos do fim, "1m28".
struct TimerReading {
    QString text;
    int seconds = 0;
    bool exact = false; // veio com segundos ("1m28") e nao so com minutos ("11m")
    bool valid() const { return !text.isNull(); }
};

// Le esse numero direto da imagem da area. A fonte do Tibia e uma fonte de pixels fixa (8 linhas, texto cinza-claro com contorno
// escuro): cada caractere e procurado como um desenho exato (ate um pixel de diferenca). Falta o 6 e o 9 (e o "s"); um texto com
// caractere desconhecido nao e aceito: nunca se adivinha um tempo.
namespace TimerReader {
TimerReading read(const PixelBuffer &area, QPoint sprite);
TimerReading parse(const QString &text);
bool isText(const PixelBuffer &area, int x, int y);
QString readText(const PixelBuffer &area, const QRect &band);
QString describe(const PixelBuffer &area);
// O tempo de recarga de uma magia na barra de acoes, escrito por cima ou embaixo do icone (canto de cima em 'icon'): aceita tambem
// so segundos ("12", exato). parse() continua so com as formas dos itens, para a leitura dos plasmas nao mudar.
TimerReading readCooldown(const PixelBuffer &area, QPoint icon);
TimerReading parseCooldown(const QString &text);
// Desenho de um caractere (uma linha por string) para os testes montarem imagens; vazio se nao existe.
QStringList rows(QChar ch);
}
