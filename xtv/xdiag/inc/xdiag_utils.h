/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : XDIAG
*  File Name           : xdiag_utils.h
*  Author              : Sahana Vadwa
*  Creation Date       :
*
*  Description         : Utility Functions for XDIAG
*
******************************************************************************/
#ifndef __XDIAG_UTILS_H__
#define __XDIAG_UTILS_H__

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "x37_ctlg.h"
#include "x37_common.h"
#include "x37_psched.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XDIAG_REASON_MAX_LENGTH                             256

/*Event Types*/
#define XDIAG_EPG_SCHEDULE_RECORD                       "EPG Schedule Recording"
#define XDIAG_RECURRING_BOOKING                             "Recurring Booking"
#define XDIAG_XPUSH_BOOKING                                 "XPUSH Recording"
#define XDIAG_PDL_DWNLD                                     "PDL Download"
#define XDIAG_REM_BOOKING                               "Reminder"
#define XDIAG_SERIES_BOOKING                                "Series"
#define XDIAG_PROMO_BOOKING                                 "Promotional"

/*Download Status*/
#define XDIAG_NOT_STARTED                               "NotStarted"
#define XDIAG_DOWNLOADING                               "Downloading"
#define XDIAG_COMPLETED                                 "Completed"
#define XDIAG_NOT_COMPLETE                              "NotComplete"
#define XDIAG_FAILED                                    "Failed"


/*Quota Types*/
#define XDIAG_XQUOTA_ID_DEFAULT                         "XQUOTA_ID_DEFAULT"
#define XDIAG_XQUOTA_ID_USER                                "XQUOTA_ID_USER"
#define XDIAG_XQUOTA_ID_NETWORK                         "XQUOTA_ID_NETWORK"
#define XDIAG_XQUOTA_ID_UNASSIGNED                      "XQUOTA_ID_UNASSIGNED"


/*******************************************************************************/

