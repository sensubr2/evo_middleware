/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/encode.h>
#include <sii/memory.h>
#include <sii/clib.h>

#define FTextDecoder_MAX_ADVANCED_BYTES 5
    /* more than (max MBCS byets or escape sequence bytes - 1)  */
    /*   max bytes of ISO2022 escape sequence are 4.            */
    /*   max bytes of CESU-8 char are 6.                        */

#define FTextDecoder_FRAGMENT_BUF(frag) ((sii_byte *)(frag) + SII_OFFSETOF(FTextDecoder_Fragment, fBuf))

enum {
    FIND_CHARSET_ATTR_INIT,
    FIND_CHARSET_ATTR_FOUND_LT,
    FIND_CHARSET_ATTR_FIND_XML,
    FIND_CHARSET_ATTR_FIND_META,
    FIND_CHARSET_ATTR_FOUND_XML,
    FIND_CHARSET_ATTR_FOUND_META,
    FIND_CHARSET_ATTR_FIND_ENCODING,
    FIND_CHARSET_ATTR_FIND_CHARSET,
    FIND_CHARSET_ATTR_FIND_EQ,
    FIND_CHARSET_ATTR_PICKUP_CHARSET,
    FIND_CHARSET_ATTR_DONE
};

SII_PRIVATE SII_ROM sii_byte cFindCharsetAttrTokenXML[] = {'x','m','l'}; /* <?xml */
SII_PRIVATE SII_ROM sii_byte cFindCharsetAttrTokenMETA[] = {'e','t','a'}; /* <meta */
SII_PRIVATE SII_ROM sii_byte cFindCharsetAttrTokenENCODING[] = {'e','n','c','o','d','i','n','g'};
SII_PRIVATE SII_ROM sii_byte cFindCharsetAttrTokenCHARSET[] = {'c','h','a','r','s','e','t'};

#define FTextDecoder_MAX_CHARSET_ENTRIES (4 + 1) /* +1 is for UTF-8 */

struct FTextDecoders_CharsetEntries_ {
    sii_int fEntries;
    FCodec_CHARSET fCharset[FTextDecoder_MAX_CHARSET_ENTRIES];
    sii_int fConsumedBytes[FTextDecoder_MAX_CHARSET_ENTRIES];
    sii_bool fIsBasicTypeISO2022[FTextDecoder_MAX_CHARSET_ENTRIES];
};
typedef struct FTextDecoders_CharsetEntries_ FTextDecoders_CharsetEntries;

/* function */

static void
FTextDecoder_CheckHeader(FTextDecoder *self, sii_byte *in_src, sii_int in_src_bytes)
{
    /* this function consider the possibility of UTF (UTF-8,16BE,16LE,32BE,32LE) */

    sii_int n;
    sii_byte *p;
    sii_word cc;

    SII_ASSERT(!self->fEnableDecode && self->fTextHeaderBytes < 4);

    p = self->fTextHeader;
    n = SII_MIN(in_src_bytes, 4 - self->fTextHeaderBytes);
    while (n-- > 0) {
        p[(self->fTextHeaderBytes)++] = *in_src++;
    }
    if (self->fTextHeaderBytes < 4) {
        return;
    }
    self->fEnableDecode = sii_true;

    cc = (sii_word)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
    /* At first, check UTF BOM */
    if ((cc & 0xffffff00) == 0xefbbbf00) {
        self->fUTFCharset = FCodec_CHARSET_UTF8;
        self->fUTFBOMBytes = 3;
        return;
    } else if ((cc & 0xffff0000) == 0xfeff0000) {
        self->fUTFCharset = FCodec_CHARSET_UTF16BE;
        self->fUTFBOMBytes = 2;
        return;
    } else if ((cc & 0xffffffff) == 0xfffe0000) {
        self->fUTFCharset = FCodec_CHARSET_UTF32LE;
        self->fUTFBOMBytes = 4;
        return;
    } else if ((cc & 0xffff0000) == 0xfffe0000) {
        self->fUTFCharset = FCodec_CHARSET_UTF16LE;
        self->fUTFBOMBytes = 2;
        return;
    } else if ((cc & 0xffffffff) == 0x0000feff) {
        self->fUTFCharset = FCodec_CHARSET_UTF32BE;
        self->fUTFBOMBytes = 4;
        return;
    }
    /* At second, check UTF-16,32 without BOM */
    /* Ugh!: assume that the first 1char and 2chars is ASCII. there will be a better method... */
    SII_ASSERT(self->fUTFBOMBytes == 0);
    if ((cc & 0xffffff00) == 0 && cc != 0) {
        self->fUTFCharset = FCodec_CHARSET_UTF32BE;
        return;
    } else if ((cc & 0x00ffffff) == 0 && cc != 0) {
        self->fUTFCharset = FCodec_CHARSET_UTF32LE;
        return;
    } else if ((cc & 0xff00ff00) == 0 && p[1] != 0 && p[3] != 0) {
        self->fUTFCharset = FCodec_CHARSET_UTF16BE;
        return;
    } else if ((cc & 0x00ff00ff) == 0 && p[0] != 0 && p[2] != 0) {
        self->fUTFCharset = FCodec_CHARSET_UTF16LE;
        return;
    }
}

