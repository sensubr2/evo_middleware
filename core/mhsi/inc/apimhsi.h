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
*  Project Name         : MHSI
*  Task/Module Name     : Application Programming Interface (API)
*  File Name            : apimhsi.h
*  Author               : Pooja S
*  Originated           : 19/04/10
*
*  Description          : API header file for MHSI component. It exposes
*                         the data structures and API functions of MHSI
*
*******************************************************************************/
#ifndef __INC_API_MHSI__
#define __INC_API_MHSI__

/*! @file apimhsi.h
 *  @brief  API header file for MHSI component.
 *
 *  It provides all the exposed data structures and interfaces from MHSI.
 */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#ifndef __GNUC__
#define ATTR_ALIGN  /* NOTHING */
#else
#define ATTR_ALIGN __attribute__ ((aligned(sizeof(ptrdiff_t))))
#endif

/*============================================================================*/
/*  General Definitions and Macros                                            */
/*============================================================================*/

/*!
 *  @addtogroup mhsi_general_definitions
 *
 *  @{
 *
 */
#if !defined (MHSI_COMP_ID)
/*! Defines the Component ID for MHSI. */
#define MHSI_COMP_ID  ((uint32_t)0x50)
#endif
/*! @brief  Max length of the filename including NULL terminator */
#define MHSI_MAX_FILE_NAME_LENGTH  (128U)
/*! @brief  Maximum number of files */
#define MHSI_MAXIMUM_NUMBER_FILES  (128U)

/*! @brief  ISO language code number chars with null */
#define MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS                             (4U)

/*! @brief Maximum number of listeners for schedule updates */
#define MHSI_CC_INT_MAXIMUM_NUMBER_OF_SCHEDULE_UPDATE_LISTENERS             (5U)

#if defined (SYSTEM_MAKE_COMPONENT_STATUS)
/*! @brief Macro to generate error status. */
#define MHSI_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
        SYSTEM_MAKE_COMPONENT_STATUS((COMP_COMP_ID), (COMP_IF_ID), (SEVERITY), (STATUS))
#else
/*! @brief Macro to generate error status. */
#define MHSI_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
            ((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) \
            | ((SEVERITY & (uint32_t)0x3) << 16) \
            | (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) \
            | (((uint32_t)STATUS & (uint32_t)0xFFF))))
#endif

/*! @brief  Various interface ID's of MHSI.
 * MHSI_IF_ID_GENERAL - For General Return Status
 * MHSI_IF_ID_INIT - For Initialisation Return satatus
 */
#define MHSI_IF_ID_GENERAL      (1) /*!< General Interface ID. */

#define MHSI_IF_ID_INIT         (2) /*!< Init Interface ID. */


/* -------------------------------------------------------------------------- */
/* Time Related Definitions and Macros                                        */
/* -------------------------------------------------------------------------- */

/*! @addtogroup mhsi_time_defs_n_macros
 *
 *  @{
 */

/*! @brief  MJD corresponding to 01/JAN/1970.  */
#define MHSI_MJD_01JAN1970                                              (40587U)

/*! @brief  Seconds equivalent of 24 hours. */
#define MHSI_SECONDS_PER_DAY                                            (86400U)

/*! @brief  Macro to convert MJD and time to epoch time. */
#ifdef ENABLE_LP64_SUPPORT
#define MHSI_CONVERT_TO_EPOCH(mjd, time) \
            ((time) + ((uintptr_t)((mjd) - MHSI_MJD_01JAN1970) * MHSI_SECONDS_PER_DAY))
#else
#define MHSI_CONVERT_TO_EPOCH(mjd, time) \
            ((time) + (((mjd) - MHSI_MJD_01JAN1970) * MHSI_SECONDS_PER_DAY))
#endif
/*! @brief  Macro to convert epoch time to time in terms seconds of day. */
#define MHSI_EPOCH_TO_SEC(date_time) \
            ((date_time) % MHSI_SECONDS_PER_DAY)

/*! @brief  Macro to convert epoch time to MJD. */
#define MHSI_EPOCH_TO_MJD(date_time) \
            (((date_time)/MHSI_SECONDS_PER_DAY) + MHSI_MJD_01JAN1970)

/*!
 *  @} @skip mhsi_time_defs_n_macros
 */

/*============================================================================*/
/*  MHSI Status codes                                                         */
/*  Either return as interface call or posted to middleware                   */
/*============================================================================*/

/*!
 *  @addtogroup mhsi_status_codes
 *
 *  Defines the severity to default values if not provided by middleware
 *  header file.
 *
 *  @{
 */

/*! @brief  Various severity level of MHSI. */

/*! @ingroup severity_levels */
/* @{ */

#if defined (SEVERITY_NONE)
#define MHSI_SEVERITY_NONE           (SEVERITY_NONE)
#else
#define MHSI_SEVERITY_NONE           (0)
#endif

#if defined (SEVERITY_WARNING)
#define MHSI_SEVERITY_WARNING        (SEVERITY_WARNING)
#else
#define MHSI_SEVERITY_WARNING        (1)
#endif

#if defined (SEVERITY_SEVERE)
#define MHSI_SEVERITY_SEVERE         (SEVERITY_SEVERE)
#else
#define MHSI_SEVERITY_SEVERE         (2)
#endif

#if defined (SEVERITY_FATAL)
#define MHSI_SEVERITY_FATAL          (SEVERITY_FATAL)
#else
#define MHSI_SEVERITY_FATAL          (3)
#endif

/*!
 *  @} @skip severity_levels
 */

/*!
 *  @brief  Return status of the MHSI requests.to the Middleware
 */

/*!
 *  @ingroup mhsi_api_status
 *  @{
 */
typedef uint32_t MHSI_API_STATUS;

/*!
 *  @brief  Requested operation was successful.
 *          Except this value, all the other return values are warning
 *          or error.
 */
#define MHSI_API_STATUS_OK \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_GENERAL, \
                MHSI_SEVERITY_NONE,  0x00000000))

/*!
 *  @brief  There was an unknown error occurred while executing the request.
 */
#define MHSI_API_STATUS_NOT_OK \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_GENERAL, \
                MHSI_SEVERITY_SEVERE, 0x00000001))

/*!
 *  @brief  There were no results found.
 */
#define MHSI_API_STATUS_INFO_NOT_FOUND \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_GENERAL, \
                MHSI_SEVERITY_SEVERE, 0x00000002))

/*!
 *  @brief  One of the parameter is not valid for the request. Possible reasons
 *          for this error are:
 *              1. NULL Pointer as parameter,
 *              2. Value out of expected range (especially enumerations values).
 */
#define MHSI_API_STATUS_INVALID_PARAMETER \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_GENERAL, \
                MHSI_SEVERITY_SEVERE, 0x00000003))

/*!
 *  @brief  Middleware specifies feature not supported
 */
