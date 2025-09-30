/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-DATA
*  File Name           : iris-mpl-data-service.c
*  Author              : Karthikeyan V
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-DATA MPL layer.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */

/* External dependencies */
#include <string.h>         /* For strcmp() */

/* External dependencies */
#include "type.h"

#include "iris-mpl-data-internal.h"
#include "iris-impl-util-mem.h"
#include "iris-mpl-common-types.h"
#include "iris-mpl-data-service.h"
#include "iris-mpl-data-impl.h"
#include "iris-impl-util-time-utils.h"
#include "iris-data-impl-serv-mgr.h"

/* Internal interfaces being implemented by this file */


/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
typedef struct _IRIS_MPL_DATA_SERV_CONTEXT {
    IRIS_MPL_DATA_SVC_EVENT_LISTENER fp_event_listener;
    uint16_t onid;
    uint16_t tsid;
    uint16_t sid;
} IRIS_MPL_DATA_SERV_CONTEXT;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static IRIS_MPL_DATA_SERV_CONTEXT f_iris_mpl_data_service;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
static char* IrisMplData_ProcessStatusToStr(
                                E_IRIS_MPL_DATA_PROCESS_STATUS process_status);
#endif

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_SetDataServiceListener
 *****************************************************************************/
 /*!
 *  \brief         Register scd service callback
 *
 *
 *
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE            service_type,
                                                      IRIS_MPL_DATA_SVC_EVENT_LISTENER    fp_event_listener)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;

    if (service_type == E_IRIS_MPL_DATA_SVC_TYPE_SCD)
    {
        if ((NULL != f_iris_mpl_data_service.fp_event_listener) &&
            (NULL == fp_event_listener))
        {
            if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_DATA_IMPL_SERV_MGR_Disable()))
            {
                IRIS_LOG_ERROR(("IRIS_DATA_IMPL_SERV_MGR_Disable() FAILED"));
                status = IRIS_MPL_STATUS_INTERNAL_ERROR;
            }
        }

        f_iris_mpl_data_service.fp_event_listener = fp_event_listener;

        if (NULL != f_iris_mpl_data_service.fp_event_listener)
        {
            if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_DATA_IMPL_SERV_MGR_Enable()))
            {
                IRIS_LOG_ERROR(("IRIS_DATA_IMPL_SERV_MGR_Enable() FAILED"));
                status = IRIS_MPL_STATUS_INTERNAL_ERROR;
            }
        }
    }
    else
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_SetDataServiceListener failed unsupported service type %u", service_type ));
        status = IRIS_MPL_STATUS_INVALID_PARAM;
    }
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_NotifyDataProcessingStatus
 *****************************************************************************/
 /*!
 *  \brief         Notify Data processing status
 *
 *
 *
 *****************************************************************************/
