/*****************************************************************************
 *
 *  tsunienc.c - Impelements Unicode encoding utilities
 *
 *  Copyright (C) 2003, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"
#include "tsunienc.h"


/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsUInt32
TsUniEnc_decodeUTF8(TS_CONST TsUInt8 *source, TsLength srclen, TsLength *consumed)
{
    TsInt32 code, shift, mval, m_code, m_shift, m_mval;
    TsUInt8 uc;
    TsUInt32 val;
    TsBool complete;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(source, 0);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(consumed, 0);

    m_code = m_shift = m_mval = val = 0;
    complete = FALSE;
    code = shift = mval = 0;
    *consumed = 0;

    while(complete == FALSE)
    {
        if (*consumed >= srclen)
        {
            TS_PRINTF_DEBUG(("UTF8 array is too short to decode next character!\n"));
            return(TS_REPLACEMENT_CHARACTER);
        }

        uc = *source++;
        (*consumed)++;

        if (m_shift == 0)
        {
            if (uc < 0x80)
            {
                val = uc;
                complete = TRUE;
            }
            else if (uc < 0xc0)
            {
                val = 0;
                complete = TRUE;
            }
            else if (uc < 0xe0)
            {
                shift = 6;
                code = (uc & 0x1f) << 6;
                mval = 0x80;
            }
            else if (uc < 0xf0)
            {
                shift = 12;
                code = (uc & 0x0f) << 12;
                mval = 0x800;
            }
            else if (uc < 0xf8)
            {
                shift = 18;
                code = (uc & 0x07) << 18;
                mval = 0x10000;
            }
            else if (uc < 0xfc)
            {
                shift = 24;
                code = (uc & 0x03) << 24;
                mval = 0x200000;
            }
            else if (uc < 0xfe)
            {
                shift = 30;
                code = (uc & 0x01) << 30;
                mval = 0x4000000;
            }
            else
            {
                val = 0;
                complete = TRUE;
            }
            m_code = code;
            m_shift = shift;
            m_mval = mval;
        }
        else if (uc < 0x80 || uc >= 0xc0)
        {
            val = 0;
            complete = TRUE;
        }
        else
        {
            m_shift -= 6;
            m_code |= (TsUInt32)(uc & 0x3f) << m_shift;
            if (m_shift == 0)
            {
                code = m_code;
                mval = m_mval;
                m_code = m_mval = 0;
                if (code < mval)
                    val = 0;
                else
                    val = (TsUInt32)code;
                complete = TRUE;
            }
        }
    }
    return(val);
}

TsUInt32
TsUniEnc_decodeUTF16(TS_CONST TsUInt16 *source, TsLength srclen, TsLength *consumed)
{
    TsUInt32 scalar;
    TsUInt16 v16;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(source, 0);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(consumed, 0);

    *consumed = 0;

    if (0 >= srclen)
    {
        return(TS_REPLACEMENT_CHARACTER);
    }
    v16 = *source++;
    (*consumed)++;

    if ((v16 <= 0xd7ff) || (v16 >= 0xe000))
    {
        scalar = v16;
    }
    else
    {
        TsUInt16 high, low;

        high = v16;
        if (high >= 0xdc00)
        {
            TS_PRINTF_DEBUG(("Low-surrogate code value in high-surrogate position!\n"));
            return(TS_REPLACEMENT_CHARACTER);
        }
        if (1 >= srclen)
        {
            TS_PRINTF_DEBUG(("Isolated high-surrogate code value!\n"));
            return (TS_REPLACEMENT_CHARACTER);
        }
        low = *source;
        if ((low <= 0xdbff) || (low >= 0xe000))
        {
            TS_PRINTF_DEBUG(("Invalid low-surrogate code value (value 0x%04x)!\n", low));
            return(TS_REPLACEMENT_CHARACTER);
        }
        (*consumed)++;

        scalar = ((high - 0xd800) * 0x400) + (low - 0xdc00) + 0x10000;
    }
    return(scalar);
}

TsLength
TsUniEnc_toUTF32(TsEncoding enc,
                 TS_CONST void *run, TsLength numread, void *dest, TsLength size)
{
    TsLength i, j;
    TsUInt32 *scalar;
    TsLength consumed;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(run, 0);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(dest, 0);

    consumed = 0;

    if (enc == TS_UTF8)
    {
        scalar = (TsUInt32 *)dest;

        for (i = 0, j = 0; (i < numread) && (j < size); j++, scalar++)
        {
            *scalar = TsUniEnc_decodeUTF8(&((TsUInt8 *)run)[i],
                                          numread - i, &consumed);
            i += consumed;
        }
        return(j);
    }
    else if (enc == TS_UTF16)
    {
        scalar = (TsUInt32 *)dest;

        for (i = 0, j = 0; (i < numread) && (j < size); j++, scalar++)
        {
            *scalar = TsUniEnc_decodeUTF16(&((TsUInt16 *)run)[i],
                                            numread - i, &consumed);
            i += consumed;
        }
        return(j);
    }
    else if (enc == TS_UTF32)
    {
        TsLength minimum;
        minimum = (numread < size) ? numread : size;
        TS_MEMCPY(dest, run, minimum * sizeof(TsUInt32));
        return(minimum);
    }
    else
    {
        /* problem */
        return(0);
    }
}

/*lint -fpn */ /* turn off checking for NULL pointer issues */
