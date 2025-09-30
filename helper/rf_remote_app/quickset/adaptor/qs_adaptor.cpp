/*****************************************************************************
*  Copyright (c) 2018 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            : RFRemoteApp
*  Task/Module Name        : Quickset
*  File Name               : qs_adaptor.cpp
*  Author                  : Uvaraja Pandian
*  Originated              :
*  Description             : DBUS Adaptor for quickset
*
******************************************************************************/
/* Standard Includes */
#include <vector>
#include "stdio.h"
#include <string.h>
#include <iostream>
#include <cstdlib>
#include<unistd.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "safe_lib.h"

/* Intramodule includes */
#include "rf4ceapp_common.h"
#include "rf4ceapp_types.h"
#include "rf4ceapp_utils.h"
#include "qs_config.h"
#include "qs_type.h"
#include "qs.h"
#include "qs_int.h"
#include "qs_ir.h"
#include "qs_mgr.h"
#include "qs_debug.h"
#include "qs_payload.h"
#include "qs_thread.h"
#include "qs_adaptor.hpp"

/* Private typedefs */
typedef ::DBus::Struct<uint32_t, uint32_t> QSExtendedStatus;

QSServiceAdaptor* QSServiceAdaptor::instance = NULL;
static QSServiceAdaptor* f_QSServiceAdaptor = NULL;
static DBus::BusDispatcher qs_dispatcher;
static const char *QS_DBUS_SERVER_NAME = "cisco.RF4CE.Quickset";
static const char *QS_DBUS_SERVER_PATH = "/cisco/RF4CE/Quickset";

void QSServiceAdaptor_NotifyCbk(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_SIGNAL_TYPE signal_type, _in_ QS_SIGNAL_PAYLOAD *payload)
{
    QS_UINT32 loop = 0;

    /*TODO if destroy is provided with release QSServiceAdaptor then NULL check for f_QSServiceAdaptor , otherwise not required */

    switch (signal_type)
    {
        case QS_SIGNAL_TYPE_DEVICE_SELECT:
        {
            QS_DBG_INFO("QS_SIGNAL_TYPE_DEVICE_SELECT session_handle[%d] device_type[%d] device_count[%d]",
                                session_handle,
                                payload->device_select.device_type,
                                payload->device_select.device_count);

            f_QSServiceAdaptor->notifySelectDevice(session_handle,
                                                    payload->device_select.device_type,
                                                    payload->device_select.device_count);
        }
        break;

        case QS_SIGNAL_TYPE_WAKEUP_DEVICE:
        {
            QS_PAYLOAD_WAKEUP_DEVICE * pl = (QS_PAYLOAD_WAKEUP_DEVICE *) payload;
            std::string param_codeset((char *)pl->param);
            DBus::Struct< uint32_t, std::string > key_info;
            std::vector< ::DBus::Struct< uint32_t, std::string > > key;
            errno_t error_status = EOK;

            for (loop = 0; loop < QS_MAX_WAKEUP_KEY_INFO; loop++)
            {
                key_info._1 = pl->key[loop].key;
                key_info._2.resize(QS_MAX_KEY_STRING_LENGTH);
                error_status = strncpy_s(&key_info._2[0], QS_MAX_KEY_STRING_LENGTH,pl->key[loop].key_string, strlen(pl->key[loop].key_string));
                if(error_status != EOK)
                {
                    QS_DBG_ERROR("strncpy db Failed", error_status);
                    /*TODO: Need to analyze what to do if it fails*/
                }

                key.push_back(key_info);
            }

            QS_DBG_INFO("Notify Wakeup reason[%d] param_codeset[%s]", pl->reason, param_codeset.c_str());
            f_QSServiceAdaptor->notifyWakeupDevice(session_handle, pl->reason, param_codeset, key);

        }
        break;

        case QS_SIGNAL_TYPE_BRAND_SELECT:
        {
            std::vector<uint32_t> brand_list_type;

            QS_DBG_INFO("QS_SIGNAL_TYPE_BRAND_SELECT session_handle[%d] device_type[%d]",
                                session_handle,
                                payload->brand_select.device_type);

            for (loop = 0; loop < QS_MAX_BRAND_LIST_TYPE_SUPPORTED; loop++)
            {
                brand_list_type.push_back(payload->brand_select.supported_types[loop]);
                QS_DBG_INFO("QS_SIGNAL_TYPE_BRAND_SELECT supported_types[%d]",
                                    payload->brand_select.supported_types[loop]);
            }
            f_QSServiceAdaptor->notifySelectBrand(session_handle,
                                                    payload->brand_select.device_type,
                                                    brand_list_type);
        }
        break;

        case QS_SIGNAL_TYPE_STATUS:
        {
            QS_DBG_INFO("QS_SIGNAL_TYPE_STATUS session_handle[%d] Session[%d] Error[0x%X] Restore[%d]",
                                session_handle,
                                payload->notify_status.session_status,
                                payload->notify_status.error_no,
                                payload->notify_status.restore);

            f_QSServiceAdaptor->notifyStatus(session_handle,
                                                payload->notify_status.session_status,
                                                payload->notify_status.error_no,
                                                payload->notify_status.restore);
        }
        break;

        case QS_SIGNAL_TYPE_VALIDATE_KEY:
        {
            QS_PAYLOAD_VALIDATE_KEY * pl = (QS_PAYLOAD_VALIDATE_KEY *) payload;
            std::string codeset((char *)pl->codeset);
            DBus::Struct< uint32_t, std::string > key_info;
            errno_t error_status = EOK;

            key_info._1 = pl->key_info.key;
            key_info._2.resize(QS_MAX_KEY_STRING_LENGTH);
            error_status = strncpy_s(&key_info._2[0], QS_MAX_KEY_STRING_LENGTH,pl->key_info.key_string, strlen(pl->key_info.key_string));
            if(error_status != EOK)
            {
                QS_DBG_ERROR("strncpy db Failed", error_status);
                /*TODO: Need to analyze what to do if it fails*/
            }

            QS_DBG_INFO("Notify Validate key codeset[%s] total_codeset_no[%d] current_codeset_no[%d] key[%d][%s]", codeset.c_str()
                                            , pl->total_codeset_no, pl->current_codeset_no,key_info._1, key_info._2.c_str());

            f_QSServiceAdaptor->notifyValidateKey(session_handle, codeset, pl->total_codeset_no, pl->current_codeset_no, key_info);
        }
        break;

    }
}

