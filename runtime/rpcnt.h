/* rpcnt.h - DCE/RPC (connection oriented, over TCP) with NTLMSSP for the Remote Automation and DCOM clients of the
 * Linux runtime and the Automation Manager of Linux (Phase 65 part 2). Our own code: MD4, MD5 (RFC 1320 / 1321),
 * HMAC-MD5 (RFC 2104), RC4, NTLMv2 with extended session security and key exchange, signing and sealing, the PDUs of
 * DCE 1.1 RPC / MS-RPCE, the endpoint mapper's ept_map.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#ifndef RPCNT_H
#define RPCNT_H
#include <stddef.h>
#include <stdint.h>

/* ---- crypto */
void rn_md4(const void *d, size_t n, uint8_t out[16]);
void rn_md5(const void *d, size_t n, uint8_t out[16]);
void rn_hmac_md5(const uint8_t *key, size_t kl, const void *d, size_t n, uint8_t out[16]);
void rn_hmac_md5_2(const uint8_t *key, size_t kl, const void *a, size_t an, const void *b, size_t bn, uint8_t out[16]);
typedef struct { uint8_t s[256]; uint8_t i, j; } rn_rc4s;
void rn_rc4_init(rn_rc4s *r, const uint8_t *key, size_t kl);
void rn_rc4(rn_rc4s *r, uint8_t *d, size_t n);
void rn_random(void *p, size_t n);

/* ---- a growing buffer (little-endian writers) and a reader */
typedef struct { uint8_t *p; size_t n, cap; int err; } rn_buf;
void rn_put(rn_buf *b, const void *d, size_t n);
void rn_put8(rn_buf *b, unsigned v);
void rn_put16(rn_buf *b, unsigned v);
void rn_put32(rn_buf *b, uint32_t v);
void rn_put64(rn_buf *b, uint64_t v);
void rn_zero(rn_buf *b, size_t n);
void rn_align(rn_buf *b, size_t a);             /* zeros up to a multiple of a */
void rn_free(rn_buf *b);
typedef struct { const uint8_t *p; size_t n, pos; int bad; } rn_rd;
unsigned rn_get8(rn_rd *r);
unsigned rn_get16(rn_rd *r);
uint32_t rn_get32(rn_rd *r);
uint64_t rn_get64(rn_rd *r);
const uint8_t *rn_getp(rn_rd *r, size_t n);     /* n bytes, or 0 (bad) */
void rn_ralign(rn_rd *r, size_t a);

/* ---- credentials: user, domain (may be empty), password; from a file of lines key=value */
typedef struct { char user[256], domain[256], password[256]; int ok; } rn_cred;
int rn_cred_load(rn_cred *c, const char *server);   /* LBVC_RA_CREDENTIALS, else $XDG_CONFIG_HOME/linbasic-studio/
                                                       ra-credentials; [server] sections; 0 when none */
void rn_cred_clear(rn_cred *c);

/* ---- NTLMSSP */
typedef struct rn_ntlm {
    uint32_t flags;
    uint8_t chal[8];                            /* the server's challenge */
    uint8_t session[16];                        /* the exported session key */
    uint8_t sign_out[16], sign_in[16];
    rn_rc4s seal_out, seal_in;
    uint32_t seq_out, seq_in;
    int keys;                                   /* sign / seal keys ready */
    /* server side */
    uint8_t *negmsg; size_t negn;
    char user[256], domain[256];                /* (UTF-8) who authenticated */
} rn_ntlm;
void rn_ntlm_negotiate(rn_ntlm *n, rn_buf *out);
int rn_ntlm_authenticate(rn_ntlm *n, const rn_cred *c, const uint8_t *chal, size_t cn, rn_buf *out);
void rn_ntlm_challenge(rn_ntlm *n, const uint8_t *neg, size_t nn, const char *computer, rn_buf *out);
/* the server checks an AUTHENTICATE message: lookup gives the password of a user (UTF-8) or 0 */
typedef const char *(*rn_pwlookup)(const char *user, const char *domain, void *ctx);
int rn_ntlm_accept(rn_ntlm *n, const uint8_t *msg, size_t mn, rn_pwlookup look, void *ctx);
/* sign (and seal) a message for sending: sig 16 bytes; data: what is sealed in place (0 when only signed) */
void rn_ntlm_wrap(rn_ntlm *n, int seal, uint8_t *data, size_t dn, const uint8_t *signed_part, size_t sn, uint8_t sig[16]);
int rn_ntlm_unwrap(rn_ntlm *n, int seal, uint8_t *data, size_t dn, const uint8_t *signed_part, size_t sn, const uint8_t sig[16]);

