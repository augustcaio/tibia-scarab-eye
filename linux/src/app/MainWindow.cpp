#include "MainWindow.h"
#include "KWinWindowTracker.h"
#include "ObsScriptRegistration.h"
#include "Paths.h"
#include "PromptDialog.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <cmath>
#include <QFileDialog>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QScreen>
#include <QTimer>
#include <QVBoxLayout>

namespace {
// Texto auxiliar (Theme.Note): cinza-claro, com quebra de linha.
QLabel *note(const QString &text = {}) {
    auto *l = new QLabel(text);
    l->setWordWrap(true);
    l->setFont(Theme::font(9));
    QPalette pal = l->palette();
    pal.setColor(QPalette::WindowText, Theme::Muted);
    l->setPalette(pal);
    return l;
}
QLabel *caption(const QString &text) {
    auto *l = new QLabel(text);
    l->setFont(Theme::font(9));
    QPalette pal = l->palette();
    pal.setColor(QPalette::WindowText, Theme::Ink);
    l->setPalette(pal);
    return l;
}
QString buildStamp() { return QFileInfo(QCoreApplication::applicationFilePath()).lastModified().toString("dd/MM HH:mm"); }
}

MainWindow::MainWindow() : tracker_(new KWinWindowTracker), store_(PresetStore::open(Paths::presetsFile())) {
    setWindowTitle("Tibia Scarab Eye");
    setBand("Scarab Eye", "build " + buildStamp());
    setMinimumWidth(600);
    auto *root = new QVBoxLayout(this);
    root->setSpacing(0);
    root->setContentsMargins(0, 0, 0, 0);
    // As margens do conteudo vem do FramelessWindow (borda dourada, cabecalho e respiro).
    auto spaced = [root](QWidget *w, int below) { root->addWidget(w); root->addSpacing(below); };

    lamp_ = new StatusLamp;
    spaced(lamp_, 10);
    // So no Linux: a captura da janela pede uma escolha ao usuario (o portal), entao ha um botao quando ela esta faltando.
    captureButton_ = new StoneButton(tr("Escolher a janela do Tibia"), true);
    captureButton_->hide();
    spaced(captureButton_, 6);

    // Preset: o combo, Novo e Opcoes.
    presets_ = new QComboBox;
    presets_->setObjectName("presets");
    presets_->setFont(Theme::font(9));
    presets_->setMinimumHeight(24);
    newPreset_ = new StoneButton(tr("Novo"));
    newPreset_->setFixedWidth(72);
    newPreset_->setToolTip(tr("Cria um preset novo, vazio, para o personagem atual"));
    options_ = new StoneButton(tr("Opções"));
    options_->setFixedWidth(88);
    options_->setToolTip(tr("Duplicar, renomear, excluir, exportar e importar presets"));
    auto *presetRow = new QHBoxLayout;
    presetRow->setSpacing(0);
    presetRow->addWidget(caption(tr("Preset")));
    presetRow->addSpacing(8);
    presetRow->addWidget(presets_, 1);
    presetRow->addSpacing(8);
    presetRow->addWidget(newPreset_);
    presetRow->addSpacing(6);
    presetRow->addWidget(options_);
    root->addLayout(presetRow);
    root->addSpacing(6);
    auto *menu = new QMenu(this);
    duplicateAction_ = menu->addAction(tr("Duplicar preset"), this, &MainWindow::duplicatePreset);
    renameAction_ = menu->addAction(tr("Renomear…"), this, &MainWindow::renamePreset);
    deleteAction_ = menu->addAction(tr("Excluir preset"), this, &MainWindow::deletePreset);
    menu->addSeparator();
    exportOneAction_ = menu->addAction(tr("Exportar este preset…"), this, [this] { exportPresets(false); });
    exportAllAction_ = menu->addAction(tr("Exportar todos os presets…"), this, [this] { exportPresets(true); });
    menu->addAction(tr("Importar…"), this, &MainWindow::importPresets);
    menu->addSeparator();
    menu->addAction(tr("Adicionar o script ao OBS"), this, [this] { registerObsScript(true); });
    menu->addAction(tr("Remover o script do OBS"), this, [this] { registerObsScript(false); });
    connect(options_, &QPushButton::clicked, this, [this, menu] { updateStates(); menu->popup(options_->mapToGlobal(QPoint(0, options_->height()))); });

    areaInfo_ = note();
    spaced(areaInfo_, 10);

    editorButton_ = new StoneButton(tr("Editor de áreas"), true);
    editorButton_->setToolTip(tr("Cria e posiciona as áreas sobre a prévia do jogo, antes de elas aparecerem na tela"));
    obsButton_ = new StoneButton(tr("Sincronizar com OBS"));
    obsButton_->setToolTip(tr("A captura da janela do Tibia fica direto na cena do OBS; as overlays viram grupos. Usa a imagem já capturada, não recaptura a tela."));
    auto *actionsA = new QHBoxLayout;
    actionsA->setSpacing(0);
    actionsA->addWidget(editorButton_, 1);
    actionsA->addSpacing(6);
    actionsA->addWidget(obsButton_, 1);
    root->addLayout(actionsA);
    root->addSpacing(8);

    modeButton_ = new StoneButton(tr("Travar para jogar"), true);
    modeButton_->setToolTip(tr("Ctrl + Shift + F8, mesmo com o painel minimizado"));
    visibilityButton_ = new StoneButton(tr("Ocultar overlays"));
    visibilityButton_->setToolTip(tr("Ctrl + Shift + F9, mesmo com o painel minimizado"));
    auto *actionsB = new QHBoxLayout;
    actionsB->setSpacing(0);
    actionsB->addWidget(modeButton_, 1);
    actionsB->addSpacing(6);
    actionsB->addWidget(visibilityButton_, 1);
    root->addLayout(actionsB);
    root->addSpacing(12);

    // Alertas dos itens de duracao: o sprite do item e, ao lado, os icones de teste e o interruptor ON/OFF.
    spaced(caption(tr("Alertas de plasma (30 min equipado; aviso aos 1:30)")), 4);
    for (PlasmaItem item : PlasmaInfo::All) {
        auto *row = new AlertRow(PlasmaInfo::name(item), QImage(PlasmaInfo::spriteResource(item)).convertToFormat(QImage::Format_ARGB32));
        row->toggle()->setToolTip(tr("Liga ou desliga o alerta sonoro do %1. Ele só enxerga o sprite se uma área do preset cobrir o slot do item.").arg(PlasmaInfo::name(item)));
        connect(row, &AlertRow::testRequested, this, [this, item](AlertKind kind) { alerts_.monitor().preview(item, kind); });
        connect(row->toggle(), &AlertSwitch::toggled, this, [this, item](bool on) { alerts_.setEnabled(item, on); });
        row->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(row, &QWidget::customContextMenuRequested, this, [this, item, row](const QPoint &pos) {
            QMenu menu;
            menu.addAction(tr("Zerar contagem (item novo)"), this, [this, item] { alerts_.monitor().restart(item); refreshAlerts(); });
            menu.addAction(tr("Ouvir o aviso dos dois itens"), this, [this] { alerts_.monitor().previewCombinedWarning(); });
            menu.exec(row->mapToGlobal(pos));
        });
        spaced(row, item == PlasmaItem::Collar ? 4 : 10);
        alertRows_.push_back({row, item});
    }
    // A magia: o icone claro no slot da barra de acoes quer dizer que voltou da recarga.
    spellRow_ = new AlertRow(SpellCooldownMonitor::Name, SpellCooldownMonitor::icon().convertToFormat(QImage::Format_ARGB32),
                             tr("Ouvir o alerta de magia pronta"));
    spellRow_->toggle()->setToolTip(tr("Liga ou desliga o som quando o %1 volta da recarga. Não precisa de área: ele acha a magia sozinho na barra de ações, desde que o ícone esteja visível e apareça pronto pelo menos uma vez.").arg(SpellCooldownMonitor::Name));
    connect(spellRow_, &AlertRow::testRequested, this, [this] { alerts_.previewSpell(); });
    connect(spellRow_->toggle(), &AlertSwitch::toggled, this, [this](bool on) { alerts_.setSpellEnabled(on); });
    spaced(spellRow_, 10);
    obsStatus_ = note(tr("No OBS: Ferramentas > Scripts > adicione o TibiaScarabEye.lua (ou use Opções > Adicionar o script ao OBS)."));
    spaced(obsStatus_, 4);
    status_ = note();
    root->addWidget(status_);
    root->addStretch();

    connect(editorButton_, &QPushButton::clicked, this, &MainWindow::openEditor);
    connect(modeButton_, &QPushButton::clicked, this, &MainWindow::toggleMode);
    connect(visibilityButton_, &QPushButton::clicked, this, &MainWindow::toggleVisibility);
    connect(newPreset_, &QPushButton::clicked, this, &MainWindow::newPreset);
    connect(obsButton_, &QPushButton::clicked, this, &MainWindow::toggleObsOutput);
    obsTimer_.setInterval(100); // no ritmo do script do OBS
    connect(&obsTimer_, &QTimer::timeout, this, &MainWindow::tickObs);
    connect(presets_, &QComboBox::activated, this, [this](int index) {
        if (binding_) return;
        if (Preset *preset = store_.find(presets_->itemData(index).toString()); preset && preset != active_) loadPreset(preset);
    });
    connect(captureButton_, &QPushButton::clicked, this, [this] { captureDeclined_ = false; ensureCapture(); });
    connect(&hotkeys_, &Hotkeys::toggleMode, this, &MainWindow::toggleMode);
    connect(&hotkeys_, &Hotkeys::toggleVisibility, this, &MainWindow::toggleVisibility);
    connect(&capture_, &FrameCapture::frameReady, this, &MainWindow::onFrame);
    connect(&capture_, &FrameCapture::stopped, this, [this] { onTibiaChanged(tibia_); });
    connect(&alerts_, &AlertController::updated, this, &MainWindow::refreshAlerts);
    connect(tracker_.get(), &WindowTracker::changed, this, &MainWindow::onTibiaChanged);

    alerts_.setProviders([this] { return capture_.latest(); }, [this] { return activeRegions(); });
    for (auto &row : alertRows_) row.row->toggle()->setChecked(alerts_.monitor().isEnabled(row.item));
    spellRow_->toggle()->setChecked(alerts_.spell().isEnabled());

    if (store_.presets().empty()) {
        // Primeira execucao: um preset de exemplo com o minimapa, para ver uma overlay antes de criar as suas.
        RegionSpec minimap;
        minimap.name = "Minimapa"; minimap.x = 0.895; minimap.y = 0.2257; minimap.w = 0.0663; minimap.h = 0.1273;
        minimap.left = 100; minimap.top = 100; minimap.width = 212; minimap.height = 220;
        store_.add(tr("Exemplo"), QString(), {minimap});
        store_.save();
    }
    loadPreset(store_.presets().front().get());
    showLamp();
    if (!tracker_->start()) setLamp(Lamp::NoCapture, tr("Sem acesso ao KWin"), tr("este programa precisa do KDE Plasma para achar a janela do Tibia"));
    refreshAlerts();
    updateStates();
    updateStatus();
    resize(640, 480);
}

