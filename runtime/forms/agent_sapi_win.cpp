/* agent_sapi_win.cpp - LinBASIC Studio, Phase 17.4: SAPI 5 for the voice of the Agent characters (Windows only;
 * a unit of its own: the headers of COM do not go with vbrt.h). ole32 is loaded when first needed, as com.c does,
 * so nothing changes in how programs link. Used by agent_speech.inc through the lbsapi_* functions.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <sapi.h>
#include <string.h>
#include <wchar.h>

static const GUID AG_CLSID_SpVoice = { 0x96749377, 0x3391, 0x11D2, { 0x9E, 0xE3, 0x00, 0xC0, 0x4F, 0x79, 0x73, 0x96 } };
static const GUID AG_IID_ISpVoice = { 0x6C44DF74, 0x72B9, 0x4992, { 0xA1, 0xEC, 0xEF, 0x99, 0x6E, 0x04, 0x22, 0xD4 } };
static const GUID AG_CLSID_SpObjectTokenCategory = { 0xA910187F, 0x0C7A, 0x45AC, { 0x92, 0xCC, 0x59, 0xED, 0xAF, 0xB7, 0x7B, 0x53 } };
static const GUID AG_IID_ISpObjectTokenCategory = { 0x2D3D3845, 0x39AF, 0x4850, { 0xBB, 0xF9, 0x40, 0xB4, 0x97, 0x80, 0x01, 0x1D } };
static const GUID AG_CLSID_SpInprocRecognizer = { 0x41B89B6B, 0x9399, 0x11D2, { 0x96, 0x23, 0x00, 0xC0, 0x4F, 0x8E, 0xE6, 0x28 } };
static const GUID AG_IID_ISpRecognizer = { 0xC2B5F241, 0xDAA0, 0x4507, { 0x9E, 0x16, 0x5A, 0x1E, 0xAA, 0x2B, 0x7A, 0x5C } };
static const GUID AG_CLSID_SpObjectToken = { 0xEF411752, 0x3736, 0x4CB4, { 0x9C, 0x8C, 0x8E, 0xF4, 0xCC, 0xB5, 0x8E, 0xFE } };
static const GUID AG_IID_ISpObjectToken = { 0x14056589, 0xE16C, 0x11D2, { 0xBB, 0x90, 0x00, 0xC0, 0x4F, 0x8E, 0xE6, 0xC0 } };

static HRESULT (WINAPI *p_CoCreateInstance)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
static void (WINAPI *p_CoTaskMemFree)(LPVOID);
static HRESULT (WINAPI *p_CoInitializeEx)(LPVOID, DWORD);
static int ole_ok(void)
{
    static int done, ok;
    if (!done) {
        done = 1;
        HMODULE m = LoadLibraryA("ole32.dll");
        if (m) {
            p_CoCreateInstance = (HRESULT (WINAPI *)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *))(void *)GetProcAddress(m, "CoCreateInstance");
            p_CoTaskMemFree = (void (WINAPI *)(LPVOID))(void *)GetProcAddress(m, "CoTaskMemFree");
            p_CoInitializeEx = (HRESULT (WINAPI *)(LPVOID, DWORD))(void *)GetProcAddress(m, "CoInitializeEx");
        }
        ok = p_CoCreateInstance && p_CoTaskMemFree;
        if (ok && p_CoInitializeEx) p_CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);   /* (Qt has it already) */
    }
    return ok;
}
static int token_name(ISpObjectToken *t, wchar_t *buf, int n)
{
    WCHAR *d = nullptr;
    int r = 0;
    if (t && SUCCEEDED(t->GetStringValue(nullptr, &d)) && d) {
        wcsncpy(buf, d, (size_t)n - 1); buf[n - 1] = 0; r = 1;
        p_CoTaskMemFree(d);
    }
    return r;
}
static ISpObjectToken *find_token(const wchar_t *name)
{
    if (!name || !*name || !ole_ok()) return nullptr;
    ISpObjectTokenCategory *cat = nullptr;
    if (FAILED(p_CoCreateInstance(AG_CLSID_SpObjectTokenCategory, nullptr, CLSCTX_ALL, AG_IID_ISpObjectTokenCategory, (void **)&cat)) || !cat)
        return nullptr;
    ISpObjectToken *found = nullptr;
    IEnumSpObjectTokens *en = nullptr;
    if (SUCCEEDED(cat->SetId(L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Voices", FALSE)) &&
        SUCCEEDED(cat->EnumTokens(nullptr, nullptr, &en)) && en) {
        ISpObjectToken *t = nullptr;
        wchar_t b[256];
        while (!found && en->Next(1, &t, nullptr) == S_OK) {
            if (token_name(t, b, 256) && !_wcsicmp(b, name)) found = t; else t->Release();
        }
        en->Release();
    }
    cat->Release();
    return found;
}

extern "C" {
/* a voice of the system with that name (TTSModeID) */
int lbsapi_has_voice(const wchar_t *name)
{
    ISpObjectToken *t = find_token(name);
    if (t) t->Release();
    return t != nullptr;
}
/* the name of the default voice; 0 if SAPI 5 is not there */
int lbsapi_default_voice(wchar_t *buf, int n)
{
    if (!ole_ok()) return 0;
    ISpVoice *v = nullptr;
    int r = 0;
    if (SUCCEEDED(p_CoCreateInstance(AG_CLSID_SpVoice, nullptr, CLSCTX_ALL, AG_IID_ISpVoice, (void **)&v)) && v) {
        ISpObjectToken *t = nullptr;
        if (SUCCEEDED(v->GetVoice(&t)) && t) { r = token_name(t, buf, n); t->Release(); }
        v->Release();
    }
    return r;
}
/* the voices are kept and used again, one for each name (as Agent keeps one for a character): to make a voice
 * loads its engine, about 0.7 s each time (VB6 oracle ag5) */
struct LbVoice { ISpVoice *v; wchar_t name[256]; int busy; long bm[16]; int nbm; };
static LbVoice pool[8];
static void drain(LbVoice *p)
{
    SPEVENT e;
    ULONG got = 0;
    while (p->v && p->v->GetEvents(1, &e, &got) == S_OK && got == 1) {
        if (e.eEventId == SPEI_TTS_BOOKMARK && p->nbm < 16) p->bm[p->nbm++] = (long)e.wParam;
        if (e.elParamType == SPET_LPARAM_IS_STRING || e.elParamType == SPET_LPARAM_IS_POINTER) p_CoTaskMemFree((void *)e.lParam);
        else if (e.elParamType == SPET_LPARAM_IS_TOKEN || e.elParamType == SPET_LPARAM_IS_OBJECT) { if (e.lParam) ((IUnknown *)e.lParam)->Release(); }
        got = 0;
    }
}
/* the language of a voice (LANGID, the first one of its Language attribute); 0 if not known */
int lbsapi_voice_lang(const wchar_t *name)
{
    ISpObjectToken *t = find_token(name);
    if (!t) return 0;
    int r = 0;
    ISpDataKey *k = nullptr;
    if (SUCCEEDED(t->OpenKey(L"Attributes", &k)) && k) {
        WCHAR *d = nullptr;
        if (SUCCEEDED(k->GetStringValue(L"Language", &d)) && d) { r = (int)wcstol(d, nullptr, 16); p_CoTaskMemFree(d); }
        k->Release();
    }
    t->Release();
    return r;
}
/* the text of an error of the system, in the language of the system (as Agent gives it: 0x80070002 ...) */
int lbsapi_sysmsg(long hr, wchar_t *buf, int n)
{
    /* the language of the system first (the Agent server's: Greek on a Greek system with an English UI, VB6 oracle ag5) */
    DWORD f = FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
    DWORD k = FormatMessageW(f, nullptr, (DWORD)hr, GetSystemDefaultLangID(), buf, (DWORD)n, nullptr);
    if (!k) k = FormatMessageW(f, nullptr, (DWORD)hr, 0, buf, (DWORD)n, nullptr);
    if (!k) return 0;
    buf[k < (DWORD)n ? k : (DWORD)n - 1] = 0;
    return 1;
}
/* a voice that speaks a text (XML or not) at once, asynchronously; 0 on failure */
void *lbsapi_speak(const wchar_t *voice, int rate, const wchar_t *text, int xml)
{
    if (!ole_ok()) return nullptr;
    const wchar_t *key = voice ? voice : L"";
    LbVoice *p = nullptr;
    for (LbVoice &q : pool) if (q.v && !q.busy && !_wcsicmp(q.name, key)) { p = &q; break; }
    if (!p) {
        for (LbVoice &q : pool) if (!q.v) { p = &q; break; }
        if (!p) for (LbVoice &q : pool) if (!q.busy) { q.v->Release(); q.v = nullptr; p = &q; break; }
        if (!p) return nullptr;
        ISpVoice *v = nullptr;
        if (FAILED(p_CoCreateInstance(AG_CLSID_SpVoice, nullptr, CLSCTX_ALL, AG_IID_ISpVoice, (void **)&v)) || !v) return nullptr;
        if (ISpObjectToken *t = find_token(voice)) { v->SetVoice(t); t->Release(); }
        ULONGLONG want = SPFEI(SPEI_TTS_BOOKMARK);
        v->SetInterest(want, want);
        p->v = v;
        wcsncpy(p->name, key, 255); p->name[255] = 0;
    }
    drain(p);
    p->nbm = 0;
    p->v->SetRate(rate < -10 ? -10 : rate > 10 ? 10 : rate);
    if (FAILED(p->v->Speak(text, SPF_ASYNC | SPF_PURGEBEFORESPEAK | (xml ? SPF_IS_XML : SPF_IS_NOT_XML), nullptr))) return nullptr;
    p->busy = 1;
    return p;
}
/* where it is: 1 speaking, 2 done, 0 not started; the word, a bookmark reached (0: none), the viseme */
int lbsapi_status(void *h, long *wordpos, long *wordlen, long *bookmark, int *viseme)
{
    LbVoice *p = (LbVoice *)h;
    SPVOICESTATUS st;
    memset(&st, 0, sizeof st);
    *bookmark = 0;
    if (!p || !p->v || FAILED(p->v->GetStatus(&st, nullptr))) return 2;
    drain(p);
    if (p->nbm) { *bookmark = p->bm[0]; memmove(p->bm, p->bm + 1, sizeof(long) * (size_t)--p->nbm); }
    *wordpos = (long)st.ulInputWordPos; *wordlen = (long)st.ulInputWordLen;
    *viseme = (int)st.VisemeId;
    if (p->nbm) return 1;                       /* bookmarks still to give: not done yet */
    return (st.dwRunningState & SPRS_IS_SPEAKING) ? 1 : (st.dwRunningState & SPRS_DONE) ? 2 : 0;
}
void lbsapi_free(void *h)
{
    LbVoice *p = (LbVoice *)h;
    if (!p || !p->v) return;
    p->v->Speak(nullptr, SPF_PURGEBEFORESPEAK, nullptr);
    drain(p);
    p->nbm = 0;
    p->busy = 0;
}

/* ---------------------------------------------------------------- voice input (Phase 17.6): the in-process
 * recognizer of the system with the default audio input, a dynamic grammar of the phrases (as Agent 2 on Windows 7:
 * "Microsoft Speech Recognizer 8.0 for Windows (English - US)", VB6 oracle ag7) */
struct LbReco { ISpRecognizer *r; ISpRecoContext *c; ISpRecoGrammar *g; };
static ISpObjectToken *default_token(const wchar_t *category)
{
    ISpObjectTokenCategory *cat = nullptr;
    if (FAILED(p_CoCreateInstance(AG_CLSID_SpObjectTokenCategory, nullptr, CLSCTX_ALL, AG_IID_ISpObjectTokenCategory, (void **)&cat)) || !cat)
        return nullptr;
    ISpObjectToken *t = nullptr;
    WCHAR *id = nullptr;
    if (SUCCEEDED(cat->SetId(category, FALSE)) && SUCCEEDED(cat->GetDefaultTokenId(&id)) && id) {
        if (SUCCEEDED(p_CoCreateInstance(AG_CLSID_SpObjectToken, nullptr, CLSCTX_ALL, AG_IID_ISpObjectToken, (void **)&t)) && t)
            if (FAILED(t->SetId(nullptr, id, FALSE))) { t->Release(); t = nullptr; }
        p_CoTaskMemFree(id);
    }
    cat->Release();
    return t;
}
/* the name of the recognizer (SRModeID); 0: none */
int lbsapi_sr_name(wchar_t *buf, int n)
{
    if (!ole_ok()) return 0;
    ISpObjectToken *t = default_token(L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Recognizers");
    int r = t ? token_name(t, buf, n) : 0;
    if (t) t->Release();
    return r;
}
static void reco_free(LbReco *p)
{
    if (!p) return;
    if (p->g) { p->g->SetRuleState(nullptr, nullptr, SPRS_INACTIVE); p->g->Release(); }
    if (p->c) p->c->Release();
    if (p->r) { p->r->SetRecoState(SPRST_INACTIVE); p->r->Release(); }
    delete p;
}
/* listens for the phrases (a line each: words, "..." any words). One recognizer is kept for the program and only
 * its grammar changes (a new recognizer for each listening missed the first words: the audio took time to open) */
static LbReco *g_reco;
static void reco_drain(LbReco *p)
{
    SPEVENT e;
    ULONG got = 0;
    while (p->c && p->c->GetEvents(1, &e, &got) == S_OK && got == 1) {
        if (e.elParamType == SPET_LPARAM_IS_STRING || e.elParamType == SPET_LPARAM_IS_POINTER) p_CoTaskMemFree((void *)e.lParam);
        else if ((e.elParamType == SPET_LPARAM_IS_TOKEN || e.elParamType == SPET_LPARAM_IS_OBJECT) && e.lParam) ((IUnknown *)e.lParam)->Release();
        got = 0;
    }
}
void *lbsapi_sr_start(const wchar_t *phrases)
{
    if (!ole_ok()) return nullptr;
    LbReco *p = g_reco;
    if (!p) {
        p = new LbReco();
        memset(p, 0, sizeof *p);
        if (FAILED(p_CoCreateInstance(AG_CLSID_SpInprocRecognizer, nullptr, CLSCTX_ALL, AG_IID_ISpRecognizer, (void **)&p->r)) || !p->r) { reco_free(p); return nullptr; }
        ISpObjectToken *in = default_token(L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\AudioInput");
        if (!in || FAILED(p->r->SetInput(in, TRUE))) { if (in) in->Release(); reco_free(p); return nullptr; }
        in->Release();
        if (FAILED(p->r->CreateRecoContext(&p->c)) || !p->c) { reco_free(p); return nullptr; }
        ULONGLONG want = SPFEI(SPEI_RECOGNITION);
        p->c->SetInterest(want, want);
        if (FAILED(p->c->CreateGrammar(1, &p->g)) || !p->g) { reco_free(p); return nullptr; }
        g_reco = p;
    }
    p->g->SetRuleState(nullptr, nullptr, SPRS_INACTIVE);
    SPSTATEHANDLE top = nullptr;
    if (FAILED(p->g->GetRule(L"agent", 0, SPRAF_TopLevel | SPRAF_Active | SPRAF_Dynamic, TRUE, &top))) return nullptr;
    p->g->ClearRule(top);
    const wchar_t *s = phrases;
    while (s && *s) {
        const wchar_t *e = wcschr(s, L'\n');
        size_t len = e ? (size_t)(e - s) : wcslen(s);
        wchar_t line[1024];
        if (len >= 1024) len = 1023;
        wcsncpy(line, s, len); line[len] = 0;
        /* the words up to "...", then a wildcard: a chain of states */
        SPSTATEHANDLE from = top;
        wchar_t *words[64];
        int nw = 0;
        for (wchar_t *q = line; *q && nw < 64;) {          /* the words of the line */
            while (*q == L' ') *q++ = 0;
            if (!*q) break;
            words[nw++] = q;
            while (*q && *q != L' ') q++;
        }
        for (int k = 0; k < nw; k++) {
            wchar_t *w = words[k], *next = k + 1 < nw ? words[k + 1] : nullptr;
            SPSTATEHANDLE to = nullptr;
            if (next) p->g->CreateNewState(from, &to);
            if (!wcscmp(w, L"...")) p->g->AddRuleTransition(from, to, SPRULETRANS_WILDCARD, 1.0f, nullptr);
            else p->g->AddWordTransition(from, to, w, L" ", SPWT_LEXICAL, 1.0f, nullptr);
            from = to;
        }
        s = e ? e + 1 : nullptr;
    }
    if (FAILED(p->g->Commit(0))) return nullptr;
    reco_drain(p);
    if (FAILED(p->g->SetRuleState(nullptr, nullptr, SPRS_ACTIVE))) return nullptr;
    p->r->SetRecoState(SPRST_ACTIVE);
    return p;
}
/* a phrase heard: 1 (its text, the confidence 0 / 50 / 100: low, normal, high) */
int lbsapi_sr_poll(void *h, wchar_t *buf, int n, int *conf)
{
    LbReco *p = (LbReco *)h;
    if (!p || !p->c) return 0;
    SPEVENT e;
    ULONG got = 0;
    int r = 0;
    while (!r && p->c->GetEvents(1, &e, &got) == S_OK && got == 1) {
        if (e.eEventId == SPEI_RECOGNITION && e.elParamType == SPET_LPARAM_IS_OBJECT && e.lParam) {
            ISpRecoResult *res = (ISpRecoResult *)e.lParam;
            WCHAR *t = nullptr;
            if (SUCCEEDED(res->GetText(SP_GETWHOLEPHRASE, SP_GETWHOLEPHRASE, TRUE, &t, nullptr)) && t) {
                wcsncpy(buf, t, (size_t)n - 1); buf[n - 1] = 0;
                p_CoTaskMemFree(t);
                SPPHRASE *ph = nullptr;
                *conf = 50;
                if (SUCCEEDED(res->GetPhrase(&ph)) && ph) {
                    *conf = ph->Rule.Confidence > 0 ? 100 : ph->Rule.Confidence < 0 ? 0 : 50;
                    p_CoTaskMemFree(ph);
                }
                r = 1;
            }
            res->Release();
        } else if (e.elParamType == SPET_LPARAM_IS_STRING || e.elParamType == SPET_LPARAM_IS_POINTER) p_CoTaskMemFree((void *)e.lParam);
        else if ((e.elParamType == SPET_LPARAM_IS_TOKEN || e.elParamType == SPET_LPARAM_IS_OBJECT) && e.lParam) ((IUnknown *)e.lParam)->Release();
        got = 0;
    }
    return r;
}
void lbsapi_sr_stop(void *h)
{
    LbReco *p = (LbReco *)h;
    if (!p || !p->g) return;
    p->g->SetRuleState(nullptr, nullptr, SPRS_INACTIVE);   /* kept for the next listening */
    reco_drain(p);
}
/* a key held down, wherever the focus is (the listening key of Agent: Scroll Lock) */
int lbsapi_key_down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
}
#endif
