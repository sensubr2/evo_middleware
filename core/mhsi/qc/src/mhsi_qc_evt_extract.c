/*****************************************************************************
*  Copyright (c) 2010  : NDS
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
*  Task/Module Name            : Event Extractor / Query Controller
*  File Name                   : mhsi_qc_evt_extract.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 27/04/2010
*
*  Description                 : This source file implements the functinality
*                                to extract event information.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>
#include <limits.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemstring.h"

/* API Includes  */
#include "binxml_api.h"
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_memman.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"
#include "mhsi_cfg.h"
#include "mhsi_qc_binxml_hlpr.h"
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/*!
 *  @brief  if this macro is defined, fetch by event properties will first
 *          search inside cache. If extraction fails then the requests will be
 *          routed to perform queries on databases.
 */
#define USE_GRID_CACHE_MECHANISM

#define MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS          (4U)

#if defined(USE_GRID_CACHE_MECHANISM)
#define MHSI_QC_MAX_CACHED_EVENTS       (150U)
#define MHSI_QC_MAX_CACHED_PAGES        (1U)
#define MHSI_QC_MAX_SERVICES_PER_PAGE   (10U)
#define MHSI_QC_MAX_SERVICES_TO_CACHE   (MHSI_QC_MAX_SERVICES_PER_PAGE * \
                                         MHSI_QC_MAX_CACHED_PAGES)

typedef struct MHSI_QC_GRID_CACHE_ELEM_TAG
{
    MHSI_API_EVENT_INFO cached_events[MHSI_QC_MAX_CACHED_EVENTS];
    uint32_t serv_key_index;
    uint8_t event_index;
    bool valid;
}MHSI_QC_GRID_CACHE_ELEM;

static MHSI_QC_GRID_CACHE_ELEM f_mhsi_qc_grid_cache[MHSI_QC_MAX_SERVICES_TO_CACHE];
static uint32_t f_mhsi_qc_grid_cache_index = (uint32_t)0;
#endif

typedef struct MHSI_QC_EVENT_CB_PARAM_TAG
{
    uint32_t* e_handle;
    uint32_t start_time;
    MHSI_API_EVENT_INFO* info;
}MHSI_QC_EVENT_CB_PARAM;

typedef struct MHSI_QC_GRID_CB_PARAM_TAG
{
    uint32_t win_start_time;
    uint32_t win_end_time;
    uint32_t seg_start_time;
    uint32_t seg_end_time;
    MHSI_API_SERVICE_REF* serv_ref;
    MHSI_API_GRID_EVENT_INFO* info;
    uint16_t max_number_of_results;
}MHSI_QC_GRID_CB_PARAM;

typedef struct MHSI_QC_GET_STRING_CONTENT_TAG
{
    char *string;
    SYSTEMSTRING_Handle *system_string;
    uint16_t *str_len;
    int32_t char_set;
    MHSI_QC_STRING_TYPE string_type;
}MHSI_QC_GET_STRING_CONTENT;

typedef struct MHSI_QC_CONTENT_FRAG_CB_PARAM_TAG
{
    char** fragment;
    uint32_t* flags;
}MHSI_QC_CONTENT_FRAG_CB_PARAM;

extern MHSI_QC_CONTEXT_MGMT g_mhsi_qc_resource_mgmt;

uint32_t g_mhsi_mru_file_index = 1U;

/* Queries on Event DB */
static char f_mhsi_qc_query_by_date_time[] = "SELECT "
                                             "E.e_handle"
                                             ",E.event_id"
                                             ",E.duration"
                                             ",E.genre_rating"
                                             ",E.flags"
                                             " FROM Event AS E"
                                             " WHERE (E.e_handle > :ST_KEY AND E.e_handle < :END_KEY) "
                                             "LIMIT :NUM_OF_EVENTS;";

static char f_mhsi_qc_query_by_event_id[] = "SELECT "
                                            "E.e_handle"
                                            ",E.event_id"
                                            ",E.duration"
                                            ",E.genre_rating"
                                            ",E.flags"
                                            ",E.binxml_fragment"
                                            " FROM Event AS E"
                                            " WHERE ((E.e_handle > :ST_KEY AND E.e_handle < :END_KEY)"
                                            " AND E.event_id= :EV_ID);";


static char f_mhsi_qc_query_content_frag[] = "SELECT C.binxml_fragment, E.flags"
                                             " FROM Content AS C, Event AS E"
                                             " WHERE E.e_handle > :ST_KEY AND E.e_handle < :END_KEY"
                                             " AND E.event_id= :EV_ID"
                                             " AND C.c_handle = E.c_handle;";

/* :A StartTime of Window, :B EndTime of Window in terms of segment offset */
static char f_mhsi_qc_query_get_win_events[] = "SELECT "
                                               "E.e_handle, "
                                               "E.event_id, "
                                               "E.duration, "
                                               "E.genre_rating, "
                                               "E.flags, "
                                               "E.binxml_fragment, "
                                               "C.binxml_fragment "
                                               "FROM Event AS E, Content AS C "
                                               "WHERE E.e_handle > :ST_KEY AND E.e_handle < :END_KEY "
                                               "AND (E.c_handle = C.c_handle);";

static char f_mhsi_qc_query_info_using_c_handle[] = "SELECT "
                                                    "E.e_handle"
                                                    ",E.event_id"
                                                    ",E.duration"
                                                    ",E.genre_rating"
                                                    ",E.flags"
                                                    " FROM Event as E"
                                                    " WHERE ((E.c_handle =:A)"
                                                    " AND (((E.e_handle & 524287) >:B) AND"
                                                    " (((E.e_handle & 524287) - E.duration) <:C)"
                                                    " AND (((E.e_handle & 524287) + :D - E.duration) >=:E)));";

static MHSI_QC_QUERY f_mhsi_qc_event_query[]=
{
    {
     (uint32_t)MHSI_QC_EVENT_QUERY_TYPE_BY_DATE_TIME,
     f_mhsi_qc_query_by_date_time
    },

    {
     (uint32_t)MHSI_QC_EVENT_QUERY_TYPE_BY_EVENT_ID,
     f_mhsi_qc_query_by_event_id
    },

    {
     (uint32_t)MHSI_QC_EVENT_QUERY_TYPE_CONTENT_FRAG,
     f_mhsi_qc_query_content_frag
    },

    {
     (uint32_t)MHSI_QC_EVENT_QUERY_TYPE_WINDOW_EVENTS,
     f_mhsi_qc_query_get_win_events
    },

    {
     (uint32_t)MHSI_QC_EVENT_QUERY_TYPE_USING_C_HANDLE,
     f_mhsi_qc_query_info_using_c_handle
    }
};

static char f_mhsi_qc_query_get_string[] = "SELECT "
                                           "S.string_type,"
                                           "S.string"
                                           " FROM String AS S "
                                           "WHERE S.gs_handle=:A;";

static char f_mhsi_qc_query_get_string_handle[] = "SELECT "
                                                  "S.name_handle"
                                                  ",S.short_descr_handle "
                                                  "FROM String_Index AS S "
                                                  "WHERE S.e_handle =:A;";

static MHSI_QC_QUERY f_mhsi_qc_str_query[] =
{
   {
    (uint32_t)MHSI_QC_STRING_QUERY_GET_STRING,
    f_mhsi_qc_query_get_string
   },

   {
    (uint32_t)MHSI_QC_STRING_QUERY_GET_STRING_HANDLE,
    f_mhsi_qc_query_get_string_handle
   }
};

static MHSI_INT_STATUS MHSI_QC_LockGridCacheMutex(void);

static MHSI_INT_STATUS MHSI_QC_UnlockGridCacheMutex(void);

static void MHSI_QC_UpdateGridCache(
                                    uint32_t serv_key,
                                    const MHSI_API_EVENT_INFO* info);

static MHSI_INT_STATUS MHSI_QC_ContentFragmentCallback(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results);

static MHSI_INT_STATUS MHSI_QC_GetContentID(
                            const MHSI_API_CONTENT_IDENTIFIER* info,
                            char* binxml_fragment,
                            uint8_t* num_of_results);

static MHSI_INT_STATUS MHSI_QC_GetWindowEventsCallback(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results);

static MHSI_INT_STATUS MHSI_QC_GetRecordReplayInfo(
                                        MHSI_API_REC_REPLAY* info,
                                        char* binxml_fragment,
                                        uint8_t* num_of_results);

static MHSI_INT_STATUS MHSI_QC_GetCRIDInfo(
                                MHSI_API_CRID_INFO* info,
                                char* binxml_fragment,
                                uint8_t* num_of_results);

static MHSI_INT_STATUS MHSI_QC_GetPurchaseInfo(
                                    MHSI_API_PURCHASE_INFO* info,
                                    const MHSI_API_EVENT_INPUT_PURCHASE_INFO* input,
                                    char* binxml_fragment,
                                    uint8_t* num_of_results);

static MHSI_INT_STATUS MHSI_QC_GetGroupTypeAndID(
                                    MHSI_API_GROUP_TYPE_INFO* info,
                                    char* binxml_fragment,
                                    uint8_t* num_of_results);

/******************************************************************************
 *  Function Name : MHSI_QC_GetStringHandleCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_get_string_handle.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
 MHSI_INT_STATUS MHSI_QC_GetStringHandleCallback(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results)
/******************************************************************************/
{
    int32_t* str_handle;
    bool* string_handles_found;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetStringHandleCallback");
    MHSI_QC_LOG_PARAMS(("Entry"));

    /*
     * SELECT S.name_handle,S.short_descr_handle
     * FROM String_Index AS S WHERE S.e_handle =:A;
     */

    str_val = str_val;
    str_len = str_len;
    int_val = int_val;
    argc    = argc;

    if(p_arg)
    {
        string_handles_found = (bool*)results;

        *string_handles_found = (bool)true;

        str_handle = (int32_t*)p_arg;

        str_handle[MHSI_QC_RESULT_ELEMENT_0] = int_val[MHSI_QC_RESULT_ELEMENT_0];

        str_handle[MHSI_QC_RESULT_ELEMENT_1] = int_val[MHSI_QC_RESULT_ELEMENT_1];

        MHSI_QC_LOG_INFO1(("str_handle[0]: %u | str_handle[1]: %u",
                            str_handle[MHSI_QC_RESULT_ELEMENT_0],
                            str_handle[MHSI_QC_RESULT_ELEMENT_1]));
    }

    MHSI_QC_LOG_RETURN(("Exit."));
    return MHSI_INT_STATUS_OK;

}

