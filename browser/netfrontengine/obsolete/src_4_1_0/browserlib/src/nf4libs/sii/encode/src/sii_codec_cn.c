/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/encode.h>

#include "sii_codec_cn.tbl" /* can make automatically by sii_codec_cn.py */

static sii_int
FCodec_GBK_DecodeBytes(FCodec *self, sii_int in_c0, sii_int in_src_bytes, sii_byte **inout_src)
{
    /* in_src_bytes includes in_c0, inout_src is next pointer of in_c0. */

    sii_int c1, wc, low_min, low_max;
    SII_ROM FCodec_CN_TableMap *map;
    SII_ROM sii_wchar *lookup;

    map = &cFCodec_GBK_TableMap[in_c0];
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
        map = &cFCodec_GBK_TableMap[0];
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
            /* Is it computable mapping between PUA ? */
            if (0xa1 <= c1 && c1 <= 0xfe) {
                if (0xaa <= in_c0 && in_c0 <= 0xaf) {
                    wc = in_c0 * 94 + c1 + 0xa0f3;
                    /*wc = (in_c0 - 0xaa) * 94 + (c1 - 0xa1) + 0xe000;*/
                    *inout_src += 1;
                    return wc;
                } else if (0xf8 <= in_c0 && in_c0 <= 0xfe) {
                    wc = in_c0 * 94 + c1 + 0x8683;
                    /*wc = (in_c0 - 0xf8) * 94 + (c1 - 0xa1) + 0xe234;*/
                    *inout_src += 1;
                    return wc;
                }
            } else if (0x40 <= c1 && c1 <= 0xa0 && c1 != 0x7f) {
                if (0xa1 <= in_c0 && in_c0 <= 0xa7) {
                    wc = in_c0 * 96 + c1 + ((c1 > 0x7f) ? 0xa825 : 0xa826);
                    /*wc = (in_c0 - 0xa1) * 96 + (c1 - 0x40) + 0xe4c6; if (c1 > 0x7e) wc -= 1;*/
                    *inout_src += 1;
                    return wc;
                }
            }
            if (0x40 <= c1 && c1 <= 0xfe) {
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
FCodec_GBK_EncodeChar(FCodec *self, sii_int in_wc, sii_int in_src_chars, sii_wchar **inout_src)
{
    /* in_src_chars includes in_wc, inout_src is next pointer of in_wc. */

    sii_int cc, c0, c1, low_min, low_max;
    SII_ROM FCodec_CN_TableMap *map;
    SII_ROM sii_half *lookup;

    c0 = in_wc >> 8;
    map = &cFCodec_GBK_TableMap[c0];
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
    if (0xe000 <= in_wc && in_wc <= 0xe765) {
        /* computable mapping between PUA */
        if (in_wc < 0xe234) {
            cc = in_wc - 0xe000; c0 = cc / 94; c1 = cc % 94;
            cc = (c0 << 8) + c1 + 0xaaa1;
            /*cc = ((c0 + 0xaa) << 8) + c1 + 0xa1;*/
            return cc;
        } else if (in_wc < 0xe4c6) {
            cc = in_wc - 0xe234; c0 = cc / 94; c1 = cc % 94;
            cc = (c0 << 8) + c1 + 0xf8a1;
            /*cc = ((c0 + 0xf8) << 8) + c1 + 0xa1;*/
            return cc;
        } else {
            cc = in_wc - 0xe4c6; c0 = cc / 96; c1 = cc % 96;
            cc = (c0 << 8) + c1 + ((c1 > 0x3e) ? 0xa141 : 0xa140);
            /*cc = ((c0 + 0xa1) << 8) + c1 + 0x40; if (c1 + 0x40 > 0x7e) cc++;*/
            return cc;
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
        GBK (cp936) codec
*/

sii_int
FCodec_DecodeP_GBK(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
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
            wc = FCodec_GBK_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_DecodeR_GBK(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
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
            wc = FCodec_GBK_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_EncodeP_GBK(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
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
            cc = FCodec_GBK_EncodeChar(self, wc, in_src_chars, &psrc1);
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
FCodec_EncodeR_GBK(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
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
            cc = FCodec_GBK_EncodeChar(self, wc, in_src_chars, &psrc1);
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
        GB18030 (cp54936) codec
*/

static sii_int
FCodec_GB18030_DecodeBytes(FCodec *self, sii_int in_c0, sii_int in_src_bytes, sii_byte **inout_src)
{
    /* in_src_bytes includes in_c0, inout_src is next pointer of in_c0. */

    sii_byte *psrc;
    sii_int cc, c1, c2, c3, i;

    psrc = *inout_src;
    if (0x81 <= in_c0 && in_c0 <= 0xfe) {
        if (in_src_bytes >= 2) {
            c1 = *psrc++;
            if (0x30 <= c1 && c1 <= 0x39) {
                if (in_src_bytes >= 4) {
                    c2 = *psrc++; c3 = *psrc++;
                    if (0x81 <= c2 && c2 <= 0xfe && 0x30 <= c3 && c3 <= 0x39) {
                        /* linearize 4byte code */
                        cc = ((in_c0 - 0x81) * 10 + (c1 - 0x30)) * 1260 + (c2 - 0x81) * 10 + (c3 - 0x30);
                        if (cc <= 0x99fb) {
                            /* BMP (U+FFFF:\x84\x31\xA4\x39) */
                            i = FCodec_CN_DecodeBinarySearch(cc, cFCodec_GB18030_DecodeDiff4Range,
                                    SII_ARRAYSIZE(cFCodec_GB18030_DecodeDiff4Range));
                            if (i >= 0) {
                                *inout_src += 3;
                                return cc + cFCodec_GB18030_Diff4Delta[i];
                            }
                        } else if (0x2e248 <= cc && cc <= 0x12e247) {
                            /* non BMP (U+10000:\x90\x30\x81\x30 ~ U+10FFFF:\xE3\x32\x9A\x35) */
                            *inout_src += 3;
                            /* because it can not put surrogate pair to sii_int, return UTF-32 */
                            return cc + (0x10000 - 0x2e248);
                        }
                        FCodec_SetUnmappingSrcForward(self, 4);
                        return FCodec_ERR_UNMAPPING;
                    } else {
                        return FCodec_ERR_ILLEGAL_SEQ;
                    }
                } else {
                    return FCodec_ERR_FEW_SRC;
                }
            } else {
                cc = (in_c0 << 8) + c1;
                i = FCodec_CN_DecodeHashSearch(cc, cFCodec_GB18030_DecodeDiff2Hash, FCodec_GB18030_DECODE_DIFF2_HASH_MASK);
                if (i >= 0) {
                    cc = cFCodec_GB18030_DecodeDiff2Data[i];
                    if (cc != 0) {
                        *inout_src += 1;
                        return cc;
                    } else {
                        FCodec_SetUnmappingSrcForward(self, 2);
                        return FCodec_ERR_UNMAPPING;
                    }
                }
            }
        } else {
            return FCodec_ERR_FEW_SRC;
        }
    } else {
        i = FCodec_CN_DecodeHashSearch(in_c0, cFCodec_GB18030_DecodeDiff2Hash, FCodec_GB18030_DECODE_DIFF2_HASH_MASK);
        if (i >= 0) {
            cc = cFCodec_GB18030_DecodeDiff2Data[i];
            if (cc != 0) {
                return cc;
            } else {
                FCodec_SetUnmappingSrcForward(self, 1);
                return FCodec_ERR_UNMAPPING;
            }
        }
    }
    return FCodec_GBK_DecodeBytes(self, in_c0, in_src_bytes, inout_src);
}

static sii_int
FCodec_GB18030_EncodeChar(FCodec *self, sii_int in_wc, sii_int in_src_chars, sii_wchar **inout_src)
{
    /* in_src_chars includes in_wc, inout_src is next pointer of in_wc. */

    sii_int wc1, cc, i;

    if (0xd800 <= in_wc && in_wc <= 0xdbff) {
        if (in_src_chars >= 2) {
            wc1 = **inout_src;
            if (0xdc00 <= wc1 && wc1 <= 0xdfff) {
                *inout_src += 1;
                /* because it can not put unlinearized 4byte code to sii_int,
                    return linearized 4byte code */
                return ((in_wc & 0x03ff) << 10) + (wc1 & 0x03ff) + 0x2e248;
            }
        }
    } else {
        i = FCodec_CN_EncodeHashSearch(in_wc, cFCodec_GB18030_EncodeDiff2Hash, FCodec_GB18030_ENCODE_DIFF2_HASH_MASK);
        if (i >= 0) {
            cc = cFCodec_GB18030_EncodeDiff2Data[i];
            if (cc != 0) {
                return cc;
            }
        }
        i = FCodec_CN_EncodeBinarySearch(in_wc, cFCodec_GB18030_EncodeDiff4Range,
                SII_ARRAYSIZE(cFCodec_GB18030_EncodeDiff4Range));
        if (i >= 0) {
            /* because it can not put unlinearized 4byte code to sii_int,
                return linearized 4byte code + 0x10000 */
            return in_wc - cFCodec_GB18030_Diff4Delta[i] + 0x10000;
        }
    }
    return FCodec_GBK_EncodeChar(self, in_wc, in_src_chars, inout_src);
}

sii_int
FCodec_DecodeP_GB18030(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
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
            wc = FCodec_GB18030_DecodeBytes(self, c0, in_src_bytes, &psrc1);
            if (FCodec_ERROR(wc)) {
                ret = wc; goto exit;
            } else if (wc >= 0x10000) {
                pdst0 += 1;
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
FCodec_DecodeR_GB18030(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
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
            wc = FCodec_GB18030_DecodeBytes(self, c0, in_src_bytes, &psrc1);
            if (FCodec_ERROR(wc)) {
                ret = wc; goto exit;
            }
            if (wc >= 0x10000) {
                if (in_dst_chars >= 2) {
                    *pdst0++ = sii_reint_cast(sii_wchar, (wc >> 10) + 0xd7c0);
                    *pdst0++ = sii_reint_cast(sii_wchar, (wc & 0x03ff) + 0xdc00);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else {
                if (in_dst_chars >= 1) {
                    *pdst0++ = sii_reint_cast(sii_wchar, wc);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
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
FCodec_EncodeP_GB18030(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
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
            cc = FCodec_GB18030_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            if (cc < 0x100) {
                pdst0 += 1;
            } else if (cc < 0x10000) {
                pdst0 += 2;
            } else {
                pdst0 += 4;
            }
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeR_GB18030(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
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
            cc = FCodec_GB18030_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            if (cc < 0x100) {
                if (in_dst_bytes >= 1) {
                    *pdst1++ = sii_reint_cast(sii_byte, cc);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else if (cc < 0x10000) {
                if (in_dst_bytes >= 2) {
                    *pdst1++ = sii_reint_cast(sii_byte, cc >> 8);
                    *pdst1++ = sii_reint_cast(sii_byte, cc & 0xff);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else {
                if (in_dst_bytes >= 4) {
                    if (cc < 0x2e248) {
                        cc -= 0x10000;
                    }
                    SII_ASSERT((0 <= cc && cc <= 0x99fb) || (0x2e248 <= cc && cc <= 0x12e247));
                    *pdst1++ = sii_reint_cast(sii_byte, cc / 12600 + 0x81); cc %= 12600;
                    *pdst1++ = sii_reint_cast(sii_byte, cc /  1260 + 0x30); cc %=  1260;
                    *pdst1++ = sii_reint_cast(sii_byte, cc /    10 + 0x81); cc %=    10;
                    *pdst1++ = sii_reint_cast(sii_byte, cc         + 0x30);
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
        EUC-CN (cp20936) codec
*/

static sii_int
FCodec_EUCCN_DecodeBytes(FCodec *self, sii_int in_c0, sii_int in_src_bytes, sii_byte **inout_src)
{
    /* in_src_bytes includes in_c0, inout_src is next pointer of in_c0. */

    /* EUC-CN has only the following range and dose not have PUA
        1 byte code : 0x00 - 0x7f (transparency for all ASCII code values)
        2 byte code : 1st byte = 0xa1 - 0xa9 and 0xb0 - 0xf7, 2nd byte = 0xa1 - 0xfe */

    sii_byte *psrc;
    sii_int cc, c1, wc, i;

    SII_ASSERT(in_c0 > 0x7f);
    psrc = *inout_src;
    if ((0xa1 <= in_c0 && in_c0 <= 0xa9) || (0xb0 <= in_c0 && in_c0 <= 0xf7)) {
        if (in_src_bytes >= 2) {
            c1 = *psrc++;
            if (0xa1 <= c1 && c1 <= 0xfe) {
                cc = (in_c0 << 8) + c1;
                i = FCodec_CN_DecodeHashSearch(cc, cFCodec_EUCCN_DecodeDiffHash, FCodec_EUCCN_DECODE_DIFF_HASH_MASK);
                if (i >= 0) {
                    wc = cFCodec_EUCCN_DecodeDiffData[i];
                    if (wc != 0) {
                        *inout_src += 1;
                        return wc;
                    } else {
                        FCodec_SetUnmappingSrcForward(self, 2);
                        return FCodec_ERR_UNMAPPING;
                    }
                }
                wc = FCodec_GBK_DecodeBytes(self, in_c0, in_src_bytes, inout_src);
                if (FCodec_ERROR(wc)) {
                    return wc;
                } else if (0xe000 <= wc && wc <= 0xf8ff) {
                    FCodec_SetUnmappingSrcForward(self, 2);
                    return FCodec_ERR_UNMAPPING;
                }
                return wc;
            } else {
                return FCodec_ERR_ILLEGAL_SEQ;
            }
        } else {
            return FCodec_ERR_FEW_SRC;
        }
    }
    FCodec_SetUnmappingSrcForward(self, 1);
    return FCodec_ERR_UNMAPPING;
}

static sii_int
FCodec_EUCCN_EncodeChar(FCodec *self, sii_int in_wc, sii_int in_src_chars, sii_wchar **inout_src)
{
    /* in_src_chars includes in_wc, inout_src is next pointer of in_wc. */

    /* EUC-CN has only the following range and dose not have PUA
        1 byte code : 0x00 - 0x7f (transparency for all ASCII code values)
        2 byte code : 1st byte = 0xa1 - 0xa9 and 0xb0 - 0xf7, 2nd byte = 0xa1 - 0xfe */

    sii_int cc, c0, c1, i;

    SII_ASSERT(in_wc > 0x7f);
    if (0xe000 <= in_wc && in_wc <= 0xf8ff) {
        FCodec_SetUnmappingSrcForward(self, 1);
        return FCodec_ERR_UNMAPPING;
    }
    i = FCodec_CN_EncodeHashSearch(in_wc, cFCodec_EUCCN_EncodeDiffHash, FCodec_EUCCN_ENCODE_DIFF_HASH_MASK);
    if (i >= 0) {
        cc = cFCodec_EUCCN_EncodeDiffData[i];
        if (cc != 0) {
            return cc;
        } else {
            FCodec_SetUnmappingSrcForward(self, 1);
            return FCodec_ERR_UNMAPPING;
        }
    }
    cc = FCodec_GBK_EncodeChar(self, in_wc, in_src_chars, inout_src);
    if (FCodec_ERROR(cc)) {
        return cc;
    }
    c0 = cc >> 8; c1 = cc & 0xff;
    if (((0xa1 <= c0 && c0 <= 0xa9) || (0xb0 <= c0 && c0 <= 0xf7)) && (0xa1 <= c1 && c1 <= 0xfe)) {
        return cc;
    }
    FCodec_SetUnmappingSrcForward(self, 1);
    return FCodec_ERR_UNMAPPING;
}

sii_int
FCodec_DecodeP_EUCCN(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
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
            wc = FCodec_EUCCN_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_DecodeR_EUCCN(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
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
            wc = FCodec_EUCCN_DecodeBytes(self, c0, in_src_bytes, &psrc1);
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
FCodec_EncodeP_EUCCN(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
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
            cc = FCodec_EUCCN_EncodeChar(self, wc, in_src_chars, &psrc1);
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
FCodec_EncodeR_EUCCN(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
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
            cc = FCodec_EUCCN_EncodeChar(self, wc, in_src_chars, &psrc1);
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
        HZ (cp52936) codec
*/

/* for CCS(Coded Character Set) of FCodec_SetDecode(Encode)ISO2022G0(1) */
enum {
    FCodec_HZ_ASCII,  /* ~} */
    FCodec_HZ_GB2312, /* ~{ */

    FCodec_HZ_CCSs
};

static void
FCodec_HZ_CheckDecodeInvokedInit(FCodec *self)
{
    if (FCodec_DecodeISO2022GL(self) == FCodec_ISO2022_INVOKED_NONE) {
        FCodec_SetDecodeISO2022G0(self, FCodec_HZ_ASCII);
        FCodec_SetDecodeISO2022GL(self, FCodec_ISO2022_INVOKED_G0);
    }
}

static void
FCodec_HZ_CheckEncodeInvokedInit(FCodec *self)
{
    if (FCodec_EncodeISO2022GL(self) == FCodec_ISO2022_INVOKED_NONE) {
        FCodec_SetEncodeISO2022G0(self, FCodec_HZ_ASCII);
        FCodec_SetEncodeISO2022GL(self, FCodec_ISO2022_INVOKED_G0);
    }
}

static sii_int
FCodec_HZ_CheckDecodeDesignateAndInvoke(FCodec *self, sii_byte *in_s, sii_int in_src_bytes)
{
    sii_int c;

    SII_ASSERT(in_src_bytes > 0);
    c = *in_s;
    if (c == '~') {
        if (in_src_bytes >= 2) {
            c = *(in_s + 1);
            if (c == '{') { /* ~{ */
                FCodec_SetDecodeISO2022G0(self, FCodec_HZ_GB2312);
                return 2;
            } else if (c == '}') { /* ~} */
                FCodec_SetDecodeISO2022G0(self, FCodec_HZ_ASCII);
                return 2;
            } else if (c == 0x0a) { /* ~\n */
                return 2;
            } else {
                return FCodec_ERR_ILLEGAL_SEQ;
            }
        } else {
            return FCodec_ERR_FEW_SRC;
        }
    }
    return 0;
}

sii_int
FCodec_DecodeP_HZ(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
{
    sii_int c0, c1, wc, n;
    sii_byte *psrc0, *psrc1, *p, c;
    sii_wchar *pdst0;
    sii_int ret;

    FCodec_HZ_CheckDecodeInvokedInit(self);
    SII_ASSERT(FCodec_DecodeISO2022GL(self) == FCodec_ISO2022_INVOKED_G0);
    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        n = FCodec_HZ_CheckDecodeDesignateAndInvoke(self, psrc1, in_src_bytes);
        if (FCodec_ERROR(n)) {
            ret = n; goto exit;
        } else if (n > 0) {
            psrc1 += n; continue;
        }
        c0 = *psrc1++;
        if (FCodec_DecodeISO2022G0(self) == FCodec_HZ_ASCII) {
            if (c0 < 0x80) {
                if (c0 == '~') {
                    if (in_src_bytes >= 2) {
                        c0 = *psrc1++;
                        if (c0 != '~') { /* ~~ */
                            ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                        }
                    } else {
                        ret = FCodec_ERR_FEW_SRC; goto exit;
                    }
                } else if (c0 == 0) {
                    psrc0 = psrc1;
                    pdst0 += 1;
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                }
            } else {
                FCodec_SetUnmappingSrcForward(self, 1);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            }
        } else {
            SII_ASSERT(FCodec_DecodeISO2022G0(self) == FCodec_HZ_GB2312);
            if (in_src_bytes >= 2) {
                c1 = *psrc1++;
                if (0x21 <= c0 && c0 <= 0x7e && 0x21 <= c1 && c1 <= 0x7e) {
                    c0 |= 0x80; c = sii_reint_cast(sii_byte, c1 | 0x80); p = &c;
                    wc = FCodec_EUCCN_DecodeBytes(self, c0, 2, &p);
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
        pdst0 += 1;
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_DecodeR_HZ(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
{
    sii_int c0, c1, wc, n;
    sii_byte *psrc0, *psrc1, *p, c;
    sii_wchar *pdst0;
    sii_int ret;

    FCodec_HZ_CheckDecodeInvokedInit(self);
    SII_ASSERT(FCodec_DecodeISO2022GL(self) == FCodec_ISO2022_INVOKED_G0);
    psrc0 = psrc1 = *inout_src;
    pdst0 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        n = FCodec_HZ_CheckDecodeDesignateAndInvoke(self, psrc1, in_src_bytes);
        if (FCodec_ERROR(n)) {
            ret = n; goto exit;
        } else if (n > 0) {
            psrc1 += n; continue;
        }
        c0 = *psrc1++;
        if (FCodec_DecodeISO2022G0(self) == FCodec_HZ_ASCII) {
            if (c0 < 0x80) {
                if (c0 == '~') {
                    if (in_src_bytes >= 2) {
                        c0 = *psrc1++;
                        if (c0 != '~') { /* ~~ */
                            ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                        }
                    } else {
                        ret = FCodec_ERR_FEW_SRC; goto exit;
                    }
                }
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
                FCodec_SetUnmappingSrcForward(self, 1);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            }
        } else {
            SII_ASSERT(FCodec_DecodeISO2022G0(self) == FCodec_HZ_GB2312);
            if (in_src_bytes >= 2) {
                c1 = *psrc1++;
                if (0x21 <= c0 && c0 <= 0x7e && 0x21 <= c1 && c1 <= 0x7e) {
                    c0 |= 0x80; c = sii_reint_cast(sii_byte, c1 | 0x80); p = &c;
                    wc = FCodec_EUCCN_DecodeBytes(self, c0, 2, &p);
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
        in_dst_chars--;
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeP_HZ(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
{
    sii_int wc, cc;
    sii_wchar *psrc0, *psrc1;
    sii_byte *pdst0;
    sii_int ret;

    FCodec_HZ_CheckEncodeInvokedInit(self);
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
            if (FCodec_EncodeISO2022G0(self) != FCodec_HZ_ASCII) {
                SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_HZ_GB2312);
                FCodec_SetEncodeISO2022G0(self, FCodec_HZ_ASCII);
                pdst0 += 2; /* ~} */
            }
            pdst0 += 1;
            if (wc == '~') {
                pdst0 += 1;
            } else if (wc == 0) {
                psrc0 = psrc1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else {
            cc = FCodec_EUCCN_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            SII_ASSERT(cc >= 0x100);
            if (FCodec_EncodeISO2022G0(self) != FCodec_HZ_GB2312) {
                SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_HZ_ASCII);
                FCodec_SetEncodeISO2022G0(self, FCodec_HZ_GB2312);
                pdst0 += 2; /* ~{ */
            }
            pdst0 += 2;
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeR_HZ(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
{
    sii_int wc, cc, c0, c1;
    sii_wchar *psrc0, *psrc1;
    sii_byte *pdst0, *pdst1;
    sii_int ret;

    FCodec_HZ_CheckEncodeInvokedInit(self);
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
            if (FCodec_EncodeISO2022G0(self) != FCodec_HZ_ASCII) {
                SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_HZ_GB2312);
                if (wc == '~') {
                    if (in_dst_bytes >= 4) {
                        FCodec_SetEncodeISO2022G0(self, FCodec_HZ_ASCII);
                        *pdst1++ = '~'; /* ~} */
                        *pdst1++ = '}';
                        *pdst1++ = '~';
                        *pdst1++ = sii_reint_cast(sii_byte, wc);
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                } else {
                    if (in_dst_bytes >= 3) {
                        FCodec_SetEncodeISO2022G0(self, FCodec_HZ_ASCII);
                        *pdst1++ = '~'; /* ~} */
                        *pdst1++ = '}';
                        *pdst1++ = sii_reint_cast(sii_byte, wc);
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                }
            } else {
                if (wc == '~') {
                    if (in_dst_bytes >= 2) {
                        *pdst1++ = '~';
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
            }
            if (wc == 0) {
                psrc0 = psrc1;
                pdst0 = pdst1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        } else {
            cc = FCodec_EUCCN_EncodeChar(self, wc, in_src_chars, &psrc1);
            if (FCodec_ERROR(cc)) {
                ret = cc; goto exit;
            }
            SII_ASSERT(cc >= 0x100);
            c0 = (cc >> 8) & 0x7f; c1 = cc & 0x7f;
            if (FCodec_EncodeISO2022G0(self) != FCodec_HZ_GB2312) {
                SII_ASSERT(FCodec_EncodeISO2022G0(self) == FCodec_HZ_ASCII);
                if (in_dst_bytes >= 4) {
                    FCodec_SetEncodeISO2022G0(self, FCodec_HZ_GB2312);
                    *pdst1++ = '~'; /* ~{ */
                    *pdst1++ = '{';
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
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}