void QSServiceAdaptor_Init(void)
{
    DBus::default_dispatcher = &qs_dispatcher;
    try
    {

        DBus::Connection bus = DBus::Connection::SessionBus();

        f_QSServiceAdaptor = QSServiceAdaptor::getInstance(bus, QS_DBUS_SERVER_PATH);
        if(f_QSServiceAdaptor != NULL)
        {
            bus.request_name(QS_DBUS_SERVER_NAME);

            /* Wait for DBUS messages */
            qs_dispatcher.enter();
        }
        else
        {
                while(1)
            {
                /* TODO: Thread exit to be analysed and implemented */
                sleep(100);
            }
        }
    }
    catch(DBus::Error e)
    {

         QS_DBG_INFO("Failed to get DBUS - session buss");

        while(1)
        {
            /* TODO: Thread exit to be analysed and implemented */
            sleep(100);
        }
    }
}

QSServiceAdaptor::QSServiceAdaptor(DBus::Connection &connection,
    const std::string& server_path):
    DBus::IntrospectableAdaptor(),
    DBus::ObjectAdaptor(connection, server_path)
{

}

QSServiceAdaptor* QSServiceAdaptor::getInstance(DBus::Connection bus, const char *server_path)
{
    if(instance == NULL)
    {
        instance = new QSServiceAdaptor(bus, server_path);

    }
    return instance;
}

