/* dcomfake.c - LinBASIC Studio, the tests of Phase 65 part 2 (tests/comsrv: dcom): a stand-in for a DCOM server that
 * answers what Windows answered to VB6's client (VB-TESTS/DEV-65B dcom2: RaCli65b against RaSrv65.CCalc65 with
 * DCOM, Packet Integrity), so that the runtime's DCOM client (runtime/dcomcli.c) can be tried without Windows: the
 * activation (ISystemActivator::RemoteCreateInstance) on the endpoint mapper's port, the ORPC calls on the object
 * exporter's port (IRemUnknown2, IProvideClassInfo, ITypeInfo, IDispatch), NTLM with the signatures of the level the
 * client asks (runtime/rpcnt.c, the server side of lbautmgr). The calls of IDispatch are looked up by their request
 * (after ORPCTHIS); a request no call of VB6's client has is written into the log.
 *   dcomfake PORTFILE REPLAY LOG USER PASSWORD       (PORTFILE: "<endpoint mapper port> <exporter port>")
 * REPLAY (made by the test from ra65b/dcom-replay.json): "P <the exporter's port in the capture>", "A <hex>" (the
 * answer of the activation), "C <object> <opnum> R <request hex> <response hex>" or "C <object> <opnum> F <status>".
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later. */
#include "rpcnt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

typedef struct { uint8_t obj[16]; unsigned op; int fault; uint32_t status; uint8_t *req, *resp; size_t rqn, rsn; int used; } call;
static call *calls; static int ncalls;
static uint8_t *act; static size_t actn;
static int old_port, x_port;
static FILE *logf;
static const char *user, *password;
static int ptr6;                                /* the next Invoke of VB6's client */

static const uint8_t IID_ISystemActivator[16] = { 0xa0, 1, 0, 0, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46 };
static const uint8_t IID_IDispatch[16] = { 0, 4, 2, 0, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46 };
static const uint8_t IID_IRemUnknown2[16] = { 0x43, 1, 0, 0, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46 };
static const uint8_t IID_IObjectExporter[16] = { 0xc4, 0xfe, 0xfc, 0x99, 0x60, 0x52, 0x1b, 0x10, 0xbb, 0xcb, 0x00, 0xaa, 0x00, 0x21, 0x34, 0x7a };

