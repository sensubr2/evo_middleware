/******************************************************************************
*           Copyright (c) 2JNI_OK11       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Wifi Wxtension to STB                               *
*  Task/Module Name    :  Native part of Wifi Module                          *
*  File Name           :  natwifi.c                                           *
*  Author              :  Kartikay Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with wifi native APIs exposed     *
                          to java                                             *
*                      :                                                      *
******************************************************************************/

/* Std includes */
#include "type.h"
#include "string.h"
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
/* XTV includes */
#include "xtv1_037.h"
#include "device.h"
/* Middleware specific headers */
#include "apitype.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apidev.h"
#include "apicontext.h"
#include "locator.h"

/* AppEngine specific headers*/
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "jni.h"
#include "natwifi.h"
#include "natutil.h"
#include "nds_comm.h"
#include "nat.h"

/*Wifi status event callback members*/
static jobject f_WifiStatusCallBkObj = 0; /* The Java listener object ID */
static NAT_METHOD f_WifiStatusCallBkMethod = NULLVAL;  /* The method pointer of the Java listener */
static NatEnv* gEnv = NULL;
static WIFI_AP_SCAN_INFO_EX *f_ap_info_list = NULL;   /* Wifi access point info list */

/*Internal static functions */
static void NotifyJava_WifiStatus(_in_ ULONG device_handle, _in_ ULONG event_type, _in_ ULONG event_status);
static STATUS SerializeWifiAccessPoint(_in_ NatEnv *env, _in_ WIFI_AP_SCAN_INFO_EX *scan_info, _out_ jobject jObjWifiAccessPoint);
static STATUS DeSerializeWifiConnectionInfo(_in_ NatEnv *env, _in_  jobject jObjWifiConnectInfo, _out_ WIFI_CONNECTION_INFO *connection_info);
static STATUS DeSerializeWpsRegistrationInfo(_in_ NatEnv *env, _in_  jobject jObjWpsRegisterInfo, _in_ jlong jTimeOut, _out_ WIFI_WPS_REGISTER_INFO *wps_register_info);
static STATUS SerializeWifiConnectionInfo(_in_ NatEnv *env, _in_ WIFI_AP_CREDENTIALS *wps_ap_credentials, _out_ jobject jObjWpsCredentials);
static STATUS SerializeWifiAccessPointInfo(_in_ NatEnv *env, _in_ WIFI_AP_INFO_EX *ap_info, _in_out_ jobject jObjWifiAccessPointInfo);
static STATUS SerializeWifiPersistentInfo(_in_ NatEnv *env,_in_ WIFI_AP_CREDENTIALS *ap_credentials, _in_ WIFI_PERSISTENT_INFO *persistent_info, _out_ jobject jWifiPersistentinfo);
static STATUS DeSerializeAccessPointFilter(_in_ NatEnv *env, _in_ jobject jAPFilter,
    _out_ USHORT *ap_filter);
static STATUS GetScannedAPListCount(_in_ UBYTE device_handle, _in_ USHORT ap_filter, _out_ ULONG *size);

NATEXPORT void NATCALL NATWIFI_natSetWifiStatusCallback(_in_ NatEnv *env ,_in_ jclass thisClass,
               jobject jWifiStatusListener)
{
    NAT_CLASSREF clsp;
    int meth_index = 0;

    if ((env == NULL) || (0 == jWifiStatusListener))
    {
        ENGAPIWifiRegisterStatusHandler(NULL);
        if (f_WifiStatusCallBkObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_WifiStatusCallBkObj);
            f_WifiStatusCallBkObj  = 0;
        }
        f_WifiStatusCallBkMethod = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jWifiStatusListener);
        if (clsp != NULLVAL)
        {
            f_WifiStatusCallBkObj = jWifiStatusListener;

#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_WifiStatusCallBkMethod = NAT_GET_METHOD(env, clsp, meth_index, "wifiStatusEvent", "(III)V");
            if (f_WifiStatusCallBkObj != (jobject)0)
            {
                f_WifiStatusCallBkObj= NAT_SET_PERSIST_OBJECT(env, f_WifiStatusCallBkObj);
            }
            gEnv = env;
            ENGAPIWifiRegisterStatusHandler(NotifyJava_WifiStatus);
        }
    }
}

