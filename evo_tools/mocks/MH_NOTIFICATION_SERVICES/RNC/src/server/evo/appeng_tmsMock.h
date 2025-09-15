#ifndef APPENG_TMS_MOCK_H
#define APPENG_TMS_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

/* Core specefic */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apidev.h"
#include "apidld.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "dvbsim.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "dvbsim.h"
#include "blocked.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "parental.h"
#include "videoguard.h"
#include "data2ird.h"
#include "mgwclient.h"
#include "system.h"
#include "storage.h"

#if defined(FEATURE_PRE_INTEGRATED_OTT_APPS)
#include "preintottapp.h"
#endif

#ifdef FEATURE_WIFI_CLIENT_SUPPORT
#include "wifi.h"
#endif

#if defined(FEATURE_AUTO_STANDBY) && defined(FEATURE_INFINITE_UX_SUPPORT)
#include "autostandby.h"
#endif /* FEATURE_AUTO_STANDBY && FEATURE_INFINITE_UX_SUPPORT */

#if defined(FEATURE_BLUETOOTH)
#include "bluetooth.h"
#endif /* FEATURE_BLUETOOTH */

/* RNC */
#include "ip_xmpp_adpt.h"
#include "system_common.h"
#include "rnc_msg.h"
#include "tms_msg_target_ids.h"

#include "vws_common.h"
#include "vws_json.h"
#include "vwss_sp.h"
#include "vwss_sp_common.h"
#include "systemutil_json.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_middleware_api.h"
#include "vwss_api_types.h"
#if defined(FEATURE_CLIENT_TIME_UPDATE) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
#include "vwss_api_types.h"
#include "vwss_private_api.h"
#endif

#ifdef ENABLE_RNC_REF_SCHEMA_SUPPORT
#include "vwss_api_types.h"
#include "ref_notifications.h"
#include "locator.h"
#include "streamstate.h"
#endif

#ifdef ALIGN_WITH_OVP
#include "nwm.h"
#endif
#include "appeng_tms.h"

/* For Logging */
#include "applog.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
#include "dcssprgm.h"
#endif /*FEATURE_DCSS_REPROGRAMMING*/
#include "networksearch.h"

#if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT)
#include "qrcode.h"
#endif/* #if defined(ENABLE_GENERIC_QR_CODE_ENCODE) && defined(FEATURE_REF_API_SUPPORT) */

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
#include "wm_api.h"
#endif

#ifdef FEATURE_BMAIL
/* Bmail status */
#include "bmail.h"
#endif
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "tms_msg_target_ids.h"
#include "ns.h"
#include "clienteventlistener.h"

/* Below function declartions RNC_ASN1_PLUGIN_Encode and RNC_ASN1_PLUGIN_Encode_Free uses
   input paramter variable as "this" for RNC_ASN1_ENC_PLUGIN struct in header file asn1_enc_plugin.h
   causing compilation error as in C++ , "this" is the reserved keyword as it refers to current class object pointer.
   So added below to avoid compilation error as header file is not included here.
  */

typedef struct RNC_ASN1_ENC_PLUGIN_TAG
{
    uint32_t            type;
    char                *buffer;
    uint32_t            size;
    uint32_t            encodedSize;
}RNC_ASN1_ENC_PLUGIN;

RNC_MSG_STAT RNC_ASN1_PLUGIN_Encode( RNC_ASN1_ENC_PLUGIN * rnc_asn1_enc_plugin,
            uint16_t functionID, unsigned long messageID, uint8_t *msg, uint32_t msg_size );
void RNC_ASN1_PLUGIN_Encode_Free(RNC_ASN1_ENC_PLUGIN *rnc_asn1_enc_plugin);

/*Added below function pointer definitions to avoid compilation errors as these are not part of any included header file */
typedef STATUS(*USERMONITORING_CALLBACK)(UBYTE status);
typedef void (*VWSCEventStatusHandler)(uint32_t vws_id, char *url, char *status, uint32_t http_code);

/* Below function declaration in part of header file ip_xmpp_adpt.h and some of the function defintion use
   "this" as input paramter variable for RNC_XMPP_ADPT struct so  created empty header ip_xmpp_adpt.h
   added here function declaration to fix compilation error.
 */