void IRIS_MPL_DATA_NotifyDataProcessingStatus(
                            _in_ E_IRIS_MPL_DATA_SVC_TYPE       service_type,
                            _in_ IRIS_MPL_TAG                   service_tag,
                            _in_ E_IRIS_MPL_DATA_PROCESS_STATUS data_process_status)
{
    IRIS_IMPL_STATUS impl_stat = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_MIL(("ServiceTag: %p, DataProcessStatus %d (%s)",
                service_tag, data_process_status,
                IrisMplData_ProcessStatusToStr(data_process_status)));

    if ((E_IRIS_MPL_DATA_PROCESS_STATUS_OK != data_process_status) &&
        (E_IRIS_MPL_DATA_SVC_TYPE_SCD == service_type))
    {
        impl_stat = IRIS_DATA_IMPL_SERV_MGR_HandleServiceError(service_tag);
        IRIS_CHECK_STATUS_E(impl_stat, "IRIS_DATA_IMPL_SERV_MGR_HandleServiceError() FAILED");
    }
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_NotifySCDService
 *****************************************************************************/
 /*!
 *  \brief         Notify about available scd service on tuned live
 *
 *
 *
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_DATA_NotifySCDService(SCD_DATA_STREAM_INFO *p_scd_service_info)
{
    IRIS_MPL_DATA_SERVICE_EVENT      data_service_event = { 0 };
    IRIS_MPL_PMT_COMPONENT_LIST      data_component[IRIS_DATA_MAX_SCD_STREAMS];
    IRIS_MPL_PMT                     data_service_pmt;
    uint16_t loop_count =0;

    f_iris_mpl_data_service.onid = p_scd_service_info->onid;
    f_iris_mpl_data_service.tsid = p_scd_service_info->tsid;
    f_iris_mpl_data_service.sid  = p_scd_service_info->sid;

    if( p_scd_service_info->m_xconnection != 0)
    {
        if ( ( p_scd_service_info ->use_default_service ) && (f_iris_mpl_data_service.fp_event_listener))
        {

            IRIS_LOG_MIL(("IRIS_MPL_DATA_NotifySCDService %u ", p_scd_service_info->default_scd_pid ));

            data_component[0].es_pid = p_scd_service_info->default_scd_pid;
            data_component[0].stream_type = SCD_PRIVATE_DATA_STREAM_TYPE;
            data_component[0].p_user_data = NULL;
            data_component[0].user_data_length = 0;

            data_component[1].es_pid = p_scd_service_info->default_tms_pid;
            data_component[1].stream_type = TMS_PRIVATE_DATA_STREAM_TYPE;
            data_component[1].p_user_data = NULL;
            data_component[1].user_data_length = 0;

            data_service_pmt.p_components = (IRIS_MPL_PMT_COMPONENT_LIST*)&data_component;
            data_service_pmt.num_components = 2;

            data_service_event.event_type   = E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED;
            data_service_event.service_tag  = p_scd_service_info->m_xconnection;
            data_service_event.p_pmt        = &data_service_pmt;
            data_service_event.service_ref.original_network_id = f_iris_mpl_data_service.onid;
            data_service_event.service_ref.transport_stream_id = f_iris_mpl_data_service.tsid;
            data_service_event.service_ref.service_id = f_iris_mpl_data_service.sid;

            f_iris_mpl_data_service.fp_event_listener ( &data_service_event );
        }
        else if (f_iris_mpl_data_service.fp_event_listener)
        {
            for(loop_count = 0; loop_count<p_scd_service_info->num_of_ele_streams;loop_count++)
            {
                data_component[loop_count].es_pid = p_scd_service_info->es_info[loop_count].es_pid;
                data_component[loop_count].stream_type = p_scd_service_info->es_info[loop_count].es_type;
                data_component[loop_count].p_user_data = NULL;
                data_component[loop_count].user_data_length = 0;
            }

            data_service_pmt.p_components = (IRIS_MPL_PMT_COMPONENT_LIST*)&data_component;
            data_service_pmt.num_components = p_scd_service_info->num_of_ele_streams;

            if(p_scd_service_info->is_pmt_update == FALSE)
            {
                data_service_event.event_type   = E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED;
            }
            else
            {
                data_service_event.event_type   = E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_INFO_UPDATE;
            }

            data_service_event.service_tag  = p_scd_service_info->m_xconnection;
            data_service_event.p_pmt        = &data_service_pmt;
            data_service_event.service_ref.original_network_id = f_iris_mpl_data_service.onid;
            data_service_event.service_ref.transport_stream_id = f_iris_mpl_data_service.tsid;
            data_service_event.service_ref.service_id = f_iris_mpl_data_service.sid;

            IRIS_LOG_INFO(("Notifying ASDM with %d num of streams",p_scd_service_info->num_of_ele_streams));

            f_iris_mpl_data_service.fp_event_listener ( &data_service_event );

        }
    }
    return IRIS_MPL_STATUS_OK;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_NotifySCDServiceStop
 *****************************************************************************/
 /*!
 *  \brief         Notify about scd service stop
 *
 *
 *
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_DATA_NotifySCDServiceStop(IRIS_MPL_TAG service_tag,
                                                const char* p_stop_reason_str)
{

    IRIS_MPL_DATA_SERVICE_EVENT      data_service_event = { 0 };

    /* Notify Live event stop only if it is not stopped before */
    if (f_iris_mpl_data_service.fp_event_listener)
    {
        data_service_event.event_type   = E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP;
        data_service_event.service_tag  = service_tag;
        data_service_event.service_ref.original_network_id = f_iris_mpl_data_service.onid;
        data_service_event.service_ref.transport_stream_id = f_iris_mpl_data_service.tsid;
        data_service_event.service_ref.service_id = f_iris_mpl_data_service.sid;
        data_service_event.p_stop_reason_str = p_stop_reason_str;

        IRIS_LOG_MIL(("IRIS_MPL_DATA_NotifySCDServiceStop %d",service_tag ));

        f_iris_mpl_data_service.fp_event_listener ( &data_service_event );
    }

    return IRIS_MPL_STATUS_OK;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
/*---------------------------------------------------------------------------*/
static char* IrisMplData_ProcessStatusToStr(
                                E_IRIS_MPL_DATA_PROCESS_STATUS process_status)
{
    switch (process_status)
    {
        case E_IRIS_MPL_DATA_PROCESS_STATUS_UNDEF:
            return "UNDEF";
        case E_IRIS_MPL_DATA_PROCESS_STATUS_OK:
            return "OK";
        case E_IRIS_MPL_DATA_PROCESS_STATUS_PID_NOT_FOUND:
            return "PID_NOT_FOUND";
        case E_IRIS_MPL_DATA_PROCESS_STATUS_PES_ERROR:
            return "PES_ERROR";
        case E_IRIS_MPL_DATA_PROCESS_STATUS_PAYLOAD_DATA_ERROR:
            return "PAYLOAD_DATA_ERROR";
        case E_IRIS_MPL_DATA_PROCESS_STATUS_MPEG_PES_HANDLER_ERROR:
            return "MPEG_PES_HANDLER_ERROR";
        case E_IRIS_MPL_DATA_PROCESS_STATUS_LAST:
            return "LAST";
    }

    return "UNKNOWN";
}
#endif

