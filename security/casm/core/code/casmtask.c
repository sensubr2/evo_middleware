/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CASM
*  Task/Module Name    :    CA Interface Task
*  File Name           :    casmtask.c
*  Author              :    Chris Power
*  Originated          :    18/12/01
*
*  Description         :    This file contains the task routine for CASM.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.13  $$Author:   prakashk  $$Date:   Dec 13 2006 16:50:12  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

#include "gca_int.h"
#include "can3app.h"
#include "coredbg.h"
#include "_n3t008.h"
#include "ca_core.h"
/* Intermodule includes */
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#include "vg_dsam.h"
#include "sac_support.h"
#include "sac_support_internal.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#ifdef ENABLE_HEP_SUPPORT
/*lint -e10*/
/*lint -e19*/
#include "cmdc_hep_api.h"
/*lint +e19*/
/*lint +e10*/
#include "hepc_session.h"
#include "hepc_common.h"
#endif /*ENABLE_HEP_SUPPORT*/
/* Intramodule includes */
#include "casm_ev.h"
#include "mpeg_dvb.h"

#ifdef ENABLE_QR_CODE_SUPPORT
#include "qr_code.h"
#endif /* ENABLE_QR_CODE_SUPPORT */

#ifdef GPRSM_USED
#include "gprsm_mgr_interface.h"
#endif


#ifdef CI_SUPPORT
#include "cinvram.h"
#include "ci_ca.h"
#endif

#include "casmott.h"

#ifdef VG_SESSION_SUPPORT
#include "vg_cadrm_api.h"
#include "vg_session.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "vg_mpeg_dvb.h"
#endif

#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#include "vgc_api.h"
#include "vgc_fprnt.h"
#endif
#ifdef ENABLE_VGC_CA_OSD_INFO
#include "vgc_osd.h"
#endif


#define CASM_WAIT_TICKS     (1)
#define CASM_WAIT_FOREVER   (0)

OS_EVENT *CASM_EV_QUEUE;

#ifdef VG_SESSION_SUPPORT
OS_EVENT *f_svm_vgc_sync_sem;
ULONG f_svm_vgc_close_xconn = INVALID_XCONNECTION;
#endif /* VG_SESSION_SUPPORT */

extern OS_EVENT *task_sync_sem;
static ULONG CasmTaskStack[CASM_TASK_STACK_SIZE/4];
static void *casm_queue[CASM_Q_SIZE];

static void CasmTask(void *pdata);
extern void ActionCasm_ChangeInteractiveState(BOOLEAN * state);
extern void ActionCasm_EnableCam(BOOLEAN * state);
extern void ActionCaGetPurchaseBundle(void *payload);
extern GCA_STATUS CaPpvContentEnquiry(CA_PL_CONTENT_ENQUIRY *payload);
/*Declaring event handler for cancelling content enquiry*/
extern GCA_STATUS CaPpvCancelContentEnquiry(CA_PL_CANCEL_CONTENT_ENQUIRY *payload);
extern void ActionCasm_ChangeInFullScreenState(BOOLEAN * state);/* CQ 795489 */

extern void ProcessKeepAliveRequest(void* payload);
extern void ProcessKeepAliveResponse(void* payload);

extern void ActionPPVOptionsFecmTimedOut(void *msg_pl);
extern GCA_STATUS ResetECMSet(void);

/*******************************************************************************
 *
 *  Function Name : CreateCasmTask
 *  Description   : This function is called during initialisation before the
 *                : OS is running to create the CASM task
 *
 *  Parameters    : void
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void CreateCasmTask(void)
{
    /* initialise the CASM queue */
    CASM_EV_QUEUE = OSQCreate(casm_queue, CASM_Q_SIZE);

    /* initialise the CASM interface task */
    OSAddTask(CasmTask,
              CASM_PRIORITY,
              CasmTaskStack,
              CASM_TASK_STACK_SIZE);
}

/*******************************************************************************
 *
 *  Function Name : SendCasmEventDlyLoop
 *  Description   : This function is the prefered method to send events to the
 *                : CASM interface task in dly loop
 *
 *  Parameters    : ULONG event_id
 *                : void *payload
 *                : UBYTE payload_size
 *
 *  Changes       :
 *
 *  Returns       : int
 *
 ******************************************************************************/
