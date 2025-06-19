/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for voice recognition Module
 *  File Name           :  natvoicerecognition.c
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
/* System common headers */

#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* Middleware specific headers */
#include "apitype.h"
#include "apidev.h"
#include "api_dev_swupgrade.h"

/* VMEngine specific headers */
#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natutil.h"
#include "systemstring.h"
#include "nat.h"
#include "natdata.h"
#include "natsoftwareupdate.h"
#include "swupdate.h"
/* AppEngine specific headers */
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_SWUPDATE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/*************************** Static Variables. ********************************/

/* This list will manage all the VR sessions. */

/****************************** Static Functions ******************************/
static STATUS SerialiseUpdateIdentifier(_in_ NatEnv *env, _in_ SW_UPGRADABILTY_INFO *upgrade_info,
                                            _out_ jobject jSWUpdateIdentifier)
{
    JNI_DEV_SWUPDATE_IDENTIFIER_REF jni_swupdate_identifier = NULLVAL;
    jstring jAvailableVer = 0;
    STATUS status = ERROR;

    jni_swupdate_identifier = (JNI_DEV_SWUPDATE_IDENTIFIER_REF) NAT_GET_OBJREF(env, jSWUpdateIdentifier);

    if (NULLVAL != jni_swupdate_identifier)
    {
        NAT_SET_INT(env, jni_swupdate_identifier, updateAvailable, upgrade_info->status);
        NAT_SET_INT(env, jni_swupdate_identifier, reasoncode, upgrade_info->err_reason);

        status = OK;

        if(upgrade_info->status != SW_UPGRADABILTY_STATUS_ERROR)
        {
            jAvailableVer = JavaStringFromCByteArray(env, upgrade_info->sw_version);

            if(jAvailableVer != 0)
            {
                NAT_SET_OBJECT(env,jni_swupdate_identifier, availableVersion,"Ljava/lang/String;", jAvailableVer);
            }
            else
            {
                status = ERROR;
            }
        }

    }

    EPGE_DBG(("SerialiseUpdateIdentifier: upgrade_info: status[%d] err_reason[%d] sw_version[%s] status[%d]",
                upgrade_info->status, upgrade_info->err_reason, upgrade_info->sw_version, status));
    return status;
}

static STATUS SerialiseUpdateErrorInfo(_in_ NatEnv *env, _in_ SW_UPGRADE_STATUS_INFO *upgrade_info,
                                            _out_ jobject jSWUpdateErrorInfo)
{
    JNI_DEV_SWUPDATE_ERROR_INFO_REF jni_swupdate_error_info = NULLVAL;
    jstring jErrorDesc = 0;
    STATUS status = OK;

    jni_swupdate_error_info = (JNI_DEV_SWUPDATE_STATUS_REF) NAT_GET_OBJREF(env, jSWUpdateErrorInfo);

    if (NULLVAL != jni_swupdate_error_info)
    {
        jErrorDesc = JavaStringFromCByteArray(env, upgrade_info->error_info.error_description);
        if(jErrorDesc != 0)
        {
            NAT_SET_OBJECT(env,jni_swupdate_error_info, errorDescription,"Ljava/lang/String;", jErrorDesc);
        }
        NAT_SET_INT(env, jni_swupdate_error_info, errorReason, upgrade_info->error_info.error_reason);
        NAT_SET_INT(env, jni_swupdate_error_info, errorId, upgrade_info->error_info.error_id);
    }
    EPGE_DBG(("SerialiseUpdateErrorInfo: upgrade_info:error_description[%s] error_reason[%d] error_id[%d] status[%d]",
                    upgrade_info->error_info.error_description, upgrade_info->error_info.error_reason,
                    upgrade_info->error_info.error_id, status));
    return status;
}
static STATUS SerialiseUpdateStatus(_in_ NatEnv *env, _in_ SW_UPGRADE_STATUS_INFO *upgrade_info,
                                            _out_ jobject jSWUpdateStatus)
{
    JNI_DEV_SWUPDATE_STATUS_REF jni_swupdate_status = NULLVAL;
    STATUS status = OK;

    jni_swupdate_status = (JNI_DEV_SWUPDATE_STATUS_REF) NAT_GET_OBJREF(env, jSWUpdateStatus);
    if (NULLVAL != jni_swupdate_status)
    {
        NAT_SET_INT(env, jni_swupdate_status, status, upgrade_info->upgrade_status);
        NAT_SET_INT(env, jni_swupdate_status, state, upgrade_info->upgrade_state);
        NAT_SET_INT(env, jni_swupdate_status, percentage, upgrade_info->upgrade_percent);

        if(upgrade_info->upgrade_status == SW_UPGRADE_COMPLETION_STATUS_FAILED)
        {
            status = SerialiseUpdateErrorInfo(env, upgrade_info, NAT_GET_OBJECT(env,jni_swupdate_status,swUpdateErrorInfo,"Lcom/nds/core/softwareupdate/SoftwareUpdateErrorInfo;"));
        }
        status = OK;
    }

    EPGE_DBG(("SerialiseUpdateStatus: upgrade_info:Status[%d] State[%d] Progress[%d] status[%d]",
                    upgrade_info->upgrade_status, upgrade_info->upgrade_state,
                    upgrade_info->upgrade_percent, status));
    return status;
}

