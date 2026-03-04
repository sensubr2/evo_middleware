/*****************************************************************************
 *  Copyright (c) 2001  : NDS Ltd
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  AppEngine RPC Server
 *  File Name           :  appengrpcserver.c
 *  Author              :  Rajendrak
 *  Originated          :
 *
 *  Description         :  Generic interface between the Client(EPG/ITV/BROWSER/NF)
 *                         and server.
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
 *
 ******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "xtv1_037.h"
#include "systemutil_common.h"
#include "system_common.h"
#include "systemconfig.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiipc.h"
#include "apiinit.h"
#include "apicontext.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"
#include "locator.h"
#include "process.h"

/* AppEngine Specific Header*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "streamstate.h"
#ifdef FEATURE_CHINESE_INPUT_METHOD
#include "ChinesePinyinTypes.h"
#include "ChinesePinyinTrie.h"
#include "ChinesePinyinAPI.h"
#endif /* FEATURE_CHINESE_INPUT_METHOD */
#include "epgads.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "appbaseserver.h"
#include "serverlistener.h"
#include "dvbeimserver.h"
#include "dvbsimserver.h"
#include "hidefserver.h"
#include "networksearchserver.h"
#include "storageserver.h"
#include "autostandbyserver.h"
#include "pmmserver.h"
#include "streamstateserver.h"
#include "systemserver.h"
#include "transportstreamserver.h"
#include "appvodserver.h"
#include "ipserver.h"
#include "frontpanelserver.h"
#include "streamserver.h"
#include "diagnosticsserver.h"
#include "xtveimserver.h"
#include "xtvrcmserver.h"
#include "videoguardserver.h"
#include "netflix_vgcdrmserver.h"
#include "pinmanserver.h"
#include "bmailserver.h"
#include "contextserver.h"
#include "onsimserver.h"
#include "ofsserver.h"
#ifdef FEATURE_CHINESE_INPUT_METHOD
#include "pinyinserver.h"
#endif /* FEATURE_CHINESE_INPUT_METHOD */

#include "playerserver.h"

#include "epgadsserver.h"
#include "mediaplayerserver.h"
#include "swdownloadserver.h"
#include "blockedserver.h"

#ifdef FEATURE_SECTION_FILTER_SUPPORT
#include "sectionfilterserver.h"
#endif

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
#include "urcm.h"
#include "appurcm.h"
#include "appurcmserver.h"
#endif

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
#include "wifiserver.h"
#endif
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#include "preintottappserver.h"
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

#ifdef DROID_DEBUG
#include "droidqtestserver.h"
#endif

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

typedef SYSTEM_STATUS (*APPENGRPC_ClientFunc) ( uint32_t msg_id, uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg );

typedef struct _IPC_APPENG_CONNECTED_CLIENT_LIST
{
    IPC_CONNECTED_CLIENT ipc_client_handle;
    uint32_t in_use;/* 0 - currently in use; 1 - slot is free */
}IPC_APPENG_CONNECTED_CLIENT_LIST;

typedef struct _APPENGRPC_CLIENT_RPC_TABLE_MAP
{
    APPENGRPC_ClientFunc cliFunc;
    EPGE_RPC_FUNC_ID _id;
}APPENGRPC_CLIENT_RPC_TABLE_MAP;
/******************* Static Variable declarations *****************/