QList<RegionSpec> MainWindow::activeRegions() const {
    QList<RegionSpec> list;
    if (active_) for (const RegionSpec &r : active_->regions) if (!r.hidden) list.append(r);
    return list;
}

void MainWindow::setLamp(Lamp lamp, const QString &headline, const QString &detail) {
    lamp_->set(lamp == Lamp::Reading ? LampState::Reading : lamp == Lamp::Minimized ? LampState::Minimized : LampState::Searching, headline, detail);
    captureButton_->setVisible(lamp == Lamp::NoCapture && tibia_.found);
}

// Mesmos textos do app Windows; "sem captura" e so do Linux (o portal pede a janela).
void MainWindow::showLamp() {
    if (!tibia_.found) setLamp(Lamp::Searching, tr("Procurando o Tibia"), tr("Abra o jogo: ele é detectado sozinho."));
    else if (tibia_.minimized) setLamp(Lamp::Minimized, tr("Tibia minimizado"), tr("Restaure a janela do jogo para continuar."));
    else if (!capture_.isRunning()) setLamp(Lamp::NoCapture, tr("Tibia encontrado"), captureDeclined_ && !capture_.lastError().isEmpty() ? capture_.lastError() : tr("escolha a janela do Tibia para o programa poder lê-la"));
    else setLamp(Lamp::Reading, tr("Lendo o Tibia"), tibia_.character.isEmpty() ? tr("nenhum personagem conectado") : tibia_.character);
}

