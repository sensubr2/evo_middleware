/*****************************************************************************
 *
 *  tsstring.c - Implements TsString class.
 *
 *  Copyright (C) 2005, 2008, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsstring.h"

#define TS_UCHAR_NULL               (0)             /* NULL indicates end of string */
#define TS_UCHAR_TOP_OF_BASIC_LATIN (0x0000007F)    /* Highest value in Basic Latin block */
#define TS_UCHAR_TOP_OF_BMP         (0x0000FFFF)    /* Highest value in basic multilingual plane */
#define TS_UCHAR_INVALID_VALUE      (0x0000FFFF)    /* Used to indicate an invalid value */
#define TS_STRING_SIZE_LIMIT        (0x0000FFFF)

#define IS_NOT_HIGH_SURROGATE(c) (c < 0xd800 || c > 0xdbff)

#define TS_STRING_SET_FLAG(s, flag) TS_SET_FLAG(s->properties, flag)
#define TS_STRING_GET_FLAG(s, flag) TS_GET_FLAG(s->properties, flag)


/*****************************************************************************
 * 
 * Constants and macros to convert from UTF-32 to UTF-16
 * using simple form described at: http://unicode.org/faq/utf_bom.html
 */
TS_CONST TsInt32 TS_LEAD_OFFSET = 0xD800 - (0x10000 >> 10);
TS_CONST TsInt32 TS_SURROGATE_OFFSET = 0x10000 - (0xD800 << 10) - 0xDC00;

#define TS_UTF32_TO_UTF16_LEAD(codepoint)  ((TsInt16)(TS_LEAD_OFFSET + (codepoint >> 10)))
#define TS_UTF32_TO_UTF16_TRAIL(codepoint) ((TsInt16)(0xDC00 + (codepoint & 0x3FF)))



static TsUInt32
getCharNoDecode_UTF8(TS_CONST TsString *s, TsInt32 index)
{
    TsUInt8 *d;

    TS_ASSERT(s != NULL);
    if (s == NULL || index < 0 || index >= s->nChars)
        return(TS_UCHAR_INVALID_VALUE);

    d = s->data;
    return(d[index]);
}

static TsUInt32
getCharNoDecode_UTF16(TS_CONST TsString *s, TsInt32 index)
{
    TsUInt16 *d;

    TS_ASSERT(s != NULL);
    if (s == NULL || index < 0 || index >= s->nChars)
        return(TS_UCHAR_INVALID_VALUE);

    d = s->data;
    return(d[index]);
}

static TsUInt32
getCharNoDecode_UTF32(TS_CONST TsString *s, TsInt32 index)
{
    TsUInt32 *d;

    TS_ASSERT(s != NULL);
    if (s == NULL || index < 0 || index >= s->nChars)
        return(TS_UCHAR_INVALID_VALUE);

    d = s->data;
    return(d[index]);
}

