/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/base.h>

#include <assert.h>
#include <stdio.h>

/* testing C_LINKAGE macro */
SII_BEGIN_C_LINKAGE
SII_END_C_LINKAGE

struct test_struct_ {
    sii_word fFlag;
    sii_byte fOffset1;
    sii_half fOffset2;
    sii_word fOffset3;
};
typedef struct test_struct_ test_struct;


static sii_bool
detect_duplicated_flag(sii_word *in_flags, sii_int in_len)
{
    sii_int err;
    SII_DETECT_DUPLICATED_FLAG(in_flags, in_len, err);
    if (err >= 0) {
        printf("duplicated flag is found: index=%d, value=%x\n", err, in_flags[err]);
        return sii_false;
    }
    return sii_true;
}

static sii_bool
detect_duplicated_enum(sii_int *in_enums, sii_int in_len)
{
    sii_int err;
    SII_DETECT_DUPLICATED_ENUM(in_enums, in_len, err);
    if (err >= 0) {
        printf("duplicated enum is found: index=%d, value=%d\n", err, in_enums[err]);
        return sii_false;
    }
    return sii_true;
}

static void
test_sii_type_const(void)
{
    sii_int i;
    sii_short s;
    sii_tiny t;
    sii_word w;
    sii_half h;
    sii_byte b;
    void *test_ptr;
    sii_bool test_bool;
    sii_pix pix;
    sii_offlen ol, *pol;

    /* nil */
    assert(sii_nil == 0); /* there are many codes that assume sii_nil as zero */
    test_ptr = sii_nil;
    assert(!test_ptr);

    /* boolean */
    assert(sii_false == 0);
    assert(sii_true != 0);
    test_bool = sii_false;
    assert(!test_bool);
    test_bool = sii_true;
    assert(test_bool);

    assert(sii_sizeof(sii_bool) >= sii_sizeof(sii_int)); /* there are many codes that assign a masked integer value to sii_bool directly */
    i = 0x10001001;
    test_bool = (i & 0x30000000);
    assert(test_bool);

    /* unsigned integral */
    assert(sii_sizeof(sii_byte) == 1);
    b = 255;
    assert(b == 255);
    b++;
    assert(b == 0);
    b = -1;
    assert(b == 255);

    assert(sii_sizeof(sii_word) == sii_sizeof(sii_half) * 2);
    assert(sii_sizeof(sii_word) == 4); /* there are many codes that assume sii_word as 32bits */
    w = 0xFFFFFFFF;
    assert(w == SII_WORD_MAX);
    w++;
    assert(w == 0);
    h = 0xFFFF;
    assert(h == SII_HALF_MAX);
    h++;
    assert(h == 0);

    /* signed integral */
    assert(sii_sizeof(sii_int) >= sii_sizeof(sii_short));
    assert(sii_sizeof(sii_short) >= sii_sizeof(sii_tiny));
    assert(sii_sizeof(sii_int) == sii_sizeof(sii_word));
    i = SII_INT_MAX;
    i++;
    assert(i == SII_INT_MIN);
    s = SII_SHORT_MAX;
    s++;
    assert(s == SII_SHORT_MIN);
    t = SII_TINY_MAX;
    t++;
    assert(t == SII_TINY_MIN);
    i = s;
    assert(i == SII_SHORT_MIN);
    s = t;
    assert(s == SII_TINY_MIN);

    /* integral types for optimization */
    assert(sii_sizeof(sii_addr_word) >= sii_sizeof(void *));
    assert(sii_sizeof(sii_cpu_word) == 4 || sii_sizeof(sii_cpu_word) == 8);
    assert(SII_CPU_BITS == sii_sizeof(sii_cpu_word) * 8);

    /* opaque type */
    assert(sii_sizeof(sii_opaque) >= sii_sizeof(sii_int));
    assert(sii_sizeof(sii_opaque) >= sii_sizeof(void *));

    /* object type */
    assert(sii_sizeof(sii_object) >= sii_sizeof(void *));

    /* bitflag */
    assert(SII_FLAG_NONE == 0);

    assert(SII_STREAM_READWRITE == (SII_STREAM_READ | SII_STREAM_WRITE));
    {
        sii_word flags[] = {SII_STREAM_READ, SII_STREAM_WRITE, SII_STREAM_CREATE, SII_STREAM_TRUNCATE, SII_STREAM_EXCLUSIVE};
        assert(detect_duplicated_flag(flags, SII_ARRAYSIZE(flags)));
    }

    /* error */
    assert(SII_E_OK == 0);
    {
        sii_int i;
        sii_int enums[] = {
            SII_E_OK,
            SII_E_GENERIC,
            SII_E_WOULDBLOCK,
            SII_E_IOSLEEP,
            SII_E_TIMEDOUT,
            SII_E_NOTFOUND,
            SII_E_NOMEM,
            SII_E_STRPIPE,
            SII_E_INVAL,
            SII_E_EOF,
            SII_E_NOTSUPPORTED,
            SII_E_FOUND,
            SII_E_EXCEPTION,
            SII_E_enum_tail,
        };
        assert(detect_duplicated_enum(enums, SII_ARRAYSIZE(enums)));
        for (i=1; i < SII_ARRAYSIZE(enums); i++) {
            if (enums[i] >= 0) {
                printf("enum must be negative: index=%d, value=%d", i, enums[i]);
                assert(enums[i] < 0);
                break;
            }
        }
    }


    /* seek */
    assert( (SII_SEEK_SET != SII_SEEK_CUR)    &&
            (SII_SEEK_SET != SII_SEEK_END)    &&
            (SII_SEEK_CUR != SII_SEEK_END)        );

    /* direction */
    assert( (SII_UP != SII_DOWN)      &&
            (SII_UP != SII_LEFT)      &&
            (SII_UP != SII_RIGHT)     &&
            (SII_DOWN != SII_LEFT)    &&
            (SII_DOWN != SII_RIGHT)   &&
            (SII_LEFT != SII_RIGHT)       );

    /* character , string and const qualifier */
    {
        static SII_CONST sii_char cchar = SII_C('1');
        static sii_char SII_ROM *cstr = SII_T("2");
        assert(cchar == SII_C('1'));
        assert((*cstr == SII_C('2')) && (*(cstr + 1) == SII_C('\0')));
    }

    /* memory handle */
    assert(sii_sizeof(sii_handle) >= sii_sizeof(void *));
    assert(sii_sizeof(sii_vhandle) >= sii_sizeof(void *));

    /* pix */
    assert(sii_sizeof(sii_pix) >= sii_sizeof(void *));
    assert(sii_pix_nil == 0); /* there are many codes that assume sii_pix_nil as zero */
    pix = sii_pix_nil;
    assert(!pix);

    /* offset - length pair */
    ol.off = 1; ol.len = 2;
    pol = &ol;
    assert((pol->off == 1) && (pol->len == 2));
}