static void
FTextDecoder_LookforCharsetMaterial(FTextDecoder *self, sii_byte *in_src, sii_int in_src_bytes)
{
    sii_int token_pos, state, attr_bytes, c;
    sii_byte *attr;
    sii_bool prev_tilde;

    if (!self->fEnableDecode) {
        FTextDecoder_CheckHeader(self, in_src, in_src_bytes);
    }

    prev_tilde = self->fPrevTILDE;
    token_pos = self->fFindCharsetAttrTokenPos;
    state = self->fFindCharsetAttrState;
    attr_bytes = self->fCharsetAttrBytes;
    attr = self->fCharsetAttr;

    while (in_src_bytes-- > 0) {
        c = *in_src++;

        /* check escape of ISO2022 */
        if (c == 0x1b || c == 0x0e || c == 0x0f) { /* <ESC> <SO> <SI> */
            self->fFoundESC = sii_true;
        }

        /* check escape of HZ (except ~~ and ~<LF>, because it cause misjudge of charset guess) */
        if (prev_tilde && (c == 0x7b || c == 0x7d)) { /* ~{ ~} */
            self->fFoundESC = sii_true;
        }
        prev_tilde = (c == 0x7e) ? sii_true : sii_false;

        /* from here, find charset or encoding attribute */

        /* tactics to find charset or encoding attribute            */
        /*   find form like the followings, don't pursue strictness */
        /*       <?xml encoding="UTF-8" ?>                          */
        /*       <meta charset=UTF-8>                               */
        /*   ignore 0x00 as consideration of UTF-16 and UTF-32      */
        /*   reset state, if bytes except the followings appear     */
        /*       0x09 - 0x0d(isspace), 0x20 - 0x7e(isprint)         */
        /*   charset attribute value consists of the following      */
        /*       ([A-Za-z0-9._] | '-')+                             */

        if (state == FIND_CHARSET_ATTR_DONE) {
            continue;
        }
        if (c == 0) {
            continue;
        } else if (!sii_ac_isspace(c) && !sii_ac_isprint(c)) {
            state = FIND_CHARSET_ATTR_INIT;
            continue;
        }
        c = sii_ac_tolower(c);
        switch (state) {
        case FIND_CHARSET_ATTR_INIT:
            if (c == '<') {
                state = FIND_CHARSET_ATTR_FOUND_LT;
            }
            break;
        case FIND_CHARSET_ATTR_FOUND_LT:
            if (c == '?') {
                state = FIND_CHARSET_ATTR_FIND_XML;
                token_pos = 0;
            } else if (c == 'm') {
                state = FIND_CHARSET_ATTR_FIND_META;
                token_pos = 0;
            } else {
                state = FIND_CHARSET_ATTR_INIT;
            }
            break;
        case FIND_CHARSET_ATTR_FIND_XML:
            if (c == cFindCharsetAttrTokenXML[token_pos++]) {
                if (token_pos == sii_sizeof(cFindCharsetAttrTokenXML)) {
                    state = FIND_CHARSET_ATTR_FOUND_XML;
                }
            } else {
                state = FIND_CHARSET_ATTR_INIT;
            }
            break;
        case FIND_CHARSET_ATTR_FIND_META:
            if (c == cFindCharsetAttrTokenMETA[token_pos++]) {
                if (token_pos == sii_sizeof(cFindCharsetAttrTokenMETA)) {
                    state = FIND_CHARSET_ATTR_FOUND_META;
                }
            } else {
                state = FIND_CHARSET_ATTR_INIT;
            }
            break;
        case FIND_CHARSET_ATTR_FOUND_XML:
            if (sii_ac_isspace(c)) {
                state = FIND_CHARSET_ATTR_FIND_ENCODING;
                token_pos = 0;
            } else {
                state = FIND_CHARSET_ATTR_INIT;
            }
            break;
        case FIND_CHARSET_ATTR_FOUND_META:
            if (sii_ac_isspace(c)) {
                state = FIND_CHARSET_ATTR_FIND_CHARSET;
                token_pos = 0;
            } else {
                state = FIND_CHARSET_ATTR_INIT;
            }
            break;
        case FIND_CHARSET_ATTR_FIND_ENCODING:
            if (c == '>' || c == '<') {
                state = FIND_CHARSET_ATTR_INIT;
            } else if (c == cFindCharsetAttrTokenENCODING[token_pos++]) {
                if (token_pos == sii_sizeof(cFindCharsetAttrTokenENCODING)) {
                    state = FIND_CHARSET_ATTR_FIND_EQ;
                }
            } else {
                token_pos = 0;
            }
            break;
        case FIND_CHARSET_ATTR_FIND_CHARSET:
            if (c == '>' || c == '<') {
                state = FIND_CHARSET_ATTR_INIT;
            } else if (c == cFindCharsetAttrTokenCHARSET[token_pos++]) {
                if (token_pos == sii_sizeof(cFindCharsetAttrTokenCHARSET)) {
                    state = FIND_CHARSET_ATTR_FIND_EQ;
                }
            } else {
                token_pos = 0;
            }
            break;
        case FIND_CHARSET_ATTR_FIND_EQ:
            if (c == '=') {
                state = FIND_CHARSET_ATTR_PICKUP_CHARSET;
            } else if (!sii_ac_isspace(c)) {
                state = FIND_CHARSET_ATTR_INIT;
            }
            break;
        case FIND_CHARSET_ATTR_PICKUP_CHARSET:
            if (sii_ac_isalnum(c) || c == '.' || c == '_' || c == '-') {
                attr[attr_bytes++] = (sii_byte)c;
                if (attr_bytes == FTextDecoder_CHARSET_ATTR_MAX_BYTES) {
                    state = FIND_CHARSET_ATTR_DONE;
                }
            } else if (attr_bytes == 0) {
                if (!sii_ac_isspace(c) && c != '"' && c != '\'') {
                    state = FIND_CHARSET_ATTR_INIT;
                    attr_bytes = 0;
                }
            } else {
                state = FIND_CHARSET_ATTR_DONE;
            }
            break;
        default:
            SII_ASSERT(sii_false);
            break;
        }
    }

    self->fPrevTILDE = prev_tilde;
    self->fFindCharsetAttrTokenPos = token_pos;
    self->fFindCharsetAttrState = state;
    self->fCharsetAttrBytes = attr_bytes;
}

