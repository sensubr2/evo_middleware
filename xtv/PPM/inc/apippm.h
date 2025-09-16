/*******************************************************************************
*  Copyright (c) NDS Limited 2012-2013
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
*  Project Name         : Planner Manager
*  Task/Module Name     : Application Programming Interface (API)
*  File Name            : apippm.h [API personal planner Manager]
*  Author               : Ramesh Babu P/Shiv k
*  Originated           : 18/04/13
*
*  Description          : API header file planner client component. It exposes
*                         all the deta structures and API functions of Planner.
*
*
*******************************************************************************/
#ifndef __INC_API_PPM__
#define __INC_API_PPM__

/*! @file apippm.h
 *  @brief  API header file for PPM component.
 *
 *  It provides all the exposed data structures and interfaces from PPM.
 */

#ifdef __cplusplus
extern "C" {
#endif

/*!
 *  @ingroup ppm_general_definitions
 *  @{
 */

/*! @brief Request handle returned by PPM during request creation */
typedef uint32_t PPM_API_REQUEST_HANDLE;

/*! @brief Client handle returned by PPM during client registration*/
typedef uint32_t PPM_API_CLIENT_HANDLE;

/*! Identifier to match aysnchronous reponses with their requests */
typedef void* PPM_API_USER_TAG;

/*!
 * @brief Timestamp representation of a date/time.
 *
 * This type stores a date/time in a timestamp format, based from 1 Jan
 * 1970 and has a 1 second granularity.
 */
typedef ULONG PPM_API_TIMEDATE;

/*! @brief Invalid PPM handle. */
#define PPM_API_INVALID_HANDLE  (0xFFFFFFFF)

/*! @brief Invalid value. */
#define PPM_API_INVALID_VALUE   (0xFFFFFFFF)

/*! @brief media uri size. */
#define PPM_MAX_MEDIA_LIST_SIZE  (2)

#define PPM_MAX_EVENT_TITLE_LEN  (65)
#define PPM_MAX_SYNOPSIS_SIZE ( 255 )

/*! @} */


/*!
 *  @ingroup ppm_api_enumerations
 *  @{
 */

/*!
 *  @brief  This enumerates the various API status supported by PPM.
 */

typedef enum PPM_API_STATUS
{
    PPM_API_STATUS_OK = 0,                                  /*!< Requested operation was successful. Request accepted*/
    PPM_API_STATUS_NOT_OK = 1,                              /*!< There was an unknown error occurred while executing the request. */
    PPM_API_STATUS_INVALID_PARAMETER = 2,                   /*!< One of the parameter is not valid for the request. */
    PPM_API_STATUS_INVALID_HANDLE = 3,                      /*!< Invalid handle passed. */
    PPM_API_STATUS_FEATURE_NOT_SUPPORTED = 4,               /*!< Middleware specifies feature not supported. */
    PPM_API_STATUS_LISTENER_IS_NOT_REGISTERED = 5,          /*!< Listener is not registered, for request execution. */
    PPM_API_STATUS_EXCEEDING_MAX_NUMBER_OF_CLIENTS = 6,     /*!< Maximum clients Registered already. */
    PPM_API_STATUS_UNINTIALIZED = 7,                        /*!< PPM is not initialized. */
    PPM_API_STATUS_ALREADY_INTIALIZED = 8,                  /*!< PPM is already initialized. */
    PPM_API_STATUS_RESOURCE_CREATION_FAILED = 9,            /*!< Could not create required resource for PPM i.e., task, semaphore, or queue create has failed, during PPM_Init. */
    PPM_API_STATUS_NOT_ALLOWED_DURING_EXECUTION = 10,       /*!< Request is not allowed becuase execution request is in progress. */
    PPM_API_STATUS_NOT_ENOUGH_MEMORY = 11,                  /*!< Not enough memory to perform operation. */

    PPM_API_STATUS_END = 0xFF                               /*!< Is used for upper limit check. */
} PPM_API_STATUS;

/*!
 *  @brief  This enumerates the various Booking status supported by PPM.
 */

typedef enum PPM_API_REQUEST_STATUS
{
    PPM_API_REQUEST_STATUS_OK = 0,                                /*!< Planner operation success */
    PPM_API_REQUEST_STATUS_NOT_OK = 1,                            /*!< Planner operation success */
    PPM_API_REQUEST_STATUS_ALREADY_BOOKED = 2,                    /*!< Already booked. */
    PPM_API_REQUEST_STATUS_MAXIMUM_BOOKINGS = 3,                  /*!< Exceeding the maximum number of bookings. */
    PPM_API_REQUEST_STATUS_MAXIMUM_COLLECTION_BOOKINGS = 4,       /*!< Exceeding the maximum number of collection bookings (signups - push, series) */
    PPM_API_REQUEST_STATUS_SYSTEM_TIME_NOT_AVAILABLE = 5,         /*!< System time not available. */
    PPM_API_REQUEST_STATUS_NO_PVR_SUBSCRIPTION = 6,               /*!< PVR subscription not enabled. */
    PPM_API_REQUEST_STATUS_PVR_NOT_READY = 7,                     /*!< PVR not ready. */
    PPM_API_REQUEST_STATUS_CARD_NOT_PRESENT = 8,                  /*!< Smart card is not inserted. */
    PPM_API_REQUEST_STATUS_CARD_NOT_PAIRED = 9,                   /*!< Smart card is not paired. */
    PPM_API_REQUEST_STATUS_CHANNEL_NOT_AUTHORIZED = 10,           /*!< Service is not recordable. */
    PPM_API_REQUEST_STATUS_RECORDING_NOT_AUTHORIZED = 11,             /*!< Event is not recordable. */
    PPM_API_REQUEST_STATUS_NO_SERVICE_SUBSCRIPTION = 12,          /*!< Service is not subscribed. */
    PPM_API_REQUEST_STATUS_RESOURCE_CONFLICT = 13,                /*!< Booking failed reason resource conflict. */
    PPM_API_REQUEST_STATUS_INVALID_REQUEST_PARAMETER = 14,        /*!< Parameter(s) provided is invalid. */
    PPM_API_REQUEST_STATUS_SESSION_PROVIDER_BUSY = 15,            /*!< Download manager / MSP is busy, retry operation */
    PPM_API_REQUEST_STATUS_MAXIMUM_SESSIONS = 16,                 /*!< Exceeding the maximum number of sessions */
    PPM_API_REQUEST_STATUS_COMMUNICATION_ERROR = 17,              /*!< STB has acquired IP, but error communicating to server */
    PPM_API_REQUEST_STATUS_INTERNAL_SERVER_ERROR = 18,            /*!< CDVR internal server error */
    PPM_API_REQUEST_STATUS_NOT_IMPLEMENTED = 19,                  /*!< Requested planner operation is not yet implemented */
    PPM_API_REQUEST_STATUS_SERVICE_UNAVAILABLE = 20,              /*!< Service / functionality request is not available */
    PPM_API_REQUEST_STATUS_BAD_REQUEST = 21,                      /*!< Request failed as it was erroneous request */
    PPM_API_REQUEST_STATUS_NOT_AUTHORIZED = 22,                   /*!< Requested operation is not authorized */
    PPM_API_REQUEST_STATUS_BOOKING_NOT_AUTHORIZED = 23,           /*!< Requested booking operation is not authorized */
    PPM_API_REQUEST_STATUS_DISK_SPACE_CONFLICT_DETECTED = 24,     /*!< Booking request failed due to DISK conflict */
    PPM_API_REQUEST_STATUS_TUNER_CONFLICT_DETECTED = 25,          /*!< Booking request failed due to TUNER conflict */
    PPM_API_REQUEST_STATUS_PVR_CONFLICTS = 26,                    /*!< Booking request failed due to PVR conflict */
    PPM_API_REQUEST_STATUS_PRIVACY_CHECK_FAILED = 27,             /*!< Requested operation failed as associated privacy check failed. */
    PPM_API_REQUEST_STATUS_FORBIDDEN = 28,                        /*!< Requested operation failed as it is forbidden. */
    PPM_API_REQUEST_STATUS_OBJECT_ID_DOES_NOT_EXIST = 29,         /*!< Non existence of CDS object id. */
    PPM_API_REQUEST_STATUS_RESOURCE_DOES_NOT_EXIST = 30,          /*!< Non existence of resource. */
    PPM_API_REQUEST_STATUS_INVALID_HEADER = 31,                   /*!< Invalid HTTP header. */
    PPM_API_REQUEST_STATUS_TRANSACTION_TIMEOUT = 32,              /*!< Transaction timeout, Remote PVR could not be contacted via the network to execute the requested action. */
    PPM_API_REQUEST_STATUS_METADATA_MISSING = 33,                 /*!< Missing metatdata, CDVR catalogue subsystem couldn't provide metadata information. */
    PPM_API_REQUEST_STATUS_INVALID_CONTENT = 34,                  /*!< Provided content is either un-available or invalid */
    PPM_API_REQUEST_STATUS_END = 0xFF                             /*!< Is used for upper limit check.*/
} PPM_API_REQUEST_STATUS;


/*!
 *  @brief  This enumerates the various operations
 *          supported by PPM
 */

typedef enum PPM_API_REQUEST_OPERATION_TYPE
{
    PPM_API_REQUEST_OPERATION_TYPE_START = 0,           /*!< Is used as lower limit to check request validity.*/

    PPM_API_REQUEST_OPERATION_TYPE_ADD = 1,             /*!< Adding entery to the planner */
    PPM_API_REQUEST_OPERATION_TYPE_UPDATE = 2,          /*!< updating the planner entry in planner */
    PPM_API_REQUEST_OPERATION_TYPE_CANCEL = 3,          /*!< deleting the entery in planner */
    PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL = 4, /*!< Session control operation.[download or trancode sessions with MSP] */
    PPM_API_REQUEST_OPERATION_TYPE_FETCH = 5,           /*!< Fetching data from lower layer based on request parameters, fetch is supported only for PPS as of now and this needs to be re-looked for local PVR */

    PPM_API_REQUEST_OPERATION_TYPE_END                  /*!< Is used as upper limit to check request validity. */
} PPM_API_REQUEST_OPERATION_TYPE;


/*!
 *  @brief  This enumerates the various parameter types
 *          supported by PPM
 */

/* NOTE : Enumuration values should not be changed, as EPGE is directly mapping this values with EPGE package */
typedef enum PPM_API_PARAMETER_TYPE
{
    PPM_API_PARAMETER_TYPE_START = 0,                        /*!< Is used as lower limit to check request validity.*/

    PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER = 1,           /*!< Content Identifier */
    PPM_API_PARAMETER_TYPE_TARGET_TYPE = 2,                  /*!< Target type - PPM_API_TARGET_TYPE */
    PPM_API_PARAMETER_TYPE_TARGET = 3,                       /*!< Will be used to set the target name, only for MRDVR set UDN */
    PPM_API_PARAMETER_TYPE_BOOKING_TYPE = 4,                 /*!< Booking type - PPM_API_BOOKING_TYPE */
    PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE = 5,           /*!< Booking recurrence - PPM_API_BOOKING_RECURRENCE */
    PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY = 6,             /*!< Booking strategy - PPM_API_BOOKING_STRATEGY */
    PPM_API_PARAMETER_TYPE_BOOKING_PRIORITY = 7,             /*!< Booking priority - PPM_API_BOOKING_PRIORITY*/
    PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE = 8,          /*!< Booking upgradation - PPM_API_BOOKING_UPDATE_TYPE */
    PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE = 9,            /*!< Cancelling - stoping recording, deleting recording - PPM_API_CANCELLATION_TYPE*/
    PPM_API_PARAMETER_TYPE_TBR_INFO = 10,                    /*!< TBR Info for time based recording - PPM_API_TBR_INFO */
    PPM_API_PARAMETER_TYPE_LOCK_OPTION = 11,                 /*!< Lock/unlock the planner item TRUE for lock, FALSE for Unlock.*/
    PPM_API_PARAMETER_TYPE_KEEP_OPTION = 12,                 /*!< Enable [TRUE]/Disable[FALSE] Keep flag */
    PPM_API_PARAMETER_TYPE_COPY_FLAG = 13,                   /*!< copy flag */
    PPM_API_PARAMETER_TYPE_AUTO_DELETE_OPTION = 14,          /*!< Auto deletion options */
    PPM_API_PARAMETER_TYPE_SAVE_FROM_RB_OPTION = 15,         /*!< Save from RB */
    PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT = 16,             /*!< To ignore the conflict during booking. conflict will be raised at the recording time. */
    PPM_API_PARAMETER_TYPE_VIEWED_STATUS = 17,               /*!< To update the content viwed status */
    PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION = 18,        /*!< To update the content last viewed position */
    PPM_API_PARAMETER_TYPE_GROUP_ID = 19,                    /*!< series/push id, will be decided based on booking type or cancellation type */
    PPM_API_PARAMETER_TYPE_FINAL_EXPIRY_DATE = 20,           /*!< Final Expiry date */
    PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION = 21, /*!< progressive play back option */
    PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION = 22,       /*!< Session configuration */
    PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA = 23,        /*!< To set the session control operation type - PPM_API_SESSION_CONTROL_TYPE */
    PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION = 24,        /*!< To set the IP Event information Its used during PDL booking*/
    PPM_API_PARAMETER_TYPE_PURCHASE_INFO = 25,               /*!< To set the purchase info */
    PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION = 26,       /*!< To set the DVB Event information */
    PPM_API_PARAMETER_TYPE_FOLDER_ID = 27,                   /*!< To set the folder ID */
    PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION = 28,         /*!< To set the service information */
    PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION = 29,             /*!< To indicate the reminder type is autotune reminder. */
    PPM_API_PARAMETER_TYPE_COLLECTION_TITLE = 30,            /*!< To set the collection title */
    PPM_API_PARAMETER_TYPE_COLLECTION_MAX_EVENTS = 31,       /*!< To set max number of events stored onto the disk for given collection */
    PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA = 32,     /*!< To set purchase auxiliary data - PPM_API_PURCHASE_AUXILIARY_DATA */
    PPM_API_PARAMETER_TYPE_LINK_EPISODE_TYPE = 33,
    /*!< To set episode types of series/show events which will used while serching events for recording */
    PPM_API_PARAMETER_TYPE_LINK_CHANNEL_TYPE = 34,
    /*!< To set channel types of series/show events which will used while serching events for recording */
    PPM_API_PARAMETER_TYPE_START_GUARD_TIME = 35,
    /*!< To set start guard time for recording. If it recurrence applicable to all collection events, not applicable for XTV based booking */
    PPM_API_PARAMETER_TYPE_END_GUARD_TIME = 36,
    /*!< To set end guard time for recording. If it recurrence applicable to all collection events, not applicable for XTV based booking */
    PPM_API_PARAMETER_TYPE_USER_PROFILE_ID = 37,             /*!< To set The user profile id that initiated the request */
    PPM_API_PARAMETER_TYPE_BOOKMARK_INFO = 38,               /*!< To update a user bookmark i.e. add or remove. Refer #PPM_API_BOOKMARK_OPERATION_INFO */
    PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED = 39,           /*!< To update the reminder accepted flag after reminder has been accepted */
    PPM_API_PARAMETER_TYPE_FETCH = 40,                       /*!< To set what kind of data to be get/set */
    PPM_API_PARAMETER_TYPE_DISK_PARTITION = 41,              /*!< Disk partition type, which is used to get the disk details */
    PPM_API_PARAMETER_TYPE_TRANSCODE_ID = 42,                /*!< Transcode Id. used to identify individual transcode item */
    PPM_API_PARAMETER_TYPE_QUEUE_POS_CHANGE = 43,            /*!< Queue position value, which is used to change the queue position in MSP*/
    PPM_API_PARAMETER_TYPE_MEDIA_INFO = 44,                  /*!< To Set the media info */
    PPM_API_PARAMETER_TYPE_AUDIO_LANGUAGES= 45,              /*!< To Set the audio languages */
    PPM_API_PARAMETER_TYPE_SUBTITLE_LANGUAGES = 46,          /*!< To Set the subtitle languages */
    PPM_API_PARAMETER_TYPE_IP_EVENT_TYPE = 47,               /*!< To set IP event type (CA PDL or ABR VOD DLD) */

    PPM_API_PARAMETER_TYPE_END                               /*!< Is used as upper limit to check request validity. */
} PPM_API_PARAMETER_TYPE;


/*!
 *  @brief  This enumerates the various target types
 *          supported by PPM
 */

typedef enum PPM_API_TARGET_TYPE
{
    PPM_API_TARGET_TYPE_START           = 0, /*!< Is used as lower limit to check request validity.*/

    PPM_API_TARGET_TYPE_ANY             = 1, /*!< Any targent allows PPM to choose the target automatically */
    PPM_API_TARGET_TYPE_LOCAL_PVR       = 2, /*!< Local PVR */
    PPM_API_TARGET_TYPE_NPVR            = 3, /*!< Network PVR */
    PPM_API_TARGET_TYPE_HOMENETWORK_PVR = 4, /*!< MRDVR Server [Home Network PVR] */

    PPM_API_TARGET_TYPE_END             = 5  /*!< Is used as upper limit to check request validity. */
} PPM_API_TARGET_TYPE;

/*!
 *  @brief  This enumerates the various fetch query types
 *          supported by PPM
 */
typedef enum _PPM_API_FETCH_TYPE
{
    PPM_API_FETCH_TYPE_START          = 0, /*!< Is used as lower limit to check request validity.*/

    PPM_API_FETCH_TYPE_DISK_SPACE     = 1, /*!< Book for recording in duration (seconds)*/
    PPM_API_FETCH_TYPE_END            = 2  /*!< Is used as upper limit to check request validity. */
} PPM_API_FETCH_TYPE;

/*!
 *  @brief  This enumerates the various partition types
 *          supported by PPM
 */
typedef enum _PPM_API_DISK_PARTITION_TYPE
{
    PPM_API_DISK_PARTITION_TYPE_START          	= 0, /*!< Is used as lower limit to check request validity.*/

    PPM_API_DISK_PARTITION_TYPE_USER        	= 1, /*!< To get User partition disk info */
    PPM_API_DISK_PARTITION_TYPE_NETWORK         = 2, /*!< To get NETWORK partition disk info */
    PPM_API_DISK_PARTITION_TYPE_MASTER       	= 3, /*!< To get User+NW partition's disk info */
    PPM_API_DISK_PARTITION_TYPE_END            	= 4  /*!< Is used as upper limit to check request validity. */
} PPM_API_DISK_PARTITION_TYPE;

/*!
 *  @brief  This enumerates the various booking types
 *          supported by PPM
 *  Note : These booking type values are mask. The combination of features like
 *         RECORD + TRANSCODE etc has to be decided yet.
 */
typedef enum PPM_API_BOOKING_TYPE
{
    PPM_API_BOOKING_TYPE_START          = 0x00, /*!< Is used as lower limit to check request validity.*/

    PPM_API_BOOKING_TYPE_RECORD         = 0x01, /*!< Book for recording */
    PPM_API_BOOKING_TYPE_REMIND         = 0x02, /*!< Book for remind */
    PPM_API_BOOKING_TYPE_DOWNLOAD       = 0x04, /*!< Book for download */
    PPM_API_BOOKING_TYPE_TRANSCODE      = 0x08, /*!< Book for transcoding */
    PPM_API_BOOKING_TYPE_XPUSH          = 0x10, /*!< Booking done by broadcaster */
    PPM_API_BOOKING_TYPE_REMOTE_RECORD  = 0x20, /*!< Booking done by user remotely */
    PPM_API_BOOKING_TYPE_REMOTE_REMIND  = 0x40, /*!< Booking done by user remotely */
    PPM_API_BOOKING_TYPE_REMOTE_DOWNLOAD = 0x80, /*!< Booking done by user remotelyg */
    PPM_API_BOOKING_TYPE_END            = 0xFF  /*!< Is used as upper limit to check request validity. */
} PPM_API_BOOKING_TYPE;

/*!
 *  @brief  This enumerates the various recurrance types for bookings
 *          supported by PPM
 */
typedef enum PPM_API_BOOKING_RECURRENCE
{
    PPM_API_BOOKING_RECURRENCE_START    = 0,   /*!< Is used as lower limit to check request validity.*/

    PPM_API_BOOKING_RECURRENCE_SINGLE   = 1,   /*!< Recurrance single indicate the sigle instance of content for all booking type*/
    PPM_API_BOOKING_RECURRENCE_MULTIPLE = 2,   /*!< Recurrance series indicate the multiple instance of content for all booking type*/

    PPM_API_BOOKING_RECURRENCE_END      = 3    /*!< Is used as upper limit to check request validity.*/
} PPM_API_BOOKING_RECURRENCE;


/*!
 *  @brief  This enumerates the various bookings strategy
 *          supported by PPM
 */

typedef enum PPM_API_BOOKING_STRATEGY
{
    PPM_API_BOOKING_STRATEGY_START      = 0,  /*!< Is used as lower limit to check request validity.*/

    PPM_API_BOOKING_STRATEGY_SCHEDULE   = 1,  /*!< Strategy schedule indicates the event based booking.*/
    PPM_API_BOOKING_STRATEGY_TIMEBASE   = 2,  /*!< Strategy time base indicate the time base booking instances.*/
    PPM_API_BOOKING_STRATEGY_ON_DEMAND  = 3,  /*!< Strategy on demand indicate on demand booking instances (CONTENT_DONLOAD / TRANSCODE).*/

    PPM_API_BOOKING_STRATEGY_END        = 4,  /*!< Is used as lower limit to check request validity.*/
} PPM_API_BOOKING_STRATEGY;


/*!
 *  @brief  This enumerates the various booking priorities
 *          provided by PPM
 */
typedef enum PPM_API_BOOKING_PRIORITY
{
    PPM_API_BOOKING_PRIORITY_START = 0,         /*!< Is used as lower limit to check request validity.*/
    /* TBC */ //Not needed for local.Check for NPVR,if not required // than remove
    PPM_API_BOOKING_PRIORITY_END = 1            /*!< Is used as upper limit to check request validity. */
} PPM_API_BOOKING_PRIORITY;


/*!
 *  @brief  This enumerates the various session control operation types
 *          supported by PPM.Session could be for download or transcode.
 */

typedef enum PPM_API_SESSION_CONTROL_TYPE
{
    PPM_API_SESSION_CONTROL_TYPE_NONE                 = 0,    /*!< Is used as lower limit to check validity.*/

    PPM_API_SESSION_CONTROL_TYPE_START                = 1,    /*!< Re-Start/Resume the session.*/
    PPM_API_SESSION_CONTROL_TYPE_SUSPEND              = 2,    /*!< Suspend / Pause the session */
    PPM_API_SESSION_CONTROL_TYPE_STOP                 = 3,    /*!< Stop/destroy the session */
    PPM_API_SESSION_CONTROL_TYPE_ENABLE_ALL           = 4,    /*!< Enable all downloads.All the suspended sessions E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED = true*/
    PPM_API_SESSION_CONTROL_TYPE_DISABLE_ALL          = 5,    /*!< Suspended all the download sessions E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED = false*/
    PPM_API_SESSION_CONTROL_TYPE_DESTROY_ALL_TRANSFER_SESSIONS = 6, /*!< Destroy all transfer sessions */
    PPM_API_SESSION_CONTROL_TYPE_LAST                 = 7     /*!< Is used as upper limit to check validity. */
} PPM_API_SESSION_CONTROL_TYPE;

/*!
 *  @brief  This enumerates the various booking upgradation types
 *          provided by PPM
 */

typedef enum PPM_API_BOOKING_UPDATE_TYPE
{
    PPM_API_BOOKING_UPDATE_TYPE_START = 0,            /*!< Is used as lower limit to check request validity.*/

    PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_SERIES = 1, /*!< Upgrading from record to series */
    PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_SERIES = 2, /*!< Upgrading from reminder to series */
    PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD = 3, /*!< Upgrading from reminder to record */
    PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND = 4, /*!< Upgrading from record to reminder */
    PPM_API_BOOKING_UPDATE_TYPE_RB_TO_RECORD     = 5, /*!< Upgrading from review buffer to record */
    PPM_API_BOOKING_UPDATE_TYPE_XPUSH_TO_PDL     = 6, /*!< Upgrading from XPUSH to PDL */
    PPM_API_BOOKING_UPDATE_TYPE_SERIES_TO_RECORD = 7, /*!< Upgrading from series to record */

    PPM_API_BOOKING_UPDATE_TYPE_END = 8               /*!< Is used as upper limit to check request validity. */
}PPM_API_BOOKING_UPDATE_TYPE;


/*!
 *  @brief  This enumerates the various cancellation types
 *          provided by PPM
 */

typedef enum PPM_API_CANCELLATION_TYPE
{
    PPM_API_CANCELLATION_TYPE_START = 0,                /*!< Is used as lower limit to check request validity.*/

    PPM_API_CANCELLATION_TYPE_STOP_ITEM = 1,            /*!< Stop the recording */
    PPM_API_CANCELLATION_TYPE_DELETE_ITEM = 2,          /*!< Delete the recording */
    PPM_API_CANCELLATION_TYPE_DELETE_SERIES = 3,        /*!< Delete the series and delete all recordings of the series */
    PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS = 4, /*!< Delete the series and retain all the recordings of the series */
    PPM_API_CANCELLATION_TYPE_DELETE_PUSH = 5,          /*!< Delete the push and delete all the recordings of the push */
    PPM_API_CANCELLATION_TYPE_DELETE_PLANNER = 6,       /*!< Delete all entries in the planner [Booked/recorded/recording/downloaded/downloading] */
    PPM_API_CANCELLATION_TYPE_DELETE_ALL_SAVED_RETAIN_EPISODE = 7, /*!< Delete the recordings and retain all bookings of the series */
    PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_ITEM = 8, /*!< Delete a specific transcodeItem of the catalog item */
    PPM_API_CANCELLATION_TYPE_DELETE_RECORDINGS_RETAIN_EPISODES = 9, /*!< Delete all recordings belongs to series(standalone booked and series booked) and retain episodes */
    PPM_API_CANCELLATION_TYPE_DELETE_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM = 10, /*!< Delete all transcodes of a specific catalog item */
    PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_SERIES = 11,
    PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_SERIES_RETAIN_ALL_TRANSCODED = 12,
    PPM_API_CANCELLATION_TYPE_DELETE_SERIES_ITEM_WITHOUT_SUPPRESSION = 13,

    PPM_API_CANCELLATION_TYPE_END = 14                   /*!< Is used as upper limit to check request validity. */
}PPM_API_CANCELLATION_TYPE;


/*!
 *  @brief  This enumerates the various TBR [Time Based Recording] frequency types
 *          provided by PPM.This must be set with PPM_API_BOOKING_TYPE_RECORD &
            PPM_API_BOOKING_RECURRENCE_MULTIPLE & PPM_API_BOOKING_STRATEGY_TIMEBASE
 */

typedef enum PPM_API_TBR_FREQUENCY_TYPE
{
    PPM_API_TBR_FREQUENCY_TYPE_START                = 0, /*!< Is used as lower limit to check request validity.*/

    PPM_API_TBR_FREQUENCY_TYPE_WEEKLY               = 1, /*!< For time base record multiple
                                                              recurrance only Once in a Week like on
                                                              MONDAY or WEDNESDAY */
    PPM_API_TBR_FREQUENCY_TYPE_MONDAY_TO_FRIDAY     = 2, /*!< For time base record multiple recurrence from MONDAY to FRIDAY */
    PPM_API_TBR_FREQUENCY_TYPE_SUNDAY_TO_THURSDAY   = 3, /*!< For time base record multiple recurrence from SUNDAY to THURSDAY*/
    PPM_API_TBR_FREQUENCY_TYPE_DAILY                = 4, /*!< For time base record multiple recurrence Daily(MONDAY to SUNDAY)*/
    PPM_API_TBR_FREQUENCY_TYPE_WEEKEND              = 5, /*!< For time base record multiple recurrence Weekends*/
    PPM_API_TBR_FREQUENCY_TYPE_SELECT_DAYS          = 6, /*!< For time base record multiple recurrence for selected days*/

    PPM_API_TBR_FREQUENCY_TYPE_END                  = 7  /*!< Is used as upper limit to check request validity. */
} PPM_API_TBR_FREQUENCY_TYPE;

/*!
 * @brief Stream component (elementary stream) definition type
 */

typedef enum PPM_API_STREAM_DEFINITION_TYPE
{
    PPM_API_STREAM_DEFINITION_TYPE_UNDEF    = 0, /*!< @brief   Dummy illegal value */

    PPM_API_STREAM_DEFINITION_TYPE_SD_VIDEO = 1, /*!< @brief "Standard" definition video */
    PPM_API_STREAM_DEFINITION_TYPE_HD_VIDEO = 2, /*!< @brief "High" definition video */
    PPM_API_STREAM_DEFINITION_TYPE_3D_VIDEO = 3, /*!< @brief 3D video */

    PPM_API_STREAM_DEFINITION_TYPE_LAST     = 4  /*!< @breif dummy - last enum value */
} PPM_API_STREAM_DEFINITION_TYPE;


/*!
 *  @brief Event content type
 */
typedef enum PPM_API_EVENT_CONTENT_TYPE
{
    PPM_API_CONTENT_TYPE_NONE               = 0,    /*!< Content type none */

    PPM_API_CONTENT_TYPE_REGULAR            = 1,    /*!< Content type movie [REGULAR] */
    PPM_API_CONTENT_TYPE_TRAILERS           = 2,    /*!< Content type trailers */
    PPM_API_CONTENT_TYPE_MARKETING_VIDEO    = 3,    /*!< Content type marketing video */
    PPM_API_CONTENT_TYPE_HELP_VIDEO         = 4,    /*!< Content type help video */

    PPM_API_CONTENT_TYPE_LAST               = 5     /*!< Content type last */
} PPM_API_EVENT_CONTENT_TYPE;


/*!
 *  @brief  This enumerates the various record notification types
 *          provided by PPM
 */

typedef enum PPM_API_RECORD_NOTIFICATION_TYPE
{
    PPM_API_RECORD_NOTIFICATION_TYPE_START = 0,             /*!< Is used as lower limit to check request validity.*/

    PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED = 1,    /*!< Recording started notification */
    PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED = 2,    /*!< Recording stopped notification */
    PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  = 3,    /*!< Recording failed notification */

    PPM_API_RECORD_NOTIFICATION_TYPE_END = 4                /*!< Is used as upper limit to check request validity. */
} PPM_API_RECORD_NOTIFICATION_TYPE;


/*!
 *  @brief  This enumerates the various reminder notification types
 *          provided by PPM
 */

typedef enum PPM_API_REMINDER_NOTIFICATION_TYPE
{
    PPM_API_REMINDER_NOTIFICATION_TYPE_START = 0,       /*!< Is used as lower limit to check request validity.*/

    PPM_API_REMINDER_NOTIFICATION_TYPE_REMINDER = 1,    /*!< Reminder for an event */
    PPM_API_REMINDER_NOTIFICATION_TYPE_TUNE = 2,        /*!< Reminder to tune to the channel */

    PPM_API_REMINDER_NOTIFICATION_TYPE_END = 3          /*!< Is used as upper limit to check request validity. */
} PPM_API_REMINDER_NOTIFICATION_TYPE;


/*!
 *  @brief  This enumerates the various planner event update notification types
 *          provided by PPM
 */

typedef enum PPM_API_UPDATE_NOTIFICATION_TYPE
{
    PPM_API_UPDATE_NOTIFICATION_TYPE_START = 0,         /*!< Is used as lower limit to check request validity.*/

    PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED = 1,        /*!< Booking Added */
    PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED = 2,     /*!< Booking cancelled */
    PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED = 3,       /*!< Booking updated */

    PPM_API_UPDATE_NOTIFICATION_TYPE_END = 4            /*!< Is used as upper limit to check request validity. */
} PPM_API_UPDATE_NOTIFICATION_TYPE;

/*!
 *  @brief  This enumerates the list of properties of an exsiting planner
 *          item which is being changed
 */

typedef enum PPM_API_PROPERTY_CHANGED
{
    PPM_API_PROPERTY_CHANGED_START = 0,           /*!< Is used as lower limit to check request validity.*/

    PPM_API_PROPERTY_CHANGED_START_TIME = 1,      /*!< Start time changed */
    PPM_API_PROPERTY_CHANGED_DURATION = 2,        /*!< Duration changed */
    PPM_API_PROPERTY_CHANGED_KEEP_FLAG = 3,       /*!< Keep flag is changed */
    PPM_API_PROPERTY_CHANGED_TRANSCODE_BOOKING_STATUS = 4, /*!< Transcode booking status */
    PPM_API_PROPERTY_CHANGED_IS_BEING_TRANSFERRED = 5, /*!< Is being transfered */
    PPM_API_PROPERTY_CHANGED_TOTAL_TRANSFER_COUNT = 6, /*!< Total transfer count */
    PPM_API_PROPERTY_CHANGED_TRANSCODING_FAILED = 7, /*!< Transcoding failed */
    PPM_API_PROPERTY_CHANGED_END = 8              /*!< Is used as upper limit to check request validity. */
} PPM_API_PROPERTY_CHANGED;

/*!
 *  @brief  This enumerates the list of record reasons
 *          provided by PPM
 */

typedef enum PPM_API_RECORD_REASON
{
    PPM_API_RECORD_REASON_START = 0,                    /*!< Is used as lower limit to check request validity.*/

    PPM_API_RECORD_REASON_OK = 1,                       /*!< When the user expilictly stops the recording during the recording process.*/
    PPM_API_RECORD_REASON_USER_REQUESTED = 2,           /*!< When the user expilictly stops the recording during the recording process. */
    PPM_API_RECORD_REASON_RECORD_RESUMED = 3,           /*!< Recording restarted after recording toggle, in which a recording of an
                                                             event started, stopped, and restarted recording */
    PPM_API_RECORD_REASON_TIME_PASSED = 4,              /*!< STB was off when the program was broadcast */
    PPM_API_RECORD_REASON_LOW_DISK_SPACE = 5,           /*!< Lack of disk space available. */
    PPM_API_RECORD_REASON_RECORD_NEVER_ENDED = 6,       /*!< Power off or crash in middle of recording should result.
                                                             Recovery process not initiated */
    PPM_API_RECORD_REASON_PFR_FAILURE = 7,              /*!< Power off or crash in midst of recording,
                                                             recovery process failed */
    PPM_API_RECORD_REASON_TIMEOUT = 8,                  /*!< Notifications never arrived to stop a recording */
    PPM_API_RECORD_REASON_TUNER_UNAVAILABLE = 9,        /*!< Lack of the availability of the tuner */
    PPM_API_RECORD_REASON_PFR_SUCCESS = 10,             /*!< Power off or crash in midst of recording,
                                                             recovery process Successful */
    PPM_API_RECORD_REASON_UNREALIZE_FAIL = 11,          /*!< Failed to unrealize the previously used hardware path */
    PPM_API_RECORD_REASON_REALIZE_FAIL = 12,            /*!< Pipe realize failure */
    PPM_API_RECORD_REASON_SVL_FAIL = 13,                /*!< Failed to retrieve SVL handle */
    PPM_API_RECORD_REASON_SVL_INDEX_FAIL = 14,          /*!< Failed to retrieve SVL index using channel key */
    PPM_API_RECORD_REASON_CURRENT_EVENT_IS_LATER = 15,  /*!< The currently broadcast program is scheduled after the program that was
                                                             requested to record. Therefore the program that was requested to record was missed. */
    PPM_API_RECORD_REASON_CA_NORUN = 16,                /*!< The content could not be run due to CA error */
    PPM_API_RECORD_REASON_CA_STOPPED = 17,              /*!< The content was stopped due to CA error */
    PPM_API_RECORD_REASON_FILE_ERROR = 18,              /*!< The recorded file was faulty */
    PPM_API_RECORD_REASON_BOOKED_AFTER_PROGRAM_STARTED = 19, /*!< Recording booked after scheduled program start time. */
    PPM_API_RECORD_REASON_TUNE_FAILED = 20,             /*!< Failed to tune due to "no signal" */
    PPM_API_RECORD_REASON_SERVICE_FAILED = 21,          /*!< Failed to retrieve SDT handle */
    PPM_API_RECORD_REASON_MW_SHUTDOWN = 22,             /*!< Failed because of XTV Shutdown*/
    PPM_API_RECORD_REASON_RECORD_FAILED = 23,           /*!< Streaming on an xconnection has stopped due to an unknown reason. */
    PPM_API_RECORD_REASON_PROGRAM_FAILED = 24,          /*!< Failed to tune for reason other than "no signal" */
    PPM_API_RECORD_REASON_STREAM_FAILED = 25,           /*!< Failed to retrieve one of the essential streams. */
    PPM_API_RECORD_REASON_CONFLICT_USER_REQUEST = 26,   /*!< The user requested to cancel this program through an interactive conflict session. */
    PPM_API_RECORD_REASON_RECORD_STOPPED = 27,          /*!< Recording was stopped unexpectedly and no other reason is supplied.*/
    PPM_API_RECORD_REASON_SMART_CARD_UNAVAILABLE = 28,  /*!< The card was not inserted in the STB when starting to record. */
    PPM_API_RECORD_REASON_UNAUTHORIZED = 29,            /*!< The XTV subscription was not set in the card when starting to record. */
    PPM_API_RECORD_REASON_CA_UNKNOWN = 30,              /*!< An unknown conditional access error occurred.*/
    PPM_API_RECORD_REASON_SIGNAL_LOSS = 31,             /*!< Loss of signal during the recording process. */
    PPM_API_RECORD_REASON_CONFLICTED = 32,              /*!< Recording stopped since higher priority program should have started. */
    PPM_API_RECORD_REASON_CONFLICT_SCHEDULE_CHANGE = 33, /*!< Conflicts with another program due to schedule changes. */
    PPM_API_RECORD_REASON_SERVICE_NON_AVAILABLE = 33,   /*!< Service unknown */
    PPM_API_RECORD_REASON_DELETED = 34,                 /*!< File wasn't found during cleanup process at boot time. */
    PPM_API_RECORD_REASON_FILE_NOT_FULLY_SAVED = 35,    /*!< File chop & save action failed for that event. */
    PPM_API_RECORD_REASON_UNSUPPORTED_STREAM_TYPE = 36, /*!< The program is broadcast using a streaming type that is not supported by the STB (e.g. HD channels on a non-HD STB). */
    PPM_API_RECORD_REASON_DISK_CHECK = 37,              /*!< The recording was stopped due to a disk test asked by the viewer */
    PPM_API_RECORD_REASON_UNKNOWN_ERROR = 38,           /*!< unknown error reason */
    PPM_API_RECORD_REASON_UNKNOWN_WARNING = 39,         /*!< unknown Warning reason */
    PPM_API_RECORD_REASON_WRONG_TIER_TABLE = 40,        /*!< There was no valid tier table in the STB at the event record time */
    PPM_API_RECORD_REASON_CA_NO_PERMISSIONS = 41,       /*!< FECM Available but not authorized, No purchase options from FECM bundle */
    PPM_API_RECORD_REASON_WRONG_CONTENT_GROUP = 42,     /*!< The event is not part of its signup group any more */
    PPM_API_RECORD_REASON_DISAPPEARED = 43,             /*!< The event has been marked as disappeared */
    PPM_API_RECORD_REASON_THERMAL_SHUTDOWN = 44,        /*!< Recording failure due to Thermal Shutdown. */

    PPM_API_RECORD_REASON_END = 45                      /*!< Is used as upper limit to check request validity. */
} PPM_API_RECORD_REASON;

/*!
 *  @brief PPV type
 */
typedef enum PPM_API_PPV_TYPE
{
    PPM_API_PPV_TYPE_UNKNOWN = 0,  /*!< PPV Type unknown.*/
    PPM_API_PPV_TYPE_IPPV   = 1,   /*!<PPV Type is Impulse Pay Per View.*/
    PPM_API_PPV_TYPE_OPPV   = 2,   /*!<PPV Type is Order Pay Per View.*/
    PPM_API_PPV_TYPE_MIPPV  = 3,   /*!<PPV Type is Multiple Impulse PPV.*/
    PPM_API_PPV_TYPE_MOPPV  = 4,   /*!<PPV Type is Multiple Order PPV.*/
    PPM_API_PPV_TYPE_TPPV   = 5,   /*!<PPV Type is Token Pay Per View.*/
    PPM_API_PPV_TYPE_END    = 6    /*!<Is used as upper limit to check.*/
} PPM_API_PPV_TYPE;

/*!
 *  @brief Purchase action type. Defines how purchase was done
 */
typedef enum PPM_API_PURCHASE_ACTION_TYPE
{
    PPM_API_PURCHASE_ACTION_TYPE_UNKNOWN          = 0, /*!<Unknown */
    PPM_API_PURCHASE_ACTION_TYPE_VIEW_ONLY        = 1, /*!<Regular purchase for view.*/
    PPM_API_PURCHASE_ACTION_TYPE_VIEW_AND_TAPE    = 2, /*!<Regular purchase for view and record.*/
    PPM_API_PURCHASE_ACTION_TYPE_PPV              = 3, /*!<PPV.*/
    PPM_API_PURCHASE_ACTION_TYPE_HEADEND          = 4, /*!<Purchase through Head End */
    PPM_API_PURCHASE_ACTION_TYPE_WHEN_PPC_NOTIFY  = 5, /*!<Silent purchase, when enough content is available to play.*/
    PPM_API_PURCHASE_ACTION_TYPE_WHEN_EMM_RETRY   = 6, /*!<Silent purchase, through EMM Retry */
    PPM_API_PURCHASE_ACTION_TYPE_WHEN_EPG_REQUEST = 7, /*!<Silent purchase, through EPG Request */
    PPM_API_PURCHASE_ACTION_TYPE_HEP              = 8, /*!<HEP purchase */
    PPM_API_PURCHASE_ACTION_TYPE_END                  /*!<Is used as upper limit to check.*/
} PPM_API_PURCHASE_ACTION_TYPE;

/*!
 *  @brief MSP Session type .Session could be for either download or transcode.
 */
typedef enum PPM_API_SESSION_TYPE
{
    PPM_API_SESSION_TYPE_START       = 0,  /*!< Is used as lower limit to check request validity.*/

    PPM_API_SESSION_TYPE_DOWNLOAD    = 1,  /*! MSP session type is session for download. */
    PPM_API_SESSION_TYPE_TRANSCODE   = 2,  /*! MSP session type is session for transcode. */
    PPM_API_SESSION_TYPE_TRANSFER    = 3,  /*! MSP session type is session for transfer. */

    PPM_API_SESSION_TYPE_END         = 4   /*!< Is used as upper limit to check request validity.*/
} PPM_API_SESSION_TYPE;

/* SHIV : Check the requeriement for download & trancode booking together*/

/*!
 *  @brief  Session start type options.Session could be for either download or transcode.
 */
typedef enum PPM_API_SESSION_START_TYPE
{
    PPM_API_SESSION_START_TYPE_NONE       = 0,  /*!< Is used as lower limit to check enum validity.*/

    PPM_API_SESSION_START_TYPE_IMMEDIATE  = 1,  /*! Start Immediately. Can also get queued. */
    PPM_API_SESSION_START_TYPE_SCHEDULED  = 2,  /*! Try to start at particular time. */
    PPM_API_SESSION_START_TYPE_MANUAL     = 3,  /*! Manual Start -- Equivalent to paused by user. */

    PPM_API_SESSION_START_TYPE_END        = 4   /*!< Is used as upper limit to check enum validity.*/
} PPM_API_SESSION_START_TYPE;


/*!
 *  @brief  Session Queue options.Session could be for either download or transcode.
 */

typedef enum PPM_API_SESSION_QUEUE_OPTION
{
    PPM_API_SESSION_QUEUE_OPTION_START          = 0,  /*!< Is used as lower limit to check enum validity.*/

    PPM_API_SESSION_QUEUE_OPTION_ADD_TO_BOTTOM  = 1,  /*! Add to bottom of Client's list */
    PPM_API_SESSION_QUEUE_OPTION_ADD_TO_TOP     = 2,  /*! Add to top of Client's list */

    PPM_API_SESSION_QUEUE_OPTION_END            = 3   /*!< Is used as upper limit to check enum validity.*/
} PPM_API_SESSION_QUEUE_OPTION;


/*!
 *  @brief  session configuration flag mask.Session could be for either download or transcode.
 */
typedef enum PPM_API_SESSION_CONFIG_INFO
{

    PPM_API_RESERVE_DISK_ON_START_FLAG = 0x01,           /*! Default behaviour is to reserve disk space on
                                                             download Session creation.[Option to be added in case of no reservation for item] */
    PPM_API_IGNORE_PREV_XFER_ON_START_FLAG = 0x02,       /*! Clear previously downloaded contents if any Use when re-queuing (failed & pre-maturely destroyed) downloads
                                                             Default behaviour is to start normally resume */
    PPM_API_TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED = 0x04 /*! Config info can be set to PPM_API_TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED,
                                                             if CA Viewed is not required to be checked for PPV items
                                                             to start transcoding.By default CA viewed is checked*/
} PPM_API_SESSION_CONFIG_INFO;

/*!
 *  @brief  session schdeule strategy for transcode session.
 */
typedef enum PPM_API_SESSION_SCHEDULE_STRATEGY_ {
    PPM_API_SCHEDULE_STRATEGY_SOURCE_COMPLETION = 0x00, /*! Applicable for transcoding items.
                                                            Item will be moved from scheduled state
                                                            following recording / download completion.
                                                            By default, MSP also await CA_VIEWED for all PPV items */
    PPM_API_SCHEDULE_STRATEGY_TIME = 0x01               /*! Applicable if transcoding has to be started
                                                            at particular time */
} PPM_API_SESSION_SCHEDULE_STRATEGY;

/*!
 *  @brief  session start option can be used in PPM_API_SESSION_CONTROL_DATA
 *          PPM_API_SESSION_CONTROL_TYPE_START.Session could be for either download or transcode.
 */

typedef enum PPM_API_SESSION_START_OPTION
{
    PPM_API_SESSION_START_OPTION_NONE           = 0,  /*!< Is used as lower limit to check enum validity.*/

    PPM_API_SESSION_START_OPTION_START_NOW      = 1,  /*!<Start the session now>. */
    PPM_API_SESSION_START_OPTION_START_IN_TURN  = 2,  /*!<Queue session and start when turn arrives
                                                          Changes suspended sessions to queued
                                                          Has no impact on scheduled & queued sessions */
    PPM_API_SESSION_START_OPTION_LAST           = 3   /*!< Is used as upper limit to check enum validity.*/

} PPM_API_SESSION_START_OPTION;

/*!
 *  @brief  session destroy option can be used in PPM_API_SESSION_CONTROL_DATA
 *          PPM_API_SESSION_CONTROL_TYPE_STOP flag mask.Session could be for either download or transcode.
 */

typedef enum PPM_API_SESSION_STOP_OPTION {

    PPM_API_SESSION_STOP_OPTION_START               = 0,    /*!< Is used as lower limit to check enum validity.*/

    PPM_API_SESSION_STOP_OPTION_NORMAL              = 1,    /*! When session is completed. */
    PPM_API_SESSION_STOP_OPTION_REMOVE_HISTORY      = 2,    /*! Remove catalog entry on destroying */
    PPM_API_SESSION_STOP_OPTION_SOFTWARE_UPDATE     = 3,    /*! Used when Transfer session to be stopped on Software Update */
    PPM_API_SESSION_STOP_OPTION_THERMAL_SHUTDOWN    = 4,    /*! Used when Transfer session to be stopped on Thermal Shutdown */

    PPM_API_SESSION_STOP_OPTION_END                 = 5     /*!< Is used as upper limit to check enum validity.*/

} PPM_API_SESSION_STOP_OPTION;


/*!
 *  @brief  session suspend / pause reasons given during session status callback from MSP.for either download or transcode.
 */

typedef enum _PPM_API_SESSION_SUSPEND_REASON
{
    PPM_API_SESSION_SUSPEND_REASON_UNKNOWN                  = 0,        /*! Reason is unknown */
    PPM_API_SESSION_SUSPEND_REASON_STOPPED_BY_USER          = 1,        /*! When session is paused by user etc. */
    PPM_API_SESSION_SUSPEND_REASON_NON_RETRYABLE_ERROR      = 2,        /*! Session stopped because of errors such as "Authorization failed",
                                                                            "Bad Request", Unspecified error etc.
                                                                            Check E_SESSION_PROP_LAST_ERROR for error details */
    PPM_API_SESSION_SUSPEND_REASON_STOPPED_RETRY_FAILED     = 3,        /*! Session stopped because retry failed */
    PPM_API_SESSION_SUSPEND_REASON_STOPPED_FOR_DELETION     = 4,        /*! When session is stopped for deletion */
    PPM_API_SESSION_SUSPEND_REASON_DEFERRED                 = 5,        /*! Session stopped to allow a higher priority
                                                                            session to start. [Session is queued not suspended] */
    PPM_API_SESSION_SUSPEND_REASON_RECOVERABLE_ERROR        = 6,        /*! Session stopped because of errors such as TCP error,
                                                                            server error */
    PPM_API_SESSION_SUSPEND_REASON_INSUFFICIENT_CREDIT      = 7,        /*! Session stopped because of insufficient credit limit*/
    PPM_API_SESSION_SUSPEND_REASON_IPPV_SLOT_FULL           = 8,        /*! Purchase slot full.[Silent purchase cases]*/
    PPM_API_SESSION_SUSPEND_REASON_INSUFFICIENT_DISK_SPACE  = 9,       /*! Session stopped due to insufficient disk space*/
    PPM_API_SESSION_SUSPEND_REASON_ABORTED_BY_USER          = 10,       /*! Session stopped for cancellation of on-going transcode*/

    PPM_API_SESSION_SUSPEND_REASON_LAST                                 /*!< Is used as upper limit to check enum validity.*/
} PPM_API_SESSION_SUSPEND_REASON;


/*!
 *  @brief  Various session error given during session status callback from MSP.for either
 *          download or transcode or transfer session for PPM_API_SESSION_STATUS_ERROR_OCCURED
 */
 /* These enums are mapped to x37_common.h interface with prefix XSTATUS_IP_ERR_ */

typedef enum _PPM_API_SESSION_ERROR
{
    PPM_API_SESSION_ERROR_START                      = 0,   /*!< Is used as lower limit to check enum validity.*/
    PPM_API_SESSION_ERROR_IMPORT_BAD_FILE            = 120, /*!< @brief The function failed because of bad NFF file (version, bad syntax or semantics)*/
    PPM_API_SESSION_ERROR_USER_ABORT                 = 121, /*!< @brief The function failed because application requested abort of transaction*/
    PPM_API_SESSION_ERROR_ACCESS_FORBIDDEN           = 122, /*!< @brief The function failed because server refused to fulfill the request */
    PPM_API_SESSION_ERROR_BAD_REQUEST                = 123, /*!< @brief The function failed because server has not understood the request because of malformed syntax */
    PPM_API_SESSION_ERROR_NAME_LOOKUP_FAILED         = 124, /*!< @brief The function failed because name lookup failed*/
    PPM_API_SESSION_ERROR_NO_DATA                    = 125, /*!< @brief The function failed because no more data*/
    PPM_API_SESSION_ERROR_PROTO_ERROR                = 126, /*!< @brief The function failed because an HTTP protocol error occurred*/
    PPM_API_SESSION_ERROR_CONNECTION_ERROR           = 127, /*!< @brief The function failed because of a problem with making a socket connection*/
    PPM_API_SESSION_ERROR_TCP_ERROR                  = 128, /*!< @brief The function failed because TCP error*/
    PPM_API_SESSION_ERROR_CONTENT_GONE               = 129, /*!< @brief The function failed because content moved to another URI*/
    PPM_API_SESSION_ERROR_CONTENT_NOT_FOUND          = 130, /*!< @brief The function failed because server has not found the requested URI*/
    PPM_API_SESSION_ERROR_INVALID_URL                = 131, /*!< @brief The function failed because of invalid URL*/
    PPM_API_SESSION_ERROR_OBJECT_REDIRECTED          = 132, /*!< @brief The function failed because the response to the request should be found under a different URI*/
    PPM_API_SESSION_ERROR_INTERNAL                   = 133, /*!< @brief The function failed because of internal error */
    PPM_API_SESSION_ERROR_SERVER_ERROR               = 134, /*!< @brief The function failed because of an error at server */
    PPM_API_SESSION_ERROR_UNSPECIFIED                = 135, /*!< @brief The function failed because of some unspecified error */
    PPM_API_SESSION_ERROR_IP_NETWORK_DOWN            = 136, /*!< @brief The function failed because no IP network */
    PPM_API_SESSION_ERROR_CONNECTION_REFUSED         = 137, /*!< @brief The function failed because connection refused by server */
    PPM_API_SESSION_ERROR_CA_BAD_CARD                = 139, /*!< @brief The function failed because signing the NMT114 packets are not correct */
    PPM_API_SESSION_ERROR_CA_CONTENT_ERROR           = 140, /*!< @brief The function failed because CA content error */
    PPM_API_SESSION_ERROR_CA_CONTENT_NOT_FOUND       = 141, /*!< @brief The function failed because missing OECMs at PAS*/
    PPM_API_SESSION_ERROR_CA_INTERNAL                = 142, /*!< @brief The function failed because the answer is with wrong signature */
    PPM_API_SESSION_ERROR_SMARTCARD                  = 143, /*!< @brief The function failed because can not convert packet*/
    PPM_API_SESSION_ERROR_FILE_ERROR                 = 144, /*!< @brief The function failed because a file operation (write/read/other)failed*/
    PPM_API_SESSION_ERROR_FATAL_DOWNLOAD             = 145, /*!< @brief The function failed because of a general error*/
    PPM_API_SESSION_ERROR_REQUEST_TIMEOUT            = 146, /*!< @brief when the server is taking too long to serve the request. */
    PPM_API_SESSION_ERROR_REQUEST_OUT_OF_RANGE       = 147, /*!< @brief when the server can't supply a portion of the file the client asked for - eg: HTTP status 416 */
    PPM_API_SESSION_ERROR_META_DATA_WRONG_EVENT      = 148, /*!< @brief The function failed because of  metadata in file "nff" has wronge event*/
    PPM_API_SESSION_ERROR_META_DATA_WRONG_PACKET     = 149, /*!< @brief The function failed because of metadata in file "nff" has wrong packet number */
    PPM_API_SESSION_ERROR_META_DATA_WRONG_TIME       = 150, /*!< @brief The function failed because a metadata in file "nff" has wrong time*/
    PPM_API_SESSION_ERROR_META_DATA_OUT_OF_ORDER     = 151, /*!< @brief The function failed because a metadata in file "nff" has out of order packet number (or time)*/
    PPM_API_SESSION_ERROR_META_DATA_MISSING_EVENT    = 152, /*!< @brief The function failed because of metadata in file "nff" has missing event  */
    PPM_API_SESSION_ERROR_META_DATA_UNEXPECTED_EVENT = 153, /*!< @brief The function failed because of metadata in file "nff" has unexpected event*/
    PPM_API_SESSION_ERROR_META_DATA_INVALID_PARAM    = 154, /*!< @brief The function failed because of invalid value of one of the fields of the NFF file parameter*/
    PPM_API_SESSION_ERROR_ERR_CA_SCRAMBLING_INFO     = 155, /*!<@brief The funciton failed because the Asset's clear content status from OIG and the ECM info in NFF file are not matching */
    PPM_API_SESSION_ERROR_TIMEOUT_ERROR              = 156, /*!<@brief The funciton failed because the time it took exceeded allotted time */
    PPM_API_SESSION_ERROR_CONTENT_NOT_AVAILABLE      = 157, /*!< @brief The function falied because the file is in external disk and the eHDD is not connected*/
    PPM_API_SESSION_ERROR_EHDD_NOT_ENABLED           = 158 /*!< @brief The function failed because the external disk entitlement bit is not enabled*/
    /* Transcode erros needs to be taken care */
}PPM_API_SESSION_ERROR;
/*!
 *  @brief  IP event type.
 *          1. CA PDL
 *          2. ABR VOD
 */
typedef enum _PPM_API_IP_EVENT_TYPE
{
    PPM_API_IP_EVENT_TYPE_START = 0,   /* Legacy use-case, will be considered as CA PDL */
    PPM_API_IP_EVENT_TYPE_CA_PDL = 1,  /* Legacy CA PDL */
    PPM_API_IP_EVENT_TYPE_ABR_VOD = 2, /* ABR VOD  */
    PPM_API_IP_EVENT_TYPE_END
} PPM_API_IP_EVENT_TYPE;

/*!
 *  @brief  Various Episode types of series/show events.
 *          When searching for new episodes of this series to record,
 *          1. select any episode of the series,
 *          2. only those which have been marked as "new" episodes.
 */
 /* These enums are derived based on PPS-API specification */
typedef enum _PPM_API_LINK_EPISODE_TYPE
{
    PPM_API_LINK_EPISODE_TYPE_START = 0,
    PPM_API_LINK_EPISODE_TYPE_ANY = 1,
    PPM_API_LINK_EPISODE_TYPE_NEW_EPISODES_ONLY = 2,
    PPM_API_LINK_EPISODE_TYPE_END
}PPM_API_LINK_EPISODE_TYPE;

/*!
 *  @brief  Channel types of series/show events.
 *          When searching for new episodes of this series to record,
 *          1. select episodes of the series which are found on all channels,
 *          2. only episodes which are found on the channel of the original linked episode.
 */
/* These enums are derived based on PPS-API specification */
typedef enum _PPM_API_LINK_CHANNEL_TYPE
{
    PPM_API_LINK_CHANNEL_TYPE_START = 0,
    PPM_API_LINK_CHANNEL_TYPE_ALL = 1,
    PPM_API_LINK_CHANNEL_TYPE_ORIGINAL = 1,
    PPM_API_LINK_CHANNEL_TYPE_END
}PPM_API_LINK_CHANNEL_TYPE;

/*! @} */

/*!
 *  @ingroup ppm_api_strutures
 *  @{
 */

/*! @brief PPM String Structure used to set variable length string. */
typedef struct PPM_API_STRING
{
    uint8_t   *pString;        /*!< @brief Pointer to the pString. */
    uint32_t  string_len;      /*!< @brief Length of the pString in bytes. */
}PPM_API_STRING;


/*!
 *  @brief  TBR frequency info to book Time Based recordings
 */

typedef struct PPM_API_TIME_FREQUENCY_INFO
{
    PPM_API_TBR_FREQUENCY_TYPE time_frequency_type; /*!< TBR Frequency type */
    uint32_t week_days_mask;                        /*!< bits 0-sun, 1-mon, 2-tue, 3-wed, 4-thu, 5-fri, 6-sat
                                                         This is applicable for PPM_API_TBR_FREQUENCY_TYPE_SELECT_DAYS*/
} PPM_API_TIME_FREQUENCY_INFO;


/*!
 *  @brief  TBR info to book Time Based recordings
 */

typedef struct PPM_API_TBR_INFO
{
    PPM_API_TIMEDATE start_date_time;           /*!< TBR Start TIme */
    PPM_API_TIMEDATE expiry_date_time;          /*!< Till what date TBR should happen, used if the frequency is multiple */
    uint32_t max_recorded_events;       /*!< Max recorded events to be held */
    uint32_t duration;                          /*!< TBR Duration */
    PPM_API_STRING *title;                      /*!< Title for the TBR */
    PPM_API_TIME_FREQUENCY_INFO time_freq_info; /*!< TBR Frequency Info */
} PPM_API_TBR_INFO;

/*!
 *  @brief  Purchase information to be set with PPM_API_PARAMETER_TYPE_PURCHASE_INFO
 */
typedef struct PPM_API_PURCHASE_INFO
{
    uint32_t purchase_slot_number;    /*!<Card Purchase slot number */
    uint32_t expiration_date;         /*!<Purchase expiration date */
    uint8_t viewed;                   /*!< Is purchased content viewed */
    uint8_t reported;                 /*!< Is purchase reported back to HE */
    uint32_t ca_service_id;           /*!< CA service ID*/
    uint32_t purchase_date;           /*!< Card purchase date. only applicable to IPPV */
    PPM_API_STRING price_array;      /*!< Price */
    PPM_API_STRING ex_purchase_data; /*!< Extended purchase data */
    PPM_API_PPV_TYPE ppv_type;        /*!< PPV type */
    uint8_t entitlement_type;         /*!< Entitlement type */
    uint8_t entitlement_status;       /*!< Entitlement status */
    uint32_t final_expiration_date;   /*!< Final expiration date */
    uint8_t nvram_slot_number;        /*!< Nvram slot number used for Purchase */
} PPM_API_PURCHASE_INFO;

/*!
 *  @brief  Purchase information to be set with PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA,
            used for Head end purchase
 */
typedef struct PPM_API_PURCHASE_AUXILIARY_DATA
{
    uint32_t offer_id;                        /*!< Offer id used for HE purchase */
    PPM_API_PURCHASE_ACTION_TYPE action_type; /*!< Purchase action type */
} PPM_API_PURCHASE_AUXILIARY_DATA;

/*!
 *  @brief DVB Service Information
 */
typedef struct PPM_API_SERVICE_INFO
{
    uint8_t service_type;                  /*!< Service type */
    uint16_t channel_number;         /*!< Channel number */
    bool is_radio_service;                      /*!< Whether a radio service */
    PPM_API_STREAM_DEFINITION_TYPE resolution_type;    /*!< Resolution type, SD/HD/3D */
    PPM_API_STRING *service_name;               /*!< Service name */
} PPM_API_SERVICE_INFO;

/*!
 *  @brief  DVB event Information
 */
typedef struct PPM_API_DVB_EVENT_INFO
{
    uint32_t event_duration;                      /*!< Event duration */
    uint32_t rating;                              /*!< User rating */
    uint32_t content;                             /*!< Content */
    uint32_t genre;                               /*!< genre */
    PPM_API_TIMEDATE event_start_time;          /*!< Event start time */
    PPM_API_STRING *event_name;                 /*!< Event name*/
    PPM_API_STRING *ext_event_desc;             /*!< Extended event desc */
    PPM_API_STRING *ext_event_info;             /*!< Extended event info */
    PPM_API_STRING *epg_info_data;    /*!< EPG info data */
} PPM_API_DVB_EVENT_INFO;

typedef struct _PPM_API_IBSI_EVENT_INFO_
{
    ULONG start_date_time;
    ULONG duration;
    ULONG event_id;
    ULONG event_rating;
    ULONG genre;
    ULONG sub_genre;
    ULONG flags;
    ULONG epg_info_bits;
    ULONG content_id;
    ULONG content_id_expiry_date;
    ULONG group_type;
    ULONG group_id;
    ULONG group_id_expiry_date;
    UBYTE event_name[PPM_MAX_EVENT_TITLE_LEN];
    USHORT event_name_length;
    UBYTE event_description[PPM_MAX_SYNOPSIS_SIZE];
    USHORT event_description_length;
    UBYTE *event_oppv;
    ULONG event_oppv_length;
    UBYTE *event_project_specific_info;
    ULONG event_project_specific_info_length;
} PPM_API_IBSI_EVENT_INFO;

/*!
 *  @brief  IP Event Info
 */
typedef struct PPM_API_IP_EVENT_INFO
{
    uint8_t event_content;                                      /*!< Event content */
    uint8_t event_rating;                                           /*!< Event rating */
    uint8_t event_category;                                     /*!< Event category */
    uint8_t catalog_id;                                             /*!< Catalog ID */
    bool is_series;                                                 /*!< Whether series event */
    PPM_API_EVENT_CONTENT_TYPE event_content_type;  /*!< Event content type */
    PPM_API_IP_EVENT_TYPE ip_event_type;        /*!< CA PDL or ABR VOD */
    PPM_API_STREAM_DEFINITION_TYPE asset_resolution_type;   /*!< Resolution type */
    uint32_t program_id;                                        /*!< Program ID */
    uint32_t group_program_id;                              /*!< Group Program ID */
    uint32_t event_duration;                                    /*!< Event duration */
    uint32_t event_estimated_size;                          /*!< Event estimated size */
    uint32_t event_expected_size;                           /*!< Event expected size */
    uint32_t catchup_evt_start_time;                         /*!< Cacth event start time */
    PPM_API_STRING *event_synopsis;                      /*!< Event synopsis */
    PPM_API_STRING *event_name;                         /*!< Event name */
    PPM_API_STRING *oecm_url;                           /*!< OECM URL */
    PPM_API_STRING *url;                                    /*!< URL */
    PPM_API_STRING *asset_id;                           /*!< Asset ID */
    PPM_API_STRING *fecm;                               /*!< FECM */
    PPM_API_STRING *epg_info_data;                      /*!< EPG info data */
    PPM_API_STRING *ext_event_info;                      /*!< Extended event info */
    PPM_API_STRING *download_id;                      /*!< Download Id */
} PPM_API_IP_EVENT_INFO;

/*
PDL setting. Check if its configurable from user.if no than PPM-LPS agent shall
take it from Storage utill during MSP session creation
*/
/*!
 *  @brief  PPM_API_SESSION_SCHEDULER_MODE. Session could be for download or
 *          for transcode
 */
/*
typedef enum PPM_API_SESSION_SCHEDULER_MODE
{

    PPM_API_SESSION_SCHEDULER_MODE_AUTOMATIC = 0,
    PPM_API_SESSION_SCHEDULER_MODE_MANUAL =1

} PPM_API_SESSION_SCHEDULER_MODE;
*/
/*!
 *  @brief  PPM_API_DOWNLOAD_SESSION_FREQUENCY_CONFIG. frequency setting for download.
 */
/*
typedef struct PPM_API_DOWNLOAD_SESSION_FREQUENCY_CONFIG
{
    uint32_t  notification_frequency_size;
    uint32_t  min_notification_frequency_time;
    uint32_t  max_notification_frequency_time;
} PPM_API_DOWNLOAD_SESSION_FREQUENCY_CONFIG;
*/

/*!
 *  @brief  PPM_API_SESSION_SETTINGS. Session setting could be for download or
 *          for transcode
 */
/*
typedef struct PPM_API_SESSION_SETTINGS
{
    uint32_t                        max_retries;
    uint32_t                        max_active_download_sessions;
    PPM_API_SESSION_SCHEDULER_MODE  mode;
    PPM_API_DOWNLOAD_SESSION_FREQUENCY_CONFIG  config;
    uint32_t                        commit_mask;
    uint32_t                        retry_delay_after_max_retries;
    uint8_t                         retry_failed_flag;
} PPM_API_SESSION_SETTINGS;
*/

/*!
 *  @brief  This structure has various session control inforation used
 *          during session control operation [PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL].
 */

/* Session control data is used for download or transcode session control
   operations.*/
typedef struct PPM_API_SESSION_CONTROL_DATA
{
    PPM_API_SESSION_CONTROL_TYPE operation_type;/*!< Operation type*/
    union
    {
        PPM_API_SESSION_START_OPTION start_option;        /*!< Session start options*/
        PPM_API_SESSION_SUSPEND_REASON suspend_reason;    /*!< Suspend reason to be used during session pause*/
        PPM_API_SESSION_STOP_OPTION stop_option;          /*!< Destroy options to be used during session stop*/
    }data;                                                /*!< Data*/
} PPM_API_SESSION_CONTROL_DATA;

/*! Download Session config, used for download session creation.
   Xprogram Id is expected in field content_identifier of PPM_API_PARAMETER. */
typedef struct PPM_API_DOWNLOAD_SESSION_CONFIG
{
    PPM_API_SESSION_CONFIG_INFO  config_info;  /*!< Download session configuration
                                                    mask.[PPM_API_RESERVE_DISK_ON_START_FLAG or
                                                    PPM_API_IGNORE_PREV_XFER_ON_START_FLAG ]*/
    PPM_API_SESSION_START_TYPE   start_type;   /*!< session start type*/
    PPM_API_SESSION_QUEUE_OPTION queue_option; /*!< session queue options*/
    PPM_API_TIMEDATE             start_time;   /*!< Start Time in case of Scheduled Start */
} PPM_API_DOWNLOAD_SESSION_CONFIG;

/*! Transcode session config parameteres
   src_prog_id is expected in field content_identifier of PPM_API_PARAMETER*/
typedef struct _PPM_API_TRANSCODE_SESSION_CONFIG
{
    PPM_API_STRING                    dest_content_id; /*!< prog_id of booked transcode item*/
    PPM_API_SESSION_CONFIG_INFO       config_info;     /*!< check for ca viewed before starting the transcode*/
    PPM_API_SESSION_START_TYPE        start_type;      /*!< session start type*/
    PPM_API_SESSION_QUEUE_OPTION      queue_option;    /*!< session queue options*/
    PPM_API_SESSION_SCHEDULE_STRATEGY strategy;        /*!< session schedule strategy */
    PPM_API_TIMEDATE                  start_time;      /*!< Start Time in case of Scheduled Start */
    UBYTE                             profile_id;      /*!< profile of booked transcode item */
} PPM_API_TRANSCODE_SESSION_CONFIG;


/*! Transfer session config parameteres
   src_content_identifier [i.e. content identifier of transcoded item] is
   expected in field content_identifier of PPM_API_PARAMETER*/
typedef struct _PPM_API_TRANSFER_SESSION_INFO
{
    ULONG  offset;     /*!< To be used when byte range is supported. currenty, value 0 to be passed */
    USHORT context_id; /*!< Context id representing transfer context */
}PPM_API_TRANSFER_SESSION_INFO;

/*!
 *  @brief  This structure has various session information used
 *          during download or transcode or transfer session creation by PPM.
 */
/* Session config, used for session creation  */
typedef struct _PPM_API_SESSION_CONFIG
{
    PPM_API_SESSION_TYPE session_type;              /*!< Session type. Download or transcode or transfer*/
    union
    {
        PPM_API_DOWNLOAD_SESSION_CONFIG download;   /*!<Download session config*/
        PPM_API_TRANSCODE_SESSION_CONFIG transcode; /*! <Transcode session config*/
        PPM_API_TRANSFER_SESSION_INFO transfer;     /*! <Transfer session config*/
    }cfg;
}PPM_API_SESSION_CONFIG;

/*!
*  @brief  This structure has various session data information to be used
*          during download or transcode or transfer session creation by PPM.
* Below are the notification[PPM_API_SESSION_NOTIFICATION_REASON] where this PPM_API_SESSION_EXTRA_DATA shall be used
* with respective fields, for other reason session extra data is not applicable.
*
* 1. PPM_API_SESSION_STATUS_STOPPED                    : data1 carries the resons for stop [PPM_API_SESSION_STOP_REASON]
*
* 2. PPM_API_SESSION_STATUS_PROGRESS                   : data 1 carries xfer_size_kb; i.e. Net xferred content size in KB
*                                                      : data2  carries xfer_rate_kbps;i.e :Average trnasfer rate in
*                                                           kbps calculated b/w last two progress reports
*
* 3. PPM_API_SESSION_STATUS_ERROR_OCCURED              : data1 carries (PPM_API_SESSION_ERROR in case of CDL(download))
*
* 4. PPM_API_SESSION_STATUS_WAITING_FOR_RETRY          : data1 contains time interval
*
* 5. PPM_API_SESSION_STATUS_RETRY_ATTEMPT              : data1 contains retry attempt no.
*
* 6. PPM_API_SESSION_STATUS_COMPLETED                  : data1 contains reason for failure code if session has failed.
*                                                        (Failure reason to be defined in X37 (XRECORD_REASON)
*
* 7. PPM_API_SESSION_STATUS_REDIRECT_ATTEMPT           : data1 contains redirect attempt no.
* 8. PPM_API_SESSION_STATUS_DOWNLOAD_SESSIONS_DISABLED : data1 contains PPM_API_SESSION_DISABLE_REASON
* 9. PPM_API_SESSION_STATUS_TRANSCODE_SESSIONS_DISABLED: data1 contains PPM_API_SESSION_DISABLE_REASON
* 10.PPM_API_SESSION_STATUS_TRANSFER_SESSIONS_DISABLED:  data1 contains PPM_API_SESSION_DISABLE_REASON
*
*/
typedef struct _PPM_API_SESSION_EXTRA_DATA
{
    uint32_t data1; /*!< To be interprated based on various session status*/
    uint32_t data2; /*!<Applicable only for PPM_API_SESSION_STATUS_PROGRESS*/
} PPM_API_SESSION_EXTRA_DATA;

/*!
 *  @brief  Bookmark Operation type Enum
 */
typedef enum PPM_API_BOOKMARK_OPERATION_TYPE
{
    PPM_API_BOOKMARK_OPERATION_TYPE_START    = 0, /*!< Start range of enum */

    PPM_API_BOOKMARK_OPERATION_TYPE_ADD      = 1, /*!< Operation type add. */
    PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE   = 2, /*!< Operation type remove. */

    PPM_API_BOOKMARK_OPERATION_TYPE_END      = 3  /*!< Last value of enum for validation only */
} PPM_API_BOOKMARK_OPERATION_TYPE;


/*!
 *  @brief  This structure has various bookmark information used
 *          during add operation.
 */
typedef struct PPM_API_ADD_BOOKMARK_INFO
{
    PPM_API_STRING snapshot_uri;  /*!< Snapshot URI. This is maintained by CEB-H. */
    PPM_API_STRING annotation;    /*!< Annotation to be added with this bookmark. */
    uint32_t position;            /*!< Position of the playback file where this bookmark need to be associated to. */
} PPM_API_ADD_BOOKMARK_INFO;


/*!
 *  @brief  This structure has various bookmark information used
 *          during remove operation.
 */
typedef struct PPM_API_REMOVE_BOOKMARK_INFO
{
    PPM_API_STRING bookmark_identifier;  /*!< Unique bookmark identifier. This is understood by CEB-H only. */
} PPM_API_REMOVE_BOOKMARK_INFO;


/*!
 *  @brief  This structure has various bookmark information used
 *          during add or remove bookmark operation.
 */
typedef struct PPM_API_BOOKMARK_OPERATION_INFO
{
    PPM_API_BOOKMARK_OPERATION_TYPE  operation_type;  /*!< Bookmark operation type, could be add or remove. Refer #PPM_API_BOOKMARK_OPERATION_TYPE. */

    union {
        PPM_API_ADD_BOOKMARK_INFO    *add_bookmark;
        PPM_API_REMOVE_BOOKMARK_INFO *remove_bookmark;
    } operation_param;
} PPM_API_BOOKMARK_OPERATION_INFO;

/*!
 *  @brief This structure holds media url info which are required to download posters
 */
typedef struct PPM_API_MEDIA_DATA
{
    PPM_API_STRING *media_uri;
} PPM_API_MEDIA_DATA;

/*!
 *  @brief This structure holds media information which are required to download posters
 */
typedef struct PPM_API_MEDIA_INFO
{
    UBYTE num_of_media_objects;
    PPM_API_MEDIA_DATA media_data[PPM_MAX_MEDIA_LIST_SIZE];
} PPM_API_MEDIA_INFO;

/*!
 *  @brief  All paramter information provided by PPM which will be set by
 *          client to perform any planner operation.
 */

typedef struct PPM_API_PARAMETER
{
    uint32_t item_indx; /*!< Index in which the parameter to be set, will be mainly used to delete set of items, or updating properties set of items */
    PPM_API_PARAMETER_TYPE parameter_type;      /*!< type of parameter */

    union params /*!< union to keep different parameters */
    {
        unsigned char *content_identifier;              /*!< content_identifier */
        PPM_API_TARGET_TYPE target_type;                /*!< Target type */
        PPM_API_STRING target;                          /*!< Target used to specify in which device the operation to be done */
        PPM_API_STRING collection_title;                /*!< collection title */
        PPM_API_STRING lang_codes;                      /*!< language codes preference */
        PPM_API_BOOKING_TYPE booking_type;              /*!< Booking type */
        PPM_API_BOOKING_RECURRENCE booking_recurrence;  /*!< Booking recurrence type */
        PPM_API_BOOKING_STRATEGY booking_strategy;      /*!< Booking strategy. */
        PPM_API_BOOKING_PRIORITY booking_priority;      /*!< Booking priority */
        PPM_API_BOOKING_UPDATE_TYPE update_type;        /*!< Booking upgradation - rem->book, rem->ser, book->ser */
        PPM_API_CANCELLATION_TYPE cancellation_type;    /*!< Cancelling - stoping recording, deleting recording */
        PPM_API_DISK_PARTITION_TYPE disk_partition_type;/*!< Disk partion type */
        PPM_API_FETCH_TYPE fetch_type;                  /*!< what type of data needs to be fetched from server/local disk */
        PPM_API_TBR_INFO *tbr_info;                     /*!< TBR info to book Time Based recordings */
        PPM_API_SERVICE_INFO *service_info;             /*!< Service info */
        PPM_API_DVB_EVENT_INFO *dvb_event_info;         /*!< DVB Event info */
        PPM_API_IBSI_EVENT_INFO *ibsi_event_info;         /*!< DVB Event info from IBSI Dbs*/
        PPM_API_IP_EVENT_INFO *ip_event_info;           /*!< IP event info */
        PPM_API_SESSION_CONFIG *session_config;         /*!< Session configuration infomration*/
        PPM_API_SESSION_CONTROL_DATA *session_control;  /*!< Session control operation [PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL] */
        PPM_API_PURCHASE_INFO *purchase_info;           /*!< purchase info */
        PPM_API_PURCHASE_AUXILIARY_DATA *aux_data;      /*!< Purchase auxiliary data, for head end purchase */
        PPM_API_BOOKMARK_OPERATION_INFO *bookmark_info; /*!< bookmark info */
        PPM_API_MEDIA_INFO *media_info;                 /*!< Media info */
        PPM_API_TIMEDATE final_expiration_date;         /*!< Final Expiry date */
        PPM_API_TIMEDATE start_guard_time;              /*!< Derived from PPS Spec., start guard time for single/collection of recording events, not applicable for XTV */
        PPM_API_TIMEDATE end_guard_time;                /*!< Derived from PPS Spec., end guard time for single/collection of recording events, not applicable for XTV */
        uint32_t last_viewed_position;                  /*!< Last viewed position */
        uint32_t group_id;                              /*!< series/push id, will be decided based on booking type or cancellation type */
        uint32_t folder_id;                             /*!< Folder ID */
        uint32_t max_collection_events;                 /*!< Maximum number of events stored onto the disk for collection */
        uint32_t link_episode_type;                     /*!< Derived from PPS-API Spec. only for recurrence booking (not support in XTV) */
        uint32_t link_channel_type;                     /*!< Derived from PPS-API Spec. only for series/show type of recurrence booking (not support in XTV) */
        uint32_t user_profile_id;                       /*!< Derived from PPS-API Spec. The user profile that initiated the request (not support in XTV) */
        /*transcode_id is depricated beacause instead of using the transcode_id,
        now onwards using the transcode content identifier as content_identifier*/
        uint32_t transcode_id;                          /*!< Transcode Id. Used to identify individual transcode item. */
        uint32_t queue_pos;                             /*!< To Change the queue position in MSP */
        bool lock;                                      /*!< Lock/unlock the planner item */
        bool keep;                                      /*!< Enable/Disable Keep flag */
        bool copy_flag;                                 /*!< Copy flag */
        bool auto_delete_option;                        /*!< Auto deletion options */
        bool save_from_rb_option;                       /*!< Save from Review Buffer */
        bool ignore_conflict;                           /*!< To ignore the conflict and book */
        bool viewed_status;                             /*!< Content is viewd or not */
        bool progressive_playback_option;               /*!< progressive playback is allowed or not */
        bool is_autotune;                               /*!< To set Auto Tune reminder */
        bool is_reminder_accepted;                      /*!< To set that reminder has been accepted */
    }params; /*!< union to keep different parameters */
} PPM_API_PARAMETER;

typedef struct 
{
    PPM_API_PARAMETER                       *ppm_params;     /* request param as array */
    uint32_t                                count;           /* number of params (array size) */
} PPM_API_MULTI_REQUEST_PARAMS;

/*!
 *  @brief Event notification info passed to client in update listener
 */

typedef struct PPM_API_UPDATE_NOTIFICATION_INFO
{
    PPM_API_UPDATE_NOTIFICATION_TYPE event_notification_type; /*!< Update Event notification type */
    ULONG extra_data[1]; /*!< extra data - transcode_id will be propagated for transcode notifications */

    union                                                     /*!< union info to hold booking type and property changed info */
    {
        struct {
            PPM_API_BOOKING_TYPE type;
            PPM_API_BOOKING_RECURRENCE recurrence;
            PPM_API_BOOKING_STRATEGY strategy;
        }booking_type;/*!< To be used incase of added and cancelled */
        PPM_API_PROPERTY_CHANGED property_changed; /*!< To be used in case updated */
    }data;/*!< union info to hold booking type and property changed info */
} PPM_API_UPDATE_NOTIFICATION_INFO;

/*! @} */


/*!
 *  @ingroup PPM_API_NOTIFICATION_PAYLOAD
 *  @{
 */

/*!
 *  @brief  This enumerates the various notification types
 *          provided by PPM
 */

typedef enum PPM_API_NOTIFICATION_TYPE
{
    PPM_API_NOTIFICATION_TYPE_START          = 0, /*!< Is used as lower limit to check request validity.*/

    PPM_API_NOTIFICATION_TYPE_REMINDER       = 1, /*! Reminder related notification in PPM_API_NOTIFICATION_PAYLOAD*/
    PPM_API_NOTIFICATION_TYPE_RECORD         = 2, /*! Record related notification in PPM_API_NOTIFICATION_PAYLOAD*/
    PPM_API_NOTIFICATION_TYPE_UPDATE         = 3, /*! Planner Update related notification in PPM_API_NOTIFICATION_PAYLOAD*/
    PPM_API_NOTIFICATION_TYPE_SESSION_STATUS = 4, /*! Session status related notification in PPM_API_NOTIFICATION_PAYLOAD*/

    PPM_API_NOTIFICATION_TYPE_END = 5             /*!< Is used as upper limit to check request validity. */
} PPM_API_NOTIFICATION_TYPE;

/*!
 *  @brief  Payload associated with the reminder event
 */
typedef struct PPM_API_REMINDER_PAYLOAD
{
    unsigned char                      *content_identifier;     /*!<Content Identifier */
    PPM_API_REMINDER_NOTIFICATION_TYPE rem_notification_type;   /*!<Reminder notification type */
} PPM_API_REMINDER_PAYLOAD;

/*!
 *  @brief  Payload associated with the record event
 */
typedef struct PPM_API_RECORD_PAYLOAD
{
    unsigned char                    *content_identifier;   /*!<Content Identifier */
    PPM_API_RECORD_NOTIFICATION_TYPE rec_notification_type; /*!<Record notification type */
    PPM_API_RECORD_REASON            rec_reason;            /*!<Record reason */
} PPM_API_RECORD_PAYLOAD;

/*!
 *  @brief  Payload associated with the update event
 */
typedef struct PPM_API_UPDATE_PAYLOAD
{
    unsigned char                    *content_identifier;       /*!<Content Identifier */
    PPM_API_UPDATE_NOTIFICATION_INFO *event_notification_info;  /*!<Plannner update type & info */
} PPM_API_UPDATE_PAYLOAD;


/*!
 *  @brief  This enumerates the various download/trancode session notification reason
 *          provided by PPM
 */

typedef enum PPM_API_SESSION_NOTIFICATION_REASON
{
    PPM_API_SESSION_STATUS_NONE    = 0,            /*!< Is used as lower limit for notification reason validity.*/

    PPM_API_SESSION_STATUS_PENDING = 1,            /*!< Download/transcode session is either queued or scheduled */
    PPM_API_SESSION_STATUS_STARTED = 2,            /*!< Download/transcode session started */
    PPM_API_SESSION_STATUS_STOPPED = 3,            /*!< Download/transcode session stopped -- Also check reason for stopping */
    PPM_API_SESSION_STATUS_PROGRESS = 4,           /*!< Download progress update -- KBytes xferred. Curr xfer rate in Kbps */
    PPM_API_SESSION_STATUS_ERROR_OCCURED = 5,      /*!< Error occured in download/transcode session */
    PPM_API_SESSION_STATUS_WAITING_FOR_RETRY = 6,  /*!< Notifies client that download/transcode session is currently waiting prior to retry */
    PPM_API_SESSION_STATUS_RETRY_ATTEMPT = 7,      /*!< Notifies client that retry is attempted */
    PPM_API_SESSION_STATUS_COMPLETED = 8,          /*!< Download/transcode transfer Completed. */
    PPM_API_SESSION_STATUS_DESTROYED = 9,          /*!< Download/transcode Session is destroyed. Payload (data) is NULL */
    PPM_API_SESSION_STATUS_REDIRECT_ATTEMPT = 10,  /*!< Notifies client that download/transcode session is getting started with redirected URL
                                                        Payload (data) contains redirect attempt no. */
    PPM_API_SESSION_READY_FOR_PLAYBACK = 11,       /*!< Notification for redy for playback and download complete*/

    /* Identifier is always 0 (INVALID_HANDLE_VALUE) for non
    download/transcode/transfer session specific notifications */
    PPM_API_SESSION_STATUS_DOWNLOAD_SESSIONS_DISABLED = 50, /*!< MSP downloads disabled */
                                                            /*!< Payload (data) contains MSP_DISABLE_REASON */
    PPM_API_SESSION_STATUS_DOWNLOAD_SESSIONS_ENABLED  = 51, /*!< MSP downloads enabled */
                                                            /*!< Payload (data) is NULL */
    PPM_API_SESSION_STATUS_TRANSCODE_SESSIONS_DISABLED = 52,/*! Transcode sessions disabled */
                                                            /*! Payload (data) contains MSP_DISABLE_REASON */
    PPM_API_SESSION_STATUS_TRANSCODE_SESSIONS_ENABLED = 53, /*! Transcode sessions enabled */
                                                            /*! Payload (data) is NULL */
    PPM_API_SESSION_STATUS_TRANSFER_SESSIONS_DISABLED = 54, /*! Transfer  sessions disabled */
                                                            /*! Payload (data) contains MSP_DISABLE_REASON */
    PPM_API_SESSION_STATUS_TRANSFER_SESSIONS_ENABLED = 55,  /*! Transfer sessions enabled*/
    PPM_API_SESSION_STATUS_END             /*!< Is used as upper limit for notification reason validity.*/
} PPM_API_SESSION_NOTIFICATION_REASON;

/*!
 *  @brief  This enumerates the various download/trancode/transfer session
    disable reason provided by PPM
 */
typedef enum _PPM_API_SESSION_DISABLE_REASON
{

    PPM_API_SESSION_DISABLE_REASON_INVALID = 0,                         /*! Invalid Reason  */
    PPM_API_SESSION_DISABLE_REASON_UNEXPECTED_ERR = 1,                  /*! Disabled owing to unexpected errors
                                                                            such as low memory etc.  */
    PPM_API_SESSION_DISABLE_REASON_USER_REQUEST = 2,                    /*! Disabled by user. Disabling downloads by user is not persistent in MSP,
                                                                            if required then peristence needs to be handled from client side. */
    PPM_API_SESSION_DISABLE_REASON_SMART_CARD_NOT_READY = 3,            /*! Smart card failure/not ready/removed  */
    PPM_API_SESSION_DISABLE_REASON_SESSION_ERROR = 4,                   /*! Can occur if we have multiple servers set to FALSE  */
    PPM_API_SESSION_DISABLE_REASON_DISK_CONFLICT = 5,                   /*! Triggered by RCM  */
    PPM_API_SESSION_DISABLE_REASON_IP_NW_UNAVAILABLE = 6,               /*! IP N/W unavailable */
    PPM_API_SESSION_DISABLE_REASON_INIT_FAILED = 7,                     /*! Initialisation failed  */
    PPM_API_SESSION_DISABLE_REASON_NOT_ENTITLED_XTV = 8,                /*! Not entitled to XTV services  */
    PPM_API_SESSION_DISABLE_REASON_NOT_ENTITLED_PDL  = 9,               /*! Not entitled to PDL services  */
    PPM_API_SESSION_DISABLE_REASON_TIME_UNAVAILABLE = 10,               /*! Time not available yet  */
    PPM_API_SESSION_DISABLE_REASON_NOT_IN_PVR_MODE = 11,                /*! Added for DVRLite. Device removed or not connected */
    PPM_API_SESSION_DISABLE_REASON_NOT_ENTITLED_SIDELOADING = 12,       /*! sideloading(transcoding) Feature disabled .*/
    PPM_API_SESSION_DISABLE_REASON_SMART_CARD_NOT_PAIRED= 13,           /*! Smart card not paired  */
    PPM_API_SESSION_DISABLE_REASON_DRM_IDENTITY_EXPIRED = 14,           /*! DRM identity Expired  */
    PPM_API_SESSION_DISABLE_REASON_DRM_IDENTITY_RENEWAL_FAILED = 15,    /*! DRM agent unable to renew the Identity .*/
    PPM_API_SESSION_DISABLE_REASON_DRM_SERVER_TIMEDOUT = 16 ,           /*! DRM server timedout for renewing identity .*/
    PPM_API_SESSION_DISABLE_REASON_DRM_SERVER_COMMUNICATION_FAILED = 17 /*! Failed to communicate with DRM server .*/
} PPM_API_SESSION_DISABLE_REASON;

/*!
 *  @brief  This enumerates the various extra infromation given in PPM response
 *          callback.
 */
typedef enum _PPM_API_RESPONSE_EXTRA_INFO_TYPE
{

    PPM_API_RESPONSE_EXTRA_INFO_TYPE_NONE = 0,                      /*!< Is used as lower limit for notification reason validity.*/
    PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER = 1,    /*!< Destination identifier from booking request */
    PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK = 2,                  /*!< Conflict mask for booking request, mask contains conflict
                                                                         mask, if any, after checking for booking conflict with URCM*/
    PPM_API_RESPONSE_EXTRA_INFO_TYPE_DISK_DETAILS = 3,              /*!< Disk details like used/free/booked size */
    PPM_API_RESPONSE_EXTRA_INFO_TYPE_END
} PPM_API_RESPONSE_EXTRA_INFO_TYPE;

/*! @} */

/*!
 *  @ingroup PPM_API_NOTIFICATION_PAYLOAD
 *  @{
 */
/*!
 *  @brief  Payload associated with the session status event
  ! Payload (reason) contains reason for failure code
     if download session has failed. (Failure reason to be
     defined in PPM record reason (PPM_API_RECORD_REASON)
  !(data) This section has various session data information to be used
*          during download or transcode or transfer session creation by PPM
 */
typedef struct PPM_API_SESSION_STATUS_PAYLOAD
{
    unsigned char                       *content_identifier;   /*!< content_identifier */
    uint32_t                             identifier;           /*!< Download Session handle [0 in case of non session specific notifications] */
    PPM_API_SESSION_TYPE                 session_type;         /*!< Session type*/
    PPM_API_SESSION_NOTIFICATION_REASON  reason;               /*!< Download/transcode session status */
    PPM_API_SESSION_ERROR                last_error;           /*!< The last session error reported */
    PPM_API_SESSION_EXTRA_DATA           data;                 /*!< This is extra data applicable only for
                                                                    some specific PPM_API_SESSION_NOTIFICATION_REASON.*/
} PPM_API_SESSION_STATUS_PAYLOAD;

/*!
 *  @brief  Structure contains the notification type and the
 *          associated payload
 */
typedef struct _PPM_API_NOTIFICATION_PAYLOAD
{
    PPM_API_NOTIFICATION_TYPE type;                    /*!<Based on PPM_API_NOTIFICATION_TYPE payload needs to be referred*/
    union
    {
        PPM_API_UPDATE_PAYLOAD update_payload;              /*!< if type is PPM_API_NOTIFICATION_TYPE_UPDATE*/
        PPM_API_RECORD_PAYLOAD rec_payload;                 /*!< if type is PPM_API_NOTIFICATION_TYPE_RECORD*/
        PPM_API_REMINDER_PAYLOAD rem_payload;               /*!< if type is PPM_API_NOTIFICATION_TYPE_REMINDER*/
        PPM_API_SESSION_STATUS_PAYLOAD session_payload;     /*!< if type is PPM_API_NOTIFICATION_TYPE_SESSION_STATUS*/
    } payload;                                              /*!< Payload*/
} PPM_API_NOTIFICATION_PAYLOAD;

/*!
 *  @brief  Structure contains disk details
 *  Now has only space details in duration, and can be extended.
 */
typedef struct _PPM_API_DISK_DETAILS
{
    long long free_duration;   /*! < left duration for booking in secs */
    long long total_duration;  /*! < complete quota size in duraion of secs */
    long long booked_duration; /*! < the existing bookings which is going to occupy in secs.This also contains current recordings event duration */
    long long used_duration; /*! < the duration which is already used/recorded */
} PPM_API_DISK_DETAILS;

/*!
 *  @brief  Structure contains extra data related to PPM execute
 *          response.
 */
typedef struct _PPM_API_RESPONSE_EXTRA_INFO
{
    PPM_API_RESPONSE_EXTRA_INFO_TYPE    type;                       /*!< Extra information type in response */
    union
    {
        unsigned char           *dest_identifier;                   /*!< Destination identifier formed as resultant from booking request */
        uint32_t                conflict_mask;                      /*!< Conflict mask for booking request*/
        PPM_API_DISK_DETAILS    disk_details;                       /*!< Dik details for get disk data request*/
    } info;
} PPM_API_RESPONSE_EXTRA_INFO;

/*! @} */

/*!
 *  @ingroup ppm_api_listeners
 *  @{
 */

/*!
 * PPM_API_NOTIFICATION_LISTENER
 *
 * @brief Callback function called for notifying the booking update, reminder events,record events
 *        and download status event reletaed notification
 *
 * @param[in] payload - payload for PPM notification listener.
 */

typedef PPM_API_STATUS (*PPM_API_NOTIFICATION_LISTENER)(
                PPM_API_NOTIFICATION_PAYLOAD  *payload);
/*! @} */


/*!
 *  @ingroup ppm_api_listeners
 *  @{
 */

/*!
 * PPM_API_EXECUTION_RESPONSE_LISTENER
 *
 * @brief Callback function called for notifying the execution response status
 *
 * @param[in] request_handle - Request handle passed in execute request
 * @param[in] user_tag -  User tag passed by client in PPM_API_ExecuteRequest
 * @param[in] request_status - execution request status.
 * @param[in] extra_info - extra data related to response.
 */

typedef PPM_API_STATUS (*PPM_API_EXECUTION_RESPONSE_LISTENER)(
                            PPM_API_REQUEST_HANDLE          request_handle,
                            PPM_API_USER_TAG                user_tag,
                            PPM_API_REQUEST_STATUS          request_status,
                            PPM_API_RESPONSE_EXTRA_INFO    *extra_info);

/*! @} */



/*!
 *  @ingroup ppm_middleware_interface
 *  @{
 */

/******************************************************************************
 *  Function Name : PPM_Init
 *****************************************************************************/
/*!
 * PPM_Init
 * @brief
 * creates all the resources like PPM task, PPM queue, semaphores required for PPM Component.
 * This should be called only by Middleware. This function should not be called by PPM clients.
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK      PPM_Init() is successful
 * @retval PPM_API_STATUS#PPM_API_STATUS_RESOURCE_CREATION_FAILED  PPM_Init() is failed
 */

PPM_API_STATUS PPM_Init(void);

/*! @} */


/*!
 *  @ingroup ppm_api_functions
 *  @{
 */

/******************************************************************************
 *  Function Name : PPM_API_Init
 *****************************************************************************/
/*!
 * PPM_API_Init
 * @brief
 * Initialize PPM Component interfaces.
 * This should be called before any call made to the PPM Component.
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK      on success
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK  on failure
 */

PPM_API_STATUS PPM_API_Init(void);


/******************************************************************************
 *  Function Name : PPM_API_Terminate
 *****************************************************************************/
/*!
 * PPM_API_Terminate
 * @brief
 * This interface will terminate the PPM interface.
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK      PPM_API_Terminate is successful
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK  PPM_API_Terminate is failed
 */

PPM_API_STATUS PPM_API_Terminate(void);


/******************************************************************************
 *  Function Name : PPM_API_RegisterClient
 *****************************************************************************/
/*!
 * PPM_API_RegisterClient
 * @brief
 * This is Registration of Client with PPM library. Before making any PPM request client must register.
 * And the registered handle should be passed to all the PPM request.
 *
 * @param[in] client_name Name of the client only used for debugging purposes
 * @param[out] client_handle The registered Client handle will be returned from PPM as output parameter
 *
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK     if PPM_API_RegisterClient is successful.
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK if PPM_API_RegisterClient is Failed
 */

PPM_API_STATUS PPM_API_RegisterClient(
                            const char *client_name,
                            PPM_API_CLIENT_HANDLE *client_handle);


/******************************************************************************
 *  Function Name : PPM_API_UnRegisterClient
 *****************************************************************************/
/*!
 * PPM_API_UnRegisterClient
 * @brief
 * This is DeRegisteration of Client with  PPM library.
 *
 * @param[in] client_handle The registered Client handle should be passed.
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK     if PPM_API_UnRegisterClient is successful.
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK if PPM_API_UnRegisterClient is Failed
 */

PPM_API_STATUS PPM_API_UnRegisterClient(PPM_API_CLIENT_HANDLE client_handle);


/******************************************************************************
 *  Function Name : PPM_API_CreateRequest
 *****************************************************************************/
/*!
 * PPM_API_CreateRequest
 * @brief
 * Creating the request with the type of operation client is going to perform, this
 * function will give a request handle, using that handle client has to set params and
 * execute the request.
 *
 * @param[in] client_handle The registered Client handle should be passed.
 * @param[in] request_operation_type what operation clients wants to perform.
 * @param[in] request_handle - Handle created for the request.
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK     if PPM_API_CreateRequest is successful.
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK if PPM_API_CreateRequest is Failed
 */

PPM_API_STATUS PPM_API_CreateRequest(
                            PPM_API_CLIENT_HANDLE            client_handle,
                            PPM_API_REQUEST_OPERATION_TYPE  request_operation_type,
                            PPM_API_REQUEST_HANDLE          *request_handle);


/******************************************************************************
 *  Function Name : PPM_API_SetParameters
 *****************************************************************************/
/*!
 * PPM_API_SetParameters
 * @brief To set all the parameters needed to execute the request.
 *
 * @param[in] request_handle - request handle got during PPM_API_CreateRequest
 * @param[in] no_of_params - no of parametes being set.
 * @param[in] params - list of params info.
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK     PPM_API_SetParameters is successful
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK PPM_API_SetParameters is failed
 */

PPM_API_STATUS PPM_API_SetParameters(
                            PPM_API_REQUEST_HANDLE      request_handle,
                            uint32_t            no_of_params,
                            PPM_API_PARAMETER   *params);


/******************************************************************************
 *  Function Name : PPM_API_ExecuteRequest
 *****************************************************************************/
/*!
 * PPM_API_ExecuteRequest
 *
 * @brief
 * Following steps to to be done to execute the request.
 * 1) User has to create the request using #PPM_API_CreateRequest
 * 2) Set All the parameters needed to execute the request using #PPM_API_SetParameters.
 * 3) Execute the request using this interface.
 *
 * @param[in] request_handle - request handle got during PPM_API_CreateRequest
 * @param[in] user_tag - user tag which will be given back in the execution response listener.
 * @param[in] exe_listener - execution response listener which will be called by PPM once execution
 *            is done.
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK     PPM_API_ExecuteRequest() is successful
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK PPM_API_ExecuteRequest() is failed
 */

PPM_API_STATUS PPM_API_ExecuteRequest(
                            PPM_API_REQUEST_HANDLE              request_handle,
                            PPM_API_USER_TAG                    user_tag,
                            PPM_API_EXECUTION_RESPONSE_LISTENER exe_listener);

/******************************************************************************
 *  Function Name : PPM_API_DestroyRequest
 *****************************************************************************/
/*!
 * PPM_API_DestroyRequest
 *
 * @brief
 * 1) Destroys created/executed request.
 * 2) Client can not destroy the request During the execution
 * 3) Releases all the resources associated with the request_handle internally by PPM.
 * 4) Destroying the request_handle will not do anything with conflict handle.
 *
 * @param[in] request_handle - request handle which client got in #PPM_API_CreateRequest
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK - if request is cancelled successfully.
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK - if cancellation is failed, because if the request
 *         is not yet performed or if a request handle is invalid.
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_ALLOWED_DURING_EXECUTION - if execution is in progress
 *         destroying is not possible.
 */

PPM_API_STATUS PPM_API_DestroyRequest( PPM_API_REQUEST_HANDLE request_handle);



/******************************************************************************
 *  Function Name : PPM_API_RegisterUpdateListener
 *****************************************************************************/
/*!
 * PPM_API_RegisterUpdateListener
 *
 * @brief
 * Register a listener which will be called for notifying the booking updations like
 * booking added, cancelled, updated.
 *
 * @param[in] client_handle - Handle of the client.
 * @param[in] ppm_listener - PPM Listener function to be called for notifying the
 *                           updations, reminder, and record events from planner
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK on success,
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK on failure.
 */

PPM_API_STATUS PPM_API_RegisterNotificationListener(PPM_API_CLIENT_HANDLE client_handle, PPM_API_NOTIFICATION_LISTENER ppm_listener);

/******************************************************************************
 *  Function Name : PPM_API_PostExtEvent
 *****************************************************************************/
/*!
 * PPM_API_PostExtEvent
 *
 * @brief
 * 1) Map external event to a PPM internal event.
 * 2) Post event to PPM queue.
 *
 * @param[in] event     - External event that is to be posted to PPM task.
 * @param[in] payload   - Payload for the event.
 * @param[in] pl_length - Payload length.
 *
 * @retval PPM_API_STATUS#PPM_API_STATUS_OK - if event is posted successfully to PPM task.
 * @retval PPM_API_STATUS#PPM_API_STATUS_NOT_OK - if event is unknow / event posting failed.
 */

PPM_API_STATUS PPM_API_PostExtEvent(
                            uint32_t                            event,
                            const void                         *payload,
                            uint32_t                            pl_length);

/*! @} */


/*!
 *  @ingroup How_To_Use_Example
 *  @{
 */

/*
*
@Example code to Add Booking
@code
Test_AddBooking()
{
    PPM_API_CLIENT_HANDLE client_handle;
    PPM_API_REQUEST_HANDLE request_handle;
    unsigned char* content_identifier;
    PPM_API_PARAMETER params[3];

    //Initialise the PPM component

    PPM_API_Init();
    PPM_API_RegisterClient( "test", &client_handle);
    RCM_API_RegisterConflictListener(client_handle, 0, Test_ConflictResolver);

    PPM_API_CreateRequest(client_handle, PPM_API_REQUEST_OPERATION_TYPE_ADD, &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[0].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    content_identifier = ; // Set the content identifier

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[1].content_identifier = content_identifier;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[2].params.booking_type = PPM_API_BOOKING_TYPE_RECORD;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
    params[3].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[4].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    PPM_API_SetParameters(request_handle, 3, &params);

    PPM_API_ExecuteRequest(request_handle, 0, Test_ExecutionResponseListener);
}

Test_ExecutionResponseListener(
                            PPM_API_REQUEST_HANDLE  request_handle,
                            PPM_API_USER_TAG        user_tag,
                            PPM_API_STATUS  status)
{
    if(status == PPM_API_STATUS_OK)
    {
        //Booking succeeded
    }
    else
    {
        //Booking failed because of some reason
    }
}
@endcode

*/
/*! @} */


/*!
 *  @ingroup How_To_Use_Example
 *  @{
 */

/*

Test_ExecutionResponseListener(
                            PPM_API_REQUEST_HANDLE  request_handle,
                            PPM_API_USER_TAG        user_tag,
                            PPM_API_STATUS  status)
{
    if(status == PPM_API_STATUS_OK)
    {
        //Booking succeeded
    }
    else
    {
        //Booking failed because of some reason
    }
}

*/

/*! @} */

#ifdef __cplusplus
}
#endif

#endif /* !__INC_API_PPM__ */

