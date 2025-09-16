/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:  MediaStreamer API implementation.
  Notifications to the client go via a dedicated thread, so as not to
  risk blocking the event_mgr thread. NOTE: The notification for private data
  requires two succesive messages to be written, they are not aggregated with
  the aid of a semaphore since they are both called on the event_mgr thread,
  and it is assumed that there is only ONE EVENT MGR in the system.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

#include "ms_common.hpp"
#include "ms_mor.hpp"

using namespace MSCPP;
extern "C"
{
/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "ms.h"
#include "ms_pdl.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ITEM_FILE_ID, "MS");
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS MS_Init()
{
    XDEBUG_DEFINE_FUNC_INFO("MS_Init");
    XDEBUG_TRACE3_0("In");
    return MS_MOR::Init();
}


PUBFUNC MS_STATUS MS_Term(void)
{
    return MS_MOR::Term();
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_StoreRecordingPrivateData (XCONNECTION	   xcon,
						XULONG             size,
						const void         *data)
{
    return MS_MOR::StoreRecordingPrivateData(xcon,size,data);
}

/*===========================================================================*/
    PUBFUNC MS_STATUS MS_AddPmtToRecordedFile(XCONNECTION  		 xcon,
					      MS_ADD_PMT_TO_STREAM_INFO  	*p_pmt_info,
					      unsigned int 		 frequency_in_milli)

{
    return MS_MOR::AddPmtToRecordedFile(xcon, p_pmt_info, frequency_in_milli);
}

/* item functions */

/*===========================================================================*/
PUBFUNC void MS_OpenItem(XCONNECTION     	 xcon,
			 MS_XCON_TYPE    	 xcon_type,
			 const char       	*item_ext_info)
{
    return MS_MOR::OpenItem(xcon,xcon_type,item_ext_info);
}

/*===========================================================================*/
PUBFUNC void MS_PrepareItem(XCONNECTION     xcon, const char *item_ext_info)
{
    return MS_MOR::PrepareItem(xcon,item_ext_info);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_ItemConfigComponent (
    XCONNECTION        	              xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE  	              component,
    MS_COMPONENT_ENCODING_TYPE        enc_type)
{
    return MS_MOR::ItemConfigComponent(xcon,operation,component,enc_type);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_ItemConfigComponentEx (
    XCONNECTION        	              xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE  	              component,
    MS_COMPONENT_PARAMS_BAG          *p_component_params_bag)
{
    return MS_MOR::ItemConfigComponentEx(xcon,operation,component,p_component_params_bag);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_ItemControlComponent (XCONNECTION         xcon,
					   XBOOL               is_enabled,
					   MS_COMPONENT_TYPE   component)
{
    return MS_MOR::ItemControlComponent(xcon,is_enabled,component);
}


/*===========================================================================*/
PUBFUNC void MS_RunItem (XCONNECTION xcon)
{
    return MS_MOR::RunItem(xcon);
}

/*===========================================================================*/
PUBFUNC void MS_StopItem (XCONNECTION xcon)
{
    return MS_MOR::StopItem(xcon);
}

PUBFUNC void MS_FreeItem(XCONNECTION	xcon, const char *item_ext_info)
{
    return MS_MOR::FreeItem(xcon,item_ext_info);
}

/*===========================================================================*/
PUBFUNC void MS_CloseItem(XCONNECTION  xcon)
{
    return MS_MOR::CloseItem(xcon);
}

/*===========================================================================*/
PUBFUNC void MS_AdvanceFrames(XCONNECTION    xcon,
			      XBOOL          isForward,
			      XULONG         numberOfFrames)
{
    return MS_MOR::AdvanceFrames(xcon,isForward,numberOfFrames);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_CreateItemMonitor(XCONNECTION           xcon,
				       MSNFY_MonitorEvent    callback,
				       MS_MONITOR_REQUEST   *pMonitorRequest,
				       XULONG               *pMonitorId)
{
    return MS_MOR::CreateItemMonitor(xcon,callback,pMonitorRequest,pMonitorId);
}

/*===========================================================================*/
PUBFUNC void MS_StartItemMonitor (XULONG             monitorId)
{
    return MS_MOR::StartItemMonitor(monitorId);
}

/*===========================================================================*/
PUBFUNC void MS_StopItemMonitor (XULONG             monitorId)
{
    return MS_MOR::StopItemMonitor(monitorId);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_DestroyItemMonitor (XULONG             monitorId)
{
    return MS_MOR::DestroyItemMonitor(monitorId);
}

/*===========================================================================*/
PUBFUNC void MS_GetXConInfo(XCONNECTION   xcon)
{
    return MS_MOR::GetXConInfo(xcon);
}

/*===========================================================================*/
PUBFUNC void MS_SetSpeed(XCONNECTION    xcon,
                         XLONG          speed)
{
    return MS_MOR::SetSpeed(xcon,speed);
}


/*===========================================================================*/
PUBFUNC void MS_GetSpeed(XCONNECTION   xcon)
{
    return MS_MOR::GetSpeed(xcon);
}


/*===========================================================================*/
PUBFUNC void MS_SetPosition(XCONNECTION     xcon,
                            MS_POSITION     position)
{
    return MS_MOR::SetPosition(xcon,position);
}


/*===========================================================================*/
PUBFUNC void MS_GetPosition(XCONNECTION  xcon)
{
    return MS_MOR::GetPosition(xcon);
}

/*===========================================================================*/
PUBFUNC void MS_GetDashSegTime(XCONNECTION  xcon,MS_DASH_SEGMENT_TIMELINE *seg_timeline)
{
    return MS_MOR::GetDashSegTime(xcon,seg_timeline);
}
/*===========================================================================*/
PUBFUNC void MS_GetDiagnosticsInfo(XCONNECTION  xcon,MS_DIAGNOSTICS_INFO *ms_diag_info)
{
    return MS_MOR::GetDiagnosticsInfo(xcon,ms_diag_info);
}
/*===========================================================================*/
PUBFUNC void MS_SetUCNewPeriodStreamPids(XCONNECTION  xcon,MS_DASH_SET_NEW_PERIOD_STREAM_PIDS *pids_info)
{
    return MS_MOR::SetUCNewPeriodStreamPids(xcon,pids_info);
}
/*===========================================================================*/
PUBFUNC void MS_GetSignedPosition(XCONNECTION  xcon, MS_REF_POINT ref_point)
{
    return MS_MOR::GetPosition(xcon, ref_point);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_GetDuration(XCONNECTION  xcon)
{
    return MS_MOR::GetDuration(xcon);
}
/*===========================================================================*/
PUBFUNC void MS_GetFileTransferInfo(XCONNECTION                 xcon,
				    MS_FILE_TRANSFER_INFO_TYPE  request_type)
{
    return MS_MOR::GetFileTransferInfo(xcon,request_type);
}

/*===========================================================================*/
PUBFUNC void MS_SetBitrate(XCONNECTION  xcon,
			   XULONG      	sample_interval_window,
			   XULONG  	bps_bitrate,
			   XULONG       granularity_quantum)
{
    return MS_MOR::SetBitrate(xcon,sample_interval_window,bps_bitrate,granularity_quantum);
}

/*===========================================================================*/
PUBFUNC void MS_GetBitrate(XCONNECTION     xcon)
{
    return MS_MOR::GetBitrate(xcon);
}

/*---------------------------------------------------------------------------*/
PUBFUNC void MS_PmtProcessingComplete(XCONNECTION xcon)
{
    return MS_MOR::PmtProcessingComplete(xcon);
}

/*---------------------------------------------------------------------------*/
PUBFUNC void MS_UpdateMulticastAddresses (XCONNECTION           xcon,
					  MS_MULTICAST_ACTION   action,
					  MS_MULTICAST_ADDR*    group_addr_array,
					  unsigned int          addr_array_size,
					  unsigned short        port)
{
    return MS_MOR::UpdateMulticastAddresses (xcon,
					     action,
					     group_addr_array,
					     addr_array_size,
					     port);
}

/*---------------------------------------------------------------------------*/
PUBFUNC MS_STATUS MS_RegisterUserContentComponentsNfy(MSNFY_UserContentComponents   func)
{
    return MS_MOR::RegisterUserContentComponentsNfy(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterUCNewStreamComponentsNfy(MSNFY_UserContentComponents func)
{
    return MS_MOR::RegisterUCNewPeriodStreamComponentsNfy(func);
}

/*===========================================================================*/
MS_STATUS MS_RegisterUserContentDashSegTimelineNfy(MSNFY_DashSegTimeline func)
{
    return MS_MOR::RegisterUserContentDashSegTimelineNfy(func);
}

/*===========================================================================*/
MS_STATUS MS_RegisterDiagnosticInfoNfy(MSNFY_DiagnosticInfo func)
{
    return MS_MOR::RegisterDiagnosticInfoNfy(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterEncryptDataBlob(MS_EncryptDataBlob   func)
{
    return MS_MOR::RegisterEncryptDataBlob(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyPmtToAddIsReady(MSNFY_PmtToAddIsReady   func)
{
    return MS_MOR::RegisterNfyPmtToAddIsReady(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyState(MSNFY_State   func)
{
    return MS_MOR::RegisterNfyState(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyConfigComponent(MSNFY_ConfigComponent func)
{
    return MS_MOR::RegisterNfyConfigComponent(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyControlComponent(MSNFY_ControlComponent func)
{
    return MS_MOR::RegisterNfyControlComponent(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfySpeed(MSNFY_Speed    func)
{
    return MS_MOR::RegisterNfySpeed(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyPosition(MSNFY_Position   func)
{
    return MS_MOR::RegisterNfyPosition(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfySignedPosition(MSNFY_SignedPosition   func)
{
    return MS_MOR::RegisterNfySignedPosition(func);
}

PUBFUNC MS_STATUS MS_RegisterNfyRefreshStream(MSNFY_RefreshStream   func)
{
    return MS_MOR::RegisterNfyRefreshStream(func);
}

PUBFUNC void MS_TEST_OverrideNfySpeed(MSNFY_Speed    func)
{
    return MS_MOR::OverrideNfySpeed(func);
}

PUBFUNC void MS_TEST_RestoreNfySpeed(void)
{
    return MS_MOR::RestoreNfySpeed();
}


PUBFUNC void MS_TEST_OverrideNfyPosition(MSNFY_Position   func)
{
    return MS_MOR::OverrideNfyPosition(func);
}

PUBFUNC void MS_TEST_RestoreNfyPosition(void)
{
    return MS_MOR::RestoreNfyPosition();
}

PUBFUNC void MS_TEST_OverrideNfyState(MSNFY_State   func)
{
    return MS_MOR::OverrideNfyState(func);
}

PUBFUNC void MS_TEST_RestoreNfyState(void)
{
    return MS_MOR::RestoreNfyState();
}

PUBFUNC void MS_TEST_OverrideNfyControlComponent(MSNFY_ControlComponent   func)
{
    return MS_MOR::OverrideNfyControlComponent(func);
}

PUBFUNC void MS_TEST_RestoreNfyControlComponent(void)
{
    return MS_MOR::RestoreNfyControlComponent();
}

PUBFUNC void MS_TEST_OverrideNfyConfigComponent(MSNFY_ConfigComponent   func)
{
    return MS_MOR::OverrideNfyConfigComponent(func);
}

PUBFUNC void MS_TEST_RestoreNfyConfigComponent(void)
{
    return MS_MOR::RestoreNfyConfigComponent();
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyBitRate(MSNFY_BitRate    func)
{
    return MS_MOR::RegisterNfyBitRate(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func)
{
    return MS_MOR::RegisterNfyFramesAdvanced(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyXConInfo(MSNFY_XConInfo  func)
{
    return MS_MOR::RegisterNfyXConInfo(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyPrivateData(MSNFY_PrivateData   func)
{
    return MS_MOR::RegisterNfyPrivateData(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyPrivateDataex(MSNFY_PrivateDataEx   func)
{
    return MS_MOR::RegisterNfyPrivateDataex(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyEOF(MSNFY_EOF   func)
{
    return MS_MOR::RegisterNfyEOF(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyItemEvent(MSNFY_ItemEvent   func)
{
    return MS_MOR::RegisterNfyItemEvent(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyPmtProcessingComplete(MSNFY_PmtProcessingComplete   func)
{
    return MS_MOR::RegisterNfyPmtProcessingComplete(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyMultcast(MSNFY_Multicast    func)
{
    return MS_MOR::RegisterNfyMultcast(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyDuration(MSNFY_Duration   func)
{
    return MS_MOR::RegisterNfyDuration(func);
}
#ifdef ENABLE_STREAM_TO_NETWORK
/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNetworkClientListener(MS_NETWORK_CLIENT_LISTENER listener)
{
    return MS_MOR::RegisterNetworkClientListener(listener);
}
/*===========================================================================*/
PUBFUNC MS_STATUS MS_SendAppInfo(XCONNECTION  xcon, const char *app_info, XBOOL is_update)
{
    return MS_MOR::SendAppInfo(xcon,app_info,is_update);
}
PUBFUNC MS_STATUS MS_SetGrowingStatus(XCONNECTION  xcon, XBOOL growing_status)
{
    return MS_MOR::SetGrowingStatus(xcon,growing_status);
}
#endif /* ENABLE_STREAM_TO_NETWORK  */
/*===========================================================================*/
/*For notifying Error to MS before media connection is created*/
PUBFUNC MS_STATUS MS_NotifyNetworkClientRequestStatus(void * cookie, MS_STATUS  status)
{
  return MS_MOR::NotifyNetworkClientRequestStatus(cookie, status);
}

/*===========================================================================*/
/*For notifying Error to MS after media connection is created*/
PUBFUNC MS_STATUS MS_NotifyNetworkClientConnectionStatus(XCONNECTION xcon, MS_STATUS  status)
{
    return MS_MOR::NotifyNetworkClientConnectionStatus(xcon, status);
}
/*===========================================================================*/
PUBFUNC MS_STATUS MS_SetPatAndPmtHandle(XCONNECTION xcon)
{
  return MS_MOR::SetPatAndPmtHandle(xcon);
}
/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterGetPatPmtCb(MSCB_GetPatPmt func)
{
  return MS_MOR::RegisterGetPatPmtCb(func);
}
/*===========================================================================*/
#ifdef MULTI_CLIENT_PATCH
/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyState(MSNFY_State   func)
{
    return MS_MOR::PDL_RegisterNfyState(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyConfigComponent(MSNFY_ConfigComponent func)
{
    return MS_MOR::PDL_RegisterNfyConfigComponent(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyControlComponent(MSNFY_ControlComponent func)
{
    return MS_MOR::PDL_RegisterNfyControlComponent(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfySpeed(MSNFY_Speed    func)
{
    return MS_MOR::PDL_RegisterNfySpeed(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyPosition(MSNFY_Position   func)
{
    return MS_MOR::PDL_RegisterNfyPosition(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyBitRate(MSNFY_BitRate  func)
{
    return MS_MOR::PDL_RegisterNfyBitRate(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func)
{
    return MS_MOR::PDL_RegisterNfyFramesAdvanced(func);
}
/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyXConInfo(MSNFY_XConInfo  func)
{
    return MS_MOR::PDL_RegisterNfyXConInfo(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyPrivateData(MSNFY_PrivateData   func)
{
    return MS_MOR::PDL_RegisterNfyPrivateData(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyEOF(MSNFY_EOF   func)
{
    return MS_MOR::PDL_RegisterNfyEOF(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyItemEvent(MSNFY_ItemEvent   func)
{
    return MS_MOR::PDL_RegisterNfyItemEvent(func);
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PDL_RegisterNfyFileTransferInfo(
    MSNFY_FileTransferInfo   func)
{
    return MS_MOR::PDL_RegisterNfyFileTransferInfo(func);
}

#endif /* MULTI_CLIENT_PATCH */

/*===========================================================================*/
PUBFUNC MS_STATUS MS_SetVirtualBoundaries (XCONNECTION xconn, XULONG	start_time, XULONG end_time)
{
	MS_MOR::SetVirtualBoundaries(xconn, start_time, end_time);
	return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_RegisterNfyTranscodeSeek(XCONNECTION xconn, MS_TRANSCODE_SEEK_NOTIFY_FUNC pfn_nfy_seek)
{
#ifdef ENABLE_TRANSCODING
    return MS_MOR::RegisterTranscodeSeekHandler(xconn, pfn_nfy_seek);
#else
    return MS_STATUS_OK;
#endif
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_UnRegisterNfyTranscodeSeek(XCONNECTION xconn)
{
#ifdef ENABLE_TRANSCODING
    return MS_MOR::UnRegisterTranscodeSeekHandler(xconn);
#else
    return MS_STATUS_OK;
#endif
}

PUBFUNC void MS_TriggerRefreshStream(XCONNECTION xcon, MS_COMPONENT_TYPE comp_type)
{
    return MS_MOR::TriggerRefreshStream(xcon,comp_type);
}


} /* extern C */




