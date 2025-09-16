/*
Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
*/

/**
 * @mainpage MS - Media Streamer
 *
 * MS Header File
 *
 * The Media Streamer component is responsible for streaming media
 * to, from and within the STB. In general, it handles the streaming aspects
 * of the record and playback processes, including trick modes and network
 * streaming (IP). For clarification, MS deals with the low level streaming
 * of the streams and not with the SI events.
 * The streaming includes segmentation, synchronization and CA synchronization.
 *
 *
 * @author Yair Mirsky
 * @version ?
 * @date
 *
 *
 */

/* decide on header file version strategy for version tag! */

/*
  ===========================================================================
  VSS file:    $Workfile: filter.h $    $Revision: 5 $
  VSS last change: $Author: Ymirsky $ $Date: 5/31/04 9:39a $ $Modtime: 5/24/04 8:42a $

*/

/**
 * @brief Media Streamer (MS) API
 *
 */

#ifndef MS_H
#define MS_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "nds/xstd.h"   /* for xint64_t */
#include "xtvtypes.h"

#if defined(ENABLE_FT) || (ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK)
#include "ip_defs.h" /* for IP_DEFS_MAX_HTTP_URL_LEN */
#endif /* ENABLE_FT */

/**
 * @defgroup MS_API_XTT432_GROUP MS interface
 *
 * @{
 */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief maximum size of the extended_info string.
   see MS_OpenItem, MS_PrepareItem . in pdl the url can be up to 1024*/
#define MAX_EXTENDED_INFO_LENGTH 2000

/* for now there is no case of more than 10 ECMs to raise */
#define MAX_ECM_SIZE (188*5)
#define MAX_PMT_SIZE 2048

#define MAX_ABR_SUB_CHANNELS 32
#define MAX_ABR_STREAM_TYPE 3

/** @brief The maximum length of ipv4 address
    should be equal to INET_ADDRSTRLEN posix definition (16)
    (i.e. ddd.ddd.ddd.ddd )
*/
#define IP4_ADDR_LEN 16

/** @brief The maximum length of ipv6 address
    should be equal to INET6_ADDRSTRLEN posix definition (46)
    (i.e.  2001:0db8:85a3:0000:0000:8a2e:0370:7334 ) */
#define IP6_ADDR_LEN 46

/** @brief The maximum length of port
    (i.e. 65535 )
*/
#define PORT_LEN 5


/** @brief The maximum number of notifications
    that the MS MONITOR can return in a second
*/
#define MAX_NOTIFICATIONS_IN_SECOND 10

/* invalid video / audio PID (uint16_t) [pids are 13 bits] */
#define MS_INVALID_PID (0xFFFFU)

/* ISO 639-2/B language identifier size, INCLUDING NULL termination */
#define MS_ISO_639_2B_LANG_SIZE (4)

/* Max number of components (streams) within a container file */
#define MAX_USER_CONTENT_COMPONENTS_IN_FILE (20)

/** @brief The maximum time in milli that can
    be set to get a notifications from MS MONITOR.
    Currently set to 2 hours.
*/
#define MS_MAX_NOTIFICATION_TIME_MILLI (2*60*60*1000)

/** @brief The maximum size in bytes for the "ContentFormat" part of the "ProtocolInfo" defined ni section 2.5.2 of the dlna specifications
 */
#define MAX_DLNA_CONTENT_FORMAT_SIZE (512)

/** @brief The maximum number of multicast addresses per connection
*/
#define MAX_MULTICAST_ADDRESSES  3

/* default jitter to on demux - when working with clock AV  this will be the jitter. */
#define DISPLAY_CHUNK_DEMUX_DEFAULT_JITTER 100

/** @brief  Return status of function calls
 */

/*===========================================================================*/
/*
 * @brief Callback definition, MS notifies.
 * @pre MS_RegisterTranscodeOutputTimingHandler was called.
 * orig_PTS - the PTS of the original content frame
 * tx_PTS - the PTS of the content frame encoded anew
 * tx_offset - milliseconds of frame position within encoded transport stream
 * @temporal synchronous, immediate
 */
typedef void (*MS_TIMING_NOTIFY_FUNC)(
                                    XCONNECTION xcon,
                                    xint64_t orig_PTS,
                                    xint64_t tx_PTS,
                                    xint64_t tx_ms);

/*===========================================================================*/
/*
 * @brief Callback definition, MS notifies whenever there is a seek request.
 * @pre MS_RegisterNfyTranscodeSeek should be called by the client
 * xconn - xconnection of the session
 */
typedef void (*MS_TRANSCODE_SEEK_NOTIFY_FUNC) (XCONNECTION xconn);

typedef enum _MS_STATUS
{
    MS_STATUS_OK = 0,   /*!< @brief No error*/
    MS_STATUS_NOT_ALLOWED, /*!< @brief Action is not allowed at current state. */
    MS_STATUS_OS_ERROR, /*!< @brief Error when calling OS function. */
    MS_STATUS_UNSUPPORTED_SPEED, /*!< @brief The equested speed is not
				             supported. */
    MS_STATUS_POSITION_OUT_OF_BOUNDS, /*!< @brief The requested playback
					          position is not within the
						  bounds of the item. */
    MS_STATUS_SET_SPEED_POSITION_ERROR, /*!< @brief Failed to set new speed
					            or new position. */
    MS_STATUS_TRICK_MODE_ERROR, /*!< @brief Error when performing trick modes. */
    MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR, /*!< @brief Error from MDI
						          when converting time
							  2 packet */
    MS_STATUS_DECODERS_ERROR,     /*!< @brief A decoders error has occurred. */
    MS_STATUS_ES_FILTER_ERROR,    /*!< @brief A ES filter error has occurred. */
    MS_STATUS_DEMUX_INPUT_ERROR,  /*!< @brief A demux input or chunk input
					      device error has occurred. */
    MS_STATUS_DEMUX_OUTPUT_ERROR, /*!< @brief A demux output device error has occured */
    MS_STATUS_OUTPUT_BUFFER_ERROR, /*!< @brief A [generic] output
					      device error has occurred. */
    MS_STATUS_MUX_ERROR,  /*!< @brief A muxer device error has occured */
    MS_STATUS_DEMUX_REMUX_ERROR,  /*!< @brief A demux remux device error
				              has occurred. */
    MS_STATUS_DEMUX_OUTPUT_OVERFLOW, /*!< @brief An overflow in the demux output
				       buffer has occurred. */
    MS_STATUS_FILE_ERROR, /*!< @brief A general file system access error
			    has occurred. */
    MS_STATUS_FILE_READ_ERROR, /*!< @brief  reading to file has failed. */
    MS_STATUS_FILE_WRITE_ERROR, /*!< @brief writing from file had failed. */
    MS_STATUS_NO_SPACE_ON_DISK, /*!< @brief Disk write failed, no space left
				  on disk . */
    MS_STATUS_BUFFER_ERROR, /*!< @brief A buffer error has occurred */
    MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE,  /*!< @brief OTT ABR live specific err */

    MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE, /*!< @brief if ABR OTT chunk missed its meta data (iframe, CA indexing) this event raised*/

    MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE, /*!< @brief if ABR OTT chunk missed its PMT this event raised*/

    MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED, /*!< @brief if ABR OTT serveice has only availible bitrate higher than the allowed max bitrate, this event raised*/

    MS_STATUS_GPDMA_ERROR, /*!< @brief GPDMA specific error */

    MS_STATUS_CMD_ERROR, /*!< @brief CMD specific error */

    MS_STATUS_RESOLVE_DEVICE_ERROR, /*!< @brief Error from the middleware
				                device resolver */
    MS_STATUS_MDI_ERROR, /*!< @brief Error from the metadata */
    MS_STATUS_CA_RANGE_ERROR, /*!< @brief Error from ca_range */
    MS_STATUS_ERROR,            /*!< @brief A general error. */
    MS_STATUS_INVALID_ITEM,     /*!< @brief The item doesn't exist. */
    MS_STATUS_NO_MEMORY,        /*!< @brief MediaStreamer does not
				   	    have enough memory to allocate */
    MS_STATUS_NO_PECM ,         /*!< @brief CA returned range BLOCKED due
                                            to no PECM */
    MS_STATUS_NOT_IMPLEMENTED,  /*!< @brief The functionality has not
				  	    been implemented yet. */
    MS_STATUS_NETWORK_ERROR, /*!< @brief A network error has occurred. */
    MS_STATUS_NETWORK_TIMED_OUT, /*!< @brief network communication timed out */
    MS_STATUS_NETWORK_RESET,	/*!< @brief network connection has been reset */
    MS_STATUS_NETWORK_PARTIAL,    /*!< @brief network response partial content (206) */

    MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_USER_ABORT, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST, /*!< @brief IP specific error (http 400)*/
    MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_NO_DATA, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_TCP_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND, /*!< @brief IP specific error (http 404)*/
    MS_STATUS_NETWORK_IP_ERR_INVALID_URL, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_INTERNAL, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED,
    MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED,
    MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED,
    MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT,
    MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED,
    MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED,
    MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED,
    MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED,
    MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED,
    MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE,
    MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED,
    MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT,
    MS_STATUS_NETWORK_IP_ERR_CONFLICT,
    MS_STATUS_NETWORK_IP_ERR_GONE,
    MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED,
    MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED,
    MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE,
    MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG,
    MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE,
    MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE,
    MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED,
    MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED,
    MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY,
    MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE,
    MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT,
    MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED,
    MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED, /*MRDVR (nfs based multiroom) - Maximum number of renmote playback sessions reached*/


    MS_STATUS_NETWORK_SOCKET_ERROR,
    MS_STATUS_NETWORK_STREAMING_TIMEOUT,
    MS_STATUS_NETWORK_STREAMING_ERROR,
    MS_STATUS_NETWORK_CONNECTION_LOST,

    MS_STATUS_NETWORK_IPTV_SOCKET_ERROR,
    MS_STATUS_NETWORK_IPTV_STREAMING_ERROR,

    MS_STATUS_RASP_OVERFLOW, /*!< @brief Error META_RASP_OVERFLOW returned by the metadata */
    MS_STATUS_FATAL_ERROR,      /*!< @brief A fatal error has occurred.
					    Application needs to be restarted */
    MS_STATUS_REMUX_RESET,  /*!< @brief remux reset needs to be done due to miss alignment
	                                    in demux output buffer in BDL recording*/
    MS_STATUS_OUT_PTS_TIMEOUT, /*!< @brief error status for when the "out" pts was not seen by the
				 ES Processor for more time than the given timeout   */
    MS_STATUS_IN_PTS_TIMEOUT, /*!< @brief error status for when the "in" pts was not seen by the
				ES Processor for more time than the given timeout   */
    MS_STATUS_AVCU_IO_ERROR, /* AVCU returned IO error. */

    MS_STATUS_CLIENT_NFY_NOT_REQUIRED , /* action fsm was triggered but no notification to client is needed*/

    MS_STATUS_OPERATION_CANCELED, /* the operation return due to cancel */
    MS_STATUS_DEVICE_IN_USE,
    MS_STATUS_NO_VALID_AUDIO, /*Dynamic‚ switching to an item with no audio or main Live had no audio*/
    MS_STATUS_NOT_RUNNING,
    MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED,
    MS_STATUS_DRM_AUTH_ERROR,
    MS_STATUS_DRM_HW_ERROR,
	MS_STATUS_SMART_CARD_REMOVED,  /* Status that represents information to be sent to horizontal cilent */
	MS_STATUS_FEATURE_DISABLED, /* Status that represents information to be sent to horizontal cilent */
	MS_STATUS_HDD_FORMAT_STARTED, /* Status that represents information to be sent to horizontal cilent */
	MS_STATUS_THERMAL_SHUTDOWN_STARTED, /* Status that represents information to be sent to horizontal cilent */
	MS_STATUS_SW_UPDATE_STARTED, /* Status that represents information to be sent to horizontal cilent */
    MS_STATUS_MAX_REQUEST_LIMIT_EXCEEDED_ERROR, /* error status when maximum app info limit is reached */
	MS_STATUS_SERVICE_UNAUTHORISED,  /* Status that represents information to be sent to horizontal cilent */
    MS_STATUS_AVCU_CONTENT_DECRYPTION_ERROR, /* AVCU content decryption error. */
    MS_STATUS_AVCU_CONTENT_READ_DISK_ERROR, /* AVCU downloaded content playback failure. */
    MS_STATUS_AVCU_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR, /* AVCU content playback failure - Copy Protection Not supported */
    MS_STATUS_AVCU_INDEX_RETRIEVAL_ERROR,
    MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM, /* AVCU content playback failure - Unsupported Media KeySystem */

    MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_CONTEXT, /* AVCU content playback failure - create context error. */
    MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE, /* AVCU content playback failure - create decrypter instance error. */
    MS_STATUS_USB_CAM_DEMUX_OUTPUT_OVERFLOW,   /* USB CAM */
    MS_STATUS_DVBCI_CONTROLLER_INPUT_CHUNK_ERROR,   /* USB CAM */
    MS_STATUS_DVBCI_CONTROLLER_OUTPUT_CHUNK_ERROR,   /* USB CAM */
    MS_STATUS_DVBCI_CONTROLLER_ERROR,   /* USB CAM */
    MS_STATUS_LAST   /*!< @brief Last value */
}  MS_STATUS;

/**
 * @brief reference point
 */
typedef enum _MS_REF_POINT
{
    MS_REF_POINT_INVALID = 0,  	/*!< @brief invalid value (don't use it) */

    MS_REF_POINT_START,     	/*!< @brief begin of file */
    MS_REF_POINT_END,       	/*!< @brief end of file */
    MS_REF_POINT_CURRENT,  	/*!< @brief current playback position */
    MS_REF_POINT_CURRENT_INJECTION, /*!< @brief current playback injection position */

    MS_REF_POINT_LAST      	/*!< @brief Last value (don't use it)*/
} MS_REF_POINT;

/**
 * @brief position type: by packet or time
 */
