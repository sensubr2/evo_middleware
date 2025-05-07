/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :MHSI
*  Task/Module Name  :CC
*  File Name         :mhsi_cc_internal.h
*  Author            :Pooja S
*  Originated        :19/04/10
*
*  Description       :Internal Header file for MH.SI component. It exposes
*                     all the deta structures and functions internal to
*                     MHSI module.
*
******************************************************************************/
#ifndef __INC_MHSI_CC_INTERNAL__
#define __INC_MHSI_CC_INTERNAL__

/*! \file mhsi_internal.h
 *  \brief  Internal header file for MH SI component. It provides all the
 *          exposed data structures and interfaces from MHSI.
 */


/******************************************************************************
##############################################################
#                                 Defines of MHSI.           #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_internal_defines
 * @{
 */

/*!
 *  \brief  Different status for the file collection
 */
typedef uint32_t MHSI_CC_INT_FILE_STATUS;

#define MHSI_CC_INT_FILE_START                          (0x00000000U)

#define MHSI_CC_INT_FILE_NOT_ENABLED                    (0x00000001U)
                                        /* Used for initiliasation */

#define MHSI_CC_INT_FILE_ENABLED                        (0x00000002U)
                                        /* Set when file acquisition request is made to SDAL */

#define MHSI_CC_INT_FILE_SCHEDULED                      (0x00000004U)
                                        /* Set when file acquisition request is success */

#define MHSI_CC_INT_FILE_COLLECTED                      (0x00000008U)
                                        /* Set when file requested for acquistion is collected */

#define MHSI_CC_INT_FILE_CANCELLING                     (0x00000010U)
                                        /* Set when file cancel request is made to SDAL */

#define MHSI_CC_INT_FILE_CANCELLED                      (0x00000020U)
                                        /* Set when file requested for cancelling is cancelled */

#define MHSI_CC_INT_FILE_COLLECTION_FAILED              (0x00000040U)
                                        /* Set when file requested for acquisition fails */

#define MHSI_CC_INT_FILE_MONITORING                     (0x00000080U)
                                        /* Set when file is requested for monitoring */

#define MHSI_CC_INT_FILE_MONITORING_COLLECTED           (0x00000100U)
                                        /* Set when file requested for monitoring is collected */

#define MHSI_CC_INT_FILE_MONITORING_COLLECTION_FAILED   (0x00000200U)
                                        /* Set when file requested for monitoring fails */

#define MHSI_CC_INT_FILE_DELETED                        (0x00000400U)
                                        /* Set when file is deleted */

#define MHSI_CC_INT_FILE_COLLECTION_NOTIFIED            (0x00000800U)
                                        /* File is notified to the listener */

#define MHSI_CC_INT_FILE_RETRY_ENABLED                  (0x00001000U)
                                        /* File will be enabled for retrying */

#define MHSI_CC_INT_FILE_MONITORING_DISABLED            (0x00002000U)
                                        /* Set when file monitoring is disabled */

#define MHSI_CC_INT_FILE_COLLECTION_STATUS_END          (0xFFFFFFFFU)
/*!
 *  \brief  Max files opened
 */
#define MHSI_INT_STATUS_MAX_FILES_OPENED            (0x00000003U)

/*!
 *  \brief  File handle given is nto found
 */
#define MHSI_INT_STATUS_FILE_HANDLE_NOT_FOUND       (0x00000004U)

/*!
 *  \brief  File cancelling failed
 */
#define MHSI_INT_STATUS_FILE_CANCEL_FAILED          (0x00000005U)

/*!
 *  \brief  The source type is not supported Ex: DSMCC
 */
#define MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED   (0x00000006U)

/*!
 *  \brief  The memory typr is not supported Ex: HDD
 */
#define MHSI_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED   (0x00000007U)

/*!
 *  \brief  The Media connection given by SDAL is invalid
 */
#define MHSI_INT_STATUS_INVALID_MEDIA_CONNECTION    (0x00000008U)