static STATUS DeSerializeSWUpdateDevice(_in_ NatEnv *env, _in_ jobject jSWUpdateDevice,
                                            _out_ SW_UPGRADE_DEVICE *device_info)
{
    JNI_DEV_SWUPDATE_DEVICE_REF jni_swupdate_device = NULLVAL;
    STATUS status = ERROR;
    jbyte *jByte = NULL;
    jbyteArray rf4ceAddress = 0;
    jsize len = 0;

    jni_swupdate_device = (JNI_DEV_SWUPDATE_DEVICE_REF) NAT_GET_OBJREF(env, jSWUpdateDevice);

    if (NULLVAL != jni_swupdate_device)
    {
        device_info->device = NAT_GET_INT(env, jni_swupdate_device, deviceType);
        rf4ceAddress = NAT_GET_OBJECT(env, jni_swupdate_device, address, "[B");

        if (rf4ceAddress != 0)
        {
            jByte = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, rf4ceAddress);
            len = NAT_GET_ARRAY_LEN(env, rf4ceAddress);
            EPGE_DBG(("DeSerializeSWUpdateDevice len[%d] rf4ceAddress[0x%X] jByte[0x%X]",
                            len, rf4ceAddress, jByte));
            if((jByte != NULL) && (len != 0))
            {
                memcpy(device_info->device_id, jByte, MAX_RF4CE_DEVICE_ADDRESS_LENGTH);
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, rf4ceAddress, jByte);
                status = OK;
            }
        }

        device_info->device_id_len = MAX_RF4CE_DEVICE_ADDRESS_LENGTH;
    }

    EPGE_DBG(("DeSerializeSWUpdateDevice: device_type[%d] device_id[0x%x] device_id_len[%d] status[%d]",
                device_info->device, device_info->device_id, device_info->device_id_len, status));
    return status;
}

static STATUS DeSerializeSWUpdateRequestInfo(_in_ NatEnv *env, _in_ jobject jRequestInfo,
                                            _out_ SW_UPGRADE_DEVICE *device_info)
{
    JNI_DEV_SWUPDATE_REQUEST_INFO_REF jni_sw_request_info = NULLVAL;
    STATUS status = ERROR;

    jni_sw_request_info = (JNI_DEV_SWUPDATE_REQUEST_INFO_REF) NAT_GET_OBJREF(env, jRequestInfo);
    if (NULLVAL != jni_sw_request_info)
    {
        status = DeSerializeSWUpdateDevice(env,
        NAT_GET_OBJECT(env, jni_sw_request_info, swUpdateDevice,
            "Lcom/nds/core/softwareupdate/SoftwareUpdateDevice;"),
            device_info);
    }
    if(status != OK)
    {
        EPGE_ERROR_DBG(("DeSerializeSWUpdateRequestInfo: error while deserializing."));
    }

    EPGE_DBG(("DeSerializeSWUpdateRequestInfo: device_type[%d] device_id[0x%x] device_id_len[%d] status[%d]",
                device_info->device, device_info->device_id, device_info->device_id_len, status));
    return status;
}

