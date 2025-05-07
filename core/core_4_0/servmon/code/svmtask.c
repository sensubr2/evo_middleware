/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmtask.c
*  Author              :  John Wood
*  Originated          :  17/01/96 13:35:55
*
*  Description         : The Service Monitor task module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.74  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:16:56  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#ifdef CDI
#include "shimip.h"
#include "hdishim_av.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apigui.h"
#include "apixdbg.h"
#include "apicc.h"
#include "apisienq.h"
#include "apicontext.h"
#ifdef ENABLE_IFCC_SUPPORT
#include "apigfx.h"
#include "api_dvci.h"
#include "apiifcc.h"
#endif /* ENABLE_IFCC_SUPPORT */

#ifdef REMOTE_PANORAMA
#include "corediag_params_api.h"
#include "corediag_client.h"
#include "core_diag.h"
#endif /* REMOTE_PANORAMA */

/* Intermodule includes */
#include "coretask.h"
#include "svmevent.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "coregui.h"
#include "svmdiags.h"
#include "coredbg.h"
#include "netutils.h"
#include "ipsthdlr.h"
#include "netutils.h"
#include "svmccaps.h"
#include "svmmhsi.h"
#include "sys_eng.h"
#ifdef BFS_USED
#include "bfs.h"
#endif /* #ifdef BFS_USED */

/* Intramodule includes */
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_common.h"
#endif
#include "svmcmpnt.h"
#include "apihdtv.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "compctrl.h"
#include "svmvideo.h"
#include "svmaudio.h"
#include "svmsub.h"
#include "svmlsd.h"
#include "svmmain.h"
#include "fro_prod.h"
#include "svmopctl.h"
#include "fav_hndl.h"
#include "pmt_rcpb.h"
#include "file_hdl.h"
#include "svmplayr.h"
#include "nwctrl.h"
#include "stepscan.h"
#include "netdiags.h"
#include "svmmhc.h"
#include "power_mgr.h"
#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr_internal.h"
#endif
#if (defined(ENABLE_DUPMC)||defined(ENABLE_DUPM_CMDC_AGENT))
#include "dupm_init.h"
#endif
#ifdef TEMPERATURE_CONTROL
#include "diags.h"
#endif

#ifdef ENABLE_STB_TTXT_SUPPORT
#include "svmttxt.h"
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#ifdef HDTV
#include "apievent.h"
#include "apihdtv.h"
#include "ed_edid.h"
#include "hdtv.h"
#endif

#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
#include "ed_edid.h"
#include "hdtv.h"
#endif

#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif

#ifdef SW_WATCHDOG_SUPPORT
#include "sw_wdt.h"
#endif

#ifdef ENABLE_MDM_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#include "nds/xstd.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "apimdm.h"
#endif /* ENABLE_MDM_SUPPORT */

#include"eitscan.h"
#include "context.h"
#include "svmdrm.h"

#ifdef ENABLE_HTTP_SERVER
#include "httpserver_api.h"
#endif

#ifdef ENABLE_HTTP_SERVER_AGENT
#include "hsa_api.h"
#endif

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
#include "svm_trans.h"
#include "svm_remote_device.h"
#include "netutils.h" /*ULive01926749*/
#include "svm_play_to_http.h"
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

#ifdef ENABLE_SYNC_AND_GO
#include "pseudo_xconn.h"
#endif /* ENABLE_SYNC_AND_GO */

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "api_cmm.h"
#include "svmhnsm.h"
#include "nwf_prod.h"
#endif
#ifdef ENABLE_FTM_SUPPORT
#include "apiftm.h"
#include "ftm.h"
#endif

#include "svm_ip_heartbeat.h"
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#include "fro_prod.h"
#include "svmhybrid.h"
#endif/*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

#ifdef ENABLE_VOICE_COMMAND
#include "vcpwsc_init.h"
#endif

#include "svmcaptrans.h"

#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
#include "svmipcdld.h"
#endif
#ifdef ENABLE_HOME_TS_UPDATE
#include "svmhtupdate.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_sanity_check_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#ifdef ENABLE_USBCAM_SUPPORT
#include "usb_cam.h"
#endif /* # ENABLE_USBCAM_SUPPORT */

/* SYSTEM TIMEOUT */
#define NO_TIMEOUT 0    /* queue timeout value */
#define SVM_QUEUE_TIMEOUT           (90)    /* 90 ticks*/

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)

/* Max clients taht can register with core for events   */
#ifdef ENABLE_UNIFIED_PLANNER
#define MAX_CORE_EVENT_HANDLERS                     (2)
#else
#define MAX_CORE_EVENT_HANDLERS                     (1)
#endif /* ENABLE_UNIFIED_PLANNER */
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

/* global function prototypes */

/* SERVICE MONITOR TASK EVENT HANDLER */

/* Event handler structure */
typedef struct sys_event_handler
{
    ULONG event;
    STATUS (*Handler)(void *payload);
}EVENT_HANDLER;

#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
extern STATUS ActionXtvSize(void *payload);
#endif

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
typedef struct _CORE_EVENT_CLBK_HANDLER
{
    char                                client[MAX_NOTIFICATION_CLIENT_NAME_LENGTH];     /*<! Client name that wish to register for clbk */
    ULONG                               event_mask;                         /*<! Event as mask                          */
    FP_CORE_NOTIFICATION_HANDLER_CB     notify_cb;                          /*<! Notification callback function pointer */
} CORE_EVENT_CLBK_HANDLER_t;

static CORE_EVENT_CLBK_HANDLER_t f_core_event_clbk_handlers[MAX_CORE_EVENT_HANDLERS] = { {{0}} };

/* @brief : Check if client is already registered, if yes update index! */
static BOOLEAN isClientAlreadyRegistered(const UBYTE* const client, UBYTE *client_index);

/* @brief : Register notfication callback handler function from payload */
static STATUS ActionRegisterNotificationHandlerCB(void *payload);
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

#ifdef IP_STACK_USED
static STATUS IpStatusNotifyCB(NU_INTERFACE_TYPE interface_type, SHORT new_status);
static STATUS ActionNWIPStatusHdlr(void *payload);
#endif

/*Generic error handler for HDISHIM_EV_ERROR_XT*/
static STATUS ActionXconnError(void *payload);


#ifdef ENABLE_MEM_STATS
extern void Mem_Stats_CMI(void);
extern void Mem_Stats_DynamicCanvasList();
#ifdef ENABLE_FEATURE_VOD_PHASE3
extern void Mem_Stats_VODDB_SQLite(void);
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
#ifdef CDB_USED
extern void Mem_Stats_CDB_SQLite(void);
#endif /* CDB_USED */
static STATUS ActionSvmPeriodicMemStats(void *payload);
#endif /* ENABLE_MEM_STATS */

static STATUS ActionControlGraphicsClients(void *payload);

/* Define the SERVICE MONITOR queue */
OS_EVENT *SVM_EV_QUEUE;

/*  STREAM STATUS Event no longer used, since replaced with */
/*  SVM_EV_DESCRAMBLING_STREAM event */


/* Define the SVM event handler table */

