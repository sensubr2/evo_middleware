/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  HDI2CDI - XTV
*  Task/Module Name    :  HDI to Media Streamer
*  File Name           :  ms_stubs.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  25 October 05
*
*  Description         :  Media Streamer Stubs
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:14:00  $
*
******************************************************************************/


/*
    ULive02085192 - CLONE of 1954086:[SHIM] API Get Position from position origin

*/

#include <string.h>
#include <stdio.h>

#include "type.h" 
#include "xtvtypes.h"
#include "ucos.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "hdievent.h"
#include "ms.h"
#include "shim_ip.h"
#include "shim_mswrapper.h"
#ifdef HDI_TT
#include "hdicicam.h"
#include "hdiosd.h"
#endif
#ifdef USE_XINIT
#include "xinit.h"
#endif

#ifdef MS_STUBS_INCLUDE /* If mediastreamer is not used then enable this macro.*/

/*******************************************************************************
 *      EXTERNALS
 *******************************************************************************/
const char *MS_StatusToString( MS_STATUS ms_status);


/*******************************************************************************
 *      LOCAL LABELS AND VARIABLES
 *******************************************************************************/

MSNFY_State MS_Notify_State;
MSNFY_ItemEvent MS_Notify_ItemEvent;
MSNFY_Position MS_Notify_Position;
MSNFY_EOF MS_Notify_EOF;
MSNFY_PrivateData MS_Notify_PrivateData; 
MSNFY_Speed MS_Notify_Speed;
MSNFY_FramesAdvanced MS_Notify_FramesAdvanced;
MSNFY_XConInfo MS_Notify_XConInfo; 

/* dummy EDT (event definition table - DirecTV) just to allow playback to run */
XUCHAR edt_data[] =
{
    0x00, /* table_id */
    0x00, 0x4a, /* table_length = 74 */
    0x00, /* version_number */
    0x00, 0x00, 0x19, 0x98, /* channel_object_id (or service_id ) */
    0x00, /* frequency_index (or tranport_stream_id) */
    0x00, 0x00, /* network_id (or original_network_id) */

    0x00, 0x20, /* event info length = 32 */

    0x00,   /* Descriptor tag = EVENT_DEF_APG_EVENT_REF_DESCRIPTOR_TAG */
    0x00, 0x0a, /* Descriptor length = 10 */
    0x00, 0x00, 0x19, 0x9a,  /* Program_object_id (or event_id) */
    0xff, /* Event Index */
    0x30, 0x87, 0x93, 0xfd, /* Start time*/
    0x00, /* CGMS */

    0x01, /* Descriptor tag = EVENT_DEF_CA_DIMENSION_RATINGS_TAG */
    0x00, 0x10, /* Descriptor length = 16 */
    0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00,  /* Dimensions */
    0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x02,

    0x02, /* stream_type = MPEG_2_VIDEO */
    0x00, 0x82, /* SCID (or PID) */
    0x00, 0x00, /* es_info_length = 0 */

    0x04, /* stream_type = MPEG_2_AUDIO */
    0x00, 0x83, /* SCID (or PID) */
    0x00, 0x16, /* es_info_length = 22 */  
  
    0x03, /* Descriptor tag = EVENT_DEF_AUDIO_DESCRIPTOR_TAG */
    0x00, 0x13, /* Descriptor length = 19 */
    0x65, 0x6e, 0x67, /* language = "eng" (3 bytes) */
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* service_label (16 bytes)*/ 
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};


/*******************************************************************************
 *      FUNCTIONS
 *******************************************************************************/

MS_STATUS MS_Init(void) 
{
    return MS_STATUS_OK;
}

MS_STATUS MS_StoreRecordingPrivateData (XCONNECTION	   xcon,
						XULONG             size,
						const void         *data)
{
    return MS_STATUS_OK;
}
void MS_OpenItem(XCONNECTION     	 xcon,
			 MS_XCON_TYPE    	 xcon_type,
			 const char       	*item_ext_info)
{
	return ;/*MS_STATUS_OK;*/
}

void MS_PrepareItem(XCONNECTION     xcon, const char *item_ext_info)
{
#if 0
    if (xcon == MS_XCON_TYPE_LOCAL_PLAYBACK)
    {
        /* Notify dummy event information (or PMT in DVB world) with packet number = 0 */
        MS_Notify_PrivateData(xcon, 0, 0, sizeof(edt_data), edt_data);
    }
#endif
    MS_Notify_State(xcon, MS_STATUS_OK, MS_ITEM_PREPARED);
}

void MS_RunItem (XCONNECTION xcon)
{
    MS_Notify_State(xcon, MS_STATUS_OK, MS_ITEM_RUNNING);
}


