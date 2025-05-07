/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  Player
*  File Name           :  apiplay.h
*  Author              :  J Harish Prabhu
*  Originated          :  September 14,2005
*
*  Description         :  Player interface provided by MH Core.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef APIPLAY_H
#define APIPLAY_H


/*! \file apiplay.h
 *  \brief API for  IP Player interface.
 *
 *  IP Player interface provided by MediaHighway Core.
 *
 */


/*! \ingroup apiplay_defines
* @{
*/

#define CLEAR_VOD_ASSET  (1) /*!< Video on demand asset clearing */
#define TRAILER          (2) /*!<  Trailer */

/*! @} */


/*******************************************************
 *    Data structure/type definitions                       *
 *******************************************************/
 /*! \ingroup apiplay_typedefs
 * @{
 */
/*! \brief  Structure to store parameters to create IP session */
typedef struct ip_session_create_info
{
    UBYTE    *fecm;
    USHORT    fecm_len;
    UBYTE    *assetID;
    USHORT    assetID_len;
    ULONG     flags;
}IP_SESSION_CREATE_INFO;

typedef struct _cisco_specific_session_params
{
    UBYTE   *offering_id;
    USHORT   offering_id_len;
    UBYTE   *srm_url;         /* SRM URL as obtained from OIG */
    USHORT   srm_url_length;
}CISCO_SPECIFIC_SESSION_PARAMS;

/*! \brief  Parameters of specific cisco related sessions   */
typedef struct _tandberg_cisco_specific_session_params
{
    UBYTE *service_name;
    USHORT service_name_length;
    UBYTE   *offering_id;
    USHORT  offering_id_len;
}TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS;

/*! \brief   Types of VOD vendors and specific parameters if any */
typedef enum _vod_vendor_type
{
    CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO = 0,
    CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS,
    IP_VOD_VENDOR_TYPE_BITBAND,
    VOD_VENDOR_TYPE_XTEND,
    IP_VOD_VENDOR_TYPE_TANDBERG_CISCO,
    VOD_VENDOR_TYPE_INVALID = 0xFFFFFFFF
}VOD_VENDOR_TYPE;

/*! \brief   Information for creation of Cable related Video On Demand(VOD) sessions*/
typedef struct _cable_vod_session_create_info
{
    UBYTE    *fecm;
    USHORT    fecm_len;
    UBYTE    *assetID;
    USHORT    assetID_len;
    ULONG     flags;
    ULONG     group_id;
    VOD_VENDOR_TYPE	 vendor_type;
/*! \brief    VOD Vendor Specific Params */
    union
    {
        TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS params;
        CISCO_SPECIFIC_SESSION_PARAMS cisco_session_params;
    }vod_vsp;
}CABLE_VOD_SESSION_CREATE_INFO;

/*! \brief   Types of players*/
typedef enum
{
    IP_PLAYER = 0,
    VOD_IP_PLAYER = 0,
    VOD_CABLE_PLAYER,
    HTTP_PLAYER
} PLAYER_TYPE;

/*! \brief    Generic session creation info structure  */
typedef union
{
    IP_SESSION_CREATE_INFO ip_session_create_info;
    CABLE_VOD_SESSION_CREATE_INFO cable_vod;
} SESSION_CREATE_INFO;

/*! \brief    Sort type for getting IP Catalogue from OIG */
typedef enum
{
    SORT_A_Z = 0,
    SORT_BOUQUET_ORDER
} IP_CATALOG_SORT_TYPE;

/*! \brief   Type of event references */
typedef enum
{
  EVENT_REF_TAG_DVB = 0
}EVENT_REF_TYPE;

/*! \brief   Generic event reference*/
typedef struct generic_event_ref
{
    UBYTE tag; /*!< Event reference type */
    union
    {
        DVB_EVENT_REF    dvb_ref;
    }event_ref;
} GENERIC_EVENT_REF;

/*! \brief   VOD event reference  */
typedef struct vod_event_ref
{
    GENERIC_EVENT_REF ev_ref; /* Event reference */
    NDS_TIME    start_date_time;
} VOD_EVENT_REF;

#define MAX_EVENT_NAME_LEN (255) /*!< Maximum even name length */

/*! \brief   VOD Program structure */
typedef struct vod_program
{
    UBYTE  event_name[MAX_EVENT_NAME_LEN];  /*!< Event name */
    UBYTE  event_genre;     /*!< Genre and Sub-genre */
    UBYTE  event_content;   /*!< Content rating */
    UBYTE  event_rating; /*!< Parental rating */
    ULONG  event_duration; /*!< Event duration */
    VOD_EVENT_REF vod_ref; /*!< VOD Event reference */
} VOD_PROGRAM;

/*! \brief   Type of Program Groups   */
typedef enum program_group_type
{
	SERIES
} PROGRAM_GROUP_TYPE;

/*! \brief  Filter type for getting Groups from OIG */
typedef enum content_delivery_filter
{
	BROADCAST_AND_ONDEMAND,
	BROADCAST_ONLY,
	ONDEMAND_ONLY
} CONTENT_DELIVERY_FILTER;

/*! \brief    Direction to search groups or episodes */
 typedef enum program_group_search_direction
   {
	FORWARD,
	BACKWARD
   } PROGRAM_GROUP_SEARCH_DIRECTION;

/*! \brief  IP Group List Request structure  */
typedef struct ip_group_list_request
{
	UBYTE  *sort_string;
	PROGRAM_GROUP_TYPE  group_type;
	CONTENT_DELIVERY_FILTER  content_filter;
	PROGRAM_GROUP_SEARCH_DIRECTION  direction;
	BOOLEAN  include_current;
	BOOLEAN  filter_by_sub_genre;
	USHORT    group_id;
	USHORT    bouquet_id;
	UBYTE       filter_genre;             /* Sub Genre - Genre */
	UBYTE       sort_string_length;
} IP_GROUP_LIST_REQUEST;

/*! \brief   IP Group List Response structure  */
typedef struct ip_group_list_response
{
	UBYTE     group_name[MAX_EVENT_NAME_LEN];
	USHORT  group_id;
	UBYTE     group_name_length;
} IP_GROUP_LIST_RESPONSE;

/*! \brief   IP Group Event List Request structure  */
typedef struct ip_group_event_list_request
{
	UBYTE   event_title[MAX_EVENT_NAME_LEN];
	DVB_EVENT_REF   event_ref;
	CONTENT_DELIVERY_FILTER content_filter;
	PROGRAM_GROUP_TYPE group_type;
	PROGRAM_GROUP_SEARCH_DIRECTION direction;
	BOOLEAN  include_current;
	USHORT    group_id;
	USHORT    episode_no;
} IP_GROUP_EVENT_LIST_REQUEST;

/*! \brief    IP Group Event List Response structure*/
 typedef struct ip_group_event_list_response
 {
	UBYTE      event_title[MAX_EVENT_NAME_LEN];
	DVB_EVENT_REF event_ref;
	NDS_TIME  start_date_time;
	ULONG     event_duration;
	USHORT   episode_no;
	UBYTE      title_length;
	UBYTE      event_genre;     /*genre and sugenre */
	UBYTE      event_content;
	UBYTE      parental_rating;
} IP_GROUP_EVENT_LIST_RESPONSE;

