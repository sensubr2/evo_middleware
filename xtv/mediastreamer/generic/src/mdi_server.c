/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Functions in this module may be called either from
  the client's context (should always be the eventmgr thread) or from the
  Metadata's context. All requests to this server are passed onto the mdiserver
  thread where they are processed. Client requests, are passed onto the Metadata
  and immediately a response is sent back to the client via eventmgr, Mdi
  callbacks are sent to the client vie eventmgr without any further processing.

  This file implements the Metadata Indexer server.
    
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

#include "ms_xdebug.h"
#include "xporting.h"
#include "ms_types.h"
#include "ms_port.h"
#include "event_mgr.hpp"
#include "watchdog.hpp"
#include "mdi_server.h"
#include "ms_utils.hpp"
#include "meta_def.h"
#include "initerm.hpp"
#if defined(FUSION_MDI)
#include "meta_mst.h"
#include "meta_prp.h"
#include "meta_rpl.h"
#include "meta_mst.h"
#else
#include "meta_srv.h"
#ifdef ENABLE_SIDELOADING
#include "meta_transcode.h"
#endif
#endif 
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
#include "meta_l2n.h"
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* should be defined explicitly if range simulator wanted required.
   This is a temp solution until we have a full metadata simulator/stub */

/* #define USE_RANGE_SIMULATOR */
#ifdef USE_RANGE_SIMULATOR /* for testing security filter */
#include "../simulators/mdi_range_stub/inc/mdi_range_simulator.h"
#define MetaRequestPlaybackRange RANGE_SIMULATOR_MetaRequestPlaybackRange
#define MetaSetPlaybackPacketNumber RANGE_SIMULATOR_MetaSetPlaybackPacketNumber
#define MetaRegPlayRangeNotify RANGE_SIMULATOR_MetaRegPlayRangeNotify
#endif /* USE_RANGE_SIMULATOR */

/* is it a meta data warning (before_begin or after end) */
#define IS_META_WARNING(meta_stat) \
(((meta_stat) == META_WARN_BEFORE_BEGIN) || \
 ((meta_stat) == META_WARN_AFTER_END))

/* is it a status a metadata failure (not success and not warning) */
#define IS_META_FAILURE(meta_stat) \
((meta_stat != META_SUCCESS) &&  \
 (!(IS_META_WARNING(meta_stat))))

/*****************************************************************************\
  Request messages - passed from the MDISERVER caller ro the MDISERVER thread
\*****************************************************************************/
typedef enum _MDI_CLIENT_REQUEST_TYPE
{
    E_REQ_TYPE_UNDEFINED,

    E_REQ_TYPE_OPEN_RECORD_SESSION,
    E_REQ_TYPE_OPEN_PLAYBACK_SESSION,
    E_REQ_TYPE_CLOSE_RECORD_SESSION,
    E_REQ_TYPE_CLOSE_PLAYBACK_SESSION,
#ifdef ENABLE_SIDELOADING
    E_REQ_TYPE_OPEN_TRANSCODE_TO_DISK_SESSION,
    E_REQ_TYPE_CLOSE_TRANSCODE_TO_DISK_SESSION,
    E_REQ_TYPE_SAVE_ENTRY_TRANSCODE_TO_DISK,
    E_REQ_TYPE_STORE_ASSIGNMENT,
    E_REQ_TYPE_GET_ASSIGNMENTS_ARRAY,
#endif 
    E_REQ_TYPE_META_SET_PLAYBACK_PACKET_NUMBER,
    E_REQ_TYPE_META_CONVERT_TIME,
    E_REQ_TYPE_META_GET_EDGES_AND_RANGE_TIME_PACKETS,
    E_REQ_TYPE_META_CONVERT_TIME_ARRAY, 
    E_REQ_TYPE_META_CONVERT_PTS_TO_PACKET_AND_TIME,
    E_REQ_TYPE_META_CONVERT_PACKET_TO_TIME,
    E_REQ_TYPE_META_CONVERT_BLOCK_BY_END_TIME,
    E_REQ_TYPE_META_SET_PLAYBACK_TIME,
    E_REQ_TYPE_META_REQUEST_PLAYBACK_RANGE,
    E_REQ_TYPE_META_GET_NEXT_ENTRIES,
    E_REQ_TYPE_META_GET_PREVIOUS_ENTRIES,
    E_REQ_TYPE_META_GET_NEXT_AND_PREVIOUS_ENTRIES,
    E_REQ_TYPE_META_REPORT_PLAYBACK_SPEED,
    E_REQ_TYPE_META_REPORT_STREAM_BITRATE,
    E_REQ_TYPE_META_SAVE_PMT_DATA,
    E_REQ_TYPE_META_SET_NUMBER_OF_ADDED_BYTES,
    E_REQ_TYPE_META_TRUNCATE_TO_END_BYTE,
    E_REQ_TYPE_META_GET_STREAM_INFO,
    E_REQ_TYPE_META_COORDINATE_PMT_INSERTION,
    E_REQ_TYPE_TERMINATE_SERVER,
    E_REQ_TYPE_COORDINATE_FIRST_PACKET,
    E_REQ_TYPE_COORDINATE_LAST_PACKET,
#ifdef ENABLE_BDL
    E_REQ_TYPE_OPEN_CNP_MONITOR,
    E_REQ_TYPE_CLOSE_CNP_MONITOR,
    E_REQ_TYPE_OPEN_CHUNKSTAT,
    E_REQ_TYPE_CLOSE_CHUNKSTAT,
#endif /* ENABLE_BDL */
    E_REQ_TYPE_OPEN_DRM_INDEX,
    E_REQ_TYPE_CREATE_DRM_INDEX,
    E_REQ_TYPE_STORE_DRM_INDEX,
    E_REQ_TYPE_GET_FIRST_DRM_INDEX,
    E_REQ_TYPE_GET_NEXT_AND_PREV_DRM_LICENSE,
    E_REQ_TYPE_CLOSE_DRM_INDEX,
    E_REQ_TYPE_REGISTER_DRM_LICENSE_LISTENER,
    E_REQ_TYPE_UNREGISTER_DRM_LICENSE_LISTENER,
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
    E_REQ_TYPE_OPEN_LIVE_TO_NET_SESSION,
    E_REQ_TYPE_CLOSE_LIVE_TO_NET_SESSION,
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
    E_REQ_TYPE_LAST

} MDI_CLIENT_REQUEST_TYPE;

typedef struct _MDI_START_PARAMS
{
    META_FILE_DIR		directoryHandle;    /* used for record & play */
    XCONNECTION			connectionHandle;   /* used for reocrd & play */
    META_PACKET_NUM		appendOffset;	    /* used for record */
    MS_CONTENT_ENCRYPTION_TYPE contentEncryptionType; /*used for record & playback*/
    META_TIME			cycleTime;	    /* used for record */
} MDI_START_PARAMS;

typedef struct _MDI_PMT_DATA_PARAMS
{
    const void			*pPmtData;
    int				dataLength;
    META_PACKET_NUM		startPacketNumber;
} MDI_PMT_DATA_PARAMS;

typedef struct _MDI_SET_ADDED_BYTES_PARAMS
{
    XCONNECTION			xconnection; 
    unsigned int                packet_size;
    XI64                        orig_last_byte;
    XI64         		num_bytes_added;
} MDI_SET_ADDED_BYTES_PARAMS;

typedef struct _MDI_TRUNCATE_TO_END_BYTE_PARAMS
{
    XCONNECTION			xconnection; 
    unsigned int                packet_size;
    XI64                        end_byte;
} MDI_TRUNCATE_TO_END_BYTE_PARAMS;

/* used for MetaSetPlaybackTime & MetaMstConvertTime */
typedef struct _MDI_TIME_PACKET_PARAMS	
{										
    int				timeOrigin;
    META_TIME			timeOffset;
} MDI_TIME_PACKET_PARAMS;

typedef struct _MDI_RANGE_TIME_PARAMS
{
    int                             time_origin;
    META_TIME                       start_time_offset;
    META_TIME                       end_time_offset;
} MDI_RANGE_TIME_PARAMS;


/* used for MetaConvertTimeArray */
typedef struct _MDI_TIME_PACKET_ARRAY_PARAMS	
{										
    int				timeOrigin;
    unsigned int                requestedTimeEntriesCount;
    META_TIME			*pTimeOffsetsArray;
    unsigned int                *pReturnedEntriesCount;
    META_TIME                   *pNewTimeEntriesArray;
    META_PACKET_NUM             *pNewPacketEntriesArray;
} MDI_TIME_PACKET_ARRAY_PARAMS;

/* used for returning block info (start time&packet num,
   end time&packet_num) from a block end time, and 
   block size in packets MDI_SERVER_MetaConvertBlockByEndTime */
typedef struct _MDI_BLOCK_BY_END_TIME_PARAMS	
{										
    int				timeOrigin;
    META_TIME			block_end_time;
    unsigned int                block_size_in_packets;
    XI64                        max_block_time;
} MDI_BLOCK_BY_END_TIME_PARAMS;


/* used for MetaSetPlaybackPacket & MetaConvertPacket (ToTime) */
typedef struct _MDI_PACKET_PARAMS		
{										
    META_PACKET_NUM	        packetNumber;
} MDI_PACKET_PARAMS;

/* used for MetaRequestPlaybackRange */
typedef struct _MDI_RANGE_PARAMS	
{										
    META_PACKET_NUM		rangeStart;
    META_PACKET_NUM		rangeLength;
} MDI_RANGE_PARAMS;

/* used for MetaMstReportPlaybackSpeed */
typedef struct _MDI_SPEED_PARAMS	
{										
    int				playbackSpeed;
} MDI_SPEED_PARAMS;

/* used for MetaGetNextEntiesByType and MetaGetPreviousEntriesByType */
typedef struct _MDI_ENTRIES_PARAMS	
{										
    META_ENTRY_TYPE	 type;
    META_CONDITION       condition;
    int                  timeOrigin;
    META_TIME            timeOffset;
    unsigned int	 requestedEntryCountForward;
    META_ENTRY		*pEntryArrayForward;
    unsigned int	*pReturnedEntryCountForward;
    unsigned int	 requestedEntryCountBackward;
    META_ENTRY		*pEntryArrayBackward;
    unsigned int	*pReturnedEntryCountBackward;
} MDI_ENTRIES_PARAMS;

typedef struct _MDI_STREAM_INFO_PARAMS
{
    META_FILE_DIR	   directoryHandle;  
    unsigned int           *pPacketSizeLen;
    XSTREAM_ENCODING_TYPE  *pVideoEncodingType;
} MDI_STREAM_INFO_PARAMS;

typedef struct _MDI_PMT_INSERTION_PARAMS
{
    XI64	suggested_packet64;
    XULONG      packet_jump_interval;
    XULONG      pmt_blob_size;

}MDI_PMT_INSERTION_PARAMS;

typedef struct _MDI_PTS_PARAMS	
{			
    XI64 			pts;
    MS_META_PLAYBACK_ORIGIN	origin;
    XBOOL 			isTimeSet;
    META_TIME			timeOffset;
    META_PACKET_NUM 		packetOffset;
    XBOOL 			isSearchForward;
    XULONG 			maxSearchLength;
} MDI_PTS_PARAMS;

typedef struct _OPEN_DRM_INDEX_PARAMS	
{			
    XCONNECTION			xconnection; 
    uint8_t 			index_name[MDI_SERVER_INDEXER_MAX_NAME_SIZE];
} OPEN_DRM_INDEX_PARAMS;


typedef struct _STORE_DRM_INDEX_PARAMS	
{			
    MDI_INDEXER_HANDLE   indexer_handle;
    uint32_t             data_length;
    const uint8_t       *p_data;
    XI64 		 packet_number;
} STORE_DRM_INDEX_PARAMS;


typedef struct _GET_FIRST_DRM_INDEX_PARAMS	
{			
    MDI_INDEXER_HANDLE   indexer_handle;
    uint32_t             data_length;
    uint8_t       *p_data;
} GET_FIRST_DRM_INDEX_PARAMS;

typedef struct _GET_NEXT_AND_PREV_DRM_LICENSE_PARAMS
{
    MDI_INDEXER_HANDLE              indexer_handle;
    DRM_LICENSE_QUERY_PARAMS        query_next;
    DRM_LICENSE_QUERY_PARAMS        query_prev;
} GET_NEXT_AND_PREV_DRM_LICENSE_PARAMS;

typedef struct _CLOSE_DRM_INDEX_PARAMS	
{			
    MDI_INDEXER_HANDLE          indexer_handle;
} CLOSE_DRM_INDEX_PARAMS;


typedef struct _REGISTER_DRM_LICENSE_LISTENER_PARAMS	
{			
    MDI_INDEXER_HANDLE          	indexer_handle;
    MSM_INDEXER_ASSIGNMENT_LISTENER     license_listener;
    MSM_INDEXER_USER_COOKIE             cookie;
} REGISTER_DRM_LICENSE_LISTENER_PARAMS;

typedef struct _UNREGISTER_DRM_LICENSE_LISTENER_PARAMS	
{			
    MDI_INDEXER_HANDLE          indexer_handle;
} UNREGISTER_DRM_LICENSE_LISTENER_PARAMS;


#ifdef ENABLE_BDL
typedef struct _CHUNKSTAT_OPEN_PARAMS
{
    char * directory;
} CHUNKSTAT_OPEN_PARAMS;

typedef struct _CHUNKSTAT_CLOSE_PARAMS
{
    CHUNKSTAT_HANDLE handle;
} CHUNKSTAT_CLOSE_PARAMS;

#endif /* ENABLE_BDL */


typedef struct _MDI_COORDINATE_FIRST_PACKET
{
    XI64 	*p_suggested_packet;
    XULONG 	 skip_interval;
}MDI_COORDINATE_FIRST_PACKET;

typedef struct _MDI_COORDINATE_LAST_PACKET
{
    MS_META_FN_STOP_PACKET_NOTIFY stop_rec_packet_notify;
}MDI_COORDINATE_LAST_PACKET;


typedef struct _MDI_RECORD_ENTRY_PARAMS
{
    META_TIME                      timeOffset;
    META_PACKET_NUM                packetNumber;
    META_ENTRY_TYPE                type;
    XULONG                         frameLength;
    XBOOL                          isLast;
}MDI_RECORD_ENTRY_PARAMS;

#ifdef ENABLE_SIDELOADING
typedef struct _STORE_ASSIGNMENT_PARAMS	
{			
    MDI_INDEXER_HANDLE          indexer_handle;
    MDI_SERVER_DATA_ASSIGNMENT *p_data_assignment;
} STORE_ASSIGNMENT_PARAMS;

typedef struct _GET_ASSIGNMENT_PARAMS	
{			
    MDI_INDEXER_HANDLE              indexer_handle;
    XI64 		                    packet_number;
	uint32_t                        assignments_mask;
    MDI_SERVER_DATA_ASSIGNMENT     *p_assignments_array;
    XULONG                          num_assignments_to_read;
    XULONG                         *p_num_returned_assignments;    
} GET_ASSIGNMENT_PARAMS;
#endif /* ENABLE_SIDELOADING */

typedef struct _MDI_CLIENT_REQUEST
{
    MDI_CLIENT_REQUEST_TYPE		type;
    void				*user_data;
    MDI_SERVER_OperationComplete	callback_func;
    META_CONTEXT                        meta_context;
#ifdef ENABLE_BDL
    CNPMON_HANDLE                       cnp_context;
#endif /* ENABLE_BDL */
    union
    {
	MDI_START_PARAMS		  start_params;
	MDI_PACKET_PARAMS		  packet_params;
	MDI_PTS_PARAMS                    pts_params;
	MDI_TIME_PACKET_PARAMS	          time_packet_params;
	MDI_TIME_PACKET_ARRAY_PARAMS      time_packet_array_params;
	MDI_BLOCK_BY_END_TIME_PARAMS      block_by_end_time_params;
	MDI_PMT_DATA_PARAMS		  pmt_data_params;
	MDI_RANGE_PARAMS		  range_params;
	MDI_SPEED_PARAMS		  speed_params;
	MDI_ENTRIES_PARAMS		  entries_params;
	MDI_STREAM_INFO_PARAMS            stream_info_params;
	MDI_PMT_INSERTION_PARAMS          pmt_insertion_params;
	MDI_SET_ADDED_BYTES_PARAMS        set_added_bytes_params;
	MDI_TRUNCATE_TO_END_BYTE_PARAMS   truncate_end_params;
	MDI_COORDINATE_FIRST_PACKET       coordinate_first_packet;
	MDI_COORDINATE_LAST_PACKET        coordinate_last_packet;
	MDI_RECORD_ENTRY_PARAMS           record_entry_params;
	MDI_RANGE_TIME_PARAMS            range_time_params;
#ifdef ENABLE_BDL
	CHUNKSTAT_OPEN_PARAMS          chunkstat_open_params;
	CHUNKSTAT_CLOSE_PARAMS         chunkstat_close_params;
#endif /* ENABLE_BDL */

	OPEN_DRM_INDEX_PARAMS  	open_drm_index_params;
	GET_FIRST_DRM_INDEX_PARAMS 	get_first_drm_index_params;
	STORE_DRM_INDEX_PARAMS 	store_drm_index_params;
	GET_NEXT_AND_PREV_DRM_LICENSE_PARAMS 	get_next_and_prev_drm_license_params;
	CLOSE_DRM_INDEX_PARAMS 	close_drm_index_params;
	REGISTER_DRM_LICENSE_LISTENER_PARAMS 	register_drm_license_listener_params;
	UNREGISTER_DRM_LICENSE_LISTENER_PARAMS 	unregister_drm_license_listener_params;	
#ifdef ENABLE_SIDELOADING 
        STORE_ASSIGNMENT_PARAMS store_assignment_params;
        GET_ASSIGNMENT_PARAMS get_assignment_params;
#endif /* ENABLE_SIDELOADING  */
    }params;
} MDI_CLIENT_REQUEST;

/*****************************************************************************\
  Types for Event manager pipe messages
\*****************************************************************************/

typedef enum {
    MDI_EVENT_MSG_TYPE_UNDEFINED,

    MDI_EVENT_MSG_TYPE_CLIENT_REQUEST,
    MDI_EVENT_MSG_TYPE_CLIENT_RESPONSE,
    MDI_EVENT_MSG_TYPE_NFY_PMT_DATA,
    MDI_EVENT_MSG_TYPE_NFY_RANGE,
    MDI_EVENT_MSG_TYPE_NFY_RECORD_ERROR,
    MDI_EVENT_MSG_TYPE_NFY_PLAY_ERROR,
    MDI_EVENT_MSG_TYPE_NFY_CUT,
    MDI_EVENT_MSG_TYPE_NFY_REC_START,
    MDI_EVENT_MSG_TYPE_NFY_REC_STOP,
#ifdef ENABLE_BDL
    MDI_EVENT_MSG_TYPE_NFY_BDL_REC_START,
    MDI_EVENT_MSG_TYPE_NFY_BDL_REC_STOP,
    MDI_EVENT_MSG_TYPE_NFY_CNP_ARRIVED,
#endif /* ENABLE_BDL */
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
    MDI_EVENT_MSG_TYPE_NFY_LIVE_TO_NET_START,
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
    MDI_EVENT_MSG_TYPE_LAST
} MDI_EVENT_MSG_TYPE;


typedef struct _MDI_NFY_PMT
{
    META_CONTEXT        contextHandle;
    int                 dataLength;
    META_PACKET_NUM     startPacketNumber;
} MDI_NFY_PMT;

typedef struct _MDI_NFY_RANGE
{
    META_CONTEXT            contextHandle;
    META_PACKET_NUM         startPacketNumber;
    META_PACKET_NUM         endPacketNumber;
    META_PACKET_NUM         currentPacketNumber;
    META_TIME               currentTime;
} MDI_NFY_RANGE;

typedef struct _MDI_NFY_CUT
{
    META_CONTEXT         contextHandle;
    META_PACKET_NUM      cutPacketNumber;
    META_TIME            cutTime;
} MDI_NFY_CUT;

typedef struct _MDI_NFY_ERROR
{
    META_CONTEXT        contextHandle;
    META_ERROR_TYPE     errorType;
    MS_META_STATUS      ms_meta_error;
    META_PACKET_NUM     packetNumber;
    META_TIME           time;
} MDI_NFY_ERROR;

typedef struct _MDI_CLIENT_RESPONSE
{
    void                            *user_data;
    MDI_SERVER_OperationComplete    callback_func;
    MDI_SERVER_INFO                 info;
} MDI_CLIENT_RESPONSE;

typedef struct _MDI_NFY_REC_START
{
    META_CONTEXT        contextHandle;
} MDI_NFY_REC_START;

#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
typedef struct _MDI_NFY_LIVE_TO_NET_START
{
    META_CONTEXT        contextHandle;
} MDI_NFY_LIVE_TO_NET_START;
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
typedef struct _MDI_NFY_REC_STOP
{
    META_CONTEXT        contextHandle;
} MDI_NFY_REC_STOP;

#ifdef ENABLE_BDL
typedef struct _MDI_NFY_BDL_REC_START
{
    CNPMON_HANDLE contextHandle;
	XCONNECTION   xcon;
} MDI_NFY_BDL_REC_START;

typedef struct _MDI_NFY_BDL_REC_STOP
{
    CNPMON_HANDLE contextHandle;
	XCONNECTION   xcon;
} MDI_NFY_BDL_REC_STOP;

typedef struct _MDI_NFY_CNP_ARRIVED
{
	XI64 packet_number;
	XCONNECTION xcon;
} MDI_NFY_CNP_ARRIVED;
#endif /* ENABLE_BDL */

typedef struct _MDI_EVENT_MSG
{
    MDI_EVENT_MSG_TYPE type;
    int                payload_size;
    union
    {
	MDI_CLIENT_RESPONSE response;
        MDI_CLIENT_REQUEST  request;
        MDI_NFY_CUT         nfy_cut;
        MDI_NFY_ERROR       nfy_error;
        MDI_NFY_RANGE       nfy_range;
        MDI_NFY_PMT         nfy_pmt;
	MDI_NFY_REC_START   nfy_rec_start;
	MDI_NFY_REC_STOP    nfy_rec_stop;	
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
		MDI_NFY_LIVE_TO_NET_START nfy_live_to_net_start;
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
#ifdef ENABLE_BDL
	MDI_NFY_BDL_REC_START nfy_bdl_rec_start;
	MDI_NFY_BDL_REC_STOP  nfy_bdl_rec_stop;
	MDI_NFY_CNP_ARRIVED   nfy_cnp_arrived;
#endif /* ENABLE_BDL */
    }data;
} MDI_EVENT_MSG;


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MDI_SERVER_FILE_ID, "MDISERVER");

/*****************************************************************************\
  \Variables
\*****************************************************************************/


/* file descriptors for sending messages to background thread*/
static int MdiServerPipeReadFd = -1;
static int MdiServerPipeWriteFd = -1;

/* semaphore used to protect the writes to the event mgr's pipe */
static void *MdiServerPipeWriteSem = XNULL;

/* registered notification function */
static META_FN_PMT_NOTIFY          fn_pmt_notify[MAX_NUM_OF_CLIENT_FOR_PMT_UPDATE] ;
static META_FN_RANGE_NOTIFY        fn_range_notify;
static META_FN_CUT_NOTIFY          fn_cut_notify;
static META_FN_RECORD_START_NOTIFY fn_record_start_notify;
static META_FN_RECORD_STOP_NOTIFY  fn_record_stop_notify;

static MS_META_FN_ERROR_NOTIFY     fn_play_error_notify;
static MS_META_FN_ERROR_NOTIFY     fn_record_error_notify;

#ifdef ENABLE_BDL
static START_CNP_MONITORING_NFY	   fn_bdl_record_start_notify;
static STOP_CNP_MONITORING_NFY     fn_bdl_record_stop_notify;
static CNP_EVENT_NFY			   fn_cnp_arrived_notfy;
#endif /* ENABLE_BDL */

#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
static META_FN_RECORD_START_NOTIFY fn_livetonet_start_notify;
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/

/*****************************************************************************\
  \static Functions prototypes
\*****************************************************************************/
PRVFUNC void WriteMessageToMdiServerPipe(_in_ MDI_EVENT_MSG *p_msg,
					 _in_ int           payload_size,
					 _in_ const void    *p_payload);

PRVFUNC void *MdiServerThread(void *arg);

PRVFUNC META_CONTENT_ENCRYPTION_TYPE ConvertMSEncryptionType2MDI(MS_CONTENT_ENCRYPTION_TYPE contentEncryptionType);

PRVFUNC XBOOL HandleClientRequest(MDI_CLIENT_REQUEST *p_req);

PRVFUNC void HandleMetaDataCallback(MDI_EVENT_MSG *p_msg);

PRVFUNC void MDIServerEventMgrCallback(_in_ EVENTMGR_NFY_DATA event);

PRVFUNC void SendResponse (_in_  MDI_SERVER_OperationComplete	 callback_func,
			   _in_  void                            *user_data,
			   _in_  MDI_SERVER_INFO                 *p_info);

PRVFUNC void BuildReqHeader (_in_  MDI_CLIENT_REQUEST_TYPE	 type,
			     _in_  MDI_SERVER_OperationComplete  callback_func,
			     _in_  void                          *user_data,
			     _out_ MDI_CLIENT_REQUEST		 *req);

#if defined(LEGACY_MDI)

PRVFUNC void PmtNotifyCb  (META_CONTEXT		 contextHandle,
			   const void		*pPmtData,
			   int			 dataLength,
			   META_PACKET_NUM	 startPacketNumber);

PRVFUNC void RangeNotifyCb (META_CONTEXT		contextHandle,
			    META_PACKET_NUM	startPacketNumber,
			    META_PACKET_NUM	endPacketNumber,
			    META_PACKET_NUM	currentPacketNumber,
			    META_TIME		currentTime);

PRVFUNC void CutNotifyCb (META_CONTEXT		contextHandle,
			  META_PACKET_NUM	cutPacketNumber,
			  META_TIME		cutTime);

PRVFUNC void PlayErrorNotifyCb	(META_CONTEXT		contextHandle,
				 META_ERROR_TYPE	errorType,
				 META_STATUS		meta_error,
				 META_PACKET_NUM	packetNumber,
				 META_TIME		meta_time);

PRVFUNC void RecordErrorNotifyCb   (META_CONTEXT        contextHandle,
				    META_ERROR_TYPE     errorType,
				    META_STATUS         meta_error,
				    META_PACKET_NUM     packetNumber,
				    META_TIME           meta_time);
#endif

PRVFUNC void 	RecordStartNotifyCb (META_CONTEXT		contextHandle);

PRVFUNC void 	RecordStopNotifyCb   (META_CONTEXT		contextHandle);
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
PRVFUNC void LiveToNetStartNotifyCb (META_CONTEXT		contextHandle);
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/