/*******************************************************************************/
NATEXPORT jint NATCALL NATSOFTWAREUPDATE_natCreateSession(_in_ NatEnv * env, _in_ jobject jProviderObj)
{
    ULONG session_id = SW_UPGRADE_INVALID_SESSION_ID;
    JNI_DEV_SWUPDATE_PROVIDER_REF jni_sw_provider = NULLVAL;
    SW_UPGRADE_DEVICE device_info = { 0 };
    STATUS status = SW_UPGRADE_STATUS_NOT_OK;
    jint jRet = JNI_ERROR;
    UBYTE temp_device_addr[MAX_RF4CE_DEVICE_ADDRESS_LENGTH] = { 0 };

    /* Input validation */
    if ((env != NULL) && (jProviderObj != 0))
    {
        device_info.device_id = temp_device_addr;

        jni_sw_provider = (JNI_DEV_SWUPDATE_PROVIDER_REF)NAT_GET_OBJREF(env, jProviderObj);
        if (jni_sw_provider != NULLVAL)
        {
            status = DeSerializeSWUpdateRequestInfo(env,
                NAT_GET_OBJECT(env, jni_sw_provider, requestInfo,
                    "Lcom/nds/core/softwareupdate/SoftwareUpdateRequestInfo;"),
                    &device_info);
        }

        if (status == OK)
        {
            status = ENGAPISWUpdateCreateSession(&device_info, &session_id);
            if ((status == SW_UPGRADE_STATUS_OK) && (session_id != SW_UPGRADE_INVALID_SESSION_ID))
            {
                /* Update the session handle in JAVA object. */
                NAT_SET_INT(env, jni_sw_provider, sessionId, session_id);
            }
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;
            EPGE_ERROR_DBG(("NATSOFTWAREUPDATE_natCreateSession: error while deserializing."));
        }
    }
    EPGE_DBG(("NATSOFTWAREUPDATE_natCreateSession: session_id[%d] status[0x%X]",
                    session_id, status));

    return (jint)status;
}

NATEXPORT jint NATCALL NATSOFTWAREUPDATE_natStart(_in_ NatEnv *env, _in_ jobject jProviderObj, _in_ jobject jUpdateParams)
{
    STATUS status = SW_UPGRADE_STATUS_NOT_OK;
    ULONG session_id = SW_UPGRADE_INVALID_SESSION_ID;
    JNI_DEV_SWUPDATE_PROVIDER_REF jni_sw_provider = NULLVAL;
    JNI_DEV_SWUPDATE_PARAMS_REF jni_sw_params = NULLVAL;
    SW_UPGRADE_PARAMS params = { 0 };

    /* Input validation */
    if ((env != NULL)
            && (jProviderObj != 0)
            && (jUpdateParams != 0))
    {
        jni_sw_provider = (JNI_DEV_SWUPDATE_PROVIDER_REF)NAT_GET_OBJREF(env, jProviderObj);
        if (jni_sw_provider != NULLVAL)
        {
            session_id = NAT_GET_INT(env, jni_sw_provider, sessionId);
        }

        jni_sw_params = (JNI_DEV_SWUPDATE_PARAMS_REF)NAT_GET_OBJREF(env, jUpdateParams);
        params.mode = NAT_GET_INT(env, jni_sw_params, mode);
        params.src_info.src_type = SW_UPGRADE_SRC_TYPE_DEFAULT;
        EPGE_DBG(("NATSOFTWAREUPDATE_natStart: session_id[%d] jni_sw_provider[0x%x] Mode[%d]",
                        session_id, jni_sw_provider, params.mode));

        status = ENGAPISWUpdateSetParams(session_id, &params);
        EPGE_DBG(("NATSOFTWAREUPDATE_natStart: ENGAPISWUpdateSetParams status[%d]", status));

        if (status == OK)
        {
            status = ENGAPISWUpdateStart(session_id);
            EPGE_DBG(("NATSOFTWAREUPDATE_natStart: ENGAPISWUpdateStart status[%d]", status));
        }
    }

    EPGE_DBG(("NATSOFTWAREUPDATE_natStart: status[0x%X]",
                    status));

    return (jint)status;
}

