#include "FrameCapture.h"
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusUnixFileDescriptor>
#include <QEventLoop>
#include <QSettings>
#include <QTimer>
#include <QVariantMap>
#include <pipewire/pipewire.h>
#include <spa/param/video/format-utils.h>
#include <unistd.h>

namespace {

// Recebe a resposta assincrona de um Request do portal.
class PortalReply : public QObject {
    Q_OBJECT
public:
    QEventLoop *loop = nullptr;
    uint code = 99;
    QVariantMap results;
    bool got = false;
public slots:
    void response(uint c, const QVariantMap &r) { code = c; results = r; got = true; if (loop) loop->quit(); }
};

bool portalCall(QDBusConnection &bus, const QString &method, const QVariantList &args, QVariantMap opts, QVariantMap *results, QString *error, int timeoutMs = 180000) {
    static int counter = 0;
    const QString token = QString("tse%1").arg(++counter);
    opts["handle_token"] = token;
    const QString sender = bus.baseService().mid(1).replace('.', '_');
    const QString path = QString("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
    QEventLoop loop;
    PortalReply reply;
    reply.loop = &loop;
    bus.connect("org.freedesktop.portal.Desktop", path, "org.freedesktop.portal.Request", "Response", &reply, SLOT(response(uint, QVariantMap)));
    QDBusInterface screencast("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", "org.freedesktop.portal.ScreenCast", bus);
    QVariantList all = args;
    all << opts;
    const QDBusMessage msg = screencast.callWithArgumentList(QDBus::Block, method, all);
    if (msg.type() == QDBusMessage::ErrorMessage) { *error = method + ": " + msg.errorMessage(); return false; }
    if (!reply.got) {
        QTimer::singleShot(timeoutMs, &loop, &QEventLoop::quit);
        loop.exec();
    }
    bus.disconnect("org.freedesktop.portal.Desktop", path, "org.freedesktop.portal.Request", "Response", &reply, SLOT(response(uint, QVariantMap)));
    if (!reply.got) { *error = method + ": sem resposta do portal"; return false; }
    if (reply.code != 0) { *error = method + (reply.code == 1 ? ": cancelado" : ": falhou"); return false; }
    *results = reply.results;
    return true;
}

} // namespace

// Estado do stream do PipeWire (vive no thread do PipeWire).
struct CaptureHooks {
    FrameCapture *owner = nullptr;
    pw_stream *stream = nullptr;
    spa_video_info_raw format{};
    spa_hook listener{};

    static void paramChanged(void *ud, uint32_t id, const spa_pod *param) {
        auto *h = static_cast<CaptureHooks *>(ud);
        if (!param || id != SPA_PARAM_Format) return;
        spa_video_info info{};
        if (spa_format_parse(param, &info.media_type, &info.media_subtype) < 0 || info.media_subtype != SPA_MEDIA_SUBTYPE_raw) return;
        spa_format_video_raw_parse(param, &h->format);
        uint8_t buffer[1024];
        spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
        const spa_pod *p = static_cast<const spa_pod *>(spa_pod_builder_add_object(&b, SPA_TYPE_OBJECT_ParamBuffers, SPA_PARAM_Buffers,
            SPA_PARAM_BUFFERS_dataType, SPA_POD_CHOICE_FLAGS_Int(1 << SPA_DATA_MemPtr)));
        pw_stream_update_params(h->stream, &p, 1);
    }

    static void process(void *ud) {
        auto *h = static_cast<CaptureHooks *>(ud);
        pw_buffer *pb = pw_stream_dequeue_buffer(h->stream);
        if (!pb) return;
        const spa_data &d = pb->buffer->datas[0];
        const uint32_t w = h->format.size.width, hgt = h->format.size.height;
        if (d.data && d.chunk->size > 0 && w > 0 && hgt > 0) {
            QImage image(int(w), int(hgt), QImage::Format_RGB32); // BGRx/BGRA em little-endian: sem troca de canais
            const int stride = d.chunk->stride > 0 ? d.chunk->stride : int(w) * 4;
            for (uint32_t y = 0; y < hgt; y++) memcpy(image.scanLine(int(y)), static_cast<const uint8_t *>(d.data) + size_t(y) * stride, size_t(w) * 4);
            h->owner->onFrame(image);
        }
        pw_stream_queue_buffer(h->stream, pb);
    }

