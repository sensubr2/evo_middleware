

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
*  File Name           : cmcf_systemstring_base64.c
*  Author              : Sairam G
*  Originated          : 15/10/2012
*
*  Description         : System string base 64 convert functions are realized in
*                        this file
*
******************************************************************************/

/* if SYSTEMSTRING_BASE64_SUPPORT disabled, then we dont have any code to compile in this file.
 * Because of empty object file, we are getting compilation error in STBS platform */
/* ANSI Includes */

/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdint.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

#ifdef SYSTEMSTRING_BASE64_SUPPORT
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <assert.h>
#include <errno.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Inter Module Includes */
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"
#include "systemlang.h"

/* Intra Module Includes */
#include "systemstring.h"
#include "systemstring_conv.h"
#include "systemstring_private.h"
#include "systemstring_base64.h"


extern MEMMAN_API_MemoryPoolHandle *g_systemstring_pool_handle;

/*----------------------------------------*Functions*---------------------------------------------*/

/*!< @brief Get byte count required to store Base64 bytes of ASCII encoded characters. */
bool SYSTEMSTRING_GetBytesCountASCIIToBase64( uint32_t *bytelength)
{
    uint32_t l_bytelength = *bytelength;

    if((l_bytelength % 3U) != 0U)
    {
        l_bytelength = ((l_bytelength/3U) + 1U) * 4U;
    }

    else
    {
        l_bytelength = (l_bytelength/3U) * 4U;
    }
    *bytelength = l_bytelength;
    return true;
}


/*!< @brief Get byte count required to store ASCII bytes of Base64 encoded characters. */
bool SYSTEMSTRING_GetBytesCountBase64ToASCII( const uint8_t *src, uint32_t *bytelength)
{
    uint32_t l_bytelength = *bytelength;

    if(src[l_bytelength-1U] == (uint8_t)'=')
    {
        if(src[l_bytelength-2U] == (uint8_t)'=')
        {
            l_bytelength = (3U * ((l_bytelength/4U)-1U)) + 1U;
        }
        else
        {
            l_bytelength = (3U * ((l_bytelength/4U)-1U)) + 2U;
        }
    }
    else
    {
        l_bytelength = 3U * (l_bytelength/4U);
    }
    *bytelength = l_bytelength;
    return true;
}


/*!< @brief Convert from ASCII to Base64 encoded bytes */
void SYSTEMSTRING_ConvertASCIIToBase64(const uint8_t *src, uint8_t *des, uint16_t actualLen , uint32_t *bytelength)
{

    uint32_t i,j=0U;
    uint8_t byte1= 0U, byte2= 0U, byte3= 0U, byte4= 0U, byte5= 0U, byte6=0U, byte7=0U;
    uint32_t l_bytelength = actualLen;

    for(i=0U; i < l_bytelength; i+=3U)
    {
        byte1 = src[i];

        if((i+1U) < l_bytelength)
        {
            byte2 = src[i+1U];
        }
        else
        {
            byte2 = 0U;
        }

        if((i+2U) < l_bytelength)
        {
            byte3 = src[i+2U];
        }
        else
        {
            byte3 = 0U;
        }

        byte4 = byte1>>2;
        byte5 = ((uint8_t)(((uint8_t)(byte1 & 0x03U))<<4)|(uint8_t)(((uint8_t)byte2)>>4));
        byte6 = ((uint8_t)(((uint8_t)(byte2 & 0x0fU))<<2)|((uint8_t)(((uint8_t)byte3)>>6)));
        byte7 = byte3 & 0x3fU;

        des[j++] = EncodeToBase64(byte4);
        des[j++] = EncodeToBase64(byte5);

        if((i+1U) < l_bytelength)
        {
            des[j++] = EncodeToBase64(byte6);
        }
        else
        {
            des[j++] = (uint8_t)'=';
        }

        if((i+2U) < l_bytelength)
        {
            des[j++] = EncodeToBase64(byte7);
        }
        else
        {
            des[j++] = (uint8_t)'=';
        }
    }

    l_bytelength = j;

    *bytelength = l_bytelength;
}


