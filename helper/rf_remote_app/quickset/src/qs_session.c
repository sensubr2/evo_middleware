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
*  File Name           :  qs_session.c
*  Author              :  Uvaraja Pandian
*
*  Description         :  This file handles all session related operations and controlling the states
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
#include "safe_lib.h"

/* Intramodule includes */
#include "rf4ceapp_common.h"
#include "rf4ceapp_types.h"
#include "rf4ceapp_utils.h"
#include "qs_config.h"
#include "qs_type.h"
#include "qs.h"
#include "qs_int.h"
#include "qs_debug.h"
#include "quickset.h"
#include "qs_payload.h"
#include "qs_notify.h"
#include "qs_ir.h"

#include "ueic_defs.h"

#define QS_INCREMENT_RECORD_COUNT(X)        (++X)
#define QS_DECREMENT_RECORD_COUNT(X)        (--X)
#define QS_RESET_RAPI_SETRECORD_COUNT(X)    (X = 0)
#define QS_MAX_RECORD_COUNT                 (3)

static QS_UINT32 GetUniqueSessionId(void);
static QS_API_STATUS GetFreeSession(_out_ QS_SESSION **session);
static QS_API_STATUS ReleaseSession(_in_out_ QS_SESSION *session, _out_ QS_UINT32 *ext_status);
static void QSESSION_ValidationTrigger(_in_ QS_SESSION *qs_session);
static void ResetRestoreStatus(QS_SESSION *session);
static void ParseRAPIDataVolumeLockUpdateSession(_in_out_ QS_SESSION *session, _in_ QS_RAPI_DATA *rapi_data);
static void UpdateLastCodesetToSession(QS_SESSION *session, QS_INT8 *codeset_name);
static void ParseRAPIDataVolumeLockUpdateDiagInfo(_in_ QS_DIAGNOSTIC_DATA *diag_data, _in_ QS_RAPI_DATA *rapi_data);
static QS_STRING ConvertVolumelockValueToString(_in_ QS_VOLUME_LOCK_KEY_VALUE volume_lock);
static void QuicksetAlarmCbk(SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle);
static void QuicksetWakeupAlarmCbk(SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle);

extern QS_INFO f_qs_info;

static QS_UINT32 GetUniqueSessionId(void)
{
    static QS_UINT32 unique_session_id = 0;

    unique_session_id++;
    if(unique_session_id > MAX_SESSION_IDENTIFIER_VALUE)
    {
        unique_session_id = 1;
    }

    return unique_session_id;
}

static QS_API_STATUS ReleaseSession(_in_out_ QS_SESSION *session, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_SUCCESS;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;

    QS_DBG_ENTRY_EXIT("Enter");
    /*
     * Flush the message queue before restoring the volume lock.
     * This will make sure the further message in queue will not be sent to the remote anyother ok keys
     */
    if(0 != session->rapi_info.rapi_setrecord_count)
    {
        QS_DBG_INFO("UAPI Flush Message");
        UAPI_flushMsgQ(session->remote_id);
        QS_DBG_INFO("discovery_info.type[%d]",session->discovery_info.type);
        if(session->discovery_info.type == QS_CONTROLLER_TYPE_AUTO)
        {
            QUICKSET_RemoveDevice(session);
        }
    }

    if(session->uei_handle != QS_INVALID_UEI_SESSION_HANDLE)
    {
        uei_status = QUICKSET_ReleaseSession(session->uei_handle);

        if(uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            QS_DBG_ERROR("Release session failed", uei_status);
        }
        else
        {
            session->uei_handle = QS_INVALID_UEI_SESSION_HANDLE;
        }
    }

    /*Freeup the allocated memory*/
    if (session->discovery_info.type == QS_CONTROLLER_TYPE_MANUAL_OSM)
    {
        if (session->discovery_info.data.osm_model.info[QS_INT_POPULAR_BRAND_INDEX].brand_info != NULL)
        {
            RF4CEAPP_Free(session->discovery_info.data.osm_model.info[QS_INT_POPULAR_BRAND_INDEX].brand_info);
            session->discovery_info.data.osm_model.info[QS_INT_POPULAR_BRAND_INDEX].brand_info = NULL;
            session->discovery_info.data.osm_model.info[QS_INT_POPULAR_BRAND_INDEX].total_brand_count = 0;
        }

        if (session->discovery_info.data.osm_model.info[QS_INT_OTHER_BRAND_INDEX].brand_info != NULL)
        {
            RF4CEAPP_Free(session->discovery_info.data.osm_model.info[QS_INT_OTHER_BRAND_INDEX].brand_info);
            session->discovery_info.data.osm_model.info[QS_INT_OTHER_BRAND_INDEX].brand_info = NULL;
            session->discovery_info.data.osm_model.info[QS_INT_OTHER_BRAND_INDEX].total_brand_count = 0;
        }
    }

    session->session_state = QS_SESSION_STATE_NONE;
    session->is_used = QS_FALSE;
    session->cur_dev_type = QS_DEVICE_TYPE_INVALID;
    session->session_handle = QS_INVALID_SESSION_HANDLE;
    session->remote_id = INVALID_REMOTE_ID;
    session->alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
    session->wakeup_alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;

    session->session_param.device_type = QS_DEVICE_TYPE_INVALID;
    session->session_param.edid_length = 0;
    memzero_s(session->session_param.target_deviceID, QS_MAX_TARGET_DEVICE_LENGTH);
    session->discovery_info.type = QS_CONTROLLER_TYPE_AUTO;
    session->discovery_info.data.auto_discovery.max_value = 0;
    ResetRestoreStatus(session);

    QS_RESET_RAPI_SETRECORD_COUNT(session->rapi_info.rapi_setrecord_count);
    if(session->session_param.edid != NULL)
    {
        RF4CEAPP_Free(session->session_param.edid);
        session->session_param.edid = NULL;
    }

    session->key_validation_info.codesets_total = 100;
    session->key_validation_info.codesets_completed = 0;
    session->key_validation_info.osm_test_key = 0;
    memzero_s(session->key_validation_info.osm_cur_codesetname, QS_MAX_CODESET_NAME_LENGTH);
    session->key_validation_info.validation_result = QS_KEY_VALIDATION_FAILURE;
    session->key_validation_info.keyvalidation_only = QS_FALSE;

    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

static QS_API_STATUS GetFreeSession(QS_SESSION **session)
{
    QS_API_STATUS ret_status = QS_API_STATUS_SESSION_NOT_AVAILABLE;
    QS_UINT32 loop_count = 0;

    QS_DBG_ENTRY_EXIT("Enter");
    for (loop_count = 0; loop_count < QS_MAX_SESSION; loop_count++)
    {
        if (f_qs_info.qs_session[loop_count].is_used == QS_FALSE)
        {
            *session = &f_qs_info.qs_session[loop_count];
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }
    }
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}

static void ResetRestoreStatus(QS_SESSION *session)
{
    QS_DBG_ENTRY_EXIT("Enter");
    session->restore_info.restore_state = QS_INT_RESTORE_STATE_INVALID;
    session->restore_info.restore_status = QS_RESTORE_STATUS_UNDEF;
    session->restore_info.is_record_collected = QS_FALSE;
    session->last_codeset_downloaded.volume_lock = QS_VOLUME_LOCK_KEY_VALUE_INVALID;
    session->restore_info.remote_prop.volume_lock = QS_VOLUME_LOCK_KEY_VALUE_INVALID;
    memzero_s(session->restore_info.remote_prop.amp_codeset, QS_MAX_CODESET_NAME_LENGTH);
    memzero_s(session->restore_info.remote_prop.tv_codeset, QS_MAX_CODESET_NAME_LENGTH);
    memzero_s(session->last_codeset_downloaded.codeset, QS_MAX_CODESET_NAME_LENGTH);
    session->last_download_info.session_status = QS_SESSION_STATUS_SUCCESS;
    session->last_download_info.error_no = 0;
    QS_DBG_ENTRY_EXIT("Exit");
}

static void UpdateLastCodesetToSession(QS_SESSION *session, QS_INT8 *codeset_name)
{
    QS_DBG_ENTRY_EXIT("Enter");
    strncpy_s(session->last_codeset_downloaded.codeset, QS_MAX_CODESET_NAME_LENGTH, codeset_name, strlen(codeset_name));
    QS_DBG_ENTRY_EXIT("Exit");
}

static void ParseRAPIDataVolumeLockUpdateSession(_in_out_ QS_SESSION *session, _in_ QS_RAPI_DATA *rapi_data)
{
    QS_DBG_ENTRY_EXIT("Enter");
    if (rapi_data->record_data[8] == QS_VOLUME_LOCK_KEY_VALUE_STB)
    {
        session->restore_info.is_record_collected = QS_TRUE;
        session->restore_info.remote_prop.volume_lock = rapi_data->record_data[14];
    }
    QS_DBG_ENTRY_EXIT("Exit");
}

static void ParseRAPIDataVolumeLockUpdateDiagInfo(_in_ QS_DIAGNOSTIC_DATA *diag_data, _in_ QS_RAPI_DATA *rapi_data)
{
    QS_STRING volume_lock_string = NULL;
    errno_t error_status = EOK;
    QS_UINT32 i=0;
    QS_UINT8 *data = &rapi_data->record_data[0];
    QS_UINT16 codeset_value=0;

    QS_DBG_ENTRY_EXIT("Enter");

    if (rapi_data->record_data[QS_REMOTE_HEADER_LENGTH + QS_REMOTE_MODE_OFFSET] == QS_VOLUME_LOCK_KEY_VALUE_STB)
    {
        volume_lock_string = ConvertVolumelockValueToString(rapi_data->record_data[QS_REMOTE_HEADER_LENGTH + QS_REMOTE_VOLUMELOCK_OFFSET]);

        error_status = strncpy_s(diag_data->volume_lock,
                                 QS_MAX_CODESET_NAME_LENGTH,
                                 volume_lock_string,
                                 strlen(volume_lock_string));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
        }
        else
        {
            QS_DBG_INFO("QS volume_lock_string[%s]",volume_lock_string);
        }
    }

    for(i=QS_REMOTE_HEADER_LENGTH; (i+QS_REMOTE_INFO_SIZE_PER_DEVICE) < rapi_data->record_length; i+=QS_REMOTE_INFO_SIZE_PER_DEVICE)
    {
        switch(data[i+QS_REMOTE_MODE_OFFSET])
        {
            case QS_VOLUME_LOCK_KEY_VALUE_TV:
            {
                codeset_value = (data[i+QS_REMOTE_CODESET_OFFSET] << 8) + data[i+QS_REMOTE_CODESET_OFFSET+1];
                QS_DBG_INFO("QS tv_codeset[%d]",codeset_value);
                sprintf(&diag_data->tv_codeset[0], "%c%d", QS_CODESET_IDENDIFIER_TV_NORMAL_MODE, codeset_value);
            }
                break;

            case QS_VOLUME_LOCK_KEY_VALUE_AMP:
            {
                codeset_value = (data[i+QS_REMOTE_CODESET_OFFSET] << 8) + data[i+QS_REMOTE_CODESET_OFFSET+1];
                QS_DBG_INFO("QS amp_codeset[%d]",codeset_value);
                sprintf(&diag_data->amp_codeset[0], "%c%d", QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_R, codeset_value);
            }
                break;

            default:
                break;
        }
    }

    QS_DBG_INFO("QS tv_codeset[%s] amp_codeset[%s]",diag_data->tv_codeset, diag_data->amp_codeset);
    QS_DBG_ENTRY_EXIT("Exit");
}

