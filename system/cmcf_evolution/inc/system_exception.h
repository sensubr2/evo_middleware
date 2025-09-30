/*
    Copyright (c) NDS Limited 2006-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SYSTEM_EXCEPTION_H_
#define SYSTEM_EXCEPTION_H_

/**
 * @addtogroup SYSTEM_COMMON
 *
 * @{
 */

/** @brief System exception types */
typedef enum SYSTEM_EXCEPTIONS_TYPE_TAG
{
    SYSTEM_EXCEPTION_TYPE_UNDEF = 0,

    SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED,                            /*!< @brief Stopped by the viewer */
    SYSTEM_EXCEPTION_TYPE_VIEWER_RESTARTED_AFTER_RECORDING_STOPPED,  /*!< @brief Restarted by viewer after recording stopped */
    SYSTEM_EXCEPTION_TYPE_VIEWER_BOOKED_TOO_LATE,                    /*!< @brief Event booked after its scheduled start time */
    SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED_TUNER_IMMEDIATE_CONFLICT,   /*!< @brief Viewer stopped in response to immediate tuner conflict message */
    SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED_TUNER_BOOKING_CONFLICT,     /*!< @brief Viewer stopped in response to tuner conflict from booking message */
    SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED_DISK_CONFLICT,              /*!< @brief Viewer stopped in response to disk conflict message */
    SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED_SYSTEM_HEALTH_CHECK,        /*!< @brief Stopped to perform system health check */
    SYSTEM_EXCEPTION_TYPE_VIEWER_BOOKING_DELETED,                    /*!< @brief Viewer deleted the booking */
    SYSTEM_EXCEPTION_TYPE_VIEWER_APP_UNKNOWN_STOP,                   /*!< @brief Application stopped, unknown reason */

    SYSTEM_EXCEPTION_TYPE_POWER_FAILURE,                             /*!< @brief Power failure */
    SYSTEM_EXCEPTION_TYPE_INSUFFICIENT_DISK_SPACE,                   /*!< @brief Not enough disk space to record event */
    SYSTEM_EXCEPTION_TYPE_NO_EVENT_IN_SCHEDULE,                      /*!< @brief Event disappeared from schedule */
    SYSTEM_EXCEPTION_TYPE_NO_CARD_DETECTED,                          /*!< @brief No card detected when recording started */
    SYSTEM_EXCEPTION_TYPE_NO_XTV_SUBSCRIPTION,                       /*!< @brief No XTV subscription when recording started */
    SYSTEM_EXCEPTION_TYPE_NO_TUNER_AVAILABLE,                        /*!< @brief Tuner not available due to tuner conflict */
    SYSTEM_EXCEPTION_TYPE_NO_TUNER_AVAILABLE_BOOKING_MOVED,          /*!< @brief Tuner not available, tuner conflict since booking moved in schedule */
    SYSTEM_EXCEPTION_TYPE_NO_CA_AUTHORISATION,                       /*!< @brief CA system did not authorise the recording of the event */
    SYSTEM_EXCEPTION_TYPE_POWER_DOWN_SOFTWARE_DOWNLOAD,              /*!< @brief Power down to perform software download */
    SYSTEM_EXCEPTION_TYPE_RECORDED_CONTENT_MISSING,                  /*!< @brief Robustness check identified recorded content missing from disk */
    SYSTEM_EXCEPTION_TYPE_UNSUPPORTED_CONTENT,                       /*!< @brief Event content not supported by STB hardware (e.g. HD on SD STB) */

    SYSTEM_EXCEPTION_TYPE_SIGNAL_LOSS,                               /*!< @brief Signal loss */
    SYSTEM_EXCEPTION_TYPE_FAILED_TO_READ_FROM_FILE,                  /*!< @brief Failed to read from file */
    SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE,                          /*!< @brief Hardware has failed */
    SYSTEM_EXCEPTION_TYPE_PMT_NOT_AVAILABLE,                         /*!< @brief PMT not available */
    SYSTEM_EXCEPTION_TYPE_ES_NOT_AVAILABLE,                          /*!< @brief One or more elementary streams not available */
    SYSTEM_EXCEPTION_TYPE_RASP_OVERFLOW,                             /*!< @brief RASP overflow */
    SYSTEM_EXCEPTION_TYPE_FS_LOW_DISK_SPACE,                         /*!< @brief FS running out of disk space */
    SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR,                             /*!< @brief Unknown recording error */

    SYSTEM_EXCEPTION_TYPE_DISK_WRITE_FAILURE,                        /*!< @brief Failed to write something to disk */
    SYSTEM_EXCEPTION_TYPE_PAT_TIMEOUT,                               /*!< @brief PAT timeout */
    SYSTEM_EXCEPTION_TYPE_PMT_TIMEOUT,                               /*!< @brief PMT timeout */
    SYSTEM_EXCEPTION_TYPE_TS_REMOVED,                                /*!< @brief Transport stream has disappeared */
    SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW,              /*!< @brief Demux Output device buffer overflow. */
    SYSTEM_EXCEPTION_TYPE_MAX_FILE_SIZE_EXCEEDED,                    /*!< @brief Maximum file size has been exceeded. */

    SYSTEM_EXCEPTION_TYPE_RECORDING_SUCCEEDED,                       /*!< @brief Recording ended successfully */

    SYSTEM_EXCEPTION_TYPE_BOOKING_STOPPED_GARBAGE_COLLECTED,         /*!< @brief Recording stopped because it was "garbage colllected" */
    SYSTEM_EXCEPTION_TYPE_BOOKING_EXPIRED,                           /*!< @brief Recording failed because booking had expired */
    SYSTEM_EXCEPTION_TYPE_BOOKING_MOVED,                             /*!< @brief Recording stopped because booking was moved */

    SYSTEM_EXCEPTION_TYPE_IMPORT_SUCCEEDED,                          /*!< @brief request to import had succeeded */
    SYSTEM_EXCEPTION_TYPE_IMPORT_FAILED,                             /*!< @brief request to import had failed */

    SYSTEM_EXCEPTION_TYPE_RESTARTED_LOCALLY,                         /*!< @brief Restarted by the EPG */
    SYSTEM_EXCEPTION_TYPE_RESTARTED_REMOTELY,                        /*!< @brief Restarted via EMM */
    SYSTEM_EXCEPTION_TYPE_HEALTH_CHECK,                              /*!< @brief System Health Check */
    SYSTEM_EXCEPTION_TYPE_SWDOWNLOAD,                                /*!< @brief restarted because of software download */
    SYSTEM_EXCEPTION_TYPE_CONNECTION_LOST,                           /*!< @brief connection lost during PDL job */

    SYSTEM_EXCEPTION_TYPE_CONTENT_DELETED,                           /*!< @brief hole in recording */
    SYSTEM_EXCEPTION_TYPE_TIME_ELAPSED,                              /*!< @brief An operation could not be done at the right time and is now obsolete */
    SYSTEM_EXCEPTION_TYPE_USER_PAUSED_QUEUE,                         /*!< @brief queue paused */
    SYSTEM_EXCEPTION_TYPE_PLANNER_REBUILD_LOCALLY,                   /*!< @brief Planner rebuild requested by application */
    SYSTEM_EXCEPTION_TYPE_PLANNER_REBUILD_REMOTELY,                  /*!< @brief Planner rebuild requested by EMM */
    SYSTEM_EXCEPTION_TYPE_DATABASE_UPGRADE_FAILED,                   /*!< @brief database roll forward/backward failed */

    SYSTEM_EXCEPTION_TYPE_HTTP_400_BAD_REQUEST,                      /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_401_UNAUTHORIZED,                     /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_403_FORBIDDEN,                        /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_404_NOT_FOUND,                        /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_405_METHOD_NOT_ALLOWED,               /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_406_NOT_ACCEPTABLE,                   /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_407_PROXY_AUTHENTICATION_REQUIRED,    /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_408_REQUEST_TIMEOUT,                  /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_409_CONFLICT,                         /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_410_GONE,                             /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_411_LENGTH_REQUIRED,                  /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_412_PRECONDITION_FAILED,              /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_413_REQUEST_ENTITY_TOO_LARGE,         /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_414_REQUEST_URI_TOO_LONG,             /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_415_UNSUPPORTED_MEDIA_TYPE,           /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_416_REQUESTED_RANGE_NOT_SATISFIABLE,  /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_417_EXPECTATION_FAILED,               /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_500_INTERNAL_SERVER_ERROR,            /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_501_NOT_IMPLEMENTED,                  /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_502_BAD_GATEWAY,                      /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_503_SERVICE_UNAVAILABLE,              /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_504_GATEWAY_TIMEOUT,                  /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_505_HTTP_VERSION_NOT_SUPPORTED,       /*!< @brief raw HTTP error */
    SYSTEM_EXCEPTION_TYPE_HTTP_CONNECTION_ERROR,                     /*!< @brief Connection error */
    SYSTEM_EXCEPTION_TYPE_HTTP_GOT_NOTHING,                          /*!< @brief HTTP failed to retrieve connect */
    SYSTEM_EXCEPTION_TYPE_HTTP_COULDNT_RESOLVE_HOST,                 /*!< @brief DNS failure */
    SYSTEM_EXCEPTION_TYPE_HTTP_PARTIAL_FILE,                         /*!< @brief HTTP failed to retrieve the entire file */
    SYSTEM_EXCEPTION_TYPE_HTTP_SEND_ERROR,                           /*!< @brief HTTP failed when sending network data */
    SYSTEM_EXCEPTION_TYPE_HTTP_RECV_ERROR,                           /*!< @brief HTTP failed when receiving network data */
    SYSTEM_EXCEPTION_TYPE_HTTP_NETWORK_LINE_DISCONNECTED,            /*!< @brief Network line disconnected */
    SYSTEM_EXCEPTION_TYPE_HTTP_WRONG_NFF_TOC_FORMAT,                 /*!< @brief Wrong NFF TOC format */
    SYSTEM_EXCEPTION_TYPE_HTTP_DISK_READ_ERROR,                      /*!< @brief Disk read error */
    SYSTEM_EXCEPTION_TYPE_HTTP_API_E_UNSUPPORTED_PROTOCOL,           /*!< @brief HTTP failed due to unsupported protocol */
    SYSTEM_EXCEPTION_TYPE_HTTP_API_E_URL_MALFORMAT,                  /*!< @brief HTTP failed due to URL malformat */
    SYSTEM_EXCEPTION_TYPE_HTTP_API_E_HTTP_RANGE_ERROR,               /*!< @brief HTTP failed due to range problems */
    SYSTEM_EXCEPTION_TYPE_HTTP_API_E_TOO_MANY_REDIRECTS,             /*!< @brief HTTP failed due to too many redirections */
    SYSTEM_EXCEPTION_TYPE_HTTP_CA_IMPORT_FAILURE,                    /*!< @brief CA import failure */
    SYSTEM_EXCEPTION_TYPE_HTTP_WRONG_NFF_INDEX_FORMAT,               /*!< @brief Wrong NFF index object format */
    SYSTEM_EXCEPTION_TYPE_HTTP_FAILURE_TO_RETRIEVE_URIS,             /*!< @brief Failure to retrieve URIs */
    SYSTEM_EXCEPTION_TYPE_HTTP_COULDNT_CONNECT,                      /*!< @brief HTTP failed to connect */
    SYSTEM_EXCEPTION_TYPE_RESTARTED_AFTER_RECORDING_STOPPED,         /*!< @brief Restart after Recording stop */
    SYSTEM_EXCEPTION_TYPE_ACTIVITY_TIMEOUT,                          /*!< @brief Activity timeout */
    SYSTEM_EXCEPTION_TYPE_MIGRATION,                                 /*!< @brief Migration */
    SYSTEM_EXCEPTION_TYPE_QUEUE_PRIORITIZATION,                      /*!< @brief queue order is changed */
    SYSTEM_EXCEPTION_TYPE_VIEWER_AUDIO_STREAM_CHANGE,                /*!< @brief viewer requested audio-stream change during playback */
    SYSTEM_EXCEPTION_TYPE_PASSIVE_STANDBY,                           /*!< @brief passive standby */
    SYSTEM_EXCEPTION_TYPE_SERIES_LINK_UNSUBSCRIBE,                   /*!< @brief deletion reason of a booking to SERIES_LINK_UNSUBSCRIBE when deleting the future bookings */
    SYSTEM_EXCEPTION_TYPE_PMT_VIDEO_STREAM_CHANGE,                   /*!< @brief  Video stream change due to PMT change ,its not really an error*/
    SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION,                              /*!< @brief No exceptions occured */
    SYSTEM_EXCEPTION_TYPE_DISK_DEACTIVATED,                          /*!< @brief Disk de-activated*/
    SYSTEM_EXCEPTION_TYPE_PLANNER_MAX_EVENTS_EXCEEDED,               /*!< @brief Planner max events exceeded */
    SYSTEM_EXCEPTION_TYPE_REMUX_RESET_NEEDED,                        /*!< @brief demux output buffer misaligned (during BDL recording) */
    SYSTEM_EXCEPTION_TYPE_DTT_DEVICE_FAILED,                         /*!< @brief failed to tune because DTT dongle is unplugged */
    SYSTEM_EXCEPTION_TYPE_BOOKING_INVALIDATED,                       /*!< @brief Recording stopped because booking was invalidated  (e.g., by a schedule change) */
    SYSTEM_EXCEPTION_TYPE_RECORDING_ACCESS_DENIED,                   /*!< @brief recording access denied */
    SYSTEM_EXCEPTION_TYPE_ALL_COPY_ACCESS_DENIED,                    /*!< @brief all copy access denied */
    SYSTEM_EXCEPTION_TYPE_RTSP_CONNECTION_CLOSED,                    /*!< @brief  Unexpected disconnection with the the VOD server */
    SYSTEM_EXCEPTION_TYPE_RTSP_PLAYOUT_STALLED ,                     /*!< @brief  Notice code: 1103 */
    SYSTEM_EXCEPTION_TYPE_RTSP_CONTINOUS_FEED_TERMINATED,            /*!< @brief  Notice code: 2306 */
    SYSTEM_EXCEPTION_TYPE_RTSP_TICKET_EXPIRED,                       /*!< @brief  Notice code: 2401 */
    SYSTEM_EXCEPTION_TYPE_RTSP_HEART_BEAT_MISSED,                    /*!< @brief  Notice code: 2403 */
    SYSTEM_EXCEPTION_TYPE_RTSP_ASSET_DELETED_ON_SERVER,              /*!< @brief  Notice code: 2404 */
    SYSTEM_EXCEPTION_TYPE_RTSP_SESSION_TORN_DOWN,                    /*!< @brief  Notice code: 2406 */
    SYSTEM_EXCEPTION_TYPE_RTSP_ERROR_READ_CONTENT_DATA,              /*!< @brief  Notice code: 4400 */
    SYSTEM_EXCEPTION_TYPE_RTSP_OUT_OF_DISK_BANDWIDTH,                /*!< @brief  Notice code: 4401 */
    SYSTEM_EXCEPTION_TYPE_RTSP_SERVER_RESOURCE_UNAVAILABLE,          /*!< @brief  Notice code: 5200 */
    SYSTEM_EXCEPTION_TYPE_RTSP_DOWNSTREAM_FAILURE,                   /*!< @brief  Notice code: 5401 */
    SYSTEM_EXCEPTION_TYPE_RTSP_CLIENT_SESSION_TERMINATED,            /*!< @brief  Notice code: 5402 */
    SYSTEM_EXCEPTION_TYPE_RTSP_SERVER_SHUTTING_DOWN,                 /*!< @brief  Notice code: 5403 */
    SYSTEM_EXCEPTION_TYPE_RTSP_INTERNAL_SERVER_ERROR,                /*!< @brief  Notice code: 5404 */
    SYSTEM_EXCEPTION_TYPE_RTSP_END_OF_WINDOW_TERM,                   /*!< @brief  Notice code: 5501 */
    SYSTEM_EXCEPTION_TYPE_RTSP_END_OF_CONTRACT_TERM,                 /*!< @brief  Notice code: 5502 */
    SYSTEM_EXCEPTION_TYPE_RTSP_FATAL_INTERNAL_ERROR,                 /*!< @brief signal RTSP protocol Fatal error */
    SYSTEM_EXCEPTION_TYPE_RECORDING_NOT_ALLOWED_BY_DRM,              /*!< @brief recording not allowed by DRM */

    SYSTEM_EXCEPTION_TYPE_RTSP_MULTIPLE_CHOICES,                     /*!< @brief Multiple Choices */
    SYSTEM_EXCEPTION_TYPE_RTSP_MOVED_PERMANENTLY,                    /*!< @brief Moved Permanently */
    SYSTEM_EXCEPTION_TYPE_RTSP_FOUND,                                /*!< @brief Moved Temporarily */
    SYSTEM_EXCEPTION_TYPE_RTSP_SEE_OTHER,                            /*!< @brief See Other */
    SYSTEM_EXCEPTION_TYPE_RTSP_NOT_MODIFIED,                         /*!< @brief Not Modified */
    SYSTEM_EXCEPTION_TYPE_RTSP_USE_PROXY,                            /*!< @brief Use Proxy */
    SYSTEM_EXCEPTION_TYPE_RTSP_BAD_REQUEST,                          /*!< @brief Bad Request */
    SYSTEM_EXCEPTION_TYPE_RTSP_UNAUTHORIZED,                         /*!< @brief Unauthorized */
    SYSTEM_EXCEPTION_TYPE_RTSP_PAYMENT_REQUIRED,                     /*!< @brief Payment Required */
    SYSTEM_EXCEPTION_TYPE_RTSP_FORBIDDEN,                            /*!< @brief Forbidden */
    SYSTEM_EXCEPTION_TYPE_RTSP_NOT_FOUND,                            /*!< @brief Not Found */
    SYSTEM_EXCEPTION_TYPE_RTSP_METHOD_NOT_ALLOWED,                   /*!< @brief Method Not Allowed */
    SYSTEM_EXCEPTION_TYPE_RTSP_NOT_ACCEPTABLE,                       /*!< @brief Not Acceptable */
    SYSTEM_EXCEPTION_TYPE_RTSP_PROXY_AUTHENTIFICATION_REQUIRED,      /*!< @brief Proxy Authentication Required */
    SYSTEM_EXCEPTION_TYPE_RTSP_REQUEST_TIMEOUT,                      /*!< @brief Request Timeout */
    SYSTEM_EXCEPTION_TYPE_RTSP_GONE,                                 /*!< @brief Gone */
    SYSTEM_EXCEPTION_TYPE_RTSP_LENGTH_REQUIRED,                      /*!< @brief Length Required */
    SYSTEM_EXCEPTION_TYPE_RTSP_PRECONDITION_FAILED,                  /*!< @brief Precondition Failed */
    SYSTEM_EXCEPTION_TYPE_RTSP_REQUEST_ENTITY_TOO_LARGE,             /*!< @brief Request Entity Too Large */
    SYSTEM_EXCEPTION_TYPE_RTSP_REQUEST_URI_TOO_LONG,                 /*!< @brief Request-URI Too Long */
    SYSTEM_EXCEPTION_TYPE_RTSP_UNSUPPORTED_MEDIA_TYPE,               /*!< @brief Unsupported Media Type */
    SYSTEM_EXCEPTION_TYPE_RTSP_INVALID_PARAMETER,                    /*!< @brief Invalid parameter */
    SYSTEM_EXCEPTION_TYPE_RTSP_ILLEGAL_CONFERENCE_IDENTIFIER,        /*!< @brief Illegal Conference Identifier */
    SYSTEM_EXCEPTION_TYPE_RTSP_NOT_ENOUGH_BANDWIDTH,                 /*!< @brief Not Enough Bandwidth */
    SYSTEM_EXCEPTION_TYPE_RTSP_SESSION_NOT_FOUND,                    /*!< @brief Session Not Found */
    SYSTEM_EXCEPTION_TYPE_RTSP_METHOD_NOT_VALID_IN_THIS_STATE,       /*!< @brief Method Not Valid In This State */
    SYSTEM_EXCEPTION_TYPE_RTSP_HEADER_FILED_NOT_VALID,               /*!< @brief Header Field Not Valid */
    SYSTEM_EXCEPTION_TYPE_RTSP_INVALID_RANGE,                        /*!< @brief Invalid Range */
    SYSTEM_EXCEPTION_TYPE_RTSP_PARAMETER_IS_READ_ONLY,               /*!< @brief Parameter Is Read-Only */
    SYSTEM_EXCEPTION_TYPE_RTSP_AGGREGATE_OPERATION_NOT_ALLOWED,      /*!< @brief Aggregate Operation Not Allowed */
    SYSTEM_EXCEPTION_TYPE_RTSP_ONLY_AGGREGATE_OPERATION_ALLOWED,     /*!< @brief Only Aggregate Operation Allowed */
    SYSTEM_EXCEPTION_TYPE_RTSP_UNSUPPORTED_TRANSPORT,                /*!< @brief Unsupported Transport */
    SYSTEM_EXCEPTION_TYPE_RTSP_DESTINATION_UNREACHABLE,              /*!< @brief Destination Unreachable */
    SYSTEM_EXCEPTION_TYPE_RTSP_NOT_IMPLEMENTED,                      /*!< @brief Not Implemented */
    SYSTEM_EXCEPTION_TYPE_RTSP_BAD_GATEWAY,                          /*!< @brief Bad Gateway */
    SYSTEM_EXCEPTION_TYPE_RTSP_SERVICE_UNAVAILABLE,                  /*!< @brief Service Unavailable */
    SYSTEM_EXCEPTION_TYPE_RTSP_GATEWAY_TIMEOUT,                      /*!< @brief Gateway Timeout */
    SYSTEM_EXCEPTION_TYPE_RTSP_VERSION_NOT_SUPPORTED,                /*!< @brief RTSP Version Not Supported */
    SYSTEM_EXCEPTION_TYPE_RTSP_OPTION_NOT_SUPPORTED,                 /*!< @brief Option not supported */
    SYSTEM_EXCEPTION_TYPE_RTSP_ASSET_DELETED,                        /*!< @brief Asset deleted */
    SYSTEM_EXCEPTION_TYPE_RTSP_NEW_SCALE,                            /*!< @brief New scale */
    SYSTEM_EXCEPTION_TYPE_INVALID_NODE_ID,                           /*!< @brief Invalid node id */
    SYSTEM_EXCEPTION_TYPE_SERVER_TIMEOUT,                            /*!< @brief Server timeout */
    SYSTEM_EXCEPTION_TYPE_NOT_AUTHENTICATED,                         /*!< @brief Not authenticated */
    SYSTEM_EXCEPTION_TYPE_TUNING_FAILURE,                            /*!< @brief Tuning failure */
    SYSTEM_EXCEPTION_TYPE_DESCRAMBLING_PROBLEM,                      /*!< @brief Descrambling problem */
    SYSTEM_EXCEPTION_TYPE_ASSET_ENTITLEMENT_EXPIRED,                 /*!< @brief Asset entitlement expired */
    SYSTEM_EXCEPTION_TYPE_ASSET_DELETED_FROM_CATALOG,                /*!< @brief Asset deleted from catalog */
    SYSTEM_EXCEPTION_TYPE_TRICKMODE_INHIBITED,                       /*!< @brief Trickmode inhibited */
    SYSTEM_EXCEPTION_TYPE_MAX_PLAY_TO_HTTP_EXCEEDED,                 /*!< @brief play to http exceeded */
    SYSTEM_EXCEPTION_TYPE_SERVICE_NOT_AVAILABLE,                     /*!< @brief Service not available */
    SYSTEM_EXCEPTION_TYPE_SP_BUFFERING_FAILURE,                      /*!< @brief SP Buffering Failure */
    SYSTEM_EXCEPTION_TYPE_UPNP_SERVER_TIMEOUT,                       /*!< @brief UPNP Server timeout */
    SYSTEM_EXCEPTION_TYPE_UPNP_SERVICE_NOT_AVAILABLE,                /*!< @brief UPNP Service not available */
    SYSTEM_EXCEPTION_TYPE_UPNP_SERVER_ERROR,                         /*!< @brief UPNP Server error */
    SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_TIMEOUT,                 /*!< @brief Network streaming timeout */
    SYSTEM_EXCEPTION_TYPE_UPNP_SERVER_UNAVAILABLE,                   /*!< @brief UPNP Server Unavailable */
    SYSTEM_EXCEPTION_TYPE_UPNP_ACCESS_DENIED,                        /*!< @brief UPNP Access Denied*/
    SYSTEM_EXCEPTION_TYPE_UPNP_CONNECTION_TABLE_OVERFLOW,            /*!< @brief UPNP Connection Table Overflow*/
    SYSTEM_EXCEPTION_TYPE_UPNP_RESOURCE_NOT_FOUND,                   /*!< @brief UPNP Resource Not Found*/
    SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_INSTANCE_ID,                  /*!< @brief UPNP Invalid Instance ID*/
    SYSTEM_EXCEPTION_TYPE_UPNP_NON_ALLOWED_USE,                      /*!< @brief UPNP Non Allowed use*/
    SYSTEM_EXCEPTION_TYPE_UPNP_CONTENT_BUSY,                         /*!< @brief UPNP Content Busy*/
    SYSTEM_EXCEPTION_TYPE_UPNP_PLAY_SPEED_NOT_SUPPORTED,             /*!< @brief UPNP Play Speed Not Supported*/
    SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DESC,                         /*!< @brief A description document passed to UPNP is invalid. */
    SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_URL,                          /*!< @brief A URL passed to UPNP is invalid. */
    SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SID,                          /*!< @brief A service ID passed to UPNP is invalid. */
    SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DEVICE,                       /*!< @brief A device ID passed to UPNP is invalid. */
    SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SERVICE,                      /*!< @brief The device ID/service ID pair does not refer to a valid service. */
    SYSTEM_EXCEPTION_TYPE_UPNP_BAD_RESPONSE,                         /*!< @brief The response received from the remote side of a connection is not correct for the protocol. */
    SYSTEM_EXCEPTION_TYPE_UPNP_BAD_HTTPMSG,                          /*!< @brief recieved message contains invalid message headers. */
    SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_INTERFACE,                    /*!< @brief The interface provided is unknown or does not have a valid IPv4 or IPv6 address configured. */
    SYSTEM_EXCEPTION_TYPE_UPNP_NETWORK_ERROR,                        /*!< @brief Network problem has occured. */
    SYSTEM_EXCEPTION_TYPE_UPNP_TIMEDOUT,                             /*!< @brief operation has timed out. */
    SYSTEM_EXCEPTION_TYPE_UPNP_CANCELED,                             /*!< @brief operation has been canceled. */
    SYSTEM_EXCEPTION_TYPE_UPNP_EVENT_PROTOCOL,                       /*!< @brief An event protocol error has occured. */
    SYSTEM_EXCEPTION_TYPE_UPNP_SUBSCRIBE_UNACCEPTED,                 /*!< @brief A subscription request was rejected from the remote side. */
    SYSTEM_EXCEPTION_TYPE_UPNP_UNSUBSCRIBE_UNACCEPTED,               /*!< @brief An unsubscribe request was rejected from the remote side. */
    SYSTEM_EXCEPTION_TYPE_UPNP_NOTIFY_UNACCEPTED,                    /*!< @brief The remote host did not accept the notify sent from the local device. */
    SYSTEM_EXCEPTION_TYPE_UPNP_INTERNAL_ERROR,                       /*!< @brief Generic error code for UPNP library internal conditions. */
    SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_401_INVALID_ACTION,              /*!< @brief A SOAP 401 Invalid action response has been recieved. */
    SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_402_INVALID_ARGS,                /*!< @brief A SOAP 402 Invalid arguments response has been recieved. */
    SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_403_OUT_OF_SYNC,                 /*!< @brief A SOAP 403 out of sync response has been recieved. */
    SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_404_INVALID_VAR,                 /*!< @brief A SOAP 404 Invalid variable response has been recieved. */
    SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_501_ACTION_FAILED,               /*!< @brief A SOAP 501 action failed response has been recieved. */
    SYSTEM_EXCEPTION_TYPE_RESOURCE_CONFLICT,                         /*!< @brief Resource Conflict*/
    SYSTEM_EXCEPTION_TYPE_NETWORK_SOCKET_ERROR,                      /*!< @brief Network Socket Error*/
    SYSTEM_EXCEPTION_TYPE_SERVER_ENTITLEMENT,                        /*!< @brief Server Entitlement*/
    SYSTEM_EXCEPTION_TYPE_NETWORK_STREAMING_ERROR,                   /*!< @brief Network Streaming Error*/
    SYSTEM_EXCEPTION_TYPE_PROXIMITY_FAILED,                          /*!< @brief Proximity failed */
    SYSTEM_EXCEPTION_TYPE_AUTHENTICATION_FAILED,                     /*!< @brief Authentication failed */
    SYSTEM_EXCEPTION_TYPE_INVALID_POSITION,                          /*!< @brief Set Position failed */
    SYSTEM_EXCEPTION_TYPE_INVALID_SPEED,                             /*!< @brief Set Speed failed */
    SYSTEM_EXCEPTION_TYPE_IPTV_SOCKET_ERROR,                         /*!< @brief IPTV Socket error*/
    SYSTEM_EXCEPTION_TYPE_IPTV_STREAMING_ERROR,                      /*!< @brief IPTV Streaming error*/
    SYSTEM_EXCEPTION_TYPE_PMT_PCR_PID_CHANGE,                        /*!< @brief PCR PID change due to PMT change, its not really an error */
    SYSTEM_EXCEPTION_TYPE_VOD_TRICK_MODES_FORBIDDEN,                 /*!< @brief VOD_TRICK_MODES _FORBIDDEN */
    SYSTEM_EXCEPTION_TYPE_VOD_ERROR_READ_CONTENT_DATA,               /*!< @brief Fatal Error */
    SYSTEM_EXCEPTION_TYPE_VOD_SERVER_RESOURCE_UNAVAILABLE,           /*!< @brief Fatal Error */
    SYSTEM_EXCEPTION_TYPE_VOD_CLIENT_SESSION_TERMINATED,             /*!< @brief VOD CLIENT SESSION TERMINATED */
    SYSTEM_EXCEPTION_TYPE_VOD_SERVER_SHUTTING_DOWN,                  /*!< @brief VOD SERVER SHUTTING DOWN */
    SYSTEM_EXCEPTION_TYPE_VOD_SERVER_ASSET_DELETED,                  /*!< @brief VOD SERVER ASSET DELETE */
    SYSTEM_EXCEPTION_TYPE_VOD_END_OF_CONTRACT_TERM,                  /*!< @brief VOD END OF CONTRACT TERM */
    SYSTEM_EXCEPTION_TYPE_VOD_METHOD_NOT_ALLOWED,                    /*!< @brief VOD METHOD NOT ALLOWED */
    SYSTEM_EXCEPTION_TYPE_VOD_INVALID_PARAMETER,                     /*!< @brief INVALID PARAMETER */
    SYSTEM_EXCEPTION_TYPE_VOD_INVALID_RANGE,                         /*!< @brief VOD INVALID RANGE */
    SYSTEM_EXCEPTION_TYPE_VOD_INTERNAL_SERVER_ERROR,                 /*!< @brief VOD INTERNAL SERVER ERROR*/
    SYSTEM_EXCEPTION_TYPE_VOD_SESSION_NOT_FOUND,                     /*!< @brief VOD SESSION NOT FOUND */
    SYSTEM_EXCEPTION_TYPE_VOD_UNAUTHORIZED,                          /*!< @brief VOD UNAUTHORIZED */
    SYSTEM_EXCEPTION_TYPE_VOD_NOT_FOUND,                             /*!< @brief VOD NOT FOUND */
    SYSTEM_EXCEPTION_TYPE_VOD_NOT_ENOUGH_BANDWIDTH,                  /*!< @brief VOD NOT ENOUGH BANDWIDTH */
    SYSTEM_EXCEPTION_TYPE_VOD_FATAL_ERROR,                           /*!< @brief VOD FATAL ERROR */
    SYSTEM_EXCEPTION_TYPE_VOD_NEW_SPEED,                             /*!< @brief VOD NEW SPEED */
    SYSTEM_EXCEPTION_TYPE_VOD_TICKET_EXPIRED,                        /*!< @brief VOD TICKET EXPIRED */
    SYSTEM_EXCEPTION_TYPE_VOD_FORBIDDEN,                             /*!< @brief VOD Forbidden */
    SYSTEM_EXCEPTION_TYPE_VOD_PROTOCOL_ERROR,                        /*!< @brief VOD Protocol Error*/
    SYSTEM_EXCEPTION_TYPE_VOD_REQUEST_NOT_ACCEPTABLE,                /*!< @brief VOD Request not Acceptable*/
    SYSTEM_EXCEPTION_TYPE_VOD_UNSUPPORTED_CONTENT_TYPE,              /*!< @brief VOD Content type not supported*/
    SYSTEM_EXCEPTION_TYPE_VOD_UNSUPPORTED_TRANSPORT,                 /*!< @brief VOD Transport not supported*/
    SYSTEM_EXCEPTION_TYPE_VOD_UNREACHABLE,                           /*!< @brief VOD Unreachable*/
    SYSTEM_EXCEPTION_TYPE_VOD_TEMP_UNAVAILABLE,                      /*!< @brief VOD Temp unavailable */
    SYSTEM_EXCEPTION_TYPE_VOD_NOT_IMPLEMENTED,                       /*!< @brief VOD not implemented*/
    SYSTEM_EXCEPTION_TYPE_VOD_UNSUPPORTED_VERSION,                   /*!< @brief VOD Unsupported version*/
    SYSTEM_EXCEPTION_TYPE_VOD_UNSUPPORTED_OPTION,                    /*!< @brief VOD Unsupported option*/
    SYSTEM_EXCEPTION_TYPE_VOD_HEART_BEAT_MISSED,                     /*!< @brief VOD Client Heart Beat not received by server*/
    SYSTEM_EXCEPTION_TYPE_RETUNE,                                    /*!< @brief System exception Retune*/
    SYSTEM_EXCEPTION_TYPE_PROGRAM_NOT_AVAILABLE,                     /*!< @brief Program not available */
    SYSTEM_EXCEPTION_TYPE_VOD_PLAYBACK_PROBLEM,                      /*!< @breif VOD Client Playback is not proper, not recevied properly from playback server*/
    SYSTEM_EXCEPTION_TYPE_CHANNEL_OR_EVENT_NOT_RECORDABLE,           /*!< @brief SYSTEMEXCEPTION definition which indicates that the channel is currently not recordable*/
    SYSTEM_EXCEPTION_TYPE_STREAM_BUFFER_THRESHOLD_CROSSED,           /*!< @brief SYSTEMEXCEPTION definition which indicates that the stream buffer threshold is crossed*/
    SYSTEM_EXCEPTION_TYPE_MISSING_AUDIO_PID,                         /*!< @brief missing audio PID */
    SYSTEM_EXCEPTION_TYPE_SERVICE_NOT_SUBSCRIBED,                    /*!< @brief Service is not Entitled */
    SYSTEM_EXCEPTION_TYPE_NO_PERMISSION_FOR_SUBSTITUTION,            /*!< @brief SYSTEMEXCEPTION definition which indicates no permission for substitution */
    SYSTEM_EXCEPTION_TYPE_SERVER_UNREACHABLE,                        /*!< @brief SYSTEMEXCEPTION definition which indicates server unreachable */
    SYSTEM_EXCEPTION_TYPE_MAX_SMOOTH_STREAM_TO_HTTP_EXCEEDED,        /*!< @brief System exception to indicate max smooth stream to http exceeded*/
    SYSTEM_EXCEPTION_TYPE_SAC_SECURITY_ERROR,                        /*!< @brief System exception to indicate LastSacSessionStatus of SGW Security Error*/
    SYSTEM_EXCEPTION_TYPE_SAC_DRMA_TIMEOUT,                          /*!< @brief System exception to indicate DRMA is not activated within CTM’s timeout period  */
    SYSTEM_EXCEPTION_TYPE_SAC_VGDRM_TIMEOUT,                         /*!< @brief System exception to indicate LastSacSessionStatus of SAC Timeout and DRMA is inactive */
    SYSTEM_EXCEPTION_TYPE_SAC_DEFAULT_COM_ERROR,                     /*!< @brief System exception to indicate Default SGW comms error */
    SYSTEM_EXCEPTION_TYPE_SAC_DEFAULT_SGW_BUSY,                      /*!< @brief System exception to indicate Default SGW busy */
    SYSTEM_EXCEPTION_TYPE_SAC_APP_SGW_COM_ERROR,                     /*!< @brief System exception to indicate CTM’s SAC retries have been exhausted.*/
    SYSTEM_EXCEPTION_TYPE_SAC_APP_SGW_BUSY,                          /*! <@brief System exception to indicate HTTP returns with a LastSacSessionStatus of SGW Busy and CTM’s SAC retries have been exhausted */
    SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED_SAC_FAILURE,                /*!< @brief System exception to indicate SAC failure when Stopped by the viewer*/
    SYSTEM_EXCEPTION_TYPE_VIEWER_BOOKING_USER_DELETED_ALL,           /*!< @brief System exception to indicate delete all processing*/
    SYSTEM_EXCEPTION_TYPE_ASSET_NOT_REPORTED_VIEWED,                 /*!< @brief System exception to indicate failure in reporting an asset as viewed to the headend .*/
    SYSTEM_EXCEPTION_TYPE_PLAYLIST_NOT_AVAILABLE,                    /*!< @brief System exception to indicate playlist not available */
    SYSTEM_EXCEPTION_TYPE_LICENSE_SERVICE_UNAVAILABLE,               /*!< @brief system exception to indicate there is error while getting license from DRM */
    SYSTEM_EXCEPTION_TYPE_LAST
} SYSTEM_EXCEPTION_Type;


/* @} */

#endif /* SYSTEM_EXCEPTION_H_ */
