/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : RTSP
*  File Name           :  rtspdef.h
*  Author              :  Mohammed Nazeel
*  Originated          :  
*
*  Description         : RTSP Client Definitions.
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  
*
******************************************************************************/
#ifndef RTSP_DEF_H
#define RTSP_DEF_H
/* Max RTSP Command Length  */
#define COMMAND_LENGTH  (20)


/*  The port at which the streamer listens  */
#define CLIENT_START_LOCAL_PORT 2100
#define CLIENT_STREAMING_PORT_START 40000
#define CLIENT_STREAMING_PORT_END 60000
#define CLIENT_PORT             "2100-2101"
#define VOD_FILE_NAME_SZ        250 /*50*/
#define SERVER_URL_SIZE         256

/* the No of invalid messages ignored */

#define MAX_INVALID_MESSAGES 25

/* The length of the command line that can be entered by user   */
#define COMMAND_LINE_LENGTH (1024)
#define IP_ADDR_LENGTH (20)
#define BUFFER_LENGTH  (100)  /* Temporary buffer for creating rtsp commands */
#define RESPONSE_STRING_LENGTH  (1024)
#define PROTOCOL_VERSION (" RTSP/1.0")
#define NEW_LINE    ("\r\n")

#define MAX_NUMBER_OF_SERVERS       5
#define RTSP_TIMEOUT_OFFSET   10
#define INVALID_TIMER	-1
#define AUTH_NONCE_LENGTH (33)
#define MAX_SIZE_OF_PLAY_QUEUE  4
#define AUTH_RESPONSE_LENGTH (50)
#define AUTH_STOKEN_LENGTH	(512)
#define AUTH_USERNAME_LENGTH (50)
#define RTSP_DEFAULT_PORT (554)

#define INVALID_RESPONSE (0)
#define DESCRIBE_RESPONSE (1)

#ifndef FALSE
#define FALSE 0
#endif

#ifndef TRUE
#define TRUE 1
#endif

typedef enum _RTSP_HEADERS
{
    RTSP_HEADER_NONE = 0,
    RTSP_HEADER_ACCEPT ,
    RTSP_HEADER_ACCEPT_ENCODING,
    RTSP_HEADER_ACCEPT_LANGUAGE,
    RTSP_HEADER_ALLOW,
    RTSP_HEADER_AUTHORIZATION,
    RTSP_HEADER_BANDWIDTH,
    RTSP_HEADER_BLOCKSIZE,
    RTSP_HEADER_CACHE_CONTROL   ,
    RTSP_HEADER_CONFERENCE      ,
    RTSP_HEADER_CONNECTION      ,
    RTSP_HEADER_CONTENT_BASE        ,
    RTSP_HEADER_CONTENT_ENCODING    ,
    RTSP_HEADER_CONTENT_LANGUAGE ,
    RTSP_HEADER_CONTENT_LENGTH  ,
    RTSP_HEADER_CONTENT_LOCATION    ,
    RTSP_HEADER_CONTENT_TYPE        ,
    RTSP_HEADER_CSEQ                ,
    RTSP_HEADER_DATE                ,
    RTSP_HEADER_EXPIRES         ,
    RTSP_HEADER_FROM                ,
    RTSP_HEADER_HOST                ,
    RTSP_HEADER_IF_MATCH            ,
    RTSP_HEADER_IF_MODIFIED_SINCE   ,
    RTSP_HEADER_LAST_MODIFIED       ,
    RTSP_HEADER_LOCATION                ,
    RTSP_HEADER_PROXY_AUTHENTICATE  ,
    RTSP_HEADER_PROXY_REQUIRE       ,
    RTSP_HEADER_PUBLIC              ,
    RTSP_HEADER_RANGE               ,
    RTSP_HEADER_REFERER         ,
    RTSP_HEADER_RETRY_AFTER     ,
    RTSP_HEADER_REQUIRE_S1         ,
    RTSP_HEADER_REQUIRE_C1         ,
    RTSP_HEADER_RTP_INFO            ,
    RTSP_HEADER_SCALE               ,
    RTSP_HEADER_SPEED               ,
    RTSP_HEADER_SERVER          ,
    RTSP_HEADER_SESSION         ,
    RTSP_HEADER_TIMESTAMP           ,
    RTSP_HEADER_TRANSPORT           ,
    RTSP_HEADER_UNSUPPORTED     ,
    RTSP_HEADER_USERAGENT           ,
    RTSP_HEADER_VARY                ,
    RTSP_HEADER_VIA             ,
    RTSP_HEADER_WWW_AUTHENTICATE,
    SDP_INFO,
    SPECIAL_URL,
    GET_PARAMETER_BODY,
    TIMESHIFT_RANGE,

	/*RTSP Extensions*/

	RTSP_HEADER_XNOTICE=100,


	RTSP_HEADER_AUTHERIZATION=200,
	RTSP_HEADER_STOKEN,
	/* GET VOD specific Headers*/
	RTSP_HEADER_UUDATA = 300,
    RTSP_HEADER_CONTROL_SESSION,
    RTSP_HEADER_TUNING,
	RTSP_HEADER_CHANNEL,
	RTSP_HEADER_NOTICE,
    RTSP_HEADER_STREAM_CONTROL_PROTO, /* Stream ctrl protocol to be send in RTSP setup request */
    RTSP_HEADER_CLIENT_SESSION_ID, /* client session id to be send in RTSP setup request */
    RTSP_HEADER_ONDEMAND_SESSION_ID /* Comes in setup response reqd to be sent in teardown etc request*/
} RTSP_HEADERS;


