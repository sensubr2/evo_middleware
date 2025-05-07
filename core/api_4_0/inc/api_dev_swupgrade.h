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
*  Project Name        :  Core
*  Task/Module Name    :  SW upgrade
*  File Name           :  api_dev_swupgrade.h
*  Author              :  Vasundhara Kamat
*  Originated          :  10/04/2018
*
*  Description         :  Header file for the API functions related to
*                      :  the device SW upgrade
*
******************************************************************************/
#ifndef APIDEVSWUPGRADE_H
#define APIDEVSWUPGRADE_H

#define SW_UPGRADE_INVALID_SESSION_ID           0xFFFFFFFF

#define SW_UPGRADE_VERSION_MAX_LEN              (30)
#define SW_UPGRADE_SRC_FILE_PATH_MAX_LEN        (128)
#define SW_UPGRADE_ERROR_DESCRIPTION_MAX_LEN    (100)

/* Status returned by SW upgrade CORE API's */
typedef enum sw_upgrade_api_status
{
    SW_UPGRADE_STATUS_OK                                = 0U,
    SW_UPGRADE_STATUS_NOT_OK                            = 1U,
    SW_UPGRADE_STATUS_INVALID_PARAMETER                 = 2U,  /* input validation error */
    SW_UPGRADE_STATUS_TIMED_OUT                         = 3U,  /* timeout */
    SW_UPGRADE_STATUS_MAX_SESSION_EXCEEDED              = 4U,  /* max sessions exceeded */
    SW_UPGRADE_STATUS_DEVICE_NOT_FOUND                  = 5U,  /* Device not found */
    SW_UPGRADE_STATUS_DOWNLOAD_NOT_REACHABLE            = 6U,  /* File not found or  Source corrupted */
    SW_UPGRADE_STATUS_DOWNLOAD_INFO_UNAVAILABLE         = 7U,  /* upgrade params are not set*/
    SW_UPGRADE_STATUS_DBUS_ERROR_NO_REPLY               = 8U,  /* No reply occures  when adaptor not returns while calling from proxy */
    SW_UPGRADE_STATUS_DBUS_ERROR_SERVICE_UNKNOWN        = 9U,  /* DBUS API Error - Service Unknown for  when calling wrong api from proxy if not available in adaptor */
    SW_UPGRADE_STATUS_DBUS_ERROR_UNKNOWN                = 10U  /* DBUS API Error - Unknown add above dbus errors */
} SW_UPGRADE_API_STATUS;

/* SW upgrade device */
typedef enum sw_upgrade_device_type
{
    SW_UPGRADE_DEVICE_TYPE_INVALID = 0,
    SW_UPGRADE_DEVICE_TYPE_RF4CE   = 1 /* rf4ce device */
}SW_UPGRADE_DEVICE_TYPE;

/* SW upgrade mode */
typedef enum sw_upgrade_mode
{
    SW_UPGRADE_MODE_INVALID   = -1,
    SW_UPGRADE_MODE_NORMAL    = 0U,         /* normal mode of SW upgrade */
    SW_UPGRADE_MODE_FORCED    = 1U          /* forced mode of SW upgrade */
}SW_UPGRADE_MODE;

/* SW upgrade source type */
typedef enum sw_upgrade_src_type
{
    SW_UPGRADE_SRC_TYPE_INVALID = -1,
    SW_UPGRADE_SRC_TYPE_DEFAULT = 0U,          /* pass default if not passing src info */
    SW_UPGRADE_SRC_TYPE_FILE    = 1U,          /* type of source for SW upgrade is FILE */

}SW_UPGRADE_SRC_TYPE;

/* SW upgrade state */
typedef enum sw_upgrade_session_state
{
    SW_UPGRADE_SESSION_STATE_NONE              = 0U,
    SW_UPGRADE_SESSION_STATE_CONFIGURED        = 1U,
    SW_UPGRADE_SESSION_STATE_STARTED           = 2U,
    SW_UPGRADE_SESSION_STATE_IN_PROGRESS       = 3U,
    SW_UPGRADE_SESSION_STATE_CANCEL_REQUESTED  = 4U,
    SW_UPGRADE_SESSION_STATE_COMPLETED         = 5U
}SW_UPGRADE_SESSION_STATE;

/* SW upgradabality status */
typedef enum sw_upgradability_status
{
    SW_UPGRADABILTY_STATUS_NONE          = -1,
    SW_UPGRADABILTY_STATUS_REQUIRED      = 0U,        /* Device SW upgrade is required as device is on lower version */
    SW_UPGRADABILTY_STATUS_NOT_REQUIRED  = 1U,        /* Device SW upgrade is not required as already on latest version */
    SW_UPGRADABILTY_STATUS_ERROR         = 2U         /* Error */
}SW_UPGRADABILITY_STATUS;