static APPENGRPC_CLIENT_RPC_TABLE_MAP f_appeng_func_map [ ] = {
{SERVERLISTENER_RegisterCallback,EPGE_RPC_FUNC_ID_REG_CLBK},
{NULL,EPGE_RPC_FUNC_ID_NOTIFY_EVENT},
{ENGAPINetworkSearchStartSearch_Stub,EPGE_RPC_FUNC_ID_START_NW_SEARCH},
{ENGAPINetworkSearchStopSearch_Stub,EPGE_RPC_FUNC_ID_STOP_NW_SEARCH},
{ENGAPITransportStreamEnableSignalQualityExMonitoring_Stub,EPGE_RPC_FUNC_ID_ENABLE_SIG_QTY_EX_MONITORING},
{ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef_Stub,EPGE_RPC_FUNC_ID_GET_DELIVERY_DESC_SRV_REF},
{ENGAPITransportStreamGetFrontEndTypes_Stub,EPGE_RPC_FUNC_ID_GET_FRONT_END_TYPES},
{ENGAPIDvbEimGetDVBEitPFProgramEventInfo_Stub,EPGE_RPC_FUNC_ID_GET_PF_EVENT_INFO},
{ENGAPIDvbSimGetDefaultSiLanguagePref_Stub,EPGE_RPC_FUNC_ID_GET_DEFAULT_SI_LANG},
{ENGAPIDvbSimSetSiLanguagePref_Stub,EPGE_RPC_FUNC_ID_SET_DEFAULT_SI_LANG},
{ENGAPIDvbSimGetTimeOffset_Stub,EPGE_RPC_FUNC_ID_GET_TOT_OFFSET},
{ENGAPIStreamStateGetCurrentDecoderLocator_Stub,EPGE_RPC_FUNC_ID_GET_CURRENT_SERV_LOCATOR},
{ENGAPISystemSetMuteState_Stub,EPGE_RPC_FUNC_ID_SET_MUTE_STATE},
{ENGAPISystemGetMuteState_Stub,EPGE_RPC_FUNC_ID_GET_MUTE_STATE},
{ENGAPIStorageSetAudioVolume_Stub,EPGE_RPC_FUNC_ID_SET_AUDIO_VOLUME},
{ENGAPIStorageGetAudioVolume_Stub,EPGE_RPC_FUNC_ID_GET_AUDIO_VOLUME},
{ENGAPISystemGetSTBOpertingMode_Stub,EPGE_RPC_FUNC_ID_GET_STB_OPERATING_MODE},
{ENGAPISystemSetSTBOperatingMode_Stub,EPGE_RPC_FUNC_ID_SET_STB_OPERATING_MODE},
{ENGAPISystemResetSTB_Stub,EPGE_RPC_FUNC_ID_RESET_STB},
{ENGAPIStreamStateLiveTune_Stub,EPGE_RPC_FUNC_ID_STREAM_STATE_LIVE_TUNE},
{ENGAPIStreamStateStopDecoder_Stub,EPGE_RPC_FUNC_ID_STREAM_STATE_STOP_DECODER},
{ENGAPIHIDEFGetSupportedResolution_Stub,EPGE_RPC_FUNC_ID_GET_SUPPORTED_RESOLUTION},
{ENGAPIHIDEFSetActiveResolution_Stub,EPGE_RPC_FUNC_ID_SET_ACTIVE_RESOLUTION},
{ENGAPIHIDEFGetActiveResolution_Stub,EPGE_RPC_FUNC_ID_GET_ACTIVE_SUPPORTED_RESOLUTION},
{ENGAPIHIDEFGetPortStatus_Stub,EPGE_RPC_FUNC_ID_GET_PORT_STATUS},
{ENGAPIHIDEFGetNumAVPortVideoModes_Stub,EPGE_RPC_FUNC_ID_GET_NUM_AV_PORT_VIDEO_MODES},
{ENGAPIVideoguardGetCardStatus_Stub,EPGE_RPC_FUNC_ID_GET_CARD_STATUS},
{ENGAPIVideoguardGetCARegionBlockProperty_Stub,EPGE_RPC_FUNC_ID_GET_CA_REGION_BLOCK_PROPERTY},
{ENGAPIVideoguardReadCARegionBlockEx_Stub,EPGE_RPC_FUNC_ID_READ_CA_REGION_BLOCK},
{ENGAPIVideoguardGetCAStatus_Stub,EPGE_RPC_FUNC_ID_GET_CA_STATUS},
{ENGAPIDiagnosticsGetCADiagnostics_Stub,EPGE_RPC_FUNC_ID_GET_CA_DIAGNOSTICS},
{ENGAPIDiagnosticsGetCaStbId_Stub,EPGE_RPC_FUNC_ID_GET_CA_STB_ID},
{ENGAPIDiagnosticsGetHardwareDiagnostics_Stub,EPGE_RPC_FUNC_ID_GET_HARDWARE_DIAGNOSTICS},
{ENGAPIDiagnosticsGetOriginalReleaseNumber_Stub,EPGE_RPC_FUNC_ID_GET_ORIGINAL_RELEASE_NUMBER},
{ENGAPIStorageGetVideoGuardControl_Stub,EPGE_RPC_FUNC_ID_GET_TV_CONTROL_PARAMS},
{ENGAPIContextGetPrimaryContextID_Stub,EPGE_RPC_FUNC_ID_GET_PRIMARY_CONTEXT_ID},
{ENGAPISystemSetInputVideoWindow_Stub,EPGE_RPC_FUNC_ID_SET_INPUT_VIDEO_WINDOW},
{ENGAPISystemSetOutputVideoWindow_Stub,EPGE_RPC_FUNC_ID_SET_OUTPUT_VIDEO_WINDOW},
{ENGAPISystemEnableIOVideoWindows_Stub,EPGE_RPC_FUNC_ID_ENABLE_IO_VIDEO_WINDOWS},
{ENGAPISystemGetVideoWindowEnableStatus_Stub,EPGE_RPC_FUNC_ID_GET_VIDEO_WINDOW_ENABLE_STATUS},
{ENGAPISystemEnableVideoPlane_Stub,EPGE_RPC_FUNC_ID_ENABLE_VIDEO_PLANE},
{ENGAPISystemGetVideoPlaneEnableStatus_Stub,EPGE_RPC_FUNC_ID_GET_ENABLE_VIDEO_PLANE_STATUS},
{ENGAPISystemGetProxyServerSetting_Stub,EPGE_RPC_FUNC_ID_GET_PROXY_SERVER_SETTING},
{ENGAPITransportStreamGetCurrentTuningStatus_Stub,EPGE_RPC_FUNC_ID_GET_CURRENT_TUNING_STATUS},
{ENGAPIOnSimRegisterOtherNetworkNIT_Stub,EPGE_RPC_FUNC_ID_REG_OTHER_NW_NIT},
{ENGAPIOfsObjectOpenSync_Stub,EPGE_RPC_FUNC_ID_OFS_OBJECT_OPEN_SYNC},
{ENGAPIOfsObjectOpen_Stub,EPGE_RPC_FUNC_ID_OFS_OBJECT_OPEN},
{ENGAPIOfsObjectReadData_Stub,EPGE_RPC_FUNC_ID_OFS_OBJECT_READ_DATA},
{ENGAPIOfsObjectWriteData_Stub,EPGE_RPC_FUNC_ID_OFS_OBJECT_WRITE_DATA},
{ENGAPIOfsObjectSeek_Stub,EPGE_RPC_FUNC_ID_OFS_OBJECT_SEEK},
{ENGAPIOfsObjectClose_Stub,EPGE_RPC_FUNC_ID_OFS_OBJECT_CLOSE},
{ENGAPIOfsObjectRemove_Stub,EPGE_RPC_FUNC_ID_OFS_OBJECT_REMOVE},
{ENGAPIOfsGetObjectAttributes_Stub,EPGE_RPC_FUNC_ID_OFS_GET_OBJECT_ATTRIBUTES},
{ENGAPIOfsReadStartUrlTriggerPayload_Stub,EPGE_RPC_FUNC_ID_OFS_READ_START_URL_TRIGGER_PAYLOAD},
{ENGAPIOfsGetCommLinkState_Stub,EPGE_RPC_FUNC_ID_OFS_GET_COMM_LINK_STATE},
{ENGAPIDvbSimGetServiceName_Stub,EPGE_RPC_FUNC_ID_GET_SERVICE_NAME},
{ENGAPIDvbSimGetServiceInfo_Stub,EPGE_RPC_FUNC_ID_GET_SERVICE_INFO},
{ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub,EPGE_RPC_FUNC_ID_GET_SERVICE_GROUP_ID},
{ENGAPIStorageGetLocaleControl_Stub,EPGE_RPC_FUNC_ID_GET_LOCALE_CONTROL},
{ENGAPIStorageSetLocaleControl_Stub,EPGE_RPC_FUNC_ID_SET_LOCALE_CONTROL},

#if defined (FEATURE_AUTO_STANDBY) && defined (FEATURE_CMAF_2_0)
{ENGAPIAutoStandbySetAutoStandbyControl_Stub,EPGE_RPC_FUNC_ID_SET_AUTO_STANDBY_CONTROL},
{ENGAPIAutoStandbyGetAutoStandbyControl_Stub,EPGE_RPC_FUNC_ID_GET_AUTO_STANDBY_CONTROL},
#endif /* FEATURE_AUTO_STANDBY & FEATURE_CMAF_2_0 */

#ifdef FEATURE_AUTO_STANDBY_REBOOT
{ENGAPIPMMControlCEScheduleReboot_Stub,EPGE_RPC_FUNC_ID_PMM_CONTROL_CE_SCHEDULE_REBOOT},
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

#ifdef FEATURE_CHINESE_INPUT_METHOD
{ENGAPIPinyinIMEInitPinyin_Stub,EPGE_RPC_FUNC_ID_PINYIN_IME_INIT},
{ENGAPIPinyinIMEDestroyPinyin_Stub,EPGE_RPC_FUNC_ID_PINYIN_IME_DESTROY},
{ENGAPIPinyinIMEGetInformation_Stub,EPGE_RPC_FUNC_ID_PINYIN_IME_GET_INFORMATION},
{ENGAPIPinyinIMEInputNumber_Stub,EPGE_RPC_FUNC_ID_PINYIN_IME_INPUT_NUMBER},
{ENGAPIPinyinIMEInputPinyin_Stub,EPGE_RPC_FUNC_ID_PINYIN_IME_INPUT_PINYIN},
#endif /* FEATURE_CHINESE_INPUT_METHOD */

{ENGAPIStreamGetComponentEsInfo_Stub, EPGE_RPC_FUNC_ID_GET_ES_COMPONENT_INFO },

#ifdef FEATURE_EPG_ADS
{ENGAPIEPGADSStartAdAcquisition_Stub,EPGE_RPC_FUNC_ID_START_ADS_ACQUISITION},
{ENGAPIEPGADSInitializeAdManager_Stub,EPGE_RPC_FUNC_ID_INITIALIZE_ADS_MANAGER},
#ifdef FEATURE_NGBH_SUPPORT
{ENGAPIEPGADSDisplaySplashScreen_Stub,EPGE_RPC_FUNC_ID_DISPLAY_ADS_SPLASH_SCREEN},
#endif /* FEATURE_NGBH_SUPPORT */
#endif /* FEATURE_EPG_ADS */

#ifdef ENABLE_ADV_REMIND_SUPPORT
{ENGAPIStorageSetReminderAttributes_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_REMINDER_ATTRIBUTES},
{ENGAPIStorageGetReminderAttributes_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_REMINDER_ATTRIBUTES},
#endif

{ENGAPITransportStreamTuneToTransportStream_Stub,EPGE_RPC_FUNC_ID_TUNE_TO_TS},
{ENGAPIStorageSetLastTunedChannel_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_LASTTUNED_CHANNEL},
{ENGAPIStorageGetLastTunedChannel_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_LASTTUNED_CHANNEL},
{ENGAPIStorageSetBookedProgramAlertTime_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_BOOKED_PROGRAM_ALERT_TIME},
{ENGAPIStorageGetBookedProgramAlertTime_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_BOOKED_PROGRAM_ALERT_TIME},

#ifdef FEATURE_IP_SUPPORT
{ENGAPIStorageSetIPConfigControl_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_IPCONFIG_CONTROL},
{ENGAPIStorageGetIPConfigControl_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_IPCONFIG_CONTROL},
#endif

{ENGAPIStreamStateSetVideoStopMode_Stub,EPGE_RPC_FUNC_ID_STREAM_STATE_SET_VIDEO_STOP_MODE},
{ENGAPISYSTEMSetTransientDisplayFormat_Stub,EPGE_RPC_FUNC_ID_SET_TRANSIENT_DISPLAY_FORMAT},
{ENGAPISYSTEMGetTransientDisplayFormat_Stub,EPGE_RPC_FUNC_ID_GET_TRANSIENT_DISPLAY_FORMAT},
{ENGAPIStreamGetActiveAudioTrack_Stub,EPGE_RPC_FUNC_ID_GET_ACTIVE_AUDIO_TRACK},
{ENGAPIStreamSetActiveAudioTrack_Stub,EPGE_RPC_FUNC_ID_SET_ACTIVE_AUDIO_TRACK},
{ENGAPIStreamSelectOverrideLanguage_Stub,EPGE_RPC_FUNC_ID_SELECT_OVERRIDE_LANGUAGE},
{ENGAPIStreamGetAudioTrackDesc_Stub,EPGE_RPC_FUNC_ID_GET_AUDIO_TRACK_DESC},
{ENGAPIStreamGetAudioTrackCount_Stub,EPGE_RPC_FUNC_ID_GET_AUDIO_TRACK_COUNT},

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
{ENGAPIStreamGetSubtitleTrackCount_Stub,EPGE_RPC_FUNC_ID_GET_SUBTITLE_TRACK_COUNT},
{ENGAPIStreamGetActiveSubtitleTrack_Stub,EPGE_RPC_FUNC_ID_GET_ACTIVE_SUBTITLE_TRACK},
{ENGAPIStreamSetActiveSubtitleTrack_Stub,EPGE_RPC_FUNC_ID_SET_ACTIVE_SUBTITLE_TRACK},
{ENGAPIStreamGetSubtitleTrackProperties_Stub,EPGE_RPC_FUNC_ID_GET_SUBTITLE_TRACK_PROPERTIES},
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

{ENGAPIStreamGetVideoParameter_Stub,EPGE_RPC_FUNC_ID_GET_VIDEO_PARAMETER},
{ENGAPIStorageGetPreferenceLanguage_Stub,EPGE_RPC_FUNC_ID_GET_PREFERENCE_LANGUAGE},
{ENGAPIDiagnosticsGetSTBProperty_Stub,EPGE_RPC_FUNC_ID_GET_STB_PROPERTY},
{ENGAPIDiagnosticsGetSoftwareDiagnostics_Stub,EPGE_RPC_FUNC_ID_GET_SOFTWARE_DIAGNOSTICS},
{ENGAPIDiagnosticsGetDriverDiagnostics_Stub,EPGE_RPC_FUNC_ID_GET_DRIVER_DIAGNOSTICS},
{ENGAPIDiagnosticsGetCaChipId_Stub,EPGE_RPC_FUNC_ID_GET_CA_CHIP_ID},

#ifdef FEATURE_HDSUPPORT
{ENGAPIDiagnosticsGetEDIDDiagnostics_Stub,EPGE_RPC_FUNC_ID_GET_EDID_DIAGNOSTICS},
#endif /* FEATURE_HDSUPPORT */

#ifdef FEATURE_IP_SUPPORT
{ENGAPIGetIPConnectionStatus_Stub,EPGE_RPC_FUNC_ID_IP_GET_IPCONNECTION_STATUS},
{ENGAPIIPPingRemoteHost_Stub,EPGE_RPC_FUNC_ID_IP_PING_REMOTEHOST},
{ENGAPIIPGetIPDiagnostics_Stub,EPGE_RPC_FUNC_ID_IP_GET_IP_DIAGNOSTICS},
{ENGAPIIPGetServerInfoList_Stub,EPGE_RPC_FUNC_ID_IP_GET_SERVER_INFO_LIST},
{ENGAPIIPDestoryServerInfoList_Stub,EPGE_RPC_FUNC_ID_IP_DESTORY_SERVER_INFO_LIST},
{ENGAPIIPSetIPProvisionInfo_Stub,EPGE_RPC_FUNC_ID_IP_SET_PROVISION_INFO},
{ENGAPIIPGetDiagErrorInfoList_Stub,EPGE_RPC_FUNC_ID_IP_GET_DIAG_ERR_INFO_LIST},
{ENGAPIIPDestoryDiagErrorInfoList_Stub,EPGE_RPC_FUNC_ID_IP_DESTROY_DIAG_ERR_INFO_LIST},
#endif /* FEATURE_IP_SUPPORT */

{ENGAPIXtvEimGetXTVEventSchedulerEventLocator_Stub,EPGE_RPC_FUNC_ID_XTV_EIM_GET_XTV_EVENT_SCHEDULER_EVENT_LOCATOR},
{ENGAPIXtvEimBookEvent_Stub,EPGE_RPC_FUNC_ID_XTV_EIM_BOOK_EVENT},
{ENGAPIXtvEimCommitBookedEvent_Stub,EPGE_RPC_FUNC_ID_XTV_EIM_COMMIT_BOOKED_EVENT},
{ENGAPIXtvEimCancelXTVEvent_Stub,EPGE_RPC_FUNC_ID_XTV_EIM_CANCEL_XTV_EVENT},
{ENGAPIXTVEIMIsEventBooked_Stub,EPGE_RPC_FUNC_ID_XTV_EIM_IS_EVENT_BOOKED},
{ENGAPIXtvEimGetEventListEx_Stub,EPGE_RPC_FUNC_ID_XTV_EIM_GET_EVENT_LIST_EX},
{ENGAPIXtvEimBookedEventAccepted_Stub,EPGE_RPC_FUNC_ID_XTV_EIM_BOOKED_EVENT_ACCEPTED},
{ENGAPIXtvRcmGetConflictHandle_Stub,EPGE_RPC_FUNC_ID_XTV_RCM_GET_CONFLICT_HANDLE},
{ENGAPIXtvRcmCheckConflict_Stub,EPGE_RPC_FUNC_ID_XTV_RCM_CHECK_CONFLICT},
{ENGAPIXtvRcmGetConflictXtvEventListEx_Stub,EPGE_RPC_FUNC_ID_XTV_RCM_GET_CONFLICT_XTV_EVENT_LIST_EX},
{ENGAPIMEDIAPLAYERCatchUpWithLive_Stub,EPGE_RPC_FUNC_ID_XTV_CATCHUP_WITH_LIVE},

#ifdef FEATURE_NGBH_SUPPORT
{ENGAPITransportStreamGetDeliveryDescriptorFromXconn_Stub,EPGE_RPC_FUNC_ID_TS_GET_DELIVERYDESCRIPTOR_FROM_XCONN},
#endif /* FEATURE_NGBH_SUPPORT*/

{ENGAPITransportStreamEnableSignalQualityMonitoring_Stub,EPGE_RPC_FUNC_ID_TS_ENABLE_SIG_QTY_MONITORING},
{ENGAPIClientGetDefaultTuningDataListSize_Stub,EPGE_RPC_FUNC_ID_CLIENT_GET_DEFAULTTUNINGDATALISTSIZE},
{ENGAPIClientGetDefaultTuningData_Stub,EPGE_RPC_FUNC_ID_CLIENT_GET_DEFAULTTUNINGDATA},
{ENGAPIStorageGetStartupEntryPointIndex_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_STARTUPENTRYPOINTINDEX},
{ENGAPIStorageGetDeliveryDescriptor_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_DELIVERYDESCRIPTOR},
{ENGAPIDiagnosticsGetTuningStatus_Stub,EPGE_RPC_FUNC_ID_DIAGNOSTICS_GET_TUNINGSTATUS},
{ENGAPIDiagnosticsGetFrontEndSignalInfo_Stub, EPGE_RPC_FUNC_ID_DIAGNOSTICS_GET_FRONTEND_SIGNAL_INFO},
{ENGAPIDiagnosticsGetTableVersion_Stub,EPGE_RPC_FUNC_ID_DIAGNOSTICS_GET_TABLEVERSION},
{ENGAPIFrontPanel_SetAlignment_Stub,EPGE_RPC_FUNC_ID_FP_SET_ALIGNMENT},
{ENGAPIFrontPanel_SetFrontPanelIndicator_Stub,EPGE_RPC_FUNC_ID_FP_SET_FRONTPANELINDICATOR},
{ENGAPIFrontPanel_DisplayBlank_Stub,EPGE_RPC_FUNC_ID_FP_DISPLAY_BLANK},
{ENGAPIFrontPanel_DisplayCurrentTime_Stub,EPGE_RPC_FUNC_ID_FP_DISPLAY_CURRENTTIME},
{ENGAPIFrontPanel_DisplayAlphaNumericString_Stub,EPGE_RPC_FUNC_ID_FP_DISPLAY_ALPHANUMERICSTRING},
{ENGAPIAppBaseGetDvbServiceTripletFromServiceURI_Stub,EPGE_RPC_FUNC_ID_SERVICE_URL_TO_REF},
{ENGAPIVideoguardGetCASystemId_Stub,EPGE_RPC_FUNC_ID_GET_CA_SYSTEM_ID},
{ENGAPIVideoguardGetCountryAndRegion_Stub,EPGE_RPC_FUNC_ID_GET_COUNTRY_AND_REGION_ID},
{ENGAPIVideoguardGetSubscriberId_stub,EPGE_RPC_FUNC_ID_GET_CA_SUBSCRIBER_ID},
{ENGAPIPinManIsLocked_Stub,EPGE_RPC_FUNC_ID_GET_PIN_MAN_IS_LOCKED_OR_NOT},
{ENGAPIPinManChangePin_Stub,EPGE_RPC_FUNC_ID_PIN_MAN_CHANGE_PIN},
{ENGAPIPinManVerify_Stub,EPGE_RPC_FUNC_ID_PIN_MAN_VERIFY},
{ENGAPIStorageSetVideoGuardControl_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_VG_CTRL},

#ifdef FEATURE_BMAIL
{ENGAPIBmailGetCurrentBmailStatus_Stub,EPGE_RPC_FUNC_ID_GET_CURRENT_BMAIL_STATUS},
{ENGAPIBmailGetMsg_Stub,EPGE_RPC_FUNC_ID_BMAIL_GET_MSG},
{ENGAPIBmailDeleteBmail_Stub,EPGE_RPC_FUNC_ID_BMAIL_DELETE_BMAIL},
{ENGAPIBmailCreateBmailList_Stub,EPGE_RPC_FUNC_ID_BMAIL_CREATE_BMAIL_LIST},
{ENGAPIBmailGetBmailIdList_Stub,EPGE_RPC_FUNC_ID_BMAIL_GET_BMAIL_ID_LIST},
{ENGAPIBmailMarkBmailAsRead_Stub,EPGE_RPC_FUNC_ID_BMAIL_MARK_BMAIL_AS_READ},
{ENGAPIBmailGetBmail_Stub,EPGE_RPC_FUNC_ID_BMAIL_GET_BMAIL},
#endif /* FEATURE_BMAIL */

{ENGAPITransportStreamGetStartupEntryPointInfo_Stub,EPGE_RPC_FUNC_ID_GET_STARTUP_ENTRY_POINT_INF},
{ENGAPITransportStreamGetTSFromIndexSrc_Stub,EPGE_RPC_FUNC_ID_GET_TS_FROM_INDEX_SRC},
{ENGAPIStorageSetAudioRouting_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_AUDIO_ROUTE},
{ENGAPIStorageGetAudioRouting_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_AUDIO_ROUTE},
{ENGAPIStorageSetAudioDeviceOutputPref_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_AUDIO_OUTPUT_PREF},
{ENGAPIStorageGetAudioDeviceOutputPref_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_AUDIO_OUTPUT_PREF},
{ENGAPIStorageSetVideoOutputGroupSettings_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_VOG_SETTINGS},
{ENGAPIStorageSetVideoControl_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_VIDEO_CONTROL},
{ENGAPIStorageGetVideoControl_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_VIDEO_CONTROL},
{ENGAPIStorageSetAudioControl_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_AUDIO_CONTROL},
{ENGAPIStorageGetAudioControl_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_AUDIO_CONTROL},
{ENGAPIStorageSetOSDControl_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_OSD_CONTROL},
{ENGAPIStorageGetOSDControl_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_OSD_CONTROL},

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
{ENGAPIStorageGetUpnpDeviceSettings_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_UPNP_DEVICE_SETTINGS},
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

{ENGAPIStorageGetActiveUser_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_ACTIVE_USER},

#ifdef FEATURE_SELECT_NETWORK_INTERFACE
{ENGAPIStorageSetReturnPathConfiguration_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_RETURN_PATH_CONFIG},
{ENGAPIStorageGetReturnPathConfiguration_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_RETURN_PATH_CONFIG},
#endif /* FEATURE_SELECT_NETWORK_INTERFACE */

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
{ENGAPIGetVODGroupIDInfo_Stub,EPGE_RPC_FUNC_ID_APPVOD_GET_VOD_GROUP_ID_INFO},
#endif /* FEATURE_CABLE_VOD ||defined FEATURE_IP_VOD */

{ENGAPIHIDEFSetEnable_Stub,EPGE_RPC_FUNC_ID_SET_PORT_STATE},
{ENGAPIHIDEFGetHDPortList_Stub,EPGE_RPC_FUNC_ID_GET_PORT_LIST},

#ifdef FEATURE_HDSUPPORT
{ENGAPIStorageGetHDPort_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_HD_PORT},
{ENGAPIStorageSetHDPort_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_HD_PORT},
{ENGAPIStorageSetActiveVideoOutputPorts_Stub,EPGE_RPC_FUNC_ID_STORAGE_SET_ACTIVE_VIDEO_OUTPUT_PORTS},
{ENGAPIStorageGetActiveVideoOutputPorts_Stub,EPGE_RPC_FUNC_ID_STORAGE_GET_ACTIVE_VIDEO_OUTPUT_PORTS},
#endif /* FEATURE_HDSUPPORT */

{ENGAPISystemGetVideoDecoderConfig_Stub,EPGE_RPC_FUNC_ID_SYSTEM_GET_VIDEO_DECODER_CONFIG},
{ENGAPISystemSetAspectRatioDisplayFormat_Stub,EPGE_RPC_FUNC_ID_SET_AR_DF},
{ENGAPISystemGetCurrentAspectRatioDisplayFormat_Stub,EPGE_RPC_FUNC_ID_GET_AR_DF},
{ENGAPISystemAPIGetVideoOutputGroups_Stub,EPGE_RPC_FUNC_ID_GET_VIDEO_OUT_GROUPS},
{ENGAPISystemGetSubtitleDisplayState_Stub,EPGE_RPC_FUNC_ID_GET_SUBTITLE_DISPLAY_STATE},
{ENGAPISystemSetCoreConfigParam_Stub,EPGE_RPC_FUNC_ID_SET_CORE_CONFIG},
{ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber_Stub,EPGE_RPC_FUNC_ID_CA_MSG_GET_TEXT},
{ENGAPIVideoguardGetBouquetID_Stub,EPGE_RPC_FUNC_ID_GET_BOUQUET_ID},
{ENGAPIStorageResetSettings_Stub,EPGE_RPC_FUNC_ID_RESET_SETTINGS},

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
{ENGAPIMEDIAPLAYERGetContextInfoList_Stub,EPGE_RPC_FUNC_ID_MP_GET_CONTEXT_INFO_LIST},
{ENGAPIMEDIAPLAYERStartPlay_Stub,EPGE_RPC_FUNC_ID_MP_START_PLAY},
{ENGAPIMEDIAPLAYERStopPlay_Stub,EPGE_RPC_FUNC_ID_MP_STOP_PLAY},
{ENGAPIMEDIAPLAYERSetSpeed_Stub,EPGE_RPC_FUNC_ID_MP_SET_SPEED},
{ENGAPIMEDIAPLAYERSetPosition_Stub,EPGE_RPC_FUNC_ID_MP_SET_POSITION},
{ENGAPIMEDIAPLAYERGetSpeed_Stub,EPGE_RPC_FUNC_ID_MP_GET_SPEED},
{ENGAPIMEDIAPLAYERGetPosition_Stub,EPGE_RPC_FUNC_ID_MP_GET_POSITION},
{ENGAPIMEDIAPLAYERGetContentDuration_Stub,EPGE_RPC_FUNC_ID_MP_GET_CONTENT_DURATION},
{ENGAPIMEDIAPLAYERGetAudioTrackList_Stub,EPGE_RPC_FUNC_ID_MP_GET_AUDIO_TRACK_LIST},
{ENGAPIMEDIAPLAYEREnableAudioTrack_Stub,EPGE_RPC_FUNC_ID_MP_ENABLE_AUDIO_TRACK},
{ENGAPIMEDIAPLAYERGetCurrentStreamingInfo_Stub,EPGE_RPC_FUNC_ID_MP_GET_CURRENT_STREAMING_INFO},
{ENGAPIMEDIAPLAYERGetAudioTrackInfo_Stub,EPGE_RPC_FUNC_ID_MP_GET_AUDIO_TRACK_INFO},
{ENGAPIMEDIAPLAYERGetNumberOfAudioTracks_Stub,EPGE_RPC_FUNC_ID_MP_GET_AUDIO_TRACKS_COUNT},
{ENGAPIMEDIAPLAYERGetTextTrackInfo_Stub,EPGE_RPC_FUNC_ID_MP_GET_TEXT_TRACK_INFO},
{ENGAPIMEDIAPLAYERGetNumberOfTextTracks_Stub,EPGE_RPC_FUNC_ID_MP_GET_TEXT_TRACKS_COUNT},
{ENGAPIMEDIAPLAYEREnableTextTrack_Stub,EPGE_RPC_FUNC_ID_MP_ENABLE_TEXT_TRACK},
{ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus_Stub,EPGE_RPC_FUNC_ID_MP_GET_SECURE_VIDEO_PIPELINE_STATUS},

#ifdef FEATURE_ANALYTICS_LOGGER
{ENGAPIMEDIAPLAYERSetStreamingSessionObject_Stub,EPGE_RPC_FUNC_ID_MP_SET_STREAMING_SESSION_ID},
{ENGAPIMEDIAPLAYERSetPlaybackFailureReason_Stub,EPGE_RPC_FUNC_ID_MP_SET_PLAYBACK_FAILURE_REASON},
#endif

#endif

{ENGAPITransportStreamGetCurrentServiceLocator_Stub,EPGE_RPC_FUNC_ID_GET_CURRENT_SERVICE_LOC},
{ENGAPITransportStreamGetDescriptorInfo_Stub,EPGE_RPC_FUNC_ID_TS_GET_DESC_INFO},
{ENGAPIStreamStateGetCurrentDecoderInfoEx_Stub,EPGE_RPC_FUNC_ID_STREAM_STATE_GET_CUR_DEC_INFO},
{ENGAPIStreamStateGetServiceLocator_Stub,EPGE_RPC_FUNC_ID_STREAM_STATE_GET_SERV_LOC},
{ENGAPIMEDIAPLAYERSetLanguageInAdvance_Stub,EPGE_RPC_FUNC_ID_MP_SET_LANGUAGE_IN_ADVANCE},

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
{ENGAPIPlayerStop_Stub,EPGE_RPC_FUNC_ID_PLAYER_STOP},
{ENGAPIPlayerDestroy_Stub,EPGE_RPC_FUNC_ID_PLAYER_DESTROY},
{ENGAPIPlayerCreateInstance_Stub,EPGE_RPC_FUNC_ID_PLAYER_CREATE_INSTANCE},
{ENGAPIPlayerGetUserData_Stub,EPGE_RPC_FUNC_ID_PLAYER_GET_USERDATA},
{ENGAPIPlayerSetSource_Stub,EPGE_RPC_FUNC_ID_PLAYER_SET_SOURCE},
{ENGAPIPlayerPlay_Stub,EPGE_RPC_FUNC_ID_PLAYER_PLAY},
{ENGAPIPlayerSeek_Stub,EPGE_RPC_FUNC_ID_PLAYER_SEEK},
{ENGAPIPlayerGetDuration_Stub,EPGE_RPC_FUNC_ID_PLAYER_GET_DURATION},
{ENGAPIPlayerGetPosition_Stub,EPGE_RPC_FUNC_ID_PLAYER_GET_POSITION},
{ENGAPIPlayerGetState_Stub,EPGE_RPC_FUNC_ID_PLAYER_GET_STATE},
{ENGAPIPlayerGetError_Stub,EPGE_RPC_FUNC_ID_PLAYER_GET_ERROR},
#endif

{ENGAPISWDownloadSetSoftwareDownloadState_Stub,EPGE_RPC_FUNC_ID_SET_SW_DOWNLOAD_STATE},
{ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics_Stub,EPGE_RPC_FUNC_ID_GET_SW_DOWNLOAD_DIAG},

#ifdef FEATURE_SECTION_FILTER_SUPPORT
{ENGAPISectionFilterStart_Stub,EPGE_RPC_FUNC_ID_SF_START},
{ENGAPISectionFilterStop_Stub,EPGE_RPC_FUNC_ID_SF_STOP},
{ENGAPISectionFilterGetLength_Stub,EPGE_RPC_FUNC_ID_SF_GET_LENGTH},
{ENGAPISectionFilterGetData_Stub,EPGE_RPC_FUNC_ID_SF_GET_DATA},
{ENGAPISectionFilterFreeSection_Stub,EPGE_RPC_FUNC_ID_SF_FREE_SECTION},
{ENGAPISectionFilterDisposeAll_Stub,EPGE_RPC_FUNC_ID_SF_DISPOSE_ALL},
{ENGAPISectionFilterGetTableSize_Stub,EPGE_RPC_FUNC_ID_SF_GET_TABLE_SIZE},
{ENGAPISectionFilterGetTableData_Stub,EPGE_RPC_FUNC_ID_SF_GET_TABLE_DATA},
#endif

{ENGAPIStorageSetAudVolBasedOnCurrentVol_Stub,EPGE_RPC_FUNC_ID_SET_AUDIO_VOLUME_BASED_ON_CURRENT_VOL},

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
{ENGAPIURCMGetConflictItems_Stub,EPGE_RPC_FUNC_ID_URCM_GET_CONFLICT_ITEMS},
#endif

#ifdef FEATURE_NETFLIX_APP
{ENGAPINFXUTIL_NetflixGetESNLength_Stub,EPGE_RPC_FUNC_ID_NETFLIX_GET_ESN_LENGTH},
{ENGAPINFXUTIL_NetflixGetESN_Stub,EPGE_RPC_FUNC_ID_NETFLIX_GET_ESN},
{ENGAPINFXUTIL_NetflixGetKPWLength_Stub,EPGE_RPC_FUNC_ID_NETFLIX_GET_KPW_LENGTH},
{ENGAPINFXUTIL_NetflixGetKPW_Stub,EPGE_RPC_FUNC_ID_NETFLIX_GET_KPW},
{ENGAPIDiagnosticsGetNetflixDiagnostics_Stub, EPGE_RPC_FUNC_ID_NETFLIX_GET_DIAG },
{ENGAPINFXUTIL_PREnableSecureStop_Stub,EPGE_RPC_FUNC_ID_PR_ENABLE_SECURESTOP},
{ENGAPINFXUTIL_PRGetSecureStop_Stub,EPGE_RPC_FUNC_ID_PR_GET_SECURESTOP},
{ENGAPINFXUTIL_PRGetSecureStopIDs_Stub,EPGE_RPC_FUNC_ID_PR_GET_SECURESTOP_IDS},
{ENGAPINFXUTIL_PRSupportSecureStop_Stub,EPGE_RPC_FUNC_ID_PR_SUPPORT_SECURESTOP},
{ENGAPINFXUTIL_PRCommitSecureStop_Stub,EPGE_RPC_FUNC_ID_PR_COMMIT_SECURESTOP},
{ENGAPINFXUTIL_PRResetSecureStop_Stub,EPGE_RPC_FUNC_ID_PR_RESET_SECURESTOP},
{ENGAPINFXUTIL_WebCrypto_Init_Stub,EPGE_RPC_FUNC_ID_WC_INIT},
{ENGAPINFXUTIL_WebCrypto_AesCbc_Stub,EPGE_RPC_FUNC_ID_WC_AESCBC},
{ENGAPINFXUTIL_WebCrypto_Hmac_Stub,EPGE_RPC_FUNC_ID_WC_HMAC},
{ENGAPINFXUTIL_WebCrypto_HmacVerify_Stub,EPGE_RPC_FUNC_ID_WC_HMAC_VERIFY},
{ENGAPINFXUTIL_WebCrypto_GetNamedKey_Stub,EPGE_RPC_FUNC_ID_WC_GET_NAMED_KEY},
{ENGAPINFXUTIL_DRMClock_GetSystemTime_Stub, EPGE_RPC_FUNC_ID_PR_GET_DRM_TIME },
{ENGAPINFXUTIL_DRMGetLdlSessionsLimit_Stub, EPGE_RPC_FUNC_ID_PR_GET_LDL_SESSION_LIMIT },
{ENGAPINFXUTIL_WebCrypto_loadDecryptedData_Stub,EPGE_RPC_FUNC_ID_WC_LOAD_DECRYPTED_DATA},
{ENGAPINFXUTIL_WebCrypto_storeEncryptedData_Stub,EPGE_RPC_FUNC_ID_WC_STORE_ENCRYPTED_DATA,},
#endif

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
{ENGAPIWifiIsConnected_Stub, EPGE_RPC_FUNC_ID_WIFI_IS_CONNECTED,},
{ENGAPIWifiGetWifiDeviceHandle_Stub, EPGE_RPC_FUNC_ID_WIFI_GET_DEVICE_HANDLE },
{ENGAPIWifiGetConnectedAPInfo_Stub, EPGE_RPC_FUNC_ID_WIFI_GET_CONNECTED_AP_INFO },
{ENGAPIWifiGetAccessPointInfo_Stub, EPGE_RPC_FUNC_ID_WIFI_GET_ACCESS_POINT_INFO },
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */

#ifdef FEATURE_HDSUPPORT
{ENGAPIHIDEFGetAVPortEDID_Stub, EPGE_RPC_FUNC_ID_GET_EDID },
#endif /* FEATURE_HDSUPPORT */

{ENGAPITriggerStreamRefresh_Stub,EPGE_RPC_FUNC_ID_TRIGGER_STREAM_REFRESH},
{ENGAPIUpdateAudioEncodingFormat_Stub,EPGE_RPC_FUNC_ID_UPDATE_ENCODING_FORMAT},
{ENGAPIVideoguardOverrideParentalRating_Stub,EPGE_RPC_FUNC_ID_OVERRIDE_PARENTAL_PIN },
{ENGAPICreateAutoHwTestFileAndReboot_Stub,EPGE_RPC_FUNC_ID_INITIATE_HW_SELF_TEST },
{ENGAPIBlockedOverrideBlocking_Stub,EPGE_RPC_FUNC_ID_OVERRIDE_BLOCKED_PIN },

#ifdef FEATURE_DRM_SUPPORT
{ENGAPIDiagnosticsGetDRMActivationStatus_Stub, EPGE_RPC_FUNC_ID_GET_DRM_ACTIVATION_STATUS },
{ENGAPIDiagnosticsGetDRMReceptionData_Stub, EPGE_RPC_FUNC_ID_GET_DRM_RECEPTION_DATA },
{ENGAPIDiagnosticsGetDRMDeviceID_Stub, EPGE_RPC_FUNC_ID_GET_DRM_DEVICE_ID },
{ENGAPIDiagnosticsGetDRMDomainId_Stub, EPGE_RPC_FUNC_ID_GET_DRM_DOMAIN_ID },
#endif /* FEATURE_DRM_SUPPORT */

{ENGAPISystemGetConnectivityState_Stub,EPGE_RPC_FUNC_ID_GET_NWM_CONNECTION_STATE},
{ENGAPISystemGetMgwClientState_Stub,EPGE_RPC_FUNC_ID_GET_MGW_CLIENT_STATE},
{ENGAPIMEDIAPLAYERGetAdList_Stub,EPGE_RPC_FUNC_ID_MP_GET_AD_LIST_INFO},
{ENGAPIMEDIAPLAYERGetAdListCount_Stub,EPGE_RPC_FUNC_ID_MP_GET_AD_COUNT},
{ENGAPIMEDIAPLAYERGetMetadata_Stub,EPGE_RPC_FUNC_ID_MP_GET_METADATA},
{ENGAPIMEDIAPLAYERGetBufferProgressMetadata_Stub,EPGE_RPC_FUNC_ID_MP_GET_BUFFER_PROGRESS_METADATA},
{ENGAPISystemSetAppExclusiveArea_Stub,EPGE_RPC_FUNC_ID_SET_APP_EXCLUSIVE_AREA},
{ENGAPISystemCloseAllMediaDevice_Stub,EPGE_RPC_FUNC_ID_CLOSE_MEDIA_DEVICE},
{ENGAPISystemOpenAllMediaDevice_Stub,EPGE_RPC_FUNC_ID_OPEN_MEDIA_DEVICE},
{ENGAPISystemSwitchXSystemModeExternal_Stub,EPGE_RPC_FUNC_ID_SWITCH_XSYSTEM_HELPER_MODE_EXTERNAL},
{ENGAPISystemSwitchXSystemModeApp_Stub,EPGE_RPC_FUNC_ID_SWITCH_XSYSTEM_HELPER_MODE_APP},
{ENGAPIStreamStartAVDecoding_Stub,EPGE_RPC_FUNC_ID_START_AV_DECODING },
{ENGAPIStreamStopAVDecoding_Stub,EPGE_RPC_FUNC_ID_STOP_AV_DECODING },
{ENGAPIStreamEnableAVDecoding_Stub,EPGE_RPC_FUNC_ID_ENABLE_AVDECODING },

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
{ENGAPIDiagnosticsSetPreIntOTTAppCount_Stub, EPGE_RPC_FUNC_ID_PREINTOTTAPP_SET_APP_COUNT },
{ENGAPIDiagnosticsSetPreIntOTTAppInfo_Stub, EPGE_RPC_FUNC_ID_PREINTOTTAPP_SET_APP_INFO },
{ENGAPIPREINTOTTAPPAcknowledgeResetStatus_Stub,EPGE_RPC_FUNC_ID_PREINTOTTAPP_RESET_ACK },
{ENGAPIPREINTOTTAPPEnableSettingsNotification_Stub,EPGE_RPC_FUNC_ID_ENABLE_SETTINGS_NOTIFICATION},
{ENGAPIPREINTOTTAPPApplySettings_Stub,EPGE_RPC_FUNC_ID_APPLY_SETTINGS},
{ENGAPIDiagnosticsCheckOTTBundleCompatibility_Stub,EPGE_RPC_FUNC_ID_CHECK_OTT_APP_COMPATIBILITY},
{ENGAPIPREINTOTTAPPIsLaunchAllowed_Stub,EPGE_RPC_FUNC_ID_IS_OTT_APP_LAUNCH_ALLOWED},
{ENGAPIPREINTOTTAPPSendApplaunchFailureEvent_Stub,EPGE_RPC_FUNC_ID_SEND_APP_LAUNCH_FAILURE},
{ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed_Stub,EPGE_RPC_FUNC_ID_IS_OTT_APP_BOOT_ON_SUSPEND_ALLOWED},
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

{ENGAPIMEDIAPLAYERReleaseAudioResources_Stub,EPGE_RPC_FUNC_ID_RELEASE_AUDIO_RESOURCES},
{ENGAPIMEDIAPLAYERReacquireAudioResources_Stub,EPGE_RPC_FUNC_ID_REACQUIRE_AUDIO_RESOURCES},
{ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus_Stub,EPGE_RPC_FUNC_ID_GET_AUDIO_RESOURCES_RELEASE_STATUS},
{ENGAPISystemBleep_Stub,EPGE_RPC_FUNC_ID_BLEEP},
{ENGAPISystemStartMonitoringSE_Stub,EPGE_RPC_FUNC_ID_REGISTER_SE},
{ENGAPISystemSecureNvramClear_Stub,EPGE_RPC_FUNC_ID_SECURE_NVRAM_CLEAR},
{ENGAPISystemRegisterApplicationActiveStatus_Stub,EPGE_RPC_FUNC_ID_REGISTER_APP_ACTIVE_STATUS},
{ENGAPISystemEnableGFXClients_Stub,EPGE_RPC_FUNC_ID_ENABLE_GFX_CLIENTS},
{ENGAPISystemUIStart_Stub,EPGE_RPC_FUNC_ID_SYSTEMUI_START},
{ENGAPISystemUIStop_Stub,EPGE_RPC_FUNC_ID_SYSTEMUI_STOP},
{ENGAPISystemUISetVisible_Stub,EPGE_RPC_FUNC_ID_SYSTEMUI_SET_VISIBILITY},
{ENGAPISystemIsTimeValid_Stub,EPGE_RPC_FUNC_ID_IS_TIME_VALID},
{ENGAPIMEDIAPLAYER_GetProvisioningData_Stub, EPGE_RPC_FUNC_ID_GET_PROVISIONING_DATA },
{ENGAPISystemRegisterBatteryStatus_Stub,EPGE_RPC_FUNC_ID_REGISTER_BATTERY_STATUS },
{ENGAPIContextEnableVideoPlane_Stub, EPGE_RPC_FUNC_ID_CONTEXT_ENABLE_VIDEO_PLANE },
{ENGAPIContextSetVideoOutputWindow_Stub, EPGE_RPC_FUNC_ID_CONTEXT_SET_VIDEO_OUTPUT_WINDOW },
{ENGAPISystemSetWaitingRoomIsDisplayedToUser_Stub,EPGE_RPC_FUNC_ID_SET_WAITING_ROOM_IS_DISPLAYED_TO_USER},
{ENGAPISystemUIAnimCreate_Stub, EPGE_RPC_FUNC_ID_SYSTEMUI_ANIM_CREATE},
{ENGAPISystemUIAnimDestroy_Stub, EPGE_RPC_FUNC_ID_SYSTEMUI_ANIM_DESTROY},
{ENGAPISystemUIAnimSetVisible_Stub, EPGE_RPC_FUNC_ID_SYSTEMUI_ANIM_SET_VISIBILITY},
{ENGAPIMEDIAPLAYERGetPlayStatusInfo_Stub,EPGE_RPC_FUNC_ID_MP_GET_PLAY_STATUS_INFO},
{ENGAPIContextSwapContextEx_Stub, EPGE_RPC_FUNC_ID_CONTEXT_SWAP},
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
{ENGAPIPREINTOTTAPPSetOTTAppActiveStatus_Stub,EPGE_RPC_FUNC_ID_SET_OTT_APP_ACTIVE_STATUS},
{ENGAPIPREINTOTTAPPSetOTTAppState_Stub,EPGE_RPC_FUNC_ID_SET_OTT_APP_STATE},
{ENGAPIPREINTOTTAPPGetProvStatus_Stub,EPGE_RPC_FUNC_ID_GET_PROVISIONING_STATUS},

#endif
{ENGAPISystemCheckPassThroughAudioOnHDMI_Stub,EPGE_RPC_FUNC_ID_GET_PASS_THROUGH_AUDIO_STATUS},
{ENGAPIContextOverrideViewingRestrictions_Stub,EPGE_RPC_FUNC_ID_CONTEXT_OVERRIDE_VIEWING_RESTRICTIONS},
{ENGAPIMEDIAPLAYERPlayPcmData_Stub,EPGE_RPC_FUNC_ID_PLAY_PCM_DATA},
{ENGAPIMEDIAPLAYERStopPcmPlay_Stub,EPGE_RPC_FUNC_ID_STOP_PCM_PLAY},
{ENGAPISystemRegisterVwsEventStatus_Stub,EPGE_RPC_FUNC_ID_REGISTER_VWS_EVENT_STATUS},
{ENGAPISystemSetSTBHouseholdId_Stub,EPGE_RPC_FUNC_ID_SEND_STB_HOUSEHOLD_ID},
{ENGAPISystemExitItvApp_Stub,EPGE_RPC_FUNC_ID_EPG_REQUEST_TO_EXIT_APP},
{ENGAPISystemGetCommercialIconInfo_Stub,EPGE_RPC_FUNC_ID_GET_COMMERICAL_ICON_INFO},
#ifdef DROID_DEBUG
{ENGAPIDroidQTestStatus_Stub,EPGE_RPC_FUNC_ID_SET_DROID_QTEST_STATUS},
#endif
{ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub,EPGE_RPC_FUNC_ID_CLEAR_BROADCASTER_NETWORK_TUNE_TIMER},
{NULL, EPGE_RPC_FUNC_ID_END}
};

