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
*  Project Name        : GSA CMDC Plugin
*  Task/Module Name    : Plugin Interfaces implementation
*  File Name           :
*  Author              : Dilip Kumar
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
#include "cmdc_api_pb.h"

/* Internal Includes */
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_mem.h"
#include "gsa_cmdc_plugin_handler.h"
#include "gsa_cmdc_plugin.h"
#include "gsa_cmdc_plugin_cfg.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

static CMDC_API_Client_Handle f_cmdc_client_handle = CMDC_API_INVALID_HANDLE;
static GSA_PLUGIN_HANDLE f_gsa_cmdc_plugin_handle = GSA_PLUGIN_HANDLE_ILLEGAL;

extern DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;
extern SYSTEMUTIL_CTX_Context g_gsa_cmdc_plugin_context;

/* Callback to notify the availability status */
static void GSA_CMDC_Plugin_AvailabilityStatusNotifyCb(CMDC_API_AvailabilityStatus_t availableStatus,
                                                       uint32_t userTag)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    CMDC_API_AvailabilityStatus_t *avail_status_payload = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_AvailabilityStatusNotifyCb");
    GCPL_UNUSED_VARIABLE(userTag);

    avail_status_payload = GSA_CMDC_Plugin_Malloc(sizeof(CMDC_API_AvailabilityStatus_t));
    if(NULL != avail_status_payload)
    {
        *avail_status_payload = availableStatus;

        int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_NOTIFY_AVAILABILITY_STATUS,
                                                     GSA_CMDC_Plugin_UpdateAvailabilityStatusHandler,
                                                     (void *)avail_status_payload);
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            GSA_CMDC_Plugin_Free(avail_status_payload);
            avail_status_payload = NULL;
        }
    }

    GCPL_DBG_EXIT(0);
    return;
}


