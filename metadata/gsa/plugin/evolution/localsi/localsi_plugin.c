/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : GSA
*  Task/Module Name     : GSA LOCALSI Plug-In
*  File Name            : localsi_plugin.c
*  Originated           : 11 - 06 - 2013 11:48 AM
*
*  Description          : This File exposes the interfaces to be called by GSA
*
*
******************************************************************************/
/* private include files */
#include "localsi_plugin_prv.h"
#include "localsi_plugin_util.h"
#include "localsi_plugin.h"

/***************************************************************************\
\ Plugin Private variables
\***************************************************************************/
static GSA_PLUGIN_CLASS f_gsa_localsi_plugin_class;
static GSA_PLUGIN_HANDLE f_gsa_localsi_plugin_handle = GSA_PLUGIN_HANDLE_ILLEGAL;

/***************************************************************************\
\ Plugin Private Functions
\***************************************************************************/
static GSA_PLUGIN_STATUS LOCALSI_PLUGIN_ValidateCriteria(GSA_PARAMETER_BAG criteria_bag,
                                                       GSA_SEARCH_SOURCE* pSources,
                                                       GSA_VALIDATION_TYPE validation_type);
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_StartSearch(GSA_PARAMETER_BAG criteria_bag,
                                                  GSA_SEARCH_SOURCE search_source,
                                                  GSA_PLUGIN_SEARCH_HANDLE* search_handle,
                                                  GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                  GSA_PLUGIN_USER_CTX user_ctxt);
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_StopSearch(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                 GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                 GSA_PLUGIN_USER_CTX user_ctxt);
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_CloseSearch(GSA_PLUGIN_SEARCH_HANDLE search_handle);
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_RetrieveSearchResults(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                            uint32_t retrieval_index,
                                                            uint32_t* pNum_elems,
                                                            GSA_RESULT_SYSTEM_DLIST* output_result_list);
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_RetrieveSearchResultsAsync(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                            GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                            GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                            GSA_PLUGIN_USER_CTX user_ctx );
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_ExpandResults(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                          GSA_GROUP_ID collapse_id,
                                                          GSA_SEARCH_SOURCE source,
                                                          GSA_RESULT_SYSTEM_DLIST* expanded_result_list);
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_CreateAutoCompSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE* autocomplete_handle,
                                                             GSA_PARAMETER_BAG pAutocomplete_criteria);
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_StartAutoCompSearch(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                        GSA_STRING_DATA* autocomplete_string,
                                                        uint32_t num_results_req,
                                                        GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb,
                                                        const GSA_PLUGIN_USER_CTX user_ctxt);
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_StopAutoCompSearch(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                       GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb,
                                                       GSA_PLUGIN_USER_CTX user_ctxt);
static GSA_PLUGIN_STATUS  LOCALSI_PLUGIN_DestroyAutoCompSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle);


static STATUS LOCALSI_PLUGIN_SearchStatusNotify(TAG search_handle, CDB_SEARCH_STATUS search_status,
                                    USHORT num_results, void *user_data);

static SEARCHFIELDS LOCALSI_PLUGIN_GetSearchFields(GSA_SEARCH_STRING_FIELDS  string_fields);


/***************************************************************************
 *********************Plugin Function definitions **************************
 ***************************************************************************/

STATUS GSA_LOCALSI_PLUGIN_Init(void)
{
    STATUS stat = NOT_OK;

    LOCALSI_PLUGIN_ENTER("GSA_LOCALSI_PLUGIN_Init");

    memset(&f_gsa_localsi_plugin_class, 0, sizeof(f_gsa_localsi_plugin_class));

    f_gsa_localsi_plugin_class.plugin_capability.sources_supported = GSA_SEARCH_SOURCE_SI;
    f_gsa_localsi_plugin_class.plugin_capability.source_ordering_capability = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    f_gsa_localsi_plugin_class.plugin_capability.source_flags = GSA_PLUGIN_SOURCE_FLAGS_LOCAL;
    f_gsa_localsi_plugin_class.xCriteria_validationInterface = LOCALSI_PLUGIN_ValidateCriteria;
    f_gsa_localsi_plugin_class.xSearchStartInterface = LOCALSI_PLUGIN_StartSearch;
    f_gsa_localsi_plugin_class.xStopSearchInterface = LOCALSI_PLUGIN_StopSearch;
    f_gsa_localsi_plugin_class.xCloseSearchInterface = LOCALSI_PLUGIN_CloseSearch;
    f_gsa_localsi_plugin_class.xRetrieveResultsInterface = LOCALSI_PLUGIN_RetrieveSearchResults;
    f_gsa_localsi_plugin_class.xRetrieveResultsAsyncInterface = LOCALSI_PLUGIN_RetrieveSearchResultsAsync;
    f_gsa_localsi_plugin_class.xExpandResultsInterface = LOCALSI_PLUGIN_ExpandResults;
    f_gsa_localsi_plugin_class.xCreateAutoCompleteSession = LOCALSI_PLUGIN_CreateAutoCompSession;
    f_gsa_localsi_plugin_class.xAutoCompleteStartInterface = LOCALSI_PLUGIN_StartAutoCompSearch;
    f_gsa_localsi_plugin_class.xAutoCompleteStopInterface = LOCALSI_PLUGIN_StopAutoCompSearch;
    f_gsa_localsi_plugin_class.xDestroyAutoCompleteSession = LOCALSI_PLUGIN_DestroyAutoCompSession;

    if (!SYSTEM_STATUS_IS_OK(LOCALSI_PLUGIN_INT_Init()))
    {
        LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_INT_Init Failed"));
    }
    else
    {
        if (GSA_API_STATUS_OK ==
            GSA_PLUGINMGR_API_Register(&f_gsa_localsi_plugin_class, &f_gsa_localsi_plugin_handle))
        {
            LOCALSI_PLUGIN_INFO(("GSA Registration Success"));
            stat = OK;
        }
        else
        {
            LOCALSI_PLUGIN_ERROR(("GSA Registration Failed"));
        }
    }

    LOCALSI_PLUGIN_EXIT(stat);
    return stat;
}

