/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/clib.h>

#define MEMCHR_BUF_LEN (sii_sizeof(sii_cpu_word) * 4)
    /* x4 means (1+1x2loops+1) */

SII_UT_TESTCASE(sii_nil) void
test_memchr(utFTestFixture *in_fixture)
{
    sii_byte b[MEMCHR_BUF_LEN];
    sii_byte *p;
    sii_int top, len, pos, i;

    for (i = 0; i < MEMCHR_BUF_LEN; i++) {
        b[i] = sii_numeric_cast(sii_byte, i);
    }

    p = sii_memchr(b, 0, MEMCHR_BUF_LEN);
    SII_UT_ASSERT(p == b);
    SII_UT_ASSERT(*p == 0);

    p = sii_memchr(b, MEMCHR_BUF_LEN -1, MEMCHR_BUF_LEN);
    SII_UT_ASSERT(p == &b[MEMCHR_BUF_LEN -1]);
    SII_UT_ASSERT(*p == (MEMCHR_BUF_LEN -1));

    p = sii_memchr(b, -1, MEMCHR_BUF_LEN);
    SII_UT_ASSERT(p == sii_nil); /* not found */

    p = sii_memchr(b, 3, 0);
    SII_UT_ASSERT(p == sii_nil); /* not found */
    p = sii_memchr(b, 3, -1);
    SII_UT_ASSERT(p == sii_nil); /* not found */
    /* NG: sii_memchr(sii_nil, 1, MEMCHR_BUF_LEN); */

    /* check for various address alignments */
    for (top = 0; top < sii_sizeof(sii_cpu_word); top++) {
        for (len = 1; len <= MEMCHR_BUF_LEN - top; len++) {
            for (pos = 0; pos < len; pos++) {
                p = sii_memchr(&b[top], b[top + pos], len);
                if (!SII_UT_ASSERT((sii_byte *)p == &b[top + pos])) {
                    goto exit_loops1;
                }
            }
        }
    }
exit_loops1:
    return;
}

#define MEMCMP_BUF_LEN (sii_sizeof(sii_cpu_word) * 4)
    /* x4 means (1+1x2loops+1) */

SII_UT_TESTCASE(sii_nil) void
test_memcmp(utFTestFixture *in_fixture)
{
    sii_byte b0[MEMCMP_BUF_LEN];
    sii_byte b1[MEMCMP_BUF_LEN + sii_sizeof(sii_cpu_word)];
    sii_int top, len, pos, off, n, i;

    for (i = 0; i < MEMCMP_BUF_LEN; i++) {
        b0[i] = b1[i] = 0x00;
    }
    for ( ; i < MEMCMP_BUF_LEN + sii_sizeof(sii_cpu_word); i++) {
        b1[i] = 0x00;
    }

    n = sii_memcmp(b0, b1, MEMCMP_BUF_LEN);
    SII_UT_ASSERT(n == 0);
    b0[0] = 0x01;
    n = sii_memcmp(b0, b1, MEMCMP_BUF_LEN);
    SII_UT_ASSERT(n == 1);
    b1[0] = 0x02;
    n = sii_memcmp(b0, b1, MEMCMP_BUF_LEN);
    SII_UT_ASSERT(n == -1);

    b0[0] = b1[0] = 0x00;

    b0[MEMCMP_BUF_LEN-1] = 1;
    n = sii_memcmp(b0, b1, MEMCMP_BUF_LEN);
    SII_UT_ASSERT(n == 1);
    b1[MEMCMP_BUF_LEN-1] = 2;
    n = sii_memcmp(b0, b1, MEMCMP_BUF_LEN);
    SII_UT_ASSERT(n == -1);

    b0[MEMCMP_BUF_LEN-1] = b1[MEMCMP_BUF_LEN-1] = 0x00;

    n = sii_memcmp(b0, b1, 0);
    SII_UT_ASSERT(n == 0);
    n = sii_memcmp(b0, b1, -1);
    SII_UT_ASSERT(n == 0);
    /* NG: sii_memcmp(sii_nil, b1, MEMCMP_BUF_LEN); */
    /* NG: sii_memcmp(b0, sii_nil, MEMCMP_BUF_LEN); */

    /* check for various address alignments */
    for (top = 0; top < sii_sizeof(sii_cpu_word); top++) {
        for (len = 1; len <= MEMCMP_BUF_LEN - top; len++) {
            for (pos = 0; pos < len; pos++) {
                for (off = 0; off < sii_sizeof(sii_cpu_word); off++) {
                    b0[top + pos] = 0x55;
                    n = sii_memcmp(&b0[top], &b1[top + off], len);
                    if (!SII_UT_ASSERT(n > 0)) {
                        goto exit_loops1;
                    }
                    b0[top + pos] = 0x00;
                }
            }
        }
    }
exit_loops1:
    return;
}