static sii_bool
FTextDecoder_ForwardNBytes(FTextDecoder *self, sii_int in_n)
{
    FTextDecoder_Fragment *frag;
    sii_int frag_bytes;

    SII_ASSERT(in_n >= 0);
    frag = self->fFirstFragment;
    if (!frag) {
        return sii_false; /* there is not fragment from a beginning */
    }
    SII_ASSERT(self->fLeadOffset < frag->fFragmentBytes);
    frag_bytes = frag->fFragmentBytes - self->fLeadOffset;
    for (;;) {
        if (frag_bytes > in_n) {
            self->fLeadOffset += in_n;
            return sii_true;
        }
        in_n -= frag_bytes;
        self->fFirstFragment = frag->fNextFragment;
        sii_memory_free(frag);
        frag = self->fFirstFragment;
        self->fLeadOffset = 0;
        if (!frag) {
            self->fLastFragment = sii_nil;
            return sii_false; /* remaining bytes <= in_n. there is not fragment now */
        }
        frag_bytes = frag->fFragmentBytes;
    }
}

static sii_bool
FTextDecoder_IsSafeByteForUnkownCharset(sii_int in_c0, sii_byte *in_src, sii_int in_src_bytes)
{
    /* in_src_bytes dose not includes in_c0, in_src is next pointer of in_c0. */

    sii_int c1;

    /* Ugh!: Can enlarge safe bytes ?                                                        */
    /* HZ                   : ~{ ~} ~~ ~<LF>                                                 */
    /* ISO 2022-JP(cp50220) : <ESC>(B <ESC>(H <ESC>(J <ESC>(I <ESC>$B <ESC>$@ <SO> <SI>      */
    /* ISO 2022-JP-1,2      : (ISO 2022-JP) <ESC>(D <ESC>$A <ESC>(C <ESC>.A <ESC>.F          */
    /* ISO 2022-KR          : <ESC>$)C <SO> <SI>                                             */
    /* ISO 2022-CN-EXT      : <ESC>$)A <ESC>$)G <ESC>$*H <ESC>$)E <ESC>$+I <ESC>$+J <ESC>$+K */
    /*                        <ESC>$+L <ESC>$+M <ESC>N <ESC>O <SO> <SI>                      */
    /* VISCII               : 0x02 0x05 0x06 0x14 0x19 0x1e                                  */

    if ((0x20 <= in_c0 && in_c0 <= 0x7d) || in_c0 == 0x09 || in_c0 == 0x0a || in_c0 == 0x0d) {
        return sii_true;
    } else if (in_c0 == 0x7e && in_src_bytes >= 1) { /* HZ charset escape */
        c1 = *in_src;
        if (c1 != 0x7b && c1 != 0x7d && c1 != 0x7e && c1 != 0x0a) {
            return sii_true;
        }
    }
    return sii_false;
}