void QSServiceAdaptor::createSession(const std::vector< uint8_t >& targetDeviceID, const uint32_t& deviceType,
                                        const std::vector< uint8_t >& edid,
                                        uint32_t& sessionHandle, QSExtendedStatus& statusInfo)
{
    QS_SESSION_PARAM session_param = {0};
    QS_UINT32 edid_length = 0;
    QS_SESSION_HANDLE handle = QS_INVALID_SESSION_HANDLE;
    QS_UINT32 ext_status = 0;
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    errno_t error_status = EOK;

    do
    {
        if (targetDeviceID.empty())
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Empty Target device", ret_status);
            break;
        }

        if (deviceType > QS_DEVICE_TYPE_AMP)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid device type", ret_status);
            break;
        }

        error_status = memcpy_s (session_param.target_deviceID, QS_MAX_TARGET_DEVICE_LENGTH,
                                   &targetDeviceID[0], targetDeviceID.size());
        if (error_status != EOK)
        {
            QS_DBG_ERROR("memcpy Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        session_param.device_type = (QS_DEVICE_TYPE) deviceType;

        /*Handling for the EDID data*/
        edid_length = edid.size();
        if (edid_length > QS_INVALID_EDID_LENGTH)
        {
            session_param.edid = (QS_UINT8 *) RF4CEAPP_Allocate(edid_length);
            if (session_param.edid == NULL)
            {
                ret_status = QS_API_STATUS_FAILED;
                QS_DBG_ERROR("Allocation Failed size", edid_length);
                break;
            }

            error_status = memcpy_s (session_param.edid, edid_length,
                                       &edid[0], edid_length);
            if (error_status != EOK)
            {
                QS_DBG_ERROR("memcpy Failed", error_status);
                /*TODO: Need to analyze what to do if it fails*/
            }

            session_param.edid_length = edid_length;
        }

        ret_status = QS_IF_CreateSession(&session_param, &handle, &ext_status);
    } while (0);

    QS_DBG_INFO("deviceType[%d] edid_len[%d] Handle[0x%X] ret_status[0x%X] ext_status[0x%X]",
                    deviceType, session_param.edid_length, handle, ret_status, ext_status);

    if (session_param.edid != NULL)
    {
        RF4CEAPP_Free(session_param.edid);
        session_param.edid = NULL;
        session_param.edid_length = 0;
    }

    sessionHandle = handle;
    statusInfo._1 = ret_status;
    statusInfo._2 = ext_status;
}

QSExtendedStatus QSServiceAdaptor::destroySession(const uint32_t& sessionHandle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    QS_UINT32 ext_status = 0;
    QSExtendedStatus status;

    if(sessionHandle != QS_INVALID_SESSION_HANDLE)
    {
        ret_status = QS_IF_DestroySession((QS_SESSION_HANDLE)sessionHandle, &ext_status);
    }

    status._1 = ret_status;
    status._2 = ext_status;

    QS_DBG_INFO("sessionHandle[0x%X] ret_status[0x%X] ext_status[0x%X]",
                    sessionHandle, ret_status, ext_status);

    return status;
}

void QSServiceAdaptor::getDeviceInfo(const uint32_t& sessionHandle, const uint32_t& startOffset,
                                    const uint32_t& requestCount,
                                    std::vector< ::DBus::Struct< uint32_t, uint32_t, std::string > >& deviceInfo,
                                    uint32_t& status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    QS_DEVICE_INFO *device_info = NULL;
    QS_UINT32 device_count = 0;
    QS_UINT32 loop = 0;
    typedef ::DBus::Struct< uint32_t, uint32_t, std::string > DBUSDeviceStruct;
    DBUSDeviceStruct device;
    errno_t error_status = EOK;

    do
    {
        if(sessionHandle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Session Handle", ret_status);
            break;
        }

        device_info = (QS_DEVICE_INFO *) RF4CEAPP_Allocate(sizeof(QS_DEVICE_INFO) * requestCount);
        if(device_info == NULL)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("Memory Allocation failed", sizeof(QS_DEVICE_INFO) * requestCount);
            break;
        }

        ret_status = QS_IF_GetDeviceInfo((QS_SESSION_HANDLE)sessionHandle, startOffset, requestCount,
                                                    device_info, &device_count);

        for (loop = 0; loop < device_count; loop++)
        {
            device._1 = (uint32_t) device_info[loop].device_type;
            device._2 = device_info[loop].index;
            device._3.resize(QS_MAX_DEVICE_NAME_LENGTH);

            error_status = strncpy_s(&device._3[0], QS_MAX_DEVICE_NAME_LENGTH,
                                        &device_info[loop].device_name[0], strlen(device_info[loop].device_name));
            if(error_status != EOK)
            {
                QS_DBG_ERROR("strncpy db Failed", error_status);
                /*TODO: Need to analyze what to do if it fails*/
            }

            QS_DBG_INFO("loop[%d] device_type[%d] Index[%d] device_name[%s]",
                            loop,
                            device_info[loop].device_type,
                            device_info[loop].index,
                            device_info[loop].device_name);

            deviceInfo.push_back(device);
        }

        RF4CEAPP_Free(device_info);
        device_info = NULL;
    } while (0);

    QS_DBG_INFO("sessionHandle[0x%X] startOffset[%d] requestCount[%d] device_count[%d] ret_status[0x%X]",
                    sessionHandle, startOffset, requestCount, device_count, ret_status);

    status = ret_status;
}