#ifdef ENABLE_BDL
PRVFUNC void CNPMonStopNotifyCb(CNPMON_HANDLE cnpmonHandle,XCONNECTION xcon);
PRVFUNC void CNPMonStartNotifyCb(CNPMON_HANDLE cnpmonHandle,XCONNECTION xcon);
PRVFUNC void CNPMonEventCb(uint32_t xcon, XI64 packet_number);
#endif /* ENABLE_BDL */

#if defined(FUSION_MDI)
PRVFUNC MS_META_STATUS HandleSetNumberOfAddedBytes(
    _in_  META_CONTEXT                     meta_context,
    _in_  unsigned int                     packet_size,
    _in_  XI64                            *p_orig_end_byte,
    _in_  XI64                            *p_num_bytes_added);

PRVFUNC MS_META_STATUS HandleTruncateMdiToEndByte(
    _in_  META_CONTEXT                     meta_context,
    _in_  unsigned int                     packet_size,
    _in_  XI64                             end_byte,
    _out_ MDI_SERVER_TRUNCATE_END_BYTE_DATA *p_truncate_end_byte_data);

/* conversion function */
PRVFUNC void ConvertBytesToNumOfPackets(
    _in_  const XI64      *p_bytes,
    _in_  unsigned int     packet_size,
    _out_ META_PACKET_NUM *p_num_of_packets);

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
PRVFUNC MS_STATUS HandleCreateDRMIndex(
    _in_ XCONNECTION         xconn,
    _in_ uint8_t             *p_index_name,
    _out_ MDI_INDEXER_HANDLE *p_handle);

PRVFUNC MS_STATUS HandleOpenDRMIndex(
    _in_ XCONNECTION         xconn,
    _in_ uint8_t             *p_index_name,
    _out_ MDI_INDEXER_HANDLE *p_handle);

PRVFUNC MS_STATUS HandleStoreDRMIndexByPacket(
    _in_ MDI_INDEXER_HANDLE 	 index_handle,
    _in_ uint32_t                data_length,
    _in_ const uint8_t       	*p_data,
    _in_ XI64 			 packet_number);

PRVFUNC MS_STATUS HandleGetFirstDRMIndex(
    _in_ MDI_INDEXER_HANDLE 	 index_handle,
    _in_ uint32_t                data_length,
    _in_ uint8_t       		*p_data,
    _out_ uint32_t              *p_actual_data_length);

PUBFUNC MS_STATUS HandleGetNextAndPrevDRMLicense(
    _in_  MDI_INDEXER_HANDLE              	indexer_handle,
    _in_  DRM_LICENSE_QUERY_PARAMS        	query_next,
    _in_  DRM_LICENSE_QUERY_PARAMS        	query_prev,
    _out_ MDI_SERVER_GET_NEXT_PREV_DRM_LICENSE 	*out_license_count);

PRVFUNC MS_STATUS HandleCloseDRMIndex(
    _in_ MDI_INDEXER_HANDLE index_handle);

PRVFUNC MS_STATUS HandleRegisterLicenseListener(
    _in_ MDI_INDEXER_HANDLE                     index_handle,
    _in_ MSM_INDEXER_ASSIGNMENT_LISTENER        license_listener,
    _in_  MSM_INDEXER_USER_COOKIE               cookie);

PRVFUNC MS_STATUS HandleUnRegisterLicenseListener(
    _in_ MDI_INDEXER_HANDLE 			index_handle);

#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA*/
#endif /*FUSION_MDI*/

#if defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)

PRVFUNC MS_META_STATUS HandleCreateDRMIndex(
	_in_ META_CONTEXT         meta_context);

PRVFUNC MS_META_STATUS HandleOpenDRMIndex(
	_in_ META_CONTEXT         meta_context);

PRVFUNC MS_META_STATUS HandleStoreDRMIndexByPacket(
	_in_ META_CONTEXT 	 meta_context,
	_in_ uint32_t                data_length,
	_in_ const uint8_t       	*p_data,
	_in_ XI64			 packet_number);

PRVFUNC MS_META_STATUS HandleGetFirstDRMIndex(
	_in_ META_CONTEXT 	 meta_context,
	_in_ uint32_t                data_length,
	_in_ uint8_t       		*p_data,
	_out_ uint32_t              *p_actual_data_length);

PUBFUNC MS_META_STATUS HandleGetNextAndPrevDRMLicense(
	_in_  META_CONTEXT                    meta_context,
	_in_  DRM_LICENSE_QUERY_PARAMS              query_next,
	_in_  DRM_LICENSE_QUERY_PARAMS              query_prev,
	_out_ MDI_SERVER_GET_NEXT_PREV_DRM_LICENSE  *out_license_count);

PRVFUNC MS_META_STATUS HandleCloseDRMIndex(
	_in_ META_CONTEXT meta_context);

PRVFUNC MS_META_STATUS HandleRegisterLicenseListener(
	_in_ META_CONTEXT 			meta_context,
	_in_ SUBLICENSE_ASSIGNMENT_LISTENER    	license_listener,
	_in_  MSM_INDEXER_USER_COOKIE            	cookie);

PRVFUNC MS_META_STATUS HandleUnRegisterLicenseListener(
	_in_ META_CONTEXT 			meta_context);

#endif

#ifdef ENABLE_SIDELOADING 
PRVFUNC MS_META_STATUS HandleStoreAssignment(
    _in_ MDI_INDEXER_HANDLE             index_handle,
    _in_ MDI_SERVER_DATA_ASSIGNMENT    *p_data_assignment);

PRVFUNC MS_META_STATUS HandleGetAssignmentsFromPacket(
    _in_ MDI_INDEXER_HANDLE 	         index_handle,
    _in_ XI64 			                 packet_number,
    _in_ uint32_t                        assignments_mask,
    _in_ XULONG                          num_assignments_to_read,
    _out_ MDI_SERVER_DATA_ASSIGNMENT    *p_data_assignments_array,
    _out_ XULONG                        *p_num_returned_assignments);
#endif /* ENABLE_SIDELOADING  */

PRVFUNC void HandleTerm(void);

PRVFUNC MS_META_STATUS Convert2MsMetaStatus(_in_ META_STATUS meta_status);

PRVFUNC const char *MdiRequestTypeToString(
    _in_ MDI_CLIENT_REQUEST_TYPE req_type);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS MDI_SERVER_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_Init");

#ifdef USE_RANGE_SIMULATOR /* for testing security filter */
    RANGE_SIMULATOR_Init();
#endif /* USE_RANGE_SIMULATOR */
    
    /* Create this semaphore locked so we can block at the end of the init */
    MS_PORT_CreateSemaphore(&MdiServerPipeWriteSem, 0); /* locked */
           
#if !defined(FUSION_MDI)
    /*
      In Fusion MDI, we do not register for these notifications
    */
    MetaRegPlayPmtNotify(PmtNotifyCb);
    MetaRegPlayRangeNotify(RangeNotifyCb);
    MetaRegPlayCutNotify(CutNotifyCb);
    MetaRegRecordErrorNotify(RecordErrorNotifyCb);    
    MetaRegPlayErrorNotify(PlayErrorNotifyCb); 
    MetaRegRecordStartNotify(RecordStartNotifyCb);
    MetaRegRecordStopNotify(RecordStopNotifyCb);
#endif

#ifdef ENABLE_BDL
    CNPMON_RegCnpEventNotify(CNPMonEventCb);
#if !defined(FUSION_MDI)
	/*
      In Fusion MDI, we do not register for these notifications
	  since stop and start cnp monitoring are sync
    */
    CNPMON_RegCnpStartMonitoringNotify(CNPMonStartNotifyCb);
    CNPMON_RegCnpStopMonitoringNotify(CNPMonStopNotifyCb);
#endif /* !defined(FUSION_MDI) */
#endif /* ENABLE_BDL */

    /* Create the MDI SERVER Thread */
    /* TODO: Switch to message queue instead of pipes */
    MS_PORT_CreateThread(
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_MDI_WT),
	MdiServerThread,
	E_MS_PORT_THREAD_TYPE_MDI_WT,
	XFALSE, /* always create a msg_q */
	XNULL);

    /* pipe to use with to send messages to the mdi server worker thread.
       NOTE: Pipes are created AFTER thread creation in order to support non 
       posix porting that is using the thread's message queue as the pipes 
    */
    MS_PORT_PipeCreate(&MdiServerPipeReadFd, &MdiServerPipeWriteFd);   
                                            
    /* wait until MDI server fires up */
    MS_PORT_ReleaseSemaphore(MdiServerPipeWriteSem);

    XDEBUG_TRACE3_0("mdi_server initiated");
    
    /* this call will block until thread is up */
    INITERM_ThreadCreated("mdi_server_thread");

    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_Term");
    
    MDI_EVENT_MSG      msg;
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;    
    msg.data.request.type = E_REQ_TYPE_TERMINATE_SERVER;
    
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);

    XDEBUG_TRACE3_0("mdi_server terminate requested");
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenRecordSession(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,

    _in_   META_FILE_DIR				directoryHandle,
    _in_   XCONNECTION					connectionHandle,
    _in_   META_PACKET_NUM				appendOffset,
    _in_   MS_CONTENT_ENCRYPTION_TYPE			contentEncryptionType,
    _in_   META_TIME					cycleTime)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_OPEN_RECORD_SESSION, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);
    
    msg.data.request.params.start_params.directoryHandle = directoryHandle;	
    msg.data.request.params.start_params.connectionHandle= connectionHandle;
    msg.data.request.params.start_params.appendOffset = appendOffset;
    msg.data.request.params.start_params.cycleTime = cycleTime;
    msg.data.request.params.start_params.contentEncryptionType = contentEncryptionType;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

#ifdef ENABLE_BDL
/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenChunkStat(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,
    _in_   char *					directory)
{
    MDI_EVENT_MSG      msg;

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_OPEN_CHUNKSTAT,
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.chunkstat_open_params.directory=directory;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_CloseChunkStat(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,
    _in_   CHUNKSTAT_HANDLE				chunkstatHandle)
{
    MDI_EVENT_MSG      msg;

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_CLOSE_CHUNKSTAT,
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.chunkstat_close_params.handle = chunkstatHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenCNPMonitor(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,
    _in_   XCONNECTION					connectionHandle)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_OPEN_CNP_MONITOR, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);
    
    msg.data.request.params.start_params.connectionHandle= connectionHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
#endif /* ENABLE_BDL */

/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenPlaybackSession(
    _in_   MDI_SERVER_OperationComplete	callback_func,
    _in_   void				*user_data,
    _in_   META_FILE_DIR		 directoryHandle,
    _in_   MS_CONTENT_ENCRYPTION_TYPE 	contentEncryptionType,
    _in_   XCONNECTION			 connectionHandle)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

#ifdef USE_RANGE_SIMULATOR /* for testing security filter */
    /* for more than one playback parameters should be passed */
    RANGE_SIMULATOR_MetaStartPlayback();
#endif /* USE_RANGE_SIMULATOR */


    BuildReqHeader(E_REQ_TYPE_OPEN_PLAYBACK_SESSION, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);
    
    msg.data.request.params.start_params.directoryHandle = directoryHandle;	
    msg.data.request.params.start_params.connectionHandle= connectionHandle;
	msg.data.request.params.start_params.contentEncryptionType = contentEncryptionType;
	

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
#ifdef ENABLE_SIDELOADING
/*===========================================================================*/

PUBFUNC void MDI_SERVER_OpenTranscodeToDiskSession(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,

    _in_   META_FILE_DIR				directoryHandle,
    _in_   XCONNECTION					connectionHandle,
    _in_   META_PACKET_NUM				appendOffset)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_OPEN_TRANSCODE_TO_DISK_SESSION, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);
    
    msg.data.request.params.start_params.directoryHandle = directoryHandle;	
    msg.data.request.params.start_params.connectionHandle= connectionHandle;
    msg.data.request.params.start_params.appendOffset = appendOffset;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
#endif /* ENABLE_SIDELOADING */

/*===========================================================================*/

PUBFUNC void MDI_SERVER_SetNumberOfAddedBytes(
    _in_    MDI_SERVER_OperationComplete        callback_func,
    _in_    void                               *user_data,
    _in_    XCONNECTION                         xconnection,
    _in_    unsigned int                        packet_size,
    _in_    XI64         			orig_last_byte,
    _in_    XI64        			num_bytes_added)
{
    XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_SetNumberOfAddedBytes");
    MDI_EVENT_MSG      msg;

    XDEBUG_TRACE3_0("IN");

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_SET_NUMBER_OF_ADDED_BYTES, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context = 0;	

    msg.data.request.params.set_added_bytes_params.xconnection = 
	xconnection;
    msg.data.request.params.set_added_bytes_params.packet_size = 
	packet_size;
    msg.data.request.params.set_added_bytes_params.orig_last_byte = 
	orig_last_byte;
    msg.data.request.params.set_added_bytes_params.num_bytes_added = 
	num_bytes_added;

    WriteMessageToMdiServerPipe(&msg, 0, NULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_TruncateMdiToEndByte(
    _in_    MDI_SERVER_OperationComplete        callback_func,
    _in_    void                               *user_data,
    _in_    XCONNECTION                         xconnection,
    _in_    unsigned int                        packet_size,
    _in_    XI64			        end_byte)
{
    XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_TruncateMdiToEndByte");
    MDI_EVENT_MSG      msg;

    XDEBUG_TRACE3_0("IN");
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_TRUNCATE_TO_END_BYTE, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context = 0;	

    msg.data.request.params.truncate_end_params.xconnection = 
	xconnection;
    msg.data.request.params.truncate_end_params.packet_size =
	packet_size;
    msg.data.request.params.truncate_end_params.end_byte = 
	end_byte;

    WriteMessageToMdiServerPipe(&msg, 0, NULL);
    return;
}

/*===========================================================================*/
PUBFUNC MS_META_STATUS MDI_SERVER_SyncTruncateMdiToEndByte(
    _in_    META_CONTEXT                        meta_context,
    _in_    unsigned int                        packet_size,
    _in_    XI64			        end_byte,
    _out_   MDI_SERVER_TRUNCATE_END_BYTE_DATA   *p_truncate_end_byte_data)
{
    XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_SyncTruncateMdiToEndPacket");
    MS_ASSERT(p_truncate_end_byte_data != NULL);

    /* @todo create new file (mdi_utils) with mdi services, that both
       mdi_server and truncate will call, instead of this redundant func */

    XDEBUG_TRACE1_3("meta_context=%d, end_byte=[%ld, %lu].",
		    meta_context,
		    XI64Hi(&end_byte),
		    XI64Low(&end_byte));

#if defined(FUSION_MDI)
    return HandleTruncateMdiToEndByte(meta_context,
				      packet_size,
				      end_byte,
				      p_truncate_end_byte_data);
#else /* LEGACY_MDI */
    /* At legacy MDI, the truncate API doesn't exist. */
    XDEBUG_TRACE1_0("Legacy MDI does not support truncate API, "
                    "return suceess.");
    return MS_META_SUCCESS;
#endif /* MDI API */
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaSavePmtData	(							
    _in_	MDI_SERVER_OperationComplete	callback_func,
    _in_	void				*user_data,
    
    _in_	META_CONTEXT			contextHandle,
    _in_        const void			*pPmtData,
    _in_        int				dataLength,
    _in_        META_PACKET_NUM			startPacketNumber)
{
    XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_MetaSavePmtData");

    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    MS_ASSERT(dataLength <= MAX_PMT_SIZE);

    BuildReqHeader(E_REQ_TYPE_META_SAVE_PMT_DATA, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context              	         = contextHandle;	
    msg.data.request.params.pmt_data_params.pPmtData          = pPmtData;
    msg.data.request.params.pmt_data_params.dataLength        = dataLength;
    msg.data.request.params.pmt_data_params.startPacketNumber = startPacketNumber;

    /* we do not need to send the pmt data itself in the pipe, it is kept as
       a static variable in ms.c */
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaSetPlaybackPacketNumber	(
    _in_	MDI_SERVER_OperationComplete	callback_func,
    _in_	void				*user_data,

    _in_	META_CONTEXT			contextHandle,
    _in_	META_PACKET_NUM			packetNumber)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_SET_PLAYBACK_PACKET_NUMBER, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                      = contextHandle;	
    msg.data.request.params.packet_params.packetNumber = packetNumber;
    
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaConvertPacketToTime_MsPacketCount	(
    _in_	MDI_SERVER_OperationComplete	callback_func,
    _in_	void				*user_data,

    _in_	META_CONTEXT			contextHandle,
    _in_	META_PACKET_NUM                 packetNumber)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_CONVERT_PACKET_TO_TIME, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                            = contextHandle;    
    msg.data.request.params.packet_params.packetNumber       = packetNumber;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaConvertPtsToPacketAndTime(
    _in_	MDI_SERVER_OperationComplete	 callback_func,
    _in_	void				*user_data,
    _in_	META_CONTEXT			 contextHandle,
    _in_        XI64                             pts,
    _in_        MS_META_PLAYBACK_ORIGIN		 origin,
    _in_        XBOOL                            isTimeSet,
    _in_        META_TIME			 timeOffset,
    _in_        META_PACKET_NUM 		 packetOffset,
    _in_        XBOOL 				 isSearchForward,
    _in_        XULONG 			 	 maxSearchLength)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_CONVERT_PTS_TO_PACKET_AND_TIME, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                      = contextHandle;    
    msg.data.request.params.pts_params.pts             = pts;
    msg.data.request.params.pts_params.origin          = origin;
    msg.data.request.params.pts_params.isTimeSet       = isTimeSet;
    msg.data.request.params.pts_params.timeOffset      = timeOffset;
    msg.data.request.params.pts_params.packetOffset    = packetOffset;
    msg.data.request.params.pts_params.isSearchForward = isSearchForward;
    msg.data.request.params.pts_params.maxSearchLength = maxSearchLength;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaMstConvertTime(
    _in_    MDI_SERVER_OperationComplete    callback_func,
    _in_    void                            *user_data,

    _in_    META_CONTEXT                    contextHandle,
    _in_    int                             timeOrigin,
    _in_    META_TIME                       timeOffset)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_CONVERT_TIME, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                               = contextHandle;
    msg.data.request.params.time_packet_params.timeOrigin       = timeOrigin;   
    msg.data.request.params.time_packet_params.timeOffset       = timeOffset;       

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}


/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaGetEdgesAndRangeTimeAndPacket(
    _in_    MDI_SERVER_OperationComplete    callback_func,
    _in_    void                            *user_data,
    _in_    META_CONTEXT                    contextHandle,
    _in_    int                             rangeTimeOrigin,
    _in_    META_TIME                       rangeStartTimeOffset,
    _in_    META_TIME                       rangeEndTimeOffset)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_GET_EDGES_AND_RANGE_TIME_PACKETS, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                               = contextHandle;
    msg.data.request.params.range_time_params.time_origin = rangeTimeOrigin;
    msg.data.request.params.range_time_params.start_time_offset = rangeStartTimeOffset;
    msg.data.request.params.range_time_params.end_time_offset = rangeEndTimeOffset;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaMstConvertTimeArray(
    _in_    MDI_SERVER_OperationComplete    callback_func,
    _in_    void                            *user_data,

    _in_    META_CONTEXT                    contextHandle,
    _in_    int                             timeOrigin,
    _in_    unsigned int		    requestedTimeEntriesCount,
    _in_    META_TIME                       *pEntriesArray,
    _out_   unsigned int                    *pReturnedEntriesCount,
    _out_   META_TIME                       *pNewTimeEntriesArray,
    _out_   META_PACKET_NUM                 *pNewPacketEntriesArray)
{
    MDI_EVENT_MSG      msg;

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_CONVERT_TIME_ARRAY, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context = contextHandle;    
    msg.data.request.params.time_packet_array_params.timeOrigin = timeOrigin; 
    msg.data.request.params.time_packet_array_params.requestedTimeEntriesCount =
	requestedTimeEntriesCount; 
    msg.data.request.params.time_packet_array_params.pTimeOffsetsArray = 
	pEntriesArray;       
    msg.data.request.params.time_packet_array_params.pReturnedEntriesCount = 
	pReturnedEntriesCount;
    msg.data.request.params.time_packet_array_params.pNewTimeEntriesArray = 
	pNewTimeEntriesArray;
    msg.data.request.params.time_packet_array_params.pNewPacketEntriesArray = 
	pNewPacketEntriesArray;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaConvertBlockByEndTime(
    _in_	MDI_SERVER_OperationComplete	         callback_func,
    _in_	void					 *user_data,

    _in_	META_CONTEXT			         contextHandle,
    _in_	int				         timeOrigin,
    _in_	META_TIME			         block_end_time,
    _in_        unsigned int                             block_size_in_packets,
    _in_        XI64                                     max_block_time)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_CONVERT_BLOCK_BY_END_TIME,
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context           = contextHandle;
    msg.data.request.params.block_by_end_time_params.
	timeOrigin = timeOrigin;   
    msg.data.request.params.block_by_end_time_params.
	block_end_time = block_end_time;    
    msg.data.request.params.block_by_end_time_params.
	block_size_in_packets = block_size_in_packets;
    msg.data.request.params.block_by_end_time_params.
	max_block_time = max_block_time;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
    
}


/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaSetPlaybackTime (
    _in_ MDI_SERVER_OperationComplete	        callback_func,
    _in_    void				*user_data,
    
    _in_    META_CONTEXT			contextHandle,
    _in_    int					timeOrigin,
    _in_    META_TIME				timeOffset)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_SET_PLAYBACK_TIME, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                            = contextHandle;    
    msg.data.request.params.time_packet_params.timeOrigin    = timeOrigin;	
    msg.data.request.params.time_packet_params.timeOffset    = timeOffset;	

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRequestPlaybackRange	(	 
    _in_     MDI_SERVER_OperationComplete	callback_func,
    _in_     void				*user_data,

    _in_     META_CONTEXT			contextHandle,
    _in_     META_PACKET_NUM		        rangeStart,
    _in_     META_PACKET_NUM		        rangeLength)
{
    XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_MetaRequestPlaybackRange");
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_REQUEST_PLAYBACK_RANGE, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                        = contextHandle;    
    msg.data.request.params.range_params.rangeStart	 = rangeStart;	
    msg.data.request.params.range_params.rangeLength	 = rangeLength;	

    XDEBUG_TRACE2_5("MDI_SERVER_MetaRequestPlaybackRange(context=%lu, "
		    "rangeStart=(%ld, %lu), "
		    "rangeLength=(%ld, %lu))",
		    msg.data.request.meta_context,
		    XI64Hi(&msg.data.request.params.range_params.rangeStart),
		    XI64Low(&msg.data.request.params.range_params.rangeStart),
		    XI64Hi(&msg.data.request.params.range_params.rangeLength),
		    XI64Low(&msg.data.request.params.range_params.rangeLength));

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}



/*===========================================================================*/
PUBFUNC void  MDI_SERVER_GetStreamBitRate(
    _in_	MDI_SERVER_OperationComplete	 callback_func,
    _in_	void				*user_data,
    _in_        META_CONTEXT			 contextHandle)
{
    MDI_EVENT_MSG      	msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_REPORT_STREAM_BITRATE, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);
    
    msg.data.request.meta_context = contextHandle;    

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
    
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaReportPlaybackSpeed	(
    _in_  MDI_SERVER_OperationComplete	        callback_func,
    _in_  void					*user_data,

    _in_  META_CONTEXT			        contextHandle,
    _in_  int					playbackSpeed)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_REPORT_PLAYBACK_SPEED, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);
    
    msg.data.request.meta_context                         = contextHandle;    
    msg.data.request.params.speed_params.playbackSpeed	  = playbackSpeed;	

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaGetNextEntriesByType	(
    _in_     MDI_SERVER_OperationComplete	callback_func,
    _in_     void				*user_data,
                                         
    _in_     META_CONTEXT                        contextHandle,
    _in_     unsigned int			 requestedEntryCount,
    _in_     META_ENTRY_TYPE		         type,
    _in_     META_CONDITION                      condition,
    _in_     int                                 timeOrigin,
    _in_     META_TIME                           timeOffset,
    _out_    META_ENTRY			         *pEntryArray,
    _out_    unsigned int		         *pReturnedEntryCount)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_GET_NEXT_ENTRIES, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context = contextHandle;    
    msg.data.request.params.entries_params.type = type;
    msg.data.request.params.entries_params.condition = condition;
    msg.data.request.params.entries_params.timeOrigin = timeOrigin;
    msg.data.request.params.entries_params.timeOffset = timeOffset;
    msg.data.request.params.entries_params.requestedEntryCountForward = 
	requestedEntryCount;
    msg.data.request.params.entries_params.pEntryArrayForward = 
	pEntryArray;
    msg.data.request.params.entries_params.pReturnedEntryCountForward = 
	pReturnedEntryCount;
    msg.data.request.params.entries_params.requestedEntryCountBackward = 0;
    msg.data.request.params.entries_params.pEntryArrayForward = NULL;
    msg.data.request.params.entries_params.pReturnedEntryCountForward = NULL;
    
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaGetPreviousEntriesByType	(
    _in_     MDI_SERVER_OperationComplete  callback_func,
    _in_     void                          *user_data,
                                         
    _in_     META_CONTEXT                  contextHandle,
    _in_     unsigned int                  requestedEntryCount,
    _in_     META_ENTRY_TYPE               type,
    _in_     META_CONDITION                condition,
    _in_     int                           timeOrigin,
    _in_     META_TIME                     timeOffset,
    _out_    META_ENTRY                    *pEntryArray,
    _out_    unsigned int                  *pReturnedEntryCount)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_GET_PREVIOUS_ENTRIES, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);
    
    msg.data.request.meta_context = contextHandle;    
    msg.data.request.params.entries_params.type = type;
    msg.data.request.params.entries_params.condition = condition;
    msg.data.request.params.entries_params.timeOrigin = timeOrigin;
    msg.data.request.params.entries_params.timeOffset = timeOffset;
    msg.data.request.params.entries_params.requestedEntryCountForward = 0;
    msg.data.request.params.entries_params.pEntryArrayForward = NULL;
    msg.data.request.params.entries_params.pReturnedEntryCountForward = NULL;
    msg.data.request.params.entries_params.requestedEntryCountBackward = 
	requestedEntryCount;
    msg.data.request.params.entries_params.pEntryArrayForward = 
	pEntryArray;
    msg.data.request.params.entries_params.pReturnedEntryCountForward = 
	pReturnedEntryCount;
    
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}


/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaGetEntriesByTypeInBothDirections (
    _in_  MDI_SERVER_OperationComplete	 callback_func,
    _in_  void				*user_data,
    _out_  META_CONTEXT           	 contextHandle,
    _in_  META_ENTRY_TYPE	 	 type,
    _in_  META_CONDITION         	 condition,
    _in_  int                    	 timeOrigin,
    _in_  META_TIME              	 timeOffset,
    _in_  unsigned int		 	 num_entries_forward,
    _in_  META_ENTRY			*p_entries_array_forward,
    _in_  unsigned int		 	 num_entries_backward,
    _in_  META_ENTRY			*p_entries_array_backward,
    _in_  unsigned int			*p_returned_entries_forward,
    _in_  unsigned int			*p_returned_entries_backward)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_META_GET_NEXT_AND_PREVIOUS_ENTRIES, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);
    
    msg.data.request.meta_context = contextHandle;    
    msg.data.request.params.entries_params.type = type;
    msg.data.request.params.entries_params.condition = condition;
    msg.data.request.params.entries_params.timeOrigin = timeOrigin;
    msg.data.request.params.entries_params.timeOffset = timeOffset;
    msg.data.request.params.entries_params.requestedEntryCountForward = 
	num_entries_forward;
    msg.data.request.params.entries_params.pEntryArrayForward = 
	p_entries_array_forward;
    msg.data.request.params.entries_params.pReturnedEntryCountForward = 
	p_returned_entries_forward;
    msg.data.request.params.entries_params.requestedEntryCountBackward = 
	num_entries_backward;
    msg.data.request.params.entries_params.pEntryArrayBackward = 
	p_entries_array_backward;
    msg.data.request.params.entries_params.pReturnedEntryCountBackward = 
	p_returned_entries_backward;
    
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_ClosePlaybackSession	(
    _in_    MDI_SERVER_OperationComplete	callback_func,
    _in_    void				*user_data,
    _in_    META_CONTEXT			contextHandle)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_CLOSE_PLAYBACK_SESSION, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context = contextHandle;    

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

