/* screen_wl.c - the screen and the input of Wayland for the forms runtime on Linux (Phase 59, wqweto's VbVncServer):
 * Wayland lets no program read the screen or move the pointer of others; the desktop's portals do, with the user's
 * consent (xdg-desktop-portal: the dialog of GNOME / KDE the first time). A session of the RemoteDesktop portal with
 * the screen of the ScreenCast portal in it - CreateSession, SelectDevices (keyboard, pointer), SelectSources (a
 * monitor, the cursor drawn in it), Start (the dialog), OpenPipeWireRemote - gives a PipeWire stream of the screen
 * (its frames: lbw_grab, BitBlt from the desktop's DC) and the Notify... calls of the input (NotifyPointerMotion-
 * Absolute, NotifyPointerButton, NotifyPointerAxisDiscrete, NotifyKeyboardKeysym: mouse_event, keybd_event,
 * SendInput). The portal's answers come in a thread of their own, so the program goes on while the dialog waits (no
 * frame yet: the picture is black, as the screen of Windows behind the secure desktop). The restore token of the
 * portal (persist_mode 2) is kept in ~/.config/linbasic-studio/portal/<program>.token: the dialog only once.
 * libdbus-1 and libpipewire-0.3 are opened with dlopen (a program needs neither); their headers when the runtime is
 * built (else: no Wayland screen, the functions answer 0).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#if defined(__has_include)
#if __has_include(<dbus/dbus.h>) && __has_include(<pipewire/pipewire.h>) && __has_include(<spa/param/video/format-utils.h>)
#define LBW_PORTAL 1
#endif
#endif
#ifdef LBW_PORTAL
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <dbus/dbus.h>
#include <pipewire/pipewire.h>
#include <spa/param/video/format-utils.h>
#include <spa/param/buffers.h>
#include <spa/debug/types.h>

/* ---------------------------------------------------------------- libdbus-1 */
static struct {
    void (*error_init)(DBusError *);
    dbus_bool_t (*error_is_set)(const DBusError *);
    void (*error_free)(DBusError *);
    dbus_bool_t (*threads_init_default)(void);
    DBusConnection *(*bus_get_private)(DBusBusType, DBusError *);
    const char *(*bus_get_unique_name)(DBusConnection *);
    void (*set_exit_on_disconnect)(DBusConnection *, dbus_bool_t);
    void (*bus_add_match)(DBusConnection *, const char *, DBusError *);
    DBusMessage *(*new_method_call)(const char *, const char *, const char *, const char *);
    void (*iter_init_append)(DBusMessage *, DBusMessageIter *);
    dbus_bool_t (*iter_append_basic)(DBusMessageIter *, int, const void *);
    dbus_bool_t (*iter_open_container)(DBusMessageIter *, int, const char *, DBusMessageIter *);
    dbus_bool_t (*iter_close_container)(DBusMessageIter *, DBusMessageIter *);
    DBusMessage *(*send_with_reply_and_block)(DBusConnection *, DBusMessage *, int, DBusError *);
    dbus_bool_t (*send)(DBusConnection *, DBusMessage *, dbus_uint32_t *);
    void (*flush)(DBusConnection *);
    void (*message_unref)(DBusMessage *);
    dbus_bool_t (*iter_init)(DBusMessage *, DBusMessageIter *);
    int (*iter_get_arg_type)(DBusMessageIter *);
    void (*iter_get_basic)(DBusMessageIter *, void *);
    void (*iter_recurse)(DBusMessageIter *, DBusMessageIter *);
    dbus_bool_t (*iter_next)(DBusMessageIter *);
    dbus_bool_t (*read_write)(DBusConnection *, int);
    DBusMessage *(*pop_message)(DBusConnection *);
    dbus_bool_t (*is_signal)(DBusMessage *, const char *, const char *);
    const char *(*get_path)(DBusMessage *);
} D;
/* ---------------------------------------------------------------- libpipewire-0.3 */
static struct {
    void (*init)(int *, char ***);
    struct pw_thread_loop *(*thread_loop_new)(const char *, const struct spa_dict *);
    struct pw_loop *(*thread_loop_get_loop)(struct pw_thread_loop *);
    int (*thread_loop_start)(struct pw_thread_loop *);
    void (*thread_loop_lock)(struct pw_thread_loop *);
    void (*thread_loop_unlock)(struct pw_thread_loop *);
    struct pw_context *(*context_new)(struct pw_loop *, struct pw_properties *, size_t);
    struct pw_core *(*context_connect_fd)(struct pw_context *, int, struct pw_properties *, size_t);
    struct pw_stream *(*stream_new)(struct pw_core *, const char *, struct pw_properties *);
    void (*stream_add_listener)(struct pw_stream *, struct spa_hook *, const struct pw_stream_events *, void *);
    int (*stream_connect)(struct pw_stream *, enum spa_direction, uint32_t, enum pw_stream_flags, const struct spa_pod **, uint32_t);
    struct pw_buffer *(*stream_dequeue_buffer)(struct pw_stream *);
    int (*stream_queue_buffer)(struct pw_stream *, struct pw_buffer *);
    int (*stream_update_params)(struct pw_stream *, const struct spa_pod **, uint32_t);
    struct pw_properties *(*properties_new)(const char *, ...);
} P;
#define SYM(h, s, f, n) (*(void **)&s.f = dlsym(h, n))