    static void stateChanged(void *ud, pw_stream_state, pw_stream_state state, const char *) {
        auto *h = static_cast<CaptureHooks *>(ud);
        if (state == PW_STREAM_STATE_ERROR || state == PW_STREAM_STATE_UNCONNECTED) h->owner->onStreamEnded();
    }
};

static const pw_stream_events streamEvents = {
    .version = PW_VERSION_STREAM_EVENTS,
    .state_changed = CaptureHooks::stateChanged,
    .param_changed = CaptureHooks::paramChanged,
    .process = CaptureHooks::process,
};

FrameCapture::FrameCapture(QObject *parent) : QObject(parent) {
    static bool initialised = false;
    if (!initialised) { pw_init(nullptr, nullptr); initialised = true; }
}

FrameCapture::~FrameCapture() { stop(); }

QImage FrameCapture::latest() const {
    QMutexLocker lock(&mutex_);
    return latest_;
}

void FrameCapture::onFrame(const QImage &image) {
    {
        QMutexLocker lock(&mutex_);
        latest_ = image;
    }
    if (!pending_.exchange(true)) QMetaObject::invokeMethod(this, [this] { pending_ = false; emit frameReady(); }, Qt::QueuedConnection);
}

void FrameCapture::onStreamEnded() {
    QMetaObject::invokeMethod(this, [this] { if (running_) { stop(); emit stopped(); } }, Qt::QueuedConnection);
}

bool FrameCapture::openPortalSession(uint *node, int *fd) {
    auto bus = QDBusConnection::sessionBus();
    QVariantMap res;
    if (!portalCall(bus, "CreateSession", {}, {{"session_handle_token", "tse_session"}}, &res, &error_)) return false;
    sessionPath_ = res["session_handle"].toString();
    const QDBusObjectPath session(sessionPath_);

    QSettings settings;
    QVariantMap options{{"types", 2u}, {"multiple", false}, {"cursor_mode", 1u}, {"persist_mode", 2u}}; // janela, sem cursor, token persistente
    const QString token = settings.value("capture/restoreToken").toString();
    if (!token.isEmpty()) options["restore_token"] = token;
    if (!portalCall(bus, "SelectSources", {QVariant::fromValue(session)}, options, &res, &error_)) return false;
    if (!portalCall(bus, "Start", {QVariant::fromValue(session), QString()}, {}, &res, &error_)) return false;
    if (!res["restore_token"].toString().isEmpty()) settings.setValue("capture/restoreToken", res["restore_token"].toString());

    const QDBusArgument streams = res["streams"].value<QDBusArgument>();
    QVariantMap props;
    streams.beginArray();
    if (streams.atEnd()) { error_ = "O portal não devolveu nenhuma janela."; return false; }
    streams.beginStructure(); streams >> *node >> props; streams.endStructure();
    streams.endArray();

    QDBusInterface screencast("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", "org.freedesktop.portal.ScreenCast", bus);
    QDBusReply<QDBusUnixFileDescriptor> remote = screencast.call(QDBus::Block, "OpenPipeWireRemote", QVariant::fromValue(session), QVariantMap());
    if (!remote.isValid()) { error_ = "OpenPipeWireRemote: " + remote.error().message(); return false; }
    *fd = dup(remote.value().fileDescriptor());
    return *fd >= 0;
}

void FrameCapture::closePortalSession() {
    if (sessionPath_.isEmpty()) return;
    QDBusInterface session("org.freedesktop.portal.Desktop", sessionPath_, "org.freedesktop.portal.Session", QDBusConnection::sessionBus());
    session.call("Close");
    sessionPath_.clear();
}

bool FrameCapture::start() {
    if (running_) return true;
    error_.clear();
    uint node = 0;
    int fd = -1;
    if (!openPortalSession(&node, &fd)) { closePortalSession(); return false; }

    loop_ = pw_thread_loop_new("tibia-scarab-eye", nullptr);
    context_ = pw_context_new(pw_thread_loop_get_loop(loop_), nullptr, 0);
    pw_thread_loop_start(loop_);
    pw_thread_loop_lock(loop_);
    core_ = pw_context_connect_fd(context_, fd, nullptr, 0);
    if (!core_) { pw_thread_loop_unlock(loop_); error_ = "Não foi possível conectar ao PipeWire."; stop(); return false; }

    auto *hooks = new CaptureHooks;
    hooks->owner = this;
    hooks_ = hooks;
    stream_ = pw_stream_new(core_, "Tibia Scarab Eye", pw_properties_new(PW_KEY_MEDIA_TYPE, "Video", PW_KEY_MEDIA_CATEGORY, "Capture", nullptr));
    hooks->stream = stream_;
    pw_stream_add_listener(stream_, &hooks->listener, &streamEvents, hooks);

    uint8_t buffer[2048];
    spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
    const spa_rectangle minSize{1, 1}, maxSize{8192, 8192}, defSize{1280, 720};
    const spa_fraction minRate{0, 1}, maxRate{240, 1}, defRate{60, 1};
    const spa_pod *params[1] = {static_cast<const spa_pod *>(spa_pod_builder_add_object(&b, SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
        SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video), SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
        SPA_FORMAT_VIDEO_format, SPA_POD_CHOICE_ENUM_Id(3, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRA),
        SPA_FORMAT_VIDEO_size, SPA_POD_CHOICE_RANGE_Rectangle(&defSize, &minSize, &maxSize),
        SPA_FORMAT_VIDEO_framerate, SPA_POD_CHOICE_RANGE_Fraction(&defRate, &minRate, &maxRate)))};
    pw_stream_connect(stream_, PW_DIRECTION_INPUT, node, pw_stream_flags(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS), params, 1);
    pw_thread_loop_unlock(loop_);
    running_ = true;
    return true;
}

void FrameCapture::stop() {
    const bool had = loop_ != nullptr;
    if (had) {
        pw_thread_loop_lock(loop_);
        if (stream_) { pw_stream_destroy(stream_); stream_ = nullptr; }
        if (core_) { pw_core_disconnect(core_); core_ = nullptr; }
        pw_thread_loop_unlock(loop_);
        pw_thread_loop_stop(loop_);
        if (context_) { pw_context_destroy(context_); context_ = nullptr; }
        pw_thread_loop_destroy(loop_);
        loop_ = nullptr;
    }
    delete static_cast<CaptureHooks *>(hooks_);
    hooks_ = nullptr;
    closePortalSession();
    running_ = false;
    QMutexLocker lock(&mutex_);
    latest_ = QImage();
}

#include "FrameCapture.moc"
