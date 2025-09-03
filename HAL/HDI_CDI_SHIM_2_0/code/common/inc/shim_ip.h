/*****************************************************************************
 *  Copyright (c) 2006  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  HDI2CDI_Shim
 *  Task/Module Name    :  Shim Interface to core for IP-TV/IP-VOD
 *  File Name           :  shim_ip.h
 *  Author              :  Arun Medapati
 *  Originated          :
 *
 *  Description         : public API used by core in case of IP-TV/IP-VOD
 *
 ******************************************************************************
 *
 *  Last Modification
 *  -----------------
 *
 *
 ******************************************************************************/
/*CQ=>ULive00621500 -IP FrontEnd modifications*/
/*CQ=>ULive00794383 - Porting Mediashare changes from SHIM MNT v1.48.3 to SHIM Main v1.67*/
/*CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89*/
/*CQ=>ULive00970911 - ABR Chunk loss error handling v2.06*/
/*CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10 */
/*CQ=>ULive00987219 - Adding support for IP Diagnostic informations v2.13*/
/*CQ=>ULive01116262 - Support for latest HDI Includes in SHIM2.0 - v2.31 */
/*CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53 */
/*CQ=>ULive01253333 - Add new swconfig file,folder and resolve issues seen during Integration for GET 7230 IP/Cable platforms - v2.60 */
/*CQ=>ULive01256321 - Implementing Getduration SHIM Interface v2.65*/
/*CQ=>ULive01278472 - Supporting new encoding formats for nonts playback vCI_291*/
/*CQ=>ULive01297418 - CLONE of 1297406: Box crashes if the HTTP url size is more that 256 vCI_279.1 vCI_298*/
/*CQ=>ULive01476542 - SHIM2.0 changes to support OTT VOD Playback - CI_314 */
/* Using CQ=>ULive01711422 to rename the macro CI_318*/
/*CQ=>ULive01725124- replace MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH with MW_SERVICES_STREAMING_REQUEST_MAX_URL_LENGTH in SHIM.  CI_343 */
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=> ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=>ULive01908116-Transcoding Error Handling Support CI_406
CQ=> ULive01916756- Live streaming support for both Gateway server STB and IP Client STB CI_408
Using ULive01920597 To edit the MAX_URL_LENGTH CI_422
CQ=> ULive02367329-Network jitter Error Handling for live streaming CI-538
ULIVE02379521-CLONE of 2377580: PDL Playback on MGW Box CI_550
CQ=>ULive02381759-CLONE of 2379268: Requirement to add RB streaming support
CQ=>ULive02392940-Changes for enabling recorded content streaming to CD CI_587
*/

#ifndef _SHIM_IP_INTERFACE_H_
#define _SHIM_IP_INTERFACE_H_

#include "type.h"
#include "hdishim_transcoder.h"
#include "hdidemux.h"
#include "hx_vcr.h"

#define IP_INET_ADDRSTRLEN 16
#define IP_INET6_ADDRSTRLEN 46
#define MAX_IP_ADDR_STRING_LEN IP_INET_ADDRSTRLEN


/* Length of the URL. This has to be revisited whenever there is a requirement to increase the length of the URL */
#ifdef ENABLE_LONG_URL_SUPPORT
#define HDI_SHIM_MAX_URL_LENGTH          4096
#else
#define HDI_SHIM_MAX_URL_LENGTH       256
#endif


/* A value of 256 should be sufficient to pass various keywords. */
#define HDI_SHIM_MAX_PARAMS_LENGTH 256

/* ISO 639-2/B language identifier size, INCLUDING NULL termination */
#define SHIM_ISO_639_2B_LANG_SIZE (4)

/* Max number of components (streams) within a container file */
#define SHIM_MAX_USER_CONTENT_COMPONENTS_IN_FILE (20)

/* Below are SHIM extensions to HDI CONSUMER_DEV_TYPE. Note that we also keep non-ip specific
 * types such as CDT_SHARED_DECODER and CDT_PES_FILTER in this header file to make sure all
 * extension values are kept in a single place */
#define CDT_DECODER_TO_DRM_TO_NETWORK   0xE1
#define CDT_DECODER_TO_DRM_TO_FILE      0xE2
#define CDT_DRM_TO_NETWORK              0xE3 /* CDT type for Gateway, Live to Network connection */
#define CDT_SHARED_DECODER              0xE4 /* CDT type for shared decoder, substitution connection */
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD CDT type for PES_FILTER only xconnection */
#define CDT_PES_FILTER                  0xE5 /* CDT type for PES_FILTER only xconnection, XCONNTYPE_LDAI_SCD */
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#define HDISHIM_EV_ERROR_XT                    			(0x90000000UL) /* Event for sending error status with the payload HDISHIM_PL_ERROR_XT */

/* define the MAX ECM and PMT size */
/* TBD:- dependency on MS. need to revisit when MS modifies the paramters */
#define SHIM_MAX_ECM_SIZE (188  * 10)
#define SHIM_MAX_PMT_SIZE 1024
#define SHIM_MAX_ABR_SUB_CHANNELS (32)
#define SHIM_MAX_ABR_STREAM_TYPE (3)

