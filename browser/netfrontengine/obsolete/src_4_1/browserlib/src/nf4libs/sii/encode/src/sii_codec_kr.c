/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/encode.h>

#include "sii_codec_kr.tbl" /* can make automatically by sii_codec_kr.py */

static sii_int
FCodec_UHC_DecodeBytes(FCodec *self, sii_int in_c0, sii_int in_src_bytes, sii_byte **inout_src)
{
    /* in_src_bytes includes in_c0, inout_src is next pointer of in_c0. */

    sii_int c1, wc, low_min, low_max;
    SII_ROM FCodec_KR_TableMap *map;
    SII_ROM sii_wchar *lookup;

    map = &cFCodec_UHC_TableMap[in_c0];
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
        map = &cFCodec_UHC_TableMap[0];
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
            if ((0x41 <= c1 && c1 <= 0x5a) || (0x61 <= c1 && c1 <= 0x7a) || (0x81 <= c1 && c1 <= 0xfe)) {
                if (in_c0 == 0xc9 && 0xa1 <= c1) {
                    wc = 0xe000 - 0xa1;
                } else if (in_c0 == 0xfe &&  0xa1 <= c1) {
                    wc = 0xe05e - 0xa1;
                } else {
                    FCodec_SetUnmappingSrcForward(self, 2);
                    return FCodec_ERR_UNMAPPING;
                }
                /* mapping between PUA (above conditions are for compatibility to cp949) */
                *inout_src += 1;
                return wc + c1;
            } else {
                return FCodec_ERR_ILLEGAL_SEQ;
            }
        } else {
            return FCodec_ERR_FEW_SRC;
        }
    }
}

static sii_int
FCodec_UHC_EncodeChar(FCodec *self, sii_int in_wc, sii_int in_src_chars, sii_wchar **inout_src)
{
    /* in_src_chars includes in_wc, inout_src is next pointer of in_wc. */

    sii_int cc, c0, c1, low_min, low_max;
    SII_ROM FCodec_KR_TableMap *map;
    SII_ROM sii_half *lookup;

    c0 = in_wc >> 8;
    map = &cFCodec_UHC_TableMap[c0];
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
    if (0xe000 <= in_wc && in_wc <= 0xe0bb) {
        /* mapping between PUA (below conditions are for compatibility to cp949) */
        if (in_wc <= 0xe05d) {
            return in_wc - 0xe000 + 0xc9a1;
        } else {
            return in_wc - 0xe05e + 0xfea1;
        }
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
        UHC (cp949) codec
*/

sii_int
FCodec_DecodeP_UHC(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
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
            wc = FCodec_UHC_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_DecodeR_UHC(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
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
            wc = FCodec_UHC_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_EncodeP_UHC(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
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
            cc = FCodec_UHC_EncodeChar(self, wc, in_src_chars, &psrc1);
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
FCodec_EncodeR_UHC(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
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
            cc = FCodec_UHC_EncodeChar(self, wc, in_src_chars, &psrc1);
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
        EUC-KR (cp51949) codec
*/

static sii_int
FCodec_EUCKR_DecodeBytes(FCodec *self, sii_int in_c0, sii_int in_src_bytes, sii_byte **inout_src)
{
    /* in_src_bytes includes in_c0, inout_src is next pointer of in_c0. */

    sii_int c1;
    sii_byte *p, c;

    SII_ASSERT(in_c0 > 0x7f);
    if (0xa1 <= in_c0 && in_c0 <= 0xfe) {
        if (in_src_bytes >= 2) {
            c1 = **inout_src;
            if (0xa1 <= c1 && c1 <= 0xfe) {
                return FCodec_UHC_DecodeBytes(self, in_c0, in_src_bytes, inout_src);
            } else {
                return FCodec_ERR_ILLEGAL_SEQ;
            }
        } else {
            return FCodec_ERR_FEW_SRC;
        }
    } else {
        c = sii_reint_cast(sii_byte, in_c0); p = &c;
        return FCodec_UHC_DecodeBytes(self, 0, 2, &p);
    }
}

static sii_int
FCodec_EUCKR_EncodeChar(FCodec *self, sii_int in_wc, sii_int in_src_chars, sii_wchar **inout_src)
{
    /* in_src_chars includes in_wc, inout_src is next pointer of in_wc. */

    sii_int cc, c0, c1;

    SII_ASSERT(in_wc > 0x7f);
    cc = FCodec_UHC_EncodeChar(self, in_wc, in_src_chars, inout_src);
    if (FCodec_ERROR(cc)) {
        return cc;
    } else if (cc < 0x100) {
        return cc;
    }
    c0 = cc >> 8; c1 = cc & 0xff;
    if (0xa1 <= c0 && c0 <= 0xfe && 0xa1 <= c1 && c1 <= 0xfe) {
        return cc;
    }
    FCodec_SetUnmappingSrcForward(self, 1);
    return FCodec_ERR_UNMAPPING;
}

sii_int
FCodec_DecodeP_EUCKR(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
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
            wc = FCodec_EUCKR_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_DecodeR_EUCKR(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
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
            wc = FCodec_EUCKR_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_EncodeP_EUCKR(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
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
            cc = FCodec_EUCKR_EncodeChar(self, wc, in_src_chars, &psrc1);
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
FCodec_EncodeR_EUCKR(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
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
            cc = FCodec_EUCKR_EncodeChar(self, wc, in_src_chars, &psrc1);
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
