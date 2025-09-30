/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RFRemoteApp
*  Task/Module Name    :  Quickset
*  File Name           :  qs_if.cpp
*  Author              :  Uvaraja Pandian
*
*  Description         :  This is the interface between quickset functionality and the DBUS.
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* Standard Includes */
#include "stdio.h"

/* General includes */
#include "type.h"
#include "ucos.h"
#include "safe_lib.h"

/* Intramodule includes */
#include "rf4ceapp_common.h"
#include "qs_type.h"
#include "qs.h"
#include "qs_int.h"
#include "qs_ir.h"
#include "qs_mgr.h"
#include "qs_debug.h"
#include "qs_payload.h"
#include "qs_thread.h"

QS_API_STATUS QS_IF_Init(_in_ QS_INIT_PARAM *init_param, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_INIT payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    errno_t error_status = EOK;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((init_param == NULL)
                || (init_param->db_path == NULL)
                || (init_param->db_path[0] == '\0')
                || (init_param->qs_locale.region[0] == '\0')
                || (ext_status == NULL))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.db_path = init_param->db_path;
        payload.session_mode = init_param->session_mode;

        error_status = strncpy_s (payload.qs_locale.region, QS_MAX_STRING_LOCALE_LENGTH,
                                   init_param->qs_locale.region, strlen(init_param->qs_locale.region));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy start Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        payload.ext_status = ext_status;

        /* Send event to QS InternalThread task, to create the session */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_INIT,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }

        QS_DBG_INFO("DB[%s] Mode[%d] Region[%s] Status[0x%X] Ext[0x%X]",
                        init_param->db_path,
                        init_param->session_mode,
                        init_param->qs_locale.region,
                        ret_pl.status,
                        *ext_status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_Stop(_out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_STOP payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if (ext_status == NULL)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.ext_status = ext_status;

        /* Send event to QS InternalThread task, to create the session */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_STOP,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }

        QS_DBG_INFO("Status[0x%X] Ext[0x%X]",
                        ret_pl.status,
                        *ext_status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_RegisterSignalCBK(_in_ QS_SIGNAL_CBK signal_cbk, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    OS_STATUS ucos_status = NOT_OK;
    QS_PL_REGISTER_CBK payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((signal_cbk == NULL)
                || (ext_status == NULL))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.signal_cbk = signal_cbk;
        payload.ext_status = ext_status;

        /* Send event to QS InternalThread task, to create the session */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_REGISTER_CBK,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }

        QS_DBG_INFO("signal_cbk[0x%X] Status[0x%X] Ext[0x%X]",
                        signal_cbk,
                        ret_pl.status,
                        *ext_status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_CreateSession(_in_ QS_SESSION_PARAM *session_param,
                            _out_ QS_SESSION_HANDLE *session_handle, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    OS_STATUS ucos_status = NOT_OK;
    QS_PL_CREATE_SESSION payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((session_param == NULL)
                || (session_handle == NULL)
                || (ext_status == NULL))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_param = session_param;
        payload.session_handle = session_handle;
        payload.ext_status = ext_status;

        /* Send event to QS InternalThread task, to create the session */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_CREATE_SESSION,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Status[0x%X] Ext[0x%X]",
                        *session_handle,
                        ret_pl.status,
                        *ext_status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_DestroySession(_in_ QS_SESSION_HANDLE session_handle, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_DESTROY_SESSION_PAYLOAD payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    OS_STATUS ucos_status = NOT_OK;
    ULONG ret_ev = 0;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((session_handle == QS_INVALID_SESSION_HANDLE)
                || (ext_status == NULL))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_handle = session_handle;
        payload.ext_status = ext_status;

        /* Send event to QS InternalThread task, to create the session */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_DESTROY_SESSION,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Status[0x%X] Ext[0x%X]",
                        session_handle,
                        ret_pl.status,
                        *ext_status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_GetDeviceInfo(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_UINT32 start_offset,
                                _in_ QS_UINT32 request_count, _out_ QS_DEVICE_INFO *device_info,
                                _out_ QS_UINT32 *device_info_len)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_GET_DEVICE_INFO payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((session_handle == QS_INVALID_SESSION_HANDLE)
                || (device_info == NULL)
                || (device_info_len == NULL)
                || (request_count == 0))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_handle = session_handle;
        payload.start_offset = start_offset;
        payload.request_count = request_count;
        payload.device_info = device_info;
        payload.device_info_len = device_info_len;

        /* Send event to QS InternalThread task, to create the session */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_GET_DEVICE_INFO,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Offset[%d] Req[%d] Count[%d] Status[0x%X]",
                        session_handle,
                        start_offset,
                        request_count,
                        *device_info_len,
                        ret_pl.status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_AddDevice(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_DEVICE_INFO *device_info)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_ADD_DEVICE payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((session_handle == QS_INVALID_SESSION_HANDLE)
                || (device_info == NULL))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_handle = session_handle;
        payload.device_info = device_info;

        /* Send event to QS InternalThread task, to add the device */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_ADD_DEVICE,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Type[%d] Index[%d] Name[%s] Status[0x%X]",
                        session_handle,
                        device_info->device_type,
                        device_info->index,
                        device_info->device_name,
                        ret_pl.status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_WakeupConfirmed(_in_ QS_SESSION_HANDLE session_handle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_WAKEUP_CONFIRMED payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if(session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_handle = session_handle;

        /* Send event to QS InternalThread task, to add the device */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_WAKEUP_CONFIRMED,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Status[0x%X]",
                        session_handle,
                        ret_pl.status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_PrepareBrandList(_in_ QS_SESSION_HANDLE session_handle,
                                        _in_ QS_BRAND_LIST_TYPE brand_type,
                                        _in_ QS_STRING filter_string,
                                        _out_ QS_UINT32 *total_brand_count)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_PREP_LIST payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((session_handle == QS_INVALID_SESSION_HANDLE)
                || (filter_string == NULL)
                || (total_brand_count == NULL)
                || ((brand_type != QS_BRAND_LIST_TYPE_POPULAR)
                    && (brand_type != QS_BRAND_LIST_TYPE_OTHER)))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_handle = session_handle;
        payload.brand_type = brand_type;
        payload.filter_string = filter_string;
        payload.total_brand_count = total_brand_count;

        /* Send event to QS InternalThread task, to add the device */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_PREPARE_BRAND_LIST,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Type[%d] filter[%s] count[%d] Status[0x%X]",
                        session_handle,
                        brand_type,
                        filter_string,
                        *total_brand_count,
                        ret_pl.status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_GetBrandInfo(_in_ QS_SESSION_HANDLE session_handle,
                                        _in_ QS_BRAND_LIST_TYPE brand_type,
                                        _in_ QS_UINT32 start_offset,
                                        _in_ QS_UINT32 request_count,
                                        _out_ QS_BRAND_INFO *brand_info,
                                        _out_ QS_UINT32 *brand_info_len)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_GET_BRAND_INFO payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((session_handle == QS_INVALID_SESSION_HANDLE)
                || (request_count == 0)
                || (brand_info == NULL)
                || (brand_info_len == NULL)
                || ((brand_type != QS_BRAND_LIST_TYPE_OTHER)
                        && (brand_type != QS_BRAND_LIST_TYPE_POPULAR)))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_handle = session_handle;
        payload.brand_type = brand_type;
        payload.start_offset = start_offset;
        payload.request_count = request_count;
        payload.brand_info = brand_info;
        payload.brand_info_count = brand_info_len;

        /* Send event to QS InternalThread task, to create the session */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_GET_BRAND_INFO,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Offset[%d] Req[%d] Count[%d] Status[0x%X]",
                        session_handle,
                        start_offset,
                        request_count,
                        *brand_info_len,
                        ret_pl.status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_SelectBrand(_in_ QS_SESSION_HANDLE session_handle,
                                        _in_ QS_BRAND_LIST_TYPE brand_type,
                                        _in_ QS_BRAND_INFO *brand_info)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_SELECT_BRAND_INFO payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((session_handle == QS_INVALID_SESSION_HANDLE)
                || (brand_info == NULL)
                || ((brand_type != QS_BRAND_LIST_TYPE_OTHER)
                        && (brand_type != QS_BRAND_LIST_TYPE_POPULAR)))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_handle = session_handle;
        payload.brand_type = brand_type;
        payload.brand_info = brand_info;

        /* Send event to QS InternalThread task, to add the device */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_SELECT_BRAND_INFO,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Type[%d] Index[%d] Name[%s] Status[0x%X]",
                        session_handle,
                        brand_type,
                        brand_info->index,
                        brand_info->brand_name,
                        ret_pl.status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}


QS_API_STATUS QS_IF_ReportKeyValidationResult(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_BOOL val_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_KEY_VALIDATION_RESULT payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if(session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_handle = session_handle;
        payload.validation_result = val_status;

        /* Send event to QS InternalThread task, to add the device */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_REPORT_KEY_VALIDATION_RESULT,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Status[0x%X]",
                        session_handle,
                        ret_pl.status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_DoRestore(_in_ QS_SESSION_HANDLE session_handle,
                                        _out_ QS_BOOL *restore_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_RESTORE payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if ((session_handle == QS_INVALID_SESSION_HANDLE)
                || (restore_status == NULL))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.session_handle = session_handle;
        payload.restore_status = restore_status;

        /* Send event to QS InternalThread task, to add the device */
        ucos_status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_RESTORE,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("Handle[0x%X] Restore status[%d] Status[0x%X]",
                        session_handle,
                        *restore_status,
                        ret_pl.status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_GetVendorInfo(_out_ QS_STRING vendor_info, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_GET_VENDOR_INFO payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if (vendor_info == NULL)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.info_str = vendor_info;
        payload.ext_status = ext_status;

        /* Send event to QS InternalThread task, to get vendor info */
        ucos_status = OSQEasyPostSync(&payload,
                                      sizeof(payload),
                                      QSTHREAD_GetOSQ(),
                                      OSGetTaskID(),
                                      QS_INTERNAL_TASK_ID,
                                      QS_EV_GET_VENDOR_INFO,
                                      &ret_ev,
                                      (void *)&ret_pl,
                                      sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        QS_DBG_INFO("vendor info str [%s] Status[0x%X]", vendor_info, ret_pl.status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_TriggerDiagInfoFetch(_in_ QS_INT8 *deviceID, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_TRIGGER_DIAG_INFO payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;
    errno_t error_status = EOK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if((NULL == deviceID) || (NULL == ext_status))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        error_status = memcpy_s (&payload.deviceID[0], QS_MAX_TARGET_DEVICE_LENGTH, deviceID, QS_MAX_TARGET_DEVICE_LENGTH);
        if (error_status != EOK)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("memcpy Failed", error_status);
            break;
        }

        payload.ext_status = ext_status;

        /* Send event to QS InternalThread task, to get vendor info */
        ucos_status = OSQEasyPostSync(&payload,
                                      sizeof(payload),
                                      QSTHREAD_GetOSQ(),
                                      OSGetTaskID(),
                                      QS_INTERNAL_TASK_ID,
                                      QS_EV_TIGGER_DIAG_INFO,
                                      &ret_ev,
                                      (void *)&ret_pl,
                                      sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);
            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}


QS_API_STATUS QS_IF_GetDiagnosticInfo(_in_ QS_INT8 *deviceID, _in_ QS_DIAGNOSTIC_DATA *diag_info, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_GET_DIAG_INFO payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;
    errno_t error_status = EOK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if((NULL == deviceID) || (NULL == diag_info) || (NULL == ext_status))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        error_status = memcpy_s (&payload.deviceID[0], QS_MAX_TARGET_DEVICE_LENGTH, deviceID, QS_MAX_TARGET_DEVICE_LENGTH);
        if (error_status != EOK)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("memcpy Failed", error_status);
            break;
        }

        payload.diag_info = diag_info;
        payload.ext_status = ext_status;

        /* Send event to QS InternalThread task, to get vendor info */
        ucos_status = OSQEasyPostSync(&payload,
                                      sizeof(payload),
                                      QSTHREAD_GetOSQ(),
                                      OSGetTaskID(),
                                      QS_INTERNAL_TASK_ID,
                                      QS_EV_GET_DIAG_INFO,
                                      &ret_ev,
                                      (void *)&ret_pl,
                                      sizeof(ret_pl));
        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }
        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_IF_Reset(_out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_RESET payload = { 0 };
    QS_PL_SYNC_RETURN ret_pl = { QS_API_STATUS_FAILED };
    ULONG ret_ev = 0;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if (ext_status == NULL)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        payload.ext_status = ext_status;

        /* Send event to QS InternalThread task, to create the session.
         * we used sync post timeout becasuse UEI reset library function taking more than normal timeout value */
        ucos_status = OSQEasyPostSyncTimeout(&payload,
                                 sizeof(payload),
                                 QSTHREAD_GetOSQ(),
                                 OSGetTaskID(),
                                 QS_INTERNAL_TASK_ID,
                                 QS_EV_RESET,
                                 &ret_ev,
                                 (void *)&ret_pl,
                                 sizeof(ret_pl),
                                 OS_NO_TIMEOUT);

        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Sync post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }

        QS_DBG_INFO("Status[0x%X] Ext[0x%X]",
                        ret_pl.status,
                        *ext_status);

        ret_status = ret_pl.status;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}