#define MEMCPY_BUF_LEN (sii_sizeof(sii_cpu_word) * 10)
    /* x10 means (1+4x2loops+1) */

SII_UT_TESTCASE(sii_nil) void
test_memcpy(utFTestFixture *in_fixture)
{
    sii_byte d[MEMCPY_BUF_LEN];
    sii_byte s[MEMCPY_BUF_LEN + sii_sizeof(sii_cpu_word)];
    sii_int top, len, off, i;
    sii_byte *p;

    for (i = 0; i < MEMCPY_BUF_LEN + sii_sizeof(sii_cpu_word); i++) {
        s[i] = sii_numeric_cast(sii_byte, i);
    }

    p = sii_memcpy(d, s, MEMCPY_BUF_LEN);
    SII_UT_ASSERT(p == d);
    SII_UT_ASSERT(sii_memcmp(d, s, MEMCPY_BUF_LEN)==0);
    p = sii_memcpy(d, &s[2], 0);
    SII_UT_ASSERT(sii_memcmp(d, s, MEMCPY_BUF_LEN)==0); /* must not be modified */
    p = sii_memcpy(d, &s[2], -1);
    SII_UT_ASSERT(sii_memcmp(d, s, MEMCPY_BUF_LEN)==0); /* must not be modified */
    /* NG: sii_memcpy(sii_nil, s, MEMCPY_BUF_LEN); */
    /* NG: sii_memcpy(d, sii_nil, MEMCPY_BUF_LEN); */
    /* NG: sii_memcpy(&d[3], d, MEMCPY_BUF_LEN); */
    p = sii_memcpy(&d[2], &s[5], 2);
    SII_UT_ASSERT(p == &d[2]);
    SII_UT_ASSERT(d[1] == s[1] && d[2] == s[5] && d[3] == s[6] && d[4] == s[4]);

    /* check for various address alignments */
    for (top = 0; top < sii_sizeof(sii_cpu_word); top++) {
        for (len = 1; len <= MEMCPY_BUF_LEN - top; len++) {
            for (off = 0; off < sii_sizeof(sii_cpu_word); off++) {
                for (i = 0; i < MEMCPY_BUF_LEN; i++) {
                    d[i] = 0xFF;
                }
                p = sii_memcpy(&d[top], &s[top + off], len);
                if (!SII_UT_ASSERT((sii_byte *)p == &d[top])) {
                    goto exit_loops1;
                }
                for (i = 0; i < top; i++) {
                    if (!SII_UT_ASSERT(d[i] == 0xFF)) {
                        goto exit_loops1;
                    }
                }
                for (; i < top + len; i++) {
                    if (!SII_UT_ASSERT(d[i] == s[off + i])) {
                        goto exit_loops1;
                    }
                }
                for (; i < MEMCPY_BUF_LEN; i++) {
                    if (!SII_UT_ASSERT(d[i] == 0xFF)) {
                        goto exit_loops1;
                    }
                }
            }
        }
    }
exit_loops1:
    return;
}

#define MEMMOVE_BUF_LEN (sii_sizeof(sii_cpu_word) * 10)
    /* x10 means (1+4x2loops+1) */

