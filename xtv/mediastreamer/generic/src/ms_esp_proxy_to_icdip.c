/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/** @addtogroup ms_esp_proxy_to_icdip ms_esp_proxy_to_icdip
 * @{
 */
/**
 *
 * @file   ms_esp_proxy_to_icdip.c
 * @author Keren Tal
 * @date   Mon Apr  4 10:18:08 2011
 *
 * @brief  Proxy to ES Processor device API, using iCDIP (Evolution cdi_proxy).
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/ms_esp_proxy_to_mpm.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_esp_proxy.h"
#include "ms_xdebug.h"
#include "ms_types.h"
#include "type.h"
#include "hditype.h"
#include "drvesprocessor.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ESP_PROXY_FILE_ID, "ICDIP_MS_ESP_PROXY");

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
/*===========================================================================*/
int ESP_PROXY_ESPProcessUntil(XCONNECTION               connection_handle,
			      XBOOL                     has_video,
			      XBOOL                     has_audio,
			      const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPProcessUntil");

    SHIM_ESPROCESSOR_TRIGGER trigger;
    int                retval = OK;
    int                res    = 0;

    trigger.triggerPTS.high = XI64Hi(&(p_trigger_data->trigger_pts));
    trigger.triggerPTS.low = XI64Low(&(p_trigger_data->trigger_pts));
    trigger.triggerPTSTolerance = p_trigger_data->pts_tolerance;

    trigger.notificationID = p_trigger_data->notification_id;
    trigger.callback       = p_trigger_data->p_notification_func;
    trigger.triggerType    = SHIM_ESPROCESSOR_TRIGGER_TYPE_UNDEF;

    switch(p_trigger_data->type)
    {
        case MS_ESP_PROXY_TRIGGER_TYPE_PTS:
            trigger.triggerType = SHIM_ESPROCESSOR_TRIGGER_TYPE_PTS;
            break;
        case MS_ESP_PROXY_TRIGGER_TYPE_DISCONTINUITY:
            trigger.triggerType = SHIM_ESPROCESSOR_TRIGGER_TYPE_SPLICE_DISCONTINUITY;
            break;
        case MS_ESP_PROXY_TRIGGER_TYPE_IMMEDIATE:
            trigger.triggerType = SHIM_ESPROCESSOR_TRIGGER_TYPE_IMMEDIATE;
            break;
        case MS_ESP_PROXY_TRIGGER_TYPE_INVALID:
        case MS_ESP_PROXY_TRIGGER_TYPE_LAST:
            XDEBUG_ERR1_0("ESPProcessUntil trigger type invalid!");
            XERR_RAISE(res, -2);
            break;
    }
    if (has_video)
    {
        retval = SHIM_ESProcessor_ProcessUntil(connection_handle,
                      SHIM_ESPROCESSOR_PES_TYPE_VIDEO,
                      trigger);
        if( retval != OK)
        {
            XDEBUG_ERR1_0("Failed to call SHIM_ESProcessor_ProcessUntil on video");
            XERR_RAISE(res, -1);
        }
    }
    if (has_audio)
    {
        retval = SHIM_ESProcessor_ProcessUntil(connection_handle,
                      SHIM_ESPROCESSOR_PES_TYPE_AUDIO,
                      trigger);
        if( retval != OK)
        {
            XDEBUG_ERR1_0("Failed to call SHIM_ESProcessor_ProcessUntil on audio");
            XERR_RAISE(res, -1);
        }
    }
XDEBUG_EXIT_POINT:
    return res;
}

