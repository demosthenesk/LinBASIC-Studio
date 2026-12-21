/* wlhead.c - a Wayland compositor without a screen for the tests of Direct3D 11 (Phase 58, tests/dx/run_tests.py):
 * enough of Wayland for a program of LinBASIC (Qt's wayland platform, its shell wl_shell) and for the Vulkan of the
 * software rasterizer (lavapipe: wl_shm buffers) - wl_compositor, wl_subcompositor (sync and desync, as a compositor
 * applies them), wl_shm, wl_shell, wl_output, wl_seat without devices - and the pictures of the surfaces in files:
 * each commit of a surface with a buffer writes DIR/sub<N>.ppm (a subsurface: the swap chain of Direct3D 11 in a
 * form) or DIR/top<N>.ppm (a window), N the number of the surface.
 *
 *     wlhead SOCKET DIR      (SOCKET in $XDG_RUNTIME_DIR; runs until killed)
 *
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later. */
#define _GNU_SOURCE
#include <wayland-server.h>
#include <wayland-server-protocol.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

typedef struct state {                  /* what a commit applies */
    struct wl_resource *buf;            /* the buffer attached (0: none attached since the last commit) */
    int attached;                       /* attach came (a buffer or NULL) */
    struct wl_list frames;              /* wl_callback resources (frame) */
} state;

typedef struct surf {
    struct wl_resource *res;
    int id;
    state pend, cached;                 /* cached: a sync subsurface's commit, applied with its parent's */
    int has_cached;
    struct wl_listener buf_gone;        /* (the pending buffer destroyed before the commit) */
    struct wl_resource *sub;            /* its wl_subsurface (0: not one) */
    struct surf *parent;
    int sync;
    int x, y;
    int w, h;                           /* the picture it shows */
    uint32_t *pix;
    struct wl_list link;
} surf;

static struct wl_display *dpy;
static struct wl_list surfs;
static struct wl_list ready;            /* frame callbacks to send */
static const char *dir;
static int next_id = 1;

static uint32_t now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)(t.tv_sec * 1000 + t.tv_nsec / 1000000);
}

static void res_destroy(struct wl_client *c, struct wl_resource *r) { (void)c; wl_resource_destroy(r); }

/* ------------------------------------------------------------ the pictures */
static void dump(surf *s)
{
    if (!dir || !s->pix) return;
    char path[4096], tmp[4200];
    snprintf(path, sizeof path, "%s/%s%d.ppm", dir, s->sub ? "sub" : "top", s->id);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", s->w, s->h);
    unsigned char *row = malloc((size_t)s->w * 3);
    for (int y = 0; y < s->h; y++) {
        for (int x = 0; x < s->w; x++) {
            uint32_t p = s->pix[(size_t)y * s->w + x];
            row[x * 3] = (p >> 16) & 255; row[x * 3 + 1] = (p >> 8) & 255; row[x * 3 + 2] = p & 255;
        }
        fwrite(row, 1, (size_t)s->w * 3, f);
    }
    free(row);
    fclose(f);
    rename(tmp, path);
}

static void state_init(state *st) { st->buf = 0; st->attached = 0; wl_list_init(&st->frames); }

static void buf_gone(struct wl_listener *l, void *data)
{
    (void)data;
    surf *s = wl_container_of(l, s, buf_gone);
    s->pend.buf = 0;
    wl_list_remove(&s->buf_gone.link);
    wl_list_init(&s->buf_gone.link);
}

/* a state into the surface: its buffer copied (and released), its frame callbacks to be sent */
static void apply(surf *s, state *st)
{
    if (st->attached) {
        if (st->buf) {
            struct wl_shm_buffer *b = wl_shm_buffer_get(st->buf);
            if (b) {
                int w = wl_shm_buffer_get_width(b), h = wl_shm_buffer_get_height(b), stride = wl_shm_buffer_get_stride(b);
                uint32_t *n = realloc(s->pix, (size_t)w * h * 4);
                if (n) {
                    s->pix = n; s->w = w; s->h = h;
                    wl_shm_buffer_begin_access(b);
                    const unsigned char *d = wl_shm_buffer_get_data(b);
                    for (int y = 0; y < h; y++) memcpy(s->pix + (size_t)y * w, d + (size_t)y * stride, (size_t)w * 4);
                    wl_shm_buffer_end_access(b);
                }
            }
            wl_buffer_send_release(st->buf);
            dump(s);
        } else {
            free(s->pix); s->pix = 0; s->w = s->h = 0;
        }
    }
    wl_list_insert_list(ready.prev, &st->frames);
    state_init(st);
}

