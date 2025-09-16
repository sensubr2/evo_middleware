/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/** @addtogroup netsrc netsrc
 * @{
 */

/**
 *
 * @file   netsrc.c
 * @author Ariel Zentner
 * @date   Sun Dec 30 17:14:12 2007
 *
 * @brief  This is the implementation of the netsrc filter.
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/netsrc.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */
#include <string.h>  /* for memset */
#include <stddef.h>  /* for offsetof */


/* project include files */
#include "ms_types.h"
#include "ms_xdebug.h"
#include "ms_common.h" /* For MS_StatusToString() */
#include "item.h"
#include "filter.h"
#include "net_recv_server.h"
#include "config_mgr.h"
#include "event_mgr.h"
#include "ms_port.h"            /* for gettime */
#include "graphs.h"
#include "netsrc.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_NETSRC_FILE_ID, "NETSRC");

/**
 * @brief downcast from filter
 */
#define NETSRC_DOWNCAST_FILTER(p_filter) \
      (NETSRC_FILTER*)(((char *)(p_filter))-offsetof(NETSRC_FILTER, filter))

/**
 * @brief downcast from src_push
 */
#define NETSRC_DOWNCAST_SRC_PUSH(p_src_push) \
      (NETSRC_FILTER*)(((char *)(p_src_push))-offsetof(NETSRC_FILTER, src_push))


/**
 * @brief event tags for the netsrc pumping state-machine
 * @sa NETSRC_PUMP_STATE
 */
typedef enum _NET_PUMP_EVENT_TAG
{
    E_NET_PUMP_EVENT_UNDEFINED = 0,

    E_NET_PUMP_EVENT_DATA_ADDED, /*!< @brief data has been added by worker thread */
    E_NET_PUMP_EVENT_DATA_WAS_READ, /*!< @brief data has been read by next filter */
    E_NET_PUMP_EVENT_EMPTY_BUFFERS,  /*!< @brief command to empty buffers.
				       @tbd is this event needed */
    E_NET_PUMP_EVENT_EMPTY_BUFFERS_DONE, /*!< @brief buffers have been emptied */
    E_NET_PUMP_EVENT_OVERFLOW,	/*!< @brief worker thread reported overflow in
				  the buffer */
    E_NET_PUMP_EVENT_START_PUMPING, /*!< @brief start pumping to filter chain */
    E_NET_PUMP_EVENT_STOP_PUMPING, /*!< @brief stop pumping to filter chain */

    E_NET_PUMP_EVENT_LAST
} NET_PUMP_EVENT_TAG;

/**
 * @brief data was read event information
 */
typedef struct _NET_PUMP_EVENT_DATA_WAS_READ_INFO
{
    MS_STATUS 				 ms_status;
    const SRC_PUSH_DATA_WAS_READ_INFO  	*p_info;
} NET_PUMP_EVENT_DATA_WAS_READ_INFO;

/**
 * @brief empty buffers done event information
 */
typedef struct _NET_PUMP_EVENT_EMPTY_BUFFERS_DONE_INFO
{
    MS_STATUS  ms_status;
} NET_PUMP_EVENT_EMPTY_BUFFERS_DONE_INFO;

/**
 * @brief generic net pump fsm event.
 */
typedef struct _NET_PUMP_EVENT
{
    NET_PUMP_EVENT_TAG tag;
    union
    {
	NET_PUMP_EVENT_DATA_WAS_READ_INFO 	  data_was_read;
	NET_PUMP_EVENT_EMPTY_BUFFERS_DONE_INFO    empty_buffers_done;
    } u;
} NET_PUMP_EVENT;

/**
 * @brief net threshold fsm types
 * @sa NETSRC_THRESH_STATE
 */
typedef enum _NET_THRESH_EVENT_TAG
{
    E_NET_THRESH_EVENT_UNDEFINED = 0,

    E_NET_THRESH_EVENT_DATA_ADDED, /*!< @brief data has been added */
    E_NET_THRESH_EVENT_OVERFLOW, /*!< @brief overflow has occured */
    E_NET_THRESH_EVENT_FILL_BUFFER, /*!< @brief request to fill up buffer */
    E_NET_THRESH_EVENT_SET_THRESH, /*!< @brief threshold has been (re)set */
    E_NET_THRESH_EVENT_DATA_WAS_READ, /*!< @brief data has been read from buffer */

    E_NET_THRESH_EVENT_LAST

} NET_THRESH_EVENT_TAG;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static MS_FILTER_VIRTUAL_TABLE     FilterVt; /*!< @brief filter virtual table */
static MS_SRC_PUSH_VIRTUAL_TABLE   SrcPushVt; /*!< @brief src_push virtual table */

/**
 * @brief the average level of data that we want to buffer in the network buffers
 * this should consider the MPEG buffering needs + network jitter
 */
static XLONG NetSrcOptimalBufferingLevel = 0;

/**
 * @brief the number of discontinuous chunks (e.g. i-frames) to buffer in the demux
 * input buffer (or chunk input), before sending them to the demux filter
 */
static XLONG NumChunksToBufferBeforeDemux = 0;


/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/
PRVFUNC void FilterAttach(_in_ MS_FILTER      *p_this,
			  _in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void        *p_filter);

PRVFUNC void FilterDetach(_in_ MS_FILTER      *p_this,
			  _in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type);

PRVFUNC MS_FILTER *FilterGetSource(_in_ MS_FILTER  *p_this,
				   _in_ ITEM  *p_item);

PRVFUNC MS_FILTER *FilterGetDest(_in_ MS_FILTER  *p_this,
				 _in_ ITEM    *p_item);

PRVFUNC void FilterDestruct (_in_ MS_FILTER *p_this);

/*****************************************************************************\
  \SrcPush interface implementation
\*****************************************************************************/

PRVFUNC void SrcPushAttachDest(_in_ MS_SRC_PUSH     *p_this,
			       _in_ ITEM     *p_item,
			       _in_ MS_DEST_PUSH *p_attached_dest);

PRVFUNC void SrcPushDetachDest(_in_ MS_SRC_PUSH     *p_this,
			       _in_ ITEM   *p_item);

PRVFUNC MS_FILTER *SrcPushGetFilter(_in_  MS_SRC_PUSH  *p_this);

PRVFUNC void SrcPushCommand(_in_ MS_SRC_PUSH      *p_this,
			    _in_ MS_DEST_PUSH  *p_caller,
			    _in_ const SRC_CMD  *command);

PRVFUNC void SrcPushQueryProp(_in_ MS_SRC_PUSH    *p_this,
			      _in_ MS_DEST_PUSH      *p_caller,
			      _in_out_ SRC_PUSH_QUERY    *p_query);

PRVFUNC void SrcPushSetThreshold(_in_ MS_SRC_PUSH     *p_src_push,
				 _in_ MS_DEST_PUSH    *p_caller,
				 _in_ XULONG          size);

PRVFUNC void SrcPushDataWasRead(
    _in_ MS_SRC_PUSH                          	*p_src_push,
    _in_ MS_DEST_PUSH                         	*p_caller,
    _in_ MS_STATUS                               ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO    	*p_info);

PRVFUNC void SrcPushEmptyBuffersDone(_in_ MS_SRC_PUSH    *p_this,
				     _in_ MS_DEST_PUSH   *p_caller,
				     _in_ MS_STATUS       ms_status);

/*****************************************************************************\
  \Other private functions for internal use
\*****************************************************************************/

/* jobs */
PRVFUNC void HandleEmptyBuffersJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data);

PRVFUNC void HandleStartServerJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data);
PRVFUNC void DoStartServerJob(_in_ NETSRC_FILTER *p_this);
PRVFUNC void UndoStartServerJob(_in_ NETSRC_FILTER *p_this);

PRVFUNC void HandleStartPumpingJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data);
PRVFUNC void DoStartPumpingJob(_in_ NETSRC_FILTER *p_this);
PRVFUNC void UndoStartPumpingJob(_in_ NETSRC_FILTER *p_this);
PRVFUNC void StartPumpingJobDone(_in_ NETSRC_FILTER *p_this);
PRVFUNC void StartPumpingJobUndone(_in_ NETSRC_FILTER *p_this);

PRVFUNC void HandleConstructNetRecvSeverJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data);
PRVFUNC void DoConstructNetRecvSeverJob(_in_ NETSRC_FILTER *p_this);
PRVFUNC void UndoConstructNetRecvSeverJob(_in_ NETSRC_FILTER *p_this);

/* handlers for net_recv_server notifications */
PRVFUNC void HandleNetRxNfyServerConstructed(
    _in_ NETSRC_FILTER   *p_this,
    _in_ NET_RX_SRV_SERVER_CONSTRUCTED_INFO *p_constructed);

PRVFUNC void HandleNetRxNfyServerDestructed(_in_ NETSRC_FILTER   *p_this);

PRVFUNC void HandleNetRxNfyServerStarted(
    _in_ NETSRC_FILTER   *p_this,
    _in_ NET_RX_SRV_SERVER_STARTED_INFO *p_started);
PRVFUNC void HandleNetRxNfyServerStopped(_in_ NETSRC_FILTER   *p_this);
PRVFUNC void HandleNetRxNfyNetSrcRunning(_in_ NETSRC_FILTER   	*p_this,
					 _in_ MS_NET_SRC       	*p_net_src);
PRVFUNC void HandleNetRxNfyChunkReady(
    _in_ NETSRC_FILTER 				*p_this,
    _in_ const NET_RX_SRV_CHUNK_READY_INFO     	*p_chunk_ready);
PRVFUNC void HandleNetRxNfyChunkReleased (
    _in_ NETSRC_FILTER 	               		*p_this,
    _in_ const NET_RX_SRV_CHUNK_RELEASED_INFO 	*p_chunk_released);
PRVFUNC void HandleNetRxNfyOverflow(_in_ NETSRC_FILTER	*p_this);
PRVFUNC void HandleNetRxNfySpeedChanged(
    _in_ NETSRC_FILTER   	*p_this,
    _in_ NET_RX_SRV_SPEED_INFO 	*p_speed_info);
PRVFUNC void HandleNetRxNfyEmptyBuffers(_in_ NETSRC_FILTER  *p_this);
PRVFUNC void HandleNetRxNfyPmt(_in_ NETSRC_FILTER       *p_this,
			       _in_ NET_RX_SRV_PMT_INFO *p_pmt_info);
PRVFUNC void HandleNetRxNfyError(_in_ NETSRC_FILTER       	*p_this,
				 _in_ NET_RX_SRV_ERROR_INFO 	*p_error_info);
PRVFUNC void HandleNetRxNfyNetSrcTimeout(_in_ NETSRC_FILTER   	*p_this,
					 _in_ MS_NET_SRC       	*p_net_src);
PRVFUNC void HandleNetRxNfyPtsToNpt(_in_ NETSRC_FILTER   	*p_this,
				    _in_ MS_PTS_NPT     	*p_pts_npt);


/* net pump fsm */
PRVFUNC void NetPumpFsm(_in_ NETSRC_FILTER   *p_this,
			_in_ NET_PUMP_EVENT  *p_event);
PRVFUNC void NetPumpFsmSetState(_in_ NETSRC_FILTER 	*p_this,
				_in_ NETSRC_PUMP_STATE 	 new_state);
