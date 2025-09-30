/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Data Provider                                       *
*  Task/Module Name    :  DP interface for Global Search Module               *
*  File Name           :  dp_acresult.c                                       *
*  Author              :  Dilip Kumar                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to provide Autocomplete Results           *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"

#ifdef FEATURE_GLOBAL_SEARCH
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apicdb.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "gsa_types.h"
#include "gsa_api.h"
#include "apirtc.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemstring.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_MEDIA_EXTENDER
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "purchase.h"
#include "xtvsim.h"
#include "globalsearch.h"
#include "applog.h"

#include "sqlite3.h"
#include "system_common.h"
#include "dp_api.h"
#include "dpa_native.h"
#include "dp_internal.h"
#include "cdbconfig.h"
#include "cdbcomn.h"
#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_db_event.h"
#include "db_client_api.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dp_gssearch.h"
#include "dp_searchresults.h"
#include "pkn_query.h"

#include "onsim.h"
#include "favourites.h"
#include "blocked.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "service_api.h"
#include "dbutil.h"
#include "dp_gsautocomplete.h"
#include "dp_acresults.h"
#include "dp_db_autocomplete.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


#define DP_NEXT_CHAR_RETRIEVAL_BIND_LIMIT_VALUE           100U
#define DP_NEXT_CHAR_UTF8_MAX_CHAR_SIZE                   4U