#define MHSI_API_STATUS_FEATURE_NOT_SUPPORTED \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_GENERAL, \
                MHSI_SEVERITY_FATAL, 0x00000004))

/*!
 * @brief  Schedule Information is not available
 */
#define MHSI_API_STATUS_NO_SCHEDULE_INFORMATION \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_GENERAL, \
                MHSI_SEVERITY_FATAL, 0x00000005))

/*!
 * @brief Listener is not registered
 */
#define MHSI_API_STATUS_LISTENER_IS_NOT_REGISTERED \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_GENERAL, \
                MHSI_SEVERITY_FATAL, 0x00000006))

/*!
 *  @brief  Could not create required resource for MHSI i.e., task,
 *          semaphore, or queue create has failed. This can be a return during
 *          the run level request for the MHSI. This is a FATAL error due to
 *          which MHSI cannot be initialized.
 */
#define MHSI_API_STATUS_RESOURCE_CREATION_FAILED \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_INIT, \
                MHSI_SEVERITY_FATAL, 0x00000007))

/*!
 *  @brief  Middleware specifies invalid run Level
 */
#define MHSI_API_STATUS_INVALID_RUN_LEVEL \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_INIT, \
                MHSI_SEVERITY_FATAL, 0x00000008))

/*!
 * @brief  Maximum Listeners Registered already
 */
#define MHSI_API_STATUS_EXCEEDING_MAX_NUMBER_OF_LISTENERS \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_INIT, \
                MHSI_SEVERITY_FATAL, 0x00000009))

/*!
 *  @brief  MHSI is in invalid state.
 */
#define MHSI_API_STATUS_INVALID_STATE \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_INIT, \
                MHSI_SEVERITY_FATAL, 0x0000000A))

/*!
 *  @brief  MHSI is not initialized.
 */
#define MHSI_API_STATUS_UNINTIALIZED \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_INIT, \
                MHSI_SEVERITY_FATAL, 0x0000000B))

/*!
 *  @brief  MHSI is already initialized.
 */
#define MHSI_API_STATUS_ALREADY_INTIALIZED \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_INIT, \
                MHSI_SEVERITY_WARNING, 0x0000000C))

/*!
 *  @brief  Not enough memory to perform operation.
 */
#define MHSI_API_STATUS_NOT_ENOUGH_MEMORY \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_INIT, \
                MHSI_SEVERITY_FATAL, 0x0000000D))

/*!
 *  @brief  Operation was successful but all expected results are not
 *  provided.
 */
#define MHSI_API_STATUS_PARTIAL_RESULTS \
            (MHSI_MAKE_COMPONENT_STATUS(MHSI_COMP_ID, MHSI_IF_ID_INIT, \
                MHSI_SEVERITY_WARNING, 0x0000000E))

/*!
 *  @} @skip mhsi_api_status
 */

/*!
 *  @} @skip mhsi_status_codes
 */


/*============================================================================*/
/*  General Typedefs and Enums                                                */
/*============================================================================*/

/*============================================================================*/
/*  Run Level Definitions and Types                                           */
/*============================================================================*/

/*!
 *  @brief  This enumerates the run levels of MHSI.
 */
typedef enum MHSI_API_RUN_LEVEL_TAG
{
    MHSI_API_RUN_LEVEL_START,
                /*!< 0. It's only to validate the user input. */
    MHSI_API_RUN_LEVEL_INITIALISE,
                /*!< 1. This run level initializes the SDAL and the QC and all
                 *      internal structures and also create the required resources
                 *       for MHSI like semaphores, queues and task.
                 */
    MHSI_API_RUN_LEVEL_PREPARE,
                /*!< 2. No action */
    MHSI_API_RUN_LEVEL_ACTIVE,
                /*!< 3.No action */
    MHSI_API_RUN_LEVEL_PVR,
                /*!< 4.No action */
    MHSI_API_RUN_LEVEL_STANDBY,
                /*!< 5. Reserved for future. */
    MHSI_API_RUN_LEVEL_SHUTDOWN,
                /*!< 6. This will terminate the MHSI It would freeing all the
                        resources created/held by MHSI. */
    MHSI_API_RUN_LEVEL_END
                /*!< 7. It's only to validate the user input. */
} MHSI_API_RUN_LEVEL;


/*============================================================================*/
/*  Init and Term Definitions and Types                                       */
/*============================================================================*/

/*!
 *  @brief  This enumerates the various states of the MHSI state machine
 *          which would be notified to the Middleware
 */
typedef enum MHSI_API_STATE_TAG
{
    MHSI_API_STATE_UNDEF,
                        /*!< 0. It's only to validate the user input. */
    MHSI_API_STATE_IDLE,
                        /*!< 1. Used while initialising the state. */
    MHSI_API_STATE_RUNNING,
                        /*!< 2. MHSI is initialed and ready for file acquisition. */
    MHSI_API_STATE_STOPPED,
                        /*!< 3. MHSI is stopped because of client's request */
    MHSI_API_STATE_SUSPENDED,
                        /*!< 4. MHSI is suspend due to Xconnection change/ Signal loss */
    MHSI_API_STATE_LASTVALUE  /*!< It's only to validate the user input. */
} MHSI_API_STATE;

/*!
 *  @brief This enumarates file system api's to be used for storing
 *         data to a storage path. And this inturn tells MHC storage type
 *         to store data
 *         BFS  : currently used by Evolution to store data to RAM
 *         POSIX: Used by Fusion to store data into RAM as well as HDD
 *         HDD  : Not Used < TO BE USED FOR EVOLUTION>
 */
typedef enum MHSI_API_STORAGE_FILE_SYSTEM_TAG
{
    MHSI_API_STORAGE_FILE_SYSTEM_START              = 0, /*!< 0. It's only to validate the user input. */
    MHSI_API_STORAGE_FILE_SYSTEM_XTVFS              = 1, /*!< 1. XTVFS */
    MHSI_API_STORAGE_FILE_SYSTEM_BFS                = 2, /*!< 2. BFS */
    MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE    = 3, /*!< 3. POSIX - HDD/RAM */
    MHSI_API_STORAGE_FILE_SYSTEM_SAM                = 4, /*!< 4. SAM */
    MHSI_API_STORAGE_FILE_SYSTEM_LASTVALUE          = 5  /*!< 5. It's only to validate the user input. */
}MHSI_API_STORAGE_FILE_SYSTEM;


/*!
 *  @brief  Function pointer to the Middleware This callback is registered
 *          with MHSI when Initiating the MHSI. This callback would be
 *          called by MHSI on change in the MHSI state machine
 *  Parameter description:
 *          changed_mhsi_state - The state the MHSI has changed to
 */
typedef void (* MHSI_API_STATE_CHANGE_CALLBACK) (
                                            MHSI_API_STATE mhsi_api_state);

/*!
 *  @} @skip mhsi_general_definitions
 */