static QS_STRING ConvertVolumelockValueToString(_in_ QS_VOLUME_LOCK_KEY_VALUE volume_lock)
{
    QS_STRING volume_lock_string = NULL;

    switch( volume_lock )
    {
        case QS_VOLUME_LOCK_KEY_VALUE_TV:
            volume_lock_string = "TV";
        break;

        case QS_VOLUME_LOCK_KEY_VALUE_AMP:
            volume_lock_string = "AMP";
        break;

        case QS_VOLUME_LOCK_KEY_VALUE_STB:
            volume_lock_string = "STB";
        break;

        case QS_VOLUME_LOCK_KEY_VALUE_INVALID:
        default:
            volume_lock_string = "";
        break;
    }

    QS_DBG_INFO("QS volume_lock[%d] volume_lock_string[%s]", volume_lock, volume_lock_string);
    return volume_lock_string;
}

void QSESSION_Init(void)
{
    QS_UINT32 loop_count = 0;
    QS_SESSION *session = NULL;

    for (loop_count = 0; loop_count < QS_MAX_SESSION; loop_count++)
    {
        session = &f_qs_info.qs_session[loop_count];

        session->is_used = QS_FALSE;
        session->session_handle = QS_INVALID_SESSION_HANDLE;
        session->cur_dev_type = QS_DEVICE_TYPE_INVALID;
        session->uei_handle = QS_INVALID_UEI_SESSION_HANDLE;
        session->session_state = QS_SESSION_STATE_NONE;
        session->alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
        session->wakeup_alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
        session->remote_id = INVALID_REMOTE_ID;
        session->session_param.device_type = QS_DEVICE_TYPE_INVALID;
        session->session_param.edid = NULL;
        session->session_param.edid_length = 0;
        ResetRestoreStatus(session);
        memzero_s(session->session_param.target_deviceID, QS_MAX_TARGET_DEVICE_LENGTH);
        session->discovery_info.type = QS_CONTROLLER_TYPE_AUTO;
        session->discovery_info.data.auto_discovery.max_value = 0;
        QS_RESET_RAPI_SETRECORD_COUNT(session->rapi_info.rapi_setrecord_count);
        session->key_validation_info.codesets_total = 100;
        session->key_validation_info.codesets_completed = 0;
        session->key_validation_info.osm_test_key = 0;
        memzero_s(session->key_validation_info.osm_cur_codesetname, QS_MAX_CODESET_NAME_LENGTH);
        session->key_validation_info.validation_result = QS_KEY_VALIDATION_FAILURE;
        session->key_validation_info.keyvalidation_only = QS_FALSE;

    }
}

QS_API_STATUS QSESSION_GetSessionInfo(_in_ QS_SESSION_HANDLE session_handle, _out_ QS_SESSION **qs_session)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_UINT32 loop_count = 0;

    for (loop_count = 0; loop_count < QS_MAX_SESSION; loop_count++)
    {
        if (f_qs_info.qs_session[loop_count].session_handle == session_handle)
        {
            *qs_session = &(f_qs_info.qs_session[loop_count]);
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }
    }

    return ret_status;
}

QS_API_STATUS QSESSION_GetActiveSessionHandle(_in_ QS_SESSION_HANDLE *session_handle)
{
    QS_UINT32 loop_count = 0;
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;

    for (loop_count = 0; loop_count < QS_MAX_SESSION; loop_count++)
    {
        if (f_qs_info.qs_session[loop_count].is_used == TRUE)
        {
            *session_handle = f_qs_info.qs_session[loop_count].session_handle;
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }
    }

    return ret_status;
}

QS_API_STATUS QSESSION_GetActiveSessionbyRemoteId(_in_ QS_UINT8 remote_id, _out_ QS_SESSION_HANDLE *session_handle)
{
    QS_UINT32 loop_count = 0;
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;

    for (loop_count = 0; loop_count < QS_MAX_SESSION; loop_count++)
    {
        if (f_qs_info.qs_session[loop_count].remote_id == remote_id)
        {
            *session_handle = f_qs_info.qs_session[loop_count].session_handle;
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }
    }

    return ret_status;
}