RNC_MSG_STAT RNC_XMPP_ADPT_PublishnodeWithASNEncoding(const char *nodeName, const char *nsName,
              const char *nsURL, const char *payloadTitle, const char *messagePayload, unsigned long messageID);
#if 0
#endif
#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

// Update the below macro whenever new TargetId is added in RegisterForNSNotifications() to match
// expect calls for APINSRegsiterEventListener() in  clienteventlistener.c
#define MAX_EVENT_LISTENER_REGISTER_COUNT    (58)

using namespace ::testing;

class MH_Notification_Serv_appengtmsMock : public EvoModuleMock {
public:
    ~MH_Notification_Serv_appengtmsMock() {}

    // Mock methods for external function calls in appeng_tms.c
    MOCK_METHOD(void, ENGAPITransportStreamRegisterTMSSignalLockHandler, (SignalLockCallback handler), ());
    MOCK_METHOD(void, ENGAPITransportStreamRegisterTransientSignalLockHandler, (SignalLockCallback handler), ());
#ifndef ENABLE_RNC_REF_SCHEMA_SUPPORT
    MOCK_METHOD(void, ENGAPITransportStreamRegisterTMSSignalLockExHandler, (SignalLockExCallback handler), ());
#endif
    MOCK_METHOD(void, ENGAPIDvbSimRegisterTMSServiceListUpdateHandler, (ServiceListUpdateClBk handler), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterTMSServiceLogoUpdateHandler, (ServiceLogoUpdateClbk handler), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterTMSScheduleUpdateHandler, (ScheduleUpdateClBk handler), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterTMSTOTUpdateHandler, (TOTUpdateClBk handler), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterTMSTDTUpdateHandler, (TDTUpdateClBk handler), ());
    MOCK_METHOD(STATUS, APIOfsRegisterNetworkStatus, (IP_IF_TYPE interface_id, OFSFNCLBK handler), ());

#if defined(FEATURE_PRE_INTEGRATED_OTT_APPS)
    MOCK_METHOD(void, ENGAPIPREINTOTTAPPRegisterTMSProvStatusHandler, (PROVSTAT_TMS_CALLBACK_FUNC handler), ());
#endif
#ifdef ALIGN_WITH_OVP
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_RegisterConnectionStatusHandler, (NWM_CONNECTION_STATUS_CLIENT nwm_handler), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_RegisterTMSConnectToCloudNotification, (VWSNWMConnectToCloudCallback callback), ());
#endif
#if defined(FEATURE_IP_SUPPORT) && defined(FEATURE_REF_API_SUPPORT)
    MOCK_METHOD(SYSTEM_STATUS, SP_RegisterTMSPingStatusHandler, (SPPingTMSStatusCallback handler), ());
#endif
    MOCK_METHOD(void, ENGAPIVideoguardRegisterTMSCAStatusHandler, (TMSCAStatusHandler handler), ());
    MOCK_METHOD(void, ENGAPISystemRegisterData2IRDHandler, (Data2IRDHandler handler), ());
    MOCK_METHOD(void, ENGAPIUserMonitoringRegisterCallbackHandler, (USERMONITORING_CALLBACK handler), ());
    MOCK_METHOD(void, ENGAPIVideoguardRegisterTMSCASystemHandler, (TMSCASystemHandler handler), ());
#ifdef FEATURE_HDSUPPORT
    MOCK_METHOD(void, ENGAPIHdtvRegisterTMSHdcpStatusHandler, (TMSHdcpStatusHandler handler), ());
#endif
    MOCK_METHOD(void, ENGAPISystemRegisterItvLoadStartHandler, (ItvLoadStartHandler handler), ());
#ifdef FEATURE_WIFI_CLIENT_SUPPORT
    MOCK_METHOD(void, ENGAPIWifiRegisterTMSStatusHandler, (NotifyWifiStatusCallBack handler), ());
#endif
#if defined(FEATURE_AUTO_STANDBY) && defined(FEATURE_INFINITE_UX_SUPPORT)
    MOCK_METHOD(void, ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler, (AutoStandbyHandler handler), ());