int SendCasmEventDlyLoop(ULONG event_id, void *payload, UBYTE payload_size)
{
        return((int)OSQEasyPostDlyLoop(payload,
                          payload_size,
                          CASM_EV_QUEUE,
                          OSGetTaskID(),
                          CASM_TASK,
                          event_id,
                          CASM_WAIT_TICKS,
                          CASM_WAIT_FOREVER));

}

/*******************************************************************************
 *
 *  Function Name : SendCasmEvent
 *  Description   : This function is the prefered method to send events to the
 *                : CASM interface task
 *
 *  Parameters    : ULONG event_id
 *                : void *payload
 *                : UBYTE payload_size
 *
 *  Changes       :
 *
 *  Returns       : int
 *
 ******************************************************************************/
int SendCasmEvent(ULONG event_id, void *payload, UBYTE payload_size)
{
    /* NOT A ANOTHER LEVEL OF TRIVIAL INDIRECTION => we do our best to slow the STB */
    return((int)OSQEasyPost(payload,
                            payload_size,
                            CASM_EV_QUEUE,
                            OSGetTaskID(),
                            CASM_TASK,
                            event_id));
}



#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE casm_events[CASM_MAX_EVENT+1];
EVENT_PROFILING casm_event_profile = {
                                        "CASM",
                                        CASM_MAX_EVENT,
                                        0,
                                        casm_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

/*******************************************************************************
 *
 *  Function Name : CasmTask
 *  Description   : This function is the CASM interface task to reduce loading
 *                : on the verifier and core tasks.
 *
 *  Parameters    : void *pdata
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void CasmTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
#ifdef CI_SUPPORT
    BOOLEAN cam_enabling_nvram_status;
#endif
    UBYTE *buffer;
    DATA_TO_IRD_PAYLOAD *data_payload;
    PL_CASM_SYNC_RETURN sync_return = { 0 };
    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &err);
    OSSemPost(task_sync_sem);
#ifdef VG_SESSION_SUPPORT
    f_svm_vgc_sync_sem = OSSemCreate(0);
#endif /* VG_SESSION_SUPPORT */
#ifdef CI_SUPPORT
    /* Let's allocate Ci NVRAM */
    InitCiNvram();

#ifdef ENABLE_USBCAM_SUPPORT
    if(CheckUsbCamPresence() == TRUE)
#endif
   {
         /* Let's check in NVRAM if the CAM is enabled or not */
         cam_enabling_nvram_status = CheckCamEnablingStatus();
        /* Set the global variable about the CAM status */
        SetCamStatus(cam_enabling_nvram_status);
        EnableCam(cam_enabling_nvram_status);
    }
#endif
#if !defined(VG_SESSION_SUPPORT) && defined(ENABLE_DRMSAC_SUPPORT)
    /* Need to initialize VGDRM as VG-session is not present. */
    VGDRM_Support_Initialize();
#endif


    for(;;)
    {
        msg = OSQPend(CASM_EV_QUEUE, OS_NO_TIMEOUT, &err);

        /* Used for event profiling */
        EVENT_TRACE_SET_IN_TIME(casm_event_profile, msg->msg_ev);


        switch(msg->msg_ev)
        {

#ifdef FIX_FOR_DELAYED_VGSS_INIT
            case CASM_EV_RUN_VERIFIER:
                Action_CA_RunVerifier();
                break;
#endif
            case CA_EV_PMT_STATUS:
                ActionParsePMT(msg->msg_pl);
                break;

            case CA_EV_CAT_STATUS:
                ActionCATStatus(msg->msg_pl);
                break;

            case CA_EV_SERVICE_ENABLED:
                CaN3AppHandleSvmEnableEITPFActual(msg->msg_pl);
                break;

            case CA_EV_SERVICE_DISABLED:
                CaN3AppHandleSvmDisableEITPFActual(msg->msg_pl);
                break;

            case CA_EV_EVENT_ENQUIRY:
                CaPpvEventEnquiry((DVB_EVENT_REF *)msg->msg_pl);
                break;

            case CASM_EV_FP_DISPLAY_OVERT:
                ActionCasm_FP_OvertFingerprint(msg->msg_pl);
                break;

            case CASM_EV_FP_OVERT_TIMER_ALARM:
                ActionCasm_FP_OvertTimerAlarm(msg->msg_pl);
                break;

            case CASM_EV_FP_DISPLAY_COVERT:
                ActionCasm_FP_CovertFingerprint(msg->msg_pl);
                break;

            case CASM_EV_FP_COVERT_TIMER_ALARM:
                ActionCasm_FP_CovertTimerAlarm(msg->msg_pl);
                break;

            case CASM_EV_FP_BITMAP_REMOVED:
                ActionCasm_FP_BitmapRemoved(msg->msg_pl);
                break;

            case CASM_EV_FP_OVERT_PREEMPTED:
                ActionCasm_FP_OvertBitmapCallback(msg->msg_pl);
                break;

            case CASM_EV_FP_CANCEL:
                ActionCasm_FP_CancelFingerprint();
                break;

            case CASM_EV_VF_SEND_CASM_EVENT:
                ActionCasm_APP_HandleVerifierEvent(msg->msg_pl);
                break;

            case CASM_EV_SV_FECM_ACQUIRED:
                CaN3AppHandleSvmFecmAcquired(*(HANDLE *)msg->msg_pl);
                break;

            case CASM_EV_OOB_FECM_ACQUIRED:
                CaN3AppHandleOobFecmAcquired(msg->msg_pl);
                break;

            case CASM_EV_SV_PF_TABLE_ACQUIRED:
                CaN3AppHandleSvmPFAcquired(msg->msg_pl);
                break;

            case CASM_EV_SV_MULTI_PRICING_TABLE_ACQUIRED:
                CaN3AppHandleSvmMultiPricingTableAcquired(msg->msg_pl);
                break;

            case CA_EV_PPV_OPTIONS_TIMED_OUT:
                Handle_PpvOptionsTimedOut();
                break;

            case CA_EV_INTAPP:
                ActionCasm_ChangeInteractiveState(msg->msg_pl);
                break;

            /* CQ 795489 takes action on change in state*/
            case CA_EV_FULL_SCREEN_STATE:
                ActionCasm_ChangeInFullScreenState(msg->msg_pl);
                break;

#ifdef CI_SUPPORT
            case CA_EV_INT_CAM_ENABLE:
                ActionCasm_EnableCam(msg->msg_pl);
                break;
#endif /*CI_SUPPORT*/

            case CA_EV_GET_PURCHASE_BUNDLE:

                CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CasmTask",
                    "CA_EV_GET_PURCHASE_BUNDLE"));

                ActionCaGetPurchaseBundle(msg->msg_pl);
                break;

            case CA_EV_CONTENT_ENQUIRY:

                CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CasmTask",
                    "CA_EV_CONTENT_ENQUIRY"));

                CaPpvContentEnquiry(msg->msg_pl);
                break;

            case CA_EV_CANCEL_CONTENT_ENQUIRY:
                CaPpvCancelContentEnquiry(msg->msg_pl);
                break;

            case CASM_EV_RESET_ECM_SET:
                ResetECMSet();
                break;

            case CA_EV_DATA_TO_IRD:
                data_payload = (DATA_TO_IRD_PAYLOAD *) msg->msg_pl;
                buffer = CORE_MLock (data_payload->buffer_handle);
                if (NULL == buffer)
                {
#ifdef CA_DEBUG
                    CaInfo ("Error locking DATA_TO_IRD buffer handle %x!!!", data_payload->buffer_handle);
#endif /* CA_DEBUG */
                    CORE_MFree (data_payload->buffer_handle);
                    break;
                }

                CORE_HandleDataToIrd (buffer, data_payload->length);

                /* Unlock & free buffer now */
                CORE_MUnlock (data_payload->buffer_handle);
                CORE_MFree (data_payload->buffer_handle);
                break;

            case CA_EV_TDT_AVAILABLE:
                HandleTDTAvailablity();
                break;

            case CA_EV_SUB_MONITOR_TIMER_EXPIRED:
                SubmonHandleTimerExpired();
                break;

            case CA_EV_SUB_MONITOR_CONTROL_WORD_CHANGED:
                SubmonHandleCWChanged();
                break;