static int is_sync(surf *s)             /* a subsurface is in sync mode when it or a parent is */
{
    for (; s && s->sub; s = s->parent) if (s->sync) return 1;
    return 0;
}

static void apply_cached_children(surf *p)
{
    surf *c;
    wl_list_for_each(c, &surfs, link)
        if (c->parent == p && c->has_cached) {
            apply(c, &c->cached);
            c->has_cached = 0;
            apply_cached_children(c);
        }
}

/* ------------------------------------------------------------ wl_surface */
static void s_attach(struct wl_client *c, struct wl_resource *r, struct wl_resource *buf, int32_t x, int32_t y)
{
    (void)c; (void)x; (void)y;
    surf *s = wl_resource_get_user_data(r);
    wl_list_remove(&s->buf_gone.link);
    wl_list_init(&s->buf_gone.link);
    s->pend.buf = buf;
    s->pend.attached = 1;
    if (buf) wl_resource_add_destroy_listener(buf, &s->buf_gone);
}
static void s_damage(struct wl_client *c, struct wl_resource *r, int32_t x, int32_t y, int32_t w, int32_t h)
{ (void)c; (void)r; (void)x; (void)y; (void)w; (void)h; }
static void cb_unlink(struct wl_resource *cb) { wl_list_remove(wl_resource_get_link(cb)); }
static void s_frame(struct wl_client *c, struct wl_resource *r, uint32_t id)
{
    surf *s = wl_resource_get_user_data(r);
    struct wl_resource *cb = wl_resource_create(c, &wl_callback_interface, 1, id);
    if (!cb) { wl_client_post_no_memory(c); return; }
    wl_resource_set_implementation(cb, NULL, NULL, cb_unlink);   /* (out of its list when destroyed) */
    wl_list_insert(s->pend.frames.prev, wl_resource_get_link(cb));
}
static void s_region(struct wl_client *c, struct wl_resource *r, struct wl_resource *g) { (void)c; (void)r; (void)g; }
static void s_commit(struct wl_client *c, struct wl_resource *r)
{
    (void)c;
    surf *s = wl_resource_get_user_data(r);
    wl_list_remove(&s->buf_gone.link);
    wl_list_init(&s->buf_gone.link);
    if (is_sync(s)) {                   /* cached until the parent's commit */
        if (s->pend.attached) { s->cached.buf = s->pend.buf; s->cached.attached = 1; }
        wl_list_insert_list(s->cached.frames.prev, &s->pend.frames);
        state_init(&s->pend);
        s->has_cached = 1;
        return;
    }
    apply(s, &s->pend);
    apply_cached_children(s);
}
static void s_int(struct wl_client *c, struct wl_resource *r, int32_t v) { (void)c; (void)r; (void)v; }
static void s_offset(struct wl_client *c, struct wl_resource *r, int32_t x, int32_t y) { (void)c; (void)r; (void)x; (void)y; }
static const struct wl_surface_interface surface_impl = {
    res_destroy, s_attach, s_damage, s_frame, s_region, s_region, s_commit, s_int, s_int, s_damage, s_offset,
};
static void surf_free(struct wl_resource *r)
{
    surf *s = wl_resource_get_user_data(r);
    surf *o;
    wl_list_for_each(o, &surfs, link) if (o->parent == s) o->parent = 0;
    struct wl_resource *cb, *t;
    wl_resource_for_each_safe(cb, t, &s->pend.frames) wl_resource_destroy(cb);
    wl_resource_for_each_safe(cb, t, &s->cached.frames) wl_resource_destroy(cb);
    wl_list_remove(&s->buf_gone.link);
    wl_list_remove(&s->link);
    free(s->pix);
    free(s);
}

/* ------------------------------------------------------------ wl_region, wl_compositor */
static void r_rect(struct wl_client *c, struct wl_resource *r, int32_t x, int32_t y, int32_t w, int32_t h)
{ (void)c; (void)r; (void)x; (void)y; (void)w; (void)h; }
static const struct wl_region_interface region_impl = { res_destroy, r_rect, r_rect };

