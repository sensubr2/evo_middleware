/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           :
*  Author              : LokeshB
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/
#ifdef ENABLE_MHSI_SUPPORT
#include <string.h>
#endif
/* General includes */
#include "type.h"
#include "xtvtypes.h"
#if defined(ENABLE_MHSI_SUPPORT) || defined(CDB_USED)
#include "system_common.h" /* This is used only if CDB/MHSI is enabled */
#include "stdbool.h"
#endif                     /* To remove the unnecessary dependency, this moved under switch */

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apicdb.h"
#include "apisienq.h"
#include "apixdbg.h"

#ifdef ENABLE_MHSI_SUPPORT
#include "apimhsi.h"
#include "apimhsi_search.h"
#include "cdbmhsi.h"
#endif

/* Intermodule includes */
#include "cmi_cmm.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#if defined(ENABLE_MHSI_SUPPORT) || defined(CDB_USED)
#include "dbengine_api.h" /* This is used only if CDB/MHSI is enabled */
#endif                    /* To remove the unnecessary dependency, this moved under switch */
#ifdef CDB_USED
#include "cdb.h"
#include "dbconfig.h"
#include "cdbconfig.h"
#include "cdbevent.h"
#include "cdbcomn.h"
#endif
#include "coredbg.h"

#if defined(ENABLE_MHSI_SUPPORT) && !defined(CDB_USED)
extern USHORT CopyDvbStringToBuffer(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length);
#endif

#ifdef CDB_USED
/*******************************************************************************
 *
 *  Function Name : APICDBConfig
 *  Description   : Configure the database
 *
 *  Parameters    : USHORT no_of_hours_to_store,
 *          CDB_SCHEMA_TYPE schema_type,
 *          CDB_SCHEMA_FIELDS schema_fields,
 *          USHORT max_search_results
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBConfig(USHORT no_of_hours_to_store, CDB_SCHEMA_TYPE schema_type, CDB_SCHEMA_FIELDS schema_fields, USHORT max_search_results)
{
    STATUS status;

    /* 07-June-2013, Akash
     * Removed the condition check of max_search_results during SCTV NGBH integration.
     *
     * Reason: We can use CDB without the search feature also,
     *         in that case, it is not necessary to allocate memory for search buffer.
     *
     * Possible Risk: But it is possible that the EPG may call search API by mistake,
     *                so in CDB_CCI_SearchEvents(), there is a check added for the buffer pointer
     *                as part of this change.
     */

#ifdef ENABLE_EMD_SUPPORT
    return FEATURE_NOT_SUPPORTED;
