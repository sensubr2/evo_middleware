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
*  File Name           :  qs_payload.h
*  Author              :  Uvaraja Pandian
*
*  Description         :  Sync payload
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef QS_PAYLOAD_H_
#define QS_PAYLOAD_H_

#define QS_EV_BASE                      (0x000FF000UL)

/*External Events*/
#define QS_EV_INIT                      (QS_EV_BASE + 1)
#define QS_EV_STOP                      (QS_EV_BASE + 2)
#define QS_EV_REGISTER_CBK              (QS_EV_BASE + 3)
#define QS_EV_CREATE_SESSION            (QS_EV_BASE + 4)
#define QS_EV_DESTROY_SESSION           (QS_EV_BASE + 5)
#define QS_EV_GET_DEVICE_INFO           (QS_EV_BASE + 6)
#define QS_EV_ADD_DEVICE                (QS_EV_BASE + 7)
#define QS_EV_WAKEUP_CONFIRMED          (QS_EV_BASE + 8)
#define QS_EV_PREPARE_BRAND_LIST        (QS_EV_BASE + 9)
#define QS_EV_GET_BRAND_INFO            (QS_EV_BASE + 10)
#define QS_EV_SELECT_BRAND_INFO         (QS_EV_BASE + 11)
#define QS_EV_REPORT_KEY_VALIDATION_RESULT     (QS_EV_BASE + 12)
#define QS_EV_RESTORE                   (QS_EV_BASE + 13)
#define QS_EV_GET_VENDOR_INFO           (QS_EV_BASE + 14)
#define QS_EV_TIGGER_DIAG_INFO          (QS_EV_BASE + 15)
#define QS_EV_GET_DIAG_INFO             (QS_EV_BASE + 16)

/*Internally generated Events*/
#define QS_EV_INT_DISCOVERY_AUTO         (QS_EV_BASE + 20)
#define QS_EV_INT_IR_CB_CODESET_BINARY   (QS_EV_BASE + 21)
#define QS_EV_INT_RAPI_CB_DATA_RECEIVED  (QS_EV_BASE + 22)
#define QS_EV_INT_DISCOVERY_MANUAL_OSM   (QS_EV_BASE + 23)
#define QS_EV_INT_SIGNAL_CBK                (QS_EV_BASE + 24)
#define QS_EV_INT_MANUAL_KEY_VALIDATION  (QS_EV_BASE + 25)
#define QS_EV_INT_REMOTE_RESTORE             (QS_EV_BASE + 26)
#define QS_EV_INT_TIMER_EXPIRED          (QS_EV_BASE + 27)
#define QS_EV_INT_WAKEUP_TIMER_EXPIRED   (QS_EV_BASE + 28)
#define QS_EV_RESET                      (QS_EV_BASE + 29)

/*Response Payload Events*/
#define QS_EV_RESPONSE_PAYLOAD           (QS_EV_BASE + 30)

#define QS_EV_NONE                 (QS_EV_BASE + 40)

#define QS_INTERNAL_TASK_ID              (0xF0)
#define QS_SERVICE_ADAPTOR_TASK_ID       (0xF1)

typedef struct qs_pl_init
{
    QS_STRING db_path;
    QS_DB_MODE session_mode;
    QS_LOCALE_INFO qs_locale;
    QS_UINT32 *ext_status;
}QS_PL_INIT;

typedef struct qs_pl_stop
{
    QS_UINT32 *ext_status;
}QS_PL_STOP;

typedef struct qs_pl_register_cbk
{
    QS_SIGNAL_CBK signal_cbk;
    QS_UINT32 *ext_status;
}QS_PL_REGISTER_CBK;

typedef struct qs_pl_create_session
{
    QS_SESSION_PARAM *session_param;
    QS_SESSION_HANDLE *session_handle;
    QS_UINT32 *ext_status;
}QS_PL_CREATE_SESSION;

typedef struct qs_pl_destroy_session
{
    QS_SESSION_HANDLE session_handle;
    QS_UINT32 *ext_status;
}QS_PL_DESTROY_SESSION_PAYLOAD;

typedef struct qs_pl_add_device
{
    QS_SESSION_HANDLE session_handle;
    QS_DEVICE_INFO *device_info;
}QS_PL_ADD_DEVICE;

