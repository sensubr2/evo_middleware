/*******************************************************************************
*  Copyright (c) NDS Limited 2009-2011
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MHC SDLM Client
*  Task/Module Name     : Application Programming Interface (API)
*  File Name            : apisdlm.h
*  Author               : Shiv
*  Originated           : 21/08/2016
*
*  Description          : API header file for MHC SDLM Client component. It exposes
*                         the data structures and API functions of MHC SDLM Client
*
*******************************************************************************/
#ifndef __INC_API_SDLM__
#define __INC_API_SDLM__

/*! @file apisdlm.h
 *  @brief  API header file for SDLM component.
 *
 *  It provides all the exposed data structures and interfaces from SDLM.
 */
#include <stdint.h>
#include "type.h"
#ifdef __cplusplus
extern "C" {
#endif

/*!
 *  @brief  This enumerates the various states of PAIT MODULE
 */
typedef enum SDLM_PAIT_MODULE_STATUS_TAG
{

    SDLM_NO_MODULE_EVENTS_RECIEVED         = 0 ,
                       /*!< 0. Default value of the Module event */
    SDLM_PAIT_MODULE_AQUIRED               = 1,
                       /*!< 1. PAIT Module Aquired */
    SDLM_PAIT_MODULE_TIMEDOUT              = 2,
                       /*!< 2. PAIT module timed out */
    SDLM_PAIT_MODULE_NOT_AQUIRED           = 3,
                       /*!< 3. PAIT module not aquired */
    SDLM_PAIT_AQ_PARSING_SUCCEESS          = 4,
                       /*!< 4. PAIT Parsing success */
    SDLM_PAIT_AQ_PARSING_FAILED            = 5,
                       /*!< 5. PAIT parsing failed */
    SDLM_PAIT_INVALID_CLIENT_HANDLE        = 6,
                       /*!< 6. Invalid client handle */
    SDLM_AC_AQUIRED                        = 7,
                       /*!< 7. Application Container Aquired */
    SDLM_AC_TIMEDOUT                       = 8,
                       /*!< 8. Application Container Timedout */
    SDLM_AC_WAITING                        = 9,
                       /*!< 9. Application Container Waiting */
    SDLM_SESSION_SUSPENDED                 = 10,
                       /*!< 10. PAIT Failed to Aquire due to signal loss
                               failed media connection */
    SDLM_SESSION_RESUMED                   = 11 ,
                       /*!< 11. PAIT Failed to Aquire due to Session is in
                                Resuming or Suspended state    */
    SDLM_SESSION_CLOSED                    = 12,
                      /*!< 12. PAIT Failed to Aquire due to Session Closed */
    SDLM_UNKNOWN_ERROR                     = 13
                      /*!< 13. PAIT Failed to Aquire due to Unknown Error */

} SDLM_PAIT_MODULE_STATUS;

/*============================================================================*/
/*  General Definitions and Macros                                            */
/*============================================================================*/
/*!
 *  \brief  Maximum length of the application name including NULL. The
 *          application name is given by the client during register call.
 */
#define SDLM_API_MAX_APPLICATION_NAME_LENGTH   (32U)

/*!  \brief  Maximum length of the Platform Version including NULL. This platform
*   version is given by core Api and is used to validate it with the carouseled
*   applications platform version.
*/
#define SDLM_PLATFORM_VERSION_STRING (128U)

/* SDLM Source type*/
#define SDLM_MSG_SOURCE_TYPE_FLASH                          "FLASH"

#define ENG_MAX_PACKAGEINFO_NAME_LENGTH                (64)
#define ENG_MAX_PACKAGEINFO_VERSION_LENGTH             (64)
#define MAX_SDLM_PACKAGE_INFO       5

/*!
 *  @brief  Return status of the SDLM requests.to the Middleware
 */
typedef enum SDLM_API_STATUS
{
    SDLM_API_STATUS_OK = 0,                                  /*!< Requested operation was successful. Request accepted*/
    SDLM_API_STATUS_NOT_OK = 1,                              /*!< There was an unknown error occurred while executing the request. */
    SDLM_API_STATUS_INFO_NOT_FOUND = 2,                      /*!< Requested info not found. */
    SDLM_API_STATUS_INVALID_PARAMETER = 3,                   /*!< One of the parameter is not valid for the request. */
    SDLM_API_STATUS_PACKAGE_NOT_FOUND = 4,                   /*!< Requested Package is not found in mhc Application Container. */
    SDLM_API_STATUS_FEATURE_NOT_SUPPORTED = 5,               /*!< Middleware specifies feature not supported. */
    SDLM_API_STATUS_LISTENER_IS_NOT_REGISTERED = 6,          /*!< Listener is not registered,  */
    SDLM_API_STATUS_EXCEEDING_MAX_NUMBER_OF_CLIENTS = 7,     /*!< Maximum clients Registered already. */
    SDLM_API_STATUS_UNINTIALIZED = 8,                        /*!< SDLM is not initialized. */
    SDLM_API_STATUS_ALREADY_INTIALIZED = 9,                  /*!< SDLM is already initialized. */
    SDLM_API_STATUS_INVALID_STATE = 10,                       /*!< Invalid SDLM state */

    SDLM_API_STATUS_END = 0xFF                               /*!< Is used for upper limit check. */
} SDLM_API_STATUS;


/*!
 *  @brief  This enumerates the various states of the SDLM state machine
 *          which would be notified to the Middleware
 */
typedef enum SDLM_API_STATE_TAG
{
    SDLM_API_STATE_UNDEF,
                        /*!< 0. It's only to validate the user input. */
    SDLM_API_STATE_IDLE,
                        /*!< 1. Used while initialising the state. */
    SDLM_API_STATE_RUNNING,
                        /*!< 2. SDLM is initialed and ready for file acquisition. */
    SDLM_API_STATE_STOPPED,
                        /*!< 3. SDLM is stopped because of client's request */
    SDLM_API_STATE_SUSPENDED,
                        /*!< 4. SDLM is suspend due to Xconnection change/ Signal loss */
    SDLM_API_STATE_LASTVALUE  /*!< It's only to validate the user input. */
} SDLM_API_STATE;

/*!
 *  @brief  This enumerates the various states of the Package Download
 *          which would be notified in SDLM_API_GetDownloadStatus,
 *          The same enum declared in SDLM_Service.h, if modify here then it should be reflect
 *          SDLM_Service.h.
 */
typedef enum SDLM_API_DOWNLOAD_TAG
{
    SDLM_API_DOWNLOAD_SUCCESS,
                        /*!< 0. Download successful */
    SDLM_API_DOWNLOAD_IN_PROGRESS,
                        /*!< 1. Download in progress */
    SDLM_API_DOWNLOAD_TIMEOUT,
                        /*!< 2. Download timed out. */
    SDLM_API_DOWNLOAD_FAILED,
                        /*!< 3. Download failed */
    SDLM_API_DOWNLOAD_NOT_STARTED,
                        /*!< 4. Download not requested */
    SDLM_API_DOWNLOAD_STOPPED,
                        /*!< 5. Stopped download  */
    SDLM_API_DOWNLOAD_UNKNOWN,
                        /*!< 6. Download state Unknown */
    SDLM_API_DOWNLOAD_LASTVALUE  /*!< It's only to validate the user input. */
} SDLM_API_DOWNLOAD_STATUS;


/*!
 *  @brief  This enumerates the various states of the Package Signature Verification
 *          which would be notified in MHC_SDLM_CLIENT_NotifyPackageSignatureVerificationStatus,
 *          The same enum declared in SDLM_Service.h, if modify here then it should be reflect
 *          SDLM_Service.h.
 */
typedef enum SDLM_API_SIGNATURE_VERIFY_TAG
{
    SDLM_API_SIGNATURE_VERIFY_UNKOWN = -1,
    SDLM_API_SIGNATURE_VERIFY_SUCCESS,
                        /*!< 0. Package Signature validation successful */
    SDLM_API_SIGNATURE_VERIFY_IN_PROGRESS,
                        /*!< Package Signature validation in progress */
    SDLM_API_SIGNATURE_VERIFY_FAILED,
                        /*!< Package Signature validation failed */
    SDLM_API_PARSE_CRX_FAILED,
                        /*!< CRX Package parsing failed */
    SDLM_API_SIGNATURE_VERIFY_LASTVALUE  /*!< It's only to validate the user input. */
} SDLM_API_SIGNATURE_VERIFY_STATUS;

/*!
 *  @brief  This enumerates the various states of the OTA Updated to swdownload micro-service status
 *          The same enum declared in SDLM_Service.h, if modify here then it should be reflect
 *          SDLM_Service.h.
 */
typedef enum SDLM_API_OTA_UPDATED_STATUS_TAG
{
    SDLM_API_OTA_UPDATED_STATUS_UNKNOWN = 0,
    SDLM_API_OTA_UPDATED_STATUS_SUCCESS,
                        /*!< 1. OTA Updated successful */
    SDLM_API_OTA_UPDATED_STATUS_PROGRESS,
                        /*!< OTA Update in progress */
    SDLM_API_OTA_UPDATED_STATUS_FAILED,
                        /*!< OTA Updated failed */
    SDLM_API_OTA_UPDATED_STATUS_LASTVALUE  /*!< It's only to validate the user input. */
} SDLM_API_OTA_UPDATED_STATUS;

/*!
 *  @brief  This enumerates the various states of the SAC status from NWM
 *          The same enum declared in SDLM_ServiceEnumurations.h, if modify here then it should be reflect
 *          SDLM_ServiceEnumurations.h.
 */
typedef enum sdlm_sac_status
{
    SDLM_VGDRM_SAC_STATUS_UNKNOWN,
    SDLM_VGDRM_SAC_STATUS_OK,                                /*STB is registered successfully with Head-end*/
    SDLM_VGDRM_SAC_STATUS_FAILURE                             /*SAC failure*/
}SDLM_VGDRM_SAC_STATUS;


/*! \brief Parameters for app installation status*/
typedef enum sdlm_app_installation_status
{
    SDLM_APP_INSTALLATION_STATUS_UNKNOWN,
    SDLM_APP_INSTALLATION_STATUS_OK,
    SDLM_APP_INSTALLATION_STATUS_FAILURE
} SDLM_APP_INSTALLATION_STATUS;


/******************************************************************************
###############################################################################
#                                  SDLM Typedefs.                              #
###############################################################################
******************************************************************************/

/*!
 *  \brief  Unique handle to the client . This will be returned to the client on success
 */
typedef uint32_t SDLM_API_HANDLE;


/*!
 *  @brief  Function pointer to the Middleware This callback is registered
 *          with SDLM when Initiating the SDLM. This callback would be
 *          called by SDLM on change in the SDLM state machine
 *  Parameter description:
 *          changed_sdlm_state - The state the SDLM has changed to
 */
typedef void (* SDLM_API_STATE_CHANGE_CALLBACK) (
                                            SDLM_API_STATE sdlm_api_state);


/******************************************************************************
###############################################################################
#                                 Data Structures.                            #
###############################################################################
******************************************************************************/
/*! \ingroup apimhc_structs
  * @{
  */

/*!
 *  \brief  The structure to hold the client information. This information will
 *          be provided by the client during CreateClient() call
 */
typedef struct SDLM_API_CLIENT_INFO
{
    /* Applicant name for which client is created. */
    char app_name[SDLM_API_MAX_APPLICATION_NAME_LENGTH];

} SDLM_API_CLIENT_INFO;

/*!
 *  \brief  The structure to hold the Platform Version
 *          This information will be provided by the Core API on querying
 *          by mhc_sdlm_client
 */
typedef struct SDLM_API_PLATFORM_VERSION_INFO
{
    /* firmware version of middlerware's core API. */
    char version[SDLM_PLATFORM_VERSION_STRING];

} SDLM_API_PLATFORM_VERSION_INFO;

typedef struct _SDLM_PACKAGE_INFO
{
    UBYTE package_name[ENG_MAX_PACKAGEINFO_NAME_LENGTH];           /* Package Info Name */
    UBYTE package_version[ENG_MAX_PACKAGEINFO_VERSION_LENGTH];     /* Package Info Version */
    BOOLEAN is_valid;
} SDLM_PACKAGE_INFO;

typedef struct _SDLM_PACKAGES
{
    SDLM_PACKAGE_INFO sdlm_package_info[MAX_SDLM_PACKAGE_INFO];
    int apps_count;
} SDLM_PACKAGES;

/*****************************************************************************
 *  Function Name : SDLM_API_TaskInit
 ****************************************************************************/
 /*!
 *  @brief          This is an initilization function for MHC SDLM client task init
 *
 *  @param[void]
 *
 *  @return         Returns the status of the request as SDLM_API_STATUS.
 *                  Possible values are
 *                  SDLM_API_STATUS_OK - Request executed successfully.
 *                  SDLm_API_STATUS_NOT_OK - Unknown error occurred.
 *                  SDLM_API_STATUS_INVALID_STATE - If the Run level is not active
 *
 *
 *  @post           SDLM task initlization.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_TaskInit(void);

/******************************************************************************
 *  Function Name : SDLM_API_TaskTerm
 *****************************************************************************/
 /*!
 *  @brief          This interface will terminate the SDLM task & interfaces.
 *
 *  @return         Returns the status of the request as SDLM_API_STATUS.
 *                  Possible values are
 *                  SDLM_API_STATUS_OK - Request executed successfully.
 *                  SDLM_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre            SDLM was initialized and ready.
 *
 *  @post           SDLM Task will be terminated.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_TaskTerm(void);

/******************************************************************************
 *  Function Name : SDLM_API_Set_StateChangeCb
 *****************************************************************************/
 /*!
 *  @brief          This interface will set the MHC SDLM Client state change callback FP.
 *
 *  @return         void
 *
 *  @pre            SDLM was initialized and ready.
 *
 *  @post           SDLM Task will be update with respective callback.
 *
 *****************************************************************************/
void SDLM_API_Set_StateChangeCb(SDLM_API_STATE_CHANGE_CALLBACK func_ptr);

/*****************************************************************************
 *  Function Name : SDLM_API_RegisterClient
 ****************************************************************************/
 /*!
 *  @brief          This function registers clients for  MHC SDLM client.
 *
 *  \param[in]      client_info - Structure with all the required data to
 *                      MHC_SDLM_CLIENT.
 *  \param[out]     client_handle - Returns a valid client handle to the
 *                      caller. *
 *  @return         Returns the status of the request as SDLM_API_STATUS.
 *                  Possible values are
 *                  SDLM_API_STATUS_OK - Request executed successfully.
 *                  SDLm_API_STATUS_NOT_OK - Unknown error occurred.
 *                  SDLM_API_STATUS_INVALID_STATE - If the Run level is not active
 *
 *
 *  @post           SDLM task initlization.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_RegisterClient (SDLM_API_CLIENT_INFO *client_info,
                SDLM_API_HANDLE *client_handle );

/*****************************************************************************
 *  Function Name : SDLM_API_deleteDownload
 ****************************************************************************/
 /*!
 *  @brief          This function registers clients for  MHC SDLM client.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      path - Path of downloaded package to be cleanup
 *  \param[in]      subLevlelsOnly - if this value true removes files/dir's from
 *                  provided path else removes the file/dir.
 *  @return         void
 *
 *
 *  @post           SDLM task will clean downloaded packages.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_deleteDownload (SDLM_API_HANDLE client_handle,
        uint8_t *path, BOOLEAN subLevelsOnly);

SDLM_API_STATUS SDLM_API_Update_App_Installation_Complete(int appInstallationStatus);

SDLM_API_STATUS SDLM_API_Get_Package_Info(int appIndex,SDLM_PACKAGE_INFO *sdlmAppInfo);

SDLM_API_STATUS SDLM_API_Get_Package_Count(int *count );

/*****************************************************************************
 *  Function Name : SDLM_API_VerifyPackageSignature
 ****************************************************************************/
 /*!
 *  @brief          This function parse the CRX.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      path - Path of CRX package
 *  @return         status
 *
 *
 *  @post           SDLM task will extract crx package and validate the app signing.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_VerifyPackageSignature (SDLM_API_HANDLE client_handle, uint8_t *package_id,
        uint8_t *path);


/*****************************************************************************
 *  Function Name : SDLM_API_SetOTA_InfoUpdate
 ****************************************************************************/
 /*!
 *  @brief          This function used to software download URL to MW in case of pure OTT software update.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      url - URL of software
 *  @return         status
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_SetOTA_InfoUpdate(SDLM_API_HANDLE client_handle,uint8_t* url);

SDLM_API_STATUS SDLM_API_Set_SDLM_Package_Info(SDLM_API_HANDLE client_handle, uint8_t* apps_info);

#ifdef SDLM_NOTIFY_OTA_UPDATE
/*****************************************************************************
 *  Function Name : SDLM_API_SetOTA_Updated_Status
 ****************************************************************************/
 /*!
 *  @brief          This function used to update the OTA Updated status.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      status - OTA Updated status
 *  @return         status
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_SetOTA_Updated_Status (SDLM_API_HANDLE client_handle, SDLM_API_OTA_UPDATED_STATUS updated_status);

/*****************************************************************************
 *  Function Name : SDLM_API_GetOTA_Updated_Status
 ****************************************************************************/
 /*!
 *  @brief          This function returns the OTA Updated status.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[out]     status - OTA Updated status
 *  @return         status
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_GetOTA_Updated_Status (SDLM_API_OTA_UPDATED_STATUS *updated_status);
#endif

/*****************************************************************************
 *  Function Name : SDLM_API_Update_Sac_Status
 ****************************************************************************/
 /*!
 *  @brief          This function tells VGDRM SAC status.
 *
 *  \param[in]     status - SAC status
 *                 swdl_bootstrap_delay - delay for s/w dl bootstrap
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_Update_Sac_Status (SDLM_VGDRM_SAC_STATUS sac_status, int swdl_bootstrap_delay);

/*****************************************************************************
 *  Function Name : SDLM_API_Notify_Sac_Status
 ****************************************************************************/
 /*!
 *  @brief          This function notify VGDRM SAC status.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_Notify_Sac_Status ();

/*****************************************************************************
 *  Function Name : SDLM_API_Update_Deployment_Mode
 ****************************************************************************/
 /*!
 *  @brief          This function notify Deployment Mode of STB to SDLM services
 *
 *  \param[in]     deployment_mode - MODE of Deployment
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_Update_Deployment_Mode (int deploymentMode);


/******************************************************************************
 *  Function Name : SDLM_API_UnRegisterClient
 *****************************************************************************/
 /*!
 *  \brief          This interface deletes the given client.
 *                    This is a synchronous call.
 *
 *  \param[in]      client_handle - Valid client handle.
 *
 *  \return         Returns the status of the request as SDLM_API_STATUS.
 *                     Possible values are
 *                      SDLM_API_STATUS_OK - Request executed successfully.
 *                      SDLM_API_STATUS_NOT_OK - Unknown error occurred.
 *                      SDLM_API_STATUS_SDLM_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      SDLM_API_STATUS_INVALID_PARAMETER - Invalid client handle.
 *
 *  \pre            1. SDLM is initialized.
 *                    2. Given client was created successfully.
 *
 *  \post           Client will be removed along with all the associated data.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_UnRegisterClient (SDLM_API_HANDLE client_handle );

/*****************************************************************************
 *  Function Name : SDLM_API_StartDownload
 ****************************************************************************/
 /*!
 *  @brief          This function requests downloading of a particular package.
 *
 *  \param[in]      client_handle - valid client handle
 *  \param[in]      package_id - package_id obtained in vsCVT Notification
 *  \param[in]      download_location    - path where above package to be downloaded.
 *  @return         Returns the status of the request as SDLM_API_STATUS.
 *                  Possible values are
 *                  SDLM_API_STATUS_OK - Request executed successfully.
 *                  SDLM_API_STATUS_PACKAGE_NOT_FOUND - Requested Package not found
 *                  SDLm_API_STATUS_NOT_OK - Unknown error occurred.
 *                  SDLM_API_STATUS_INVALID_STATE - If the Run level is not active
 *
 *
 *  @post           SDLM task initlization.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_StartDownload (SDLM_API_HANDLE client_handle,
            uint8_t *package_id, uint8_t *download_location );

/*****************************************************************************
 *  Function Name : SDLM_API_StopDownload
 ****************************************************************************/
 /*!
 *  @brief          This function requests downloading of a particular package.
 *
 *  \param[in]      client_handle - valid client handle
 *  \param[in]      package_id - packageId obtained in vsCVT Notification
 *  @return         Returns the status of the request as SDLM_API_STATUS.
 *                  Possible values are
 *                  SDLM_API_STATUS_OK - Request executed successfully.
 *                  SDLM_API_STATUS_PACKAGE_NOT_FOUND - Requested Package not found
 *                  SDLm_API_STATUS_NOT_OK - Unknown error occurred.
 *                  SDLM_API_STATUS_INVALID_STATE - If the Run level is not active
 *
 *
 *  @post           SDLM task initlization.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_StopDownload (SDLM_API_HANDLE client_handle,
            uint8_t *package_id);


/*****************************************************************************
 *  Function Name : SDLM_API_GetDownloadStatus
 ****************************************************************************/
 /*!
 *  @brief          This function requests downloading of a particular package.
 *
 *  \param[in]      client_handle - valid client handle
 *  \param[in]      packageId - packageId obtained in vsCVT Notification
 *  \param[out]    download_status    - status of the download request.
 *  @return         Returns the status of the request as SDLM_API_STATUS.
 *                  Possible values are
 *                  SDLM_API_STATUS_OK - Request executed successfully.
*                   SDLM_API_STATUS_PACKAGE_NOT_FOUND - Requested Package not found
 *                  SDLm_API_STATUS_NOT_OK - Unknown error occurred.
 *                  SDLM_API_STATUS_INVALID_STATE - If the Run level is not active
 *
 *
 *  @post           SDLM task initlization.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_GetDownloadStatus (SDLM_API_HANDLE client_handle,
            uint8_t *package_id, SDLM_API_DOWNLOAD_STATUS *download_status);


/*****************************************************************************
 *  Function Name : SDLM_API_GetPlatformVersion
 ****************************************************************************/
 /*!
 *  @brief          This function requests for Platform version.
 *
 *  \param[in]      client_handle - valid client handle
 *  \param[out]     version    - STB Platform version.
 *  @return         Returns the version of the STB Platform.
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_GetPlatformVersion (SDLM_API_HANDLE client_handle,
 SDLM_API_PLATFORM_VERSION_INFO *version);

/*****************************************************************************
 *  Function Name : SDLM_API_GetDownloadPercent
 ****************************************************************************/
 /*!
 *  @brief          This function requests for download percent.
 *
 *  \param[in]      client_handle - valid client handle
 *  \param[out]     download_percent    - total downloaded percent .
 *  @return         SDLM_API_STATUS_PACKAGE_NOT_FOUND Requested Package not found
 *                  SDLM_API_STATUS_OK - For download IN_PROGRESS or download SUCCESS states
 *                  SDLM_API_STATUS_NOT_OK - either MHC module has returned NOT OK or
 *                                       package download is timed out/failed/stopped
 *
 *****************************************************************************/

SDLM_API_STATUS SDLM_API_GetDownloadPercent (SDLM_API_HANDLE client_handle,
             uint8_t *package_id, uint16_t * download_percent);

/*****************************************************************************
 *  Function Name : SDLM_API_setHDDPowerState
 ****************************************************************************/
 /*!
 *  @brief          This function request for  HDD usage.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      powerState - if this value true notify deviceman that disk is needed
                                 else notify deviceman disk not required
 *  @return         void
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_setHDDPowerState (SDLM_API_HANDLE client_handle,BOOLEAN power_state);

/*****************************************************************************
 *  Function Name : SDLM_API_acknowledgeDiskSuspend
 ****************************************************************************/
 /*!
 *  @brief          This function acknowledge Disk man for  HDD Format.
 *
 *  \param[in]      status - if this value true notify deviceman that disk
                                                can be formated now
 *  @return         void
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_acknowledgeDiskSuspend (BOOLEAN power_state);

/******************************************************************************
 *  Function Name : SDLM_API_GetPAITStatus
 *****************************************************************************/
 /*!
 *  \brief          This interface gets the PAIT module error status scenarios
 *
 *  \param[in]      client_handle - Valid client handle.
 *                  pait_status -- status of the PAIT module
 *
 *  \return         Returns the status of SDLM_API_STATUS.
 *
 *  \pre            1. SDLM is initialized.
 *                  2. Given client was created successfully.
 *  @retur         SDLM_API_STATUS_OK - if it has all valid parameters
 *                 SDLM_API_STATUS_NOT_OK - if the client handle is invalid or
 *                                          if the pait_status is Null
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_API_GetPAITStatus (SDLM_API_HANDLE client_handle , SDLM_PAIT_MODULE_STATUS *pait_status );

#ifdef __cplusplus
}
#endif

#endif /* __INC_API_SDLM__ */