typedef enum _XDIAG_REASON_E
{
       XDIAG_ERR_REASON_OK                     =0, /*!< @brief No problems were encountered with the recording */
    XDIAG_ERR_REASON_REQUESTED              =1, /*!< @brief When the viewer stops recording during the recording process.*/
    XDIAG_ERR_REASON_RESTARTED =2, /*!< @brief Recording restarted after recording toggle, i.e. a recording of an event started, stopped, and restarted. */
    XDIAG_ERR_REASON_TIME_PASSED                =3, /*!< @brief STB was off when the program was broadcast (i.e., the start time in the
                                                          database is in the past, or the booked program ended before the PSC attempted to
                                                          start recording the program).*/
    XDIAG_ERR_REASON_NO_DISK                    =4, /*!< @brief No disk space available.*/
    XDIAG_ERR_REASON_RESERVED_1 =5, /* reserved value*/
    XDIAG_ERR_REASON_RECORD_NEVER_ENDED         =6, /*!< @brief Power off or crash in midst of recording, recovery process not initiated. */
    XDIAG_ERR_REASON_RESERVED_2 =7, /* reserved value*/
    XDIAG_ERR_REASON_PFR_FAILURE = 8, /*!< @brief Power off or crash in midst of recording, recovery process failed.*/
    XDIAG_ERR_REASON_TIMEOUT                    =9, /*!< @brief Notifications from the TV Core never arrived to stop a recording.*/
    XDIAG_ERR_REASON_TUNER_NOT_RELEASED         =10,/*!< @brief Failed to release the tuner during retry. This failure causes the recording
                                                              not to start as expected. */
    XDIAG_ERR_REASON_PFR_SUCCESS =11, /*!< @brief Power off or crash in midst of recording, recovery process finished successfuly. */
    XDIAG_ERR_UNREALIZE_FAIL                    =12, /*!< @brief Failed to unrealize the previously used hardware path. */
    XDIAG_ERR_REALIZE_FAIL                  =13,  /*!< @brief Pipe realize failure (OpenTV returned error). */
    XDIAG_ERR_SVL_FAIL                      =14,  /*!< @brief Failed to retrieve SVL handle (OpenTV returned error). */
    XDIAG_ERR_SVL_INDEX_FAIL                    =15,  /*!< @brief Failed to retrieve SVL index using channel key (OpenTV returned error). */
    XDIAG_ERR_CURRENT_EVENT_IS_LATER            =16,/*!< @brief The currently broadcast program is scheduled after the program that was
                                                          requested to record. Therefore the program that was requested to record was missed. */
    XDIAG_WARN_REASON_CA_NORUN = 17, /*!< @brief The content could not be run due to CA error */
    XDIAG_WARN_REASON_CA_STOPPED = 18, /*!< @brief The content was stopped due to CA error */
    XDIAG_ERR_REASON_FILE_ERROR = 19, /*!< @brief The recorded file was faulty */
    XDIAG_WARN_REASON_WRONG_TIMING          =20,/*!< @brief Recording was booked after the scheduled start time, i.e. the viewer booked a current event.*/
    XDIAG_WARN_REASON_TUNE_FAILED               =21, /*!< @brief Failed to tune due to "no signal" from the TV Core. */
    XDIAG_WARN_REASON_SERVICE_FAILED            =22,   /*!< @brief Failed to retrieve SDT handle (OpenTV returned error). */
    XDIAG_ERR_REASON_MW_SHUTDOWN                     =23,      /* !< @brief Failed because of XTV Shutdown */
    XDIAG_WARN_REASON_RECORD_FAILED             =24,    /*!< @brief Streaming on an xconnection has stopped due to an unknown reason. */
    XDIAG_WARN_REASON_PROGRAM_FAILED            =25,       /*!< @brief Failed to tune for reason other than "no signal" from the TV Core. */
    XDIAG_WARN_REASON_STREAM_FAILED             =26,   /*!< @brief Failed to retrieve one of the essential streams. */
    XDIAG_WARN_REASON_CONFLICT_USER_REQUEST = 27,   /*!< @brief The user requested to cancel this program through an interactive conflict session. */
    XDIAG_WARN_REASON_RECORD_STOPPED            =28,/*!< @brief Recording was stopped unexpectedly by the TV Core, and no other reason is supplied. */
    XDIAG_WARN_REASON_CA_NEED_CARD          =29,  /*!< @brief The card was not inserted in the STB when starting to record.  */
    XDIAG_WARN_REASON_CA_NO_ALLOW               =30,  /*!< @brief The XTV subscription was not set in the card when starting to record. */
    XDIAG_WARN_REASON_CA_UNKNOWN                =31, /*!< @brief An unknown conditional access error occurred. */
    XDIAG_ERR_REASON_SYSTEM_SIGNAL_LOSS =32, /*!< @brief Loss of signal due to an intentional "take-over" by the system (e.g. PIP acquisition in DTV).*/
    XDIAG_WARN_REASON_CONFLICT =33, /*!< @brief Conflicts with other programs (e.g. linked program).*/
    XDIAG_WARN_REASON_CONFLICT_SCHEDULE_CHANGE =34,/*!< @brief Conflicts with another program due to schedule changes.*/
    XDIAG_WARN_REASON_SERVICE_NON_AVAILABLE =35, /*!< @brief Service unknown*/
    XDIAG_ERR_FILE_LOST =36, /*!< @brief The file was not found during the cleanup process at boot time. */
    XDIAG_ERR_FILE_CHOP =37, /*!< @brief The chop & save action failed for this program. */
    XDIAG_ERR_REASON_UNSUPPORTED_STREAM_TYPE = 38, /*!< @brief The program is broadcast using a streaming type that is not supported by the STB (e.g. HD channels on a non-HD STB).  */
    XDIAG_ERR_REASON_DISK_CHECK = 39,   /*!< @brief The recording was stopped due to a disk test asked by the viewer */
    XDIAG_ERR_REASON_UNKNOWN =40, /*!< @brief unknown error reason */
    XDIAG_WARN_REASON_UNKNOWN = 41, /*!< @brief unknown warning reason */
    XDIAG_WARN_REASON_WRONG_TIER_TABLE = 42, /*!< @brief There was no valid tier table in the STB at the event record time (DLA only). */
    XDIAG_WARN_REASON_CA_NO_PERMISSIONS = 43, /*!< @brief FECM Available but not authorized; No purchase options from FECM bundle */
    XDIAG_ERR_REASON_WRONG_CONTENT_GROUP = 44, /*!< @brief The event is not part of its signup group any more */
    XDIAG_ERR_REASON_DISAPPEARED = 45, /*!< @brief The event has been marked as disappeared */
    XDIAG_ERR_VOD_401_UNAUTHORIZED = 46, /*!< @brief VOD RTSP ERR 401 RTSP Setup not authorized. */
    XDIAG_ERR_VOD_402_PAYMENT_REQUIRED = 47,  /*!< @brief VOD RTSP ERR 402. */
    XDIAG_ERR_VOD_404_NOT_FOUND = 48,     /*!< @brief VOD RTSP ERR 404 content not found; therefore, there is nothing playable.
                                               This probably means that the primary asset (or the trailer) cannot be located. */
    XDIAG_ERR_VOD_414_URI_TOO_LONG = 49,  /*!< @brief VOD RTSP ERR 414 (Requested URI too large) – In current implementation,
                                                this error code denotes any error with the Delivery-uri. */
    XDIAG_ERR_VOD_451_INVALID_PARAMETER = 50, /*!< @brief VOD RTSP ERR 451 (Invalid parameter) e.g., invalid Client. */
    XDIAG_ERR_VOD_453_NO_BANDWIDTH = 51,  /*!< @brief VOD RTSP ERR 453 Not enough bandwidth. */
    XDIAG_ERR_VOD_457_INVALID_RANGE = 52,   /*!< @brief VOD RTSP ERR 457. */
    XDIAG_ERR_VOD_462_DESTINATION_UNREACH = 53, /*!< @brief VOD RTSP ERR 462 Destination unreachable. */
    XDIAG_ERR_VOD_UNEXPECTED_CLIENT_ERROR = 54,  /*!< @brief Any other error returned by SRM. */
    XDIAG_ERR_VOD_500_INTERNAL_SERVER_ERROR = 55, /*!< @brief VOD RTSP ERR 500. */
    XDIAG_ERR_VOD_501_NOT_IMPLEMENTED = 56,  /*!< @brief VOD RTSP ERR 501. */
    XDIAG_ERR_VOD_502_BAD_GATEWAY = 57, /*!< @brief VOD RTSP ERR 502. */
    XDIAG_ERR_VOD_503_SERVICE_UNAVAILABLE = 58,  /*!< @brief VOD RTSP ERR 503. */
    XDIAG_ERR_VOD_504_GATEWAY_TIMEOUT = 59,  /*!< @brief VOD RTSP ERR 504. */
    XDIAG_ERR_VOD_505_RTSP_VERSION_NOT_SUPPORT = 60, /*!< @brief VOD RTSP ERR 505. */
    XDIAG_ERR_VOD_551_OPTION_NOT_SUPPORT = 61,  /*!< @brief VOD RTSP ERR 551. */
    XDIAG_ERR_VOD_UNEXPECTED_SERVER_ERROR = 62, /*!< @brief Any other VOD server error. */
    XDIAG_ERR_VOD_2401_TICKET_EXPIRED = 63,  /*!< @brief VOD RTSP ERR 2401. The VOD playback session has reached the time limit
                                                   defined by broadcaster. This is a warning that session teardown is imminent. However,
                                                   the STB has sufficient time to teardown the session gracefully. If the STB does
                                                   not do so, server shutdown will follow (Announce Event-Code 5403).*/
    XDIAG_ERR_VOD_4400_ERROR_READING_CONTENT = 64, /*!< @brief VOD RTSP ERR 4400 Error Reading Content Data :
                                                         the play out has stopped (from VOD server only). */
    XDIAG_ERR_VOD_5200_RESOURCE_UNAVAILABLE = 65, /*!< @brief VOD RTSP ERR 5200 Server Resources Unavailable: the play out
                                                        has stopped (from SRM server only). */
    XDIAG_ERR_VOD_5402_CLIENT_TERMINATED = 66,  /*!< @brief VOD RTSP ERR 5402 Client Session Terminated: teardown has been
                                                      initiated by the server, the session is closed (from SRM server only). */
    XDIAG_ERR_VOD_5403_SERVER_SHUTDOWN = 67,    /*!< @brief VOD RTSP ERR 5403 Server Shutting Down: the play out has stopped, if
                                                     from SRM server, the session is closed. If from VOD server, the client must
                                                     issue a Teardown of the session. */
    XDIAG_ERR_VOD_5502_INTERNAL_SERVER_ERROR = 68, /*!< @brief VOD RTSP ERR 5502 Internal Server error: the play out has stopped.
                                                         The client must issue a Teardown of the session. (from either SRM server or VOD server). */
    XDIAG_ERR_VOD_UNEXPECTED_ANNOUNCE_CODE = 69,    /*!< @brief An ANNOUNCE code was received that is different from those in this list. */
    XDIAG_ERR_VOD_HEART_BEAT_TIMEOUT = 70,   /*!< @brief The VOD Server has not responded in time to a GET PARAMETER (heartbeat) request. */
    XDIAG_ERR_VOD_HEART_BEAT_ERROR = 71,  /*!< @brief The VOD Server has returned an error in response to a GET PARAMETER (heartbeat) request. */
    XDIAG_ERR_VOD_CA_INVALID_REQUEST_SIGNATURE = 72,  /*!< @brief For VOD connection - invalid request signature. */
    XDIAG_ERR_VOD_CA_CARD_PURCHASE_NOT_VALIDATED = 73,  /*!< @brief For VOD connection - purchase not validated. */
    XDIAG_ERR_VOD_CA_INTERNAL_ERROR_1 = 74, /*!< @brief For VOD connection - failure due to internal CA error. */
    XDIAG_ERR_VOD_CA_INTERNAL_ERROR_2 = 75, /*!< @brief For VOD connection - failure due to internal CA error. */
    XDIAG_ERR_VOD_CA_INTERNAL_ERROR_3 = 76,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XDIAG_ERR_VOD_CA_INTERNAL_ERROR_4 = 77,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XDIAG_ERR_VOD_CA_INTERNAL_ERROR_5 = 78,   /*!< @brief For VOD connection - failure due to internal CA error. */
    XDIAG_ERR_VOD_CA_INTERNAL_ERROR_6 = 79,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XDIAG_ERR_VOD_CA_INTERNAL_ERROR_7 = 80,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XDIAG_ERR_VOD_CA_INTERNAL_ERROR_8 = 81,  /*!< @brief For VOD connection - failure due to internal CA error. */
    XDIAG_ERR_VOD_CA_INTERNAL_ERROR_9 = 82,   /*!< @brief For VOD connection - failure due to internal CA error. */

    XDIAG_ERR_IP_CONTENT_GONE=90, /*!< @brief For IP connection - content has moved to another location */
    XDIAG_ERR_IP_CONTENT_NOT_FOUND=91, /*!< @brief For IP connection - The server has not found anything matching the Request-URI.*/
    XDIAG_ERR_IP_INVALID_URL=92, /*!< @brief For IP connection - invalid URL */
        XDIAG_ERR_IP_OBJECT_REDIRECTED=93, /*!< @brief For IP connection - The response to the request can be found under a different URI */
    XDIAG_ERR_IP_CA_BAD_CARD=94, /*!< @brief For IP connection - signing the NMT114 packets are not correct */
    XDIAG_ERR_IP_CA_CONTENT_ERROR=95, /*!< @brief For IP connection - CA content error */
    XDIAG_ERR_IP_CA_CONTENT_NOT_FOUND=96, /*!< @brief For IP connection - Missing OECMs at PAS */
    XDIAG_ERR_IP_IMPORT_BAD_FILE=97, /*!< @brief For IP connection - Bad NFF file*/
    XDIAG_ERR_IP_ERR_CA_INTERNAL=98, /*!< @brief For IP connection - Internal error*/
    XDIAG_WARN_REASON_THERMAL_SHUTDOWN=99,
    XDIAG_ERR_REASON_CONNECTION_ERROR = 100,        /*!< @brief For IP connection - Error during connection config */

    XDIAG_ERR_IP_HTTP_REQUEST_TIMED_OUT = 101,  /*START - Add during OTT*/
    XDIAG_ERR_IP_HTTP_BAD_REQUEST = 102,
    XDIAG_ERR_IP_HTTP_PROTOCOL_ERR = 103,
    XDIAG_ERR_IP_CONNECT_REQ_FAILED = 104,
    XDIAG_ERR_IP_HTTP_INTERNAL_ERROR =105,
    XDIAG_ERR_IP_SERVER_ERROR = 106,
    XDIAG_ERR_IP_NETWORK_DOWN =107,
    XDIAG_ERR_IP_CONNECTION_REFUSED =108,
    XDIAG_ERR_IP_ACCESS_DENIED =109,
    XDIAG_ERR_IP_DNS_FAILED =110,
    XDIAG_ERR_IP_ERROR_UNSPECIFIED = 111,
    XDIAG_ERR_IP_PROTOCOL_NOT_SUPPORTED =112,
    XDIAG_ERR_ABR_POINTER_FILE_ACQUISITION_FAILED =113,
    XDIAG_ERR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED =114,
    XDIAG_ERR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE =115,
    XDIAG_ERR_ABR_META_DATA_IS_NOT_AVAILABLE =116,
    XDIAG_ERR_PMT_IS_NOT_AVAILABLE =117,
    XDIAG_ERR_EVENT_UNDERFLOW =118,                     /*END-Add during OTT*/
    XDIAG_ERR_FILE_METADATA_WRONG_EVENT = 119,  /*!< @brief failed because of  metadata in file "nff" has wronge event */
    XDIAG_ERR_FILE_METADATA_WRONG_PACKET = 120,  /*!< @brief failed because of  metadata in file "nff" has wronge packet */
    XDIAG_ERR_FILE_METADATA_WRONG_TIME = 121,   /*!< @brief failed because of  metadata in file "nff" has wronge time */
    XDIAG_ERR_FILE_METADATA_OUT_OF_ORDER = 122,  /*!< @brief failed because of  metadata in file "nff" has out of order packet number (or time) */
    XDIAG_ERR_FILE_METADATA_MISSING_EVENT = 123,  /*!< @brief failed because of  metadata in file "nff" has missing event    */
    XDIAG_ERR_FILE_METADATA_UNEXPECTED_EVENT = 124,  /*!< @brief failed because of  metadata in file "nff" has unexpected event */
    XDIAG_ERR_FILE_METADATA_INVALID_PARAM = 125,  /*!< @brief failed because of invalid value of one of the fields of the NFF file parameter*/
    XDIAG_ERR_REASON_MOVED_TO_PAST = 126,   /*!< @brief Recording Failed when the event was moved beyond the current system time*/
    XDIAG_WARN_REASON_DEVICE_ACTIVITY_STOPPED = 127,/*!< @brief Recording was stopped due removal of externa device in dvrlite */
    XDIAG_ERR_IP_CA_SCRAMBLING_INFO = 128, /*!< @brief For IP connection  - Asset's clear content status from OIG and the ECM info in NFF file are not matching */
    XDIAG_ERR_IP_MAX_SESSION_REACHED = 129, /*MR-DVR Server reached maximum supported clients*/
    XDIAG_WARN_REASON_TUNER_DEVICE = 130,   /*!< @brief Pluggable DTT tuner not connected (Viasat DTT)*/
    XDIAG_ERROR_UNKNOWN_SERVICE = 131, /*!< brief For DTT service recording booked earlier and box gets rebooted without signal. Core can't return appropriate error code */
    XDIAG_WARN_REASON_UNDERFLOW  =132,
    XDIAG_WARN_REASON_UNDERFLOW_RECOVERED=133,
    XDIAG_ERR_REASON_START_FAILED = 134,        /*!< @brief Start failed from core */
    XDIAG_ERR_REASON_CODEC_CONFIG_FAILED = 135, /*!< @brief Configure failed due to codec configuration failure */
    XDIAG_ERR_REASON_TUNER_CONFIG_FAILED = 136, /*!< @brief Configure failed due to tuner configuration failure */
    XDIAG_ERR_REASON_FILE_SRC_CONFIG_FAILED = 137, /*!< @brief Configure failed due to file source configuration failure */
    XDIAG_ERR_REASON_DEMUX_INIT_FAILED = 138,   /*!< @brief Configure failed due to demux initialization */
    XDIAG_ERR_REASON_XCONN_CONFIG_TIMEDOUT = 139, /*!< @brief No callback for configure request is arrived from core */
    XDIAG_ERR_REASON_XCONN_RUN_TIMEDOUT = 140,  /*!< @brief No callback for run request is arrived from core */
    XDIAG_ERR_REASON_REC_TRIGGER_FAILED_UNKNOWN = 141, /*!< @brief Unknown scenario where no recording is triggerred even box is alive */
    XDIAG_ERR_REASON_XCONN_RUN_FAILED = 142,    /*!< @brief RUN call to core returned failure  */
    XDIAG_ERR_REASON_NOT_ENOUGH_CONTENT = 143,  /*!< @brief RCM send stop instruction due to some disc conflict */
    XDIAG_ERR_REASON_NO_DECODER=144,    /*@brief Decoder not available*/
    XDIAG_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE = 145, /*@brief Device activity stopped because of software update */
    XDIAG_WARN_REASON_STOPPED_FOR_SCANNING = 146, /*@brief  Use case is stopped because of scan request */
    XDIAG_WARN_REASON_CARD_REMOVED = 147,   /*@brief  Use case is stopped because of smartcard removal*/
    XDIAG_WARN_REASON_FEATURE_DISABLED = 148, /*@brief  Use case is disabled from headend */
    XDIAG_ERR_REASON_MGW_NOT_RESPONDING=149,    /*@brief Media Gatway Server Not Responding*/
    XDIAG_ERR_REASON_MGW_MAX_CONNECTIONS_REACHED=150,   /*@brief Media Gatway Server Max connections Reached*/
    XDIAG_ERR_REASON_MGW_COMMUNICATION_ERROR =151, /*@brief Media Gatway Communication Error*/

    XDIAG_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED = 152, /*!< @brief DRM license localisation issue*/
    XDIAG_WARN_DRM_NOT_ENTITLED = 153, /*!< @brief DRM license not valid*/
    XDIAG_WARN_DRM_ENTITLEMENT_EXPIRED = 154, /*!< @brief DRM license expired*/
    XDIAG_WARN_DRM_IDENTITY_RENEWAL_FAILED = 155, /*!< @brief DRM identity renewal was failed*/
    XDIAG_WARN_DRM_SERVER_COMMUNICATION_FAILED = 156, /*!< @brief server not reachable*/
    XDIAG_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT = 157, /*!< @brief DRM server timeout*/
    XDIAG_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED = 158, /*!< @brief CA descrambling is not allowed by DRM*/
    XDIAG_WARN_DRM_DOMAIN_RESTRICTED = 159, /*!< @brief DRM domain is not valid*/
    XDIAG_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME = 160,   /*!< @brief DRM license invalid encryption*/
    XDIAG_WARN_DRM_SUBLICENSE_MISSING = 161,  /*!< @brief DRM Sub license is missing*/
    XDIAG_WARN_DRM_LICENSE_TEMPLATE_ERROR = 162, /*!< @brief DRM license template issue*/
    XDIAG_WARN_DRM_ACCESS_DENIED = 163, /*!< @brief DRM access is not allowed*/
    XDIAG_WARN_DRM_CONCURRENCY_ERROR = 164, /*!< @brief DRM concurrency error*/
    XDIAG_WARN_DRM_LICENSE_TEMPLATE_MISSING = 165, /*!< @brief DRM license template missing*/
    XDIAG_NUM_REASON_CODES

} XDIAG_REASON_E;


/*****************************************************************************\
  \Functions
\*****************************************************************************/

PUBFUNC void* XDIAG_Malloc(XULONG  size);
PUBFUNC void XDIAG_Free(void* mem_addr);

PUBFUNC XSTATUS XDIAG_GetEventTypeString(_in_ XULONG eventType, _out_ char * str);
PUBFUNC XSTATUS XDIAG_GetDownloadStatus(_in_ XULONG dwnldStat, _out_ char * str);
PUBFUNC XSTATUS XDIAG_ConvertInttoString(_in_ XULONG num, _out_ char* str);
PUBFUNC XSTATUS XDIAG_GetReasonString(_in_ XULONG reason, _out_ char * str);
PUBFUNC XSTATUS XDIAG_GetQuotaString(_in_ XULONG quota, _out_ char * str);

#endif /*__XTV_DIAG_UTILS_H__*/