QS_API_STATUS QSESSION_Create(_in_ QS_SESSION_PARAM *session_param, _out_ QS_CONTROLLER_TYPE *contrlr_type,
                                _out_ QS_SESSION_HANDLE *session_handle, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;
    errno_t error_status = EOK;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    QS_UINT32 extended_status = QS_INTERNAL_STATUS_SUCCESS;

    do
    {
        /*Param Validation*/
        if ((session_param == NULL)
            || (session_handle == NULL)
            || (ext_status == NULL)
            || (contrlr_type == NULL)
            || (session_param->device_type == QS_DEVICE_TYPE_INVALID)
            || ((session_param->edid == NULL) && (session_param->device_type == QS_DEVICE_TYPE_DEFAULT)))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        ret_status = GetFreeSession(&qs_session);
        if(qs_session == NULL)
        {
            ret_status = QS_API_STATUS_SESSION_NOT_AVAILABLE;
            QS_DBG_ERROR("Session not available", error_status);
            break;
        }
        qs_session->is_used = QS_TRUE;

        /*TODO: From the target deviceID get the remote ID*/
        qs_session->session_param.device_type = session_param->device_type;

        error_status = memcpy_s(qs_session->session_param.target_deviceID,
                                    QS_MAX_TARGET_DEVICE_LENGTH, session_param->target_deviceID,
                                    QS_MAX_TARGET_DEVICE_LENGTH);
        if (error_status != EOK)
        {
            QS_DBG_ERROR("memcpy target device Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        QS_DBG_INFO("Edid[0x%X] Edid_length[%d]", session_param->edid, session_param->edid_length);

        if ((session_param->edid != NULL) && (session_param->edid_length != 0))
        {
            qs_session->session_param.edid_length = session_param->edid_length;

            qs_session->session_param.edid = (QS_UINT8 *) RF4CEAPP_Allocate(qs_session->session_param.edid_length);
            if (qs_session->session_param.edid == NULL)
            {
                ret_status = QS_API_STATUS_FAILED;
                QS_DBG_ERROR("Memory failure", ret_status);
                break;
            }

            error_status = memcpy_s(qs_session->session_param.edid,
                                        qs_session->session_param.edid_length,
                                        session_param->edid, session_param->edid_length);
            if (error_status != EOK)
            {
                QS_DBG_ERROR("memcpy edid Failed", error_status);
                /*TODO: Need to analyze what to do if it fails*/
            }

            *contrlr_type = QS_CONTROLLER_TYPE_AUTO;
        }
        else
        {
            *contrlr_type = QS_CONTROLLER_TYPE_MANUAL_OSM;
            qs_session->discovery_info.data.osm_model.info[QS_INT_POPULAR_BRAND_INDEX].brand_info = NULL;
            qs_session->discovery_info.data.osm_model.info[QS_INT_POPULAR_BRAND_INDEX].total_brand_count = 0;
            qs_session->discovery_info.data.osm_model.info[QS_INT_OTHER_BRAND_INDEX].brand_info = NULL;
            qs_session->discovery_info.data.osm_model.info[QS_INT_OTHER_BRAND_INDEX].total_brand_count = 0;
        }

        uei_status = QUICKSET_GetSession(f_qs_info.db_mode, &qs_session->uei_handle);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS Get session Failed", ret_status);
            *ext_status = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }

        qs_session->remote_id = 0;/*ADDED for Testing by SABARI Need to Do the actual remote id assign */

        qs_session->session_handle = GetUniqueSessionId();
        qs_session->session_state = QS_SESSION_STATE_CREATED;
        qs_session->discovery_info.type = *contrlr_type;
        ResetRestoreStatus(qs_session);
        *session_handle = qs_session->session_handle;
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    if ((ret_status != QS_API_STATUS_SUCCESS)
        && (qs_session != NULL))
    {
        ReleaseSession(qs_session, &extended_status);
        qs_session = NULL;
    }

    return ret_status;
}

QS_API_STATUS QSESSION_Destroy(_in_ QS_SESSION_HANDLE session_handle, _out_ QS_UINT32 *ext_status)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION *qs_session = NULL;

    do
    {
        QSESSION_GetSessionInfo(session_handle, &qs_session);
        if(qs_session == NULL)
        {
            ret_status = QS_API_STATUS_SESSION_NOT_AVAILABLE;
            QS_DBG_ERROR("Session not available", ret_status);
            break;
        }

        ret_status = ReleaseSession(qs_session, ext_status);
    } while (0);

    return ret_status;
}

QS_API_STATUS QSESSION_DoAutoDiscovery(_in_ QS_SESSION *qs_session)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_AUTO_DISCOVERY discovery_data = { 0 };
    QS_UINT32 data_length = 0;
    QS_SIGNAL_PAYLOAD payload;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    errno_t error_status = EOK;

    do
    {
        qs_session->restore_info.restore_status = QS_RESTORE_STATUS_UNDEF;
        qs_session->restore_info.restore_state = QS_INT_RESTORE_STATE_NOT_REQUIRED;

        uei_status = QUICKSET_DoAutoDiscovery(qs_session, &discovery_data, &data_length);
        /*Validate the data received from QS and User*/
        /*To resolve already paired error, First TV paired then go to pair AMP with TV EDID */
        if((qs_session->session_param.device_type != QS_DEVICE_TYPE_DEFAULT) && ((uei_status == QS_INTERNAL_STATUS_SUCCESS) || (uei_status == ueic_already_exists_err)))
        {
            if (discovery_data.device_type != qs_session->session_param.device_type)
            {
                /*Change the session state to complete and mark it as failure*/
                qs_session->session_state = QS_SESSION_STATE_COMPLETED;

                /*Fill the payload*/
                payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
                payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_INT_SESSION, INTERNAL_SESSION_ERROR_STATUS_DEVICE_NOT_MATCHED);
                payload.notify_status.restore = qs_session->restore_info.restore_status;

                /*Notify the signal*/
                QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);

                ret_status = QS_API_STATUS_FAILED;
                QS_DBG_ERROR("Data mismatch status", ret_status);
                break;
            }
        }

        if ((uei_status != QS_INTERNAL_STATUS_SUCCESS)
                || (data_length == 0))
        {
            /*Change the state to completed with failure*/
            qs_session->session_state = QS_SESSION_STATE_COMPLETED;

            /*Fill the payload*/
            if (uei_status == ueic_already_exists_err)
            {
                payload.notify_status.session_status = QS_SESSION_STATUS_ALREADY_CONFIGURED;
                payload.notify_status.error_no = 0;
                ret_status = QS_API_STATUS_SUCCESS;
            }
            else
            {
                payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
                payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
                ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            }
            payload.notify_status.restore = qs_session->restore_info.restore_status;

            QS_DBG_INFO("session_status[%d] error_no[%d] restore[%d]",
                                payload.notify_status.session_status,
                                payload.notify_status.error_no,
                                payload.notify_status.restore);

            /*Notify the signal*/
            QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);

            QS_DBG_ERROR("Discovery Failed", ret_status);

            break;
        }

        /*Update the session about the discovery*/
        qs_session->discovery_info.data.auto_discovery.device_type = discovery_data.device_type;
        qs_session->discovery_info.data.auto_discovery.max_value = 1;
        error_status = strncpy_s(qs_session->discovery_info.data.auto_discovery.brand_name, QS_MAX_DEVICE_NAME_LENGTH, discovery_data.brand_name, strlen(discovery_data.brand_name));
        if(error_status != EOK)
        {
            //TODO if string copy failure need to do final status?
            QS_DBG_ERROR("strncpy Failed", error_status);
        }

        error_status = strncpy_s(qs_session->discovery_info.data.auto_discovery.codeset, QS_MAX_CODESET_NAME_LENGTH, discovery_data.codeset, strlen(discovery_data.codeset));
        if(error_status != EOK)
        {
            //TODO if string copy failure need to do final status?
            QS_DBG_ERROR("strncpy Failed", error_status);
        }

        /*Change the state*/
        qs_session->session_state = QS_SESSION_STATE_LIST_RETRIEVED;
        qs_session->cur_dev_type = discovery_data.device_type;

        /*Fill the payload*/
        payload.device_select.device_type = discovery_data.device_type;
        payload.device_select.device_count = data_length;

        /*Notify the signal*/
        QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_DEVICE_SELECT, &payload);
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    return ret_status;
}

QS_API_STATUS QSESSION_GetDeviceInfo(_in_ QS_SESSION *qs_session, _in_ QS_UINT32 start_offset,
                                _in_ QS_UINT32 request_count, _out_ QS_DEVICE_INFO *device_info,
                                _out_ QS_UINT32 *device_info_len)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    errno_t error_status = EOK;

    do
    {
        if ((qs_session->discovery_info.type != QS_CONTROLLER_TYPE_AUTO)
            || (start_offset > qs_session->discovery_info.data.auto_discovery.max_value)
            || (request_count == 0))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Param", ret_status);
            break;
        }

        *device_info_len = qs_session->discovery_info.data.auto_discovery.max_value;
        device_info[0].device_type = qs_session->discovery_info.data.auto_discovery.device_type;
        device_info[0].index = qs_session->discovery_info.data.auto_discovery.max_value - 1;

        error_status = strncpy_s(&device_info[0].device_name, QS_MAX_DEVICE_NAME_LENGTH,
                            qs_session->discovery_info.data.auto_discovery.brand_name,
                            strlen(qs_session->discovery_info.data.auto_discovery.brand_name));

        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy db Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    return ret_status;
}