/*============================================================================*/
/*  Schedule Info Listener Definitions and Types                              */
/*============================================================================*/

/*!
 *  @addtogroup mhsi_schedule_info_listener
 *
 *  @{
 */

/*! @brief  To inform the type of schedule change e.g.
 * segment updated/ segment deleted/
 * full schedule acquired
 */
typedef enum MHSI_API_SCHEDULE_INFO_NOTIFICATION_TAG
{
    /*! @brief represents undefined value*/
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START,

    /*! @brief  represents segment has been updated */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED,

    /*! @brief  represents segment has been deleted */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED,

    /*! @brief  Full schedule collection completed */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED,

    /*! @brief  File collection has timed out */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT,

    /*! @brief  Schedule collection has failed */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED,

    /*! @brief  Memory is not available for atleast a segment in RAM */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE,

    /*! @brief  Extended event info is available.
     *          This means all event, content and group info can be queried for.
     *          Calls to #MHSI_API_GetEventInformationEx and
     *          prior to reciving this notification, will fail
     *          returing #MHSI_API_STATUS_NOT_OK.
     *          Calls to #MHSI_API_GetEventResultsCount for group queries
     *          prior to reciving this notification, will fail
     *          returing #MHSI_API_STATUS_NOT_OK.
     *
     *          This notification will be given when the following files have
     *          been acquired:
     *          service DB
     *          content binxml schema,
     *          event binxml schema,
     *          group binxml schema
     *          group DB,
     *          and the first event segment and its corresponding string segment.
     *
     */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE,
    /*! @brief represents the type of update i.e. full/partial update */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_UPDATE_TYPE,
    /*! @brief represents Last value */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END
}MHSI_API_SCHEDULE_INFO_NOTIFICATION;

/*! @brief  The type of update
 */
typedef enum MHSI_API_NOTIFICATION_UPDATE_TYPE_TAG
{
    /*! @brief represents undefined value*/
    MHSI_API_NOTIFICATION_UPDATE_TYPE_START,
    /*! @brief represents partial update */
    MHSI_API_NOTIFICATION_UPDATE_TYPE_PARTIAL,
    /*! @brief represents full update */
    MHSI_API_NOTIFICATION_UPDATE_TYPE_FULL,
    /*! @brief represents Last value */
    MHSI_API_NOTIFICATION_UPDATE_TYPE_END
}MHSI_API_NOTIFICATION_UPDATE_TYPE;

/*!
 * @brief  To specify the type of schedule info (bit mask)
 *
 *  Used as bit masks when specifying the types of events for
 *  which update notification is required
 */
 /* @{ */
typedef uint32_t MHSI_API_SCHEDULE_INFO_TYPE;

/*! @brief Start*/
#define MHSI_API_SCHEDULE_INFO_TYPE_START                   (0x00000000U)
/*! @brief  schedule info type event */
#define MHSI_API_SCHEDULE_INFO_TYPE_EVENT                   (0x00000001U)
/*! @brief  schedule info type group */
#define MHSI_API_SCHEDULE_INFO_TYPE_GROUP                   (0x00000002U)
/*! @brief  schedule info type group */
#define MHSI_API_SCHEDULE_INFO_TYPE_UPDATE_TYPE             (0x00000004U)
/*! @brief End */
#define MHSI_API_SCHEDULE_INFO_TYPE_END                     (0xFFFFFFFFU)
/* @} */

/*! @brief type of information within event info
 * event information consists of basic event information
 * (including event timing) and string information (name, synopsis)
 * This should be used as a bit mask
 */
 /* @{ */
typedef uint32_t MHSI_API_SCHEDULE_INFO_EVENT_TYPE;

/*! @brief represents Undefined value */
#define MHSI_API_SCHEDULE_INFO_EVENT_TYPE_START                 (0x00000000U)
/*! @brief  Basic event info within event info */
#define MHSI_API_SCHEDULE_INFO_EVENT_TYPE_BASIC                 (0x00000001U)
/*! @brief  String info (name, synopsis) within event info */
#define MHSI_API_SCHEDULE_INFO_EVENT_TYPE_STRING                (0x00000002U)
/*! @brief  rmd event info within event info */
#define MHSI_API_SCHEDULE_INFO_EVENT_TYPE_RMD                    (0x00000004U)
/*! @brief  rmd string info within event info */
#define MHSI_API_SCHEDULE_INFO_EVENT_TYPE_RMD_STRING         (0x00000008U)

/*! @brief represents Last value */
#define MHSI_API_SCHEDULE_INFO_EVENT_TYPE_END                   (0xFFFFFFFFU)
/* @} */

/*!
 * @brief  Information about a time range (segment) for which a change (updated/deleted) is being notified.
 */
typedef struct MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT_TAG
{
    uint32_t epoch_start_date_time;
            /*!< start time of the event info in epoch */
    uint32_t epoch_end_date_time;
            /*!< end time of the event info */
    MHSI_API_SCHEDULE_INFO_EVENT_TYPE event_type;
            /*!< event info type which has changed: basic/ string (bit fields)*/
    char iso_lang_code[MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS];
            /*!< event string info iso language code in which string db is
                 acquired (meaningless if string db is not updated*/
}MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT;

/*! @brief  schedule info will be given by MHSI when calling listener.
 * The listener will be called once for each updated segment.
 * For example, if 2 segments and the group database changes, the listener
 * will be called 3 times.
 */
typedef struct MHSI_API_SCHEDULE_INFO_TAG
{
    MHSI_API_SCHEDULE_INFO_TYPE schedule_info_type; /*!< type of schedule info */

    /*! @brief  type of retrieval to be made based on schedule_info_type */
    union
    {
        MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT *evt_segment_info; /*!< event change info */
        MHSI_API_NOTIFICATION_UPDATE_TYPE update_type; /*!< type of update */
    }schedule_info; /*!< retrieval element */
}MHSI_API_SCHEDULE_INFO;

/*!
 * @brief  Information about current active DB file list info.
 */
typedef struct MHSI_API_CURRENT_FILE_LIST_INFO_TAG
{
    char filename[MHSI_MAX_FILE_NAME_LENGTH]; /* file name */
    MHSI_API_SCHEDULE_INFO_NOTIFICATION file_collection_status; /* file collection status */
} MHSI_API_CURRENT_FILE_LIST_INFO;

/******************************************************************************
 * Function Name : (*MHSI_API_SCHEDULE_INFO_LISTENER)()
 *****************************************************************************/
/*!
 * @brief              Listener function that will be registered by client to
 *                     get the notifications for any updates that happens to
 *                     databases except service db updates as service updates
 *                     will be notified separately throuth
 *                     MHSI_API_SERVICE_ACQUISITION_LISTENER if client has
 *                     registered for the same.
 *
 * @param[in]          schedule_info_notification_type - like segment updated,
 *                     segment deleted and full schedule collection completed.
 *
 * @param[in]          schedule_info - schedule_information, this will be NULL
 *                     when notification type is
 *                     MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED
 *
 *
 *****************************************************************************/
