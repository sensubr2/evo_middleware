/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_ENCODE_H
#define SII_ENCODE_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

/*
    abstract implementation layer of charset codec
*/

typedef struct FCodec_ FCodec;

/* for FCodec_BasicCharsetType() */
sii_enum(FCodec_BASIC_CHARSET_TYPE) {
    FCodec_BASIC_CHARSET_TYPE_SBCS,         /* Single Byte */
    FCodec_BASIC_CHARSET_TYPE_MBCS,         /* Multiple Byte */
    FCodec_BASIC_CHARSET_TYPE_ISO2022,      /* ISO 2022 */
    FCodec_BASIC_CHARSET_TYPE_DBCSBE,       /* Double Byte Big Endian */
    FCodec_BASIC_CHARSET_TYPE_DBCSLE,       /* Double Byte Little Endian */
    FCodec_BASIC_CHARSET_TYPE_QBCSBE,       /* Quad Byte Big Endian */
    FCodec_BASIC_CHARSET_TYPE_QBCSLE,       /* Quad Byte Little Endian */

    FCodec_BASIC_CHARSET_TYPEs
};

/* for FCodec_Initialize() */
/* the order of this enum depends on cFCodecCharsetProcs (sii_codec.c) */
/*
    If you are going to add new charset types to this enum,
    you must also add the corresponding types to nflibs/nfb/browser/include/nfb/browser.h, preserving the order of this enum.
*/
sii_enum(FCodec_CHARSET) {
    FCodec_CHARSET_UNKNOWN = -1,
    /* This is used to mean non-initialization of FCodec in the outside. This is unused in FCodec. */

/* FCodec_BASIC_CHARSET_TYPE_SBCS */
    FCodec_CHARSET_ASCII     = 0,
    FCodec_CHARSET_ISO8859_1,   /* Western European 1ISO_8859-1) Latin1 */
    FCodec_CHARSET_ISO8859_2,   /* Central European (ISO_8859-2) Latin2 */
    FCodec_CHARSET_ISO8859_3,   /* South European (ISO_8859-3) Latin3 */
    FCodec_CHARSET_ISO8859_4,   /* North European (ISO_8859-4) Latin4 */
    FCodec_CHARSET_ISO8859_5,   /* Cyrillic (ISO_8859-5) */
    FCodec_CHARSET_ISO8859_6,   /* Arabic (ISO_8859-6) */
    FCodec_CHARSET_ISO8859_7,   /* Greek (ISO_8859-7) */
    FCodec_CHARSET_ISO8859_8,   /* Hebrew Visual (ISO_8859-8) */
    FCodec_CHARSET_ISO8859_8_I, /* Hebrew Logical (ISO_8859-8-I) */
    FCodec_CHARSET_ISO8859_9,   /* Turkish (ISO_8859-9) Latin5 */
    FCodec_CHARSET_ISO8859_10,  /* Nordic (ISO_8859-10) Latin6 */
    FCodec_CHARSET_ISO8859_11,  /* Thai (ISO_8859-11, TIS-620) */
    FCodec_CHARSET_ISO8859_13,  /* Baltic Rim (ISO_8859-13) Latin7 */
    FCodec_CHARSET_ISO8859_14,  /* Celtic (ISO_8859-14) Latin8 */
    FCodec_CHARSET_ISO8859_15,  /* Latin-9 (ISO_8859-15) */
    FCodec_CHARSET_ISO8859_16,  /* South-Eastern European (ISO_8859-16) Latin-10 */
    FCodec_CHARSET_CP874,       /* Thai (windows-874) */
    FCodec_CHARSET_CP1250,      /* Central European (windows-1250) Latin2 */
    FCodec_CHARSET_CP1251,      /* Cyrillic (windows-1251) */
    FCodec_CHARSET_CP1252,      /* Western European (windows-1252) Latin1 */
    FCodec_CHARSET_CP1253,      /* Greek (windows-1253) */
    FCodec_CHARSET_CP1254,      /* Turkish (windows-1254) Latin5 */
    FCodec_CHARSET_CP1255,      /* Hebrew Visual (windows-1255) */
    FCodec_CHARSET_CP1256,      /* Arabic (windows-1256) */
    FCodec_CHARSET_CP1257,      /* North European (windows-1257) Latin4 */
    FCodec_CHARSET_CP1258,      /* Vietnamese (windows-1258) */
    FCodec_CHARSET_KOI8_R,      /* KOI8-R */
    FCodec_CHARSET_KOI8_U,      /* KOI8-U */
    FCodec_CHARSET_VISCII,      /* Vietnamese Standard Code for Information Interchange */

/* FCodec_BASIC_CHARSET_TYPE_MBCS */
    FCodec_CHARSET_UTF8,
    FCodec_CHARSET_CESU8,
    FCodec_CHARSET_SJIS,
    FCodec_CHARSET_EUCJP,
    FCodec_CHARSET_GBK,
    FCodec_CHARSET_GB18030,
    FCodec_CHARSET_EUCCN,
    FCodec_CHARSET_BIG5,
    FCodec_CHARSET_BIG5HKSCS,
    FCodec_CHARSET_UHC,
    FCodec_CHARSET_EUCKR,

/* FCodec_BASIC_CHARSET_TYPE_ISO2022 */
    FCodec_CHARSET_ISO2022JP,
    FCodec_CHARSET_HZ, /* HZ's basic type is not ISO2022 precisely, but is extremely similar */

/* FCodec_BASIC_CHARSET_TYPE_DBCSBE */
    FCodec_CHARSET_UTF16BE,

/* FCodec_BASIC_CHARSET_TYPE_DBCSLE */
    FCodec_CHARSET_UTF16LE,

/* Double byte native endian */
    FCodec_CHARSET_UTF16NE, /* It's special case. Either UTF16BE or UTF16LE is used according to the platform actually. */

/* FCodec_BASIC_CHARSET_TYPE_QBCSBE */
    FCodec_CHARSET_UTF32BE,

/* FCodec_BASIC_CHARSET_TYPE_QBCSLE */
    FCodec_CHARSET_UTF32LE,

/* Quad byte native endian */
    FCodec_CHARSET_UTF32NE, /* It's special case. Either UTF32BE or UTF32LE is used according to the platform actually. */

    FCodec_CHARSETs
};

