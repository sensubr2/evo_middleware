/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP API
*  File Name           : dp_util.c
*  Author              : Thiyagarajan R
*  Originated          : 20-May-2014
*
*  Description         : This file provides the interfaces for initialization/
*                           termination of data provider module
*
******************************************************************************/
#ifdef __cplusplus
    extern "C" {
#endif
/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "x37_ctlg_proj.h"
#include "x37_ctlg.h"
#include "xsignup.h"
#include "apitype.h"

#include "api_cmm.h"

#include "xtvtypes.h"
#include "ucos.h"

#include "apitype.h"
#include "apirtc.h"
#include "apigui.h"

#include "enqutils.h"

/* CMCF Includes */
#include "system_common.h"

/* Service includes */
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_log.h"

extern void CopyStringFromSourceToDestBuffer(const UBYTE *source_string,
                                      UBYTE *destination_buffer,
                                      USHORT source_len,
                                      USHORT *dest_len);


/******************************************************************************
*
*  Function Name : CopyStringFromSourceToDestBuffer
*  Description   : Copy string from source buffer to destination buffer
*
*  Params        : [IN]  const UBYTE *source_string
*                : [IN]  USHORT source_len
*                : [OUT] UBYTE *destination_buffer
*                : [OUT] USHORT *dest_len
*
*  Returns       : none
*
******************************************************************************/
void CopyStringFromSourceToDestBuffer(const UBYTE *source_string,
                                      UBYTE *destination_buffer,
                                      USHORT source_len,
                                      USHORT *dest_len)
{
    USHORT usable_length = source_len;

    if((NULL != source_string) && (NULL != destination_buffer))
    {
        if(0 < source_len)
        {
            if (source_string[0] == DP_UTF8_PREFIX)
            {
                if ((source_len+1) > dest_len[0])
                {
                    usable_length = (dest_len[0] - 1);
                }
            }
            else if (source_string[0] == DP_UNICODE_PREFIX)
            {
                if ((source_len+2) > dest_len[0])
                {
                    usable_length = (dest_len[0] - 2);
                }

                /*Unicode are read 2 bytes at a time starting at odd index*/
                if ((usable_length % 2) == 0)
                {
                    usable_length-=1;
                }
            }


            (void)memcpy((void*)destination_buffer,
                                      (void*)source_string,
                                      usable_length);

            if (source_string[0] == DP_UTF8_PREFIX)
            {
                destination_buffer[usable_length] = STRING_TERMINATOR;
                dest_len[0] = (usable_length + 1);
            }
            else if (source_string[0] == DP_UNICODE_PREFIX)
            {
                /* UTF 16 requires 2 NULL characters at the end */
                destination_buffer[usable_length] = STRING_TERMINATOR;

                destination_buffer[usable_length + 1] = STRING_TERMINATOR;

                dest_len[0] = (usable_length + 2);
            }
        }
        else
        {
            dest_len[0] = 0;
            destination_buffer[0] = STRING_TERMINATOR;
        }
    }

    return;
}

BOOLEAN DPUTIL_SearchLastStr(char *sql_query, char *search_str)
{
    /* Remove the last AND */
    if ((sql_query[0] != '\0') && strcmp((char *)(sql_query + (strlen((char *)
sql_query) -
        strlen((char *)search_str))), search_str) == 0)
    {
        return TRUE;
    }

    return FALSE;
}

BOOLEAN DPUTIL_RemoveLastStr(char *sql_query, char *remove_str)
{
    ULONG   sql_query_len = strlen(sql_query);
    ULONG   remove_str_len = strlen(remove_str);

    /* Remove the last AND */
    if ((sql_query[0] != '\0') && strcmp((char *)(sql_query + sql_query_len -
        remove_str_len), remove_str) == 0)
    {
        sql_query[sql_query_len - remove_str_len] = '\0';
        return TRUE;
    }
    return FALSE;
}

/* Function to check whether the event with given Start Time & duration is expired. */
BOOLEAN DPUTIL_IsEventExpired(_in_ NDS_TIME *event_start_time, _in_ ULONG event_duration)
{
    BOOLEAN is_event_expired = FALSE;
    NDS_TIME current_time = {0};
    NDS_TIME event_end_time = {0};
    LONG diff_in_sec = 0;

    event_end_time = *event_start_time;
    APIAddSecondsToNdsTime(&event_end_time, event_duration);

    APIGetUtcNdsCurrentTime(&current_time);

    diff_in_sec = DPUTIL_GetTimeDiff(current_time, event_end_time);

    if (diff_in_sec > 0 )
    {
        is_event_expired = TRUE;
    }

    return is_event_expired;
}

LONG DPUTIL_GetTimeDiff(_in_ NDS_TIME time1, _in_ NDS_TIME time2)
{
    LONG            difference          = 0             ;
    ULONG           time_ansi_1         = 0             ;
    ULONG           time_ansi_2         = 0             ;
    STATUS          status              = ERROR  ;

    status = APINdsTimeToAnsiTimeType(&time1, &time_ansi_1);

    status = APINdsTimeToAnsiTimeType(&time2, &time_ansi_2);

    /*  calculation of difference done in two steps to force conversion from */
    /*  unsigned to signed */

    difference = (LONG)time_ansi_1 - (LONG)time_ansi_2;

    return difference;
}
/*******************************************************************************
 *
 *  Function Name : GetPreferedEncodingType
 *  Description   : This function based on byte length, chooses UTF8.
 *  Parameters    : [in]handle - system-string handle of the string.
 *                  [in-out]byte_len - byte length of string in choosen encoding.
 *  Changes       :
 *  Returns       : SYSTEMSTRING_ENCODING_UTF8 - if UTF8 is choosen
 *                  SYSTEMSTRING_ENCODING_UTF16 - if UTF16 is choosen
 *
 ******************************************************************************/
static SYSTEMSTRING_Encoding GetPreferedEncodingType(
                                                SYSTEMSTRING_Handle handle,
                                                ULONG               *byte_len
                                                )
{
    uint32_t                byte_len_utf8 = 0U;
    SYSTEM_STATUS           utf_8_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Encoding   encoding = SYSTEMSTRING_ENCODING_UNDEF;
    DP_API_STRING_FORMAT    string_format = DP_API_STRING_FORMAT_INVALID;
    SYSTEM_STATUS           string_format_status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION(__FUNCTION__);
    DP_LOG_FN_ENTRY();

    /* Get the config params stored specified in the project specific cfg file */
    string_format_status = DP_API_GetConfigParams(DP_API_CONFIG_PARAMS_STRING_FORMAT,&string_format);

    DP_LOG_INFO3(("string_format_status [%d] string_format [%d]",string_format_status,string_format));

    *byte_len = 0;
    if(DP_API_STATUS_NOT_OK != string_format_status)
    {
        switch(string_format)
        {
            case DP_API_STRING_FORMAT_UTF8:
            case DP_API_STRING_FORMAT_DEFAULT: /* Since, data coming from CMDC is always UTF-8 */
                utf_8_status = SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, &byte_len_utf8);
                if(SYSTEMSTRING_STATUS_FAILED != utf_8_status)
                {
                    encoding = SYSTEMSTRING_ENCODING_UTF8;
                    *byte_len = byte_len_utf8;
                }
                else
                {
                     DP_LOG_ERROR(("GetByteLength failed, status = 0x%X",utf_8_status));
                }
                break;
            case DP_API_STRING_FORMAT_INVALID:
                DP_LOG_ERROR(("failed, with DP_API_STRING_FORMAT_INVALID"));
                break;
        }
    }

    DP_LOG_INFO3(("Encoding [%d] byte_len [%d]", encoding, *byte_len));
    DP_LOG_FN_EXIT(encoding);
    return encoding;
}

