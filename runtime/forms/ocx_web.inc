/* ocx_web.inc - the WebBrowser control (Microsoft Internet Controls, SHDocVwCtl.WebBrowser) of LinBASIC Studio,
 * phase 9.2 (the Application Wizard's frmBrowser and the Web Browser form template). A simple browser on
 * QTextBrowser, as the user decided (2026-11-19): HTML and CSS that Qt shows, no JavaScript, no plugins.
 * Navigate / Navigate2, GoBack, GoForward, GoHome, GoSearch, Refresh, Refresh2, Stop; LocationURL, LocationName,
 * Busy, ReadyState, Type; the events in the order of VB6 with Internet Explorer (oracle VB-TESTS/DEV-9/wb1, Windows
 * 7): BeforeNavigate2 (Cancel), DownloadBegin, CommandStateChange, TitleChange, NavigateComplete2, StatusTextChange,
 * ProgressChange, DownloadComplete, DocumentComplete, NavigateError (HTTP).
 * Pages come from files (file:, paths, \\server\share on Windows), http: and https: (runtime/inet.c, in a thread:
 * the events come from the message loop, as in VB6) and about:blank. A link the user clicks navigates (Flags 0).
 * Phase 34: with libvbweb.so (vbweb.cpp: Qt WebEngine, Linux) the pages are shown by Chromium, with their
 * JavaScript, and Document is a part of MSHTML's DOM (the bridge below: body, all, getElementById, forms, innerHTML
 * as IE writes it, value, click, style, createElement, parentWindow.execScript ...); Navigate2 with PostData and
 * Headers, NavigateError with the HTTP status, NewWindow2 (target=_blank, window.open), QueryStatusWB / ExecWB
 * (print, Save As, zoom), InternetExplorer.Application (CreateObject). Oracle VB-TESTS/DEV-34/w34 (IE, Win7).
 * Without libvbweb.so (or LINBASIC_WEB=simple) the control is the one of QTextBrowser as before.
 * On Windows the WebBrowser of a form is Internet Explorer's own control (the user's decision, Phase 34).
 * Not as Internet Explorer, on purpose:
 *   - GoHome and GoSearch go to about:blank (IE: its home page, go.microsoft.com ...);
 *   - without libvbweb.so Document is Nothing and the pictures of a page come from files only;
 *   - PropertyChange (internal GUIDs of IE) is not raised; DownloadBegin once (IE: twice).
 * Included by ocx.inc.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <QTextBrowser>
#include <QUrl>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QImage>
#include <QRegularExpression>
#include <QTextDocument>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <set>
#ifndef _WIN32
#include <dlfcn.h>
#endif
#include "vbweb.h"

/* ---------------------------------------------------------------- libvbweb.so (Linux) */
static lbweb_create_fn web_factory()
{
    static int tried = 0;
    static lbweb_create_fn fn = nullptr;
#ifndef _WIN32
    if (tried) return fn;
    tried = 1;
    const char *mode = getenv("LINBASIC_WEB");
    if (mode && !strcmp(mode, "simple")) return nullptr;   /* the WebBrowser of QTextBrowser */
    QStringList c;
    if (const char *p = getenv("LINBASIC_VBWEB")) c << QString::fromLocal8Bit(p);
    QString ad = QCoreApplication::applicationDirPath();
    c << ad + "/libvbweb.so" << ad + "/lib/libvbweb.so" << ad + "/../lib/libvbweb.so";
    if (const char *a = getenv("APPDIR")) c << QString::fromLocal8Bit(a) + "/usr/lib/libvbweb.so";
    if (const char *r = getenv("LBVC_RUNTIME")) c << QString::fromLocal8Bit(r) + "/forms/libvbweb.so";
    Dl_info di;                                 /* next to libvbforms.so */
    if (dladdr((void *)&web_factory, &di) && di.dli_fname) c << QFileInfo(QString::fromLocal8Bit(di.dli_fname)).absolutePath() + "/libvbweb.so";
    c << "libvbweb.so";
    for (const QString &p : c) {
        if (p.contains('/') && !QFileInfo::exists(p)) continue;
        void *h = dlopen(QFile::encodeName(p).constData(), RTLD_NOW | RTLD_LOCAL);
        if (!h) { if (getenv("VBRT_TRACE")) fprintf(stderr, "vbweb: %s\n", dlerror()); continue; }
        fn = (lbweb_create_fn)dlsym(h, "lbweb_create");
        if (fn) break;
    }
#endif
    (void)tried;
    return fn;
}

/* the view: the pictures of a page relative to the page, from files */
struct WebView : QTextBrowser {
    QUrl base;
    using QTextBrowser::QTextBrowser;
    QVariant loadResource(int type, const QUrl &name) override
    {
        QUrl u = base.isValid() ? base.resolved(name) : name;
        if (u.isLocalFile()) {
            QFile f(u.toLocalFile());
            if (f.open(QIODevice::ReadOnly)) {
                QByteArray b = f.readAll();
                if (type == QTextDocument::ImageResource) { QImage im; if (im.loadFromData(b)) return im; }
                return b;
            }
        }
        return QVariant();
    }
};


/* the bridge: a script of its own world in every page of the engine. __lbw.run(op, handle, name, args, value)
 * answers a JSON string: {t:'s'|'n'|'b', v}, {t:'z'} null, {t:'u'} undefined, {t:'o', h, c, k} an object (its
 * handle, the TypeName of MSHTML, k: a collection), {t:'x', m} an error. Names come in lower case (VB): the
 * property of that name whatever its case. innerHTML / outerHTML are written as MSHTML writes them (IE 7 mode:
 * tags in capitals, a line break before a block, the id first and the class last, values without quotes when
 * they can). A POST form is sent back to the control (console message \x01lbw:post:) to navigate with its data. */
