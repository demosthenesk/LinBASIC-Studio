/* daosec.inc - Jet workgroup security (phase 39), included by dao.c.
 * The SYSTEM.MDW (users, groups, passwords, SIDs) and the permissions of a secured .mdb, in the format DAO / ADOX
 * write, measured on Win7 (DEV-39): the SID from the name and PID, the 3DES-EDE2 of the password, the ACEs of
 * MSysACEs with their access masks. The same on Linux and Windows, from our own code.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "jetfile.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
extern jdb *jet_new(int jet4, int codepage);    /* jetnew.c */

/* ================================================================ the crypto (name->SID, password->3DES) */
static const int SDES_IP[64]={58,50,42,34,26,18,10,2,60,52,44,36,28,20,12,4,62,54,46,38,30,22,14,6,64,56,48,40,32,24,16,8,57,49,41,33,25,17,9,1,59,51,43,35,27,19,11,3,61,53,45,37,29,21,13,5,63,55,47,39,31,23,15,7};
static const int SDES_FP[64]={40,8,48,16,56,24,64,32,39,7,47,15,55,23,63,31,38,6,46,14,54,22,62,30,37,5,45,13,53,21,61,29,36,4,44,12,52,20,60,28,35,3,43,11,51,19,59,27,34,2,42,10,50,18,58,26,33,1,41,9,49,17,57,25};
static const int SDES_E[48]={32,1,2,3,4,5,4,5,6,7,8,9,8,9,10,11,12,13,12,13,14,15,16,17,16,17,18,19,20,21,20,21,22,23,24,25,24,25,26,27,28,29,28,29,30,31,32,1};
static const int SDES_P[32]={16,7,20,21,29,12,28,17,1,15,23,26,5,18,31,10,2,8,24,14,32,27,3,9,19,13,30,6,22,11,4,25};
static const int SDES_PC1[56]={57,49,41,33,25,17,9,1,58,50,42,34,26,18,10,2,59,51,43,35,27,19,11,3,60,52,44,36,63,55,47,39,31,23,15,7,62,54,46,38,30,22,14,6,61,53,45,37,29,21,13,5,28,20,12,4};
static const int SDES_PC2[48]={14,17,11,24,1,5,3,28,15,6,21,10,23,19,12,4,26,8,16,7,27,20,13,2,41,52,31,37,47,55,30,40,51,45,33,48,44,49,39,56,34,53,46,42,50,36,29,32};
static const int SDES_SH[16]={1,1,2,2,2,2,2,2,1,2,2,2,2,2,2,1};
static const int SDES_S[8][64]={
{14,4,13,1,2,15,11,8,3,10,6,12,5,9,0,7,0,15,7,4,14,2,13,1,10,6,12,11,9,5,3,8,4,1,14,8,13,6,2,11,15,12,9,7,3,10,5,0,15,12,8,2,4,9,1,7,5,11,3,14,10,0,6,13},
{15,1,8,14,6,11,3,4,9,7,2,13,12,0,5,10,3,13,4,7,15,2,8,14,12,0,1,10,6,9,11,5,0,14,7,11,10,4,13,1,5,8,12,6,9,3,2,15,13,8,10,1,3,15,4,2,11,6,7,12,0,5,14,9},
{10,0,9,14,6,3,15,5,1,13,12,7,11,4,2,8,13,7,0,9,3,4,6,10,2,8,5,14,12,11,15,1,13,6,4,9,8,15,3,0,11,1,2,12,5,10,14,7,1,10,13,0,6,9,8,7,4,15,14,3,11,5,2,12},
{7,13,14,3,0,6,9,10,1,2,8,5,11,12,4,15,13,8,11,5,6,15,0,3,4,7,2,12,1,10,14,9,10,6,9,0,12,11,7,13,15,1,3,14,5,2,8,4,3,15,0,6,10,1,13,8,9,4,5,11,12,7,2,14},
{2,12,4,1,7,10,11,6,8,5,3,15,13,0,14,9,14,11,2,12,4,7,13,1,5,0,15,10,3,9,8,6,4,2,1,11,10,13,7,8,15,9,12,5,6,3,0,14,11,8,12,7,1,14,2,13,6,15,0,9,10,4,5,3},
{12,1,10,15,9,2,6,8,0,13,3,4,14,7,5,11,10,15,4,2,7,12,9,5,6,1,13,14,0,11,3,8,9,14,15,5,2,8,12,3,7,0,4,10,1,13,11,6,4,3,2,12,9,5,15,10,11,14,1,7,6,0,8,13},
{4,11,2,14,15,0,8,13,3,12,9,7,5,10,6,1,13,0,11,7,4,9,1,10,14,3,5,12,2,15,8,6,1,4,11,13,12,3,7,14,10,15,6,8,0,5,9,2,6,11,13,8,1,4,10,7,9,5,0,15,14,2,3,12},
{13,2,8,4,6,15,11,1,10,9,3,14,5,0,12,7,1,15,13,8,10,3,7,4,12,5,6,11,0,14,9,2,7,11,4,1,9,12,14,2,0,6,10,13,15,3,5,8,2,1,14,7,4,10,8,13,15,12,9,0,3,5,6,11}};
static void sdes_perm(const unsigned char*in,unsigned char*out,const int*t,int n){memset(out,0,(size_t)((n+7)/8));for(int i=0;i<n;i++){int b=t[i]-1;if(in[b/8]>>(7-b%8)&1)out[i/8]|=(unsigned char)(1<<(7-i%8));}}
static void sdes_keys(const unsigned char k[8],unsigned char sub[16][6]){
  unsigned char pc1[7];sdes_perm(k,pc1,SDES_PC1,56);
  uint32_t c=0,d=0;for(int i=0;i<28;i++)c=c<<1|(pc1[i/8]>>(7-i%8)&1);for(int i=28;i<56;i++)d=d<<1|(pc1[i/8]>>(7-i%8)&1);
  for(int r=0;r<16;r++){for(int s=0;s<SDES_SH[r];s++){c=(c<<1|c>>27)&0xFFFFFFF;d=(d<<1|d>>27)&0xFFFFFFF;}
    unsigned char cd[7]={0};for(int i=0;i<28;i++)cd[i/8]|=(unsigned char)((c>>(27-i)&1)<<(7-i%8));
    for(int i=0;i<28;i++){int j=i+28;cd[j/8]|=(unsigned char)((d>>(27-i)&1)<<(7-j%8));}
    sdes_perm(cd,sub[r],SDES_PC2,48);}
}
static void sdes_block(const unsigned char in[8],unsigned char out[8],unsigned char sub[16][6],int dec){
  unsigned char ip[8];sdes_perm(in,ip,SDES_IP,64);
  uint32_t L=0,R=0;for(int i=0;i<32;i++)L=L<<1|(ip[i/8]>>(7-i%8)&1);for(int i=32;i<64;i++)R=R<<1|(ip[i/8]>>(7-i%8)&1);
  for(int r=0;r<16;r++){unsigned char*ks=sub[dec?15-r:r];
    unsigned char rb[4];for(int i=0;i<4;i++)rb[i]=(unsigned char)(R>>(24-8*i)&0xFF);
    unsigned char e[6];sdes_perm(rb,e,SDES_E,48);unsigned char x[6];for(int i=0;i<6;i++)x[i]=e[i]^ks[i];
    uint32_t so=0;for(int b=0;b<8;b++){int six=0;for(int i=0;i<6;i++)six=six<<1|(x[(b*6+i)/8]>>(7-(b*6+i)%8)&1);int row=(six>>5&1)<<1|(six&1),col=six>>1&0xF;so=so<<4|(uint32_t)SDES_S[b][row*16+col];}
    unsigned char sb[4];for(int i=0;i<4;i++)sb[i]=(unsigned char)(so>>(24-8*i)&0xFF);
    unsigned char pp[4];sdes_perm(sb,pp,SDES_P,32);uint32_t fv=0;for(int i=0;i<4;i++)fv=fv<<8|pp[i];
    uint32_t t=R;R=L^fv;L=t;}
  unsigned char pre[8];for(int i=0;i<4;i++)pre[i]=(unsigned char)(R>>(24-8*i)&0xFF);for(int i=0;i<4;i++)pre[4+i]=(unsigned char)(L>>(24-8*i)&0xFF);
  sdes_perm(pre,out,SDES_FP,64);
}
static void sec_3des(const unsigned char key[16],const unsigned char*in,unsigned char*out,int nblk,int dec){
  unsigned char s1[16][6],s2[16][6];sdes_keys(key,s1);sdes_keys(key+8,s2);
  for(int b=0;b<nblk;b++){unsigned char t1[8],t2[8];
    if(!dec){sdes_block(in+8*b,t1,s1,0);sdes_block(t1,t2,s2,1);sdes_block(t2,out+8*b,s1,0);}
    else{sdes_block(in+8*b,t1,s1,1);sdes_block(t1,t2,s2,0);sdes_block(t2,out+8*b,s1,1);}}
}
#define SEC_PWKEY ((const unsigned char*)"kjhggautnitremvk")
#define SEC_MAGIC 0x7FA52EBDu
static void sec_password(const char*pw,int jet4,unsigned char*out){
  int blocks=jet4?5:2;unsigned char plain[40];memset(plain,0,sizeof plain);int n=0;
  if(jet4){for(const char*p=pw;*p&&n<4*blocks;p++){plain[2*n]=(unsigned char)*p;plain[2*n+1]=0;n++;}}
  else{for(const char*p=pw;*p&&n<8*blocks;p++)plain[n++]=(unsigned char)*p;}
  sec_3des(SEC_PWKEY,plain,out,blocks,0);
}
static int sec_sid_calc(const unsigned char*nm,int nl,const unsigned char*pid,int pl,unsigned char*out){
  unsigned char pr[64];for(int i=0;i<pl&&i<64;i++)pr[i]=pid[pl-1-i];
  unsigned char z[256];int zn=0;int inc=nl/(pl-1>0?pl-1:1);
  for(int i=0;i<pl;i++){z[zn++]=pr[i];if(i<pl-1)for(int k=0;k<inc&&i*inc+k<nl;k++)z[zn++]=nm[i*inc+k];}
  for(int k=(pl-1)*inc;k<nl;k++)z[zn++]=nm[k];
  int n=zn,half=n/2;unsigned char y[256];for(int i=0;i<n;i++)y[i]=z[(i+half)%n];
  int r=(nl%7)+1;unsigned char rot[256];
  for(int i=0;i<n;i++){int from=i*8+r;unsigned char v=0;for(int b=0;b<8;b++){int bit=from+b,by=(bit/8)%n,bo=bit%8;v=(unsigned char)(v<<1|(y[by]>>(7-bo)&1));}rot[i]=v;}
  uint32_t xv=SEC_MAGIC/(uint32_t)nl;int off;
  if(pl==4){out[0]=0xFF;off=1;}else{out[0]=0xFE;out[1]=(unsigned char)pl;off=2;}
  for(int i=0;i<n;i++)out[off+i]=rot[i]^(unsigned char)((xv*(uint32_t)i)&0xFF);
  return off+n;
}

