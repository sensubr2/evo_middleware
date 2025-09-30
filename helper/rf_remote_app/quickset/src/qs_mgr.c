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
*  File Name           :  qs_mgr.c
*  Author              :  Uvaraja Pandian
*
*  Description         :  Quickset realted manager functionalities.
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

#include "uapi.h"
#include "uapi_wrapper.h"

/* Intramodule includes */
#include "qs_type.h"
#include "qs.h"
#include "qs_int.h"
#include "qs_debug.h"
#include "qs_ir.h"
#include "qs_session.h"
#include "quickset.h"
#include "qs_mgr.h"
#include "qs_payload.h"

QS_INFO f_qs_info;

static QS_STRING QS_MGR_ConvertDBModetoString(_in_ QS_DB_MODE db_mode);

QS_API_STATUS QS_MGR_RegisterCbk(_in_ QS_SIGNAL_CBK signal_cbk, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if (ext_status == NULL)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        if (f_qs_info.is_started != QS_TRUE)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("QS not initialized", ret_status);
            break;
        }

        f_qs_info.signal_cbk = signal_cbk;
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS Register Cbk[0x%X]", signal_cbk);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_Init(_in_ QS_STRING db_path, _in_ QS_DB_MODE session_mode, _in_ QS_LOCALE_INFO *qs_locale, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_INVALID_PARAMETER;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    errno_t error_status = EOK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if ((db_path == NULL)
                || (db_path[0] == '\0')
                || (session_mode != QS_DB_MODE_LOCAL)
                || (qs_locale == NULL)
                || (qs_locale->region[0] == '\0')
                || (ext_status == NULL))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        QS_DBG_INFO("Path[%s] qs_state[%d] Mode[%d] Region[%s]",
                    db_path, f_qs_info.is_started, session_mode, qs_locale->region);

        /*QS State validation*/
        if (f_qs_info.is_started == QS_TRUE)
        {
            /*TODO: Any change in the path or mode should be handled later*/
            ret_status = QS_API_STATUS_SUCCESS;
            QS_DBG_ERROR("QS already started", ret_status);
            break;
        }

        /*Store the data to the qs*/
        error_status = strncpy_s(f_qs_info.qs_db, QS_MAX_DB_STRING_LENGTH, db_path, strlen(db_path));
        if (error_status != EOK)
        {
            QS_DBG_ERROR("strncpy db Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        /*TODO: Need to validate the region*/
        error_status = strncpy_s(f_qs_info.qs_locale.region, QS_MAX_STRING_LOCALE_LENGTH, qs_locale->region, strlen(qs_locale->region));
        if (error_status != EOK)
        {
            QS_DBG_ERROR("strncpy region Failed", error_status);
        }

        /*Start the QS library*/
        uei_status = QUICKSET_Start(db_path);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            QS_DBG_ERROR("QS Start Failed", uei_status);
            break;
        }

        uei_status = QUICKSET_SetRegion(session_mode, qs_locale->region);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            QS_DBG_ERROR("QS Region setting Failed", uei_status);
            break;
        }

        ret_status = QSIR_RegisterModuleSetup();
        if (ret_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, ret_status);
            QS_DBG_ERROR("QS IR Register Failed", ret_status);
            break;
        }

        QSESSION_Init();

        f_qs_info.is_started = QS_TRUE;
        f_qs_info.db_mode = session_mode;
        f_qs_info.signal_cbk = NULL;
        f_qs_info.qs_diagnostic_req = FALSE;
        memzero_s(f_qs_info.diag_data.tv_codeset, QS_MAX_CODESET_NAME_LENGTH);
        memzero_s(f_qs_info.diag_data.volume_lock, QS_MAX_CODESET_NAME_LENGTH);
        memzero_s(f_qs_info.diag_data.amp_codeset, QS_MAX_CODESET_NAME_LENGTH);
        ret_status = QS_API_STATUS_SUCCESS;
    } while(0);

    QS_DBG_MILESTONE("QS Started State[%d] Path[%s] qs_state[%d] Mode[%d] Region[%s]",
                    f_qs_info.is_started, db_path, f_qs_info.is_started, session_mode, qs_locale->region);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_Stop(_out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (ext_status == NULL)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        /*Validate whether the qs module is started or not*/
        if (f_qs_info.is_started != QS_TRUE)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("QS Not started", ret_status);
            break;
        }

        uei_status = QUICKSET_Stop();
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS Stop Failed", uei_status);
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }

        ret_status = QS_API_STATUS_SUCCESS;
        f_qs_info.is_started = QS_FALSE;
        f_qs_info.db_mode = QS_DB_MODE_INVALID;
        f_qs_info.qs_diagnostic_req = FALSE;
        memzero_s(f_qs_info.diag_data.tv_codeset, QS_MAX_CODESET_NAME_LENGTH);
        memzero_s(f_qs_info.diag_data.volume_lock, QS_MAX_CODESET_NAME_LENGTH);
        memzero_s(f_qs_info.diag_data.amp_codeset, QS_MAX_CODESET_NAME_LENGTH);
    } while (0);

    QS_DBG_MILESTONE("QS Stopped State[%d]", f_qs_info.is_started);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_CreateSession(_in_ QS_SESSION_PARAM *session_param, _out_ QS_SESSION_HANDLE *session_handle, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_CONTROLLER_TYPE contrlr_type = QS_CONTROLLER_TYPE_AUTO;
    QS_PL_AUTO_DISCOVERY pl_discovery = { 0 };
    QS_UINT32 event = QS_EV_INT_DISCOVERY_AUTO;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if ((session_param == NULL)
            || (ext_status == NULL)
            || (session_handle == NULL))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        /*Validate whether the qs module is started or not*/
        if (f_qs_info.is_started != QS_TRUE)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("QS Not started", ret_status);
            break;
        }

        /* if diagnostic information quried then disable it here  before go for createsession and make diag data structure as zero */
        f_qs_info.qs_diagnostic_req = FALSE;
        memzero_s(f_qs_info.diag_data.tv_codeset, QS_MAX_CODESET_NAME_LENGTH);
        memzero_s(f_qs_info.diag_data.volume_lock, QS_MAX_CODESET_NAME_LENGTH);
        memzero_s(f_qs_info.diag_data.amp_codeset, QS_MAX_CODESET_NAME_LENGTH);

        /*Create session*/
        ret_status = QSESSION_Create(session_param, &contrlr_type, session_handle, ext_status);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS create session", ret_status);
            break;
        }

        /*Post msg to the thread*/
        if(contrlr_type == QS_CONTROLLER_TYPE_AUTO)
        {
            event = QS_EV_INT_DISCOVERY_AUTO;
        }
        else
        {
            event = QS_EV_INT_DISCOVERY_MANUAL_OSM;
        }

        pl_discovery.session_handle = *session_handle;
        QS_SendSelfPostEventAsync(event, &pl_discovery, sizeof(pl_discovery));

        QS_DBG_MILESTONE("QS Create Session Handle[%d] contrlr_type[%d]", *session_handle, contrlr_type);

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_DestroySession(_in_ QS_SESSION_HANDLE session_handle, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if ((session_handle == QS_INVALID_SESSION_HANDLE)
            || (ext_status == NULL))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        if (f_qs_info.is_started != QS_TRUE)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("QS Not started", ret_status);
            break;
        }

        /*Destroy session*/
        ret_status = QSESSION_Destroy(session_handle, ext_status);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS Destroy session", ret_status);
            break;
        }

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS Destroy Session Handle[%d]", session_handle);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_DoAutoDiscovery(_in_ QS_SESSION_HANDLE session_handle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_DoAutoDiscovery(qs_session);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Auto discovery Failed", ret_status);
            break;
        }
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS DoAutoDiscovery Session Handle[%d]", session_handle);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_GetDeviceInfo(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_UINT32 start_offset,
                                _in_ QS_UINT32 request_count, _out_ QS_DEVICE_INFO *device_info,
                                _out_ QS_UINT32 *device_info_len)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;
    QS_UINT32 count = 0;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if ((session_handle == QS_INVALID_SESSION_HANDLE)
            || (device_info == NULL)
            || (device_info_len == NULL)
            || (request_count == 0))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_GetDeviceInfo(qs_session, start_offset,
                                            request_count, device_info, &count);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Get device info Failed", ret_status);
            break;
        }
        *device_info_len = count;
    } while (0);

    QS_DBG_MILESTONE("QS GetDeviceInfo Session Handle[%d] Start[%d] Count[%d] Length[%d]",
                            session_handle, start_offset, request_count, count);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_AddDevice(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_DEVICE_INFO *device_info)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_AddDevice(qs_session, device_info);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Get device info Failed", ret_status);
            break;
        }
    } while (0);

    QS_DBG_MILESTONE("QS AddDevice Session Handle[%d]", session_handle);
    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_NotifyCBCodesetBinary(_in_ QS_PAYLOAD_IR_CB *ir_cb_codeset)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;
    QS_SESSION_HANDLE session_handle = QS_INVALID_SESSION_HANDLE;

    QS_DBG_ENTRY_EXIT("Enter");

    do
    {
        ret_status = QSESSION_GetActiveSessionHandle(&session_handle);
        if(ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Get default session handle info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if((ret_status != QS_API_STATUS_SUCCESS) || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_DownloadCodesetBinary(qs_session, ir_cb_codeset);
        if(ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Download codeset Binary Failed", ret_status);
            break;
        }
    } while (0);

    RF4CEAPP_Free(ir_cb_codeset->image);
    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QS_MGR_RAPINotifyCBDataReceived(_in_ QS_RAPI_DATA *rapi_data)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;
    QS_SESSION_HANDLE session_handle = QS_INVALID_SESSION_HANDLE;

    QS_DBG_ENTRY_EXIT("Enter");

    do
    {
        if (rapi_data == NULL)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Parameter failed", ret_status);
            break;
        }

        if(f_qs_info.qs_diagnostic_req == TRUE )
        {
            QS_DBG_INFO("Remote ID[%d] Data Length[%d]", rapi_data->remote_id, rapi_data->record_length);
            ret_status = QSESSION_RAPINotifyDiagnosticInfo(rapi_data);
            if(ret_status != QS_API_STATUS_SUCCESS)
            {
                QS_DBG_ERROR("RAPI Diagnostic Notify failed", ret_status);
            }
            break;
        }

        QS_DBG_INFO("Remote ID[%d] Data Length[%d]", rapi_data->remote_id, rapi_data->record_length);
        ret_status = QSESSION_GetActiveSessionbyRemoteId(rapi_data->remote_id, &session_handle);
        if(ret_status != QS_API_STATUS_SUCCESS)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Remote Id failed", ret_status);
            break;
        }

        QS_DBG_INFO("session_handle[%d]", session_handle);
        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if((ret_status != QS_API_STATUS_SUCCESS) || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_RAPINotifyCBDataReceived(qs_session, rapi_data);
        if(ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Download codeset Binary Failed", ret_status);
            break;
        }
    } while (0);

    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QS_MGR_WakeupConfirmed(_in_ QS_SESSION_HANDLE session_handle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;

    QS_DBG_ENTRY_EXIT("Enter");

    do
    {
        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if((ret_status != QS_API_STATUS_SUCCESS) || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_WakeupConfirmed(qs_session);
        if(ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Download codeset Binary Failed", ret_status);
            break;
        }
    } while (0);

    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QS_MGR_NotifySignalCbk(QS_SESSION_HANDLE session_handle, QS_SIGNAL_TYPE type, QS_SIGNAL_PAYLOAD *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        if (f_qs_info.signal_cbk != NULL)
        {
            f_qs_info.signal_cbk(session_handle, type, payload);
            ret_status = QS_API_STATUS_SUCCESS;
        }
    } while (0);

    QS_DBG_MILESTONE("QS Notified Session Handle[%d] type[%d]", session_handle, type);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_DoManualDiscovery(_in_ QS_SESSION_HANDLE session_handle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_DoManualDiscovery(qs_session);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Manual discovery Failed", ret_status);
            break;
        }
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS DoManualDiscovery Session Handle[%d]", session_handle);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_PrepareBrandInfo(_in_ QS_SESSION_HANDLE session_handle,
                                            _in_ QS_BRAND_LIST_TYPE brand_type,
                                            _in_ QS_STRING filter_string,
                                            _out_ QS_UINT32 *total_brand_count)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;
    QS_UINT32 count = 0;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_PrepareBrandInfo(qs_session, brand_type, filter_string, &count);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Prepare Brand List Failed", ret_status);
            break;
        }
        *total_brand_count = count;
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS PrepareList Session Handle[%d] count[%d]", session_handle, count);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_GetBrandInfo(_in_ QS_SESSION_HANDLE session_handle,
                                            _in_ QS_BRAND_LIST_TYPE brand_type,
                                            _in_ QS_UINT32 start_offset,
                                            _in_ QS_UINT32 request_count,
                                            _out_ QS_BRAND_INFO *brand_info,
                                            _out_ QS_UINT32 *total_brand_count)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;
    QS_UINT32 count = 0;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_GetBrandInfo(qs_session,
                                                brand_type,
                                                start_offset,
                                                request_count,
                                                brand_info,
                                                &count);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Get Brand Info Failed", ret_status);
            break;
        }
        *total_brand_count = count;
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS GetBrandInfo Session Handle[%d] count[%d]", session_handle, count);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_SelectBrandInfo(_in_ QS_SESSION_HANDLE session_handle,
                                            _in_ QS_BRAND_LIST_TYPE brand_type,
                                            _in_ QS_BRAND_INFO *brand_info)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_SelectBrandInfo(qs_session, brand_type, brand_info);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Select Brand Info Failed", ret_status);
            break;
        }
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS SelectBrandInfo Session Handle[%d] brand_type[%d]", session_handle, brand_type);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_ManualKeyValidation(_in_ QS_SESSION_HANDLE session_handle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;

    QS_DBG_ENTRY_EXIT("Enter");

    do
    {
        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if((ret_status != QS_API_STATUS_SUCCESS) || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_ManualKeyValidation(qs_session);
        if(ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Download codeset Binary Failed", ret_status);
            break;
        }
    } while (0);

    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QS_MGR_ReportKeyValidationResult(_in_ QS_SESSION_HANDLE session_handle,
                                            _in_ QS_BOOL validation_result)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_ReportKeyValidationResult(qs_session, validation_result);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Select Brand Info Failed", ret_status);
            break;
        }
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS QS_MGR_ReportKeyValidationResult Session Handle[%d] validation_result[%d]", session_handle, validation_result);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_Restore(_in_ QS_SESSION_HANDLE session_handle,
                                            _out_ QS_BOOL *restore_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;
    QS_BOOL status = QS_FALSE;
    QS_PL_DO_REMOTE_RESTORE pl_do_restore = { 0 };

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        QS_DBG_INFO("restore_state[%d] session_state[%d] lastSessionStatus[%d]",
                        qs_session->restore_info.restore_state,
                        qs_session->session_state,
                        qs_session->last_download_info.session_status);

        if ((QS_INT_RESTORE_STATE_COMPLETED == qs_session->restore_info.restore_state)
                || ((qs_session->session_state == QS_SESSION_STATE_COMPLETED)
                        && (qs_session->last_download_info.session_status != QS_SESSION_STATUS_FAILURE)))
        {
            status = QS_FALSE;
        }
        else
        {
            if((qs_session->session_state < QS_SESSION_STATE_CODESET_FETCHED)
                || (qs_session->restore_info.is_record_collected == QS_TRUE 
                            && (qs_session->restore_info.remote_prop.volume_lock == QSIR_GetVolumeKeyLockFromDeviceType(qs_session->cur_dev_type))))
            {
                qs_session->restore_info.restore_state = QS_INT_RESTORE_STATE_NOT_REQUIRED;
                status = QS_FALSE;
            }
            else if ((qs_session->restore_info.restore_state == QS_INT_RESTORE_STATE_STARTED)
                        || (qs_session->restore_info.restore_state == QS_INT_RESTORE_STATE_IN_PROGRESS))
            {
                qs_session->restore_info.restore_state = QS_INT_RESTORE_STATE_IN_PROGRESS;
                status = QS_TRUE;
            }
            else if (qs_session->restore_info.restore_state == QS_INT_RESTORE_STATE_NOT_TRIGGERED)
            {
                if (qs_session->last_download_info.session_status == QS_SESSION_STATUS_FAILURE)
                {
                    qs_session->restore_info.restore_state = QS_INT_RESTORE_STATE_STARTED;
                    status = QS_TRUE;
                    /*Post msg to the thread*/
                    pl_do_restore.session_handle = session_handle;
                    QS_SendSelfPostEventAsync(QS_EV_INT_REMOTE_RESTORE, &pl_do_restore, sizeof(pl_do_restore));
                }
            }
        }

        *restore_status = status;

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS Restore Session Handle[%d] Status[%d]", session_handle, *restore_status);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;

}