/* SW upgradabality error reason */
typedef enum sw_upgradability_error_reason
{
    SW_UPGRADABILITY_ERROR_REASON_NONE                       = -1,
    SW_UPGRADABILTY_ERROR_REASON_DEVICE_NOT_FOUND            = 0U,  /* Device not found */
    SW_UPGRADABILTY_ERROR_REASON_INVALID_SOURCE              = 1U,  /* Source corrupted */
    SW_UPGRADABILTY_ERROR_REASON_DEV_SW_VERSION_UNAVAILABLE  = 2U   /* Current SW version not available */
}SW_UPGRADABILITY_ERROR_REASON;

/* SW upgrade completion status */
typedef enum sw_upgrade_completion_status
{
    SW_UPGRADE_COMPLETION_STATUS_INVALID    = -1,
    SW_UPGRADE_COMPLETION_STATUS_SUCCESS    = 0U,
    SW_UPGRADE_COMPLETION_STATUS_FAILED     = 1U,
    SW_UPGRADE_COMPLETION_STATUS_CANCELLED  = 2U
}SW_UPGRADE_COMPLETION_STATUS;

/* SW upgrade completion error reason */
typedef enum sw_upgrade_completion_error_reason
{
    SW_UPGRADE_COMPLETION_ERROR_REASON_INVALID                = -1,
    SW_UPGRADE_COMPLETION_ERROR_REASON_TIMEOUT                = 0U, /* timeout */
    SW_UPGRADE_COMPLETION_ERROR_REASON_TARGET_VERSION_LESS    = 1U, /* Target Version LESS */
    SW_UPGRADE_COMPLETION_ERROR_REASON_TARGET_VERSION_EQUAL   = 2U, /* Target Version EQUAL*/
    SW_UPGRADE_COMPLETION_ERROR_REASON_INTERNAL               = 3U  /* internal failure */
}SW_UPGRADE_COMPLETION_ERROR_REASON;

typedef struct sw_upgrade_src_info
{
    SW_UPGRADE_SRC_TYPE src_type;                           /* SW upgrade source type like file or ip */
    union
    {
        UBYTE file_path[SW_UPGRADE_SRC_FILE_PATH_MAX_LEN];  /* SW upgrade source file path */
    }data;
} SW_UPGRADE_SRC_INFO;

typedef struct sw_upgrade_device
{
    SW_UPGRADE_DEVICE_TYPE device;             /* Device type like RF4CE*/
    UBYTE *device_id;                          /* Device address */
    UBYTE device_id_len;                      /* Device address length */
} SW_UPGRADE_DEVICE;

typedef struct sw_upgrade_params
{
    SW_UPGRADE_MODE mode;                           /* Mode of update forced or normal */
    SW_UPGRADE_SRC_INFO src_info;                   /* SW upgarde source info */
} SW_UPGRADE_PARAMS;

typedef struct sw_upgradability_info
{
    SW_UPGRADABILITY_STATUS status;                 /* upgradability status */
    SW_UPGRADABILITY_ERROR_REASON err_reason;       /* SW upgardability error reason. Valid only for error status*/
    UBYTE sw_version[SW_UPGRADE_VERSION_MAX_LEN];
} SW_UPGRADABILTY_INFO;

typedef struct sw_upgrade_error_info
{
    SW_UPGRADE_COMPLETION_ERROR_REASON error_reason;                /* error reason */
    ULONG error_id;                                                 /* For future use*/
    UBYTE error_description[SW_UPGRADE_ERROR_DESCRIPTION_MAX_LEN];  /* For future use*/
} SW_UPGRADE_ERROR_INFO;

typedef struct sw_upgrade_status_info
{
    SW_UPGRADE_SESSION_STATE upgrade_state;          /* state of the SW upgrade */
    SW_UPGRADE_COMPLETION_STATUS upgrade_status;     /* status of SW upgrade valid when SW upgrade state is completed */
    UBYTE upgrade_percent;                           /* valid when SW upgrade state is started/ in progress/ completed success state */
    UBYTE sw_version[SW_UPGRADE_VERSION_MAX_LEN];    /* valid when SW upgrade state is started/ in progress/ completed success state */
    SW_UPGRADE_ERROR_INFO error_info;                /* valid when SW upgrade status is failed */
} SW_UPGRADE_STATUS_INFO;

/******************************************************************************
 * Function: APIGetDeviceSWVersion
 ******************************************************************************/
/*!
 *
 * \brief      This API is to get the device software version
 *
 *
 * \param[in]  SW_UPGRADE_DEVICE_INFO *device_info - SW upgrade device info like type of device
 *                                                    and device address
 * \param[out] UBYTE *version - SW version string of SW_UPGRADE_VERSION_MAX_LEN
 *
 * \return     SW_UPGRADE_STATUS_OK - On Success
 *             SW_UPGRADE_STATUS_NOT_OK - On Failure
 *             SW_UPGRADE_STATUS_INVALID_PARAMETER - Illegal parameter
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APIGetDeviceSWVersion(SW_UPGRADE_DEVICE *device_info,
                                             UBYTE *sw_version);


/******************************************************************************
 * Function: APICreateSWUpgradeSession
 ******************************************************************************/
