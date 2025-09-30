/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        : remote_quickset
*  Task/Module Name    : remote_quickset
*  File Name           : rqs_api.h
*  Author              : Vasundhara Kamat
*  Originated          : 12/07/2018
*
*  Description         : Header file for the interfaces/API's related to
*                      : the remote quickset feature
*
******************************************************************************/
#ifndef _RQS_API_H_
#define _RQS_API_H_

#include "type.h"

/* Defines */
#define RQS_API_HANDLE_INVALID               (0)
#define RQS_API_DEVICE_ID_LENGTH_MAX         (8)
#define RQS_API_DEVICE_NAME_LENGTH_MAX       (20)
#define RQS_API_DEVICE_CODESET_LENGTH_MAX    (10)
#define RQS_API_DEVICE_PARAM_LENGTH_MAX      (10)
#define RQS_API_DEVICE_BRAND_NAME_LENGTH_MAX (20)
#define RQS_API_TEST_KEY_LENGTH_MAX          (15)
#define RQS_API_NUM_TEST_KEYS                (2)
#define RQS_API_VENDOR_INFO_LENGTH_MAX       (255)
#define RQS_API_VOL_LOCK_INFO_LENGTH_MAX     (10)


/* Handle returned by remote quickset */
typedef ULONG RQS_API_HANDLE;

/* Status returned by remote quickset API's */
typedef enum rqs_api_status
{
    RQS_API_STATUS_OK                  = 0U,
    RQS_API_STATUS_NOT_OK              = 1U,
    RQS_API_STATUS_INVALID_PARAMETER   = 2U, /* input validation error */
    RQS_API_STATUS_TIMED_OUT           = 3U, /* timeout */
    RQS_API_STATUS_REQUEST_IN_PROGRESS = 4U  /* exsisting request in progress */
} RQS_API_STATUS;

/* Remote quickset device type */
typedef enum rqs_api_device_type
{
    RQS_API_DEVICE_TYPE_DEFAULT = 0x00, /* default device */
    RQS_API_DEVICE_TYPE_TV      = 0x01, /* tv device */
    RQS_API_DEVICE_TYPE_AMP     = 0x02, /* amp device */
    RQS_API_DEVICE_TYPE_INVALID = 0xFF
}RQS_API_DEVICE_TYPE;

/* Remote quickset brand list type */
/* This shall also be used as mask while notifying app
   take care while adding any further types */
typedef enum rqs_api_brand_list_type
{
    RQS_API_BRAND_LIST_TYPE_INVALID = 0x00,
    RQS_API_BRAND_LIST_TYPE_POPULAR = 0x01, /* popular brand list */
    RQS_API_BRAND_LIST_TYPE_OTHER   = 0x02  /* other brand list */
}RQS_API_BRAND_LIST_TYPE;

/* Remote quickset wakeup reason */
typedef enum rqs_api_dev_wakeup_reason
{
    RQS_API_DEV_WAKEUP_REASON_UNDEF   = -1,
    RQS_API_DEV_WAKEUP_REASON_CODESET = 0U, /* wakeup for codeset download */
    RQS_API_DEV_WAKEUP_REASON_RESTORE = 1U  /* wakeup for restoring previous codeset */
} RQS_API_DEV_WAKEUP_REASON;

/* Remote quickset events */
typedef enum rqs_api_ev
{
    RQS_API_EV_INVALID,
    RQS_API_EV_SELECT_DEVICE,       /* select device of the requested type - RQS_API_SELECT_DEVICE */
    RQS_API_EV_SELECT_BRAND,        /* select brand of the requested type - RQS_API_SELECT_BRAND */
    RQS_API_EV_WAKEUP_DEVICE,       /* wakeup device with some key  - RQS_API_WAKEUP_DEVICE */
    RQS_API_EV_PERFORM_VALIDATION,  /* validate the requested key - RQS_API_PERFORM_VALIDATION */
    RQS_API_EV_CONFIGURATION_STATUS /* configuration status - RQS_API_CONFIGURATION_STATUS */
}RQS_API_EV;