TsUInt32
getCharDecode(TsString *s, TsInt32 index)
{
    TsInt32 consumed;
    TsUInt32 value;
    TsInt32 i;
    TsInt32 startIndex;
    TsUInt8 *d;

    TS_ASSERT(s != NULL);
    if (s == NULL || index < 0 || index >= s->nChars)
        return(TS_UCHAR_INVALID_VALUE);

    if (s->encoding == TS_UTF8)
    {
        if (!TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
        {
            d = (TsUInt8*)s->data;
            value = d[index];
        }
        else
        {
            consumed = 0;
            value = TS_UCHAR_INVALID_VALUE;

            if (index < s->cacheIndex)
            {
                startIndex = 0;
                d = (TsUInt8 *)s->data;
            }
            else
            {
                startIndex = s->cacheIndex;
                d = (TsUInt8 *)s->cache;
            }

            for (i=startIndex; i<=index; i++)
            {
                value = TsUniEnc_decodeUTF8(d, s->nUnits-consumed, &consumed);
                d += consumed;
            }
        }

        s->cache = d;
        s->cacheIndex = ++index;
        if (index >= s->nChars)
        {
            s->cache = s->data;
            s->cacheIndex = 0;
        }
    }
    else  if (s->encoding == TS_UTF16)
    {
        TsUInt16 *d16;

        if (!TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
        {
            d16 = (TsUInt16 *)s->data;
            value = d16[index];
        }
        else
        {
            consumed = 0;
            value = TS_UCHAR_INVALID_VALUE;

            if ((s->cacheIndex == 0) || (index < s->cacheIndex))
            {
                startIndex = 0;
                d16 = (TsUInt16 *)s->data;
            }
            else
            {
                startIndex = s->cacheIndex;
                d16 = (TsUInt16 *)s->cache;
            }

            for (i=startIndex; i<=index; i++)
            {
                value = TsUniEnc_decodeUTF16(d16, s->nUnits-consumed, &consumed);
                d16 += consumed;
            }
        }

        s->cache = d16;
        s->cacheIndex = ++index;
        if (index >= s->nChars)
        {
            s->cache = s->data;
            s->cacheIndex = 0;
        }
    }
    else  if (s->encoding == TS_UTF32)
    {
        TsUInt32 *d32;
        d32 = (TsUInt32 *) s->data;
        value = d32[index];
    }
    else
    {
        d = (TsUInt8 *) s->data;
        value = d[index];
    }

    return (value);
}

static void
initLengths(TsString *s)
{
    TsInt32 length;
    TsInt32 nUnits;
    TsInt32 consumed;
    TsUInt32 value;

    s->getChar = getCharDecode;

    if (s->data == NULL)
    {
        s->nChars = 0;
        s->nUnits = 0;
        return;
    }

    length = 0;

    if (s->nUnits < 0)
        nUnits = TS_STRING_SIZE_LIMIT;
    else
        nUnits = s->nUnits;

    switch (s->encoding)
    {
    case TS_UTF8:
        {
            TsUInt8 *d;
            d = (TsUInt8 *) s->data;

            while (nUnits > 0)
            {
                value = *d;
                if (value == TS_UCHAR_NULL)
                    break;
                else if (value <= TS_UCHAR_TOP_OF_BASIC_LATIN)
                {
                    nUnits--;
                    length++;
                    d++;
                }
                else
                {
                    consumed = 0;
                    value = TsUniEnc_decodeUTF8(d, nUnits, &consumed);

                    d += consumed;
                    nUnits -= consumed;
                    length++;

                    if (consumed > 1)
                    {
                        TS_STRING_SET_FLAG(s, TS_STRING_DO_DECODE);
                        if (value > TS_UCHAR_TOP_OF_BMP)
                            s->nNonBMP++;
                    }
                    else if ((value == TS_REPLACEMENT_CHARACTER) && (consumed == 1))
                    {
                        /* indication of an invalid string, but the decode flag must still be set */
                        TS_STRING_SET_FLAG(s, TS_STRING_DO_DECODE);
                    }
                }

                /* Get derived layout properties (DLP) for this character and
                 * logically OR with flags to accumulate derived string properties */
                TS_STRING_SET_FLAG(s, TsDLP_getProperties(value));
            }

            s->nChars = length;
            s->nUnits = (TsInt32) (d - (TsUInt8 *)s->data);
        }

        if (!TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
        {
            s->getChar = (TsUInt32 (*)(TsString *, TsInt32))getCharNoDecode_UTF8;
        }

        break;

    case TS_UTF16:
        {
            TsUInt16 *d;
            d = (TsUInt16 *) s->data;

            while (nUnits > 0)
            {
                value = *d;
                if (value == TS_UCHAR_NULL)
                    break;
                else if ((value <= 0xd7ff) || (value >= 0xe000))
                {
                    nUnits--;
                    length++;
                    d++;
                }
                else
                {
                    consumed = 0;
                    value = TsUniEnc_decodeUTF16(d, nUnits, &consumed);

                    if (consumed > 1)
                    {
                        TS_STRING_SET_FLAG(s, TS_STRING_DO_DECODE);
                        if (value > TS_UCHAR_TOP_OF_BMP)
                            s->nNonBMP++;
                    }
                    else if ((value == TS_REPLACEMENT_CHARACTER) && (consumed == 1))
                    {
                        /* indication of an invalid string, but the decode flag must still be set */
                        TS_STRING_SET_FLAG(s, TS_STRING_DO_DECODE);
                    }

                    d += consumed;
                    nUnits -= consumed;
                    length++;
                }
                /* Get derived layout properties (DLP) for this character and
                 * logically OR with flags to accumulate derived string properties */
                TS_STRING_SET_FLAG(s, TsDLP_getProperties(value));
            }

            s->nChars = length;
            s->nUnits = (TsInt32) (d - (TsUInt16 *)s->data);
        }

        if (!TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
        {
            s->getChar = (TsUInt32 (*)(TsString *, TsInt32))getCharNoDecode_UTF16;
        }

        break;

    case TS_UTF32:
        {
            TsUInt32 *d;
            d = (TsUInt32 *) s->data;

            if (s->nUnits < 0)
            {
                while (nUnits-- > 0)
                {
                    value = *d++;

                    /* Get derived layout properties (DLP) for this character and
                    * logically OR with flags to accumulate derived string properties */
                    TS_STRING_SET_FLAG(s, TsDLP_getProperties(value));
                    if (value > TS_UCHAR_TOP_OF_BMP)
                    {
                        s->nNonBMP++;
                    }

                    else if (value == TS_UCHAR_NULL)
                    {
                        d--;
                        break;
                    }
                }

                s->nUnits = (TsInt32)(d - (TsUInt32 *)s->data);
                s->nChars = s->nUnits;
            }
            else
            {
                TsInt32 i;
                for (i=0; i<nUnits; i++)
                {
                    value = *d++;

                    /* Get derived layout properties (DLP) for this character and
                    * logically OR with flags to accumulate derived string properties */
                    TS_STRING_SET_FLAG(s, TsDLP_getProperties(value));

                    if (value > TS_UCHAR_TOP_OF_BMP)
                    {
                        s->nNonBMP++;
                    }
                }
                s->nChars = nUnits;
                s->nUnits = nUnits;
            }
        }
        if (!TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
        {
            s->getChar = (TsUInt32 (*)(TsString *, TsInt32))getCharNoDecode_UTF32;
        }

        break;
    default:
        {
            TsInt32 i;
            TsUInt8 *d;
            d = (TsUInt8 *) s->data;

            /* Treat all other encodings as ASCII */
            if (s->nUnits < 0)
            {
                s->nChars = (TsInt32)TS_STRLEN((char *)s->data);
                s->nUnits = s->nChars;
            }
            else
            {
                s->nChars = nUnits;
                s->nUnits = nUnits;
            }

            for (i = s->nUnits; i != 0; i--)
            {
                value = (TsUInt32)*d++;

                /* Get derived layout properties (DLP) for this character and
                 * logically OR with flags to accumulate derived string properties */
                TS_STRING_SET_FLAG(s, TsDLP_getProperties(value));
            }
        }
        if (!TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
        {
            s->getChar = (TsUInt32 (*)(TsString *, TsInt32))getCharNoDecode_UTF8;
        }

        break;
    }
}


static TsResult
setCapacity(TsString *s, TsInt32 capacity)
{
    void *newData;

    TS_SET_MEMSTR(s->memMgr, "TsString - setCapcity");
    newData = TsMemMgr_realloc(s->memMgr, s->data, sizeof(TsUInt16) * capacity);
    TS_CLEAR_MEMSTR(s->memMgr);

    if (newData == NULL)
    {
        return (TS_ERR_REALLOC_FAIL);
    }

    s->data = newData;
    s->capacity = capacity;

    return(TS_OK);
}


/* lint +fpn  *//* be sure to check for NULL pointer issues in exported functions  */


TsString *
TsString_newex(TsMemMgr *memMgr)
{
    TsString *s;

    TS_SET_MEMSTR(memMgr, "TsString_newex");
    s = TsMemMgr_malloc(memMgr, sizeof(TsString));
    TS_CLEAR_MEMSTR(memMgr);

    if (s != NULL)
    {
        s->memMgr = memMgr;

        TsString_init(s);
    }

    return (s);
}

TsString *
TsString_new(void)
{
    return(TsString_newex(NULL));
}

void
TsString_delete(TsString *s)
{
    if (s != NULL)
    {
        TsMemMgr *memMgr;

        memMgr = s->memMgr;

        TS_SET_MEMSTR(memMgr, "TsString_delete");
        TsString_done(s);
        TsMemMgr_free(memMgr, s);
        TS_CLEAR_MEMSTR(memMgr);
    }
}

TsResult
TsString_init(void *object)
{
    TsString *s;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(object);

    s = (TsString *)object;

    /* Reset everything except the memory manager */
    s->properties = 0;
    s->nChars = 0;
    s->nNonBMP = 0;
    s->capacity = 0;
    s->cacheIndex = 0;
    s->nUnits = 0;
    s->encoding = TS_ENCODING_NOT_SPECIFIED;
    s->cache = NULL;
    s->data = NULL;

    s->getChar = getCharDecode;

    return (TS_OK);
}

TsResult
TsString_copy(void *objectDest, void *objectSrc)
{
    TsString *s, *d;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(objectDest);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(objectSrc);

    d = (TsString *)objectDest;
    s = (TsString *)objectSrc;

    *d = *s;

    if (TS_STRING_GET_FLAG(s, TS_STRING_IS_COPIED) && s->nUnits>0)
    {
        TsInt32 nBytes;

        nBytes = TsString_getNumBytes(s);
        TS_SET_MEMSTR(d->memMgr, "TsString_copy");
        d->data = TsMemMgr_malloc(d->memMgr, (TsSize)nBytes);
        TS_CLEAR_MEMSTR(d->memMgr);

        if (d->data == NULL) return (TS_ERR_MALLOC_FAIL);
        TS_MEMCPY(d->data, s->data, (TsSize)nBytes);
        d->capacity = s->nUnits;
    }
    return (TS_OK);
}

TsInt32
TsString_comp(void *objectOne, void *objectTwo)
{
    TsString *s1, *s2;
    TsSize encSize;

    TS_ASSERT(objectOne != NULL);
    TS_ASSERT(objectTwo != NULL);

    if (objectOne == NULL) return(-1);
    if (objectTwo == NULL) return(-1);

    s1 = (TsString *)objectOne;
    s2 = (TsString *)objectTwo;

    if (s1->nUnits != s2->nUnits)
        return (-1);
    else if (s1->encoding != s2->encoding)
        return (-1);

    encSize = 1;
    if (s1->encoding == TS_UTF16)
        encSize = 2;
    else if (s1->encoding == TS_UTF32)
        encSize = 4;

    return (TS_MEMCMP(s1->data, s2->data, (TsSize)s1->nUnits * encSize));
}

void
TsString_done(void *object)
{
    TsString *s;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(object);

    s = (TsString *)object;

    if (TS_STRING_GET_FLAG(s, TS_STRING_IS_COPIED))
    {
        TS_STORE_MEMSTR(s->memMgr);
        TS_SET_MEMSTR(s->memMgr, "TsString_done");
        TsMemMgr_free(s->memMgr, s->data);
        TS_RESTORE_MEMSTR(s->memMgr);
    }

    TsString_init(s);
}

void
TsString_initByRef(TsString *s, void *data, TsInt32 nUnits, TsEncoding encoding)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(s);

    s->properties = 0;
    s->nChars = 0;
    s->nNonBMP = 0;
    s->capacity = 0;
    s->cacheIndex = 0;
    s->memMgr = NULL;
    s->getChar = NULL;
    s->nUnits = nUnits;
    s->encoding = encoding;
    s->cache = data;
    s->data = data;

    initLengths(s);
}

TsResult
TsString_set(TsString *s, void *data, TsInt32 nUnits, TsEncoding encoding)
{
    TsResult result;
    TsInt32 length;
    TsInt32 consumed;
    TsUInt32 value;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(s);

    /* Initialize members - but don't touch capacity, data or memMgr */
    s->properties = TS_STRING_IS_COPIED;
    s->nChars = 0;
    s->nUnits = 0;
    s->nNonBMP = 0;
    s->cacheIndex = 0;
    s->cache = NULL;
    s->encoding = TS_UTF16;
    s->getChar = (TsUInt32 (*)(TsString *, TsInt32))getCharNoDecode_UTF16;

    /* Handle NULL data */
    if (data == NULL) return(TS_OK);

    length = 0;
    switch (encoding)
    {
    case TS_UTF8:
        {
            TsUInt8 *d;
            TsUInt16 *a, *a0;

            /* Handle case where nUnits is negative, indicating that data is NULL terminated and real value of nUnits isn't yet known */
            if (nUnits < 0)
            {
                d  = (TsUInt8 *) data;
                nUnits = 0;
                do
                {
                    if (*d++ == TS_UCHAR_NULL) break;
                } while (nUnits++ < TS_STRING_SIZE_LIMIT);
            }

            /* Incoming data is UTF-8 so worst case required capacity of equivalent UTF-16 string is nUnits */
            if (nUnits> s->capacity)
            {
                result = setCapacity(s, nUnits);
                TS_CHECK_RESULT(result);
            }

            /* Loop through the data to check for NULL, compute length and determine properties */

            d  = (TsUInt8 *) data;
            a = a0 = (TsUInt16 *) s->data;

            while (nUnits > 0)
            {
                value = *d;
                if (value == TS_UCHAR_NULL)
                    break;
                else if (value <= TS_UCHAR_TOP_OF_BASIC_LATIN)
                {
                    nUnits--;
                    length++;
                    d++;
                    *a++ = (TsUInt16)value;
                }
                else
                {
                    value = TsUniEnc_decodeUTF8(d, nUnits, &consumed);

                    nUnits -= consumed;
                    length++;
                    d += consumed;

                    if (value <= TS_UCHAR_TOP_OF_BMP)
                    {
                        *a++ = (TsUInt16)value;
                    }
                    else
                    {
                        TS_STRING_SET_FLAG(s, TS_STRING_DO_DECODE);
                        s->nNonBMP++;

                        *a++ = TS_UTF32_TO_UTF16_LEAD(value);
                        *a++ = TS_UTF32_TO_UTF16_TRAIL(value);
                    }

                }

                /* Get derived layout properties (DLP) for this character and
                 * logically OR with flags to accumulate derived string properties */
                TS_STRING_SET_FLAG(s, TsDLP_getProperties(value));
            }

            s->nChars = length;
            s->nUnits = (TsInt32) (a - a0);
        }

        break;

    case TS_UTF16:
        {
            TsUInt16 *d, *a, *a0;

            /* Handle case where nUnits is negative, indicating that data is NULL terminated and real value of nUnits isn't yet known */
            if (nUnits < 0)
            {
                d  = (TsUInt16 *) data;
                nUnits = 0;
                do
                {
                    if (*d++ == TS_UCHAR_NULL) break;
                } while (nUnits++ < TS_STRING_SIZE_LIMIT);
            }

            /* Both string and data are UTF-16 so nUnits is the same, but still need to */
            /* loop through the data to check for NULL, compute length and determine properties */
            if (nUnits > s->capacity)
            {
                result = setCapacity(s, nUnits);
                TS_CHECK_RESULT(result);
            }

            d = (TsUInt16 *) data;
            a = a0 = (TsUInt16 *) s->data;

            while (nUnits > 0)
            {
                value = *d;
                if (value == TS_UCHAR_NULL)
                    break;
                else if ((value <= 0xd7ff) || (value >= 0xe000))
                {
                    nUnits--;
                    length++;
                    d++;
                    *a++ = (TsUInt16)value;
                }
                else
                {
                    value = TsUniEnc_decodeUTF16(d, nUnits, &consumed);

                    nUnits -= consumed;
                    length++;
                    *a++ = *d++;

                    if (consumed > 1)
                    {
                        TS_STRING_SET_FLAG(s, TS_STRING_DO_DECODE);
                        if (value > TS_UCHAR_TOP_OF_BMP)
                            s->nNonBMP++;
                        *a++ = *d++;
                    }
                }
                /* Get derived layout properties (DLP) for this character and
                 * logically OR with flags to accumulate derived string properties */
                TS_STRING_SET_FLAG(s, TsDLP_getProperties(value));
            }

            s->nChars = (TsInt32) length;
            s->nUnits = (TsInt32) (a - a0);
        }

        break;

    case TS_UTF32:
        {
            TsUInt32 *d;
            TsUInt16 *a, *a0;
            TsInt32 requiredCapacity;

            /* Handle case where nUnits is negative, indicating that data is NULL terminated and real value of nUnits isn't yet known */
            if (nUnits < 0)
            {
                d  = (TsUInt32 *) data;
                nUnits = 0;
                do
                {
                    if (*d++ == TS_UCHAR_NULL) break;
                } while (nUnits++ < TS_STRING_SIZE_LIMIT);
            }

            /* Incoming data is UTF-32 so worst case required capacity of equivalent UTF-16 string is 2 * nUnits */
            requiredCapacity = 2*nUnits;
            if (requiredCapacity > s->capacity)
            {
                result = setCapacity(s, requiredCapacity);
                TS_CHECK_RESULT(result);
            }

            d = (TsUInt32 *) data;
            a = a0 = (TsUInt16 *) s->data;

            while (nUnits-- > 0)
            {
                value = *d++;

                if (value == TS_UCHAR_NULL) 
                {
                    break;
                }
                else if (value <= TS_UCHAR_TOP_OF_BMP)
                {
                    length++;
                    *a++ = (TsUInt16)value;
                }
                else
                {
                    length ++;
                    *a++ = TS_UTF32_TO_UTF16_LEAD(value);
                    *a++ = TS_UTF32_TO_UTF16_TRAIL(value);

                    TS_STRING_SET_FLAG(s, TS_STRING_DO_DECODE);
                    s->nNonBMP++;

                }

                /* Get derived layout properties (DLP) for this character and
                * logically OR with flags to accumulate derived string properties */
                TS_STRING_SET_FLAG(s, TsDLP_getProperties(value));
            }

            s->nChars = (TsInt32) length;
            s->nUnits = (TsInt32) (a - a0);
        }
        break;
    default:
        {
            TsInt32 i;
            TsUInt8 *d;
            TsUInt16 *a;

            /* Treat all other encodings as ASCII */
            if (nUnits < 0)
            {
                s->nChars = (TsInt32)TS_STRLEN((char *)data);
                s->nUnits = s->nChars;
                nUnits = s->nUnits;
            }
            else
            {
                s->nChars = nUnits;
                s->nUnits = nUnits;
            }

            /* Incoming data is ASCII so worst case required capacity of equivalent UTF-16 string is nUnits */
            if (nUnits > s->capacity)
            {
                result = setCapacity(s, nUnits);
                TS_CHECK_RESULT(result);
            }

            d = (TsUInt8 *) data;
            a = (TsUInt16 *) s->data;

            for (i = nUnits; i != 0; i--)
            {
                value = (TsUInt32)*d++;
                *a++ = (TsUInt16)value;

                /* Get derived layout properties (DLP) for this character and
                 * logically OR with flags to accumulate derived string properties */
                TS_STRING_SET_FLAG(s, TsDLP_getProperties(value));
            }
        }

        break;

    }

    if (TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
    {
        s->getChar = getCharDecode;
    }

    return(TS_OK);
}


TsResult
TsString_initByCopy(TsString *s, TsMemMgr *memMgr, void *data, TsInt32 nUnits, TsEncoding encoding)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(s);

    s->properties = 0;
    s->nChars = 0;
    s->nNonBMP = 0;
    s->capacity = 0;
    s->cacheIndex = 0;
    s->getChar = NULL;
    s->nUnits = 0;
    s->cache = NULL;
    s->data = NULL;

    s->encoding = TS_UTF16;
    s->memMgr = memMgr;

    TS_STRING_SET_FLAG(s, TS_STRING_IS_COPIED);

    if (data != NULL)
    {
        TsString newString;
        TsInt32 numInserted;

        TsString_initByRef(&newString, data, nUnits, encoding);
        if (newString.nChars != 0)
        {
            numInserted = TsString_insertString(s, &newString, 0);
            if (numInserted == 0)
                return (TS_ERR_REALLOC_FAIL);
        }
    }

    return (TS_OK);
}

TsInt32
TsString_removeChars(TsString *s, TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 nChars;
    TsInt32 si;
    TsInt32 ei;
    TsInt32 i;
    TsUInt16 value;
    TsUInt16 *d;
    TsUInt16 *dest;
    TsUInt16 *src;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s, 0);

    if (endIndex < startIndex)
        return 0;

    /* Only works if string is UTF-16, copied */
    if (!TS_STRING_GET_FLAG(s, TS_STRING_IS_COPIED) || s->encoding!=TS_UTF16) return (0);

    si = MAX(MIN(startIndex, endIndex), 0);
    ei = MIN(MAX(startIndex, endIndex), s->nChars - 1);

    nChars = ei - si + 1;

    if (!TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
    {
        /* Move the memory */
        if (ei+1  < s->nChars)
        {
            dest = ((TsUInt16*)s->data) + si;
            src =  ((TsUInt16*)s->data) + ei + 1;

            TS_MEMMOVE(dest, src, (s->nChars - si - nChars) * sizeof(TsUInt16));
        }

        s->nChars -= nChars;
        s->nUnits -= nChars;
    }
    else
    {
        TsInt32 unitsToMove;

        d = s->data;
        i = 0;
        while (i<si)
        {
            value = *d++;
            if (IS_NOT_HIGH_SURROGATE(value))
                i++;
        }
        dest = d;

        i = 0;
        while (i<nChars)
        {
            value = *d++;
            if (IS_NOT_HIGH_SURROGATE(value))
                i++;
            else
                s->nNonBMP--;
        }
        src = d;

        unitsToMove = s->nUnits - (src - (TsUInt16*)(s->data));

        if (unitsToMove > 0)
            TS_MEMMOVE(dest, src,  unitsToMove * sizeof(TsUInt16));

        s->nChars -= nChars;
        s->nUnits -= (TsInt32)(src - dest);
    }

    /* If no more characters then clear the properties except for IS_COPIED */
    if (s->nUnits <= 0)
    {
        s->properties &= TS_STRING_IS_COPIED;
    }

    return (nChars);
}

TsInt32
TsString_insertString(TsString *s, TsString *insert, TsInt32 insertIndex)
{
    TsInt32 i;
    TsInt32 nUnits;
    TsUInt16 *ip;
    TsUInt16 *dest;
    TsUInt32 value;
    TsInt32 insertUnits;

    static TS_CONST int grow = 10;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s, 0)

    if (insert == NULL) return(0);


    /* Only works if string 's' is UTF-16 and copied */
    /* The 'insert' string can be any supported encoding and copied or referenced */
    if (!TS_STRING_GET_FLAG(s, TS_STRING_IS_COPIED) || s->encoding!=TS_UTF16)
    {
        TS_PRINTF_DEBUG(("TsString_insertString used with incompatible string type. This string be UTF-16 and copied\n"));
        TS_ASSERT(0);
        return (0);
    }

    insertIndex = MIN(insertIndex, s->nChars);
    insertIndex = MAX(insertIndex, 0);

    /* Since 's' is UTF-16, the additional nUnits is the number
       of new characters plus the number of those characters that are nonBMP */
    insertUnits = insert->nChars + insert->nNonBMP;

    /* Add the number of inserted units to the original to get the new amount */
    nUnits = s->nUnits + insertUnits;

    /* Resize data if needed */
    if (nUnits > s->capacity)
    {
        void *newData;

        TS_SET_MEMSTR(s->memMgr, "TsString_insertString");
        newData = TsMemMgr_realloc(s->memMgr, s->data, sizeof(TsUInt16) * (nUnits + grow) );
        TS_CLEAR_MEMSTR(s->memMgr);

        if (newData == NULL)
        {
            return (0);
        }

        /* zero out the new part to prevent UMC reports from Purify on future copies */
        TS_MEMSET(((TsUInt16 *)newData) + nUnits, 0, sizeof(TsUInt16) * grow);
        
        s->data = newData;
        s->capacity = nUnits + grow;
    }

    /* This check prevents a Coverity FORWARD_NULL error. This condition could only
     * happen if s->capacity or nUnits were mismanaged by the calling routine. */
    if (s->data == NULL)
    {
        s->getChar = (TsUInt32 (*)(TsString *, TsInt32))getCharNoDecode_UTF16;
        return(0);
    }

    if (TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
    {
        ip = s->data;
        i = 0;
        while (i<insertIndex)
        {
            value = *ip++;
            if (IS_NOT_HIGH_SURROGATE(value))
                i++;
        }
        dest = ip + insertUnits;
        TS_MEMMOVE(dest, ip, (s->nUnits - (ip - (TsUInt16 *)s->data) ) * sizeof(TsUInt16));
    }
    else
    {
        ip = ((TsUInt16 *)s->data) + insertIndex;
            /* Move original data if needed */
        if (insertIndex < s->nChars)
        {
            dest = ip + insertUnits;
            TS_MEMMOVE(dest, ip, (s->nUnits - insertIndex) * sizeof(TsUInt16));
        }
    }

    /*lint --e{794} Suppress 'Conceivable use of null pointer 'insert' ' messages for this function.
      The NULL check in the TsString_getChar macro seems to cause the messages */

    for (i=0; i<insert->nChars; i++)
    {
        value = TsString_getChar(insert, i);
        if (value <= TS_UCHAR_TOP_OF_BMP)
        {
            *ip++ = (TsUInt16)value;
        }
        else
        {
            *ip++ = (TsUInt16)(((value-0x10000)>>10)+0xD800);
            *ip++ = (TsUInt16)(((value-0x10000)&0x3FF)+0xDC00);
            TS_STRING_SET_FLAG(s, TS_STRING_DO_DECODE);
        }
    }

    s->nUnits = nUnits;
    s->nNonBMP += insert->nNonBMP;
    s->nChars = s->nChars + insert->nChars;
    s->cache = s->data;
    s->cacheIndex = 0;
    /* OR in properties from inserted string, except for decoding, since
     * that has already been determined for the combined string */
    s->properties |= (insert->properties & (~TS_STRING_DO_DECODE));

    if (TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE))
        s->getChar = getCharDecode;
    else
        s->getChar = (TsUInt32 (*)(TsString *, TsInt32))getCharNoDecode_UTF16;

    return (insert->nChars);
}


TsInt32
TsString_length(TS_CONST TsString *s)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s, 0)

    return (s->nChars);
}

TsInt32
TsString_getNumUnits(TS_CONST TsString *s, TsInt32 nChars)
{
    TsInt32 consumed;
    TsInt32 nUnits;
    TsInt32 i;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s, 0)

    if (nChars == 0 || nChars == s->nChars)
        return(s->nUnits);
    else if (nChars > s->nChars)
        return(0);
    else if (TS_STRING_GET_FLAG(s, TS_STRING_DO_DECODE) == 0)
        return(nChars);

    switch (s->encoding)
    {
        case TS_UTF8:
        {
            TsUInt8 *d;

            consumed = 0;
            d = (TsUInt8 *)s->data;
            for (i=0; i<=nChars; i++)
            {
                TsUniEnc_decodeUTF8(d, s->nUnits-consumed, &consumed);
                d += consumed;
            }

            nUnits = (TsInt32)(d - ((TsUInt8 *)s->data));
            break;
        }

        case TS_UTF16:
        {
            TsUInt16 *d;

            consumed = 0;
            d = (TsUInt16 *)s->data;
            for (i=0; i<=nChars; i++)
            {
                TsUniEnc_decodeUTF16(d, s->nUnits-consumed, &consumed);
                d += consumed;
            }

            nUnits = (TsInt32)(d - ((TsUInt16 *)s->data));
            break;
        }
        default:
        {
            nUnits = s->nUnits;
            break;
        }
    }

    return(nUnits);
}

TsInt32
TsString_getNumBytes(TS_CONST TsString *s)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s, 0)

    switch (s->encoding)
    {
        case TS_UTF16:
            return ((TsInt32)((TsSize)s->nUnits * sizeof(TsUInt16)));
        case TS_UTF32:
            return ((TsInt32)((TsSize)s->nUnits * sizeof(TsUInt32)));
        default:
            return (s->nUnits);
    }
}

TsEncoding
TsString_getEncoding(TS_CONST TsString *s)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s, TS_ENCODING_NOT_SPECIFIED)

    return(s->encoding);
}


TsUInt32
TsString_getProperties(TS_CONST TsString *s)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s, 0)

    return(s->properties);
}

TsResult
TsString_getData(TS_CONST TsString *s, void **buf, TsInt32 *nUnits, TsEncoding *encoding, TsInt32 *length, TsUInt32 *properties)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(s);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(buf);

    *buf = s->data;

    /* Allow these arguments to be NULL - calling program might not need to use these values */
    if (nUnits != NULL)
        *nUnits = s->nUnits;

    if (encoding != NULL)
        *encoding = s->encoding;

    if (length != NULL)
        *length = s->nChars;

    if (properties != NULL)
        *properties = s->properties;

    return(TS_OK);
}



/*lint -fpn */ /* turn off checking for NULL pointer issues */