/* for return of FCodec_Decode() and FCodec_Encode() */
#define FCodec_ERR_UNMAPPING   (-1)
#define FCodec_ERR_ILLEGAL_SEQ (-2)
#define FCodec_ERR_FEW_SRC     (-3)
#define FCodec_ERR_FEW_DST     (-4)
#define FCodec_ERR_UNKNOWN     (-5)

#define FCodec_ERROR(n) ((n) < 0)
sii_bool FCodec_Initialize(FCodec *self, FCodec_CHARSET in_charset);
void FCodec_Finalize(FCodec *self);
FCodec_BASIC_CHARSET_TYPE FCodec_BasicCharsetType(FCodec *self);
FCodec_CHARSET FCodec_RealCharset(FCodec *self);
sii_int FCodec_MinBytesPerChar(FCodec *self);
sii_int FCodec_MaxBytesPerChar(FCodec *self);
sii_bool FCodec_SetDecodeUnmappingSubstMode(FCodec *self, sii_bool in_enable);
sii_bool FCodec_SetDecodeIllegalSeqSubstMode(FCodec *self, sii_bool in_enable);
sii_bool FCodec_SetEncodeUnmappingSubstMode(FCodec *self, sii_bool in_enable);
sii_bool FCodec_SetEncodeIllegalSeqSubstMode(FCodec *self, sii_bool in_enable);
void FCodec_SetDecodeUnmappingSubstCharSeq(FCodec *self, sii_wchar *in_seq, sii_int in_chars);
void FCodec_SetDecodeIllegalSeqSubstCharSeq(FCodec *self, sii_wchar *in_seq, sii_int in_chars);
void FCodec_SetEncodeUnmappingSubstByteSeq(FCodec *self, sii_byte *in_seq, sii_int in_bytes);
void FCodec_SetEncodeIllegalSeqSubstByteSeq(FCodec *self, sii_byte *in_seq, sii_int in_bytes);
void FCodec_ResetDecodeState(FCodec *self);
void FCodec_ResetEncodeState(FCodec *self);
sii_int FCodec_Decode(FCodec *self, sii_byte *in_src, sii_int in_src_bytes, sii_wchar *in_dst, sii_int in_dst_chars, sii_byte **out_src, sii_wchar **out_dst);
sii_int FCodec_Encode(FCodec *self, sii_wchar *in_src, sii_int in_src_chars, sii_byte *in_dst, sii_int in_dst_bytes, sii_wchar **out_src, sii_byte **out_dst);