/*!
 *  \brief  The source file name is not found in BFS
 */
#define MHSI_INT_STATUS_SOURCE_FILE_NOT_FOUND       (0x00000009U)

/*!
 *  \brief  Decompression failed
 */
#define MHSI_INT_STATUS_DECOMPRESSION_FAILED        (0x0000000AU)

/*!
 *  \brief  Could not store basic files. Etc: Bin XML and Service Look Up Table.
 */
#define MHSI_INT_STATUS_COULD_NOT_STORE_BASIC_FILES (0x0000000BU)

/*!
 *  \brief  The file type is not supported
 */
#define MHSI_CC_INT_FILE_TYPE_NOT_SUPPORTED         (0x0000000CU)

/*!
 *  \brief  Schedule Info is not available
 */
#define MHSI_INT_STATUS_SCHEDULE_INFO_UNAVAILABLE   (0x0000000DU)

/*!
 *  \brief  Content controller base value for the events
 */
#define MHSI_CC_EVENT_BASE                          (0x40000000U)

/*!
 *  \brief  Event for the MHSI Start Request
 */
#define MHSI_CC_EV_REQUEST_START                (MHSI_CC_EVENT_BASE + 0x00000001U)

/*!
 *  \brief  Event for the MHSI Stop Request
 */
#define MHSI_CC_EV_REQUEST_STOP                 (MHSI_CC_EVENT_BASE + 0x00000002U)

/*!
 *  \brief  Event for the new connection assignment
 */
#define MHSI_CC_EV_ASSIGN_CONNECTION            (MHSI_CC_EVENT_BASE + 0x00000003U)

/*!
 *  \brief  Event for the MHSI Suspend Request
 */
#define MHSI_CC_EV_SUSPEND_MHSI                 (MHSI_CC_EVENT_BASE + 0x00000004U)

/*!
 *  \brief  Event for the MHSI Resume Request
 */
#define MHSI_CC_EV_RESUME_MHSI                  (MHSI_CC_EVENT_BASE + 0x00000005U)

#define MHSI_RMD_EV_INITIALISE                                (MHSI_CC_EVENT_BASE + 0x00000006U)

#define MHSI_RMD_EV_SIGNAL_CHANGE                     (MHSI_CC_EVENT_BASE + 0x00000007U)

#define MHSI_RMD_EV_CONNECTION_CHANGE            (MHSI_CC_EVENT_BASE + 0x00000008U)

#define MHSI_RMD_EV_MHC_CLIENT_EVENTS              (MHSI_CC_EVENT_BASE + 0x00000009U)

#define MHSI_RMD_EV_MHC_SESSION_EVENTS           (MHSI_CC_EVENT_BASE + 0x0000000AU)

#define MHSI_RMD_EV_MHC_MODULE_EVENTS            (MHSI_CC_EVENT_BASE + 0x0000000BU)

#define MHSI_RMD_EV_CLIENT_ACKNOWLEDGEMENT   (MHSI_CC_EVENT_BASE + 0x0000000CU)

#define MHSI_RMD_EV_LANGUAGE_CHANGE                (MHSI_CC_EVENT_BASE + 0x0000000DU)

#define MHSI_CC_EV_DEFAULT_LANG_CHANGE            (MHSI_CC_EVENT_BASE + 0x0000000EU)

/*!
 *  \brief  Event notification from SDAL to CC for the MHSI state change
 */
#define MHSI_CC_EV_SDAL_STATE_STATUS            (MHSI_CC_EVENT_BASE + 0x000000020U)

/*!
 *  \brief  Event notification from SDAL to CC for the File collection status
 */
#define MHSI_CC_EV_FILE_COLLECTED               (MHSI_CC_EVENT_BASE + 0x00000021U)

#define MHSI_CC_EV_FILE_COLLECTION_FAILED       (MHSI_CC_EVENT_BASE + 0x00000022U)

#define MHSI_CC_EV_FILE_VERSION_CHANGED         (MHSI_CC_EVENT_BASE + 0x00000023U)

