/* os.c - the file system and the process, the same on Linux and Windows.
 * Paths are UTF-8 strings everywhere in the runtime; on Windows they become UTF-16 for the
 * wide (W) functions, so that names with Greek or other letters work in every code page.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
/* (no vbrt.h here: <windows.h> has its own VT_ names) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vbos.h"
#include <errno.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <sys/xattr.h>
#endif
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <io.h>
#include <wchar.h>
#else
#include <unistd.h>
#include <dirent.h>
#include <sys/wait.h>
#include <sys/statvfs.h>
#include <limits.h>
#include <strings.h>
#include <fcntl.h>
#endif

#ifdef _WIN32
static wchar_t *wide(const char *u8)               /* malloc'd UTF-16 */
{
    int n = MultiByteToWideChar(CP_UTF8, 0, u8, -1, 0, 0);
    wchar_t *w = (wchar_t *)malloc(sizeof(wchar_t) * (n > 0 ? n : 1));
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, u8, -1, w, n); else w[0] = 0;
    return w;
}
static void narrow(const wchar_t *w, char *out, int cap)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, 0, 0);
    if (n <= 0) out[0] = 0;
}
#endif

FILE *vbos_fopen(const char *path, const char *mode)
{
#ifdef _WIN32
    wchar_t *p = wide(path), *m = wide(mode);
    FILE *f = _wfopen(p, m);
    free(p); free(m);
    return f;
#else
    return fopen(path, mode);
#endif
}

int vbos_remove(const char *path)
{
#ifdef _WIN32
    wchar_t *p = wide(path); int r = _wremove(p); free(p); return r;
#else
    return remove(path);
#endif
}

int vbos_rename(const char *from, const char *to)
{
#ifdef _WIN32
    wchar_t *a = wide(from), *b = wide(to); int r = _wrename(a, b); free(a); free(b); return r;
#else
    return rename(from, to);
#endif
}

int vbos_mkdir(const char *path)
{
#ifdef _WIN32
    wchar_t *p = wide(path); int r = _wmkdir(p); free(p); return r;
#else
    return mkdir(path, 0777);
#endif
}

int vbos_rmdir(const char *path)
{
#ifdef _WIN32
    wchar_t *p = wide(path); int r = _wrmdir(p); free(p); return r;
#else
    return rmdir(path);
#endif
}

int vbos_chdir(const char *path)
{
#ifdef _WIN32
    wchar_t *p = wide(path); int r = _wchdir(p); free(p); return r;
#else
    return chdir(path);
#endif
}

void vbos_getcwd(char *out, int cap)
{
#ifdef _WIN32
    wchar_t b[4096];
    if (!_wgetcwd(b, 4096)) b[0] = 0;
    narrow(b, out, cap);
#else
    if (!getcwd(out, (size_t)cap)) out[0] = 0;
#endif
}

/* size, modification time (seconds since 1970), attributes (vbDirectory 16, vbReadOnly 1, vbHidden 2) */
int vbos_stat(const char *path, long long *size, long long *mtime, int *attr)
{
#ifdef _WIN32
    wchar_t *p = wide(path);
    WIN32_FILE_ATTRIBUTE_DATA d;
    BOOL ok = GetFileAttributesExW(p, GetFileExInfoStandard, &d);
    free(p);
    if (!ok) return -1;
    if (size) *size = ((long long)d.nFileSizeHigh << 32) | d.nFileSizeLow;
    if (mtime) {
        unsigned long long t = ((unsigned long long)d.ftLastWriteTime.dwHighDateTime << 32) | d.ftLastWriteTime.dwLowDateTime;
        *mtime = (long long)(t / 10000000ULL) - 11644473600LL;
    }
    if (attr) *attr = (int)(d.dwFileAttributes & 0x37);
    return 0;
#else
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    if (size) *size = (long long)st.st_size;
    if (mtime) *mtime = (long long)st.st_mtime;
    if (attr) {
        const char *b = strrchr(path, '/');
        b = b ? b + 1 : path;
        *attr = (S_ISDIR(st.st_mode) ? 16 : 0) | (access(path, W_OK) != 0 || !(st.st_mode & S_IWUSR) ? 1 : 0) |
                (b[0] == '.' && strcmp(b, ".") && strcmp(b, "..") ? 2 : 0);
        /* Hidden, System, Archive as Wine keeps them (the extended attribute user.DOSATTRIB, "0x20"); a file without
           it: Archive, as Wine and Windows give for nearly every file (wqweto's RotServer: If GetAttr(sFile) Then) */
        char x[32]; ssize_t k = getxattr(path, "user.DOSATTRIB", x, sizeof x - 1);
        if (k > 0) { x[k] = 0; *attr |= (int)(strtoul(x, 0, 16) & 0x26); }
        else if (S_ISREG(st.st_mode)) *attr |= 32;
    }
    return 0;
#endif
}

