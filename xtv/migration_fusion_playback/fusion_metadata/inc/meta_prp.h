/*******************************************************************************
 *
 * meta_prp.h
 *
 * This file contains all DARWIN PROJECT_SPECIFIC definitions,
 * that are not included in meta_rpl.h
 *
 */

#ifndef _INC_META_PRP
#define _INC_META_PRP

/*
  Define identification string for the Hello message.
 */
#define _INC_META_PRP_HELLO	"$Workfile: Meta_prp.h $"

#include "msm_deviceman.h"
#include "msm_params_bag.h"

#include "system_common.h"
#include "sysinit_common.h"
#include "sysinit_api.h"

#include "meta_def.h"



typedef void (*MDI_STREAMING_RESUMED_LISTENER)(
    MCM_MEDIACONN_HANDLE h_media_connection);


/*********************************************************************************/
/*		SYSTEM INIT
*/

SYSTEM_STATUS MDI_RunLevelRequest(SYSINIT_RunLevelRequest newstate,
				  SYSINIT_ComponentHandle handle);


/*********************************************************************************/
/*		MEDIACONN
*/
SYSTEM_STATUS MDI_DEVICEMAN_Open(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MCM_MEDIACONN_TYPE mc_type,
    SYSTEMLOCATOR_Handle source_locator,
    SYSTEMLOCATOR_Handle destination_locator/*,
	MSM_PARAMS_BAG_CONN_PARAMS_BAG *param_bag*/);

SYSTEM_STATUS MDI_DEVICEMAN_Prepare(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity/*,
	MSM_PARAMS_BAG_CONN_PARAMS_BAG *param_bag*/);

SYSTEM_STATUS MDI_DEVICEMAN_Run(
    MCM_MEDIACONN_HANDLE h_media_connection,
	MSM_PARAMS_BAG_CONN_PARAMS_BAG *param_bag);


SYSTEM_STATUS MDI_DEVICEMAN_Stop(
    MCM_MEDIACONN_HANDLE h_media_connection);

SYSTEM_STATUS MDI_DEVICEMAN_Free(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity);

SYSTEM_STATUS MDI_DEVICEMAN_Close(
    MCM_MEDIACONN_HANDLE h_media_connection);


SYSTEM_STATUS MDI_DEVICEMAN_RegisterActivityResponseListener(
	MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);

SYSTEM_STATUS MDI_DEVICEMAN_UnRegisterActivityResponseListener(
    MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);

SYSTEM_STATUS MDI_DEVICEMAN_RegisterListenerMso(
    MSM_DEVICEMAN_MSO_LISTENER listener);

SYSTEM_STATUS MDI_DEVICEMAN_UnRegisterListenerMso(
    MSM_DEVICEMAN_MSO_LISTENER listener);

SYSTEM_STATUS MDI_DEVICEMAN_UpdateMediaSelectionObject(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE mso_handle);

SYSTEM_STATUS MDI_RegisterListenerStreamingResumed(
    MDI_STREAMING_RESUMED_LISTENER listener);

SYSTEM_STATUS MDI_UnRegisterListenerStreamingResumed(
    MDI_STREAMING_RESUMED_LISTENER listener);

/*********************************************************************************/
/* updating the vfile locator for case of playback on client */
META_STATUS MetaPrpUpdateVfileLocator(
					    MCM_MEDIACONN_HANDLE h_media_connection,
					    SYSTEMLOCATOR_Handle vfileLocator);

/* updating the vfile locator for case of playback on client */
META_STATUS MetaPrpRebootRecovery(void);

/*********************************************************************************/
/*		MS
*/
META_STATUS MetaGetContext(
	MCM_MEDIACONN_HANDLE h_media_connection,
    META_CONTEXT *pContextHandle);

META_STATUS MetaGetLastStartPosition(MCM_MEDIACONN_HANDLE mcm_record_handle,
								   META_PACKET_NUM* pLlast_start_packet,
								   META_TIME*		pLlast_start_time);

SYSTEM_STATUS MetaOpenGcSession(META_FILE_DIR		dirPath,
								XBOOL				bPfrGc,
							  	META_CONTEXT	   *pGcHandle);

SYSTEM_STATUS MetaCloseGcSession(META_CONTEXT				gcHandle);

SYSTEM_STATUS MetaGc(META_CONTEXT				gcHandle,
					XI64						gcStartByte,
					XI64						gcLength);

#endif  /* _INC_META_PRP */
