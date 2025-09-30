/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Evolution
*  Task/Module Name    :    VG-Session Support module
*  File Name                  :    vg_mpeg_dvb.h
*  Author                      :    Ramesh Arsam
*  Originated                 :
*
*  Description                :    This file contains the CASM configuration
*                                  :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef VG_MPEG_DVB_H
#define VG_MPEG_DVB_H

extern void Action_CA_RunVerifier(void);
extern void ActionParsePMT(void *payload);
extern void ActionSetCASystemId(void *payload);
extern void ActionEnableCAT(void *payload);
extern void ActionDisableCAT(void *payload);
extern void ActionCATStatus(void *payload);
/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
extern int isCurrentServiceScrambled(ULONG *scrambledStreams, TAG connection);
extern void CaN3HandleX_SetCwStatus(void *payload);
extern void HandleECMTimedOut(void *payload);

extern void SubmonHandleCWChanged(void);
extern void HandleTDTAvailablity(void);
extern void SubmonHandleTimerExpired(void);
extern void ActionForceDisableCAT(void *payload);
extern USHORT GetCASystemId(void);

#define NDS_CA_SYSTEM_ID_LOW            (0x900)
#define NDS_CA_SYSTEM_ID_HIGH           (0x9FF)

#ifdef BISS_SUPPORT
#define MAX_BISS_KEY_LEN                (0x06)
void SetBISSSessionStatus(BOOLEAN session_status);
void GetBISSSessionStatus(BOOLEAN *session_status);
#endif /*BISS_SUPPORT*/

GCA_STATUS CaSetControlClearModePermission (CA_CONTROL_CLEAR_MODE_VIEWING state, DVB_EVENT_REF* event_ref, UBYTE no_of_services);
BOOLEAN CaGetControlClearModePermission(void);
GCA_STATUS GetServiceSubscriptionStatus(ULONG ca_service_id,SUBSCRIPTION_STATUS* service_subscription_status);
void SetClearModePermission(CASM_PL_SET_CLEAR_MODE_PERMISSION *pld_clear_mode_status);

void VGSS_ProcessStreamOperationStatus (VG_SESSION_RESPONSE_INFO *response_info, PMT_RESPONSE *pmt_resp, USHORT pmt_resp_indx);
void GetStreamTypeForStreamPid (PMT_RESPONSE *pmt_response);
void VGSS_UpdateNumberOfCAConditionIdentifier (ULONG xconnection, UBYTE num_ca_cond_identifier);
void VGSS_UpdateCAConditionStatus (ULONG xconnection,PMT_RESPONSE *pmt_resp);
void SetCASystemId(USHORT ca_system_id);
UBYTE  GetNumCAConditionIdentifiers(TAG xconn);
#ifdef OCT_USED
void SetSGWAddrssToVerifier(void);
#endif /* OCT_USED */

#if (defined ENABLE_MEDIA_GATEWAY_CLIENT || defined ENABLE_PVR_WITH_DRM)
void ActionEnableServiceDRMContent(void *payload);
void StartDRMContent(CA_PL_ENABLE_STREAM_DRM_CONTENT *payload);
#endif

void SetTempClearmodeViewingPermission(UBYTE value);

GCA_STATUS GetSubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subs_status);

GCA_STATUS GetServiceBitmapRecords(USHORT *number_of_service_bitmap_blocks,
                                   USHORT *service_bitmap_block_record_length);


#endif  /* VG_MPEG_DVB_H */

