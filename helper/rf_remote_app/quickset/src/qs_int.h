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
*  File Name           :  qs_int.h
*  Author              :  Uvaraja Pandian
*
*  Description         :  Quickset internal declarations
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef QS_INT_H_
#define QS_INT_H_

#define MAX_SESSION_IDENTIFIER_VALUE (0xFFFF)
#define INTERNAL_SESSION_ERROR_STATUS_DEVICE_NOT_MATCHED 1

#define QS_MAX_REMOTE_API_DATA_SIZE 200

typedef QS_UINT32 QS_INTERNAL_STATUS; /*XX | YY ==> XX MASK | YY VALUE*/

#define QS_INTERNAL_STATUS_SUCCESS 0
#define QS_INTERNAL_UEI_UNINTIALIZED_ERROR 0x2

/*First 2 bytes provides the Mask value and next 2 bytes provides the status*/
#define QS_MAKE_EXTD_STATUS(__X__, __Y__) ((__X__ << 16) | (__Y__))

#define QS_INT_POPULAR_BRAND_INDEX 0
#define QS_INT_OTHER_BRAND_INDEX 1

typedef enum _QS_EXTD_STATUS_MASK
{
    QS_EXTD_STATUS_MASK_QUICKSET = 0x01,
    QS_EXTD_STATUS_MASK_UAPI = 0x02,
    QS_EXTD_STATUS_MASK_INT_SESSION = 0x03
}QS_EXTD_STATUS_MASK;

typedef enum _QS_TARGET_DEVICE_TYPE
{
    QS_TARGET_DEVICE_TYPE_RF4CE = 0x01,
    QS_TARGET_DEVICE_TYPE_WIFI = 0x02,
    QS_TARGET_DEVICE_TYPE_BLUETOOTH = 0x03,
    QS_TARGET_DEVICE_TYPE_INVALID = 0xFF
}QS_TARGET_DEVICE_TYPE;

typedef enum _QS_SESSION_STATE
{
    QS_SESSION_STATE_NONE                       = 0x01,
    QS_SESSION_STATE_CREATED,                   /*0x02*/
    QS_SESSION_STATE_LIST_RETRIEVED,            /*0x03*/
    QS_SESSION_STATE_LIST_SELECTED,             /*0x04*/
    QS_SESSION_STATE_CODESET_FETCHED,           /*0x05*/
    QS_SESSION_STATE_DOWNLOAD_STARTED,          /*0x06*/
    QS_SESSION_STATE_DOWNLOAD_COMPLETED,        /*0x07*/
    QS_SESSION_STATE_VALIDATION,                /*0x08*/
    QS_SESSION_STATE_RESTORE,                   /*0x09*/
    QS_SESSION_STATE_COMPLETED,                 /*0x0A*/
    QS_SESSION_STATE_INVALID = 0xFF
}QS_SESSION_STATE;

typedef enum _QS_INT_RESTORE_STATE
{
    QS_INT_RESTORE_STATE_NONE                   = 0x01,
    QS_INT_RESTORE_STATE_STARTED,               /*0x02*/
    QS_INT_RESTORE_STATE_IN_PROGRESS,           /*0x03*/
    QS_INT_RESTORE_STATE_COMPLETED,             /*0x04*/
    QS_INT_RESTORE_STATE_NOT_TRIGGERED,         /*0x05*/
    QS_INT_RESTORE_STATE_NOT_REQUIRED,          /*0x06*/
    QS_INT_RESTORE_STATE_INVALID = 0xFF
}QS_INT_RESTORE_STATE;

typedef enum _QS_CONTROLLER_TYPE
{
    QS_CONTROLLER_TYPE_AUTO = 0x01,
    QS_CONTROLLER_TYPE_MANUAL_OSM = 0x02,
}QS_CONTROLLER_TYPE;

/* This enumeration represents key validation result*/
typedef enum _QS_KEY_VALIDATION
{
    QS_KEY_VALIDATION_GET_NEXT_KEY  = 0x00,         /* go for next key Validation*/
    QS_KEY_VALIDATION_SUCCESS       = 0x01,         /* Validate Success */
    QS_KEY_VALIDATION_FAILURE       = 0x02,         /* Validate failure & could not find codeset */
    QS_KEY_VALIDATION_ERROR         = 0x03          /* Validate quickset library error */
}QS_KEY_VALIDATION_RESULT;

typedef struct _QS_AUTO_DISCOVERY
{
    QS_DEVICE_TYPE device_type;
    QS_INT8 brand_name[QS_MAX_DEVICE_NAME_LENGTH];
    QS_INT8 codeset[QS_MAX_CODESET_NAME_LENGTH];
    QS_UINT32 max_value;
}QS_AUTO_DISCOVERY;

typedef struct _QS_MANUAL_OSM_DISCOVERY_INFO
{
    QS_BRAND_LIST_TYPE list_type;
    QS_BRAND_INFO *brand_info;
    QS_UINT32 total_brand_count;
    QS_INT8 filter_str[QS_MAX_DEVICE_NAME_LENGTH];
}QS_MANUAL_OSM_DISCOVERY_INFO;