MS_STATUS MS_SetVirtualBoundaries (XCONNECTION xconn, XULONG	start_time, XULONG end_time)
{
	return MS_STATUS_OK;
}

MS_STATUS MS_ItemControlComponent (XCONNECTION         xcon,
					   XBOOL               isEnabled,
					   MS_COMPONENT_TYPE   component)
{
    return MS_STATUS_OK;
}

void MS_CloseItem(XCONNECTION  xcon)
{
    MS_Notify_State(xcon, MS_STATUS_OK, MS_ITEM_CLOSED);
}
void MS_SetSpeed(XCONNECTION xcon, XLONG speed)
{
    MS_Notify_Speed(xcon, XTRUE, MS_STATUS_OK, speed);
}

void MS_SetPosition(XCONNECTION xcon, MS_POSITION position)
{
    MS_Notify_Position(xcon, XTRUE, MS_STATUS_OK, 0);
}

void MS_TriggerRefreshStream(XCONNECTION xcon, MS_COMPONENT_TYPE comp_type)
{
}

void MS_GetPosition(XCONNECTION xcon)
{
    MS_Notify_Position(xcon, XTRUE, MS_STATUS_OK, 0);
}

void MS_AdvanceFrames(XCONNECTION xcon,
                      XBOOL isForward,
                      XULONG numberOfFrames)
{
    MS_Notify_FramesAdvanced(xcon, MS_STATUS_OK);
}

MS_STATUS MS_RegisterNfyState(MSNFY_State func)
{
    MS_Notify_State = func;
    return MS_STATUS_OK;
}

MS_STATUS MS_RegisterNfyItemEvent(MSNFY_ItemEvent   func)
{
	MS_Notify_ItemEvent= func;
	return MS_STATUS_OK;
}
MS_STATUS MS_RegisterNfyPosition(MSNFY_Position func)
{
    MS_Notify_Position = func;
    return MS_STATUS_OK;
}

MS_STATUS MS_RegisterNfyEOF(MSNFY_EOF func)
{
    MS_Notify_EOF = func;
    return MS_STATUS_OK;
}

MS_STATUS MS_RegisterNfyPrivateData(MSNFY_PrivateData func)
{
    MS_Notify_PrivateData = func;
    return MS_STATUS_OK;
}

MS_STATUS MS_RegisterNfySpeed(MSNFY_Speed func)
{
    MS_Notify_Speed = func;
    return MS_STATUS_OK;
}

MS_STATUS MS_RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func)
{
    MS_Notify_FramesAdvanced = func;
    return MS_STATUS_OK;
}


/* NSG - ADDED THE STUBS BELIOW FOR METRO */

MS_STATUS MS_RegisterNfyXConInfo(MSNFY_XConInfo  func)
{
    MS_Notify_XConInfo = func;
    return MS_STATUS_OK;
}

void MS_GetXConInfo(XCONNECTION  xcon)
{
    XCONNECTION tempxcon;

    tempxcon = xcon;
/*     PDdbg_msg("DEBUG: GONE INTO MS_GetXConInfo Stub - Shouldn't be here only called on PVR"); */
    
}
    
const char *MS_StatusToString( MS_STATUS ms_status)
{
   return "Illegal MS_STATUS";
}

MS_STATUS MS_RegisterNfyControlComponent(MSNFY_ControlComponent func)
{
    return MS_STATUS_OK;
}

#ifdef CDI_ISSUE_10_SUPPORT
MS_STATUS MS_ItemConfigComponentEx (
    XCONNECTION                                            xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE                             component,
    MS_COMPONENT_PARAMS_BAG              *p_component_params_bag)
{
    return MS_STATUS_OK;
}
#else
MS_STATUS MS_ItemConfigComponent (
    XCONNECTION        	              xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE  	              component,
    MS_COMPONENT_ENCODING_TYPE        encType)
{
    return MS_STATUS_OK;
}
#endif

void MS_StopItem(XCONNECTION	xcon)
{
    /* Nothing to return here. */
}
MS_STATUS MS_RegisterNfyConfigComponent(MSNFY_ConfigComponent func)
{
    return MS_STATUS_OK;
}
MS_STATUS MS_RegisterNfySignedPosition(MSNFY_SignedPosition   func)
{
    return MS_STATUS_OK;
}

void MS_GetSignedPosition(XCONNECTION  xcon, MS_REF_POINT ref_point)
{
    return ;
}

MS_STATUS MS_RegisterNfyPmtProcessingComplete(MSNFY_PmtProcessingComplete   func)
{
	return MS_STATUS_OK;
}

MS_STATUS MS_RegisterUserContentComponentsNfy(MSNFY_UserContentComponents   func)
{
	return MS_STATUS_OK;
}

MS_STATUS MS_RegisterUCNewStreamComponentsNfy(MSNFY_UserContentComponents func)
{
    return MS_STATUS_OK;
}