QS_API_STATUS QSESSION_AddDevice(_in_ QS_SESSION *qs_session,
                                        _in_ QS_DEVICE_INFO *device_info)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    QS_INT32 result = 0;
    QS_SIGNAL_PAYLOAD payload;

    do
    {
        if ((device_info == NULL)
            || (qs_session->discovery_info.type != QS_CONTROLLER_TYPE_AUTO)
            || (device_info->device_type != qs_session->discovery_info.data.auto_discovery.device_type)
            || (device_info->index != (qs_session->discovery_info.data.auto_discovery.max_value - 1)))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Param", ret_status);
            break;
        }

        strcmp_s(device_info->device_name,
                            strlen(device_info->device_name),
                            qs_session->discovery_info.data.auto_discovery.brand_name,
                            &result);
        if (result != 0)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Compare failed", result);
            /*TODO: Need to analyze what to do if it fails*/
            break;
        }

        uei_status = QUICKSET_AddDevice(qs_session, device_info);
        if(uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;

            /*Change the state to completed with failure*/
            qs_session->session_state = QS_SESSION_STATE_COMPLETED;

            /*Fill the payload*/
            payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
            payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;

            /*Notify the signal*/
            QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);

            QS_DBG_ERROR("Internal Error", uei_status);
            break;
        }
        qs_session->restore_info.restore_state = QS_INT_RESTORE_STATE_NOT_TRIGGERED;
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    return ret_status;
}

QS_API_STATUS QSESSION_DownloadCodesetBinary(_in_ QS_SESSION *qs_session,_in_ QS_PAYLOAD_IR_CB *ir_cb_codeset)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_API_STATUS_SUCCESS;
    QS_UINT8 remote_id = INVALID_REMOTE_ID;
    QS_SIGNAL_PAYLOAD payload = {0,};
    QS_UINT8 volumelock_buffer[QS_TV_VOLUME_LOCK_BUFFER_LENGTH] = {0};
    QS_UINT8 stb_volumelock_buffer[QS_STB_VOLUME_LOCK_BUFFER_LENGTH] = {0};
    errno_t error_status = EOK;
    QS_VOLUME_LOCK_KEY_VALUE vol_lock_value = QS_VOLUME_LOCK_KEY_VALUE_INVALID;
    uint32_t wakeup_alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        remote_id = qs_session->remote_id;

        /*Param Validation*/
        if((ir_cb_codeset == NULL) || (INVALID_REMOTE_ID == remote_id)
                || (ir_cb_codeset->image == NULL) || (ir_cb_codeset->image_len == 0))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        /*Change the state*/
        qs_session->session_state = QS_SESSION_STATE_CODESET_FETCHED;
        QS_RESET_RAPI_SETRECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);

        if (qs_session->restore_info.is_record_collected == QS_FALSE)
        {
            ret_status = QS_RAPI_GetRecord(remote_id);
            if (ret_status != QS_API_STATUS_SUCCESS)
            {
                QS_DBG_ERROR("QS_RAPI_GetRecord Failed", ret_status);
                break;
            }
            QS_INCREMENT_RECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);
        }

        vol_lock_value = QSIR_GetKeyValueFromCodeset(ir_cb_codeset->codeset_name);

        /*
         * The below UAPI API is responsible to delete the previous Quickset downloaded codeset,
         * It will not delete the codeset available in the remote (default)
         * devType = 1 Refers to TV, devType = 2 refers to AMP
         * devCode = 0xFFFF will delete all the TV codesets
         */
        if (vol_lock_value == QS_VOLUME_LOCK_KEY_VALUE_TV)
        {
            uei_status = UAPI_RAPIRemoveUpgrade(remote_id, QS_DEVICE_TYPE_TV, QS_VOLUME_LOCK_KEY_VALUE_INVALID);
            if (uei_status == QS_INTERNAL_STATUS_SUCCESS)
            {
                QS_INCREMENT_RECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);
            }
        }
        else if (vol_lock_value == QS_VOLUME_LOCK_KEY_VALUE_AMP)
        {
            uei_status = UAPI_RAPIRemoveUpgrade(remote_id, QS_DEVICE_TYPE_AMP, QS_VOLUME_LOCK_KEY_VALUE_INVALID);
            if (uei_status == QS_INTERNAL_STATUS_SUCCESS)
            {
                QS_INCREMENT_RECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);
            }
        }

        QS_DBG_INFO("QS is_record_collected[%d] session_state[%d] vol_lock_value[0x%X] uei_status[0x%X]", qs_session->restore_info.is_record_collected, qs_session->session_state, vol_lock_value, uei_status);

        ret_status = QSIR_GetVolumeLockBuffers(ir_cb_codeset->codeset_name,
                                                    vol_lock_value,
                                                    volumelock_buffer,
                                                    stb_volumelock_buffer);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QSIR_GetVolumeLockBuffers Failed", ret_status);
            break;
        }

        uei_status = QS_RAPI_SetRecord(remote_id, ir_cb_codeset->image, ir_cb_codeset->image_len);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("UAPI_RAPISetRecord Failed", uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }
        QS_INCREMENT_RECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);

        uei_status = QS_RAPI_SetRecord(remote_id, stb_volumelock_buffer, QS_STB_VOLUME_LOCK_BUFFER_LENGTH);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("UAPI_RAPISetRecord Failed", uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }
        QS_INCREMENT_RECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);

        uei_status = QS_RAPI_SetRecord(remote_id, volumelock_buffer, QS_TV_VOLUME_LOCK_BUFFER_LENGTH);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("UAPI_RAPISetRecord Failed", uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            break;
        }
        QS_INCREMENT_RECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);

        QS_DBG_INFO("QS rapi_setrecord_count [%d]", qs_session->rapi_info.rapi_setrecord_count);

        UpdateLastCodesetToSession(qs_session, ir_cb_codeset->codeset_name);

        wakeup_alarm_handle = Rf4ceAppSetTimer(RF4CEAPP_WAKEUP_TIMER_DELAY, qs_session->session_handle, QuicksetWakeupAlarmCbk);
        if(wakeup_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            QS_DBG_INFO("Rf4ceAppSetTimer set with wakeup alarm handle: %x", wakeup_alarm_handle);
            qs_session->wakeup_alarm_handle = wakeup_alarm_handle;
        }

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    if( QS_API_STATUS_SUCCESS != ret_status )
    {
        //TODO Need to call flush UAPI to remove the excisting RAPI set record if uei_status is not success

        /*Change the session state to complete and mark it as failure*/
        qs_session->session_state = QS_SESSION_STATE_COMPLETED;

        /*Fill the payload*/
        payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
        payload.notify_status.error_no = ret_status;
        payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;

        QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
    }
    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

static void QuicksetWakeupAlarmCbk(SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle)
{
    QS_DBG_INFO("QuicksetWakeupAlarmCbk: handle %x usrdata %x", handle, user_data_handle);
    if( ERROR_CODE_SUCCESS != QS_SendSelfPostEventAsync(QS_EV_INT_WAKEUP_TIMER_EXPIRED, (void*)&user_data_handle, sizeof(user_data_handle)) )
    {
        QS_DBG_ERROR("QS_SendSelfPostEventAsync Failed %x", user_data_handle);
    }
}