PRVFUNC void HandleNetPumpFsmDataAddedEvent(_in_ NETSRC_FILTER *p_this);
PRVFUNC void HandleNetPumpFsmEmptyBuffersEvent(_in_ NETSRC_FILTER *p_this);
PRVFUNC void HandleNetPumpFsmOverflowEvent(_in_ NETSRC_FILTER *p_this);
PRVFUNC void HandleNetPumpFsmStartPumpingEvent(_in_ NETSRC_FILTER *p_this);
PRVFUNC void HandleNetPumpFsmStopPumpingEvent(_in_ NETSRC_FILTER *p_this);
PRVFUNC void HandleNetPumpFsmDataWasReadEvent(
    _in_ NETSRC_FILTER 				*p_this,
    _in_ const NET_PUMP_EVENT_DATA_WAS_READ_INFO 	*p_data_was_read);
PRVFUNC void HandleNetPumpFsmEmptyBuffersDoneEvent(
    _in_ NETSRC_FILTER 				*p_this,
    _in_ NET_PUMP_EVENT_EMPTY_BUFFERS_DONE_INFO *p_empty_buffers_done);

/* net threshold fsm */
PRVFUNC void NetThreshFsm(_in_ NETSRC_FILTER   		*p_this,
			  _in_ NET_THRESH_EVENT_TAG 	 event_tag);
PRVFUNC void NetThreshFsmSetState(_in_ NETSRC_FILTER 		*p_this,
				  _in_ NETSRC_THRESH_STATE 	 new_state);
PRVFUNC void HandleNetThreshFsmDataAddedEvent(_in_ NETSRC_FILTER    *p_this);
PRVFUNC void HandleNetThreshFsmOverflowEvent(_in_ NETSRC_FILTER    *p_this);
PRVFUNC void HandleNetThreshFsmFillBufferEvent(_in_ NETSRC_FILTER   *p_this);
PRVFUNC void HandleNetThreshFsmSetThresholdEvent(_in_ NETSRC_FILTER  *p_this);
PRVFUNC void HandleNetThreshFsmDataWasReadEvent(_in_ NETSRC_FILTER   *p_this);

/* general functions */
PRVFUNC void SendReadNeeded(_in_ NETSRC_FILTER 	*p_this);
PRVFUNC void RemoveChunk(_in_ NETSRC_FILTER *p_this,
			 _in_ XULONG         num_bytes);
PRVFUNC void RemoveAllData(_in_ NETSRC_FILTER *p_this);
PRVFUNC void RemoveOldDataForOverrun(_in_ NETSRC_FILTER *p_this);
PRVFUNC void AddToHfifoAndBuffer (
    _in_ NETSRC_FILTER 	               	*p_this,
    _in_ const DEST_CONTENT_HEADER 	*p_header);
PRVFUNC XBOOL IsEnoughDataToPush(_in_ NETSRC_FILTER *p_this,
				 _in_ XULONG         threshold);

PRVFUNC void NetRxSrvNotifyFunc(_in_ NET_RX_SRV_NFY_DATA *p_data);
PRVFUNC void FillBuffer(_in_ NETSRC_FILTER *p_this);

/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
PRVFUNC const char *NetPumpFsmStateToString(_in_ NETSRC_PUMP_STATE state);
PRVFUNC const char *NetThreshFsmStateToString(_in_ NETSRC_THRESH_STATE state);
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)
PRVFUNC const char *NetPumpFsmEventToString(_in_ NET_PUMP_EVENT_TAG pump_event_tag);
PRVFUNC const char *NetThreshFsmEventToString(_in_ NET_THRESH_EVENT_TAG threshold_event_tag);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS NETSRC_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NETSRC_Init");
    MS_STATUS    ms_status = MS_STATUS_OK;


    FilterVt.filter_attach = FilterAttach;
    FilterVt.filter_detach = FilterDetach;
    FilterVt.filter_get_source = FilterGetSource;
    FilterVt.filter_get_dest = FilterGetDest;
    FilterVt.filter_destruct = FilterDestruct;

    SrcPushVt.source_push_attach_dest 	     = SrcPushAttachDest;
    SrcPushVt.source_push_detach_dest 	     = SrcPushDetachDest;
    SrcPushVt.source_push_get_filter 	     = SrcPushGetFilter;
    SrcPushVt.source_push_command 	     = SrcPushCommand;
    SrcPushVt.source_push_query_prop 	     = SrcPushQueryProp;
    SrcPushVt.source_push_set_threshold      = SrcPushSetThreshold;
    SrcPushVt.source_push_data_was_read      = SrcPushDataWasRead;
    SrcPushVt.source_push_empty_buffers_done = SrcPushEmptyBuffersDone;

    /* Load NetSrcOptimalBufferingLevel */
    ms_status = CONFIG_MGR_GetValueSignedInt32("NetSrcOptimalBufferingLevel",
					       &NetSrcOptimalBufferingLevel);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load NumChunksToBufferBeforeDemux */
    ms_status = CONFIG_MGR_GetValueSignedInt32("NumChunksToBufferBeforeDemux",
					       &NumChunksToBufferBeforeDemux);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* reigster job engine job handlers. */
    ITEM_RegisterFilterJobHandler(MS_JOB_ID_EMPTY_BUFFERS,
				  E_MS_FILTER_TYPE_NET_SRC,
				  HandleEmptyBuffersJob);

    ITEM_RegisterFilterJobHandler(MS_JOB_ID_START_RX_SERVER,
				  E_MS_FILTER_TYPE_NET_SRC,
				  HandleStartServerJob);

    ITEM_RegisterFilterJobHandler(MS_JOB_ID_START_NETWORK_PUMPING,
				  E_MS_FILTER_TYPE_NET_SRC,
				  HandleStartPumpingJob);

    ITEM_RegisterFilterJobHandler(MS_JOB_ID_CONSTRUCT_NET_RECV_SERVER,
				  E_MS_FILTER_TYPE_NET_SRC,
				  HandleConstructNetRecvSeverJob);


    XDEBUG_TRACE2_0("init complete\n");

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC void NETSRC_Construct(_in_ NETSRC_FILTER   *p_this,
			      _in_ ITEM            *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("NETSRC_Construct");

    XDEBUG_TRACE2_2("IN p_this= %#x, p_item = %#x\n", p_this, p_item);

    /* nullify whole struct */
    memset(p_this, 0, sizeof(NETSRC_FILTER));

    /* hook virtual tables */
    p_this->filter.p_vt = &FilterVt;
    p_this->src_push.p_vt = &SrcPushVt;

    /* init super classes */
    p_this->filter.type = E_MS_FILTER_TYPE_NET_SRC;
    p_this->filter.num_items = 0;
    p_this->p_attached_dest = XNULL;

    /* initialize some members with significant (non nil) values */
    p_this->p_item = p_item;
    p_this->pump_state = E_NSRC_PUMP_ST_STOPPED;
    p_this->thresh_state = E_NSRC_THRESH_ST_OVERRUN_BUFFERS;
    p_this->is_empty_buffers_job = XFALSE;
}

/*===========================================================================*/
PUBFUNC void NETSRC_Destruct(NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("NETSRC_Destruct");

    XDEBUG_TRACE2_1("IN p_this= %#x\n", p_this);

    memset(p_this, 0, sizeof(p_this));
}

/*===========================================================================*/
PUBFUNC void NETSRC_Term(void)
{
}

/*===========================================================================*/
PUBFUNC MS_STATUS NETSRC_DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/

/**
 * @brief implementation of virtual funtion
 * @sa FILTER_AttachFilter
 */
PRVFUNC void FilterAttach(_in_ MS_FILTER      *p_filter,
			  _in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    NETSRC_FILTER *p_this = NETSRC_DOWNCAST_FILTER(p_filter);

    switch (type)
    {
        case E_ATTACH_DEST_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            FILTER_AttachFilter(p_other_filter, p_item, E_ATTACH_SOURCE_PUSH,
				(void*)NETSRC_UPCAST_SRC_PUSH(p_this));
            break;

        case E_ATTACH_DEST_PUSH:
            p_other_dest_push = (MS_DEST_PUSH*)p_other;
            DESTPUSH_AttachSource(
		p_other_dest_push,
		p_item, NETSRC_UPCAST_SRC_PUSH(p_this));
            break;

	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
            break;
    }
    return;
}


/**
 * @brief implementation of virtual funtion
 * @sa FILTER_DetachFilter
 */
PRVFUNC void FilterDetach(_in_ MS_FILTER      *p_filter,
			  _in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");
    NETSRC_FILTER* p_this = NETSRC_DOWNCAST_FILTER(p_filter);

    switch (type)
    {
        case E_ATTACH_DEST_FILTER:
            SRCPUSH_DetachDest(NETSRC_UPCAST_SRC_PUSH(p_this), p_item);
            break;
	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid detach filter type");
            break;
    }
    return;
}


/**
 * @brief implementation of virtual funtion
 * @sa FILTER_GetSource
 */
PRVFUNC MS_FILTER *FilterGetSource (_in_ MS_FILTER  *p_filter,
				    _in_ ITEM  *p_item)
{
    return XNULL;
}

/**
 * @brief implementation of virtual funtion
 * @sa FILTER_GetDest
 */
PRVFUNC MS_FILTER *FilterGetDest (_in_ MS_FILTER  *p_filter,
				  _in_ ITEM       *p_item)
{
    NETSRC_FILTER *p_this = NETSRC_DOWNCAST_FILTER(p_filter);
    return DESTPUSH_GetFilter(p_this->p_attached_dest);
}

/**
 * @brief implementation of virtual funtion
 * @sa FILTER_Destruct
 */
PRVFUNC void FilterDestruct (_in_ MS_FILTER *p_filter)
{
    NETSRC_Destruct(NETSRC_DOWNCAST_FILTER(p_filter));
    return;
}


/*****************************************************************************\
  \SrcPush interface implementation
\*****************************************************************************/

/**
 * @brief implementation of virtual funtion
 * @sa SRCPUSH_AttachDest
 */
PRVFUNC void SrcPushAttachDest(_in_ MS_SRC_PUSH     *p_src_push,
			       _in_ ITEM            *p_item,
			       _in_ MS_DEST_PUSH    *p_attached_dest)
{
    NETSRC_FILTER *p_this = NETSRC_DOWNCAST_SRC_PUSH(p_src_push);

    p_this->p_attached_dest = p_attached_dest;

    return;
}

/**
 * @brief implementation of virtual funtion
 * @sa SRCPUSH_DetachDest
 */
PRVFUNC void SrcPushDetachDest(_in_ MS_SRC_PUSH  *p_src_push,
			       _in_ ITEM    *p_item)
{
    NETSRC_FILTER *p_this = NETSRC_DOWNCAST_SRC_PUSH(p_src_push);

    p_this->p_attached_dest = (MS_DEST_PUSH*)XNULL;

    return;
}

/**
 * @brief implementation of virtual funtion
 * @sa SRCPUSH_GetFilter
 */
PRVFUNC MS_FILTER *SrcPushGetFilter(_in_  MS_SRC_PUSH  *p_src_push)
{
    NETSRC_FILTER *p_this = NETSRC_DOWNCAST_SRC_PUSH(p_src_push);

    return NETSRC_UPCAST_FILTER(p_this);
}

/**
 * @brief implementation of virtual funtion
 * @sa SRCPUSH_Command
 */
PRVFUNC void SrcPushCommand(_in_ MS_SRC_PUSH   *p_src_push,
			    _in_ MS_DEST_PUSH  *p_caller,
			    _in_ const SRC_CMD *command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");

    MS_ASSERT((command->tag > E_SRC_CMD_UNDEF_TAG) &&
		  (command->tag < E_SRC_CMD_LAST_TAG));

    switch (command->tag)
    {
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	    /* ignore */
            break;
	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_FRAME_DECODED:
            MS_ASSERT_ZERO("not expected");
	    break;
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG: /* underflow */
	    /** @todo  add handling of this event (underflow) */

	    XDEBUG_WARN1_0("command DEST_FINISHED_CONSUMING_DATA"
			   " not supported, ignoring.");
	    break;
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("invalid command");
	    break;
    }

    return;
}

