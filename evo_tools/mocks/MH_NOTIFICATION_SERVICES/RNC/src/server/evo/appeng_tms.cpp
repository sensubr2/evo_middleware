/*****************************************************************************
*  Copyright (c) 2025       : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : RNC
*  File Name            : appeng_tmsmock.cpp
*  Author               : Rohan Alli
*  Originated           : 2025-04-15
*
*  Description          : Mock definition file for appeng_tmsmock.h
*
******************************************************************************/

#include "appeng_tmsMock.h"

extern "C"
{
    void ENGAPITransportStreamRegisterTMSSignalLockHandler
            (SignalLockCallback handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPITransportStreamRegisterTMSSignalLockHandler(handler));
    }

    void ENGAPITransportStreamRegisterTransientSignalLockHandler
            (SignalLockCallback handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPITransportStreamRegisterTransientSignalLockHandler(handler));
    }

#ifndef ENABLE_RNC_REF_SCHEMA_SUPPORT
    void ENGAPITransportStreamRegisterTMSSignalLockExHandler
            (SignalLockExCallback handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPITransportStreamRegisterTMSSignalLockExHandler(handler));
    }
#endif

    void ENGAPIDvbSimRegisterTMSServiceListUpdateHandler
            (ServiceListUpdateClBk handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIDvbSimRegisterTMSServiceListUpdateHandler(handler));
    }

    void ENGAPIDvbSimRegisterTMSServiceLogoUpdateHandler
            (ServiceLogoUpdateClbk handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIDvbSimRegisterTMSServiceLogoUpdateHandler(handler));
    }

    void ENGAPIDvbSimRegisterTMSScheduleUpdateHandler(ScheduleUpdateClBk handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIDvbSimRegisterTMSScheduleUpdateHandler(handler));
    }

    void ENGAPIDvbSimRegisterTMSTOTUpdateHandler(TOTUpdateClBk handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIDvbSimRegisterTMSTOTUpdateHandler(handler));
    }

    void ENGAPIDvbSimRegisterTMSTDTUpdateHandler(TDTUpdateClBk handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIDvbSimRegisterTMSTDTUpdateHandler(handler));
    }

    STATUS APIOfsRegisterNetworkStatus
            (IP_IF_TYPE interface_id, OFSFNCLBK handler)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            APIOfsRegisterNetworkStatus(interface_id, handler));
    }


#if defined(FEATURE_PRE_INTEGRATED_OTT_APPS)
    void ENGAPIPREINTOTTAPPRegisterTMSProvStatusHandler
            (PROVSTAT_TMS_CALLBACK_FUNC handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIPREINTOTTAPPRegisterTMSProvStatusHandler(handler));
    }
#endif

#ifdef ALIGN_WITH_OVP
    SYSTEM_STATUS VWS_NWM_RegisterConnectionStatusHandler
                    (NWM_CONNECTION_STATUS_CLIENT nwm_handler)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_NWM_RegisterConnectionStatusHandler(nwm_handler));
    }

    SYSTEM_STATUS VWS_NWM_RegisterTMSConnectToCloudNotification
                    (VWSNWMConnectToCloudCallback callback)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_NWM_RegisterTMSConnectToCloudNotification(callback));
    }
#endif

#if defined(FEATURE_IP_SUPPORT) && defined(FEATURE_REF_API_SUPPORT)
    SYSTEM_STATUS SP_RegisterTMSPingStatusHandler(SPPingTMSStatusCallback handler)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            SP_RegisterTMSPingStatusHandler(handler));
    }
#endif

    void ENGAPIVideoguardRegisterTMSCAStatusHandler(TMSCAStatusHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIVideoguardRegisterTMSCAStatusHandler(handler));
    }

    void ENGAPISystemRegisterData2IRDHandler(Data2IRDHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPISystemRegisterData2IRDHandler(handler));
    }

    void ENGAPIUserMonitoringRegisterCallbackHandler
            (USERMONITORING_CALLBACK handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIUserMonitoringRegisterCallbackHandler(handler));
    }

    void ENGAPIVideoguardRegisterTMSCASystemHandler
            (TMSCASystemHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIVideoguardRegisterTMSCASystemHandler(handler));
    }

