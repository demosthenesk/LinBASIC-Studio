/*
 * vbrt.h - libvbrt, the runtime of programs compiled by lbvc (LinBASIC Studio).
 *
 * The interface uses no system headers, so generated programs can also be
 * compiled by the bundled Tiny C Compiler.
 *
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION).
 */
#ifndef VBRT_H
#define VBRT_H

/* the program compiled by tcc on Windows links the runtime DLLs (vbrt.dll ...): their variables are
 * reached through the import table */
#if defined(_WIN32) && defined(VB_DLL_IMPORT)
#define VB_IMPORT __declspec(dllimport)
#else
#define VB_IMPORT
#endif

typedef signed char vb_i8;
typedef unsigned char vb_u8;
typedef short vb_i16;
typedef unsigned short vb_u16;
typedef int vb_i32;
typedef unsigned int vb_u32;
typedef long long vb_i64;
typedef unsigned long long vb_u64;
typedef vb_i16 vb_bool;            /* True = -1, False = 0 */
typedef vb_i64 vb_cy;              /* Currency: value * 10000 */
typedef double vb_date;            /* Date: days since 30 Dec 1899 */
typedef vb_u16 vb_wchar;           /* strings are UTF-16, like VB6 BSTRs */

/* ---- strings -----------------------------------------------------------
 * A vbs is a string value.  Temporaries live until vb_release(mark) at the end
 * of the statement that made them; variables own their buffer (flags & 1). */
typedef struct vbs { vb_wchar *p; vb_i32 len; vb_i32 flags; } vbs;
/* flags: 1 = the buffer is owned (a variable); VBS_ODD = an odd number of bytes (ChrB, LeftB, StrConv ...):
   the last byte is in the low byte of p[len], after the len whole characters (Len does not count it) */
#define VBS_ODD 2

vbs vb_slit(const vb_wchar *s, vb_i32 len);   /* view of a constant      */
vbs vb_stmp(vb_i32 len);                       /* new temporary            */
vb_i32 vb_mark(void);
void vb_release(vb_i32 mark);
void vb_sset(vbs *dst, vbs src);               /* variable = value         */
void vb_sfree(vbs *v);
vbs vb_scat(vbs a, vbs b);                     /* a & b                    */
vbs vb_scopy(vbs s);                           /* temporary copy           */
vb_i32 vb_scmp(vbs a, vbs b, vb_i32 text);     /* <0 0 >0; text = Option Compare Text */
vbs vb_sfromutf8(const char *s);
void vb_sfix_init(vbs *v, vb_i32 n);           /* Dim s As String * n */
void vb_sset_fix(vbs *dst, vbs src, vb_i32 n); /* assignment to a String * n: pad / cut */
char *vb_stoutf8(vbs s);                       /* temporary C string       */

/* ---- errors ------------------------------------------------------------ */
extern VB_IMPORT vb_i32 vb_errpend;                      /* error raised, not handled yet */
extern VB_IMPORT char *vb_stack_lim;                   /* below it: Out of stack space (28) */
extern VB_IMPORT vb_i32 vb_fpchecks;     /* 0: Remove Floating Point Error Checks (native code) */
extern VB_IMPORT vb_i32 vb_lasterr_keep; /* 1: P-code - Err.LastDllError keeps the error a Declare leaves alone;
                                            0: native code - each Declare call starts from 0 (VB-TESTS/DEV-LDE) */
extern VB_IMPORT void *vb_ec_home;            /* a COM server in a run of the IDE: its module (Edit and Continue, Phase 49) */
extern VB_IMPORT vb_i32 vb_dbg_server;         /* a COM server in a run of the IDE: its errors go to the program
                                                   that called it (Break on Unhandled Errors does not stop) */
extern VB_IMPORT vb_i32 vb_nonmodal_allowed;   /* App.NonModalAllowed: 0 in a COM server whose host is no VB program */
extern VB_IMPORT vb_i32 vb_app_in_dll;           /* App.Path of an ActiveX DLL: the folder of the DLL (comserver.c) */
extern VB_IMPORT vb_i32 vb_fpstore;      /* the pending error is a floating-point one: the result is stored */
void vb_fpraise(vb_i32 number);          /* error 6 / 11 of a floating-point operation (none without checks) */
void vb_raise(vb_i32 number);                  /* run-time error with the standard text */
void vb_raise_arg(vb_i32 number, const char *arg);   /* ... whose |1 is arg */
void vb_raise_full(vb_i32 number, vbs source, vbs description);
void vb_raise_full_keep(vb_i32 number, vbs source, vbs description);   /* (an empty Description stays empty) */
void vb_raise_srv(vb_i32 number, vbs source, vbs description, int keep);   /* a COM server of the runtime (MSXML): HelpContext 1000440 */
/* the HelpFile / HelpContext of the pending error (COM: those of the EXCEPINFO, or VB6's defaults) */
void vb_err_pending_help(vbs helpfile, vb_i32 has_helpfile, vb_i32 ctx);
vb_i32 vb_err_help_default(vb_i32 n);           /* Err.HelpContext VB6 gives error n: 1000000 + n up to 746, else 1000095 */
const char *vb_errtext_pub(int n);              /* the text VB6 gives error n raised by Err.Raise / a COM server */
void vb_err_raise(vb_i32 number, vbs source, vbs description, vb_i32 ctx, vb_i32 flags);   /* Err.Raise, Error */
void vb_err_raise_hf(vb_i32 number, vbs source, vbs description, vbs helpfile, vb_i32 ctx, vb_i32 flags);   /* with HelpFile (flag 8) */
vb_i32 vb_err_helpcontext(void);
void vb_err_set_helpcontext(vb_i32 n);
vbs vb_err_helpfile(void);
void vb_err_set_helpfile(vbs s);
void vb_err_take(vb_i32 erl);                  /* the pending error goes into Err */
void vb_err_leave_pending(void);               /* an error leaving a server for its client: it stays in Err (VB6) */
void vb_err_clear(void);
vb_i32 vb_err_number(void);
vbs vb_err_description(void);
vbs vb_err_source(void);
void vb_err_set_number(vb_i32 n);
void vb_err_set_description(vbs s);
void vb_err_set_source(vbs s);
vb_i32 vb_erl(void);
void vb_unhandled(void);                       /* report and stop the program */

/* ---- numbers ----------------------------------------------------------- */
vb_i16 vb_add_i(vb_i32 a, vb_i32 b);
vb_i16 vb_sub_i(vb_i32 a, vb_i32 b);
vb_i16 vb_mul_i(vb_i32 a, vb_i32 b);
vb_i32 vb_add_l(vb_i64 a, vb_i64 b);
vb_i32 vb_sub_l(vb_i64 a, vb_i64 b);
vb_i32 vb_mul_l(vb_i64 a, vb_i64 b);
vb_u8 vb_add_b(vb_i32 a, vb_i32 b);
vb_u8 vb_sub_b(vb_i32 a, vb_i32 b);
vb_u8 vb_mul_b(vb_i32 a, vb_i32 b);
vb_cy vb_add_c(vb_cy a, vb_cy b);
vb_cy vb_sub_c(vb_cy a, vb_cy b);
vb_cy vb_mul_c(vb_cy a, vb_cy b);
double vb_div(double a, double b);
float vb_div_f(float a, float b);
vb_i32 vb_idiv(vb_i32 a, vb_i32 b);            /* \ after rounding the operands */
vb_i32 vb_mod(vb_i32 a, vb_i32 b);
double vb_pow(double a, double b);
double vb_chkd(double v);                      /* overflow check of a Double result */
/* Single and Double expressions: VB6 computes them on the x87 FPU in extended precision and rounds a value when
   it stores, passes or compares it (Allow Unrounded Floating Point Operations: not when it compares). vb_ld is
   that precision: 80 bits with gcc and mingw, a double with tcc (Windows and Linux). These take ONE vb_ld
   argument: the Tiny C Compiler passes more than one of them wrong. Errors: 6 for an invalid operation or an
   overflow, 11 for a division by zero; VB6 stores the result (Inf, NaN), then raises (vb_fpstore).
   tcc of Linux (the AppImage) has an 80-bit long double, but loses one that is held on the x87 stack across a
   call: (a * b) - (c * d) gave 0 (vb_fx(t - vb_fx(c * d))). So tcc gets a double everywhere. */
#if defined(__TINYC__)
typedef double vb_ld;
#else
typedef long double vb_ld;
#endif
static inline vb_ld vb_fx(vb_ld v) { if (v != v || (v - v) != (v - v)) vb_fpraise(6); return v; }
static inline vb_ld vb_fxd(vb_ld v) { if (v != v) vb_fpraise(6); else if ((v - v) != (v - v)) vb_fpraise(11); return v; }
static inline double vb_rd(vb_ld v) {
    double r = (double)v;
    if (r == r && (r - r) != (r - r) && !((v - v) != (v - v))) vb_fpraise(6);   /* finite, too big for a Double */
    return r;
}
static inline float vb_rf(vb_ld v) {
    float r = (float)v;
    if (r == r && (r - r) != (r - r) && !((v - v) != (v - v))) vb_fpraise(6);
    return r;
}
float vb_chkf(double v);

double vb_round_even(double v);                /* banker's rounding */
vb_i16 vb_cint(double v);
vb_i32 vb_clng(double v);
vb_u8 vb_cbyte(double v);
vb_cy vb_ccur(double v);
float vb_csng(double v);
double vb_cy2d(vb_cy c);
vb_bool vb_cbool(double v);
double vb_fix(double v);
vb_i16 vb_abs_i(vb_i32 v);
vb_i32 vb_abs_l(vb_i64 v);
/* Remove Integer Overflow Checks (native code of VB6): two's complement, no error 6 */
static inline vb_i16 vb_abs_iw(vb_i32 v) { return (vb_i16)(v < 0 ? -v : v); }
/* the 32 bits of a ByVal Single a caller of Windows pushed for an AddressOf procedure (cgen x_addressof) */
static inline float vb_bits2f(vb_i32 v) { union { vb_i32 i; float f; } u; u.i = v; return u.f; }
static inline vb_i32 vb_abs_lw(vb_i64 v) { return (vb_i32)(vb_u32)(v < 0 ? -v : v); }
/* Byte + Byte into an Integer in native Fast code without On Error: no check either (VB6) */
static inline vb_u8 vb_add_bw(vb_i32 a, vb_i32 b) { return (vb_u8)(a + b); }
static inline vb_u8 vb_sub_bw(vb_i32 a, vb_i32 b) { return (vb_u8)(a - b); }
static inline vb_u8 vb_mul_bw(vb_i32 a, vb_i32 b) { return (vb_u8)(a * b); }
#ifndef __cplusplus
double fabs(double);
#endif
double vb_round(double v, vb_i32 digits);
double vb_int(double v);

vbs vb_cstr_i(vb_i32 v);
vbs vb_cstr_f(float v);
vbs vb_cstr_d(double v);
vbs vb_cstr_c(vb_cy v);
vbs vb_cstr_b(vb_bool v);
vbs vb_cstr_date(vb_date v);
vb_date vb_s2date(vbs s);
vbs vb_str_i(vb_i32 v);                        /* Str(): leading space */
vbs vb_str_f(float v);
vbs vb_str_d(double v);
vbs vb_str_c(vb_cy v);
double vb_val(vbs s);
double vb_s2d(vbs s);                          /* CDbl(string): error 13 if not a number */
vb_bool vb_s2bool(vbs s);

/* ---- objects -----------------------------------------------------------
 * An object starts with a vbobjh header; the fields of the class follow it.
 * Objects are reference counted like COM objects: Class_Terminate runs when the
 * last reference goes. Object expressions are borrowed references that live until
 * the end of the statement (like string temporaries); variables own a reference. */
typedef struct vb_class vb_class;
typedef struct vb_sink vb_sink;
/* A reference can also point to an interface "view" of an object (Implements): a view has
 * cls = the interface class and main = the object; VB6 keeps that identity, so late binding
 * through Object/Variant sees only the interface members (REA: t_events). */
typedef struct vbobjh {
    const vb_class *cls; vb_i32 refs; vb_i32 state; vb_sink *sinks;
    struct vbobjh *main;               /* view: the object itself; 0 for an object */
    struct vbobjh *views;              /* object: its views; view: the next view */
    void *ext;                         /* runtime data (forms, controls) */
} vbobjh;
typedef vbobjh *vbobj;
typedef void (*vb_fn)(void);           /* any procedure (tables of event handlers) */
struct vb_sink { vbobj listener; vbobj *field; const vb_fn *handlers; vb_sink *next; };   /* a WithEvents variable */

/* ---- Variant ----------------------------------------------------------- */
#ifndef VB_WINDOWS_VT                  /* com.c includes the headers of Windows first: the same values (VARENUM) */
enum { VT_EMPTY = 0, VT_NULL = 1, VT_I2 = 2, VT_I4 = 3, VT_R4 = 4, VT_R8 = 5, VT_CY = 6,
       VT_DATE = 7, VT_BSTR = 8, VT_DISPATCH = 9, VT_ERROR = 10, VT_BOOL = 11, VT_VARIANT = 12, VT_DECIMAL = 14, VT_UI1 = 17,
       VT_I8 = 20, VT_RECORD = 36, VT_ARRAY = 0x2000 };
#endif
struct vbrec;                          /* VT_RECORD: a Type in a Variant (u.rec, its own copy) */
struct vbarr;
/* vt = VT_ARRAY | element type: the Variant owns a copy of an array (u.a) */
typedef struct vbvar {
    vb_u16 vt; vb_u16 pad;             /* VT_DECIMAL: pad = scale | 0x8000 when negative */
    union { vb_i16 i; vb_i32 l; float f; double d; vb_cy cy; vb_i64 ll; vb_u8 b; vbs s; vbobj o; struct vbarr *a; struct vbrec *rec;
            struct { vb_u32 hi, lo, mid; } dec; } u;   /* (12 bytes: the size of the union does not change) */
} vbvar;
/* the types of a VARIANT / PROPVARIANT VB6 cannot use but keeps in a Variant as they are (8 bytes in u.ll), to give
   them back to a DLL (IPropertyEnumType's GetValue: VT_LPWSTR, then PropVariantToVariant): VT_I1, VT_UI2, VT_UI4,
   VT_UI8, VT_INT, VT_UINT, VT_LPSTR, VT_LPWSTR, VT_FILETIME, VT_CLSID; using one is 458 */
static inline int vb_vt_raw(unsigned vt)
{
    return vt == 16 || vt == 18 || vt == 19 || vt == 21 || vt == 22 || vt == 23 || vt == 30 || vt == 31 || vt == 64 || vt == 72;
}

