#pragma once
#include "PlasmaTimer.h"
#include <QDateTime>
#include <QString>
#include <functional>

// Os interruptores dos alertas (um por item). Valem para o programa todo, nao por preset; ligados por padrao.
// Mesmo JSON do app Windows (alerts.json).
struct AlertSettings {
    int version = 1;
    bool collarEnabled = true, ringEnabled = true;
    bool executionersThrowEnabled = true; // alerta do Exori Amp Kor (so no Linux por enquanto)

    bool isEnabled(PlasmaItem item) const { return item == PlasmaItem::Collar ? collarEnabled : ringEnabled; }
    void set(PlasmaItem item, bool enabled) { (item == PlasmaItem::Collar ? collarEnabled : ringEnabled) = enabled; }

    // Arquivo ausente ou ilegivel: tudo ligado, sem incomodar.
    static AlertSettings load(const QString &path);
    bool save(const QString &path) const;
};

// Registro dos alertas (alerts.log): cada linha com a hora. Recomeca quando passa de 256 KB; escrever nunca derruba o programa.
class AlertLog {
public:
    using Now = std::function<QDateTime()>;
    explicit AlertLog(QString path, Now now = {});
    void write(const QString &message);

private:
    QString path_;
    Now now_;
};