static void c_surface(struct wl_client *c, struct wl_resource *r, uint32_t id)
{
    surf *s = calloc(1, sizeof *s);
    s->res = wl_resource_create(c, &wl_surface_interface, wl_resource_get_version(r), id);
    if (!s || !s->res) { free(s); wl_client_post_no_memory(c); return; }
    s->id = next_id++;
    state_init(&s->pend); state_init(&s->cached);
    wl_list_init(&s->buf_gone.link);
    s->buf_gone.notify = buf_gone;
    wl_list_insert(surfs.prev, &s->link);
    wl_resource_set_implementation(s->res, &surface_impl, s, surf_free);
}
static void c_region(struct wl_client *c, struct wl_resource *r, uint32_t id)
{
    struct wl_resource *g = wl_resource_create(c, &wl_region_interface, 1, id);
    (void)r;
    if (!g) { wl_client_post_no_memory(c); return; }
    wl_resource_set_implementation(g, &region_impl, NULL, NULL);
}
static const struct wl_compositor_interface compositor_impl = { c_surface, c_region };
static void bind_compositor(struct wl_client *c, void *d, uint32_t v, uint32_t id)
{
    (void)d;
    struct wl_resource *r = wl_resource_create(c, &wl_compositor_interface, v > 5 ? 5 : (int)v, id);
    wl_resource_set_implementation(r, &compositor_impl, NULL, NULL);
}

/* ------------------------------------------------------------ wl_subcompositor */
static void ss_pos(struct wl_client *c, struct wl_resource *r, int32_t x, int32_t y)
{
    (void)c;
    surf *s = wl_resource_get_user_data(r);
    if (s) { s->x = x; s->y = y; }
}
static void ss_place(struct wl_client *c, struct wl_resource *r, struct wl_resource *o) { (void)c; (void)r; (void)o; }
static void ss_sync(struct wl_client *c, struct wl_resource *r)
{
    (void)c;
    surf *s = wl_resource_get_user_data(r);
    if (s) s->sync = 1;
}
static void ss_desync(struct wl_client *c, struct wl_resource *r)
{
    (void)c;
    surf *s = wl_resource_get_user_data(r);
    if (!s) return;
    s->sync = 0;
    if (s->has_cached && !is_sync(s)) { apply(s, &s->cached); s->has_cached = 0; apply_cached_children(s); }
}
static const struct wl_subsurface_interface subsurface_impl = { res_destroy, ss_pos, ss_place, ss_place, ss_sync, ss_desync };
static void sub_free(struct wl_resource *r)
{
    surf *s = wl_resource_get_user_data(r);
    if (s) { s->sub = 0; s->parent = 0; }
}
static void sc_get(struct wl_client *c, struct wl_resource *r, uint32_t id, struct wl_resource *sr, struct wl_resource *pr)
{
    (void)r;
    surf *s = wl_resource_get_user_data(sr), *p = wl_resource_get_user_data(pr);
    struct wl_resource *ss = wl_resource_create(c, &wl_subsurface_interface, 1, id);
    if (!ss) { wl_client_post_no_memory(c); return; }
    s->sub = ss; s->parent = p; s->sync = 1;      /* (a new subsurface is in sync mode) */
    wl_resource_set_implementation(ss, &subsurface_impl, s, sub_free);
}
static const struct wl_subcompositor_interface subcompositor_impl = { res_destroy, sc_get };
static void bind_subcompositor(struct wl_client *c, void *d, uint32_t v, uint32_t id)
{
    (void)d; (void)v;
    struct wl_resource *r = wl_resource_create(c, &wl_subcompositor_interface, 1, id);
    wl_resource_set_implementation(r, &subcompositor_impl, NULL, NULL);
}

