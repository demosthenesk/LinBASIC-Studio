/* dhtml_js.inc - Phase 61: the part of the bridge (ocx_web.inc WEB_BRIDGE) the host of a DHTML Application adds
 * (dhtml.inc): the page's synchronous messages (__lbsync: the server of vbweb.cpp), the objects of the pages
 * (__lbdh_new, written after each <object> of a page of the program), the events of the elements, the document and
 * the window into the program (a Function that returns False: preventDefault), and the DOM as Internet Explorer 11
 * shows it to VB6's DHTML pages (document mode 11, oracle VB-TESTS/DEV-61 t1 - t4): the TypeNames, document.all
 * with the comments ("!"), Options = the SELECT itself, currentStyle, document.selection, documentMode,
 * bgColor as #rrggbb, style.textDecorationUnderline ..., FireEvent / createEventObject, window.navigate (a relative
 * address: Access is denied), innerHTML / outerHTML as IE 11 writes them (attributes by name), cookies of the host
 * (file pages: Chromium keeps none).
 * Included by ocx_web.inc.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
static const char *const DH_BRIDGE = R"JS(
(function(){ var W=window.__lbw; if(!W||W.dh) return; W.dh=1;
function sync1(s){ var x=new XMLHttpRequest(); x.open('POST',window.__lbsyncurl,false);
  x.setRequestHeader('Content-Type','text/plain;charset=UTF-8'); x.send(s); return x.responseText; }
function sync(m){ var r=sync1('m:'+m);
  while(r.charAt(0)==='c'){ var c=JSON.parse(r.substr(2)); r=sync1('r:'+W.run(c[0],c[1],c[2],c[3],c[4])); }
  return r.substr(2); }
W.sync=sync;
window.__lbdh_new=function(clsid,id){ sync(JSON.stringify({k:'new',c:clsid,id:id})); };
function target(t){ return t==='document'?document:t==='basewindow'?window:document.getElementById(t); }
var later={};
function listen(tok,t,ev){
  var o=target(t); if(!o) return false;
  o.addEventListener(ev.substr(2),function(e){
    if(o===document&&ev==='onreadystatechange'&&document.readyState==='interactive') return;   /* (IE 11: already) */
    var go=function(){ var r=sync(JSON.stringify({k:'ev',p:tok,t:t,e:ev})); if(r==='0'){ e.preventDefault(); } };
    /* (Phase 61b) focus / blur the code caused: after its procedure, as IE 11 raises them */
    if(W.dhq&&/^(focus|blur|focusin|focusout)$/.test(e.type)){ W.dhq.push(go); return; }
    go();
  },false);
  return true;
}
/* the handlers of a page: those whose element is not there yet (after the object) when the page has come */
window.__lbw_bind=function(tok,defs){
  var rest=[];
  String(defs).split('\n').forEach(function(l){ if(!l) return; var p=l.split('|'); if(!listen(tok,p[0],p[1])) rest.push(l); });
  if(rest.length&&!later[tok]){
    later[tok]=1;
    var again=function(){ rest.forEach(function(l){ var p=l.split('|'); listen(tok,p[0],p[1]); }); };
    if(document.readyState==='loading') document.addEventListener('DOMContentLoaded',again,{once:true,capture:true});
    else again();
  }
  return rest.length;
};
/* ---------------------------------------------------------------- IE 11 */
var SKIP={}, MODE11=1;
var TN={Document:'HTMLDocument',HTMLDocument:'HTMLDocument',Window:'HTMLWindow2',HTMLBodyElement:'HTMLBody',
  HTMLParagraphElement:'HTMLParaElement',HTMLElement:'HTMLPhraseElement',HTMLHeadingElement:'HTMLHeaderElement',
  HTMLImageElement:'HTMLImg',HTMLTableElement:'HTMLTable',HTMLTableRowElement:'HTMLTableRow',
  HTMLTableCellElement:'HTMLTableCell',HTMLTableSectionElement:'HTMLTableSection',HTMLIFrameElement:'HTMLIFrame',
  HTMLPreElement:'HTMLBlockElement',HTMLQuoteElement:'HTMLBlockElement',HTMLCollection:'DispHTMLElementCollection',
  HTMLAllCollection:'DispHTMLElementCollection',HTMLFormControlsCollection:'JScriptTypeInfo',NodeList:'JScriptTypeInfo',
  NamedNodeMap:'JScriptTypeInfo',HTMLOptionsCollection:'HTMLSelectElement',CSSStyleDeclaration:'DispHTMLStyle',
  CSS2Properties:'DispHTMLStyle',StyleSheetList:'DispHTMLStyleSheetsCollection',Text:'DispHTMLDOMTextNode',
  Comment:'DispHTMLCommentElement',Location:'DispHTMLLocation',Navigator:'DispHTMLNavigator',
  Selection:'IHTMLSelectionObject',Screen:'DispHTMLScreen',History:'DispHTMLHistory',Attr:'DispHTMLDOMAttribute'};