/*! \brief   Different status of player stream*/
typedef enum
{
    STREAM_NOT_STARTED = 0,
    STREAM_PLAY,
    STREAM_PAUSED,
    STREAM_FF,
    STREAM_REWIND,
    STREAM_STOPPED,
    STREAM_REACHED_START,
    STREAM_REACHED_END,
    STREAM_ERROR
} PLAYER_STREAM_STATUS;

/*! \brief   Types of IP player parameters*/
typedef enum _player_parameter_type
{
    PLAYER_PARAM_TYPE_PLAYER_TYPE  = 0,
    PLAYER_PARAM_TYPE_VOD_SERVER_URL,   /*Vod Server URL */

    /* Deprecated - Use PLAYER_PARAM_TYPE_DELIVERY_INFO
       instead of PLAYER_PARAM_TYPE_TUNING_INFO */
    PLAYER_PARAM_TYPE_TUNING_INFO,
    PLAYER_PARAM_TYPE_VOD_EVENT_REF,
    PLAYER_PARAM_TYPE_DELIVERY_INFO,  /* Get */
    PLAYER_PARAM_TYPE_ASSET_FECM,   /* Set */
    PLAYER_PARAM_TYPE_ASSET_PHYSICAL_CONTENT_ID,
    PLAYER_PARAM_TYPE_ASSET_PROGRAMME_ID, /* Set */
    PLAYER_PARAM_TYPE_VENDOR_SPECIFIC,      /* Set */
    PLAYER_PARAM_TYPE_ENABLE_STREAM_ROUTING,  /* Set */
    PLAYER_PARAM_TYPE_VOD_SERVICE_GROUP_ID, /* set */
    PLAYER_PARAM_TYPE_ASSET_FLAGS,
    PLAYER_PARAM_TYPE_AVG_STREAM_BITRATE_BPS,      /* Set */
    PLAYER_PARAM_TYPE_CONTENT_URL,                          /* Set */
    PLAYER_PARAM_TYPE_CONTENT_DURATION,                 /* Set */
    PLAYER_PARAM_TYPE_CONTENT_SIZE,                         /* Set */
    PLAYER_PARAM_TYPE_CONTENT_FORMAT                     /* Set */

}PLAYER_PARAMETER_TYPE;

/*! \brief   Event payloads,url parameters for IP player server  */
typedef struct _player_parameter_vod_server_url
{
    UBYTE *vod_server_url;
    UBYTE vod_server_url_length;
}PLAYER_PARAMETER_VOD_SERVER_URL;

/*! \brief   Parameter for IP player tuning inforamtion*/
typedef struct _player_parameter_tuning_info
{
    ULONG tuning_freq;
    ULONG symbol_rate;
    UBYTE modulation;
}PLAYER_PARAMETER_TUNING_INFO;

/*! \brief   FECM required for session creation */
typedef struct _player_parameter_asset_fecm
{
    UBYTE    *fecm;
    USHORT    fecm_len;
}PLAYER_PARAMETER_ASSET_FECM;

/*! \brief   Asset Physical Content ID */
typedef struct _player_parameter_phys_content_id
{
    UBYTE    *physical_content_id;
    USHORT    physical_content_id_len;
}PLAYER_PARAMETER_ASSET_PHYS_CONTENT_ID;

typedef TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS CABLE_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS;
typedef CISCO_SPECIFIC_SESSION_PARAMS CABLE_TRAXIS_CISCO_SPECIFIC_SESSION_PARAMS;
typedef TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS IP_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS;

typedef struct _player_parameter_vendor_specific
{
    VOD_VENDOR_TYPE vendor_type;

/*! \brief    VOD Vendor Specific Params */
    union
    {
        CABLE_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS cab_tdg_cis;
        CABLE_TRAXIS_CISCO_SPECIFIC_SESSION_PARAMS cab_trx_cis;
        IP_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS  ip_tdg_cis;
    }vod_vsp;
}PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC;

typedef DELIVERY_DESC PLAYER_PARAMETER_DELIVERY_INFO;

/*! \brief   Event reference for IP player parameters */
typedef struct _player_parameter_event_ref
{
    GENERIC_EVENT_REF event_ref;
}PLAYER_PARAMETER_EVENT_REF;

typedef struct _player_parameter_content_url
{
    UBYTE *url;				/*! \brief    URL of the content */
    UBYTE url_length;		/*! \brief    string length of the above parameter */
}PLAYER_PARAMETER_CONTENT_URL;

typedef struct _player_parameter_avg_stream_bitrate_Bps
{
    ULONG bitrate_Bps;	/*! \brief  Bytes per second */
}PLAYER_PARAMETER_AVG_STREAM_BITRATE_BPS;

typedef struct _player_parameter_content_duration
{
    ULONG duration;    /*! \brief   in seconds */
}PLAYER_PARAMETER_CONTENT_DURATION;

typedef struct _player_parameter_content_size
{
    UBYTE  *size;           /*! \brief  content size in bytes (To accomadate bigger sizes like 1GB, 2GB, etc., string format is used) */
    UBYTE   size_length;    /*! \brief  string length of the above parameter */
}PLAYER_PARAMETER_CONTENT_SIZE;

typedef enum _content_format_type
{
    CONTENT_FORMAT_TYPE_UNKNOWN = 0,
    CONTENT_FORMAT_TYPE_MPEG2_TS            /*! \brief  MPEG2 TS format */
}CONTENT_FORMAT_TYPE;

typedef struct _player_parameter_content_format
{
    CONTENT_FORMAT_TYPE format;             /*! \brief  content format type */
}PLAYER_PARAMETER_CONTENT_FORMAT;


/*! \brief   Parameters for IP player :Video on Demand(VOD) server url,
event reference, and tuning information */
typedef union _player_parameter
{
    PLAYER_TYPE player_type;
    PLAYER_PARAMETER_VOD_SERVER_URL vod_server_url;
    PLAYER_PARAMETER_EVENT_REF vod_event_ref;
    PLAYER_PARAMETER_TUNING_INFO tuning_info;
    PLAYER_PARAMETER_DELIVERY_INFO delivery_info;
    PLAYER_PARAMETER_ASSET_FECM fecm;
    PLAYER_PARAMETER_ASSET_PHYS_CONTENT_ID phys_cont_id;
    PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC vod_vendor_params;
    ULONG asset_programme_id;
    BOOLEAN enable_stream_routing;
    ULONG vod_service_group_id;
    ULONG asset_flags;
    PLAYER_PARAMETER_AVG_STREAM_BITRATE_BPS  content_bitrate;
    PLAYER_PARAMETER_CONTENT_URL                    content_url;
    PLAYER_PARAMETER_CONTENT_DURATION           content_duration;
    PLAYER_PARAMETER_CONTENT_SIZE                   content_size;
    PLAYER_PARAMETER_CONTENT_FORMAT              content_format;

}PLAYER_PARAMETER;