uint32_t QSServiceAdaptor::addDevice(const uint32_t& sessionHandle, const ::DBus::Struct< uint32_t, uint32_t, std::string >& deviceInfo)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    QS_DEVICE_INFO device_info;
    errno_t error_status = EOK;

    if (sessionHandle != QS_INVALID_SESSION_HANDLE)
    {
        device_info.device_type = (QS_DEVICE_TYPE) deviceInfo._1;
        device_info.index = deviceInfo._2;

        error_status = strncpy_s(&device_info.device_name[0], QS_MAX_DEVICE_NAME_LENGTH,
                                    &deviceInfo._3[0], deviceInfo._3.length());
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy db Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        QS_DBG_INFO("device_type[%d] index[%d] device_name[%s]", device_info.device_type, device_info.index, device_info.device_name);

        ret_status = QS_IF_AddDevice((QS_SESSION_HANDLE)sessionHandle, &device_info);
    }

    QS_DBG_INFO("sessionHandle[0x%X] ret_status[0x%X]", sessionHandle, ret_status);

    return ret_status;
}

void QSServiceAdaptor::prepareBrandList(const uint32_t& sessionHandle, const uint32_t& brandType,
                                    const std::string& filterStr, uint32_t& totalBrandCount,
                                    uint32_t& status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    errno_t error_status = EOK;
    QS_INT8 temp_filter_string[QS_MAX_STRING_LENGTH] = { 0 };
    QS_UINT32 brand_count = 0;

    if (sessionHandle != QS_INVALID_SESSION_HANDLE)
    {
        error_status = strncpy_s(&temp_filter_string[0], QS_MAX_STRING_LENGTH,
                                    &filterStr[0], filterStr.length());
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy db Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        ret_status = QS_IF_PrepareBrandList((QS_SESSION_HANDLE)sessionHandle, (QS_BRAND_LIST_TYPE)brandType, temp_filter_string, &brand_count);

        totalBrandCount = brand_count;
        status = ret_status;
        QS_DBG_INFO("handle[%d] brand_type[%d] temp_filter_string[%s] brand_count[%d] ret_status[0x%X]",
                        sessionHandle, brandType, temp_filter_string, brand_count, ret_status);
    }
    QS_DBG_INFO("sessionHandle[0x%X] status[0x%X]", sessionHandle, status);
}

void QSServiceAdaptor::getBrandInfo(const uint32_t& sessionHandle, const uint32_t& brandType,
                        const uint32_t& startOffset, const uint32_t& requestCount,
                        std::vector< ::DBus::Struct< uint32_t, std::string > >& brandInfo,
                        uint32_t& status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    QS_BRAND_INFO *brand_info = NULL;
    QS_UINT32 brand_count = 0;
    QS_UINT32 loop = 0;
    typedef ::DBus::Struct< uint32_t, std::string > DBUSDeviceStruct;
    DBUSDeviceStruct brand;
    errno_t error_status = EOK;

    do
    {
        if(sessionHandle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Session Handle", ret_status);
            break;
        }

        brand_info = (QS_BRAND_INFO *) RF4CEAPP_Allocate(sizeof(QS_BRAND_INFO) * requestCount);
        if(brand_info == NULL)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("Memory Allocation failed", sizeof(QS_BRAND_INFO) * requestCount);
            break;
        }

        ret_status = QS_IF_GetBrandInfo((QS_SESSION_HANDLE)sessionHandle, (QS_BRAND_LIST_TYPE) brandType, startOffset, requestCount, brand_info, &brand_count);

        for (loop = 0; loop < brand_count; loop++)
        {
            brand._1 = brand_info[loop].index;
            brand._2.resize(QS_MAX_DEVICE_NAME_LENGTH);

            error_status = strncpy_s(&brand._2[0], QS_MAX_DEVICE_NAME_LENGTH,
                                        &brand_info[loop].brand_name[0], strlen(brand_info[loop].brand_name));
            if(error_status != EOK)
            {
                QS_DBG_ERROR("strncpy db Failed", error_status);
                /*TODO: Need to analyze what to do if it fails*/
            }

            QS_DBG_INFO("loop[%d] Index[%d] device_name[%s]",
                            loop,
                            brand_info[loop].index,
                            brand_info[loop].brand_name);

            brandInfo.push_back(brand);
        }

        RF4CEAPP_Free(brand_info);
        brand_info = NULL;
    } while (0);

    QS_DBG_INFO("sessionHandle[0x%X] startOffset[%d] requestCount[%d] brand_count[%d] ret_status[0x%X]",
                    sessionHandle, startOffset, requestCount, brand_count, ret_status);

    status = ret_status;
}