NATEXPORT jint NATCALL  NATSOFTWAREUPDATE_natDestroySession(_in_ NatEnv * env, _in_ jobject jProviderObj)
{
    STATUS status = SW_UPGRADE_STATUS_NOT_OK;
    ULONG session_id = SW_UPGRADE_INVALID_SESSION_ID;
    JNI_DEV_SWUPDATE_PROVIDER_REF jni_sw_provider = NULLVAL;

    /* Input validation */
    if ((env != NULL)
            && (jProviderObj != 0))
    {
        jni_sw_provider = (JNI_DEV_SWUPDATE_PROVIDER_REF)NAT_GET_OBJREF(env, jProviderObj);
        if (jni_sw_provider != NULLVAL)
        {
            session_id = NAT_GET_INT(env, jni_sw_provider, sessionId);
        }
        EPGE_DBG(("NATSOFTWAREUPDATE_natDestroySession: session_id[%d] jni_sw_provider[0x%x]",
                        session_id, jni_sw_provider));

        status = ENGAPISWUpdateDestroySession(session_id);
    }

    EPGE_DBG(("NATSOFTWAREUPDATE_natDestroySession: status[0x%X]",
                    status));

    return (jint)status;
}

NATEXPORT jint NATCALL  NATSOFTWAREUPDATE_natStop(_in_ NatEnv * env, _in_ jobject jProviderObj)
{
    STATUS status = SW_UPGRADE_STATUS_NOT_OK;
    ULONG session_id = SW_UPGRADE_INVALID_SESSION_ID;
    JNI_DEV_SWUPDATE_PROVIDER_REF jni_sw_provider = NULLVAL;

    /* Input validation */
    if ((env != NULL)
            && (jProviderObj != 0))
    {
        jni_sw_provider = (JNI_DEV_SWUPDATE_PROVIDER_REF)NAT_GET_OBJREF(env, jProviderObj);
        if (jni_sw_provider != NULLVAL)
        {
            session_id = NAT_GET_INT(env, jni_sw_provider, sessionId);
        }
        EPGE_DBG(("NATSOFTWAREUPDATE_natStop: session_id[%d] jni_sw_provider[0x%x]",
                        session_id, jni_sw_provider));

        status = ENGAPISWUpdateStop(session_id);
    }

    EPGE_DBG(("NATSOFTWAREUPDATE_natStop: status[0x%X]",
                    status));

    return (jint)status;
}

NATEXPORT jint NATCALL  NATSOFTWAREUPDATE_natCheckSoftwareUpdate(_in_ NatEnv * env, _in_ jobject jProviderObj,
                                        _in_ jobject jUpdateParams, _out_ jobject jUpdateIdentifier)
{
    STATUS status = SW_UPGRADE_STATUS_NOT_OK;
    ULONG session_id = SW_UPGRADE_INVALID_SESSION_ID;
    JNI_DEV_SWUPDATE_PROVIDER_REF jni_sw_provider = NULLVAL;
    JNI_DEV_SWUPDATE_PARAMS_REF jni_sw_params = NULLVAL;
    SW_UPGRADE_PARAMS params = { 0 };
    SW_UPGRADABILTY_INFO info = { 0 };

    /* Input validation */
    if ((env != NULL)
            && (jProviderObj != 0)
            && (jUpdateParams != 0)
            && (jUpdateIdentifier != 0))
    {
        jni_sw_provider = (JNI_DEV_SWUPDATE_PROVIDER_REF)NAT_GET_OBJREF(env, jProviderObj);
        if (jni_sw_provider != NULLVAL)
        {
            session_id = NAT_GET_INT(env, jni_sw_provider, sessionId);
        }

        jni_sw_params = (JNI_DEV_SWUPDATE_PARAMS_REF)NAT_GET_OBJREF(env, jUpdateParams);
        if(jni_sw_params != NULLVAL)
        {
            params.mode = NAT_GET_INT(env, jni_sw_params, mode);
            params.src_info.src_type = SW_UPGRADE_SRC_TYPE_DEFAULT;
        }

        EPGE_DBG(("NATSOFTWAREUPDATE_natCheckSoftwareUpdate: session_id[%d] jni_sw_provider[0x%x] Mode[%d]",
                        session_id, jni_sw_provider, params.mode));

        status = ENGAPISWUpdateCheck(session_id, &params, &info);
        if (status == SW_UPGRADE_STATUS_OK)
        {
            status = SerialiseUpdateIdentifier(env, &info, jUpdateIdentifier);

            if (status != OK)
            {
                status = SW_UPGRADE_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("NATSOFTWAREUPDATE_natCheckSoftwareUpdate: error while serializing."));
            }
        }
    }

    EPGE_DBG(("NATSOFTWAREUPDATE_natCheckSoftwareUpdate: status[0x%X]",
                    status));

    return (jint)status;
}