/* Remote quickset restore status */
typedef enum rqs_api_restore_status
{
    RQS_API_RESTORE_STATUS_UNDEF        = -1,
    RQS_API_RESTORE_STATUS_INITIATED    = 0U, /* Restore is initiated */
    RQS_API_RESTORE_STATUS_SUCCESS      = 1U, /* Restore is success */
    RQS_API_RESTORE_STATUS_FAILURE      = 2U  /* Restore is failure */
} RQS_API_RESTORE_STATUS;

/* Remote quickset configure status */
typedef enum rqs_api_configure_status
{
    RQS_API_CONFIGURE_STATUS_UNDEF                  = -1,
    RQS_API_CONFIGURE_STATUS_SUCCESS                = 0U, /* success */
    RQS_API_CONFIGURE_STATUS_INPROGRESS             = 1U, /* in progress */
    RQS_API_CONFIGURE_STATUS_CANCELLED              = 2U, /* cancelled */
    RQS_API_CONFIGURE_STATUS_FAILURE                = 3U, /* failure */
    RQS_API_CONFIGURE_STATUS_ALREADY_CONFIGURED     = 4U,  /* Already configured */
    RQS_API_CONFIGURE_STATUS_RESTORE                = 5U  /* Session in Restore state */
} RQS_API_CONFIGURE_STATUS;

/* Remote quickset validation result */
typedef enum rqs_api_validation_result
{
    RQS_API_VALIDATION_RESULT_UNDEF   = -1,
    RQS_API_VALIDATION_RESULT_SUCCESS = 0U, /* validation successfull */
    RQS_API_VALIDATION_RESULT_FAILURE = 1U  /* validation failed */
} RQS_API_VALIDATION_RESULT;

/* Remote quickset error source */
typedef enum rqs_api_error_source
{
    RQS_API_ERROR_SOURCE_INVALID          = -1,
    RQS_API_ERROR_SOURCE_UNKOWN           = 0U, /* error source unknown */
    RQS_API_ERROR_SOURCE_DBUS             = 1U, /* error source is DBUS */
    RQS_API_ERROR_SOURCE_SERVICE_PROVIDER = 2U  /* error source is service provider like rf4c3eapp process */
} RQS_API_ERROR_SOURCE;

/* Remote quickset start request */
typedef struct rqs_api_start_request
{
    RQS_API_DEVICE_TYPE device_type;                                /* device type like TV /AMP /Default. Mandatory param*/
    USHORT              edid_length;                                /* edid buffer length. MAX_EDID_SIZE_IN_BYTES or 0*/
    UBYTE               *edid;                                      /* edid buffer or NULL.Not mandatory param*/
    UBYTE               remote_dev_id[RQS_API_DEVICE_ID_LENGTH_MAX];/* remote device address .Mandatory param*/
} RQS_API_START_REQUEST;

/* Remote quickset device list request */
typedef struct rqs_api_device_list_request
{
    ULONG offset; /* offset of list */
    ULONG count;  /* count of list */
} RQS_API_DEVICE_LIST_REQUEST;

/* Remote quickset brand information */
typedef struct rqs_api_brand_info
{
    ULONG identifier;                                 /* brand identifier */
    UBYTE name[RQS_API_DEVICE_BRAND_NAME_LENGTH_MAX]; /* brand name */
} RQS_API_BRAND_INFO;

/* Remote quickset prepare brand list */
typedef struct rqs_api_prepare_brand_list
{
    RQS_API_BRAND_LIST_TYPE brand_list_type; /* brand list type */
    UBYTE                   *filter_str;     /* filter string */
} RQS_API_PREPARE_BRAND_LIST;

/* Remote quickset prepare brand list */
typedef struct rqs_api_prepare_brand_list_response
{
    ULONG count; /* Total number of brands */
} RQS_API_PREPARE_BRAND_LIST_RESPONSE;