typedef struct qs_pl_get_device_info
{
    QS_SESSION_HANDLE session_handle;
    QS_UINT32 start_offset;
    QS_UINT32 request_count;
    QS_DEVICE_INFO *device_info;
    QS_UINT32 *device_info_len;
}QS_PL_GET_DEVICE_INFO;

typedef struct qs_pl_auto_discovery
{
    QS_SESSION_HANDLE session_handle;
}QS_PL_AUTO_DISCOVERY;

/*Payload of RAPI call back*/
typedef struct qs_pl_rapi_callback
{
    QS_UINT32 remote_id;       /* handle for session */
    QS_UINT16 record_length;
    QS_UINT8 record_data[QS_MAX_REMOTE_API_DATA_SIZE];
 }QS_PL_RAPI_CALLBACK;

/*Payload of Wakeup confirmed from MW */
typedef struct qs_pl_wakeup_confirmed
{
    QS_SESSION_HANDLE session_handle;       /* handle for session */
 }QS_PL_WAKEUP_CONFIRMED;

typedef struct qs_pl_prep_list
{
    QS_SESSION_HANDLE session_handle;
    QS_BRAND_LIST_TYPE brand_type;
    QS_STRING filter_string;
    QS_UINT32 *total_brand_count;
}QS_PL_PREP_LIST;

typedef struct qs_pl_get_brand_info
{
    QS_SESSION_HANDLE session_handle;
    QS_BRAND_LIST_TYPE brand_type;
    QS_UINT32 start_offset;
    QS_UINT32 request_count;
    QS_BRAND_INFO *brand_info;
    QS_UINT32 *brand_info_count;
}QS_PL_GET_BRAND_INFO;

typedef struct qs_pl_select_brand_info
{
    QS_SESSION_HANDLE session_handle;
    QS_BRAND_LIST_TYPE brand_type;
    QS_BRAND_INFO *brand_info;
}QS_PL_SELECT_BRAND_INFO;

typedef struct qs_pl_manual_key_validation
{
    QS_SESSION_HANDLE session_handle;
 }QS_PL_MANUAL_KEY_VALIDATION;

typedef struct qs_pl_signal_cbk
{
    QS_SESSION_HANDLE session_handle;
    QS_SIGNAL_TYPE type;
    QS_SIGNAL_PAYLOAD payload;
}QS_PL_SIGNAL_CBK;

typedef struct qs_pl_restore
{
    QS_SESSION_HANDLE session_handle;
    QS_BOOL *restore_status;
}QS_PL_RESTORE;

typedef struct qs_pl_do_remote_restore
{
    QS_SESSION_HANDLE session_handle;
}QS_PL_DO_REMOTE_RESTORE;

typedef struct
{
    QS_API_STATUS status;
}QS_PL_SYNC_RETURN;

typedef struct qs_pl_key_validation_result
{
    QS_SESSION_HANDLE session_handle;
    QS_BOOL validation_result;
}QS_PL_KEY_VALIDATION_RESULT;

typedef struct qs_pl_get_vendor_info
{
    QS_STRING info_str;                                 /* string of vendor infor */
    QS_UINT32 *ext_status;                              /* pointer to externsion status error */
}QS_PL_GET_VENDOR_INFO;

typedef struct qs_pl_trigger_diag_info
{
    QS_INT8 deviceID[QS_MAX_TARGET_DEVICE_LENGTH];      /* remote device address */
    QS_UINT32 *ext_status;                              /* pointer to externsion status error */
}QS_PL_TRIGGER_DIAG_INFO;

typedef struct qs_pl_Get_diag_info
{
    QS_INT8 deviceID[QS_MAX_TARGET_DEVICE_LENGTH];      /* remote device address */
    QS_DIAGNOSTIC_DATA *diag_info;                      /* pointer to diagnostic information */
    QS_UINT32 *ext_status;                              /* pointer to externsion status error */
}QS_PL_GET_DIAG_INFO;

typedef struct qs_pl_reset
{
    QS_UINT32 *ext_status;
}QS_PL_RESET;

#endif /* !QS_PAYLOAD_H_ */

