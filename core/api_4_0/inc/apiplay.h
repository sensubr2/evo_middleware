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

#define CLEAR_VOD_ASSET  (0x01) /*!< Video on demand asset clearing */
#define TRAILER          (0x02) /*!<  Trailer */
#define TSTV_ASSET       (0x04) /*!<  TSTV(Time-Shift TV) asset */
#define RESTART_TV       (0x08) /* Restrart TV, ULive01459482 */
#define REQUEST_BUFFER_MAX (8192)
#define AD_REPORTING_EVENT_STRING_LENGTH (16)/*!< AD reporting event_type string length */
/*event string sample formats:event=start, event=firstQuartile, event=midpoint, event:complete, event:impression*/
#define AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH (12)/*!< AD reporting http request status string length */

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
    CABLE_VOD_VENDOR_TYPE_HARMONIC_EVENTIS,
    CABLE_VOD_VENDOR_TYPE_HUAWEI,
    /* CQ899404 */
    VOD_VENDOR_TYPE_SEACHANGE,
    /* ULIVE01105460 */
    IP_VOD_VENDOR_TYPE_HUAWEI,
    VOD_VENDOR_TYPE_INVALID = 0xFFFFFFFF
}VOD_VENDOR_TYPE;

/*! \brief  Types of content type which comes as part of blob in playsession response  , to be used by qt and player plugin*/
typedef enum _drm_content_type
{
    CONTENT_TYPE_UNKNOWN = 0,
    CONTENT_TYPE_VOD     = 1,
    CONTENT_TYPE_LINEAR  = 2
}DRM_CONTENT_TYPE;


/*! \brief  Content source which comes as part of drm info in playsession response  , to be used by qt and player plugin*/
typedef enum _drm_content_source
{
    CONTENT_SOURCE_SYNAMEDIA = 0,
    CONTENT_SOURCE_THIRD_PARTY
}DRM_CONTENT_SOURCE;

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
    HTTP_PLAYER,
    HTTP_LO_PLAYER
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
    STREAM_REACHED_LIVE_PLAY_POINT, /*CQ1258545: [CR][SCTV][Restart TV] Signaling "Restart TV playback meets the LIVE playback point" to Application*/
    STREAM_ERROR
} PLAYER_STREAM_STATUS;

/*! \brief   Different status of player stream*/
typedef enum
{
    PLAYER_STATUS_INVALID = 0,
    PLAYER_GENERATRE_KEY_SESSION_CALLBACK_STATUS_SUCCESS,
    PLAYER_GENERATRE_KEY_SESSION_CALLBACK_STATUS_ERROR
} PLAYER_GENERATRE_KEY_SESSION_CALLBACK_STATUS;

/*! \brief   Types of IP player parameters*/
typedef enum
{   /* CQ961001 */
    /* 00 */    PLAYER_PARAM_TYPE_PLAYER_TYPE  = 0,
    /* 01 */    PLAYER_PARAM_TYPE_VOD_SERVER_URL,               /*Vod Server URL */

    /* Deprecated - Use PLAYER_PARAM_TYPE_DELIVERY_INFO
       instead of PLAYER_PARAM_TYPE_TUNING_INFO */
    /* 02 */    PLAYER_PARAM_TYPE_TUNING_INFO,
    /* 03 */    PLAYER_PARAM_TYPE_VOD_EVENT_REF,
    /* 04 */    PLAYER_PARAM_TYPE_DELIVERY_INFO,                /* Get */
    /* 05 */    PLAYER_PARAM_TYPE_ASSET_FECM,                   /* Set */
    /* 06 */    PLAYER_PARAM_TYPE_ASSET_PHYSICAL_CONTENT_ID,
    /* 07 */    PLAYER_PARAM_TYPE_ASSET_PROGRAMME_ID,           /* Set */
    /* 08 */    PLAYER_PARAM_TYPE_VENDOR_SPECIFIC,              /* Set */
    /* 09 */    PLAYER_PARAM_TYPE_ENABLE_STREAM_ROUTING,        /* Set */
    /* 10 */    PLAYER_PARAM_TYPE_VOD_SERVICE_GROUP_ID,         /* set */
    /* 11 */    PLAYER_PARAM_TYPE_ASSET_FLAGS,
    /* 12 */    PLAYER_PARAM_TYPE_AVG_STREAM_BITRATE_BPS,       /* Set */
    /* 13 */    PLAYER_PARAM_TYPE_CONTENT_URL,                  /* Set */
    /* 14 */    PLAYER_PARAM_TYPE_CONTENT_DURATION,             /* Set */
    /* 15 */    PLAYER_PARAM_TYPE_CONTENT_SIZE,                 /* Set */
    /* 16 */    PLAYER_PARAM_TYPE_CONTENT_FORMAT,               /* Set */
    /* 17 */    PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX,            /* Set */
    /* 18 */    PLAYER_PARAM_TYPE_TSTV_WINDOW,                  /* Get */
    /* 19 */    PLAYER_PARAM_TYPE_HTTP_NO_RESPONSE_TIMEOUT,     /* Set */
    /* 20 */    PLAYER_PARAMETER_START_FROM_BYTE_POSITION,       /* Set */
    /* 21 */    PLAYER_PARAMETER_TYPE_PROVISION_REPONSE,        /* Set */
    /* 22 */    PLAYER_PARAMETER_TYPE_LICENSE_REPONSE,          /* Set */
    /* 23 */    PLAYER_PARAMETER_TYPE_SERVICE_CERTIFICATE_RESPONSE,    /* Set */
    /* 24 */    PLAYER_PARAMETER_TYPE_TP_PLAY_RESPONSE,          /* Set */
    /* 25 */    PLAYER_PARAMETER_TYPE_KEY_DOWNLOAD_RESPONSE     /* Set */
}PLAYER_PARAMETER_TYPE;

/*! \brief   Event payloads,url parameters for IP player server  */
typedef struct _player_parameter_vod_server_url
{
    UBYTE *vod_server_url;
    UBYTE vod_server_url_length;
}PLAYER_PARAMETER_VOD_SERVER_URL;
/*! \brief   Parameter for VOD server URL  inforamtion*/
typedef struct _player_parameter_vod_server_url_ex
{
    UBYTE *vod_server_url;
    USHORT vod_server_url_length;
}PLAYER_PARAMETER_VOD_SERVER_URL_EX;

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


/*! \brief  Parameters of specific eventis related sessions   */
typedef struct _harmonic_eventis_specific_session_params
{
    UBYTE *purchase_token; /* nothing but the asset id provided as string */
    ULONG smart_card_id;
    ULONG stb_serial_no;
}CABLE_HARMONIC_EVENTIS_SPECIFIC_SESSION_PARAMS;

/*! \brief  Parameters for huawei VOD  related sessions   */
typedef struct _huawei_specific_session_params
{
    UBYTE *service_heartbeat_url; /* Null terminated - Service Heartbeat URL */
    UBYTE *vod_qam_ip_addr; /* Null terminated - QAM IP Address */
    UBYTE *vod_qam_ip_port_range; /* Null terminated - QAM IP - Port Range */
    USHORT service_heartbeat_interval; /* Interval between the Service Heartbeat - while VOD Play is in progress */
    UBYTE *http_cookie; /* Null terminated HTTP Cookie field */
} CABLE_HUAWEI_SPECIFIC_SESSION_PARAMS;

/* CQ1105460 */
/*!  \brief  Parameters for huawei IP VOD  related sessions */
typedef struct _ip_huawei_specific_session_params
{
    UBYTE *service_heartbeat_url; /* Null terminated - Service Heartbeat URL */
    USHORT service_heartbeat_interval; /* Interval between the Service Heartbeat - while VOD Play is in progress (in secs) */
    UBYTE *http_cookie; /* Null terminated HTTP Cookie field */
} IP_HUAWEI_SPECIFIC_SESSION_PARAMS;