SII_UT_TESTCASE(sii_nil) void
test_memmove(utFTestFixture *in_fixture)
{
    sii_byte b0[MEMMOVE_BUF_LEN + sii_sizeof(sii_cpu_word) * 2];
    sii_byte b1[MEMMOVE_BUF_LEN + sii_sizeof(sii_cpu_word) * 2];
    sii_int top, len, off, i;
    sii_byte *s, *d, *p;

    for (i = 0; i < MEMMOVE_BUF_LEN + sii_sizeof(sii_cpu_word) * 2; i++) {
        b0[i] = sii_numeric_cast(sii_byte, i);
    }

    sii_memcpy(b1, b0, MEMMOVE_BUF_LEN);
    p = sii_memmove(&b1[0], &b1[1], 0);
    SII_UT_ASSERT(sii_memcmp(b1, b0, MEMMOVE_BUF_LEN)==0); /* not be modified */
    p = sii_memmove(&b1[0], &b1[1], -1);
    SII_UT_ASSERT(sii_memcmp(b1, b0, MEMMOVE_BUF_LEN)==0); /* not be modified */
    p = sii_memmove(&b1[6], &b1[3], 4);
    SII_UT_ASSERT(p == &b1[6]);
    SII_UT_ASSERT(b1[5] == b0[5] && b1[6] == b0[3] && b1[7] == b0[4] && b1[8] == b0[5] && b1[9] == b0[6] && b1[10] == b0[10]);
    /* NG: sii_memmove(sii_nil, b1, MEMMOVE_BUF_LEN) */
    /* NG: sii_memmove(b1, sii_nil, MEMMOVE_BUF_LEN) */

    /* check for various address alignments */
    s = &b1[0];
    d = &b1[sii_sizeof(sii_cpu_word)];
    for (top = 0; top < sii_sizeof(sii_cpu_word); top++) {
        for (len = 1; len <= MEMMOVE_BUF_LEN - top; len++) {
            for (off = 0; off < sii_sizeof(sii_cpu_word) * 2; off++) {
                for (i = 0; i < MEMMOVE_BUF_LEN + sii_sizeof(sii_cpu_word) * 2; i++) {
                    s[i] = b0[i];
                }
                p = sii_memmove(&d[top], &s[top + off], len);
                if (!SII_UT_ASSERT((sii_byte *)p == &d[top])) {
                    goto exit_loops1;
                }
                for (i = 0; i < sii_sizeof(sii_cpu_word) + top; i++) {
                    if (!SII_UT_ASSERT(s[i] == b0[i])) {
                        goto exit_loops1;
                    }
                }
                for (; i < sii_sizeof(sii_cpu_word) + top + len; i++) {
                    if (!SII_UT_ASSERT(s[i] == b0[off + i - sii_sizeof(sii_cpu_word)])) {
                        goto exit_loops1;
                    }
                }
                for (; i < MEMMOVE_BUF_LEN + sii_sizeof(sii_cpu_word); i++) {
                    if (!SII_UT_ASSERT(s[i] == b0[i])) {
                        goto exit_loops1;
                    }
                }
            }
        }
    }
exit_loops1:
    return;
}

#define MEMSET_BUF_LEN (sii_sizeof(sii_cpu_word) * 10)
    /* x10 means (1+4x2loops+1) */

SII_UT_TESTCASE(sii_nil) void
test_memset(utFTestFixture *in_fixture)
{
    sii_byte b[MEMSET_BUF_LEN];
    sii_byte *p;
    sii_int top, len, i;

    for (i = 0; i < MEMSET_BUF_LEN; i++) {
        b[i] = 0xFF;
    }
    p = sii_memset(&b[3], 0x34, 0);
    SII_UT_ASSERT(b[2] == 0xFF && b[3] == 0xFF && b[4] == 0xFF); /* not be modified */
    p = sii_memset(&b[3], 0x34, -1);
    SII_UT_ASSERT(b[2] == 0xFF && b[3] == 0xFF && b[4] == 0xFF); /* not be modified */
    p = sii_memset(&b[3], 0x34, 3);
    SII_UT_ASSERT(p == &b[3]);
    SII_UT_ASSERT(b[2] == 0xFF && b[3] == 0x34 && b[4] == 0x34 && b[5] == 0x34 && b[6] == 0xFF);
    /* NG: sii_memset(sii_nil, 0x34, 3); */

    /* check for various address alignments */
    for (top = 0; top < sii_sizeof(sii_cpu_word); top++) {
        for (len = 1; len <= MEMSET_BUF_LEN - top; len++) {
            for (i = 0; i < MEMSET_BUF_LEN; i++) {
                b[i] = 0xFF;
            }
            p = sii_memset(&b[top], 0x55, len);
            if (!SII_UT_ASSERT((sii_byte *)p == &b[top])) {
                goto exit_loops1;
            }
            for (i = 0; i < top; i++) {
                if (!SII_UT_ASSERT(b[i] == 0xFF)) {
                    goto exit_loops1;
                }
            }
            for ( ; i < top + len; i++) {
                if (!SII_UT_ASSERT(b[i] == 0x55)) {
                    goto exit_loops1;
                }
            }
            for ( ; i < MEMSET_BUF_LEN; i++) {
                if (!SII_UT_ASSERT(b[i] == 0xFF)) {
                    goto exit_loops1;
                }
            }
        }
    }
exit_loops1:
    return;
}
