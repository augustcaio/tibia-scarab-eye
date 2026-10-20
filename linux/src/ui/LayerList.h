#pragma once
#include "RegionSpec.h"
#include <QListWidget>

// Lista de camadas do editor: uma linha por area, com olho (mostrar/esconder), cadeado (travar) e nome. Do topo para a base.
// Clicar no olho ou no cadeado nao muda a selecao. Porte de LayerList.cs.
class LayerList : public QListWidget {
    Q_OBJECT
public:
    static constexpr int RowHeight = 26, EyeX = 8, LockX = 34, TextX = 62, IconWidth = 20;
    explicit LayerList(QWidget *parent = nullptr);
    // 'areas' de baixo para cima; a lista mostra a de cima primeiro. 'selected' pelos ids.
    void setAreas(const QList<RegionSpec> &areas, const QStringList &selected);
    QStringList selectedIds() const;

signals:
    void eyeClicked(const QString &id);
    void lockClicked(const QString &id);
    void selectionEdited(const QStringList &ids); // o usuario mudou a selecao pela lista

protected:
    void mousePressEvent(QMouseEvent *) override;

private:
    bool binding_ = false;
};