/* CQ899404 */
/*! \brief  Parameters of specific seachange related sessions   */
typedef struct _seachange_specific_session_params
{
    ULONG stb_serial_no;
    UBYTE *gateway_mac_address; /* Null terminated - VOD server's Gateway MAC address, required only for IP VOD */
}SEACHANGE_SPECIFIC_SESSION_PARAMS;

typedef struct _player_parameter_vendor_specific
{
    VOD_VENDOR_TYPE vendor_type;

/*! \brief    VOD Vendor Specific Params */
    union
    {
        CABLE_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS cab_tdg_cis;
        CABLE_TRAXIS_CISCO_SPECIFIC_SESSION_PARAMS cab_trx_cis;
        IP_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS  ip_tdg_cis;
        CABLE_HARMONIC_EVENTIS_SPECIFIC_SESSION_PARAMS cab_eventis;
        CABLE_HUAWEI_SPECIFIC_SESSION_PARAMS cab_huawei;
        /* CQ899404 */
        SEACHANGE_SPECIFIC_SESSION_PARAMS seachange;
        /* CQ1105460 */
        IP_HUAWEI_SPECIFIC_SESSION_PARAMS  ip_huawei;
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

typedef struct _player_parameter_content_format
{
    CONTENT_FORMAT_TYPE format;             /*! \brief  content format type */
}PLAYER_PARAMETER_CONTENT_FORMAT;

/*! \brief Structure to be used with PLAYER_PARAM_TYPE_TSTV_WINDOW
    to get the TSTV window  start and end time */
typedef struct _player_parameter_tstv_window
{
    ULONG window_start_time;               /* ! \brief start time of the current TSTV window in EPOCH time */
    ULONG window_end_time;                 /* ! \brief end time of the current TSTV window in EPOCH time */
}PLAYER_PARAMETER_TSTV_WINDOW;

/*! \brief   Maximum time till which we will wait before closing the socket
             when the socket is either waiting for connection establishment
             or when it is waiting to get data during a read operation
             default value will be 5000 milliseconds */

typedef struct _player_parameter_http_no_response_timeout
{
    ULONG timeout;

}PLAYER_PARAMETER_HTTP_NO_RESPONSE_TIMEOUT;

/*CQ961001: Feature: Play From Last Viewed Byte Position support for Network Player*/
/*! \brief   This structure informs the last viewed byte position which
             can be used to play the content from that particular position. */
typedef struct _player_parameter_last_viewed_byte_position
{
    UBYTE  *position;               /*! \brief  last viewed position in bytes
                                                (To play from last viewed position)
                                                Should contain only Decimal character(i.e. digit) in position string */

    UBYTE   length;                 /*! \brief  string length of the above parameter (i.e. position)
                                                excluding the terminating NULL character */
}PLAYER_PARAMETER_LAST_VIEWED_BYTE_POSITION;

typedef struct _player_parameter_dash_widevin_service_certificate_response
{
    UBYTE  *response_data;               /*! \brief  service certificate data*/
    uint32_t response_length;             /*! \brief  string length of the above parameter */
    ULONG httpStatus;                   /*! \brief  http response code */
}PLAYER_PARAMETER_DASH_WIDEVINE_SERVICE_CERTIFICATE_RESPONSE;

typedef struct _player_parameter_dash_widevin_provision_response
{
    UBYTE  *response_data;               /*! \brief  last viewed position in bytes
                                                (To play from last viewed position)
                                                Should contain only Decimal character(i.e. digit) in position string */

    uint32_t   response_length;                 /*! \brief  string length of the above parameter (i.e. position)
                                                excluding the terminating NULL character */
}PLAYER_PARAMETER_DASH_WIDEVINE_PROVISION_RESPONSE;

typedef struct _player_parameter_dash_widevin_license_response
{
    UBYTE  *response_data;               /*! \brief  last viewed position in bytes
                                                (To play from last viewed position)
                                                Should contain only Decimal character(i.e. digit) in position string */

    uint32_t   response_length;                 /*! \brief  string length of the above parameter (i.e. position)
                                                excluding the terminating NULL character */
}PLAYER_PARAMETER_DASH_WIDEVINE_LICENSE_RESPONSE;

typedef struct _player_parameter_clearkey_key_response
{
    UBYTE  *response_data;               /*! \Downloaded Key data for Clearkey decryption */

    uint32_t   response_length;                 /*! \brief  string length of the above parameter 
                                                excluding the terminating NULL character */
}PLAYER_PARAMETER_CLEARKEY_KEY_RESPONSE;


typedef struct _player_parameter_current_viewing_video_profile
{
    uint64_t bitrate_Bps;           /*! \brief  bitrate in Bps */
    uint32_t horizontal_resolution; /*! \brief  horizontal resolution */
    uint32_t vertical_resolution;   /*! \brief  vertical resolution */
    BOOLEAN  interlaced;            /*! \brief  scan mode - interlaced OR progressive */
}PLAYER_PARAMETER_CURRENT_VIEWING_VIDEO_PROFILE;

typedef struct _player_parameter_current_playback_bandwidth_Bps
{
    uint32_t observed_bitrate_Bps;     /*! \brief  observed bitrate in Bps */
}PLAYER_PARAMETER_CURRENT_PLAYBACK_OBSERVED_BANDWIDTH_BPS;

typedef struct _player_parameter_tp_http_header
{
    uint32_t http_header_len;       /*! \brief  http header length */
    char    *http_header;           /*! \brief  http header */
}PLAYER_PARAMETER_TP_HTTP_HEADER_INFO;

typedef struct _player_parameter_tp_play_response_
{
    uint32_t num_of_header_info;                            /*! \brief  number of headers in the list */
    PLAYER_PARAMETER_TP_HTTP_HEADER_INFO *http_header_info; /*! List of headerrs */
}PLAYER_PARAMETER_TP_PLAY_RESPONSE;


/*! \brief   Parameters for IP player :Video on Demand(VOD) server url,
event reference, and tuning information */
typedef union _player_parameter
{
    PLAYER_TYPE                                 player_type;
    PLAYER_PARAMETER_VOD_SERVER_URL             vod_server_url;
    PLAYER_PARAMETER_EVENT_REF                  vod_event_ref;
    PLAYER_PARAMETER_TUNING_INFO                tuning_info;
    PLAYER_PARAMETER_DELIVERY_INFO              delivery_info;
    PLAYER_PARAMETER_ASSET_FECM                 fecm;
    PLAYER_PARAMETER_ASSET_PHYS_CONTENT_ID      phys_cont_id;
    PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC        vod_vendor_params;
    ULONG                                       asset_programme_id;
    BOOLEAN                                     enable_stream_routing;
    ULONG                                       vod_service_group_id;
    ULONG                                       asset_flags;
    PLAYER_PARAMETER_AVG_STREAM_BITRATE_BPS     content_bitrate;
    PLAYER_PARAMETER_CONTENT_URL                content_url;
    PLAYER_PARAMETER_CONTENT_DURATION           content_duration;
    PLAYER_PARAMETER_CONTENT_SIZE               content_size;
    PLAYER_PARAMETER_CONTENT_FORMAT             content_format;
    PLAYER_PARAMETER_VOD_SERVER_URL_EX          vod_serv_url_ex;
    PLAYER_PARAMETER_TSTV_WINDOW                tstv_window;
    PLAYER_PARAMETER_HTTP_NO_RESPONSE_TIMEOUT   http_timeout;
    PLAYER_PARAMETER_LAST_VIEWED_BYTE_POSITION  last_viewed_position; /* CQ961001 */
    PLAYER_PARAMETER_DASH_WIDEVINE_SERVICE_CERTIFICATE_RESPONSE dash_wv_service_cert_response;
    PLAYER_PARAMETER_DASH_WIDEVINE_PROVISION_RESPONSE   dash_wv_prov_response;
    PLAYER_PARAMETER_DASH_WIDEVINE_LICENSE_RESPONSE   dash_wv_license_response;
    PLAYER_PARAMETER_TP_PLAY_RESPONSE            play_header_response_params;
    PLAYER_PARAMETER_CLEARKEY_KEY_RESPONSE      clearkey_key_response;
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


/*! \brief  Event payloads for IP player Play initiated  */
typedef struct pl_player_play_initiated
{
    ULONG   player_handle;  /* Identifies Player */
    ULONG   session_handle; /* Identifies Session */

}PL_PLAYER_PLAY_INITIATED;


/*! \brief  Event payloads for IP player session success  */
typedef struct pl_player_play_success
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
} PL_PLAYER_PLAY_SUCCESS;

/*! \brief    Event payloads for IP player session failure  */
typedef struct pl_player_play_failure
{
    ULONG    player_handle;   /*!< Identifies Player */
    ULONG    session_handle;  /*!< Identifies Session */
    ULONG    error_reason;    /*!< Player Error Reason */
    USHORT   error_code;      /*!< Player Failure Code */
} PL_PLAYER_PLAY_FAILURE;

typedef struct pl_player_download_key
{
    ULONG    player_handle;                 /*!< Identifies Player */
    ULONG    session_handle;                /*!< Identifies Session */
    uint8_t  keyUri[REQUEST_BUFFER_MAX];    /*!< URI of key to be downloaded */
    USHORT   keyUriLength;                  /*!< Length of URI */
} PL_PLAYER_DOWNLOAD_KEY;

typedef struct pl_player_ad_started_info
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
    ULONG    start_position; /*!< Identifies start position of Ad */
    ULONG    duration; /*!< Identifies duration of Ad */
} PL_PLAYER_AD_STARTED_INFO;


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
typedef struct pl_player_get_position_success
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
    ULONG    position_in_msec;
} PL_PLAYER_GET_POSITION_SUCCESS;