typedef enum
{
     		SHIM_PLAYER_TYPE_HTTP =0, /*shim xconnection type for the HTTP player*/
		SHIM_PLAYER_TYPE_UDP = 1,/* shim xconnection type for the UDP connection, for shim it is same as HTTP*/
      	SHIM_PLAYER_TYPE_DRM_TO_NETWORK = 2,/* shim xconnection type for the play to network with DRM encoding */
      	SHIM_PLAYER_TYPE_DRM_TO_HDD = 3,/* shim xconnection type for the play to hard disc with DRM encoding */
      	SHIM_PLAYER_TYPE_EXTERNAL_ENCODING_TO_NETWORK = 4,/* shim xconnection type for the play to network without transcoding */
      	SHIM_PLAYER_TYPE_CONTENT_TRANSFER = 5,/* shim xconnection type for transfer of content file to external device*/
      	SHIM_PLAYER_TYPE_LIVE_TO_NETWORK = 6, /* SHIM xconnection type for Gateway, Live to Network connection */
      	SHIM_PLAYER_TYPE_STREAM_FROM_NETWORK = 7, /* SHIM xconnection type for IP client, Stream from Network connection */
        SHIM_PLAYER_TYPE_FROM_HDD = 8, /* SHIM xconnection type for playback from harddisk */
    SHIM_PLAYER_TYPE_LIVE_TO_HORIZONTAL_CLIENT = 9, /* SHIM xconnection type for Gateway, Live to Network connection to Horizontal Device */
        SHIM_PLAYER_TYPE_PLAY_TO_CD = 10, /* SHIM xconnection type for Gateway, Play to Network connection to companion Device */
        SHIM_PLAYER_TYPE_PLAY_TO_VERTICAL_DEVICE = 11, /* SHIM xconnection type for Gateway, Play to Network connection to a Vertical Device (IP Client) */
      	SHIM_PLAYER_TYPE_INVALID

}SHIM_PLAYER_TYPE;



typedef enum
{
     XCON_TYPE_HTTP =0, /*shim xconnection type for the HTTP player*/
     XCON_TYPE_UDP = 1 /* shim xconnection type for the UDP connection, for shim it is same as HTTP*/
}SHIM_XCON_TYPE;


/*Producer dev sub type got from CORE after passing the xconnection*/
typedef enum {
               PRODUCER_DEV_SUB_TYPE_UNAVAILABLE = 0,
               PRODUCER_DEV_SUB_TYPE_TS = 1,                      /* TS sub type producer */
               PRODUCER_DEV_SUB_TYPE_NONTS = 2,               /* Non - TS sub type producer */
               PRODUCER_DEV_SUB_TYPE_ABR = 3,                     /* ABR sub type producer */
               PRODUCER_DEV_SUB_TYPE_IP_LIVE = 4,      /* IP_Streaming sub type producer */
               PRODUCER_DEV_SUB_TYPE_IPSTREAMING = 4,      /* IP_Streaming sub type producer */
               PRODUCER_DEV_SUB_TYPE_IP_VOD = 5,           /*  IP VOD sub type producer */
               PRODUCER_DEV_SUB_TYPE_IP_UDP_VOD = 5,              /*  IP VOD sub type producer */
               PRODUCER_DEV_SUB_TYPE_ABR_VOD = 6,                /* ABR VOD sub type producer */
               PRODUCER_DEV_SUB_TYPE_MSS_VOD = 7,                 /* MS Smooth Streaming sub type producer */
               PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET = 8,      /* PDT type for IP Client, Stream from Network connection */
               PRODUCER_DEV_SUB_TYPE_NONTS_SECURE = 9               /* Non - TS Secure sub type producer */
} PRODUCER_DEV_SUB_TYPE;

/*Producer dev sub type got from CORE after passing the xconnection*/
typedef enum
{
    SHIM_ENCRYPTION_TYPE_INVALID,
    SHIM_ENCRYPTION_TYPE_CA,
    SHIM_ENCRYPTION_TYPE_DRM
}SHIM_ENCRYPTION_TYPE;


typedef struct
{
    char *disk_path;
    FILE_OPEN_MODE open_mode;
    SHIM_ENCRYPTION_TYPE content_encryption_type;
}SHIM_RECORD_OPEN_PARAMS;
typedef struct
{
     BOOLEAN is_secure;
     UBYTE url_path[HDI_SHIM_MAX_URL_LENGTH];     /* Http Src -URL */
     /* The params string contains keywords and the corresponding values. multiple keywords would be seperated using a space. */
     UBYTE params[HDI_SHIM_MAX_PARAMS_LENGTH];
     ULONG  content_type; /* 1 - VOD, 2 - LINEAR. Refer DRM_CONTENT_TYPE from apiplay*/
}SHIM_HTTP_OPEN_PARAMS;

typedef struct
{
     UBYTE url_path[HDI_SHIM_MAX_URL_LENGTH];     /* udp Src -URL */
     /* The params string contains keywords and the corresponding values. multiple keywords would be seperated using a space. */
     UBYTE params[HDI_SHIM_MAX_PARAMS_LENGTH];
}SHIM_UDP_OPEN_PARAMS;

typedef struct
{
     UBYTE *file_name;     /* udp Src -URL */
     /* The params string contains keywords and the corresponding values. multiple keywords would be seperated using a space. */
     //orig TAG cookie;
	 UBYTE * client_address;
	 UBYTE * content_url;
	 BOOLEAN is_rb;
     SHIM_ENCRYPTION_TYPE encryption_type;
}SHIM_PLAY_TO_NET_DRM_OPEN_PARAMS;

typedef struct
{
    ULONG    connection_manager_id;		/* Connection manager Identifier */
    ULONG    http_request_id;				/* HTTP request Identifier */
    UBYTE*	unique_device_name;		/* unique device name */
    UBYTE *file_name;
}SHIM_PLAY_TO_NET_VERTICAL_DRM_OPEN_PARAMS;

typedef struct
{
     UBYTE *file_name;     /* udp Src -URL */
     SHIM_ENCRYPTION_TYPE encryption_type;	 
     /* The params string contains keywords and the corresponding values. multiple keywords would be seperated using a space. */
}SHIM_PLAY_TO_HDD_DRM_OPEN_PARAMS;

typedef struct
{
     UBYTE *file_name;     /* udp Src -URL */
     /* The params string contains keywords and the corresponding values. multiple keywords would be seperated using a space. */
}SHIM_PLAY_TO_NET_EXT_ENCODING_OPEN_PARAMS;