/*! \brief  Event  Payloads for IP player session for successful case */
typedef struct pl_player_session_create_success
{
    ULONG        player_handle;     /*!< Player handle */
    ULONG        session_handle;    /*!< Session handle */
    const UBYTE *contentLocation;   /*!< Content location information */
    USHORT       contentLocation_len; /*!< Length of Content URL info*/
} PL_PLAYER_SESSION_CREATE_SUCCESS;

/*! \brief  Event  Payloads for IP player session for failure cases  */
typedef struct pl_player_session_create_failure
{
    ULONG    player_handle;   /*!< Player handle */
    ULONG    session_handle; /*!< Session handle */
    USHORT   error_code; /*!< Player failure code */
    USHORT   srm_error_code; /*!< SRM error code */
} PL_PLAYER_SESSION_CREATE_FAILURE;

/*! \brief  Event payloads for IP player once the session is confirmed to be destroyed*/
typedef struct pl_player_session_destroy_success
{
    ULONG    player_handle;   /*!< Player handle */
    ULONG    session_handle; /*!< Session handle */
} PL_PLAYER_SESSION_DESTROY_SUCCESS;

/*! \brief   Event payloads for IP player once the session is confirmed
                 not to be destroyed */
typedef struct pl_player_session_destroy_failure
{
    ULONG    player_handle;   /*!< Player handle */
    ULONG    session_handle; /*!< Session handle */
    USHORT   error_code;     /*!< Player Failure Code */
} PL_PLAYER_SESSION_DESTROY_FAILURE;

/*! \brief  Event patloads for IP palyer session success  */
typedef struct pl_player_play_success
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
} PL_PLAYER_PLAY_SUCCESS;

/*! \brief    Event patloads for IP palyer session failure  */
typedef struct pl_player_play_failure
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
    USHORT     error_code; /*!< Player Failure Code*/
} PL_PLAYER_PLAY_FAILURE;

/*! \brief    Event payloads for stopping the IP palyer session successfully  */
typedef struct pl_player_stop_success
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
} PL_PLAYER_STOP_SUCCESS;

/*! \brief     Event payloads on occurence of failure while stopping
                   the IP palyer session  */
typedef struct pl_player_stop_failure
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
    USHORT   error_code; /*!< Player Failure Code*/
} PL_PLAYER_STOP_FAILURE;

/*! \brief  Event payloads for IP player on success on setting session position  */
typedef struct pl_player_set_position_success
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
} PL_PLAYER_SET_POSITION_SUCCESS;

/*! \brief   Event payloads for IP player on failure on setting session position   */
typedef struct pl_player_set_position_failure
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
    ULONG    current_pos    ; /*!< Current position */
    USHORT   error_code; /*!< Player Failure Code*/
} PL_PLAYER_SET_POSITION_FAILURE;

/*! \brief   Event payloads for success on setting stream for IP player */
typedef struct pl_player_set_speed_success
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
} PL_PLAYER_SET_SPEED_SUCCESS;

/*! \brief   Event payloads for failure on setting stream for IP player */
typedef struct pl_player_set_speed_failure
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
    USHORT   error_code;   /*!< Player Failure Code*/
} PL_PLAYER_SET_SPEED_FAILURE;

/*! \brief   Event payloads for status change while setting stream for IP player */
typedef struct pl_player_stream_status_change
{
    ULONG player_handle;
    ULONG session_handle;
    USHORT stream_status;
} PL_PLAYER_STREAM_STATUS_CHANGE;

/*! @} */

/**************
 *  Defines   *
 **************/

/*! \ingroup apiplay_general_defines
 * @{
 */

#define CURRENT_POSITION    0x80000000
                            /*!< Address of the current position */
#define END_POSITION        0x7FFFFFFF
                            /*!<  Address of the end position  */

#define PLAYER_SEEK_SET     (0)
                           /*!<  Seek set position of the IP player */
#define PLAYER_SEEK_CUR     (1)
                        /*!<  current seek position of the IP player */
#define PLAYER_SEEK_END     (2)
                            /*!<   End seek position of IP player*/
 /*! @} */

 /*! \ingroup apiplay_general_error_codes
  * @{
  */

#define SESSION_OPEN_ERROR   (4)  /*!<  Error on opening the session */
#define IP_NOT_SUPPORTED     (5)  /*!<  Failure of IP support */
#define IP_CONNECTIVITY_LOST (6)  /*!<  lose of IP connection  */
/*! @} */

/*! \ingroup apiplay_catalogue_error
  *
  *  \brief  These error values are from the STB implementation of OOB SI for RCN
  *
  * @{
  */
#define DEMAND_SI_ERROR                 (10)
                     /*!<Errors occurence on demand of service information */
#define INVALID_FILENAME                (DEMAND_SI_ERROR + 1)
                                          /*!< filename given is invalid   */
#define ON_DEMAND_SERVER_NOT_SET        (DEMAND_SI_ERROR + 2)
                                       /*!< Server is not set on demand  */
#define RETURN_BUFFER_NOT_VALID         (DEMAND_SI_ERROR + 3)
                                               /*!< Invalid return buffer */
#define MEMORY_REQUEST_ERROR            (DEMAND_SI_ERROR + 4)
                               /*!< Occurence of Error on memory request  */
#define ON_DEMAND_SERVERS_NOT_AVAILABLE (DEMAND_SI_ERROR + 5)
                                  /*!<  Unavailabilty of servers on demand */
#define TFTP_REQUEST_ERROR              (DEMAND_SI_ERROR + 6)
                   /*!<  Error on requesting TFTP(Trivial file transfer protocol) */
#define TFTP_BAD_REQUEST                (DEMAND_SI_ERROR + 7)
                          /*!< Invalid request of trivial file transfer protocol  */
/*! @} */

/*! \ingroup apiplay_player_error_codes
  * @{
  */

#define IP_PLAYER_ERROR                  (0x100)
                                    /*!< Error for setting IP player */
#define IP_PLAYER_MEMORY_ERROR           (IP_PLAYER_ERROR + 1)
                                    /*!< Error on IP player memory */
#define IP_PLAYER_SOCKET_ERROR           (IP_PLAYER_ERROR + 2)
                                    /*!< Error of socket of IP player*/
#define IP_PLAYER_INTERN_ERROR           (IP_PLAYER_ERROR + 3)
                                    /*!< Internal error on IP palyer  */
#define IP_PLAYER_CRITICAL_ERROR         (IP_PLAYER_ERROR + 4)
                                    /*!< Critical error of IP player  */
#define IP_PLAYER_CLIENT_CREATE_FAILURE  (IP_PLAYER_ERROR + 5)
                                    /*!< Failure created by IP player client */
#define IP_PLAYER_MAX_PLAYERS_CREATED    (IP_PLAYER_ERROR + 6)
                                    /*!< Player error on application trying to create more players than configured */