typedef void (*MHSI_API_SCHEDULE_INFO_LISTENER)(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                MHSI_API_SCHEDULE_INFO*             schedule_info);

/*!
 *  @} @skip mhsi_schedule_info_listener
 */


/*============================================================================*/
/*  MHSI_API_GetScheduleDepth()  Definitions and Types                        */
/*============================================================================*/

/*!
 *  @addtogroup mhsi_get_schedule_depth
 *
 *  @{
 */

/*! @brief  schedule depth information
 * This structure is used to store the start end time of the acquired schedule
 * i.e. the start time of the first segment and the end time of the last segment
 */
typedef struct MHSI_API_SCHEDULE_DEPTH_INFO_TAG
{
    uint32_t schedule_start_date_time;  /*!< epoch start time of schedule info */
    uint32_t schedule_end_date_time;    /*!< epoch end time of schedule info */
}MHSI_API_SCHEDULE_DEPTH_INFO;

/*!
 *  @} @skip mhsi_get_schedule_depth
 */


/*============================================================================*/
/*  Potentially Unused Definitions and Types                                  */
/*============================================================================*/
/*!
 *  @addtogroup mhsi_unused_defs_types
 *
 *  @{
 */

/*!
 *  @brief  This enumerates the various file priorites supported by MHSI
 */
typedef enum MHSI_INT_FILE_PRIORITY_TAG
{
    /*!< It's only to validate the user input */
    MHSI_INT_FILE_PRIORITY_START,
    /*!< This priority is currently not used */
    MHSI_INT_FILE_PRIORITY_LEVEL2_LOW,
    /*!< This priority is used for Group and ExtEvt database Files lying in between Min - Max depth */
    MHSI_INT_FILE_PRIORITY_LEVEL2_NORMAL,
    /*!< This priority is used for Evt and String database Files lying in between Min - Max depth */
    MHSI_INT_FILE_PRIORITY_LEVEL2_MEDIUM,
    /*!< This priority is currently not used */
    MHSI_INT_FILE_PRIORITY_LEVEL2_HIGH,

    /*!< This priority is currently not used */
    MHSI_INT_FILE_PRIORITY_LEVEL1_LOW,
    /*!< This priority is used for Group and ExtEvt database Files lying in Min Depth */
    MHSI_INT_FILE_PRIORITY_LEVEL1_NORMAL,
    /*!< This priority is used for Evt and String database Files lying in Min Depth */
    MHSI_INT_FILE_PRIORITY_LEVEL1_MEDIUM,
    /*!< This priority is used for Service and BinXML database Files */
    MHSI_INT_FILE_PRIORITY_LEVEL1_HIGH,

    MHSI_INT_FILE_PRIORITY_END
    /*!< It's only to validate the user input */
} MHSI_INT_FILE_PRIORITY;

/*!
 * Params Registered by Listener
 */
typedef struct MHSI_CC_SCHEDULE_UPDATE_LISTENER_TAG
{
    MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener;
        /*!< schedule info listener */
    MHSI_API_SCHEDULE_INFO_TYPE     schedule_info_filter;
        /*!< type of schedule info */
}MHSI_CC_SCHEDULE_UPDATE_LISTENER;


/*!
 *  @}  @skip mhsi_unused_defs_types
 */

/*============================================================================*/
/*  partition related definitions and types                                        */
/*============================================================================*/

/*!
 *  @addtogroup mhsi_partition_functionality
 *
 *  @{
 */

/*!
 *  @brief  partition state set by client.
 */
typedef enum MHSI_API_PARTITION_STATE_TAG
{
    MHSI_API_PARTITION_STATE_UNDEF              = 0,   /*!< Undefined value. */
    MHSI_API_PARTITION_STATE_AVAILABLE          = 1,   /*!< Inform MHSI that the partition is available for use. */
    MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE = 2,   /*!< Inform MHSI that the partition must stop being used.
                                                            MHSI shall stop using it and call the registered partition usage listener with
                                                            MHSI_API_PARTITION_USAGE_FINISHED usage as soon as possible. */
    MHSI_API_PARTITION_STATE_UNAVAILABLE        = 3,   /*!< Inform MHSI that the partition is not available for use */
    MHSI_API_PARTITION_STATE_LAST_VALUE         = 4    /*!< Last value. */
} MHSI_API_PARTITION_STATE;

/*!
 *  @brief  partition usage reported by MHSI.
 *          These shall be reported only during acquisition and not during queries.
 *          Queries will be managed by MHSI based on the current partition state set by the client.
 */
typedef enum MHSI_API_PARTITION_USAGE_TAG
{
    MHSI_API_PARTITION_USAGE_UNDEF       = 0,   /*!< Undefined value. */
    MHSI_API_PARTITION_USAGE_REQUEST     = 1,   /*!< MHSI wants to use the partition. It will wait until MHSI_API_PARTITION_SetState(MHSI_API_PARTITION_STATE_AVAILABLE) is called. */
    MHSI_API_PARTITION_USAGE_FINISHED    = 2,   /*!< MHSI has finished using the partition. */
    MHSI_API_PARTITION_USAGE_LAST_VALUE  = 3    /*!< Last value. */
} MHSI_API_PARTITION_USAGE;

/*!
 *  @brief This enumarates the various type of configurations can be set through
 *              MHSI API
 *         Refer MHSI_API_ACQUISITION_CONFIG for setting the below enums
 */
typedef enum MHSI_API_CONFIG_PARAM_TYPE_TAG
{
    MHSI_API_CONFIG_PARAM_TYPE_UNDEF                        = 0U, /*!< 0. It's only to
                                                                       validate the user input
                                                                   */

    MHSI_API_CONFIG_PARAM_TYPE_PID                          = 1U, /*!< 1. Client should
                                                                       set PID by using this enum
                                                                   */
    MHSI_API_CONFIG_PARAM_TYPE_MIN_SCHEDULE_DEPTH_HOURS     = 2U, /*!< 2. this defines min depth
                                                                       of MHSI in hours
                                                                   */
    MHSI_API_CONFIG_PARAM_TYPE_MAX_SCHEDULE_DEPTH_HOURS     = 3U, /*!< 3. this defines max depth
                                                                       of MHSI in hours
                                                                   */
    MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO                 = 4U, /*!< 4. storage info of the partitions
                                                                       should be set by using this enum
                                                                   */
    MHSI_API_CONFIG_PARAM_TYPE_LASTVALUE                    = 5U  /*!< 5. It's only to validate the user
                                                                       input.
                                                                   */
}MHSI_API_CONFIG_PARAM_TYPE;

/*!
 *  @brief This enumarates the storage partition type.
 */