uint32_t QSServiceAdaptor::selectBrand(const uint32_t& sessionHandle, const uint32_t& brandType,
                                        const ::DBus::Struct< uint32_t, std::string >& brandInfo)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    QS_BRAND_INFO brand_info;
    errno_t error_status = EOK;

    if (sessionHandle != QS_INVALID_SESSION_HANDLE)
    {
        brand_info.index = brandInfo._1;

        error_status = strncpy_s(&brand_info.brand_name[0], QS_MAX_DEVICE_NAME_LENGTH,
                                    &brandInfo._2[0], brandInfo._2.length());
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy db Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        QS_DBG_INFO("brandType[%d] index[%d] device_name[%s]", brandType, brand_info.index, brand_info.brand_name);

        ret_status = QS_IF_SelectBrand((QS_SESSION_HANDLE)sessionHandle, (QS_BRAND_LIST_TYPE)brandType, &brand_info);
    }

    QS_DBG_INFO("sessionHandle[0x%X] ret_status[0x%X]", sessionHandle, ret_status);

    return ret_status;
}

uint32_t QSServiceAdaptor::confirmWakeup(const uint32_t& sessionHandle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    QS_SESSION_HANDLE handle = QS_INVALID_SESSION_HANDLE;

    if (sessionHandle != QS_INVALID_SESSION_HANDLE)
    {
        handle = sessionHandle;

        QS_DBG_INFO("Wakeup confirmed handle[%d]", handle);
        ret_status = QS_IF_WakeupConfirmed(handle);
    }

    QS_DBG_INFO("sessionHandle[0x%X] ret_status[0x%X]", sessionHandle, ret_status);

    return ret_status;
}

uint32_t QSServiceAdaptor::keyValidationResult(const uint32_t& sessionHandle, const bool& valStatus)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    QS_SESSION_HANDLE handle = QS_INVALID_SESSION_HANDLE;
    QS_BOOL val_status = QS_FALSE;

    if (sessionHandle != QS_INVALID_SESSION_HANDLE)
    {
        handle = sessionHandle;
        val_status = (valStatus == TRUE) ? QS_TRUE: QS_FALSE;

        QS_DBG_INFO("Key validation handle[%d] val_status[%d]", handle, val_status);
        ret_status = QS_IF_ReportKeyValidationResult(handle, val_status);
    }

    QS_DBG_INFO("sessionHandle[0x%X] ret_status[0x%X]", sessionHandle, ret_status);

    return ret_status;
}

void QSServiceAdaptor::doRestore(const uint32_t& sessionHandle, bool& restoreResult, uint32_t& status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    QS_BOOL restore_status = QS_FALSE;

    if (sessionHandle != QS_INVALID_SESSION_HANDLE)
    {
        QS_DBG_INFO("DoRestore handle[%d]", sessionHandle);
        ret_status = QS_IF_DoRestore((QS_SESSION_HANDLE)sessionHandle, &restore_status);
    }

    restoreResult = (restore_status == QS_FALSE) ? 0 : 1;
    status = ret_status;

    /*
     * restoreResult = TRUE means User should expect the callback
     * restoreResult = FALSE means User should not expect the callback
     */
    QS_DBG_INFO("sessionHandle[0x%X] restore_status[0x%X] ret_status[0x%X] restoreResult[%d]", sessionHandle, restore_status, ret_status, restoreResult);

    return;
}

void QSServiceAdaptor::getVendorInfo(std::string& infoStr, ::DBus::Struct< uint32_t, uint32_t >& statusInfo)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_UINT32 ext_status = 0;
    QS_INT8 vendor_info[QS_MAX_VENDOR_INFO_LENGTH] = {0};

    QS_DBG_ENTRY_EXIT("Enter");

    ret_status = QS_IF_GetVendorInfo(vendor_info, &ext_status);

    if (strlen(vendor_info) != 0)
    {
        infoStr = std::string(vendor_info);
        QS_DBG_INFO("vendor info string [%s]", vendor_info);
    }
    QS_DBG_INFO("ret_status[0x%X]", ret_status);

    statusInfo._1 = ret_status;
    statusInfo._2 = ext_status;

    QS_DBG_ENTRY_EXIT("Exit");
}