/*
    native implementation layer of charset codec
*/

typedef struct FCodecCharsetProcs_ FCodecCharsetProcs;

struct FCodec_ {
    SII_ROM FCodecCharsetProcs *fCharsetProcs;
    FCodec_CHARSET fRealCharset;
    sii_int fModeFlag;
    sii_wchar *fDecodeUnmappingSubstCharSeq;
    sii_wchar *fDecodeIllegalSeqSubstCharSeq;
    sii_char *fEncodeUnmappingSubstByteSeq;
    sii_char *fEncodeIllegalSeqSubstByteSeq;
    sii_byte fDecodeUnmappingSubstChars;
    sii_byte fDecodeIllegalSeqSubstChars;
    sii_byte fEncodeUnmappingSubstBytes;
    sii_byte fEncodeIllegalSeqSubstBytes;
    sii_byte fUnmappingSrcForward;
    sii_byte fDecodeISO2022GL;
    sii_byte fDecodeISO2022GR;
    sii_byte fDecodeISO2022G0;
    sii_byte fDecodeISO2022G1;
    sii_byte fEncodeISO2022GL;
    sii_byte fEncodeISO2022GR;
    sii_byte fEncodeISO2022G0;
    sii_byte fEncodeISO2022G1;
#if 0 /* currently unused. will be used in JP-2,3,4 and CN,CN-EXT */
    sii_byte fDecodeISO2022G2;
    sii_byte fDecodeISO2022G3;
    sii_byte fEncodeISO2022G2;
    sii_byte fEncodeISO2022G3;
#endif
};

#define FCodec_DecodeUnmappingSubstMode(self)     ((self)->fModeFlag & FCodec_MODE_DECODE_UNMAPPING_SUBST)
#define FCodec_DecodeUnmappingSubstCharSeq(self)  ((self)->fDecodeUnmappingSubstCharSeq)
#define FCodec_DecodeUnmappingSubstChars(self)    ((self)->fDecodeUnmappingSubstChars)
#define FCodec_DecodeIllegalSeqSubstMode(self)    ((self)->fModeFlag & FCodec_MODE_DECODE_ILLEGAL_SEQ_SUBST)
#define FCodec_DecodeIllegalSeqSubstCharSeq(self) ((self)->fDecodeIllegalSeqSubstCharSeq)
#define FCodec_DecodeIllegalSeqSubstChars(self)   ((self)->fDecodeIllegalSeqSubstChars)
#define FCodec_EncodeUnmappingSubstMode(self)     ((self)->fModeFlag & FCodec_MODE_ENCODE_UNMAPPING_SUBST)
#define FCodec_EncodeUnmappingSubstByteSeq(self)  ((self)->fEncodeUnmappingSubstByteSeq)
#define FCodec_EncodeUnmappingSubstBytes(self)    ((self)->fEncodeUnmappingSubstBytes)
#define FCodec_EncodeIllegalSeqSubstMode(self)    ((self)->fModeFlag & FCodec_MODE_ENCODE_ILLEGAL_SEQ_SUBST)
#define FCodec_EncodeIllegalSeqSubstByteSeq(self) ((self)->fEncodeIllegalSeqSubstByteSeq)
#define FCodec_EncodeIllegalSeqSubstBytes(self)   ((self)->fEncodeIllegalSeqSubstBytes)
#define FCodec_UnmappingSrcForward(self)          ((self)->fUnmappingSrcForward)
#define FCodec_SetUnmappingSrcForward(self, n)    ((self)->fUnmappingSrcForward = (n))

#define FCodec_DecodeISO2022GL(self)              ((self)->fDecodeISO2022GL)
#define FCodec_DecodeISO2022GR(self)              ((self)->fDecodeISO2022GR)
#define FCodec_DecodeISO2022G0(self)              ((self)->fDecodeISO2022G0)
#define FCodec_DecodeISO2022G1(self)              ((self)->fDecodeISO2022G1)
#define FCodec_SetDecodeISO2022GL(self, Gn)       ((self)->fDecodeISO2022GL = (Gn))
#define FCodec_SetDecodeISO2022GR(self, Gn)       ((self)->fDecodeISO2022GR = (Gn))
#define FCodec_SetDecodeISO2022G0(self, CCS)      ((self)->fDecodeISO2022G0 = (CCS))
#define FCodec_SetDecodeISO2022G1(self, CCS)      ((self)->fDecodeISO2022G1 = (CCS))

