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
*  File Name           : cmcf_systemstring_private.c
*  Author              : Sairam G
*  Originated          : 15/10/2012
*
*  Description         : System string interface functions are realized in
*                        this file
*
******************************************************************************/

/* ANSI Includes */
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Inter Module Includes */
#include "systemstring.h"
#include "systemconfig.h"
#include "memman_api.h"

/* Intra Module Includes */
#include "systemstring_private.h"
#include "systemstring_conv.h"

/* \brief
   Encodings LookUP Table, values corresponds to SYSTEMSTRING_Encodings enumeration.
*/
static uint8_t const f_encoding_lookUp_table[2][22] = {
                    {0U,5U,6U,7U,8U,9U,10U,11U,12U,13U,14U,15U,0U,17U,18U,19U,20U,0U,0U,0U,0U,0U},
                    {0U,9U,10U,11U,12U,13U,14U,15U,16U,17U,18U,19U,0U,0U,0U,0U,0U,20U,23U,24U,21U,22U}
                };


extern MEMMAN_API_MemoryPoolHandle *g_systemstring_pool_handle;

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetEncodingFromString
 *****************************************************************************/
 /*!
 *  \brief         This function retrieves encoding from the given string
 *
 *  \param[in]     string - the encoded string
 *  \param[out]    encoding - The encoding of the string passed
 *
 *  \return        Returns the status of the request as bool.
 *                 posssible values are true if success / false if failure
 *
 *****************************************************************************/