static EVENT_HANDLER svm_handler[] =
{
    {SVM_EV_ENABLE_DLD_SERVICE,             ActionEnableDldService},
    {SVM_EV_DISABLE_DLD_SERVICE,            ActionDisableDldService},
    {SVM_EV_SERVICE_PMT_STATUS,             ActionServicePmtStatus},
    {SVM_EV_NEW_NIT,                        ActionNewNit},
    {SVM_EV_PAT_STATUS,                     ActionPatAcquired},     /* Service Group Discovery */
    {SVM_EV_ACTUAL_TRANSPORT_REF,           ActionActualTransportRef},
#ifdef ENABLE_ATSC_SUPPORT
    {SVM_EV_NOTIFY_TVCT_RECEIVED,           ActionProcessTVCT},
#endif
    {SVM_EV_SELECT_AV_SERVICE,              ActionSelectAVService},
    {SVM_EV_TUNE_TO_SERVICE,                ActionTuneToService},
    {SVM_EV_MANUAL_TUNE,                    ActionManualTune},
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    {SVM_EV_REG_DELIVERY_DESC,              ActionRegisterAlternateFrontEndDeliveryDescriptor},
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
    {SVM_EV_FAV_SERVICE,                    ActionFavouriteService},
    {SVM_EV_CHOSEN_AUDIO_LANG,              ActionAudioLang},
    {SVM_EV_OVERRIDE_AUDIO_LANG,            ActionOverrideAudioLang},
    {SVM_EV_SET_AUDIO_ENCODING_FORMAT,      ActionSetAudioEncodingFormat},
#ifdef ENABLE_SUBT_SUPPORT
    {SVM_EV_CHOSEN_SUBTITLES_LANG,          ActionSubtitlesLang},
    {SVM_EV_CHOSEN_SUBTITLES_TYPE,          ActionSubtitlesPrefType},
    {SVM_EV_ACTIVATE_SUBTITLES,             ActionActivateSubtitles},
    {SVM_EV_DEACTIVATE_SUBTITLES,           ActionDeactivateSubtitles},
    {SVM_EV_CHOSEN_SUBTITLES_CC_PREF,       ActionSetSubCCUserPref},
#ifdef ENABLE_TTML_SUBTITLES
    {SVM_EV_CLEAR_TTML_DEVICE,              ActionClearTTMLDevice},
#endif /* ENABLE_TTML_SUBTITLES */
#endif /* ENABLE_SUBT_SUPPORT */
#ifdef ENABLE_STB_TTXT_SUPPORT
    {SVM_EV_ACTIVATE_TELETEXT,              ActionActivateTeletext},
    {SVM_EV_DEACTIVATE_TELETEXT,            ActionDeactivateTeletext},
    {SVM_EV_SEND_TELETEXT_KEY,              ActionSendTeletextKey},
    {SVM_EV_SET_TELETEXT_TRANSPARENCY,      ActionSetTeletextTransparencyLevel},
#endif /*ENABLE_STB_TTXT_SUPPORT*/
    {SVM_EV_NEW_NIT_TIMEOUT,                StepScan_ActionNITTimeout},
    {SVM_EV_NEW_BAT_TIMEOUT,                StepScan_ActionBATTimeout},
    {SVM_EV_NEW_BAT,                        StepScan_ActionNewBat},
    {SVM_EV_STEP_SCAN_START_SEARCH,         StepScan_ActionStartSearch},
    {SVM_EV_ABORT_STEP_SCAN_SEARCH,         StepScan_ActionAbortSearch},
    {SVM_EV_STEP_SCAN_TIMER_EXPIRED,        StepScan_ActionTimerExpired},
    {HDI_EV_SAT_FRONT_END_LOCKED_XT,        ActionSatFrontEndLocked},
    {HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT,    ActionSatFrontEndNotLocked},
#ifdef ENABLE_KAROKE_ZERO_TOLERANCE_FIX
    {HDI_EV_SAT_FRONT_END_NO_SIGNAL,        ActionSatFrontEndNoSignal},
#endif /* ENABLE_KAROKE_ZERO_TOLERANCE_FIX */
    {HDI_EV_VIDEO_STATUS_CHANGED_XT,        ActionNewVideoStatus},
    {HDI_EV_AUDIO_STATUS_CHANGED_XT,        ActionNewAudioStatus},
    {HDI_EV_VCR_SCART_PIN_8_ACTIVE,         ActionScartPin8Active},
    {HDI_EV_VCR_SCART_PIN_8_INACTIVE,       ActionScartPin8Inactive},
    {SVM_EV_NEW_LSPDATA_STATUS,             ActionNewLspDataStatus},
/*  {SVM_EV_NEW_SUBTITLE_STATUS,            ActionNewSubtitleStatus}, */
    {SVM_EV_VALS_START_TIMEOUT,             ActionControlTimeout},
    {SVM_EV_STOP_VIDEO_DECODING,            ActionStopVideoDecoding},
    {SVM_EV_START_VIDEO_DECODING,           ActionStartVideoDecoding},
    {SVM_EV_REQUEST_AV_STOP_INTERNAL,       ActionStopAudioVideoInternal},
    {SVM_EV_ENABLE_COMPONENT,               ActionEnableComponent},
    {SVM_EV_SELECT_COMPONENT,               ActionSelectComponent},
    {SVM_EV_NEW_LNB_CONFIG,                 ActionNewLnbConfig},
    {SVM_EV_ACTIVATE_SIGNAL_LEVEL,          ActionSignalLevelRequest},
    {SVM_EV_SEND_SIGNAL_LEVEL,              ActionSignalLevelStatus},
    /*For CoreDiag*/
    {SVM_EV_FIND_SIGNAL_QUALITY,            ActionSignalQuality    },
    {SVM_EV_NEW_COMPOSITE_STD,              ActionNewCompositeStd},
    {HDI_EV_DTTV_FRONT_END_LOCKED_XT,       ActionDTTVFrontEndLocked},
    {HDI_EV_DTTV_FRONT_END_NOT_LOCKED_XT,   ActionDTTVFrontEndNotLocked},
    {HDI_EV_CABLE_FRONT_END_LOCKED_XT,      ActionCableFrontEndLocked},
    {HDI_EV_CABLE_FRONT_END_NOT_LOCKED_XT,  ActionCableFrontEndNotLocked},
    {HDI_EV_ANALOGUE_FE_LOCKED,             ActionAnalogueFrontEndLocked},
    {HDI_EV_ANALOGUE_FE_NOT_LOCKED,         ActionAnalogueFrontEndNotLocked},
    {SVM_EV_CREATE_XCONNECTION,             ActionCreateXConnection},
    {SVM_EV_RUN_XCONN,                      ActionRunXConnection},
    {SVM_EV_STOP_XCONN,                     ActionStopXConnection},
    {SVM_EV_FREE_XCONNECTION,               ActionFreeXConnection},
    {SVM_EV_STOP_REC_XCONN,                 ActionStopRecXConnections},
    {HDI_EV_FILE_ERROR_XT,                  ActionXConnFileError},
    {SVM_EV_NEW_PLAYBACK_PMT,               ActionNewPlayPmt},
#ifdef TEMPERATURE_CONTROL
    {HDI_EV_DIAGNOSTIC_ALARM,               ActionDiagnosticAlarm},
    {SVM_EV_CHECK_TEMP_WARN_HDD,            ActionCheckHDDTemperatureWarning},
    {SVM_EV_CHECK_TEMP_WARN_CPU,            ActionCheckCPUTemperatureWarning},
    {SVM_EV_GET_TEMPERATURE_WARNING,        ActionGetTemperatureWarning},
#endif
    {SVM_EV_CHECK_PENDING_XCONNECTIONS,     ActionCheckPendingXConnections},
    {SVM_EV_CA_START_DECODING,              ActionCaStartDecoding},
    {SVM_EV_CA_STOP_DECODING,               ActionCaStopDecoding},
    {SVM_EV_TUNING_MONITORING,              ActionTuningMonitoring},
    {SVM_EV_END_TUNING_MONITORING,          ActionEndTuningMonitoring},
    {SVM_EV_APPLY_ANALOG_COPY_PROTECTION,   ActionAnalogCopyProtection},

#ifdef CLOSED_CAPTIONS_USED
    /* Closed caption events processed by service monitor. */
    {SVM_EV_CC_PRESENT,                     ActionSMCCPresent},
    {SVM_EV_CC_NOT_PRESENT,                 ActionSMCCNotPresent},
    {SVM_EV_CC_ERROR,                       ActionSMCCError},
    {SVM_EV_CC_SERVICES_FOUND,              ActionSMCCServicesFound},
#endif

#ifdef HDTV
    {HDI_EV_HDMI_DVI_HOTPLUG_XT,            ActionHDMIDVIHotplug},
    {SVM_EV_HDTV_EEDID_TIMER,               ActionHDTVEEdidTimer},
    {SVM_EV_HDTV_HDCP_TIMER,                ActionHDTVHdcpTimer},
    {SVM_EV_HDTV_EEDID_BLOCK_RECEIVED,      ActionHandleEEDIDBlock},
    {HDI_EV_COPY_PROTECTION_STATUS_XT,      ActionCopyProtectionStatus},
    {SVM_EV_CCI_COPY_PROTECTION,            ActionSetCCICopyProtection},
    {SVM_EV_NETFLIX_COPY_PROTECTION,        ActionSetNetflixOutputCopyProtection},
    {SVM_EV_HANDLE_HDTV_HDCP_ENABLE_FLAG,   ActionHandleHDTVHdcpEnableFlag},
    {SVM_EV_SET_HD_RESOLUTION,              ActionSetAVPortResolution},
    {SVM_EV_GET_EDID,                       ActionGetEDID},
    {SVM_EV_GET_EDID_STATUS,                ActionGetEDIDStatus},
#endif /* HDTV */
    /* The following 4 events were included to fix a dead-lock caused by the
    interface CASM-CORE. The function that requests the tables is a blocking
    function (OSQEasyPostSync) and it's blocking the SVM until the DBM answers
    the event, but the DBM could have been waiting to access the xconnection
    information. This will be fixed properly very soon. */
    {SVM_EV_ENABLE_PMT_SERVICE,             ActionEnablePmtService},
    {SVM_EV_DISABLE_PMT_SERVICE,            ActionDisablePmtService},
    {SVM_EV_ENABLE_CA_SERVICE,              ActionEnableCaService},
    {SVM_EV_DISABLE_CA_SERVICE,             ActionDisableCaService},
    {SVM_EV_AC3_PREFERENCE_CHANGE,          ActionAC3PreferenceChange},
    {HDI_EV_AUDIO_FILE_COMPLETED_XT,        ActionAudioFileCompleted},
    {SVM_EV_NEW_LNB_CONFIG_EX,              ActionNewLnbConfigEx},
    {SVM_EV_LNB_POWER_CTRL,                 ActionSetLNBPower},
#ifdef ENABLE_NWFILE_PLAYBACK
    {SVM_EV_NW_PB_EVENT_HANDLER_GENERIC,    ActionSvmNwfPbkEventHandlerGeneric},
    {SVM_EV_NW_PB_GET_POSITION,             ActionSVMNWPBGetPosition},
    {SVM_EV_NW_PB_SET_POSITION,             ActionSVMNWPBSetPosition},
    {SVM_EV_NW_PB_GET_SPEED,                ActionSVMNWPBGetSpeed},
    {SVM_EV_NW_PB_SET_SPEED,                ActionSVMNWPBSetSpeed},
    {SVM_EV_NW_PB_EVENT_HANDLER_ABR,        ActionSvmNwfPbkEventHandlerAbr},
    {SVM_EV_NW_PB_EVENT_HANDLER_ABR_VOD,    ActionSvmNwfPbkEventHandlerAbrVod},
    {SVM_EV_NW_PB_EVENT_HANDLER_IP_MULTICAST,  ActionSvmNwfPbkEventHandlerIPMulticast},
    {SVM_EV_NW_PB_EVENT_HANDLER_IP_UNICAST,    ActionSvmNwfPbkEventHandlerIPUnicast},
    {SVM_EV_NW_PB_GET_POSITION_EX,          ActionSVMNWPBGetPositionEx},

#endif /* ENABLE_NWFILE_PLAYBACK */
#if ( defined IP_VOD_PLAYER_USED || defined ENABLE_HTTP_PLAYER)
    {SVM_EV_PLAYER_STOP,                   ActionSVMPlayerStop},

#ifdef IP_VOD_PLAYER_USED
    {SVM_EV_PLAYER_SET_SPEED,               ActionSVMPlayerSetSpeed},
    {SVM_EV_PLAYER_PLAY,                    ActionSVMPlayerPlay},
#endif
#ifdef CDI
#ifdef IP_VOD_PLAYER_USED
    {SVM_EV_PLAYER_STREAM_REACHED_EDGE,     ActionSVMPlayerNotifyStreamEdge},
#endif
    {SVM_EV_PLAYER_RUN_XCONN,               ActionSVMPlayerRunXconn},
#else
    {SVM_EV_PLAYER_DECODER_CONTROL,         ActionSVMPlayerDecoderControl},
#endif /* CDI */
#endif/*IP_VOD_PLAYER_USED || ENABLE_HTTP_PLAYER*/
    {SVM_EV_ACTIVATE_SIGNAL_LEVEL_XT,       ActionXtSignalLevelRequest},
    {SVM_EV_SEND_SIGNAL_LEVEL_XT,           ActionXtSignalLevelStatus},

/* GET - IP  CQ1134276 */
#ifdef CDI
    {HDI_EV_IP_FRONT_END_LOCKED_XT,        ActionIPFrontEndLocked},
    {HDI_EV_IP_FRONT_END_NOT_LOCKED_XT,    ActionIPFrontEndNotLocked},
#endif /* CDI */
/* GET - IP  CQ1134276 */

#ifdef ENABLE_CONFIG_DOC_SUPPORT
    {SVM_EV_NEW_CONFIG_DOC_ACQ,             ActionSvmConfigDocAcquired},
#endif /* ENABLE_CONFIG_DOC_SUPPORT */
    {SVM_EV_IPSTATUS_NOTIFICATION,          ActionSVMIpStatusNotification},
    {HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT, ActionDigitalTuneFrontEndLocked},
    {HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT, ActionDigitalTuneFrontEndNotLocked},
    {SVM_EV_PLAY_AUDIO_DATA,                ActionPlayAudioData},
    {SVM_EV_STOP_AUDIO_DATA,                ActionStopAudioData},
    {SVM_EV_REGISTER_SI_MONITORING_TS,      ActionRegisterSIMonitoringTS},
    {SVM_EV_CHECK_NULL_CONSUMER,            ActionCheckNullConsumer},
#ifdef POWER_MGR_SUPPORT
    {SVM_EV_DESTROY_NULL_CONSUMER,          ActionDestroyNullConsumer},
    {SVM_EV_CLOSE_SOCKETS,                  ActionCloseSNTPSockets},
#endif
    {SVM_EV_UPDATE_COMMON_XCONN,            ActionUpdateCommonTableXconnection},
#ifdef EITSC_SCAN_SUPPORT
    {SVM_EV_EITSC_SCAN_START,               EitscScan_ActionStartScan},
    {SVM_EV_EITSC_SCAN_STOP,                EitscScan_ActionStopScan},
    {SVM_EV_EITSC_SCAN_TUNE_TS,             EitscScan_ActionTuneToTS},
#endif /*EITSC_SCAN_SUPPORT*/
#ifdef ENABLE_MHSI_SUPPORT
    {SVM_EV_START_MHSI,                     SVM_MHSI_TakeAction},
    {SVM_EV_STOP_MHSI,                      SVM_MHSI_TakeAction},
#endif
#if defined (STORE_EITPF_DURING_RECORD) || defined (ENABLE_MEDIA_GATEWAY)
    { SVM_EV_NEW_EITPF,                     ActionNewEitPf},
#endif
#ifdef CAL_CONFIG_DOC_SUPPORT
   { SVM_EV_CMDC_NEW_CONFIG_DOC_ACQ,            ActionSvmCMDCConfigDocAcquired},
#endif
/*The Volume Compensation Switch is removed from here as now this event will also be used to update the null ts id
    and null network id from SDTA. The opeartion related to Volume compensation is handled inside ActionNewSdta*/
    {SVM_EV_NEW_SDTA,                       ActionNewSdta},
    {SVM_EV_NEW_SDT,                         ActionNewSDT},
    {SVM_EV_SET_DISEQC_MODE,                ActionSetDiSEqCSwitchMode},    /*CQ968212*/
#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
    /* 3D siganlling Event */
    {SVM_EV_3D_SIGNALLING_STATE,            ActionSignalling3Dstate},
#endif
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    {SVM_EV_EXTERNAL_FRONTEND_UPDATE,       ActionExternalFrontEndUpdate},
#endif
    {SVM_EV_UPDATE_NUM_OF_TUNERS,        ActionUpdateNumerOfTuners},
    {SVM_EV_GET_CONTEXT,                    ActionGetContext},
    {SVM_EV_GET_CONTEXT_ID,                 ActionGetContextID},
    {SVM_EV_GET_USED_CONTEXTS,              ActionGetUsedContexts},
    {SVM_EV_UPDATE_CONTEXT,                 ActionUpdateContext},
    {SVM_EV_SWAP_CONTEXT,                   ActionSwapContexts},
    {SVM_EV_SWAP_CONTEXT_COMPONENTS,        ActionSwapContextComponents},
    {SVM_EV_CREATE_CONTEXT,                 ActionCreateContext},
    {SVM_EV_DESTROY_CONTEXT,                 ActionDestroyContext},
    {SVM_EV_CASM_SET_MAX_ECM_COMPONENTS,    ActionSetMaxEcmComponents},
#ifdef ENABLE_SARFT_SUPPORT
    {SVM_EV_AIT_START_APPLN,                ActionAITStartApplnDownload},
    {SVM_EV_NEW_BAT_FINISH,                 StepScan_ActionBATFinished},
#endif /* ENABLE_SARFT_SUPPORT */
#ifdef ENABLE_DRMSAC_SUPPORT
    {SVM_EV_SAC_STATUS,                 ActionHandleSacStatus},
#endif /* ENABLE_DRMSAC_SUPPORT */
#if defined(ENABLE_DRM_ABR) || defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    {SVM_EV_DRM_LICENSE_ACQUIRED,       Action_VGSS_DrmLicenseAcquired},
    {SVM_EV_VG_SESSION_OPEN_STATUS,     Action_VGSS_HandleVGSessionOpenStatus},
#endif /* ENABLE_DRM_ABR || ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */
    {HDISHIM_EV_ERROR_XT,   ActionXconnError},
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    {SVM_EV_INITIATE_PLAY_TO_HTTP,     ActionInitiatePlayToHttp},
    {SVM_EV_DRM_LICENSE_STATUS,         ActionDRMLicenseStatus},
    {SVM_EV_NW_IP_STATUS_UPDATE,       ActionNWIPStatusUpdateHdlr},/*ULive01926749*/
    {SVM_EV_SET_CORE_NOTIFICATION_CLBK,     ActionRegisterNotificationHandlerCB},
#endif /*defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)*/
#ifdef ENABLE_SYNC_AND_GO
    {SVM_EV_CREATE_PSEUDO_XCONN,            ActionCreatePseudoXconn},
    {SVM_EV_RUN_PSEUDO_XCONN,               ActionRunPseudoXConn},
#endif /* ENABLE_SYNC_AND_GO */
#ifdef ENABLE_CONTENT_STREAMING
    {SVM_EV_REMOTE_ACTION_ERROR,        ActionRemoteActionError},
#endif /* ENABLE_CONTENT_STREAMING */
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    {SVM_EV_LICENSE_DATA_FROM_MGW,       ActionStreamFromVerticalDeviceDRMLicenseData},
    {SVM_EV_PMT_DATA_FROM_MGW,           ActionSetPMTData},
    {SVM_EV_SIGNAL_STATUS_FROM_MGW,      ActionSignalStatusFromMGW},
    {SVM_EV_NW_PB_EVENT_HANDLER_STREAM_FROM_VERTICAL_DEVICE,          ActionSvmNwfPbkEventHandlerStreamFromVerticalDevice},
    {SVM_EV_CADRM_FINGER_PRINT_FROM_MGW,      ActionCADRMFingerPrintFromMGW},
    {SVM_EV_PR_DATA_FROM_MGW,           ActionSetPRData},
#endif
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#if defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)
    {SVM_EV_OFP_FROM_CASM,          Action_OFPFromCasm},
#endif
#endif
#ifdef ENABLE_DATA_SERVICE
    {SVM_EV_DATA_SERVICE_PMT_RECEIVED,  ActionDataServicePmt},
#endif /* ENABLE_DATA_SERVICE */
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
    {SVM_EV_XTVSIZE,   ActionXtvSize},
#endif /* ENABLE_DATA_SERVICE */
#ifdef ENABLE_IP_HEARTBEAT_SUPPORT
    {SVM_EV_BG_PING_POLL_TIMER_EXPIRED,            ActionPingPollTimerExpired},
    {SVM_EV_PING_RESPONSE_STATUS,            ActionPingResponseHandler},
#endif
#ifdef IP_STACK_USED
    {SVM_EV_NW_IP_STATUS_UPDATE,            ActionNWIPStatusHdlr},
#endif
    {SVM_EV_CADRM_VIEWING_PROBLEM,          ActionCADRMViewingproblem},
    {SVM_EV_CADRM_FINGER_PRINT,          ActionCADRMFingerPrint},
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    {SVM_EV_CHECK_COMMON_XCONN_ON_SIGNAL_LOSS,  ActionCheckCommonXconnOnSignalLoss},
    {SVM_EV_XCON_RECONFIG_RESOURCE,          ActionReConfigResForExistingXcon},
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
#ifdef ENABLE_HOME_TS_UPDATE
    {SVM_EV_HTUPDATE_ON_SIGNAL_LOSS,          ActionHtUpdateOnSignalLoss},
#endif /*ENABLE_HOME_TS_UPDATE*/
    {SVM_EV_REGISTER_FRONT_END_TYPES,             ActionRegisterFrontEndTypes},
    {SVM_EV_SET_PLAY_POSITION,             ActionSVMSetPlayPosition},
    {SVM_EV_SET_PLAY_SPEED,                ActionSVMSetPlaySpeed},
#ifdef ENABLE_USB_MEDIAPLAYBACK_SUPPORT
    {SVM_EV_MASS_STORAGE_DEVICE_ATTACH_NOTIFICATION,       ActionSVMHandleMassStorageDeviceAttachNotification},
#endif
    {SVM_EV_NEW_PAT,                            StepScan_ActionNewPat},
    {SVM_EV_NEW_PAT_TIMEOUT,                StepScan_ActionPATTimeout},
    {SVM_EV_STEP_SCAN_TUNE_NEXT_INDEX,                StepScan_TuneToNextIndex},
#ifdef ENABLE_MEM_STATS
    {SVM_EV_PERIODIC_MEM_STATS,       ActionSvmPeriodicMemStats},
#endif /* ENABLE_MEM_STATS */
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
    {SVM_EV_ENABLE_IPC_DLD,            ActionEnableIpcSwDldConnection},
    {SVM_EV_DISABLE_IPC_DLD,          ActionDisableIpcSwDldConnection},
#endif
    {SVM_EV_HDW_CTRL_ACTION,          ActionControlHardwareDevices},
    {SVM_EV_AUDIO_RESOURCE_RELEASE,     ActionAudioResourceRelease},
    {SVM_EV_AUDIO_RESOURCE_REACQUIRE,   ActionAudioResourceReacquire},
    {SVM_EV_CONTROL_GFX_CLIENTS,        ActionControlGraphicsClients},
    {SVM_EV_SWITCH_XSYSTEM_MODE,          SwitchXSystemMode},

    /* BEGIN_IRIS_LIVE */
    /* PURPOSE: To handle CLOCK_PRIMED and VIDEO_PARAM_UPDATE from SHIM */
#if defined(FEATURE_DAI_SDK) || defined(IRIS_LIVE)
    {HDI_EV_CLOCK_PRIMED_XT,                ActionClockSyncPrimed},
    {HDI_EV_VIDEO_PARAMS_UPDATES_XT,        ActionVideoParamsChanged},
#endif /* FEATURE_DAI_SDK || IRIS_LIVE */
    /* END_IRIS_LIVE */

#ifdef ENABLE_USBCAM_SUPPORT
    {SVM_EV_USB_CAM_UNKNOWN_CAS,              ActionNotifyUnknownCAS},
    {SVM_EV_USB_CAM_ATTACH_NOTIFICATION,   ActionHandleUsbCamDetection},
#endif/* ENABLE_USBCAM_SUPPORT */
    {SVM_EV_NONE,                           NULL} /* terminate list */
};