static sii_int
FTextDecoder_DecodeFirstFragment(FTextDecoder *self, sii_wchar *in_dst, sii_int in_dst_chars)
{
    FTextDecoder_Fragment *frag;
    sii_byte *src;
    sii_wchar *dst;
    sii_int src_bytes, c, n;

    SII_ASSERT(self->fFirstFragment);
    frag = self->fFirstFragment;
    src = FTextDecoder_FRAGMENT_BUF(frag) + self->fLeadOffset;
    SII_ASSERT(self->fLeadOffset < frag->fFragmentBytes);
    src_bytes = frag->fFragmentBytes - self->fLeadOffset + frag->fAdvancedBytes;
    dst = in_dst;
    if (self->fCharset != FCodec_CHARSET_UNKNOWN) {
        n = FCodec_Decode(&(self->fCodec), src, src_bytes, dst, in_dst_chars, &src, &dst);
        SII_ASSERT(n >= 0 || n == FCodec_ERR_FEW_SRC || FCodec_ERR_FEW_DST);
    } else {
        if (self->fUTFCharset != FCodec_CHARSET_UNKNOWN) {
            return 0;
        }
        while (src_bytes-- > 0 && in_dst_chars-- > 0) {
            c = *src++;
            if (FTextDecoder_IsSafeByteForUnkownCharset(c, src, src_bytes)) {
                *dst++ = (sii_wchar)c;
            } else {
                src--;
                break;
            }
        }
    }
    self->fLeadOffset = src - FTextDecoder_FRAGMENT_BUF(frag);
    SII_ASSERT(self->fLeadOffset <= frag->fFragmentBytes + frag->fAdvancedBytes);
    return dst - in_dst;
}

static sii_int
FTextDecoder_PseudoDecode(FTextDecoder *self, FCodec *in_codec, sii_int in_bytes, sii_int *out_err)
{
    FTextDecoder_Fragment *frag;
    sii_byte *src0, *src1;
    sii_int src_bytes, err, delta, consumed_bytes;

    err = 0; /* anything is ok except negative */
    consumed_bytes = 0;

    frag = self->fFirstFragment;
    if (!frag) {
        goto exit;
    }
    src0 = FTextDecoder_FRAGMENT_BUF(frag) + self->fLeadOffset;
    SII_ASSERT(self->fLeadOffset < frag->fFragmentBytes);
    src_bytes = frag->fFragmentBytes - self->fLeadOffset + frag->fAdvancedBytes;
    for (;;) {
        if (consumed_bytes + src_bytes > in_bytes) {
            src_bytes = in_bytes - consumed_bytes;
        }
        err = FCodec_Decode(in_codec, src0, src_bytes, sii_nil, 0, &src1, sii_nil);
        consumed_bytes += src1 - src0;
        if (err == 0 || err == FCodec_ERR_ILLEGAL_SEQ || err == FCodec_ERR_UNMAPPING) {
            goto exit; /* err == 0 is src_bytes == 0 or only escape sequence consumed */
        }
        delta = src1 - FTextDecoder_FRAGMENT_BUF(frag) - frag->fFragmentBytes;
        if (delta < 0) {
            goto exit; /* limited to in_bytes or a piece of MultiByteCharSet was left */
        }
        frag = frag->fNextFragment;
        if (frag && frag->fFragmentBytes == delta) {
            frag = frag->fNextFragment;
            delta = 0;
        }
        if (!frag) {
            goto exit;
        }
        src0 = FTextDecoder_FRAGMENT_BUF(frag) + delta;
        SII_ASSERT(delta < frag->fFragmentBytes);
        src_bytes = frag->fFragmentBytes - delta + frag->fAdvancedBytes;
    }
exit:
    *out_err = err;
    return consumed_bytes;
}