/*! \brief   Event payloads for IP player on failure on setting session position   */
typedef struct pl_player_get_position_failure
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
    ULONG    current_pos    ; /*!< Current position */
    USHORT   error_code; /*!< Player Failure Code*/
} PL_PLAYER_GET_POSITION_FAILURE;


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
typedef struct pl_player_get_speed_success
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
    SHORT    speed_nem;
    USHORT   speed_den;
} PL_PLAYER_GET_SPEED_SUCCESS;

/*! \brief   Event payloads for failure on setting stream for IP player */
typedef struct pl_player_get_speed_failure
{
    ULONG    player_handle; /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Session */
    USHORT   error_code;   /*!< Player Failure Code*/
} PL_PLAYER_GET_SPEED_FAILURE;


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

/*! \brief   Different server types */
typedef enum _server_type
{
    SRM, /*!< SRM server */
    VOD_SERVER /*!< VOD server */
}SERVER_TYPE;

/*! \brief   Event payloads for ping status for any server of type SERVER_TYPE */
typedef struct pl_player_heartbeat_status
{
    ULONG    player_handle;  /*!< Identifies Player */
    ULONG    session_handle; /*!< Identifies Player Session */
    USHORT   status_code;    /*!< HeartBeat status Code */
    SERVER_TYPE server_type; /*!< Can be SRM , Vod server or any other server */
} PL_PLAYER_HEARTBEAT_STATUS;

/* CQ797568:To Display Buffering OSD during buffer underflow in HTTP player.*/
/*! \brief   Different demux's/decoder's buffer status for the network player  */
typedef enum
{
   BUFFER_UNDERFLOW = 0,        /* When demux/decoder runs out of buffer during NW playback */
   BUFFER_UNDERFLOW_RECOVERED   /* When again demux/decoder has sufficient buffer to playback */

} PLAYER_BUFFER_STATUS;

typedef struct pl_player_buffer_status
{
    ULONG                   player_handle;  /* Identifies Player */
    ULONG                   session_handle; /* Identifies Session */
    PLAYER_BUFFER_STATUS    buffer_status;  /* Buffer status such as BUFFER_UNDERFLOW,
                                               BUFFER_UNDERFLOW_RECOVERED etc */
    void                    *reason;        /* To be used in future */
} PL_PLAYER_BUFFER_STATUS;

typedef enum
{
   PLAYER_COMPONENT_TYPE_VIDEO = 0,
   PLAYER_COMPONENT_TYPE_AUDIO =1,
   PLAYER_COMPONENT_TYPE_SUBTITLE =2

} PLAYER_COMPONENT_TYPE;


typedef struct pl_player_component_status
{
    ULONG                   player_handle;  /* Identifies Player */
    ULONG                   session_handle; /* Identifies Session */
    PLAYER_COMPONENT_TYPE    component_type; 
} PL_PLAYER_COMPONENT_STATUS;

/*! \brief  Event  Payloads for IP player session for successful case */
typedef struct pl_player_service_certificate_request_sucess
{
    ULONG player_handle;     /*!< Player handle */
    USHORT status;
} PL_PLAYER_SERVICE_CERTIFICATE_REQUEST_SUCCESS;

/*! \brief  Event  Payloads for IP player session for successful case */
typedef struct pl_player_license_request_sucess
{
    ULONG player_handle;     /*!< Player handle */
    USHORT status;
    UBYTE licenseResponseData[REQUEST_BUFFER_MAX];   /*!< Content location information 8KB */
    USHORT responseDataLen; /*!< Length of Content URL info*/
} PL_PLAYER_LICENSE_REQUEST_SUCCESS;

/*! \brief  Event  Payloads for IP player session for successful case */
typedef struct pl_player_provision_request_sucess
{
    ULONG player_handle;     /*!< Player handle */
    USHORT status;
    UBYTE provisionResponseData[REQUEST_BUFFER_MAX];   /*!< Content location information  8KB*/
    USHORT responseDataLen; /*!< Length of Content URL info*/
} PL_PLAYER_PROVISION_REQUEST_SUCCESS;


typedef struct pl_player_network_status
{
    uintptr_t player_handle;     /*!< Player handle */
    USHORT status;
}PL_PLAYER_NETWORK_STATUS;

typedef struct pl_player_index_reterival_status
{
    uintptr_t player_handle;     /*!< Player handle */
    USHORT status;
}PL_PLAYER_INDEX_RETERIVAL_STATUS;

typedef struct pl_player_disk_status
{
    uintptr_t player_handle;     /*!< Player handle */
    USHORT status;
}PL_PLAYER_DISK_STATUS;

typedef struct pl_player_video_profile_change
{
    ULONG     player_handle;     /*!< Player handle */
    ULONG    session_handle; /*!< Identifies Session */
    PLAYER_PARAMETER_CURRENT_VIEWING_VIDEO_PROFILE video_profile;
}PL_PLAYER_VIDEO_PROFILE_CHANGE;

typedef struct pl_player_playback_observed_bandwidth_change
{
    ULONG     player_handle;     /*!< Player handle */
    ULONG    session_handle; /*!< Identifies Session */
    PLAYER_PARAMETER_CURRENT_PLAYBACK_OBSERVED_BANDWIDTH_BPS playback_bandwidth;
}PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE;

typedef struct pl_player_abr_asset_info
{
    uint64_t    total_iframe_duration;  /*!< total duration of all Iframes in the asset >*/
    uint32_t    available_iframe_count; /*!< total number of iframes from the asset that are mapped to the seek interval request by application >*/
    BOOLEAN     is_ad_list_changed;     /*!< is there a change in ad list, since last report >*/
}PL_PLAYER_ABR_ASSET_INFO;

/*! \brief   Different status of player while handling ad eventstream callback. */
typedef enum _player_eventstream_event_type
{
    PLAYER_ADBREAK_EVENT,
    PLAYER_AD_TRACKING_EVENT
} PLAYER_EVENTSTREAM_EVENT_TYPE;

typedef struct _player_date_range_instance_params_info
{
    unsigned char *attrId;
    uint32_t attrIdLength;
    unsigned char *attrValue;
    uint32_t attrValueLength;
} PLAYER_DATE_RANGE_INSTANCE_PARAMS_INFO;

