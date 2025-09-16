/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Provides asynchrnous work with the Metadata indexer.

  \Notes:
	
  1. Any pointer (whether in or out) passed to an MDI function *MUST* point
     to persistant data. The data must persist until the operation complete callback 
     is called.

  2. ASync MD function will be reported directly to the filters needing them
 
  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $
 
\*****************************************************************************/

#ifndef MDISERVER_H
#define MDISERVER_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "meta_def.h"
/* YB:5.3 TEMPORARY!!! mdi should release a bl for mor with has this header file */
#if defined(FUSION_MDI) 
#include "meta_def_nds.h" /* for new mdi error codes: read/write/no space */


#endif

#ifdef MS_ENABLE_EVOLUTION_DRM_RECORD_PB
#include "meta_sublicense_index.h"
#else
#include "ms_mdi_indexer_proxy.h"
#endif

#include "meta_rpl.h"
#include "ms_types.h"
#include "meta_mst.h" /* api for media streamer */

#ifdef ENABLE_BDL
#include "cnpmon.h" /* CNP Monitor */
#include "chunk_stat.h"
#endif /* ENABLE_BDL */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MDI_SERVER_ASSIGNMENT_NAME "MS_MDI_SERVER_ASSIGNMENT"

#ifdef ENABLE_BDL
typedef void (*START_CNP_MONITORING_NFY)  (CNPMON_HANDLE context_handle, XCONNECTION xcon);
typedef void (*STOP_CNP_MONITORING_NFY)	  (META_CONTEXT		contextHandle, XCONNECTION xcon);
typedef void (*CNP_EVENT_NFY)			  (XCONNECTION		xcon, XI64 packetNum);
#endif /* ENABLE_BDL */

#ifdef MS_ENABLE_EVOLUTION_DRM_RECORD_PB

/* This type casting is required because we removed the msm_indexer(used in fusion) 
and also the stub file from compilation for DRM on DISK */

#define MS_MDI_INDEXER_PROXY_MAX_NAME_SIZE 0
#define MSM_INDEXER_MAX_NAME_SIZE 256U

typedef struct _MS_MDI_INDEXER_PROXY_HANLDE
{
    META_CONTEXT context;
}MS_MDI_INDEXER_PROXY_HANLDE;

typedef META_CONTEXT MSM_INDEXER_HANDLE;

typedef SUBLICENSE_ASSIGNMENT_LISTENER MSM_INDEXER_ASSIGNMENT_LISTENER;
typedef SUBLICENSE_USER_COOKIE MSM_INDEXER_USER_COOKIE;
typedef SUBLICENSE_ASSIGNMENT MSM_INDEXER_ASSIGNMENT;  

#endif

#ifdef MS_ENABLE_EVOLUTION_DRM_RECORD_PB
/*max number of client, can register for PMT update from MDI
Currently for DRM platform we have security filter(For CA Playback- PDL/XPUSH) and
poistion tracker(For DRM Playback - Local Recording) register as client.
*/
#define MAX_NUM_OF_CLIENT_FOR_PMT_UPDATE 2
#else
/*max number of client, can register for PMT update from MDI
Currently for non DRM platform we have only have security filter(For CA Playback- Local Record/PDL/XPUSH)
*/
#define MAX_NUM_OF_CLIENT_FOR_PMT_UPDATE 1
#endif


typedef void (*MS_META_FN_STOP_PACKET_NOTIFY) (META_CONTEXT 	contextHandle,
					       META_PACKET_NUM 	stopPacketNumber,
					       META_STATUS      status);


/* The struct that is sent in the operation complete notification function */

/* First - the data sent for each callback type */
typedef struct MDI_SERVER_OPEN_
{
    int 	features_version;
    XULONG 	features_bitmask;
} MDI_SERVER_OPEN;

typedef struct MDI_SERVER_CONVERT_DATA_
{
    META_PACKET_NUM       new_packet_num; 
    META_TIME             new_time;
} MDI_SERVER_CONVERT_DATA;

typedef struct POSITION_INFO_
{
    META_TIME             time;
    META_PACKET_NUM       packet_num;
} POSITION_INFO;

typedef struct MDI_SERVER_CONVERT_BLOCK_DATA_
{
    META_TIME             new_start_time;
    META_PACKET_NUM       new_start_packet_num; 
    META_TIME             new_end_time;
    META_PACKET_NUM       new_end_packet_num;     
    XBOOL                 has_hit_edge;
} MDI_SERVER_CONVERT_BLOCK_DATA;


typedef struct MDI_SERVER_SET_PLAYBACK_TIME_DATA_
{
    META_PACKET_NUM       new_packet_num;   
    META_TIME             new_time;
} MDI_SERVER_SET_PLAYBACK_TIME_DATA;

typedef struct MDI_SERVER_GET_STREAM_INFO_DATA_
{
    MS_STATUS             ms_status;
    unsigned int          packet_size;
    XSTREAM_ENCODING_TYPE video_encoding_type;
} MDI_SERVER_GET_STREAM_INFO_DATA;

typedef struct 	MDI_SERVER_GET_STREAM_BITRATE_DATA_    
{
    long kbitrate_data; 
}MDI_SERVER_GET_STREAM_BITRATE_DATA;

typedef struct 	_MDI_SERVER_PMT_INSERTION_DATA
{
    XI64 final_packet_num64;
    
}MDI_SERVER_PMT_INSERTION_DATA;

#ifdef ENABLE_BDL
typedef struct 	MDI_SERVER_GET_CNPMON_DATA_    
{
   CNPMON_STATUS         cnp_status;
   CNPMON_HANDLE         cnp_context; 
}MDI_SERVER_GET_CNPMON_DATA;