/* a folder itself (1), not a symbolic link / junction to one: a recursive delete goes into it, and only
 * removes the link of the other (rm -r does the same; through /proc/<pid>/root a link leads back to /) */
int vbos_realdir(const char *path)
{
#ifdef _WIN32
    wchar_t *p = wide(path);
    DWORD a = GetFileAttributesW(p);
    free(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) && !(a & FILE_ATTRIBUTE_REPARSE_POINT);
#else
    struct stat st;
    return lstat(path, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

/* a path of a VB program on Linux: a name that differs only in case from the one on the disk is that one (the
 * programs come from Windows, where case does not matter: Open "Jumble.skn" for JUMBLE.SKN - robot 6.8); a part that
 * does not exist stays as it is (a new file). Only the case changes, so p keeps its length */
void vbos_ci_path(char *p)
{
#ifndef _WIN32
    struct stat st;
    if (!p || !*p || stat(p, &st) == 0) return;
    size_t len = strlen(p);
    char *out = (char *)malloc(len + 2);
    if (!out) return;
    size_t o = 0;
    const char *s = p;
    if (*s == '/') { out[o++] = '/'; while (*s == '/') s++; }
    while (*s) {
        const char *e = strchr(s, '/');
        size_t n = e ? (size_t)(e - s) : strlen(s);
        memcpy(out + o, s, n); out[o + n] = 0;
        if (stat(out, &st) != 0 && !(n == 1 && *s == '.') && !(n == 2 && s[0] == '.' && s[1] == '.')) {
            char save = out[o]; out[o] = 0;
            DIR *d = opendir(o ? out : ".");
            out[o] = save;
            if (d) {
                struct dirent *de;
                while ((de = readdir(d)))
                    if (strlen(de->d_name) == n && !strncasecmp(de->d_name, s, n)) { memcpy(out + o, de->d_name, n); break; }
                closedir(d);
            }
        }
        o += n; s += n;
        while (*s == '/') { if (out[o - 1] != '/') out[o++] = '/'; s++; }
        out[o] = 0;
    }
    if (o == len) memcpy(p, out, len);
    free(out);
#else
    (void)p;
#endif
}

/* the executable of the program (App.Path, App.EXEName) */
void vbos_exe_path(char *out, int cap)
{
#ifdef _WIN32
    wchar_t b[4096];
    DWORD n = GetModuleFileNameW(0, b, 4096);
    if (n == 0 || n >= 4096) { out[0] = 0; return; }
    narrow(b, out, cap);
#else
    ssize_t n = readlink("/proc/self/exe", out, (size_t)cap - 1);
    out[n > 0 ? n : 0] = 0;
#endif
}

/* the names in a folder, one by one ("." and ".." left out) */
struct vbos_dir {
#ifdef _WIN32
    HANDLE h; WIN32_FIND_DATAW fd; int first;
#else
    DIR *d;
#endif
    char name[1024];
};

vbos_dir *vbos_opendir(const char *path)
{
    vbos_dir *d = (vbos_dir *)calloc(1, sizeof *d);
#ifdef _WIN32
    size_t n = strlen(path);
    char *pat = (char *)malloc(n + 3);
    snprintf(pat, n + 3, "%s%s*", path, n && (path[n - 1] == '\\' || path[n - 1] == '/') ? "" : "\\");
    wchar_t *w = wide(pat);
    d->h = FindFirstFileW(w, &d->fd);
    free(w); free(pat);
    if (d->h == INVALID_HANDLE_VALUE) { free(d); return 0; }
    d->first = 1;
#else
    d->d = opendir(path);
    if (!d->d) { free(d); return 0; }
#endif
    return d;
}

const char *vbos_readdir(vbos_dir *d, int *is_dir)
{
    for (;;) {
#ifdef _WIN32
        if (!d->first && !FindNextFileW(d->h, &d->fd)) return 0;
        d->first = 0;
        narrow(d->fd.cFileName, d->name, sizeof d->name);
        if (is_dir) *is_dir = (d->fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
#else
        struct dirent *e = readdir(d->d);
        if (!e) return 0;
        snprintf(d->name, sizeof d->name, "%s", e->d_name);
        if (is_dir) *is_dir = e->d_type == DT_DIR;
#endif
        if (strcmp(d->name, ".") && strcmp(d->name, "..")) return d->name;
    }
}

void vbos_closedir(vbos_dir *d)
{
    if (!d) return;
#ifdef _WIN32
    FindClose(d->h);
#else
    closedir(d->d);
#endif
    free(d);
}

/* * and ? of Dir, Kill ..., Like-free and without case (VB6 on Windows does not care about case); as Windows, a
 * name without an extension matches a pattern that ends in "." or ".*" ("*.*" is every file, "x.*" finds "x") */
static int wildmatch(const char *pat, const char *name, int nodot)
{
    if (*pat == 0) return *name == 0;
    if (*pat == '*') {
        while (*pat == '*') pat++;
        if (!*pat) return 1;
        for (;; name++) {
            if (wildmatch(pat, name, nodot)) return 1;
            if (!*name) return 0;
        }
    }
    if (!*name) return nodot && pat[0] == '.' && (pat[1] == 0 || (pat[1] == '*' && pat[2] == 0));
    if (*pat == '?' || tolower((unsigned char)*pat) == tolower((unsigned char)*name)) return wildmatch(pat + 1, name + 1, nodot);
    return 0;
}
int vbos_wildmatch(const char *pat, const char *name) { return wildmatch(pat, name, strchr(name, '.') == NULL); }

int vbos_copyfile(const char *from, const char *to)
{
#ifdef _WIN32
    wchar_t *a = wide(from), *b = wide(to);
    BOOL ok = CopyFileW(a, b, FALSE);
    free(a); free(b);
    return ok ? 0 : -1;
#else
    FILE *in = fopen(from, "rb");
    if (!in) return -1;
    FILE *out = fopen(to, "wb");
    if (!out) { fclose(in); return -2; }
    char buf[65536]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0) if (fwrite(buf, 1, n, out) != n) { fclose(in); fclose(out); return -2; }
    fclose(in);
    return fclose(out) == 0 ? 0 : -2;
#endif
}

/* Shell: starts a program and does not wait; the task id (process id), or -1 */
#ifndef _WIN32
/* Shell of a program that does not exist: error 53 as VB6 (CreateProcess fails); "sh -c" alone always starts.
 * The program is the first word of the command (in quotes when it has spaces): a path, or found in PATH; a
 * builtin of the shell (cd, export ...) is let through. (aw24: Shell "gnome-system-monitor" without it) */
static int shell_program_exists(const char *cmd)
{
    while (*cmd == ' ' || *cmd == '\t') cmd++;
    char prog[1024]; size_t n = 0;
    if (*cmd == '"' || *cmd == '\'') {
        char q = *cmd++;
        while (*cmd && *cmd != q && n < sizeof prog - 1) prog[n++] = *cmd++;
    } else {
        while (*cmd && *cmd != ' ' && *cmd != '\t' && *cmd != ';' && *cmd != '&' && *cmd != '|' &&
               *cmd != '<' && *cmd != '>' && n < sizeof prog - 1) prog[n++] = *cmd++;
    }
    prog[n] = 0;
    if (!n) return 0;
    static const char *builtins[] = { "cd", "export", "exec", "set", "unset", "ulimit", "umask", ".", "source",
                                      "eval", "test", "[", "true", "false", "exit", "nohup", 0 };
    for (int i = 0; builtins[i]; i++) if (!strcmp(prog, builtins[i])) return 1;
    if (strchr(prog, '=')) return 1;            /* VAR=value program ... */
    if (strchr(prog, '/')) return access(prog, X_OK) == 0;
    const char *path = getenv("PATH");
    if (!path || !*path) path = "/usr/local/bin:/usr/bin:/bin";
    char full[2048];
    while (*path) {
        const char *e = strchr(path, ':');
        size_t len = e ? (size_t)(e - path) : strlen(path);
        snprintf(full, sizeof full, "%.*s/%s", (int)len, len ? path : ".", prog);
        struct stat stt;
        if (access(full, X_OK) == 0 && stat(full, &stt) == 0 && S_ISREG(stt.st_mode)) return 1;
        if (!e) break;
        path = e + 1;
    }
    return 0;
}
#endif

long vbos_shell(const char *cmd, int style)
{
#ifdef _WIN32
    wchar_t *w = wide(cmd);
    STARTUPINFOW si; PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si); si.cb = sizeof si;
    si.dwFlags = STARTF_USESHOWWINDOW;
    static const WORD show[] = { SW_HIDE, SW_SHOWNORMAL, SW_SHOWMINIMIZED, SW_SHOWMAXIMIZED, SW_SHOWNOACTIVATE, 0, SW_SHOWMINNOACTIVE };
    si.wShowWindow = style >= 0 && style <= 6 && style != 5 ? show[style] : SW_SHOWMINIMIZED;
    BOOL ok = CreateProcessW(0, w, 0, 0, FALSE, 0, 0, 0, &si, &pi);
    free(w);
    if (!ok) return -1;
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return (long)pi.dwProcessId;
#else
    (void)style;
    /* a program of Windows: Shell App.Path & "\prog.exe" (the path with backslashes, the .exe of Windows): the
     * program of that name here (phase 27: d_lock27 starts itself as B) */
    char *alt = 0;
    if (!shell_program_exists(cmd)) {
        const char *c = cmd;
        while (*c == ' ' || *c == '\t') c++;
        int q = *c == '"';
        const char *b = c + q, *e = b;
        if (q) while (*e && *e != '"') e++;
        else while (*e && *e != ' ' && *e != '\t') e++;
        char prog[1024];
        snprintf(prog, sizeof prog, "%.*s", (int)(e - b), b);
        for (char *p = prog; *p; p++) if (*p == '\\') *p = '/';
        size_t n = strlen(prog);
        for (int k = 0; k < 2 && !alt; k++) {
            if (k == 1) { if (n > 4 && !strcasecmp(prog + n - 4, ".exe")) prog[n - 4] = 0; else break; }
            if (strchr(prog, '/') && access(prog, X_OK) == 0) {
                const char *rest = q && *e == '"' ? e + 1 : e;
                alt = malloc(strlen(prog) + strlen(rest) + 4);
                sprintf(alt, "'%s'%s", prog, rest);
            }
        }
        if (!alt) return -1;
        cmd = alt;
    }
    /* the task ID is the program's own process (AppActivate id, GetWindowThreadProcessId of its window: Phase 38): a
       simple command - one program and its arguments - is exec'd by the shell, and the grandchild tells its number */
    char *ex = 0;
    {
        int simple = 1, sq = 0, dq = 0;
        const char *c = cmd;
        while (*c == ' ' || *c == '\t') c++;
        for (const char *p = c; *p && simple; p++) {
            if (sq) { if (*p == '\'') sq = 0; continue; }
            if (*p == '\\' && p[1]) { p++; continue; }
            if (dq) { if (*p == '"') dq = 0; else if (*p == '$' || *p == '`') simple = 0; continue; }
            if (*p == '\'') sq = 1;
            else if (*p == '"') dq = 1;
            else if (strchr(";&|<>`$()\n", *p)) simple = 0;
        }
        const char *sp = strpbrk(c, " \t"), *eq = strchr(c, '=');
        if (eq && (!sp || eq < sp)) simple = 0;            /* (VAR=value prog: not for exec) */
        if (simple && *c) { ex = malloc(strlen(c) + 6); sprintf(ex, "exec %s", c); cmd = ex; }
    }
    int fd[2] = { -1, -1 };
    if (pipe(fd) == 0) { fcntl(fd[0], F_SETFD, FD_CLOEXEC); fcntl(fd[1], F_SETFD, FD_CLOEXEC); }
    fflush(0);
    pid_t pid = fork();
    if (pid < 0) { if (fd[0] >= 0) { close(fd[0]); close(fd[1]); } free(alt); free(ex); return -1; }
    if (pid == 0) {
        setsid();
        pid_t g = fork();
        if (g == 0) { execl("/bin/sh", "sh", "-c", cmd, (char *)0); _exit(127); }
        if (fd[1] >= 0 && g > 0) { ssize_t w = write(fd[1], &g, sizeof g); (void)w; }
        _exit(0);
    }
    pid_t g = -1;
    if (fd[1] >= 0) {
        close(fd[1]);
        if (read(fd[0], &g, sizeof g) != (ssize_t)sizeof g) g = -1;
        close(fd[0]);
    }
    int st; waitpid(pid, &st, 0);               /* the grandchild runs on its own: no zombie */
    free(alt); free(ex);
    return g > 0 ? (long)g : (long)pid + 1;
#endif
}

/* Environ("NAME"), Environ(n): "NAME=value" of the n-th variable (1-based) */
const char *vbos_getenv(const char *name)
{
    return getenv(name);
}
const char *vbos_environ_n(int n)
{
#ifdef _WIN32
    extern char **_environ;
    char **e = _environ;
#else
    extern char **environ;
    char **e = environ;
#endif
    for (int i = 1; e && *e; e++, i++) if (i == n) return *e;
    return 0;
}

/* a DLL and one of its procedures (Declare on Windows) */
void *vbos_dlopen(const char *lib)
{
#ifdef _WIN32
    return (void *)LoadLibraryA(lib);
#else
    (void)lib;
    return 0;
#endif
}
void *vbos_dlsym(void *h, const char *name)
{
#ifdef _WIN32
    /* Alias "#410": the procedure by its ordinal, as VB6 (SetWindowSubclass of comctl32: fafalone's ucDriveCombo) */
    if (name && name[0] == '#' && name[1] >= '0' && name[1] <= '9') {
        unsigned long n = strtoul(name + 1, 0, 10);
        return n > 0 && n < 65536 ? (void *)GetProcAddress((HMODULE)h, (LPCSTR)(ULONG_PTR)n) : 0;
    }
    return (void *)GetProcAddress((HMODULE)h, name);
#else
    (void)h; (void)name;
    return 0;
#endif
}

/* Command$ of Windows: the command line after the name of the program and the blanks after it, as it is (its
   quotes, its blanks at the end: "prog a b > f" gives "a b "), UTF-8; 0 elsewhere (the arguments then) */
int vbos_command_line(char *out, int cap)
{
#ifdef _WIN32
    const WCHAR *c = GetCommandLineW();
    if (!c) return 0;
    if (*c == L'"') { c++; while (*c && *c != L'"') c++; if (*c) c++; }
    else while (*c && *c != L' ' && *c != L'\t') c++;
    while (*c == L' ' || *c == L'\t') c++;
    return WideCharToMultiByte(CP_UTF8, 0, c, -1, out, cap, 0, 0) > 0;
#else
    (void)out; (void)cap;
    return 0;
#endif
}

/* Windows: the code page and the locale of the user; the console shows UTF-8 */
int vbos_ansi_codepage(void)
{
#ifdef _WIN32
    return (int)GetACP();
#else
    return 1252;
#endif
}
int vbos_user_lcid(void)
{
#ifdef _WIN32
    return (int)GetUserDefaultLCID();
#else
    return 1033;
#endif
}
void vbos_console_utf8(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
}

#ifdef _WIN32
static HANDLE console_of(FILE *f)
{
    DWORD mode;
    HANDLE h = f ? (HANDLE)_get_osfhandle(_fileno(f)) : INVALID_HANDLE_VALUE;
    return h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode) ? h : 0;
}
/* Windows 7: with the output code page 65001 (vbos_console_utf8) WriteConsoleW fails (error 31) and the echo of
 * ReadConsoleW shows nothing, in the raster fonts of the console; the OEM code page while the console is used */
