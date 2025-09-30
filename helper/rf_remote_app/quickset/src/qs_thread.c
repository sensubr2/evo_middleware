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
*  File Name               : qs_init.c
*  Author                  : Uvaraja Pandian
*  Originated              :
*  Description             : Quickset Initialization related functionalities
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
#include "qs_config.h"
#include "qs_type.h"
#include "qs.h"
#include "qs_int.h"
#include "qs_ir.h"
#include "qs_mgr.h"
#include "qs_debug.h"
#include "qs_thread.h"
#include "qs_payload.h"


/* Internal Typedefs */
typedef struct qs_event_handler
{
    QS_UINT32 event;
    QS_API_STATUS (*event_handler)(void *payload);
}QS_EVENT_HANDLER;

/* Private prototypes*/
static void QS_InternalThread(void* pdata);
static QS_API_STATUS ActionCreateSession (void *payload);
static QS_API_STATUS ActionDestroySession (void *payload);
static QS_API_STATUS ActionGetDeviceInfo(void *payload);
static QS_API_STATUS ActionAddDevice(void *payload);
static QS_API_STATUS ActionRegisterCbk(void *payload);
static QS_API_STATUS ActionAutoDiscovery(void *payload);
static QS_API_STATUS ActionInitQS(void *payload);
static QS_API_STATUS ActionStopQS(void *payload);
static QS_API_STATUS ActionRAPINotifyCBDataReceived(void *payload);
static QS_API_STATUS ActionWakeupConfirmed(void *payload);
static QS_API_STATUS ActionOSMDiscovery(void *payload);
static QS_API_STATUS ActionNotifyCBCodesetBinary(void *payload);
static QS_API_STATUS ActionNotifySignalCbk(void *payload);
static QS_API_STATUS ActionPrepareBrandListInfo(void *payload);
static QS_API_STATUS ActionGetBrandInfo(void *payload);
static QS_API_STATUS ActionSelectBrandInfo(void *payload);
static QS_API_STATUS ActionManualKeyValidation(void *payload);
static QS_API_STATUS ActionReportKeyValidationResult(void *payload);
static QS_API_STATUS ActionDoRestore(void *payload);
static QS_API_STATUS ActionDoRemoteRestore(void *payload);
static QS_API_STATUS ActionGetVendorInfo(void *payload);
static QS_API_STATUS ActionTriggerDiagInfo(void *payload);
static QS_API_STATUS ActionGetDiagInfo(void *payload);
static QS_API_STATUS ActionHandleTimerExpiry(void *payload);
static QS_API_STATUS ActionHandleWakeupTimerExpiry(void *payload);
static QS_API_STATUS ActionResetQS(void *payload);

/* Private Variables*/
static OS_EVENT *QS_EV_QUEUE = NULL;
static void *qs_queue[QS_Q_SIZE];
static QS_EVENT_HANDLER qs_event_handler[] =
{
    {QS_EV_CREATE_SESSION, ActionCreateSession},
    {QS_EV_DESTROY_SESSION, ActionDestroySession},
    {QS_EV_GET_DEVICE_INFO, ActionGetDeviceInfo},
    {QS_EV_ADD_DEVICE, ActionAddDevice},
    {QS_EV_REGISTER_CBK, ActionRegisterCbk},
    {QS_EV_INT_DISCOVERY_AUTO, ActionAutoDiscovery},
    {QS_EV_INIT, ActionInitQS},
    {QS_EV_STOP, ActionStopQS},
    {QS_EV_INT_DISCOVERY_MANUAL_OSM, ActionOSMDiscovery},
    {QS_EV_INT_IR_CB_CODESET_BINARY, ActionNotifyCBCodesetBinary},
    {QS_EV_INT_RAPI_CB_DATA_RECEIVED, ActionRAPINotifyCBDataReceived},
    {QS_EV_WAKEUP_CONFIRMED, ActionWakeupConfirmed},
    {QS_EV_INT_SIGNAL_CBK, ActionNotifySignalCbk},
    {QS_EV_PREPARE_BRAND_LIST, ActionPrepareBrandListInfo},
    {QS_EV_GET_BRAND_INFO, ActionGetBrandInfo},
    {QS_EV_SELECT_BRAND_INFO, ActionSelectBrandInfo},
    {QS_EV_INT_MANUAL_KEY_VALIDATION, ActionManualKeyValidation},
    {QS_EV_REPORT_KEY_VALIDATION_RESULT, ActionReportKeyValidationResult},
    {QS_EV_RESTORE, ActionDoRestore},
    {QS_EV_INT_REMOTE_RESTORE, ActionDoRemoteRestore},
    {QS_EV_GET_VENDOR_INFO, ActionGetVendorInfo},
    {QS_EV_TIGGER_DIAG_INFO, ActionTriggerDiagInfo},
    {QS_EV_GET_DIAG_INFO, ActionGetDiagInfo},
    {QS_EV_INT_TIMER_EXPIRED, ActionHandleTimerExpiry},
    {QS_EV_INT_WAKEUP_TIMER_EXPIRED, ActionHandleWakeupTimerExpiry},
    {QS_EV_RESET, ActionResetQS},
    {QS_EV_NONE, NULL} /* terminate list */
};

