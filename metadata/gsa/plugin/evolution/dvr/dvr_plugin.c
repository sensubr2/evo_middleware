/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : GSA
*  Task/Module Name     : GSA DVR Plug-In
*  File Name            : dvr_plugin.c
*  Author               : Sairam G
*  Originated           : 11 - 06 - 2013 11:48 AM
*
*  Description          : This File exposes the interfaces to be called by GSA
*
*
******************************************************************************/
/* private include files */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
#include "dvr_plugin_prv.h"
#include "dvr_plugin.h"
/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/
/*lint -e717 */ /* This is to supress do while(0) */
/*lint -e801 */ /* This is for goto */
/*lint -e611 */ /* This is for susp cast. it comes for only func ptrs present here */

/***************************************************************************\
\ Plugin Private variables
\***************************************************************************/

static GSA_PLUGIN_CLASS   f_gsa_dvr_plugin_class;
static PCDB_CLIENT_HANDLE f_pcdb_handle = PCDB_INVALID_CLIENT_HANDLE;
static GSA_PLUGIN_HANDLE  f_gsa_dvr_plugin_handle;
extern bool               g_is_cmdc_list_search_in_dvr_enabled ;

/***************************************************************************\
\ Plugin Private Functions
\***************************************************************************/
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_ValidateCriteria(GSA_PARAMETER_BAG    criteria_bag,
                                                       GSA_SEARCH_SOURCE*   pSources,
                                                       GSA_VALIDATION_TYPE  validation_type);
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_StartSearch(GSA_PARAMETER_BAG                      criteria_bag,
                                                  GSA_SEARCH_SOURCE                      search_source,
                                                  GSA_PLUGIN_SEARCH_HANDLE*              search_handle,
                                                  GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN  status_notify_cb,
                                                  GSA_PLUGIN_USER_CTX                    user_ctxt);
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_StopSearch(GSA_PLUGIN_SEARCH_HANDLE            search_handle,
                                                 GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                 GSA_PLUGIN_USER_CTX                 user_ctxt);
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_CloseSearch(GSA_PLUGIN_SEARCH_HANDLE search_handle);
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_RetrieveSearchResults(GSA_PLUGIN_SEARCH_HANDLE   search_handle,
                                                            uint32_t                   retrieval_index,
                                                            uint32_t*                  pNum_elems,
                                                            GSA_RESULT_SYSTEM_DLIST*   output_result_list);
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_RetrieveSearchResultsAsync(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                            GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                            GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                            GSA_PLUGIN_USER_CTX user_ctx );
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_ExpandResults(GSA_PLUGIN_SEARCH_HANDLE   search_handle,
                                                          GSA_GROUP_ID               collapse_id,
                                                          GSA_SEARCH_SOURCE          source,
                                                          GSA_RESULT_SYSTEM_DLIST*   expanded_result_list);
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_CreateAutoCompSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE*  autocomplete_handle,
                                                             GSA_PARAMETER_BAG                pAutocomplete_criteria);
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_StartAutoCompSearch(GSA_PLUGIN_AUTOCOMPLETE_HANDLE               autocomplete_handle,
                                                        GSA_STRING_DATA*                             autocomplete_string,
                                                        uint32_t                                     num_results_req,
                                                        GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb,
                                                        const GSA_PLUGIN_USER_CTX                    user_ctxt);
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_StopAutoCompSearch(GSA_PLUGIN_AUTOCOMPLETE_HANDLE            autocomplete_handle,
                                                       GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb,
                                                       GSA_PLUGIN_USER_CTX                       user_ctxt);
PRVFUNC GSA_PLUGIN_STATUS  DVR_PLUGIN_DestroyAutoCompSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle);

PRVFUNC XSTATUS DVR_PLUGIN_SearchStatusNotify (PCDB_SESSION_HANDLE session_handle,
                                PCDB_SEARCH_STATUS search_status,
                                XULONG num_results,
                                PCDB_CLIENT_USER_DATA user_data);
PRVFUNC XSTATUS DVR_PLUGIN_StopSearchNotify (PCDB_SESSION_HANDLE session_handle,
                                PCDB_SEARCH_STATUS search_status,
                                PCDB_CLIENT_USER_DATA user_data);
PRVFUNC XSTATUS DVR_PLUGIN_RetrieveAsyncNotify(PCDB_SESSION_HANDLE session_handle,
                                PCDB_CLIENT_USER_DATA user_data);

PRVFUNC XSTATUS DVR_PLUGIN_RegisterWithPCDB(void);

/***************************************************************************
 *********************Plugin Function definitions **************************
 ***************************************************************************/

PRVFUNC XSTATUS DVR_PLUGIN_RegisterWithPCDB(void)
{
    PCDB_CLIENT   pcdb_client;
    XSTATUS       stat = X_ERROR;
    XBOOL         is_db_ready = XFALSE;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_RegisterWithPCDB");

    if(PCDB_INVALID_CLIENT_HANDLE == f_pcdb_handle)
    {
        if((X_OK == (stat = PCDB_IsDBReady(&is_db_ready))) && (XTRUE == is_db_ready))
        {
            memset(&pcdb_client, 0, sizeof(pcdb_client));
            memcpy(pcdb_client.client_name, DVR_PLUGIN_NAME, strlen(DVR_PLUGIN_NAME));
            pcdb_client.pCb_notify_search_stat = DVR_PLUGIN_SearchStatusNotify;
            pcdb_client.pCb_notify_search_stop= DVR_PLUGIN_StopSearchNotify;
            pcdb_client.pCb_notify_update = NULL;
            pcdb_client.pCb_notify_async_retrieve=DVR_PLUGIN_RetrieveAsyncNotify;
            pcdb_client.pCb_notify_db_status = NULL;
            pcdb_client.max_sessions = GSA_MAX_SEARCH_SESSIONS +
                                     GSA_MAX_AUTOCOMPLETE_SESSIONS;
            if(X_OK == (stat = PCDB_RegisterClient(&pcdb_client, &f_pcdb_handle)))
            {
                stat = X_OK;
                DVR_PLUGIN_INFO(("PCDB_RegisterClient Sucess"));
            }
            else
            {
                /*there is no client slot*/
                DVR_PLUGIN_ERROR(("PCDB_RegisterClient Failed: No client slot available stat %u", stat));
                stat = XSTATUS_CLIENT_SESSIONS_FULL;
            }
        }
        else
        {
            DVR_PLUGIN_ERROR(("PCDB_IsDBReady Failed: is_db_ready %u stat %u", is_db_ready, stat));
        }
    }
    else
    {
        stat = X_OK;
    }

    DVR_PLUGIN_EXIT(stat);
    return stat;
}