typedef enum MHSI_API_STORAGE_PARTITION_TYPE_TAG
{
    MHSI_API_STORAGE_PARTITION_TYPE_UNDEF     = 0U, /*!< 0. It's only to validate the user input. */

    MHSI_API_STORAGE_PARTITION_TYPE_STATIC    = 1U, /*!< 1. Indicates that the partition will always be available. */
    MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC   = 2U, /*!< 2. Indicates that the partition may not always be available. */
    MHSI_API_STORAGE_PARTITION_TYPE_LASTVALUE = 3U  /*!< 3. It's only to validate the user input. */
}MHSI_API_STORAGE_PARTITION_TYPE;

/*!
 *  @}  @skip mhsi_partition_functionality
 */

/*!
 *  @brief  structure representing the schedule information of client
 *          this should be used to set each storage section information
 */
typedef struct MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO_TAG
{
    MHSI_API_STORAGE_PARTITION_TYPE partition_type; /*!< The partition type - static ot dynamic. */
    MHSI_API_STORAGE_FILE_SYSTEM mhsi_storage_file_system; /*!< This says the storage file system */
    uint32_t storage_size; /*!< Size In KB */
    uint8_t* storage_path; /*!< the storage path of the storage section to stora data */
    uint32_t max_num_segments; /*!< The maximum number of segments that can be stored n this path. */
}MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO;

/*!
 *  @brief  structure representing schedule acquisition iunformation
 *          Client should specify the number of storage sections(partitions) along with the
 *          data.
 *          MHSI will fill them up in the order in which they appear in the list. i.e.
 *          fill a section specified earlier in the list before moving on to the next one.
 *          The last partition will serve as the preferred destination to acquire updates.
 */
typedef struct MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO_TAG
{
    uint8_t num_of_schedule_config;
    MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO* schedule_depth_info;
}MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO;


/*!
 *  @brief  structure representing schedule iunformation
 *          This should be used to set each config parameter specified in the
 *              config_param_type.
 *          Its the responsibility of client to free the memory allocated
 */
typedef struct MHSI_API_ACQUISITION_CONFIG_TAG
{
    MHSI_API_CONFIG_PARAM_TYPE config_param_type;                 /*!< this defines which config
                                                                       information filled by the client
                                                                  */
    union
    {
        uint32_t pid;                                             /*!< MHC pid value to acquire MHSI data */

        uint32_t min_schedule_depth_hours;                        /*!< minimum number of hours of information
                                                                       to be storared in MHSI data */

        uint32_t max_schedule_depth_hours;                        /*!< max number of hours of information
                                                                       to be storared in MHSI data
                                                                  */
        MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO* schedule_acquisition_info;
                                                                  /*!< the schedule information
                                                                   of each storage section
                                                                   should be filled in this
                                                                   structure
                                                                  */
    }config_param_info;
        /*!< union holding different acquisition config parameters, to be used in
             conjunction with config_param_type */
}MHSI_API_ACQUISITION_CONFIG;


/*! @brief  To inform the type of change during  service DB acquisition/update or deletion e.g.
* updated/failed/deleted/timed out
*/
typedef enum MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TAG
{
    /*! @brief Undefined value */
    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START,
    /*! @brief  service db updated/acquired */
    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED,
    /*! @brief  service DB files deleted  */
    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED,
    /*! @brief  if time out  */
    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT,
     /*! @brief  failure in service db update/acquisition */
    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED,
    /*! @brief  AC acquisition by MHC has timed out  */
    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_SOURCE_STARTUP_TIME_OUT,
    /*! @brief Last Value */
    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END
}MHSI_API_SERVICE_ACQUISITION_NOTIFICATION;

typedef struct MHSI_API_SERVICE_ACQUISITION_INFO_TAG
{
    uint32_t version_number;
             /*!< version number of the acquired/updated file, same as in directory DB */
}MHSI_API_SERVICE_ACQUISITION_INFO;


/*============================================================================*/
/*                      MHSI GENERIC INTERFACES                               */
/*============================================================================*/
/*! @addtogroup mhsi_control_functionality
 *
 * @{
 */