typedef struct 	MDI_SERVER_GET_CHUNKSTAT_DATA_    
{
   CHUNKSTAT_STATUS      chunkstat_status;
   CHUNKSTAT_HANDLE      chunkstat_handle;
}MDI_SERVER_GET_CHUNKSTAT_DATA;
#endif /* ENABLE_BDL */

#define MDI_SERVER_INDEXER_MAX_NAME_SIZE MS_MDI_INDEXER_PROXY_MAX_NAME_SIZE

typedef MS_MDI_INDEXER_PROXY_HANLDE MDI_INDEXER_HANDLE;


typedef struct MDI_SERVER_TRUNCATE_END_BYTE_DATA_
{
    XI64                  end_byte;
    META_TIME             end_time_milli;
} MDI_SERVER_TRUNCATE_END_BYTE_DATA;

typedef struct _MDI_SERVER_FINAL_SYNCED_PACKET
{
    XI64 packet; 
}MDI_SERVER_FINAL_SYNCED_PACKET;

typedef struct _MDI_SERVER_DRM_DATA   
{
    MDI_INDEXER_HANDLE handle;
}MDI_SERVER_DRM_DATA;

typedef struct _MDI_SERVER_GET_DRM_INDEX
{
    uint32_t data_length;
}MDI_SERVER_GET_DRM_INDEX;

typedef struct _MDI_SERVER_GET_NEXT_PREV_DRM_LICENSE
{
    uint16_t next_license_count;
    uint16_t prev_license_count;
}MDI_SERVER_GET_NEXT_PREV_DRM_LICENSE;

#define MDI_SERVER_IV_ASSIGNMENT_MAX_BUF_SIZE 24
#define MDI_SERVER_GET_ASSIGNMENTS_MAX_NUMBER_IN_REQUEST	4



typedef enum _MDI_SERVER_ASSIGNMENT_MASK
{
    MDI_SERVER_ASSIGNMENT_MASK_INVALID         = (0U),
    MDI_SERVER_ASSIGNMENT_MASK_IV              = (1U<<0U),
    MDI_SERVER_ASSIGNMENT_MASK_APPEND_POINT    = (1U<<1U),
    MDI_SERVER_ASSIGNMENT_MASK_LAST            = (1U<<31U)
}MDI_SERVER_ASSIGNMENT_MASK;

typedef struct MDI_SERVER_IV_ASSIGNMENT_T
{
    uint32_t   iv_buf_size;
    uint8_t    iv_buffer[MDI_SERVER_IV_ASSIGNMENT_MAX_BUF_SIZE];
}MDI_SERVER_IV_ASSIGNMENT;


typedef struct _MDI_SERVER_DATA_ASSIGNMENT
{
    uint32_t                      mask;
	XI64                          packet_num;

    union
    {
        MDI_SERVER_IV_ASSIGNMENT    iv;
    }u;
}MDI_SERVER_DATA_ASSIGNMENT;

typedef struct DRM_LICENSE_QUERY_PARAMS_
{
    XI64                          position_by_packet;
    XBOOL                         include_current;
    uint16_t                      requested_assignments_count;
    MSM_INDEXER_ASSIGNMENT        *pAssignment_array;
}DRM_LICENSE_QUERY_PARAMS;

typedef enum _MS_META_STATUS
{
    MS_META_SUCCESS,               /*!< @brief success   */
    MS_META_FAILURE,               /*!< @brief general failure */

    MS_META_WARN_BEFORE_BEGIN,     /*!< @brief A warning that the position is 
					       before first index */
    MS_META_WARN_AFTER_END,        /*!< @brief A warning that the position is 
					       after last index */
    MS_META_FAIL_INDEX_ENTRY_NOT_FOUND, /*!< @brief no index entry was found */

    MS_META_RASP_OVERFLOW,         /*!< @brief rasp was overflowed with events */
    
    MS_META_FAIL_DISK_READ,        /*!< @brief a disk read (hardware) error */
    MS_META_FAIL_DISK_WRITE,       /*!< @brief a disk write (hardware) error */
    MS_META_FAIL_DISK_OUT_OF_SPACE,/*!< @brief disk is out of space and */
                                   /*          thus could not be written to */
 
 /* following statuses are used for MRDVR */
 MS_META_FAIL_IP_ACCESS_DENIED,
 MS_META_FAIL_IP_MAX_SESSION_REACHED,
 MS_META_FAIL_IP_SERVER_ERROR,
 MS_META_FAIL_IP_NETWORK_DOWN,
 MS_META_FAIL_IP_REQUEST_TIMEOUT,
 MS_META_FAIL_IP_CONNECTION_ERROR,
 
    MS_META_STATUS_LAST
} MS_META_STATUS;

typedef struct MDI_SERVER_EDGES_RANGE_DATA_
{
    POSITION_INFO         bof;
    POSITION_INFO         eof;
    MS_META_STATUS        range_status;
    POSITION_INFO         bor;/* being of range */
    POSITION_INFO         eor;/* end of range */
} MDI_SERVER_EDGES_RANGE_DATA;


typedef enum _MS_META_PLAYBACK_ORIGIN
{
    MS_META_PLAYBACK_ORIGIN_INVALID 	       = META_PLAYBACK_ORIGIN_INVALID,
    MS_META_PLAYBACK_ORIGIN_RECORD_BEGIN       = META_PLAYBACK_ORIGIN_RECORD_BEGIN,
    MS_META_PLAYBACK_ORIGIN_INJECTION_POSITION = META_PLAYBACK_ORIGIN_INJECTION_POSITION, 
    /* last reported inject position 
       (calls to MetaSetPlayback[Time/
       PacketNumber])  */
    MS_META_PLAYBACK_ORIGIN_DISPLAY_POSITION   = META_PLAYBACK_ORIGIN_DISPLAY_POSITION,   
/* last reported display position
   (currently MDI does not have 
   this info )   */
    MS_META_PLAYBACK_ORIGIN_LAST
} MS_META_PLAYBACK_ORIGIN;

