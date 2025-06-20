/******************************************************************************
* Copyright (c) 2JNI_OK11 : NDS - News Digital Systems *
* *
* P R O P R I E T A R Y C O N F I D E N T I A L *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. *
* without whose prior written permission its contents must not be published, *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
* *
* Project Name :       GPRS support on  STB
* Task/Module Name :   Native part of GPRS Module
* File Name :          natgprs.c
* Author :             Akil R
* Originated :
* Description :        This module deals with gprs native APIs exposed
*                                            to java
******************************************************************************/
/* System common headers */
#include "type.h"

#ifdef FEATURE_GPRS_PROXIMITY
/* Std includes */
#include "xtv1_037.h"
/* Middleware specific headers */
#include "apitype.h"
#include "apidev.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "memcfg.h"
#include "transportstream.h"
#include "storage.h"
#include "gprs.h"

/* VMEngine specific headers */
#include "nat.h"
#include "vm_defs.h"
#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"
#include "natutil.h"
#include "natgprs.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params) EPGE_GPRS_DBG(params)
#else
#define EPGE_DBG(params)
#endif

/* GPRS status event callback members */
static jobject f_GPRSStatusCallBkObj = 0; /* The Java listener object ID */
static NAT_METHOD f_GPRSStatusCallBkMethod = NULLVAL; /* The method pointer of the Java listener */
static NatEnv* gEnv = NULLVAL;

/************************** Static functions declaration ****************************/
static void NotifyJava_GPRSStatus(_in_ ULONG event_status);
static STATUS SerializeGPRSBaseStationInfo(_in_ NatEnv* env, _in_ GPRS_STATION_PROPERTIES *bs_info, _out_ jobject jObjBaseStationInfo);
static STATUS SerializeGPRSDiagnostics(_in_ NatEnv* env, _in_ GPRS_DIAGNOSTICS *gprs_diagnostics,_out_ jobject jObjGPRSDiagnostics);
static STATUS SerialiseRemoteServerInfo(_in_ NatEnv* env, _in_ IP_SETTING_PARAMS* ip_settings_param, _out_ JNI_REMOTE_SERVER_INFO_OBJREF jObjRemoteServerInfo);
static STATUS DeSerialiseRemoteServerInfo(_in_ NatEnv *env, _in_ jobject jObjRemoteServerInfo, _out_ IP_SETTING_PARAMS* ip_settings_param);

/************************** Functions Definition****************************/
NATEXPORT void NATCALL NATGPRS_natSetGPRSStatusCallback(_in_ NatEnv *env , _in_ jclass thisClass, jobject jGPRSStatusListener)
{
    NAT_CLASSREF clsp = NULLVAL;
    int meth_index;
    if ((NULLVAL == env) || (0 == jGPRSStatusListener))
    {
        ENGAPIRegisterGPRSStatusHandler(NULL);
        if (f_GPRSStatusCallBkObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_GPRSStatusCallBkObj);
            f_GPRSStatusCallBkObj = 0;
        }
        f_GPRSStatusCallBkMethod = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jGPRSStatusListener);
        if (NULLVAL != clsp)
        {
            f_GPRSStatusCallBkObj = jGPRSStatusListener;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_GPRSStatusCallBkMethod = NAT_GET_METHOD(env, clsp, meth_index, "gprsStatusEvent","(I)V");
            if (f_GPRSStatusCallBkObj != (jobject)0)
            {
                f_GPRSStatusCallBkObj = NAT_SET_PERSIST_OBJECT(env, f_GPRSStatusCallBkObj);
            }
            gEnv = env;
            ENGAPIRegisterGPRSStatusHandler(NotifyJava_GPRSStatus);
        }
    }
}