#endif
    MOCK_METHOD(void, APIRegisterDownloadSnoozeStatusHandler, (DownloadSnoozeStatusHandler handler), ());
    MOCK_METHOD(STATUS, ENGAPITransportStreamRegisterTMSSignalQualityExHandler, (SignalQualityExCallback handler), ());
#ifdef FEATURE_XTV_TWO_STEP_INIT
    MOCK_METHOD(void, ENGAPISystemRegisterTMSStateChangeHandler, (StateChangeHandler handler), ());
#endif
#ifdef FEATURE_OPEN_APP_SUPPORT
    MOCK_METHOD(void, ENGAPISystemRegisterTMSSEHandler, (SubscriptionExpirationHandler handler), ());
#endif
#ifdef FEATURE_BMAIL
    MOCK_METHOD(void, ENGAPIBmailRegisterBmailStatusHandler, (BmailStatusHandler handler), ());
#endif
#ifdef FEATURE_DCSS_REPROGRAMMING
    MOCK_METHOD(void, ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler, (NotifyDCSSReprogStatusCallBack handler), ());
    MOCK_METHOD(void, ENGAPINetworkSearchTMSRegisterSearchHandler, (NotifyScanStatusCallBack handler), ());
#endif
#ifdef FEATURE_NETWORK_SCAN
    MOCK_METHOD(void, ENGAPINetworkSearchTMSRegisterNetworkScanHandler, (TMSNetworkSearchCallBack handler), ());
#endif
    MOCK_METHOD(void, ENGAPIVideoGuardRegisterRtnUpdateHandler, (RTNUpdateHandler handler), ());
    MOCK_METHOD(void, ENGAPISystemRegisterTMSBatteryStatusHandler, (RCUBatteryStatusHandler handler), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterTMSBroadcasterNetworkTuneHandler, (BroadcasterNetworkTuneClBk handler), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSC_API_RegisterTMSEventStatusHandler, (VWSCEventStatusHandler handler), ());
    MOCK_METHOD(RNC_MSG_STAT, RNC_ASN1_PLUGIN_Encode, (RNC_ASN1_ENC_PLUGIN * rnc_asn1_enc_plugin, uint16_t functionID, unsigned long  messageID, uint8_t *msg, uint32_t msg_size), ());
    MOCK_METHOD(void, RNC_ASN1_PLUGIN_Encode_Free, (RNC_ASN1_ENC_PLUGIN * rnc_asn1_enc_plugin), ());
    MOCK_METHOD(errno_t, strcpy_s, (char *dest, rsize_t destsz, const char *src), ());
    MOCK_METHOD(errno_t, strncpy_s, (char *dest, rsize_t destsz, const char *src, rsize_t count), ());
    MOCK_METHOD(errno_t, memset_s, (void *dest, rsize_t destsz, int c, rsize_t count), ());
    MOCK_METHOD(size_t, strnlen_s, (const char *s, size_t maxsize), ());
    MOCK_METHOD(STATUS, ENGForceTune_GetForceTuneLocator, (LOCATOR *service_loc), ());
    MOCK_METHOD(void, ENGForceTune_ClearForceTuneLocator, (), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber, (ULONG msg_number, UBYTE *msg_text), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetCardAuthorisationStatus, (UBYTE *is_authorized), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetSubscriptionExpiryInfo, (SUBSCRIPTION_EXPIRATION_INFO *se_info), ());
    MOCK_METHOD(STATUS, ENGAPIBmailGetCurrentBmailStatus, (BMAIL_STATUS_IMPL *bmail_statistics), ());
    MOCK_METHOD(STATUS, ENGAPISystemSnoozeLowBatteryStatusReminder, (), ());
    MOCK_METHOD(STATUS, VIDEOGUARD_GetSmartCardID, (ULONG *card_id), ());
    MOCK_METHOD(STATUS, ENGAPIAppBaseGetCurrentUTCTimeAsLong, (ULONG *ansi_time), ());
    MOCK_METHOD(DEPLOYMENT_MODE, ENGAPIStorageGetDeploymentMode, (), ());