typedef enum _MS_META_FEATURE
{    
    MS_META_FEATURE_INVALID                  = META_FEATURE_INVALID,
    MS_META_FEATURE_PTS_INDEXING             = META_FEATURE_PTS_INDEXING,
    MS_META_FEATURE_IFRAME_INDEXING          = META_FEATURE_IFRAME_INDEXING,
    MS_META_FEATURE_DISPLAY_POSITION         = META_FEATURE_DISPLAY_POSITION,
    MS_META_FEATURE_IFRAME_FREQUENCY         = META_FEATURE_IFRAME_FREQUENCY
} MS_META_FEATURE;



/* Main struct */
typedef struct MDI_SERVER_INFO_
{
    /* Valid in All responses*/
    MS_META_STATUS        ms_meta_status;
    /* Valid in All responses except GetStreamInfo */
    META_CONTEXT          meta_context;
    /* no type in callback function - you shall remember what you asked for */
    union
    {
	MDI_SERVER_OPEN 			open;
	MDI_SERVER_CONVERT_DATA          	convert_data;
	MDI_SERVER_EDGES_RANGE_DATA                   edges_range_data;
	MDI_SERVER_CONVERT_BLOCK_DATA         	convert_block_data;
	MDI_SERVER_SET_PLAYBACK_TIME_DATA     	set_playback_time_data;
	MDI_SERVER_GET_STREAM_INFO_DATA       	get_stream_info_data;
	MDI_SERVER_TRUNCATE_END_BYTE_DATA     	truncate_end_byte_data;  
	MDI_SERVER_GET_STREAM_BITRATE_DATA    	get_bitrate_data; 
	MDI_SERVER_PMT_INSERTION_DATA           pmt_insertion_data; 
	MDI_SERVER_FINAL_SYNCED_PACKET          synced_packet;    
#ifdef ENABLE_BDL
	MDI_SERVER_GET_CNPMON_DATA		get_cnpmon_data; 
	MDI_SERVER_GET_CHUNKSTAT_DATA		get_chunkstat_data; 
#endif /* ENABLE_BDL */
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	MDI_SERVER_DRM_DATA                      drm_data;   
	MDI_SERVER_GET_DRM_INDEX 	         get_drm_index_data;
	MDI_SERVER_GET_NEXT_PREV_DRM_LICENSE     get_next_prev_drm_license;
#endif /* defined MS_ENABLE_DRM_WITH_CRYPTO_DMA  */
    } u;

} MDI_SERVER_INFO;



typedef void (*MDI_SERVER_OperationComplete) (
    _in_   void *		   user_data,
    _in_   const MDI_SERVER_INFO   *p_info);

typedef void (*MS_META_FN_ERROR_NOTIFY)	(META_CONTEXT    contextHandle,
					 META_ERROR_TYPE errorType,
					 MS_META_STATUS	 errorStatus,
					 META_PACKET_NUM packetNumber,
					 META_TIME	 errorTime);
    
/*****************************************************************************\
    \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS MDI_SERVER_Init(void);
/*!<
  \Description: Initializes the MDI_SERVER
  \Parameters:
  None
  \Temporal Properties : synchronous, LONG
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_Term(void);
/*!<
  \Description: Destroys the CDI server and deallocates all resources.
  \Temporal Properties : synchronous, immediate
\*===========================================================================*/
  
/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegPlayPmtNotify(
    _in_ META_FN_PMT_NOTIFY         fnPmtNotify);
/*!<
  \Description: Registers a Metadata callback for pmt notification. 
  The callback will be called from the event mgr's thread
  \Parameters:
  \- fnPmtNotify    : The callback function 
        
  \Temporal Properties : synchronous, immediate
  \NOTE : 
        
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegPlayRangeNotify(
    _in_ META_FN_RANGE_NOTIFY       fnRangeNotify);
/*!<
  \Description: Registers a Metadata callback for range notifications. The 
  callback will be called from the event mgr's thread
  \Parameters:
  \- fnRangeNotify    : The callback function 
        
  \Temporal Properties : synchronous, immediate
  \NOTE : 
        
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegPlayCutNotify(
    _in_ META_FN_CUT_NOTIFY         fnCutNotify);
/*!<
  \Description: Registers a Metadata callback for cut notifications. The 
  callback will be called from the event mgr's thread
  \Parameters:
  \- fnCutNotify    : The callback function 
        
  \Temporal Properties : synchronous, immediate
  \NOTE : 
        
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegRecordErrorNotify(
    _in_ MS_META_FN_ERROR_NOTIFY       fnErrorNotify);
/*!<
  \Description: Registers a Metadata callback for record notifications. The 
  callback will be called from the event mgr's thread
  \Parameters:
  \- fnErrorNotify    : The callback function 
        
  \Temporal Properties : synchronous, immediate
  \NOTE : 
        
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegPlayErrorNotify  (
    _in_ MS_META_FN_ERROR_NOTIFY       fnErrorNotify);
/*!<
  \Description: Registers a Metadata callback for playback errorsnotifications. 
  The callback will be called from the event mgr's thread
  \Parameters:
  \- fnErrorNotify    : The callback function 
        
  \Temporal Properties : synchronous, immediate
  \NOTE : 
        
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegRecordStartNotify (
    _in_ META_FN_RECORD_START_NOTIFY fnRecordStartNotify);
/*!<
  \Description: Registers a Metadata callback for record start notify, the callback
  will be called after metadata has finished preparing the record, and the rasp
  has been started.
  The callback will be called from the event mgr's thread
  \Parameters:
  \- fnErrorNotify    : The callback function 
        
  \Temporal Properties : synchronous, immediate
  \NOTE : 
        
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegRecordStopNotify (
    _in_ META_FN_RECORD_STOP_NOTIFY fnRecordStopNotify);
/*!<
  \Description: Registers a Metadata callback for record stop notify, the callback
  will be called after metadata has closed and released all record structs,
  and the rasp has been stopped.
  The callback will be called from the event mgr's thread
  \Parameters:
  \- fnErrorNotify    : The callback function 
        
  \Temporal Properties : synchronous, immediate
  \NOTE : 
        
  Please see Metadata for the usage of this function

  \*===========================================================================*/