static UINT oem_cp_push(void)
{
    UINT cp = GetConsoleOutputCP();
    if (cp == 65001) SetConsoleOutputCP(GetOEMCP());
    return cp;
}
static void oem_cp_pop(UINT cp) { if (cp == 65001) SetConsoleOutputCP(65001); }
#endif
int vbos_console_write(FILE *f, const char *u8, int n)
{
#ifdef _WIN32
    HANDLE h = console_of(f);
    if (!h || n <= 0) return 0;
    fflush(f);
    int k = MultiByteToWideChar(CP_UTF8, 0, u8, n, 0, 0);
    wchar_t *w = (wchar_t *)malloc(sizeof(wchar_t) * (k > 0 ? k : 1));
    k = MultiByteToWideChar(CP_UTF8, 0, u8, n, w, k);
    DWORD done = 0;
    UINT cp = GetConsoleOutputCP();
    for (int at = 0; at < k; at += (int)done) {     /* (Windows 7: at most about 64 KB at a time) */
        int part = k - at > 8192 ? 8192 : k - at;
        if (!WriteConsoleW(h, w + at, (DWORD)part, &done, 0) || !done) {
            if (cp != 65001 || GetConsoleOutputCP() != 65001) break;
            UINT old = oem_cp_push();               /* (Windows 7, error 31: again in the OEM code page) */
            BOOL ok = WriteConsoleW(h, w + at, (DWORD)part, &done, 0);
            oem_cp_pop(old);
            if (!ok || !done) break;
        }
    }
    free(w);
    return 1;
#else
    (void)f; (void)u8; (void)n;
    return 0;
#endif
}
char *vbos_console_line(FILE *f)
{
#ifdef _WIN32
    HANDLE h = console_of(f);
    if (!h) return 0;
    wchar_t buf[512], *all = 0;
    size_t len = 0;
    DWORD got;
    UINT cp = oem_cp_push();                    /* (the echo of what is typed: Windows 7) */
    for (;;) {
        if (!ReadConsoleW(h, buf, 512, &got, 0) || got == 0) break;
        all = (wchar_t *)realloc(all, sizeof(wchar_t) * (len + got + 1));
        memcpy(all + len, buf, sizeof(wchar_t) * got);
        len += got;
        if (buf[got - 1] == L'\n') break;
    }
    oem_cp_pop(cp);
    while (len && (all[len - 1] == L'\n' || all[len - 1] == L'\r')) len--;
    if (!all) all = (wchar_t *)malloc(sizeof(wchar_t));
    all[len] = 0;
    int k = WideCharToMultiByte(CP_UTF8, 0, all, -1, 0, 0, 0, 0);
    char *out = (char *)malloc(k > 0 ? (size_t)k : 1);
    if (k > 0) WideCharToMultiByte(CP_UTF8, 0, all, -1, out, k, 0, 0); else out[0] = 0;
    free(all);
    return out;
#else
    (void)f;
    return 0;
#endif
}