/**
 * @brief implementation of virtual funtion
 * @sa SRCPUSH_QueryProp
 */
PRVFUNC void SrcPushQueryProp(_in_ MS_SRC_PUSH        *p_src_push,
			      _in_ MS_DEST_PUSH      *p_caller,
			      _in_out_ SRC_PUSH_QUERY    *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

    NETSRC_FILTER *p_this = NETSRC_DOWNCAST_SRC_PUSH(p_src_push);
    XDEBUG_TRACE3_3("IN p_src_push= %#x, p_caller= %#x, query_tag= %d \n",
                    p_src_push, p_caller, p_query->tag);

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
		  (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch (p_query->tag)
    {
        case E_SRC_PUSH_QUERY_TAG_BUFFER:
            p_query->data.buffer_data.buffer_size =
		BUFFER_MGR_GetCapacity(&p_this->buffer);
	    XDEBUG_TRACE3_1("OUT p_query->data.buffer_data.buffer_size= %d \n",
                            p_query->data.buffer_data.buffer_size);
            break;
	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS: /* This filter is not in use */
	    XDEBUG_ERR1_1("query %d unexpected", p_query->tag);
	    MS_ASSERT_ZERO("unexpected query");
            break;
    }

    return;
}

/**
 * @brief implementation of virtual funtion
 * @sa SRCPUSH_SetThreshold
 */
PRVFUNC void SrcPushSetThreshold(_in_ MS_SRC_PUSH     *p_src_push,
				 _in_ MS_DEST_PUSH    *p_caller,
				 _in_ XULONG          size)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushSetThreshold");

    NETSRC_FILTER *p_this = NETSRC_DOWNCAST_SRC_PUSH(p_src_push);

    /* for the time being make sure push threshold is only set once */
    if(p_this->normal_threshold > 0u)
    {
        MS_ASSERT_ZERO("Netsrc threshold is already set");
    }

    /* keep the threshold */
    p_this->normal_threshold = size;

    /* send event to threshold fsm */
    NetThreshFsm(p_this, E_NET_THRESH_EVENT_SET_THRESH);

    return;
}

/**
 * @brief implementation of virtual funtion
 * @sa SRCPUSH_DataWasRead
 */
PRVFUNC void SrcPushDataWasRead(
    _in_ MS_SRC_PUSH                          	*p_src_push,
    _in_ MS_DEST_PUSH                         	*p_caller,
    _in_ MS_STATUS                               ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO    	*p_info)
{
    NETSRC_FILTER *p_this = NETSRC_DOWNCAST_SRC_PUSH(p_src_push);
    NET_PUMP_EVENT event;

    event.tag = E_NET_PUMP_EVENT_DATA_WAS_READ;
    event.u.data_was_read.ms_status = ms_status;
    event.u.data_was_read.p_info = p_info;

    /* send event to fsm */
    NetPumpFsm(p_this, &event);
}

/**
 * @brief implementation of virtual funtion
 * @sa SRCPUSH_EmptyBuffersDone
 */
PRVFUNC void SrcPushEmptyBuffersDone(_in_ MS_SRC_PUSH   *p_src_push,
				     _in_ MS_DEST_PUSH  *p_caller,
				     _in_ MS_STATUS    	 ms_status)
{
    NETSRC_FILTER  *p_this = NETSRC_DOWNCAST_SRC_PUSH(p_src_push);
    NET_PUMP_EVENT event;

    /* check if this is part of the empty buffers job or not */
    if (p_this->is_empty_buffers_job) /* empty buffers was part of job */
    {
	/* lower flag */
	p_this->is_empty_buffers_job = XFALSE;

	/* notify that job has completed */
	ITEM_JobDone(p_this->p_item, MS_JOB_ID_EMPTY_BUFFERS, ms_status);
    }
    else  /* empty buffers was initiated by this filter */
    {
	/* send event to fsm */
	event.tag = E_NET_PUMP_EVENT_EMPTY_BUFFERS_DONE;
	event.u.empty_buffers_done.ms_status = ms_status;
	NetPumpFsm(p_this, &event);
    }
}

/*****************************************************************************\
  \Generic Private Function Implementation
\*****************************************************************************/


/**
 * @brief Handles the MS_JOB_ID_EMPTY_BUFFERS job
 *
  @param job_id ID of the job
  @param operation determines whether the caller request to do or undo the job
  @param p_user_data Pointer to user data which must be pointer to this filter.
*/
PRVFUNC void HandleEmptyBuffersJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEmptyBuffersJob");

    NETSRC_FILTER  *p_this = (NETSRC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_EMPTY_BUFFERS);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    /* raise flag to remember that this 'empty buffers' request is done for the
       Job */
    p_this->is_empty_buffers_job = XTRUE;

    /* send empty buffers command to the dest filter */
    DESTPUSH_EmptyBuffers(p_this->p_attached_dest,
			  NETSRC_UPCAST_SRC_PUSH(p_this));
}


/**
   @brief Handles the MS_JOB_ID_START_RX_SERVER job

   @param job_id ID of the job
   @param operation determines whether the caller request to do or undo the job
   @param p_user_data Pointer to user data which must be pointer to this filter.
   */
PRVFUNC void HandleStartServerJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartServerJob");

    NETSRC_FILTER  *p_this = (NETSRC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_START_RX_SERVER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    DoStartServerJob(p_this);
	    break;
	case E_JOB_OPERATION_UNDO:
	    UndoStartServerJob(p_this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("invalid operation");
	    break;
    }
}



/**
  @brief starts the net recv server.

  @param p_this pointer to this filter
  @return
  */
PRVFUNC void DoStartServerJob(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("DoStartServerJob");
    XDEBUG_TRACE2_1("p_this = %p", p_this);
    /* start the server */
    NET_RX_SRV_Start(p_this->p_net_rx_server);
}



/**
  @brief stops the net recv server.

  @param p_this pointer to this filter
  @return
  */
PRVFUNC void UndoStartServerJob(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("UndoStartServerJob");
    XDEBUG_TRACE2_1("p_this = %p", p_this);
    /* stop the server */
    NET_RX_SRV_Stop(p_this->p_net_rx_server);
}


/**
  @brief Handles the MS_JOB_ID_START_NETWORK_PUMPING job

  @param job_id ID of the job
  @param operation determines whether the caller request to do or undo the job
  @param p_user_data Pointer to user data which must be pointer to this filter.
  */
PRVFUNC void HandleStartPumpingJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStartPumpingJob");

    NETSRC_FILTER  *p_this = (NETSRC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_START_NETWORK_PUMPING);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    DoStartPumpingJob(p_this);
	    break;
	case E_JOB_OPERATION_UNDO:
	    UndoStartPumpingJob(p_this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("invalid operation");
	    break;
    }
}

/**
  @brief starts pumping data, until this point the filer was continously
  overwriting it's buffer with data received from the network, but not pumping
  it downstream to other filters.

  @param p_this pointer to this filter
  @return
  */
PRVFUNC void DoStartPumpingJob(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("DoStartPumpingJob");
    NET_PUMP_EVENT event;

    XDEBUG_TRACE2_1("p_this = %p", p_this);

    /* send event to pump fsm */
    event.tag = E_NET_PUMP_EVENT_START_PUMPING;
    NetPumpFsm(p_this, &event);
}


/**
  @brief stops the pumping. This job should be a run job, since it's
  relevant only after pumping has started (as a result of FilterRun).

  @param p_this pointer to this filter
  @return
  */
PRVFUNC void UndoStartPumpingJob(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("UndoStartPumpingJob");
    NET_PUMP_EVENT event;
    XDEBUG_TRACE2_1("p_this = %p", p_this);

    /* send event to fsm */
    event.tag = E_NET_PUMP_EVENT_STOP_PUMPING;
    NetPumpFsm(p_this, &event);
}


/**
  @brief Notifies job machine that pump has started

  @param p_this pointer to this filter
  @return
  */
PRVFUNC void StartPumpingJobDone(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("StartPumpingJobDone");

    XDEBUG_TRACE2_0("Net src started pumping");
    ITEM_JobDone(p_this->p_item, MS_JOB_ID_START_NETWORK_PUMPING, MS_STATUS_OK);
}


/**
  @brief Notifies job machine that pump has stopped

  @param p_this pointer to this filter
  @return
  */
PRVFUNC void StartPumpingJobUndone(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("StartPumpingJobUndone");

    XDEBUG_TRACE2_0("Net src stopped pumping");
    ITEM_JobUndone(p_this->p_item,
		   MS_JOB_ID_START_NETWORK_PUMPING);
}



/**
  @brief Handles the MS_JOB_ID_CONSTRUCT_NET_RECV_SERVER job

  @param job_id ID of the job
  @param operation determines whether the caller request to do or undo the job
  @param p_user_data Pointer to user data which must be pointer to this filter.
  */
PRVFUNC void HandleConstructNetRecvSeverJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConstructNetRecvSeverJob");

    NETSRC_FILTER  *p_this = (NETSRC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_CONSTRUCT_NET_RECV_SERVER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    DoConstructNetRecvSeverJob(p_this);
	    break;
	case E_JOB_OPERATION_UNDO:
	    UndoConstructNetRecvSeverJob(p_this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("invalid operation");
	    break;
    }
}



