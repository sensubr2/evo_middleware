/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/encode.h>

#include "sii_codec_sbcs.tbl" /* can make automatically by sii_codec_sbcs.py */

#define FCodec_SBCS_AS_ASCII(self) (((self)->fCharsetProcs->fCntrl) == FCodec_CNTRL_SBCS_ASCII)
#define FCodec_SBCS_AS_ISO8859_1(self) (((self)->fCharsetProcs->fCntrl) == FCodec_CNTRL_SBCS_ISO8859_1)
#define FCodec_SBCS_AS_USE_TRANS_ASCII_TABLE(self) (FCodec_CNTRL_SBCS_USE_TRANS_ASCII_TABLE <= ((self)->fCharsetProcs->fCntrl) && ((self)->fCharsetProcs->fCntrl) < FCodec_CNTRL_SBCS_USE_NO_TRANS_ASCII_TABLE)
#define FCodec_SBCS_AS_USE_NO_TRANS_ASCII_TABLE(self) (FCodec_CNTRL_SBCS_USE_NO_TRANS_ASCII_TABLE <= ((self)->fCharsetProcs->fCntrl) && ((self)->fCharsetProcs->fCntrl) < FCodec_CNTRL_SBCSs)

sii_int
FCodec_DecodeP_SBCS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst)
{
    sii_byte *psrc;
    sii_int c;
    sii_int cntrl, ret;
    SII_ROM sii_wchar *lookup;

    psrc = *inout_src;
    ret = FCodec_RET_OK;
    if (FCodec_SBCS_AS_ASCII(self)) {
        while (in_src_bytes--) {
            c = *psrc++;
            if (c > 0x7f) {
                psrc--; FCodec_SetUnmappingSrcForward(self, 1);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else if (c == 0) {
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        }
    } else if (FCodec_SBCS_AS_ISO8859_1(self)) {
        while (in_src_bytes--) {
            c = *psrc++;
            if (0x80 <= c && c <= 0x9f) {
                psrc--; FCodec_SetUnmappingSrcForward(self, 1);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else if (c == 0) {
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        }
    } else if (FCodec_SBCS_AS_USE_TRANS_ASCII_TABLE(self)) {
        cntrl = self->fCharsetProcs->fCntrl - FCodec_CNTRL_SBCS_USE_TRANS_ASCII_TABLE;
        lookup = cFCodec_SBCS_TransASCII_TableMap[cntrl].fDecodeLookup;
        while (in_src_bytes--) {
            c = *psrc++;
            if (c <= 0x7f) {
                if (c == 0) {
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                }
            } else {
                if (lookup[c & 0x7f] == 0) {
                    psrc--; FCodec_SetUnmappingSrcForward(self, 1);
                    ret = FCodec_ERR_UNMAPPING; goto exit;
                }
            }
        }
    } else {
        SII_ASSERT(FCodec_SBCS_AS_USE_NO_TRANS_ASCII_TABLE(self));
        cntrl = self->fCharsetProcs->fCntrl - FCodec_CNTRL_SBCS_USE_NO_TRANS_ASCII_TABLE;
        lookup = cFCodec_SBCS_NoTransASCII_TableMap[cntrl].fDecodeLookup;
        while (in_src_bytes--) {
            c = *psrc++;
            if (c == 0) {
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            } else {
                if (lookup[c] == 0) {
                    psrc--; FCodec_SetUnmappingSrcForward(self, 1);
                    ret = FCodec_ERR_UNMAPPING; goto exit;
                }
            }
        }
    }
exit:
    *inout_dst += (psrc - *inout_src);
    *inout_src = psrc;
    return ret;
}

sii_int
FCodec_DecodeR_SBCS(FCodec *self, sii_byte **inout_src, sii_int in_src_bytes, sii_wchar **inout_dst, sii_int in_dst_chars)
{
    sii_byte *psrc;
    sii_wchar *pdst;
    SII_ROM sii_wchar *lookup;
    sii_int c;
    sii_int cntrl, ret;

    psrc = *inout_src; pdst = *inout_dst;
    ret = FCodec_RET_OK;
    if (FCodec_SBCS_AS_ASCII(self)) {
        while (in_src_bytes--) {
            c = *psrc++;
            if (c > 0x7f) {
                psrc--; FCodec_SetUnmappingSrcForward(self, 1);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else {
                if (in_dst_chars-- >= 1) {
                    *pdst++ = sii_reint_cast(sii_wchar, c);
                    if (c == 0) {
                        ret = FCodec_RET_FOUND_ZERO; goto exit;
                    }
                } else {
                    psrc--; ret = FCodec_ERR_FEW_DST; goto exit;
                }
            }
        }
    } else if (FCodec_SBCS_AS_ISO8859_1(self)) {
        while (in_src_bytes--) {
            c = *psrc++;
            if (0x80 <= c && c <= 0x9f) {
                psrc--; FCodec_SetUnmappingSrcForward(self, 1);
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else {
                if (in_dst_chars-- >= 1) {
                    *pdst++ = sii_reint_cast(sii_wchar, c);
                    if (c == 0) {
                        ret = FCodec_RET_FOUND_ZERO; goto exit;
                    }
                } else {
                    psrc--; ret = FCodec_ERR_FEW_DST; goto exit;
                }
            }
        }
    } else if (FCodec_SBCS_AS_USE_TRANS_ASCII_TABLE(self)) {
        cntrl = self->fCharsetProcs->fCntrl - FCodec_CNTRL_SBCS_USE_TRANS_ASCII_TABLE;
        lookup = cFCodec_SBCS_TransASCII_TableMap[cntrl].fDecodeLookup;
        while (in_src_bytes--) {
            c = *psrc++;
            if (in_dst_chars-- >= 1) {
                if (c <= 0x7f) {
                    *pdst++ = sii_reint_cast(sii_wchar, c);
                    if (c == 0) {
                        ret = FCodec_RET_FOUND_ZERO; goto exit;
                    }
                } else {
                    c = lookup[c & 0x7f];
                    if (c == 0) {
                        psrc--; FCodec_SetUnmappingSrcForward(self, 1);
                        ret = FCodec_ERR_UNMAPPING; goto exit;
                    }
                    *pdst++ = sii_reint_cast(sii_wchar, c);
                }
            } else {
                psrc--; ret = FCodec_ERR_FEW_DST; goto exit;
            }
        }
    } else {
        SII_ASSERT(FCodec_SBCS_AS_USE_NO_TRANS_ASCII_TABLE(self));
        cntrl = self->fCharsetProcs->fCntrl - FCodec_CNTRL_SBCS_USE_NO_TRANS_ASCII_TABLE;
        lookup = cFCodec_SBCS_NoTransASCII_TableMap[cntrl].fDecodeLookup;
        while (in_src_bytes--) {
            c = *psrc++;
            if (in_dst_chars-- >= 1) {
                if (c == 0) {
                    *pdst++ = sii_reint_cast(sii_wchar, c);
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                } else {
                    c = lookup[c];
                    if (c == 0) {
                        psrc--; FCodec_SetUnmappingSrcForward(self, 1);
                        ret = FCodec_ERR_UNMAPPING; goto exit;
                    }
                    *pdst++ = sii_reint_cast(sii_wchar, c);
                }
            } else {
                psrc--; ret = FCodec_ERR_FEW_DST; goto exit;
            }
        }
    }
exit:
    *inout_src = psrc;
    *inout_dst = pdst;
    return ret;
}

sii_int
FCodec_EncodeP_SBCS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst)
{
    sii_wchar *psrc;
    sii_int wc;
    SII_ROM FCodec_SBCS_HashCell *hash;
    sii_int cntrl, mask, i, ret;

    wc = 0; /* just to avoid compiler warning */
	psrc = *inout_src;
    ret = FCodec_RET_OK;
    if (FCodec_SBCS_AS_ASCII(self)) {
        while (in_src_chars--) {
            wc = *psrc++;
            if (wc > 0x7f) {
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else if (wc == 0) {
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        }
    } else if (FCodec_SBCS_AS_ISO8859_1(self)) {
        while (in_src_chars--) {
            wc = *psrc++;
            if (wc > 0xff || (0x80 <= wc && wc <= 0x9f)) {
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else if (wc == 0) {
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
        }
    } else if (FCodec_SBCS_AS_USE_TRANS_ASCII_TABLE(self)) {
        cntrl = self->fCharsetProcs->fCntrl - FCodec_CNTRL_SBCS_USE_TRANS_ASCII_TABLE;
        hash = cFCodec_SBCS_TransASCII_TableMap[cntrl].fEncodeHash;
        mask = cFCodec_SBCS_TransASCII_TableMap[cntrl].fEncodeHashMask;
        while (in_src_chars--) {
            wc = *psrc++;
            if (wc <= 0x7f) {
                if (wc == 0) {
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                }
            } else {
                i = FCodec_SBCS_HashSearch(wc, hash, mask);
                if (i < 0) {
                    ret = FCodec_ERR_UNMAPPING; goto exit;
                }
            }
        }
    } else {
        SII_ASSERT(FCodec_SBCS_AS_USE_NO_TRANS_ASCII_TABLE(self));
        cntrl = self->fCharsetProcs->fCntrl - FCodec_CNTRL_SBCS_USE_NO_TRANS_ASCII_TABLE;
        hash = cFCodec_SBCS_NoTransASCII_TableMap[cntrl].fEncodeHash;
        mask = cFCodec_SBCS_NoTransASCII_TableMap[cntrl].fEncodeHashMask;
        while (in_src_chars--) {
            wc = *psrc++;
            if (wc == 0) {
                ret = FCodec_RET_FOUND_ZERO; goto exit;
            }
            i = FCodec_SBCS_HashSearch(wc, hash, mask);
            if (i < 0) {
                ret = FCodec_ERR_UNMAPPING; goto exit;
            }
        }
    }
exit:
    if (FCodec_ERROR(ret)) {
        if (ret == FCodec_ERR_UNMAPPING) {
            if (0xd800 <= wc && wc <= 0xdbff) {
                if (in_src_chars >= 1) {
                    wc = *psrc;
                    if (!(0xdc00 <= wc && wc <= 0xdfff)) {
                        ret = FCodec_ERR_ILLEGAL_SEQ;
                    } else {
                        FCodec_SetUnmappingSrcForward(self, 2);
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC;
                }
            } else {
                FCodec_SetUnmappingSrcForward(self, 1);
            }
        }
        psrc--;
    }
    *inout_dst += (psrc - *inout_src);
    *inout_src = psrc;
    return ret;
}

sii_int
FCodec_EncodeR_SBCS(FCodec *self, sii_wchar **inout_src, sii_int in_src_chars, sii_byte **inout_dst, sii_int in_dst_bytes)
{
    sii_wchar *psrc;
    sii_byte *pdst;
    sii_int wc;
    SII_ROM FCodec_SBCS_HashCell *hash;
    SII_ROM sii_byte *data;
    sii_int cntrl, mask, i, ret;

    wc = 0; /* just to avoid compiler warning */
    psrc = *inout_src; pdst = *inout_dst;
    ret = FCodec_RET_OK;
    if (FCodec_SBCS_AS_ASCII(self)) {
        while (in_src_chars--) {
            wc = *psrc++;
            if (wc > 0x7f) {
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else {
                if (in_dst_bytes-- >= 1) {
                    *pdst++ = sii_reint_cast(sii_byte, wc);
                    if (wc == 0) {
                        ret = FCodec_RET_FOUND_ZERO; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            }
        }
    } else if (FCodec_SBCS_AS_ISO8859_1(self)) {
        while (in_src_chars--) {
            wc = *psrc++;
            if (wc > 0xff || (0x80 <= wc && wc <= 0x9f)) {
                ret = FCodec_ERR_UNMAPPING; goto exit;
            } else {
                if (in_dst_bytes-- >= 1) {
                    *pdst++ = sii_reint_cast(sii_byte, wc);
                    if (wc == 0) {
                        ret = FCodec_RET_FOUND_ZERO; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            }
        }
    } else if (FCodec_SBCS_AS_USE_TRANS_ASCII_TABLE(self)) {
        cntrl = self->fCharsetProcs->fCntrl - FCodec_CNTRL_SBCS_USE_TRANS_ASCII_TABLE;
        hash = cFCodec_SBCS_TransASCII_TableMap[cntrl].fEncodeHash;
        mask = cFCodec_SBCS_TransASCII_TableMap[cntrl].fEncodeHashMask;
        data = cFCodec_SBCS_TransASCII_TableMap[cntrl].fEncodeData;
        while (in_src_chars--) {
            wc = *psrc++;
            if (wc <= 0x7f) {
                if (in_dst_bytes-- >= 1) {
                    *pdst++ = sii_reint_cast(sii_byte, wc);
                    if (wc == 0) {
                        ret = FCodec_RET_FOUND_ZERO; goto exit;
                    }
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            } else {
                i = FCodec_SBCS_HashSearch(wc, hash, mask);
                if (i < 0) {
                    ret = FCodec_ERR_UNMAPPING; goto exit;
                }
                if (in_dst_bytes-- >= 1) {
                    *pdst++ = data[i];
                } else {
                    ret = FCodec_ERR_FEW_DST; goto exit;
                }
            }
        }
    } else {
        SII_ASSERT(FCodec_SBCS_AS_USE_NO_TRANS_ASCII_TABLE(self));
        cntrl = self->fCharsetProcs->fCntrl - FCodec_CNTRL_SBCS_USE_NO_TRANS_ASCII_TABLE;
        hash = cFCodec_SBCS_NoTransASCII_TableMap[cntrl].fEncodeHash;
        mask = cFCodec_SBCS_NoTransASCII_TableMap[cntrl].fEncodeHashMask;
        data = cFCodec_SBCS_NoTransASCII_TableMap[cntrl].fEncodeData;
        while (in_src_chars--) {
            wc = *psrc++;
            if (in_dst_bytes-- >= 1) {
                if (wc == 0) {
                    *pdst++ = sii_reint_cast(sii_byte, wc);
                    ret = FCodec_RET_FOUND_ZERO; goto exit;
                }
                i = FCodec_SBCS_HashSearch(wc, hash, mask);
                if (i < 0) {
                    ret = FCodec_ERR_UNMAPPING; goto exit;
                }
                *pdst++ = data[i];
            } else {
                ret = FCodec_ERR_FEW_DST; goto exit;
            }
        }
    }
exit:
    if (FCodec_ERROR(ret)) {
        if (ret == FCodec_ERR_UNMAPPING) {
            if (0xd800 <= wc && wc <= 0xdbff) {
                if (in_src_chars >= 1) {
                    wc = *psrc;
                    if (!(0xdc00 <= wc && wc <= 0xdfff)) {
                        ret = FCodec_ERR_ILLEGAL_SEQ;
                    } else {
                        FCodec_SetUnmappingSrcForward(self, 2);
                    }
                } else {
                    ret = FCodec_ERR_FEW_SRC;
                }
            } else if (0xdc00 <= wc && wc <= 0xdfff) {
                ret = FCodec_ERR_ILLEGAL_SEQ;
            } else {
                FCodec_SetUnmappingSrcForward(self, 1);
            }
        }
        psrc--;
    }
    *inout_src = psrc;
    *inout_dst = pdst;
    return ret;
}
