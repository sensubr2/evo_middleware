/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  App Manager Interface Implementation                *
*  File Name           :  APPMGRImpl.c                                        *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :   App Manager Interface Implementation functions     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.8  $$Author:   satisha  $$Date:   Jun 25 2007 20:09:26  $ *
*                                                                             *
******************************************************************************/
#include <string.h>
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#ifdef FEATURE_METADATA_IMAGE_CACHING
#include <nds/xstd.h>

#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#endif /*FEATURE_METADATA_IMAGE_CACHING*/

#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiusrio.h"
#include "appmgr.h"
#include "api_ieng.h"
#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "appmgrimplvod.h"
#endif /* #if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD)) */
#ifdef FEATURE_IP_HTTP_TS_PLAYBACK
#include "appmgrmedia.h"
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK */
#include "apicagen.h"
#include "apidld.h"
#include "apidev.h"
#include "api_ffs.h"
#include "locator.h"


#include "apiprov.h"
#include "apicaprv.h"
#include "apicontext.h"
#ifdef FEATURE_METADATA_IMAGE_CACHING
#include "apimdm.h"
#endif /*FEATURE_METADATA_IMAGE_CACHING*/

#ifdef FEATURE_IP_SUPPORT
#include "apioig.h"
#include "apierror.h"
#include "appip.h"
#endif /* FEATURE_IP_SUPPORT */

#include "brow_lib.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#ifdef FEATURE_IP_SUPPORT
#include "ip.h"
#endif /* FEATURE_IP_SUPPORT */
#include "bmail.h"
#include "istorage.h"
#include "parental.h"
#include "videoguard.h"
#include "purchase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "stream.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvdevicevalidation.h"

#ifdef FEATURE_GIRGIT_1_0
#include "respool.h"
#endif
#include "states.h"
#include "system.h"
#include "apiams.h"
#include "blocked.h"
#include "favourites.h"
#include "onsim.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"

#ifdef FEATURE_OVERLAY_APP
#include "overlayapp.h"
#endif /* FEATURE_OVERLAY_APP */

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

#include "appmgrevent.h"
#include "apihdtv.h"
#include "swdownload.h"

#ifdef FEATURE_RESOURCE_POOL
#include "resourcepool.h"
#endif
#include "leddisplaycontroller.h"

#ifdef FEATURE_METADATA_IMAGE_CACHING
#include "imagecaching.h"
#endif /* FEATURE_METADATA_IMAGE_CACHING */
#include "itvevent.h"

#include "clientdef.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_APPMGRIMPL_DBG(params);
#else
    #define EPGE_DBG(params)
#endif

/* EXTERN */
extern const FAT filesys[];

extern void OFSFunction_Callback(ULONG event, void *payload, UBYTE payload_size);

static STATUS iADKReadResource(_in_ ULONG event, _in_ void* payload);
static STATUS iADKUnRegisterRPChangeNotification(_in_ ULONG event, _in_ void* payload);
static STATUS iADKRegisterRPChangeNotification(_in_ ULONG event, _in_ void* payload);

static STATUS iADKHandleResourceFileStatus(_in_ ULONG event, _in_ void* payload);
static STATUS iADKSetApplicationType(_in_ ULONG event, _in_ void* payload);
static STATUS iADKJEPGShutdown(_in_ ULONG event, _in_ void* payload);
static STATUS ReturnPathHandler(_in_ ULONG event, _in_ void* payload);
static STATUS iADKGetReturnPathAvailability(_in_ ULONG event, _in_ void* payload);
static STATUS iADKConfigurePSTNModem(_in_ ULONG event, _in_ void* payload);

static STATUS iADKGetPTSPCRData(ULONG OpId, void *data);
static STATUS iADKGetAppFDR             (_in_ ULONG event, _in_ void* payload);
#ifdef FEATURE_MCHAI_DEBUGGER
static STATUS iADKGetAppRHE             (_in_ ULONG event, _in_ void* payload);
#endif
static STATUS iADKIsImageRunningFromRAM (_in_ ULONG event, _in_ void* payload);
static STATUS iADKPlayBackSetSpeed (_in_ ULONG event, _in_ void* param);
static STATUS iADKPlayBackSetPosition (_in_ ULONG event, _in_ void* param);
static STATUS iADKTrickModeSupportedSpeeds(_in_ ULONG event, _out_ void* payload);
static STATUS iADKPlayBackGetSpeed(_in_ ULONG event, _out_ void* payload);
static STATUS iADKPlayBackGetPosition(_in_ ULONG event, _out_ void* payload);
static STATUS iADKPlayBackGetDuration(_in_ ULONG event, _out_ void* payload);
static STATUS iADKPlayBackStop(_in_ ULONG event, _in_ void* param);

#ifdef FEATURE_RCU_LOW_BATTERY
static STATUS iADKRCULowBatteryKeyHandler( _in_ ULONG event, _in_ void * payload);
static STATUS iADKGetRCUBatteryStatus( _in_ ULONG event, _out_ void * payload);
#endif /* FEATURE_RCU_LOW_BATTERY */
static STATUS iADKEnableBookingReminder( _in_ ULONG event, _in_ void * payload);
static UBYTE* GetAppFDR(void);
#ifdef FEATURE_MCHAI_DEBUGGER
static UBYTE* GetAppRHE(void);
#endif
static STATUS iADKGetCASystemID(ULONG opId, void *data);
static STATUS iADKGetContentIdentifier(ULONG OpId, void *data);
static STATUS iADKGetAppFdrName(ULONG opId, void *data);

static STATUS getSDResolution(int *currentDisplayRes);
static STATUS iADKGetUserPrefDisplayResolution(ULONG OpId, void *currentDisplayRes);
static STATUS iADKGetApplicationType(_in_ ULONG event, _in_ void *payload);
#ifdef FEATURE_OVERLAY_APP
static STATUS iADKLaunchOverlayApplication(ULONG OpId, void *payload);
static STATUS iADKNotifyAppNotifyMessage(ULONG OpId, void *payload);
#endif /* FEATURE_OVERLAY_APP */

extern void ENGAPIStatesSetApplicationType(APPLICATION_TYPE new_app_type);
extern void EPG_Platform_shutdown(void);

#ifdef FEATURE_IP_SUPPORT
static STATUS iADKGetIPDiagnostics(ULONG opId, void *data);
static STATUS iADKGetIPAddressList(ULONG opId, void *data);
static STATUS iADKOCTEventHandler(ULONG opId, void *data);
static STATUS iADKOIGSendRequest (ULONG opId, void *data);
static STATUS iADKOIGEventHandler(ULONG opId, void *data);
static STATUS iADKGetOIGResponseData(ULONG opId, void *data);
static STATUS iADKOIGCancelRequest(ULONG opId, void *data);
static STATUS iADKGetServerInfoList(ULONG opId, void *data);
static STATUS iADKDestoryServerInfoList(ULONG opId, void *data);
static STATUS iADKFreeOIGResponseData(ULONG opId, void *data);
static STATUS iADKGETProvisionInfoData(ULONG opId, void *data);
static STATUS iADKServerStatusHandler(ULONG opId, void *data);
static STATUS iADKDestoryIPAddressList(ULONG opId, void *data);
static STATUS iADKSetDiagErrorInfo(ULONG opId, void *data);
static STATUS iADKGetDiagErrorInfoList(ULONG opId, void *data);
static STATUS iADKDestoryDiagErrorInfoList(ULONG opId, void * data);
static STATUS iADKGetIPConnectionStatus(ULONG opId, void * data);
static STATUS iADKGetMulticastGroupAddress(ULONG opId, void * data);
static STATUS iADKSendPingRequest(ULONG opId, void * data);
static STATUS iADKSendNameResolutionRequest(ULONG opId, void *data);
static STATUS iADKNameResolutionRequestHandler(ULONG opId, void * data);
static STATUS iADKPingRequestHandler(ULONG opId, void * data);

#endif /* FEATURE_IP_SUPPORT */

static STATUS iADKSetTimer(_in_ ULONG event, _in_ void* payload);
static STATUS iADKClearTimer(_in_ ULONG event, _in_ void* payload);
static STATUS iADKSetSoftwareDownloadState(ULONG opId, void *data);
static STATUS iADKIsSoftwareDownloadPending(ULONG opId, void *data);
static STATUS iADKGetSoftwareDownloadInfo(ULONG opId, void *data);
static STATUS iADKSetSoftwareDownloadListenerCallback(ULONG opId, void *data);

#ifdef FEATURE_METADATA_IMAGE_CACHING
static STATUS iADKMDMDestroyImageContentRequest(ULONG opId, void *data);
#endif /* FEATURE_METADATA_IMAGE_CACHING */

#ifdef FEATURE_ENHANCED_KEY_HANDLING
static STATUS iADKSetKeyEventMode               (_in_ ULONG event,_in_ void * payload);
#endif /* FEATURE_ENHANCED_KEY_HANDLING */

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
static STATUS iADKStartTimer(_in_ ULONG event, _in_ void* payload);
static STATUS iADKStopTimer(_in_ ULONG event, _in_ void* payload);
static STATUS iADKGetNumEnhancedKey(_in_ ULONG event, _in_ void* payload);
static STATUS iADKGetEnhancedKeyInfo(_in_ ULONG event, _in_ void* payload);
static STATUS iADKGetEnhancedKeyDuration(_in_ ULONG event, _in_ void* payload);
static STATUS iADKGetLegacyIAppKeyHandlingInfo(_in_ ULONG event, _out_ void *payload);
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */

#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
static STATUS iADKHandleEnhancedKeyPress (_in_ ULONG event, _in_ void *payload);
static STATUS iADKGetEnhancedKeyConfig (_in_ ULONG event, _out_ void *payload);
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT || FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

static STATUS iADKGetScreenSaverSettingsFromNVRAM(ULONG OpId, _out_ void* data);
static STATUS iADKPropagateSystemEventInfo(_in_ ULONG event, _in_ void* payload);
#ifdef FEATURE_AUTO_STANDBY
static STATUS iADKActionOnKeyPressed(ULONG opId, void *data);
#endif /* FEATURE_AUTO_STANDBY */

/* AppEngine wrappers to expose LED display functionality to AppManager */
static STATUS iADKLEDDisplayShowString(_in_ ULONG event, _in_ void* payload);
static STATUS iADKLEDDisplayClear(_in_ ULONG event, _in_ void* payload);
static STATUS iADKLEDDisplayInit(_in_ ULONG event, _in_ void* payload);

static STATUS iADKIsOverlayAppUseOffScreenCanvas(_in_ ULONG event, _out_ void* payload);

static STATUS iADKRegisterAlarmClient(_in_ ULONG event, _in_ void* payload);
static STATUS iADKSetAlarmCall(_in_ ULONG event, _in_ void* payload);

static STATUS iADKControlVideoPlane(_in_ ULONG OpId, _in_ void *payload);
static STATUS iADKSetSubtitleDisplayState(_in_ ULONG OpId, _in_ void *payload);
static STATUS iADKITVOverlayExitHandler(_in_ ULONG OpId, _in_ void *payload);
static STATUS iADKResetMuteStatusOnAppExit(_in_ ULONG OpId, _in_ void *data);

static STATUS iADKEnableFrameTicks(_in_ ULONG event, _in_ void* param);
static STATUS iADKFrameTickReceived(_in_ ULONG event, _in_ void* param);

static STATUS iADKIsAdvancedEngineEnabled(_in_ ULONG event, _in_ void* param);
#ifdef FEATURE_APPSTORE
static STATUS iADKExtractPAITVersionFromLinkageDes(_in_ ULONG event, _in_ void* param);
static STATUS iADKGetPAITProfileID(ULONG OpId, _out_ void* data);
#define PAIT_PRIVATE_DATA_LENGTH (256)
#endif

