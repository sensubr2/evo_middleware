/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/clib.h>

/* macro */

#if SII_CPU_BITS == 32
#define SII_CLIB_MEMCHR_MAGIC 0x7EFEFEFF
#elif SII_CPU_BITS == 64
#define SII_CLIB_MEMCHR_MAGIC 0x7EFEFEFEFEFEFEFF
#endif

#if SII_CPU_BITS == 32
#define SII_CLIB_MEMXXX_SHIFT 2
#elif SII_CPU_BITS == 64
#define SII_CLIB_MEMXXX_SHIFT 3
#endif

/* API */

void *
sii_memchr(void *in_buf, sii_int in_c, sii_int in_count)
{
    sii_byte *p;
    sii_cpu_word *wp, cccc, n;

    /* Test a few bytes to make p aligned */
    for (p = in_buf; in_count > 0 && !SII_ADDRESSALIGN(p, sii_sizeof(sii_cpu_word)); p++, in_count--) {
        if (*p == in_c) {
            return p;
        }
    }

    /* The trick is based on carry propagation of addition */
    wp = sii_reint_cast(sii_cpu_word *, p);
    cccc = sii_numeric_cast(sii_cpu_word, (in_c | (in_c << 8)));
    cccc |= cccc << 16;
#if SII_CPU_BITS == 64
    cccc |= cccc << 32;
#endif
    while (in_count >= sii_sizeof(sii_cpu_word)) {
        n = *wp ^ cccc; /* Set the bytes containing in_c to zero */
        if (((n + SII_CLIB_MEMCHR_MAGIC) ^ ~n) & ~SII_CLIB_MEMCHR_MAGIC) {
            /* One of carry detection bits (0x81010100) remains unchanged after adding 0x7EFEFEFF to n */
            /* Now test where the zero byte is.
               + All the tests fail when the most significant byte is 0x80.
               + Cannot use bitwise-and because of endian problem.  */
            p = sii_reint_cast(sii_byte *, wp);
            if (p[0] == in_c) {
                return p;
            }
            if (p[1] == in_c) {
                return p + 1;
            }
            if (p[2] == in_c) {
                return p + 2;
            }
            if (p[3] == in_c) {
                return p + 3;
            }
#if SII_CPU_BITS == 64
            if (p[4] == in_c) {
                return p + 4;
            }
            if (p[5] == in_c) {
                return p + 5;
            }
            if (p[6] == in_c) {
                return p + 6;
            }
            if (p[7] == in_c) {
                return p + 7;
            }
#endif
        }
        wp++; in_count -= sii_sizeof(sii_cpu_word);
    }

    for (p = sii_reint_cast(sii_byte *, wp); in_count > 0; p++, in_count--) {
        if (*p == in_c) {
            return p;
        }
    }
    return sii_nil;
}

sii_int
sii_memcmp(void *in_buf1, void *in_buf2, sii_int in_count)
{
    sii_byte *p, *q;
    sii_cpu_word *pp, *qq;
    sii_int n;

    p = in_buf1; q = in_buf2;

    if (in_count > sii_sizeof(sii_cpu_word)) {
        /* Compare a few bytes to make p aligned */
        for (; !SII_ADDRESSALIGN(p, sii_sizeof(sii_cpu_word)); in_count--) {
            /* No need to test in_count > 0 (guaranteed by the if statement above) */
            if (*p != *q) {
                return *p < *q ? -1 : 1;
            }
            p++; q++;
        }
        if (SII_ADDRESSALIGN(q, sii_sizeof(sii_cpu_word))) {
            /* Compare one cpu word at a time */
            n = in_count >> SII_CLIB_MEMXXX_SHIFT;
            pp = sii_reint_cast(sii_cpu_word *, p); qq = sii_reint_cast(sii_cpu_word *, q);
            for (; n > 0; n--) {
                if (*pp != *qq) {
                    in_count = sii_sizeof(sii_cpu_word);
                    goto byte_compare;  /* jump to strange place...dirty */
                }
                pp++; qq++;
            }
            in_count &= sii_sizeof(sii_cpu_word) - 1;
byte_compare:
            p = sii_reint_cast(sii_byte *, pp); q = sii_reint_cast(sii_byte *, qq);
        }
    }

    for (; in_count > 0; in_count--) {
        if (*p != *q) {
            return *p < *q ? -1 : 1;
        }
        p++; q++;
    }
    return 0;
}