NATEXPORT jint NATCALL NATWIFI_natConfigureDevice(_in_ NatEnv *env , _in_ jclass thisClass,
    jint jDeviceHandle, jint jOpMode, jstring jRegDomainName)
{
    jint ret = JNI_ERROR;
    WIFI_INTERFACE_CONFIG interface_config = {0};

    interface_config.operating_mode = (UBYTE)jOpMode;
    JavaStringToCUBYTEArray(env, jRegDomainName, (UBYTE *)&interface_config.regulatory_domain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
    if (OK == ENGAPIWifiConfigureDevice((UBYTE)jDeviceHandle, &interface_config))
    {
        ret = JNI_OK;
    }

    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natSetPowerMode(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_ jint jPowerMode)
{
    jint ret = JNI_ERROR;
    UBYTE power_state = (UBYTE)jPowerMode;
    STATUS status = ERROR;

    status = ENGAPIWifiSetPowerMode((UBYTE)jDeviceHandle, &power_state);
    if ( OK == status)
    {
        ret = JNI_OK;
    }
    else
    {
        ret = (jint)status;
    }
    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natStartScanRequest(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_ jlong jScanTimeOut)
{
    jint ret = JNI_ERROR;

    if ( OK == ENGAPIWifiStartScan((UBYTE)jDeviceHandle, (ULONG)NAT_GET_LONG_LO(jScanTimeOut)))
    {
        ret = JNI_OK;
    }
    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natAbortScanRequest(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jint jDeviceHandle)
{
    jint ret = JNI_ERROR;

    if (OK == ENGAPIWifiAbortScan((UBYTE)jDeviceHandle))
    {
        ret = JNI_OK;
    }
    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natGetWifiAccessPointScanCount(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_ jobject jAPFilter)
{
    STATUS status = ERROR;
    ULONG list_count = 0;
    USHORT filter_mask = 0;

    if ((env != NULL) || (0 != jAPFilter))
    {
        status = DeSerializeAccessPointFilter(env,jAPFilter,&filter_mask);
        if (OK == status)
        {
            status = GetScannedAPListCount((UBYTE)jDeviceHandle, filter_mask,&list_count);
            if (OK != status)
            {
                list_count = 0;
            }
        }
    }

    return (jint)list_count;
}

NATEXPORT jint NATCALL NATWIFI_natGetAccessPointInfoList(_in_ NatEnv *env, _in_ jclass thisClass,_in_ jint jDeviceHandle, _out_ jobjectArray jObjAccessPointArray, _in_ jint startIndex, _in_ jint jSize)
{
    jint ret = JNI_ERROR;
    STATUS status = ERROR;
    USHORT list_index = 0;

    if (jObjAccessPointArray != 0)
    {
        if ((jSize > 0) && (f_ap_info_list != NULL))
        {
            for (list_index = 0; list_index < (USHORT)jSize; list_index++)
            {
                status = SerializeWifiAccessPoint(env, &f_ap_info_list[list_index], NAT_GET_OBJECTARRAY_ELEMENT(env, jObjAccessPointArray, list_index));
                if (status == OK)
                {
                    ret = JNI_OK;
                }
                else
                {
                    ret = JNI_ERROR;
                    break;
                }
             }
         }
    }
	/*Freeing list memory after serializing.Application is provided updated list for every query of scanned list buffer and size*/
    if (f_ap_info_list)
    {
        APIFree(f_ap_info_list);
        f_ap_info_list = NULL;
    }
    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natConnect(_in_ NatEnv *env , _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_ jobject jObjWifiConnectionInfo, _in_ jlong jTimeOut, _in_ jint jConnectionType)
{
    jint ret = JNI_ERROR;
    WIFI_CONNECTION_INFO wifi_connection_info = {{{ 0 }}};

    if (jObjWifiConnectionInfo != 0)
    {
        if (OK == DeSerializeWifiConnectionInfo(env, jObjWifiConnectionInfo,&wifi_connection_info))
        {
            wifi_connection_info.time_out_value = (ULONG)NAT_GET_LONG_LO(jTimeOut);
            if (OK == ENGAPIWifiConnectToAccessPoint((UBYTE)jDeviceHandle, &wifi_connection_info,(UBYTE)jConnectionType))
            {
                ret = JNI_OK;
            }
        }
    }
    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natDisconnect(_in_ NatEnv *env, _in_ jclass thisClass,_in_ jint jDeviceHandle)
{
    jint ret = JNI_ERROR;

    if (OK == ENGAPIWifiDisconnectFromAccessPoint((UBYTE)jDeviceHandle))
    {
        ret = JNI_OK;
    }
    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natInitiateWpsRegistration(_in_ NatEnv *env, _in_ jclass thisClass,
    _in_ jint jDeviceHandle, _in_ jobject jObjWpsRegisterInfo, _in_ jlong jTimeOut)
{
    jint ret = JNI_ERROR;
    WIFI_WPS_REGISTER_INFO wps_register_info = {{ 0 }};

    if ( 0 != jObjWpsRegisterInfo)
    {
        if (OK == DeSerializeWpsRegistrationInfo(env, jObjWpsRegisterInfo, jTimeOut, &wps_register_info))
        {
            if (OK == ENGAPIWifiInitiateWpsRegistration((UBYTE)jDeviceHandle, &wps_register_info))
            {
                ret = JNI_OK;
            }
        }
    }
    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natCancelWpsRegistration(_in_ NatEnv *env, _in_ jclass thisClass,jint _in_ jDeviceHandle)
{
    jint ret = JNI_ERROR;

    if (OK == ENGAPIWifiCancelWpsRegistration( (UBYTE) jDeviceHandle))
    {
        ret = JNI_OK;
    }
    return ret;
}

NATEXPORT jbyteArray NATCALL NATWIFI_natGetWpsGeneratedPasswd(_in_ NatEnv *env, _in_ jclass thisClass,_in_ jint jDeviceHandle)
{
    UBYTE device_passwd[WIFI_WPS_MAX_DEVICE_PWD_LENGTH] = {0};
    jbyteArray jDevicePasswd = 0;

    if (OK == ENGAPIWifiGetWpsGeneratedPassword((UBYTE) jDeviceHandle, device_passwd))
    {
        jDevicePasswd = JavaByteArrayFromCDataArray(env,device_passwd, WIFI_WPS_MAX_DEVICE_PWD_LENGTH);
    }
    return jDevicePasswd;
}

NATEXPORT jint NATCALL NATWIFI_natGetWpsConnectionInfo(_in_ NatEnv *env, _in_ jclass thisClass,_in_ jint jDeviceHandle, _out_ jobject jObjWpsConnectionInfo)
{
    WIFI_AP_CREDENTIALS wps_ap_credentials = {{{ 0 }}};
    jint ret = JNI_ERROR;

    if (0 != jObjWpsConnectionInfo)
    {
        if (OK == ENGAPIWifiGetWpsAPCredentials((UBYTE) jDeviceHandle, &wps_ap_credentials))
        {
            if (OK == SerializeWifiConnectionInfo(env, &wps_ap_credentials, jObjWpsConnectionInfo))
            {
                ret = JNI_OK;
            }
        }
    }
    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natGetMaxSignalStrength(_in_ NatEnv *env, _in_ jclass thisClass)
{
    return (jint)ENGAPIWifiGetAPSignalStrength(WIFI_MAX_SIG_STRENGTH);
}

NATEXPORT jint NATCALL NATWIFI_natGetMinSignalStrength(_in_ NatEnv *env, _in_ jclass thisClass)
{
    return (jint)ENGAPIWifiGetAPSignalStrength(WIFI_MIN_SIG_STRENGTH);
}

NATEXPORT jint NATCALL NATWIFI_natGetWifiPersistentInfo(_in_ NatEnv *env, _in_ jclass thisClass, _out_ jobject jWifiPersistentInfo)
{
    jint ret = JNI_ERROR;
    STATUS status = ERROR;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{ 0 }};
    WIFI_AP_CREDENTIALS ap_credentials = {{{ 0 }}};
    USHORT wifi_info_index = 0;

    if (0 != jWifiPersistentInfo)
    {
        status = ENGAPIWifiGetPersistentInfo(&wifi_persistent_info,wifi_info_index);
        if (OK == status)
        {
            /*Filling ap_credentials from persistent info*/
            if (OK == ENGAPIWifiGetAPCredentialsFromPersistentInfo(&wifi_persistent_info, &ap_credentials))
            {
                /*Serialize persistentInfo using ap_credentials info*/
                if (OK == SerializeWifiPersistentInfo(env, &ap_credentials, &wifi_persistent_info, jWifiPersistentInfo))
                {
                    ret = JNI_OK;
                }
            }
        }else if (DEFAULT_WIFI_PERSISTENT_INFO == status)
        {
            ret = (jint)status;
        }
    }
    return ret;
}

NATEXPORT jint NATCALL NATWIFI_natGetAccessPointInformation(_in_ NatEnv *env, _in_ jclass thisClass,_in_ jint jDeviceHandle, _in_ jbyteArray jMACAddr, _out_ jobject jObjAccessPointInfo)
{
    jint ret = JNI_ERROR;
    WIFI_GET_AP_INFO_EX wifi_ap_info = {{ 0 }};

    if ((jMACAddr != 0) && (jObjAccessPointInfo != 0))
    {
        JavaByteArrayToCUBYTEArray(env, jMACAddr, wifi_ap_info.mac_addr, WIFI_MAC_ADDR_MAX_LENGTH);
        if (OK == ENGAPIWifiGetAccessPointInfo((int)jDeviceHandle,&wifi_ap_info))
        {
            if ( OK == SerializeWifiAccessPointInfo(env,&wifi_ap_info.ap_info_ex,jObjAccessPointInfo))
            {
                ret = JNI_OK;
            }
        }
    }
    return ret;
}

NATEXPORT jboolean NATCALL NATWIFI_natGetConnectionStatus(_in_ NatEnv *env, _in_ jclass thisClass)
{
    return (jboolean)ENGAPIWifiIsConnected();
}

NATEXPORT jint NATCALL NATWIFI_natGetPowerMode(_in_ NatEnv *env, _in_ jclass thisClass)
{
    return (jint)ENGAPIWifiGetPowerMode();
}

NATEXPORT jint NATCALL NATWIFI_natGetWifiTimeOut(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jint timeoutType)
{
    return (jint)ENGAPIWifiGetTimeOutValues(timeoutType);
}

NATEXPORT jint NATCALL NATWIFI_natGetWifiDeviceHandle(_in_ NatEnv *env, _in_ jclass thisClass)
{
    jint jDeviceHandle = -1;
    UBYTE device_handle = INVALID_WIFI_DEVICE_HANDLE;

    device_handle= ENGAPIWifiGetWifiDeviceHandle();
    if ( INVALID_WIFI_DEVICE_HANDLE != device_handle)
    {
        jDeviceHandle = (jint)device_handle;
    }
    return jDeviceHandle;
}

NATEXPORT jint NATCALL NATWIFI_natGetWifiOperatingMode(_in_ NatEnv *env, _in_ jclass thisClass)
{
    return (jint)ENGAPIWifiGetOperatingMode();
}

NATEXPORT jstring NATCALL NATWIFI_natGetWifiRegulatoryDomain(_in_ NatEnv *env, _in_ jclass thisClass)
{
    jstring jRegulatoryDomainString = 0;
    UBYTE wifi_domain[WIFI_REGULATORY_DOMAIN_MAX_LENGTH];

    if ( env != NULL)
    {
        memset(wifi_domain, 0x00, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
        if (OK == ENGAPIWifiGetWifiRegulatoryDomain(&wifi_domain))
        {
            jRegulatoryDomainString = JavaStringFromCByteArray(env, &wifi_domain);
        }

    }
    return jRegulatoryDomainString;
}

NATEXPORT jstring NATCALL NATWIFI_natGetCountryCode(_in_ NatEnv *env, _in_ jclass thisClass)
{
    jstring jCountryCodeString = 0;
    COUNTRY_CODE country_code;

    if ( env != NULL)
    {
        memset(&country_code, 0x00, sizeof(COUNTRY_CODE));
        if (OK == ENGAPIWifiGetCountryCode(&country_code))
        {
            jCountryCodeString = JavaStringFromCByteArray(env, &country_code);
        }

    }
    return jCountryCodeString;
}


NATEXPORT void NATCALL NATWIFI_natEnableWifi(_in_ NatEnv *env, _in_ jclass thisClass, jboolean wifiEnable)
{
    if ( env != NULL)
    {
        ENGAPIWifiSetMode(wifiEnable);
    }
}

NATEXPORT jboolean NATCALL NATWIFI_natIsWifiEnabled(_in_ NatEnv *env, _in_ jclass thisClass)
{
    return (jboolean)ENGAPIWifiGetMode();
}

void com_nds_core_wifi_shutdown(void)
{
    ENGAPIWifiRegisterStatusHandler(NULL);
    if (0 != f_WifiStatusCallBkObj)
    {
        NAT_CLEAR_PERSIST_OBJECT(gEnv, f_WifiStatusCallBkObj);
        f_WifiStatusCallBkObj  = 0;
    }
    f_WifiStatusCallBkMethod = NULL;
    gEnv = NULL;
}

/*********************************Static functions**********************************************************/

/* callback function for Wifi status */
static void NotifyJava_WifiStatus(_in_ ULONG device_handle, _in_ ULONG event_type, _in_ ULONG event_status)
{
    if ( 0 != f_WifiStatusCallBkObj)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, f_WifiStatusCallBkMethod, f_WifiStatusCallBkObj,
                                0, 3, (jint)device_handle, (jint)event_type, (jint)event_status);
    }
}

static STATUS SerializeWpsInfo(_in_ NatEnv *env, _in_ WIFI_WPS_INFO *wps_info, _in_out_ jobject jObjWpsInfo)
{
    STATUS status = ERROR;
    JNI_WIFI_WPS_INFO_OBJREF jni_wifi_wps_info = NULLVAL;
    jbyteArray jTempByteArray = 0;

    if ((0 != jObjWpsInfo) && ( NULL != wps_info))
    {
        jni_wifi_wps_info = (JNI_WIFI_WPS_INFO_OBJREF)NAT_GET_OBJREF(env,jObjWpsInfo);
        if (NULLVAL != jni_wifi_wps_info)
        {
            NAT_SET_INT(env, jni_wifi_wps_info, wpsState, wps_info->wps_state);
            NAT_SET_INT(env, jni_wifi_wps_info, isAPLocked,wps_info->ap_locked_status);
            NAT_SET_INT(env, jni_wifi_wps_info, isRegistrarActive, wps_info->registrar_active_status);
            /*check if registrar info is available or not.*/
            if (wps_info->registrar_active_status)
            {
                jTempByteArray = JavaByteArrayFromCDataArray(env,(UBYTE*) wps_info->wps_registrar.uuid, WIFI_UUID_MAX_LENGTH);
                jni_wifi_wps_info = (JNI_WIFI_WPS_INFO_OBJREF)NAT_GET_OBJREF(env,jObjWpsInfo);
                if (NULLVAL != jni_wifi_wps_info)
                {
                    NAT_SET_OBJECT(env, jni_wifi_wps_info, uuID, "[B", jTempByteArray);
                    NAT_SET_INT(env, jni_wifi_wps_info, hasUUID, wps_info->wps_registrar.is_uuid);
                    NAT_SET_INT(env, jni_wifi_wps_info, wpsDeviceConfigMethod, wps_info->wps_registrar.wps_config_method);
                    NAT_SET_INT(env, jni_wifi_wps_info, wpsDevicePasswordType, wps_info->wps_registrar.wps_device_password_type);
                    NAT_SET_INT(env, jni_wifi_wps_info, rfBands, wps_info->wps_registrar.rf_bands);
                }
            }
            status = OK;
        }
    }
    return status;
}

static STATUS SerializeWifiAccessPointInfo(_in_ NatEnv *env, _in_ WIFI_AP_INFO_EX *ap_info, _in_out_ jobject jObjWifiAccessPointInfo)
{
    STATUS status = ERROR;
    JNI_WIFI_AP_INFO_OBJREF jni_wifi_ap_info = NULLVAL;
    JNI_WIFI_ENCRYPTION_OBJREF jni_wifi_encryption = NULLVAL;
    jobjectArray tempObjArray = 0;
    USHORT arr_index = 0;
    u16 length = 0;

    if ((NULL != env) &&(jObjWifiAccessPointInfo != 0) && (NULL != ap_info))
    {
        jni_wifi_ap_info = (JNI_WIFI_AP_INFO_OBJREF)NAT_GET_OBJREF(env,jObjWifiAccessPointInfo);
        if (NULLVAL != jni_wifi_ap_info)
        {
            NAT_SET_INT(env, jni_wifi_ap_info, operatingMode, ap_info->operating_mode);
            NAT_SET_BOOLEAN(env, jni_wifi_ap_info, hasWpsInfo, ap_info->valid_wps_info);
            NAT_SET_INT(env, jni_wifi_ap_info, signalStrength, ap_info->rx_signal_strength);
            NAT_SET_INT(env, jni_wifi_ap_info, standards, ap_info->standards);
            NAT_SET_INT(env, jni_wifi_ap_info, jChannelNumber, ap_info->primary_channel);
            /*Check if wps info is available.If not jWpsInfo object will be empty*/
            if (ap_info->valid_wps_info)
            {
                status = SerializeWpsInfo(env, &ap_info->wps_info,
                    NAT_GET_OBJECT(env, jni_wifi_ap_info, wpsInfo, "Lcom/nds/core/wifi/WifiWpsInfo;"));
                if (OK != status)
                {
                    NAT_SET_OBJECT(env, jni_wifi_ap_info, wpsInfo, "Lcom/nds/core/wifi/WifiWpsInfo;", (jobject)0);
                }
            }
            jni_wifi_ap_info = (JNI_WIFI_AP_INFO_OBJREF)NAT_GET_OBJREF(env,jObjWifiAccessPointInfo);
            if (NULLVAL != jni_wifi_ap_info)
            {
                 /*fill encryption information*/
                 tempObjArray = (jobjectArray)NAT_GET_OBJECT(env, jni_wifi_ap_info, encryptions, "[Lcom/nds/core/wifi/WifiEncryption;");
                 if (0 != tempObjArray)
                 {
                     length = NAT_GET_ARRAY_LEN(env, tempObjArray);
                     for (arr_index = 0; arr_index < length; arr_index++)
                     {
                         jni_wifi_encryption = (JNI_WIFI_ENCRYPTION_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECTARRAY_ELEMENT(env, tempObjArray, arr_index));
                         if (NULLVAL != jni_wifi_encryption)
                         {
                            NAT_SET_INT(env, jni_wifi_encryption, authenticationSuite, ap_info->encryptions[arr_index].authentication_suite);
                            NAT_SET_INT(env, jni_wifi_encryption, encryption, ap_info->encryptions[arr_index].encryption);
                            NAT_SET_INT(env, jni_wifi_encryption, groupCiphers, ap_info->encryptions[arr_index].group_ciphers);
                            NAT_SET_INT(env, jni_wifi_encryption, pairwiseCiphers, ap_info->encryptions[arr_index].pairwise_ciphers);
                         }
                     }
                 }
                 status = OK;
             }
        }
    }
    return status;
}

static STATUS SerializeWifiAccessPoint(_in_ NatEnv *env, _in_ WIFI_AP_SCAN_INFO_EX *scan_info, _out_ jobject jObjWifiAccessPoint)
{
   STATUS status = ERROR;
   JNI_WIFI_ACCESS_POINT_OBJREF jni_wifi_ap = NULLVAL;
   jstring jTempString = 0;
   jbyteArray jTempMacAddr = 0;

   if ((NULL != scan_info) && (0 != jObjWifiAccessPoint))
   {
        jTempString = JavaStringFromCByteArray(env, scan_info->ap.access_point_name);
        jTempString = NAT_SET_PERSIST_OBJECT(env,jTempString);
        jTempMacAddr = JavaByteArrayFromCDataArray(env, scan_info->ap.mac_address,
            WIFI_MAC_ADDR_MAX_LENGTH);
        jni_wifi_ap = (JNI_WIFI_ACCESS_POINT_OBJREF)NAT_GET_OBJREF(env,jObjWifiAccessPoint);
        if (NULLVAL != jni_wifi_ap)
        {
            NAT_SET_OBJECT(env,jni_wifi_ap,apName,"Ljava/lang/String;",jTempString);
            NAT_SET_OBJECT(env, jni_wifi_ap, macAddr, "[B", jTempMacAddr);
        }
        NAT_CLEAR_PERSIST_OBJECT(env,jTempString);
        status = OK;
   }
   return status;
}

static STATUS
    DeSerializeWifiConnectionInfo(_in_ NatEnv *env, _in_ jobject jObjWifiConnectInfo,
       _out_ WIFI_CONNECTION_INFO *connection_info)
{
    STATUS status = ERROR;
    JNI_WIFI_CONNECTION_INFO_OBJREF jni_wifi_connect_info = NULLVAL;
    JNI_WIFI_ACCESS_POINT_OBJREF jni_access_point = NULLVAL;
    USHORT length = 0;

    if ((jObjWifiConnectInfo != 0) && (NULL != connection_info))
    {
        jni_wifi_connect_info = (JNI_WIFI_CONNECTION_INFO_OBJREF)NAT_GET_OBJREF(env, jObjWifiConnectInfo);
        if (NULLVAL != jni_wifi_connect_info)
        {

            connection_info->encryption_info.encryption_type =
                (UBYTE)NAT_GET_INT(env, jni_wifi_connect_info, encryptionType);
            if ((0 == NAT_GET_OBJECT(env, jni_wifi_connect_info, key, "[B")) &&
                    !((connection_info->encryption_info.encryption_type == WIFI_ENCRYPTION_NONE)
                || (connection_info->encryption_info.encryption_type == WIFI_ENCRYPTION_UNDEF)))
            {
                return ERROR;
            }
            switch (connection_info->encryption_info.encryption_type)
            {
            case WIFI_ENCRYPTION_NONE:
            case WIFI_ENCRYPTION_UNSUPPORTED:
            case WIFI_ENCRYPTION_UNDEF:
                status = OK;
                break;

            case WIFI_ENCRYPTION_WEP64:
                connection_info->encryption_info.encryption.wifi_wep64.auth_alg =
                    (UBYTE)NAT_GET_INT(env, jni_wifi_connect_info, authenticationAlg);
                JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env,
                    jni_wifi_connect_info, key, "[B"), connection_info->encryption_info.encryption.wifi_wep64.key, WIFI_WEP64_KEY_MAX_LENGTH);
                status = OK;
                break;

            case WIFI_ENCRYPTION_WEP128:
                connection_info->encryption_info.encryption.wifi_wep128.auth_alg =
                    (UBYTE)NAT_GET_INT(env, jni_wifi_connect_info, authenticationAlg);
                JavaByteArrayToCUBYTEArray(env,
                    NAT_GET_OBJECT(env, jni_wifi_connect_info, key, "[B"),
                    connection_info->encryption_info.encryption.wifi_wep128.key, WIFI_WEP128_KEY_MAX_LENGTH);
                status = OK;
                break;

            case WIFI_ENCRYPTION_WPA:
            case WIFI_ENCRYPTION_WPA2:
            case WIFI_ENCRYPTION_WPA2_MIXED:
				connection_info->encryption_info.encryption.wifi_wpa.is_ascii = NAT_GET_BOOLEAN(env, jni_wifi_connect_info, isAscii);

                if (connection_info->encryption_info.encryption.wifi_wpa.is_ascii)
                {
                    length = NAT_GET_ARRAY_LEN(env,NAT_GET_OBJECT(env, jni_wifi_connect_info, key, "[B"));

                    if ((length > 0) && (length <= WIFI_WPA_ASCII_KEY_MAX_LENGTH))
                    {
                        connection_info->encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.length = length;
                        JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_wifi_connect_info, key,
                            "[B"), connection_info->encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase,
                            length);
                    }
                }
                else
                {
                    JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_wifi_connect_info, key,
                        "[B"), connection_info->encryption_info.encryption.wifi_wpa.wpa_select.pre_shared_key,
                        WIFI_WPA_KEY_MAX_LENGTH);
                }
                status = OK;
                break;

            default:
                status = ERROR;
                break;
            }
            if (OK == status)
            {
                /*fill access point info if valid encryption type is provided*/
                jni_access_point = (JNI_WIFI_ACCESS_POINT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jni_wifi_connect_info, ap, "Lcom/nds/core/wifi/WifiAccessPoint;"));
                if (NULLVAL != jni_access_point)
                {
                    JavaStringToCDataArray(env, NAT_GET_OBJECT(env, jni_access_point, apName, "Ljava/lang/String;"),connection_info->wifi_ap.access_point_name,WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
                    JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_access_point, macAddr, "[B"), connection_info->wifi_ap.mac_address, WIFI_MAC_ADDR_MAX_LENGTH);
                }
            }
        }
    }
    return status;
}