/******************************************************************************
 *  Function Name : MHSI_API_RunLevelRequest
 *****************************************************************************/
 /*!
 *  @brief            Request the component to enter the specified run level.
 *                    The MHSI takes action based on the run level.
 *
 *  @param[in]        run_level - New run level in which component should
 *                                enter.
 *  @param[in]        component_handle - Unique component handle.
 *
 *  @return           Returns the status of the request as MHSI_API_STATUS.
 *                    Possible values are
 *                    MHSI_API_STATUS_OK - Request executed successfully.
 *                    MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                    MHSI_API_STATUS_INVALID_STATE - Invalid state.
 *                    MHSI_API_STATUS_RESOURCE_CREATION_FAILED - One of the
 *                    resource (semaphore or queue or task) creations
 *                    failed.
 *                    MHSI_API_STATUS_INVALID_STATE - If the run level is not in
 *                    order
 *                    MHSI_API_STATUS_INVALID_RUN_LEVEL - If run level is not within
 *                    the range
 *
 *  @pre              MHSI can move the requested run level from
 *                    current run level.
 *
 *  @post             MHSI will enter into a new run level.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_RunLevelRequest(
                                        MHSI_API_RUN_LEVEL   run_level,
                                        uint32_t             component_handle);


/*****************************************************************************
 *  Function Name : MHSI_API_Init
 ****************************************************************************/
 /*!
 *  @brief          Once the MHSI enters active state (run level active) it is
 *                  ready for usage. At this point caller has to
 *                  initialize MHSI using this interface.
 *
 *  @param[in]      mhsi_state_callbk_func_ptr - callback registered by middleware
 *                  to inform MW about the change in MHSI state
 *
 *  @return         Returns the status of the request as MHSI_API_STATUS.
 *                  Possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_API_STATUS_INVALID_STATE - If the Run level is not active
 *                  MHSI_API_STATUS_INVALID_PARAMETER - If the parameter is not valid
 *
 *  @pre            MHSI was at active run level.
 *
 *  @post           MHSI interface ready for use.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Init(
                        MHSI_API_STATE_CHANGE_CALLBACK  mhsi_state_callbk_func_ptr);

/******************************************************************************
 *  Function Name : MHSI_API_Term
 *****************************************************************************/
 /*!
 *  @brief          This interface will terminate the MHSI interface.
 *
 *  @return         Returns the status of the request as MHSI_API_STATUS.
 *                  Possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre            MHSI was initialized and ready.
 *
 *  @post           MHSI interface will be terminated.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Term(void);

/******************************************************************************
 *  Function Name : MHSI_API_Start
 *****************************************************************************/
 /*!
 *  @brief         This interface will start the MHSI component
 *                 The Source will be initiated to start the data collection
 *                 based on the language and xconnection specifie.
 *                 Once the data collection is initiated, Middleware will be
 *                 notified of the status through the callback registered during
 *                 the MHSI_API_Init()
 *
 *  @param[in]     preferred_si_languages - List of DVB ISO 639 langauage codes
 *                 This will be a list of preferred languages NULL terminated
 *                 only once.
 *                 Each preferred language will be of 3 bytes in the order of
 *                 preference. The language codes shall be concatenated before
 *                 the list is NULL terminated.
 *
 *  @param[in]     connection - media connection
 *
 *  @return        Returns the status of the request as MHSI_API_STATUS.
 *                 possible values are
 *                 MHSI_API_STATUS_OK - Request executed successfully.
 *                 MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                 MHSI_API_STATUS_INVALID_PARAMETER - invalid parameter
 *                 MHSI_API_STATUS_INVALID_STATE - Invalid state
 *
 *  @pre           MHSI was initialized and ready.
 *
 *  @post          MHSI component is ready to start the collection
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Start(
                                const char* preferred_si_languages,
                                uint32_t    connection);



/******************************************************************************
 *  Function Name : MHSI_API_Stop
 *****************************************************************************/
 /*!
 *  @brief          This interface will stop the MHSI
 *                  During stop MHSI should cancel all the requests given to
 *                  collect the files if any and flush out all the collected data.
 *                  Client should wait until it gets a callback from MHSI
 *                  Once the data collection is stopped, Middleware will be
 *                  notified of the status through the callback registered during
 *                  the MHSI_API_Init()
 *
 *  @return         Returns the status of the request as MHSI_API_STATUS.
 *                  possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_API_STATUS_INVALID_STATE - Invalid state
 *
 *  @pre            MHSI was initialized and ready.
 *
 *  @post           MHSI data collection is stopped
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Stop(void);

/******************************************************************************
 *  Function Name : MHSI_API_Suspend
 *****************************************************************************/
 /*!
 *  @brief         This interface will pause the MHSI collection. Client should
 *                 wait until it gets state change callback from MHSI. Because
 *                 Client should not go and proceed in resuming until it gets to
 *                 know that suspend is successfull.
 *
 *  @return        Returns the status of the request as MHSI_API_STATUS.
 *                 possible values are
 *                 MHSI_API_STATUS_OK - Request executed successfully.
 *                 MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                 MHSI_API_STATUS_INVALID_STATE - Invalid state
 *                 MHSI_API_STATUS_MHSI_NOT_INITIALIZED - MHSI is not
 *                 initialized.
 *
 *  @pre           MHSI was in Running state.
 *
 *  @post          MHSI is suspended
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Suspend(void);

/******************************************************************************
 *  Function Name : MHSI_API_AssignConnection
 *****************************************************************************/
 /*!
 *  @brief          This interface will assign the connection to be used
 *                  for MHSI data collection.
 *
 *  @param[in]      connection - media connection
 *
 *  @return         Returns the status of the request as MHSI_API_STATUS.
 *                  possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_API_STATUS_MHSI_NOT_INITIALIZED - MHSI is not
 *                  initialized.
 *                  MHSI_API_STATUS_INVALID_STATE - Invalid state
 *
 *  @pre            MHSI is in Suspended State.
 *
 *  @post           New connection is Assigned
 *                  On resume call, the the MHSI collection will be started
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_AssignConnection(uint32_t connection);

/******************************************************************************
 *  Function Name : MHSI_API_Resume
 *****************************************************************************/
 /*!
 *  @brief          This interface will resume the MHSI for data collection.
 *                  This should be called only if the the session is
 *                  successfully suspended.
 *
 *  @return         Returns the status of the request as MHSI_API_STATUS.
 *                  possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *                  MHSI_API_STATUS_MHSI_NOT_INITIALIZED - MHSI is not
 *                          initialized.
 *
 *  @pre            MHSI was suspended and the New connection has been assigned
 *
 *  @post           MHSI resumes the collection
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Resume(void);


/*******************************************************************************************
 *  Function Name : MHSI_API_SetPreferredSILang
 *******************************************************************************************/
 /*!
 *  \brief      This interface will be used to set the preferred SI language
 *              on box language change after FTI is done and multi lang db files are already collected
 *              in MGW box on bootup Also this interface serves for usecase when booking future or current
 *              event in MGW or IPC box enables CC and QC to query for lang db files list as per current UI language set
 *              in MGW box.Also Caller needs to check for Null string is not passed.
 *
 *  \param      preferred_si_languages - Null terminated List of DVB ISO 639
 *                                       langauage codes
.*
 *  \return     Returns the status of the request as MHSI_API_STATUS.
 *              possible values are
 *              MHSI_API_STATUS_OK - Request executed successfully.
 *              MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *              MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *              MHSI_API_STATUS_FEATURE_NOT_SUPPORTED - MHSI is not supporting
 *              this feature
 *
 *  \pre        MHSI was initialized and ready.
  *
  *  \post      Preferred SI Language has been Set and serves CC and QC to query for lang db files
                list as per current UI language set in MGW box 
 *******************************************************************************************/
MHSI_API_STATUS MHSI_API_SetPreferredSILang(const char* preferred_si_language);


/******************************************************************************
 *  Function Name : MHSI_API_SetSILanguage
 *****************************************************************************/
 /*!
 *  @brief      This interface will be used to set the preferred language.
 *              CC can delete all language dependent files and
 *              collect language dependent  files based on newly set preference
 *              without stopping the MHSI
 *
 *  @param      preferred_si_languages - List of DVB ISO 639 langauage codes.
 *              This will be a list of preferred languages NULL terminated
 *              only once.
 *              Each preferred language will be of 3 bytes in the order of
 *              preference. The language codes shall be concatenated before
 *              the list is NULL terminated.
 *
 *  @return     Returns the status of the request as MHSI_API_STATUS.
 *              possible values are
 *              MHSI_API_STATUS_OK - Request executed successfully.
 *              MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *              MHSI_API_STATUS_FEATURE_NOT_SUPPORTED - MHSI is not supporting
 *              this feature
 *
 *  @pre        MHSI was initialized and ready.
 *
 *  @post       Language has been Set and the MHSI collection can be resumed
 *              for this language
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_SetSILanguage(const char* preferred_si_languages);

/*!
 *  @} @skip mhsi_control_functionality
 */


/*!
 *  @addtogroup mhsi_schedule_info_listener
 *
 *  @{
 */

/******************************************************************************
 * Function Name : MHSI_API_RegisterScheduleUpdateListener
 *****************************************************************************/