/* Function Prototype */

static void InitialiseSVM(void);

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void RegisterSVMCbWithPowerMgr(void);
#ifdef POWER_MGR_SUPPORT
static STATUS SvmPowerMgrCB(POWER_STATES power_state);
static STATUS SVMCloseSNTPSockets(void);
static STATUS SVMDestroyNullConsumer(void);
extern POWER_MGR_RET_STATUS PowerMgr_CoreCallback(OPERATING_MODES mode, POWER_MGR_CLIENT_ID client_id);
static STATUS SVMCreateNullConsumer(void);
static STATUS SVMSetCommanTablePriority(void);
#endif

int SendVerifierEventToPSC(ULONG event_id, UBYTE *payload);

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE svc_events[SVC_MAX_EVENT+1];
EVENT_PROFILING svc_event_profile = {
                                        "ServiceMonitor",
                                        SVC_MAX_EVENT,
                                        0,
                                        svc_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

#ifdef ENABLE_GSA_SUPPORT
#ifdef ENABLE_PCDB_SUPPORT
/* ULive01734215-CLONE of 1723148: Moving PCDB Plug In to GSA as GSA DVR Plug In */
/* This should be moved along with GSA Init */
extern PUBFUNC XSTATUS GSA_DVR_PLUGIN_Init(void);
#endif /* ENABLE_PCDB_SUPPORT */
#endif /* ENABLE_GSA_SUPPORT */

#ifdef ENABLE_LOCALSI_PLUGIN
extern STATUS GSA_LOCALSI_PLUGIN_Init(void);
#endif
#ifdef POWER_MGR_SUPPORT
extern void ClearPnPDevices();
#endif
/*******************************************************************************
 *
 *  Function Name : ServiceMonitorTask
 *  Description   : The Service Monitor task event handler which also invokes
 *                  any initialisation required for the Service Monitor task.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ServiceMonitorTask(void *data)
{
    EVENT_HANDLER *h;
    SVM_PL_SYNC_RETURN return_payload;
    OSMsg *msg;
    UBYTE err;
    ULONG event;
    void *payload;
    STATUS handler_status;
#ifdef SW_WATCHDOG_SUPPORT
    UBYTE sui8SW_WDT_TaskBitPosition;
    ULONG evt;
#endif  /* SW_WATCHDOG_SUPPORT */

    /* Wait for the task syncronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);

    InitialiseSVM();

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    InitFrontEndForNullCons();
    InitFrontEndForHybridService();
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

#ifdef SW_WATCHDOG_SUPPORT
    sui8SW_WDT_TaskBitPosition = SW_WDT_GetTaskBitIdPosition ();
#endif  /* SW_WATCHDOG_SUPPORT */

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    /* Enter an endless loop */
    while (1)
    {
        /* ULive00854217 */
#ifdef SW_WATCHDOG_SUPPORT
        /* wait to extract an event from the SVM queue */
        msg = OSQPend(SVM_EV_QUEUE, SVM_QUEUE_TIMEOUT, &err);
        evt = (msg == NULL) ? 0 : msg->msg_ev;
        SW_WDT_SetAlive(sui8SW_WDT_TaskBitPosition, evt);
#else
        msg = OSQPend(SVM_EV_QUEUE, NO_TIMEOUT, &err);
#endif  /* SW_WATCHDOG_SUPPORT */

        if(msg != NULL)
        {
            /* Used for event profiling */
            EVENT_TRACE_SET_IN_TIME(svc_event_profile, msg->msg_ev);


            event = msg->msg_ev;
            payload = msg->msg_pl;

            /* set handler location and find the event handler if possible */
            h = svm_handler;
            handler_status = NOT_OK;
            while(h->Handler)
            {
                if (event == h->event)  /* found handler */
                {
                    handler_status = (*h->Handler)(payload);
                    break; /* from while loop */
                }
                else
                {
                    h++; /* try next handler */
                }
            }

            /* If using a pending mailbox then get the function status and */
            /* return it to the APPLICATION */
            if (msg->mailbox)
            {
                return_payload.status = handler_status;
                OSSyncResponse(&return_payload, sizeof(return_payload), msg->mailbox,
                                SVM_TASK, 0, SVM_EV_SYNC_RETURN, msg->mb_count);
            }
            /* Free the messagebuffer if there is a message */
            if (msg)
            {
                OSFreeMsgBuffer(msg);
            }


            /* Used for event profiling */
            EVENT_TRACE_SET_OUT_TIME(svc_event_profile);

        }
    }
}