static FCodec_CHARSET
FTextDecoder_DecideCharset(FTextDecoder *self, FTextDecoder_LANGSET in_langset, sii_int in_bytes, sii_int *out_consumed_bytes)
{
    FTextDecoders_CharsetEntries entries;
    FCodec codec;
    sii_int err, entry, i;

    /* The confidence depends on ability for error detection of each codec and    */
    /* entry order of each charset. The following order be designed with use      */
    /* frequency and conversion speed when it use the native implementation codec */

    i = 0;
    /* add charsets belonging to langset to entries */
    switch (in_langset) {
    case FTextDecoder_LANGSET_UNICODE: /* UTF-8, CESU-8, UTF-16BE, UTF-16LE, UTF-32BE, UTF-32LE */
        entries.fCharset[i++] = FCodec_CHARSET_CESU8;
        break;
    case FTextDecoder_LANGSET_JAPANESE: /* SJIS, EUC-JP, ISO2022-JP */
        entries.fCharset[i++] = FCodec_CHARSET_ISO2022JP;
        entries.fCharset[i++] = FCodec_CHARSET_EUCJP;
        entries.fCharset[i++] = FCodec_CHARSET_SJIS;
        break;
    case FTextDecoder_LANGSET_KOREAN: /* EUC-KR, UHC */
        /*entries.fCharset[i++] = FCodec_CHARSET_EUCKR;*/ /* maybe unnecessary... */
        entries.fCharset[i++] = FCodec_CHARSET_UHC;
        break;
    case FTextDecoder_LANGSET_SIMPLIFIED_CHINESE: /* EUC-CN, GBK, GB18030, HZ */
        entries.fCharset[i++] = FCodec_CHARSET_HZ;
        entries.fCharset[i++] = FCodec_CHARSET_EUCCN;
        entries.fCharset[i++] = FCodec_CHARSET_GB18030;
        entries.fCharset[i++] = FCodec_CHARSET_GBK;
        break;
    case FTextDecoder_LANGSET_TRADITIONAL_CHINESE: /* BIG5, BIG5-HKSCS */
        entries.fCharset[i++] = FCodec_CHARSET_BIG5HKSCS;
        entries.fCharset[i++] = FCodec_CHARSET_BIG5;
        break;
    case FTextDecoder_LANGSET_WESTERN: /* US-ASCII, ISO8859-1, ISO8859-15, windows-1252 */
        /*entries.fCharset[i++] = FCodec_CHARSET_ASCII;*/ /* maybe unnecessary... */
        /*entries.fCharset[i++] = FCodec_CHARSET_ISO8859_15;*/ /* maybe unnecessary... */
        /*entries.fCharset[i++] = FCodec_CHARSET_ISO8859_1;*/ /* maybe unnecessary... */
        entries.fCharset[i++] = FCodec_CHARSET_CP1252;
        break;
    case FTextDecoder_LANGSET_CENTRAL_EUROPEAN: /* ISO8859-2, windows-1250 */
        entries.fCharset[i++] = FCodec_CHARSET_ISO8859_2;
        entries.fCharset[i++] = FCodec_CHARSET_CP1250;
        break;
    case FTextDecoder_LANGSET_SOUTH_EUROPEAN: /* ISO8859-3 */
        entries.fCharset[i++] = FCodec_CHARSET_ISO8859_3;
        break;
    case FTextDecoder_LANGSET_BALTIC: /* ISO8859-4, ISO8859-13, windows-1257 */
        /*entries.fCharset[i++] = FCodec_CHARSET_ISO8859_13;*/ /* maybe unnecessary... */
        entries.fCharset[i++] = FCodec_CHARSET_ISO8859_4;
        entries.fCharset[i++] = FCodec_CHARSET_CP1257;
        break;
    case FTextDecoder_LANGSET_CYRILLIC: /* ISO8859-5, windows-1251, KOI8-R */
        /*entries.fCharset[i++] = FCodec_CHARSET_ISO8859_5;*/ /* maybe unnecessary... */
        /*entries.fCharset[i++] = FCodec_CHARSET_KOI8_U;*/ /* maybe unnecessary... */
        entries.fCharset[i++] = FCodec_CHARSET_KOI8_R;
        entries.fCharset[i++] = FCodec_CHARSET_CP1251;
        break;
    case FTextDecoder_LANGSET_ARABIC: /* ISO8859-6, windows-1256 */
        entries.fCharset[i++] = FCodec_CHARSET_ISO8859_6;
        entries.fCharset[i++] = FCodec_CHARSET_CP1256;
        break;
    case FTextDecoder_LANGSET_GREEK: /* ISO8859-7, windows-1253 */
        entries.fCharset[i++] = FCodec_CHARSET_ISO8859_7;
        entries.fCharset[i++] = FCodec_CHARSET_CP1253;
        break;
    case FTextDecoder_LANGSET_HEBREW: /* ISO8859-8, ISO8859-8-I, windows-1255 */
        entries.fCharset[i++] = FCodec_CHARSET_ISO8859_8;
        /*entries.fCharset[i++] = FCodec_CHARSET_ISO8859_8_I;*/ /* maybe unnecessary... */
        entries.fCharset[i++] = FCodec_CHARSET_CP1255;
        break;
    case FTextDecoder_LANGSET_TURKISH: /* ISO8859-9, windows-1254 */
        /*entries.fCharset[i++] = FCodec_CHARSET_ISO8859_9;*/ /* maybe unnecessary... */
        entries.fCharset[i++] = FCodec_CHARSET_CP1254;
        break;
    case FTextDecoder_LANGSET_NORDIC: /* ISO8859-10 */
        entries.fCharset[i++] = FCodec_CHARSET_ISO8859_10;
        break;
    case FTextDecoder_LANGSET_THAI: /* ISO8859-11(TIS-620), windows-874 */
        /*entries.fCharset[i++] = FCodec_CHARSET_ISO8859_11;*/ /* maybe unnecessary... */
        entries.fCharset[i++] = FCodec_CHARSET_CP874;
        break;
    case FTextDecoder_LANGSET_CELTIC: /* ISO8859-14 */
        entries.fCharset[i++] = FCodec_CHARSET_ISO8859_14;
        break;
    case FTextDecoder_LANGSET_SOUTH_EASTERN_EUROPEAN: /* ISO8859-16 */
        entries.fCharset[i++] = FCodec_CHARSET_ISO8859_16;
        break;
    case FTextDecoder_LANGSET_VIETNAMESE: /* VISCII, windows-1258 */
        entries.fCharset[i++] = FCodec_CHARSET_VISCII;
        entries.fCharset[i++] = FCodec_CHARSET_CP1258;
        break;
    default:
        SII_ASSERT(sii_false);
        break;
    }
    /* add UTF-8 to entries */
    entries.fCharset[i++] = FCodec_CHARSET_UTF8;

    entries.fEntries = i;
    for (i = 0; i < entries.fEntries; i++) {
        if (FCodec_Initialize(&codec, entries.fCharset[i])) {
            entries.fIsBasicTypeISO2022[i] = FCodec_BasicCharsetType(&codec) == FCodec_BASIC_CHARSET_TYPE_ISO2022 ? sii_true : sii_false;
            entries.fConsumedBytes[i] = FTextDecoder_PseudoDecode(self, &codec, in_bytes, &err);
            if (err == FCodec_ERR_FEW_SRC) {
                SII_ASSERT(in_bytes - entries.fConsumedBytes[i] <= FTextDecoder_MAX_ADVANCED_BYTES);
                entries.fConsumedBytes[i] = in_bytes;
            }
            FCodec_Finalize(&codec);
        } else {
            entries.fIsBasicTypeISO2022[i] = sii_false;
            entries.fConsumedBytes[i] = -1;
        }
    }

    /* the priority to decide charset is the following */
    /*   1st : consumed bytes                          */
    /*   2nd : ISO2022 basic type and found escape     */
    /*   3rd : backward entry order                    */

    entry = 0;
    for (i = 1; i < entries.fEntries; i++) {
        if (entries.fConsumedBytes[i]  > entries.fConsumedBytes[entry]) {
            entry = i;
        } else if (entries.fConsumedBytes[i] == entries.fConsumedBytes[entry]) {
            if (self->fFoundESC && entries.fIsBasicTypeISO2022[entry] && !entries.fIsBasicTypeISO2022[i]) {
                continue;
            }
            entry = i;
        }
    }
    *out_consumed_bytes = entries.fConsumedBytes[entry];
    return entries.fCharset[entry];
}