static STATUS DeSerializeWpsRegistrationInfo(_in_ NatEnv *env, _in_ jobject jObjWpsRegisterInfo,
        _in_ jlong jTimeOut, _out_ WIFI_WPS_REGISTER_INFO *wps_register_info)
{
    STATUS status = ERROR;
    USHORT length = 0;
    JNI_WIFI_WPS_REG_INFO_OBJREF jni_wps_register_info = NULLVAL;
    jbyteArray jDevicePasswd = 0;

    if ((0 != jObjWpsRegisterInfo) && (NULL != wps_register_info))
    {
        jni_wps_register_info = (JNI_WIFI_WPS_REG_INFO_OBJREF)NAT_GET_OBJREF(env, jObjWpsRegisterInfo);

        if (NULLVAL != jni_wps_register_info)
        {
            JavaStringToCDataArray(env, NAT_GET_OBJECT(env, jni_wps_register_info, uuid, "Ljava/lang/String;"),wps_register_info->uuid,WIFI_UUID_MAX_LENGTH);
            wps_register_info->config_method = (USHORT)NAT_GET_INT(env, jni_wps_register_info, configMethod);
            if (WIFI_WPS_CONFIG_PUSH_BUTTON == wps_register_info->config_method )
            {
                length = 0;
            }
            else
            {
                jDevicePasswd = NAT_GET_OBJECT(env, jni_wps_register_info, devicePassword, "[B");
                if (0 != jDevicePasswd)
                {
                    length = NAT_GET_ARRAY_LEN(env, jDevicePasswd);
                    wps_register_info->device_password_length = length;
                    JavaByteArrayToCUBYTEArray(env, jDevicePasswd, wps_register_info->device_password, length);
                }
            }
            wps_register_info->device_password_type = (USHORT)NAT_GET_INT(env, jni_wps_register_info, devicePasswordType);
            wps_register_info->time_out_value = (ULONG)NAT_GET_LONG_LO(jTimeOut);
            status = OK;
        }
    }
    return status;
}

