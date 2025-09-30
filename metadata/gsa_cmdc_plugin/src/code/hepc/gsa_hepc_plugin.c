/*****************************************************************************
*  Copyright (c) 2014  : CISCO Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA HEPC Plugin
*  Task/Module Name    : Plugin Interfaces implementation
*  File Name           :
*  Author              : Karuppaiya.K
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
/* ANSI includes */
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemconfig.h"
#include "diag_log.h"

/* API includes */
#include "gsa.h"
#include "gsa_plugin.h"


/* Internal Includes */
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_mem.h"
#include "gsa_hepc_plugin_handler.h"
#include "gsa_cmdc_plugin.h"
#include "gsa_hepc_plugin.h"
#include "gsa_cmdc_plugin_cfg.h"

/* hepc module related includes */
#include "cmdc_hep_api_common.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_property.h"

/* Internal Includes hepc related */
#include "gsa_hepc_plugin_private.h"
#include "gsa_hepc_plugin_handler.h"


/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

static CMDC_HEP_API_ClientHandle_t f_hepc_client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
static GSA_PLUGIN_HANDLE f_gsa_hepc_plugin_handle = GSA_PLUGIN_HANDLE_ILLEGAL;

static GSA_PLUGIN_STATUS GSA_HEPC_Plugin_AllocMemForAggregateParams(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag);

extern DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;
extern SYSTEMUTIL_CTX_Context g_gsa_cmdc_plugin_context;

/* GSA HEPC Plugin Interfaces*/

/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_GetClienthandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
CMDC_HEP_API_ClientHandle_t GSA_HEPC_Plugin_GetClienthandle(void)
{
    return(f_hepc_client_handle);
}


/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_Register
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void GSA_HEPC_Plugin_Register(void)
{
    GSA_API_STATUS gsa_reg_status = GSA_API_STATUS_FAILED;
    GSA_PLUGIN_CLASS gsa_hepc_plugin_class;
    bool is_init_success = true;


    GCPL_DBG_ENTER("GSA_HEPC_Plugin_Register");

    if( CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Init() )
    {
        GCPL_DBG_ERROR(("CMDC_HEP_API_Init() failed"));
    }
    else if( CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_RegisterClient(GSA_HEPC_PLUGIN_STRING, &f_hepc_client_handle) )
    {
        GCPL_DBG_ERROR(("CMDC_HEP_API_RegisterClient() failed"));
        is_init_success = false;
    }
    else
    {

        memset((void *)&gsa_hepc_plugin_class, 0x0, sizeof(GSA_PLUGIN_CLASS));

    /* 
    * As of now, the implementation is targetted only for HEP, in future we get requirement to support multiple source
    * then the values for sources_supported needs to be load from config file values as it was done for GSA-CMDC-Plugin.
    */
        gsa_hepc_plugin_class.plugin_capability.sources_supported           = GSA_SEARCH_SOURCE_PURCHASE_HISTORY;
        gsa_hepc_plugin_class.plugin_capability.source_ordering_capability  = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
        gsa_hepc_plugin_class.plugin_capability.source_flags                = GSA_PLUGIN_SOURCE_FLAGS_REMOTE_SERVER;
        gsa_hepc_plugin_class.xCriteria_validationInterface                 = GSA_HEPC_Plugin_ValidateCriteria;

        /* Auto-complete interfaces */
        gsa_hepc_plugin_class.xCreateAutoCompleteSession                    = NULL;
        gsa_hepc_plugin_class.xAutoCompleteStartInterface                   = NULL;
        gsa_hepc_plugin_class.xAutoCompleteStopInterface                    = NULL;
        gsa_hepc_plugin_class.xDestroyAutoCompleteSession                   = NULL;

        /* Search interfaces */
        gsa_hepc_plugin_class.xSearchStartInterface                         = GSA_HEPC_Plugin_Start_SearchSession;
        gsa_hepc_plugin_class.xStopSearchInterface                          = GSA_HEPC_Plugin_Stop_SearchSession;
        gsa_hepc_plugin_class.xRetrieveResultsInterface                     = GSA_HEPC_Plugin_RetrieveSearchResults;
        gsa_hepc_plugin_class.xRetrieveResultsAsyncInterface                = GSA_HEPC_Plugin_RetrieveSearchResultsAsync;
        gsa_hepc_plugin_class.xCloseSearchInterface                         = GSA_HEPC_Plugin_Close_SearchSession;
        gsa_hepc_plugin_class.xExpandResultsInterface                       = NULL;

        gsa_hepc_plugin_class.xStartParameterQuery                          = NULL;
        gsa_hepc_plugin_class.xRetreiveParamValue                           = NULL;
        gsa_hepc_plugin_class.xCloseParamQuery                              = NULL;

        gsa_reg_status = GSA_PLUGINMGR_API_Register(&gsa_hepc_plugin_class,
                                                    &f_gsa_hepc_plugin_handle);

        if(GSA_API_STATUS_OK != gsa_reg_status)
        {
            is_init_success = false;
        }
    }

    if(false == is_init_success)
    {
        (void)CMDC_HEP_API_UnRegisterClient(f_hepc_client_handle);
        f_hepc_client_handle = (CMDC_HEP_API_ClientHandle_t) CMDC_HEP_API_INVALID_HANDLE;

        (void)CMDC_HEP_API_Terminate();
    }

    GCPL_DBG_INFO(("gsa_hepc_reg_status = 0x%X", gsa_reg_status));

    GCPL_DBG_EXIT(0);
}