/*Public Functions*/
void QS_Init(void)
{
    QS_EV_QUEUE = OSQCreate(qs_queue, QS_Q_SIZE);
    OSAddTask(QS_InternalThread, QS_INTERNAL_THREAD_PRIORITY,
              NULL, QS_STACK_SIZE);

    OSAddTask(QS_ServiceAdaptor, QS_SERVICE_ADAPTOR_THREAD_PRIORITY,
              NULL, QS_STACK_SIZE);
}

OS_EVENT* QSTHREAD_GetOSQ()
{
    return QS_EV_QUEUE;
}

void QS_ServiceAdaptor()
{
    QS_UINT32 ext_status = 0;
    QS_INIT_PARAM init_param;
    errno_t error_status = EOK;

    error_status = strncpy_s(&init_param.qs_locale.region[0], QS_MAX_STRING_LOCALE_LENGTH,
                              QS_CURRENT_DB_SUPPORTED_REGION, sizeof(QS_CURRENT_DB_SUPPORTED_REGION));
    if(error_status != EOK)
    {
      QS_DBG_ERROR("strncpy db Failed", error_status);
      /*TODO: Need to analyze what to do if it fails*/
    }

    init_param.db_path = QS_DB_PATH;
    init_param.session_mode = QS_DB_MODE_LOCAL;

    QS_IF_Init(&init_param, &ext_status);
    QS_IF_RegisterSignalCBK(QSServiceAdaptor_NotifyCbk, &ext_status);

    QSServiceAdaptor_Init();
}

QS_API_STATUS QS_SendSelfPostEventAsync(QS_UINT32 event, void *payload, QS_UINT32 payload_Size)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    OS_STATUS ucos_status = NOT_OK;

    QS_DBG_ENTRY_EXIT("Entry");

    do
    {
        if((payload == NULL) || (0 == payload_Size))
        {
            ret_status = QS_API_STATUS_INVALID_PARAMETER;
            QS_DBG_ERROR("Invalid Parameter", ret_status);
            break;
        }

        /* Send event to QS InternalThread task, to download codeset */
        ucos_status = OSQEasyPost((void *)payload,
                                   payload_Size,
                                   QS_EV_QUEUE,
                                   OSGetTaskID(),
                                   QS_INTERNAL_TASK_ID,
                                   event );

        if (ucos_status != OS_NO_ERR)
        {
            QS_DBG_ERROR("Easy post Failed", ucos_status);

            /* OS ERROR should not be exposed to client */
            ret_status = QS_API_STATUS_FAILED;
            break;
        }

        ret_status = QS_API_STATUS_SUCCESS;
    } while (0);

    QS_DBG_ENTRY_EXIT("Exit");
    return ret_status;
}