void MainWindow::updateStatus() {
    QString text = hotkeys_.toggleModeBound() ? QString(tr("Ctrl + Shift + F8 trava e edita")) + (hotkeys_.toggleVisibilityBound() ? tr("; F9 mostra e oculta") : QString()) + "."
                                              : tr("Atalho indisponível. Use o botão Travar para jogar.");
    if (overlaysHidden_) text = tr("Overlays ocultas. Ctrl + Shift + F9 ou Mostrar overlays para restaurar.");
    if (!hotkeys_.toggleVisibilityBound()) text += "\n" + tr("F9 indisponível: use o botão Mostrar/Ocultar overlays.");
    status_->setText(statusOverride_.isEmpty() ? text : statusOverride_);
}

// ---------------------------------------------------------------- Tibia e captura
void MainWindow::onTibiaChanged(const TibiaWindowInfo &info) {
    const bool newCharacter = !tibia_.found || tibia_.character != info.character;
    tibia_ = info;
    if (!info.found) {
        stopObsOutput(true);
        capture_.stop();
        captureDeclined_ = false;
        alerts_.setPaused(true);
        showLamp();
        refreshPresetList();
        updateStates();
        applyOverlayVisibility();
        return;
    }
    if (newCharacter) {
        // O mesmo cliente, outro personagem: troca para o preset dele (o ultimo que ele usou).
        Preset *wanted = active_ && active_->appliesTo(info.character) ? active_ : store_.pick(info.character);
        if (wanted != active_) loadPreset(wanted); else refreshPresetList();
    }
    alerts_.setPaused(info.minimized || !capture_.isRunning());
    showLamp();
    if (!info.minimized && !capture_.isRunning()) QTimer::singleShot(0, this, &MainWindow::ensureCapture);
    if (editor_) editor_->setWindowInfo(info);
    updateStates();
    applyOverlayVisibility();
}