typedef enum _rtsp_commands
{
    COMMAND_NONE,
    DESCRIBE,
    OPTIONS,
    SETUP,
    PLAY,
    PAUSE,
    TEARDOWN,
    GET_PARAMETER,
    ANNOUNCE,
    SET_PARAMETER,
    REDIRECT,
    PING
} RTSP_COMMAND;

typedef enum _rtsp_error_code
{
    RTSP_CONTINUE = 100,
    RTSP_OK=200,
    RTSP_CREATED=201,
    RTSP_LOW_STORAGE_SPACE=250,
    RTSP_MULTIPLE_CHOICES=300,
    RTSP_MOVED_PERMENANTLY=301,
    RTSP_MOVED_TEMPORARILY=302,
    RTSP_SEE_OTHER=303,
    RTSP_NOT_MODIFIED=304,
    RTSP_USE_PROXY=305,
    RTSP_BAD_REQUEST=400,
    RTSP_UNAUTHORIZED=401,
    RTSP_PAYMENT_REQUIRED=402,
    RTSP_FORBIDDEN=403,
    RTSP_NOT_FOUND=404,
    RTSP_METHOD_NOT_ALLOWED=405,
    RTSP_NOT_ACCEPTABLE=406,
    RTSP_PROXY_AUT_REQUIRED=407,
    RTSP_REQUEST_TIMEOUT=408,
    RTSP_GONE=410,
    RTSP_LENGTH_REQUIRED=411,
    RTSP_PRECONDITION_FAILED=412,
    RTSP_REQUEST_ENTITY_TOO_LARGE=413,
    RTSP_REQUEST_URI_TOO_LARGE=414,
    RTSP_UNSUPPORTED_MEDIA_TYPE=415,
    RTSP_PARAMETER_NOT_UNDERSTOOD=451,
    RTSP_CONFERENCE_NOT_FOUND=452,
    RTSP_NOT_ENOUGH_BANDWIDTH=453,
    RTSP_SESSION_NOT_FOUND=454,
    RTSP_METHOD_NOT_VALID=455,
    RTSP_HEADER_FIELD_NOT_VALID=456,
    RTSP_HEADER_INVALID_RANGE=457,
    RTSP_PARAMETER_READ_ONLY=458,
    RTSP_AGGREGATE_OPT_NOT_ALLOWED=459,
    RTSP_ONLY_AGGREGATE_OPT_ALLOWED=460,
    RTSP_UNSUPPORTED_TRANSPORT=461,
    RTSP_DESTINATION_UNREACHABLE=462,
    RTSP_INTERNAL_SERVER_ERROR=500,
    RTSP_NOT_IMPLEMENTED=501,
    RTSP_BAD_GATEWAY=502,
    RTSP_SERVICE_UNAVAILABLE=503,
    RTSP_GATEWAY_TIME_OUT=504,
    RTSP_VERSION_NOT_SUPPORTED=505,
    RTSP_INVALID_SERVICE_GROUP=509,
    RTSP_OPTION_NOT_SUPPORTED=551,
    RTSP_SELF_DEFINED_UNKNOWN_ERROR=600,
    RTSP_INSUFFICIENT_BANDWIDTH=601,
    RTSP_SERVER_BUSY=602,
    RTSP_ACCESSED_BANDWIDTH_INSUFFICIENT=603,
    RTSP_UNAUTHORIZED_USER=604,
    RTSP_INSUFFICIENT_PAYMENT=605

}RTSP_ERROR_CODE;



/* Basic RTSP Command Strings */
#define DESCRIBE_COMMAND            ("DESCRIBE ")
#define SETUP_COMMAND               ("SETUP ")
#define PLAY_COMMAND                ("PLAY ")
#define PAUSE_COMMAND               ("PAUSE ")
#define TEARDOWN_COMMAND            ("TEARDOWN ")
#define GET_PARAMETER_COMMAND       ("GET_PARAMETER ")
#define SET_PARAMETER_COMMAND       ("SET_PARAMETER ")
#define ANNOUNCE_COMMAND            ("ANNOUNCE ")
#define OPTIONS_COMMAND             ("OPTIONS ")
#define PING_COMMAND                ("PING ")

/* Streaming Transport Methods*/

#define UDP_AVP_STRING          ("UDP/AVP")
#define RAW_AVP_STRING         ("RAW/AVP")
#define RTP_AVP_STRING          ("RTP/AVP")
#define RTP_AVP_UDP_STRING  ("RTP/AVP/UDP")
#define RTP_AVP_TCP_STRING  ("RTP/AVP/TCP")
#define MP2T_DVBC_QAM_STRING ("MP2T/DVBC/QAM")
#define MP2T_DVBC_UDP_STRING ("MP2T/DVBC/UDP")
#define RAW_RAW_UDP_STRING   ("RAW/RAW/UDP")
#define MP2T_AVP_UDP_STRING  ("MP2T/AVP/UDP")



#endif   /* RTSP_DEF_H */