#ifdef ENABLE_QR_CODE_SUPPORT
            case CASM_EV_GENERATE_QR_CODE :
                ActionGenerateQRCodeBitmap(msg->msg_pl);
                break;
#endif /* ENABLE_QR_CODE_SUPPORT */
             /* CR1273069 - Demux sharing support */
#if defined (ENABLE_IP_ABR_SCRAMBLED) || defined (ENABLE_DEMUX_SHARING)
            case CA_EV_CREATE_CA_SESSION:
                ActionCreateCASession(msg->msg_pl);
                break;

            case CA_EV_CLOSE_CA_SESSION:
                ActionCloseCASession(msg->msg_pl);
                break;
#endif

#ifdef ENABLE_IP_ABR_SCRAMBLED
            case CA_EV_HANDLE_PRIVATE_ECM_DATA:
                ActionProcessECMData(msg->msg_pl);
                break;
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

#ifdef GPRSM_USED
            /* For GPRS anti-roaming feature */
            /* by this internal event, CASM will call GPRSMM functions to send the station list to HE */
            case CA_EV_SEND_REPORT_DATA:
                GPRSMM_DataReport(msg->msg_pl, msg->msg_len);
                break;
#endif /* GPRSM_USED */

#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
            case CA_EV_VG_NOTIFY_DRM_OBJECT:
                VGDRM_Support_ProcessDRMObject(msg->msg_pl);
                break;
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#ifdef ENABLE_DRMSAC_SUPPORT
            case CA_EV_VG_NOTIFY_DSAM_OBJECT:
                VGDRM_Support_ProcessActivationObj(msg->msg_pl);
                break;

            case CA_EV_VG_SET_SGW_ADDRESS:
                VGDRM_Support_SetSGWURI(msg->msg_pl);
                VGDRM_Support_ActionDsamSetSGWAddress();