#ifdef FEATURE_WIFI_CLIENT_SUPPORT
    MOCK_METHOD(BOOLEAN, ENGAPIWifiIsConnected, (), ());
    MOCK_METHOD(UBYTE, ENGAPIWifiGetWifiDeviceHandle, (), ());
    MOCK_METHOD(BOOLEAN, Client_GetWifiAPInfoWithoutMacDependency, (), ());
    MOCK_METHOD(STATUS, ENGAPIWifiGetConnectedAPInfo, (UBYTE device_handle, WIFI_AP *connected_ap_info), ());
    MOCK_METHOD(STATUS, ENGAPIWifiGetAccessPointInfo, (UBYTE device_handle, WIFI_GET_AP_INFO_EX *wifi_ap_info), ());
#endif
    MOCK_METHOD(ENGINE_SYSTEM_STATE, SYSTEM_GetEngineState, (), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_Ref_Devices_GetSmartCardInfo, (VWS_JSON_Context_t *json_resp), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_Ref_Devices_GetCaPersonalBitsInfo, (VWS_JSON_Context_t *json_resp), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_SP_Ref_Devices_FrameStorageDevStatusJson, (ULONG device_status, VWS_JSON_Context_t *json_resp), ());
    MOCK_METHOD(SYSTEM_STATUS, Ref_Notification_FrameNotificationJSONResp, (char *resp_buffer), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_formatUtcTime, (ULONG utc_time, uint8_t *time_str), ());
    MOCK_METHOD(RNC_MSG_STAT, RNC_XMPP_ADPT_PublishnodeWithASNEncoding, (const char *node_name, const char *ns_name, const char *ns_url, const char *item_id, const char *payload, unsigned long  functionID), ());
    MOCK_METHOD(errno_t, memcpy_s, (void *dest, rsize_t dmax, const void *src, rsize_t n), ());
    MOCK_METHOD(void, TIMEUTIL_GetUtcNdsCurrentTime, (NDS_TIME *nds_time), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_JSON_Context_Init, (VWS_JSON_Context_t *json_resp), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_JSON_StartObject, (VWS_JSON_Context_t *json_resp), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_Format_String_Property_To_JSON, (VWS_JSON_Context_t *json_resp, const char *name, const char *value), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_JSON_EndObject, (VWS_JSON_Context_t *json_resp), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_JSON_Context_Term, (VWS_JSON_Context_t *json_resp), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_Format_Uint32_Property_To_JSON, (VWS_JSON_Context_t *json_resp, const char *name, uint32_t value), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_JSON_AddItem, (VWS_JSON_Context_t *json_resp, const char *name), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_Format_DvbString_Property_To_JSON_Ex, (VWS_JSON_Context_t *json_resp, const char *name, const char *value), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_JSON_AddString, (VWS_JSON_Context_t *json_resp, const char *value), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_JSON_AddBool, (VWS_JSON_Context_t *json_resp, bool value), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_Format_Bool_Property_To_JSON, (VWS_JSON_Context_t *json_resp, const char *name, bool value), ());
    MOCK_METHOD(SYSTEM_STATUS ,VWS_Format_Int32_Property_To_JSON,(VWS_JSON_Context_t *json, const char *prop_name, int val),());
    MOCK_METHOD(STATUS, SendTMSEvent, (uint16_t functionID, uint8_t *msg, uint32_t msg_size), ());
    MOCK_METHOD(void ,ENGAPISystemRegisterCommercialIconInfoHandler,(CommercialIconInfoHandler handler),());
    // Mock methods for external function calls in clienteventlistener.c
    MOCK_METHOD(NS_STATUS, APINSRegsiterEventListener,( TMS_MSG_TARGET_ID function_id,
            NS_MSG_EVENT_LISTENER_CB cb, uint32_t prv_data, NS_MSG_EVENT_LISTENER_H *listener_hndl), ());
    MOCK_METHOD(void ,NSEventsListener_CB,(void *event_msg,
            uint32_t msg_size, uint32_t prv_data),());
};
#endif // APPENG_TMS_MOCK_H