typedef enum _MS_POSITION_TYPE
{
    MS_POSITION_TYPE_INVALID = 0,

    MS_POSITION_TYPE_BY_PACKET,
    MS_POSITION_TYPE_BY_TIME,

    MS_POSITION_TYPE_LAST
} MS_POSITION_TYPE;

/**
 * @brief position descriptor
 */

typedef struct _MS_POSITION
{
    MS_REF_POINT  	fromWhere;  /*!< @brief reference point to
					  calculate offset from*/
    XLONG	  	offset;     /*!< @brief offset in milliseconds from
				      the refference point */
} MS_POSITION;


/**
 * @brief The states of the Item state-machine.
 In case of errors, MS expects correct error handling/recovery according to
 the specific error code (MS_STATUS). Typically, closing the connection.
 */
typedef enum _MS_ITEM_STATE
{
    MS_ITEM_STATE_INVALID=0, /*!< @brief invalid value (don't use it)*/

    MS_ITEM_OPENED,  /*!< @brief Item has been opened succesfully */
    MS_ITEM_PREPARED,/*!< @brief Item has prepared and hadware is configured */
    MS_ITEM_PREPARED_LEVEL_2, /*!< @brief Tere are some connections (e.g ABR) that need the prepare process to be devided to 2 calls.
				So this is a unique identifier for the second prepare call */
	MS_ITEM_PREPARED_LEVEL_3, /*!< @brief Tere are some connections (e.g stream from net) that need the prepare process to be devided
					to 3 calls. So this is a unique identifier for the third prepare call */
    MS_ITEM_RUNNING, /*!< @brief Data is being pumped to the destination device
		      (could be section filter, decoder or disk) */
    MS_ITEM_STOPPED, /*!< @brief Item stopped pumping data and is prepared again
		       to run again */
    MS_ITEM_FREED,   /*!< @brief Item Freed resources and is needs to get preapre and run in order to run */
    MS_ITEM_CLOSED,  /*!< @brief Item has been closed */
    MS_ITEM_ERROR,   /*!< @brief Item has encountered an error during changing state */
    MS_ITEM_UNSOLICITED_ERROR, /*!< @brief Run-time error has occurred (not result
				 of changing state) */
    MS_ITEM_STATE_LAST/*!< @brief Last value (don't use it)*/
} MS_ITEM_STATE;

/**
 * @brief the various types of supported Xconnections
 */
typedef enum _MS_XCON_TYPE
{
    MS_XCON_TYPE_INVALID=0,             /*!< @brief invalid value (don't use it)*/

    MS_XCON_TYPE_LOCAL_PLAYBACK,        /*!< @brief local playback */
    MS_XCON_TYPE_LOCAL_BDL_RECORD, 	/*!< @brief BDL local record */
    MS_XCON_TYPE_LOCAL_RECORD, 	    	/*!< @brief local record */
    MS_XCON_TYPE_LOCAL_LIVE, 	    	/*!< @brief local live */
    MS_XCON_TYPE_SERVER_LIVE, 	    	/*!< @brief MediaStreamer live to network */
    MS_XCON_TYPE_SERVER_PLAYBACK,   	/*!< @brief MediaStreamer playback to network */
    MS_XCON_TYPE_CLIENT_VOD,        	/*!< @brief VOD (and possibly data) streaming from
				    	   ip to demux and decoders */
    MS_XCON_TYPE_DISK_COPY,         	/*!< @brief streaming from disk (file) to another file */
    MS_XCON_TYPE_FILE_TRANSFER,         /*!< @brief streaming from remote location to another file */
    MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE, /*!< @brief playing live from  net with adaptive bitrate
					  to avoid video freezes (source is NDS HE )*/
    MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD, /*!< @brief playing Vod from  net with adaptive bitrate
					 to avoid video freezes (source is NDS HE )*/
    MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD,/*!< @brief playing Vod from a remote Smooth Streaming server (Microsoft Headent) by using the ABRlib*/
    MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE,/*!< @brief playing Live from a remote Smooth Streaming server (Microsoft Headent) by using the ABRlib*/
    MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD, /*!< @brief downloading smooth streaming content using ABRlib and keeping it on the disk  */
    MS_XCON_TYPE_STREAM_FROM_NETWORK,   /*!< @brief MediaStreamer playback\live from netwrok */
    MS_XCON_TYPE_PLAYBACK_TO_NETWORK,   /*!< @brief MediaStreamer playback to network */
    MS_XCON_TYPE_LIVE_TO_NET,           /*!< @brief MediaStreamer live to network/vertical client (without transcoding)*/
    MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET, /*!< @brief MediaStreamer transcode-playback to network */
    MS_XCON_TYPE_TRANSCODE_TO_DISK,     /*!< @brief MediaStreamer transcode to disk */
    MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER, /*!< @brief Mediashare DLNA client */
    MS_XCON_TYPE_SERVER_EXPORT,         /*!< @brief exporting stream file to network (shared planner server) */
    MS_XCON_TYPE_CLIENT_IMPORT,         /*!< @brief importing stream file from network (shared planner client) */
    MS_XCON_TYPE_PLAY_USER_CONTENT,     /*!< @brief play back a "horizontal" file (not NDS recorded partial stream */
    MS_XCON_TYPE_IP_CLIENT_VOD,         /*!< @brief streaming VOD from network to demux and decoder */
    MS_XCON_TYPE_UDP_CLIENT,            /*!< @brief streaming UDP unicast or multicast with or without A/V to demux */
    MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX,/*!< @brief streaming DTT from dtt usb tuner without A/V to demux */
    MS_XCON_TYPE_UDP_TO_DEMUX,          /*!< @brief streaming UDP multicast without A/V to demux */
    MS_XCON_TYPE_IPTV_LIVE,            /*!< @brief streaming UDP multicast with A/V to demux */
    MS_XCON_TYPE_IPTV_RECORD,          /*!< @brief record UDP multicast stream*/
    MS_XCON_TYPE_TRANSFER_TO_NET,       /*!< @brief transfer content (e.g. sideloaded content) on the HDD to a horizontal client */
    MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT, /*!< @brief MediaStreamer live to horizontal device (without transcoding) */
	MS_XCON_TYPE_PLAYBACK_TO_CD,		/*!< @brief MediaStreamer playback to Companion device (without transcoding) */
    MS_XCON_TYPE_USB_CAM_LIVE,	        /*!< @brief USB CAM Live Xconnection */
    MS_XCON_TYPE_LAST                   /*!< @brief Last value (don't use it)*/
} MS_XCON_TYPE;

/**
 * @brief xxx
 */
typedef enum _MS_COMPONENT_CONFIG_OPERATION
{
    MS_COMPONENT_OPERATION_INVALID = 0,     /*!< @brief invalid value (don't use it)*/

    MS_COMPONENT_OPERATION_ADD,        /*!< @brief add component */
    MS_COMPONENT_OPERATION_REMOVE,     /*!< @brief remove component */
    MS_COMPONENT_OPERATION_REMOVE_ALL, /*!< @brief remove all components */
    MS_COMPONENT_OPERATION_CHANGE,     /*!< @brief refresh that components */
    MS_COMPONENT_OPERATION_UPDATE, /*!< @brief update only streamids to continue new period playback */
    MS_COMPONENT_OPERATION_LAST        /*!< @brief Last value (don't use it)*/

} MS_COMPONENT_CONFIG_OPERATION;

/**
 * @brief xxx
 */
typedef enum _MS_COMPONENT_TYPE
{
    MS_COMPONENT_TYPE_INVALID =	0, /*!< @brief invalid value (don't use it)*/

    MS_COMPONENT_VIDEO, 	   /*!< @brief video component of stream */
    MS_COMPONENT_AUDIO,		   /*!< @brief audio component of stream */
    MS_COMPONENT_SUBTITLES,        /*!< @brief subtitles component of stream */

    MS_COMPONENT_TYPE_LAST 	   /*!< @brief Last value (don't use it)*/
} MS_COMPONENT_TYPE;

/**
 * @brief xxx
 */
typedef enum _MS_COMPONENT_ENCODING_TYPE
{
    MS_COMPONENT_ENC_TYPE_INVALID = 0, /*!< @brief invalid value (don't use it)*/

    MS_COMPONENT_ENC_VIDEO_MPEG1,      /*!< @brief video mpeg1 encoding */
    MS_COMPONENT_ENC_VIDEO_MPEG2,      /*!< @brief video mpeg2 encoding */
    MS_COMPONENT_ENC_VIDEO_MPEG4,      /*!< @brief video mpeg4 h.264 encoding */
    MS_COMPONENT_ENC_VIDEO_MPEG4_P2,   /*!< @brief video mpeg4 part 2 encoding */
    MS_COMPONENT_ENC_VIDEO_VC1,        /*!< @brief video VC1 encoding */
    MS_COMPONENT_ENC_VIDEO_HEVC,        /*!< @brief video HEVC encoding */
    MS_COMPONENT_ENC_VIDEO_LAST,       /*!< @brief marker for last video */

    MS_COMPONENT_ENC_AUDIO_MPEG_ISO,   /*!< @brief audio decoder corresponding to CDI "MPEG_ISO" */
    MS_COMPONENT_ENC_AUDIO_AAC_ADTS,   /*!< @brief audio decoder corresponding to CDI "AAC_ADTS" */
    MS_COMPONENT_ENC_AUDIO_AAC_LOAS,   /*!< @brief audio decoder corresponding to CDI "AAC_LOAS" */
    MS_COMPONENT_ENC_AUDIO_AC3,        /*!< @brief audio decoder corresponding to CDI "AC3" */
    MS_COMPONENT_ENC_AUDIO_DTS,        /*!< @brief audio decoder corresponding to CDI "DTS" */
    MS_COMPONENT_ENC_AUDIO_AC3_PLUS,   /*!< @brief audio decoder corresponding to CDI "AC3_PLUS" */
    MS_COMPONENT_ENC_AUDIO_DOLBY_TRUE_HD, /*!< @brief audio decoder corresponding to CDI "DOLBY_TRUE_HD" */
    MS_COMPONENT_ENC_AUDIO_WMA9,       /*!< @brief audio decoder corresponding to CDI "WMA9" */
    MS_COMPONENT_ENC_AUDIO_WMA_PRO,    /*!< @brief audio decoder corresponding to CDI "WMA_PRO" */

    MS_COMPONENT_ENC_AUDIO_PCM,        /*!< @brief PCM. Under current CDI PCM can no longer be palayed through the audio decoder. Instead
					 it has to be played through the PCM PLAYER */

    MS_COMPONENT_ENC_SUBTITLE_SRT,     /*!< @brief external subtitles SRT file */

    MS_COMPONENT_ENC_AUDIO_ANY,        /*!< @brief General audio encoding */

    MS_COMPONENT_ENC_SUBS_SRT,         /*!< @brief subtitles decoder decoding SRT format */
    MS_COMPONENT_ENC_SUBS_TTML,         /*!< @brief subtitles decoder decoding TTML format */

    MS_COMPONENT_ENC_TYPE_LAST 	       /*!< @brief Last value (don't use it)*/
} MS_COMPONENT_ENCODING_TYPE;

/**
 * @brief xxx
 */
typedef enum _MS_ITEM_EVENT_TYPE
{
    MS_ITEM_EVENT_TYPE_INVALID=0, /*!< @brief invalid value (don't use it)*/

    MS_ITEM_EVENT_NET_SRC_RUNNING,   /*!< @brief A network source has started
				       to recieve data at a certain rate */
    MS_ITEM_EVENT_NET_SRC_TIMED_OUT, /*!< @brief A network source has not
			       receive data for certain period of time */
    MS_ITEM_EVENT_POSITION_PROGRESS, /*!< @brief progress occured in stream
				       (position in time changed,
				       or max time between events reached) */
    MS_ITEM_EVENT_BYTES_PROGRESS, /*!< @brief progress occured in stream
				    (more bytes played or written to disk,
				    or max time between events reached) */
    MS_ITEM_EVENT_PTS_TO_NPT,     /*!< @brief a new mapping of PTS to NPT is
				  available. */
    MS_ITEM_EVENT_MONITOR_STOPPED, /*!< @brief monitor was stopped, client may
				     now call DestroyMonitor*/
    MS_ITEM_EVENT_UNDERFLOW,	/*!< @brief Decoder is in starvation, there
				  are no more frames to decode */
    MS_ITEM_EVENT_UNDERFLOW_RECOVERED, /*!< @brief new data has arrived, and decoder
					 has data to decode */
    MS_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE, /*!< @brief new data has arrived, and decoder
					 has data to decode */
    MS_ITEM_EVENT_INJECTION_COMPLETED, /*!< @brief injection of data till Dynamic boundary
					 was completed. */
    MS_ITEM_EVENT_SIGNAL_LOCKED, /*!< @brief used in connection that MS tunes the signal (e.g live over the net)*/

    MS_ITEM_EVENT_SIGNAL_UNLOCKED,  /*!< @brief used in connection that MS tunes the signal (e.g live over the net)*/

    MS_ITEM_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE,  /*!< @brief used in ABR connection to signal a failure in the pointer file retrieving */

    MS_ITEM_EVENT_ABR_POSITION_EXPIRED, /*!< @brief used in ABR connection to sugnak that data of the current position is no longer available in the server (e.g after long pause)*/

    MS_ITEM_EVENT_ABR_DIAGNOSTIC, /*!< @brief exposes diagnostic about OTT ABR playback */

    MS_ITEM_EVENT_ABR_ASSET_INFO, /*!< @brief exposes asset information in OTT ABR playback: See MS_ABR_ASSET_INFO for details */

    MS_ITEM_EVENT_IP_STREAMING_SERVICE_FAILURE,  /*!< @brief used in connection that MS tunes the signal (e.g live over the net)*/

    MS_ITEM_EVENT_ABR_META_DATA_IS_NOT_AVAILABLE, /*!< @brief if ABR OTT chunk missed its meta data (iframe, CA indexing) this event raised*/

    MS_ITEM_EVENT_ABR_PMT_IS_NOT_AVAILABLE, /*!< @brief if ABR OTT chunk missed its PMT this event raised*/

    MS_ITEM_EVENT_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED, /*!< @brief if ABR OTT serveice has only availible bitrate higher than the allowed max bitrate, this event raised*/

    MS_ITEM_EVENT_DECODER_STARVATION,/*!< @brief only for xcon STREAM_FROM_NETWORK this event is raised to caller, useful for error identification at IPC side*/

    MS_ITEM_EVENT_TRANSCODED_TIME_NFY,/*!< @brief used for subtitle transcoding notification*/

    MS_ITEM_EVENT_FRAME_PRESENTED,/*!< @brief used for video first frame presented notification*/

    MS_ITEM_EVENT_ABR_NETWORK_ERROR, /*!< @brief used for ABR network error notification */
    
    MS_ITEM_EVENT_ABR_DISK_ERROR, /*!< @brief used for ABR disk error notification */

    MS_ITEM_EVENT_TYPE_VIDEO_PROFILE_CHANGED, /*!< @brief used for video profile change notification */

    MS_ITEM_EVENT_ABR_INDEX_RETRIEVAL_ERROR, /*!< @brief used for index reterival error(mpd download) notification */

    MS_ITEM_EVENT_TYPE_LAST /*!< @brief Last value (don't use it)*/
} MS_ITEM_EVENT_TYPE;