static APPMGR_CALLBACK_ENTRY APPMGRRegisteredInterfaces[] = {

#ifdef FEATURE_BMAIL
    {APPMGR_CB_UPDATE_BMAIL_STATUS,                 BMAIL_Handler},
#endif /* FEATURE_BMAIL */
    {APPMGR_CB_IXTV_SETSPEED,                       iADKPlayBackSetSpeed},
    {APPMGR_CB_IXTV_SETPOSITION,                    iADKPlayBackSetPosition},
    {APPMGR_CB_IXTV_STOP,                           iADKPlayBackStop},
    {APPMGR_CB_IXTV_GET_SUPPORTED_SPEEDS,           iADKTrickModeSupportedSpeeds},
    {APPMGR_CB_IXTV_GETSPEED,                       iADKPlayBackGetSpeed},
    {APPMGR_CB_IXTV_GETPOSITION,                    iADKPlayBackGetPosition},
    {APPMGR_CB_IXTV_GETDURATION,                    iADKPlayBackGetDuration},
    {APPMGR_CB_READ_RESOURCE,                       iADKReadResource},
    {APPMGR_CB_RES_ACQUISITION_STATUS,              iADKHandleResourceFileStatus},
    {APPMGR_CB_SET_APP_TYPE,                        iADKSetApplicationType},
    {APPMGR_CB_JEPG_SHUTDOWN,                       iADKJEPGShutdown},
    {APPMGR_GET_PTS_PCR,                            iADKGetPTSPCRData},
    {APPMGR_CB_RETURNPATH,                          ReturnPathHandler},
    {APPMGR_CB_GET_RETURNPATH_AVAILABILITY,         iADKGetReturnPathAvailability},
    {APPMGR_CB_CONFIGURE_PSTN,                      iADKConfigurePSTNModem},
    {APPMGR_CB_GET_APP_FDR,                         iADKGetAppFDR},
 #ifdef FEATURE_MCHAI_DEBUGGER
    {APPMGR_CB_GET_APP_RHE,                         iADKGetAppRHE},
 #endif
    {APPMGR_CB_GET_CLIENT_APP_FDR_NAME,             iADKGetAppFdrName},
    {APPMGR_CB_IMAGE_RUNNING_FROM_RAM,              iADKIsImageRunningFromRAM},
    {APPMGR_CB_OVERLAY_EXIT,                        iADKITVOverlayExitHandler},
#ifdef FEATURE_RCU_LOW_BATTERY
    {APPMGR_CB_LOW_BATTERY_HANDLER,                 iADKRCULowBatteryKeyHandler},
    {APPMGR_CB_GET_BATTERY_STATUS,                  iADKGetRCUBatteryStatus},
#endif /* FEATURE_RCU_LOW_BATTERY */
    {APPMGR_CB_GET_CA_SYSTEM_ID,                    iADKGetCASystemID},
    {APPMGR_CB_BOOK_ENABLEREMINDERS ,           iADKEnableBookingReminder},
    {APPMGR_CB_GET_CONTENT_IDENTIFIER,                 iADKGetContentIdentifier},
    {APPMGR_CB_GET_USER_PREF_DISPLAY_RESOLUTION,    iADKGetUserPrefDisplayResolution},

#ifdef FEATURE_OVERLAY_APP
    {APPMGR_CB_LAUNCH_OVERLAY_APPLICATION,     iADKLaunchOverlayApplication},
    {APPMGR_CB_NOTIFY_APP_MESSAGE,     iADKNotifyAppNotifyMessage},
#endif /* FEATURE_OVERLAY_APP */
#ifdef FEATURE_ENHANCED_KEY_HANDLING
    {APPMGR_CB_SET_KEY_EVENT_MODE,                  iADKSetKeyEventMode},
#endif /* FEATURE_ENHANCED_KEY_HANDLING */
    {APPMGR_CB_GET_APPLICATION_TYPE,                iADKGetApplicationType},
#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
    {APPMGR_CB_IPPLAYER_CREATE_PLAYER,              iADKCreatePlayer},
    {APPMGR_CB_IPPLAYER_DESTROY_PLAYER,             iADKDestroyPlayer},
    {APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION,      iADKCreatePlayerSession},
    {APPMGR_CB_START_PLAYER_SESSION,                iADKStartPlayerSession},
    {APPMGR_CB_VOD2PLAYER_CREATE_PLAYER_SESSION,    iADKVOD2CreatePlayerSession},
    {APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION,     iADKDestroyPlayerSession},
    {APPMGR_CB_IPPLAYER_START_PLAY,                 iADKStartPlay},
    {APPMGR_CB_IPPLAYER_STOP_PLAY,                  iADKStopPlay},
    {APPMGR_CB_IPPLAYER_SET_POSITION,               iADKSetPosition},
    {APPMGR_CB_IPPLAYER_SET_SPEED,                  iADKSetSpeed},
    {APPMGR_CB_IPPLAYER_GET_POSITION,               iADKGetPosition},
    {APPMGR_CB_IPPLAYER_GET_SPEED,                  iADKGetSpeed},
    {APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS,   iADKGetPlayerStreamStatus},
    {APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR,           iADKGetPlayerError},
    {APPMGR_CB_IPPLAYER_GET_CATALOGUE,              iADKGetCatalogue},
    {APPMGR_CB_IPPLAYER_GET_SYNOPSIS,               iADKGetSynopsis},
    {APPMGR_CB_IPPLAYER_GET_FECM,                   iADKGetFECM},
    {APPMGR_CB_IPPLAYER_GET_ASSETID,                iADKGetAssetID},
    {APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO,    iADKGetExtendedEventInfo},
    {APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST,     iADKGetProgramGroupList},
    {APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST,     iADKGetProgramEventList},
    {APPMGR_CB_CABLEPLAYER_GET_EVENT_REF,           iADKGetSessionParameters},
    {APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID,           iADKGetVODGroupID},
    {APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID_EX,        iADKGetVODGroupIDInfo},
    {APPMGR_CB_GET_SGD_FROM_VOD_BARKER_TSID,        iADKGetSGDFromVODTSID},
    {APPMGR_CB_CABLEPLAYER_GET_TUNING_PARAMS,       iADKGetSessionParameters},
    {APPMGR_CB_GET_VOD_PLAYER_TYPE,                 iADKGetSessionParameters},
    {APPMGR_CB_CABLEPLAYER_REG_SUPPLEMENTARY_SEC,   iADKRegSupplementarySec},
    {APPMGR_CB_CABLEPLAYER_GET_VOD_SERVER_URL,      iADKGetSessionParameters},
    {APPMGR_CB_CABLEPLAYER_GET_DELIVERY_PARAMS,     iADKGetSessionParameters},
    {APPMGR_CB_CABLEPLAYER_GET_ASSET_FLAGS,         iADKGetSessionParameters},
    {APPMGR_CB_CABLEPLAYER_GET_TSTV_WINDOW,         iADKGetSessionParameters},
    {APPMGR_CB_CABLEPLAYER_IS_CABLE_VOD_SUPPORTED,  iADKIsCableVODSupported},
    {APPMGR_CB_CABLEPLAYER_GET_NIT_CABLE_VOD_OTHER_NW_ID, iADKIGetCableVODOtherNwID},
    {APPMGR_CB_VOD_IS_TSID_SUPPORTED_FROM_SRM, iADKIsTSIDSupportedFromSRM},
    {APPMGR_CB_RESET_LAST_SGD_NIT_VERSION, iADKResetLastSGDNITVersion},
    {APPMGR_CB_SET_VOD_SNMP_INFO                        , iADKSetVODSNMPInfo},
    {APPMGR_CB_IPPLAYER_GET_ERRORGROUP_CODE             , iADKGetPlayerErrorGroupCode},
    {APPMGR_CB_CREATE_PLAYER_SESSION_EX,                iADKCreatePlayerSessionEx},
    {APPMGR_CB_SET_PLAYER_PARAMETERS,               iADKSetSessionParameters},
    {APPMGR_CB_SET_NWF_PLB_DELIVERY_DESCRIPTOR,      iADKSetNWFPlbDeliveryParameters},
    {APPMGR_CB_CLEAR_NWF_PLB_DELIVERY_DESCRIPTOR,    iADKClearNWFPlbDeliveryParameters},
#endif /* #if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD)) */
#ifdef FEATURE_IP_HTTP_TS_PLAYBACK
    {APPMGR_CB_PLAYER_CREATE_PLAYER, iADKMediaCreatePlayer},
    {APPMGR_CB_PLAYER_DESTROY_PLAYER, iADKMediaDestroyPlayer},
    {APPMGR_CB_CREATE_MEDIA_PLAYER_SESSION_EX, iADKMediaCreatePlayerSessionEx},
    {APPMGR_CB_PLAYER_DESTROY_PLAYER_SESSION, iADKMediaDestroyPlayerSession},
    {APPMGR_CB_START_MEDIA_PLAYER_SESSION, iADKMediaStartPlayerSession},
    {APPMGR_CB_PLAYER_START_PLAY, iADKMediaStartPlay},
    {APPMGR_CB_PLAYER_STOP_PLAY, iADKMediaStopPlay},
    {APPMGR_CB_PLAYER_SET_POSITION, iADKMediaSetPosition},
    {APPMGR_CB_PLAYER_SET_SPEED, iADKMediaSetSpeed},
    {APPMGR_CB_PLAYER_GET_POSITION, iADKMediaGetPosition},
    {APPMGR_CB_PLAYER_GET_DURATION, iADKMediaGetDuration},
    {APPMGR_CB_PLAYER_GET_SPEED, iADKMediaGetSpeed},
    {APPMGR_CB_PLAYER_GET_PLAYER_STREAM_STATUS, iADKMediaGetPlayerStreamStatus},
    {APPMGR_CB_PLAYER_GET_ERRORGROUP_CODE, iADKMediaGetPlayerErrorGroupCode},
    {APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO, iADKMediaUpdatePlaybackInfo},
    {APPMGR_CB_PLAYER_SET_PLAYER_PARAMETERS, iADKMediaSetSessionParameters},
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK */
    {APPMGR_CB_SET_TIMER,                           iADKSetTimer},
    {APPMGR_CB_CLEAR_TIMER,                         iADKClearTimer},
    {APPMGR_CB_SET_SW_DWLD_STATE,                   iADKSetSoftwareDownloadState},
    {APPMGR_CB_IS_SW_DWLD_INFO_PENDING,             iADKIsSoftwareDownloadPending},
    {APPMGR_CB_GET_SW_DWLD_INFO,                    iADKGetSoftwareDownloadInfo},
    {APPMGR_CB_SET_SW_DWLD_LISTENER_CALLBACK,       iADKSetSoftwareDownloadListenerCallback},
#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    {APPMGR_CB_START_TIMER                ,       iADKStartTimer},
    {APPMGR_CB_STOP_TIMER                 ,       iADKStopTimer},
    {APPMGR_CB_GET_NUM_ENHANCED_KEY       ,       iADKGetNumEnhancedKey},
    {APPMGR_CB_GET_ENHANCED_KEY_INFO      ,       iADKGetEnhancedKeyInfo},
    {APPMGR_CB_GET_ENHANCED_KEY_DURATION  ,       iADKGetEnhancedKeyDuration},
    {APPMGR_CB_GET_LEGACY_IAPP_KEY_HANDLING_INFO, iADKGetLegacyIAppKeyHandlingInfo},
#endif /*FEATURE_LONG_REPEAT_KEY_SUPPORT*/
#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
    {APPMGR_CB_HANDLE_ENHANCED_KEY_PRESS,         iADKHandleEnhancedKeyPress},
    {APPMGR_CB_GET_ENHANCED_KEY_CONFIG    ,       iADKGetEnhancedKeyConfig},
#endif
    {APPMGR_CB_NVRAM_GET_SCREENSAVER_SETTINGS ,   iADKGetScreenSaverSettingsFromNVRAM},
    {APPMGR_CB_PROPAGATE_SYSTEM_EVENT_INFO,       iADKPropagateSystemEventInfo },
#ifdef FEATURE_AUTO_STANDBY
    {APPMGR_CB_AUTOSTANDBY_ACTION_ON_KEY_PRESSED,  iADKActionOnKeyPressed },
#endif /* FEATURE_AUTO_STANDBY */
    {APPMGR_CB_LEDDISPLAY_SHOWSTRING             ,iADKLEDDisplayShowString},
    {APPMGR_CB_LEDDISPLAY_CLEAR                        ,iADKLEDDisplayClear},
    {APPMGR_CB_LEDDISPLAY_INIT                            ,iADKLEDDisplayInit},
    {APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN     ,iADKIsOverlayAppUseOffScreenCanvas},
{APPMGR_CB_CONTROL_VIDEO_PLANE              ,iADKControlVideoPlane },
    {APPMGR_CB_REGISTER_ALARM_CLIENT            ,iADKRegisterAlarmClient},
    {APPMGR_CB_SET_ALARM_CALL                   ,iADKSetAlarmCall},
    {APPMGR_CB_RP_REGISTER_NOTIFICATION,          iADKRegisterRPChangeNotification},
    {APPMGR_CB_RP_UNREGISTER_NOTIFICATION,        iADKUnRegisterRPChangeNotification},
    {APPMGR_CB_SET_SUBTITLE_ENABLE_STATE,         iADKSetSubtitleDisplayState},
    {APPMGR_CB_RESET_MUTE_ON_APP_EXIT,			iADKResetMuteStatusOnAppExit},
    {APPMGR_CB_XTREAMPLAY_ENABLEFRAMETICKS,         iADKEnableFrameTicks},
    {APPMGR_CB_XTREAMPLAY_FRAMETICKRECEIVED,         iADKFrameTickReceived},
#ifdef FEATURE_METADATA_IMAGE_CACHING
    {APPMGR_CB_MDM_DESTROY_IMAGE_CONTENT_REQUEST ,iADKMDMDestroyImageContentRequest},
#endif /* FEATURE_METADATA_IMAGE_CACHING */
    {APPMGR_CB_IS_ADVANCEDENGINE_ENABLED,         iADKIsAdvancedEngineEnabled},
#ifdef FEATURE_APPSTORE
    {APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR,        iADKExtractPAITVersionFromLinkageDes},
    {APPMGR_CB_GET_PAIT_PROFILE_ID, iADKGetPAITProfileID},
#endif
    {0L,                                            NULL}
};
#ifdef FEATURE_IP_SUPPORT
/*Register all the function of ip package*/
static APPMGR_IP_CALLBACK_ENTRY APPMGRRegisterIPInterfaces[] = {

    {APPMGR_CB_OIG_EVENT_HANDLER            ,  iADKOIGEventHandler              },
    {APPMGR_CB_OIG_GET_RESPONSE_DATA        ,  iADKGetOIGResponseData           },
    {APPMGR_CB_GET_SERVER_INFO_LIST         ,  iADKGetServerInfoList            },
    {APPMGR_CB_DESTORY_SERVER_INFO_LIST     ,  iADKDestoryServerInfoList        },
    {APPMGR_CB_IP_GET_DIAGNOSTICS           ,  iADKGetIPDiagnostics             },
    {APPMGR_CB_IP_GET_INET_ADDRESS_LIST     ,  iADKGetIPAddressList             },
    {APPMGR_CB_IP_OCT_EVENT_HANDLER         ,  iADKOCTEventHandler              },
    {APPMGR_CB_OIG_CANCEL_REQUEST           ,  iADKOIGCancelRequest             },
    {APPMGR_CB_OIG_SEND_REQUEST             ,  iADKOIGSendRequest               },
    {APPMGR_CB_OIG_FREE_RESPONSE_DATA       ,  iADKFreeOIGResponseData          },
    {APPMGR_CB_GET_PROVISION_INFO           ,  iADKGETProvisionInfoData         },
    {APPMGR_CB_SERVER_STATUS_HANDLER        ,  iADKServerStatusHandler          },
    {APPMGR_CB_DESTORY_IP_ADD_LIST          ,  iADKDestoryIPAddressList         },
    {APPMGR_CB_IP_SET_DIAGNOSTICS_ERROR_INFO        ,  iADKSetDiagErrorInfo             },
    {APPMGR_CB_GET_DIAG_ERROR_INFO_LIST             ,  iADKGetDiagErrorInfoList         },
    {APPMGR_CB_DESTORY_DIAG_ERROR_INFO_LIST         ,  iADKDestoryDiagErrorInfoList     },
    {APPMGR_CB_GET_IP_CONNECTION_STATUS             ,  iADKGetIPConnectionStatus        },
    {APPMGR_CB_GET_MULTICAST_GROUP_ADDRESS          ,  iADKGetMulticastGroupAddress     },
    {APPMGR_CB_SEND_PING_REQUEST                    ,  iADKSendPingRequest              },
    {APPMGR_CB_SEND_NAME_RESOLUTION_REQUEST         ,  iADKSendNameResolutionRequest    },
    {APPMGR_CB_PING_REQUEST_STATUS_HANDLER              ,  iADKPingRequestHandler              },
    {APPMGR_CB_NAME_RESOLUTION_REQUEST_STATUS_HANDLER   ,  iADKNameResolutionRequestHandler    },
    {0L                                     ,  NULL                             }
};
#endif /* FEATURE_IP_SUPPORT */

#ifdef FEATURE_IP_SUPPORT
static STATUS
    iADKDestoryIPAddressList(ULONG opId, void *data)
    {
        STATUS                                  status      = ERROR ;
        PROV_INFO_TYPE      prov_info_type = 0;

        prov_info_type = *((PROV_INFO_TYPE*)data);

        EPGE_DBG(("iADKDestoryIPAddressList prov_info_type = 0x%x",prov_info_type));
        status = ENGAPIDestoryIPAddressList(prov_info_type);
        EPGE_DBG(("iADKDestoryIPAddressList() exit Status = %d ", status));

        return status;
    }

static STATUS
    iADKGETProvisionInfoData(ULONG opId, void *data)
    {
        STATUS                                  status      = ERROR ;
        APPMGR_CB_IP_GET_PROVISION_INFO_DATA*   prov_info   = NULL;

        prov_info = (APPMGR_CB_IP_GET_PROVISION_INFO_DATA*)data;

        EPGE_DBG(("iADKGETProvisionInfoData prov_info_type = 0x%x",prov_info->prov_info_filter));
        status = ENGAPIIPGetIPProvisionInfo(prov_info->prov_info_filter,
                                        &(prov_info->info));
        EPGE_DBG(("iADKGETProvisionInfoData() exit Status = %d ", status));

        return status;
    }

/* Create/Get server info list for Ipprovision information*/
static STATUS iADKGetServerInfoList(ULONG opId, void *data)
{
    STATUS                                  status      = ERROR ;
    APPMGR_CB_IP_GET_PROVISION_INFO_DATA*   prov_info   = NULL;

    prov_info = (APPMGR_CB_IP_GET_PROVISION_INFO_DATA*)data;

    EPGE_DBG(("iADKGetServerInfoList prov_info_type = 0x%x",prov_info->prov_info_filter));
    status = ENGAPIIPGetServerInfoList(prov_info->prov_info_filter,
                                    &(prov_info->info),
                                    &(prov_info->server_info));
     EPGE_DBG(("iADKGetServerInfoList() exit Status = %d ", status));

    return status;
}
/* destory server info list created for Ipprovision information*/
static STATUS iADKDestoryServerInfoList(ULONG opId, void * data)
{
    STATUS                                  status      = ERROR ;
    APPMGR_CB_IP_GET_PROVISION_INFO_DATA*   prov_Info   = NULL;

    prov_Info = (APPMGR_CB_IP_GET_PROVISION_INFO_DATA*)data;

    EPGE_DBG(("iADKDestoryServerInfoList prov_info_type = 0x%x",prov_Info->prov_info_filter));
    status = ENGAPIIPDestoryServerInfoList(prov_Info->prov_info_filter);

    EPGE_DBG(("iADKDestoryServerInfoList() exit Status = %d ", status));

    return status;
}
/* Get IPDiagnostics Informations*/
static STATUS iADKGetIPDiagnostics(ULONG opId, void *data)
{
    STATUS  status = ERROR  ;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA* diag_info = NULL;

    diag_info = (APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA*)data;


    EPGE_DBG(("iADKGetIPDiagnostics diag_info->diagInfoType = 0x%x diag_info->nwDevType = %d",diag_info->diagInfoType,diag_info->nwDevType));
    status = ENGAPIIPGetIPDiagnostics(diag_info->diagInfoType,&(diag_info->info),diag_info->nwDevType);
    EPGE_DBG(("iADKGetIPDiagnostics() exit Status = %d ", status));

    return status;
}

static STATUS
    iADKServerStatusHandler(ULONG opId, void *data)
    {
        EPGE_DBG(("ENGAPIRegisterServerStatusHandler"));
        ENGAPIRegisterServerStatusHandler((ServerStatusHandler)data);
        return OK;
    }

/*Create and Get IPAddress lsit from IP Diagnostics Information*/

static STATUS iADKGetIPAddressList(ULONG opId, void *data)
{
    STATUS  status = ERROR  ;
    APPMGR_CB_IP_GET_INET_ADDERSS_LIST_EX* diag_info   = NULL;

    diag_info = (APPMGR_CB_IP_GET_INET_ADDERSS_LIST_EX*)data;

    EPGE_DBG(("iADKGetIPAddressList diag_info->list_type=0x%x, diag_info->net_interface_info = %d ",diag_info->list_type, diag_info->net_interface_info));
    status = ENGAPIIPCreateIPAddressList(diag_info->list_type,diag_info->net_interface_info,&(diag_info->list_size),diag_info->nw_dev_type);
    EPGE_DBG(("iADKGetIPAddressList() exit Status = %d ", status));

    return status;
}