/* Below structure can  be used o represent tracking event or adbreak for DASH playback. */
typedef struct _player_date_range_info
{
    unsigned char *classId;
    uint32_t classIdLength;
    unsigned char *id;
    uint32_t idLength;
    unsigned char *classIdValue;
    uint32_t classIdValueLength;
    uint64_t startOffset;
    uint64_t endOffset;
    PLAYER_DATE_RANGE_INSTANCE_PARAMS_INFO *dateRangeParams;
    uint32_t dateRangeParamsCount;
    BOOLEAN isQualified;
} PLAYER_DATE_RANGE_INFO;

/* tracking event/adbreak event Info */
typedef struct _player_eventstream
{
    PLAYER_DATE_RANGE_INFO *dateRangeInfo; /*!< It can be tracking event or adbreak. */
    uint32_t dateRangeCount;
    uint64_t segmentStartTime;
} PLAYER_EVENTSTREAM;

/* tracking event/adbreak event Info */
typedef struct _player_ad_event_info
{
    PLAYER_EVENTSTREAM_EVENT_TYPE eventType;
    unsigned char *id;
    uint32_t idLength;
    uint64_t startPosition;
    uint64_t endPosition;
    unsigned char *message;
    uint32_t messageLength;
    BOOLEAN hasAdStarted;
    BOOLEAN hasReported;
} PLAYER_AD_EVENT_INFO;

typedef struct _player_content_event_info
{
    uint64_t startPosition;
    uint64_t endPosition;
} PLAYER_CONTENT_EVENT_INFO;

typedef struct _player_ad_event_list
{
    uint32_t adEventCount; /*!< Total number of PLAYER_AD_EVENT_INFO in the list */
    PLAYER_AD_EVENT_INFO *adEvent;      /*!< event details for tracking/adbreak events */
    PLAYER_CONTENT_EVENT_INFO contentInfo;   /*!< content details in ongoing playback. eg: start_position and end_position of content.*/
} PLAYER_AD_EVENT_LIST;

/*! \brief  Event  Payloads for ad eventstream info for IP player session  */
typedef struct pl_player_eventStream
{
    ULONG player_handle;     /*!< Player handle */
    PLAYER_EVENTSTREAM eventStream; /*!< event stream info details for tracking event/adbreak event */
} PL_PLAYER_EVENTSTREAM;

/* !!! Note: Any change in this enum needs modifications in
 * AVCU_API_ABR_ASSET_TYPE in avcu_api.h and viceversa.
 * ! \brief  player asset type for IP player session.
 */
typedef enum _player_asset_type
{
    /** The asset type is undefined. */
    PLAYER_ASSET_TYPE_UNDEFINED,
    /** The asset type is a live asset. */
    PLAYER_ASSET_TYPE_LIVE,
    /** The asset type is a VOD asset. */
    PLAYER_ASSET_TYPE_VOD,
    /** The asset has a fixed start point, but the duration is growing. */
    PLAYER_ASSET_TYPE_GROWING_VOD
}PLAYER_ASSET_TYPE;

typedef struct _player_iframe_initlist
{
    uint64_t  periodStartPos;  /* Period Start position */
    uint64_t  periodEndPos;    /* Period End position */
    uint32_t  segmentCount;    /* Available Iframes for the period. */
}PLAYER_IFRAME_INITLIST;

typedef struct _player_iframe_info
{
    uint32_t  iframeInitListCount;            /*!< Total number of Iframe Initlist which is equal to total number of periods in the asset. >*/
    PLAYER_IFRAME_INITLIST  *iframeInitList;  /*!< Periodwise iframe count info along with period startPosition and period endPosition. >*/
    uint32_t  availableIframeCount;           /*!< total number of iframes from the asset that are mapped to the seek interval request by application >*/
    uint64_t  totalIframeDuration;            /*!< total duration of all Iframes in the asset >*/
}PLAYER_IFRAME_INFO;

/* Dash Asset Info from ABR */
typedef struct _player_asset_details
{
    PLAYER_ASSET_TYPE assetType;
    unsigned int assetDurationMs;
    unsigned int trickModeAvailable;
    PLAYER_EVENTSTREAM eventStream;   /*!< event stream Information(tracking events/adbreak events)for the asset being played. */
    PLAYER_IFRAME_INFO  plyrIframeInfo; /*!< Iframe Details >*/
} PLAYER_ASSET_DETAILS;

/*! \brief  Event  Payloads for asset info for IP player session  */
typedef struct pl_player_asset_info
{
    ULONG player_handle;     /*!< Player handle */
    PLAYER_ASSET_DETAILS assetDetails;
} PL_PLAYER_ASSET_DETAILS;

/* !!! Note: Any change in this structure needs modifications in
 * PLAYER_PLAY_STATUS_INFO (uplayer.h) and AVCU_API_PLAY_STATUS_INFO (avcu_api.h)
 */

typedef struct _PLAY_STATUS_INFO
{
    BOOLEAN     is_drm_content;                        /* < ! \brief  Indicate whether content is encrypted or not > */
    uint32_t    total_segment_response_time;           /* < ! \brief  Total segment download response time for all component streams  (Audio/Video/Subtitle) > */
    uint32_t    total_segment_size;                    /* < ! \brief  All ES components downloaded segment bytes > */
    uint32_t    playback_bandwidth;                    /* < ! \brief  Current Observed Bandwidth > */
    double      average_segment_size;                  /* < ! \brief  Average segment size for all the component streams  (Audio/Video/Subtitle) > */
    double      average_segment_time;                  /* < ! \brief  Average of total segment response time for all component streams from last play status > */
    double      average_segment_response_time;         /* < ! \brief  Average response time for all the video segments – (In case of HLS, it will be Video &Audio) > */
}PLAY_STATUS_INFO;

/*! \brief type of Segment type */
typedef enum PLAYER_DOWNLOAD_SEGMENT_TYPE_Tag
{
    PLAYER_DOWNLOAD_SEGMENT_TYPE_UNDEF        = 0U, 
    PLAYER_DOWNLOAD_SEGMENT_TYPE_MEDIA        = 1U,     /* < ! \brief DASH or HLS media segment > */
    PLAYER_DOWNLOAD_SEGMENT_TYPE_NON_MEDIA    = 2U      /* < ! \brief  Playlist or manifest > */
}PLAYER_DOWNLOAD_SEGMENT_TYPE;

/*! \brief  Payloads for PLAYER_PLAYBACK_PROGRESS_TYPE_SEGMENT_DOWNLOAD */
typedef struct pl_player_segment_download_metadata
{
    PLAYER_DOWNLOAD_SEGMENT_TYPE segment_type;      /* < ! \brief  Segment type > */
    uint32_t segment_download_in_percent;           /* < ! \brief  segment_download_in_percent > */
}PLAYER_SEGMENT_DOWNLOAD_METADATA;

/*! \brief type of Playback Progress Metadata */
typedef enum PLAYER_PLAYBACK_PROGRESS_TYPE_Tag
{
    PLAYER_PLAYBACK_PROGRESS_TYPE_UNDEF                 = 0U,
    PLAYER_PLAYBACK_PROGRESS_TYPE_SEGMENT_DOWNLOAD      = 1U,   /* < ! \brief Buffer progress notification for Segment download > */
    PLAYER_PLAYBACK_PROGRESS_TYPE_MS_SAMPLE_DELIVERY    = 2U   /* < ! \brief Buffer progress notification for Sample delivery from AVCU to Mediastreamer > */
}PLAYER_PLAYBACK_PROGRESS_TYPE;

/*! \brief  Event  Payloads for buffer progress metadata */
typedef struct pl_player_progress_metadata
{
    PLAYER_PLAYBACK_PROGRESS_TYPE playback_progress_type;                   /*!< @brief playback_progress_type : Type of playback progress; Segment download/PES delivery*/
    union {
        PLAYER_SEGMENT_DOWNLOAD_METADATA    segment_download_metadata;     /*!< @brief Payload for Segment download metadata */
        /* There is no metadata for PES delivery type of Progress metadata */
    } metadata_payload;
}PLAYER_PROGRESS_METADATA;