QS_API_STATUS QS_MGR_RestoreRemote(_in_ QS_SESSION_HANDLE session_handle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (session_handle == QS_INVALID_SESSION_HANDLE)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if ((ret_status != QS_API_STATUS_SUCCESS)
            || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }

        ret_status = QSESSION_DoRemoteRestore(qs_session);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Remote Restore Failed", ret_status);
            break;
        }

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_MILESTONE("QS RestoreRemote Session Handle[%d]", session_handle);
    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_GetDBVersion(_in_ QS_DB_MODE mode, _in_ QS_UINT32 version_len, _out_ QS_STRING db_version, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if (f_qs_info.is_started != QS_TRUE)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("QS Not started", ret_status);
            break;
        }

        /*Param Validation*/
        if ((db_version == NULL)
            || (mode != QS_DB_MODE_LOCAL)
            || (ext_status == NULL)
            || (version_len == 0))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        uei_status = QUICKSET_GetDBVersion(mode, version_len, db_version);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS DB version Failed", uei_status);
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }
        QS_DBG_MILESTONE("QS DB mode[%d] version[%s]", mode, db_version);
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_GetVersion(_in_ QS_DB_MODE mode, _in_ QS_UINT32 version_len, _out_ QS_STRING qs_version, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        if (f_qs_info.is_started != QS_TRUE)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("QS Not started", ret_status);
            break;
        }

        /*Param Validation*/
        if ((qs_version == NULL)
            || (mode != QS_DB_MODE_LOCAL)
            || (ext_status == NULL)
            || (version_len == 0))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        uei_status = QUICKSET_GetVersion(mode, version_len, qs_version);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS DB version Failed", uei_status);
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }
        QS_DBG_MILESTONE("QS DB mode[%d] version[%s]", mode, qs_version);
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_GetVendorInfo(_out_ QS_STRING info_str, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_UINT16 str_length = 0;
    QS_INT32 uapi_version = 0;
    QS_INT32 chars_count = 0;
    errno_t error_status = EOK;
    QS_STRING dbmode_string = NULL;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (info_str == NULL)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        /* UAPI library version */
        chars_count = sprintf(&info_str[str_length], "UAPI LIB VER:");
        str_length += chars_count;
        if(UAPI_SUCCESS == Uapi_Wrapper_GetVersion(&uapi_version))
        {
            chars_count = sprintf(&info_str[str_length], "%d.%d.%04d",
                                  ((uapi_version >> QS_BITS_IN_THREE_BYTES) & QS_BYTE_MASK),
                                  ((uapi_version >> QS_BITS_IN_SHORT) & QS_BYTE_MASK),
                                  ((uapi_version) & QS_SHORT_MASK));
            str_length += chars_count;
        }

        /* QSET library version */
        chars_count = sprintf(&info_str[str_length], ", QSET LIB VER:");
        str_length += chars_count;
        ret_status = QS_MGR_GetVersion(QS_DB_MODE_LOCAL, QS_MAX_VERSION_LENGTH, &info_str[str_length], ext_status);
        if (ret_status == QS_API_STATUS_SUCCESS)
        {
            str_length = strlen(info_str);
        }
        QS_DBG_INFO("QS_MGR_GetVersion status:%d ext_status:%d", ret_status, *ext_status);

        /* QSET DB version */
        chars_count = sprintf(&info_str[str_length], ", QSET DB VER:");
        str_length += chars_count;
        ret_status = QS_MGR_GetDBVersion(QS_DB_MODE_LOCAL, QS_MAX_DB_VERSION_LENGTH, &info_str[str_length], ext_status);
        if (ret_status == QS_API_STATUS_SUCCESS)
        {
            str_length = strlen(info_str);
        }
        QS_DBG_INFO("QS_MGR_GetDBVersion status:%d ext_status:%d", ret_status, *ext_status);

        /* QSET DB MODE */
        dbmode_string = QS_MGR_ConvertDBModetoString(f_qs_info.db_mode);
        if (dbmode_string != NULL)
        {
            chars_count = sprintf(&info_str[str_length], ", QSET DB MODE:");
            str_length += chars_count;
            error_status = strncpy_s(&info_str[str_length], QS_MAX_STRING_LOCALE_LENGTH, dbmode_string, strlen(dbmode_string));
            if(error_status == EOK)
            {
                str_length = strlen(info_str);
            }
            QS_DBG_INFO("Region error_status:%d ext_status:%d", error_status, *ext_status);
        }

        /* QSET Region */
        chars_count = sprintf(&info_str[str_length], ", QSET REGION:");
        str_length += chars_count;
        error_status = strncpy_s(&info_str[str_length], QS_MAX_STRING_LOCALE_LENGTH, f_qs_info.qs_locale.region, strlen(f_qs_info.qs_locale.region));
        if (error_status == EOK)
        {
            str_length = strlen(info_str);
        }
        QS_DBG_INFO("Region error_status:%d ext_status:%d", error_status, *ext_status);

        info_str[str_length] = '\0';
        QS_DBG_MILESTONE("QS DB info str[%s]", info_str);

    } while (0);
    /* return status made success to pass partial strings to application */
    ret_status = QS_API_STATUS_SUCCESS;
    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