typedef enum _MS_ABR_ASSET_TYPE
{
	MS_ABR_ASSET_TYPE_INVALID = -1,
	MS_ABR_ASSET_TYPE_LIVE = 0,
	MS_ABR_ASSET_TYPE_VOD,
	MS_ABR_ASSET_TYPE_GROWING_VOD,
	MS_ABR_ASSET_TYPE_LAST,
} MS_ABR_ASSET_TYPE;

/**
 * @brief xxx
 */
typedef enum _MS_NET_SRC_TYPE
{
    MS_NET_SRC_TYPE_INVALID, /*!< @brief invalid value (don't use it)*/
    MS_NET_SRC_TYPE_AV, /*!< @brief Audio/Video stream will be received from
			  this net_src */
    MS_NET_SRC_TYPE_DATA,/*!< @brief Data only stream will be received from
			   this net_src */
    MS_NET_SRC_TYPE_LAST /*!< @brief Last value (don't use it)*/
} MS_NET_SRC_TYPE;

/**
 * @brief  network source identifier, consists of:
 * ip_address: A character string containing an IPv4 network address in the
 * dotted-quad format, "ddd.ddd.ddd.ddd" and
 * port: The port number to listen on.
 */
typedef struct _MS_NET_SRC
{
    char                ip_address [IP4_ADDR_LEN+1]; /*!< @brief xxx */
    unsigned short 	port_num; /*!< @brief xxx */
    MS_NET_SRC_TYPE     type; /*!< @brief xxx */
} MS_NET_SRC;


/**
 * @brief mapping of PTS to NPT (playback position in milliseconds) for VOD
 * playback. Mediastreamer's client can build a mapping table of NPT to PTS
 * throughout the VOD playback. Later by querying the decoders for the last
 * presented PTS it can calcullate the exact offset in milli-seconds (NPT)
 * that the client has reached. This will help when changing speed or setting
 * position to the last viewed position.
 *  This event will be triggered every time there is an update in a NPT - PTS
 * pair.
 * Currently this information is only available from BitBand VOD servers.
 */
typedef struct _MS_PTS_NPT
{
    XULONG pts;		/*!< @brief PTS of current frame */
    XULONG npt;		/*!< @brief NPT (time in milli seconds) */
} MS_PTS_NPT;


/**
 * @brief position progress information:
 * On Record/download: the playback time available on disk
 * On Playback: current user position in stream
 */
typedef struct _MS_POSITION_PROGRESS
{
    MS_POSITION    position;
    XULONG         time_stamp;       /*!< @brief time stamp of progress */
}MS_POSITION_PROGRESS;

/**
 * @brief byte progress information:
 * On Record/download: amount of bytes saved in disk
 * On Playback: amount of bytes played
 */
typedef struct _MS_BYTE_PROGRESS
{
    XI64     bytes_from_start; /*!< @brief progress - from file start */
    XULONG   time_stamp;       /*!< @brief time stamp of progress */
} MS_BYTE_PROGRESS;


/**
 * @brief Signal unlocked information.
 to be used in as part of yhe unlocked  event
 in HTTP live connection (e.g. OTT ABR).

 */
typedef struct _MS_SIGNAL_UNLOCKED_INFO
{
   MS_STATUS     reason; /*!< @brief reason  - the specific status caused to the unlocked signal */
} MS_SIGNAL_UNLOCKED_INFO;

/**
 * @brief information about failure in pointer file acquisition.
 to be used in as part of the pointre file aqitions failure event
 in a OTT ABR streaming.

 */
typedef struct _MS_ABR_POINTER_FILE_ACQUISITION_INFO
{
   MS_STATUS     reason; /*!< @brief reason  - the specific status caused to the failure in pointer file Acquisition */
} MS_ABR_POINTER_FILE_ACQUISITION_INFO;

/**
 * @brief information about a fatal IP ERROR that lead to the service to be unavailable.
 to be used in as part of the IP service not available event
 in a HTTP streaming  streaming (e.g ABR, PDL etc.).
 */
typedef struct _MS_IP_STREAMING_SERVICE_FAILURE_INFO
{
   MS_STATUS     reason; /*!< @brief reason  - the specific status caused to the IP server not avaiable event */
} MS_IP_STREAMING_SERVICE_FAILURE_INFO;

typedef struct _MS_ABR_SEGMENT_RANGE{
    XBOOL valid;          ///< Will be false if structure is not intended segment range for a stream
    unsigned long start; ///< Start index of the segment range.
    unsigned long end;   ///< End index of the segment range.
}MS_ABR_SEGMENT_RANGE;

typedef struct _MS_ABR_DIAGNOSTIC_INFO
{
    XULONG  buffer_level_in_bytes;
    XULONG  buffer_duration_in_milli;
    XULONG  observed_bitrate;
    XULONG  downloaded_chunk_no;
    XULONG  decoded_chunk_no;
    XULONG  downloaded_chunk_size;
    XULONG  decoded_chunk_size;
    XULONG  downloaded_chunk_bitrate;
    XULONG  decoded_chunk_bitrate;
    XULONG  sub_chunnel_list_kbps[MAX_ABR_SUB_CHANNELS];
    XULONG  actual_sub_channels_num; /* actual size of the array above */
    MS_ABR_ASSET_TYPE abr_asset_type;
    MS_ABR_SEGMENT_RANGE segment_ranges[MAX_ABR_STREAM_TYPE];
    XULONG download_elapsed_time[MAX_ABR_STREAM_TYPE];
    XULONG playlist_elapsed_time;
    XULONG playlist_publish_time;
} MS_ABR_DIAGNOSTIC_INFO;

typedef struct  _MS_ABR_ASSET_INFO
{
	MS_ABR_ASSET_TYPE asset_type;	/* describes the asset type, one of: MS_ABR_ASSET_TYPE */
	unsigned int asset_duration_ms;	/* duration of the asset in milliseconds */
	unsigned int is_tm_available; /* Whether trickmodes are available for this asset or not; 1 if available, 0 otherwise. */
} MS_ABR_ASSET_INFO;

typedef struct  _MS_VIDEO_PROFILE_INFO
{
        uint64_t bitrate;       /* describes the bitrate of video in Bps */
        uint32_t horizontal_res;/* describes the horizontal resolution of video */
        uint32_t vertical_res;  /* describes the vertical resolution of video */
        XBOOL    is_interlaced; /* describes the scan type of video - progressive or interlaced */
} MS_VIDEO_PROFILE_INFO;

typedef struct _TRANSCODE_TIMING_HANDLER_INFO
{
    XBOOL is_valid; /* is the current item valid */
    XCONNECTION  xconn; /*connection handle */
    MS_TIMING_NOTIFY_FUNC listener_func;
}TRANSCODE_TIMING_HANDLER_INFO ;

typedef struct  _MS_TRANSCODE_TIMING_INFO
{
    XI64 rx_PTS;    /*decoded PTS, set in filter by metadata monitor read*/
    XI64 tx_PTS;    /*encoded PTS, set in filter by metadata monitor read*/
    XI64 tx_offset; /*offset in msec from last sekk, set in item*/
    MS_TIMING_NOTIFY_FUNC callback;
    MS_STATUS ms_status;
} MS_TRANSCODE_TIMING_INFO;


typedef struct  _MS_ABR_ERROR_STATUS_INFO
{
    MS_STATUS ms_status;
    void*    error_code;
} MS_ABR_ERROR_STATUS_INFO;

typedef struct _MS_DASH_SEGMENT_TIMELINE
{
    int32_t     ms_status;
    XI64       segment_pts;          /*segment PTS found in PES*/
    XI64       segment_starttime;    /*segment start time found in MPD*/
}MS_DASH_SEGMENT_TIMELINE;

typedef enum _MS_BUFFER_PUMP_STATE
{
    MS_BUFFER_PUMP_ST_INVALID,
    MS_BUFFER_PUMP_ST_HALTED,
    MS_BUFFER_PUMP_ST_ON_WAIT_FOR_DATA,
    MS_BUFFER_PUMP_ST_ON_WAIT_DATA_WAS_READ,
    MS_BUFFER_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE,
    MS_BUFFER_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA,
    MS_BUFFER_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ,
    MS_BUFFER_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA,
    MS_BUFFER_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ,
    MS_BUFFER_PUMP_ST_HALTING,
    MS_BUFFER_PUMP_ST_ERROR,
    MS_BUFFER_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA,
    MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ,
    MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_HALTING,
    MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_HALTED,
    MS_BUFFER_PUMP_ST_LAST
}MS_BUFFER_PUMP_STATE;

typedef enum _MS_BUFFER_BUFFERING_STATE
{
    MS_BUFFER_BUFFERING_ST_INVALID,
    MS_BUFFER_BUFFERING_ST_HALTED,
    MS_BUFFER_BUFFERING_ST_WAITING_READ_DONE,
    MS_BUFFER_BUFFERING_ST_BUFFER_FILLED,
    MS_BUFFER_BUFFERING_ST_MORE_THAN_ONE_PERIOD_HALTED,
    MS_BUFFER_BUFFERING_ST_HALTING,
    MS_BUFFER_BUFFERING_ST_EDGE_OF_FILE_SEEN,
    MS_BUFFER_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ,
    MS_BUFFER_BUFFERING_ST_ERROR,
    MS_BUFFER_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN,
    MS_BUFFER_BUFFERING_ST_LAST
}MS_BUFFER_BUFFERING_STATE;

typedef struct _MS_DIAGNOSTICS_INFO
{
    int32_t     ms_status;
    uint32_t    video_buffer_size;
    uint32_t    video_buffer_used;
    uint32_t    audio_buffer_size;
    uint32_t    audio_buffer_used;
    uint32_t    subtitle_buffer_size;
    uint32_t    subtitle_buffer_used;
    uint32_t    decoder_buffer_size_video;
    uint32_t    decoder_buffer_size_audio;
    uint32_t    decoder_buffer_size_subtitles;
    uint32_t    decoder_buffer_usage_video;
    uint32_t    decoder_buffer_usage_audio;
    uint32_t    decoder_buffer_usage_subtitles;
    uint32_t    last_position_written_to_video_decoder;
    uint32_t    last_position_displayed_by_video_decoder;
    uint32_t    last_position_written_to_audio_decoder;
    MS_BUFFER_PUMP_STATE video_buffer_pump_state;
    MS_BUFFER_PUMP_STATE audio_buffer_pump_state;
    MS_BUFFER_PUMP_STATE subtitle_buffer_pump_state;
    MS_BUFFER_BUFFERING_STATE video_buffer_buffering_state;
    MS_BUFFER_BUFFERING_STATE audio_buffer_buffering_state;
    MS_BUFFER_BUFFERING_STATE subtitle_buffer_buffering_state;
}MS_DIAGNOSTICS_INFO;

typedef struct _MS_DASH_SET_NEW_PERIOD_STREAM_PIDS
{
    uint16_t     video_pid;
    uint16_t     audio_pid;
    uint16_t     subtitle_pid;
}MS_DASH_SET_NEW_PERIOD_STREAM_PIDS;

/**
 * @brief A union of all the MS item events
 */
typedef union _MS_ITEM_EVENT_UNION
{
    MS_NET_SRC                 				net_src;	        /*!< @brief xxx */
    MS_POSITION_PROGRESS       				position_progress;	/*!< @brief xxx */
    MS_BYTE_PROGRESS           				byte_progress;	        /*!< @brief xxx */
    MS_PTS_NPT                 				pts_to_npt;	        /*!< @brief xxx */
    MS_IP_STREAMING_SERVICE_FAILURE_INFO    ip_service_na_info;     /*!< @brief xxx */
    MS_ABR_POINTER_FILE_ACQUISITION_INFO    pointer_file_failure_info; /*!< @brief xxx */
    MS_SIGNAL_UNLOCKED_INFO                 signal_unlocked_info;   /*!< @brief xxx */
    MS_ABR_DIAGNOSTIC_INFO                  abr_diagnostic_info;    /*!< @brief xxx */
    MS_ABR_ASSET_INFO                       abr_asset_info; /*!< @brief xxx */
    MS_TRANSCODE_TIMING_INFO                transcode_timing_info;
    MS_ABR_ERROR_STATUS_INFO                abr_error_status_info;
    MS_VIDEO_PROFILE_INFO                   video_profile_info;
} MS_ITEM_EVENT_UNION;


/**
 * @brief    Describes a general event that occured an item.
 * Events are raised by MSNFY_ItemEvent.
 *
 * (MS_ITEM_EVENT_POSITION_PROGRESS, MS_ITEM_EVENT_BYTES_PROGRESS and
 * MS_ITEM_EVENT_MONITOR_STOPPED are raised by MSNFY_MonitorEvent.

 * See MS_ITEM_EVENT_TYPE to see the various
 *  events that can be raised.
 */