static void
test_sii_func_macro(void)
{
    /* fixed point */
    assert(SII_FIXED_POINT_DENOM(0) == 256);
    if (SII_FIXED_POINT_DENOM(0) == 256) {
        sii_fixed_point fp, fp2;
        fp = SII_FIXED_POINT(3, 2); /* 1.5 */
        assert(SII_FIXED_POINT_INT(fp) == 1);
        assert(SII_FIXED_POINT_FRAC(fp, 10) == 5);
        fp2 = SII_FIXED_POINT(5, 4); /* 1.25 */
        assert(SII_FIXED_POINT_INT(fp2) == 1);
        assert(SII_FIXED_POINT_FRAC(fp2, 100) == 25);

        fp = SII_FIXED_POINT(1, 3); /* 1.333.... */
        assert(SII_FIXED_POINT_FRAC(fp, 1000) != 333); /* round-off error */
    }
    /* fixed point h */
    assert(SII_FIXED_POINT_H_DENOM(0) == 65536);
    if (SII_FIXED_POINT_H_DENOM(0) == 65536) {
        sii_fixed_point_h fp, fp2;
        fp = SII_FIXED_POINT_H(3, 2); /* 1.5 */
        assert(SII_FIXED_POINT_H_INT(fp) == 1);
        assert(SII_FIXED_POINT_H_FRAC(fp, 10) == 5);
        fp2 = SII_FIXED_POINT_H(5, 4); /* 1.25 */
        assert(SII_FIXED_POINT_H_INT(fp2) == 1);
        assert(SII_FIXED_POINT_H_FRAC(fp2, 100) == 25);

        fp = SII_FIXED_POINT_H(1, 3); /* 1.333.... */
        assert(SII_FIXED_POINT_H_FRAC(fp, 1000) == 333);
    }
    /* decimal fixed point */
    assert(SII_DECIMAL_FIXED_POINT_DENOM(0) == 1000);
    if (SII_DECIMAL_FIXED_POINT_DENOM(0) == 1000) {
        sii_decimal_fixed_point fp, fp2;
        fp = SII_DECIMAL_FIXED_POINT(3, 2); /* 1.5 */
        assert(SII_DECIMAL_FIXED_POINT_INT(fp) == 1);
        assert(SII_DECIMAL_FIXED_POINT_FRAC(fp) == 500);
        fp2 = SII_DECIMAL_FIXED_POINT(5, 4); /* 1.25 */
        assert(SII_DECIMAL_FIXED_POINT_INT(fp2) == 1);
        assert(SII_DECIMAL_FIXED_POINT_FRAC(fp2) == 250);

        fp = SII_DECIMAL_FIXED_POINT(1, 3); /* 1.333.... */
        assert(SII_DECIMAL_FIXED_POINT_FRAC(fp) == 333);
    }
    {
        sii_byte data[5];
        sii_byte *ptr;
        sii_word wdata = 0x01234567;
        sii_half hdata = 0x0123;
        sii_word w;
    /* peek */
        ptr = (sii_byte*)&hdata;
        w = SII_PEEK_16_NE_AL(ptr);
        assert(w == 0x0123);
        w = SII_PEEK_16_RE_AL(ptr);
        assert(w == 0x2301);
        data[0] = 0x01;
        data[1] = 0x23;
        ptr = data;
        w = SII_PEEK_16_LE_AL(ptr);
        assert(w == 0x2301);
        w = SII_PEEK_16_BE_AL(ptr);
        assert(w == 0x0123);

        ptr = (sii_byte*)&wdata;
        w = SII_PEEK_32_NE_AL(ptr);
        assert(w == 0x01234567);
        w = SII_PEEK_32_RE_AL(ptr);
        assert(w == 0x67452301);
        data[2] = 0x45;
        data[3] = 0x67;
        ptr = data;
        w = SII_PEEK_32_LE_AL(ptr);
        assert(w == 0x67452301);
        w = SII_PEEK_32_BE_AL(ptr);
        assert(w == 0x01234567);

        ptr = (sii_byte*)&hdata;
        data[1] = ptr[0];
        data[2] = ptr[1];
        ptr = &data[1];
        w = SII_PEEK_16_NE_UA(ptr);
        assert(w == 0x0123);
        w = SII_PEEK_16_RE_UA(ptr);
        assert(w == 0x2301);
        data[1] = 0x01;
        data[2] = 0x23;
        ptr = &data[1];
        w = SII_PEEK_16_LE_UA(ptr);
        assert(w == 0x2301);
        w = SII_PEEK_16_BE_UA(ptr);
        assert(w == 0x0123);

        ptr = (sii_byte*)&wdata;
        data[1] = ptr[0];
        data[2] = ptr[1];
        data[3] = ptr[2];
        data[4] = ptr[3];
        ptr = &data[1];
        w = SII_PEEK_32_NE_UA(ptr);
        assert(w == 0x01234567);
        w = SII_PEEK_32_RE_UA(ptr);
        assert(w == 0x67452301);
        data[1] = 0x01;
        data[2] = 0x23;
        data[3] = 0x45;
        data[4] = 0x67;
        ptr = &data[1];
        w = SII_PEEK_32_LE_UA(ptr);
        assert(w == 0x67452301);
        w = SII_PEEK_32_BE_UA(ptr);
        assert(w == 0x01234567);

    /* poke */
        ptr = (sii_byte*)&hdata;
        SII_POKE_16_NE_AL(data, 0x0123);
        assert(ptr[0] == data[0] && ptr[1] == data[1]);
        SII_POKE_16_RE_AL(data, 0x0123);
        assert(ptr[1] == data[0] && ptr[0] == data[1]);
        SII_POKE_16_LE_AL(data, 0x0123);
        assert(data[0] == 0x23 && data[1] == 0x01);
        SII_POKE_16_BE_AL(data, 0x0123);
        assert(data[0] == 0x01 && data[1] == 0x23);

        ptr = (sii_byte*)&wdata;
        SII_POKE_32_NE_AL(data, 0x01234567);
        assert(ptr[0] == data[0] && ptr[1] == data[1] && ptr[2] == data[2] && ptr[3] == data[3]);
        SII_POKE_32_RE_AL(data, 0x01234567);
        assert(ptr[3] == data[0] && ptr[2] == data[1] && ptr[1] == data[2] && ptr[0] == data[3]);
        SII_POKE_32_LE_AL(data, 0x01234567);
        assert(data[0] == 0x67 && data[1] == 0x45 && data[2] == 0x23 && data[3] == 0x01);
        SII_POKE_32_BE_AL(data, 0x01234567);
        assert(data[3] == 0x67 && data[2] == 0x45 && data[1] == 0x23 && data[0] == 0x01);

        ptr = (sii_byte*)&hdata;
        SII_POKE_16_NE_UA(data+1, 0x0123);
        assert(ptr[0] == data[1] && ptr[1] == data[2]);
        SII_POKE_16_RE_UA(data+1, 0x0123);
        assert(ptr[1] == data[1] && ptr[0] == data[2]);
        SII_POKE_16_LE_UA(data+1, 0x0123);
        assert(data[1] == 0x23 && data[2] == 0x01);
        SII_POKE_16_BE_UA(data+1, 0x0123);
        assert(data[2] == 0x23 && data[1] == 0x01);

        ptr = (sii_byte*)&wdata;
        SII_POKE_32_NE_UA(data+1,0x01234567);
        assert(ptr[0] == data[1] && ptr[1] == data[2] && ptr[2] == data[3] && ptr[3] == data[4]);
        SII_POKE_32_RE_UA(data+1,0x01234567);
        assert(ptr[3] == data[1] && ptr[2] == data[2] && ptr[1] == data[3] && ptr[0] == data[4]);
        SII_POKE_32_LE_UA(data+1,0x01234567);
        assert(data[1] == 0x67 && data[2] == 0x45 && data[3] == 0x23 && data[4] == 0x01);
        SII_POKE_32_BE_UA(data+1,0x01234567);
        assert(data[4] == 0x67 && data[3] == 0x45 && data[2] == 0x23 && data[1] == 0x01);
    }

    /* utility macros */

    assert(SII_MIN(2, 3) == 2);
    assert(SII_MIN(0, -1) == -1);
    assert(SII_MIN(SII_INT_MIN, SII_INT_MAX) == SII_INT_MIN);
    assert(SII_MAX(2, 3) == 3);
    assert(SII_MAX(0, -1) == 0);
    assert(SII_MAX(SII_INT_MIN, SII_INT_MAX) == SII_INT_MAX);

    assert(SII_ABS(0) == 0);
    assert(SII_ABS(1) == 1);
    assert(SII_ABS(-1) == 1);

    assert(SII_POSITIVE_MOD(5, 3) == 2);
    assert(SII_POSITIVE_MOD(0, 3) == 0); /* OK */
    /* SII_POSITIVE_MOD(5, 0); NG */
    /* SII_POSITIVE_MOD(-5, 3); NG */
    /* SII_POSITIVE_MOD(5, -3); NG */

    /* divisor must be a power of 2 */
    assert(SII_POSITIVE_MOD_P2(5, 2) == 1);
    assert(SII_POSITIVE_MOD_P2(5, 8) == 5);
    /* SII_POSITIVE_MOD_P2(5, 3); NG */
    /* SII_POSITIVE_MOD_P2(5, 0); NG */
    /* SII_POSITIVE_MOD_P2(-5, 2); NG */

    assert(SII_ROUNDUP(99, 3) == 99);
    assert(SII_ROUNDUP(100, 3) == 102);
    assert(SII_ROUNDUP(3, 100) == 100);
    /* SII_ROUNDUP(-100, 3); NG */
    /* SII_ROUNDUP(100, -3); NG */
    /* SII_ROUNDUP(100, 0); NG */

    /* divisor must be a power of 2 */
    assert(SII_ROUNDUP_P2(64, 8) == 64);
    assert(SII_ROUNDUP_P2(65, 8) == 72);
    assert(SII_ROUNDUP_P2(65, 4) == 68);
    assert(SII_ROUNDUP_P2(4, 64) == 64);
    /* SII_ROUNDUP_P2(-65, 4); NG */
    /* SII_ROUNDUP_P2(65, 3); NG */

    assert(SII_ROUNDDOWN(99, 3) == 99);
    assert(SII_ROUNDDOWN(100, 3) == 99);
    assert(SII_ROUNDDOWN(3, 100) == 0);
    /* SII_ROUNDDOWN(-100, 3); NG */
    /* SII_ROUNDDOWN(100, -3); NG */
    /* SII_ROUNDDOWN(100, 0); NG */

    /* divisor must be a power of 2 */
    assert(SII_ROUNDDOWN_P2(64, 8) == 64);
    assert(SII_ROUNDDOWN_P2(69, 8) == 64);
    assert(SII_ROUNDDOWN_P2(69, 4) == 68);
    assert(SII_ROUNDDOWN_P2(4, 64) == 0);
    /* SII_ROUNDDOWN_P2(-65, 4); NG */
    /* SII_ROUNDDOWN_P2(65, 3); NG */

    assert(SII_ROUNDUP_A_P2((void *)0x12345678, 4096) == (void *)0x12346000);
    assert(SII_ROUNDUP_A_P2((void *)0x12345000, 4096) == (void *)0x12345000);
    assert(SII_ROUNDUP_A_P2((void *)1, 4096) == (void *)4096);

    assert(SII_ROUNDDOWN_A_P2((void *)0x12345678, 4096) == (void *)0x12345000);
    assert(SII_ROUNDDOWN_A_P2((void *)0x12345000, 4096) == (void *)0x12345000);
    assert(SII_ROUNDDOWN_A_P2((void *)1, 4096) == (void *)0);

    assert(SII_POWEROF2(1));
    assert(SII_POWEROF2(2));
    assert(!SII_POWEROF2(3));
    assert(!SII_POWEROF2(SII_INT_MAX));
    assert(SII_POWEROF2((sii_word)SII_INT_MAX + 1));
    /* SII_POWEROF2(-1); NG */

    assert(SII_ADDRESSALIGN((void*)64, 8));
    assert(!SII_ADDRESSALIGN((void*)68, 8));
    assert(SII_ADDRESSALIGN((void*)68, 4));

    assert(SII_HOWMANY(99, 3) == 33);
    assert(SII_HOWMANY(100, 3) == 34);
    /* SII_HOWMANY(-100, 3); NG */
    /* SII_HOWMANY(100, -3); NG */

    {
        test_struct t;
        sii_byte *ptr;
        t.fOffset1 = 0x12;
        t.fOffset2 = 0x3456;
        t.fOffset3 = 0x78901234;

        ptr = (sii_byte*)&t;
        assert(*(sii_byte*)(ptr+SII_OFFSETOF(test_struct, fOffset1)) == 0x12);
        assert(*(sii_half*)(ptr+SII_OFFSETOF(test_struct, fOffset2)) == 0x3456);
        assert(*(sii_word*)(ptr+SII_OFFSETOF(test_struct, fOffset3)) == 0x78901234);
    }

    {
        sii_char c[8];
        sii_short s[5];
        sii_int i[3];
        test_struct t[4];
        assert(SII_ARRAYSIZE(c) == 8);
        assert(SII_ARRAYSIZE(s) == 5);
        assert(SII_ARRAYSIZE(i) == 3);
        assert(SII_ARRAYSIZE(t) == 4);
    }

    {
        sii_int a1 = 1, a2 = 2;
        assert(SII_CONCAT(a,1) == 1);
        assert(SII_CONCAT(a,2) == 2);
        assert(SII_CONCAT(sii,_true));
    }

    {
        test_struct t;
        t.fFlag = SII_FLAG_NONE;
        assert(!SII_FLAG_CK(&t, SII_STREAM_READ));
        SII_FLAG_OP(&t,SII_STREAM_READ,sii_true);
        assert(SII_FLAG_CK(&t, SII_STREAM_READ));
        SII_FLAG_OP(&t,SII_STREAM_READ,sii_false);
        assert(!SII_FLAG_CK(&t, SII_STREAM_READ));
    }
}

int
main(int argc, char** argv)
{
    test_sii_type_const();
    test_sii_func_macro();

    printf("\nTEST OK\n");
    return 0;
}