/*! \brief  Event  Payloads for asset info for IP player session  */
typedef struct pl_player_buffer_progress_metadata
{
    ULONG player_handle;                                    /*!< Player handle */
    PLAYER_PROGRESS_METADATA playback_progress_metadata;
} PL_PLAYER_BUFFER_PROGRESS_METADATA;

/*! \brief  Event  Payloads for allocate and free memory for NONTS IP player session  */
typedef struct pl_player_mem_info
{
    ULONG player_handle;     /*!< Player handle */
    void* mem_ptr;
    size_t size;
} PL_PLAYER_MEM_INFO;
typedef union
{
    PL_PLAYER_SESSION_CREATE_SUCCESS    httpplyr_session_create_success;
    PL_PLAYER_SESSION_CREATE_FAILURE    httpplyr_session_create_failure;
    PL_PLAYER_SESSION_DESTROY_SUCCESS   httpplyr_session_destroy_success;
    PL_PLAYER_SESSION_DESTROY_FAILURE   httpplyr_session_destroy_failure;
    PL_PLAYER_PLAY_INITIATED            httpplyr_play_initiated;
    PL_PLAYER_PLAY_SUCCESS              httpplyr_play_success;
    PL_PLAYER_PLAY_FAILURE              httpplyr_play_failure;
    PL_PLAYER_STOP_SUCCESS              httpplyr_stop_success;
    PL_PLAYER_STOP_FAILURE              httpplyr_stop_failure;
    PL_PLAYER_GET_POSITION_SUCCESS      httpplyr_get_pos_success;
    PL_PLAYER_GET_POSITION_FAILURE      httpplyr_get_pos_failure;
    PL_PLAYER_SET_POSITION_SUCCESS      httpplyr_set_pos_success;
    PL_PLAYER_SET_POSITION_FAILURE      httpplyr_set_pos_failure;
    PL_PLAYER_GET_SPEED_SUCCESS         httpplyr_get_speed_success;
    PL_PLAYER_GET_SPEED_FAILURE         httpplyr_get_speed_failure;
    PL_PLAYER_SET_SPEED_SUCCESS         httpplyr_set_speed_success;
    PL_PLAYER_SET_SPEED_FAILURE         httpplyr_set_speed_failure;
    PL_PLAYER_STREAM_STATUS_CHANGE      httpplyr_stream_status_change;
    PL_PLAYER_HEARTBEAT_STATUS          httpplyr_heartbeat_status;
    PL_PLAYER_BUFFER_STATUS             httpplyr_buffer_status;
    PL_PLAYER_SERVICE_CERTIFICATE_REQUEST_SUCCESS httpplyr_service_cert;
    PL_PLAYER_LICENSE_REQUEST_SUCCESS   httpplyr_license_request;
    PL_PLAYER_PROVISION_REQUEST_SUCCESS httpplyr_provision_request;
    PL_PLAYER_COMPONENT_STATUS          httpplyr_component_status;
    PL_PLAYER_NETWORK_STATUS            httpplyr_network_status;
    PL_PLAYER_DISK_STATUS               httpplyr_disk_status;
    PL_PLAYER_EVENTSTREAM               httpplyr_eventstream;
    PL_PLAYER_ASSET_DETAILS             httpplyr_asset_details;
    PL_PLAYER_MEM_INFO                  httpplyr_mem_info;
    PL_PLAYER_VIDEO_PROFILE_CHANGE      httpplyr_new_video_profile;
    PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE httpplyr_playback_bandwidth_change;
    PL_PLAYER_INDEX_RETERIVAL_STATUS    httpplyr_index_reterival_status;
    PL_PLAYER_DOWNLOAD_KEY              httpplyr_key_download_request;
    PL_PLAYER_AD_STARTED_INFO           httpplyr_ad_started_info;
    PL_PLAYER_BUFFER_PROGRESS_METADATA  httpplyr_buffer_progress_metadata;
} PL_GENERIC_EVENT_PAYLOAD;


typedef void (*PL_CLIENT_CALLBACK_FUNC)(ULONG event, PL_GENERIC_EVENT_PAYLOAD* params);

/*! \brief   PCM data for playing out PCM audio */
typedef struct _pcm_data_
{
    char*    pcm_buffer;
    USHORT   sample_size;
    USHORT   sample_rate;
    USHORT   channels;
    ULONG    length;
}PCM_DATA;

#define MAX_ASSET_DIR_PATH_SIZE (10)

typedef enum
{
    PLAY_PARAM_TYPE_UNDEF,
    PLAY_PARAM_TYPE_ABR_VOD_DOWNLOAD_DIR,
    PLAY_PARAM_TYPE_LAST
} PLAY_PARAM_TYPE;

typedef struct _PL_PLAYER_VIDEO_SELECTION_CAP {
    int video_h_res;
    int video_v_res;
    unsigned long  bitrate_cap;
}PL_PLAY_VIDEO_SELECTION_CAP;

typedef struct _play_params_
{
    uint8_t abr_vod_download_dir[MAX_ASSET_DIR_PATH_SIZE + 1]; /* downloaded asset directory path to playback the content from disk */
    uint32_t thumbnail_seek_interval;
    PL_PLAY_VIDEO_SELECTION_CAP video_selection_cap; /*preferred resolution/bitrate for auto video preview*/
} PLAY_PARAMS;

/*! \brief  OTT DAI AD reporting diagnostics data struct */
typedef struct _ad_reporting_data_xpvr
{
    uint32_t ad_start_position;
    uint32_t ad_event_report_position;
    int http_handle_id;
    int http_response_status;
    char event_type[AD_REPORTING_EVENT_STRING_LENGTH];
    char http_request_status[AD_REPORTING_HTTP_REQUEST_STATUS_STRING_LENGTH];
}XPVR_AD_REPORTING_DATA;

/*! \brief  OTT DAI AD reporting diagnostics list struct */
typedef struct _xpvr_ad_reporting_diagnostics_list
{
    uint32_t ad_report_event_count;
    XPVR_AD_REPORTING_DATA *ad_reporting_diag;
}XPVR_AD_REPORTING_DIAGNOSTICS_LIST;


/*! @} */

/**************
 *  Defines   *
 **************/

/*! \ingroup apiplay_general_defines
 * @{
 */

#define BEGINNING_POSITION  0x00000000
                            /*< To specify from beginning */
#define END_POSITION        0x7FFFFFFF
                            /*!< To specify  end position  */
#define CURRENT_POSITION    0x80000000
                            /*!< To specify current position */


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
#define IP_PLAYER_ICHANNEL_CONNECT_ERROR           (IP_PLAYER_SRM_ERROR + 0x0A)
                                    /*!< Player error code incase of connection failure with ICHANNEL */
#define IP_PLAYER_ICHANNEL_NAME_RESOLUTION_FAILED  (IP_PLAYER_SRM_ERROR + 0x0B)
                                    /*!< Player error code for failure to resolve the DNS name of ICHANNEL */

/*announce error codes - Refer RTSP error codes for more info */
#define IP_PLAYER_SRM_SESSION_TERMINATED  (IP_PLAYER_SRM_ERROR + 0x0C)
                                    /*!< Player error code for SRM announce of terminating the session */
#define IP_PLAYER_SRM_SERVER_ERROR  (IP_PLAYER_SRM_ERROR + 0x0D)
                                    /*!< Player error code for SRM announce of some server error */
#define IP_PLAYER_SRM_SERVER_INTERNAL_ERROR  (IP_PLAYER_SRM_ERROR + 0x0E)
                                    /*!< Player error code for SRM announce of some internal server error */
