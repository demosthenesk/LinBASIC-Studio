/* ec_os.c - Edit and Continue (Phase 46): what debug.c needs of the system - the library of a change (dlopen /
 * LoadLibrary), its functions and the program's own (dlsym / GetProcAddress: the program is linked with
 * -rdynamic), and the jump put at the start of an old version of a function. Apart from debug.c because windows.h
 * and vbrt.h both name VT_EMPTY ... (as dbgpipe_win.c).
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

void *vb_ec_lib_open(const char *path, char *err, int cap)
{
#ifdef _WIN32
    HMODULE h = LoadLibraryA(path);
    if (!h) snprintf(err, (size_t)cap, "LoadLibrary failed (error %lu)", (unsigned long)GetLastError());
    return (void *)h;
#else
    void *h = dlopen(path, RTLD_NOW | RTLD_GLOBAL);
    if (!h) snprintf(err, (size_t)cap, "%s", dlerror());
    return h;
#endif
}

/* a function of the library lib, or of the program (lib 0) */
void *vb_ec_sym(void *lib, const char *name)
{
#ifdef _WIN32
    extern void *vb_ec_home;                    /* (a COM server in a run of the IDE: its own functions, Phase 49) */
    if (!lib && vb_ec_home) {
        void *p = (void *)GetProcAddress((HMODULE)vb_ec_home, name);
        if (p) return p;
    }
    return (void *)GetProcAddress(lib ? (HMODULE)lib : GetModuleHandleA(0), name);
#else
    return dlsym(lib ? lib : RTLD_DEFAULT, name);
#endif
}

/* a jump to 'to' at the start of the function 'at' (x86-64: jmp [rip+0] and the address; i386: jmp rel32) */
int vb_ec_patch_entry(void *at, void *to)
{
    unsigned char code[14];
    size_t n;
#if defined(__x86_64__) || defined(_M_X64)
    code[0] = 0xff; code[1] = 0x25; memset(code + 2, 0, 4);
    memcpy(code + 6, &to, 8);
    n = 14;
#else
    int rel = (int)((char *)to - ((char *)at + 5));
    code[0] = 0xe9; memcpy(code + 1, &rel, 4);
    n = 5;
#endif
#ifdef _WIN32
    DWORD old;
    if (!VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memcpy(at, code, n);
    VirtualProtect(at, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, n);
#else
    long ps = sysconf(_SC_PAGESIZE);
    char *pg = (char *)((size_t)at & ~(size_t)(ps - 1));
    size_t len = (size_t)((char *)at + n - pg);
    if (mprotect(pg, len, PROT_READ | PROT_WRITE | PROT_EXEC)) return 0;
    memcpy(at, code, n);
    mprotect(pg, len, PROT_READ | PROT_EXEC);
#endif
    return 1;
}