#ifdef FEATURE_HDSUPPORT
    void ENGAPIHdtvRegisterTMSHdcpStatusHandler
            (TMSHdcpStatusHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIHdtvRegisterTMSHdcpStatusHandler(handler));
    }
#endif

    void ENGAPISystemRegisterItvLoadStartHandler
            (ItvLoadStartHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPISystemRegisterItvLoadStartHandler(handler));
    }

#ifdef FEATURE_WIFI_CLIENT_SUPPORT
    void ENGAPIWifiRegisterTMSStatusHandler
            (NotifyWifiStatusCallBack handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIWifiRegisterTMSStatusHandler(handler));
    }
#endif

#if defined(FEATURE_AUTO_STANDBY) && defined(FEATURE_INFINITE_UX_SUPPORT)
    void ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler
            (AutoStandbyHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler(handler));
    }
#endif

    void APIRegisterDownloadSnoozeStatusHandler
            (DownloadSnoozeStatusHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            APIRegisterDownloadSnoozeStatusHandler(handler));
    }


    STATUS ENGAPITransportStreamRegisterTMSSignalQualityExHandler
                (SignalQualityExCallback handler)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPITransportStreamRegisterTMSSignalQualityExHandler(handler));
    }

#ifdef FEATURE_XTV_TWO_STEP_INIT
    void ENGAPISystemRegisterTMSStateChangeHandler(StateChangeHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPISystemRegisterTMSStateChangeHandler(handler));
    }
#endif

#ifdef FEATURE_OPEN_APP_SUPPORT
    void ENGAPISystemRegisterTMSSEHandler(SubscriptionExpirationHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPISystemRegisterTMSSEHandler(handler));
    }
#endif

#ifdef FEATURE_BMAIL
    void ENGAPIBmailRegisterBmailStatusHandler(BmailStatusHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIBmailRegisterBmailStatusHandler(handler));
    }
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
    void ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler
            (NotifyDCSSReprogStatusCallBack handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler(handler));
    }

    void ENGAPINetworkSearchTMSRegisterSearchHandler
            (NotifyScanStatusCallBack handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPINetworkSearchTMSRegisterSearchHandler(handler));
    }
#endif

#ifdef FEATURE_NETWORK_SCAN
    void ENGAPINetworkSearchTMSRegisterNetworkScanHandler
            (TMSNetworkSearchCallBack handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPINetworkSearchTMSRegisterNetworkScanHandler(handler));
    }
