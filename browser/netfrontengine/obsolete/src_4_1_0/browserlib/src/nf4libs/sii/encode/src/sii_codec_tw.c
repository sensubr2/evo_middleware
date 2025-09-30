/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/encode.h>

#define FCodec_BIG5HKSCS_USE_HASH_SEARCH

#include "sii_codec_tw.tbl" /* can make automatically by sii_codec_tw.py */

static sii_int
FCodec_BIG5_DecodeBytes(FCodec *self, sii_int in_c0, sii_int in_src_bytes, sii_byte **inout_src)
{
    /* in_src_bytes includes in_c0, inout_src is next pointer of in_c0. */

    sii_int c1, wc, low_min, low_max;
    sii_int c0_off, wc_off;
    SII_ROM FCodec_TW_TableMap *map;
    SII_ROM sii_wchar *lookup;

    map = &cFCodec_BIG5_TableMap[in_c0];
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
        map = &cFCodec_BIG5_TableMap[0];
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
    if (!(0x81 <= in_c0 && in_c0 <= 0xfe)) {
        FCodec_SetUnmappingSrcForward(self, 1);
        return FCodec_ERR_UNMAPPING;
    } else {
        if (in_src_bytes >= 2) {
            c1 = **inout_src;
            if ((0x40 <= c1 && c1 <= 0x7e) || (0xa1 <= c1 && c1 <= 0xfe)) {
                if (0xfa <= in_c0 && in_c0 <= 0xfe) {
                    c0_off = 0xfa; wc_off = 0xe000;
                } else if (0x8e <= in_c0  && in_c0 <= 0xa0) {
                    c0_off = 0x8e; wc_off = 0xe311;
                } else if (0x81 <= in_c0  && in_c0 <= 0x8d) {
                    c0_off = 0x81; wc_off = 0xeeb8;
                } else if (0xc6 == in_c0 && 0xa1 <= c1 && c1 <= 0xfe) {
                    c0_off = 0xc6; wc_off = 0xf6b1 - 0x3f;
                } else if (0xc7 <= in_c0  && in_c0 <= 0xc8) {
                    c0_off = 0xc7; wc_off = 0xf70f;
                } else {
                    FCodec_SetUnmappingSrcForward(self, 2);
                    return FCodec_ERR_UNMAPPING;
                }
                /* mapping between PUA (above conditions are for compatibility to cp950) */
                wc = (in_c0 - c0_off) * 157 + c1 - (c1 > 0x7e ? 0x62 : 0x40) + wc_off;
                *inout_src += 1;
                return wc;
            } else {
                return FCodec_ERR_ILLEGAL_SEQ;
            }
        } else {
            return FCodec_ERR_FEW_SRC;
        }
    }
}

