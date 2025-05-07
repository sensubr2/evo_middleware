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
*  Task/Module Name            : QC Interface
*  File Name                   : mhsi_qc_intf.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 27/04/2010
*
*  Description                 :
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemstring.h"

/* API Includes  */
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"

#ifdef MHSI_ENABLE_QC_API_LOCK

SYSTEMUTIL_THR_Mutex_t g_mhsi_qc_api_mutex;

#endif

/******************************************************************************
 *  Function Name : MHSI_LockApiMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used to lock the QC Api.
 *
 *****************************************************************************/
void MHSI_LockApiMutex(void)
/******************************************************************************/
{
#ifdef MHSI_ENABLE_QC_API_LOCK

    MHSI_DECLARE_FUNCTION("MHSI_LockApiMutex");

    if(SYSTEMUTIL_STATUS_OK !=
                SYSTEMUTIL_THR_MutexLock(&g_mhsi_qc_api_mutex))
    {
        MHSI_QC_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock FAILED"));
    }
#endif
}

/******************************************************************************
 *  Function Name : MHSI_UnlockApiMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used to unlock the QC Api.
 *
 *****************************************************************************/
void MHSI_UnlockApiMutex(void)
/******************************************************************************/
{
#ifdef MHSI_ENABLE_QC_API_LOCK

    MHSI_DECLARE_FUNCTION("MHSI_UnlockApiMutex");

    if(SYSTEMUTIL_STATUS_OK !=
                SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_qc_api_mutex))
    {
        MHSI_QC_LOG_ERROR(("SYSTEMUTIL_THR_MutexUnlock FAILED"));
    }
#endif
}