/* OCT Event handler*/
static STATUS iADKOCTEventHandler(ULONG opId, void *data)
{
    EPGE_DBG(("iADKOCTEventHandler"));
    ENGAPIIPRegisterOCTEventHandler((OCTEventHandler)data);
    return OK;
}

/* Cancel OIG REQUEST */

static STATUS iADKOIGCancelRequest(ULONG opId, void* data)
{
    STATUS  status  = ERROR ;

    EPGE_DBG(("iADKOIGCancelRequest request_tag=0x%x",*(USHORT*)data));
    status = ENGAPIIPOIGCancelRequest(*(USHORT*)data);
    EPGE_DBG(("ENGAPIIPOIGCancelRequest() exit Status = %d ", status));
    return status;
}

/* send OIG REQUEST */
static STATUS iADKOIGSendRequest (ULONG opId, void *data)
{
    STATUS                                  status              = ERROR;
    APPMGR_CB_OIG_SEND_REQUEST_INFO*        request_data        = data;

    EPGE_DBG(("iADKOIGSendRequest request_data->request_length =0x%x",request_data->request_length));
    status = ENGAPIIPOIGSendRequest(request_data->requestQuery, (request_data->request_length),
                                  &(request_data->request_tag),
                                  (OIG_SERVER_CONFIG_INFO*)&(request_data->server_config));
    EPGE_DBG(("ENGAPIIPOIGSendRequest() exit Status = %d ", status));

    return status;
}
/* OIG Event handler   */
static STATUS iADKOIGEventHandler(ULONG opId, void *data)
{
    STATUS  status  = ERROR ;

    EPGE_DBG(("iADKOIGEventHandler"));
    status = ENGAPIIPRegisterOIGEventHandler((OIGRequestStatusEventHandler)data);
    EPGE_DBG(("ENGAPIIPRegisterOIGEventHandler() Status = %d ", status));
    return status;
}

/* Response for OIG request */
static STATUS iADKGetOIGResponseData(ULONG opId, void *data)
{
    STATUS  status  = ERROR ;

    status = ENGAPIIPGetOIGResponseData((APPMGR_CB_IP_PL_OIG_SERVER_REQUEST_STATUS*)data);
    EPGE_DBG(("iADKGetOIGResponseData() exit Status = %d ",status));

    return status;
}
static STATUS iADKFreeOIGResponseData(ULONG opId, void *data)
{
    STATUS  status  = ERROR ;

    EPGE_DBG(("iADKFreeOIGResponseData request_tag=0x%x",*(USHORT*)data));
    status = ENGAPIIPFreeOIGResponseData(*(USHORT*)data);
    EPGE_DBG(("iADKFreeOIGResponseData() exit Status = %d ", status));

    return status;
}
/* set ip diag error codes with CORE*/
static STATUS iADKSetDiagErrorInfo(ULONG opId, void *data)
{
    STATUS  status = ERROR ;
    APPMGR_CB_IP_SET_DIAG_ERROR_INFO*   error_info = NULL;

    error_info = (APPMGR_CB_IP_SET_DIAG_ERROR_INFO*)data;
    status = ENGAPIIPSetIPDiagErrorInfo(error_info->error_group_type,&(error_info->diag_error_info));
    EPGE_DBG(("iADKSetDiagErrorInfo() exit Status = %d ", status));

    return status;
}
/* Create/Get IP diag error info list from APIGetDIagErrorInfo*/
static STATUS iADKGetDiagErrorInfoList(ULONG opId, void *data)
{
    STATUS  status  = ERROR ;
    APPMGR_CB_IP_GET_DIAG_ERROR_INFO* diag_error_info = NULL;

    diag_error_info = (APPMGR_CB_IP_GET_DIAG_ERROR_INFO*)data;
    status = ENGAPIIPGetDiagErrorInfoList(diag_error_info->error_group_type,&(diag_error_info->error_info));
    EPGE_DBG(("iADKGetDiagErrorInfoList() exit Status = %d ", status));

    return status;
}

/* Destory IP diag error info list from APIGetDIagErrorInfo*/
static STATUS iADKDestoryDiagErrorInfoList(ULONG opId, void * data)
{
    STATUS  status  = ERROR ;
    APPMGR_CB_IP_GET_DIAG_ERROR_INFO* diag_error_info = NULL;

    diag_error_info = (APPMGR_CB_IP_GET_DIAG_ERROR_INFO*)data;
    status = ENGAPIIPDestoryDiagErrorInfoList(diag_error_info->error_group_type,&(diag_error_info->error_info));
    EPGE_DBG(("ENGAPIIPDestoryDiagErrorInfoList()Status = %d ", status));

    return status;
}

/* Get the IP connection status */
static STATUS iADKGetIPConnectionStatus(ULONG opId, void * data)
{
    STATUS  status  = ERROR ;
    APPMGR_CB_IP_CONNECTION_STATUS *connection_status = NULL;

    connection_status = (APPMGR_CB_IP_CONNECTION_STATUS *)data;
    status = ENGAPIGetIPConnectionStatus(&(connection_status->ip_connection_status));
    EPGE_DBG(("iADKGetIPConnectionStatus:ENGAPIGetIPConnectionStatus Status = %d ", status));

    return status;
}

/* Get the Multicast Group Address */
static STATUS iADKGetMulticastGroupAddress(ULONG opId, void * data)
{
    STATUS  status  = ERROR ;
    APPMGR_CB_MULTICAST_GROUP_ADDRESS *multicast_group_address = NULL;

    multicast_group_address = (APPMGR_CB_MULTICAST_GROUP_ADDRESS *)data;
    status = ENGAPIGetMulticastAddress( multicast_group_address->stream_type
                                , multicast_group_address->connection_type
                                , &(multicast_group_address->ip_address_and_port));
    EPGE_DBG(("iADKGetMulticastGroupAddress:ENGAPIGetMulticastAddress Status = %d \n", status));

    return status;
}

static STATUS iADKSendPingRequest(ULONG opId, void * data)
{
    STATUS  status  = ERROR ;
    APPMGR_CB_PING_REQUEST *ping_request = NULL;

    ping_request = (APPMGR_CB_PING_REQUEST*)data;
    if (ping_request->network_device_type == DEVICE_ANY)
    {
        status = ENGAPIIPSendPingRequest(ping_request->address,
                         ping_request->timeout,
                         ping_request->max_retries,
                         &ping_request->request_handle);
    }
    else
    {
        status = ENGAPIIPSendPingRequestEx(ping_request->address,
                         ping_request->timeout,
                         ping_request->max_retries,
                         ping_request->network_device_type,
                         &ping_request->request_handle);
    }
    EPGE_DBG(("iADKSendPingRequest:ENGAPIIPSendPingRequest Status = %d ", status));

    return status;
}

/* Name resolution request */
static STATUS iADKSendNameResolutionRequest(ULONG opId, void *data)
{
    STATUS  status  = ERROR ;
    APPMGR_CB_NAME_RESOLUTION_REQUEST *name_res_request = NULL;

    name_res_request = (APPMGR_CB_NAME_RESOLUTION_REQUEST*)data;
    status = ENGAPIIPSendNameResolutionRequest(name_res_request->name,
                         name_res_request->request_type,
                         name_res_request->look_in_cache,
                         &name_res_request->request_handle);

    EPGE_DBG(("iADKSendNameResolutionRequest:ENGAPIIPSendNameResolutionRequest Status = %d ", status));

    return status;

}

/* Ping request handler */
static STATUS iADKPingRequestHandler(ULONG opId, void * data)
{
    ENGAPIRegisterPingRequestHandler((PingRequestStatusHandler) data);

    return OK;
}

/* Name resolution request handler */
static STATUS iADKNameResolutionRequestHandler(ULONG opId, void * data)
{
    ENGAPIRegisterNameResolutionRequestHandler((NameResolutionRequestStatusHandler) data);

    return OK;
}
#endif /* FEATURE_IP_SUPPORT */

static STATUS iADKSetTimer(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    APPMGR_CB_TIMER_UTIL_INFO *timer_info = (APPMGR_CB_TIMER_UTIL_INFO*)payload;

    status = TIMEUTIL_SetTimer((TIMEUTIL_TIMER*)timer_info);
    EPGE_DBG(("iADKSetTimer TIMERUTIL_StopTimer status = %d  ", status));
    return status;
}

static STATUS iADKClearTimer(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    APPMGR_CB_TIMER_UTIL_INFO *timer_info = (APPMGR_CB_TIMER_UTIL_INFO*)payload;

    status = TIMEUTIL_ClearTimer((TIMEUTIL_TIMER*)timer_info);
    EPGE_DBG(("iADKClearTimer TIMERUTIL_StopTimer status = %d  ", status));
    return status;
}

#ifdef FEATURE_AUTO_STANDBY
/* Takes the action for auto standby on key press */
static STATUS iADKActionOnKeyPressed(ULONG opId, void *data)
{
    STATUS  status  = ERROR ;

    status = ENGAPIAutoStandbyActionOnKeyPressed();
    EPGE_DBG(("iADKActionOnKeyPressed() exit Status = [%d] ", status));

    return status;
}
#endif /*FEATURE_AUTO_STANDBY*/

extern STATUS RegisterAPPMGRCallbacks(void);
static USHORT GetAmsErrorCode(USHORT appMgrErrorCode);
static STATUS iADKLogInteractiveEvent(ULONG opId,void *data);
/*
*   Query for the SD resolution being used.
*    Return the 720*576 / 720*480 format on success or -1 on failure.
*/
static STATUS getSDResolution(int *currentDisplayRes)
{
    STATUS  status                          =  ERROR;
    BOOLEAN line_std_525_allowed            =  FALSE;
    BOOLEAN line_std_625_allowed            =  FALSE;

    status = STORAGE_GetLineStandard(&line_std_625_allowed, &line_std_525_allowed);
    EPGE_DBG(("STORAGE_GetLineStandard status = %d line_std_625_allowed=%d line_std_525_allowed=%d ",status,line_std_625_allowed,line_std_525_allowed));
    if(status == OK)
    {
        if(line_std_625_allowed)
         {
             *currentDisplayRes = DR_720X576I;
         }
        else
         {
             *currentDisplayRes = DR_720X480I;
         }
    }
    else
    {
        /* Handling the failure case */
        *currentDisplayRes = -1;
    }
    EPGE_DBG((" STORAGE_GetLineStandard Returned status: %d, Resolution: %d ", status, *currentDisplayRes ));
    return status;
}

/* Gets the User Preference Display Resolution.
*  If FEATURE_HDSUPPORT is defined, NVRAM is read & if the video mode is HD,
*  HD ports are checked if enabled. If not, SD Settings are Queried & returned back.
*  If FEATURE_HDSUPPORT is not defined, SD Settings are Queried & returned back.
*/
static STATUS iADKGetUserPrefDisplayResolution(ULONG OpId, void *currentDisplayRes)
{
    STATUS status               = ERROR;
    int *ipcurrentDisplayRes    = (int *)currentDisplayRes;
    int ipcurrentDisplayRestmp  = 0;

    EPGE_ENTRY_DBG(("iADKGetUserPrefDisplayResolution"));
#ifdef FEATURE_HDSUPPORT
    if(ipcurrentDisplayRes != NULL)
    {
        NVRAM_HD_SETTINGS   nvram_hd_settings   = {0};
        BOOLEAN             enabled             = FALSE;
        int                 active_video_mode   = 0;

        /* Read the NVRAM HD Settings */
        status = STORAGE_GetHDSettings (&nvram_hd_settings);
        if(status != OK)
        {
            EPGE_DBG((" STORAGE_GetHDSettings() Failed  "));
            ipcurrentDisplayRestmp = -1;
            return status;
        }

        /* Get the active_video_mode */
        active_video_mode = (nvram_hd_settings.active_video_mode & RESOLUTION_MASK) >> BIT_TO_SHIFT;

        EPGE_DBG((" NVRAM Read: active_video_mode = %d  Resolution ", nvram_hd_settings.active_video_mode));

        /* if HD & is enabled - return HD */
        switch(active_video_mode)
        {
            /* SD variations */
            /*Note:  640*480 is not handled */
            case DR_720X480I:
            case DR_720X480P:
            case DR_720X576I:
            case DR_720X576P:
                EPGE_DBG((" NVRAM  has SD Settings "));
                status = getSDResolution(&ipcurrentDisplayRestmp);
                break;
            default: /* Check for HD , else get SD formats*/
                {
                    EPGE_DBG((" NVRAM  has HD Settings "));

                    /* check if HDMI_AV_PORT is enabled or not */
                    status = APIGetAVOutputPortStatus(HDMI_AV_PORT, &enabled);
                    if((status == OK) && (enabled == TRUE))
                    {
                        EPGE_DBG((" HDMI_AV_PORT Enabled "));
                        ipcurrentDisplayRestmp = active_video_mode;
                    }
                    else /* check if YPrPb_AV_PORT is enabled or not */
                    {
                        status = APIGetAVOutputPortStatus(YPrPb_AV_PORT, &enabled);
                        if((status == OK) && (enabled == TRUE))
                        {
                           EPGE_DBG((" YPrPb_AV_PORT Enabled "));
                           ipcurrentDisplayRestmp = active_video_mode;
                        }
                        else
                        {
                            EPGE_DBG((" BOTH HDMI_AV_PORT & YPrPb_AV_PORT are not enabled & hence defaulting to SD resolution "));
                            status = getSDResolution(&ipcurrentDisplayRestmp);
                        }
                    }
                }
                break;
        }
    }
#else
    if(ipcurrentDisplayRes != NULL)
    {
        /* In case of !FEATURE_HDSUPPORT, query for SD & return */
        status = getSDResolution(&ipcurrentDisplayRestmp);
        EPGE_DBG(("getSDResolution status = %d ipcurrentDisplayRestmp=0x%x ",status,ipcurrentDisplayRestmp));
    }
#endif
    if(ipcurrentDisplayRes != NULL)
    {
        EPGE_DBG(("iADKGetUserPrefDisplayResolution() : ipcurrentDisplayRestmp =[0x%x]",ipcurrentDisplayRestmp));
        switch(ipcurrentDisplayRestmp)
        {
            case DR_720X480I:
            case DR_720X480P:
                *ipcurrentDisplayRes   = APPMGR_RESOLUTION_SD_NTSC;
                break;
            case DR_720X576I:
            case DR_720X576P:
                 *ipcurrentDisplayRes  = APPMGR_RESOLUTION_SD_PAL;
                break;
            case DR_1280X720P:
                 *ipcurrentDisplayRes  = APPMGR_RESOLUTION_HD_720p;
                break;
            case DR_1920X1080I:
                 *ipcurrentDisplayRes  = APPMGR_RESOLUTION_HD_1080i;
                break;
            case DR_1920X1080P:
                 *ipcurrentDisplayRes  = APPMGR_RESOLUTION_HD_1080p;
                break;
            default:
                 *ipcurrentDisplayRes  = APPMGR_RESOLUTION_ERROR;
                break;
        }
        EPGE_DBG(("iADKGetUserPrefDisplayResolution() : ipcurrentDisplayRes =[0x%x]",*ipcurrentDisplayRes));
    }
    EPGE_DBG(("iADKGetUserPrefDisplayResolution status = %d",status));
    EPGE_EXIT_DBG(("iADKGetUserPrefDisplayResolution"));
    return status;
}

static STATUS iADKGetPTSPCRData(ULONG OpId, void *data)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("iADKGetPTSPCRData"));
    if(data != NULL)
    {
        APPMGR_GET_PTS_PCR_DATA *_data = (APPMGR_GET_PTS_PCR_DATA *)data;

        EPGE_DBG(("iADKGetPTSPCRData _data->componentType=0x%x",_data->componentType));
        status  = APIGetLastPcrAndPts((XCONNECTION)_data->xconn, _data->componentType, (APP_PTS*)_data->pts, (APP_PCR*)_data->pcr );
        EPGE_DBG(("APIGetLastPcrAndPts status = %d",status));
    }
    EPGE_EXIT_DBG(("iADKGetPTSPCRData"));
    return status;
}

static STATUS iADKGetContentIdentifier(ULONG OpId, void *data)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("iADKGetContentIdentifier"));
    if(data != NULL)
    {
        APPMGR_GET_CONTENT_IDENTIFIER_DATA *_data = (APPMGR_GET_CONTENT_IDENTIFIER_DATA *)data;

        EPGE_DBG(("iADKGetContentIdentifier _data->event_id = 0x%x",_data->event_id));
        status  = APISchGetContentIdentifier(_data->event_id, _data->service_reference, OPPV_CONTENT_IDENTIFIER, (CONTENT_IDENTIFIER *)_data->content_identifier);
        EPGE_DBG(("APISchGetContentIdentifier status = %d",status));
    }
    EPGE_EXIT_DBG(("iADKGetContentIdentifier"));
    return status;
}