STATUS GSA_LOCALSI_PLUGIN_Term(void)
{
    LOCALSI_PLUGIN_ENTER("GSA_LOCALSI_PLUGIN_Term");
    LOCALSI_PLUGIN_INT_Term();
    if(f_gsa_localsi_plugin_handle != GSA_PLUGIN_HANDLE_ILLEGAL)
    {
        GSA_PLUGINMGR_API_Deregister(f_gsa_localsi_plugin_handle);
    }
    LOCALSI_PLUGIN_EXIT(OK);
    return OK;
}

/*===========================================================================*\
\   Plugin Functions
\*===========================================================================*/
GSA_PLUGIN_STATUS LOCALSI_PLUGIN_ValidateCriteria(GSA_PARAMETER_BAG criteria_bag,
                                              GSA_SEARCH_SOURCE* pSources,
                                              GSA_VALIDATION_TYPE validation_type)
{
    GSA_PLUGIN_STATUS                      gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_PARAMETER_BAG_PARAMETER            config_parambag;
    GSA_SEARCH_CONFIGURATIONS              search_configuration;
    GSA_AUTOCOMPLETE_CONFIGURATIONS        auto_complete_configuration;
    GSA_API_STATUS                         stat;
    bool                                   is_si_source_set = 0;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_ValidateCriteria");

#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    if (GSA_VALIDATION_TYPE_SEARCH == validation_type)
    {
       /*get the search configuration param bag*/
       stat = LOCALSI_PLUGIN_Prv_GetSearchConfiguration(&config_parambag,&search_configuration,criteria_bag);
       if (stat == GSA_API_STATUS_OK)
       {
           is_si_source_set = (0U != (GSA_SEARCH_SOURCE_SI & config_parambag.sources)) ? true : false;
           if (!is_si_source_set)
           {
               LOCALSI_PLUGIN_INFO(("No SI source set; Validate failed (Work Around)"));
           }
           else
           {
               *pSources = GSA_SEARCH_SOURCE_SI;
               gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
           }

          /*check for a valid string field*/
          if (OK == LOCALSI_PLUGIN_Prv_ValidateStringField(&search_configuration))
          {
              gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
          }
       }
       LOCALSI_PLUGIN_INFO((" gsa_plugin_status %d",gsa_plugin_status));
    }
    else if(GSA_VALIDATION_TYPE_AUTOCOMPLETE == validation_type)
    {
        stat = LOCALSI_PLUGIN_Prv_GetAutoCompleteConfiguration(&config_parambag,&auto_complete_configuration,criteria_bag);

        if(stat == GSA_API_STATUS_OK)
        {
            /*Criteria to be checked : event name should be a string search field*/
            if(IS_BIT_SET(auto_complete_configuration.string_fields,GSA_SEARCH_STRING_FIELD_RESULT_NAME))
            {
                *pSources = GSA_SEARCH_SOURCE_SI;
                gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
            }
        }
    }


#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);

    return gsa_plugin_status;
}

STATUS LOCALSI_PLUGIN_InvokeCDBAutocomplete(LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *p_autocomplete_session,
                                                            BOOLEAN api_context)
{
    GSA_PLUGIN_STATUS                      gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_API_STATUS                         gsa_api_status = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG_PARAMETER            auto_complete_param_bag;
    GSA_AUTOCOMPLETE_CONFIGURATIONS        auto_complete_configuration;
    CDB_SEARCH_PARAMS_EX                   search_param = {0};
    CDB_SEARCH_CRITERIA                    search_criteria = {0};
    UBYTE                                  string_buffer[CDB_MAX_INPUT_STRING_LENGTH]={0};
    STATUS                                 status = NOT_OK;
    GSA_STRING_DATA                           gsa_string;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_InvokeCDBAutocomplete");

    if ((LOCALSI_PLUGIN_AC_STATE_STARTED != p_autocomplete_session->state) &&
        (LOCALSI_PLUGIN_AC_STATE_INVALID != p_autocomplete_session->state))
    {
        gsa_api_status = LOCALSI_PLUGIN_Prv_GetAutoCompleteConfiguration(&auto_complete_param_bag,&auto_complete_configuration,p_autocomplete_session->criteria_bag);
        if(gsa_api_status == GSA_API_STATUS_OK)
        {
            search_param.search_criteria = &search_criteria;
            memset((void *)string_buffer,0,sizeof(string_buffer));
            search_param.search_criteria->input_string = (char *)string_buffer;
            /*    parses the GSA Autocomplete configuration structure.*/

            if (SYSTEMSTRING_NULL_HANDLE != p_autocomplete_session->ac_string)
            {
                gsa_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                gsa_string.string.system_string = p_autocomplete_session->ac_string;
                status = LOCALSI_PLUGIN_CreateAutoCompCriteriaParambag(&auto_complete_configuration, &gsa_string, p_autocomplete_session->criteria_bag, &search_param);

                if(status == OK)
                {
                    search_param.search_callback = LOCALSI_PLUGIN_SearchStatusNotify;
                    search_param.user_ctx =(void *) GSA_SESSION_TYPE_AUTOCOMP;
                    p_autocomplete_session->num_of_results = auto_complete_configuration.max_results;
                    LOCALSI_PLUGIN_INFO(("numOfResults %u",p_autocomplete_session->num_of_results));
                    search_param.search_handle = (TAG *)&(p_autocomplete_session->cdb_request_handle);
                    search_param.group_duplicates = TRUE;
					search_param.lang_handle = auto_complete_configuration.lang_handle;
                    status = APICDBEventSearchEx(&search_param, NULL);
                    if(status == OK)
                    {
                        LOCALSI_PLUGIN_INFO(("started a session, cdb_request_handle %u",p_autocomplete_session->cdb_request_handle));
                        p_autocomplete_session->state= LOCALSI_PLUGIN_AC_STATE_STARTED;
                        gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                    }
                    else
                    {
                        LOCALSI_PLUGIN_ERROR(("APICDBEventSearchEx failure, status %u",status));
                    }
                }
                SYSTEMSTRING_Destroy(p_autocomplete_session->ac_string);
                p_autocomplete_session->ac_string = SYSTEMSTRING_NULL_HANDLE;
            }
            else
            {
                LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_CreateAutoCompCriteriaParambag "));
            }
        }
        else
        {
            LOCALSI_PLUGIN_ERROR(("GSA_PARAMMGR_API_ParameterBagGetParameter"));
        }

        if (OK != status)
        {
            p_autocomplete_session->state= LOCALSI_PLUGIN_AC_STATE_FAILED;

            if (FALSE == api_context)
            {

                ((GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN)(p_autocomplete_session->ac_status_notify_cb))(
                    (GSA_PLUGIN_AUTOCOMPLETE_HANDLE)p_autocomplete_session->session_handle, GSA_PLUGIN_SEARCH_STATUS_FAILED,
                     SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE, 0 , NULL, 0U, p_autocomplete_session->user_ctxt);
            }
        }
    }

    return status;
}