typedef struct
{
     UBYTE *file_name;
     UBYTE *client_address;
     UBYTE *content_url;
}SHIM_CONTENT_TRANSFER_OPEN_PARAMS;

typedef struct
{
	ULONG    connection_manager_id;		/* Connection manager Identifier */
	ULONG    http_request_id;				/* HTTP request Identifier */
	UBYTE*	unique_device_name;		/* unique device name */
}SHIM_LIVE_TO_NET_OPEN_PARAMS;

/* Live Streaming to Horizontal Device */
typedef struct
{
    UBYTE *client_address;              /* Horizontal Client address */
    UBYTE *content_url;                 /* Content URL */
}SHIM_LIVE_TO_HORIZONTAL_CLIENT_OPEN_PARAMS;

typedef struct
{
	ULONG    connection_manager_id;	/* Connection manager Identifier */
	ULONG    http_request_id;			/* HTTP request Identifier */
	UBYTE*	gw_service_locator;		/* Gateway Service Locator */
}SHIM_STREAM_FROM_NET_OPEN_PARAMS ;

typedef struct
{
    UBYTE* disk_path;
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    UBYTE* fusion_vfile_locator; /* FUSION_PVR_PLAYBACK_SUPPORT */
#endif
    SHIM_ENCRYPTION_TYPE encryption_type;
}SHIM_PLAY_FROM_HDD_OPEN_PARAMS ;


/* Note: In order to avoid confusion we can use the same keywords what MS is expecting. (i.e... http_src_url, average_bitrate_in_bps etc) */
typedef struct _shim_open_params
{
  SHIM_PLAYER_TYPE type;        /* type identifies the member within the union (open_params) */
  union
  {
       SHIM_RECORD_OPEN_PARAMS rec_params;   
       SHIM_HTTP_OPEN_PARAMS http_params;
       SHIM_UDP_OPEN_PARAMS udp_params;    /* Discussed with CORE and params will be NULL as of now since bit rate is not present. Params kept as reserved so that if later params are sent we dont have to add */
       SHIM_PLAY_TO_NET_DRM_OPEN_PARAMS p2ndrm_params;
       SHIM_PLAY_TO_NET_VERTICAL_DRM_OPEN_PARAMS p2nvdrm_params;
       SHIM_PLAY_TO_HDD_DRM_OPEN_PARAMS p2hdrm_params;
       SHIM_PLAY_TO_NET_EXT_ENCODING_OPEN_PARAMS p2next_params;
       SHIM_CONTENT_TRANSFER_OPEN_PARAMS ct_params;
	SHIM_LIVE_TO_NET_OPEN_PARAMS live2net_params;	/* Open params for Gateway, Live To Network connection */
        SHIM_LIVE_TO_HORIZONTAL_CLIENT_OPEN_PARAMS live2_horizontal_client_params; /* Open params for Gateway, Live To horizontal client without transocoding  */
	SHIM_STREAM_FROM_NET_OPEN_PARAMS  streamFromNet_params; /* Open params for IP Client, Stream from Network connection */
       SHIM_PLAY_FROM_HDD_OPEN_PARAMS pfromHdd_params;
  }open_params;
}SHIM_OPEN_PARAMS;

/* This contains the streaming protocol type information. */
typedef enum
{
   SHIM_STREAM_TYPE_INVALID = 0,    /* Don't use this it is the indication of the begin of the list. */
   SHIM_STREAM_TYPE_AUDIO,          /* Audio streaming */
   SHIM_STREAM_TYPE_VIDEO,          /* Video Streaming */
   SHIM_STREAM_TYPE_LAST            /* Streaming Type List is End. */
} SHIM_STREAM_TYPE;

/* This contains the streaming protocol type information. */
typedef enum
{
   SHIM_IP_STR_TYPE_INVALID = 0,/* Don't use this it is the indication of the begin of the list. */
   SHIM_IP_STR_UDP,        /* udp streaming */
   SHIM_IP_STR_RTP,          /* rtp Streaming */
   SHIM_IP_STR_TYPE_LAST /* Streaming Type List is End. */
} SHIM_IP_STREAMING_PROTOCOL_TYPE;

/* the front end device will be configured to either mode. */
typedef enum
{
   SHIM_IPFE_MODE_TYPE_INVALID = 0, /* This is the first in the list. */
   SHIM_IPFE_DIRECT_MODE,    /* Direct mode (IPTV) of IP-FE */
   SHIM_IPFE_BUFFERED_MODE,     /* Buffered mode (IP VOD) of IP-FE */
   SHIM_IPFE_MODE_TYPE_LAST /* Mode list End indication. */
} SHIM_IPFE_MODE_TYPE;

/* This will be used for identify the parameter which will be sent by core to SHIM */
typedef enum
{
   SHIM_PARAM_TYPE_INVALID = 0, /* This Indicates Begining of the List. */
   SHIM_PARAM_IP_VOD_SSRC,
   SHIM_PARAM_IP_VOD_STREAMING_PROTOCOL,
   SHIM_PARAM_IP_VOD_IDLE_TIMEOUT,
   SHIM_PARAM_IPFE_NETWORK_CONFIG,
   SHIM_PARAM_IPFE_DEVICE_CONFIG,
   SHIM_PARAM_TYPE_LAST /* To indicat end of the List don't use this */
} SHIM_IP_PARAM_TYPE;