#define IP_PLAYER_INVALID_SESSION        (IP_PLAYER_ERROR + 7)
                                    /*!< Invalid session of IP player */
#define IP_PLAYER_MAX_SESSIONS_CREATED   (IP_PLAYER_ERROR + 8)
                                    /*!< Player error on application trying to create more sessions than configured for a player*/
#define IP_PLAYER_INVALID_CLIENT_HANDLE  (IP_PLAYER_ERROR + 9)
                                    /*!< player error when application uses an INVALID player handle / session handle */
#define IP_PLAYER_SVM_INTERN_ERROR       (IP_PLAYER_ERROR + 10)
                                    /*!< Error for Player when comes across a problem with Service Monitor */
#define IP_PLAYER_CLOSE_FAILURE          (IP_PLAYER_ERROR + 11)
                                    /*!< Player error code if not able to close a particular player or player session properly */


#define IP_PLAYER_SRM_ERROR                        (0x200)
                                    /*!< Error of SRM of IP player */
#define IP_PLAYER_SRM_NOT_AVAILABLE                (IP_PLAYER_SRM_ERROR + 1)
                                    /*!< Unavailability of IP player SRM  */
#define IP_PLAYER_SRM_REQUEST_TIMED_OUT            (IP_PLAYER_SRM_ERROR + 2)
                                    /*!< Time out of IP player SRM request  */
#define IP_PLAYER_SRM_INVALID_SGP_ERROR            (IP_PLAYER_SRM_ERROR + 3)
                                    /*!< Invalid SRM error due to SGP */
#define IP_PLAYER_SRM_NO_BANDWIDTH_ERROR           (IP_PLAYER_SRM_ERROR + 4)
                                    /*!< Error code for player if SRM finds that there is no bandwidth available for the current session */
#define IP_PLAYER_SRM_AUHORISATION_ERROR           (IP_PLAYER_SRM_ERROR + 5)
                                    /*!< Error code for player if SRM finds that the STB is unauthorized for the session */
#define IP_PLAYER_SRM_INVALID_ASSET_ERROR          (IP_PLAYER_SRM_ERROR + 6)
                                    /*!< Error code for player if SRM finds that the asset requested is invalid */
#define IP_PLAYER_SRM_INFO_UNAVAILABLE             (IP_PLAYER_SRM_ERROR + 7)
                                    /*!< Player error code if unable to get the SRM information like ip address and port number */
#define IP_PLAYER_SRM_NAME_RESOLUTION_FAILED       (IP_PLAYER_SRM_ERROR + 8)
                                    /*!< Player error code for failure to resolve the DNS name of SRM */
#define IP_PLAYER_ICHANNEL_INFO_UNAVAILABLE        (IP_PLAYER_SRM_ERROR + 9)
                                    /*!< Player error code if unable to get the ICHANNEL information like ip address and port number */
#define IP_PLAYER_ICHANNEL_CONNECT_ERROR           (IP_PLAYER_SRM_ERROR + 10)
                                    /*!< Player error code incase of connection failure with ICHANNEL */
#define IP_PLAYER_ICHANNEL_NAME_RESOLUTION_FAILED  (IP_PLAYER_SRM_ERROR + 11)
                                    /*!< Player error code for failure to resolve the DNS name of ICHANNEL */



#define IP_PLAYER_SRV_REP_ERROR               (0x300)
                                    /*!< Error on server connection  */
#define IP_PLAYER_SRV_REP_UNKNOWN             (IP_PLAYER_SRV_REP_ERROR + 1)
                                    /*!< Unknown server representation  */
#define IP_PLAYER_SRV_REP_CONNECT_ERROR       (IP_PLAYER_SRV_REP_ERROR + 2)
                                    /*!< Error code for player if unable to connect to VOD server */
#define IP_PLAYER_SRV_REP_TIMEOUT             (IP_PLAYER_SRV_REP_ERROR + 3)
                                    /*!< Timeout on server connection */
#define IP_PLAYER_SRV_HEADER_ERROR            (IP_PLAYER_SRV_REP_ERROR + 4)
                                    /*!< Error in IP palyer server-header  */
#define IP_PLAYER_SRV_FIND_RETRIES_ERROR      (IP_PLAYER_SRV_REP_ERROR + 5)
                                    /*!< IP palyer server finds error in retries  */
#define IP_PLAYER_SRV_RECONNECT               (IP_PLAYER_SRV_REP_ERROR + 6)
                                    /*!< Reconnection of IP server  */
#define IP_PLAYER_INVALID_ASSET_ERROR         (IP_PLAYER_SRV_REP_ERROR + 7)
                                    /*!<  Error due to invalid asset */
#define IP_PLAYER_SRV_NO_BANDWIDTH_ERROR      (IP_PLAYER_SRV_REP_ERROR + 8)
                                    /*!< Player error code if VOD server finds that no bandwidth is available to playout the stream */
#define IP_PLAYER_SRV_INFO_UNAVAILABLE        (IP_PLAYER_SRV_REP_ERROR + 9)
                                    /*!< Player error code if unable to get the VOD server information like ip address and port number */
#define IP_PLAYER_SRV_NAME_RESOLUTION_FAILED  (IP_PLAYER_SRV_REP_ERROR + 10)
                                    /*!< Player error code if unable to get the VOD server information like ip address and port number */
#define IP_PLAYER_SETSPEED_ERROR              (IP_PLAYER_SRV_REP_ERROR + 11)
                                    /*!< Player error if vod server was unable to set the speed as required */
#define IP_PLAYER_SET_POSITION_ERROR          (IP_PLAYER_SRV_REP_ERROR + 12)
                                    /*!< Player error if vod server is unable to set the position required */

#define IP_PLAYER_PAS_ERROR                   (0x400)
                                    /*!< Pas error  */
#define IP_PLAYER_FAILED_TO_GET_METADATA      (IP_PLAYER_PAS_ERROR + 1)
                                    /*!< Error for player if STB is unable to get OECM from PAS */
#define IP_PLAYER_PAS_INFO_UNAVAILABLE        (IP_PLAYER_PAS_ERROR + 2)
                                    /*!< Player error code if unable to get the PAS information like ip address and port number */
#define IP_PLAYER_PAS_NAME_RESOLUTION_FAILED  (IP_PLAYER_PAS_ERROR + 3)
                                    /*!< Player error code for failure to resolve the DNS name of PAS */


#define IP_PLAYER_SGW_ERROR                   (0x500)
                                    /*!< Player error code for getting an error which is unknown to player */
#define IP_PLAYER_SGW_CONNECT_ERROR           (IP_PLAYER_SGW_ERROR + 1)
                                    /*!< Player error code if unable to connect to SGW */
#define IP_PLAYER_SGW_AUTHORISATION_ERROR     (IP_PLAYER_SGW_ERROR + 2)
                                    /*!< Player error code if fails to authorize the STB with SGW */
#define IP_PLAYER_SGW_REQUEST_TIMED_OUT       (IP_PLAYER_SGW_ERROR + 3)
                                    /*!< Player error code for getting no response from SGW for a request sent */