/* ------------------------------------------------------------ wl_shell */
static void sh_pong(struct wl_client *c, struct wl_resource *r, uint32_t s) { (void)c; (void)r; (void)s; }
static void sh_move(struct wl_client *c, struct wl_resource *r, struct wl_resource *seat, uint32_t s) { (void)c; (void)r; (void)seat; (void)s; }
static void sh_resize(struct wl_client *c, struct wl_resource *r, struct wl_resource *seat, uint32_t s, uint32_t e)
{ (void)c; (void)r; (void)seat; (void)s; (void)e; }
static void sh_top(struct wl_client *c, struct wl_resource *r) { (void)c; (void)r; }
static void sh_trans(struct wl_client *c, struct wl_resource *r, struct wl_resource *p, int32_t x, int32_t y, uint32_t f)
{ (void)c; (void)r; (void)p; (void)x; (void)y; (void)f; }
static void sh_full(struct wl_client *c, struct wl_resource *r, uint32_t m, uint32_t f, struct wl_resource *o)
{ (void)c; (void)r; (void)m; (void)f; (void)o; }
static void sh_popup(struct wl_client *c, struct wl_resource *r, struct wl_resource *seat, uint32_t s, struct wl_resource *p,
                     int32_t x, int32_t y, uint32_t f)
{ (void)c; (void)r; (void)seat; (void)s; (void)p; (void)x; (void)y; (void)f; }
static void sh_max(struct wl_client *c, struct wl_resource *r, struct wl_resource *o) { (void)c; (void)r; (void)o; }
static void sh_str(struct wl_client *c, struct wl_resource *r, const char *s) { (void)c; (void)r; (void)s; }
static const struct wl_shell_surface_interface shell_surface_impl = {
    sh_pong, sh_move, sh_resize, sh_top, sh_trans, sh_full, sh_popup, sh_max, sh_str, sh_str,
};
static void shell_get(struct wl_client *c, struct wl_resource *r, uint32_t id, struct wl_resource *sr)
{
    (void)r; (void)sr;
    struct wl_resource *ss = wl_resource_create(c, &wl_shell_surface_interface, 1, id);
    if (!ss) { wl_client_post_no_memory(c); return; }
    wl_resource_set_implementation(ss, &shell_surface_impl, NULL, NULL);
}
static const struct wl_shell_interface shell_impl = { shell_get };
static void bind_shell(struct wl_client *c, void *d, uint32_t v, uint32_t id)
{
    (void)d; (void)v;
    struct wl_resource *r = wl_resource_create(c, &wl_shell_interface, 1, id);
    wl_resource_set_implementation(r, &shell_impl, NULL, NULL);
}

/* ------------------------------------------------------------ wl_output, wl_seat */
static void bind_output(struct wl_client *c, void *d, uint32_t v, uint32_t id)
{
    (void)d;
    int ver = v > 3 ? 3 : (int)v;
    struct wl_resource *r = wl_resource_create(c, &wl_output_interface, ver, id);
    wl_resource_set_implementation(r, NULL, NULL, NULL);
    wl_output_send_geometry(r, 0, 0, 508, 285, WL_OUTPUT_SUBPIXEL_UNKNOWN, "LinBASIC", "wlhead", WL_OUTPUT_TRANSFORM_NORMAL);
    wl_output_send_mode(r, WL_OUTPUT_MODE_CURRENT | WL_OUTPUT_MODE_PREFERRED, 1920, 1080, 60000);
    if (ver >= 2) { wl_output_send_scale(r, 1); wl_output_send_done(r); }
}
static void seat_none(struct wl_client *c, struct wl_resource *r, uint32_t id) { (void)c; (void)r; (void)id; }
static const struct wl_seat_interface seat_impl = { seat_none, seat_none, seat_none, res_destroy };
static void bind_seat(struct wl_client *c, void *d, uint32_t v, uint32_t id)
{
    (void)d;
    struct wl_resource *r = wl_resource_create(c, &wl_seat_interface, v > 5 ? 5 : (int)v, id);
    wl_resource_set_implementation(r, &seat_impl, NULL, NULL);
    wl_seat_send_capabilities(r, 0);
    if (wl_resource_get_version(r) >= 2) wl_seat_send_name(r, "seat0");
}

/* ------------------------------------------------------------ the frame callbacks, 60 a second */
static struct wl_event_source *timer;
static int tick(void *data)
{
    (void)data;
    struct wl_resource *cb, *n;
    uint32_t ms = now_ms();
    wl_resource_for_each_safe(cb, n, &ready) {
        wl_callback_send_done(cb, ms);
        wl_resource_destroy(cb);
    }
    wl_event_source_timer_update(timer, 16);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "wlhead SOCKET DIR\n"); return 2; }
    dir = argv[2];
    wl_list_init(&surfs); wl_list_init(&ready);
    dpy = wl_display_create();
    if (!dpy || wl_display_add_socket(dpy, argv[1])) { fprintf(stderr, "wlhead: no socket %s\n", argv[1]); return 1; }
    wl_display_init_shm(dpy);           /* (ARGB8888 and XRGB8888) */
    wl_global_create(dpy, &wl_compositor_interface, 5, NULL, bind_compositor);
    wl_global_create(dpy, &wl_subcompositor_interface, 1, NULL, bind_subcompositor);
    wl_global_create(dpy, &wl_shell_interface, 1, NULL, bind_shell);
    wl_global_create(dpy, &wl_output_interface, 3, NULL, bind_output);
    wl_global_create(dpy, &wl_seat_interface, 5, NULL, bind_seat);
    timer = wl_event_loop_add_timer(wl_display_get_event_loop(dpy), tick, NULL);
    wl_event_source_timer_update(timer, 16);
    fprintf(stderr, "wlhead: %s\n", argv[1]);
    wl_display_run(dpy);
    return 0;
}