/*QS Internal thread*/
void QS_InternalThread(void *data)
{
    UBYTE err = NOT_OK;
    ULONG event = 0;
    OSMsg *msg = NULL;
    void *payload = NULL;
    QS_EVENT_HANDLER *handler = NULL;
    QS_PL_SYNC_RETURN return_payload = { 0 };

    /* Enter an endless loop */
    while (1)
    {
        msg = OSQPend(QS_EV_QUEUE, OS_NO_TIMEOUT, &err);

        if (msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;

            QS_DBG_INFO("Event recvd [0x%X] Msg[0x%X] MB[0x%X] count[%d]",
                                    event,
                                    msg,
                                    msg->mailbox,
                                    msg->mb_count);

            return_payload.status = QS_API_STATUS_FAILED;

            /* set handler location and find the event handler if possible */
            handler = qs_event_handler;
            while (handler->event_handler)
            {
                if (event == handler->event)  /* found handler */
                {
                    return_payload.status = (*handler->event_handler)(payload);
                    break; /* from while loop */
                }
                else
                {
                    handler++; /* try next handler */
                }
            }

            /* If using a pending mailbox then get the function status and */
            /* return it to the APPLICATION */
            if (msg->mailbox)
            {
                OSSyncResponse(&return_payload, sizeof(return_payload), msg->mailbox,
                                QS_INTERNAL_TASK_ID, QS_SERVICE_ADAPTOR_TASK_ID,
                                QS_EV_RESPONSE_PAYLOAD, msg->mb_count);
            }

            /* Free the messagebuffer if there is a message */
            if (msg)
            {
                OSFreeMsgBuffer(msg);
            }
        }
    }
}

/*Private Function*/
static QS_API_STATUS ActionInitQS(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_INIT *pl = (QS_PL_INIT *)payload;

    ret_status = QS_MGR_Init(pl->db_path, pl->session_mode, &pl->qs_locale, pl->ext_status);

    return ret_status;
}

static QS_API_STATUS ActionStopQS(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_STOP *pl = (QS_PL_STOP *)payload;

    ret_status = QS_MGR_Stop(pl->ext_status);

    return ret_status;
}

static QS_API_STATUS ActionCreateSession (void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_CREATE_SESSION *pl = (QS_PL_CREATE_SESSION *)payload;

    ret_status = QS_MGR_CreateSession(pl->session_param, pl->session_handle, pl->ext_status);

    return ret_status;
}

static QS_API_STATUS ActionDestroySession (void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_DESTROY_SESSION_PAYLOAD *pl = (QS_PL_DESTROY_SESSION_PAYLOAD *)payload;

    ret_status = QS_MGR_DestroySession(pl->session_handle, pl->ext_status);

    return ret_status;
}

static QS_API_STATUS ActionAddDevice(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_ADD_DEVICE *pl = (QS_PL_ADD_DEVICE *)payload;

    ret_status = QS_MGR_AddDevice(pl->session_handle, pl->device_info);

    return ret_status;
}

static QS_API_STATUS ActionGetDeviceInfo(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_GET_DEVICE_INFO *pl = (QS_PL_GET_DEVICE_INFO *)payload;

    ret_status = QS_MGR_GetDeviceInfo(pl->session_handle,
                        pl->start_offset, pl->request_count,
                        pl->device_info, pl->device_info_len);

    return ret_status;
}

static QS_API_STATUS ActionRegisterCbk(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_REGISTER_CBK *pl = (QS_PL_REGISTER_CBK *)payload;

    ret_status = QS_MGR_RegisterCbk(pl->signal_cbk, pl->ext_status);

    return ret_status;
}

static QS_API_STATUS ActionNotifyCBCodesetBinary(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;

    ret_status = QS_MGR_NotifyCBCodesetBinary(payload);

    return ret_status;
}

static QS_API_STATUS ActionRAPINotifyCBDataReceived(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_RAPI_CALLBACK *pl = (QS_PL_RAPI_CALLBACK *)payload;
    QS_RAPI_DATA data = { 0 };

    data.remote_id = pl->remote_id;
    data.record_length = pl->record_length;

    memcpy_s(data.record_data,
                QS_MAX_REMOTE_API_DATA_SIZE,
                pl->record_data,
                pl->record_length);

    ret_status = QS_MGR_RAPINotifyCBDataReceived(&data);

    return ret_status;
}

static QS_API_STATUS ActionWakeupConfirmed(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_WAKEUP_CONFIRMED *pl = (QS_PL_WAKEUP_CONFIRMED *)payload;

    ret_status = QS_MGR_WakeupConfirmed(pl->session_handle);

    return ret_status;
}

static QS_API_STATUS ActionAutoDiscovery(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_AUTO_DISCOVERY *pl = (QS_PL_AUTO_DISCOVERY *)payload;

    ret_status = QS_MGR_DoAutoDiscovery(pl->session_handle);

    return ret_status;
}

