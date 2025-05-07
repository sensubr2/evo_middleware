/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Phase 1 API
*  Task/Module Name    :  Download
*  File Name           :  apidld.h
*  Author              :  Martin Finn
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ertlm  $$Date:   Sep 25 2003 15:02:00  $
*
******************************************************************************/

#ifndef _APIDLD_H
#define _APIDLD_H

/*! \file apidld.h
 *  \brief DLD API datatypes and function prototypes.
 *
 */

/*! \ingroup apidld_defines
 * @{
 */
#define DLD_ANY_AVAILABLE_VERSION (0xFFFF)      /*!<  Download any available version */
#define THIRD_PARTY_SOFTWARE_NOT_UPGRADED (0xDEADBEEF) /*!<  Return status if third party software is not upgraded */

#define MOCA_PASSWORD_LENGTH_MIN            (12U)
#define MOCA_PASSWORD_LENGTH_MAX            (17U)

#define FDCA_WIFI_ENCRYPTION_KEY_MAX_LEN          (64)
#define FDCA_WIFI_AP_NAME_MAX_LEN                 (33)
#define FDCA_WIFI_AP_MAC_ADDR_MAX_LEN             (6)

#define DOWNLOAD_EMM_INFO_PERSISTENT_BASE_PATH          "/mnt/flash"
#define DOWNLOAD_EMM_INFO_PERSISTENT_FOLDER             "swDownload"
#define DOWNLOAD_EMM_INFO_PERSISTENT_FILE               "/mnt/flash/swDownload/dlemm.bin"
#define DOWNLOAD_EMM_INFO_PERSISTENT_PATH_LENGTH_MAX    64
#define DOWNLOAD_EMM_INFO_SNOOZE_STATUS_EXPIRED         "expired"

#define INVALID_DOWNLOAD_TYPE                           (0xFFFF)
/*! @}  */


/**************
 *  typedefs  *
 **************/
/*! \ingroup apidld_types
 * @{
 */

/*! \brief  SW DWLD type */
typedef enum
{
   SW_DWLD_PRIMARY = 0x00,
   SW_DWLD_SECONDARY = 0x01,
   SW_DWLD_BL2CFG = 0x02,
   SW_DWLD_BL3 = 0x03,
   SW_DWLD_PRIMARY_ON_STANDBY = 0x04  //This need to be deleted
}SW_DWLD_TYPE;

/*! \brief  SW_DWLD_MODE */
typedef enum
{
   SW_DWLD_FORCED = 0x00,
   SW_DWLD_NORMAL = 0x01
}SW_DWLD_MODE;
/*! @}  */

typedef enum fdca_data_identifier_type
{
    FDCA_DELIVERY_DESC = 0
}FDCA_DATA_IDENTIFIER_TYPE;

/*! \brief  Immediate download payload */
typedef struct pl_dld_immediate_download
{
   USHORT download_type; /*!< Store download type - PRIMARY/SECONDARY */
   USHORT version;       /*!< Store version */
   ULONG reserved;       /*!< Reserved for future use */
} PL_DLD_IMMEDIATE_DOWNLOAD;

/*! \brief  download payload */
typedef struct pl_dld_confirm_download
{
    SW_DWLD_TYPE download_type; /*!< Store download type - PRIMARY/SECONDARY */
    USHORT current_version;     /*!< Current version */
    USHORT new_version;         /*!< New version */
    SW_DWLD_MODE download_mode; /*!< Forced/Normal Download */
    ULONG reserved;             /*!< Reserved for future use */
} PL_DLD_CONFIRM_DOWNLOAD;

/*! \brief  Third Party Software Info */
typedef struct tagThirdPartySwInfo {
    ULONG software_version;         /*!< Version of the third party software in BCD */
    ULONG software_release_date;    /*!< Release date of the third party software
                                         in BCD as YYYYMMDD format*/
    ULONG reserved;                 /*!< Reserved for future use */
} THIRD_PARTY_SW_INFO;