/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_UnRegister
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void GSA_HEPC_Plugin_UnRegister(void)
{
    SYSTEM_STATUS term_status;
    GSA_API_STATUS gsa_unreg_status = GSA_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_UnRegister");

    gsa_unreg_status = GSA_PLUGINMGR_API_Deregister(f_gsa_hepc_plugin_handle);
    f_gsa_hepc_plugin_handle = GSA_PLUGIN_HANDLE_ILLEGAL;

    term_status = CMDC_HEP_API_UnRegisterClient(f_hepc_client_handle);
    f_hepc_client_handle = (CMDC_HEP_API_ClientHandle_t) CMDC_HEP_API_INVALID_HANDLE;

    term_status = CMDC_HEP_API_Terminate();
    /* MISRA */
    term_status = term_status;
    gsa_unreg_status = gsa_unreg_status;

    GCPL_DBG_INFO(("gsa_unreg_status = 0x%X, term_status = 0x%X", gsa_unreg_status,
                                                                  term_status));

    GCPL_DBG_EXIT(0);
}


/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_ValidateCriteria
*
******************************************************************************/
/*!
*  \brief           This function will validate operation criteria provided in
*                   GSA param bag, update operation plugin sources and return
*                   validation status. This interface is synchronous and caller
*                   will be blocked till validation is complete or timeout.
*
*  \param[in]       criteria_bag - Handle of GSA Param bag.
*  \param[in/out]   psources - Sources on which operation is expected.
*  \param[in]       validation_type - Operation type for validation.
*
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ValidateCriteria(GSA_PARAMETER_BAG criteria_bag,
                                                   GSA_SEARCH_SOURCE *psources,
                                                   GSA_VALIDATION_TYPE validation_type)
{
/* shall be implemented in future if realy required. so simply returning OK */
    return GSA_PLUGIN_STATUS_OK;
}