typedef struct _MS_ITEM_EVENT
{
    MS_ITEM_EVENT_TYPE type; /*!< @brief xxx */
    MS_ITEM_EVENT_UNION data; /*!< @brief xxx */
} MS_ITEM_EVENT;


/**
 * @brief    Available monitor requests. The notifications are received as
 * MS_ITEM_EVENT, raised by MSNFY_MonitorEvent.
 */
typedef enum _MS_MONITOR_TYPE
{
    MS_MONITOR_TYPE_INVALID =	0, /*!< @brief invalid value (don't use it)*/
    MS_MONITOR_TYPE_NFY_PROGRESS_IN_POSITION, /*!< @brief request progress
						notification every certain msec
						of stream progress */
    MS_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES, /*!< @brief request progress
					     notification every certain amount
					     of bytes */
    MS_MONITOR_TYPE_LAST /*!< @brief Last value (don't use it)*/
} MS_MONITOR_TYPE;

/**
 * @brief xxx
 */
typedef union _MS_MONITOR_UNION
{
    XULONG    notify_msec_position_change; /*!< @brief request to be notifed
					     every X msec position change */
    XULONG    notify_bytes_progressed;  /*!< @brief request to be notifed
					  every X bytes written/played */
} MS_MONITOR_UNION;

/**
 * @brief xxx
 */
typedef struct _MS_MONITOR_REQUEST
{
    MS_MONITOR_TYPE type;                  /*!< @brief xxx */

    XBOOL is_min_time_defined;	           /*!< @brief is the min_time_between_notifications
					     parameter defined by the client, if not defined
					     (i.e. XFALSE) - ignore the min time. */
    XULONG min_time_between_notifications; /*!< @brief min time in msec that
					     shall pass between notifications,
					     to avoid overloading system */
    XBOOL is_max_time_defined;	           /*!< @brief is the max_time_between_notifications
					     parameter defined by the client, if not defined
					     (i.e. XFALSE) - ignore the max time. */
    XULONG max_time_between_notifications; /*!< @brief max time in msec that
					     shall pass between notifications,
					     so that notifications are sent
					     even when there is no progress */
    MS_MONITOR_UNION data;                 /*!< @brief xxx */
} MS_MONITOR_REQUEST;


/* File transfer related info types */

/**
 * @brief types of file transfer info that can be requested for item
 */
typedef enum _MS_FILE_TRANSFER_INFO_TYPE
{
    MS_FILE_TRANSFER_INFO_TYPE_INVALID=0,      /*!< @brief invalid value (don't use it)*/
    MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL, /*!< @brief get the redirected URL */
    MS_FILE_TRANSFER_INFO_TYPE_LAST            /*!< @brief Last value (don't use it)*/
} MS_FILE_TRANSFER_INFO_TYPE;

/**
 * @brief HTTP URL file transfer info
 */
typedef struct _MS_HTTP_URL
{
    char         *url;    /*!< @brief the url */
} MS_HTTP_URL;

/**
 * @brief A union of all the file transfer info
 */
typedef union _MS_FILE_TRANSFER_INFO_UNION
{
    MS_HTTP_URL  http_url;
} MS_FILE_TRANSFER_INFO_UNION;

/**
 * @brief the returned info for file transfer item
 *
 */
typedef struct _MS_FILE_TRANSFER_INFO
{
    MS_FILE_TRANSFER_INFO_TYPE  type; /*!< @brief type of info replied */
    MS_FILE_TRANSFER_INFO_UNION data; /*!< @brief the replied data */
} MS_FILE_TRANSFER_INFO;

/**
 * @brief the types of parameters that can be added to component
 *
 */
typedef enum _MS_COMPONENT_PARAM_TYPE
{
    MS_COMPONENT_PARAM_TYPE_NONE         = 0x0, /* default - no params */
    MS_COMPONENT_PARAM_TYPE_ENC_TYPE     = 0x1, /* component encoding type should be set */
    MS_COMPONENT_PARAM_TYPE_PID          = 0x2, /* component pid should be set */
    MS_COMPONENT_PARAM_TYPE_LAST         = 0x4
} MS_COMPONENT_PARAM_TYPE;

/**
 * @brief set of optional parameters for component (audio / video)
 *        being used at ConfigComponent API
 *
 */
typedef struct _MS_COMPONENT_PARAMS_BAG
{
    MS_COMPONENT_PARAM_TYPE       available_params_bitmask;
    MS_COMPONENT_ENCODING_TYPE    enc_type;
    XULONG                        pid;
} MS_COMPONENT_PARAMS_BAG;


/* used to describe the type of data
   in a MS_PRIVATE_DATA instance */
typedef enum _MS_PRIVATE_DATA_TYPE
{
    MS_PRIVATE_DATA_TYPE_INVALID      = 0x0,
    MS_PRIVATE_DATA_TYPE_PMT          = 0x1,
    MS_PRIVATE_DATA_TYPE_ECM          = 0x2,
    MS_PRIVATE_DATA_TYPE_LAST         = 0x4
} MS_PRIVATE_DATA_TYPE;

/* data structure to hold PMT
   to be raise to the client */
typedef struct _MS_PMT_INFO
{
    XI64                  packet_number;
    unsigned int          actual_pmt_size;
    char                  pmt[MAX_PMT_SIZE];
} MS_PMT_INFO;

typedef struct _MS_ADD_PMT_TO_STREAM_INFO
{
    unsigned int          actual_pmt_size;
    char                  pmt[MAX_PMT_SIZE];
    unsigned int          pid;
} MS_ADD_PMT_TO_STREAM_INFO;

/* data structure to hold block of ecms
   to be raise to the client */
typedef struct _MS_ECM_INFO
{
    XI64                packet_number;
    int              	num_packets;
    unsigned int        actual_ecm_size; /*actual size of the block below */
    char                ecm_block[MAX_ECM_SIZE];

} MS_ECM_INFO;

/* data structure to be used by
   the MSNFY_PrivateDataEx prototype */
typedef struct _MS_PRIVATE_DATA
{
    MS_PRIVATE_DATA_TYPE  data_type;
    union
    {
        MS_ECM_INFO  ecm_info;
        MS_PMT_INFO  pmt_info;
    }payload;
}MS_PRIVATE_DATA;

typedef enum _MS_PCM_FLAGS
{
    MS_PCM_FLAGS_NONE     = 0x00,
    MS_PCM_FLAGS_BE       = 0x01, /* Big Endian */
    MS_PCM_FLAGS_LE       = 0X02, /* Little Endian */
    MS_PCM_FLAGS_NE       = 0X04, /* Natural Endian */
    MS_PCM_FLAGS_SIGNED   = 0x08, /* Signed */
    MS_PCM_FLAGS_UNSIGNED = 0x10, /* Unsigned */
    MS_PCM_FLAGS_FLOAT    = 0x20  /* Float */
} MS_PCM_FLAGS;

/**
 * @brief description of a the stream's trick modes capabilities
 */
typedef enum _MS_STREAM_TM_CAPS
{
    MS_STREAM_TM_CAPS_CONTAINER_NONE             = 0U,
    MS_STREAM_TM_CAPS_CONTAINER_SEEK             = 1U,
    MS_STREAM_TM_CAPS_HTTP_RANGE                 = (1U << 1U),
    MS_STREAM_TM_CAPS_HTTP_TIME_RANGE		 = (1U << 2U),
    MS_STREAM_TM_CAPS_HTTP_STALL		 = (1U << 3U),
    MS_STREAM_TM_CAPS_FREEZE_FRAME_ON_UNDERFLOW  = (1U << 4U),
    MS_STREAM_TM_CAPS_TM_PAUSE			 = (1U << 18U),
    MS_STREAM_TM_CAPS_TM_FORWARD_SLOW		 = (1U << 19U),
    MS_STREAM_TM_CAPS_TM_FORWARD_FAST_2X_SMOOTH  = (1U << 20U),
    MS_STREAM_TM_CAPS_TM_FORWARD_FAST_2X	 = (1U << 21U),
    MS_STREAM_TM_CAPS_TM_FORWARD_FAST_UNLIMITED	 = (1U << 25U),
    MS_STREAM_TM_CAPS_TM_SEEK_BEFORE_START       = (1U << 26U),
    MS_STREAM_TM_CAPS_TM_I_FRAME                 = (1U << 30U),
    MS_STREAM_TM_CAPS_TM_REWIND_FAST_UNLIMITED   = (1U << 31U)
}MS_STREAM_TM_CAPS;

/**
 * @brief description of a single component within a container file
 */
typedef struct _MS_USER_CONTENT_COMPONENT_DESCRIPTION
{
    unsigned short                m_stream_id;                               /* stream id */
    MS_COMPONENT_TYPE             m_type;                                    /* video, audio or subtitles */
    MS_COMPONENT_ENCODING_TYPE    m_encoding;                                /* encoding format */
    unsigned char                 m_language[MS_ISO_639_2B_LANG_SIZE];   /* language where applicable */
    XULONG                        m_frame_rate;

    /* video params*/
    unsigned short      m_width;
    unsigned short      m_height;

    /* audio params */
    int                 m_pcm_flags;
    int                 m_sample_rate;
    int                 m_sample_size;
    int                 m_channels_num;
    uint32_t            extraDataSize;/*!< @brief extradata size.*/
    void                *pExtraData;/*!< @brief pointer to extradata.Additional information about codec.As of now only for MP4 playback it will be present. */

} MS_USER_CONTENT_COMPONENT_DESCRIPTION;

/**
 * @brief description of all of the components within a container file
 */
typedef struct _MS_USER_CONTENT_COMPONENTS
{
    int                                   num_components; /* number of components */
    MS_USER_CONTENT_COMPONENT_DESCRIPTION components[MAX_USER_CONTENT_COMPONENTS_IN_FILE];
} MS_USER_CONTENT_COMPONENTS;

/**
 * @brief description of Trigger Refresh Stream parameters
 */
typedef struct MS_REQ_TRIGGER_REFRESH_STREAM
{
    XCONNECTION         xcon;
    MS_COMPONENT_TYPE   comp_type;
    uint32_t            pid;
} MS_REQ_TRIGGER_REFRESH_STREAM;

/**
 * @brief represent IP address in IPv4 or IPv6 format
 */
typedef struct _IP_ADDRESS_INFO
{
    char ip[IP6_ADDR_LEN];
    XBOOL is_ipv6;
}IP_ADDRESS_INFO;
/**
 * @brief Possible actions on a multicast-addresses list (relevant to UPD-multicast [IPTV] connection)
 */
typedef enum _MS_MULTICAST_ACTION
{
    MS_MULTICAST_ACTION_INVALID,
    MS_MULTICAST_ACTION_ADD,
    MS_MULTICAST_ACTION_REMOVE,
    MS_MULTICAST_ACTION_REMOVE_ALL,
    MS_MULTICAST_ACTION_LAST
} MS_MULTICAST_ACTION;

/**
 * @brief Represents one multicast-address
 */
typedef struct _MS_MULTICAST_ADDR
{
    char                ip_address [IP4_ADDR_LEN+1];
} MS_MULTICAST_ADDR;

typedef struct _MS_MULTICAST_REQUEST
{
    MS_MULTICAST_ACTION action;
    MS_MULTICAST_ADDR   addr_array[MAX_MULTICAST_ADDRESSES];
    unsigned int        addr_array_size;
    unsigned short      port;
} MS_MULTICAST_REQUEST;

/**
 * @brief Holds information about the PAT and PMT that should be send to the horizontal client. For eg,transcoding to companion device.
 */
typedef struct _MS_PAT_AND_PMT
{
  char                          *pmt; /* Bytes array containing a raw (i.e. no TS packet header) PMT. */
  unsigned int          pmt_size; /* number of bytes in the .pmt. bytes array */
  char                          *pat; /* Bytes array containing a raw (i.e. no TS packet header) PAT. */
  unsigned int          pat_size; /* number of bytes in the .pat. bytes array */
} MS_PAT_AND_PMT;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initializes Media Streamer. Calling any other MS function
  without the successful return of this function is prohibited.

  @return
  MS_STATUS_OK 		-- The operation succeeded.
  MS_STATUS_ERROR 	-- A general error occurred.

  Temporal Properties: Synchronous, Long
*/
PUBFUNC MS_STATUS MS_Init(void);

/*===========================================================================*/
/** @brief Terminates Media Streamer.

  @return
  MS_STATUS_OK 		-- The operation succeeded.
  MS_STATUS_ERROR 	-- A general error occurred.

  Temporal Properties: Synchronous, Long
*/
PUBFUNC MS_STATUS MS_Term(void);

/* item functions */

