/* lbx.c - procedures of an object file for tests/link/t_link: Declare ... Lib "lbx.obj" (Windows, COFF) and
 * Lib "lbx.o" (Linux, ELF). The same file is a DLL for the VB6 oracle (VB-TESTS/DEV-15/link).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
 *   win32: i686-w64-mingw32-gcc -O1 -fno-asynchronous-unwind-tables -D__USE_MINGW_ANSI_STDIO=0 -c lbx.c -o ../win32/lbx.obj
 *   win64: x86_64-w64-mingw32-gcc (the same) -o ../win64/lbx.obj;   linux: gcc -O1 -fPIC -c lbx.c -o ../linux/lbx.o */
#include <string.h>
#include <stdio.h>
#ifdef _WIN32
#define STD __stdcall
#define EXP __declspec(dllexport)
#else
#define STD
#define EXP
#endif
static int calls;
static char buf[100];
EXP int STD LbxAdd(int a, int b) { calls++; return a + b; }
EXP double STD LbxMulD(double a, double b) { calls++; return a * b; }
EXP float STD LbxHalfF(float f) { calls++; return f / 2; }
EXP long long STD LbxCurAdd(long long a, long long b) { calls++; return a + b; }   /* Currency: 10000ths */
EXP double STD LbxMix(int a, double b, float c, long long d, short e, unsigned char f)
{ calls++; return a + b + c + d / 10000.0 + e + f; }
EXP int STD LbxStrLen(const char *s) { calls++; return (int)strlen(s); }
EXP void STD LbxUpper(char *s) { calls++; for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32; }
EXP void STD LbxSwap(int *a, int *b) { int t = *a; *a = *b; *b = t; calls++; }
EXP int STD LbxFormat(int v, char *out, int cap) { calls++; sprintf(buf, "<%d>", v); strncpy(out, buf, cap); return (int)strlen(buf); }
EXP int STD LbxCalls(void) { return calls; }
EXP double STD LbxMany(int a1, double a2, int a3, double a4, int a5, double a6, int a7, double a8, int a9, double a10)
{ return a1 + a2 * 2 + a3 * 3 + a4 * 4 + a5 * 5 + a6 * 6 + a7 * 7 + a8 * 8 + a9 * 9 + a10 * 10; }
/* C (cdecl): Declare ... CDecl Lib (VB6 takes the word but calls them as __stdcall) */
EXP int LbxSubC(int a, int b) { calls++; return a - b; }
EXP double LbxDivC(double a, double b) { calls++; return a / b; }