/*These are different events which will be notified to core by SHIM */
typedef enum
{
   SHIM_IP_EVENT_TYPE_INVALID=0, /* This is the beginign of the enumertaion. */
   SHIM_IP_VOD_EV_EOF,    /*EOF in case of VOD*/
   SHIM_IP_VOD_EV_BOF,    /*BOF in case of VOD*/
   SHIM_IP_VOD_EV_TIMEOUT,     /*Data discontinuity event from shim to core*/
   SHIM_IP_ITEM_EVENT_UNDERFLOW, /*Data underflow event from shim to core*/
   SHIM_IP_ITEM_EVENT_UNDERFLOW_RECOVERED, /*Data underflow recovered from shim to core*/
   SHIM_IP_EVENT_LOCKED,/*IP event locked after initial buffer download complete from shim to core*/
   SHIM_IP_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE = SHIM_IP_EVENT_LOCKED, /* same as SHIM_IP_EVENT_LOCKED */
   SHIM_IP_EVENT_UNLOCKED, /*IP event unlocked from shim to core*/
   SHIM_IP_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE,/*Failed to retrieve the pointer file*/
   SHIM_IP_EVENT_STREAMING_SERVICE_FAILURE,/*Notify to CORE about the Streaming service failure*/
   SHIM_IP_ITEM_EVENT_ABR_POSITION_EXPIRED,/*Notify to CORE about the ABR position expired*/
   SHIM_IP_ITEM_EVENT_ABR_DIAGNOSTIC,/*exposes diagnostic about OTT ABR playback */
   SHIM_IP_EVENT_TYPE_SET_SPEED,/*Notify the CORE about the set speed event in aync mode*/
   SHIM_IP_EVENT_TYPE_SET_POSITION,/*Notify the CORE about the set position event in aync mode*/
   SHIM_IP_EVENT_TYPE_GET_POSITION,/*Notify the CORE about the get position event in aync mode*/
   SHIM_IP_EVENT_TYPE_ROUTE_COMPLETED, /*Notify the CORE about the prepareitem event from MS*/
   SHIM_IP_EVENT_TYPE_DURATION,/*Notify the CORE about the duration event in aync mode*/
   SHIM_IP_EVENT_TYPE_PLAY_ERROR, /*Notify the CORE about the error event from MS*/
   SHIM_IP_EVENT_TYPE_DISCONNECTED, /* Used by CORE on disconnecting the Ethernet cable. Note: SHIM need not post this */
   SHIM_IP_EVENT_TYPE_CONNECTION_ERROR, /* Notify to CORE about connection error */
   SHIM_IP_ITEM_EVENT_FRAME_PRESENTED, /* Notify to CORE about First Video frame is presented */
   SHIM_IP_ITEM_EVENT_ABR_NETWORK_ERROR,/* Notify to CORE about ABR Network errors */
   SHIM_IP_ITEM_EVENT_ABR_DISK_ERROR,/* Notify to CORE about ABR Disk errors */
   SHIM_IP_EVENT_TYPE_DASH_VIDEO_PROFILE_CHANGED,/* Notify to core about the video profile change during DASH playback. */
   SHIM_IP_ITEM_EVENT_ABR_INDEX_RETRIEVAL_ERROR,/* Notify to CORE about ABR Index retrieval errors */
   SHIM_IP_EVENT_TYPE_LAST
} SHIM_IP_EVENT_TYPE;

typedef enum SHIM_MS_STATUS_ENUM
{
    SHIM_MS_STATUS_OK = 0,   /*!< @brief No error*/
    SHIM_MS_STATUS_NOT_ALLOWED, /*!< @brief Action is not allowed at current state. */
    SHIM_MS_STATUS_OS_ERROR, /*!< @brief Error when calling OS function. */
    SHIM_MS_STATUS_UNSUPPORTED_SPEED, /*!< @brief The equested speed is not
				             supported. */
    SHIM_MS_STATUS_POSITION_OUT_OF_BOUNDS, /*!< @brief The requested playback
					          position is not within the
						  bounds of the item. */
    SHIM_MS_STATUS_SET_SPEED_POSITION_ERROR, /*!< @brief Failed to set new speed
					            or new position. */
    SHIM_MS_STATUS_TRICK_MODE_ERROR, /*!< @brief Error when performing trick modes. */
    SHIM_MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR, /*!< @brief Error from MDI
						          when converting time
							  2 packet */
    SHIM_MS_STATUS_DECODERS_ERROR,     /*!< @brief A decoders error has occurred. */
    SHIM_MS_STATUS_ES_FILTER_ERROR,    /*!< @brief A ES filter error has occurred. */
    SHIM_MS_STATUS_DEMUX_INPUT_ERROR,  /*!< @brief A demux input or chunk input
					      device error has occurred. */
    SHIM_MS_STATUS_DEMUX_OUTPUT_ERROR, /*!< @brief A demux output
					      device error has occurred. */
    SHIM_MS_STATUS_DEMUX_REMUX_ERROR,  /*!< @brief A demux remux device error
				              has occurred. */
    SHIM_MS_STATUS_DEMUX_OUTPUT_OVERFLOW, /*!< @brief An overflow in the demux output
				       buffer has occurred. */
    SHIM_MS_STATUS_FILE_ERROR, /*!< @brief A general file system access error
			    has occurred. */
    SHIM_MS_STATUS_FILE_READ_ERROR, /*!< @brief  reading to file has failed. */
    SHIM_MS_STATUS_FILE_WRITE_ERROR, /*!< @brief writing from file had failed. */
    SHIM_MS_STATUS_NO_SPACE_ON_DISK, /*!< @brief Disk write failed, no space left
				  on disk . */
    SHIM_MS_STATUS_BUFFER_ERROR, /*!< @brief A buffer error has occurred */
    SHIM_MS_STATUS_NETWORK_ERROR, /*!< @brief A network error has occurred. */
    SHIM_MS_STATUS_NETWORK_TIMED_OUT, /*!< @brief network communication timed out */
    SHIM_MS_STATUS_NETWORK_RESET,	/*!< @brief network connection has been reset */
    SHIM_MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_USER_ABORT, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_NO_DATA, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_TCP_ERROR, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_INVALID_URL, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_INTERNAL, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND, /*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL, /*!< @brief IP specific error */
    SHIM_MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE,/*!< @brief IP specific error */
    SHIM_MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT, /*!< @brief the server is taking too long to serve the request */
    SHIM_MS_STATUS_RESOLVE_DEVICE_ERROR, /*!< @brief Error from the middleware
				                device resolver */
    SHIM_MS_STATUS_MDI_ERROR, /*!< @brief Error from the metadata */
    SHIM_MS_STATUS_CA_RANGE_ERROR, /*!< @brief Error from ca_range */
    SHIM_MS_STATUS_ERROR,            /*!< @brief A general error. */
    SHIM_MS_STATUS_INVALID_ITEM,     /*!< @brief The item doesn't exist. */
    SHIM_MS_STATUS_NO_MEMORY,        /*!< @brief MediaStreamer does not
				   	    have enough memory to allocate */
    SHIM_MS_STATUS_NO_PECM ,         /*!< @brief CA returned range BLOCKED due
                                            to no PECM */
    SHIM_MS_STATUS_NOT_IMPLEMENTED,  /*!< @brief The functionality has not
				  	    been implemented yet. */
    SHIM_MS_STATUS_FATAL_ERROR,      /*!< @brief A fatal error has occurred.
					    Application needs to be restarted */
    SHIM_MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE,/*Network request out of range*/
    SHIM_MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE,/*Not able to get Meta data from N/W*/
    SHIM_MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE,/*Not able to get PMT from N/W*/
    SHIM_MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED,/*Available bitrate is not supported*/
    SHIM_MS_STATUS_AVCU_CONTENT_DECRYPTION_ERROR,/* Content decryption error during VOD playback */
    SHIM_MS_STATUS_AVCU_CONTENT_READ_DISK_ERROR,/* Disk error during VOD offline playback */
    SHIM_MS_STATUS_AVCU_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR,/* Content decryption error due to copy protection non complaince */
    SHIM_MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM,/* Unsupported DRM MediaKeySystem error. */
    SHIM_MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_CONTEXT,/* Internal API failure for Create Context during MS_PREPARE_ITEM. */
    SHIM_MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE,/* Internal API failure for Create Decrypter Instance through MS Unsolicited error flow. */
    SHIM_MS_STATUS_LAST,/*!< @brief Last value */

    SHIM_MS_STATUS_UNKNOWN

}  SHIM_MS_STATUS;


