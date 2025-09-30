/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/encode.h>

#include "sii_codec_jp.tbl" /* can make automatically by sii_codec_jp.py */

/*
 * SJIS (CP932)
 * ~~~~~~~~~~~~
 *    Coded Character Set                1st Byte       2nd Byte
 * =================================  =============  =============  ============
 *  US-ASCII                           0x00 - 0x7f      --           in/out
 * ---------------------------------  -------------  -------------  ------------
 *  JIS X 0201 KATAKANA                0xa1 - 0xdf      --           in/out
 * ---------------------------------  -------------  -------------  ------------
 *  JIS X 0208                         0x81 - 0x86    0x40 - 0xfc    in/out(*1)
 *                                     0x88 - 0x9f
 *                                     0xe0 - 0xec
 * ---------------------------------  -------------  -------------  ------------
 *  NEC special characters             0x87           0x40 - 0xfc    in/out(*1)
 * ---------------------------------  -------------  -------------  ------------
 *  NEC selection of IBM extensions    0xed - 0xee    0x40 - 0xfc    in/out(*1)
 * ---------------------------------  -------------  -------------  ------------
 *  IBM extensions                     0xfa - 0xfc    0x40 - 0xfc    in/out(*1)
 * ---------------------------------  -------------  -------------  ------------
 *  Private Use Area                   0xf0 - 0xf9    0x40 - 0xfc    in/out
 * ---------------------------------  -------------  -------------  ------------
 *  (MS Extended Single Byte)          0x80, 0xa0,      --           in/out
 *                                     0xfd - 0xff
 * ---------------------------------  -------------  -------------  ------------
 *  (*1) priority at encode is JIS X 0208 > NEC special characters > IBM extensions > NEC selection of IBM extensions.
 *
 *
 * EUCJP (CP51932)
 * ~~~~~~~~~~~~~~~
 *    Coded Character Set                1st Byte       2nd Byte
 * =================================  =============  =============  ============
 *  US-ASCII                           0x00 - 0x7f      --           in/out
 * ---------------------------------  -------------  -------------  ------------
 *  JIS X 0201 KATAKANA                0x8e           0xa1 - 0xdf    in/out
 * ---------------------------------  -------------  -------------  ------------
 *  JIS X 0208                         0xa1 - 0xa8    0xa1 - 0xfe    in/out
 *                                     0xb0 - 0xf4
 * ---------------------------------  -------------  -------------  ------------
 *  NEC special characters             0xad           0xa1 - 0xfe    in/out
 * ---------------------------------  -------------  -------------  ------------
 *  NEC selection of IBM extensions    0xf9 - 0xfc    0xa1 - 0xfe    in/out(*2)
 * ---------------------------------  -------------  -------------  ------------
 *  (MS Extended Single Byte)          0x80,0xa0,       --           in/out
 *                                     0xfd - 0xff
 * ---------------------------------  -------------  -------------  ------------
 *  (*2) IBM extensions is converted into JIS X 0208 or NEC selection of IBM extensions at encode.
 *
 *
 * ISO2022JP (CP50220)
 * ~~~~~~~~~~~~~~~~~~~
 *    Coded Character Set                ESC seq.             1st Byte       2nd Byte
 * =================================  ===================  =============  =============  ============
 *  US-ASCII                           ESC(B,ESC(J,ESC(H    0x00 - 0x7f      --           in/out
 * ---------------------------------  -------------------  -------------  -------------  ------------
 *  JIS X 0201 KATAKANA                SO/SI                0x21 - 0x5f      --           in(*3)
 *                                     ESC(B,ESC(J,ESC(H    0xa1 - 0xdf
 * ---------------------------------  -------------------  -------------  -------------  ------------
 *  JIS X 0208                         ESC$@,ESC$B          0x21 - 0x28    0x21 - 0x7e    in/out
 *                                                          0x30 - 0x74
 * ---------------------------------  -------------------  -------------  -------------  ------------
 *  NEC special characters             ESC$@,ESC$B          0x2d           0xa1 - 0xfe    in/out
 * ---------------------------------  -------------------  -------------  -------------  ------------
 *  NEC selection of IBM extensions    ESC$@,ESC$B          0x79 - 0x7c    0xa1 - 0xfe    in/out(*4)
 * ---------------------------------  -------------------  -------------  -------------  ------------
 *  Private Use Area                   ESC$@,ESC$B          0x7f - 0x92    0xa1 - 0xfe    in/out
 * ---------------------------------  -------------------  -------------  -------------  ------------
 *  (MS Extended Single Byte)          ESC(B,ESC(J,ESC(H    0x80,0xa0,       --           in/out
 *                                                          0xfd - 0xff
 * ---------------------------------  -------------------  -------------  -------------  ------------
 *  (*3) JIS X 0201 KATAKANA is converted into JIS X 0208 with composition at encode.
 *  (*4) IBM extensions is converted into JIS X 0208 or NEC selection of IBM extensions at encode.
*/