#endif

    void ENGAPIVideoGuardRegisterRtnUpdateHandler(RTNUpdateHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIVideoGuardRegisterRtnUpdateHandler(handler));
    }

    void ENGAPISystemRegisterTMSBatteryStatusHandler(RCUBatteryStatusHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPISystemRegisterTMSBatteryStatusHandler(handler));
    }

    void ENGAPIDvbSimRegisterTMSBroadcasterNetworkTuneHandler(BroadcasterNetworkTuneClBk handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIDvbSimRegisterTMSBroadcasterNetworkTuneHandler(handler));
    }

    SYSTEM_STATUS VWSC_API_RegisterTMSEventStatusHandler(VWSCEventStatusHandler handler)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
                    VWSC_API_RegisterTMSEventStatusHandler(handler));
    }

    RNC_MSG_STAT RNC_ASN1_PLUGIN_Encode(RNC_ASN1_ENC_PLUGIN *rnc_asn1_enc_plugin, uint16_t functionID,
            unsigned long messageID, uint8_t *msg, uint32_t msg_size)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().RNC_ASN1_PLUGIN_Encode(
                rnc_asn1_enc_plugin, functionID, messageID, msg, msg_size));
    }

    void RNC_ASN1_PLUGIN_Encode_Free(RNC_ASN1_ENC_PLUGIN *rnc_asn1_enc_plugin)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            RNC_ASN1_PLUGIN_Encode_Free(rnc_asn1_enc_plugin));
    }

    errno_t strcpy_s(char *dest, rsize_t destsz, const char *src)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().strcpy_s(dest, destsz, src));
    }

    errno_t strncpy_s(char *dest, rsize_t destsz, const char *src, rsize_t count)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
                    strncpy_s(dest, destsz, src, count));
    }

    errno_t memset_s(void *dest, rsize_t destsz, int c, rsize_t count)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
                    memset_s(dest, destsz, c, count));
    }

    size_t strnlen_s(const char *s, size_t maxsize)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().strnlen_s(s, maxsize));
    }

    STATUS ENGForceTune_GetForceTuneLocator(LOCATOR *service_loc)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGForceTune_GetForceTuneLocator(service_loc));
    }

    void ENGForceTune_ClearForceTuneLocator()
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().ENGForceTune_ClearForceTuneLocator());
    }

    STATUS ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber
                (ULONG msg_number, UBYTE *msg_text)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
                ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber(msg_number, msg_text));
    }

    STATUS ENGAPIVideoguardGetCardAuthorisationStatus(UBYTE *is_authorized)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIVideoguardGetCardAuthorisationStatus(is_authorized));
    }

    STATUS ENGAPIVideoguardGetSubscriptionExpiryInfo
                (SUBSCRIPTION_EXPIRATION_INFO *se_info)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIVideoguardGetSubscriptionExpiryInfo(se_info));
    }

    STATUS ENGAPIBmailGetCurrentBmailStatus(BMAIL_STATUS_IMPL *bmail_statistics)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIBmailGetCurrentBmailStatus(bmail_statistics));
    }

    STATUS ENGAPISystemSnoozeLowBatteryStatusReminder()
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPISystemSnoozeLowBatteryStatusReminder());
    }

    STATUS VIDEOGUARD_GetSmartCardID(ULONG *card_id)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().VIDEOGUARD_GetSmartCardID(card_id));
    }

    STATUS ENGAPIAppBaseGetCurrentUTCTimeAsLong(ULONG *ansi_time)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIAppBaseGetCurrentUTCTimeAsLong(ansi_time));
    }

    DEPLOYMENT_MODE ENGAPIStorageGetDeploymentMode()
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIStorageGetDeploymentMode());
    }

#ifdef FEATURE_WIFI_CLIENT_SUPPORT
    BOOLEAN ENGAPIWifiIsConnected()
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIWifiIsConnected());
    }

    UBYTE ENGAPIWifiGetWifiDeviceHandle()
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIWifiGetWifiDeviceHandle());
    }

    BOOLEAN Client_GetWifiAPInfoWithoutMacDependency()
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            Client_GetWifiAPInfoWithoutMacDependency());
    }

    STATUS ENGAPIWifiGetConnectedAPInfo
                (UBYTE device_handle, WIFI_AP *connected_ap_info)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIWifiGetConnectedAPInfo(device_handle, connected_ap_info));
    }

    STATUS ENGAPIWifiGetAccessPointInfo
                (UBYTE device_handle, WIFI_GET_AP_INFO_EX *wifi_ap_info)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPIWifiGetAccessPointInfo(device_handle, wifi_ap_info));
    }