#ifdef ENABLE_HEP_SUPPORT
                HepcUpdateServer_location(msg->msg_pl);
#endif /* ENABLE_HEP_SUPPORT */

                break;

            case CA_EV_DSAM_PERFORM_OPERATION:
                VGDRM_Support_ActionDsamPerformOperation(msg->msg_pl);
                break;

            case CASM_EV_REGISTER_DRM_STATUS: /*ULive01929774*/
                VGDRM_Support_DRMServiceStatusClientRegistrationHdlr(msg->msg_pl);
                break;
#endif /*ENABLE_DRMSAC_SUPPORT*/

#ifdef OCT_USED
            case CA_EV_SET_SGW_ADDRESS:
                SetSGWAddrssToVerifier();
                break;
#endif /* OCT_USED */

#ifdef VG_SESSION_SUPPORT
#ifndef VERIFIER_AS_SEPARATE_PROCESS
            case CA_EV_VG_SESSION_INIT_STATUS:
                Action_VGSS_HandleInitState(msg->msg_pl);
                break;

            case CA_EV_VG_SESSION_TERM_STATUS:
                Action_VGSS_HandleTermState(msg->msg_pl);
                break;
#endif /*VERIFIER_AS_SEPARATE_PROCESS*/
            case CA_EV_VG_SESSION_RESPONSE:
                Action_VGSS_ProcessResponse(msg->msg_pl);
                break;

            case CA_EV_VG_SESSION_OPEN:
                Action_VGSS_ProcessOpenSession(msg->msg_pl);
                break;

            case CA_EV_VG_SESSION_CLOSE:
                Action_VGSS_ProcessCloseSession(msg->msg_pl);
                break;

#ifdef ENABLE_DRM_SUPPORT
            case CASM_EV_VG_LICENSE_UPDATE:
                Action_VGSS_UpdateLicenseData(msg->msg_pl);
                break;
#endif
#else
#ifdef ENABLE_DRMSAC_SUPPORT
            case CA_EV_VG_DRM_INIT_STATUS:
                VGDRM_Support_ActionHandleInitState(msg->msg_pl);
                break;

            case CA_EV_VG_SESSION_TERM_STATUS:
                VGDRM_Support_ActionHandleTermState(msg->msg_pl);
                break;