#ifdef IP_STACK_USED
static STATUS ActionNWIPStatusHdlr(void *payload)
{
    STATUS status = NOT_OK;
    SHORT ip_status = NU_IP_STATUS_UNKNOWN;

    ip_status = *((SHORT*)payload);

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    if((NU_IP_EV_IPADDR_NEW_IP == ip_status) || (NU_IP_EV_IPADDR_NEW_STATIC_IP == ip_status) ||
        (NU_IP_EV_CARRIER_LOST == ip_status))
    {
        status = ActionNWIPStatusUpdateHdlr(payload);
    }
#endif

#ifdef ENABLE_IP_HEARTBEAT_SUPPORT
    status = ActionNWIPStatusHandler(ip_status);
#endif

    return OK;
}

static STATUS IpStatusNotifyCB(NU_INTERFACE_TYPE interface_type, SHORT new_status)
{
    OS_STATUS post_status = NOT_OK;
    STATUS status = OK;

    API_SERVMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                     "IpStatusNotifyCB",
                                     "interface_type[%d] new_status[%d]",
                                     interface_type, new_status));

    DHCPErrorCodeCB(interface_type, new_status);

    if (NU_IF_TYPE_ETHERNET_0 == interface_type)
    {
        /* Post to SVM task and release the NetUtil task */
        post_status = OSQEasyPost((void*)&new_status, sizeof(SHORT), SVM_EV_QUEUE,
                     OSGetTaskID(), SVM_TASK, SVM_EV_NW_IP_STATUS_UPDATE);

        if(OK != post_status)
        {
            CORE_DBG_HB((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "IpStatusNotifyCB","OSQEasyPost() failed for SVM_EV_NW_IP_STATUS_UPDATE !!!"));
            status = NOT_OK;
        }
    }

    CORE_DBG_HB((CORE_SEVERITY_NONE, INS_FILE_LINE, "IpStatusNotifyCB","Exit"));
    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : InitialiseSVM
 *  Description   : Setup any preferences stored in NVRAM for SVM language
 *                  handling functions
 *  Parameters    : NONE
 *  Changes       : stored_audio_language, stored_subtitles_language (INDIRECTLY)
 *  Returns       : NONE
 *
 ******************************************************************************/