#define IP_PLAYER_SGW_INFO_UNAVAILABLE        (IP_PLAYER_SGW_ERROR + 4)
                                    /*!< Player error code if unable to get the SGW information like ip address and port number */
#define IP_PLAYER_SGW_NAME_RESOLUTION_FAILED  (IP_PLAYER_SGW_ERROR + 5)
                                    /*!< Player error code for failure to resolve the DNS name of SGW */

#define IP_PLAYER_PLAYBACK_ERR_BASE         (0x600)
                                    /*!< Base error code for playback errors*/
#define IP_PLAYER_STREAM_NOT_YET_STARTED    (IP_PLAYER_PLAYBACK_ERR_BASE + 1)
                                    /*!< Error code for player if application request for an action while streaming has not yet started */
#define IP_PLAYER_INVALID_STREAM_OPERATION  (IP_PLAYER_PLAYBACK_ERR_BASE + 2)
                                    /*!< Error code for player if application attempts to do an invalid operation on stream */
#define IP_PLAYER_INVALID_POSITION          (IP_PLAYER_PLAYBACK_ERR_BASE + 3)
                                    /*!< Player error for the invalid requested position */
#define IP_PLAYER_INVALID_SPEED              (IP_PLAYER_PLAYBACK_ERR_BASE + 4)
                                    /*!< Player error if requested speed is not allowed */
#define IP_PLAYER_STREAM_ALREADY_STOPPED     (IP_PLAYER_PLAYBACK_ERR_BASE + 5)
                                    /*!< Player error if the requested action cannot be performed as the stream is already stopped */
#define IP_PLAYER_PLAY_OVER_ERROR            (IP_PLAYER_PLAYBACK_ERR_BASE + 6)
                                    /*!< Error on Play over */
#define IP_PLAYER_DATA_RECV_TIMEOUT          (IP_PLAYER_PLAYBACK_ERR_BASE + 7)
                                    /*!< Timeout on data receiving from IP player  */
#define IP_PLAYER_RTP_HEADER_ERROR           (IP_PLAYER_PLAYBACK_ERR_BASE + 8)
                                    /*!< Error in IP Player header */



#define IP_PLAYER_CA_ERR_BASE                (0x700)
                                    /*!< Base error code for CA errors*/
#define IP_PLAYER_TICKET_CREATION_ERROR      (IP_PLAYER_CA_ERR_BASE + 1)
                                    /*!< Player error for failure of the ticket creation with verifier */
#define IP_PLAYER_AUHORISATION_ERROR         (IP_PLAYER_CA_ERR_BASE + 2)
                                    /*!< Error for  player if authorization process with verifier fails */
#define IP_PLAYER_DECRYPTION_FAILURE         (IP_PLAYER_CA_ERR_BASE + 3)
                                    /*!< Error code for player if the verifier is unable to decrypt the stream */
#define IP_PLAYER_INVALID_FECM               (IP_PLAYER_CA_ERR_BASE + 4)
                                    /*!< Error for  player if the verifier finds that FECM passed is invalid */

/*! @} */

/*******************************************************
 *    Player API                                       *
 *******************************************************/
/**************
 * Functions  *
 **************/

/*! \ingroup apiplay_functions
  * @{
  */

/*******************************************************************************
 *
 *  Function Name : APICreatePlayer
 *
 ******************************************************************************/
/*!
 *  \brief               This API is used to create a player of a given type.
 *
 *  \param[in]       type                                       Player type  e.g.: IP_PLAYER

 *  \param[out]     *handle                                  Player handle
 *
 *  \return            STATUS
 *                        OK                                          Player creation successful
 *                        ILLEGAL_PARAMETER               An invalid parameter was passed.
 *                        IP_NOT_SUPPORTED                IP player is not supported.
 *                        FEATURE_NOT_SUPPORTED      Player of specified type(other than IP) is not
 *                                                                      supported or maximum number of players of
 *                                                                      specified type have been already created.
 *
 *  \sa                   apiplay_general_error_codes
 *
 ******************************************************************************/
STATUS APICreatePlayer (PLAYER_TYPE type, ULONG *handle);

/*******************************************************************************
 *
 *  Function Name : APIDestroyPlayer
 *
 ******************************************************************************/
/*!
 *  \brief              This API is used to destroy a player using its handle.
 *
 *  \param[in]       handle                                   Player handle
 *
 *  \return            STATUS
 *                        OK                                         Player deletion successful
 *                        ILLEGAL_PARAMETER              An invalid parameter was passed.
 *                        SESSION_OPEN_ERROR           One or more sessions are open.
 *
 *  \sa                 apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APIDestroyPlayer (ULONG handle);

/*******************************************************************************
 *
 *  Function Name : APIStartPlayerSession
 *
 ******************************************************************************/
/*!
 *  \brief          This API is used to set up and start player session.
 *                  The event EV_PLAYER_SESSION_CREATE_SUCCESS is returned on success.
 *                  The event EV_PLAYER_SESSION_CREATE_FAILURE is returned on failure.
 *
 *  \param[in]         player_handle                      Player handle
 *  \param[in]         session_handle                    session handle
 *
 *  \return              STATUS
 *                          OK                                      Play successful.
 *                          ILLEGAL_PARAMETER           An invalid parameter was passed.
 *
 ******************************************************************************/

STATUS APIStartPlayerSession(ULONG player_handle,
                              ULONG session_handle);

/*******************************************************************************
 *
 *  Function Name : APISetPlayerSessionParameter
 *
 ******************************************************************************/
/*!
 *  \brief            This is a generic function used to set a session parameter
 *                    or a player parameter before a session is started.
 *
 *  \param[in]         player_handle                      Player handle
 *  \param[in]         session_handle                     session handle
 *  \param[in]         parameter_type                     Type of parameter.
 *  \param[in]         *parameter                         The actual parameter value.
 *
 *  \return              STATUS
 *                          OK                      Play successful.
 *                          ILLEGAL_PARAMETER       An invalid parameter was passed.
 *
 ******************************************************************************/
 STATUS APISetPlayerSessionParameter(ULONG player_handle,
                                     ULONG session_handle,
                                     PLAYER_PARAMETER_TYPE parameter_type,
                                     PLAYER_PARAMETER *parameter);

/*******************************************************************************
 *
 *  Function Name : APICreatePlayerSession
 *
 ******************************************************************************/
/*!
 *  \brief                This function is called to set up a session with a player.
 *
 *  \param[in]        player_handle                      Player handle
 *  \param[in]        *session_create_info            This is a structure which contains all parameters
 *                                                                    required to create a session
 *  \param[out]     *session_handle                    Session handle
 *
 *  \return            STATUS
 *                        OK                                       Play successful.
 *                        ILLEGAL_PARAMETER             An invalid parameter was passed.
 *                        IP_CONNECTIVITY_LOST       IP connectivity is not available.
 *
 *  \sa                 apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APICreatePlayerSession (ULONG player_handle,
                               const SESSION_CREATE_INFO *session_create_info,
                               ULONG *session_handle);

/*******************************************************************************
 *
 *  Function Name : APICreatePlayerSessionEx
 *
 ******************************************************************************/