/* ================================================================ text helpers for MSys* columns */
static char *sec_text_get(jv *v, int jet4, int cp){
    if (!v || v->null || !v->p || !v->n) return strdup("");
    if (jet4) return jet_utf16_to_utf8((const uint16_t *)v->p, v->n / 2);
    uint16_t w[600]; int k = jet_cp_to_utf16(cp, v->p, v->n, w); return jet_utf16_to_utf8(w, k);
}
/* set a Text value from UTF-8 (plain UTF-16LE for Jet 4; the writer compresses it) */
static void sec_text_set(jv *v, const char *s, int jet4, int cp){
    if (jet4) { uint16_t *w; int n = jet_utf8_to_utf16(s, &w); jet_val_set(v, w, n * 2); free(w); }
    else { uint16_t *w; int n = jet_utf8_to_utf16(s, &w); unsigned char b[600]; int k = jet_utf16_to_cp(cp, w, n, b); free(w); jet_val_set(v, b, k); }
}

/* ================================================================ the workgroup model */
typedef struct secacct {
    char *name; int group;
    unsigned char sid[128]; int sidlen;
    unsigned char pw[40]; int pwlen;
    int builtin;
    int seq;                            /* 0: read from the file; then the order they were appended in */
} secacct;
typedef struct secmem { unsigned char g[128]; int gl; unsigned char u[128]; int ul; int phys; } secmem;
typedef struct secwg {
    char *path; int jet4, cp, ok, synth, missing;
    secacct *a; int na, acap, aseq;
    secmem *m; int nm, mcap, mphys;
    unsigned char admins_sid[128]; int admins_len;
} secwg;
static secwg g_wg;

static const unsigned char SID_USERS[2]={0x02,0x01}, SID_ENGINE[2]={0x02,0x03}, SID_CREATOR[2]={0x02,0x04}, SID_ADMIN[2]={0x03,0x01};

static secacct *sec_add_acct(secwg *w, const char *name, int group){
    if (w->na == w->acap) { w->acap = w->acap ? w->acap * 2 : 16; w->a = realloc(w->a, sizeof *w->a * (size_t)w->acap); }
    secacct *a = &w->a[w->na++]; memset(a, 0, sizeof *a); a->name = strdup(name); a->group = group;
    if (w->ok) a->seq = ++w->aseq;      /* (appended after the file was read) */
    return a;
}
static void sec_add_mem(secwg *w, const unsigned char *g, int gl, const unsigned char *u, int ul){
    for (int i = 0; i < w->nm; i++) if (w->m[i].gl==gl && w->m[i].ul==ul && !memcmp(w->m[i].g,g,(size_t)gl) && !memcmp(w->m[i].u,u,(size_t)ul)) return;
    if (w->nm == w->mcap) { w->mcap = w->mcap ? w->mcap * 2 : 16; w->m = realloc(w->m, sizeof *w->m * (size_t)w->mcap); }
    secmem *m = &w->m[w->nm++]; memcpy(m->g, g, (size_t)gl); m->gl = gl; memcpy(m->u, u, (size_t)ul); m->ul = ul;
    m->phys = ++w->mphys;               /* (the order of MSysGroups: ADOX lists a group's users so) */
}
static secacct *sec_by_name(secwg *w, const char *name, int group_hint){
    for (int i = 0; i < w->na; i++)
        if (!jet_strcasecmp8(w->a[i].name, name) && (group_hint < 0 || w->a[i].group == group_hint)) return &w->a[i];
    return 0;
}
static void sec_wg_clear(secwg *w){ for (int i=0;i<w->na;i++) free(w->a[i].name); free(w->path); free(w->a); free(w->m); memset(w,0,sizeof *w); }

/* an in-memory default workgroup (no SystemDB, or the file missing): admin + Admins/Users/Engine/Creator */
static void sec_wg_synth(secwg *w){
    sec_wg_clear(w); w->jet4 = 1; w->cp = 1252; w->synth = 1;
    unsigned char adm[128]; int al = sec_sid_calc((const unsigned char*)"Admins", 6, (const unsigned char*)"", 0, adm);
    secacct *a;
    a = sec_add_acct(w, "Admins", 1); memcpy(a->sid, adm, (size_t)al); a->sidlen = al; a->builtin = 1;
    memcpy(w->admins_sid, adm, (size_t)al); w->admins_len = al;
    a = sec_add_acct(w, "Users", 1); memcpy(a->sid, SID_USERS, 2); a->sidlen = 2; a->builtin = 1;
    a = sec_add_acct(w, "Engine", 0); memcpy(a->sid, SID_ENGINE, 2); a->sidlen = 2; a->builtin = 1;
    a = sec_add_acct(w, "Creator", 0); memcpy(a->sid, SID_CREATOR, 2); a->sidlen = 2; a->builtin = 1;
    secacct *am = sec_add_acct(w, "admin", 0); memcpy(am->sid, SID_ADMIN, 2); am->sidlen = 2; am->builtin = 1;
    sec_password("", 1, am->pw); am->pwlen = 40;
    sec_add_mem(w, w->a[0].sid, w->a[0].sidlen, am->sid, am->sidlen);
    sec_add_mem(w, SID_USERS, 2, am->sid, am->sidlen);
    w->ok = 1;
}

static const char *sec_sid_name(secwg *w, const unsigned char *sid, int n){
    for (int i = 0; i < w->na; i++) if (w->a[i].sidlen == n && !memcmp(w->a[i].sid, sid, (size_t)n)) return w->a[i].name;
    return "";
}
/* memberships by the user's name, then the group's */
static int sec_mem_cmp(secwg *w, const secmem *a, const secmem *b){
    int c = jet_strcasecmp8(sec_sid_name(w, a->u, a->ul), sec_sid_name(w, b->u, b->ul));
    return c ? c : jet_strcasecmp8(sec_sid_name(w, a->g, a->gl), sec_sid_name(w, b->g, b->gl));
}
static int sec_wg_load(secwg *w){
    if (w->ok) return 1;
    if (!w->path || !*w->path) { sec_wg_synth(w); return 1; }
    char err[256];
    jdb *db = jet_read_opt(w->path, 0, err, sizeof err, 0);
    if (!db) {                          /* no such workgroup file: logins give 3028, as Jet */
        char *keep = w->path; w->path = 0; sec_wg_synth(w); w->path = keep; w->missing = 1; return 1;
    }
    w->jet4 = db->jet4; w->cp = db->codepage;
    jtable *acc = jet_table(db, "MSysAccounts");
    if (acc) for (int r = 0; r < acc->nrows; r++) {
        jetcol *fg = jet_col(acc, "FGroup"), *nm = jet_col(acc, "Name"), *sd = jet_col(acc, "SID"), *pw = jet_col(acc, "Password");
        jv *fv = fg ? jet_val(acc, r, fg->num) : 0;
        int grp = fv ? (fv->n != 0) : 0;   /* a Bool: the value is in ->n, ->p is NULL */
        char *name = sec_text_get(nm ? jet_val(acc, r, nm->num) : 0, w->jet4, w->cp);
        secacct *a = sec_add_acct(w, name, grp); free(name);
        jv *sv = sd ? jet_val(acc, r, sd->num) : 0;
        if (sv && !sv->null && sv->p) { a->sidlen = sv->n < (int)sizeof a->sid ? sv->n : (int)sizeof a->sid; memcpy(a->sid, sv->p, (size_t)a->sidlen); }
        jv *pv = pw ? jet_val(acc, r, pw->num) : 0;
        if (pv && !pv->null && pv->p) { a->pwlen = pv->n < (int)sizeof a->pw ? pv->n : (int)sizeof a->pw; memcpy(a->pw, pv->p, (size_t)a->pwlen); }
        if (!jet_strcasecmp8(a->name,"Admin")||!jet_strcasecmp8(a->name,"Admins")||!jet_strcasecmp8(a->name,"Users")||!jet_strcasecmp8(a->name,"Creator")||!jet_strcasecmp8(a->name,"Engine")) a->builtin = 1;
        if (!jet_strcasecmp8(a->name,"Admins")) { memcpy(w->admins_sid, a->sid, (size_t)a->sidlen); w->admins_len = a->sidlen; }
    }
    jtable *grp = jet_table(db, "MSysGroups");
    if (grp) for (int r = 0; r < grp->nrows; r++) {
        jetcol *cg = jet_col(grp, "GroupSID"), *cu = jet_col(grp, "UserSID");
        jv *gv = cg ? jet_val(grp, r, cg->num) : 0, *uv = cu ? jet_val(grp, r, cu->num) : 0;
        if (gv && uv && !gv->null && !uv->null && gv->p && uv->p) sec_add_mem(w, gv->p, gv->n, uv->p, uv->n);
    }
    jet_free(db);
    /* DAO lists the accounts of the file by name, then the ones appended since in their order (DEV-39 t39): the
     * model keeps that order - sorted when read, appended at the end */
    for (int i = 1; i < w->na; i++) for (int k = i; k > 0 && jet_strcasecmp8(w->a[k-1].name, w->a[k].name) > 0; k--) {
        secacct t = w->a[k]; w->a[k] = w->a[k-1]; w->a[k-1] = t; }
    for (int i = 1; i < w->nm; i++) for (int k = i; k > 0 && sec_mem_cmp(w, &w->m[k-1], &w->m[k]) > 0; k--) {
        secmem t = w->m[k]; w->m[k] = w->m[k-1]; w->m[k-1] = t; }
    w->ok = 1;
    return 1;
}

