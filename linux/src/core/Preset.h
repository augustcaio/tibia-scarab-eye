#pragma once
#include "RegionSpec.h"
#include <QList>
#include <QString>

// Um conjunto de areas com nome. character vazio = "todos os personagens". A ordem das regions e a ordem das camadas.
struct Preset {
    QString id;
    QString name;
    QString character;
    QList<RegionSpec> regions;

    bool isGlobal() const { return character.isEmpty(); }
    bool appliesTo(const QString &who) const { return isGlobal() || character.compare(who, Qt::CaseInsensitive) == 0; }
    // Texto na lista de presets: com o Tibia aberto so aparecem os do personagem, entao o dono so e citado sem o Tibia.
    QString displayName(bool tibiaOpen) const {
        if (isGlobal()) return name + QString::fromUtf8(" (todos)");
        return tibiaOpen ? name : name + " (" + character + ")";
    }
};
