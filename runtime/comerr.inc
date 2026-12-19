/* comerr.inc - the error VB6 makes of a failed late-bound call (IDispatch::GetIDsOfNames / Invoke): included by com.c
 * (Windows) and lbcomhost.c (the host of COM in Wine for Linux programs), which define VB6_SYSFREE(bstr) first (the
 * headers of COM there); vb6_hrnum alone without it (com.c and comhost.c on Linux).
 *
 * The rules, from the oracles VB-TESTS/DEV-COM438 (tests/com/c_hrerr: LbDispErr.Probe, a COM object that fails its
 * calls in each way a server can, VB6 on Win7-32; diag: what VB6 asks of the object then):
 *   - VB6 does not look at IErrorInfo after IDispatch (not even with ISupportErrorInfo), only at the EXCEPINFO of
 *     DISP_E_EXCEPTION, and it does not call its pfnDeferredFillIn
 *   - DISP_E_EXCEPTION: the code is scode, else 0x800A0000 | wCode; neither (or a success code): 440 "Automation
 *     error", every text of the EXCEPINFO dropped
 *   - a description (bstrDescription not NULL, "" too): the code as it is (FACILITY_CONTROL: its low word), that
 *     text, the source of the server (else the project)
 *   - no description: the number VB6 has for the code (vb6_hrnum: DISP_E_UNKNOWNNAME 438, E_INVALIDARG 5 ...) with
 *     VB's text; a code it has none for stays the HRESULT, with "Method '~' of object '~' failed" when the type
 *     information of the object knows the DISPID of the member (vb6_disp_knows), else "Automation error", a line
 *     feed and the system's text; the source of the server if it gave one. A code that comes to 0 (0x800A0000):
 *     440 "Automation error"; as a plain HRESULT: no error at all
 *   - HelpFile and HelpContext of the EXCEPINFO (a context 0: VB6's default for the number)
 *   - CallByName: only scode (wCode, texts, help dropped); a code VB6 has a number for: that error; a failure it has
 *     none for: 440 "Automation error"; 0 (or a success code): that number, "Automation error" + the system's text
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */

#ifndef VB6_COMERR_HR
#define VB6_COMERR_HR
enum { VE_NONE, VE_VBTEXT, VE_SERVER, VE_AUTO, VE_AUTO_SYS, VE_METHOD };

/* VB6's number for an HRESULT (msvbvm60's table: the c_hrerr scan of 0x80004000 ... 0xC000000F); the HRESULT itself
   when it has none */
