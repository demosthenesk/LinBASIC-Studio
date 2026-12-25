# Third-party software in LinBASIC Studio

LinBASIC Studio itself is GPL-3.0-or-later (`LICENSE` at the top of the folder); its runtime
(libvbrt, libvbforms, libvbdb) has in addition the LinBASIC Studio Runtime Library Exception
(`RUNTIME-EXCEPTION`). It contains, or its
packages carry, the following software of other authors, each under its own license. The full
texts are in this folder; GPL-3.0 is `LICENSE`.

No Microsoft file is part of LinBASIC Studio: not VB6, not its runtime, not MSDN, not the `.mdb`
samples, not the type libraries or `.ocx` files of COM (the IDE and the programs use the user's own:
the registry of Windows or of Wine, `atl.dll`, `ole32.dll`, `oleaut32.dll` of the system). The IDE opens the user's own MSDN help when the user owns it.

## In the source and in every package

| Software | Where | License | Text |
|---|---|---|---|
| SQLite 3 | `runtime/db/sqlite`, inside `libvbdb` / `vbdb.dll` | public domain | `SQLite-public-domain.txt` |
| CHMLib (Jed Wing), the .chm help of the programs | `runtime/forms/chm`, inside `libvbforms` / `vbforms.dll` | LGPL-2.1-or-later | `LGPL-2.1.txt` |
| Parts of Linpad++ (editor, styles, languages) | `ide/lbstudio` | GPL-3.0 (same author) | `LICENSE` |
| VBD3D11, "DirectX 11 for VB6" (wqweto): its IDL, from which the runtime's Direct3D 11 tables are made; its type library and tutorials as the tests of Direct3D 11 | `runtime/forms/vbd3d11.idl`; `tests/dx/typelib`, `tests/dx/d11_*` | MIT | `VBD3D11-MIT.txt` |

## Linux AppImage