/* In the appengine client server architecture as of now there is no provision
 * of hadling multiple clients when both are active so as soon as the second ipc
 * client comes it overrrides the fisrt information.This list will hold the
 * information of all the clients */
static IPC_APPENG_CONNECTED_CLIENT_LIST f_appeng_ipc_client_list[MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED] = {{{0}}};

static IPC_CONNECTED_CLIENT *f_client_info = NULL;

/****************** Static Functions declerations *****************/

static STATUS ServerClientHandler ( IPC_CLIENT_STATUS msg,
                                    IPC_CONNECTED_CLIENT *client_info );

static SYSTEM_STATUS ServerRequestHandler ( uint32_t msg_id, uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg );

static SYSTEM_STATUS ServerEventListener ( uint32_t event_id, uint8_t *pl,
                                           uint32_t pl_sz );

static STATUS AddIPCClientHandleToList(IPC_CONNECTED_CLIENT *client);

static void RemoveIPCClientHandleFromList(IPC_CONNECTED_CLIENT *client);

static APPENGRPC_ClientFunc GetClientRPCFunction(EPGE_RPC_FUNC_ID id);

/********************* Functions definition *********************/

/* Call at AppInit() */
STATUS APPENGRPCSERVER_Init ( void )
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t bufferlen = MAX_IPC_NAME_LENGTH;
    MW_INTERFACE_INFO server_intf_info = { 0 };
    STATUS api_status = ERROR;

    EPGE_DBG((" %s - %d Enter", __func__, __LINE__));

    status = SYSTEMCONFIG_OpenFile ( PROCESS_CONFIG_FILE_NAME, &cfg_file );

    if ( ( SYSTEMCONFIG_STATUS_OK == status )
            && ( cfg_file != SYSTEMCONFIG_HANDLE_INVALID ) )
    {
        status = SYSTEMCONFIG_GetStringValue (
                cfg_file, ( const char * ) MW_PROCESS_CONFIG_SECTION_ID,
                ( const char * ) MW_PROCESS_APP_ENG_INTF_KEY_ID,
                &bufferlen, ( char * ) server_intf_info.intf_name );

        if ( SYSTEMCONFIG_STATUS_OK == status )
        {
            server_intf_info.client_handler = ServerClientHandler;
            server_intf_info.req_handler = ServerRequestHandler;
            server_intf_info.event_listener = ServerEventListener;
            api_status = APIRegisterInterfaceWithIPCServer (
                    &server_intf_info );

            EPGE_DBG(("ipc_client_info.interface_name[%s] api_status[%d]", server_intf_info.intf_name, api_status));
        }
        else
        {
            EPGE_ERROR_DBG(("Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
        }

        ( void ) SYSTEMCONFIG_CloseFile ( cfg_file );
    }
    else
    {
        EPGE_ERROR_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
    }

    return api_status;
}

/* Sync notification */
SYSTEM_STATUS APPENGRPCSERVER_SendMsgToClient ( IPC_MSG_TYPE msg_type,
                                                IPCUtil_Message *msg )
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_ERROR;

    if ( ( msg ) && ( f_client_info ) )
    {
        status = APISendMsgToClient ( f_client_info, msg, msg_type );
    }

    EPGE_DBG((" %s - %d status[0x%x]", __func__, __LINE__, status));

    return status;
}