PRVFUNC void DoConstructNetRecvSeverJob(_in_ NETSRC_FILTER *p_this)
/**
  @brief allocates and construct the net receive server

  @param p_this pointer to this filter
  @return
  */
{
    XDEBUG_DEFINE_FUNC_INFO("DoConstructNetRecvSeverJob");
    MS_STATUS 		 ms_status 	 = MS_STATUS_OK;
    DEST_QUERY 		 query;
    const MS_NET_SRC    *p_net_srcs 	 = XNULL;
    int 		 num_net_srcs 	 = 0;
    char 		*p_buffer 	 = XNULL;
    unsigned int 	 buffer_capacity = 0;
    ITEM_VARIABLE        item_variable;

    XDEBUG_TRACE2_1("p_this = %p", p_this);

    /* construct the headers fifo */
    HFIFO_Construct(&p_this->hfifo, ITEM_GetPacketSize(p_this->p_item));

    /* assert that threshold has been set */
    if (p_this->normal_threshold == 0)
    {
	MS_ASSERT_ZERO("threshold has not been set");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* get buffer params */
    ITEM_GetVariable(p_this->p_item, E_ITEM_VAR_TYPE_BUFFER, &item_variable);
    p_buffer = item_variable.u.buffer.address;
    buffer_capacity = item_variable.u.buffer.size;
    if (buffer_capacity == 0)
    {
	MS_ASSERT_ZERO("Buffer was not allocated yet");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* setup local buffer manager */
    BUFFER_MGR_Construct(&p_this->buffer,
			 p_buffer,
			 buffer_capacity);

    /* get alignment restrictions */
    query.tag = E_DEST_QUERY_TAG_READ_REQUIREMENTS;

    DESTPUSH_QueryProp(p_this->p_attached_dest,
		       NETSRC_UPCAST_SRC_PUSH(p_this),
		       &query);

    /* calculate push quantum */
    p_this->push_quantum = MSUTILS_Lcm(
	query.data.read_requirements_data.quantum_size_bytes,
	query.data.read_requirements_data.alignment_bytes);

#ifndef USING_RTSP_SERVER
    /* when using the ipfrontend device we will not receive any
       netsrc. According to the new design Shim is in charge of configuring
       the ipfrontend including IP address, so we have no need for netsrc.
       Also when using the Linux ip stack, there is no reason for us to
       receive the netsrc (IP address) and open and configure the sockets.
       I think the Shim should open and bind the sockets, and then pass the
       socket descriptor to us, via a `device' resolve function.
    */
    ITEM_GetVariable(p_this->p_item,
		     E_ITEM_VAR_TYPE_NET_SOURCES,
		     &item_variable);
    num_net_srcs = item_variable.u.net_sources.num_net_srcs;
    p_net_srcs = item_variable.u.net_sources.p_net_srcs;
#endif

    /* allocate and construct the server object */
    p_this->p_net_rx_server = NET_RX_SRV_New();
    if (p_this->p_net_rx_server == XNULL)
    {
	XDEBUG_ERR1_1("p_this = %p, can't allocate new net_rx_server", p_this);
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    NET_RX_SRV_Construct(
	p_this->p_net_rx_server,
	ITEM_GetXconnection(p_this->p_item),
	p_this,
	NetRxSrvNotifyFunc,
	p_buffer,
	buffer_capacity,
	NetSrcOptimalBufferingLevel+p_this->normal_threshold,
	ITEM_GetPacketSize(p_this->p_item),
	p_this->push_quantum,
	p_net_srcs, num_net_srcs);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	if (p_this->p_net_rx_server != XNULL)
	{
	    /* free server */
	    NET_RX_SRV_Free(p_this->p_net_rx_server);
	}

	/* notify that job has completed unsuccessfully */
	ITEM_JobDone(p_this->p_item,
		     MS_JOB_ID_CONSTRUCT_NET_RECV_SERVER,
		     ms_status);
    }
}


/**
  @brief destructs the net receive server.

  @param p_this pointer to this filter
  @return
  */
PRVFUNC void UndoConstructNetRecvSeverJob(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("UndoConstructNetRecvSeverJob");
    XDEBUG_TRACE2_1("p_this = %p", p_this);

    /* destruct the server object */
    NET_RX_SRV_Destruct(p_this->p_net_rx_server);
}


/**
  @brief This function runs on the event_mgr callback, and notifies this
  filter that sml data has been received

  @param p_data   data specific for each notification (according to type)
  @return
  */
PRVFUNC void NetRxSrvNotifyFunc(_in_ NET_RX_SRV_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO("NetRxSrvNotifyFunc");
    NETSRC_FILTER *p_this = p_data->p_user_data;

    switch(p_data->tag)
    {
	case E_NET_RX_SRV_CONSTRUCTED:
	    HandleNetRxNfyServerConstructed(p_this,
					    &p_data->u.server_constructed);
	    break;

	case E_NET_RX_SRV_DESTRUCTED:
	    HandleNetRxNfyServerDestructed(p_this);
	    break;

	case E_NET_RX_SRV_STARTED:
	    HandleNetRxNfyServerStarted(p_this,
					&p_data->u.server_started);
	    break;

	case E_NET_RX_SRV_STOPPED:
	    HandleNetRxNfyServerStopped(p_this);
	    break;

	case E_NET_RX_SRV_SRC_RUNNING:
	    HandleNetRxNfyNetSrcRunning(p_this, &p_data->u.net_src);
	    break;

	case E_NET_RX_SRV_SRC_TIMEOUT:
	    HandleNetRxNfyNetSrcTimeout(p_this, &p_data->u.net_src);
	    break;

	case E_NET_RX_SRV_PTS_TO_NPT:
	    HandleNetRxNfyPtsToNpt(p_this, &p_data->u.pts_to_npt);
	    break;

	case E_NET_RX_SRV_CHUNK_READY:
	    HandleNetRxNfyChunkReady(p_this, &p_data->u.chunk_ready);
	    break;

	case E_NET_RX_SRV_CHUNK_RELEASED:
	    HandleNetRxNfyChunkReleased(p_this, &p_data->u.chunk_released);
	    break;

	case E_NET_RX_SRV_OVERFLOW:
	    HandleNetRxNfyOverflow(p_this);
	    break;

	case E_NET_RX_SRV_SPEED_CHANGED:
	    HandleNetRxNfySpeedChanged(p_this, &p_data->u.speed_change);
	    break;

	case E_NET_RX_SRV_EMPTY_BUFFERS:
	    HandleNetRxNfyEmptyBuffers(p_this);
	    break;

	case E_NET_RX_SRV_PMT:
	    HandleNetRxNfyPmt(p_this, &p_data->u.pmt);
	    break;

	case E_NET_RX_SRV_ERROR:
	    HandleNetRxNfyError(p_this, &p_data->u.error);
	    break;

	case E_NET_RX_SRV_NFY_INVALID:
	case E_NET_RX_SRV_NFY_LAST:
	    MS_ASSERT_ZERO("bad notification (last or invalid)");
	    break;
    }
}



/**
  @brief Handler for NetRxSrvNotify server constructed. This event is not
  sent to the fsms.

  @param p_this Pointer to our object
  @param p_constructed data describing status of the constructed server
  @return
*/
PRVFUNC void HandleNetRxNfyServerConstructed(
    _in_ NETSRC_FILTER   *p_this,
    _in_ NET_RX_SRV_SERVER_CONSTRUCTED_INFO *p_constructed)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyServerConstructed");
    XDEBUG_TRACE1_2("p_this = %p, status = %s",
		    p_this, MS_StatusToString(p_constructed->ms_status));

    ITEM_JobDone(p_this->p_item,
		 MS_JOB_ID_CONSTRUCT_NET_RECV_SERVER,
		 p_constructed->ms_status);
}



/**
  @brief Handler for NetRxSrvNotify server destructed. This event is not
  sent to the fsms.

  @param p_this Pointer to our object
  @return
*/
PRVFUNC void HandleNetRxNfyServerDestructed(_in_ NETSRC_FILTER   *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyServerDestructed");
    XDEBUG_TRACE1_1("p_this = %p", p_this);

    /* free the memory allocated by net receive server */
    NET_RX_SRV_Free(p_this->p_net_rx_server);

    ITEM_JobUndone(p_this->p_item, MS_JOB_ID_CONSTRUCT_NET_RECV_SERVER);
}


/**
  @brief Handler for NetRxSrvNotify server started. This event is not
  sent to the fsms.

  @param p_this Pointer to our object
  @param p_started data describing status of the started server
  @return
*/
PRVFUNC void HandleNetRxNfyServerStarted(
    _in_ NETSRC_FILTER   *p_this,
    _in_ NET_RX_SRV_SERVER_STARTED_INFO *p_started)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyServerStarted");
    XDEBUG_TRACE1_2("p_this = %p, status = %s",
		    p_this, MS_StatusToString(p_started->ms_status));

    ITEM_JobDone(p_this->p_item,
		 MS_JOB_ID_START_RX_SERVER,
		 p_started->ms_status);
}


/**
  @brief Handler for NetRxSrvNotify server stopped. This event is sent
  to the pump fsm.

  @param p_this Pointer to our object
  @return
*/
PRVFUNC void HandleNetRxNfyServerStopped(_in_ NETSRC_FILTER   *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyServerStopped");
    XDEBUG_TRACE1_1("p_this = %p", p_this);

    ITEM_JobUndone(p_this->p_item,
		   MS_JOB_ID_START_RX_SERVER);
}


/**
  @brief Handler for NetRxSrvNotify net src running. This event is not
  sent to the fsm.

  @param p_this Pointer to our object
  @param p_net_src pointer to net_src object
  @return
*/
PRVFUNC void HandleNetRxNfyNetSrcRunning(_in_ NETSRC_FILTER   	*p_this,
					 _in_ MS_NET_SRC       	*p_net_src)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyNetSrcRunning");

    ITEM_EVENT item_event;

    XDEBUG_TRACE1_3("p_this = %p, address = %s:%d",
		    p_this, p_net_src->ip_address, p_net_src->port_num);

    item_event.type = E_ITEM_EVENT_TYPE_NET_SRC_EVENT;
    item_event.u.net_src_event.is_running = XTRUE;
    item_event.u.net_src_event.net_src = *p_net_src;
    ITEM_RaiseEvent(p_this->p_item, &item_event);
}


/**
  @brief Handler for NetRxSrvNotify net src timeout. This event is not
  sent to the fsm.

  @param p_this Pointer to our object
  @param p_net_src pointer to net_src object
  @return
*/
PRVFUNC void HandleNetRxNfyNetSrcTimeout(_in_ NETSRC_FILTER   	*p_this,
					 _in_ MS_NET_SRC     	*p_net_src)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyNetSrcTimeout");

    ITEM_EVENT item_event;

    XDEBUG_TRACE1_3("p_this = %p, address = %s:%d",
		    p_this, p_net_src->ip_address, p_net_src->port_num);

    item_event.type = E_ITEM_EVENT_TYPE_NET_SRC_EVENT;
    item_event.u.net_src_event.is_running = XFALSE;
    item_event.u.net_src_event.net_src = *p_net_src;
    ITEM_RaiseEvent(p_this->p_item, &item_event);
}


/**
  @brief Handler for NetRxSrvNotify pts to npt event. This event is not
  sent to the fsm.

  @param p_this Pointer to our object
  @param p_pts_npt pointer to pts_npt object
  @return
*/
PRVFUNC void HandleNetRxNfyPtsToNpt(_in_ NETSRC_FILTER   	*p_this,
				    _in_ MS_PTS_NPT     	*p_pts_npt)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyPtsToNpt");

    ITEM_EVENT item_event;

    XDEBUG_TRACE1_3("p_this = %p, pts = %d, npt = %d",
		    p_this, p_pts_npt->pts, p_pts_npt->npt);

    item_event.type = E_ITEM_EVENT_TYPE_PTS_TO_NPT_EVENT;
    item_event.u.pts_to_npt = *p_pts_npt;
    ITEM_RaiseEvent(p_this->p_item, &item_event);
}



/**
  @brief Handler for NetRxSrvNotify chunk fsm.

  @param p_this Pointer to our object
  @param p_chunk_ready points to chunk_ready info (header etc.)
  @return
*/
PRVFUNC void HandleNetRxNfyChunkReady(
    _in_ NETSRC_FILTER 				*p_this,
    _in_ const NET_RX_SRV_CHUNK_READY_INFO     	*p_chunk_ready)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyChunkReady");
    XULONG    number_of_bytes;
    char      *p_address;
    XULONG    number_of_bytes_aux;
    char      *p_address_aux;
    const DEST_PUSH_READ_NEEDED_INFO *p_read_needed =
	&p_chunk_ready->read_needed;

    /* check that header is correct size */
    MS_ASSERT(
	(p_read_needed->header.num_bytes + p_read_needed->header.num_bytes_aux)
	== DESTINATION_HEADER_GET_TOTAL_BYTES(p_read_needed->header));

    XDEBUG_TRACE3_3(
	"p_this = %p, num_bytes = %lu, buffer_size(before adding) = %d",
	p_this,
	DESTINATION_HEADER_GET_TOTAL_BYTES(p_read_needed->header),
	BUFFER_MGR_GetSize(&p_this->buffer));

    /* check that buffer pointers in this filter and in net_recv_server
       are synchronized */
    BUFFER_MGR_GetWritePointers(&p_this->buffer,
				&number_of_bytes, &p_address,
				&number_of_bytes_aux, &p_address_aux);
    MS_ASSERT(p_address == p_read_needed->header.p_src);

    /* add data to hfifo and buffer_mgr */
    AddToHfifoAndBuffer(p_this, &p_read_needed->header);
}