/*!< @brief Generic function to convert from Base64 to Binary or ASCII encoded bytes */
void SYSTEMSTRING_ConvertGenericBase64ToBinary(const uint8_t *src, uint8_t *des, uint16_t actualLen, uint32_t *bytelength)
{

    uint32_t i,j=0U;
    uint8_t *bytes = NULL;
    uint8_t ascii1, ascii2, ascii3, ascii4;
    uint8_t byte1=0U, byte2=0U, byte3=0U, byte4=0U;
    uint32_t l_bytelength = actualLen;

    bytes = (uint8_t *) MEMMAN_API_AllocStaticP(g_systemstring_pool_handle, l_bytelength);

    if (bytes != NULL)
    {
        for(i=0U; i < l_bytelength; i++)
        {
            if(IsBase64(src[i]) == true)
            {
                bytes[j++] = src[i];
            }
        }

        j=0U;

        for(i=0U; i < l_bytelength; i+=4U)
        {
            ascii1 = bytes[i];
            ascii2 = bytes[i+1U];
            ascii3 = bytes[i+2U];
            ascii4 = bytes[i+3U];

            byte1 = DecodeToASCII(ascii1);
            byte2 = DecodeToASCII(ascii2);
            byte3 = DecodeToASCII(ascii3);
            byte4 = DecodeToASCII(ascii4);

            des[j++] = ((uint8_t)(((uint8_t)byte1)<<2)|(uint8_t)(((uint8_t)byte2)>>4));

            if(ascii3 != (uint8_t)'=')
            {
                des[j++] = ((uint8_t)(((uint8_t)(byte2 & 0x0fU))<<4)|(uint8_t)(((uint8_t)byte3)>>2));
            }

            if(ascii4 != (uint8_t)'=')
            {
                des[j++] = ((uint8_t)(((uint8_t)(byte3 & 0x03U))<<6)|(byte4));
            }

        }

        l_bytelength = j;

        *bytelength = l_bytelength;

        (void)MEMMAN_API_FreeStaticP(g_systemstring_pool_handle, bytes);

    }
}

/*!< @brief Convert from Base64 to ASCII encoded bytes */
void SYSTEMSTRING_ConvertBase64ToASCII(const uint8_t *src, uint8_t *des, uint16_t actualLen, uint32_t *bytelength)
{
    SYSTEMSTRING_ConvertGenericBase64ToBinary(src,des,actualLen,bytelength);
}

/*!< @brief Convert from Base64 to Binary encoded bytes */
void SYSTEMSTRING_ConvertBase64ToBinary(const uint8_t *src, uint8_t *des, uint16_t actualLen, uint32_t *bytelength)
{
    SYSTEMSTRING_ConvertGenericBase64ToBinary(src,des,actualLen,bytelength);
}

/*!< @brief convert byte to Base64*/
uint8_t EncodeToBase64(const uint8_t src)
{
    if(src < 26U)
    {
        return ((uint8_t)'A' + src);
    }

    if(src < 52U)
    {
        return ((uint8_t)'a' + (src - 26U));
    }

    if(src < 62U)
    {
        return ((uint8_t)'0' + (src - 52U));
    }

    if(src == 62U)
    {
        return ((uint8_t)'+');
    }

    return ((uint8_t)'/');
}


/*!< @brief convert byte to ASCII*/
uint8_t DecodeToASCII(const uint8_t src)
{
    if((src >= (uint8_t)'A') && (src <= (uint8_t)'Z'))
    {
        return (src - (uint8_t)'A');
    }

    if((src >= (uint8_t)'a') && (src <= (uint8_t)'z'))
    {
        return ((src - (uint8_t)'a') + 26U);
    }

    if((src >= (uint8_t)'0') && (src <= (uint8_t)'9'))
    {
        return ((src - (uint8_t)'0') + 52U);
    }

    if(src == (uint8_t)'+')
    {
        return 62U;
    }

    return 63U;
}


/*!< @brief check for valid Base64 characters*/
bool IsBase64(const uint8_t src)
{
    if(((src >= (uint8_t)'A') && (src <= (uint8_t)'Z'))||
        ((src >= (uint8_t)'a') && (src <= (uint8_t)'z'))||
        ((src >= (uint8_t)'0') && (src <= (uint8_t)'9'))||
        (src == (uint8_t)'+')||
        (src == (uint8_t)'/')||
        (src == (uint8_t)'='))
    {
        return true;
    }

    else
    {
        return false;
    }
}

#endif /* SYSTEMSTRING_BASE64_SUPPORT */