static int sec_wg_save(secwg *w){
    if (w->synth || !w->path || !*w->path) return 1;    /* the default workgroup lives in memory only */
    char err[256];
    jdb *db = jet_read_opt(w->path, 0, err, sizeof err, 0);
    if (!db) return 0;
    jtable *acc = jet_table(db, "MSysAccounts"), *grp = jet_table(db, "MSysGroups");
    if (!acc || !grp) { jet_free(db); return 0; }
    acc->nrows = 0; grp->nrows = 0;
    jetcol *cFG=jet_col(acc,"FGroup"),*cNM=jet_col(acc,"Name"),*cSID=jet_col(acc,"SID"),*cPW=jet_col(acc,"Password");
    for (int i = 0; i < w->na; i++) {
        secacct *a = &w->a[i]; int r = jet_row_add(acc);
        jv *bv = jet_val(acc, r, cFG->num); bv->null = 0; bv->n = a->group ? 1 : 0;   /* Bool: value in ->n */
        sec_text_set(jet_val(acc, r, cNM->num), a->name, w->jet4, w->cp);
        jet_val_set(jet_val(acc, r, cSID->num), a->sid, a->sidlen);
        if (!a->group && a->pwlen) jet_val_set(jet_val(acc, r, cPW->num), a->pw, a->pwlen);
    }
    jetcol *gG=jet_col(grp,"GroupSID"),*gU=jet_col(grp,"UserSID");
    int *ord = malloc(sizeof(int) * (size_t)(w->nm + 1));           /* (in the order of the file: ADOX shows it) */
    for (int i = 0; i < w->nm; i++) ord[i] = i;
    for (int i = 1; i < w->nm; i++) for (int k = i; k > 0 && w->m[ord[k-1]].phys > w->m[ord[k]].phys; k--) { int t = ord[k]; ord[k] = ord[k-1]; ord[k-1] = t; }
    for (int j = 0; j < w->nm; j++) {
        secmem *m = &w->m[ord[j]];
        int r = jet_row_add(grp);
        jet_val_set(jet_val(grp, r, gG->num), m->g, m->gl);
        jet_val_set(jet_val(grp, r, gU->num), m->u, m->ul);
    }
    free(ord);
    int rc = jet_write(db, w->path, err, sizeof err);
    jet_free(db);
    return rc == 0;
}

/* set DBEngine.SystemDB: remember the path (native form: backslashes -> '/'), drop the cached model */
void sec_set_systemdb(const char *path){
    sec_wg_clear(&g_wg);
    if (path && *path) { char *np = native_path(path); g_wg.path = np; }   /* native_path (dao.c) resolves case too */
    else g_wg.path = strdup("");
}
static secwg *sec_wg(void){ sec_wg_load(&g_wg); return &g_wg; }

/* login: 0 ok, else 3029 (bad name/password). *out_user = the account name (canonical). The default "admin"/"" always ok. */
int sec_login(const char *user, const char *pwd){
    secwg *w = sec_wg();
    secacct *a = sec_by_name(w, user && *user ? user : "admin", 0);
    if (!a || a->group) return 3029;
    unsigned char want[40]; int n = w->jet4 ? 40 : 16;
    sec_password(pwd ? pwd : "", w->jet4, want);
    int have = a->pwlen ? a->pwlen : 0;
    if (!have) return (pwd && *pwd) ? 3029 : 0;         /* no stored password = empty password */
    if (have != n || memcmp(a->pw, want, (size_t)n)) return 3029;
    return 0;
}

/* ================================================================ permissions on a secured .mdb */
/* the security of one open database: its owners and ACEs, read from the real .mdb (MSysObjects / MSysACEs) */
typedef struct secace { uint32_t oid; unsigned char sid[128]; int sidlen; uint32_t acm; int inherit; } secace;
typedef struct secobj { uint32_t id, parent; char *name; int type; unsigned char owner[128]; int ownerlen; } secobj;
typedef struct secdb {
    char *mdb; int secured, loaded;
    secobj *o; int no, ocap;
    secace *e; int ne, ecap;
    unsigned char admins[128]; int adminslen;      /* the database's Admins SID */
    unsigned char ks[128]; int kslen;              /* the file's keystream of the SIDs (Admins raw ^ obfuscated) */
} secdb;

static secobj *secdb_obj_name(secdb *s, const char *cont, const char *name){
    /* a document "T1" in container "Tables" -> a MSysObjects row of that name whose parent is the container id */
    uint32_t pid = 0;
    for (int i = 0; i < s->no; i++) if ((s->o[i].parent & 0xFFFFFF) == 0 && s->o[i].name && !jet_strcasecmp8(s->o[i].name, cont)) { pid = s->o[i].id & 0xFFFFFF; break; }
    for (int i = 0; i < s->no; i++) if ((s->o[i].parent & 0xFFFFFF) == pid && s->o[i].name && !jet_strcasecmp8(s->o[i].name, name)) return &s->o[i];
    return 0;
}
static secobj *secdb_container(secdb *s, const char *cont){
    for (int i = 0; i < s->no; i++) if ((s->o[i].parent & 0xFFFFFF) == 0 && s->o[i].name && !jet_strcasecmp8(s->o[i].name, cont)) return &s->o[i];
    return 0;
}

static void secdb_load(secdb *s){
    if (s->loaded || !s->mdb) return;
    s->loaded = 1;
    char err[256];
    jdb *db = jet_read_opt(s->mdb, 0, err, sizeof err, 0);
    if (!db) return;
    jtable *obj = jet_table(db, "MSysObjects");
    if (obj) for (int r = 0; r < obj->nrows; r++) {
        jetcol *ci=jet_col(obj,"Id"),*cn=jet_col(obj,"Name"),*cp=jet_col(obj,"ParentId"),*ct=jet_col(obj,"Type"),*co=jet_col(obj,"Owner");
        if (!ci||!cn||!cp) continue;
        if (s->no==s->ocap){s->ocap=s->ocap?s->ocap*2:32;s->o=realloc(s->o,sizeof*s->o*(size_t)s->ocap);}
        secobj *o=&s->o[s->no++]; memset(o,0,sizeof*o);
        jv *iv=jet_val(obj,r,ci->num); o->id = iv&&iv->p?*(uint32_t*)iv->p:0;
        jv *pv=jet_val(obj,r,cp->num); o->parent = pv&&!pv->null&&pv->p?*(uint32_t*)pv->p:0;
        jv *tv=ct?jet_val(obj,r,ct->num):0; o->type = tv&&!tv->null&&tv->p?tv->p[0]:0;
        o->name = sec_text_get(jet_val(obj,r,cn->num), db->jet4, db->codepage);
        jv *ov=co?jet_val(obj,r,co->num):0; if(ov&&!ov->null&&ov->p){o->ownerlen=ov->n<128?ov->n:128;memcpy(o->owner,ov->p,(size_t)o->ownerlen);}
    }
    jtable *ace = jet_table(db, "MSysACEs");
    if (ace) for (int r = 0; r < ace->nrows; r++) {
        jetcol *co=jet_col(ace,"ObjectId"),*cs=jet_col(ace,"SID"),*cm=jet_col(ace,"ACM"),*ci=jet_col(ace,"FInheritable");
        if (!co||!cs||!cm) continue;
        if (s->ne==s->ecap){s->ecap=s->ecap?s->ecap*2:64;s->e=realloc(s->e,sizeof*s->e*(size_t)s->ecap);}
        secace *e=&s->e[s->ne++]; memset(e,0,sizeof*e);
        jv *ov=jet_val(ace,r,co->num); e->oid = ov&&ov->p?(*(uint32_t*)ov->p)&0xFFFFFF:0;
        jv *sv=jet_val(ace,r,cs->num); if(sv&&!sv->null&&sv->p){e->sidlen=sv->n<128?sv->n:128;memcpy(e->sid,sv->p,(size_t)e->sidlen);}
        jv *mv=jet_val(ace,r,cm->num); e->acm = mv&&mv->p?*(uint32_t*)mv->p:0;
        jv *iv=ci?jet_val(ace,r,ci->num):0; e->inherit = iv&&iv->p&&iv->n&&iv->p[0];
    }
    /* the database's Admins SID = the long SID on the ACEs (the per-database Admins group); its presence also
     * marks the database as secured by a real workgroup */
    jet_free(db);
    /* the SIDs in a .mdb (MSysObjects.Owner, MSysACEs.SID) are XORed with a per-file position keystream (jetnew.c).
     * Derive it from the Admins group (its raw SID is in the .mdw, its obfuscated SID is the long one on the ACEs),
     * then de-obfuscate every ACE SID and owner, so they match the workgroup's raw SIDs. */
    unsigned char obf[128]; int obflen = 0;
    for (int i = 0; i < s->ne; i++) if (s->e[i].sidlen > 6) { memcpy(obf, s->e[i].sid, (size_t)s->e[i].sidlen); obflen = s->e[i].sidlen; s->secured = 1; break; }
    unsigned char ks[128]; int kslen = 0;
    /* the first 2 bytes from the owner of MSysObjects, always Engine (02 03); the rest from the Admins group when it is
     * this workgroup's (the same 2 bytes): with another workgroup only the built-in SIDs (Users, admin ...) are known */
    unsigned char k2[2] = { 0, 0 }; int havek2 = 0;
    for (int i = 0; i < s->no; i++) if (s->o[i].name && !strcmp(s->o[i].name, "MSysObjects") && s->o[i].ownerlen == 2) {
        k2[0] = (unsigned char)(s->o[i].owner[0] ^ 0x02); k2[1] = (unsigned char)(s->o[i].owner[1] ^ 0x03); havek2 = 1; break; }
    if (obflen) {
        secwg *w = sec_wg();
        if (w->admins_len) { kslen = w->admins_len < obflen ? w->admins_len : obflen; for (int i = 0; i < kslen; i++) ks[i] = w->admins_sid[i] ^ obf[i]; }
        if (havek2 && kslen >= 2 && (ks[0] != k2[0] || ks[1] != k2[1])) kslen = 0;
    }
    if (!kslen && havek2) { ks[0] = k2[0]; ks[1] = k2[1]; kslen = 2; }
    if (kslen) { memcpy(s->ks, ks, (size_t)kslen); s->kslen = kslen; }
    if (kslen) {
        for (int i = 0; i < s->ne; i++) for (int b = 0; b < s->e[i].sidlen && b < kslen; b++) s->e[i].sid[b] ^= ks[b];
        for (int i = 0; i < s->no; i++) for (int b = 0; b < s->o[i].ownerlen && b < kslen; b++) s->o[i].owner[b] ^= ks[b];
        /* the database's Admins SID, now de-obfuscated, equals the workgroup's raw Admins */
        if (obflen) { memcpy(s->admins, obf, (size_t)obflen); for (int b = 0; b < obflen && b < kslen; b++) s->admins[b] ^= ks[b]; s->adminslen = obflen; }
    }
}