/*!
 *  \brief          Returns a session handle from Player.The session handle
 *                  obtained is used in conjunction with APISetPlayerSessionParameter()
 *                  to set the session parameters and also used in APIStartSession()
 *                  to start a session.This is  synchronous function.
 *
 *  \param[in]      player_handle                      Player handle
 *  \param[out]     *session_handle                     session handle
 *
 *  \return         STATUS
 *                        OK                      Valid Session handle returned.
 *                        ILLEGAL_PARAMETER       An invalid parameter was passed.
 *                        NOT_OK                  Error during session handle creation
 ******************************************************************************/

 STATUS APICreatePlayerSessionEx(ULONG player_handle,
                                  ULONG *session_handle);

/*******************************************************************************
 *
 *  Function Name : APIDestroyPlayerSession
 *
 ******************************************************************************/
/*!
 *  \brief                This function is used for destroying a player session by releasing
 *                          the resources allocated.
 *
 *  \param[in]       player_handle                       Player handle
 *  \param[in]       session_handle                     session handle
 *
 *  \return            STATUS
 *                        OK                                       Play successful.
 *                        ILLEGAL_PARAMETER            An invalid parameter was passed.
 *                        IP_CONNECTIVITY_LOST       IP connectivity is not available.
 *
  *  \sa                 apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APIDestroyPlayerSession (ULONG player_handle, ULONG session_handle);

/*******************************************************************************
 *
 *  Function Name : APIStartPlay
 *
 ******************************************************************************/
/*!
 *  \brief               This function is used for playing entitled content over IP. In the case of IP
 *                        Player for VOD,this function calls the VOD Client API to start streaming and play
 *
 *  \param[in]       player_handle                       Player handle
 *  \param[in]       session_handle                     Session handle
 *  \param[in]       ev_ref                                  reference to the event
 *  \param[in]       *contentLocation                   In the case of IP player, this denotes URLs
 *                                                                    associated with the VOD asset.
 *  \param[in]       contentLocation_len               Length of content URLs information.
 *  \param[in]       start_postion                         position of begin
 *  \param[in]       stop_position                         position where to end
 *  \param[in]       speed_num                           numerator for speed
 *  \param[in]       speed_den                            denominator for speed
 *
 *  \return             STATUS
 *                        OK                                       Play successful.
 *                        ILLEGAL_PARAMETER            An invalid parameter was passed.
 *                        IP_CONNECTIVITY_LOST       IP connectivity is not available.
 *
 *  \sa                apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APIStartPlay (ULONG player_handle,
                     ULONG session_handle,
                     GENERIC_EVENT_REF ev_ref,
                     UBYTE *contentLocation,
                     USHORT contentLocation_len,
                     ULONG start_postion,
                     ULONG stop_position,
                     SHORT speed_num,
                     USHORT speed_den);

/*******************************************************************************
 *
 *  Function Name :APIStopPlay
 *
 ******************************************************************************/
/*!
 *  \brief               This function is used to stop the content being streamed.
 *
 *  \param[in]       player_handle                       Player handle
 *  \param[in]       session_handle                     session handle
 *
 *
 *  \return            STATUS
 *                        OK                                       Play successful.
 *                        ILLEGAL_PARAMETER            An invalid parameter was passed.
 *                        IP_CONNECTIVITY_LOST       IP connectivity is not available.
 *
 *  \sa                apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APIStopPlay (ULONG player_handle, ULONG session_handle);


/*******************************************************************************
 *
 *  Function Name : APISetPosition
 *
 ******************************************************************************/
/*!
 *  \brief               This function is used to change the speed of the content being played.
 *
 *  \param[in]       player_handle                       Player handle
 *  \param[in]       session_handle                     session handle
 *  \param[in]       offset                                   Position in milliseconds
 *  \param[in]       whence
 *
 *  \return            STATUS
 *                        OK                                       Play successful.
 *                        ILLEGAL_PARAMETER            An invalid parameter was passed.
 *                        IP_CONNECTIVITY_LOST       IP connectivity is not available.
 *
 *  \sa                  apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APISetPosition (ULONG player_handle,
                       ULONG session_handle,
                       ULONG offset,
                       UBYTE whence);


/*******************************************************************************
 *
 *  Function Name : APISetSpeed
 *
 ******************************************************************************/
/*!
 *  \brief               This function is used to change the speed of the content being played.
 *
  *  \param[in]       player_handle                       Player handle
 *  \param[in]       session_handle                      session handle
 *  \param[in]       speed_numerator                   Numerator of the speed value
 *  \param[in]       speed_denominator                Denominator of the speed value
 *  \param[in]       position                                 For current position, the parameter should be set
 *                                                                    as CURRENT_POSITION. NOTE: If the position
 *                                                                    parameter is not supported, any value other than
 *                                                                    CURRENT_POSITION will return an
 *                                                                     ILLEGAL_PARAMETER error.
 *
 *  \return            STATUS
 *                        OK                                        Play successful.
 *                        FEATURE_NOT_SUPPORTED 	 Feature is not supported.
 *                        ILLEGAL_PARAMETER             An invalid parameter was passed.
 *                        IP_CONNECTIVITY_LOST        IP connectivity is not available.
 *
 *  \sa                  apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APISetSpeed (ULONG player_handle,
                    ULONG session_handle,
                    SHORT speed_numerator,
                    USHORT speed_denominator,
                    ULONG position);


/*******************************************************************************
 *
 *  Function Name : APIGetPosition
 *
 ******************************************************************************/
/*!
 *  \brief               This function gives the current playback position of the content being
 *                          played in milliseconds
 *
  *  \param[in]       player_handle                       Player handle
 *  \param[in]        session_handle                     session handle
 *  \param[out]     *postion_in_msecs                 Position in milliseconds
 *
 *  \return            STATUS
 *                        OK                                       Play successful.
 *                        ILLEGAL_PARAMETER            An invalid parameter was passed.
 *
 *  \sa                  apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APIGetPosition (ULONG player_handle,
                       ULONG session_handle,
                       ULONG *postion_in_msecs);

/*******************************************************************************
 *
 *  Function Name : APIGetSpeed
 *
 ******************************************************************************/
/*!
 *  \brief                 This function gives the current speed of the content being played
 *
 *  \param[in]         player_handle                      Player handle
 *  \param[in]         session_handle                     session handle
 *  \param[out]      *numerator                           Numerator of speed value
 *  \param[out]      *denominator                        Denominator of speed value
 *
 *  \return              STATUS
 *                          OK                                        Play successful.
 *                          ILLEGAL_PARAMETER             An invalid parameter was passed.
 *
 ******************************************************************************/
 STATUS APIGetSpeed (ULONG player_handle,
                    ULONG session_handle,
                    SHORT *numerator,
                    USHORT *denominator);