static QS_API_STATUS ActionOSMDiscovery(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_AUTO_DISCOVERY *pl = (QS_PL_AUTO_DISCOVERY *)payload;

    ret_status = QS_MGR_DoManualDiscovery(pl->session_handle);

    return ret_status;
}

static QS_API_STATUS ActionNotifySignalCbk(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_SIGNAL_CBK *pl = (QS_PL_SIGNAL_CBK *)payload;

    ret_status = QS_MGR_NotifySignalCbk(pl->session_handle, pl->type, &pl->payload);

    return ret_status;
}

static QS_API_STATUS ActionPrepareBrandListInfo(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_PREP_LIST *pl = (QS_PL_PREP_LIST *)payload;

    ret_status = QS_MGR_PrepareBrandInfo(pl->session_handle,
                                                pl->brand_type,
                                                pl->filter_string,
                                                pl->total_brand_count);
    return ret_status;
}

static QS_API_STATUS ActionGetBrandInfo(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_GET_BRAND_INFO *pl = (QS_PL_GET_BRAND_INFO *)payload;

    ret_status = QS_MGR_GetBrandInfo(pl->session_handle,
                                        pl->brand_type,
                                        pl->start_offset,
                                        pl->request_count,
                                        pl->brand_info,
                                        pl->brand_info_count);
    return ret_status;
}

static QS_API_STATUS ActionSelectBrandInfo(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_SELECT_BRAND_INFO *pl = (QS_PL_SELECT_BRAND_INFO *)payload;

    ret_status = QS_MGR_SelectBrandInfo(pl->session_handle,
                                            pl->brand_type,
                                            pl->brand_info);
    return ret_status;
}

static QS_API_STATUS ActionManualKeyValidation(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_MANUAL_KEY_VALIDATION *pl = (QS_PL_MANUAL_KEY_VALIDATION *)payload;

    ret_status = QS_MGR_ManualKeyValidation(pl->session_handle);

    return ret_status;
}

static QS_API_STATUS ActionReportKeyValidationResult(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_KEY_VALIDATION_RESULT *pl = (QS_PL_KEY_VALIDATION_RESULT *)payload;

    ret_status = QS_MGR_ReportKeyValidationResult(pl->session_handle, pl->validation_result);

    return ret_status;
}

static QS_API_STATUS ActionGetVendorInfo(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_GET_VENDOR_INFO *pl = (QS_PL_GET_VENDOR_INFO *)payload;

    ret_status = QS_MGR_GetVendorInfo(pl->info_str, pl->ext_status);

    return ret_status;
}

static QS_API_STATUS ActionDoRemoteRestore(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_DO_REMOTE_RESTORE *pl = (QS_PL_DO_REMOTE_RESTORE *)payload;

    ret_status = QS_MGR_RestoreRemote(pl->session_handle);

    return ret_status;
}

static QS_API_STATUS ActionDoRestore(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_RESTORE *pl = (QS_PL_RESTORE *)payload;

    ret_status = QS_MGR_Restore(pl->session_handle, pl->restore_status);

    return ret_status;
}

static QS_API_STATUS ActionTriggerDiagInfo(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_TRIGGER_DIAG_INFO *pl = (QS_PL_TRIGGER_DIAG_INFO *)payload;

    ret_status = QS_MGR_TriggerDiagnosticInfo(&pl->deviceID[0], pl->ext_status);

    return ret_status;
}

static QS_API_STATUS ActionGetDiagInfo(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_GET_DIAG_INFO *pl = (QS_PL_GET_DIAG_INFO *)payload;

    ret_status = QS_MGR_GetDiagnosticInfo(&pl->deviceID[0], pl->diag_info, pl->ext_status);

    return ret_status;
}

static QS_API_STATUS ActionHandleTimerExpiry(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION_HANDLE *session_handle = (QS_SESSION_HANDLE *)payload;
    ret_status = QS_MGR_HandleTimerExpiry(*session_handle);
    return ret_status;
}

static QS_API_STATUS ActionHandleWakeupTimerExpiry(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_SESSION_HANDLE *session_handle = (QS_SESSION_HANDLE *)payload;
    ret_status = QS_MGR_HandleWakeupTimerExpiry(*session_handle);
    return ret_status;
}

static QS_API_STATUS ActionResetQS(void *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_STOP *pl = (QS_PL_STOP *)payload;

    ret_status = QS_MGR_Reset(pl->ext_status);

    return ret_status;
}