NATEXPORT jint NATCALL NATGPRS_natGPRSStartScan(_in_ NatEnv *env, _in_ jclass thisClass)
{
    jint jRet = JNI_ERROR;
    ULONG reason_code = REASON_CODE_NONE;

    if (OK == ENGAPIGPRSStartScan(&reason_code))
    {
        jRet = JNI_OK;
    }
    else
    {
        jRet = (jint)reason_code;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATGPRS_natGetBaseStationCount(_in_ NatEnv *env, _in_ jclass thisClass)
{
    UBYTE list_count = 0;

    if (OK != ENGAPIGPRSGetBaseStationListCount(&list_count))
    {
        list_count = 0;
    }
    return (jint)list_count;
}


NATEXPORT jint NATCALL NATGPRS_natGetBaseStationList(_in_ NatEnv *env, _in_ jclass thisClass, _out_ jobjectArray jObjBaseStationInfoArray, _in_ jint jSize)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    UBYTE list_index = 0;
    UBYTE result_count = 0;
    GPRS_STATION_PROPERTIES *gprs_station_properties = NULL;

    if ((0 != jObjBaseStationInfoArray) && (jSize > 0))
    {
        gprs_station_properties = (GPRS_STATION_PROPERTIES*)APIMalloc((UBYTE)jSize * sizeof(GPRS_STATION_PROPERTIES));

        if (NULL == gprs_station_properties)
        {
            EPGE_ERROR_DBG(("NATGPRS_natGetBaseStationList() <Malloc failed for the size> size =[%d]", (UBYTE)jSize));
            jRet = (jint)REASON_CODE_MEMORY_UNAVAILABLE;
            return jRet;
        }
        else
        {
            status = ENGAPIGPRSGetBaseStationList((UBYTE)jSize, &result_count, gprs_station_properties);

            if (OK == status)
            {
                jSize = (jSize > result_count) ? result_count : jSize;
                
                for (list_index = 0; list_index < jSize; list_index++)
                {
                    status |= SerializeGPRSBaseStationInfo(env, &gprs_station_properties[list_index], NAT_GET_OBJECTARRAY_ELEMENT(env, jObjBaseStationInfoArray, list_index));
                    if (ERROR == status)
                    {
                        jRet = (jint)REASON_CODE_BASE_STATION_LIST_CREATION_FAILED;
                        break;
                    }
                }
            }
            if (OK == status)
            {
                jRet = JNI_OK;
            }
            APIFree(gprs_station_properties);
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATGPRS_natCommitBaseStationList(_in_ NatEnv *env, _in_ jclass thisClass)
{
    jint retVal = JNI_ERROR;
    ULONG reason_code = REASON_CODE_NONE;

    if (OK == ENGAPIGPRSCommitStationList(&reason_code))
    {
        retVal = JNI_OK;
    }
    else
    {
        retVal = (jint)reason_code;
    }
    return retVal;
}

NATEXPORT jint NATCALL NATGPRS_natSetRemoteServerInfo(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jobject jObjRemoteServerInfo)
{
    jint retVal =   JNI_ERROR;
    STATUS status = ERROR;
    IP_SETTING_PARAMS ip_settings_param = {0};

    if (0 != jObjRemoteServerInfo)
    {
        status = DeSerialiseRemoteServerInfo(env, jObjRemoteServerInfo, &ip_settings_param);
        if (OK == status)
        {
            /* Set Remote Server Information */
            status = ENGAPIGPRSSetRemoteServerInfo(&ip_settings_param);

            if (OK == status )
            {
                retVal = JNI_OK;
            }
        }
    }
    return retVal;
}

NATEXPORT jint NATCALL NATGPRS_natGetRemoteServerInfo(_in_ NatEnv *env, _in_ jclass thisClass, _out_ jobject jObjRemoteServerInfo)
{
    jint retVal = JNI_ERROR;
    STATUS status = ERROR;
    IP_SETTING_PARAMS ip_settings_param =  {0};

    if (0 != jObjRemoteServerInfo)
    {
        /* Get Remote Server Information */
        status = ENGAPIGPRSGetRemoteServerInfo(&ip_settings_param);

        if (OK == status)
        {
            status = SerialiseRemoteServerInfo(env, &ip_settings_param,(JNI_REMOTE_SERVER_INFO_OBJREF) NAT_GET_OBJREF(env, jObjRemoteServerInfo));

            if (OK == status)
            {
                retVal = JNI_OK;
            }
        }
    }
    return retVal;
}

NATEXPORT jint NATCALL NATGPRS_natGetGPRSDiagnostics(_in_ NatEnv *env, _in_ jclass thisClass, _out_ jobject jObjGPRSDiagnostics)
{
    jint retVal= JNI_ERROR;
    STATUS status = ERROR;
    GPRS_DIAGNOSTICS gprs_diagnostics = {0};
    JNI_GPRS_DIAGNOSTICS_OBJREF jni_gprs_diagnostics = NULLVAL;

    if (0 != jObjGPRSDiagnostics)
    {
        jni_gprs_diagnostics = (JNI_GPRS_DIAGNOSTICS_OBJREF)NAT_GET_OBJREF(env, jObjGPRSDiagnostics);

        if (NULLVAL != jni_gprs_diagnostics)
        {
            status = ENGAPIGetGPRSDiagnostics(&gprs_diagnostics);

            if (OK == status)
            {
                status = SerializeGPRSDiagnostics(env, &gprs_diagnostics, jObjGPRSDiagnostics);

                if (OK == status)
                {
                    retVal = JNI_OK;
                }
            }
        }
    }
    return retVal;
}

void com_nds_core_epg_gprs_shutdown()
{
    ENGAPIRegisterGPRSStatusHandler(NULL);

    if (f_GPRSStatusCallBkObj != 0)
    {
        NAT_CLEAR_PERSIST_OBJECT(gEnv, f_GPRSStatusCallBkObj);
        f_GPRSStatusCallBkObj = 0;
    }
    f_GPRSStatusCallBkMethod = NULLVAL;
    gEnv = NULL;
}

/*********************************Static functions Definitions**********************************************************/

/* callback function for GPRS status */
static void NotifyJava_GPRSStatus(_in_ ULONG event_status)
{
    i32 ret = 0;

    if ((0 != f_GPRSStatusCallBkObj) && (NULLVAL != f_GPRSStatusCallBkMethod))
    {
        ret = CALL_VOID_METHOD_NPARAMS(gEnv, f_GPRSStatusCallBkMethod,
            f_GPRSStatusCallBkObj,
            0, /* refs mask */
            1, /* num params */
            (jint)event_status);
    }
}

static STATUS SerializeGPRSBaseStationInfo(_in_ NatEnv *env, _in_ GPRS_STATION_PROPERTIES *gprs_station_properties, _out_ jobject jObjBaseStationInfo)
{
    STATUS status = ERROR;
    JNI_BASE_STATION_INFO_OBJREF jni_bs_info = NULLVAL;

    if ((0 != jObjBaseStationInfo) && (NULL != gprs_station_properties))
    {
        jni_bs_info = (JNI_BASE_STATION_INFO_OBJREF)NAT_GET_OBJREF(env, jObjBaseStationInfo);

        if (NULLVAL != jni_bs_info)
        {
            NAT_SET_INT(env, jni_bs_info, locationAreaCode, gprs_station_properties->lac);
            NAT_SET_INT(env, jni_bs_info, mobileCountryCode,gprs_station_properties->mcc);
            NAT_SET_INT(env, jni_bs_info, cellIdentity,     gprs_station_properties->ci);
            NAT_SET_INT(env, jni_bs_info, baseStationId,    gprs_station_properties->bsic);
            NAT_SET_INT(env, jni_bs_info, signalStrength,   gprs_station_properties->signal_strength);
            NAT_SET_INT(env, jni_bs_info, mobileNWCode,     gprs_station_properties->mnc);
            status = OK;
        }
    }
    return status;
}

static STATUS SerializeGPRSDiagnostics(_in_ NatEnv* env, _in_ GPRS_DIAGNOSTICS *gprs_diagnostics,_out_ jobject jObjGPRSDiagnostics)
{
    STATUS status = ERROR;
    JNI_GPRS_DIAGNOSTICS_OBJREF jni_gprs_diagnostics = NULLVAL;

    if ((0 != jObjGPRSDiagnostics) && (NULL != gprs_diagnostics))
    {
        jni_gprs_diagnostics = (JNI_GPRS_DIAGNOSTICS_OBJREF)NAT_GET_OBJREF(env, jObjGPRSDiagnostics);

        if (NULLVAL != jni_gprs_diagnostics)
        {
            NAT_SET_INT(env, jni_gprs_diagnostics, imeiNumber,       gprs_diagnostics->imei_number);
            NAT_SET_INT(env, jni_gprs_diagnostics, swVersion,        gprs_diagnostics->gprs_sw_version);
            NAT_SET_INT(env, jni_gprs_diagnostics, gprsModuleStatus, gprs_diagnostics->gprs_module_status);
            status = OK;
        }
    }
    return status;
}

static STATUS SerialiseRemoteServerInfo(_in_ NatEnv* env, _in_ IP_SETTING_PARAMS* ip_settings_param, _out_ JNI_REMOTE_SERVER_INFO_OBJREF jObjRemoteServerInfo)
{
    STATUS  status = ERROR;

    if (NULL != ip_settings_param)
    {
        NAT_SET_INT(env, jObjRemoteServerInfo, addressType, ip_settings_param->address_type);
        if(ip_settings_param->address_type == ADDRESS_TYPE_IP_ADDRESS)
        {
            NAT_SET_INT(env, jObjRemoteServerInfo, ipVersion, ip_settings_param->address.ip_address.type);
            if (ip_settings_param->address.ip_address.type == IP_VERSION_IPV4)
            {
                NAT_SET_OBJECT(env, jObjRemoteServerInfo, address, "[B", JavaByteArrayFromCDataArray(env, (UBYTE *)&(ip_settings_param->address.ip_address.address.IPv4_Address), sizeof(ULONG)));
            }
            else if (ip_settings_param->address.ip_address.type == IP_VERSION_IPV6)
            {
                NAT_SET_OBJECT(env, jObjRemoteServerInfo, address, "[B", JavaByteArrayFromCDataArray(env, (UBYTE*)&(ip_settings_param->address.ip_address.address.IPv6_Address), IPV6_ADDRESS_LENGTH));
            }
        }
        else if (ip_settings_param->address_type == ADDRESS_TYPE_DOMAIN_NAME)
        {
            NAT_SET_OBJECT(env, jObjRemoteServerInfo, hostName, "[B", JavaByteArrayFromCDataArray(env, (UBYTE*)&(ip_settings_param->address.host_name), MAX_IP_DELIVERY_NAME_LENGTH));      
        }
        else
        {
            return status;
        }
        NAT_SET_INT(env, jObjRemoteServerInfo, portNo, ip_settings_param->port);
        status = OK;
    }
    return status;
}

static STATUS DeSerialiseRemoteServerInfo(_in_ NatEnv *env, _in_ jobject jObjRemoteServerInfo, _out_ IP_SETTING_PARAMS* ip_setting_params)
{
    STATUS  status  = ERROR;
    JNI_REMOTE_SERVER_INFO_OBJREF jni_remote_server_info = NULLVAL;
    UBYTE *temp_addr = NULL;
    jbyteArray jPhysicalAddress = 0;

    if ((NULL != ip_setting_params) && (0 != jObjRemoteServerInfo))
    {
        jni_remote_server_info = (JNI_REMOTE_SERVER_INFO_OBJREF)NAT_GET_OBJREF(env, jObjRemoteServerInfo);
        
        if (NULLVAL != jni_remote_server_info)
        {
            ip_setting_params->port =         (USHORT)NAT_GET_INT(env, jni_remote_server_info , portNo);
            ip_setting_params->address_type = (UBYTE)NAT_GET_INT(env, jni_remote_server_info, addressType);

            if (ip_setting_params->address_type == ADDRESS_TYPE_IP_ADDRESS)
            {
                ip_setting_params->address.ip_address.type = (UBYTE)NAT_GET_INT(env, jni_remote_server_info, ipVersion);
                if (ip_setting_params->address.ip_address.type == IP_VERSION_IPV4)
                {
                    jPhysicalAddress = NAT_GET_OBJECT(env, jni_remote_server_info, address, "[B");
                    temp_addr = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, jPhysicalAddress);
                    
                    if (temp_addr != NULL)
                    {
                        GET_ULONG_FROM_BYTE_ARRAY(ip_setting_params->address.ip_address.address.IPv4_Address,temp_addr);
                        status = OK;
                    }
        			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jPhysicalAddress, temp_addr);
                }
                else if (ip_setting_params->address.ip_address.type == IP_VERSION_IPV6)
                {
                    JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_remote_server_info, address, "[B"),
                        ip_setting_params->address.ip_address.address.IPv6_Address, MAX_IPV6_ADDR_LEN);
                    status = OK;
                }
                else
                {
                    EPGE_DBG(("Invalid Ip Version"));
                    status = ERROR;
                }
            }
            else if (ip_setting_params->address_type == ADDRESS_TYPE_DOMAIN_NAME)
            {
                JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_remote_server_info, hostName, "[B"),
                    ip_setting_params->address.host_name, MAX_IP_DELIVERY_NAME_LENGTH);
                status = OK;
            }
            else
            {
                EPGE_DBG(("Invalid Address Type"));
                status = ERROR;
            }
        }
    }
    return status;
}

#endif /*FEATURE_GPRS_PROXIMITY*/