static STATUS iADKSelectService(SERVICE_REF *service,TAG xConnection)
{
    STATUS          status      = ERROR ;
    LOCATOR         loc         = {0}   ;
    XULONG          conf_handle = 0;
    TUNE_STATE      tune_state  = 0;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    EPGE_ENTRY_DBG(("iADKSelectService"));

    loc.loc.srv_ref = *service;
    loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    /* Currently supported only for primary context */
    status = ENGAPIContextGetPrimaryContextID(&context_id);
    EPGE_DBG(("iADKSelectService service_id=0x%x transport_stream_id=0x%x original_network_id=0x%x status = %d",
                            loc.loc.srv_ref.service_id,loc.loc.srv_ref.transport_stream_id,loc.loc.srv_ref.original_network_id, status));
    if (OK == status)
    {
        status = ENGAPIStreamStateLiveTune(&loc, &conf_handle, TRUE,&tune_state, TRUE, context_id);
        EPGE_DBG(("ENGAPIStreamStateLiveTune status = %d & tune_state = %ld",status,tune_state));
    }

    EPGE_EXIT_DBG(("iADKSelectService"));

    return status;
}

static STATUS iADKCurrentServiceStatus(SERVICE_REF *service,
                                      SERVICE_STATUS *status,
                                      TAG xConnection)
{
  EPGE_ENTRY_DBG(("iADKCurrentServiceStatus"));
  return APICurrentServiceStatus(service, status, (XCONNECTION)xConnection);

}

static STATUS iADKCurrentComponentStatus(SERVICE_REF *service,
                                        COMPONENT_TYPE componentType,
                                        COMPONENT_STATUS *componentStatus,
                                        TAG xConnection)
{
    EPGE_ENTRY_DBG(("iADKCurrentComponentStatus"));
    return APICurrentComponentStatus(service, componentType, componentStatus,(XCONNECTION)xConnection);

}

static STATUS iADKSelectComponent(SERVICE_REF *serviceRef,
                                 UBYTE componentTag,
                                 TAG xConnection)
{
    EPGE_ENTRY_DBG(("iADKSelectComponent"));
    return APISelectComponent((const SERVICE_REF *)serviceRef, componentTag, (XCONNECTION)xConnection);
}

static STATUS iADKVideoParameters(VIDEO_CONFIG *vc, TAG xConnection)
{
    EPGE_ENTRY_DBG(("iADKVideoParameters"));
    return APIEnquireVideoParameters(vc, (XCONNECTION)xConnection);
}


static STATUS iADKEnableComponent(COMPONENT_TYPE component,
                                 BOOLEAN enable,
                                 TAG xConnection)
{
    EPGE_ENTRY_DBG(("iADKEnableComponent"));
    return APIEnableComponent(component, enable, (XCONNECTION)xConnection);
}

static STATUS iADKStartVideoDecoding(TAG xConnection)
{
    STATUS  status  =   ERROR;
    EPGE_ENTRY_DBG(("iADKStartVideoDecoding"));
    status = ENGAPIStreamStartAVDecodingXConn((XCONNECTION)xConnection);
    EPGE_DBG(("iADKStartVideoDecoding() : status=[%d]", status ));
    EPGE_EXIT_DBG(("iADKStartVideoDecoding"));
    return status;
}


static STATUS iADKSetFreezeFrameMode(VIDEO_STOP_MODES mode, TAG xConnection)
{
    EPGE_ENTRY_DBG(("iADKSetFreezeFrameMode"));
    return STORAGE_SetDefaultFreezeFrameMode(mode);
}


static STATUS iADKGetFreezeFrameMode(VIDEO_STOP_MODES *mode, TAG xConnection)
{
    EPGE_ENTRY_DBG(("iADKGetFreezeFrameMode"));
    return STORAGE_GetDefaultFreezeFrameMode(mode);
}

static STATUS iADKEnquiryGetServiceName(SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size)
{
    EPGE_ENTRY_DBG(("iADKEnquiryGetServiceName"));
    return APIServiceName((const SERVICE_REF *)service_ref, name, max_size);
}

static STATUS iADKEnquiryGetServiceProvider(SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size)
{
    EPGE_ENTRY_DBG(("iADKEnquiryGetServiceProvider"));
    return APIServiceProvider((const SERVICE_REF *)service_ref,provider, max_size);
}

static STATUS iADKEnquiryGetServiceInfo(SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    EPGE_ENTRY_DBG(("iADKEnquiryGetServiceInfo"));
    return APIServiceInfo ((const SERVICE_REF *)service_ref, service_info);
}

static STATUS iADKEnquiryGetServiceType(SERVICE_REF *service_ref, UBYTE *service_type)
{
    EPGE_ENTRY_DBG(("iADKEnquiryGetServiceType"));
    return APIServiceType ((const SERVICE_REF *)service_ref, service_type);
}

static STATUS iADKEnquiryServiceRefToPseudoCh(SERVICE_REF *service_ref, USHORT *pseudoch,TABLE_TYPE table)
{
    EPGE_ENTRY_DBG(("iADKEnquiryServiceRefToPseudoCh"));
    return APIServiceRefToPseudoCh((const SERVICE_REF *)service_ref, pseudoch, table);
}

static STATUS iADKEnquirySchEventDescription(SERVICE_REF *service_ref,
                                                       USHORT event_id,
                                                       NDS_TIME *date_time,
                                                       UBYTE *event_description,
                                                       UBYTE *max_size,
                                                       BOOLEAN time_search)
{
    DVB_EVENT_REF dvb_event_ref ;
    EPGE_ENTRY_DBG(("iADKEnquirySchEventDescription"));
    dvb_event_ref.original_network_id = service_ref->original_network_id;
    dvb_event_ref.service_id = service_ref->service_id;
    dvb_event_ref.transport_stream_id = service_ref->transport_stream_id;
    dvb_event_ref.event_id = event_id;
    EPGE_DBG(("iADKEnquirySchEventDescription nw_id=0x%x svc_id=0x%xtransport_stream_id=0x%x event_id =0x%x ",dvb_event_ref.original_network_id,dvb_event_ref.service_id,dvb_event_ref.transport_stream_id,dvb_event_ref.event_id));
    EPGE_EXIT_DBG(("iADKEnquirySchEventDescription"));
    return APISchEventDescription((const DVB_EVENT_REF *)&dvb_event_ref, date_time, event_description, max_size, time_search);
}

static STATUS iADKGenreSchGridEvent(SERVICE_REF *service_ref,
                                    UBYTE present_following,
                                    UBYTE max_size,
                                    GENRE_SCH_GRID_EVENT *grid_event)
{
    UBYTE num_events = 1;
    EPGE_ENTRY_DBG(("iADKGenreSchGridEvent"));
    return  APISchEventServiceGroup(service_ref,
                                            present_following, max_size, grid_event,
                                            &num_events, FALSE);
}

static STATUS iADKGetNumAudioLangs(SERVICE_REF *service_ref,
                                   USHORT *language_count,
                                   TAG xConnection)
{
    EPGE_ENTRY_DBG(("iADKGetNumAudioLangs"));
    return APINumAudioLangs((const SERVICE_REF *)service_ref, language_count, (XCONNECTION)xConnection);
}

static STATUS iADKGetAudioLang(SERVICE_REF *service_ref,
                               USHORT language_number,
                               ISO639 *language,
                               TAG xConnection)
{
    STATUS status = ERROR;
    USHORT audio_desc_cnt = 1;
    AUDIO_DESC_EX audio_desc = {0};

    EPGE_ENTRY_DBG(("iADKGetAudioLang"));

    status =  APIGetAudioLangDescEx((XCONNECTION)xConnection, service_ref,
                        language_number, &audio_desc_cnt, &audio_desc);
    if(status == OK)
    {
        memcpy ((ISO639*)language, audio_desc.lang.lang, sizeof(ISO639));
    }
    return status;
}

static STATUS iADKGetCurrentXConnection(TAG *xConnection)
{

    XCONNECTION xcon=XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("iADKGetCurrentXConnection"));

    if (xConnection != NULL)
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(&xcon,NULL);
        *xConnection = (TAG)xcon;
    }
    EPGE_EXIT_DBG(("iADKGetCurrentXConnection"));
    return OK;
}

/************************************************************************/
/* CA For ITV                                                           */
/************************************************************************/

static STATUS iADKIsPurchaseSlotFree(BOOLEAN *b_slot_available)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("iADKIsPurchaseSlotFree"));
    if (b_slot_available != NULL)
    {
        /* There is no interface for determining whether there is a free NVRAM slot to
           store a record of an interactive purchase.
           The iTV engine will prevent a purchase from taking place if no
           free slot is available so ensure we always indicate a free slot here.
           Storing a record of an interactive purchase will simply fail if no NVRAM
           slot is available. */
        *b_slot_available = TRUE;

        status = OK;
        EPGE_DBG(("iADKIsPurchaseSlotFree status = %d b_slot_available = %x",status,*b_slot_available));
    }
    EPGE_DBG(("iADKIsPurchaseSlotFree() : status=[%d]", status ));
    EPGE_EXIT_DBG(("iADKIsPurchaseSlotFree"));
    return status;
}

static STATUS iADKStorePurchaseRecord(USHORT slot_number, UBYTE *title, UBYTE *price)
{
    EPGE_ENTRY_DBG(("iADKStorePurchaseRecord"));
   return XTVEIM_SetHistoryInfo(slot_number, title, price);
}

/* Called by an iTV engine after a parental lock exception has been flagged through N3T309 interface
 * This is to enquire the EPG if the user has to be prompted to enter PIN at this point
 * or else the EPG should override the limit in the background w/o having the user enter the
 * PIN */
static STATUS iADKIsParentalLockPinRequired(BOOLEAN *pinRequired)
{
    STATUS              status              = ERROR;
    PL_PARENTAL_EVENT   parental_payload    = {0,{0}};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    EPGE_ENTRY_DBG(("iADKIsParentalLockPinRequired"));

    status = ENGAPIContextGetPrimaryContextID(&context_id);
    if((pinRequired != NULL) && (OK == status))
    {
        /* assume that we have a rating problem & we are outside booking process
         * This assumption is valid because an iTV engine will call this only when it encounters
         * rating problem for a current event */
        parental_payload.event = PARENTAL_EVENT_RATING_PROBLEM;
        parental_payload.private_data = (TAG)(ULONG)context_id;
        status = VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);

        /* now ask the parental module if user need to override rating */
        *pinRequired = PARENTAL_IsWaitingForOverride();
        EPGE_DBG(("iADKIsParentalLockPinRequired  pinRequired = %x",*pinRequired));
    }
    EPGE_EXIT_DBG(("iADKIsParentalLockPinRequired"));
    EPGE_DBG(("iADKIsParentalLockPinRequired() : status=[%d]", status ));
    return status;
}

/* This is called by the iEngine to know if the current service has been blocked by the user */
static STATUS iADKIsServiceBlocked(BOOLEAN *isCurrentServiceBlocked)
{
    STATUS  status = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    EPGE_ENTRY_DBG(("iADKIsServiceBlocked"));
    status = ENGAPIContextGetPrimaryContextID(&context_id);
    if((isCurrentServiceBlocked != NULL) && (OK == status))
    {
        *isCurrentServiceBlocked = VIDEOGUARD_GetBlockedStatus(context_id);
        status = OK;
        EPGE_DBG(("iADKIsServiceBlocked isCurrentServiceBlocked =%x",*isCurrentServiceBlocked));
    }
    EPGE_DBG(("iADKIsServiceBlocked status = %d",status));
    EPGE_EXIT_DBG(("iADKIsServiceBlocked"));
    return status;
}

/* This is called by iEngine to set the subtitle font to be used for text based subtitles */
static STATUS iADKSetSubtitleFont(FONT *subtitle_font)
{
    STATUS  status                  = ERROR;
    FONT    *client_subtitle_font   = NULL;

    EPGE_ENTRY_DBG(("iADKSetSubtitleFont"));
    client_subtitle_font = CLIENT_ClientSubtitleFont();

    /* APISetSubtitleFont is allowed only if CLIENT_SUBTITLE_FONT is defined */
    if(subtitle_font != NULL && client_subtitle_font != NULL)
    {
        status = APISetSubtitleFont(subtitle_font);
    }
    EPGE_DBG(("iADKSetSubtitleFont status = %d",status));
    EPGE_EXIT_DBG(("iADKSetSubtitleFont"));
    return status;
}

/* This is called when parental rating PIN has been successfully entered by the iAPP user
 * EPG needs to update its state as if the user has overridden the limits from the EPG itself */
static STATUS iADKParentalLimitOverriden(void)
{
    STATUS                      status              = ERROR                         ;
    PL_PARENTAL_EVENT           payload             = {PARENTAL_EVENT_NONE,{0}}         ;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    EPGE_ENTRY_DBG(("iADKParentalLimitOverriden"));

    /* Only primary context will be active when Interactive app is running*/
    status = ENGAPIContextGetPrimaryContextID(&context_id);
    if (OK == status)
    {
        /* notify the videoguard module that the rating limit has been overridden by the user */
        payload.event = PARENTAL_EVENT_VALID_PIN_ENTRY;
        payload.private_data = (TAG)(ULONG)context_id;
        status = VIDEOGUARD_HandleParentalRatingEvent (&payload);
    }
    EPGE_DBG(("iADKParentalLimitOverriden status = %d",status));
    EPGE_EXIT_DBG(("iADKParentalLimitOverriden"));

    return status;
}

/* This is called when blocked channel's PIN has been successfully entered by the iAPP user
 * In the future blocked channels can have a separate PIN which can be verified in this function itself.
 * EPG needs to update its state as if the user has entered the blocked channel's PIN from the EPG */
