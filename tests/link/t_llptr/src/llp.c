/* llp.c - procedures of an object file for tests/link/t_llptr (issue #13, after 1.8.0): addresses as ByVal ... As
 * LongLong (long long here, so the call is the same on win32, win64 and Linux). A parameter whose name says it is a
 * pointer (pDst, pSrc, pData) gets the real address of a VarPtr / StrPtr / AddressOf number; Value stays a number.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later.
 *   win32: i686-w64-mingw32-gcc -O1 -fno-asynchronous-unwind-tables -c llp.c -o ../win32/llp.obj
 *   win64: x86_64-w64-mingw32-gcc (the same) -o ../win64/llp.obj;   linux: gcc -O1 -fPIC -c llp.c -o ../linux/llp.o */
#include <stdint.h>
#include <string.h>

/* the number itself */
long long llp_id(long long Value)
{
    return Value;
}

/* cb bytes from pSrc to pDst */
int llp_copy(long long pDst, long long pSrc, int cb)
{
    memcpy((void *)(intptr_t)pDst, (const void *)(intptr_t)pSrc, (size_t)cb);
    return cb;
}

/* the sum of the n bytes at pData */
int llp_sum(long long pData, int n)
{
    const unsigned char *p = (const unsigned char *)(intptr_t)pData;
    int s = 0;
    while (n-- > 0) s += *p++;
    return s;
}