static sii_int
FCodec_BIG5_EncodeChar(FCodec *self, sii_int in_wc, sii_int in_src_chars, sii_wchar **inout_src)
{
    /* in_src_chars includes in_wc, inout_src is next pointer of in_wc. */

    sii_int cc, c0, c1, low_min, low_max;
    sii_int c0_off, wc_off;
    SII_ROM FCodec_TW_TableMap *map;
    SII_ROM sii_half *lookup;

    c0 = in_wc >> 8;
    map = &cFCodec_BIG5_TableMap[c0];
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
    if (0xe000 <= in_wc && in_wc <= 0xf848) {
        /* mapping between PUA (below conditions are for compatibility to cp950) */
        if (in_wc <= 0xe310) {
            c0_off = 0xfa; wc_off = 0xe000;
        } else if (0xe311 <= in_wc && in_wc <= 0xeeb7) {
            c0_off = 0x8e; wc_off = 0xe311;
        } else if (0xeeb8 <= in_wc && in_wc <= 0xf6b0) {
            c0_off = 0x81; wc_off = 0xeeb8;
        } else if (0xf6b1 <= in_wc && in_wc <= 0xf70e) {
            c0_off = 0xc6; wc_off = 0xf6b1 - 0x3f;
        } else {
            c0_off = 0xc7; wc_off = 0xf70f;
        }
        in_wc -= wc_off;
        c0 = in_wc / 157 + c0_off;
        c1 = in_wc % 157;
        return (c0 << 8) + c1 + (c1 > 0x3e ? 0x62 : 0x40);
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
        Big5 (cp950) codec
*/

sii_int
FCodec_DecodeP_BIG5(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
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
            wc = FCodec_BIG5_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_DecodeR_BIG5(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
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
            wc = FCodec_BIG5_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_EncodeP_BIG5(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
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
            cc = FCodec_BIG5_EncodeChar(self, wc, in_src_chars, &psrc1);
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
FCodec_EncodeR_BIG5(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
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
            cc = FCodec_BIG5_EncodeChar(self, wc, in_src_chars, &psrc1);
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
        BIG5-HKSCS (cp950-hkscs) codec
*/

static sii_int
FCodec_BIG5HKSCS_DecodeBytes(FCodec *self, sii_int in_c0, sii_int in_src_bytes, sii_byte **inout_src)
{
    /* in_src_bytes includes in_c0, inout_src is next pointer of in_c0. */

    sii_byte *psrc;
    sii_int cc, c1, i;

    psrc = *inout_src;
    if (0x81 <= in_c0 && in_c0 <= 0xfe) {
        if (in_src_bytes >= 2) {
            c1 = *psrc++;
            cc = (in_c0 << 8) + c1;
#ifdef FCodec_BIG5HKSCS_USE_HASH_SEARCH
            i = FCodec_TW_DecodeHashSearch(cc, cFCodec_HKSCS_DecodeDiffHash, FCodec_HKSCS_DECODE_DIFF_HASH_MASK);
#else
            i = FCodec_TW_DecodeBinarySearch(cc, cFCodec_HKSCS_DecodeDiffKey, SII_ARRAYSIZE(cFCodec_HKSCS_DecodeDiffKey));
#endif
            if (i >= 0) {
                *inout_src += 1;
                return cFCodec_HKSCS_DecodeDiffData[i];
            }
            return FCodec_BIG5_DecodeBytes(self, in_c0, in_src_bytes, inout_src);
        }
        return FCodec_ERR_FEW_SRC;
    }
    return FCodec_BIG5_DecodeBytes(self, in_c0, in_src_bytes, inout_src);
}

static sii_int
FCodec_BIG5HKSCS_EncodeChar(FCodec *self, sii_int in_wc, sii_int in_src_chars, sii_wchar **inout_src)
{
    /* in_src_chars includes in_wc, inout_src is next pointer of in_wc. */

    sii_int cc, i;

#ifdef FCodec_BIG5HKSCS_USE_HASH_SEARCH
    i = FCodec_TW_EncodeHashSearch(in_wc, cFCodec_HKSCS_EncodeDiffHash, FCodec_HKSCS_ENCODE_DIFF_HASH_MASK);
#else
    i = FCodec_TW_EncodeBinarySearch(in_wc, cFCodec_HKSCS_EncodeDiffKey, SII_ARRAYSIZE(cFCodec_HKSCS_EncodeDiffKey));
#endif
    if (i >= 0) {
         return cFCodec_HKSCS_EncodeDiffData[i];
    }
    cc = FCodec_BIG5_EncodeChar(self, in_wc, in_src_chars, inout_src);

    /*  omit encode fallback (Ugh!: Is it necessary ?) */
#ifdef FCodec_BIG5HKSCS_USE_HASH_SEARCH
    i = FCodec_TW_DecodeHashSearch(cc, cFCodec_HKSCS_DecodeDiffHash, FCodec_HKSCS_DECODE_DIFF_HASH_MASK);
#else
    i = FCodec_TW_DecodeBinarySearch(cc, cFCodec_HKSCS_DecodeDiffKey, SII_ARRAYSIZE(cFCodec_HKSCS_DecodeDiffKey));
#endif
    if (i >= 0 && in_wc != cFCodec_HKSCS_DecodeDiffData[i]) {
        FCodec_SetUnmappingSrcForward(self, 1);
        return FCodec_ERR_UNMAPPING;
    }

    return cc;
}

sii_int
FCodec_DecodeP_BIG5HKSCS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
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
            wc = FCodec_BIG5HKSCS_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_DecodeR_BIG5HKSCS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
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
            wc = FCodec_BIG5HKSCS_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_EncodeP_BIG5HKSCS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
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
            cc = FCodec_BIG5HKSCS_EncodeChar(self, wc, in_src_chars, &psrc1);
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
FCodec_EncodeR_BIG5HKSCS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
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
            cc = FCodec_BIG5HKSCS_EncodeChar(self, wc, in_src_chars, &psrc1);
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