#ifdef ENABLE_BDL
/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegBDLRecordStartNotify (
    _in_ START_CNP_MONITORING_NFY fnRecordStartNotify);
/*!<
  \Description: Registers a Metadata callback for BDL record start notify, the callback
  will be called after metadata has finished preparing the record, and the rasp
  has been started.
  The callback is done via CNPMON.
  The callback will be called from the event mgr's thread
  \Parameters:
  \- fnErrorNotify    : The callback function 
        
  \Temporal Properties : synchronous, immediate
  \NOTE : 
        
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegBDLRecordStopNotify (
    _in_ STOP_CNP_MONITORING_NFY fnRecordStopNotify);
/*!<
  \Description: Registers a Metadata callback for record stop notify, the callback
  will be called after metadata has closed and released all record structs,
  and the rasp has been stopped.
  The callback is done via CNPMON.
  The callback will be called from the event mgr's thread
  \Parameters:
  \- fnErrorNotify    : The callback function 
        
  \Temporal Properties : synchronous, immediate
  \NOTE : 
        
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegCNPArrived (
	_in_ CNP_EVENT_NFY fnCnpArrivedNotify);
/*!<
  \Description: Registers a callback for the Arrival of a CNP
  \Parameters:
  \- fnCnpArrivedNotify : The callback function 

  \Temporal Properties : synchronous, immediate
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_CloseChunkStat(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,
    _in_   CHUNKSTAT_HANDLE				chunkstatHandle);
/*!<
  \Description: Close the CHUNKSTAT session.
  \Parameters:
  \- callback_func	: The callback function that will be called when ready
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \Temporal Properties : asynchronous, immediate
  \NOTE :
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenChunkStat(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,
    _in_   char *					directory);
/*!<
  \Description: Open a new CHUNKSTAT session
  \Parameters:
  \- callback_func	: The callback function that will be called when ready
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \Temporal Properties : asynchronous, immediate
  \NOTE :
  The new CHUNKSTAT context will be returned in the callback_func
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenCNPMonitor(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,
    _in_   XCONNECTION					connectionHandle);
/*!<
  \Description: Start the CNP Monitor.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \Temporal Properties : asynchronous, immediate
  \NOTE :
  The new CNP context will be returned in the callback_func
  \*===========================================================================*/
#endif /* ENABLE_BDL */
/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenRecordSession(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,

    _in_   META_FILE_DIR			        directoryHandle,
    _in_   XCONNECTION					connectionHandle,
    _in_   META_PACKET_NUM				appendOffset,
    _in_   MS_CONTENT_ENCRYPTION_TYPE			contentEncryptionType,
    _in_   META_TIME					cycleTime);
/*!<
  \Description: Start a Metadata record.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
  The new Meta context will be returned in the callback_func
            
  Please see Metadata for the usage of this function

  \*===========================================================================*/

PUBFUNC void MDI_SERVER_OpenTranscodeToDiskSession(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,

    _in_   META_FILE_DIR			        directoryHandle,
    _in_   XCONNECTION					connectionHandle,
    _in_   META_PACKET_NUM				appendOffset);

/*===========================================================================*/
PUBFUNC void MDI_SERVER_OpenPlaybackSession	(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,

    _in_   META_FILE_DIR		                directoryHandle,
    _in_   MS_CONTENT_ENCRYPTION_TYPE 	contentEncryptionType,
    _in_   XCONNECTION			                connectionHandle);
/*!<
  \Description: Start a Metadata playback.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
        
  The new Meta context will be returned in the callback_func
		
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_SetNumberOfAddedBytes(
    _in_    MDI_SERVER_OperationComplete        callback_func,
    _in_    void                               *user_data,
    _in_    XCONNECTION			        xconnection,
    _in_    unsigned int                        packet_size,
    _in_    XI64          			orig_last_byte,
    _in_    XI64         			num_bytes_added);
/*!<
  \Description: Saves PMT data in the MDI.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- orig_last_byte    : the original byte of the recorded file
  \- num_bytes_added   : the number of bytes that were added to record file

  \Temporal Properties : asynchronous, immediate
  \NOTE : 
		
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_TruncateMdiToEndByte(
    _in_    MDI_SERVER_OperationComplete        callback_func,
    _in_    void                               *user_data,
    _in_    XCONNECTION                         xconnection,
    _in_    unsigned int                        packet_size,
    _in_    XI64			        end_byte);
/*!<
  \Description: Truncate the MDI end byte to be the given end byte
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- end_byte           : The end byte to which to truncate

  \Temporal Properties : asynchronous, immediate
  \NOTE :
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaSavePmtData	(							
    _in_	MDI_SERVER_OperationComplete	                callback_func,
    _in_	void					        *user_data,

    _in_        META_CONTEXT			                contextHandle,
    _in_        const void			                *pPmtData,
    _in_        int					        dataLength,
    _in_        META_PACKET_NUM			                startPacketNumber);
/*!<
  \Description: Saves PMT data in the MDI.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
		
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaSetPlaybackPacketNumber	(
    _in_	MDI_SERVER_OperationComplete	                callback_func,
    _in_	void					        *user_data,

    _in_	META_CONTEXT					contextHandle,
    _in_	META_PACKET_NUM					packetNumber);
/*!<
  \Description: Set the playback packet number.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
		
  Please see Metadata for the usage of this function

  \*===========================================================================*/