/* ---- LongLong (VBA 7; Phase 20.14): 8 bytes, VarType 20 (VT_I8), suffix ^, CLngLng; LongPtr is a Long here */
vbvar vb_v_ll(vb_i64 x);
vb_i64 vb_v2ll(vbvar v);
vb_i64 vb_cll(double v);                       /* CLngLng of a number: rounded half to even, error 6 outside */
vb_i64 vb_cy2ll(vb_cy c);
vb_cy vb_ll2cy(vb_i64 x);
vb_i64 vb_s2ll(vbs s);                         /* CLngLng("...") with all 19 digits */
vb_i64 vb_add_ll(vb_i64 a, vb_i64 b);
vb_i64 vb_sub_ll(vb_i64 a, vb_i64 b);
vb_i64 vb_mul_ll(vb_i64 a, vb_i64 b);
vb_i64 vb_idiv_ll(vb_i64 a, vb_i64 b);
vb_i64 vb_mod_ll(vb_i64 a, vb_i64 b);
vb_i64 vb_abs_ll(vb_i64 v);
static inline vb_i64 vb_abs_llw(vb_i64 v) { return (vb_i64)(v < 0 ? 0ull - (vb_u64)v : (vb_u64)v); }
vbs vb_cstr_ll(vb_i64 v);
vbs vb_str_ll(vb_i64 v);
vbs vb_hex_v(vbvar v);                         /* Hex$ / Oct$ of a Variant: the size of its subtype */
vbs vb_oct_v(vbvar v);

/* ---- Decimal (decimal.c): a Variant only, as in VB6 --------------------- */
vbvar vb_cdec(vbvar v);                          /* CDec */
vbvar vb_dec_from_i64(vb_i64 x);
vbvar vb_dec_from_cy(vb_cy c);
vbvar vb_dec_from_double(double d, int digits);  /* 15 digits (Double), 7 (Single) */
vbvar vb_dec_from_str(vbs s);
vbvar vb_dec_from_ascii(const char *s);           /* "123.45" (a database): Empty if it does not fit */
double vb_dec2d(vbvar v);
vb_i64 vb_dec2i64(vbvar v, vb_i64 lo, vb_i64 hi); /* rounded half to even; error 6 outside lo..hi */
vb_cy vb_dec2cy(vbvar v);
vbs vb_dec2s(vbvar v);                           /* CStr */
void vb_dec_text(vbvar v, int locale, char *out);
vbvar vb_dec_add(vbvar a, vbvar b);
vbvar vb_dec_sub(vbvar a, vbvar b);
vbvar vb_dec_mul(vbvar a, vbvar b);
vbvar vb_dec_div(vbvar a, vbvar b);
int vb_dec_cmp(vbvar a, vbvar b);
vbvar vb_dec_neg(vbvar v);
vbvar vb_dec_abs(vbvar v);
int vb_dec_sgn(vbvar v);
vbvar vb_dec_int(vbvar v, int fix);
vbvar vb_dec_round(vbvar v, vb_i32 n);
void vb_dec_bytes(vbvar v, unsigned char *out);
vbvar vb_dec_from_bytes(const unsigned char *in);
vbvar vb_v_intfix(vbvar v, vb_i32 kind);         /* Int (0), Fix (1), Abs (2) of a Variant */
vb_i16 vb_v_sgn(vbvar v);
vbvar vb_v_round(vbvar v, vb_i32 n);
vbs vb_str_v(vbvar v);                           /* Str$ of a Variant */

/* late binding: every class has a table of its public members */
typedef vbvar (*vb_thunk)(vbobj self, vb_i32 argc, vbvar *argv);
enum { VBM_METHOD = 1, VBM_GET = 2, VBM_LET = 4, VBM_SET = 8 };
typedef struct vb_member { const char *name; vb_i32 kind; vb_thunk fn;   /* name: lower case, UTF-8 */
    /* (members of a class of the program, for TLI's MemberInfo - tli.c; 0 elsewhere) the name as written, the number
       of parameters, the Optional / ParamArray ones among them, the VarType of the value (24: none) */
    const char *pname; vb_i32 nparams, nopt, rvt;
    const char *pnames; /* the names of its parameters, lower case, separated by commas (named arguments) */ } vb_member;
/* a Persistable class (Phase 24): its CLSID (the bytes of PropertyBag.Contents) and its Class_InitProperties,
   Class_ReadProperties(PropBag), Class_WriteProperties(PropBag) (thunks, 0 if it has none) */
