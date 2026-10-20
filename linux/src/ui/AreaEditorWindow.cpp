#include "AreaEditorWindow.h"
#include <QAbstractSpinBox>
#include <QApplication>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace {
const double OverlaySizes[] = {.5, .75, 1, 1.25, 1.5, 2, 3};
const char *OverlaySizeText[] = {"50%", "75%", "100%", "125%", "150%", "200%", "300%"};
}

AreaEditorWindow::AreaEditorWindow(const QList<RegionSpec> &areas, const QImage &frame, const TibiaWindowInfo &window, QWidget *parent) : QWidget(parent, Qt::Window) {
    setWindowTitle(QString::fromUtf8("Editor de áreas • Tibia Scarab Eye"));
    resize(1200, 830);
    lastOrigin_ = window.frame.topLeft();
    model_ = new EditorModel(areas, frame.isNull() ? QSize(1, 1) : frame.size(), lastOrigin_, this);
    canvas_ = new EditorCanvas(model_);

    auto *root = new QVBoxLayout(this);
    auto *help = new QLabel(QString::fromUtf8("Arraste no jogo para criar uma área. Arraste uma área para posicioná-la (Shift + arrastar no vazio seleciona várias). Ela só aparece na tela no modo jogo."));
    help->setWordWrap(true);
    root->addWidget(help);

    auto *top = new QHBoxLayout;
    name_ = new QComboBox; name_->setEditable(true); name_->setMinimumWidth(240); name_->setEnabled(false);
    name_->addItems({"Vida e mana", "Battle list", "Cooldowns", "Minimapa", "Chat", QString::fromUtf8("Área personalizada")});
    squareOnly_ = new QCheckBox("Manter quadrado");
    slotSnap_ = new QCheckBox(QString::fromUtf8("Encaixar em slots do Tibia (34 · 70 · 106 px…)")); slotSnap_->setChecked(true);
    zoom_ = new QComboBox; zoom_->addItems({QString::fromUtf8("1× (ajustar)"), QString::fromUtf8("2×"), QString::fromUtf8("4×"), QString::fromUtf8("8×")});
    top->addWidget(new QLabel("Nome")); top->addWidget(name_); top->addWidget(squareOnly_); top->addWidget(slotSnap_); top->addStretch();
    top->addWidget(new QLabel("Zoom")); top->addWidget(zoom_);
    root->addLayout(top);
    auto *tips = new QLabel(QString::fromUtf8("Roda: zoom • Espaço (ou botão do meio/direito) + arrastar: mover a visão • Setas: mover (Shift: 1 px) • Alt + setas: mover o recorte"));
    tips->setStyleSheet("color: gray");
    root->addWidget(tips);

    auto *middle = new QHBoxLayout;
    middle->addWidget(canvas_, 1);

    auto *panel = new QVBoxLayout;
    panel->addWidget(new QLabel("Camadas (de cima para baixo)"));
    layers_ = new LayerList;
    layers_->setMinimumWidth(250);
    panel->addWidget(layers_, 1);
    auto *grid = new QGridLayout;
    undo_ = panelButton("Desfazer", "Desfazer (Ctrl + Z)", [this] { model_->undo(); });
    redo_ = panelButton("Refazer", "Refazer (Ctrl + Y)", [this] { model_->redo(); });
    up_ = panelButton("Subir", "Subir na ordem das camadas", [this] { model_->moveLayers(true); });
    down_ = panelButton("Descer", "Descer na ordem das camadas", [this] { model_->moveLayers(false); });
    duplicate_ = panelButton("Duplicar", "Duplicar as áreas selecionadas (Ctrl + D)", [this] { model_->duplicateSelected(); });
    remove_ = panelButton("Remover", "Remover as áreas selecionadas (Delete)", [this] { model_->removeSelected(); });
    grid->addWidget(undo_, 0, 0, 1, 3); grid->addWidget(redo_, 0, 3, 1, 3);
    grid->addWidget(up_, 1, 0, 1, 3); grid->addWidget(down_, 1, 3, 1, 3);
    grid->addWidget(duplicate_, 2, 0, 1, 3); grid->addWidget(remove_, 2, 3, 1, 3);
    const char *alignText[] = {"Esq.", "Centro", "Dir.", "Topo", "Meio", "Base"};
    const char *alignTip[] = {"Alinhar à esquerda", "Centralizar na horizontal", "Alinhar à direita", "Alinhar ao topo", "Centralizar na vertical", "Alinhar à base"};
    for (int i = 0; i < 6; i++) {
        const auto kind = Geometry::AlignKind(i);
        align_[i] = panelButton(alignText[i], QString::fromUtf8(alignTip[i]), [this, kind] { model_->align(kind); });
        grid->addWidget(align_[i], 3 + i / 3, (i % 3) * 2, 1, 2);
    }
    distH_ = panelButton("Dist. H", "Distribuir na horizontal (3 ou mais áreas)", [this] { model_->distribute(true); });
    distV_ = panelButton("Dist. V", "Distribuir na vertical (3 ou mais áreas)", [this] { model_->distribute(false); });
    grid->addWidget(distH_, 5, 0, 1, 3); grid->addWidget(distV_, 5, 3, 1, 3);
    panel->addLayout(grid);
    opacity_ = new QSpinBox; opacity_->setRange(20, 100); opacity_->setValue(100); opacity_->setEnabled(false);
    size_ = new QComboBox; for (const char *t : OverlaySizeText) size_->addItem(t);
    size_->setEnabled(false); size_->setCurrentIndex(-1);
    auto *form = new QGridLayout;
    form->addWidget(new QLabel("Opacidade (%)"), 0, 0); form->addWidget(opacity_, 0, 1);
    form->addWidget(new QLabel("Tamanho"), 1, 0); form->addWidget(size_, 1, 1);
    panel->addLayout(form);
    middle->addLayout(panel);
    root->addLayout(middle, 1);

    auto *bottom = new QHBoxLayout;
    auto *done = new StoneButton("Concluir", true);
    pixel_ = new QLabel; pixel_->setMinimumWidth(140);
    bottom->addWidget(done); bottom->addWidget(pixel_); bottom->addStretch();
    QSpinBox **fields[] = {&x_, &y_, &w_, &h_};
    const char *labels[] = {"Recorte X", "Y", "Largura", "Altura"};
    for (int i = 0; i < 4; i++) {
        *fields[i] = new QSpinBox; (*fields[i])->setRange(0, 100000); (*fields[i])->setEnabled(false);
        bottom->addWidget(new QLabel(labels[i])); bottom->addWidget(*fields[i]);
        connect(*fields[i], qOverload<int>(&QSpinBox::valueChanged), this, [this] { if (!binding_) model_->applyCrop(QRect(x_->value(), y_->value(), w_->value(), h_->value())); });
    }
    root->addLayout(bottom);

    connect(done, &QPushButton::clicked, this, &QWidget::close);
    connect(squareOnly_, &QCheckBox::toggled, canvas_, &EditorCanvas::setSquareOnly);
    connect(slotSnap_, &QCheckBox::toggled, canvas_, &EditorCanvas::setSlotSnap);
    connect(zoom_, qOverload<int>(&QComboBox::activated), canvas_, [this](int i) { canvas_->setZoomIndex(i); });
    connect(canvas_, &EditorCanvas::zoomIndexChanged, this, [this](int i) { zoom_->setCurrentIndex(i); });
    connect(canvas_, &EditorCanvas::pixelHovered, this, [this](QPoint p, bool inside) { pixel_->setText(inside ? QString("x %1   y %2").arg(p.x()).arg(p.y()) : QString()); });
    connect(model_, &EditorModel::changed, this, [this] { emit areasChanged(model_->areas()); });
    connect(model_, &EditorModel::changed, this, &AreaEditorWindow::refresh);
    connect(model_, &EditorModel::viewChanged, this, &AreaEditorWindow::refresh);
    connect(layers_, &LayerList::eyeClicked, model_, &EditorModel::toggleHidden);
    connect(layers_, &LayerList::lockClicked, model_, &EditorModel::toggleLocked);
    connect(layers_, &LayerList::selectionEdited, this, [this](const QStringList &ids) { if (!binding_) model_->setSelection(ids, ids.isEmpty() ? QString() : ids.last()); });
    connect(opacity_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int v) { if (!binding_) model_->applyOpacity(v); });
    connect(size_, qOverload<int>(&QComboBox::activated), this, [this](int i) { if (!binding_ && i >= 0) model_->applySize(OverlaySizes[i]); });
    connect(name_, &QComboBox::editTextChanged, this, [this](const QString &t) { if (!binding_) model_->setName(t); });
    connect(name_->lineEdit(), &QLineEdit::editingFinished, model_, &EditorModel::commitRename);
    connect(name_->lineEdit(), &QLineEdit::textEdited, this, [this] { model_->beginRename(); });

    setWindowInfo(window);
    setFrame(frame);
    refresh();
    qApp->installEventFilter(this);
}