/* GSA CMDC Plugin Interfaces*/

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetCMDCClienthandle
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
CMDC_API_Client_Handle GSA_CMDC_Plugin_GetCMDCClienthandle(void)
{
    return(f_cmdc_client_handle);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_Register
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
void GSA_CMDC_Plugin_Register(void)
{
    GSA_API_STATUS gsa_reg_status = GSA_API_STATUS_FAILED;
    GSA_PLUGIN_CLASS gsa_cmdc_plugin_class;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;
    bool is_init_success = true;
    uint32_t user_tag = 0U;
    CMDC_API_AvailabilityStatus_t availability_status = CMDC_API_AVAILABLE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Register");

    if( CMDC_API_STATUS_OK != CMDC_API_PB_Init() )
    {
        GCPL_DBG_ERROR(("CMDC_API_PB_Init() failed"));
    }
    else if( CMDC_API_STATUS_OK != CMDC_API_Register_Client(GSA_CMDC_PLUGIN_STRING, &f_cmdc_client_handle) )
    {
        GCPL_DBG_ERROR(("CMDC_API_PB_Init() failed"));
        is_init_success = false;
    }
    else if( CMDC_API_STATUS_OK != CMDC_API_RegisterAvailabilityListener(f_cmdc_client_handle,
                                                                GSA_CMDC_Plugin_AvailabilityStatusNotifyCb,
                                                                &availability_status,
                                                                user_tag) )
    {
        GCPL_DBG_ERROR(("CMDC_API_RegisterAvailabilityListener() failed"));
        is_init_success = false;
    }
    else
    {
        GSA_CMDC_Plugin_SetAvailabilityStatus(availability_status);

        memset((void *)&gsa_cmdc_plugin_class, 0x0, sizeof(GSA_PLUGIN_CLASS));

        config_info.sources_supported = 0U;

        (void)GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_TYPE_SRC_SUPPORTED, &config_info);

        gsa_cmdc_plugin_class.plugin_capability.sources_supported           = config_info.sources_supported;
        gsa_cmdc_plugin_class.plugin_capability.source_ordering_capability  = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
        gsa_cmdc_plugin_class.plugin_capability.source_flags                = GSA_PLUGIN_SOURCE_FLAGS_REMOTE_SERVER | GSA_PLUGIN_SOURCE_FLAGS_SERVER_AGGREGATION;
        gsa_cmdc_plugin_class.xCriteria_validationInterface                 = GSA_CMDC_Plugin_ValidateCriteria;

        /* Auto-complete interfaces */
        gsa_cmdc_plugin_class.xCreateAutoCompleteSession                    = GSA_CMDC_Plugin_Create_AutocompleteSession;
        gsa_cmdc_plugin_class.xAutoCompleteStartInterface                   = GSA_CMDC_Plugin_Start_AutocompleteSession;
        gsa_cmdc_plugin_class.xAutoCompleteStopInterface                    = GSA_CMDC_Plugin_Stop_AutocompleteSession;
        gsa_cmdc_plugin_class.xDestroyAutoCompleteSession                   = GSA_CMDC_Plugin_Destroy_AutocompleteSession;

        /* Search interfaces */
        gsa_cmdc_plugin_class.xSearchStartInterface                         = GSA_CMDC_Plugin_Start_SearchSession;
        gsa_cmdc_plugin_class.xStopSearchInterface                          = GSA_CMDC_Plugin_Stop_SearchSession;
        gsa_cmdc_plugin_class.xExpandResultsInterface                       = GSA_CMDC_Plugin_ExpandSearchResults;
        gsa_cmdc_plugin_class.xRetrieveResultsInterface                     = GSA_CMDC_Plugin_RetrieveSearchResults;
        gsa_cmdc_plugin_class.xRetrieveResultsAsyncInterface                = GSA_CMDC_Plugin_RetrieveSearchResultsAsync;
        gsa_cmdc_plugin_class.xCloseSearchInterface                         = GSA_CMDC_Plugin_Close_SearchSession;

        gsa_cmdc_plugin_class.xStartParameterQuery                          = GSA_CMDC_Plugin_StartParameterQuery;
        gsa_cmdc_plugin_class.xRetreiveParamValue                           = GSA_CMDC_Plugin_RetrieveParamValue;
        gsa_cmdc_plugin_class.xCloseParamQuery                              = GSA_CMDC_Plugin_CloseParamQuery;

        gsa_reg_status = GSA_PLUGINMGR_API_Register(&gsa_cmdc_plugin_class,
                                                    &f_gsa_cmdc_plugin_handle);

        if(GSA_API_STATUS_OK != gsa_reg_status)
        {
            is_init_success = false;
        }
    }

    if(false == is_init_success)
    {
        (void)CMDC_API_UnRegister_Client(f_cmdc_client_handle);
        f_cmdc_client_handle = CMDC_API_INVALID_HANDLE;

        (void)CMDC_API_PB_Terminate();
    }

    GCPL_DBG_INFO(("gsa_reg_status = 0x%X", gsa_reg_status));

    GCPL_DBG_EXIT(0);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_UnRegister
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
void GSA_CMDC_Plugin_UnRegister(void)
{
    SYSTEM_STATUS term_status;
    GSA_API_STATUS gsa_unreg_status = GSA_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_UnRegister");

    gsa_unreg_status = GSA_PLUGINMGR_API_Deregister(f_gsa_cmdc_plugin_handle);
    f_gsa_cmdc_plugin_handle = GSA_PLUGIN_HANDLE_ILLEGAL;

    GSA_CMDC_Plugin_DestroyGlobalPropertyCollection();

    term_status = CMDC_API_UnRegister_Client(f_cmdc_client_handle);
    f_cmdc_client_handle = CMDC_API_INVALID_HANDLE;

    term_status = CMDC_API_PB_Terminate();
    /* MISRA */
    term_status = term_status;
    gsa_unreg_status = gsa_unreg_status;

    GCPL_DBG_INFO(("gsa_unreg_status = 0x%X, term_status = 0x%X", gsa_unreg_status,
                                                                  term_status));

    GCPL_DBG_EXIT(0);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ValidateCriteria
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ValidateCriteria(GSA_PARAMETER_BAG criteria_bag,
                                                   GSA_SEARCH_SOURCE *psources,
                                                   GSA_VALIDATION_TYPE validation_type)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_VALIDATION_PAYLOAD *validate_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_VALIDATION_INFO *valid_info = NULL;
    CMDC_API_AvailabilityStatus_t availability_status = CMDC_API_AVAILABLE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ValidateCriteria");

    availability_status = GSA_CMDC_Plugin_GetAvailabilityStatus();

    if((CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle()) &&
       (CMDC_API_AVAILABLE == availability_status))
    {
        validate_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_VALIDATION_PAYLOAD));
        if(NULL != validate_payload)
        {
            valid_info = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_VALIDATION_INFO));
            if(NULL != valid_info)
            {
                valid_info->status = GSA_CMDC_PLUGIN_VALIDATION_STATE_IN_PROGRESS;
                valid_info->source = *psources;

                validate_payload->criteria_bag = criteria_bag;
                validate_payload->validation_type = validation_type;
                validate_payload->validation_info = valid_info;

                int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_VALIDATE,
                                                             GSA_CMDC_Plugin_ValidateCriteriaHandler,
                                                             (void *)validate_payload);
            }

            if((NULL != valid_info) && (GSA_CMDC_PLUGIN_STATUS_OK == int_status))
            {
                GSA_CMDC_Plugin_SyncSemWait();

                GSA_CMDC_Plugin_MutexLock();
                if(GSA_CMDC_PLUGIN_VALIDATION_STATE_SUCCESS == valid_info->status)
                {
                    ret_status = GSA_PLUGIN_STATUS_OK;
                    *psources = valid_info->source;

                    /* Free validation info when validation succeeds */
                    GSA_CMDC_Plugin_Free(valid_info);
                    valid_info = NULL;
                }
                else if(GSA_CMDC_PLUGIN_VALIDATION_STATE_FAILED == valid_info->status)
                {
                    /* Free validation info when validation failed */
                    GSA_CMDC_Plugin_Free(valid_info);
                    valid_info = NULL;
                    *psources  = 0U;
                }
                else
                {
                    /* Free validation info will be freed in validation handler when
                       validation is in progress */
                    valid_info->status = GSA_CMDC_PLUGIN_VALIDATION_STATE_FAILED;
                    *psources  = 0U;
                }
                GSA_CMDC_Plugin_MutexUnlock();
            }
            else
            {
                GSA_CMDC_Plugin_Free((void *)validate_payload);
                validate_payload = NULL;

                if(NULL != valid_info)
                {
                    GSA_CMDC_Plugin_Free((void *)valid_info);
                    valid_info = NULL;
                }
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_Create_AutocompleteSession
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Create_AutocompleteSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE *pAutocomplete_handle,
                                                             GSA_PARAMETER_BAG pAutocomplete_criteria)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *autcomplete_session = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Create_AutocompleteSession");

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        GSA_CMDC_Plugin_GetFreeAutocompleteSession(&autcomplete_session);
        if(NULL != autcomplete_session)
        {
            GSA_CMDC_Plugin_MutexLock();
            autcomplete_session->criteria_bag = pAutocomplete_criteria;
            autcomplete_session->cmdc_request_handle = CMDC_API_INVALID_HANDLE;
            GSA_CMDC_Plugin_MutexUnlock();

            /* Generate unique handle */
            autcomplete_session->session_handle = (GSA_PLUGIN_AUTOCOMPLETE_HANDLE)
                                                  GSA_CMDC_Plugin_GenerateSessionHandle();

            *pAutocomplete_handle = autcomplete_session->session_handle;
            ret_status = GSA_PLUGIN_STATUS_OK;
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_Start_AutocompleteSession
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Start_AutocompleteSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                            GSA_STRING_DATA *pAutocomplete_str,
                                                            uint32_t num_results_req,
                                                            GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb,
                                                            const GSA_PLUGIN_USER_CTX user_ctxt)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_START_AC_PAYLOAD *payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Start_AutocompleteSession");

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_START_AC_PAYLOAD));
        if(NULL != payload)
        {
            payload->autocomplete_handle = autocomplete_handle;
            payload->num_results_req = num_results_req;
            payload->autocomplete_notify_result_cb = autocomplete_notify_result_cb;
            payload->user_ctxt = user_ctxt;

            if((GSA_STRING_TYPE_SYSTEM_STRING == pAutocomplete_str->string_type) &&
               (SYSTEMSTRING_NULL_HANDLE != pAutocomplete_str->string.system_string))
            {
                SYSTEMSTRING_Clone((SYSTEMSTRING_Handle)pAutocomplete_str->string.system_string,
                                   &(payload->autocomplete_string));

                GCPL_DBG_INFO((" aut_str_hnd %d payld_aut_str_hnd %d",
                                        pAutocomplete_str->string.system_string,
                                        payload->autocomplete_string));

                int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_START_AC_SESSION,
                                                             GSA_CMDC_Plugin_StartACSessionHandler,
                                                             (void*)payload);
                if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
                {
                    ret_status = GSA_PLUGIN_STATUS_OK;
                }
                else
                {
                    /* destroy cloned handle */
                    SYSTEMSTRING_Destroy(payload->autocomplete_string);

                    GSA_CMDC_Plugin_Free((void *)payload);
                    payload = NULL;
                }
            }
            else
            {
                GSA_CMDC_Plugin_Free((void *)payload);
                payload = NULL;
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_Stop_AutocompleteSession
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Stop_AutocompleteSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                           GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb,
                                                           GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_STOP_AC_PAYLOAD *payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Stop_AutocompleteSession");

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_STOP_AC_PAYLOAD));
        if(NULL != payload)
        {
            payload->autocomplete_handle = autocomplete_handle;
            payload->ac_stop_notify_cb = ac_stop_notify_cb;
            payload->user_ctxt = user_ctx;

            int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_STOP_AC_SESSION,
                                                         GSA_CMDC_Plugin_StopACSessionHandler,
                                                         (void*)payload);
            if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
            {
                ret_status = GSA_PLUGIN_STATUS_OK;
            }
            else
            {
                GSA_CMDC_Plugin_Free((void *)payload);
                payload = NULL;
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_Destroy_AutocompleteSession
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Destroy_AutocompleteSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_DESTROY_AC_PAYLOAD *payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Destroy_AutocompleteSession");

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_DESTROY_AC_PAYLOAD));
        if(NULL != payload)
        {
            payload->autocomplete_handle = autocomplete_handle;

            int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_DESTROY_AC_SESSION,
                                                         GSA_CMDC_Plugin_DestroyACSessionHandler,
                                                         (void*)payload);
            if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
            {
                ret_status = GSA_PLUGIN_STATUS_OK;
            }
            else
            {
                GSA_CMDC_Plugin_Free((void *)payload);
                payload = NULL;
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_Start_SearchSession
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Start_SearchSession(GSA_PARAMETER_BAG criteria_bag,
                                                      GSA_SEARCH_SOURCE search_source,
                                                      GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                      GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                      GSA_PLUGIN_USER_CTX user_ctxt)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_CMDC_PLUGIN_START_SEARCH_PAYLOAD *start_search_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Start_SearchSession");
    GCPL_DBG_INFO(("search source = %lu, criteria bag = 0x%X", search_source,
                                                               criteria_bag));

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        GSA_CMDC_Plugin_GetFreeSearchSession(&search_session);
        if(NULL != search_session)
        {
            /* Generate unique handle */
            search_session->session_handle = (GSA_PLUGIN_SEARCH_HANDLE)
                                             GSA_CMDC_Plugin_GenerateSessionHandle();

            start_search_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_START_SEARCH_PAYLOAD));
            if(NULL != start_search_payload)
            {
                start_search_payload->criteria_bag = criteria_bag;
                start_search_payload->search_handle = search_session->session_handle;
                start_search_payload->search_source = search_source;
                start_search_payload->status_notify_cb = status_notify_cb;
                start_search_payload->user_ctxt = user_ctxt;

                int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_START_SEARCH_SESSION,
                                                             GSA_CMDC_Plugin_StartSearchSessHandler,
                                                             (void *)start_search_payload);
                if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
                {
                    *pSearch_handle = search_session->session_handle;
                    ret_status = GSA_PLUGIN_STATUS_OK;
                }
                else
                {
                    GSA_CMDC_Plugin_Free((void *)start_search_payload);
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
*  Function Name : GSA_CMDC_Plugin_Stop_SearchSession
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Stop_SearchSession(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                     GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                     GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_STOP_SEARCH_PAYLOAD *stop_search_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Stop_SearchSession");
    GCPL_DBG_INFO(("search_handle = %lu, user_ctx = 0x%X", search_handle,
                                                           user_ctx));

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        stop_search_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_STOP_SEARCH_PAYLOAD));
        if(NULL != stop_search_payload)
        {
            stop_search_payload->search_handle = search_handle;
            stop_search_payload->stop_notify_cb = stop_notify_cb;
            stop_search_payload->user_ctxt = user_ctx;

            int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_STOP_SEARCH_SESSION,
                                                         GSA_CMDC_Plugin_StopSearchSessHandler,
                                                         (void *)stop_search_payload);
            if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
            {
                ret_status = GSA_PLUGIN_STATUS_OK;
            }
            else
            {
                GSA_CMDC_Plugin_Free((void *)stop_search_payload);
                stop_search_payload = NULL;
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_Close_SearchSession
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Close_SearchSession(GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_CLOSE_SEARCH_PAYLOAD *close_search_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Close_SearchSession");
    GCPL_DBG_INFO(("search_handle to close = %lu", search_handle));

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        close_search_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_CLOSE_SEARCH_PAYLOAD));
        if(NULL != close_search_payload)
        {
            close_search_payload->search_handle = search_handle;

            int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_CLOSE_SEARCH_SESSION,
                                                         GSA_CMDC_Plugin_CloseSearchSessHandler,
                                                         (void *)close_search_payload);
            if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
            {
                ret_status = GSA_PLUGIN_STATUS_OK;
            }
            else
            {
                GSA_CMDC_Plugin_Free((void *)close_search_payload);
                close_search_payload = NULL;
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RetrieveSearchResults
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RetrieveSearchResults(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                        uint32_t retrieval_index,
                                                        uint32_t* pNum_elems,
                                                        GSA_RESULT_SYSTEM_DLIST *output_result_list)
{
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session_details = NULL;
    GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *rtrv_results_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD *srch_dlist_payload = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RetrieveSearchResults");
    GCPL_DBG_INFO(("Search_handle = %lu, retrieval_index = %lu, count = %lu", search_handle,
                                                                              retrieval_index,
                                                                              *pNum_elems));

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        search_session_details = GSA_CMDC_Plugin_GetSearchSessionDetails(search_handle);
        if(NULL != search_session_details)
        {

            rtrv_results_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD));
            if(NULL != rtrv_results_payload)
            {
                rtrv_results_payload->search_handle = search_session_details->session_handle;
                rtrv_results_payload->req_num_elements = *pNum_elems;
                rtrv_results_payload->retrieval_index = retrieval_index;
                rtrv_results_payload->retrieval_behaviour = GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC;

                int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_RETRIEVE_SEARCH_RESULTS,
                                                             GSA_CMDC_Plugin_RtrvSearchResultsHandler,
                                                             (void *)rtrv_results_payload);
                if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
                {
                    GSA_CMDC_Plugin_Free((void *)rtrv_results_payload);
                    rtrv_results_payload = NULL;
                }
            }

            if((GSA_CMDC_PLUGIN_STATUS_OK == int_status) &&
               (NULL != search_session_details->search_config))
            {
                GCPL_DBG_INFO(("Pending on semaphore, search_handle = %lu", search_handle));
                GSA_CMDC_Plugin_SyncSemWait();

                GSA_CMDC_Plugin_MutexLock();
                if((GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS == search_session_details->retrieval_status) &&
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
                    ret_status = GSA_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR(("ret_status = GSA_PLUGIN_STATUS_NOT_OK, search_handle = %lu", search_handle));
                }
                search_session_details->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_INVALID;
                GSA_CMDC_Plugin_MutexUnlock();

                /* Failed to get complete result set, destroy incomplete results. */
                if((GSA_PLUGIN_STATUS_OK != ret_status) &&
                   (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session_details->result_dlist))
                {
                    srch_dlist_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD));
                    if(NULL != srch_dlist_payload)
                    {
                        srch_dlist_payload->search_handle = search_session_details->session_handle;

                        int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_DESTROY_SRCH_DLIST,
                                                                     GSA_CMDC_Plugin_CancelOnGoingRetrievalHandler,
                                                                     (void *)srch_dlist_payload);
                        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
                        {
                            GSA_CMDC_Plugin_Free((void *)srch_dlist_payload);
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
*  Function Name : GSA_CMDC_Plugin_RetrieveSearchResultsAsync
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RetrieveSearchResultsAsync(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                             GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                             GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                             GSA_PLUGIN_USER_CTX user_ctx )
{
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session_details = NULL;
    GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *rtrv_results_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RetrieveSearchResultsAsync");
    GCPL_DBG_INFO(("Search_handle = %lu, retrieval_index = %lu, count = %lu", search_handle,
                                                                              retrieval_request_param.retrieval_index,
                                                                              retrieval_request_param.num_elems));

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        search_session_details = GSA_CMDC_Plugin_GetSearchSessionDetails(search_handle);

        if((NULL != search_session_details) &&
           (NULL != retrieval_notify_cb) &&
           (GSA_CMDC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS != search_session_details->retrieval_status)) /* More than one retrieval per session at same time is not allowed */
        {
            GSA_CMDC_Plugin_MutexLock();
            search_session_details->retrieval_notify_cb     = retrieval_notify_cb;
            search_session_details->retrieval_gsa_user_ctx  = user_ctx;
            GSA_CMDC_Plugin_MutexUnlock();

            rtrv_results_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD));
            if(NULL != rtrv_results_payload)
            {
                rtrv_results_payload->search_handle    = search_session_details->session_handle;
                rtrv_results_payload->req_num_elements = retrieval_request_param.num_elems;
                rtrv_results_payload->retrieval_index  = retrieval_request_param.retrieval_index;
                rtrv_results_payload->retrieval_behaviour = GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC;

                int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_RETRIEVE_SEARCH_RESULTS,
                                                             GSA_CMDC_Plugin_RtrvSearchResultsHandler,
                                                             (void *)rtrv_results_payload);
                if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
                {
                    ret_status = GSA_PLUGIN_STATUS_OK;
                }
                else
                {
                    /* Free memory incase of error */
                    GSA_CMDC_Plugin_Free((void *)rtrv_results_payload);
                    rtrv_results_payload = NULL;

                    GSA_CMDC_Plugin_MutexLock();
                    /* Incase of failure, reset the retrieval status */
                    search_session_details->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_FAILED;
                    GSA_CMDC_Plugin_MutexUnlock();
                }
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return(ret_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ExpandSearchResults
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
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ExpandSearchResults(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                      GSA_GROUP_ID collapse_id,
                                                      GSA_SEARCH_SOURCE source,
                                                      GSA_RESULT_SYSTEM_DLIST *pExpanded_result_list)
{
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session_details = NULL;
    GSA_CMDC_PLUGIN_EXPD_SEARCH_RESULTS_PAYLOAD *expd_results_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_GROUP_ID cloned_collapse_id = SYSTEMSTRING_NULL_HANDLE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ExpandSearchResults");

    if((CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle()) &&
       (SYSTEMSTRING_NULL_HANDLE != collapse_id))
    {
        search_session_details = GSA_CMDC_Plugin_GetSearchSessionDetails(search_handle);
        if(NULL != search_session_details)
        {
            search_session_details->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS;
            search_session_details->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

            expd_results_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_EXPD_SEARCH_RESULTS_PAYLOAD));
            if((NULL != expd_results_payload) &&
               (SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_Clone(collapse_id, &cloned_collapse_id)))
            {
                expd_results_payload->search_handle = search_session_details->session_handle;
                expd_results_payload->collapse_id = cloned_collapse_id;
                expd_results_payload->source = source;

                int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_EXPAND_SEARCH_RESULTS,
                                                             GSA_CMDC_Plugin_ExpdSearchResultsHandler,
                                                             (void *)expd_results_payload);
                if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
                {
                    /* Reset  the session retrieval info */
                    search_session_details->retrieved_num_results = 0;
                    search_session_details->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_FAILED;
                }
            }

            if((GSA_CMDC_PLUGIN_STATUS_OK == int_status) &&
               (search_session_details->search_config != NULL))
            {
                 GSA_CMDC_Plugin_SyncSemWait();

                /* TO DO Need to check whether status has to be returned as NOT OK if failed to retrieve results. */
                GSA_CMDC_Plugin_MutexLock();
                if((GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS == search_session_details->retrieval_status) &&
                   (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session_details->result_dlist))
                {
                    *pExpanded_result_list = search_session_details->result_dlist;
                    ret_status = GSA_PLUGIN_STATUS_OK;
                    GCPL_DBG_INFO((" succeeded dlist %d", *pExpanded_result_list));
                }
                else
                {
                    search_session_details->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_TIMED_OUT;
                    ret_status = GSA_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR((" GSA_CMDC_PLUGIN_RETRIEVAL_STATE_TIMED_OUT "));
                }
                GSA_CMDC_Plugin_MutexUnlock();
            }

            if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
            {
                if(NULL != expd_results_payload)
                {
                    GSA_CMDC_Plugin_Free((void *)expd_results_payload);
                    expd_results_payload = NULL;
                }

                if(SYSTEMSTRING_NULL_HANDLE != cloned_collapse_id)
                {
                    (void)SYSTEMSTRING_Destroy(cloned_collapse_id);
                    cloned_collapse_id = SYSTEMSTRING_NULL_HANDLE;
                }
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_StartParameterQuery
*
******************************************************************************/
/*!
*  \brief
* This is used to start the parameter query operation.It accepts a list of filter paramters and based
* upon that it initiates the parameter query operation asychronously
*  \param[out] pPlugin_query_handle  Returns the unique query handle which identifies the PLUGIN query seession
*  \param[in] query_bag The paramter bag used to set the criteria
*  \param[in] pParam_list The list of paramters for parameter query
*  \param[in] nb_params Number of parameters
*  \param[in] max_results Max results requested
*  \param[in] start_query_notify_cb Callback which provides the Start query notification asychronously
*  \param[in] user_ctx Client's user context
*  \return
*..GSA_PLUGIN_STATUS_OK  if all goes fine
*..GSA_PLUGIN_STATUS_NOT_OK If it fails
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_StartParameterQuery(GSA_PLUGIN_PARAM_QUERY_HANDLE *pPlugin_query_handle,
                                                             GSA_PARAMETER_BAG query_bag,
                                                             GSA_PARAM_TYPE *pParam_list,
                                                             uint32_t nb_params,
                                                             uint32_t max_results,
                                                             GSA_PLUGIN_START_PARAM_QUERY_NOTITY_FN start_query_notify_cb,
                                                             GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session = NULL;
    GSA_CMDC_PLUGIN_START_QUERY_PAYLOAD *start_query_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_StartParameterQuery");

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        (void)GSA_CMDC_Plugin_GetFreeQuerySession(&query_session);
        if(query_session != NULL)
        {
            GSA_CMDC_Plugin_MutexLock();
            query_session->in_use = true;
            GSA_CMDC_Plugin_MutexUnlock();
            query_session->session_handle = (GSA_PLUGIN_PARAM_QUERY_HANDLE)GSA_CMDC_Plugin_GenerateSessionHandle();

            start_query_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_START_QUERY_PAYLOAD));
            if(NULL != start_query_payload)
            {
                start_query_payload->query_handle = query_session->session_handle;
                start_query_payload->query_bag = query_bag;
                start_query_payload->user_ctxt = user_ctx;
                start_query_payload->nb_params = nb_params;
                start_query_payload->max_results = max_results;
                start_query_payload->status_notify_cb = start_query_notify_cb;

                start_query_payload->pParam_list = GSA_CMDC_Plugin_Malloc(nb_params* sizeof(GSA_PARAM_TYPE));
                if(NULL != start_query_payload->pParam_list)
                {
                    memcpy(start_query_payload->pParam_list, pParam_list, (size_t)(nb_params * (sizeof(GSA_PARAM_TYPE))));
                    int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_START_QUERY_SESSION,
                                                                 GSA_CMDC_Plugin_StartQuerySessHandler,
                                                                 (void *)start_query_payload);
                    if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
                    {
                        *pPlugin_query_handle = query_session->session_handle;
                        ret_status = GSA_PLUGIN_STATUS_OK;
                    }
                    else
                    {
                        GSA_CMDC_Plugin_Free((void *)start_query_payload->pParam_list);
                        GSA_CMDC_Plugin_Free((void *)start_query_payload);
                    }
                }
                else
                {
                    GSA_CMDC_Plugin_Free((void *)start_query_payload);
                    start_query_payload = NULL;
                }
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}



/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RetrieveParamValue
*
******************************************************************************/
/*!
*  \brief
* This is used to retrieve the parameter value for a specific param type requested.
* This is a synchronous call
*  \param[in] plugin_query_handle  The unique query handle which identifies the PLUGIN query seession
*  \param[in] param_type The paramter type whose value needs to be retrieved
*  \param[in/out] pNum_values Number of  values requested/Number values actually retrieved
*  \param[out] p_Output_param_values_list The Value list handle
*  \param[in/out] pSort_order Sort order requested/actually retrieved (currently no use)
*  \return
*..GSA_PLUGIN_STATUS_OK  if all goes fine
*..GSA_PLUGIN_STATUS_NOT_OK If it fails
******************************************************************************/

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RetrieveParamValue(GSA_PLUGIN_PARAM_QUERY_HANDLE plugin_query_handle,
                                                            GSA_PARAM_TYPE param_type,
                                                            uint32_t* pNum_values,
                                                            GSA_RESULT_SYSTEM_DLIST *p_Output_param_values_list,
                                                            GSA_SORT_ORDER *pSort_order)
{
    GSA_PLUGIN_STATUS gsa_cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session = NULL;
    uint32_t        nb_max_expected = *pNum_values;
    uint32_t        l_index = 0U;
    GSA_RESULT_PARAM_VALUE       *pData;
    SYSTEMUTIL_DLIST_ListNode_t   lnode;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RetrieveParamValue");

    /* Lint supress */
    pSort_order = pSort_order;

    /* Get the session details */
    query_session = GSA_CMDC_Plugin_GetQuerySessionDetails(plugin_query_handle);
    if (query_session != NULL)
    {
        *pNum_values = 0U;
        *p_Output_param_values_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

        if (nb_max_expected == 0U)
        {
            GCPL_DBG_WARN(("nb_max_expected is zero"));
        }
        else if (SYSTEMUTIL_DLIST_Create((SYSTEMUTIL_DLIST_List_t*)p_Output_param_values_list,
                                    g_gsa_cmdc_plugin_context,
                                    nb_max_expected) != SYSTEMUTIL_STATUS_OK)
        {
            GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_Create() failed"));
        }
        else
        {
            GCPL_DBG_INFO(("Num valid params : 0x%x",query_session->num_valid_params));
            GSA_CMDC_Plugin_MutexLock();
            for (l_index=0U;l_index<query_session->num_valid_params;l_index++)
            {
                if ((query_session->pValid_params != NULL) && (query_session->pValid_params[l_index].param == param_type))
                {
                    pData = NULL;

                    if ((pData = (GSA_RESULT_PARAM_VALUE*)GSA_API_GetResultElement(GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM)) == NULL)
                    {
                        GCPL_DBG_ERROR(("GSA_API_GetResultElement() failed"));
                    }
                    else if (SYSTEMUTIL_DLIST_NodeCreate(&lnode,
                                                     g_gsa_cmdc_plugin_context,
                                                     pData) != SYSTEMUTIL_STATUS_OK)
                    {
                        GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate() failed"));
                    }
                    else if (SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t)*p_Output_param_values_list,lnode) != SYSTEMUTIL_STATUS_OK)
                    {
                        GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_Append() failed"));
                    }
                    else
                    {
                        /* Even If a single node addition is successful,return status as OK */
                        gsa_cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
                        GCPL_DBG_INFO(("pNum_values : 0x%x",*pNum_values));
                        (void)memcpy(pData,&(query_session->pValid_params[l_index]),sizeof(GSA_RESULT_PARAM_VALUE));
                        (*pNum_values)++;
                        if (*pNum_values >= nb_max_expected)
                        {
                            break;
                        }
                    }
                }
            }
            GSA_CMDC_Plugin_MutexUnlock();
            if(GSA_PLUGIN_STATUS_OK != gsa_cmdc_plugin_status)
            {
                if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != *p_Output_param_values_list)
                {
                    (void)GSA_CMDC_Plugin_DestroyDList(*p_Output_param_values_list, GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM);
                    *p_Output_param_values_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                }
            }
        }
    }
    else
    {
        /* no handle found  */
        GCPL_DBG_ERROR(("query_session not found"));
    }

    GCPL_DBG_EXIT(gsa_cmdc_plugin_status);
    return(gsa_cmdc_plugin_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CloseParamQuery
*
******************************************************************************/
/*!
*  \brief
* This is used to close the parameter query
*  \param[in] query_handle  The unique query handle which identifies the PLUGIN query seession
*  \return
*..GSA_PLUGIN_STATUS_OK  if all goes fine
*..GSA_PLUGIN_STATUS_NOT_OK If it fails
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_CloseParamQuery(GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session_details = NULL;
    GSA_CMDC_PLUGIN_CLOSE_QUERY_PAYLOAD *close_query_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CloseParamQuery");

    if(CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle())
    {
        query_session_details = GSA_CMDC_Plugin_GetQuerySessionDetails(query_handle);
        if(NULL != query_session_details)
        {
            close_query_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_CLOSE_QUERY_PAYLOAD));
            if(NULL != close_query_payload)
            {
                close_query_payload->query_handle = query_handle;

                int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_CLOSE_QUERY_SESSION,
                                                             GSA_CMDC_Plugin_CloseQuerySessHandler,
                                                             (void *)close_query_payload);
                if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
                {
                    ret_status = GSA_PLUGIN_STATUS_OK;
                }
                else
                {
                    GSA_CMDC_Plugin_Free((void *)close_query_payload);
                    close_query_payload = NULL;
                }
            }
        }
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