#endif

    ENGINE_SYSTEM_STATE SYSTEM_GetEngineState()
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().SYSTEM_GetEngineState());
    }

    SYSTEM_STATUS VWSS_Ref_Devices_GetSmartCardInfo(VWS_JSON_Context_t *json_resp)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWSS_Ref_Devices_GetSmartCardInfo(json_resp));
    }

    SYSTEM_STATUS VWSS_Ref_Devices_GetCaPersonalBitsInfo(VWS_JSON_Context_t *json_resp)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWSS_Ref_Devices_GetCaPersonalBitsInfo(json_resp));
    }

    SYSTEM_STATUS VWSS_SP_Ref_Devices_FrameStorageDevStatusJson(ULONG device_status,
            VWS_JSON_Context_t *json_resp)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWSS_SP_Ref_Devices_FrameStorageDevStatusJson(device_status, json_resp));
    }

    SYSTEM_STATUS Ref_Notification_FrameNotificationJSONResp(char *resp_buffer)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            Ref_Notification_FrameNotificationJSONResp(resp_buffer));
    }

    SYSTEM_STATUS VWSS_formatUtcTime(ULONG utc_time, uint8_t *time_str)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWSS_formatUtcTime(utc_time, time_str));
    }

    RNC_MSG_STAT RNC_XMPP_ADPT_PublishnodeWithASNEncoding(const char *node_name,
            const char *ns_name, const char *ns_url, const char *item_id,
                const char *payload, unsigned long  functionID)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            RNC_XMPP_ADPT_PublishnodeWithASNEncoding(node_name, ns_name, ns_url,
                item_id, payload, functionID));
    }

    errno_t memcpy_s(void *dest, rsize_t dmax, const void *src, rsize_t n)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            memcpy_s(dest, dmax, src, n));
    }

    void TIMEUTIL_GetUtcNdsCurrentTime(NDS_TIME *nds_time)
    {
         (GetInstance<MH_Notification_Serv_appengtmsMock>().
            TIMEUTIL_GetUtcNdsCurrentTime(nds_time));
    }

    SYSTEM_STATUS VWS_JSON_Context_Init(VWS_JSON_Context_t *json_resp)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_JSON_Context_Init(json_resp));
    }

    SYSTEM_STATUS VWS_JSON_StartObject(VWS_JSON_Context_t *json_resp)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_JSON_StartObject(json_resp));
    }

    SYSTEM_STATUS VWS_Format_String_Property_To_JSON
            (VWS_JSON_Context_t *json_resp, const char *name, const char *value)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
                VWS_Format_String_Property_To_JSON(json_resp, name, value));
    }

    SYSTEM_STATUS VWS_JSON_EndObject(VWS_JSON_Context_t *json_resp)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_JSON_EndObject(json_resp));
    }

    SYSTEM_STATUS VWS_JSON_Context_Term(VWS_JSON_Context_t *json_resp)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_JSON_Context_Term(json_resp));
    }

    SYSTEM_STATUS VWS_Format_Uint32_Property_To_JSON
            (VWS_JSON_Context_t *json_resp, const char *name, uint32_t value)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_Format_Uint32_Property_To_JSON(json_resp, name, value));
    }

    SYSTEM_STATUS VWS_JSON_AddItem
            (VWS_JSON_Context_t *json_resp, const char *name)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_JSON_AddItem(json_resp, name));
    }

    SYSTEM_STATUS VWS_Format_DvbString_Property_To_JSON_Ex(
            VWS_JSON_Context_t *json_resp, const char *name, const char *value)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_Format_DvbString_Property_To_JSON_Ex(json_resp, name, value));
    }

    SYSTEM_STATUS VWS_JSON_AddString(VWS_JSON_Context_t *json_resp, const char *value)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_JSON_AddString(json_resp, value));
    }

    SYSTEM_STATUS VWS_JSON_AddBool(VWS_JSON_Context_t *json_resp, bool value)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_JSON_AddBool(json_resp, value));
    }

    SYSTEM_STATUS VWS_Format_Bool_Property_To_JSON
            (VWS_JSON_Context_t *json_resp, const char *name, bool value)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_Format_Bool_Property_To_JSON(json_resp, name, value));
    }
    SYSTEM_STATUS VWS_Format_Int32_Property_To_JSON
            (VWS_JSON_Context_t *json, const char *prop_name, int val)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            VWS_Format_Int32_Property_To_JSON(json, prop_name, val));
    }

    STATUS SendTMSEvent(uint16_t functionID, uint8_t *msg, uint32_t msg_size)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            SendTMSEvent(functionID, msg, msg_size));
    }
    void ENGAPISystemRegisterCommercialIconInfoHandler(CommercialIconInfoHandler handler)
    {
        (GetInstance<MH_Notification_Serv_appengtmsMock>().
            ENGAPISystemRegisterCommercialIconInfoHandler(handler));
    }
    NS_STATUS APINSRegsiterEventListener( TMS_MSG_TARGET_ID function_id,
            NS_MSG_EVENT_LISTENER_CB cb, uint32_t prv_data, NS_MSG_EVENT_LISTENER_H *listener_hndl)
    {
        return (GetInstance<MH_Notification_Serv_appengtmsMock>().
            APINSRegsiterEventListener(function_id,cb,prv_data,listener_hndl));
    }
    void NSEventsListener_CB(void *context, uint32_t event_id, uint32_t event_data)
    {
        GetInstance<MH_Notification_Serv_appengtmsMock>().NSEventsListener_CB(context, event_id, event_data);
    }
}