/*******************************************************************************
 *
 *  Function Name : APIGetPlayerStreamStatus
 *
 ******************************************************************************/
/*!
 *  \brief                 This function is used to obtain the current status of the stream being played.
 *
 *  \param[in]         player_handle                      Player handle
 *  \param[in]         session_handle                    session handle
 *  \param[out]       *stream_status                    Current status of the stream
 *
 *  \return               STATUS
 *                           OK                                      Play successful.
 *                           ILLEGAL_PARAMETER           An invalid parameter was passed.
 *
 ******************************************************************************/
 STATUS APIGetPlayerStreamStatus (ULONG player_handle,
                                 ULONG session_handle,
                                 PLAYER_STREAM_STATUS *stream_status);


/*******************************************************************************
 *
 *  Function Name : APIGetPlayerError
 *
 ******************************************************************************/
/*!
 *  \brief                 This function is called to obtain the latest IP Player related error condition.
 *
 *  \param[in]         player_handle                      Player handle
 *  \param[in]         session_handle                    session handle
 *  \param[out]       *player_error                      Last session error condition to have occurred
 *
 *
 *  \return              STATUS
 *                          OK                                      Play successful.
 *                          ILLEGAL_PARAMETER           An invalid parameter was passed.
 *
 ******************************************************************************/
 STATUS APIGetPlayerError (ULONG player_handle,
                          ULONG session_handle,
                          USHORT *player_error);

/*******************************************************************************
 *
 *  Function Name : APIGetPlayerSessionParameter
 *
 ******************************************************************************/
/*!
 *  \brief                 This is a generic function used to query a session parameter or a player
 *                          parameter. Example, for Cable VOD, this can be used to obtain the tuning
 *                          parameters obtained as a result of session creation.
 *
 *  \param[in]         player_handle                      Player handle
 *  \param[in]         session_handle                    session handle
 *  \param[in]         parameter_type                   Type of parameter.
 *  \param[out]       *parameter                         The actual parameter value.
 *
 *  \return              STATUS
 *                          OK                                      Play successful.
 *                          ILLEGAL_PARAMETER           An invalid parameter was passed.
 *
 ******************************************************************************/
 STATUS APIGetPlayerSessionParameter(ULONG player_handle,
                                    ULONG session_handle,
                                    PLAYER_PARAMETER_TYPE parameter_type,
                                    PLAYER_PARAMETER *parameter);
/*! @} */

/*******************************************************
 *    Catalogue API                                       *
 *******************************************************/
/*! \ingroup apiplay_catalogue_API_functions
  * @{
  */

/* Get the VOD Catalogue from OIG */
/*******************************************************************************
 *
 *  Function Name : APIIPGetCatalogue
 *
 ******************************************************************************/
/*!
 *  \brief                  This function is used to obtain the VOD Catalogue in the form of a list
 *                            of VOD events, from the OIG.
 *
 *  \param[in]         location                      The Program with respect to which the next/previous
 *                                                            events are to be obtained
 *  \param[in,out]   *max_events               Initially, it is the number of VOD events requested for.
 *                                                            When the function call returns, it contains the number
 *                                                            of events actually obtained.
 *  \param[in]         direction                     0 indicates previous events
 *                                                            1 indicates next events

 *  \param[in]         sort_type                    The list will be sorted according to sort type.
 *  \param[in]         ippv_flag                    If set to one (1) it indicates that the returned list is
 *                                                            to be filtered such that it only contains events
 *                                                            marked as IPPV.
 *  \param[in]         filter_genre                  This parameter specifies the Genre (the first nibble)
 *                                                            and Sub-genre(the second nibble) to filter the list with.
 *  \param[in]         filter_by_sub_genre
 *  \param[in]         bouquet_id                  Bouquet id to filter on. This is an optional parameter.
 *                                                            It should be set to 0x0000 if filtering by
 *                                                            bouquet is not required.
 *  \param[in]         *title_match_string       String match for location point in sorted and filtered
 *                                                            list of events.  Only used if sort_type is A-Z.
 *                                                            Matches the start of the event's sort string at the headend.
 *  \param[in]         title_match_len             Length of title_match_string.
 *  \param[out]       *vod_program           The Catalogue requested for.
 *
 *  \return            STATUS
 *                        OK                                                Play successful.
 *                        FEATURE_NOT_SUPPORTED 	         Feature is not supported.
 *                        ILLEGAL_PARAMETER                      An invalid parameter was passed.
 *                        MEMORY_REQUEST_ERROR             Memory could not be allocated.
 *                        ON_DEMAND_SERVER_NOT_SET     On Demand Server not set
 *                        ON_DEMAND_SERVERS_NOT_AVAILABLE On Demand server is not available
 *                        TFTP_REQUEST_ERROR                    TFTP related error
 *                        IP_CONNECTIVITY_LOST                 IP connectivity is not available.
 *
 *  \sa                  apiplay_general_error_codes
 *                        apiplay_catalogue_error
 ******************************************************************************/
 STATUS APIIPGetCatalogue (VOD_EVENT_REF location,
                          UBYTE *max_events,
                          BOOLEAN direction,
                          IP_CATALOG_SORT_TYPE sort_type,
                          BOOLEAN ippv_flag,
                          UBYTE filter_genre,
                          BOOLEAN filter_by_sub_genre,
                          USHORT bouquet_id,
                          UBYTE *title_match_string,
                          UBYTE title_match_len,
                          VOD_PROGRAM *vod_program);

/* Get the Synopsis of VOD event */
/*******************************************************************************
 *
 *  Function Name : APIIPGetSynopsis
 *
 ******************************************************************************/
/*!
 *  \brief               This function is used to obtain the Synopsis for a VOD program.
 *
 *  \param[in]       content                            The event reference of the program for which
 *                                                               synopsis is required.
 *  \param[in,out]       *synopsis                       The event synopsis data will be filled by this API.
 *                                                                Should be allocated by the caller.
 *  \param[in,out]    *synopsis_len                   Length of the synopsis string
 *
 *  \return            STATUS
 *                        OK                                                Play successful.
 *                        ILLEGAL_PARAMETER                     An invalid parameter was passed.
 *                        MEMORY_REQUEST_ERROR             Memory could not be allocated.
 *                        ON_DEMAND_SERVER_NOT_SET     On Demand Server not set
 *                        ON_DEMAND_SERVERS_NOT_AVAILABLE On Demand server is not available
 *                        TFTP_REQUEST_ERROR                    TFTP related error
 *                        IP_CONNECTIVITY_LOST                 IP connectivity is not available.
 *
 *  \sa                  apiplay_general_error_codes
 *                        apiplay_catalogue_error
 ******************************************************************************/
 STATUS APIIPGetSynopsis (GENERIC_EVENT_REF content,
                         UBYTE *synopsis,
                         USHORT *synopsis_len);


/* Get the FECM associated with VOD event */
/*******************************************************************************
 *
 *  Function Name : APIIPGetFECM
 *
 ******************************************************************************/