QS_API_STATUS QSESSION_HandleWakeupTimerExpiry(_in_ QS_SESSION *qs_session)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SIGNAL_PAYLOAD payload = {0,};
    errno_t error_status = EOK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        QS_DBG_INFO("QS session_state[%d] restore_state[%d]", qs_session->session_state, qs_session->restore_info.restore_state);
        if((QS_SESSION_STATE_CODESET_FETCHED != qs_session->session_state) &&
            ((QS_SESSION_STATE_RESTORE != qs_session->session_state) || (QS_INT_RESTORE_STATE_STARTED != qs_session->restore_info.restore_state && QS_INT_RESTORE_STATE_IN_PROGRESS != qs_session->restore_info.restore_state)))
        {
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }
        qs_session->wakeup_alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;

        /*Fill the payload*/
        if((QS_INT_RESTORE_STATE_STARTED == qs_session->restore_info.restore_state) || (QS_INT_RESTORE_STATE_IN_PROGRESS == qs_session->restore_info.restore_state))
        {
            payload.wakeup_device.reason = QS_WAKEUP_DEVICE_FOR_RESTORE;
        }
        else
        {
            payload.wakeup_device.reason = QS_WAKEUP_DEVICE_DOWNLOAD_CODESET;
            error_status = strncpy_s(payload.wakeup_device.param, QS_CODESET_NAME_MAX_LENGTH, qs_session->last_codeset_downloaded.codeset, strlen(qs_session->last_codeset_downloaded.codeset));
        }

        /*Fill wakup key values and string */
        payload.wakeup_device.key[0].key = kKey_MENU_SELECT;
        payload.wakeup_device.key[0].key_string = ConvertOSMKeyTypeEnumToString(kKey_MENU_SELECT);
        payload.wakeup_device.key[1].key = kKey_HOME;
        payload.wakeup_device.key[1].key_string = ConvertOSMKeyTypeEnumToString(kKey_HOME);

        /*Notify the signal*/
        QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_WAKEUP_DEVICE, &payload);

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QSESSION_RAPINotifyCBDataReceived(_in_ QS_SESSION *qs_session, QS_RAPI_DATA *rapi_data)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SIGNAL_PAYLOAD payload = {0,};

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        qs_session->last_download_info.session_status = QS_SESSION_STATUS_FAILURE;
        qs_session->last_download_info.error_no = 0;

        /* Avoid the delayed RPAI callback(after create sessoin called) count because of trigger Diagnostic API */
        if (qs_session->rapi_info.rapi_setrecord_count == 0)
        {
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }

        QS_DECREMENT_RECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);
        QS_DBG_INFO("QS rapi_setrecord_count[%d] Session_State[%d]",
                            qs_session->rapi_info.rapi_setrecord_count,
                            qs_session->session_state);

        if (rapi_data->record_length > 8)
        {
            ParseRAPIDataVolumeLockUpdateSession(qs_session, rapi_data);
        }

        /*check all set record notification received  if not skip it*/
        if (qs_session->rapi_info.rapi_setrecord_count != 0)
        {
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }

        if (QS_SESSION_STATE_RESTORE == qs_session->session_state)
        {
            if(qs_session->wakeup_alarm_handle != RF4CEAPP_ALARM_HANDLE_ILLEGAL)
            {
                Rf4ceAppCancelTimer(qs_session->wakeup_alarm_handle);
                QS_DBG_INFO("Rf4ceAppCancelTimer with wakeup alarm handle: %x", qs_session->wakeup_alarm_handle);
                qs_session->wakeup_alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
            }

            /*Fill the payload*/
            payload.notify_status.session_status = QS_SESSION_STATUS_RESTORE;
            payload.notify_status.error_no = QS_INTERNAL_STATUS_SUCCESS;
            payload.notify_status.restore = QS_RESTORE_STATUS_SUCCESS;

            QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }

#if 0
        /*check session state if invalid  not skip it*/
        if (QS_SESSION_STATE_DOWNLOAD_STARTED != qs_session->session_state)
        {
            QS_DBG_INFO("Session is wrong state");
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }
#endif
        /*Change the session state to complete e*/
        qs_session->session_state = QS_SESSION_STATE_DOWNLOAD_COMPLETED;

        if(qs_session->wakeup_alarm_handle != RF4CEAPP_ALARM_HANDLE_ILLEGAL)
        {
            Rf4ceAppCancelTimer(qs_session->wakeup_alarm_handle);
            QS_DBG_INFO("Rf4ceAppCancelTimer with wakeup alarm handle: %x", qs_session->wakeup_alarm_handle);
            qs_session->wakeup_alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
        }

        if(qs_session->alarm_handle != RF4CEAPP_ALARM_HANDLE_ILLEGAL)
        {
            Rf4ceAppCancelTimer(qs_session->alarm_handle);
            QS_DBG_INFO("Rf4ceAppCancelTimer with handle: %x", qs_session->alarm_handle);
            qs_session->alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
        }
        QSESSION_ValidationTrigger(qs_session);

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

static void QSESSION_ValidationTrigger(_in_ QS_SESSION *qs_session)
{
    QS_SIGNAL_PAYLOAD payload = {0,};
    QS_PL_MANUAL_KEY_VALIDATION pl_manual_validation = { 0 };

    /*call final status callback in auto mode bcoz no need key validation here */
    if(QS_CONTROLLER_TYPE_AUTO == qs_session->discovery_info.type)
    {
        qs_session->session_state = QS_SESSION_STATE_COMPLETED;
        /*Fill the payload*/
        payload.notify_status.session_status = QS_SESSION_STATUS_SUCCESS;
        payload.notify_status.error_no = QS_API_STATUS_SUCCESS;
        payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;
        qs_session->last_download_info.session_status = QS_SESSION_STATUS_SUCCESS;
        qs_session->last_download_info.error_no = QS_API_STATUS_SUCCESS;

        /*Notify the signal*/
        QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
    }
    else
    {
        //Trigger key validation for Manual mode
        pl_manual_validation.session_handle = qs_session->session_handle;
        QS_SendSelfPostEventAsync(QS_EV_INT_MANUAL_KEY_VALIDATION, &pl_manual_validation, sizeof(pl_manual_validation));
    }

    QS_DBG_INFO("QS Handle[%d] Type[%d]", qs_session->session_handle, qs_session->discovery_info.type);
}

QS_API_STATUS QSESSION_WakeupConfirmed(_in_ QS_SESSION *qs_session)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SIGNAL_PAYLOAD payload = {0};
    uint32_t alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        QS_DBG_INFO("QS session_state[%d]", qs_session->session_state);

        /*check session state if invalid  not skip it*/
        if(QS_SESSION_STATE_CODESET_FETCHED != qs_session->session_state)
        {
            QS_DBG_INFO("Session is wrong state");
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }

        /*if RAPI callback is already received then directly go for key validation trigger */
        if(qs_session->rapi_info.rapi_setrecord_count == 0)
        {
            if (QS_SESSION_STATE_RESTORE == qs_session->session_state)
            {
                /*Fill the payload*/
                payload.notify_status.session_status = QS_SESSION_STATUS_RESTORE;
                payload.notify_status.error_no = QS_INTERNAL_STATUS_SUCCESS;
                payload.notify_status.restore = QS_RESTORE_STATUS_SUCCESS;

                QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
            }
            else
            {
                /*Change the session state to complete bcoz already RAPI call back received*/
                qs_session->session_state = QS_SESSION_STATE_DOWNLOAD_COMPLETED;
                QSESSION_ValidationTrigger(qs_session);
            }
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }

        /*if RAPI callback is not received then directly wait for RAPI callback */
        qs_session->session_state = QS_SESSION_STATE_DOWNLOAD_STARTED;
        QS_DBG_INFO("QS Wakeup confirmed");
        alarm_handle = Rf4ceAppSetTimer(RF4CEAPP_TIMER_DELAY, qs_session->session_handle, QuicksetAlarmCbk);
        if(alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            QS_DBG_INFO("Rf4ceAppSetTimer set with handle: %x", alarm_handle);
            qs_session->alarm_handle = alarm_handle;
        }
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);
    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}