/**
  @brief Add new chunk to buffer and add header to Hfifo.

  @param p_this Pointer to our object
  @param p_header description of added chunk
  @return
*/
PRVFUNC void AddToHfifoAndBuffer (
    _in_ NETSRC_FILTER 	               	*p_this,
    _in_ const DEST_CONTENT_HEADER 	*p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("AddToHfifoAndBuffer");
    MS_STATUS ms_status = MS_STATUS_OK;

    /* add the header to the hfifo */
    ms_status = HFIFO_AddHeader(&p_this->hfifo, p_header);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* add the number of bytes to the buffer_mgr to update the pointers */
    ms_status = BUFFER_MGR_AdvanceWritePointers(
	&p_this->buffer,
	DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header));
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    if (ms_status == MS_STATUS_OK)
    {
	/* send event to threshold fsm */
	NetThreshFsm(p_this, E_NET_THRESH_EVENT_DATA_ADDED);
    }
    else /* failed to add to buffer, buffer managment error */
    {
	MS_ASSERT_ZERO("buffer managing error");
	/* notify client that we can't continue */
	ITEM_FatalError(p_this->p_item, MS_STATUS_ERROR);
    }
}



/**
  @brief Handler for NetRxSrvNotify chunk fsm. No event is sent to the
  fsm.

  @param p_this Pointer to our object
  @param p_chunk_released description of released chunk
  @return
*/
PRVFUNC void HandleNetRxNfyChunkReleased (
    _in_ NETSRC_FILTER 	               		*p_this,
    _in_ const NET_RX_SRV_CHUNK_RELEASED_INFO 	*p_chunk_released)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyChunkReleased");
    XDEBUG_TRACE3_1("num_bytes = %d", p_chunk_released->num_bytes);
    /* check hfifo holds more data than was released */
/*     MS_ASSERT(p_chunk_released->num_bytes <= */
/* 		  HFIFO_GetTotalNumOfBytes(&p_this->hfifo)); */
}


/**
  @brief Handler for NetRecvServer overflow event.

  @param p_this Pointer to our object
  @return
*/
PRVFUNC void HandleNetRxNfyOverflow(_in_ NETSRC_FILTER	*p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyOverflow");
    NET_THRESH_EVENT_TAG event_tag;
    XDEBUG_WARN1_2("p_this = %p, buffer_size = %d",
		  p_this, BUFFER_MGR_GetSize(&p_this->buffer));
    /* send event to thresh fsm */
    event_tag = E_NET_THRESH_EVENT_OVERFLOW;
    NetThreshFsm(p_this, event_tag);
}


/**
  @brief Handler for NetRxSrvNotify speed change. This event is not
  sent to the fsm

  @param p_this Pointer to our object
  @param p_speed_info pointer to net_src object
  @return
*/
PRVFUNC void HandleNetRxNfySpeedChanged(
    _in_ NETSRC_FILTER   	*p_this,
    _in_ NET_RX_SRV_SPEED_INFO 	*p_speed_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfySpeedChanged");
    DEST_CMD command;

    /* this doesn't go through the fsm */
    command.tag = E_DEST_CMD_SET_SPEED_TAG;
    command.data.set_speed_data.p_item = p_this->p_item;
    command.data.set_speed_data.is_key_frame = p_speed_info->is_key_frame;
    command.data.set_speed_data.speed = p_speed_info->new_speed;
    command.data.set_speed_data.display_slave_mode = false;
    command.data.set_speed_data.key_frame_per_sec =
	p_speed_info->key_frame_per_sec;
    /* NOTE: I'm assuming in key_frame_mode,
       speed == num frames per second */
    XDEBUG_TRACE1_2(
	"Sending speed change: speed is %d, mode is %s",
	command.data.set_speed_data.speed,
	(command.data.set_speed_data.
	 is_key_frame?"I-frames":"smooth"));

    /* send change speed command onto dest */
    DESTPUSH_Command(p_this->p_attached_dest,
		     NETSRC_UPCAST_SRC_PUSH(p_this), &command);

    return;
}



/**
  @brief Handler for NetRxSrvNotify empty buffers.
  sent to the fsm

  @param p_this Pointer to our object
  @return
*/
PRVFUNC void HandleNetRxNfyEmptyBuffers(_in_ NETSRC_FILTER  *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyEmptyBuffers");
    NET_PUMP_EVENT event;
    /* Will transition controller exists in the client? Which means
       we should not receive an empty_buffers command from network */
    MS_ASSERT_ZERO("Empty buffers event is not expected");

    /* TBD: Do we really not expect empty_buffers in the netsrc? */
    event.tag = E_NET_PUMP_EVENT_EMPTY_BUFFERS;
    NetPumpFsm(p_this, &event);
}



/**
  @brief Handler for NetRxSrvNotify pmt. This event is not sent to the
  fsm.

  @param p_this Pointer to our object
  @param p_pmt_info pointer to pmt info
  @return void
*/
PRVFUNC void HandleNetRxNfyPmt(_in_ NETSRC_FILTER       *p_this,
			       _in_ NET_RX_SRV_PMT_INFO *p_pmt_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyPmt");
    DEST_CMD command;
    ITEM_EVENT item_event;

    XDEBUG_TRACE2_3("size = %d, p_data = %p, "
		    "packet_num = %lu",
		    p_pmt_info->pmt_len,
		    p_pmt_info->p_pmt,
		    p_pmt_info->start_packet_num);

    /* send command on to rest of chain */
    command.tag = E_DEST_CMD_SEND_PMT_DATA;
    command.data.send_pmt_data.p_data = p_pmt_info->p_pmt;
    command.data.send_pmt_data.length = p_pmt_info->pmt_len;
    XI64SetLong(&command.data.send_pmt_data.start_packet64,
		0, p_pmt_info->start_packet_num);

    DESTPUSH_Command(p_this->p_attached_dest,
		     NETSRC_UPCAST_SRC_PUSH(p_this),
		     &command);


    /* send notification to the user via ms_front */
    /** @todo remove this when meta_mgr resides in client */
    item_event.type = E_ITEM_EVENT_TYPE_PMT;
    item_event.u.pmt.size = p_pmt_info->pmt_len;
    item_event.u.pmt.data = p_pmt_info->p_pmt;
    item_event.u.pmt.p_start_packet_num =
	&command.data.send_pmt_data.start_packet64;
    ITEM_RaiseEvent(p_this->p_item, &item_event);

    return;
}


/**
  @brief Handler for NetRxSrvNotify error. This event is not sent to the
  fsm.

  @param p_this Pointer to our object
  @param p_error_info pointer to error info
  @return
*/
PRVFUNC void HandleNetRxNfyError(_in_ NETSRC_FILTER       	*p_this,
				 _in_ NET_RX_SRV_ERROR_INFO 	*p_error_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfyError");

    XDEBUG_TRACE1_2("p_this = %p, ms_status = %s",
		    p_this, MS_StatusToString(p_error_info->ms_status));

    ITEM_FatalError(p_this->p_item, p_error_info->ms_status);
}


/**
  @brief The finite state machine

  @param p_this Pointer to our object
  @param p_event  Pointer to the event sent to the fsm
  @return MS_STATUS_OK, MS_STATUS_ERROR;
  */
PRVFUNC void NetPumpFsm(_in_ NETSRC_FILTER   *p_this,
			_in_ NET_PUMP_EVENT    *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("NetPumpFsm");

    /* sanity check */
    if ((p_event->tag > E_NET_PUMP_EVENT_UNDEFINED) &&
	(p_event->tag < E_NET_PUMP_EVENT_LAST) &&
	(p_this->pump_state > E_NSRC_PUMP_ST_UNDEFINED) &&
	(p_this->pump_state < E_NSRC_PUMP_ST_LAST))
    {
	XDEBUG_TRACE2_3("p_this %p Received event %s, in state %s", p_this,
			NetPumpFsmEventToString(p_event->tag),
			NetPumpFsmStateToString(p_this->pump_state));

	switch (p_event->tag)
	{
	    case E_NET_PUMP_EVENT_START_PUMPING:
		HandleNetPumpFsmStartPumpingEvent(p_this);
		break;

	    case E_NET_PUMP_EVENT_DATA_ADDED:
		HandleNetPumpFsmDataAddedEvent(p_this);
		break;

	    case E_NET_PUMP_EVENT_DATA_WAS_READ:
		HandleNetPumpFsmDataWasReadEvent(p_this,
						 &p_event->u.data_was_read);
		break;

	    case E_NET_PUMP_EVENT_EMPTY_BUFFERS:/* TBD: Is this event needed? */
		HandleNetPumpFsmEmptyBuffersEvent(p_this);
		break;

	    case E_NET_PUMP_EVENT_OVERFLOW:
		HandleNetPumpFsmOverflowEvent(p_this);
		break;

	    case E_NET_PUMP_EVENT_EMPTY_BUFFERS_DONE:
		HandleNetPumpFsmEmptyBuffersDoneEvent(
		    p_this,
		    &p_event->u.empty_buffers_done);
		break;

	    case E_NET_PUMP_EVENT_STOP_PUMPING:
		HandleNetPumpFsmStopPumpingEvent(p_this);
		break;

	    case E_NET_PUMP_EVENT_UNDEFINED:
	    case E_NET_PUMP_EVENT_LAST:
		MS_ASSERT_ZERO("invalid event");
		break;
	}
    }
    else
    {
	MS_ASSERT_ZERO("event of state are out of range!");
	XDEBUG_ERR1_2("event = %d, state = %d",
		      p_event->tag, p_this->pump_state);
    }
}