/* ---------------------------------------------------------------- for the Scripting runtime */
/* created / accessed / modified, seconds since 1970 (Linux has no creation time: the change time) */
int vbos_times(const char *path, long long *created, long long *accessed, long long *modified)
{
#ifdef _WIN32
    wchar_t *p = wide(path);
    WIN32_FILE_ATTRIBUTE_DATA d;
    BOOL ok = GetFileAttributesExW(p, GetFileExInfoStandard, &d);
    free(p);
    if (!ok) return -1;
#define FT(x) ((long long)((((unsigned long long)(x).dwHighDateTime << 32) | (x).dwLowDateTime) / 10000000ULL) - 11644473600LL)
    if (created) *created = FT(d.ftCreationTime);
    if (accessed) *accessed = FT(d.ftLastAccessTime);
    if (modified) *modified = FT(d.ftLastWriteTime);
#undef FT
    return 0;
#else
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    if (created) *created = (long long)(st.st_ctime < st.st_mtime ? st.st_ctime : st.st_mtime);
    if (accessed) *accessed = (long long)st.st_atime;
    if (modified) *modified = (long long)st.st_mtime;
    return 0;
#endif
}

int vbos_disk(const char *path, double *total, double *freeb, double *avail)
{
#ifdef _WIN32
    wchar_t *p = wide(path);
    ULARGE_INTEGER av, tot, fr;
    BOOL ok = GetDiskFreeSpaceExW(p, &av, &tot, &fr);
    free(p);
    if (!ok) return -1;
    if (total) *total = (double)tot.QuadPart;
    if (freeb) *freeb = (double)fr.QuadPart;
    if (avail) *avail = (double)av.QuadPart;
    return 0;
#else
    struct statvfs v;
    if (statvfs(path, &v) != 0) return -1;
    if (total) *total = (double)v.f_blocks * v.f_frsize;
    if (freeb) *freeb = (double)v.f_bfree * v.f_frsize;
    if (avail) *avail = (double)v.f_bavail * v.f_frsize;
    return 0;
#endif
}

