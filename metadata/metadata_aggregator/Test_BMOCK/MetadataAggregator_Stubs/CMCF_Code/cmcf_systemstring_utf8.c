/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : SystemString
*  Task/Module Name    : CMCF
*  File Name           : cmcf_systemstring_utf8.c
*  Author              : Sairam G
*  Originated          : 15/10/2012
*
*  Description         : System string utf8 convert functions are realized in
*                        this file
*
******************************************************************************/

/* if SYSTEMSTRING_UTF8_SUPPORT disabled, then we dont have any code to compile in this file.
 * Because of empty object file, we are getting compilation error in STBS platform */
/* ANSI Includes */

/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdint.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

#ifdef SYSTEMSTRING_UTF8_SUPPORT

/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <assert.h>
#include <errno.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Inter Module Includes */
#include "systemstring.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"
#include "systemlang.h"

/* Intra Module Includes */
#include "systemstring_conv.h"
#include "systemstring_private.h"

extern bool g_support_shekel_mapping;
/*----------------------------------------*Functions*---------------------------------------------*/

/*@brief Unicode character set to UTF8*/
uint16_t SYSTEMSTRING_UCStoUTF8( uint8_t *str,uint32_t wc,uint16_t n)
{
    uint16_t count;

    if( wc < 0x80U)
    {
        count = 1U;
    }
    else if( wc < 0x800U)
    {
        count = 2U;
    }
    else if( wc < 0x10000U)
    {
        count = 3U;
    }
    else
    {
        return SYSTEMSTRING_ERR_INVALID;
    }

    if( n < count )
    {
        return SYSTEMSTRING_ERR_INVALID;
    }

    switch( count )
    {
        case 3:
                str[2] = (uint8_t)(0x80U | ( wc & 0x3fU));
                wc = wc >> 6U;
                wc |= 0x800U;
                str[1] = (uint8_t)(0x80U | ( wc & 0x3fU));
                wc = wc >> 6U;
                wc |= 0xc0U;
                str[0] = (uint8_t)wc;
                break;
        case 2:
                str[1] = (uint8_t)(0x80U | ( wc & 0x3fU));
                wc = wc >> 6U;
                wc |= 0xc0U;
                str[0] = (uint8_t)wc;
                break;
        case 1:
                str[0] = (uint8_t)wc;
                break;
        default:
                break;

    }
    return count;
}

/*@brief Convert UTF8 to Unicode in Plane-0( BMP), byte order is assumed as Little endian.*/
uint16_t SYSTEMSTRING_UTF8toUCS(uint32_t *pwc, const uint8_t *s, uint16_t n)
{
    uint8_t c = s[0];

    if (c < 0x80U)
    {
        *pwc = c;
        return 1U;
    }
    else if (c < 0xc2U)
    {
        return 1U;
    }
    else if (c < 0xe0U)
    {
        if (n < 2U)
        {
            return SYSTEMSTRING_ERR_NO_DATA;
        }
        if (!((s[1] ^ 0x80U) < 0x40U))
        {
            return SYSTEMSTRING_ERR_INVALID;
        }
        *pwc = (uint32_t)((((uint32_t)c & 0x1fU) << 6U)| ((uint32_t)s[1] ^ 0x80U));

        return 2U;
    }
    else if (c < 0xf0U)
    {
        if (n < 3U)
        {
            return SYSTEMSTRING_ERR_NO_DATA;
        }
        if (!(((s[1] ^ 0x80U) < 0x40U) && ((s[2] ^ 0x80U) < 0x40U)
            && ( ( c >= 0xe1U) || (s[1] >= 0xa0U ))))
        {
            return SYSTEMSTRING_ERR_INVALID;
        }
        *pwc = ( ((uint32_t)c & 0x0fU) << 12U)
           | ( ((uint32_t)s[1] ^ 0x80U) << 6U)
           |  ((uint32_t)s[2] ^ 0x80U);
        return 3U;
    }
    else
    {
        return SYSTEMSTRING_ERR_INVALID;
    }
}