/* Remote quickset brand list request */
typedef struct rqs_api_brand_list_request
{
    RQS_API_BRAND_LIST_TYPE brand_list_type; /* brand list type */
    ULONG                   offset;          /* offset of list */
    ULONG                   count;           /* count of list */
} RQS_API_BRAND_LIST_REQUEST;

/* Remote quickset device information */
typedef struct rqs_api_device_info
{
    RQS_API_DEVICE_TYPE device_type;                          /* device type like TV/AMP */
    ULONG               identifier;                           /* device identifier */
    UBYTE               name[RQS_API_DEVICE_NAME_LENGTH_MAX]; /* device name */
} RQS_API_DEVICE_INFO;

/* Remote quickset device list response */
typedef struct rqs_api_device_list_response
{
    ULONG               count;        /* device info count */
    RQS_API_DEVICE_INFO *device_list; /* device info array */
} RQS_API_DEVICE_LIST_RESPONSE;

/* Remote quickset brand list response */
typedef struct rqs_api_brand_list_response
{
    ULONG              count;       /* brand count */
    RQS_API_BRAND_INFO *brand_list; /* brand array */
} RQS_API_BRAND_LIST_RESPONSE;

/* Remote quickset select device */
typedef struct rqs_api_select_device
{
    RQS_API_DEVICE_TYPE device_type;  /* TV/AMP */
    ULONG               device_count; /* Num of devices available */
} RQS_API_SELECT_DEVICE;

/* Remote quickset select brand */
typedef struct rqs_api_select_brand
{
    RQS_API_DEVICE_TYPE device_type;           /* TV/AMP */
    ULONG               brand_list_types_mask; /* mask of available brand list types */
} RQS_API_SELECT_BRAND;

/* Remote quickset wakeup device */
typedef struct rqs_api_wakeup_device
{
    USHORT                    key_count;                         /* number of keys to be used for wakeup */
    UBYTE                     key[RQS_API_NUM_TEST_KEYS][RQS_API_TEST_KEY_LENGTH_MAX]; /* array of keys */
    RQS_API_DEV_WAKEUP_REASON reason;                            /* device wakeup reason like codeset or restore */
    union
    {
        UBYTE codeset[RQS_API_DEVICE_CODESET_LENGTH_MAX];        /* RQS_API_DEV_WAKEUP_REASON_CODESET */
    }data;
} RQS_API_WAKEUP_DEVICE;

/* Remote quickset perform device validation */
typedef struct rqs_api_perform_validation
{
    UBYTE key[RQS_API_TEST_KEY_LENGTH_MAX];           /* key to be validated */
    UBYTE codeset[RQS_API_DEVICE_CODESET_LENGTH_MAX]; /* codeset string */
    ULONG total_codeset;                              /* total number of codeset */
    ULONG current_codeset;                            /* current codeset */
} RQS_API_PERFORM_VALIDATION;

/* remote quickset extended error */
typedef struct rqs_api_extended_error
{
    RQS_API_ERROR_SOURCE error_source; /* error source like DBUS/rf4ceapp */
    ULONG                error_id;     /* unique error id */
} RQS_API_EXTENDED_ERROR;

/* remote quickset diagnostic information */
typedef struct rqs_api_diag_info
{
    UBYTE tv_codeset[RQS_API_DEVICE_CODESET_LENGTH_MAX];   /* available tv codeset */
    UBYTE amp_codeset[RQS_API_DEVICE_CODESET_LENGTH_MAX];  /* available amp codeset */
    UBYTE vol_lock_info[RQS_API_VOL_LOCK_INFO_LENGTH_MAX]; /* volume lock string */
} RQS_API_DIAG_INFO;

/* remote quickset configuration status */
typedef struct rqs_api_configuration_status
{
    RQS_API_CONFIGURE_STATUS status;         /* configure status like success/failure/cancelled */
    RQS_API_EXTENDED_ERROR   ext_error;      /* Valid when status is not RQS_API_CONFIGURE_STATUS_SUCCESS */
    RQS_API_RESTORE_STATUS   restore_status; /* restore status like success/failure */
} RQS_API_CONFIGURATION_STATUS;