static void InitialiseSVM(void)
{
    const MW_APPLICATION_DESC mwApplDesc = {0x0001}; /* Dummy value */
#ifdef IP_STACK_USED
    ULONG cb_handle = 0;
#endif
#ifdef ENABLE_MHC_SUPPORT
    MHC_API_TAG data = NULL;
#endif
    /* Initialise OSD langauge which is in textobj.c */
    /* This is done for the GUI as it has no task of its own */
    InitialiseOSDLanguage();
    XCInitXConnectionsAndTimers();

    /*Initialise SVM modules structure for all modules*/
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    InitSVMModules();
    XCInitResources();
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    /* Initialise all the contexts*/
    InitialiseContexts();

    /* Initialise AV output control */
    InitialiseAVOutputControl();

    /* Initialise the favourites search arrays */
    InitialiseFavouritesSearchArrays();

    /* CQ481536: Enable Auto command LED by default */
     (void)ConfigureAutoCommandIndicator(TRUE);

    /* initialise pmt playback control array */
    InitialisePmtPlaybackArray();

    /* initialise array of triggers. Triggers are used by PSC to start/stop program record */
    /* InitialiseTriggerArray(); */

    DetermineAudioDecoderSupport();

    /* initialise callback function to send to the PSC the events coming from the Verifier */
    CA_NotifyN3T009Event(SendVerifierEventToPSC);

    /* Notify PSC that Application is starting */
    X48_Notify_Application_Starting (&mwApplDesc);

    SVM_RegisterDiagnosticHandler(SVM_DiagnosticsHandler);

#ifdef ENABLE_NWFILE_PLAYBACK
    InitializeABRDiagSemaphore();
#endif /*ENABLE_NWFILE_PLAYBACK*/

    /*
        This feature is valid scenario only if we have ip stack used.
        In boxes which doesnt use ip stack doesnt need to do this
    */
#ifdef PASSIVE_STANDBY_SUPPORT
    DeterminePowerDeviceConfig();
#endif

#ifdef IP_STACK_USED
    NUIPStatusInit();
    NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0,IpStatusNotifyCB,&cb_handle);