/**
  @brief Handler for chunk received event

  @param p_this Pointer to our object
  @return None
*/
PRVFUNC void HandleNetPumpFsmDataAddedEvent(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetPumpFsmDataAddedEvent");

    switch(p_this->pump_state)
    {
	case E_NSRC_PUMP_ST_WAIT_DATA:
	    /* change state */
	    NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_READ_IN_PROGRESS);
	    /* send read needed */
	    SendReadNeeded(p_this);
	    break;

	case E_NSRC_PUMP_ST_READ_IN_PROGRESS:
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY:
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP:
	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH:
	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP:
	case E_NSRC_PUMP_ST_STOPPED:
	case E_NSRC_PUMP_ST_PUSH_ERROR:
	    /* event may arrive in these states, it is ignored */
	    break;

	case E_NSRC_PUMP_ST_UNDEFINED:
	case E_NSRC_PUMP_ST_LAST:
	    /* event should not arrive in this state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetPumpFsmStateToString(p_this->pump_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
	    break;
    }
}


/**
  @brief Release some of the "old" data in the buffer so it will be
  overrun with new data. We want the buffer level to be more or less
  NetSrcOptimalBufferingLevel.

  @param p_this   This input object
  @return
  */
PRVFUNC void RemoveOldDataForOverrun(_in_ NETSRC_FILTER 	*p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveOldDataForOverrun");

    XULONG amount_to_release = 0;
    DEST_CONTENT_HEADER first_header;

    /* sanity checks */
    MS_ASSERT(HFIFO_GetTotalNumOfBytes(&p_this->hfifo) ==
		  BUFFER_MGR_GetSize(&p_this->buffer));

    MS_ASSERT(p_this->num_pushed_bytes == 0);

    /* check if hfifo holds only continuous data (one header) */
    if (HFIFO_GetNumHeaders(&p_this->hfifo) == 1)
    {
	/* release enough data to bring us to 2/3 of optimal level */
	amount_to_release = (BUFFER_MGR_GetSize(&p_this->buffer) -
	    ((NetSrcOptimalBufferingLevel*2)/3));
	/* round it down to the push quantum */
	amount_to_release -= (amount_to_release % p_this->push_quantum);
    }
    else
    {
	/* get first header */
	HFIFO_GenerateHeader(&p_this->hfifo,
			     BUFFER_MGR_GetSize(&p_this->buffer),
			     0,
			     &first_header);
	/* will elease first header */
	amount_to_release = DESTINATION_HEADER_GET_TOTAL_BYTES(first_header);
    }

    XDEBUG_TRACE3_4("p_this = %p, current_buffer_level = %d, "
		    "num headers in hfifo = %d, amount_to_release = %d",
		    p_this, BUFFER_MGR_GetSize(&p_this->buffer),
		    HFIFO_GetNumHeaders(&p_this->hfifo), amount_to_release);

    /* make sure that we are not causing the buffer to get out of alignment */
    MS_ASSERT((amount_to_release % p_this->push_quantum) == 0);

    /* if there is enough data to release */
    if (amount_to_release > 0)
    {
	/* remove chunk from buffer */
	RemoveChunk(p_this, amount_to_release);
    }
}


/**
  @brief Send a read_needed to the destination filter.

  @param p_this   This input object
  @return
  */
PRVFUNC void SendReadNeeded(_in_ NETSRC_FILTER 	*p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("SendReadNeeded");
    DEST_PUSH_READ_NEEDED_INFO 	read_needed_info;
    int 			amount_to_push = 0;
    MS_STATUS ms_status = MS_STATUS_OK;

    /* sanity test */
    MS_ASSERT(HFIFO_GetTotalNumOfBytes(&p_this->hfifo) ==
		  BUFFER_MGR_GetSize(&p_this->buffer));

    /* get the largest header possible (request total number of bytes),
       beginning from the point we have not pushed yet*/
    HFIFO_GenerateHeader(&p_this->hfifo,
			 BUFFER_MGR_GetSize(&p_this->buffer), /* size */
			 p_this->num_pushed_bytes, /* offset */
			 &read_needed_info.header);

    /* extract amount to be pushed */
    amount_to_push =
	DESTINATION_HEADER_GET_TOTAL_BYTES(read_needed_info.header);

    /* get corresponding read pointers */
    ms_status = BUFFER_MGR_GetReadPointers(
	&p_this->buffer,
	amount_to_push, /* size */
	p_this->num_pushed_bytes, /* offset */
	&read_needed_info.header.p_src,
	&read_needed_info.header.num_bytes,
	&read_needed_info.header.p_src_aux,
	&read_needed_info.header.num_bytes_aux);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE3_3("amount_to_push = %d, buffer_size = %d"
		    " num_pushed_bytes(before this push) = %d",
		    amount_to_push,
		    BUFFER_MGR_GetSize(&p_this->buffer),
		    p_this->num_pushed_bytes);

    /* increment number of pushed bytes */
    p_this->num_pushed_bytes += amount_to_push;

    /* send read needed */
    DESTPUSH_ReadNeeded(p_this->p_attached_dest,
			NETSRC_UPCAST_SRC_PUSH(p_this),
			&read_needed_info);
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("buffer out of sync, can't send read needed");
    }
}


/**
  @brief Handler for data was read event

  @param p_this Pointer to our object
  @param p_data_was_read data was read information
  @return None
*/
PRVFUNC void HandleNetPumpFsmDataWasReadEvent(
    _in_ NETSRC_FILTER 					*p_this,
    _in_ const NET_PUMP_EVENT_DATA_WAS_READ_INFO 	*p_data_was_read)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetPumpFsmDataWasReadEvent");

    XDEBUG_TRACE3_4(
	"ms_status = %s, done = %s, bytes_read = %d,"
	" num_bytes_pushed (before this) = %d",
	MS_StatusToString(p_data_was_read->ms_status),
	XBOOL_TO_STRING(p_data_was_read->p_info->processing_done),
	(p_data_was_read->ms_status==MS_STATUS_OK?
	 p_data_was_read->p_info->bytes_read:-1),
	p_this->num_pushed_bytes);

    if (p_data_was_read->ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("p_this = %p, 'data was read' failed!", p_this);
    }

    switch(p_this->pump_state)
    {
	case E_NSRC_PUMP_ST_READ_IN_PROGRESS:
	    if (p_data_was_read->ms_status == MS_STATUS_OK)
	    {
		/* sanity test */
		MS_ASSERT(p_this->num_pushed_bytes >=
			      p_data_was_read->p_info->bytes_read);
		/* if all reads have finished, change state */
		if (p_data_was_read->p_info->processing_done)
		{
		    /* reset number of pushed bytes */
		    p_this->num_pushed_bytes = 0;
		    /* set state */
		    NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_WAIT_DATA);
		}
		else
		{
		    /* decrement number of pushed bytes */
		    p_this->num_pushed_bytes -=
			p_data_was_read->p_info->bytes_read;
		}
		/* some times the destination reports 'DataWasRead' for zero
		   bytes, just because it wants a new 'ReadNeeded'. In such
		   cases there is no need to release a chunk from the buffer */
		if (p_data_was_read->p_info->bytes_read > 0)
		{
		    /* remove from hfifo and buffer_mgr & notify server */
		    RemoveChunk(p_this, p_data_was_read->p_info->bytes_read);
		}

		/* notify threshold fsm that data was read */
		NetThreshFsm(p_this, E_NET_THRESH_EVENT_DATA_WAS_READ);
	    }
	    else /* read (push) failed with error */
	    {
		/* reset number of pushed bytes */
		p_this->num_pushed_bytes = 0;
		/* goto push error state */
		NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_PUSH_ERROR);
		/* notify item of error */
		ITEM_FatalError(p_this->p_item, p_data_was_read->ms_status);
	    }
	    break;

	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH:
	    if (p_data_was_read->ms_status == MS_STATUS_OK)
	    {
		/* sanity test */
		MS_ASSERT(p_this->num_pushed_bytes >=
			      p_data_was_read->p_info->bytes_read);
		/* if all reads have finished, change state */
		if (p_data_was_read->p_info->processing_done)
		{
		    /* reset number of pushed bytes */
		    p_this->num_pushed_bytes = 0;
		    /* change state */
		    NetPumpFsmSetState(p_this,
				       E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY);
		    /* remove all data */
		    RemoveAllData(p_this);
		    /* send empty buffers command */
		    DESTPUSH_EmptyBuffers(p_this->p_attached_dest,
					  NETSRC_UPCAST_SRC_PUSH(p_this));
		}
		else
		{
		    /* decrement number of pushed bytes */
		    p_this->num_pushed_bytes -=
			p_data_was_read->p_info->bytes_read;
		}
	    }
	    else /* read (push) failed with error */
	    {
		/* reset number of pushed bytes */
		p_this->num_pushed_bytes = 0;
		/* goto push error state */
		NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_PUSH_ERROR);
		/* notify item of error */
		ITEM_FatalError(p_this->p_item, p_data_was_read->ms_status);
	    }
	    break;

	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP:
	    if (p_data_was_read->ms_status == MS_STATUS_OK)
	    {
		/* sanity test */
		MS_ASSERT(p_this->num_pushed_bytes >=
			      p_data_was_read->p_info->bytes_read);
		/* if all reads have finished, change state */
		if (p_data_was_read->p_info->processing_done)
		{
		    /* reset number of pushed bytes */
		    p_this->num_pushed_bytes = 0;
		    /* change state */
		    NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_STOPPED);
		    /* notify that pumping has stopped */
		    StartPumpingJobUndone(p_this);
		}
		else
		{
		    /* decrement number of pushed bytes */
		    p_this->num_pushed_bytes -=
			p_data_was_read->p_info->bytes_read;
		}
	    }
	    else /* read (push) failed with error, but can still cancel */
	    {
		/* reset number of pushed bytes */
		p_this->num_pushed_bytes = 0;
		/* change state */
		NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_STOPPED);
		/* notify that pumping has stopped */
		StartPumpingJobUndone(p_this);
		/* print error message */
		MS_ASSERT_ZERO("data was read failed, during cancellation");
	    }
	    break;

	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP:
	case E_NSRC_PUMP_ST_STOPPED:
	case E_NSRC_PUMP_ST_PUSH_ERROR:
	case E_NSRC_PUMP_ST_WAIT_DATA:
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY:
	case E_NSRC_PUMP_ST_UNDEFINED:
	case E_NSRC_PUMP_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetPumpFsmStateToString(p_this->pump_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
	    break;
    }
}



/**
  @brief Releases all the data in the buffer, besides the data which
  has already been pushed on to the destination.

  @param p_this Pointer to our object
  @return None
*/
PRVFUNC void RemoveAllData(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveAllData");
    XDEBUG_TRACE1_2("p_this = %p, buffer_size = %d",
		    p_this,
		    BUFFER_MGR_GetSize(&p_this->buffer));

    /* remove whole buffer size */
    RemoveChunk(p_this, BUFFER_MGR_GetSize(&p_this->buffer));
}



/**
  @brief Removes the given amount of bytes from hfifo and buffer_mgr,
  and notifies server that chunk has been released.

  @param p_this Pointer to our object
  @param num_bytes number of bytes that have been read
  @return None
*/
PRVFUNC void RemoveChunk(_in_ NETSRC_FILTER *p_this,
			 _in_ XULONG         num_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveChunk");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_3("p_this = %p, num_bytes = %lu, buffer_size = %d",
		    p_this, num_bytes, BUFFER_MGR_GetSize(&p_this->buffer));

    /* check hfifo holds more data than was released */
    MS_ASSERT(num_bytes <= HFIFO_GetTotalNumOfBytes(&p_this->hfifo));

    /* remove data from buffer_mgr and hfifo */
    ms_status = BUFFER_MGR_AdvanceReadPointers(&p_this->buffer, num_bytes);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = HFIFO_RemoveData(&p_this->hfifo, num_bytes, 0);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* sanity test */
    MS_ASSERT(HFIFO_GetTotalNumOfBytes(&p_this->hfifo) ==
		  BUFFER_MGR_GetSize(&p_this->buffer));

XDEBUG_EXIT_POINT:
    if (ms_status == MS_STATUS_OK)
    {
	/* notify server */
	NET_RX_SRV_ReleaseChunk (p_this->p_net_rx_server, num_bytes);
    }
    else /* error occured with buffer managment */
    {
	XDEBUG_ERR1_3("p_this = %p, failed to remove chunk of %d bytes, "
		      "buffer_size = %d", p_this, num_bytes,
		      BUFFER_MGR_GetSize(&p_this->buffer));
	MS_ASSERT_ZERO("buffer managing error");
	/* notify client that we can't continue */
	ITEM_FatalError(p_this->p_item, MS_STATUS_ERROR);
    }
}


/**
  @brief Handler for empty buffers

  @param p_this Pointer to our object
  @return None
*/
PRVFUNC void HandleNetPumpFsmEmptyBuffersEvent(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetPumpFsmEmptyBuffersEvent");
    MS_ASSERT_ZERO("this functionality not supported yet");
}