static pthread_mutex_t mx = PTHREAD_MUTEX_INITIALIZER;
static int state;                               /* 0 none, 1 asking the portal, 2 streaming, -1 failed */
static int want_input;
static DBusConnection *bus;                     /* (the private connection of the portal's thread; the input too) */
static char session[256];
static uint32_t node, devices;
static int pw_fd = -1;
static unsigned char *frame;                    /* the last frame, B G R X */
static int fw, fh, fstride, fswap;              /* its size; fswap: R and B the other way (RGBx / RGBA) */
static int sw0, sh0;                            /* the size of the stream the portal gave */
static struct spa_video_info vinfo;
static struct pw_thread_loop *loop;
static struct pw_stream *stream;
static struct spa_hook stream_hook;
static int trace;

static int load_libs(void)
{
    void *d = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_GLOBAL);
    void *p = dlopen("libpipewire-0.3.so.0", RTLD_NOW | RTLD_GLOBAL);
    if (!d || !p) { if (trace) fprintf(stderr, "wayland: no %s\n", d ? "libpipewire-0.3" : "libdbus-1"); return 0; }
    SYM(d, D, error_init, "dbus_error_init"); SYM(d, D, error_is_set, "dbus_error_is_set"); SYM(d, D, error_free, "dbus_error_free");
    SYM(d, D, threads_init_default, "dbus_threads_init_default"); SYM(d, D, bus_get_private, "dbus_bus_get_private");
    SYM(d, D, bus_get_unique_name, "dbus_bus_get_unique_name");
    SYM(d, D, set_exit_on_disconnect, "dbus_connection_set_exit_on_disconnect"); SYM(d, D, bus_add_match, "dbus_bus_add_match");
    SYM(d, D, new_method_call, "dbus_message_new_method_call"); SYM(d, D, iter_init_append, "dbus_message_iter_init_append");
    SYM(d, D, iter_append_basic, "dbus_message_iter_append_basic");
    SYM(d, D, iter_open_container, "dbus_message_iter_open_container");
    SYM(d, D, iter_close_container, "dbus_message_iter_close_container");
    SYM(d, D, send_with_reply_and_block, "dbus_connection_send_with_reply_and_block");
    SYM(d, D, send, "dbus_connection_send"); SYM(d, D, flush, "dbus_connection_flush");
    SYM(d, D, message_unref, "dbus_message_unref"); SYM(d, D, iter_init, "dbus_message_iter_init");
    SYM(d, D, iter_get_arg_type, "dbus_message_iter_get_arg_type"); SYM(d, D, iter_get_basic, "dbus_message_iter_get_basic");
    SYM(d, D, iter_recurse, "dbus_message_iter_recurse"); SYM(d, D, iter_next, "dbus_message_iter_next");
    SYM(d, D, read_write, "dbus_connection_read_write"); SYM(d, D, pop_message, "dbus_connection_pop_message");
    SYM(d, D, is_signal, "dbus_message_is_signal"); SYM(d, D, get_path, "dbus_message_get_path");
    SYM(p, P, init, "pw_init"); SYM(p, P, thread_loop_new, "pw_thread_loop_new");
    SYM(p, P, thread_loop_get_loop, "pw_thread_loop_get_loop"); SYM(p, P, thread_loop_start, "pw_thread_loop_start");
    SYM(p, P, thread_loop_lock, "pw_thread_loop_lock"); SYM(p, P, thread_loop_unlock, "pw_thread_loop_unlock");
    SYM(p, P, context_new, "pw_context_new"); SYM(p, P, context_connect_fd, "pw_context_connect_fd");
    SYM(p, P, stream_new, "pw_stream_new"); SYM(p, P, stream_add_listener, "pw_stream_add_listener");
    SYM(p, P, stream_connect, "pw_stream_connect"); SYM(p, P, stream_dequeue_buffer, "pw_stream_dequeue_buffer");
    SYM(p, P, stream_queue_buffer, "pw_stream_queue_buffer"); SYM(p, P, stream_update_params, "pw_stream_update_params");
    SYM(p, P, properties_new, "pw_properties_new");
    void **f = (void **)&D;
    for (size_t i = 0; i < sizeof D / sizeof(void *); i++) if (!f[i]) return 0;
    f = (void **)&P;
    for (size_t i = 0; i < sizeof P / sizeof(void *); i++) if (!f[i]) return 0;
    return 1;
}