SYSTEM_STATUS APPENGRPCSERVER_SendMsgToClientEx ( IPC_MSG_TYPE msg_type,
                                                IPCUtil_Message *msg,
                                             IPC_Client_Version client_version)
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_ERROR;
    int32_t count = 0;
    if ( msg )
    {
        for ( count = 0; count < MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; count++ )
        {
            if (( f_appeng_ipc_client_list[count].in_use ) &&
               ( f_appeng_ipc_client_list[count].ipc_client_handle.version == client_version ))
            {
                status = APISendMsgToClient ( &f_appeng_ipc_client_list[count].ipc_client_handle, msg, msg_type );
                break;
            }
       }
    }
    EPGE_DBG((" %s - %d status[0x%x]", __func__, __LINE__, status));
    return status;
}

SYSTEM_STATUS APPENGRPCSERVER_SendMsgToAllClients ( IPC_MSG_TYPE msg_type,
                                                IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_ERROR;
    int32_t count = 0;

    if ( msg )
    {
        for ( count = 0; count < MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; count++ )
        {
            if (f_appeng_ipc_client_list[count].in_use)
            {
                status = APISendMsgToClient ( &f_appeng_ipc_client_list[count].ipc_client_handle, msg, msg_type );
            }
       }
    }
    EPGE_DBG((" %s - %d status[0x%x]", __func__, __LINE__, status));
    return status;
}

