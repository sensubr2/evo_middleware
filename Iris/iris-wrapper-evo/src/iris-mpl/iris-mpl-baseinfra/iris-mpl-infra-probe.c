/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iris-sdk
*  Task/Module Name    :  iris-mpl-probe
*  File Name           :  iris-mpl-infra-probe.c
*  Author              :
*  Originated          :
*  Description         :  This layer is useful to capture or get probe/basic logging
*                         information from the middleware components
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

/* Internal dependencies */
#include "iris-mpl-infra-probe-impl.h"
#include "iris-mpl-live-impl.h"
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "iris-data-impl.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* brief Active segment id for logging */
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_IMPL_logging_id

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* brief store client's function pointer to notify mpl probe messages*/
static IRIS_MPL_PROBE_MsgListener f_iris_mpl_probe_data_listener = NULL;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
IRIS_MPL_STATUS iris_mpl_probe_GetCurrentLiveStreamInfo(IRIS_MPL_PROBE_LIVE_STREAM_INFO* p_live_stream_info);

/* ========================================================================= */
/*                             LOCAL FUNCTIONS                               */
/* ========================================================================= */

IRIS_MPL_STATUS iris_mpl_probe_GetCurrentLiveStreamInfo(IRIS_MPL_PROBE_LIVE_STREAM_INFO* p_live_stream_info)
{
    IRIS_MPL_STATUS mpl_status = IRIS_MPL_STATUS_INVALID_PARAM;
    IRIS_MPL_LIVE_STREAM_INFO live_stream_info = {0};

    if(IRIS_IMPL_STATUS_OK == IRIS_MPL_LIVE_IMPL_GetCurrentLiveStreamInfo(&live_stream_info))
    {
        p_live_stream_info->video_encoding_type     = live_stream_info.video_encoding_type;
        p_live_stream_info->audio_encoding_type     = live_stream_info.audio_encoding_type;
        p_live_stream_info->audio_pid               = live_stream_info.audio_pid;
        p_live_stream_info->video_pid               = live_stream_info.video_pid;
        p_live_stream_info->pcr_pid                 = live_stream_info.pcr_pid;
        p_live_stream_info->onid                    = live_stream_info.onid;
        p_live_stream_info->tsid                    = live_stream_info.tsid;
        p_live_stream_info->sid                     = live_stream_info.sid;
        p_live_stream_info->is_service_in_cwt       = live_stream_info.is_service_in_cwt;
        p_live_stream_info->player_operation_mode   = (E_IRIS_MPL_PROBE_LIVE_OPERATION_MODE)live_stream_info.player_operation_mode;
        p_live_stream_info->audio_comp_state        = live_stream_info.audio_comp_state;
        p_live_stream_info->video_comp_state        = live_stream_info.video_comp_state;
        p_live_stream_info->video_stream_type       = live_stream_info.video_stream_type;
        p_live_stream_info->audio_stream_type       = live_stream_info.audio_stream_type;
        p_live_stream_info->aspect_ratio            = live_stream_info.aspect_ratio;
        p_live_stream_info->resolution              = live_stream_info.resolution;
        p_live_stream_info->iris_dynamic_val        = live_stream_info.iris_dynamic_val;
        p_live_stream_info->isirisenabled           = live_stream_info.isirisenabled;
        mpl_status = IRIS_MPL_STATUS_OK;
    }

    return mpl_status;
}

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
void IRIS_MPL_PROBE_NotifyProbeData(IRIS_MPL_PROBE_EVENT event, IRIS_MPL_PROBE_DATA* probe_data)
{
    /*Check if Data is Valid*/
    if((IRIS_MPL_PROBE_IS_EVENT_VALID(event)) && (probe_data != NULL))
    {
        /*Notify Probe Data to listener*/
        if(f_iris_mpl_probe_data_listener != NULL)
        {
            IRIS_LOG_INFO(("Notifying MPL probe event[%u] data through reg listener[%p]", event, f_iris_mpl_probe_data_listener));
            f_iris_mpl_probe_data_listener(event, probe_data);
        }
    }

    return;
}

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_PROBE_SetProbeMsgListener(IRIS_MPL_PROBE_MsgListener probe_data_cb)
{
    IRIS_LOG_DECLARE_FUNC("IRIS_MPL_PROBE_SetProbeMsgListener");
    IRIS_LOG_MIL(("Set MPL Probe Msg Listener curr[%p] prev[%p]", probe_data_cb, f_iris_mpl_probe_data_listener));

    /*Store Client's Listener*/
    f_iris_mpl_probe_data_listener = probe_data_cb;

    return IRIS_MPL_STATUS_OK;
}

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_PROBE_GetProbeData(IRIS_MPL_PROBE_EVENT event, IRIS_MPL_PROBE_DATA* probe_data)
{
    IRIS_MPL_STATUS mpl_status = IRIS_MPL_STATUS_INVALID_PARAM;

    IRIS_LOG_DECLARE_FUNC("IRIS_MPL_PROBE_GetProbeData");
    IRIS_LOG_PARAMS(("event[%u] probe_data[%p]", event, probe_data));

    /*Safe check the parameters*/
    IRIS_XERR_GO(IRIS_MPL_PROBE_IS_EVENT_VALID(event));
    IRIS_XERR_GO((probe_data != NULL));

    switch(event)
    {
        case E_IRIS_MPL_PROBE_EVENT_LIVE_STREAM_INFO:
            mpl_status = iris_mpl_probe_GetCurrentLiveStreamInfo(&probe_data->live_stream_info);
            break;

        case E_IRIS_MPL_PROBE_EVENT_TUNED_DATA_SERV_INFO:
            mpl_status = IRIS_DATA_IMPL_GetTunedServiceProbeInfo(&probe_data->data_serv_info);
            break;

        case E_IRIS_MPL_PROBE_EVENT_CURRENT_DISPLAY_PTS:
            probe_data->curr_display_pts_64 = IRIS_MPL_LIVE_IMPL_GetCurrentVideoDisplayPTS ();
            mpl_status = IRIS_MPL_STATUS_OK;
            break;

        default:
            IRIS_LOG_WARN(("Event[%u] not handled..!!", event));
            break;
    }

EXIT_POINT:
    return mpl_status;
}