/*!
 *  \brief                 This function is used to obtain the FECM associated with a VOD program
 *                           from the OIG server.
 *
 *  \param[in]         content             The DVB event reference of the VOD program for
 *                                                  which FECM data is needed.
 *  \param[out]       *fecm               The FECM data. Should be allocated by the caller.
 *  \param[in,out]   *fecm_len        FECM length.
 *
 *  \return             STATUS
 *                         OK                                                Play successful.
 *                        ILLEGAL_PARAMETER                      An invalid parameter was passed.
 *                        MEMORY_REQUEST_ERROR             Memory could not be allocated.
 *                        ON_DEMAND_SERVER_NOT_SET     On Demand Server not set
 *                        ON_DEMAND_SERVERS_NOT_AVAILABLE On Demand server is not available
 *                        TFTP_REQUEST_ERROR                    TFTP related error
 *                        IP_CONNECTIVITY_LOST                 IP connectivity is not available.
 *
 *  \sa                  apiplay_general_error_codes
 *                        apiplay_catalogue_error
 ******************************************************************************/
 STATUS APIIPGetFECM (GENERIC_EVENT_REF content,
                     UBYTE *fecm,
                     USHORT *fecm_len);

/* Get Asset ID of VOD event */
/*******************************************************************************
 *
 *  Function Name : APIIPGetAssetID
 *
 ******************************************************************************/
/*!
 *  \brief               This function is used to obtain the asset ID associated with a VOD
 *                         event from the OIG Server.
 *
 *  \param[in]          content              The event reference of the VOD event for which
 *                                                   FECM data is needed.
 *  \param[out]       *assetID            The asset ID data. Needs to be allocated by the caller
 *  \param[in,out]    *assetID_len      Asset ID length
 *
 *  \return            STATUS
 *                        OK                                                Play successful.
 *                        ILLEGAL_PARAMETER                      An invalid parameter was passed.
 *                        MEMORY_REQUEST_ERROR             Memory could not be allocated.
 *                        ON_DEMAND_SERVER_NOT_SET     On Demand Server not set
 *                        ON_DEMAND_SERVERS_NOT_AVAILABLE On Demand server is not available
 *                        TFTP_REQUEST_ERROR                    TFTP related error
 *                        IP_CONNECTIVITY_LOST                 IP connectivity is not available.
 *
 *  \sa                  apiplay_general_error_codes
 *                        apiplay_catalogue_error
 ******************************************************************************/
 STATUS APIIPGetAssetID (GENERIC_EVENT_REF content,
                        UBYTE *assetID,
                        USHORT *assetID_len);

/* Get Extended Event Information for the asset */
/*******************************************************************************
 *
 *  Function Name : APIIPGetExtendedEventInformation
 *
 ******************************************************************************/
/*!
 *  \brief                This function is used to obtain the extended event information associated
 *                          with a VOD event from the OIG Server.
 *
 *  \param[in]        content                               The event reference of the VOD event for which
 *                                                                    extended event information is required
 *  \param[in,out]  *extended_event_info          Represents the  obtained extended event information
 *
  *  \return            STATUS
 *                        OK                                                Play successful.
 *                        ILLEGAL_PARAMETER                      An invalid parameter was passed.
 *                        MEMORY_REQUEST_ERROR             Memory could not be allocated.
 *                        ON_DEMAND_SERVER_NOT_SET     On Demand Server not set
 *                        ON_DEMAND_SERVERS_NOT_AVAILABLE On Demand server is not available
 *                        TFTP_REQUEST_ERROR                    TFTP related error
 *                        IP_CONNECTIVITY_LOST                 IP connectivity is not available.
 *
 *  \sa                  apiplay_general_error_codes
 *                        apiplay_catalogue_error
 ******************************************************************************/
 STATUS APIIPGetExtendedEventInformation (GENERIC_EVENT_REF content,
                                         VOD_PROGRAM * extended_event_info);

/* Get Group List from OIG */
/*******************************************************************************
 *
 *  Function Name : APIIPGetGroup
 *
 ******************************************************************************/
/*!
 *  \brief               This function is used to obtain a list of available groups from the OIG.
 *
 *  \param[in]       *group_list_request              Request structure which holds the request to
 *                                                                   obtain the list of groups from OIG.
 *  \param[in,out]  *max_entries                      The maximum number of group entries to
 *                                                                   include in the response
 *  \param[out]      **group_list_response         Response structure which holds the
 *                                                                   response list of groups from OIG
 *
 *  \return            STATUS
 *                        OK                                                Play successful.
 *                        FEATURE_NOT_SUPPORTED 	         Feature is not supported.
 *                        ILLEGAL_PARAMETER                      An invalid parameter was passed.
 *                        MEMORY_REQUEST_ERROR             Memory could not be allocated.
 *                        ON_DEMAND_SERVER_NOT_SET      On Demand Server not set
 *                        ON_DEMAND_SERVERS_NOT_AVAILABLE On Demand server is not available
 *                        TFTP_REQUEST_ERROR                    TFTP related error
 *                        IP_CONNECTIVITY_LOST                 IP connectivity is not available.
 *
 *  \sa                  apiplay_general_error_codes
 *                        apiplay_catalogue_error
 ******************************************************************************/
 STATUS APIIPGetGroup (IP_GROUP_LIST_REQUEST *group_list_request,
                      UBYTE *max_entries,
                      IP_GROUP_LIST_RESPONSE **group_list_response);

/* Get Event List from the matching group */
/*******************************************************************************
 *
 *  Function Name : APIIPGetGroupEventList
 *
 ******************************************************************************/
/*!
 *  \brief               This function is used to obtain a list of events in the matching group
 *                         from the OIG server.
 *
 *  \param[in]       *group_events_request            Request structure which holds the request to
 *                                                                      obtain the list of events in the group from OIG
 *  \param[in,out]       *max_entries                          The maximum number of event entries in the
 *                                                                      group to include in the response.
 *  \param[out]       **group_events_response         Response structure which holds the response l
 *                                                                      ist of events in the group from OIG.
 *
 *  \return            STATUS
 *                        OK                                                Play successful.
 *                        FEATURE_NOT_SUPPORTED 	         Feature is not supported.
 *                        ILLEGAL_PARAMETER                      An invalid parameter was passed.
 *                        MEMORY_REQUEST_ERROR             Memory could not be allocated.
 *                        ON_DEMAND_SERVER_NOT_SET      On Demand Server not set
 *                        ON_DEMAND_SERVERS_NOT_AVAILABLE On Demand server is not available
 *                        TFTP_REQUEST_ERROR                    TFTP related error
 *                        IP_CONNECTIVITY_LOST                 IP connectivity is not available.
 *
 *  \sa                  apiplay_general_error_codes
 *                        apiplay_catalogue_error
 ******************************************************************************/
 STATUS APIIPGetGroupEventList (IP_GROUP_EVENT_LIST_REQUEST *group_events_request,
                               UBYTE *max_entries,
                               IP_GROUP_EVENT_LIST_RESPONSE **group_events_response);
/*! @} */

#endif /* !APIPLAY_H */