/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaConvertPtsToPacketAndTime(
    _in_	MDI_SERVER_OperationComplete	 callback_func,
    _in_	void				*user_data,
    _in_	META_CONTEXT			 contextHandle,

    _in_        XI64            		 pts,
    _in_        MS_META_PLAYBACK_ORIGIN		 origin,
    _in_        XBOOL                            isTimeSet,
    _in_        META_TIME			 timeOffset,
    _in_        META_PACKET_NUM 		 packetOffset,
    _in_        XBOOL 				 isSearchForward,
    _in_        XULONG 				 maxSearchLength);
/*!<
  \Description: Convert pts to packet number & time. 
    \Parameters:
  \- callback_func  : The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data      : A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
            
  Please see Metadata for the usage of this function

  \*===========================================================================*/


/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaConvertPacketToTime_MsPacketCount(
    _in_	MDI_SERVER_OperationComplete	                callback_func,
    _in_	void					        *user_data,
    _in_        META_CONTEXT                                    contextHandle,
    _in_        META_PACKET_NUM                                 packetNumber);
/*!<
  \Description: Convert packet number to time. 
  Consider that MDI packet nums start from 0 while MS counts from 1.
  \Parameters:
  \- callback_func  : The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data      : A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
            
  Please see Metadata for the usage of this function

  \*===========================================================================*/
  
/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaMstConvertTime	(
    _in_	MDI_SERVER_OperationComplete	                callback_func,
    _in_	void					        *user_data,

    _in_	META_CONTEXT			                contextHandle,
    _in_	int				                timeOrigin,
    _in_	META_TIME			                timeOffset);
/*!<
  \Description: Convert time to packet number.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
            
  Please see Metadata for the usage of this function

  \*===========================================================================*/

  
/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaGetEdgesAndRangeTimeAndPacket(
    _in_    MDI_SERVER_OperationComplete    callback_func,
    _in_    void                            *user_data,
    _in_    META_CONTEXT                    contextHandle,
    _in_    int                             rangeTimeOrigin,
    _in_    META_TIME                       rangeStartTimeOffset,
    _in_    META_TIME                       rangeEndTimeOffset);
/*!<
  \Description: gets BOF and EOF time and packet. In addition it gets the given range's time and packet.
                in case the given range is invalid, edges_range_data.range_status variable 
		will be set with the suitable state (info.ms_meta_status will not set with error). 		
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
            
  Please see Metadata for the usage of this function

  \*===========================================================================*/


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
    _out_   META_PACKET_NUM                 *pNewPacketEntriesArray);
/*!<
  \Description: Convert time to packet number - for an array of time entries.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- requestedTimeEntriesCount : count of entries caller wabts to convert to packets.
  \- pEntriesArray : pointer to time entries array, each one of META_TIME type.
  same timeOrigin will be used for all array.
  \- pReturnedEntriesCount : number of entries succesfully converted.
  \- pNewTimeEntriesArray : shall be time entries as received, unless was impossible, 
  e.g. when time is after EOF.
  \- pNewPacketEntriesArray : array into which the packet numbers matching to times 
  will be written. shall be same length as time entries array (or more, don't care).

  
  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
            
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaConvertBlockByEndTime(
    _in_	MDI_SERVER_OperationComplete	         callback_func,
    _in_	void					 *user_data,

    _in_	META_CONTEXT			         contextHandle,
    _in_	int				         timeOrigin,
    _in_	META_TIME			         block_end_time,
    _in_        unsigned int                             block_size_in_packets,
    _in_        XI64                                     max_block_time);

/*!<
  \Description:  returns mdi info (time+packet_number) of block ending at 
  block_end_time, of size block_size_in_packets, and with a maximum in time.
  e.g - request to return time and packet number of block ending at time 123,000 
  ms, and of size 22,310 packets (4MB in packets), but with a maximum of 5 secs time.
  Used in smooth rewind.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- block_end_time     : the end time of block
  \- block_size_in_packets: the size of block in packet
  \- max_block_time: maximum time length of the blocks. It is needed because for 
  low bit rate streams drivers are having hard time dealing with a very large quantity
  of GOPs, inside a smooth rewind block.
    
  \Temporal Properties : asynchronous, immediate
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void  MDI_SERVER_GetStreamBitRate(
    _in_	MDI_SERVER_OperationComplete	 callback_func,
    _in_	void				*user_data,
    _in_        META_CONTEXT			 contextHandle); 
/** 
 * @brief Retrieve the stream bit rate . a call to mdi will be made 
 *        to get start/end of packet and time and bit rate will be 
 *        calculated accordingly
 * 
 * @param callback_func   -  callback function to go back to. 
 * @param user_data       -  cookie. 
 * @param contextHandle   -  mdi context. 
 * 
 * @temporal synchronous, immediate
 */
/*===========================================================================*/


/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaSetPlaybackTime	(
    _in_	MDI_SERVER_OperationComplete	                callback_func,
    _in_	void					        *user_data,

    _in_        META_CONTEXT			                contextHandle,
    _in_        int					        timeOrigin,
    _in_        META_TIME				        timeOffset);