static sii_int
FCodec_SJIS_DecodeBytes(FCodec *self, sii_int in_c0, sii_int in_src_bytes, sii_byte **inout_src)
{
    /* in_src_bytes includes in_c0, inout_src is next pointer of in_c0. */

    sii_int c1, wc, low_min, low_max;
    SII_ROM FCodec_JP_TableMap *map;
    SII_ROM sii_wchar *lookup;

    map = &cFCodec_SJIS_TableMap[in_c0];
    lookup = map->fDecodeLookup;
    if (lookup) {
        if (in_src_bytes >= 2) {
            low_min = map->fDecodeLowRangeMin;
            low_max = map->fDecodeLowRangeMax;
            c1 = **inout_src;
            if (low_min <= c1 && c1 <= low_max) {
                wc = lookup[c1 - low_min];
                if (wc != 0) {
                    *inout_src += 1;
                    return wc;
                }
            }
        }
    } else {
        map = &cFCodec_SJIS_TableMap[0];
        lookup = map->fDecodeLookup;
        low_min = map->fDecodeLowRangeMin;
        low_max = map->fDecodeLowRangeMax;
        if (low_min <= in_c0 && in_c0 <= low_max) {
            wc = lookup[in_c0 - low_min];
            if (wc != 0) {
                return wc;
            }
        }
    }
    if (!((0x81 <= in_c0 && in_c0 <= 0x9f) || (0xe0 <= in_c0 && in_c0 <= 0xfc))) {
        FCodec_SetUnmappingSrcForward(self, 1);
        return FCodec_ERR_UNMAPPING;
    } else {
        if (in_src_bytes >= 2) {
            c1 = **inout_src;
            if (0x40 <= c1 && c1 <= 0xfc) {
                if (0xf0 <= in_c0 && in_c0 <= 0xf9 && c1 != 0x7f) {
                    /* mapping between PUA ('in_c0 <= 0xf9' is for compatibility to cp932) */
                    wc = in_c0 * 188 + c1 + ((c1 > 0x7f) ? 0x2f7f : 0x2f80);
                    /* above is the same as
                        wc = (in_c0 - 0xf0) * 188 + (c1 - 0x40) + 0xe000;
                        if (c1 > 0x7f) wc--;                              */
                    *inout_src += 1;
                    return wc;
                }
                FCodec_SetUnmappingSrcForward(self, 2);
                return FCodec_ERR_UNMAPPING;
            } else {
                return FCodec_ERR_ILLEGAL_SEQ;
            }
        } else {
            return FCodec_ERR_FEW_SRC;
        }
    }
}

static sii_int
FCodec_SJIS_EncodeChar(FCodec *self, sii_int in_wc, sii_int in_src_chars, sii_wchar **inout_src)
{
    /* in_src_chars includes in_wc, inout_src is next pointer of in_wc. */

    sii_int cc, c0, c1, low_min, low_max;
    SII_ROM FCodec_JP_TableMap *map;
    SII_ROM sii_half *lookup;

    c0 = in_wc >> 8;
    map = &cFCodec_SJIS_TableMap[c0];
    lookup = map->fEncodeLookup;
    if (lookup) {
        low_min = map->fEncodeLowRangeMin;
        low_max = map->fEncodeLowRangeMax;
        c1 = in_wc & 0xff;
        if (low_min <= c1 && c1 <= low_max) {
            cc = *(lookup + c1 - low_min);
            if (cc != 0) {
                return cc;
            }
        }
    }
    if (0xe000 <= in_wc && in_wc <= 0xe757) {
        /* mapping between PUA ('in_wc <= 0xe757' is for compatibility to cp932) */
        cc = in_wc - 0xe000; c0 = cc / 188; c1 = cc % 188;
        cc = (c0 << 8) + c1 + ((c1 > 0x3e) ? 0xf041 : 0xf040);
        /* above is the same as
            c0 = (in_wc - 0xe000) / 188 + 0xf0;
            c1 = (in_wc - 0xe000) % 188 + 0x40;
            cc = c0 * 256 + c1;
            if (c1 > 0x7e) cc++;               */
        return cc;
    } else if (0xd800 <= in_wc && in_wc <= 0xdbff) {
        if (in_src_chars >= 2) {
            in_wc = **inout_src;
            if (0xdc00 <= in_wc && in_wc <= 0xdfff) {
                FCodec_SetUnmappingSrcForward(self, 2);
            } else {
                return FCodec_ERR_ILLEGAL_SEQ;
            }
        } else {
            return FCodec_ERR_FEW_SRC;
        }
    } else if (0xdc00 <= in_wc && in_wc <= 0xdfff) {
        return FCodec_ERR_ILLEGAL_SEQ;
    } else {
        FCodec_SetUnmappingSrcForward(self, 1);
    }
    return FCodec_ERR_UNMAPPING;
}

/*
        Shift_JIS (cp932) codec
*/