/* volume name, file system, serial number, DriveType (1 removable, 2 fixed, 3 network, 4 CD-ROM, 5 RAM disk) */
int vbos_drive_info(const char *root, char *volume, int vcap, char *fs, int fcap, unsigned *serial, int *type)
{
#ifdef _WIN32
    wchar_t *r = wide(root), vol[MAX_PATH + 1], fsn[MAX_PATH + 1];
    DWORD ser = 0, maxc, fl;
    UINT t = GetDriveTypeW(r);
    BOOL ok = GetVolumeInformationW(r, vol, MAX_PATH + 1, &ser, &maxc, &fl, fsn, MAX_PATH + 1);
    free(r);
    if (!ok) { vol[0] = fsn[0] = 0; }
    if (volume) narrow(vol, volume, vcap);
    if (fs) narrow(fsn, fs, fcap);
    if (serial) *serial = ser;
    if (type) *type = t == DRIVE_REMOVABLE ? 1 : t == DRIVE_FIXED ? 2 : t == DRIVE_REMOTE ? 3 : t == DRIVE_CDROM ? 4 : t == DRIVE_RAMDISK ? 5 : 0;
    return ok ? 0 : -1;
#else
    if (volume && vcap > 0) volume[0] = 0;
    if (fs && fcap > 0) fs[0] = 0;
    if (serial) *serial = 0;
    if (type) *type = 2;
    FILE *m = fopen("/proc/mounts", "r");
    if (!m) return 0;
    char dev[1024], mnt[1024], typ[256];
    while (fscanf(m, "%1023s %1023s %255s %*[^\n]", dev, mnt, typ) == 3) {
        if (strcmp(mnt, root) != 0) continue;
        if (fs) snprintf(fs, (size_t)fcap, "%s", typ);
        if (type) {
            if (!strncmp(typ, "nfs", 3) || !strcmp(typ, "cifs") || !strcmp(typ, "smb3") || !strncmp(typ, "fuse.sshfs", 10)) *type = 3;
            else if (!strcmp(typ, "iso9660") || !strcmp(typ, "udf")) *type = 4;
            else if (!strcmp(typ, "tmpfs") || !strcmp(typ, "ramfs")) *type = 5;
            else if (!strncmp(mnt, "/media/", 7) || !strncmp(mnt, "/run/media/", 11)) *type = 1;
        }
        if (volume) {                           /* the label: the last part of a /media path */
            const char *b = strrchr(mnt, '/');
            snprintf(volume, (size_t)vcap, "%s", strcmp(mnt, "/") && b ? b + 1 : "");
        }
        if (serial) { unsigned h = 2166136261u; for (const char *q = dev; *q; q++) h = (h ^ (unsigned char)*q) * 16777619u; *serial = h; }
        break;
    }
    fclose(m);
    return 0;
#endif
}