/* ---- a{sv} of the portal's options */
static void dict_begin(DBusMessageIter *it, DBusMessageIter *dict) { D.iter_open_container(it, DBUS_TYPE_ARRAY, "{sv}", dict); }
static void dict_entry(DBusMessageIter *dict, const char *key, int type, const char *sig, const void *val)
{
    DBusMessageIter e, v;
    D.iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, 0, &e);
    D.iter_append_basic(&e, DBUS_TYPE_STRING, &key);
    D.iter_open_container(&e, DBUS_TYPE_VARIANT, sig, &v);
    D.iter_append_basic(&v, type, val);
    D.iter_close_container(&e, &v);
    D.iter_close_container(dict, &e);
}
static const char *PORTAL = "org.freedesktop.portal.Desktop", *OBJ = "/org/freedesktop/portal/desktop";
static int token_n;
/* a request of the portal: the method with its arguments (fill) and the options of a handle_token; then the
   Response signal of the request (its results: parse). 0 response: done */
typedef void (*fillfn)(DBusMessageIter *it, void *ud);
typedef void (*parsefn)(DBusMessageIter *results, void *ud);
static char sender[128];
static int request(const char *iface, const char *method, fillfn fill, void (*opts)(DBusMessageIter *dict, void *ud),
                   parsefn parse, void *ud, int wait_s)
{
    char tok[64], path[300], rule[600];
    snprintf(tok, sizeof tok, "lbvc%d_%d", (int)getpid(), ++token_n);
    snprintf(path, sizeof path, "%s/request/%s/%s", OBJ, sender, tok);
    snprintf(rule, sizeof rule, "type='signal',interface='org.freedesktop.portal.Request',member='Response',path='%s'", path);
    DBusError e; D.error_init(&e);
    D.bus_add_match(bus, rule, &e);
    if (D.error_is_set(&e)) { D.error_free(&e); return -1; }
    DBusMessage *m = D.new_method_call(PORTAL, OBJ, iface, method);
    DBusMessageIter it, dict;
    D.iter_init_append(m, &it);
    if (fill) fill(&it, ud);
    dict_begin(&it, &dict);
    const char *t = tok;
    dict_entry(&dict, "handle_token", DBUS_TYPE_STRING, "s", &t);
    if (opts) opts(&dict, ud);
    D.iter_close_container(&it, &dict);
    DBusMessage *r = D.send_with_reply_and_block(bus, m, 30000, &e);
    D.message_unref(m);
    if (!r) { if (trace) fprintf(stderr, "wayland: %s.%s: %s\n", iface, method, e.message ? e.message : "?"); D.error_free(&e); return -1; }
    D.message_unref(r);
    time_t end = time(0) + wait_s;
    while (time(0) < end) {
        D.read_write(bus, 200);
        DBusMessage *s;
        while ((s = D.pop_message(bus))) {
            if (D.is_signal(s, "org.freedesktop.portal.Request", "Response") && D.get_path(s) && !strcmp(D.get_path(s), path)) {
                DBusMessageIter ri, res;
                dbus_uint32_t code = 2;
                if (D.iter_init(s, &ri) && D.iter_get_arg_type(&ri) == DBUS_TYPE_UINT32) {
                    D.iter_get_basic(&ri, &code);
                    if (D.iter_next(&ri) && D.iter_get_arg_type(&ri) == DBUS_TYPE_ARRAY) {
                        D.iter_recurse(&ri, &res);
                        if (code == 0 && parse) parse(&res, ud);
                    }
                }
                D.message_unref(s);
                if (trace) fprintf(stderr, "wayland: %s.%s: response %u\n", iface, method, code);
                return (int)code;
            }
            D.message_unref(s);
        }
    }
    return -2;
}
/* the value of key in a{sv} results: its variant (1), or 0 */
static int find_key(DBusMessageIter *results, const char *key, DBusMessageIter *val)
{
    DBusMessageIter a = *results;
    while (D.iter_get_arg_type(&a) == DBUS_TYPE_DICT_ENTRY) {
        DBusMessageIter e; const char *k = 0;
        D.iter_recurse(&a, &e);
        D.iter_get_basic(&e, &k);
        if (k && !strcmp(k, key) && D.iter_next(&e)) { D.iter_recurse(&e, val); return 1; }
        if (!D.iter_next(&a)) break;
    }
    return 0;
}
static void parse_session(DBusMessageIter *r, void *ud)
{
    (void)ud;
    DBusMessageIter v; const char *s = 0;
    if (find_key(r, "session_handle", &v) && (D.iter_get_arg_type(&v) == DBUS_TYPE_STRING || D.iter_get_arg_type(&v) == DBUS_TYPE_OBJECT_PATH)) {
        D.iter_get_basic(&v, &s);
        if (s) snprintf(session, sizeof session, "%s", s);
    }
}
static void opts_session(DBusMessageIter *d, void *ud)
{
    (void)ud;
    char st[64]; snprintf(st, sizeof st, "lbvcs%d", (int)getpid());
    const char *s = st;
    dict_entry(d, "session_handle_token", DBUS_TYPE_STRING, "s", &s);
}
static void fill_session(DBusMessageIter *it, void *ud) { (void)ud; const char *s = session; D.iter_append_basic(it, DBUS_TYPE_OBJECT_PATH, &s); }
static void fill_start(DBusMessageIter *it, void *ud)
{
    (void)ud;
    const char *s = session, *parent = "";
    D.iter_append_basic(it, DBUS_TYPE_OBJECT_PATH, &s);
    D.iter_append_basic(it, DBUS_TYPE_STRING, &parent);
}
static char token_file[512], restore[256];
static void opts_devices(DBusMessageIter *d, void *ud)
{
    (void)ud;
    dbus_uint32_t types = 3, persist = 2;       /* KEYBOARD | POINTER; persist until revoked */
    dict_entry(d, "types", DBUS_TYPE_UINT32, "u", &types);
    dict_entry(d, "persist_mode", DBUS_TYPE_UINT32, "u", &persist);
    if (restore[0]) { const char *r = restore; dict_entry(d, "restore_token", DBUS_TYPE_STRING, "s", &r); }
}
static void opts_sources(DBusMessageIter *d, void *ud)
{
    int rd = ud != 0;
    dbus_uint32_t types = 1, cursor = 2, persist = 2;   /* MONITOR; the cursor in the picture */
    dbus_bool_t multiple = 0;
    dict_entry(d, "types", DBUS_TYPE_UINT32, "u", &types);
    dict_entry(d, "multiple", DBUS_TYPE_BOOLEAN, "b", &multiple);
    dict_entry(d, "cursor_mode", DBUS_TYPE_UINT32, "u", &cursor);
    if (!rd) {                                  /* (a ScreenCast session alone: its own token) */
        dict_entry(d, "persist_mode", DBUS_TYPE_UINT32, "u", &persist);
        if (restore[0]) { const char *r = restore; dict_entry(d, "restore_token", DBUS_TYPE_STRING, "s", &r); }
    }
}
static void parse_start(DBusMessageIter *r, void *ud)
{
    (void)ud;
    DBusMessageIter v;
    if (find_key(r, "devices", &v) && D.iter_get_arg_type(&v) == DBUS_TYPE_UINT32) D.iter_get_basic(&v, &devices);
    if (find_key(r, "restore_token", &v) && D.iter_get_arg_type(&v) == DBUS_TYPE_STRING) {
        const char *t = 0; D.iter_get_basic(&v, &t);
        if (t && token_file[0]) { FILE *f = fopen(token_file, "w"); if (f) { fputs(t, f); fclose(f); } }
    }
    if (!find_key(r, "streams", &v) || D.iter_get_arg_type(&v) != DBUS_TYPE_ARRAY) return;
    DBusMessageIter a, st;
    D.iter_recurse(&v, &a);
    if (D.iter_get_arg_type(&a) != DBUS_TYPE_STRUCT) return;
    D.iter_recurse(&a, &st);
    D.iter_get_basic(&st, &node);
    if (D.iter_next(&st) && D.iter_get_arg_type(&st) == DBUS_TYPE_ARRAY) {
        DBusMessageIter props, sz, s2;
        D.iter_recurse(&st, &props);
        if (find_key(&props, "size", &sz) && D.iter_get_arg_type(&sz) == DBUS_TYPE_STRUCT) {
            dbus_int32_t w = 0, h = 0;
            D.iter_recurse(&sz, &s2); D.iter_get_basic(&s2, &w); D.iter_next(&s2); D.iter_get_basic(&s2, &h);
            sw0 = w; sh0 = h;
        }
    }
}
static int open_remote(int rd)
{
    DBusError e; D.error_init(&e);
    DBusMessage *m = D.new_method_call(PORTAL, OBJ, "org.freedesktop.portal.ScreenCast", "OpenPipeWireRemote");
    DBusMessageIter it, dict;
    D.iter_init_append(m, &it);
    const char *s = session;
    D.iter_append_basic(&it, DBUS_TYPE_OBJECT_PATH, &s);
    dict_begin(&it, &dict);
    D.iter_close_container(&it, &dict);
    DBusMessage *r = D.send_with_reply_and_block(bus, m, 30000, &e);
    D.message_unref(m);
    (void)rd;
    if (!r) { if (trace) fprintf(stderr, "wayland: OpenPipeWireRemote: %s\n", e.message ? e.message : "?"); D.error_free(&e); return -1; }
    DBusMessageIter ri;
    int fd = -1;
    if (D.iter_init(r, &ri) && D.iter_get_arg_type(&ri) == DBUS_TYPE_UNIX_FD) D.iter_get_basic(&ri, &fd);
    D.message_unref(r);
    return fd;
}