/* the SID of an account name in this database's workgroup (the long Admins SID for "Admins") */
static int secdb_name_sid(secdb *s, const char *name, unsigned char *out){
    secwg *w = sec_wg();
    if (!jet_strcasecmp8(name, "Admins") && s->adminslen) { memcpy(out, s->admins, (size_t)s->adminslen); return s->adminslen; }
    secacct *a = sec_by_name(w, name, -1);
    if (a) { memcpy(out, a->sid, (size_t)a->sidlen); return a->sidlen; }
    return 0;
}
/* the groups a user's SID is a member of (their SIDs), for the effective permission */
static int secdb_is_member(secwg *w, const unsigned char *usid, int ul, const unsigned char *gsid, int gl){
    /* every user is in the Users group for its permissions, listed there or not (DEV-39 t39: C, only in G1, opens the
     * database by Users' permission on MSysDb) */
    if (gl == 2 && gsid[0] == SID_USERS[0] && gsid[1] == SID_USERS[1]) return 1;
    for (int m = 0; m < w->nm; m++)
        if (w->m[m].ul==ul && !memcmp(w->m[m].u,usid,(size_t)ul) && w->m[m].gl==gl && !memcmp(w->m[m].g,gsid,(size_t)gl)) return 1;
    /* a database's own Admins SID differs from the workgroup's; treat the admin user as an Admins member */
    return 0;
}
/* Permissions of an object for a user: all=0 the user's own ACE only; all=1 the effective (own + groups + owner +
 * Admins get implicit full), as DAO's Document.Permissions / AllPermissions and the engine's checks */
static uint32_t secdb_perm(secdb *s, uint32_t oid, const char *user, int all){
    secwg *w = sec_wg();
    unsigned char usid[128]; int ul = secdb_name_sid(s, user, usid);
    uint32_t p = 0;
    for (int i = 0; i < s->ne; i++) {
        if (s->e[i].oid != oid) continue;
        int mine = s->e[i].sidlen==ul && !memcmp(s->e[i].sid,usid,(size_t)ul);
        int viagroup = 0;
        if (all && !mine) {
            secacct *ua = sec_by_name(w, user, 0);
            if (ua) viagroup = secdb_is_member(w, ua->sid, ua->sidlen, s->e[i].sid, s->e[i].sidlen);
        }
        if (mine || viagroup) p |= s->e[i].acm;
    }
    return p;
}
static uint32_t secdb_eff(secdb *s, uint32_t oid, const char *user){ return secdb_perm(s, oid, user, 1); }


/* ================================================================ account operations (validation as DAO) */
/* add a user account to the workgroup; returns 0 or the DAO error */
static int sec_user_append(const char *name, const char *pid, const char *pwd){
    secwg *w = sec_wg();
    if (!name || !*name) return 3030;
    if (!pid || (int)strlen(pid) < 4) return 3304;
    if (sec_by_name(w, name, -1)) return 3390;
    secacct *a = sec_add_acct(w, name, 0);
    a->sidlen = sec_sid_calc((const unsigned char*)name, (int)strlen(name), (const unsigned char*)pid, (int)strlen(pid), a->sid);
    sec_password(pwd ? pwd : "", w->jet4, a->pw); a->pwlen = w->jet4 ? 40 : 16;
    sec_wg_save(w);                     /* (not in the Users group: the program puts it there, DEV-39 t39) */
    return 0;
}
static int sec_group_append(const char *name, const char *pid){
    secwg *w = sec_wg();
    if (!name || !*name) return 3030;
    if (!pid || (int)strlen(pid) < 4) return 3304;
    if (sec_by_name(w, name, -1)) return 3390;
    secacct *a = sec_add_acct(w, name, 1);
    a->sidlen = sec_sid_calc((const unsigned char*)name, (int)strlen(name), (const unsigned char*)pid, (int)strlen(pid), a->sid);
    sec_wg_save(w);
    return 0;
}
static int sec_member_append(const char *uname, const char *gname){
    secwg *w = sec_wg();
    secacct *u = sec_by_name(w, uname, 0), *g = sec_by_name(w, gname, 1);
    if (!u || !g) return 3265;
    sec_add_mem(w, g->sid, g->sidlen, u->sid, u->sidlen);
    sec_wg_save(w);
    return 0;
}
static int sec_acct_delete(const char *name, int group){
    secwg *w = sec_wg();
    secacct *a = sec_by_name(w, name, group);
    if (!a) return 3265;
    if (a->builtin) return 3032;
    /* drop memberships that name its SID */
    for (int i = w->nm - 1; i >= 0; i--)
        if ((w->m[i].ul == a->sidlen && !memcmp(w->m[i].u, a->sid, (size_t)a->sidlen)) ||
            (w->m[i].gl == a->sidlen && !memcmp(w->m[i].g, a->sid, (size_t)a->sidlen))) {
            memmove(&w->m[i], &w->m[i+1], sizeof *w->m * (size_t)(w->nm - i - 1)); w->nm--;
        }
    int idx = (int)(a - w->a); free(a->name);
    memmove(&w->a[idx], &w->a[idx+1], sizeof *w->a * (size_t)(w->na - idx - 1)); w->na--;
    sec_wg_save(w);
    return 0;
}
static int sec_newpassword(const char *user, const char *oldpw, const char *newpw){
    secwg *w = sec_wg();
    secacct *a = sec_by_name(w, user, 0);
    if (!a) return 3265;
    unsigned char want[40]; int n = w->jet4 ? 40 : 16;
    sec_password(oldpw ? oldpw : "", w->jet4, want);
    int empty = 1; for (int i = 0; i < a->pwlen; i++) if (a->pw[i]) { empty = 0; break; }
    if (!(empty && (!oldpw || !*oldpw)))
        if (a->pwlen != n || memcmp(a->pw, want, (size_t)n)) return 3033;
    sec_password(newpw ? newpw : "", w->jet4, a->pw); a->pwlen = n;
    sec_wg_save(w);
    return 0;
}

/* the groups a user is in / the users of a group, into a dcoll of User/Group objects */
vbobj sec_user_new(const char *name, const char *pid, const char *pwd, int appended);
vbobj sec_group_new(const char *name, const char *pid, int appended);

/* ================================================================ the DAO objects */
static void user_clear(vbobj o){ duser *u=(duser*)o; free(u->name); free(u->pid); free(u->pwd); if (u->ugroups) vb_orelease((vbobj)u->ugroups); }
static void group_clear(vbobj o){ dgroup *g=(dgroup*)o; free(g->name); free(g->pid); if (g->gusers) vb_orelease((vbobj)g->gusers); }
static void cont_clear(vbobj o){ dcont *c=(dcont*)o; free(c->name); }
static void doc_clear(vbobj o){ ddoc *d=(ddoc*)o; free(d->cont); free(d->name); free(d->username); }

vbobj sec_user_new(const char *name, const char *pid, const char *pwd, int appended){
    duser *u = (duser*)vb_onew(&vb_cls_dao_user); vb_oaddref((vbobj)u);
    u->name = strdup(name?name:""); u->pid = strdup(pid?pid:""); u->pwd = strdup(pwd?pwd:""); u->appended = appended;
    return (vbobj)u;
}
vbobj sec_group_new(const char *name, const char *pid, int appended){
    dgroup *g = (dgroup*)vb_onew(&vb_cls_dao_group); vb_oaddref((vbobj)g);
    g->name = strdup(name?name:""); g->pid = strdup(pid?pid:""); g->appended = appended;
    return (vbobj)g;
}
vbobj sec_cont_new(vbobj db, const char *name){
    dcont *c = (dcont*)vb_onew(&vb_cls_dao_container); vb_oaddref((vbobj)c);
    c->db = db; c->name = strdup(name); return (vbobj)c;
}
/* the UserName of a Container ("" name) / Document stays with the database, as the objects of DAO's collections do
 * (db.Containers("Tables").Documents("T2").UserName = "B", then .Permissions = ... in another statement) */
static const char *doc_user_get(ddb *d, const char *cont, const char *name){
    char key[600]; snprintf(key, sizeof key, "%s\t%s", cont, name);
    for (int i = 0; d && i < d->nsecdu; i++) if (!jet_strcasecmp8(d->secdu[2*i], key)) return d->secdu[2*i+1];
    return d ? sec_curuser(d) : "admin";
}
static void doc_user_set(ddb *d, const char *cont, const char *name, const char *user){
    if (!d) return;
    char key[600]; snprintf(key, sizeof key, "%s\t%s", cont, name);
    for (int i = 0; i < d->nsecdu; i++) if (!jet_strcasecmp8(d->secdu[2*i], key)) { free(d->secdu[2*i+1]); d->secdu[2*i+1] = strdup(user); return; }
    d->secdu = realloc(d->secdu, sizeof(char *) * (size_t)(2 * (d->nsecdu + 1)));
    d->secdu[2*d->nsecdu] = strdup(key); d->secdu[2*d->nsecdu+1] = strdup(user); d->nsecdu++;
}
void sec_db_clear(ddb *d){ for (int i = 0; i < 2 * d->nsecdu; i++) free(d->secdu[i]); free(d->secdu); d->secdu = 0; d->nsecdu = 0; }
static vbobj sec_doc_new(vbobj db, const char *cont, const char *name){
    ddoc *d = (ddoc*)vb_onew(&vb_cls_dao_document); vb_oaddref((vbobj)d);
    d->db = db; d->cont = strdup(cont); d->name = strdup(name); d->username = strdup(doc_user_get(db ? DB(db) : 0, cont, name));
    return (vbobj)d;
}