MS_STATUS MS_RegisterNfyDuration(MSNFY_Duration   func)
{
	return MS_STATUS_OK;
}

MS_STATUS MS_GetDuration(XCONNECTION  xcon)
{
	return MS_STATUS_OK;
}

void MS_PmtProcessingComplete(XCONNECTION xcon)
{

}

MS_STATUS MS_RegisterUserContentDashSegTimelineNfy(MSNFY_DashSegTimeline func)
{
	return MS_STATUS_OK;
}

MS_STATUS MS_RegisterDiagnosticInfoNfy(MSNFY_DiagnosticInfo func)
{
    return MS_STATUS_OK;
}

void MS_GetDashSegTime(XCONNECTION  xcon,MS_DASH_SEGMENT_TIMELINE *seg_timeline)
{
}

void MS_GetDiagnosticsInfo(XCONNECTION  xcon,MS_DIAGNOSTICS_INFO *ms_diag_info)
{
}

void MS_SetUCNewPeriodStreamPids(XCONNECTION  xcon,MS_DASH_SET_NEW_PERIOD_STREAM_PIDS *pids_info)
{
    return ;
}

#ifdef USE_XINIT
XSTATUS XINIT_MWXTVServicesEnterRunStage(XINIT_RUN_STAGE run_stage, void *reserved)
{
    return MS_STATUS_OK;
}
#endif

#ifdef HDI_TT
void XI64SetLong(XI64* ptargetf, XLONG high, XULONG low)
{
	/* Nothing doing here this is just stubs.*/
}
XBOOL64	XI64GE(const XI64* ptarget, const XI64* porigin)
{
	/* Nothing doing here this is just stubs.*/
}


#if 0

HDI_STATUS HDICiInit(void)
{
	return OK;
}
HDI_STATUS HDICiHcRelease(USHORT slot_id)
{
	return OK;

}
HDI_STATUS HDICiNotifyCamPmt(UBYTE * pmt, USHORT pmt_length, USHORT slot_id)
{
	return OK;

}
HDI_STATUS HDICiNotifyMmiClosed(UBYTE mmi_id, USHORT slot_id)
{
	return OK;

}
HDI_STATUS HDICiNotifySelect(ULONG appli_id, USHORT slot_id)
{
	return OK;

}
HDI_STATUS HDICiNotifyUserResponse(UBYTE mmi_id, CI_MMI_TYPE mmi_type, CI_MMI_RESPONSE * response, USHORT slot_id)
{
	return OK;

}
HDI_STATUS HDICiRouteSlot(DEVICE_NO tuner_device_id, USHORT slot_id)
{
	return OK;

}

HDI_STATUS HDICiSetOperatingMode(CI_OPERATING_MODE cam_mode)
{
	return OK;

}
HDI_STATUS HDICiStartDescramble(USHORT * pid, UBYTE number_of_pids, USHORT slot_id)
{
	return OK;

}

HDI_STATUS HDICiStopDescramble(USHORT slot_id)
{
	return OK;

}
HDI_STATUS HDICiUnRouteSlot(USHORT slot_id)
{
	return OK;

}


HDI_STATUS COREVideoUserDataTransferredXt(DEVICE_NO decoder,
												 VIDEO_USER_DATA user_field)
{
	return OK;
}

HDI_STATUS CORERequestVideoUserDataTransferXt(DEVICE_NO decoder,
													 VIDEO_USER_DATA user_field,
													 USHORT pict_length,
													 USHORT ud_length,
													 VIDEO_USER_DATA_BUFFER *buffer_params_p)
{
	return OK;
}


 HDI_STATUS HDIGetNonCachedRam(void **non_cached_virt_p,
									 void **non_cached_phys_p,
									 ULONG non_cached_size)
 {
 	return OK;
 }
HDI_STATUS HDIFreeNonCachedRam(void *non_cached_virt_p)
{
	return OK;
}
HDI_STATUS XTVFS_Delete(char *fileName)
{
    return OK;
}

HDI_STATUS XTVFS_Init(void)
{
    return OK;
}

HDI_STATUS XTVFS_Format(char *drive)
{
    return OK;
}

 HDI_STATUS HDIGenerateIRTransmitterCommand (USHORT  carrier_freq,
                                                   BOOLEAN initial_state,
                                                   USHORT  *timing_data_p)
{
	return OK;
}
 #endif
 HDI_STATUS CORESetIEC958AudioDelayLimits(USHORT max_delay)
 {
 	return OK;
}
 HDI_STATUS HDISetTVAspectRatio(TV_ASPECT_RATIOS TV_display)
 {
 	return OK;
 }

#endif
#endif /* MS_STUBS_INCLUDE */