/**
  @brief Handler for empty buffers

  @param p_this Pointer to our object
  @return None
*/
PRVFUNC void HandleNetPumpFsmOverflowEvent(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetPumpFsmOverflowEvent");


    switch(p_this->pump_state)
    {
	case E_NSRC_PUMP_ST_READ_IN_PROGRESS:
	    /* change state */
	    NetPumpFsmSetState(p_this,
			       E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH);
	    /* cancel current read/push */
	    DESTPUSH_CancelReadNeeded(p_this->p_attached_dest,
				      NETSRC_UPCAST_SRC_PUSH(p_this));
	    break;

	case E_NSRC_PUMP_ST_WAIT_DATA:
	    /* change state */
	    NetPumpFsmSetState(p_this,
			       E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY);
	    /* remove all data */
	    RemoveAllData(p_this);
	    /* send empty buffers command */
	    DESTPUSH_EmptyBuffers(p_this->p_attached_dest,
				  NETSRC_UPCAST_SRC_PUSH(p_this));
	    break;

	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY:
	    /* remove all data */
	    RemoveAllData(p_this);
	    break;

	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH:
	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP:
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP:
	case E_NSRC_PUMP_ST_STOPPED:
	case E_NSRC_PUMP_ST_PUSH_ERROR:
	    /* ignore */
	    break;

	case E_NSRC_PUMP_ST_UNDEFINED:
	case E_NSRC_PUMP_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetPumpFsmStateToString(p_this->pump_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
	    break;
    }
}


/**
  @brief Handler for buffers empty event

  @param p_this Pointer to our object
  @param p_empty_buffers_done pointer to empty buffers done info
  @return None
*/
PRVFUNC void HandleNetPumpFsmEmptyBuffersDoneEvent(
    _in_ NETSRC_FILTER 				*p_this,
    _in_ NET_PUMP_EVENT_EMPTY_BUFFERS_DONE_INFO *p_empty_buffers_done)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetPumpFsmEmptyBuffersDoneEvent");

    XDEBUG_TRACE1_2("p_this = %p, ms_status = %s",
		    p_this, MS_StatusToString(p_empty_buffers_done->ms_status));

    switch(p_this->pump_state)
    {
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY:
	    /* check if buffers were emptied successfully */
	    if (p_empty_buffers_done->ms_status != MS_STATUS_OK)
	    {
		XDEBUG_ERR1_1("p_this = %p, empty buffers failed!", p_this);
		/* change to pump error state */
		NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_PUSH_ERROR);
		/* notify client of error */
		ITEM_FatalError(p_this->p_item,
				p_empty_buffers_done->ms_status);
	    }
	    else /* buffers were emptied */
	    {
		/* change state and wait for more data */
		NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_WAIT_DATA);
		/* send event to threshold fsm to fill buffers */
		FillBuffer(p_this);
	    }
	    break;

	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP:
	    /* change state and wait for more data */
	    NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_STOPPED);
	    /* notify that pump has stopped */
	    StartPumpingJobUndone(p_this);
	    break;

	case E_NSRC_PUMP_ST_READ_IN_PROGRESS:
	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH:
	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP:
	case E_NSRC_PUMP_ST_WAIT_DATA:
	case E_NSRC_PUMP_ST_STOPPED:
	case E_NSRC_PUMP_ST_PUSH_ERROR:
	case E_NSRC_PUMP_ST_UNDEFINED:
	case E_NSRC_PUMP_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetPumpFsmStateToString(p_this->pump_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
	    break;
    }
}



/**
  @brief Handler for start pumping event

  @param p_this Pointer to our object
  @return None
*/
PRVFUNC void HandleNetPumpFsmStartPumpingEvent(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetPumpFsmStartPumpingEvent");

    switch(p_this->pump_state)
    {
	case E_NSRC_PUMP_ST_STOPPED:
	    /* change state */
	    NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_WAIT_DATA);
	    /* send event to thresh fsm */
	    FillBuffer(p_this);

	    /* notify that pumping has started */
	    StartPumpingJobDone(p_this);
	    break;

	case E_NSRC_PUMP_ST_WAIT_DATA:
	case E_NSRC_PUMP_ST_PUSH_ERROR:
	case E_NSRC_PUMP_ST_READ_IN_PROGRESS:
	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH:
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY:
	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP:
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP:
	case E_NSRC_PUMP_ST_UNDEFINED:
	case E_NSRC_PUMP_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetPumpFsmStateToString(p_this->pump_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
	    break;
    }
}


/**
  @brief Handler for stop server and pushing event

  @param p_this Pointer to our object
  @return None
*/
PRVFUNC void HandleNetPumpFsmStopPumpingEvent(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetPumpFsmStopPumpingEvent");

    switch(p_this->pump_state)
    {
	case E_NSRC_PUMP_ST_WAIT_DATA:
	case E_NSRC_PUMP_ST_PUSH_ERROR:
	    /* change state */
	    NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_STOPPED);
	    /* notify that pumping has stopped */
	    StartPumpingJobUndone(p_this);
	    break;

	case E_NSRC_PUMP_ST_READ_IN_PROGRESS:
	    /* change state */
	    NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP);
	    /* cancel the read */
	    DESTPUSH_CancelReadNeeded(p_this->p_attached_dest,
				      NETSRC_UPCAST_SRC_PUSH(p_this));
	    break;

	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH:
	    /* change state */
	    NetPumpFsmSetState(p_this, E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP);
	    break;

	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY:
	    /* change state and wait for buffers_empty event */
	    NetPumpFsmSetState(p_this,
			       E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP);
	    break;


	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP:
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP:
	case E_NSRC_PUMP_ST_STOPPED:
	case E_NSRC_PUMP_ST_UNDEFINED:
	case E_NSRC_PUMP_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetPumpFsmStateToString(p_this->pump_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
	    break;
    }
}


/**
  @brief Tells the net thresh fsm that we want to refill buffers before
  continuing pumping as usual.

  @param p_this Pointer to our object
  @return MS_STATUS_OK, MS_STATUS_ERROR
*/
PRVFUNC void FillBuffer(_in_ NETSRC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("FillBuffer");

    XDEBUG_TRACE1_1("p_this = %p", p_this);
    NetThreshFsm(p_this, E_NET_THRESH_EVENT_FILL_BUFFER);
}



/**
  @brief The finite state machine

  @param p_this Pointer to our object
  @param event_tag  Type of event passed to the Fsm.
  @return MS_STATUS_OK, MS_STATUS_ERROR;
  */
PRVFUNC void NetThreshFsm(_in_ NETSRC_FILTER   		*p_this,
			  _in_ NET_THRESH_EVENT_TAG    	 event_tag)
{
    XDEBUG_DEFINE_FUNC_INFO("NetThreshFsm");

    /* sanity check */
    if ((event_tag > E_NET_THRESH_EVENT_UNDEFINED) &&
	(event_tag < E_NET_THRESH_EVENT_LAST) &&
	(p_this->thresh_state > E_NSRC_THRESH_ST_UNDEFINED) &&
	(p_this->thresh_state < E_NSRC_THRESH_ST_LAST))
    {
	XDEBUG_TRACE2_3("p_this %p Received event %s, in state %s", p_this,
			NetThreshFsmEventToString(event_tag),
			NetThreshFsmStateToString(p_this->thresh_state));

	switch (event_tag)
	{
	    case E_NET_THRESH_EVENT_DATA_ADDED:
		HandleNetThreshFsmDataAddedEvent(p_this);
		break;
	    case E_NET_THRESH_EVENT_OVERFLOW:
		HandleNetThreshFsmOverflowEvent(p_this);
		break;
	    case E_NET_THRESH_EVENT_FILL_BUFFER:
		HandleNetThreshFsmFillBufferEvent(p_this);
		break;
	    case E_NET_THRESH_EVENT_SET_THRESH:
		HandleNetThreshFsmSetThresholdEvent(p_this);
		break;
	    case E_NET_THRESH_EVENT_DATA_WAS_READ:
		HandleNetThreshFsmDataWasReadEvent(p_this);
		break;

	    case E_NET_THRESH_EVENT_UNDEFINED:
	    case E_NET_THRESH_EVENT_LAST:
		MS_ASSERT_ZERO("invalid event");
		break;
	}
    }
    else
    {
	MS_ASSERT_ZERO("event of state are out of range!");
	XDEBUG_ERR1_2("event = %d, state = %d", event_tag,
		      p_this->thresh_state);
    }
}



/**
  @brief threshold fsm handler for data added event

  @param p_this Pointer to our object
  @return None
  */