static const char *const WEB_BRIDGE = R"JS(
(function(){ if (window.__lbw) return;
var objs=[null], map=new Map();
function hid(o){ var i=map.get(o); if(i) return i; objs.push(o); i=objs.length-1; if(!(X().fresh&&X().fresh(o))) map.set(o,i); return i; }
var NOTHING={getelementbyid:1,item:1,nameditem:1,parentelement:1,parentnode:1,firstchild:1,lastchild:1,
  nextsibling:1,previoussibling:1,queryselector:1,body:1,documentelement:1,offsetparent:1,form:1,activeelement:1,
  elementfrompoint:1,createelement:1,appendchild:1,insertbefore:1,removechild:1,replacechild:1,clonenode:1,
  parentwindow:1,document:1,ownerdocument:1,'':1};
var TN={HTMLParagraphElement:'HTMLParaElement',HTMLHeadingElement:'HTMLHeaderElement',HTMLBodyElement:'HTMLBody',
  HTMLElement:'HTMLPhraseElement',HTMLAllCollection:'HTMLElementCollection',HTMLCollection:'HTMLElementCollection',
  HTMLFormControlsCollection:'HTMLElementCollection',HTMLOptionsCollection:'HTMLElementCollection',
  NodeList:'HTMLDOMChildrenCollection',Window:'HTMLWindow2',Document:'HTMLDocument',HTMLDocument:'HTMLDocument',
  CSSStyleDeclaration:'HTMLStyle',CSS2Properties:'HTMLStyle',Text:'HTMLDOMTextNode',Location:'HTMLLocation',
  HTMLTableCellElement:'HTMLTableCell',HTMLTableRowElement:'HTMLTableRow',HTMLUListElement:'HTMLUListElement',
  HTMLLIElement:'HTMLLIElement',HTMLImageElement:'HTMLImg',HTMLDivElement:'HTMLDivElement'};
function X(){ return window.__lbw_ext||{}; }   /* Phase 61: the DHTML host's own rules (mode 11: IE 11) */
function tname(o){ var x=X(); if(x.tname){ var r=x.tname(o); if(r) return r; } var n=o&&o.constructor?o.constructor.name:'Object'; return TN[n]||n; }
function iscoll(o){ if(X().iscoll&&X().iscoll(o)) return true; return o instanceof HTMLCollection||o instanceof NodeList||(typeof HTMLAllCollection!=='undefined'&&o instanceof HTMLAllCollection)||o instanceof HTMLOptionsCollection; }
function wrap(v,nothing){
  if(v===undefined) return {t:'u'};
  if(v===null) return nothing?{t:'o',h:0}:{t:'z'};
  var ty=typeof v;
  if(ty==='string') return {t:'s',v:v};
  if(ty==='number') return {t:'n',v:v};
  if(ty==='boolean') return {t:'b',v:v};
  if(ty==='function') return {t:'s',v:'\n'+v.toString()+'\n'};
  return {t:'o',h:hid(v),c:tname(v),k:iscoll(v)?1:0};
}
function unwrap(a){ if(a&&typeof a==='object'&&'h' in a){ var x=objs[a.h]; return x===undefined?null:x; } return a; }
var keys={};
function key(o,n){
  var c=(o&&o.constructor?o.constructor.name:'')+'|'+n;
  if(c in keys) return keys[c];
  for(var k in o){ if(k.toLowerCase()===n){ keys[c]=k; return k; } }
  return null;
}
var BLOCK={P:1,DIV:1,H1:1,H2:1,H3:1,H4:1,H5:1,H6:1,UL:1,OL:1,LI:1,DL:1,DT:1,DD:1,TABLE:1,THEAD:1,TBODY:1,
  TFOOT:1,TR:1,TD:1,TH:1,FORM:1,BLOCKQUOTE:1,PRE:1,HR:1,ADDRESS:1,CENTER:1,FIELDSET:1,BODY:1,HEAD:1,TITLE:1,
  SCRIPT:1,STYLE:1,META:1,LINK:1,HTML:1,SELECT:1,OPTION:1};
var VOID={AREA:1,BASE:1,BR:1,COL:1,EMBED:1,HR:1,IMG:1,INPUT:1,LINK:1,META:1,PARAM:1,SOURCE:1,TRACK:1,WBR:1};
var BOOL={checked:1,selected:1,disabled:1,readonly:1,multiple:1,noshade:1,nowrap:1,defer:1,ismap:1,compact:1,declare:1,nohref:1};
function esc(s){ return s.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/ /g,'&nbsp;'); }
function attrv(v){ return /^[A-Za-z0-9_\-]+$/.test(v)?v:'"'+v.replace(/"/g,'&quot;')+'"'; }
function ser(n,out){
  if(n.nodeType===3){ var p=n.parentNode&&n.parentNode.tagName; out.push((p==='SCRIPT'||p==='STYLE')?n.data:esc(n.data)); return; }
  if(n.nodeType===8){ out.push('<!--'+n.data+'-->'); return; }
  if(n.nodeType!==1) return;
  var t=n.tagName.toUpperCase();
  if(BLOCK[t]) out.push('\r\n');
  out.push('<'+t);
  var first=[], mid=[], last=[];
  for(var i=0;i<n.attributes.length;i++){ var a=n.attributes[i], nm=a.name.toLowerCase(); (nm==='id'?first:nm==='class'?last:mid).push(a); }
  first.concat(mid,last).forEach(function(a){ out.push(BOOL[a.name.toLowerCase()]?' '+a.name.toUpperCase():' '+a.name+'='+attrv(a.value)); });
  out.push('>');
  if(VOID[t]) return;
  for(var c=n.firstChild;c;c=c.nextSibling) ser(c,out);
  out.push('</'+t+'>');
}
function inner(o){ var out=[]; for(var c=o.firstChild;c;c=c.nextSibling) ser(c,out); return out.join(''); }
function outer(o){ var out=[]; ser(o,out); return out.join(''); }
function item(o,a){
  if(a===undefined||a===null) return o;
  if(typeof a==='number') return o[a]!==undefined?o[a]:null;
  var s=String(a);
  if(/^\d+$/.test(s)) return o[+s]||null;
  if(o.namedItem){ var r=o.namedItem(s); if(r) return r; }
  for(var i=0;i<o.length;i++){ var e=o[i]; if(e&&(e.id===s||e.name===s)) return e; }
  return null;
}
function execScript(code,lang){
  if(lang&&!/^(jscript|javascript|ecmascript)$/i.test(String(lang))) throw new Error('lang');
  var s=document.createElement('script'); s.text=String(code);
  (document.head||document.documentElement).appendChild(s); s.parentNode.removeChild(s); return null;
}
function post(f){   /* a POST of a form: the control sends it, with its BeforeNavigate2 (PostData) */
  var p=[]; new FormData(f).forEach(function(v,k){ p.push(encodeURIComponent(k)+'='+encodeURIComponent(v)); });
  console.log('\u0001lbw:post:'+JSON.stringify({a:f.action,d:p.join('&').replace(/%20/g,'+')}));
}
function get(o,n,args){
  var xg=X().get; if(xg){ var xr=xg(o,n,args); if(xr!==X().SKIP) return xr; }
  switch(n){
  case 'submit': if(o instanceof HTMLFormElement&&(o.method||'').toLowerCase()==='post'){ post(o); return undefined; } break;
  case 'innerhtml': if(o.nodeType===1) return inner(o); break;
  case 'outerhtml': if(o.nodeType===1) return outer(o); break;
  case 'parentwindow': if(o===document) return window; break;
  case 'all': if(o===document) return args.length?item(document.all,args[0]):document.all;
              if(o.nodeType===1){ var a=o.getElementsByTagName('*'); return args.length?item(a,args[0]):a; } break;
  case 'execscript': if(o===window) return execScript(args[0],args[1]); break;
  case 'item': case '': if(iscoll(o)||o===window.frames) return item(o,args.length?args[0]:undefined); break;
  case 'readystate': if(o===document) return document.readyState; break;
  case 'url': if(o===document) return location.protocol==='file:'?'file://'+decodeURIComponent(location.pathname):document.URL; break;
  }
  var k=key(o,n);
  if(k===null){
    if(o.elements){ var r=item(o.elements,n); if(r) return r; }
    if(n in o) k=n; else throw new Error('438');
  }
  var v=o[k];
  if(typeof v==='function') return v.apply(o,args);
  if(args.length&&v&&typeof v==='object'&&('length' in v)) return item(v,args[0]);
  return v;
}
function set(o,n,v){
  var xs=X().set; if(xs&&xs(o,n,v)) return;
  if(n==='innerhtml'){ o.innerHTML=v; return; }
  var k=key(o,n);
  if(k===null){ if(o instanceof CSSStyleDeclaration){ o.setProperty(n,v); return; } k=n; }
  o[k]=v;
}
window.__lbw={ wrap:wrap, unwrap:unwrap, item:item, NOTHING:NOTHING, run:function(op,h,n,a,v){
  try{
    var o=h===-1?document:h===-2?window:objs[h];
    if(o===undefined||o===null) return JSON.stringify({t:'x',m:'70'});   /* (document.all is falsy) */
    var args=(a||[]).map(unwrap), r;
    if(op==='g') r=get(o,n,args);
    else if(op==='s'){ set(o,n,unwrap(v)); return JSON.stringify({t:'u'}); }
    else if(op==='l') r=o.length;
    else if(op==='i') r=o[a[0]];
    return JSON.stringify(wrap(r,NOTHING[n]||op==='i'));
  }catch(e){ if(e&&e.lbnum) return JSON.stringify({t:'x',m:'n',n:e.lbnum,d:e.lbdesc||''});
    return JSON.stringify({t:'x',m:String(e&&e.message||e)}); }
} };
document.addEventListener('submit',function(e){
  var f=e.target; if(!f||(f.method||'').toLowerCase()!=='post') return;
  e.preventDefault();
  post(f);
},true);
})();
)JS";
#include "dhtml_js.inc"

