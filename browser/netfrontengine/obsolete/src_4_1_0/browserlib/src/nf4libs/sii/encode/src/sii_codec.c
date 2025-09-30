/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/encode.h>

SII_PRIVATE SII_ROM sii_byte cFCodec_EncodeSubstByteSeq0[] = {'?'};
#define FCodec_ENCODE_SUBST_BYTESEQ_SBCS cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_SBCS sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_UTF8 cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_UTF8 sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_SJIS cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_SJIS sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_EUCJP cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_EUCJP sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_GBK cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_GBK sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_GB18030 cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_GB18030 sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_EUCCN cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_EUCCN sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_BIG5 cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_BIG5 sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_BIG5HKSCS cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_BIG5HKSCS sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_UHC cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_UHC sii_sizeof(cFCodec_EncodeSubstByteSeq0)
#define FCodec_ENCODE_SUBST_BYTESEQ_EUCKR cFCodec_EncodeSubstByteSeq0
#define FCodec_ENCODE_SUBST_BYTES_EUCKR sii_sizeof(cFCodec_EncodeSubstByteSeq0)

SII_PRIVATE SII_ROM sii_byte cFCodec_EncodeSubstByteSeq1[] = {'\x00', '?'};
#define FCodec_ENCODE_SUBST_BYTESEQ_UTF16BE cFCodec_EncodeSubstByteSeq1
#define FCodec_ENCODE_SUBST_BYTES_UTF16BE sii_sizeof(cFCodec_EncodeSubstByteSeq1)

SII_PRIVATE SII_ROM sii_byte cFCodec_EncodeSubstByteSeq2[] = {'?', '\x00'};
#define FCodec_ENCODE_SUBST_BYTESEQ_UTF16LE cFCodec_EncodeSubstByteSeq2
#define FCodec_ENCODE_SUBST_BYTES_UTF16LE sii_sizeof(cFCodec_EncodeSubstByteSeq2)

SII_PRIVATE SII_ROM sii_byte cFCodec_EncodeSubstByteSeq3[] = {'\x1b', '(', 'B', '?'};
#define FCodec_ENCODE_SUBST_BYTESEQ_ISO2022JP cFCodec_EncodeSubstByteSeq3
#define FCodec_ENCODE_SUBST_BYTES_ISO2022JP sii_sizeof(cFCodec_EncodeSubstByteSeq3)

SII_PRIVATE SII_ROM sii_byte cFCodec_EncodeSubstByteSeq4[] = {'~', '}', '?'};
#define FCodec_ENCODE_SUBST_BYTESEQ_HZ cFCodec_EncodeSubstByteSeq4
#define FCodec_ENCODE_SUBST_BYTES_HZ sii_sizeof(cFCodec_EncodeSubstByteSeq4)

SII_PRIVATE SII_ROM sii_byte cFCodec_EncodeSubstByteSeq5[] = {'\x00', '\x00', '\x00', '?'};
#define FCodec_ENCODE_SUBST_BYTESEQ_UTF32BE cFCodec_EncodeSubstByteSeq5
#define FCodec_ENCODE_SUBST_BYTES_UTF32BE sii_sizeof(cFCodec_EncodeSubstByteSeq5)

SII_PRIVATE SII_ROM sii_byte cFCodec_EncodeSubstByteSeq6[] = {'?', '\x00', '\x00', '\x00'};
#define FCodec_ENCODE_SUBST_BYTESEQ_UTF32LE cFCodec_EncodeSubstByteSeq6
#define FCodec_ENCODE_SUBST_BYTES_UTF32LE sii_sizeof(cFCodec_EncodeSubstByteSeq6)

SII_PRIVATE SII_ROM sii_wchar cFCodec_DecodeSubstCharSeq[] = {0xfffd}; /* U+FFFD is REPLACEMENT CHARACTER */

/* the order of this table depends on FCodec_CHARSET_xxx enum (encode.h) */
SII_PRIVATE SII_ROM FCodecCharsetProcs cFCodecCharsetProcs[FCodec_CHARSETs] = {

/* single byte charset (transparency for all ASCII code values) */
    /* ASCII */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ASCII), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-1 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_1), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-2 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_2), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-3 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_3), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-4 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_4), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-5 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_5), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-6 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_6), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-7 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_7), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-8 (Visual) */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_8), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-8-I (Logical) */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_8), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-9 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_9), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-10 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_10), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-11 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_11), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-13 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_13), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-14 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_14), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-15 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_15), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* ISO 8859-16 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_ISO8859_16), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-874 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP874), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-1250 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP1250), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-1251 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP1251), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-1252 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP1252), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-1253 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP1253), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-1254 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP1254), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-1255 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP1255), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-1256 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP1256), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-1257 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP1257), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* windows-1258 */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_CP1258), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* KOI8-R */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_KOI8_R), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},
    /* KOI8-U */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_KOI8_U), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},

