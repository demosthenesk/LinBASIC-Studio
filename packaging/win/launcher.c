/* launcher.c - "LinBASIC Studio.exe" of the portable package of Windows: starts the IDE with the
 * Python of the package (python\pythonw.exe -m lbstudio <arguments>), from the folder of the .exe.
 * What Python writes (its errors) goes into "LinBASIC Studio.log" next to the .exe (or in %TEMP%); when Python
 * ends with an error in its first seconds the launcher shows it, so the IDE never fails without a word (issue #10:
 * a hidden api-ms-win-core-path-l1-1-0.dll in System32 of Windows 7 broke the paths of Python 3.8).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
 *   i686-w64-mingw32-gcc -municode -mwindows -Os -s launcher.c -o "LinBASIC Studio.exe" */
#include <windows.h>
#include <wchar.h>

#define WAIT_MS 10000                           /* how long a start may fail and still be shown */

static HANDLE open_log(const wchar_t *dir, wchar_t *path, int cap)
{
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE };      /* (inherited by Python) */
    _snwprintf(path, cap - 1, L"%ls\\LinBASIC Studio.log", dir);
    path[cap - 1] = 0;
    HANDLE h = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) return h;
    wchar_t tmp[MAX_PATH + 1];                  /* (a folder that can't be written: %TEMP%) */
    DWORD n = GetTempPathW(MAX_PATH, tmp);
    if (n == 0 || n > MAX_PATH) return INVALID_HANDLE_VALUE;
    _snwprintf(path, cap - 1, L"%lsLinBASIC Studio.log", tmp);
    path[cap - 1] = 0;
    return CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
}

/* the last bytes of the log, as text */
static void log_tail(const wchar_t *path, wchar_t *out, int cap)
{
    out[0] = 0;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    static char buf[2001];
    DWORD size = GetFileSize(h, NULL), got = 0;
    if (size != INVALID_FILE_SIZE && size > 2000) SetFilePointer(h, (LONG)(size - 2000), NULL, FILE_BEGIN);
    if (!ReadFile(h, buf, 2000, &got, NULL)) got = 0;
    CloseHandle(h);
    buf[got] = 0;
    int k = MultiByteToWideChar(CP_ACP, 0, buf, (int)got, out, cap - 1);
    out[k > 0 ? k : 0] = 0;
}

/* Windows 7 and an api-ms-win-core-path-l1-1-0.dll in the system folder of this Python (System32, or SysWOW64
 * for the 32-bit one): Windows 7 has no such DLL; a copy another program put there breaks Python 3.8 */
static int bad_path_dll(wchar_t *path, int cap)
{
    OSVERSIONINFOW v;
    ZeroMemory(&v, sizeof v);
    v.dwOSVersionInfoSize = sizeof v;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    if (!GetVersionExW(&v) || v.dwMajorVersion != 6 || v.dwMinorVersion != 1) return 0;
#pragma GCC diagnostic pop
    wchar_t sys[MAX_PATH + 1];
    UINT n = GetSystemDirectoryW(sys, MAX_PATH);
    if (n == 0 || n > MAX_PATH) return 0;
    _snwprintf(path, cap - 1, L"%ls\\api-ms-win-core-path-l1-1-0.dll", sys);
    path[cap - 1] = 0;
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR args, int show)
{
    static wchar_t dir[32768], line[65536], logpath[32800], tail[2048], msg[8192], dll[MAX_PATH + 64];
    (void)inst; (void)prev; (void)show;
    DWORD n = GetModuleFileNameW(NULL, dir, 32768);
    if (n == 0 || n >= 32768) return 1;
    wchar_t *slash = wcsrchr(dir, L'\\');
    if (slash) *slash = 0;
    _snwprintf(line, 65535, L"\"%ls\\python\\pythonw.exe\" -m lbstudio %ls", dir, args ? args : L"");
    line[65535] = 0;
    HANDLE log = open_log(dir, logpath, 32800);
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    if (log != INVALID_HANDLE_VALUE) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = NULL;
        si.hStdOutput = log;
        si.hStdError = log;
    }
    if (!CreateProcessW(NULL, line, NULL, NULL, log != INVALID_HANDLE_VALUE, 0, NULL, NULL, &si, &pi)) {
        _snwprintf(msg, 1023, L"Can't start %ls\\python\\pythonw.exe (error %lu).\nThe folder of LinBASIC Studio "
                   L"is incomplete: unpack the whole zip again.", dir, GetLastError());
        msg[1023] = 0;
        MessageBoxW(NULL, msg, L"LinBASIC Studio", MB_ICONERROR);
        return 1;
    }
    CloseHandle(pi.hThread);
    if (log != INVALID_HANDLE_VALUE) CloseHandle(log);
    /* the IDE is up after a few seconds; Python that stops at once with an error is shown */
    DWORD code = 0;
    if (WaitForSingleObject(pi.hProcess, WAIT_MS) == WAIT_OBJECT_0 && GetExitCodeProcess(pi.hProcess, &code) &&
            code != 0) {
        if (log != INVALID_HANDLE_VALUE) log_tail(logpath, tail, 2048);
        int k = _snwprintf(msg, 8191, L"LinBASIC Studio could not start: its Python stopped with an error (%lu).\n\n"
                           L"%ls\n\nThe whole message is in %ls.", code,
                           tail[0] ? tail : L"(no message)", log != INVALID_HANDLE_VALUE ? logpath : L"(no log)");
        if (k > 0 && bad_path_dll(dll, MAX_PATH + 64))
            _snwprintf(msg + k, 8191 - k, L"\n\nThis Windows 7 has %ls. Windows 7 has no such file: another program "
                       L"put it there, and it breaks the paths of Python 3.8. Rename it (a Command Prompt as "
                       L"administrator):\n\nren \"%ls\" api-ms-win-core-path-l1-1-0.dll.bak", dll, dll);
        msg[8191] = 0;
        MessageBoxW(NULL, msg, L"LinBASIC Studio", MB_ICONERROR);
        CloseHandle(pi.hProcess);
        return (int)code;
    }
    CloseHandle(pi.hProcess);
    return 0;
}