/* API */

FTextDecoder *
FTextDecoder_New(void)
{
    FTextDecoder *obj;

    obj = sii_memory_alloc(sii_sizeof(FTextDecoder));
    if (!obj) {
        return sii_nil;
    }
    obj->fCharset = FCodec_CHARSET_UNKNOWN;
    obj->fFirstFragment = sii_nil;
    obj->fLastFragment = sii_nil;
    obj->fLeadOffset = 0;
    obj->fEOD = sii_false;
    obj->fEnableDecode = sii_false;
    obj->fTextHeaderBytes = 0;
    obj->fUTFCharset = FCodec_CHARSET_UNKNOWN;
    obj->fUTFBOMBytes = 0;
    obj->fFindCharsetAttrState = FIND_CHARSET_ATTR_INIT;
    obj->fFindCharsetAttrTokenPos = 0;
    obj->fCharsetAttrBytes = 0;
    obj->fFoundESC = sii_false;
    obj->fPrevTILDE = sii_false;
    return obj;
}

void
FTextDecoder_Delete(FTextDecoder *self)
{
    FTextDecoder_Fragment *frag, *next_frag;

    if (self->fCharset != FCodec_CHARSET_UNKNOWN) {
        FCodec_Finalize(&(self->fCodec));
    }
    frag = self->fFirstFragment;
    while (frag) {
        next_frag = frag->fNextFragment;
        sii_memory_free(frag);
        frag = next_frag;
    }
    sii_memory_free(self);
}