#endif

#ifdef HOST_CONFIG_SUPPORTED
    InitialiseHostsEntry();
#endif

#ifdef HDTV
    HDTVInitialise();
#endif
/* Panorama Corediag Remote Diagnostics */
#ifdef REMOTE_PANORAMA
    COREDIAG_CoreClient_Init();
#ifdef XDIAG_EARLY_INIT
    // This API installs a permanent first level interface to panorama so that the actual interface will be installed to this layer when usb inserted
    XDIAG_Early_Init();
#endif
#endif
    InitPMTSemaphore();

#ifdef BFS_USED
    /* CQ 892697 - NDS Dynamic Lite Implementation ( BFS Partition ) */
    BFSInit();
#endif

#ifdef ENABLE_MHC_SUPPORT
    MHC_RunLevelRequest(MHC_RUN_LEVEL_INITIALISE, 0);
    MHC_RunLevelRequest(MHC_RUN_LEVEL_PREPARE, 0);
    MHC_RunLevelRequest(MHC_RUN_LEVEL_ACTIVE, 0);

#if (BOX_TYPE == xtv)
    MHC_RunLevelRequest(MHC_RUN_LEVEL_PVR, 0);
#endif

    MHC_API_Init(data);
#endif /* ENABLE_MHC_SUPPORT */
#ifdef ENABLE_MHSI_SUPPORT
    SVM_MHSI_Initialize();
#endif
#ifdef ENABLE_MHC_SDLM_CLIENT
    SVM_SDLM_Initialize();
#endif

#ifdef ENABLE_SUBTITLE_TRANSCODING
    SVM_CAPTRANS_Initialise();
#endif

#ifdef ENABLE_GSA_SUPPORT
    (void)GSA_API_Init();

#if (defined (ENABLE_CMDC_SUPPORT) || (ENABLE_GSA_PURCHASE_HISTORY_SUPPORT))
    (void)GSA_CMDC_Plugin_Init();
#endif /* ENABLE_CMDC_SUPPORT */

#ifdef ENABLE_PCDB_SUPPORT
    /* ULive01734215-CLONE of 1723148: Moving PCDB Plug In to GSA as GSA DVR Plug In */
    /* This should be moved along with GSA Init */
    /*lint -e746 -e718*/
    (void)GSA_DVR_PLUGIN_Init();
    /*lint +e746 +e718*/
#endif /* ENABLE_PCDB_SUPPORT */

#ifdef ENABLE_LOCALSI_PLUGIN
    GSA_LOCALSI_PLUGIN_Init();
#endif

#endif /* ENABLE_GSA_SUPPORT */


#if (defined(ENABLE_DUPMC)||defined(ENABLE_DUPM_CMDC_AGENT))
    DUPM_Init();
#endif

#ifdef ENABLE_MDM_SUPPORT
    (void)API_MDM_Init();
#endif /* ENABLE_MDM_SUPPORT */

#ifdef ENABLE_IFCC_SUPPORT
    API_IFCC_Init();
#endif /* ENABLE_IFCC_SUPPORT */

#ifdef POWER_MGR_SUPPORT
    (void)PowerManager_RegisterCallback(POWER_MGR_CLIENT_CORE,  PowerMgr_CoreCallback);
#endif /* POWER_MGR_SUPPORT */

    /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
    RegisterSVMCbWithPowerMgr();

#ifdef ENABLE_HTTP_SERVER
    /* Initialize HTTP server task */
    HTTPSERVER_API_Init();
#endif /* ENABLE_HTTP_SERVER */

#ifdef ENABLE_HTTP_SERVER_AGENT
    /* Initialize HTTP server agent */
    HSA_Init();
#endif /* ENABLE_HTTP_SERVER_AGENT */

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    SVM_TranscoderInit();
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY)
    SVM_PlayToHttpInit();
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO || defined(ENABLE_MEDIA_GATEWAY) */

#if defined(ENABLE_DRM_ABR) || defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_MEDIA_GATEWAY)
    VGSS_DRMInfo_InitFreeObjects();
#endif /* ENABLE_DRM_ABR */

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    SVMHNSM_InitializeLicenseDataObject();
#endif

#ifdef ENABLE_FTM_SUPPORT
    FTM_InitialiseTunerData();
#endif

#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE
    InitAudioLangDataStruct();
#endif

#ifdef ENABLE_ENC_SUPPORT
        (void)MDM_ENC_API_Init();
#endif

#ifdef ENABLE_VOICE_COMMAND
    (void)VCPWSC_Init();
#endif

#ifdef ENABLE_LONG_KEY_PRESS_BEHAVIOR
    (void)KH_PopulateLongKeyPressConfig();
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_INITSVM_COMPLETE);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    (void) SVM_XCON_RESMON_Init();
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
}



/******************************************************************
 * Function Name : RegisterSVMCbWithPowerMgr

 * Description   : This function registers with Power manger for standby notification.

 * Parameters    : NONE

 * Returns       : NONE
*******************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void RegisterSVMCbWithPowerMgr(void)
{
#ifdef POWER_MGR_SUPPORT
    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "-> RegisterSVMCbWithPowerMgr",
                    "Entry"));
    if (OK != PowerManager_CoreInternalRegisterCallback(POWER_MGR_INTERNAL_SVM, SvmPowerMgrCB))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "RegisterSVMCbWithPowerMgr",
                        "PowerManager_CoreInternalRegisterCallback status NOT OK !!!!!"));
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "<- RegisterSVMCbWithPowerMgr",
                    "Exit"));
#endif
}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : SvmPowerMgrCB
 *  Description   : Callback registered with power manager for notifying system standby
 *                  CQ1289146
 *
 *  Parameters    : power_state
 *
 *  Returns       : OK on successful sockets closure, else NOT_OK
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS SvmPowerMgrCB(POWER_STATES power_state)
{
    STATUS status = OK;

    PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"-> SvmPowerMgrCB","Entry  mode %d time %d", power_state, OSTimeGet()));

    if ((STANDBY_TO_SHUTDOWN == power_state) || (STANDBY_TO_SUSPEND == power_state))
    {
        status = SVMCloseSNTPSockets();

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        SVM_XCON_RESMON_Suspend();
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        status |= SVMDestroyNullConsumer();
        ClearPnPDevices();
    }
    if ((SUSPEND_TO_STANDBY == power_state) || (SUSPEND_TO_NORMAL == power_state))
    {
        status = SVMSetCommanTablePriority();

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        SVM_XCON_RESMON_Resume();
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        status |= SVMCreateNullConsumer();
    }
    PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"-> SvmPowerMgrCB","Exit  mode %d time %d", power_state, OSTimeGet()));
    return status;
}

/*******************************************************************************
  *
  *  Function Name : SVMCloseSNTPSockets
  *  Description   : Terminates the SNTP task and closes the SNTP data and queue sockets.
  *                  CQ1289146
  *
  *  Parameters    : none
  *  Changes       :
  *  Returns       : OK on successful functionality, else NOT_OK
  *
  ******************************************************************************/