/*===========================================================================*/
/** @brief  Opens a streaming item.


  An item has a 1 to 1 relationship with an xconnection.

  When openning the resouce needed for running the item are allocated.

  When the item reaches the opened state, MS sends an MSNFY_State
  notification to the client.

  The itemExtInfo parameter specifies additional information relevant to the
  item, such as the source or the destination. For example, for a playback
  item it will specify the source file name.


  @param[in]  xcon :The xconnection that defines this item
  @param[in]  xconType :The type of streaming required;
  @param[in]  itemExtInfo : Speicfies additional information for the item.
  This is an ASCII string contains pairs of keyword="value",
  as described below. Unknown keywords will be ignored, to support Media
  Streamer version rollbacks. The value is enclosed in double quotation marks
  and pairs are separated by spaces.

  - packet_size - the size of a transport packet (e.g. 130 or 188)
  - src_file - The filename for playbacks. The format of the file name
               should conform to the file format in the environment and/or the
               filesystem.
  - dest_file - The filename for records. See src_file for format.
  - append_to_file - ("true", "false") True if this recording item should be
               appended to the file specified in "dest_file". If the value is
               set to "false", and the file exists, it will be overwritten.
  - data_file - ("true", "false") True if this is data file (e.g. metadata
               file). If data file, no packets alignment are considered, and each
               byte is written (instead of chopping due to DMA, sections or pkt).
  - av_net_src - ip_addrees:port of an SPTS network source.
  - data_net_src - ip_address:port of a data network source (SI or EMM stream
               for example)
  - download_src_url - The URL for progressive download.
                       The format of the URL should conform with the
		       content server requirements.
  - download_source_offset - offset (in bytes) into file in download_src_url.
                             download will start from the given offset (from
			     file start). Offset is 0 if not otherwise stated.
			     Value shall be passed in HEX.
  - download_source_length - length (in bytes) to download from file in download_src_url.
			     length is till EOF, unless otherwise stated.
			     Value shall be passed in HEX.

  - src_url - The URL for stream from horizontal server.
               The format of the URL should conform with the
	       content server requirements.
  - src_offset - offset (in bytes) into file in src_url.
                 streaming will start from the given offset (from
		 file start). Offset is 0 if not otherwise stated.
		 Value shall be passed in HEX.
  - udp_bind_address - IP address on the client STB, which the UDP socket should be bound to.
                       If udp_bin_address is ommited, the socket is bound to INADDR_ANY.
		       (relevant for MS_XCON_TYPE_IP_CLIENT_VOD).
  - multicast_local_address - this address will use for the join/remove multicast group calls.
                              If multicast_local_address is ommited, the call will use INADDR_ANY.
                              (relevant for MS_XCON_TYPE_UDP_TO_DEMUX)
  - udp_bind_port - port on the client STB, which the UDP socket should be bound to.
		       (relevant for MS_XCON_TYPE_IP_CLIENT_VOD).
  - average_bitrate_in_bps - The TS's average bitrate, in bits-per-second.
		       (relevant for MS_XCON_TYPE_IP_CLIENT_VOD).
  - clock_sync_jitter - the jitter to be used for udp - recvByTime
                        (relevant for MS_XCON_TYPE_UDP_TO_DEMUX)

  - content_url - the further source_url of the net request, in transcoding e.g.
  - client_address - the further destination_ip of the net request

  TBD: the following three params are going to becone obsolete.
  Instead, SetSpeed/Position should be used.
  - speed
  - start_pos
  - from_where ("begin", "end", "current")

  - open_new_file - ("true", "false") True if this recording item should not be
               appended to the file specified in "dest_file". If the value is
               set to "false", and the file exists, it will be overwritten.
     NOTE:this variable is introduce to handle BDL recording file open mode should not be append and truncate.

  Examples:
  - start local playback of "/streams/1.str"
     ItemExtInfo: src_file="/streams/1.str"

  - start and appended recording to /streams/1.str.
    ItemExtInfo: append_to_file="true" dest_file="/streams/1.str"

  - Start a client live streaming with
      SI data coming on multicast 239.0.1.1:4444
      EMMs coming on multicast 239.0.1.2:4444
      SPTS coming on multicast 239.0.1.3:4444
      ItemExtInfo: data_net_src="239.0.1.1:4444"
                   data_net_src="239.0.1.2:4444"
                   av_net_src="239.0.1.3:4444"

  - Start progressive download of a chunk of the stream file
     ItemExtInfo: download_src_url="<address of file on server>"
                  download_source_offset = "ABC"
		  download_source_length = "12220123ABFF"

  - user_content_abr - This is to identify wheather user content format type is ABR or not(ABR=> XTRUE, nonABR => XFALSE)

  Note: CDI devices and the MDM component are guaranteed not to be
        accessed at this stage.

  Temporal Properties: Asynchronous, Immediate
*/
PUBFUNC void MS_OpenItem(XCONNECTION	     xcon,
			 MS_XCON_TYPE        xconType,
			 const char	    *itemExtInfo);

/*===========================================================================*/
/**  @brief  Prepares the item in the opened state to run.
  This functions prepares an item for running. The preparation stage involves
  configuring hardware, pre-caching data, preparing CA-related data, etc.
  The objective of the prepare stage is to get as much done so that MS_RunItem
  executes as fast as possible. When the item reaches the prepared state, an
  MSNFY_State  notification is sent to the client.

  @pre The item is in the opened state.

  @param[in]  xcon :The xconnection that defines this item
  @param[in]  itemExtInfo : Specifies extra parameters. The format is the same
  as in MS_OpenItem.

  Only one parameter is currently supported:
  - packet_size - the size of a transport packet (e.g. 130 or 188)

  Temporal Properties: Asynchronous, Immediate
*/
PUBFUNC void MS_PrepareItem (XCONNECTION xcon, const char *itemExtInfo);

/*===========================================================================*/
/**  @brief  Requests that the specified item enter running state.

  This function starts the actual streaming of the item.

  The item must be in a prepared state. When the new item reaches
  a running state, MSNFY_State notification will be sent.
  Although this function is expected to happen very quickly, it is not a
  synchronous call, and the caller should wait for the running notification.

  @pre The item is in the prepared state.

  @param[in]  xcon :The xconnection that defines this item




  Temporal Properties: Asynchronous, Immediate
*/
PUBFUNC void MS_RunItem (XCONNECTION xcon);

/*===========================================================================*/
/**  @brief  Stops an item.

  Requests that the item will be stopped.
  This function will stop the streaming.

  The function can only be called if the item is in running state.

  Note: This function is asynchronous, and a notification
  MSNFY_State will be sent once the item is stopped.

  @pre The item is in the running state.

  @param[in]  xcon :The xconnection that defines this Item.

  Temporal Properties: Asynchronous, Immediate
*/
PUBFUNC void MS_StopItem(XCONNECTION	xcon);

/*===========================================================================*/
/**  @brief  Frees an item.

  Requests that the item will be Freed.
  This function will free all resources related to this xcon.

  The function can only be called if the item is in Stopped state.

  Note: This function is asynchronous, and a notification
  MSNFY_State will be sent once the item is Freed.

  @note currently this is only used in BDL in evolution.

  @pre The item is in the stopped state.

  @param[in]  xcon :The xconnection that defines this Item.

  @param[in]  item_ext_info : holds the free level as string. Currently nothing else.

  Temporal Properties: Asynchronous, Immediate
*/
PUBFUNC void MS_FreeItem(XCONNECTION	xcon, const char *item_ext_info);

/*===========================================================================*/
/**  @brief  Closes an item.

  Requests that the item will be closed, including releasing the hardware
  resources involved with the item.
  This function can be called only if the item is opened, prepared or stopped.

  Note: This function is asynchronous, and a notification
  MSNFY_State will be sent once the item is closed.

  The item's related monitors are also destroyed, if any.
  However, notifications might still be sent to client till
  MSNFY_State indicates that the item is closed or till
  MS_ITEM_EVENT_MONITOR_STOPPED is received.

  @pre The item is in the openned, prepared or stopped state.

  @param[in]  xcon :The xconnection that defines this Item

  Temporal Properties: Asynchronous, Immediate
*/
PUBFUNC void MS_CloseItem(XCONNECTION	xcon);

/*===========================================================================*/
/**  @brief  [DEPRECATED] Adds(removes) component for the item.
     This call can cause the ES filter for the added(removed) component
     to be start(stopped)

  @pre The XCON type of the item is one of:
  E_MS_XCON_TYPE_LOCAL_PLAYBACK

  @param[in] xcon: The xconnection that defines this item
  @param[in] operation: wheather to addr, emove or remove all components
  @param[in] component: If operation is add or remove - the component to
  add/remove, may be one of:
  MS_COMPONENT_VIDEO	The video stream component
  MS_COMPONENT_AUDIO	The audio stream component
  @param[in] encType: The encoding type of the component. Currently only
  required for video component to distinguish between mpeg2 and mpeg4.

  @return
  MS_STATUS_OK            - Operation succeeded.
  MS_STATUS_ERROR         - A general error occurred.
  MS_STATUS_INVALID_ITEM  - An invalid item has been specified

  Temporal Properties: Asynchronous, Long
*/
PUBFUNC MS_STATUS MS_ItemConfigComponent (
    XCONNECTION        	              xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE  	              component,
    MS_COMPONENT_ENCODING_TYPE        encType);

/*===========================================================================*/
/**  @brief  Adds(removes) component for the item.
     This call can cause the ES filter for the added(removed) component
     to be start(stopped)

  @pre The XCON type of the item is one of:
  E_MS_XCON_TYPE_LOCAL_PLAYBACK

  @param[in] xcon: The xconnection that defines this item
  @param[in] operation: wheather to addr, emove or remove all components
  @param[in] component: If operation is add or remove - the component to
  add/remove, may be one of:
  MS_COMPONENT_VIDEO	The video stream component
  MS_COMPONENT_AUDIO	The audio stream component
  @param[in] p_component_params_bag : input parameters bag, holds optional
  extra information for the component being added, as: pid, enc_type, etc.

  @return
  MS_STATUS_OK            - Operation succeeded.
  MS_STATUS_ERROR         - A general error occurred.
  MS_STATUS_INVALID_ITEM  - An invalid item has been specified

  Temporal Properties: Asynchronous, Long
*/
PUBFUNC MS_STATUS MS_ItemConfigComponentEx (
    XCONNECTION        	              xcon,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE  	              component,
    MS_COMPONENT_PARAMS_BAG          *p_component_params_bag);

/*===========================================================================*/
/**  @brief  Controls (enable or disable) components that belong to the item.
  This is a general function to configure components within an item.

  @pre The item is in the prepared, running or stopped state.
  @pre The XCON type of the item is one of:
  E_MS_XCON_TYPE_LOCAL_PLAYBACK
  E_MS_XCON_TYPE_SERVER_PLAYBACK


  @param[in] xcon: The xconnection that defines this item
  @param[in] isEnabled: true - enable component, false - disable the component
  @param[in] component: The component to configure, may be one of:
  MS_COMPONENT_VIDEO	The video stream component
  MS_COMPONENT_AUDIO	The audio stream component





  @return
  MS_STATUS_OK            - Operation succeeded.
  MS_STATUS_ERROR         - A general error occurred.
  MS_STATUS_INVALID_ITEM  - An invalid item has been specified

  Temporal Properties: Asynchronous, Long
*/
PUBFUNC MS_STATUS MS_ItemControlComponent (XCONNECTION         xcon,
					   XBOOL               isEnabled,
					   MS_COMPONENT_TYPE   component);

/*===========================================================================*/
/**  @brief  Stores private data for the specified xconnection.

  The function is only relevant for recording xconnection. Once called,
  it saves the data at the present time for the current running item.
  A repeated call to this function on the same xconnecion will update
  the data from that moment onwards. Usually this function is used to store
  PMT-related data needed during playback.
  Note:	This function stores the data separately from the recording.

  @pre Item is of the type: E_MS_XCON_TYPE_LOCAL_RECORD
  @pre Item is prepared or running


  @param[in]  xcon :The xconnection for the recording..


  @param[out]  size :Size, in bytes, of the data to be saved
  @param[in]  data :The data that needs to be saved for the recording
  @return
  MS_STATUS_OK 		-- The operation succeeded.
  MS_STATUS_ERROR 	-- A general error occurred.

  Temporal Properties: Synchronous, Long
*/
PUBFUNC MS_STATUS MS_StoreRecordingPrivateData (
    XCONNECTION		 xcon,
    XULONG 		 size,
    const void 	         *data);

/*===========================================================================*/
/**  @brief  Queries the current packet size of the specified item.
  The packet size is returned via the function MSNFY_XConInfo.

  @pre MS_GetXConInfo can be called only if there is no pending MS_XConInfo
  request (i.e., a MS_XConInfo request was made but MSNFY_XConInfo has not yet
  been called for that request).
  - The item is in a state of:
  - Prepared
  - Preparing
  - Configured
  - Start running
  - Running
  - The xcon type of the item is one of:
  E_MS_XCON_TYPE_LOCAL_PLAYBACK
  E_MS_XCON_TYPE_LOCAL_LIVE
  E_MS_XCON_TYPE_SERVER_PLAYBACK


  @param[in]  xcon :The xconnection that defines this item

  Temporal Properties: Asynchronous, Immediate
*/
PUBFUNC void MS_GetXConInfo(XCONNECTION     xcon);
/*===========================================================================*/
/**  @brief  Interface to middleware to send any info to CD in streaming cases

  @param[in]  xcon :The xconnection that defines this item, currently this can be
  used in streaming xcons only
  @param[in] app_info : This is the string having the streaming info to be sent to CD.
                         The length of the app_info string must be less than MS_MAX_APP_INFO_LEN
                         and the string must be null terminated.
  @param[in] is_update : This boolean variable is used to notify whether to update the appinfo
                          if that particular appinfo already exists in the buffer.
  @return
  MS_STATUS_OK      -- The operation succeeded. The string is copied to the memory of MS.
                        It may not yet be written to the socket.
  MS_STATUS_ERROR   -- A general error occurred.
  MS_STATUS_MAX_REQUEST_LIMIT_EXCEEDED_ERROR -- MS already buffered the max number of request.
  MS_STATUS_NO_MEMORY -- The length of the string exceeded MS_MAX_APP_INFO_LEN.
*/
PUBFUNC MS_STATUS MS_SendAppInfo(XCONNECTION  xcon, const char *app_info, XBOOL is_update);
/*===========================================================================*/
/**  @brief  Interface to middleware to send X-HN Growing status to CD in streaming cases

  If X-HN-Growing is returned in the HTTP GET response, it shall be returned in each HTTP HEAD response.

  If X-HN-Growing indicates a non-growing content in a previous response, it must always indicate this content as non-growing.

  @param[in]  xcon :The xconnection that defines this item, currently this can be
  used in streaming xcons only
  @param[in] growing_status : An integer variable to specify whether the content in growing or not.
  @return
  MS_STATUS_OK      -- The operation succeeded. The boolean value is copied to the memory of MS.
                        It may not yet be written to the socket.
  MS_STATUS_ERROR   -- A general error occurred.
*/
PUBFUNC MS_STATUS MS_SetGrowingStatus(XCONNECTION  xcon, XBOOL growing_status);
/**  @brief  Sets the running speed of the specified item.
  Once the new speed starts operating, an MS_NotifySpeed notification is sent.

  @pre
  - MS_SetSpeed can be called only if there is no pending MS_SetSpeed
  request (i.e., an MS_SetSpeed request was made but MSNFY_Speed has not yet
  been called for that request).
  - The item is in a state of:
  - Prepared
  - Preparing
  - Start running
  - Running
  - The XCON type of the item is one of:
  E_MS_XCON_TYPE_LOCAL_PLAYBACK
  E_MS_XCON_TYPE_LOCAL_LIVE 	(Only speed of 1000 is allowed)
  E_MS_XCON_TYPE_SERVER_PLAYBACK


  @param[in]  xcon :The xconnection that defines this item.
  @param[in]  speed :The speed in numeric representation, where:
  - 1000 is normal playing speed
  - Multiples and factors of 1000 represent fast-forward or slow motion speeds.
  - Positive values represent forward and negative values represent backward directions.




  Temporal Properties: Asynchronous, Immediate
*/
PUBFUNC void MS_SetSpeed(XCONNECTION	xcon,
			 XLONG		speed);