#endif /* ENABLE_EMD_SUPPORT */

    if ( no_of_hours_to_store >= HOURS_IN_DAY )
    {
        CDB_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APICDBConfig",
                  "NoOfHrsToStore:%d, SchemaType:%d, SchemaFld:0x%X, maxSrchReslt:%d",
                  no_of_hours_to_store, schema_type, schema_fields, max_search_results));

        status = CDB_CCI_Config(no_of_hours_to_store,
                           schema_type,
                           schema_fields,
                           max_search_results);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APICDBEventSearch
 *  Description   : Perform various search operations on Event Information database
 *
 *  Parameters    : CDB_SEARCH_PARAMS *search_params,
 *          void *reserved,
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBEventSearch(CDB_SEARCH_PARAMS *search_params, void *reserved)
{
    STATUS status = NOT_OK;
    CDB_SEARCH_PARAMS_EX *search_params_ex = NULL;
    CDB_SEARCH_CRITERIA *search_criteria = NULL;
    
    search_params_ex = (CDB_SEARCH_PARAMS_EX *)APIMalloc(sizeof(CDB_SEARCH_PARAMS_EX));
    
    if(search_params_ex != NULL)
    {
        memset(search_params_ex,0,sizeof(CDB_SEARCH_PARAMS_EX));
        search_params_ex->start_time_of_search = search_params->start_time_of_search;
        search_params_ex->end_time_of_search = search_params->end_time_of_search;
        search_params_ex->search_handle = search_params->search_handle;
        search_params_ex->event_time.mjd = search_params->event_time.mjd;
        search_params_ex->event_time.mutc= search_params->event_time.mutc;
        search_params_ex->search_callback= NULL;
        search_params_ex->user_ctx = 0;
        search_criteria = (CDB_SEARCH_CRITERIA *)APIMalloc(sizeof(CDB_SEARCH_CRITERIA));
        
        if(search_criteria != NULL)
        {
            memset(search_criteria,0,sizeof(CDB_SEARCH_CRITERIA));
            search_params_ex->search_criteria = search_criteria;
            search_criteria->event_genre = search_params->search_criteria->event_genre;
            search_criteria->event_content = search_params->search_criteria->event_content;
            search_criteria->event_rating = search_params->search_criteria->event_rating;
            search_criteria->search_combo = search_params->search_criteria->search_combo;
            search_criteria->sort_field = search_params->search_criteria->sort_field;
            search_criteria->type = search_params->search_criteria->type;

            /* ULive02388568 : Assign input_string address to new structure pointer */
            search_params_ex->search_criteria->input_string = search_params->search_criteria->input_string;
            status = CDB_CCI_SearchEvents(search_params_ex, CDB_ADVANCED_SEARCH, reserved);

            APIFree(search_criteria);
            search_criteria = NULL;
        }
        APIFree(search_params_ex);
        search_params_ex = NULL;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICDBEventSearchEx
 *  Description   : Perform various search operations on Event Information database
 *
 *  Parameters    : CDB_SEARCH_PARAMS *search_params,
 *          void *reserved,
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBEventSearchEx(CDB_SEARCH_PARAMS_EX *search_params, void *reserved)
{
    return (CDB_CCI_SearchEvents(search_params, CDB_GSA_SEARCH, reserved));
}

/*******************************************************************************
 *
 *  Function Name : APICDBCancelEventSearch
 *  Description   : Cancel the active search session
 *
 *  Parameters    : TAG search_handle,
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBCancelEventSearch(TAG search_handle)
{
    return (CDB_CCI_CancelEventSearch(search_handle));
}

/*******************************************************************************
 *
 *  Function Name : APICDBGetSearchResults
 *  Description   : Get the SearchResults
 *
 *  Parameters    : TAG search_handle,
 *                  CDB_SEARCH_RESULT *search_results,
 *                  SEARCH_DIRECTION search_direction,
 *                  USHORT no_of_items_to_skip,
 *                  USHORT *get_n_items,
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBGetSearchResults(TAG search_handle, CDB_SEARCH_RESULT *search_results,
            SEARCH_DIRECTION search_direction, USHORT no_of_items_to_skip, USHORT *get_n_items)
{
    return (CDB_CCI_GetSearchResults(search_handle, search_results, search_direction, no_of_items_to_skip, get_n_items));
}

/*******************************************************************************
 *
 *  Function Name : APICDBGetSearchResultCount
 *  Description   : Get the previous SearchResult count
 *
 *  Parameters    : TAG search_handle,
 *                  USHORT *result_count,
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBGetSearchResultCount(TAG search_handle, USHORT *result_count)
{
    return (CDB_CCI_GetSearchResultCount(search_handle, result_count));
}

/*******************************************************************************
 *
 *  Function Name : APIEitscStorageControl
 *  Description   : give command to store,delete,get eitsc flash status status
 *                  and get last flash update time
 *  Parameters    : command,flash_return
 *
 *  Changes       : flash_return
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIEitscStorageControl(EITSC_FLASH_COMMAND  *flash_command)
{
    STATUS status = NOT_OK;

#ifdef EITSC_FLASH_STORAGE
    status = CDB_FCI_StorageControl(flash_command);
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

#elif defined(ENABLE_MHSI_SUPPORT)

/*******************************************************************************
 *
 *  Function Name : APICDBConfig
 *  Description   : Configure the database
 *
 *  Parameters    : USHORT no_of_hours_to_store,
 *          CDB_SCHEMA_TYPE schema_type,
 *          CDB_SCHEMA_FIELDS schema_fields,
 *          USHORT max_search_results
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBConfig(USHORT no_of_hours_to_store,
                    CDB_SCHEMA_TYPE schema_type,
                    CDB_SCHEMA_FIELDS schema_fields,
                    USHORT max_search_results)
{
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : APICDBEventSearch
 *  Description   : Perform various search operations on Event Information database
 *
 *  Parameters    : CDB_SEARCH_PARAMS *search_params,
 *                  void *reserved,
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBEventSearch(CDB_SEARCH_PARAMS *search_params, void *reserved)
{
    MHSI_API_SEARCH_CRITERIA        search_criteria;
    MHSI_QC_SEARCH_ELEM_BASIC_EVENT basic_event;
    MHSI_API_SEARCH_HANDLE          search_handle = 0;
    MHSI_API_STATUS                 mhsi_status = MHSI_API_STATUS_NOT_OK;
    UBYTE                           event_length;
    STATUS                          status = ILLEGAL_FEATURE;

    do
    {
        if((search_params != NULL) && (search_params->search_criteria != NULL))
        {
            search_criteria.criteria_type = MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_PROPERTIES;

            if(search_params->search_criteria->input_string != NULL)
            {
                event_length = strlen (search_params->search_criteria->input_string);
            }
            else
            {
                /* returning same status as CDB did */
                status = ERROR;
                break;
            }

            /* Initialise the basic event sturcture */
            memset(&basic_event, 0, sizeof(MHSI_QC_SEARCH_ELEM_BASIC_EVENT));

            /* copy the given inputted text */
            strncpy(basic_event.input_text,
                search_params->search_criteria->input_string,
                (MHSI_MAX_EVT_NAME_LEN - 1));

            basic_event.input_text_length = event_length;
            basic_event.content_nibbles       = search_params->search_criteria->event_genre;
            basic_event.user_nibbles     = search_params->search_criteria->event_content;
            basic_event.event_rating      = search_params->search_criteria->event_rating;
            basic_event.input_time.events_at_time.event_date_time =
                                        MHSI_CONVERT_TO_EPOCH(search_params->event_time.mjd,
                                                        search_params->event_time.mutc);

            /* Map search combination values w.r.t MHSI */
            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_NAME)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_NAME;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_SYNOPSIS)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_SYNOPSIS;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_GENRE)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_GENRE;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_CONTENT)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_CONTENT;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_RATING)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_RATING;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENTS_AT_TIME)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_AT_TIME;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_EXT_SYNOPSIS)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_EXT_SYNOPSIS;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENTS_AT_DATE)
            {
                /*
                 *  Note: The end date time is added as +1 day to start date time,
                 *  as its assuemed that EPG calls this only for searching events in a
                 *  day. This should be changed properly when EPG CDB exposes new enum
                 *  for between time
                 */
                /* CQ 1137786 - CLONE of 1134506: Support for new Search Screen in MHSI */
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_BETWEEN_TIME;
                basic_event.input_time.events_between_time.event_start_date_time =
                                        MHSI_CONVERT_TO_EPOCH(search_params->event_time.mjd,
                                                        search_params->event_time.mutc);
                basic_event.input_time.events_between_time.event_end_date_time =
                                        MHSI_CONVERT_TO_EPOCH(search_params->event_time.mjd + 1,
                                                        search_params->event_time.mutc);
            }

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "APICDBEventSearch",
                        "mjd %u mutc %u mjd+1 %u Start %u End %u combo %u",
                        search_params->event_time.mjd,
                        search_params->event_time.mutc,
                        search_params->event_time.mjd + 1,
                        basic_event.input_time.events_between_time.event_start_date_time,
                        basic_event.input_time.events_between_time.event_end_date_time,
                        search_params->search_criteria->search_combo));

            /* Map sort field values w.r.t MHSI */
            switch(search_params->search_criteria->sort_field)
            {
                case SORT_EVENT_NAME:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_NAME;
                    break;
                case SORT_EVENT_GENRE:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_GENRE;
                    break;
                case SORT_EVENT_SYNOPSIS:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_SYNOPSIS;
                    break;
                case SORT_EVENT_CONTENT:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_CONTENT;
                    break;
                case SORT_EVENT_RATING:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_RATING;
                    break;
                case SORT_EVENT_TIME:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_START_TIME;
                    break;
                case SORT_EVENT_EXT_SYNOPSIS:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_EXT_SYNOPSIS;
                    break;
                default:
                    basic_event.sort_field = 0;
                    break;
            }

            /* Map search type values w.r.t MHSI */
            switch(search_params->search_criteria->type)
            {
                case CDB_WILD_CARD:
                    basic_event.search_type = MHSI_API_SEARCH_TYPE_WILD_CARD;
                    break;
                case CDB_WORD_MATCH:
                    basic_event.search_type = MHSI_API_SEARCH_TYPE_WORD;
                    break;
                case CDB_STARTS_WITH:
                    basic_event.search_type = MHSI_API_SEARCH_TYPE_START_WITH;
                    break;
                default:
                    break;
            }

            search_criteria.search_element.basic_event = &basic_event;

            /* Initialise the search session to obtain search handle */
            mhsi_status = MHSI_API_CreateSearchSession(
                                          CDB_EventSearchCallBack,
                                          &search_handle);

            if (MHSI_API_STATUS_OK == mhsi_status)
            {
                /* Perform start search */
                mhsi_status = MHSI_API_StartSearch(
                                            &search_criteria,
                                            search_handle);
                if(mhsi_status == MHSI_API_STATUS_OK)
                {
                    /*
                     * ulive01149660-EPG hangs when we try to search in search screen when
                     * there is no SI data in the box (recovery method is stand-by wake-up)
                     */
                    *(search_params->search_handle) = search_handle;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "APICDBEventSearch",
                                "Search Success"));
                    status = OK;
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "APICDBEventSearch",
                                "Search Failed"));
                    status = ERROR;
                }
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            status = ILLEGAL_PARAMETER;
        }
    }while(0);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICDBEventSearchEx
 *  Description   : Perform various search operations on Event Information database
 *
 *  Parameters    : CDB_SEARCH_PARAMS_EX *search_params,
 *                  void *reserved,
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBEventSearchEx(CDB_SEARCH_PARAMS_EX *search_params, void *reserved)
{
    MHSI_API_SEARCH_CRITERIA        search_criteria;
    MHSI_QC_SEARCH_ELEM_BASIC_EVENT basic_event;
    MHSI_API_SEARCH_HANDLE          search_handle = 0;
    MHSI_API_STATUS                 mhsi_status = MHSI_API_STATUS_NOT_OK;
    UBYTE                           event_length;
    STATUS                          status = ILLEGAL_FEATURE;

    do
    {
        if((search_params != NULL) && (search_params->search_criteria != NULL))
        {
            search_criteria.criteria_type = MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_PROPERTIES;

            if(search_params->search_criteria->input_string != NULL)
            {
                event_length = strlen (search_params->search_criteria->input_string);
            }
            else
            {
                /* returning same status as CDB did */
                status = ERROR;
                break;
            }

            /* Initialise the basic event sturcture */
            memset(&basic_event, 0, sizeof(MHSI_QC_SEARCH_ELEM_BASIC_EVENT));

            /* copy the given inputted text */
            strncpy(basic_event.input_text,
                search_params->search_criteria->input_string,
                (MHSI_MAX_EVT_NAME_LEN - 1));

            basic_event.input_text_length = event_length;
            basic_event.content_nibbles       = search_params->search_criteria->event_genre;
            basic_event.user_nibbles     = search_params->search_criteria->event_content;
            basic_event.event_rating      = search_params->search_criteria->event_rating;
            basic_event.max_results_req = search_params->max_results_req;

            /* Map search combination values w.r.t MHSI */
            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_NAME)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_NAME;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_SYNOPSIS)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_SYNOPSIS;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_GENRE)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_GENRE;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_CONTENT)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_CONTENT;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_RATING)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_RATING;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENTS_AT_TIME)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_AT_TIME;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENT_EXT_SYNOPSIS)
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_EXT_SYNOPSIS;

            if (search_params->search_criteria->search_combo & CDB_SF_EVENTS_AT_DATE)
            {
                /*
                 *  Note: The end date time is added as +1 day to start date time,
                 *  as its assuemed that EPG calls this only for searching events in a
                 *  day. This should be changed properly when EPG CDB exposes new enum
                 *  for between time
                 */
                /* CQ 1137786 - CLONE of 1134506: Support for new Search Screen in MHSI */
                basic_event.search_combo |= MHSI_API_SEARCH_ON_EVENT_BETWEEN_TIME;
                basic_event.input_time.events_between_time.event_start_date_time =
                                        MHSI_CONVERT_TO_EPOCH(search_params->event_time.mjd,
                                                        search_params->event_time.mutc);

                if(search_params->event_end_time.mjd == 0 && search_params->event_end_time.mutc == 0)
                {
                    basic_event.input_time.events_between_time.event_end_date_time =
                                        MHSI_CONVERT_TO_EPOCH(search_params->event_time.mjd + 1,
                                                        search_params->event_time.mutc);
                }
                else
                {
                    basic_event.input_time.events_between_time.event_end_date_time =
                                        MHSI_CONVERT_TO_EPOCH(search_params->event_end_time.mjd,
                                                        search_params->event_end_time.mutc);
                }
            }

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "APICDBEventSearch",
                        "mjd %u mutc %u mjd+1 %u Start %u End %u combo %u",
                        search_params->event_time.mjd,
                        search_params->event_time.mutc,
                        search_params->event_time.mjd + 1,
                        basic_event.input_time.events_between_time.event_start_date_time,
                        basic_event.input_time.events_between_time.event_end_date_time,
                        search_params->search_criteria->search_combo));

            /* Map sort field values w.r.t MHSI */
            switch(search_params->search_criteria->sort_field)
            {
                case SORT_EVENT_NAME:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_NAME;
                    break;
                case SORT_EVENT_GENRE:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_GENRE;
                    break;
                case SORT_EVENT_SYNOPSIS:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_SYNOPSIS;
                    break;
                case SORT_EVENT_CONTENT:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_CONTENT;
                    break;
                case SORT_EVENT_RATING:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_RATING;
                    break;
                case SORT_EVENT_TIME:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_START_TIME;
                    break;
                case SORT_EVENT_EXT_SYNOPSIS:
                    basic_event.sort_field = MHSI_API_SORT_ON_EVENT_EXT_SYNOPSIS;
                    break;
                default:
                    basic_event.sort_field = 0;
                    break;
            }

            /* Map search type values w.r.t MHSI */
            switch(search_params->search_criteria->type)
            {
                case CDB_WILD_CARD:
                    basic_event.search_type = MHSI_API_SEARCH_TYPE_WILD_CARD;
                    break;
                case CDB_WORD_MATCH:
                    basic_event.search_type = MHSI_API_SEARCH_TYPE_WORD;
                    break;
                case CDB_STARTS_WITH:
                    basic_event.search_type = MHSI_API_SEARCH_TYPE_START_WITH;
                    break;
                default:
                    break;
            }

            search_criteria.search_element.basic_event = &basic_event;

            /* Initialise the search session to obtain search handle */
            mhsi_status = MHSI_API_CreateSearchSession(
                                          CDB_EventSearchCallBack,
                                          &search_handle);

            if (MHSI_API_STATUS_OK == mhsi_status)
            {
                /* Perform start search */
                mhsi_status = MHSI_API_StartSearch(
                                            &search_criteria,
                                            search_handle);
                if(mhsi_status == MHSI_API_STATUS_OK)
                {
                    /*
                     * ulive01149660-EPG hangs when we try to search in search screen when
                     * there is no SI data in the box (recovery method is stand-by wake-up)
                     */
                    *(search_params->search_handle) = search_handle;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "APICDBEventSearch",
                                "Search Success"));
                    status = OK;
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "APICDBEventSearch",
                                "Search Failed"));
                    status = ERROR;
                }

                if(status == OK)
                {
                    CDB_AppendSearchNode(search_handle,search_params);
                }
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            status = ILLEGAL_PARAMETER;
        }
    }while(0);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICDBCancelEventSearch
 *  Description   : Cancel the active search session
 *
 *  Parameters    : TAG search_handle,
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBCancelEventSearch(TAG search_handle)
{
    MHSI_API_SEARCH_HANDLE event_search_handle;
    MHSI_API_STATUS        mhsi_status = MHSI_API_STATUS_NOT_OK;
    STATUS                 status = ILLEGAL_FEATURE;

    event_search_handle = (MHSI_API_SEARCH_HANDLE)search_handle;

    mhsi_status = MHSI_API_StopSearch(event_search_handle);
    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICDBGetSearchResults
 *  Description   : Get the SearchResults
 *
 *  Parameters    : TAG search_handle,
 *                  CDB_SEARCH_RESULT *search_results,
 *                  SEARCH_DIRECTION search_direction,
 *                  USHORT no_of_items_to_skip,
 *                  USHORT *get_n_items,
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APICDBGetSearchResults(TAG search_handle, CDB_SEARCH_RESULT *search_results,
            SEARCH_DIRECTION search_direction, USHORT no_of_items_to_skip, USHORT *get_n_items)
{
    MHSI_API_SEARCH_HANDLE              event_search_handle;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria;
    MHSI_API_SEARCH_RESULT              event_search_results;
    MHSI_API_SEARCH_EVENT_INFO          *event_info;
    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    UBYTE                               search_result_index;
    ULONG                               result_count;
    STATUS                              status = ILLEGAL_FEATURE;

    event_search_handle = (MHSI_API_SEARCH_HANDLE)search_handle;
    get_criteria.get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_INDEX;
    get_criteria.criteria_element.index_retrieve.index = no_of_items_to_skip;
    get_criteria.criteria_element.index_retrieve.get_n_items = *get_n_items;
    event_info = (MHSI_API_SEARCH_EVENT_INFO *)
                    APIMalloc(*get_n_items * sizeof(MHSI_API_SEARCH_EVENT_INFO));
    if (NULL == event_info)
    {
        return NOT_OK;
    }

    event_search_results.result_type = MHSI_API_SEARCH_RESULT_TYPE_BASIC_EVENT;
    event_search_results.result_element.search_event_info = event_info;

    mhsi_status = MHSI_API_GetSearchResults(
                                            event_search_handle,
                                            &get_criteria,
                                            &event_search_results);
    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        result_count = get_criteria.criteria_element.index_retrieve.get_n_items;
        *get_n_items = result_count;
        if(result_count != 0)
        {
            for(search_result_index = 0; search_result_index < result_count; search_result_index++)
            {
                search_results[search_result_index].event_reference.service_id =
                    event_info[search_result_index].sref.service_id;

                search_results[search_result_index].event_reference.transport_stream_id =
                    event_info[search_result_index].sref.ts_id;

                search_results[search_result_index].event_reference.original_network_id =
                    event_info[search_result_index].sref.network_id;

                search_results[search_result_index].event_reference.event_id =
                    event_info[search_result_index].event_id;

                search_results[search_result_index].event_start_day =
                        MHSI_EPOCH_TO_MJD(event_info[search_result_index].start_date_time);

                search_results[search_result_index].event_start_time =
                        MHSI_EPOCH_TO_SEC(event_info[search_result_index].start_date_time);

                search_results[search_result_index].event_duration =
                        event_info[search_result_index].duration;

                search_results[search_result_index].event_parental_rating =
                        event_info[search_result_index].event_rating;

                search_results[search_result_index].event_genre =
                        event_info[search_result_index].content_nibbles;

                search_results[search_result_index].event_content =
                        event_info[search_result_index].user_nibbles;

                search_results[search_result_index].event_series_id=
                        event_info[search_result_index].group_id;

                (void)CopyDvbStringToBuffer(
                                      search_results[search_result_index].event_name,
                                      (UBYTE*)event_info[search_result_index].event_name,
                                      event_info[search_result_index].event_name_length,
                                      CDB_MAX_EVENT_NAME_LENGTH);
            }
        }
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }
    APIFree(event_info);
    return status;
}