int vbos_drives(char *out, int cap)
{
    int k = 0;
#ifdef _WIN32
    wchar_t b[1024];
    DWORD n = GetLogicalDriveStringsW(1023, b);
    for (wchar_t *p = b; n && *p; p += wcslen(p) + 1) {
        char d[16]; narrow(p, d, sizeof d);
        size_t l = strlen(d);
        if (l && d[l - 1] == '\\') d[--l] = 0;     /* "C:" */
        if (k + (int)l + 2 >= cap) break;
        memcpy(out + k, d, l + 1); k += (int)l + 1;
    }
#else
    const char *roots[64]; int nr = 0;
    static char mnts[64][1024];
    roots[nr++] = "/";
    FILE *m = fopen("/proc/mounts", "r");
    char dev[1024], mnt[1024];
    while (m && nr < 64 && fscanf(m, "%1023s %1023s %*[^\n]", dev, mnt) == 2)
        if (!strncmp(mnt, "/media/", 7) || !strncmp(mnt, "/mnt/", 5) || !strncmp(mnt, "/run/media/", 11)) {
            int dup = 0;
            for (int i = 0; i < nr; i++) if (!strcmp(roots[i], mnt)) dup = 1;
            if (!dup) { snprintf(mnts[nr], sizeof mnts[nr], "%s", mnt); roots[nr] = mnts[nr]; nr++; }
        }
    if (m) fclose(m);
    for (int i = 0; i < nr; i++) {
        int l = (int)strlen(roots[i]);
        if (k + l + 2 >= cap) break;
        memcpy(out + k, roots[i], (size_t)l + 1); k += l + 1;
    }
#endif
    out[k] = 0;
    return k;
}