static long vb6_hrnum(unsigned long hr)
{
    switch (hr) {
    case 0x80004001: return 445;                /* E_NOTIMPL */
    case 0x80004002: return 430;                /* E_NOINTERFACE */
    case 0x80004004: return 287;                /* E_ABORT */
    case 0x80020001: case 0x80020003: case 0x80020006: return 438;   /* UNKNOWNINTERFACE, MEMBERNOTFOUND, UNKNOWNNAME */
    case 0x80020004: return 448;                /* DISP_E_PARAMNOTFOUND */
    case 0x80020005: return 13;                 /* DISP_E_TYPEMISMATCH */
    case 0x80020007: return 446;                /* DISP_E_NONAMEDARGS */
    case 0x80020008: return 458;                /* DISP_E_BADVARTYPE */
    case 0x8002000A: return 6;                  /* DISP_E_OVERFLOW */
    case 0x8002000B: return 9;                  /* DISP_E_BADINDEX */
    case 0x8002000C: return 447;                /* DISP_E_UNKNOWNLCID */
    case 0x8002000D: return 10;                 /* DISP_E_ARRAYISLOCKED */
    case 0x8002000E: return 450;                /* DISP_E_BADPARAMCOUNT */
    case 0x8002000F: return 449;                /* DISP_E_PARAMNOTOPTIONAL */
    case 0x80020011: return 451;                /* DISP_E_NOTACOLLECTION */
    case 0x80020012: return 11;                 /* DISP_E_DIVBYZERO */
    case 0x80028017: return 461;                /* TYPE_E_UNDEFINEDTYPE */
    case 0x8002802F: return 453;                /* TYPE_E_DLLFUNCTIONNOTFOUND */
    case 0x80028CA0: return 13;                 /* TYPE_E_TYPEMISMATCH */
    case 0x80028CA1: return 9;                  /* TYPE_E_OUTOFBOUNDS */
    case 0x80028CA2: return 57;                 /* TYPE_E_IOERROR */
    case 0x80028CA3: return 322;                /* TYPE_E_CANTCREATETMPFILE */
    case 0x80029C4A: return 48;                 /* TYPE_E_CANTLOADLIBRARY */
    case 0x80030002: return 432;                /* STG_E_FILENOTFOUND */
    case 0x80030003: return 76;                 /* STG_E_PATHNOTFOUND */
    case 0x80030004: case 0x80030012: return 67;   /* STG_E_TOOMANYOPENFILES, NOMOREFILES */
    /* STG_E_ACCESSDENIED, DISKISWRITEPROTECTED, LOCKVIOLATION, INUSE, NOTCURRENT */
    case 0x80030005: case 0x80030013: case 0x80030021: case 0x80030100: case 0x80030101: return 70;
    case 0x80030008: return 7;                  /* STG_E_INSUFFICIENTMEMORY */
    case 0x80030020: return 75;                 /* STG_E_SHAREVIOLATION */
    case 0x80030050: return 58;                 /* STG_E_FILEALREADYEXISTS */
    case 0x80030070: return 61;                 /* STG_E_MEDIUMFULL */
    case 0x800300FC: return 53;                 /* STG_E_INVALIDNAME */
    case 0x80030103: return 57;                 /* STG_E_CANTSAVE */
    /* CLASS_E_NOTLICENSED, REGDB_E_CLASSNOTREG, MK_E_UNAVAILABLE, CO_E_CLASSSTRING, CO_E_APPNOTFOUND,
       CO_E_APPDIDNTREG, CO_E_SERVER_EXEC_FAILURE */
    case 0x80040112: case 0x80040154: case 0x800401E3: case 0x800401F3: case 0x800401F5: case 0x800401FE:
    case 0x80080005: return 429;
    case 0x800401E6: case 0x800401EA: return 432;   /* MK_E_INVALIDEXTENSION, MK_E_CANTOPENFILE */
    case 0x80070005: return 70;                 /* E_ACCESSDENIED */
    case 0x8007000E: return 7;                  /* E_OUTOFMEMORY */
    case 0x80070057: return 5;                  /* E_INVALIDARG */
    case 0x800706BA: return 462;                /* RPC_S_SERVER_UNAVAILABLE */
    }
    if ((hr & 0xFFFF0000u) == 0x800A0000u) return (long)(hr & 0xFFFF);   /* FACILITY_CONTROL: VB's own number */
    return (long)hr;
}

#endif

#if defined(VB6_SYSFREE) && !defined(VB6_COMERR_DISP)
#define VB6_COMERR_DISP
typedef struct {
    int kind;                                   /* VE_*: what the description is */
    long num;                                   /* Err.Number */
    BSTR src, desc, hfile;                      /* of the EXCEPINFO (not owned), or 0 */
    unsigned long ctx;                          /* its HelpContext, 0: VB6's default */
} vb6err;

/* the type information of the object knows the member (DISPID id): its dispinterface (a coclass: its default one; a
   dual interface: its dispatch half) has it - VB6 then says "Method '~' of object '~' failed" (diag of
   DEV-COM438: scrrun's Dictionary, stdole's Font by its DISPIDs yes; CreateDispTypeInfo, stdole's IFont, an
   unknown DISPID no) */
