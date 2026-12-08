/* lbv.c - variadic C procedures of an object file for tests/link/t_vararg (issue #11): Declare ... CDecl Lib
 * "lbv.obj" (Windows, COFF) / "lbv.o" (Linux, ELF) with ByVal ParamArray Args() As Any (the arguments of "...") and
 * ByRef ParamArray Args() As Any (a va_list of them).
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
 *   win32: i686-w64-mingw32-gcc -O1 -fno-asynchronous-unwind-tables -D__USE_MINGW_ANSI_STDIO=0 -c lbv.c -o ../win32/lbv.obj
 *   win64: x86_64-w64-mingw32-gcc (the same) -o ../win64/lbv.obj;   linux: gcc -O1 -fPIC -c lbv.c -o ../linux/lbv.o */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* the sum of n doubles */
double LbvSum(int n, ...)
{
    va_list ap;
    double s = 0;
    va_start(ap, n);
    while (n-- > 0) s += va_arg(ap, double);
    va_end(ap);
    return s;
}

/* each argument as spec says (i int, d double, s string, q long long), written into out; the number of them */
static int mix(char *out, const char *spec, va_list ap)
{
    int n = 0;
    char *o = out;
    *o = 0;
    for (; *spec; spec++, n++) {
        switch (*spec) {
        case 'i': o += sprintf(o, "i%d;", va_arg(ap, int)); break;
        case 'd': o += sprintf(o, "d%.3f;", va_arg(ap, double)); break;
        case 's': { const char *s = va_arg(ap, const char *); o += sprintf(o, "s%s;", s ? s : "(null)"); break; }
        case 'q': { long long q = va_arg(ap, long long); o += sprintf(o, "q%d/%d;", (int)(q / 100000), (int)(q % 100000)); break; }
        default: return -1;
        }
    }
    return n;
}

int LbvMix(char *out, const char *spec, ...)
{
    va_list ap;
    va_start(ap, spec);
    int n = mix(out, spec, ap);
    va_end(ap);
    return n;
}

int LbvList(char *out, const char *spec, va_list ap) { return mix(out, spec, ap); }
