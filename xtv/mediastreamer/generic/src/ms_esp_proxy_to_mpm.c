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

/** @addtogroup ms_esp_proxy_to_mpm ms_esp_proxy_to_mpm
 * @{
 */
/**
 * 
 * @file   ms_esp_proxy_to_mpm.c
 * @author Keren Tal
 * @date   Mon Apr  4 10:18:08 2011
 * 
 * @brief  Proxy to ES Processor device API, using MPM.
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
#include "mpm_device.h"
#include "mpm_stc.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ESP_PROXY_FILE_ID, "MPM_MS_ESP_PROXY");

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
    MPM_ES_PROCESSOR_TRIGGER trigger;
    SYSTEM_STATUS            sysStatus;
    int                      res = 0;

    trigger.triggerPTS.high = XI64Hi(&(p_trigger_data->trigger_pts));
    trigger.triggerPTS.low = XI64Low(&(p_trigger_data->trigger_pts));
    trigger.triggerPTSTolerance = p_trigger_data->pts_tolerance;

    trigger.notificationID = p_trigger_data->notification_id;
    trigger.callback = p_trigger_data->p_notification_func;
    trigger.triggerType = MPM_ES_PROCESSOR_TRIGGER_TYPE_UNDEF; /* to prevent KW error: in case p_trigger_data->type is a garbage - no suitable case will be found in the next switch */

    switch(p_trigger_data->type)
    {
	case MS_ESP_PROXY_TRIGGER_TYPE_PTS:
	    trigger.triggerType = MPM_ES_PROCESSOR_TRIGGER_TYPE_PTS;
	    break;
	case MS_ESP_PROXY_TRIGGER_TYPE_DISCONTINUITY:
	    trigger.triggerType = MPM_ES_PROCESSOR_TRIGGER_TYPE_SPLICE_DISCONTINUITY;
	    break;
	case MS_ESP_PROXY_TRIGGER_TYPE_IMMEDIATE:
	    trigger.triggerType = MPM_ES_PROCESSOR_TRIGGER_TYPE_IMMEDIATE;
	    break;
	case MS_ESP_PROXY_TRIGGER_TYPE_INVALID:
	case MS_ESP_PROXY_TRIGGER_TYPE_LAST:
	    XDEBUG_ERR1_0("ESPProcessUntil trigger type invalid!");
	    XERR_RAISE(res, -2);
	    break;
    }
    if (has_video)
    {
	sysStatus = MPM_DEVICE_ProcessUntil(connection_handle,
					    MPM_DEVICE_DECODE_VIDEO_ES_PROCESSOR,
					    trigger);
	if(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    XDEBUG_ERR1_0("Failed to call MPM_DEVICE_ProcessUntil on video");
	    XERR_RAISE(res, -1);
	}
    }
    if (has_audio)
    {
	sysStatus = MPM_DEVICE_ProcessUntil(connection_handle,
					    MPM_DEVICE_DECODE_AUDIO_ES_PROCESSOR,
					    trigger);
	if(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    XDEBUG_ERR1_0("Failed to call MPM_DEVICE_ProcessUntil on audio");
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
    MPM_ES_PROCESSOR_TRIGGER trigger;
    SYSTEM_STATUS            sysStatus;
    int                      res = 0;

    trigger.triggerPTS.high = XI64Hi(&(p_trigger_data->trigger_pts));
    trigger.triggerPTS.low = XI64Low(&(p_trigger_data->trigger_pts));
    trigger.triggerPTSTolerance = p_trigger_data->pts_tolerance;

    trigger.notificationID = p_trigger_data->notification_id;
    trigger.callback = p_trigger_data->p_notification_func;
    trigger.triggerType = MPM_ES_PROCESSOR_TRIGGER_TYPE_UNDEF; /* to prevent KW error: in case p_trigger_data->type is a garbage - no suitable case will be found in the next switch */

    switch(p_trigger_data->type)
    {
	case MS_ESP_PROXY_TRIGGER_TYPE_PTS:
	    trigger.triggerType = MPM_ES_PROCESSOR_TRIGGER_TYPE_PTS;
	    break;
	case MS_ESP_PROXY_TRIGGER_TYPE_DISCONTINUITY:
	    trigger.triggerType = MPM_ES_PROCESSOR_TRIGGER_TYPE_SPLICE_DISCONTINUITY;
	    break;
	case MS_ESP_PROXY_TRIGGER_TYPE_IMMEDIATE:
	    trigger.triggerType = MPM_ES_PROCESSOR_TRIGGER_TYPE_IMMEDIATE;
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
	sysStatus = MPM_DEVICE_ProcessFrom(connection_handle,
					   MPM_DEVICE_DECODE_VIDEO_ES_PROCESSOR,
					   trigger);
	if(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    XDEBUG_ERR1_0("Failed to call MPM_DEVICE_ProcessFrom on video");
	    XERR_RAISE(res, -1);
	}
    }
    if (has_audio)
    {
	sysStatus = MPM_DEVICE_ProcessFrom(connection_handle,
					   MPM_DEVICE_DECODE_AUDIO_ES_PROCESSOR,
					   trigger);
	if(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    XDEBUG_ERR1_0("Failed to call MPM_DEVICE_ProcessFrom on audio");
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
    SYSTEM_STATUS            sysStatus;
    int                      res = 0;

    if (has_video)
    {
 	sysStatus = MPM_DEVICE_SelectSourceConnection(
	    connection_handle,
	    MPM_DEVICE_DECODE_VIDEO_ES_PROCESSOR);
	if (MPM_STATUS_NO_DEVICE == sysStatus)
	{
		XDEBUG_WARN1_0("No video ES processor - It is fine if you don't run Dynamic");
		res = 0;
	}
	else if(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    XDEBUG_ERR1_0("Failed to call MPM_DEVICE_SelectSourceConnection on video");
	    XERR_RAISE(res, -1);
	}
	else
	{
	    /* system status is OK*. nothing to ne done */
	}
    }
    if (has_audio)
    {
 	sysStatus = MPM_DEVICE_SelectSourceConnection(
	    connection_handle,
	    MPM_DEVICE_DECODE_AUDIO_ES_PROCESSOR);
	if (MPM_STATUS_NO_DEVICE == sysStatus)
	{
		XDEBUG_WARN1_0("No video ES processor - It is fine if you don't run Dynamic");
			res = 0;
	}
	else if(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    XDEBUG_ERR1_0("Failed to call MPM_DEVICE_SelectSourceConnection on audio");
	    XERR_RAISE(res, -1);
	}
	else
	{
	    /* system status is OK*. nothing to ne done */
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
    SYSTEM_STATUS            sysStatus;
    int                      res = 0;

    if (has_video)
    {
	/* KTAL @tbd will that be the API name? */
 	sysStatus = MPM_DEVICE_ResetESProcessor(
	    connection_handle,
	    MPM_DEVICE_DECODE_VIDEO_ES_PROCESSOR);
	if(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    XDEBUG_ERR1_0("Failed to call MPM_DEVICE_ResetESProcessor on video");
	    XERR_RAISE(res, -1);
	}
    }
    if (has_audio)
    {
	/* KTAL @tbd will that be the API name? */
 	sysStatus = MPM_DEVICE_ResetESProcessor(
	    connection_handle,
	    MPM_DEVICE_DECODE_AUDIO_ES_PROCESSOR);
	if(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    XDEBUG_ERR1_0("Failed to call MPM_DEVICE_ResetESProcessor on audio");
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

    int           ret_val = -1; 
    XLONG	  high = 0;
    XULONG        low = 0;

    ClockValue    clock_value ;
    SYSTEM_STATUS sysStatus;

    XI64GetLong(&offset, &high, &low);
    clock_value.high = high;
    clock_value.low = low;

    sysStatus = MPM_STC_SetPtsOffset(connection_handle,
				     clock_value);

    if(!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ERR1_0("Failed to call MPM_STC_SetPtsOffset");
	XERR_RAISE(ret_val, -1);
    }

    ret_val = 0 ; 
XDEBUG_EXIT_POINT:
    return ret_val ; 
}

/*===========================================================================*/
int ESP_PROXY_MPMNotifySubstitutionComplete(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifySubstitutionComplete");

    int           ret_val = -1; 
    SYSTEM_STATUS sysStatus;
    sysStatus = MPM_DEVICE_SubstitutionComplete(connection_handle);

    if(!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ERR1_0("Failed to call MPM_DEVICE_SubstitutionComplete");
	XERR_RAISE(ret_val, -1);
    }

    ret_val = 0 ; 
XDEBUG_EXIT_POINT:
    return ret_val ; 
}
/*===========================================================================*/
int ESP_PROXY_MPMNotifySubstitutionAborted(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifySubstitutionAborted");

    int           ret_val = -1; 
    SYSTEM_STATUS sysStatus;
    sysStatus = MPM_DEVICE_SubstitutionAborted(connection_handle);

    if(!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ERR1_0("Failed to call MPM_DEVICE_SubstitutionAborted");
	XERR_RAISE(ret_val, -1);
    }

    ret_val = 0 ; 
XDEBUG_EXIT_POINT:
    return ret_val ; 
}



/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup ms_esp_proxy_to_mpm
 */