/* ---- PipeWire: the frames of the stream */
static void on_param_changed(void *data, uint32_t id, const struct spa_pod *param)
{
    (void)data;
    if (!param || id != SPA_PARAM_Format) return;
    if (spa_format_parse(param, &vinfo.media_type, &vinfo.media_subtype) < 0) return;
    if (vinfo.media_type != SPA_MEDIA_TYPE_video || vinfo.media_subtype != SPA_MEDIA_SUBTYPE_raw) return;
    if (spa_format_video_raw_parse(param, &vinfo.info.raw) < 0) return;
    uint8_t buf[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buf, sizeof buf);
    const struct spa_pod *p[1];
    p[0] = spa_pod_builder_add_object(&b, SPA_TYPE_OBJECT_ParamBuffers, SPA_PARAM_Buffers,
        SPA_PARAM_BUFFERS_dataType, SPA_POD_CHOICE_FLAGS_Int((1 << SPA_DATA_MemPtr) | (1 << SPA_DATA_MemFd)));
    P.stream_update_params(stream, p, 1);
    if (trace) fprintf(stderr, "wayland: the stream %ux%u, format %u\n", vinfo.info.raw.size.width, vinfo.info.raw.size.height,
                       vinfo.info.raw.format);
}
static void on_process(void *data)
{
    (void)data;
    struct pw_buffer *b = P.stream_dequeue_buffer(stream), *nb;
    if (!b) return;
    while ((nb = P.stream_dequeue_buffer(stream))) { P.stream_queue_buffer(stream, b); b = nb; }   /* (the newest) */
    struct spa_buffer *sb = b->buffer;
    struct spa_data *d = &sb->datas[0];
    void *base = d->data;
    void *mapped = 0;
    if (!base && d->type == SPA_DATA_MemFd && d->fd >= 0) {
        mapped = mmap(0, d->maxsize + d->mapoffset, PROT_READ, MAP_PRIVATE, (int)d->fd, 0);
        base = mapped == MAP_FAILED ? 0 : (char *)mapped + d->mapoffset;
    }
    int w = (int)vinfo.info.raw.size.width, h = (int)vinfo.info.raw.size.height;
    int stride = d->chunk && d->chunk->stride > 0 ? d->chunk->stride : w * 4;
    uint32_t f = vinfo.info.raw.format;
    if (base && w > 0 && h > 0 && (f == SPA_VIDEO_FORMAT_BGRx || f == SPA_VIDEO_FORMAT_BGRA || f == SPA_VIDEO_FORMAT_RGBx ||
                                   f == SPA_VIDEO_FORMAT_RGBA)) {
        pthread_mutex_lock(&mx);
        if (fw != w || fh != h) { free(frame); frame = (unsigned char *)malloc((size_t)w * h * 4); fw = w; fh = h; }
        if (frame) {
            const unsigned char *src = (const unsigned char *)base + (d->chunk ? d->chunk->offset : 0);
            for (int y = 0; y < h; y++) memcpy(frame + (size_t)y * w * 4, src + (size_t)y * stride, (size_t)w * 4);
            fstride = w * 4;
            fswap = f == SPA_VIDEO_FORMAT_RGBx || f == SPA_VIDEO_FORMAT_RGBA;
        }
        pthread_mutex_unlock(&mx);
        if (state == 1) state = 2;
    }
    if (mapped && mapped != MAP_FAILED) munmap(mapped, d->maxsize + d->mapoffset);
    P.stream_queue_buffer(stream, b);
}
static const struct pw_stream_events stream_events = {
    PW_VERSION_STREAM_EVENTS, .param_changed = on_param_changed, .process = on_process,
};
static int stream_start(int fd)
{
    P.init(0, 0);
    loop = P.thread_loop_new("lbvc-screen", 0);
    if (!loop) return 0;
    struct pw_context *ctx = P.context_new(P.thread_loop_get_loop(loop), 0, 0);
    if (!ctx || P.thread_loop_start(loop) < 0) return 0;
    P.thread_loop_lock(loop);
    struct pw_core *core = P.context_connect_fd(ctx, fd, 0, 0);
    if (!core) { P.thread_loop_unlock(loop); return 0; }
    stream = P.stream_new(core, "LinBASIC screen", P.properties_new(PW_KEY_MEDIA_TYPE, "Video", PW_KEY_MEDIA_CATEGORY, "Capture",
                                                                   PW_KEY_MEDIA_ROLE, "Screen", NULL));
    if (!stream) { P.thread_loop_unlock(loop); return 0; }
    P.stream_add_listener(stream, &stream_hook, &stream_events, 0);
    uint8_t buf[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buf, sizeof buf);
    const struct spa_pod *params[1];
    params[0] = spa_pod_builder_add_object(&b, SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
        SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video),
        SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
        SPA_FORMAT_VIDEO_format, SPA_POD_CHOICE_ENUM_Id(5, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRA,
                                                        SPA_VIDEO_FORMAT_RGBx, SPA_VIDEO_FORMAT_RGBA),
        SPA_FORMAT_VIDEO_size, SPA_POD_CHOICE_RANGE_Rectangle(&SPA_RECTANGLE(sw0 > 0 ? (uint32_t)sw0 : 1920, sh0 > 0 ? (uint32_t)sh0 : 1080),
                                                              &SPA_RECTANGLE(1, 1), &SPA_RECTANGLE(16384, 16384)),
        SPA_FORMAT_VIDEO_framerate, SPA_POD_CHOICE_RANGE_Fraction(&SPA_FRACTION(30, 1), &SPA_FRACTION(0, 1), &SPA_FRACTION(240, 1)));
    int r = P.stream_connect(stream, SPA_DIRECTION_INPUT, node, PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS, params, 1);
    P.thread_loop_unlock(loop);
    if (trace) fprintf(stderr, "wayland: PipeWire node %u: %d\n", node, r);
    return r >= 0;
}

