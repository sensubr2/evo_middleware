/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Internal tool functions
*  File Name                   : mhsi_qc_tools.c
*  Author                      : Andrew Kirillov
*  Originated                  : 26/07/2013
*
*  Description                 : This source file implements some internal
*                                MH.SI QC tool functions.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemconfig.h"
#include "systemstring.h"

/* API Includes  */
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_memman.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_qc_tools.h"


#ifdef MHSI_ENABLE_SYSTEMSTRING

/******************************************************************************
 *  Function Name : MHSI_QC_TOOLS_CopyBytesFromSystemString
 *****************************************************************************/
/*!
 *  @brief              Copies bytes from the specified system string into the
 *                      provided buffer.
 *
 *  @param[in]          system_string - system string to copy bytes from.
 *
 *  @param[in, out]     p_plain_string_buffer - buffer to copy bytes to.
 *
 *  @param[in]          buffer_length - size of the provided buffer (maximum
 *                          number of bytes to copy).
 *
 *  @param[in, out]     p_bytes_copied_count - receives actual count of copied
 *                          bytes (can be NULL if the information is not required).
 *
 *  @return             Returns the status of the function as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Function executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_TOOLS_CopyBytesFromSystemString(
                                SYSTEMSTRING_Handle  system_string,
                                char                *p_plain_string_buffer,
                                uint32_t             buffer_length,
                                uint32_t            *p_bytes_copied_count)
{
    MHSI_INT_STATUS status          = MHSI_INT_STATUS_NOT_OK;
    uint32_t        string_length   = 0u;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_TOOLS_CopyBytesFromSystemString");
    MHSI_QC_LOG_FN_ENTRY();

    if ( ( SYSTEMSTRING_NULL_HANDLE == system_string ) ||
         ( NULL == p_plain_string_buffer ) )
    {
        status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetByteLength(system_string, SYSTEMSTRING_ENCODING_UNCHANGED, &string_length))
        {
            MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetByteLength(0x%08X, SYSTEMSTRING_ENCODING_UNCHANGED) FAILED", system_string));
        }
        else
        {
            if (string_length > buffer_length)
            {
                MHSI_QC_LOG_WARN(("The provided buffer is too small to get bytes of the specified system string. Provided %u bytes, required %u bytes.",
                                  buffer_length,
                                  string_length));
            }

            memset(p_plain_string_buffer, 0u, buffer_length);

            if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetBytes(system_string,
                                                                SYSTEMSTRING_ENCODING_UNCHANGED,
                                                                buffer_length,
                                                                &string_length,
                                                                (uint8_t*)p_plain_string_buffer))
            {
                MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetBytes(0x%08X, SYSTEMSTRING_ENCODING_UNCHANGED, %u) FAILED", system_string, buffer_length));
            }
            else
            {
                status = MHSI_INT_STATUS_OK;

                if (NULL != p_bytes_copied_count)
                {
                    *p_bytes_copied_count = string_length;
                }
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_TOOLS_GetBytesFromSystemString
 *****************************************************************************/
/*!
 *  @brief              Get bytes from the specified system string and provide
 *                      them in an allocated buffer.
 *
 *  @param[in]          system_string - system string to get bytes from.
 *
 *  @param[in, out]     p_plain_string_buffer - allocated buffer containing bytes
 *                          of the system string (must be freed using MHSI_QC_FREE()).
 *
 *  @param[in, out]     p_plain_string_length - receives length of the allocated
 *                          string (can be NULL if the information is not required).
 *
 *  @return             Returns the status of the function as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Function executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_TOOLS_GetBytesFromSystemString(
                                SYSTEMSTRING_Handle   system_string,
                                char                **p_plain_string_buffer,
                                uint32_t             *p_plain_string_length)
{
    MHSI_INT_STATUS status          = MHSI_INT_STATUS_NOT_OK;
    uint32_t        string_length   = 0u;
    uint32_t        buffer_length   = 0u;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_TOOLS_GetBytesFromSystemString");
    MHSI_QC_LOG_FN_ENTRY();

    if ( ( SYSTEMSTRING_NULL_HANDLE == system_string ) ||
         ( NULL == p_plain_string_buffer ) )
    {
        status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetByteLength(system_string, SYSTEMSTRING_ENCODING_UNCHANGED, &string_length))
        {
            MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetByteLength(0x%08X, SYSTEMSTRING_ENCODING_UNCHANGED) FAILED", system_string));
        }
        else
        {
            buffer_length          = string_length + 1;
            *p_plain_string_buffer = (char*)MHSI_QC_MALLOC(buffer_length);

            if (NULL == *p_plain_string_buffer)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC(%u) FAILED", buffer_length));
                status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
            }
            else
            {
                memset(*p_plain_string_buffer, 0u, buffer_length);

                if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetBytes(system_string,
                                                                    SYSTEMSTRING_ENCODING_UNCHANGED,
                                                                    buffer_length,
                                                                    &string_length,
                                                                    (uint8_t*)(*p_plain_string_buffer)))
                {
                    MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetBytes(0x%08X, SYSTEMSTRING_ENCODING_UNCHANGED, %u) FAILED", system_string, buffer_length));
                    MHSI_QC_FREE(*p_plain_string_buffer);
                }
                else
                {
                    status = MHSI_INT_STATUS_OK;
                    MHSI_QC_LOG_INFO1(("extracted string (len=%u): %.*s", string_length, string_length, *p_plain_string_buffer));

                    if (NULL != p_plain_string_length)
                    {
                        *p_plain_string_length = string_length;
                    }
                }
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

#endif /* MHSI_ENABLE_SYSTEMSTRING */


