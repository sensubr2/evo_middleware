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
*  Project Name      :MHC SDLM Client
*  Task/Module Name  :SDLm Content controller Internal
*  File Name         :sdlm_cc_internal.h
*  Author            :Shiv
*  Originated        :24/08/2016
*
*  Description       :Internal Header file for SDLM component. It exposes
*                     all the deta structures and functions internal to
*                     SDLM module.
*
******************************************************************************/
#ifndef __INC_SDLM_CC_INTERNAL__
#define __INC_SDLM_CC_INTERNAL__

#ifdef __cplusplus
extern "C" {
#endif


/*! \file sdlm_internal.h
 *  \brief  Internal header file for MHC SDLM Clientcomponent. It provides all the
 *          exposed data structures and interfaces from SDLM.
 */


/******************************************************************************
##############################################################
#                                 Defines of SDLM.           #
##############################################################
******************************************************************************/
/*! \ingroup sdlm_internal_defines
 * @{
 */

/*!
 *  \brief  Different status for the file collection
 */
typedef uint32_t SDLM_CC_INT_FILE_STATUS;

#define SDLM_CC_INT_FILE_START                          (0x00000000U)

#define SDLM_CC_INT_FILE_NOT_ENABLED                    (0x00000001U)
                                        /* Used for initiliasation */

#define SDLM_CC_INT_FILE_ENABLED                        (0x00000002U)
                                        /* Set when file acquisition request is made to SDAL */

#define SDLM_CC_INT_FILE_SCHEDULED                      (0x00000004U)
                                        /* Set when file acquisition request is success */

#define SDLM_CC_INT_FILE_COLLECTED                      (0x00000008U)
                                        /* Set when file requested for acquistion is collected */

#define SDLM_CC_INT_FILE_CANCELLING                     (0x00000010U)
                                        /* Set when file cancel request is made to SDAL */

#define SDLM_CC_INT_FILE_CANCELLED                      (0x00000020U)
                                        /* Set when file requested for cancelling is cancelled */

#define SDLM_CC_INT_FILE_COLLECTION_FAILED              (0x00000040U)
                                        /* Set when file requested for acquisition fails */

#define SDLM_CC_INT_FILE_MONITORING                     (0x00000080U)
                                        /* Set when file is requested for monitoring */

#define SDLM_CC_INT_FILE_MONITORING_COLLECTED           (0x00000100U)
                                        /* Set when file requested for monitoring is collected */

#define SDLM_CC_INT_FILE_MONITORING_COLLECTION_FAILED   (0x00000200U)
                                        /* Set when file requested for monitoring fails */

#define SDLM_CC_INT_FILE_DELETED                        (0x00000400U)
                                        /* Set when file is deleted */

#define SDLM_CC_INT_FILE_COLLECTION_NOTIFIED            (0x00000800U)
                                        /* File is notified to the listener */

#define SDLM_CC_INT_FILE_RETRY_ENABLED                  (0x00001000U)
                                        /* File will be enabled for retrying */

#define SDLM_CC_INT_FILE_MONITORING_DISABLED            (0x00002000U)
                                        /* Set when file monitoring is disabled */

#define SDLM_CC_INT_FILE_COLLECTION_STATUS_END          (0xFFFFFFFFU)
/*!
 *  \brief  Max files opened
 */
#define SDLM_INT_STATUS_MAX_FILES_OPENED            (0x00000003U)

/*!
 *  \brief  File handle given is nto found
 */
#define SDLM_INT_STATUS_FILE_HANDLE_NOT_FOUND       (0x00000004U)

/*!
 *  \brief  File cancelling failed
 */
#define SDLM_INT_STATUS_FILE_CANCEL_FAILED          (0x00000005U)

/*!
 *  \brief  The source type is not supported Ex: DSMCC
 */
#define SDLM_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED   (0x00000006U)

/*!
 *  \brief  The memory typr is not supported Ex: HDD
 */
#define SDLM_INT_STATUS_MEMORY_TYPE_NOT_SUPPORTED   (0x00000007U)

/*!
 *  \brief  The Media connection given by SDAL is invalid
 */
#define SDLM_INT_STATUS_INVALID_MEDIA_CONNECTION    (0x00000008U)

/*!
 *  \brief  The source file name is not found in BFS
 */
#define SDLM_INT_STATUS_SOURCE_FILE_NOT_FOUND       (0x00000009U)

/*!
 *  \brief  Decompression failed
 */
#define SDLM_INT_STATUS_DECOMPRESSION_FAILED        (0x0000000AU)

/*!
 *  \brief  Could not store basic files. Etc: Bin XML and Service Look Up Table.
 */
#define SDLM_INT_STATUS_COULD_NOT_STORE_BASIC_FILES (0x0000000BU)

/*!
 *  \brief  The file type is not supported
 */
#define SDLM_CC_INT_FILE_TYPE_NOT_SUPPORTED         (0x0000000CU)

/*!
 *  \brief  Content controller base value for the events
 */
#define SDLM_CC_EVENT_BASE                          (0x40000000U)

/*!
 *  \brief  Event for the SDLM Start Request
 */
#define SDLM_CC_EV_REQUEST_START                (SDLM_CC_EVENT_BASE + 0x00000001U)

/*!
 *  \brief  Event for the SDLM Stop Request
 */
#define SDLM_CC_EV_REQUEST_STOP                 (SDLM_CC_EVENT_BASE + 0x00000002U)

/*!
 *  \brief  Event for the new connection assignment
 */
#define SDLM_CC_EV_ASSIGN_CONNECTION            (SDLM_CC_EVENT_BASE + 0x00000003U)

/*!
 *  \brief  Event for the SDLM Suspend Request
 */
#define SDLM_CC_EV_SUSPEND_SDLM                 (SDLM_CC_EVENT_BASE + 0x00000004U)

/*!
 *  \brief  Event for the SDLM Resume Request
 */
#define SDLM_CC_EV_RESUME_SDLM                  (SDLM_CC_EVENT_BASE + 0x00000005U)

/*!
 *  \brief  Event for the SDLM to trigger notify vsCVT for New Client created.
 */
#define SDLM_CC_EV_NEW_CLIENT_CREATED           (SDLM_CC_EVENT_BASE + 0x00000006U)

/*!
 * Source Based Events : MHC
 */
#define SDLM_CC_MHCH_EV_HANDLE_LISTENER         (SDLM_CC_EVENT_BASE + 0x00000100U)

#define SDLM_CC_MHCH_EV_APP_ACQUISITION_ALARM   (SDLM_CC_EVENT_BASE + 0x00000101U)

#define SDLM_CC_MHCH_EV_HDD_FORMAT_STARTED      (SDLM_CC_EVENT_BASE + 0x00000102U)

#define SDLM_CC_MHCH_EV_XTV_MODE_CHANGED        (SDLM_CC_EVENT_BASE + 0x00000103U)

#define SDLM_CC_MHCH_EV_BACKUP_INSTALLER        (SDLM_CC_EVENT_BASE + 0x00000104U)


/*!
 *  \brief  Event notification from SDAL to CC for the File collection status
 */
#define SDLM_CC_EV_FILE_COLLECTED               (SDLM_CC_EVENT_BASE + 0x00000021U)

#define SDLM_CC_EV_FILE_COLLECTION_FAILED       (SDLM_CC_EVENT_BASE + 0x00000022U)

#define SDLM_CC_EV_FILE_VERSION_CHANGED         (SDLM_CC_EVENT_BASE + 0x00000023U)

#define SDLM_CC_EV_FILE_COLLECTION_CANCELLED    (SDLM_CC_EVENT_BASE + 0x00000024U)

#define SDLM_CC_EV_QC_STOPPED                   (SDLM_CC_EVENT_BASE + 0x00000025U)

#define SDLM_CC_EV_FILE_LOADER_STATE_CHANGED    (SDLM_CC_EVENT_BASE + 0x00000026U)

#define SDLM_CC_EV_TERMINATE                    (SDLM_CC_EVENT_BASE + 0x00000027U)

/*!
 * Time value used for Services.db, binXml and Group files
 */
#define SDLM_INVALID_TIME                       (0xFFFFFFFF)


/******************************************************************************
##############################################################
#                Enumerations Section.                       #
##############################################################
******************************************************************************/
/*! \ingroup sdlm_internal_enums
 * @{
 */

typedef uint32_t SDLM_HANDLE;



/*!
 * Internal Source status to be used by CC, SDAL and MHCH.
 * MHCH returns this status in callback to CC on events from MHC.
 */
typedef enum SDLM_CC_SOURCE_STATUS_REASON_TAG
{
    SDLM_CC_SOURCE_STATUS_REASON_START                                  = (0x00000000),

    SDLM_CC_SOURCE_STATUS_REASON_OK                                     = (0x00000001),
                                /*!< 0. Source state is Successfully changed */
    SDLM_CC_SOURCE_STATUS_REASON_CHECKING_IS_DATA_COLLECTION_POSSIBLE   = (0x00000002),
                                /*!< 1. Checking whether data collection possible or not */
    SDLM_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_POSSIBLE               = (0x00000003),
                                /*!< 2. On Aplication container Acuisition
                                 *      Reason will be set as Data collection
                                 *      possible */
    SDLM_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_NOT_POSSIBLE           = (0x00000004),
                                /*!< 3. data Collection Not Possible */

    SDLM_CC_SOURCE_STATUS_REASON_END                                    = (0xFFFFFFFF)
}SDLM_CC_SOURCE_STATUS_REASON;

/*!
 *  \brief  This enumerates the various internal states of the CC state machine
 */
typedef enum SDLM_CC_INT_STATE_TAG
{
    SDLM_CC_INT_STATE_START                 = (0x00000000),

    SDLM_CC_INT_STATE_IDLE                  = (0x00000001),
    SDLM_CC_INT_STATE_STARTING_SOURCE       = (0x00000002), /* Requesting source to start */
    SDLM_CC_INT_STATE_RUNNING               = (0x00000003), /* Source is active for file acquisition */
    SDLM_CC_INT_STATE_STOPPING_SOURCE       = (0x00000004), /* Stopping source */
    SDLM_CC_INT_STATE_STOPPING_QC_ACCESS    = (0x00000005), /* Requesting QC to access to stop the file access */
    SDLM_CC_INT_STATE_WAITING_FOR_QC_STOP   = (0x00000006), /* Waiting for QC to stop the access of the current list */
    SDLM_CC_INT_STATE_STOPPED               = (0x00000007), /* Source is stopped */
    SDLM_CC_INT_STATE_SUSPENDING_SOURCE     = (0x00000008), /* Requesting the Source to suspend */
    SDLM_CC_INT_STATE_SUSPENDED             = (0x00000009), /* Source is suspended */
    SDLM_CC_INT_STATE_RESUMING_SOURCE       = (0x0000000A), /* Requesting the Source to resume with the file acquisition */

    SDLM_CC_STATE_END                       = (0xFFFFFFFF)
}SDLM_CC_INT_STATE;

/*!
 *  \brief  This enumerates the various Source states of SDLM
 */
typedef enum SDLM_CC_SOURCE_STATE_TAG
{
    SDLM_CC_SOURCE_STATE_START     = (0x00000000),
                                /*!< 0. Default Value to Source State */
    SDLM_CC_SOURCE_STATE_IDLE      = (0x00000001),
                                /*!< 1. Source is moved to this state on Init*/
    SDLM_CC_SOURCE_STATE_RUNNING   = (0x00000002),
                                /*!< 2. Source is moved to this state on
                                 *      requesting MHC to create session even if
                                 *      Application Container is not acquired.
                                 *      This is just to inform the caller that
                                 *      SDLM is running, but SDLM will not
                                 *      request for files until the application
                                 *      container is acquired */
    SDLM_CC_SOURCE_STATE_STOPPED   = (0x00000003),
                                /*!< 3. Source is moved to this state when MHC stops */
    SDLM_CC_SOURCE_STATE_SUSPENDED = (0x00000004),
                                /*!< 4. Source is moved to this state when MHC suspends */

    SDLM_CC_SOURCE_STATE_END       = (0xFFFFFFFF)
}SDLM_CC_SOURCE_STATE;


/*! @} */

/******************************************************************************
##############################################################
#                                 Data Structures.           #
##############################################################
******************************************************************************/
/*! \ingroup sdlm_internal_structs
  * @{
  */

/*!
 *  \brief  Payload for XTV mode change event
 */
typedef struct _SDLM_MHCH_XTV_MODE_CHANGED_PAYLOAD_
{
    uint32_t mode;                                      /* XTV new mode, see XINIT_MODE x37_init.h */
    uint32_t user_data;                                 /* User data, unused */
} SDLM_MHCH_XTV_MODE_CHANGED_PAYLOAD;

/*! @} */

/******************************************************************************
##############################################################
#              Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup sdlm_internal_functions
 * @{
 */

SDLM_INT_STATUS SDLM_Task_Create(void);

SDLM_INT_STATUS SDLM_Task_Delete(void);

SDLM_INT_STATUS SDLM_PostEventToSDLMTask(
                            uint32_t    event,
                            const void* payload,
                            uint32_t    payload_length);

SDLM_INT_STATUS SDLM_CreateEventQueue(void);
/*! @} */

#ifdef __cplusplus
}
#endif


#endif /* __INC_CC_INT_SDLM__ */