#define FCodec_EncodeISO2022GL(self)              ((self)->fEncodeISO2022GL)
#define FCodec_EncodeISO2022GR(self)              ((self)->fEncodeISO2022GR)
#define FCodec_EncodeISO2022G0(self)              ((self)->fEncodeISO2022G0)
#define FCodec_EncodeISO2022G1(self)              ((self)->fEncodeISO2022G1)
#define FCodec_SetEncodeISO2022GL(self, Gn)       ((self)->fEncodeISO2022GL = (Gn))
#define FCodec_SetEncodeISO2022GR(self, Gn)       ((self)->fEncodeISO2022GR = (Gn))
#define FCodec_SetEncodeISO2022G0(self, CCS)      ((self)->fEncodeISO2022G0 = (CCS))
#define FCodec_SetEncodeISO2022G1(self, CCS)      ((self)->fEncodeISO2022G1 = (CCS))

/* for FCodec.fDecode(Encode)ISO2022GL(R) */
#define FCodec_ISO2022_INVOKED_NONE 0xff
#define FCodec_ISO2022_INVOKED_G0   0x00
#define FCodec_ISO2022_INVOKED_G1   0x01
#define FCodec_ISO2022_INVOKED_G2   0x02
#define FCodec_ISO2022_INVOKED_G3   0x03

/* The below are internal use only. The others use FCodec_ERR_xxx */
#define FCodec_RET_FOUND_ZERO 0
#define FCodec_RET_OK         1

