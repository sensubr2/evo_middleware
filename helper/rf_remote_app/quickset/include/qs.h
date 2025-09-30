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
*  File Name           :  qs.h
*  Author              :  Uvaraja Pandian
*
*  Description         :  Module interfaces are declared.
*
******************************************************************************/
#ifndef __QS_H__
#define __QS_H__

#ifdef __cplusplus
extern "C"{
#endif

/*project defines or configurations*/

/*component defines*/
/*Max length of the string*/
#define QS_MAX_DB_STRING_LENGTH 80
#define QS_MAX_STRING_LENGTH 50
#define QS_MAX_DEVICE_NAME_LENGTH 50
#define QS_MAX_TARGET_DEVICE_LENGTH 8
#define QS_MAX_STRING_LOCALE_LENGTH 10
#define QS_MAX_EDID_LENGTH 256
#define QS_MAX_CODESET_NAME_LENGTH 10
#define QS_MAX_WAKEUP_KEY_INFO 2
#define QS_MAX_BRAND_LIST_TYPE_SUPPORTED 2
#define QS_MAX_VENDOR_INFO_LENGTH 255
#define QS_MAX_DB_VERSION_LENGTH 80
#define QS_MAX_VERSION_LENGTH 30

#define QS_BITS_IN_BYTE (8)
#define QS_BITS_IN_SHORT (16)
#define QS_BITS_IN_THREE_BYTES (24)
#define QS_BYTE_MASK (0xFF)
#define QS_SHORT_MASK (0xFFFF)

/*MAX Session supported*/
#define QS_MAX_SESSION 1

/*Invalid session handle*/
#define QS_INVALID_SESSION_HANDLE 0xFFFF
#define QS_INVALID_UEI_SESSION_HANDLE 0
#define QS_INVALID_EDID_LENGTH 0

/*typedefs*/
/* This enumeration represents the API return status */
typedef enum _QS_API_STATUS
{
    QS_API_STATUS_SUCCESS = 0x00,               /*0x00*/
    QS_API_STATUS_INVALID_PARAMETER,            /*0x01*/
    QS_API_STATUS_SESSION_NOT_AVAILABLE,        /*0x02*/
    QS_API_STATUS_INTERNAL_FAILURE,             /*0x03*/
    QS_API_STATUS_TARGET_DEVICE_NOT_FOUND,      /*0x04*/
    QS_API_STATUS_FAILED = 0xFFFF
}QS_API_STATUS;

/* This enumeration represents the database mode*/
typedef enum _QS_DB_MODE
{
    QS_DB_MODE_LOCAL = 0x00,    /*DB mode is Local*/
    QS_DB_MODE_ONLINE = 0x01,   /*DB mode is Online*/
    QS_DB_MODE_INVALID = 0xFF
}QS_DB_MODE;

/* This enumeration represents the device type */
typedef enum _QS_DEVICE_TYPE
{
    QS_DEVICE_TYPE_DEFAULT = 0x00,  /*If device type is default, RFApp updates whether it is TV/AMP*/
    QS_DEVICE_TYPE_TV = 0x01,       /*Device Type is TV*/
    QS_DEVICE_TYPE_AMP = 0x02,      /*Device Type is AMP*/
    QS_DEVICE_TYPE_INVALID = 0xFF
}QS_DEVICE_TYPE;

/* This enumeration represents the signal type which will be invoked when quickset needs to update the caller */
typedef enum _QS_SIGNAL_TYPE
{
    QS_SIGNAL_TYPE_DEVICE_SELECT = 0x01,    /*payload is QS_PAYLOAD_DEVICE_SELECT*/
    QS_SIGNAL_TYPE_BRAND_SELECT = 0x02,     /*payload is QS_PAYLOAD_BRAND_SELECT*/
    QS_SIGNAL_TYPE_WAKEUP_DEVICE = 0x03,    /*payload is QS_PAYLOAD_WAKEUP_DEVICE*/
    QS_SIGNAL_TYPE_VALIDATE_KEY = 0x04,     /*payload is QS_PAYLOAD_VALIDATE_KEY*/
    QS_SIGNAL_TYPE_STATUS = 0x05            /*payload is QS_PAYLOAD_STATUS*/
}QS_SIGNAL_TYPE;

/* This enumeration represents the available brand list */
typedef enum _QS_BRAND_LIST_TYPE
{
    QS_BRAND_LIST_TYPE_POPULAR = 0x01,  /*Popular list available in the QS library*/
    QS_BRAND_LIST_TYPE_OTHER = 0x02,    /*Complete DB of brand lists*/
    QS_BRAND_LIST_TYPE_MAX = 0xFF
}QS_BRAND_LIST_TYPE;

/* This enumeration represents the reason for which wakeup device is required */
typedef enum _QS_WAKEUP_DEVICE
{
    QS_WAKEUP_DEVICE_DOWNLOAD_CODESET = 0x00,
    QS_WAKEUP_DEVICE_FOR_RESTORE = 0x01
}QS_WAKEUP_DEVICE;

/* This enumeration represents the restoration status */
typedef enum _QS_RESTORE_STATUS
{
    QS_RESTORE_STATUS_UNDEF = -1, /*Restore is not triggered by the Application*/
    QS_RESTORE_STATUS_SUCCESS = 0x01, /*Restore is triggered and failed to restore back its previous state*/
    QS_RESTORE_STATUS_FAILURE = 0x02
}QS_RESTORE_STATUS;

/* This enumeration represents session state status*/
typedef enum _QS_SESSION_STATUS
{
    QS_SESSION_STATUS_SUCCESS = 0x00,           /*Session operation has completed successfully*/
    QS_SESSION_STATUS_CANCELLED = 0x01,
    QS_SESSION_STATUS_FAILURE = 0x02,           /*Session operation has failed*/
    QS_SESSION_STATUS_ALREADY_CONFIGURED = 0x03, /*The same device is already confirgured*/
    QS_SESSION_STATUS_RESTORE = 0x04 /*Session is in Restore state */
}QS_SESSION_STATUS;

/* This struct represents the locale information */
typedef struct _QS_LOCALE_INFO
{
    QS_INT8 region[QS_MAX_STRING_LOCALE_LENGTH];
}QS_LOCALE_INFO;

/* This struct represents the QS start param*/
typedef struct _QS_INIT_PARAM
{
    QS_STRING db_path;
    QS_DB_MODE session_mode;
    QS_LOCALE_INFO qs_locale;
}QS_INIT_PARAM;

/* This struct represents the session parameters */
typedef struct _QS_SESSION_PARAM
{
    QS_INT8 target_deviceID[QS_MAX_TARGET_DEVICE_LENGTH];
    QS_DEVICE_TYPE device_type;
    QS_UINT8 *edid;
    QS_UINT32 edid_length;
}QS_SESSION_PARAM;

/* This struct represents the brand information */
typedef struct _QS_BRAND_INFO
{
    QS_UINT32 index;
    QS_INT8 brand_name[QS_MAX_DEVICE_NAME_LENGTH];
}QS_BRAND_INFO;

/* This struct represents the device information */
typedef struct _QS_DEVICE_INFO
{
    QS_DEVICE_TYPE device_type;
    QS_UINT32 index;
    QS_INT8 device_name[QS_MAX_DEVICE_NAME_LENGTH];
}QS_DEVICE_INFO;

/* This struct represents the key information */
typedef struct _QS_KEY_INFO
{
    QS_UINT32 key; /*This is directly mapping it to the quickset key enum values */
    QS_STRING key_string;
}QS_KEY_INFO;

/* This struct represents the Payload status */
typedef struct _QS_SESSION_STATUS_PAYLOAD
{
    QS_SESSION_STATUS session_status;
    QS_UINT32 error_no;
    QS_RESTORE_STATUS restore;
}QS_SESSION_STATUS_PAYLOAD;

/* This struct represents the diagnostics data */
typedef struct _QS_DIAGNOSTIC_DATA
{
    QS_INT8 volume_lock[QS_MAX_CODESET_NAME_LENGTH];
    QS_INT8 tv_codeset[QS_MAX_CODESET_NAME_LENGTH];
    QS_INT8 amp_codeset[QS_MAX_CODESET_NAME_LENGTH];
}QS_DIAGNOSTIC_DATA;

typedef struct _QS_PAYLOAD_DEVICE_SELECT
{
    QS_DEVICE_TYPE device_type;
    QS_UINT32 device_count;
}QS_PAYLOAD_DEVICE_SELECT;

typedef struct _QS_PAYLOAD_BRAND_SELECT
{
    QS_DEVICE_TYPE device_type;
    QS_BRAND_LIST_TYPE supported_types[QS_MAX_BRAND_LIST_TYPE_SUPPORTED];
}QS_PAYLOAD_BRAND_SELECT;

typedef struct _QS_PAYLOAD_WAKEUP_DEVICE
{
    QS_WAKEUP_DEVICE reason;
    QS_INT8 param[QS_MAX_CODESET_NAME_LENGTH];
    QS_KEY_INFO key[QS_MAX_WAKEUP_KEY_INFO];
}QS_PAYLOAD_WAKEUP_DEVICE;

typedef struct _QS_PAYLOAD_VALIDATE_KEY
{
    QS_INT8 codeset[QS_MAX_CODESET_NAME_LENGTH];
    QS_UINT32 total_codeset_no;
    QS_UINT32 current_codeset_no;
    QS_KEY_INFO key_info;
}QS_PAYLOAD_VALIDATE_KEY;

typedef union _QS_SIGNAL_PAYLOAD
{
    QS_PAYLOAD_DEVICE_SELECT device_select;
    QS_PAYLOAD_BRAND_SELECT brand_select;
    QS_PAYLOAD_WAKEUP_DEVICE wakeup_device;
    QS_PAYLOAD_VALIDATE_KEY validate_key;
    QS_SESSION_STATUS_PAYLOAD notify_status;
}QS_SIGNAL_PAYLOAD;

/*Callback function to register for sending the signal*/
typedef void (*QS_SIGNAL_CBK)(_in_ QS_SESSION_HANDLE session_handle, QS_SIGNAL_TYPE signal_type, QS_SIGNAL_PAYLOAD *payload);

/*prototypes*/
/*****************************************************************************
* Function Name :   QS_IF_Init
* Description   :   API to initialize the QS library.
* Parameters    :   QS_INIT_PARAM *qs_init_param - Parameter to initialize the library.
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_Init(_in_ QS_INIT_PARAM *init_param, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_IF_Stop
* Description   :   API to stop the QS library.
* Parameters    :   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_Stop(_out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_IF_RegisterSignalCBK
* Description   :   API to register the signal callback.
*                   This method will be invoked if the quickset needs to communicate to the caller.
* Parameters    :   QS_SIGNAL_CBK signal_cbk - Callback function
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_RegisterSignalCBK(_in_ QS_SIGNAL_CBK signal_cbk,
                                        _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_IF_CreateSession
* Description   :   API to create the quickset session.
* Parameters    :   QS_SESSION_PARAM *session_param - Pointer to the session parameter
*                   QS_SESSION_HANDLE *session_handle - Out session handle
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_CreateSession(_in_ QS_SESSION_PARAM *session_param,
                                    _out_ QS_SESSION_HANDLE *session_handle, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_IF_DestroySession
* Description   :   API to destroy the session.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_DestroySession(_in_ QS_SESSION_HANDLE session_handle, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_IF_GetDeviceInfo
* Description   :   API to get the device info. The data will be copied from the star offset to the requested count.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*                   QS_UINT32 start_offset - Start offset
*                   QS_UINT32 request_count - No of items to be copied,
*                       if requested is not available, it will copy the remaining items.
*                   QS_UINT32 *device_info_len - Length of the device_info
*                   QS_DEVICE_INFO *device_info - Out Caller should allocate memory for the requested count.
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_GetDeviceInfo(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_UINT32 start_offset,
                                        _in_ QS_UINT32 request_count, _out_ QS_DEVICE_INFO *device_info,
                                        _out_ QS_UINT32 *device_info_len);

/*****************************************************************************
* Function Name :   QS_IF_AddDevice
* Description   :   API to add the device info.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*                   QS_DEVICE_INFO *device_info - Device info object
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_AddDevice(_in_ QS_SESSION_HANDLE session_handle,
                                        _in_ QS_DEVICE_INFO *device_info);

/*****************************************************************************
* Function Name :   QS_IF_PrepareBrandList
* Description   :   API to prepare the brand list for the given brand info.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*                   QS_UINT32 brand_type - Brand Type whether it is Popular or Other brands
*                   QS_STRING filter_string - Filter String
*                   QS_UINT32 *total_brand_count - Total brand count retrieved for the given brand type.
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_PrepareBrandList(_in_ QS_SESSION_HANDLE session_handle,
                                        _in_ QS_BRAND_LIST_TYPE brand_type,
                                        _in_ QS_STRING filter_string,
                                        _out_ QS_UINT32 *total_brand_count);

/*****************************************************************************
* Function Name :   QS_IF_GetBrandInfo
* Description   :   API to get the brand list for the prepared list.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*                   QS_UINT32 brand_type - Brand Type whether it is Popular or Other brands
*                   QS_UINT32 start_offset - Start offset
*                   QS_UINT32 request_count - No of items to be copied,
*                       if requested is not available, it will copy the remaining items.
*                   QS_BRAND_INFO *brand_info - Brand Info
*                   QS_UINT32 brand_info_len - Length of the brand information
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_GetBrandInfo(_in_ QS_SESSION_HANDLE session_handle,
                                        _in_ QS_BRAND_LIST_TYPE brand_type,
                                        _in_ QS_UINT32 start_offset,
                                        _in_ QS_UINT32 request_count,
                                        _out_ QS_BRAND_INFO *brand_info,
                                        _out_ QS_UINT32 *brand_info_len);

/*****************************************************************************
* Function Name :   QS_IF_SelectBrand
* Description   :   API to select the brand.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*                   QS_UINT32 brand_type - Brand Type whether it is Popular or Other brands
*                   QS_BRAND_INFO *brand_info - brand Info
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_SelectBrand(_in_ QS_SESSION_HANDLE session_handle,
                                        _in_ QS_BRAND_LIST_TYPE brand_type,
                                        _in_ QS_BRAND_INFO *brand_info);

/*****************************************************************************
* Function Name :   QS_IF_ConfirmWakeup
* Description   :   API to update the QS that the device is waked up successfully.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_ConfirmWakeup(_in_ QS_SESSION_HANDLE session_handle);

/*****************************************************************************
* Function Name :   QS_IF_ReportKeyValidationResult
* Description   :   API to update the result of the key validation.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*                   QS_BOOL val_status - Validation status
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_ReportKeyValidationResult(_in_ QS_SESSION_HANDLE session_handle,
                                        _in_ QS_BOOL val_status);

/*****************************************************************************
* Function Name :   QS_IF_DoRestore
* Description   :   API to rol back to the previous state(ie before session create) of the remote.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*                   QS_BOOL restore_status - Restore status
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_DoRestore(_in_ QS_SESSION_HANDLE session_handle,
                                        _out_ QS_BOOL *restore_status);

/*****************************************************************************
* Function Name :   QS_IF_WakeupConfirmed
* Description   :   Remote wakeup confirmed from Application.
* Parameters    :   QS_SESSION_HANDLE *session_handle - session handle
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_WakeupConfirmed(_in_ QS_SESSION_HANDLE session_handle);

/*****************************************************************************
* Function Name :   QS_IF_GetVendorInfo
* Description   :   Get vendor info string
* Parameters    :   QS_STRING vendor_info - information string
*                   QS_UINT32 *ext_status - extended status
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_GetVendorInfo(_out_ QS_STRING vendor_info, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_IF_TriggerDiagInfoFetch
* Description   :   Trigget to get diag info
* Parameters    :   QS_INT8 deviceID - remote address
*                   QS_UINT32 *ext_status - extended status
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_TriggerDiagInfoFetch(_in_ QS_INT8 *deviceID, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_IF_GetDiagnosticInfo
* Description   :   get diag info
* Parameters    :   QS_INT8 deviceID - remote address
*                   QS_DIAGNOSTIC_DATA - Diagnostic data
*                   QS_UINT32 *ext_status - extended status
*
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_GetDiagnosticInfo(_in_ QS_INT8 *deviceID, _in_ QS_DIAGNOSTIC_DATA *diag_info, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_IF_Reset
* Description   :   API to reset the QS library.
* Parameters    :   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_IF_Reset(_out_ QS_UINT32 *ext_status);

#ifdef __cplusplus
}
#endif

#endif /* __QS_H__ */