PUBFUNC XSTATUS GSA_DVR_PLUGIN_Init(void)
{
    XSTATUS       stat = X_ERROR;

    DVR_PLUGIN_ENTER("GSA_DVR_PLUGIN_Init");

    memset(&f_gsa_dvr_plugin_class, 0, sizeof(f_gsa_dvr_plugin_class));

    f_gsa_dvr_plugin_class.plugin_capability.sources_supported = GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP;
    f_gsa_dvr_plugin_class.plugin_capability.source_ordering_capability = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    f_gsa_dvr_plugin_class.plugin_capability.source_flags = GSA_PLUGIN_SOURCE_FLAGS_LOCAL;
    f_gsa_dvr_plugin_class.xCriteria_validationInterface = DVR_PLUGIN_ValidateCriteria;
    f_gsa_dvr_plugin_class.xSearchStartInterface = DVR_PLUGIN_StartSearch;
    f_gsa_dvr_plugin_class.xStopSearchInterface = DVR_PLUGIN_StopSearch;
    f_gsa_dvr_plugin_class.xCloseSearchInterface = DVR_PLUGIN_CloseSearch;
    f_gsa_dvr_plugin_class.xRetrieveResultsInterface = DVR_PLUGIN_RetrieveSearchResults;
    f_gsa_dvr_plugin_class.xRetrieveResultsAsyncInterface = DVR_PLUGIN_RetrieveSearchResultsAsync;
    f_gsa_dvr_plugin_class.xExpandResultsInterface = DVR_PLUGIN_ExpandResults;
    f_gsa_dvr_plugin_class.xCreateAutoCompleteSession = DVR_PLUGIN_CreateAutoCompSession;
    f_gsa_dvr_plugin_class.xAutoCompleteStartInterface = DVR_PLUGIN_StartAutoCompSearch;
    f_gsa_dvr_plugin_class.xAutoCompleteStopInterface = DVR_PLUGIN_StopAutoCompSearch;
    f_gsa_dvr_plugin_class.xDestroyAutoCompleteSession = DVR_PLUGIN_DestroyAutoCompSession;

    if(!SYSTEM_STATUS_IS_OK(DVR_PLUGIN_INT_Init()))
    {
        DVR_PLUGIN_ERROR(("DVR_PLUGIN_INT_Init Failed status 0x%X"));
    }
    else
    {
        (void)DVR_PLUGIN_RegisterWithPCDB();
        if(GSA_API_STATUS_OK ==
            GSA_PLUGINMGR_API_Register(&f_gsa_dvr_plugin_class, &f_gsa_dvr_plugin_handle))
        {
            DVR_PLUGIN_ERROR(("GSA Registration Success"));
            stat = X_OK;
        }
        else
        {
            DVR_PLUGIN_ERROR(("GSA Registration Failed"));
        }
    }

    DVR_PLUGIN_EXIT(stat);
    return stat;
}

PUBFUNC XSTATUS DVR_PLUGIN_Term(void)
{
    DVR_PLUGIN_ENTER("DVR_PLUGIN_Term");

    DVR_PLUGIN_INT_Term();
    GSA_PLUGINMGR_API_Deregister(f_gsa_dvr_plugin_handle);
    PCDB_UnRegisterClient (f_pcdb_handle);
    f_pcdb_handle = PCDB_INVALID_CLIENT_HANDLE;

    DVR_PLUGIN_EXIT(X_OK);
    return X_OK;
}

/*===========================================================================*\
\   Plugin Functions
\*===========================================================================*/
GSA_PLUGIN_STATUS DVR_PLUGIN_ValidateCriteria(GSA_PARAMETER_BAG   criteria_bag,
                                              GSA_SEARCH_SOURCE*  pSources,
                                              GSA_VALIDATION_TYPE validation_type)
{
    GSA_API_STATUS                      stat;
    XSTATUS                             registration_stat = X_ERROR;
    GSA_PLUGIN_STATUS                   gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint32_t                            criteria_count = 0;
    XULONG                              loop = 0;
    GSA_PARAM_TYPE_AND_SOURCE*          type_sources = NULL;
    GSA_PARAMETER_BAG_PARAMETER         config_parambag;
    GSA_SEARCH_CONFIGURATIONS           search_configuration;
    GSA_PARAMETER_BAG_PARAMETER         groupparamBag;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     auto_complete_configuration;
    bool                                is_invalid_param_set = false;
    bool                                is_dvr_source_set = 0;
    CU_CONTENT_TYPE                     type;
    CU_CONTENT_SOURCE                   source;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_ValidateCriteria");

    registration_stat = DVR_PLUGIN_RegisterWithPCDB();
    DVR_PLUGIN_CHECK_EXPRESSION(X_OK == registration_stat);

    if(GSA_VALIDATION_TYPE_SEARCH == validation_type)
    {
        stat = GSA_PARAMMGR_API_GetCriteriaCount(criteria_bag,
                            (GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_GROUP),
                            &criteria_count);
        DVR_PLUGIN_CHECK_ERROR((stat == GSA_API_STATUS_OK),
                                                      gsa_plugin_status,
                                                      GSA_PLUGIN_STATUS_NOT_OK);
        DVR_PLUGIN_INFO(("PCDB Validte criteria: CriteriaCount = %lu", criteria_count));

        if(0u != criteria_count)
        {
            /*Validate:  Allocating mem for type and source*/
            type_sources = (GSA_PARAM_TYPE_AND_SOURCE*) DVR_PLUGIN_Malloc((criteria_count * sizeof(GSA_PARAM_TYPE_AND_SOURCE)));
            DVR_PLUGIN_CHECK_ERROR((type_sources != NULL),
                                                           gsa_plugin_status,
                                                           GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

            /*get the types(Search Fields) and search sources*/
            stat = GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet(criteria_bag,
                                                               (GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP),
                                                               type_sources,
                                                               &criteria_count);
            DVR_PLUGIN_CHECK_ERROR((stat == GSA_API_STATUS_OK),
                                                          gsa_plugin_status,
                                                          GSA_PLUGIN_STATUS_NOT_OK);

            /*check for atleast one valid search field*/
            for(loop = 0U; loop < criteria_count; loop++)
            {
                if((GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP) & type_sources[loop].source_mask)
                {
                    DVR_PLUGIN_INFO(("PBag No: %lu, PARAM Bag Type %u",
                                                        loop,
                                                        type_sources[loop].type));
                    switch(type_sources[loop].type)
                    {
                        case GSA_PARAM_TYPE_GENRE:
                        case GSA_PARAM_TYPE_SUB_GENRE:
                        case GSA_PARAM_TYPE_PARENTAL_RATING_MAX:
                        case GSA_PARAM_TYPE_PARENTAL_RATING_MIN:
                        case GSA_PARAM_TYPE_CRITERIA_FLAG:
                        case GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST:
                        case GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER:
                        case GSA_PARAM_TYPE_DVR_KEEP_FLAG:
                        case GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG:
                        case GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST:
                        case GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG:
                        case GSA_PARAM_TYPE_GROUP_TYPE_FLAG:
                        case GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST:
                        case GSA_PARAM_TYPE_CAROUSEL_MODE:
                        case GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE:
                        case GSA_PARAM_TYPE_EPG_INFO_MASK:
                        case GSA_PARAM_TYPE_SERVICE_TYPE_MASK:
                        case GSA_PARAM_TYPE_ARCHIVED_CONTENT_FLAG:
                        case GSA_PARAM_TYPE_SEASON_NUMBER:
                            gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                            break;
                        case GSA_PARAM_TYPE_CONTENT_GROUP_ID:
                            /*get the source and Group
                            and cross verify if it is your source and group*/

                            /*get the search configuration param bag for group contents*/
                            groupparamBag.data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
                            groupparamBag.data.string_data.string.plain_string.pString = NULL;
                            groupparamBag.data.string_data.string.plain_string.string_len = 0U;
                            groupparamBag.type = GSA_PARAM_TYPE_CONTENT_GROUP_ID;
                            groupparamBag.sources = (GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP);
                            stat = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &groupparamBag, 1);
                            DVR_PLUGIN_CHECK_ERROR((stat == GSA_API_STATUS_OK),
                                                                          gsa_plugin_status,
                                                                          GSA_PLUGIN_STATUS_NOT_OK);

                            CU_GetContentType(
                                groupparamBag.data.string_data.string.plain_string.pString,&type);
                            CU_GetContentSource(
                                groupparamBag.data.string_data.string.plain_string.pString,&source);
                            if((CU_CONTENT_TYPE_GROUP == type) && (CU_CONTENT_SOURCE_LOCAL == source))
                            {
                                gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                            }
                            else if((true== g_is_cmdc_list_search_in_dvr_enabled) &&
                                    ((CU_CONTENT_TYPE_GROUP == type) && (CU_CONTENT_SOURCE_CMDC == source)))
                            {
                                /* Astro requirnment is to highlight the episode,next to highest watched asset on group expansion
                                from catalogue Page . which need to search the CMDC content in Disk, hence source CMDC is also added*/
                                gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                            }
                            else
                            {
                                gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                                DVR_PLUGIN_CHECK_EXPRESSION(GSA_PLUGIN_STATUS_OK == gsa_plugin_status);
                            }
                            break;
                        case GSA_PARAM_TYPE_CATALOGUE_ID:
                        case GSA_PARAM_TYPE_CURRENCY_CODE:
                        case GSA_PARAM_TYPE_REGION_ID:
                        case GSA_PARAM_TYPE_CLIENT_ID:
                        case GSA_PARAM_TYPE_ISPURCHASABLE_FLAG:
                        case GSA_PARAM_TYPE_HAS_PARENT_GROUP_FLAG:
                        case GSA_PARAM_TYPE_SERVER_URI_LIST:
                        case GSA_PARAM_TYPE_START_TIME:
                        case GSA_PARAM_TYPE_END_TIME:
                            DVR_PLUGIN_INFO(("Ignored PARAM Bag"));
                            break;
                        default:
                            is_invalid_param_set  = true;
                            DVR_PLUGIN_INFO(("Unsupported PARAM Bag"));
                            break;
                    }
                }
            }
            /*default evolution behaviour*/
            /*if there is atleast one invalid search criterion,
              return after setting status NOT OK*/

#ifndef GSA_DVR_PLUGIN_IGNORE_UNSUPPORTED_GSA_PARAMS
            if(is_invalid_param_set)
            {
                gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                DVR_PLUGIN_CHECK_EXPRESSION(GSA_PLUGIN_STATUS_OK == gsa_plugin_status);
            }
#endif
        }

        /*get the search configuration param bag*/
        config_parambag.data.aggr_data.pData = (void*) &search_configuration;
        config_parambag.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
        config_parambag.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        config_parambag.sources = (GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP);
        stat = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &config_parambag, 1);
        DVR_PLUGIN_CHECK_ERROR((stat == GSA_API_STATUS_OK),
                                                      gsa_plugin_status,
                                                      GSA_PLUGIN_STATUS_NOT_OK);

        DVR_PLUGIN_INFO(("sources mask = %lu", config_parambag.sources));
        /* TODO: this is just a work around till we find a way to filter based on plugins */
        is_dvr_source_set =
            (0U != (GSA_SEARCH_SOURCE_DVR & config_parambag.sources)) ? true : false;

        if(!is_dvr_source_set)
        {
            DVR_PLUGIN_INFO(("No DVR source set; Validate failed (Work Around)"));
            gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
            DVR_PLUGIN_CHECK_EXPRESSION(GSA_PLUGIN_STATUS_OK == gsa_plugin_status);
        }

        if(GSA_PLUGIN_STATUS_NOT_OK == gsa_plugin_status)
        {
            /*  need to check for a valid string search field, only if there are no other valid param bags*/
            if(0U == search_configuration.search_string_info.string_fields)
            {
                DVR_PLUGIN_INFO(("Config Param Bag Has No Search String"));
                gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
            }
            else
            {
                /*check for a valid string field*/
                if(X_OK == DVR_PLUGIN_Util_ValidateStringField(&search_configuration))
                {
                    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                }
            }
        }

        /*now check if there are any invalid sort criteria*/
        if(GSA_PLUGIN_STATUS_OK == gsa_plugin_status)
        {
            loop = search_configuration.sort_criteria.num_sort_criterion;
            while(loop)
            {
                if(GSA_RESULT_SORT_FIELD_GENRE ==
                    search_configuration.sort_criteria.criteria[loop-1U].field_type)
                {
                    /*this field should not be specified as sort criterion
                    if spefified return error*/
                    DVR_PLUGIN_INFO(("Validate Search: Invalid sort criteria; Return error"));
                    gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    /*other fields are specified as sort criterion
                    they are either supported sort fields or
                    those fields are not supported search fields so return OK*/
                    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                }
                loop--;
            }
        }

        if(NULL != type_sources)
        {
            DVR_PLUGIN_Free(type_sources);
            type_sources = NULL;
        }
        *pSources = (GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP);
    }
    else if(GSA_VALIDATION_TYPE_AUTOCOMPLETE == validation_type)
    {
        /*autocomplete does not have filtes for MRDVR*/
        config_parambag.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        config_parambag.sources = GSA_SEARCH_SOURCE_DVR;
        config_parambag.data.aggr_data.pData = (void*) &auto_complete_configuration;
        config_parambag.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

        /*Get the autocmomplete configuration parameter bag*/
        stat = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &config_parambag, 1);
        DVR_PLUGIN_CHECK_ERROR((stat == GSA_API_STATUS_OK), gsa_plugin_status,
                                                      GSA_PLUGIN_STATUS_NOT_OK);

        /*Criteria to be checked : event name should be a string search field*/
        if(0 != (GSA_SEARCH_STRING_FIELD_RESULT_NAME & auto_complete_configuration.string_fields))
        {
            gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
        }

        /*now check if there are any invalid sort criteria*/
        if(GSA_PLUGIN_STATUS_OK == gsa_plugin_status)
        {
            loop = auto_complete_configuration.sort_criteria.num_sort_criterion;
            while(loop)
            {
                if(GSA_RESULT_SORT_FIELD_GENRE ==
                    auto_complete_configuration.sort_criteria.criteria[loop-1].field_type)
                {
                    /*this field should not be specified as sort criterion
                    if spefified return error*/
                    DVR_PLUGIN_INFO(("Validate Search: Invalid sort criteria; Return error"));
                    gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    /*other fields are specified as sort criterion
                    they are either supported sort fields or
                    those fields are not supported search fields so return OK*/
                    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
                }

                loop--;
            }
        }
        *pSources = GSA_SEARCH_SOURCE_DVR;
    }

    XDEBUG_EXIT_POINT;
    if(GSA_PLUGIN_STATUS_NOT_OK == gsa_plugin_status)
    {
        DVR_PLUGIN_INFO(("PCDB Validate Criteria failed"));
        if(NULL != type_sources)
        {
            DVR_PLUGIN_Free(type_sources);
            type_sources = NULL;
        }
    }
    else
    {
        DVR_PLUGIN_INFO(("PCDB Validate Criteria Success"));
    }

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}