typedef struct vb_persist { unsigned char clsid[16]; vb_thunk initp, readp, writep; } vb_persist;
struct vb_class {
    const char *name;                  /* TypeName */
    vb_i32 size;
    void (*init)(vbobj);               /* field set-up + Class_Initialize */
    void (*term)(vbobj);               /* Class_Terminate */
    void (*clear)(vbobj);              /* frees the fields */
    const vb_member *members; vb_i32 nmembers;
    const char *defmember;             /* default member (lower case) or 0 */
    vb_i32 (*each_count)(vbobj);       /* For Each support (Collection) */
    vbvar (*each_item)(vbobj, vb_i32);
    const vb_class *const *ifaces;     /* Implements: 0-terminated list, or 0 */
    /* members the runtime provides (forms and controls); *found = 0 if there is none */
    vbvar (*fallback)(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
    const void *form;                  /* a form: its vbf_formdef */
    const char *enummember;            /* NewEnum of a class (VB_UserMemId = -4), lower case, or 0 */
    const char *progid;                /* an exposed class: "project.class", lower case; the same
                                          interface compiled into two units is one class */
    const struct vb_comvt *const *comvts;   /* Implements of interfaces of type libraries: their vtables
                                               (0-terminated; com.c gives them to COM, Phase 15.3) */
    const vb_persist *persist;         /* a Persistable class, or 0 */
};
vbobj vb_onew(const vb_class *c);              /* New c: a temporary reference (+ Class_InitProperties) */
vbobj vb_onew_bare(const vb_class *c);         /* the object ReadProperty makes: no Class_InitProperties */
void vb_persist_register(const vb_class *c);   /* a Persistable class of the program (cgen) */
const vb_class *vb_persist_find(const unsigned char *clsid);   /* the class of a CLSID, or 0 */
void vb_persist_init(vbobj o);   /* its Class_InitProperties now (Phase 67 part 2: COM, IPersistStreamInit) */
void vb_persist_defer(const char *cls);   /* the next new object of that class: no Class_InitProperties (comserver.c) */
void vb_com_persist_pending(vbobj o);   /* com.c: Class_InitProperties on its first call from COM */
/* (Phase 67 part 2) the property stream of an object of a Persistable class - the forms runtime's (propstream.inc)
   sets them: its stream with its CLSID first / Class_ReadProperties of an object from a stream (IPersistStream, com.c) */
extern VB_IMPORT int (*vb_ps_save_hook)(vbobj o, unsigned char **bytes, int *n);
extern VB_IMPORT int (*vb_ps_into_hook)(vbobj o, const unsigned char *bytes, int n);
void vb_class_private(const vb_class *c);       /* a private class of the program (cgen): its objects stay inside */
int vb_obj_private(vbobj o);                    /* an object of such a class: COM may not have it elsewhere */
void vb_oaddref(vbobj o);
void vb_orelease(vbobj o);
void vb_oset(vbobj *dst, vbobj src);           /* Set dst = src */
void vb_ofree(vbobj *v);                       /* release an object variable */
extern VB_IMPORT void (*vb_ogone_hook)(vbobj o);   /* an object's memory goes (com.c: its pinned CCW) */
vbobj vb_otmp(vbobj o);                        /* an owned reference becomes a statement temporary */
vbobj vb_oauto(vbobj *v, const vb_class *c);   /* Dim v As New c: create on first use */
vbobj vb_ocast(vbobj o, const vb_class *c);
vbobj vb_ocast_lib(vbobj o, const vb_class *c);  /* ... a class of the runtime's libraries (ADODB ...): an object of COM too */
extern VB_IMPORT vbobj (*vb_obj_inner)(vbobj o);          /* the object behind a control (a user control) */    /* error 13 unless Nothing or a c */
void *vb_ofields(vbobj o, void *dummy);        /* error 91 if Nothing (returns dummy then) */
vb_bool vb_typeof(vbobj o, const vb_class *c); /* TypeOf o Is c (c = 0: Object) */
vbs vb_otypename(vbobj o);
extern VB_IMPORT const char *(*vb_otypename_hook)(vbobj o);   /* 0, or a name of the object's own */
vbvar vb_late(vbvar target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv);  /* name "" = default member */
vbvar vb_late_o(vbobj target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv);
/* (Phase 65 part 2) the same with the arguments that are variables of the program (bit i: refs ByRef, vars a Variant) */
vbvar vb_late_or(vb_u32 refs, vb_u32 vars, vbobj target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv);
vbvar vb_late_r(vb_u32 refs, vb_u32 vars, vbvar target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv);
/* (Phase 65 part 3) a late-bound call of the program: refs / vars as above, xrefs / xvars every argument that is a
   variable (array elements and object variables too), ptrs their addresses (or 0): a member of a class of the program
   takes a variable of its own type by reference, as VB6 (vb_lateref_take in its entry point) */
vbvar vb_late_ox(vb_u32 refs, vb_u32 vars, vb_u32 xrefs, vb_u32 xvars, void *const *ptrs, vbobj target, const char *name,
                 vb_i32 kind, vb_i32 argc, vbvar *argv);
vbvar vb_late_rx(vb_u32 refs, vb_u32 vars, vb_u32 xrefs, vb_u32 xvars, void *const *ptrs, vbvar target, const char *name,
                 vb_i32 kind, vb_i32 argc, vbvar *argv);
/* the entry point of a member: was argv given by a late-bound call (or a client of COM / the Automation Manager)?
   1 and the masks / addresses then (once) */
int vb_lateref_take(vbvar *argv, vb_u32 *refs, vb_u32 *vars, void *const **ptrs);
void vb_lateref_set(vbvar *argv, vb_u32 refs, vb_u32 vars, void *const *ptrs);
vb_i32 vb_lateref_vt(vbvar v, vb_i32 vt);   /* a value for a parameter of type vt (late binding): 0 ok, else the error */
vbvar vb_lateref_fail(vb_i32 n);           /* an argument the entry point cannot take: error n (0: the pending one) */
extern VB_IMPORT vb_i32 vb_lateref_failed; /* ... its number, for the COM / Automation Manager server (then 0 again) */
extern VB_IMPORT const char *vb_command_override;   /* Command$ of a hosted component (the Automation Manager) */
/* a member through a variable As Comp.Class ("comp.class"): an object of another class that implements it, its
   implementation ("class.member"), as VB6 calls through an interface; else as vb_late_o */
vbvar vb_late_as(vbobj target, const char *progid, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv);
int vb_probe_plugin_load(const char *progid);  /* Linux: the plug-in of the project of "proj.class", if not loaded (1) */
/* late binding with named arguments (x.PrintOut Copies:=2): the last nnamed of argv are named (names); an object of
   COM gets them by their DISPIDs (IDispatch), as VB6 */
vbvar vb_late_on(vbobj target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nnamed, const char *const *names);
vbvar vb_late_n(vbvar target, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nnamed, const char *const *names);
vbvar vb_com_named(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, vb_i32 nnamed, const char *const *names);
vbvar vb_callbyname(vbobj target, vbs name, vb_i32 calltype, vb_i32 argc, vbvar *argv);   /* CallByName */
/* the name of a late-bound call as the compiler gives it: "name", or "\1Spelling\0name" when VB6 spells it otherwise
   (its spelling in the project, for IDispatch); returns the lower case, *orig the spelling (object.c) */
const char *vb_late_name(const char *name, const char **orig);
/* the members of the objects of this class fallback get the name as the program spells it (case-sensitive) */
void vb_late_keepcase(vbvar (*fb)(vbobj, const char *, vb_i32, vb_i32, vbvar *, int *));
void vb_com_set_cbn(int on);                   /* the next call of a COM object is one of CallByName (its errors) */
/* Err of a late-bound call as VB6 makes it (com.c; comerr.inc: kind VE_*) */
void vb_com_raise_disp(int kind, vb_i32 num, vbs src, vbs desc, vbs sys, vbs hfile, int has_hfile, vb_i32 ctx);
vbobj vb_v2obj(vbvar v);                       /* error 424 if v holds no object */
vbvar vb_v_obj(vbobj o);
vbvar vb_v_letval(vbvar v);                     /* v = w (Let): an object gives its default value */
vb_bool vb_typeof_name(vbobj o, const char *name);   /* TypeOf x Is TextBox / Control / Form */
vb_bool vb_isobject(vbvar v);
vb_bool vb_ismissing(vbvar v);
/* the Scripting runtime (scripting.c) and CreateObject */
extern VB_IMPORT const vb_class vb_cls_fso, vb_cls_drive, vb_cls_drives, vb_cls_folder, vb_cls_folders, vb_cls_file,
    vb_cls_files, vb_cls_textstream, vb_cls_dictionary;
/* MSXML (xml.c): DOMDocument and its nodes */
extern VB_IMPORT const vb_class vb_cls_xml_document, vb_cls_xml_document26, vb_cls_xml_document30, vb_cls_xml_document40,
    vb_cls_xml_document60, vb_cls_xml_ftdocument, vb_cls_xml_xmlhttp, vb_cls_xml_serverxmlhttp,   /* (xml.c, xmlhttp.c) */
    vb_cls_xml_ftdocument60, vb_cls_xml_template, vb_cls_xml_template60, vb_cls_xml_schemacache,
    vb_cls_xml_schemacache60,                                                       /* (xmlxslt.inc, xmlval.inc) */
    vb_cls_xml_saxreader, vb_cls_xml_mxwriter, vb_cls_xml_saxattributes;             /* (xmlsax.c) */
vb_bool vb_xml_typeof(vbobj o, const char *iface);   /* TypeOf o Is IXMLDOMElement ... (lower case) */
vb_bool vb_xml_typeof_iid(vbobj o, const char *iface, const char *iid);   /* the same with the IID (COM: QueryInterface) */
/* DAO (runtime/db, libvbdb.a: linked when the project references DAO) */
extern VB_IMPORT const vb_class vb_cls_dao_dbengine, vb_cls_dao_workspace, vb_cls_dao_database, vb_cls_dao_tabledef,
    vb_cls_dao_field, vb_cls_dao_index, vb_cls_dao_relation, vb_cls_dao_querydef, vb_cls_dao_parameter,
    vb_cls_dao_recordset, vb_cls_dao_error, vb_cls_dao_coll, vb_cls_dao_property,
    vb_cls_dao_user, vb_cls_dao_group, vb_cls_dao_container, vb_cls_dao_document;   /* (phase 39: daosec.inc) */
extern VB_IMPORT const vb_class vb_cls_ado_connection, vb_cls_ado_recordset, vb_cls_ado_fields, vb_cls_ado_field,
    vb_cls_ado_command, vb_cls_ado_parameters, vb_cls_ado_parameter, vb_cls_ado_errors, vb_cls_ado_error,
    vb_cls_ado_properties, vb_cls_ado_property, vb_cls_ado_stream;
extern VB_IMPORT const vb_class vb_cls_adox_catalog, vb_cls_adox_table, vb_cls_adox_column, vb_cls_adox_index,
    vb_cls_adox_key, vb_cls_adox_view, vb_cls_adox_procedure, vb_cls_adox_tables, vb_cls_adox_columns,
    vb_cls_adox_indexes, vb_cls_adox_keys, vb_cls_adox_views, vb_cls_adox_procedures, vb_cls_adox_group,
    vb_cls_adox_user;
extern VB_IMPORT const vb_class vb_cls_jro_replica, vb_cls_jro_jetengine, vb_cls_jro_filters, vb_cls_jro_filter;   /* JRO (Phase 53 part 2) */
extern VB_IMPORT const vb_class vb_cls_bindingcollection, vb_cls_binding;
/* RDO 2.0 (runtime/db/rdo.inc): the objects of MSRDO20.DLL; rdoEngine, the one engine of the program */
extern VB_IMPORT const vb_class vb_cls_rdo_engine, vb_cls_rdo_environment, vb_cls_rdo_connection, vb_cls_rdo_query,
    vb_cls_rdo_resultset, vb_cls_rdo_column, vb_cls_rdo_parameter, vb_cls_rdo_table, vb_cls_rdo_error, vb_cls_rdo_coll;
vbobj vb_rdo_engine(void);
/* RDS (runtime/db/rds.inc, Phase 41): RDS.DataControl, RDS.DataSpace, RDSServer.DataFactory */
extern VB_IMPORT const vb_class vb_cls_rds_datacontrol, vb_cls_rds_dataspace, vb_cls_rds_datafactory;
/* the Data Formatting Object Library (MSSTDFMT.DLL, stdfmt.c): StdDataFormat, StdDataValue, StdDataFormats, and
 * what a bound control does with its DataFormat: a value of the field into what it shows (the Format event) and
 * back (UnFormat: -1 when the text does not fit the format); vb_db_strto: a String into the type of an ADO
 * field with the regional settings (-1: it does not fit) */
extern VB_IMPORT const vb_class vb_cls_stddataformat, vb_cls_stddatavalue, vb_cls_stddataformats;
vbobj vb_dfmt_new(void);                                            /* a counted reference */
void vb_dfmt_load(vbobj f, vb_i32 type, vbs fmt, vb_i32 tfn, vbvar tv, vbvar fv, vbvar nv, vb_i32 day, vb_i32 week, vb_i32 lcid);
vb_bool vb_is_dfmt(vbobj o);
vb_i32 vb_dfmt_kind(vbobj o);                                        /* its Type; -1: none */
vbvar vb_dfmt_format(vbobj f, vbvar v, vbobj target);
vb_i32 vb_dfmt_unformat(vbobj f, vbvar v, vbobj target, vbvar *out);
vb_i32 vb_db_strto(vbvar v, vb_i32 adotype, vbvar *out);
vbobj vb_dao_dbengine(void);
/* the database runtime (libvbdb) as the other parts of the runtime see it, without linking it:
 * vb_db_init() of a program that uses a database fills these */
typedef struct vb_db_hooks {
    vbobj (*engine)(void);                                  /* DAO.DBEngine */
    /* the Data control is told before (what 1: Validate, *arg: 1 cancels) and after (what 2: Reposition)
     * its recordset moves; action: vbDataAction... */
    void (*rs_watch)(vbobj rs, void (*cb)(void *ctx, int what, int action, int *arg), void *ctx);   /* what 3: its rows
                                                               changed and it did not move (Delete) */
    vbobj (*createobject)(const char *progid);             /* "dao.dbengine.36" ... (lower case) */
    /* an ADO Recordset tells its listeners (the ADO Data control, bound controls, BindingCollection)
     * its events by name ("willmove" ...) and two of its own: "lb_save" before it saves or leaves the
     * current record (the bound values go into it), "lb_fill" when the current record is another or
     * its values changed (the bound controls show it); on = 0 stops */
    void (*ado_listen)(vbobj rs, void (*fn)(void *ctx, vbobj rs, const char *ev, int argc, vbvar *argv), void *ctx, int on);
    int (*is_ado_rs)(vbobj o);                             /* an ADO Recordset */
    /* PropertyChanged "Name" in a class (DataBindingBehavior): the BindingCollections that bind it */
    void (*prop_changed)(vbobj o, const char *name);
    /* the rows of an ADO Recordset for a grid or a list: rows (-1: closed), columns, the current row
     * (0-based; = rows while AddNew is on); a cell; a column; a move to a row by the user */
    int (*ado_shape)(vbobj rs, int *ncols, int *cur);
    vbvar (*ado_cell)(vbobj rs, int row, int col);
    const char *(*ado_colname)(vbobj rs, int col);
    int (*ado_coltype)(vbobj rs, int col);
    int (*ado_goto)(vbobj rs, int row);
    /* the rows of a DAO Recordset for the DBGrid, DBList and DBCombo (phase 7.6), as ado_shape ...: rows (the
     * records not deleted; -1: closed), columns, the current row (0-based; = rows while AddNew is on, -1 at
     * BOF / EOF); a cell (row -1: the record being added or edited); a column; the Bookmark of a row (Null:
     * none); the row of a Bookmark (-1: none) */
    int (*is_dao_rs)(vbobj o);
    int (*dao_shape)(vbobj rs, int *ncols, int *cur);
    vbvar (*dao_cell)(vbobj rs, int row, int col);
    const char *(*dao_colname)(vbobj rs, int col);
    int (*dao_coltype)(vbobj rs, int col);
    vbvar (*dao_bookmark)(vbobj rs, int row);
    int (*dao_bmrow)(vbobj rs, vbvar bm);
    /* the RemoteData control (phase 7.8): the ADO Recordset inside an rdoResultset (its rows: the bound controls
     * read and write them, and listen to it: "lb_validate", "lb_fill", "lb_reposition"), or 0 */
    vbobj (*rdo_inner)(vbobj rdors);
    /* the DataRepeater (phase 7.5): the Bookmark of a row of an ADO Recordset as ado_shape counts them (Null: none);
     * the row of a Bookmark (-1: none). An ADO Recordset also tells its listeners "lb_willchange" (argv[0]: the
     * column) before a field takes a new value */
    vbvar (*ado_bookmark)(vbobj rs, int row);
    int (*ado_bmrow)(vbobj rs, vbvar bm);
    /* a control is bound to the Recordset through a data source object (a class: Set Text1.DataSource = obj): the
     * first such binding fetches the row, and the Recordset tells MoveComplete (VB6 oracle DEV-9 df3-15) */
    void (*ado_consumer)(vbobj rs);
} vb_db_hooks;
extern VB_IMPORT vb_db_hooks vb_dbhooks;
void vb_prop_changed(vbobj o, vbs name);               /* PropertyChanged "Name" in a class */
void vb_db_init(void);
void vb_db_dao35(void);              /* the program references DAO 3.51: Jet 3.5 (phase 28) */
vbobj vb_createobject(vbs progid, vbvar server);
/* components (ActiveX DLL / EXE projects compiled into the program, component.c) */
typedef struct vb_progclass { const char *name; const vb_class *cls; vb_i32 flags; } vb_progclass;   /* name: lower case */
enum { VBC_CREATABLE = 1, VBC_GLOBAL = 2, VBC_SINGLE = 4, VBC_CONTROL = 8,    /* VBC_CONTROL: a user control of an .ocx */
       VBC_PAGE = 16, VBC_WINDOWLESS = 32,      /* a property page of an .ocx; a user control with Windowless = True */
       VBC_DOCUMENT = 64,                       /* a user document of an ActiveX Document DLL / EXE (Phase 56) */
       VBC_WEBCLASS = 2048,                     /* a WebClass of an IIS Application: IProcessWebClass (Phase 57) */
       VBC_DHTML = 4096,                        /* a page of a DHTML Application: IOleObject ... in IE (Phase 61) */
       VBC_MTSSHIFT = 8 };                      /* (Phase 40) bits 8-10: the transaction of a configured class of COM+
                                                   (1 NotSupported, 2 Supported, 3 Required, 4 RequiresNew), 0: none */
/* an ActiveX EXE with SingleUse classes: each of their objects has a copy of the server of its own (its
 * module variables, its Sub Main); the calls into an object run with the globals of its copy */
typedef struct vb_ctxdef {
    unsigned long (*size)(void);        /* the bytes of the globals */
    void (*swap)(void *buf);            /* the globals <-> buf */
    void (*init)(void);                 /* the initialisations of the globals (fixed arrays ...) */
    void (*main)(void);                 /* Sub Main of the server, or 0 */
    void *cur;                          /* the copy whose globals are in place; 0: the first copy */
    int depth;                          /* > 0: the server's own code runs (its New is no client's) */
    void *priv;                         /* the runtime's list of the copies */
} vb_ctxdef;
void *vb_ctx_begin(vbobj o, vb_ctxdef *d, int single);   /* Class_Initialize: the copy of a new object */
void *vb_ctx_enter(vbobj o, vb_ctxdef *d);              /* a call into o */
void vb_ctx_end(vb_ctxdef *d, void *prev);
void vb_ctx_start0(vb_ctxdef *d);                        /* ActiveX EXE started by the user: copy 0 */
void vb_component_start(const char *proj);              /* its Sub Main now (once) */
void vb_component_restart(const char *proj);            /* Phase 56b: unloaded - its Sub Main again before its next object */
int vb_comsrv_exe_main(int argc, char **argv, void (*standalone)(void));   /* comserver.c (Phase 21.6) */
void vb_register_component(const char *proj, const vb_progclass *classes, vb_i32 n, void (*init)(void));
vbobj vb_component_create(const char *lowprogid, int *found);
vbobj vb_oauto_comp(vbobj *v, const char *progid);      /* Dim x As New Proj.Class of a component */
int vb_component_has(const char *lowprogid);            /* a class of a component of the program */
/* MTS / COM+ (mts.c, Phase 40): the context of COM+ for the configured classes of an ActiveX DLL compiled into the
   program; the classes of the COM+ Services Type Library (cgen.OWN_COCLASSES) */
vbobj vb_mts_new(const vb_class *cls, int attr);
vbobj vb_mts_new2(const vb_class *cls, int attr, const char *lowprogid);   /* Phase 54: with its catalog entry */
vbobj vb_mts_getobjectcontext(void);
const vb_class *vb_component_cls(const char *lowprogid, int *attr);       /* a class of a component, or 0 */
/* Phase 54: the transactions of COM+ for the databases of the runtime - the resource managers (ADO / DAO connections,
   mts.c and runtime/db/dtx.inc) of the transaction of the code that runs, and its two-phase commit */
typedef struct vb_rm_ops {
    int (*prepare)(void *rm, char *err, int cap);  /* phase 1: 0 = ready to commit (its changes kept until the end) */
    void (*commit)(void *rm);                       /* phase 2 */
    void (*abort)(void *rm);
    const char *(*stage)(void *rm);                 /* the file phase 1 wrote (the coordinator's log names it), or 0 */
    int last;                                       /* 1: no phase 1 (an ODBC connection): committed before the others */
} vb_rm_ops;
void *vb_mts_tx_current(void);                          /* the transaction the code runs in (0: none) */
int vb_mts_tx_enlist(void *tx, const vb_rm_ops *ops, void *rm);
int vb_mts_tx_committed_stage(const char *stage);       /* recovery: the coordinator's log committed this file */
void vb_mts_tx_stage_done(const char *stage);           /* its file is in place: the log forgets it */
const vb_class *vb_mts_appserver_class(void);           /* AppServer: GetObjectContext, SafeRef (an appobject) */
const vb_class *vb_mts_secappobj_class(void);           /* GetSecurityCallContextAppObject */
const vb_class *vb_mts_txctx_class(void);               /* TransactionContext(Ex) */
const vb_class *vb_mts_spm_class(void);                 /* SharedPropertyGroupManager */
vbobj vb_own_appobject(const vb_class *cls);            /* the one object of an appobject of the runtime's own */
/* the COM server of an ActiveX DLL (Phase 21, comserver.c, Windows): the public classes and the type library the
   compiler describes (vb_comsrv_def); DllGetClassObject, DllRegisterServer ... */
typedef struct vb_comsrv_class {
    const char *name, *clsid, *iid, *evt_iid;   /* Class, its CLSID, the IIDs of _Class and __Class (or 0) */
    vb_i32 flags;                               /* VBC_CREATABLE, VBC_GLOBAL */
    const char *desc;
    const char *evt_old;                        /* Binary Compatibility: the earlier IIDs of __Class, ';' between, or 0 */
    const char *pages;                          /* a user control: the CLSIDs of its property pages, ';' between, or 0 */
    vb_i32 bmp;                                 /* a user control: its toolbox bitmap (the resource, 30000 ...) */
} vb_comsrv_class;
typedef struct vb_comsrv {
    const char *name, *lib_guid; vb_i32 major, minor; const char *desc;
    const vb_comsrv_class *classes; vb_i32 n;
    void (*reg)(void);                          /* the component's registration (lbvc_comp_<Project>) */
} vb_comsrv;
void vb_com_srv_fire(vbobj src, vb_i32 dispid, vb_i32 argc, vbvar *argv, vb_u32 byref);   /* RaiseEvent to clients */
/* an ActiveX control of an .ocx (Phase 21.7): ocxsrv.c (the OLE interfaces) <-> forms/ocxhost.inc (the user control) */
typedef struct vbf_ocx_cb {
    int (*ambient)(void *site, const char *name, vbvar *out);   /* Ambient.X from the container (1: *out is set) */
    int (*extender)(void *site, vbvar *out);                    /* Extender: the container's extended control */
    void (*changed)(void *site, const char *prop);              /* PropertyChanged */
    void (*size_req)(void *site, double w, double h);           /* UserControl.Width / Height / Size (twips) */
    void *(*container_hwnd)(void *site);
} vbf_ocx_cb;
/* a user document in a container of COM (Phase 56): udocsrv.c (Internet Explorer's IOleDocument ...) <-> forms/udoc.inc */
typedef struct vbf_udoc_cb {
    int (*navigate)(void *site, const char *target, const char *location);   /* Hyperlink.NavigateTo: 0, or an error */
    int (*go)(void *site, int dir);                                          /* GoBack (-1), GoForward (1) */
    int (*parent)(void *site, vbvar *out);                                   /* Parent: 1 when *out is set */
    int (*has_focus)(void *site);                /* the focus of Windows is in the document's window (1), not (0),
                                                    no change to see (-1) */
    int poll;                                    /* 1: the container is another process (an EXE): its focus watched */
    void (*close_root)(void *site);              /* Alt+F4 in the document: the container's own window closes */
} vbf_udoc_cb;
/* Phase 56b: the document's menus for its container (vbf_udoc_com_menus): kind 0 an item, 1 a menu with items (then
   its items, then kind 2), 3 a separator; group: 1 Left, 2 Middle, 3 Right (top-level menus) */
typedef void (*vbf_menu_add_fn)(void *ctx, int level, int kind, const char *text, int id, int enabled, int checked, int group);
typedef struct vbf_ppg_cb {                     /* a property page of an .ocx (ocxsrv.c <-> forms/ppghost.inc) */
    void (*status)(void *site, vb_i32 flags);   /* Changed = True: IPropertyPageSite::OnStatusChange */
} vbf_ppg_cb;
typedef int (*vbf_ocx_reader)(void *ctx, const char *name, vbvar *out);   /* ReadProperty: 1 when it has it */
typedef void (*vbf_ocx_writer)(void *ctx, const char *name, vbvar v);     /* WriteProperties: each property */
vbvar vb_com_from_variant(void *var);           /* com.c: a VARIANT as a value of the program (a temporary) */
int vb_com_to_variant(vbvar v, void *var);
vbvar vb_com_notimpl(vbobj o, vb_i32 argc, vbvar *argv);   /* a member of an interface the class does not have: 445 */
/* COM (com.c, Phase 15.2): a class of COM by its ProgID or "{CLSID}" (Windows; *found = 0 elsewhere or when not
   registered); vb_is_com: an object of COM inside the program */
vbobj vb_com_create(const char *progid, vbvar server, int *found);
vb_bool vb_is_com(vbobj o);
/* WithEvents x As Lib.Class of a type library: the end of its table of handlers (name 0, kind VBM_COMEV) carries the
   default source interface; vb_wev_set has the runtime connect to it (IConnectionPoint) while x has the object */
typedef struct vb_comev { const char *iid; vb_i32 n; const vb_i32 *ids; const char *const *names; } vb_comev;
#define VBM_COMEV 0x100
void vb_com_wev(vbobj o);                      /* the listeners of o changed: connect / disconnect its events */
const vb_class *vb_com_class(const char *clsid, const char *name);   /* Dim x As New Lib.Class */
vbobj vb_com_new(const char *clsid, const char *name);               /* New Lib.Class */
vbobj vb_getobject(vbs path, vb_bool has_path, vbs cls, vb_bool has_cls);   /* GetObject */
vb_bool vb_typeof_iid(vbobj o, const char *iid);   /* TypeOf x Is Lib.IFace / Lib.Class: QueryInterface (VB6) */
/* Linux: COM through lbcomhost.exe in Wine (comhost.c, 15.6). The requests of the host that come while the program
   does something else (its events, its calls of our objects): DoEvents, and the forms runtime watches the pipe */
void vb_comhost_poll(void);
#ifndef _WIN32
int vb_comhost_fd(void);                        /* the pipe of the host, -1: not running */
extern void (*vb_comhost_started_hook)(int fd); /* the host started: its pipe */
extern const vb_class *(*vb_com_class_hook)(const char *clsid);   /* (Linux) classes of COM the runtime has itself */
#endif
/* Implements Lib.IFace of a type library (Phase 15.3): the compiler makes a vtable whose functions have the signatures of
   the type library and call vb_comvt_call with the addresses of their arguments; the slots name the procedures
   (thunks) that implement each member. kinds: one letter for each parameter, upper case when it is passed by
   reference: i Integer, l Long, f Single, d Double, c Currency, t Date, s String (BSTR), o object, b Boolean,
   v Variant, y Byte, a array (SAFEARRAY*); ret: the letter of the [out, retval] parameter, 0 if none */
#if defined(_WIN32) && !defined(_WIN64)
#define VB_STDCALL __attribute__((__stdcall__))   /* (tcc has no __stdcall without the headers of Windows) */
#else
#define VB_STDCALL
#endif
typedef struct vb_VARIANT { vb_u16 vt, r1, r2, r3; union { vb_i64 ll; double d; void *p; struct { void *pv, *rec; } br; } u; } vb_VARIANT;
typedef struct vb_comslot { const char *name; vb_i32 kind; vb_thunk fn; vb_i32 memid; const char *kinds; char ret;
                            const void *const *udts;   /* udts: the vb_udt of each record parameter ('r'/'R'), else 0 */
                            const char *oiid; } vb_comslot;   /* oiid: the interface of an object it gives (ret 'o',
                                                                 typed with a class of the server), else 0 */
typedef struct vb_comvt {
    const char *iid; vb_i32 dual;      /* dual: IDispatch's four functions after IUnknown's three */
    vb_i32 nslots; const vb_comslot *slots;
    void *const *vtbl;                 /* what COM calls: the first 3 (dual: 7) are the runtime's */
} vb_comvt;
vb_i32 VB_STDCALL vb_comvt_qi(void *t, const void *riid, void **pv);
vb_u32 VB_STDCALL vb_comvt_addref(void *t);
vb_u32 VB_STDCALL vb_comvt_release(void *t);
vb_i32 VB_STDCALL vb_comvt_tic(void *t, vb_u32 *n);
vb_i32 VB_STDCALL vb_comvt_ti(void *t, vb_u32 i, vb_u32 lcid, void **ti);
vb_i32 VB_STDCALL vb_comvt_ids(void *t, const void *riid, vb_wchar **names, vb_u32 n, vb_u32 lcid, vb_i32 *ids);
vb_i32 VB_STDCALL vb_comvt_invoke(void *t, vb_i32 id, const void *riid, vb_u32 lcid, vb_u16 flags, void *dp, void *res,
                                  void *ei, vb_u32 *argerr);
vb_i32 VB_STDCALL vb_comvt_pad(void *t);       /* a place of a vtable VB6 leaves (Implements): E_NOTIMPL */
vb_i32 vb_comvt_call(void *t, vb_i32 slot, void **args);   /* slot: index in vb_comvt.slots */
/* early binding (Phase 15.3): x.Member of a variable As Lib.IFace goes through the vtable of IFace (DispCallFunc),
   as VB6 calls it; kinds / ret as vb_comslot; iids: the interface of each object parameter (0: IDispatch) and, last,
   of the object the member gives */
typedef struct vb_comcall { const char *iid; const char *name; vb_i32 slot; const char *kinds; char ret;
                            const char *const *iids; } vb_comcall;
vbvar vb_com_call(vbobj o, const vb_comcall *d, vb_i32 kind, vb_i32 argc, vbvar *argv);
/* (Linux) the forms runtime: x.Member of an object of the runtime that has the vtable of that interface (the shell's
   items, property descriptions ... of shellns.inc), called there; *done 0: by name, as before */
extern VB_IMPORT vbvar (*vb_vtcall_hook)(vbobj o, const vb_comcall *d, vb_i32 kind, vb_i32 argc, vbvar *argv, int *done);
/* (20.20, Linux) the clipboard formats of RegisterClipboardFormat, the HGLOBALs of GlobalAlloc, for the shell's data
   objects of the forms runtime; its procedures before the runtime's own (vb_api_first) */
vb_i32 vb_cf_register(const char *name);
const char *vb_cf_name(vb_i32 id);
vb_i32 vb_galloc(const void *data, vb_i32 n);
vb_i32 vb_gsize(vb_i32 h);
extern VB_IMPORT int (*vb_ownif_nslots)(void *iface);   /* (Linux) the slots of a vtable of the runtime's objects; -1 unknown */
/* (Linux, Phase 58) the interface pointer is one whose slots take the program's object variables ByRef as they are
   (vbobj *: Direct3D 11's arrays of objects, runtime/forms/d3d11.inc): vb_com_vtthis marks the call VB_DECL_RAWOBJ */
extern VB_IMPORT int (*vb_ownif_rawobj)(void *iface);
/* (Linux, Phase 58) TypeOf x Is / Set x As IFoo of an object of the forms runtime that asks its native object: 1 / 0,
   -1 not such an object */
extern VB_IMPORT int (*vb_typeof_hook)(vbobj o, const char *iid);
/* ActiveX controls of the forms (com.c; Windows: AtlAxWin of atl.dll, 15.4): made from the CLSID with the
   design-time properties of the .frm ("name", "typed value" ...) in a child window of parent (an HWND); 0 when it
   cannot be made (always on Linux) */
void *vb_ax_create(const char *clsid, const char *const *props, void *parent, int w, int h);
void vb_ax_extender(vbobj ctl);                 /* the control of the form (its Extender) for the next vb_ax_create */
void vb_ax_design_ambient(const char *spec);    /* the designer's ambient properties (lbaxhost): "name\tback\tfore" */
vbobj vb_ax_object(void *ax);           /* its RCW (no new reference) */
int vb_ax_invisible(void *ax);          /* OLEMISC_INVISIBLEATRUNTIME: no window while the program runs */
int vb_ax_classinfo(void *ax);          /* it has IProvideClassInfo */
int vb_ax_save(void *ax, void (*fn)(void *ctx, const char *name, const char *value), void *ctx);   /* what it saves */
int vb_ax_draw(void *ax, void *hdc, int w, int h);   /* its picture (OleDraw) into an HDC */
int vb_ax_pages(void *ax, void *owner, const char *caption);   /* its property pages (OleCreatePropertyFrame) */
/* the OLE container control (com.c, Windows; 15.5): an object embedded or linked, kept in a storage in memory */
void *vb_ole_new(void *hwnd, void (*cb)(void *ctx, int what, int code), void *ctx);   /* what 0: Updated(code); 1: draw */
void vb_ole_free(void *p);
int vb_ole_create_embed(void *p, const char *doc, const char *cls, vb_i32 *hr);   /* 0, or VB6's error number */
int vb_ole_create_link(void *p, const char *doc, const char *item, vb_i32 *hr);
int vb_ole_load(void *p, const unsigned char *data, long n);   /* a docfile */
int vb_ole_save(void *p, unsigned char **data, long *n);        /* its docfile now (malloc'd) */
int vb_ole_type(void *p);               /* OLEType: 0 linked, 1 embedded, 3 none */
const char *vb_ole_class(void *p);
int vb_ole_verbs(void *p);              /* ObjectVerbsCount; -1: no object */
const char *vb_ole_verb(void *p, int i, int *flags);
int vb_ole_running(void *p);
int vb_ole_doverb(void *p, int verb, void *hwnd, int w, int h);
int vb_ole_close(void *p);
void vb_ole_delete(void *p);
int vb_ole_update(void *p);
vbobj vb_ole_object(void *p);           /* its IDispatch as an object, or 0 */
int vb_ole_extent(void *p, int icon, double *w, double *h);
int vb_ole_render(void *p, int icon, int w, int h, int x, int y, int cw, int ch, unsigned back, unsigned *pix);
void vb_ole_raise(int err, vb_i32 hr);  /* 31004 31023 31032 with VB6's texts */
/* Phase 62: in place (the control's window and size), Copy / Paste, the Insert Object and Paste Special dialogs */
void vb_ole_place(void *p, void *hwnd, int x, int y, int w, int h, int clipw, int cliph);
int vb_ole_deactivate(void *p);            /* 1: it was in place */
int vb_ole_inplace(void *p);               /* 0 no, 1 in place, 2 UI active */
void vb_ole_options(void *p, const char *hostname, int negotiate);   /* negotiate: NegotiateMenus of the form */
/* Phase 62b: the form's menus for the shared menu of an object in place (VB6's NegotiatePosition): n entries in the
   order of the form, level 0 the top menus; flags 1 checked, 2 disabled, 4 separator, 8 has items, 16 hidden; group
   (top menus) 0 none, 1 left, 2 middle, 3 right; text UTF-8 ("&New\tCtrl+N"). While merged the menus follow at once.
   cb what 4: the shared menu is on the form (1) or off (0); 5: entry code chosen (WM_COMMAND); 6: entry code opened
   (WM_INITMENUPOPUP, after the messages already queued, as VB6) */
void vb_ole_menus(void *p, int n, const int *level, const int *flags, const int *group, const char *const *text);
int vb_ole_copy(void *p);
int vb_ole_paste(void *p, int typeallowed);
int vb_ole_pasteok(void *p, int typeallowed);   /* (p: the control's object - its own copy is not pasteable) */
int vb_ole_insertdlg(void *p, void *hwnd, int typeallowed, int *icon);   /* 0, -1 Cancel, or VB6's error */
int vb_ole_pastedlg(void *p, void *hwnd, int typeallowed, int *icon);
long vb_file_rawio(vb_i32 fileno, int wr, void *p, long n);   /* bytes at the position of a Binary file (it stays) */
int vb_ax_clsid_of(const char *progid, char *out, int n);   /* Controls.Add "Lib.Class": its CLSID */
int vb_ax_lickey(const char *clsid, char *out, int n);  /* the runtime licence key of a licensed control (lbaxhost) */
int vb_ax_extent(void *ax, double *w, double *h);           /* the size the control wants (twips) */
vbobj vb_com_ccw_self(void);                             /* the object a COM client calls now (its IDispatch) */
void vb_ax_move(void *ax, int w, int h);
int vb_ax_events(void *ax, void (*fn)(void *ctx, const char *name, vb_i32 argc, vbvar *argv), void *ctx);
int vb_ax_evnames(void *ax, const char *lname, char *out, int cap);   /* an event's name and parameters (ObjectEvent) */
void vb_ax_destroy(void *ax);
int vb_ax_focus_events(void *ax, void (*fn)(void *ctx, int what), void *ctx);   /* 1 focus in, 2 Tab, 3 Shift+Tab */
int vb_ax_focusable(void *ax);
void vb_ax_focus(void *ax);
void vb_ax_trace_windows(void *ax);           /* (VBRT_TRACE: its windows and the thread's) */
int vb_ax_release_focus(void *top);             /* the focus out of a control (into the form's window top) */
int vb_ax_has_focus(void *ax);
void vb_ax_sendkey(int vk, int ch, int mods);   /* SendKeys into a control that has the focus: SendInput */
void vb_err_source_default(const char *project);   /* an error leaving a component: Source = its name */
vbobj vb_component_new(const char *progid);          /* New Proj.Class */
vbobj vb_component_global(const char *progid);       /* a GlobalMultiUse class: its one instance */
vbobj vb_appobject(const char *progid);             /* the appobject of a referenced type library */
const vb_class *vb_component_class(const char *progid);  /* Dim x As New Proj.Class */
/* AddressOf: the number of a procedure; the callers of callbacks (SetTimer ...) call it through vb_callback */
typedef vb_i32 (*vb_cbfn)(vb_i32 argc, vb_i32 *argv);
vb_i32 vb_addressof(vb_cbfn f);
extern VB_IMPORT int vb_ao_ntramp;                  /* (Phase 37) trampolines written at AddressOf numbers */
int vb_ao_tramped(vb_cbfn f);
void vb_ao_tramp_set(vb_i32 num);
void vb_ao_tramp_mode(vb_i32 num, int mode, vb_i32 midx);   /* (2: a method trampoline, its vtable index) */
vb_i32 vb_tramp_method(vb_cbfn f, vbobj o, vb_i32 argc, vbvar **argv);
int vb_ao_is_number(vb_i64 v);
vb_i64 vb_tramp_call(vb_i32 pfn, int n, const vb_i64 *a, const char *kinds);
vb_i32 vb_addressof_n(vb_cbfn f, vb_i32 nargs);   /* (Windows: a real procedure of nargs Long arguments) */
#ifdef _WIN32
void vb_vt6_fill(void **vt, const vb_cbfn *fns, const unsigned char *na, int n);   /* the vtable of VB6 (win32) */
#endif
typedef vb_i32 (*vb_cbfn64)(vb_i32 argc, vb_i64 *argv);
void vb_vt6_register(const vb_class *c, const vb_cbfn64 *fns, const unsigned char *na, int n, int uctl);   /* (Linux,
                                                                                    64-bit Windows; uctl 3: a class) */
/* Phase 59: the slots of VB6's vtable of a class / form / user control (cgen vt6_code): their procedures (fns:
   vb_cbfn on 32-bit Windows, vb_cbfn64 else), members ("m:name" ...), words (sigs), the offsets of the fields of the
   Public variables (-1), the first slot's index (7 a class, &H6F8 / 4 a form ...); vt: the real slots (32-bit Windows) */
void vb_vt6_info(const vb_class *c, void *const *vt, const void *fns, const char *const *names, const char *const *sigs,
                 const int *offs, int n, int base);
void *const *vb_vt6_class32(const vb_class *c, const vb_cbfn *fns, const unsigned char *na, int n);   /* (32-bit Windows) */
vb_i32 vb_vt6_hr(void);                           /* the pending error as the HRESULT of a slot (Err keeps it) */
vb_i32 vb_vt6_invoke(vbobj o, vb_i64 pfn, int nw, const vb_i32 *w);   /* a slot called as VB6 (wqweto's thunks) */
void *vb_mst_fields(vbobj o, void *dummy);        /* p.Var on InitAddressOfMethod's object: its Get's slot */
int vb_objvar_put(vb_i64 num, vbobj o);           /* (Phase 59) o into the object variable whose VarPtr is num */
#ifndef _WIN32
/* (Phase 59) the forms runtime's encoder of pictures for WIC of Linux: B G R X pixels to a JPEG (jpeg 1, quality 0 - 100)
   or a PNG - *out malloc'ed */
extern int (*vb_img_encode_hook)(const unsigned char *bgrx, int w, int h, int stride, int jpeg, int quality,
                                 unsigned char **out, vb_i64 *n);
#endif
static inline void vt6_mv(void *d, const void *s, int n)
{ for (int i = 0; i < n; i++) ((unsigned char *)d)[i] = ((const unsigned char *)s)[i]; }
static inline double vt6_dbl(const void *a) { double d; vt6_mv(&d, a, 8); return d; }
static inline vb_cy vt6_cy(const void *a) { vb_cy c; vt6_mv(&c, a, 8); return c; }
static inline float vt6_flt(const void *a) { float f; vt6_mv(&f, a, 4); return f; }
vb_cbfn vb_callback_fn(vb_i64 h);                    /* 0 if h is no AddressOf number */
vb_i32 vb_addressof_nat(vb_cbfn f, vb_i32 nargs, void *native);   /* (Linux: and its C procedure, for a .so) */
void *vb_callback_native(vb_i64 h);
void vb_native_cb_error(void);                   /* (cgen NA_: an error of a callback - back to the Declare, dll.c) */
vb_i32 vb_callback(vb_i64 h, vb_i32 argc, vb_i32 *argv);
vb_i32 vb_addressof_method(vbobj o, vb_thunk fn); /* a number that calls the member fn of o (the MST below) */
vb_i32 vb_addressof_method_n(vbobj o, vb_thunk fn, vb_i32 nparams, vb_i32 isfunc);   /* (win32: VB6's vtable call) */
/* wqweto's Modern Subclassing Thunk (MST, Phase 36; dll.c on Linux): InitAddressOfMethod's object - a Public Function
   of a class called on it gives the address of that member of the object behind it (cgen: the prologue of such a
   Function, vb_ocast lets it through) */
extern VB_IMPORT const vb_class vb_cls_mstaddr;
vb_i32 vb_mst_member(vbobj o, const char *name);
int vb_callback_ok(vb_i64 h);                     /* an AddressOf number, or (32-bit Windows) a procedure of machine code */
void vb_each_begin(vbvar *v);                  /* For Each: an object with NewEnum gives its enumerator */
vb_i32 vb_each_count(vbvar v);                 /* For Each over a Collection */
vbvar vb_each_item(vbvar v, vb_i32 i);
extern VB_IMPORT const vb_class vb_cls_collection;
/* a class that is a data source (DataSourceBehavior = vbDataSource): DataMembers (a Collection of the names it
 * gives) and DataMemberChanged "name" (the bindings read the member again: BindingCollection, bind.c) */
vbvar vb_ds_datamembers(vbobj self, vb_i32 argc, vbvar *argv);
vbvar vb_ds_datamemberchanged(vbobj self, vb_i32 argc, vbvar *argv);
extern VB_IMPORT void (*vb_ds_changed_hook)(vbobj source, const char *member);
extern VB_IMPORT void (*vb_ds_changed_ctls_hook)(vbobj source, const char *member);   /* the forms runtime */
vb_bool vb_implements(const vb_class *cls, const vb_class *iface);
vbobj vb_oid(vbobj o);                         /* the object behind a reference (Is, method calls) */
vb_bool vb_ois(vbobj a, vbobj b);              /* a Is b: the same object (two references of COM: the same IUnknown) */
int vb_com_same(vbobj a, vbobj b);             /* (com.c: Windows) */
void vb_com_set_early(int on);                 /* the next COM call is of an ActiveX control of a form (its error text) */
vbobj vb_oview(vbobj o, const vb_class *iface); /* the reference for an implemented interface */

/* events: a WithEvents variable connects its object (the source) to the object that holds
 * the variable (the listener); the source keeps a weak list of listeners. */
void vb_wev_set(vbobj listener, vbobj *field, vbobj src, const vb_fn *handlers);   /* Set field = src */
vb_i32 vb_sinks_begin(vbobj src, vbobj **listeners, const vb_fn ***tables);       /* RaiseEvent: snapshot */
void vb_sinks_end(vbobj *listeners, const vb_fn **tables, vb_i32 n);

vbvar vb_v_empty(void);
vbvar vb_v_null(void);
vbvar vb_v_missing(void);
vbvar vb_cverr(vb_i32 n);                       /* CVErr: a Variant of the type Error */
vbvar vb_v_i(vb_i16 v);
vbvar vb_v_l(vb_i32 v);
vbvar vb_v_f(float v);
vbvar vb_v_d(double v);
vbvar vb_v_c(vb_cy v);
vbvar vb_v_date(vb_date v);
vbvar vb_v_bool(vb_bool v);
vbvar vb_v_byte(vb_u8 v);
vbvar vb_v_s(vbs v);                           /* refers to v (temporary) */
void vb_vset(vbvar *dst, vbvar src);           /* variable = value (copies strings) */
void vb_vfree(vbvar *v);
vbvar vb_vtmp(vbvar v);                        /* temporary copy (strings too) */

vb_i16 vb_v2i(vbvar v);
vb_i32 vb_v2l(vbvar v);
float vb_v2f(vbvar v);
double vb_v2d(vbvar v);
vb_cy vb_v2c(vbvar v);
vb_bool vb_v2bool(vbvar v);
vb_u8 vb_v2byte(vbvar v);
vbs vb_v2s(vbvar v);
vbs vb_v_cstr(vbvar v);                        /* CStr: an Error gives "Error n" */
vb_date vb_v2date(vbvar v);

vbvar vb_v_add(vbvar a, vbvar b);
vbvar vb_v_sub(vbvar a, vbvar b);
vbvar vb_v_mul(vbvar a, vbvar b);
vbvar vb_v_div(vbvar a, vbvar b);
vbvar vb_v_idiv(vbvar a, vbvar b);
vbvar vb_v_mod(vbvar a, vbvar b);
vbvar vb_v_pow(vbvar a, vbvar b);
vbvar vb_v_neg(vbvar a);
vbvar vb_v_cat(vbvar a, vbvar b);
vbvar vb_v_and(vbvar a, vbvar b);
vbvar vb_v_or(vbvar a, vbvar b);
vbvar vb_v_xor(vbvar a, vbvar b);
vbvar vb_v_eqv(vbvar a, vbvar b);
vbvar vb_v_imp(vbvar a, vbvar b);
vbvar vb_v_not(vbvar a);
vbvar vb_v_cmp(vbvar a, vbvar b, vb_i32 op, vb_i32 flags); /* op: 0 = 1 <> 2 < 3 > 4 <= 5 >=; flags 1 text, 2/4 typed side */
vb_bool vb_v_truth(vbvar v);                   /* If <variant> */
vb_i32 vb_vartype(vbvar v);
vb_i32 vb_vartype_def(vbvar v);                 /* IsNull, IsEmpty: of the default value of an object */
vbs vb_typename(vbvar v);
vb_bool vb_isnumeric(vbvar v);
vb_bool vb_isdate(vbvar v);
vbs vb_error_str(vb_i32 n);                     /* Error(n) */

/* ---- arrays ------------------------------------------------------------ */
enum { VBA_PLAIN = 0, VBA_STR = 1, VBA_VAR = 2, VBA_OBJ = 3, VBA_UDT = 4 };
/* a user-defined type (Type ... End Type): how to set up, free and copy one */
/* kinds of data for Get/Put (and the fields of a Type) */
enum { VBK_I2 = 1, VBK_I4, VBK_R4, VBK_R8, VBK_CY, VBK_DATE, VBK_BOOL, VBK_U8, VBK_STR, VBK_FSTR, VBK_VAR, VBK_UDT, VBK_OBJ,
       VBK_I8 };                                        /* (VBK_I8: a LongLong, Phase 20.14) */
typedef struct vb_udt vb_udt;
void vb_cb_udt_in(const vb_udt *u, void *dst, vb_i32 addr);    /* AddressOf: a ByRef Type parameter */
struct vbarr;
vb_i64 vb_arest(const void *p, const struct vbarr *a);   /* the elements of a from p to its end (1 if p is not in it) */
void vb_udt_from_native(const vb_udt *u, void *dst, const void *src);   /* a Type from its VB6 layout at src */
void vb_udt_to_native(const vb_udt *u, const void *src, void *dst);     /* a Type into its VB6 layout at dst */
void vb_cb_udt_out(const vb_udt *u, const void *src, vb_i32 addr);
vbobj vb_cb_obj(vb_i32 addr);
vbvar *vb_cb_var(vb_i32 addr, vbvar *tmp);                    /* AddressOf: a ByRef Variant parameter */
void vb_cb_var_out(vb_i32 addr, vbvar *v, vbvar *tmp);
/* arr: 0 a value, 1 a fixed array, 2 a dynamic array */
typedef struct vb_ufield { vb_i32 kind, fixlen, offset, arr; const vb_udt *udt; } vb_ufield;
struct vb_udt {
    vb_i32 size; void (*init)(void *); void (*free)(void *); void (*copy)(void *, const void *);
    const vb_ufield *fields; vb_i32 nfields;
    const char *name;                  /* "Project.Type" of a Public Type of a public class (it can go in a Variant);
                                        * the same name in a component and in the program that uses it: the same Type */
    const char *const *fnames;         /* (such a Type) the names of its fields: v.Qty of a Variant holding one */
};
/* a Type in a Variant (VB6: only a Public Type of a public class or user control of an ActiveX project) */
vbvar vb_v_rec(const void *p, const vb_udt *u);       /* a Variant holding a copy (a temporary, as vb_v_s) */
void vb_v2rec(vbvar v, const vb_udt *u, void *dst);
void vb_rec_table(const vb_udt *const *t, vb_i32 n);   /* the records of the type libraries of the program */
const vb_udt *vb_rec_find(const char *name);          /* one of them by its name "Lib.Type"; 0: none */
vbvar vb_rec_member(vbvar v, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv);   /* v.Field (late) */   /* the Type in the Variant into dst (error 13: not that Type) */
struct vbrec *vb_rec_new(const vb_udt *u, const void *src);   /* a copy of src (0: an empty one) */
struct vbrec *vb_rec_tmp(const vb_udt *u, const void *src);
int vb_rec_istmp(const struct vbrec *r);              /* (vb_vfree leaves those to vb_release, as strings) */   /* the same, freed at the end of the statement */
void vb_rec_free(struct vbrec *r);
const vb_udt *vb_rec_udt(const struct vbrec *r);
void *vb_rec_data(struct vbrec *r);
#define VB_OFFSETOF(T, f) ((vb_i32)((char *)&((T *)0)->f - (char *)0))
typedef struct vbarr {
    char *data;
    vb_i32 nd;        /* dimensions, 0 = not dimensioned (dynamic) */
    vb_i32 esz;       /* element size                              */
    vb_i32 kind;      /* VBA_PLAIN, VBA_STR, VBA_VAR, VBA_OBJ, VBA_UDT */
    vb_i32 fixed;     /* 1 = Dim a(10): cannot be ReDim'ed; VBA_EXTERN: memory of an object (vb_aextern) */
    vb_i32 n;
    vb_i32 lb[8], ub[8], mul[8];
    const vb_udt *udt;                 /* VBA_UDT: the element type (set before vb_adim) */
} vbarr;

void vb_adim(vbarr *a, vb_i32 esz, vb_i32 kind, vb_i32 fixed, vb_i32 nd, ...);   /* lb, ub pairs */
void vb_aredim(vbarr *a, vb_i32 esz, vb_i32 kind, vb_i32 preserve, vb_i32 nd, ...);
void vb_aerase(vbarr *a);
void vb_afree(vbarr *a);
#define VBA_EXTERN 2
void vb_aextern(vbarr *a, void *data, vb_i32 esz, vb_i32 kind, vb_i32 nd, const vb_i32 *lb, const vb_i32 *ub);
void vb_aextern_bind(vbarr *a);              /* a variable of the program is such an array */
void vb_aextern_drop(const void *lo, vb_i64 n);   /* those over [lo, lo + n) are let go (Unlock) */
void vb_aextern_live(vbarr *a, const void *sa);   /* a is the SAFEARRAY sa of the program: it follows its pvData */
void vb_aextern_sync(vbarr *a);                   /* (an element of such an array: the descriptor read again) */
void vb_acopy(vbarr *dst, const vbarr *src);     /* deep copy (arrays inside a Type) */
void *vb_aelem_lin(vbarr *a, vb_i32 i);           /* i-th element in memory order (For Each) */
vbarr *vb_atmp(void);                             /* a new empty array, freed at the end of the statement */
void vb_aempty(vbarr *a, vb_i32 esz, vb_i32 kind); /* a dimensioned array with no elements: LBound 0, UBound -1 */
void vb_amove(vbarr *dst, vbarr *src);            /* dst = src, src becomes empty (function results) */
void vb_aparam(vbarr *dst, vb_i32 n, vbvar *items); /* ParamArray: Variant array 0 .. n-1 */
/* arrays inside a Variant (vt = VT_ARRAY | element VarType) */
vbvar vb_v_arr(const vbarr *a, vb_i32 elemvt);    /* a temporary Variant holding a copy */
vbarr *vb_v_arrptr(vbvar v);                      /* the array of a Variant (error 13 if none) */
void vb_v_erase(vbvar *v);                        /* Erase v (a Variant): the array erased, kept */
void vb_v2arr(vbvar v, vbarr *dst, vb_i32 elemvt);
void vb_afix_init(vbarr *a, vb_i32 n);           /* the elements of an array of String * n */
void vb_s2barr(vbs s, vbarr *dst);             /* Byte array = String */
vbs vb_barr2s(const vbarr *a);                 /* String = Byte array *//* typed array = Variant */
vbvar vb_v_index(vbvar v, vb_i32 argc, vbvar *argv);           /* v(i, ...) */
void vb_v_setindex(vbvar *v, vbvar value, vb_i32 argc, vbvar *argv, vb_i32 set);
vb_bool vb_isarray(vbvar v);
vbarr vb_split(vbs s, vbs delim, vb_i32 has_delim, vb_i32 limit, vb_i32 text);
vbs vb_join(vbarr *a, vb_i32 elemvt, vbs delim, vb_i32 has_delim);
vbarr vb_filter(vbarr *a, vb_i32 elemvt, vbs match, vb_i32 include, vb_i32 text);
vbvar vb_array(vb_i32 n, vbvar *items);           /* Array(...) */
void *vb_aelem(vbarr *a, vb_i32 nd, ...);
vb_i32 vb_lbound(vbarr *a, vb_i32 dim);
vb_i32 vb_ubound(vbarr *a, vb_i32 dim);
static inline void *vb_aelem1(vbarr *a, vb_i32 i) {
    extern void *vb_aelem_err(vbarr *a);
    if (a->fixed == VBA_EXTERN) vb_aextern_sync(a);
    if (a->nd != 1 || i < a->lb[0] || i > a->ub[0]) return vb_aelem_err(a);
    return a->data + (vb_i64)(i - a->lb[0]) * a->esz;
}
void *vb_aelem_nc(vbarr *a, vb_i32 nd, ...);      /* Remove Array Bounds Checks */
static inline void *vb_aelem1_nc(vbarr *a, vb_i32 i) {
    if (a->fixed == VBA_EXTERN) vb_aextern_sync(a);
    if (a->nd != 1 || i < a->lb[0] || i > a->ub[0]) return vb_aelem_nc(a, 1, i);
    return a->data + (vb_i64)(i - a->lb[0]) * a->esz;
}

/* ---- output: Debug.Print, Print #, Write # ---------------------------- */
void vb_pr_begin(vb_i32 fileno);               /* 0 = Debug (standard output) */
void vb_pr_s(vbs s);
void vb_pr_i(vb_i32 v);
void vb_pr_ll(vb_i64 v);
void vb_pr_f(float v);
void vb_pr_d(double v);
void vb_pr_c(vb_cy v);
void vb_pr_bool(vb_bool v);
void vb_pr_date(vb_date v);
void vb_pr_v(vbvar v);
void vb_pr_comma(void);
void vb_pr_tab(vb_i32 col);                    /* col <= 0: next print zone */
void vb_pr_spc(vb_i32 n);
void vb_pr_end(vb_i32 newline);
void vb_wr_begin(vb_i32 fileno);
void vb_wr_v(vbvar v);
void vb_wr_end(void);

/* ---- files ------------------------------------------------------------- */
enum { VBF_INPUT = 1, VBF_OUTPUT = 2, VBF_APPEND = 8, VBF_BINARY = 32, VBF_RANDOM = 4 };
void vb_open(vbs path, vb_i32 mode, vb_i32 fileno, vb_i32 reclen);
void vb_close(vb_i32 fileno);                  /* 0 = all */
/* Get / Put (Binary and Random files); rec <= 0: the current position */
void vb_put(vb_i32 fileno, vb_i32 rec, vb_i32 kind, vb_i32 fixlen, const vb_udt *udt, const void *p);
void vb_get(vb_i32 fileno, vb_i32 rec, vb_i32 kind, vb_i32 fixlen, const vb_udt *udt, void *p);
void vb_put_arr(vb_i32 fileno, vb_i32 rec, vb_i32 kind, vb_i32 fixlen, const vb_udt *udt, vbarr *a, vb_i32 dynamic);
void vb_get_arr(vb_i32 fileno, vb_i32 rec, vb_i32 kind, vb_i32 fixlen, const vb_udt *udt, vbarr *a, vb_i32 dynamic);
void vb_seek(vb_i32 fileno, vb_i32 pos);       /* Seek #f, pos */
vb_i32 vb_seekpos(vb_i32 fileno);              /* Seek(f) */
vb_i32 vb_loc(vb_i32 fileno);
void vb_line_input(vb_i32 fileno, vbs *dst);
void vb_input_v(vb_i32 fileno, vbvar *dst);    /* one item of Input # */
void vb_input_s(vb_i32 fileno, vbs *dst);
vbs vb_input_n(vb_i32 n, vb_i32 fileno);        /* Input(n, #f) */
vbs vb_inputb(vb_i32 n, vb_i32 fileno);         /* InputB(n, #f) */
void vb_input_d(vb_i32 fileno, double *dst);
vb_bool vb_eof(vb_i32 fileno);
vb_i32 vb_lof(vb_i32 fileno);
vb_i32 vb_freefile(void);
void vb_kill(vbs path);
vb_i32 vb_filelen(vbs path);
void vb_mkdir(vbs path);
void vb_rmdir(vbs path);
void vb_chdir(vbs path);
void vb_alock(const vbarr *a);                 /* an element passed ByRef: ReDim / Erase give 10 */
void vb_aunlock(const vbarr *a);
int vb_alocked(const vbarr *a);
vbs vb_curdir(void);
vbs vb_curdir_d(vbs drive);                    /* CurDir(drive) */
vb_i32 vb_recno(vb_i32 rec);                   /* a record number of Put/Get (0: error 63) */
vbs vb_dir(vbs pattern, vb_i32 attr, vb_i32 has_pattern);
void vb_name(vbs from, vbs to);
vbs vb_app_path(void);
vbs vb_app_exename(void);
vb_i32 vb_app_hinstance(void);                    /* App.hInstance */
vb_i32 vb_app_threadid(void);                     /* App.ThreadID: GetCurrentThreadId */
vbobj vb_err_obj(void);                       /* Err as an object */
vbobj vb_global_obj(void);                    /* VB.Global as an object */
vbobj vb_app_obj(void);                       /* App as an object */
void vb_app_info(const char *key, vbs v);     /* what the .vbp says of the program (vb_app_obj) */
vbs vb_app_str(int which, vbs dflt);                /* App.Title (1), App.HelpFile (2): as set at run time, or dflt */
vbs vb_app_title(void);                                /* App.Title now */
vbs vb_app_helpfile(void);                              /* App.HelpFile now (the .vbp's, or as set at run time) */
void vb_app_set_str(int which, vbs v);
vbs vb_command(void);
void vb_filecopy(vbs from, vbs to);
vb_date vb_filedatetime(vbs path);
vb_i32 vb_getattr(vbs path);
void vb_setattr(vbs path, vb_i32 attr);
void vb_chdrive(vbs drive);
void vb_appactivate(vbs title, vb_i32 wait);
extern VB_IMPORT void (*vb_appactivate_hook)(vbs title);
double vb_pmt(double rate, double nper, double pv, double fv, vb_i32 type);
double vb_fv(double rate, double nper, double pmt, double pv, vb_i32 type);
double vb_pv(double rate, double nper, double pmt, double fv, vb_i32 type);
double vb_ipmt(double rate, double per, double nper, double pv, double fv, vb_i32 type);
double vb_ppmt(double rate, double per, double nper, double pv, double fv, vb_i32 type);
double vb_nper(double rate, double pmt, double pv, double fv, vb_i32 type);
double vb_sln(double cost, double salvage, double life);
double vb_syd(double cost, double salvage, double life, double period);
double vb_ddb(double cost, double salvage, double life, double period, double factor);
double vb_npv(double rate, const vbarr *a, vb_i32 vt);
double vb_irr(const vbarr *a, vb_i32 vt, double guess);
double vb_mirr(const vbarr *a, vb_i32 vt, double finance, double reinvest);
double vb_rate(double nper, double pmt, double pv, double fv, vb_i32 due, double guess);
vbs vb_partition(vb_i32 number, vb_i32 start, vb_i32 stop, vb_i32 interval);
vb_i32 vb_fileattr(vb_i32 fileno, vb_i32 type);
double vb_shell(vbs cmd, vb_i32 style);
vbs vb_environ_s(vbs name);
vbs vb_environ_n(vb_i32 n);

/* ---- VBA library ------------------------------------------------------- */
vb_i32 vb_len(vbs s);
vbs vb_left(vbs s, vb_i32 n);
vbs vb_right(vbs s, vb_i32 n);
vbs vb_mid(vbs s, vb_i32 start, vb_i32 n);     /* n < 0: rest of the string */
void vb_mid_stmt(vbs *dst, vb_i32 start, vb_i32 n, vbs src);
vb_i32 vb_instr(vb_i32 start, vbs a, vbs b, vb_i32 text);
vb_i32 vb_instrrev(vbs a, vbs b, vb_i32 start, vb_i32 text);
vbs vb_lcase(vbs s);
vbs vb_ucase(vbs s);
vbs vb_ltrim(vbs s);
vbs vb_rtrim(vbs s);
vbs vb_trim(vbs s);
vbs vb_space(vb_i32 n);
vbs vb_string_n(vb_i32 n, vb_i32 ch);
vbs vb_string_s(vb_i32 n, vbs ch);
vbs vb_chr(vb_i32 code);                       /* ANSI code page */
vbs vb_chrw(vb_i32 code);
vb_i32 vb_asc(vbs s);
vb_i32 vb_ascw(vbs s);
vbs vb_strreverse(vbs s);
vbs vb_replace(vbs s, vbs find, vbs with, vb_i32 start, vb_i32 count, vb_i32 text);
vbs vb_hex(vb_i64 v, vb_i32 bytes);
vbs vb_oct(vb_i64 v, vb_i32 bytes);
vb_i32 vb_strcomp(vbs a, vbs b, vb_i32 text);
vbs vb_lset(vbs dst, vbs src);
double vb_rnd(double n, vb_i32 has_n);
void vb_randomize(double seed, vb_i32 has_seed);
double vb_timer(void);
double vb_sgn(double v);
double vb_sqr(double v);
double vb_log(double v);
double vb_exp(double v);
double vb_sin(double v);
double vb_cos(double v);
double vb_tan(double v);
double vb_atn(double v);
vb_date vb_now(void);
vb_date vb_dateserial(vb_i32 y, vb_i32 m, vb_i32 d);
vb_date vb_timeserial(vb_i32 h, vb_i32 m, vb_i32 s);
vb_i32 vb_year(vb_date d);
vb_i32 vb_month(vb_date d);
vb_i32 vb_day(vb_date d);
vb_i32 vb_hour(vb_date d);
vb_i32 vb_minute(vb_date d);
vb_i32 vb_second(vb_date d);
vb_i32 vb_weekday(vb_date d, vb_i32 firstday);
vb_bool vb_like(vbs s, vbs pattern, vb_i32 text);
vb_date vb_dateadd(vbs interval, double n, vb_date d);
vb_i32 vb_datediff(vbs interval, vb_date a, vb_date b, vb_i32 firstday);
vb_i32 vb_datepart(vbs interval, vb_date d, vb_i32 firstday, vb_i32 firstweek);
vb_date vb_datevalue(vbs s);
vb_date vb_timevalue(vbs s);
/* byte strings: a String with any number of bytes (VBS_ODD) */
vb_i32 vb_sbytes(vbs s);                       /* LenB */
int vb_sbyte(vbs s, vb_i32 i);                 /* byte i, from 0 */
vbs vb_sfrombytes(const char *b, vb_i32 n);
vbs vb_sfrombytes2(vbs s, vb_i32 from, vb_i32 n);
vb_i32 vb_lenb(vbs s);
vbs vb_chrb(vb_i32 code);
vb_i32 vb_ascb(vbs s);
vbs vb_leftb(vbs s, vb_i32 n);
vbs vb_rightb(vbs s, vb_i32 n);
vbs vb_midb(vbs s, vb_i32 start, vb_i32 n);
vb_i32 vb_instrb(vb_i32 start, vbs s, vbs find, vb_i32 text);
void vb_midb_stmt(vbs *s, vb_i32 start, vb_i32 n, vbs value);
vbs vb_strconv(vbs s, vb_i32 conv);
vbs vb_strconv_l(vbs s, vb_i32 conv, vb_i32 lcid, vb_i32 has_lcid);   /* StrConv(s, conv, LocaleID) */
/* format.c */
vbs vb_format(vbvar v, vbs fmt, vb_i32 has_fmt, vb_i32 firstday, vb_i32 firstweek);
vbs vb_formatnumber(vbvar v, vb_i32 digits, vb_i32 lead0, vb_i32 parens, vb_i32 group, vb_i32 kind); /* kind 0 number 1 currency 2 percent */
vbs vb_formatdatetime(vb_date d, vb_i32 named);
vbs vb_monthname(vb_i32 m, vb_i32 abbrev);
vbs vb_weekdayname(vb_i32 w, vb_i32 abbrev, vb_i32 firstday);
vb_i32 vb_msgbox(vbs prompt, vb_i32 buttons, vbs title);
vb_i32 vb_msgbox_help(vbs prompt, vb_i32 buttons, vbs title, vbs helpfile, vb_i32 context);   /* MsgBox with HelpFile, Context */
vb_i32 vb_msgbox_helpinfo(vbs *helpfile);              /* the forms runtime: the help of the MsgBox shown (its Help button) */
vbs vb_inputbox(vbs prompt, vbs title, vbs def);
vbs vb_getsetting(vbs app, vbs section, vbs key, vbs def);
void vb_savesetting(vbs app, vbs section, vbs key, vbs value);
void vb_deletesetting(vbs app, vbs section, vbs key, vb_i32 has_key);
vbvar vb_getallsettings(vbs app, vbs section);
/* the resource file of the project: type and name are a number, or a name (upper case) when not 0 */
typedef struct vb_res { vb_i32 type_id; const char *type_name; vb_i32 id; const char *name;
                        const unsigned char *data; vb_i32 size; } vb_res;
void vb_res_init(const vb_res *table, vb_i32 n);
const vb_res *vb_res_at(vb_i32 i);                 /* the program's own resources (FindResource, dialogs) */
vb_i32 vb_res_lookup(vb_i32 type_id, const char *type_name, vb_i32 id, const char *name, vb_i32 *err);
vbs vb_loadresstring(vb_i32 id);
vbvar vb_loadresdata(vbvar id, vbvar type);
vbobj vb_loadrespicture(vbvar id, vb_i32 format);
vbs vb_loadresstring_in(const vb_res *t, vb_i32 n, vb_i32 id);   /* a component's own resources */
vbvar vb_loadresdata_in(const vb_res *t, vb_i32 n, vbvar id, vbvar type);
vbobj vb_loadrespicture_in(const vb_res *t, vb_i32 n, vbvar id, vb_i32 format);
extern VB_IMPORT vbobj (*vb_picture_data_hook)(const char *data, vb_i32 n, vb_i32 type);
void vb_beep(void);
void vb_doevents(void);

/* ---- Declare (DLL procedures) ------------------------------------------
 * Windows APIs that programs use often are provided by the runtime (kernel32 ...);
 * other libraries are loaded as shared objects. Addresses from VarPtr/StrPtr/ObjPtr are
 * 32-bit handles into a map of real addresses, so they fit in a Long like in VB6. */
enum { VBD_INT = 1, VBD_DBL, VBD_PTR, VBD_STR, VBD_UDT,     /* a value, a double, ByRef pointer, ByVal String,
                                                               a Type (p: the value, s: its vb_udt) */
       VBD_SREF, VBD_VAR, VBD_BADCC, VBD_OREF,
       VBD_SNG, VBD_CUR,
       VBD_BSTR, VBD_BSREF, VBD_OBJ,
       VBD_ARR };                                   /* an array (a() As T): p its vbarr; a DLL gets its data, a procedure
                                                       of the runtime the array itself (NewBuffer of DirectX 8) */
                                                    /* a method of a vtable: ByVal String as a BSTR (s), ByRef String
                                                       as a BSTR * (s), ByVal IFoo * (p: the object, s: its IID) */                          /* a ByVal Single (d), a ByVal Currency (i: 8 bytes) */   /* VBD_OREF: an object variable ByRef to As Any (p: vbobj *) */                      /* ByRef String (s: the variable), ByRef Variant (p),
                                                               a Variant ByVal to As Any (error 49) */
typedef struct vb_dllarg { vb_i32 kind; vb_i64 i; double d; void *p; vbs *s; } vb_dllarg;
extern VB_IMPORT vb_i32 (*vb_objptr_hook)(vbobj o);
vb_i32 vb_objptr(vbobj o, const char *iid);   /* ObjPtr: the number of the object, or of COM's interface (Windows) */
vb_i32 vb_objmap(vbobj o);                    /* the map number of the object itself (kind 5) */
vbobj vb_objptr_obj(vb_i32 v);                /* the object of an ObjPtr number (kind 5), or 0 */
vb_dllarg vb_dllarg_obj(vbobj o, const char *iid);   /* ByVal object to a Declare: ObjPtr number, or COM's interface */
vb_dllarg vb_dllarg_var(vbvar v, vbs *tmp, vb_i32 wide);   /* a Variant to the "..." of a variadic Declare (#11) */
/* vb_declare.cconv: 1 CDecl; 2 a variadic procedure (ByVal ParamArray Args() As Any), 4 its arguments as a va_list
   (ByRef ParamArray); the number of the fixed arguments << 8 */
/* cconv 1: Declare ... CDecl Lib (the caller takes the arguments off the stack: x86); fn and state 2 set by the
 * compiler for a procedure of an object file linked into the program (Lib "x.obj" / "x.o") */
typedef struct vb_declare { const char *lib, *entry; void *fn; vb_i32 state; vb_i32 cconv; } vb_declare;
#define VB_DECL_RAWOBJ 0x40000000   /* cconv of a vtable call: object variables ByRef as vbobj * (vb_ownif_rawobj) */
/* the name of a procedure of an object file (__asm__ of lbvc): a C name of x86 Windows is _Name for gcc (mingw-w64),
 * Name for tcc; a __stdcall one _Name@bytes for both; elsewhere the name itself */
#if defined(_WIN32) && defined(__i386__)
#  if defined(__TINYC__)
#    define LBX_CDECL ""
#  else
#    define LBX_CDECL "_"
#  endif
#  define LBX_STDCALL(name, bytes) "_" name "@" bytes
#else
#  define LBX_CDECL ""
#  define LBX_STDCALL(name, bytes) name
#endif
/* the procedure itself (LBX_CPROC: C, LBX_SPROC: __stdcall). For tcc of Windows a function: a procedure of a DLL that
 * comes from an import library (Lib "x.lib") gets the thunk of tcc to its DLL; and a __stdcall one is marked as tcc
 * marks its own, so that tcc finds _Name@bytes in a DLL under the plain Name too (issue #12). Elsewhere an array of
 * bytes: its address */
#if defined(_WIN32) && defined(__TINYC__)
#  define LBX_CPROC(v) extern void v(void)
#  if defined(__i386__)
#    define LBX_SPROC(v) extern void __attribute__((stdcall)) v(void)
#  else
#    define LBX_SPROC(v) extern void v(void)
#  endif
#else
#  define LBX_CPROC(v) extern char v[]
#  define LBX_SPROC(v) extern char v[]
#endif
typedef vb_i64 (*vb_apiext)(vb_i32 argc, vb_dllarg *argv);
extern VB_IMPORT vb_apiext (*vb_api_hook)(const char *lib, const char *name);
extern VB_IMPORT vb_i64 (*vb_realobj_hook)(vb_i32 h);   /* (Windows, the forms runtime) a GDI object of the runtime as Windows' own */   /* more Windows procedures (user32 of the forms runtime) */
extern VB_IMPORT vb_apiext (*vb_api_first)(const char *lib, const char *name);   /* (20.20, Linux) the forms runtime's, before the runtime's own */
/* a procedure of vb_api_hook giving a Double / Single (the D3DX math of DirectX 8: D3DXVec3Length): its value here,
   vb_api_dres_set = 1 */
extern VB_IMPORT double vb_api_dres;
extern VB_IMPORT int vb_api_dres_set;
/* (giving a String as it is, Unicode: GetStringFromBuffer of DirectX 8) its value here (a temporary), vb_api_sres_set = 1 */
extern VB_IMPORT vbs vb_api_sres;
extern VB_IMPORT int vb_api_sres_set;
void *vb_dllarg_ptr(vb_dllarg *a, vb_i32 size);           /* the address an argument stands for */
char *vb_dllarg_str(vb_dllarg *a);
void vb_udt_lset(void *d, const vb_udt *du, const void *s, const vb_udt *su);   /* LSet a = b (Types) */
void vb_slset(vbs *dst, vbs src, vb_i32 right);                              /* LSet / RSet s = v */                         /* the ANSI text of a String argument (or address) */
vb_i64 vb_dllcall(vb_declare *d, vb_i32 argc, vb_dllarg *argv);
double vb_dllcall_d(vb_declare *d, vb_i32 argc, vb_dllarg *argv);   /* As Double, As Date */
double vb_dllcall_f(vb_declare *d, vb_i32 argc, vb_dllarg *argv);   /* As Single */
vbs vb_dllcall_s(vb_declare *d, vb_i32 argc, vb_dllarg *argv);   /* As String: the BSTR (ANSI) as a String */
/* x.Member of x As Lib.IFace with parameters only a Declare can pass (void *, records ...): VB6 calls the vtable as a
   Declare; the interface pointer (this) of the object, and d (Lib "*vtbl", Alias "<slot>") made to call its slot */
vb_i64 vb_com_vtthis(vbobj o, const char *iid, vb_declare *d);   /* (the pointer as a number) */
vbobj vb_com_from_unk(void *unk);          /* an interface pointer a procedure left (As Any): the object, its reference */
/* a memory stream of the runtime (CreateStreamOnHGlobal / SHCreateMemStream on Linux): its bytes, bytes written at its
   position (GDI+ of the forms runtime) */
int vb_memstm_bytes(const vb_dllarg *a, const unsigned char **p, vb_i64 *n);
vb_i32 vb_comhost_regactive(vbobj o, const char *clsid, vb_i32 flags, vb_i32 *cookie);   /* comhost.c (Linux): ROT */
vb_i32 vb_comhost_revoke(vb_i32 cookie);
vb_i32 vb_comhost_getactive(const char *clsid, vbobj *out);
int vb_memstm_put(const vb_dllarg *a, const void *p, vb_i64 n);
vbobj vb_com_from_ret(vb_i64 p);                /* a Declare As Object: the interface pointer it gives */
void vb_com_hrchk(vb_i32 hr);              /* an HRESULT a vtable call gave: the error of VB6 when it failed */
void *vb_com_bstr_make(const vbs *s);      /* a BSTR (Unicode) copy of a String */
vbs vb_com_bstr_take(void *b);             /* the String of a BSTR, which is freed */
void vb_com_bstr_free(void *b);
int vb_com_picbits(vbobj o, vb_i32 *w, vb_i32 *h, vb_u32 **px);   /* a StdPicture of COM: its pixels (premultiplied ARGB, malloc) */
void *vb_com_unk_of(vbobj o, const char *iid);   /* the interface iid of an object (a reference), 0 for Nothing */
void vb_com_unref(void *p);
vbobj vb_com_as(vbobj o, const char *iid);   /* Set x = o, x As Lib.IFace: o, or error 13 without the interface */
/* objects of the runtime with the vtables of a type library it implements itself (DirectX 7 for VB, Phase 18:
   runtime/forms/dx.inc, which sets vb_ownif): iface: the interface pointer of such an object (no reference; 0: not
   one of them, or not that interface); object: the object of such a pointer, an owned reference (0: not ours) */
typedef struct vb_ownif_ops { void *(*iface)(vbobj o, const char *iid); vbobj (*object)(void *p);
                               int (*ours)(vbobj o); } vb_ownif_ops;      /* ours: one of the runtime's objects */
extern VB_IMPORT const vb_ownif_ops *vb_ownif;
/* x.Member of x As Lib.IFace when x is an object of the program that Implements Lib.IFace (moCallback.Receive of the
   DirectPlay samples, a record argument): the procedure of its class, with the arguments of the vtable call as
   Variants (dll.c; vb_com_vtthis gives d->state 4, d->fn the vb_comvt) */
const vb_comvt *vb_comvt_find(vbobj o, const char *iid);
vb_i64 vb_comvt_dllcall(vbobj o, const vb_comvt *cv, vb_i32 vtidx, vb_i32 argc, vb_dllarg *argv);
const vb_class *vb_dx_class(void);         /* DxVBLib.DirectX7 (forms runtime) */
const vb_class *vb_dx8_class(void);        /* DxVBLibA.DirectX8 (forms runtime, Phase 20) */
const vb_class *vb_d3dx8_class(void);      /* DxVBLibA.D3DX8 */
const vb_class *vb_vbs_sc_class(void);     /* MSScriptControl.ScriptControl: the runtime's own (vbscript.c, task #57) */
/* Phase 67: the Microsoft Message Queue Object Library of the runtime on Linux (msmq.c; Windows: MSMQ by COM) */
const vb_class *vb_msmq_qinfo_class(void);
const vb_class *vb_msmq_qinfos_class(void);
const vb_class *vb_msmq_query_class(void);
const vb_class *vb_msmq_queue_class(void);
const vb_class *vb_msmq_msg_class(void);
const vb_class *vb_msmq_event_class(void);
const vb_class *vb_msmq_tx_class(void);
const vb_class *vb_msmq_disp_class(void);
const vb_class *vb_msmq_cdisp_class(void);
const vb_class *vb_msmq_app_class(void);
const vb_class *vb_msmq_mgmt_class(void);
const vb_class *vb_msmq_dest_class(void);
const vb_class *vb_msmq_nocreate_class(void);
vb_i32 vb_com_err_of_hr(vb_i32 hr);        /* the number of Err for an HRESULT (E_INVALIDARG: 5 ...), as VB6 */
void vb_com_raise_hr(vb_i32 hr);           /* the error of VB6 for a failed HRESULT, without IErrorInfo */
extern VB_IMPORT vb_i32 vb_lastdllerr;                     /* Err.LastDllError */
void vb_setlasterr(vb_i32 e);                             /* the last error of a procedure of the runtime */
vb_i32 vb_varptr_elem(const void *p, vb_i32 size, const vbarr *a);   /* VarPtr(a(0)): the rest too */
vb_i32 vb_varptr_velem(const void *p, const vbarr *a);   /* VarPtr(v(i)) of an array of Variants (Phase 59b) */
vb_i32 vb_varptr(const void *p, vb_i32 size);
vb_i32 vb_extaddr(const void *p);                  /* AddressOf a Declare of an object file (issue #13) */
vb_i32 vb_varptr_udt(const void *p, vb_i32 size, const vb_udt *u);   /* VarPtr of a Type (its VB6 layout for a DLL) */
vb_i32 vb_varptr_elem_udt(const void *p, vb_i32 size, const vbarr *a, const vb_udt *u);   /* VarPtr(a(i)) of such Types */
void *vb_ptr_layout(vb_i64 addr, vb_i32 size, void **owned);   /* the memory at a number as VB6's (a copy of a Type) */
void *vb_ptr_layout_rw(vb_i64 addr, void **h);   /* the same, read and written: 0 or a copy, vb_ptr_layout_done(h) after */
void vb_ptr_layout_done(void *h);
vb_i32 vb_varptr_str(const vbs *p);           /* VarPtr of a String variable (its 4-byte BSTR pointer for CopyMemory) */
vb_i32 vb_varptr_var(const vbvar *p);        /* VarPtr of a Variant variable (its bytes 8..11 as VB6's for CopyMemory) */
vb_i32 vb_varptr_obj(const vbobj *p);         /* VarPtr of an object variable (its 4 bytes: the ObjPtr, for CopyMemory) */
vb_i32 vb_strptr(vbs s);
void *vb_ptr_resolve(vb_i64 addr, vb_i32 size);  /* real address of a VarPtr/StrPtr value (0: error 5) */
void *vb_ptr_try(vb_i64 addr, vb_i32 size);      /* the same, 0 (no error) for a number that is no address */
void *vb_ptr_try_data(vb_i64 addr, vb_i32 size); /* the same for the memory of an array (no descriptor slot of one) */

/* ---- MCI (mci.c): the multimedia commands of winmm; Linux has its own MCI, Windows the real one */
typedef void (*vb_mci_notify)(void *ctx, vb_i32 devid, vb_i32 code);   /* MM_MCINOTIFY: 1 ok, 2 superseded, 4 aborted, 8 failure */
typedef struct { vb_i64 hwnd; int show, playing, fresh, w, h, stride; const unsigned char *data; char title[256]; } vb_mci_frameinfo;
vb_i32 vb_mci_send(const char *cmd, char *ret, vb_i32 retlen, vb_mci_notify cb, void *ctx);   /* UTF-8; 0 or the MCI error */
vb_i32 vb_mci_send_hwnd(const char *cmd, char *ret, vb_i32 retlen, vb_mci_notify cb, void *ctx, vb_i64 hwnd);
vb_i32 vb_mci_error_text(vb_i32 code, char *buf, vb_i32 len);   /* 1 if the code is an MCI error */
vb_i32 vb_mci_device_id(const char *name);
void vb_mci_poll(void);                 /* deliver the notifications that are due */
void vb_mci_forget(void *ctx);          /* a control is gone: no more notifications for it */
vb_i32 vb_mci_active(void);             /* devices playing or waiting to notify */
vb_i32 vb_mci_next_video(vb_i32 after); /* devices with pictures: 0 starts, 0 ends */
int vb_mci_frame(vb_i32 id, vb_mci_frameinfo *f);
extern VB_IMPORT void (*vb_mci_post_hook)(vb_i64 hwnd, vb_i32 code, vb_i32 devid);   /* mciSendString notify to a window */
#ifndef _WIN32
/* Winsock by Declare (dll.c, wsock.inc, Phase 36): the forms runtime runs vb_ws_poll from a timer while
   vb_ws_timer_hook(1) (sockets of WSAAsyncSelect), and stops it on vb_ws_timer_hook(0) */
extern VB_IMPORT void (*vb_ws_timer_hook)(int on);
void vb_ws_poll(void);
#endif

/* ---- forms (libvbforms, Qt6) -------------------------------------------
 * A form module is a class whose objects also have the built-in members of a form
 * (Caption, Show, controls by name ...). Design-time properties come from the .frm:
 * each value is "s<text>" (a string), "n<number>" or "r<raw text>". */
typedef struct vbf_ctldef { const char *cls; const char *name; vb_i32 index; vb_i32 parent; const char *const *props; } vbf_ctldef;
typedef struct vbf_formdef {
    const char *name; const char *const *props;
    vb_i32 nctls; const vbf_ctldef *ctls;
    const vb_member *events; vb_i32 nevents;   /* handlers: "command1_click", "form_load" ... */
    vb_i32 mdi;                        /* 1: an MDIForm */
} vbf_formdef;
vbvar vbf_form_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found);
void vbf_form_clear(vbobj o);
vbobj vb_odefault(vbobj *slot, const vb_class *cls);    /* the default instance of a predeclared class */
vbobj vbf_default(vbobj *slot, const vb_class *cls);
vbobj vbf_report_new(vbobj owner, vbs def);            /* a DataReport (forms/report.inc) */   /* the default instance (Form1) */
vbobj vbf_ctl(vbobj form, const char *name);           /* a control or control array of a form */
void vbf_load(vbobj o);                                  /* Load Form1 / Load Text1(3) */
void vbf_load_elem(vbobj arr, vb_i32 index);
void vbf_unload(vbobj o);
vbobj vbf_forms(void);
void vbf_mdi_register(vbobj *slot, const vb_class *cls); /* the MDIForm of the project (its default instance) */
void vbf_uctl_register(const char *progid, const vb_class *cls);   /* a user control: "project.name" */
void vbf_uc_design(void);                     /* LBVC_UC_DESIGN: a user control drawn for the IDE's designer, then the end */
void vbf_udoc_register(const char *progid, const char *clsid, const vb_class *cls);   /* a user document (Phase 56) */
void vbf_udoc_main(int argc, char **argv);    /* the document host of an ActiveX Document project */
/* Phase 56b: the module state of an ActiveX Document project again when no document is left (VB6's server unloaded
   by Internet Explorer): reset frees and initialises the module variables, main (or 0) runs before the next document */