typedef enum tag_HDISHIM_FILE_STATUS
{
    HDISHIM_FILE_OK                              =  FILE_OK,
    HDISHIM_FILE_EOF                            = FILE_EOF,
    HDISHIM_NOT_FOUND                        = NOT_FOUND,
    HDISHIM_CREATE_FAILURE                = CREATE_FAILURE,
    HDISHIM_DELETE_FAILURE                = DELETE_FAILURE,
    HDISHIM_READ_ERROR                       = READ_ERROR,
    HDISHIM_WRITE_ERROR                      = WRITE_ERROR,
    HDISHIM_SHARE_ERROR                      = SHARE_ERROR,
    HDISHIM_RESOURCE_ERROR                = RESOURCE_ERROR,
    HDISHIM_FILE_START_OF_FILE          = FILE_START_OF_FILE,
    HDISHIM_WRITE_DELAY                      = WRITE_DELAY,

    /* Following elems are applied to SHIM only, not for regular HDI project */
    HDISHIM_SERVER_CONNECTION_ERROR  = SERVER_CONNECTION_ERROR,    /* Server not available */
    HDISHIM_SERVER_ACCESS_FORBIDDEN  = SERVER_ACCESS_FORBIDDEN,    /* Server rejected the request */
    HDISHIM_SERVER_BUSY                           = SERVER_BUSY,    /* Server is busy */
    HDISHIM_CLIENT_CONNECTION_FAILED = CLIENT_CONNECTION_FAILED,    /* Client cannot open a socket */
    HDISHIM_CLIENT_CONNECTION_LOST     = CLIENT_CONNECTION_LOST,    /* Client lost the network connection */
    HDISHIM_NETWORK_READ_TIME_OUT     = NETWORK_READ_TIME_OUT,     /* Read operation timed out due to network load. */

    HDISHIM_NETWORK_MDI_ERROR              = 0x30,                     /*For any MDI related errors*/
    HDISHIM_NO_PMT                                     = 0x31,                    /*If not able to extract PMT*/
    HDISHIM_CDI_ERROR                                = 0x32                     /*For any CDI related errors*/

}HDISHIM_FILE_STATUS;

/**
 * @brief structure for sending error status
 */
typedef struct
{
    XCONNECTION xconnection; /* to identify the xconnection */
    HDISHIM_FILE_STATUS error; /* reporting the error status */
}HDISHIM_PL_ERROR_XT;

/*This structure is the data payload sent to CORE by SHIM in the IP event callback*/
typedef struct SHIM_IP_EVENT_DATA_STRUCT
{
    SHIM_MS_STATUS shim_ms_status;	/*SHIM error codes corresponding to the MS*/

}SHIM_IP_EVENT_DATA;

/**
 * @brief description of a single component within a container file
 */
typedef enum _SHIM_COMPONENT_TYPE
{
    SHIM_COMPONENT_TYPE_INVALID =	0, /*!< @brief invalid value (don't use it)*/

    SHIM_COMPONENT_VIDEO, 	   /*!< @brief video component of stream */
    SHIM_COMPONENT_AUDIO,		   /*!< @brief audio component of stream */
    SHIM_COMPONENT_SUBTITLES,        /*!< @brief subtitles component of stream */

    SHIM_COMPONENT_TYPE_LAST 	   /*!< @brief Last value (don't use it)*/
} SHIM_COMPONENT_TYPE;