#endif
            case CA_EV_ENABLE_CAT:
                ActionEnableCAT(msg->msg_pl);
                break;

            case CA_EV_DISABLE_CAT:
                ActionDisableCAT(msg->msg_pl);
                break;

            /*ULive01731121: Kernel Oops seen for NSK EMM filter(CASM changes).*/
            case CA_EV_DISABLE_EMM:
                sync_return.status = ActionDisableEMM(msg->msg_pl);
                break;

            /*For the EMM Reception Problem after IP to satellite Mode*/
            case CA_EV_FORCE_DISABLE_CAT:
                ActionForceDisableCAT(msg->msg_pl);
                break;

            case CA_EV_SET_CAS_ID:
                ActionSetCASystemId(msg->msg_pl);
                break;

            case CA_EV_SET_CONTROL_WORD_STATUS:
                CaN3HandleX_SetCwStatus(msg->msg_pl);
                break;

            case CA_EV_TIMER_EXPIRED:
                HandleECMTimedOut(msg->msg_pl);
                break;

            case CA_EV_SET_CLEAR_MODE_PERMISSION:
                SetClearModePermission(msg->msg_pl);
                break;
#endif /*VG_SESSION_SUPPORT*/

#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
            case CA_EV_VG_CREATE_SAC4:
                VGDRM_Support_ActionCreateSAC4(msg->msg_pl);
                break;

            case CA_EV_VG_PERFORM_PROXIMITY_CHECK:
                VGDRM_Support_ActionPerformProximityCheck(msg->msg_pl);
                break;

            case CASM_EV_NW_IP_STATUS_UPDATE: /*ULive01942331*/
                VGDRM_Support_NWIPNotificationHdlr(msg->msg_pl);
                break;
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */

/* ULive01756409:Casm changes to support OTT DRM VOD HE purchase */
#ifdef ENABLE_HEP_SUPPORT
                case CA_EV_HEP_AUTHORIZATION_REQUEST:
                    ActionHepcAuthorizationRequest(msg->msg_pl);
                    break;

                case CA_EV_HEP_PURCHASE_REQUEST:
                    ActionHepcPurchaseRequest(msg->msg_pl);
                    break;

                case CA_EV_HEP_AUTHORIZATION_RESPONSE:
                    ActionHepcAuthorizationResponse(msg->msg_pl);
                break;

                case CA_EV_HEP_PURCHASE_RESPONSE:
                    ActionHepcPurchaseResponse(msg->msg_pl);
                    break;

                case CA_EV_HEP_DESTROY_AUTHORIZATION_STATUS:
                    ActionHepcDestroyAuthorizationStatus(msg->msg_pl);
                    break;

                case CA_EV_ACTION_PURCHASE_DATA:
                    ActionRequestPurchaseData(msg->msg_pl);
                    break;
#ifdef PULL_EMM
                case CA_EV_HEP_REQUEST_PULL_EMM:
                    ActionHepcRequestPullEmm(msg->msg_pl);
                    break;
                case CA_EV_HEP_PULL_EMM_TIMER_EXPIRED:
                    ActionHepcPullEMMTimerExpired(msg->msg_pl);
                    break;
#endif

#ifdef HEP_BILL_ON_VIEW_USED
                case CA_EV_HEP_VIEWED_REQUEST:
                     ActionHepcContentViewedRequest(msg->msg_pl);
                    break;

                case CA_EV_HEP_VIEWED_RESPONSE:
                    ActionHepcContentViewedResponse(msg->msg_pl);
                    break;
#endif /* HEP_BILL_ON_VIEW_USED */

#endif /* ENABLE_HEP_SUPPORT */

                case CASM_EV_KEEP_ALIVE_TEST_REQUEST:
                    ProcessKeepAliveRequest(msg->msg_pl);
                    break;

                case CASM_EV_KEEP_ALIVE_TEST_RESPONSE:
                    ProcessKeepAliveResponse(msg->msg_pl);
                    break;

#ifdef ENABLE_PROXIMITY_SUPPORT
        case CA_EV_SEND_GENERIC_NAV_EVENT:
                CAPXM_ActionHandleNAVEvent(msg->msg_pl);
                break;
        case CA_EV_SEND_GENERIC_DRM_EVENT:
                CAPXM_ActionHandleDRMEvent(msg->msg_pl);
                break;
        case CA_EV_NAV_INIT_STATUS:
                VGDRM_Support_ActionUPnPFrameworkInit();
                break;
        case CA_EV_PXM_DEVICE_RETEST_EVENT:
                CAPXM_ActionHandlePXMRequest(CA_EV_PXM_DEVICE_RETEST_EVENT,
                    msg->msg_pl, msg->msg_len);
                break;
        case CA_EV_PXM_ACTIVITY_STATUS_EVENT:
                CAPXM_ActionHandlePXMRequest(CA_EV_PXM_ACTIVITY_STATUS_EVENT,
                    msg->msg_pl, msg->msg_len);
                break;