void MainWindow::ensureCapture() {
    if (capture_.isRunning() || captureDeclined_ || !tibia_.found || tibia_.minimized) return;
    if (!capture_.start()) {
        captureDeclined_ = true;
        showLamp();
        return;
    }
    onTibiaChanged(tibia_);
}

void MainWindow::onFrame() {
    const QImage frame = capture_.latest();
    if (editor_) editor_->setFrame(frame);
    for (auto &overlay : overlays_) if (overlay->isVisible()) overlay->setFrame(frame);
}

// ---------------------------------------------------------------- modos e overlays
// Travar para jogar: as overlays aparecem sobre o jogo. Destravar: elas somem (o editor e que as mostra).
void MainWindow::toggleMode() {
    if (!playMode_ && overlays_.empty()) return;
    if (!playMode_ && editor_) editor_->close();
    playMode_ = !playMode_;
    modeButton_->setText(playMode_ ? tr("Destravar para editar") : tr("Travar para jogar"));
    updateStates();
    applyOverlayVisibility();
}

void MainWindow::toggleVisibility() {
    overlaysHidden_ = !overlaysHidden_;
    visibilityButton_->setText(overlaysHidden_ ? tr("Mostrar overlays") : tr("Ocultar overlays"));
    updateStatus();
    applyOverlayVisibility();
}