/*****************************************************************************
  IP-Front End related changes required for IP-Zapper TV.
 *****************************************************************************/
/* This is equal to INET_ADDRSTRLEN posix definition (32) */
#define IP_ADDR_LEN  32
/* This enumeration is used for identifying the protocol type information. */
typedef enum
{
   SHIM_IPFE_IP_PRO_TYPE_INVALID = 0,/* Don't use this it is the first in the list. */
   SHIM_IPFE_IP_PRO_INET,        /* IPv4  */
   SHIM_IPFE_IP_PRO_INET6,       /* IPv6  */
   SHIM_IPFE_IP_PRO_TYPE_LAST /* End of the IP_PROTOCOL TYPE */
} SHIM_IPFE_IP_PROTOCOL_TYPE;

/* This enumeration is used for indentifying the Filter mask which need to be set to IP-Front End device. */
typedef enum
{
   SHIM_IPFE_FILTER_TYPE_INVALID = 0, /* Don't Use this it is the indication of the begining of the list. */
   SHIM_IP_FILTER_SRC_ONLY,    /*type to specify source ip-address and source port number only in socket information*/
   SHIM_IP_FILTER_DEST_ONLY,   /*type to specify destination ip-address and destination port number only in socket information*/
   SHIM_IP_FILTER_SRC_DEST,    /*type to specify both source and destination info in socket information*/
   SHIM_IPFE_FILTER_TYPE_LAST /* This is used for identifying the end of the list. */
}SHIM_IPFE_FILTER_TYPE;

/* This structure will be filled with IPFE configuration information */
typedef struct shim_ip_net_src_struct
{
   SHIM_IPFE_IP_PROTOCOL_TYPE        protocol_type;
   SHIM_IPFE_FILTER_TYPE filterType;
   char                     src_ip_address[IP_ADDR_LEN];
   unsigned short      src_port_num;
   char                     dest_ip_address[IP_ADDR_LEN];
   unsigned short      dest_port_num;
} SHIM_IP_NET_SRC;

typedef struct shim_ip_config_struct
{
   SHIM_IPFE_MODE_TYPE  ipfe_mode;                                                                       /*SAT*/
   SHIM_IPFE_IP_PROTOCOL_TYPE        protocol_type;

}SHIM_IP_CONFIG;

/* This structure will be filled with the array of IP_NET_SRC information. */
typedef struct shim_net_sources_struct{
   int no_of_items;
   SHIM_IP_NET_SRC* list;
}SHIM_NET_SOURCES;

/* This enumeration is used for updating the reason for notlocking. */
typedef enum shim_IP_lock_failures
{
   SHIM_IP_ETH_DOWN = 0,
   SHIM_IP_ETH_CONNECTION_ERROR = 1
} SHIM_IP_LOCK_FAILURES;

/*****************************************************************************
  End of IP-Front End related changes required for IP-Zapper TV.
 *****************************************************************************/

/*Structure required for configuring the IP FrontEnd device*/
typedef struct shim_ipfe_device_config
{
   SHIM_IPFE_IP_PROTOCOL_TYPE protocol_type; /* This should be set  with the protocol type. */
   SHIM_IPFE_MODE_TYPE           mode; /*This Should be set with the mode information. */
} SHIM_IPFE_DEVICE_CONFIG;

/*Structure for socket information: source and destination ip-addresses and port numbers*/
typedef struct shim_ipfe_network_config
{
   SHIM_IPFE_FILTER_TYPE filter_type; /* IP filter mask type */
   unsigned short      src_port_num;
   unsigned short      dest_port_num;
   char                     src_ip_address[MAX_IP_ADDR_STRING_LEN+1];
   char                     dest_ip_address[MAX_IP_ADDR_STRING_LEN+1];
}SHIM_IPFE_NETWORK_CONFIG;

/*List of all added groups to the IP FrontEnd device*/
typedef struct shim_ip_net_socket_list
{
   SHIM_IPFE_NETWORK_CONFIG socket;
   struct shim_ip_net_socket_list* next;
}SHIM_IP_NET_SOCKET_LIST;

/* This will be updated by CORE and sent to SHIM with appropriate parameter
   type information. */
typedef union shim_ip_param
{
   SHIM_IPFE_DEVICE_CONFIG    device_config;
   SHIM_IPFE_NETWORK_CONFIG   net_config;
   SHIM_IP_STREAMING_PROTOCOL_TYPE    stream_protocol;
   ULONG ssrc;
   ULONG idle_timeout;
   /*Member to be added to specify the idle time-out */
}SHIM_IP_PARAM;

typedef enum
{
   IP_STREAMING_EVENT_TYPE_INVALID =0,
   IP_STREAMING_EVENT_REACHED_EOS,
   IP_STREAMING_EVENT_REACHED_BOS,
   IP_STREAMING_STOPPED,    /*Streaming of data from server stopped*/
   IP_STREAMING_EVENT_TYPE_LAST
}IP_STREAMING_EVENT_TYPE;

/* IP-Zapper project specific changes. */

#define HDISHIM_EV_IP_FRONT_END_NOT_LOCKED         (HDI_EV_OFFSET + 0x003D)

typedef struct {
   XCONNECTION xconnection;
   SHIM_IP_LOCK_FAILURES  lock_failure_reason;
}HDISHIM_PL_IP_FRONT_END_NOT_LOCKED;


#define HDISHIM_EV_IP_FRONT_END_LOCKED             (HDI_EV_OFFSET + 0x003E)
typedef struct {
   XCONNECTION xconnection;
}HDISHIM_PL_IP_FRONT_END_LOCKED;

/* End of IP-Zapper project specific changes. */

typedef struct _SHIM_USER_CONTENT_SELECTED_PIDS
{
    USHORT     video_pid;
    USHORT     audio_pid;
    USHORT     subtitle_pid;
}SHIM_USER_CONTENT_SELECTED_PIDS;