/*@brief Get Count DVB Encodings to UTF8 format*/
bool     SYSTEMSTRING_GetBytesCountDVBtoUTF8(   const uint8_t *str,
                                            SYSTEMSTRING_Encoding curenc,
                                            uint16_t *byteLength )
{
    uint32_t ucs = 0U;
    uint16_t count;
    uint16_t rv ;
    uint16_t nbytes = 0U;
    pConvFunc pfunc = NULL;

    /*Get Byte count */
    /* Convert native encodings into UCS*/
    (void)SYSTEMSTRING_getmbtowcFuncPointer( &pfunc,curenc);
    if( pfunc != NULL )
    {
        for( count = 0U; count < *byteLength ; )
        {
            rv = pfunc(&ucs,&str[count],(uint16_t)(*byteLength - count));

		if((true==g_support_shekel_mapping)&&
			(((curenc==SYSTEMSTRING_ENCODING_ISO_6937_DVB)||(curenc==SYSTEMSTRING_ENCODING_ISO_8859_5)||
			(curenc==SYSTEMSTRING_ENCODING_ISO_8859_6)||(curenc==SYSTEMSTRING_ENCODING_ISO_8859_8))&&
			((uint16_t)ucs==DOLLAR_CURRENCY_CHARACTER)))
		{
			ucs=SHEKEL_CURRENCY_CHARACTER;
		}

            if ( (rv != SYSTEMSTRING_ERR_INVALID) && ( rv != SYSTEMSTRING_ERR_NO_DATA ))
            {
                if( ucs <= 0x7FU )
                {
                    nbytes += 1U;
                }
                else if (ucs < 0x800U)
                {
                    nbytes += 2U;
                }
                else if (ucs < 0x10000U)
                {
                    nbytes += 3U;
                }
                else
                {
                    /* misra */
                }
                count += rv;
            }
            else
            {
                if( rv == SYSTEMSTRING_ERR_NO_DATA )
                {
                    break;
                }
                count++;
            }
        }
        *byteLength = nbytes;
        return true;
    }
    return false;
}

/*@brief Get Count UTF8->UCS(plane-0)*/
static uint16_t SYSTEMSTRING_GetUtf8CharBytesCount(const uint8_t *s, uint16_t n)
{
    uint8_t c = s[0];
    if (c < 0x80U)
    {
        return 1U;
    }
    else if (c < 0xc2U)
    {
        return SYSTEMSTRING_ERR_INVALID;
    }
    else if (c < 0xe0U)
    {
        if (n < 2U)
        {
            return SYSTEMSTRING_ERR_NO_DATA;
        }
        if (!((s[1] ^ 0x80U) < 0x40U))
        {
            return SYSTEMSTRING_ERR_INVALID;
        }
        return 2U;
    }
    else if (c < 0xf0U)
    {
        if (n < 3U)
        {
            return SYSTEMSTRING_ERR_NO_DATA;
        }
        if (!(((s[1] ^ 0x80U) < 0x40U) && ((s[2] ^ 0x80U) < 0x40U)
            && ((c >= 0xe1U) || (s[1] >= 0xa0U))))
        {
            return SYSTEMSTRING_ERR_INVALID;
        }
        return 3U;
    }
    else
    {
        return SYSTEMSTRING_ERR_INVALID;
    }
}

/*@brief UTF8 to UTF16/UCS count*/
bool SYSTEMSTRING_GetBytesCountUTF8toUCS(const uint8_t *pstr,uint16_t *byteLen)
{
    uint16_t tmpLen = 0U;
    uint16_t byte_index = 0U;
    uint16_t rv;

    for( byte_index = 0U ; byte_index < *byteLen ; )
    {
        rv = SYSTEMSTRING_GetUtf8CharBytesCount( (pstr + byte_index ),(uint16_t)(*byteLen - byte_index) );
        if( ( rv != SYSTEMSTRING_ERR_INVALID ) && (rv != SYSTEMSTRING_ERR_NO_DATA ))
        {
            byte_index += rv;
            tmpLen++;
        }
        else
        {
            if( rv == SYSTEMSTRING_ERR_NO_DATA )
            {
                break;
            }
            byte_index++;
        }
    }
    *byteLen = (tmpLen * 2U);
    return true;
}