void *
sii_memcpy(void *in_dest, void *in_src, sii_int in_count)
{
    sii_int n;
    sii_byte *d, *s;
    sii_cpu_word *dd, *ss;

    d = in_dest; s = in_src;

    if (in_count >= sii_sizeof(sii_cpu_word) * 4) {
        /* Copy a few bytes to make d aligned */
        for (; !SII_ADDRESSALIGN(d, sii_sizeof(sii_cpu_word)); in_count--) {
            /* No need to test in_count > 0 (guaranteed by the if statement above) */
            *d++ = *s++;
        }
        if (SII_ADDRESSALIGN(s, sii_sizeof(sii_cpu_word))) {
            /* Copy 4 cpu words at a time */
            n = in_count >> (SII_CLIB_MEMXXX_SHIFT + 2);
            dd = sii_reint_cast(sii_cpu_word *, d); ss = sii_reint_cast(sii_cpu_word *, s);
            for (; n > 0; n--) {
                dd[0] = ss[0]; dd[1] = ss[1];
                dd[2] = ss[2]; dd[3] = ss[3];
                dd += 4; ss += 4;
            }
            in_count &= sii_sizeof(sii_cpu_word) * 4 - 1;
            /* Copy one cpu word at a time */
            n = in_count >> SII_CLIB_MEMXXX_SHIFT;
            for (; n > 0; n--) {
                *dd++ = *ss++;
            }
            in_count &= sii_sizeof(sii_cpu_word) - 1;
            /* Copy the remaining bytes (fall out of the loop) */
            d = sii_reint_cast(sii_byte *, dd); s = sii_reint_cast(sii_byte *, ss);
        }
    }

    for (; in_count > 0; in_count--) {
        *d++ = *s++;
    }

    return in_dest;
}

void *
sii_memmove(void *in_dest, void *in_src, sii_int in_count)
{
    sii_byte *d, *s;
    sii_cpu_word *dd, *ss;
    sii_int n;

    d = in_dest; s = in_src;

    if (d != s) {
        if (s < d && d < s + in_count) {
            d += in_count; s += in_count;
            if (in_count >= sii_sizeof(sii_cpu_word) * 4) {
                /* Copy a few bytes to make d aligned */
                for (; !SII_ADDRESSALIGN(d, sii_sizeof(sii_cpu_word)); in_count--) {
                    /* No need to test in_count > 0 (guaranteed by the if statement above) */
                    *--d = *--s;
                }
                if (SII_ADDRESSALIGN(s, sii_sizeof(sii_cpu_word))) {
                    /* Copy 4 cpu words at a time */
                    n = in_count >> (SII_CLIB_MEMXXX_SHIFT + 2);
                    dd = sii_reint_cast(sii_cpu_word *, d); ss = sii_reint_cast(sii_cpu_word *, s);
                    for (; n > 0; n--) {
                        dd -= 4; ss -= 4;
                        /* Copy 4 words in reverse order */
                        dd[3] = ss[3]; dd[2] = ss[2];
                        dd[1] = ss[1]; dd[0] = ss[0];
                    }
                    in_count &= sii_sizeof(sii_cpu_word) * 4 - 1;
                    /* Copy one cpu word at a time */
                    n = in_count >> SII_CLIB_MEMXXX_SHIFT;
                    for (; n > 0; n--) {
                        *--dd = *--ss;
                    }
                    in_count &= sii_sizeof(sii_cpu_word) - 1;
                    /* Copy the remaining bytes (fall out of the loop) */
                    d = sii_reint_cast(sii_byte *, dd); s = sii_reint_cast(sii_byte *, ss);
                }
            }
            for (; in_count > 0; in_count--) {
                *--d = *--s;
            }
        } else {
            sii_memcpy(d, s, in_count);
        }
    }
    return in_dest;
}

void *
sii_memset(void *in_dest, sii_int in_c, sii_int in_count)
{
    sii_cpu_word cccc, *dd;
    sii_byte *d;
    sii_int n;

    d = in_dest;

    if (in_count > sii_sizeof(sii_cpu_word)) {
        /* Set a few bytes to make d aligned */
        for (; !SII_ADDRESSALIGN(d, sii_sizeof(sii_cpu_word)); d++, in_count--) {
            /* No need to test in_count > 0 (guaranteed by the if statement above) */
            *d = sii_numeric_cast(sii_byte, in_c);
        }
        cccc = sii_numeric_cast(sii_cpu_word, (in_c | (in_c << 8)));
        cccc |= cccc << 16;
#if SII_CPU_BITS == 64
        cccc |= cccc << 32;
#endif
        /* Set 4 cpu words at a time */
        n = in_count >> (SII_CLIB_MEMXXX_SHIFT + 2);
        dd = sii_reint_cast(sii_cpu_word *, d);
        for (; n > 0; n--) {
            dd[0] = cccc; dd[1] = cccc;
            dd[2] = cccc; dd[3] = cccc;
            dd += 4;
        }
        in_count &= sii_sizeof(sii_cpu_word) * 4 - 1;
        /* Set one cpu word at a time */
        n = in_count >> SII_CLIB_MEMXXX_SHIFT;
        for (; n > 0; n--) {
            *dd++ = cccc;
        }
        in_count &= sii_sizeof(sii_cpu_word) - 1;
        /* Set the remaining bytes (fall out of the loop) */
        d = sii_reint_cast(sii_byte *, dd);
    }

    for (; in_count > 0; in_count--) {
        *d++ = sii_numeric_cast(sii_byte, in_c);
    }

    return in_dest;
}