| Software | Where in the AppImage | License | Text |
|---|---|---|---|
| Python 3.12 | `usr/bin`, `usr/lib/python3.12` | PSF-2.0 | `Python-PSF-2.0.txt` |
| PyQt6, PyQt6-QScintilla (Riverbank Computing) | `usr/share/linbasic-studio/lib/PyQt6` | GPL-3.0 | `LICENSE` |
| PyQt6-sip | same | BSD-2-Clause | `sip-BSD-2-Clause.txt` |
| Qt 6 (The Qt Company), from the PyQt6-Qt6 wheel | `.../PyQt6/Qt6/lib`, `plugins` | LGPL-3.0 | `LGPL-3.0.txt` |
| ICU, inside that Qt | `.../PyQt6/Qt6/lib/libicu*` | Unicode (MIT-style) | `ICU-Unicode.txt` |
| pefile | `.../lib/pefile.py` | MIT | `pefile-MIT.txt` |
| Tiny C Compiler (tinycc) | `usr/share/linbasic-studio/runtime/tcc-linux` | LGPL-2.1 | `runtime/tcc-linux/COPYING`, `LGPL-2.1.txt` |
| crt1.o, crti.o, crtn.o, libc_nonshared.a of glibc | `runtime/tcc-linux/crt` | LGPL-2.1 with the linking exception | `LGPL-2.1.txt` |
| Tiny C Compiler (tinycc) for Windows, as a cross compiler (the Windows programs) | `usr/share/linbasic-studio/runtime/<target>/tcc` | LGPL-2.1 | `runtime/<target>/tcc/COPYING`, `LGPL-2.1.txt` |
| Qt 5.15 LTS (qtbase) for Windows, built with mingw-w64 (the forms of the Windows programs) | `usr/share/linbasic-studio/runtime/<target>/qt` | LGPL-3.0 | `LGPL-3.0.txt` |
| libstdc++, libgcc, winpthreads of mingw-w64 (the DLLs Qt for Windows needs) | `usr/share/linbasic-studio/runtime/<target>/qt/bin` | GPL-3.0 with the GCC Runtime Library Exception 3.1; MIT | `LICENSE`, `GCC-Runtime-Library-Exception-3.1.txt`, `winpthreads-MIT.txt` |
| appimagetool and the type2 runtime of the AppImage project (the AppImages of your programs) | `usr/share/linbasic-studio/runtime/appimage` | MIT (the runtime contains libfuse, LGPL-2.1, squashfuse, BSD-2-Clause, and zstd, BSD) | `runtime/appimage/*.LICENSE`, `LGPL-2.1.txt` |
| Qt WebEngine (The Qt Company), from the PyQt6-WebEngine-Qt6 wheel: the WebBrowser of the programs run from the IDE | `.../PyQt6/Qt6/lib/libQt6WebEngine*`, `libexec`, `resources`, `translations/qtwebengine_locales` | LGPL-3.0 | `LGPL-3.0.txt`, `QtWebEngine-of-PyQt6-LICENSE.txt` |
| Chromium, inside Qt WebEngine | same | BSD-3-Clause, with the licenses of its parts | `Chromium-BSD-3-Clause.txt` |
| PyQt6-WebEngine 6.140.1 (Riverbank Computing), the wheel of PyPI in the cache of `packaging/fetch-webengine.sh`: the Qt WebEngine module of the IDE (the DHTML Page Designer edits the page where it is shown), with PyQt6's `QtWebChannel` it imports | `.../lib/PyQt6/QtWebEngineCore.abi3.so`, `QtWebEngineWidgets.abi3.so`, `QtWebChannel.abi3.so` | GPL-3.0-only | `LICENSE` |
| DXVK (Philip Rebohle and others): Direct3D 11 and DXGI of the Linux programs over Vulkan, built by `packaging/build-d3d11.sh` (v3.2.1), with dxbc-spirv and libdisplay-info (MIT) and the headers of Vulkan (Apache-2.0 or MIT), SPIR-V (MIT-style) and DirectX of mingw-w64 | `usr/lib/libdxvk_d3d11.so.0`, `libdxvk_dxgi.so.0` | zlib | `d3d11/DXVK-zlib.txt`, `d3d11/dxbc-spirv-MIT.txt`, `d3d11/libdisplay-info-MIT.txt`, `d3d11/Vulkan-Headers-*`, `d3d11/SPIRV-Headers-LICENSE.txt`, `d3d11/mingw-directx-headers-COPYING.txt` |
| vkd3d (the vkd3d project): the HLSL compiler of the Linux programs (`D3DCompile` ...), built by `packaging/build-d3d11.sh` (2.2), as shared libraries that can be replaced (source https://dl.winehq.org/vkd3d/source/) | `usr/lib/libvkd3d-utils.so.1`, `libvkd3d-shader.so.1`, `libvkd3d.so.1` | LGPL-2.1-or-later | `d3d11/vkd3d-LICENSE.txt`, `d3d11/vkd3d-COPYING.txt`, `d3d11/vkd3d-AUTHORS.txt` |
| The descriptions of the MSHTML and DHTMLPage type libraries (names, GUIDs, DISPIDs and signatures), taken from Wine's `mshtml` type library (the Wine project, https://gitlab.winehq.org/wine/wine): the DOM of the DHTML Applications; the `browse` part of `MSHTML.json` (the properties the DHTML Page Designer lists for each element with Internet Explorer 7 and 11, their types and default values) is LinBASIC Studio's own, written from what Internet Explorer reported on Windows XP and Windows 7 | `usr/share/linbasic-studio/data/vb6/typelibs/own/MSHTML.json`, `DHTMLPageLib.json` | LGPL-2.1-or-later | `LGPL-2.1.txt` |
| OpenSSL 3 (The OpenSSL Project): the cryptography of Windows of the programs (CryptoAPI, crypt32, bcrypt, ncrypt, SChannel) | `usr/lib/libcrypto.so.3`, `libssl.so.3`, `ossl-modules/legacy.so` | Apache-2.0 | `OpenSSL-Apache-2.0.txt` |
| System libraries of Ubuntu 24.04 that Python and Qt need | `usr/lib` | the licenses of their Ubuntu packages, listed in `usr/lib/LIBRARIES.txt` | — |

## Windows packages (win32, win64)

| Software | Where in the folder | License | Text |
|---|---|---|---|
| Python 3.8.10 (embeddable) | `python` | PSF-2.0 | `python/LICENSE.txt`, `Python-PSF-2.0.txt` |
| PyQt5, QScintilla (Riverbank Computing) | `python/Lib/site-packages/PyQt5` | GPL-3.0 | `LICENSE` |
| PyQt5-sip | same | BSD-2-Clause | `sip-BSD-2-Clause.txt` |
| Qt 5.15 of PyQt5 (the IDE), from the PyQt5-Qt5 wheel | `python/Lib/site-packages/PyQt5/Qt5` | LGPL-3.0 | `LGPL-3.0.txt`, its `dist-info/LICENSE` |
| PyQtWebEngine 5.15.6 (Riverbank Computing), the wheel of PyPI in the cache of `packaging/fetch-webengine.sh`: the Qt WebEngine module of the IDE (the DHTML Page Designer edits the page where it is shown), with PyQt5's `QtWebChannel` it imports | `python/Lib/site-packages/PyQt5/QtWebEngineCore.pyd`, `QtWebEngineWidgets.pyd`, `QtWebChannel.pyd` | GPL-3.0 | `LICENSE` |
| Qt WebEngine 5.15.2 (The Qt Company), from the PyQtWebEngine-Qt5 wheel (same cache), with the Qt Quick, Qml, QmlModels, QuickWidgets, WebChannel and Positioning libraries of PyQt5-Qt5 it needs | `python/Lib/site-packages/PyQt5/Qt5/bin/Qt5WebEngineCore.dll`, `Qt5WebEngineWidgets.dll`, `QtWebEngineProcess.exe`, `Qt5/resources`, `Qt5/translations/qtwebengine_locales` | LGPL-3.0 | `LGPL-3.0.txt`, `QtWebEngine-of-PyQt5-LICENSE.txt` |
| Chromium 83, inside Qt WebEngine 5.15 | same | BSD-3-Clause, with the licenses of its parts | `Chromium-BSD-3-Clause.txt` |
| ANGLE (`libEGL.dll`, `libGLESv2.dll`) and Mesa's software OpenGL (`opengl32sw.dll`: Mesa 12.0 llvmpipe with LLVM 3.6) of the PyQt5-Qt5 wheel: the OpenGL of Qt WebEngine where the computer has no OpenGL 2 (no `d3dcompiler_47.dll`, a file of Microsoft: ANGLE uses the system's) | `python/Lib/site-packages/PyQt5/Qt5/bin` | BSD-3-Clause (ANGLE), MIT (Mesa), University of Illinois/NCSA (LLVM) | `ANGLE-BSD-3-Clause.txt`, `Mesa-MIT.txt`, `LLVM-NCSA.txt` |
| pefile | `python/Lib/site-packages/pefile.py` | MIT | `pefile-MIT.txt` |
| Tiny C Compiler (tinycc) | `runtime/<target>/tcc` | LGPL-2.1 | `runtime/<target>/tcc/COPYING`, `LGPL-2.1.txt` |
| Qt 5.15 LTS (qtbase), built with mingw-w64 (the programs' forms) | `runtime/<target>/qt` | LGPL-3.0 | `LGPL-3.0.txt` |
| libstdc++, libgcc of GCC (mingw-w64) | `runtime/<target>/qt/bin` | GPL-3.0 with the GCC Runtime Library Exception 3.1 | `LICENSE`, `GCC-Runtime-Library-Exception-3.1.txt` |
| winpthreads of mingw-w64 | `runtime/<target>/qt/bin/libwinpthread-1.dll` | MIT | `winpthreads-MIT.txt` |
| The descriptions of the MSHTML and DHTMLPage type libraries, taken from Wine's `mshtml` type library (the Wine project); the `browse` part of `MSHTML.json` is LinBASIC Studio's own (what Internet Explorer 7 and 11 reported) | `data/vb6/typelibs/own/MSHTML.json`, `DHTMLPageLib.json` | LGPL-2.1-or-later | `LGPL-2.1.txt` |

## The programs you make

A program made with LinBASIC Studio contains its runtime (`libvbrt`, `libvbforms` for forms,
`libvbdb` for DAO / ADO). The runtime is part of LinBASIC Studio (`LICENSE`) and has the LinBASIC
Studio Runtime Library Exception (`RUNTIME-EXCEPTION`): you may give your program to others under
terms of your choice, open or closed source; only a changed runtime must be given with its source
(GPL). Depending on what it uses, the program also contains these libraries of other authors:

* forms: Qt (LGPL-3.0), loaded as shared libraries (`.so`, `.dll`) that can be replaced;
* the help of a program with forms (.chm files: F1, What's This): CHMLib (LGPL-2.1), linked in. If
  you give such a program to others, give them, or offer, the C source of your program (`lbvc -C`)
  or its object files, so that it can be linked again with a changed CHMLib;
* DAO / ADO: SQLite (public domain), linked in. The Jet .mdb files are read and written by
  LinBASIC Studio's own code (`runtime/db/jet*.c`, part of the runtime);
* Windows: the DLLs of the mingw-w64 C++ runtime that Qt needs (GCC Runtime Library Exception,
  winpthreads MIT);
* objects of COM on Linux: `lbcomhost.exe` next to the program, LinBASIC Studio's own program (runtime,
  GPL-3.0 with the Runtime Library Exception), built with mingw-w64 (its C runtime: public domain / ZPL;
  libgcc: GCC Runtime Library Exception). It runs in the user's own Wine (LGPL), which is not part of
  the program or of LinBASIC Studio. The type libraries, `.ocx` files and COM servers a program uses are
  the user's: none is given with LinBASIC Studio;
* the portable package for Linux (`lbvc --package`, Package and Deployment Wizard): Qt 6 and the
  libraries it needs in `lib/` and `plugins/` (Qt LGPL-3.0, ICU Unicode license, the xcb / xkbcommon
  libraries MIT/X11, double-conversion and pcre2 BSD, md4c MIT, libb2 CC0); an AppImage also the
  runtime of the AppImage project (MIT, with libfuse LGPL-2.1). `lbvc --package` puts the licenses into
  the package (`licenses/`, `licenses/LICENSES.txt`);
* the cryptography of Windows on Linux (CryptoAPI of advapi32, crypt32, bcrypt, ncrypt, SChannel of secur32,
  libsodium's functions): OpenSSL 3 (Apache-2.0, `OpenSSL-Apache-2.0.txt`), loaded as shared libraries; the
  package for Linux carries `lib/libcrypto.so.3`, `lib/libssl.so.3`, `lib/ossl-modules/legacy.so`;
* Remote Automation and DCOM on Linux (`runtime/rpcnt.c`, `racli.c`, `dcomcli.c`) and the Automation Manager
  (`runtime/lbautmgr.c`): LinBASIC Studio's own code, part of the runtime - DCE/RPC, NTLMv2 and its MD4, MD5,
  HMAC-MD5 and RC4 written from the published specifications (RFC 1320, 1321, 2104, MS-RPCE, MS-NLMP, MS-DCOM,
  MS-OAUT), no code of other authors; no file of Microsoft is carried (VB6's `autprx32.dll` is the user's own);
* Direct3D 11 on Linux (`d3d11.dll`, `dxgi.dll`, `d3dcompiler_*.dll` of the program's Declares or of the type
  library VBD3D11): DXVK (zlib, with MIT and Apache-2.0 parts) and vkd3d (LGPL-2.1-or-later), loaded as shared
  libraries that can be replaced; the package for Linux carries them in `lib/` and their licenses in
  `licenses/d3d11/` (`d3d11/` here). They need the Vulkan of the computer (its driver: Mesa, NVIDIA's ...);
* the WebBrowser on Linux (`libvbweb.so`, LinBASIC Studio's own, runtime): Qt WebEngine (LGPL-3.0), which is
  Chromium (BSD-3-Clause and the licenses of its parts, `Chromium-BSD-3-Clause.txt`), and in a package the
  libraries of Chromium a Linux may not have: NSS and NSPR (MPL-2.0, source https://hg.mozilla.org/projects/nss),
  libvpx, libwebp, snappy, re2, minizip, opus, lcms2, libxslt (BSD / MIT / zlib licenses).

The source of the LGPL libraries: Qt https://download.qt.io/archive/qt/ (5.15 for Windows,
`packaging/build-qt-windows.sh` builds it), Tiny C Compiler https://github.com/TinyCC/tinycc
(`packaging/build-tcc.sh`, `packaging/build-tcc-linux.sh`), CHMLib (the files used are in
`runtime/forms/chm`), vkd3d https://dl.winehq.org/vkd3d/source/vkd3d-2.2.tar.xz (`packaging/build-d3d11.sh`
builds it, with DXVK https://github.com/doitsujin/dxvk v3.2.1).