sii_bool
FTextDecoder_Append(FTextDecoder *self, sii_byte *in_src, sii_int in_src_bytes, sii_bool in_eod)
{
    FTextDecoder_Fragment *frag, *last_frag;
    sii_int alloc_bytes, advanced_bytes;
    sii_byte *p, *q;

    SII_ASSERT(SII_IF_THEN(in_eod, !self->fEOD));
    self->fEOD = in_eod;

    SII_ASSERT(SII_IF_THEN(!in_src, in_src_bytes <= 0));
    if (in_src_bytes <= 0) {
        return sii_true; /* maybe it was only a notice of EOD. */
    }

    alloc_bytes = SII_OFFSETOF(FTextDecoder_Fragment, fBuf) + in_src_bytes + FTextDecoder_MAX_ADVANCED_BYTES;
    frag = sii_memory_alloc(alloc_bytes);
    if (!frag) {
        return sii_false;
    }
    sii_memcpy(FTextDecoder_FRAGMENT_BUF(frag), in_src, in_src_bytes);
    frag->fNextFragment = sii_nil;
    frag->fFragmentBytes = in_src_bytes;
    frag->fAdvancedBytes = 0;

    if (self->fCharset == FCodec_CHARSET_UNKNOWN) {
        FTextDecoder_LookforCharsetMaterial(self, in_src, in_src_bytes);
    }

    last_frag = self->fLastFragment;
    if (last_frag) {
        SII_ASSERT(self->fFirstFragment);
        last_frag->fNextFragment = frag;
        advanced_bytes = SII_MIN(FTextDecoder_MAX_ADVANCED_BYTES, frag->fFragmentBytes);
        p = FTextDecoder_FRAGMENT_BUF(last_frag) + last_frag->fFragmentBytes;
        q = FTextDecoder_FRAGMENT_BUF(frag);
        sii_memcpy(p, q, advanced_bytes);
        last_frag->fAdvancedBytes = advanced_bytes;
    } else {
        SII_ASSERT(!self->fFirstFragment);
        self->fFirstFragment = frag;
    }
    self->fLastFragment = frag;

    return sii_true;
}

sii_int
FTextDecoder_Decode(FTextDecoder *self, sii_wchar *in_dst, sii_int in_dst_chars)
{
    FTextDecoder_Fragment *frag;
    sii_int n, delta, chars;

    if (!self->fEnableDecode) {
        return 0;
    }
    frag = self->fFirstFragment;
    if (!frag) {
        return 0;
    }
    chars = 0;
    for (;;) {
        SII_ASSERT(in_dst_chars >= 0);
        if (in_dst_chars == 0) {
            return chars;
        }
        n = FTextDecoder_DecodeFirstFragment(self, in_dst, in_dst_chars);
        in_dst_chars -= n;
        in_dst += n;
        chars += n;

        delta = self->fLeadOffset - frag->fFragmentBytes;
        if (delta < 0) {
            return chars;
        }
        self->fFirstFragment = frag->fNextFragment;
        sii_memory_free(frag);
        frag = self->fFirstFragment;
        self->fLeadOffset = 0;
        if (frag) {
            self->fLeadOffset = delta;
            if (frag->fFragmentBytes == self->fLeadOffset) {
                self->fFirstFragment = frag->fNextFragment;
                sii_memory_free(frag);
                frag = self->fFirstFragment;
                self->fLeadOffset = 0;
            }
        }
        if (!frag) {
            self->fLastFragment = sii_nil;
            return chars;
        }
    }
}