/*! \brief  SW_DWLD_ACTION */
typedef enum
{
   SW_DWLD_CLEAR_ALL_CACHED_INFO= 0x00,   /* Clear all the Download EMM structure */
   SW_DWLD_CLEAR_PRIMARY_CACHED_INFO,     /* Clear the Main Download EMM structure */
   SW_DWLD_CLEAR_SECONDARY_CACHED_INFO,   /* Clear the BL2 Download EMM structure */
   SW_DWLD_CLEAR_BL2CFG_CACHED_INFO       /* Clear the BL2 CFG Download EMM structure */
 }SW_DWLD_ACTION;

/*! \brief WiFi parameters */
typedef struct _WIFI_PARAMS
{
    UBYTE ssid_name[FDCA_WIFI_AP_NAME_MAX_LEN];
    UBYTE ssid_key[FDCA_WIFI_ENCRYPTION_KEY_MAX_LEN];
    UBYTE mac[FDCA_WIFI_AP_MAC_ADDR_MAX_LEN];
    UBYTE connection_type;
    UBYTE encryption_type;
}WIFI_PARAMS;

/*! \brief Download snooze handler */
typedef STATUS (*DownloadSnoozeStatusHandler)(UBYTE *byte_array);

/*! @}  */

/************************
 *  Function Prototype  *
 ***********************/
/*! \ingroup apidld_functions
 * @{
 */

/******************************************************************************
 * Function: APIDownloadAcceptanceRequired
 ******************************************************************************/
 /*!
 *
 * \brief      .        Check whether user's acceptance is required for a download
 *
 * \param[out] .        acceptance is a BOOLEAN indicating user acceptance necessary
 *                                 acceptance == TRUE if user's acceptance is required
 *                                 == FALSE otherwise
 *
 * \return     .        OK      Always
 *
 * \pre        .        start_dld_info store has been initialised
 *
 ******************************************************************************/
STATUS APIDownloadAcceptanceRequired(BOOLEAN *acceptance);

/******************************************************************************
 * Function: APIDownloadAcceptanceGranted
 ******************************************************************************/
 /*!
 *
 * \brief      .        Inform the core that permission has been granted
 *                      for the download by posting a message.cs
 *
 * \return     .        OK  if diagnostics were available
 *                          DLD_DIAGNOSTICS_UNAVAILABLE otherwise
 *
 * \pre        .        Diagnostics have been initialised
 *
 * \post       .        Snapshot of current download diagnostics returned
 *
 ******************************************************************************/
STATUS APIDownloadAcceptanceGranted(void);

/******************************************************************************
 * Function: APIGetDownloadMode
 ******************************************************************************/
 /*!
 *
 * \brief      .        Determine what download mode is being used below API
 *
 * \param[out] .        BOOLEAN *foreground
 *
 * \return     .        OK      Always
 *
 ******************************************************************************/
STATUS APIGetDownloadMode(BOOLEAN *foreground);

/******************************************************************************
 * Function: APISetDownloadDeliveryDesc
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set the FDCA delivery Foreground Download(FDLD)
 *                      delivery descriptor
 *
 * \param[in]  .        DELIVERY_DESC *delivery     Describes the delivery type
 *                      satellite, cable, terrestrial or analogue_cable
 *
 * \return     .        OK      Always
 *
 ******************************************************************************/
STATUS APISetDownloadDeliveryDesc(DELIVERY_DESC *delivery);

/******************************************************************************
 * Function: APIGetDownloadDeliveryDesc
 ******************************************************************************/
 /*!
 *
 * \brief               Get the FDCA delivery FDLD delivery descriptor. Usage
 *                      of this should be deprecated and APIGetFDCAInfo should
 *                      be used instead
 *
 * \param[out]          DELIVERY_DESC *delivery     Describes the delivery type
 *                      satellite, cable, terrestrial or analogue_cable
 *
 * \return              OK      Always
 *
 ******************************************************************************/
STATUS APIGetDownloadDeliveryDesc(DELIVERY_DESC *delivery);