#endif /* ENABLE_PROXIMITY_SUPPORT */

#if (defined ENABLE_MEDIA_GATEWAY_CLIENT || defined ENABLE_PVR_WITH_DRM)
            case CASM_EV_ENABLE_SERVICE_DRM_CONTENT:
                ActionEnableServiceDRMContent(msg->msg_pl);
                break;
#endif

            case CASM_EV_SV_FECM_TIMEOUT:
                ActionPPVOptionsFecmTimedOut(msg->msg_pl);
                break;

#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
            case CASM_EV_OVERT_FP_FROM_VGC:
                VGCFPRNT_HandleOFPFromVGC(msg->msg_pl);
                break;

            case CASM_EV_OVERT_FP_FROM_CORE:
                VGCFPRNT_HandleOFPFromCore(msg->msg_pl);
                break;
            case CASM_EV_ENABLE_OVERT_FP:
                sync_return.status = ActionEnableOvertFP(msg->msg_pl);
                break;
#endif

#ifdef IP_CMDC_LINEAR_OFFERS
            case CASM_EV_PPD_OFFER_PAYLOAD_FROM_RMD:
                CaN3AppHandleRmdFecmAcquired(msg->msg_pl);
                break;
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
            case CA_EV_GATEWAY_CLIENT_CADRM_VIEWING_STATUS:
                SendGatewayToClientCADRMViewingStatusToApp(msg->msg_pl);
                break;
#endif
#ifdef ENABLE_VGC_CA_OSD_INFO
            case CASM_EV_OSD_INFO_FROM_VGC:
                VGCOsdInfo_HandleMessage(msg->msg_pl);
                break;
#endif
#ifdef COVERT_FP_EX
            case CASM_EV_HD_FP_DISPLAY_COVERT:
                ActionCovertfpDisplay(msg->msg_pl);
                break;
            case CASM_EV_HD_FP_COVERT_TIMER_ALARM:
                ActionCovertfpDisplayTimerExpired(msg->msg_pl);
                break;
            case CASM_EV_INPUT_RESOLUTION_UPDATE:
                ActionCovertfpInputResolutionUpdate();
                break;
            case CASM_EV_ENABLE_COVERT_FP:
                sync_return.status = ActionEnableCovertFP(msg->msg_pl);
                break;
#endif
#if (defined(ENABLE_SUPPORT_CDM_v15) && defined(ENABLE_DRM_SUPPORT))
            case CA_EV_VG_DRM_HRDNG_WV_VIEWRESTRICT_DEVICE_CAPS:
                VGDRM_Support_Hardening_SetViewingDeviceCaps(msg->msg_pl);
                break;
            case CA_EV_VG_DRM_HRDNG_WV_VIEWRESTRICT_HDCP_STATUS:
                VGDRM_Support_Hardening_SetHDCPStatus(msg->msg_pl);
                break;
#endif
            case CASM_EV_FP_RESOLUTION_UPDATE:
                ActionCasm_FP_ResolutionUpdate();
                break;

            default:
                break;
        }

        if (msg->mailbox)
        {
            OSSyncResponse(&sync_return, sizeof(sync_return), msg->mailbox,
                           CASM_TASK, 0, CA_EV_SYNC_RETURN , msg->mb_count);
        }

        OSFreeMsgBuffer(msg);

        /* Used for event profiling */
        EVENT_TRACE_SET_OUT_TIME(casm_event_profile);
    }
}

/* put this function into CaOsHndl.c */
void ActionCasm_APP_HandleVerifierEvent(void *payload)
{
    CASM_PL_VF_SEND_CASM_EVENT *pld = (CASM_PL_VF_SEND_CASM_EVENT *)payload;

    CaN3AppHandleVerifierEvent(pld->event_id, pld->payload_handle);
}