static uint8_t *unhex(const char *s, size_t *n)
{
    size_t l = strlen(s) / 2;
    uint8_t *p = (uint8_t *)malloc(l ? l : 1);
    for (size_t i = 0; i < l; i++) { unsigned v; sscanf(s + 2 * i, "%2x", &v); p[i] = (uint8_t)v; }
    *n = l;
    return p;
}
static void hexout(const uint8_t *p, size_t n)
{
    for (size_t i = 0; i < n; i++) fprintf(logf, "%02x", p[i]);
    fputc('\n', logf);
}
/* the exporter's port of the capture in the bindings of an answer ("[50031]", UTF-16) -> ours */
static void patch_port(uint8_t *p, size_t n)
{
    char a[16], b[16];
    snprintf(a, sizeof a, "[%d]", old_port); snprintf(b, sizeof b, "[%d]", x_port);
    size_t l = strlen(a);
    if (strlen(b) != l) return;
    for (size_t i = 0; i + 2 * l <= n; i++) {
        size_t k = 0;
        while (k < l && p[i + 2 * k] == (uint8_t)a[k] && p[i + 2 * k + 1] == 0) k++;
        if (k == l) for (k = 0; k < l; k++) p[i + 2 * k] = (uint8_t)b[k];
    }
}
static const char *look(const char *u, const char *d, void *ctx)
{
    (void)d; (void)ctx;
    return !strcasecmp(u, user) ? password : 0;
}
static int same_req(const call *k, const uint8_t *in, size_t n)
{
    return k->rqn > 32 && n > 32 && k->rqn == n && !memcmp(k->req + 32, in + 32, n - 32);
}
static uint32_t request(rn_srv *s, rn_conn *c, unsigned op, const uint8_t *obj, const uint8_t *in, size_t n, rn_buf *out)
{
    (void)s;
    const uint8_t *iid = c->ctx[c->cur].iid;
    if (!memcmp(iid, IID_ISystemActivator, 16)) {
        if (op != 4) { fprintf(logf, "activator: opnum %u\n", op); return 0x1c010002u; }
        rn_put(out, act, actn);
        return 0;
    }
    if (!memcmp(iid, IID_IObjectExporter, 16)) {
        if (op == 1) { rn_put32(out, 0); return 0; }                      /* SimplePing */
        if (op == 2) { rn_put32(out, 1); rn_put32(out, 0); rn_put16(out, 0); rn_put16(out, 0); rn_put32(out, 0); return 0; }
        fprintf(logf, "object exporter: opnum %u\n", op);
        return 0x1c010002u;
    }
    if (!obj) { fprintf(logf, "a call without an object: opnum %u\n", op); return 0x1c010002u; }
    int j = -1;
    int disp = !memcmp(iid, IID_IDispatch, 16);
    if (disp && (op == 5 || op == 6)) {         /* GetIDsOfNames / RemoteInvoke of IDispatch: by their request */
        int from = op == 6 ? ptr6 : 0;
        for (int i = from; i < ncalls && j < 0; i++)
            if (calls[i].op == op && !memcmp(calls[i].obj, obj, 16) && same_req(&calls[i], in, n)) j = i;
        if (j < 0) {
            for (int i = from; i < ncalls && j < 0; i++)
                if (calls[i].op == op && !memcmp(calls[i].obj, obj, 16) && (op == 6 || !calls[i].used)) j = i;
            fprintf(logf, "call m%u differs from VB6's client's (%d)\n  got ", op, j);
            hexout(in + (n > 32 ? 32 : 0), n > 32 ? n - 32 : 0);
            if (j >= 0) { fprintf(logf, "  vb6 "); hexout(calls[j].req + (calls[j].rqn > 32 ? 32 : 0), calls[j].rqn > 32 ? calls[j].rqn - 32 : 0); }
        } else if (op == 6) {
            for (int i = ptr6; i < j; i++)
                if (calls[i].op == 6 && !memcmp(calls[i].obj, obj, 16)) fprintf(logf, "VB6's client's call %d not made\n", i);
        }
        if (op == 6 && j >= 0) ptr6 = j + 1;
    } else {                                    /* the others: the same request first */
        for (int i = 0; i < ncalls && j < 0; i++)
            if (calls[i].op == op && !memcmp(calls[i].obj, obj, 16) && same_req(&calls[i], in, n)) j = i;
        for (int i = 0; i < ncalls && j < 0; i++)
            if (calls[i].op == op && !memcmp(calls[i].obj, obj, 16) && !calls[i].used) j = i;
        for (int i = ncalls - 1; i >= 0 && j < 0; i--)
            if (calls[i].op == op && !memcmp(calls[i].obj, obj, 16)) j = i;
    }
    if (j < 0 && op == 5 && !memcmp(iid, IID_IRemUnknown2, 16)) {   /* RemRelease, one by one: S_OK */
        rn_put32(out, 0); rn_put32(out, 0); rn_put32(out, 0);
        fprintf(logf, "RemRelease\n");
        return 0;
    }
    if (j < 0 && op == 4 && n >= 34) {          /* IRemUnknown::RemAddRef (VB6's client made none): S_OK for each */
        unsigned cnt = (unsigned)(in[32] | in[33] << 8);
        rn_put32(out, 0); rn_put32(out, 0);     /* ORPCTHAT */
        rn_put32(out, 0x00020000u); rn_put32(out, cnt);
        for (unsigned i = 0; i < cnt; i++) rn_put32(out, 0);
        rn_put32(out, 0);
        fprintf(logf, "RemAddRef (%u)\n", cnt);
        return 0;
    }
    if (j < 0) {
        fprintf(logf, "no call of VB6's client for opnum %u of ", op);
        for (int i = 0; i < 16; i++) fprintf(logf, "%02x", obj[i]);
        fprintf(logf, ": ");
        hexout(in + (n > 32 ? 32 : 0), n > 32 ? n - 32 : 0);
        fflush(logf); return 0x1c010002u;
    }
    calls[j].used = 1;
    fflush(logf);
    if (calls[j].fault) return calls[j].status;
    rn_put(out, calls[j].resp, calls[j].rsn);
    return 0;
}
static int listen_any(int *port)
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons((uint16_t)*port);
    if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 8)) { if (s >= 0) close(s); return -1; }
    socklen_t al = sizeof a; getsockname(s, (struct sockaddr *)&a, &al);
    *port = ntohs(a.sin_port);
    return s;
}
int main(int argc, char **argv)
{
    if (argc < 6) { fprintf(stderr, "dcomfake PORTFILE REPLAY LOG USER PASSWORD\n"); return 2; }
    user = argv[4]; password = argv[5];
    logf = fopen(argv[3], "w");
    FILE *f = fopen(argv[2], "r");
    if (!f || !logf) return 1;
    static char line[1 << 20];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == 'P') old_port = atoi(line + 2);
        else if (line[0] == 'A') act = unhex(line + 2, &actn);
        else if (line[0] == 'C') {
            calls = (call *)realloc(calls, sizeof *calls * (size_t)(ncalls + 1));
            call *k = &calls[ncalls++]; memset(k, 0, sizeof *k);
            char ob[40], kind[4], a[1 << 10];
            int pos = 0;
            sscanf(line + 2, "%39s %u %3s %n", ob, &k->op, kind, &pos);
            size_t gn; uint8_t *g = unhex(ob, &gn); memcpy(k->obj, g, gn >= 16 ? 16 : gn); free(g);
            if (kind[0] == 'F') { k->fault = 1; k->status = (uint32_t)strtoul(line + 2 + pos, 0, 10); }
            else {
                char *rq = line + 2 + pos, *sp = strchr(rq, ' ');
                if (sp) *sp = 0;
                k->req = unhex(rq, &k->rqn);
                k->resp = unhex(sp ? sp + 1 : "", &k->rsn);
            }
            (void)a;
        }
    }
    fclose(f);
    int ep = 0, es = listen_any(&ep), xs = -1;
    for (int t = 0; t < 50 && xs < 0; t++) {    /* (an exporter port of as many digits as the capture's) */
        int p = 0, s = listen_any(&p);
        char a[16], b[16]; snprintf(a, sizeof a, "%d", old_port); snprintf(b, sizeof b, "%d", p);
        if (s >= 0 && strlen(a) == strlen(b)) { xs = s; x_port = p; } else if (s >= 0) close(s);
    }
    if (es < 0 || xs < 0) { fprintf(logf, "cannot listen\n"); return 1; }
    patch_port(act, actn);
    for (int i = 0; i < ncalls; i++) if (calls[i].resp) patch_port(calls[i].resp, calls[i].rsn);
    char tmp[4096]; snprintf(tmp, sizeof tmp, "%s.tmp", argv[1]);
    FILE *pf = fopen(tmp, "w"); fprintf(pf, "%d %d\n", ep, x_port); fclose(pf); rename(tmp, argv[1]);
    signal(SIGPIPE, SIG_IGN);
    rn_srv srv; memset(&srv, 0, sizeof srv);
    srv.iid = 0; srv.look = look; srv.computer = "DCOMFAKE"; srv.request = request;
    rn_sconn *conns[64]; int nc = 0;
    for (;;) {
        struct pollfd pfd[66]; int np = 0;
        pfd[np].fd = es; pfd[np++].events = POLLIN;
        pfd[np].fd = xs; pfd[np++].events = POLLIN;
        for (int i = 0; i < nc; i++) { pfd[np].fd = rn_sconn_conn(conns[i])->fd; pfd[np++].events = POLLIN; }
        if (poll(pfd, (nfds_t)np, 60000) <= 0) break;   /* (a minute without a client: the end) */
        for (int k = 0; k < 2; k++)
            if (pfd[k].revents & POLLIN) {
                int fd = accept(k ? xs : es, 0, 0);
                if (fd >= 0 && nc < 64) conns[nc++] = rn_sconn_new(fd); else if (fd >= 0) close(fd);
            }
        for (int i = 0; i < nc; i++) {
            if (!(pfd[2 + i].revents & (POLLIN | POLLHUP | POLLERR))) continue;
            if (!rn_sconn_step(&srv, conns[i])) { rn_sconn_free(&srv, conns[i]); conns[i] = conns[--nc]; break; }
        }
        fflush(logf);
    }
    int unused = 0;
    for (int i = 0; i < ncalls; i++) if (calls[i].op == 6 && !calls[i].used) unused++;
    fprintf(logf, "calls of VB6's client not made: %d\n", unused);
    fclose(logf);
    return 0;
}
