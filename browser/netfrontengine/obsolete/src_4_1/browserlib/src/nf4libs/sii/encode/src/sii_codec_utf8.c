/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/encode.h>

#define FCodec_UTF8_AS_CESU8(self) (((self)->fCharsetProcs->fCntrl) & FCodec_CNTRL_UTF8_CESU8)

SII_PRIVATE SII_ROM sii_byte cFCodec_UTF8_DecodeLookup[256] = {
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0
};

sii_int
FCodec_DecodeP_UTF8(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
{
    sii_int c0, c1, c2, c3, c4, c5;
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
        switch (cFCodec_UTF8_DecodeLookup[c0]) {
        case 1: /*1byte*/
            pdst0 += 1;
            if (c0 == 0) {
                psrc0 = psrc1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
            break;
        case 2: /*2bytes*/
            if (in_src_bytes >= 2) {
                c1 = *psrc1++;
                if (0x80 <= c1 && c1 <= 0xbf) {
                    pdst0 += 1;
                } else {
                    ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
            break;
        case 3: /*3bytes*/
            if (FCodec_UTF8_AS_CESU8(self)) {
                if (in_src_bytes >= 3) {
                    c1 = *psrc1++; c2 = *psrc1++;
                    if (c0 == 0xed && 0xa0 <= c1 && c1 <= 0xaf) {
                        if (in_src_bytes >= 6) {
                            c3 = *psrc1++; c4 = *psrc1++; c5 = *psrc1++;
                            if (0x80 <= c2 && c2 <= 0xbf &&
                                    c3 == 0xed && 0xb0 <= c4 && c4 <= 0xbf && 0x80 <= c5 && c5 <= 0xbf) {
                                pdst0 += 2;
                            } else {
                                ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                            }
                        } else {
                            ret = FCodec_ERR_FEW_SRC; goto exit;
                        }
                    } else {
                        goto utf8_3bytes;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            } else {
                if (in_src_bytes >= 3) {
                    c1 = *psrc1++; c2 = *psrc1++;
utf8_3bytes:
                    if (0x80 <= c2 && c2 <= 0xbf &&
                            ((c0 == 0xe0 && 0xa0 <= c1 && c1 <= 0xbf) ||
                            (((0xe1 <= c0 && c0 <= 0xec) || 0xee <= c0) && 0x80 <= c1 && c1 <= 0xbf) ||
                            (c0 == 0xed && 0x80 <= c1 && c1 <= 0x9f))) {
                        pdst0 += 1;
                    } else {
                        ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            }
            break;
        case 4: /*4bytes*/
            if (FCodec_UTF8_AS_CESU8(self)) {
                ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
            } else {
                if (in_src_bytes >= 4) {
                    c1 = *psrc1++; c2 = *psrc1++; c3 = *psrc1++;
                    if (0x80 <= c2 && c2 <= 0xbf && 0x80 <= c3 && c3 <= 0xbf &&
                            ((c0 == 0xf0 && 0x90 <= c1 && c1 <= 0xbf) ||
                            (0xf1 <= c0 && c0 <= 0xf3 && 0x80 <= c1 && c1 <= 0xbf) ||
                            (c0 == 0xf4 && 0x80 <= c1 && c1 <= 0x8f))) {
                        pdst0 += 2;
                    } else {
                        ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            }
            break;
        default:
            ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_DecodeR_UTF8(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
{
    sii_int c0, c1, c2, c3, c4, c5;
    sii_byte *psrc0, *psrc1;
    sii_wchar *pdst0, *pdst1;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = pdst1 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        in_dst_chars -= (pdst1 - pdst0); pdst0 = pdst1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        c0 = *psrc1++;
        switch (cFCodec_UTF8_DecodeLookup[c0]) {
        case 1: /*1byte*/
            if (in_dst_chars >= 1) {
                *pdst1++ = sii_reint_cast(sii_wchar, c0);
                if (c0 == 0) {
                    psrc0 = psrc1;
                    pdst0 = pdst1;
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
            break;
        case 2: /*2bytes*/
            if (in_src_bytes >= 2) {
                c1 = *psrc1++;
                if (0x80 <= c1 && c1 <= 0xbf) {
                    if (in_dst_chars >= 1) {
                        *pdst1++ = sii_reint_cast(sii_wchar, ((c0 & 0x1f) << 6) | (c1 & 0x3f));
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
            break;
        case 3: /*3bytes*/
            if (FCodec_UTF8_AS_CESU8(self)) {
                if (in_src_bytes >= 3) {
                    c1 = *psrc1++; c2 = *psrc1++;
                    if (c0 == 0xed && 0xa0 <= c1 && c1 <= 0xaf) {
                        if (in_src_bytes >= 6) {
                            c3 = *psrc1++; c4 = *psrc1++; c5 = *psrc1++;
                            if (0x80 <= c2 && c2 <= 0xbf &&
                                    c3 == 0xed && 0xb0 <= c4 && c4 <= 0xbf && 0x80 <= c5 && c5 <= 0xbf) {
                                if (in_dst_chars >= 2) {
                                    *pdst1++ = sii_reint_cast(sii_wchar, ((c0 & 0x0f) << 12) | ((c1 & 0x3f) << 6) | (c2 & 0x3f));
                                    *pdst1++ = sii_reint_cast(sii_wchar, ((c3 & 0x0f) << 12) | ((c4 & 0x3f) << 6) | (c5 & 0x3f));
                                } else {
                                    ret = FCodec_ERR_FEW_DST; goto exit;
                                }
                            } else {
                                ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                            }
                        } else {
                            ret = FCodec_ERR_FEW_SRC; goto exit;
                        }
                    } else {
                        goto utf8_3bytes;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            } else {
                if (in_src_bytes >= 3) {
                    c1 = *psrc1++; c2 = *psrc1++;
utf8_3bytes:
                    if (0x80 <= c2 && c2 <= 0xbf &&
                            ((c0 == 0xe0 && 0xa0 <= c1 && c1 <= 0xbf) ||
                            (((0xe1 <= c0 && c0 <= 0xec) || 0xee <= c0) && 0x80 <= c1 && c1 <= 0xbf) ||
                            (c0 == 0xed && 0x80 <= c1 && c1 <= 0x9f))) {
                        if (in_dst_chars >= 1) {
                            *pdst1++ = sii_reint_cast(sii_wchar, ((c0 & 0x0f) << 12) | ((c1 & 0x3f) << 6) | (c2 & 0x3f));
                        } else {
                            ret = FCodec_ERR_FEW_DST; goto exit;
                        }
                    } else {
                        ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            }
            break;
        case 4: /*4bytes*/
            if (FCodec_UTF8_AS_CESU8(self)) {
                ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
            } else {
                if (in_src_bytes >= 4) {
                    c1 = *psrc1++; c2 = *psrc1++; c3 = *psrc1++;
                    if (0x80 <= c2 && c2 <= 0xbf && 0x80 <= c3 && c3 <= 0xbf &&
                            ((c0 == 0xf0 && 0x90 <= c1 && c1 <= 0xbf) ||
                            (0xf1 <= c0 && c0 <= 0xf3 && 0x80 <= c1 && c1 <= 0xbf) ||
                            (c0 == 0xf4 && 0x80 <= c1 && c1 <= 0x8f))) {
                        if (in_dst_chars >= 2) {
                            *pdst1++ = sii_reint_cast(sii_wchar, (((c0 & 0x07) << 8) | ((c1 & 0x3f) << 2) | ((c2 & 0x30) >> 4)) + 0xd7c0);
                            *pdst1++ = sii_reint_cast(sii_wchar, (((c2 & 0x0f) << 6) | (c3 & 0x3f)) + 0xdc00);
                        } else {
                            ret = FCodec_ERR_FEW_DST; goto exit;
                        }
                    } else {
                        ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            }
            break;
        default:
            ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

SII_PRIVATE SII_ROM sii_byte cFCodec_UTF8_EncodeLookup[256] = {
    1,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,4,4,4,4,0,0,0,0,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3
};

sii_int
FCodec_EncodeP_UTF8(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
{
    sii_int wc0, wc1;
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
        wc0 = *psrc1++;
        switch (cFCodec_UTF8_EncodeLookup[wc0 >> 8]) {
        case 1:
            if (wc0 <= 0x7f) {
                pdst0 += 1;
                if (wc0 == 0) {
                    psrc0 = psrc1;
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                }
                break;
            }
            /* fall through */
        case 2:
            pdst0 += 2;
            break;
        case 3:
            pdst0 += 3;
            break;
        case 4:
            if (in_src_chars >= 2) {
                wc1 = *psrc1++;
                if (0xdc00 <= wc1 && wc1 <= 0xdfff) {
                    if (FCodec_UTF8_AS_CESU8(self)) {
                        pdst0 += 6;
                    } else {
                        pdst0 += 4;
                    }
                } else {
                    ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
            break;
        default:
            ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeR_UTF8(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
{
    sii_int wc0, wc1;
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
        wc0 = *psrc1++;
        switch (cFCodec_UTF8_EncodeLookup[wc0 >> 8]) {
        case 1:
            if (wc0 <= 0x7f) {
                if (in_dst_bytes >= 1) {
                    *pdst1++ = sii_reint_cast(sii_byte, wc0);
                    if (wc0 == 0) {
                        psrc0 = psrc1;
                        pdst0 = pdst1;
                        ret = FCodec_RET_FOUND_ZERO; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
                break;
            }
            /* fall through */
        case 2:
            if (in_dst_bytes >= 2) {
                *pdst1++ = sii_reint_cast(sii_byte, (wc0 >> 6) | 0xc0);
                *pdst1++ = sii_reint_cast(sii_byte, (wc0 & 0x3f) | 0x80);
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
            break;
        case 3:
            if (in_dst_bytes >= 3) {
                *pdst1++ = sii_reint_cast(sii_byte, (wc0 >> 12) | 0xe0);
                *pdst1++ = sii_reint_cast(sii_byte, ((wc0 & 0x0fc0) >> 6) | 0x80);
                *pdst1++ = sii_reint_cast(sii_byte, (wc0 & 0x3f) | 0x80);
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
            break;
        case 4:
            if (in_src_chars >= 2) {
                wc1 = *psrc1++;
                if (0xdc00 <= wc1 && wc1 <= 0xdfff) {
                    if (FCodec_UTF8_AS_CESU8(self)) {
                        if (in_dst_bytes >= 6) {
                            *pdst1++ = sii_reint_cast(sii_byte, (wc0 >> 12) | 0xe0);
                            *pdst1++ = sii_reint_cast(sii_byte, ((wc0 & 0x0fc0) >> 6) | 0x80);
                            *pdst1++ = sii_reint_cast(sii_byte, (wc0 & 0x3f) | 0x80);
                            *pdst1++ = sii_reint_cast(sii_byte, (wc1 >> 12) | 0xe0);
                            *pdst1++ = sii_reint_cast(sii_byte, ((wc1 & 0x0fc0) >> 6) | 0x80);
                            *pdst1++ = sii_reint_cast(sii_byte, (wc1 & 0x3f) | 0x80);
                        } else {
                            ret = FCodec_ERR_FEW_DST; goto exit;
                        }
                    } else {
                        if (in_dst_bytes >= 4) {
                            wc0 = (wc0 & 0x03ff) + 0x0040;
                            *pdst1++ = sii_reint_cast(sii_byte, (wc0 >> 8) | 0xf0);
                            *pdst1++ = sii_reint_cast(sii_byte, ((wc0 & 0x00fc) >> 2) | 0x80);
                            *pdst1++ = sii_reint_cast(sii_byte, ((wc0 & 0x0003) << 4) | ((wc1 & 0x03c0) >> 6) | 0x80);
                            *pdst1++ = sii_reint_cast(sii_byte, (wc1 & 0x3f) | 0x80);
                        } else {
                            ret = FCodec_ERR_FEW_DST; goto exit;
                        }
                    }
                } else {
                    ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
            break;
        default:
            ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}