#ifdef ENABLE_BDL
/*===========================================================================*/
PUBFUNC void MDI_SERVER_CloseCNPMonitor	(
    _in_    MDI_SERVER_OperationComplete	callback_func,
    _in_    void				*user_data,
    _in_    CNPMON_HANDLE                       contextHandle)
{
    MDI_EVENT_MSG      msg;

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_CLOSE_CNP_MONITOR,
		   callback_func,
		   user_data,
		   &msg.data.request);

    msg.data.request.cnp_context                            = contextHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
#endif /* ENABLE_BDL */

/*===========================================================================*/
PUBFUNC void MDI_SERVER_CloseRecordSession	(
    _in_    MDI_SERVER_OperationComplete	callback_func,
    _in_    void				*user_data,

    _in_    META_CONTEXT			contextHandle)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_CLOSE_RECORD_SESSION, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                            = contextHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
#ifdef ENABLE_SIDELOADING
/*===========================================================================*/
PUBFUNC void MDI_SERVER_CloseTranscodeToDiskSession	(
    _in_    MDI_SERVER_OperationComplete	callback_func,
    _in_    void				*user_data,

    _in_    META_CONTEXT			contextHandle)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_CLOSE_TRANSCODE_TO_DISK_SESSION, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                            = contextHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/

PUBFUNC void MDI_SERVER_SaveEntryForTranscodeToDisk	(
    _in_    MDI_SERVER_OperationComplete	callback_func,
    _in_    void				*user_data,

    _in_    META_CONTEXT			contextHandle,
    _in_    META_TIME                           timeOffset,
    _in_    META_PACKET_NUM                     packetNumber,
    _in_    META_ENTRY_TYPE                     type,
    _in_    XULONG                              frameLength,
    _in_    XBOOL                               isLast)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_SAVE_ENTRY_TRANSCODE_TO_DISK, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context                            = contextHandle;
    msg.data.request.params.record_entry_params.timeOffset   = timeOffset;	
    msg.data.request.params.record_entry_params.packetNumber = packetNumber;
    msg.data.request.params.record_entry_params.type         = type;
    msg.data.request.params.record_entry_params.frameLength  = frameLength;
    msg.data.request.params.record_entry_params.isLast       = isLast;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
#endif /* ENABLE_SIDELOADING */
/*===========================================================================*/
PUBFUNC void MDI_SERVER_GetStreamInfo(
    _in_    MDI_SERVER_OperationComplete            callback_func,
    _in_    void                                    *user_data,

    _in_   META_FILE_DIR directoryHandle) 
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_META_GET_STREAM_INFO, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.stream_info_params.directoryHandle = directoryHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
/*===========================================================================*/


/** 
 * @brief on record which joins live connection , RASP was already opened. 
 *        a sync mechanims is required to start recording from the same packet. 
 *        MS suggests a packet to start with , MDI will determine the next packet (if the 
 *        suggested packet was already rasped..
 * @param user_data  cookie. 
 * @param callback_func callback to return to.
 * @param context_handle MDI context.
 * @param p_suggested_packet  MS first possible packet to start with
 * @param packet_skip_interval if the above is not possible , this is the inteval
 * 
 * @return MDI status.
 * 
 * @temporal asynchronous, long 
 */
PUBFUNC void MDI_SERVER_CoordinateFirstAvailablePacket(
    _in_   void                         *user_data,
    _in_   MDI_SERVER_OperationComplete  callback_func,
    _in_   META_CONTEXT         	 context_handle,
    _in_   META_PACKET_NUM     		*p_suggested_packet,
    _in_   XULONG               	 packet_skip_interval)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_COORDINATE_FIRST_PACKET, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);
    msg.data.request.params.coordinate_first_packet.p_suggested_packet = 
	p_suggested_packet; 
    msg.data.request.params.coordinate_first_packet.skip_interval = 
	packet_skip_interval;
    msg.data.request.meta_context = context_handle;
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;

}

/** 
 * @brief On record which joins live, RASP & REMUX stays open while record is stopped
 *        A sync mechanisem is resuired to finished the recording at the same packet
          MS ask MDI to stop recording event from the RASP, and in the callback function MDI will let us know 
	  what is last packet it rasped and MS will write till it to the disk. 
 * @pre 
 * 
 * @param callback_func callback func in the filter to get back to (note the callback will return to filter on MDI conext)
 * @param context_handle MDI context
 * 
 * @temporal asynchronous, immediate/long 
 * @sa WP1386 sharing
 */
PUBFUNC void MDI_SERVER_CoordinateLastRecordedPacket (
    _in_ MS_META_FN_STOP_PACKET_NOTIFY 	stop_rec_packet_notify,
    _in_ META_CONTEXT         	 	context_handle)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    msg.data.request.type = E_REQ_TYPE_COORDINATE_LAST_PACKET;
    msg.data.request.meta_context = context_handle;

    msg.data.request.params.coordinate_last_packet.stop_rec_packet_notify = stop_rec_packet_notify;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}


/*===========================================================================*/
PUBFUNC  void  MDI_SERVER_MetaCoordinatePmtInsertionPacket(
    _in_    MDI_SERVER_OperationComplete         callback_func,
    _in_    void                                *user_data,
    _in_    META_CONTEXT         		 meta_context,
    _in_    XI64		 		 suggested_packet64,
    _in_    XULONG               		 packet_jump_interval,    
    _in_    XULONG               		 pmt_blob_size)
    