/* single byte charset (no transparency for all ASCII code values) */
    /* VISCII */
    {FCodec_DecodeP_SBCS, FCodec_DecodeR_SBCS, FCodec_EncodeP_SBCS, FCodec_EncodeR_SBCS,
    sii_reint_cast(sii_int, FCodec_CNTRL_SBCS_VISCII), FCodec_ENCODE_SUBST_BYTESEQ_SBCS, FCodec_ENCODE_SUBST_BYTES_SBCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_SBCS), 1, 1},

/* multiple byte charset */
    /* utf8 */
    {FCodec_DecodeP_UTF8, FCodec_DecodeR_UTF8, FCodec_EncodeP_UTF8, FCodec_EncodeR_UTF8,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_UTF8, FCodec_ENCODE_SUBST_BYTES_UTF8,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 3},
    /* cesu8 */
    {FCodec_DecodeP_UTF8, FCodec_DecodeR_UTF8, FCodec_EncodeP_UTF8, FCodec_EncodeR_UTF8,
    FCodec_CNTRL_UTF8_CESU8, FCodec_ENCODE_SUBST_BYTESEQ_UTF8, FCodec_ENCODE_SUBST_BYTES_UTF8,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 3},
    /* sjis */
    {FCodec_DecodeP_SJIS, FCodec_DecodeR_SJIS, FCodec_EncodeP_SJIS, FCodec_EncodeR_SJIS,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_SJIS, FCodec_ENCODE_SUBST_BYTES_SJIS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 2},
    /* eucjp */
    {FCodec_DecodeP_EUCJP, FCodec_DecodeR_EUCJP, FCodec_EncodeP_EUCJP, FCodec_EncodeR_EUCJP,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_EUCJP, FCodec_ENCODE_SUBST_BYTES_EUCJP,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 2}, /* SS3(Single Shift 3) is treated as unmapping */
    /* gbk */
    {FCodec_DecodeP_GBK, FCodec_DecodeR_GBK, FCodec_EncodeP_GBK, FCodec_EncodeR_GBK,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_GBK, FCodec_ENCODE_SUBST_BYTES_GBK,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 2},
    /* gb18030 */
    {FCodec_DecodeP_GB18030, FCodec_DecodeR_GB18030, FCodec_EncodeP_GB18030, FCodec_EncodeR_GB18030,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_GB18030, FCodec_ENCODE_SUBST_BYTES_GB18030,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 4},
    /* euccn */
    {FCodec_DecodeP_EUCCN, FCodec_DecodeR_EUCCN, FCodec_EncodeP_EUCCN, FCodec_EncodeR_EUCCN,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_EUCCN, FCodec_ENCODE_SUBST_BYTES_EUCCN,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 2},
    /* big5 */
    {FCodec_DecodeP_BIG5, FCodec_DecodeR_BIG5, FCodec_EncodeP_BIG5, FCodec_EncodeR_BIG5,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_BIG5, FCodec_ENCODE_SUBST_BYTES_BIG5,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 2},
    /* big5hkscs */
    {FCodec_DecodeP_BIG5HKSCS, FCodec_DecodeR_BIG5HKSCS, FCodec_EncodeP_BIG5HKSCS, FCodec_EncodeR_BIG5HKSCS,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_BIG5HKSCS, FCodec_ENCODE_SUBST_BYTES_BIG5HKSCS,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 2},
    /* uhc */
    {FCodec_DecodeP_UHC, FCodec_DecodeR_UHC, FCodec_EncodeP_UHC, FCodec_EncodeR_UHC,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_UHC, FCodec_ENCODE_SUBST_BYTES_UHC,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 2},
    /* euckr */
    {FCodec_DecodeP_EUCKR, FCodec_DecodeR_EUCKR, FCodec_EncodeP_EUCKR, FCodec_EncodeR_EUCKR,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_EUCKR, FCodec_ENCODE_SUBST_BYTES_EUCKR,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_MBCS), 1, 2},