static STATUS iADKPinValidated(UBYTE *pin)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("iADKPinValidated"));
    if (pin != NULL)
    {
        /* remember that the user has overridden the blocked channel's lock */
        status = ENGAPIBlockedOverrideBlocking(BLOCKED_EVENT_OVERRIDE_BLOCKING);
    }
    EPGE_DBG(("iADKPinValidated status = %d",status));
    EPGE_EXIT_DBG(("iADKPinValidated"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : iADKGetEventBooking
 *  Description   : Booking/purchase through the iApp.
 *
 *  Parameters    : The service reference and the event id to book/purchase
 *  Changes       :
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/
static STATUS iADKGetEventBooking (SERVICE_REF *service_ref, USHORT event_id)
{
    EPGE_ENTRY_DBG(("iADKGetEventBooking"));
    /*event_id is need to be set with the global variable before exiting the
    interactive as it might not be able to set it if EPG comes up first and request for
    event_id that needs to be booked*/
    ENGAPISystemSetInteractiveBookinginfo(service_ref, event_id);

    /* Set the ITV exit reason code as book from interactive */
    ENGAPIAppStateSetLastITVExitEvent(AP_EV_ITV_BOOK_FROM_ITV);

    /*Quit the application before start the booking/purcahse process*/
    ApplicationExitInteractive();
    EPGE_EXIT_DBG((iADKGetEventBooking));
    return OK;
}

static STATUS iADKSetSoftwareDownloadState(ULONG opId, void *data)
{
    STATUS status = ERROR;
    ENG_SW_DWLD_STATE download_option = 0;

    EPGE_ENTRY_DBG(("iADKSetSoftwareDownloadState"));
    if (NULL == data)
        return ERROR;

    download_option = *((ENG_SW_DWLD_STATE*)data);
    EPGE_DBG(("iADKSetSoftwareDownloadState: download_option[%d]",
            download_option));
    status = ENGAPISWDownloadSetSoftwareDownloadState(download_option);
    EPGE_EXIT_DBG(("iADKSetSoftwareDownloadState"));

    return status;
}

static STATUS iADKIsSoftwareDownloadPending(ULONG opId, void *data)
{
    BOOLEAN flag = FALSE;

    EPGE_ENTRY_DBG(("iADKIsSoftwareDownloadPending"));
    if (NULL == data)
        return ERROR;

    flag = ENGAPISWDownloadIsAnyPendingEventInfo();
    *((BOOLEAN*)data) = flag;
    EPGE_DBG(("iADKIsSoftwareDownloadPending status[%d]",
            *((BOOLEAN*)data)));
    EPGE_EXIT_DBG(("iADKIsSoftwareDownloadPending"));

    return OK;
}

static STATUS iADKGetSoftwareDownloadInfo(ULONG opId, void *data)
{
    STATUS status = ERROR;
    SW_DWLD_MODE download_type = 0;

    EPGE_ENTRY_DBG(("iADKGetSoftwareDownloadInfo"));
    if (NULL == data)
        return ERROR;

    status = ENGAPISWDownloadGetPendingEventInfo(&download_type);
    *((USHORT*)data) = (USHORT)download_type;
    EPGE_DBG(("iADKGetSoftwareDownloadInfo download_type[%d]",
            *((USHORT*)data)));
    EPGE_EXIT_DBG(("iADKGetSoftwareDownloadInfo"));

    return status;
}

static STATUS iADKSetSoftwareDownloadListenerCallback(ULONG opId, void *data)
{
    EPGE_ENTRY_DBG(("iADKSetSoftwareDownloadListenerCallback"));
    ENGAPISWDownloadRegisterSoftwareDownloadHandler((STATUS (*)(USHORT))data);
    EPGE_DBG(("iADKSetSoftwareDownloadListenerCallback"));
    EPGE_EXIT_DBG(("iADKSetSoftwareDownloadListenerCallback"));

    return OK;
}

/************************************************************************/
/* END OF CA For ITV                                                    */
/************************************************************************/

STATUS RegisterAPPMGRCallbacks(void)
{

    STATUS status = OK;

    EPGE_ENTRY_DBG(("RegisterAPPMGRCallbacks"));
    APPMGRRegisterServiceCallbacks(iADKSelectService,
        iADKCurrentServiceStatus,
        iADKCurrentComponentStatus,
        iADKSelectComponent,
        iADKVideoParameters,
        iADKEnableComponent,
        iADKStartVideoDecoding,
        iADKSetFreezeFrameMode,
        iADKGetFreezeFrameMode,
        iADKEnquiryGetServiceName,
        iADKEnquiryGetServiceProvider,
        iADKEnquiryGetServiceInfo,
        iADKEnquiryGetServiceType,
        iADKEnquiryServiceRefToPseudoCh,
        iADKEnquirySchEventDescription,
        iADKGetCurrentXConnection);

    APPMGRRegisterGenreSchEventEnqCallback(iADKGenreSchGridEvent);

    APPMGRRegisterAudioCallbacks(iADKGetNumAudioLangs, iADKGetAudioLang);

    APPMGRRegisterEventBookingCallback(iADKGetEventBooking);

    APPMGRRegisterCallbacks(&(APPMGRRegisteredInterfaces[0]));

    APPMGREnableTransitionLogging(TRUE);
    APPAMSRegisterCallback(iADKLogInteractiveEvent);

/************************************************************************/
/* CA For ITV                                                           */
/************************************************************************/
    APPMGRRegisterPINCallbacks                   (iADKParentalLimitOverriden,
                                                        iADKPinValidated);
    APPMGRRegisterBlockedServiceCallback         (iADKIsServiceBlocked);

    APPMGRRegisterSetSubtitleFontCallback        (iADKSetSubtitleFont);

    APPMGRRegisterParentalLockPinRequiredCallback(iADKIsParentalLockPinRequired);

    APPMGRRegisterCACallbacks                    (iADKIsPurchaseSlotFree,
                                                        iADKStorePurchaseRecord);

/************************************************************************/
/* Register call backs for IP                                           */
/************************************************************************/


#ifdef FEATURE_IP_SUPPORT
    EPGE_DBG(("APPMGRRegisterIPCallbacks"));
    APPMGRRegisterIPCallbacks(&(APPMGRRegisterIPInterfaces[0]));
#endif /* FEATURE_IP_SUPPORT */

    EPGE_EXIT_DBG(("RegisterAPPMGRCallbacks"));
    EPGE_DBG(("RegisterAPPMGRCallbacks() : status=[%d]", status ));

    return status;
}

/* Use this function to read resource from old GIRGIT_1_0 resourcepool.For new resourcepool2.0 this function wont work,
   So use the functions in natrputil.c which interacts directly without folowing legacy appmangaer path */
static STATUS iADKReadResource(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
 #ifdef FEATURE_GIRGIT_1_0
    APPMGR_CB_READ_RESOURCE_DATA *resource = (APPMGR_CB_READ_RESOURCE_DATA*)payload;
    RESOURCE_INFO resource_info = {0};
    RESOURCE_DATA_EX res_data_ex = {0};


    EPGE_ENTRY_DBG(("iADKReadResource"));

    resource->size = 0;
    resource->data = NULL;
    if (resource->type == ID_ADIMAGES)
    {
        resource->type = ID_IMAGES;
        resource->girgit_action = RESOURCE_TYPE_AD;
    }
    resource_info.res_id = resource->id;
    resource_info.resp_type = resource->type;
    resource_info.resp_location = resource->location;
    resource_info.link_type = resource->link_type;
    resource_info.girgit_action = resource->girgit_action;

    EPGE_DBG(("iADKReadResource resource->girgit_action=0x%x resource->type=0x%x",resource->girgit_action,resource->type));
    status = ENGAPIResourcePoolGetResourceDataEx(&resource_info, &res_data_ex);

    resource->data = res_data_ex.resource;
    resource->size = res_data_ex.res_size;
    resource->extra_info = res_data_ex.extra_info;

#endif

    EPGE_EXIT_DBG(("iADKReadResource"));
    return status;

}

static STATUS iADKRegisterRPChangeNotification(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    APPMGR_CB_RP_NOTIFICATION *rp_info = NULL;

    rp_info = (APPMGR_CB_RP_NOTIFICATION *)payload;
#ifdef FEATURE_GIRGIT_1_0
    status = ENGAPIResourcePoolRegisterForChangeNotification(rp_info->RPID,
                rp_info->resp_type, (RPChangeCallback)rp_info->handler);
#endif
#ifdef FEATURE_RESOURCE_POOL
    status = RPAPIRegisterResourcePoolUpdateListener(RESOURCE_POOL_HANDLE_ALL,
                (RPChangeListener)rp_info->handler, RESOURCE_SCHEMA_FILTER_ALL);
#endif
    return status;
}

static STATUS iADKUnRegisterRPChangeNotification(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    APPMGR_CB_RP_NOTIFICATION *rp_info = NULL;

    rp_info = (APPMGR_CB_RP_NOTIFICATION *)payload;
#ifdef FEATURE_GIRGIT_1_0
    status = ENGAPIResourcePoolUnRegisterForChangeNotification((RPChangeCallback)rp_info->handler);
#endif
    return status;
}

static STATUS iADKHandleResourceFileStatus(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = STATUS_CONTINUE;
#ifdef FEATURE_GIRGIT_1_0
    ENG_FILE_LIST_ENTRY *eng_file   = NULL;

    APPMGR_CB_RES_ACQUISITION_STATUS_DATA *res = (APPMGR_CB_RES_ACQUISITION_STATUS_DATA*)payload;

    EPGE_ENTRY_DBG(("iADKHandleResourceFileStatus"));
    eng_file = RESPOOL_GetEngFileListEntry((OBJ_TAG)res->obj_tag);

    if (eng_file != NULL)
    {
        eng_file->handler(eng_file->resp_type,
            eng_file->resp_listener_id,
            eng_file->file_name,
            res->status,
            res->data,
            res->size,
            eng_file->link_type,
            eng_file->girgit_action);

        /* Ref. CQ 793054. update the file_entry as it might be invalid after the callback */
        eng_file = RESPOOL_GetEngFileListEntry((OBJ_TAG)res->obj_tag);
        RESPOOL_COREFILEClose(eng_file);
        status = OK;
    }
  else
#endif
    {
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING 
        status = XTVDEVICEVALIDATION_OFSHandler(payload);
        if (status != STATUS_CONTINUE)
        {
            EPGE_DBG((" iADKHandleResourceFileStatus : processed in Pluggable device "));
        }
        else
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
        {
#ifdef FEATURE_OVERLAY_APP
            /* If the object tag is not found in respool, pass it on to Overlay App handler */
            EPGE_DBG(("iADKHandleResourceFileStatus calls OVERLAYAPP_OFSHandler with event = 0x%x",event));
            status = OVERLAYAPP_OFSHandler(event, payload);
#endif /* FEATURE_OVERLAY_APP */
        }
    }

    EPGE_EXIT_DBG(("iADKHandleResourceFileStatus"));
    return status;
}

static STATUS iADKSetApplicationType(_in_ ULONG event, _in_ void* payload)
{
    APPMGR_APP_TYPE *app_type = (APPMGR_APP_TYPE*)payload;

    EPGE_ENTRY_DBG(("iADKSetApplicationType"));
    EPGE_DBG(("iADKSetApplicationType app_type=0x%x",*app_type));
    switch(*app_type)
    {
    case APPMGR_APP_TYPE_JEPG:
    APISetCoreConfigParam(KEEP_DISPLAY_FORMAT_IN_DOWNSCALED_VIDEO,(TAG)CLIENT_IsKeepDisplayFormatInPIGWindow());
    ENGAPIStatesSetApplicationType(A_EPG);
        break;
    case APPMGR_APP_TYPE_ITV:
    APISetCoreConfigParam(KEEP_DISPLAY_FORMAT_IN_DOWNSCALED_VIDEO,(TAG)FALSE);
        ENGAPIStatesSetApplicationType(A_ITV);
        break;
    default:
        EPGE_ERROR_DBG(("iADKSetApplicationType NOT KNOWN"));
        break;
    }
    EPGE_EXIT_DBG(("iADKSetApplicationType"));
    return OK;
}

static STATUS iADKJEPGShutdown(_in_ ULONG event, _in_ void* payload)
{
    EPGE_ENTRY_DBG((iADKJEPGShutdown));
    EPG_Platform_shutdown();
    APPMGREvent_Shutdown();
    EPGE_EXIT_DBG((iADKJEPGShutdown));
    return OK;
}

static STATUS iADKGetApplicationType(_in_ ULONG event, _in_ void* payload)
{
    APPLICATION_TYPE *app_type = (APPLICATION_TYPE*)payload;

    EPGE_DBG(("iADKGetApplicationType"));
    *app_type = ENGAPIStatesGetApplicationType();
    EPGE_DBG(("ENGAPIStatesGetApplicationType() app_type = %d ", *app_type));
    return OK;
}

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT

static STATUS iADKStartTimer(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    APPMGR_CB_START_TIMER_INFO *timer_info = (APPMGR_CB_START_TIMER_INFO*)payload;

    status = TIMERUTIL_StartTimer(timer_info->timer_id,timer_info->delay,
        (TIMER_CALLBACK) timer_info->timer_callback,timer_info->user_data);
    EPGE_DBG(("iADKStartTimer TIMERUTIL_StartTimer status = %d  ", status));
    return status;
}

static STATUS iADKStopTimer(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    APPMGR_CB_STOP_TIMER_INFO *timer_info = (APPMGR_CB_STOP_TIMER_INFO*)payload;

    status = TIMERUTIL_StopTimer(timer_info->timer_id);
    EPGE_DBG(("iADKStopTimer TIMERUTIL_StopTimer status = %d  ", status));
    return status;
}

static STATUS iADKGetNumEnhancedKey(_in_ ULONG event, _in_ void* payload)
{
    APPMGR_CB_ENHANCED_KEY_NUM *data = (APPMGR_CB_ENHANCED_KEY_NUM*)payload;

    data->num_of_enhanced_key = CLIENT_NumEnhancedKey();
    EPGE_DBG(("iADKGetNumEnhancedKey data->num_of_enhanced_key  = %d  ", data->num_of_enhanced_key));
    return OK;

}

static STATUS iADKGetEnhancedKeyInfo(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    APPMGR_CB_ENHANCED_KEY_INFO *data = (APPMGR_CB_ENHANCED_KEY_INFO*)payload;

    status = CLIENT_getEnhancedKeyInfo(data->key_table_index,&(data->key_code), data->key_type);
    EPGE_DBG(("CLIENT_getEnhancedKeyInfostatus  = %d  ", status));
    return status;
}

static STATUS iADKGetEnhancedKeyDuration(_in_ ULONG event, _in_ void* payload)
{
    APPMGR_CB_KEY_DURATION_INFO *data = (APPMGR_CB_KEY_DURATION_INFO*)payload;
#ifdef FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
    UBYTE hold_time = 0;
    UBYTE repeat_period = 0;
#endif

    switch(data->duration_ype)
    {
    case LONG_KEY_DURATION:
#ifdef FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
        if (CLIENT_SetKeyRepeatPeriod(&hold_time, &repeat_period) == OK)
        {
            /* For advance key feature, duration is expected to be in units of (millisecs/10). */
            data->key_duration = ((CLIENT_GetLongKeyDuration()/10)/repeat_period);
        }
#else
        data->key_duration = CLIENT_GetLongKeyDuration();
#endif
         break;
    case REPEAT_KEY_DURATION:
         data->key_duration = CLIENT_GetRepeatKeyDuration();
         break;
    case REPEAT_KEY_LATENCY:
         data->key_duration = CLIENT_GetRepeatKeyLatency();
         break;
    default:
        data->key_duration = 0;
        break;
    }
    return OK;
}

/* This API is used to retrieve the legacy key repeat and latency period.  This will be
used to give proper key events notifications to Legacy IAPP which does not support
FEATURE_LONG_REPEAT_KEY_SUPPORT. Also this will provide the info whether the
legacy SHIM key handling for IApp is enabled or not */
static STATUS iADKGetLegacyIAppKeyHandlingInfo(_in_ ULONG event, _out_ void *payload)
{
    STATUS status = ERROR;

    if (NULL != payload)
    {
        status = ENGAPISystemGetLegacyIAppKeyHandlingInfo(payload);
    }

    return status;
}

#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */

#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)

/* This API is used to handle long key press. generally application will be handling the same. Default
     handling will be done here based on client macro */
static STATUS iADKHandleEnhancedKeyPress(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = OK;

    if (NULL != payload)
    {
        EPGE_DBG((" iADKHandleEnhancedKeyPress event = 0x%x key event = 0x%x",event, ((APPMGR_KEY_PAYLOAD*)payload)->key_code));

        /* if key type is APPMGR_KEY_LONG then check if any action need to be taken */
        if (APPMGR_KEY_LONG == ((APPMGR_KEY_PAYLOAD*)payload)->state)
        {
            status = ENGAPISystemActionOnLongKeyPress (((APPMGR_KEY_PAYLOAD*)payload)->key_code);
        }
    }
    return status;
}

/* Called by App manager to get default enhanced client key configuration to fill
*   static key table in engine. Following function reads and fill the full client defined key
*   configuration table in to the payload passed. */
static STATUS iADKGetEnhancedKeyConfig (_in_ ULONG event, _out_ void *payload)
{
    USHORT key_index = 0;
    APPMGR_ENHANCE_KEY_CONFIG *enhance_key_config = (APPMGR_ENHANCE_KEY_CONFIG *)payload;

    if (NULL == enhance_key_config)
    {
        return ERROR;
    }
    for (key_index = 0; key_index < EPGE_MAX_ENHANCED_KEY_MAP_COUNT; key_index++)
    {
        ENGAPISystemGetKeyinfo(key_index, (void *)&enhance_key_config[key_index]);
    }
    return OK;
}
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT || FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

/* Propagates the CA event status and signal status information */
static STATUS iADKPropagateSystemEventInfo(_in_ ULONG event, _in_ void* payload)
{
     APPMGR_CB_SYSTEM_EVENT_INFO *data = (APPMGR_CB_SYSTEM_EVENT_INFO*)payload;

     EPGE_DBG((" iADKPropagateSystemEventInfo event = %d data->event = %d",event,data->event));

    if (((data->event  & EV_CA_EVENT_MSK) == EV_CA_EVENT) || (data->event == AP_EV_EPG_RESTRICTION_PARENTAL_RATING)
        ||(data->event == AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL) || (data->event == AP_EV_EPG_RESTRICTION_TIME_BASED_BLOCKED))
     {
        VIDEOGUARD_PropagateEvent (data->event , data->payload);
     }
    if (data->event == EV_SERVICE_STATUS)
     {
        TRANSPORTSTREAM_PropagateEvent (data->event , data->payload);
     }
    if (data->event == EV_HDCP_STATUS || data->event == EV_HDMI_DVI_HOTPLUG)
    {
#ifdef FEATURE_HDSUPPORT
        SYSTEM_HDMIPropagateEvent(data->event , data->payload);
#endif /*FEATURE_HDSUPPORT*/
    }
    if (data->event == EV_USER_CONFIRM_DOWNLOAD)
    {
        SWDOWNLOAD_PropagateEvent(data->event , data->payload);
    }
    if (data->event  == AP_EV_XCATALOG_NOTIFY_RECORD)
    {
        XTVSIM_Propagate(data->event , data->payload);
    }
    if ((data->event & AP_EV_XPVR_NOTIFY) == AP_EV_XPVR_NOTIFY )
    {
        STREAMSTATE_Propagate(data->event, data->payload);
    }
    
#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if ((data->event & AP_EV_UPLAYER_SESSION) == AP_EV_UPLAYER_SESSION )
    {
        STREAMSTATE_PropogateUplayerEvent(data->event, data->payload);
    }
#endif /*ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT*/
     return OK;
}
/*****************************************************************************
*
* Function Name : iADKLogInteractiveEvent
* Description   : Callback for logging interactive AMS events
*
* Arguments     : IN: opId - Operation ID
*                 IN: data - Pointer to a APPAMS_CB_AMS_LOGITVEVENT structure
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
static STATUS iADKLogInteractiveEvent(ULONG opId, void *data)
{
    STATUS rc = ERROR;

    EPGE_ENTRY_DBG(("iADKLogInteractiveEvent"));
    if (data != NULL)
    {
        APPMGR_CB_LOGITVEVENT_DATA *opData = (APPMGR_CB_LOGITVEVENT_DATA *)data;

        UBYTE *amsData = NULL;  /* Pointer to data to pass to AMS engine */
        USHORT amsEvType = 0;   /* AMS event type */
        UBYTE appErrCode[2];    /* Buffer for storing app error code */

        rc = OK;

        /* Determine the event that needs to be logged */
        EPGE_DBG(("iADKLogInteractiveEvent opData->eventType=0x%x",opData->eventType));
        switch(opData->eventType)
        {
            case APPAMS_EVENT_APP_TRIGGER:
                amsEvType = AMS_EVENT_APP_TRIGGER;
                break;

            case APPAMS_EVENT_APP_LOADED:
                amsEvType = AMS_EVENT_APP_LOADED;
                break;

            case APPAMS_EVENT_APP_UNLOADED:
                /* Check that an application error code has been supplied */
                if ((opData->data != NULL) && (opData->dataLength >= 2))
                {
                    USHORT amsErrCode;
                    USHORT errCode = (USHORT)(opData->data[0]);

                    errCode <<= 8;
                    errCode |= (USHORT)(opData->data[1]);

                    /* Convert the supplied error code to an AMS error code */
                    amsErrCode = GetAmsErrorCode(errCode);

                    amsEvType = AMS_EVENT_APP_UNLOADED;

                    /* Package up the error code data */
                    appErrCode[0] = (UBYTE)(amsErrCode >> 8);
                    appErrCode[1] = (UBYTE)amsErrCode;

                    amsData = appErrCode;
                }
                else
                {
                    rc = ERROR;
                }
                break;

            case APPAMS_EVENT_APP_PRIVATE_DATA:
                amsEvType = AMS_EVENT_APP_PRIVATE_DATA;
                /* Just pass on a pointer to the data provided */
                amsData = opData->data;
                break;

            default:
                EPGE_ERROR_DBG(("Default CASE ERROR"));
                rc = ERROR;
                break;
        }

        if (rc == OK)
        {
            /* Log the interactive event */
            rc = APILogAMSInteractiveEvent( opData->appId,
                                            opData->providerId,
                                            amsEvType,
                                            amsData,
                                            opData->dataLength
                                          );
            EPGE_DBG(("APILogAMSInteractiveEvent status=%d",rc));

        }
    }
    EPGE_DBG(("iADKLogInteractiveEvent status=%d",rc));
    EPGE_EXIT_DBG(("iADKLogInteractiveEvent"));
    return rc;
}