#define IP_PLAYER_SRM_BANDWIDTH_LIMIT_EXCEEDED  (IP_PLAYER_SRM_ERROR + 0x0F)
                                    /*!< Player error code for SRM announce of exceeding bandwidth limit */
#define IP_PLAYER_SRM_SESSION_IN_PROGRESS  (IP_PLAYER_SRM_ERROR + 0x10)
                                    /*!< Player error code for SRM announce querying if the session is stilll in progress as the heart beats was missed */

#define IP_PLAYER_SRM_DOWNSTREAM_FAILURE  (IP_PLAYER_SRM_ERROR + 0x11)
                                    /*!< Player error code for SRM announce DOWNSTREAM FAILURE */
#define IP_PLAYER_SRM_STREAM_MARKER_MISMATCH  (IP_PLAYER_SRM_ERROR + 0x12)
                                    /*!< Player error code for SRM announce STREAM MARKER MISMATCH */
#define IP_PLAYER_SRM_ENCRYPTION_ENGINE_FAILURE  (IP_PLAYER_SRM_ERROR + 0x13)
                                    /*!< Player error code for SRM announce ENCRYPTION ENGINE FAILURE */
#define IP_PLAYER_SRM_STREAM_BANDWIDTH_EXCEEDS  (IP_PLAYER_SRM_ERROR + 0x14)
                                    /*!< Player error code for SRM announce STREAM BANDWIDTH EXCEEDS */
#define IP_PLAYER_SRM_DOWNSTREAM_DESTINATION_UNREACHABLE  (IP_PLAYER_SRM_ERROR + 0x15)
                                    /*!< Player error code for SRM announce DOWNSTREAM DESTINATION UNREACHABLE */
#define IP_PLAYER_SRM_COMPONENT_ENCRYPTION_FAILURE  (IP_PLAYER_SRM_ERROR + 0x16)
                                    /*!< Player error code for SRM announce COMPONENT ENCRYPTION FAILURE */
#define IP_PLAYER_SRM_ECMG_SESSION_FAILURE  (IP_PLAYER_SRM_ERROR + 0x17)
                                    /*!< Player error code for SRM announce ECMG SESSION FAILURE */
#define IP_PLAYER_SRM_TICKET_EXPIRED  (IP_PLAYER_SRM_ERROR + 0x18)
                                    /*!< Player error code for SRM announce TICKET EXPIRED */
#define IP_PLAYER_SRM_PLAYOUT_RESUMED  (IP_PLAYER_SRM_ERROR + 0x19)
                                    /*!< Player error code for SRM announce PLAYOUT RESUMED */
#define IP_PLAYER_SRM_INVALID_REQUEST  (IP_PLAYER_SRM_ERROR + 0x1A)
                                    /*!< Player error code for invalid SRM request */
#define IP_PLAYER_SRM_NOT_SUPPORTED  (IP_PLAYER_SRM_ERROR + 0x1B)
                                    /*!< Player error code for unsupported request in SRM */
#define IP_PLAYER_SRM_PRECONDITION_FAILURE  (IP_PLAYER_SRM_ERROR + 0x1C)
                                    /*!< Player error code for failure of precondition in SRM request */
#define IP_PLAYER_SRM_PAYMENT_REQUIRED  (IP_PLAYER_SRM_ERROR + 0x1D)
                                    /*!< Player error code for payment required for SRM request */
#define IP_PLAYER_SRM_PARAM_ERROR  (IP_PLAYER_SRM_ERROR + 0x1E)
                                    /*!< Player error code for parameter error in the SRM request  */
#define IP_PLAYER_SRM_INVALID_SESSION  (IP_PLAYER_SRM_ERROR + 0x1F)
                                    /*!< Player error code for invalid session in the SRM request */

/*announce error codes - Refer RTSP error codes for more info */
#define IP_PLAYER_SRM_SESSION_TERMINATED_HEART_BEAT_MISSED   (IP_PLAYER_SRM_ERROR + 0x20)
                                    /* !< Player error code for SRM announce HEART_BEAT_MISSED */
#define IP_PLAYER_SRM_SESSION_TERMINATED_ASSET_DELETED   (IP_PLAYER_SRM_ERROR + 0x21)
                                    /* !< Player error code for SRM announce ASSET DELETED */
#define IP_PLAYER_SRM_SESSION_TERMINATED_RESOURCE_UNAVAILABLE   (IP_PLAYER_SRM_ERROR + 0x22)
                                    /* !< Player error code for SRM announce RESOURCE UNAVAILABLE */
#define IP_PLAYER_SRM_CLIENT_SESSION_TERMINATED   (IP_PLAYER_SRM_ERROR + 0x23)
                                    /* !< Player error code for SRM announce CLIENT SESSION TERMINATED */
#define IP_PLAYER_SRM_DATA_READ_ERROR   (IP_PLAYER_SRM_ERROR + 0x24)
                                    /* !< Player error code for SRM announce ASSET READ ERROR */

/* ULive01712034 */
#define IP_PLAYER_SRM_ASSET_NOT_FOUND           (IP_PLAYER_SRM_ERROR + 0x25)
                                    /*! < Player error code for asset not found in SRM request */
#define IP_PLAYER_SRM_PARAM_NOT_UNDERSTOOD      (IP_PLAYER_SRM_ERROR + 0x26)
                                    /*! < Player error code for parameter not understood in SRM request */
#define IP_PLAYER_SRM_INVALID_CLIENT_SESSION    (IP_PLAYER_SRM_ERROR + 0x27)
                                    /*! < Player error code for invalid session id/client in SRM request */
#define IP_PLAYER_SRM_INVALID_METHOD            (IP_PLAYER_SRM_ERROR + 0x28)
                                    /*! < Player error code for invalid method in SRM request */
#define IP_PLAYER_SRM_UNSUPPORTED_TRANSPORT     (IP_PLAYER_SRM_ERROR + 0x29)
                                    /*! < Player error code for unsupported transport in SRM request */
#define IP_PLAYER_SRM_VERSION_NOT_SUPPORTED     (IP_PLAYER_SRM_ERROR + 0x2A)
                                    /*! < Player error code for version not supported in SRM request */
#define IP_PLAYER_SRM_SERVICE_UNAVAILABLE       (IP_PLAYER_SRM_ERROR + 0x2B)
                                    /*! < Player error code for service unavailable in SRM request */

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
#define IP_PLAYER_SRV_NAME_RESOLUTION_FAILED  (IP_PLAYER_SRV_REP_ERROR + 0x0A)
                                    /*!< Player error code if unable to get the VOD server information like ip address and port number */
#define IP_PLAYER_SETSPEED_ERROR              (IP_PLAYER_SRV_REP_ERROR + 0x0B)
                                    /*!< Player error if vod server was unable to set the speed as required */
#define IP_PLAYER_SET_POSITION_ERROR          (IP_PLAYER_SRV_REP_ERROR + 0x0C)
                                    /*!< Player error if vod server is unable to set the position required */
#define IP_PLAYER_SRV_PARAM_ERROR             (IP_PLAYER_SRV_REP_ERROR + 0x0D)
                                    /*!< Player error if vod server finds parameter error in the request */
#define IP_PLAYER_SRV_INVALID_SESSION         (IP_PLAYER_SRV_REP_ERROR + 0x0E)
                                    /*!< Player error if vod server finds the session as invalid in the request */
#define IP_PLAYER_SRV_INVALID_REQUEST         (IP_PLAYER_SRV_REP_ERROR + 0x0F)
                                    /*!< Player error if vod server finds the request invalid */
#define IP_PLAYER_SRV_INVALID_RANGE           (IP_PLAYER_SRV_REP_ERROR + 0x10)
                                    /*!< Player error if vod server finds the content range invalid */
#define IP_PLAYER_SRV_NOT_SUPPORTED           (IP_PLAYER_SRV_REP_ERROR + 0x11)
                                    /*!< Player error if vod server finds the request is not supported */