/* iso2022 charset */
    /* iso2022jp */
    {FCodec_DecodeP_ISO2022JP, FCodec_DecodeR_ISO2022JP, FCodec_EncodeP_ISO2022JP, FCodec_EncodeR_ISO2022JP,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_ISO2022JP, FCodec_ENCODE_SUBST_BYTES_ISO2022JP,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_ISO2022), 1, 8},
    /* hz */
    {FCodec_DecodeP_HZ, FCodec_DecodeR_HZ, FCodec_EncodeP_HZ, FCodec_EncodeR_HZ,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_HZ, FCodec_ENCODE_SUBST_BYTES_HZ,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_ISO2022), 1, 6},

/* double byte charset */
    /* utf16be */
    {FCodec_DecodeP_UTF16, FCodec_DecodeR_UTF16, FCodec_EncodeP_UTF16, FCodec_EncodeR_UTF16,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_UTF16BE, FCodec_ENCODE_SUBST_BYTES_UTF16BE,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_DBCSBE), 2, 2},
    /* utf16le */
    {FCodec_DecodeP_UTF16, FCodec_DecodeR_UTF16, FCodec_EncodeP_UTF16, FCodec_EncodeR_UTF16,
    FCodec_CNTRL_UTF16_LE, FCodec_ENCODE_SUBST_BYTESEQ_UTF16LE, FCodec_ENCODE_SUBST_BYTES_UTF16LE,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_DBCSLE), 2, 2},
    /* utf16ne : It's dummy. Either utf16be or utf16le is used according to the platform actually. See FCodec_Initialize(). */
    {FCodec_DecodeP_UTF16, FCodec_DecodeR_UTF16, FCodec_EncodeP_UTF16, FCodec_EncodeR_UTF16,
    FCodec_CNTRL_UTF16_LE, FCodec_ENCODE_SUBST_BYTESEQ_UTF16LE, FCodec_ENCODE_SUBST_BYTES_UTF16LE,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_DBCSLE), 2, 2},

/* quad byte charset */
    /* utf32be */
    {FCodec_DecodeP_UTF32, FCodec_DecodeR_UTF32, FCodec_EncodeP_UTF32, FCodec_EncodeR_UTF32,
    FCodec_CNTRL_NONE, FCodec_ENCODE_SUBST_BYTESEQ_UTF32BE, FCodec_ENCODE_SUBST_BYTES_UTF32BE,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_QBCSBE), 4, 4},
    /* utf32le */
    {FCodec_DecodeP_UTF32, FCodec_DecodeR_UTF32, FCodec_EncodeP_UTF32, FCodec_EncodeR_UTF32,
    FCodec_CNTRL_UTF32_LE, FCodec_ENCODE_SUBST_BYTESEQ_UTF32LE, FCodec_ENCODE_SUBST_BYTES_UTF32LE,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_QBCSLE), 4, 4},
    /* utf32ne : It's dummy. Either utf32be or utf32le is used according to the platform actually. See FCodec_Initialize(). */
    {FCodec_DecodeP_UTF32, FCodec_DecodeR_UTF32, FCodec_EncodeP_UTF32, FCodec_EncodeR_UTF32,
    FCodec_CNTRL_UTF32_LE, FCodec_ENCODE_SUBST_BYTESEQ_UTF32LE, FCodec_ENCODE_SUBST_BYTES_UTF32LE,
    sii_reint_cast(sii_byte, FCodec_BASIC_CHARSET_TYPE_QBCSLE), 4, 4}
};

/* function */

static sii_int
FCodec_DecodeHandleError(FCodec *self, sii_byte **inout_src, sii_wchar *in_dst, sii_int in_dst_chars, sii_int in_err)
{
    sii_int src_bytes, dst_chars, i;
    sii_wchar *p;

    if (FCodec_DecodeUnmappingSubstMode(self) && in_err == FCodec_ERR_UNMAPPING) {
        SII_ASSERT(FCodec_UnmappingSrcForward(self) > 0);
        src_bytes = FCodec_UnmappingSrcForward(self);
        dst_chars = FCodec_DecodeUnmappingSubstChars(self);
        p = FCodec_DecodeUnmappingSubstCharSeq(self);
    } else if (FCodec_DecodeIllegalSeqSubstMode(self) && in_err == FCodec_ERR_ILLEGAL_SEQ){
        src_bytes = self->fCharsetProcs->fMinBytesPerChar;
        dst_chars = FCodec_DecodeIllegalSeqSubstChars(self);
        p = FCodec_DecodeIllegalSeqSubstCharSeq(self);
    } else {
        return in_err;
    }
    SII_ASSERT(SII_IF_THEN(p == sii_nil, dst_chars == 0));
    if (in_dst_chars >= dst_chars) {
        if (in_dst) {
            for (i = 0; i < dst_chars; i++) {
                *in_dst++ = *p++;
            }
        }
        (*inout_src) += src_bytes;
        return dst_chars;
    } else {
        return FCodec_ERR_FEW_DST;
    }
}