#define MHSI_CC_EV_FILE_COLLECTION_CANCELLED    (MHSI_CC_EVENT_BASE + 0x00000024U)

#define MHSI_CC_EV_QC_STOPPED                   (MHSI_CC_EVENT_BASE + 0x00000025U)

#define MHSI_CC_EV_FILE_LOADER_STATE_CHANGED    (MHSI_CC_EVENT_BASE + 0x00000026U)

#define MHSI_CC_EV_TERMINATE                    (MHSI_CC_EVENT_BASE + 0x00000027U)

/*!
 *  \brief  Event to notify handling in SDAL
 */
#define MHSI_CC_EV_SDAL_HANDLE_EVENT            (MHSI_CC_EVENT_BASE + 0x00000028U)

/*!
 *  \brief  Event notification from disk manager to CC for the disk state
 */
#define MHSI_CC_EV_PARTITION_STATE_SET          (MHSI_CC_EVENT_BASE + 0x00000030U)

/*!
 *  \brief  Event for language change request
 */
#define MHSI_CC_EV_SI_CHECK_PENDING_TASKS       (MHSI_CC_EVENT_BASE + 0x00000031U)

/*!
 * Source Based Events : MHC
 */
#define MHSI_CC_MHCH_EV_HANDLE_LISTENER         (MHSI_CC_EVENT_BASE + 0x00000100U)
#define MHSI_CC_MHCH_EV_APP_ACQUISITION_ALARM   (MHSI_CC_EVENT_BASE + 0x00000101U)


/*!
 * Time value used for Services.db, binXml and Group files
 */
#define MHSI_INVALID_TIME                       (0xFFFFFFFF)

/*! @brief Maximum number of listeners for service acquisition notification */
#define MHSI_CC_INT_MAXIMUM_NUMBER_OF_SERVICE_ACQUISITION_LISTENERS             (5U)

/*! @brief length of ISO Language code */
#define MHSI_MAX_ISO_LANG_CODE                                   (3U)

/******************************************************************************
##############################################################
#                Enumerations Section.                       #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_internal_enums
 * @{
 */

typedef uint32_t MHSI_CC_HANDLE;

/*!
 * Internal File collection status to be used by CC, SDAL
 */

typedef enum MHSI_CC_FILE_COLLECTION_STATUS_REASON_TAG
{
    MHSI_CC_FILE_COLLECTION_STATUS_REASON_START                      = (0x00000000),
                                 /*!< 0. Default Initial Value */
    MHSI_CC_FILE_COLLECTION_STATUS_REASON_OK                         = (0x00000001),
                                 /*!< 1. Module is collected succefully */
    MHSI_CC_FILE_COLLECTION_STATUS_REASON_TIME_OUT                   = (0x00000002),
                                 /*!< 1. Module time out happened */
    MHSI_CC_FILE_COLLECTION_STATUS_REASON_ACQUISITION_FAILURE        = (0x00000003),
                                 /*!< 1. Module Acquisition failed */
    MHSI_CC_FILE_COLLECTION_STATUS_REASON_INVALID_VERSION_NUMBER     = (0x00000004),
                                 /*!< 1. Invalid Version Number: Not Used Currently */
    MHSI_CC_FILE_COLLECTION_STATUS_REASON_END                        = (0xFFFFFFFF)
} MHSI_CC_FILE_COLLECTION_STATUS_REASON;

/*!
 * Internal Source status to be used by CC, SDAL and MHCH.
 * MHCH returns this status in callback to CC on events from MHC.
 */