sii_bool
FTextDecoder_IsEOD(FTextDecoder *self)
{
    FTextDecoder_Fragment *frag;
    sii_byte *src;
    sii_int src_bytes, n;

    frag = self->fFirstFragment;
    if (self->fEOD && frag == self->fLastFragment) {
        if (!frag) {
            return sii_true; /* this case is that all fragments were decoded */
        } else if (self->fCharset != FCodec_CHARSET_UNKNOWN) {
            src = FTextDecoder_FRAGMENT_BUF(frag) + self->fLeadOffset;
            SII_ASSERT(self->fLeadOffset < frag->fFragmentBytes);
            src_bytes = frag->fFragmentBytes - self->fLeadOffset;
            SII_ASSERT(frag->fAdvancedBytes == 0);
            n = FCodec_Decode(&(self->fCodec), src, src_bytes, sii_nil, 0, sii_nil,sii_nil);
            SII_ASSERT(n > 0 || n == FCodec_ERR_FEW_SRC);
            if (n == FCodec_ERR_FEW_SRC) {
                SII_ASSERT(FTextDecoder_RemainingBytes(self) <= FTextDecoder_MAX_ADVANCED_BYTES);
                return sii_true; /* this case is that a piece of MultiByteCharSet was left last */
            }
        }
    }
    return sii_false;
}

sii_bool
FTextDecoder_SetCharset(FTextDecoder *self, FCodec_CHARSET in_charset)
{
    sii_bool ret;
    FCodec *codec;

    SII_ASSERT(self->fCharset == FCodec_CHARSET_UNKNOWN && in_charset >= 0);
    codec = &(self->fCodec);
    ret = FCodec_Initialize(codec, in_charset);
    if (ret) {
        self->fCharset = in_charset;
        self->fEnableDecode = sii_true;
        if (self->fUTFCharset == in_charset) {
            FTextDecoder_ForwardNBytes(self, self->fUTFBOMBytes);
        }
        FCodec_SetDecodeUnmappingSubstMode(codec, sii_true);
        FCodec_SetDecodeIllegalSeqSubstMode(codec, sii_true);
    }
    return ret;
}

sii_int
FTextDecoder_RemainingBytes(FTextDecoder *self)
{
    FTextDecoder_Fragment *frag;
    sii_int bytes;

    frag = self->fFirstFragment;
    if (!frag) {
        return 0;
    }
    SII_ASSERT(self->fLeadOffset < frag->fFragmentBytes);
    bytes = frag->fFragmentBytes - self->fLeadOffset;
    for (;;) {
        frag = frag->fNextFragment;
        if (!frag) {
            return bytes;
        }
        bytes += frag->fFragmentBytes;
    }
}

sii_bool
FTextDecoder_CharsetAttr(FTextDecoder *self, sii_byte **out_s, sii_int *out_bytes)
{
    if (self->fFindCharsetAttrState == FIND_CHARSET_ATTR_DONE) {
        *out_s = self->fCharsetAttr;
        *out_bytes = self->fCharsetAttrBytes;
        return sii_true;
    }
    *out_s = sii_nil;
    *out_bytes = 0;
    return sii_false;
}

FCodec_CHARSET
FTextDecoder_GuessCharset(FTextDecoder *self, FTextDecoder_LANGSET in_langset, sii_int in_min_bytes, sii_int in_max_bytes, sii_int *out_score)
{
    sii_int remaining_bytes, consumed_bytes, score;
    FCodec_CHARSET charset;

    remaining_bytes = FTextDecoder_RemainingBytes(self);
    if (remaining_bytes == 0 || in_min_bytes > remaining_bytes) {
        charset = FCodec_CHARSET_UNKNOWN;
        score = 0;
        goto exit;
    }

    if (self->fUTFCharset != FCodec_CHARSET_UNKNOWN) {
        charset = self->fUTFCharset;
        score = FTextDecoder_GUESS_CHARSET_MAX_SCORE; /* Ugh!: OK ? */
        goto exit;
    }

    in_max_bytes = SII_MIN(in_max_bytes, remaining_bytes);
    charset = FTextDecoder_DecideCharset(self, in_langset, in_max_bytes, &consumed_bytes);
    SII_ASSERT((SII_INT_MAX / FTextDecoder_GUESS_CHARSET_MAX_SCORE) >= consumed_bytes);
    score = (consumed_bytes * FTextDecoder_GUESS_CHARSET_MAX_SCORE) / in_max_bytes;
    if (score == 0) {
        if (consumed_bytes == 0) {
            charset = FCodec_CHARSET_UNKNOWN;
        } else {
            score = 1;
        }
    }
exit:
    if (out_score) {
        *out_score = score;
    }
    return charset;
}
