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
*  File Name           : cmcf_systemstring_gb2312.c
*  Author              : Sairam G
*  Originated          : 31/01/2013
*
*  Description         : System string interface functions are realized in
*                        this file
*
******************************************************************************/

/* ANSI Includes */
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdint.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */
#ifdef SYSTEMSTRING_GB_2312_1980_SUPPORT
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Inter Module Includes */
#include "systemstring.h"
#include "systemconfig.h"

/* Intra Module Includes */
#include "systemstring_private.h"
#include "systemstring_conv.h"
#include "systemstring_gb2312.h"

extern bool g_support_shekel_mapping;

/******************************************************************************
 *  Function Name : SYSTEMSTRING_ConvertToGB2312
 *****************************************************************************/
 /*!
 *  \brief         This function converts any string to GB2312
 *
 *  \param[out]    dest - The destinaiton string
 *  \param[in]     src - the encoded string
 *  \param[in]     dest_buffer_length - the destination buffer length
 *  \param[in]     src_length - the source length
 *  \param[in]     string_length - the length of destination string
 *  \param[in]     src_encoding - the source encoding
 *
 *  \return        Returns the status of the request as bool.
 *                 posssible values are true if success / false if failure
 *
 *****************************************************************************/
bool SYSTEMSTRING_ConvertToGB2312(uint8_t *dest,
                                  const uint8_t *src,
                                  uint16_t dest_buffer_length,
                                  uint16_t src_length,
                                  uint32_t *string_length,
                                  SYSTEMSTRING_Encoding src_encoding)
{
    uint16_t bytes_read;
    uint16_t dest_index = 0U;
    uint16_t src_index = 0U;
    uint32_t wc;
    uint16_t src_bytes = 0U;
    pConvFunc func_ptr = NULL ;
    UNICODE_TO_GB2312_INDEX gb_idx = {0};
    uint16_t unicode_char  = 0;
    uint16_t dvb_length = 0;
    uint8_t unicode_page = 0;
    uint8_t character_byte = 0;
    uint8_t in_tab_settings = false;
    bool convert_flag = false;

    /*Get Conversion Function Pointer*/
    SYSTEMSTRING_getmbtowcFuncPointer(&func_ptr,src_encoding);
    if( func_ptr != NULL )
    {
        src_bytes = src_length;

        while( (src_index < src_length) && (dest_index < (dest_buffer_length - 1U)) )
        {
            bytes_read = (*func_ptr)(&wc,&src[src_index],src_bytes);

            if((true == g_support_shekel_mapping)&&
              (((src_encoding == SYSTEMSTRING_ENCODING_ISO_6937_DVB)||(src_encoding == SYSTEMSTRING_ENCODING_ISO_8859_5)||
                (src_encoding == SYSTEMSTRING_ENCODING_ISO_8859_6)||(src_encoding == SYSTEMSTRING_ENCODING_ISO_8859_8))&&
               ((uint16_t)wc == DOLLAR_CURRENCY_CHARACTER)))
            {
                wc = SHEKEL_CURRENCY_CHARACTER;
            }

            if((bytes_read != SYSTEMSTRING_ERR_INVALID) && (bytes_read != SYSTEMSTRING_ERR_NO_DATA))
            {
                src_index += bytes_read;

                unicode_page = (uint8_t)(((uint16_t)wc >> 8) & 0xFF);
                character_byte = (uint8_t)((uint16_t)wc & 0xFF);

                if((unicode_page == 0) && (character_byte < 0x80))
                {
                    dest[dest_index++] = character_byte;
                }
                else
                {
                    unicode_char = (uint16_t)(wc & 0xFFFF);

                    if ( unicode_char == 0xe08a || unicode_char == 0xe086 || unicode_char == 0xe087 ||
                         unicode_char == 0xe18b || unicode_char == 0xe18c || unicode_char == 0xe18d ||
                         unicode_char == 0xe18e || unicode_char == 0xe110 || unicode_char == 0xe111 || in_tab_settings == true)
                    {
                        /* Special Control character_bytes - copy 'as is', don't apply conversion rules */
                        dest[dest_index++] = unicode_page;
                        dest[dest_index++] = character_byte;

                        if (unicode_char == 0xe18c || unicode_char == 0xe18e)
                        {
                            in_tab_settings = (in_tab_settings == true) ? false : true;
                        }
                    }
                    else
                    {
                        gb_idx = unicode_to_gb2312_index[unicode_page];

                        if (((gb_idx.start != 0) || (gb_idx.end != 0)) && (gb_idx.end  >= character_byte))
                        {
                            /* Look up cross mapping between UCS2 and GB2312-80 */
                            if ((unicode_char = (unicode_to_gb2312_lookup[gb_idx.offset + (character_byte - gb_idx.start)])) != 0x00FF)
                            {
                                dest[dest_index++] = (uint8_t)((unicode_char >> 8) & 0xFF);
                                dest[dest_index++] = (uint8_t)(unicode_char & 0xFF);
                                dvb_length++;
                            }
                            else
                            {
                                dest[dest_index++] = character_byte;
                            }
                        }
                        else
                        {
                            dest[dest_index++] = character_byte;
                        }
                    }
                }
            }
            else
            {
                if(bytes_read == SYSTEMSTRING_ERR_NO_DATA)
                {
                    break;
                }
                src_index++;
            }
            src_bytes = (src_length - src_index);
        }
        *string_length = dest_index;
        convert_flag = true;
    }

    return convert_flag;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetBytesCountUTFtoGB2312
 *****************************************************************************/
 /*!
 *  \brief         This function converts any string to GB2312
 *
 *  \param[in]     src - the encoded string
 *  \param[in]     src_encoding - the source encoding
 *  \param[in/out] src_length - the source length / converted encoding length
 *
 *  \return        Returns the status of the request as bool.
 *                 posssible values are true if success / false if failure
 *
 *****************************************************************************/
bool SYSTEMSTRING_GetBytesCountUTFtoGB2312(const uint8_t *src,
                                           SYSTEMSTRING_Encoding src_encoding,
                                           uint16_t *src_length)
{
    uint16_t bytes_read;
    uint16_t dest_index = 0U;
    uint16_t src_index = 0U;
    uint32_t wc;
    uint16_t src_bytes = 0U;
    pConvFunc func_ptr = NULL ;
    UNICODE_TO_GB2312_INDEX gb_idx = {0};
    uint16_t unicode_char  = 0;
    uint16_t dvb_length = 0;
    uint8_t unicode_page = 0;
    uint8_t character_byte = 0;
    uint8_t in_tab_settings = false;
    bool convert_flag = false;

    /*Get Conversion Function Pointer*/
    SYSTEMSTRING_getmbtowcFuncPointer(&func_ptr,src_encoding);
    if(func_ptr != NULL)
    {
        src_bytes = *src_length;

        while((src_index < *src_length))
        {
            bytes_read = (*func_ptr)(&wc, &src[src_index], src_bytes);

            if((true == g_support_shekel_mapping)&&
              (((src_encoding == SYSTEMSTRING_ENCODING_ISO_6937_DVB)||(src_encoding == SYSTEMSTRING_ENCODING_ISO_8859_5)||
                (src_encoding == SYSTEMSTRING_ENCODING_ISO_8859_6)||(src_encoding == SYSTEMSTRING_ENCODING_ISO_8859_8))&&
               ((uint16_t)wc == DOLLAR_CURRENCY_CHARACTER)))
            {
                wc = SHEKEL_CURRENCY_CHARACTER;
            }

            if((bytes_read != SYSTEMSTRING_ERR_INVALID) && (bytes_read != SYSTEMSTRING_ERR_NO_DATA))
            {
                src_index += bytes_read;

                unicode_page = (uint8_t)(((uint16_t)wc >> 8) & 0xFF);
                character_byte = (uint8_t)((uint16_t)wc & 0xFF);

                if((unicode_page == 0) && (character_byte < 0x80))
                {
                    dest_index++;
                }
                else
                {
                    unicode_char = (uint16_t)(wc & 0xFFFF);

                    if ( unicode_char == 0xe08a || unicode_char == 0xe086 || unicode_char == 0xe087 ||
                         unicode_char == 0xe18b || unicode_char == 0xe18c || unicode_char == 0xe18d ||
                         unicode_char == 0xe18e || unicode_char == 0xe110 || unicode_char == 0xe111 || in_tab_settings == true)
                    {
                        /* Special Control character_bytes - copy 'as is', don't apply conversion rules */
                        dest_index++;
                        dest_index++;

                        if (unicode_char == 0xe18c || unicode_char == 0xe18e)
                        {
                            in_tab_settings = (in_tab_settings == true) ? false : true;
                        }
                    }
                    else
                    {
                        gb_idx = unicode_to_gb2312_index[unicode_page];

                        if (((gb_idx.start != 0) || (gb_idx.end != 0)) && (gb_idx.end  >= character_byte))
                        {
                            /* Look up cross mapping between UCS2 and GB2312-80 */
                            if ((unicode_char = (unicode_to_gb2312_lookup[gb_idx.offset + (character_byte - gb_idx.start)])) != 0x00FF)
                            {
                                dest_index++;
                                dest_index++;
                                dvb_length++;
                            }
                            else
                            {
                                dest_index++;
                            }
                        }
                        else
                        {
                            dest_index++;
                        }
                    }
                }
            }
            else
            {
                if(bytes_read == SYSTEMSTRING_ERR_NO_DATA)
                {
                    break;
                }
                src_index++;
            }
            src_bytes = (*src_length - src_index);
        }
        *src_length = dest_index;
        convert_flag = true;
    }

    return convert_flag;
}

/*!< @brief Convert GB2312 to unicode */
uint16_t SYSTEMSTRING_gb2312_touni(uint32_t *punc, const uint8_t *str, uint16_t n)
{
    uint8_t     uc1           = 0;
    uint8_t     uc2           = 0;
    uint16_t    index_l       = 0;
    uint16_t    count         = 0;
    uint8_t     in_tab_settings = false;
    uint8_t     c1 = str[0];
    uint16_t    wc = 0xfffdU;

    int gb2312_char = (*(str + index_l) << 8) | *(str + index_l + 1);
    int unicode_char;

    if ( gb2312_char == 0xe08a || gb2312_char == 0xe086 || gb2312_char == 0xe087 ||
         gb2312_char == 0xe18b || gb2312_char == 0xe18c || gb2312_char == 0xe18d ||
         gb2312_char == 0xe18e || gb2312_char == 0xe110 || gb2312_char == 0xe111 || in_tab_settings == true)
    {
        /* Special Control Characters - copy 'as is', don't apply conversion rules */
        uc1 = gb2312_char >> 8;
        uc2 = gb2312_char;
        if (gb2312_char == 0xe18c || gb2312_char == 0xe18e)
        {
            in_tab_settings = (in_tab_settings == true) ? false : true;
        }
    }
    else
    {
        /* Map from GB2312-80(EUC) to GB2312-80(HEX) */
        gb2312_char -= 0x8080;

        /* Look up cross mapping between GB2312-80 and UCS2 */
        if ((unicode_char = (gb2312_unicode_lookup[gb2312_char - FIRST_GB2312_CHAR])) != 0xff)
        {
            uc1 = unicode_char >> 8;
            uc2 = unicode_char;
        }
        else
        {
            /* GB2312-80 EUC-CHI has single byte ASCII equivalents */
            uc1 = 0;
            uc2 = gb2312_char & 0xff;
        }
    }

    wc = (uint32_t)((uint16_t)uc1 << 8);
    wc |= (uint32_t)uc2;

    if (wc != 0xfffdU)
    {
        *punc = (uint32_t)wc;
        return 2U;
    }

    return SYSTEMSTRING_ERR_NO_DATA;
}

#endif /* SYSTEMSTRING_GB_2312_1980_SUPPORT */