AreaEditorWindow::~AreaEditorWindow() { qApp->removeEventFilter(this); }

bool AreaEditorWindow::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::KeyRelease) return false;
    auto *widget = qobject_cast<QWidget *>(watched);
    if (!widget || widget->window() != this || !isActiveWindow()) return false;
    // Em campos de digitar as teclas sao do campo (as setas movem o cursor ou o numero, Espaco digita, Ctrl + Z desfaz o texto).
    QWidget *focus = QApplication::focusWidget();
    if (focus && (qobject_cast<QLineEdit *>(focus) || qobject_cast<QAbstractSpinBox *>(focus) || qobject_cast<QComboBox *>(focus))) return false;
    auto *key = static_cast<QKeyEvent *>(event);
    // Espaco em um botao e o clique dele; no resto vale para mover a visao.
    if (key->key() == Qt::Key_Space && qobject_cast<QAbstractButton *>(focus)) return false;
    return event->type() == QEvent::KeyPress ? canvas_->handleKeyPress(key) : canvas_->handleKeyRelease(key);
}

StoneButton *AreaEditorWindow::panelButton(const QString &text, const QString &tip, std::function<void()> click) {
    auto *b = new StoneButton(QString::fromUtf8(text.toUtf8()));
    b->setToolTip(tip);
    connect(b, &QPushButton::clicked, this, [click] { click(); });
    return b;
}

