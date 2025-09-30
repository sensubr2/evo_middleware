/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/



#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <assert.h>
#include <errno.h>

#include "systemstring.h"
#include <systemconfig.h>
#include <memman_api.h>
#include <diag_log.h>
#include <systemlang.h>
#include "systemstring_conv.h"
#include "systemstring_private.h"

extern bool support_shekel_mapping;
/*----------------------------------------*Functions*---------------------------------------------*/


#ifndef SYSTEMSTRING_REMOVE_UTF16_SUPPORT

/*@brief Convert Given string from current encoding to UTF16. */
bool    SYSTEMSTRING_ConvertToUTF16(    uint8_t *dest,
                                        const uint8_t *src,
                                        uint16_t maxLength,
                                        uint16_t byteLen,
                                        uint32_t *actualLength,
                                        SYSTEMSTRING_Encoding curenc
                                    )
{
    uint16_t rv;
    uint16_t dIndex = 0U,sIndex = 0U;
    uint32_t wc;
    uint16_t srcbytes = 0U;
    pConvFunc funcptr = NULL ;

    /*Get Conversion Function Pointer*/
    (void )SYSTEMSTRING_getmbtowcFuncPointer(&funcptr,curenc);
    if( funcptr == NULL )
    {
        return false;
    }
    srcbytes = byteLen;

    while( ( sIndex < byteLen) && ( dIndex < (maxLength - 1U)) )
    {
        rv = (*funcptr)(&wc,&src[sIndex],srcbytes);
		
		if((true==support_shekel_mapping)&&
			(((curenc==SYSTEMSTRING_ENCODING_ISO_6937_DVB)||(curenc==SYSTEMSTRING_ENCODING_ISO_8859_5)||
			(curenc==SYSTEMSTRING_ENCODING_ISO_8859_6)||(curenc==SYSTEMSTRING_ENCODING_ISO_8859_8))&&
			((uint16_t)wc==DOLLAR_CURRENCY_CHARACTER)))
		{
			wc=SHEKEL_CURRENCY_CHARACTER;
		}


        if( (rv != SYSTEMSTRING_ERR_INVALID) && (rv != SYSTEMSTRING_ERR_NO_DATA ) )
        {
            sIndex += rv;
            dest[dIndex++] = (uint8_t)((uint16_t)wc & 0xffU) ;
            dest[dIndex++] = (uint8_t)(((uint16_t)wc & 0xff00U) >> 8U);
        }
        else
        {
            if( rv == SYSTEMSTRING_ERR_NO_DATA )
            {
                break;
            }
            sIndex++;
        }
        srcbytes = (byteLen - sIndex);
    }
    *actualLength = dIndex;
    return true;
}

#endif /*SYSTEMSTRING_REMOVE_UTF16_SUPPORT*/