/******************************************************************************
 *  Function Name : MHSI_QC_GetStringCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_get_string.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
 MHSI_INT_STATUS MHSI_QC_GetStringCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* results)
/******************************************************************************/
{
    int32_t col_index;
    int32_t string_len = 0;
    bool* string_found;
    char* temp_string = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_GET_STRING_CONTENT *string_content =
                (MHSI_QC_GET_STRING_CONTENT *)p_arg;
#ifdef MHSI_ENABLE_SYSTEMSTRING
    char     preferred_language[MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
    SYSTEMLANG_ISO639 language;
     SYSTEM_STATUS syslang_status;
#endif

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetStringCallback");
    MHSI_QC_LOG_PARAMS(("Entry"));

/*
 * SELECT S.string_type,S.string
 * FROM String AS S WHERE S.gs_handle=:A;
 */

    str_val = str_val;
    int_val = int_val;

    string_found = (bool*)results;

    if(NULL == string_content->system_string)
    {
        for(col_index = 0; col_index < argc; col_index++)
        {
            switch(col_index)
            {
                case MHSI_QC_RESULT_ELEMENT_0:
                {
                    MHSI_QC_LOG_INFO2(("string_type: %u", int_val[col_index]));
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_1:
                {
                    if(MHSI_QC_STRING_TYPE_EVENT_NAME == (string_content->string_type))
                    {
                        if((str_len[col_index] + 1) > (MHSI_MAX_EVT_NAME_LEN))
                        {
                            string_len = (MHSI_MAX_EVT_NAME_LEN) - 1;
                        }

                        else
                        {
                            string_len = str_len[col_index];
                        }
                    }

                    else
                    if(MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS == (string_content->string_type))
                    {
                        if((str_len[col_index] + 1) > (MHSI_MAX_EVT_DESCR_LEN))
                        {
                            string_len = (MHSI_MAX_EVT_DESCR_LEN) - 1;
                        }

                        else
                        {
                            string_len = str_len[col_index];
                        }
                    }

                    else
                    {
                          int_val = int_val;        /* To deal with Klocwork */
                    }

                    MHSI_QC_LOG_INFO2(("char_set: %u", string_content->char_set));

                    switch (string_content->char_set)
                    {
                        case MHSI_QC_CHAR_SET_UNICODE:
                        {
                            /** Store the unicode char prefix */
                            string_content->string[0] = MHSI_QC_CHAR_SET_UNICODE;

                            memcpy( ((string_content->string) + 1),
                                    str_val[col_index],
                                    (size_t)string_len);

                            string_len += 1;

                            if(MHSI_QC_STRING_TYPE_EVENT_NAME == (string_content->string_type))
                            {
                                if(MHSI_MAX_EVT_NAME_LEN < (string_len + 2))
                                {
                                    string_len -= ((string_len + 2) - MHSI_MAX_EVT_NAME_LEN);
                                }
                            }

                            else
                            if(MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS == (string_content->string_type))
                            {
                                if(MHSI_MAX_EVT_DESCR_LEN < (string_len + 2))
                                {
                                    string_len -= ((string_len + 2) - MHSI_MAX_EVT_DESCR_LEN);
                                }
                            }

                            else
                            {
                                string_len = string_len; /* To deal with Klocwork */
                            }

                            string_content->string[string_len] = NULL_TERMINATOR;
                            string_content->string[string_len + 1] = NULL_TERMINATOR;
                            /** including NULL termination + PREFIX char */
                           *(string_content->str_len) = ((uint16_t)string_len +
                                                                       (uint16_t)2);
                        }
                        break;

                        case MHSI_QC_CHAR_SET_ENG:
                        {
                            memcpy( string_content->string,
                                    str_val[col_index],
                                    (size_t)string_len);
                            string_content->string[string_len] = NULL_TERMINATOR;
                            *(string_content->str_len) = ((uint16_t)string_len +
                                                                       (uint16_t)1);
                        }
                        break;

                        default:
                        {
                            /** Prefix the string as per the character set. */
                            string_content->string[0] = (char)(string_content->char_set);

                            memcpy(((string_content->string) + 1),
                                    str_val[col_index],
                                    (size_t)string_len);

                            string_len += 1;

                            if(MHSI_QC_STRING_TYPE_EVENT_NAME == (string_content->string_type))
                            {
                                if(MHSI_MAX_EVT_NAME_LEN < (string_len + 1))
                                {
                                    string_len -= ((string_len + 1) - MHSI_MAX_EVT_NAME_LEN);
                                }
                            }

                            else
                            if(MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS == (string_content->string_type))
                            {
                                if(MHSI_MAX_EVT_DESCR_LEN < (string_len + 1))
                                {
                                    string_len -= ((string_len + 1) - MHSI_MAX_EVT_DESCR_LEN);
                                }
                            }

                            else
                            {
                                string_len = string_len; /* To deal with Klocwork */
                            }

                            string_content->string[string_len] = NULL_TERMINATOR;
                            /** including NULL termination + PREFIX char */
                           *(string_content->str_len) = ((uint16_t)string_len +
                                                                       (uint16_t)1);
                        }
                        break;
                    }
                }
                break;

                default:
                {
                }
                break;
            }
        }
        status = MHSI_INT_STATUS_OK;
    }
    else
    {
        for(col_index = 0; col_index < argc; col_index++)
        {
            switch(col_index)
            {
                case MHSI_QC_RESULT_ELEMENT_0:
                {
                    MHSI_QC_LOG_INFO2(("string_type: %u", int_val[col_index]));
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_1:
                {
                    string_len = str_len[col_index];

                    /* Alloc (size of string + sizeof unicode char prefix + NULL) */
                    temp_string = MHSI_QC_MALLOC(string_len + 3U);

                    MHSI_QC_LOG_INFO2(("char_set: %u", string_content->char_set));

                    if(NULL != temp_string)
                    {
                        switch (string_content->char_set)
                        {
                            case MHSI_QC_CHAR_SET_UNICODE:
                            {
                                /** Store the unicode char prefix */
                                temp_string[0] = MHSI_QC_CHAR_SET_UNICODE;

                                memcpy((temp_string + 1U),
                                        str_val[col_index],
                                        (size_t)string_len);

                                string_len += 1U;

                                temp_string[string_len] = NULL_TERMINATOR;
                                temp_string[string_len + 1U] = NULL_TERMINATOR;
                                /** including NULL termination + PREFIX char */
                               *(string_content->str_len) = ((uint16_t)string_len +
                                                                           (uint16_t)2);
                            }
                            break;

                            case MHSI_QC_CHAR_SET_ENG:
                            {
                                memcpy( temp_string,
                                        str_val[col_index],
                                        (size_t)string_len);
                                temp_string[string_len] = NULL_TERMINATOR;
                                *(string_content->str_len) = ((uint16_t)string_len +
                                                                           (uint16_t)1);
                            }
                            break;

                            default:
                            {
                                /** Prefix the string as per the character set. */
                                temp_string[0] = (char)(string_content->char_set);

                                memcpy((temp_string + 1U),
                                        str_val[col_index],
                                        (size_t)string_len);

                                string_len += 1U;

                                temp_string[string_len] = NULL_TERMINATOR;
                                /** including NULL termination + PREFIX char */
                               *(string_content->str_len) = ((uint16_t)string_len +
                                                                           (uint16_t)1);
                            }
                            break;
                        }

#ifdef MHSI_ENABLE_SYSTEMSTRING

                        MHSI_CC_IFToQC_GetCurrentPrefLanguage(preferred_language);
                        MHSI_QC_LOG_INFO2(("Lang %s String %s", preferred_language, temp_string));

                        syslang_status = SYSTEMLANG_MapIso639((uint8_t*)preferred_language, &language);

                        if (SYSTEMLANG_STATUS_OK != syslang_status)
                        {
                            MHSI_QC_LOG_WARN(("SYSTEMLANG_MapIso639() failed"));
                            language = SYSTEMLANG_NONE;
                        }


                            if(MHSI_QC_STRING_TYPE_EVENT_NAME == string_content->string_type)
                            {
                                status = SYSTEMSTRING_Create((uint8_t*)temp_string,
                                                             (uint8_t)*(string_content->str_len),
                                                             SYSTEMSTRING_ENCODING_DVB,
                                                             language,
                                                             true,
                                                             string_content->system_string);
                                if(SYSTEMSTRING_STATUS_OK != status)
                                {
                                    MHSI_QC_LOG_ERROR(("SYSTEMSTRING_Create() failed"));
                                    status = MHSI_INT_STATUS_NOT_OK;
                                }
                            }
                            else
                            {
                                status = SYSTEMSTRING_CreateLong((uint8_t*)temp_string,
                                                             *(string_content->str_len),
                                                             SYSTEMSTRING_ENCODING_DVB,
                                                             language,
                                                             true,
                                                             string_content->system_string);
                                if(SYSTEMSTRING_STATUS_OK != status)
                                {
                                    MHSI_QC_LOG_ERROR(("SYSTEMSTRING_CreateLong() failed"));
                                    status = MHSI_INT_STATUS_NOT_OK;
                                }
                         }
#endif
                        MHSI_QC_FREE(temp_string);
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("Malloc for %d bytes failed",(string_len + 3U)));
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                }
                break;

                default:
                break;
            }
        }
    }

    *string_found = (bool)true;
    if (NULL != string_content->string)
    {
        MHSI_QC_LOG_INFO2(("Type %u String %s", string_content->string_type, string_content->string));
    }

    MHSI_QC_LOG_RETURN(("Exit."));
    return status;

}


/******************************************************************************
 *  Function Name : MHSI_QC_EvtByDateTimeCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_by_date_time.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_EvtByDateTimeCallback(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result)
/******************************************************************************/
{
    MHSI_API_EVENT_INFO* info;
    MHSI_QC_EVENT_CB_PARAM* param;
    int32_t col_index;
    int32_t *results = (int32_t *)result;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_EvtByDateTimeCallback");
    MHSI_QC_LOG_PARAMS(("Entry"));

    /*
     * SELECT E.e_handle,E.event_id,E.duration,E.genre_rating, E.flags
     * FROM Event AS E WHERE (E.e_handle>:A AND E.e_handle<:B)
     * LIMIT :C;
     */

    str_val = str_val;
    str_len = str_len;
    int_val = int_val;

    if(p_arg)
    {
        param = (MHSI_QC_EVENT_CB_PARAM*)p_arg;
        info = (param->info);
        info += *results;

        for(col_index = 0; col_index < argc; col_index++)
        {
            switch(col_index)
            {
                case MHSI_QC_RESULT_ELEMENT_0:
                {
                    param->e_handle[*results] = (uint32_t)int_val[col_index];
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_1:
                {
                    info->event_id = (uint16_t)int_val[col_index];
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_2:
                {
                    info->duration = (uint32_t)int_val[col_index];

                    MHSI_QC_COMPUTE_START_TIME(
                                        info->start_date_time,
                                        param->e_handle[*results],
                                        param->start_time,
                                        info->duration)
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_3:
                {
                    info->event_rating = (uint8_t)((uint32_t)int_val[col_index] & (uint8_t)0xFF);

                    info->content_nibbles = (uint8_t)(((uint32_t)int_val[col_index] >> CONTENT_NIBBLES_SHIFT)
                                                                            & (uint8_t)0xFF);
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_4:
                {
                    info->user_nibbles = (uint8_t)((uint32_t)int_val[col_index] & USER_NIBBLES_MASK);
                }
                break;

                default:
                {
                }
                break;

            }
        }

        *results += 1;

        }

    MHSI_QC_LOG_RETURN(("Exit."));
    return MHSI_INT_STATUS_OK;

}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEventByDateTime
 *****************************************************************************/
 /*!
 *  @brief          This function fetches the event information for a given
 *                  number of events, on a specific service, subject to the
 *                  condition that the events are ending post the given
 *                  start date and start time.
 *
 *  @param[in]      start_time - information is to be found for all events
 *                               ending after this time.
 *  @param[in]      start_date - information is to be found for events
 *                               starting on/after this date.
 *  @param[in]      num_of_events - event information is to be found for these
 *                                  many events.
 *  @param[in]      serv_key - s_handle from services.db. Identifies a service.
 *  @param[out]     info - pointer to MHSI_API_EVENT_INFO structures, into
 *                         which, the result is to be filled.
 *  @param[out]     num_of_results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetEventByDateTime(
                                            MHSI_API_EVENT_INFO* info,
                                            uint32_t serv_key,
                                            uint8_t num_of_events,
                                            uint32_t start_date_time,
                                            uint8_t* num_of_results)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_EVENT_CB_PARAM param = {NULL, 0U, NULL};
    MHSI_QC_DB_SLOT* db_slot = NULL;
    uint32_t l_start_date_time = 0U;
    uint32_t l_seg_end_time = 0U;
    uint32_t start_key;
    uint32_t end_key;
    int32_t temp = 0;
    int32_t gs_handle[2]= {-1, -1};
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEventByDateTime");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {

        if(!(info) || !(num_of_results))
        {
            MHSI_QC_LOG_ERROR(("info and/or num_of_results are/is Null."));
            break;
        }

        /* Initialise the number of results to '0' before SQL execution*/
        *num_of_results = (uint8_t)0;
        l_start_date_time = start_date_time;

        param.e_handle = (uint32_t*)MHSI_QC_MALLOC(
                                        (uint32_t)(num_of_events * sizeof(uint32_t)));
        if(!(param.e_handle))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        param.info = info;

        while(*num_of_results < num_of_events)
        {
            slot_crit.db_crit.date_time = l_start_date_time;

            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
            slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

            status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                     &db_slot,
                                     &slot_crit,
                                     (MHSI_CC_FILE_INFO*)NULL);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed. status 0x%X", status));
                break;
            }

            status = MHSI_QC_LockDBMutex(
                                    &(db_slot->db_mutex));

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                break;
            }

            mutex_locked = (bool)true;

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                    db_slot->prep_state,
                                    QUERY_BY_DATE_TIME_PREPARED)) ==
                                                                    (uint32_t)false)
            {
                status = MHSI_QC_PrepEventStmt(
                                            db_slot,
                                            f_mhsi_qc_event_query);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_PrepEventStmt failed."));
                    break;
                }

            }

            start_key = (serv_key << SERVICE_HDL_INDEX_SHIFT) |
                      (l_start_date_time - db_slot->db_mgmt.start_date_time);
            MHSI_QC_LOG_INFO2(("start_key: %u", start_key));

            end_key = (serv_key << SERVICE_HDL_INDEX_SHIFT) | END_TIME_MASK;
            MHSI_QC_LOG_INFO2(("end_key: %u", end_key));

            param.start_time = db_slot->db_mgmt.start_date_time;
                l_seg_end_time = db_slot->db_mgmt.end_date_time;

            db_status = DBENGINE_API_BindInt(
                           db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_date_time,
                           (int)MHSI_QC_BIND_ELEMENT_1,
                           (int)start_key);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                           db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_date_time,
                           (int)MHSI_QC_BIND_ELEMENT_2,
                           (int)end_key);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                           db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_date_time,
                           (int)MHSI_QC_BIND_ELEMENT_3,
                               ((int)num_of_events - (int)*num_of_results));

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_3 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            status = MHSI_QC_DB_ExecPrepStmt(
                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_date_time,
                                &param,
                                &temp,
                                (MHSI_QC_DB_PrepStmtCallBack)
                                        MHSI_QC_EvtByDateTimeCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                    "err_msg:%s", status,
                                    MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                break;
            }

            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            mutex_locked = (bool)false;

            status = MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot);

            db_slot = NULL;

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed: %d",
                                    status));
                break;
            }

            if((uint8_t)temp == *num_of_results)
            {
                /*
                 * This condition would be satisfied only if no records were
                 * obtained upon querying the database - a cue to terminate
                 * the while loop.
                 */

                if(!(*num_of_results))
                {
                    status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                }
                break;
            }

            else
            {
                /*
                 * If the required number of events are not found, due
                 * the end of a segment, one more execution of the while loop
                 * is initiated with the l_start_date_time now set
                 * to the end time of the last found event. This would also
                 * ensure the omission of continued events.
                 * If the new value of l_start_date_time is less than the segment's
                 * end time, the number of events might have been found, in which
                 * case, the loop would not be iterated. Or, there might
                 * be an event hole at the end of the segment. In this case, to
                 * find events in the next segment, l_start_date_time shall be
                 * set a second ahead of the current segment's end time.
                 */
                l_start_date_time = (info[temp - 1].start_date_time + info[temp - 1].duration);
                *num_of_results = (uint8_t)temp;

                if(l_start_date_time < l_seg_end_time)
                {
                    l_start_date_time = l_seg_end_time + 1U;
                }
            }
        }

        if(!(*num_of_results))
        {
            break;
        }
        else
        {
            for(temp = 0; (uint8_t)temp < (*num_of_results); temp++)
            {
                if (true == MHSI_CFG_UsingServiceKeyReference())
                {
                    MHSI_QC_LOG_WARN(("Not supported to return service key reference for this scenario. See MHSI_USE_SERVICE_KEY_AS_REF"));
                }
                (void)MHSI_QC_GetServiceRefByHdl(serv_key, &(info[temp].sref));

                if ( info[temp].start_date_time < start_date_time )
                {
                    l_start_date_time = start_date_time;
                }
                else
                {
                    l_start_date_time = info[temp].start_date_time;
                }

                status = MHSI_QC_GetStringHandle(
                                            l_start_date_time,
                                            param.e_handle[temp],
                                            gs_handle);

                info[temp].event_name[0] = NULL_TERMINATOR;
                info[temp].event_name[1] = NULL_TERMINATOR;
                info[temp].event_name_length = (uint16_t)0;

                info[temp].event_description[0] = NULL_TERMINATOR;
                info[temp].event_description[1] = NULL_TERMINATOR;
                info[temp].event_description_length = (uint16_t)0;

                if(MHSI_INT_STATUS_OK == status)
                {
                  /* Get event_name from String DB.*/
                    status = MHSI_QC_GetString(
                                            MHSI_QC_STRING_TYPE_EVENT_NAME,
                                            gs_handle[0],
                                            info[temp].event_name,
                                            NULL,
                                            &(info[temp].event_name_length));

                    /* Get event_description from String DB. */
                    status = MHSI_QC_GetString(
                                        MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS,
                                        gs_handle[1],
                                        info[temp].event_description,
                                        NULL,
                                        &(info[temp].event_description_length));

                }

#if defined(USE_GRID_CACHE_MECHANISM)

                MHSI_QC_UpdateGridCache(
                                       serv_key,
                                       &info[temp]);

#endif

                MHSI_QC_LOG_INFO2(("event_name: %s",
                                    info[temp].event_name));

                MHSI_QC_LOG_INFO2(("event_name_length: %u | event_descr_length: %u",
                                info[temp].event_name_length, info[temp].event_description_length));

                MHSI_QC_LOG_INFO2(("event_description: %s",
                                    info[temp].event_description));

                MHSI_QC_LOG_INFO2(("serv_key: %u | event_id: %u | duration: %u",
                                    serv_key, info[temp].event_id, info[temp].duration));

                MHSI_QC_LOG_INFO2(("start_date_time: %u | event_rating: %u",
                                    info[temp].start_date_time, info[temp].event_rating));

                MHSI_QC_LOG_INFO2(("event_genre: %u | event_content: %u",
                                    info[temp].content_nibbles, info[temp].user_nibbles));

            }
        }

        MHSI_QC_LOG_INFO1(("num_of_results: %u",*num_of_results));

        status = MHSI_INT_STATUS_OK;

    }while(flag);

    if(param.e_handle)
    {
        MHSI_QC_FREE(param.e_handle);
    }

    if(db_slot)
    {
        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_EvtByIDCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_by_event_id.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_EvtByIDCallback(
                                void* p_arg,
                                int32_t argc,
                                const char** str_val,
                                const int32_t* str_len,
                                const int32_t* int_val,
                                void* results)
/******************************************************************************/
{
    MHSI_API_EVENT_INFO* info;
    MHSI_QC_EVENT_CB_PARAM* param;
    int32_t col_index;
    bool* event_found;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_EvtByIDCallback");
    MHSI_QC_LOG_PARAMS(("Entry"));

/*
 * SELECT E.e_handle,E.event_id,E.duration,E.genre_rating,E.flags
 * FROM Event AS E
 * WHERE ((E.e_handle>:A AND E.e_handle<:B)AND E.event_id=:C)
 * LIMIT 1;
 */

    str_val = str_val;
    str_len = str_len;

    if(p_arg)
    {
            param = (MHSI_QC_EVENT_CB_PARAM*)p_arg;
            info = (MHSI_API_EVENT_INFO*)(param->info);

            event_found = (bool*)results;

            for(col_index = 0; col_index < argc; col_index++)
            {
                switch(col_index)
                {
                    case MHSI_QC_RESULT_ELEMENT_0:
                    {
                        *(param->e_handle) = (uint32_t)int_val[col_index];
                    }
                    break;

                    case MHSI_QC_RESULT_ELEMENT_1:
                    {
                        info->event_id = (uint16_t)int_val[col_index];
                    }
                    break;

                    case MHSI_QC_RESULT_ELEMENT_2:
                    {
                        info->duration = (uint32_t)int_val[col_index];

                         MHSI_QC_COMPUTE_START_TIME(
                                            info->start_date_time,
                                            *(param->e_handle),
                                            param->start_time,
                                            info->duration)
                    }
                    break;

                    case MHSI_QC_RESULT_ELEMENT_3:
                    {
                        info->event_rating = (uint8_t)((uint32_t)int_val[col_index]
                                                                & (uint8_t)0xFF);

                        info->content_nibbles = (uint8_t)(((uint32_t)int_val[col_index]
                                                                  >> CONTENT_NIBBLES_SHIFT)
                                                                    & (uint8_t)0xFF);
                    }
                    break;

                    case MHSI_QC_RESULT_ELEMENT_4:
                    {
                        info->user_nibbles = (uint8_t)((uint32_t)int_val[col_index] & USER_NIBBLES_MASK);
                    }
                    break;

                    default:
                    {
                    }
                    break;

                }
            }

            *event_found = (bool)true;
    }

    MHSI_QC_LOG_RETURN(("Exit."));
    return MHSI_INT_STATUS_OK;

}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEventByID
 *****************************************************************************/
 /*!
 *  @brief          This function fetches the event information for a given
 *                  event identifier, on a specific service.
 *
 *  @param[in]      event_id - event identifier.
 *  @param[in]      serv_key - s_handle from services.db. Identifies a service.
 *  @param[out]     info - pointer to MHSI_API_EVENT_INFO structure, into
 *                         which the result is to be filled.
 *  @param[out]     results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetEventByID(
                                            MHSI_API_EVENT_INFO* info,
                                            uint32_t serv_key,
                                            uint16_t event_id,
                                            uint8_t *results)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT* db_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_EVENT_CB_PARAM param = {0U};
    int32_t gs_handle[2] = {-1, -1};
    uint32_t start_key;
    uint32_t end_key;
    uint32_t e_handle;
    uint32_t index1;
    uint8_t index2;
    bool event_found = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;
    char preferred_lang[MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
    char def_lang[MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
    int indicator = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEventByID");
    MHSI_QC_LOG_FN_ENTRY();

    slot_crit.db_crit.file_index = g_mhsi_mru_file_index;

    do
    {
        if(NULL == info)
        {
            MHSI_QC_LOG_ERROR(("info is Null."));
            break;
        }

#if defined(USE_GRID_CACHE_MECHANISM)

        if(MHSI_INT_STATUS_OK != MHSI_QC_LockGridCacheMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockGridCacheMutex failed."));
            break;
        }

        MHSI_QC_LOG_INFO2(("serv_key: %u | event_id: %u", serv_key, event_id));

        for(index1 = (uint32_t)0; index1 < MHSI_QC_MAX_SERVICES_TO_CACHE; index1++)
        {
            if((f_mhsi_qc_grid_cache[index1].serv_key_index == serv_key)
                &&
               ((bool)true == f_mhsi_qc_grid_cache[index1].valid))
            {
                MHSI_QC_LOG_INFO2(("Service is cached. serv_key: %u",
                                  f_mhsi_qc_grid_cache[index1].serv_key_index));
                break;
            }
        }

        /* In case event_id is MHSI_INVALID_EVENT_ID, donot look into CACHED EVENTS as default event_id within
            f_mhsi_qc_grid_cache is initialized with 0xff */
        if(index1 < MHSI_QC_MAX_SERVICES_TO_CACHE  && event_id != MHSI_INVALID_EVENT_ID)
        {
            for(index2 = (uint8_t)0; index2 < MHSI_QC_MAX_CACHED_EVENTS; index2++)
            {
                if(f_mhsi_qc_grid_cache[index1].cached_events[index2].event_id
                                                               == event_id)
                {
                    event_found = (bool) true;
                    MHSI_QC_LOG_INFO2(("Event found. event_id : %u",
                                       f_mhsi_qc_grid_cache[index1].cached_events[index2].event_id));
                    break;
                }
            }

            if(index2 < MHSI_QC_MAX_CACHED_EVENTS)
            {
                memcpy(
                    info,
                    &(f_mhsi_qc_grid_cache[index1].cached_events[index2]),
                    sizeof(MHSI_API_EVENT_INFO));

                status = MHSI_INT_STATUS_OK;
            }
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockGridCacheMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockGridCacheMutex failed."));
            break;
        }
#endif
        if(status != MHSI_INT_STATUS_OK)
        {
            status = MHSI_QC_FindInSearchCacheForEventInformation(
                                                info,
                                                serv_key,
                                                event_id);
            if(MHSI_INT_STATUS_OK == status)
            {
                event_found = true;
                break;
            }
        }

        if(MHSI_INT_STATUS_NOT_OK == status)
        {
            param.info = info;

            while(!event_found)
            {
                slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;

                status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                         &db_slot,
                                         &slot_crit,
                                         (MHSI_CC_FILE_INFO*)NULL);

                /*
                 * QC has to proceed to request even if the file is FAILED.
                 * Reason is that other segments could be collected and the
                 * requested ID could be present in it
                 */
                if(MHSI_INT_STATUS_OK == status)
                {
                    param.start_time = db_slot->db_mgmt.start_date_time;

                    status = MHSI_QC_LockDBMutex(
                                            &(db_slot->db_mutex));

                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                        break;
                    }

                    mutex_locked = (bool)true;

                    if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                db_slot->prep_state,
                                QUERY_BY_EVENT_ID_PREPARED)) ==
                                                                (uint32_t)false)
                    {
                        status = MHSI_QC_PrepEventStmt(
                                                    db_slot,
                                                    f_mhsi_qc_event_query);

                        if(MHSI_INT_STATUS_OK != status)
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_PrepStringStmt failed."));
                            break;
                        }

                    }

                    start_key = (serv_key << SERVICE_HDL_INDEX_SHIFT);
                    MHSI_QC_LOG_INFO2(("start_key: %u", start_key));

                    end_key = (serv_key << SERVICE_HDL_INDEX_SHIFT) |
                                                                    END_TIME_MASK;
                    MHSI_QC_LOG_INFO2(("end_key: %u", end_key));

                    db_status = DBENGINE_API_BindInt(
                                    db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                                    (int)MHSI_QC_BIND_ELEMENT_1,
                                    (int)start_key);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                          "status: %d\n err_msg:%s",db_status,
                                         MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }

                    db_status = DBENGINE_API_BindInt(
                                    db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                                    (int)MHSI_QC_BIND_ELEMENT_2,
                                    (int)end_key);

                    if(DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                                          "status: %d\n err_msg:%s",db_status,
                                         MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }

                    db_status = DBENGINE_API_BindInt(
                                    db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                                    (int)MHSI_QC_BIND_ELEMENT_3,
                                    (int)event_id);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_3 failed."
                                          "status: %d\n err_msg:%s",db_status,
                                         MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }

                    param.e_handle = &e_handle;

                    status = MHSI_QC_DB_ExecPrepStmt(
                                        db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                                        (void*) &param,
                                        &event_found,
                                        (MHSI_QC_DB_PrepStmtCallBack)
                                                    MHSI_QC_EvtByIDCallback);

                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                            "err_msg:%s", status,
                                            MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                        break;
                    }

                    if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                        &(db_slot->db_mutex)))
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                        status = MHSI_INT_STATUS_NOT_OK;
                        event_found = (bool)false;
                        break;
                    }

                    mutex_locked = (bool)false;

                    status = MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot);

                    db_slot = NULL;

                    if (MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed: %d",
                                            status));
                        event_found = (bool)false;
                        break;
                    }
                }
                else
                {
                    if(MHSI_INT_STATUS_FILE_FAILED != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."
                                           "file_index: %u",
                                           slot_crit.db_crit.file_index ));
                        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                        break;
                    }
                }
                if(event_found)
                {
                    g_mhsi_mru_file_index = slot_crit.db_crit.file_index;
                }
                if(slot_crit.db_crit.file_index == g_mhsi_mru_file_index)
                {
                    slot_crit.db_crit.file_index = 0U;
                }
                slot_crit.db_crit.file_index += 1U;
                if(slot_crit.db_crit.file_index == g_mhsi_mru_file_index)
                {
                    slot_crit.db_crit.file_index += 1U;
                }
            }

            if(db_slot)
            {
                if(mutex_locked)
                {
                    if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                        &(db_slot->db_mutex)))
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                        status = MHSI_INT_STATUS_NOT_OK;
                        event_found = (bool)false;
                    }
                }

                if (MHSI_INT_STATUS_OK !=
                                MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    event_found = (bool)false;
                }
            }

            if(event_found)
            {
                if (true == MHSI_CFG_UsingServiceKeyReference())
                {
                    MHSI_QC_LOG_WARN(("Not supported to return service key reference for this scenario. See MHSI_USE_SERVICE_KEY_AS_REF"));
                }
                (void)MHSI_QC_GetServiceRefByHdl(serv_key, &(param.info->sref));

                status = MHSI_QC_GetStringHandle(
                                            param.start_time,
                                            *(param.e_handle),
                                            gs_handle);

                info->event_name[0] = NULL_TERMINATOR;
                info->event_name[1] = NULL_TERMINATOR;
                info->event_name_length = (uint16_t)0;

                info->event_description[0] = NULL_TERMINATOR;
                info->event_description[1] = NULL_TERMINATOR;
                info->event_description_length = (uint16_t)0;

                if(MHSI_INT_STATUS_OK == status)
                {
                    /* Get event_name from String DB.*/
                    status = MHSI_QC_GetString(
                                            MHSI_QC_STRING_TYPE_EVENT_NAME,
                                            gs_handle[0],
                                            info->event_name,
                                            NULL,
                                            &(info->event_name_length));

                    /* Get event_description from String DB.*/
                    status = MHSI_QC_GetString(
                                        MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS,
                                        gs_handle[1],
                                        info->event_description,
                                        NULL,
                                        &(info->event_description_length));
                }

                /* Assign default value */
                info->default_event_name[0] = NULL_TERMINATOR;
                info->default_event_name[1] = NULL_TERMINATOR;
                info->default_event_name_length = (uint16_t)0;

                if ((MHSI_INT_STATUS_OK == status) 
                        && (MHSI_CFG_IsDefaultLangStringDbSupported() == true))
                {
                    MHSI_CC_IFToQC_GetPrefLanguage(preferred_lang);
                    MHSI_CC_IFToQC_GetDefaultLanguage(def_lang);

#ifdef ENABLE_SAFEC_LIB_SUPPORT
                    if((EOK == strncmp_s((const char *)preferred_lang, strnlen_s(preferred_lang, MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS),
                       (const char *)def_lang, strnlen_s(def_lang, MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS), &indicator)) &&
                       (indicator == 0))
#else
                    if(strncmp((const char*)preferred_lang, (const char*)def_lang, (MHSI_QC_ISO_LANGUAGE_CODE_NUMBER_CHARS-1)) == 0)
#endif
                    {
                        info->default_event_name_length = info->event_name_length;
                        memcpy_s(info->default_event_name, MHSI_MAX_EVT_NAME_LEN,
                                        info->event_name, info->event_name_length);
                    }
                    else
                    {
                        status = MHSI_QC_GetDefaultStringHandle(
                                                    param.start_time,
                                                    *(param.e_handle),
                                                    gs_handle);

                        if(MHSI_INT_STATUS_OK == status)
                        {
                            /* Get default event_name from String DB.*/
                            status = MHSI_QC_GetDefaultString(
                                                    MHSI_QC_STRING_TYPE_EVENT_NAME,
                                                    gs_handle[0],
                                                    info->default_event_name,
                                                    NULL,
                                                    &(info->default_event_name_length));
                        }
                        /*Not bothered about the default string*/
                        status = MHSI_INT_STATUS_OK;
                    }
                    MHSI_QC_LOG_INFO1(("event_name[%s] default_event_name[%s]",
                                            info->event_name, info->default_event_name));
                }
            }
        }
    }while(flag);

    if(!event_found)
    {
        *results = (uint8_t)0;

        if(MHSI_INT_STATUS_NOT_OK == status)
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }

        else
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            MHSI_QC_LOG_INFO1(("Event not found."));
        }
    }

    else
    {
        *results = (uint8_t)1;

        status = MHSI_INT_STATUS_OK;

        MHSI_QC_LOG_INFO2(("event_name: %s",
                            info->event_name));

        MHSI_QC_LOG_INFO2(("default_event_name: %s | length: %d",
                            info->default_event_name, info->default_event_name_length));

        MHSI_QC_LOG_INFO2(("event_description: %s",
                            info->event_description));

        MHSI_QC_LOG_INFO2(("event_id: %u | duration: %u",
                            info->event_id, info->duration));

        MHSI_QC_LOG_INFO2(("start_date_time: %u | event_rating: %u",
                            info->start_date_time, info->event_rating));

        MHSI_QC_LOG_INFO2(("event_genre: %u | event_content: %u",
                            info->content_nibbles,info->user_nibbles));

    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

#if defined(USE_GRID_CACHE_MECHANISM)
/*******************************************************************************
 *  Function Name : MHSI_QC_UpdateGridCache
 ******************************************************************************/
 /*!
 *  @brief          Function to update the Grid Cache for faster retrieval of
 *                  previously fetched events.
 *                  The Grid Cache is an array capable of caching
 *                  an MHSI_QC_MAX_CACHED_EVENTS number of events for
 *                  MHSI_QC_MAX_SERVICES_TO_CACHE services. It is used in a
 *                  circular manner.
 *
 *  @return         void
 ******************************************************************************/
static void MHSI_QC_UpdateGridCache(
                                    uint32_t serv_key,
                                    const MHSI_API_EVENT_INFO* info)
/******************************************************************************/
{
    uint32_t cache_index,evt_index;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UpdateGridCache");
    MHSI_QC_LOG_PARAMS(("Entry."));

    do
    {

        if(NULL == info)
        {
            MHSI_QC_LOG_ERROR(("info is Null."));
            break;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_LockGridCacheMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockGridCacheMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        for(cache_index = (uint32_t)0; cache_index < MHSI_QC_MAX_SERVICES_TO_CACHE; cache_index++)
        {
            if((f_mhsi_qc_grid_cache[cache_index].serv_key_index == serv_key)
                &&
              ((bool)true == f_mhsi_qc_grid_cache[cache_index].valid))
            {
                MHSI_QC_LOG_INFO2(("Service is already cached. serv_key: %u",
                                   serv_key));
                break;
            }
        }

        if(MHSI_QC_MAX_SERVICES_TO_CACHE == cache_index)
        {
            memset(
                    &f_mhsi_qc_grid_cache[f_mhsi_qc_grid_cache_index],
                    0xFF,
                    sizeof(MHSI_QC_GRID_CACHE_ELEM));

            cache_index = f_mhsi_qc_grid_cache_index;

            f_mhsi_qc_grid_cache[cache_index].serv_key_index = serv_key;
            f_mhsi_qc_grid_cache[cache_index].event_index = 0U;
            f_mhsi_qc_grid_cache[cache_index].valid = (bool)true;

            f_mhsi_qc_grid_cache_index++;
            f_mhsi_qc_grid_cache_index = f_mhsi_qc_grid_cache_index % MHSI_QC_MAX_SERVICES_TO_CACHE;
        }

        else
        {
            for(evt_index = (uint32_t)0; evt_index < MHSI_QC_MAX_CACHED_EVENTS; evt_index++)
            {
                if(f_mhsi_qc_grid_cache[cache_index].cached_events[evt_index].event_id
                                                                == info->event_id)
                {
                    MHSI_QC_LOG_INFO2(("Event is already cached. event_id : %u",
                                       info->event_id));

                    memcpy(
                    &(f_mhsi_qc_grid_cache[cache_index].cached_events[evt_index]),
                    info,
                    sizeof(MHSI_API_EVENT_INFO));

                    break;
                }
            }

            if(MHSI_QC_MAX_CACHED_EVENTS != evt_index)
            {
                break;
            }
        }

        evt_index = f_mhsi_qc_grid_cache[cache_index].event_index;

        memcpy(
            &(f_mhsi_qc_grid_cache[cache_index].cached_events[evt_index]),
            info,
            sizeof(MHSI_API_EVENT_INFO));

        (f_mhsi_qc_grid_cache[cache_index].event_index)++;
        (f_mhsi_qc_grid_cache[cache_index].event_index) %= MHSI_QC_MAX_CACHED_EVENTS;

    }while(flag);

    if(mutex_locked)
    {
        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockGridCacheMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockGridCacheMutex failed."));
        }
    }

    MHSI_QC_LOG_RETURN(("Exit."));

}
#endif
/******************************************************************************
 *  Function Name : MHSI_QC_GetString
 *****************************************************************************/
/*!
 *  @brief          This function fetches the string from the string database
 *                  using the given string handle.
 *
 *  @param[in]      string_type - specifies if the string sought is a name
 *                                or a description.
 *  @param[in]      string_handle - gs_handle of the string to fetched.
 *  @param[out]     string - the string fetched from the string database is
 *                           copied to the location pointed by this param.
 *  @param[out]     str_len - holds the length, in bytes, of the string fetched
 *                            from string database.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetString(
                                MHSI_QC_STRING_TYPE string_type,
                                int32_t string_handle,
                                char* string,
                                SYSTEMSTRING_Handle* system_string,
                                uint16_t* str_len)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT* db_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_GET_STRING_CONTENT string_content;
    bool string_found = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;
    uint32_t s_handle = 0U;
    char str_hdl[MHSI_INT_MAX_CHARS_IN_UINT32];
    int s_hdl_len = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetString");
    MHSI_QC_LOG_FN_ENTRY();
    MHSI_QC_LOG_PARAMS(("string_handle: %d", string_handle));

    if(MHSI_INVALID_GS_HANDLE == string_handle)
    {
        MHSI_QC_LOG_WARN(("String handle is invalid"));
    }
    else
    {
        do
        {
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_KEY;
            slot_crit.db_crit.key = (uint32_t)string_handle;
            slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

            status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_STRING,
                                     &db_slot,
                                     &slot_crit,
                                     (MHSI_CC_FILE_INFO*)NULL);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."));
                break;
            }

            status = MHSI_QC_LockDBMutex(
                                    &(db_slot->db_mutex));

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                break;
            }

            mutex_locked = (bool)true;

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                        db_slot->prep_state,
                        QUERY_GET_STRING_PREPARED)) == (uint32_t)false)
            {
                status = MHSI_QC_PrepStringStmt(
                                            db_slot,
                                            f_mhsi_qc_str_query);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_PrepStringStmt failed."));
                    break;
                }

            }

            string_content.char_set = db_slot->char_set;
            string_content.string = string;
            string_content.system_string = system_string;
            string_content.str_len = str_len;
            string_content.string_type = string_type;


            s_handle = (uint32_t)string_handle;

            /* If the value > INT_MAX, Convert string handle to character string
               and bind as text since sqlite doesn't have bind unsigned int support */

            if (s_handle <= (uint32_t)INT_MAX)
            {
                db_status = DBENGINE_API_BindInt(
                                db_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string,
                                (int)MHSI_QC_BIND_ELEMENT_1,
                                (int)string_handle);
            }
            else
            {
                MHSI_QC_LOG_INFO1(("Binding string handle (Unsigned %u) as Text as it exceeds the MAX integer limit[%u]",
                                        s_handle,
                                        (uint32_t)INT_MAX));
                s_hdl_len = snprintf(str_hdl, MHSI_INT_MAX_CHARS_IN_UINT32, "%u",s_handle);

                db_status = DBENGINE_API_BindText(
                                db_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string,
                                (int)MHSI_QC_BIND_ELEMENT_1,
                                str_hdl,
                                s_hdl_len);
            }
            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s", db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            status = MHSI_QC_DB_ExecPrepStmt(
                            db_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string,
                            (void*)&string_content,
                            &string_found,
                            (MHSI_QC_DB_PrepStmtCallBack)
                                    MHSI_QC_GetStringCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                    "err_msg:%s", status, MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                break;
            }
            if(!string_found)
            {
                MHSI_QC_LOG_ERROR(("String Not Found"));
                status = MHSI_INT_STATUS_NOT_OK;
            }

        }while(flag);

        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(db_slot)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_STRING, db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(string != NULL)
        {
            MHSI_QC_LOG_INFO2(("string: %s", string));
            MHSI_QC_LOG_INFO2(("string_len: %u", *str_len));
        }

    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_GetStringHandle
 *****************************************************************************/