PRVFUNC void HandleNetThreshFsmDataAddedEvent(_in_ NETSRC_FILTER   *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetThreshFsmDataAddedEvent");
    NET_PUMP_EVENT event;

    XDEBUG_TRACE2_1("p_this = %p", p_this);

    event.tag = E_NET_PUMP_EVENT_DATA_ADDED;

    switch(p_this->thresh_state)
    {
	case E_NSRC_THRESH_ST_OVERRUN_BUFFERS:
	    if (IsEnoughDataToPush(p_this, NetSrcOptimalBufferingLevel))
	    {
		/* release some of the oldest data, making room for new data */
		RemoveOldDataForOverrun(p_this);
	    }
	    break;

	case E_NSRC_THRESH_ST_NORMAL:
	    if (IsEnoughDataToPush(p_this, p_this->normal_threshold))
	    {
		/* send event to pump fsm */
		NetPumpFsm(p_this, &event);
	    }
	    break;

	case E_NSRC_THRESH_ST_FILLING_BUFFER:
	    if (IsEnoughDataToPush(p_this, NetSrcOptimalBufferingLevel))
	    {
		XDEBUG_TRACE1_1("p_this = %p, finished filling up buffer"
				" back to normal threshold...", p_this);
		/* change state to normal buffering */
		NetThreshFsmSetState(p_this, E_NSRC_THRESH_ST_NORMAL);
		/* send event to pump fsm */
		NetPumpFsm(p_this, &event);
		/* request server to set normal threshold */
		NET_RX_SRV_SetThreshold(p_this->p_net_rx_server,
					p_this->normal_threshold);
	    }
	    break;

	case E_NSRC_THRESH_ST_UNDEFINED:
	case E_NSRC_THRESH_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetThreshFsmStateToString(p_this->thresh_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
    }
}


/**
  @brief threshold fsm handler for overflow

  @param p_this Pointer to our object
  @return None
  */
PRVFUNC void HandleNetThreshFsmOverflowEvent(_in_ NETSRC_FILTER   *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetThreshFsmOverflowEvent");
    NET_PUMP_EVENT pump_event;

   XDEBUG_TRACE2_1("p_this = %p", p_this);

    switch(p_this->thresh_state)
    {
	case E_NSRC_THRESH_ST_OVERRUN_BUFFERS:
	    /* release all data */
	    RemoveAllData(p_this);
	    break;

	case E_NSRC_THRESH_ST_NORMAL:
	case E_NSRC_THRESH_ST_FILLING_BUFFER:
	    /* pass on to pump fsm */
	    pump_event.tag = E_NET_PUMP_EVENT_OVERFLOW;
	    NetPumpFsm(p_this, &pump_event);
	    break;

	case E_NSRC_THRESH_ST_UNDEFINED:
	case E_NSRC_THRESH_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetThreshFsmStateToString(p_this->thresh_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
    }
}


/**
  @brief threshold fsm handler for fill buffers event

  @param p_this Pointer to our object
  @return None
  */
PRVFUNC void HandleNetThreshFsmFillBufferEvent(_in_ NETSRC_FILTER   *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetThreshFsmFillBufferEvent");
    NET_PUMP_EVENT pump_event;

    XDEBUG_TRACE1_1("p_this = %p", p_this);

    switch(p_this->thresh_state)
    {
	case E_NSRC_THRESH_ST_OVERRUN_BUFFERS:
	    XDEBUG_TRACE1_2("stop overruning and start pumping... "
			    "p_this = %p, buffer_size = %d",
			    p_this, BUFFER_MGR_GetSize(&p_this->buffer));

	    if (IsEnoughDataToPush(p_this, NetSrcOptimalBufferingLevel))
	    {
		/* change state to normal buffering */
		NetThreshFsmSetState(p_this, E_NSRC_THRESH_ST_NORMAL);
		/* send data added event to pump fsm */
		pump_event.tag = E_NET_PUMP_EVENT_DATA_ADDED;
		NetPumpFsm(p_this, &pump_event);
		/* request server to set normal threshold */
		NET_RX_SRV_SetThreshold(p_this->p_net_rx_server,
					p_this->normal_threshold);
	    }
	    else /* still not enough data */
	    {
		/* change state to filling-buffer */
		NetThreshFsmSetState(p_this, E_NSRC_THRESH_ST_FILLING_BUFFER);
		/* request server to set optimal threshold */
		NET_RX_SRV_SetThreshold(p_this->p_net_rx_server,
					NetSrcOptimalBufferingLevel);
	    }
	    break;

	case E_NSRC_THRESH_ST_NORMAL:
	    /* change state to filling-buffer */
	    NetThreshFsmSetState(p_this, E_NSRC_THRESH_ST_FILLING_BUFFER);
	    /* request server to set optimal threshold */
	    NET_RX_SRV_SetThreshold(p_this->p_net_rx_server,
				    NetSrcOptimalBufferingLevel);
	    break;

	case E_NSRC_THRESH_ST_FILLING_BUFFER:
	    /* ignore */
	    break;

	case E_NSRC_THRESH_ST_UNDEFINED:
	case E_NSRC_THRESH_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetThreshFsmStateToString(p_this->thresh_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
    }
}


/**
  @brief threshold fsm handler for set threshold event

  @param p_this Pointer to our object
  @return None
  */
PRVFUNC void HandleNetThreshFsmSetThresholdEvent(_in_ NETSRC_FILTER   *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetThreshFsmSetThresholdEvent");
    XDEBUG_TRACE2_1("p_this = %p", p_this);

    switch(p_this->thresh_state)
    {
	case E_NSRC_THRESH_ST_OVERRUN_BUFFERS:
	case E_NSRC_THRESH_ST_FILLING_BUFFER:
	    /* ignore (threshold is remembered outside of the fsm) */
	    break;

	case E_NSRC_THRESH_ST_NORMAL:
	    /* request server to set normal threshold */
	    NET_RX_SRV_SetThreshold(p_this->p_net_rx_server,
				    p_this->normal_threshold);
	    break;

	case E_NSRC_THRESH_ST_UNDEFINED:
	case E_NSRC_THRESH_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetThreshFsmStateToString(p_this->thresh_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
    }
}


/**
  @brief threshold fsm handler for data was read event

  @param p_this Pointer to our object
  @return None
  */
PRVFUNC void HandleNetThreshFsmDataWasReadEvent(_in_ NETSRC_FILTER   *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetThreshFsmDataWasReadEvent");
    NET_PUMP_EVENT event;

    XDEBUG_TRACE2_1("p_this = %p", p_this);

    event.tag = E_NET_PUMP_EVENT_DATA_ADDED;

    switch(p_this->thresh_state)
    {
	case E_NSRC_THRESH_ST_NORMAL:
	    if (IsEnoughDataToPush(p_this, p_this->normal_threshold))
	    {
		/* send event to pump fsm */
		NetPumpFsm(p_this, &event);
	    }
	    break;

	case E_NSRC_THRESH_ST_OVERRUN_BUFFERS:
	case E_NSRC_THRESH_ST_FILLING_BUFFER:
	case E_NSRC_THRESH_ST_UNDEFINED:
	case E_NSRC_THRESH_ST_LAST:
	    /* assert that event arrived in expected state */
	    XDEBUG_ERR1_1("this event unexpected at state %s",
			  NetThreshFsmStateToString(p_this->thresh_state));
	    MS_ASSERT_ZERO("unexpected event at this state");
    }
}


/**
  @brief Checks if current buffer level is above the given threshold
  or if number of continous chunks is larger then NumChunksToBufferBeforeDemux.

  @param p_this   This input object
  @param threshold Threshold level in bytes.
  @return XTRUE if level of data is above threshold, or if number of continuous
  chunks is larger than NumChunksToBufferBeforeDemux, XFALSE otherwise
*/
PRVFUNC XBOOL IsEnoughDataToPush(_in_ NETSRC_FILTER *p_this,
				 _in_ XULONG         threshold)
{
    XDEBUG_DEFINE_FUNC_INFO("IsEnoughDataToPush");

    if (((BUFFER_MGR_GetSize(&p_this->buffer) -
	  p_this->num_pushed_bytes) >= threshold) ||
	(HFIFO_GetNumHeaders(&p_this->hfifo) > NumChunksToBufferBeforeDemux))
    {
	XDEBUG_TRACE2_1("p_this = %p, returning XTRUE", p_this);
	return XTRUE;
    }
    XDEBUG_TRACE2_1("p_this = %p, returning XFALSE", p_this);
    return XFALSE;
}


/**
  @brief Change the thresh fsm state.

  @param p_this   This input object
  @param new_state state to change to
  @return
  */
PRVFUNC void NetThreshFsmSetState(_in_ NETSRC_FILTER 	*p_this,
				  _in_ NETSRC_THRESH_STATE 	 new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("NetThreshFsmSetState");
    XDEBUG_TRACE2_3(
	"p_this = %p, state change: %s --> %s",
	p_this,
	NetThreshFsmStateToString(p_this->thresh_state),
	NetThreshFsmStateToString(new_state));

    p_this->thresh_state = new_state;
}



/**
  @brief Change the pump fsm state.

  @param p_this   This input object
  @param new_state state to change to
  @return
  */
PRVFUNC void NetPumpFsmSetState(_in_ NETSRC_FILTER 	*p_this,
				_in_ NETSRC_PUMP_STATE 	 new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("NetPumpFsmSetState");
    XDEBUG_TRACE2_3(
	"p_this = %p, state change: %s --> %s",
	p_this,
	NetPumpFsmStateToString(p_this->pump_state),
	NetPumpFsmStateToString(new_state));

    p_this->pump_state = new_state;
}


/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/**
  @brief NetPumpFsmStateToString

  @param pump_state state to string
  @return string representation of the pump_state
*/
PRVFUNC const char *NetPumpFsmStateToString(_in_ NETSRC_PUMP_STATE pump_state)
{
    XDEBUG_DEFINE_FUNC_INFO("NetPumpFsmStateToString");
    switch(pump_state)
    {
	case E_NSRC_PUMP_ST_UNDEFINED:
	    return "E_NSRC_PUMP_ST_UNDEFINED";
	case E_NSRC_PUMP_ST_WAIT_DATA:
	    return "E_NSRC_PUMP_ST_WAIT_DATA:       ";
	case E_NSRC_PUMP_ST_READ_IN_PROGRESS:
	    return "E_NSRC_PUMP_ST_READ_IN_PROGRESS";
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY:
	    return "E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY";
	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH:
	    return "E_NSRC_PUMP_ST_READ_CANCELLING_B4_FLUSH";
	case E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP:
	    return "E_NSRC_PUMP_ST_READ_CANCELLING_B4_STOP:";
	case E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP:
	    return "E_NSRC_PUMP_ST_WAIT_BUFFERS_EMPTY_B4_STOP";
	case E_NSRC_PUMP_ST_STOPPED:
	    return "E_NSRC_PUMP_ST_STOPPED";
	case E_NSRC_PUMP_ST_PUSH_ERROR:
	    return "E_NSRC_PUMP_ST_PUSH_ERROR";
	case E_NSRC_PUMP_ST_LAST:
	    return "E_NSRC_PUMP_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid NETSRC_PUMP_STATE to print");
    return "Illegal NETSRC_PUMP_STATE";
}


/**
  @brief NetThreshFsmStateToString

  @param threshold_state state to string
  @return string representation of the state
*/
PRVFUNC const char *NetThreshFsmStateToString(_in_ NETSRC_THRESH_STATE threshold_state)
{
    XDEBUG_DEFINE_FUNC_INFO("NetThreshFsmStateToString");
    switch(threshold_state)
    {
	case E_NSRC_THRESH_ST_UNDEFINED:
	    return "E_NSRC_THRESH_ST_UNDEFINED";
	case E_NSRC_THRESH_ST_OVERRUN_BUFFERS:
	    return "E_NSRC_THRESH_ST_OVERRUN_BUFFERS";
	case E_NSRC_THRESH_ST_NORMAL:
	    return "E_NSRC_THRESH_ST_NORMAL";
	case E_NSRC_THRESH_ST_FILLING_BUFFER:
	    return "E_NSRC_THRESH_ST_FILLING_BUFFER";
	case E_NSRC_THRESH_ST_LAST:
	    return "E_NSRC_THRESH_ST_LAST";
    }
    MS_ASSERT_ZERO("Invalid NETSRC_THRESH_STATE to print");
    return "Illegal NETSRC_THRESH_STATE";
 }

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)

PRVFUNC const char *NetPumpFsmEventToString(_in_ NET_PUMP_EVENT_TAG pump_event_tag)
/**
  @brief NetPumpFsmEventToString

  @param pump_event_tag event to string
  @return string representation of the pump_event_tag
*/
{
    XDEBUG_DEFINE_FUNC_INFO("NetPumpFsmEventToString");
    switch(pump_event_tag)
    {
	case E_NET_PUMP_EVENT_UNDEFINED:
	    return "E_NET_PUMP_EVENT_UNDEFINED";
	case E_NET_PUMP_EVENT_DATA_ADDED:
	    return "E_NET_PUMP_EVENT_DATA_ADDED";
	case E_NET_PUMP_EVENT_DATA_WAS_READ:
	    return "E_NET_PUMP_EVENT_DATA_WAS_READ";
	case E_NET_PUMP_EVENT_EMPTY_BUFFERS:
	    return "E_NET_PUMP_EVENT_EMPTY_BUFFERS";
	case E_NET_PUMP_EVENT_EMPTY_BUFFERS_DONE:
	    return "E_NET_PUMP_EVENT_EMPTY_BUFFERS_DONE";
	case E_NET_PUMP_EVENT_OVERFLOW:
	    return "E_NET_PUMP_EVENT_OVERFLOW";
	case E_NET_PUMP_EVENT_START_PUMPING:
	    return "E_NET_PUMP_EVENT_START_PUMPING";
	case E_NET_PUMP_EVENT_STOP_PUMPING:
	    return "E_NET_PUMP_EVENT_STOP_PUMPING";
	case E_NET_PUMP_EVENT_LAST:
	    return "E_NET_PUMP_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid NET_PUMP_EVENT_TAG to print");
    return "Illegal NET_PUMP_EVENT_TAG";
}



/**
  @brief NetThreshFsmEventToString

  @param threshold_event_tag event to string
  @return string representation of the event
*/
PRVFUNC const char *NetThreshFsmEventToString(_in_ NET_THRESH_EVENT_TAG threshold_event_tag)
{
    XDEBUG_DEFINE_FUNC_INFO("NetThreshFsmEventToString");
    switch(threshold_event_tag)
    {
    case E_NET_THRESH_EVENT_UNDEFINED:
	return "E_NET_THRESH_EVENT_UNDEFINED";
    case E_NET_THRESH_EVENT_DATA_ADDED:
	return "E_NET_THRESH_EVENT_DATA_ADDED";
    case E_NET_THRESH_EVENT_OVERFLOW:
	return "E_NET_THRESH_EVENT_OVERFLOW";
    case E_NET_THRESH_EVENT_FILL_BUFFER:
	return "E_NET_THRESH_EVENT_FILL_BUFFER";
    case E_NET_THRESH_EVENT_SET_THRESH:
	return "E_NET_THRESH_EVENT_SET_THRESH";
    case E_NET_THRESH_EVENT_DATA_WAS_READ:
	return "E_NET_THRESH_EVENT_DATA_WAS_READ";
    case E_NET_THRESH_EVENT_LAST:
	return "E_NET_THRESH_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid NET_THRESH_EVENT_TAG to print");
    return "Illegal NET_THRESH_EVENT_TAG";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1) */

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup netsrc
 */