void APPENGRPCSERVER_SelfDestroyClient ( void )
{
    if ( NULL != f_client_info )
    {
        APIClientSelfDestroy ( f_client_info );
        f_client_info = NULL;
    }
}

/********************* Static Functions definition *********************/
static STATUS AddIPCClientHandleToList(IPC_CONNECTED_CLIENT *client)
{
    STATUS status = OK;
    int32_t index = 0;

    for ( index= 0; index < MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; index++ )
    {
        if (!f_appeng_ipc_client_list[index].in_use)
        {
            f_appeng_ipc_client_list[index].in_use = TRUE;
            memcpy(&f_appeng_ipc_client_list[index].ipc_client_handle, client, sizeof(IPC_CONNECTED_CLIENT));
            break;
        }
    }

    if ( index >= MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED )
    {
        EPGE_ERROR_DBG(( "max num client exceeded"));
        return NOT_OK;
    }

    return status;
}

static void RemoveIPCClientHandleFromList(IPC_CONNECTED_CLIENT *client)
{
    int32_t index = 0;
    for ( index= 0; index < MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; index++ )
    {
        if ( (f_appeng_ipc_client_list[index].in_use) &&
           (f_appeng_ipc_client_list[index].ipc_client_handle.version == client->version ))
        {
            memset(&f_appeng_ipc_client_list[index], 0, sizeof(IPC_APPENG_CONNECTED_CLIENT_LIST));
            break;
        }
    }
    return;
}