/* ---- DCE/RPC over TCP */
#define RN_MAXCTX 8
typedef struct rn_conn {
    int fd;
    uint16_t max_xmit, max_recv;
    uint32_t call_id;
    int level;                                  /* 1 none ... 6 privacy */
    int authed;
    uint32_t auth_ctx;
    rn_ntlm ntlm;
    int nctx;
    struct { uint8_t iid[16]; uint16_t vmaj, vmin, id; } ctx[RN_MAXCTX];
    int cur;                                    /* the server: the context of the request being handled */
    char host[256];
} rn_conn;
/* the HRESULTs of RPC errors */
#define RN_SERVER_UNAVAILABLE 0x800706BAu
#define RN_NO_ENDPOINTS 0x800706D9u
#define RN_PROTSEQ_NOT_SUPPORTED 0x800706A7u
#define RN_CALL_FAILED 0x800706BEu
#define RN_ACCESS_DENIED 0x80070005u
#define RN_PROTOCOL_ERROR 0x800706C0u
int rn_connect(rn_conn *c, const char *host, int port, uint32_t *hr);
/* bind the first presentation context (level 1: no authentication) */
int rn_bind(rn_conn *c, const uint8_t iid[16], unsigned vmaj, unsigned vmin, int level, const rn_cred *cred, uint32_t *hr);
int rn_alter(rn_conn *c, const uint8_t iid[16], unsigned vmaj, unsigned vmin, int *ctxid, uint32_t *hr);
int rn_call(rn_conn *c, int ctxid, unsigned opnum, const uint8_t *object, const uint8_t *in, size_t inn, rn_buf *out,
            uint32_t *hr);
void rn_close(rn_conn *c);
/* ept_map: the TCP port of an interface on a host */
int rn_epmap_port(void);
int rn_epmap(const char *host, const uint8_t iid[16], unsigned vmaj, unsigned vmin, int *port, uint32_t *hr);
int rn_resolve4(const char *host, uint8_t ip[4]);

/* ---- the server side (the Automation Manager of Linux): one connection */
typedef struct rn_srv rn_srv;
struct rn_srv {
    const uint8_t *iid; unsigned vmaj, vmin;    /* the interface served (0: any; c->ctx[c->cur] says which) */
    int allow_noauth;                           /* unauthenticated clients too */
    rn_pwlookup look; void *lookctx;
    const char *computer;
    /* a request: in (the stub), out (the reply's stub); return 0, or a fault status */
    uint32_t (*request)(rn_srv *s, rn_conn *c, unsigned opnum, const uint8_t *object, const uint8_t *in, size_t n,
                        rn_buf *out);
    void (*closed)(rn_srv *s, rn_conn *c);
    void *user;
};
void rn_serve(rn_srv *s, int fd);               /* until the client closes */
typedef struct rn_sconn rn_sconn;               /* a connection of the server, a PDU at a time (an event loop) */
rn_sconn *rn_sconn_new(int fd);
rn_conn *rn_sconn_conn(rn_sconn *sc);
int rn_sconn_step(rn_srv *s, rn_sconn *sc);    /* reads and handles one PDU; 0: the connection is over */
void rn_sconn_free(rn_srv *s, rn_sconn *sc);

/* GUIDs as text {xxxxxxxx-...} <-> 16 bytes (the little-endian layout of a GUID) */
int rn_guid_parse(const char *s, uint8_t g[16]);
void rn_guid_text(const uint8_t g[16], char out[39]);
void rn_utf16(rn_buf *b, const char *utf8, int upper);   /* UTF-16LE, no terminator */
char *rn_utf8(const uint8_t *p, size_t bytes);           /* malloc'd */
#endif