/******************************************************************************
 * Function: APIGetFDCAInfo
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get the FDCA info
 *
 * \param[out] .        DLD_FDCA_INFO *fdca_info     fdca info requested
 *
 * \return     .        OK      Always
 *
 ******************************************************************************/
STATUS APIGetFDCAInfo( FDCA_DATA_IDENTIFIER_TYPE type, SRC_TYPE_FOR_FDCA_INFO src_type, DLD_FDCA_INFO *fdca_info);


/******************************************************************************
 * Function: APIConfirmPlaybackStopped
 ******************************************************************************/
 /*!
 *
 * \brief      .        Called by the Application into the Core to confirm that the
 *                      playback has stopped and all housekeeping associated with
 *                      stopping playback is complete.
 *
 ******************************************************************************/
void APIConfirmPlaybackStopped(void);

/******************************************************************************
 * Function: App_StopPlayback
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api is called to stop playback
 *
 * \return     .        OK      on success
 *                      ERROR       on failure
 *
 ******************************************************************************/
STATUS App_StopPlayback(void);

/******************************************************************************
 * Function: App_StopAllPvrOperations
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api is called to stop all Pvr Operations.
 *
 * \return     .        OK      on success
 *                      ERROR       on failure
 *
 ******************************************************************************/
STATUS App_StopAllPvrOperations(void);

/******************************************************************************
 * Function: App_InDownloadWindow
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api is called when
 *                      the application is in standby mode.
 *
 * \param[in]  .        available (OUT)     - Set to TRUE if there is no current
 *                                            background record taking place and
 *                                            nothing scheduled to be recorded
 *                                            for a period of time deemed sufficient
 *                                            by the application to complete a download.
 *                                            (Typically 30 minutes).
 *                                          - Set to FALSE if a download cannot start now.
 *
 * \return     .        OK      on success
 *                      ERROR       on failure
 *
 ******************************************************************************/
STATUS App_InDownloadWindow(BOOLEAN *available);

/******************************************************************************
 * Function: App_NextDownloadWindow
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api is called when
 *                      the application is in standby mode.
 *
 *
 * \param[out]  .       NDS_TIME *nds_time    The nearest time from now suitable
 *                                             for attempting a foreground download
 *                                             such that no background recordings
 *                                             will take place for the estimated
 *                                             duration of the download. The Core
 *                                             will call App_InDownloadWindow at
 *                                             this time to confirm the download
 *                                             window is still open.
 *
 * \return     .        OK      on success
 *                      ERROR       if there was a problem trying to determine the
 *                                  information.
 *
 ******************************************************************************/
STATUS App_NextDownloadWindow(NDS_TIME *nds_time);

/******************************************************************************
 * Function: APIInitiateManualDownload
 ******************************************************************************/
 /*!
 *
 * \brief      .        This API is called by the application to initiate
 *                      software download on selection by the user through the Menu.
 *
 * \param[in]  .        dwldtype        Download Type
 *
 * \param[in]  .        sw_dwld_version     version id number
 *
 * \return     .        OK      on success
 *                      ERROR       on failure
 *                      FEATURE_NOT_SUPPORTED        if the feature is not available
 *
 ******************************************************************************/
STATUS APIInitiateManualDownload( const SW_DWLD_TYPE  dwldtype, const USHORT sw_dwld_version );

/******************************************************************************
 * Function: APIIsThirdPartySWDldRequired
 ******************************************************************************/
 /*!
 *
 * \brief      .        This API is used to determine whether there is an upgrade
 *                 to the existing version of the third party software
 *
 * \param[in]  .        tps_id    Unique Identifier of Third Party Software
 *
 * \param[in]  .        current_version     Current version number
 *
 * \return     .        OK      on success
 *                      ERROR       on failure
 *
 ******************************************************************************/
STATUS APIIsThirdPartySWDldRequired (ULONG tps_id, ULONG current_version);

/******************************************************************************
 * Function: APIInitiateThirdPartySWDld
 ******************************************************************************/
 /*!
 *
 * \brief      .        This API is used to initiate the download of a newer
 *                      version of the third party software
 *
 * \param[in]  .        tps_id    Unique Identifier of Third Party Software
 *
 * \param[in]  .        device_id     Device Id that needs to be upgraded
 *
 * \return     .        OK      on success
 *                      ERROR   on failure
 *
 ******************************************************************************/