/*****************************************************************************
*
* Function Name : GetAmsErrorCode
* Description   : Gets the AMS API error code for the corresponding App
*                 Manager error code.
*
* Arguments     : IN: appmgrErrCode - App Manager application error code
* Modifies      :
* Returns       : AMS error code
*
*****************************************************************************/
static USHORT GetAmsErrorCode(USHORT appMgrErrorCode)
{
    USHORT amsErrorCode = AMS_ERROR_UNKNOWN;

    EPGE_ENTRY_DBG(("GetAmsErrorCode"));
    EPGE_DBG(("GetAmsErrorCode appMgrErrorCode=%d",appMgrErrorCode));
    switch(appMgrErrorCode)
    {
        case APPMGR_ERROR_NONE:
            amsErrorCode = AMS_ERROR_NONE;
            break;

        case APPMGR_ERROR_NO_MEMORY_LEFT:
            amsErrorCode = AMS_ERROR_NO_MEMORY_LEFT;
            break;

        case APPMGR_ERROR_FILE_NOT_FOUND:
            amsErrorCode = AMS_ERROR_FILE_NOT_FOUND;
            break;

        case APPMGR_ERROR_FILE_OPEN:
            amsErrorCode = AMS_ERROR_FILE_OPEN_ERROR;
            break;

        case APPMGR_ERROR_JAVASCRIPT:
            amsErrorCode = AMS_ERROR_JAVASCRIPT;
            break;

        case APPMGR_ERROR_HTML_TAG:
            amsErrorCode = AMS_ERROR_HTML_TAG_ERROR;
            break;

        case APPMGR_ERROR_HTTP_BAD_REQUEST:
            amsErrorCode = AMS_ERROR_HTTP_BAD_REQUEST;
            break;

        case APPMGR_ERROR_HTTP_ACCESS_FORBIDDEN:
            amsErrorCode = AMS_ERROR_HTTP_ACCESS_FORBIDDEN;
            break;

        case APPMGR_ERROR_HTTP_CONTENT_NOT_FOUND:
            amsErrorCode = AMS_ERROR_HTTP_CONTENT_NOT_FOUND;
            break;

        case APPMGR_ERROR_HTTP_CONTENT_GONE:
            amsErrorCode = AMS_ERROR_HTTP_CONTENT_GONE;
            break;

        case APPMGR_ERROR_HTTP_SERVER_ERROR:
            amsErrorCode = AMS_ERROR_HTTP_SERVER_ERROR;
            break;

        default:
            EPGE_ERROR_DBG(("appMgrErrorCode code unknown"));
            break;
    }
    EPGE_DBG(("GetAmsErrorCode amsErrorCode=%d",amsErrorCode));
    EPGE_EXIT_DBG(("GetAmsErrorCode"));
    return amsErrorCode;
}

/*****************************************************************************
*
* Function Name : ReturnPathHandler
* Description   : Handler for Return Path Configuration
*
* Arguments     : IN: event   - Event from CORE
* Arguments     : IN: payload - Payload of the event
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS
    ReturnPathHandler(_in_ ULONG event, _in_ void* payload)
{
    STATUS                  status      =   ERROR;

    EPGE_ENTRY_DBG(("ReturnPathHandler"));

    #ifdef RETURN_PATH_SUPPORTED
    {
        RETURN_PATH_CFG_STRUCT  cfg         =   {0};

        EPGE_DBG(("ReturnPathHandler() :RETURN_PATH_SUPPORTED"));

        /*  If IP Return path is configured and IP Configuration feature (DHCP/Static)
         *  is enabled, then init the IP return path by checkin the persistent store
         */
        CLIENT_GetReturnpathDetails(&cfg);
        if (((cfg.return_path_type & RPATH_MASK_ETHERNET) != 0) &&
             (CLIENT_IsIPConfigSupportEnabled() == TRUE))
        {
            STORAGE_InitIPParameters();
        }
        APPSTATE_SetupReturnPath();
        status = OK;
    }
    #endif /* RETURN_PATH_SUPPORTED */
    EPGE_DBG(("ReturnPathHandler status=%d",status));
    EPGE_EXIT_DBG((ReturnPathHandler));
    return status;
}

static STATUS
    iADKGetReturnPathAvailability(_in_ ULONG event, _in_ void* payload)
{
    STATUS                  status      =   ERROR;
    BOOLEAN* IsAvailable   = (BOOLEAN*)payload;

    EPGE_ENTRY_DBG(("GetReturnPathAvailability"));

	*IsAvailable = FALSE;

    #ifdef RETURN_PATH_SUPPORTED
    {
        RETURN_PATH_CFG_STRUCT  cfg         =   {0};

        CLIENT_GetReturnpathAvailabilityDetails(&cfg);

        if (((cfg.return_path_type & RPATH_MASK_CABLE) == RPATH_MASK_CABLE) ||
			((cfg.return_path_type & RPATH_MASK_RS232) == RPATH_MASK_RS232) ||
			((cfg.return_path_type & RPATH_MASK_EXT_PSTN) == RPATH_MASK_EXT_PSTN) ||
			((cfg.return_path_type & RPATH_MASK_INT_PSTN) == RPATH_MASK_INT_PSTN) ||
			((cfg.return_path_type & RPATH_MASK_ETHERNET) == RPATH_MASK_ETHERNET)
            )
        {
        	EPGE_DBG(("GetReturnPathAvailability() :return_path_type %d \n", cfg.return_path_type));
			*IsAvailable = TRUE;
        	status = OK;
        }
    }
    #endif /* RETURN_PATH_SUPPORTED */

    EPGE_DBG(("GetReturnPathAvailability status=%d",status));
    EPGE_EXIT_DBG(("GetReturnPathAvailability"));
    return status;
}


static STATUS
    iADKConfigurePSTNModem(_in_ ULONG event, _in_ void* payload)
{
    STATUS                  status      =   ERROR;
#ifdef RETURN_PATH_SUPPORTED
    RETURN_PATH_CFG_STRUCT cfg = {0};
    IP_NETWK_IFACE ret_path_cfg = {0};

    CLIENT_GetReturnpathDetails(&cfg);
    if ((cfg.return_path_type & RPATH_MASK_INT_PSTN) != 0)
    {
        memset(&ret_path_cfg, 0, sizeof(IP_NETWK_IFACE));
        ret_path_cfg.ifType = IP_IF_INT_PSTN;
        APIStrnCpy(ret_path_cfg.un_cfg.i_pstn.ppp.user_name, cfg.ppp.user_name, PAP_USER_NAME_MAXSIZE);         /* logon user name */
        APIStrnCpy(ret_path_cfg.un_cfg.i_pstn.ppp.user_password, cfg.ppp.user_password, PAP_USER_PASSWORD_MAXSIZE);/* logon password */
        APIStrnCpy(ret_path_cfg.un_cfg.i_pstn.remote_dial_num, cfg.remote_dial_num, PSTN_MODEM_DIAL_STRING_MAXSIZE);/* dialing number */
        ret_path_cfg.un_cfg.i_pstn.retries= cfg.retries;              /* number of retries when modem fails to connect */
        ret_path_cfg.un_cfg.i_pstn.retry_delay = cfg.retry_delay;          /* delay between redial attempts (secs) */
        Browser_StoreReturnPathConfig( &ret_path_cfg );
        APIOfsConfigReturnPath(&ret_path_cfg);
        APIOfsConfigReturnPathEx(&ret_path_cfg, OFSFunction_Callback );
    }

    if ((cfg.return_path_type & RPATH_MASK_EXT_PSTN) != 0)
    {
        memset(&ret_path_cfg, 0, sizeof(IP_NETWK_IFACE));
        ret_path_cfg.ifType = IP_IF_EXT_PSTN;
        APIStrnCpy(ret_path_cfg.un_cfg.x_pstn.ppp.user_name, cfg.ppp.user_name, PAP_USER_NAME_MAXSIZE);        /* logon user name */
        APIStrnCpy(ret_path_cfg.un_cfg.x_pstn.ppp.user_password, cfg.ppp.user_password, PAP_USER_PASSWORD_MAXSIZE);/* logon password */
        APIStrnCpy(ret_path_cfg.un_cfg.x_pstn.remote_dial_num, cfg.remote_dial_num, PSTN_MODEM_DIAL_STRING_MAXSIZE);/* dialing number */
        ret_path_cfg.un_cfg.x_pstn.baudrate = cfg.baudrate;     /* 9600 baud */
        ret_path_cfg.un_cfg.x_pstn.inactivity_timeout = cfg.inactivity_timeout; /* modem link inactivity timeout (secs) */
        ret_path_cfg.un_cfg.x_pstn.retries = cfg.retries;                 /* number of retries when modem fails to connect */
        ret_path_cfg.un_cfg.x_pstn.retry_delay = cfg.retry_delay;          /* delay between redial attempts (secs) */
        Browser_StoreReturnPathConfig( &ret_path_cfg );
        APIOfsConfigReturnPath(&ret_path_cfg);
        APIOfsConfigReturnPathEx(&ret_path_cfg, OFSFunction_Callback );
    }
    ConfigureProxyServer();
    status = OK;
#endif
    return status;
}


#ifdef FEATURE_ENHANCED_KEY_HANDLING
/* Enhanced Key Handling */
static STATUS
    iADKSetKeyEventMode(_in_ ULONG event, _in_ void* payload)
{
    STATUS          status  = ERROR;

    EPGE_ENTRY_DBG(("iADKSetKeyEventMode"));
    if(payload != NULL)
    {
        status  = SYSTEM_SetKeyEventMode(*(KEY_EVENT_MODE*)payload);
    }
    else
    {
        EPGE_ERROR_DBG(("payload is NULL"));
    }
    EPGE_DBG(("iADKSetKeyEventMode status=%d",status));
    EPGE_EXIT_DBG(("iADKSetKeyEventMode"));
    return status;
}
#endif /* FEATURE_ENHANCED_KEY_HANDLING */

/*****************************************************************************
*
* Function Name : iADKGetAppFDR
* Description   : Get the application FDR from filelist.c
*
* Arguments     : IN: event   - Event
* Arguments     : IN: payload - Payload of the event
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS
    iADKGetAppFDR(_in_ ULONG event, _in_ void* payload)
{
    STATUS  status  = ERROR;
    UBYTE** fdr     = (UBYTE**)payload;
    EPGE_ENTRY_DBG(("iADKGetAppFDR"));
    if(payload != NULL)
    {
        *fdr    = GetAppFDR();
        status  = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("payload is NULL"));
    }
    EPGE_DBG(("iADKGetAppFDR status=%d",status));
    EPGE_EXIT_DBG((iADKGetAppFDR));
    return status;
}

 #ifdef FEATURE_MCHAI_DEBUGGER
 /*****************************************************************************
*
* Function Name : iADKGetAppRHE
* Description   : Get the application rhe from filelist.c
*
* Arguments     : IN: event   - Event
* Arguments     : IN: payload - Payload of the event
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS
    iADKGetAppRHE(_in_ ULONG event, _in_ void* payload)
{
    STATUS  status  = ERROR;
    UBYTE** rhe     = (UBYTE**)payload;
    EPGE_ENTRY_DBG(("iADKGetAppRHE"));
    if(payload != NULL)
    {
        *rhe   = GetAppRHE();
        status  = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("payload is NULL"));
    }
    EPGE_DBG(("iADKGetAppRHE status=%d",status));
    EPGE_EXIT_DBG(("iADKGetAppRHE"));
    return status;
}
#endif
/*****************************************************************************
*
* Function Name : iADKIsImageRunningFromRAM
* Description   : Determine whether the software is running from RAM or not.
*
* Arguments     : IN: event   - Event
* Arguments     : IN: payload - Payload of the event
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS
    iADKIsImageRunningFromRAM(_in_ ULONG event, _in_ void* payload)
{
    STATUS   status     = ERROR;
    BOOLEAN* from_ram   = (BOOLEAN*)payload;

    EPGE_ENTRY_DBG(("iADKIsImageRunningFromRAM"));
    if(payload != NULL)
    {
        *from_ram   = CLIENT_ImageRunningFromRAM();
        status      = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("payload is NULL"));
    }
    EPGE_DBG(("iADKIsImageRunningFromRAM status=%d",status));
    EPGE_EXIT_DBG(("iADKIsImageRunningFromRAM"));
    return status;
}

#ifdef FEATURE_RCU_LOW_BATTERY

/*****************************************************************************
*
* Function Name : iADKRCULowBatteryKeyHandler
* Description   : handles the low battery key event .
*
* Arguments     : IN: event   - Event
* Arguments     : IN: payload - Payload of the event
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS
    iADKRCULowBatteryKeyHandler( _in_ ULONG event, _out_ void * payload)
{
    STATUS ret_status = ERROR;

    EPGE_ENTRY_DBG(("iADKRCULowBatteryKeyHandler"));
    ret_status = ENGAPISystemDebounceLowBatteryKey(payload);
    EPGE_DBG(("iADKRCULowBatteryKeyHandler status=%d",ret_status));
    EPGE_EXIT_DBG(("iADKRCULowBatteryKeyHandler"));
    return ret_status;
}

/*****************************************************************************
*
* Function Name : iADKGetRCUBatteryStatus
* Description   : Retrives the current battery status.
*
* Arguments     : IN: event   - Event
* Arguments     : IN: payload - Payload of the event
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS
    iADKGetRCUBatteryStatus( _in_ ULONG event, _out_ void *payload)
{
    STATUS ret_status = ERROR;

    EPGE_ENTRY_DBG(("iADKGetRCUBatteryStatus"));
    ret_status = ENGAPISystemGetLowBatteryStatus(payload);
    EPGE_DBG(("iADKGetRCUBatteryStatus status=%d",ret_status));
    EPGE_EXIT_DBG(("iADKGetRCUBatteryStatus"));
    return ret_status;
}
#endif /* FEATURE_RCU_LOW_BATTERY */