GSA_PLUGIN_STATUS GSA_HEPC_Plugin_Get_Session_Criteria(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria)
{
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_SEARCH_SOURCE param_list[GSA_PARAM_TYPE_LAST_VALUE] = {0};
    GSA_PARAMETER_BAG_PARAMETER *param_bag_ptr = NULL;
    uint32_t param_count = 0;
    uint32_t num_criteria_found = 0;
    uint32_t my_index;
    uint32_t my_index2;
    GSA_PARAM_TYPE_AND_SOURCE *paramTypeSource = NULL;
    GSA_API_STATUS api_status;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_Get_Session_Criteria");
    GCPL_DBG_INFO((" with operation_criteria 0X%X, sources_supported 0X%X",operation_criteria,GSA_SEARCH_SOURCE_PURCHASE_HISTORY));
    if (operation_criteria != NULL)
    {
        GCPL_DBG_INFO(("operation_criteria->criteria_handle 0X%X",operation_criteria->criteria_handle));

        GSA_PARAMMGR_API_GetCriteriaCount(operation_criteria->criteria_handle,GSA_SEARCH_SOURCE_PURCHASE_HISTORY, &param_count);

        param_bag_ptr = (GSA_PARAMETER_BAG_PARAMETER *)GSA_CMDC_Plugin_Malloc((param_count+1)*sizeof(GSA_PARAMETER_BAG_PARAMETER));

        GCPL_DBG_INFO((" param_count %d param_bag_ptr %d", param_count, param_bag_ptr));

        if(NULL != param_bag_ptr)
        {
            memset(param_bag_ptr, 0x0, (param_count + 1) * sizeof(GSA_PARAMETER_BAG_PARAMETER));

            if(0 != param_count)
            {
                paramTypeSource = (GSA_PARAM_TYPE_AND_SOURCE *)GSA_CMDC_Plugin_Malloc(param_count*sizeof(GSA_PARAM_TYPE_AND_SOURCE));

                if(NULL != paramTypeSource)
                {
                    num_criteria_found = param_count;

                    api_status = GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet(operation_criteria->criteria_handle,GSA_SEARCH_SOURCE_PURCHASE_HISTORY,
                                                                         paramTypeSource, &num_criteria_found);

                    if((api_status == GSA_API_STATUS_OK) && (num_criteria_found != 0))
                    {
                        for (my_index2 = 0;my_index2 < num_criteria_found;my_index2++)
                        {
                            if (paramTypeSource[my_index2].type < GSA_PARAM_TYPE_LAST_VALUE)
                            {
                                param_list[paramTypeSource[my_index2].type] |= paramTypeSource[my_index2].source_mask;
                            }
                        }
                    }

                    /* Now we can pre-populate the parameters and call GSA_PARAMMGR_API_ParameterBagGetParameter() */
                    memset(param_bag_ptr, 0x0, (param_count + 1) * sizeof(GSA_PARAMETER_BAG_PARAMETER));

                    num_criteria_found = 0;
                    operation_criteria->num_criteria = 0U;
                    operation_criteria->criteria_param_bag = NULL;
                    for (my_index = 0 ;my_index < (uint32_t)GSA_PARAM_TYPE_LAST_VALUE;my_index++)
                    {
                        if (param_list[my_index] != 0U)
                        {
                            param_bag_ptr[num_criteria_found].type = (GSA_PARAM_TYPE)my_index;
                            param_bag_ptr[num_criteria_found].sources = param_list[my_index];

                            if((my_index > (uint32_t)GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                               (my_index < (uint32_t)GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))
                            {
                                GSA_HEPC_Plugin_AllocMemForAggregateParams(&param_bag_ptr[num_criteria_found]);
                            }
                            num_criteria_found++;
                        }

                        if (num_criteria_found >= param_count)
                        {
                            break;
                        }
                    }

                    GCPL_DBG_INFO(("  num_criteria_found %d ", num_criteria_found));

                    api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(operation_criteria->criteria_handle, param_bag_ptr, num_criteria_found);

                    if(api_status == GSA_API_STATUS_OK)
                    {
                        operation_criteria->num_criteria = num_criteria_found;
                        operation_criteria->criteria_param_bag = param_bag_ptr;
                        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
                    }
                    else
                    {
                        num_criteria_found = 0;
                        /* If api_status is not equal to GSA_API_STATUS_OK ,free param_bag_ptr */
                        GSA_CMDC_Plugin_Free(param_bag_ptr);
                        operation_criteria->num_criteria = 0U;
                        operation_criteria->criteria_param_bag = NULL;
                    }

                    GSA_CMDC_Plugin_Free(paramTypeSource);
                }
            }
            else
            {
                /* MSCQ1274402 : The parameter param_count will be equal to zero even if only Autocomplete configuration /
                                 Search configuration is set in the param bag, and hence should be treated as a valid case */
                hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
            }

            if (hepc_plugin_status == GSA_PLUGIN_STATUS_OK)
            {
                if((operation_criteria->operation_type == GSA_CMDC_PLUGIN_SEARCH_OPERATION) ||
                    (operation_criteria->operation_type == GSA_CMDC_PLUGIN_QUERY_OPERATION))
                {
                    operation_criteria->operation_config = (GSA_SEARCH_CONFIGURATIONS *)GSA_CMDC_Plugin_Malloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
                    param_bag_ptr[param_count].type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
                    param_bag_ptr[param_count].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
                }
                else if(operation_criteria->operation_type == GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION)
                {
                    operation_criteria->operation_config = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)GSA_CMDC_Plugin_Malloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
                    param_bag_ptr[param_count].type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
                    param_bag_ptr[param_count].data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
                }
                else
                {
                    operation_criteria->operation_config = NULL;
                    hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                }

                if(NULL != operation_criteria->operation_config)
                {
                    param_bag_ptr[param_count].data.aggr_data.pData = (void *)operation_criteria->operation_config;
                    param_bag_ptr[param_count].sources = GSA_SEARCH_SOURCE_PURCHASE_HISTORY;

                    api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(operation_criteria->criteria_handle,
                                                                           &param_bag_ptr[param_count],
                                                                           1U);

                    if(GSA_API_STATUS_OK == api_status)
                    {
                        operation_criteria->num_criteria = num_criteria_found;
                        operation_criteria->criteria_param_bag = param_bag_ptr;
                        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
                    }
                    else
                    {
                        hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                        /* Free operation_config in case of api_status not equal to GSA_API_STATUS_OK */
                        GSA_CMDC_Plugin_Free(operation_criteria->operation_config);
                        operation_criteria->operation_config =  NULL;
                    }
                }
            }
        }
    }

    GCPL_DBG_EXIT(hepc_plugin_status);
    return(hepc_plugin_status);
}