dcoll *sec_coll(int kind, vbobj owner){ dcoll *c = coll_new(kind, owner); return c; }
static void sec_coll_load0(dcoll *c);

/* build the items of a Users/Groups/Groups-of-user/Users-of-group collection */
static int sec_item_cmp(const void *a, const void *b){
    vbobj x = vb_oid(*(vbobj const *)a), y = vb_oid(*(vbobj const *)b);
    const char *n1 = x->cls == &vb_cls_dao_user ? ((duser*)x)->name : ((dgroup*)x)->name;
    const char *n2 = y->cls == &vb_cls_dao_user ? ((duser*)y)->name : ((dgroup*)y)->name;
    return jet_strcasecmp8(n1, n2);
}
/* the items of a Users / Groups collection read now: by name, as DAO reads them from the workgroup file (a collection
 * read before keeps its order: the ones appended since at the end - phase 52, VB6 oracle DEV-52 mdw) */
static void sec_coll_sort(dcoll *c){
    if (c->n > 1 && (c->kind == C_USERS || c->kind == C_GROUPS || c->kind == C_UGROUPS || c->kind == C_GUSERS))
        qsort(c->items, (size_t)c->n, sizeof(vbobj), sec_item_cmp);
}
void sec_coll_load(dcoll *c){
    if (c->loaded && c->n) return;
    coll_clear_items(c); c->loaded = 1;
    sec_coll_load0(c);
    sec_coll_sort(c);
}
static void sec_coll_load0(dcoll *c){
    secwg *w = sec_wg();
    if (c->kind == C_USERS) {
        for (int i = 0; i < w->na; i++) if (!w->a[i].group) { vbobj u = sec_user_new(w->a[i].name, "", "", 1); coll_add(c, u); vb_orelease(u); }
    } else if (c->kind == C_GROUPS) {
        for (int i = 0; i < w->na; i++) if (w->a[i].group) { vbobj g = sec_group_new(w->a[i].name, "", 1); coll_add(c, g); vb_orelease(g); }
    } else if (c->kind == C_UGROUPS) {        /* the groups the owner user is in */
        secacct *u = sec_by_name(w, ((duser*)vb_oid(c->owner))->name, 0);
        if (u) for (int m = 0; m < w->nm; m++) if (w->m[m].ul == u->sidlen && !memcmp(w->m[m].u, u->sid, (size_t)u->sidlen))
            for (int i = 0; i < w->na; i++) if (w->a[i].group && w->a[i].sidlen == w->m[m].gl && !memcmp(w->a[i].sid, w->m[m].g, (size_t)w->m[m].gl)) { vbobj g = sec_group_new(w->a[i].name,"",1); coll_add(c,g); vb_orelease(g); }
    } else if (c->kind == C_GUSERS) {         /* the users of the owner group */
        secacct *g = sec_by_name(w, ((dgroup*)vb_oid(c->owner))->name, 1);
        if (g) for (int m = 0; m < w->nm; m++) if (w->m[m].gl == g->sidlen && !memcmp(w->m[m].g, g->sid, (size_t)g->sidlen))
            for (int i = 0; i < w->na; i++) if (!w->a[i].group && w->a[i].sidlen == w->m[m].ul && !memcmp(w->a[i].sid, w->m[m].u, (size_t)w->m[m].ul)) { vbobj u = sec_user_new(w->a[i].name,"","",1); coll_add(c,u); vb_orelease(u); }
    } else if (c->kind == C_DOCUMENTS) {      /* the Documents of a Container (owner = dcont) */
        dcont *ct = (dcont*)vb_oid(c->owner); ddb *db = ct->db ? DB(ct->db) : 0;
        if (db && db->sec) { secdb *s = db->sec; secdb_load(s); secobj *co = secdb_container(s, ct->name);
            if (co) for (int i = 0; i < s->no; i++) if ((s->o[i].parent & 0xFFFFFF) == (co->id & 0xFFFFFF) && s->o[i].name) { vbobj dd = sec_doc_new(ct->db, ct->name, s->o[i].name); coll_add(c, dd); vb_orelease(dd); } }
    }
}

/* Append to a security collection; returns 1 if handled */
int sec_coll_append(dcoll *c, vbobj item){
    item = vb_oid(item);
    int err = 0;
    if (c->kind == C_USERS && item->cls == &vb_cls_dao_user) { duser *u=(duser*)item; err = sec_user_append(u->name,u->pid,u->pwd); u->appended = !err; }
    else if (c->kind == C_GROUPS && item->cls == &vb_cls_dao_group) { dgroup *g=(dgroup*)item; err = sec_group_append(g->name,g->pid); g->appended = !err; }
    else if (c->kind == C_UGROUPS && item->cls == &vb_cls_dao_group) { dgroup *g=(dgroup*)item; err = sec_member_append(((duser*)vb_oid(c->owner))->name, g->name); }
    else if (c->kind == C_GUSERS && item->cls == &vb_cls_dao_user) { duser *u=(duser*)item; err = sec_member_append(u->name, ((dgroup*)vb_oid(c->owner))->name); }
    else { dao_raise(3420, coll_src(c), "Object invalid or no longer set."); return 1; }
    if (err) dao_raise(err, c->kind==C_GROUPS||c->kind==C_UGROUPS?"DAO.Groups":"DAO.Users",
        err==3304?"You must enter a personal identifier (PID) consisting of at least 4 and no more than 20 characters and digits."
        :err==3030?"'%s' is not a valid account name.":err==3390?"Account name already exists.":"Cannot perform this operation.",
        item->cls==&vb_cls_dao_user?((duser*)item)->name:((dgroup*)item)->name);
    else if (c->loaded && c->n) coll_add(c, item);   /* (at the end, as DAO appends) */
    else { c->loaded = 0; coll_load(c); }
    return 1;
}
/* a user out of a group (User.Groups.Delete / Group.Users.Delete) */
static int sec_member_remove(const char *uname, const char *gname){
    secwg *w = sec_wg();
    secacct *u = sec_by_name(w, uname, 0), *g = sec_by_name(w, gname, 1);
    if (!u || !g) return 3265;
    for (int i = w->nm - 1; i >= 0; i--)
        if (w->m[i].ul == u->sidlen && !memcmp(w->m[i].u, u->sid, (size_t)u->sidlen) &&
            w->m[i].gl == g->sidlen && !memcmp(w->m[i].g, g->sid, (size_t)g->sidlen)) {
            memmove(&w->m[i], &w->m[i+1], sizeof *w->m * (size_t)(w->nm - i - 1)); w->nm--;
            sec_wg_save(w);
            return 0;
        }
    return 3265;
}
int sec_coll_delete(dcoll *c, const char *name){
    int err = 0;
    if (c->kind == C_USERS) err = sec_acct_delete(name, 0);
    else if (c->kind == C_GROUPS) err = sec_acct_delete(name, 1);
    else if (c->kind == C_UGROUPS) err = sec_member_remove(((duser*)vb_oid(c->owner))->name, name);
    else if (c->kind == C_GUSERS) err = sec_member_remove(name, ((dgroup*)vb_oid(c->owner))->name);
    else return 0;
    if (err) dao_raise(err, coll_src(c), "Cannot perform this operation.");
    else { c->loaded = 0; coll_load(c); }
    return 1;
}

static vbvar user_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found){
    duser *u = (duser*)vb_oid(o); *found = 1; dao_src = "DAO.User";
    int set = kind == VBM_LET || kind == VBM_SET;
    if (!strcmp(name,"name")||!strcmp(name,"")) { if (set) { free(u->name); u->name = dao_strdup_v(argv[argc-1]); return vb_v_empty(); } return dao_vstr(u->name); }
    if (!strcmp(name,"pid")) { if (set) { free(u->pid); u->pid = dao_strdup_v(argv[argc-1]); return vb_v_empty(); } return dao_vstr(""); }
    if (!strcmp(name,"password")) { if (set) { free(u->pwd); u->pwd = dao_strdup_v(argv[argc-1]); return vb_v_empty(); } return dao_vstr(""); }
    if (!strcmp(name,"groups")) { if (!u->ugroups) u->ugroups = sec_coll(C_UGROUPS, o); dcoll *c = u->ugroups; vb_oaddref((vbobj)c); if (argc==0) return dao_retobj((vbobj)c); int f2; vbvar v = coll_member((vbobj)c,"item",kind,argc,argv,&f2); vb_orelease((vbobj)c); return v; }
    if (!strcmp(name,"creategroup")) { return dao_retobj(sec_group_new(argc>0?dao_str(argv[0]):"", "", 0)); }
    if (!strcmp(name,"newpassword")) { int e = sec_newpassword(u->name, argc>0?dao_str(argv[0]):"", argc>1?dao_str(argv[1]):""); if (e) dao_raise(e,"DAO.User","Cannot perform this operation."); return vb_v_empty(); }
    if (!strcmp(name,"properties")) return props_get(o, kind, argc, argv);
    *found = 0; return vb_v_empty();
}
static vbvar group_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found){
    dgroup *g = (dgroup*)vb_oid(o); *found = 1; dao_src = "DAO.Group";
    int set = kind == VBM_LET || kind == VBM_SET;
    if (!strcmp(name,"name")||!strcmp(name,"")) { if (set) { free(g->name); g->name = dao_strdup_v(argv[argc-1]); return vb_v_empty(); } return dao_vstr(g->name); }
    if (!strcmp(name,"pid")) { if (set) { free(g->pid); g->pid = dao_strdup_v(argv[argc-1]); return vb_v_empty(); } return dao_vstr(""); }
    if (!strcmp(name,"users")) { if (!g->gusers) g->gusers = sec_coll(C_GUSERS, o); dcoll *c = g->gusers; vb_oaddref((vbobj)c); if (argc==0) return dao_retobj((vbobj)c); int f2; vbvar v = coll_member((vbobj)c,"item",kind,argc,argv,&f2); vb_orelease((vbobj)c); return v; }
    if (!strcmp(name,"createuser")) { return dao_retobj(sec_user_new(argc>0?dao_str(argv[0]):"", argc>1?dao_str(argv[1]):"", argc>2?dao_str(argv[2]):"", 0)); }
    if (!strcmp(name,"properties")) return props_get(o, kind, argc, argv);
    *found = 0; return vb_v_empty();
}