/*!
 *
 * \brief      This API is to create SW upgrade session
 * \param[in]  SW_UPGRADE_DEVICE_INFO *device_info - SW upgrade device info like
 *                        type of device and device address
 * \param[out] ULONG *session_id - SW upgrade session id
 *
 * \return     SW_UPGRADE_STATUS_OK - On Success
 *             SW_UPGRADE_STATUS_NOT_OK - On Failure
 *             SW_UPGRADE_STATUS_INVALID_PARAMETER - Illegal parameter
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APICreateSWUpgradeSession(SW_UPGRADE_DEVICE *device_info,
                                                 ULONG *session_id);

/******************************************************************************
 * Function: APIDestroySWUpgradeSession
 ******************************************************************************/
/*!
 *
 * \brief      This API is to destroy SW upgrade session
 * \param[in]  ULONG session_id - SW upgrade session id
 *
 * \return     SW_UPGRADE_STATUS_OK - On Success
 *             SW_UPGRADE_STATUS_NOT_OK - On Failure
 *             SW_UPGRADE_STATUS_INVALID_PARAMETER - Illegal parameter
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APIDestroySWUpgradeSession(ULONG session_id);

/******************************************************************************
 * Function: APICheckSWUpgrade
 ******************************************************************************/
/*!
 *
 * \brief      This API is to check device software is required
 * \param[in]  ULONG session_id - SW upgrade session id
 * \param[in]  SW_UPGRADE_PARAMS *upgrade_params -  SW upgrade params
 * \param[out] SW_UPGRADABILTY_INFO *upradability_info - info on check status
 *
 * \return     SW_UPGRADE_STATUS_OK - On Success
 *             SW_UPGRADE_STATUS_NOT_OK - On Failure
 *             SW_UPGRADE_STATUS_INVALID_PARAMETER - Illegal parameter
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APICheckSWUpgrade(ULONG session_id,
                                         SW_UPGRADE_PARAMS *upgrade_params,
                                         SW_UPGRADABILTY_INFO *upradability_info);

/******************************************************************************
 * Function: APISetSWUpgradeParams
 ******************************************************************************/
/*!
 *
 * \brief      This API is to set paramaters to upgrade device software
 *
 * \param[in]  ULONG session_id - SW upgrade session id
 * \param[in]  SW_UPGRADE_PARAMS *upgrade_params - SW upgrade params like type and path of source
 *
 * \return     SW_UPGRADE_STATUS_OK - On Success
 *             SW_UPGRADE_STATUS_NOT_OK - On Failure
 *             SW_UPGRADE_STATUS_INVALID_PARAMETER - Illegal parameter
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APISetSWUpgradeParams(ULONG session_id,
                                             SW_UPGRADE_PARAMS *upgrade_params);

/******************************************************************************
 * Function: APIUpgradeDeviceSW
 ******************************************************************************/
/*!
 *
 * \brief      This API is to start upgrade device software
 *
 * \param[in]  ULONG session_id - SW upgrade session id
 *
 * \return     SW_UPGRADE_STATUS_OK - On Success
 *             SW_UPGRADE_STATUS_NOT_OK - On Failure
 *             SW_UPGRADE_STATUS_INVALID_PARAMETER - Illegal parameter
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APIUpgradeDeviceSW(ULONG session_id);

/******************************************************************************
 * Function: APICancelDeviceSWUpgrade
 ******************************************************************************/
/*!
 *
 * \brief      This API is to cancel the device software upgrade
 *
 * \param[in]  ULONG session_id - SW upgrade session id
 *
 * \return     SW_UPGRADE_STATUS_OK - On Success
 *             SW_UPGRADE_STATUS_NOT_OK - On Failure
 *             SW_UPGRADE_STATUS_INVALID_PARAMETER - Illegal parameter
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APICancelDeviceSWUpgrade(ULONG session_id);

/******************************************************************************
 * Function: APIGetDeviceSWUpgradeStatus
 ******************************************************************************/
/*!
 *
 * \brief      This API is to get the device SW updrade status
 *
 * \param[in]  ULONG session_id - SW upgrade session id
 * \param[out] SW_UPGRADE_STATUS *upgrade_status -  SW upgrade status
 *
 * \return     SW_UPGRADE_STATUS_OK - On Success
 *             SW_UPGRADE_STATUS_NOT_OK - On Failure
 *             SW_UPGRADE_STATUS_INVALID_PARAMETER - Illegal parameter
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APIGetDeviceSWUpgradeStatus(ULONG session_id,
                                                   SW_UPGRADE_STATUS_INFO *info);

#endif /* APIDEVSWUPGRADE_H */