var EVT=/Event$/;
/* the DISPIDs of the properties of the attributes (mingw-w64's mshtmdid.h; tools/p61/mkattrs.py): IE 11's order */
var DISP={"*":{"setattribute":-2147417611,"getattribute":-2147417610,"removeattribute":-2147417609,"class":-2147417111,"id":-2147417110,"tagname":-2147417108,"parentelement":-2147418104,"style":-2147418038,"document":-2147417094,"title":-2147418043,"language":-2147413012,"scrollintoview":-2147417093,"contains":-2147417092,"sourceindex":-2147417088,"recordnumber":-2147417087,"lang":-2147413103,"offsetleft":-2147417104,"offsettop":-2147417103,"offsetwidth":-2147417102,"offsetheight":-2147417101,"offsetparent":-2147417100,"innerhtml":-2147417086,"innertext":-2147417085,"outerhtml":-2147417084,"outertext":-2147417083,"insertadjacenthtml":-2147417082,"insertadjacenttext":-2147417081,"parenttextedit":-2147417080,"istextedit":-2147417078,"click":-2147417079,"filters":-2147417077,"tostring":-2147417076,"children":-2147417075,"all":-2147417074,"scopename":-2147417073,"setcapture":-2147417072,"releasecapture":-2147417071,"componentfrompoint":-2147417070,"doscroll":-2147417069,"currentstyle":-2147417105,"getclientrects":-2147417068,"getboundingclientrect":-2147417067,"setexpression":-2147417608,"getexpression":-2147417607,"removeexpression":-2147417606,"tabindex":-2147418097,"focus":-2147416112,"accesskey":-2147416107,"blur":-2147416110,"addfilter":-2147416095,"removefilter":-2147416094,"clientheight":-2147416093,"clientwidth":-2147416092,"clienttop":-2147416091,"clientleft":-2147416090,"attachevent":-2147417605,"detachevent":-2147417604,"readystate":-2147412996,"dir":-2147412995,"createcontrolrange":-2147417056,"scrollheight":-2147417055,"scrollwidth":-2147417054,"scrolltop":-2147417053,"scrollleft":-2147417052,"clearattributes":-2147417050,"mergeattributes":-2147417049,"insertadjacentelement":-2147417043,"applyelement":-2147417047,"getadjacenttext":-2147417042,"replaceadjacenttext":-2147417041,"canhavechildren":-2147417040,"addbehavior":-2147417032,"removebehavior":-2147417031,"runtimestyle":-2147417048,"behaviorurns":-2147417030,"tagurn":-2147417029,"readystatevalue":-2147417028,"getelementsbytagname":-2147417027,"ismultiline":-2147417015,"canhavehtml":-2147417014,"inflateblock":-2147417012,"setactive":-2147417011,"contenteditable":-2147412950,"iscontenteditable":-2147417010,"hidefocus":-2147412949,"disabled":-2147418036,"isdisabled":-2147417007,"fireevent":-2147417006,"dragdrop":-2147417005,"glyphmode":-2147417004,"normalize":-2147417000,"getattributenode":-2147417003,"setattributenode":-2147417002,"removeattributenode":-2147417001,"ie8_getattributenode":-2147416912,"ie8_setattributenode":-2147416911,"ie8_removeattributenode":-2147416910,"hasattribute":-2147416909,"role":-2147416908,"ariabusy":-2147416907,"ariachecked":-2147416906,"ariadisabled":-2147416905,"ariaexpanded":-2147416904,"ariahaspopup":-2147416903,"ariahidden":-2147416902,"ariainvalid":-2147416901,"ariamultiselectable":-2147416900,"ariapressed":-2147416899,"ariareadonly":-2147416898,"ariarequired":-2147416897,"ariasecret":-2147416896,"ariaselected":-2147416895,"ie8_getattribute":-2147416894,"ie8_setattribute":-2147416893,"ie8_removeattribute":-2147416892,"ie8_attributes":-2147416891,"ariavaluenow":-2147416890,"ariaposinset":-2147416889,"ariasetsize":-2147416888,"arialevel":-2147416887,"ariavaluemin":-2147416886,"ariavaluemax":-2147416885,"ariacontrols":-2147416884,"ariadescribedby":-2147416883,"ariaflowto":-2147416882,"arialabelledby":-2147416881,"ariaactivedescendant":-2147416880,"ariaowns":-2147416879,"hasattributes":-2147416878,"arialive":-2147416877,"ariarelevant":-2147416876},"input":{"type":2000,"value":-2147413011,"name":-2147418112,"status":2001,"disabled":-2147418036,"form":-2147416108,"size":2002,"maxlength":2003,"select":2004,"defaultvalue":-2147413029,"readonly":2005,"createtextrange":2006,"indeterminate":2007,"defaultchecked":2008,"checked":2009,"border":2012,"vspace":2013,"hspace":2014,"alt":2010,"src":2011,"lowsrc":2015,"vrml":2016,"dynsrc":2017,"readystate":-2147412996,"complete":2018,"loop":2019,"align":-2147418039,"width":-2147418107,"height":-2147418106,"start":2020,"accept":2022,"usemap":2023},"button":{"type":2000,"value":-2147413011,"name":-2147418112,"status":8001,"disabled":-2147418036,"form":-2147416108,"createtextrange":8002},"a":{"target":1003,"rel":1005,"rev":1006,"urn":1007,"methods":1008,"name":-2147418112,"host":1012,"hostname":1013,"pathname":1014,"port":1015,"protocol":1016,"search":1017,"hash":1018,"accesskey":-2147416107,"protocollong":1031,"mimetype":1030,"nameprop":1032,"tabindex":-2147418097,"focus":-2147416112,"blur":-2147416110,"charset":1023,"coords":1024,"hreflang":1025,"shape":1026,"type":1027,"href":0},"object":{"object":-2147415111,"classid":-2147415110,"data":-2147415109,"recordset":-2147415107,"align":-2147418039,"name":-2147418112,"codebase":-2147415106,"codetype":-2147415105,"code":-2147415104,"basehref":-2147418110,"type":-2147415103,"form":-2147416108,"width":-2147418107,"height":-2147418106,"readystate":-2147415102,"althtml":-2147415101,"vspace":-2147415100,"hspace":-2147415099,"namedrecordset":-2147415098},"img":{"ismap":2002,"usemap":2008,"mimetype":2010,"filesize":2011,"filecreateddate":2012,"filemodifieddate":2013,"fileupdateddate":2014,"protocol":2015,"href":2016,"nameprop":2017,"border":1004,"vspace":1005,"hspace":1006,"alt":1002,"src":1003,"lowsrc":1007,"vrml":1008,"dynsrc":1009,"readystate":-2147412996,"complete":1010,"loop":1011,"align":-2147418039,"name":-2147418112,"width":-2147418107,"height":-2147418106,"start":1013,"longdesc":2019},"table":{"cols":1001,"border":1002,"frame":1004,"rules":1003,"cellspacing":1005,"cellpadding":1006,"background":-2147413111,"bordercolor":-2147413084,"bordercolorlight":-2147413083,"bordercolordark":-2147413082,"align":-2147418039,"refresh":1015,"rows":1016,"width":-2147418107,"height":-2147418106,"datapagesize":1017,"nextpage":1018,"previouspage":1019,"thead":1020,"tfoot":1021,"tbodies":1024,"caption":1025,"createthead":1026,"deletethead":1027,"createtfoot":1028,"deletetfoot":1029,"createcaption":1030,"deletecaption":1031,"insertrow":1032,"deleterow":1033,"readystate":-2147412996,"firstpage":1035,"lastpage":1036,"cells":1037,"moverow":1038},"tr":{"align":-2147418040,"valign":-2147413081,"bordercolor":-2147413084,"bordercolorlight":-2147413083,"bordercolordark":-2147413082,"rowindex":1000,"sectionrowindex":1001,"cells":1002,"insertcell":1003,"deletecell":1004},"td":{"rowspan":2001,"colspan":2002,"align":-2147418040,"valign":-2147413081,"nowrap":-2147413107,"background":-2147413111,"bordercolor":-2147413084,"bordercolorlight":-2147413083,"bordercolordark":-2147413082,"width":-2147418107,"height":-2147418106,"cellindex":2003},"th":{"rowspan":2001,"colspan":2002,"align":-2147418040,"valign":-2147413081,"nowrap":-2147413107,"background":-2147413111,"bordercolor":-2147413084,"bordercolorlight":-2147413083,"bordercolordark":-2147413082,"width":-2147418107,"height":-2147418106,"cellindex":2003},"form":{"action":1001,"dir":-2147412995,"encoding":1003,"method":1004,"elements":1005,"target":1006,"name":-2147418112,"submit":1009,"reset":1010,"length":1500,"tags":1502},"select":{"size":1002,"multiple":1003,"name":-2147418112,"options":1005,"selectedindex":1010,"type":1012,"value":1011,"disabled":-2147418036,"form":-2147416108,"add":1503,"remove":1504,"length":1500,"tags":1502},"option":{"selected":1001,"value":1002,"defaultselected":1003,"index":1005,"text":1004,"form":1006},"textarea":{"type":2000,"value":-2147413011,"name":-2147418112,"status":2001,"disabled":-2147418036,"form":-2147416108,"defaultvalue":-2147413029,"select":7005,"readonly":7004,"rows":7001,"cols":7002,"wrap":7003,"createtextrange":7006},"body":{"background":-2147413111,"bgproperties":-2147413067,"leftmargin":-2147413072,"topmargin":-2147413075,"rightmargin":-2147413074,"bottommargin":-2147413073,"nowrap":-2147413107,"text":-2147413110,"link":2010,"vlink":2012,"alink":2011,"scroll":-2147413033,"createtextrange":2013},"div":{"align":-2147418040,"nowrap":-2147413107},"p":{"align":-2147418040},"font":{"color":-2147413110,"face":-2147413094,"size":-2147413093},"hr":{"align":-2147418040,"color":-2147413110,"noshade":1001,"width":-2147418107,"size":-2147418106},"li":{"type":-2147413095,"value":1001},"ul":{"compact":1001,"type":-2147413095},"ol":{"compact":1001,"start":1003,"type":-2147413095},"meta":{"http-equiv":1001,"content":1002,"name":-2147418112,"url":1003,"charset":1013},"link":{"href":0,"rel":1006,"rev":1007,"type":1008,"readystate":-2147412996,"stylesheet":1014,"disabled":-2147418036,"media":1016},"script":{"src":1001,"for":1004,"event":1005,"text":1006,"defer":1007,"readystate":-2147412996,"type":1009},"style":{"type":1002,"readystate":-2147412996,"stylesheet":1004,"disabled":-2147418036,"media":1006},"label":{"for":1000,"accesskey":-2147416107},"iframe":{"vspace":-2147414111,"hspace":-2147414110,"align":-2147418039,"src":-2147415112,"name":-2147418112,"border":-2147415110,"frameborder":-2147415109,"framespacing":-2147415108,"marginwidth":-2147415107,"marginheight":-2147415106,"noresize":-2147415105,"scrolling":-2147415104},"frame":{"src":-2147415112,"name":-2147418112,"border":-2147415110,"frameborder":-2147415109,"framespacing":-2147415108,"marginwidth":-2147415107,"marginheight":-2147415106,"noresize":-2147415105,"scrolling":-2147415104},"span":{},"h1":{"align":-2147418040},"h2":{"align":-2147418040},"h3":{"align":-2147418040},"map":{"areas":1002,"name":-2147418112},"area":{"shape":1001,"coords":1002,"target":1004,"alt":1005,"nohref":1006,"host":1007,"hostname":1008,"pathname":1009,"port":1010,"protocol":1011,"search":1012,"hash":1013,"tabindex":-2147418097,"focus":-2147416112,"blur":-2147416110,"href":0},"embed":{"hidden":-2147415102,"palette":-2147415108,"pluginspage":-2147415107,"src":-2147415106,"units":-2147415104,"name":-2147418112,"width":-2147418107,"height":-2147418106},"br":{"clear":-2147413096}};
function rank(t,a,i){ var d=DISP[t]; if(d&&d[a]!==undefined) return d[a]; d=DISP['*']; if(d[a]!==undefined) return d[a];
  return 1e9+i; }