/*!
 *  @brief          This function fetches the name_handle, short_descr_handle
 *                  from the string index table using the given e_handle.
 *
 *  @param[in]      event_seg_start_time - is the start time of the event
 *                                         segment which holds the e_handle
 *                                         and is used to fetch the apt
 *                                         string DB, from which the string
 *                                         handles are retrieved.
 *  @param[in]      e_handle - gs_handles are fetched for this e_handle.
 *  @param[out]     gs_handle - the fetched gs_handles are returned through
 *                              this pointer.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
 MHSI_INT_STATUS MHSI_QC_GetStringHandle(
                                uint32_t event_seg_start_time,
                                uint32_t e_handle,
                                int32_t* gs_handle)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* str_slot = NULL;
    bool string_handles_found = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetStringHandle");
    MHSI_QC_LOG_FN_ENTRY();
    MHSI_QC_LOG_PARAMS(("event_seg_start_time: %u | e_handle: %d "
                       , event_seg_start_time, e_handle));


/* Fetch String DB by date to access String Index Table. */
    slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
    slot_crit.db_crit.date_time = event_seg_start_time;
    slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;
    do
    {
        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_STRING,
                                 &str_slot,
                                 &slot_crit,
                                 (MHSI_CC_FILE_INFO*)NULL);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."));
            break;
        }

        status = MHSI_QC_LockDBMutex(
                                &(str_slot->db_mutex));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                    str_slot->prep_state,
                    QUERY_GET_STRING_HANDLE_PREPARED)) == (uint32_t)false)
        {
            status = MHSI_QC_PrepStringStmt(
                                        str_slot,
                                        f_mhsi_qc_str_query);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_PrepStringStmt failed."));
                break;
            }
        }


        db_status = DBENGINE_API_BindInt(
                    str_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string_handle,
                    (int)MHSI_QC_BIND_ELEMENT_1,
                    (int)e_handle);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(str_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(
                    str_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string_handle,
                    (void*)gs_handle,
                    &string_handles_found,
                    (MHSI_QC_DB_PrepStmtCallBack)
                            MHSI_QC_GetStringHandleCallback);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                "err_msg:%s", status, MHSI_QC_DBErrorMsg(str_slot->db_handle)));
            break;
        }

    }while(flag);

    if(mutex_locked)
    {
        if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(str_slot->db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(str_slot)
    {
        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_STRING, str_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }


    if(string_handles_found)
    {
        MHSI_QC_LOG_RETURN(("event_seg_start_time: %u | e_handle: %d "
                           "gs_handle[0]: %d | gs_handle[1]: %d",
                           event_seg_start_time, e_handle,
                           gs_handle[0], gs_handle[1]));
    }

    else
    {
        MHSI_QC_LOG_INFO1(("String handles were not found for e_handle: %u, evt_seg_start_time: %u",
                            e_handle,
                            event_seg_start_time));
        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_GetDefaultString
 *****************************************************************************/
/*!
 *  @brief          This function fetches the string from the string database
 *                  using the given string handle.
 *
 *  @param[in]      string_type - specifies if the string sought is a name
 *                                or a description.
 *  @param[in]      string_handle - gs_handle of the string to fetched.
 *  @param[out]     string - the string fetched from the string database is
 *                           copied to the location pointed by this param.
 *  @param[out]     str_len - holds the length, in bytes, of the string fetched
 *                            from string database.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetDefaultString(
                                MHSI_QC_STRING_TYPE string_type,
                                int32_t string_handle,
                                char* string,
                                SYSTEMSTRING_Handle* system_string,
                                uint16_t* str_len)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT* db_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_GET_STRING_CONTENT string_content;
    bool string_found = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;
    uint32_t s_handle = 0U;
    char str_hdl[MHSI_INT_MAX_CHARS_IN_UINT32];
    int s_hdl_len = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetDefaultString");
    MHSI_QC_LOG_FN_ENTRY();
    MHSI_QC_LOG_PARAMS(("string_handle: %d", string_handle));

    if(MHSI_INVALID_GS_HANDLE == string_handle)
    {
        MHSI_QC_LOG_WARN(("String handle is invalid"));
    }
    else
    {
        do
        {
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_KEY;
            slot_crit.db_crit.key = (uint32_t)string_handle;
            slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_DEFAULT_LANG;

            status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_STRING,
                                     &db_slot,
                                     &slot_crit,
                                     (MHSI_CC_FILE_INFO*)NULL);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."));
                break;
            }

            status = MHSI_QC_LockDBMutex(
                                    &(db_slot->db_mutex));

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                break;
            }

            mutex_locked = (bool)true;

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                        db_slot->prep_state,
                        QUERY_GET_STRING_PREPARED)) == (uint32_t)false)
            {
                status = MHSI_QC_PrepStringStmt(
                                            db_slot,
                                            f_mhsi_qc_str_query);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_PrepStringStmt failed."));
                    break;
                }
            }

            string_content.char_set = db_slot->char_set;
            string_content.string = string;
            string_content.system_string = system_string;
            string_content.str_len = str_len;
            string_content.string_type = string_type;
            s_handle = (uint32_t)string_handle;

            /* If the value > INT_MAX, Convert string handle to character string
               and bind as text since sqlite doesn't have bind unsigned int support */

            if (s_handle <= (uint32_t)INT_MAX)
            {
                db_status = DBENGINE_API_BindInt(
                                db_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string,
                                (int)MHSI_QC_BIND_ELEMENT_1,
                                (int)string_handle);
            }
            else
            {
                MHSI_QC_LOG_INFO1(("Binding string handle (Unsigned %u) as Text as it exceeds the MAX integer limit[%u]",
                                        s_handle,
                                        (uint32_t)INT_MAX));
                s_hdl_len = snprintf(str_hdl, MHSI_INT_MAX_CHARS_IN_UINT32, "%u",s_handle);

                db_status = DBENGINE_API_BindText(
                                db_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string,
                                (int)MHSI_QC_BIND_ELEMENT_1,
                                str_hdl,
                                s_hdl_len);
            }

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s", db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            status = MHSI_QC_DB_ExecPrepStmt(
                            db_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string,
                            (void*)&string_content,
                            &string_found,
                            (MHSI_QC_DB_PrepStmtCallBack)
                                    MHSI_QC_GetStringCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                    "err_msg:%s", status, MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                break;
            }

            if(!string_found)
            {
                MHSI_QC_LOG_ERROR(("String Not Found"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }while(flag);

        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(db_slot)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_STRING, db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(string != NULL)
        {
            MHSI_QC_LOG_INFO2(("string: %s", string));
            MHSI_QC_LOG_INFO2(("string_len: %u", *str_len));
        }
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetDefaultStringHandle
 *****************************************************************************/
/*!
 *  @brief          This function fetches the name_handle, short_descr_handle
 *                  from the string index table using the given e_handle.
 *
 *  @param[in]      event_seg_start_time - is the start time of the event
 *                                         segment which holds the e_handle
 *                                         and is used to fetch the apt
 *                                         string DB, from which the string
 *                                         handles are retrieved.
 *  @param[in]      e_handle - gs_handles are fetched for this e_handle.
 *  @param[out]     gs_handle - the fetched gs_handles are returned through
 *                              this pointer.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
 MHSI_INT_STATUS MHSI_QC_GetDefaultStringHandle(
                                uint32_t event_seg_start_time,
                                uint32_t e_handle,
                                int32_t* gs_handle)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* str_slot = NULL;
    bool string_handles_found = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetDefaultStringHandle");
    MHSI_QC_LOG_FN_ENTRY();
    MHSI_QC_LOG_PARAMS(("event_seg_start_time: %u | e_handle: %d "
                       , event_seg_start_time, e_handle));

    /* Fetch Default String DB by date to access String Index Table. */
    slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
    slot_crit.db_crit.date_time = event_seg_start_time;
    slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_DEFAULT_LANG;
    do
    {
        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_STRING,
                                 &str_slot,
                                 &slot_crit,
                                 (MHSI_CC_FILE_INFO*)NULL);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."));
            break;
        }

        status = MHSI_QC_LockDBMutex(
                                &(str_slot->db_mutex));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                    str_slot->prep_state,
                    QUERY_GET_STRING_HANDLE_PREPARED)) == (uint32_t)false)
        {
            status = MHSI_QC_PrepStringStmt(
                                        str_slot,
                                        f_mhsi_qc_str_query);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_PrepStringStmt failed."));
                break;
            }
        }

        db_status = DBENGINE_API_BindInt(
                    str_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string_handle,
                    (int)MHSI_QC_BIND_ELEMENT_1,
                    (int)e_handle);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(str_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(
                    str_slot->prep_stmt.str_prep_stmt.prep_stmt_get_string_handle,
                    (void*)gs_handle,
                    &string_handles_found,
                    (MHSI_QC_DB_PrepStmtCallBack)
                            MHSI_QC_GetStringHandleCallback);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                "err_msg:%s", status, MHSI_QC_DBErrorMsg(str_slot->db_handle)));
            break;
        }
    }while(flag);

    if(mutex_locked)
    {
        if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(str_slot->db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(str_slot)
    {
        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_STRING, str_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(string_handles_found)
    {
        MHSI_QC_LOG_RETURN(("event_seg_start_time: %u | e_handle: %d "
                           "gs_handle[0]: %d | gs_handle[1]: %d",
                           event_seg_start_time, e_handle,
                           gs_handle[0], gs_handle[1]));
    }

    else
    {
        MHSI_QC_LOG_INFO1(("String handles were not found for e_handle: %u, evt_seg_start_time: %u",
                            e_handle,
                            event_seg_start_time));
        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetContentID
 *****************************************************************************/
 /*!
 *  @brief          This function fetches the content identifier by decoding
 *                  the BinXML fragment.
 *
 *  @param[in]      binxml_fragment - fragment from which the extraction of
 *                                    the content id is to be attempted.
 *  @param[out]     info - pointer to MHSI_API_CONTENT_IDENTIFIER structure,
 *                         into which the result is to be filled.
 *  @param[out]     num_of_results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetContentID(
                            const MHSI_API_CONTENT_IDENTIFIER* info,
                            char* binxml_fragment,
                            uint8_t* num_of_results)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_QC_EVENT_SCHEMA_FIELDS event_fields;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetContentID");
    MHSI_QC_LOG_FN_ENTRY();

    event_fields.required_fields = MHSI_QC_EVT_SCHEMA_FIELD_OPPV;

    memset(
        event_fields.oppv_identifier,
        0,
        MHSI_QC_MAX_OPPV_CODE_SIZE);

    binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_EVENT;
    binxml_param.tag = NULL;
    binxml_param.binxml_output.evt_schema_output = &event_fields;

    status = MHSI_QC_DecodeBinXML(
                                binxml_fragment,
                                &binxml_param);

    if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
        *num_of_results = (uint8_t)0;
    }

    else
    {
        if(event_fields.oppv_identifier[0] != 0)
        {
            MHSI_QC_LOG_INFO2(("Identifier is not NULL %c %c %c%c %c",
                                    event_fields.oppv_identifier[0],
                                    event_fields.oppv_identifier[1],
                                    event_fields.oppv_identifier[2],
                                    event_fields.oppv_identifier[3],
                                    event_fields.oppv_identifier[4]));
            strncpy(info->oppv_identifier, event_fields.oppv_identifier, MHSI_QC_MAX_OPPV_CODE_SIZE);
            *num_of_results = (uint8_t)1;
        }

        else
        {
            *num_of_results = (uint8_t)0;
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}


/******************************************************************************
 *  Function Name : MHSI_QC_GetRecordReplayInfo
 *****************************************************************************/
 /*!
 *  @brief          This function fetches the Record/Replay info by decoding
 *                  the BinXML fragment.
 *
 *  @param[in]      binxml_fragment - fragment from which the extraction of
 *                                    the Record/Replay info is to be attempted.
 *  @param[out]     info - pointer to MHSI_API_REC_REPLAY structure,
 *                         into which the result is to be filled.
 *  @param[out]     num_of_results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetRecordReplayInfo(
                                        MHSI_API_REC_REPLAY* info,
                                        char* binxml_fragment,
                                        uint8_t* num_of_results)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_QC_EVENT_SCHEMA_FIELDS event_fields;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetRecordReplayInfo");
    MHSI_QC_LOG_FN_ENTRY();

    event_fields.required_fields = MHSI_QC_EVT_SCHEMA_FIELD_REC_REPLAY;
    memset(
        &(event_fields.xtv_record_replay),
        0xFF,
        sizeof(MHSI_QC_RECORD_REPLAY_TYPE));

    binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_EVENT;
    binxml_param.tag = NULL;
    binxml_param.binxml_output.evt_schema_output = &event_fields;

    status = MHSI_QC_DecodeBinXML(
                                binxml_fragment,
                                &binxml_param);

    if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
        *num_of_results = (uint8_t)0;
    }

    else
    {
        if((event_fields.xtv_record_replay.record != 0xFFFFFFFF)
            &&
           (event_fields.xtv_record_replay.replay != 0xFFFFFFFF))
        {
            info->record = event_fields.xtv_record_replay.record;
            info->replay = event_fields.xtv_record_replay.replay;
            *num_of_results = (uint8_t)1;
        }

        else
        {
            *num_of_results = (uint8_t)0;
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_GetPurchaseInfo
 *****************************************************************************/
 /*!
 *  @brief          This function fetches the purchase info by decoding
 *                  the BinXML fragment.
 *
 *  @param[in]      binxml_fragment - fragment from which the extraction of
 *                                    the purchase info is to be attempted.
 *  @param[in]      num_of_elements - number of purchase info elements sought
                                      by the caller.
 *  @param[out]     info - pointer to MHSI_API_PURCHASE_INFO structure,
 *                         into which the result is to be filled.
 *  @param[out]     num_of_results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetPurchaseInfo(
                                    MHSI_API_PURCHASE_INFO* info,
                                    const MHSI_API_EVENT_INPUT_PURCHASE_INFO* input,
                                    char* binxml_fragment,
                                    uint8_t* num_of_results)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_QC_EVENT_SCHEMA_FIELDS event_fields = {0U};
    int32_t l_index = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetPurchaseInfo");
    MHSI_QC_LOG_FN_ENTRY();

    event_fields.required_fields = MHSI_QC_EVT_SCHEMA_FIELD_PURCHASE;
    memset(
        event_fields.price,
        0xFF,
        (size_t)(sizeof(MHSI_QC_PRICE_TYPE) * (uint32_t)MHSI_QC_MAX_PRICE_OCCURRENCES));

    *num_of_results = 0U;

    binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_EVENT;
    binxml_param.tag = NULL;
    binxml_param.binxml_output.evt_schema_output = &event_fields;

    status = MHSI_QC_DecodeBinXML(
                                binxml_fragment,
                                &binxml_param);

    if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
    }

    else
    {
        for(l_index = 0; (l_index <= event_fields.price_index) &&
                            (l_index < MHSI_QC_MAX_PRICE_OCCURRENCES); l_index++)
        {
            if((0 == event_fields.price_index) &&
               (0xFFFFFFFF == event_fields.price[l_index].currency_id))
            {
                info->price = (uint16_t)event_fields.price[l_index].price;
                *num_of_results = 1U;
                break;
            }

            else
            if((event_fields.price[l_index].currency_id) ==
                                                (input->currency_id))
            {
                info->price = (uint16_t)event_fields.price[l_index].price;
                *num_of_results = 1U;
                break;
            }

            else
            {
                status = status;        /* To deal with Klocwork */
            }
        }

        if(!(*num_of_results))
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetCRIDInfo
 *****************************************************************************/
 /*!
 *  @brief          This function fetches the CRID info by decoding
 *                  the BinXML fragment.
 *
 *  @param[in]      binxml_fragment - fragment from which the extraction of
 *                                    the CRID info is to be attempted.
 *  @param[out]     info - pointer to MHSI_API_CRID_INFO structure,
 *                         into which the result is to be filled.
 *  @param[out]     num_of_results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetCRIDInfo(
                                MHSI_API_CRID_INFO* info,
                                char* binxml_fragment,
                                uint8_t* num_of_results)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_QC_CONTENT_SCHEMA_FIELDS content = {0U};
    int32_t index_value = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetCRIDInfo");
    MHSI_QC_LOG_FN_ENTRY();

    binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_CONTENT;
    binxml_param.tag = NULL;
    binxml_param.binxml_output.content_schema_output = &content;

    content.required_fields = MHSI_QC_CONT_SCHEMA_FIELD_GROUP;
    memset(
        &(content.program_id),
        0xFF,
        sizeof(MHSI_QC_PROGRAM_ID_TYPE));

    *num_of_results = (uint8_t)0;

    status = MHSI_QC_DecodeBinXML(
                        binxml_fragment,
                        &binxml_param);

    if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
    }

    else
    {
       if((content.program_id.program_id != 0xFFFFFFFF) &&
                                    (content.program_id.expiry != 0xFFFFFFFF))
       {
           info->program_id = content.program_id.program_id;
           info->program_expiration_time = content.program_id.expiry;

            for(index_value = 0; (index_value <= content.group_index) &&
                                       (index_value < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE);
                                                                    index_value++)
            {
                info->group_info[index_value].group_type =
                        (MHSI_API_GROUP_TYPE)content.group[index_value].group_type;
                info->group_info[index_value].group_id =
                                    (content.group[index_value].handle_ref);

                status = MHSI_QC_GetExpirationTime(
                            content.group[index_value].handle_ref,
                            &(info->group_info[index_value].group_expiration_time));

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_GetExpirationTime failed 0x%X", status));
                }
            }

            info->num_of_groups = (uint8_t)index_value;

            if(!(info->num_of_groups))
            {
                *num_of_results = 0U;
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            }

            else
            {
                *num_of_results = 1U;
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetGroupTypeAndID
 *****************************************************************************/
 /*!
 *  @brief          This function fetches the group type and ID by decoding
 *                  the BinXML fragment.
 *
 *  @param[in]      binxml_fragment - fragment from which the extraction of
 *                                    group type and ID is to be attempted.
 *  @param[out]     info - pointer to MHSI_API_GROUP_TYPE_INFO structure,
 *                         into which the result is to be filled.
 *  @param[out]     num_of_results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetGroupTypeAndID(
                                    MHSI_API_GROUP_TYPE_INFO* info,
                                    char* binxml_fragment,
                                    uint8_t* num_of_results)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_QC_CONTENT_SCHEMA_FIELDS content = {0U};
    int32_t index_value = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetGroupTypeAndID");
    MHSI_QC_LOG_FN_ENTRY();

    binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_CONTENT;
    binxml_param.tag = NULL;
    binxml_param.binxml_output.content_schema_output = &content;

    content.required_fields = MHSI_QC_CONT_SCHEMA_FIELD_GROUP;

    status = MHSI_QC_DecodeBinXML(
                        binxml_fragment,
                        &binxml_param);

    if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
        *num_of_results = 0U;
    }

    else
    {
        for(index_value = 0; (index_value <= content.group_index) &&
                                       (index_value < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE);
                                                            index_value++)
        {
            info->group_type[index_value] =
                   (MHSI_API_GROUP_TYPE)(content.group[index_value].group_type);
            info->group_id[index_value] =
                                (content.group[index_value].handle_ref);
        }

        *num_of_results = (uint8_t)index_value;

        if(0 == index_value)
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_ContentFragmentCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_content_frag.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ContentFragmentCallback(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results)
/******************************************************************************/
{
    bool* event_found = (bool*)results;
    MHSI_QC_CONTENT_FRAG_CB_PARAM* param = (MHSI_QC_CONTENT_FRAG_CB_PARAM*)p_arg;

    /*
     * SELECT C.binxml_fragment
     * FROM Content AS C
     * WHERE C.c_handle IN
     * (SELECT E.c_handle FROM Event AS E
     *  WHERE ((E.e_handle >> 19) = :A)AND E.event_id=:B
     *  LIMIT 1);
     */

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ContentFragmentCallback");
    MHSI_QC_LOG_PARAMS(("Entry"));

    str_val = str_val;
    argc    = argc;

    *event_found = (bool)true;

    *(param->flags) = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];

    if(str_val[MHSI_QC_RESULT_ELEMENT_0])
    {
        *(param->fragment) = (char*)MHSI_QC_MALLOC((uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_0] + 1U);

        if(*(param->fragment))
        {
            memcpy(*(param->fragment),
                   str_val[MHSI_QC_RESULT_ELEMENT_0],
                   (size_t)str_len[MHSI_QC_RESULT_ELEMENT_0]);
            (*(param->fragment))[str_len[MHSI_QC_RESULT_ELEMENT_0]] = NULL_TERMINATOR;
        }

        else
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
        }
    }

    else
    {
        MHSI_QC_LOG_ERROR(("Null Fragment from database."));
    }

    MHSI_QC_LOG_RETURN(("Exit."));
    return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetContentFragment
 *****************************************************************************/
 /*!
 *  @brief          The function attempts to get event information from the
 *                  databases based on the given event identifier and the
 *                  input time window.
 *
 *  @param[in]      evt_id - event identifier.
 *  @param[in]      serv_key - s_handle from services.db. Identifies a service.
 *  @param[out]     fragment - the BinXML fragment from the Content table.
 *  @param[out]     flags - the flags column corresponding to the given event
 *                          from the Event DB.
 *
 *  @return         MHSI_INT_STATUS_OK - on successful retrieval of the fragment.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetContentFragment(
                                            uint32_t serv_hdl,
                                            uint16_t event_id,
                                            char** fragment,
                                            uint32_t* flags)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT* slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_CONTENT_FRAG_CB_PARAM cb_param;
    bool event_found = (bool)false;
    bool mutex_locked = (bool)false;
    uint32_t start_key = 0U;
    uint32_t end_key = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetContentFragment");
    MHSI_QC_LOG_FN_ENTRY();

    *fragment = NULL;

    cb_param.flags = flags;
    cb_param.fragment = fragment;

    /* Always search in the file index in which last event ID is found */
    slot_crit.db_crit.file_index = g_mhsi_mru_file_index;
    while(!event_found)
    {
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
        status = MHSI_QC_FetchDB(
                        MHSI_INT_FILE_TYPE_EVENT,
                        &slot,
                        &slot_crit,
                        (MHSI_CC_FILE_INFO*)NULL);

        /*
         * QC has to proceed to request even if the file is FAILED.
         * Reason is the other segments could be collected and the
         * requested ID could be present in it
         */
        if(MHSI_INT_STATUS_OK == status)
        {
            status = MHSI_QC_LockDBMutex(
                                    &(slot->db_mutex));

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                break;
            }

            mutex_locked = (bool)true;

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                        slot->prep_state,
                        QUERY_GET_CONTENT_FRAGMENT_PREPARED)) ==
                                                        (uint32_t)false)
            {
                status = MHSI_QC_PrepEventStmt(
                                            slot,
                                            f_mhsi_qc_event_query);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_PrepStringStmt failed."));
                    break;
                }

            }

            start_key = (serv_hdl << SERVICE_HDL_INDEX_SHIFT);
            MHSI_QC_LOG_INFO2(("start_key: %u", start_key));

            end_key = (serv_hdl << SERVICE_HDL_INDEX_SHIFT) |
                                                            END_TIME_MASK;
            MHSI_QC_LOG_INFO2(("end_key: %u", end_key));

            db_status = DBENGINE_API_BindInt(
                            slot->prep_stmt.evt_prep_stmt.prep_stmt_content_frag,
                            (int)MHSI_QC_BIND_ELEMENT_1,
                            (int)start_key);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                            slot->prep_stmt.evt_prep_stmt.prep_stmt_content_frag,
                            (int)MHSI_QC_BIND_ELEMENT_2,
                            (int)end_key);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                            slot->prep_stmt.evt_prep_stmt.prep_stmt_content_frag,
                            (int)MHSI_QC_BIND_ELEMENT_3,
                            (int)event_id);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_3 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            status = MHSI_QC_DB_ExecPrepStmt(
                                slot->prep_stmt.evt_prep_stmt.prep_stmt_content_frag,
                                &cb_param,
                                &event_found,
                                (MHSI_QC_DB_PrepStmtCallBack)
                                            MHSI_QC_ContentFragmentCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                    "err_msg:%s", status,
                                    MHSI_QC_DBErrorMsg(slot->db_handle)));
                break;
            }

            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            mutex_locked = (bool)false;

            status = MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, slot);

            slot = NULL;

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed: %d",
                                    status));
                break;
            }
        }
        else
        {
            if(MHSI_INT_STATUS_FILE_FAILED != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."
                                   "file_index: %u",
                                   slot_crit.db_crit.file_index ));
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                break;
            }
        }
        /*!
         * Always start the search with the last file index used as the content
         * or event binxml fragment would be used extracted after getting the
         * information. Then proceed to search in other segments and skip the
         * number which you started with already.
         * This is to make guide faster in CFG B.
         */
        if(event_found)
        {
            g_mhsi_mru_file_index = slot_crit.db_crit.file_index;
        }
        if(slot_crit.db_crit.file_index == g_mhsi_mru_file_index)
        {
            slot_crit.db_crit.file_index = 0U;
        }
        slot_crit.db_crit.file_index += 1U;
        if(slot_crit.db_crit.file_index == g_mhsi_mru_file_index)
        {
            slot_crit.db_crit.file_index += 1U;
        }
    }

    if(slot)
    {
        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }

    }

    if((MHSI_INT_STATUS_NOT_OK == status) && (*fragment))
    {
        MHSI_QC_FREE(*fragment);
    }

    if((MHSI_INT_STATUS_OK == status) && !(*fragment))
    {
        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetContentFragmentField
 *****************************************************************************/
/*!
 *  @brief          This function fetches the values corresponding to the
 *                  request, from the content binml fragment, for a given
 *                  event identifier, on a specific service.
 *
 *  @param[in]      api_type - identifies the calling api as an mhsi group
 *                             group or event api. This is necessary since
 *                             MHSI_API_EVENT_REQUEST_TYPE and
 *                             MHSI_API_GROUP_REQUEST_TYPE have identical
 *                             values. Depending on the api_type, the request
 *                             is interpreted to choose the correct callback
 *                             and callback parameter.
 *  @param[in]      request - is a request belonging to either
 *                            MHSI_API_EVENT_REQUEST_TYPE or
 *                            MHSI_API_GROUP_REQUEST_TYPE.
 *  @param[in]      event_id - event identifier.
 *  @param[in]      serv_key - s_handle from services.db. Identifies a service.
 *  @param[in]      num_of_elements - for a field having multiple values/set of
 *                                    values in the binxml fragment,
 *                                    only these many values/set of values
 *                                    are returned as part of the result.
 *  @param[out]     info - pointer to an apt structure, depending on the
 *                         request, to be passed as a parameter to the callback.
 *  @param[out]     num_of_results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetContentFragmentField(
                                            MHSI_API_GROUP_REQUEST_TYPE request,
                                            void* info,
                                            uint32_t serv_hdl,
                                            uint16_t event_id,
                                            uint8_t* num_of_results)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    char* binxml_fragment = NULL;
    uint32_t flags = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetContentFragmentField");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_QC_GetContentFragment(
                                    serv_hdl,
                                    event_id,
                                    &binxml_fragment,
                                    &flags);

    if(status == MHSI_INT_STATUS_OK)
    {
        switch(request)
        {
            case MHSI_API_GROUP_REQUEST_GET_CRID_INFO:
            {
                if(flags & MHSI_QC_IS_SERIES)
                {
                    status = MHSI_QC_GetCRIDInfo(
                                        (MHSI_API_CRID_INFO*)info,
                                        binxml_fragment,
                                        num_of_results);
                }

                else
                {
                    status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                }
            }
            break;

            case MHSI_API_GROUP_REQUEST_GET_GROUP_TYPE:
            {
                if(flags & MHSI_QC_IS_SERIES)
                {
                    status = MHSI_QC_GetGroupTypeAndID(
                                       (MHSI_API_GROUP_TYPE_INFO*)info,
                                        binxml_fragment,
                                        num_of_results);
                }

                else
                {
                    status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                }

            }
            break;

            default:
            {
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }

        if(binxml_fragment != NULL)
        {
            MHSI_QC_FREE(binxml_fragment);
        }
    }

    else
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_GetContentFragment failed."));
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetWindowEventsCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_get_win_events.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetWindowEventsCallback(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results)
/******************************************************************************/
{
    MHSI_API_CRID_INFO crid_info;
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_OK;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_API_GRID_EVENT_INFO* info;
    MHSI_QC_GRID_CB_PARAM* param;
    int32_t gs_handle[2]= {-1, -1};
    uint8_t* l_result = NULL;
    char* binxml_fragment = NULL;
    uint32_t duration;
    uint32_t event_id;
    uint32_t start_time;
    uint32_t e_handle;
    uint32_t seg_start_time;
    uint8_t num_of_crid_results;
    uint8_t user_nibbles_loc = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetWindowEventsCallback");
    MHSI_QC_LOG_PARAMS(("Entry"));

    /*
     * SELECT E.e_handle,E.event_id,E.duration,E.genre_rating,E.flags,
              E.binxml_fragment,C.binxml_fragment
     * FROM Event AS E Content AS C
     * WHERE E.e_handle > :ST_KEY AND E.e_handle < :END_KEY "
     * AND (E.c_handle = C.c_handle)     */

    str_val = str_val;
    str_len = str_len;

    if((p_arg != NULL) && (argc == (int32_t)MHSI_QC_RESULT_ELEMENT_7) )
    {
        param = (MHSI_QC_GRID_CB_PARAM*)p_arg;
        info = (param->info);
        seg_start_time = param->seg_start_time;

        e_handle = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];
        event_id = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];
        duration = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_2];

        MHSI_QC_COMPUTE_START_TIME(
                            start_time,
                            e_handle,
                            seg_start_time,
                            duration)

        if((param->win_end_time > start_time)&&
           (param->win_start_time <= (start_time + duration)))
        {
            /*
             *Start time is computed by subtracting duration from end time.
             *Store end time into the start time field to begin the calculation.
             *Add Segment start time to this value to get the epoch end time.
             */
            l_result = (uint8_t*)results;
            info += *l_result;

            info->start_date_time = start_time;
            status = MHSI_QC_GetStringHandle(param->seg_start_time,
                                             e_handle,
                                             gs_handle);

            info->event_name[0] = NULL_TERMINATOR;
            info->event_name[1] = NULL_TERMINATOR;
            info->event_name_length = (uint16_t)0;

            info->event_description[0] = NULL_TERMINATOR;
            info->event_description[1] = NULL_TERMINATOR;
            info->event_description_length = (uint16_t)0;

            if(MHSI_INT_STATUS_OK == status)
            {
                /* Get event_name from String DB.*/
                status = MHSI_QC_GetString(
                                        MHSI_QC_STRING_TYPE_EVENT_NAME,
                                        gs_handle[0],
                                        info->event_name,
                                        NULL,
                                        &(info->event_name_length));

                /* Get event_description from String DB. */
                status = MHSI_QC_GetString(
                                    MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS,
                                    gs_handle[1],
                                    info->event_description,
                                    NULL,
                                    &(info->event_description_length));

            }
            /*
             * return OK always even if e_handle is not found in string_index
             * table itself: otherwise SqLite will not give CB from then onwards
             * for teh rest of the events.
             * This is an edge case where String DB is not generated with e_handle
             * for few events: returning OK does not cause any issues
             */
            status = MHSI_INT_STATUS_OK;
            info->event_id = (uint16_t)event_id;

            info->duration = duration;
            /* Subtract duration from epoch end time to get epoch start time.*/

            info->event_rating = (uint8_t)((uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_3] & (uint8_t)0xFF);

            info->content_nibbles = (uint8_t)(((uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_3] >> CONTENT_NIBBLES_SHIFT)
                                                                    & (uint8_t)0xFF);

            user_nibbles_loc = (uint8_t)((uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_4]);
            info->user_nibbles = user_nibbles_loc & USER_NIBBLES_MASK;


            if(user_nibbles_loc & MHSI_QC_IS_SERIES)
            {
                if(str_val[MHSI_QC_RESULT_ELEMENT_6])
                {
                    binxml_fragment = (char*)MHSI_QC_MALLOC((uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_6] + 1U);
                    if(binxml_fragment)
                    {
                        memcpy(binxml_fragment,
                               str_val[MHSI_QC_RESULT_ELEMENT_6],
                               (size_t)str_len[MHSI_QC_RESULT_ELEMENT_6]);
                        (binxml_fragment)[str_len[MHSI_QC_RESULT_ELEMENT_6]] = NULL_TERMINATOR;

                        int_status = MHSI_QC_GetCRIDInfo(
                                        &crid_info,
                                        binxml_fragment,
                                        &num_of_crid_results);
                        if(int_status == MHSI_INT_STATUS_OK)
                        {
                            info->program_id = crid_info.program_id;
                            info->program_expiration_time = crid_info.program_expiration_time;
                            if(crid_info.num_of_groups != 0U)
                            {
                                info->group_id = crid_info.group_info[0].group_id;
                                info->group_expiration_time = crid_info.group_info[0].group_expiration_time;
                            }
                        }
                        else
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_GetCRIDInfo failed status 0x%X", int_status));
                        }
                        MHSI_QC_FREE(binxml_fragment);
                    }

                    else
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
                    }
                }

                else
                {
                    MHSI_QC_LOG_ERROR(("Null Fragment from database."));
                }
            }
            *l_result += 1U;

            info->sref = *(param->serv_ref);

            MHSI_QC_LOG_INFO1(("My event_name: %s",
                                info->event_name));

            MHSI_QC_LOG_INFO1(("event_name_length: %u | event_descr_length: %u",
                            info->event_name_length, info->event_description_length));

            MHSI_QC_LOG_INFO1(("event_description: %s",
                                info->event_description));

            MHSI_QC_LOG_INFO1(("event_id: %u | duration: %u",
                                info->event_id, info->duration));

            MHSI_QC_LOG_INFO1(("start_time: %u | event_rating: %u",
                                info->start_date_time, info->event_rating));

            MHSI_QC_LOG_INFO1(("event_genre: %u | event_content: %u",
                                 info->content_nibbles, info->user_nibbles));

            MHSI_QC_LOG_INFO1(("upid: %u | upid_ex: %u | ser %u | ser_ex %u",
                                 info->program_id,
                                 info->program_expiration_time,
                                 info->group_id,
                                 info->group_expiration_time));
            if(*l_result >= param->max_number_of_results)
            {
                /*
                 * Return NOT_OK as soon as we reach max number of results.
                 * So, that we do not receive another CB from SqLite
                 */
                MHSI_QC_LOG_INFO1(("In CB Max number of results done for ser %u i/p %u o/p %u",
                                info->sref.service_id,
                                *l_result, param->max_number_of_results));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
        else if (start_time > param->win_end_time )
        {
            MHSI_QC_LOG_INFO1(("start_time %u param->win_end_time %u",
                                start_time,
                                param->win_end_time));

            status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
			/*Misra warning */
        }

    }

    MHSI_QC_LOG_RETURN(("Exit."));
    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_QC_GetWindowEvents
 ******************************************************************************/
 /*!
 *  @brief          Function to retrieve events within specified window.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/

static MHSI_INT_STATUS MHSI_QC_GetWindowEvents(
                                        MHSI_API_GRID_EVENT_INFO* info,
                                        MHSI_API_SERVICE_REF* serv_ref,
                                        uint32_t start_date_time,
                                        uint32_t end_date_time,
                                        uint32_t serv_key,
                                        uint32_t* seg_end_time,
                                        uint16_t max_number_of_results,
                                        uint8_t* num_of_results)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_GRID_CB_PARAM param;
    MHSI_QC_DB_SLOT* db_slot = NULL;
    uint32_t start_key;
    uint32_t end_key;
    uint32_t start_offset;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetWindowEvents");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        slot_crit.db_crit.date_time = start_date_time;

        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                 &db_slot,
                                 &slot_crit,
                                 (MHSI_CC_FILE_INFO*)NULL);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."));
            break;
        }

        status = MHSI_QC_LockDBMutex(
                                &(db_slot->db_mutex));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                db_slot->prep_state,
                                QUERY_GET_WINDOW_EVENTS_PREPARED)) == (uint32_t)false)
        {
            status = MHSI_QC_PrepEventStmt(
                                        db_slot,
                                        f_mhsi_qc_event_query);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_PrepStringStmt failed."));
                break;
            }

        }

        if ( db_slot->db_mgmt.start_date_time <= start_date_time )
        {
            start_offset = ( start_date_time - db_slot->db_mgmt.start_date_time);
        }
        else
        {
            start_offset = 0U;
        }

        start_key = (serv_key << SERVICE_HDL_INDEX_SHIFT) | start_offset;
        end_key = (serv_key << SERVICE_HDL_INDEX_SHIFT) | END_TIME_MASK;

        param.info = info;

        param.serv_ref = serv_ref;

        param.win_start_time = start_date_time;

        param.win_end_time = end_date_time;

        param.seg_start_time = db_slot->db_mgmt.start_date_time;

        param.seg_end_time = db_slot->db_mgmt.end_date_time;

        param.max_number_of_results = max_number_of_results;

        db_status = DBENGINE_API_BindInt(
                       db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_win_events,
                       (int)MHSI_QC_BIND_ELEMENT_1,
                       (int)start_key);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_BindInt(
                       db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_win_events,
                       (int)MHSI_QC_BIND_ELEMENT_2,
                       (int)end_key);
        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(
                    db_slot->prep_stmt.evt_prep_stmt.prep_stmt_get_win_events,
                    &param,
                    num_of_results,
                    (MHSI_QC_DB_PrepStmtCallBack)
                            MHSI_QC_GetWindowEventsCallback);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                "err_msg:%s", status,
                                MHSI_QC_DBErrorMsg(db_slot->db_handle)));
            break;
        }

        *seg_end_time = db_slot->db_mgmt.end_date_time;

    }while(flag);

    if(mutex_locked)
    {
        if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(db_slot->db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(db_slot)
    {
        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GridWindow
 *****************************************************************************/