void MainWindow::applyOverlayVisibility() {
    const bool visible = playMode_ && !editor_ && !overlaysHidden_ && tibia_.found && !tibia_.minimized && capture_.isRunning();
    const QImage frame = visible ? capture_.latest() : QImage();
    for (auto &overlay : overlays_) {
        if (visible) { overlay->setFrame(frame); overlay->show(); } else overlay->hide();
    }
}

void MainWindow::rebuildOverlays() {
    overlays_.clear();
    if (active_)
        for (const RegionSpec &region : active_->regions) if (!region.hidden) overlays_.push_back(std::make_unique<Overlay>(region));
    if (overlays_.empty() && playMode_) { playMode_ = false; modeButton_->setText(tr("Travar para jogar")); }
    updateStates();
    applyOverlayVisibility();
}

void MainWindow::openEditor() {
    if (editor_) { editor_->raise(); editor_->activateWindow(); return; }
    if (!capture_.isRunning() || capture_.latest().isNull()) {
        QMessageBox::information(this, windowTitle(), tr("O editor mostra o jogo ao vivo: abra o Tibia e escolha a janela dele na captura primeiro."));
        return;
    }
    Preset *preset = ensureActive();
    if (playMode_) toggleMode(); // editar destrava
    editor_ = new AreaEditorWindow(preset->regions, capture_.latest(), tibia_);
    editor_->setAttribute(Qt::WA_DeleteOnClose);
    connect(editor_, &AreaEditorWindow::areasChanged, this, [this, preset](const QList<RegionSpec> &areas) {
        preset->regions = areas; // cada mudanca vale na hora e fica salva, sem botao de salvar
        saveStore();
        updateStates();
    });
    connect(editor_, &AreaEditorWindow::closed, this, [this] { editor_ = nullptr; rebuildOverlays(); });
    editor_->show();
    applyOverlayVisibility();
}

// ---------------------------------------------------------------- presets
void MainWindow::saveStore() {
    QString error;
    if (!store_.save(&error)) setStatus(tr("Não foi possível salvar os presets: %1").arg(error));
}

void MainWindow::refreshPresetList() {
    binding_ = true;
    presets_->clear();
    for (const auto &p : store_.presets()) {
        if (tibia_.found && !p->appliesTo(tibia_.character)) continue;
        presets_->addItem(p->displayName(tibia_.found), p->id);
        if (p.get() == active_) presets_->setCurrentIndex(presets_->count() - 1);
    }
    binding_ = false;
}

void MainWindow::updateStates() {
    const bool open = tibia_.found, hasActive = active_ != nullptr;
    editorButton_->setEnabled(open && capture_.isRunning());
    modeButton_->setEnabled(!overlays_.empty() || playMode_);
    visibilityButton_->setEnabled(!overlays_.empty());
    obsButton_->setEnabled(!overlays_.empty() || obs_);
    presets_->setEnabled(presets_->count() > 0);
    duplicateAction_->setEnabled(hasActive); renameAction_->setEnabled(hasActive); deleteAction_->setEnabled(hasActive); exportOneAction_->setEnabled(hasActive);
    exportAllAction_->setEnabled(!store_.presets().empty());
    const int count = active_ ? int(active_->regions.size()) : 0;
    const QString plural = count == 1 ? tr("1 área") : tr("%1 áreas").arg(count);
    if (playMode_) areaInfo_->setText(tr("Modo jogo: as áreas aparecem sobre o jogo e deixam o mouse passar."));
    else if (!open) areaInfo_->setText(hasActive ? tr("Abra o Tibia para editar. %1 neste preset.").arg(plural) : tr("Abra o Tibia para criar áreas. Seus presets ficam salvos neste programa."));
    else if (!hasActive) areaInfo_->setText(tr("Nenhum preset ainda. Abra o editor para criar o primeiro ou use Novo."));
    else areaInfo_->setText(tr("%1 neste preset. As áreas só aparecem na tela quando você trava para jogar.").arg(plural));
}