typedef enum MHSI_CC_SOURCE_STATUS_REASON_TAG
{
    MHSI_CC_SOURCE_STATUS_REASON_START                                  = (0x00000000),

    MHSI_CC_SOURCE_STATUS_REASON_OK                                     = (0x00000001),
                                /*!< 0. Source state is Successfully changed */
    MHSI_CC_SOURCE_STATUS_REASON_CHECKING_IS_DATA_COLLECTION_POSSIBLE   = (0x00000002),
                                /*!< 1. Checking whether data collection possible or not */
    MHSI_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_POSSIBLE               = (0x00000003),
                                /*!< 2. On Aplication container Acuisition
                                 *      Reason will be set as Data collection
                                 *      possible */
    MHSI_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_NOT_POSSIBLE           = (0x00000004),
                                /*!< 3. data Collection Not Possible */

    MHSI_CC_SOURCE_STATUS_REASON_END                                    = (0xFFFFFFFF)
}MHSI_CC_SOURCE_STATUS_REASON;

/*!
 *  \brief  This enumerates the various internal states of the CC state machine
 */
typedef enum MHSI_CC_INT_STATE_TAG
{
    MHSI_CC_INT_STATE_START                 = (0x00000000),

    MHSI_CC_INT_STATE_IDLE                  = (0x00000001),
    MHSI_CC_INT_STATE_STARTING_SOURCE       = (0x00000002), /* Requesting source to start */
    MHSI_CC_INT_STATE_RUNNING               = (0x00000003), /* Source is active for file acquisition */
    MHSI_CC_INT_STATE_STOPPING_SOURCE       = (0x00000004), /* Stopping source */
    MHSI_CC_INT_STATE_STOPPING_QC_ACCESS    = (0x00000005), /* Requesting QC to access to stop the file access */
    MHSI_CC_INT_STATE_WAITING_FOR_QC_STOP   = (0x00000006), /* Waiting for QC to stop the access of the current list */
    MHSI_CC_INT_STATE_STOPPED               = (0x00000007), /* Source is stopped */
    MHSI_CC_INT_STATE_SUSPENDING_SOURCE     = (0x00000008), /* Requesting the Source to suspend */
    MHSI_CC_INT_STATE_SUSPENDED             = (0x00000009), /* Source is suspended */
    MHSI_CC_INT_STATE_RESUMING_SOURCE       = (0x0000000A), /* Requesting the Source to resume with the file acquisition */

    MHSI_CC_STATE_END                       = (0xFFFFFFFF)
}MHSI_CC_INT_STATE;

/*!
 *  \brief  This enumerates the various Source states of MHSI
 */
typedef enum MHSI_CC_SOURCE_STATE_TAG
{
    MHSI_CC_SOURCE_STATE_START     = (0x00000000),
                                /*!< 0. Default Value to Source State */
    MHSI_CC_SOURCE_STATE_IDLE      = (0x00000001),
                                /*!< 1. Source is moved to this state on Init*/
    MHSI_CC_SOURCE_STATE_RUNNING   = (0x00000002),
                                /*!< 2. Source is moved to this state on
                                 *      requesting MHC to create session even if
                                 *      Application Container is not acquired.
                                 *      This is just to inform the caller that
                                 *      MHSI is running, but MHSI will not
                                 *      request for files until the application
                                 *      container is acquired */
    MHSI_CC_SOURCE_STATE_STOPPED   = (0x00000003),
                                /*!< 3. Source is moved to this state when MHC stops */
    MHSI_CC_SOURCE_STATE_SUSPENDED = (0x00000004),
                                /*!< 4. Source is moved to this state when MHC suspends */

    MHSI_CC_SOURCE_STATE_END       = (0xFFFFFFFF)
}MHSI_CC_SOURCE_STATE;

/*! @} */

/******************************************************************************
##############################################################
#                                 Data Structures.           #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_internal_structs
  * @{
  */

 /*!
 *  \brief –  MHSI structure for config params and various states maintained
 *            by CC
 */