/*===========================================================================*/
/**  @brief  Queries the current speed of the specified item.
  If the item is in running state, the speed is the actual running speed.
  If the item is in preparing or prepared states, the reported speed is the
  one at which the item will start, when it switches to running state.
  The speed is returned via the function MS_NotifySpeed

  @pre
  - MS_GetSpeed can be called only if there is no pending MS_GetSpeed
  request (i.e., a MS_GetSpeed request was made but MSNFY_Speed has not yet
  been called for that request).
  - The item is in a state of:
  - Prepared
  - Preparing
  - Start running
  - Running
  - The xcon type of the item is one of:
  E_MS_XCON_TYPE_LOCAL_PLAYBACK
  E_MS_XCON_TYPE_LOCAL_LIVE
  E_MS_XCON_TYPE_SERVER_PLAYBACK
  E_MS_XCON_TYPE_CLIENT_VOD


  @param[in]  xcon :The xconnection that defines this item

*/
PUBFUNC void MS_GetSpeed(XCONNECTION     xcon);

/*===========================================================================*/
/**  @brief  Changes the playing position of the specified item.
  Once the item position has been set, an MSNFY_Position notification will be sent.
  @pre
  - MS_SetPosition can be called only if there is no pending MS_SetPosition
  request (i.e., a MS_SetPosition request was made but MSNFY_Position has not
  yet been called for that request).When current playback is requested with
  boundary delimitters, the position requested will be applied from start of the
  boundary. For example if the boundary is from 20th minitue to 30th minute of an
  1 hour recording, SetPosition to 5th minitue will move the position to 20+5th minute
  - The item is in a state of:
  - Prepared
  - Preparing
  - Start running
  - Running
  - The xcon type of the item is one of:
  E_MS_XCON_TYPE_LOCAL_PLAYBACK
  E_MS_XCON_TYPE_SERVER_PLAYBACK


  @param[in]  xcon :  The xconnection that defines this item
  @param[in]  position :position in time expressed as offset from reference point.




*/
PUBFUNC void MS_SetPosition(XCONNECTION	    xcon,
			    MS_POSITION	    position);

/*===========================================================================*/
/**  @brief  Gets the current playing position of the specified item.

  @pre
  - MS_GetPosition can be called only if there is no pending MS_GetPosition
  request (i.e., a MS_GetPosition request was made, but MSNFY_Position  has
  not yet been called for that request).

  - The item is in a state of:
  - Prepared
  - Preparing
  - Start running
  - Running
  - The xcon type of the item is one of:
  E_MS_XCON_TYPE_LOCAL_PLAYBACK
  E_MS_XCON_TYPE_SERVER_PLAYBACK

  @param[in]  xcon :The xconnection that defines this item


*/
PUBFUNC void MS_GetPosition(XCONNECTION  xcon);
/*===========================================================================*/
/**  @brief  	Same as MS_GetPosition in functionality
				except for a new parameter that pass reference point to be considered while get the current play position
				@param[in]  xcon :The xconnection that defines this item, currently this can be either MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE
  				or MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD.
*/

PUBFUNC void MS_GetSignedPosition(XCONNECTION  xcon, MS_REF_POINT ref_point);
PUBFUNC void MS_GetDashSegTime(XCONNECTION  xcon,MS_DASH_SEGMENT_TIMELINE *seg_timeline);
PUBFUNC void MS_GetDiagnosticsInfo(XCONNECTION  xcon,MS_DIAGNOSTICS_INFO *ms_diag_info);


/*===========================================================================*/
/**  @brief  stream selection for next period when mpd has multi-period with different order adaptation set
  across periods.
  This selection will allow ABR to download next period data.
  @param[in]  xcon :The xconnection that defines this item, currently this is only for MS_XCON_TYPE_PLAY_USER_CONTENT
  @param[in]  pids_info: Pid information for to be selected for next period.
*/
PUBFUNC void MS_SetUCNewPeriodStreamPids(XCONNECTION  xcon,MS_DASH_SET_NEW_PERIOD_STREAM_PIDS *pids_info);

/*===========================================================================*/
/**  @brief  Gets the duration of a played asset

  @pre MS_ItemConfigComponent was called for all the chosen components of the asset (e.g video and audio).
  - MS_GetDuration can be called only if there is no pending MS_GetDuration request (i.e., a MS_GetDuration request was made,
  but MSNFY_Duration  has not yet been called for that request).

  - Currently this operation can only be done for connection of type MS_XCON_TYPE_PLAY_USER_CONTENT, MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE
  and MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD

  @param[in]  xcon :The xconnection that defines this item

  * @return MS_STATUS_OK on success.
  *         MS_STATUS_ERROR on error (e.g. if connection type is inappropriate)

*/
PUBFUNC MS_STATUS MS_GetDuration(XCONNECTION  xcon);

/*===========================================================================*/
/**  @brief  Set the birate of an MS sreaming activity (currently suported only for PDL and for transfer to net).
     A notification is sent via MSNFY_BitRate once the the bitrate was set.

     @pre

     - The item is in a state of:
     - Running
     - The XCON type of the item is one of:
     - Filer Transfer (PDL to disk) or transfer to net

     @param[in] xcon: The xconnection that defines this item.
     @param[in] sample_interval_window_milli: sliding window in milli which allowed to have only limited bytes
     in, in order to control the bitrate.
     @param[in] bit_rate: the bit rate the client want to set in units of bps
     @param[in] granularity_quantum: limit in bytes for each read in order to have
     in addition to limited birater a non jittered stream.

*/
PUBFUNC void MS_SetBitrate(XCONNECTION     xcon,
			   XULONG      	   sample_interval_window_milli,
			   XULONG 	   bps_bit_rate,
			   XULONG    	   granularity_quantum);

/*===========================================================================*/
/**  @brief  Get the actual birate of an MS sreaming activity (currently suported only for PDL  and for transfer to net).
     A notification is sent via MSNFY_BitRate once the action is done.
     the returned bittrate will be "0" in case the request from the client got too early
     and we still don't have enough info to calculate the actual bitrate

     @pre

     - The item is in a state of:
     - Running
     - The XCON type of the item is one of:
     - Filer Transfer (PDL to disk) or transfer to net

     @param[in] xcon: The xconnection that defines this item.


*/
PUBFUNC void MS_GetBitrate(XCONNECTION     xcon);

/*===========================================================================*/
/**  @brief  Advanced a number of frames in a specific direction
  This function may only be called when the Media Streamer client has set the
  speed to 0, and Media Streamer confirmed via the speed notify callback that
  the speed has been set to 0.
  A notification is sent via MSNFY_FramesAdvanced once the frames have been
  advanced.

  @pre
  - There are no pending MS_SetSpeed or MS_AdvanceFrames requests
  - The item is in a state of:
      - Running
  - The XCON type of the item is one of:
  E_MS_XCON_TYPE_LOCAL_PLAYBACK
  E_MS_XCON_TYPE_SERVER_PLAYBACK


  @param[in] xcon: The xconnection that defines this item.
  @param[in] isForward: If set to true the direction to advance is forward. If set to
  false the direction to advance is reverse.
  Note: Only forward is currently supported.
  @param[in] numberOfFrames: The number of frames to advance.
  Note: Only '1' is currently supported.




*/
PUBFUNC void MS_AdvanceFrames(XCONNECTION    xcon,
			      XBOOL          isForward,
			      XULONG         numberOfFrames);

/*===========================================================================*/
/**  @brief  Notifies the client due to monitor request {ASYNC}


  @param[in]  xcon :The xconnection that defines this item
  @param[in]  monitorId :The ID of the monitor request that generated this event
  @param[in]  status :MS_STATUS_ERROR in case of invalid parameters or
                error during notification generation. Otherwise - MS_STATUS_OK.
  @param[in]  p_event : Pointer to the event structure that describes the event
                        that occured.

*/
typedef void (*MSNFY_MonitorEvent)(XCONNECTION          xcon,
				   XULONG               monitorId,
				   MS_STATUS            status,
				   const MS_ITEM_EVENT *p_event);

/*===========================================================================*/
/**  @brief Create a Media streamer monitor, that will enable the client to
     later receive notifications about progress in the stream.

  A notification is sent via MSNFY_MonitorEvent once there is a progress,
  according to settings in MS_MONITOR_REQUEST param, and after the ITEM is
  in running state.

  @pre
  - The item is NOT in closed state.

  @param[in] xcon           : The xconnection that defines this item.
  @param[in] pMonitorRequest : structure describing whether progress
  notifications shall be sent every X bytes or every X msec advance in
  position, and the exact amount of bytes or msec accordingly.
  Note: During recording or HTTP download or disk copy, the bytes are the
  amount saved in disk and the position is the available playback time.
  During playback the bytes are the amount of bytes displayed to the user,
  and the position is the current position in stream.
  @param[out] pMonitorId  : the ID created for this monitor, shall be
  used when stopping and destroying it.

  @return
  MS_STATUS_OK            - Operation succeeded.
  MS_STATUS_ERROR         - A general error occurred.
  MS_STATUS_INVALID_ITEM  - An invalid item has been specified

  Temporal Properties: Synchronous, Long
*/
PUBFUNC MS_STATUS MS_CreateItemMonitor (XCONNECTION           xcon,
					MSNFY_MonitorEvent    callback,
					MS_MONITOR_REQUEST   *pMonitorRequest,
					XULONG               *pMonitorId);

/*===========================================================================*/
/**  @brief Request Media Streamer to start generating notifications
     as requested by this monitor.

 Note: The client may recieve an event even before this function returns.

  @pre
  - The item is NOT in closed state.
  - MS_CreateItemMonitor returned with MS_STATUS_OK

  @param[in] monitorId : Monitor ID received in MS_CreateItemMonitor.

  @return
*/
PUBFUNC void MS_StartItemMonitor (XULONG             monitorId);

/*===========================================================================*/
/**  @brief Request Media Streamer to stop generating the notifications
     requested by this monitor.

  Eventaully, the MSM_SP_MONITOR_T_STOPPED event will be raised.
  After this event is raised it is guaranteed that no more events will be raised.
  Note: The MSM_SP_MONITOR_T_STOPPED event may be raised even before this
  function returns.

  The monitor CANNOT be started after this call. it can only be DESTROYED.

  @pre
  - The item is NOT in closed state.
  - MS_CreateItemMonitor and MS_StartItemMonitor returned with MS_STATUS_OK
  - MS_ITEM_EVENT_MONITOR_STOPPED was not received for this monitor ID.

  @param[in] monitorId : Monitor ID received in MS_CreateItemMonitor.

  @return
*/
PUBFUNC void MS_StopItemMonitor (XULONG             monitorId);

   /*===========================================================================*/
/**  @brief Request Media Streamer to destroy this monitor.

  All resources allocated for this monitor are freed.
  The monitor ID is no longer valid.

  @pre
  - MS_ITEM_EVENT_MONITOR_STOPPED was received for this monitor ID.

  @param[in] monitorId : Monitor ID received in MS_CreateItemMonitor.

  @return
  MS_STATUS_OK            - Operation succeeded.
  MS_STATUS_ERROR         - A general error occurred.

*/
PUBFUNC MS_STATUS MS_DestroyItemMonitor (XULONG             monitorId);

/*==========================================================================*/
/**  @brief Get file transfer info, according to item xcon

  @pre Item for this xcon should be opened.
  @pre The item is file transfer type
  @param[in]  xcon :The xconnection that defines this item

  Temporal Properties: Asynchronous, Immediate
*/
PUBFUNC void MS_GetFileTransferInfo(XCONNECTION                xcon,
				    MS_FILE_TRANSFER_INFO_TYPE request_type);

/**
 * @brief notify MS that pmt was parsed and pids have been set. In a stream_from
 * network chaing for the YES MediaShare project this triggers a set_position action
 * @pre
 *
 * @param xcon
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
PUBFUNC void MS_PmtProcessingComplete(XCONNECTION xcon);


/**
 * @brief Update the multicast addresses this xcon is registered to.
 * This function is relevant to MS_XCON_TYPE_UDP_CLIENT and MS_XCON_TYPE_UDP_TO_DEMUX xcon only.
 * @pre
 *
 * @param xcon    The xconnection that defines this item
 * @param action  The requested update-action
 * @param group_addr_array list of multicast addresses (up to 3) that are invloved in the update-action (to be added/removed/etc.).
 * @param addr_array_size The actual number of elements in group_addr_array (the maximum is 3 elements).
 *                        If action is MS_MULTICAST_ACTION_REMOVE_ALL, addr_array_size should be 0.
 * @param port The port to bind to. bind will be called only for the first MS_MULTICAST_ACTION_ADD action and if port is not 0.
 *
 * @temporal asynchronous, long
 * @sa
 */
PUBFUNC void MS_UpdateMulticastAddresses (XCONNECTION           xcon,
					  MS_MULTICAST_ACTION   action,
					  MS_MULTICAST_ADDR*    group_addr_array,
					  unsigned int          addr_array_size,
					  unsigned short        port);



