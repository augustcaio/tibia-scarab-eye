#pragma once
#include "AlertController.h"
#include "AreaEditorWindow.h"
#include "FrameCapture.h"
#include "FramelessWindow.h"
#include "Hotkeys.h"
#include "ObsPublisher.h"
#include "Overlay.h"
#include "PresetStore.h"
#include "StoneWidgets.h"
#include "WindowTracker.h"
#include <QComboBox>
#include <QCloseEvent>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QTimer>
#include <QWidget>
#include <memory>
#include <vector>

// Janela principal (porte de MainForm.cs): mostra se o Tibia esta sendo lido (ele e detectado sozinho), escolhe o preset do
// personagem e leva as acoes. Criar e ajustar areas acontece no editor. Os presets sao salvos sozinhos.
class MainWindow : public FramelessWindow {
    Q_OBJECT
public:
    MainWindow();
    // Diagnostico (--editor-shot=ARQUIVO): espera o jogo ser capturado, abre o editor, grava uma imagem dele e sai.
    void scheduleEditorShot(const QString &path);

protected:
    void closeEvent(QCloseEvent *) override;

private slots:
    void onTibiaChanged(const TibiaWindowInfo &info);
    void onFrame();
    void toggleMode();
    void toggleVisibility();
    void refreshAlerts();
    void openEditor();

private:
    enum class Lamp { Searching, Reading, Minimized, NoCapture };
    void setLamp(Lamp lamp, const QString &headline, const QString &detail);
    void showLamp();
    void updateStatus();
    QString alertDetail(const PlasmaReading &reading);
    void ensureCapture();
    void rebuildOverlays();
    void applyOverlayVisibility();
    QList<RegionSpec> activeRegions() const;
    void setStatus(const QString &text) { statusOverride_ = text; updateStatus(); }

    // Presets
    void refreshPresetList();
    void updateStates();
    Preset *ensureActive();
    void loadPreset(Preset *preset);
    bool askName(const QString &title, const QString &initial, bool initialEveryone, QString *name, bool *everyone);
    void newPreset();
    void renamePreset();
    void duplicatePreset();
    void deletePreset();
    void exportPresets(bool all);
    void importPresets();
    void saveStore();

    // OBS
    void toggleObsOutput();
    void startObsOutput();
    void stopObsOutput(bool tibiaGone = false);
    void tickObs();
    void registerObsScript(bool add);

    std::unique_ptr<WindowTracker> tracker_;
    FrameCapture capture_;
    Hotkeys hotkeys_;
    AlertController alerts_;
    PresetStore store_;
    Preset *active_ = nullptr;
    std::vector<std::unique_ptr<Overlay>> overlays_;
    TibiaWindowInfo tibia_;
    AreaEditorWindow *editor_ = nullptr;
    bool playMode_ = false, overlaysHidden_ = false, captureDeclined_ = false, binding_ = false;

    StatusLamp *lamp_;
    QLabel *areaInfo_, *obsStatus_, *status_;
    StoneButton *editorButton_, *obsButton_, *modeButton_, *visibilityButton_, *captureButton_, *newPreset_, *options_;
    QComboBox *presets_;
    QAction *duplicateAction_, *renameAction_, *deleteAction_, *exportOneAction_, *exportAllAction_;
    struct AlertRowWidgets { AlertRow *row; PlasmaItem item; };
    std::vector<AlertRowWidgets> alertRows_;
    AlertRow *spellRow_;
    QString statusOverride_;
    std::unique_ptr<ObsPublisher> obs_;
    QTimer obsTimer_;
    int obsFailures_ = 0;
};