var NPARSED=new WeakMap();          /* an element: how many attributes it had when it came into the document */
function mark(n){ if(n.nodeType!==1) return; if(!NPARSED.has(n)) NPARSED.set(n,n.attributes.length);
  for(var c=n.firstElementChild;c;c=c.nextElementSibling) mark(c); }
new MutationObserver(function(rs){ rs.forEach(function(r){ r.addedNodes.forEach(mark); }); })
  .observe(document,{childList:true,subtree:true});
var CUR=new WeakSet(), ALL=new WeakSet(), JST=new WeakSet(), EMPTYDEC=new WeakSet();
function isev(o){ return o&&typeof o==='object'&&o.constructor&&EVT.test(o.constructor.name)&&typeof o.preventDefault==='function'; }
function tname(o){
  if(CUR.has(o)) return 'DispHTMLCurrentStyle';
  if(ALL.has(o)) return 'DispHTMLElementCollection';
  if(JST.has(o)) return 'JScriptTypeInfo';
  if(isev(o)||(o&&o.__lbevobj)) return 'DispCEventObj';
  var n=o&&o.constructor?o.constructor.name:'Object';
  return TN[n]||n;
}
function err(num,desc){ var e=new Error(desc); e.lbnum=num; e.lbdesc=desc; return e; }
function allof(){ var r=[], w=document.createTreeWalker(document.documentElement||document,
  NodeFilter.SHOW_ELEMENT|NodeFilter.SHOW_COMMENT);
  for(var n=w.currentNode;n;n=w.nextNode()) if(n.nodeType===1||n.nodeType===8) r.push(n);
  ALL.add(r); return r; }