void vbf_udoc_lifetime(void (*reset)(void), void (*main)(void));
int vbf_udoc_unload(void);                     /* the reset now (the host, or DllCanUnloadNow of the server); 1: done */
int vbf_udoc_write_vbd(const char *path, const char *clsid);   /* a .vbd as Make writes it */
void vbf_uctl_event(vbobj uc, const char *event, vb_i32 argc, vbvar *argv);   /* RaiseEvent: to its form */
void vb_fire_named(vbobj src, const char *event, vb_i32 argc, vbvar *argv);    /* RaiseEvent of a form (object.c) */
void vb_addin_run(vbobj connect);              /* the host of an add-in (addin.c, phase 12.5) */
/* IIS Applications (webclass.c, Phase 57): the WebClass object of a designer's class, the server of the program */
vbobj vb_webclass_new(vbobj owner, vbs def);
void vb_webclass_serve(vbobj factory);
/* DHTML Applications (dhtml.c, Phase 61): the runtime object of a DHTML Page designer's class; its host (forms/dhtml.inc
   on Linux, dhtmlsrv.c in Internet Explorer) gives it the page and fires its events */
vbobj vb_dhtml_new(vbobj owner, vbs def);
vbobj vb_dhtml_page(vbobj inst);                       /* the runtime object of a designer class (its lb_inner) */
void vb_dhtml_attach(vbobj page, vbobj doc, vbobj win);
vbvar vb_dhtml_fire(vbobj page, const char *target, const char *ev);   /* "", "load": Load; "Button1", "onclick" ... */
void vb_dhtml_detach(vbobj page);                      /* Unload; the document and the window let go */
const char *vb_dhtml_handlers(vbobj page);             /* "target|event|f\n" lines (f 1: a Function) */
const char *vb_dhtml_name(vbobj page);
int vb_dhtml_token(vbobj page);
int vb_dhtml_async(vbobj page);
int vb_dhtml_dead(void);                               /* an error no procedure handled: the pages are stopped */
void vb_dhtml_trace(const char *s);                    /* VBRT_DHTML_LOG */
void vb_dhtml_event(vbobj page, vbobj ev, int on);     /* the event object of the event now (DHTMLEvent) */
void vb_dhtml_ready(vbobj page, char *out, int n);     /* the document's readyState */
typedef struct vb_dhtml_backend {
    void (*error_box)(vb_i32 number, const char *text);   /* VB6's "Run-time error" box (the forms runtime) */
} vb_dhtml_backend;
extern VB_IMPORT vb_dhtml_backend vb_dhtml_be;
void vbf_dhtml_run(vbobj factory);                     /* the host of a DHTML Application (Linux: forms/dhtml.inc) */
vb_i32 vb_wc_process_com(vbobj o, vbobj srv, vbobj app, vbobj ses, vbobj req, vbobj resp, vbs *src, vbs *desc, int *info, int *leak);
vbvar vbf_uc_member(vbobj uc, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv);   /* UserControl.X */
vbobj vbf_screen(void);                                  /* the Screen object */
vbobj vbf_clipboard(void);                               /* the Clipboard object */
vbobj vbf_licenses(void);                                /* the Licenses collection */
vbobj vbf_printer(void);                                 /* the Printer object (a PDF file) */
vbobj vbf_printers(void);
void vbf_set_printer(vbobj p);                   /* Set Printer = Printers(i) */
void vbf_start(vbobj form);                              /* Startup = a form */
void vbf_run(void);                                      /* runs until no form is loaded */
void vbf_use(void);                                      /* links the forms runtime */
const vb_class *vbf_cls_stdfont(void);                   /* New StdFont */
const vb_class *vbf_cls_stdpicture(void);                /* New StdPicture */
const vb_class *vbf_cls_propertybag(void);               /* New PropertyBag */
extern VB_IMPORT void (*vb_doevents_hook)(void);
extern VB_IMPORT void (*vb_idle_wake_hook)(void);           /* the forms: their timer of vb_idle_run (lib.c) */
void vb_idle_add(int (*fn)(void));
int vb_idle_run(void);
int vb_main_args(char ***argv);                             /* main's argc / argv */
extern VB_IMPORT vbobj (*vb_createobject_hook)(const char *low);   /* CreateObject of a class of the forms runtime
                                                                     (Linux: InternetExplorer.Application) */