static void QuicksetAlarmCbk(SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle)
{
    QS_DBG_INFO("Rf4ceAppAlarmCbk: handle %x usrdata %x", handle, user_data_handle);
    if( ERROR_CODE_SUCCESS != QS_SendSelfPostEventAsync(QS_EV_INT_TIMER_EXPIRED, (void*)&user_data_handle, sizeof(user_data_handle)) )
    {
        QS_DBG_ERROR("QS_SendSelfPostEventAsync Failed %x", user_data_handle);
    }
}
QS_API_STATUS QSESSION_HandleTimerExpiry(_in_ QS_SESSION *qs_session)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SIGNAL_PAYLOAD payload = {0,};
    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        QS_DBG_INFO("QS session_state[%d]", qs_session->session_state);
        if(QS_SESSION_STATE_DOWNLOAD_STARTED != qs_session->session_state)
        {
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }
        qs_session->alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;
        qs_session->session_state = QS_SESSION_STATE_COMPLETED;
        payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
        payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_QUICKSET, QS_API_STATUS_INTERNAL_FAILURE);
        payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;
        QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QSESSION_DoManualDiscovery(_in_ QS_SESSION *qs_session)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    QS_DEVICE_TYPE *device_type = NULL;
    QS_UINT32 count = 0;
    QS_UINT32 loop = 0;
    QS_BRAND_LIST_TYPE *list_type = NULL;
    QS_UINT32 total_count = 0;
    QS_BOOL is_matched = QS_FALSE;
    QS_SIGNAL_PAYLOAD payload = {0};
    QS_SIGNAL_TYPE type = QS_SIGNAL_TYPE_BRAND_SELECT;

    do
    {
        qs_session->restore_info.restore_status = QS_RESTORE_STATUS_UNDEF;
        qs_session->restore_info.restore_state = QS_INT_RESTORE_STATE_NOT_REQUIRED;

        uei_status = QUICKSET_GetAvailableDeviceType(qs_session, &device_type, &count);
        if ((uei_status != QS_INTERNAL_STATUS_SUCCESS)
            || (device_type == NULL)
            || (count == 0))
        {
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            /*TODO: Final status CBK need to send*/
            QS_DBG_ERROR("Internal Error", uei_status);
            qs_session->session_state = QS_SESSION_STATE_COMPLETED;

            /*Fill the payload*/
            payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
            payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_QUICKSET, uei_status);
            payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;

            type = QS_SIGNAL_TYPE_STATUS;

            QNOTIFY_Signal(qs_session->session_handle, type, &payload);
            break;
        }

        for (loop = 0; loop < count; loop++)
        {
            if (qs_session->session_param.device_type == device_type[loop])
            {
                qs_session->cur_dev_type = qs_session->session_param.device_type;
                is_matched = QS_TRUE;
                break;
            }
        }
        /* Free the allocated memory */
        if (device_type != NULL)
        {
            RF4CEAPP_Free(device_type);
            device_type = NULL;
        }

        if (is_matched == QS_TRUE)
        {
            uei_status = QUICKSET_GetAvailableBrandListType(qs_session, &list_type, &total_count);
            if ((uei_status != QS_INTERNAL_STATUS_SUCCESS)
                    || (list_type == NULL)
                    || (total_count == 0))
            {
                ret_status = QS_API_STATUS_INTERNAL_FAILURE;
                QS_DBG_ERROR("Internal Error", uei_status);

                qs_session->session_state = QS_SESSION_STATE_COMPLETED;

                /*Fill the payload*/
                payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
                payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_QUICKSET, uei_status);
                payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;

                type = QS_SIGNAL_TYPE_STATUS;

                QNOTIFY_Signal(qs_session->session_handle, type, &payload);
                break;
            }

            qs_session->session_state = QS_SESSION_STATE_LIST_RETRIEVED;

            /*Fill the payload*/
            payload.brand_select.device_type = qs_session->session_param.device_type;

            for (loop = 0; loop < total_count; loop++)
            {
                payload.brand_select.supported_types[loop] = list_type[loop];
            }
            QS_DBG_INFO("device_type[%d] total_count[%d]", device_type, total_count);

            type = QS_SIGNAL_TYPE_BRAND_SELECT;
        }
        else
        {
            qs_session->session_state = QS_SESSION_STATE_COMPLETED;

            /*Fill the payload*/
            payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
            payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_INT_SESSION, INTERNAL_SESSION_ERROR_STATUS_DEVICE_NOT_MATCHED);
            payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;

            type = QS_SIGNAL_TYPE_STATUS;
        }

        QNOTIFY_Signal(qs_session->session_handle, type, &payload);

        if (list_type != NULL)
        {
            RF4CEAPP_Free(list_type);
            list_type = NULL;
        }

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    return ret_status;
}

QS_API_STATUS QSESSION_PrepareBrandInfo(_in_ QS_SESSION *qs_session, _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                            _in_ QS_STRING filter_str, _out_ QS_UINT32 *total_brand_count)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_BRAND_INFO *brand_info = NULL;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    errno_t error_status = EOK;
    QS_UINT32 index = 0;

    do
    {
        if (brand_list_type == QS_BRAND_LIST_TYPE_OTHER)
        {
            index = QS_INT_OTHER_BRAND_INDEX;
        }
        else
        {
            index = QS_INT_POPULAR_BRAND_INDEX;
        }

        /* Free the previously allocated memory */
        if (qs_session->discovery_info.data.osm_model.info[index].brand_info != NULL)
        {
            RF4CEAPP_Free(qs_session->discovery_info.data.osm_model.info[index].brand_info);
            qs_session->discovery_info.data.osm_model.info[index].brand_info = NULL;
            qs_session->discovery_info.data.osm_model.info[index].total_brand_count = 0;
        }

        uei_status = QUICKSET_PrepareBrandInfo(qs_session, brand_list_type,
                                            filter_str, &brand_info, total_brand_count);
        if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            if (brand_info != NULL)
            {
                RF4CEAPP_Free(brand_info);
                brand_info = NULL;
                *total_brand_count = 0;
            }
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            QS_DBG_ERROR("Failed to prepare the brand info", uei_status);
            break;
        }

        qs_session->discovery_info.data.osm_model.info[index].list_type = brand_list_type;

        error_status = strncpy_s(qs_session->discovery_info.data.osm_model.info[index].filter_str,
                                    QS_MAX_DEVICE_NAME_LENGTH,
                                    filter_str,
                                    strlen(filter_str));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }

        qs_session->discovery_info.data.osm_model.info[index].total_brand_count = *total_brand_count;
        qs_session->discovery_info.data.osm_model.info[index].brand_info = brand_info;
        QS_DBG_INFO("total_count[%d]", *total_brand_count);

        ret_status = QS_API_STATUS_SUCCESS;

    } while (0);

    return ret_status;
}