struct OcxWebBrowser;
static std::set<OcxWebBrowser *> web_live;      /* (the DOM objects of a control that is gone fail) */
struct WebObj { OcxWebBrowser *b; int gen; int h; };   /* an object of the DOM: its control, its page, its handle */
static vbvar web_run(OcxWebBrowser *b, int gen, int h, const char *op, const std::string &n, vb_i32 argc, vbvar *argv, vbvar *val);
static void webobj_forget(vbobj o);            /* (the identity cache of a DHTML host's page, Phase 61) */
static void webobj_clear(vbobj o) { webobj_forget(o); delete (WebObj *)o->ext; o->ext = nullptr; }
static vbvar webobj_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    WebObj *w = (WebObj *)vb_oid(o)->ext;
    *found = 1;
    if (!w) { vb_raise(91); return vb_v_empty(); }
    bool set = kind == VBM_LET || kind == VBM_SET;
    std::string n = lower(name);
    if (n == "_newenum") return vb_vtmp(vb_v_obj(o));
    if (set) return web_run(w->b, w->gen, w->h, "s", n, argc - 1, argv, &argv[argc - 1]);
    return web_run(w->b, w->gen, w->h, "g", n, argc, argv, nullptr);
}
static vb_i32 webobj_count(vbobj o)
{
    WebObj *w = (WebObj *)vb_oid(o)->ext;
    if (!w) return 0;
    vbvar r = web_run(w->b, w->gen, w->h, "l", "", 0, nullptr, nullptr);
    vb_i32 k = vb_errpend ? 0 : vb_v2l(r);
    vb_vfree(&r);
    return k;
}
static vbvar webobj_item(vbobj o, vb_i32 i)
{
    WebObj *w = (WebObj *)vb_oid(o)->ext;
    if (!w) return vb_v_obj((vbobj)0);
    vbvar a = vb_v_l(i);
    return web_run(w->b, w->gen, w->h, "i", "", 1, &a, nullptr);
}
/* the class of an object of the DOM: one for each TypeName (HTMLDocument, HTMLBody, HTMLParaElement ...) */
static const vb_class *webobj_class(const QString &tn)
{
    static std::map<QString, vb_class *> all;
    auto it = all.find(tn);
    if (it != all.end()) return it->second;
    vb_class *c = new vb_class{};
    c->name = strdup(tn.toUtf8().constData());
    c->size = (vb_i32)sizeof(vbobjh);
    c->clear = webobj_clear;
    c->defmember = "item";
    c->each_count = webobj_count;
    c->each_item = webobj_item;
    c->fallback = webobj_member;
    all[tn] = c;
    return c;
}
struct OcxWebBrowser : Ocx, LbWebHost {
    struct Entry { QString given; QUrl url; };
    QPointer<WebView> v;                        /* the simple one (QTextBrowser) */
    LbWebEngine *eng = nullptr;                 /* or the engine of libvbweb.so */
    bool ieapp = false;                         /* InternetExplorer.Application (its own window) */
    int docgen = 0;                             /* the page shown: the objects of its DOM */
    double zoom_pending = -1;
    long zoom = 2;                              /* OLECMDID_ZOOM: 0 ... 4 (IE: 2) */
    long ozoom = 100;                           /* OLECMDID_OPTICAL_ZOOM */
    struct Pending { bool on = false; int g = 0; QString given; QUrl u; bool blank = false, err = false, refresh = false; QString page; long flags = 0; } pend;
    Entry cur;                                  /* the page shown (cur.url empty: none yet) */
    std::vector<Entry> back, fwd;
    QString name, status, html, lasttitle;
    bool busy = false, has_doc = false;
    int rs = 0;                                 /* ReadyState: 0 before the first page (oracle wb1: 1 at Load) */
    bool offline = false, silent = false, regbrowser = false, regdrop = true, addressbar = true, menubar = true,
         statusbar = true, fullscreen = false, theater = false, resizable = true;
    long toolbar = 1;
    std::map<QString, QString> props;           /* PutProperty / GetProperty */
    /* Phase 61: the browser of the host of a DHTML Application (dhtml.inc): the bridge in the page's world with its
       synchronous messages (sync_fn), the page given to the engine changed (page_filter: the objects of the pages),
       the pages told before another comes (leaving); the objects of the DOM kept one for each (objs) */
    bool dhtml = false;
    std::function<QString(const QString &)> sync_fn, page_filter;
    std::function<void()> leaving;
    std::function<bool()> defer;                /* (a page's procedure runs: IE navigates after it) */
    std::map<int, vbobj> objs;
    int gen = 0;                                /* the navigation in progress: a newer one stops it */
    void *job = nullptr;
    QTimer *poll = nullptr;
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);

    ~OcxWebBrowser() override
    {
        *alive = false;
        web_live.erase(this);
        if (eng) { eng->set_host(nullptr); delete eng; eng = nullptr; }
        if (job) lbinet_release(job);
        if (poll) { poll->stop(); poll->deleteLater(); }
    }
    QWidget *make(QWidget *parent) override
    {
        web_live.insert(this);
        if (lbweb_create_fn f = web_factory()) eng = f(parent, LBWEB_ABI);
        if (eng) {
            eng->set_host(this);
            if (dhtml) eng->set_sync(QString::fromUtf8(WEB_BRIDGE) + QString::fromUtf8(DH_BRIDGE));   /* (Phase 61) */
            else eng->set_bridge(QString::fromUtf8(WEB_BRIDGE));
            rs = 1;                             /* VB6: ReadyState 1 at Form_Load (oracle wb1) */
            return eng->widget();
        }
        v = new WebView(parent);
        {                                       /* a page as a browser shows it: black on white, whatever the theme */
            QPalette pal = v->palette();
            for (QPalette::ColorGroup g : { QPalette::Active, QPalette::Inactive, QPalette::Disabled }) {
                pal.setColor(g, QPalette::Base, QColor(255, 255, 255));
                pal.setColor(g, QPalette::Text, QColor(0, 0, 0));
                pal.setColor(g, QPalette::Link, QColor(0, 0, 238));
                pal.setColor(g, QPalette::LinkVisited, QColor(85, 26, 139));
            }
            v->setPalette(pal);
            v->setStyleSheet("QTextBrowser { background: #FFFFFF; color: #000000; }");   /* over a dark style sheet */
        }
        v->setOpenLinks(false);
        v->setOpenExternalLinks(false);
        vbobj self = c->self;
        QObject::connect(v, &QTextBrowser::anchorClicked, [self](const QUrl &u) {
            Ctl *x = C(self);
            auto *o = x ? dynamic_cast<OcxWebBrowser *>(x->ocx) : nullptr;
            if (!o) return;
            QUrl t = o->v && o->v->base.isValid() ? o->v->base.resolved(u) : u;
            o->navigate(t.toString(), 0, 0);
        });
        rs = 1;                                 /* VB6: ReadyState 1 at Form_Load (oracle wb1) */
        return v;
    }
    void load(const char *const *p) override
    {
        offline = propn(p, "Offline", 0) != 0;
        silent = propn(p, "Silent", 0) != 0;
        regbrowser = propn(p, "RegisterAsBrowser", 0) != 0;
        regdrop = propn(p, "RegisterAsDropTarget", 1) != 0;
    }

    /* ------------------------------------------------ events */
    int firing = 0;                             /* inside one of its events */
    bool fire(const char *ev, int argc = 0, vbvar *argv = nullptr)
    {
        std::shared_ptr<bool> a = alive;
        firing++;
        fire_ctl(c, ev, argc, argv);
        if (*a) firing--;
        return *a;
    }
    bool ev_s(const char *ev, const QString &s) { vbvar a = vstr(s); bool r = fire(ev, 1, &a); if (r) vb_vfree(&a); return r; }
    bool ev_csc(long cmd, bool on) { vbvar a[2] = { vb_v_l((vb_i32)cmd), vbool(on) }; return fire("commandstatechange", 2, a); }
    bool ev_progress(long p, long m) { vbvar a[2] = { vb_v_l((vb_i32)p), vb_v_l((vb_i32)m) }; return fire("progresschange", 2, a); }
    bool ev_url(const char *ev, const QString &given)
    {
        vbvar a[2] = { vb_v_obj(c->self), vstr(given) };
        bool r = fire(ev, 2, a);
        if (r) vb_vfree(&a[1]);
        return r;
    }
    /* BeforeNavigate2: false when the program cancelled it (or the control is gone) */
    static vbvar bytes_of(const QByteArray &b)
    {
        vbarr a = { 0 };
        vb_adim(&a, 1, VBA_PLAIN, 0, 1, 0, b.size() - 1);
        memcpy(a.data, b.constData(), (size_t)b.size());
        vbvar v = vb_v_arr(&a, VT_UI1);
        vb_afree(&a);
        return v;
    }
    bool before(const QString &given, long flags, bool *gone, const QByteArray &post = QByteArray(), const QString &hdrs = QString())
    {
        vbvar a[7] = { vb_v_obj(c->self), vstr(given), vb_v_l((vb_i32)flags), vstr(QString()),
                       post.isEmpty() ? vb_v_empty() : bytes_of(post),
                       vstr(hdrs), vbool(false) };   /* (Headers: "", as IE: VB6 oracle DEV-26X/objev) */
        *gone = !fire("beforenavigate2", 7, a);
        if (*gone) return false;
        bool cancel = vb_v2l(a[6]) != 0;
        for (int i = 1; i < 7; i++) vb_vfree(&a[i]);   /* not pDisp: the control itself, not a reference of its own */
        return !cancel;
    }
    bool states() { return ev_csc(2, !back.empty()) && ev_csc(1, !fwd.empty()); }

    /* ------------------------------------------------ the address */
    static QUrl to_url(const QString &s, const QUrl &base)
    {
        QString t = s.trimmed();
        if (t.isEmpty()) return QUrl("about:blank");
        if (t.startsWith("\\\\")) {             /* \\server\share\file */
#ifdef _WIN32
            return QUrl::fromLocalFile(t);
#else
            QString r = t.mid(2).replace('\\', '/');
            int sl = r.indexOf('/');
            QUrl u;
            u.setScheme("file");
            u.setHost(sl < 0 ? r : r.left(sl));
            u.setPath(sl < 0 ? QString("/") : r.mid(sl));
            return u;
#endif
        }
        if (t.size() > 2 && t[1] == ':' && (t[2] == '\\' || t[2] == '/')) return QUrl::fromLocalFile(t);   /* C:\ */
#ifndef _WIN32
        if (t.startsWith('/')) return QUrl::fromLocalFile(QString(t).replace('\\', '/'));   /* App.Path & "\x.html" */
#else
        if (t.startsWith('/')) return QUrl::fromLocalFile(t);
#endif
        int i = t.indexOf(':');
        if (i > 1 && !t.left(i).contains('/') && !t.left(i).contains('\\')) {     /* http:, about: ... */
            QUrl u(t);
            if ((u.scheme() == "http" || u.scheme() == "https") && u.path().isEmpty()) u.setPath("/");  /* IE: http://host/ */
            return u;
        }
        if (base.isValid() && !base.isEmpty()) return base.resolved(QUrl(QString(t).replace('\\', '/')));
        if (t.startsWith("www.", Qt::CaseInsensitive)) return to_url("http://" + t, QUrl());
        return QUrl::fromLocalFile(QDir::current().absoluteFilePath(QString(t).replace('\\', '/')));
    }
    static QString url_text(const QUrl &u)
    {
        if (u.scheme() == "about") return u.toString();
        return u.toString(QUrl::FullyEncoded);
    }
    /* the <title> of the page itself, not one of an <svg> in the body (QTextBrowser takes the last <title> it meets:
     * microsoft.com gave the title of a privacy icon, aw26) */
    static QString head_title(const QString &page)
    {
        int body = page.indexOf(QRegularExpression("<body[\\s>]", QRegularExpression::CaseInsensitiveOption));
        QString head = body < 0 ? page : page.left(body);
        QRegularExpression re("<title[^>]*>(.*?)</title>",
                              QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
        auto m = re.match(head);
        if (!m.hasMatch()) return QString();
        QTextDocument d;
        d.setHtml(m.captured(1));                 /* the entities: &amp; &#8211; ... */
        return d.toPlainText().simplified();
    }
    static QString name_of(const QUrl &u, const QString &title)
    {
        if (u.scheme() == "about") return u.toString();
        if (u.scheme() == "file") {             /* VB6: the name of the file (oracle wb1) */
            QString n = QFileInfo(u.path()).fileName();
            return n.isEmpty() ? u.toString() : n;
        }
        return title.isEmpty() ? u.toString() : title;
    }
    static QString decode(const QByteArray &b)
    {
        if (b.startsWith("\xEF\xBB\xBF")) return QString::fromUtf8(b.mid(3));
        if (b.startsWith("\xFF\xFE")) return QString::fromUtf16(reinterpret_cast<const char16_t *>(b.constData() + 2), (b.size() - 2) / 2);
        QString u = QString::fromUtf8(b);
        if (!u.contains(QChar(0xFFFD))) return u;
        return QString::fromLatin1(b);
    }
    static QString error_page(const QString &title, const QString &what)
    {
        QString w = what.toHtmlEscaped(), t = title.toHtmlEscaped();
        return QString("<html><head><title>%1</title></head><body><h2>%1</h2><p>%2</p></body></html>").arg(t, w);
    }
    static QString http_reason(int code)
    {
        switch (code) {
        case 400: return "Bad Request"; case 401: return "Unauthorized"; case 403: return "Forbidden";
        case 404: return "Not Found"; case 405: return "Method Not Allowed"; case 406: return "Not Acceptable";
        case 408: return "Request Timeout"; case 410: return "Gone"; case 500: return "Internal Server Error";
        case 501: return "Not Implemented"; case 502: return "Bad Gateway"; case 503: return "Service Unavailable";
        case 504: return "Gateway Timeout";
        }
        return code >= 500 ? "Server Error" : "Client Error";
    }

    /* ------------------------------------------------ navigating */
    /* mode 0: a new page, 1: back, 2: forward */
    void navigate(const QString &given, long flags, int mode, const QByteArray &post = QByteArray(), const QString &hdrs = QString())
    {
        if (dhtml && defer && defer()) {        /* Phase 61: location.href = ... in a page's procedure: after it */
            std::shared_ptr<bool> a = alive;
            QTimer::singleShot(20, qApp, [this, a, given, flags, mode, post, hdrs]() {
                if (*a) navigate(given, flags, mode, post, hdrs);
            });
            return;
        }
        if (firing) {                           /* Navigate inside one of its events (DocumentComplete): IE starts it
                                                   after the event, BeforeNavigate2 comes later (VB6 oracle objev) */
            std::shared_ptr<bool> a = alive;
            QTimer::singleShot(0, qApp, [this, a, given, flags, mode, post, hdrs]() {
                if (*a) navigate(given, flags, mode, post, hdrs);
            });
            return;
        }
        QUrl u = to_url(given, cur.url);
        bool gone = false;
        if (!before(given, flags, &gone, post, hdrs)) {
            if (!gone) states();                /* Cancel: VB6 tells the commands again (oracle wb1) */
            return;
        }
        stop_job();
        int g = ++gen;
        rs = 1;                                 /* VB6: Busy False, ReadyState 1 when Navigate returns (oracle f_web) */
        std::shared_ptr<bool> a = alive;
        QTimer::singleShot(0, qApp, [this, a, g, given, u, mode, flags, post, hdrs]() {
            if (!*a || g != gen) return;
            busy = true;
            if (!fire("downloadbegin") || g != gen) return;
            if (u.scheme() == "http" || u.scheme() == "https") { fetch(g, given, u, mode, 0, flags, post, hdrs); return; }
            if (u.scheme() == "about") { show(g, given, u, mode, QString(), true, flags); return; }
            if (u.isLocalFile()) {
                QFile f(u.toLocalFile());
                if (f.open(QIODevice::ReadOnly)) { show(g, given, u, mode, decode(f.readAll()), false, flags); return; }
            }
            show(g, given, u, mode, error_page(QString("This page can\u2019t be displayed"), given), false, flags, true);   /* as IE: no NavigateError for a file (oracle wb1) */
        });
    }
    void stop_job()
    {
        if (job) { lbinet_release(job); job = nullptr; }
        if (poll) poll->stop();
    }
    void fetch(int g, const QString &given, const QUrl &u, int mode, int hops, long flags = 0, const QByteArray &post = QByteArray(), const QString &hdrs = QString())
    {
        int https = u.scheme() == "https";
        QString path = u.path(QUrl::FullyEncoded);
        if (path.isEmpty()) path = "/";
        if (u.hasQuery()) path += "?" + u.query(QUrl::FullyEncoded);
        QByteArray body = post;
        if (flags == 64 && body.endsWith('\0')) body.chop(1);   /* (the NUL of a form's PostData: not sent) */
        QString h = hdrs;                       /* the headers of Navigate2, one a line */
        h.replace("\r\n", "\n"); h.replace('\n', "\r\n");
        if (!post.isEmpty() && !h.contains("content-type:", Qt::CaseInsensitive))
            h += "Content-Type: application/x-www-form-urlencoded\r\n";
        job = lbinet_http(nullptr, https, 1, post.isEmpty() ? "GET" : "POST", u.host().toUtf8().constData(), u.port(https ? 443 : 80),
                          path.toUtf8().constData(), u.userName().toUtf8().constData(), u.password().toUtf8().constData(),
                          h.toLatin1().constData(), body.isEmpty() ? nullptr : body.constData(), (int)body.size(), 60, 0, "");
        if (!poll) poll = new QTimer();
        QObject::disconnect(poll, nullptr, nullptr, nullptr);
        std::shared_ptr<bool> a = alive;
        QObject::connect(poll, &QTimer::timeout, [this, a, g, given, u, mode, hops, flags]() {
            if (!*a) return;
            if (g != gen || !job) { if (poll) poll->stop(); return; }
            for (int e; (e = lbinet_event(job)) >= 0;) {}
            if (!lbinet_done(job)) return;
            poll->stop();
            long n = 0;
            const char *b = lbinet_body(job, &n);
            QByteArray body(b ? b : "", (int)n);
            QByteArray hdr(lbinet_headers(job));
            int ok = lbinet_ok(job), code = 0;
            if (hdr.startsWith("HTTP/") && hdr.indexOf(' ') > 0)   /* the HTTP status (lbinet_code is WinINet's error) */
                code = hdr.mid(hdr.indexOf(' ') + 1, 3).toInt();
            lbinet_release(job);
            job = nullptr;
            if (ok && code >= 300 && code < 400 && hops < 5) {      /* a redirection: Location */
                for (const QByteArray &l : hdr.split('\n')) {
                    if (l.toLower().startsWith("location:")) {
                        QUrl to = u.resolved(QUrl(QString::fromLatin1(l.mid(9)).trimmed()));
                        if (to.scheme() == "http" || to.scheme() == "https") { fetch(g, given, to, mode, hops + 1, flags); return; }
                    }
                }
            }
            if (!ok || code >= 400) {
                /* the HTTP status, or INET_E_RESOURCE_NOT_FOUND when there is no answer (oracle w34) */
                vbvar ea[5] = { vb_v_obj(c->self), vstr(given), vstr(QString()), vb_v_l(ok ? code : (vb_i32)0x800C0005), vbool(false) };
                if (!fire("navigateerror", 5, ea) || g != gen) return;
                bool cancel = vb_v2l(ea[4]) != 0;
                for (int i = 1; i < 5; i++) vb_vfree(&ea[i]);
                if (cancel) { busy = false; rs = 4; ev_csc(-1, false); return; }
                show(g, given, u, mode, error_page(ok ? QString("HTTP %1 %2").arg(code).arg(http_reason(code))
                                                     : QString("This page can\u2019t be displayed"), given), false, flags, true);
                return;
            }
            show(g, given, u, mode, decode(body), false, flags);
        });
        poll->start(10);
    }
    /* the page has come: the events of VB6 / IE, in their order (oracle wb1); with the engine the second half
     * (DownloadComplete ... DocumentComplete) waits until the engine shows the page */
    void show(int g, const QString &given, const QUrl &u, int mode, const QString &page, bool blank, long flags = 256, bool err = false)
    {
        if (mode == 1) { fwd.push_back(cur); cur = back.back(); back.pop_back(); }
        else if (mode == 2) { back.push_back(cur); cur = fwd.back(); fwd.pop_back(); }
        else { if (!cur.url.isEmpty()) back.push_back(cur); fwd.clear(); cur = Entry{given, u}; }
        cur.url = u;
        name = name_of(u, QString());
        if (!ev_s("statustextchange", QString()) || g != gen) return;
        if (!states() || g != gen) return;
        if (!ev_csc(-1, false) || g != gen) return;
        /* a link the user (or click) follows: IE tells no name before the title (oracle w34) */
        /* its first title: the name of a file; of an HTTP page the title it already has (or its address), of an
         * HTTP error the title of the page before it (oracle w34) */
        QString first = name;
        if (u.scheme() == "http" || u.scheme() == "https") {
            first = err ? lasttitle : head_title(page);   /* (IE: its address when the page is late, w34b run 1) */
            if (first.isEmpty()) first = name;
        }
        if (flags != 64 && (!ev_s("titlechange", first) || g != gen)) return;
        if (!ev_url("navigatecomplete2", given) || g != gen) return;
        status = "Done";
        if (!ev_s("statustextchange", status) || g != gen) return;
        if (!blank && (!ev_progress(10000, 10000) || g != gen)) return;
        if (!ev_progress(-1, blank ? 0 : 10000) || g != gen) return;
        html = page;
        if (dhtml && leaving) leaving();        /* (Phase 61: Unload, Terminate of the pages that go) */
        if (eng) {
            QString shown = dhtml && page_filter && !blank ? page_filter(page) : page;
            objs.clear();
            pend = Pending();
            pend.on = true; pend.g = g; pend.given = given; pend.u = u; pend.blank = blank; pend.err = err; pend.page = page;
            docgen++;
            eng->show_page(blank ? QByteArray() : shown.toUtf8(), blank ? QUrl("about:blank") : u);
            return;                             /* web_loaded goes on */
        }
        if (v) {
            v->base = u;
            if (blank) v->clear(); else v->setHtml(page);
        }
        QString title = blank ? QString() : head_title(page);
        if (title.isEmpty() && v && !blank) title = v->documentTitle();
        complete(g, given, u, blank, err, title);
    }
    void complete(int g, const QString &given, const QUrl &u, bool blank, bool err, const QString &title)
    {
        name = name_of(u, err ? QString() : title);   /* an error page: its address (oracle w34: HTTP 404) */
        has_doc = true;
        busy = false;
        rs = 3;
        if (!fire("downloadcomplete") || g != gen) return;
        lasttitle = blank ? u.toString() : title.isEmpty() ? name : title;
        if (!ev_s("titlechange", lasttitle) || g != gen) return;
        if (!blank && (!ev_progress(10000, 10000) || g != gen)) return;
        rs = 4;                                 /* about:blank too (oracle f_web) */
        if (!ev_url("documentcomplete", given) || g != gen) return;
        if (!ev_csc(-1, false) || g != gen) return;
        ev_progress(0, 0);
    }

    /* ------------------------------------------------ the engine (LbWebHost) */
    void web_loaded(bool) override
    {
        if (!pend.on) return;
        Pending p = pend;
        pend.on = false;
        std::shared_ptr<bool> a = alive;
        QTimer::singleShot(0, qApp, [this, a, p]() {   /* (out of the engine's signal) */
            if (!*a) return;
            QString title = p.blank ? QString() : head_title(p.page);
            if (p.refresh) { if (!p.blank) ev_s("titlechange", title.isEmpty() ? name : title); return; }
            if (p.g != gen) return;
            complete(p.g, p.given, p.u, p.blank, p.err, title);
        });
    }
    bool web_navigate(const QUrl &u, int type) override
    {
        /* LinkClicked 0, FormSubmitted 2, BackForward 3, Reload 4, Other (script) 5: the control navigates, with
           its events (a link: Flags 64, as IE, oracle w34); its address as IE gives it: a path for a file */
        std::shared_ptr<bool> a = alive;
        QString given = u.isLocalFile() ? QDir::toNativeSeparators(u.toLocalFile()) : url_text(u);
        if (type == 4) { QTimer::singleShot(0, qApp, [this, a]() { if (*a) refresh(); }); return false; }
        if (type == 3) return false;
        long flags = type == 0 || type == 2 ? 64 : 256;
        QString hd = flags == 64 ? referer() : QString();
        QTimer::singleShot(0, qApp, [this, a, given, flags, hd]() { if (*a) navigate(given, flags, 0, QByteArray(), hd); });
        return false;
    }
    LbWebEngine *web_new_window() override
    {
        /* NewWindow2 (ppDisp, Cancel): Cancel = True stops it; ppDisp set to another WebBrowser: the page goes
           there; else a window of its own (as IE opens one) */
        vbvar ea[2] = { vb_v_obj((vbobj)0), vbool(false) };
        if (!fire("newwindow2", 2, ea)) return nullptr;
        bool cancel = vb_v2l(ea[1]) != 0;
        LbWebEngine *to = nullptr;
        if (!cancel && ea[0].vt == VT_DISPATCH && ea[0].u.o) {
            vbobj t = vb_oid(ea[0].u.o);
            if (t && t->cls && t->cls->fallback == ctl_member) {
                Ctl *x = (Ctl *)t->ext;
                auto *o = x ? dynamic_cast<OcxWebBrowser *>(x->ocx) : nullptr;
                if (o && o->eng) to = o->eng;
            }
        }
        vb_vfree(&ea[0]); vb_vfree(&ea[1]);
        if (cancel) return nullptr;
        if (to) return to;
        if (lbweb_create_fn f = web_factory()) {   /* a window of its own, as Internet Explorer opens */
            LbWebEngine *e = f(nullptr, LBWEB_ABI);
            if (!e) return nullptr;
            QWidget *w = e->widget();
            w->setAttribute(Qt::WA_DeleteOnClose);
            w->resize(800, 600);
            w->show();
            return e;
        }
        return nullptr;
    }
    /* the Referer IE tells in Headers of a link or a form of an HTTP page (none of a file: oracle w34, w34b) */
    QString referer()
    {
        if (cur.url.scheme() != "http" && cur.url.scheme() != "https") return QString();
        return "Referer: " + url_text(cur.url) + "\r\n";
    }
    QString web_sync(const QString &m) override { return sync_fn ? sync_fn(m) : QString(); }   /* (Phase 61) */
    void web_message(const QString &m) override
    {
        if (!m.startsWith("post:")) return;     /* a POST form: navigate with its data */
        QJsonObject o = QJsonDocument::fromJson(m.mid(5).toUtf8()).object();
        QUrl u(o.value("a").toString());
        QString given = u.isLocalFile() ? QDir::toNativeSeparators(u.toLocalFile()) : url_text(u);
        /* IE: PostData ends with a NUL; Headers: the Referer of an HTTP page, the Content-Type (oracle w34b) */
        navigate(given, 64, 0, o.value("d").toString().toUtf8() + QByteArray(1, '\0'),
                 referer() + "Content-Type: application/x-www-form-urlencoded\r\n");
    }
    void refresh()
    {
        if (!has_doc || html.isEmpty()) { ev_csc(-1, false); return; }
        if (cur.url.isLocalFile()) {            /* a file: as it is now */
            QFile f(cur.url.toLocalFile());
            if (f.open(QIODevice::ReadOnly)) html = decode(f.readAll());
        }
        if (eng) {
            pend = Pending();
            pend.on = true; pend.refresh = true; pend.page = html; pend.g = gen;
            docgen++;
            eng->show_page(html.toUtf8(), cur.url);
        } else if (v) {
            v->setHtml(html);
            std::shared_ptr<bool> a = alive;
            QString t = head_title(html);
            QTimer::singleShot(0, qApp, [this, a, t]() { if (*a) ev_s("titlechange", t.isEmpty() ? name : t); });
        }
        ev_csc(-1, false);                      /* VB6: this, then its title (oracle wb1 step 7, w34) */
    }
    vbvar document()
    {
        if (!eng || !has_doc) return vb_v_obj((vbobj)0);
        vbobj o = vb_onew(webobj_class("HTMLDocument"));
        o->ext = new WebObj{ this, docgen, -1 };
        return vb_vtmp(vb_v_obj(o));
    }
    /* IOleCommandTarget of IE: OLECMDF_SUPPORTED | ENABLED for what a page has (oracle w34) */
    long query_status(long cmd)
    {
        switch (cmd) {
        case 19: return 0;                      /* OLECMDID_ZOOM: 0 in the WebBrowser of IE (oracle w34) */
        case 4: case 6: case 7: case 8: case 22: case 23: case 17: case 12: case 63:
            return has_doc ? 3 : 1;
        }
        return has_doc ? 1 : 0;
    }
    vbvar exec_wb(vb_i32 argc, vbvar *argv)
    {
        long cmd = arg_l(argc, argv, 0, 0), opt = arg_l(argc, argv, 1, 0);
        vbvar in = argc > 2 ? argv[2] : vb_v_empty();
        bool has_in = in.vt != VT_EMPTY && in.vt != VT_NULL && in.vt != VT_ERROR;
        auto out = [&](vbvar v) { if (argc > 3) vb_vset(&argv[3], v); };   /* pvaOut (ByRef) */
        std::shared_ptr<bool> a = alive;
        switch (cmd) {
        case 19:                                /* OLECMDID_ZOOM: 0 ... 4, the size of the text (later: as IE) */
            if (has_in) {
                long z = vb_v2l(in);
                if (z < 0 || z > 4) { vb_raise(5); return vb_v_empty(); }
                static const double f[] = { 0.7, 0.85, 1.0, 1.15, 1.3 };
                double zf = f[z];
                QTimer::singleShot(0, qApp, [this, a, z, zf]() { if (!*a) return; zoom = z; if (eng) eng->set_zoom(zf); });
            }
            out(vb_v_l((vb_i32)zoom));
            return vb_v_empty();
        case 63:                                /* OLECMDID_OPTICAL_ZOOM: percent */
            if (has_in) { ozoom = vb_v2l(in); if (eng) eng->set_zoom(ozoom / 100.0); }
            out(vb_v_l((vb_i32)ozoom));
            return vb_v_empty();
        case 6: case 7:                         /* print, print preview */
            if (eng && has_doc) eng->print(opt != 2);
            return vb_v_empty();
        case 4: {                               /* Save As */
            if (!eng || !has_doc) return vb_v_empty();
            QString path = has_in ? qs(vb_v2s(in)) : QString();
            if (path.isEmpty() || opt != 2)
                path = QFileDialog::getSaveFileName(nullptr, "Save Webpage", path.isEmpty() ? name : path,
                                                    "Webpage, complete (*.htm;*.html);;All Files (*.*)");
            if (!path.isEmpty()) eng->save(path);
            return vb_v_empty();
        }
        case 22: refresh(); return vb_v_empty();
        case 23: if (eng) eng->stop(); return vb_v_empty();
        case 17: if (eng && has_doc) eng->js("document.execCommand('selectAll')", 0, nullptr); return vb_v_empty();
        case 12: if (eng && has_doc) eng->js("document.execCommand('copy')", 0, nullptr); return vb_v_empty();
        }
        return vb_v_empty();
    }

    vbvar failed(const char *method)
    {
        vb_raise_full((vb_i32)0x80004005, vs(QString("WebBrowser")),
                      vs(QString("Method '%1' of object 'IWebBrowser2' failed").arg(method)));
        return vb_v_empty();
    }

    vbvar member(const std::string &n, vb_i32 kind, bool set, vbvar val, vb_i32 argc, vbvar *argv, int *found) override
    {
        (void)kind;
        auto flag = [&](bool &f) -> vbvar {
            if (!set) return vbool(f);
            f = vb_v2l(val) != 0;
            return vb_v_empty();
        };
        if (set && (n == "locationurl" || n == "locationname" || n == "busy" || n == "readystate" || n == "type" ||
                    n == "document" || n == "hwnd")) {
            vb_raise(383);                      /* read-only */
            return vb_v_empty();
        }
        if (n == "lbdefault") {                 /* the default property: IWebBrowser2.Name (VarType 8 of pDisp in the
                                                   events, VB6 oracle DEV-26X/objev) */
            if (set) { vb_raise(383); return vb_v_empty(); }
            return vstr(QString("Microsoft Web Browser Control"));
        }
        if (n == "navigate" || n == "navigate2") {
            if (argc < 1) { vb_raise(449); return vb_v_empty(); }
            QString u = qs(vb_v2s(argv[0]));
            if (vb_errpend) return vb_v_empty();
            QByteArray post;                     /* Navigate2 url, Flags, TargetFrameName, PostData, Headers */
            if (argc > 3 && (argv[3].vt & VT_ARRAY) && argv[3].u.a) {
                vbarr *pa = argv[3].u.a;
                if (pa->data && pa->nd == 1) post = QByteArray((const char *)pa->data, (int)pa->n * (int)pa->esz);
            } else if (argc > 3 && argv[3].vt == VT_BSTR) post = qs(argv[3].u.s).toLatin1();
            QString hdrs = argc > 4 && argv[4].vt != VT_ERROR && argv[4].vt != VT_EMPTY ? qs(vb_v2s(argv[4])) : QString();
            if (vb_errpend) return vb_v_empty();
            navigate(u, 256 | (given(argc, argv, 1) ? arg_l(argc, argv, 1) : 0), 0, post, hdrs);   /* Flags 0: 256 (oracle w34) */
            return vb_v_empty();
        }
        if (n == "goback" || n == "goforward") {
            bool b = n == "goback";
            if (b ? back.empty() : fwd.empty()) {
                states();                       /* VB6 tells the commands, then fails (oracle wb1 step 4) */
                return failed(b ? "GoBack" : "GoForward");
            }
            navigate((b ? back.back() : fwd.back()).given, 320, b ? 1 : 2);
            return vb_v_empty();
        }
        if (n == "gohome" || n == "gosearch") { navigate("about:blank", 256, 0); return vb_v_empty(); }
        if (n == "refresh" || n == "refresh2") { refresh(); return vb_v_empty(); }
        if (n == "stop") {
            if (job || busy) { ++gen; stop_job(); pend.on = false; if (eng) eng->stop(); busy = false; rs = has_doc ? 4 : 1; }
            ev_csc(-1, false);                  /* oracle wb1 step 9 */
            return vb_v_empty();
        }
        if (n == "locationurl") return vstr(cur.url.isEmpty() ? QString() : url_text(cur.url));
        if (n == "locationname") return vstr(cur.url.isEmpty() ? QString() : name);
        if (n == "busy") return vbool(busy);
        if (n == "readystate") return vb_v_l(rs);
        if (n == "type") { if (!has_doc) return failed("Type"); return vstr(QString("HTML Document")); }
        if (n == "document") return document();
        if (n == "application" || n == "container" || n == "parent") return vb_v_obj((vbobj)0);
        if (n == "toplevelcontainer") return vbool(false);
        if (n == "hwnd") return vb_v_l(0);
        if (n == "statustext") {
            if (!set) return vstr(status);
            status = qs(vb_v2s(val));
            return vb_v_empty();
        }
        if ((n == "offline" || n == "silent") && !has_doc && rs == 1 && !ieapp) rs = 4;   /* (IE: its blank page is there then,
                                                   oracle w34 Form_Load) */
        if (n == "offline") return flag(offline);
        if (n == "silent") return flag(silent);
        if (n == "registerasbrowser") return flag(regbrowser);
        if (n == "registerasdroptarget") return flag(regdrop);
        if (n == "addressbar") return flag(addressbar);
        if (n == "menubar") return flag(menubar);
        if (n == "statusbar") return flag(statusbar);
        if (n == "fullscreen") return flag(fullscreen);
        if (n == "theatermode") return flag(theater);
        if (n == "resizable") return flag(resizable);
        if (n == "toolbar") {
            if (!set) return vb_v_l((vb_i32)toolbar);
            toolbar = vb_v2l(val);
            return vb_v_empty();
        }
        if (n == "putproperty") {
            if (argc < 2) { vb_raise(449); return vb_v_empty(); }
            props[qs(vb_v2s(argv[0])).toLower()] = qs(vb_v2s(argv[1]));
            return vb_v_empty();
        }
        if (n == "getproperty") {
            if (argc < 1) { vb_raise(449); return vb_v_empty(); }
            auto it = props.find(qs(vb_v2s(argv[0])).toLower());
            return it == props.end() ? vb_v_empty() : vstr(it->second);
        }
        if (n == "execwb") return exec_wb(argc, argv);
        if (n == "querystatuswb") return vb_v_l((vb_i32)query_status(arg_l(argc, argv, 0, 0)));
        if (n == "showbrowserbar" || n == "quit" || n == "clienttowindow") return vb_v_empty();
        *found = 0;
        return vb_v_empty();
    }
};
static Ocx *new_webbrowser() { return new OcxWebBrowser; }
static void webobj_forget(vbobj o)
{
    WebObj *w = (WebObj *)o->ext;
    if (!w || !web_live.count(w->b) || !w->b->dhtml) return;
    auto it = w->b->objs.find(w->h);
    if (it != w->b->objs.end() && it->second == o) w->b->objs.erase(it);
}