STATUS APIInitiateThirdPartySWDld(ULONG tps_id, ULONG device_id);

/******************************************************************************
 * Function: APIGetThirdPartySWInfo
 ******************************************************************************/
 /*!
 *
 * \brief      .        This API is used to get the details of the third party
 *                      software that was downloaded by a previous call to
 *                      APIInitiateThirdPartySWDld()
 *
 * \param[in]  .        tps_id    Unique Identifier of Third Party Software
 *
 * \param[out]  .       pswinfo     Pointer to the software info structure
 *
 * \return     .        OK      on success
 *                      ERROR       on failure
 *                      ILLEGAL_PARAMETER Illegal pointer passed as input
 *
 ******************************************************************************/
STATUS APIGetThirdPartySWInfo (ULONG tps_id, THIRD_PARTY_SW_INFO *pswinfo);

/******************************************************************************
 * Function: APIUpdateSoftwareDownloadInfo
 ******************************************************************************/
 /*!
 *
 * \brief      .           This function takes the appropriate action depending
 *                           on the action type specified by the Application.As of now this
 *                           API supports clearing of the EMM
 *                           Download Structure - Primary and/or Secondary
 *
 *
 * \param[in]  .         action    This action will define the functioning - type of emm download
 *                                         structure to be cleared
 *                             p_action_data  reserved for future use
 *
 *
 * \return     .        OK      on success
 *                         ILLEGAL_PARAMETER  Illegal parameter passed as input
 *
 ******************************************************************************/
STATUS APIUpdateSoftwareDownloadInfo (SW_DWLD_ACTION action, void * p_action_data);

/******************************************************************************
 * Function: APISetDeliveryType
 ******************************************************************************/
 /*!
 *
 * \brief      .      This API sets the type of delivery in FDCA to be used for downloading.
 *                    This API sets the default delivery parameters provided by the application
 *                    only if the delivery type passed is different from what is already present in FDCA.
 *
 *
 * \param[in]  .        DELIVERY_DESC *default_params
 *                      Describes the delivery type
 *                      satellite, cable, terrestrial,analogue_cable or IP
 * \param[in\out]       void *info - not used now reserved for future if some response code has to be returned.
 *
 * \return     .        OK      on success
 *                      ILLEGAL_PARAMETER  Illegal parameter passed as input
 *                      NOT_OK - Failure
 *
 ******************************************************************************/
STATUS APISetDeliveryType(DELIVERY_DESC *default_params,void *info);

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
/******************************************************************************
 * Function: APISetHybridFdcaCombination
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set the Hybrid FDCA combination based on the
 *                      intstallation mode
 *
 * \param[in]  .        USHORT installation_mode     Installation mode
 *                      of the STB SAT_OTT_MODE, IPMC_OTT_MODE, IP_MODE etc
 *
 * \return     .        OK      on success
                        ERROR - Failure
 *
 ******************************************************************************/
STATUS APISetHybridFdcaCombination(USHORT installation_mode);
#endif/*FEATURE_UNIFIED_PROFILE_SUPPORT*/

/***************************************************************************
Function Name   : APISetDownloadWiFiParameters
Description     : Function to update WiFi params in FDCA
Pre             :
Post            :
Parameters:     : payload (IN) - WIFI_PARAMS
Global Effects  : changes the WiFi params in FDCA
Returns         : STATUS: OK If success
                                      NOT_OK if failed
                                      ILLEGAL_FEATURE when ENABLE_BSLCOMM_DEVICE_SUPPORT not defined
                                      ILLEGAL_PARAMETER for Illegal pointer passed as input
***************************************************************************/
STATUS APISetDownloadWiFiParameters(WIFI_PARAMS *wifi_params);