static QS_STRING QS_MGR_ConvertDBModetoString(_in_ QS_DB_MODE db_mode)
{
    QS_STRING qs_dbmode = NULL;

    switch(db_mode)
    {
        case QS_DB_MODE_LOCAL:
        {
            qs_dbmode = "LOCAL";
        }
        break;


        case QS_DB_MODE_ONLINE:
        {
            qs_dbmode = "ONLINE";
        }
        break;

        default:
        {
            qs_dbmode = "INVALID";
        }
        break;
    }
    return qs_dbmode;
}

QS_API_STATUS QS_MGR_TriggerDiagnosticInfo(_in_ QS_INT8 *deviceID, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /* TODO  need to move device Id to remote ID convertion code to here and pass remoteId to QSESSION_TriggerDiagnosticInfo*/
        uei_status = QSESSION_TriggerDiagnosticInfo(deviceID);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS Trigger Dignostic Info Failed", uei_status);
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_QUICKSET, uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }
        QS_DBG_MILESTONE("QS Triggered Dignostic Info");
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}


QS_API_STATUS QS_MGR_GetDiagnosticInfo(_in_ QS_INT8 *deviceID, _in_ QS_DIAGNOSTIC_DATA *diag_info, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /* TODO  need to move device Id to remote ID convertion code to here and pass remoteId to QSESSION_GetDiagnosticInfo */
        uei_status = QSESSION_GetDiagnosticInfo(deviceID, diag_info);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS Trigger Dignostic Info Failed", uei_status);
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_QUICKSET, uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }
        QS_DBG_MILESTONE("QS Triggered Dignostic Info");
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