static secacct *sec_by_sid_db(secdb *s, const unsigned char *sid, int n){
    secwg *w = sec_wg();
    for (int i = 0; i < w->na; i++) if (w->a[i].sidlen==n && !memcmp(w->a[i].sid,sid,(size_t)n)) return &w->a[i];
    (void)s; return 0;
}
/* set (replace) the ACE for a user on an object, in the cached secdb (persists for the process) */
static void secdb_set_perm_mem(secdb *s, uint32_t oid, const char *user, uint32_t mask){
    unsigned char sid[128]; int n = secdb_name_sid(s, user, sid);
    if (!n) return;
    for (int i = 0; i < s->ne; i++) if (s->e[i].oid==oid && s->e[i].sidlen==n && !memcmp(s->e[i].sid,sid,(size_t)n) && !s->e[i].inherit) { s->e[i].acm = mask; return; }
    if (s->ne==s->ecap){s->ecap=s->ecap?s->ecap*2:64;s->e=realloc(s->e,sizeof*s->e*(size_t)s->ecap);}
    secace *e=&s->e[s->ne++]; memset(e,0,sizeof*e); e->oid=oid; e->sidlen=n; memcpy(e->sid,sid,(size_t)n); e->acm=mask;
}

/* a change of a permission or an owner written into the .mdb itself (MSysACEs / MSysObjects.Owner, the SIDs
 * obfuscated again with the file's keystream), so that another program - Access, VB6, a LinBASIC program - sees it.
 * Only for a database secured by a workgroup (its keystream is known from its Admins SID); the DAO copy of the open
 * database keeps the permissions of the file when it writes it (mdbexport.c) */
static int secdb_obf(secdb *s, const unsigned char *raw, int n, unsigned char *out){
    if (n > s->kslen) return 0;
    for (int i = 0; i < n; i++) out[i] = (unsigned char)(raw[i] ^ s->ks[i]);
    return 1;
}
static uint32_t secdb_raw_id(secdb *s, uint32_t oid){
    for (int i = 0; i < s->no; i++) if ((s->o[i].id & 0xFFFFFF) == oid) return s->o[i].id;
    return oid;
}
static void secdb_write(secdb *s, uint32_t oid, const unsigned char *sid, int n, uint32_t mask, int owner){
    if (!s->secured || !s->kslen || !n) return;
    unsigned char ob[128];
    if (!secdb_obf(s, sid, n, ob)) return;
    char err[256];
    jdb *db = jet_read_opt(s->mdb, 0, err, sizeof err, 0);
    if (!db) return;
    uint32_t rid = secdb_raw_id(s, oid);
    int done = 0;
    if (owner) {
        jtable *obj = jet_table(db, "MSysObjects");
        jetcol *ci = obj ? jet_col(obj, "Id") : 0, *co = obj ? jet_col(obj, "Owner") : 0;
        if (ci && co) for (int r = 0; r < obj->nrows; r++) {
            jv *iv = jet_val(obj, r, ci->num);
            if (iv && iv->p && ((*(uint32_t *)iv->p) & 0xFFFFFF) == oid) { jet_val_set(jet_val(obj, r, co->num), ob, n); done = 1; }
        }
    } else {
        jtable *ace = jet_table(db, "MSysACEs");
        jetcol *co = ace ? jet_col(ace, "ObjectId") : 0, *cs = ace ? jet_col(ace, "SID") : 0, *cm = ace ? jet_col(ace, "ACM") : 0,
               *cf = ace ? jet_col(ace, "FInheritable") : 0;
        if (co && cs && cm) {
            for (int r = 0; r < ace->nrows; r++) {
                jv *ov = jet_val(ace, r, co->num), *sv = jet_val(ace, r, cs->num);
                if (!ov || !ov->p || ((*(uint32_t *)ov->p) & 0xFFFFFF) != oid || !sv || sv->null || sv->n != n || memcmp(sv->p, ob, (size_t)n)) continue;
                jv *fv = cf ? jet_val(ace, r, cf->num) : 0;
                if (fv && ((fv->p && fv->n && fv->p[0]) || (!fv->p && fv->n))) continue;   /* (the container's ACE for new objects) */
                jet_val_set(jet_val(ace, r, cm->num), &mask, 4); done = 1;
            }
            if (!done) {
                int r = jet_row_add(ace);
                jet_val_set(jet_val(ace, r, co->num), &rid, 4);
                jet_val_set(jet_val(ace, r, cs->num), ob, n);
                jet_val_set(jet_val(ace, r, cm->num), &mask, 4);
                if (cf) { jv *fv = jet_val(ace, r, cf->num); fv->null = 0; fv->n = 0; }
                done = 1;
            }
        }
    }
    if (done) jet_write(db, s->mdb, err, sizeof err);
    jet_free(db);
    /* the file written again has new numbers for its objects (jetwrite.c): read it again when next needed */
    if (done) {
        for (int i = 0; i < s->no; i++) free(s->o[i].name);
        free(s->o); free(s->e); s->o = 0; s->e = 0; s->no = s->ocap = s->ne = s->ecap = 0;
        s->loaded = 0; s->secured = 0; s->kslen = 0; s->adminslen = 0;
    }
}

static void secdb_set_perm(secdb *s, uint32_t oid, const char *user, uint32_t mask){
    secdb_set_perm_mem(s, oid, user, mask);
    unsigned char sid[128]; int n = secdb_name_sid(s, user, sid);
    secdb_write(s, oid, sid, n, mask, 0);
}
static void secdb_set_owner(secdb *s, uint32_t oid, const char *user){
    unsigned char sid[128]; int n = secdb_name_sid(s, user, sid);
    if (!n) return;
    for (int i=0;i<s->no;i++) if ((s->o[i].id&0xFFFFFF)==oid){memcpy(s->o[i].owner,sid,(size_t)n);s->o[i].ownerlen=n;}
    secdb_write(s, oid, sid, n, 0, 1);
}

/* a process-wide cache of per-.mdb security, so permission/owner changes a workspace makes are seen by another
 * workspace that opens the same file in this process (DEV-39 o1: set perms as A, reopen as B) */
static struct { char *path; secdb *s; } *g_secdbs; static int g_nsecdbs, g_csecdbs;
static secdb *secdb_for(const char *path){
    for (int i = 0; i < g_nsecdbs; i++) if (!strcmp(g_secdbs[i].path, path)) return g_secdbs[i].s;
    if (g_nsecdbs==g_csecdbs){g_csecdbs=g_csecdbs?g_csecdbs*2:8;g_secdbs=realloc(g_secdbs,sizeof*g_secdbs*(size_t)g_csecdbs);}
    secdb *s = calloc(1, sizeof *s); s->mdb = strdup(path);
    g_secdbs[g_nsecdbs].path = strdup(path); g_secdbs[g_nsecdbs].s = s; g_nsecdbs++;
    return s;
}

void sec_db_note_mdb(ddb *d, const char *mdbpath){
    if (!mdbpath) return;
    d->sec = secdb_for(mdbpath);          /* shared, process-wide (see secdb_for) */
}
void sec_db_free(ddb *d){ d->sec = 0; }   /* the secdb lives in the cache, not freed with the database */
int sec_db_secured(ddb *d){ secdb *s=d->sec; if(!s)return 0; secdb_load(s); return s->secured; }
char *sec_pending_user;
const char *sec_curuser(ddb *d){ if (d->secuser) return d->secuser; vbobj ws = d->ws; return ws ? ((dws*)vb_oid(ws))->user : "admin"; }
int sec_systemdb_is(const char *path){ char *np = native_path(path); int r = g_wg.path && !strcmp(np, g_wg.path); free(np); return r; }

/* check a user's permission for an operation on a table; raise the Jet error, return it (0 = allowed) */
int sec_db_perm_check(ddb *d, const char *table, int need, const char *src){
    secdb *s = d->sec; if (!s) return 0; secdb_load(s); if (!s->secured) return 0;
    secobj *o = secdb_obj_name(s, "Tables", table); if (!o) return 0;
    const char *user = sec_curuser(d);
    uint32_t p = secdb_eff(s, o->id & 0xFFFFFF, user);
    if ((p & (uint32_t)need) == (uint32_t)need) return 0;
    int err = need==dbSecInsertData?3107 : need==dbSecReplaceData?3108 : need==dbSecDeleteData?3109 : need==dbSecRetrieveData?3112 : 3033;
    const char *m = err==3107?"Record(s) cannot be added; no insert permission on '%s'."
        : err==3108?"Record(s) cannot be edited; no update permission on '%s'."
        : err==3109?"Record(s) cannot be deleted; no delete permission on '%s'."
        : err==3112?"Record(s) cannot be read; no read permission on '%s'."
        : "You do not have the necessary permissions to use the '%s' object.  Have your system administrator or the person who created this object establish the appropriate permissions for you.";
    dao_raise(err, src, m, table);
    return err;
}