void vbos_special_folder(int which, char *out, int cap)
{
#ifdef _WIN32
    wchar_t b[MAX_PATH + 1];
    UINT n = which == 0 ? GetWindowsDirectoryW(b, MAX_PATH) : which == 1 ? GetSystemDirectoryW(b, MAX_PATH) : GetTempPathW(MAX_PATH, b);
    if (!n) b[0] = 0;
    size_t l = wcslen(b);
    if (which == 2 && l > 3 && b[l - 1] == L'\\') b[l - 1] = 0;
    narrow(b, out, cap);
#else
    const char *t = getenv("TMPDIR");
    if (which == 2) { snprintf(out, (size_t)cap, "%s", t && *t ? t : "/tmp"); return; }
    /* the Windows and System folders of the Linux emulation (dll.c: GetWindowsDirectoryA) */
    const char *h = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
    char base[3000];
    if (h && *h) snprintf(base, sizeof base, "%s/linbasic-studio/windows", h);
    else snprintf(base, sizeof base, "%s/.local/share/linbasic-studio/windows", home ? home : "/tmp");
    snprintf(out, (size_t)cap, which == 0 ? "%s" : "%s/system32", base);
#endif
}

void vbos_abspath(const char *path, char *out, int cap)
{
#ifdef _WIN32
    wchar_t *p = wide(path), b[4096];
    DWORD n = GetFullPathNameW(p, 4096, b, 0);
    free(p);
    if (!n || n >= 4096) { snprintf(out, (size_t)cap, "%s", path); return; }
    narrow(b, out, cap);
#else
    char cwd[4096], tmp[8192];
    if (path[0] == '/') snprintf(tmp, sizeof tmp, "%s", path);
    else { if (!getcwd(cwd, sizeof cwd)) cwd[0] = 0; snprintf(tmp, sizeof tmp, "%s/%s", cwd, path); }
    /* . and .. without touching the disk */
    char *parts[1024]; int np = 0;
    for (char *t = strtok(tmp, "/"); t && np < 1024; t = strtok(0, "/")) {
        if (!strcmp(t, ".")) continue;
        if (!strcmp(t, "..")) { if (np) np--; continue; }
        parts[np++] = t;
    }
    int k = 0;
    out[0] = 0;
    if (!np) { snprintf(out, (size_t)cap, "/"); return; }
    for (int i = 0; i < np && k < cap - 1; i++) k += snprintf(out + k, (size_t)(cap - k), "/%s", parts[i]);
#endif
}