extern VB_IMPORT void (*vb_sendkeys_hook)(vbs keys, vb_i32 wait);
void vb_sendkeys(vbs keys, vb_bool wait);
extern VB_IMPORT vbobj (*vb_loadpicture_hook)(vbs path, vb_i32 has_path);
extern VB_IMPORT void (*vb_savepicture_hook)(vbobj pic, vbs path);
vbobj vb_loadpicture(vbs path, vb_i32 has_path);     /* a StdPicture object */
void vb_savepicture(vbobj pic, vbs path);
extern VB_IMPORT vb_i32 (*vb_msgbox_hook)(vbs prompt, vb_i32 buttons, vbs title);      /* the forms runtime: dialogs */
extern VB_IMPORT vbs (*vb_inputbox_hook)(vbs prompt, vbs title, vbs def);
vb_i32 vb_rgb(vb_i32 r, vb_i32 g, vb_i32 b);
vb_i32 vb_qbcolor(vb_i32 c);
vbs vb_pr_take(vb_i32 *newline);               /* the text of a Print method (vb_pr_begin(-2)) */

/* ---- program ----------------------------------------------------------- */
void vb_init(int argc, char **argv);
void vb_project_codepage(int cp);           /* [LinBASIC] CodePage of the .vbp: the ANSI code page on Linux */
void vb_project_theme(int t);             /* [LinBASIC] Theme of the .vbp: 0 light (default, as VB6), 1 dark, 2 system */
int vb_project_theme_get(void);