/*!
 * @brief              This interface to register the schedule info listener.
 *                     listener will be called when the schedule info is getting
 *                     changed. client can take action based on the type of change.
 *                     maximum 5 listeners will be supported.
 *
 * @param[in]          schedule_info_listener - pointer to the schedule info listener
 *                          callback function
 *
 * @param[in]          schedule_info_filter - allows the client to get only
 *                     needed schedule change info. Notification will be sent
 *                     for the events for which the bit field is set e.g. for
 *                     getting notifications for event data changes and for
 *                     group info changes, set schedule_info_filter =
 *                     MHSI_API_SCHEDULE_INFO_TYPE_EVENT | MHSI_API_SCHEDULE_INFO_TYPE_GROUP
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Error occurred.
 *                          MHSI_API_STATUS_EXCEEDING_MAX_NUMBER_OF_LISTENERS
 *
 * @pre                MHSI was initialized and ready.
 *


 * @post               MHSI interface will register the listener. The specified
 *          listener function will be called when there is any
 *          update as specified in the filter.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_RegisterScheduleInfoListener(
                    MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener,
                    MHSI_API_SCHEDULE_INFO_TYPE   schedule_info_filter);


/******************************************************************************
 * Function Name : MHSI_API_UnRegisterScheduleInfoListener
 *****************************************************************************/
/*!
 * @brief              Interface to unregister the schedule info listener
 *
 * @param[in]          schedule_info_listener - schedule info listener function
 *                     ptr.
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                MHSI was initialized and ready.
 *                     Specified schedule info listener has already been registered.
 *
 * @post               MHSI interface unregisters the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_UnRegisterScheduleInfoListener(
                    MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener);

/*!
 *  @} @skip mhsi_schedule_info_listener
 */



/*!
 *  @addtogroup mhsi_get_schedule_depth
 *
 *  @{
 */

/******************************************************************************
 * Function Name : MHSI_API_GetScheduleDepth
 *****************************************************************************/
/*!
 * @brief              This interface is to get the available schedule depth information
 *
 * @param[in]          schedule_info_type - type of schedule info
 *
 * @param[out]         schedule_depth_info - schedule depth info. will be updated
 *                     only for schedule info types having start date time and
 *                     end date time. For example, group will not have start
 *                     date time and end date time.
 *                     The schedule_depth_info value will indicate the depth
 *                     upto which is now available for queries. It does not include
 *                     segments or databases which are currently being fetched
 *                     (not yet available) or have been deleted.
 *
 * @return             Possible return values:
 *                          MHSI_API_STATUS_OK - Schedule info is available.
 *                          Where the info type can have a start and end time, the
 *                          schedule_depth_info will be updated with these values.
 *                          Where the specified info type does not have a
 *                          meaningful start/end time (e.g. group info), the
 *                          schedule_depth_info will not be changed.
 *                          MHSI_API_STATUS_NOT_OK - An error occurred.
 *                          MHSI_API_STATUS_NO_SCHEDULE_INFORMATION - No schedule
 *                              information available.
 *                     The schedule info types which are not having start date time
 *                     and end date time, if the return value is MHSI_API_STATUS_OK
 *                     then data is available, if data is not available the return
 *                     status will be MHSI_API_STATUS_NO_SCHEDULE_INFORMATION.
 *
 * @pre                MHSI was initialized and ready.
 *
 * @post               Schedule depth information retreived successfully.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetScheduleDepth(
                    MHSI_API_SCHEDULE_INFO_TYPE schedule_info_type,
                    MHSI_API_SCHEDULE_DEPTH_INFO *schedule_depth_info);

/*!
 *  @} @skip mhsi_get_schedule_depth
 */

/*!
 *  @addtogroup mhsi_partition_functionality
 *
 *  @{
 */

/******************************************************************************
 * Function Name : (*MHSI_API_PARTITION_USAGE_LISTENER)()
 *****************************************************************************/
/*!
 * @brief              Listener function that will be registered by client to
 *                     receive notifications when partition usage requirements change.
 *                     This shall be called only for MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC type partitions.
 *
 * @param[in]          partition_indx - The zero based partition index for which usage is being reported.
 * @param[in]          usage - One of the MHSI_API_PARTITION_USAGE values.
 *
 *****************************************************************************/
typedef void (*MHSI_API_PARTITION_USAGE_LISTENER)(uint32_t  partition_indx,
                                                  MHSI_API_PARTITION_USAGE   usage);

/******************************************************************************
 * Function Name : MHSI_API_RegisterPartitionUsageListener
 *****************************************************************************/
/*!
 * @brief              Register the partition usage listener.
 *                     The Listener will be called whenever partition usage
 *                     requirements change.
 *
 * @param[in]          partition_usage_listener - pointer to the partition usage listener
 *                                           callback function
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                     Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_INVALID_PARAMETER - Invalid parameter.
 *
 * @pre                MHSI was initialized and ready.
 *
 * @post               MHSI interface will register the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_RegisterPartitionUsageListener(
                    MHSI_API_PARTITION_USAGE_LISTENER partition_usage_listener);


/******************************************************************************
 * Function Name : MHSI_API_UnregisterPartitionUsageListener
 *****************************************************************************/
/*!
 * @brief              Interface to unregister the partition usage listener
 *
 * @param[in]          partition_usage_listener - pointer to the partition usage listener
 *                          callback function
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                     Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_INVALID_PARAMETER - Invalid parameter.
 *
 * @pre                MHSI was initialized and ready.
 *
 * @post               MHSI interface unregisters the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_UnregisterPartitionUsageListener(
                    MHSI_API_PARTITION_USAGE_LISTENER partition_usage_listener);

/******************************************************************************
 * Function Name : MHSI_API_SetPartitionState
 *****************************************************************************/
/*!
 * @brief              Set the partition state.
 *                     The state of the partition is informed to MHSI:
 *                     MHSI_API_PARTITION_STATE_AVAILABLE - MHSI can use the partition.
 *                     MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE - MHSI will stop using the partition
 *                                                               and report the usage asynchronously.
 *                     MHSI_API_PARTITION_STATE_UNAVAILABLE - The partition has gone down.
 *
 * @param[in]          partition_indx - The zero based partition index for which the state is being set.
 * @param[in]          partition_state - One of the MHSI_API_PARTITION_STATE values.
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                     Possible values are:
 *                          MHSI_API_STATUS_OK - Request was registered successfully.
 *                          MHSI_API_STATUS_INVALID_PARAMETER - Invalid parameter.
 *
 *
 * @pre                MHSI was initialized and ready.
 *
 * @post               The current partition state is registered with MHSI.
 *
 * @note               The API status is synchronous only for the states
 *                     MHSI_API_PARTITION_STATE_AVAILABLE and
 *                     MHSI_API_PARTITION_STATE_UNAVAILABLE.
 *                     For MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE although the API returns
 *                     MHSI_API_STATUS_OK, the status of the operation is reported through the
 *                     registered partition listener.
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_SetPartitionState(uint32_t partition_indx,
                                            MHSI_API_PARTITION_STATE partition_state);

/******************************************************************************
 *  Function Name : MHSI_API_ConfigureAcquisitionInfo
 *****************************************************************************/
 /*!
 *  @brief          This API will be used by the client to configure the
 *                  Acquisition parameters.
 *                  This API should be called once the MHSI Run level
 *                  MHSI_API_RUN_LEVEL_ACTIVE is set and before MHSI_API_Start()
 *                  is called.
 *                  It is the clients responsibilty for freeing up the memory
 *                  allocated for passing acquisition parameters.
 *
 *  @param[in]     acquisition_config_info - a pointer to the acquisition info
 *                      refer MHSI_API_ACQUISITION_CONFIG
 *
 *  @return        Returns the status of the request as MHSI_API_STATUS.
 *                 possible values are
 *                 MHSI_API_STATUS_OK - Request executed successfully.
 *                 MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                 MHSI_API_STATUS_INVALID_PARAMETER - invalid parameter
 *                 MHSI_API_STATUS_INVALID_STATE - if MHSI is started already or
 *                          thsi is called before ACTIVE run level
 *
 *  @pre           MHSI was in Active Run Level Level
 *
 *  @post          MHSI should be started after this function call
 *
 *****************************************************************************/