static sii_int
FCodec_DecodeP_cs(FCodec *self, sii_byte **inout_src, sii_wchar **inout_dst)
{
    sii_int ret;
    sii_wchar *pdst0;

    pdst0 = *inout_dst;
    for (;;) {
        ret = (*self->fCharsetProcs->fDecodePProc)(self, inout_src, SII_INT_MAX, inout_dst);
        SII_ASSERT(ret == FCodec_RET_FOUND_ZERO || ret == FCodec_RET_OK ||
            ret == FCodec_ERR_UNMAPPING || ret == FCodec_ERR_ILLEGAL_SEQ);
        if (FCodec_ERROR(ret)) {
            ret = FCodec_DecodeHandleError(self, inout_src, sii_nil, SII_INT_MAX, ret);
            if (FCodec_ERROR(ret)) {
                return ret;
            } else {
                (*inout_dst) += ret;
            }
        } else if (ret == FCodec_RET_FOUND_ZERO) {
            return (*inout_dst - pdst0);
        }
    }
    /* never reach at here */
}

static sii_int
FCodec_DecodeP_ss(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
{
    sii_int ret;
    sii_byte *psrc1;
    sii_wchar *pdst0;

    pdst0 = *inout_dst;
    while (in_src_bytes) {
        psrc1 = *inout_src;
        ret = (*self->fCharsetProcs->fDecodePProc)(self, inout_src, in_src_bytes, inout_dst);
        SII_ASSERT(ret == FCodec_RET_FOUND_ZERO || ret == FCodec_RET_OK ||
            ret == FCodec_ERR_UNMAPPING || ret == FCodec_ERR_ILLEGAL_SEQ || ret == FCodec_ERR_FEW_SRC);
        if (FCodec_ERROR(ret)) {
            ret = FCodec_DecodeHandleError(self, inout_src, sii_nil, SII_INT_MAX, ret);
            if (FCodec_ERROR(ret)) {
                return ret;
            } else {
                (*inout_dst) += ret;
            }
        }
        in_src_bytes -= (*inout_src - psrc1);
    }
    return (*inout_dst - pdst0);
}

static sii_int
FCodec_DecodeR_cs(FCodec *self, sii_byte **inout_src, sii_wchar **inout_dst, sii_int in_dst_chars)
{
    sii_int ret;
    sii_wchar *pdst0, *pdst1;

    pdst0 = *inout_dst;
    for (;;) {
        pdst1 = *inout_dst;
        ret = (*self->fCharsetProcs->fDecodeRProc)(self, inout_src, SII_INT_MAX, inout_dst, in_dst_chars);
        SII_ASSERT(ret == FCodec_RET_FOUND_ZERO || ret == FCodec_RET_OK ||
            ret == FCodec_ERR_UNMAPPING || ret == FCodec_ERR_ILLEGAL_SEQ || ret == FCodec_ERR_FEW_DST);
        if (FCodec_ERROR(ret)) {
            ret = FCodec_DecodeHandleError(self, inout_src, *inout_dst, in_dst_chars - (*inout_dst - pdst1), ret);
            if (FCodec_ERROR(ret)) {
                return ret;
            } else {
                (*inout_dst) += ret;
            }
        } else if (ret == FCodec_RET_FOUND_ZERO) {
            return (*inout_dst - pdst0);
        }
        in_dst_chars -= (*inout_dst - pdst1);
    }
    /* never reach at here */
}

static sii_int
FCodec_DecodeR_ss(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
{
    sii_int ret;
    sii_byte *psrc1;
    sii_wchar *pdst0, *pdst1;

    pdst0 = *inout_dst;
    while (in_src_bytes) {
        pdst1 = *inout_dst;
        psrc1 = *inout_src;
        ret = (*self->fCharsetProcs->fDecodeRProc)(self, inout_src, in_src_bytes, inout_dst, in_dst_chars);
        SII_ASSERT(ret == FCodec_RET_FOUND_ZERO || ret == FCodec_RET_OK ||
            ret == FCodec_ERR_UNMAPPING || ret == FCodec_ERR_ILLEGAL_SEQ || ret == FCodec_ERR_FEW_SRC || ret == FCodec_ERR_FEW_DST);
        if (FCodec_ERROR(ret)) {
            ret = FCodec_DecodeHandleError(self, inout_src, *inout_dst, in_dst_chars - (*inout_dst - pdst1), ret);
            if (FCodec_ERROR(ret)) {
                return ret;
            } else {
                (*inout_dst) += ret;
            }
        }
        in_dst_chars -= (*inout_dst - pdst1);
        in_src_bytes -= (*inout_src - psrc1);
    }
    return (*inout_dst - pdst0);
}

static sii_int
FCodec_EncodeHandleError(FCodec *self, sii_wchar **inout_src, sii_byte *in_dst, sii_int in_dst_bytes, sii_int in_err)
{
    sii_int src_chars, dst_bytes, i;
    sii_byte *p;
    sii_bool need_ISO2022_SI;

    if (FCodec_EncodeUnmappingSubstMode(self) && in_err == FCodec_ERR_UNMAPPING) {
        SII_ASSERT(FCodec_UnmappingSrcForward(self) > 0);
        src_chars = FCodec_UnmappingSrcForward(self);
        dst_bytes = FCodec_EncodeUnmappingSubstBytes(self);
        p = FCodec_EncodeUnmappingSubstByteSeq(self);
    } else if (FCodec_EncodeIllegalSeqSubstMode(self) && in_err == FCodec_ERR_ILLEGAL_SEQ) {
        src_chars = 1;
        dst_bytes = FCodec_EncodeIllegalSeqSubstBytes(self);
        p = FCodec_EncodeIllegalSeqSubstByteSeq(self);
    } else {
        return in_err;
    }
    need_ISO2022_SI = sii_false;
    if (self->fCharsetProcs->fBasicCharsetType == FCodec_BASIC_CHARSET_TYPE_ISO2022) {
        if (dst_bytes != 0) {
            if (FCodec_EncodeISO2022GL(self) != FCodec_ISO2022_INVOKED_G0) {
                dst_bytes++;
                need_ISO2022_SI = sii_true;
            }
            FCodec_ResetEncodeState(self); /* Ugh!: Is it right to all ISO2022 charsets ? */
        }
    }
    SII_ASSERT(SII_IF_THEN(p == sii_nil, dst_bytes == 0));
    if (in_dst_bytes >= dst_bytes) {
        if (in_dst) {
            if (need_ISO2022_SI) {
                *in_dst++ = '\x0f'; /* ISO2022 SI(Shift In) or LS0 (Locking Shift 0) */
            }
            for (i = 0; i < dst_bytes; i++) {
                *in_dst++ = *p++;
            }
        }
        (*inout_src) += src_chars;
        return dst_bytes;
    } else {
        return FCodec_ERR_FEW_DST;
    }
}

static sii_int
FCodec_EncodeP_cs(FCodec *self, sii_wchar **inout_src, sii_byte **inout_dst)
{
    sii_int ret;
    sii_byte *pdst0;

    pdst0 = *inout_dst;
    for (;;) {
        ret = (*self->fCharsetProcs->fEncodePProc)(self, inout_src, SII_INT_MAX, inout_dst);
        SII_ASSERT(ret == FCodec_RET_FOUND_ZERO || ret == FCodec_RET_OK ||
            ret == FCodec_ERR_UNMAPPING || ret == FCodec_ERR_ILLEGAL_SEQ);
        if (FCodec_ERROR(ret)) {
            ret = FCodec_EncodeHandleError(self, inout_src, sii_nil, SII_INT_MAX, ret);
            if (FCodec_ERROR(ret)) {
                return ret;
            } else {
                (*inout_dst) += ret;
            }
        } else if (ret == FCodec_RET_FOUND_ZERO) {
            return (*inout_dst - pdst0);
        }
    }
    /* never reach at here */
}

static sii_int
FCodec_EncodeP_ss(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
{
    sii_int ret;
    sii_wchar *psrc1;
    sii_byte *pdst0;

    pdst0 = *inout_dst;
    while (in_src_chars) {
        psrc1 = *inout_src;
        ret = (*self->fCharsetProcs->fEncodePProc)(self, inout_src, in_src_chars, inout_dst);
        SII_ASSERT(ret == FCodec_RET_FOUND_ZERO || ret == FCodec_RET_OK ||
            ret == FCodec_ERR_UNMAPPING || ret == FCodec_ERR_ILLEGAL_SEQ || ret == FCodec_ERR_FEW_SRC);
        if (FCodec_ERROR(ret)) {
            ret = FCodec_EncodeHandleError(self, inout_src, sii_nil, SII_INT_MAX, ret);
            if (FCodec_ERROR(ret)) {
                return ret;
            } else {
                (*inout_dst) += ret;
            }
        }
        in_src_chars -= (*inout_src - psrc1);
    }
    return (*inout_dst - pdst0);
}

static sii_int
FCodec_EncodeR_cs(FCodec *self, sii_wchar **inout_src, sii_byte **inout_dst, sii_int in_dst_bytes)
{
    sii_int ret;
    sii_byte *pdst0, *pdst1;

    pdst0 = *inout_dst;
    for (;;) {
        pdst1 = *inout_dst;
        ret = (*self->fCharsetProcs->fEncodeRProc)(self, inout_src, SII_INT_MAX, inout_dst, in_dst_bytes);
        SII_ASSERT(ret == FCodec_RET_FOUND_ZERO || ret == FCodec_RET_OK ||
            ret == FCodec_ERR_UNMAPPING || ret == FCodec_ERR_ILLEGAL_SEQ || ret == FCodec_ERR_FEW_DST);
        if (FCodec_ERROR(ret)) {
            ret = FCodec_EncodeHandleError(self, inout_src, *inout_dst, in_dst_bytes - (*inout_dst - pdst1), ret);
            if (FCodec_ERROR(ret)) {
                return ret;
            } else {
                (*inout_dst) += ret;
            }
        } else if (ret == FCodec_RET_FOUND_ZERO) {
            return (*inout_dst - pdst0);
        }
        in_dst_bytes -= (*inout_dst - pdst1);
    }
    /* never reach at here */
}

static sii_int
FCodec_EncodeR_ss(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
{
    sii_int ret;
    sii_wchar *psrc1;
    sii_byte *pdst0, *pdst1;

    pdst0 = *inout_dst;
    while (in_src_chars) {
        pdst1 = *inout_dst;
        psrc1 = *inout_src;
        ret = (*self->fCharsetProcs->fEncodeRProc)(self, inout_src, in_src_chars, inout_dst, in_dst_bytes);
        SII_ASSERT(ret == FCodec_RET_FOUND_ZERO || ret == FCodec_RET_OK ||
            ret == FCodec_ERR_UNMAPPING || ret == FCodec_ERR_ILLEGAL_SEQ || ret == FCodec_ERR_FEW_SRC || ret == FCodec_ERR_FEW_DST);
        if (FCodec_ERROR(ret)) {
            ret = FCodec_EncodeHandleError(self, inout_src, *inout_dst, in_dst_bytes - (*inout_dst - pdst1), ret);
            if (FCodec_ERROR(ret)) {
                return ret;
            } else {
                (*inout_dst) += ret;
            }
        }
        in_dst_bytes -= (*inout_dst - pdst1);
        in_src_chars -= (*inout_src - psrc1);
    }
    return (*inout_dst - pdst0);
}

SII_PRIVATE SII_ROM sii_wchar cFCodec_BOM[1] = {0xfeff};

static sii_bool
FCodec_IsNativeLittleEndian(void)
{
    return sii_reint_cast(sii_byte *, cFCodec_BOM)[1] == 0xfe;
}

/* API */

sii_bool
FCodec_Initialize(FCodec *self, FCodec_CHARSET in_charset)
{
    SII_ASSERT(0 <= in_charset && in_charset < FCodec_CHARSETs);

    if (in_charset == FCodec_CHARSET_UTF16NE) {
        in_charset = FCodec_IsNativeLittleEndian() ? FCodec_CHARSET_UTF16LE : FCodec_CHARSET_UTF16BE;
    } else if (in_charset == FCodec_CHARSET_UTF32NE) {
        in_charset = FCodec_IsNativeLittleEndian() ? FCodec_CHARSET_UTF32LE : FCodec_CHARSET_UTF32BE;
    }

    self->fRealCharset = in_charset;
    self->fCharsetProcs = &(cFCodecCharsetProcs[self->fRealCharset]);
    self->fModeFlag = 0;
    self->fDecodeUnmappingSubstCharSeq = sii_const_cast(sii_wchar *, cFCodec_DecodeSubstCharSeq);
    self->fDecodeIllegalSeqSubstCharSeq = sii_const_cast(sii_wchar *, cFCodec_DecodeSubstCharSeq);
    self->fDecodeUnmappingSubstChars = SII_ARRAYSIZE(cFCodec_DecodeSubstCharSeq);
    self->fDecodeIllegalSeqSubstChars = SII_ARRAYSIZE(cFCodec_DecodeSubstCharSeq);
    self->fEncodeUnmappingSubstByteSeq = sii_const_cast(sii_byte *, self->fCharsetProcs->fEncodeSubstByteSeq);
    self->fEncodeIllegalSeqSubstByteSeq = sii_const_cast(sii_byte *, self->fCharsetProcs->fEncodeSubstByteSeq);
    self->fEncodeUnmappingSubstBytes = self->fCharsetProcs->fEncodeSubstBytes;
    self->fEncodeIllegalSeqSubstBytes = self->fCharsetProcs->fEncodeSubstBytes;
    FCodec_ResetDecodeState(self);
    FCodec_ResetEncodeState(self);
    return sii_true;
}

void
FCodec_Finalize(FCodec *self)
{
    /* do nothing */
}

FCodec_BASIC_CHARSET_TYPE
FCodec_BasicCharsetType(FCodec *self)
{
    return self->fCharsetProcs->fBasicCharsetType;
}

FCodec_CHARSET
FCodec_RealCharset(FCodec *self)
{
    return self->fRealCharset;
}

sii_int
FCodec_MinBytesPerChar(FCodec *self)
{
    return self->fCharsetProcs->fMinBytesPerChar;
}

sii_int
FCodec_MaxBytesPerChar(FCodec *self)
{
    return self->fCharsetProcs->fMaxBytesPerChar;
}

sii_bool
FCodec_SetDecodeUnmappingSubstMode(FCodec *self, sii_bool in_enable)
{
    sii_bool ret;

    ret = (self->fModeFlag & FCodec_MODE_DECODE_UNMAPPING_SUBST) != 0;
    if (in_enable) {
        self->fModeFlag |= FCodec_MODE_DECODE_UNMAPPING_SUBST;
    } else {
        self->fModeFlag &= ~FCodec_MODE_DECODE_UNMAPPING_SUBST;
    }
    return ret;
}

sii_bool
FCodec_SetDecodeIllegalSeqSubstMode(FCodec *self, sii_bool in_enable)
{
    sii_bool ret;

    ret = (self->fModeFlag & FCodec_MODE_DECODE_ILLEGAL_SEQ_SUBST) != 0;
    if (in_enable) {
        self->fModeFlag |= FCodec_MODE_DECODE_ILLEGAL_SEQ_SUBST;
    } else {
        self->fModeFlag &= ~FCodec_MODE_DECODE_ILLEGAL_SEQ_SUBST;
    }
    return ret;
}

sii_bool
FCodec_SetEncodeUnmappingSubstMode(FCodec *self, sii_bool in_enable)
{
    sii_bool ret;

    ret = (self->fModeFlag & FCodec_MODE_ENCODE_UNMAPPING_SUBST) != 0;
    if (in_enable) {
        self->fModeFlag |= FCodec_MODE_ENCODE_UNMAPPING_SUBST;
    } else {
        self->fModeFlag &= ~FCodec_MODE_ENCODE_UNMAPPING_SUBST;
    }
    return ret;
}

sii_bool
FCodec_SetEncodeIllegalSeqSubstMode(FCodec *self, sii_bool in_enable)
{
    sii_bool ret;

    ret = (self->fModeFlag & FCodec_MODE_ENCODE_ILLEGAL_SEQ_SUBST) != 0;
    if (in_enable) {
        self->fModeFlag |= FCodec_MODE_ENCODE_ILLEGAL_SEQ_SUBST;
    } else {
        self->fModeFlag &= ~FCodec_MODE_ENCODE_ILLEGAL_SEQ_SUBST;
    }
    return ret;
}

void
FCodec_SetDecodeUnmappingSubstCharSeq(FCodec *self, sii_wchar *in_seq, sii_int in_chars)
{
    SII_ASSERT(0 <= in_chars && in_chars < 256);
    SII_ASSERT(SII_IF_THEN(in_seq == sii_nil, in_chars == 0));

    self->fDecodeUnmappingSubstCharSeq = in_seq;
    self->fDecodeUnmappingSubstChars = sii_numeric_cast(sii_byte, in_chars);
}

void
FCodec_SetDecodeIllegalSeqSubstCharSeq(FCodec *self, sii_wchar *in_seq, sii_int in_chars)
{
    SII_ASSERT(0 <= in_chars && in_chars < 256);
    SII_ASSERT(SII_IF_THEN(in_seq == sii_nil, in_chars == 0));

    self->fDecodeIllegalSeqSubstCharSeq = in_seq;
    self->fDecodeIllegalSeqSubstChars = sii_numeric_cast(sii_byte, in_chars);
}

void
FCodec_SetEncodeUnmappingSubstByteSeq(FCodec *self, sii_byte *in_seq, sii_int in_bytes)
{
    SII_ASSERT(0 <= in_bytes && in_bytes < 256);
    SII_ASSERT(SII_IF_THEN(in_seq == sii_nil, in_bytes == 0));

    self->fEncodeUnmappingSubstByteSeq = in_seq;
    self->fEncodeUnmappingSubstBytes = sii_numeric_cast(sii_byte, in_bytes);
}

void
FCodec_SetEncodeIllegalSeqSubstByteSeq(FCodec *self, sii_byte *in_seq, sii_int in_bytes)
{
    SII_ASSERT(0 <= in_bytes && in_bytes < 256);
    SII_ASSERT(SII_IF_THEN(in_seq == sii_nil, in_bytes == 0));

    self->fEncodeIllegalSeqSubstByteSeq = in_seq;
    self->fEncodeIllegalSeqSubstBytes = sii_numeric_cast(sii_byte, in_bytes);
}

void
FCodec_ResetDecodeState(FCodec *self)
{
    self->fDecodeISO2022GL = FCodec_ISO2022_INVOKED_NONE;
    self->fDecodeISO2022GR = FCodec_ISO2022_INVOKED_NONE;
}

void
FCodec_ResetEncodeState(FCodec *self)
{
    self->fEncodeISO2022GL = FCodec_ISO2022_INVOKED_NONE;
    self->fEncodeISO2022GR = FCodec_ISO2022_INVOKED_NONE;
}

sii_int
FCodec_Decode(FCodec *self, sii_byte *in_src, sii_int in_src_bytes, sii_wchar *in_dst, sii_int in_dst_chars, sii_byte **out_src, sii_wchar **out_dst)
{
    sii_byte *psrc;
    sii_wchar *pdst;
    sii_int ret;

    psrc = in_src;
    pdst = in_dst;
    if (in_src_bytes == -1) {
        if (!pdst) {
            ret = FCodec_DecodeP_cs(self, &psrc, &pdst);
        } else {
            if (in_dst_chars == -1) {
                ret = FCodec_DecodeR_cs(self, &psrc, &pdst, SII_INT_MAX);
            } else {
                ret = FCodec_DecodeR_cs(self, &psrc, &pdst, in_dst_chars);
            }
        }
    } else {
        if (!pdst) {
            ret = FCodec_DecodeP_ss(self, &psrc, in_src_bytes, &pdst);
        } else {
            if (in_dst_chars == -1) {
                ret = FCodec_DecodeR_ss(self, &psrc, in_src_bytes, &pdst, SII_INT_MAX);
            } else {
                ret = FCodec_DecodeR_ss(self, &psrc, in_src_bytes, &pdst, in_dst_chars);
            }
        }
    }
    if (out_src) {
        *out_src = psrc;
    }
    if (out_dst) {
        *out_dst = pdst;
    }
    return ret;
}

sii_int
FCodec_Encode(FCodec *self, sii_wchar *in_src, sii_int in_src_chars, sii_byte *in_dst, sii_int in_dst_bytes, sii_wchar **out_src, sii_byte **out_dst)
{
    sii_wchar *psrc;
    sii_byte *pdst;
    sii_int ret;

    psrc = in_src;
    pdst = in_dst;
    if (in_src_chars == -1) {
        if (!pdst) {
            ret = FCodec_EncodeP_cs(self, &psrc, &pdst);
        } else {
            if (in_dst_bytes == -1) {
                ret = FCodec_EncodeR_cs(self, &psrc, &pdst, SII_INT_MAX);
            } else {
                ret = FCodec_EncodeR_cs(self, &psrc, &pdst, in_dst_bytes);
            }
        }
    } else {
        if (!pdst) {
            ret = FCodec_EncodeP_ss(self, &psrc, in_src_chars, &pdst);
        } else {
            if (in_dst_bytes == -1) {
                ret = FCodec_EncodeR_ss(self, &psrc, in_src_chars, &pdst, SII_INT_MAX);
            } else {
                ret = FCodec_EncodeR_ss(self, &psrc, in_src_chars, &pdst, in_dst_bytes);
            }
        }
    }
    if (out_src) {
        *out_src = psrc;
    }
    if (out_dst) {
        *out_dst = pdst;
    }
    return ret;
}