static int vb6_disp_knows(IDispatch *d, DISPID id)
{
    static const GUID iid_disp = { 0x00020400, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
    ITypeInfo *ti = 0;
    IDispatch *q = 0;                           /* (VB6 asks the object for IDispatch, then for its type information) */
    if (!d || id == DISPID_UNKNOWN || FAILED(IDispatch_QueryInterface(d, &iid_disp, (void **)&q)) || !q) return 0;
    HRESULT h = IDispatch_GetTypeInfo(q, 0, LOCALE_USER_DEFAULT, &ti);
    IDispatch_Release(q);
    if (FAILED(h) || !ti) return 0;
    int found = 0;
    for (int step = 0; step < 3 && ti; step++) {
        TYPEATTR *ta = 0;
        if (FAILED(ITypeInfo_GetTypeAttr(ti, &ta)) || !ta) break;
        TYPEKIND k = ta->typekind;
        WORD fl = ta->wTypeFlags, nimpl = ta->cImplTypes;
        ITypeInfo_ReleaseTypeAttr(ti, ta);
        ITypeInfo *next = 0;
        HREFTYPE ref;
        if (k == TKIND_COCLASS) {
            for (UINT i = 0; i < nimpl; i++) {
                INT f = 0;
                if (SUCCEEDED(ITypeInfo_GetImplTypeFlags(ti, i, &f)) && (f & IMPLTYPEFLAG_FDEFAULT) &&
                    !(f & IMPLTYPEFLAG_FSOURCE)) {
                    if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(ti, i, &ref)))
                        ITypeInfo_GetRefTypeInfo(ti, ref, &next);
                    break;
                }
            }
        } else if (k == TKIND_INTERFACE && (fl & TYPEFLAG_FDUAL)) {
            if (SUCCEEDED(ITypeInfo_GetRefTypeOfImplType(ti, (UINT)-1, &ref))) ITypeInfo_GetRefTypeInfo(ti, ref, &next);
        } else if (k == TKIND_DISPATCH) {
            BSTR nm = 0;
            if (SUCCEEDED(ITypeInfo_GetDocumentation(ti, id, &nm, 0, 0, 0))) found = 1;
            if (nm) VB6_SYSFREE(nm);
        }
        ITypeInfo_Release(ti);
        ti = next;
    }
    if (ti) ITypeInfo_Release(ti);
    return found;
}

/* hr: what GetIDsOfNames / Invoke gave; ei: the EXCEPINFO of DISP_E_EXCEPTION (else 0); d, id: the object and the
   member (DISPID_UNKNOWN: GetIDsOfNames failed); cbn: a call of CallByName */
static void vb6_disp_err(HRESULT hr, EXCEPINFO *ei, IDispatch *d, DISPID id, int cbn, vb6err *e)
{
    memset(e, 0, sizeof *e);
    if (hr == DISP_E_EXCEPTION && !ei) e->kind = VE_AUTO, e->num = 440;
    else if (cbn) {
        HRESULT c = hr == DISP_E_EXCEPTION ? ei->scode : hr;
        long n = vb6_hrnum((unsigned long)c);
        if (n != (long)c) e->kind = VE_VBTEXT, e->num = n;
        else if (c >= 0) e->kind = VE_AUTO_SYS, e->num = (long)c;
        else e->kind = VE_AUTO, e->num = 440;
    } else {
        HRESULT c = hr;
        if (hr == DISP_E_EXCEPTION) {
            c = ei->scode ? ei->scode : ei->wCode ? (HRESULT)(0x800A0000u | ei->wCode) : 0;
            if (c >= 0) { e->kind = VE_AUTO; e->num = 440; return; }
            e->hfile = ei->bstrHelpFile; e->ctx = ei->dwHelpContext; e->src = ei->bstrSource;
            if (ei->bstrDescription) {
                e->kind = VE_SERVER; e->desc = ei->bstrDescription;
                e->num = (((unsigned long)c & 0xFFFF0000u) == 0x800A0000u) ? (long)(c & 0xFFFF) : (long)c;
                return;
            }
        }
        long n = vb6_hrnum((unsigned long)c);
        if (!n) {                               /* 0x800A0000: nothing (a plain HRESULT), else 440 */
            memset(e, 0, sizeof *e);
            if (hr == DISP_E_EXCEPTION) e->kind = VE_AUTO, e->num = 440;
            return;
        }
        e->num = n;
        e->kind = n != (long)c ? VE_VBTEXT : vb6_disp_knows(d, id) ? VE_METHOD : VE_AUTO_SYS;
    }
}
#endif