/* Attributes =: vbReadOnly 1, vbHidden 2, vbSystem 4, vbArchive 32 (Linux: only read-only) */
int vbos_setattr(const char *path, int attr)
{
#ifdef _WIN32
    wchar_t *p = wide(path);
    DWORD a = GetFileAttributesW(p);
    if (a == INVALID_FILE_ATTRIBUTES) { free(p); return -1; }
    a = (a & ~(DWORD)0x27) | (DWORD)(attr & 0x27);
    BOOL ok = SetFileAttributesW(p, a);
    free(p);
    return ok ? 0 : -1;
#else
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    mode_t m = st.st_mode & 07777;
    if (attr & 1) m &= ~(mode_t)0222; else m |= S_IWUSR;
    /* Hidden, System, Archive: user.DOSATTRIB as Wine writes it (a file system without extended attributes: they are
       not kept) */
    char x[16]; int k = snprintf(x, sizeof x, "0x%x", (unsigned)(attr & 0x26));
    if (S_ISREG(st.st_mode) || S_ISDIR(st.st_mode)) setxattr(path, "user.DOSATTRIB", x, (size_t)k, 0);
    return chmod(path, m);
#endif
}

/* bytes of an encoding as UTF-8 (the documents of MSXML: xml.c, xmlsax.c) */
#ifdef _WIN32
static unsigned enc_codepage(const char *e)
{
    char l[64]; int k = 0;
    for (; e[k] && k < 63; k++) l[k] = (char)(e[k] >= 'A' && e[k] <= 'Z' ? e[k] + 32 : e[k]);
    l[k] = 0;
    if (!strncmp(l, "windows-", 8)) return (unsigned)atoi(l + 8);
    if (!strncmp(l, "cp", 2) && l[2] >= '0' && l[2] <= '9') return (unsigned)atoi(l + 2);
    if (!strncmp(l, "iso-8859-", 9)) return 28590u + (unsigned)atoi(l + 9);
    if (!strncmp(l, "iso8859-", 8)) return 28590u + (unsigned)atoi(l + 8);
    if (!strcmp(l, "latin1") || !strcmp(l, "latin-1")) return 28591;
    if (!strcmp(l, "us-ascii") || !strcmp(l, "ascii")) return 20127;
    if (!strcmp(l, "koi8-r")) return 20866;
    if (!strcmp(l, "koi8-u")) return 21866;
    if (!strcmp(l, "shift_jis") || !strcmp(l, "shift-jis") || !strcmp(l, "sjis")) return 932;
    if (!strcmp(l, "gb2312") || !strcmp(l, "gbk")) return 936;
    if (!strcmp(l, "big5")) return 950;
    if (!strcmp(l, "euc-kr") || !strcmp(l, "ks_c_5601-1987")) return 949;
    if (!strcmp(l, "euc-jp")) return 20932;
    if (!strncmp(l, "ibm", 3)) return (unsigned)atoi(l + 3);
    return 0;
}
char *vbos_enc_utf8(const char *enc, const unsigned char *p, long n, int *outn)
{
    unsigned cp = enc_codepage(enc);
    if (!cp || n > 0x3FFFFFFF) return 0;
    int wn = n ? MultiByteToWideChar(cp, 0, (const char *)p, (int)n, 0, 0) : 0;
    if (n && wn <= 0) return 0;
    wchar_t *w = malloc(((size_t)wn + 1) * sizeof(wchar_t));
    if (n) MultiByteToWideChar(cp, 0, (const char *)p, (int)n, w, wn);
    int un = wn ? WideCharToMultiByte(CP_UTF8, 0, w, wn, 0, 0, 0, 0) : 0;
    char *out = malloc((size_t)un + 1);
    if (un) WideCharToMultiByte(CP_UTF8, 0, w, wn, out, un, 0, 0);
    out[un] = 0; free(w);
    *outn = un;
    return out;
}
#else
#include <iconv.h>
char *vbos_enc_utf8(const char *enc, const unsigned char *p, long n, int *outn)
{
    iconv_t cd = iconv_open("UTF-8", enc);
    if (cd == (iconv_t)-1) return 0;
    size_t cap = (size_t)n * 4 + 16, il = (size_t)n, ol = cap;
    char *out = malloc(cap + 1), *op = out, *ip = (char *)p;
    size_t r = iconv(cd, &ip, &il, &op, &ol);
    iconv_close(cd);
    if (r == (size_t)-1) { free(out); return 0; }
    *op = 0; *outn = (int)(op - out);
    return out;
}
#endif