static STATUS ServerClientHandler ( IPC_CLIENT_STATUS msg,
                                    IPC_CONNECTED_CLIENT *client_info )
{
    STATUS status = OK;
    EPGE_DBG((" %s - %d [%d]", __func__, __LINE__, msg));
    switch ( msg )
    {
        case IPC_CLIENT_CREATED:
            status = AddIPCClientHandleToList(client_info);
            if (status == NOT_OK)
            {
                EPGE_ERROR_DBG(("Adding the client into list failed"));
            }

            f_client_info = client_info;
            break;

        case IPC_CLIENT_DESTROYED:
            RemoveIPCClientHandleFromList(client_info);

            if ( f_client_info == client_info )
                f_client_info = NULL;
            EPGE_DBG((" IPC_CLIENT_DESTROYED received %s - %d [%d]", __func__, __LINE__, msg));
            break;

        default:
            break;
    }
    return status;
}
static SYSTEM_STATUS ServerRequestHandler ( uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *ret_msg )
{
    APPENGRPC_ClientFunc clbExecute = NULL;
    EPGE_DBG((" %s - %d ", __func__, __LINE__));
    if ( msg_id < EPGE_RPC_FUNC_ID_END  )
    {
        clbExecute = GetClientRPCFunction(msg_id);
        if(clbExecute != NULL)
        {
            /* Return should not be catched. Failed case will be hanged */
            clbExecute( msg_id, pl, pl_sz, ret_msg );
        }
    }
    else
    {
        APPENGRPC_FillReturnStatus ( ret_msg, ERROR );
    }
    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS ServerEventListener ( uint32_t event_id,
                                           uint8_t *pl,
                                           uint32_t pl_sz )
{
    EPGE_DBG((" %s - %d event_id[%d]", __func__, __LINE__, event_id));
    return SYSTEMUTIL_STATUS_OK;
}

static APPENGRPC_ClientFunc GetClientRPCFunction(EPGE_RPC_FUNC_ID id)
{
    uint32_t i = 0;
    APPENGRPC_ClientFunc ret = NULL;
    uint32_t arr_size = sizeof(f_appeng_func_map)/sizeof(APPENGRPC_CLIENT_RPC_TABLE_MAP);

    EPGE_DBG((" %s - %d ", __func__, __LINE__));

    for(i=0; i < arr_size; i++)
    {
        if(f_appeng_func_map[i]._id == id)
        {
            ret = f_appeng_func_map[i].cliFunc;
            EPGE_DBG((" %s - %d: Found the maping function for id = %d at f_appeng_func_map[%d]", __func__, __LINE__, id, i));
            break;
        }
    }
    return ret;
}
