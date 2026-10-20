#pragma once
#include <QImage>
#include <QMutex>
#include <QObject>
#include <atomic>

struct pw_thread_loop;
struct pw_context;
struct pw_core;
struct pw_stream;

// Captura da janela do Tibia pelo portal xdg ScreenCast + PipeWire. Substitui as miniaturas do DWM do app Windows e,
// como o cliente Linux nao bloqueia a captura, tambem entrega os pixels que o app Windows so conseguia ler pelo OBS.
// O portal pede ao usuario a janela (uma vez; o restore_token guarda a escolha).
class FrameCapture : public QObject {
    Q_OBJECT
public:
    explicit FrameCapture(QObject *parent = nullptr);
    ~FrameCapture() override;

    bool isRunning() const { return running_; }
    // Bloqueia (com laco de eventos) ate o usuario escolher a janela. false se cancelou ou falhou.
    bool start();
    void stop();
    // O quadro mais recente (copia barata, compartilhada); nulo antes do primeiro.
    QImage latest() const;
    QString lastError() const { return error_; }

signals:
    // Ha um quadro novo (coalescido: varios quadros seguidos geram um sinal so).
    void frameReady();
    void stopped();

private:
    friend struct CaptureHooks;
    void onFrame(const QImage &image);
    void onStreamEnded();
    bool openPortalSession(uint *node, int *fd);
    void closePortalSession();

    mutable QMutex mutex_;
    QImage latest_;
    std::atomic<bool> pending_{false};
    bool running_ = false;
    QString error_, sessionPath_;
    pw_thread_loop *loop_ = nullptr;
    pw_context *context_ = nullptr;
    pw_core *core_ = nullptr;
    pw_stream *stream_ = nullptr;
    void *hooks_ = nullptr;
};