/* ---- the debugger (lbvc --debug, debug.c) ----------------------------- */
typedef struct vb_dbgvar { const char *name; vb_i32 vt; void *p; } vb_dbgvar;  /* vt: VT_*, VT_ARRAY|elem (p: vbarr), 36 a Type */
typedef struct vb_dbgframe {
    const char *proc; vb_i32 mod, line, nvars; const vb_dbgvar *vars;
    vb_i32 nmvars; const vb_dbgvar *mvars;                      /* the variables of the module (Me)   */
    struct vb_dbgframe *parent; vb_i32 depth; vb_i32 *ehmode, *inh; vbobj self;
    const vb_i32 *lines; vb_i32 nlines;        /* (line, statement) pairs: Set Next Statement             */
    vb_i32 *cur; vb_i32 jump;                  /* the statement now; the one to go to (0: none)           */
    /* Edit and Continue (Phase 46): the sizes of the variables, the temporaries of the block statements (For, With
     * ...: "line.n:ctype"), the label of On Error, the C function; gen and ec are the runtime's */
    const vb_i32 *vsz; vb_dbgvar *tmps; vb_i32 ntmps; const vb_i32 *tsz; vb_i32 *ehlabel; const char *cfn;
    vb_i32 gen, ec;
} vb_dbgframe;
extern VB_IMPORT int vb_dbg_on;
void vb_dbg_init(const char *const *mods, int nmods, const vb_dbgvar *globals, int nglobals);
void vb_dbg_enter(vb_dbgframe *f);
void vb_dbg_leave(vb_dbgframe *f);
void vb_dbg_line(vb_dbgframe *f, vb_i32 line);
/* the T-SQL Debugger (Phase 64): a stored procedure the program calls while the IDE steps (F8) - the IDE asked
   first (it may step through the procedure), then the call runs */