static STATUS SVMCloseSNTPSockets(void)
{
    STATUS status = OK;
    ULONG return_event = 0;
    SVM_PL_SYNC_RETURN return_payload = {NOT_OK};

    PWR_MGR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"-> SVMCloseSNTPSockets","Entry time %d", OSTimeGet()));
    status = OSQEasyPostSyncTimeout(NULL,
                                        0,
                                        SVM_EV_QUEUE,
                                        OSGetTaskID(),
                                        SVM_TASK,
                                        SVM_EV_CLOSE_SOCKETS,
                                        &return_event,
                                        &return_payload,
                                        sizeof(SVM_PL_SYNC_RETURN),
                                        OS_NO_TIMEOUT);

    if(OK == status)
    {
        status = return_payload.status;
    }
    else
    {
        status = NOT_OK;
        PWR_MGR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVMCloseSNTPSockets",
                    "ERROR: SUSPICOUS!!! OSQEasyPostSyncTimeout failed with status = %d", status));
    }
    PWR_MGR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"<- SVMCloseSNTPSockets","Exit ret_status=%d time %d",status, OSTimeGet()));

    return status;
}

/*******************************************************************************
  *
  *  Function Name : SVMDestroyNullConsumer
  *  Description   : Destroys NULL consumer and releases the tuner and demux.
  *                  Internally posts a sync event to dbm to release all
  *                  section filters of the currently used demux.
  *
  *  Parameters    : none
  *  Changes       :
  *  Returns       : OK if NULL consumer is present and destroyed the same
  *                : This function only tells DBMAN about NULL consumer
  *                  destruction
  *
  ******************************************************************************/
static STATUS SVMDestroyNullConsumer(void)
{
    SVM_PL_SYNC_RETURN                return_payload = {NOT_OK};
    ULONG                             ret_ev = 0;
    STATUS                            ret_status = OK;
    STATUS                            post_status = OK;

    PWR_MGR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"-> SVMDestroyNullConsumer","time %d", OSTimeGet()));

    /* Destroy the null consumer, free all the associated filters and the resources. */
    post_status = OSQEasyPostSyncTimeout(NULL,
                                           0,
                                           SVM_EV_QUEUE,
                                           APP_TASK,
                                           SVM_TASK,
                                           SVM_EV_DESTROY_NULL_CONSUMER,
                                           &ret_ev,
                                           &return_payload,
                                           sizeof(SVM_PL_SYNC_RETURN),
                                           OS_NO_TIMEOUT);
    if(post_status == OK)
    {
       ret_status = return_payload.status;
    }
    else
    {
        ret_status = NOT_OK;
        PWR_MGR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVMDestroyNullConsumer",
                    "ERROR: SUSPICOUS!!! OSQEasyPostSyncTimeout failed with status = %d", post_status));
    }

    PWR_MGR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"-> SVMDestroyNullConsumer","ret_status %d time %d", ret_status, OSTimeGet()));
    return (ret_status);
}

/*******************************************************************************
  *
  *  Function Name : SVMCreateNullConsumer
  *  Description   : This function tries to create common xconnection.
  *
  *  Parameters    : none
  *  Changes       :
  *  Returns       : OK if the event is posted successfully
  *
  ******************************************************************************/
static STATUS SVMCreateNullConsumer(void)
{
    STATUS status = OK;

    if (OK != OSQEasyPost(NULL, 0, SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_CHECK_NULL_CONSUMER))
    {
		PWR_MGR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"SVMCreateNullConsumer","Posting SVM_EV_CHECK_NULL_CONSUMER failed time %d", OSTimeGet()));
        status = ERROR;
    }

    return status;
}

/*******************************************************************************
  *
  *  Function Name : SVMSetCommanTablePriority
  *  Description   : This function informs DBMAN to Bump Up the common SI subtables
  *                  scheduling priorities
  *
  *
  *  Parameters    : none
  *  Changes       :
  *  Returns       : OK if the event is posted successfully
  *
  ******************************************************************************/
static STATUS SVMSetCommanTablePriority(void)
{
    STATUS status = OK;
    OS_STATUS post_status = OK;

    if (OK != OSQEasyPost(NULL, 0, DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK,
                    DBM_EV_BUMP_UP_COMMON_TABLES_PRIORITIES))
    {
		PWR_MGR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"SVMCreateNullConsumer","Posting DBM_EV_BUMP_UP_COMMON_TABLES_PRIORITIES failed time %d", OSTimeGet()));
        status = ERROR;
    }

    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : SendVerifierEventToPSC
 *  Description   : Callback function that will be called from CASM and it will
 *                  send Verifier events to PSC.
 *  Parameters    : event_id, payload
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
int SendVerifierEventToPSC(ULONG event_id, UBYTE *payload)
{
    XHANDLE handle;

    memcpy((void *)&handle, (void *)payload, sizeof(XHANDLE));

#if 0
    X48_NotifyCaBroadcast(event_id, handle);
#else
    X48_Notify_CA_Message(event_id, handle);
#endif
    return OK;
}

/*CQ1493527-Enhancement of 10+ audio and 10+ subtitle support in Core*/
/*******************************************************************************
 *
 *  Function Name : CORE_SetMaxEcmComponentsToSvm
 *  Description   : To set the max ECM components to servmon task .
 *  Parameters    : max_components
 *  Changes       : NONE
 *  Returns       : NONE
 *
 ******************************************************************************/
void CORE_SetMaxEcmComponentsToSvm(int max_components)
{
    (void)OSQEasyPost(&max_components,
                      sizeof(max_components),
                      SVM_EV_QUEUE,
                      OSGetTaskID(),
                      SVM_TASK,
                      SVM_EV_CASM_SET_MAX_ECM_COMPONENTS);
}

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
/******************************************************************************
 * Function: ActionRegisterNotificationHandlerCB
 ******************************************************************************/
 /*!
 *  Function Name       . ActionRegisterNotificationHandlerCB
 *  \brief              . This API will be used by Application to set the
 *                        middleware notfication callback handler function.
 *
 *  \param[in]      payload     - String carrying client name.
 *
 *  \return         STATUS		  ILLEGAL_FEATURE/ ILLEGAL_PARAMETER /
 *                                STATUS_NOT_HANDLED / OK
 *
 *
 ******************************************************************************/
static STATUS ActionRegisterNotificationHandlerCB(void *payload)
{
    STATUS status = STATUS_NOT_HANDLED; /* In case if there is no slot avaliable for ClBk registeration */
    UBYTE client_index = 0;
    SVM_PL_CORE_NOTIFICATION_CLBK *notification_clbk =
                                (SVM_PL_CORE_NOTIFICATION_CLBK*) payload;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "ActionRegisterNotificationHandlerCB", " Entry"));

    if (NULL == notification_clbk)
    {
        status = ERROR;
    }
    else
    {
        API_SERVMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "ActionRegisterNotificationHandlerCB",
                         " client [%s], event_mask [%x], notify_cb [%x]",
                         notification_clbk->client, notification_clbk->event_mask,
                         notification_clbk->notify_cb));

        if (isClientAlreadyRegistered(notification_clbk->client, &client_index))
        {
            /* Check if call is for deregisteration */
            if (NULL == notification_clbk->notify_cb)
            {
                /* If event masks match deregister completely */
                if (notification_clbk->event_mask
                        == f_core_event_clbk_handlers[client_index].event_mask)
                {
                    memset(&f_core_event_clbk_handlers[client_index], 0,
                           sizeof(CORE_EVENT_CLBK_HANDLER_t));

                    API_SERVMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                     "ActionRegisterNotificationHandlerCB",
                                     " DeRegister completely client [%s]",
                                     notification_clbk->client));
                }
                else
                {
                    /* It's partial deletion, just update event mask */
                    f_core_event_clbk_handlers[client_index].event_mask &= !(notification_clbk->event_mask);

                    API_SERVMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                     "ActionRegisterNotificationHandlerCB",
                                     " Partial DeRegister client [%s]",
                                     notification_clbk->client));
                }
                status = OK;
            }
            else
            {
                /* Client is already copied, just append mask */
                f_core_event_clbk_handlers[client_index].event_mask |= notification_clbk->event_mask;
                f_core_event_clbk_handlers[client_index].notify_cb = notification_clbk->notify_cb;
                status = OK;
                API_SERVMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                 "ActionRegisterNotificationHandlerCB",
                                 " Partial DeRegister client [%s]",
                                 notification_clbk->client));

            }
        }
        else
        {
            /* New Client find free slot, to add */
            for (client_index = 0; client_index < MAX_CORE_EVENT_HANDLERS; client_index++)
            {
                /* If there is a free slot */
                if (!strlen(f_core_event_clbk_handlers[client_index].client))
                {
                    strncpy(f_core_event_clbk_handlers[client_index].client,
                            (char *)notification_clbk->client, MAX_NOTIFICATION_CLIENT_NAME_LENGTH);
                    f_core_event_clbk_handlers[client_index].event_mask =
                            notification_clbk->event_mask;;
                    f_core_event_clbk_handlers[client_index].notify_cb =
                            notification_clbk->notify_cb;

                    status = OK;

                    API_SERVMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                     "ActionRegisterNotificationHandlerCB",
                                     " New Client Register [%s]",
                                     notification_clbk->client));

                    break;
                }
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                     "ActionRegisterNotificationHandlerCB", "Exit status = [%s]",
                     status));

    return status;
}

