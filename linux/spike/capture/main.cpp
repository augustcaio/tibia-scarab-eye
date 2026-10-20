// Spike da Fase 0: captura de uma janela pelo portal xdg ScreenCast + PipeWire.
// Mede quadros por segundo e grava o primeiro quadro em /tmp/.../frame.png (caminho no argv[1]).
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusUnixFileDescriptor>
#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <unistd.h>
#include <QElapsedTimer>
#include <QImage>
#include <QThread>
#include <QEventLoop>
#include <QTimer>
#include <QVariantMap>
#include <atomic>
#include <pipewire/pipewire.h>
#include <spa/param/video/format-utils.h>
#include <spa/param/video/type-info.h>
#include <spa/debug/types.h>

static QString outPath;
static std::atomic<int> frames{0};
static QElapsedTimer clk;
static bool saved = false;

struct Data { pw_thread_loop *loop; pw_stream *stream; spa_video_info_raw fmt{}; };

static void onParam(void *ud, uint32_t id, const spa_pod *param) {
    auto *d = static_cast<Data *>(ud);
    if (!param || id != SPA_PARAM_Format) return;
    spa_video_info info{};
    spa_format_parse(param, &info.media_type, &info.media_subtype);
    if (info.media_subtype != SPA_MEDIA_SUBTYPE_raw) return;
    spa_format_video_raw_parse(param, &d->fmt);
    qInfo("formato: %s %ux%u", spa_debug_type_find_name(spa_type_video_format, d->fmt.format), d->fmt.size.width, d->fmt.size.height);
    uint8_t buf[1024];
    spa_pod_builder b = SPA_POD_BUILDER_INIT(buf, sizeof(buf));
    const spa_pod *p = (const spa_pod *)spa_pod_builder_add_object(&b, SPA_TYPE_OBJECT_ParamBuffers, SPA_PARAM_Buffers,
        SPA_PARAM_BUFFERS_dataType, SPA_POD_CHOICE_FLAGS_Int(1 << SPA_DATA_MemPtr));
    pw_stream_update_params(d->stream, &p, 1);
}

static void onProcess(void *ud) {
    auto *d = static_cast<Data *>(ud);
    pw_buffer *pb = pw_stream_dequeue_buffer(d->stream);
    if (!pb) return;
    spa_data &sd = pb->buffer->datas[0];
    if (sd.data && sd.chunk->size > 0) {
        if (!clk.isValid()) clk.start();
        frames++;
        if (!saved) {
            QImage::Format f = (d->fmt.format == SPA_VIDEO_FORMAT_RGBx || d->fmt.format == SPA_VIDEO_FORMAT_BGRx) ? QImage::Format_RGB32 : QImage::Format_ARGB32;
            QImage img((const uchar *)sd.data, d->fmt.size.width, d->fmt.size.height, sd.chunk->stride, f);
            img.save(outPath); saved = true;
            qInfo("primeiro quadro gravado em %s", qPrintable(outPath));
        }
    } else qInfo("quadro sem dados mapeados (dmabuf?) type=%u", sd.type);
    pw_stream_queue_buffer(d->stream, pb);
}

static const pw_stream_events events = { .version = PW_VERSION_STREAM_EVENTS, .param_changed = onParam, .process = onProcess };



class Rx : public QObject {
    Q_OBJECT
public:
    QEventLoop *l = nullptr; uint *c = nullptr; QVariantMap *r = nullptr; bool *g = nullptr;
public slots:
    void response(uint code, const QVariantMap &res) { *c = code; *r = res; *g = true; l->quit(); }
};