typedef struct _SHIM_USER_CONTENT_COMPONENT_DESCRIPTION
{
    int                           				 stream_id;                               /* stream id */
    SHIM_COMPONENT_TYPE             component_type;                    /* video, audio or subtitles */
    int    								 encoding;                           /* encoding format */
    char                                            language[SHIM_ISO_639_2B_LANG_SIZE];   /* language where applicable */
} SHIM_USER_CONTENT_COMPONENT_DESCRIPTION;

typedef struct _SHIM_USER_CONTENT_COMPONENTS
{
    int                                   num_components; /* number of components */
    SHIM_USER_CONTENT_COMPONENT_DESCRIPTION components[SHIM_MAX_USER_CONTENT_COMPONENTS_IN_FILE];
} SHIM_USER_CONTENT_COMPONENTS;

/* used to describe the type of data in a MS_PRIVATE_DATA instance */
typedef enum _SHIM_PRIVATE_DATA_TYPE
{
    SHIM_PRIVATE_DATA_TYPE_INVALID      = 0x0,
    SHIM_PRIVATE_DATA_TYPE_PMT          = 0x1, /*Data type to identify whether data is PMT*/
    SHIM_PRIVATE_DATA_TYPE_ECM          = 0x2, /*Data type to identify whether data is ECM*/
    SHIM_PRIVATE_DATA_TYPE_USER_CONTENT   = 0x04,
    SHIM_PRIVATE_DATA_TYPE_LAST         = 0x8  /*identify this is the last Private Data type*/
} SHIM_PRIVATE_DATA_TYPE;

/* data structure to hold PMT to be raise to the client */
typedef struct _SHIM_PMT_INFO
{
    XI64                  packet_number;/*Packet number of the pmt packet sent to CORE*/
    unsigned int          actual_pmt_size;/*size of the pmt data sent*/
    char                  pmt[SHIM_MAX_PMT_SIZE];/*pmt data sent to core*/

} SHIM_PMT_INFO;

/* data structure to hold block of ecms to be raise to the client */
typedef struct _SHIM_ECM_INFO
{
    XI64                  packet_number;/*Packet number of the ecm packet sent to CORE*/
    int                   num_packets;/*number of the packets sent*/
    unsigned int          actual_ecm_size; /*actual size of the ecm block below */
    char                  ecm_block[SHIM_MAX_ECM_SIZE];/*ecm data sent to CORE*/

} SHIM_ECM_INFO;

/* data structure to be used by the MSNFY_PrivateDataEx prototype */
typedef struct _SHIM_PRIVATE_DATA
{
    SHIM_PRIVATE_DATA_TYPE  data_type;/*type of private data from MS that is passed to CORE*/
    union
    {
        SHIM_ECM_INFO  ecm_info;/*ecm data sent to CORE as it is from MS*/
        SHIM_PMT_INFO  pmt_info;/*pcm data sent to CORE as it is from MS*/
       SHIM_USER_CONTENT_COMPONENTS comp_info;/*user component sent to CORE as send by MS*/
    }payload;
}SHIM_PRIVATE_DATA;

typedef struct shim_pl_network_pb_set_speed
{
   XCONNECTION             xconnection;  /* Xconnection information */
   LONG                    speed;           /* Play speed */
   int                     set_speed_status;  /* Play speed status */
}SHIM_IP_NW_PB_SET_SPEED;

typedef struct shim_pl_network_pb_position
{
   XCONNECTION             xconnection;
   ULONG                         position;
   int                       position_status;
}SHIM_IP_NW_PB_POSITION;


typedef enum _SHIM_POSITION_EVENT_TYPE
{
    SHIM_GET_POSITION         =0,
    SHIM_SET_POSITION         =1,
    SHIM_POSITION_TYPE_LAST
} SHIM_POSITION_EVENT_TYPE;

typedef struct shim_pl_network_pb_position_event_info
{
   SHIM_POSITION_EVENT_TYPE  event_type;
   int                       event_status;
}SHIM_IP_NW_PB_POSITION_EVENT_INFO;


typedef struct shim_pl_network_duration
{
   XCONNECTION             xconnection;/*xconnection info*/
   ULONG                         duration;/*Previous duration got from MS*/
   int 				 duration_status;/*Error status while get duration stored here*/
}SHIM_IP_NW_DURATION;

typedef enum _SHIM_ABR_ASSET_TYPE
{
    SHIM_ABR_ASSET_TYPE_INVALID = -1,
    SHIM_ABR_ASSET_TYPE_LIVE = 0,
    SHIM_ABR_ASSET_TYPE_VOD,
    SHIM_ABR_ASSET_TYPE_GROWING_VOD,
    SHIM_ABR_ASSET_TYPE_LAST,
} SHIM_ABR_ASSET_TYPE;

typedef struct _SHIM_ABR_SEGMENT_RANGE
{
    unsigned long start;    /* Start index of the segment range. */
    unsigned long end;      /* End index of the segment range. */
    BOOLEAN valid;          /* Will be false if structure is not intended segment range for a stream. */
}SHIM_ABR_SEGMENT_RANGE;