/******************************************************************************
 *  Function Name : MHSI_QC_TOOLS_CopyBytesFromStringData
 *****************************************************************************/
/*!
 *  @brief              Copies bytes from the specified string data into the
 *                      provided buffer.
 *
 *  @param[in]          p_string_data - string data to copy bytes from.
 *
 *  @param[in, out]     p_plain_string_buffer - buffer to copy bytes to.
 *
 *  @param[in]          buffer_length - size of the provided buffer (maximum
 *                          number of bytes to copy).
 *
 *  @param[in, out]     p_bytes_copied_count - receives actual count of copied
 *                          bytes (can be NULL if the information is not required).
 *
 *  @return             Returns the status of the function as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Function executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_TOOLS_CopyBytesFromStringData(
                                const MHSI_API_STRING_DATA *p_string_data,
                                char                       *p_plain_string_buffer,
                                uint32_t                    buffer_length,
                                uint32_t                   *p_bytes_copied_count)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t        bytes_to_copy;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_TOOLS_CopyBytesFromStringData");
    MHSI_QC_LOG_FN_ENTRY();

    switch ( p_string_data->string_type )
    {
        case MHSI_API_STRING_TYPE_PLAINSTRING:
            bytes_to_copy = p_string_data->string_element.plain_string.string_length;
            if (bytes_to_copy > buffer_length)
            {
                bytes_to_copy = buffer_length;
            }

            memcpy(p_plain_string_buffer,
                   p_string_data->string_element.plain_string.string,
                   bytes_to_copy);

            if (NULL != p_bytes_copied_count)
            {
                *p_bytes_copied_count = bytes_to_copy;
            }

            break;

        #ifdef MHSI_ENABLE_SYSTEMSTRING

        case MHSI_API_STRING_TYPE_SYSTEMSTRING:
            status = MHSI_QC_TOOLS_CopyBytesFromSystemString(p_string_data->string_element.system_string,
                                                             p_plain_string_buffer,
                                                             buffer_length,
                                                             p_bytes_copied_count);
            break;

        #endif /* MHSI_ENABLE_SYSTEMSTRING */

        default:
            status = MHSI_INT_STATUS_INVALID_PARAMETER;
            break;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_TOOLS_GetPreferredLangMediaListIndex
*******************************************************************************/
/*!
* @brief Find the index of media list that matches the language among 
*        the given preferred set of language, from the various
*        media list available.
*        Based upon following rules:
*          - Find the media list matching with the current preferred language, if NOT
*          - Find the media list available with lang as "mul" (represent multiple), if NOT
*          - Returns nothing (i.e. no media list)
*
* @param[in]  media_list              The array of media_list object
* @param[in]  num_list                Number of media lists in the array
* @param[out] matching_list_indx      The matching media list index
*
*******************************************************************************/
void MHSI_QC_TOOLS_GetPreferredLangMediaListIndex(const MHSI_QC_MEDIA_LIST_FIELDS *media_lists,
                                                  int32_t num_list,
                                                  int32_t *matching_list_indx)
{
    char     lang_to_compare[(2*MHSI_QC_ISO_LANGUAGE_CODE_LENGTH) + 1] = {0}; /* 2 language codes + 1 for null terminated string */
    char     *pref_lang_ptr = NULL;
    bool found_match = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_TOOLS_GetPreferredLangMediaListIndex");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_IFToQC_GetCurrentPrefLanguage(lang_to_compare);

    /* Append 'mul' to the list to be considered as second choice */
    strncpy(&lang_to_compare[MHSI_QC_ISO_LANGUAGE_CODE_LENGTH], "mul", MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS);


    pref_lang_ptr = lang_to_compare;
    *matching_list_indx = MHSI_QC_INVALID_MEDIA_LIST_INDEX;

    while((pref_lang_ptr[0] != 0) && (num_list != MHSI_QC_INVALID_MEDIA_LIST_INDEX))
    {
        MHSI_QC_LOG_INFO1(("Finding match for %c%c%c",
                            pref_lang_ptr[0],
                            pref_lang_ptr[1],
                            pref_lang_ptr[2]));
        for(*matching_list_indx = 0; *matching_list_indx <= num_list; (*matching_list_indx)++)
        {
            if(0 == memcmp(pref_lang_ptr,
                           media_lists[(*matching_list_indx)].lang,
                           (size_t)MHSI_QC_ISO_LANGUAGE_CODE_LENGTH))
            {
                MHSI_QC_LOG_INFO1(("Matching lang code = %c%c%c, at indx %d",
                                   pref_lang_ptr[0],
                                   pref_lang_ptr[1],
                                   pref_lang_ptr[2],
                                   (*matching_list_indx)));
                found_match = true;
                break;
            }
        }

        if(true == found_match)
        {
            break;
        }
        else
        {
            pref_lang_ptr += MHSI_QC_ISO_LANGUAGE_CODE_LENGTH;
        }
    }

    if (false == found_match)
    {
        *matching_list_indx = MHSI_QC_INVALID_MEDIA_LIST_INDEX;
        MHSI_QC_LOG_INFO1(("Not found matching lang code = %s, chosing nothing", lang_to_compare));
    }

    MHSI_QC_LOG_FN_EXIT(0);
}