/******************************************************************************
 *  Function Name : MHSI_API_GetEventInformation
 *****************************************************************************/
 /*!
 *  \brief              This interface will fetch the events from the database
 *                      based on the given type of request.
 *
 *  \param[in]          input_criteria - various input conditions to
 *                           request events
 *  \param[out]         output_event - output holding the event information
 *                          for the respective request type.
 *
 *
 *  \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre                MH SI was initialized and ready.
 *
 *  \post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetEventInformation(
                        const MHSI_API_EVENT_INPUT_CRITERIA* input_criteria,
                        MHSI_API_EVENT_OUTPUT* output_event)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_NOT_OK;
    uint32_t        serv_hdl = MHSI_INVALID_S_HANDLE;
    bool            flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetEventInformation");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    do
    {

        if(!(input_criteria))
        {
            MHSI_QC_LOG_FATAL(("input_criteria is Null."));
            break;
        }

        if(!(output_event))
        {
            MHSI_QC_LOG_FATAL(("output_event is Null."));
            break;
        }

        switch(input_criteria->request_type)
        {
            case MHSI_API_EVENT_REQUEST_BY_DATE_TIME:
            {
                if(NULL != (input_criteria->criteria.event_date_time))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_BY_DATE_TIME: "
                            "input_criteria->criteria.event_date_time is Null."));

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.event_date_time->service_ref),
                        &serv_hdl);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_BY_DATE_TIME: "
                                        "Service key index was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetEventByDateTime(
                                            output_event->elem.event_info,
                                            serv_hdl,
                                            input_criteria->criteria.event_date_time->num_of_events,
                                            input_criteria->criteria.event_date_time->start_date_time,
                                            &(output_event->num_of_results));
                }
            }
            break;

            case MHSI_API_EVENT_REQUEST_BY_EVENT_ID:
            {
                if(NULL != (input_criteria->criteria.by_event_id))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_BY_EVENT_ID: "
                                "input_criteria->criteria.by_event_id is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.by_event_id->service_ref),
                        &serv_hdl);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_BY_EVENT_ID: "
                                      "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetEventByID(
                                                output_event->elem.event_info,
                                                serv_hdl,
                                                input_criteria->criteria.by_event_id->event_id,
                                                &output_event->num_of_results);
                }
            }
            break;
#ifdef ENABLE_IBSI_SUPPORT
            case MHSI_API_IBSI_EVENT_REQUEST_BY_EVENT_ID:
            {
                if(NULL != (input_criteria->criteria.by_event_id))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_IBSI_EVENT_REQUEST_BY_EVENT_ID: "
                                "input_criteria->criteria.by_event_id is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.by_event_id->service_ref),
                        &serv_hdl);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL(("MHSI_API_IBSI_EVENT_REQUEST_BY_EVENT_ID: "
                                      "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetIBSIEventByID(
                                                output_event->elem.ibsi_event_info,
                                                serv_hdl,
                                                input_criteria->criteria.by_event_id->event_id,
                                                &output_event->num_of_results);
                }
            }
            break;
#endif
            case MHSI_API_EVENT_REQUEST_GET_EPG_INFO_BITS:
            {
                if(NULL != (input_criteria->criteria.epg_info_bits))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_GET_EPG_INFO_BITS: "
                                "input_criteria->criteria.epg_info_bits is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.epg_info_bits->service_ref),
                        &serv_hdl);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_GET_EPG_INFO_BITS: "
                                    "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetEPGInfoBits(
                                                    output_event->elem.epg_info_bits,
                                                    serv_hdl,
                                                    input_criteria->criteria.epg_info_bits->event_id,
                                                    &output_event->num_of_results);
                }
            }
            break;

            case MHSI_API_EVENT_REQUEST_GET_CONTENT_IDENTIFIER:
            {
                if(NULL != (input_criteria->criteria.content_id))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL((
                              "MHSI_API_EVENT_REQUEST_GET_CONTENT_IDENTIFIER: "
                              "input_criteria->criteria.content_id is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.content_id->service_ref),
                        &serv_hdl);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL((
                                      "MHSI_API_EVENT_REQUEST_GET_CONTENT_IDENTIFIER:"
                                      "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
#ifdef ENABLE_IBSI_SUPPORT
                    int_status = MHSI_QC_GetContentIdentifier(
                                                output_event->elem.content_identifier,
                                                serv_hdl,
                                                input_criteria->criteria.content_id->event_id,
                                                &output_event->num_of_results);
#else
                    int_status = MHSI_QC_GetEventFragmentField(
                                                input_criteria->request_type,
                                                output_event->elem.content_identifier,
                                                input_criteria->criteria.content_id,
                                                serv_hdl,
                                                input_criteria->criteria.content_id->event_id,
                                                &(output_event->num_of_results));
#endif
                }
            }
            break;

            case MHSI_API_EVENT_REQUEST_GET_REC_REPLAY_INFO:
            {
                if(NULL != (input_criteria->criteria.record_replay))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_GET_REC_REPLAY_INFO: "
                            "input_criteria->criteria.record_replay is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.record_replay->service_ref),
                        &serv_hdl);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL((
                            "MHSI_API_EVENT_REQUEST_GET_REC_REPLAY_INFO: "
                                      "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetEventFragmentField(
                                                input_criteria->request_type,
                                                output_event->elem.record_replay,
                                                input_criteria->criteria.record_replay,
                                                serv_hdl,
                                                input_criteria->criteria.record_replay->event_id,
                                                &(output_event->num_of_results));
                }
            }
            break;

            case MHSI_API_EVENT_REQUEST_GET_PURCHASE_INFO:
            {
                if(NULL != (input_criteria->criteria.purchase_info))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_GET_PURCHASE_INFO: "
                            "input_criteria->criteria.purchase_info is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.purchase_info->service_ref),
                        &serv_hdl);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL((
                            "MHSI_API_EVENT_REQUEST_GET_PURCHASE_INFO: "
                                      "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetEventFragmentField(
                                                input_criteria->request_type,
                                                output_event->elem.purchase_info,
                                                input_criteria->criteria.purchase_info,
                                                serv_hdl,
                                                input_criteria->criteria.purchase_info->event_id,
                                                &(output_event->num_of_results));
                }
            }
            break;

            case MHSI_API_EVENT_REQUEST_GET_GRID_WINDOW_EVENTS:
            {
                if(NULL != (input_criteria->criteria.grid_window))
                {
                    int_status = MHSI_QC_GridWindow(
                                      output_event->elem.grid_event_info,
                                      input_criteria->criteria.grid_window,
                                      &(output_event->num_of_results));
                }
            }
            break;

            case MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME:
            {
                if(NULL != (input_criteria->criteria.evt_id_time))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME: "
                                "input_criteria->criteria.evt_id_time is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.evt_id_time->service_ref),
                        &serv_hdl);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_BY_EVENT_ID_AND_TIME: "
                                      "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetEventbyIDandTime(
                                    input_criteria->criteria.evt_id_time,
                                    serv_hdl,
                                    output_event);
                }
            }
            break;


#if defined(ENABLE_IBSI_SUPPORT) && defined(MHSI_EXTENDED_INFO_SUPPORT)
            case MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO:
            {
                if(NULL != (input_criteria->criteria.ext_event_info))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO: "
                                "input_criteria->criteria.ext_event_info is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.ext_event_info->service_ref),
                        &serv_hdl);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL(("MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO: "
                                      "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetExtEventInfo(
                                    input_criteria->criteria.ext_event_info->event_id,
                                    input_criteria->criteria.event_date_time->start_date_time,
                                    serv_hdl,
                                    output_event->elem.ext_event_info);
                }
            }
            break;
#endif
            default:
            {
                MHSI_QC_LOG_FATAL(("Request type %u is invalid.",
                                  input_criteria->request_type));
                status = MHSI_API_STATUS_NOT_OK;
            }
            break;

        }

        status = MHSI_ErrorConvertIntToAPI(int_status);
    }while(flag);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_API_GetGroupInformation
 *****************************************************************************/
 /*!
 *  \brief              This interface will fetch the group information from
 *                      the database based on the given type of request.
 *
 *  \param[in]          input_criteria - various input conditions to
 *                                       request group information.
 *  \param[out]         output - Group information for the respective
 *                               request type.
 *
 *  \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *
 *  \pre                MH SI was initialized and ready.
 *
 *  \post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetGroupInformation(
                        const MHSI_API_GROUP_INPUT_CRITERIA* input_criteria,
                        MHSI_API_GROUP_OUTPUT* output)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_NOT_OK;
    uint32_t        serv_key = 0xFFFFFFFFU;
    bool            flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetGroupInformation");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    do
    {

        if(!(input_criteria))
        {
            MHSI_QC_LOG_FATAL(("input_criteria is Null."));
            break;
        }

        if(!(output))
        {
            MHSI_QC_LOG_FATAL(("output is Null."));
            break;
        }

        switch(input_criteria->request_type)
        {
            case MHSI_API_GROUP_REQUEST_GET_CRID_INFO:
            {
                if(NULL != (input_criteria->criteria.crid_info))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_GROUP_REQUEST_GET_CRID_INFO: "
                            "input_criteria->criteria.crid_info is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.crid_info->service_ref),
                        &serv_key);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL((
                            "MHSI_API_GROUP_REQUEST_GET_CRID_INFO: "
                                      "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetContentFragmentField(
                                                input_criteria->request_type,
                                                output->elem.crid_info,
                                                serv_key,
                                                input_criteria->criteria.crid_info->event_id,
                                                &(output->num_of_results));
                }
            }
            break;

            case MHSI_API_GROUP_REQUEST_GET_EVENT_INFO_BY_CRID:
            {
                int_status = MHSI_QC_GetEventInfoByCRID(
                                input_criteria->criteria.info_by_crid,
                                output->elem.by_crid_info,
                                &(output->num_of_results));
            }
            break;

            case MHSI_API_GROUP_REQUEST_GET_GROUP_TYPE:
            {
                if(NULL != (input_criteria->criteria.crid_info))
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                else
                {
                    MHSI_QC_LOG_FATAL(("MHSI_API_GROUP_REQUEST_GET_GROUP_TYPE: "
                            "input_criteria->criteria.crid_info is Null."));
                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetServiceHdlBySvcRef(
                        &(input_criteria->criteria.crid_info->service_ref),
                        &serv_key);

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_FATAL((
                            "MHSI_API_GROUP_REQUEST_GET_GROUP_TYPE: "
                                      "Service key was not found."));
                    }

                }

                if(MHSI_INT_STATUS_OK == int_status)
                {
                    int_status = MHSI_QC_GetContentFragmentField(
                                            input_criteria->request_type,
                                            output->elem.group_type_info,
                                            serv_key,
                                            input_criteria->criteria.crid_info->event_id,
                                            &(output->num_of_results));
                }
            }
            break;

            case MHSI_API_GROUP_REQUEST_GET_LIST_OF_GRPS_FOR_GRP_TYPE:
            {
                int_status = MHSI_QC_GetListOfGroups(
                                input_criteria->criteria.group_type,
                                output->elem.list_of_grps,
                                &(output->num_of_results));
            }
            break;
#ifdef ENABLE_IBSI_SUPPORT
            case MHSI_API_GROUP_REQUEST_GET_IBSI_GROUP_INFO:
            {
                int_status = MHSI_QC_GetIBSIGrpInfoByGrpId(input_criteria->criteria.group_info->group_id, output->elem.group_info);
            }
            break;
#endif
            case MHSI_API_GROUP_REQUEST_TYPE_START:
            case MHSI_API_GROUP_REQUEST_TYPE_END:
            default:
            {
                MHSI_QC_LOG_FATAL(("Request type %u is invalid.",
                                   input_criteria->request_type));
                int_status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }

        status = MHSI_ErrorConvertIntToAPI(int_status);
    }while(flag);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_API_CreateSearchSession
 *****************************************************************************/
 /*!
 *  \brief              This interface will be used to create the search
 *                      session before initiating search operation.
 *
 *  \param[in]          search_callback - registered function that will be called
 *                                        to notify the status of active search
 *                                        session.
 *
 *  \param[out]         search_handle - output holding the active search session
 *                                      handle.
 *
 *  \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre                MH SI was initialized and ready.
 *
 *  \post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_CreateSearchSession(
                        MHSI_API_SEARCH_CALLBACK search_callback,
                        MHSI_API_SEARCH_HANDLE* search_handle)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    bool            flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_CreateSearchSession");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    do
    {
        if ((NULL == search_handle) || (NULL == search_callback))
        {
            MHSI_QC_LOG_FATAL(("Invalid Parameters."));
            break;
        }

        status = MHSI_QC_SearchCreateSession(search_callback, search_handle);

    }while(flag);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 * Function Name : MHSI_API_StartSearch
 *****************************************************************************/
 /*!
 *  \brief              This interface will start the search on database for
 *                      the given matching criteria.
 *
 *  \param[in]          search_criteria - various input conditions to
 *                                        search upon.
 *
 *  \param[in]          search_handle - active search session handle.
 *
 *  \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre                MH SI was initialized and ready.
 *
 *  \post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_StartSearch(
                        const MHSI_API_SEARCH_CRITERIA* search_criteria,
                        MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    bool            flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_StartSearch");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    do
    {
        if (NULL == search_criteria)
        {
            MHSI_QC_LOG_FATAL(("Invalid Parameters."));
            break;
        }

        if (MHSI_INT_STATUS_OK == MHSI_QC_ValidateSearchHandle(search_handle))
        {
            status = MHSI_QC_StartSearch(
                                 search_criteria,
                                 search_handle);
            if(status != MHSI_API_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_StartSearch Failed: Destory Session Handle %u",
                                    search_handle));
                (void)MHSI_QC_SearchDestroySession(search_handle);
            }
        }
        else
        {
            MHSI_QC_LOG_FATAL(("Invalid Search Handle."));
        }

    }while(flag);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_API_StopSearch
 *****************************************************************************/
 /*!
 *  \brief              This interface will stop the ongoing search operation.
 *
 *  \param[in]          search_handle - active search session handle
 *
 *  \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre                MH SI was initialized and ready.
 *
 *  \post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_StopSearch(
                        MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    bool            flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_StopSearch");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    do
    {
        if (MHSI_INT_STATUS_OK == MHSI_QC_ValidateSearchHandle(search_handle))
        {
            status = MHSI_QC_StopSearch(
                                search_handle);
        }
        else
        {
            MHSI_QC_LOG_FATAL(("Invalid Search Handle."));
        }
    }while(flag);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_API_GetSearchResults
 *****************************************************************************/
 /*!
 *  \brief              This interface retrieve the search results.
 *
 *  \param[in]          search_handle - active search session handle.
 *
 *  \param[in,out]      get_criteria - result retreival criteria.
 *
 *  \param[out]         search_results - output result structure that is given
 *                      by client will be filled.
 *
 *  \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre                MH SI was initialized and ready.
 *
 *  \post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetSearchResults(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                        const MHSI_API_SEARCH_RESULT *search_results)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    bool            flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetSearchResults");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    do
    {
        if ((NULL == search_results) || (NULL == get_criteria))
        {
            MHSI_QC_LOG_FATAL(("Invalid Parameters."));
            break;
        }

        if (MHSI_INT_STATUS_OK == MHSI_QC_ValidateSearchHandle(search_handle))
        {
            status = MHSI_QC_GetSearchResults(
                                       search_handle,
                                       get_criteria,
                                       search_results);
        }
        else
        {
            MHSI_QC_LOG_FATAL(("Invalid Search Handle."));
        }
    }while(flag);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_API_GetSearchResultsCount
 *****************************************************************************/
 /*!
 *  \brief              This interface retrieve the search result count of the
 *                      active search session.
 *
 *  \param[in]          search_handle - active search session handle.
 *
 *  \param[out]         result_count - output will be filled.
 *
 *  \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre                MH SI was initialized and ready.
 *
 *  \post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetSearchResultsCount(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        int32_t *result_count)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    bool            flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetSearchResultsCount");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    do
    {
        if (NULL == result_count)
        {
            MHSI_QC_LOG_FATAL(("Invalid Parameter: result_count"));
            break;
        }

        if (MHSI_INT_STATUS_OK == MHSI_QC_ValidateSearchHandle(search_handle))
        {
            status = MHSI_QC_GetSearchResultsCount(
                                            search_handle,
                                            result_count);
        }
        else
        {
            MHSI_QC_LOG_FATAL(("Invalid Search Handle."));
        }
    }while(flag);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_API_MoveSearchRelative
 *****************************************************************************/