/*****************************************************************************
*
* Function Name : iADKEnableBookingReminder
* Description   : Enable/Disable the booking reminder.
*              IApp can register/Deregister the handler for handling reminder notifications
*
* Arguments     : IN: event   - Event
* Arguments     : IN: payload - Payload of the event
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS
    iADKEnableBookingReminder( _in_ ULONG event, _out_ void * payload)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("iADKEnableBookingReminder"));
    if(payload != NULL)
    {
        status = ENGAPIAppStateEnableITVReminderNotification(*(BOOLEAN*)payload);
    }
    else
    {
        EPGE_ERROR_DBG(("payload is NULL"));
    }
    EPGE_DBG(("iADKEnableBookingReminder status=%d",status));
    EPGE_EXIT_DBG(("iADKEnableBookingReminder"));
    return status;
}

/*****************************************************************************
*
* Function Name : GetAppFDR
* Description   : Get the Application FDR data from filelist.c (filesys)
*
*
* Parameters    : void
* Changes       :
* Returns       : UBYT* pointer to FDR Array
*
*****************************************************************************/
static
    UBYTE* GetAppFDR(void)
{
    FAT*    file_system = (FAT*) filesys;
    USHORT  len                     = 0;
    UBYTE*  fdr         = NULL;
    UBYTE   app_fdr[MAX_URL_LENGTH] = {0};

    EPGE_ENTRY_DBG(("GetAppFDR"));
    APPSTATE_GetAppFDRName(app_fdr);

    len = strlen((const char *)app_fdr);

        /* Loop until to file system EOF */
    while((file_system != NULL) && (file_system->filename != NULL))
    {
        if(strncmp((char*)&(file_system->filename[0]), (const char*)app_fdr, len) == 0)
        {
            EPGE_DBG(("GetAppFDR filename = %s",(char*)&(file_system->filename[0])));
            fdr = (UBYTE*)(file_system->file_start);
            break;
        }
        file_system++;
    }
    EPGE_EXIT_DBG(("GetAppFDR"));
    return fdr;
}

 #ifdef FEATURE_MCHAI_DEBUGGER

 /*****************************************************************************
*
* Function Name : GetAppRHE
* Description   : Get the Application Reheat data from filelist.c (filesys)
*
*
* Parameters    : void
* Changes       :
* Returns       : UBYT* pointer to FDR Array
*
*****************************************************************************/

static
    UBYTE* GetAppRHE(void)
{
    FAT*    file_system = (FAT*) filesys;
    USHORT  len                     = 0;
    UBYTE*  rhe         = NULL;
    UBYTE   app_fdr[MAX_URL_LENGTH] = {0};
    UBYTE   app_rhe[MAX_URL_LENGTH] = {0};
	UBYTE length;
	UBYTE* pString;

    EPGE_ENTRY_DBG(("GetAppRHE"));

    APPSTATE_GetAppFDRName(app_fdr);

	pString = strrchr(app_fdr, '.');
	length = pString-app_fdr;

	strncpy(app_rhe,app_fdr,  length+1);
	strcat(app_rhe, "rhe");

    len = strlen((const char *)app_rhe);

        /* Loop until to file system EOF */
    while((file_system != NULL) && (file_system->filename != NULL))
    {
        if(strncmp((char*)&(file_system->filename[0]), (const char*)app_rhe, len) == 0)
        {
            EPGE_DBG(("GetAppRHE filename = %s",(char*)&(file_system->filename[0])));
            rhe = (UBYTE*)(file_system->file_start);
            break;
        }
        file_system++;
    }
    EPGE_EXIT_DBG(("GetAppRHE"));
    return rhe;
}
 #endif
/*****************************************************************************
*
* Function Name : iADKGetCASystemID
* Description   : Get the CA System ID for the inserted smart card
*
*
* Parameters    : void
* Changes       :
* Returns       : UBYTE
*
*****************************************************************************/
static STATUS iADKGetCASystemID(ULONG opId, void *data)
{
    STATUS  status        = ERROR;

    EPGE_ENTRY_DBG(("iADKGetCASystemID"));
    if (data != NULL)
    {
        status = ENGAPIVideoguardGetCASystemId((USHORT*)data);
    }
    else
    {
        EPGE_ERROR_DBG(("data is NULL"));
    }
    EPGE_DBG(("iADKGetCASystemID status=%d ca-system_id=0x%x",status,*(USHORT*)data));
    EPGE_EXIT_DBG(("iADKGetCASystemID"));
    return status;
}

/*****************************************************************************
*
* Function Name : iADKGetAppFdrName
* Description   : Get client specific Application FDR name.
*
*
* Parameters    :
* Changes       :
* Returns       : STATUS
*
*****************************************************************************/
static STATUS iADKGetAppFdrName(ULONG opId, void *data)
{
        STATUS      status        = ERROR;

     UBYTE* fdr = (UBYTE*)data;

    EPGE_ENTRY_DBG(("iADKGetAppFdrName"));
    if(fdr != NULL)
    {
         APPSTATE_GetAppFDRName(fdr);
         status = OK;
         EPGE_DBG(("iADKGetAppFdrName AppFdrName = %s",fdr));
    }
    else
    {
        EPGE_ERROR_DBG(("fdr is NULL"));
    }
    EPGE_DBG(("iADKGetAppFdrName status=%d",status));
    EPGE_EXIT_DBG(("iADKGetAppFdrName"));
    return status;
}

#ifdef FEATURE_METADATA_IMAGE_CACHING
/*****************************************************************************
*
* Function Name : iADKMDMDestroyImageContentRequest
* Description   : Function to destroy image content request.
*
*
* Parameters    : IN data -handle to destroy the request.
* Changes       :
* Returns       : STATUS
*
*****************************************************************************/
static STATUS iADKMDMDestroyImageContentRequest(ULONG opId, void *data)
{
    STATUS      status        = ERROR;
    APPMGR_CB_IMAGE_CONTENT_REQUEST_DATA *payload = (APPMGR_CB_IMAGE_CONTENT_REQUEST_DATA*)data;

    EPGE_ENTRY_DBG(("iADKMDMDestroyImageContentRequest"));
    if (payload != NULL)
    {
        status = IMAGECACHING_DestroyImageContentRequestData(
            (API_MDM_HANDLE) payload->request_handle, payload->data_handle);
    }
    else
    {
        EPGE_ERROR_DBG(("iADKMDMDestroyImageContentRequest::input data is null"));
    }
    EPGE_DBG(("iADKMDMDestroyImageContentRequest status=%d",status));
    EPGE_EXIT_DBG(("iADKMDMDestroyImageContentRequest"));
    return status;
}
#endif /* FEATURE_METADATA_IMAGE_CACHING */

#ifdef FEATURE_OVERLAY_APP
/*******************************************************************************
* Function Name : iADKLaunchOverlayApplication
* Description   : Function to launch the overlay application.
*
* Parameters    : IN: data - launch application url.
*
* Modifies      :
* Returns       : status - OK in case of success
*                          ERROR, otherwise.
********************************************************************************/
static STATUS iADKLaunchOverlayApplication(ULONG OpId, void *payload)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("iADKLaunchOverlayApplication"));

    EPGE_DBG((" iADKLaunchOverlayApplication ::  Calling OVERLAYAPP_LaunchOverlayApplication "));

    status = OVERLAYAPP_LaunchOverlayApplication((APPMGR_CB_OVERLAY_PROPERTIES*)payload);

    EPGE_EXIT_DBG(("iADKLaunchOverlayApplication"));
    return OK;
}

/*******************************************************************************
* Function Name : iADKNotifyAppNotifyMessage
* Description   : Function to notify message to application.
*
* Parameters    : IN: data - message data.
*
* Modifies      :
* Returns       : status - OK in case of success
*                          ERROR, otherwise.
********************************************************************************/
static STATUS iADKNotifyAppNotifyMessage(ULONG OpId, void *payload)
{
    EPGE_ENTRY_DBG(("iADKNotifyAppNotifyMessage"));

    EPGE_DBG((" iADKNotifyAppNotifyMessage :: ENGAPISystemSendSelfEvent AP_EV_ITV_APP_NOTIFY_MESSAGE "));

    ENGAPISystemSendSelfEvent(AP_EV_ITV_APP_NOTIFY_MESSAGE, payload,sizeof(APPMGR_APP_NOTIFY_MESSAGE));

    EPGE_EXIT_DBG(("iADKNotifyAppNotifyMessage"));
    return OK;
}

#endif /* FEATURE_OVERLAY_APP */

/*******************************************************************************
* Function Name : iADKGetScreenSaverSettingsFromNVRAM
* Description   : Function to fetch Screen Saver Settings from NVRAM.
*
* Parameters    : OUT: data - Screen Saver Settings fetched from NVRAM.
*
* Modifies      :
* Returns       : status - OK in case of success
*                          ERROR, otherwise.
********************************************************************************/
static STATUS iADKGetScreenSaverSettingsFromNVRAM(ULONG OpId, _out_ void* data)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("iADKGetScreenSaverSettingsFromNVRAM"));

    if(data != NULL)
    {
        status = ENGAPIStorageGetScreenSaverSettings((APPMGR_SCREENSAVER_SETTINGS*)data);
        EPGE_DBG(("iADKGetScreenSaverSettingsFromNVRAM: ENGAPIStorageGetScreenSaverSettings() "
            "returned status [%d]", status));
    }

    EPGE_EXIT_DBG(("iADKGetScreenSaverSettingsFromNVRAM"));
    return status;
}

/*******************************************************************************
* Function Name : iADKLEDDisplayShowString
* Description   : Function to display given string on LED display
*
* Parameters    : IN: data - String to display
*
* Modifies      :
* Returns       : status - OK in case of success
*                          ERROR, otherwise.
********************************************************************************/
static STATUS iADKLEDDisplayShowString(ULONG OpId, _in_ void* data)
{
    ENGAPILedDisplayControllerAlphaNumericString((UBYTE*)data);
    return OK;
}

/*******************************************************************************
* Function Name : iADKLEDDisplayClear
* Description   : Function to clear the LED display
*
* Parameters    : IN: data - null
*
* Modifies      :
* Returns       : status - OK in case of success
*                          ERROR, otherwise.
********************************************************************************/
static STATUS iADKLEDDisplayClear(ULONG OpId, _in_ void* data)
{
    ENGAPILedDisplayControllerDisplayBlank();
    return OK;
}

/*******************************************************************************
* Function Name : iADKLEDDisplayShowString
* Description   : Function to initialise LED display
*
* Parameters    : IN: data - Alignment , TRUE - Right to left, FALSE -Left to right
*
* Modifies      :
* Returns       : status - OK in case of success
*                          ERROR, otherwise.
********************************************************************************/
static STATUS iADKLEDDisplayInit(ULONG OpId, _in_ void* data)
{
    if(*((int*)data))   ENGAPILedDisplayControllerInit(TRUE);
    else                ENGAPILedDisplayControllerInit(FALSE);

    return OK;
}
/*****************************************************************************
*
* Function Name : iADKIsOverlayAppUseOffScreenCanvas
* Description   : Determine whether to use offscreen area for overlayapp or not.
*
* Arguments     : IN: event   - Event
* Arguments     : OUT: payload - offscreencanvas required or not
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS
    iADKIsOverlayAppUseOffScreenCanvas(_in_ ULONG event, _out_ void* payload)
{
    STATUS   status     = ERROR;
    BOOLEAN* is_off_screen_canvas_required  = (BOOLEAN*)payload;

    EPGE_ENTRY_DBG(("iADKIsOverlayAppUseOffScreenCanvas"));
    if(payload != NULL)
    {
        *is_off_screen_canvas_required  = CLIENT_IsOverlayAppUseOffScreenCanvas();
        status      = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("payload is NULL"));
    }
    EPGE_DBG(("iADKIsOverlayAppUseOffScreenCanvas status=%d",status));
    EPGE_EXIT_DBG(("iADKIsOverlayAppUseOffScreenCanvas"));

    return status;
}

static STATUS iADKControlVideoPlane(ULONG OpId, void *payload)
{
    STATUS status = OK;
    APPMGR_VIDEO_PLANE_CONTROL_DATA * data = (APPMGR_VIDEO_PLANE_CONTROL_DATA *)payload;

    EPGE_ENTRY_DBG(("iADKControlVideoPlane"));

    if(payload != NULL)
    {
        switch(data->control_type)
        {
            case APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_PLANE:
                status = ENGAPISystemEnableVideoPlane(data->control_param.enable_plane_info);
            break;

            case APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_INPUT_WINDOW:
                status = ENGAPISystemSetInputVideoWindow(data->control_param.input_window_info.x,
                                                     data->control_param.input_window_info.y,
                                                     data->control_param.input_window_info.width,
                                                     data->control_param.input_window_info.height
                                                    );
            break;

            case APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_OUTPUT_WINDOW:
                status = ENGAPISystemSetOutputVideoWindow(data->control_param.output_window_info.x,
                                                     data->control_param.output_window_info.y,
                                                     data->control_param.output_window_info.width,
                                                     data->control_param.output_window_info.height
                                                    );
            break;

            case APPMGR_VIDEO_PLANE_CONTROL_TYPE_MOVE_OUTPUT_WINDOW:
                status = ENGAPISystemMoveOutputVideoWindow(data->control_param.move_output_window_info.out_win.x,
                                                     data->control_param.move_output_window_info.out_win.y,
                                                     data->control_param.move_output_window_info.out_win.width,
                                                     data->control_param.move_output_window_info.out_win.height,
                                                     data->control_param.move_output_window_info.steps
                                                    );
            break;

            case APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW:
                status = ENGAPISystemEnableIOVideoWindows(data->control_param.enable_IO_window_info.input_win_enable,
                                                    data->control_param.enable_IO_window_info.output_win_enable
                                                    );
            break;

            case APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_ENABLE_STATUS:
                status = ENGAPISystemGetVideoPlaneEnableStatus(&(data->control_param.enable_plane_info));
            break;

            case APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS:
                ENGAPISystemGetIOVideoWindowsEnableStatus(&(data->control_param.enable_IO_window_info.input_win_enable),
                                                    &(data->control_param.enable_IO_window_info.output_win_enable));
                status = OK;
            break;

            default:
                status = ERROR;
                    EPGE_ERROR_DBG(("payload is NULL"));
            break;

        }
    }
    else
    {
        EPGE_ERROR_DBG(("payload is NULL"));
        status = ERROR;
    }

    EPGE_EXIT_DBG(("iADKControlVideoPlane: Return status = %u",status));
    return status;
}


/*****************************************************************************
*
* Function Name : iADKRegisterAlarmClient
* Description   : Function to Register & Unregister the Alarm client.
*
* Arguments     : IN: event   - Event
* Arguments     : IN: payload - Payload of the event
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS iADKRegisterAlarmClient(_in_ ULONG event, _in_ void* payload)
{
    STATUS   status     = ERROR;
    APPMGR_ALARM_CLIENT* alarm_client   = (APPMGR_ALARM_CLIENT*)payload;

    EPGE_ENTRY_DBG(("iADKRegisterAlarmClient"));
    if (alarm_client != NULL)
    {
        if (alarm_client->handler != NULL)
        {
            status = APPBASE_RegisterAlarmClient(alarm_client->client_id,alarm_client->handler,alarm_client->client_handle);
        }
        else
        {
            /* Pass the cleint Handle value from alarm_client->client_handle */
            status = APPBASE_UnRegisterAlarmClient(*(alarm_client->client_handle));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("payload is NULL"));
    }
    EPGE_DBG(("iADKRegisterAlarmClient status=%d",status));
    EPGE_EXIT_DBG(("iADKRegisterAlarmClient"));

    return status;
}

/*****************************************************************************
*
* Function Name : iADKSetAlarmCall
* Description   : Set the alarm call.
*
* Arguments     : IN: event   - Event
* Arguments     : IN: payload - Payload of the event
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS iADKSetAlarmCall(_in_ ULONG event, _in_ void* payload)
{
    STATUS   status     = ERROR;
    APPMGR_ALARM_CLIENT* alarm_client   = (APPMGR_ALARM_CLIENT*)payload;

    EPGE_ENTRY_DBG(("iADKSetAlarmCall"));
    if(alarm_client != NULL)
    {
        /* Pass the cleint Handle value from alarm_client->client_handle */
        status = APPBASE_SetAlarmCall(*(alarm_client->client_handle),alarm_client->duration);
    }
    else
    {
        EPGE_ERROR_DBG(("payload is NULL"));
    }
    EPGE_EXIT_DBG(("iADKSetAlarmCall"));

    return status;
}