/*!<
  \Description: Set the playback time.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
  The new time and packet number will be returned in the response
		
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRequestPlaybackRange	(	 
    _in_ MDI_SERVER_OperationComplete	 callback_func,
    _in_ void				*user_data,
    _in_ META_CONTEXT			 contextHandle,
    _in_ META_PACKET_NUM		 rangeStart,
    _in_ META_PACKET_NUM		 rangeLength);

/*!<
  \Description: Request a playback range.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
		
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaReportPlaybackSpeed	(
    _in_	MDI_SERVER_OperationComplete	                callback_func,
    _in_	void					        *user_data,

    _in_ META_CONTEXT			contextHandle,
    _in_ int					playbackSpeed);
/*!<
  \Description: Used to report the playback speed to MDI
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
		
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaGetNextEntriesByType	(
    _in_	MDI_SERVER_OperationComplete	                callback_func,
    _in_	void					        *user_data,
                                         
    _in_  META_CONTEXT        contextHandle,
    _in_  unsigned int		   requestedEntryCount,
    _in_  META_ENTRY_TYPE	   type,
    _in_  META_CONDITION      condition,
    _in_  int                 timeOrigin,
    _in_  META_TIME           timeOffset,
    _out_ META_ENTRY		   *pEntryArray,
    _out_ unsigned int		   *pReturnedEntryCount);
/*!<
  \Description: Used to get the next entries in the index file
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
  *******************
  Note that the memory allocated pEntryArray & pReturnedEntryCount must be PERSISTANT and not 
  on the stack.
  They will only be valid after the completion callback returns
  *******************
            
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaGetPreviousEntriesByType	(
    _in_	MDI_SERVER_OperationComplete	                callback_func,
    _in_	void					        *user_data,

    _out_  META_CONTEXT           contextHandle,

    _in_  unsigned int			requestedEntryCount,
    _in_  META_ENTRY_TYPE		type,
    _in_  META_CONDITION         condition,
    _in_  int                    timeOrigin,
    _in_  META_TIME              timeOffset,
    _in_  META_ENTRY			   *pEntryArray,
    _in_  unsigned int		   *pReturnedEntryCount);
/*!<
  \Description: Used to get the next entries in the index file
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
		
  *******************
  Note that the memory allocated pEntryArray & pReturnedEntryCount must be PERSISTANT and not 
  on the stack.
  They will only be valid after the completion callback returns
  *******************
			
  Please see Metadata for the usage of this function

  \*===========================================================================*/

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
    _in_  unsigned int			*p_returned_entries_backward);
/*!<
  \Description: Used to get both the next and the previous entries in the 
                index file
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
		
  *******************
  Note that the memory allocated  p_entries_forward_array, p_entries_backward_array
  p_returned_entries_forward and p_returned_entries_backward must be PERSISTANT 
  and not on the stack.
  They will only be valid after the completion callback returns
  *******************
			
  Please see Metadata for the usage of this function

  \*===========================================================================*/
#ifdef ENABLE_BDL
/*===========================================================================*/
PUBFUNC void MDI_SERVER_CloseCNPMonitor(
    _in_    MDI_SERVER_OperationComplete	        callback_func,
    _in_    void									*user_data,
    _in_    CNPMON_HANDLE contextHandle);
/*!<
  \Description: Stop a CNP Monitor
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 

  Please see Metadata for the usage of this function

  \*===========================================================================*/
#endif /* ENABLE_BDL */
/*===========================================================================*/
PUBFUNC void MDI_SERVER_CloseRecordSession(
    _in_    MDI_SERVER_OperationComplete	        callback_func,
    _in_    void									*user_data,

    _in_    META_CONTEXT							contextHandle);
/*!<
  \Description: Stop a recording
  \Parameters:  
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
		
  Please see Metadata for the usage of this function

  \*===========================================================================*/
PUBFUNC void MDI_SERVER_CloseTranscodeToDiskSession(
    _in_    MDI_SERVER_OperationComplete	        callback_func,
    _in_    void									*user_data,

    _in_    META_CONTEXT							contextHandle);

/*===========================================================================*/

PUBFUNC void MDI_SERVER_SaveEntryForTranscodeToDisk	(
    _in_    MDI_SERVER_OperationComplete	callback_func,
    _in_    void				*user_data,

    _in_    META_CONTEXT			contextHandle,
    _in_    META_TIME                           timeOffset,
    _in_    META_PACKET_NUM                     packetNumber,
    _in_    META_ENTRY_TYPE                     type,
    _in_    XULONG                              frameLength,
    _in_    XBOOL                               isLast);

/*===========================================================================*/
PUBFUNC void MDI_SERVER_ClosePlaybackSession	(
    _in_    MDI_SERVER_OperationComplete            callback_func,
    _in_    void                                    *user_data,

    _in_    META_CONTEXT                            contextHandle);
/*!<
  \Description: Stop a playback
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback

  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE : 
		
  Please see Metadata for the usage of this function

  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MDI_SERVER_GetStreamInfo(
    _in_    MDI_SERVER_OperationComplete            callback_func,
    _in_    void                                    *user_data,

    _in_   META_FILE_DIR directoryHandle);
/*!<
  \Description: Used to get the stream encoding type and the packet size 
  \Parameters:
  \Temporal Properties: synchronous, immediate
\*===========================================================================*/


PUBFUNC   void MDI_SERVER_MetaCoordinatePmtInsertionPacket(
    _in_    MDI_SERVER_OperationComplete         callback_func,
    _in_    void                                *user_data,
    _in_    META_CONTEXT         		 meta_context,
    _in_    XI64		 		 suggested_packet64,
    _in_    XULONG               		 packet_jump_interval,    
    _in_    XULONG               		 pmt_blob_size);