int vb_dbg_sql_wanted(void);
void vb_dbg_sql(const char *connect, const char *sql, const char *const *vals, int nvals);
/* Phase 64 part 4: the same with the program's connection for the IDE's statements (sp_sdidebug 'on' there: SQL
   Server debugs the program's own call); 1 when it does - vb_dbg_sql_end after the call */
int vb_dbg_sql2(const char *connect, const char *sql, const char *const *vals, int nvals,
                int (*exec)(void *ctx, const char *sql, char *out, int cap), void *ctx);
void vb_dbg_sql_end(void);
void vb_dbg_stop(vb_dbgframe *f);
void vb_dbg_error(vb_dbgframe *f);
void vb_dbg_trap(vb_dbgframe *f);              /* an error the procedure handles: Break on All Errors     */
void vb_dbg_kinds(const char *kinds);          /* a letter a module: C class, U user control, F form, M module */
void vb_dbg_component(const char *name, const char *const *mods, int nmods, const char *kinds,
                      const vb_dbgvar *globals, int nglobals, vb_i32 *base);   /* a component's modules (debug.c) */
vb_i32 vb_err_number_pending(void);
void vb_err_clear_pending(void);
void vb_set_project(const char *title);         /* Err.Source of the program's own errors */
void *vb_err_stash(void);                      /* the pending error aside (0 if none) ... */
void vb_err_unstash(void *e);                  /* ... and back */
extern VB_IMPORT int (*vb_unhandled_hook)(vb_i32 number, const char *description);
/* Compile On Demand (IDE runs, --debug): a procedure that did not compile reports its compile error when it is
 * called (file:line: error: ... on stderr, as lbvc), then the program ends - unless the hook returns 1 (the robot) */