#define IP_PLAYER_SRV_PLAYOUT_STALLED         (IP_PLAYER_SRV_REP_ERROR + 0x12)
                                    /*!< Player error if vod server is unable to read the content and playout is stalled */
#define IP_PLAYER_SRV_PRECONDITION_FAILURE    (IP_PLAYER_SRV_REP_ERROR + 0x13)
                                    /*!< Player error if vod server finds some precondition failure to serve the current request */
#define IP_PLAYER_SRV_PLAYOUT_CANCELLED       (IP_PLAYER_SRV_REP_ERROR + 0x14)
                                    /*!< Player error if vod server is unable to read the content and playout is cancelled */
#define IP_PLAYER_SRV_PLAYOUT_STARTED         (IP_PLAYER_SRV_REP_ERROR + 0x15)
                                    /*!< Player error if vod server is unable to read the content and playout is started */
#define IP_PLAYER_SRV_COMPULSORY_QUIT         (IP_PLAYER_SRV_REP_ERROR + 0x16)
                                    /*!< Player error if vod server finds compulsory quit */
#define IP_PLAYER_SRV_LOCATE_AT_CURRENT_LIVE  (IP_PLAYER_SRV_REP_ERROR + 0x17)
                                    /*!< Player error if vod server is located at current live */
#define IP_PLAYER_SRV_SERVICE_NOT_SUBSCRIBED  (IP_PLAYER_SRV_REP_ERROR + 0x18)
                                    /*!< Player error if vod service is not subscribed */
#define IP_PLAYER_SRV_SESSION_EXPIRED         (IP_PLAYER_SRV_REP_ERROR + 0x19)
                                    /*!< Player error if vod server session is expired */
#define IP_PLAYER_SRV_BAD_FILE                (IP_PLAYER_SRV_REP_ERROR + 0x1A)
                                    /*!< Player error if vod server is unable to open the requested file */
#define IP_PLAYER_SRV_MISSING_FILE            (IP_PLAYER_SRV_REP_ERROR + 0x1B)
                                    /*!< Player error if vod server finds requested file does not exist */
#define IP_PLAYER_SRV_INSUFFICIENT_MDS_BANDWIDTH       (IP_PLAYER_SRV_REP_ERROR + 0x1C)
                                    /*!< Player error if vod server finds MDS bandwidth insufficient */
#define IP_PLAYER_SRV_SERVER_RESOURCE_NOT_AVAILABLE    (IP_PLAYER_SRV_REP_ERROR + 0x1D)
                                    /*!< Player error if vod server Resource No Longer Available */
#define IP_PLAYER_SRV_SERVER_UNKNOWN_ERROR            (IP_PLAYER_SRV_REP_ERROR + 0x1E)
                                    /*!< Player error if vod server encounters an unknown error has occured */
#define IP_PLAYER_SRV_PLAYOUT_RESUMED         (IP_PLAYER_SRV_REP_ERROR + 0x1F)
                                    /*!< Player error if vod server is unable to read the content and playout is resumed */
#define IP_PLAYER_SRV_TICKET_EXPIRED          (IP_PLAYER_SRV_REP_ERROR + 0x20)
                                    /*!< Player error if vod server encounters ticket expired */
#define IP_PLAYER_SRV_DOWNSTREAM_FAILURE      (IP_PLAYER_SRV_REP_ERROR + 0x21)
                                    /*< Player error if vod server encounters downstream failure */
#define IP_PLAYER_SRV_CLIENT_SESSION_TERMINATED        (IP_PLAYER_SRV_REP_ERROR + 0x22)
                                    /*< Player error if vod server finds client session terminated by the administrator */
#define IP_PLAYER_SRV_SERVER_ISSUE            (IP_PLAYER_SRV_REP_ERROR + 0x23)
                                    /*< Player error if vod server is shutting down */
#define IP_PLAYER_SRV_SERVER_INTERNAL_ERROR   (IP_PLAYER_SRV_REP_ERROR + 0x24)
                                    /*< Player error if vod server encounters internal error */
#define IP_PLAYER_SRV_UNAUTHORIZED            (IP_PLAYER_SRV_REP_ERROR + 0x25)
                                    /*!< Player error if vod server finds the STB is unauthorized for the session */
#define IP_PLAYER_SRV_INVALID_ASSET_ERROR     (IP_PLAYER_SRV_REP_ERROR + 0x26)
                                    /*!< Player error if vod server finds that the asset requested is invalid  */
#define IP_PLAYER_SRV_PROXY_UNKNOWN_ERROR     (IP_PLAYER_SRV_REP_ERROR + 0x27)
                                    /*!< Player error if vod server finds proxy unknown error */
#define IP_PLAYER_SRV_PAYMENT_REQUIRED        (IP_PLAYER_SRV_REP_ERROR + 0x28)
                                    /*!< Player error if payment required for VOD request */
/* ULive01712034 */
#define IP_PLAYER_SRV_PARAM_NOT_UNDERSTOOD      (IP_PLAYER_SRV_REP_ERROR + 0x29)
                                    /*!< Player error if parameter not understood in VOD request */
#define IP_PLAYER_SRV_INVALID_CLIENT_SESSION    (IP_PLAYER_SRV_REP_ERROR + 0x2A)
                                    /*!< Player error if invalid session id/client in VOD request */
#define IP_PLAYER_SRV_INVALID_METHOD            (IP_PLAYER_SRV_REP_ERROR + 0x2B)
                                    /*!< Player error if invalid method in VOD request */
#define IP_PLAYER_SRV_HEADER_INVALID_RANGE      (IP_PLAYER_SRV_REP_ERROR + 0x2C)
                                    /*!< Player error if header range invalid in VOD request */
#define IP_PLAYER_SRV_VERSION_NOT_SUPPORTED     (IP_PLAYER_SRV_REP_ERROR + 0x2D)
                                    /*!< Player error if unsupported version found in VOD request */
#define IP_PLAYER_SRV_SERVICE_UNAVAILABLE       (IP_PLAYER_SRV_REP_ERROR + 0x2E)
                                    /*!< Player error if service unavailable in VOD request */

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
#define IP_PLAYER_PROGRAM_UNAVAILABLE        (IP_PLAYER_PLAYBACK_ERR_BASE + 9)
                                    /*!< Error in tuning because of PAT/PMT timeout  */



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


#define IP_PLAYER_HTTP_ERROR                (0x800)                     /* HTTP Player related Error */
#define IP_PLAYER_HTTP_OK                   (IP_PLAYER_HTTP_ERROR+0x01) /* HTTP Player no Error */
#define IP_PLAYER_HTTP_ERROR_UNKNOWN        (IP_PLAYER_HTTP_ERROR+0x02) /* Unknown or Unspecified error given by MS / SHIM */
#define IP_PLAYER_HTTP_REQUEST_TIMED_OUT    (IP_PLAYER_HTTP_ERROR+0x03) /* We are not able to read data from server faster enough to continue playback. */
#define IP_PLAYER_HTTP_BAD_SYNTAX           (IP_PLAYER_HTTP_ERROR+0x04) /* The server doesn't understand the HTTP request sent by STB and responds with HTTP error code 400*/
#define IP_PLAYER_HTTP_PROTO_NOT_SUPPORTED  (IP_PLAYER_HTTP_ERROR+0x05) /* Either the control or transport protocol is not supported by the PLAYER. */
#define IP_PLAYER_HTTP_CONNECTION_FAILED    (IP_PLAYER_HTTP_ERROR+0x06) /* The connection to specified URI has failed during Start of playback; */
#define IP_PLAYER_HTTP_CONTENT_NOT_FOUND    (IP_PLAYER_HTTP_ERROR+0x07) /* The requested content is not found in the server. In this case server responds with status code 404.*/
#define IP_PLAYER_HTTP_INVALID_URL          (IP_PLAYER_HTTP_ERROR+0x08) /* URL provided is not correct */
#define IP_PLAYER_HTTP_OBJECT_REDIRECTED    (IP_PLAYER_HTTP_ERROR+0x09) /* Redirection response(3xx) has come from server */
#define IP_PLAYER_HTTP_INTERNAL_ERROR       (IP_PLAYER_HTTP_ERROR+0x0A) /* HTTP Player internal Error */
#define IP_PLAYER_HTTP_SERVER_ERROR         (IP_PLAYER_HTTP_ERROR+0x0B) /* HTTP Player server related Error(5XX)*/
#define IP_PLAYER_HTTP_NETWORK_DOWN         (IP_PLAYER_HTTP_ERROR+0x0C) /* Network is down */
#define IP_PLAYER_HTTP_CONNECTION_REFUSED   (IP_PLAYER_HTTP_ERROR+0x0D) /* connection refused by the server */
#define IP_PLAYER_HTTP_ACCESS_FORBIDDEN     (IP_PLAYER_HTTP_ERROR+0x0E) /* Server refuse to serve */
#define IP_PLAYER_HTTP_NAME_LOOKUP_FAILED   (IP_PLAYER_HTTP_ERROR+0x0F) /* Name Resolution failed */
#define IP_PLAYER_HTTP_CONTENT_GONE         (IP_PLAYER_HTTP_ERROR+0x10) /* The requested resource is no longer available or removed from server */