/*******************************************************************************
 *
 *  Function Name : DPUTIL_SystemStringGetBytes
 *  Description   : This function extracts the string from system-string handle
 *                  in UTF8.
 *  Parameters    : [in]handle - system-string handle of the string.
 *                  [in-out]buffer - buffer to fill the string in preferred
 *                  encoding.
 *                  [in]buffer_len - size of the buffer.
 *                  [in-out]actual_len - byte length of string in choosen encoding.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to retrieve string in UTF8 or
 *                  UTF16 encoding.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS DPUTIL_SystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                          UBYTE               *buffer,
                                          ULONG               buffer_len,
                                          ULONG               *actual_len)
{
    ULONG                   byte_len = 0U;
    ULONG                   prefix_len = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           sysstr_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Encoding   encoding = SYSTEMSTRING_ENCODING_UNDEF;
    DP_API_STRING_FORMAT    string_format = DP_API_STRING_FORMAT_INVALID;

    DP_DECLARE_FUNCTION(__FUNCTION__);
    DP_LOG_FN_ENTRY();

    encoding = GetPreferedEncodingType(handle,
                                       &byte_len);

    if(SYSTEMSTRING_ENCODING_UNDEF != encoding)
    {
        if(SYSTEMSTRING_ENCODING_UTF8 == encoding)
        {
            /* Get the config params stored specified in the project specific cfg file */
            if ((DP_API_STATUS_OK == DP_API_GetConfigParams(
                    DP_API_CONFIG_PARAMS_STRING_FORMAT, &string_format)) &&
                (string_format != DP_API_STRING_FORMAT_UTF8))
            {
                /* UTF8 prefix added in the CMDC/PPS/HEP string responses irrepective of clients,
                 * Based on string format in project configuration 'DB_STRING_FORMAT' (in 'dp_common.cfg'),
                 * client's plugin has to remove this prefix if it is not required for further decoding/parsing
                 */
                buffer[0] = DP_UTF8_PREFIX;
                prefix_len = DP_UTF8_PREFIX_LEN;
                buffer_len = (buffer_len - prefix_len);
            }

            /* 1 is for the NULL character which need to be appended */
            if((byte_len + 1) > buffer_len)
            {
                byte_len = (buffer_len - 1);
            }
        }

        sysstr_status = SYSTEMSTRING_GetBytes(handle,
                                              encoding,
                                              byte_len,
                                              (uint32_t*)actual_len,
                                              buffer + prefix_len);
        if(SYSTEMSTRING_STATUS_OK == sysstr_status)
        {
            buffer[byte_len + 1]= '\0';
            (*actual_len) += prefix_len;/* 1 for denoting the encoding type */
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            DP_LOG_ERROR(("SYSTEMSTRING_GetBytes failed, status = 0x%X",
                                sysstr_status));
        }
    }

    DP_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : DPUTIL_ConvertToDBString
 *****************************************************************************/
 /*!
 *  \brief            converts strings with 8859-9 and 10646-1 Character set
 *                    to UTF8/10646-1 format
 *
 *  \param[in_out]    string - constant charater string pointer
 *  \param[in_out]    string_len - Length of the string passed
 *  \param[in]        max_string_len - maximum buffer size
 *
 *  \return           Returns the status of the conversion as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    ERROR - Unknown error occurred.
 *
 *  \pre              string string if either 8859-9 or 10646-1 type
 *
 *  \post             then dest will be coverted to utf8/10646-1 else no change
 *
 *****************************************************************************/