typedef struct MHSI_INT_INFO_PARAMS_TAG
{
    MHSI_API_RUN_LEVEL mhsi_run_level;             /*!
                                                    * Variable to store the n
                                                    * current ru level of MHSI
                                                    */
    MHSI_CC_INT_STATE mhsi_cc_int_state;
                                                    /* CC state */
    MHSI_API_STATE_CHANGE_CALLBACK mhsi_state_callback_to_middleware;
                                                    /*!
                                                     * Callback registered by MW
                                                     * for state change notification
                                                     */
    MHSI_CC_FILE_UPDATION_CALLBACK mhsi_cc_qc_file_update_callbk;
                                                    /*!
                                                     * Callback registered by QC
                                                     * for file status notification
                                                     */
    char si_preferred_language[MHSI_MAX_LANG_BYTES]; /*!
                                                      * language preference details
                                                      * for the MHSI collection
                                                      */
} MHSI_INT_INFO_PARAMS;

 /*!
 *  \brief –  Payload for MHSI_CC_SDAL_STATE_CHANGE_CALLBACK
 *            SDAL notifies about the state change to CC
 */
typedef struct MHSI_CC_STATE_CHANGE_PL_TAG
{
    MHSI_CC_SOURCE_STATE         source_state;
    MHSI_CC_SOURCE_STATUS_REASON state_chng_reason;
}MHSI_CC_STATE_CHANGE_PL;

 /*!
 *  \brief –  Payload for MHSI_CC_SDAL_CollectionStatus_Callbk_FromSDAL
 *            SDAL notifies about the file collection status to CC
 */
typedef struct MHSI_CC_FILE_COLLECTION_STATUS_PL_TAG
{
    uint32_t state_chg_reason;
    MHSI_CC_HANDLE file_handle;
    uint32_t version;
}MHSI_CC_FILE_COLLECTION_STATUS_PL;


/*!
 *  \brief – Payload for file collection status callback for file collected
 */
typedef struct MHSI_CC_FILE_COLLECETD_PL_TAG
{
    MHSI_CC_HANDLE file_handle;
    MHSI_CC_FILE_COLLECTION_STATUS_REASON reason;
    uint32_t version;
}MHSI_CC_FILE_COLLECETD_PL;

/*!
 *  \brief – Payload for file collection status callback for file collection failed
 */
typedef struct MHSI_CC_FILE_FAILURE_PL_TAG
{
    MHSI_CC_HANDLE file_handle;
    MHSI_CC_FILE_COLLECTION_STATUS_REASON reason;
}MHSI_CC_FILE_FAILURE_PL;

/*!
 *  \brief – Payload for file collection status callback for file cancelled
 */
typedef struct MHSI_CC_FILE_CANCELLED_PL_TAG
{
    MHSI_CC_HANDLE file_handle;
    MHSI_CC_FILE_COLLECTION_STATUS_REASON reason;
}MHSI_CC_FILE_CANCELLED_PL;

/*!
 * \brief Payload for partition state notification
 */
typedef struct MHSI_CC_PARTITION_STATE_NOTIFICATION_PL_TAG
{
    uint32_t partition_indx;
    MHSI_API_PARTITION_STATE partition_state;
}MHSI_CC_PARTITION_STATE_NOTIFICATION_PL;

typedef struct MHSI_CC_DEFAULT_LANG_CHANGE_PL_TAG
{
    char lang[MHSI_MAX_ISO_LANG_CODE];
} MHSI_CC_DEFAULT_LANG_CHANGE_PL;


/*! @} */

/******************************************************************************
##############################################################
#              Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_internal_functions
 * @{
 */

MHSI_INT_STATUS MHSI_Task_Create(void);

MHSI_INT_STATUS MHSI_CC_Init(void);

MHSI_INT_STATUS MHSI_CC_HandleRunLevel(MHSI_API_RUN_LEVEL run_level);

MHSI_INT_STATUS MHSI_CC_Term(void);

void MHSI_CC_UpdateConnection(uint32_t connection);

MHSI_INT_STATUS MHSI_Task_Delete(void);

MHSI_INT_STATUS MHSI_PostEventToMhsiTask(
                            uint32_t    event,
                            const void* payload,
                            uint32_t    payload_length);

MHSI_INT_STATUS MHSI_CreateEventQueue(void);