Preset *MainWindow::ensureActive() {
    if (active_) return active_;
    active_ = store_.add(tr("Padrão"), tibia_.character, {});
    store_.setLastUsed(tibia_.character, active_->id);
    saveStore();
    refreshPresetList();
    updateStates();
    return active_;
}

// Troca o preset ativo e lembra dele para este personagem.
void MainWindow::loadPreset(Preset *preset) {
    if (editor_) editor_->close();
    active_ = preset;
    if (preset && tibia_.found) { store_.setLastUsed(tibia_.character, preset->id); saveStore(); }
    refreshPresetList();
    rebuildOverlays();
}

// Pergunta o nome e, com o Tibia aberto e um personagem logado, se vale para todos.
bool MainWindow::askName(const QString &title, const QString &initial, bool initialEveryone, QString *name, bool *everyone) {
    *name = initial; *everyone = initialEveryone;
    const bool offer = tibia_.found && !tibia_.character.isEmpty();
    return PromptDialog::ask(this, title, tr("Nome do preset"), name, offer, everyone);
}

void MainWindow::newPreset() {
    const QString character = tibia_.character;
    QString name = store_.uniqueName(tr("Preset %1").arg(store_.presets().size() + 1), character, nullptr);
    bool everyone = false;
    if (!askName(tr("Novo preset"), name, false, &name, &everyone)) return;
    QString error;
    Preset *preset = store_.add(name, everyone ? QString() : character, {}, &error);
    if (!preset) { setStatus(error); return; }
    saveStore();
    loadPreset(preset);
}

void MainWindow::renamePreset() {
    if (!active_) return;
    QString name = active_->name;
    bool everyone;
    if (!askName(tr("Renomear preset"), name, active_->isGlobal(), &name, &everyone)) return;
    const QString owner = everyone ? QString() : (!tibia_.character.isEmpty() ? tibia_.character : active_->character);
    store_.rename(active_, name, owner);
    saveStore();
    refreshPresetList();
    updateStates();
}

void MainWindow::duplicatePreset() {
    if (!active_) return;
    QString error;
    Preset *copy = store_.duplicate(*active_, &error);
    if (!copy) { setStatus(error); return; }
    saveStore();
    loadPreset(copy);
}