STATUS DPUTIL_ConvertToDBString(UBYTE   *string,
                                USHORT  *string_len,
                                USHORT  max_string_len)
{
    STATUS      status = OK;
    ULONG       actual_serv_len = 0;
    uint8_t     *tmp_service_ptr = NULL;
    uint8_t     language_code_size = 1U;

    DP_DECLARE_FUNCTION("DPUTIL_ConvertToDBString");
    DP_LOG_FN_ENTRY();

#ifdef FEATURE_VWS_SUPPORT
        language_code_size = 0U;
#endif /* FEATURE_VWS_SUPPORT */
    if ((DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format) &&
        (NULL != string) &&
        (string[0] != DP_UTF8_PREFIX))
    {
        tmp_service_ptr = (uint8_t*)DP_Malloc(max_string_len);
        if (NULL != tmp_service_ptr)
        {
            memset(tmp_service_ptr, 0x00, max_string_len);
            if (OK != DPUTIL_ConvertDVBToUTF8(
                string,
                *string_len,
                tmp_service_ptr,
                (max_string_len - language_code_size),
                &actual_serv_len))
            {
                status = ERROR;
                DP_LOG_ERROR(("ConvertToUTF8 failed for string[%s]", string));
            }
            else
            {
                status = OK;

                strncpy((char *)string + language_code_size, (const char *)tmp_service_ptr, actual_serv_len);

                if(language_code_size)
                {
                    string[0] = DP_UTF8_PREFIX;
                }

                /* Increment 1 to offset the first index byte also */
                string[actual_serv_len + 1] = '\0';

                *string_len = actual_serv_len + language_code_size;

                DP_LOG_INFO3(("after conversion to UTF8 string[%s]"
                        "and length[%u]", string, actual_serv_len));
            }
            DP_Free(tmp_service_ptr);
        }
    }
    else if((NULL != string) && (g_dp_configurations.default_string != 0) && ((string[0] != DP_ISO8859_9_PREFIX) || (string[0] != DP_UNICODE_PREFIX) || (string[0] != DP_UTF8_PREFIX)))
    {
        DP_LOG_INFO3(("Work with the default_string addition string[%s], length[%u] and max_string_len[%u]\n", string, *string_len, max_string_len));

        tmp_service_ptr = (uint8_t*)DP_Malloc(max_string_len);
        if(NULL != tmp_service_ptr)
        {
            memset(tmp_service_ptr, 0x0, max_string_len);
            strncpy((char *)tmp_service_ptr, (char *)string, *string_len);
            tmp_service_ptr[*string_len+1] = '\0';

            string[0] = DP_UTF8_PREFIX;
            strncpy((char *)string+language_code_size, (const char *)tmp_service_ptr, *string_len);

            /* Increment 1 to offset the first index byte also */
            string[(*string_len) + 1] = '\0';
            *string_len = *string_len + language_code_size;

            DP_Free(tmp_service_ptr);
        }
    }

    DP_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : DPUTIL_ConvertToDVBString
 *****************************************************************************/
 /*!
 *  \brief            Converts any string to DVB string format. If
 *                    UTF-8 configuration is enabled, then the string
 *                    will be converted to UTF-8 encoding and then to DVB.
 *
 *  \param[in_out]    string - constant charater string pointer
 *  \param[in_out]    string_len - Length of the string passed
 *  \param[in]        max_string_len - maximum buffer size
 *
 *  \return           Returns the status of the conversion as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    ERROR - Unknown error occurred.
 *
 *  \pre              string of any type
 *
 *  \post             Converted to DVB string format.
 *
 *****************************************************************************/
STATUS DPUTIL_ConvertToDVBString(_in_       UBYTE   *string,
                                 _out_      UBYTE   *out_string,
                                 _in_out_   USHORT  *string_len,
                                 _in_       USHORT  max_string_len)
{
    STATUS   status = OK;
    USHORT   dvbCharset;
    USHORT   skip_len = 0;

    DP_DECLARE_FUNCTION("DPUTIL_ConvertToDVBString");
    DP_LOG_FN_ENTRY();

    /*
     * If UTF-8 config is set and the input string is DVB string
     * format then convert to UTF-8 format.
     *
     */
    if((DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
       && (string[0] != DP_UTF8_PREFIX)
       && (string[0] == DP_ISO8859_9_PREFIX))
    {
        memcpy((void*)out_string, (void*)string, *string_len);
        DPUTIL_ConvertToDBString(out_string,string_len,max_string_len);
    }
    else if ((string[0] == DP_ISO8859_9_PREFIX) || (string[0] == DP_UTF8_PREFIX))
    {
        /*
         * Input string is already in DVB fromat. No further conversion required.
         */
        memcpy((void*)out_string, (void*)string, *string_len);
    }
    else
    {
        /*
         * String is in non DVB format. So, just append DVB prefix.
         */

        dvbCharset = DVB_PREFIX(string[0]);
         switch (dvbCharset)
        {
            case CHARSET_HEBREW:
            case CHARSET_ARABIC:
            case CHARSET_CYRILLIC:
            case CHARSET_GREEK:
            case CHARSET_LATIN5:
            case CHARSET_LATIN7:
            case CHARSET_LATIN9:
            case CHARSET_UNICODE:
            case CHARSET_THAI:
            case CHARSET_LATIN1:
#ifdef FEATURE_CHARSET_GB2312
            case CHARSET_GB2312:
#endif
            case CHARSET_8859:
                break;
            case CHARSET_ANSI:
            default:
                out_string[0] = DP_ISO8859_9_PREFIX;
                skip_len++;
                break;
        }

        *string_len += skip_len;
        memcpy((void*)(out_string+skip_len), (void*)string, (max_string_len-skip_len));
        DP_LOG_INFO3(("DPUTIL_ConvertToDVBString:skip_len[%d]dvbCharset[%d]out[%s]in[%s] string0[%d]\n",
            skip_len,dvbCharset,out_string,string+skip_len,string[0]));
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

#ifdef DP_SQLITE_TRACE_1_MEMDUMP
/*  To get this dump, you need to make changes in sqlite3.c
    You will find this below function under one #ifdef, enable
    that to #if 1, and make sure this below function is visible.
 */
extern void sqlite3Memsys5Dump_global(const char *zFilename);
#endif

#ifdef DP_SQLITE_TRACE_1
int DPUTIL_sqlite3_open_v2(
                        char *file,
                        char *func,
                        int line,
                        const char *filename,
                        sqlite3 **ppDb,
                        int flags,
                        const char *zVfs)
{
    int status = SQLITE_OK;
    status = sqlite3_open_v2(filename, ppDb, flags, zVfs);
    printf("[DP_SQLITE_TRACE_1]:%s:%s:%d: DPUTIL_sqlite3_open_v2: status[0x%x] filename[%s] ppDb[0x%x]\n",
        file, func, line, status, filename, *ppDb);
#ifdef DP_SQLITE_TRACE_1_MEMDUMP
    sqlite3Memsys5Dump(NULL);
#endif
    return status;
}

int DPUTIL_sqlite3_close_v2(
                        char *file,
                        char *func,
                        int line,
                        sqlite3 *db)
{
    int status = SQLITE_OK;
    status = sqlite3_close_v2(db);
    printf("[DP_SQLITE_TRACE_1]:%s:%s:%d: DPUTIL_sqlite3_close_v2: status[0x%x]\n",
        file, func, line, status);
#ifdef DP_SQLITE_TRACE_1_MEMDUMP
    sqlite3Memsys5Dump(NULL);
#endif
    return status;
}

int DPUTIL_sqlite3_prepare_v2(
                        char *file,
                        char *func,
                        int line,
                        sqlite3 *db,
                        const char *zSql,
                        int nBytes,
                        sqlite3_stmt **ppStmt,
                        const char **pzTail)
{
    int status = SQLITE_OK;
    status = sqlite3_prepare_v2(db,zSql,nBytes,ppStmt,pzTail);
    printf("[DP_SQLITE_TRACE_1]:%s:%s:%d: DPUTIL_sqlite3_prepare_v2: status[0x%x] ppStmt[0x%x]\n",
        file, func, line, status, *ppStmt);
#ifdef DP_SQLITE_TRACE_1_MEMDUMP
    sqlite3Memsys5Dump(NULL);
#endif
    return status;
}

int DPUTIL_sqlite3_finalize(
                        char *file,
                        char *func,
                        int line,
                        sqlite3_stmt *pStmt)
{
    int status = SQLITE_OK;

    status = sqlite3_finalize(pStmt);
    printf("[DP_SQLITE_TRACE_1]:%s:%s:%d: DPUTIL_sqlite3_finalize: status[0x%x] ppStmt[0x%x]\n",
        file, func, line, status, pStmt);
#ifdef DP_SQLITE_TRACE_1_MEMDUMP
    sqlite3Memsys5Dump(NULL);
#endif
    return status;
}
#endif /* DP_SQLITE_TRACE_1 */

#ifdef DP_SQLITE_TRACE_2
int DPUTIL_sqlite3_reset(
                        char *file,
                        char *func,
                        int line,
                        sqlite3_stmt *pStmt)
{
    int status = SQLITE_OK;

    status = sqlite3_reset(pStmt);
    printf("[DP_SQLITE_TRACE_2]:%s:%s:%d: DPUTIL_sqlite3_reset: status[0x%x] ppStmt[0x%x]\n",
        file, func, line, status, pStmt);
    return status;
}

int DPUTIL_sqlite3_clear_bindings(
                        char *file,
                        char *func,
                        int line,
                        sqlite3_stmt *pStmt)
{
    int status = SQLITE_OK;

    status = sqlite3_clear_bindings(pStmt);
    printf("[DP_SQLITE_TRACE_2]:%s:%s:%d: DPUTIL_sqlite3_clear_bindings: status[0x%x] ppStmt[0x%x]\n",
        file, func, line, status, pStmt);
    return status;
}
#endif /* DP_SQLITE_TRACE_2 */

/******************************************************************************
 *  Function Name : DPUTIL_RemoveDvbCharecter
 *****************************************************************************/
 /*!
 *  \brief            Removes the DVB prefixes and emphasis characters from
 *                    DVB string before applying any sorting/search
 *
 *  \param[in]        *in_str - constant charater string pointer
 *  \param[in_out]    *out_str - constant charater string pointer
 *  \param[in_out]    *string_len - Length of 'out_str' buffer size as in param and
 *                                  returned how many bytes filled in 'out_str'
 *
 *  \return           Returns the status of the conversion as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    ERROR - Unknown error occurred.
 *
 *  \pre              string of DVB format
 *
 *  \post             Removes DVB prefix
 *
 *****************************************************************************/
void DPUTIL_RemoveDvbCharacter(char *in_str, char *out_str, USHORT *app_string_len)
{
    UBYTE i          = 0;
    UBYTE j          = 0;
    USHORT strlength = 0;

    APIStrLen(in_str,&strlength);

    if (*app_string_len < strlength)
    {
        strlength = *app_string_len;
    }
    /* Remove the first charecter if it contains charecterset for the service name string*/
    switch(*in_str)
    {
        case DVB_8859_EXT_PRE :
        if(0x00 == in_str[1])
        {
            switch (in_str[2])
            {
                case 0x00:
                case 0x01:                    /*ISO/IEC 8859-1 [23] West European*/
                case DVB_8859_EXT_LATIN2_PRE: /*ISO/IEC 8859-2 [24] East European*/
                case 0x03:                    /*ISO/IEC 8859-3 [25] South European*/
                case 0x04:                    /*ISO/IEC 8859-4 [26] North and North-East*/
                case 0x05:                    /*ISO/IEC 8859-5 [27] Latin/Cyrillic*/
                case 0x06:                    /*ISO/IEC 8859-6 [28] Latin/Arabic*/
                in_str++;
                in_str++;
                strlength-=2;
                break;
                default:
                DP_LOG_ERROR(("ERROR ****"));
                break;
            }
        }
        else
        {
            DP_LOG_ERROR(("ERROR ****"));
        }
        case 0: /* ANSI string - no DVB prefix */
        case DVB_CYRILLIC_PRE :
        case DVB_ARABIC_PRE :
        case DVB_GREEK_PRE :
        case DVB_HEBREW_PRE :
        case DVB_LATIN5_PRE :
        case DVB_LATIN7_PRE:
        case DVB_LATIN9_PRE:
        case DVB_GB2312_PRE :
        case NDS_REVERSED_HEBREW :
        case DVB_UNICODE_PRE :/*Currently not handle Since There is no requirement for this  */
        case DVB_UTF8_PRE :/*Currently not handle since there is no requirement for this */
        in_str++;
        break;
        default :break;
    }
    strlength--;
    /* Remove the Single Emphasis Charecter from the string */
    while (i < strlength)
    {
        if ((in_str[i]==DVB_EMPHASIS_ON_SB) || (in_str[i]==DVB_EMPHASIS_OFF_SB)
            ||(in_str[i]==DVB_NEW_LINE_SB) ||(in_str[i]=='\0'))
        {
            i++;
        }
         else
        {
            out_str[j] = in_str[i];
            i++;
            j++;
        }
    }
    out_str[j]= '\0';
    *app_string_len = j;
}

/******************************************************************************
 *  Function Name : DPUTIL_ConvertDVBToUTF8
 *****************************************************************************/
 /*!
 *  \brief            Function to convert the DVB string to UTF8 string
 *
 *  \param[in]        src - constant charater string pointer
 *  \param[in]        src_length - unsigned integer
 *  \param[out]       dest - converted charater string pointer
 *  \param[in]        dest_buffer_length - maximum buffer size
 *  \param[out]       dest_actual_length - actual dest string lenght
 *
 *  \return           Returns the status of the conversion as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    ERROR - Unknown error occurred.
 *
 *  \pre              src string if DVB type
 *
 *  \post             then dest will be coverted to utf8/10646-1 else no change
 *
 *****************************************************************************/
STATUS DPUTIL_ConvertDVBToUTF8(const uint8_t   *src,
                        uint16_t        src_length,
                        uint8_t         *dest,
                        uint16_t        dest_buffer_length,
                        uint32_t        *dest_actual_length)
{
    STATUS status = OK;
    UBYTE *temp_dest = NULL;
    ULONG temp_dest_length = 0;
    USHORT lang_prefix_len = 0;
    DP_API_STRING_FORMAT string_format = DP_API_STRING_FORMAT_INVALID;
    if ((OK == ENGAPICmcUtilGetUtf8StringFromDvbString(src, &temp_dest, &temp_dest_length)) && (NULL != dest) && (temp_dest_length > 1))
    {
        /* Get the config params stored specified in the project specific cfg file */
        if ((DP_API_STATUS_OK == DP_API_GetConfigParams(
                DP_API_CONFIG_PARAMS_STRING_FORMAT, &string_format)) &&
            (string_format != DP_API_STRING_FORMAT_UTF8))
        {
            dest[lang_prefix_len] = DP_UTF8_PREFIX;
            lang_prefix_len++;
        }

        if ((dest_buffer_length - 1) < temp_dest_length)
        {
            temp_dest_length = dest_buffer_length - 1;
        }

        if (NULL != temp_dest)
        {
            *dest_actual_length = temp_dest_length + lang_prefix_len;
            memcpy(&(dest[lang_prefix_len]), temp_dest, (temp_dest_length - lang_prefix_len));
            APIFree(temp_dest);
            temp_dest = NULL;
        }
    }
    else
    {
        DP_LOG_ERROR(("ENGAPICmcUtilGetUtf8StringFromDvbString conversion failed!!!!!!!!!!!!!!!!"));
        status = ERROR;;
    }
	return status;
}
/*****************************************************************************
*  Function Name : DP_UtilsGetHash
*****************************************************************************/
/*!
*  \brief         Gets the hash value from the string which will be used while searching the DB.
*
*  \param[in]: string for which the hash is computed
*
*  \return        Returns the hash value.
*****************************************************************************/
uint32_t DP_UtilsGetHash(const char* string)
{
    uint32_t        hash_num = 0;
    unsigned char   temp_num;

    /* Convert string into one unique number */
    while ((temp_num = (unsigned char)*string++))
    {
        hash_num = temp_num + (hash_num<< 6) + (hash_num << 16) - hash_num;
    }

    return hash_num;
}

#ifdef __cplusplus
}
#endif