static STATUS SerializeWifiConnectionInfo(_in_ NatEnv *env, _in_ WIFI_AP_CREDENTIALS *wps_ap_credentials, _out_ jobject jObjWpsConnectionInfo)
{
    STATUS status = ERROR;
    JNI_WIFI_CONNECTION_INFO_OBJREF jni_wifi_connect_info = NULLVAL;
    JNI_WIFI_ACCESS_POINT_OBJREF jni_access_point = NULLVAL;
    UBYTE *wpa_key = NULL;
    jbyteArray jTempByteArray = 0;
    jstring jTempString = 0;
    UBYTE key_length = 0;

    if ( (wps_ap_credentials == NULL)||(jObjWpsConnectionInfo == 0) || ( env == NULL) )
    {
        return status;
    }

    jTempString = JavaStringFromCDataArray(env, wps_ap_credentials->ap.access_point_name,WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
    jTempString = NAT_SET_PERSIST_OBJECT(env,jTempString);
    jTempByteArray = JavaByteArrayFromCDataArray(env, (UBYTE*)wps_ap_credentials->ap.mac_address, WIFI_MAC_ADDR_MAX_LENGTH);
    jni_wifi_connect_info = (JNI_WIFI_CONNECTION_INFO_OBJREF)NAT_GET_OBJREF(env, jObjWpsConnectionInfo);
    if (NULLVAL != jni_wifi_connect_info)
    {
        jni_access_point = (JNI_WIFI_ACCESS_POINT_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_wifi_connect_info, ap, "Lcom/nds/core/wifi/WifiAccessPoint;"));
        if (NULLVAL != jni_access_point)
        {
            NAT_SET_OBJECT(env, jni_access_point, macAddr, "[B", jTempByteArray);
            NAT_SET_OBJECT(env,jni_access_point,apName,"Ljava/lang/String;",jTempString);
        }
        NAT_SET_INT(env, jni_wifi_connect_info, encryptionType, wps_ap_credentials->ap_connect.encryption_type);
        switch (wps_ap_credentials->ap_connect.encryption_type)
        {
        case WIFI_ENCRYPTION_NONE:
        case WIFI_ENCRYPTION_UNSUPPORTED:
        case WIFI_ENCRYPTION_UNDEF:
            status = OK;
            break;

        case WIFI_ENCRYPTION_WEP64:
            NAT_SET_INT(env, jni_wifi_connect_info, authenticationAlg, wps_ap_credentials->ap_connect.encryption.wifi_wep64.auth_alg);
            jTempByteArray = 0;
            jTempByteArray = JavaByteArrayFromCDataArray(env, wps_ap_credentials->ap_connect.encryption.wifi_wep64.key, WIFI_WEP64_KEY_MAX_LENGTH);
            jni_wifi_connect_info = (JNI_WIFI_CONNECTION_INFO_OBJREF)NAT_GET_OBJREF(env, jObjWpsConnectionInfo);
            if (NULLVAL != jni_wifi_connect_info)
            {
                NAT_SET_OBJECT(env, jni_wifi_connect_info, key, "[B", jTempByteArray);
            }
            status = OK;
            break;

        case WIFI_ENCRYPTION_WEP128:
            NAT_SET_INT(env, jni_wifi_connect_info, authenticationAlg, wps_ap_credentials->ap_connect.encryption.wifi_wep128.auth_alg);
            jTempByteArray = 0;
            jTempByteArray = JavaByteArrayFromCDataArray(env, wps_ap_credentials->ap_connect.encryption.wifi_wep128.key, WIFI_WEP128_KEY_MAX_LENGTH);
            jni_wifi_connect_info = (JNI_WIFI_CONNECTION_INFO_OBJREF)NAT_GET_OBJREF(env, jObjWpsConnectionInfo);
            if (NULLVAL != jni_wifi_connect_info)
            {
                NAT_SET_OBJECT(env, jni_wifi_connect_info, key, "[B", jTempByteArray);
            }
            status = OK;
            break;

        case WIFI_ENCRYPTION_WPA:
        case WIFI_ENCRYPTION_WPA2:
        case WIFI_ENCRYPTION_WPA2_MIXED:
			NAT_SET_BOOLEAN(env, jni_wifi_connect_info, isAscii, wps_ap_credentials->ap_connect.encryption.wifi_wpa.is_ascii);

            jTempByteArray = 0;
            if (wps_ap_credentials->ap_connect.encryption.wifi_wpa.is_ascii)
            {
                wpa_key = wps_ap_credentials->ap_connect.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase;
                key_length = wps_ap_credentials->ap_connect.encryption.wifi_wpa.wpa_select.pass_phrase.length;
                if ((key_length > 0) && (key_length <= WIFI_WPA_ASCII_KEY_MAX_LENGTH))
                {
                    jTempByteArray = JavaByteArrayFromCDataArray(env, wpa_key, key_length);
                }
            }
            else
            {
                wpa_key = wps_ap_credentials->ap_connect.encryption.wifi_wpa.wpa_select.pre_shared_key;
                jTempByteArray = JavaByteArrayFromCDataArray(env, wpa_key, WIFI_WPA_KEY_MAX_LENGTH);
            }

            jni_wifi_connect_info = (JNI_WIFI_CONNECTION_INFO_OBJREF)NAT_GET_OBJREF(env, jObjWpsConnectionInfo);
            if (NULLVAL != jni_wifi_connect_info)
            {
                NAT_SET_OBJECT(env, jni_wifi_connect_info, key, "[B", jTempByteArray);
            }
            status = OK;
            break;

        default:
            status = ERROR;
            break;
        }
    }
   NAT_CLEAR_PERSIST_OBJECT(env,jTempString);
   return status;
}

