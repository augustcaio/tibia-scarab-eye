#include "TibiaTitle.h"

bool TibiaTitle::parse(const QString &title, QString *character) {
    character->clear();
    if (title.isEmpty()) return false;
    if (title == "Tibia") return true;
    static const QString prefix = QStringLiteral("Tibia - ");
    if (!title.startsWith(prefix)) return false;
    *character = title.mid(prefix.size()).trimmed();
    return true;
}

bool TibiaTitle::isClientProcess(const QString &processName) { return processName.compare("client", Qt::CaseInsensitive) == 0; }