#else

STATUS APICDBConfig(USHORT no_of_hours_to_store, CDB_SCHEMA_TYPE schema_type, CDB_SCHEMA_FIELDS schema_fields, USHORT max_search_results)
{
    return ILLEGAL_FEATURE;
}

STATUS APICDBEventSearch(CDB_SEARCH_PARAMS *search_params, void *reserved)
{
    return ILLEGAL_FEATURE;
}

STATUS APICDBEventSearchEx(CDB_SEARCH_PARAMS_EX *search_params, void *reserved)
{
    return ILLEGAL_FEATURE;
}

STATUS APICDBCancelEventSearch(TAG search_handle)
{
    return ILLEGAL_FEATURE;
}

STATUS APICDBGetSearchResults(TAG search_handle, CDB_SEARCH_RESULT *search_results,
            SEARCH_DIRECTION search_direction, USHORT no_of_items_to_skip, USHORT *get_n_items)
{
    return ILLEGAL_FEATURE;
}

STATUS APICDBGetSearchResultCount(TAG search_handle, USHORT *result_count)
{
    return ILLEGAL_FEATURE;
}

STATUS APIEitscStorageControl(EITSC_FLASH_COMMAND *flash_return)
{
    return ILLEGAL_FEATURE;
}

#endif /* CDB_USED */