QS_API_STATUS QSESSION_SelectBrandInfo(_in_ QS_SESSION *qs_session,
                                        _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                        _in_ QS_BRAND_INFO *brand_info)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    QS_SIGNAL_PAYLOAD payload = {0};
    QS_UINT32 index = 0;

    do
    {
        if ((brand_list_type != QS_BRAND_LIST_TYPE_OTHER)
            && (brand_list_type != QS_BRAND_LIST_TYPE_POPULAR))
        {
            QS_DBG_ERROR("Invalid Brand Type", brand_list_type);
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        QS_DBG_INFO("brand_list_type[%d] Index[%d] brand[%s]", brand_list_type, brand_info->index, brand_info->brand_name);

        if (brand_list_type == QS_BRAND_LIST_TYPE_OTHER)
        {
            index = QS_INT_OTHER_BRAND_INDEX;
        }
        else
        {
            index = QS_INT_POPULAR_BRAND_INDEX;
        }

        if (qs_session->discovery_info.data.osm_model.info[index].brand_info != NULL)
        {
            qs_session->discovery_info.data.osm_model.selected_info.index = brand_info->index;

            strncpy_s(qs_session->discovery_info.data.osm_model.selected_info.brand_name,
                            QS_MAX_DEVICE_NAME_LENGTH,
                            brand_info->brand_name,
                            strlen(brand_info->brand_name));


            QS_DBG_INFO("Type[%d] Index[%d] brand[%s] list_type[%d] ", brand_list_type, qs_session->discovery_info.data.osm_model.selected_info.index,
                    qs_session->discovery_info.data.osm_model.selected_info.brand_name,
                    qs_session->discovery_info.data.osm_model.info[index].list_type);

            uei_status = QUICKSET_OSMLookupforSelectedBrand(qs_session);
            if(uei_status != QS_INTERNAL_STATUS_SUCCESS)
            {
                /*Change the state to completed with failure*/
                qs_session->session_state = QS_SESSION_STATE_COMPLETED;
                /*Fill the payload*/
                payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
                payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
                payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;
                /*Notify the signal*/
                QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
                QS_DBG_ERROR("Internal Error", uei_status);
                ret_status = QS_API_STATUS_INTERNAL_FAILURE;
                break;
            }

            qs_session->restore_info.restore_state = QS_INT_RESTORE_STATE_NOT_TRIGGERED;

            QS_DBG_INFO("Type[%d] Index[%d] brand[%s]", brand_list_type, qs_session->discovery_info.data.osm_model.selected_info.index);
        }
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    return ret_status;
}

QS_API_STATUS QSESSION_GetBrandInfo(_in_ QS_SESSION *qs_session,
                                        _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                        _in_ QS_UINT32 start_offset,
                                        _in_ QS_UINT32 req_count,
                                        _out_ QS_BRAND_INFO *brand_info,
                                        _out_ QS_UINT32 *total_brand_count)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    QS_UINT32 items_to_copy = 0;
    QS_UINT32 loop = 0;
    QS_UINT32 loop_count = 0;
    errno_t error_status = EOK;
    QS_UINT32 index = 0;

    do
    {
        if ((brand_list_type != QS_BRAND_LIST_TYPE_OTHER)
            && (brand_list_type != QS_BRAND_LIST_TYPE_POPULAR))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Brand Type", brand_list_type);
            break;
        }

        if (req_count == 0)
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Data", req_count);
            break;
        }

        if (brand_list_type == QS_BRAND_LIST_TYPE_OTHER)
        {
            index = QS_INT_OTHER_BRAND_INDEX;
        }
        else
        {
            index = QS_INT_POPULAR_BRAND_INDEX;
        }

        items_to_copy = req_count;

        if (start_offset > qs_session->discovery_info.data.osm_model.info[index].total_brand_count)
        {
            QS_DBG_ERROR("Invalid Data", req_count);
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((start_offset + req_count) > qs_session->discovery_info.data.osm_model.info[index].total_brand_count)
        {
            items_to_copy = qs_session->discovery_info.data.osm_model.info[index].total_brand_count - start_offset;
        }

        if (items_to_copy > qs_session->discovery_info.data.osm_model.info[index].total_brand_count)
        {
            items_to_copy = qs_session->discovery_info.data.osm_model.info[index].total_brand_count;
        }

        QS_DBG_INFO("items_to_copy[%d]", items_to_copy);

        loop_count = start_offset;

        for (loop = 0; loop < items_to_copy; loop++)
        {
            brand_info[loop].index = qs_session->discovery_info.data.osm_model.info[index].brand_info[loop_count].index;
            error_status = strncpy_s(brand_info[loop].brand_name,
                                        QS_MAX_DEVICE_NAME_LENGTH,
                                        qs_session->discovery_info.data.osm_model.info[index].brand_info[loop_count].brand_name,
                                        strlen(qs_session->discovery_info.data.osm_model.info[index].brand_info[loop_count].brand_name));

            if(error_status != EOK)
            {
                QS_DBG_ERROR("strncpy Failed", error_status);
                /*TODO: Need to analyze what to do if it fails*/
            }

            QS_DBG_INFO("loop[%d] Index[%d] Name[%s]", loop, brand_info[loop].index, brand_info[loop].brand_name);
            loop_count ++;
        }

        *total_brand_count = items_to_copy;

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    return ret_status;
}

QS_API_STATUS QSESSION_ManualKeyValidation(_in_ QS_SESSION *qs_session)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    QS_SIGNAL_PAYLOAD payload = {0};
    errno_t error_status = EOK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        QS_DBG_INFO("QS session_state[%d]", qs_session->session_state);

        /*check session state if invalid  not skip it*/
        if((QS_SESSION_STATE_DOWNLOAD_COMPLETED != qs_session->session_state)
                        && (QS_SESSION_STATE_VALIDATION != qs_session->session_state))
        {
            QS_DBG_INFO("Session is wrong state");
            ret_status = QS_API_STATUS_SUCCESS;
            break;
        }

        qs_session->session_state = QS_SESSION_STATE_VALIDATION;
        QS_DBG_INFO("QS Manual Key Validation");

        /*Fill the payload*/
        error_status = strncpy_s(&payload.validate_key.codeset[0], QS_MAX_CODESET_NAME_LENGTH, qs_session->key_validation_info.osm_cur_codesetname, strlen(qs_session->key_validation_info.osm_cur_codesetname));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
            /*TODO: Need to analyze what to do if it fails*/
        }
        payload.validate_key.codeset[QS_MAX_CODESET_NAME_LENGTH - 1] = '\0';

        payload.validate_key.total_codeset_no = qs_session->key_validation_info.codesets_total; /* Need to analyse QSP_osm_retrieve_codesets_total can call before validation report update */
        payload.validate_key.current_codeset_no = qs_session->key_validation_info.codesets_completed+1; /* Need to analyse QSP_osm_get_codesets_tested can call before validation report update */
        payload.validate_key.key_info.key = qs_session->key_validation_info.osm_test_key;
        payload.validate_key.key_info.key_string = ConvertOSMKeyTypeEnumToString(qs_session->key_validation_info.osm_test_key);
        if(NULL == payload.validate_key.key_info.key_string)
        {
            //TODO if string not available display number as string
            QS_DBG_INFO("key_string not avilable");
        }

        /*Notify the signal*/
        QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_VALIDATE_KEY, &payload);

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}



