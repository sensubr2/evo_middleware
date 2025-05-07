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
#include "xtvtypes.h"

#ifdef ENABLE_FT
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

/** @brief The maximum length of ip address
    should be equal to INET_ADDRSTRLEN posix definition (32)
*/
#define MAX_IP_ADDR_LEN 32


/** @brief The maximum number of notifications
    that the MS MONITOR can return in a second
*/
#define MAX_NOTIFICATIONS_IN_SECOND 10

/* invalid video / audio PID (uint16_t) [pids are 13 bits] */
#define MS_INVALID_PID (0xFFFFU)


/** @brief The maximum time in milli that can 
    be set to get a notifications from MS MONITOR. 
    Currently set to 2 hours.
*/
#define MS_MAX_NOTIFICATION_TIME_MILLI (2*60*60*1000)

/** @brief The maximum size in bytes for HTTP URL
*/
#ifdef ENABLE_FT
#ifdef IP_DEFS_MAX_HTTP_URL_LEN
#define MS_MAX_HTTP_URL_LEN IP_DEFS_MAX_HTTP_URL_LEN
#else 
#error "MS_MAX_HTTP_URL_LEN not defined"
#endif /* IP_DEFS_MAX_HTTP_URL_LEN */
#endif /* ENABLE_FT */

/** @brief  Return status of function calls
 */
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
    MS_STATUS_DEMUX_OUTPUT_ERROR, /*!< @brief A demux output
					      device error has occurred. */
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
    MS_STATUS_NETWORK_ERROR, /*!< @brief A network error has occurred. */
    MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_USER_ABORT, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_NO_DATA, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_TCP_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_INVALID_URL, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_INTERNAL, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND, /*!< @brief IP specific error */
    MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL, /*!< @brief IP specific error */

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
    MS_STATUS_FATAL_ERROR,      /*!< @brief A fatal error has occurred.
					    Application needs to be restarted */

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
    MS_ITEM_RUNNING, /*!< @brief Data is being pumped to the destination device
		      (could be section filter, decoder or disk) */
    MS_ITEM_STOPPED, /*!< @brief Item stopped pumping data and is prepared again 
		       to run again */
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
    MS_XCON_TYPE_LOCAL_PLAYBACK_FUSION, /*!< @brief local in fusion enviroment */
    MS_XCON_TYPE_LOCAL_RECORD, 	    	/*!< @brief local record */
    MS_XCON_TYPE_LOCAL_LIVE, 	    	/*!< @brief local live */
    MS_XCON_TYPE_SERVER_LIVE, 	    	/*!< @brief MediaStreamer live to network */
    MS_XCON_TYPE_SERVER_PLAYBACK,   	/*!< @brief MediaStreamer playback to netwrok */
    MS_XCON_TYPE_CLIENT_VOD,        	/*!< @brief VOD (and possibly data) streaming from 
				    	   ip to demux and decoders */
    MS_XCON_TYPE_DISK_COPY,         	/*!< @brief streaming from disk (file) to another file */
    MS_XCON_TYPE_FILE_TRANSFER,         /*!< @brief streaming from remote location to another file */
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

    MS_COMPONENT_TYPE_LAST 	   /*!< @brief Last value (don't use it)*/
} MS_COMPONENT_TYPE;

/**
 * @brief xxx 
 */
typedef enum _MS_COMPONENT_ENCODING_TYPE
{
    MS_COMPONENT_ENC_TYPE_INVALID = 0, /*!< @brief invalid value (don't use it)*/
    
    MS_COMPONENT_ENC_VIDEO_MPEG2,      /*!< @brief video mpeg2 encoding */
    MS_COMPONENT_ENC_VIDEO_MPEG4,      /*!< @brief video mpeg4 encoding */
    MS_COMPONENT_ENC_AUDIO_ANY,        /*!< @brief General audio encoding */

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
    MS_ITEM_EVENT_TYPE_LAST /*!< @brief Last value (don't use it)*/
} MS_ITEM_EVENT_TYPE;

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
    char                ip_address [MAX_IP_ADDR_LEN+1]; /*!< @brief xxx */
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
 * @brief A union of all the MS item events
 */
typedef union _MS_ITEM_EVENT_UNION
{
    MS_NET_SRC                 net_src; /*!< @brief xxx */
    MS_POSITION_PROGRESS       position_progress; /*!< @brief xxx */
    MS_BYTE_PROGRESS           byte_progress; /*!< @brief xxx */
    MS_PTS_NPT                 pts_to_npt; /*!< @brief xxx */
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


  TBD: the following three params are going to becone obsolete.
  Instead, SetSpeed/Position should be used.
  - speed
  - start_pos 
  - from_where ("begin", "end", "current")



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
  yet been called for that request).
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
/**  @brief  Set the birate of an MS sreaming activity (currently suported onlyPfor PDL).
     A notification is sent via MSNFY_BitRate once the the bitrate was set.
     
     @pre
     
     - The item is in a state of:
     - Running
     - The XCON type of the item is one of:
     - Filer Transfer
     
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
/**  @brief  Get the actual birate of an MS sreaming activity (currently suported onlyPfor PDL).
     A notification is sent via MSNFY_BitRate once the action is done.
     the returned bittrate will be "0" in case the request from the client got too early 
     and we still don't have enough info to calculate the actual bitrate
     
     @pre

     - The item is in a state of:
     - Running
     - The XCON type of the item is one of:
     - Filer Transfer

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
/**  @brief  Registers an edge of file notification function.


  @param[in]  func :Function to call for notifying client about reaching BOF/EOF



*/
PUBFUNC MS_STATUS MS_RegisterNfyEOF(MSNFY_EOF   func);

/*===========================================================================*/
/**  @brief  Registers a callback for general item events.


  @param[in]  func :Callback function for general item events.

*/
PUBFUNC MS_STATUS MS_RegisterNfyItemEvent(MSNFY_ItemEvent   func);


/** @}
    * End of group belonging
    */

#endif /* MS_H */