/**
 * @brief Can be used by a client to pass MS a PMT to be added to the stream (currently supported only for local recording).
 *        A PAT will be generated by MS and also will be added to the stream
 *	  MS is the one who resposible to meet the special streaming constraints (alignment, quantum, etc).
 * 	  The buffer given as PMT to this function will contain the PMT sectoin itself (not a whole TS packet).
 *        This function should be called everytime there is update in the PMT.
 *
 *        Once the PMT and accompanying data is ready to be written (an operation that may include some processing),
 *        an MSNFY_PmtToAddIsReady notification will be sent.
 *
 * @pre    MS_AddPmtToRecordedFile can only be called if there is no pending MS_AddPmtToRecordedFile request
 *(i.e., a MS_AddPmtToRecordedFile request was made but MSNFY_PmtToAddIsReady has not yet been called for that request).
*
*
* @param xcon
* @param p_pmt_info          pointer to MS_ADD_PMT_TO_STREAM_INFO struct (defined in this file) contains the PMT data (section), and PMT pid.
*                            PMT PID is used by MS to correctly construct the TS packets and PAT.
*                            Correct PID must be supplied to avoid conflicting PIDs, since MS is not always aware of all PIDs in the stream.
*
* @param frequency_in_milli  MS will repeat the PMT insertion every 'frequency_in_milli' miiliseconds
*                            if the value of this parameter is "0" MS will insert the PMT once without repetition
*
* @return MS_STATUS_OK on success.
*         MS_STATUS_ERROR on error.
*
* @temporal asynchronous
* @sa MSNFY_PmtToAddIsReady
*/
PUBFUNC MS_STATUS MS_AddPmtToRecordedFile(XCONNECTION  		 	 xcon,
					  MS_ADD_PMT_TO_STREAM_INFO  	*p_pmt_info,
					  unsigned int 		 	 frequency_in_milli);

/**
 * @brief Can be used by a client to trigger insertion of PAT and PMT into a stream that's being sent to client, eg transcoding.
 *        MS will call the callback of type MSCB_GetPatPmt that's registered with MS to get the actual PAT and PMT to be transferred to the client.
 *        This function should be called everytime there is update in the PMT.
 *
 *        No notification will be sent.
 *
 * @pre   Xconnection is in the opened state and the xcon type is of MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET or MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_DISK [sideloading]
 *
 *
 * @param handle              Handle is the xconnecction number for which MW wants to transfer the PAT and PMT
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous
 */
PUBFUNC MS_STATUS MS_SetTranscodedContentPatAndPmtHandle(XCONNECTION xcon);


/* Callback of API calls */

/*===========================================================================*/
/**  @brief  Notifies client that item has reached a new state {ASYNC}

  The notification will be called as a result of the service functions:
  MS_OpenItem, MS_PrepareItem, MS_RunItem, MS_StopItem, MS_CloseItem,
  or after an error.


  @param[in]  xcon :The xconnection that defines this item
  @param[in]  newState :The new state of the item. See enumeration of states above.
  @param[in]  error_state_status :If the newState is the error state, the status
                          contains the error code.
*/
typedef void (*MSNFY_State)(XCONNECTION	       xcon,
			    MS_STATUS	       error_state_status,
			    MS_ITEM_STATE      newState);

/*===========================================================================*/
/**  @brief  Notifies the client that config component request was completed {ASYNC}

  The notification will be called as a result of a call to
  MS_ItemConfigComponent

  @param[in]  xcon : The xconnection that defines this item
  @param[in]  operation : The operation specified in the async call
  @param[in]  component : the component specified in the async call
  @param[in]  result : The result of the asynchronous call
*/
typedef void (*MSNFY_ConfigComponent)(XCONNECTION	             xcon,
				      MS_COMPONENT_CONFIG_OPERATION  operation,
				      MS_COMPONENT_TYPE  	     component,
				      MS_STATUS                      result);

/*===========================================================================*/
/**  @brief  Notifies the client that control component request was completed {ASYNC}

  The notification will be called as a result of a call to
  MS_ItemControlComponent

  @param[in]  xcon : The xconnection that defines this item
  @param[in]  isEnabled : The isEnabled flag specified the async call
  @param[in]  component : The component specified in the aysnc call
  @param[in]  result : The result of the asynchronous call
*/
typedef void (*MSNFY_ControlComponent)(XCONNECTION	   xcon,
				       XBOOL               isEnabled,
				       MS_COMPONENT_TYPE   component,
				       MS_STATUS           result);

/*===========================================================================*/
/**  @brief  This is called as a response to either MS_SetSpeed or MS_GetSpeed. {ASYNC}


  @param[in]  xcon :The xconnection that defines this item
  @param[in]  isSet :Indicates whether this is a response to an MS_SetSpeed or MS_GetSpeed request
             XTRUE  -- Response to MS_SetSpeed
	     XFALSE -- Response to MS_GetSpeed
  @param[in]  status :MS_STATUS_OK 	-- Requested speed was set
  MS_STATUS_UNSUPPORTED_SPEED	-- Speed not supported
  MS_STATUS_ERROR 		-- A general error occurred.
  @param[in]  speed :New item speed (only if the status is MS_STATUS_OK)

*/
typedef void (*MSNFY_Speed)(XCONNECTION	       xcon,
			    XBOOL               isSet,
			    MS_STATUS	       status,
			    XLONG	       speed);

/*===========================================================================*/
/**  @brief  Notifies client about position change. {ASYNC}
  An asynchronous response to MS_SetPosition and MS_GetPosition.


  @param[in]  xcon :The xconnection that defines this item
  @param[in]  isSet :Indicates whether this is a response to an MS_SetPosition or
             MS_GetPosition request
             XTRUE  	- Response to MS_SetPosition
	     XFALSE 	- Response to MS_GetPositon
  @param[in]  status :MS_STATUS_OK -- Request succeeded
              MS_STATUS_POSITION_OUT_OF_BOUNDS -- Position is out of bounds.
	      Please note that currently, setting the position to a "chop"ed
	      or "chop and save"ed location will not generated this error.
	      Instead, an MSNFY_EOF will be triggered.
	      MS_STATUS_ERROR -- A general error occurred.

*/
typedef void (*MSNFY_Position)(XCONNECTION      xcon,
			       XBOOL            isSet,
			       MS_STATUS	status,
			       XULONG	        newPosition);

typedef void (*MSNFY_DashSegTimeline)(XCONNECTION xcon,
                                      MS_DASH_SEGMENT_TIMELINE segment_starttime);

typedef void (*MSNFY_DiagnosticInfo)(XCONNECTION xcon,
                                      MS_DIAGNOSTICS_INFO ms_diag_info);

/*===========================================================================*/
/**  @brief  Notifies client about position change. {ASYNC}
  Called for MS_GetPosition which can return signed position to client.


  @param[in]  xcon :The xconnection that defines this item, is for ABR related xcon only as of now.
  @param[in]  isSet :Indicates whether this is a response to an MS_SetPosition or
             MS_GetPosition request
             XTRUE  	- Response to MS_SetPosition
	     XFALSE 	- Response to MS_GetPositon
  @param[in]  status :MS_STATUS_OK -- Request succeeded
              MS_STATUS_POSITION_OUT_OF_BOUNDS -- Position is out of bounds.
	      Please note that currently, setting the position to a "chop"ed
	      or "chop and save"ed location will not generated this error.
	      Instead, an MSNFY_EOF will be triggered.
	      MS_STATUS_ERROR -- A general error occurred.
@param[out] 	newPosition is presented as XLONG to give our signed position.

*/
typedef void (*MSNFY_SignedPosition)(XCONNECTION      xcon,
			       XBOOL            isSet,
			       MS_STATUS	status,
			       XLONG	        newPosition);

/*===========================================================================*/
/**  @brief  Notifies client about stream refresh. {ASYNC}
  Called for MS_TriggerRefreshStream which can return the status of the stream refresh.


  @param[in]  xcon :The xconnection that defines this item,
  @param[in]  status :MS_STATUS_OK -- Request succeeded
                      MS_STATUS_ERROR -- A general error occurred.
  @param[in] comp_type: component type for which the stream refresh was triggered
*/
typedef void (*MSNFY_RefreshStream)(XCONNECTION      xcon,
                                       MS_STATUS        status,
                                       MS_COMPONENT_TYPE comp_type);

/*===========================================================================*/
/**  @brief  Notifies client about bitarte change. {ASYNC}
  An asynchronous response to MS_SetBitRate or MS_GetBitRate

  @param[in]  xcon :The xconnection that defines this item
  @param[in]  isSet :Indicates whether this is a response to an MS_SetBitRate or
  MS_GetBitRate request
  XTRUE  	- Response to MS_SetBitRate
  XFALSE 	- Response to MS_GetBitRate
  @param[in]  status :MS_STATUS_OK -- Request succeeded
  MS_STATUS_ERROR -- A general error occurred.
  @param[in] KbpsBitRate: the bitrate (Kbps) requested to set,
  or the actual bitrate in case the client requested to get it.
  the returned bitrate will be "0" in case the request from the client got too early
  and we still don't have enough info to calculate the actual bitrate
*/

typedef void (*MSNFY_BitRate)(XCONNECTION       xcon,
			      XBOOL             IsSet,
			      MS_STATUS	        status,
			      XULONG            KbpsBitRate);

/*===========================================================================*/
/**  @brief  Notifies client that the frames advanced request has been processed. When this
  event is invoked, the display (or stream, in case of a server-side playback)
  is paused. If the xconnection involves a display, the last frame appears on
  the screen.{ASYNC}


  @param[in]  xcon :The xconnection that defines this item
  @param[in]  status :
              MS_STATUS_OK - Frames were advanced.
	      MS_STATUS_ERROR - A general error occurred.

*/
typedef void (*MSNFY_FramesAdvanced)(XCONNECTION    xcon,
				     MS_STATUS	    status);

/*===========================================================================*/
/**  @brief  Returns the xconnection info that the client requested via MS_GetXConInfo.
     {ASYNC}

  @param[in]  xcon :The xconnection that defines this item
  @param[in]  status :MS_STATUS_OK 	-- packetSize is returned
              MS_STATUS_ERROR   -- A general error occurred.
  @param[in]  packetSize :The size of a transport packed (e.g. 130 or 188)

*/
typedef void (*MSNFY_XConInfo)(XCONNECTION      xcon,
			       MS_STATUS	status,
			       XLONG            packetSize);

/* Notification of events in the streaming */

/*===========================================================================*/
/**  @brief  Notifies client of new private data. {ASYNC}
  Called when the first playback item of a session enters the MS_ITEM_RUNNING
  state, and subsequently whenever the recorded private data changes.
  Please note that the data pointer is only valid for the duration of the callback.


  @param[in]  xcon :The xconnection that defines this item
  @param[in]  refHigh: Most significant 4 bytes of the reference position of the data
               within the stream (can be used to determine order of private
	       data events within the stream).
	       Note: refHigh and refLow represent a signed 8 byte integer
  @param[in]  refLow: Least significant 4 bytes of the reference position of the data
              within the stream (can be used to determine order of private data
	      events within the stream).
	      Note: refHigh and refLow represent a signed 8 byte integer
  @param[in]  size :Length in bytes of private data
  @param[in]  data :The private data that was stored with the stream

*/
typedef void (*MSNFY_PrivateData)(XCONNECTION  	 xcon,
				  XLONG        	 refHigh,
				  XULONG       	 refLow,
				  unsigned int	 size,
				  const void   	*data);

/*===========================================================================*/
/**  @brief  Notifies client of new private data. {ASYNC}
     called by MS when data like PMT, ECM etc shouild be raised to the client.
     Please note that the  pointer to data is only valid for the duration of the callback.

     @param[in]  xcon :The xconnection that defines this item
     @param[in]  p_private_data: pointer to structs from MS_PRIVATE_DATA type defined in this file,
     includes the data to be raised up
*/

typedef void (*MSNFY_PrivateDataEx)(XCONNECTION   xcon,
				    MS_PRIVATE_DATA *p_private_data);

/*===========================================================================*/
/**  @brief  Notifies client that the item has reached End of File or Beginning of File.
  When this event is invoked, the display (or stream, in case of a server-side
  playback) is paused. If the xconnection involves a display, the last frame
  appears on the screen.
  Please note, that the speed is still set to the previous speed. If
  MS_SetPosition is called, the previous speed is assumed. {ASYNC}


  @param[in]  xcon :The xconnection that defines this item
  @param[in]  isEof :XTRUE - if reached EOF, means virtual EOF if such exists
             XFALSE- if reached BOF, means virtual BOF if such exists

*/
typedef void (*MSNFY_EOF)(XCONNECTION	       xcon,
			  XBOOL		       isEof);


/*===========================================================================*/
/**  @brief  Notifies the client that a general event has occured on an item
     {ASYNC}

  @param[in]  xcon :The xconnection that defines this item
  @param[in]  p_event : Pointer to the event structure that describes the event that
                occured.

*/
typedef void (*MSNFY_ItemEvent)(XCONNECTION        xcon,
				const MS_ITEM_EVENT *p_event);

/*===========================================================================*/
/**  @brief  Reply the client of item info that was requested
     {ASYNC}

  @param[in]  xcon :The xconnection that defines this item
  @param[in]  status : The status of the call to get info
  @param[in]  p_info : Pointer to the item requested info structure.

*/
typedef void (*MSNFY_FileTransferInfo)(XCONNECTION                  xcon,
				       MS_STATUS	            status,
				       const MS_FILE_TRANSFER_INFO *p_info);

/*===========================================================================*/
/**  @brief  Reply the client the pmt processing complete has finished
     {ASYNC}

  @param[in]  xcon :The xconnection that defines this item
  @param[in]  status : The status of the call to get info

*/
typedef void (*MSNFY_PmtProcessingComplete)(XCONNECTION xcon,
					    MS_STATUS	status);


/**
 * @brief Notification function for the components (streams) within a container file
 *
 * @param xcon Connection for which the notification is given.
 * @param status status of the notificaton
 * @param p_components collection of component description
 *
 */
