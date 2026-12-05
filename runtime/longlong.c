/* longlong.c - LongLong (VBA 7; Phase 20.14, GitHub issue #9): a signed integer of 8 bytes. Its suffix is ^,
 * CLngLng converts to it, VarType gives 20 (vbLongLong), TypeName "LongLong". Arithmetic on it is exact and raises
 * error 6 (Overflow) outside its range; \ and Mod with a LongLong operand work on all 64 bits; a LongLong with a
 * Single or a Double gives a Double, with a Currency a Currency (as a Long does in VB6). VB6 itself has no LongLong:
 * the behaviour is VBA 7's (64-bit Office), on every system here.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbrt_int.h"
#include <math.h>

#define LL_MIN (-9223372036854775807LL - 1)
#define LL_MAX 9223372036854775807LL

vbvar vb_v_ll(vb_i64 x) { vbvar v = vb_v_empty(); v.vt = VT_I8; v.u.ll = x; return v; }

vb_i64 vb_cll(double v)
{
    if (isnan(v)) { vb_raise(6); return 0; }
    double r = vb_round_even(v);
    if (r < -9223372036854775808.0 || r >= 9223372036854775808.0) { vb_raise(6); return 0; }
    return (vb_i64)r;
}

vb_i64 vb_cy2ll(vb_cy c)                       /* a Currency: rounded half to even */
{
    vb_i64 q = c / 10000, r = c % 10000;
    vb_i64 ar = r < 0 ? -r : r;
    if (ar > 5000 || (ar == 5000 && (q & 1))) q += c < 0 ? -1 : 1;
    return q;
}

vb_cy vb_ll2cy(vb_i64 x)
{
    if (x > 922337203685477LL || x < -922337203685477LL) { vb_raise(6); return 0; }
    return (vb_cy)(x * 10000);
}

/* the digits of a String: exact when it is an integer ("  -9223372036854775808 ", "&HFFFFFFFFFFFFFFFF"), else as CDbl */
vb_i64 vb_s2ll(vbs s)
{
    int i = 0, n = s.len;
    while (i < n && (s.p[i] == ' ' || s.p[i] == '\t')) i++;
    while (n > i && (s.p[n - 1] == ' ' || s.p[n - 1] == '\t')) n--;
    if (n - i > 2 && s.p[i] == '&' && (s.p[i + 1] == 'H' || s.p[i + 1] == 'h' || s.p[i + 1] == 'O' || s.p[i + 1] == 'o')) {
        int hex = s.p[i + 1] == 'H' || s.p[i + 1] == 'h';
        vb_u64 u = 0;
        int k = i + 2, digits = 0;
        if (n > k && (s.p[n - 1] == '^' || s.p[n - 1] == '&')) n--;
        for (; k < n; k++, digits++) {
            vb_wchar c = s.p[k];
            int d = c >= '0' && c <= '9' ? c - '0' : hex && c >= 'a' && c <= 'f' ? c - 'a' + 10 :
                    hex && c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0 || d >= (hex ? 16 : 8)) break;
            if (u >> (hex ? 60 : 61)) { vb_raise(6); return 0; }
            u = u * (hex ? 16 : 8) + (vb_u64)d;
        }
        if (k == n && digits) return (vb_i64)u;
    }
    int k = i, neg = 0;
    if (k < n && (s.p[k] == '-' || s.p[k] == '+')) { neg = s.p[k] == '-'; k++; }
    if (k < n) {
        vb_u64 u = 0;
        int j = k, over = 0;
        for (; j < n && s.p[j] >= '0' && s.p[j] <= '9'; j++) {
            if (u > 1844674407370955160ull) over = 1;   /* (u * 10 + 9 would not fit in 64 bits) */
            u = u * 10 + (vb_u64)(s.p[j] - '0');
        }
        if (j == n) {                           /* only digits: exact */
            if (over || u > (vb_u64)LL_MAX + (neg ? 1u : 0u)) { vb_raise(6); return 0; }
            return neg ? (vb_i64)(0ull - u) : (vb_i64)u;
        }
    }
    double d = vb_s2d(s);
    return vb_errpend ? 0 : vb_cll(d);
}

