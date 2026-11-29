/* mycode.c - the example of the README (C and assembler code: object files), built as in its table:
 *   win32: i686-w64-mingw32-gcc -c -O2 -fno-asynchronous-unwind-tables -D__USE_MINGW_ANSI_STDIO=0 mycode.c -o win32/mycode.obj
 *   win64: x86_64-w64-mingw32-gcc (the same) -o win64/mycode.obj
 *   linux: gcc -c -O2 -fPIC mycode.c -o linux/mycode.o */
#include <string.h>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#define API __stdcall               /* what Declare calls by default */
#else
#define API
#endif

typedef struct { int left, top, right, bottom; } RECTL_;   /* Type RECTL: four Longs */

int API AddS(int a, int b) { return a + b; }

int AddC(int a, int b) { return a + b; }                     /* a C procedure: Declare ... CDecl */

double API Average(const double *v, int n)                   /* v(0) ByRef: the first element of the array */
{
    double s = 0;
    int i;
    for (i = 0; i < n; i++) s += v[i];
    return n ? s / n : 0;
}

void API Upper(char *s)                                      /* ByVal As String: the procedure may change it */
{
    for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32;
}

int API Area(const RECTL_ *r) { return (r->right - r->left) * (r->bottom - r->top); }

long long API AddTax(long long price, int percent)           /* Currency: the number x 10000 */
{
    return price + price * percent / 100;
}

#ifdef _WIN32
BSTR API Hello(const char *name)                             /* As String: a BSTR of ANSI bytes */
{
    char buf[100];
    sprintf(buf, "Hello, %s!", name);
    CharUpperA(buf + 7);                                     /* user32 */
    return SysAllocStringByteLen(buf, (UINT)strlen(buf));    /* oleaut32 */
}
#else
const char *Hello(const char *name)                          /* Linux: a C string */
{
    static char buf[100];
    char *p;
    snprintf(buf, sizeof buf, "Hello, %s!", name);
    for (p = buf + 7; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
    return buf;
}
#endif