QS_API_STATUS QS_MGR_HandleTimerExpiry(_in_ QS_SESSION_HANDLE session_handle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;
    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if((ret_status != QS_API_STATUS_SUCCESS) || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }
        ret_status = QSESSION_HandleTimerExpiry(qs_session);
        if(ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Download codeset Binary Failed", ret_status);
            break;
        }
    } while (0);
    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QS_MGR_HandleWakeupTimerExpiry(_in_ QS_SESSION_HANDLE session_handle)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;
    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        ret_status = QSESSION_GetSessionInfo(session_handle, &qs_session);
        if((ret_status != QS_API_STATUS_SUCCESS) || (qs_session == NULL))
        {
            QS_DBG_ERROR("Session Info Failed", ret_status);
            break;
        }
        ret_status = QSESSION_HandleWakeupTimerExpiry(qs_session);
        if(ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Download codeset Binary Failed", ret_status);
            break;
        }
    } while (0);
    QS_DBG_ERROR("Return ", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QS_MGR_Reset(_out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        /*Param Validation*/
        if (ext_status == NULL)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        /*Validate whether the qs module is started or not*/
        if (f_qs_info.is_started != QS_TRUE)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("QS Not started", ret_status);
            break;
        }

        /* After quickset factory reset, need to do in the order (reset,stop,start) refered from quickset refernce code */
        uei_status = QUICKSET_Reset();
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS Reset Failed", uei_status);
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }

        /*Stop the QS library*/
        uei_status = QUICKSET_Stop();
        /* Below checking is done by refering from quickset refernce code function name is qsp_stb_initialize */
        if ((uei_status != QS_INTERNAL_STATUS_SUCCESS) && (QS_INTERNAL_UEI_UNINTIALIZED_ERROR != uei_status))
        {
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            QS_DBG_ERROR("QS Stop Failed", uei_status);
            break;
        }

        /*Start the QS library*/
        uei_status = QUICKSET_Start(f_qs_info.qs_db);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            QS_DBG_ERROR("QS Start Failed", uei_status);
            break;
        }

        uei_status = QUICKSET_SetRegion(f_qs_info.db_mode,f_qs_info.qs_locale.region);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            QS_DBG_ERROR("QS Region setting Failed", uei_status);
            break;
        }

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ERROR("Return", ret_status);
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