/*!<
  \Description: Used to coordinate with MDI the exact packet number MS will insert a PMT blob to a recorded file 
  \Parameters:
  \- callback_func:
  \- user_data
  \- meta_context
  \- suggested_packet64 - the packet MS sutggest the blob to be injected in
  \- packet_jump_interval - the final packet MDI set for the pmt blob to be inserted to stream can be in a jump quantum of this velue from the suggested packet number
  \-                        e.g. if the suggested packet num is 200 and the jump resulution is LCM, then the final packet can be 200+lcm, 200+2lcm, 200+3lcm etc. 
  \- pmt_blob_size          the blob size in packets!!!
  \Temporal Properties: asynchronous
  \*===========================================================================*/



/*===========================================================================*/
PUBFUNC MS_META_STATUS MDI_SERVER_SyncTruncateMdiToEndByte(
    _in_    META_CONTEXT                        meta_context,
    _in_    unsigned int                        packet_size,
    _in_    XI64			        end_byte,
    _out_   MDI_SERVER_TRUNCATE_END_BYTE_DATA   *p_truncate_end_byte_data);
/*!<
  \Description: Truncate the MDI to be the given end packet
  \Parameters:
  \- meta_context   : the metadata context on which to do the truncate
  \- end_byte       : where to truncate the metadata files
  \- packet_size    : packet size 
  \- p_truncate_end_byte_data: out param with results

  \Temporal Properties : asynchronous, immediate
  \NOTE :
  \*===========================================================================*/
 
PUBFUNC    void MDI_SERVER_MetaCoordinatePmtInsertionPacket(
    _in_    MDI_SERVER_OperationComplete         callback_func,
    _in_    void                                *user_data,
    _in_    META_CONTEXT         		 meta_context,
    _in_    XI64		 		 suggested_packet64,
    _in_    XULONG               		 packet_jump_interval,    
    _in_    XULONG               		 pmt_blob_size);

/*!<
  \Description: notify MDI that we're going to add a PMT blob in a specific packet
  \             MS suggests the packet it wants to insert PMT blob in, and MDI
  \             should return the actual packet it can be added in.
  \             MS shuold define the jump interval in packets for the actual packet return by MDI.
  \		in a beginning of record MS will set the suggested packet to '0', in this case MDI musty return '0' 
  \		as actual packet also as the PMT pust be the first thing in the recorded file
  \Parameters:
  \- callback_func        :CB function
  \- *user_data 
  \- meta_context
  \- suggested_packet64   :the packet nnumber MS suggested to add the PMT blob to the recorded file
  \- packet_jump_interval :the jumps interval it allows MDI to suggest a different packet
  \- pmt_blob_size        :the size  of the PMT blob going to be added to the stream
  \Temporal Properties : asynchronous, immediate
  \NOTE :
  \*===========================================================================*/

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA 

#ifdef MS_ENABLE_EVOLUTION_DRM_RECORD_PB 

PUBFUNC void MDI_SERVER_CreateDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   MDI_INDEXER_HANDLE     indexer_handle );

/*!<
  \Description: Creates a DRM index.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- meta_context   : The meta context for this xconn. 
  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/

PUBFUNC void MDI_SERVER_OpenDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
	_in_   MDI_INDEXER_HANDLE 	 indexer_handle);

/*!<
  \Description: Opens a DRM index.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- meta_context   : The meta context for this xconn. 
  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/

#else

PUBFUNC void MDI_SERVER_CreateDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   uint8_t                      *pIndex_name,
    _in_   XCONNECTION                  connection_handle );
/*!<
  \Description: Creates a DRM index.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- pIndex_name        : The index string, as recieved from SYSTEMCOMMON.
  \- connectionHandle   : The media-connection of the session. 
  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/

PUBFUNC void MDI_SERVER_OpenDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   uint8_t                      *pIndex_name,
    _in_   XCONNECTION                  connection_handle );
/*!<
  \Description: Opens a DRM index.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- pIndex_name        : The index string, as recieved from SYSTEMCOMMON.
  \- connectionHandle   : The media-connection of the session. 
  \- Additional paramaters : See XTT-034 & XTT-035
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/
#endif

PUBFUNC void MDI_SERVER_StoreDRMLicenseIndexByPacket(
    _in_ MDI_SERVER_OperationComplete  	 callback_func,
    _in_ void				*user_data,
    _in_ MDI_INDEXER_HANDLE  		 indexer_handle,
    _in_ uint32_t                        data_length,
    _in_ const uint8_t       		*p_data,
    _in_ XI64 			 	 packet_number);
/*!<
  \Description: Creates a DRM index.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- indexer_handle   : 
  \- data_length   : 
  \- p_data  : 
  \- packet number  : the packet to store the assignment
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/

PUBFUNC void MDI_SERVER_GetFirstDRMLicenseIndex(
    _in_ MDI_SERVER_OperationComplete  	 callback_func,
    _in_ void				*user_data,
    _in_ MDI_INDEXER_HANDLE  		 indexer_handle,
    _in_ uint32_t                        data_length,
    _in_ uint8_t       		*p_data);
/*!<
  \Description: Creates a DRM index.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- indexer_handle   : 
  \- data_length   : 
  \- p_data  : 
  \- packet number  : the packet to store the assignment
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/
PUBFUNC void MDI_SERVER_GetNextAndPrevDRMLicenseIndex(
    _in_ MDI_SERVER_OperationComplete    callback_func,
    _in_ void                           *user_data,
    _in_ MDI_INDEXER_HANDLE              indexer_handle,
    _in_ DRM_LICENSE_QUERY_PARAMS        query_next,
    _in_ DRM_LICENSE_QUERY_PARAMS        query_prev);
/*!<
  \Description: query DRM sublicense from MSM indexer.
  \             query both next and prev sublicense - to save one context switch.
  \Parameters:
  \- callback_func      : The callback function that will be called after the MDI
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data          : A userdata, will be provided on the callback
  \- indexer_handle   :
  \- query_next   : the params for the query of next sublicenses.
  \- query_prev  :  the params for the query of prev sublicenses.
  \Temporal Properties : asynchronous, immediate
  \NOTE :
  \*===========================================================================*/

