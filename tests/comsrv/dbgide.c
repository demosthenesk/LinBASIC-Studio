/* dbgide.c - the IDE's side of a run of an ActiveX DLL with break points (Phase 21, open items): as
 * ide/lbstudio/runner.py does on Windows (start_component, _session_begin): the server was made with the hooks of the
 * debugger (lbvc --debug); <server>.dbg next to it names this pipe; a program that calls the server (comcli.exe)
 * starts; its code stops at the break points: where (break), the locals there, the call stack, then it goes on.
 *   dbgide <server> <client> <trap> <module> <line> [<module> <line> ...]     -> its transcript on stdout
 * (trap: Error Trapping, 1 Break in Class Module - the IDE's default -, 2 Break on Unhandled Errors). At a break of
 * an error it goes on with the error (Alt+F5: errgo): the client gets it.
 * The client's own output goes to cli.txt (the test compares it with comcli.txt too).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static HANDLE pipe_h;
static char inbuf[65536];
static int inlen;

static void put(const char *s)
{
    DWORD k;
    WriteFile(pipe_h, s, (DWORD)strlen(s), &k, 0);
    WriteFile(pipe_h, "\n", 1, &k, 0);
}
/* a line of the server; 0: the connection ended */
static int line(char *out, int cap)
{
    for (;;) {
        char *nl = memchr(inbuf, '\n', (size_t)inlen);
        if (nl) {
            int n = (int)(nl - inbuf);
            if (n >= cap) n = cap - 1;
            memcpy(out, inbuf, (size_t)n); out[n] = 0;
            inlen -= (int)(nl - inbuf) + 1;
            memmove(inbuf, nl + 1, (size_t)inlen);
            return 1;
        }
        DWORD k = 0;
        if (inlen >= (int)sizeof inbuf - 1 ||
            !ReadFile(pipe_h, inbuf + inlen, (DWORD)(sizeof inbuf - 1 - inlen), &k, 0) || !k)
            return 0;
        inlen += (int)k;
    }
}
static void tabs(char *s) { for (; *s; s++) if (*s == '\t') *s = ' '; }

int main(int argc, char **argv)
{
    if (argc < 6) { fprintf(stderr, "usage: dbgide <server> <client> <trap> <module> <line> ...\n"); return 2; }
    setvbuf(stdout, 0, _IONBF, 0);
    char name[128], dbg[MAX_PATH + 8];
    snprintf(name, sizeof name, "\\\\.\\pipe\\lbdbgtest-%lu-debug", GetCurrentProcessId());
    pipe_h = CreateNamedPipeA(name, PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT, 1, 65536,
                              65536, 0, 0);
    if (pipe_h == INVALID_HANDLE_VALUE) { printf("no pipe\n"); return 1; }
    snprintf(dbg, sizeof dbg, "%s.dbg", argv[1]);
    FILE *f = fopen(dbg, "w");
    if (!f) { printf("no %s\n", dbg); return 1; }
    fprintf(f, "%s\n", name);
    fclose(f);

    SECURITY_ATTRIBUTES sa = { sizeof sa, 0, TRUE };
    HANDLE out = CreateFileA("cli.txt", GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, 0);
    STARTUPINFOA si; PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si); si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = out; si.hStdError = out;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    if (!CreateProcessA(argv[2], 0, 0, 0, TRUE, 0, 0, 0, &si, &pi)) { printf("the client did not start\n"); return 1; }
    CloseHandle(out);
    printf("client started\n");

    /* the server connects at its first object (its registration: vb_dbg_init) */
    if (!ConnectNamedPipe(pipe_h, 0) && GetLastError() != ERROR_PIPE_CONNECTED) { printf("no connection\n"); return 1; }
    char l[16384];
    int breaks = 0;
    while (line(l, sizeof l)) {
        if (!strcmp(l, "hello")) {
            printf("hello\n");
            char tr[32];
            snprintf(tr, sizeof tr, "trap %s", argv[3]);
            put(tr);
            for (int i = 4; i + 1 < argc; i += 2) {
                char bp[300];
                snprintf(bp, sizeof bp, "bp+ %s %s", argv[i], argv[i + 1]);
                put(bp);
            }
            put("go");
            continue;
        }
        if (!strncmp(l, "break\t", 6)) {
            int err = strstr(l, "\terror") != 0;
            tabs(l);
            printf("%s\n", l);
            put("locals");
            while (line(l, sizeof l) && strcmp(l, "end")) { tabs(l); printf("  %s\n", l); }
            put("stack");
            while (line(l, sizeof l) && strcmp(l, "end")) { tabs(l); printf("  %s\n", l); }
            breaks++;
            put(err ? "errgo" : "go");
            continue;
        }
        tabs(l);
        printf("(%s)\n", l);
    }
    printf("the connection ended\n");
    WaitForSingleObject(pi.hProcess, 60000);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    printf("client: %lu, breaks: %d\n", (unsigned long)code, breaks);
    DeleteFileA(dbg);
    return 0;
}