{
    XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_MetaCoordinatePmtInsertionPacket");
    
    MDI_EVENT_MSG      msg;

    XDEBUG_TRACE3_0("in");

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_META_COORDINATE_PMT_INSERTION, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context              	         	 	  = meta_context;	
    msg.data.request.params.pmt_insertion_params.packet_jump_interval     = packet_jump_interval;
    msg.data.request.params.pmt_insertion_params.pmt_blob_size 		  = pmt_blob_size;
    XI64Set(&msg.data.request.params.pmt_insertion_params.suggested_packet64,
	    &suggested_packet64);
	
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC MS_META_STATUS MDI_SERVER_Convert2MsMetaStatus(
    _in_ META_STATUS meta_status)
{
    return Convert2MsMetaStatus(meta_status);
}
/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegPlayPmtNotify (
    _in_ META_FN_PMT_NOTIFY         fnPmtNotify)
{
	XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_MetaRegPlayPmtNotify");
	static int num_of_pmt_client = 0;
	if(num_of_pmt_client < MAX_NUM_OF_CLIENT_FOR_PMT_UPDATE)
	{
    	fn_pmt_notify[num_of_pmt_client] = fnPmtNotify;
		num_of_pmt_client++;
	}
	else
	{		
		XDEBUG_WARN1_0("Number of client limit registering for PMT updates exceed..."); 
	}
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegPlayRangeNotify (
    _in_ META_FN_RANGE_NOTIFY       fnRangeNotify)
{
    fn_range_notify = fnRangeNotify;
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegPlayCutNotify (
    _in_ META_FN_CUT_NOTIFY         fnCutNotify)
{
    fn_cut_notify = fnCutNotify;
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegRecordErrorNotify (
    _in_ MS_META_FN_ERROR_NOTIFY       fnErrorNotify)
{
    fn_record_error_notify = fnErrorNotify;
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegPlayErrorNotify  (
    _in_ MS_META_FN_ERROR_NOTIFY       fnErrorNotify)
{
    fn_play_error_notify = fnErrorNotify;
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegRecordStartNotify (
    _in_ META_FN_RECORD_START_NOTIFY     fnRecordStartNotify)
{
    fn_record_start_notify = fnRecordStartNotify;
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegRecordStopNotify (
    _in_ META_FN_RECORD_STOP_NOTIFY     fnRecordStopNotify)
{
    fn_record_stop_notify = fnRecordStopNotify;
    return;
}

#ifdef ENABLE_BDL
/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegBDLRecordStartNotify (
    _in_ START_CNP_MONITORING_NFY     fnRecordStartNotify)
{
    fn_bdl_record_start_notify = fnRecordStartNotify;
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegBDLRecordStopNotify (
    _in_ STOP_CNP_MONITORING_NFY     fnRecordStopNotify)
{
    fn_bdl_record_stop_notify = fnRecordStopNotify;
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegCNPArrived (
	_in_ CNP_EVENT_NFY fnCnpArrivedNotify)
{
    fn_cnp_arrived_notfy = fnCnpArrivedNotify;
    return;
}
#endif /* ENABLE_BDL */

#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
PUBFUNC void MDI_SERVER_MetaRegLiveToNetStartNotify (
    _in_ META_FN_RECORD_START_NOTIFY fnLiveToNetStartNotify)
{
    fn_livetonet_start_notify = fnLiveToNetStartNotify;
    return;
}
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
#if defined MS_ENABLE_DRM_WITH_CRYPTO_DMA 

#ifdef MS_ENABLE_EVOLUTION_DRM_RECORD_PB

/*===========================================================================*/
PUBFUNC void MDI_SERVER_CreateDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   MDI_INDEXER_HANDLE      indexer_handle)
{
    MDI_EVENT_MSG      msg;  

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_CREATE_DRM_INDEX, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context = indexer_handle.context;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   MDI_INDEXER_HANDLE      indexer_handle)

{
    MDI_EVENT_MSG      msg;  

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_OPEN_DRM_INDEX, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.meta_context = indexer_handle.context;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

#else
/*===========================================================================*/
PUBFUNC void MDI_SERVER_CreateDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   uint8_t                      *p_index_name,
    _in_   XCONNECTION                  xconn)
{
    MDI_EVENT_MSG      msg;  

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_CREATE_DRM_INDEX, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.open_drm_index_params.xconnection = xconn;
    strncpy((char*)msg.data.request.params.open_drm_index_params.index_name, (char *)p_index_name, MDI_SERVER_INDEXER_MAX_NAME_SIZE);

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   uint8_t                      *p_index_name,
    _in_   XCONNECTION                  xconn)
{
    MDI_EVENT_MSG      msg;  

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_OPEN_DRM_INDEX, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.open_drm_index_params.xconnection = xconn;
    strncpy((char*)msg.data.request.params.open_drm_index_params.index_name, (char *)p_index_name, MDI_SERVER_INDEXER_MAX_NAME_SIZE);

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

#endif
/*===========================================================================*/
PUBFUNC void MDI_SERVER_StoreDRMLicenseIndexByPacket(
    _in_   MDI_SERVER_OperationComplete  callback_func,
    _in_   void				*user_data,
    _in_   MDI_INDEXER_HANDLE           indexer_handle,
    _in_ uint32_t                        data_length,
    _in_ const uint8_t       		*p_data,
    _in_ XI64 			 	 packet_number)
{
    MDI_EVENT_MSG      msg;  

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_STORE_DRM_INDEX, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.store_drm_index_params.indexer_handle = indexer_handle;
    msg.data.request.params.store_drm_index_params.data_length = data_length;
    msg.data.request.params.store_drm_index_params.p_data = p_data;
    msg.data.request.params.store_drm_index_params.packet_number = packet_number;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_GetFirstDRMLicenseIndex(
    _in_ MDI_SERVER_OperationComplete  	 callback_func,
    _in_ void				*user_data,
    _in_ MDI_INDEXER_HANDLE            	 indexer_handle,
    _in_ uint32_t                        data_length,
    _in_ uint8_t       			*p_data)
{
    MDI_EVENT_MSG      msg;  

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_GET_FIRST_DRM_INDEX, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.get_first_drm_index_params.indexer_handle = indexer_handle;
    msg.data.request.params.get_first_drm_index_params.data_length = data_length;
    msg.data.request.params.get_first_drm_index_params.p_data = p_data;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

PUBFUNC void MDI_SERVER_GetNextAndPrevDRMLicenseIndex(
    _in_ MDI_SERVER_OperationComplete    callback_func,
    _in_ void                           *user_data,
    _in_ MDI_INDEXER_HANDLE              indexer_handle,
    _in_ DRM_LICENSE_QUERY_PARAMS        query_next,
    _in_ DRM_LICENSE_QUERY_PARAMS        query_prev)
{
    MDI_EVENT_MSG      msg;

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_GET_NEXT_AND_PREV_DRM_LICENSE,
                   callback_func,
                   user_data,
                   &msg.data.request);

    msg.data.request.params.get_next_and_prev_drm_license_params.indexer_handle = indexer_handle;
    msg.data.request.params.get_next_and_prev_drm_license_params.query_next = query_next;
    msg.data.request.params.get_next_and_prev_drm_license_params.query_prev = query_prev;


    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}


/*===========================================================================*/
PUBFUNC void MDI_SERVER_CloseDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   MDI_INDEXER_HANDLE           indexer_handle)
{
    MDI_EVENT_MSG      msg;
    

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_CLOSE_DRM_INDEX, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.close_drm_index_params.indexer_handle = indexer_handle;
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*===========================================================================*/
PUBFUNC void MDI_SERVER_RegisterDRMLicenseListener(
    _in_  MDI_SERVER_OperationComplete 	 	 callback_func,
    _in_  void                         		*user_data,
    _in_  MDI_INDEXER_HANDLE           	 	 indexer_handle,
    _in_  MSM_INDEXER_ASSIGNMENT_LISTENER        license_listener,
    _in_  MSM_INDEXER_USER_COOKIE                cookie)
{
    MDI_EVENT_MSG      msg;

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_REGISTER_DRM_LICENSE_LISTENER,
                   callback_func,
                   user_data,
                   &msg.data.request);

    msg.data.request.params.register_drm_license_listener_params.indexer_handle = indexer_handle;
    msg.data.request.params.register_drm_license_listener_params.license_listener = license_listener;
    msg.data.request.params.register_drm_license_listener_params.cookie = cookie;
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
/*===========================================================================*/
PUBFUNC void MDI_SERVER_UnRegisterDRMLicenseListener(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   MDI_INDEXER_HANDLE           indexer_handle)
{
    MDI_EVENT_MSG      msg;
    
    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_UNREGISTER_DRM_LICENSE_LISTENER, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.unregister_drm_license_listener_params.indexer_handle = indexer_handle;
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
#endif /* defined MS_ENABLE_DRM_WITH_CRYPTO_DMA */

/*===========================================================================*/
PUBFUNC void MDI_SERVER_StoreAssignment(
    _in_   MDI_SERVER_OperationComplete  callback_func,
    _in_   void				            *user_data,
    _in_   MDI_INDEXER_HANDLE            indexer_handle,
	_in_   MDI_SERVER_DATA_ASSIGNMENT   *p_assignment)
{
#ifndef ENABLE_SIDELOADING
	XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_StoreAssignment");
    MS_ASSERT_ZERO("This API is not expected in this build");
#else 
    MDI_EVENT_MSG      msg;  

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_STORE_ASSIGNMENT, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.store_assignment_params.indexer_handle = indexer_handle;
    msg.data.request.params.store_assignment_params.p_data_assignment = p_assignment;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
#endif /* ENABLE_SIDELOADING*/
    return;
}
/*===========================================================================*/
PUBFUNC void MDI_SERVER_GetAssignmentsFromPacket(
    _in_ MDI_SERVER_OperationComplete  	 callback_func,
    _in_ void				            *user_data,
    _in_ MDI_INDEXER_HANDLE  		     indexer_handle,
    _in_ uint32_t                        assignments_mask,
    _in_ XI64 			 	             packet_number,
    _in_ XULONG                          num_assignments_to_read,
    _out_ MDI_SERVER_DATA_ASSIGNMENT    *p_assignments_array,
    _out_ XULONG                        *p_num_returned_assignments)
{
#ifndef ENABLE_SIDELOADING 
	XDEBUG_DEFINE_FUNC_INFO("MDI_SERVER_GetAssignmentsFromPacket");
    MS_ASSERT_ZERO("This API is not expected in this build");
#else 
    MDI_EVENT_MSG      msg;  

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;
    
    BuildReqHeader(E_REQ_TYPE_GET_ASSIGNMENTS_ARRAY, 
		   callback_func, 
		   user_data, 
		   &msg.data.request);

    msg.data.request.params.get_assignment_params.indexer_handle = indexer_handle;
    msg.data.request.params.get_assignment_params.packet_number = packet_number;
    msg.data.request.params.get_assignment_params.assignments_mask = assignments_mask;
    msg.data.request.params.get_assignment_params.num_assignments_to_read = num_assignments_to_read;
    msg.data.request.params.get_assignment_params.p_num_returned_assignments = p_num_returned_assignments;
    msg.data.request.params.get_assignment_params.p_assignments_array = p_assignments_array;
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
#endif /* ENABLE_SIDELOADING*/
    return;
}

/*===========================================================================*/

#if defined(LEGACY_MDI)

/*---------------------------------------------------------------------------*/
PRVFUNC void PmtNotifyCb (META_CONTEXT			contextHandle,
			  const void			*pPmtData,
			  int				dataLength,
			  META_PACKET_NUM		startPacketNumber)
{
    XDEBUG_DEFINE_FUNC_INFO("PmtNotifyCb");
    MDI_EVENT_MSG msg;
    
    XDEBUG_TRACE2_4("called by MD (context=%lu, dataLength=%d, "
		    "packet=(%ld:%lu))",
                    contextHandle,
                    dataLength,
                    XI64Hi(&startPacketNumber),
                    XI64Low(&startPacketNumber));
   
    if (dataLength > MAX_PMT_SIZE)
    {
        XDEBUG_ERR1_2("PMT  bigger than max PMT (%d > %d)",
		      dataLength, MAX_PMT_SIZE);
        MS_ASSERT_ZERO("pmt is too big");
    }
    else
    {	
	msg.type = MDI_EVENT_MSG_TYPE_NFY_PMT_DATA;
	msg.data.nfy_pmt.contextHandle = contextHandle;
	msg.data.nfy_pmt.dataLength = dataLength;
	msg.data.nfy_pmt.startPacketNumber = startPacketNumber;
	
	/* we need to send the pmt data itself in the pipe */
	WriteMessageToMdiServerPipe(&msg, dataLength, pPmtData);
    }
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void RangeNotifyCb	(META_CONTEXT			contextHandle,
				 META_PACKET_NUM		startPacketNumber,
				 META_PACKET_NUM		endPacketNumber,
				 META_PACKET_NUM		currentPacketNumber,
				 META_TIME			currentTime)
{
    XDEBUG_DEFINE_FUNC_INFO("RangeNotifyCb");
    MDI_EVENT_MSG msg;
    
    XDEBUG_TRACE2_7("called by MD (context=%lu, startPacket=(%ld, %lu),"
		    " endPacket=(%ld, %lu), currentPacket=(%ld, %lu))",
                    contextHandle,
                    XI64Hi(&startPacketNumber),
                    XI64Low(&startPacketNumber),
                    XI64Hi(&endPacketNumber),
                    XI64Low(&endPacketNumber),
                    XI64Hi(&currentPacketNumber),
                    XI64Low(&currentPacketNumber));
    
    msg.type                            = MDI_EVENT_MSG_TYPE_NFY_RANGE;
    msg.data.nfy_range.contextHandle         = contextHandle;
    msg.data.nfy_range.startPacketNumber     = startPacketNumber;
    msg.data.nfy_range.endPacketNumber       = endPacketNumber;
    msg.data.nfy_range.currentPacketNumber   = currentPacketNumber;
    msg.data.nfy_range.currentTime           = currentTime;
   
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CutNotifyCb   (META_CONTEXT	        contextHandle,
			    META_PACKET_NUM		cutPacketNumber,
			    META_TIME			cutTime)
{
    XDEBUG_DEFINE_FUNC_INFO("CutNotifyCb");
    MDI_EVENT_MSG msg;
    
    XDEBUG_TRACE1_5("called by MD (context=%lu, packet=(%ld, %lu),"
		    " time=(%ld, %lu))",
                    contextHandle,
                    XI64Hi(&cutPacketNumber),
                    XI64Low(&cutPacketNumber),
                    XI64Hi(&cutTime),
                    XI64Low(&cutTime));
    
    msg.type                            = MDI_EVENT_MSG_TYPE_NFY_CUT;
    msg.data.nfy_cut.contextHandle           = contextHandle;
    msg.data.nfy_cut.cutPacketNumber         = cutPacketNumber;
    msg.data.nfy_cut.cutTime                 = cutTime;
   
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PlayErrorNotifyCb	(META_CONTEXT			contextHandle,
				 META_ERROR_TYPE		errorType,
				 META_STATUS			meta_error,
				 META_PACKET_NUM		packetNumber,
				 META_TIME			meta_time)
{
    XDEBUG_DEFINE_FUNC_INFO("PlayErrorNotifyCb");
    MDI_EVENT_MSG msg;
    
    XDEBUG_ERR1_7("called by MD (context=%lu, errorType=%d, meta_error=%d,"
		  " packet=(%ld, %lu), time=(%ld, %lu))",
		  contextHandle,
		  errorType,
		  meta_error,
		  XI64Hi(&packetNumber),
		  XI64Low(&packetNumber),
		  XI64Hi(&meta_time),
		  XI64Low(&meta_time));
    msg.type                            = MDI_EVENT_MSG_TYPE_NFY_PLAY_ERROR;
    msg.data.nfy_error.contextHandle         = contextHandle;
    msg.data.nfy_error.errorType             = errorType;
    msg.data.nfy_error.ms_meta_error         = Convert2MsMetaStatus(meta_error);
    msg.data.nfy_error.packetNumber          = packetNumber;
    msg.data.nfy_error.time                  = meta_time;
   
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void RecordErrorNotifyCb   (META_CONTEXT           contextHandle,
				    META_ERROR_TYPE        errorType,
				    META_STATUS            meta_error,
				    META_PACKET_NUM        packetNumber,
				    META_TIME              meta_time)
{
    XDEBUG_DEFINE_FUNC_INFO("RecordErrorNotifyCb");
    MDI_EVENT_MSG msg;
    
    XDEBUG_ERR1_7("called by MD (context=%lu, errorType=%d, meta_error=%d,"
		  " packet=(%ld, %lu), time=(%ld, %lu))",
		  contextHandle,
		  errorType,
		  meta_error,
		  XI64Hi(&packetNumber),
		  XI64Low(&packetNumber),
		  XI64Hi(&meta_time),
		  XI64Low(&meta_time));
    
    msg.type                            = MDI_EVENT_MSG_TYPE_NFY_RECORD_ERROR;
    msg.data.nfy_error.contextHandle         = contextHandle;
    msg.data.nfy_error.errorType             = errorType;
    msg.data.nfy_error.ms_meta_error         = Convert2MsMetaStatus(meta_error);
    msg.data.nfy_error.packetNumber          = packetNumber;
    msg.data.nfy_error.time                  = meta_time;
   
    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

#endif

/*---------------------------------------------------------------------------*/
PRVFUNC void RecordStartNotifyCb (META_CONTEXT		contextHandle)
{

    XDEBUG_DEFINE_FUNC_INFO("RecordStartNotifyCb");
    MDI_EVENT_MSG msg;
    
    XDEBUG_TRACE1_1("called by MD (context=%lu)", contextHandle);

    msg.type                     = MDI_EVENT_MSG_TYPE_NFY_REC_START;
    msg.data.nfy_rec_start.contextHandle = contextHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
/*---------------------------------------------------------------------------*/
PRVFUNC void LiveToNetStartNotifyCb (META_CONTEXT		contextHandle)
{

    XDEBUG_DEFINE_FUNC_INFO("LiveToNetStartNotifyCb");
    MDI_EVENT_MSG msg;

    XDEBUG_TRACE1_1("called by MD (context=%lu)", contextHandle);

    msg.type = MDI_EVENT_MSG_TYPE_NFY_LIVE_TO_NET_START;
    msg.data.nfy_live_to_net_start.contextHandle = contextHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
/*---------------------------------------------------------------------------*/
PRVFUNC void RecordStopNotifyCb (META_CONTEXT		contextHandle)
{

    XDEBUG_DEFINE_FUNC_INFO("RecordStopNotifyCb");
    MDI_EVENT_MSG msg;
    
    XDEBUG_TRACE1_1("called by MD (context=%lu)", contextHandle);

    msg.type                     = MDI_EVENT_MSG_TYPE_NFY_REC_STOP;
    msg.data.nfy_rec_stop.contextHandle = contextHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void SendResponse (_in_  MDI_SERVER_OperationComplete	callback_func,
			   _in_  void *				user_data,
			   _in_  MDI_SERVER_INFO                *p_info)
/*!<
  \Description: Sends the response back to the user on the event manager's thread
  \Parameters: 
  \- callback_func : the callback function of this request
  \- user_data    : the user data
  \*---------------------------------------------------------------------------*/
{
    MDI_EVENT_MSG       msg;    
        
    /* Only setup response if the client provided a callback function */
    if (callback_func)   
    {   
	msg.type = MDI_EVENT_MSG_TYPE_CLIENT_RESPONSE;
        msg.data.response.user_data  = user_data;
        msg.data.response.callback_func = callback_func;
        msg.data.response.info = *p_info;

	EVENTMGR_CallNfyFunc(MDIServerEventMgrCallback, 
			     XNULL, 
			     &msg, 
			     sizeof(msg));
    } 
    return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void BuildReqHeader (_in_  MDI_CLIENT_REQUEST_TYPE	type,
			     _in_  MDI_SERVER_OperationComplete callback_func,
			     _in_  void                         *user_data,
			     _out_ MDI_CLIENT_REQUEST		*req)
/*!<
  \Description: Builds the request header 
  \Parameters: 
  \- type : The request type
  \- callback_func : the callback function of this request
  \- user_data : pointer to the user data
  \- mdi_request   : A pointer to the request to build
  \*---------------------------------------------------------------------------*/
{
    req->type = type;
    req->user_data = user_data;
    req->callback_func = callback_func;
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void MDIServerEventMgrCallback(_in_ EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: Receives the event manager's event that data was written to the our pipe
  \Parameters: 
  \- event : the event from event mgr
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("MDIServerEventMgrCallback");
    MDI_EVENT_MSG *p_msg;
    char          *p_pmt;
	int i = 0;
    
    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
   
    p_msg = (MDI_EVENT_MSG*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_msg->type >= MDI_EVENT_MSG_TYPE_UNDEFINED) &&
	      (p_msg->type <= MDI_EVENT_MSG_TYPE_LAST));

    switch (p_msg->type)
    {
	case MDI_EVENT_MSG_TYPE_UNDEFINED:
	case MDI_EVENT_MSG_TYPE_CLIENT_REQUEST:
	case MDI_EVENT_MSG_TYPE_LAST:
	    MS_ASSERT_ZERO("unknown p_msg->type");
	    /*ignore*/
	    break;

	case MDI_EVENT_MSG_TYPE_CLIENT_RESPONSE:
	    p_msg->data.response.callback_func(
		p_msg->data.response.user_data,
		&p_msg->data.response.info);
	    break;

	case MDI_EVENT_MSG_TYPE_NFY_RANGE:
	    if (fn_range_notify)
	    {
		fn_range_notify (
		    p_msg->data.nfy_range.contextHandle,
		    p_msg->data.nfy_range.startPacketNumber,
		    p_msg->data.nfy_range.endPacketNumber,
		    p_msg->data.nfy_range.currentPacketNumber,
		    p_msg->data.nfy_range.currentTime);
	    }
	    break;
            
	case MDI_EVENT_MSG_TYPE_NFY_RECORD_ERROR:
	    if (fn_record_error_notify)
	    {
		fn_record_error_notify(   p_msg->data.nfy_error.contextHandle,
					  p_msg->data.nfy_error.errorType,
					  p_msg->data.nfy_error.ms_meta_error,
					  p_msg->data.nfy_error.packetNumber,
					  p_msg->data.nfy_error.time);
	    }
	    break;

	case MDI_EVENT_MSG_TYPE_NFY_PLAY_ERROR:
	    if (fn_play_error_notify)
	    {
		fn_play_error_notify(   p_msg->data.nfy_error.contextHandle,
					p_msg->data.nfy_error.errorType,
					p_msg->data.nfy_error.ms_meta_error,
					p_msg->data.nfy_error.packetNumber,
					p_msg->data.nfy_error.time);
	    }
	    break;

	case MDI_EVENT_MSG_TYPE_NFY_CUT:
	    if (fn_cut_notify)
	    {
		fn_cut_notify(  p_msg->data.nfy_cut.contextHandle,
				p_msg->data.nfy_cut.cutPacketNumber,
				p_msg->data.nfy_cut.cutTime);
	    }
	    break;

	case MDI_EVENT_MSG_TYPE_NFY_PMT_DATA:
		for(i=0;i<MAX_NUM_OF_CLIENT_FOR_PMT_UPDATE;i++)
		{
		    if (fn_pmt_notify[i])
		    {
			p_pmt = ((char*)nfy_data.data.nfy_requested_data.p_arg)+sizeof(MDI_EVENT_MSG);
			fn_pmt_notify[i]( 
			    p_msg->data.nfy_pmt.contextHandle,
			    p_pmt,
			    p_msg->data.nfy_pmt.dataLength,
			    p_msg->data.nfy_pmt.startPacketNumber);
		    }
		}
	    break;       

#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
	case MDI_EVENT_MSG_TYPE_NFY_LIVE_TO_NET_START:
	    if (fn_livetonet_start_notify)
	    {
			fn_livetonet_start_notify(p_msg->data.nfy_live_to_net_start.contextHandle);
	    }
	    break;
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
#ifdef ENABLE_BDL
	case MDI_EVENT_MSG_TYPE_NFY_BDL_REC_START:
	    if (fn_bdl_record_start_notify)
	    {
		fn_bdl_record_start_notify(p_msg->data.nfy_bdl_rec_start.contextHandle,
			                       p_msg->data.nfy_bdl_rec_start.xcon);
	    }
	    break;
            
	case MDI_EVENT_MSG_TYPE_NFY_BDL_REC_STOP:
	    if (fn_bdl_record_stop_notify)
	    {
		fn_bdl_record_stop_notify(p_msg->data.nfy_bdl_rec_stop.contextHandle,
								  p_msg->data.nfy_bdl_rec_stop.xcon);
	    }

	    break;
	case MDI_EVENT_MSG_TYPE_NFY_CNP_ARRIVED:
	    if (fn_cnp_arrived_notfy)
	    {
		fn_cnp_arrived_notfy(p_msg->data.nfy_cnp_arrived.xcon,
                             p_msg->data.nfy_cnp_arrived.packet_number);
	    }
		break;
#endif /* ENABLE_BDL */
	case MDI_EVENT_MSG_TYPE_NFY_REC_START:
	    if (fn_record_start_notify)
	    {
		fn_record_start_notify( p_msg->data.nfy_rec_start.contextHandle);
	    }
	    break;
            
	case MDI_EVENT_MSG_TYPE_NFY_REC_STOP:
	    if (fn_record_stop_notify)
	    {
		fn_record_stop_notify(p_msg->data.nfy_rec_stop.contextHandle);
	    }
	    break;
    }   
}
        
/*---------------------------------------------------------------------------*/
PRVFUNC void WriteMessageToMdiServerPipe(_in_ MDI_EVENT_MSG *p_msg,
					 _in_ int           payload_size,
					 _in_ const void    *p_payload)
/*!<
  \Description: Write msg (and payload were applicable) into mdiserver pipe.
  The write is protected by a semaphore
  \Parameters: 
  \- arg  : Not used
  \*---------------------------------------------------------------------------*/
{
    p_msg->payload_size = payload_size;

    MS_PORT_AcquireSemaphore(MdiServerPipeWriteSem);    
    
    MS_PORT_PipeWrite(MdiServerPipeWriteFd, p_msg, sizeof(*p_msg));    
    if (payload_size > 0)
    {
	MS_PORT_PipeWrite(MdiServerPipeWriteFd, p_payload, payload_size);
    }
    
    MS_PORT_ReleaseSemaphore(MdiServerPipeWriteSem);            
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void *MdiServerThread(void *arg)
/*!<
  \Description: The MDI thread. This thread can receive two types of messages:
  1. a request from client
  2. a callback from metadata
  Request from client is passed onto the metadata, and a responsed is sent back
  to the client via the eventmgt thread. Callback from metadata is passed onto
  client via eventmgr thread.
  \Parameters: 
  \- arg  : Not used
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("MdiServerThread");    
    XBOOL               is_running = XTRUE;
    MDI_EVENT_MSG       msg;
    int 		watchdog_handle;

    /* thread is blocked until Thread creation */
    MS_PORT_AcquireSemaphore(MdiServerPipeWriteSem);
    MS_PORT_ReleaseSemaphore(MdiServerPipeWriteSem);

    XDEBUG_TRACE1_2("MDIServer thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());
    
    /* register the new thread with the watchdog, this needs to be called
       before calling INITERM_ThreadIsUp, because we are relying on the 
       INITERM semaphore to synchronize the calls to WATCHDOG_Register */
    watchdog_handle = WATCHDOG_RegisterThread(
	E_MS_PORT_THREAD_TYPE_MDI_WT,
	WATCHDOG_WARN_TIME_FOR_MDI_SERVER_OP,
	WATCHDOG_ASSERT_TIME_FOR_MDI_SERVER_OP);
    
    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    INITERM_ThreadIsUp("mdi_server", E_MS_PORT_THREAD_TYPE_MDI_WT);
    
    while (is_running)
    {
	MS_PORT_PipeRead(MdiServerPipeReadFd, &msg, sizeof(msg));
	
	MS_ASSERT((msg.type >= MDI_EVENT_MSG_TYPE_UNDEFINED) &&
		  (msg.type <= MDI_EVENT_MSG_TYPE_LAST));
	
	switch (msg.type)
	{
	    case MDI_EVENT_MSG_TYPE_UNDEFINED:
	    case MDI_EVENT_MSG_TYPE_LAST:
	    case MDI_EVENT_MSG_TYPE_CLIENT_RESPONSE:
		MS_ASSERT_ZERO("Invalid MDI event message type");
		/*ignore*/
		break;

	    case MDI_EVENT_MSG_TYPE_NFY_PMT_DATA:
	    case MDI_EVENT_MSG_TYPE_NFY_RANGE:
	    case MDI_EVENT_MSG_TYPE_NFY_RECORD_ERROR:
	    case MDI_EVENT_MSG_TYPE_NFY_PLAY_ERROR:
	    case MDI_EVENT_MSG_TYPE_NFY_CUT:
	    case MDI_EVENT_MSG_TYPE_NFY_REC_START:
	    case MDI_EVENT_MSG_TYPE_NFY_REC_STOP:
#ifdef ENABLE_BDL
	    case MDI_EVENT_MSG_TYPE_NFY_BDL_REC_START:
	    case MDI_EVENT_MSG_TYPE_NFY_BDL_REC_STOP:
	    case MDI_EVENT_MSG_TYPE_NFY_CNP_ARRIVED:
#endif /* ENABLE_BDL */
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
		case MDI_EVENT_MSG_TYPE_NFY_LIVE_TO_NET_START:
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
		HandleMetaDataCallback(&msg);
		break;		

	    case MDI_EVENT_MSG_TYPE_CLIENT_REQUEST:
		/* report begin of operation to watchdog */
		WATCHDOG_BeginOp(watchdog_handle,
				 MdiRequestTypeToString(msg.data.request.type));

		/* handle the request */
		is_running = HandleClientRequest(&msg.data.request);

		/* report end of operation to watchdog */
		WATCHDOG_EndOp(watchdog_handle);
		break;
	}
    }    
    XDEBUG_TRACE2_0("MDI Server background thread exiting\n");
    return NULL;
}

PRVFUNC XBOOL HandleClientRequest(MDI_CLIENT_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleClientRequest");

    XULONG            	 returned_entries_count = 0; 
    XULONG            	 i;
    XBOOL             	 is_running 		= XTRUE;
    MDI_SERVER_INFO   	 info;
    META_STATUS       	 meta_stat;
    META_STATUS       	 temp_meta_stat;
    META_PACKET_NUM   	 packet_num;
    XI64              	 block_size_in_packets64;
    XI64              	 block_time_64;
    XI64              	 block_start_time;
    XI64 		*p_packet_time_64;
    XI64    		*p_packet_num_64;
    XI64                 time_offset;
#if defined (LEGACY_MDI)
    static char       dir[MS_MAX_FILE_NAME];
    MS_STATUS         ms_status = MS_STATUS_OK;
#endif    

    MS_ASSERT((p_req->type >= E_REQ_TYPE_UNDEFINED) &&
	      (p_req->type <= E_REQ_TYPE_LAST));

    switch (p_req->type)
    {
	case E_REQ_TYPE_UNDEFINED:
	case E_REQ_TYPE_LAST:
	    MS_ASSERT_ZERO("Unhandled request arrived to the MDISERVER");
	    break;	

	case E_REQ_TYPE_META_SAVE_PMT_DATA:                                   
#if defined(NO_RASP_DEVICE)
	    /* No MDI during record - just return OK */
	    XDEBUG_ERR1_0("PMT not saved as MS was compiled not "
			  "to use MDI during record");
	    info.ms_meta_status = MS_META_SUCCESS;
#elif defined(FUSION_MDI)
	    MS_ASSERT_ZERO("Fusion MDI does not support save PMT. "
			   "This should be done from a different MDI API");
	    info.ms_meta_status = MS_META_FAILURE;
	    
#else /* LEGACY_MDI */
	    meta_stat = MetaSavePmtData(
		p_req->meta_context,
		p_req->params.pmt_data_params.pPmtData,
		p_req->params.pmt_data_params.dataLength,
		p_req->params.pmt_data_params.startPacketNumber);

	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
	    XDEBUG_TRACE2_6("called MetaSavePmtData(context=%lu, ptr=0x%x,"
			    " len=%d, startPacket=(%ld, %lu)) -> %d",
			    p_req->meta_context,
			    p_req->params.pmt_data_params.pPmtData,
			    p_req->params.pmt_data_params.dataLength,
			    XI64Hi(&p_req->params.pmt_data_params.startPacketNumber),
			    XI64Low(&p_req->params.pmt_data_params.startPacketNumber),
			    meta_stat);
	    info.meta_context = p_req->meta_context;
#endif
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

#ifdef ENABLE_BDL
	case E_REQ_TYPE_OPEN_CHUNKSTAT:
	     info.u.get_chunkstat_data.chunkstat_status = CHUNKSTAT_OpenSession(
		  p_req->params.chunkstat_open_params.directory,
		  &info.u.get_chunkstat_data.chunkstat_handle,
		  XTRUE);
	    XDEBUG_TRACE2_3("Called CHUNKSTAT_OpenSession(dir=%s), handle=%lu, stat = %d",
		    p_req->params.chunkstat_open_params.directory,
		    info.u.get_chunkstat_data.chunkstat_handle,
		    info.u.get_chunkstat_data.chunkstat_status);
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_CLOSE_CHUNKSTAT:
	      info.u.get_chunkstat_data.chunkstat_status = CHUNKSTAT_CloseSession(
		    p_req->params.chunkstat_close_params.handle);
	    XDEBUG_TRACE2_2("Called CHUNKSTAT_CloseSession(%lu), stat= %d",
		    p_req->params.chunkstat_close_params.handle,
		    info.u.get_chunkstat_data.chunkstat_status);
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_OPEN_CNP_MONITOR: /* open CNP session */
		info.u.get_cnpmon_data.cnp_status = CNPMON_StartMonitoring(
		    p_req->params.start_params.connectionHandle,
            &info.u.get_cnpmon_data.cnp_context);

		XDEBUG_TRACE2_3("called CNPMON_StartMonitoring(xcon=%d) -> %d context = %u",
			    p_req->params.start_params.connectionHandle,
			    info.u.get_cnpmon_data.cnp_status,
			    info.u.get_cnpmon_data.cnp_context);

	    if(info.u.get_cnpmon_data.cnp_status != CNPMON_STATUS_OK)
	    {
	    	XDEBUG_TRACE1_0("CNPMON_StartMonitoring failed");
	    }

	    SendResponse(p_req->callback_func, p_req->user_data, &info);
#ifdef FUSION_MDI
		if(info.u.get_cnpmon_data.cnp_status == CNPMON_STATUS_OK)
		{
			/* in fusuion CNPMON_StartMonitoring is sync */
			CNPMonStartNotifyCb(info.u.get_cnpmon_data.cnp_context,p_req->params.start_params.connectionHandle);
		}
#endif /* FUSION_MDI */

	    break;
#endif /* ENABLE_BDL */
				
	case E_REQ_TYPE_META_SET_NUMBER_OF_ADDED_BYTES:
#if defined(NO_RASP_DEVICE)
	    /* No MDI during record - just return OK */
	    XDEBUG_ERR1_0("Number of added packets not set "
			  "as MS was compiled not to use MDI during record");
	    info.ms_meta_status = MS_META_SUCCESS;
#elif defined(FUSION_MDI)
	    meta_stat = MetaGetContext(p_req->params.set_added_bytes_params.xconnection,
				       &info.meta_context);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
	    
	    XDEBUG_TRACE1_2("SET_NUMBER_OF_ADDED_BYTES: xcon=%d, "
			    "meta_context=%d.", 
			    p_req->params.set_added_bytes_params.xconnection,
			    info.meta_context);

	    if (info.ms_meta_status == MS_META_SUCCESS)
	    {
		info.ms_meta_status = HandleSetNumberOfAddedBytes(
		    info.meta_context,
		    p_req->params.set_added_bytes_params.packet_size,
		    &(p_req->params.set_added_bytes_params.orig_last_byte),
		    &(p_req->params.set_added_bytes_params.num_bytes_added));

		MS_ASSERT(info.ms_meta_status == MS_META_SUCCESS);
	    }
	    else
	    {
		MS_ASSERT_ZERO("Failed to get metadata context");
	    }
				
#else /* LEGACY_MDI */
	    /* At legacy MDI, cannot notify MDI for added packets.
	       If got here, there is a problem! */
	    MS_ASSERT_ZERO("Legacy MDI does not support adding packets "
			   "to record. This should not happen. "
			   "Check Prepare Local record Jobs!");
	    info.ms_meta_status = MS_META_FAILURE;

#endif /* MDI API */

	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_TRUNCATE_TO_END_BYTE:
#if defined(NO_RASP_DEVICE)
	    /* No MDI during record - just return OK */
	    XDEBUG_ERR1_0("Number of added packets not set "
			  "as MS was compiled not to use MDI during record");
	    XI64Set(&info.u.truncate_end_byte_data.end_byte, &ms_zero64);
	    XI64Set(&info.u.truncate_end_byte_data.end_time_milli, &ms_zero64);
	    info.ms_meta_status = MS_META_SUCCESS;

#elif defined(FUSION_MDI)
	    meta_stat = MetaGetContext(p_req->params.truncate_end_params.xconnection,
				       &info.meta_context);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
	    
	    XDEBUG_TRACE1_2("TRUNCATE_END: xcon=%d, meta_context=%d.", 
			    p_req->params.set_added_bytes_params.xconnection,
			    info.meta_context);

	    if (info.ms_meta_status == MS_META_SUCCESS)
	    {
		info.ms_meta_status = HandleTruncateMdiToEndByte(
		    info.meta_context,
		    p_req->params.truncate_end_params.packet_size,
		    p_req->params.truncate_end_params.end_byte,
		    &info.u.truncate_end_byte_data);

		MS_ASSERT(info.ms_meta_status == MS_META_SUCCESS);
	    }
	    else
	    {
		MS_ASSERT_ZERO("Failed to get metadata context");
	    }

#else /* LEGACY_MDI */
	    /* At legacy MDI, the truncate API doesn't exist. */
	    XDEBUG_TRACE1_0("Legacy MDI does not support truncate API, "
			    "return suceess.");
	    XI64Set(&info.u.truncate_end_byte_data.end_byte, &ms_zero64);
	    XI64Set(&info.u.truncate_end_byte_data.end_time_milli, &ms_zero64);
	    info.ms_meta_status = MS_META_SUCCESS;

#endif /* MDI API */

	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_OPEN_RECORD_SESSION: /* open record session */
#if defined(NO_RASP_DEVICE) 
	    /*
	      if we don't have RASP, we don't involve MDI in the record
	      therefore just return OK and a dummy handle and return
	      StartRecordNfy
	    */
	    info.ms_meta_status = MS_META_SUCCESS;
	    info.meta_context = 1;
	    RecordStartNotifyCb(info.meta_context);
#elif defined(FUSION_MDI)
	    /*
	      if we are working with Fusion MDI, MCM synchronizes
	      MDI and MS and therefore we only need to get the 
	      context and can send StartRecordNfy immediately.	       
	      Note that since the RecordStartNotifyCb send 
	      a message to the MDI server thread, the 
	      remux will first get the OpenRecordSession callback
	      and afterwards will receive the MetaRecordStartNfy
	    */
	    meta_stat = MetaGetContext(p_req->params.start_params.connectionHandle,
				       &info.meta_context);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
	    if (info.ms_meta_status == MS_META_SUCCESS)
	    {
		RecordStartNotifyCb(info.meta_context);
	    }
#else /* LEGACY_MDI */
	    /*
	      If we are working with regular MDI, 
	      call start record and MDI will later send the
	      MetaRecordStartNfy
	    */
	    MS_ASSERT( *(char*)p_req->params.start_params.directoryHandle != 0);    

	    meta_stat = MetaStartRecord(
		p_req->params.start_params.directoryHandle,
		p_req->params.start_params.connectionHandle,
		p_req->params.start_params.appendOffset,
		p_req->params.start_params.cycleTime,
		p_req->params.start_params.contentEncryptionType,
		&info.meta_context);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE2_6("called MetaStartRecord(dir=%s, xcon=%d,"
			    " appendOffset=(%ld, %lu)) -> %d. meta_context = %u",
			    p_req->params.start_params.directoryHandle,
			    p_req->params.start_params.connectionHandle,
			    XI64Hi(&p_req->params.start_params.appendOffset),
			    XI64Low(&p_req->params.start_params.appendOffset),
			    meta_stat,
			    info.meta_context);
#endif	                    
	    SendResponse(p_req->callback_func, p_req->user_data, &info);	    
	    break;
#ifdef ENABLE_SIDELOADING
	case E_REQ_TYPE_OPEN_TRANSCODE_TO_DISK_SESSION: /* open record session */
	    MS_ASSERT( *(char*)p_req->params.start_params.directoryHandle != 0);    

	    meta_stat = MetaStartTranscodeToDisk(
		p_req->params.start_params.directoryHandle,
		p_req->params.start_params.connectionHandle,
		p_req->params.start_params.appendOffset,
		&info.meta_context);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

/*	    info.ms_meta_status = MS_META_SUCCESS;*/
	    XDEBUG_TRACE1_6("called MetaStartTranscodeToDisk(dir=%s, xcon=%d,"
			    " appendOffset=(%ld, %lu)) -> %d. meta_context = %u",
			    p_req->params.start_params.directoryHandle,
			    p_req->params.start_params.connectionHandle,
			    XI64Hi(&p_req->params.start_params.appendOffset),
			    XI64Low(&p_req->params.start_params.appendOffset),
			    meta_stat,
			    info.meta_context);	                    
	    SendResponse(p_req->callback_func, p_req->user_data, &info);	    
	    break;
#endif /* ENABLE_SIDELOADING */
#ifdef ENABLE_BDL
	case E_REQ_TYPE_CLOSE_CNP_MONITOR:
	     info.u.get_cnpmon_data.cnp_status = CNPMON_StopMonitoring(p_req->cnp_context);
	    XDEBUG_TRACE2_2("called CNPMON_StopMonitoring(context=%lu) -> %d",
			    p_req->cnp_context,
			    info.u.get_cnpmon_data.cnp_status);
            info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
#ifdef FUSION_MDI
		if(info.u.get_cnpmon_data.cnp_status == CNPMON_STATUS_OK)
		{
			/* in fusuion CNPMON_StartMonitoring is sync */
			CNPMonStopNotifyCb(info.u.get_cnpmon_data.cnp_context,p_req->params.start_params.connectionHandle);
		}
#endif /* FUSION_MDI */
	    break;
#endif /* ENABLE_BDL */

	case E_REQ_TYPE_CLOSE_RECORD_SESSION:
#if defined(NO_RASP_DEVICE)
	    /*
	      if we don't have RASP, we don't involve MDI in the record
	      therefore just return OK and a dummy handle and return
	      StartRecordNfy
	    */
	    info.ms_meta_status = MS_META_SUCCESS;
	    info.meta_context = 1;
	    RecordStopNotifyCb(info.meta_context);
#elif defined(FUSION_MDI)
	    /*
	      we are working with Fusion MDI, therefore we have nothing
	      to do and get send the RecordStopNfy Immediately
	    */	     
	    info.ms_meta_status = MS_META_SUCCESS;
	    info.meta_context = p_req->meta_context;
	    RecordStopNotifyCb(info.meta_context);
#else /* LEGACY_MDI */
	    /*
	      we are working with regular MDI and therefore ask MDI
	      to stop the record. will will also later get RecordStopNfy
	    */
	    meta_stat = MetaStopRecord(p_req->meta_context);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
	    XDEBUG_TRACE2_2("called CloseRecordSession(context=%lu) -> %d",
			    p_req->meta_context,
			    meta_stat);				
	    info.meta_context = p_req->meta_context;
#endif
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;
#ifdef ENABLE_SIDELOADING
	case E_REQ_TYPE_CLOSE_TRANSCODE_TO_DISK_SESSION:
	    meta_stat = MetaStopTranscodeToDisk(p_req->meta_context);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

/*	    info.ms_meta_status = MS_META_SUCCESS;*/
	    
	    XDEBUG_TRACE1_2("called CloseTranscodeToDiskSession(context=%lu) -> %d",
			    p_req->meta_context,
			    meta_stat);				
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_SAVE_ENTRY_TRANSCODE_TO_DISK:

	    meta_stat = MetaMstRecordIndexEntry(p_req->meta_context,
						p_req->params.record_entry_params.timeOffset,
						p_req->params.record_entry_params.packetNumber,
						p_req->params.record_entry_params.type,
						p_req->params.record_entry_params.frameLength,
						p_req->params.record_entry_params.isLast);
						
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

/*	    info.ms_meta_status = MS_STATUS_OK;*/
	    
	    XDEBUG_TRACE1_4("called MetaMstRecordIndexEntry(context=%lu) -> %d. time offset = %lu, pts = %lu",
			    p_req->meta_context,
			    meta_stat,
			    p_req->params.record_entry_params.timeOffset,
			    p_req->params.record_entry_params.packetNumber);
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_STORE_ASSIGNMENT:
	    info.ms_meta_status = HandleStoreAssignment(
		p_req->params.store_assignment_params.indexer_handle,
		p_req->params.store_assignment_params.p_data_assignment);
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_GET_ASSIGNMENTS_ARRAY:
	    info.ms_meta_status = HandleGetAssignmentsFromPacket(
		p_req->params.get_assignment_params.indexer_handle,
		p_req->params.get_assignment_params.packet_number,
		p_req->params.get_assignment_params.assignments_mask,
		p_req->params.get_assignment_params.num_assignments_to_read,
		p_req->params.get_assignment_params.p_assignments_array,
		p_req->params.get_assignment_params.p_num_returned_assignments);
	    SendResponse(p_req->callback_func, p_req->user_data, &info);

	    break;
#endif /* ENABLE_SIDELOADING */

	case E_REQ_TYPE_OPEN_PLAYBACK_SESSION:
	    XDEBUG_TRACE1_0("E_REQ_TYPE_OPEN_PLAYBACK_SESSION reached");
#if defined(FUSION_MDI)
	    /*
	      if we are working with Fusion MDI, MCM synchronizes
	      MDI and MS and therefore we only need to get the 
	      context
	    */
	    meta_stat = MetaGetContext(
		p_req->params.start_params.connectionHandle,
		&info.meta_context);    
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
#else /* LEGACY_MDI */
	    /*
	      When working with regular MDI we need to start playback
	     */
	    /* first retrieve the dir name */
	    ms_status = MSUTILS_GetDirName(
		(char*)p_req->params.start_params.directoryHandle, dir);

	    /* if could not retrieve dir name - raise error */
	    if (ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Could not retrieve dir name and therefore "
			       "cannot ask metadata to start playback");
		info.ms_meta_status = MS_META_FAILURE;
	    }
	    else /* otherwise ask MDI to start playback */
	    {
		meta_stat = MetaStartPlayback(
		    (META_FILE_DIR)dir,
		    p_req->params.start_params.connectionHandle,
		    ConvertMSEncryptionType2MDI(p_req->params.start_params.contentEncryptionType),
		    &info.meta_context);
		info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
		XDEBUG_TRACE1_4("called MetaStartPlayback(dir=%d,"
				" xcon=%d) -> %d. context = %u",
				p_req->params.start_params.directoryHandle,
				p_req->params.start_params.connectionHandle,
				meta_stat,
				info.meta_context);
	    }
#endif

	    if(info.ms_meta_status == MS_META_SUCCESS)
	    {
		meta_stat = MetaMstGetSupportedFeatures(info.meta_context,
							&info.u.open.features_version,
							&info.u.open.features_bitmask);
		XDEBUG_TRACE1_3("called MetaMstGetSupportedFeatures -> %d. features_version = %d"
				"features_bitmask = %d",
				meta_stat,
				info.u.open.features_version,
				info.u.open.features_bitmask);
	    }
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_CLOSE_PLAYBACK_SESSION:
#if defined(FUSION_MDI)
	    /*
	      when working with Fusion MDI, MCM closes metadata
	      and we don't need to do anything
	    */
		info.meta_context = p_req->meta_context;
		info.ms_meta_status = MS_META_SUCCESS;
#else /* LEGACY_MDI */
	    /*
	      When working with regular MDI, we need to close the
	      playback 
	    */
	    meta_stat = MetaStopPlayback(p_req->meta_context);
	    XDEBUG_TRACE2_2("called MetaStopPlayback(context=%lu) -> %d",
			    p_req->meta_context,
			    meta_stat);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
	    info.meta_context = p_req->meta_context;
#endif
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_SET_PLAYBACK_PACKET_NUMBER:
	    meta_stat = MetaSetPlaybackPacketNumber(
		p_req->meta_context,
		p_req->params.packet_params.packetNumber);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE3_4("called MetaSetPlaybackNumber(context=%lu,"
			    " packet=(%ld, %lu)) -> %d",
			    p_req->meta_context,
			    XI64Hi(&p_req->params.packet_params.packetNumber),
			    XI64Low(&p_req->params.packet_params.packetNumber),
			    meta_stat);
				
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;
	case E_REQ_TYPE_META_CONVERT_PTS_TO_PACKET_AND_TIME:
	    p_packet_time_64 = XNULL;
	    p_packet_num_64 = XNULL;
	    if (p_req->params.pts_params.isTimeSet)
	    {
		p_packet_time_64 = &p_req->params.pts_params.timeOffset;
	    }
	    else
	    {
		p_packet_num_64 = &p_req->params.pts_params.packetOffset;
	    }

	    meta_stat = MetaMstConvertPtsToTimeAndPacket(
		p_req->meta_context,
		&p_req->params.pts_params.pts,
		(META_PLAYBACK_ORIGIN)p_req->params.pts_params.origin,
		p_packet_time_64,
		p_packet_num_64,
		p_req->params.pts_params.isSearchForward,
		p_req->params.pts_params.maxSearchLength,
		&info.u.convert_data.new_time,
		&info.u.convert_data.new_packet_num);      
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE1_8(
		"called MetaConvertPtsToTimeAndPacket (context=%lu,"
		" pts=(%ld, %lu)) -> %d, newTime=(%ld, %lu),"
		" new packet=(%ld, %lu))",
		p_req->meta_context,
		XI64Hi(&p_req->params.pts_params.pts),
		XI64Low(&p_req->params.pts_params.pts),
		meta_stat,
		XI64Hi(&info.u.convert_data.new_time),
		XI64Low(&info.u.convert_data.new_time),
		XI64Hi(&info.u.convert_data.new_packet_num),
		XI64Low(&info.u.convert_data.new_packet_num));  

	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_CONVERT_PACKET_TO_TIME:
	    
	    if (XI64GR(&p_req->params.packet_params.packetNumber, &ms_zero64))
	    {
		XI64Sub(&p_req->params.packet_params.packetNumber,
			&p_req->params.packet_params.packetNumber,
			&ms_one64);
		XDEBUG_TRACE1_2("ConvertPacketToTime - reduced one from packet "
				"num, as MDI count from 0. new pkt num=[%lu,%ld]",
				XI64Hi(&p_req->params.packet_params.packetNumber),
				XI64Low(&p_req->params.packet_params.packetNumber));
	    }
	    else
	    {
		/* negative or zero - shouldn't happen. 
		   zerp should not happen regularily as MS counts from packet 1.
		   (can happen when value is interpolated)
		   negative would give junk MDI values - so set to zero */
		XDEBUG_WARN1_2("had to convert packet number (%ld, %lu), "
			       "STRANGE!!. set to zero.",
			       XI64Hi(&p_req->params.packet_params.packetNumber),
			       XI64Low(&p_req->params.packet_params.packetNumber));
		p_req->params.packet_params.packetNumber = ms_zero64;
	    }

	    meta_stat = MetaConvertPacket(
		p_req->meta_context,
		p_req->params.packet_params.packetNumber,
		&info.u.convert_data.new_time,
		&info.u.convert_data.new_packet_num);      
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE3_8(
		"called MetaConvertPacket[ToTime](context=%lu,"
		" packetNum=(%ld, %lu)) -> %d, newTime=(%ld, %lu),"
		" packet=(%ld, %lu))",
		p_req->meta_context,
		XI64Hi(&p_req->params.packet_params.packetNumber),
		XI64Low(&p_req->params.packet_params.packetNumber),
		meta_stat,
		XI64Hi(&info.u.convert_data.new_time),
		XI64Low(&info.u.convert_data.new_time),
		XI64Hi(&info.u.convert_data.new_packet_num),
		XI64Low(&info.u.convert_data.new_packet_num));  

	    XI64Add(&p_req->params.packet_params.packetNumber,
		    &p_req->params.packet_params.packetNumber,
		    &ms_one64);
	    XI64Add(&info.u.convert_data.new_packet_num,
		    &info.u.convert_data.new_packet_num,
		    &ms_one64);
	    XDEBUG_TRACE1_6("ConvertPacketToTime - added back one to packet num."
			    " given pkt num=[%lu,%ld]. new pkt num=[%lu,%ld]. "
			    "time=(%ld, %lu)",
			    XI64Hi(&p_req->params.packet_params.packetNumber),
			    XI64Low(&p_req->params.packet_params.packetNumber),
			    XI64Hi(&info.u.convert_data.new_packet_num),
			    XI64Low(&info.u.convert_data.new_packet_num),
			    XI64Hi(&info.u.convert_data.new_time),
			    XI64Low(&info.u.convert_data.new_time));
                
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;
        
        
	case E_REQ_TYPE_META_CONVERT_TIME:
	    meta_stat = MetaMstConvertTime(
		p_req->meta_context,
		p_req->params.time_packet_params.timeOrigin,
		p_req->params.time_packet_params.timeOffset,
		&info.u.convert_data.new_time,
		&info.u.convert_data.new_packet_num);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE3_9("called MetaMstConvertTime(context=%lu, timeOrigin=%d,"
			    " timeOffset=(%ld, %lu)) -> %d, newTime=(%ld, %lu),"
			    " packet=(%ld, %lu))",
			    p_req->meta_context,
			    p_req->params.time_packet_params.timeOrigin,
			    XI64Hi(&p_req->params.time_packet_params.timeOffset),
			    XI64Low(&p_req->params.time_packet_params.timeOffset),
			    meta_stat,
			    XI64Hi(&info.u.convert_data.new_time),
			    XI64Low(&info.u.convert_data.new_time),
			    XI64Hi(&info.u.convert_data.new_packet_num),
			    XI64Low(&info.u.convert_data.new_packet_num));
                                                        
				
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;
        
	case E_REQ_TYPE_META_GET_EDGES_AND_RANGE_TIME_PACKETS:
	    XI64SetLong(&time_offset,0,0);

	    meta_stat = MetaMstConvertTime(
		p_req->meta_context,
		META_ORIGIN_RECORD_BEGIN,
		time_offset,
		&info.u.edges_range_data.bof.time,
		&info.u.edges_range_data.bof.packet_num);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE3_6("called MetaMstConvertTime for BOF (context=%lu, meta_stat = %d"
			    "newTime=(%ld, %lu), newPacket=(%ld, %lu))",
			    p_req->meta_context,
			    meta_stat,
			    XI64Hi(&info.u.edges_range_data.bof.time),
			    XI64Low(&info.u.edges_range_data.bof.time),
			    XI64Hi(&info.u.edges_range_data.bof.packet_num),
			    XI64Low(&info.u.edges_range_data.bof.packet_num));
	    
	    meta_stat = MetaMstConvertTime(
		p_req->meta_context,
		META_ORIGIN_END,
		time_offset,
		&info.u.edges_range_data.eof.time,
		&info.u.edges_range_data.eof.packet_num);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE3_6("called MetaMstConvertTime for EOF (context=%lu, meta_stat = %d"
			    "newTime=(%ld, %lu), newPacket=(%ld, %lu))",
			    p_req->meta_context,
			    meta_stat,
			    XI64Hi(&info.u.edges_range_data.eof.time),
			    XI64Low(&info.u.edges_range_data.eof.time),
			    XI64Hi(&info.u.edges_range_data.eof.packet_num),
			    XI64Low(&info.u.edges_range_data.eof.packet_num));
                                                        
	    meta_stat = MetaMstConvertTime(
                p_req->meta_context,
                p_req->params.range_time_params.time_origin,
                p_req->params.range_time_params.start_time_offset,
                &info.u.edges_range_data.bor.time,
                &info.u.edges_range_data.bor.packet_num);
	    /* invalid range is possible. we dont want to return error
	       but save it as part of the return data. 
	       the caller will handle range conversion error */
	    info.u.edges_range_data.range_status = Convert2MsMetaStatus(meta_stat);

            XDEBUG_TRACE3_9("called MetaMstConvertTime for start range (context=%lu, timeOrigin=%d,"
                            " timeOffset=(%ld, %lu)) -> %d, newTime=(%ld, %lu),"
                            " packet=(%ld, %lu))",
                            p_req->meta_context,
                            p_req->params.range_time_params.time_origin,
                            XI64Hi(&p_req->params.range_time_params.start_time_offset),
                            XI64Low(&p_req->params.range_time_params.start_time_offset),
                            meta_stat,
                            XI64Hi(&info.u.edges_range_data.bor.time),
                            XI64Low(&info.u.edges_range_data.bor.time),
                            XI64Hi(&info.u.edges_range_data.bor.packet_num),
                            XI64Low(&info.u.edges_range_data.bor.packet_num));

	    /* convert end range only if start range is ok */
	    if (info.u.edges_range_data.range_status == MS_META_SUCCESS)
	    {
		meta_stat = MetaMstConvertTime(
		    p_req->meta_context,
		    p_req->params.range_time_params.time_origin,
		    p_req->params.range_time_params.end_time_offset,
		    &info.u.edges_range_data.eor.time,
		    &info.u.edges_range_data.eor.packet_num);
		/* invalid range is possible. we dont want to return error
		   but save it as part of the return data */
		info.u.edges_range_data.range_status = Convert2MsMetaStatus(meta_stat);

		XDEBUG_TRACE3_9("called MetaMstConvertTime for end range (context=%lu, timeOrigin=%d,"
				" timeOffset=(%ld, %lu)) -> %d, newTime=(%ld, %lu),"
				" packet=(%ld, %lu))",
				p_req->meta_context,
				p_req->params.range_time_params.time_origin,
				XI64Hi(&p_req->params.range_time_params.end_time_offset),
				XI64Low(&p_req->params.range_time_params.end_time_offset),
				meta_stat,
				XI64Hi(&info.u.edges_range_data.eor.time),
				XI64Low(&info.u.edges_range_data.eor.time),
				XI64Hi(&info.u.edges_range_data.eor.packet_num),
				XI64Low(&info.u.edges_range_data.eor.packet_num));
	    }
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_CONVERT_BLOCK_BY_END_TIME:
	    /* safety: before any handling invalidate all block info */
	    info.u.convert_block_data.new_end_time         = ms_minus_one64;
	    info.u.convert_block_data.new_end_packet_num   = ms_minus_one64;
	    info.u.convert_block_data.new_start_time       = ms_minus_one64;
	    info.u.convert_block_data.new_start_packet_num = ms_minus_one64;
	    info.u.convert_block_data.has_hit_edge = XFALSE;

	    /* get the *end* of block info (time & packet number) */
	    meta_stat = MetaMstConvertTime(
		p_req->meta_context,
		p_req->params.block_by_end_time_params.timeOrigin,
		p_req->params.block_by_end_time_params.block_end_time,
		&info.u.convert_block_data.new_end_time,
		&info.u.convert_block_data.new_end_packet_num);

	    /* end of block should never be after eof */
	    MS_ASSERT(meta_stat != META_WARN_AFTER_END);

	    XDEBUG_TRACE1_9("block_end: called MetaMstConvertTime(context=%lu, timeOrigin=%d,"
			    " timeOffset=(%ld, %lu)) -> %d, newTime=(%ld, %lu),"
			    " packet=(%ld, %lu))",
			    p_req->meta_context,
			    p_req->params.block_by_end_time_params.timeOrigin,
			    XI64Hi(&p_req->params.block_by_end_time_params.block_end_time),
			    XI64Low(&p_req->params.block_by_end_time_params.block_end_time),
			    meta_stat,
			    XI64Hi(&info.u.convert_block_data.new_end_time),
			    XI64Low(&info.u.convert_block_data.new_end_time),
			    XI64Hi(&info.u.convert_block_data.new_end_packet_num),
			    XI64Low(&info.u.convert_block_data.new_end_packet_num));
	    
	    if(IS_META_FAILURE(meta_stat))
	    {		
		/* if convertion really failed - no point in continuing */
		XDEBUG_ERR1_1("convert block end: failed to convert time "
			      "to pkt, %d", meta_stat);
		MS_ASSERT_ZERO("MetaMstConvertTime convert block end failed");
	    }
	    else if((meta_stat == META_WARN_BEFORE_BEGIN) ||
		    (XI64Equal0(&info.u.convert_block_data.new_end_packet_num)))
	    {
		/* if end of block is before beginning, no point in continuing */
		XDEBUG_TRACE1_0("hit bof or before bof at block's end.");
		/* if end_packet is zero, considered as  bof */
		meta_stat = META_WARN_BEFORE_BEGIN;
	    }
	    else
	    {
		/* now get *start* of block info (time & packet_number) */
		/* start_packet_num = end_packet_num - block_size_in_packets + 1 */

		XI64SetLong(&block_size_in_packets64, 
			    0,
			    p_req->params.block_by_end_time_params.block_size_in_packets);
		/* using the new_end_packet_num value: if it was WARN_AFTER_END,
		   the block will be computed according to corrected values */
		XI64Sub(&packet_num,  
			&info.u.convert_block_data.new_end_packet_num,
			&block_size_in_packets64);

		/* add one as the packet numbers are inclusive */
		XI64Add(&packet_num , &packet_num, &ms_one64);
		XDEBUG_TRACE1_0("ConvertBlock: added one packet to block_start:");
		
		if(XI64Negative(&packet_num))
		{
		    XDEBUG_WARN2_2("beginning of smooth rewind block is negative" 
				   " (%ld,%lu), trimming to zero.",
				   XI64Hi(&packet_num),
				   XI64Low(&packet_num));
		    /* No such thing a negative packet number. Trim to zero */
		    packet_num = ms_zero64;
		    info.u.convert_block_data.has_hit_edge = XTRUE;
		}
		    
		/* convert start block packet num to time */
		temp_meta_stat = MetaConvertPacket(
		    p_req->meta_context,
		    packet_num,   /* start_packet_number */
		    &info.u.convert_block_data.new_start_time,
		    &info.u.convert_block_data.new_start_packet_num);
		
		XDEBUG_TRACE1_8(
		    "block_start: called MetaConvertPacket[ToTime](context=%lu,"
		    " packetNum=(%ld, %lu)) -> %d, newTime=(%ld, %lu),"
		    " packet=(%ld, %lu))",
		    p_req->meta_context,
		    XI64Hi(&packet_num),
		    XI64Low(&packet_num),
		    temp_meta_stat,
		    XI64Hi(&info.u.convert_block_data.new_start_time),
		    XI64Low(&info.u.convert_block_data.new_start_time),
		    XI64Hi(&info.u.convert_block_data.new_start_packet_num),
		    XI64Low(&info.u.convert_block_data.new_start_packet_num));  
		
		if (temp_meta_stat == META_WARN_BEFORE_BEGIN)
		{
		    /* mark that we hit an edge (BOF) */
		    info.u.convert_block_data.has_hit_edge = XTRUE;
		}
		
		/* how fun, let's compute what is the correct status to return:
		   if we are here, previous status wasn't failure.
		   check if previous status should be overridden */
		if (IS_META_FAILURE(temp_meta_stat))
		{
		    /* in case of failure, override previous warn/ok status */
		    meta_stat = temp_meta_stat;
		    XDEBUG_ERR1_1("convert block start: failed to convert pkt "
				   "to time, %d", meta_stat);
		    MS_ASSERT_ZERO("MetaConvertPacket[ToTime] for block end failed");
		}
		else /* convertion of block_start succeeded or was before BOF */
		{
		    /* Now, check if block start should be limited beause of max time */
		    XI64Sub(&block_time_64,
			    &info.u.convert_block_data.new_end_time,
			    &info.u.convert_block_data.new_start_time);
		    
		    if(XI64GR(&block_time_64, 
			      &p_req->params.block_by_end_time_params.max_block_time))
		    {
			/* Low bit rate stream: block size is bigger than max time:
			   we'll increase the block start time, so block will be of max time */
			/* block_start_time = block_end_time - max_block_time */
			XI64Sub(&block_start_time,
				&info.u.convert_block_data.new_end_time,
				&p_req->params.block_by_end_time_params.max_block_time);
			{
			    /* change the *start* block info (we need packet number) */
			    temp_meta_stat = MetaMstConvertTime(
				p_req->meta_context,
				p_req->params.block_by_end_time_params.timeOrigin,
				block_start_time,
				&info.u.convert_block_data.new_start_time,
				&info.u.convert_block_data.new_start_packet_num);
			    
			    /* while increasing begin of block, impossible to hit edge */
			    info.u.convert_block_data.has_hit_edge = XFALSE;
			    if(IS_META_WARNING(temp_meta_stat))
			    {
				/* impossible to hit edge at this point */
				XDEBUG_ASSERT_ZERO("inconsistency detected in MDI info");
				info.u.convert_block_data.has_hit_edge = XTRUE;
			    }
			    
			    XDEBUG_TRACE1_9("block_start: [overridden] called MetaMstConvertTime"
					    "(context=%lu, timeOrigin=%d, timeOffset=(%ld, %lu)) "
					    "-> %d, newTime=(%ld, %lu), packet=(%ld, %lu))",
					    p_req->meta_context,
					    p_req->params.block_by_end_time_params.timeOrigin,
					    XI64Hi(&block_start_time), XI64Low(&block_start_time),
					    temp_meta_stat,
					    XI64Hi(&info.u.convert_block_data.new_start_time),
					    XI64Low(&info.u.convert_block_data.new_start_time),
					    XI64Hi(&info.u.convert_block_data.new_start_packet_num),
					    XI64Low(&info.u.convert_block_data.new_start_packet_num));
			    
			    if(IS_META_FAILURE(temp_meta_stat))
			    {		
				/* in case of failure, override previous warn/ok status */
				meta_stat = temp_meta_stat;
				XDEBUG_ERR1_1("convert block start: failed to convert time "
					      "to pkt, %d", temp_meta_stat);
				MS_ASSERT_ZERO("MetaMstConvertTime convert block end failed");
			    }
			}
		    }
		}
	    }
	    /* Note: META_WARN_BEFORE_BEGIN will be returned only if ALL the 
	       block is before begin. If partial block can be given, it will be
	       returned with status ok */	       
	    info.meta_context = p_req->meta_context;
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
	    XDEBUG_TRACE1_2("returned meta_stat=%d, info.ms_meta_status=%s.", 
			    meta_stat, 
			    MsMetaStatusToString(info.ms_meta_status));
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_CONVERT_TIME_ARRAY:
	    for (i=0;
		 i < p_req->params.time_packet_array_params.requestedTimeEntriesCount;
		 i++)
	    {

		/*
		  We can increment the number now, since any result (even BOF/EOF)
		  is valid. Also if we increment in the end - we may miss it because
		  of a break 
		*/
		returned_entries_count++ ;
		meta_stat = MetaMstConvertTime(
		    p_req->meta_context,
		    p_req->params.time_packet_array_params.timeOrigin,
		    p_req->params.time_packet_array_params.pTimeOffsetsArray[i],
		    &(p_req->params.time_packet_array_params.pNewTimeEntriesArray[i]),
		    &(p_req->params.time_packet_array_params.pNewPacketEntriesArray[i]));
		info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

		XDEBUG_TRACE3_9( 
				     
		    "called MetaMstConvertTime(context=%lu, timeOrigin=%d,"
		    " timeOffset=(%ld, %lu)) -> %d, newTime=(%ld, %lu),"
		    " packet=(%ld, %lu))",
		    p_req->meta_context,
		    p_req->params.time_packet_array_params.timeOrigin,
		    XI64Hi(&(p_req->params.time_packet_array_params.pTimeOffsetsArray[i])),
		    XI64Low(&(p_req->params.time_packet_array_params.pTimeOffsetsArray[i])),
		    meta_stat,
		    XI64Hi(&(p_req->params.time_packet_array_params.pNewTimeEntriesArray[i])),
		    XI64Low(&(p_req->params.time_packet_array_params.pNewTimeEntriesArray[i])),
		    XI64Hi(&(p_req->params.time_packet_array_params.pNewPacketEntriesArray[i])),
		    XI64Low(&(p_req->params.time_packet_array_params.pNewPacketEntriesArray[i])));

		if (info.ms_meta_status != MS_META_SUCCESS)
		{
		    XDEBUG_TRACE2_1("failed to convert time ot pkt, %d",
				    info.ms_meta_status);  
		    break;
		}
	    }			
	    info.meta_context = p_req->meta_context;
	    *(p_req->params.time_packet_array_params.pReturnedEntriesCount) =	
		returned_entries_count;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;


	case E_REQ_TYPE_META_SET_PLAYBACK_TIME:
	    meta_stat = MetaSetPlaybackTime(
		p_req->meta_context,
		p_req->params.time_packet_params.timeOrigin,
		p_req->params.time_packet_params.timeOffset,
		&info.u.set_playback_time_data.new_time,
		&info.u.set_playback_time_data.new_packet_num);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE3_9("called MetaSetPlaybackTime(context=%lu, "
			    "timeOrigin=%d, timeOffset=(%ld, %lu)) -> %d,"
			    " newTime=(%ld, %lu), packet=(%ld, %lu))",
			    p_req->meta_context,
			    p_req->params.time_packet_params.timeOrigin,
			    XI64Hi(&p_req->params.time_packet_params.timeOffset),
			    XI64Low(&p_req->params.time_packet_params.timeOffset),
			    meta_stat,
			    XI64Hi(&info.u.set_playback_time_data.new_time),
			    XI64Low(&info.u.set_playback_time_data.new_time),
			    XI64Hi(&info.u.set_playback_time_data.new_packet_num),
			    XI64Low(&info.u.set_playback_time_data.new_packet_num));
				
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_REQUEST_PLAYBACK_RANGE:
#if defined(FUSION_MDI)
	    /*
	      In Fusion MDI, we do not call this function and MDI
	      do not expose it
	    */
	    info.ms_meta_status = MS_META_FAILURE;
#else /* LEGACY_MDI */
	    meta_stat = MetaRequestPlaybackRange(
		p_req->meta_context,
		p_req->params.range_params.rangeStart,
		p_req->params.range_params.rangeLength);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE2_6("called MetaRequestPlaybackRange(context=%lu,"
			    " rangeStart=(%ld, %lu),"
			    " rangeLength=(%ld, %lu)) -> %d)",
			    p_req->meta_context,
			    XI64Hi(&p_req->params.range_params.rangeStart),
			    XI64Low(&p_req->params.range_params.rangeStart),
			    XI64Hi(&p_req->params.range_params.rangeLength),
			    XI64Low(&p_req->params.range_params.rangeLength),
			    meta_stat);
                                
	    info.meta_context = p_req->meta_context;
#endif
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_REPORT_PLAYBACK_SPEED:
#if defined(FUSION_MDI)
	    /*
	      In Fusion MDI, we do not call this function and MDI
	      do not expose it
	    */
	    info.ms_meta_status = MS_META_FAILURE;
#else /* LEGACY_MDI */
	    /*
	      when working with regular MDI we report the playback speed
	    */
	    meta_stat = MetaMstReportPlaybackSpeed(
		p_req->meta_context,
		p_req->params.speed_params.playbackSpeed);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
	    
	    XDEBUG_TRACE2_3("called MetaMstReportPlaybackSpeed(context=%lu, "
			    "speed=%d) ->%d",
			    p_req->meta_context,
			    p_req->params.speed_params.playbackSpeed,
			    meta_stat);
				
	    info.meta_context = p_req->meta_context;
#endif
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_REPORT_STREAM_BITRATE:
	{
	    /*
	       calculate the bitrate (in Kbit per sec) according to the below calculation: 

                 (endPacket - startPacket ) *188 * 8 /(1024)
	     ( ---------------------------------------------------- ) * 1000
         	       (endTime   - startTime) 
	    */
	    XI64        start_packet_num64, end_packet_num64;   
	    XI64        data_diff64; 
	    XI64        start_time64, end_time64;
	    XI64        time_diff64; 
	    XI64        bit_factor64;
	    XI64        kbit_factor64; 
	    XI64        sec_factor64 ; 
	    XI64        kbit_per_milli64;
	    XI64        kbit_per_sec64;
	    long          high_bitrate; 
	    unsigned long low_bitrate = 0; 

	    /* retrieve startPacket ,  startTime */
	    meta_stat = MetaMstConvertTime(
		p_req->meta_context,
		(int)META_ORIGIN_RECORD_BEGIN, /*time origin*/ 
		ms_zero64, /*time offset*/
		&start_time64,
		&start_packet_num64);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE1_5("called MetaMstConvertTime : context=%lu, timeOrigin=BEGIN,"
			    " timeOffset=0  , startTime=(%ld, %lu),"
			    " startPacket=(%ld, %lu))",
			    p_req->meta_context,
			    XI64Hi(&start_time64),
			    XI64Low(&start_time64),
			    XI64Hi(&start_packet_num64),
			    XI64Low(&start_packet_num64));
               
	    if ((info.ms_meta_status == MS_META_SUCCESS) ||
		(info.ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
		(info.ms_meta_status == MS_META_WARN_AFTER_END))
	    {
		/* retrieve endPacket ,  endTime */
		meta_stat = MetaMstConvertTime(
		    p_req->meta_context,
		    (int)META_ORIGIN_END, /*time origin*/ 
		    ms_zero64, /*time offset*/
		    &end_time64,
		    &end_packet_num64);
		info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
		
		XDEBUG_TRACE1_5("called MetaMstConvertTime(context=%lu, timeOrigin=END,"
				" timeOffset=0 , endTime=(%ld, %lu),"
				" endPacket=(%ld, %lu))",
				p_req->meta_context,
				XI64Hi(&end_time64),
				XI64Low(&end_time64),
				XI64Hi(&end_packet_num64),
				XI64Low(&end_packet_num64));
		
		if ((info.ms_meta_status == MS_META_SUCCESS) ||
		    (info.ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
		    (info.ms_meta_status == MS_META_WARN_AFTER_END))
		{		    
		    MS_ASSERT(XI64GE(&end_packet_num64 , &start_packet_num64)); 
		    /* end_time of record cannot be smaller than start_time of record */
		    MS_ASSERT(XI64GE(&end_time64 , &start_time64)); 
		    
		    if (XI64GR(&end_time64, &start_time64))
		    {
			/* data_diff64 = end_packet64 - start_packet64 */
			XI64Sub(&data_diff64  , &end_packet_num64 , &start_packet_num64); 
			/* conversion factor from packet to bit */
			XI64SetLong (&bit_factor64 , 0 , 188*8); 
			/* calc in bit : packet_diff * 188 * 8 */
			XI64Mul(&data_diff64 , &bit_factor64 , &data_diff64) ; 
			
			XI64SetLong(&kbit_factor64 , 0 , 1024) ; 
			/* now we have kbit quantum */
			XI64Div(&data_diff64 , &data_diff64 , &kbit_factor64); 
			
			/* endTime - startTime */	    
			XI64Sub(&time_diff64 , &end_time64, &start_time64); 
			
			/* kilo bit per milli */
			XI64Div(&kbit_per_milli64 , &data_diff64, &time_diff64);
			
			/*milli to sec factor*/
			XI64SetLong(&sec_factor64, 0, 1000); 
			
			/* convert from bitrate in milli to bitrate in sec */
			XI64Mul(&kbit_per_sec64, &kbit_per_milli64, &sec_factor64);
			
			XI64GetLong(&kbit_per_sec64 , &high_bitrate, &low_bitrate);
			
			MS_ASSERT(high_bitrate == 0);
		    } 
		    else /* end_time == start_time */
		    {
			XDEBUG_TRACE1_5("context=%lu: bitrate is 0, start_time=[%ld, %lu] equal to "
					"end_time=[%ld, %lu].",
					p_req->meta_context,
					XI64Hi(&end_time64),
					XI64Low(&end_time64),
					XI64Hi(&start_time64),
					XI64Low(&start_time64));
			low_bitrate = 0;
		    }
		}
	    }
	    /* constuct a message */
	    info.u.get_bitrate_data.kbitrate_data = low_bitrate; 
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;
	}
	case E_REQ_TYPE_META_GET_NEXT_ENTRIES:
	    meta_stat = MetaGetNextEntriesByType	(
		p_req->meta_context,
		p_req->params.entries_params.requestedEntryCountForward,
		p_req->params.entries_params.type,
		XNULL,  /* MDI new version requires null pointer in this param */
		p_req->params.entries_params.timeOrigin,
		p_req->params.entries_params.timeOffset,
		p_req->params.entries_params.pEntryArrayForward,
		p_req->params.entries_params.pReturnedEntryCountForward);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE3_7(
		"called MetaGetNextEntriesByType(context=%lu,"
		" entries_count=%d, time_origin=%d, time_offset="
		"(%ld, %lu)) -> %d, entries_returned=%d",
		p_req->meta_context,
		p_req->params.entries_params.requestedEntryCountForward,
		p_req->params.entries_params.timeOrigin,
		XI64Hi(&p_req->params.entries_params.timeOffset),
		XI64Low(&p_req->params.entries_params.timeOffset),
		meta_stat,
		*p_req->params.entries_params.pReturnedEntryCountForward);
                
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_GET_PREVIOUS_ENTRIES:
	    meta_stat = MetaGetPreviousEntriesByType	(
		p_req->meta_context,
		p_req->params.entries_params.requestedEntryCountBackward,
		p_req->params.entries_params.type,
		XNULL,/* MDI new version requires null pointer in this param */
		p_req->params.entries_params.timeOrigin,
		p_req->params.entries_params.timeOffset,
		p_req->params.entries_params.pEntryArrayBackward,
		p_req->params.entries_params.pReturnedEntryCountBackward);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE3_7(
		"called MetaGetPreviousEntriesByType(context=%lu, "
		"entries_count=%d, time_origin=%d, "
		"time_offset=(%ld, %lu)) -> %d, entries_returned=%d",
		p_req->meta_context,
		p_req->params.entries_params.requestedEntryCountBackward,
		p_req->params.entries_params.timeOrigin,
		XI64Hi(&p_req->params.entries_params.timeOffset),
		XI64Low(&p_req->params.entries_params.timeOffset),
		meta_stat,
		*p_req->params.entries_params.pReturnedEntryCountBackward);
				
	    info.meta_context = p_req->meta_context;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;
	    
	case E_REQ_TYPE_META_GET_NEXT_AND_PREVIOUS_ENTRIES:
	    info.ms_meta_status = MS_META_SUCCESS;
	    info.meta_context = p_req->meta_context;
	    
	    if (p_req->params.entries_params.requestedEntryCountForward > 0)
	    {
		meta_stat = MetaGetNextEntriesByType	(
		    p_req->meta_context,
		    p_req->params.entries_params.requestedEntryCountForward,
		    p_req->params.entries_params.type,
		    XNULL,/* MDI new version requires null pointer here */
		    p_req->params.entries_params.timeOrigin,
		    p_req->params.entries_params.timeOffset,
		    p_req->params.entries_params.pEntryArrayForward,
		    p_req->params.entries_params.pReturnedEntryCountForward);
		info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

		XDEBUG_TRACE3_7(
		    "called MetaGetNextEntriesByType(context=%lu,"
		    " entries_count=%d, time_origin=%d, time_offset="
		    "(%ld, %lu)) -> %d, entries_returned=%d",
		    p_req->meta_context,
		    p_req->params.entries_params.requestedEntryCountForward,
		    p_req->params.entries_params.timeOrigin,
		    XI64Hi(&p_req->params.entries_params.timeOffset),
		    XI64Low(&p_req->params.entries_params.timeOffset),
		    meta_stat,
		    *p_req->params.entries_params.pReturnedEntryCountForward);
	    }
	    
	    if ((info.ms_meta_status == MS_META_SUCCESS) && 
		(p_req->params.entries_params.requestedEntryCountBackward > 0))
	    {
		meta_stat = MetaGetPreviousEntriesByType	(
		    p_req->meta_context,
		    p_req->params.entries_params.requestedEntryCountBackward,
		    p_req->params.entries_params.type,
		    XNULL,/* MDI new version requires null pointer here */
		    p_req->params.entries_params.timeOrigin,
		    p_req->params.entries_params.timeOffset,
		    p_req->params.entries_params.pEntryArrayBackward,
		    p_req->params.entries_params.pReturnedEntryCountBackward);
		info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

		XDEBUG_TRACE3_7(
		    "called MetaGetPreviousEntriesByType(context=%lu, "
		    "entries_count=%d, time_origin=%d, time_offset=(%ld, %lu))"
		    " -> %d, entries_returned=%d",
		    p_req->meta_context,
		    p_req->params.entries_params.requestedEntryCountBackward,
		    p_req->params.entries_params.timeOrigin,
		    XI64Hi(&p_req->params.entries_params.timeOffset),
		    XI64Low(&p_req->params.entries_params.timeOffset),
		    meta_stat,
		    *p_req->params.entries_params.pReturnedEntryCountBackward);
	    }
	    
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_META_GET_STREAM_INFO:
#if defined(FUSION_MDI)
	    /*
	      This function is not suppoted in Fusion MDI 
	      return error
	    */
	    info.ms_meta_status = MS_META_FAILURE;
	    MS_ASSERT_ZERO("Get stream info not supported in Fusion MDI");
#else /* LEGACY_MDI */
	    /* In regular MDI - call meta_srv to get the info */
	    info.u.get_stream_info_data.ms_status = MSUTILS_GetDirName(
		(char*)p_req->params.stream_info_params.directoryHandle, dir);

	    meta_stat = MetaSrvGetPacketSizeByDir(
		(META_FILE_DIR)dir,
		&info.u.get_stream_info_data.packet_size);
	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat);

	    XDEBUG_TRACE3_2("called MetaSrvGetPacketSizeByDir(directoryHandle=%s"
			    ", *pPacketSizeLen=%d",
			    dir,
			    &info.u.get_stream_info_data.packet_size);
		
	    if (info.ms_meta_status == META_SUCCESS && 
		info.u.get_stream_info_data.ms_status == MS_STATUS_OK) 
	    {
		meta_stat = MetaSrvGetVideoEncodingTypeByDir(
		    (META_FILE_DIR)dir,
		    &info.u.get_stream_info_data.video_encoding_type);
		info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
		
		XDEBUG_TRACE3_2("called MetaSrvGetVideoEncodingTypeByDir("
				"directoryHandle=%s, *pVideoEncodingType=%d",
				p_req->params.stream_info_params.directoryHandle,
				&info.u.get_stream_info_data.video_encoding_type);
	    }				
#endif
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA)

	case E_REQ_TYPE_OPEN_DRM_INDEX:
#if defined(FUSION_MDI)
	    info.ms_meta_status = HandleOpenDRMIndex(
		p_req->params.open_drm_index_params.xconnection,
		p_req->params.open_drm_index_params.index_name,
		&info.u.drm_data.handle);

	    SendResponse(p_req->callback_func, p_req->user_data, &info);
#elif MS_ENABLE_EVOLUTION_DRM_RECORD_PB
		info.ms_meta_status = HandleOpenDRMIndex(p_req->meta_context);

		SendResponse(p_req->callback_func, p_req->user_data, &info);
#else
	    XDEBUG_ERR1_0("MS_ENABLE_DRM_WITH_CRYPTO_DMA is not defined or not in Fusion system, cannot handle request");
		info.ms_meta_status	= MS_META_FAILURE;
		SendResponse(p_req->callback_func, p_req->user_data, &info);
#endif
	    break;

	case E_REQ_TYPE_CREATE_DRM_INDEX:
#if defined(FUSION_MDI)
	    info.ms_meta_status = HandleCreateDRMIndex(
		p_req->params.open_drm_index_params.xconnection,
		p_req->params.open_drm_index_params.index_name,
		&info.u.drm_data.handle);

	    SendResponse(p_req->callback_func, p_req->user_data, &info);

#elif MS_ENABLE_EVOLUTION_DRM_RECORD_PB
		info.ms_meta_status = HandleCreateDRMIndex(p_req->meta_context);

		SendResponse(p_req->callback_func, p_req->user_data, &info);
#else
	    XDEBUG_ERR1_0("MS_ENABLE_DRM_WITH_CRYPTO_DMA is not defined or not in Fusion system, cannot handle request");
		info.ms_meta_status	= MS_META_FAILURE;
		SendResponse(p_req->callback_func, p_req->user_data, &info);

#endif
	    break;

	case E_REQ_TYPE_STORE_DRM_INDEX:
#if defined(FUSION_MDI)
	    info.ms_meta_status = HandleStoreDRMIndexByPacket(
		p_req->params.store_drm_index_params.indexer_handle,
		p_req->params.store_drm_index_params.data_length,
		p_req->params.store_drm_index_params.p_data,
		p_req->params.store_drm_index_params.packet_number);
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
#elif MS_ENABLE_EVOLUTION_DRM_RECORD_PB
			    info.ms_meta_status = HandleStoreDRMIndexByPacket(
		p_req->params.store_drm_index_params.indexer_handle.context,
		p_req->params.store_drm_index_params.data_length,
		p_req->params.store_drm_index_params.p_data,
		p_req->params.store_drm_index_params.packet_number);

		SendResponse(p_req->callback_func, p_req->user_data, &info);
#else
	    XDEBUG_ERR1_0("MS_ENABLE_DRM_WITH_CRYPTO_DMA is not defined or not in Fusion system, cannot handle request");
		info.ms_meta_status	= MS_META_FAILURE;
		SendResponse(p_req->callback_func, p_req->user_data, &info);
#endif
	    break;

	case E_REQ_TYPE_GET_FIRST_DRM_INDEX:
#if defined(FUSION_MDI)
	    info.ms_meta_status = HandleGetFirstDRMIndex(
		p_req->params.get_first_drm_index_params.indexer_handle,
		p_req->params.get_first_drm_index_params.data_length,
		p_req->params.get_first_drm_index_params.p_data,
		&info.u.get_drm_index_data.data_length);
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
#elif MS_ENABLE_EVOLUTION_DRM_RECORD_PB
	      	    info.ms_meta_status = HandleGetFirstDRMIndex(
		p_req->params.get_first_drm_index_params.indexer_handle.context,
		p_req->params.get_first_drm_index_params.data_length,
		p_req->params.get_first_drm_index_params.p_data,
		&info.u.get_drm_index_data.data_length);
		SendResponse(p_req->callback_func, p_req->user_data, &info);
#else
	    XDEBUG_ERR1_0("MS_ENABLE_DRM_WITH_CRYPTO_DMA is not defined or not in Fusion system, cannot handle request");
		info.ms_meta_status	= MS_META_FAILURE;
		SendResponse(p_req->callback_func, p_req->user_data, &info);
#endif
	    break;

	case E_REQ_TYPE_GET_NEXT_AND_PREV_DRM_LICENSE:
#if defined(FUSION_MDI)
            info.ms_meta_status = HandleGetNextAndPrevDRMLicense(
		p_req->params.get_next_and_prev_drm_license_params.indexer_handle,
		p_req->params.get_next_and_prev_drm_license_params.query_next,
		p_req->params.get_next_and_prev_drm_license_params.query_prev,
		&info.u.get_next_prev_drm_license);
            SendResponse(p_req->callback_func, p_req->user_data, &info);
#elif MS_ENABLE_EVOLUTION_DRM_RECORD_PB
            info.ms_meta_status = HandleGetNextAndPrevDRMLicense(
		p_req->params.get_next_and_prev_drm_license_params.indexer_handle.context,
		p_req->params.get_next_and_prev_drm_license_params.query_next,
		p_req->params.get_next_and_prev_drm_license_params.query_prev,
		&info.u.get_next_prev_drm_license);
		SendResponse(p_req->callback_func, p_req->user_data, &info);
#else
	    XDEBUG_ERR1_0("MS_ENABLE_DRM_WITH_CRYPTO_DMA is not defined or not in Fusion system, cannot handle request");
		info.ms_meta_status	= MS_META_FAILURE;
		SendResponse(p_req->callback_func, p_req->user_data, &info);
#endif
            break;

	case E_REQ_TYPE_CLOSE_DRM_INDEX:
#if defined(FUSION_MDI)
	    info.ms_meta_status = HandleCloseDRMIndex(
		p_req->params.close_drm_index_params.indexer_handle);
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
#elif MS_ENABLE_EVOLUTION_DRM_RECORD_PB
		info.ms_meta_status = HandleCloseDRMIndex(
		p_req->params.close_drm_index_params.indexer_handle.context);

		SendResponse(p_req->callback_func, p_req->user_data, &info);
#else
	    XDEBUG_ERR1_0("MS_ENABLE_DRM_WITH_CRYPTO_DMA is not defined or not in Fusion system, cannot handle request");
		info.ms_meta_status	= MS_META_FAILURE;
		SendResponse(p_req->callback_func, p_req->user_data, &info);
#endif
	    break;

	case E_REQ_TYPE_REGISTER_DRM_LICENSE_LISTENER:
#if defined(FUSION_MDI)
            info.ms_meta_status = HandleRegisterLicenseListener(
                p_req->params.register_drm_license_listener_params.indexer_handle,
		p_req->params.register_drm_license_listener_params.license_listener,
		p_req->params.register_drm_license_listener_params.cookie);
            SendResponse(p_req->callback_func, p_req->user_data, &info);
#elif MS_ENABLE_EVOLUTION_DRM_RECORD_PB
		info.ms_meta_status = HandleRegisterLicenseListener(
			p_req->params.register_drm_license_listener_params.indexer_handle.context,
			p_req->params.register_drm_license_listener_params.license_listener,
			p_req->params.register_drm_license_listener_params.cookie);

		SendResponse(p_req->callback_func, p_req->user_data, &info);
#else
	    XDEBUG_ERR1_0("MS_ENABLE_DRM_WITH_CRYPTO_DMA is not defined or not in Fusion system, cannot handle request");
		info.ms_meta_status	= MS_META_FAILURE;
		SendResponse(p_req->callback_func, p_req->user_data, &info);
#endif
            break;

	case E_REQ_TYPE_UNREGISTER_DRM_LICENSE_LISTENER:
#if defined(FUSION_MDI)
            info.ms_meta_status = HandleUnRegisterLicenseListener(
                p_req->params.unregister_drm_license_listener_params.indexer_handle);
            SendResponse(p_req->callback_func, p_req->user_data, &info);
#elif MS_ENABLE_EVOLUTION_DRM_RECORD_PB
	     info.ms_meta_status = HandleUnRegisterLicenseListener(
                p_req->params.unregister_drm_license_listener_params.indexer_handle.context);

		SendResponse(p_req->callback_func, p_req->user_data, &info);
#else
	       XDEBUG_ERR1_0("MS_ENABLE_DRM_WITH_CRYPTO_DMA is not defined or not in Fusion system, cannot handle request");
		info.ms_meta_status	= MS_META_FAILURE;
		SendResponse(p_req->callback_func, p_req->user_data, &info);
#endif
            break;

#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */

	case E_REQ_TYPE_COORDINATE_FIRST_PACKET:

#ifdef ENABLE_MDI_RECORD_SYNC
	    if (XI64GR(p_req->params.coordinate_first_packet.p_suggested_packet, &ms_zero64))
	    {
		XI64Sub(p_req->params.coordinate_first_packet.p_suggested_packet,
			p_req->params.coordinate_first_packet.p_suggested_packet,
			&ms_one64);
		XDEBUG_TRACE1_2("MetaMstCoordinateFirstAvailablePacket - reduced one from packet "
				"num, as MDI count from 0. new pkt num=[%lu,%ld]",
				XI64Hi(p_req->params.coordinate_first_packet.p_suggested_packet),
				XI64Low(p_req->params.coordinate_first_packet.p_suggested_packet));
	    }
	    else
	    {
		/* negative or zero - shouldn't happen. 
		   zerp should not happen regularily as MS counts from packet 1.
		   (can happen when value is interpolated)
		   negative would give junk MDI values - so set to zero */
		XDEBUG_WARN1_2("had to coordinate_first_packet (%ld, %lu), "
			       "STRANGE!!. set to zero.",
			       XI64Hi(p_req->params.coordinate_first_packet.p_suggested_packet),
			       XI64Low(p_req->params.coordinate_first_packet.p_suggested_packet));
		*p_req->params.coordinate_first_packet.p_suggested_packet = ms_zero64;
	    }


	    meta_stat = MetaMstCoordinateFirstAvailablePacket (
		p_req->meta_context,
		p_req->params.coordinate_first_packet.p_suggested_packet,
		p_req->params.coordinate_first_packet.skip_interval,
		&info.u.synced_packet.packet);
	    XDEBUG_TRACE1_4("Called MetaMstCoordinateFirstAvailablePacket with suggested packet "
			    "(%ld, %lu) , MDI returned with (%ld, %lu)) ",
			    XI64Hi(p_req->params.coordinate_first_packet.p_suggested_packet),
			    XI64Low(p_req->params.coordinate_first_packet.p_suggested_packet),
			    XI64Hi(&info.u.synced_packet.packet),
			    XI64Low(&info.u.synced_packet.packet)); 

	    XI64Add(p_req->params.coordinate_first_packet.p_suggested_packet,
		    p_req->params.coordinate_first_packet.p_suggested_packet,
		    &ms_one64);
	    XI64Add(&info.u.synced_packet.packet,
		    &info.u.synced_packet.packet,
		    &ms_one64);

	    XDEBUG_TRACE1_4("Called MetaMstCoordinateFirstAvailablePacket added back one to packet num "
			    "with suggested packet (%ld, %lu) , MDI returned with (%ld, %lu)) ",
			    XI64Hi(p_req->params.coordinate_first_packet.p_suggested_packet),
			    XI64Low(p_req->params.coordinate_first_packet.p_suggested_packet),
			    XI64Hi(&info.u.synced_packet.packet),
			    XI64Low(&info.u.synced_packet.packet)); 

	    info.ms_meta_status =  Convert2MsMetaStatus(meta_stat);
	    SendResponse(p_req->callback_func, p_req->user_data, &info);

#else
	    MS_ASSERT_ZERO("MDI API for MetaMstCoordinateFirstAvailablePacket isn't supported in this profile");
	    info.ms_meta_status =  MS_META_FAILURE;
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
#endif
	    break; 

	case E_REQ_TYPE_META_COORDINATE_PMT_INSERTION:
	    
	    info.ms_meta_status = MS_META_SUCCESS;
	    
	    /* init the final packetnumber to the same one suggested by MS for case of MDI failure */
	    XI64Set(&info.u.pmt_insertion_data.final_packet_num64,
		    &p_req->params.pmt_insertion_params.suggested_packet64);	    
	    
/* afisher: @todo  uncomment this MDI call once there is ready MDI baseline supporting this API */	    
/* 	    meta_stat =  MetaMstCoordinatePmtInsertionPacket(p_req->meta_context, */
/* 							     &p_req->params.pmt_insertion_params.suggested_packet64, */
/* 							     p_req->params.pmt_insertion_params.packet_jump_interval, */
/* 							     p_req->params.pmt_insertion_params.pmt_blob_size, */
/* 							     &info.u.pmt_insertion_data.final_packet_num64);	   	    	    	    	     */
	    
/* 	    info.ms_meta_status = Convert2MsMetaStatus(meta_stat); */
	    
	    XDEBUG_TRACE1_6("called MetaMstCoordinatePmtInsertionPacket("
			    "suggested_packet64=(%ld, %lu), packet_jump_interval=%lu, pmt_blob_size=%lu, final_packet_num64=(%ld, %lu)",
			    XI64Hi(&p_req->params.pmt_insertion_params.suggested_packet64),
			    XI64Low(&p_req->params.pmt_insertion_params.suggested_packet64),
			    p_req->params.pmt_insertion_params.packet_jump_interval,
			    p_req->params.pmt_insertion_params.pmt_blob_size,
			    XI64Hi(&info.u.pmt_insertion_data.final_packet_num64),
			    XI64Low(&info.u.pmt_insertion_data.final_packet_num64));	    
	    
	    SendResponse(p_req->callback_func, p_req->user_data, &info);
	    break;

	case E_REQ_TYPE_COORDINATE_LAST_PACKET:

#ifdef ENABLE_MDI_RECORD_SYNC
	    meta_stat = MetaMstStopRecAtLastRaspEvent (
		p_req->meta_context,
		p_req->params.coordinate_last_packet.stop_rec_packet_notify);
	    XDEBUG_WARN1_0("called MetaMstStopRecAtLastRaspEvent, waiting for callback");

#else
	    MS_ASSERT_ZERO("MDI API for MetaMstStopRecAtLastRaspEvent isn't supported in this profile");
	    info.ms_meta_status =  MS_META_FAILURE;
	    /* maybe call 
	       p_req->params.coordinate_last_packet.stop_rec_packet_notify(error)
	       
	    */
#endif

	    break;
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
	case E_REQ_TYPE_OPEN_LIVE_TO_NET_SESSION:
		meta_stat = MetaLiveToNetOpenSession(
						p_req->params.start_params.connectionHandle,
						ConvertMSEncryptionType2MDI(p_req->params.start_params.contentEncryptionType),
						LiveToNetStartNotifyCb,
						NULL,
						NULL,
						&info.meta_context);
		info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
		SendResponse(p_req->callback_func, p_req->user_data, &info);
		break;

	case E_REQ_TYPE_CLOSE_LIVE_TO_NET_SESSION:
		meta_stat = MetaLiveToNetCloseSession(p_req->meta_context);
		info.ms_meta_status = Convert2MsMetaStatus(meta_stat);
		info.meta_context = p_req->meta_context;
		SendResponse(p_req->callback_func, p_req->user_data, &info);
		break;
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
	case E_REQ_TYPE_TERMINATE_SERVER:
	    is_running = XFALSE;
	    HandleTerm();
	    break;
	default:
		XDEBUG_WARN1_0("Invalid Request, Please Check");
		break;
    }
    return is_running;
}


PRVFUNC void HandleMetaDataCallback(MDI_EVENT_MSG *p_msg)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMetaDataCallback");
    static char p_buf[MAX_PMT_SIZE+sizeof(MDI_EVENT_MSG)];
    int buf_size;

    /* first copy the message */
    memcpy(p_buf, p_msg, sizeof(MDI_EVENT_MSG));
    buf_size = sizeof(MDI_EVENT_MSG);

    /* if needed also copy the pmt */
    if (p_msg->type == MDI_EVENT_MSG_TYPE_NFY_PMT_DATA)
    {
	XDEBUG_TRACE3_2("reading payload of size %d from pipe %d",
			p_msg->data.nfy_pmt.dataLength,
			MdiServerPipeReadFd);

	/* read the pmt to the buffer after the message */
	MS_PORT_PipeRead(MdiServerPipeReadFd, 
			 p_buf+sizeof(MDI_EVENT_MSG),
			 p_msg->data.nfy_pmt.dataLength);

	buf_size += p_msg->data.nfy_pmt.dataLength;
    }

    /* send the buffer to the event manager */
    EVENTMGR_CallNfyFunc(MDIServerEventMgrCallback,
			 XNULL, 
			 p_buf, 
			 buf_size);
}

#if defined(FUSION_MDI)

/** 
 * @brief report MDI of bytes added to record
 * @pre bytes were added to the record file
 * 
 * @param meta_context MDI context handle
 * @param p_orig_end_byte the original end byte of the record
 * @param p_num_bytes_added number of bytes added to the record
 * 
 * @return 
 * 
 * @temporal synchronous, immediate 
 */
PRVFUNC MS_META_STATUS HandleSetNumberOfAddedBytes(
    _in_ META_CONTEXT                     meta_context,
    _in_ unsigned int                     packet_size,
    _in_ XI64                            *p_orig_end_byte,
    _in_ XI64                            *p_num_bytes_added)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetNumberOfAddedBytes");
    
    MS_META_STATUS   ms_meta_status = MS_META_SUCCESS;
    META_STATUS      meta_status = META_SUCCESS;
    META_PACKET_NUM  orig_last_packet;
    META_PACKET_NUM  num_packets_added;

    MSUTILS_ConvertBytesToMdiPacketNumber(
	p_orig_end_byte,
	packet_size,
	&orig_last_packet);

    ConvertBytesToNumOfPackets(
	p_num_bytes_added,
	packet_size,
	&num_packets_added);

    /* suppose to happen only once, at prepare record */
    XDEBUG_TRACE1_9("called MetaMstSetNumberOfAddedPackets(context=%lu,"
		    " orig_last_packet=(%ld, %lu),"
		    " num_packets_added=(%ld,%lu)),"
		    " orig_last_byte=(%ld, %lu),"
		    " num_bytes_added=(%ld, %lu).",
		    meta_context,
		    XI64Hi(&orig_last_packet),
		    XI64Low(&orig_last_packet),
		    XI64Hi(&num_packets_added),
		    XI64Low(&num_packets_added),
		    XI64Hi(p_orig_end_byte),
		    XI64Low(p_orig_end_byte),
		    XI64Hi(p_num_bytes_added),
		    XI64Low(p_num_bytes_added));
    
    meta_status = MetaMstSetNumberOfAddedPackets(
	meta_context,
	orig_last_packet,
	num_packets_added);

    ms_meta_status = Convert2MsMetaStatus(meta_status);

    XDEBUG_TRACE1_2("stat=%d, meta_stat=%d.", ms_meta_status, meta_status);
    MS_ASSERT(ms_meta_status == MS_META_SUCCESS);

    return ms_meta_status;
}

/** 
 * @brief Truncate MDI to a certain end record byte, if needed.
 * (used for truncating MDI to the same byte as stream file, at end of 
 * recording, or truncate after Garbage Collection, or truncate after reboot)
 * @pre mdi is opened with a write context
 * @pre in cleanup after reboot, mdi should be already AFTER its hidden cleanup
 *      (currently done by MetaGetSafeLastTimeAndPacket())
 * 
 * @param meta_context the mdi context handle
 * @param end_byte the size in bytes to be truncated into.
 * @param p_truncate_end_byte_data returned end data
 * 
 * @return 
 * 
 * @temporal synchronous, immediate 
 */
PRVFUNC MS_META_STATUS HandleTruncateMdiToEndByte(
    _in_  META_CONTEXT                     meta_context,
    _in_  unsigned int                     packet_size,
    _in_  XI64                             end_byte,
    _out_ MDI_SERVER_TRUNCATE_END_BYTE_DATA *p_truncate_end_byte_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTruncateMdiToEndByte");
    
    MS_META_STATUS   ms_meta_status = MS_META_SUCCESS;
    META_STATUS      meta_status = META_SUCCESS;
    META_PACKET_NUM  last_packet_number;
    META_PACKET_NUM  truncate_packet_number;

    XDEBUG_TRACE1_3("IN: meta_context=%d, end_byte=[%ld, %lu]",
		    meta_context,
		    XI64Hi(&end_byte),
		    XI64Low(&end_byte));

    /* checking the current mdi end, so will not call truncate
       in not needed */
    meta_status = MetaMstGetLastRecordedPacketAndTime(
	meta_context,
	&last_packet_number,
	&(p_truncate_end_byte_data->end_time_milli));
    
    ms_meta_status = Convert2MsMetaStatus(meta_status);
    MS_XERR_AB(ms_meta_status == MS_META_SUCCESS);
    
    /* calculate number of bytes out of packet number */
    if (XI64Equal0(&last_packet_number))
    {
	/* update info returned - no bytes */
	XI64Set(&p_truncate_end_byte_data->end_byte, &ms_zero64);
	
	if (!XI64Equal0(&end_byte))
	{
	    XDEBUG_WARN1_2("MDI has no bytes. Nothing to truncate. "
			   "(Requested to truncate to end_byte=[%ld, %lu])",
			   XI64Hi(&end_byte),
			   XI64Low(&end_byte));
	}
    }
    else
    {
	MSUTILS_ConvertMdiPacketNumberToBytes(
	    &last_packet_number,
	    packet_size,
	    &p_truncate_end_byte_data->end_byte);

	XDEBUG_TRACE1_4("MDI end_packet=[%ld, %lu], MDI end_byte=[%ld, %lu]",
			XI64Hi(&last_packet_number),
			XI64Low(&last_packet_number),
			XI64Hi(&p_truncate_end_byte_data->end_byte),
			XI64Low(&p_truncate_end_byte_data->end_byte));

	/* get min between mdi and end byte */
	if (XI64GR(&p_truncate_end_byte_data->end_byte, &end_byte))
	{
	    /* MDI is greater than end_byte, need to truncate MDI */
	    
	    /* calculate packet number (index) according to end_byte */
	    MSUTILS_ConvertBytesToMdiPacketNumber(
		&end_byte,
		packet_size,
		&truncate_packet_number);
	    	    
	    XDEBUG_TRACE1_2("MDI is higher than end_byte: truncate at packet [%ld, %lu]",
			    XI64Hi(&truncate_packet_number),
			    XI64Low(&truncate_packet_number));

	    meta_status = MetaMstTruncateByPacket(
		meta_context,
		truncate_packet_number,
		&(p_truncate_end_byte_data->end_time_milli));
	    ms_meta_status = Convert2MsMetaStatus(meta_status);
	    MS_XERR_AB(ms_meta_status == MS_META_SUCCESS);    
	    
	    /* update the info returned */
	    XI64Set(&p_truncate_end_byte_data->end_byte, &end_byte);
	}
	else
	{
	    /* end_byte is greater or equal to MDI - no need to truncate. */
	    if (XI64Equal(&p_truncate_end_byte_data->end_byte, &end_byte))
	    {
		XDEBUG_TRACE1_0("No need to truncate MDI "
				"(already finished at end_byte)");
	    }
	    else	    
	    {
		/* truncate point that was requested (end_byte) is after end
		   of last mdi packet */
		XDEBUG_WARN1_4("end_byte [%ld, %lu] (requested truncate point) "
			       "is bigger than last mdi byte [%ld, %lu]. "
			       "Nothing to truncate.",
			       XI64Hi(&end_byte),
			       XI64Low(&end_byte),
			       XI64Hi(&p_truncate_end_byte_data->end_byte),
			       XI64Low(&p_truncate_end_byte_data->end_byte));
	    }
	}
    }
   
XDEBUG_EXIT_POINT:
    if (ms_meta_status != MS_META_SUCCESS)
    {
	XI64Set(&p_truncate_end_byte_data->end_byte, &ms_zero64);
	XI64Set(&p_truncate_end_byte_data->end_time_milli, &ms_zero64);

	MS_ASSERT_ZERO("Failed to Truncate End byte of MDI");
    }
    XDEBUG_TRACE1_5("Return: end_byte=[%ld, %lu], end_time_milli=[%ld, %lu], "
		    "ms_meta_status=%d",
		    XI64Hi(&p_truncate_end_byte_data->end_byte),
		    XI64Low(&p_truncate_end_byte_data->end_byte),
		    XI64Hi(&p_truncate_end_byte_data->end_time_milli),
		    XI64Low(&p_truncate_end_byte_data->end_time_milli),
		    ms_meta_status);
		    
    return ms_meta_status;
}

/** 
 * @brief convert bytes to number of packets
 * 
 * @param p_bytes number of bytes to convert
 * @param p_num_of_packets returned number of packets
 * 
 * @temporal synchronous, immediate 
 */
PRVFUNC void ConvertBytesToNumOfPackets(
    _in_  const XI64      *p_bytes,
    _in_  unsigned int     packet_size,
    _out_ META_PACKET_NUM *p_num_of_packets)
{
    XI64 packet_size64;
    
    /* TODO: get the packet size from MDI ?
       Currently there is no such API. */
    XI64SetLong(&packet_size64, 0, packet_size);

    /* divide bytes by packet size */
    XI64Div(p_num_of_packets, p_bytes, &packet_size64);
    
    return;
}


#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleCreateDRMIndex(
    _in_ XCONNECTION         xconn,
    _in_ uint8_t             *p_index_name,
    _out_ MDI_INDEXER_HANDLE *p_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCreateDRMIndex");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_2("xconnection=%d, p_index_name=%s",
		    xconn, p_index_name);

    ms_status = MS_MDI_INDEXER_PROXY_CreateDRMLicenseIndex(
	p_index_name,
	xconn,
	p_handle);
    XERR_GO(ms_status == MS_STATUS_OK);
   
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleOpenDRMIndex(
    _in_ XCONNECTION         xconn,
    _in_ uint8_t             *p_index_name,
    _out_ MDI_INDEXER_HANDLE *p_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpenDRMIndex");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_2("xconnection=%d, p_index_name=%s",
		    xconn, p_index_name);

    ms_status = MS_MDI_INDEXER_PROXY_OpenDRMLicenseIndex(
	p_index_name,
	xconn,
	p_handle);
    XERR_GO(ms_status == MS_STATUS_OK);
   
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleStoreDRMIndexByPacket(
    _in_ MDI_INDEXER_HANDLE 	 index_handle,
    _in_ uint32_t                data_length,
    _in_ const uint8_t       	*p_data,
    _in_ XI64 			 packet_number)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStoreDRMIndexByPacket");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_3("index_handle = %d, at packet number = (%ld, %lu)",
		    index_handle,
		    XI64Hi(&packet_number),
		    XI64Low(&packet_number));

    ms_status = MS_MDI_INDEXER_PROXY_StoreDRMLicenseIndexByPacket(
	index_handle,
	data_length,
	p_data,
	packet_number);
	
    XERR_GO(ms_status == MS_STATUS_OK);
   
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleGetFirstDRMIndex(
    _in_ MDI_INDEXER_HANDLE 	 index_handle,
    _in_ uint32_t                data_length,
    _in_ uint8_t       		*p_data,
    _out_ uint32_t              *p_actual_data_length)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetFirstDRMIndex");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_1("index_handle = %d",
		    index_handle);

    ms_status = MS_MDI_INDEXER_PROXY_GetFirstDRMLicenseIndex(
	index_handle,
	data_length,
	p_data,
	p_actual_data_length);
	
 
    return ms_status;
}

PUBFUNC MS_STATUS HandleGetNextAndPrevDRMLicense(
    _in_  MDI_INDEXER_HANDLE                    index_handle,
    _in_  DRM_LICENSE_QUERY_PARAMS              query_next,
    _in_  DRM_LICENSE_QUERY_PARAMS              query_prev,
    _out_ MDI_SERVER_GET_NEXT_PREV_DRM_LICENSE  *out_license_count)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetNextAndPrevDRMLicense");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_1("index_handle = %d",
                    index_handle);

    if(query_next.include_current == XTRUE)
    {
	/* query next DRM licenses and include current position license */
	ms_status = MS_MDI_INDEXER_PROXY_GetNextDRMLicenseFromPacket(
	    index_handle,
	    query_next.position_by_packet,
	    query_next.requested_assignments_count,
	    query_next.pAssignment_array,
	    &(out_license_count->next_license_count));
	XERR_GO(ms_status == MS_STATUS_OK);	
    }
    else
    {
	/* query next DRM licenses and NOT include current position license */
	ms_status = MS_MDI_INDEXER_PROXY_GetNextDRMLicenseAfterPacket(
            index_handle,
            query_next.position_by_packet,
            query_next.requested_assignments_count,
            query_next.pAssignment_array,
            &(out_license_count->next_license_count));
	XERR_GO(ms_status == MS_STATUS_OK);
    }

    if(query_prev.include_current == XTRUE)
    {
	/* query previous DRM licenses and include current position license */	
	ms_status = MS_MDI_INDEXER_PROXY_GetPreviousAssignmentsFromPacket(
            index_handle,
            query_prev.position_by_packet,
            query_prev.requested_assignments_count,
            query_prev.pAssignment_array,
            &(out_license_count->prev_license_count));
	XERR_GO(ms_status == MS_STATUS_OK);
    }
    else
    {
	/* query previous DRM licenses and NOT include current position license */	
	ms_status = MS_MDI_INDEXER_PROXY_GetPreviousAssignmentsBeforePacket(
            index_handle,
            query_prev.position_by_packet,
            query_prev.requested_assignments_count,
            query_prev.pAssignment_array,
            &(out_license_count->prev_license_count));
	XERR_GO(ms_status == MS_STATUS_OK);
    }
XDEBUG_EXIT_POINT:
    return ms_status;

}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_STATUS HandleCloseDRMIndex(
    _in_ MDI_INDEXER_HANDLE index_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCloseDRMIndex");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("in");
    
    ms_status = MS_MDI_INDEXER_PROXY_CloseDRMLicenseIndex(index_handle);
    XERR_GO(ms_status == MS_STATUS_OK);
XDEBUG_EXIT_POINT:
    return ms_status;
}
/*---------------------------------------------------------------------------*/

PRVFUNC MS_STATUS HandleRegisterLicenseListener(
    _in_ MDI_INDEXER_HANDLE 			index_handle,
    _in_ MSM_INDEXER_ASSIGNMENT_LISTENER    	license_listener,
    _in_  MSM_INDEXER_USER_COOKIE            	cookie)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRegisterLicenseListener");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("in");

    ms_status = MS_MDI_INDEXER_PROXY_RegisterAssignmentListener(index_handle, 
								license_listener, 
								cookie);    
    XERR_GO(ms_status == MS_STATUS_OK);
XDEBUG_EXIT_POINT:
    return ms_status;
}
/*---------------------------------------------------------------------------*/

PRVFUNC MS_STATUS HandleUnRegisterLicenseListener(
    _in_ MDI_INDEXER_HANDLE 			index_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUnRegisterLicenseListener");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("in");

    ms_status = MS_MDI_INDEXER_PROXY_UnRegisterAssignmentListener(index_handle);
    XERR_GO(ms_status == MS_STATUS_OK);
XDEBUG_EXIT_POINT:
    return ms_status;
}

#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
#endif /*FUSION_MDI*/
#if defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB)

/*---------------------------------------------------------------------------*/
PRVFUNC MS_META_STATUS HandleCreateDRMIndex(
	_in_ META_CONTEXT         meta_context)
{

	XDEBUG_DEFINE_FUNC_INFO("HandleCreateDRMIndex");

	MS_STATUS ms_status = MS_STATUS_OK;
	META_STATUS meta_stat = META_FAILURE;

	XDEBUG_TRACE1_1("Creating the Sub license for meta_context=%d", meta_context);

	meta_stat = MetaSubLicense_CreateIndex(meta_context);

	ms_status = Convert2MsMetaStatus(meta_stat);

	XERR_GO(ms_status == MS_META_SUCCESS);

	XDEBUG_EXIT_POINT:
	return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_META_STATUS HandleOpenDRMIndex(
	_in_ META_CONTEXT         meta_context)
{
	XDEBUG_DEFINE_FUNC_INFO("HandleOpenDRMIndex");
	MS_STATUS ms_status = MS_STATUS_OK;
	META_STATUS meta_stat = META_FAILURE;

	XDEBUG_TRACE1_1("Opening the Sub license for meta_context=%d", meta_context);

	meta_stat = MetaSubLicense_OpenIndex(meta_context);

	ms_status = Convert2MsMetaStatus(meta_stat);

	XERR_GO(ms_status == MS_META_SUCCESS);   

	XDEBUG_EXIT_POINT:
	return ms_status;
}
/*---------------------------------------------------------------------------*/
PRVFUNC MS_META_STATUS HandleStoreDRMIndexByPacket(
	_in_ META_CONTEXT 	 meta_context,
	_in_ uint32_t                data_length,
	_in_ const uint8_t       	*p_data,
	_in_ XI64			 packet_number)
{
	XDEBUG_DEFINE_FUNC_INFO("HandleStoreDRMIndexByPacket");
	MS_STATUS ms_status = MS_STATUS_OK;
	META_STATUS meta_stat = META_FAILURE;

	XDEBUG_TRACE1_3("meta_context = %d, at packet number = (%ld, %lu)",
			meta_context,
			XI64Hi(&packet_number),
			XI64Low(&packet_number));

	/* "decreasing 1 to adjust to MDI packet count */
	XI64Sub(&packet_number, &packet_number,&ms_one64);
	
	XDEBUG_TRACE1_0("decreased 1 from packet number. going to store the index");
		
	meta_stat = MetaSubLicense_SetNewAssignmentByPacket(
		meta_context,
		data_length,
		p_data, 
		packet_number);

	ms_status = Convert2MsMetaStatus(meta_stat);
		
	if(MS_META_SUCCESS == ms_status)
	{
		XDEBUG_WARN1_1("Success to set new assignment context = %d",
			   meta_context);	
	}
	else
	{
		XDEBUG_WARN1_3("Failed to set new assignment on context = %d, at packet number = (%ld, %lu)",
						   meta_context,
						   XI64Hi(&packet_number),
						   XI64Low(&packet_number));
		MS_ASSERT_ZERO("Failed to set new assignment");
	}	  

	XERR_GO(ms_status == MS_META_SUCCESS);  

	XDEBUG_EXIT_POINT:
	return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_META_STATUS HandleGetFirstDRMIndex(
	_in_ META_CONTEXT 	 meta_context,
	_in_ uint32_t                data_length,
	_in_ uint8_t       		*p_data,
	_out_ uint32_t              *p_actual_data_length)
{
	XDEBUG_DEFINE_FUNC_INFO("HandleGetFirstDRMIndex");
	SUBLICENSE_ASSIGNMENT assignment;
	META_STATUS meta_stat = META_FAILURE;
		MS_STATUS ms_status = MS_STATUS_OK;

	XDEBUG_TRACE1_1("meta_context = %d",meta_context);	

	assignment.data_length = data_length;
	assignment.pData = p_data;

	meta_stat = MetaSubLicense_GetFirstAssignment(meta_context, &assignment);

	ms_status = Convert2MsMetaStatus(meta_stat);

	if(MS_META_SUCCESS == ms_status)
	{
		XDEBUG_WARN1_2("get first assignment on context = %d, in size = %d",
		       meta_context,
		       assignment.data_length);
		*p_actual_data_length = assignment.data_length;
	}
	else
	{
		XDEBUG_WARN1_1("Failed to get first assignment on context = %d",
		       meta_context );	
	}
	return ms_status;
}

PUBFUNC MS_META_STATUS HandleGetNextAndPrevDRMLicense(
	_in_  META_CONTEXT                    meta_context,
	_in_  DRM_LICENSE_QUERY_PARAMS              query_next,
	_in_  DRM_LICENSE_QUERY_PARAMS              query_prev,
	_out_ MDI_SERVER_GET_NEXT_PREV_DRM_LICENSE  *out_license_count)
{
	XDEBUG_DEFINE_FUNC_INFO("HandleGetNextAndPrevDRMLicense");
	MS_STATUS ms_status = MS_STATUS_OK;
	META_STATUS meta_stat = META_FAILURE;
	int i =0 ;

	XDEBUG_TRACE1_1("meta_context = %#lx", meta_context);

	if(query_next.include_current == XTRUE)
	{

		/* "decreasing 1 to adjust to MDI packet count */
		XI64Sub(&query_next.position_by_packet, &query_next.position_by_packet,&ms_one64);

		XDEBUG_TRACE1_2("decreased 1 from packet number. going to query the index. meta_context=%p requested_license_count=%d",
			meta_context,
			 query_next.requested_assignments_count);
		
		meta_stat = MetaSubLicense_GetNextAssigFromPktOptTime(
			meta_context, 
			query_next.position_by_packet,
			query_next.requested_assignments_count,
			false,
			query_next.pAssignment_array,
			&(out_license_count->next_license_count));
 
		ms_status = Convert2MsMetaStatus(meta_stat);

		XERR_GO(ms_status == MS_META_SUCCESS);

    		XDEBUG_TRACE1_2("got next assignments from packet on meta_context = %#lx, p_returned_license_count=%d . increasing packet number by 1.",
		   meta_context,
		   out_license_count->next_license_count);       

		/* increasing 1 to adjust to MS packet count */
		for(i=0; i < out_license_count->next_license_count; i++)
		{	
			 XI64Add(&query_next.pAssignment_array[i].position_by_packet, &query_next.pAssignment_array[i].position_by_packet,&ms_one64);
		}

		/* sanity check */
		for(i=0; i < (out_license_count->next_license_count - 1) ; i++)/* to skip the last cell */
		{        
			if( XI64GE(&query_next.pAssignment_array[i].position_by_packet,
					   &query_next.pAssignment_array[i+1].position_by_packet) )
			{
			    	XDEBUG_WARN1_0("Invalid position_by_packet has to be greater then previous one");   
			    	break; /* only one print is needed */
			}
		}

	}
	else
	{
	
		/* "decreasing 1 to adjust to MDI packet count */
		XI64Sub(&query_next.position_by_packet, &query_next.position_by_packet,&ms_one64);
	
		XDEBUG_TRACE1_2("decreased 1 from packet number. going to query the index. meta_context=%p requested_license_count=%d",
			meta_context,
			 query_next.requested_assignments_count);

		meta_stat = MetaSubLicense_GetNextAssigAfterPktOptTime(
			meta_context, 
			query_next.position_by_packet,
			query_next.requested_assignments_count,
			false,
			query_next.pAssignment_array,
			&(out_license_count->next_license_count));

		ms_status = Convert2MsMetaStatus(meta_stat);

		XERR_GO(ms_status == MS_META_SUCCESS);

		XDEBUG_TRACE1_2("got next assignment after packet on meta_context = %#lx, p_returned_license_count=%d . increasing packet number by 1.",
			   meta_context,
			   out_license_count->next_license_count);       

		/* increasing 1 to adjust to MS packet count */
		for(i=0; i < out_license_count->next_license_count; i++)
		{
		       XI64Add(&query_next.pAssignment_array[i].position_by_packet, &query_next.pAssignment_array[i].position_by_packet,&ms_one64);

		}

		/* sanity check */
		for(i=0; i < (out_license_count->next_license_count - 1) ; i++)/* to skip the last cell */
		{        
			if( XI64GE(&query_next.pAssignment_array[i].position_by_packet,
					   &query_next.pAssignment_array[i+1].position_by_packet) )
			{
				    XDEBUG_WARN1_0("Invalid position_by_packet has to be greater then previous one");   
				    break; /* only one print is needed */
			}
		}	
	}

    if(query_prev.include_current == XTRUE)
    {

	/* "decreasing 1 to adjust to MDI packet count */
	XI64Sub(&query_prev.position_by_packet, &query_prev.position_by_packet,&ms_one64);

	    XDEBUG_TRACE1_2("decreased 1 from packet number. going to query the index. context=%p requested_license_count=%d",
		    meta_context,
		    query_prev.requested_assignments_count);

	/* query previous DRM licenses and include current position license */	
	ms_status = MetaSubLicense_GetPrevAssigFromPktOptTime(
            meta_context,
            query_prev.position_by_packet,
            query_prev.requested_assignments_count,
            false,
            query_prev.pAssignment_array,
            &(out_license_count->prev_license_count));
			
	ms_status = Convert2MsMetaStatus(meta_stat);

		XERR_GO(ms_status == MS_META_SUCCESS);

		XDEBUG_TRACE1_2("got Previous assignment from packet on meta_context = %#lx, p_returned_license_count=%d . increasing packet number by 1.",
		   meta_context,
		   out_license_count->prev_license_count);       

    /* increasing 1 to adjust to MS packet count */
    for(i=0; i < out_license_count->prev_license_count; i++)
    {
			XI64Add(&query_prev.pAssignment_array[i].position_by_packet, &query_prev.pAssignment_array[i].position_by_packet,&ms_one64);
    }

    /* sanity check */
    for(i=0; i < (out_license_count->prev_license_count - 1) ; i++)/* to skip the last cell */
    {        
			if( XI64GE(&query_prev.pAssignment_array[i].position_by_packet,
					   &query_prev.pAssignment_array[i].position_by_packet) )
	{
	    XDEBUG_WARN1_0("Invalid position_by_packet has to be smaller then previous one");   
	    break; /* only one print is needed */
	}
    }
    	}
    else
    {

	/* "decreasing 1 to adjust to MDI packet count */
	XI64Sub(&query_prev.position_by_packet, &query_prev.position_by_packet,&ms_one64);


  	    XDEBUG_TRACE1_2("decreased 1 from packet number. going to query the index. context=%p requested_license_count=%d",
		    meta_context,
		    query_prev.requested_assignments_count);

	
/* query previous DRM licenses and NOT include current position license */	
	ms_status = MetaSubLicense_GetPrevAssigBeforePktOptTime(
           meta_context,
           query_prev.position_by_packet,
            query_prev.requested_assignments_count,
            false,
            query_prev.pAssignment_array,
            &(out_license_count->prev_license_count));
    

		ms_status = Convert2MsMetaStatus(meta_stat);

		XERR_GO(ms_status == MS_META_SUCCESS);

		XDEBUG_TRACE1_2("got Previous assignment from packet on meta_context = %#lx, p_returned_license_count=%d . increasing packet number by 1.",
		   meta_context,
		   out_license_count->prev_license_count);       

    /* increasing 1 to adjust to MS packet count */
		for(i=0; i < out_license_count->prev_license_count; i++)
    {
			XI64Add(&query_prev.pAssignment_array[i].position_by_packet, &query_prev.pAssignment_array[i].position_by_packet,&ms_one64);
    }

    /* sanity check */
		for(i=0; i < (out_license_count->prev_license_count - 1) ; i++)/* to skip the last cell */
    {        
			if( XI64GE(&query_prev.pAssignment_array[i].position_by_packet,
					   &query_prev.pAssignment_array[i].position_by_packet) )
	{
	    XDEBUG_WARN1_0("Invalid position_by_packet has to be smaller then previous one");   
	    break; /* only one print is needed */
	}
    }
}

XDEBUG_EXIT_POINT:
    return ms_status;

	}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_META_STATUS HandleCloseDRMIndex(
	_in_ META_CONTEXT meta_context)
{
	XDEBUG_DEFINE_FUNC_INFO("HandleCloseDRMIndex");
	MS_STATUS ms_status = MS_STATUS_OK;
	XDEBUG_TRACE1_1("Closing the DRM Index for meta_context=%d", meta_context);

	ms_status = MetaSubLicense_CloseIndex(meta_context);
	XERR_GO(ms_status == MS_STATUS_OK);
	XDEBUG_EXIT_POINT:
	return ms_status;
}
/*---------------------------------------------------------------------------*/

PRVFUNC MS_META_STATUS HandleRegisterLicenseListener(
	_in_ META_CONTEXT 			meta_context,
	_in_ SUBLICENSE_ASSIGNMENT_LISTENER    	license_listener,
	_in_  MSM_INDEXER_USER_COOKIE            	cookie)
{
	XDEBUG_DEFINE_FUNC_INFO("HandleRegisterLicenseListener");
	MS_META_STATUS ms_status = MS_META_SUCCESS;
	META_STATUS meta_stat = META_FAILURE;
	XDEBUG_TRACE1_0("in");

	if(NULL == license_listener) {
		MS_ASSERT_ZERO("SUBLICENSE_ASSIGNMENT_LISTENER passed is NULL");
		ms_status = MS_META_FAILURE;
		XERR_GO(ms_status == MS_META_SUCCESS);		
	}

	meta_stat = MetaSubLicense_RegisterNewAssignmentStoredListener(
		meta_context,
		license_listener,
		cookie);

	ms_status = Convert2MsMetaStatus(meta_stat);

	XERR_GO(ms_status == MS_META_SUCCESS);

	XDEBUG_EXIT_POINT:
	return ms_status;
}
/*---------------------------------------------------------------------------*/

PRVFUNC MS_META_STATUS HandleUnRegisterLicenseListener(
	_in_ META_CONTEXT 			meta_context)
{
	XDEBUG_DEFINE_FUNC_INFO("HandleUnRegisterLicenseListener");
	MS_META_STATUS ms_status = MS_META_SUCCESS;
	META_STATUS meta_stat = META_FAILURE;

	XDEBUG_TRACE1_1("index_handle = %d",meta_context);	

	meta_stat = MetaSubLicense_UnRegisterNewAssignmentStoredListener(
		meta_context);

	ms_status = Convert2MsMetaStatus(meta_stat);

	XERR_GO(ms_status == MS_META_SUCCESS);

	XDEBUG_EXIT_POINT:
	return ms_status;
}
#endif
#ifdef ENABLE_SIDELOADING 
/*---------------------------------------------------------------------------*/
PRVFUNC MS_META_STATUS HandleStoreAssignment(
    _in_ MDI_INDEXER_HANDLE             index_handle,
    _in_ MDI_SERVER_DATA_ASSIGNMENT    *p_data_assignment)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStoreAssignment");
    META_STATUS      meta_status = META_SUCCESS;
    ASSIGNMENT_DATA mdi_assignment;
    MS_META_STATUS ms_meta_status = MS_META_SUCCESS;

    XDEBUG_TRACE1_4("Going to store assignment, mask=%#x, context = %#x, at packet number = (%ld, %lu)",
		    p_data_assignment->mask,
		    index_handle.context,
		    XI64Hi(&p_data_assignment->packet_num),
		    XI64Low(&p_data_assignment->packet_num));

    mdi_assignment.dataBuffer = (const char *)p_data_assignment;
    mdi_assignment.dataLength = sizeof(MDI_SERVER_DATA_ASSIGNMENT);
    mdi_assignment.dataPacketNumber = p_data_assignment->packet_num;
    
    meta_status =  MetaSrvStoreAssignemntData(index_handle.context, MDI_SERVER_ASSIGNMENT_NAME, mdi_assignment);
    ms_meta_status = Convert2MsMetaStatus(meta_status);

    return ms_meta_status;
}
/*---------------------------------------------------------------------------*/
PRVFUNC MS_META_STATUS HandleGetAssignmentsFromPacket(
    _in_ MDI_INDEXER_HANDLE 	         index_handle,
    _in_ XI64 			                 packet_number,
    _in_ uint32_t                        assignments_mask,
    _in_ XULONG                          num_assignments_to_read,
    _out_ MDI_SERVER_DATA_ASSIGNMENT    *p_data_assignments_array,
    _out_ XULONG                        *p_num_returned_assignments)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetAssignmentsFromPacket");
    META_STATUS      meta_status = META_SUCCESS;
	XULONG           i = 0U, num_of_relevant_assignments = 0U;
	ASSIGNMENT_DATA  mdi_assignment_arr[MDI_SERVER_GET_ASSIGNMENTS_MAX_NUMBER_IN_REQUEST];
    MS_META_STATUS ms_meta_status = MS_META_SUCCESS;

    memset(&mdi_assignment_arr, 0, sizeof(mdi_assignment_arr));

	/* Make sure the amount of assignments requested is not reaching max value */
	if (num_assignments_to_read > MDI_SERVER_GET_ASSIGNMENTS_MAX_NUMBER_IN_REQUEST)
	{
		XDEBUG_WARN1_3("Trying to read %d assignments, but MDI server places a limit of %d assignments. Going to ask MDI for only %d assignments.", num_assignments_to_read, MDI_SERVER_GET_ASSIGNMENTS_MAX_NUMBER_IN_REQUEST, MDI_SERVER_GET_ASSIGNMENTS_MAX_NUMBER_IN_REQUEST);
		num_assignments_to_read = MDI_SERVER_GET_ASSIGNMENTS_MAX_NUMBER_IN_REQUEST;
	}

    /* Set MDI_Server assignment entries, as mdi assignment data buffers
       respectively to the way it has been saved - reffer HandleStoreAssignment function */
	for(i=0U; i<num_assignments_to_read; i++)
	{
	    mdi_assignment_arr[i].dataBuffer = &p_data_assignments_array[i];
		mdi_assignment_arr[i].dataLength = sizeof(MDI_SERVER_DATA_ASSIGNMENT);
	}

    XDEBUG_TRACE1_6("Going to retrieve %lu %#x assignments, context = %#x, at packet number = (%ld, %lu), array_address = %#x",
		    num_assignments_to_read,
		    assignments_mask,
		    index_handle.context,
		    XI64Hi(&packet_number),
		    XI64Low(&packet_number),
		    p_data_assignments_array);
   
    meta_status =  MetaSrvGetNextAssignmentsDataFromPacket(index_handle.context, 
							   MDI_SERVER_ASSIGNMENT_NAME, 
							   packet_number,
							   num_assignments_to_read,
							   p_num_returned_assignments,
							   &mdi_assignment_arr[0]) ;
    ms_meta_status = Convert2MsMetaStatus(meta_status);

	for(i=0U; i<(*p_num_returned_assignments); i++)
	{
	    if(p_data_assignments_array[i].mask & assignments_mask)
	    {
	        /* ensure relevant assignments will be at the front of the the array */
	        if(num_of_relevant_assignments != i)
	        {
	            memcpy(&p_data_assignments_array[num_of_relevant_assignments],
					&p_data_assignments_array[i],
					sizeof(MDI_SERVER_DATA_ASSIGNMENT));
				XDEBUG_TRACE1_2("There were some not relevant assignments returned. So, copying the assignemts data" 
								"from %d to %d.",
								i,
								num_of_relevant_assignments);
	        }
			/* We MUST take the packet# from original MDI assignment,
			   since MDI - internaly - compute assignment packet# taking into account append point if needed */
			p_data_assignments_array[num_of_relevant_assignments].packet_num = mdi_assignment_arr[i].dataPacketNumber;

			XDEBUG_TRACE1_2("Got assignment with mask=%#x, with packet number = %s",
							p_data_assignments_array[num_of_relevant_assignments].mask,
							XI64ToChar(&p_data_assignments_array[num_of_relevant_assignments].packet_num));

			XI64Add(&p_data_assignments_array[num_of_relevant_assignments].packet_num, &p_data_assignments_array[num_of_relevant_assignments].packet_num, &ms_one64);
			
			XDEBUG_TRACE1_1("Assignment after adding one to the packet number = %s",
							XI64ToChar(&p_data_assignments_array[num_of_relevant_assignments].packet_num));

	        num_of_relevant_assignments++;

	    }
		else
		{
		    /* Got an assignment which is not in reuired mask, re-set it's entry */
		    XDEBUG_TRACE1_2("Got assignment with mask=%#x, which is not in the required mask=%#x, ignoring it",
		    p_data_assignments_array[i].mask,
		    assignments_mask);
		}
	}
	*p_num_returned_assignments = num_of_relevant_assignments;
	
    XDEBUG_TRACE1_2("Got %lu assignments, status = %s",
		    *p_num_returned_assignments,
		    MsMetaStatusToString(ms_meta_status));

    return ms_meta_status;
}
#endif /* ENABLE_SIDELOADING */

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTerm(void)
/*!<
  \Description: Handles the event manager termination
  \Temporal Properties: Synchronous, Long
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTerm");

    /* deallocate all common resources */
    XDEBUG_TRACE3_0("MDI Server closes MdiServerPipeReadFd\n");
    MS_PORT_PipeClose(MdiServerPipeReadFd);
    MdiServerPipeReadFd = -1;
    
    XDEBUG_TRACE3_0("MDI Server closes MdiServerPipeWriteFd\n");
    MS_PORT_PipeClose(MdiServerPipeWriteFd);
    MdiServerPipeWriteFd = -1;

    XDEBUG_TRACE3_0("MDI Server closes MdiServerPipeWriteSem\n");
    MS_PORT_DestroySemaphore(MdiServerPipeWriteSem);
    MdiServerPipeWriteSem = XNULL;    

    INITERM_ThreadIsDown("mdi_server");

    XDEBUG_TRACE3_0("MDI Server thread exiting\n");

    return;
}



/*---------------------------------------------------------------------------*/
PRVFUNC MS_META_STATUS Convert2MsMetaStatus(_in_ META_STATUS meta_status)
/*!<
  \Description: converts a META_STATUS to a MS_META_STATUS.
  Ignores all mdi error values that don't interest MS.
  \Temporal Properties: Synchronous, short
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("Convert2MsMetaStatus");
    switch(meta_status)
    {
	case META_SUCCESS:
	    return MS_META_SUCCESS;

	case META_FAILURE:
	case META_FAIL_INTERNAL:	
	case META_NOT_READY:		
	case META_FAIL_FILE_SYSTEM:	
	case META_FAIL_NO_AVAIL_CONTEXT:
	case META_FAIL_INVALID_CONTEXT:	
	case META_FAIL_RTOS:		
	case META_FAIL_NO_CLIENT_SUPPORT:	
	case META_FAIL_WRONG_RANGE_MODE:
	case META_ASYNCHRONOUS:
	case META_IN_USE:
		XDEBUG_ERR1_1("Converting MDI status = %d to MS_META_FAILURE", meta_status);
	    return MS_META_FAILURE;

	case META_WARN_BEFORE_BEGIN:
	    return MS_META_WARN_BEFORE_BEGIN;
	case META_WARN_AFTER_END:
	    return MS_META_WARN_AFTER_END;	
	case META_FAIL_INDEX_ENTRY_NOT_FOUND:
	    return MS_META_FAIL_INDEX_ENTRY_NOT_FOUND;
	case META_RASP_OVERFLOW:
	    return MS_META_RASP_OVERFLOW;
	case META_FAIL_DISK_READ:    
	    return MS_META_FAIL_DISK_READ;
	case META_FAIL_DISK_WRITE:
	    return MS_META_FAIL_DISK_WRITE;
	case META_FAIL_DISK_OUT_OF_SPACE:
	    return MS_META_FAIL_DISK_OUT_OF_SPACE;

#ifdef XTVSER_FEATURE_SAM
        case META_FAIL_IP_ACCESS_DENIED:
	    return MS_META_FAIL_IP_ACCESS_DENIED;
        case META_FAIL_IP_MAX_SESSION_REACHED:
	    return MS_META_FAIL_IP_MAX_SESSION_REACHED;
        case META_FAIL_IP_SERVER_ERROR:
	    return MS_META_FAIL_IP_SERVER_ERROR;
        case META_FAIL_IP_NETWORK_DOWN:
	    return MS_META_FAIL_IP_NETWORK_DOWN;
        case META_FAIL_IP_REQUEST_TIMEOUT:
	    return MS_META_FAIL_IP_REQUEST_TIMEOUT;
        case META_FAIL_IP_CONNECTION_ERROR:
	    return MS_META_FAIL_IP_CONNECTION_ERROR;
#endif

 	default:  
		XDEBUG_ERR1_1("MDI status = %d is not handled here, returning generic failure: MS_META_FAILURE", meta_status);
	    /* using default so we can support future errors */
	    break;
    } 
    /* not supposed to happen */
    return MS_META_FAILURE;
}


/*---------------------------------------------------------------------------*/
PRVFUNC const char *MdiRequestTypeToString(
    _in_ MDI_CLIENT_REQUEST_TYPE req_type)
/*!<
  \Description: Returns string representation of request type.
  \Temporal Properties: Synchronous, Long
\*---------------------------------------------------------------------------*/
{
    switch(req_type)
    {	
	case E_REQ_TYPE_UNDEFINED:
	    return "E_REQ_TYPE_UNDEFINED";
	case E_REQ_TYPE_OPEN_RECORD_SESSION:
	    return "E_REQ_TYPE_OPEN_RECORD_SESSION";
	case E_REQ_TYPE_OPEN_PLAYBACK_SESSION:
	    return "E_REQ_TYPE_OPEN_PLAYBACK_SESSION";
	case E_REQ_TYPE_CLOSE_RECORD_SESSION:
	    return "E_REQ_TYPE_CLOSE_RECORD_SESSION";
	case E_REQ_TYPE_CLOSE_PLAYBACK_SESSION:
	    return "E_REQ_TYPE_CLOSE_PLAYBACK_SESSION";
#ifdef ENABLE_SIDELOADING
	case E_REQ_TYPE_OPEN_TRANSCODE_TO_DISK_SESSION:
	    return "E_REQ_TYPE_OPEN_TRANSCODE_TO_DISK_SESSION";
	case E_REQ_TYPE_CLOSE_TRANSCODE_TO_DISK_SESSION:
	    return "E_REQ_TYPE_CLOSE_TRANSCODE_TO_DISK_SESSION";
	case E_REQ_TYPE_SAVE_ENTRY_TRANSCODE_TO_DISK:
	    return "E_REQ_TYPE_SAVE_ENTRY_TRANSCODE_TO_DISK";
        case E_REQ_TYPE_STORE_ASSIGNMENT:
            return "E_REQ_TYPE_STORE_ASSIGNMENT";
        case E_REQ_TYPE_GET_ASSIGNMENTS_ARRAY:
            return "E_REQ_TYPE_GET_ASSIGNMENTS_ARRAY";
#endif 
	case E_REQ_TYPE_META_SET_PLAYBACK_PACKET_NUMBER:
	    return "E_REQ_TYPE_META_SET_PLAYBACK_PACKET_NUMBER";
	case E_REQ_TYPE_META_CONVERT_TIME:
	    return "E_REQ_TYPE_META_CONVERT_TIME";
	case E_REQ_TYPE_META_GET_EDGES_AND_RANGE_TIME_PACKETS:
	    return "E_REQ_TYPE_META_GET_EDGES_AND_RANGE_TIME_PACKETS";
	case E_REQ_TYPE_META_CONVERT_TIME_ARRAY: 
	    return "E_REQ_TYPE_META_CONVERT_TIME_ARRAY";
	case E_REQ_TYPE_META_CONVERT_PTS_TO_PACKET_AND_TIME:
	    return "E_REQ_TYPE_META_CONVERT_PTS_TO_PACKET_AND_TIME";
	case E_REQ_TYPE_META_CONVERT_PACKET_TO_TIME:
	    return "E_REQ_TYPE_META_CONVERT_PACKET_TO_TIME";
	case E_REQ_TYPE_META_CONVERT_BLOCK_BY_END_TIME:
	    return "E_REQ_TYPE_META_CONVERT_BLOCK_BY_END_TIME";
	case E_REQ_TYPE_META_SET_PLAYBACK_TIME:
	    return "E_REQ_TYPE_META_SET_PLAYBACK_TIME";
	case E_REQ_TYPE_META_REQUEST_PLAYBACK_RANGE:
	    return "E_REQ_TYPE_META_REQUEST_PLAYBACK_RANGE";
	case E_REQ_TYPE_META_GET_NEXT_ENTRIES:
	    return "E_REQ_TYPE_META_GET_NEXT_ENTRIES";
	case E_REQ_TYPE_META_GET_PREVIOUS_ENTRIES:
	    return "E_REQ_TYPE_META_GET_PREVIOUS_ENTRIES";
	case E_REQ_TYPE_META_GET_NEXT_AND_PREVIOUS_ENTRIES:
	    return "E_REQ_TYPE_META_GET_NEXT_AND_PREVIOUS_ENTRIES";
	case E_REQ_TYPE_META_REPORT_PLAYBACK_SPEED:
	    return "E_REQ_TYPE_META_REPORT_PLAYBACK_SPEED";
	case E_REQ_TYPE_META_REPORT_STREAM_BITRATE:
	    return "E_REQ_TYPE_META_REPORT_STREAM_BITRATE";
	case E_REQ_TYPE_META_SAVE_PMT_DATA:
	    return "E_REQ_TYPE_META_SAVE_PMT_DATA";
	case E_REQ_TYPE_META_SET_NUMBER_OF_ADDED_BYTES:
	    return "E_REQ_TYPE_META_SET_NUMBER_OF_ADDED_BYTES";
	case E_REQ_TYPE_META_TRUNCATE_TO_END_BYTE:
	    return "E_REQ_TYPE_META_TRUNCATE_TO_END_BYTE";
	case E_REQ_TYPE_META_GET_STREAM_INFO:
	    return "E_REQ_TYPE_META_GET_STREAM_INFO";
	case E_REQ_TYPE_TERMINATE_SERVER:
	    return "E_REQ_TYPE_TERMINATE_SERVER";
	case E_REQ_TYPE_CREATE_DRM_INDEX:
	    return "E_REQ_TYPE_CREATE_DRM_INDEX";
	case E_REQ_TYPE_OPEN_DRM_INDEX:
	    return "E_REQ_TYPE_OPEN_DRM_INDEX";
	case E_REQ_TYPE_STORE_DRM_INDEX:
	    return "E_REQ_TYPE_STORE_DRM_INDEX";
	case E_REQ_TYPE_GET_FIRST_DRM_INDEX:
	    return "E_REQ_TYPE_GET_FIRST_DRM_INDEX";
	case E_REQ_TYPE_GET_NEXT_AND_PREV_DRM_LICENSE:
	    return "E_REQ_TYPE_GET_NEXT_AND_PREV_DRM_LICENSE";
	case E_REQ_TYPE_CLOSE_DRM_INDEX:
	    return "E_REQ_TYPE_CLOSE_DRM_INDEX";
	case E_REQ_TYPE_REGISTER_DRM_LICENSE_LISTENER:
	    return "E_REQ_TYPE_REGISTER_DRM_LICENSE_LISTENER";
	case E_REQ_TYPE_UNREGISTER_DRM_LICENSE_LISTENER:
	    return "E_REQ_TYPE_UNREGISTER_DRM_LICENSE_LISTENER";
#ifdef ENABLE_BDL
        case E_REQ_TYPE_OPEN_CNP_MONITOR:
            return "E_REQ_TYPE_OPEN_CNP_MONITOR";
        case E_REQ_TYPE_CLOSE_CNP_MONITOR:
            return "E_REQ_TYPE_CLOSE_CNP_MONITOR";
	case E_REQ_TYPE_OPEN_CHUNKSTAT:
	    return "E_REQ_TYPE_OPEN_CHUNKSTAT";
	case E_REQ_TYPE_CLOSE_CHUNKSTAT:
	    return "E_REQ_TYPE_CLOSE_CHUNKSTAT";
#endif /* ENABLE_BDL */
	case E_REQ_TYPE_COORDINATE_FIRST_PACKET:
	    return "E_REQ_TYPE_COORDINATE_FIRST_PACKET";
	case E_REQ_TYPE_META_COORDINATE_PMT_INSERTION:
	    return "E_REQ_TYPE_META_COORDINATE_PMT_INSERTION";
	case E_REQ_TYPE_COORDINATE_LAST_PACKET:
	    return "E_REQ_TYPE_COORDINATE_LAST_PACKET";
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
	case E_REQ_TYPE_OPEN_LIVE_TO_NET_SESSION:
	    return "E_REQ_TYPE_OPEN_LIVE_TO_NET_SESSION";
	case E_REQ_TYPE_CLOSE_LIVE_TO_NET_SESSION:
	    return "E_REQ_TYPE_CLOSE_LIVE_TO_NET_SESSION";
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
	case E_REQ_TYPE_LAST:
	    return "E_REQ_TYPE_LAST";
    }

    return "Unknown request type";
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)


/*---------------------------------------------------------------------------*/
PUBFUNC const char* MsMetaStatusToString(_in_ MS_META_STATUS ms_meta_status)
{
    XDEBUG_DEFINE_FUNC_INFO("MsMetaStatusToString");
    switch(ms_meta_status)
    {
	case MS_META_SUCCESS:
	    return "MS_META_SUCCESS";
	case MS_META_FAILURE:
	    return "MS_META_FAILURE";
	case MS_META_WARN_BEFORE_BEGIN:
	    return "MS_META_WARN_BEFORE_BEGIN";	    
	case MS_META_WARN_AFTER_END:
	    return "MS_META_WARN_AFTER_END";	    
	case MS_META_FAIL_INDEX_ENTRY_NOT_FOUND:
	    return "MS_META_FAIL_INDEX_ENTRY_NOT_FOUND";
	case MS_META_FAIL_DISK_READ:
	    return "MS_META_FAIL_DISK_READ";
	case MS_META_FAIL_DISK_WRITE:
	    return "MS_META_FAIL_DISK_WRITE";
	case MS_META_FAIL_DISK_OUT_OF_SPACE:
	    return "MS_META_FAIL_DISK_OUT_OF_SPACE";
	case MS_META_RASP_OVERFLOW:
	    return "MS_META_RASP_OVERFLOW";
        case MS_META_FAIL_IP_ACCESS_DENIED:
	    return "MS_META_FAIL_IP_ACCESS_DENIED";
        case MS_META_FAIL_IP_MAX_SESSION_REACHED:
	    return "MS_META_FAIL_IP_MAX_SESSION_REACHED";
        case MS_META_FAIL_IP_SERVER_ERROR:
	    return "MS_META_FAIL_IP_SERVER_ERROR";
        case MS_META_FAIL_IP_NETWORK_DOWN:
	    return "MS_META_FAIL_IP_NETWORK_DOWN";
        case MS_META_FAIL_IP_REQUEST_TIMEOUT:
	    return "MS_META_FAIL_IP_REQUEST_TIMEOUT";
        case MS_META_FAIL_IP_CONNECTION_ERROR:
	    return "MS_META_FAIL_IP_CONNECTION_ERROR";
	case MS_META_STATUS_LAST:
	    return "MS_META_STATUS_LAST";
    }
    MS_ASSERT_ZERO("Invalid MS_META_STATUS to print");
    return "Illegal MS_META_STATUS";
}


#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

PRVFUNC META_CONTENT_ENCRYPTION_TYPE ConvertMSEncryptionType2MDI(MS_CONTENT_ENCRYPTION_TYPE contentEncryptionType)
{
	XDEBUG_DEFINE_FUNC_INFO("ConvertMSEncryptionType2MDI");

	META_CONTENT_ENCRYPTION_TYPE metaEncryptionType = META_CONTENT_ENCRYPTION_TYPE_INVALID;

	switch(contentEncryptionType)
	{
		case MS_CONTENT_ENCRYPTION_TYPE_CA:
			metaEncryptionType = META_CONTENT_ENCRYPTION_TYPE_CA;
			break;
		case MS_CONTENT_ENCRYPTION_TYPE_DRM:
			metaEncryptionType = META_CONTENT_ENCRYPTION_TYPE_DRM;
			break;
		default:
			XDEBUG_WARN1_0("ERROR :Wrong Encryption Type!");
			metaEncryptionType = META_CONTENT_ENCRYPTION_TYPE_INVALID;
			break;
	}

	return metaEncryptionType;
}


#ifdef ENABLE_BDL
PRVFUNC void CNPMonStartNotifyCb(CNPMON_HANDLE cnpmonHandle,XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("CNPMonStartNotifyCb");
    MDI_EVENT_MSG msg;

    XDEBUG_TRACE1_1("CNPMonitoring Started for handle %lu", cnpmonHandle);

    msg.type                     = MDI_EVENT_MSG_TYPE_NFY_BDL_REC_START;
    msg.data.nfy_bdl_rec_start.contextHandle = cnpmonHandle;
	msg.data.nfy_bdl_rec_start.xcon = xcon;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

PRVFUNC void CNPMonStopNotifyCb(CNPMON_HANDLE cnpmonHandle,XCONNECTION xcon )
{
    XDEBUG_DEFINE_FUNC_INFO("CNPMonStopNotifyCb");
    MDI_EVENT_MSG msg;

    XDEBUG_TRACE1_1("CNPMonitoring Stopped for handle %lu", cnpmonHandle);

    msg.type                     = MDI_EVENT_MSG_TYPE_NFY_BDL_REC_STOP;
    msg.data.nfy_bdl_rec_stop.contextHandle = cnpmonHandle;
	msg.data.nfy_bdl_rec_stop.xcon = xcon;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

PRVFUNC void CNPMonEventCb(uint32_t xcon, XI64 packet_number)
{
    XDEBUG_DEFINE_FUNC_INFO("CNPMonEventCb");

	MDI_EVENT_MSG msg;

	XDEBUG_TRACE1_3("CNP Event at packet = (%ld, %lu), xcon = %d",
			XI64Hi(&packet_number),
			XI64Low(&packet_number),
			xcon);

    msg.type = MDI_EVENT_MSG_TYPE_NFY_CNP_ARRIVED;
	msg.data.nfy_cnp_arrived.xcon = xcon;
	msg.data.nfy_cnp_arrived.packet_number = packet_number;

	WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;

}

#endif /* ENABLE_BDL */

#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
PUBFUNC void MDI_SERVER_OpenLiveToNetSession(
    _in_   MDI_SERVER_OperationComplete		callback_func,
    _in_   void								*user_data,
    _in_   XCONNECTION						connectionHandle,
    _in_   MS_CONTENT_ENCRYPTION_TYPE		contentEncryptionType,
    _in_   META_TIME						cycleTime)
{
    MDI_EVENT_MSG      msg;

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_OPEN_LIVE_TO_NET_SESSION,
		   callback_func,
		   user_data,
		   &msg.data.request);

    msg.data.request.params.start_params.connectionHandle= connectionHandle;
    msg.data.request.params.start_params.cycleTime = cycleTime;
    msg.data.request.params.start_params.contentEncryptionType = contentEncryptionType;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;
}

PUBFUNC void MDI_SERVER_CloseLiveToNetSession(
    _in_    MDI_SERVER_OperationComplete	        callback_func,
    _in_    void									*user_data,
    _in_    META_CONTEXT							contextHandle)
{
    MDI_EVENT_MSG      msg;

    msg.type = MDI_EVENT_MSG_TYPE_CLIENT_REQUEST;

    BuildReqHeader(E_REQ_TYPE_CLOSE_LIVE_TO_NET_SESSION,
		   callback_func,
		   user_data,
		   &msg.data.request);

    msg.data.request.meta_context  = contextHandle;

    WriteMessageToMdiServerPipe(&msg, 0, XNULL);
    return;

}
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
#undef  XDEBUG_CONFIG_COMPILE_LEVEL