MHSI_API_STATUS MHSI_API_ConfigureAcquisitionInfo(
                          MHSI_API_ACQUISITION_CONFIG* acquisition_config_info);
/*!
 *  @} @skip mhsi_partition_functionality
 */

/******************************************************************************
 * Function Name : (*MHSI_API_SERVICE_ACQUISITION_LISTENER)()
 *****************************************************************************/
/*!
 * @brief              Listener function that will be registered by client to
 *                     get the notifications for service db related updates.
 *
 * @param[in]         service_acquisition_notification - type of notification
 *                     like updated/failed .
 *
 * @param[in]         service_acquisition_info - information about service
 *                     acquisition/update.
 *
 *
 *****************************************************************************/
typedef void (*MHSI_API_SERVICE_ACQUISITION_LISTENER)(
                MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                MHSI_API_SERVICE_ACQUISITION_INFO*      service_acquisition_info);

/******************************************************************************
 * Function Name : MHSI_API_UnRegisterServiceAcquisitionListener
 *****************************************************************************/
/*!
 * @brief              Interface to unregister the service acquisition listener
 *
 * @param[in]          service_acquisition_listener - service acquisition listener
 *                     function ptr.
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                MHSI was initialized and ready.
 *                     The specified service acquisition listener has already
 *                     been registered.
 *
 * @post               MHSI interface unregisters the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_UnRegisterServiceAcquisitionListener(
                    MHSI_API_SERVICE_ACQUISITION_LISTENER service_acquisition_listener);


/******************************************************************************
 * Function Name : MHSI_API_RegisterServiceAcquisitionListener
 *****************************************************************************/
/*!
 * @brief              This interface will register the service acquisition listener.
 *                     listener will be called when there is a change in service DB.
 *                     maximum 5 listeners will be supported.
 *
 * @param[in]          service_acquisition_listener - pointer to the service acquisition info
 *                     listener callback function.
 *
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Error occurred.
 *                          MHSI_API_STATUS_EXCEEDING_MAX_NUMBER_OF_LISTENERS
 *
 * @pre                MHSI was initialized and ready.
 *


 * @post               MHSI interface will register the listener. The specified
 *          listener function will be called when there is any service DB related
 *          update.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_RegisterServiceAcquisitionListener(
                    MHSI_API_SERVICE_ACQUISITION_LISTENER service_acquisition_listener);

/******************************************************************************
 * Function Name : MHSI_API_GetActiveDirectoryName
 *****************************************************************************/
/*!
 * \brief              Interface to get active directory name. Maximum length of
 *                     directory db name is MHSI_MAX_FILE_NAME_LENGTH (128),
 *                     Client should allocate & send the same.
 *
 * \param[out]         active_dir_name - Currently active directory name
 *
 * \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *
 * \pre                active_dir_name is empty.
 *
 * \post               if request executed properly then active_dir_name will
 *                     hold current active directory name.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetActiveDirectoryName(char* active_dir_name);

/******************************************************************************
 * Function Name : MHSI_API_GetCurrentFileListInfo
 *****************************************************************************/
/*!
 * \brief          Interface to get current active DB file list information of requested language. Maximum
 *                 number of file list info is MHSI_MAXIMUM_NUMBER_FILES (128), Client should allocate
 *                 & send the same. If DB file for requested language is not available then
 *                 number_of_db_infos_copied will be zero.
 *
 * \param[in]      pref_language - File list information is requested for this preffered language.
*
 * \param[out]     list_info - Information about the list of files collected and to be collected.
 * \param[out]     number_of_db_infos_copied -Number of DBs info are copied in list_info
 *
 * \return         Returns the status of the request as MHSI_API_STATUS.
 *                    possible values are
 *                    MHSI_API_STATUS_OK - Request executed successfully.
 *                    MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                    MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *
 * \pre            list_info is empty.
 * \pre            number_of_db_infos_copied is zero.
 *
 * \post           if request executed properly then list_info will hold current active directory DB file list
 *                 information and number_of_db_infos_copied will hold number of files are copied in
 *                 the list_info.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetCurrentFileListInfo(MHSI_API_CURRENT_FILE_LIST_INFO *list_info,
                                                        uint32_t *number_of_db_infos_copied, unsigned char* pref_language);

/******************************************************************************
 * Function Name : MHSI_API_NotifyDBStatusUpdate
 *****************************************************************************/
/*!
 * \brief          Interface to notifies IBSI/MHSI client about DB status.
 *
 * \param[in]      box_language - Client needs notification on this lang type DBs.
*
 * \param[out]     None
 *
 * \return         Returns the status of the request as MHSI_API_STATUS.
 *                     possible values are
 *                     MHSI_API_STATUS_OK - Request executed successfully.
 *                     MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                     MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *
 * \pre            Client don't have update of DB status (box_language type files)
 *
 * \post           if request executed properly then IBSI/MHSI clients
 *                 holds db(string db files) status
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_NotifyDBStatusUpdate(char* box_language);

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
/*******************************************************************************
 *  Function Name : MHSI_API_GetDiagnosticsInfo
 ******************************************************************************/
 /*!
 *  \brief         This function gets the MHSI DBs info for current, update and 
 *                  updtae during update list.
 *  \param[out]    diaginfo_buffer
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - 
 *
 ******************************************************************************/
MHSI_API_STATUS MHSI_API_GetDiagnosticsInfo(UBYTE *diaginfo_buffer, USHORT buffer_size);
#endif

/******************************************************************************
 *  Function Name : MHSI_API_SetDefaultSiLang
 *****************************************************************************/
 /*!
 *  \brief      This interface will be used to set the default language.
 *  \param      default language - Null terminated DVB ISO 639
 *                                 langauage code
 *
 *  \return     None
 *
 *****************************************************************************/
void MHSI_API_SetDefaultSiLang(char *lang);

#ifdef __cplusplus
}
#endif

#endif /* __INC_API_MHSI__ */