static STATUS SerializeWifiPersistentInfo(_in_ NatEnv *env,_in_ WIFI_AP_CREDENTIALS *ap_credentials, _in_ WIFI_PERSISTENT_INFO *persistent_info, _out_ jobject jWifiPersistentinfo)
{
    STATUS status = ERROR;
    JNI_WIFI_PERSISTENT_INFO_OBJREF jni_wifi_persistent_info = NULLVAL;
    jobject jConnectionInfo = 0;

    if ((env != NULL)&&(persistent_info != NULL) && (jWifiPersistentinfo != 0))
    {
        jni_wifi_persistent_info = (JNI_WIFI_PERSISTENT_INFO_OBJREF)NAT_GET_OBJREF(env, jWifiPersistentinfo);
        if (jni_wifi_persistent_info != NULLVAL)
        {
            jConnectionInfo = NAT_GET_OBJECT(env, jni_wifi_persistent_info, connectionInfo, "Lcom/nds/core/wifi/WifiConnectionInfo;");
            if (jConnectionInfo != 0)
            {
                SerializeWifiConnectionInfo(env, ap_credentials, jConnectionInfo);
            }
            jni_wifi_persistent_info = (JNI_WIFI_PERSISTENT_INFO_OBJREF)NAT_GET_OBJREF(env, jWifiPersistentinfo);
            if (jni_wifi_persistent_info != NULLVAL)
            {
                NAT_SET_INT(env, jni_wifi_persistent_info, connectionType, persistent_info->connection_type);
                NAT_SET_INT(env, jni_wifi_persistent_info, operatingMode, persistent_info->operating_mode);
                NAT_SET_INT(env, jni_wifi_persistent_info, isWifiEnable, persistent_info->wifi_enable);
                status = OK;
            }
        }
    }
    return status;
}

