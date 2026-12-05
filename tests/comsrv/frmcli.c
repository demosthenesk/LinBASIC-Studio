/* frmcli.c - frm.vbs as a C program (Wine's 64-bit cscript writes nothing): the forms of the ActiveX DLL LbFrm1 by
 * IDispatch, its lines as VBScript writes them (expected/frm-vbs.txt, VB6's vbs.txt of DEV-21/frmsrv).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later. */
#define COBJMACROS
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>

static HRESULT call(IDispatch *d, const WCHAR *name, VARIANT *args, int n, VARIANT *res, EXCEPINFO *ei)
{
    DISPID id = 0;
    VariantInit(res);
    memset(ei, 0, sizeof *ei);
    HRESULT hr = IDispatch_GetIDsOfNames(d, &IID_NULL, (LPOLESTR *)&name, 1, 0, &id);
    if (FAILED(hr)) return hr;
    DISPPARAMS dp = { args, 0, (UINT)n, 0 };
    return IDispatch_Invoke(d, id, &IID_NULL, 0, DISPATCH_METHOD | DISPATCH_PROPERTYGET, &dp, res, ei, 0);
}
static void echo(VARIANT *v, const char *before)
{
    VARIANT s; VariantInit(&s);
    if (v->vt == VT_BOOL) { printf("%s%s\n", before, v->boolVal ? "True" : "False"); return; }
    if (SUCCEEDED(VariantChangeType(&s, v, 0, VT_BSTR))) printf("%s%ls\n", before, s.bstrVal);
    VariantClear(&s);
}

int main(void)
{
    setvbuf(stdout, 0, _IONBF, 0);
    CoInitialize(0);
    CLSID c; IDispatch *d = 0;
    if (FAILED(CLSIDFromProgID(L"LbFrm1.CDlg", &c)) ||
        FAILED(CoCreateInstance(&c, 0, CLSCTX_INPROC_SERVER, &IID_IDispatch, (void **)&d))) { printf("no LbFrm1.CDlg\n"); return 1; }
    VARIANT r, a; EXCEPINFO ei;
    call(d, L"AutoModal", 0, 0, &r, &ei); echo(&r, ""); VariantClear(&r);
    call(d, L"NonModal", 0, 0, &r, &ei); echo(&r, "nonmodal "); VariantClear(&r);
    VariantInit(&a); a.vt = VT_BSTR; a.bstrVal = SysAllocString(L"T1");
    HRESULT hr = call(d, L"ShowModeless", &a, 1, &r, &ei);
    if (hr == DISP_E_EXCEPTION) {
        if (ei.pfnDeferredFillIn) ei.pfnDeferredFillIn(&ei);
        long n = ei.scode && (ei.scode & 0xFFFF0000L) == 0x800A0000L ? (long)(ei.scode & 0xFFFF) : (long)ei.wCode;
        printf("err %ld %ls: %ls\n", n, ei.bstrSource ? ei.bstrSource : L"", ei.bstrDescription ? ei.bstrDescription : L"");
    } else echo(&r, "");
    VariantClear(&r); VariantClear(&a);
    call(d, L"CloseAll", 0, 0, &r, &ei); echo(&r, ""); VariantClear(&r);
    printf("end\n");
    IDispatch_Release(d);
    CoUninitialize();
    return 0;
}