/*!
 *  @brief          This function fetches the event information for a given
 *                  number of services, using the specified service triplets,
 *                  subject to the condition that the events shall be in
 *                  progress within the input time window.
 *
 *  @param[in]      serv_ref - pointer to MHSI_API_SERVICE_REF structures
 *                             holding the input service triplets.
 *  @param[in]      start_date_time - start time of window.
 *  @param[in]      end_date_time - end time of the window.
 *  @param[in]      num_of_services - the event information is to be found for
 *                                    these many services.
 *  @param[out]      info - pointer to an array of MHSI_API_GRID_EVENT_INFO
 *                         structures, into which, the result is filled.
 *  @param[out]     num_of_results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GridWindow(
                                        MHSI_API_GRID_EVENT_INFO* info,
                                        const MHSI_API_EVENT_INPUT_GRID_WINDOW *grid_window,
                                        uint8_t* num_of_results)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_SERVICE_REF* l_serv_ref = grid_window->service_ref;
    uint32_t end_time_of_last_event = 0U;
    uint8_t prev_num_of_results = 0U;
    uint8_t num_of_results_per_service = 0U;
    uint32_t l_start_date_time;
    uint32_t l_end_date_time;
    uint32_t serv_hdl;
    uint32_t index_value = 0U;
    uint32_t seg_end_time = 0xFFFFFFFF;
    bool     flag = true;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GridWindow");
    MHSI_QC_LOG_FN_ENTRY();

    /* Initialise the number of results to '0' before SQL execution. */
    *num_of_results = (uint8_t)0;

    l_end_date_time = grid_window->win_end_time;

    while(index_value < grid_window->num_of_services)
    {
        num_of_results_per_service = 0U;
        prev_num_of_results = 0U;
        l_start_date_time = grid_window->win_start_time;

        status = MHSI_QC_GetServiceHdlBySvcRef(
                        l_serv_ref,
                        &serv_hdl);
        MHSI_QC_LOG_INFO1(("Service %u Events/Serv %u", l_serv_ref->service_id, grid_window->max_no_of_events_per_service));

        while(flag)
        {
            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("Service Key was not found."));
                break;
            }
            seg_end_time = 0xFFFFFFFF;

            status = MHSI_QC_GetWindowEvents(
                                           (info + *num_of_results),
                                           l_serv_ref,
                                           l_start_date_time,
                                           l_end_date_time,
                                           serv_hdl,
                                           &seg_end_time,
                                           grid_window->max_no_of_events_per_service,
                                           &num_of_results_per_service);
            /*
             * FetchDB can fail if no database is found. So, checking
             * the error status and breaking from the loop would
             * prevent the search from being extended to the services
             * remaining in the given service triplet list.
             * Anyhow the below condition shall fail.
             */

            MHSI_QC_LOG_INFO2(("In GW Main number of results for ser %u i/p %u o/p %u prev %u",
                            l_serv_ref->service_id,
                            grid_window->max_no_of_events_per_service,
                            num_of_results_per_service,
                            prev_num_of_results));
            if(num_of_results_per_service >= grid_window->max_no_of_events_per_service)
            {
                MHSI_QC_LOG_INFO2(("In GW Main Max number of results done for ser %u i/p %u o/p %u",
                                l_serv_ref->service_id,
                                grid_window->max_no_of_events_per_service,
                                num_of_results_per_service));
                /* if max number of results acheived per service break and move to another service */
                break;
            }
            else if(num_of_results_per_service > prev_num_of_results)
            {
                end_time_of_last_event = info[(*num_of_results + num_of_results_per_service) - (uint8_t)1U].start_date_time +
                                    info[(*num_of_results + num_of_results_per_service) - (uint8_t)1U].duration;

                prev_num_of_results = num_of_results_per_service;

                if(end_time_of_last_event >= grid_window->win_end_time)
                {
                    break;
                }

                else
                if(end_time_of_last_event <= seg_end_time)
                {
                    l_start_date_time = seg_end_time + 1U;
                    /*
                     * A second is added to the segment end time to
                     * ensure that the search for events is
                     * carried out in the segment that follows.
                     */
                }

                else
                {
                    l_start_date_time = end_time_of_last_event;
                }
            }
            else if(l_start_date_time > seg_end_time)
            {
                /*
                 * Even if the status is OK its possible that you receive a file
                 * which is beyond the requested end date time
                 * So, check for req_start_time > db_end_time
                 * if it is then we got really a beyond file... so we can escape
                 * it means that db files lying in the requested date time are not
                 * available
                 */
                /*
                 * This should be else if becoz, there can be events ending in
                 * next day, even though there are no events starting as db is
                 * not available
                 */
                MHSI_QC_LOG_INFO1(("We got a beyond file Req_Start %u DB_End %u",
                                    l_start_date_time,
                                    seg_end_time));
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                break;
            }

            else
            if(seg_end_time < grid_window->win_end_time)
            {
                l_start_date_time = seg_end_time + 1U;

                /*
                 * In case event gaps exist in a segment and the
                 * end time of the given window falls within the
                 * ensuing segment, it is necessary that events
                 * are searched for in the ensuing segment.
                 */
            }

            else
            {
                break;
            }
        }

        *num_of_results += num_of_results_per_service;
        index_value++;
        l_serv_ref++;
    }

    if((uint8_t)0 == *num_of_results)
    {
        if(MHSI_INT_STATUS_OK == status)
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }

        else
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    else
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_LockGridCacheMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to lock the mutex on Grid Cache.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_LockGridCacheMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockGridCacheMutex");
    MHSI_QC_LOG_FN_ENTRY();

    lock_status = SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.grid_cache_mutex));

    if(SYSTEMUTIL_STATUS_OK == lock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UnlockGridCacheMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to unlock the mutex on Grid Cache.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UnlockGridCacheMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS unlock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockGridCacheMutex");
    MHSI_QC_LOG_FN_ENTRY();

    unlock_status = SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.grid_cache_mutex));

    if(SYSTEMUTIL_STATUS_OK == unlock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_PurgeGridCache
 *****************************************************************************/
 /*!
 *  @brief          The function is called to rid the Grid Cache of stale
 *                  event information upon the release of an event
 *                  or a string file for updation.
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_PurgeGridCache(void)
/******************************************************************************/
{
#if defined(USE_GRID_CACHE_MECHANISM)
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t        l_index = 0U;
    bool            flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PurgeGridCache");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        status = MHSI_QC_LockGridCacheMutex();

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockGridCacheMutex failed."));
            break;
        }

        memset(f_mhsi_qc_grid_cache,
               0xFF,
               (sizeof(MHSI_QC_GRID_CACHE_ELEM)* MHSI_QC_MAX_SERVICES_TO_CACHE));

        for(l_index = 0U; l_index < MHSI_QC_MAX_SERVICES_TO_CACHE; l_index++)
        {
            f_mhsi_qc_grid_cache[l_index].event_index = 0U;
            f_mhsi_qc_grid_cache[l_index].valid = (bool)false;
        }

        f_mhsi_qc_grid_cache_index = 0U;

        status = MHSI_QC_UnlockGridCacheMutex();

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockGridCacheMutex failed."));
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

#else

    return MHSI_INT_STATUS_OK;

#endif


}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEventbyIDandTime
 *****************************************************************************/
 /*!
 *  @brief          The function attempts to get event information from the
 *                  databases based on the given event identifier and the
 *                  input time window.
 *
 *  @param[in]      evt_id_time - input structure corresponding to
 *                                MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME.
 *  @param[in]      serv_key - s_handle from services.db. Identifies a service.
 *  @param[out]      output - pointer to an MHSI_API_EVENT_OUTPUT structure,
 *                            which harbors a pointer to
 *                            the MHSI_API_EVENT_INFO structure, which shall
 *                            hold the result, and also the number of results
 *                            field which shall be filled with the count of the
 *                            results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetEventbyIDandTime(
                        const MHSI_API_EVENT_INPUT_BY_EVENT_ID_AND_TIME* evt_id_time,
                        uint32_t serv_key,
                        MHSI_API_EVENT_OUTPUT* output)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT* db_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_EVENT_CB_PARAM param;
    int32_t gs_handle[2] = {-1, -1};
    uint32_t start_key;
    uint32_t end_key;
    uint32_t e_handle;
    bool event_found = (bool)false;
    bool mutex_locked = (bool)false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEventbyIDandTime");
    MHSI_QC_LOG_FN_ENTRY();

    param.info = output->elem.event_info;

    slot_crit.db_crit.file_index = g_mhsi_mru_file_index;
    while(!event_found)
    {
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;

        MHSI_QC_LOG_INFO1(("Start GetEvt Ind %u",
                            slot_crit.db_crit.file_index));
        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                 &db_slot,
                                 &slot_crit,
                                 (MHSI_CC_FILE_INFO*)NULL);

        /*
         * QC has to proceed to request even if the file is FAILED.
         * Reason is the other segments could be collected and the
         * requested ID could be present in it
         */

        if(MHSI_INT_STATUS_OK == status)
        {
            MHSI_QC_LOG_INFO1(("Start GetEvt Got File %s",
                    db_slot->db_mgmt.file_name));
            param.start_time = db_slot->db_mgmt.start_date_time;

            /*
             * The duration over which the file spans is checked against the bounds
             * of the given time window.
             */
            if((evt_id_time->window_end_time >= db_slot->db_mgmt.start_date_time)
                 &&
               (evt_id_time->window_start_time <= db_slot->db_mgmt.end_date_time))
            {

                status = MHSI_QC_LockDBMutex(
                                        &(db_slot->db_mutex));

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                    break;
                }

                mutex_locked = (bool)true;

                if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                db_slot->prep_state,
                                QUERY_BY_EVENT_ID_PREPARED)) == (uint32_t)false)
                {
                    status = MHSI_QC_PrepEventStmt(
                                                db_slot,
                                                f_mhsi_qc_event_query);

                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_PrepStringStmt failed."));
                        break;
                    }

                }

                start_key = (serv_key << SERVICE_HDL_INDEX_SHIFT);
                MHSI_QC_LOG_INFO2(("start_key: %u",start_key));

                end_key = (serv_key << SERVICE_HDL_INDEX_SHIFT) |
                                                                END_TIME_MASK;
                MHSI_QC_LOG_INFO2(("end_key: %u", end_key));

                db_status = DBENGINE_API_BindInt(
                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                                (int)MHSI_QC_BIND_ELEMENT_1,
                                (int)start_key);

                if (DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                      "status: %d\n err_msg:%s",db_status,
                                     MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                db_status = DBENGINE_API_BindInt(
                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                                (int)MHSI_QC_BIND_ELEMENT_2,
                                (int)end_key);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                                      "status: %d\n err_msg:%s",db_status,
                                     MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                db_status = DBENGINE_API_BindInt(
                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                                (int)MHSI_QC_BIND_ELEMENT_3,
                                (int)evt_id_time->event_id);

                if (DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_3 failed."
                                      "status: %d\n err_msg:%s",db_status,
                                     MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                param.e_handle = &e_handle;

                status = MHSI_QC_DB_ExecPrepStmt(
                                    db_slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                                    (void*) &param,
                                    &event_found,
                                    (MHSI_QC_DB_PrepStmtCallBack)
                                                MHSI_QC_EvtByIDCallback);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                        "err_msg:%s", status,
                                        MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    break;
                }

                if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                    &(db_slot->db_mutex)))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    event_found = (bool)false;
                    break;
                }

                mutex_locked = (bool)false;
            }

            status = MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot);

            MHSI_QC_LOG_INFO1(("End GetEvt status 0x%X", status));
            db_slot = NULL;

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed: %d",
                                    status));
                event_found = (bool)false;
                break;
            }
        }
        else
        {
            if(MHSI_INT_STATUS_FILE_FAILED != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."
                                   "file_index: %u",
                                   slot_crit.db_crit.file_index ));
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                break;
            }
        }
        if(event_found)
        {
            g_mhsi_mru_file_index = slot_crit.db_crit.file_index;
        }

        if(slot_crit.db_crit.file_index == g_mhsi_mru_file_index)
        {
            slot_crit.db_crit.file_index = 0U;
        }
        slot_crit.db_crit.file_index += 1U;
        if(slot_crit.db_crit.file_index == g_mhsi_mru_file_index)
        {
            slot_crit.db_crit.file_index += 1U;
        }
    }

    if(db_slot)
    {
        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                event_found = (bool)false;
            }
        }

        MHSI_QC_LOG_INFO1(("End GetEvt status 0x%X", status));

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            event_found = (bool)false;
        }
    }

    if(!event_found)
    {
        output->num_of_results = (uint8_t)0;

        if(MHSI_INT_STATUS_OK == status)
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            MHSI_QC_LOG_INFO1(("Event not found."));
        }

        else
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    else
    {
        output->num_of_results = (uint8_t)1;

        if (true == MHSI_CFG_UsingServiceKeyReference())
        {
            MHSI_QC_LOG_WARN(("Not supported to return service key reference for this scenario. See MHSI_USE_SERVICE_KEY_AS_REF"));
        }
        (void)MHSI_QC_GetServiceRefByHdl(serv_key, &(param.info->sref));

        status = MHSI_QC_GetStringHandle(
                                    param.start_time,
                                    *(param.e_handle),
                                    gs_handle);

        param.info->event_name[0] = NULL_TERMINATOR;
        param.info->event_name[1] = NULL_TERMINATOR;
        param.info->event_name_length = (uint16_t)0;

        param.info->event_description[0] = NULL_TERMINATOR;
        param.info->event_description[1] = NULL_TERMINATOR;
        param.info->event_description_length = (uint16_t)0;

        if(MHSI_INT_STATUS_OK == status)
        {
            /* Get event_name from String DB.*/
            status = MHSI_QC_GetString(
                                    MHSI_QC_STRING_TYPE_EVENT_NAME,
                                    gs_handle[0],
                                    param.info->event_name,
                                    NULL,
                                    &(param.info->event_name_length));

            /* Get event_description from String DB.*/
            status = MHSI_QC_GetString(
                                MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS,
                                gs_handle[1],
                                param.info->event_description,
                                NULL,
                                &(param.info->event_description_length));

        }

        MHSI_QC_LOG_INFO2(("event_name: %s",
                            param.info->event_name));

        MHSI_QC_LOG_INFO2(("event_description: %s",
                            param.info->event_description));

        MHSI_QC_LOG_INFO2(("event_id: %u | duration: %u",
                            param.info->event_id, param.info->duration));

        MHSI_QC_LOG_INFO2(("start_date_time: %u | event_rating: %u",
                            param.info->start_date_time, param.info->event_rating));

        MHSI_QC_LOG_INFO2(("event_genre: %u | event_content: %u",
                            param.info->content_nibbles, param.info->user_nibbles));

        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHSI_QC_EvtFragCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_by_event_id.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_EvtFragCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* results)