/*This Structure is for showing the IP information on the Diagnostic screen*/
typedef struct _SHIM_ABR_DIAGNOSTIC_INFO
{
    unsigned long  buffer_level_in_bytes;  /*Buffer level in bytes*/
    unsigned long  buffer_duration_in_milli;/*Buffer duration in milli secs*/
    unsigned long  observed_bitrate;/*Current bitrate */
    unsigned long  downloaded_chunk_no;    /* downloaded chunk number */
    unsigned long  decoded_chunk_no;    /*decoded chunk number*/
    unsigned long  downloaded_chunk_size;  /* downloaded chunk size */
    unsigned long  decoded_chunk_size;    /*decoded chunk size*/
    unsigned long  downloaded_chunk_bitrate;    /*downloaded chunk bitrate*/
    unsigned long  decoded_chunk_bitrate;    /*decoded chunk bitrate*/
    unsigned long  sub_chunnel_list_kbps[SHIM_MAX_ABR_SUB_CHANNELS];    /* sub channel list kbps */
    unsigned long  actual_sub_channels_num; /* actual size of the array above */
    SHIM_ABR_ASSET_TYPE  abr_asset_type;  /* Assest type Live or VOD */
    SHIM_ABR_SEGMENT_RANGE segment_ranges[SHIM_MAX_ABR_STREAM_TYPE];  /* V/A/S stream start and end segment number available in downloaded manifest */
    unsigned long  download_elapsed_time[SHIM_MAX_ABR_STREAM_TYPE];  /* Time taken in Video/Audio/Subtitle segment download */
    unsigned long  playlist_elapsed_time;  /* Time taken in Playlist file download */
    unsigned long  playlist_publish_time;  /* publishTime attribute from MPD file */
} SHIM_ABR_DIAGNOSTIC_INFO;

typedef struct _SHIM_ABR_ASSET_INFO
{
    SHIM_ABR_ASSET_TYPE  asset_type;
    unsigned int asset_duration;
    unsigned int is_tm_available;
}SHIM_ABR_ASSET_INFO;

typedef struct _SHIM_ABR_ERROR_STATUS_INFO
{
    SHIM_MS_STATUS  shim_error_status;
    void*           error_code;
}SHIM_ABR_ERROR_STATUS_INFO;

typedef struct _SHIM_VIDEO_PROFILE_CHANGED_INFO
{
    unsigned long bitrate;
    unsigned int horizontal_res;
    unsigned int vertical_res;
    BOOLEAN      is_interlaced;
}SHIM_VIDEO_PROFILE_CHANGED_INFO;

/*prototype of callback function registered to shim by core for the events  (EOF, BOF, Idle time-out)*/
typedef void (*IP_EVENTNFYCLBK)(XCONNECTION xconnection, SHIM_IP_EVENT_TYPE event, void *payload, size_t payload_size);

/* This is the function called by the core to set the parameters required for IP-TV/IP-VOD */
HDI_STATUS HDISHIM_SetIPParams(XCONNECTION xconnection,SHIM_IP_PARAM_TYPE type, SHIM_IP_PARAM *param);

/* This is the function which is called by the core to register callback function*/
HDI_STATUS HDISHIM_RegisterIPEventCb (XCONNECTION Xconnection, IP_EVENTNFYCLBK Callback);

/*This is the function which will be called by the core when the streaming from the server reaches end*/
HDI_STATUS HDISHIM_NotifyIPStreamingEvent(XCONNECTION xconnection, IP_STREAMING_EVENT_TYPE event);

/*
   These API's are add for IP-Zapper project.
   */
HDI_STATUS HDISHIM_ActivateIPFrontEnd (XCONNECTION xconnection,
                                    DEVICE_NO device_no);

HDI_STATUS HDISHIM_AddIPgroup(XCONNECTION xconnection, SHIM_NET_SOURCES netSrc);
HDI_STATUS HDISHIM_RemoveIPgroup(XCONNECTION xconnection, SHIM_NET_SOURCES netSrc) ;

HDI_STATUS HDISHIM_DeactivateIPFrontEnd(XCONNECTION xconnection,
      DEVICE_NO device_no);

HDI_STATUS SHIMDeactivateIPFrontEnd(XCONNECTION xconnection,
                                    DEVICE_NO device_no);

extern HDI_STATUS CORESetIPFrontEnds(DEVICE_NO IP_front_end);

HDI_STATUS HDISHIM_OpenRecordXt(XCONNECTION xconnection,
                           SHIM_OPEN_PARAMS *params,
                           TAG *tag_p)	;
HDI_STATUS HDISHIM_OpenPlayXt(XCONNECTION xconnection, SHIM_OPEN_PARAMS *params , TAG *tag_p);

HDI_STATUS HDISHIMGetDurationXt(TAG tag );
HDI_STATUS HDISHIM_PMTProcessingComplete( XCONNECTION xconnection );

HDI_STATUS HDISHIM_SetPATPMTHandle (XCONNECTION xconnection);
HDI_STATUS COREGetPatPMTContent (XCONNECTION xconnection,SHIM_MS_PAT_AND_PMT  *pat_pmt_data);
HDI_STATUS COREGetDestinationFilename (XCONNECTION xconnection, unsigned int params_length,char *buffer, FILE_OPEN_MODE *open_mode );

HDI_STATUS HDISHIM_TriggerRefreshStream(XCONNECTION xconnection, SHIM_STREAM_TYPE stream_type);

/* Till the below macros are added in HDI Includes it will be here */

#define     DMC_IP_FRONTEND_2    (DMC_MEMORY_FRONTEND_2)
#define     DMC_IP_FRONTEND_3    (DMC_MEMORY_FRONTEND_3)


/* This API is used to get the hot plug status of the specified interface */
HDI_STATUS HDISHIM_GetHotPlugAvailability(char *pcInterface_name_p, BOOLEAN *pbHot_Plug_Availability_p);

HDI_STATUS HDISHIMEnablePesFilterParams(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                  USHORT filter_qualifier,
                                  USHORT pid,
                                  XCONNECTION xconnection);

HDI_STATUS HDISHIMDisablePesFilterParams(DEVICE_NO device_no,
                                UBYTE pes_data_filter_id,
                                XCONNECTION xconnection);

HDI_STATUS HDISHIM_SetTTMLConsumerPid(XCONNECTION xconnection,
                                  ULONG pid);
                                  
#endif /*_SHIM_IP_INTERFACE_H_ */