/*!
 * @brief               This interface will move the current position within a
 *                      relative search, such that subsequent results will be
 *                      relative to the new position.
 *
 * @param[in]           search_handle - active search session handle.
 *
 * @param[in]           move - position in the search results to move to.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Position in the list moved ok.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - An invalid position
 *                              was provided.
 *                          MHSI_API_STATUS_NOT_OK - Error occurred.
 *
 * @pre                 MHSI was initialized and ready, and the search handle
 *                      was created using
 *                      MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE.
 *
 * @post                Results obtained from the search will be relative to the
 *                      new position.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_MoveSearchRelative(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_RELATIVE_MOVE *move)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_MoveSearchRelative");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    do
    {
        if (NULL == move)
        {
            MHSI_QC_LOG_FATAL(("Invalid Parameter: move"));
            break;
        }

        if (MHSI_INT_STATUS_OK == MHSI_QC_ValidateSearchHandle(search_handle))
        {
            status = MHSI_QC_MoveResults(search_handle,
                                         move);
            if (status == MHSI_API_STATUS_NOT_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_MoveResults failed"));
            }
        }
        else
        {
            MHSI_QC_LOG_FATAL(("Invalid Search Handle."));
        }
    }while(flag);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_ErrorConvertIntToAPI
 ******************************************************************************/
 /*!
 *  @brief          Function to convert internal error to API error.
 *
 *  @param[in]      status - Internal status for conversion.
 *
 *  @return         Returns the corresponding MHSI_API status for a given
 *                  MHSI_INT status.
 ******************************************************************************/