/* ---------------------------------------------------------------- the DOM: a call of the bridge */
static QJsonValue web_json(vbvar v)
{
    switch (v.vt) {
    case VT_EMPTY: case VT_NULL: case VT_ERROR: return QJsonValue();
    case VT_BSTR: return qs(v.u.s);
    case VT_BOOL: return v.u.i != 0;
    case VT_I2: case VT_I4: case VT_UI1: case VT_R4: case VT_R8: case VT_CY: case VT_DECIMAL: case VT_DATE:
        return vb_v2d(v);
    case VT_DISPATCH: {
        vbobj o = v.u.o ? vb_oid(v.u.o) : nullptr;
        if (o && o->cls && o->cls->fallback == webobj_member && o->ext) { QJsonObject j; j["h"] = ((WebObj *)o->ext)->h; return j; }
        return QJsonValue();
    }
    }
    return qs(vb_v2s(v));
}
static vbvar web_run(OcxWebBrowser *b, int gen, int h, const char *op, const std::string &n, vb_i32 argc, vbvar *argv, vbvar *val)
{
    if (!web_live.count(b) || !b->eng || gen != b->docgen) { vb_raise(70); return vb_v_empty(); }   /* Permission denied */
    QJsonArray a;
    for (vb_i32 i = 0; i < argc; i++) a.append(vb_ismissing(argv[i]) ? QJsonValue() : web_json(argv[i]));
    QJsonArray call;
    call.append(QString(op)); call.append(h); call.append(QString::fromStdString(n)); call.append(a);
    call.append(val ? web_json(*val) : QJsonValue());
    bool ok = false;
    vbweb_waiting++;                            /* (the engine: the bridge's world, or the page's own request: Phase 61) */
    QString r = b->eng->run(QString::fromUtf8(QJsonDocument(call).toJson(QJsonDocument::Compact)), &ok);
    vbweb_waiting--;
    if (!web_live.count(b)) { vb_raise(70); return vb_v_empty(); }
    QJsonObject j = QJsonDocument::fromJson(r.toUtf8()).object();
    QString t = j.value("t").toString();
    if (!ok || t.isEmpty()) { vb_raise_full((vb_i32)0x80004005, vs(QString()), vs(QString("Method '~' of object '~' failed"))); return vb_v_empty(); }
    if (t == "s") return vstr(j.value("v").toString());
    if (t == "b") return vbool(j.value("v").toBool());
    if (t == "n") {
        double d = j.value("v").toDouble();
        if (d == (double)(vb_i32)d) return vb_v_l((vb_i32)d);
        return vb_v_d(d);
    }
    if (t == "z") return vb_v_null();
    if (t == "u") return vb_v_empty();
    if (t == "o") {
        int oh = j.value("h").toInt();
        if (!oh) return vb_v_obj((vbobj)0);
        QString cn = j.value("c").toString();
        bool keep = b->dhtml && cn != "DispCEventObj";   /* Phase 61: one object for one of the page (Is: IE's identity;
                                                           an event object is a new one each time, as IE 11 gives) */
        if (keep) {
            auto it = b->objs.find(oh);
            if (it != b->objs.end() && it->second && it->second->ext && ((WebObj *)it->second->ext)->gen == gen) {
                vb_oaddref(it->second);
                return vb_vtmp(vb_v_obj(it->second));
            }
        }
        vbobj o = vb_onew(webobj_class(cn));
        o->ext = new WebObj{ b, gen, oh };
        if (keep) b->objs[oh] = vb_oid(o);
        return vb_vtmp(vb_v_obj(o));
    }
    QString m = j.value("m").toString();
    if (m == "n") {                             /* an error of IE the bridge gives (Phase 61: navigate "x.htm" ...) */
        vb_raise_full((vb_i32)j.value("n").toDouble(), vs(QString()), vs(j.value("d").toString()));
        return vb_v_empty();
    }
    if (m == "438") { vb_raise(438); return vb_v_empty(); }
    if (m == "70" || m == "bridge") { vb_raise(70); return vb_v_empty(); }
    vb_raise_full((vb_i32)0x80020101, vs(QString()), vs(QString("Could not complete the operation due to error 80020101.")));
    return vb_v_empty();
}