// Chama um método do portal e espera o sinal Response do Request correspondente.
static bool portal(QDBusConnection &bus, const QString &sender, const QString &method, const QVariantList &args, QVariantMap opts, QVariantMap &results, int timeoutMs = 120000) {
    static int n = 0;
    const QString tok = QString("tse%1").arg(++n);
    opts["handle_token"] = tok;
    const QString path = QString("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, tok);
    QEventLoop loop; uint code = 99; bool got = false;
    Rx rx; rx.l = &loop; rx.c = &code; rx.r = &results; rx.g = &got;
    bus.connect("org.freedesktop.portal.Desktop", path, "org.freedesktop.portal.Request", "Response", &rx, SLOT(response(uint, QVariantMap)));
    QDBusInterface sc("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", "org.freedesktop.portal.ScreenCast", bus);
    QVariantList a = args; a << opts;
    QDBusMessage reply = sc.callWithArgumentList(QDBus::Block, method, a);
    if (reply.type() == QDBusMessage::ErrorMessage) { qWarning("%s: %s", qPrintable(method), qPrintable(reply.errorMessage())); return false; }
    QTimer::singleShot(timeoutMs, &loop, &QEventLoop::quit);
    loop.exec();
    return got && code == 0;
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    outPath = argc > 1 ? argv[1] : "/tmp/frame.png";
    int seconds = argc > 2 ? atoi(argv[2]) : 10;
    auto bus = QDBusConnection::sessionBus();
    const QString sender = bus.baseService().mid(1).replace('.', '_');
    QDBusInterface sc("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", "org.freedesktop.portal.ScreenCast", bus);
    qInfo("portal ScreenCast v%u, tipos de fonte=%u, modos de cursor=%u", sc.property("version").toUInt(), sc.property("AvailableSourceTypes").toUInt(), sc.property("AvailableCursorModes").toUInt());

    QVariantMap res;
    if (!portal(bus, sender, "CreateSession", {}, {{"session_handle_token", "tse_session"}}, res)) return 1;
    const QString session = res["session_handle"].toString();
    qInfo("sessao: %s", qPrintable(session));
    // types=2 (janela), cursor_mode=1 (oculto), persist_mode=2 (guarda o token ate ser revogado)
    if (!portal(bus, sender, "SelectSources", {QVariant::fromValue(QDBusObjectPath(session))}, {{"types", 2u}, {"multiple", false}, {"cursor_mode", 1u}, {"persist_mode", 2u}}, res)) return 2;
    if (!portal(bus, sender, "Start", {QVariant::fromValue(QDBusObjectPath(session)), QString()}, {}, res)) { qWarning("Start cancelado ou falhou"); return 3; }
    qInfo("restore_token: %s", qPrintable(res["restore_token"].toString()));
    const QDBusArgument arg = res["streams"].value<QDBusArgument>();
    uint node = 0; QVariantMap props;
    arg.beginArray(); arg.beginStructure(); arg >> node >> props; arg.endStructure(); arg.endArray();
    qInfo("node pipewire: %u, tamanho=%s, posicao=%s, tipo=%u", node, qPrintable(props["size"].toString()), qPrintable(props["position"].toString()), props["source_type"].toUInt());

    QDBusInterface sc2("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", "org.freedesktop.portal.ScreenCast", bus);
    QDBusReply<QDBusUnixFileDescriptor> fdr = sc2.call(QDBus::Block, "OpenPipeWireRemote", QVariant::fromValue(QDBusObjectPath(session)), QVariantMap());
    if (!fdr.isValid()) { qWarning("OpenPipeWireRemote: %s", qPrintable(fdr.error().message())); return 4; }
    int fd = dup(fdr.value().fileDescriptor());

    pw_init(&argc, &argv);
    Data d{};
    d.loop = pw_thread_loop_new("tse", nullptr);
    pw_context *ctx = pw_context_new(pw_thread_loop_get_loop(d.loop), nullptr, 0);
    pw_thread_loop_lock(d.loop);
    pw_thread_loop_start(d.loop);
    pw_core *core = pw_context_connect_fd(ctx, fd, nullptr, 0);
    d.stream = pw_stream_new(core, "tibia-scarab-eye-spike", pw_properties_new(PW_KEY_MEDIA_TYPE, "Video", PW_KEY_MEDIA_CATEGORY, "Capture", nullptr));
    static spa_hook hook; pw_stream_add_listener(d.stream, &hook, &events, &d);
    uint8_t buf[2048]; spa_pod_builder b = SPA_POD_BUILDER_INIT(buf, sizeof(buf));
    spa_rectangle minr{1, 1}, maxr{8192, 8192}, defr{1280, 720};
    spa_fraction minf{0, 1}, maxf{240, 1}, deff{60, 1};
    const spa_pod *params[1];
    params[0] = (const spa_pod *)spa_pod_builder_add_object(&b, SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
        SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video), SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
        SPA_FORMAT_VIDEO_format, SPA_POD_CHOICE_ENUM_Id(4, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRA, SPA_VIDEO_FORMAT_RGBx),
        SPA_FORMAT_VIDEO_size, SPA_POD_CHOICE_RANGE_Rectangle(&defr, &minr, &maxr),
        SPA_FORMAT_VIDEO_framerate, SPA_POD_CHOICE_RANGE_Fraction(&deff, &minf, &maxf));
    pw_stream_connect(d.stream, PW_DIRECTION_INPUT, node, (pw_stream_flags)(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS), params, 1);
    pw_thread_loop_unlock(d.loop);

    QThread::sleep(seconds);
    qInfo("quadros recebidos: %d em %lld ms => %.1f fps", frames.load(), clk.isValid() ? clk.elapsed() : 0LL, clk.isValid() ? frames * 1000.0 / clk.elapsed() : 0.0);
    return 0;
}

#include "main.moc"