#define IP_PLAYER_HTTP_ERROR_UNSPECIFIED    (IP_PLAYER_HTTP_ERROR+0x11)
#define IP_PLAYER_PROTOCOL_NOT_SUPPORTED    (IP_PLAYER_HTTP_ERROR+0x12)

#define IP_PLAYER_DRM_ERROR                         (0x900)                     /* DRM related player Error */
#define IP_PLAYER_DRM_OK                            (IP_PLAYER_DRM_ERROR+0x01) /* DRM related player Error - no Error */
#define IP_PLAYER_DRM_PROVISIONING_FAILED           (IP_PLAYER_DRM_ERROR+0x02) /* DRM related player Error - Widevine Provisioning Fetch Error */
#define IP_PLAYER_DRM_PROVISIONING_UPDATE_FAILED    (IP_PLAYER_DRM_ERROR+0x03) /* DRM related player Error - Widevine Provisioning Update Error */
#define IP_PLAYER_DRM_LICENSE_FAILED                (IP_PLAYER_DRM_ERROR+0x04) /* DRM related player Error - Widevine Licence Fetch Error */
#define IP_PLAYER_DRM_LICENSE_UPDATE_FAILED         (IP_PLAYER_DRM_ERROR+0x05) /* DRM related player Error - Widevine Licence Update Error */
#define IP_PLAYER_DRM_CONTENT_DECRYPTION_FAILED     (IP_PLAYER_DRM_ERROR+0x06) /* DRM related player Error - Decryption Error - License Expired or Copy Protection error */
#define IP_PLAYER_DRM_SERVICE_CERT_ERROR          (IP_PLAYER_DRM_ERROR+0x07) /* DRM related player Error - Widevine Service Certificate Invalid */

#define IP_PLAYER_DISK_ERROR                         (0xA00)                    /* Disk related Player Error */

#define IP_PLAYER_INTERNAL_API_FAILURE               (0xB00)                    /* Internal API Failure related Player Error */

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
 *                        IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                        IP_CONNECTIVITY_LOST - IP not acquired / lost .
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
 *                          IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                          IP_CONNECTIVITY_LOST - IP not acquired / lost .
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
 *                        IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                        IP_CONNECTIVITY_LOST - IP not acquired / lost .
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
 *                        IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                        IP_CONNECTIVITY_LOST - IP not acquired / lost .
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
                     USHORT speed_den,
                     PLAY_PARAMS *play_params);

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
 *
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
 *                        IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                        IP_CONNECTIVITY_LOST - IP not acquired / lost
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
 *                        IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                        IP_CONNECTIVITY_LOST - IP not acquired / lost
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
 *                          played in milliseconds or EPOCH time if TSTV session is running
 *
 *  \param[in]       player_handle                       Player handle
 *  \param[in]        session_handle                     session handle
 *  \param[out]       *postion                 Position in milliseconds or EPOCH time(secs) if TSTV session is running
 *                                             EPOCH time is seconds since Jan 1st 1970
 *  \return            STATUS
 *                        OK                                       Play successful.
 *                        ILLEGAL_PARAMETER            An invalid parameter was passed.
 *
 *  \sa                  apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APIGetPosition (ULONG player_handle,
                       ULONG session_handle,
                       ULONG *postion);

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
 *  Function Name : APIGetXconn
 *
 ******************************************************************************/
/*!
 *  \brief                 This function is used to get xconnection for a specific session.
 *
 *  \param[in]         player_handle                      Player handle
 *  \param[in]         session_handle                     Session handle
 *  \param[out]       *xconn                              Xconnection value
 *
 *  \return               STATUS
 *                           OK                                      Play successful.
 *                           ILLEGAL_PARAMETER           An invalid parameter was passed.
 *
 ******************************************************************************/
STATUS APIGetXconn(ULONG player_handle,
                      ULONG session_handle,
                      ULONG *xconn);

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

 /******************************************************************************/
/*!
 *  \brief               This function is used to register a callback
 *                       function to get notified on generic events from the player.
 *  \param[in]           player_handle               Player handle
 *  \param[in]           plClientEventCb
 *                          client callback function for event notification
 *  \return         STATUS
 *                        OK                                        Play successful.
 *                        FEATURE_NOT_SUPPORTED 	 Feature is not supported.
 *                        ILLEGAL_PARAMETER             An invalid parameter was passed.
 *                        IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                        IP_CONNECTIVITY_LOST - IP not acquired / lost
 *                        apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APIRegisterClient (ULONG player_handle,
                           PL_CLIENT_CALLBACK_FUNC pl_client_eventCb);


 /******************************************************************************/
/*!
 *  \brief               This function is used to unregister a event callback
 *                       function which is has been registerd for generic events
 *                       with the player.
 *  \param[in]      player_handle               Player handle
 *  \return         STATUS
 *                        OK                                        Play successful.
 *                        FEATURE_NOT_SUPPORTED 	 Feature is not supported.
 *                        ILLEGAL_PARAMETER             An invalid parameter was passed.
 *                        IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                        IP_CONNECTIVITY_LOST - IP not acquired / lost
 *                        apiplay_general_error_codes
 *
 ******************************************************************************/
 STATUS APIUnRegisterClient (ULONG player_handle);

 /******************************************************************************/
/*!
 *  brief               This function is used to play the pcm audio data through
 *  param[in]           pcm_data               PCM data
 *  return              STATUS
 *                      OK                         Play successful.
 *                      FEATURE_NOT_SUPPORTED      Feature is not supported.
 *
 ******************************************************************************/

 STATUS APIStartPCMPlay(PCM_DATA pcm_data);

 /******************************************************************************/
/*!
 *  brief               This function is used to stop the pcm data being played out
 *  param[in]           None
 *
 *  return              STATUS
 *                      OK                         Play successful.
 *                      FEATURE_NOT_SUPPORTED      Feature is not supported.
 *
 ******************************************************************************/

 STATUS APIStopPCMPlay(void);


/*******************************************************************************
 *
 *  Function Name : APIGetPlayStatusInfo
 *
 *************************************************************************************************/
/*!
 *  \brief            This function is used to retrieve the current play status information.
 *
 *  \param[in]        player_handle                     Player handle
 *  \param[in]        session_handle                    session handle
 *  \param[out]       *play_info                        Playback status Information
 *
 *  \return           STATUS
 *                    OK                                Play statys infor retrived successfully.
 *                    ILLEGAL_PARAMETER                 An invalid parameter was passed.
 *
 ************************************************************************************************/
 STATUS APIGetPlayStatusInfo (ULONG player_handle,ULONG session_handle,PLAY_STATUS_INFO *play_info);


/*! @} */

#endif /* !APIPLAY_H */