STATUS LOCALSI_PLUGIN_InvokeCDBSearch(LOCALSI_PLUGIN_SEARCH_SESSION *p_search_session,
                                                  BOOLEAN api_context)
{
    GSA_API_STATUS                         gsa_api_status = GSA_API_STATUS_OK;
    STATUS status = NOT_OK;
    GSA_PARAMETER_BAG_PARAMETER starttime_parambag;
    GSA_PARAMETER_BAG_PARAMETER endtime_parambag;
    GSA_PARAMETER_BAG_PARAMETER config_parambag;
    GSA_PARAMETER_BAG_PARAMETER event_rating_parambag;
    GSA_SEARCH_CONFIGURATIONS search_configuration;
    GSA_PLUGIN_SEARCH_RESPONSE plg_search_response = {GSA_PLUGIN_SEARCH_STATUS_FAILED, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};
    UBYTE *search_string = NULL;
    USHORT length =0;
    CDB_SEARCH_PARAMS_EX search_param = {0};
    CDB_SEARCH_CRITERIA search_criteria = {0};
    UBYTE string_buffer[CDB_MAX_INPUT_STRING_LENGTH]={0};
    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_InvokeCDBSearch");

    if (LOCALSI_PLUGIN_SEARCH_STATE_INVALID == p_search_session->state)
    {
        /*get the gsa search configuration param bag*/
        gsa_api_status = LOCALSI_PLUGIN_Prv_GetSearchConfiguration(&config_parambag,&search_configuration,p_search_session->criteria_bag);
        if(GSA_API_STATUS_OK != gsa_api_status)
        {
            LOCALSI_PLUGIN_INFO(("    ParameterBagGetParameter returns %u",gsa_api_status));
        }
        else
        {
            status = LOCALSI_PLUGIN_Prv_ValidateGsaSearchConfig(&search_configuration, &search_string);
            LOCALSI_PLUGIN_INFO((" LOCALSI_PLUGIN_Prv_ValidateGsaSearchConfig %u",status));
            if (status == OK )
            {
                memset(&search_criteria,0,sizeof(search_criteria));
                memset(&search_param,0,sizeof(search_param));
                memset(string_buffer,0,sizeof(string_buffer));

                APIStrLen((UBYTE *)search_string,&length);

                if(length < CDB_MAX_INPUT_STRING_LENGTH)
                {
                    APIStrnCpy((UBYTE *)string_buffer,(UBYTE *)search_string,length);
                }
                else
                {
                    APIStrnCpy((UBYTE *)string_buffer,(UBYTE *)search_string,CDB_MAX_INPUT_STRING_LENGTH-1);
                }

                search_criteria.input_string = (char *)string_buffer;
                LOCALSI_PLUGIN_INFO(("input_string %s",search_criteria.input_string));

                search_criteria.sort_field = SORT_EVENT_NAME;
                if (search_configuration.sort_criteria.num_sort_criterion > 0 )
                {
                    /*  search criteria is considered as first sort criteria passed.*/
                    /* Mapping GSA Sort Field Type into CDB Type */
                    if(search_configuration.sort_criteria.criteria[0].field_type == GSA_RESULT_SORT_FIELD_GENRE)
                    {
                        search_criteria.sort_field = SORT_EVENT_GENRE;
                    }
                    else if (search_configuration.sort_criteria.criteria[0].field_type == GSA_RESULT_SORT_FIELD_START_TIME)
                    {
                        search_criteria.sort_field = SORT_EVENT_TIME;
                    }
                    /* Mapping GSA Sort Order Type into CDB Type (only if descending) */
                    if(search_configuration.sort_criteria.criteria[0].order_type == GSA_SORT_ORDER_DESCENDING)
                    {
                        search_criteria.order_type = SORTORDER_DESCENDING;
                    }
                }
#ifdef CONFIG_GLOBAL_SEARCH_WILD_CARD
                search_criteria.type = CDB_WILD_CARD;/* Perform Word match on search operation */
#else
                search_criteria.type = CDB_WORD_MATCH;/* Perform Word match on search operation */
#endif
                search_criteria.search_combo = LOCALSI_PLUGIN_GetSearchFields(search_configuration.search_string_info.string_fields);//CDB_SF_EVENT_NAME | CDB_SF_EVENT_SYNOPSIS; /*PCDB approach is followed, always search in event name */

                /* Set the parental value max filter (CDB_SF_EVENT_RATING_MAX) if GSA_PARAM_TYPE_PARENTAL_RATING_MAX parambag passed */
                memset(&event_rating_parambag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
                event_rating_parambag.type = GSA_PARAM_TYPE_PARENTAL_RATING_MAX;
                event_rating_parambag.sources = GSA_SEARCH_SOURCE_SI;
                gsa_api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(p_search_session->criteria_bag, &event_rating_parambag, 1);
                if(GSA_API_STATUS_OK == gsa_api_status)
                {
                    search_criteria.event_rating = event_rating_parambag.data.int_value;
                    search_criteria.search_combo |= CDB_SF_EVENT_RATING_MAX;
                }

                /*get the gsa search start time param bag*/
                memset(&starttime_parambag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
                starttime_parambag.type = GSA_PARAM_TYPE_START_TIME;
                starttime_parambag.sources = GSA_SEARCH_SOURCE_SI;
                gsa_api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(p_search_session->criteria_bag, &starttime_parambag, 1);
                if(GSA_API_STATUS_OK != gsa_api_status)
                {
                    /* if start time is zero, set it to UTC current time*/
                    APIGetUtcNdsCurrentTime(&search_param.event_time);
                }
                else
                {
                    LOCALSI_PLUGIN_INFO(("    Start time %u",starttime_parambag.data.int_value));
                    APIAnsiTimeTypeToNdsTime((const ULONG *)&starttime_parambag.data.int_value,(NDS_TIME *)&search_param.event_time);
                    search_criteria.search_combo |= CDB_SF_EVENTS_AT_DATE;
                }

                /*get the gsa search end time param bag*/
                memset(&endtime_parambag,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
                endtime_parambag.type = GSA_PARAM_TYPE_END_TIME;
                endtime_parambag.sources = GSA_SEARCH_SOURCE_SI;
                gsa_api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(p_search_session->criteria_bag, &endtime_parambag, 1);
                if(GSA_API_STATUS_OK != gsa_api_status)
                {
                    search_param.event_end_time.mjd = 0;
                    search_param.event_end_time.mutc = 0;
                }
                else
                {
                    LOCALSI_PLUGIN_INFO(("    End time %u",endtime_parambag.data.int_value));
                    APIAnsiTimeTypeToNdsTime((const ULONG *)&endtime_parambag.data.int_value,(NDS_TIME *)&search_param.event_end_time);
                    search_criteria.search_combo |= CDB_SF_EVENTS_AT_DATE;
                }

                search_param.search_criteria = &search_criteria;
                search_param.search_callback = LOCALSI_PLUGIN_SearchStatusNotify;
                search_param.user_ctx = (void *)GSA_SESSION_TYPE_SEARCH;
                search_param.search_handle = (TAG *)(&(p_search_session->cdb_request_handle));
                search_param.group_duplicates = FALSE;
				search_param.lang_handle = search_configuration.lang_handle;
                search_param.max_results_req = search_configuration.max_results_req;
                status = APICDBEventSearchEx(&search_param, NULL);

                if (status == OK)
                {
                    LOCALSI_PLUGIN_INFO(("Successful search search_handle = [%d]",p_search_session->cdb_request_handle));
                    plg_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_INITIATED;
                    p_search_session->state = LOCALSI_PLUGIN_SEARCH_STATE_STARTED;
                    ((GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN)(p_search_session->status_notify_cb))(
                                    p_search_session->session_handle,
                                    &plg_search_response,
                                    0,
                                    p_search_session->user_ctxt);

                }
                else
                {
                    LOCALSI_PLUGIN_INFO(("Failed Event search: status[0x%x],searchString[%s],searchCombo[%d] search_handle = [%d]",
                        status,search_param.search_criteria->input_string,search_param.search_criteria->search_combo,p_search_session->cdb_request_handle ));
                }
            }
            else
            {
                LOCALSI_PLUGIN_ERROR(("LOCALSI_PLUGIN_Prv_ValidateGsaSearchConfig"));
            }
        }

        if (OK != status)
        {
            p_search_session->state = LOCALSI_PLUGIN_SEARCH_STATE_FAILED;

            if (FALSE == api_context)
            {
                plg_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
                ((GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN)(p_search_session->status_notify_cb))(
                                    p_search_session->session_handle,
                                    &plg_search_response,
                                    0,
                                    p_search_session->user_ctxt);
            }
        }

        if (search_string != NULL)
        {
            LOCALSI_PLUGIN_Free(search_string);
        }
    }
    return status;
}

GSA_PLUGIN_STATUS LOCALSI_PLUGIN_StartSearch(GSA_PARAMETER_BAG criteria_bag,
                                          GSA_SEARCH_SOURCE search_source,
                                          GSA_PLUGIN_SEARCH_HANDLE* search_handle,
                                          GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                          GSA_PLUGIN_USER_CTX user_ctxt)
{
    STATUS status = NOT_OK;
    GSA_PLUGIN_STATUS gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    LOCALSI_PLUGIN_SEARCH_SESSION *p_search_session = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_StartSearch");

#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    LOCALSI_PLUGIN_Prv_GetFreeSearchSession(&p_search_session);
    if (NULL !=  p_search_session)
    {
        *search_handle =  p_search_session->session_handle;
        p_search_session->criteria_bag = criteria_bag;
        p_search_session->status_notify_cb = status_notify_cb;
        p_search_session->user_ctxt = user_ctxt;

        LOCALSI_PLUGIN_MutexLock();

#ifdef ENABLE_MHSI_SUPPORT
        if(LOCALSI_PLUGIN_IsCDBSearchSessionInUse() == FALSE)
#else
        if(LOCALSI_PLUGIN_IsCDBSessionInUse() == FALSE)
#endif
        {
            status = LOCALSI_PLUGIN_InvokeCDBSearch(p_search_session, TRUE);
            if (OK == status)
            {
                gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
            }
        }
        else
        {
            status = LOCALSI_PLUGIN_AddSessionToCDBWaitList((void *)(p_search_session->session_handle), GSA_SESSION_TYPE_SEARCH);
            if (OK == status)
            {
                gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
            }
        }

        LOCALSI_PLUGIN_MutexUnlock();

    }
    else
    {
        LOCALSI_PLUGIN_INFO(("No Search sessions available"));
    }

#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS LOCALSI_PLUGIN_StopSearch(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                         GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                         GSA_PLUGIN_USER_CTX user_ctxt)
{
    GSA_PLUGIN_STATUS               gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    STATUS                           status = NOT_OK;
    LOCALSI_PLUGIN_SEARCH_SESSION *p_search_session = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_StopSearch");

    p_search_session = LOCALSI_PLUGIN_Prv_GetSearchSessionDetails(search_handle);

    if (NULL != p_search_session)
    {
        status = OK;
        LOCALSI_PLUGIN_MutexLock();

        if((LOCALSI_PLUGIN_SEARCH_STATE_STARTED == p_search_session->state) ||
           (LOCALSI_PLUGIN_SEARCH_STATE_COMPLETED == p_search_session->state) ||
           (LOCALSI_PLUGIN_SEARCH_STATE_FAILED == p_search_session->state))
        {
            if (p_search_session->cdb_request_handle)
            {
                status = APICDBCancelEventSearch((TAG)p_search_session->cdb_request_handle);

                if (status != OK)
                {
                    LOCALSI_PLUGIN_INFO(("Search Cancellation Failed:status[0x%x]", status));
                }
                else
                {
                    LOCALSI_PLUGIN_INFO(("Search Cancellation Success search_handle =%d",search_handle));
                }
                p_search_session->cdb_request_handle = 0;
                LOCALSI_PLUGIN_UpdateCDBWaitList();
            }
            p_search_session->state = LOCALSI_PLUGIN_SEARCH_STATE_STOPPED;
        }
        else
        {
            LOCALSI_PLUGIN_RemoveSessionFromCDBWaitList((void *)search_handle);
        }

        LOCALSI_PLUGIN_MutexUnlock();

        /* Notifying GSA about search session cancellation */
        ((GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN)stop_notify_cb)(
                        (GSA_PLUGIN_SEARCH_HANDLE)search_handle,
                        GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED,
                        user_ctxt);

        if(status == OK)
        {
           gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
           LOCALSI_PLUGIN_INFO(("Stop Search Notify Success"));
        }
    }

    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS LOCALSI_PLUGIN_CloseSearch(GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    GSA_PLUGIN_STATUS               gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    STATUS                           status = NOT_OK;
    LOCALSI_PLUGIN_SEARCH_SESSION *p_search_session = NULL;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_CloseSearch");
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    p_search_session = LOCALSI_PLUGIN_Prv_GetSearchSessionDetails(search_handle);

    if (NULL != p_search_session)
    {
        LOCALSI_PLUGIN_MutexLock();

        if (p_search_session->cdb_request_handle)
        {
            status = APICDBCancelEventSearch((TAG)p_search_session->cdb_request_handle);

            if (status != OK)
            {
                LOCALSI_PLUGIN_INFO(("CDB Search Cancellation Failed:status[0x%x]", status));
            }
            else
            {
                LOCALSI_PLUGIN_INFO(("CDB Search Cancellation Success search_handle =%d",search_handle));
            }
            p_search_session->cdb_request_handle = 0;
            LOCALSI_PLUGIN_UpdateCDBWaitList();
        }
        else
        {
            status = OK;
            LOCALSI_PLUGIN_RemoveSessionFromCDBWaitList((void *)search_handle);
        }

        p_search_session->state = LOCALSI_PLUGIN_SEARCH_STATE_INVALID;
        memset(p_search_session, 0x0, sizeof(LOCALSI_PLUGIN_SEARCH_SESSION));
        p_search_session->in_use = false;

        LOCALSI_PLUGIN_MutexUnlock();
        if(status == OK)
        {
           gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
           LOCALSI_PLUGIN_INFO(("close Search Success"));
        }

    }

#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS LOCALSI_PLUGIN_RetrieveSearchResults(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                    uint32_t retrieval_index,
                                                    uint32_t* pNum_elems,
                                                    GSA_RESULT_SYSTEM_DLIST* output_result_list)
{
    GSA_PLUGIN_STATUS gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
    LOCALSI_PLUGIN_SEARCH_SESSION *p_search_session = NULL;
    STATUS cdb_status = ERROR;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_RetrieveSearchResults");
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    if (NULL != pNum_elems)
    {
        p_search_session = LOCALSI_PLUGIN_Prv_GetSearchSessionDetails(search_handle);

        if (NULL != p_search_session)
        {
            LOCALSI_PLUGIN_MutexLock();

            if (LOCALSI_PLUGIN_SEARCH_STATE_COMPLETED == p_search_session->state)
            {
                cdb_status = LOCALSI_PLUGIN_Prv_Retrieve_Results(p_search_session->cdb_request_handle, retrieval_index,
                                                    (ULONG*)pNum_elems, output_result_list, GSA_SESSION_TYPE_SEARCH, NULL);
                if (OK != cdb_status)
                {
                    LOCALSI_PLUGIN_ERROR(("Setting gsa_plugin_status to %u", GSA_PLUGIN_STATUS_NOT_OK));
                    gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                }
            }

            LOCALSI_PLUGIN_MutexUnlock();
        }
    }
    else
    {
        LOCALSI_PLUGIN_ERROR(("Setting gsa_plugin_status to %u", GSA_PLUGIN_STATUS_INVALID_PARAM));
        gsa_plugin_status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    }

#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

/* Not required in the current scope. Will be implemented in future scope */
GSA_PLUGIN_STATUS LOCALSI_PLUGIN_RetrieveSearchResultsAsync(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                         GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                         GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                         GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_RetrieveSearchResultsAsync");
    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

/* Not required in the current scope. Will be implemented in future scope */
GSA_PLUGIN_STATUS LOCALSI_PLUGIN_ExpandResults(GSA_PLUGIN_SEARCH_HANDLE    search_handle,
                                            GSA_GROUP_ID                collapse_id,
                                            GSA_SEARCH_SOURCE           source,
                                            GSA_RESULT_SYSTEM_DLIST*    expanded_result_list)
{
    GSA_PLUGIN_STATUS gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_ExpandResults");
    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS LOCALSI_PLUGIN_CreateAutoCompSession(
                           GSA_PLUGIN_AUTOCOMPLETE_HANDLE*     autocomplete_handle,
                           GSA_PARAMETER_BAG                   criteria_bag)
{
    GSA_PLUGIN_STATUS gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *autcomplete_session = NULL;
    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_CreateAutoCompSession");
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    if(f_gsa_localsi_plugin_handle != GSA_PLUGIN_HANDLE_ILLEGAL)
    {
        LOCALSI_PLUGIN_Prv_GetFreeAutocompleteSession(&autcomplete_session);
        if(NULL != autcomplete_session)
        {
            LOCALSI_PLUGIN_MutexLock();
            autcomplete_session->criteria_bag = criteria_bag;
            LOCALSI_PLUGIN_MutexUnlock();
            *autocomplete_handle = autcomplete_session->session_handle;
            LOCALSI_PLUGIN_INFO(("autocomplete_handle %u cdb_request_handle %u",*autocomplete_handle,(ULONG)autcomplete_session->cdb_request_handle));
            gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
        }
        else
        {
            LOCALSI_PLUGIN_ERROR(("Unable to locate a free AutoComplete session handle"));
        }
    }
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif
    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS LOCALSI_PLUGIN_StartAutoCompSearch(
                GSA_PLUGIN_AUTOCOMPLETE_HANDLE                  autocomplete_handle,
                GSA_STRING_DATA*                                autocomplete_string,
                uint32_t                                        num_results_req,
                GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN    autocomplete_notify_result_cb,
                const GSA_PLUGIN_USER_CTX                       user_ctxt)
{
    GSA_PLUGIN_STATUS                      gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *  auto_comp_session;
    STATUS                                 status = NOT_OK;

    num_results_req = num_results_req;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_StartAutoCompSearch");
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    LOCALSI_PLUGIN_INFO(("num_results_req %u",num_results_req));
    if(f_gsa_localsi_plugin_handle != GSA_PLUGIN_HANDLE_ILLEGAL)
    {
        LOCALSI_PLUGIN_INFO(("autocomplete_handle %u",autocomplete_handle));
        auto_comp_session = LOCALSI_PLUGIN_Prv_GetAutocompleteSessionDetails(autocomplete_handle);

        if(auto_comp_session != NULL)
        {
            LOCALSI_PLUGIN_MutexLock();

            auto_comp_session->user_ctxt = user_ctxt;
            auto_comp_session->ac_status_notify_cb = (void*)autocomplete_notify_result_cb;
            auto_comp_session->ac_string = SYSTEMSTRING_NULL_HANDLE;

            if ((GSA_STRING_TYPE_SYSTEM_STRING == autocomplete_string->string_type) &&
                (SYSTEMSTRING_NULL_HANDLE != autocomplete_string->string.system_string))
            {
                SYSTEMSTRING_Clone(autocomplete_string->string.system_string, &(auto_comp_session->ac_string));
            }

            if(auto_comp_session->cdb_request_handle == 0U)
            {
#ifdef ENABLE_MHSI_SUPPORT
                if(LOCALSI_PLUGIN_IsCDBAutoCompleteSessionInUse() == FALSE)
#else
                if(LOCALSI_PLUGIN_IsCDBSessionInUse() == FALSE)
#endif
                {
                    status = LOCALSI_PLUGIN_InvokeCDBAutocomplete(auto_comp_session, TRUE);
                    if (OK == status)
                    {
                        gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                    }
                }
                else
                {
                    status = LOCALSI_PLUGIN_AddSessionToCDBWaitList((void *)(auto_comp_session->session_handle), GSA_SESSION_TYPE_AUTOCOMP);
                    if (OK == status)
                    {
                        gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                    }
                }
            }
            else
            {
                /* to clear any previous session*/
                LOCALSI_PLUGIN_INFO(("Clear any previous session, cdb_request_handle %u",auto_comp_session->cdb_request_handle));
                status = APICDBCancelEventSearch((TAG)auto_comp_session->cdb_request_handle);
                LOCALSI_PLUGIN_INFO(("APICDBCancelEventSearch %u",status));
                auto_comp_session->cdb_request_handle = 0U;

                status = LOCALSI_PLUGIN_InvokeCDBAutocomplete(auto_comp_session, TRUE);
                if (OK == status)
                {
                    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                }
            }

            LOCALSI_PLUGIN_MutexUnlock();
        }
    }
    LOCALSI_PLUGIN_INFO(("gsa_plugin_status %u",gsa_plugin_status));
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS LOCALSI_PLUGIN_StopAutoCompSearch(GSA_PLUGIN_AUTOCOMPLETE_HANDLE           autocomplete_handle,
                                              GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN   ac_stop_notify_cb,
                                              GSA_PLUGIN_USER_CTX                         user_ctx)
{
    GSA_PLUGIN_STATUS gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *auto_comp_session;
    STATUS status = NOT_OK;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_StopAutoCompSearch");
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    if(f_gsa_localsi_plugin_handle != GSA_PLUGIN_HANDLE_ILLEGAL)
    {
        LOCALSI_PLUGIN_INFO(("autocomplete_handle %u",autocomplete_handle));
        auto_comp_session = LOCALSI_PLUGIN_Prv_GetAutocompleteSessionDetails(autocomplete_handle);

        if(auto_comp_session != NULL)
        {
            status = OK;
            LOCALSI_PLUGIN_MutexLock();

            if (SYSTEMSTRING_NULL_HANDLE != auto_comp_session->ac_string)
            {
                SYSTEMSTRING_Destroy(auto_comp_session->ac_string);
                auto_comp_session->ac_string = SYSTEMSTRING_NULL_HANDLE;
            }

            if((auto_comp_session->state == LOCALSI_PLUGIN_AC_STATE_STARTED) ||
               (auto_comp_session->state == LOCALSI_PLUGIN_AC_STATE_FAILED) ||
               (auto_comp_session->state == LOCALSI_PLUGIN_AC_STATE_START_COMPLETED))
            {
                if(auto_comp_session->cdb_request_handle != 0U)
                {
                    status = APICDBCancelEventSearch((TAG)auto_comp_session->cdb_request_handle);
                    LOCALSI_PLUGIN_INFO(("APICDBCancelEventSearch %u",status));
                    if (status == OK)
                    {
                        LOCALSI_PLUGIN_INFO(("Search Cancellation success"));
                    }
                    else
                    {
                        LOCALSI_PLUGIN_ERROR(("Search Cancellation Failed:status[0x%x]", status));
                    }
                    auto_comp_session->cdb_request_handle = 0U;
                    LOCALSI_PLUGIN_UpdateCDBWaitList();
                }
            }
            auto_comp_session->state = LOCALSI_PLUGIN_AC_STATE_STOPPED;

            LOCALSI_PLUGIN_MutexUnlock();

            LOCALSI_PLUGIN_INFO(("Sending AUTO COMP STOP notification"));
            ((GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN)(ac_stop_notify_cb))(
                                        (GSA_PLUGIN_AUTOCOMPLETE_HANDLE)autocomplete_handle,
                                        GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED,
                                        user_ctx);
            LOCALSI_PLUGIN_INFO(("Sent AUTO COMP STOP notification"));
            gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
        }
    }
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

static GSA_PLUGIN_STATUS LOCALSI_PLUGIN_DestroyAutoCompSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE  autocomplete_handle)
{
    GSA_PLUGIN_STATUS gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *auto_comp_session;
    STATUS status = NOT_OK;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_DestroyAutoCompSession");
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    if(f_gsa_localsi_plugin_handle != GSA_PLUGIN_HANDLE_ILLEGAL)
    {
        auto_comp_session = LOCALSI_PLUGIN_Prv_GetAutocompleteSessionDetails(autocomplete_handle);
        if(auto_comp_session != NULL)
        {
            LOCALSI_PLUGIN_MutexLock();

            if (SYSTEMSTRING_NULL_HANDLE != auto_comp_session->ac_string)
            {
                SYSTEMSTRING_Destroy(auto_comp_session->ac_string);
                auto_comp_session->ac_string = SYSTEMSTRING_NULL_HANDLE;
            }

            if (auto_comp_session->cdb_request_handle)
            {
                status = APICDBCancelEventSearch((TAG)auto_comp_session->cdb_request_handle);

                if (status != OK)
                {
                    LOCALSI_PLUGIN_INFO(("CDB Search Cancellation Failed:status[0x%x]", status));
                }
                else
                {
                    LOCALSI_PLUGIN_INFO(("CDB Search Cancellation Success search_handle =%d",auto_comp_session->cdb_request_handle));
                }
                auto_comp_session->cdb_request_handle = 0;
                LOCALSI_PLUGIN_UpdateCDBWaitList();
            }
            else
            {
                LOCALSI_PLUGIN_RemoveSessionFromCDBWaitList((void *)autocomplete_handle);
            }

            auto_comp_session->session_handle = 0;
            auto_comp_session->cdb_request_handle = 0U;
            auto_comp_session->state= LOCALSI_PLUGIN_AC_STATE_DESTROYED;
            auto_comp_session->in_use = false;

            LOCALSI_PLUGIN_MutexUnlock();

            gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
        }
    }
#ifdef ENABLE_GSA_LOCALSIPLUGIN_MEMORY_STATS
    LOCALSI_PLUGIN_UTIL_Print_MemoryStats(__FUNCTION__, __LINE__);
#endif

    LOCALSI_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

static STATUS LOCALSI_PLUGIN_SearchStatusNotify(TAG session_handle, CDB_SEARCH_STATUS search_status,
                                    USHORT num_results, void* user_data)
{
    STATUS status = OK;
    GSA_SESSION_TYPE session_type = (GSA_SESSION_TYPE)user_data;
    LOCALSI_PLUGIN_AUTOCOMPLETE_SESSION *autocomplete_session = NULL;
    LOCALSI_PLUGIN_SEARCH_SESSION         *search_session = NULL;
    GSA_RESULT_SYSTEM_DLIST     result_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    ULONG                       num_of_results = 0;
    GSA_PLUGIN_SEARCH_RESPONSE plg_search_response = {GSA_PLUGIN_SEARCH_STATUS_FAILED, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_SearchStatusNotify");

    LOCALSI_PLUGIN_INFO(("SEARCH status Callback session_handle[%u] search_status[%d]",session_handle,search_status));

    switch(search_status)
    {
        case CDB_SEARCH_STATUS_FAILED:
        case CDB_SEARCH_STATUS_COMPLETED:
            if (GSA_SESSION_TYPE_SEARCH == session_type)
            {
                LOCALSI_PLUGIN_MutexLock();

                search_session = LOCALSI_PLUGIN_Prv_GetSearchSessByReqHandle((ULONG)session_handle);

                if ((NULL != search_session) &&
                    (LOCALSI_PLUGIN_SEARCH_STATE_STARTED == search_session->state))
                {
                    if (CDB_SEARCH_STATUS_COMPLETED == search_status)
                    {
                        plg_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
                        search_session->state = LOCALSI_PLUGIN_SEARCH_STATE_COMPLETED;
                        /*Currently CDB doesnt support search failed. While integrating MHSI seacrch status failure also should be considered.*/
                    }
                    else
                    {
                        search_session->state = LOCALSI_PLUGIN_SEARCH_STATE_FAILED;
                    }
                    LOCALSI_PLUGIN_INFO(("Sending SEARCH status notification search_status 0x%x", plg_search_response.search_status));
                    ((GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN)(search_session->status_notify_cb))(
                                                (GSA_PLUGIN_SEARCH_HANDLE)(search_session->session_handle),
                                                &plg_search_response,
                                                num_results,
                                                search_session->user_ctxt);
                }
                status = OK;

                LOCALSI_PLUGIN_MutexUnlock();
            }
            else if(GSA_SESSION_TYPE_AUTOCOMP == session_type)
            {
                LOCALSI_PLUGIN_MutexLock();

                autocomplete_session = LOCALSI_PLUGIN_Prv_GetAutocompleteSessByReqHandle((ULONG)session_handle);

                if((autocomplete_session!=NULL) &&
                   (autocomplete_session->state == LOCALSI_PLUGIN_AC_STATE_STARTED))
                {
                    if (CDB_SEARCH_STATUS_COMPLETED == search_status)
                    {
                        num_of_results = autocomplete_session->num_of_results;

                        LOCALSI_PLUGIN_INFO(("numOfResults %u",autocomplete_session->num_of_results));
                        /*call retrieve results*/
                        status = LOCALSI_PLUGIN_Prv_Retrieve_Results((ULONG)session_handle,
                                                                  0U,
                                                                  &num_of_results,
                                                                  &result_list,
                                                                  GSA_SESSION_TYPE_AUTOCOMP,
                                                                  NULL);
                         if(OK != status)
                         {
                             num_of_results = 0U;
                         }
                         autocomplete_session->state = LOCALSI_PLUGIN_AC_STATE_START_COMPLETED;
                         plg_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
                    }
                    else
                    {
                        autocomplete_session->state = LOCALSI_PLUGIN_AC_STATE_FAILED;
                    }
                    LOCALSI_PLUGIN_INFO(("Before sending AUTO COMP status notification"));

                    ((GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN)(autocomplete_session->ac_status_notify_cb))(
                        (GSA_PLUGIN_AUTOCOMPLETE_HANDLE)autocomplete_session->session_handle, plg_search_response.search_status,
                         result_list, num_of_results , NULL, 0U, autocomplete_session->user_ctxt);
                    LOCALSI_PLUGIN_INFO(("After sending AUTO COMP status notification"));
                }
                status = OK;

                LOCALSI_PLUGIN_MutexUnlock();
            }
            break;
        default:
            break;
    }
    /*In next sprint when Autocomplete will be supported the free should be done with the criteria of user_ctx  != Null*/

    return status;
}

static SEARCHFIELDS LOCALSI_PLUGIN_GetSearchFields(GSA_SEARCH_STRING_FIELDS  string_fields)
{
    SEARCHFIELDS cdb_search_fields = CDB_SF_EVENT_NAME;

    LOCALSI_PLUGIN_ENTER("LOCALSI_PLUGIN_GetSearchFields");

    if ((string_fields & GSA_SEARCH_STRING_FIELD_RESULT_NAME) == GSA_SEARCH_STRING_FIELD_RESULT_NAME)
    {
        cdb_search_fields |= CDB_SF_EVENT_NAME;
    }
    if ((string_fields & GSA_SEARCH_STRING_FIELD_SYNOPSIS) == GSA_SEARCH_STRING_FIELD_SYNOPSIS)
    {
        cdb_search_fields |= CDB_SF_EVENT_SYNOPSIS;
    }

    LOCALSI_PLUGIN_INFO(("GSA Search Fields [0x%X] CDB Search Fields [0x%X]", string_fields, cdb_search_fields));


	return cdb_search_fields;
}