typedef sii_int (*FCodec_DecodePProc)(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
typedef sii_int (*FCodec_DecodeRProc)(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
typedef sii_int (*FCodec_EncodePProc)(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
typedef sii_int (*FCodec_EncodeRProc)(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

struct FCodecCharsetProcs_ {
    FCodec_DecodePProc fDecodePProc;
    FCodec_DecodeRProc fDecodeRProc;
    FCodec_EncodePProc fEncodePProc;
    FCodec_EncodeRProc fEncodeRProc;
    sii_int fCntrl;
    SII_ROM sii_byte *fEncodeSubstByteSeq;
    sii_byte fEncodeSubstBytes;
    sii_byte fBasicCharsetType;
    sii_byte fMinBytesPerChar;
    sii_byte fMaxBytesPerChar;
};

/* for FCodec.fModeFlag */
#define FCodec_MODE_DECODE_UNMAPPING_SUBST   0x00000001
#define FCodec_MODE_DECODE_ILLEGAL_SEQ_SUBST 0x00000002
#define FCodec_MODE_ENCODE_UNMAPPING_SUBST   0x00000004
#define FCodec_MODE_ENCODE_ILLEGAL_SEQ_SUBST 0x00000008

/* for FCodecCharsetProcs.fCntrl */
#define FCodec_CNTRL_NONE  0x00000000

/* single byte charset */
/* the order of this enum depends on cFCodec_SBCS_TransASCII_TableMap
   and cFCodec_SBCS_NoTransASCII_TableMap (sii_codec_sbcs.tbl) */
sii_enum(FCodec_CNTRL_SBCS) {
    FCodec_CNTRL_SBCS_ASCII       = 0,
    FCodec_CNTRL_SBCS_ISO8859_1,

    FCodec_CNTRL_SBCS_USE_TRANS_ASCII_TABLE,

    FCodec_CNTRL_SBCS_ISO8859_2 = FCodec_CNTRL_SBCS_USE_TRANS_ASCII_TABLE,
    FCodec_CNTRL_SBCS_ISO8859_3,
    FCodec_CNTRL_SBCS_ISO8859_4,
    FCodec_CNTRL_SBCS_ISO8859_5,
    FCodec_CNTRL_SBCS_ISO8859_6,
    FCodec_CNTRL_SBCS_ISO8859_7,
    FCodec_CNTRL_SBCS_ISO8859_8, /* FCodec_CHARSET_ISO8859_8 and FCodec_CHARSET_ISO8859_8_I */
    FCodec_CNTRL_SBCS_ISO8859_9,
    FCodec_CNTRL_SBCS_ISO8859_10,
    FCodec_CNTRL_SBCS_ISO8859_11,
    FCodec_CNTRL_SBCS_ISO8859_13,
    FCodec_CNTRL_SBCS_ISO8859_14,
    FCodec_CNTRL_SBCS_ISO8859_15,
    FCodec_CNTRL_SBCS_ISO8859_16,
    FCodec_CNTRL_SBCS_CP874,
    FCodec_CNTRL_SBCS_CP1250,
    FCodec_CNTRL_SBCS_CP1251,
    FCodec_CNTRL_SBCS_CP1252,
    FCodec_CNTRL_SBCS_CP1253,
    FCodec_CNTRL_SBCS_CP1254,
    FCodec_CNTRL_SBCS_CP1255,
    FCodec_CNTRL_SBCS_CP1256,
    FCodec_CNTRL_SBCS_CP1257,
    FCodec_CNTRL_SBCS_CP1258,
    FCodec_CNTRL_SBCS_KOI8_R,
    FCodec_CNTRL_SBCS_KOI8_U,

    FCodec_CNTRL_SBCS_USE_NO_TRANS_ASCII_TABLE,

    FCodec_CNTRL_SBCS_VISCII = FCodec_CNTRL_SBCS_USE_NO_TRANS_ASCII_TABLE,

    FCodec_CNTRL_SBCSs
};
sii_int FCodec_DecodeP_SBCS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_SBCS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_SBCS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_SBCS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* utf8 and cesu8 charset */
#define FCodec_CNTRL_UTF8_CESU8 0x00000001
sii_int FCodec_DecodeP_UTF8(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_UTF8(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_UTF8(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_UTF8(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* utf16be, utf16le and utf16ne charset */
#define FCodec_CNTRL_UTF16_LE 0x00000001
sii_int FCodec_DecodeP_UTF16(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_UTF16(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_UTF16(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_UTF16(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* utf32be, utf32le and utf32ne charset */
#define FCodec_CNTRL_UTF32_LE 0x00000001
sii_int FCodec_DecodeP_UTF32(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_UTF32(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_UTF32(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_UTF32(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* sjis charset */
sii_int FCodec_DecodeP_SJIS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_SJIS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_SJIS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_SJIS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* eucjp charset */
sii_int FCodec_DecodeP_EUCJP(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_EUCJP(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_EUCJP(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_EUCJP(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* iso2022jp charset */
sii_int FCodec_DecodeP_ISO2022JP(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_ISO2022JP(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_ISO2022JP(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_ISO2022JP(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* gbk charset */
sii_int FCodec_DecodeP_GBK(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_GBK(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_GBK(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_GBK(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* gb18030 charset */
sii_int FCodec_DecodeP_GB18030(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_GB18030(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_GB18030(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_GB18030(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* euccn charset */
sii_int FCodec_DecodeP_EUCCN(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_EUCCN(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_EUCCN(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_EUCCN(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* hz charset */
sii_int FCodec_DecodeP_HZ(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_HZ(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_HZ(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_HZ(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* big5 charset */
sii_int FCodec_DecodeP_BIG5(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_BIG5(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_BIG5(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_BIG5(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* big5hkscs charset */
sii_int FCodec_DecodeP_BIG5HKSCS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_BIG5HKSCS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_BIG5HKSCS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_BIG5HKSCS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* uhc charset */
sii_int FCodec_DecodeP_UHC(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_UHC(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_UHC(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_UHC(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/* euckr charset */
sii_int FCodec_DecodeP_EUCKR(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst);
sii_int FCodec_DecodeR_EUCKR(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars);
sii_int FCodec_EncodeP_EUCKR(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst);
sii_int FCodec_EncodeR_EUCKR(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes);

/*
    FTextDecoder
*/

#define FTextDecoder_GUESS_CHARSET_MAX_SCORE 100

sii_enum(FTextDecoder_LANGSET) {
    FTextDecoder_LANGSET_UNICODE,                /* UTF-8, CESU-8, UTF-16BE, UTF-16LE, UTF-32BE, UTF-32LE */

    FTextDecoder_LANGSET_JAPANESE,               /* SJIS, EUC-JP, ISO2022-JP */
    FTextDecoder_LANGSET_KOREAN,                 /* EUC-KR, UHC */
    FTextDecoder_LANGSET_SIMPLIFIED_CHINESE,     /* EUC-CN, GBK, GB18030, HZ */
    FTextDecoder_LANGSET_TRADITIONAL_CHINESE,    /* BIG5, BIG5-HKSCS */

    FTextDecoder_LANGSET_WESTERN,                /* US-ASCII, ISO8859-1, ISO8859-15, windows-1252 */
    FTextDecoder_LANGSET_CENTRAL_EUROPEAN,       /* ISO8859-2, windows-1250 */
    FTextDecoder_LANGSET_SOUTH_EUROPEAN,         /* ISO8859-3 */
    FTextDecoder_LANGSET_BALTIC,                 /* ISO8859-4, ISO8859-13, windows-1257 */
    FTextDecoder_LANGSET_CYRILLIC,               /* ISO8859-5, windows-1251, KOI8-U, KOI8-R */
    FTextDecoder_LANGSET_ARABIC,                 /* ISO8859-6, windows-1256 */
    FTextDecoder_LANGSET_GREEK,                  /* ISO8859-7, windows-1253 */
    FTextDecoder_LANGSET_HEBREW,                 /* ISO8859-8, ISO8859-8-I, windows-1255 */
    FTextDecoder_LANGSET_TURKISH,                /* ISO8859-9, windows-1254 */
    FTextDecoder_LANGSET_NORDIC,                 /* ISO8859-10 */
    FTextDecoder_LANGSET_THAI,                   /* ISO8859-11(TIS-620), windows-874 */
    FTextDecoder_LANGSET_CELTIC,                 /* ISO8859-14 */
    FTextDecoder_LANGSET_SOUTH_EASTERN_EUROPEAN, /* ISO8859-16 */
    FTextDecoder_LANGSET_VIETNAMESE,             /* VISCII, windows-1258 */

    FTextDecoder_LANGSETs
};

typedef struct FTextDecoder_Fragment_ FTextDecoder_Fragment;
typedef struct FTextDecoder_ FTextDecoder;

struct FTextDecoder_Fragment_ {
    FTextDecoder_Fragment *fNextFragment;
    sii_int fFragmentBytes;
    sii_int fAdvancedBytes;
    sii_byte fBuf[4]; /* dummy : must be tail */
};

#define FTextDecoder_TEXT_HEADER_MAX_BYTES 4 /* must be more than 4 currently */
#define FTextDecoder_CHARSET_ATTR_MAX_BYTES 32

struct FTextDecoder_ {
    FCodec_CHARSET fCharset;
    FCodec fCodec;
    FTextDecoder_Fragment *fFirstFragment;
    FTextDecoder_Fragment *fLastFragment;
    sii_int fLeadOffset;
    sii_int fTextHeaderBytes;
    FCodec_CHARSET fUTFCharset;
    sii_int fUTFBOMBytes;
    sii_int fCharsetAttrBytes;
    sii_int fFindCharsetAttrState;
    sii_int fFindCharsetAttrTokenPos;
    sii_byte fTextHeader[FTextDecoder_TEXT_HEADER_MAX_BYTES];
    sii_byte fCharsetAttr[FTextDecoder_CHARSET_ATTR_MAX_BYTES];
    sii_bool fEOD; /* End Of Data */
    sii_bool fEnableDecode; /* for wait CHARSET_UNKOWN decode till header check is over */
    sii_bool fFoundESC; /* for detecting the possibility of ISO2022 basic type charset */
    sii_bool fPrevTILDE; /* for detecting the possibility of HZ charset */
};

FTextDecoder *FTextDecoder_New(void);
void FTextDecoder_Delete(FTextDecoder *self);
sii_bool FTextDecoder_Append(FTextDecoder *self, sii_byte *in_src, sii_int in_src_bytes, sii_bool in_eod);
sii_int FTextDecoder_Decode(FTextDecoder *self, sii_wchar *in_dst, sii_int in_dst_chars);
sii_bool FTextDecoder_IsEOD(FTextDecoder *self);
sii_bool FTextDecoder_SetCharset(FTextDecoder *self, sii_int in_charset);
sii_int FTextDecoder_RemainingBytes(FTextDecoder *self);
sii_bool FTextDecoder_CharsetAttr(FTextDecoder *self, sii_byte **out_s, sii_int *out_bytes);
FCodec_CHARSET FTextDecoder_GuessCharset(FTextDecoder *self, FTextDecoder_LANGSET in_langset, sii_int in_min_bytes, sii_int in_max_bytes, sii_int *out_score);

SII_END_C_LINKAGE

#endif
