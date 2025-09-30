
/*****************************************************************************
*  Copyright (c) 2013       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  File Name           : dpa_json_util.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*
******************************************************************************/

#include "type.h"
#include "apitype.h"

#include "systemstring.h"
#include "threadpool_api.h"
#include "vws_json.h"

#include "dp_api.h"
#include "dp_cfg.h"
#include "dp_log.h"
#include "dpa_json_util.h"


/*****************************************************************************
 *  Function Name : DPA_JSON_UTIL_ParseRestfulQueryString
 *****************************************************************************/
void DPA_JSON_UTIL_ParseRestfulQueryString(const UBYTE *query, USHORT query_len, USHORT *offset,
                                   const UBYTE **name, USHORT *name_len,
                                   const UBYTE **value, USHORT *value_len)
{
    DP_DECLARE_FUNCTION("DPA_JSON_UTIL_ParseRestfulQueryString");
    DP_LOG_FN_ENTRY()

   *name_len = 0;
   *value_len = 0;

   for (; ((*offset) < query_len) && query[*offset]=='&'; (*offset)++); /* skip & */

   *name = query + (*offset);
   for (; (*offset) < query_len && query[*offset] && query[*offset] != '=' && query[*offset] != '&'; (*offset)++, (*name_len)++);

   if (query[*offset] == '=')
   {
      (*offset)++;
      *value = query + (*offset);
      for (; ((*offset) < query_len) && query[*offset] && query[*offset] != '&'; (*offset)++, (*value_len)++);
   }
   else
   {
      (*offset)++;
      *value = 0;
   }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK)
}


/******************************************************************************
 *  Function Name : DPA_JSON_UTIL_GetWordFromPath
 *****************************************************************************/
 /*!
 *  \brief          An interface to get word from path seperated by delimiter.
 *
 *  \param[IN]      src_str - String to parse (contains params)
 *
 *  \param[IN]      delimiter - Delimiter used for separtaion
 *
 *  \param[OUT]      keyword - to store parsed keyword
 *
 *
 *  \return         returns word end offset in the string
 *
 *****************************************************************************/

USHORT DPA_JSON_UTIL_GetWordFromPath(const UBYTE *src_str, UBYTE *keyword, UBYTE delimiter)
{
    USHORT count = 0;

    DP_DECLARE_FUNCTION("DPA_JSON_UTIL_GetWordFromPath");
    DP_LOG_FN_ENTRY()

    DP_LOG_INFO1(("DPA_JSON_UTIL_GetWordFromPath source string: %s", src_str))

    if(keyword == NULL)
    {
    	DP_LOG_ERROR(("DPA_JSON_UTIL_GetWordFromPath failed no keyword"))
    	DP_LOG_FN_EXIT(DP_API_STATUS_NOT_OK)
    	return count;
    }

    memset((char *)keyword, 0, strlen((char *)keyword));

    if (*src_str == delimiter)
    {
        src_str++;
        count++;
    }

    while ((*src_str) && (*src_str != delimiter))
    {
        *keyword++ = *src_str++;
        count++;
    }
    *keyword = '\0';

    DP_LOG_INFO1(("DPA_JSON_UTIL_GetWordFromPath word end offset %hu", count))

    DP_LOG_FN_EXIT(DP_API_STATUS_OK)

    return count;
}

/*******************************************************************************
 *  Function Name : DPA_JSON_UTIL_ConvertEncTypeDVBToUTF8
 *  Description   : Function to convert the DVB string to UTF8 string
 *
 *  Parameters    : [out] dest_string => Output string, UTF8 formatted
 *                  [in]src_string => Input string, this will be of any encode type with DVB prefix
 *                  [in]src_length => src length
 *                  [in]dest_buffer_len => String length of input string
 *  Changes       :
 *  Returns       : Status OK --    Conversion to UTF8 Success
 *                 :Status NOT-OK -- Conversion to UTF8 not Done. Src string will be copied to dest_string
 ******************************************************************************/
STATUS DPA_JSON_UTIL_ConvertEncTypeDVBToUTF8(UBYTE* dest_string, UBYTE* src_string, USHORT src_length, USHORT *dest_buffer_len)
{
    STATUS return_status = NOT_OK;
    SYSTEMSTRING_Encoding encoding_type = SYSTEMSTRING_ENCODING_DVB;
    ULONG string_length =0;
    UBYTE prefix_length = 0;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Handle sys_string_hdl;

    DP_DECLARE_FUNCTION("DPA_JSON_UTIL_ConvertEncTypeDVBToUTF8");
    DP_LOG_FN_ENTRY();

    if (src_string != NULL)
    {
        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(src_string,
                                     src_length,
                                     encoding_type,
                                     SYSTEMLANG_ISO639_any,
                                     true,
                                     &sys_string_hdl))
        {
             DP_LOG_ERROR((" SYSTEMSTRING_CreateLong failed "));
        }
        else
        {
            /* Using the DVB SystemString Get the Encoding type and create system string of that Encoding Type*/
            status = SYSTEMSTRING_GetEncoding(sys_string_hdl, &encoding_type);
            status = SYSTEMSTRING_GetPrefixLength(sys_string_hdl, &prefix_length);

            if(prefix_length)
            {
                src_string += prefix_length; /* Skip the DVB Prefix */
                src_length -= prefix_length; /* CQ1719414*/
            }
            status = SYSTEMSTRING_Destroy(sys_string_hdl);

            if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(src_string,
                                         src_length,
                                         encoding_type,
                                         SYSTEMLANG_ISO639_any,
                                         true,
                                         &sys_string_hdl))
            {
                 DP_LOG_ERROR((" SYSTEMSTRING_CreateLong failed"));
            }
            else
            {
                status  = SYSTEMSTRING_GetBytes(sys_string_hdl,
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    (uint32_t)dest_buffer_len,
                                    (uint32_t *)&string_length,
                                    dest_string);
                if(SYSTEMSTRING_STATUS_OK == status )
                {
                    *dest_buffer_len = string_length;
                    return_status = OK;
                }
                else
                {
                    DP_LOG_ERROR((" SystemString GetBytes Failed"));
                }

                SYSTEMSTRING_Destroy(sys_string_hdl);
            }
        }
    }

    DP_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DPA_JSON_UTIL_ValidateAndGetRangeIntegerParam(const UBYTE *param_value, USHORT param_value_length, USHORT *return_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT count = 0;

    if (param_value == NULL || param_value_length > DP_MAX_INTEGER_PARAM_VALUE_LENGTH)
    {
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        for(count = 0; count<param_value_length; count++ )
        {
            if (!IS_INT(param_value[count]))
            {
                status = DP_API_STATUS_NOT_OK;
                break;
            }
        }
    }

    if (status == DP_API_STATUS_OK)
    {
        if (!GET_SHORT_INT_PARAMVALUE(param_value, return_param))
        {
            status = DP_API_STATUS_NOT_OK;
        }
        else if (*return_param >DP_MAX_INTEGER_RANGE_PARAM_VALUE)
        {
            status = DP_API_STATUS_NOT_OK;
        }
    }

    return status;
}