MHSI_API_STATUS MHSI_ErrorConvertIntToAPI(MHSI_INT_STATUS status)
/******************************************************************************/
{
    MHSI_API_STATUS api_status = MHSI_API_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_ErrorConvertIntToAPI");

    switch(status)
    {
        case MHSI_INT_STATUS_OK:
            api_status = MHSI_API_STATUS_OK;
            break;
        case MHSI_INT_STATUS_NOT_OK:
            api_status = MHSI_API_STATUS_NOT_OK;
            break;
        case MHSI_INT_STATUS_INVALID_PARAMETER:
            api_status = MHSI_API_STATUS_INVALID_PARAMETER;
            break;
        case MHSI_QC_INT_ERROR_SEARCH_INVALID_SESSION:
            api_status = MHSI_API_STATUS_NOT_OK;
            break;
        case MHSI_INT_STATUS_INFO_NOT_FOUND:
            api_status = MHSI_API_STATUS_INFO_NOT_FOUND;
            break;
        case MHSI_INT_STATUS_PARTIAL:
            api_status = MHSI_API_STATUS_PARTIAL_RESULTS;
            break;
        case MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE:
            api_status = MHSI_API_STATUS_NOT_ENOUGH_MEMORY;
            break;
        case MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED:
            api_status = MHSI_API_STATUS_FEATURE_NOT_SUPPORTED;
            break;
        default:
            MHSI_QC_LOG_ERROR(("Int status %u not supported by conversion function",
                                status));
            api_status = MHSI_API_STATUS_NOT_OK;
            break;
    }

    MHSI_QC_LOG_INFO1(("Int status %u converted to API status 0x%08X",
                        status, api_status));
    return api_status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_Strncat
 ******************************************************************************/
/*!
 * @brief       Error displaying strncat() replacement.
 *
 * This function provides an error displaying wrapper for strncat() and strcat().
 * The associated macro of the same name (SIM_DBC_QUERY_STRNCAT) should be used
 * wherever strcat() or strncat() would be used.
 *
 * @param[in]   str1 - The pointer to a string that @a from_str will be
 *                     appended to. The buffer must be at least
 *                     #MHSI_QC_BIG_QUERY_BUFFER_SIZE bytes in size!
 *
 * @param[in]   str2 - Pointer to a string to append to @a str1
 *
 * @param[in]   caller_line - The line of the calling code (should be __LINE__
 *                            when called)
 *
 *  @return     none
 ******************************************************************************/
void MHSI_QC_REL_Strncat(char *str1,
                                const char *str2,
                                int caller_line)
/******************************************************************************/
{
    size_t str1_len_new;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_Strncat");

    /* This parameter is not used in non-debug build */
    caller_line=caller_line;

    (void)strncat(str1, str2, MHSI_QC_BIG_QUERY_BUFFER_SIZE - strlen(str1));

    str1_len_new = strlen(str1);

    if(str1_len_new >= (MHSI_QC_BIG_QUERY_BUFFER_SIZE - 1u))
    {
        /* strncat() has failed, the calling function tried to write too much to str1, let the debugger know. */
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_Strncat FAILED - called from line %d while adding \"%s\" to \"%s\"",
                           caller_line, str2, str1));
    }
}