GSA_PLUGIN_STATUS DVR_PLUGIN_StartSearch(GSA_PARAMETER_BAG                       criteria_bag,
                                          GSA_SEARCH_SOURCE                       search_source,
                                          GSA_PLUGIN_SEARCH_HANDLE*               search_handle,
                                          GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN   status_notify_cb,
                                          GSA_PLUGIN_USER_CTX                     user_ctxt)
{
    GSA_API_STATUS                      gsa_api_status;
    GSA_PLUGIN_STATUS                   gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    XSTATUS                             session_status = X_ERROR;
    XSTATUS                             pcdb_status;

    uint32_t                            criteria_count = 0;
    uint32_t                            index_l = 0;

    PCDB_GSA_USER_CTX*                  pcdb_usr_ctx = NULL;
    GSA_PARAM_TYPE_AND_SOURCE*          type_sources = NULL;
    GSA_PARAMETER_BAG_PARAMETER*        param_bags = NULL;

    PCDB_SESSION_HANDLE                 pcdb_session_handle = PCDB_INVALID_SESSION_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         config_parambag;
    GSA_SEARCH_CONFIGURATIONS           search_configuration;
    PCDB_SEARCH_PARAM*                  search_param = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_StartSearch");

    search_source = search_source;

#ifdef ENABLE_GSA_DVRPLUGIN_MEMORY_STATS
    Print_Memory(__FUNCTION__, __LINE__);
#endif
    /*allocate a memory for context variable*/
    pcdb_usr_ctx = (PCDB_GSA_USER_CTX*)DVR_PLUGIN_Malloc(sizeof(PCDB_GSA_USER_CTX));
    DVR_PLUGIN_CHECK_ERROR((NULL != pcdb_usr_ctx), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    /*save the user context and the call back fn pointer in the user context structure*/
    pcdb_usr_ctx->ePcdbSessionType = GSA_SESSION_TYPE_SEARCH;
    pcdb_usr_ctx->gsaUserCtx       = user_ctxt;
    pcdb_usr_ctx->pfnSearchCbk     = (void*)status_notify_cb;
    pcdb_usr_ctx->pAdditionalData  = NULL;

    /*get the gsa search configuration param bag*/
    config_parambag.data.aggr_data.pData = (void*)(&search_configuration);
    config_parambag.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
    config_parambag.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    config_parambag.sources = (GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP);
    gsa_api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &config_parambag, 1);
    DVR_PLUGIN_CHECK_ERROR((gsa_api_status == GSA_API_STATUS_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

    /*get the count of the other GSA criteria bags, excluding the config param bag*/
    gsa_api_status = GSA_PARAMMGR_API_GetCriteriaCount(criteria_bag,
                        (GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP), &criteria_count);
    DVR_PLUGIN_CHECK_ERROR((gsa_api_status == GSA_API_STATUS_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);
    DVR_PLUGIN_INFO(("No Of GSA param bags = %lu", criteria_count));

    if(criteria_count != 0U)
    {
        /*Get the type and source of the param bags*/
        type_sources = (GSA_PARAM_TYPE_AND_SOURCE*) DVR_PLUGIN_Malloc((criteria_count * sizeof(GSA_PARAM_TYPE_AND_SOURCE)));
        DVR_PLUGIN_CHECK_ERROR((type_sources != NULL), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

        gsa_api_status = GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet(criteria_bag,
                            (GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP),type_sources, &criteria_count);
        DVR_PLUGIN_CHECK_ERROR((gsa_api_status == GSA_API_STATUS_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

        if(criteria_count != 0U)
        {
            /*Get those param bags*/
            param_bags = (GSA_PARAMETER_BAG_PARAMETER*) DVR_PLUGIN_Malloc(criteria_count * sizeof(GSA_PARAMETER_BAG_PARAMETER));
            DVR_PLUGIN_CHECK_ERROR((NULL != param_bags), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);
            DVR_PLUGIN_INFO(("sizeof paramBag is %u", sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            for(index_l = 0U; index_l < criteria_count; index_l++)
            {
                switch(type_sources[index_l].type)
                {
                    case GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST:
                        /*get the gsa DVR booking info param bag*/
                        param_bags[index_l].type = type_sources[index_l].type;
                        param_bags[index_l].sources = type_sources[index_l].source_mask;
                        param_bags[index_l].data.aggr_data.pData =
                            (void*)DVR_PLUGIN_Malloc(sizeof(GSA_DVR_BOOKING_INFO_LIST));
                        DVR_PLUGIN_CHECK_ERROR((param_bags[index_l].data.aggr_data.pData != NULL),
                                                    gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);
                        param_bags[index_l].data.aggr_data.data_len = sizeof(GSA_DVR_BOOKING_INFO_LIST);
                        param_bags[index_l].validity = GSA_PARAMETER_INVALID;
                        break;
                        case GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST:
                            /*get the gsa content identifier list param bag*/
                            param_bags[index_l].type = type_sources[index_l].type;
                            param_bags[index_l].sources = type_sources[index_l].source_mask;
                            param_bags[index_l].data.aggr_data.pData =
                                (void*)DVR_PLUGIN_Malloc(sizeof(GSA_CONTENT_IDENTIFIER_LIST));
                            DVR_PLUGIN_CHECK_ERROR((param_bags[index_l].data.aggr_data.pData != NULL),
                                                        gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);
                            param_bags[index_l].data.aggr_data.data_len = sizeof(GSA_CONTENT_IDENTIFIER_LIST);
                            param_bags[index_l].validity = GSA_PARAMETER_INVALID;
                            break;

                    case GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST:
                        /*get the gsa content classification param bag*/
                        param_bags[index_l].type = type_sources[index_l].type;
                        param_bags[index_l].sources = type_sources[index_l].source_mask;
                        param_bags[index_l].data.aggr_data.pData =
                            (void*)DVR_PLUGIN_Malloc(sizeof(GSA_CONTENT_CLASSIFICATION_TYPE_LIST));
                        DVR_PLUGIN_CHECK_ERROR((param_bags[index_l].data.aggr_data.pData != NULL),
                                                    gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);
                        param_bags[index_l].data.aggr_data.data_len = sizeof(GSA_CONTENT_CLASSIFICATION_TYPE_LIST);
                        param_bags[index_l].validity = GSA_PARAMETER_INVALID;
                        break;
                    case GSA_PARAM_TYPE_CONTENT_GROUP_ID:
                        param_bags[index_l].type = type_sources[index_l].type;
                        param_bags[index_l].sources = type_sources[index_l].source_mask;
                        param_bags[index_l].data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
                        param_bags[index_l].data.string_data.string.plain_string.string_len = 0U;
                        param_bags[index_l].data.string_data.string.plain_string.pString = NULL;
                        param_bags[index_l].validity = GSA_PARAMETER_INVALID;
                        break;
                    case GSA_PARAM_TYPE_EPG_INFO_MASK:
                        param_bags[index_l].type = type_sources[index_l].type;
                        param_bags[index_l].sources = type_sources[index_l].source_mask;
                        param_bags[index_l].data.aggr_data.pData =
                            (void*)DVR_PLUGIN_Malloc(sizeof(GSA_CONTENT_EPG_INFO));
                        DVR_PLUGIN_CHECK_ERROR((param_bags[index_l].data.aggr_data.pData != NULL),
                                                    gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);
                        param_bags[index_l].data.aggr_data.data_len = sizeof(GSA_CONTENT_EPG_INFO);
                        param_bags[index_l].validity = GSA_PARAMETER_INVALID;
                        break;
                    case GSA_PARAM_TYPE_SERVICE_TYPE_MASK:
                        param_bags[index_l].type = type_sources[index_l].type;
                        param_bags[index_l].sources = type_sources[index_l].source_mask;
                        param_bags[index_l].data.aggr_data.pData =
                            (void*)DVR_PLUGIN_Malloc(sizeof(GSA_SERVICE_FILTER_INFO));

                        DVR_PLUGIN_CHECK_ERROR((param_bags[index_l].data.aggr_data.pData != NULL),
                                                    gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);
                        param_bags[index_l].data.aggr_data.data_len = sizeof(GSA_SERVICE_FILTER_INFO);
                        param_bags[index_l].validity = GSA_PARAMETER_INVALID;
                        break;
                    default:
                        param_bags[index_l].type = type_sources[index_l].type;
                        param_bags[index_l].sources = type_sources[index_l].source_mask;
                        break;
                }
            }
            DVR_PLUGIN_Free(type_sources);
            type_sources = NULL;
            gsa_api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(
                                    criteria_bag, param_bags, criteria_count);
            DVR_PLUGIN_CHECK_ERROR((gsa_api_status == GSA_API_STATUS_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);
            DVR_PLUGIN_INFO(( "Getting %lu parameters OK", criteria_count));
        }
    }

    search_param = (PCDB_SEARCH_PARAM*)DVR_PLUGIN_Malloc(sizeof(PCDB_SEARCH_PARAM));
    DVR_PLUGIN_CHECK_ERROR((NULL != search_param), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    /*collapse will be based on SOURCE_GROUP
      GSA_PARAMMGR_API_ParameterBagGetParameter will overwrite the source mask*/
    pcdb_status = DVR_PLUGIN_Util_CreateSearchParamBags(&search_configuration,
                        param_bags, criteria_count, config_parambag.sources, search_param);

    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

    DVR_PLUGIN_INFO(("No Of pcdb params %lu", search_param->num_of_params));

#ifdef GSA_DVR_PLUGIN_PLANNER_OFFLINE_CACHE
    search_param->is_OfflineCacheEn = XTRUE;
    DVR_PLUGIN_INFO(("Enabled Offline Cache"));
#endif /* GSA_DVR_PLUGIN_PLANNER_OFFLINE_CACHE */

    /*create a pcdb Search Session*/
    session_status = PCDB_CreateSession (f_pcdb_handle,  &pcdb_session_handle);
    DVR_PLUGIN_CHECK_ERROR((X_OK == session_status), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_RESOURCE);

    /*Assigining the GSA search handle as the plugin context*/
    *search_handle = (GSA_PLUGIN_SEARCH_HANDLE)pcdb_session_handle;

    pcdb_status = PCDB_StartSearch( pcdb_session_handle, search_param, (PCDB_CLIENT_USER_DATA)pcdb_usr_ctx);
    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;

    XDEBUG_EXIT_POINT;
    pcdb_status = DVR_PLUGIN_UtilsFreeParam(search_param);
    /* Need not have a print, its already there inside above func */
    if(GSA_PLUGIN_STATUS_OK != gsa_plugin_status)
    {
        if(X_OK == session_status)
        {
            PCDB_ReleaseSession(pcdb_session_handle);
        }
        if(NULL != type_sources)
        {
            DVR_PLUGIN_Free(type_sources);
            type_sources = NULL;
        }
        DVR_PLUGIN_INFO(("PCDB PLUGIN : StartSearch Failed"));
    }

    if(NULL != param_bags)
    {
        for(index_l = 0; index_l < criteria_count; index_l++)
        {
            switch(param_bags[index_l].type)
            {
                case GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST:
                case GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST:
                case GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST:
                case GSA_PARAM_TYPE_EPG_INFO_MASK:
                case GSA_PARAM_TYPE_SERVICE_TYPE_MASK:
                    if(param_bags[index_l].data.aggr_data.pData != NULL)
                    {
                        DVR_PLUGIN_Free(param_bags[index_l].data.aggr_data.pData);
                    }
                break;

                default:
                    break;
            }
        }
        DVR_PLUGIN_Free(param_bags);
        param_bags = NULL;
    }

#ifdef ENABLE_GSA_DVRPLUGIN_MEMORY_STATS
    Print_Memory(__FUNCTION__, __LINE__);
#endif
    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS DVR_PLUGIN_StopSearch(GSA_PLUGIN_SEARCH_HANDLE            search_handle,
                                         GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                         GSA_PLUGIN_USER_CTX                 user_ctxt)
{
    GSA_PLUGIN_STATUS    gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    XSTATUS              pcdb_status = X_ERROR;
    PCDB_GSA_USER_CTX*   pcdb_usr_ctx = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_StopSearch");

    /*allocate a memory for context variable*/
    pcdb_usr_ctx = (PCDB_GSA_USER_CTX*)DVR_PLUGIN_Malloc(sizeof(PCDB_GSA_USER_CTX));
    DVR_PLUGIN_CHECK_ERROR((NULL != pcdb_usr_ctx), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    /*save the user context and the call back fn pointer in the user context structure*/
    pcdb_usr_ctx->ePcdbSessionType = GSA_SESSION_TYPE_SEARCH;
    pcdb_usr_ctx->gsaUserCtx       = user_ctxt;
    pcdb_usr_ctx->pfnSearchCbk     = (void*)stop_notify_cb;
    pcdb_usr_ctx->pAdditionalData  = NULL;

    pcdb_status = PCDB_StopSearch((PCDB_SESSION_HANDLE)search_handle,(PCDB_CLIENT_USER_DATA)pcdb_usr_ctx);

    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_INVALID_PARAM);
    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS DVR_PLUGIN_CloseSearch(GSA_PLUGIN_SEARCH_HANDLE    search_handle)
{
    XSTATUS                 pcdb_status = X_ERROR;
    GSA_PLUGIN_STATUS       gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_CloseSearch");

    pcdb_status = PCDB_CloseSearch((PCDB_SESSION_HANDLE)search_handle);
    DVR_PLUGIN_CHECK_ERROR((pcdb_status == X_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_INVALID_PARAM);

    pcdb_status = PCDB_ReleaseSession((PCDB_SESSION_HANDLE)search_handle);
    DVR_PLUGIN_CHECK_ERROR((pcdb_status == X_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_INVALID_PARAM);

    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS DVR_PLUGIN_RetrieveSearchResults(GSA_PLUGIN_SEARCH_HANDLE    search_handle,
                                                    uint32_t                    retrieval_index,
                                                    uint32_t*                   pNum_elems,
                                                    GSA_RESULT_SYSTEM_DLIST*    output_result_list)
{
    GSA_PLUGIN_STATUS       gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
    XSTATUS                 pcdb_status = X_ERROR;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_RetrieveSearchResults");

    DVR_PLUGIN_CHECK_ERROR((NULL != pNum_elems), gsa_plugin_status, GSA_PLUGIN_STATUS_INVALID_PARAM);

    pcdb_status  = DVR_PLUGIN_Util_Retrieve_Results((PCDB_SESSION_HANDLE)search_handle, retrieval_index,
                                        (XULONG*)pNum_elems, output_result_list, GSA_SESSION_TYPE_SEARCH, NULL);
    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS DVR_PLUGIN_RetrieveSearchResultsAsync(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                         GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                         GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                         GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS                   gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
    GSA_RETRIEVERESULTS_ASYNC_CTX_DATA *async_data = NULL;
    PCDB_GSA_USER_CTX                  *pcdb_user_ctx = NULL;
    XSTATUS                             pcdb_status = X_ERROR;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_RetrieveSearchResultsAsync");

    pcdb_user_ctx = (PCDB_GSA_USER_CTX*)DVR_PLUGIN_Malloc(sizeof(PCDB_GSA_USER_CTX));

    DVR_PLUGIN_CHECK_ERROR((NULL != pcdb_user_ctx), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    pcdb_user_ctx->ePcdbSessionType = GSA_SESSION_TYPE_RETRIEVE_ASYNC;
    pcdb_user_ctx->gsaUserCtx              = user_ctx;
    pcdb_user_ctx->pfnSearchCbk         = (void *)retrieval_notify_cb;

    async_data = (GSA_RETRIEVERESULTS_ASYNC_CTX_DATA*)DVR_PLUGIN_Malloc(sizeof(GSA_RETRIEVERESULTS_ASYNC_CTX_DATA));
    DVR_PLUGIN_CHECK_ERROR((NULL != async_data), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    async_data->retrieval_index = retrieval_request_param.retrieval_index;
    async_data->num_elems = retrieval_request_param.num_elems;
    pcdb_user_ctx->pAdditionalData = (void *)async_data;

    pcdb_status = PCDB_GetResultsAsync((PCDB_SESSION_HANDLE)search_handle,(PCDB_CLIENT_USER_DATA) pcdb_user_ctx);
    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_INVALID_PARAM);

    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS DVR_PLUGIN_ExpandResults(GSA_PLUGIN_SEARCH_HANDLE    search_handle,
                                            GSA_GROUP_ID                collapse_id,
                                            GSA_SEARCH_SOURCE           source,
                                            GSA_RESULT_SYSTEM_DLIST*    expanded_result_list)
{
    GSA_PLUGIN_STATUS       gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    XSTATUS                 pcdb_status = X_ERROR;
    XPROGRAM_ID             program_id = 0;
    XPROGRAM_ID*            program_ids = NULL;
    XULONG                  num_of_elements = 1;
    XULONG                  total_num_of_elements;
    XULONG                  retrivel_index = 0;
    XUCHAR*                 collapse_id_string = NULL;
    XULONG                  collapse_id_int = 0;
    PCDB_STRING_ENCODING    encoding;
    PCDB_STRING_LANGUAGE    language;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_ExpandResults");

    source = source;

    pcdb_status = DVR_PLUGIN_UtilsGetSystemString(
                    collapse_id,
                    &encoding,
                    &language,
                    PCDB_INTEGER_STRING_LEN,
                    &collapse_id_string);
    DVR_PLUGIN_CHECK_EXPRESSION(X_OK == pcdb_status);
    DVR_PLUGIN_CHECK_ERROR((XSTATUS_OK == DVR_PLUGIN_Utilsatoi(collapse_id_string,
                                        &collapse_id_int)), pcdb_status, X_ERROR);
    DVR_PLUGIN_CHECK_ERROR((0 != collapse_id_int), pcdb_status, X_ERROR);

    /*collapse id is signup handle id*/
    pcdb_status = PCDB_ExpandSearchResultsProgramIds((PCDB_SESSION_HANDLE)search_handle,
                                                   collapse_id_int,
                                                   retrivel_index,
                                                   &num_of_elements,
                                                   &total_num_of_elements,
                                                   &program_id);
    DVR_PLUGIN_CHECK_EXPRESSION(X_OK == pcdb_status);

    if((0 != total_num_of_elements ) && (0 != program_id))
    {
        num_of_elements = total_num_of_elements;
        program_ids = DVR_PLUGIN_Malloc(total_num_of_elements *sizeof(XPROGRAM_ID));
        DVR_PLUGIN_CHECK_ERROR((NULL != program_ids), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

        pcdb_status = PCDB_ExpandSearchResultsProgramIds((PCDB_SESSION_HANDLE)search_handle,
                                                       collapse_id_int,
                                                       retrivel_index,
                                                       &num_of_elements,
                                                       &total_num_of_elements,
                                                       program_ids);

        pcdb_status = DVR_PLUGIN_ResultListCreate(expanded_result_list);
        DVR_PLUGIN_CHECK_ERROR((pcdb_status == X_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

        pcdb_status = DVR_PLUGIN_Util_Get_Results(
                            (PCDB_SESSION_HANDLE)search_handle, program_ids, &num_of_elements,
                            *expanded_result_list, GSA_SESSION_TYPE_SEARCH, NULL);
        DVR_PLUGIN_CHECK_ERROR((pcdb_status == X_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

        gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
    }

    XDEBUG_EXIT_POINT;
    if(NULL != collapse_id_string)
    {
        DVR_PLUGIN_Free(collapse_id_string);
    }

    if(NULL != program_ids)
    {
        DVR_PLUGIN_Free(program_ids);
    }

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS DVR_PLUGIN_CreateAutoCompSession(
                           GSA_PLUGIN_AUTOCOMPLETE_HANDLE*     autocomplete_handle,
                           GSA_PARAMETER_BAG                   criteria_bag)
{
    GSA_PLUGIN_STATUS gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
    XSTATUS           session_status = X_OK;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_CreateAutoCompSession");

    criteria_bag = criteria_bag;

    /*create a pcdb Search Session*/
    session_status = PCDB_CreateSession (f_pcdb_handle,
                                       (PCDB_SESSION_HANDLE*)autocomplete_handle);
    DVR_PLUGIN_CHECK_ERROR((X_OK == session_status),
                            gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_RESOURCE);

    XDEBUG_EXIT_POINT;
    if(GSA_PLUGIN_STATUS_OK != gsa_plugin_status)
    {
        if(X_OK == session_status)
        {
            PCDB_ReleaseSession((PCDB_SESSION_HANDLE)(*autocomplete_handle));
        }
    }

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS DVR_PLUGIN_StartAutoCompSearch(
                GSA_PLUGIN_AUTOCOMPLETE_HANDLE                  autocomplete_handle,
                GSA_STRING_DATA*                                autocomplete_string,
                uint32_t                                        num_results_req,
                GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN    autocomplete_notify_result_cb,
                const GSA_PLUGIN_USER_CTX                       user_ctxt)
{
    GSA_PLUGIN_STATUS                   gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
    GSA_API_STATUS                      gsa_api_status = GSA_API_STATUS_OK;
    GSA_PARAMETER_BAG                   criteria_bag;
    XSTATUS                             pcdb_status = X_OK;
    uint32_t                            criteria_count = 0;
    uint32_t                            index_l = 0;
    PCDB_GSA_USER_CTX*                  pcdb_usr_ctx = NULL;
    GSA_PARAMETER_BAG_PARAMETER         auto_complete_param_bag;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     auto_complete_configuration;
    PCDB_SEARCH_PARAM*                  search_param = NULL;
    GSA_AUTOCOMPLETE_CTX_DATA*          auto_comp_ctx_data = NULL;
    GSA_PARAMETER_BAG_PARAMETER*        param_bags = NULL;
    GSA_PARAM_TYPE_AND_SOURCE*          type_sources = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_StartAutoCompSearch");

    num_results_req = num_results_req;

#ifdef ENABLE_GSA_DVRPLUGIN_MEMORY_STATS
    Print_Memory(__FUNCTION__, __LINE__);
#endif
    gsa_api_status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_gsa_dvr_plugin_handle,
                           autocomplete_handle, GSA_OPERATION_TYPE_AUTOCOMPLETE, &criteria_bag);
    DVR_PLUGIN_CHECK_ERROR((GSA_API_STATUS_OK == gsa_api_status), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

    pcdb_status = PCDB_CloseSearch(autocomplete_handle); /* to clear any previous session*/
    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_INVALID_PARAM);

    /*allocate a memory for context variable*/
    pcdb_usr_ctx = (PCDB_GSA_USER_CTX*)DVR_PLUGIN_Malloc(sizeof(PCDB_GSA_USER_CTX));
    DVR_PLUGIN_CHECK_ERROR((NULL != pcdb_usr_ctx), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    auto_complete_param_bag.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    auto_complete_param_bag.sources = GSA_SEARCH_SOURCE_DVR;

    auto_complete_param_bag.data.aggr_data.pData = (void*) (&auto_complete_configuration);
    gsa_api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &auto_complete_param_bag, 1);
    DVR_PLUGIN_CHECK_ERROR((gsa_api_status == GSA_API_STATUS_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

    /*save the user context and the call back fn pointer in the user context structure*/
    pcdb_usr_ctx->ePcdbSessionType = GSA_SESSION_TYPE_AUTOCOMP;
    pcdb_usr_ctx->gsaUserCtx       = user_ctxt;
    pcdb_usr_ctx->pfnSearchCbk     = (void*)autocomplete_notify_result_cb;

    /* save data for forming the result to the addtional data memory in context structure*/
    auto_comp_ctx_data = (GSA_AUTOCOMPLETE_CTX_DATA*)DVR_PLUGIN_Malloc(sizeof(GSA_AUTOCOMPLETE_CTX_DATA));
    DVR_PLUGIN_CHECK_ERROR((NULL != auto_comp_ctx_data), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    search_param = (PCDB_SEARCH_PARAM*)DVR_PLUGIN_Malloc(sizeof(PCDB_SEARCH_PARAM));
    DVR_PLUGIN_CHECK_ERROR((NULL != search_param), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    /*get the count of the other GSA criteria bags, excluding the config param bag*/
    gsa_api_status = GSA_PARAMMGR_API_GetCriteriaCount(criteria_bag,
                                GSA_SEARCH_SOURCE_DVR, &criteria_count);
    DVR_PLUGIN_CHECK_ERROR((gsa_api_status == GSA_API_STATUS_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);
    DVR_PLUGIN_INFO(("No Of GSA param bags = %lu", criteria_count));
    if (criteria_count != 0U)
    {
        /*Get the type and source of the param bags*/
        type_sources = (GSA_PARAM_TYPE_AND_SOURCE*) DVR_PLUGIN_Malloc((criteria_count * sizeof(GSA_PARAM_TYPE_AND_SOURCE)));
        DVR_PLUGIN_CHECK_ERROR((type_sources != NULL), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

        gsa_api_status = GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet(criteria_bag,
                            (GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP),type_sources, &criteria_count);
        DVR_PLUGIN_CHECK_ERROR((gsa_api_status == GSA_API_STATUS_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

        if (criteria_count != 0U)
        {
            /* Get the GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST param bag info */
            param_bags = (GSA_PARAMETER_BAG_PARAMETER*) DVR_PLUGIN_Malloc(criteria_count * sizeof(GSA_PARAMETER_BAG_PARAMETER));
            DVR_PLUGIN_CHECK_ERROR((NULL != param_bags), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);
            DVR_PLUGIN_INFO(("sizeof paramBag is %u", sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            for (index_l = 0U; index_l < criteria_count; index_l++)
            {
                if (GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST == type_sources[index_l].type)
                {
                    param_bags[index_l].type = type_sources[index_l].type;
                    param_bags[index_l].sources = type_sources[index_l].source_mask;
                    param_bags[index_l].data.aggr_data.pData =
                        (void*)DVR_PLUGIN_Malloc(sizeof(GSA_DVR_BOOKING_INFO_LIST));
                    DVR_PLUGIN_CHECK_ERROR((param_bags[index_l].data.aggr_data.pData != NULL),
                                                gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);
                                        param_bags[index_l].data.aggr_data.data_len = sizeof(GSA_DVR_BOOKING_INFO_LIST);
                    param_bags[index_l].validity = GSA_PARAMETER_INVALID;

                    DVR_PLUGIN_INFO(("GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST is passed"));
                }
                else if (GSA_PARAM_TYPE_PARENTAL_RATING_MAX == type_sources[index_l].type)
                {
                    param_bags[index_l].type = type_sources[index_l].type;
                    param_bags[index_l].sources = type_sources[index_l].source_mask;
                }
                else if (GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST == type_sources[index_l].type)
                {
                    /*get the gsa content classification param bag*/
                    param_bags[index_l].type = type_sources[index_l].type;
                    param_bags[index_l].sources = type_sources[index_l].source_mask;
                    param_bags[index_l].data.aggr_data.pData =
                        (void*)DVR_PLUGIN_Malloc(sizeof(GSA_CONTENT_CLASSIFICATION_TYPE_LIST));
                    DVR_PLUGIN_CHECK_ERROR((param_bags[index_l].data.aggr_data.pData != NULL),
                                                gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);
                    param_bags[index_l].data.aggr_data.data_len = sizeof(GSA_CONTENT_CLASSIFICATION_TYPE_LIST);
                    param_bags[index_l].validity = GSA_PARAMETER_INVALID;
                    DVR_PLUGIN_INFO(("GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST is passed"));
                }
            }
            DVR_PLUGIN_Free(type_sources);
            type_sources = NULL;
            gsa_api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(
                                    criteria_bag, param_bags, criteria_count);
            DVR_PLUGIN_CHECK_ERROR((gsa_api_status == GSA_API_STATUS_OK), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);
            DVR_PLUGIN_INFO(( "Getting %lu parameters OK", criteria_count));
        }
    }

    pcdb_status = DVR_PLUGIN_Util_CreateAutoCompParambag(
                                    &auto_complete_configuration,
                                    param_bags,
                                    criteria_count,
                                    autocomplete_string,
                                    search_param);
    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

    auto_comp_ctx_data->numOfResults         = auto_complete_configuration.max_results;
    auto_comp_ctx_data->rsltEncoding         = search_param->resultEncoding;
    auto_comp_ctx_data->rsltLanguage         = search_param->resultLang;
    auto_comp_ctx_data->searchText           = (XUCHAR*)DVR_PLUGIN_Malloc(
                        search_param->pParam_bag->data.string_data.string.plain_string.string_len+1);
    DVR_PLUGIN_CHECK_ERROR((NULL != auto_comp_ctx_data->searchText), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    memcpy(auto_comp_ctx_data->searchText,
        search_param->pParam_bag->data.string_data.string.plain_string.pString,
        search_param->pParam_bag->data.string_data.string.plain_string.string_len);

    pcdb_usr_ctx->pAdditionalData  = (void*)auto_comp_ctx_data;

    pcdb_status = PCDB_StartSearch(autocomplete_handle, search_param, (PCDB_CLIENT_USER_DATA)pcdb_usr_ctx);
    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_NOT_OK);

    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;

    XDEBUG_EXIT_POINT;
    pcdb_status = DVR_PLUGIN_UtilsFreeParam(search_param);

    /* Free the memory allocated for param_bags and DVR booking info */
    if (NULL != param_bags)
    {
        for (index_l = 0; index_l < criteria_count; index_l++)
        {
            if ((GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST == param_bags[index_l].type) &&
                (NULL != param_bags[index_l].data.aggr_data.pData))
            {
                DVR_PLUGIN_Free(param_bags[index_l].data.aggr_data.pData);
            }
            else if ((GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST == param_bags[index_l].type) &&
                (NULL != param_bags[index_l].data.aggr_data.pData))
            {
                DVR_PLUGIN_Free(param_bags[index_l].data.aggr_data.pData);
            }
        }
        DVR_PLUGIN_Free(param_bags);
        param_bags = NULL;
    }

#ifdef ENABLE_GSA_DVRPLUGIN_MEMORY_STATS
    Print_Memory(__FUNCTION__, __LINE__);
#endif

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS DVR_PLUGIN_StopAutoCompSearch(GSA_PLUGIN_AUTOCOMPLETE_HANDLE           autocomplete_handle,
                                              GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN   ac_stop_notify_cb,
                                              GSA_PLUGIN_USER_CTX                         user_ctx)
{
    GSA_PLUGIN_STATUS       gsa_plugin_status = GSA_PLUGIN_STATUS_OK;
    XSTATUS                 pcdb_status = X_OK;
    PCDB_GSA_USER_CTX*      pcdb_usr_ctx = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_StopAutoCompSearch");

    /*allocate a memory for context variable*/
    pcdb_usr_ctx = (PCDB_GSA_USER_CTX*)DVR_PLUGIN_Malloc(sizeof(PCDB_GSA_USER_CTX));
    DVR_PLUGIN_CHECK_ERROR((NULL != pcdb_usr_ctx), gsa_plugin_status, GSA_PLUGIN_STATUS_OUT_OF_MEMORY);

    /*save the user context and the call back fn pointer in the user context structure*/
    pcdb_usr_ctx->ePcdbSessionType = GSA_SESSION_TYPE_AUTOCOMP;
    pcdb_usr_ctx->gsaUserCtx       = user_ctx;
    pcdb_usr_ctx->pfnSearchCbk     = (void*)ac_stop_notify_cb;
    pcdb_usr_ctx->pAdditionalData  = NULL;

    pcdb_status = PCDB_StopSearch(autocomplete_handle,(PCDB_CLIENT_USER_DATA)pcdb_usr_ctx);

    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_INVALID_PARAM);
    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

GSA_PLUGIN_STATUS DVR_PLUGIN_DestroyAutoCompSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE  autocomplete_handle)
{

    XSTATUS               pcdb_status;
    GSA_PLUGIN_STATUS     gsa_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_DestroyAutoCompSession");

    pcdb_status = PCDB_CloseSearch(autocomplete_handle);
    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_INVALID_PARAM);

    pcdb_status = PCDB_ReleaseSession(autocomplete_handle);
    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), gsa_plugin_status, GSA_PLUGIN_STATUS_INVALID_PARAM);


    gsa_plugin_status = GSA_PLUGIN_STATUS_OK;

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(gsa_plugin_status);
    return gsa_plugin_status;
}

/*----------------------------------------------------------------------------/
 * Call back functions for PCDB
/----------------------------------------------------------------------------*/

PRVFUNC XSTATUS DVR_PLUGIN_SearchStatusNotify (PCDB_SESSION_HANDLE session_handle,
                                PCDB_SEARCH_STATUS  search_status,
                                XULONG              num_results,
                                PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS                     pcdb_status = X_ERROR;
    PCDB_GSA_USER_CTX*          user_ctx = (PCDB_GSA_USER_CTX*)user_data;
    GSA_AUTOCOMPLETE_CTX_DATA*  auto_comp_ctx_data = NULL;
    GSA_PLUGIN_SEARCH_RESPONSE gsa_plugin_response = {GSA_PLUGIN_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};
    GSA_RESULT_SYSTEM_DLIST     result_list = NULL;
    XULONG                      num_of_results = 0;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_SearchStatusNotify");

    DVR_PLUGIN_CHECK_ERROR((NULL != user_ctx), pcdb_status, X_ERROR);

    pcdb_status = DVR_PLUGIN_Prv_ConvertToGsaStat(search_status, &gsa_plugin_response.search_status);
    DVR_PLUGIN_CHECK_EXPRESSION(X_OK == pcdb_status);

    switch(search_status)
    {
        case PCDB_SEARCH_STATUS_INITIATED:
        case PCDB_SEARCH_STATUS_PARTIAL:
            if(GSA_SESSION_TYPE_SEARCH == user_ctx->ePcdbSessionType)
            {
                DVR_PLUGIN_INFO(("Before sending SEARCH status notification"));
                ((GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN)(user_ctx->pfnSearchCbk))(
                                            (GSA_PLUGIN_SEARCH_HANDLE)session_handle,
                                            &gsa_plugin_response,
                                            num_results,
                                            user_ctx->gsaUserCtx);
                DVR_PLUGIN_INFO(("After sending SEARCH status notification"));
            }
            break;

        case PCDB_SEARCH_STATUS_FAILED:
        case PCDB_SEARCH_STATUS_COMPLETED:
            if(GSA_SESSION_TYPE_SEARCH == user_ctx->ePcdbSessionType)
            {
                DVR_PLUGIN_INFO(("Before sending SEARCH status notification"));
                ((GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN)(user_ctx->pfnSearchCbk))(
                                            (GSA_PLUGIN_SEARCH_HANDLE)session_handle,
                                            &gsa_plugin_response,
                                            num_results,
                                            user_ctx->gsaUserCtx);
                DVR_PLUGIN_INFO(("After sending SEARCH status notification"));
            }
            else if(GSA_SESSION_TYPE_AUTOCOMP == user_ctx->ePcdbSessionType)
            {
                if(PCDB_SEARCH_STATUS_COMPLETED == search_status)
                {
                    num_of_results  = ((GSA_AUTOCOMPLETE_CTX_DATA*)(user_ctx->pAdditionalData))->numOfResults;
                    /*call retrieve results*/
                    pcdb_status = DVR_PLUGIN_Util_Retrieve_Results(
                                                    session_handle,
                                                    0U,
                                                    &num_of_results,
                                                    &result_list,
                                                    GSA_SESSION_TYPE_AUTOCOMP,
                                                    user_ctx->pAdditionalData);
                    if(X_OK != pcdb_status)
                    {
                        DVR_PLUGIN_INFO(("retrieve results returned error"));
                        num_of_results = 0U;
                    }
                }
                DVR_PLUGIN_INFO(("Before sending AUTO COMP status notification"));
                ((GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN)(user_ctx->pfnSearchCbk))(
                                      (GSA_PLUGIN_AUTOCOMPLETE_HANDLE)session_handle, gsa_plugin_response.search_status,
                                      result_list, num_of_results , NULL, 0U, user_ctx->gsaUserCtx);
                DVR_PLUGIN_INFO(("After sending AUTO COMP status notification"));
            }
            break;

        case PCDB_SEARCH_STATUS_CLOSED:
            DVR_PLUGIN_INFO(("GSA_Start_ClBk: Closed"));
            /*free the context memory*/
            if((GSA_SESSION_TYPE_AUTOCOMP == user_ctx->ePcdbSessionType) &&
                (NULL != user_ctx->pAdditionalData))
            {
                auto_comp_ctx_data = (GSA_AUTOCOMPLETE_CTX_DATA*)(user_ctx->pAdditionalData);
                if(NULL != auto_comp_ctx_data->searchText)
                {
                    DVR_PLUGIN_Free(auto_comp_ctx_data->searchText);
                    auto_comp_ctx_data->searchText = NULL;
                }
                DVR_PLUGIN_Free(user_ctx->pAdditionalData);
                user_ctx->pAdditionalData = NULL;
            }
            DVR_PLUGIN_Free(user_ctx);
            user_ctx = NULL;
            break;

        default:
            break;
    }

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}

PRVFUNC XSTATUS DVR_PLUGIN_StopSearchNotify (PCDB_SESSION_HANDLE   session_handle,
                                      PCDB_SEARCH_STATUS    search_status,
                                      PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS                   pcdb_status = X_ERROR;
    PCDB_GSA_USER_CTX*        user_ctx = (PCDB_GSA_USER_CTX*)user_data;
    GSA_PLUGIN_SEARCH_STATUS  gsa_plugin_status = GSA_PLUGIN_SEARCH_STATUS_UNDEF;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_StopSearchNotify");
    DVR_PLUGIN_CHECK_ERROR((NULL != user_ctx),pcdb_status, X_ERROR);

    if((PCDB_SEARCH_STATUS_CLOSED == search_status) ||
       (PCDB_SEARCH_STATUS_INTERRUPTED == search_status))
    {
        /*we expect only these two status to be called back
        Both cases we will give interrupted call back*/
        gsa_plugin_status = GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED;
    }
    else
    {
        DVR_PLUGIN_INFO(("GSA_Stop_ClBk: (ERR) UnExpected Stat (%u)" ,search_status));
    }

    if(GSA_SESSION_TYPE_SEARCH == user_ctx->ePcdbSessionType)
    {
        if(GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED == gsa_plugin_status)
        {
            DVR_PLUGIN_INFO(("Sending SEARCH STOP notification"));
            ((GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN)(user_ctx->pfnSearchCbk))(
                                        (GSA_PLUGIN_SEARCH_HANDLE)session_handle,
                                        gsa_plugin_status,
                                        user_ctx->gsaUserCtx);
            DVR_PLUGIN_INFO(("Sent SEARCH STOP notification"));
        }
        DVR_PLUGIN_Free(user_ctx);
    }
    else if(GSA_SESSION_TYPE_AUTOCOMP == user_ctx->ePcdbSessionType)
    {
        if(GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED == gsa_plugin_status)
        {
            DVR_PLUGIN_INFO(("Sending AUTO COMP STOP notification"));
            ((GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN)(user_ctx->pfnSearchCbk))(
                                        (GSA_PLUGIN_AUTOCOMPLETE_HANDLE)session_handle,
                                        gsa_plugin_status,
                                        user_ctx->gsaUserCtx);
            DVR_PLUGIN_INFO(("Sent AUTO COMP STOP notification"));
        }
        DVR_PLUGIN_Free(user_ctx);
    }

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}

PRVFUNC XSTATUS DVR_PLUGIN_RetrieveAsyncNotify(PCDB_SESSION_HANDLE session_handle,
                                               PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS                             pcdb_status = X_ERROR;
    GSA_PLUGIN_RETRIEVAL_RESULT_PARAM   retrieval_result_param;
    GSA_RETRIEVERESULTS_ASYNC_CTX_DATA *async_data = NULL;
    GSA_RESULT_SYSTEM_DLIST             output_result_list = NULL;
    GSA_PLUGIN_RETRIEVAL_STATUS         ret_stat = GSA_PLUGIN_RETRIEVAL_STATUS_UNDEF;
    PCDB_GSA_USER_CTX*                  user_ctx = (PCDB_GSA_USER_CTX*)user_data;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_RetrieveAsyncNotify");

    async_data = (GSA_RETRIEVERESULTS_ASYNC_CTX_DATA *)(user_ctx->pAdditionalData);

    ret_stat  = DVR_PLUGIN_Util_Retrieve_Results((PCDB_SESSION_HANDLE)session_handle,
                                                async_data->retrieval_index,
                                                &(async_data->num_elems),
                                                &output_result_list,
                                                GSA_SESSION_TYPE_SEARCH, NULL);
    DVR_PLUGIN_CHECK_ERROR((X_OK == ret_stat), pcdb_status, X_ERROR);

    ret_stat = GSA_PLUGIN_RETRIEVAL_STATUS_COMPLETED;

    retrieval_result_param.num_elems = async_data->num_elems;
    retrieval_result_param.output_result_list = output_result_list;

    retrieval_result_param.retrieval_status = ret_stat;

    DVR_PLUGIN_INFO(("Sending Asynchronous Retrieval Completed Notification"));
    ((GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN)(user_ctx->pfnSearchCbk))(
                              (GSA_PLUGIN_SEARCH_HANDLE)session_handle,
                              retrieval_result_param,
                              user_ctx->gsaUserCtx);
    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}

/*lint +e717 */
/*lint +e801 */
/*lint +e611 */