QSExtendedStatus QSServiceAdaptor::triggerDiagInfo(const std::vector< uint8_t >& targetDeviceID)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_UINT32 ext_status = 0;
    QSExtendedStatus status;
    QS_INT8 deviceID[QS_MAX_TARGET_DEVICE_LENGTH];
    errno_t error_status = EOK;

    QS_DBG_ENTRY_EXIT("Enter");

    error_status = memcpy_s (deviceID, QS_MAX_TARGET_DEVICE_LENGTH, &targetDeviceID[0], targetDeviceID.size());
    if(error_status != EOK)
    {
        QS_DBG_ERROR("memcpy Failed", error_status);
        ret_status = QS_API_STATUS_FAILED;
    }
    else
    {
        ret_status = QS_IF_TriggerDiagInfoFetch(deviceID, &ext_status);
    }

    status._1 = ret_status;
    status._2 = ext_status;

    QS_DBG_INFO("ret_status[0x%X] ext_status[0x%X]", ret_status, ext_status);
    QS_DBG_ENTRY_EXIT("Exit");
    return status;
}

void QSServiceAdaptor::getDiagInfo(const std::vector< uint8_t >& targetDeviceID, ::DBus::Struct< std::string, std::string, std::string >& diagInfo, ::DBus::Struct< uint32_t, uint32_t >& statusInfo)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_UINT32 ext_status = 0;
    QS_INT8 deviceID[QS_MAX_TARGET_DEVICE_LENGTH];
    errno_t error_status = EOK;
    QS_DIAGNOSTIC_DATA diagnostic_info = {0};
    QS_UINT32 string_length = 0;

    QS_DBG_ENTRY_EXIT("Enter");

    error_status = memcpy_s (deviceID, QS_MAX_TARGET_DEVICE_LENGTH, &targetDeviceID[0], targetDeviceID.size());
    if (error_status != EOK)
    {
        QS_DBG_ERROR("memcpy Failed", error_status);
        ret_status = QS_API_STATUS_FAILED;
    }
    else
    {
        ret_status = QS_IF_GetDiagnosticInfo(deviceID, &diagnostic_info, &ext_status);

        if( QS_API_STATUS_SUCCESS == ret_status )
        {
            string_length = strlen(diagnostic_info.tv_codeset);
            diagInfo._1.resize(string_length+1);

            error_status = strncpy_s(&diagInfo._1[0], (string_length+1), &diagnostic_info.tv_codeset[0], strlen(diagnostic_info.tv_codeset));
            if(error_status != EOK)
            {
                QS_DBG_ERROR("strncpy db Failed", error_status);
                ret_status = QS_API_STATUS_FAILED;
            }

            string_length = strlen(diagnostic_info.amp_codeset);
            diagInfo._2.resize(string_length+1);

            error_status = strncpy_s(&diagInfo._2[0], (string_length+1), &diagnostic_info.amp_codeset[0], strlen(diagnostic_info.amp_codeset));
            if(error_status != EOK)
            {
                QS_DBG_ERROR("strncpy db Failed", error_status);
                ret_status = QS_API_STATUS_FAILED;
            }

            string_length = strlen(diagnostic_info.volume_lock);
            diagInfo._3.resize(string_length+1);

            error_status = strncpy_s(&diagInfo._3[0], (string_length+1), &diagnostic_info.volume_lock[0], strlen(diagnostic_info.volume_lock));
            if(error_status != EOK)
            {
                QS_DBG_ERROR("strncpy db Failed", error_status);
                ret_status = QS_API_STATUS_FAILED;
            }

            QS_DBG_INFO("diagInfo [%s][%s][%s]", &diagInfo._1[0], &diagInfo._2[0],&diagInfo._3[0]);
        }

    }
    statusInfo._1 = ret_status;
    statusInfo._2 = ext_status;
    QS_DBG_INFO("ret_status[0x%X] ext_status[0x%X]", ret_status, ext_status);
    QS_DBG_ENTRY_EXIT("Exit");
}

QSExtendedStatus QSServiceAdaptor::reset()
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_UINT32 ext_status = 0;
    QSExtendedStatus status;

    QS_DBG_ENTRY_EXIT("Enter");

    ret_status = QS_IF_Reset(&ext_status);

    QS_DBG_INFO("ret_status[0x%X]", ret_status);
    status._1 = ret_status;
    status._2 = ext_status;

    QS_DBG_ENTRY_EXIT("Exit");
    return status;
}