PUBFUNC void MDI_SERVER_CloseDRMLicenseIndex(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void				*user_data,
    _in_   MDI_INDEXER_HANDLE  indexer_handle);
/*!<
  \Description: Creates a DRM index.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- indexer_handle   : 
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/

PUBFUNC void MDI_SERVER_RegisterDRMLicenseListener(
    _in_   MDI_SERVER_OperationComplete 	 callback_func,
    _in_   void                         	*user_data,
    _in_   MDI_INDEXER_HANDLE           	 indexer_handle,
    _in_ MSM_INDEXER_ASSIGNMENT_LISTENER         license_listener,
    _in_  MSM_INDEXER_USER_COOKIE                cookie);
/*!<
  \Description:  Register for DRM License Listener.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/

PUBFUNC void MDI_SERVER_UnRegisterDRMLicenseListener(
    _in_   MDI_SERVER_OperationComplete callback_func,
    _in_   void                         *user_data,
    _in_   MDI_INDEXER_HANDLE           indexer_handle);
/*!<
  \Description: UnRegister for DRM License Listener.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/

#endif /* defined MS_ENABLE_DRM_WITH_CRYPTO_DMA*/

PUBFUNC void MDI_SERVER_StoreAssignment(
    _in_ MDI_SERVER_OperationComplete  	 callback_func,
    _in_ void				*user_data,
    _in_ MDI_INDEXER_HANDLE  		 indexer_handle,
	_in_ MDI_SERVER_DATA_ASSIGNMENT          *p_assignment);
/*!<
  \Description: stores an assignment with MDI. 
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- indexer_handle   : 
  \- p_assignment  : assignment to be saved
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/

PUBFUNC void MDI_SERVER_GetAssignmentsFromPacket(
    _in_ MDI_SERVER_OperationComplete  	 callback_func,
    _in_ void				*user_data,
    _in_ MDI_INDEXER_HANDLE  		 indexer_handle,
    _in_ uint32_t                        assignments_mask,
    _in_ XI64 			 	 packet_number,
    _in_ XULONG                          num_assignments_to_read,
    _out_ MDI_SERVER_DATA_ASSIGNMENT    *p_assignments_array,
    _out_ XULONG                        *p_num_returned_assignments);
/*!<
  \Description: Retrieves many assignments from MDI of a single type.
  \Parameters:
  \- callback_func	: The callback function that will be called after the MDI 
  function is actually called.
  This callback will be called from the EventMgr thread
  A value of 0, is acceptable and will not call invoke any callback
  \- user_data		: A userdata, will be provided on the callback
  \- indexer_handle   : 
  \-   assignments_mask :  required assignments musk
  \- p_assignments_array : array of assignemnts to be read from MDI, allocated by caller, of size num_assignments to read 
  \- num_assignments_to_read : The number of assignments to be read 
  \- num_returned_assignments: The actual number of returned assignments
  \Temporal Properties : asynchronous, immediate
  \NOTE :           
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_META_STATUS MDI_SERVER_Convert2MsMetaStatus(
    _in_ META_STATUS meta_status);
/*!<
  \Description: converts META_STATUS to MS_META_STATUS
  \Parameters:
  \-meta_status: in, meta status

  \Temporal Properties : asynchronous, immediate
  \NOTE :
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC const char* MsMetaStatusToString(_in_ MS_META_STATUS ms_meta_status);
/*!<
  \Description: Used to get the string representation of a MS_META_STATUS
  \Parameters:
  \- ms_meta_status : a MS_META_STATUS
  \Returns: a string matching the ms_meta_status
  \Temporal Properties: synchronous, immediate
\*===========================================================================*/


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
 * @temporal asynchronous, long 
 */
PUBFUNC void MDI_SERVER_CoordinateFirstAvailablePacket (
    _in_   void                         *user_data,
    _in_   MDI_SERVER_OperationComplete  callback_func,
    _in_   META_CONTEXT         	 context_handle,
    _in_   META_PACKET_NUM     		*p_suggested_packet,
    _in_   XULONG               	 packet_skip_interval);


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
    _in_ META_CONTEXT         	 	context_handle);


#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
PUBFUNC void MDI_SERVER_OpenLiveToNetSession(
    _in_   MDI_SERVER_OperationComplete	                callback_func,
    _in_   void						*user_data,
    _in_   XCONNECTION					connectionHandle,
    _in_   MS_CONTENT_ENCRYPTION_TYPE		contentEncryptionType,
    _in_   META_TIME					cycleTime);

PUBFUNC void MDI_SERVER_CloseLiveToNetSession(
    _in_    MDI_SERVER_OperationComplete	        callback_func,
    _in_    void									*user_data,
    _in_    META_CONTEXT							contextHandle);

/*===========================================================================*/
PUBFUNC void MDI_SERVER_MetaRegLiveToNetStartNotify (
    _in_ META_FN_RECORD_START_NOTIFY fnLiveToNetStartNotify);
/*!<
  \Description: Registers a Metadata callback for Live To Net start notify, the callback
  will be called after the rasp  has been started.
  The callback will be called from the event mgr's thread
  \Parameters:
  \- fnErrorNotify    : The callback function

  \Temporal Properties : synchronous, immediate
  \NOTE :

  Please see Metadata for the usage of this function

  \*===========================================================================*/
#endif /*(defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))*/
#endif /* MDISERVER_H */