function hex(c){ var x=document.createElement('canvas').getContext('2d'); x.fillStyle='#000000'; x.fillStyle=c; return x.fillStyle; }
var DEC={textdecorationunderline:'underline',textdecorationoverline:'overline',textdecorationlinethrough:'line-through',
  textdecorationblink:'blink'};
var BOOLA={checked:1,selected:1,disabled:1,readonly:1,multiple:1,noshade:1,nowrap:1,defer:1,ismap:1,compact:1,declare:1,nohref:1};
var VOID={AREA:1,BASE:1,BR:1,COL:1,EMBED:1,HR:1,IMG:1,INPUT:1,LINK:1,META:1,PARAM:1,SOURCE:1,TRACK:1,WBR:1};
function esc(s){ return s.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/\u00a0/g,'&nbsp;'); }
function ser(n,out){
  if(n.nodeType===3){ var p=n.parentNode&&n.parentNode.tagName; out.push((p==='SCRIPT'||p==='STYLE')?n.data:esc(n.data)); return; }
  if(n.nodeType===8){ out.push('<!--'+n.data+'-->'); return; }
  if(n.nodeType!==1) return;
  var t=n.tagName.toLowerCase(), at=[], np=NPARSED.get(n)||0;
  for(var i=0;i<n.attributes.length;i++) at.push({a:n.attributes[i],i:i,r:rank(t,n.attributes[i].name.toLowerCase(),i)});
  /* IE 11: the attributes the parser gave in the order of the DISPIDs of their properties (<object width height id
     classid>, <span class id>: oracle t1, t2); then those set afterwards, in their order */
  at=at.slice(0,np).sort(function(x,y){ return x.r-y.r||x.i-y.i; }).concat(at.slice(np));
  out.push('<'+t);
  at.forEach(function(x){ var a=x.a, nm=a.name.toLowerCase(), v=a.value;
    if(nm==='style'&&n.style){ if(n.style.cssText) v=n.style.cssText; else if(EMPTYDEC.has(n.style)) v='text-decoration:;'; }
    if(BOOLA[nm]&&v==='') v=nm;
    out.push(' '+nm+'="'+v.replace(/&/g,'&amp;').replace(/"/g,'&quot;')+'"'); });
  out.push('>');
  if(VOID[n.tagName.toUpperCase()]) return;
  for(var c=n.firstChild;c;c=c.nextSibling) ser(c,out);
  out.push('</'+t+'>');
}
function inner(o){ var out=[]; for(var c=o.firstChild;c;c=c.nextSibling) ser(c,out); return out.join(''); }
function outer(o){ var out=[]; ser(o,out); return out.join(''); }
function fire(o,name,eo){
  var ty=String(name||'').toLowerCase().replace(/^on/,'');
  var e=/^key/.test(ty)?new KeyboardEvent(ty,{bubbles:true,cancelable:true}):
        /^(click|dblclick|mouse|contextmenu)/.test(ty)?new MouseEvent(ty,{bubbles:true,cancelable:true,view:window}):
        new Event(ty,{bubbles:!/^(focus|blur|load|unload)$/.test(ty),cancelable:true});
  return o.dispatchEvent(e);
}
function absurl(u){ return /^[a-z][a-z0-9+.\-]*:/i.test(u); }
function get(o,n,args){
  if(o&&o.nodeType===8){ if(n==='tagname') return '!'; if(n==='id'||n==='classname') return ''; }
  if(isev(o)){
    if(n==='keycode') return o.keyCode||0;
    if(n==='returnvalue') return !o.defaultPrevented;
    if(n==='srcelement') return o.srcElement||o.target||null;
    if(n==='x'||n==='clientx') return o.clientX||0;
    if(n==='y'||n==='clienty') return o.clientY||0;
    if(n==='button') return o.button||0;
  }
  if(o&&o.__lbevobj){ var k=Object.keys(o).filter(function(x){ return x.toLowerCase()===n; })[0]; return k?o[k]:undefined; }
  if(o===document){
    switch(n){
    case 'all': { var a=allof(); return args.length?W.item(a,args[0]):a; }
    case 'documentmode': return 11;
    case 'readystate': return document.readyState==='loading'?'interactive':document.readyState;   /* (IE 11 while it parses) */
    case 'selection': return window.getSelection();
    case 'url': return location.protocol==='file:'?decodeURIComponent(location.pathname):document.URL;
    case 'bgcolor': { var b=document.body; var v=b?b.getAttribute('bgcolor'):''; return v?hex(v):'#ffffff'; }
    case 'fgcolor': { var b2=document.body; var v2=b2?b2.getAttribute('text'):''; return v2?hex(v2):'#000000'; }
    case 'cookie': return sync(JSON.stringify({k:'cookie'}));
    case 'createeventobject': return {__lbevobj:1,returnValue:undefined,cancelBubble:false,keyCode:0};
    case 'parentwindow': return window;
    }
  }
  if(o===window){
    if(n==='event') return window.event||null;
    if(n==='navigate'){ var u=String(args[0]); if(!absurl(u)) throw err(-2147024891,'Access is denied.\r\n'); location.href=u; return undefined; }
  }
  if(o&&o.nodeType===1){
    switch(n){
    case 'fireevent': return fire(o,args[0],args[1]);
    case 'currentstyle': { var cs=getComputedStyle(o); CUR.add(cs); return cs; }
    case 'children': { var ch=o.children; JST.add(ch); return args.length?W.item(ch,args[0]):ch; }
    case 'focus': case 'blur': {        /* IE 11: focus / blur come after the procedure (Chromium raises them while
                                           focus() runs when the window has the focus: held until then - Phase 61b;
                                           a page without the focus of the window - the tests - gets them so too) */
      var prev=document.activeElement, q=[]; W.dhq=q;
      try{ if(n==='focus') o.focus(); else o.blur(); } finally{ W.dhq=null; }
      if(q.length) setTimeout(function(){ q.forEach(function(f){ f(); }); },0);
      else if(n==='focus'&&!document.hasFocus()) setTimeout(function(){
        if(prev&&prev!==o&&prev!==document.body) prev.dispatchEvent(new FocusEvent('blur'));
        o.dispatchEvent(new FocusEvent('focus')); },0);
      return undefined; }
    /* (Phase 61b) IE's own members of an element that VB6's DHTML programs use */
    case 'document': return document;
    case 'sourceindex': return allof().indexOf(o);
    case 'uniqueid': { var u=UID.get(o); if(!u){ u='ms__id'+(++UIDN); UID.set(o,u); } return u; }
    case 'canhavechildren': return true;          /* (IE 11 in its document mode 11: IMG, BR too - DEV-61 d61b_ie) */
    case 'removenode': { var keep=!(args.length&&args[0]);
      if(keep){ while(o.firstChild) o.parentNode.insertBefore(o.firstChild,o); }
      if(o.parentNode) o.parentNode.removeChild(o); return o; }
    case 'swapnode': { var other=args[0], mk=document.createComment('');
      o.parentNode.insertBefore(mk,o); other.parentNode.insertBefore(o,other); mk.parentNode.insertBefore(other,mk);
      mk.parentNode.removeChild(mk); return o; }
    case 'replacenode': { o.parentNode.replaceChild(args[0],o); return o; }
    case 'innerhtml': return inner(o);
    case 'outerhtml': return outer(o);
    case 'options': if(o instanceof HTMLSelectElement) return args.length?W.item(o.options,args[0]):o; break;
    case 'add': if(o instanceof HTMLSelectElement){ o.add(args[0],args.length>1&&args[1]!==null?args[1]:null); return undefined; } break;
    case 'all': { var e2=[o].concat([]); var a2=[]; var w2=document.createTreeWalker(o,NodeFilter.SHOW_ELEMENT|NodeFilter.SHOW_COMMENT);
      for(var x=w2.nextNode();x;x=w2.nextNode()) a2.push(x); ALL.add(a2); return args.length?W.item(a2,args[0]):a2; }
    }
  }
  if(o instanceof CSSStyleDeclaration&&DEC[n]){ return (' '+o.textDecoration+' ').indexOf(' '+DEC[n]+' ')>=0; }
  if(o instanceof CSSStyleDeclaration&&PIX[n]){      /* (Phase 61b) IE: style.pixelLeft (pixels), posLeft (its unit) */
    var pv=o.getPropertyValue(PIX[n][0]); return PIX[n][1]?(parseInt(pv,10)||0):(parseFloat(pv)||0); }
  return SKIP;
}
var UID=new WeakMap(), UIDN=0;
var PIX={pixelleft:['left',1],pixeltop:['top',1],pixelwidth:['width',1],pixelheight:['height',1],pixelright:['right',1],
  pixelbottom:['bottom',1],posleft:['left',0],postop:['top',0],poswidth:['width',0],posheight:['height',0],
  posright:['right',0],posbottom:['bottom',0]};
function set(o,n,v){
  if(o instanceof CSSStyleDeclaration&&PIX[n]){
    var cur=o.getPropertyValue(PIX[n][0]), unit=PIX[n][1]?'px':((/[a-z%]+$/i.exec(cur)||['px'])[0]);
    o.setProperty(PIX[n][0],(PIX[n][1]?Math.round(Number(v)):Number(v))+unit); return true; }
  if(o===document&&n==='cookie'){ sync(JSON.stringify({k:'setcookie',v:String(v)})); return true; }
  if(o===document&&n==='bgcolor'){ if(document.body) document.body.setAttribute('bgcolor',String(v)); return true; }
  if(o instanceof CSSStyleDeclaration){
    if(DEC[n]){ var cur=(o.textDecoration||'').split(/\s+/).filter(function(x){ return x&&x!=='none'&&x!==DEC[n]; });
      if(v) cur.push(DEC[n]); o.textDecoration=cur.join(' ');
      if(!cur.length) EMPTYDEC.add(o); else EMPTYDEC.delete(o);
      return true; }
    if(typeof v==='number'&&/(size|width|height|left|top|right|bottom|margin|padding|indent|spacing)$/i.test(n)){
      for(var k in o){ if(k.toLowerCase()===n){ o[k]=v+'px'; return true; } } }
  }
  if(o&&o.__lbevobj){ var kk=Object.keys(o).filter(function(x){ return x.toLowerCase()===n; })[0]||n; o[kk]=v; return true; }
  return false;
}
W.NOTHING.event=1; W.NOTHING.srcelement=1; W.NOTHING.selection=1;
window.__lbw_ext={SKIP:SKIP,get:get,set:set,tname:tname,iscoll:function(o){ return ALL.has(o); },
  fresh:function(o){ return isev(o); }};
})();
)JS";