/* remote quickset response */
typedef struct rqs_api_response
{
    RQS_API_EV event;
    union
    {
        RQS_API_SELECT_DEVICE        select_device_info;
        RQS_API_SELECT_BRAND         select_brand_info;
        RQS_API_WAKEUP_DEVICE        wakeup_device_info;
        RQS_API_PERFORM_VALIDATION   perform_validation_info;
        RQS_API_CONFIGURATION_STATUS status_info;
    }data;
} RQS_API_RESPONSE;

/* remote quickset response callback */
typedef void (*RQS_API_RESPONSE_CB)(RQS_API_HANDLE request_handle, RQS_API_RESPONSE *response);

/******************************************************************************
 * Function: RQS_API_Init
 ******************************************************************************/
/*!
 *
 * \brief       Init RQS. Creates the RQS proxy thread
 *
 * \param[in]   None
 *
 * \param[out]  None
 *
 * \return      None
 ******************************************************************************/
void RQS_API_Init(void);

/******************************************************************************
 * Function: RQS_API_Start
 ******************************************************************************/
/*!
 *
 * \brief       This API is to start remote device configuration
 *
 * \param[in]   RQS_API_REQUEST *request_info - remote quickset params like
 *              device address, device type, edid
 * \param[in]   RQS_API_RESPONSE_CB response_cbk - response callback
 * \param[out]  RQS_API_HANDLE *request_handle
 * \param[out]  RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return      RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_Start(RQS_API_START_REQUEST *request_info,
                             RQS_API_RESPONSE_CB response_cbk,
                             RQS_API_HANDLE *request_handle,
                             RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 * Function: RQS_API_Stop
 ******************************************************************************/
/*!
 *
 * \brief      This API is to stop remote device configuration
 *
 * \param[in]  RQS_API_HANDLE request_handle - request handle
 * \param[out] RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return     RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_Stop(RQS_API_HANDLE request_handle,
                            RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 * Function: RQS_API_DoRestore
 ******************************************************************************/
/*!
 *
 * \brief      This API is to restore remote device configuration. This shall be
 *             called prior to stopping remote device configuration
 * \param[in]  RQS_API_HANDLE request_handle - request handle
 * \param[out] BOOLEAN *restore_initiated - true if initiated else false
 *
 * \return     RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_DoRestore(RQS_API_HANDLE request_handle,
                                 BOOLEAN *restore_initiated);

/******************************************************************************
 * Function: RQS_API_GetDeviceList
 ******************************************************************************/
/*!
 *
 * \brief           This API is to get remote configuration device list. This shall
 *                  be called on RQS_API_EV_SELECT_DEVICE notification
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_DEVICE_LIST_REQUEST *req_info - request info
 * \param[out]      RQS_API_DEVICE_LIST_RESPONSE *device_list
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_GetDeviceList(RQS_API_HANDLE request_handle,
                                     RQS_API_DEVICE_LIST_REQUEST *req_info,
                                     RQS_API_DEVICE_LIST_RESPONSE *device_list);

/******************************************************************************
 * Function: RQS_API_SelectDevice
 ******************************************************************************/
/*!
 *
 * \brief           This API is to select device from list of devices
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_DEVICE_INFO *device - device info to be added
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_SelectDevice(RQS_API_HANDLE request_handle,
                                    RQS_API_DEVICE_INFO *device);

/******************************************************************************
 * Function: RQS_API_PrepareBrandList
 ******************************************************************************/