static STATUS DeSerializeAccessPointFilter(_in_ NatEnv *env, _in_ jobject jAPFilter,
    _out_ USHORT *filter_mask)
{
    STATUS status = ERROR;
    JNI_WIFI_AP_FILTER_OBJREF jni_ap_filter = NULLVAL;

    if (NULL == filter_mask)
    {
        return status;
    }

    jni_ap_filter = (JNI_WIFI_AP_FILTER_OBJREF) NAT_GET_OBJREF(env, jAPFilter);

    if (NULLVAL != jni_ap_filter)
    {
        *filter_mask = (USHORT) NAT_GET_INT(env, jni_ap_filter, ssidMask);
        status = OK;
    }

    return status;
}

static STATUS GetScannedAPListCount(_in_ UBYTE device_handle, _in_ USHORT filter_mask, _out_ ULONG *size)
{
    STATUS status = ERROR;
    WIFI_SCAN_INFO_EX wifi_scan_info = {0,0,NULL};
    WIFI_AP_SCAN_INFO_EX ap_scan_info = {{{0}}};
    ULONG scan_count = 0;
    ULONG list_index = 0;
    ULONG new_list_size = 0;
    ULONG new_list_index = 0;
    BOOLEAN ignore_ssid = FALSE;

    status = ENGAPIWifiGetScanResultCount(device_handle,&scan_count);
    if (status != OK)
    {
        return status;
    }
    f_ap_info_list = (WIFI_AP_SCAN_INFO_EX *)APIMalloc( scan_count * sizeof(WIFI_AP_SCAN_INFO_EX));
    if (NULL == f_ap_info_list)
    {
        return ERROR;
    }

    memset(f_ap_info_list,0x00,scan_count * sizeof(WIFI_AP_SCAN_INFO_EX));

    for (list_index = 0;list_index < scan_count; list_index++)
    {
        wifi_scan_info.num_scan_results = 1;
        wifi_scan_info.start_index = list_index;
        wifi_scan_info.scan_informations_ex = &ap_scan_info;
        memset(wifi_scan_info.scan_informations_ex,0x00,sizeof(WIFI_AP_SCAN_INFO_EX));
        status = ENGAPIWifiGetScanResult(device_handle, &wifi_scan_info);
        if (status != OK)
        {
            break;
        }
        ignore_ssid = FALSE;

        if (filter_mask & WIFI_REMOVE_HIDDEN_SSID_MASK)
        {
            /*NULL SSID broadcasting is being considered as Hidden SSID*/
            if (strlen((const char *)wifi_scan_info.scan_informations_ex->ap.access_point_name) == 0)
            {
                ignore_ssid = TRUE;
            }
        }

        if ((filter_mask & WIFI_REMOVE_DUPLICATE_SSID_MASK) && (!ignore_ssid))
        {
            for (new_list_index = 0; new_list_index < new_list_size; new_list_index++)
            {
                /*Comparing duplicate SSIDs and encryption types.In case of duplicates occured,
                                      SSID containing max signal strength will be given preference*/
                if (!strcmp((const char *)wifi_scan_info.scan_informations_ex->ap.access_point_name, (const char *)f_ap_info_list[new_list_index].ap.access_point_name)
                    && (wifi_scan_info.scan_informations_ex->ap_info_ex.encryptions[0].encryption == f_ap_info_list[new_list_index].ap_info_ex.encryptions[0].encryption))
                {
                    if (wifi_scan_info.scan_informations_ex->ap_info_ex.rx_signal_strength > f_ap_info_list[new_list_index].ap_info_ex.rx_signal_strength)
                    {
                        /*Override the structure with the updated information*/
                        memcpy(&f_ap_info_list[new_list_index],wifi_scan_info.scan_informations_ex,sizeof(WIFI_AP_SCAN_INFO_EX));
                    }
                    ignore_ssid = TRUE;
                    break;
                }
            }
        }
        if (!ignore_ssid)
        {
            memcpy(&f_ap_info_list[new_list_size],wifi_scan_info.scan_informations_ex,sizeof(WIFI_AP_SCAN_INFO_EX));
            new_list_size++;
        }

    }
    *size = new_list_size;
    if ((OK != status) || (*size == 0))
    {
        APIFree(f_ap_info_list);
        f_ap_info_list = NULL;
    }

    return status;
}
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT*/