/*****************************************************************************
*
* Function Name : iADKPlayBackSetSpeed
* Description   : Set the speed of the playback of a recorded event.
*
* Arguments     : IN: event   - Event
* Arguments     : IN: param   - Speed to be set
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS iADKPlayBackSetSpeed (_in_ ULONG event, _in_ void* param)
{
    XSTATUS xstatus                 = XSTATUS_ERROR;
    STATUS status                   = ERROR;
    XCONNECTION xconnection         = XCONNECTION_INVALID;
    STREAM_TYPE stream_type         = STREAM_TYPE_NONE;
    PLAY_ERR_STATE play_err_state   = PLAY_ERR_STATE_NONE;
    LONG speed                      = 0;

    EPGE_ENTRY_DBG(("iADKPlayBackSetSpeed"));
    speed = *(LONG*)param;

        xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);

    if ((xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_PLAYBACK))
    {
        xstatus = ENGAPIStreamStateSetSpeed(xconnection, speed, &play_err_state);
        if (xstatus == XSTATUS_OK)
        {
            status = OK;
        }
        else if (play_err_state != PLAY_ERR_STATE_NONE)
        {
            status = ERROR;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("iADKPlayBackSetSpeed status=%d,stream_type=%d", status, stream_type));
    }
    EPGE_DBG(("iADKPlayBackSetSpeed status=%d",status));
    EPGE_EXIT_DBG(("iADKPlayBackSetSpeed"));
    return status;
}

/*****************************************************************************
*
* Function Name : iADKPlayBackGetSpeed
* Description   : Gets the speed of the currently playing recorded content.
*
* Arguments     : IN: event - Event
* Arguments     : OUT: payload - payload of the event which is used to get
*                      the speed
* Modifies      :
* Returns       : status- Returns OK if success
*
*****************************************************************************/

static STATUS iADKPlayBackGetSpeed(_in_ ULONG event, _out_ void* payload)
{
    LONG *speed                 = 0;
    STATUS status               = ERROR;
    XSTATUS xstatus             = XSTATUS_ERROR;
    XCONNECTION xconnection     = XCONNECTION_INVALID;
    STREAM_TYPE stream_type     = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("iADKTrickModeSupportedSpeeds"));

    if (payload != NULL)
    {
        speed = (LONG*)payload;
        xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
        EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo[%d]",xstatus));
        if ((xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_PLAYBACK))
        {
            xstatus = ENGAPIStreamStateGetSpeed(xconnection, speed);
            EPGE_DBG(("ENGAPIStreamStateGetSpeed status[%d],xconnection[%d],speed[%d]",xstatus,xconnection,*speed));
            if (xstatus == XSTATUS_OK)
            {
                status = OK;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("iADKTrickModeSupportedSpeeds payload[%d]",payload));
    }
    EPGE_DBG(("iADKTrickModeSupportedSpeeds status[%d]",status));
    EPGE_EXIT_DBG(("iADKTrickModeSupportedSpeeds"));
    return status;
}

/*****************************************************************************
*
* Function Name : iADKPlayBackGetPosition
* Description   : Gets the Position of the currently playing recorded content.
*
* Arguments     : IN: event - Event
* Arguments     : OUT: payload - payload of the event which is used to get
*                      the Position
* Modifies      :
* Returns       : status- Returns OK if success
*
*****************************************************************************/

static STATUS iADKPlayBackGetPosition(_in_ ULONG event, _out_ void* payload)
{
    STATUS status               = ERROR;
    LONG *position              = 0;
    XSTATUS xstatus             = XSTATUS_ERROR;
    STREAM_TYPE stream_type     = STREAM_TYPE_NONE;
    XCONNECTION xconnection     = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("iADKPlayBackGetPosition"));
    position = (LONG*)payload;

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);

    EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo[%d]",xstatus));
    if ((xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_PLAYBACK))
    {
        xstatus = ENGAPIStreamStateGetPlayPosition(xconnection, position);
        EPGE_DBG(("ENGAPIStreamStateGetPlayPosition status[%d],xconnection[%d],speed[%d]",xstatus,xconnection,*position));
        if (xstatus == XSTATUS_OK)
        {
            status = OK;
        }
    }
    EPGE_DBG(("iADKPlayBackGetPosition status=%d,Position=%d",status,*position));
    EPGE_EXIT_DBG(("iADKPlayBackGetPosition"));
    return status;
}

/*****************************************************************************
*
* Function Name : iADKPlayBackGetDuration
* Description   : Gets the Duration of the currently playing recorded content.
*
* Arguments     : IN: event - Event
* Arguments     : OUT: payload - payload of the event which is used to get
*                      the Position
* Modifies      :
* Returns       : status- Returns OK if success
*
*****************************************************************************/

static STATUS iADKPlayBackGetDuration(_in_ ULONG event, _out_ void* payload)
{
    STATUS status               = ERROR;
    LONG *duration              = 0;
    XSTATUS xstatus             = XSTATUS_ERROR;
    STREAM_TYPE stream_type     = STREAM_TYPE_NONE;
    XCONNECTION xconnection     = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("iADKPlayBackGetDuration"));

    duration = (LONG*)payload;
    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);

    if ((xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_PLAYBACK))
    {
        xstatus = ENGAPIStreamGetRealDuration(xconnection, duration);
        if (xstatus == XSTATUS_OK)
        {
            status = OK;
        }
    }
    EPGE_DBG(("iADKPlayBackGetDuration status=%d,duration=%d",status,*duration));
    EPGE_EXIT_DBG(("iADKPlayBackGetDuration"));
    return status;
}

/*****************************************************************************
*
* Function Name : iADKTrickModeSupportedSpeeds
* Description   : Gets the list supported speed
*
* Arguments     : IN : event - Event
* Arguments     : OUT: payload - payload of the event which is used to get the list
*                      of speed from client configuration based on HDorSD
* Modifies      :
* Returns       : status- Returns OK if success
*
*****************************************************************************/

static STATUS iADKTrickModeSupportedSpeeds(_in_ ULONG event, _out_ void* payload)
{
    STATUS status                               = ERROR;
    XSTATUS xstatus                             = XSTATUS_ERROR;
    LOCATOR locator                             = {0};
    APPMGR_SUPPORTED_SPEEDS* supported_speeds   = NULL;
    ULONG event_content_type                    = XSTREAM_DEFINITION_TYPE_VIDEO_SD;

    EPGE_ENTRY_DBG(("iADKTrickModeSupportedSpeeds"));

    if (payload != NULL )
    {
        supported_speeds = (APPMGR_SUPPORTED_SPEEDS*)payload;
        xstatus = ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
        EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderLocator xstatus=[%d]",xstatus));
        if (xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetXTVEventResolutionType(&locator, &event_content_type);
            EPGE_DBG(("ENGAPIXtvEimGetXTVEventResolutionType xstatus=[%d]",xstatus));
        }
        status = CLIENT_GetSupportedTrickmodeSpeed(event_content_type,
                        &supported_speeds->no_elements,
                        &supported_speeds->supported_speeds);
    }
    EPGE_DBG(("iADKTrickModeSupportedSpeeds status=[%d]",status));
    EPGE_EXIT_DBG(("iADKTrickModeSupportedSpeeds"));
    return status;
}

/*****************************************************************************
*
* Function Name : iADKPlayBackSetPosition
* Description   : Set the position of the playback of a recorded event.
*
* Arguments     : IN: event   - Event
* Arguments     : IN: param   - Position and offset
* Modifies      :
* Returns       : status
*
*****************************************************************************/
static STATUS iADKPlayBackSetPosition (_in_ ULONG event, _in_ void* param)
{
    STATUS status                                       = ERROR;
    XSTATUS xstatus                                     = XSTATUS_ERROR;
    XCONNECTION xconnection                             = XCONNECTION_INVALID;
    STREAM_TYPE stream_type                             = STREAM_TYPE_NONE;
    APPMGR_PLAYBACK_SET_POSITION *playback_position     = NULL;

    EPGE_ENTRY_DBG(("iADKPlayBackSetPosition "));
    playback_position = (APPMGR_PLAYBACK_SET_POSITION*)param;
    EPGE_DBG(("iADKPlayBackSetPosition position [%d],offset[%d]",playback_position->position,playback_position->offset));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);

    if ((xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_PLAYBACK))
    {
        xstatus = ENGAPIStreamStateSetPlayPosition(xconnection, playback_position->offset, playback_position->position);
        EPGE_DBG(("ENGAPIStreamStateSetPlayPosition xstatus [%d]",xstatus));
        if (xstatus == XSTATUS_OK)
        {
            status = OK;
        }
    }
    EPGE_ENTRY_DBG(("iADKPlayBackSetPosition "));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : iADKPlayBackStop
 *  Description   : STOP the Play back.
 * Arguments     : IN: event   - Event
 * Arguments     : IN: param   - TRUE: Exit the application along with playback
 *                                      and hence update the ITV exit reason
 *                               FALSE: Dont exit the ITV and only stop the playback.
 *
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/
static STATUS iADKPlayBackStop(_in_ ULONG event, _in_ void* param)
{
    BOOLEAN is_exit = FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;

    is_exit = *(BOOLEAN *)param;
    EPGE_ENTRY_DBG(("iADKPlayBackStop"));

    xstatus = ENGAPIStreamStateStopDecoder();
    EPGE_DBG(("iADKPlayBackStop: ENGAPIStreamStateStopDecoder xstatus = %d",xstatus));
    if (is_exit == TRUE)
    {
        ENGAPIAppStateSetLastITVExitEvent(AP_EV_ITV_STOP_PLAYBACK);
    }
    if (XSTATUS_OK == xstatus)
    {
        status = OK;
    }
    else
    {
        status = ERROR;
    }
    EPGE_EXIT_DBG(("iADKPlayBackStop"));
    return status;
}

static STATUS iADKSetSubtitleDisplayState(_in_ ULONG OpId, _in_ void *payload)
{
    BOOLEAN subtitle_state = FALSE;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("iADKSetSubtitleDisplayState"));
    subtitle_state = (*(BOOLEAN*)payload);

    status = ENGAPISystemSetSubtitleDisplayState(subtitle_state);

    EPGE_EXIT_DBG(("iADKSetSubtitleDisplayState"));
    return status;
}

static STATUS iADKResetMuteStatusOnAppExit(_in_ ULONG OpId, _in_ void *data)
{
    STATUS status = ERROR;
    APPMGR_RESET_MUTE_STATUS *reset_mute = (APPMGR_RESET_MUTE_STATUS*)data;

    if (reset_mute != NULL)
    {
         status= ENGAPISystemSetMuteState(reset_mute->bMute_value, reset_mute->reset_on_exit_value);

    }

    EPGE_DBG(("iADKResetMuteStatusOnAppExit: Exit status = %d",status));
    return status;
}


/*******************************************************************************
 *
 *  Function Name : iADKITVOverlayExitHandler
 *  Description   : Handles the ITV overlay exit scenarios.
 *  Arguments     : IN: event   - Event
 *  Arguments     : IN: param   - NULL
 *
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/
static STATUS iADKITVOverlayExitHandler(_in_ ULONG event, _in_ void* param)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("iADKITVOverlayExitHandler"));
    status = ITVEVENT_OnApplicationExit();

    EPGE_EXIT_DBG(("iADKITVOverlayExitHandler"));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : iADKEnableFrameTicks
 *  Description   : Enable/disable recieving video frame timecode events from core
 *  Arguments     : IN: event   - Event
 *  Arguments     : IN: param   - TRUE - enable recieving event
 *                                             FALSE - disable recieving event
 *
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/
static STATUS iADKEnableFrameTicks(_in_ ULONG event, _in_ void* param)
{
    STATUS status = ERROR;
    BOOLEAN enable = FALSE;

    EPGE_ENTRY_DBG(("iADKEnableFrameTicks"));
    enable = (*(BOOLEAN*)param);
    status = APIEnableTimeCodeEvent(enable);
    EPGE_EXIT_DBG(("iADKEnableFrameTicks"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : iADKFrameTickReceived
 *  Description   : retrieve the latest timecode value from core.
 *  Arguments     : IN: event   - Event
 *  Arguments     : IN/OUT: param   - timecode value from core
 *
 *  Returns       : STATUS: OK if successful, ERROR otherwise.
 *
 ******************************************************************************/
static STATUS iADKFrameTickReceived(_in_ ULONG event, _in_ void* param)
{
    STATUS status = ERROR;
    ULONG *timecode = NULL;
    EPGE_ENTRY_DBG(("iADKEnableFrameTicks"));
    timecode = (ULONG *)param;
    status =  APIGetTimeCode(timecode);
    EPGE_EXIT_DBG(("iADKEnableFrameTicks"));
    return status;
}

/*******************************************************************************************
* Function Name : iADKIsAdvancedEngineEnabled
* Description   : This method is invoked when app launch on advanced browser is requested. Based on
*                       project configuration, this method checks if advanced browser is enabled for user or not.
*
* Parameters    : None
* Returns       : TRUE -  if no configuration exists for the project or advanced browser is enabled for user.
*                      FALSE -if advanced browser is not enabled for user.

******************************************************************************************/
static STATUS iADKIsAdvancedEngineEnabled(_in_ ULONG event, _in_ void* param)
{
    STATUS status = OK;
    BOOLEAN engine_enabled = TRUE;
    SYSTEM_REGIONBIT_PARAM client_enabler_param = {0};

    BOOLEAN* out_param = (BOOLEAN*)param;

    EPGE_ENTRY_DBG(("iADKIsAdvancedEngineEnabled"));

    if(CLIENT_GetAdvancedBrowserEnablerParam(&client_enabler_param) == OK)
    {
        engine_enabled = VIDEOGUARD_IsCAPersonalBitSet (client_enabler_param.region_block_index,
                                                                                           client_enabler_param.region_bit_value);



       EPGE_DBG(("iADKIsAdvancedEngineEnabled - engine_enabled= %d", engine_enabled));
    }
    else
    {
        EPGE_DBG(("iADKIsAdvancedEngineEnabled -> no client config.  engine_enabled = %d ", engine_enabled));
    }

    *out_param = engine_enabled;

    EPGE_EXIT_DBG(("iADKIsAdvancedEngineEnabled"));

    return status;
}

#ifdef FEATURE_APPSTORE

/*****************************************************************************
*
* Function Name : iADKGetPAITProfileID
* Description   : Gets the pait profile ID from client configuration
* Arguments    : IN: event  - Event 'APPMGR_CB_GET_PAIT_PROFILE_ID'
*             	        : OUT : Client configured PAIT PROFILE ID
* Modifies      : 
* Returns       : status
*
*****************************************************************************/
static STATUS iADKGetPAITProfileID(ULONG OpId, _out_ void* data)
{
    STATUS status = ERROR;
    UBYTE *paitProfileID = (UBYTE*)data;
    EPGE_ENTRY_DBG(("iADKGetPAITProfileID"));
    status = CLIENT_GetPAITProfileID(paitProfileID);
    EPGE_DBG(("status %d, version %d",status,paitProfileID));
    EPGE_EXIT_DBG(("iADKGetPAITProfileID"));
    return status;
}


/*****************************************************************************
*
* Function Name : iADKExtractPAITVersionFromLinkageDes
* Description   : gets the pait xml version number from NIT linkage descriptor.
* Arguments	 : IN: event   - Event
* Modifies      : version in 'APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR_DATA'
* Returns       : status
*
*****************************************************************************/
static STATUS iADKExtractPAITVersionFromLinkageDes(_in_ ULONG event, _in_ void* param)
{
    UBYTE buffer[PAIT_PRIVATE_DATA_LENGTH] = {0};
    USHORT length = PAIT_PRIVATE_DATA_LENGTH;
    LOCATOR serv_locator = {0};
	USHORT i;
	STATUS	status = ERROR;
	APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR_DATA *linkageDescData = (APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR_DATA*)param;

    EPGE_ENTRY_DBG(("iADKExtractPAITVersionFromLinkageDes"));

    serv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;

    status = ENGAPIDvbSimGetLinkageService(TABLE_TYPE_NIT,linkageDescData->paitLinkageDesType,buffer,&length,&serv_locator);

	/*The private data contains pait app id followed by version. pait app id is F2 and version is 1 byte.*/
	if(status == OK)
	{
		for(i = 0; i < length; i++)
		{
			if(buffer[i] == linkageDescData->paitAppID && (++i < length))
			{
				linkageDescData->version = buffer[i];
				break;
			}
		}
	}

	EPGE_DBG(("status %d, version %d",status,linkageDescData->version));
	EPGE_EXIT_DBG(("iADKExtractPAITVersionFromLinkageDes"));
	return status;
}
#endif