/*@brief Convert to UTF8 format.*/
bool SYSTEMSTRING_ConvertToUTF8(    uint8_t *dest,
                                    const uint8_t *src,
                                    uint16_t maxLength,
                                    uint16_t byteLen,
                                    uint32_t *actualLength,
                                    SYSTEMSTRING_Encoding curenc
                                )
{
    pConvFunc funcptr = NULL ;
    uint16_t sIndex = 0U;
    uint16_t dIndex = 0U;
    uint16_t rv1 = 0U,rv2 = 0U;
    uint32_t wc;
    uint16_t srcbytes = 0U , destbytes = 0U;

    /*Get Conversion function pointer*/
    (void )SYSTEMSTRING_getmbtowcFuncPointer(&funcptr,curenc);
    if( funcptr == NULL )
    {
        return false;
    }

    srcbytes = byteLen;
    destbytes = maxLength;
    /*In while loop we will just get corresponding Unicode character
     * and convert it to UTF8 format. UCS should be in BMP(plane-0)*/
    while(( sIndex < byteLen) && (dIndex < maxLength))
    {
        /*In case some invalid characters occur we just ignore them, No error reporting.*/
        rv1 = (*funcptr)(&wc,&src[sIndex],srcbytes);

		if((true==g_support_shekel_mapping)&&
			(((curenc==SYSTEMSTRING_ENCODING_ISO_6937_DVB)||(curenc==SYSTEMSTRING_ENCODING_ISO_8859_5)||
			(curenc==SYSTEMSTRING_ENCODING_ISO_8859_6)||(curenc==SYSTEMSTRING_ENCODING_ISO_8859_8))&&
			((uint16_t)wc==DOLLAR_CURRENCY_CHARACTER)))
		{
			wc=SHEKEL_CURRENCY_CHARACTER;
		}

        if( ( rv1 != SYSTEMSTRING_ERR_INVALID ) &&  (rv1 != SYSTEMSTRING_ERR_NO_DATA ))
        {
            sIndex += rv1;
            rv2 = SYSTEMSTRING_UCStoUTF8(&dest[dIndex],wc,destbytes);
            if((rv2 != SYSTEMSTRING_ERR_INVALID ) && ( rv2 != SYSTEMSTRING_ERR_NO_DATA))
            {
                dIndex += rv2;
            }
            else
            {
                if( rv2 == SYSTEMSTRING_ERR_NO_DATA)
                {
                    break;
                }
            }
        }
        else
        {
            if( rv1 == SYSTEMSTRING_ERR_NO_DATA)
            {
                break;
            }
            sIndex++;
        }
        srcbytes = (byteLen - sIndex);
        destbytes = (maxLength - dIndex);
    }
    *actualLength = dIndex;
    return true;
}

/*@brief Convert UTF-8 encoded characters to ISO 8859-1(Latin1) characters.
UTF8 single byte characters (the first 128) map directly to ASCII characters.
Multi-byte characters need to be decoded into single byte characters - this can only be done up to
character 0xff for ISO_8859_1 :
http://en.wikipedia.org/wiki/UTF-8#Description
http://en.wikipedia.org/wiki/ISO/IEC_8859-1
To find the matches and the required conversion : http://www.unicode.org/charts/
*/
bool SYSTEMSTRING_ConvertUTF8ToLatin1(	uint8_t *dest,
									const uint8_t *src,
									uint16_t maxLength,
									uint16_t byteLen,
									uint32_t *actualLength
									)
{
    uint32_t i=0U, j=0U;

    for(i=0U; i< byteLen; i++)
    {
        /*UTF8 single byte characters less than 128 map to ASCII characters*/
        if(src[i]<0x80U)
        {
            dest[j++] = src[i];
        }
        /*UTF8 - 3 byte and 4 byte characters cannot be mapped to the Latin1 character set*/
        else if((src[i]<0xC2U) || (src[i]>0xC3U))
        {
            return false;
        }
        /*UTF8 - 2 byte characters with the format 110000xx 10xxxxxx can only be mapped to Latin1 character set*/
        else
        {
            dest[j++] = ((uint8_t)(((uint8_t)(src[i] & 0x03U)) << 6)|(uint8_t)(src[i+1U] & 0x3FU));
            i++;
        }
    }

    *actualLength = (j<maxLength)?j:maxLength;
    return true;
}

/*@brief UTF8 to Latin1 conversion count*/
bool SYSTEMSTRING_GetBytesCountUTF8ToLatin1(const uint8_t *pstr,uint32_t *byteLen)
{
    uint32_t i=0U, count=0U;

    for(i=0U; i< *byteLen; i++)
    {
        if(pstr[i]<0x80U)
        {
            count++;
        }
        else if((pstr[i]<0xC2U) || (pstr[i]>0xC3U))
        {
            return false;
        }
        else
        {
            count++;
            i++;
        }
    }

    *byteLen = count;
    return true;
}

#endif /* SYSTEMSTRING_UTF8_SUPPORT */