GS_STATUS ACResults_GetAutocompleteResultsList(
                        _in_ GS_AUTOCOMPLETE_SESSION_INFO   *session_info,
                        _in_ sqlite3                        *db_context,
                        _in_ sqlite3_stmt                   *retrieval_stmt,
                        _in_out_ DP_AUTOCOMPLETE_RESULT     *result_array,
                        _in_ ULONG                          list_size
                       )
{
    int                     str_length = 0;
    int                     sqlite_status = SQLITE_ERROR;
    GS_STATUS               ret_status = GS_STATUS_NOT_OK;
    unsigned char           *str_ptr = NULL;
    DBO_CONTENT_TYPE        content_type = DBO_CONTENT_TYPE_UNDEF;
    DP_AUTOCOMPLETE_RESULT  *result = result_array;

    EPGE_ENTRY_DBG((__FUNCTION__));

    sqlite_status = sqlite3_bind_int(retrieval_stmt,
                                     DP_DB_AUTOCOMPLETE_RETRIEVAL_BIND_MAX_RESULTS,
                                     list_size
                                    );
    if(SQLITE_OK == sqlite_status)
    {
        sqlite_status = sqlite3_step(retrieval_stmt);
        while(SQLITE_ROW == sqlite_status)
        {
            content_type = sqlite3_column_int(retrieval_stmt,
                                              PKN_AUTOCOMPLETE_COL_INDEX_CONTENT_TYPE
                                             );

            if(content_type & DBO_CONTENT_TYPE_CMDC_LTV)
            {
                result->sources |= GSA_SEARCH_SOURCE_SI;
            }

            if(content_type & DBO_CONTENT_TYPE_CMDC_VOD)
            {
                result->sources |= GSA_SEARCH_SOURCE_VOD;
            }

            if((content_type & DBO_CONTENT_TYPE_CMDC_GROUP) ||
               (content_type & DBO_CONTENT_TYPE_PVR_GROUP)
              )
            {
                result->sources |= GSA_SEARCH_SOURCE_GROUP;
            }

            if(content_type & DBO_CONTENT_TYPE_PVR_LOCAL)
            {
                result->sources |= GSA_SEARCH_SOURCE_DVR;
            }

            str_ptr = (unsigned char *)sqlite3_column_text(retrieval_stmt,
                                                           PKN_AUTOCOMPLETE_COL_INDEX_RESULT_STRING
                                                          );
            if(NULL != str_ptr)
            {
                str_length = sqlite3_column_bytes(retrieval_stmt,
                                                  PKN_AUTOCOMPLETE_COL_INDEX_RESULT_STRING
                                                 );
                str_length = (str_length > DP_MAX_AUTOCOMPLETE_STR_LEN -1)?(DP_MAX_AUTOCOMPLETE_STR_LEN -1):str_length;
                memcpy(result->auto_completed_string,
                       str_ptr,
                       str_length
                      );
            }

            result->num_of_instances = sqlite3_column_int(retrieval_stmt,
                                                          PKN_AUTOCOMPLETE_COL_INDEX_NUM_INSTANCES
                                                         );

            result->result_attributes = sqlite3_column_int(retrieval_stmt,
                                                           PKN_AUTOCOMPLETE_COL_INDEX_RESULT_ATTRIBUTES
                                                          );

            EPGE_DBG(("content_title = %s, content_type = %u",
                      result->auto_completed_string, result->sources));

            ++result;
            sqlite_status = sqlite3_step(retrieval_stmt);
        }

        (void)DP_SQLITE3_CLEAR_BINDINGS(retrieval_stmt);
        (void)DP_SQLITE3_RESET(retrieval_stmt);

        ret_status = GS_STATUS_OK;
    }
    else
    {
        EPGE_ERROR_DBG(("sqlite3_bind_int failed, status = %u, err_msg = %s",
                        sqlite_status, sqlite3_errmsg(db_context)));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ACResults_GetNextCharSet(
                            _in_ GS_AUTOCOMPLETE_SESSION_INFO   *session_info,
                            _in_ sqlite3                        *db_context,
                            _in_ sqlite3_stmt                   *nextchar_stmt,
                            _in_out_ SYSTEMSTRING_Handle        *sys_string
                           )
{
    int             str_length = 0;
    ULONG           byte_indx = 0U;
    UBYTE           byte_array[DP_NEXT_CHAR_UTF8_MAX_CHAR_SIZE * DP_NEXT_CHAR_RETRIEVAL_BIND_LIMIT_VALUE] = {0};
    int32_t         sqlite_status = SQLITE_ERROR;
    GS_STATUS       ret_status = GS_STATUS_NOT_OK;
    unsigned char   *str_ptr = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    sqlite_status = sqlite3_bind_int(nextchar_stmt,
                                     DP_DB_NEXT_CHAR_RETRIEVAL_BIND_MAX_RESULTS,
                                     DP_NEXT_CHAR_RETRIEVAL_BIND_LIMIT_VALUE
                                    );
    if(SQLITE_OK == sqlite_status)
    {
        sqlite_status = sqlite3_step(nextchar_stmt);
        while(SQLITE_ROW == sqlite_status)
        {
            str_ptr = (unsigned char *)sqlite3_column_text(nextchar_stmt,
                                                           PKN_NEXT_CHAR_COL_INDEX_NEXT_CHAR
                                                          );
            if(NULL != str_ptr)
            {
                str_length = sqlite3_column_bytes(nextchar_stmt,
                                                  PKN_NEXT_CHAR_COL_INDEX_NEXT_CHAR
                                                 );
                str_length = (str_length > DP_NEXT_CHAR_UTF8_MAX_CHAR_SIZE-1)?DP_NEXT_CHAR_UTF8_MAX_CHAR_SIZE-1:str_length;
                memcpy(&(byte_array[byte_indx]),
                       str_ptr,
                       str_length
                      );
            }
            byte_indx += str_length;

            sqlite_status = sqlite3_step(nextchar_stmt);
        }

        if(byte_indx > 0)
        {
            SYSTEMSTRING_Create(byte_array,
                                byte_indx,
                                SYSTEMSTRING_ENCODING_UTF8,
                                SYSTEMLANG_ANY,
                                true,
                                &(session_info->next_char_hdl)
                               );
            *sys_string = session_info->next_char_hdl;
        }

        (void)DP_SQLITE3_CLEAR_BINDINGS(nextchar_stmt);
        (void)DP_SQLITE3_RESET(nextchar_stmt);

        ret_status = GS_STATUS_OK;
    }
    else
    {
        EPGE_ERROR_DBG(("sqlite3_bind_int failed, status = %u, err_msg = %s",
                        sqlite_status, sqlite3_errmsg(db_context)));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}

#endif /* FEATURE_GLOBAL_SEARCH */