/* the portal's thread: the session, the dialog, the stream */
static void *portal_main(void *arg)
{
    (void)arg;
    int rd = 1, r;
    r = request("org.freedesktop.portal.RemoteDesktop", "CreateSession", 0, opts_session, parse_session, 0, 30);
    if (r != 0 || !session[0]) {                /* (no RemoteDesktop: the screen alone) */
        rd = 0;
        r = request("org.freedesktop.portal.ScreenCast", "CreateSession", 0, opts_session, parse_session, 0, 30);
    }
    if (r != 0 || !session[0]) goto fail;
    if (rd && request("org.freedesktop.portal.RemoteDesktop", "SelectDevices", fill_session, opts_devices, 0, 0, 30) != 0) goto fail;
    if (request("org.freedesktop.portal.ScreenCast", "SelectSources", fill_session, opts_sources, 0, (void *)(intptr_t)rd, 30) != 0)
        goto fail;
    if (request(rd ? "org.freedesktop.portal.RemoteDesktop" : "org.freedesktop.portal.ScreenCast", "Start", fill_start, 0,
                parse_start, 0, 600) != 0 || !node)
        goto fail;
    pw_fd = open_remote(rd);
    if (pw_fd < 0 || !stream_start(pw_fd)) goto fail;
    if (!rd) devices = 0;
    return 0;
fail:
    if (trace) fprintf(stderr, "wayland: no screen from the portal\n");
    state = -1;
    return 0;
}
int lbw_open(int input)
{
    if (input) want_input = 1;
    if (state) return state > 0;
    trace = getenv("VBRT_TRACE") != 0;
    state = -1;
    if (!load_libs()) return 0;
    D.threads_init_default();
    DBusError e; D.error_init(&e);
    bus = D.bus_get_private(DBUS_BUS_SESSION, &e);
    if (!bus) { if (trace) fprintf(stderr, "wayland: no session bus\n"); D.error_free(&e); return 0; }
    D.set_exit_on_disconnect(bus, 0);
    const char *u = D.bus_get_unique_name(bus);
    if (!u) return 0;
    int k = 0;
    for (const char *p = u + (u[0] == ':'); *p && k < 120; p++) sender[k++] = *p == '.' ? '_' : *p;
    sender[k] = 0;
    const char *home = getenv("HOME");
    char exe[256] = "program";
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n > 0) exe[n] = 0;
    const char *base = strrchr(exe, '/');
    if (home) {
        char dir[400];
        snprintf(dir, sizeof dir, "%s/.config/linbasic-studio/portal", home);
        char d1[400], d2[400];
        snprintf(d1, sizeof d1, "%s/.config", home);
        snprintf(d2, sizeof d2, "%s/.config/linbasic-studio", home);
        mkdir(d1, 0700); mkdir(d2, 0700); mkdir(dir, 0700);
        snprintf(token_file, sizeof token_file, "%s/%s.token", dir, base ? base + 1 : exe);
        FILE *f = fopen(token_file, "r");
        if (f) { if (fgets(restore, sizeof restore, f)) restore[strcspn(restore, "\r\n")] = 0; fclose(f); }
    }
    state = 1;
    pthread_t t;
    if (pthread_create(&t, 0, portal_main, 0)) { state = -1; return 0; }
    pthread_detach(t);
    return 1;
}
int lbw_size(int *w, int *h)
{
    pthread_mutex_lock(&mx);
    int ok = fw > 0;
    if (ok) { *w = fw; *h = fh; }
    pthread_mutex_unlock(&mx);
    if (!ok && sw0 > 0) { *w = sw0; *h = sh0; ok = 1; }
    return ok;
}
int lbw_grab(int x, int y, int w, int h, unsigned char *dst)
{
    if (state < 1) return 0;
    memset(dst, 0, (size_t)w * h * 4);
    pthread_mutex_lock(&mx);
    if (frame) {
        for (int r = 0; r < h; r++) {
            int sy = y + r;
            if (sy < 0 || sy >= fh) continue;
            for (int c = 0; c < w; c++) {
                int sx = x + c;
                if (sx < 0 || sx >= fw) continue;
                const unsigned char *s = frame + (size_t)sy * fstride + (size_t)sx * 4;
                unsigned char *d = dst + ((size_t)r * w + c) * 4;
                if (fswap) { d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; } else { d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; }
            }
        }
    }
    pthread_mutex_unlock(&mx);
    return 1;
}
/* ---- the input: RemoteDesktop's Notify... (no reply asked) */
static DBusMessage *notify(const char *method, DBusMessageIter *it)
{
    if (state != 2 || !devices || !session[0]) return 0;
    DBusMessage *m = D.new_method_call(PORTAL, OBJ, "org.freedesktop.portal.RemoteDesktop", method);
    if (!m) return 0;
    DBusMessageIter dict;
    D.iter_init_append(m, it);
    const char *s = session;
    D.iter_append_basic(it, DBUS_TYPE_OBJECT_PATH, &s);
    dict_begin(it, &dict);
    D.iter_close_container(it, &dict);
    return m;
}
static int post(DBusMessage *m)
{
    D.send(bus, m, 0);
    D.flush(bus);
    D.message_unref(m);
    return 1;
}
int lbw_pointer(int x, int y)
{
    DBusMessageIter it;
    DBusMessage *m = notify("NotifyPointerMotionAbsolute", &it);
    if (!m) return 0;
    double dx = x, dy = y;
    D.iter_append_basic(&it, DBUS_TYPE_UINT32, &node);
    D.iter_append_basic(&it, DBUS_TYPE_DOUBLE, &dx);
    D.iter_append_basic(&it, DBUS_TYPE_DOUBLE, &dy);
    return post(m);
}
int lbw_button(int b, int press)
{
    DBusMessageIter it;
    DBusMessage *m = notify("NotifyPointerButton", &it);
    if (!m) return 0;
    dbus_int32_t code = b == 1 ? 0x110 : b == 3 ? 0x111 : 0x112;   /* BTN_LEFT, BTN_RIGHT, BTN_MIDDLE */
    dbus_uint32_t st = press ? 1 : 0;
    D.iter_append_basic(&it, DBUS_TYPE_INT32, &code);
    D.iter_append_basic(&it, DBUS_TYPE_UINT32, &st);
    return post(m);
}
int lbw_axis(int steps)
{
    DBusMessageIter it;
    DBusMessage *m = notify("NotifyPointerAxisDiscrete", &it);
    if (!m) return 0;
    dbus_uint32_t axis = 0;                     /* vertical */
    dbus_int32_t s = steps;
    D.iter_append_basic(&it, DBUS_TYPE_UINT32, &axis);
    D.iter_append_basic(&it, DBUS_TYPE_INT32, &s);
    return post(m);
}
int lbw_key(unsigned long ks, int press)
{
    DBusMessageIter it;
    DBusMessage *m = notify("NotifyKeyboardKeysym", &it);
    if (!m) return 0;
    dbus_int32_t k = (dbus_int32_t)ks;
    dbus_uint32_t st = press ? 1 : 0;
    D.iter_append_basic(&it, DBUS_TYPE_INT32, &k);
    D.iter_append_basic(&it, DBUS_TYPE_UINT32, &st);
    return post(m);
}
#else
int lbw_open(int input) { (void)input; return 0; }
int lbw_size(int *w, int *h) { (void)w; (void)h; return 0; }
int lbw_grab(int x, int y, int w, int h, unsigned char *dst) { (void)x; (void)y; (void)w; (void)h; (void)dst; return 0; }
int lbw_pointer(int x, int y) { (void)x; (void)y; return 0; }
int lbw_button(int b, int press) { (void)b; (void)press; return 0; }
int lbw_axis(int steps) { (void)steps; return 0; }
int lbw_key(unsigned long ks, int press) { (void)ks; (void)press; return 0; }
#endif