void AreaEditorWindow::setFrame(const QImage &frame) {
    if (!frame.isNull()) model_->setSource(frame.size(), lastOrigin_);
    canvas_->setFrame(frame);
}

void AreaEditorWindow::setWindowInfo(const TibiaWindowInfo &window) {
    lastOrigin_ = window.frame.topLeft();
    model_->setSource(model_->sourceSize(), lastOrigin_);
}

void AreaEditorWindow::closeEvent(QCloseEvent *e) {
    model_->commitRename();
    e->accept();
    emit closed();
}

void AreaEditorWindow::refresh() {
    binding_ = true;
    const auto &sel = model_->selection();
    const bool single = sel.size() == 1, any = !sel.isEmpty();
    layers_->setAreas(model_->areas(), sel);
    name_->setEnabled(single);
    for (QSpinBox *f : {x_, y_, w_, h_}) f->setEnabled(single);
    const RegionSpec *primary = any ? model_->find(model_->primary()) : nullptr;
    if (!name_->lineEdit()->hasFocus()) name_->setEditText(single && primary ? primary->name : QString());
    const QRect crop = single && primary ? model_->cropOf(*primary) : QRect();
    x_->setValue(crop.x()); y_->setValue(crop.y()); w_->setValue(crop.width()); h_->setValue(crop.height());
    opacity_->setEnabled(any);
    opacity_->setValue(any && primary ? std::max(20, std::min(100, primary->opacity)) : 100);
    size_->setEnabled(any);
    int sizeIndex = -1;
    if (any && primary) {
        const double scale = model_->scaleOf(*primary);
        for (int i = 0; i < 7; i++) if (std::abs(scale - OverlaySizes[i]) < 0.03) sizeIndex = i;
    }
    size_->setCurrentIndex(sizeIndex);
    for (QPushButton *b : {remove_, duplicate_, up_, down_}) b->setEnabled(any);
    const int unlocked = model_->movable().size();
    for (QPushButton *b : align_) b->setEnabled(unlocked >= 2);
    distH_->setEnabled(unlocked >= 3); distV_->setEnabled(unlocked >= 3);
    undo_->setEnabled(model_->canUndo()); redo_->setEnabled(model_->canRedo());
    binding_ = false;
}