typedef void (*MSNFY_UserContentComponents)(XCONNECTION                             xcon,
					    MS_STATUS                               status,
					    const MS_USER_CONTENT_COMPONENTS        *p_components);

/**
 * @brief Notifies client of the update-multicast result
 *
 * @param xcon Connection for which the notification is given.
 * @param status status of the update-request:
 *                 MS_STATUS_OK on success.
 *                 MS_STATUS_NETWORK_ERROR on failure in the network-layer (socket).
 *                 MS_STATUS_ERROR on other error.
 * @param requested_action     the requested action for which the notification is given
 * @param requested_addr_array the requested multicast-addresses list for which the notification is given
 * @param requested_array_size the requested multicast-addresses list's size
 * @param port                 the local port to bind to at the first time
 *
 */
typedef void (*MSNFY_Multicast) (XCONNECTION         xcon,
				 MS_STATUS           status,
				 MS_MULTICAST_ACTION requested_action,
				 MS_MULTICAST_ADDR*  requested_addr_array,
				 unsigned int        requested_array_size,
				 unsigned short      port);

/* *
  @param[in]  xcon :The xconnection that defines this item
  @param[in]  duration: duration of connection source in milliseconds
  @param[in]  status :MS_STATUS_OK -- Request succeeded and duration is valid
                      MS_STATUS_ERROR - Request failed and duration is not valid
*/
typedef void (*MSNFY_Duration)(XCONNECTION      xcon,
			       XULONG           duration,
                               MS_STATUS        status);

/**
 * @brief notification function to signal the client that the request to add PMT blob is done (blob is ready, but maybe not yet added to stream).
 *
 * @param xcon
 * @param status
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa MS_AddPmtToRecordedFile
 */
typedef void (*MSNFY_PmtToAddIsReady)(XCONNECTION            xcon,
				      MS_STATUS              status);

/*===========================================================================*/

/**
 * @brief A client registered function to be called by MS to encrypt a data blob
 * @pre
 *
 * @param xcon
 * @param p_blob a pointer to the data blob to encrypt
 * @param blob_size size of the data blob
 *
 * @return 0 if succeeded
 *         1 in case of failure
 *
 *
 * @temporal synchronous
 * @sa MS_RegisterEncryptDataBlob
 */
typedef int (*MS_EncryptDataBlob)(XCONNECTION            xcon,
				  char                  *p_blob,
				  unsigned int           blob_size);


/**  @brief  This function is intended to be used in transcoding streaming for retrieve PAT and PMT of the outgoing transcoded stream.

  @pre The MW has the PAT / PMT that is to be inserted into the stream and has called MS_SetTranscodedContentPatAndPmtHandle

  @param[in]    xcon :The xconnection for which the query is performed
  @param[out]  p_pat_pmt_data: PAT and PMT to be filled by the MW

*/
typedef void (*MSCB_GetPatPmt)(XCONNECTION xcon, MS_PAT_AND_PMT *p_pat_pmt_data);



/* notification registration functions */

/*===========================================================================*/
/**  @brief  Registers a state notification function.


  @param[in]  func :Function to call for notifying client about state changes

*/
PUBFUNC MS_STATUS MS_RegisterNfyState(MSNFY_State   func);

/*===========================================================================*/
/**  @brief  Registers a config component notification function.


  @param[in]  func :Function to call for notifying client abour result of
  MS_ItemConfigComponent


*/
PUBFUNC MS_STATUS MS_RegisterNfyConfigComponent(MSNFY_ConfigComponent func);

/*===========================================================================*/
/**  @brief  Registers a control component notification function.


  @param[in]  func :Function to call for notifying client abour result of
  MS_ItemControlComponent


*/
PUBFUNC MS_STATUS MS_RegisterNfyControlComponent(MSNFY_ControlComponent func);

/*===========================================================================*/
/**  @brief  Registers a speed notification function.
g  Asynchronous response to MS_SetSpeed and MS_GetSpeed


  @param[in]  func :Function to call for notifying client about speed changes




*/
PUBFUNC MS_STATUS MS_RegisterNfySpeed(MSNFY_Speed    func);

/*===========================================================================*/
/**  @brief  Registers a position notification function.
  Asynchronous response to MS_SetPosition and MS_GetPosition


  @param[in]  func :Function to call for notifying client about position changes




*/
PUBFUNC MS_STATUS MS_RegisterNfyPosition(MSNFY_Position   func);

/*===========================================================================*/
/**  @brief  Registers a signed position notification function.
  Asynchronous response to MS_GetSignedPosition


  @param[in]  func :Function to call for notifying client about position.

*/
PUBFUNC MS_STATUS MS_RegisterNfySignedPosition(MSNFY_SignedPosition   func);

/*===========================================================================*/
/**  @brief  Registers a refresh stream notification function.
  Asynchronous response to MS_TriggerRefreshStream


  @param[in]  func :Function to call for notifying client about refresh stream status.

*/
PUBFUNC MS_STATUS MS_RegisterNfyRefreshStream(MSNFY_RefreshStream   func);

/*===========================================================================*/
/**  @brief  register a callback function.
  Asynchronous response to MS_SetBitRate and GetBitRate


  @param[in]  func :Function to call for notifying client about bitrate actions
*/

PUBFUNC MS_STATUS MS_RegisterNfyBitRate(MSNFY_BitRate    func);

/*===========================================================================*/
/**  @brief  register a callback function.
  Asynchronous response to MS_AdvanceFrames


  @param[in]  func :Function to call for notifying client about frames advanced




*/
PUBFUNC MS_STATUS MS_RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func);

/*===========================================================================*/
/**  @brief  Registers an XConnection Information callback
  Asynchronous response to MS_GetXConInfo.


  @param[in]  func :Function to call for notifying client about the xconnection info.



*/
PUBFUNC MS_STATUS MS_RegisterNfyXConInfo(MSNFY_XConInfo  func);

/*===========================================================================*/
/**  @brief  Registers a private data notification function.


  @param[in]  func :Function to call for notifying client about changes in private data




*/
PUBFUNC MS_STATUS MS_RegisterNfyPrivateData(MSNFY_PrivateData   func);


/*===========================================================================*/
/**  @brief  Registers a private data extended notification function.


  @param[in]  func :Function to call for private data raising (like ECM, PAT, PMT)

*/
PUBFUNC MS_STATUS MS_RegisterNfyPrivateDataex(MSNFY_PrivateDataEx   func);



/*===========================================================================*/
/**  @brief  Registers an edge of file notification function.


  @param[in]  func :Function to call for notifying client about reaching BOF/EOF



*/
PUBFUNC MS_STATUS MS_RegisterNfyEOF(MSNFY_EOF   func);

/*===========================================================================*/
/**  @brief  Registers a callback for general item events.


  @param[in]  func :Callback function for general item events.

*/
PUBFUNC MS_STATUS MS_RegisterNfyItemEvent(MSNFY_ItemEvent   func);


/*===========================================================================*/
/**  @brief  Registers a callback for pmt processing complete


  @param[in]  func :Callback function for pmt processing complete

*/
PUBFUNC MS_STATUS MS_RegisterNfyPmtProcessingComplete(MSNFY_PmtProcessingComplete   func);

/**
 * @brief Registers a callback for the list of components in a container file
 *
 * @pre A function was not registered
 *
 * @param func function to register
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */
PUBFUNC MS_STATUS MS_RegisterUserContentComponentsNfy(MSNFY_UserContentComponents   func);


/**
 * @brief Registers a callback to notify new period stream details to core.
 *
 * @pre A function was not registered
 *
 * @param func function to register
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */
PUBFUNC MS_STATUS MS_RegisterUCNewStreamComponentsNfy(MSNFY_UserContentComponents func);

PUBFUNC MS_STATUS MS_RegisterUserContentDashSegTimelineNfy(MSNFY_DashSegTimeline func);

PUBFUNC MS_STATUS MS_RegisterDiagnosticInfoNfy(MSNFY_DiagnosticInfo func);

/**
 * @brief Registers a callback for update-multicast status notification
 * @pre
 *
 * @param func Callback function for receiving update-multicast request's status
 *
 * @return MS_STATUS_OK on success
 *         MS_STATUS_ERROR on error.
 *
 * @sa MS_UpdateMulticastAddresses
 */
PUBFUNC MS_STATUS MS_RegisterNfyMultcast(MSNFY_Multicast    func);

/*===========================================================================*/
/**  @brief  Registers a callback for getting duration


  @param[in]  func :Callback function for general item events.

*/
PUBFUNC MS_STATUS MS_RegisterNfyDuration(MSNFY_Duration   func);


/*===========================================================================*/
/**
 * @brief  Set virtual boundaries for recorded content playback
 * @pre Boundary is set in milliseconds. Only milliseconds based boundary setting
 * @pre is exposed. Setting boundary is applicable for playback only. This feature
 * @pre will be extended later for streaming use cases. Once virtual boundaries
 * @pre are updated these boundaries becomes logical EOF markers. This limitation
 * @pre is applicable only for playback. Once boundary is set, all get and set positon
 * @pre requests will be treated according to this virtual boundaries only. For example
 * @pre for 1 hour recording, if virtual boundary is set from 10th to 20th minitue,
 * @pre SetPosition request for 5th minute moves play position to 15 th minute
 *
 * @param func
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 * @param[in]  xconn : playback xconnection whose boundaries to be set
 * @param[in]  start_time : start boundary in milliseconds
 * @param[in]  end_time : end boundary in milliseconds
*/
PUBFUNC MS_STATUS MS_SetVirtualBoundaries (XCONNECTION xconn, XULONG	start_time, XULONG end_time);

/*===========================================================================*/
/**
 * @brief Triggers the refresh of the stream based on the component type
 * @pre Once this function is invoked, pumping and buffering of the data will be stopped
 * @pre all the decoders will be stopped and the decoder specific to the stream type 
 * @pre mentioned will be cleared. Once this is done, the streaming will be resumed 
 * @pre Once the streaming is resumed, the subsequent read call to client will be done
 * @pre irrespective of the buffer threshold.It is the clients responsibilty to provide
 * @pre appropriate data to the MS for decoding. The first valid data received will mark
 * @pre the stream refresh activity to be completed.
 * @pre As of now this is implemented for xconn type: MS_XCON_TYPE_PLAY_USER_CONTENT and can be extended
 * @pre further for time/buffer/number of frames
 * @pre further for time/buffer/number of frames
 * @pre This function has a pre-requisite of playback being in Pause state and on successful
 * @pre completion of stream refresh the same should be resumed.
 * @pre Note: There might be a scenario where the Trigger Refresh done callback will be 
 *            initiated before the first successful read is done and the RefreshStream Flag will be disabled
 *            only later. During this transition if there is change in the content, then the flag will only
 *            be disabled after first successful read of the stream data.
 * @param func
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 * @param[in]  xconn : playback xconnection for triggering the stream refresh
 * @param[in]  comp_type : component type for which the stream refresh should be done
*/
PUBFUNC void MS_TriggerRefreshStream(XCONNECTION xcon, MS_COMPONENT_TYPE comp_type);

/**
 * @brief Registers a callback to be called by MS to encrypt a data blob
 * @pre
 *
 * @param func
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa MS_EncryptDataBlob type definition
 */
PUBFUNC MS_STATUS MS_RegisterEncryptDataBlob(MS_EncryptDataBlob   func);


/*===========================================================================*/
/**  @brief  Registers a notification regarding PMT to add


  @param[in]  func: Function to call for notifying client that PMT is ready

 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.

*/
PUBFUNC MS_STATUS MS_RegisterNfyPmtToAddIsReady(MSNFY_PmtToAddIsReady   func);

/*===========================================================================*/
/**  @brief  Registers MSCB_GetPatPmt.

  @param[in]  func :See MSCB_GetPatPmt

*/
PUBFUNC MS_STATUS MS_RegisterGetPatPmtCb(MSCB_GetPatPmt func);

/*===========================================================================*/

/**  @brief Register listener for Transcoding output buffer timing data
  *
  *  @return MS_STATUS_OK upon successful registration
  */
PUBFUNC MS_STATUS MS_RegisterTranscodeOutputTimingHandler(
                                XCONNECTION xconn,
                                MS_TIMING_NOTIFY_FUNC pfn_transcode_timing
);

/**  @brief unRegister listener for Transcoding output buffer timing data
  *
  *  @return MS_STATUS_OK upon successful de-registration
  */
PUBFUNC MS_STATUS MS_UnregisterTranscodeOutputTimingHandler(XCONNECTION xconn);

/*===========================================================================*/

/**  @brief Register listener for a seek during transcode
  *
  *  @return MS_STATUS_OK upon successful registration
  */
PUBFUNC MS_STATUS MS_RegisterNfyTranscodeSeek(XCONNECTION xconn, MS_TRANSCODE_SEEK_NOTIFY_FUNC pfn_notify_seek);

/*===========================================================================*/

/**  @brief UnRegister listener for for a seek during transcode
  *
  *  @return MS_STATUS_OK upon successful deregistration
  */
PUBFUNC MS_STATUS MS_UnRegisterNfyTranscodeSeek(XCONNECTION xconn);


/*===========================================================================*/

PUBFUNC void MS_TEST_OverrideNfySpeed(MSNFY_Speed    func);
PUBFUNC void MS_TEST_RestoreNfySpeed(void);
PUBFUNC void MS_TEST_OverrideNfyPosition(MSNFY_Position   func);
PUBFUNC void MS_TEST_RestoreNfyPosition(void);
PUBFUNC void MS_TEST_OverrideNfyState(MSNFY_State   func);
PUBFUNC void MS_TEST_RestoreNfyState(void);
PUBFUNC void MS_TEST_OverrideNfyControlComponent(MSNFY_ControlComponent   func);
PUBFUNC void MS_TEST_RestoreNfyControlComponent(void);
PUBFUNC void MS_TEST_OverrideNfyConfigComponent(MSNFY_ConfigComponent   func);
PUBFUNC void MS_TEST_RestoreNfyConfigComponent(void);


/** @}
    * End of group belonging
    */

#endif /* MS_H */