void vb_compile_error(const char *file, vb_i32 line, const char *message);
extern VB_IMPORT int (*vb_compile_hook)(const char *message);
extern VB_IMPORT const char *(*vb_where_hook)(void);
const char *vb_where(void);                   /* Module.Procedure, line N (a --debug build), or "" */
const char *vb_err_text_pending(void);
#define VB_DBG(l) do { if (vb_dbg_on) { vb_dbg_line(&vb_dbgf, (l)); \
    if (vb_dbgf.jump < 0) goto vb_ec_swap;     /* Edit and Continue: the rest of this call in the new version */ \
    if (vb_dbgf.jump) { vb_rs = vb_dbgf.jump; vb_dbgf.jump = 0; goto vb_resume_same; } } } while (0)   /* Set Next */
void vb_ec_handoff(vb_dbgframe *f);            /* (the next vb_dbg_enter of the same procedure takes over f)   */
void *vb_ec_ext(void *o, const char *k, vb_i32 n);   /* a member variable a change added to a class */
void vb_ec_ext_drop(void *o);
extern VB_IMPORT int vb_ec_nx;
void vb_end(void);                             /* End statement */
/* End: what the runtime does before the program goes (the forms runtime: the controls of the ActiveX control
 * components it shows end, as their own code does in VB6 - the DataRepeater's repeated controls) */
extern VB_IMPORT void (*vb_end_hook)(void);
void vb_stop(void);

#endif