sii_int
FCodec_DecodeP_SJIS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
{
    sii_int c0, wc;
    sii_byte *psrc0, *psrc1;
    sii_wchar *pdst0;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        c0 = *psrc1++;
        if (c0 < 0x80) {
            if (c0 == 0) {
                psrc0 = psrc1;
                pdst0 += 1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else {
            wc = FCodec_SJIS_DecodeBytes(self, c0, in_src_bytes, &psrc1);
            if (FCodec_ERROR(wc)) {
                ret = wc; goto exit;
            }
        }
        pdst0 += 1;
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_DecodeR_SJIS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
{
    sii_int c0, wc;
    sii_byte *psrc0, *psrc1;
    sii_wchar *pdst0;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        c0 = *psrc1++;
        if (c0 < 0x80) {
            if (in_dst_chars >= 1) {
                *pdst0++ = sii_reint_cast(sii_wchar, c0);
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
            if (c0 == 0) {
                psrc0 = psrc1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else {
            wc = FCodec_SJIS_DecodeBytes(self, c0, in_src_bytes, &psrc1);
            if (FCodec_ERROR(wc)) {
                ret = wc; goto exit;
            }
            if (in_dst_chars >= 1) {
                *pdst0++ = sii_reint_cast(sii_wchar, wc);
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
        }
        in_dst_chars--;
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeP_SJIS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
{
    sii_int wc, cc;
    sii_wchar *psrc0, *psrc1;
    sii_byte *pdst0;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_chars -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_chars == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        wc = *psrc1++;
        if (wc < 0x80) {
            pdst0 += 1;
            if (wc == 0) {
                psrc0 = psrc1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else {
            cc = FCodec_SJIS_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            if (cc < 0x100) {
                pdst0 += 1;
            } else {
                pdst0 += 2;
            }
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeR_SJIS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
{
    sii_int wc, cc;
    sii_wchar *psrc0, *psrc1;
    sii_byte *pdst0, *pdst1;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = pdst1 = *inout_dst;
    for (;;) {
        in_src_chars -= (psrc1 - psrc0); psrc0 = psrc1;
        in_dst_bytes -= (pdst1 - pdst0); pdst0 = pdst1;
        if (in_src_chars == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        wc = *psrc1++;
        if (wc < 0x80) {
            if (in_dst_bytes >= 1) {
                *pdst1++ = sii_reint_cast(sii_byte, wc);
                if (wc == 0) {
                    psrc0 = psrc1;
                    pdst0 = pdst1;
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
        } else {
            cc = FCodec_SJIS_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            if (cc < 0x100) {
                if (in_dst_bytes >= 1) {
                    *pdst1++ = sii_reint_cast(sii_byte, cc);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else {
                if (in_dst_bytes >= 2) {
                    *pdst1++ = sii_reint_cast(sii_byte, cc >> 8);
                    *pdst1++ = sii_reint_cast(sii_byte, cc & 0xff);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            }
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

/*
        EUC-JP (cp51932) codec
*/

#define FCodec_EUC2SJIS_1ST(e1)     (((e1) - 0x81) >> 1) + (((e1) < 0xdf) ? 0x71 : 0xb1)
#define FCodec_EUC2SJIS_2ND(e1, e2) ((e2) - (((e1) & 1) ? (((e2) <= 0xdf) ? 0x61 : 0x60) : 0x02))
#define FCodec_SJIS2EUC_1ST(s1, s2) (((s1) << 1) - ((s1) <= 0x9f ? 0x60 : 0xe0) - ((s2) < 0x9f ? 1 : 0))
#define FCodec_SJIS2EUC_2ND(s2)     ((s2) + 0x61 - ((s2) > 0x7e ? 1 : 0) - ((s2) >= 0x9f ? 0x5e : 0))

sii_int
FCodec_DecodeP_EUCJP(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
{
    sii_int c0, c1, wc;
    sii_byte *psrc0, *psrc1, *p, c;
    sii_wchar *pdst0;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        c0 = *psrc1++;
        if (c0 < 0x80) { /* US-ASCII */
            if (c0 == 0) {
                psrc0 = psrc1;
                pdst0 += 1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else if (0xa1 <= c0 && c0 <= 0xfc) { /* JIS X 0208, NEC special characters and NEC selection of IBM ext. */
            /* 'c0 <= 0xfc' is for compatibility to cp51932 */
            if (in_src_bytes >= 2) {
                c1 = *psrc1++;
                if (0xa1 <= c1 && c1 <= 0xfe) {
                    c1 = FCodec_EUC2SJIS_2ND(c0, c1);
                    c0 = FCodec_EUC2SJIS_1ST(c0);
                    c = sii_reint_cast(sii_byte, c1); p = &c;
                    wc = FCodec_SJIS_DecodeBytes(self, c0, 2, &p);
                    if (FCodec_ERROR(wc)) {
                        ret = wc; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
        } else if (c0 == 0x8e) { /* JIS X 0201 KATAKANA */
            if (in_src_bytes >= 2) {
                c1 = *psrc1++;
                c = sii_reint_cast(sii_byte, c1); p = &c;
                wc = FCodec_SJIS_DecodeBytes(self, 0, 2, &p);
                if (FCodec_ERROR(wc)) {
                    if (wc == FCodec_ERR_UNMAPPING) {
                        /* overwrite the value that FCodec_SJIS_DecodeBytes() set */
                        FCodec_SetUnmappingSrcForward(self, 2);
                    }
                    ret = wc; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
        } else if (c0 == 0x8f) { /* JIS X 0212 */
            if (in_src_bytes >= 3) {
                FCodec_SetUnmappingSrcForward(self, 3);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
        } else { /* MS extended single byte */
            /* c0 == 0x80~0x8d, 0x90~0xa0, 0xfd~0xff */
            c = sii_reint_cast(sii_byte, c0); p = &c;
            wc = FCodec_SJIS_DecodeBytes(self, 0, 2, &p);
            if (FCodec_ERROR(wc)) {
                ret = wc; goto exit;
            }
        }
        pdst0 += 1;
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_DecodeR_EUCJP(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
{
    sii_int c0, c1, wc;
    sii_byte *psrc0, *psrc1, *p, c;
    sii_wchar *pdst0;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        c0 = *psrc1++;
        if (c0 < 0x80) { /* US-ASCII */
            if (in_dst_chars >= 1) {
                *pdst0++ = sii_reint_cast(sii_wchar, c0);
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
            if (c0 == 0) {
                psrc0 = psrc1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else if (0xa1 <= c0 && c0 <= 0xfc) { /* JIS X 0208, NEC special characters and NEC selection of IBM ext. */
            /* 'c0 <= 0xfc' is for compatibility to cp51932 */
            if (in_src_bytes >= 2) {
                c1 = *psrc1++;
                if (0xa1 <= c1 && c1 <= 0xfe) {
                    c1 = FCodec_EUC2SJIS_2ND(c0, c1);
                    c0 = FCodec_EUC2SJIS_1ST(c0);
                    c = sii_reint_cast(sii_byte, c1); p = &c;
                    wc = FCodec_SJIS_DecodeBytes(self, c0, 2, &p);
                    if (FCodec_ERROR(wc)) {
                        ret = wc; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                }
                if (in_dst_chars >= 1) {
                    *pdst0++ = sii_reint_cast(sii_wchar, wc);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
        } else if (c0 == 0x8e) { /* JIS X 0201 KATAKANA */
            if (in_src_bytes >= 2) {
                c1 = *psrc1++;
                c = sii_reint_cast(sii_byte, c1); p = &c;
                wc = FCodec_SJIS_DecodeBytes(self, 0, 2, &p);
                if (FCodec_ERROR(wc)) {
                    if (wc == FCodec_ERR_UNMAPPING) {
                        /* overwrite the value that FCodec_SJIS_DecodeBytes() set */
                        FCodec_SetUnmappingSrcForward(self, 2);
                    }
                    ret = wc; goto exit;
                }
                if (in_dst_chars >= 1) {
                    *pdst0++ = sii_reint_cast(sii_wchar, wc);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
        } else if (c0 == 0x8f) { /* JIS X 0212 */
            if (in_src_bytes >= 3) {
                FCodec_SetUnmappingSrcForward(self, 3);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
        } else { /* MS extended single byte */
            /* c0 == 0x80~0x8d, 0x90~0xa0, 0xfd~0xff */
            c = sii_reint_cast(sii_byte, c0); p = &c;
            wc = FCodec_SJIS_DecodeBytes(self, 0, 2, &p);
            if (FCodec_ERROR(wc)) {
                ret = wc; goto exit;
            }
            if (in_dst_chars >= 1) {
                *pdst0++ = sii_reint_cast(sii_wchar, wc);
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
        }
        in_dst_chars--;
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeP_EUCJP(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
{
    sii_int wc, cc;
    sii_wchar *psrc0, *psrc1;
    sii_byte *pdst0;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_chars -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_chars == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        wc = *psrc1++;
        if (wc < 0x80) { /* US-ASCII */
            pdst0 += 1;
            if (wc == 0) {
                psrc0 = psrc1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else {
            cc = FCodec_SJIS_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            if (cc >= 0x100) { /* JIS X 0208, NEC special characters and NEC selection of IBM ext. */
                if (cc < 0xefff) {
                    /* upper limit that can convert into euc from sjis by a calculation */
                    pdst0 += 2;
                } else if (0xfa40 <= cc && cc <= 0xfc4b) {
                    /* range that can convert into 'NEC selection of IBM Ext.' from 'IBM Ext.' */
                    pdst0 += 2;
                } else {
                    FCodec_SetUnmappingSrcForward(self, 1);
                    ret = FCodec_ERR_UNMAPPING; goto exit;
                }
            } else if (0xa1 <= cc && cc <= 0xdf) { /* JIS X 0201 KATAKANA */
                pdst0 += 2;
            } else { /* MS extended single byte */
                pdst0 += 1;
            }
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeR_EUCJP(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
{
    sii_int wc, cc, c0, c1;
    sii_wchar *psrc0, *psrc1;
    sii_byte *pdst0, *pdst1;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = pdst1 = *inout_dst;
    for (;;) {
        in_src_chars -= (psrc1 - psrc0); psrc0 = psrc1;
        in_dst_bytes -= (pdst1 - pdst0); pdst0 = pdst1;
        if (in_src_chars == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        wc = *psrc1++;
        if (wc < 0x80) { /* US-ASCII */
            if (in_dst_bytes >= 1) {
                *pdst1++ = sii_reint_cast(sii_byte, wc);
                if (wc == 0) {
                    psrc0 = psrc1;
                    pdst0 = pdst1;
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
        } else {
            cc = FCodec_SJIS_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            if (cc >= 0x100) { /* JIS X 0208, NEC special characters and NEC selection of IBM ext. */
                if (cc < 0xefff) {
                    /* upper limit that can convert into euc from sjis by a calculation */
                    if (in_dst_bytes >= 2) {
                        c0 = cc >> 8; c1 = cc & 0xff;
                        *pdst1++ = sii_reint_cast(sii_byte, FCodec_SJIS2EUC_1ST(c0, c1));
                        *pdst1++ = sii_reint_cast(sii_byte, FCodec_SJIS2EUC_2ND(c1));
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                } else if (0xfa40 <= cc && cc <= 0xfc4b) {
                    /* range that can convert into 'NEC selection of IBM Ext.(EUC)' from 'IBM Ext.(SJIS)' */
                    if (in_dst_bytes >= 2) {
                        c0 = cc >> 8; c1 = cc & 0xff;
                        c0 = FCodec_SJIS2EUC_1ST(c0, c1); c1 = FCodec_SJIS2EUC_2ND(c1);
                        if (cc <= 0xfa49) {
                            c0 -= 22; c1 -= 14;
                        } else if (cc <= 0xfa57) {
                            c0 -= 22; c1 -= 24;
                        } else {
                            c0 -= 26; c1 -= 28;
                        }
                        if (c1 < 0xa1) {
                            c0 -= 1; c1 += 94;
                        }
                        *pdst1++ = sii_reint_cast(sii_byte, c0);
                        *pdst1++ = sii_reint_cast(sii_byte, c1);
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                } else {
                    FCodec_SetUnmappingSrcForward(self, 1);
                    ret = FCodec_ERR_UNMAPPING; goto exit;
                }
            } else if (0xa1 <= cc && cc <= 0xdf) { /* JIS X 0201 KATAKANA */
                if (in_dst_bytes >= 2) {
                    *pdst1++ = 0x8e;
                    *pdst1++ = sii_reint_cast(sii_byte, cc);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else { /* MS extended single byte */
                *pdst1++ = sii_reint_cast(sii_byte, cc);
            }
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

/*
        ISO 2022-JP (cp50220) codec
*/

/* for CCS(Coded Character Set) of FCodec_SetDecode(Encode)ISO2022G0(1) */
enum {
    FCodec_ISO2022JP_JISX0201_ASCII, /* ESC(B, ESC(J, ESC(H */
    FCodec_ISO2022JP_JISX0201_KANA,  /* ESC(I, SO/SI */
    FCodec_ISO2022JP_JISX0208,       /* ESC$@, ESC$B */

    FCodec_ISO2022JP_CCSs
};

#define FCodec_JIS2SJIS_1ST(j1)     ((((j1) - 1) >> 1) + (((j1) < 0x5f) ? 0x71 : 0xb1))
#define FCodec_JIS2SJIS_2ND(j1, j2) ((j2) + (((j1) & 1) ? (((j2) <= 0x5f) ? 0x1f : 0x20) : 0x7e))
#define FCodec_SJIS2JIS_1ST(s1, s2) (((s1) << 1) - ((s1) <= 0x9f ? 0xe0 : 0x160) - ((s2) < 0x9f ? 1 : 0))
#define FCodec_SJIS2JIS_2ND(s2)     ((s2) - 0x1f - ((s2) >= 0x7f ? 1 : 0) - ((s2) >= 0x9f ? 0x5e : 0))

SII_PRIVATE SII_ROM sii_byte cFCodec_ISO2022JP_Katakana_SJIS2JIS[63*2] = { /* range of SJIS is 0xa1~0xdf */
               0x21,0x23, 0x21,0x56, 0x21,0x57, 0x21,0x22, 0x21,0x26, 0x25,0x72, 0x25,0x21, 0x25,0x23, 0x25,0x25, 0x25,0x27, 0x25,0x29, 0x25,0x63, 0x25,0x65, 0x25,0x67, 0x25,0x43,
    0x21,0x3c, 0x25,0x22, 0x25,0x24, 0x25,0x26, 0x25,0x28, 0x25,0x2a, 0x25,0x2b, 0x25,0x2d, 0x25,0x2f, 0x25,0x31, 0x25,0x33, 0x25,0x35, 0x25,0x37, 0x25,0x39, 0x25,0x3b, 0x25,0x3d,
    0x25,0x3f, 0x25,0x41, 0x25,0x44, 0x25,0x46, 0x25,0x48, 0x25,0x4a, 0x25,0x4b, 0x25,0x4c, 0x25,0x4d, 0x25,0x4e, 0x25,0x4f, 0x25,0x52, 0x25,0x55, 0x25,0x58, 0x25,0x5b, 0x25,0x5e,
    0x25,0x5f, 0x25,0x60, 0x25,0x61, 0x25,0x62, 0x25,0x64, 0x25,0x66, 0x25,0x68, 0x25,0x69, 0x25,0x6a, 0x25,0x6b, 0x25,0x6c, 0x25,0x6d, 0x25,0x6f, 0x25,0x73, 0x21,0x2b, 0x21,0x2c
};
SII_PRIVATE SII_ROM sii_byte cFCodec_ISO2022JP_VoicedKatakana_SJIS2JIS[63*2] = { /* range of SJIS is 0xa1~0xdf */
               0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00,
    0x00,0x00, 0x00,0x00, 0x00,0x00, 0x25,0x74, 0x00,0x00, 0x00,0x00, 0x25,0x2c, 0x25,0x2e, 0x25,0x30, 0x25,0x32, 0x25,0x34, 0x25,0x36, 0x25,0x38, 0x25,0x3a, 0x25,0x3c, 0x25,0x3e,
    0x25,0x40, 0x25,0x42, 0x25,0x45, 0x25,0x47, 0x25,0x49, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x25,0x50, 0x25,0x53, 0x25,0x56, 0x25,0x59, 0x25,0x5c, 0x00,0x00,
    0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00
};
SII_PRIVATE SII_ROM sii_byte cFCodec_ISO2022JP_SemiVoicedKatakana_SJIS2JIS[63*2] = { /* range of SJIS is 0xa1~0xdf */
               0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00,
    0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00,
    0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x25,0x51, 0x25,0x54, 0x25,0x57, 0x25,0x5a, 0x25,0x5d, 0x00,0x00,
    0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00
};

static void
FCodec_ISO2022JP_CheckDecodeInvokedInit(FCodec *self)
{
    if (FCodec_DecodeISO2022GL(self) == FCodec_ISO2022_INVOKED_NONE) {
        FCodec_SetDecodeISO2022G0(self, FCodec_ISO2022JP_JISX0201_ASCII);
        FCodec_SetDecodeISO2022G1(self, FCodec_ISO2022JP_JISX0201_KANA);
        FCodec_SetDecodeISO2022GL(self, FCodec_ISO2022_INVOKED_G0);
        FCodec_SetDecodeISO2022GR(self, FCodec_ISO2022_INVOKED_G1);
    }
}

static void
FCodec_ISO2022JP_CheckEncodeInvokedInit(FCodec *self)
{
    if (FCodec_EncodeISO2022GL(self) == FCodec_ISO2022_INVOKED_NONE) {
        FCodec_SetEncodeISO2022G0(self, FCodec_ISO2022JP_JISX0201_ASCII);
        FCodec_SetEncodeISO2022G1(self, FCodec_ISO2022JP_JISX0201_KANA);
        FCodec_SetEncodeISO2022GL(self, FCodec_ISO2022_INVOKED_G0);
        FCodec_SetEncodeISO2022GR(self, FCodec_ISO2022_INVOKED_G1);
    }
}

static sii_int
FCodec_ISO2022JP_CheckDecodeDesignateAndInvoke(FCodec *self, sii_byte *in_s, sii_int in_src_bytes)
{
    sii_int c;

    SII_ASSERT(in_src_bytes > 0);
    c = *in_s;
    if (c == 0x1b) { /* ESC */
        if (in_src_bytes >= 3) {
            c = *(in_s + 1);
            if (c == '(') { /* ESC( */
                c = *(in_s + 2);
                if (c == 'B' || c == 'H' || c == 'J') {
                    FCodec_SetDecodeISO2022G0(self, FCodec_ISO2022JP_JISX0201_ASCII);
                    FCodec_SetDecodeISO2022GL(self, FCodec_ISO2022_INVOKED_G0);
                    return 3;
                } else if (c == 'I') {
                    FCodec_SetDecodeISO2022G1(self, FCodec_ISO2022JP_JISX0201_KANA);
                    FCodec_SetDecodeISO2022GL(self, FCodec_ISO2022_INVOKED_G1);
                    return 3;
                }
            } else if (c == '$') { /* ESC$ */
                c = *(in_s + 2);
                if (c == 'B' || c == '@') {
                    FCodec_SetDecodeISO2022G0(self, FCodec_ISO2022JP_JISX0208);
                    FCodec_SetDecodeISO2022GL(self, FCodec_ISO2022_INVOKED_G0);
                    return 3;
                }
            } else {
                return FCodec_ERR_ILLEGAL_SEQ;
            }
        } else {
            return FCodec_ERR_FEW_SRC;
        }
    } else if (c == 0x0e) { /* SO (Shift Out) or LS1 (Locking Shift 1) */
        FCodec_SetDecodeISO2022GL(self, FCodec_ISO2022_INVOKED_G1);
        return 1;
    } else if (c == 0x0f) { /* SI (Shift In) or LS0 (Locking Shift 0) */
        FCodec_SetDecodeISO2022GL(self, FCodec_ISO2022_INVOKED_G0);
        return 1;
    }
    return 0;
}

sii_int
FCodec_DecodeP_ISO2022JP(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
{
    sii_int c0, c1, wc, n;
    sii_byte *psrc0, *psrc1, *p, c;
    sii_wchar *pdst0;
    sii_int ret;

    FCodec_ISO2022JP_CheckDecodeInvokedInit(self);
    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        n = FCodec_ISO2022JP_CheckDecodeDesignateAndInvoke(self, psrc1, in_src_bytes);
        if (FCodec_ERROR(n)) {
            ret = n; goto exit;
        } else if (n > 0) {
            psrc1 += n; continue;
        }
        c0 = *psrc1++;
        /* below logic is for compatibility to cp50220 */
        if (FCodec_DecodeISO2022GL(self) == FCodec_ISO2022_INVOKED_G0) {
            if (FCodec_DecodeISO2022G0(self) == FCodec_ISO2022JP_JISX0201_ASCII) {
                if (c0 < 0x80) {
                    if (c0 == 0) {
                        psrc0 = psrc1;
                        pdst0 += 1;
                        ret = FCodec_RET_FOUND_ZERO; goto exit;
                    }
                } else {
                    c = sii_reint_cast(sii_byte, c0); p = &c;
                    wc = FCodec_SJIS_DecodeBytes(self, 0, 2, &p);
                    if (FCodec_ERROR(wc)) {
                        ret = wc; goto exit;
                    }
                }
            } else {
                SII_ASSERT(FCodec_DecodeISO2022G0(self) == FCodec_ISO2022JP_JISX0208);
                if (in_src_bytes >= 2) {
                    c1 = *psrc1++;
                    if (0x21 <= c0 && c0 <= 0x92 && 0x21 <= c1 && c1 <= 0x7e) {
                        /* 'c0 <= 0x92' is for compatibility to cp50220 */
                        c1 = FCodec_JIS2SJIS_2ND(c0, c1);
                        c0 = FCodec_JIS2SJIS_1ST(c0);
                        c = sii_reint_cast(sii_byte, c1); p = &c;
                        wc = FCodec_SJIS_DecodeBytes(self, c0, 2, &p);
                        if (FCodec_ERROR(wc)) {
                            ret = wc; goto exit;
                        }
                    } else {
                        FCodec_SetUnmappingSrcForward(self, 2);
                        ret = FCodec_ERR_UNMAPPING; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            }
        } else {
            SII_ASSERT(FCodec_DecodeISO2022GL(self) == FCodec_ISO2022_INVOKED_G1);
            SII_ASSERT(FCodec_DecodeISO2022G1(self) == FCodec_ISO2022JP_JISX0201_KANA);
            c = sii_reint_cast(sii_byte, c0 | 0x80); p = &c;
            wc = FCodec_SJIS_DecodeBytes(self, 0, 2, &p);
            if (FCodec_ERROR(wc)) {
                ret = wc; goto exit;
            }
        }
        pdst0 += 1;
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_DecodeR_ISO2022JP(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
{
    sii_int c0, c1, wc, n;
    sii_byte *psrc0, *psrc1, *p, c;
    sii_wchar *pdst0;
    sii_int ret;

    FCodec_ISO2022JP_CheckDecodeInvokedInit(self);
    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        n = FCodec_ISO2022JP_CheckDecodeDesignateAndInvoke(self, psrc1, in_src_bytes);
        if (FCodec_ERROR(n)) {
            ret = n; goto exit;
        } else if (n > 0) {
            psrc1 += n; continue;
        }
        c0 = *psrc1++;
        /* below logic is for compatibility to cp50220 */
        if (FCodec_DecodeISO2022GL(self) == FCodec_ISO2022_INVOKED_G0) {
            if (FCodec_DecodeISO2022G0(self) == FCodec_ISO2022JP_JISX0201_ASCII) {
                if (c0 < 0x80) {
                    if (in_dst_chars >= 1) {
                        *pdst0++ = sii_reint_cast(sii_wchar, c0);
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                    if (c0 == 0) {
                        psrc0 = psrc1;
                        ret = FCodec_RET_FOUND_ZERO; goto exit;
                    }
                } else {
                    c = sii_reint_cast(sii_byte, c0); p = &c;
                    wc = FCodec_SJIS_DecodeBytes(self, 0, 2, &p);
                    if (FCodec_ERROR(wc)) {
                        ret = wc; goto exit;
                    }
                    if (in_dst_chars >= 1) {
                        *pdst0++ = sii_reint_cast(sii_wchar, wc);
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                }
            } else {
                SII_ASSERT(FCodec_DecodeISO2022G0(self) == FCodec_ISO2022JP_JISX0208);
                if (in_src_bytes >= 2) {
                    c1 = *psrc1++;
                    if (0x21 <= c0 && c0 <= 0x92 && 0x21 <= c1 && c1 <= 0x7e) {
                        /* 'c0 <= 0x92' is for compatibility to cp50220 */
                        c1 = FCodec_JIS2SJIS_2ND(c0, c1);
                        c0 = FCodec_JIS2SJIS_1ST(c0);
                        c = sii_reint_cast(sii_byte, c1); p = &c;
                        wc = FCodec_SJIS_DecodeBytes(self, c0, 2, &p);
                        if (FCodec_ERROR(wc)) {
                            ret = wc; goto exit;
                        }
                        if (in_dst_chars >= 1) {
                            *pdst0++ = sii_reint_cast(sii_wchar, wc);
                        } else {
                            ret = FCodec_ERR_FEW_DST; goto exit;
                        }
                    } else {
                        FCodec_SetUnmappingSrcForward(self, 2);
                        ret = FCodec_ERR_UNMAPPING; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            }
        } else {
            SII_ASSERT(FCodec_DecodeISO2022GL(self) == FCodec_ISO2022_INVOKED_G1);
            SII_ASSERT(FCodec_DecodeISO2022G1(self) == FCodec_ISO2022JP_JISX0201_KANA);
            c = sii_reint_cast(sii_byte, c0 | 0x80); p = &c;
            wc = FCodec_SJIS_DecodeBytes(self, 0, 2, &p);
            if (FCodec_ERROR(wc)) {
                ret = wc; goto exit;
            }
            if (in_dst_chars >= 1) {
                *pdst0++ = sii_reint_cast(sii_wchar, wc);
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
        }
        in_dst_chars--;
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeP_ISO2022JP(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
{
    sii_int wc, cc;
    sii_wchar *psrc0, *psrc1;
    sii_byte *pdst0;
    sii_int ret;

    FCodec_ISO2022JP_CheckEncodeInvokedInit(self);
    SII_ASSERT(FCodec_EncodeISO2022GL(self) == FCodec_ISO2022_INVOKED_G0);
    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_chars -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_chars == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        wc = *psrc1++;
        if (wc < 0x80) {
            if (wc == 0x0e || wc == 0x0f) { /* SO (Shift Out) or SI (Shift In) */
                FCodec_SetUnmappingSrcForward(self, 1);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            }
            if (FCodec_EncodeISO2022G0(self) != FCodec_ISO2022JP_JISX0201_ASCII) {
                SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_ISO2022JP_JISX0208);
                FCodec_SetEncodeISO2022G0(self, FCodec_ISO2022JP_JISX0201_ASCII);
                pdst0 += 3; /* ESC(B */
            }
            pdst0 += 1;
            if (wc == 0) {
                psrc0 = psrc1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else {
            cc = FCodec_SJIS_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            if (cc >= 0x100) {
                if (FCodec_EncodeISO2022G0(self) != FCodec_ISO2022JP_JISX0208) {
                    SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_ISO2022JP_JISX0201_ASCII);
                    FCodec_SetEncodeISO2022G0(self, FCodec_ISO2022JP_JISX0208);
                    pdst0 += 3; /* ESC$B */
                }
                pdst0 += 2;
            } else if (0xa1 <= cc && cc <= 0xdf) {
                /* convert into FULLWIDTH KATAKANA (JIS) from HALFWIDTH KATAKANA (SJIS) with composition */
                /* for compatibility to cp50220 (not cp50221 or cp50222) */
                if (in_src_chars >= 2) {
                    cc = (cc - 0xa1) * 2;
                    wc = *psrc1;
                    if (wc == 0xff9e) { /* U+FF9E : KATAKANA VOICED SOUND MARK */
                        if (cFCodec_ISO2022JP_VoicedKatakana_SJIS2JIS[cc]) {
                            psrc1 += 1;
                        }
                    } else if (wc == 0xff9f) { /* U+FF9F : KATAKANA SEMI-VOICED SOUND MARK */
                        if (cFCodec_ISO2022JP_SemiVoicedKatakana_SJIS2JIS[cc]) {
                            psrc1 += 1;
                        }
                    }
                }
                if (FCodec_EncodeISO2022G0(self) != FCodec_ISO2022JP_JISX0208) {
                    SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_ISO2022JP_JISX0201_ASCII);
                    FCodec_SetEncodeISO2022G0(self, FCodec_ISO2022JP_JISX0208);
                    pdst0 += 3; /* ESC$B */
                }
                pdst0 += 2;
            } else {
                pdst0 += 1;
            }
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeR_ISO2022JP(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
{
    sii_int wc, cc, c0, c1, c;
    sii_wchar *psrc0, *psrc1;
    sii_byte *pdst0, *pdst1;
    sii_int ret;

    FCodec_ISO2022JP_CheckEncodeInvokedInit(self);
    SII_ASSERT(FCodec_EncodeISO2022GL(self) == FCodec_ISO2022_INVOKED_G0);
    psrc0 = psrc1 = *inout_src;
    pdst0 = pdst1 = *inout_dst;
    for (;;) {
        in_src_chars -= (psrc1 - psrc0); psrc0 = psrc1;
        in_dst_bytes -= (pdst1 - pdst0); pdst0 = pdst1;
        if (in_src_chars == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        wc = *psrc1++;
        if (wc < 0x80) {
            if (wc == 0x0e || wc == 0x0f) { /* SO (Shift Out) or SI (Shift In) */
                FCodec_SetUnmappingSrcForward(self, 1);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            }
            if (FCodec_EncodeISO2022G0(self) != FCodec_ISO2022JP_JISX0201_ASCII) {
                SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_ISO2022JP_JISX0208);
                if (in_dst_bytes >= 4) {
                    FCodec_SetEncodeISO2022G0(self, FCodec_ISO2022JP_JISX0201_ASCII);
                    *pdst1++ = '\x1b'; /* ESC(B */
                    *pdst1++ = '(';
                    *pdst1++ = 'B';
                    *pdst1++ = sii_reint_cast(sii_byte, wc);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else {
                if (in_dst_bytes >= 1) {
                    *pdst1++ = sii_reint_cast(sii_byte, wc);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            }
            if (wc == 0) {
                psrc0 = psrc1;
                pdst0 = pdst1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else {
            cc = FCodec_SJIS_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            if (cc >= 0x100) {
                c0 = cc >> 8; c1 = cc & 0xff;
                c0 = FCodec_SJIS2JIS_1ST(c0, c1);
                c1 = FCodec_SJIS2JIS_2ND(c1);
                if (0xfa40 <= cc && cc <= 0xfc4b) {
                    /* range that can convert into 'NEC selection of IBM Ext.(JIS)' from 'IBM Ext.(SJIS)' */
                    if (cc <= 0xfa49) {
                        c0 -= 22; c1 -= 14;
                    } else if (cc <= 0xfa57) {
                        c0 -= 22; c1 -= 24;
                    } else {
                        c0 -= 26; c1 -= 28;
                    }
                    if (c1 < 0x21) {
                        c0 -= 1; c1 += 94;
                    }
                }
                if (FCodec_EncodeISO2022G0(self) != FCodec_ISO2022JP_JISX0208) {
                    SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_ISO2022JP_JISX0201_ASCII);
                    if (in_dst_bytes >= 5) {
                        FCodec_SetEncodeISO2022G0(self, FCodec_ISO2022JP_JISX0208);
                        *pdst1++ = '\x1b'; /* ESC$B */
                        *pdst1++ = '$';
                        *pdst1++ = 'B';
                        *pdst1++ = sii_reint_cast(sii_byte, c0);
                        *pdst1++ = sii_reint_cast(sii_byte, c1);
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                } else {
                    if (in_dst_bytes >= 2) {
                        *pdst1++ = sii_reint_cast(sii_byte, c0);
                        *pdst1++ = sii_reint_cast(sii_byte, c1);
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                }
            } else if (0xa1 <= cc && cc <= 0xdf) {
                /* convert into FULLWIDTH KATAKANA (JIS) from HALFWIDTH KATAKANA (SJIS) with composition */
                /* for compatibility to cp50220 (not cp50221 or cp50222) */
                cc = (cc - 0xa1) * 2;
                c0 = cFCodec_ISO2022JP_Katakana_SJIS2JIS[cc + 0];
                c1 = cFCodec_ISO2022JP_Katakana_SJIS2JIS[cc + 1];
                if (in_src_chars >= 2) {
                    wc = *psrc1;
                    if (wc == 0xff9e) { /* U+FF9E : HALFWIDTH KATAKANA VOICED SOUND MARK */
                        c = cFCodec_ISO2022JP_VoicedKatakana_SJIS2JIS[cc + 0];
                        if (c != 0){
                            psrc1 += 1;
                            c0 = c;
                            c1 = cFCodec_ISO2022JP_VoicedKatakana_SJIS2JIS[cc + 1];
                        }
                    } else if (wc == 0xff9f) { /* U+FF9F : HALFWIDTH KATAKANA SEMI-VOICED SOUND MARK */
                        c = cFCodec_ISO2022JP_SemiVoicedKatakana_SJIS2JIS[cc + 0];
                        if (c != 0) {
                            psrc1 += 1;
                            c0 = c;
                            c1 = cFCodec_ISO2022JP_SemiVoicedKatakana_SJIS2JIS[cc + 1];
                        }
                    }
                }
                if (FCodec_EncodeISO2022G0(self) != FCodec_ISO2022JP_JISX0208) {
                    SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_ISO2022JP_JISX0201_ASCII);
                    if (in_dst_bytes >= 5) {
                        FCodec_SetEncodeISO2022G0(self, FCodec_ISO2022JP_JISX0208);
                        *pdst1++ = '\x1b'; /* ESC$B */
                        *pdst1++ = '$';
                        *pdst1++ = 'B';
                        *pdst1++ = sii_reint_cast(sii_byte, c0);
                        *pdst1++ = sii_reint_cast(sii_byte, c1);
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                } else {
                    if (in_dst_bytes >= 2) {
                        *pdst1++ = sii_reint_cast(sii_byte, c0);
                        *pdst1++ = sii_reint_cast(sii_byte, c1);
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                }
            } else {
                if (in_dst_bytes >= 1) {
                    *pdst1++ = sii_reint_cast(sii_byte, cc);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            }
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}