vb_i64 vb_add_ll(vb_i64 a, vb_i64 b) { vb_i64 r; if (__builtin_add_overflow(a, b, &r)) { vb_raise(6); return 0; } return r; }
vb_i64 vb_sub_ll(vb_i64 a, vb_i64 b) { vb_i64 r; if (__builtin_sub_overflow(a, b, &r)) { vb_raise(6); return 0; } return r; }
vb_i64 vb_mul_ll(vb_i64 a, vb_i64 b) { vb_i64 r; if (__builtin_mul_overflow(a, b, &r)) { vb_raise(6); return 0; } return r; }
vb_i64 vb_idiv_ll(vb_i64 a, vb_i64 b)
{
    if (b == 0) { vb_raise(11); return 0; }
    if (a == LL_MIN && b == -1) { vb_raise(6); return 0; }
    return a / b;
}
vb_i64 vb_mod_ll(vb_i64 a, vb_i64 b)
{
    if (b == 0) { vb_raise(11); return 0; }
    if (b == -1) return 0;
    return a % b;
}
vb_i64 vb_abs_ll(vb_i64 v) { if (v == LL_MIN) { vb_raise(6); return 0; } return v < 0 ? -v : v; }

static void ll_text(vb_i64 v, char *out)        /* (not printf's %lld: the C library of Windows) */
{
    char t[24]; int n = 0;
    vb_u64 u = v < 0 ? 0ull - (vb_u64)v : (vb_u64)v;
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u);
    int k = 0;
    if (v < 0) out[k++] = '-';
    while (n) out[k++] = t[--n];
    out[k] = 0;
}
vbs vb_cstr_ll(vb_i64 v) { char b[24]; ll_text(v, b); return vb_sascii(b); }
vbs vb_str_ll(vb_i64 v) { char b[25]; b[0] = ' '; ll_text(v, b + 1); return vb_sascii(v < 0 ? b + 1 : b); }

/* a Variant as a LongLong */
vb_i64 vb_v2ll(vbvar v)
{
    if (v.vt == VT_DISPATCH) { v = vb_v_letval(v); if (vb_errpend) return 0; }
    switch (v.vt) {
    case VT_I8: return v.u.ll;
    case VT_EMPTY: return 0;
    case VT_I2: case VT_BOOL: return v.u.i;
    case VT_I4: return v.u.l;
    case VT_UI1: return v.u.b;
    case VT_CY: return vb_cy2ll(v.u.cy);
    case VT_DECIMAL: return vb_dec2i64(v, LL_MIN, LL_MAX);
    case VT_R4: return vb_cll(v.u.f);
    case VT_R8: case VT_DATE: return vb_cll(v.u.d);
    case VT_BSTR: return vb_s2ll(v.u.s);
    case VT_NULL: vb_raise(94); return 0;
    default: vb_raise(13); return 0;
    }
}

/* Hex$ / Oct$ of a Variant: as many digits as its subtype has (an Integer 16 bits, a LongLong 64) */
static vbs hexoct_v(vbvar v, int oct)
{
    if (v.vt == VT_DISPATCH) { v = vb_v_letval(v); if (vb_errpend) return vb_stmp(0); }
    switch (v.vt) {
    case VT_I8: return oct ? vb_oct(v.u.ll, 8) : vb_hex(v.u.ll, 8);
    case VT_EMPTY: return vb_sascii("0");
    case VT_I2: case VT_BOOL: case VT_UI1: { vb_i32 x = vb_v2l(v); return oct ? vb_oct(x, 2) : vb_hex(x, 2); }
    default: { vb_i32 x = vb_v2l(v); return vb_errpend ? vb_stmp(0) : oct ? vb_oct(x, 4) : vb_hex(x, 4); }
    }
}
vbs vb_hex_v(vbvar v) { return hexoct_v(v, 0); }
vbs vb_oct_v(vbvar v) { return hexoct_v(v, 1); }
