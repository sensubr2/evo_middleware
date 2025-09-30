/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/encode.h>

#define FCodec_UTF16_AS_LITTLE_ENDIAN(self) (((self)->fCharsetProcs->fCntrl) & FCodec_CNTRL_UTF16_LE)

sii_int
FCodec_DecodeP_UTF16(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
{
    sii_byte *psrc0, *psrc1;
    sii_int wc0, c0, c1;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        if (in_src_bytes >= 2) {
            c0 = *psrc1++; c1 = *psrc1++;
            if (FCodec_UTF16_AS_LITTLE_ENDIAN(self)) {
                wc0 = (c1 << 8) | c0;
            } else {
                wc0 = (c0 << 8) | c1;
            }
            if (wc0 == 0) {
                psrc0 = psrc1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            } else if (0xd800 <= wc0 && wc0 <= 0xdbff) {
                if (in_src_bytes >= 4) {
                    c0 = *psrc1++; c1 = *psrc1++;
                    if (FCodec_UTF16_AS_LITTLE_ENDIAN(self)) {
                        wc0 = (c1 << 8) | c0;
                    } else {
                        wc0 = (c0 << 8) | c1;
                    }
                    if (!(0xdc00 <= wc0 && wc0 <= 0xdfff)) {
                        ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            } else if (0xdc00 <= wc0 && wc0 <= 0xdfff) {
                ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
            }
        } else {
            ret = FCodec_ERR_FEW_SRC; goto exit;
        }
    }
exit:
    *inout_dst += (psrc0 - *inout_src) / 2;
    *inout_src = psrc0;
    return ret;
}

sii_int
FCodec_DecodeR_UTF16(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
{
    sii_byte *psrc0, *psrc1;
    sii_wchar *pdst0, *pdst1;
    sii_int wc0, wc1, c0, c1;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    pdst0 = pdst1 = *inout_dst;
    for (;;) {
        in_src_bytes -= (psrc1 - psrc0); psrc0 = psrc1;
        in_dst_chars -= (pdst1 - pdst0); pdst0 = pdst1;
        if (in_src_bytes == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        if (in_src_bytes >= 2) {
            c0 = *psrc1++; c1 = *psrc1++;
            if (FCodec_UTF16_AS_LITTLE_ENDIAN(self)) {
                wc0 = (c1 << 8) | c0;
            } else {
                wc0 = (c0 << 8) | c1;
            }
            if (wc0 == 0) {
                if (in_dst_chars >= 1) {
                    *pdst1++ = 0;
                    psrc0 = psrc1;
                    pdst0 = pdst1;
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else if (0xd800 <= wc0 && wc0 <= 0xdbff) {
                if (in_src_bytes >= 4) {
                    c0 = *psrc1++; c1 = *psrc1++;
                    if (FCodec_UTF16_AS_LITTLE_ENDIAN(self)) {
                        wc1 = (c1 << 8) | c0;
                    } else {
                        wc1 = (c0 << 8) | c1;
                    }
                    if (0xdc00 <= wc1 && wc1 <= 0xdfff) {
                        if (in_dst_chars >= 2) {
                            *pdst1++ = sii_reint_cast(sii_wchar, wc0);
                            *pdst1++ = sii_reint_cast(sii_wchar, wc1);
                        } else {
                            ret = FCodec_ERR_FEW_DST; goto exit;
                        }
                    } else {
                        ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC; goto exit;
                }
            } else if (0xdc00 <= wc0 && wc0 <= 0xdfff) {
                ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
            } else {
                if (in_dst_chars >= 1) {
                    *pdst1++ = sii_reint_cast(sii_wchar, wc0);
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            }
        } else {
            ret = FCodec_ERR_FEW_SRC; goto exit;
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}

sii_int
FCodec_EncodeP_UTF16(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
{
    sii_wchar *psrc0, *psrc1;
    sii_int wc0;
    sii_int ret;

    psrc0 = psrc1 = *inout_src;
    for (;;) {
        in_src_chars -= (psrc1 - psrc0); psrc0 = psrc1;
        if (in_src_chars == 0) {
            ret = FCodec_RET_OK; goto exit;
        }
        wc0 = *psrc1++;
        if (wc0 == 0) {
            psrc0 = psrc1;
            ret = FCodec_RET_FOUND_ZERO; goto exit;
        } else if (0xd800 <= wc0 && wc0 <= 0xdbff) {
            if (in_src_chars >= 2) {
                wc0 = *psrc1++;
                if (!(0xdc00 <= wc0 && wc0 <= 0xdfff)) {
                    ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
        } else if (0xdc00 <= wc0 && wc0 <= 0xdfff) {
            ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
        }
    }
exit:
    *inout_dst += (psrc0 - *inout_src) * 2;
    *inout_src = psrc0;
    return ret;
}

sii_int
FCodec_EncodeR_UTF16(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
{
    sii_wchar *psrc0, *psrc1;
    sii_byte *pdst0, *pdst1;
    sii_int wc0, wc1;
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
        if (wc0 == 0) {
            if (in_dst_bytes >= 2) {
                *pdst1++ = 0;
                *pdst1++ = 0;
                psrc0 = psrc1;
                pdst0 = pdst1;
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
        } else if (0xd800 <= wc0 && wc0 <= 0xdbff) {
            if (in_src_chars >= 2) {
                wc1 = *psrc1++;
                if (0xdc00 <= wc1 && wc1 <= 0xdfff) {
                    if (in_dst_bytes >= 4) {
                        if (FCodec_UTF16_AS_LITTLE_ENDIAN(self)) {
                            *pdst1++ = sii_reint_cast(sii_byte, wc0 & 0xff);
                            *pdst1++ = sii_reint_cast(sii_byte, wc0 >> 8);
                            *pdst1++ = sii_reint_cast(sii_byte, wc1 & 0xff);
                            *pdst1++ = sii_reint_cast(sii_byte, wc1 >> 8);
                        } else {
                            *pdst1++ = sii_reint_cast(sii_byte, wc0 >> 8);
                            *pdst1++ = sii_reint_cast(sii_byte, wc0 & 0xff);
                            *pdst1++ = sii_reint_cast(sii_byte, wc1 >> 8);
                            *pdst1++ = sii_reint_cast(sii_byte, wc1 & 0xff);
                        }
                    } else {
                        ret = FCodec_ERR_FEW_DST; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
                }
            } else {
                ret = FCodec_ERR_FEW_SRC; goto exit;
            }
        } else if (0xdc00 <= wc0 && wc0 <= 0xdfff) {
            ret = FCodec_ERR_ILLEGAL_SEQ; goto exit;
        } else {
            if (in_dst_bytes >= 2) {
                if (FCodec_UTF16_AS_LITTLE_ENDIAN(self)) {
                    *pdst1++ = sii_reint_cast(sii_byte, wc0 & 0xff);
                    *pdst1++ = sii_reint_cast(sii_byte, wc0 >> 8);
                } else {
                    *pdst1++ = sii_reint_cast(sii_byte, wc0 >> 8);
                    *pdst1++ = sii_reint_cast(sii_byte, wc0 & 0xff);
                }
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
        }
    }
exit:
    *inout_src = psrc0;
    *inout_dst = pdst0;
    return ret;
}