NATEXPORT jint NATCALL  NATSOFTWAREUPDATE_natGetStatus(_in_ NatEnv * env, _in_ jobject jProviderObj,
                                        _out_ jobject jSoftwareUpdateStatus)
{
    STATUS status = SW_UPGRADE_STATUS_NOT_OK;
    ULONG session_id = SW_UPGRADE_INVALID_SESSION_ID;
    JNI_DEV_SWUPDATE_PROVIDER_REF jni_sw_provider = NULLVAL;
    SW_UPGRADE_STATUS_INFO info = { 0 };

    /* Input validation */
    if ((env != NULL)
            && (jProviderObj != 0)
            && (jSoftwareUpdateStatus != 0))
    {
        jni_sw_provider = (JNI_DEV_SWUPDATE_PROVIDER_REF)NAT_GET_OBJREF(env, jProviderObj);
        if (jni_sw_provider != NULLVAL)
        {
            session_id = NAT_GET_INT(env, jni_sw_provider, sessionId);
        }

        EPGE_DBG(("NATSOFTWAREUPDATE_natGetStatus: session_id[%d] jni_sw_provider[0x%x]",
                        session_id, jni_sw_provider));

        status = ENGAPISWUpdateGetStatus(session_id, &info);
        if (status == SW_UPGRADE_STATUS_OK)
        {
            status = SerialiseUpdateStatus(env, &info, jSoftwareUpdateStatus);

            if (status != OK)
            {
                status = SW_UPGRADE_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("NATSOFTWAREUPDATE_natGetStatus: error while serializing."));
            }
        }
    }

    EPGE_DBG(("NATSOFTWAREUPDATE_natGetStatus: status[0x%X]",
                    status));

    return (jint)status;
}

NATEXPORT jint NATCALL NATSOFTWAREUPDATE_natGetDeviceSoftwareVersion(_in_ NatEnv *env , _in_ jobject jProviderObj)
{
    UBYTE cur_swver[SW_UPGRADE_VERSION_MAX_LEN] = {0};
    JNI_DEV_SWUPDATE_PROVIDER_REF jni_sw_provider = NULLVAL;
    jstring jVersion = 0;
    STATUS status = SW_UPGRADE_STATUS_NOT_OK;
    SW_UPGRADE_DEVICE device_info = { 0 };
    UBYTE temp_device_addr[MAX_RF4CE_DEVICE_ADDRESS_LENGTH] = { 0 };

    /* Input validation */
    if ((env != NULL) && (jProviderObj != 0))
    {
        device_info.device_id = temp_device_addr;

        jni_sw_provider = (JNI_DEV_SWUPDATE_PROVIDER_REF)NAT_GET_OBJREF(env, jProviderObj);
        if (jni_sw_provider != NULLVAL)
        {
            status = DeSerializeSWUpdateRequestInfo(env,
                NAT_GET_OBJECT(env, jni_sw_provider, requestInfo,
                    "Lcom/nds/core/softwareupdate/SoftwareUpdateRequestInfo;"),
                    &device_info);
        }
    }

    if(status == OK)
    {
        status = ENGAPIGetSoftwareVersion(&device_info, cur_swver);
        if (status == SW_UPGRADE_STATUS_OK)
        {
            jVersion = JavaStringFromCByteArray(env, (UBYTE *)cur_swver);
            NAT_SET_OBJECT(env, jni_sw_provider, deviceSoftwareVersion, "[Ljava/lang/String;", jVersion);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("NATSOFTWAREUPDATE_natGetDeviceSoftwareVersion: error while deserializing."));
    }

    EPGE_DBG(("NATSOFTWAREUPDATE_natGetDeviceSoftwareVersion: cur_swver[%s] status[%d]",
                    cur_swver, status));
    return (jint)status;
}

