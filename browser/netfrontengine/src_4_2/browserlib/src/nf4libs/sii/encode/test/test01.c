/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2008 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/clib.h>
#include <sii/encode.h>
#include <sii/vocab_chnm.h>

static sii_bool
utFEncodeTestFixture_SetUp(utFTestFixture *base)
{
    sii_package_all_initialize();
    return sii_true;
}

static void
utFEncodeTestFixture_TearDown(utFTestFixture *base)
{
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil)
utFTestFixture *
utFEncodeTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    return utFTestFixture_NewChildFixture(in_parent, sii_sizeof(utFTestFixture), utFEncodeTestFixture_SetUp, utFEncodeTestFixture_TearDown, sii_nil);
}

static void
test_buffering(void)
{
    sii_byte src0[] = {0x20,0x21,0x22,0x23,0x24,0x25};
    sii_byte src1[] = {0x26,0x27,0x28,0x29};
    sii_byte src2[] = {0x2a,0x2b,0x2c,0x2d,0x2e,0x2f};
    sii_wchar dst[sii_sizeof(src0)+sii_sizeof(src1)+sii_sizeof(src2)];
    FTextDecoder *obj;
    sii_int i;

    obj = FTextDecoder_New();
    FTextDecoder_Append(obj, src0, sii_sizeof(src0), sii_false);
    FTextDecoder_Append(obj, src1, sii_sizeof(src1), sii_false);
    i = FTextDecoder_Decode(obj, dst, 7);
    SII_UT_ASSERT(i == 7);
    SII_UT_ASSERT(!FTextDecoder_IsEOD(obj));
    FTextDecoder_Append(obj, src2, sii_sizeof(src2), sii_true);
    i = FTextDecoder_Decode(obj, dst, sii_sizeof(dst));
    SII_UT_ASSERT(i == SII_ARRAYSIZE(dst) - 7);
    SII_UT_ASSERT(FTextDecoder_IsEOD(obj));
    FTextDecoder_Delete(obj);
}

static void
test_decode(void)
{
    sii_byte src0[] = {0x20,0x21,0x81,0x40};
    sii_wchar dst[3];
    FTextDecoder *obj;
    sii_int i;

    obj = FTextDecoder_New();
    FTextDecoder_Append(obj, src0, sii_sizeof(src0), sii_true);
    i = FTextDecoder_Decode(obj, dst, 3);
    SII_UT_ASSERT(i == 2);
    SII_UT_ASSERT(!FTextDecoder_IsEOD(obj));
    FTextDecoder_SetCharset(obj, FCodec_CHARSET_SJIS);
    SII_UT_ASSERT(!FTextDecoder_IsEOD(obj));
    i = FTextDecoder_Decode(obj, dst, 3);
    SII_UT_ASSERT(i == 1 && dst[0] == 0x3000);
    SII_UT_ASSERT(FTextDecoder_IsEOD(obj));
    FTextDecoder_Delete(obj);
}

static void
test_UTFHeader(void)
{
    sii_byte src0[] = {0xef, 0xbb, 0xbf, 0x20};
    sii_wchar dst[1];
    FTextDecoder *obj;
    FCodec_CHARSET charset;
    sii_int score, n;

    obj = FTextDecoder_New();
    FTextDecoder_Append(obj, src0, sii_sizeof(src0), sii_true);
    n = FTextDecoder_Decode(obj, dst, 3);
    SII_UT_ASSERT(n == 0);
    charset = FTextDecoder_GuessCharset(obj, FTextDecoder_LANGSET_JAPANESE, 0, SII_INT_MAX, &score);
    SII_UT_ASSERT(score == FTextDecoder_GUESS_CHARSET_MAX_SCORE && charset == FCodec_CHARSET_UTF8);
    FTextDecoder_SetCharset(obj, charset);
    n = FTextDecoder_Decode(obj, dst, 3);
    SII_UT_ASSERT(n == 1 && dst[0] == 0x0020);
    FTextDecoder_Delete(obj);
}

static void
test_guess(void)
{
    sii_byte src0[] = {0x20, 0x81, 0x40, 0x20};
    FTextDecoder *obj;
    FCodec_CHARSET charset;
    sii_int score;

    obj = FTextDecoder_New();
    FTextDecoder_Append(obj, src0, sii_sizeof(src0), sii_true);
    charset = FTextDecoder_GuessCharset(obj, FTextDecoder_LANGSET_JAPANESE, 10, SII_INT_MAX, &score);
    SII_UT_ASSERT(score == 0 && charset == FCodec_CHARSET_UNKNOWN);
    charset = FTextDecoder_GuessCharset(obj, FTextDecoder_LANGSET_JAPANESE, 0, SII_INT_MAX, &score);
    SII_UT_ASSERT(score == FTextDecoder_GUESS_CHARSET_MAX_SCORE && charset == FCodec_CHARSET_SJIS);
    FTextDecoder_Delete(obj);
}

static void
test_charset_attr(void)
{
    sii_byte src0[] = "<?xml encoding=\"Shift_JIS\"?>";
    sii_byte src1[] = "<meta http-equiv=\"content-type\" content=\"text/html; charset=EUC-JP\">";
    sii_wchar dst[100];
    FCharsetNameInfo *info;
    FTextDecoder *obj;
    sii_byte *p;
    sii_int i;

    obj = FTextDecoder_New();
    FTextDecoder_Append(obj, src0, sii_ac_strlen(src0), sii_false);
    SII_UT_ASSERT(FTextDecoder_CharsetAttr(obj, &p, &i));
    info = FCharsetNameInfo_FindSS(p, i);
    SII_UT_ASSERT(info->fStrict == FCodec_CHARSET_SJIS);
    FTextDecoder_Delete(obj);

    obj = FTextDecoder_New();
    FTextDecoder_Append(obj, src1, sii_ac_strlen(src1), sii_true);
    FTextDecoder_Decode(obj, dst, SII_ARRAYSIZE(dst));
    SII_UT_ASSERT(FTextDecoder_IsEOD(obj));
    SII_UT_ASSERT(FTextDecoder_CharsetAttr(obj, &p, &i));
    info = FCharsetNameInfo_FindSS(p, i);
    SII_UT_ASSERT(info->fStrict == FCodec_CHARSET_EUCJP);
    FTextDecoder_Delete(obj);
}

SII_UT_TESTCASE(utFEncodeTestFixture_NewChildFixture) void
test_encode_textdecoder(utFTestFixture *in_fixture)
{
    test_buffering();
    test_decode();
    test_UTFHeader();
    test_guess();
    test_charset_attr();
}
