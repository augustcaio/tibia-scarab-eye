#pragma once
#include "WindowTracker.h"

// Carrega resources/tibia-tracker.js no KWin; o script chama Update(json) neste objeto via D-Bus.
class KWinWindowTracker : public WindowTracker {
    Q_OBJECT
public:
    explicit KWinWindowTracker(QObject *parent = nullptr);
    ~KWinWindowTracker() override { stop(); }
    bool start() override;
    void stop() override;

public slots:
    // Chamado pelo script do KWin (D-Bus: br.tibiascarabeye.Tracker /Tracker Update).
    void Update(const QString &json);

private:
    bool registered_ = false, loaded_ = false;
    QString scriptPath_;
};