typedef struct _QS_MANUAL_OSM_DISCOVERY
{
    QS_MANUAL_OSM_DISCOVERY_INFO info[QS_MAX_BRAND_LIST_TYPE_SUPPORTED];
    QS_BRAND_INFO selected_info;
}QS_MANUAL_OSM_DISCOVERY;

typedef struct _QS_DISCOVERY_INFO
{
    QS_CONTROLLER_TYPE type;
    union
    {
        QS_AUTO_DISCOVERY auto_discovery;
        QS_MANUAL_OSM_DISCOVERY osm_model;
    }data;
}QS_DISCOVERY_INFO;

typedef struct _QS_RAPI_INFO
{
    QS_UINT8 rapi_setrecord_count;      /* No of RAPI callback expecting for set Record function in codeset download*/
}QS_RAPI_INFO;

typedef struct _QS_KEY_VALIDATION_INFO
{
    QS_UINT32 codesets_total;                               /* total count of codesets in key validation */
    QS_UINT32 codesets_completed;                           /* count of completed codesets in key validation */
    QS_UINT32 osm_test_key;                                 /* current osm test key value */
    QS_INT8 osm_cur_codesetname[QS_MAX_CODESET_NAME_LENGTH];    /* this is codeset name is used while doing osm search. do not display this information to the user */
    QS_KEY_VALIDATION_RESULT validation_result;             /* enum of validation result */
    QS_BOOL keyvalidation_only;                             /* flag for validation of test key with skipping codeset download bcoz remote codeset & current codeset is same */
}QS_KEY_VALIDATION_INFO;

typedef struct _QUICKSET_OSM_KEY_STRING
{
    QS_UINT32 osm_key_value;
    QS_STRING key_name;
}QUICKSET_OSM_KEY_STRING;

typedef enum _QS_VOLUME_LOCK_KEY_VALUE
{
    QS_VOLUME_LOCK_KEY_VALUE_TV  = 0x01, /*TV Mode volume lock key value*/
    QS_VOLUME_LOCK_KEY_VALUE_AMP = 0x15, /*Amplifier Mode volume lock key value*/
    QS_VOLUME_LOCK_KEY_VALUE_STB = 0x0B, /*STB Mode volume lock key value*/
    QS_VOLUME_LOCK_KEY_VALUE_INVALID = 0xFFFF  /*Invalid Mode volume lock key value*/
}QS_VOLUME_LOCK_KEY_VALUE;

typedef struct _QS_REMOTE_PROPERTIES
{
    QS_VOLUME_LOCK_KEY_VALUE volume_lock;
    QS_INT8 tv_codeset[QS_MAX_CODESET_NAME_LENGTH];
    QS_INT8 amp_codeset[QS_MAX_CODESET_NAME_LENGTH];
}QS_REMOTE_PROPERTIES;

typedef struct _QS_RESTORE_INFO
{
    QS_INT_RESTORE_STATE restore_state;
    QS_RESTORE_STATUS restore_status;
    QS_BOOL is_record_collected;
    QS_REMOTE_PROPERTIES remote_prop;
}QS_RESTORE_INFO;

typedef struct _QS_STB_CODESET
{
    QS_VOLUME_LOCK_KEY_VALUE volume_lock;
    QS_INT8 codeset[QS_MAX_CODESET_NAME_LENGTH];
}QS_STB_CODESET;

typedef struct _QS_DOWNLOAD_INFO
{
    QS_SESSION_STATUS session_status;
    QS_UINT32 error_no;
}QS_DOWNLOAD_INFO;


typedef struct _QS_SESSION
{
    QS_BOOL is_used;
    QS_SESSION_HANDLE session_handle;
    QS_UINT32 alarm_handle;
    QS_SESSION_PARAM session_param;
    QS_DEVICE_TYPE cur_dev_type;
    QS_SESSION_HANDLE uei_handle;
    QS_SESSION_STATE session_state;
    QS_DISCOVERY_INFO discovery_info;
    QS_UINT8 remote_id;
    QS_RAPI_INFO rapi_info;
    QS_KEY_VALIDATION_INFO key_validation_info;
    QS_RESTORE_INFO restore_info;
    QS_STB_CODESET last_codeset_downloaded;
    QS_DOWNLOAD_INFO last_download_info;
    QS_UINT32 wakeup_alarm_handle;
}QS_SESSION;

typedef struct _QS_RAPI_DATA
{
    QS_UINT32 remote_id;       /* Remote ID */
    QS_UINT16 record_length;
    QS_UINT8 record_data[QS_MAX_REMOTE_API_DATA_SIZE];
}QS_RAPI_DATA;

typedef struct _QS_INFO
{
    QS_INT8 qs_db[QS_MAX_DB_STRING_LENGTH];
    QS_SESSION qs_session[QS_MAX_SESSION];
    QS_DB_MODE db_mode;
    QS_LOCALE_INFO qs_locale;
    QS_BOOL qs_diagnostic_req;
    QS_DIAGNOSTIC_DATA diag_data;
    QS_BOOL is_started;
    QS_SIGNAL_CBK signal_cbk;
}QS_INFO;

#endif /* !QS_INT_H_ */