/* ---------------------------------------------------------------- InternetExplorer.Application (Linux) */
/* CreateObject("InternetExplorer.Application"): a window of its own with the WebBrowser of LinBASIC Studio, hidden
 * until Visible = True; the members of IWebBrowser2 (oracle w34: ReadyState 0 and Document failing before the first
 * page, Busy, LocationName, LocationURL, Document, Silent, ToolBar 1, StatusBar False, Quit) */
struct IeApp {
    QPointer<QWidget> win;
    OcxWebBrowser *b = nullptr;
    Ctl *ctl = nullptr;
    bool visible = false, statusbar = false, quit = false, started = false;
};
static void ieapp_quit(IeApp *a)
{
    if (a->quit) return;
    a->quit = true;
    if (a->b) { delete a->b; a->b = nullptr; }
    if (a->win) { a->win->hide(); a->win->deleteLater(); }
    delete a->ctl; a->ctl = nullptr;
}
static void ieapp_clear(vbobj o)
{
    IeApp *a = (IeApp *)o->ext;
    if (a) { ieapp_quit(a); delete a; }
    o->ext = nullptr;
}
static vbvar ieapp_member(vbobj o, const char *name, vb_i32 kind, vb_i32 argc, vbvar *argv, int *found)
{
    IeApp *a = (IeApp *)vb_oid(o)->ext;
    *found = 1;
    std::string n = lower(name);
    bool set = kind == VBM_LET || kind == VBM_SET;
    vbvar val = set && argc > 0 ? argv[argc - 1] : vb_v_empty();
    if (!a || a->quit) {                        /* after Quit: the server is gone (RPC_E_DISCONNECTED) */
        vb_raise_full((vb_i32)0x80010108, vs(QString()), vs(QString("Automation error\nThe object invoked has disconnected from its clients.")));
        return vb_v_empty();
    }
    if (n == "quit") { ieapp_quit(a); return vb_v_empty(); }
    if (n == "visible") {
        if (!set) return vbool(a->visible);
        a->visible = vb_v2l(val) != 0;
        if (a->win) a->win->setVisible(a->visible);
        return vb_v_empty();
    }
    if (n == "statusbar") { if (!set) return vbool(a->statusbar); a->statusbar = vb_v2l(val) != 0; return vb_v_empty(); }
    if (n == "name") return vstr(QString("Internet Explorer"));
    if (n == "fullname") return vstr(QString("C:\\Program Files\\Internet Explorer\\IEXPLORE.EXE"));
    if (n == "path") return vstr(QString("C:\\Program Files\\Internet Explorer\\"));
    if (n == "hwnd") return vb_v_l(a->win ? (vb_i32)a->win->winId() : 0);
    if (n == "readystate" && !a->started) return vb_v_l(0);   /* before the first page (oracle w34) */
    if ((n == "document" || n == "type") && !a->b->has_doc) {
        vb_raise_full((vb_i32)0x80004005, vs(QString()), vs(QString("Method '~' of object '~' failed")));
        return vb_v_empty();
    }
    if (n == "navigate" || n == "navigate2") a->started = true;
    if (n == "left" || n == "top" || n == "width" || n == "height") {
        QWidget *w = a->win;
        if (!w) return vb_v_l(0);
        if (!set) return vb_v_l(n == "left" ? w->x() : n == "top" ? w->y() : n == "width" ? w->width() : w->height());
        long x = vb_v2l(val);
        if (n == "left") w->move((int)x, w->y()); else if (n == "top") w->move(w->x(), (int)x);
        else if (n == "width") w->resize((int)x, w->height()); else w->resize(w->width(), (int)x);
        return vb_v_empty();
    }
    vbvar r = a->b->member(n, kind, set, val, set ? argc - 1 : argc, argv, found);
    if (n == "locationname" && a->started && !a->b->has_doc) return r;
    return r;
}
static const vb_class *ieapp_class()
{
    static vb_class c{};
    if (!c.name) { c.name = "IWebBrowser2"; c.size = (vb_i32)sizeof(vbobjh); c.clear = ieapp_clear; c.fallback = ieapp_member; }
    return &c;
}
static vbobj ieapp_create(const char *low)
{
    if (strcmp(low, "internetexplorer.application")) return nullptr;
    ensure_app();
    vbobj o = vb_onew(ieapp_class());
    IeApp *a = new IeApp;
    o->ext = a;
    a->win = new QWidget();
    a->win->setWindowTitle("Internet Explorer");
    a->win->resize(1000, 700);
    auto *lay = new QVBoxLayout(a->win);
    lay->setContentsMargins(0, 0, 0, 0);
    a->ctl = new Ctl();
    a->ctl->self = o;                           /* (no form: its events go nowhere, as CreateObject's) */
    a->b = new OcxWebBrowser;
    a->b->c = a->ctl;
    a->b->ieapp = true;
    a->b->toolbar = 1;
    QWidget *w = a->b->make(a->win);
    if (w) lay->addWidget(w);
    a->b->rs = 0;
    return o;
}