void MainWindow::deletePreset() {
    if (!active_) return;
    if (QMessageBox::warning(this, tr("Excluir preset"), tr("Excluir o preset \"%1\"? Isso não pode ser desfeito.").arg(active_->name), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    if (editor_) editor_->close();
    store_.remove(active_);
    active_ = nullptr;
    saveStore();
    loadPreset(store_.pick(tibia_.character));
}

void MainWindow::exportPresets(bool all) {
    if (!all && !active_) return;
    QList<const Preset *> list;
    if (all) for (const auto &p : store_.presets()) list << p.get(); else list << active_;
    const QString suggestion = PresetStore::safeFileName(all ? QString("Presets Tibia Scarab Eye") : active_->name) + ".json";
    const QString file = QFileDialog::getSaveFileName(this, all ? tr("Exportar todos os presets") : tr("Exportar preset"), suggestion, tr("Presets do Tibia Scarab Eye (*.json)"));
    if (file.isEmpty()) return;
    QString error;
    if (!store_.exportTo(file, list, &error)) { setStatus(tr("Não foi possível exportar: %1").arg(error)); return; }
    setStatus(list.size() == 1 ? tr("Preset exportado para %1").arg(file) : tr("%1 presets exportados para %2").arg(list.size()).arg(file));
}

void MainWindow::importPresets() {
    const QString file = QFileDialog::getOpenFileName(this, tr("Importar presets"), QString(), tr("Presets ou layouts do Tibia Scarab Eye (*.json)"));
    if (file.isEmpty()) return;
    QString error;
    const auto count = store_.importFrom(file, &error);
    if (!count) { setStatus(error); return; }
    setStatus(*count == 1 ? tr("1 preset importado.") : tr("%1 presets importados.").arg(*count));
    if (!active_) loadPreset(store_.pick(tibia_.character)); else { refreshPresetList(); updateStates(); }
}

// Fechar o programa desliga a sincronizacao: as overlays saem da cena do OBS em vez de ficarem congeladas.
void MainWindow::closeEvent(QCloseEvent *e) {
    stopObsOutput();
    if (editor_) editor_->close();
    FramelessWindow::closeEvent(e);
}

// ---------------------------------------------------------------- OBS
// Sincronizar: o app publica so a geometria (obs-layout.json) a cada 100 ms; o script do OBS desenha as overlays na cena.
void MainWindow::toggleObsOutput() {
    if (obs_) { stopObsOutput(); return; }
    if (overlays_.empty()) return;
    if (!tibia_.found || tibia_.minimized || !capture_.isRunning()) {
        QMessageBox::information(this, windowTitle(), tr("O Tibia precisa estar aberto, sem minimizar e com a janela escolhida na captura."));
        return;
    }
    startObsOutput();
}

void MainWindow::startObsOutput() {
    obs_ = std::make_unique<ObsPublisher>(ObsPublisher::defaultPath());
    obsFailures_ = 0;
    tickObs();
    if (!obs_) return; // a primeira gravacao falhou e ja parou tudo
    obsTimer_.start();
    obsButton_->setText(tr("Parar sincronização"));
    obsStatus_->setText(tr("Layout enviado. No OBS, os grupos Tibia Scarab Eye aparecem no topo da cena."));
    updateStates();
}

void MainWindow::stopObsOutput(bool tibiaGone) {
    if (!obs_) return;
    obsTimer_.stop();
    QString ignored;
    obs_->publishDisabled(QDateTime::currentSecsSinceEpoch(), &ignored); // as overlays saem da cena do OBS
    obs_.reset();
    obsButton_->setText(tr("Sincronizar com OBS"));
    obsStatus_->setText(tibiaGone ? tr("O Tibia fechou: sincronização encerrada.") : tr("Sincronização desligada. O grupo fica transparente no OBS."));
    updateStates();
}

void MainWindow::tickObs() {
    if (!obs_) return;
    ObsInput input;
    const QImage frame = capture_.latest();
    input.enabled = tibia_.found && !tibia_.minimized && capture_.isRunning() && !frame.isNull();
    input.frame = frame.size();
    input.windowOrigin = tibia_.frame.topLeft();
    const bool shown = playMode_ && !editor_ && !overlaysHidden_;
    if (active_) for (const RegionSpec &spec : active_->regions) input.overlays.append({spec, shown && !spec.hidden});
    QString error;
    if (obs_->publish(Obs::buildState(input), QDateTime::currentSecsSinceEpoch(), &error)) { obsFailures_ = 0; return; }
    // Um leitor pode segurar o arquivo por um instante: tenta de novo antes de desistir.
    if (++obsFailures_ >= 10) {
        stopObsOutput();
        obsStatus_->setText(tr("Sincronização pausada: %1").arg(error));
    }
}

// Adiciona (ou tira) o script na lista Ferramentas > Scripts da colecao de cenas ativa do OBS. O OBS precisa estar fechado.
void MainWindow::registerObsScript(bool add) {
    const QString script = Paths::obsScript();
    if (script.isEmpty()) { QMessageBox::warning(this, windowTitle(), tr("O script do OBS não foi encontrado junto do programa.")); return; }
    const QStringList configs = ObsScriptRegistration::obsConfigDirs();
    if (configs.isEmpty()) {
        QMessageBox::information(this, windowTitle(), tr("O OBS ainda não tem uma coleção de cenas. Abra o OBS uma vez, feche-o e tente de novo.\n\nOu adicione à mão: Ferramentas > Scripts > + e escolha:\n%1").arg(script));
        return;
    }
    QString message;
    const auto result = ObsScriptRegistration::apply(add ? ObsScriptRegistration::Action::Register : ObsScriptRegistration::Action::Unregister, script, configs.first(), Paths::isObsRunning, &message);
    switch (result) {
    case ObsScriptRegistration::Result::Ok:
        obsStatus_->setText(add ? tr("Script adicionado ao OBS (Ferramentas > Scripts), na coleção de cenas ativa. Abra o OBS.") : tr("Script removido da lista do OBS."));
        break;
    case ObsScriptRegistration::Result::ObsRunning:
        QMessageBox::information(this, windowTitle(), tr("O OBS está aberto: ele reescreveria a configuração ao fechar. Feche o OBS e tente de novo."));
        break;
    case ObsScriptRegistration::Result::NoCollection:
        QMessageBox::information(this, windowTitle(), tr("O OBS ainda não tem uma coleção de cenas. Abra o OBS uma vez, feche-o e tente de novo."));
        break;
    default:
        QMessageBox::warning(this, windowTitle(), tr("Não foi possível alterar a configuração do OBS: %1").arg(message));
    }
}

// ---------------------------------------------------------------- alertas
// Contagem regressiva arredondada para cima: o relogio mostra 1:30 ate o aviso sair.
static QString clockText(Ms time) {
    const int total = int(std::ceil(std::chrono::duration<double>(time).count()));
    return QString("%1:%2").arg(total / 60).arg(total % 60, 2, 10, QChar('0'));
}

QString MainWindow::alertDetail(const PlasmaReading &r) {
    if (!r.enabled) return tr("Alerta desligado");
    if (r.phase == PlasmaPhase::Equipped) return !r.gameText.isNull() ? tr("Equipado · %1 no jogo").arg(r.gameText) : tr("Equipado · restam %1").arg(clockText(r.remaining));
    if (r.phase == PlasmaPhase::Paused) return tr("Fora do slot · restam %1 (pausado)").arg(clockText(r.remaining));
    switch (alerts_.monitor().source()) {
    case PlasmaSource::NoTibia: return tr("Aguardando o Tibia");
    case PlasmaSource::NoAreas: return tr("Crie uma área sobre o slot do item");
    case PlasmaSource::NoObs: return tr("Sem imagem do jogo: escolha a janela do Tibia");
    default: return tr("Não equipado");
    }
}

void MainWindow::refreshAlerts() {
    for (auto &row : alertRows_) row.row->setDetail(alertDetail(alerts_.monitor().read(row.item)));
    const SpellCooldownMonitor &spell = alerts_.spell();
    spellRow_->setDetail(!spell.isEnabled() ? tr("Alerta desligado")
                         : spell.state() == SpellCooldownMonitor::State::Ready ? tr("Pronta")
                         : spell.state() == SpellCooldownMonitor::State::Cooldown
                             ? (spell.gameText().isNull() ? tr("Em recarga") : tr("Em recarga (%1)").arg(spell.gameText()))
                         : tr("Procurando o ícone na barra de ações"));
}

void MainWindow::scheduleEditorShot(const QString &path) {
    auto *poll = new QTimer(this);
    poll->setInterval(500);
    int ticks = 0;
    connect(poll, &QTimer::timeout, this, [this, poll, path, ticks]() mutable {
        if (++ticks > 120) { qWarning("editor-shot: o jogo nao foi capturado a tempo"); QApplication::exit(2); return; }
        if (!capture_.isRunning() || capture_.latest().isNull()) return;
        poll->stop();
        openEditor();
        QTimer::singleShot(1500, this, [this, path] {
            if (!editor_) { QApplication::exit(3); return; }
            editor_->grab().save(path);
            grab().save(path + ".main.png");
            QApplication::quit();
        });
    });
    poll->start();
}