/****************************************************************************
 *
 *  Function Name : isClientAlreadyRegistered
 *  Description   : Check if client is already registered, if yes update index!
 *
 *  Arguments     : client  - String carrying client name.
 *                  index   - Out param, in case if clinet with same name is
 *                            registered client index is returned.
 *  Returns       : true    - If client is already registered.
 *                  flase   - If client is not registered.
 *
 ******************************************************************************/
/* @brief : Check if client is already registered, if yes update index! */
static BOOLEAN isClientAlreadyRegistered(const UBYTE* const client, UBYTE *client_index)
{
    int count = 0;
    BOOLEAN is_registered = FALSE;

    for (count = 0; count < MAX_CORE_EVENT_HANDLERS; count++)
    {
        if (!(strncmp((char *)client, f_core_event_clbk_handlers[count].client,
                       MAX_NOTIFICATION_CLIENT_NAME_LENGTH)))
        {
            is_registered = TRUE;
            *client_index = count;
            break;
        }
    }
    return (is_registered);
}
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

/****************************************************************************
 *
 *  Function Name : SendToAppNotificationHandler
 *  Description   : Sends the event to the app notification handler registered
 *                  with core.
 *
 *  Arguments In  : event       - event to be sent
 *                : payload     - payload of the event
 *
 ******************************************************************************/
STATUS SendToAppNotificationHandler(ULONG event, void *payload)
{
    STATUS status = ERROR;

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    UBYTE client_index = 0;
    bool notified = false;

    for (client_index = 0; client_index < MAX_CORE_EVENT_HANDLERS; client_index++)
    {
        if (((event & f_core_event_clbk_handlers[client_index].event_mask) == event)
                && (NULL != f_core_event_clbk_handlers[client_index].notify_cb))
        {
            /* Latch, updates only once */
            if (notified == false)
            {
                notified = true;
                status = OK;
            }
            status |=
                f_core_event_clbk_handlers[client_index].notify_cb(event, payload);
        }
    }
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

    return status;
}

/*********************************************************************
* Function: ActionXconnError
* Description: This is the function executed when the event
*              HDISHIM_EV_ERROR_XT arrives from SHIM.
*              It checks if the involved file is a producer or a
*              consumer and it calls the private function in the
*              file object to process the envent.
* Returns:
*   OK
*   PARAMETER_ERROR
*   void  *payload
*********************************************************************/
static STATUS ActionXconnError(void *payload)
{
    PRODUCER_CLASS *prod_class;
    CONSUMER_CLASS *cons_class;
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;
    XCONNECTION xconnection;
    HDISHIM_FILE_STATUS error;

    /* Extract xconnection and error from payload */
    xconnection = ((HDISHIM_PL_ERROR_XT *)payload)->xconnection;
    error = ((HDISHIM_PL_ERROR_XT *)payload)->error;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXconnError", "xconn:%d error:%d", xconnection,error));

    status = XCGetCoreConnection(xconnection, &pcc);

    if (status == OK)
    {
        if(OK == RESGetProducerClass(pcc->pprod->prod_device.dev_type,pcc->pprod->prod_device.dev_sub_type,&prod_class))
        {
            if((prod_class->xconn_error!=NULL)&&(pcc->pprod!=NULL))
            {
                (*(prod_class->xconn_error))(pcc->pprod, error);
            }
        }
        if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
        {
            if((cons_class->xconn_error!=NULL)&&(pcc->pcons!=NULL))
            {
                (*(cons_class->xconn_error))(pcc->pcons, error);
            }
        }
    }
    else    /* error, invalid xconnection */
    {
        status = PARAMETER_ERROR;
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXconnError", "XCGetCoreConnection returned NOT_OK"));
    }

    return(status);
}

#ifdef ENABLE_MEM_STATS
void SvmPeriordicMemStats(void)
{
    printf("MEM_STATS %s : %s (%d) \n", __FILE__, __FUNCTION__, __LINE__);
    if(OSQEasyPost (NULL,
        0,
        SVM_EV_QUEUE,
        SVM_TASK,
        SVM_TASK,
        SVM_EV_PERIODIC_MEM_STATS)!= OK)
    {
        printf("MEM_STATS %s : %s (%d) : SVM_EV_PERIODIC_MEM_STATS posting failed\n", __FILE__, __FUNCTION__, __LINE__);
    }
}

void PrintLocalTimeString(void)
{
    struct tm ansi_time;
    if(OK == CORE_GetLocalTime(&ansi_time))
    {
        printf("Local time : (%d : %d : %d) : %dhr : %dmin : %dsec\n",
            (1900+ansi_time.tm_year), (ansi_time.tm_mon+1), ansi_time.tm_mday,
            ansi_time.tm_hour,ansi_time.tm_min,ansi_time.tm_sec);
    }
}

static STATUS ActionSvmPeriodicMemStats(void *payload)
{
    payload = payload;  /*to Remove lint warning 715*/

    printf("MEM_STATS %s : %s (%d) \n", __FILE__, __FUNCTION__, __LINE__);
    printf("\n===================  MEM_STATS start  ===================\n");

    PrintLocalTimeString();
    printf("OSTimeGet() = %d \n",OSTimeGet());

    Mem_Stats_CMI();
#ifdef ENABLE_FEATURE_VOD_PHASE3
    Mem_Stats_VODDB_SQLite();
    printf("\n");
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
#ifdef CDB_USED
    Mem_Stats_CDB_SQLite();
#endif /* CDB_USED */
    Mem_Stats_DynamicCanvasList();

    printf("===================  MEM_STATS end   ====================\n\n");
}
#endif /* ENABLE_MEM_STATS */

/*********************************************************************
* Function   : ActionControlGraphicsClients
* Description: Enables/Disables the graphics operations from MW clients,
*              Clients are Covert/Overt Finger Print, Subtitle, Teletext etc.
* Returns    : OK
*              NOT_OK
*
*********************************************************************/
static STATUS ActionControlGraphicsClients(void *payload)
{
    STATUS status = OK;
    SVM_PL_CONTROL_GFX_CLIENTS *control_gfx_clients =
                                (SVM_PL_CONTROL_GFX_CLIENTS*) payload;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "ActionControlGraphicsClients", " Entry"));

    API_SERVMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "ActionControlGraphicsClients",
                     "control_gfx_clients enable [%d]",
                     control_gfx_clients->enable));
    do
    {
        /* COVERT FP */
        status = CA_EnableCovertFP(control_gfx_clients->enable);
        if(OK != status)
        {
            API_SERVMON_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "ActionControlGraphicsClients", "CA_EnableCovertFP status = [%d]",
                             status));
            break;
        }

        /* OVERT FP */
        status = CA_EnableOvertFP(control_gfx_clients->enable);
        if(OK != status)
        {
            API_SERVMON_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "ActionControlGraphicsClients", "CA_EnableOvertFP status = [%d]",
                             status));
            break;
        }
    }while(0);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                     "ActionControlGraphicsClients","Exit status = [%d]",
                     status));
    return status;
}