/******************************************************************************/
{
    bool* event_found = (bool*)results;
    char** fragment = (char**)p_arg;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_EvtFragCallback");
    MHSI_QC_LOG_PARAMS(("Entry"));

    /*
     * SELECT
     * E.e_handle,E.event_id,E.duration,E.genre_rating ,E.flags,E.binxml_fragment
     * FROM Event AS E
     * WHERE ((E.e_handle > :ST_KEY AND E.e_handle < :END_KEY)
     * AND E.event_id= :EV_ID);
     */

    str_val = str_val;
    int_val = int_val;
    argc    = argc;
    *event_found = true;

    if(str_val[MHSI_QC_RESULT_ELEMENT_5])
    {
        *fragment = (char*)MHSI_QC_MALLOC(
                                (uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_5] + 1U);
        if(*fragment)
        {
            memcpy(
                *fragment,
                str_val[MHSI_QC_RESULT_ELEMENT_5],
                (size_t)str_len[MHSI_QC_RESULT_ELEMENT_5]);

            (*fragment)[str_len[MHSI_QC_RESULT_ELEMENT_5]] = NULL_TERMINATOR;
        }

        else
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
        }
    }

    else
    {
        MHSI_QC_LOG_WARN(("Null Fragment from database."));
    }

    MHSI_QC_LOG_RETURN(("Exit."));
    return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEventFragment
 *****************************************************************************/
 /*!
 *  @brief          The function attempts to get event information from the
 *                  databases based on the given event identifier and the
 *                  input time window.
 *
 *  @param[in]      evt_id_time - input structure corresponding to
 *                                MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME.
 *  @param[in]      serv_key - s_handle from services.db. Identifies a service.
 *  @param[out]     fragment - the BinXML fragment from the Event table.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful retrieval of the fragment.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetEventFragment(
                                        uint32_t serv_key,
                                        uint16_t event_id,
                                        char** fragment)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* slot = NULL;
    uint32_t start_key = 0U;
    uint32_t end_key = 0U;
    bool event_found = false;
    bool mutex_locked = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEventFragment");
    MHSI_QC_LOG_FN_ENTRY();

    *fragment = NULL;

    slot_crit.db_crit.file_index = g_mhsi_mru_file_index;
    while(!event_found)
    {
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;

        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                 &slot,
                                 &slot_crit,
                                 (MHSI_CC_FILE_INFO*)NULL);
        /*
         * QC has to proceed to request even if the file is FAILED.
         * Reason is the other segments could be collected and the
         * requested ID could be present in it
         */

        if(MHSI_INT_STATUS_OK == status)
        {
            status = MHSI_QC_LockDBMutex(
                                    &(slot->db_mutex));

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                break;
            }

            mutex_locked = (bool)true;

            if((MHSI_QC_GET_DB_ELEMENT_STATE(
                        slot->prep_state,
                        QUERY_BY_EVENT_ID_PREPARED)) ==
                                                        (uint32_t)false)
            {
                status = MHSI_QC_PrepEventStmt(
                                            slot,
                                            f_mhsi_qc_event_query);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_PrepStringStmt failed."));
                    break;
                }

            }

            start_key = (serv_key << SERVICE_HDL_INDEX_SHIFT);
            MHSI_QC_LOG_INFO2(("start_key: %u", start_key));

            end_key = (serv_key << SERVICE_HDL_INDEX_SHIFT) |
                                                            END_TIME_MASK;
            MHSI_QC_LOG_INFO2(("end_key: %u", end_key));

            db_status = DBENGINE_API_BindInt(
                            slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                            (int)MHSI_QC_BIND_ELEMENT_1,
                            (int)start_key);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                            slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                            (int)MHSI_QC_BIND_ELEMENT_2,
                            (int)end_key);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                            slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                            (int)MHSI_QC_BIND_ELEMENT_3,
                            (int)event_id);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_3 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }


            status = MHSI_QC_DB_ExecPrepStmt(
                                slot->prep_stmt.evt_prep_stmt.prep_stmt_by_event_id,
                                fragment,
                                &event_found,
                                (MHSI_QC_DB_PrepStmtCallBack)
                                            MHSI_QC_EvtFragCallback);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. status: %d\n"
                                    "err_msg:%s", status,
                                    MHSI_QC_DBErrorMsg(slot->db_handle)));
                break;
            }

            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            mutex_locked = (bool)false;

            status = MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, slot);

            slot = NULL;

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed: %d",
                                    status));
                break;
            }
        }
        else
        {
            if(MHSI_INT_STATUS_FILE_FAILED != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."
                                   "file_index: %u",
                                   slot_crit.db_crit.file_index ));
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                break;
            }
        }
        if(event_found)
        {
            g_mhsi_mru_file_index = slot_crit.db_crit.file_index;
        }

        if(slot_crit.db_crit.file_index == g_mhsi_mru_file_index)
        {
            slot_crit.db_crit.file_index = 0U;
        }
        slot_crit.db_crit.file_index += 1U;
        if(slot_crit.db_crit.file_index == g_mhsi_mru_file_index)
        {
            slot_crit.db_crit.file_index += 1U;
        }

    }

    if(slot)
    {
        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if((MHSI_INT_STATUS_NOT_OK == status) && (*fragment))
    {
        MHSI_QC_FREE(*fragment);
    }

    if((MHSI_INT_STATUS_OK == status) && !(*fragment))
    {
        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEventFragmentField
 *****************************************************************************/
 /*!
 *  @brief          The function attempts to get event information from the
 *                  databases based on the given event identifier and the
 *                  input time window.
 *
 *  @param[in]      evt_id_time - input structure corresponding to
 *                                MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME.
 *  @param[in]      serv_key - s_handle from services.db. Identifies a service.
 *  @param[out]     fragment - the BinXML fragment from the Event table.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful retrieval of the fragment.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetEventFragmentField(
                                    MHSI_API_EVENT_REQUEST_TYPE request_type,
                                    void* info,
                                    const void* input,
                                    uint32_t serv_key,
                                    uint16_t event_id,
                                    uint8_t* num_of_results)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    char* fragment = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEventFragmentField");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_QC_GetEventFragment(
                                    serv_key,
                                    event_id,
                                    &fragment);

    if(status == MHSI_INT_STATUS_OK)
    {
        switch(request_type)
        {
            case MHSI_API_EVENT_REQUEST_GET_CONTENT_IDENTIFIER:
            {
                status = MHSI_QC_GetContentID(
                                    (MHSI_API_CONTENT_IDENTIFIER *) info,
                                    fragment,
                                    num_of_results);
            }
            break;

            case MHSI_API_EVENT_REQUEST_GET_REC_REPLAY_INFO:
            {
                status = MHSI_QC_GetRecordReplayInfo(
                                                (MHSI_API_REC_REPLAY*)info,
                                                fragment,
                                                num_of_results);
            }
            break;

            case MHSI_API_EVENT_REQUEST_GET_PURCHASE_INFO:
            {
                status = MHSI_QC_GetPurchaseInfo(
                                    (MHSI_API_PURCHASE_INFO*)info,
                                    (MHSI_API_EVENT_INPUT_PURCHASE_INFO*)input,
                                    fragment,
                                    num_of_results);
            }
            break;

            default:
            {
                /* Unlikely that this will ever come about! */
                MHSI_QC_LOG_ERROR(("Incompatible request type"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
	break;
        }
        if(fragment != NULL)
        {
            MHSI_QC_FREE(fragment);
        }
    }
    else
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_GetEventFragment failed."));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEPGInfoBits
 *****************************************************************************/
 /*!
 *  @brief          This function fetches the EPG Info Bits for a given
 *                  event identifier, on a specific service.
 *
 *
 *  @param[out]     info - pointer to MHSI_API_EPG_INFO_BITS structure, into
 *                         which the result is to be filled.
 *  @param[in]      serv_key - s_handle from services.db. Identifies a service.
 *  @param[in]      event_id - event identifier.
 *  @param[out]     results - holds the count of the results.
 *
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetEPGInfoBits(
                                            MHSI_API_EPG_INFO_BITS* info,
                                            uint32_t serv_key,
                                            uint16_t event_id,
                                            uint8_t *results)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEPGInfoBits");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_GetExtEventInfo
 *****************************************************************************/
 /*!
 *  @brief          The function attempts to get extended event information from
 *                  the databases based on the given event identifier and the
 *                  input time window.
 *
 *  @param[in]      event_id - input structure corresponding to
 *                                MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO.
 *  @param[in]      start_date_time - hold the start time of the event segment
 *  @param[in]      serv_key - s_handle from services.db. Identifies a service.
 *  @param[out]     ext_event_info - output structure corresponding to
 *                                MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO
 *
 *  @return         MHSI_INT_STATUS_OK - on successful retrieval ext event info.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - if info is not present in
 *                                                   the database.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetExtEventInfo(
                                        uint16_t event_id,
                                        uint32_t start_date_time,
                                        uint32_t serv_key,
                                        MHSI_API_EXT_EVENT_INFO* ext_event_info)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetExtEventInfo");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}