/* a word/table name from sql at *p (skips spaces; stops at space ( ; , ); strips [] "" `` ); advances *p */
static void sec_tok(const char **p, char *out, int cap){
    const char *q = *p; while (*q==' '||*q=='\t'||*q=='\n'||*q=='\r') q++;
    int k=0; char quote=0;
    if (*q=='['){quote=']';q++;} else if (*q=='"'){quote='"';q++;} else if (*q=='`'){quote='`';q++;}
    while (*q && k<cap-1){ if (quote){ if(*q==quote){q++;break;} out[k++]=*q++; } else { if(*q==' '||*q=='\t'||*q=='\n'||*q=='\r'||*q=='('||*q==';'||*q==','||*q=='\0') break; out[k++]=*q++; } }
    out[k]=0; *p=q;
}
static int sec_kw(const char *a, const char *b){ return !jet_strcasecmp8(a,b); }
/* check a Jet SQL statement (or a bare table name) against the user's permissions; raise + return the error, or 0 */
/* Phase 53 part 2: Jet 3.5 denies reading the system tables of replication (MSysACEs of the replica): 3112 (VB6 oracle
 * DEV-53 p5) */
static int sec_rep3_noread(ddb *d, const char *sql, const char *src){
    if (!d || d->version != 30 || !d->db || !sql) return 0;
    const char *p = sql; char verb[32], tab[160] = ""; sec_tok(&p, verb, sizeof verb);
    if (sec_kw(verb,"SELECT")) {               /* (the word FROM, wherever it is: SELECT COUNT(*) AS C FROM [X]) */
        for (const char *f = p; *f; f++) {
            if (strncasecmp(f, "FROM", 4) || (f > sql && (isalnum((unsigned char)f[-1]) || f[-1] == '_')) || isalnum((unsigned char)f[4]) || f[4] == '_') continue;
            const char *q = f + 4; sec_tok(&q, tab, sizeof tab); break;
        }
    } else snprintf(tab, sizeof tab, "%s", verb);
    static const char *const R[] = { "MSysRepInfo", "MSysReplicas", "MSysGenHistory", "MSysOthersHistory", "MSysExchangeLog",
        "MSysSchChange", "MSysSchedule", "MSysTableGuids", "MSysTombstone", "MSysTranspAddress", "MSysErrors", "MSysRepLock",
        "MSysSideTables", 0 };
    int k = -1;
    for (int i = 0; R[i] && k < 0; i++) if (!jet_strcasecmp8(tab, R[i])) k = i;
    if (k < 0) return 0;
    sqlite3_stmt *st = 0;
    int on = 0;
    if (sqlite3_prepare_v2(d->db, "SELECT 1 FROM main.sqlite_master WHERE type = 'table' AND name = 'MSysReplicas'", -1, &st, 0) == SQLITE_OK)
        on = sqlite3_step(st) == SQLITE_ROW;
    sqlite3_finalize(st);
    if (!on) return 0;
    dao_raise(3112, src, "Record(s) cannot be read; no read permission on '%s'.", R[k]);
    return 3112;
}
int sec_db_check_sql(ddb *d, const char *sql, const char *src){
    if (sec_rep3_noread(d, sql, src)) return 3112;
    secdb *s = d->sec; if (!s) return 0; secdb_load(s); if (!s->secured) return 0;
    if (!sql) return 0;
    const char *p = sql; char verb[32]; sec_tok(&p, verb, sizeof verb);
    char tab[160] = ""; int need = 0;
    if (sec_kw(verb,"SELECT") || sec_kw(verb,"TRANSFORM")) {
        const char *f = p; char w[160];
        while (*f) { sec_tok(&f, w, sizeof w); if (!*w) break; if (sec_kw(w,"FROM")) { sec_tok(&f, tab, sizeof tab); break; } }
        need = dbSecRetrieveData;
    } else if (sec_kw(verb,"INSERT")) {
        char w[160]; sec_tok(&p, w, sizeof w);              /* INTO */
        sec_tok(&p, tab, sizeof tab); need = dbSecInsertData;
    } else if (sec_kw(verb,"UPDATE")) {
        sec_tok(&p, tab, sizeof tab); need = dbSecReplaceData;
    } else if (sec_kw(verb,"DELETE")) {
        const char *f = p; char w[160];
        while (*f) { sec_tok(&f, w, sizeof w); if (!*w) break; if (sec_kw(w,"FROM")) { sec_tok(&f, tab, sizeof tab); break; } }
        need = dbSecDeleteData;
    } else if (sec_kw(verb,"DROP") || sec_kw(verb,"ALTER")) {
        char w[160]; sec_tok(&p, w, sizeof w);              /* TABLE / INDEX */
        sec_tok(&p, tab, sizeof tab); need = 0x80000;        /* administer: B with only read gets 3033 */
    } else if (sec_kw(verb,"CREATE")) {
        return 0;                                            /* creating a new object is allowed (Users have Create) */
    } else {
        snprintf(tab, sizeof tab, "%s", verb); need = dbSecRetrieveData;   /* a bare table name (OpenRecordset "T1") */
    }
    if (!*tab || !need) return 0;
    return sec_db_perm_check(d, tab, need, src);
}

/* ---- Container / Document members ---- */
static ddb *doc_db(ddoc *d){ return d->db ? DB(d->db) : 0; }
static uint32_t doc_oid(ddoc *d, secdb **sp){
    ddb *db = doc_db(d); if (!db || !db->sec) return 0; secdb *s = db->sec; secdb_load(s); *sp = s;
    secobj *o = secdb_obj_name(s, d->cont, d->name); return o ? (o->id & 0xFFFFFF) : 0;
}
static vbvar document_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found){
    ddoc *d = (ddoc*)vb_oid(o); *found = 1; dao_src = "DAO.Document";
    int set = kind == VBM_LET || kind == VBM_SET;
    if (!strcmp(name,"name")||!strcmp(name,"")) return dao_vstr(d->name);
    if (!strcmp(name,"container")) return dao_vstr(d->cont);
    if (!strcmp(name,"username")) { if (set) { free(d->username); d->username = dao_strdup_v(argv[argc-1]); doc_user_set(doc_db(d), d->cont, d->name, d->username); return vb_v_empty(); } return dao_vstr(d->username); }
    secdb *s=0; uint32_t oid = doc_oid(d, &s);
    if (!strcmp(name,"owner")) {
        if (set) {
            if (s) secdb_set_owner(s, oid, dao_str(argv[argc-1]));
            return vb_v_empty();
        }
        if (s) for (int i=0;i<s->no;i++) if ((s->o[i].id&0xFFFFFF)==oid) { secacct *a = sec_by_sid_db(s, s->o[i].owner, s->o[i].ownerlen); return dao_vstr(a?a->name:"admin"); }
        return dao_vstr("admin");
    }
    if (!strcmp(name,"permissions")) {
        if (set) { if (s) secdb_set_perm(s, oid, d->username, (uint32_t)vb_v2l(argv[argc-1])); return vb_v_empty(); }
        return vb_v_l((long)(s ? secdb_perm(s, oid, d->username, 0) : 0xFFFFF));
    }
    if (!strcmp(name,"allpermissions")) return vb_v_l((long)(s ? secdb_eff(s, oid, d->username) : 0xFFFFF));
    if (!strcmp(name,"properties")) return props_get(o, kind, argc, argv);
    *found = 0; return vb_v_empty();
}
static vbvar container_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found){
    dcont *c = (dcont*)vb_oid(o); *found = 1; dao_src = "DAO.Container";
    if (!strcmp(name,"name")||!strcmp(name,"")) return dao_vstr(c->name);
    if (!strcmp(name,"documents")) { dcoll *dc = sec_coll(C_DOCUMENTS, o); dc->extra = 0; if (argc==0) return dao_retobj((vbobj)dc); int f2; vbvar v = coll_member((vbobj)dc,"item",kind,argc,argv,&f2); vb_orelease((vbobj)dc); return v; }
    ddb *db = c->db ? DB(c->db) : 0;
    int set = kind == VBM_LET || kind == VBM_SET;
    if (!strcmp(name,"username")) {
        if (set) { char *u = dao_strdup_v(argv[argc-1]); doc_user_set(db, c->name, "", u); free(u); return vb_v_empty(); }
        return dao_vstr(doc_user_get(db, c->name, ""));
    }
    secdb *s = db ? db->sec : 0; secobj *co = 0;
    if (s) { secdb_load(s); co = secdb_container(s, c->name); }
    uint32_t oid = co ? (co->id & 0xFFFFFF) : 0;
    const char *who = doc_user_get(db, c->name, "");
    if (!strcmp(name,"permissions")) {
        if (set) { if (s && co) secdb_set_perm(s, oid, who, (uint32_t)vb_v2l(argv[argc-1])); return vb_v_empty(); }
        return vb_v_l((long)(s && co ? secdb_perm(s, oid, who, 0) : 0xFFFFF));
    }
    if (!strcmp(name,"allpermissions")) return vb_v_l((long)(s && co ? secdb_eff(s, oid, who) : 0xFFFFF));
    if (!strcmp(name,"owner")) {
        if (s && co) { secacct *a = sec_by_sid_db(s, co->owner, co->ownerlen); if (a) return dao_vstr(a->name); }
        return dao_vstr("Engine");
    }
    if (!strcmp(name,"properties")) return props_get(o, kind, argc, argv);
    *found = 0; return vb_v_empty();
}

int sec_db_open_check(ddb *d, const char *path){
    if (!d->sec) return 0;
    secdb *s = d->sec; secdb_load(s);
    if (!s->secured) return 0;
    secobj *md = secdb_obj_name(s, "Databases", "MSysDb");
    if (md && (secdb_eff(s, md->id & 0xFFFFFF, sec_curuser(d)) & dbSecDBOpen) == 0) {
        dao_raise(3033, "DAO.Workspace", "You do not have the necessary permissions to use the '%s' object.  Have your system administrator or the person who created this object establish the appropriate permissions for you.", path);
        return 3033;
    }
    return 0;
}

/* ================================================================ for ADOX (adox.inc, in ado.c): Catalog.Users / Groups */
/* a workgroup file is in use (Jet OLEDB:System database or DBEngine.SystemDB): Users and Groups are there */
int secx_available(void){ secwg *w = sec_wg(); return !w->synth || (w->path && *w->path); }
static int secx_cmp(const void *a, const void *b){ return jet_strcasecmp8(*(char *const *)a, *(char *const *)b); }
/* the names of the users (group 0) or groups (1), sorted as ADOX lists them; *out freed by the caller (each, then it) */
/* ADOX reads the accounts when a Catalog first lists them: those by name, the ones appended since at the end
 * (DEV-39 t39); mark: secx_mark() at that time */