/*===========================================================================*/
int ESP_PROXY_ESPProcessFrom(XCONNECTION               connection_handle,
			     XBOOL                     has_video,
			     XBOOL                     has_audio,
			     const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPProcessFrom");

    SHIM_ESPROCESSOR_TRIGGER trigger;
    int                retval = OK;
    int                res    = 0;

    trigger.triggerPTS.high = XI64Hi(&(p_trigger_data->trigger_pts));
    trigger.triggerPTS.low = XI64Low(&(p_trigger_data->trigger_pts));
    trigger.triggerPTSTolerance = p_trigger_data->pts_tolerance;

    trigger.notificationID = p_trigger_data->notification_id;
    trigger.callback = p_trigger_data->p_notification_func;
    trigger.triggerType = SHIM_ESPROCESSOR_TRIGGER_TYPE_UNDEF;

    switch(p_trigger_data->type)
    {
        case MS_ESP_PROXY_TRIGGER_TYPE_PTS:
            trigger.triggerType = SHIM_ESPROCESSOR_TRIGGER_TYPE_PTS;
            break;
        case MS_ESP_PROXY_TRIGGER_TYPE_DISCONTINUITY:
            trigger.triggerType = SHIM_ESPROCESSOR_TRIGGER_TYPE_SPLICE_DISCONTINUITY;
            break;
        case MS_ESP_PROXY_TRIGGER_TYPE_IMMEDIATE:
            trigger.triggerType = SHIM_ESPROCESSOR_TRIGGER_TYPE_IMMEDIATE;
            MS_ASSERT_ZERO("Why do we use process from immediate? Does the state machine "
                   "in ESP filter supports it already?");
            break;
        case MS_ESP_PROXY_TRIGGER_TYPE_INVALID:
        case MS_ESP_PROXY_TRIGGER_TYPE_LAST:
            XDEBUG_ERR1_0("ESPProcessFrom trigger type invalid!");
            XERR_RAISE(res, -2);
            break;
    }
    if (has_video)
    {
        retval = SHIM_ESProcessor_ProcessFrom(connection_handle,
                      SHIM_ESPROCESSOR_PES_TYPE_VIDEO,
                      trigger);
        if( retval != OK)
        {
            XDEBUG_ERR1_0("Failed to call SHIM_ESProcessor_ProcessFrom on video");
            XERR_RAISE(res, -1);
        }
    }
    if (has_audio)
    {
        retval = SHIM_ESProcessor_ProcessFrom(connection_handle,
                      SHIM_ESPROCESSOR_PES_TYPE_AUDIO,
                      trigger);
        if( retval != OK)
        {
            XDEBUG_ERR1_0("Failed to call SHIM_ESProcessor_ProcessFrom on audio");
            XERR_RAISE(res, -1);
        }
    }
XDEBUG_EXIT_POINT:
        return res;
}

/*===========================================================================*/
int ESP_PROXY_ESPSelectSource(XCONNECTION connection_handle,
			      XBOOL        has_video,
			      XBOOL        has_audio)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPSelectSource");

    int                retval = OK;
    int                res    = 0;

    if (has_video)
    {
        retval = SHIM_ESProcessor_SelectSource(
                          connection_handle,
                          SHIM_ESPROCESSOR_PES_TYPE_VIDEO);
        if( retval != OK)
        {
            XDEBUG_ERR1_0("Failed to call SHIM_ESProcessor_SelectSource on video");
            XERR_RAISE(res, -1);
        }
    }
    if (has_audio)
    {
         retval = SHIM_ESProcessor_SelectSource(
                           connection_handle,
                           SHIM_ESPROCESSOR_PES_TYPE_AUDIO);
        if( retval != OK)
        {
            XDEBUG_ERR1_0("Failed to call SHIM_ESProcessor_SelectSource on audio");
            XERR_RAISE(res, -1);
        }
    }

XDEBUG_EXIT_POINT:
    return res;

}

/*===========================================================================*/
int ESP_PROXY_ESPReset(XCONNECTION connection_handle,
		       XBOOL        has_video,
		       XBOOL        has_audio)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPReset");
    int                retval = OK;
    int                res = 0;

    if (has_video)
    {
        retval = SHIM_ESProcessor_ResetSource(
                          connection_handle,
                          SHIM_ESPROCESSOR_PES_TYPE_VIDEO,
                          FALSE);
        if( retval != OK)
        {
            XDEBUG_ERR1_0("Failed to call SHIM_ESProcessor_Reset on video");
            XERR_RAISE(res, -1);
        }
    }
    if (has_audio)
    {
        retval = SHIM_ESProcessor_ResetSource(
                           connection_handle,
                           SHIM_ESPROCESSOR_PES_TYPE_AUDIO,
                           FALSE);
        if( retval != OK)
        {
            XDEBUG_ERR1_0("Failed to call SHIM_ESProcessor_Reset on audio");
            XERR_RAISE(res, -1);
        }
    }

XDEBUG_EXIT_POINT:
    return res;
}

/*===========================================================================*/
int ESP_PROXY_MPMNotifyOffset(XCONNECTION connection_handle,
			      XI64  offset)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifyOffset");
    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0;
}

int ESP_PROXY_MPMNotifySubstitutionComplete(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifySubstitutionComplete");
    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0 ;
}

int ESP_PROXY_MPMNotifySubstitutionAborted(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifySubstitutionAborted");
    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0 ;
}

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/*****************************************************************************/
/* @}         /* End of Private Functions                                     */
/*****************************************************************************/

/** @} end addtogroup ms_esp_proxy_to_icdip
 */