static GSA_PLUGIN_STATUS GSA_HEPC_Plugin_AllocMemForAggregateParams(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag)
{
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    void *p_data = NULL;
    uint32_t data_len = 0;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_AllocMemForAggregateParams");

    if(NULL != aggr_param_bag)
    {
        switch(aggr_param_bag->type)
        {
            case GSA_PARAM_TYPE_PURCHASE_HISTORY_DEVICE_ADDRESS:
            {
                p_data = GSA_CMDC_Plugin_Malloc(sizeof(GSA_DEVICE_ADDR));
                data_len = sizeof(GSA_DEVICE_ADDR);
            }
            break;

            default:
            {
                GCPL_DBG_ERROR(("Invalid parameter passed"));
            }
            break;
        }

        if(NULL != p_data)
        {
            aggr_param_bag->data.aggr_data.pData = p_data;
            aggr_param_bag->data.aggr_data.data_len = data_len;
            hepc_plugin_status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
    }
    else
    {
        GCPL_DBG_ERROR(("aggr_param_bag is NULL"));
    }

    GCPL_DBG_EXIT(hepc_plugin_status);
    return(hepc_plugin_status);
}

/*******************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_Start_SearchSession
*
*******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
*******************************************************************************/
GSA_PLUGIN_STATUS GSA_HEPC_Plugin_Start_SearchSession(GSA_PARAMETER_BAG criteria_bag,
                                                      GSA_SEARCH_SOURCE search_source,
                                                      GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                      GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                      GSA_PLUGIN_USER_CTX user_ctxt)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_HEPC_PLUGIN_START_SEARCH_PAYLOAD *start_search_payload = NULL;
    GSA_HEPC_PLUGIN_INT_STATUS int_status = GSA_HEPC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_Start_SearchSession");
    GCPL_DBG_INFO(("search source = %lu, criteria bag = 0x%X", search_source,
                                                               criteria_bag));

    if(((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE) != GSA_HEPC_Plugin_GetClienthandle())
    {
        GSA_HEPC_Plugin_GetFreeSearchSession(&search_session);

        if(NULL != search_session)
        {
            /* Generate unique handle */
            search_session->session_handle = (GSA_PLUGIN_SEARCH_HANDLE)
                                             GSA_HEPC_PLUGIN_GENERATE_SESSION_HANDLE();

            start_search_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_CMDC_PLUGIN_START_SEARCH_PAYLOAD)));
            if(NULL != start_search_payload)
            {
                start_search_payload->criteria_bag = criteria_bag;
                start_search_payload->search_handle = search_session->session_handle;
                start_search_payload->search_source = search_source;
                start_search_payload->status_notify_cb = status_notify_cb;
                start_search_payload->user_ctxt = user_ctxt;

                int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_START_SEARCH_SESSION,
                                                             GSA_HEPC_Plugin_StartSearchSessHandler,
                                                             (void *)start_search_payload));
                if(GSA_HEPC_PLUGIN_STATUS_OK == int_status)
                {
                    *pSearch_handle = search_session->session_handle;
                    ret_status = GSA_PLUGIN_STATUS_OK;
                }
                else
                {
                    GSA_HEPC_PLUGIN_FREE(((void *)start_search_payload));
                    start_search_payload = NULL;
                }
            }
        }
    }

    /* TODO: Incase of error, free the allocated session */
    GCPL_DBG_INFO(("search_handle = %lu, status = 0x%X", *pSearch_handle,
                                                         ret_status));

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_Stop_SearchSession
*
*******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
*******************************************************************************/
GSA_PLUGIN_STATUS GSA_HEPC_Plugin_Stop_SearchSession(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                     GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                     GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_HEPC_PLUGIN_STOP_SEARCH_PAYLOAD *stop_search_payload = NULL;
    GSA_HEPC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_Stop_SearchSession");
    GCPL_DBG_INFO(("search_handle = %lu, user_ctx = 0x%X", search_handle,
                                                           user_ctx));

    if(((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE) != GSA_HEPC_Plugin_GetClienthandle())
    {
        stop_search_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_CMDC_PLUGIN_STOP_SEARCH_PAYLOAD)));
        if(NULL != stop_search_payload)
        {
            stop_search_payload->search_handle = search_handle;
            stop_search_payload->stop_notify_cb = stop_notify_cb;
            stop_search_payload->user_ctxt = user_ctx;

            int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_STOP_SEARCH_SESSION,
                                                         GSA_HEPC_Plugin_StopSearchSessHandler,
                                                         (void *)stop_search_payload));
            if(GSA_HEPC_PLUGIN_STATUS_OK == int_status)
            {
                ret_status = GSA_PLUGIN_STATUS_OK;
            }
            else
            {
                GSA_HEPC_PLUGIN_FREE(((void *)stop_search_payload));
                stop_search_payload = NULL;
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_Close_SearchSession
*
*******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
*******************************************************************************/
GSA_PLUGIN_STATUS GSA_HEPC_Plugin_Close_SearchSession(GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_HEPC_PLUGIN_CLOSE_SEARCH_PAYLOAD *close_search_payload = NULL;
    GSA_HEPC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_Close_SearchSession");
    GCPL_DBG_INFO(("search_handle to close = %lu", search_handle));

    if(((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE) != GSA_HEPC_Plugin_GetClienthandle())
    {
        close_search_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_CMDC_PLUGIN_CLOSE_SEARCH_PAYLOAD)));
        if(NULL != close_search_payload)
        {
            close_search_payload->search_handle = search_handle;

            int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_CLOSE_SEARCH_SESSION,
                                                         GSA_HEPC_Plugin_CloseSearchSessHandler,
                                                         (void *)close_search_payload));
            if(GSA_HEPC_PLUGIN_STATUS_OK == int_status)
            {
                ret_status = GSA_PLUGIN_STATUS_OK;
            }
            else
            {
                GSA_HEPC_PLUGIN_FREE(((void *)close_search_payload));
                close_search_payload = NULL;
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_RetrieveSearchResults
*
*******************************************************************************/
/*!
*  \brief  This function is used to retrieve search results of a session from a Plug-in
*          using the corresponding handle by GSA. Depending upon the number of results requested,
*          the Plug-in is expected to create a DLIST of the size and store results in this List.
*          The handle to the list is to be stored in the out pointer parameter.
*
*  \param[in] search_handle Handle to the search session.
*  \param[in] retrieval_index Result Index (location) from where the search results are requested.
*  \param[in,out] pNum_elems Pointer to the number of elements required from the Plug-in.
*                           The value will be modified by Plug-in if fewer results are found
*                           than requested.
*  \param[out] output_result_list pointer to the the SYSTEM DLIST Handle. The Plug-in is expected
*              to store its result list handle here.
*
*  \return #GSA_PLUGIN_STATUS_OK on successful execution.
*  \return other #GSA_PLUGIN_STATUS values if an error occured.
*
*******************************************************************************/
GSA_PLUGIN_STATUS GSA_HEPC_Plugin_RetrieveSearchResults(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                        uint32_t retrieval_index,
                                                        uint32_t* pNum_elems,
                                                        GSA_RESULT_SYSTEM_DLIST *output_result_list)
{
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session_details = NULL;
    GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *rtrv_results_payload = NULL;
    GSA_HEPC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_HEPC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD *srch_dlist_payload = NULL;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_RetrieveSearchResults");
    GCPL_DBG_INFO(("Search_handle = %lu, retrieval_index = %lu, count = %lu", search_handle,
                                                                              retrieval_index,
                                                                              *pNum_elems));

    if(((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE) != GSA_HEPC_Plugin_GetClienthandle())
    {
        search_session_details = GSA_HEPC_Plugin_GetSearchSessionDetails(search_handle);
        if(NULL != search_session_details)
        {
            GSA_HEPC_PLUGIN_MUTEX_LOCK();
            search_session_details->retrieved_num_results = 0;
            search_session_details->retrieval_status = GSA_HEPC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS;
            search_session_details->retrieval_behaviour = GSA_HEPC_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC;
            GSA_HEPC_PLUGIN_MUTEX_UNLOCK();

            rtrv_results_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD)));
            if(NULL != rtrv_results_payload)
            {
                rtrv_results_payload->search_handle = search_session_details->session_handle;
                rtrv_results_payload->req_num_elements = *pNum_elems;
                rtrv_results_payload->retrieval_index = retrieval_index;

                int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_RETRIEVE_SEARCH_RESULTS,
                                                             GSA_HEPC_Plugin_RtrvSearchResultsHandler,
                                                             (void *)rtrv_results_payload));
                if(GSA_HEPC_PLUGIN_STATUS_OK != int_status)
                {
                    GSA_HEPC_PLUGIN_FREE(((void *)rtrv_results_payload));
                    rtrv_results_payload = NULL;
                }
            }

            if((GSA_HEPC_PLUGIN_STATUS_OK == int_status) &&
               (NULL != search_session_details->search_config))
            {
                GCPL_DBG_INFO(("Pending on semaphore, search_handle = %lu", search_handle));
                GSA_HEPC_PLUGIN_SYNC_SEM_WAIT();

                GSA_HEPC_PLUGIN_MUTEX_LOCK();

                if((GSA_HEPC_PLUGIN_RETRIEVAL_STATE_SUCCESS == search_session_details->retrieval_status) &&
                   (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session_details->result_dlist))
                {
                    *pNum_elems = search_session_details->retrieved_num_results;
                    *output_result_list = search_session_details->result_dlist;
                    search_session_details->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                    ret_status = GSA_PLUGIN_STATUS_OK;
                    GCPL_DBG_INFO(("Retrieval success, num results = %lu, DList = 0x%X", *pNum_elems,
                                                                                         *output_result_list));
                }
                else
                {
                    search_session_details->retrieval_status = GSA_HEPC_PLUGIN_RETRIEVAL_STATE_TIMED_OUT;
                    ret_status = GSA_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR(("GSA_HEPC_PLUGIN_RETRIEVAL_STATE_TIMED_OUT, search_handle = %lu", search_handle));
                }
                GSA_HEPC_PLUGIN_MUTEX_UNLOCK();

                /* Failed to get complete result set, destroy incomplete results. */
                if((GSA_PLUGIN_STATUS_OK != ret_status) &&
                   (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session_details->result_dlist))
                {
                    srch_dlist_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_CMDC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD)));
                    if(NULL != srch_dlist_payload)
                    {
                        srch_dlist_payload->search_handle = search_session_details->session_handle;

                        int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_DESTROY_SRCH_DLIST,
                                                                     GSA_HEPC_Plugin_DestroySrchDlistHandler,
                                                                     (void *)srch_dlist_payload));
                        if(GSA_HEPC_PLUGIN_STATUS_OK != int_status)
                        {
                            GSA_HEPC_PLUGIN_FREE(((void *)srch_dlist_payload));
                            srch_dlist_payload = NULL;
                        }
                    }
                }
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_RetrieveSearchResultsAsync
*
*******************************************************************************/
/*!
*  \brief Type of Plug-in Retrieve search results interace function (Async).
*         This function is used to retrieve search results of a session from a Plug-in
*         using the corresponding handle by GSA asynchronously. Depending upon the number of results requested,
*         the Plug-in is expected to create a DLIST of the size and store results in this List.
*         The handle to the list is to be stored in the out pointer parameter.
*  
*  \param[in] search_handle Handle to the search session.
*  \param[in] retrieval_request_param.retrieval_index Result Index (location) from where the search results are requested.
*  \param[in] retrieval_request_param.num_elems Pointer to the number of elements required from the Plug-in.
*  \param[in] retrieval_notify_cb Pointer to the function which is called by Plug-in to
*                            notify status/success of retrieval operation asynchronously.
*  \param[in] user_ctx GSA User Context which is returned as-is in the call-back function.
*  
*  \return #GSA_PLUGIN_STATUS_OK on successful execution.
*  \return other #GSA_PLUGIN_STATUS values if an error occured.
*
*******************************************************************************/
GSA_PLUGIN_STATUS GSA_HEPC_Plugin_RetrieveSearchResultsAsync(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                             GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                             GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                             GSA_PLUGIN_USER_CTX user_ctx )
{
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session_details = NULL;
    GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *rtrv_results_payload = NULL;
    GSA_HEPC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_RetrieveSearchResultsAsync");
    GCPL_DBG_INFO(("Search_handle = %lu, retrieval_index = %lu, count = %lu", search_handle,
                                                                              retrieval_request_param.retrieval_index,
                                                                              retrieval_request_param.num_elems));

    if(((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE) != GSA_HEPC_Plugin_GetClienthandle())
    {
        search_session_details = GSA_HEPC_Plugin_GetSearchSessionDetails(search_handle);

        if((NULL != search_session_details) && 
           (NULL != retrieval_notify_cb) &&
           (GSA_HEPC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS != search_session_details->retrieval_status)) /* More than one retrieval per session at same time is not allowed */
        {
            GSA_HEPC_PLUGIN_MUTEX_LOCK();
            search_session_details->retrieved_num_results = 0;
            search_session_details->retrieval_status = GSA_HEPC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS;
            /* Update retrieval behaviour and callback function in session details */
            search_session_details->retrieval_behaviour     = GSA_HEPC_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC;
            search_session_details->retrieval_notify_cb     = retrieval_notify_cb;
            search_session_details->retrieval_gsa_user_ctx  = user_ctx;
            GSA_HEPC_PLUGIN_MUTEX_UNLOCK();

            rtrv_results_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD)));
            if(NULL != rtrv_results_payload)
            {
                rtrv_results_payload->search_handle    = search_session_details->session_handle;
                rtrv_results_payload->req_num_elements = retrieval_request_param.num_elems;
                rtrv_results_payload->retrieval_index  = retrieval_request_param.retrieval_index;

                int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_RETRIEVE_SEARCH_RESULTS,
                                                             GSA_HEPC_Plugin_RtrvSearchResultsHandler,
                                                             (void *)rtrv_results_payload));
                if(GSA_HEPC_PLUGIN_STATUS_OK == int_status)
                {
                    ret_status = GSA_PLUGIN_STATUS_OK;
                }
                else
                {
                    /* Free memory incase of error */
                    GSA_HEPC_PLUGIN_FREE(((void *)rtrv_results_payload));
                    rtrv_results_payload = NULL;

                    GSA_HEPC_PLUGIN_MUTEX_LOCK();
                    /* Incase of failure, reset the retrieval status */
                    search_session_details->retrieval_status = GSA_HEPC_PLUGIN_RETRIEVAL_STATE_FAILED;
                    GSA_HEPC_PLUGIN_MUTEX_UNLOCK();
                }
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return(ret_status);
}