QS_API_STATUS QSESSION_ReportKeyValidationResult(_in_ QS_SESSION *qs_session, _in_ QS_BOOL result)
{
    QS_API_STATUS ret_status = QS_API_STATUS_SUCCESS;
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    QS_SIGNAL_PAYLOAD payload = {0};

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        QS_DBG_INFO("QS session_state[%d]", qs_session->session_state);

        /*check session state if invalid  not skip it*/
        if(QS_SESSION_STATE_VALIDATION != qs_session->session_state)
        {
            QS_DBG_INFO("Session is wrong state");
            break;
        }

        uei_status = QUICKSET_ReportKeyValidationResult(qs_session, result);
        if(uei_status != QS_INTERNAL_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("Report key validation result Internal Error", uei_status);
            ret_status = QS_API_STATUS_INTERNAL_FAILURE;
            /*Change the state to completed with failure*/
            qs_session->session_state = QS_SESSION_STATE_COMPLETED;
            /*Fill the payload*/
            payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
            payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_UAPI, uei_status);
            payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;

            /*Notify the signal*/
            QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
            break;
        }

        QS_DBG_INFO("QS Key Validation Result");

        if(QS_KEY_VALIDATION_GET_NEXT_KEY == qs_session->key_validation_info.validation_result)
        {
            /* To get next key by calling first_key argument as FALSE here */
            uei_status = QUICKSET_GetTestKey(qs_session, FALSE);
            if(uei_status == QS_INTERNAL_STATUS_SUCCESS)
            {
                QS_DBG_INFO("Next key[%d]", qs_session->key_validation_info.osm_test_key);
                uei_status = QUICKSET_OSMSendCodeset(qs_session);
                if(uei_status != QS_INTERNAL_STATUS_SUCCESS)
                {
                    //TODO send codeset failed need to give final status callback with failure
                }

                if(QS_TRUE == qs_session->key_validation_info.keyvalidation_only)
                {
                    qs_session->key_validation_info.keyvalidation_only = QS_FALSE;
                    QSESSION_ValidationTrigger(qs_session);
                }
            }
            else
            {
                QS_DBG_INFO("Error uei_status[%d]", uei_status);
                //TODO if key not available then need to give final status as target not found
            }
            break;
        }

        if((QS_KEY_VALIDATION_FAILURE == qs_session->key_validation_info.validation_result)
                || (QS_KEY_VALIDATION_ERROR == qs_session->key_validation_info.validation_result))
        {
            QS_DBG_INFO("Error validation_result[%d]",qs_session->key_validation_info.validation_result);
            qs_session->session_state = QS_SESSION_STATE_COMPLETED;
            /*Fill the payload*/
            payload.notify_status.session_status = QS_SESSION_STATUS_FAILURE;
            payload.notify_status.error_no = QS_MAKE_EXTD_STATUS(QS_EXTD_STATUS_MASK_QUICKSET, QS_API_STATUS_TARGET_DEVICE_NOT_FOUND);
            payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;

            /*Notify the signal*/
            QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
            break;
        }

        /* On success case updating the working codeset */
        uei_status = QUICKSET_OSMGetCurrentCodesetName(qs_session, &qs_session->key_validation_info.osm_cur_codesetname[0]);
        if(ueic_success != uei_status)
        {
            QS_DBG_ERROR("QUICKSET_OSMGetCurrentCodesetName fail", uei_status);
        }

        /*Change the state to completed on success */
        qs_session->session_state = QS_SESSION_STATE_COMPLETED;
        /*Fill the payload*/
        payload.notify_status.session_status = QS_SESSION_STATUS_SUCCESS;
        payload.notify_status.restore = QS_RESTORE_STATUS_UNDEF;

        qs_session->last_download_info.session_status = QS_SESSION_STATUS_SUCCESS;
        qs_session->last_download_info.error_no = QS_API_STATUS_SUCCESS;

        /*Notify the signal*/
        QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
    } while (0);

    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QSESSION_DoRemoteRestore(_in_ QS_SESSION *qs_session)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SIGNAL_PAYLOAD payload = {0};
    QS_UINT8 volumelock_buffer[QS_TV_VOLUME_LOCK_BUFFER_LENGTH] = {0};
    QS_UINT8 stb_volumelock_buffer[QS_STB_VOLUME_LOCK_BUFFER_LENGTH] = {0};
    QS_INTERNAL_STATUS uei_status = QS_INTERNAL_STATUS_SUCCESS;
    uint32_t wakeup_alarm_handle = RF4CEAPP_ALARM_HANDLE_ILLEGAL;

    QS_DBG_ENTRY_EXIT("Enter");

    do
    {
        QS_DBG_INFO("restore_state[%d] session_state[%d] is_record_collected[%d] Remote VOL[%d] cur_dev_type[%d]",
                        qs_session->restore_info.restore_state,
                        qs_session->session_state,
                        qs_session->restore_info.is_record_collected,
                        qs_session->restore_info.remote_prop.volume_lock,
                        qs_session->cur_dev_type);

        /*
         * Flush the message queue before restoring the volume lock.
         * This will make sure the further message in queue will not be sent to the remote
         */
        UAPI_flushMsgQ(qs_session->remote_id);

        if ((qs_session->restore_info.is_record_collected == QS_FALSE)
            || (qs_session->restore_info.remote_prop.volume_lock == QSIR_GetVolumeKeyLockFromDeviceType(qs_session->cur_dev_type)))
        {
            /*Fill the payload*/
            payload.notify_status.session_status = QS_SESSION_STATUS_RESTORE;
            payload.notify_status.error_no = QS_API_STATUS_SUCCESS;
            payload.notify_status.restore = QS_RESTORE_STATUS_SUCCESS;

            QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
            ret_status = QS_API_STATUS_SUCCESS;
        }
        else
        {
            QS_RESET_RAPI_SETRECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);

            ret_status = QSIR_GetVolumeLockBuffers(qs_session->last_codeset_downloaded.codeset,
                                                        qs_session->restore_info.remote_prop.volume_lock,
                                                        volumelock_buffer,
                                                        stb_volumelock_buffer);
            if (ret_status != QS_API_STATUS_SUCCESS)
            {
                QS_DBG_ERROR("QSIR_GetVolumeLockBuffers Failed", ret_status);
                break;
            }

            uei_status = QS_RAPI_SetRecord(qs_session->remote_id, stb_volumelock_buffer, QS_STB_VOLUME_LOCK_BUFFER_LENGTH);
            if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
            {
                QS_DBG_ERROR("UAPI_RAPISetRecord Failed", uei_status);
                ret_status = QS_API_STATUS_INTERNAL_FAILURE;
                break;
            }
            QS_INCREMENT_RECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);

            uei_status = QS_RAPI_SetRecord(qs_session->remote_id, volumelock_buffer, QS_TV_VOLUME_LOCK_BUFFER_LENGTH);
            if (uei_status != QS_INTERNAL_STATUS_SUCCESS)
            {
                QS_DBG_ERROR("UAPI_RAPISetRecord Failed", uei_status);
                ret_status = QS_API_STATUS_INTERNAL_FAILURE;
                break;
            }
            QS_INCREMENT_RECORD_COUNT(qs_session->rapi_info.rapi_setrecord_count);

            wakeup_alarm_handle = Rf4ceAppSetTimer(RF4CEAPP_WAKEUP_TIMER_DELAY, qs_session->session_handle, QuicksetWakeupAlarmCbk);
            if(wakeup_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
            {
                QS_DBG_INFO("Rf4ceAppSetTimer set with wakeup alarm handle: %x", wakeup_alarm_handle);
                qs_session->wakeup_alarm_handle = wakeup_alarm_handle;
            }

            qs_session->session_state = QS_SESSION_STATE_RESTORE;
            ret_status = QS_API_STATUS_SUCCESS;
        }
    } while (0);

    /*TODO: If intrenal failure send the status callback*/
    QS_DBG_ENTRY_EXIT("Exit");

    return ret_status;
}


QS_API_STATUS QSESSION_RAPINotifyDiagnosticInfo(_in_ QS_RAPI_DATA *rapi_data)
{
    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        QS_DBG_INFO("QS remote_id[%d] record_length[%d]", rapi_data->remote_id, rapi_data->record_length);
        if (rapi_data->record_length > 8)
        {
            ParseRAPIDataVolumeLockUpdateDiagInfo(&f_qs_info.diag_data, rapi_data);
        }
    } while (0);

    QS_DBG_ENTRY_EXIT("Exit");
    return QS_API_STATUS_SUCCESS;
}

QS_API_STATUS QSESSION_TriggerDiagnosticInfo(_in_ QS_INT8 *deviceID)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_UINT8 remoteID = INVALID_REMOTE_ID;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        Rf4ce_FindRemoteIdFromDeviceId(deviceID, &remoteID);
        if (remoteID == INVALID_REMOTE_ID)
        {
            ret_status = QS_API_STATUS_TARGET_DEVICE_NOT_FOUND;
            QS_DBG_INFO("Rf4ce_FindRemoteIdFromDeviceId Failed");
            break;
        }

        ret_status = QS_RAPI_GetRecord(remoteID);
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS_RAPI_GetRecord Failed", ret_status);
            break;
        }

        f_qs_info.qs_diagnostic_req = TRUE;
        QS_DBG_INFO("QS Triggered Diagnostic Info");
        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

QS_API_STATUS QSESSION_GetDiagnosticInfo(_in_ QS_INT8 *deviceID, _in_ QS_DIAGNOSTIC_DATA *diag_info)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_UINT8 remoteID = INVALID_REMOTE_ID;
    errno_t error_status = EOK;

    QS_DBG_ENTRY_EXIT("Enter");
    do
    {
        Rf4ce_FindRemoteIdFromDeviceId(deviceID, &remoteID);
        if (remoteID == INVALID_REMOTE_ID)
        {
            ret_status = QS_API_STATUS_TARGET_DEVICE_NOT_FOUND;
            QS_DBG_INFO("Rf4ce_FindRemoteIdFromDeviceId Failed");
            break;
        }

        QS_DBG_INFO("QS remoteID[%d]", remoteID);

        error_status = strncpy_s(diag_info->volume_lock,
                                    QS_MAX_CODESET_NAME_LENGTH,
                                    f_qs_info.diag_data.volume_lock,
                                    strlen(f_qs_info.diag_data.volume_lock));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
        }

        error_status = strncpy_s(diag_info->tv_codeset,
                                    QS_MAX_CODESET_NAME_LENGTH,
                                    f_qs_info.diag_data.tv_codeset,
                                    strlen(f_qs_info.diag_data.tv_codeset));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
        }

        error_status = strncpy_s(diag_info->amp_codeset,
                                    QS_MAX_CODESET_NAME_LENGTH,
                                    f_qs_info.diag_data.amp_codeset,
                                    strlen(f_qs_info.diag_data.amp_codeset));
        if(error_status != EOK)
        {
            QS_DBG_ERROR("strncpy Failed", error_status);
        }

        QS_DBG_INFO("QS Get DiagInfo volume_lock[%s] tv_codeset[%s] amp_codeset[%s]", diag_info->volume_lock, diag_info->tv_codeset, diag_info->amp_codeset);

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