/*!
 *
 * \brief           This API is to prepare brand list. This should be called
 *                  on RQS_API_EV_SELECT_BRAND notification
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_PREPARE_BRAND_LIST *req_info -request info like filter
 *                  string, type of brand
 * \param[out]      RQS_API_PREPARE_BRAND_LIST_RESPONSE *response
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_PrepareBrandList(RQS_API_HANDLE request_handle,
                                        RQS_API_PREPARE_BRAND_LIST *req_info,
                                        RQS_API_PREPARE_BRAND_LIST_RESPONSE *response);

/******************************************************************************
 * Function: RQS_API_GetBrandList
 ******************************************************************************/
/*!
 *
 * \brief           This API is to get brand list. This should be called
 *                  after brand list count is available
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_BRAND_LIST_REQUEST *req_info - req info
 * \param[out]      RQS_API_BRAND_LIST_RESPONSE *brand_list - brand list
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_GetBrandList(RQS_API_HANDLE request_handle,
                                    RQS_API_BRAND_LIST_REQUEST *req_info,
                                    RQS_API_BRAND_LIST_RESPONSE *brand_list);

/******************************************************************************
* Function: RQS_API_SelectBrand
 ******************************************************************************/
/*!
 *
 * \brief           This API is to select brand. This should be called
 *                  after brand list is available
 *
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_BRAND_LIST_TYPE brand_list_type - list type
 * \param[in]       RQS_API_BRAND_INFO *brand - brand info to be set
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_SelectBrand(RQS_API_HANDLE request_handle,
                                   RQS_API_BRAND_LIST_TYPE brand_list_type,
                                   RQS_API_BRAND_INFO *brand);

/******************************************************************************
 * Function: RQS_API_ConfirmWakeup
 ******************************************************************************/
/*!
 *
 * \brief           This API is to confirm wakeup of device. This shall
 *                  be called on RQS_API_EV_WAKEUP_DEVICE notification.
 *
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 *
 * \return          RQS_API_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_ConfirmWakeup(RQS_API_HANDLE request_handle);

/******************************************************************************
 * Function: RQS_API_UpdateValidationResult
 ******************************************************************************/
/*!
 *
 * \brief           This API is to confirm if the validation was successfull/failure.
 *                  This shall be called on RQS_API_EV_PERFORM_VALIDATION notification.
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_VALIDATION_RESULT result
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_UpdateValidationResult(RQS_API_HANDLE request_handle,
                                              RQS_API_VALIDATION_RESULT result);


/******************************************************************************
 * Function: RQS_API_GetVendorInfo
 ******************************************************************************/
/*!
 *
 * \brief           This API is to get vendor info string
 *
 * \param[out]      UBYTE *vendor_info - vendor info string of RQS_API_VENDOR_INFO_LENGTH_MAX
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_GetVendorInfo(UBYTE *vendor_info,
                                     RQS_API_EXTENDED_ERROR *ext_error);


/******************************************************************************
 * Function: RQS_API_TriggerDiagInfoFetch
 ******************************************************************************/
/*!
 *
 * \brief           This API is to trigger diagnostic information fetch
 * \param[in]       UBYTE *remote_dev_id - remote device ID of RQS_API_DEVICE_ID_LENGTH_MAX
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/

RQS_API_STATUS RQS_API_TriggerDiagInfoFetch(UBYTE *remote_dev_id,
                                            RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 * Function: RQS_API_GetDiagInfo
 ******************************************************************************/
/*!
 *
 * \brief           This API is to get diagnostic information like codeset, volume lock
 * \param[in]       UBYTE *remote_dev_id - remote device ID of RQS_API_DEVICE_ID_LENGTH_MAX
 *       [out]      RQS_API_DIAG_INFO *diag_info - diagnostic information data
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error - extended error info
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/

RQS_API_STATUS RQS_API_GetDiagInfo(UBYTE *remote_dev_id,
                                   RQS_API_DIAG_INFO *diag_info,
                                   RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 * Function: RQS_API_Reset
 ******************************************************************************/
/*!
 *
 * \brief           This API is used to reset the quickset paried device
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error - extended error info
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/

RQS_API_STATUS RQS_API_Reset(RQS_API_EXTENDED_ERROR *ext_error);

#endif /* _RQS_API_H_ */