int secx_mark(void){ return sec_wg()->aseq; }
int secx_names(int group, int mark, char ***out){
    secwg *w = sec_wg(); int n = 0, k; char **v = malloc(sizeof(char *) * (size_t)(w->na + 1));
    for (int i = 0; i < w->na; i++) if (w->a[i].group == group && w->a[i].seq <= mark) v[n++] = strdup(w->a[i].name);
    qsort(v, (size_t)n, sizeof *v, secx_cmp);
    k = n;
    for (int i = 0; i < w->na; i++) if (w->a[i].group == group && w->a[i].seq > mark) v[n++] = strdup(w->a[i].name);
    (void)k;
    *out = v; return n;
}
/* the users of a group (of_group 1) or the groups of a user (0), in the order of MSysGroups */
int secx_members(const char *name, int of_group, char ***out){
    secwg *w = sec_wg(); int n = 0; char **v = malloc(sizeof(char *) * (size_t)(w->nm + 1));
    secacct *a = sec_by_name(w, name, of_group);
    secmem **ms = malloc(sizeof(secmem *) * (size_t)(w->nm + 1)); int k = 0;
    if (a) for (int m = 0; m < w->nm; m++) {
        int hit = of_group ? (w->m[m].gl == a->sidlen && !memcmp(w->m[m].g, a->sid, (size_t)a->sidlen))
                           : (w->m[m].ul == a->sidlen && !memcmp(w->m[m].u, a->sid, (size_t)a->sidlen));
        if (hit) ms[k++] = &w->m[m];
    }
    for (int i = 1; i < k; i++) for (int j = i; j > 0 && ms[j-1]->phys > ms[j]->phys; j--) { secmem *t = ms[j]; ms[j] = ms[j-1]; ms[j-1] = t; }
    for (int i = 0; i < k; i++) {
        const char *nm = of_group ? sec_sid_name(w, ms[i]->u, ms[i]->ul) : sec_sid_name(w, ms[i]->g, ms[i]->gl);
        if (*nm) v[n++] = strdup(nm);
    }
    free(ms);
    *out = v; return n;
}
int secx_exists(const char *name, int group){ return sec_by_name(sec_wg(), name, group) != 0; }
/* Users.Append name, password / Groups.Append name: Jet makes the PID itself (10 characters, DEV-39 t39) */
int secx_add(const char *name, const char *pwd, int group){
    static const char AL[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    static unsigned seed;
    if (!seed) seed = (unsigned)time(0) ^ (unsigned)(uintptr_t)&seed;
    char pid[11];
    for (int i = 0; i < 10; i++) { seed = seed * 1103515245u + 12345u; pid[i] = AL[(seed >> 16) % 62]; }
    pid[10] = 0;
    return group ? sec_group_append(name, pid) : sec_user_append(name, pid, pwd);
}
int secx_delete(const char *name, int group){ return sec_acct_delete(name, group); }
int secx_member(const char *user, const char *group){ return sec_member_append(user, group); }
int secx_password(const char *user, const char *oldpw, const char *newpw){ return sec_newpassword(user, oldpw, newpw); }

/* the rights of ADOX (RightsEnum) for the access mask of Jet, and back: measured with ADOX on Windows 7 (DEV-39 t39) -
 * a table / query, and the database (MSysDb) */
static const struct { uint32_t jet, adox; } X_TAB[] = {
    { 0x1, 0x4000 }, { 0x4, 0x400 }, { 0x8, 0x800 }, { 0x10, 0x80000000u }, { 0x20, 0x8000 }, { 0x40, 0x40000000 },
    { 0x80, 0x10000 }, { 0x10000, 0x100 }, { 0x20000, 0x20000 }, { 0x40000, 0x40000 }, { 0x80000, 0x80000 } };
static const struct { uint32_t jet, adox; } X_DB[] = {
    { 0x1, 0x4000 }, { 0x2, 0x80000000u }, { 0x4, 0x200 }, { 0x8, 0x800 }, { 0x20000, 0x20000 }, { 0x40000, 0x40000 },
    { 0x80000, 0x80000 } };
static uint32_t secx_to_adox(uint32_t m, int db){
    uint32_t r = 0;
    if (db) { for (size_t i = 0; i < sizeof X_DB / sizeof *X_DB; i++) if (m & X_DB[i].jet) r |= X_DB[i].adox; }
    else for (size_t i = 0; i < sizeof X_TAB / sizeof *X_TAB; i++) if (m & X_TAB[i].jet) r |= X_TAB[i].adox;
    return r;
}
static uint32_t secx_to_jet(uint32_t r, int db){
    uint32_t m = 0;
    if (r & 0x10000000) return db ? 0xF000F : 0xFFEFF;          /* adRightFull */
    if (db) { for (size_t i = 0; i < sizeof X_DB / sizeof *X_DB; i++) if (r & X_DB[i].adox) m |= X_DB[i].jet; }
    else {
        for (size_t i = 0; i < sizeof X_TAB / sizeof *X_TAB; i++) if (r & X_TAB[i].adox) m |= X_TAB[i].jet;
        if (m & 0x10) m |= 0x4;                                  /* reading the data reads the design (dbSecRetrieveData) */
    }
    return m;
}
/* the object of GetPermissions / SetPermissions: adPermObjTable 1, adPermObjView 5, adPermObjProcedure 4 (the Tables
 * container, a Null / empty name: the container itself), adPermObjDatabase 3 (MSysDb) */
static int secx_oid(secdb *s, const char *obj, int type, int *db, uint32_t *oid){
    *db = type == 3;
    secobj *o = 0;
    if (type == 3) o = secdb_obj_name(s, "Databases", "MSysDb");
    else if (!obj || !*obj) o = secdb_container(s, "Tables");
    else o = secdb_obj_name(s, "Tables", obj);
    *oid = o ? (o->id & 0xFFFFFF) : 0;          /* (MSysDb's, 0x10000000, is 0 here, as its ACEs') */
    return o != 0;
}
/* GetPermissions: the explicit rights of the account on the object (a container: its ACEs for new objects too) */
long secx_getperm(ddb *d, const char *obj, int type, const char *who, int *err){
    *err = 0;
    secdb *s = d ? d->sec : 0; if (!s) return 0; secdb_load(s);
    int db; uint32_t oid;
    if (!secx_oid(s, obj, type, &db, &oid)) { *err = 3011; return 0; }
    unsigned char sid[128]; int n = secdb_name_sid(s, who, sid);
    uint32_t m = 0;
    for (int i = 0; i < s->ne; i++) if (s->e[i].oid == oid && s->e[i].sidlen == n && !memcmp(s->e[i].sid, sid, (size_t)n)) m |= s->e[i].acm;
    return (long)(int32_t)secx_to_adox(m, db);
}
/* SetPermissions: adAccessGrant 1 (add), adAccessSet 2, adAccessDeny 3 (take away), adAccessRevoke 4 (none) */
int secx_setperm(ddb *d, const char *obj, int type, const char *who, int action, uint32_t rights){
    secdb *s = d ? d->sec : 0; if (!s) return 0; secdb_load(s);
    int db; uint32_t oid;
    if (!secx_oid(s, obj, type, &db, &oid)) return 3011;
    int ec = 0;
    long cur = secx_getperm(d, obj, type, who, &ec);
    uint32_t r = (uint32_t)cur;
    switch (action) {
    case 1: r |= rights; break;
    case 2: r = rights; break;
    case 3: r &= ~rights; break;
    default: r = 0; break;
    }
    secdb_set_perm(s, oid, who, secx_to_jet(r, db));
    return 0;
}

/* ================================================================ a new workgroup file (Phase 52) */
/* ADOX "Jet OLEDB:Create System Database": the file as Jet 4.0 makes it (jetnew.c jet_new_mdw: the accounts admin,
 * Admins, Users, Engine, Creator; admin in Admins and Users; the four queries; encrypted with a key of its own as
 * every workgroup file Jet makes). 0, or a Jet error: 3204 the file is there, 3044 no such folder (msg) */
extern jdb *jet_new_mdw(const unsigned char admin_pw[40]);
int sec_mdw_create(const char *path, const char *pwd, char *msg, int cap){
    char *np = native_path(path);
    struct stat st;
    if (!stat(np, &st)) { free(np); snprintf(msg, (size_t)cap, "Database already exists."); return 3204; }
    char *dir = strdup(np), *sl = strrchr(dir, '/');
#ifdef _WIN32
    char *bs = strrchr(dir, '\\'); if (!sl || (bs && bs > sl)) sl = bs;
#endif
    int ok = 1;
    if (sl && sl != dir) { *sl = 0; ok = !stat(dir, &st) && S_ISDIR(st.st_mode); }
    free(dir);
    if (!ok) {
        free(np);
        snprintf(msg, (size_t)cap, "'' is not a valid path.  Make sure that the path name is spelled correctly and that you are connected to the server on which the file resides.");
        return 3044;
    }
    unsigned char pw[40];
    sec_password("", 1, pw);
    jdb *db = jet_new_mdw(pw);
    /* Jet encrypts a workgroup file (page 0, 0x3E: the key of the pages; a new one for each file) */
    uint32_t key = (uint32_t)time(0) * 2654435761u ^ (uint32_t)(uintptr_t)db ^ (uint32_t)clock();
    if (!key) key = 0x6B39DAC7u;
    for (int i = 0; i < 4; i++) db->page0[0x3E + i] = (unsigned char)(key >> (8 * i));
    if (pwd && *pwd) jet_password_set(db->page0, 1, 1252, pwd);
    char err[256];
    int rc = jet_write(db, np, err, sizeof err);
    jet_free(db);
    free(np);
    if (rc) { snprintf(msg, (size_t)cap, "Could not create the file."); return 3051; }
    return 0;
}