/***************************************************************************
Function Name   : APISetMoCAParameters
Description     : Function to update MOCA params
Pre             :
Post            :
Parameters:     : payload (IN) - MOCA_PARAMS
Global Effects  : updates with changed MoCA params
Returns         : STATUS: OK If success
                                      NOT_OK if failed
                                      ILLEGAL_FEATURE when ENABLE_MOCA_SUPPORT not defined
                                      ILLEGAL_PARAMETER for Illegal pointer passed as input
***************************************************************************/

STATUS APISetMoCAParameters(MOCA_PARAMS *moca_params);

/***************************************************************************
Function Name   : APIGetMoCAParameters
Description     : Function to Read MOCA params
Pre             :
Post            :
Parameters:     : payload (OUT) - MOCA_PARAMS
Returns         : STATUS: OK If success
                                      NOT_OK if failed
                                      ILLEGAL_FEATURE when ENABLE_MOCA_SUPPORT not defined
                                      ILLEGAL_PARAMETER for Illegal pointer passed as input
***************************************************************************/
STATUS APIGetMoCAParameters(MOCA_PARAMS *moca_params);

/***************************************************************************
Function Name   : APIDisableIpcDldOnHddFormat
Description     : Function to disable IP Client Software Image download on HDD format
Parameters:     : void
Returns         : void
***************************************************************************/
void APIDisableIpcDldOnHddFormat(void);

/***************************************************************************
 Function Name  : APISetIPDownloadURL
 Description    : Set the FDCA delivery URL  FDLD delivery descriptor to update
                   url of the software download
 Pre            :
 Post           :
 Parameters:    :IP_UNICAST_DELIVERY
 Global Effects : None
 Returns:       : OK
 ***************************************************************************/
STATUS APISetIPDownloadURL(IP_UNICAST_DELIVERY *delivery);

/***************************************************************************
 Function Name  : APIGetSoftwareDownloadScheduleInfo
 Description    : Get the software download job schedule info from core ndldtask
 Pre            :
 Post           :
 Parameters:    :ULONG *time_to_start, BOOLEAN *is_available
 Global Effects : None
 Returns:       : OK
 ***************************************************************************/
STATUS APIGetSoftwareDownloadScheduleInfo(ULONG *time_to_start, BOOLEAN *is_available);

/***************************************************************************
 Function Name  : APIGetMRSDownloadAvailableStatus
 Description    : Check for MRS download info availability in RAM
 Pre            :
 Post           :
 Parameters:    : out is_available - true if emm info present
 Global Effects : None
 Returns:       : OK, ERROR
 ***************************************************************************/
STATUS APIGetMRSDownloadAvailableStatus(BOOLEAN *is_available);

/***************************************************************************
 Function Name  : APIDownloadEMMPerformOperation
 Description    : Software download EMM operation API to perform multiple operations
 Pre            :
 Post           :
 Parameters:    : input : emm_operation emm operation type, input/output : emm operation param
 Global Effects : None
 Returns       : OK, ERROR
 ***************************************************************************/
STATUS APIDownloadEMMPerformOperation(DOWNLOAD_EMM_OPERATION emm_operation, DOWNLOAD_EMM_OPERATION_PARAM *emm_param);

/*********************************************************
*  Function Name : APIInitiateDownloadFromPersistent
*  Description   : This API is called by the application to initiate
                   software download on selection Update now by the user through popup.
*
*  Parameters    : input : PERSISTENT_DOWNLOAD_EMM_INFO: emm info
*                output: none.
*
*  Returns       : OK, NOT_OK
*********************************************************/
STATUS APIInitiateDownloadFromPersistent(PERSISTENT_DOWNLOAD_EMM_INFO *emm_info );

/*********************************************************
*  Function Name : APIRegisterDownloadSnoozeStatusHandler
*  Description   : This API is called by Notification service to register
                   snooze timer expiry notification
*
*  Parameters    : input : DownloadSnoozeStatusHandler: handler
*                output: none.
*
*  Returns       : None
*********************************************************/
void APIRegisterDownloadSnoozeStatusHandler(DownloadSnoozeStatusHandler handler);

/*! @} */

#endif /* #ifndef _APIDLD_H */