bool SYSTEMSTRING_GetEncodingFromString(const uint8_t         *string,
                                         SYSTEMSTRING_Encoding *encoding)
{
    uint8_t encoding_index  = 0U;
    bool    is_encoding_found = true;

    if( 0x10U == string[0] )
    {
        if(( string[2] <= 0x0FU ) && ( string[2] > 0x0U ) )
        {
            encoding_index = (uint8_t)string[2];
            *encoding = (SYSTEMSTRING_Encoding)f_encoding_lookUp_table[0][encoding_index];
        }
    }
    else if ( 0x20U <=  string[0] )
    {
        *encoding = SYSTEMSTRING_ENCODING_ISO_6937_DVB;
    }
    else if ( (string[0] < 0x16U) && (string[0] > 0x00U ))
    {
        if( !((string[0] >= 0x0cU) && (string[0] <= 0x0fU)) )
        {
            encoding_index = string[0];
            *encoding = (SYSTEMSTRING_Encoding)f_encoding_lookUp_table[1][encoding_index];
        }
    }
    else
    {
        is_encoding_found = false;
    }

    if(*encoding == SYSTEMSTRING_ENCODING_DVB)
    {
        is_encoding_found = false;
    }

    return is_encoding_found;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetBytesCount
 *****************************************************************************/
 /*!
 *  \brief         This function retrieves the length of the string base don the encoding
 *
 *  \param[in]     string - the encoded string
 *  \param[in]     current_encoding - The encoding of the system string handle
 *  \param[in]     request_encoding - The encoding
 *  \param[in]     string_length
 *  \param[out]    req_encoding_string_length
 *
 *  \return        Returns the status of the request as bool.
 *                 posssible values are true if success / false if failure
 *
 *****************************************************************************/
bool SYSTEMSTRING_GetBytesCount(const uint8_t            *string,
                                    SYSTEMSTRING_Encoding current_encoding,
                                    SYSTEMSTRING_Encoding request_encoding,
                                    uint16_t              string_length,
                                    uint32_t             *req_encoding_string_length)
{
    SYSTEMSTRING_TYPE string_type = SYSTEMSTRING_GetStringType(current_encoding);
    uint32_t          temp_string_length = 0U;
    bool              flag = true;

    if((string != NULL) && (string_length != 0U))
    {
        switch(request_encoding)
        {
            case SYSTEMSTRING_ENCODING_UNCHANGED:
            {
                /*If Request encoding type is unchanged return string_lengthgth.*/
                 *req_encoding_string_length = string_length;
            }
            break;

#ifdef SYSTEMSTRING_UTF8_SUPPORT
            case SYSTEMSTRING_ENCODING_UTF8:
            {
                if(( string_type != SYSTEMSTRING_TYPE_UTF8_STRING ) &&
                   ( current_encoding != SYSTEMSTRING_ENCODING_ASCII ) &&
                   ( current_encoding != SYSTEMSTRING_ENCODING_BINARY ))
                {
                    /*Get Length need to store bytes after converting them to UTF8.*/
                    flag = SYSTEMSTRING_GetBytesCountDVBtoUTF8(string,
                                                               current_encoding,
                                                               &string_length);
                }
                /*If Request type and current encoding are UTF8, return string_lengthgth.*/
                *req_encoding_string_length =  string_length;
            }
            break;
#endif

#ifdef SYSTEMSTRING_UTF16_SUPPORT
#ifdef SYSTEMSTRING_UTF8_SUPPORT
            case SYSTEMSTRING_ENCODING_UTF16:
            {
                if(string_type  == SYSTEMSTRING_TYPE_UTF8_STRING )
                {
                    /*if Requested is UTF16 ,but string is of type UTF8, convert it to UCS(BMP) */
                    flag = SYSTEMSTRING_GetBytesCountUTF8toUCS(string,&string_length);
                }
                /* we need two bytes to store each character in BMP plane as per UTF16*/
                *req_encoding_string_length = (( string_type == SYSTEMSTRING_TYPE_SB_CHAR_STRING)?
                                                ((uint32_t)string_length * 2U):
                                                (uint32_t)(string_length));
            }
            break;
#endif
#endif

#ifdef SYSTEMSTRING_BASE64_SUPPORT
            case SYSTEMSTRING_ENCODING_BINARY:
            case SYSTEMSTRING_ENCODING_ASCII:
            {
                temp_string_length = (uint32_t)string_length;
                flag = SYSTEMSTRING_GetBytesCountBase64ToASCII(string, &temp_string_length);
                *req_encoding_string_length = temp_string_length;
            }
            break;

            case SYSTEMSTRING_ENCODING_BASE64:
            {
                temp_string_length = (uint32_t)string_length;
                flag = SYSTEMSTRING_GetBytesCountASCIIToBase64(&temp_string_length);
                *req_encoding_string_length = temp_string_length;
            }
            break;
#endif

            case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
            {
                flag = SYSTEMSTRING_GetBytesCountUTFtoiso(string,current_encoding,&string_length);
                *req_encoding_string_length = string_length;
            }
            break;

#ifdef SYSTEMSTRING_ISO_8859_SUPPORT
#ifdef SYSTEMSTRING_UTF8_SUPPORT
            case SYSTEMSTRING_ENCODING_ISO_8859_1:
            {
                if(current_encoding == SYSTEMSTRING_ENCODING_UTF8)
                {
                    temp_string_length = (uint32_t)string_length;
                    flag = SYSTEMSTRING_GetBytesCountUTF8ToLatin1(string, &temp_string_length);
                    *req_encoding_string_length = temp_string_length;
                }
            }
            break;
#endif
            case SYSTEMSTRING_ENCODING_ISO_8859_4:
            {
                flag = SYSTEMSTRING_GetBytesCountUTFtoiso(string,current_encoding,&string_length);
                *req_encoding_string_length = string_length;
            }
            break;

            case SYSTEMSTRING_ENCODING_ISO_8859_5:
            {
                flag = SYSTEMSTRING_GetBytesCountUTFtoiso(string,current_encoding,&string_length);
                *req_encoding_string_length = string_length;
            }
            break;

            case SYSTEMSTRING_ENCODING_ISO_8859_6:
            {
                flag = SYSTEMSTRING_GetBytesCountUTFtoiso(string,current_encoding,&string_length);
                *req_encoding_string_length = string_length;
            }
            break;

            case SYSTEMSTRING_ENCODING_ISO_8859_8:
            {
                flag = SYSTEMSTRING_GetBytesCountUTFtoiso(string,current_encoding,&string_length);
                *req_encoding_string_length = string_length;
            }
            break;

            case SYSTEMSTRING_ENCODING_ISO_8859_9:
            {
                flag = SYSTEMSTRING_GetBytesCountUTFtoiso(string,current_encoding,&string_length);
                *req_encoding_string_length = string_length;
            }
            break;
#endif

            default:
            {
                /* Entered into default means the encoding support is not there: make it false */
                flag = false;
            }
            break;
        }
    }

    return flag;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetConvBytes
 *****************************************************************************/
 /*!
 *  \brief         This function will give the bytes in requested encoding
 *                      format along with length
 *
 *  \param[in]     string - the encoded string
 *  \param[out]    encoding - The encoding of the string passed
 *
 *  \return        Returns the status of the request as bool.
 *                 posssible values are true if success / false if failure
 *
 *****************************************************************************/
 bool SYSTEMSTRING_GetConvBytes(const SYSTEMSTRING_GET_BYTES *get_bytes,
                                 uint32_t *req_encoding_string_lengthgth)
{
    SYSTEMSTRING_TYPE string_type;
    uint8_t *source = NULL;
    uint8_t *destination = NULL;
    uint8_t *temp = NULL;
    uint16_t byte_length;
    uint16_t minimum_length = 0U;
    uint16_t maximum_length = 0U;
    uint16_t byte_index = 0U;
    bool     status = true;


    string_type = SYSTEMSTRING_GetStringType(get_bytes->source_encoding);

    byte_length = get_bytes->source_string_length;
    maximum_length = get_bytes->destination_buffer_length;
    minimum_length =  (uint16_t)((byte_length < maximum_length)? byte_length : maximum_length);
    destination = get_bytes->destination_buffer;
    source = get_bytes->source_string;
    *req_encoding_string_lengthgth = 0U;

    if((SYSTEMSTRING_ENCODING_ISO_6937_DVB == get_bytes->source_encoding)&&
       (SYSTEMSTRING_ENCODING_UNCHANGED != get_bytes->request_encoding))
    {
        temp = (uint8_t *) MEMMAN_API_AllocStaticP(g_systemstring_pool_handle,(uint32_t)byte_length);

        if( temp != NULL )
        {
            while(byte_index < byte_length)
            {
                if( (get_bytes->source_string[byte_index] > 0xc0U) && (get_bytes->source_string[byte_index] <= 0xcfU))
                {
                    temp[byte_index] = get_bytes->source_string[byte_index + 1U];
                    temp[byte_index + 1U] = get_bytes->source_string[byte_index];
                    byte_index += 2U;
                }
                else
                {
                    temp[byte_index] = get_bytes->source_string[byte_index];
                    byte_index++;
                }
            }
            source = temp;
        }

    }
    switch(get_bytes->request_encoding)
    {
        case SYSTEMSTRING_ENCODING_UNCHANGED:
        {
            (void)memcpy(destination,source,(size_t)minimum_length);
            *req_encoding_string_lengthgth = minimum_length;
        }
        break;

#ifdef SYSTEMSTRING_UTF8_SUPPORT
        case SYSTEMSTRING_ENCODING_UTF8:
        {
            if( string_type != SYSTEMSTRING_TYPE_UTF8_STRING)
            {
                if( (get_bytes->source_encoding != SYSTEMSTRING_ENCODING_ASCII)
                     && (get_bytes->source_encoding != SYSTEMSTRING_ENCODING_BINARY) )
                {
                    /*Get Length need to store bytes after converting them to UTF8.*/
                    status = SYSTEMSTRING_ConvertToUTF8(destination,source,maximum_length,byte_length,req_encoding_string_lengthgth,get_bytes->source_encoding);
                }
                else
                {
                    (void)memcpy(destination,source,(size_t)minimum_length);
                    *req_encoding_string_lengthgth = minimum_length;
                }
            }
            else
            {
                (void)memcpy(destination,source,(size_t)minimum_length);
                *req_encoding_string_lengthgth = minimum_length;
            }
        }
        break;
#endif

#ifdef SYSTEMSTRING_UTF16_SUPPORT
        case SYSTEMSTRING_ENCODING_UTF16:
        {
            status = SYSTEMSTRING_ConvertToUTF16(destination,source,maximum_length,byte_length,req_encoding_string_lengthgth,get_bytes->source_encoding);
        }
        break;
#endif

        case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
        {
            status = SYSTEMSTRING_ConvertToiso6937(destination,source,maximum_length,byte_length,req_encoding_string_lengthgth,get_bytes->source_encoding);
        }
        break;

#ifdef SYSTEMSTRING_ISO_8859_SUPPORT
#ifdef SYSTEMSTRING_UTF8_SUPPORT
        case SYSTEMSTRING_ENCODING_ISO_8859_1:
        {
            if(get_bytes->source_encoding == SYSTEMSTRING_ENCODING_UTF8)
            {
                status = SYSTEMSTRING_ConvertUTF8ToLatin1(destination,source,maximum_length,byte_length,req_encoding_string_lengthgth);
            }
            else
            {
                status = false;
            }
        }
        break;
#endif
        case SYSTEMSTRING_ENCODING_ISO_8859_4:
        {
            status = SYSTEMSTRING_ConvertToiso8859_4(destination,source,maximum_length,byte_length,req_encoding_string_lengthgth,get_bytes->source_encoding);
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_5:
        {
            status = SYSTEMSTRING_ConvertToiso8859_5(destination,source,maximum_length,byte_length,req_encoding_string_lengthgth,get_bytes->source_encoding);
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_6:
        {
            status = SYSTEMSTRING_ConvertToiso8859_6(destination,source,maximum_length,byte_length,req_encoding_string_lengthgth,get_bytes->source_encoding);
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_8:
        {
            status = SYSTEMSTRING_ConvertToiso8859_8(destination,source,maximum_length,byte_length,req_encoding_string_lengthgth,get_bytes->source_encoding);
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_9:
        {
            status = SYSTEMSTRING_ConvertToiso8859_9(destination,source,maximum_length,byte_length,req_encoding_string_lengthgth,get_bytes->source_encoding);
        }
        break;
#endif

        default:
        {
            /* if encoding is not supported then it should be false */
            status = false;
        }
        break;
    }

    if(temp != NULL )
    {
        (void)MEMMAN_API_FreeStaticP(g_systemstring_pool_handle, temp);
    }

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_CheckEncodingSupport
 *****************************************************************************/
 /*!
 *  \brief         This function will check if the particular encoding is
 *                  supported or not
 *
 *  \param[In]     encoding - The encoding of the string passed
 *
 *  \return        Returns the status of the request as bool.
 *                 posssible values are true if success / false if failure
 *
 *****************************************************************************/
bool SYSTEMSTRING_CheckEncodingSupport(SYSTEMSTRING_Encoding encoding)
{
    bool  is_encoding_support = false;
    switch(encoding)
    {
        case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
            is_encoding_support = true;
        break;

#ifdef SYSTEMSTRING_ISO_8859_SUPPORT
        case SYSTEMSTRING_ENCODING_ISO_8859_1:
            is_encoding_support = ( SUPPORT_8859_1 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_2:
            is_encoding_support = ( SUPPORT_8859_2 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_3:
            is_encoding_support = ( SUPPORT_8859_3 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_4:
            is_encoding_support = ( SUPPORT_8859_4 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_5:
            is_encoding_support = ( SUPPORT_8859_5 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_6:
            is_encoding_support = ( SUPPORT_8859_6 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_7:
            is_encoding_support = ( SUPPORT_8859_7 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_8:
            is_encoding_support = ( SUPPORT_8859_8 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_9:
            is_encoding_support = ( SUPPORT_8859_9 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_10:
            is_encoding_support = ( SUPPORT_8859_10 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_11:
            is_encoding_support = ( SUPPORT_8859_11 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_12:
            is_encoding_support = false;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_13:
            is_encoding_support = ( SUPPORT_8859_13 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_14:
            is_encoding_support = ( SUPPORT_8859_14 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_15:
            is_encoding_support = ( SUPPORT_8859_15 == 1);
        break;
#endif

#ifdef SYSTEMSTRING_ISO_10646_1_SUPPORT
        case SYSTEMSTRING_ENCODING_ISO_10646_1:
            is_encoding_support = ( SUPPORT_ISO10646 == 1);
        break;
#endif

#ifdef SYSTEMSTRING_KSC5601_1987_SUPPORT
        case SYSTEMSTRING_ENCODING_KSC5601_1987:
            is_encoding_support = ( SUPPORT_KSC5601 == 1);
        break;
#endif

#ifdef SYSTEMSTRING_GB_2312_1980_SUPPORT
        case SYSTEMSTRING_ENCODING_GB_2312_1980:
            is_encoding_support = ( SUPPORT_GB52312 == 1);
        break;
#endif

#ifdef SYSTEMSTRING_BIG5_SUPPORT
        case SYSTEMSTRING_ENCODING_BIG5_10646_1:
            is_encoding_support = ( SUPPORT_BIG5 == 1);
        break;
#endif

#ifdef SYSTEMSTRING_UTF8_SUPPORT        
        case SYSTEMSTRING_ENCODING_UTF8_10646_1:
        case SYSTEMSTRING_ENCODING_UTF8:
            is_encoding_support = ( SUPPORT_UTF8 == 1);
        break;
#endif

#ifdef SYSTEMSTRING_BASE64_SUPPORT
        case SYSTEMSTRING_ENCODING_BINARY:
        case SYSTEMSTRING_ENCODING_ASCII:
            is_encoding_support = true;
        break;
        case SYSTEMSTRING_ENCODING_BASE64:
            is_encoding_support= true;
        break;
#endif

#ifdef SYSTEMSTRING_UTF16_SUPPORT
        case SYSTEMSTRING_ENCODING_UTF16:
            is_encoding_support = (SUPPORT_UTF16 == 1);
        break;
        case SYSTEMSTRING_ENCODING_UTF16_BE:
            is_encoding_support = (SUPPORT_UTF16BE == 1);
        break;
        case SYSTEMSTRING_ENCODING_UTF16_LE:
            is_encoding_support = (SUPPORT_UTF16LE == 1);
        break;
#endif

        default:
        {
            is_encoding_support = false;
        }
        break;
    }
    return is_encoding_support;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetStringType
 *****************************************************************************/
 /*!
 *  \brief         This function will give the type of encoded format
 *                      (single byte or multi byte or UTF8)
 *
 *  \param[In]     current_encoding - The encoding of the string passed
 *
 *  \return        Returns the status of the request as SYSTEMSTRING_TYPE.
 *                 posssible values are
 *                      SYSTEMSTRING_TYPE_UTF8_STRING
 *                      SYSTEMSTRING_TYPE_MB_CHAR_STRING
 *                      SYSTEMSTRING_TYPE_SB_CHAR_STRING
 *
 *****************************************************************************/
SYSTEMSTRING_TYPE SYSTEMSTRING_GetStringType(SYSTEMSTRING_Encoding current_encoding)
{
    SYSTEMSTRING_TYPE string_type;

    /* Based on current encoding we will strip control codes*/
    switch(current_encoding)
    {
        /* IF UTF8 */
        case SYSTEMSTRING_ENCODING_UTF8:
        case SYSTEMSTRING_ENCODING_UTF8_10646_1:
            string_type = SYSTEMSTRING_TYPE_UTF8_STRING;
            break;
        /* IF Encoding is multicharacter encoding*/
        case SYSTEMSTRING_ENCODING_ISO_10646_1:
        case SYSTEMSTRING_ENCODING_KSC5601_1987:
        case SYSTEMSTRING_ENCODING_GB_2312_1980:
        case SYSTEMSTRING_ENCODING_BIG5_10646_1:
        case SYSTEMSTRING_ENCODING_UTF16:
        case SYSTEMSTRING_ENCODING_UTF16_BE:
        case SYSTEMSTRING_ENCODING_UTF16_LE:
            string_type = SYSTEMSTRING_TYPE_MB_CHAR_STRING;
            break;
        /* IF Encoding is single character encoding*/
        case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
        case SYSTEMSTRING_ENCODING_ISO_8859_1:
        case SYSTEMSTRING_ENCODING_ISO_8859_2:
        case SYSTEMSTRING_ENCODING_ISO_8859_3:
        case SYSTEMSTRING_ENCODING_ISO_8859_4:
        case SYSTEMSTRING_ENCODING_ISO_8859_5:
        case SYSTEMSTRING_ENCODING_ISO_8859_6:
        case SYSTEMSTRING_ENCODING_ISO_8859_7:
        case SYSTEMSTRING_ENCODING_ISO_8859_8:
        case SYSTEMSTRING_ENCODING_ISO_8859_9:
        case SYSTEMSTRING_ENCODING_ISO_8859_10:
        case SYSTEMSTRING_ENCODING_ISO_8859_11:
        case SYSTEMSTRING_ENCODING_ISO_8859_12:
        case SYSTEMSTRING_ENCODING_ISO_8859_13:
        case SYSTEMSTRING_ENCODING_ISO_8859_14:
        case SYSTEMSTRING_ENCODING_ISO_8859_15:
        case SYSTEMSTRING_ENCODING_BASE64:
        case SYSTEMSTRING_ENCODING_ASCII:
        case SYSTEMSTRING_ENCODING_BINARY:
            string_type = SYSTEMSTRING_TYPE_SB_CHAR_STRING;
            break;
        default:
            string_type = SYSTEMSTRING_TYPE_SB_CHAR_STRING;
            break;
    }
    return string_type;
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetCharCount
 *****************************************************************************/
 /*!
 *  \brief         This function will give the character count in a string
 *
 *  \param[In]     string - The encoding of the string passed
 *  \param[In]     string_length - length of teh string
 *  \param[In]     encoding - encoding of the string
 *  \param[Out]    character_length - number of characters in the string
 *
 *  \return        None
 *
 *****************************************************************************/
void SYSTEMSTRING_GetCharCount(const uint8_t *string,
                               uint16_t string_length,
                               SYSTEMSTRING_Encoding encoding,
                               uint32_t *character_length)
{
    SYSTEMSTRING_TYPE string_type;

    string_type = SYSTEMSTRING_GetStringType(encoding);
    *character_length = 0U;

    switch(string_type)
    {
        case SYSTEMSTRING_TYPE_SB_CHAR_STRING:
        {
            *character_length = string_length;
        }
        break;

        case SYSTEMSTRING_TYPE_MB_CHAR_STRING:
        {
            *character_length = ((uint32_t)string_length / 2U);
        }
        break;

#ifdef SYSTEMSTRING_UTF8_SUPPORT
        case SYSTEMSTRING_TYPE_UTF8_STRING:
        {
            (void)SYSTEMSTRING_GetBytesCountUTF8toUCS(string,
                                                      &string_length);
            *character_length = (uint32_t)(string_length / 2U);
        }
        break;
#endif

        default:
        break;
    }
}

/******************************************************************************
 *  Function Name : SYSTEMSTRING_getmbtowcFuncPointer
 *****************************************************************************/
 /*!
 *  \brief         This function will give the function pointer which will
 *                  convert from specified encoding to unicode
 *
 *  \param[In]     current_encoding - The encoding of the string passed
 *  \param[Out]    function_pointer - The function pointer for the requested
 *                      encoding
 *
 *  \return        None
 *
 *****************************************************************************/
void SYSTEMSTRING_getmbtowcFuncPointer(pConvFunc              *function_pointer,
                                       SYSTEMSTRING_Encoding    encoding)
{
    switch(encoding)
    {
        case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
        {
            *function_pointer = SYSTEMSTRING_iso6937_9_touni;
        }
        break;

#ifdef SYSTEMSTRING_ISO_8859_SUPPORT
        case SYSTEMSTRING_ENCODING_ISO_8859_1:
        {
            *function_pointer = FNPTR_8859_1_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_2:
        {
            *function_pointer = FNPTR_8859_2_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_3:
        {
            *function_pointer = FNPTR_8859_3_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_4:
        {
            *function_pointer = FNPTR_8859_4_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_5:
        {
            *function_pointer = FNPTR_8859_5_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_6:
        {
            *function_pointer = FNPTR_8859_6_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_7:
        {
            *function_pointer = FNPTR_8859_7_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_8:
        {
            *function_pointer = FNPTR_8859_8_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_9:
        {
            *function_pointer = FNPTR_8859_9_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_10:
        {
            *function_pointer = FNPTR_8859_10_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_11:
        {
            *function_pointer = FNPTR_8859_11_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_12:
        {
            /* Nothing currently */
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_13:
        {
            *function_pointer = FNPTR_8859_13_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_14:
        {
            *function_pointer = FNPTR_8859_14_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_ISO_8859_15:
        {
            *function_pointer = FNPTR_8859_15_TOWC;
        }
        break;
#endif

#ifdef SYSTEMSTRING_ISO_10646_1_SUPPORT
        case SYSTEMSTRING_ENCODING_ISO_10646_1:
        {
            *function_pointer = FNPTR_ISO10646_TOWC;
        }
        break;
#endif

#ifdef SYSTEMSTRING_KSC5601_1987_SUPPORT
        case SYSTEMSTRING_ENCODING_KSC5601_1987:
        {
            *function_pointer = FNPTR_KSC5601_TOWC;
        }
        break;
#endif

#ifdef SYSTEMSTRING_GB_2312_1980_SUPPORT
        case SYSTEMSTRING_ENCODING_GB_2312_1980:
        {
            *function_pointer = FNPTR_GB52312_TOWC;
        }
        break;
#endif

#ifdef SYSTEMSTRING_BIG5_SUPPORT
        case SYSTEMSTRING_ENCODING_BIG5_10646_1:
        {
            *function_pointer = FNPTR_BIG5_TOWC;
        }
        break;
#endif

#ifdef SYSTEMSTRING_UTF8_SUPPORT
        case SYSTEMSTRING_ENCODING_UTF8_10646_1:
        case SYSTEMSTRING_ENCODING_UTF8:
        {
            *function_pointer = FNPTR_UTF8_TOWC;
        }
        break;
#endif

#ifdef SYSTEMSTRING_UTF16_SUPPORT
        case SYSTEMSTRING_ENCODING_UTF16:
        {
            *function_pointer = FNPTR_UTF16BE_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_UTF16_BE:
        {
            *function_pointer = FNPTR_UTF16BE_TOWC;
        }
        break;

        case SYSTEMSTRING_ENCODING_UTF16_LE:
        {
            *function_pointer = FNPTR_UTF16LE_TOWC;
        }
        break;
#endif

        default:
        {
            *function_pointer = NULL;
        }
        break;
    }
}

