// Ferramenta de diagnostico: procura os sprites do Collar/Ring de Red Plasma num PNG (captura real do Tibia) e le o tempo embaixo.
#include "PlasmaTimer.h"
#include "SpriteTemplate.h"
#include "TimerReader.h"
#include <QCoreApplication>
#include <QImage>
#include <cstdio>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) return 2;
    QImage img(argv[1]);
    // probe_frame frame.png x y w h escala saida.png: grava um recorte ampliado para olhar a olho nu.
    if (argc == 8) {
        img.copy(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5])).scaled(atoi(argv[4]) * atoi(argv[6]), atoi(argv[5]) * atoi(argv[6]), Qt::IgnoreAspectRatio, Qt::FastTransformation).save(argv[7]);
        return 0;
    }
    if (img.isNull()) { std::puts("imagem nao abriu"); return 1; }
    PixelBuffer frame = PixelBuffer::fromImage(img);
    for (PlasmaItem item : PlasmaInfo::All) {
        auto t = SpriteTemplate::fromResource(PlasmaInfo::spriteResource(item));
        QPoint at;
        if (!t->locate(frame, &at)) { std::printf("%s: nao encontrado\n", qPrintable(PlasmaInfo::name(item))); continue; }
        auto r = TimerReader::read(frame, at);
        std::printf("%s: em (%d,%d) texto=%s\n", qPrintable(PlasmaInfo::name(item)), at.x(), at.y(), r.valid() ? qPrintable(r.text) : "(ilegivel)");
        if (!r.valid()) std::printf("%s\n", qPrintable(TimerReader::describe(frame.crop(QRect(at.x() - 3, at.y(), 40, 36)))));
    }
}