MHSI_INT_STATUS MHSI_CC_HandleInternalState (void* event_payload);

void MHSI_CC_GetInternalState(MHSI_CC_INT_STATE* mhsi_current_int_state);

void MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE mhsi_cc_int_state);

void MHSI_CC_UpdateMWState(void);

void MHSI_CC_UpdateMhsi_MiddlewareCb(MHSI_API_STATE_CHANGE_CALLBACK func_ptr);

void MHSI_CC_UpdateMhsi_QCCb(MHSI_CC_FILE_UPDATION_CALLBACK func_ptr);

void MHSI_CC_SetSiPreferenceLang(const char* preferred_lang);

void MHSI_CC_GetSiPreferenceLang(char* current_preferred_lang);

MHSI_INT_STATUS MHSI_CC_Start(void);

MHSI_INT_STATUS MHSI_CC_Stop (void);

MHSI_INT_STATUS MHSI_CC_AssignConnection(void);

MHSI_INT_STATUS MHSI_CC_Suspend(void);

MHSI_INT_STATUS MHSI_CC_Resume(void);

void MHSI_CC_UpdateSourceState(
                       MHSI_CC_SOURCE_STATE        cc_state,
                       MHSI_CC_SOURCE_STATUS_REASON mhsi_state_change_reason);

void MHSI_CC_UpdateFileStatusToQC(
                                  MHSI_INT_FILE_TYPE mhsi_file_type,
                                  uint32_t file_start_date_and_time,
                                  uint32_t file_end_date_and_time,
                                  uint32_t key_start,
                                  uint32_t key_end,
                                  MHSI_CC_FILE_STATUS file_status);

MHSI_INT_STATUS MHSI_TaskInit(void);

MHSI_INT_STATUS MHSI_TaskTerm(void);

MHSI_API_STATUS MHSI_CC_UnRegisterScheduleInfoListener(
                         MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener);
MHSI_API_STATUS MHSI_CC_RegisterScheduleInfoListener(
                         MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener,
                         MHSI_API_SCHEDULE_INFO_TYPE     schedule_info_filter);

void MHSI_CC_ScheduleUpdateToListenerOnCollectionStatusUpdate(
                       MHSI_INT_FILE_LIST_STATUS current_list_status);

void MHSI_CC_ScheduleUpdateToListenerOnSegmentUpdate(
                    MHSI_INT_FILE_TYPE                    mhsi_file_type,
                    const char*                           iso_lang_code,
                    MHSI_CC_FILE_STATUS                   file_status,
                    MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT* event_segment,
                    bool                                  notify_listener);

bool MHSI_CC_IsSegmentReplacementInProgress(void);

MHSI_INT_STATUS MHSI_CC_PrepareDirectoriesForAcquisition(void);

void MHSI_CC_ServiceAcquisitionNotifyListeners(
                    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION  service_notification,
                    MHSI_API_SERVICE_ACQUISITION_INFO         *p_service_acq_info);

void MHSI_CC_ServiceAcquisitionUpdateToListener(
                    MHSI_CC_FILE_STATUS  file_status,
                    uint32_t             version_number);

MHSI_API_STATUS MHSI_CC_RegisterServiceAcquisitionListener(
                    MHSI_API_SERVICE_ACQUISITION_LISTENER service_acquisition_listener);

MHSI_API_STATUS MHSI_CC_UnRegisterServiceAcquisitionListener(
                    MHSI_API_SERVICE_ACQUISITION_LISTENER service_acquisition_listener);

uint32_t MHSI_CC_GetCurrentMediaConnection(void);

bool MHSI_CC_IsUpdateReq(void);

void MHSI_CC_SetUpdateRequiredStatus(bool update_req);

void MHSI_CC_ScheduleUpdateToListenerOnUpdateType(MHSI_API_NOTIFICATION_UPDATE_TYPE update_type);

/*! @} */

#endif /* __INC_CC_INT_MHSI__ */



