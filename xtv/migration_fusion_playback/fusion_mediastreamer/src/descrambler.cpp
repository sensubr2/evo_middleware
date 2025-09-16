/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This filter implements SrcPush interface.
  The remux/transcoder shall query it's destination for it's quantum size. This size
  shall be taken into account when sizing the output buffer. The buffer size
  should be a whole multiple of lcm(destpush->quantum, packet_size), because
  the data is inserted in the buffer in whole transport packets and the dest
  will read the buffer in whole quantums.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7  */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stddef.h>    /* for using the 'offsetof' function */
#include <string.h>    /* for using the 'memset' function */

/* project include files */
extern "C" {
#include "ms_xdebug.h"
#include "ms_types.h"
#include "destination.hpp"
#include "cdi_server.h"
#include "config_mgr.h"
#include "ioctl_debug.h"
#include "graphs.h"
#include "device_resolver.h"
#include "ms_port.h"
}

#include "item_mgr.hpp"
#include "event_mgr.hpp"
#include "item.hpp"
#include "filter.hpp"
#include "descrambler.hpp"
/* CDI includes */
extern "C" {
#include "demuxoutput.h"
}
#include "ms_common.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DESCRAMBLER_FILE_ID, "DESCRAMBLER");

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* CDI demux works in 188 bytes packets */
#define DEMUX_PACKET_SIZE 188

/* max chunks to be used when resolving alignment */
#define MAX_CHUNKS 5

/* INVALID_CHUNK_INDEX */
#define INVALID_CHUNK_INDEX (-1)
#define INVALID_CHUNK_ID    (0)

#ifdef CDI_ISSUE_10_SUPPORT
XBOOL  DESCRAMBLER_FILTER::MSFeatureCdiIssue8Support     = XTRUE;
#else /* !CDI_ISSUE_10_SUPPORT */
XBOOL  DESCRAMBLER_FILTER::MSFeatureCdiIssue8Support     = XFALSE;
#endif /* CDI_ISSUE_10_SUPPORT */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XLONG   DESCRAMBLER_FILTER::DemuxInputBufferMaxQueueSize;
XLONG   DESCRAMBLER_FILTER::LocalDemuxInputBufferSize188;
XLONG   DESCRAMBLER_FILTER::DescramblerAlignmentBufferSize;


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS DESCRAMBLER_FILTER::Init(void)
{
 XDEBUG_DEFINE_FUNC_INFO_STATIC("DESCRAMBLER_Init");

    MS_STATUS ms_status;

    ms_status = InitGeneric();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* remux ouput related jobs */

    /* Parent (OutputBuffer) calls CalculateBufferSize */
    /* Sets up buffer size for mmap demux output, and threshold */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_BUFFER_SIZE,
				   E_MS_FILTER_TYPE_DESCRAMBLER,
				   HandleJob);

    /* Resolve the REMUX, DEMUX_OUTPUT device names
       Callback Sets: m_mux_dev_name,
             m_output_buff_dev_name */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_OUTPUT_DEVICES,
				   E_MS_FILTER_TYPE_DESCRAMBLER,
				   HandleJob);

    /* Prepares output opens demux_output & remux, sets demux_output buffer size, mmaps buffer 
       Callback sets: m_output_buff_fd
                      m_mmaped_output_buffer.p_buffer 
                      m_mux_fd 
                      m_outputbuffer_dev_instance */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_OUTPUT_DEVICES,
				   E_MS_FILTER_TYPE_DESCRAMBLER,
				   HandleJob);

    /* Subscribes to HIGH_THRESHOLD_CROSSED | DATA_DISCARDED events */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS,
				   E_MS_FILTER_TYPE_DESCRAMBLER,
				   HandleJob);

    /* Register for event notifications from EventMgr for demux_output
       Sets:  m_output_buff_event_reg_handle
              m_outputbuffer_dev_instance to true */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS,
				   E_MS_FILTER_TYPE_DESCRAMBLER,
				   HandleJob);

    /* Start remux, 
       Resets to zero:
	    m_last_whole_packet_read
	    m_bytes_wait_release
	    m_last_offset_into_packet_read
	    m_bytes_waiting_dwr */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_OUTPUT,
				   E_MS_FILTER_TYPE_DESCRAMBLER,
				   HandleJob);

    /* Sets m_chunk_input_buffer_size to value of LocalDemuxInputBufferSize188 */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK,
				  E_MS_FILTER_TYPE_DESCRAMBLER,
				  HandleJob);

    /* Resolves chunk input name 
       Callback Sets: m_demux_chunk_input_dev_name */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_CHUNK_INPUT,
				  E_MS_FILTER_TYPE_DESCRAMBLER,
				  HandleJob);

    /* Opens chunk input, allocates buffer including p_reserved_chunk_size
       Callback Sets:  m_chunk_input_fd 
                       m_chunk_input_required_alignment
                       m_reserved_chunk_size
                       m_max_chunks 
                       m_is_get_device_instance_supported */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT,
				  E_MS_FILTER_TYPE_DESCRAMBLER,
				  HandleJob);

    /* MMap chunk input buffer
       Callback sets: m_p_buffer
                      E_ITEM_VAR_TYPE_BUFFER(buffer.address, buffer.size)
                      m_device_instance */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION,
				  E_MS_FILTER_TYPE_DESCRAMBLER,
				  HandleJob);

    /* Register for event notifications from EventMgr for chunk input
       Sets: m_demux_chunk_event_reg_handle
             m_register_demux_input_events to true */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS,
				  E_MS_FILTER_TYPE_DESCRAMBLER,
				  HandleJob);


XDEBUG_EXIT_POINT:
	 return ms_status;
}


/*===========================================================================*/
void DESCRAMBLER_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");
    XDEBUG_TRACE1_0("");
}

/*===========================================================================*/
MS_STATUS DESCRAMBLER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS DESCRAMBLER_FILTER::LoadConfiguration(void)
/*!<
  \Description: Loads global params from the configuration manager and perform
  sanity checks
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* Load LocalDemuxInputBufferSize188 */
    ms_status = CONFIG_MGR_GetValueSignedInt32("LocalDemuxInputBufferSize188",
					    &LocalDemuxInputBufferSize188);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("LocalDemuxInputBufferSize188=%d", LocalDemuxInputBufferSize188);

    /* Load DemuxInputBufferMaxQueueSize */
    ms_status = CONFIG_MGR_GetValueSignedInt32("DemuxInputBufferMaxQueueSize",
					    &DemuxInputBufferMaxQueueSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("DemuxInputBufferMaxQueueSize=%d",
		    DemuxInputBufferMaxQueueSize);

    /* Load DescramblerAlignmentBufferSize */
    ms_status = CONFIG_MGR_GetValueSignedInt32("DescramblerAlignmentBufferSize",
					    &DescramblerAlignmentBufferSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("DescramblerAlignmentBufferSize=%d",
		    DescramblerAlignmentBufferSize);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
DESCRAMBLER_FILTER::DESCRAMBLER_FILTER(_in_ ITEM            *p_item) :
    OUTPUTBUFF_FILTER(p_item), MS_DEST_PUSH()
{
    /* init filter members */
    m_type = E_MS_FILTER_TYPE_DESCRAMBLER;

    /* Initialised by job MS_JOB_ID_RESOLVE_CHUNK_INPUT */
    memset(m_demux_chunk_input_dev_name, '\0', NDS_MAX_DEV_LENGTH);

    /* Initialised by job MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS */
    m_demux_chunk_event_reg_handle = 0;
    m_register_demux_input_events = XTRUE;

    /* Initialised by job MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION */
    m_p_buffer = NULL;
        
    /* Initialised by job MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT */
    m_chunk_input_fd = -1;
    m_chunk_input_required_alignment = 0;
    m_max_chunks = 0;
    m_reserved_chunk_size = 0;
    m_is_get_device_instance_supported = XFALSE;

    /* Initialised by job MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK */
    m_chunk_input_buffer_size = 0;
    m_reserved_dest_chunk_size = 0;

    m_state = E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY;

    m_num_chunks_in_q = 0;
    m_chunks_counter = 1; /* start giving chunk ids from 1 */
    m_reserved_chunks_bitmask = 0 ;
    m_delayed_data_was_read_bytes = 0 ;
    m_last_completed_chunk_id = 0;

    ClearReleaseHistory();
}

/*===========================================================================*/
DESCRAMBLER_FILTER::~DESCRAMBLER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("DESCRAMBLER_FILTER_Destruct");
}

void DESCRAMBLER_FILTER::AttachFilter(_in_ ITEM                  *p_item,
									 _in_ ATTACH_FILTER_TYPE    type,
									 _in_ void                  *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER           *p_other_filter;
    MS_DEST_PUSH        *p_other_dest_push;
    MS_SRC_PUSH         *p_other_src_push;
    
    switch(type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
                                         E_ATTACH_SOURCE_PUSH,
                                         (MS_SRC_PUSH*)this);
            break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item, this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
                                         E_ATTACH_DEST_PUSH,
                                         (MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MS_SRC_PUSH*)p_other;
	    p_other_src_push->AttachDest(p_item, this);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
	    break;
    }
    return;
}


/*<<<<<<<<<<<<<<<<<<<< dest push interface implementation >>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::AttachSource(ITEM            *p_item,
    MS_SRC_PUSH     *p_src)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");

    /* make sure that either no filter is currently attached, or the filter that 
       is currently attached is the same as previous attached. */
    MS_ASSERT((m_p_attached_src == 0) || (m_p_attached_src == p_src));

    m_p_attached_src = p_src;

    return;
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::DetachSource(ITEM            *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushDetachSource");

    /* Dynamic: should not detach source while one item is being destructed.
       must be done only when the last item is destructed. */
    if (m_num_items == 0)
    {
	m_p_attached_src = (MS_SRC_PUSH*)NULL;
    }
    else
    {
	XDEBUG_TRACE1_2("detach source 0x%x, num_items=%d, do nothing... ",
			m_p_attached_src, 
			m_num_items);
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *DESCRAMBLER_FILTER::DestPushCast2Filter()
{
    return this;
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::Command(MS_SRC_PUSH        *p_caller,
				    const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case E_DEST_CMD_SET_SPEED_TAG: 

	    /* pass the speed command onwards */
            m_p_attached_dest->Command(this, p_command);
            break;

	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
            /* Don't pass the command on,
             * end of file is marked in the header passed to the dest
             */
            break;

        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
            /* IGNORE - Should this arrive here?*/
            break;
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_STREAMING_MODE:
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_STEP_IFRAME:
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
            MS_ASSERT_ZERO("invalid Command in DESCRAMBLER_FILTER");
            break;
    }
    return;
}



/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::QueryProp(MS_SRC_PUSH     *p_caller,
				      DEST_QUERY      *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
	    /* return the required alignment we got in the PrepareChunkInputCallback */
	    MS_ASSERT(m_chunk_input_required_alignment > 0);
            p_query->data.read_requirements_data.alignment_bytes =
		m_chunk_input_required_alignment;
            p_query->data.read_requirements_data.quantum_size_bytes = MSUTILS::Lcm(DEMUX_PACKET_SIZE, m_chunk_input_required_alignment);
	    /* verifying that the chunk input size is in quantum of the 'quantum_size_bytes' we're requesting the src to push data at, otherwise we'll not met the alignment reqiuerments also
	     normally this reqiuerment should meet (based on the assumption that teh alignment is 16/32/64, sector size is 512/4096 and packet size is 188)*/
	    MS_ASSERT((m_chunk_input_buffer_size % p_query->data.read_requirements_data.quantum_size_bytes) == 0);
	    break;

	case E_DEST_QUERY_TAG_LAST_FILTER_POS:
        case E_DEST_QUERY_TAG_MAX_SPEED:
	case E_DEST_QUERY_TAG_FILE_SIZE:
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid Query in DESCRAMBLER_FILTER");
            break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadNeeded(MS_SRC_PUSH                      *p_caller,
				       const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    DISPLAY_READ_EVENT   read_event;

    XDEBUG_DEFINE_FUNC_INFO("ReadNeeded");

    XDEBUG_TRACE1_2("-RN- Header[%s] consume_all(%d)", 
                    MSUTILS::HeaderPointersToString(&p_info->header),
                    p_info->should_consume_all_data);

    read_event.type = E_DESCRAMBLER_READ_EV_READ;
    read_event.status = MS_STATUS_OK;
    read_event.u.p_read_needed_info = p_info;
    ReadFsm(read_event);
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    DISPLAY_READ_EVENT            read_event;

    /* send event to read fsm */
    read_event.type = E_DESCRAMBLER_READ_EV_CANCEL_READ;
    read_event.status = MS_STATUS_OK;
    ReadFsm(read_event);

    if (m_bytes_waiting_dwr > 0)
    {
        m_p_attached_dest->CancelReadNeeded(this);
    }
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
{
    DISPLAY_READ_EVENT  read_event;

    read_event.type = E_DESCRAMBLER_READ_EV_EMPTY_BUFFERS_COMMAND;
    read_event.status = MS_STATUS_OK;
    ReadFsm(read_event);
}

void DESCRAMBLER_FILTER::GracefulHalt(_in_ void                   *p_user_data,
				     _in_ GRACEFUL_HALT_CALLBACK  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("GracefulHalt");

    MS_ASSERT_ZERO("Method not supported");
}

/*<<<<<<<<<<<<<<<<<<<<<<<<< [Descrambler] FSM implementation >>>>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadFsm(_in_  DISPLAY_READ_EVENT    event)
/*!<
  \Description: FSM of the display filter
  \Parameters:
  \- event : the event that occured.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm");

    XDEBUG_TRACE2_3("IN this= %#x received event %s at state %s",
		    this,
		    DisplayReadEventTypeToString(event.type),
		    DisplayStateToString(m_state));

    MS_ASSERT((event.type > E_DESCRAMBLER_READ_EV_INVALID) &&
	      (event.type < E_DESCRAMBLER_READ_EV_LAST));

    /* dispatch the event to the event handler */
    switch (event.type)
    {
	case E_DESCRAMBLER_READ_EV_INVALID:
	case E_DESCRAMBLER_READ_EV_LAST:
            MS_ASSERT_ZERO("Illegal event");
	    break;

	case E_DESCRAMBLER_READ_EV_READ:
	    ReadFsm_HandleReadNeededEvent(
		event.u.p_read_needed_info);
	    break;

	case E_DESCRAMBLER_READ_EV_ADD_CHUNK_FAILED:
	    ReadFsm_HandleAddChunkFailedEvent(
		event.status);
	    break;

	case E_DESCRAMBLER_READ_EV_COMPLETED:
	    ReadFsm_HandleChunkCompletedEvent(
		event.u.last_completed_chunk_id);
	    break;

	case E_DESCRAMBLER_READ_EV_RELEASED:
	    ReadFsm_HandleDataReleasedEvent(
		event.u.released_data);
	    break;

	case E_DESCRAMBLER_READ_EV_CANCEL_READ:
	    ReadFsm_HandleCancelReadNeededEvent();
	    break;

	case E_DESCRAMBLER_READ_EV_Q_EMPTY:
	    ReadFsm_HandleQueueEmptyEvent(
		event.status, event.u.last_completed_chunk_id);
	    break;

	case E_DESCRAMBLER_READ_EV_EMPTY_BUFFERS_COMMAND:
	    ReadFsm_HandleEmptyBuffersCommand();
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadFsm_SetState(_in_ DESCRAMBLER_STATE   new_state)
/*!<
  \Description: Changes state in the reading fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetState");

    XDEBUG_TRACE1_2("Changing state in descrambler filter FSM from %s to %s",
		    DisplayStateToString(m_state),
		    DisplayStateToString(new_state));
    m_state = new_state;
}

/*<<<<<<<<<<<<<<<<<<<< private functions implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadFsm_HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: Handles a ReadNeeded event.
  If the chunk input queue is not full, this handler will add this chunk to the
  queue and ask the source for more data by calling datawasread.
  If the queue is full, the handle will wait for chunks to be completed
  and only then will add this read needed chunk to the queue.
  \Parameters:
  \- p_info : pointer to the information describing the ReadNeeded.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleReadNeededEvent");

    MS_STATUS                   status = MS_STATUS_OK;
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    /* sanity check - make sure read needed is valid */
    MS_ASSERT((p_info->header.num_bytes + p_info->header.num_bytes_aux) ==
	      DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));

    if ((p_info->header.packet_bytes_data % DEMUX_PACKET_SIZE) > 0)
    {
	MS_ASSERT_ZERO("Non packet aligned data pushed to descrambler\n");
    }

    MS_ASSERT((m_state > E_DESCRAMBLER_ST_INVALID) &&
	      (m_state < E_DESCRAMBLER_ST_LAST));

    switch (m_state)
    {
 	case E_DESCRAMBLER_ST_INVALID:
	case E_DESCRAMBLER_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY:
	case E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q:
            /* process the read */
	    ProcessReadNeeded(p_info);
	    break;

	case E_DESCRAMBLER_ST_Q_FULL:
	case E_DESCRAMBLER_ST_EMPTYING_Q:
            MS_ASSERT_ZERO("Event occured at unexpected state");
	    /* We shall respond to the readNeeded! */
            XERR_RAISE(status, MS_STATUS_ERROR);
            break;

	case E_DESCRAMBLER_ST_ERROR:
	    /* We shall respond to the readNeeded! */
            XERR_RAISE(status, MS_STATUS_ERROR);
	    break;
    }


XDEBUG_EXIT_POINT:

    if (status != MS_STATUS_OK)
    {
	data_was_read_info.processing_done = XTRUE;
	data_was_read_info.bytes_read = 0;
	MS_ASSERT(m_delayed_data_was_read_bytes == 0);
	m_p_attached_src->DataWasRead(this, status,
				      &data_was_read_info);
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ProcessReadNeeded(_in_ const DEST_PUSH_READ_NEEDED_INFO  *p_info)
/*!<
  \Description: Process the pending read needed and switches state.
  \Parameters:
  \- p_info : The read needed info that arrived from the source
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessReadNeeded");

    XDEBUG_TRACE3_0("IN");

    /* read needed is not expected when Q is full
       (1 free slot is considered "full" as one read may require 2-4 chunks) */
    if ((IsChunkInputQFull() == XTRUE) || (IsHFIFOFull() == XTRUE))
    {
	XDEBUG_WARN1_3("Chunk input Q full! num_chunks_in_q=%d, max_chunks=%d, current_state=%s.",
		       m_num_chunks_in_q,
		       m_max_chunks,
		       DisplayStateToString(m_state));
	MS_ASSERT_ZERO("Got read needed when chunk input full");
    }

    /* add the chunks to the chunk input */
    AddChunksToChunkInput(p_info);

    /* queue is full. stop even when there's one entry left,
       as one header may require two chunks. */
    if ((IsChunkInputQFull() == XTRUE) || (IsHFIFOFull() == XTRUE))
    {
	/* set state and do not request more data */
	ReadFsm_SetState(E_DESCRAMBLER_ST_Q_FULL);
    }
    else /* queue is still not full */
    {
        /* set state and request more chunks  */
	ReadFsm_SetState(E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q);
	/* Request more data from the source */
	RequestMoreDataFromSource();
    }
}

/*---------------------------------------------------------------------------*/
XBOOL DESCRAMBLER_FILTER::IsHFIFOFull()
/*!<
  \Description: Returns XTRUE if there is no free place in HFIFO

  \Parameters:
  \Returns: see above.
  \*---------------------------------------------------------------------------*/
{
    return m_header_fifo.IsFull();
}

/*---------------------------------------------------------------------------*/
XBOOL DESCRAMBLER_FILTER::IsChunkInputQFull()
/*!<
  \Description: Returns XTRUE if there is no free place in demux chunk input
  Q (according to maximum returned in GET_CAPs).
  However, one "read needed" may require up to 4 chunks, sue to alignments
  handling, so we consider it full when there are less than 4 empty places.

  The calculation should consider also the discontinuity chunk.
  In maximum case we will expand 1 chunk of data to 4 :
  1 - alignments of the start
  2 - the data itself
  3 - wraparound
  4 - discontinuity chunk.

  Please note that num_chunks_in_q counts all the unreported chunks, even if
  they are no longer in the demux but only in our history.

  \Parameters:
  \Returns: see above.
  \*---------------------------------------------------------------------------*/
{
    return (XBOOLIFY( m_num_chunks_in_q >= (m_max_chunks - 4)) );
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::AddChunksToChunkInput(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: Add the first chunk and the aux chunk to the chunk input queue
  Also updates the filter's release history with the new releases. History
  must be kept to be able to correctly report about the data that was read
  when chunks are completed and in order to be able to estimate the user
  position according to the amount of data in the rate buffers.
  \Parameters:
  \- p_info : The read needed info that arrived from the source.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AddChunksToChunkInput");

    int                         i;
    uint32_t                    chunk_id;
    XULONG                      last_chunk_id;
    CHUNK_RELEASE_INFO          chunks[MAX_CHUNKS];
    DEST_CONTENT_HEADER         header;

    /* data received is supposed to be whole packets only */
    MS_ASSERT(p_info->header.offset_into_first_packet == 0);

    /* when there is auxiliary, a packet might be cut at the buffer end */
    MS_ASSERT(((p_info->header.num_bytes_aux == 0) &&
	       ((((p_info->header.num_bytes -
		   p_info->header.garbage_bytes_before) -
		  p_info->header.garbage_bytes_after) %
		 DEMUX_PACKET_SIZE) == 0))
	      ||
	      ( p_info->header.num_bytes_aux != 0));

    memcpy(&header, &p_info->header, sizeof(DEST_CONTENT_HEADER));
    header.packet_bytes_data = 0U;
    header.num_bytes = 0U;
    header.num_bytes_aux = 0U;
    header.garbage_bytes_before = 0U;
    header.garbage_bytes_after = 0U;

    /* initialize the chunks */
    memset(chunks, 0, sizeof(chunks));

    /* setup the 4 chunks according to alignment requirements */
    ResolveChunksAlignments(p_info, chunks);

    /* loop over chunks and add them to release history */
    for (i=0; i<MAX_CHUNKS ; i++)
    {
	if (chunks[i].num_bytes != 0)
	{
	    /* verify start address meets chunk input alignment */
	    MS_ASSERT(((uint32_t)chunks[i].start_address %
		       m_chunk_input_required_alignment) == 0);

            last_chunk_id = m_chunks_counter;

	    chunk_id = AddReleaseToHistory(
		chunks[i].num_bytes,
		chunks[i].garbage_bytes,
		chunks[i].padding_bytes);

	    /* Ask the cdi server to add the chunk to the chunk input's queue */
	    CDISERVER_AddChunkToChunkInput(
		m_chunk_input_fd,
		chunks[i].start_address,
		(unsigned int)chunks[i].num_bytes,
		chunk_id,
		MSFeatureCdiIssue8Support,
		AddChunkToChunkInputCallback,
		this);

            /* The padding bytes are garbage and always on the last chunk, 
             * so added to garbage_after
             * In reality a chunk will not have both real data and padding data
             */
            header.packet_bytes_data += chunks[i].num_bytes - 
                                        chunks[i].padding_bytes;
            header.garbage_bytes_after += chunks[i].padding_bytes;

	    XDEBUG_TRACE1_2("Added chunk to chunk input queue of size %d, ID %d",
			    chunks[i].num_bytes, chunk_id);


	}
    }

    header.num_bytes = header.packet_bytes_data + header.garbage_bytes_after;

    m_header_fifo.AddHeader(&header);

#ifdef DESCRAMBLER_TRACK_DATA
    {
        XI64 temp_chunk_bytes_64;

        XI64SetLong(&temp_chunk_bytes_64, 0, header.num_bytes);

        XI64Add(&m_chunk_input_total_bytes_64,
                &m_chunk_input_total_bytes_64,
                &temp_chunk_bytes_64);

        XDEBUG_TRACE1_2("Total bytes added to chunk input(%ld,%lu)",
                            MSUTILS::XI64Hi(&m_chunk_input_total_bytes_64),
                            MSUTILS::XI64Low(&m_chunk_input_total_bytes_64));

        m_demux_chunk_add_time = MS_PORT_GetTimeInMilli();
    }
#endif
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ResolveChunksAlignments(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info,
						    _in_ CHUNK_RELEASE_INFO               *chunks)
/*!<
  \Description: Add the first chunk and the aux chunk to the chunk input queue
  Also updates the filter's release history with the new releases. History
  must bekep to be able to correctly report about the data that was read
  when chunks are completed and in order to be able to estimate the user
  position according to the amount of data in the rate buffers.
  \Parameters:
  \- p_info : The read needed info that arrived from the source
  \- chunks : chunks info array, to fill with calculated chunks
  \- chunks_num : number of chunks in array
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveChunksAlignments");

    /*
      in non-smooth modes, we might be pushing data which is not whole
      packets or whose address is not aligned. Why?
      We requested whole packets from disk, but disk moved back to section
      start and added some bytes, non-whole packets.

      The problem might happen when:
      1) if when skipping the garbage bytes, we arrive at an address which is
      not 16 aligned.
      2) if we have auxilliary, and the wrap-around was in mid-packet.

      Solution: release problematic packets from a separate chunk in reserved memory
    */
    int alignment_mod;
    int part_packet;
    int 	reserved_chunk_id      = 0 ;
    uint32_t 	reserved_chunk_id_mask = 0 ;
    int      packet_size = DEMUX_PACKET_SIZE;
    uint32_t    data_start_address = 0 ;
    char        *p_res_start_address = 0 ;
    int 	memsync_start_address ;
    int         memsync_end_address ;
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)
    int i;
    XI64        chunk_num_packets64 ;
#endif
    /* This is chunk's: lcm of chunk input alignment and packet_size */
    int lcm = MSUTILS::Lcm( packet_size,
			   (unsigned int)m_chunk_input_required_alignment);

    /*in this function we're using only 4 chunks. make sure we have atleast 4*/
    MS_ASSERT(MAX_CHUNKS >= 4) ;
    MS_ASSERT(m_dest_quantum_size > 0);

    data_start_address = (uint32_t)(p_info->header.p_src +
				    p_info->header.garbage_bytes_before);

    p_res_start_address = (char *)(m_p_buffer +
	                           m_chunk_input_buffer_size +
	                           m_reserved_dest_chunk_size);

    /* verify that start address is aligned    */
    alignment_mod = (int) (((uint32_t)p_info->header.p_src +
			    p_info->header.garbage_bytes_before) %
			   m_chunk_input_required_alignment);

    /* verify that we have reserved memory or there is no problem */
    MS_ASSERT((alignment_mod == 0) ||
	      (m_reserved_chunk_size &&
	       (((uint32_t)p_res_start_address %
		 (uint32_t)m_chunk_input_required_alignment) == 0)));

    if (alignment_mod != 0 )
    {
	/* in this case the buffer will look like (the G_before or G_after can be 0:     */
	/* [  G_after |  ....  | G_before  |  Data  | G_after  ] */ 
	if((p_info->header.num_bytes > p_info->header.garbage_bytes_before) && /* G_before is all in the src buffer */
	   !((p_info->header.garbage_bytes_before + p_info->header.packet_bytes_data) > p_info->header.num_bytes) && /* Data is all in the src buffer */
	   (p_info->header.garbage_bytes_after > (p_info->header.num_bytes -  p_info->header.packet_bytes_data - p_info->header.garbage_bytes_before))) /* G_after is spanning on the src and aux buffers */
	{
	    XDEBUG_WARN1_0("the buffer looks like [  G_after |  ....  | G_before  |  Data  | G_after  ] and (alignment_mod != 0 ) . that might be a problem !.");
	}
 

	/*m_chunks_counter will be formally assigned to this
	  chunk only on add to release history. as it points to the
	  next chunk available. we need to assign chunk_ids in this
	  function instead of in add to release history */
	reserved_chunk_id = (uint32_t)(m_chunks_counter % m_max_chunks) ;

	XDEBUG_TRACE1_4("Use reserved %d for chunk ID %d "
			"unaligned data start %d, alignment %d ",
			reserved_chunk_id,
			m_chunks_counter,
			(uint32_t)p_info->header.p_src + (int)p_info->header.garbage_bytes_before,
			m_chunk_input_required_alignment);

	/* check that in the given alignment , non aligned chunk is possible */
	XDEBUG_ASSERT((packet_size % m_chunk_input_required_alignment) != 0 );

	reserved_chunk_id_mask  = (uint32_t)1 << reserved_chunk_id ;

	/* make sure the reserved place is not already occupied */
	XDEBUG_ASSERT((m_reserved_chunks_bitmask & (reserved_chunk_id_mask))==0) ;
	/* mark the reserved as occupied. */
	m_reserved_chunks_bitmask |= reserved_chunk_id_mask ;

	/* start address should be the at the end of the chunk input buffer
	   added to the offset accroding to the chunk ID */

	chunks[0].start_address = p_res_start_address +
                  	          (reserved_chunk_id * m_reserved_chunk_size);

	XDEBUG_TRACE1_2("chunk[0] start address is %d ,p_buffer start is %d" ,
			chunks[0].start_address, m_p_buffer );

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	PrintReservedBitmask(m_reserved_chunks_bitmask ,
			     m_max_chunks);
#endif

	/* start address of reserved chunks should also
           be aligned to chunk_input_required_alignment  */

	XDEBUG_ASSERT(((uint32_t)chunks[0].start_address %
		       m_chunk_input_required_alignment )
		      == 0 );

       	/*
	  num packets to move to a separate chunk is:
	  alignment mod * lcm / alignment
	  e.g. if addr%16==4, move one packet (188B) to a separate chunk
	  we have two restrictions:
	  1. copied size is multiple of packets.
	  2. address to start the next chunk is aligned.
	*/

        /* make sure the num bytes is smaller then the amount to copy */
	XDEBUG_TRACE1_3("header.num_bytes = %d , header.garbage_bytes_before = %d , header.garbage_bytes_after = %d",
			p_info->header.num_bytes,
			p_info->header.garbage_bytes_before,
			p_info->header.garbage_bytes_after);

	chunks[0].num_bytes = MIN(p_info->header.packet_bytes_data,
				  (uint32_t)(((uint32_t)alignment_mod * (uint32_t)lcm) /
					     (uint32_t)m_chunk_input_required_alignment));

	MS_ASSERT((chunks[0].num_bytes % packet_size) == 0);

	chunks[0].garbage_bytes          =
	    p_info->header.garbage_bytes_before;

	/* make sure we are not copying more than reserved memory size */
	MS_ASSERT((XLONG)chunks[0].num_bytes <= m_reserved_chunk_size);

	/*sync the start original start address . no need to sync more then
	  PAGE_SIZE as the diff between chunks[1].start_address and the ROUND_DOWN of
	  start address is surely less then PAGE_SIZE*/

	MS_PORT_MemSync((int*)ROUND_DOWN(data_start_address,  MS_PORT_GetPageSize()),
			MS_PORT_GetPageSize());

	memcpy(chunks[0].start_address,
	       (char *)p_info->header.p_src + p_info->header.garbage_bytes_before,
	       (int)chunks[0].num_bytes);


	/* make sure are not chopping more than there is in first chunk */
	MS_ASSERT(chunks[0].num_bytes <= p_info->header.num_bytes);

	/* update info for the new "first" chunk (now second..) */
	chunks[1].start_address = (char *)p_info->header.p_src +
	    p_info->header.garbage_bytes_before +
	    chunks[0].num_bytes;
	if(chunks[0].num_bytes != p_info->header.packet_bytes_data)
	{
	    chunks[1].num_bytes = (p_info->header.num_bytes -
				   chunks[0].garbage_bytes) - chunks[0].num_bytes;
	    chunks[1].garbage_bytes = 0;

	    /* make sure the new address meets the required alignment */
	    MS_ASSERT((((uint32_t)chunks[1].start_address) %
		       m_chunk_input_required_alignment) == 0);
	    /* and in both cases: */
	    if (p_info->header.num_bytes_aux == 0)
	    {
		/* no second chunk - garbage after is part of first chunk */
		chunks[1].num_bytes -= p_info->header.garbage_bytes_after;
		chunks[1].garbage_bytes += p_info->header.garbage_bytes_after;
	    }
	}
	else
	{
	    XDEBUG_TRACE1_0("All data was moved to a reserved place . add garbage bytes after to chunk[0]");
	    chunks[0].garbage_bytes += p_info->header.garbage_bytes_after;
	    chunks[1].num_bytes = 0 ;
 	}
	memsync_start_address =
	    (int)ROUND_DOWN((int)chunks[0].start_address,
			    MS_PORT_GetPageSize());
	memsync_end_address =
	    (int)ROUND_UP(((int)chunks[0].start_address + (int)m_reserved_chunk_size),
			  MS_PORT_GetPageSize()) ;

	XDEBUG_TRACE1_3("memsync to chunks[0].address %d ,"
			"sync start address %d  , sync end address %d" ,
			chunks[0].start_address ,
			memsync_start_address,
			memsync_end_address);

	if((memsync_start_address + (int)MS_PORT_GetPageSize()) >
	   memsync_end_address)
	{
	    XDEBUG_ASSERT_ZERO("sync adresses are not reasonable");
	}
	/*
	  when calling msync address must be aligned to PAGEISZE.
	  if start adress is between two pages , then we have to round down and check if the
	  end address ends before the rounded page size.
	*/

	MS_PORT_MemSync((int*)memsync_start_address,
			(uint32_t)memsync_end_address-(uint32_t)memsync_start_address);
    }
    /* no alignment problems - copy chunk info as is, not using chunk[0] */
    else
    {
	
/* 	in this case the buffer will look like (the G_before or G_after can be 0:     */
/* 	[  Data  |  G_after  | ..... |  G_before  |  Data  ] */
	if((p_info->header.num_bytes > p_info->header.garbage_bytes_before) &&
	   ((p_info->header.garbage_bytes_before + p_info->header.packet_bytes_data) > p_info->header.num_bytes))
	{
	    chunks[1].start_address = (char *)p_info->header.p_src +
		p_info->header.garbage_bytes_before;
	    chunks[1].num_bytes = p_info->header.num_bytes -
		p_info->header.garbage_bytes_before;
	    chunks[1].garbage_bytes = p_info->header.garbage_bytes_before;
	}	    
/* 	in this case the buffer will look like (the G_before or G_after can be 0:     */
/* 	[  .....  | G_before  |  Data  | G_after  |  .....  ] */
/* 	or                                                */
/* 	[  G_after |  ....  | G_before  |  Data  | G_after  ] */
	else if((p_info->header.num_bytes > p_info->header.garbage_bytes_before) && /* G_before is all in the src buffer */
		!((p_info->header.garbage_bytes_before + p_info->header.packet_bytes_data) > p_info->header.num_bytes)) /* Data is all in the src buffer */
	{
	    /* in this case the buffer will look like (the G_before or G_after can be 0:     */
	    /* [  G_after |  ....  | G_before  |  Data  | G_after  ] */ 
	    if(p_info->header.garbage_bytes_after > (p_info->header.num_bytes -  p_info->header.packet_bytes_data - p_info->header.garbage_bytes_before)) /* G_after is spanning o nthe src and aux buffers */
	    {
		XDEBUG_WARN1_0("the buffer looks like [  G_after |  ....  | G_before  |  Data  | G_after  ] . No aux Data.");
	    }
	    
	    chunks[1].start_address = (char *)p_info->header.p_src +
                p_info->header.garbage_bytes_before;
            chunks[1].num_bytes = p_info->header.packet_bytes_data;
            chunks[1].garbage_bytes = p_info->header.garbage_bytes_before + p_info->header.garbage_bytes_after;
	}
/* 	in this case the buffer will look like (the G_before or G_after can be 0:     */
/* 	[  G_before  |  Data  |  G_after  | ..... |  G_before ] */
	else
	{
	    XDEBUG_WARN1_0("the buffer looks like [  G_before  |  Data  |  G_after  | ..... |  G_before ] . No src Data.");
	    chunks[1].start_address = (char *)p_info->header.p_src_aux + (p_info->header.garbage_bytes_before - p_info->header.num_bytes);
            chunks[1].num_bytes = p_info->header.packet_bytes_data;
            chunks[1].garbage_bytes = p_info->header.garbage_bytes_before + p_info->header.garbage_bytes_after;
	}
    }

    /*
      Problem #2: verify that "first" chunk has whole packets only
      (this problem may happen only if there is auxiliary
    */
    part_packet = (int)(chunks[1].num_bytes % packet_size);

    MS_ASSERT((part_packet == 0) ||(p_info->header.num_bytes_aux != 0));


    if ((part_packet != 0) && (p_info->header.num_bytes_aux != 0))
    {
	/* @todo Not sure how can this happen. remove it for now and ask GAL/Billy.*/
	XDEBUG_ASSERT_ZERO("both chunk[1] not alligned and we have aux");
    }
    /* whole packets - can copy chunk info as is, not using chunk[2] */
    else
    {
/* 	in this case the buffer will look like (the G_before or G_after can be 0:     */
/* 	[  Data  |  G_after  | ..... |  G_before  |  Data  ] */
	if((p_info->header.num_bytes > p_info->header.garbage_bytes_before) &&
	   ((p_info->header.garbage_bytes_before + p_info->header.packet_bytes_data) > p_info->header.num_bytes))
	{
	    chunks[2].start_address = (char *)p_info->header.p_src_aux;
	    chunks[2].num_bytes = p_info->header.num_bytes_aux - p_info->header.garbage_bytes_after;
	    chunks[2].garbage_bytes = p_info->header.garbage_bytes_after;	
	}	    
    }

    /* verify that we have reserved memory is aligned */
    MS_ASSERT( ((uint32_t)(m_p_buffer + m_chunk_input_buffer_size) %
	       (uint32_t)m_chunk_input_required_alignment) == 0);

    /* Chunk 3 is used to align the data added to chunk input with required alignment from the demux_output
     * and following filters.
     */
    if ( ((chunks[0].num_bytes + chunks[1].num_bytes + chunks[2].num_bytes) % m_dest_quantum_size) > 0U)
    {
        chunks[3].start_address = (char *)(m_p_buffer +
                                           m_chunk_input_buffer_size);
        chunks[3].num_bytes = m_dest_quantum_size - 
                          ((chunks[0].num_bytes + chunks[1].num_bytes + chunks[2].num_bytes) % m_dest_quantum_size);
        chunks[3].garbage_bytes = 0U;
        chunks[3].padding_bytes = chunks[3].num_bytes;       
    }

    /* now print what we've done. */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)
    for (i=0; i<4; i++)
    {
	if(chunks[i].num_bytes != 0 )
	{
	    /* calculate number of packets in 64 variable */
	    XI64SetLong(&chunk_num_packets64, 0,
			chunks[i].num_bytes/packet_size);
	    /*make sure bytes in chunks has at least one packet*/
	    XDEBUG_ASSERT(chunks[i].num_bytes/packet_size != 0 );

	    XDEBUG_TRACE1_5("chunk[%d]: address %d, num bytes %d, "
			    "garbage bytes %d, padding bytes %lu",
			    i, chunks[i].start_address,
			    chunks[i].num_bytes,
			    chunks[i].garbage_bytes,
			    chunks[i].padding_bytes);
	}
    }
#endif
}

/*---------------------------------------------------------------------------*/
uint32_t DESCRAMBLER_FILTER::AddReleaseToHistory(
    _in_ XULONG          size,
    _in_ XULONG          garbage_bytes,
    _in_ XULONG          padding_bytes)
/*!<
  \Description: TBD
  \Parameters:
  \Returns: return the counter of newly added chunk
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("AddReleaseToHistory");

    XULONG                        used_id = m_chunks_counter;

    /* add a new release history entry */
    m_release_history[m_next_release_index].size =
	size;
    m_release_history[m_next_release_index].garbage_bytes =
	garbage_bytes;
    m_release_history[m_next_release_index].padding_bytes =
	padding_bytes;
    m_release_history[m_next_release_index].chunk_id =
        used_id;
    
    XDEBUG_TRACE1_4("added new chunk at index %d"
                    ", size %d, garbage %d, "
		    "chunk_id %d",
		    m_next_release_index,
		    size,
		    garbage_bytes,
		    used_id);

    /* increament the number of released chunks */
    ++m_num_chunks_in_q;

    MS_ASSERT(m_num_chunks_in_q <= m_max_chunks);

    /* update the index of the next entry */
    ++m_next_release_index;
    if (m_next_release_index == MAX_DESCRAMBLER_HISTORY)
    {
	m_next_release_index = 0;
    }

    /* update the chunks counter and return the counter of newly added chunk */
    m_chunks_counter++;
    if (m_chunks_counter == INVALID_CHUNK_ID)
    {
	m_chunks_counter++;
    }
    return (uint32_t)used_id;
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::AddChunkToChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies that a chunk
  was added to queue
  \Parameters:
  \- p_data : Data containing success status.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddChunkToChunkInputCallback");

    DESCRAMBLER_FILTER          *p_descrambler = (DESCRAMBLER_FILTER*)p_data->p_user_data;
    DISPLAY_READ_EVENT          read_event;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_ADDED_TO_CHUNK_INPUT:
	    /* make sure CDI did not return error status. Report otherwise. */
	    if (p_data->ms_status != MS_STATUS_OK)
	    {
                MS_ASSERT_ZERO("Error from CDIServer on adding chunk to Q");
		/* generate an fsm event and return with DataWasRead with
		   error+proccessing done, and goto error state.
		   We do not generate a CHUNK_COMPLETED event, as we might have
		   expected a Q_EMPTY - in case this was the last chunk. */
		read_event.type = E_DESCRAMBLER_READ_EV_ADD_CHUNK_FAILED;
		read_event.status = p_data->ms_status;
		p_descrambler->ReadFsm(read_event);
	    }
	    break;

        default:
            MS_ASSERT_ZERO("Invalid notification from CDI Server");
            break;
    }
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::HandleOpenAndConfigureChunkInputJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenAndConfigureChunkInputJob");
    MS_STATUS ms_status;

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
            /* initialize headers hfifo */
            ms_status = m_header_fifo.InitPacketSize(DEMUX_PACKET_SIZE);
            MS_ASSERT(ms_status == MS_STATUS_OK);

	    /* The actual buffer allocated for demux chunk input includes a reserved region,
	       not in use by previous filters, but only used internally here. */
	    XDEBUG_TRACE2_0("Requesting CDIServer to prepare the chunk input");
	    CDISERVER_PrepareChunkInput(
		m_demux_chunk_input_dev_name,
		(int)m_chunk_input_buffer_size + m_reserved_dest_chunk_size,
		DEMUX_PACKET_SIZE,
		(int)DemuxInputBufferMaxQueueSize,
		PrepareChunkInputCallback,
		this);
	    break;
	case E_JOB_OPERATION_UNDO:
            /* un-initialize headers hfifo */
            m_header_fifo.TermPacketSize();

	    /* close chunk input */
	    XDEBUG_TRACE2_0("Asking CDIServer to terminate the chunk input");
	    CDISERVER_TerminateChunkInput(
		m_chunk_input_fd,
		TerminateChunkInputCallback,
		this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::PrepareChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareChunkInputCallback");

    DESCRAMBLER_FILTER  *p_descrambler = (DESCRAMBLER_FILTER*)p_data->p_user_data;
    
    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_PREPARED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
 		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

            p_descrambler->m_chunk_input_fd =
		p_data->data.chunk_input_prepared_data.fd;
	    p_descrambler->m_chunk_input_required_alignment =
		p_data->data.chunk_input_prepared_data.req_align;
	    p_descrambler->m_reserved_chunk_size =
		p_data->data.chunk_input_prepared_data.req_reserved_chunk_size;
	    p_descrambler->m_max_chunks =
		p_data->data.chunk_input_prepared_data.max_q_size;
	    XDEBUG_TRACE1_5("Max queue is %d, required alignment is %d, "
			    "max_smooth_reverse_injection is %d, is_tpid_monitor_supported = %s, "
			    "max_pids_to_monitor is %d.",
			    p_descrambler->m_max_chunks,
			    p_descrambler->m_chunk_input_required_alignment,
			    p_data->data.chunk_input_prepared_data.max_reverse_injection,
			    XBOOL_TO_STRING(p_data->data.chunk_input_prepared_data.is_tpid_monitor_supported),
			    p_data->data.chunk_input_prepared_data.max_pids_to_monitor);
	    MS_ASSERT((p_descrambler->m_max_chunks <= MAX_DESCRAMBLER_HISTORY) &&
		      (p_descrambler->m_max_chunks >= 4));

	    p_descrambler->m_is_get_device_instance_supported = 
		p_data->data.chunk_input_prepared_data.is_get_device_instance_supported;
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    p_descrambler->NotifyJobDone(MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT,
			     p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::TerminateChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateChunkInputCallback");

    DESCRAMBLER_FILTER  *p_descrambler = (DESCRAMBLER_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {

        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TERMINATED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
		/* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
	    }

	    XDEBUG_TRACE2_0("job is done");

	    /* set fd back to invalid */
	    p_descrambler->m_chunk_input_fd = -1;

	    p_descrambler->NotifyJobUndone(MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::RequestMoreDataFromSource()
/*!<
  \Description: Request more data from the source by Sending an empty data
  read to the source. This will inform the source that no bytes were read
  yet but this filter is ready to accept more data.
  \Parameters:
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestMoreDataFromSource");

    /* send data was read for zero bytes */
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    XDEBUG_TRACE3_0("");

    /*
      inform that no data was read and previous
      data is still being processed
    */
    data_was_read_info.processing_done = XFALSE;
    data_was_read_info.bytes_read = 0;
    MS_ASSERT(m_delayed_data_was_read_bytes == 0);
    m_p_attached_src->DataWasRead(this, MS_STATUS_OK,
				  &data_was_read_info);
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadFsm_HandleAddChunkFailedEvent(_in_ MS_STATUS 	 cdi_stat)
/*!<
  \Description: Handles the event where adding a chunk to the chunk input
  queue failed (adding chunk is the result of ReadNeeded).
  The filter will notify the source of the chunks that they were consumed,
  with failure state, and go to an error state.
  \Parameters:
  \- cdi_stat : MS_STATUS_OK only if the CDI calls succeeded.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleAddChunkFailedEvent");

    SRC_PUSH_DATA_WAS_READ_INFO          data_was_read_info;

    MS_ASSERT((m_state > E_DESCRAMBLER_ST_INVALID) &&
	      (m_state < E_DESCRAMBLER_ST_LAST));

    switch (m_state)
    {
 	case E_DESCRAMBLER_ST_INVALID:
	case E_DESCRAMBLER_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DESCRAMBLER_ST_Q_FULL:
	case E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q:
	case E_DESCRAMBLER_ST_EMPTYING_Q:

	    /* goto error state, so that we don't reply with "DataWasRead"
	       twice in case the driver sends a
	       CHUNK_COMPLETED / CHUNK_LIST_COMPLETD notification, in spite
	       of the failure.
	       We shall also know not to go on with any data processing, as we
	       don't know for sure the queue status (streaming? emptied?).
	       TODO: the demux might, in fact, be still processing prev data.*/
	    ReadFsm_SetState(E_DESCRAMBLER_ST_ERROR);

	    /* buffer pump shall call ITEM_FatalError. */
	    data_was_read_info.processing_done = XTRUE;
	    data_was_read_info.bytes_read = 0;
	    MS_ASSERT(m_delayed_data_was_read_bytes == 0);
	    m_p_attached_src->DataWasRead(this, cdi_stat,
					  &data_was_read_info);
	    break;

	case E_DESCRAMBLER_ST_ERROR:
	    /* we might already be in error state, in case we issued some
	       "chunk ready" and then got the failures one after the other.
	       However, we already called DataWasRead, so ignore. */
	    break;

	case E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY:
            MS_ASSERT_ZERO("Event occured at unexpected state");
	    /* in these states we know the Q is empty, no chunks added lately. */
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadFsm_HandleChunkCompletedEvent(_in_ const XULONG   last_completed_chunk_id)
/*!<
  \Description: Handles the event where CDI informs us that one or more chunks
  were completely processed. If the handler has a pending read request (which
  was delayed since the queue was full) it will now proceess it. In any case
  it will notify the source that data was read and will wait for more data
  from the source.
  \Parameters:
  \- last_completed_chunk_id : id of the last chunk completed.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleChunkCompletedEvent");

    XBOOL       send_data_was_read = XTRUE; /* default is to send the data was read */
    XBOOL       modify_state = XTRUE;

    XDEBUG_TRACE3_1("last completed chunk id is %d", last_completed_chunk_id);

    /* store the last completed chunk, only if message expected according
       to FSM (otherwise, do not save. If it is a real message and there's
       an FSM bug, we'll anyway receive a Q empty afterwards..*/

    MS_ASSERT((m_state > E_DESCRAMBLER_ST_INVALID) &&
	      (m_state < E_DESCRAMBLER_ST_LAST));

    switch (m_state)
    {
 	case E_DESCRAMBLER_ST_INVALID:
	case E_DESCRAMBLER_ST_LAST:
            m_last_completed_chunk_id = last_completed_chunk_id;
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DESCRAMBLER_ST_Q_FULL:
	case E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q:
            m_last_completed_chunk_id = last_completed_chunk_id;
	    /* send data was read, below */
	    break;

	case E_DESCRAMBLER_ST_EMPTYING_Q:
            m_last_completed_chunk_id = last_completed_chunk_id;
            modify_state = XFALSE;
	    /* send data was read, below */
	    break;

	case E_DESCRAMBLER_ST_ERROR:
            m_last_completed_chunk_id = last_completed_chunk_id;
	    send_data_was_read = XFALSE;
	    /* we assume the error was due to empty Q (or add chunk).
	       so we already replied with DataWasRead when the error happened,
	       and with processing_done. No need to re-report now. */
	    XDEBUG_TRACE1_0("Too late, chunk was completed, but we're in error state!");
	    break;

	case E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY:
            /*
	      do not send data was read - we do not have any unreported
	      chunks in history. Probably driver's bug
            */
	    send_data_was_read = XFALSE;
	    XDEBUG_WARN1_1("Chunk Completed Event occured at unexpected state %s",
                           DisplayStateToString(m_state));
	    break;
    }
    /* send data was read for the chunks that were read */
    if (send_data_was_read)
    {
	SendDataWasRead(XFALSE, /* NOT discard uncompleted chunks */
			XFALSE, /* NOT consider all data as completed */
			modify_state   /* modify fsm state */);
    }

}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadFsm_HandleDataReleasedEvent(_in_ const XULONG   released_data)
/*!<
  \Description: Handles the event where CDI informs us that one or more chunks
  were completely processed. If the handler has a pending read request (which
  was delayed since the queue was full) it will now proceess it. In any case
  it will notify the source that data was read and will wait for more data
  from the source.
  \Parameters:
  \- last_completed_chunk_id : id of the last chunk completed.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleChunkCompletedEvent");

    XBOOL       send_data_was_read = XTRUE; /* default is to send the data was read */
    XBOOL       modify_state = XTRUE;

    MS_ASSERT((m_state > E_DESCRAMBLER_ST_INVALID) &&
	      (m_state < E_DESCRAMBLER_ST_LAST));

    m_completed_chunk_data += released_data;

    switch (m_state)
    {
 	case E_DESCRAMBLER_ST_INVALID:
	case E_DESCRAMBLER_ST_LAST:

	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DESCRAMBLER_ST_Q_FULL:
	case E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q:
	    /* send data was read, below */
	    break;

	case E_DESCRAMBLER_ST_EMPTYING_Q:
	    /* send data was read, below */
            modify_state = XFALSE;
	    break;

	case E_DESCRAMBLER_ST_ERROR:

	    /* we assume the error was due to empty Q (or add chunk).
	       so we already replied with DataWasRead when the error happened,
	       and with processing_done. No need to re-report now. */
	    send_data_was_read = XFALSE;
	    XDEBUG_TRACE1_0("Too late, chunk was completed, but we're in error state!");
	    break;

	case E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY:
            /*
	      do not send data was read - we do not have any unreported
	      chunks in history. Probably driver's bug
            */
            send_data_was_read = XFALSE;
	    XDEBUG_WARN1_1("Chunk Completed Event occured at unexpected state %s",
                           DisplayStateToString(m_state));
	    break;
    }

    /* send data was read for the chunks that were read */
    if (send_data_was_read)
    {
	SendDataWasRead(XFALSE, /* NOT discard uncompleted chunks */
			XFALSE, /* NOT consider all data as completed */
			modify_state   /* modify fsm state */);
    }
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::SendDataWasRead(
    _in_ XBOOL           discard_uncompleted_chunks,
    _in_ XBOOL           consider_all_data_completed,
    _in_ XBOOL           modify_fsm_state)
/*!<
  \Description: Send data was read for from the most previous chunk released
  and not reported to the last one completed
  \Parameters:
  \- discard_uncompleted_chunks : discard all the data that was not read.
  \- modify_fsm_state : if TRUE modify the display fsm state accoring to Q state.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendDataWasRead");

    int                           last_completed_chunk_index;
    uint32_t                      num_uncompleted_chunks;
    int                           i;
    uint32_t                      reserved_chunk_id_mask = 0 ;
    SRC_PUSH_DATA_WAS_READ_INFO   data_was_read_info;

    XDEBUG_TRACE1_5("last_completed_chunk_id=%d, discard_uncompleted_chunks=%s "
		    "consider_all_data_completed %s, next_release_index=%d, "
		    "num_chunks_in_q=%d",
		    m_last_completed_chunk_id,
		    XBOOL_TO_STRING(discard_uncompleted_chunks),
		    XBOOL_TO_STRING(consider_all_data_completed),
		    m_next_release_index,
		    m_num_chunks_in_q);

    /* Queue must have some chunks before reporting data was read */
    MS_ASSERT(m_num_chunks_in_q > 0);

    /* search for the index of the completed chunk */
    for (num_uncompleted_chunks = 0 ;
	 num_uncompleted_chunks < m_num_chunks_in_q ;
	 ++num_uncompleted_chunks)
    {
	i = (m_next_release_index - num_uncompleted_chunks) - 1;
	if (i < 0)
	{
	    i += MAX_DESCRAMBLER_HISTORY;
	}

	/* if the BP is stuck with some data, but not all data was really eaten
	   (on DVB-Iframes cleanup), consider all chunks as completed. */
	if (consider_all_data_completed)
	{
	    break;
	}


	XDEBUG_TRACE2_2("Looking at chunk %d chunk id %d\n",
			i,
			m_release_history[i].chunk_id);
	if (m_release_history[i].chunk_id ==
	    m_last_completed_chunk_id)
	{
	    break;
	}
    }

    /* calculate the index of the last completed chunk */
    last_completed_chunk_index =
	(m_next_release_index- num_uncompleted_chunks) - 1;
    if (last_completed_chunk_index < 0)
    {
	last_completed_chunk_index += MAX_DESCRAMBLER_HISTORY;
    }

    /* set i to the first chunk that was not yet reported,
       in order to loop and accumulate bytes to report. */
    i = m_next_release_index - m_num_chunks_in_q;
    if (i < 0)
    {
	i += MAX_DESCRAMBLER_HISTORY;
    }

    /* update the number of bytes the were read, decrement num_chunks_in_q */
    data_was_read_info.bytes_read = 0;
    while (m_num_chunks_in_q > num_uncompleted_chunks)
    {
	XDEBUG_TRACE1_4("Gathering DataWasRead info. Current chunk index %d, "
			"size %d, garbage %d, padding %d",
			i,
			m_release_history[i].size,
			m_release_history[i].garbage_bytes,
			m_release_history[i].padding_bytes);

        /* Don't send DWR for data not released from Demux Output */
        if (m_release_history[i].size > m_completed_chunk_data)
        {
	    XDEBUG_TRACE1_1("Limiting chunks not to exceed completed_chunk_data, m_completed_chunk_data = %lu",
			    m_completed_chunk_data);

            break;
        }
	reserved_chunk_id_mask = ((uint32_t)1 << (m_release_history[i].chunk_id % m_max_chunks));
	if(m_reserved_chunks_bitmask & reserved_chunk_id_mask  )
	{
	    XDEBUG_TRACE1_2("free reserved %d for chunk %lu ",
			    m_release_history[i].chunk_id % m_max_chunks,
			    m_release_history[i].chunk_id);
	    /* turn off the bit indicates reserved area was used. */
	    m_reserved_chunks_bitmask &=
		~(uint32_t)(reserved_chunk_id_mask);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    PrintReservedBitmask(m_reserved_chunks_bitmask ,
				 m_max_chunks);
#endif
	}

        /* Don't report padding bytes */
	data_was_read_info.bytes_read +=
	    (m_release_history[i].size -
	     m_release_history[i].padding_bytes +
	     m_release_history[i].garbage_bytes);
        
        m_completed_chunk_data -= m_release_history[i].size;

	--m_num_chunks_in_q;
	++i;
	if (i == MAX_DESCRAMBLER_HISTORY)
	{
	    i = 0;
	}
    }


    /* if requested - discard all the chunks that were not complete */
    if (discard_uncompleted_chunks)
    {
	/* we could have asserted if the num_chunks_in_q != 0 now, but
	   maybe we have "uncompleted" chunks that were not released at all. */
	m_num_chunks_in_q = 0;
    }

    /* raise a flag that we are done processing if queue is empty */
    if (m_num_chunks_in_q == 0)
    {
	/* Raise the processing_done flag */
	data_was_read_info.processing_done = XTRUE;
        ReadFsm_SetState(E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY);
    }
    else
    {
	/* Clear the processing_done flag */
	data_was_read_info.processing_done = XFALSE;

	/* set state */
	if (modify_fsm_state)
	{
	    ReadFsm_SetState(E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q);
	}
    }

    /* @todo the handling of delayed_data_was_read_bytes should be done in the FSM itself
       and should be remove from here */
    if ((IsChunkInputQFull()== XFALSE) && (IsHFIFOFull() == XFALSE))
    {
        /* send the info to the source */
	if(m_delayed_data_was_read_bytes !=0)
	{
	    data_was_read_info.bytes_read += m_delayed_data_was_read_bytes ;
	    m_delayed_data_was_read_bytes = 0 ;
	}
	/* send the info to the source */
	m_p_attached_src->DataWasRead(this, 
				      MS_STATUS_OK,
				      &data_was_read_info);
    }
    else
    {
	m_delayed_data_was_read_bytes += data_was_read_info.bytes_read;
	XDEBUG_TRACE1_0("don't send data was read as we don't want to trigger RN");
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadFsm_HandleCancelReadNeededEvent()
/*!<
  \Description: Handles a cancel request. Will ask the chunk input to empty
  the queue and will wait for the quque to empty.
  \Parameters:
  Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleCancelReadNeededEvent");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_state > E_DESCRAMBLER_ST_INVALID) &&
	      (m_state < E_DESCRAMBLER_ST_LAST));

    switch (m_state)
    {
 	case E_DESCRAMBLER_ST_INVALID:
	case E_DESCRAMBLER_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q:
	case E_DESCRAMBLER_ST_Q_FULL:
            ReadFsm_SetState(E_DESCRAMBLER_ST_EMPTYING_Q);
	    break;

	case E_DESCRAMBLER_ST_ERROR:
	    /* we assume we were not delaying chunk completed, so we don't have
	       to call SendDataWasRead.
	       However, we will exit the error state and try to flush the Q.*/
	    XDEBUG_TRACE1_0("On error state, but trying to flush Q");
	    break;

	case E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY:
	case E_DESCRAMBLER_ST_EMPTYING_Q:
            /* event occured at unexpected state - report an error.
	       ( ST_DVB_I_FRAMES_REJECT_CURRENT_I_FRAME means Q is empty) */
            MS_ASSERT_ZERO("Event occured at unexpected state");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::DemuxEventHandler (EVENTMGR_NFY_DATA data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DemuxEventHandler");

    MS_STATUS        status = MS_STATUS_OK;
    DESCRAMBLER_FILTER   *p_descrambler = (DESCRAMBLER_FILTER*)XNULL;

    XDEBUG_TRACE3_0("");

    if (data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
	/* chunk completed or queue empty events occured */
        MS_XERR_AB(data.data.event_occured_data.fd != -1);
	if (data.data.event_occured_data.fd == -1)
	{
	    /* do we really want a FatalError on this one? */
	    XERR_RAISE(status,MS_STATUS_ERROR);
	}

	/* get a pointer to this display */
        p_descrambler = (DESCRAMBLER_FILTER*)data.data.event_occured_data.p_user_data;

	/* Mark that we are unregistered, in case cancel job is requested
	   before we re-register */
	p_descrambler->m_demux_chunk_event_reg_handle = 0;

	/* problem is: we might have already started the Unregister Cancel Job,
	   and then a notification arrived (this is more likely to happen if we
	   reported FatalError and started to be cancelled, in the middle of streaming).
	   In this case we might go on and re-register incorrectly here,
	   on an event arriving instead of unregistration event.
	   So we have to refer to an event as Unregistration after we
	   started the CancelJob.*/
	if (p_descrambler->m_register_demux_input_events == XFALSE)
 	{
	    XDEBUG_TRACE2_0("descrambler is unregistered to demux events");
	    p_descrambler->NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS);
 	}
	else
 	{
	    CDISERVER_GetChunkInputEvents(p_descrambler->m_chunk_input_fd,
				          GetChunkInputEventsCallback,
				          p_descrambler);
        }
    }
    else
    {
	MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);
	/* get a pointer to this display */
	p_descrambler = (DESCRAMBLER_FILTER*)data.data.registration_cancel_data.p_user_data;

	XDEBUG_TRACE2_0("descrambler canceled registration to demux events");
	p_descrambler->NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS);
    }
XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::GetChunkInputEventsCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the results of the
  get events of the demux chunk input device
  \Parameters:
  \- p_data : results of the event the occured on the demux chunk input device.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetChunkInputEventsCallback");

    DESCRAMBLER_FILTER       *p_descrambler = (DESCRAMBLER_FILTER*)p_data->p_user_data;
    int                  events;
    DISPLAY_READ_EVENT   read_event;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_EVENT:

	    /* register for events again */
	    if ((p_descrambler->m_register_demux_input_events == XTRUE) &&
		(p_descrambler->m_demux_chunk_event_reg_handle == 0))
	    {
		EVENTMGR::RegisterEventNfyFunc(
		    DemuxEventHandler,
		    p_descrambler->m_chunk_input_fd,
		    MS_PORT_POLLPRI,
		    -1,
		    p_descrambler,
		    &p_descrambler->m_demux_chunk_event_reg_handle);
	    }

	    /* make sure CDI did not return error status */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
		/* we need an error state, or we're forever waiting for events.
		   we chose to send Q_EMPTY, as this is handled both when
		   emptying queue or after adding a chunk to Q. */
		read_event.type = E_DESCRAMBLER_READ_EV_Q_EMPTY;
		read_event.status = p_data->ms_status;
		read_event.u.last_completed_chunk_id =
		    p_data->data.chunk_input_events_data.chunk_id;
		p_descrambler->ReadFsm(read_event);

		/* exit. buffer_pump will call ITEM_FatalError on DataWasRead. */
		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

	    /* get the events that occured */
	    events = p_data->data.chunk_input_events_data.events;

	    XDEBUG_TRACE2_4(
		"events=%x, queue empty=%s, chunk list completed=%s, "
		"last completed chunk id %d",
		events,
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_QUEUE_EMPTY)),
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_LIST_COMPLETED)),
		p_data->data.chunk_input_events_data.chunk_id);

	    /* if we got a queue empty event - raise it to the fsm */
	    if (XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_QUEUE_EMPTY))
	    {
		read_event.type = E_DESCRAMBLER_READ_EV_Q_EMPTY;
		read_event.status = MS_STATUS_OK;
		read_event.u.last_completed_chunk_id =
		    p_data->data.chunk_input_events_data.chunk_id;
		p_descrambler->ReadFsm(read_event);
	    }
	    else
	    {
		if (XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_LIST_COMPLETED))
		{
		    /*
		      If we did not get queue empty but got a chunk completed
		      event - raise it to the fsm
		    */
		    read_event.type = E_DESCRAMBLER_READ_EV_COMPLETED;
		    read_event.status = MS_STATUS_OK;
		    read_event.u.last_completed_chunk_id =
			p_data->data.chunk_input_events_data.chunk_id;
		    p_descrambler->ReadFsm(read_event);
		}
	    }
	    break;

	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }

XDEBUG_EXIT_POINT:

    return;
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadFsm_HandleQueueEmptyEvent(_in_ MS_STATUS 	 cdi_status,
							  _in_ const XULONG   last_completed_chunk_id)
/*!<
  \Description: Handles the event where the chunk input emptied its queue.
  The filter will notify the source of the chunks that they were consumed,
  and return to queue empty state.
  Only if the filter was cancelling and emptying the chunks in the queue,
  then it is ok that the last_completed_chunk_id will
  not be the last chunk released.
  \Parameters:
  \- cdi_status : MS_STATUS_OK only if the CDI calls succeeded.
  \- last_completed_chunk_id : id of the last chunk completed by chunk input.
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleQueueEmptyEvent");

    XBOOL                                send_data_was_read = XTRUE;
    XBOOL       modify_state = XTRUE;
    SRC_PUSH_DATA_WAS_READ_INFO          data_was_read_info;

    XDEBUG_TRACE3_1("IN this=%#x", this);

    /*
      store the last completed chunk.
      It might be no longer relevant, but this is not risky as chunk ids
      are ever incrementing (till XULONG warp-around..)
    */
    m_last_completed_chunk_id = last_completed_chunk_id;


    if ((cdi_status != MS_STATUS_OK) &&
	(m_state != E_DESCRAMBLER_ST_ERROR))
    {
	/* goto error state, so that we don't reply with "DataWasRead"
	   twice in case the driver will send a "QUEUE_EMPTY" notification,
	   in spite of this failure.
	   We shall also know not to go on with any data processing, as we don't
	   know for sure the queue status (streaming? emptied?)
	   TODO: the demux might, in fact, be still processing the data. */
	ReadFsm_SetState(E_DESCRAMBLER_ST_ERROR);

	/* buffer pump shall call ITEM_FatalError. */
	data_was_read_info.processing_done = XTRUE;
	data_was_read_info.bytes_read = 0;
	MS_ASSERT(m_delayed_data_was_read_bytes == 0);
	m_p_attached_src->DataWasRead(this, cdi_status,
				      &data_was_read_info);

    }
    /* do not go on processing the event */
    XERR_GO(cdi_status == MS_STATUS_OK);

    MS_ASSERT((m_state > E_DESCRAMBLER_ST_INVALID) &&
	      (m_state < E_DESCRAMBLER_ST_LAST));

    switch (m_state)
    {
 	case E_DESCRAMBLER_ST_INVALID:
	case E_DESCRAMBLER_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;

	case E_DESCRAMBLER_ST_Q_FULL:
	case E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q:
	    /* send data was read, below */
	    break;

        case E_DESCRAMBLER_ST_EMPTYING_Q:
	    /* send data was read, below */
            modify_state = XFALSE;
	    break;

	case E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY:
	    /* according to CDI spec, when calling ioctl FLUSH_QUEUE and queue
	       is already empty, chunk_input should NOT raise a queue empty
	       event. i.e. - we shouldn't arrive here. Despite that,
	       we prefer to ignore this event, and not raise an error. */
	    XDEBUG_WARN1_0("Queue empty event arrived for the second time. ignored.");
	    send_data_was_read = XFALSE;
	    break;

	case E_DESCRAMBLER_ST_ERROR:
	    /* we assume the error was due to empty Q (or add chunk).
	       so we already replied with DataWasRead when the error happened,
	       and with processing_done. No need to re-report now. */
	    send_data_was_read = XFALSE;
	    XDEBUG_TRACE1_0("Too late, Q is empty, but we're in error state!");
	    break;
    }

    if (send_data_was_read)
    {
	/* send data was read for the chunks that were read */
	SendDataWasRead(XFALSE,
			XFALSE, /* do not consider all data as completed */
			modify_state   /* modify fsm state */);
    }

XDEBUG_EXIT_POINT:

    return;

}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReadFsm_HandleEmptyBuffersCommand()
/*!<
  \Description: Handles an empty buffers command event.
  This event handler will ensure that the queue is empty and will ask the cdi
  server to empty the rate buffers.
  \Parameters:
  Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadFsm_HandleEmptyBuffersCommand");

    XDEBUG_TRACE3_1("IN this=%#x", this);

    MS_ASSERT((m_state > E_DESCRAMBLER_ST_INVALID) &&
	      (m_state < E_DESCRAMBLER_ST_LAST));


    switch (m_state)
    {
 	case E_DESCRAMBLER_ST_INVALID:
	case E_DESCRAMBLER_ST_LAST:
	    MS_ASSERT_ZERO("Event occured at illegal state");
	    break;


	    /* E_DESCRAMBLER_ST_ERROR: assuming we had a problem emptying the Q,
	       we'll  anyway try to empty rate buffers. TODO: shall we? */
        case E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY:
	case E_DESCRAMBLER_ST_ERROR:

	    /* Clearing the history means we loose the current position. */
	    ClearReleaseHistory();

	    m_p_attached_src->EmptyBuffersDone(this, MS_STATUS_OK);
	    break;

	case E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q:
	case E_DESCRAMBLER_ST_Q_FULL:
	case E_DESCRAMBLER_ST_EMPTYING_Q:

            /* event occured at unexpected state - report an error */
            MS_ASSERT_ZERO("Event occured at unexpected state");
	    m_p_attached_src->EmptyBuffersDone(this, MS_STATUS_ERROR);
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ClearReleaseHistory()
/*!<
  \Description: Clear the entries in the release history and set the next
  history entry back to 0
  \Parameters:
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ClearReleaseHistory");

    XDEBUG_TRACE1_2("Clearing history, size %d %d",
		    sizeof(m_release_history),
		    sizeof(DESCRAMBLER_RELEASE_INFO)*MAX_DESCRAMBLER_HISTORY);

    /* set all fields to null. Chunk ID invalid value is 0 too. */
    memset(m_release_history, 0, sizeof(m_release_history));
    MS_ASSERT(INVALID_CHUNK_ID == 0);

    m_next_release_index = 0;

    /* empty the headers fifo */
    m_header_fifo.Empty();

#ifdef DESCRAMBLER_TRACK_DATA
    /* Used for debugging, tracks bytes added to ci and removed from do */
    m_chunk_input_total_bytes_64 = ms_zero64;
    m_demux_ouput_total_bytes_64 = ms_zero64;
    m_demux_chunk_add_time = 0;
#endif

    /*
      Do NOT reset the chunk id counter, as drivers events
      referring to recently used chunks might arrive AFTER this
      reset, and confuse the newly released chunks.
    */
    MS_ASSERT(m_chunks_counter != INVALID_CHUNK_ID);
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::CheckEnoughDataAndIssueReadNeeded(
	_in_ const NEXT_CHUNK_DATA_EX     *p_next_chunk,
	_in_ XULONG                    data_atomic_unit)
/*!<
  \Description: If threshold crossed, issues read.
  Otherwise, re-registers to event manager.
  \Parameters:
  \- p_next chunk: Pointer to demux output buffer status received from CDI srvr.
  \- minimum_data_to_write: do not flush to disk if there's less than that
  in the demux output buffer.
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CheckEnoughDataAndIssueReadNeeded");

    DEST_CONTENT_HEADER  header;
    XULONG next_chunk_bytes = p_next_chunk->length + p_next_chunk->length_aux;
    XULONG from = m_bytes_waiting_dwr + m_bytes_wait_release;
    XULONG new_chunk_bytes = 0U;
    XULONG bytes_to_request = 0U;
    SRC_PUSH_DATA_WAS_READ_INFO    data_was_read_info;
    XBOOL release_data = XFALSE;

    
    release_data = (m_state == E_DESCRAMBLER_ST_EMPTYING_Q) ? XTRUE : XFALSE;
        
    memset(&header, 0, sizeof(DEST_CONTENT_HEADER));

#ifdef DESCRAMBLER_TRACK_DATA
    /* If we have not released any data for 1s, check if we are missing packets */
    /* If we are missing packets then it could be either:
           - PID not added for all pids in the stream
           - Driver error not passing all data for the filtered PIDs 
                                            (e.g. NULL packets not passed through)
           - Corrupt stream so not all data goes through the demux
           - MS issue e.g. 
               - when adding NULL packets for alignment the data is not NULL
               - misaligned data e.g. part packets added (unlikely)
     */
    if ((m_demux_chunk_add_time > 0U) &&
        (MS_PORT_GetTimeInMilli() - m_demux_chunk_add_time) > 1000U)
    {
        XI64 temp_bytes_64;
        XI64 out_bytes_64;

        XI64SetLong(&out_bytes_64, 0,p_next_chunk->length);

        XI64SetLong(&temp_bytes_64, 0,p_next_chunk->length_aux);
        XI64Add(&out_bytes_64, &out_bytes_64, &temp_bytes_64);

        XI64Add(&out_bytes_64, &out_bytes_64, &m_demux_ouput_total_bytes_64);

        if (!XI64Equal(&m_chunk_input_total_bytes_64, &out_bytes_64))    
        {
            XDEBUG_ERR1_6("Check stream - Bytes In(%ld, %lu) != Bytes Out(%ld, %lu), "
                           "m_demux_ouput_total_bytes(%ld, %lu)",
                           MSUTILS::XI64Hi(&m_chunk_input_total_bytes_64),
                           MSUTILS::XI64Low(&m_chunk_input_total_bytes_64),
                           MSUTILS::XI64Hi(&out_bytes_64),
                           MSUTILS::XI64Low(&out_bytes_64),
                           MSUTILS::XI64Hi(&m_demux_ouput_total_bytes_64),
                           MSUTILS::XI64Low(&m_demux_ouput_total_bytes_64));

            /* Slow down the error logging */
            m_demux_chunk_add_time = MS_PORT_GetTimeInMilli();
        }
    }
#endif

    XDEBUG_TRACE1_4("Data in OB, length = %lu, length_aux = %lu, m_bytes_waiting_dwr = %lu, m_bytes_wait_release = %lu",
        p_next_chunk->length, p_next_chunk->length_aux, m_bytes_waiting_dwr, m_bytes_wait_release);

    new_chunk_bytes = next_chunk_bytes - from;

    if (new_chunk_bytes > 0U)
    {
        /* generate max header possible. */
        if(m_header_fifo.GenerateHeader(new_chunk_bytes,
                      		        from,
				        &header) != MS_STATUS_OK)
        {
	    XDEBUG_ASSERT_ZERO("Generate header failed");
        }

        bytes_to_request = DESTINATION_HEADER_GET_TOTAL_BYTES(header);
        if ((release_data == XFALSE) && (bytes_to_request % data_atomic_unit) != 0)
        {
            /* If we have got all the data from the chunk input it should be aligned */
            /* It could be mis-aligned during a CancelReadNeeded if DWR not aligned  */
            if (bytes_to_request == (from + m_header_fifo.GetTotalNumOfBytes()))
            {
	        XDEBUG_ASSERT_ZERO("Data not aligned in hfifo");
                release_data = XTRUE;
            }        
            else    
            {
                /* Wait for some more data to come through the demux */
                XDEBUG_TRACE1_1("Misaligned wait for more data, header = %s", MSUTILS::HeaderToString(&header));
                memset(&header, 0, sizeof(DEST_CONTENT_HEADER));
            }
        }
        XDEBUG_TRACE1_1("Header = %s", MSUTILS::HeaderToString(&header));

    }    

    bytes_to_request = DESTINATION_HEADER_GET_TOTAL_BYTES(header);
    if (bytes_to_request > 0)
    {
        if (release_data)
        {
            SetFsmState(E_OUTPUTBUFF_FSM_STATE_WAIT_CHUNK_RELEASED);

            data_was_read_info.bytes_read = bytes_to_request;
            data_was_read_info.processing_done = XTRUE;

            m_bytes_waiting_dwr += bytes_to_request;

            ReleaseChunk(&data_was_read_info);
        }
        else
        {
            SetFsmState(E_OUTPUTBUFF_FSM_STATE_WAIT_DATA_WAS_READ);
            IssueReadNeeded(p_next_chunk, &header);
        }
    }
    else
    {
        SetFsmState(E_OUTPUTBUFF_FSM_STATE_IDLE);
        if (m_should_register_to_output_buff_event)
        {
            EVENTMGR::RegisterEventNfyFunc(OutputBufferEventHandler,
                                           m_output_buff_fd,
                                           MS_PORT_POLLPRI,
                                           m_dest_read_timeout,
                                           this,
                                           &m_output_buff_event_reg_handle);
        }
    }    
}


void DESCRAMBLER_FILTER::IssueReadNeeded(
    _in_ const NEXT_CHUNK_DATA_EX    *p_next_chunk_data)
{
    XDEBUG_DEFINE_FUNC_INFO("IssueReadNeeded");

    MS_ASSERT_ZERO("Method not supported");
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::IssueReadNeeded(_in_ const NEXT_CHUNK_DATA_EX *p_next_chunk_data,
                                         _in_ DEST_CONTENT_HEADER *p_header)
   
/*!<
  \Description: Issue a read needed request to destination
  \Parameters:
  \- p_next_chunk_data: Pointer to next chunk data
  \Temporal Properties: Asynchronous, Long
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IssueReadNeeded");
    
    DEST_PUSH_READ_NEEDED_INFO read_needed_info;
    XULONG offset = 0U;
    XULONG num_bytes = 0U;
    XULONG from = 0U;

    memset(&read_needed_info, 0, sizeof(read_needed_info));
    memcpy(&read_needed_info.header, p_header, sizeof(DEST_CONTENT_HEADER)); 

    num_bytes = DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header);
    from = (m_bytes_wait_release) + m_bytes_waiting_dwr;

    /* Initialise read needed with output buffer details */
    read_needed_info.header.p_src =
		m_mmaped_output_buffer.p_buffer +
		p_next_chunk_data->offset;
    read_needed_info.header.num_bytes = p_next_chunk_data->length;
    
    /* Initialise read needed aux with output buffer details */
    if(p_next_chunk_data->length_aux)
    {
        read_needed_info.header.p_src_aux = m_mmaped_output_buffer.p_buffer;
        read_needed_info.header.num_bytes_aux = p_next_chunk_data->length_aux;
    }
    else
    {
        read_needed_info.header.p_src_aux = NULL;
        read_needed_info.header.num_bytes_aux = 0U;
    }

    XDEBUG_TRACE1_4("Next chunk, buffer %p, offset = %lu, length = %lu, length_aux = %lu",
                        m_mmaped_output_buffer.p_buffer,
                        p_next_chunk_data->offset, 
                        p_next_chunk_data->length, 
                        p_next_chunk_data->length_aux);
        
    XDEBUG_TRACE1_3("num_bytes = %lu, m_bytes_wait_release = %lu, m_bytes_waiting_dwr = %lu,",
                        num_bytes,
                        m_bytes_wait_release,
                        m_bytes_waiting_dwr);

    XDEBUG_TRACE1_1("Before manipulation header = %s", MSUTILS::HeaderToString(&read_needed_info.header));

    /* adjust the p_src & p_aux according to m_bytes_waiting_dwr */
    if(read_needed_info.header.num_bytes > from )
    {
        /* offset in to the first chunk */
        /* advance the p_src to send */
        read_needed_info.header.p_src += from;
        read_needed_info.header.num_bytes -= from;
    }
    else
    {
        /* offset in to the second chunk */
        offset = from - read_needed_info.header.num_bytes;
            
        read_needed_info.header.p_src = m_mmaped_output_buffer.p_buffer + offset;
        read_needed_info.header.num_bytes = p_next_chunk_data->length_aux - offset;
        read_needed_info.header.p_src_aux = 0;
        read_needed_info.header.num_bytes_aux = 0;
    }

    /* Limit the number of bytes in both blocks to the header num bytes */  
    if (num_bytes > read_needed_info.header.num_bytes)
    {
        read_needed_info.header.num_bytes_aux = num_bytes - read_needed_info.header.num_bytes;
    }
    else
    {
        read_needed_info.header.num_bytes = num_bytes;
        read_needed_info.header.p_src_aux = 0;
        read_needed_info.header.num_bytes_aux = 0;
    }

    XDEBUG_TRACE1_1("After manipulation header = %s", MSUTILS::HeaderToString(&read_needed_info.header));

    MS_ASSERT(read_needed_info.header.num_bytes + read_needed_info.header.num_bytes_aux == 
              num_bytes);

    MS_ASSERT(m_dest_quantum_size > 0);
    MS_ASSERT((read_needed_info.header.num_bytes % m_dest_quantum_size) == 0);
    MS_ASSERT((read_needed_info.header.num_bytes_aux % m_dest_quantum_size) == 0);

    /* update the number of bytes we are expecting dwr on it */
    m_bytes_waiting_dwr += num_bytes;

    XDEBUG_TRACE1_6("Filter issued read needed request: num_bytes = %u, "
                    "p_src = %p, num_bytes_aux = %u, p_src_aux = %p"
                    "1st packet = (%ld, %lu)",
                    read_needed_info.header.num_bytes,
                    read_needed_info.header.p_src,
                    read_needed_info.header.num_bytes_aux,
                    read_needed_info.header.p_src_aux,
                    MSUTILS::XI64Hi(&read_needed_info.header.first_packet_number),
                    MSUTILS::XI64Low(&read_needed_info.header.first_packet_number));
    
    
    XDEBUG_TRACE1_2("Filter issued read needed request: %s, while m_bytes_waiting_dwr = %d",
                    MSUTILS::HeaderPointersToString(&read_needed_info.header),
                    m_bytes_waiting_dwr);

    /* issue read needed request to dest */
    m_p_attached_dest->ReadNeeded(this,
                                  &read_needed_info);
}



/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ReleaseChunk(
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO    *p_data_was_read_info)
/*!<
  \Description: Performs the ReleaseChunk after the
  E_FSM_EVENT_OB_DATA_WAS_READ event
  \Parameters:
  \- p_data_was_read_info: Pointer to the data was read info struct
  \Temporal Properties: Asynchronous, Long
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseChunk");
    /*
      total number of bytes to release before enforcing
      the packet size alignment limitation on demux
      output release chunk
    */
    XULONG bytes_need_release = 0U;

    MS_ASSERT(m_bytes_releasing == 0U);

    XDEBUG_TRACE1_3("Bytes read = %d with processing_done = %s, m_bytes_waiting_dwr = %d",
                    p_data_was_read_info->bytes_read,
                    XBOOL_TO_STRING(p_data_was_read_info->processing_done),
                    m_bytes_waiting_dwr);
    
    /* When cancelling RN drm_push appears to return an extra 188 bytes on the DWR */
    /* Need to understand why */
    MS_ASSERT(m_bytes_waiting_dwr >= p_data_was_read_info->bytes_read);
    bytes_need_release = MIN(m_bytes_waiting_dwr, p_data_was_read_info->bytes_read);

    XDEBUG_TRACE1_2("Before garbage bytes_need_release = %d "
                    "m_bytes_waiting_dwr = %lu ", bytes_need_release, 
                                                  m_bytes_waiting_dwr);

    m_bytes_waiting_dwr -= bytes_need_release;

    if(p_data_was_read_info->processing_done == XTRUE)
    {
        m_bytes_waiting_dwr = 0;
        XDEBUG_TRACE1_2("Processing done bytes_need_release = %d "
                        "m_bytes_waiting_dwr = %lu ", bytes_need_release, 
                                                  m_bytes_waiting_dwr);
    }

    bytes_need_release += m_bytes_wait_release;
    
    m_bytes_wait_release =
        bytes_need_release % m_packet_size;
    
    m_bytes_releasing =
        bytes_need_release - m_bytes_wait_release;
    
    XDEBUG_TRACE1_3("going to release chunk in size %lu, m_bytes_wait_release = %lu, m_bytes_waiting_dwr = %lu", 
                    m_bytes_releasing,
                    m_bytes_wait_release,
                    m_bytes_waiting_dwr);
    
#ifdef DESCRAMBLER_TRACK_DATA
    {
        XI64 temp_bytes_64;

        XI64SetLong(&temp_bytes_64, 0, m_bytes_releasing);

        XI64Add(&m_demux_ouput_total_bytes_64,
                &m_demux_ouput_total_bytes_64,
                &temp_bytes_64);

        XDEBUG_TRACE1_2("Total bytes released (%ld,%lu)",
                        MSUTILS::XI64Hi(&m_demux_ouput_total_bytes_64),
                        MSUTILS::XI64Low(&m_demux_ouput_total_bytes_64));

    }
#endif

    /* send the request to release chunk to CDI server */
    OutputBuffReleaseChunk(m_bytes_releasing);



#ifdef OUTPUTBUFF_PRINTOUTS
    m_last_release_chunk_time = MS_PORT_GetTimeInMilli();
    XDEBUG_TRACE1_2("Time from threshold crossed event to release"
                    " chunk is: %u milli seconds. "
                    "Current released chunk size is: %d bytes\n",
                    (m_last_release_chunk_time -
                     m_threshold_crossed_time),
                    m_bytes_releasing);
#endif

}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ChunkReleased(
    _in_ const NEXT_CHUNK_DATA_EX    *p_next_chunk)
/*!<
  \Description: Chunk has been released after the
  E_FSM_EVENT_OB_CHUNK_RELEASED event
  \Parameters:
  \- p_next chunk: Pointer to demux output buffer status received from CDI srvr.
  \Temporal Properties: Asynchronous, Long
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    DISPLAY_READ_EVENT          read_event;

    XDEBUG_DEFINE_FUNC_INFO("ChunkReleased");

    XDEBUG_TRACE1_1("m_bytes_releasing = %lu", m_bytes_releasing);

    MS_ASSERT(m_dest_quantum_size > 0);

    /* notify read FSM released bytes */
    read_event.type = E_DESCRAMBLER_READ_EV_RELEASED;
    read_event.status = MS_STATUS_OK;
    read_event.u.released_data = m_bytes_releasing;
    ReadFsm(read_event);

    if (m_bytes_releasing > 0U)
    {
        m_header_fifo.RemoveData(m_bytes_releasing, 0U);
        m_bytes_releasing = 0U;
    }
    
    /* Filter running: go back to waiting for POLLPRI events,
       unless the buffer meanwhile filled above threshold */
    CheckEnoughDataAndIssueReadNeeded(
	   p_next_chunk,
	   m_dest_quantum_size);
}

/*---------------------------------------------------------------------------*/
/* Job handlers                                                              */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XBOOL DESCRAMBLER_FILTER::HandleJobInternal(
	 uint32_t        job_id,
	 JOB_OPERATION   operation)
/*!<
  \Description: Handles the jobs for this filter
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleJobInternal");

    XBOOL was_handled = XTRUE;

    XDEBUG_TRACE1_0("");

    switch (job_id)
    {
        case MS_JOB_ID_RESOLVE_OUTPUT_DEVICES:
	    HandleResolveOutputDevicesJob(job_id, operation);
            break;
        case MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS:
	    HandleSetThresholdSubscribeEventsJob(job_id, operation);
            break;
        case MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK:
	    HandleDetermineBufSizeForPlaybackJob(job_id, operation);
            break;
        case MS_JOB_ID_RESOLVE_CHUNK_INPUT:
            HandleResolveChunkInputJob(job_id, operation);
            break;
        case MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT:
            HandleOpenAndConfigureChunkInputJob(job_id, operation);
	    break;
        case MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION:
            HandlePrepareChunkInputForInjectionJob(job_id, operation);
	    break;
        case MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS:
            HandleRegisterForChunkInputEventsJob(job_id, operation);
	    break;
	default:			
	    XDEBUG_ASSERT_ZERO("Unexpected job");
	    was_handled = XFALSE;
	    break;
    }

    return was_handled;
}

/*---------------------------------------------------------------------------*/
XULONG DESCRAMBLER_FILTER::CalculateBufferSize()
/*!<
  \Description: Calculates buffer size for the MS_JOB_ID_SET_BUFFER_SIZE job.
  \Dependencies: MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT  
  \Parameters:
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateBufferSize");

    XULONG buffer_size = 0U;
    XULONG buffer_size_mod = 0U;
    int lcm;

    /* TODO This should be the drm quantum size, 
       but job MS_JOB_ID_SET_DEST_REQUIREMENT_INFO not yet run so m_dest_quantum_size is not set */
    lcm = MSUTILS::Lcm(DISK_SECTOR_SIZE_4K, m_packet_size);

    /* CDI defines that the buffer size must be multiples of page size */
    lcm = MSUTILS::Lcm(lcm, MS_PORT_GetPageSize());

    /* Bug in bcom drivers that they report overflow if buffer filled completely
     * but not overflowing, and throw away a chunk
     */
    buffer_size = CalcBufSizeWithReserved() + 1;
    buffer_size_mod = buffer_size % lcm;

    buffer_size = buffer_size + (lcm - buffer_size_mod);

    m_mmaped_output_buffer.buffer_capacity = buffer_size;
    m_push_threshold = 0U;    

    XDEBUG_TRACE1_2("-MS_DEMUX_BUFFER- Demux output buffer size %d, threshold %d",
                    buffer_size, m_push_threshold);
    return buffer_size;
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::HandleResolveOutputDevicesJob(
	 uint32_t        job_id,
	 JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_OUTPUT_DEVICES job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be do).
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveOutputDevicesJob");

    MS_DEVICE_TYPE devs_to_resolve[] = { E_MS_DEV_TYPE_REMUX, E_MS_DEV_TYPE_DEMUX_OUTPUT};

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_OUTPUT_DEVICES);

    switch (operation)
    {
		
	case E_JOB_OPERATION_DO:
            /* Ask the device resolver to resolve the devices */
            XDEBUG_TRACE2_0("Requesting the device resolver to resolve the devices");
            DEVRESOLVER_ResolveDevice(m_p_item_running_jobs->GetXconnection(),
                              devs_to_resolve,
                              2,
                              this,
                              ResolveDevicesCallback);
	    break;
	case E_JOB_OPERATION_UNDO:
	    memset(m_mux_dev_name,
		   '\0',
		   NDS_MAX_DEV_LENGTH);
	    memset(m_output_buff_dev_name,
		   '\0',
		   NDS_MAX_DEV_LENGTH);
	    NotifyJobUndone(job_id); 
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::HandleDetermineBufSizeForPlaybackJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines the size of the buffer to be allocated (kernel space)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleDetermineBufSizeForPlaybackJob");

    MS_ASSERT(job_id == MS_JOB_ID_DETERMINE_BUF_SIZE_FOR_PLAYBACK);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    m_chunk_input_buffer_size = LocalDemuxInputBufferSize188;
            m_reserved_dest_chunk_size = ROUND_UP(DescramblerAlignmentBufferSize,
                                                  (int)MS_PORT_GetPageSize());
	    break;
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("This job does not support undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    NotifyJobDone(job_id, MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::HandleResolveChunkInputJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveChunkInputJob");
    MS_DEVICE_TYPE devs[] = { E_MS_DEV_TYPE_CHUNK_INPUT };

    MS_ASSERT(job_id == MS_JOB_ID_RESOLVE_CHUNK_INPUT);

    switch (operation)
    {
		
	case E_JOB_OPERATION_DO:
	    DEVRESOLVER_ResolveDevice(
		m_p_item_running_jobs->GetXconnection(),
		devs,
		1,
		this,
		ResolveChunkInputCallback);
	    break;
	case E_JOB_OPERATION_UNDO:
	    memset(m_demux_chunk_input_dev_name,
		   '\0',
		   NDS_MAX_DEV_LENGTH);
	    NotifyJobUndone(job_id); 
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::ResolveChunkInputCallback(void                  *p_user_data,
						      XCONNECTION            xconn,
						      RESOLVE_DEVICE_RESULT *p_results,
						      int                    num_results)
/*!<
  \Description:
  \Parameters:
  \-
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveChunkInputCallback");

    DESCRAMBLER_FILTER     *p_descrambler = (DESCRAMBLER_FILTER*)p_user_data;
    MS_STATUS           status = MS_STATUS_OK;

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_CHUNK_INPUT));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_CHUNK_INPUT))
    {
	XERR_RAISE(status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(status, p_results[0].resolve_status);
    }

    strncpy(p_descrambler->m_demux_chunk_input_dev_name, 
            p_results[0].dev_path, 
            NDS_MAX_DEV_LENGTH);

    MS_ASSERT(p_descrambler->m_demux_chunk_input_dev_name[NDS_MAX_DEV_LENGTH-1] == '\0');

    XDEBUG_TRACE2_1("Resolved demux chunk input is %s",
		    p_descrambler->m_demux_chunk_input_dev_name);

XDEBUG_EXIT_POINT:
    p_descrambler->NotifyJobDone(MS_JOB_ID_RESOLVE_CHUNK_INPUT, status);
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::HandlePrepareChunkInputForInjectionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_MMAP_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareChunkInputForInjectionJob");
    XLONG buffer_size;

    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* The buffer allocated for demux chunk input includes a reserved region,
	       not in use by previous filters, but only used internally here. */
	    buffer_size = CalcBufSizeWithReserved();

	    /* no SMP assume hard coded devices */
	    XDEBUG_TRACE2_0("Requesting CDIServer to mmap the chunk input");
	    CDISERVER_MmapChunkInput(
		m_chunk_input_fd,
		(int)buffer_size,
		m_is_get_device_instance_supported,
		MmapChunkInputCallback,
		this);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* The buffer allocated for demux chunk input includes a reserved region,
	       not in use by previous filters, but only used internally here. */
	    buffer_size = CalcBufSizeWithReserved();

	    /* close chunk input */
	    XDEBUG_TRACE2_0("Asking CDIServer to unmap the chunk input");
	    CDISERVER_UnmapChunkInput(
		m_chunk_input_fd,
		m_p_buffer,
		(int)buffer_size,
		UnmapChunkInputCallback,
		this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
XLONG DESCRAMBLER_FILTER::CalcBufSizeWithReserved()
/*!<
  \Description: Calculate the chunk input buffer size including the reserved
  \Parameters:
  \- p_this : Pointer to this display filter.
  \Returns: return the calculate buffer size
  \*---------------------------------------------------------------------------*/
{

    /* The buffer allocated for demux chunk input includes a reserved region,
       not in use by previous filters, but only used internally here. */
    return m_chunk_input_buffer_size +
           m_reserved_dest_chunk_size +
           ROUND_UP((m_max_chunks * m_reserved_chunk_size),
	            (int)MS_PORT_GetPageSize());
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::MmapChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MmapChunkInputCallback");

    DESCRAMBLER_FILTER  *p_descrambler = (DESCRAMBLER_FILTER*)p_data->p_user_data;
    ITEM_VARIABLE item_var;
    char *p_res_start_address = NULL;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_MMAPED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
 		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

	    p_descrambler->m_p_buffer =
		p_data->data.chunk_input_mmaped_data.mmaped_buffer_address;

	    MS_ASSERT(p_descrambler->m_p_buffer != 0);
            MS_ASSERT( ((uint32_t)(p_descrambler->m_p_buffer + p_descrambler->m_chunk_input_buffer_size) %
	                (uint32_t)p_descrambler->m_chunk_input_required_alignment) == 0);

            p_res_start_address = (char *)(p_descrambler->m_p_buffer +
	                                   p_descrambler->m_chunk_input_buffer_size);

	    XDEBUG_TRACE2_4("m_p_buffer = %p, "
                            "m_chunk_input_buffer_size = %lu, "
                            "m_reserved_dest_chunk_size = %lu, "
                            "m_reserved_chunk_size = %lu, ",
                            p_descrambler->m_p_buffer,
                            p_descrambler->m_chunk_input_buffer_size,
                            p_descrambler->m_reserved_dest_chunk_size,
                            p_descrambler->m_reserved_chunk_size);
                                                        
            /* Fill the reserved space with NULL packets.
             * This space will be used to align data into the chunk input with the dest filter
             * in the demux output.
             */
            MSUTILS::PadBufferWithNullPackets(
                p_res_start_address,                            /* buffer start */
	        DEMUX_PACKET_SIZE,                              /* packet size */
	        ROUND_DOWN(p_descrambler->m_reserved_dest_chunk_size,
	                   DEMUX_PACKET_SIZE),                  /* number of bytes to add */
                true);                                          /* do sync */

            /* Let item know about the size of the buffer, but not the reserved space.
             */
	    item_var.type = E_ITEM_VAR_TYPE_BUFFER;
	    item_var.u.buffer.address = (char*)p_descrambler->m_p_buffer;
	    item_var.u.buffer.size = p_descrambler->m_chunk_input_buffer_size;
	    p_descrambler->m_p_item_running_jobs->SetVariable(&item_var);
	    
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    p_descrambler->NotifyJobDone(MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION,
			     p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::UnmapChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UnmapChunkInputCallback");

    DESCRAMBLER_FILTER  *p_descrambler = (DESCRAMBLER_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {

        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_UNMAPED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
		/* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
	    }

	    XDEBUG_TRACE2_0("job is done");

	    p_descrambler->NotifyJobUndone(MS_JOB_ID_PREPARE_CHUNK_INPUT_FOR_INJECTION);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::HandleRegisterForChunkInputEventsJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterForChunkInputEventsJob");

    MS_ASSERT(job_id == MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* Make initial registration for demux input events */
	    if (m_chunk_input_fd != -1)
	    {
		EVENTMGR::RegisterEventNfyFunc(
		    DemuxEventHandler,
		    m_chunk_input_fd,
		    MS_PORT_POLLPRI,
		    -1,
		    this,
		    &m_demux_chunk_event_reg_handle);
		m_register_demux_input_events = XTRUE;
		NotifyJobDone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS,
					 MS_STATUS_OK);
	    }
	    else
	    {
		NotifyJobDone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS,
					 MS_STATUS_ERROR);
	    }
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* Mark we are waiting for unregister ack, in order to ignore
	       events if they arrive in this state, and to finish the job */
	    m_register_demux_input_events = XFALSE;

	    /* Send unregister request to the event manager (unless we're unregistered!) */
	    if (m_demux_chunk_event_reg_handle == 0)
	    {
		XDEBUG_WARN1_0("descrambler is already unregistered to demux events");
		NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_CHUNK_INPUT_EVENTS);
	    }
	    else
	    {
		EVENTMGR::UnregisterEventNfyFunc(m_demux_chunk_event_reg_handle);

		/* Mark we are unregistered */
		m_demux_chunk_event_reg_handle = 0;
	    }
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


void DESCRAMBLER_FILTER::OutputBuffReleaseChunk(XULONG bytes_to_release)
{
	 CDISERVER_DemuxOutputReleaseChunk(m_output_buff_fd,
									   bytes_to_release,
									   CDIServerCallback,
									   this);
}

XBOOL DESCRAMBLER_FILTER::IsDataDiscardedEvent(int events)
{
	 return XBOOLIFY(events & DEMUX_EVENT_DATA_DISCARDED);
}

XBOOL DESCRAMBLER_FILTER::IsHighThresholdCrossedEvent(int events)
{
	 return XBOOLIFY(events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED);
}
XBOOL DESCRAMBLER_FILTER::IsMetadataMonitorOverflow(int events)
{
	return XFALSE;
}

XBOOL DESCRAMBLER_FILTER::IsMetadataMonitorThresholdReached(int events)
{
	return XFALSE;
}

XBOOL DESCRAMBLER_FILTER::IsCdiOutputBufferStatus(CDISERVER_NFY_TYPE type)
{
	 return XBOOLIFY(type == E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_STATUS);
}

XBOOL DESCRAMBLER_FILTER::IsCdiOutputBufferChunkReleased(CDISERVER_NFY_TYPE type)
{
	 return XBOOLIFY(type == E_CDISERVER_NFY_TYPE_DEMUX_OUTPUT_CHUNK_RELEASED);
}

void DESCRAMBLER_FILTER::GetOutputBufferStatus(void)
{
	 CDISERVER_GetDemuxOutputStatus(m_output_buff_fd,
									CDIServerCallback,
									this);
}
void DESCRAMBLER_FILTER::CDIServerCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: CDI server callback function
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CDIServerCallback");

    DESCRAMBLER_FILTER  	*p_this = (DESCRAMBLER_FILTER *)p_data->p_user_data;
    NEXT_CHUNK_DATA_EX    	 next_chunk_data;

    XDEBUG_TRACE1_0("IN");

    if (p_this->IsCdiOutputBufferStatus(p_data->type))
    {
	
		XDEBUG_TRACE1_0("OUTPUT_BUFFER_STATUS");
	
		if(p_data->ms_status != MS_STATUS_OK)
		{
			MS_ASSERT_ZERO("Fail to query output buffer status "
						   "and events");
		}
	
        next_chunk_data.events =
			p_data->data.demux_output_status_data.events;
        next_chunk_data.offset =
			p_data->data.demux_output_status_data.offset;
        next_chunk_data.length =
			p_data->data.demux_output_status_data.length;
        next_chunk_data.length_aux =
			p_data->data.demux_output_status_data.length_aux;

	/* marking packet time stamp as not supported */
	XI64Set(&next_chunk_data.first_packet_time_stamp, &ms_minus_one64);
	XI64Set(&next_chunk_data.last_packet_time_stamp, &ms_minus_one64);
	
       /* The status is passed to the FSM and handled there,
		   according to state and_the started flag.
		   ITEM_FatalError is called there if necessary.
		*/
        p_this->HandleOutputBufferStatusAndEvents(
			p_data->ms_status,
			p_data->data.transcoder_status_data.events,
			&next_chunk_data);

	}
    else if (p_this->IsCdiOutputBufferChunkReleased(p_data->type))
    {
        XDEBUG_TRACE1_0(
			"OUTPUT_BUFFER_CHUNK_RELEASED");

        if(p_data->ms_status != MS_STATUS_OK)
        {
            MS_ASSERT_ZERO("Fail to release chunk from output buffer");
        }

        next_chunk_data.events =
			p_data->data.demux_output_status_data.events;
        next_chunk_data.offset =
			p_data->data.demux_output_status_data.offset;
        next_chunk_data.length =
			p_data->data.demux_output_status_data.length;
        next_chunk_data.length_aux =
			p_data->data.demux_output_status_data.length_aux;

        /* The status is passed to the FSM and handled there,
	       according to state and the _started flag.
	       ITEM_FatalError is called there if necessary.
		*/
        p_this->HandleChunkReleased(
			p_data->ms_status,
			p_data->data.transcoder_chunk_released_data.events,
			&next_chunk_data);
    }
    else
    {
		
        MS_ASSERT_ZERO("Invalid notification type from CDI Server");
    }
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::HandleDevicesResolved(
	 RESOLVE_DEVICE_RESULT *p_results,
	 int                    num_results)
/*!<
  \Description:
  \Parameters:
  \-
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDevicesResolved");

    MS_STATUS         status = MS_STATUS_OK;
    int               i;
    XBOOL             resolved_remux = XFALSE;
    XBOOL             resolved_output = XFALSE;

    MS_ASSERT(num_results == 2);

    for (i=0 ; i<num_results ; ++i)
    {
	if (p_results[i].resolve_status != MS_STATUS_OK)
	{
	    XERR_RAISE(status, p_results[i].resolve_status);
	}

	switch (p_results[i].dev_type)
	{
	    case E_MS_DEV_TYPE_REMUX:
                strncpy(m_mux_dev_name, 
                        p_results[i].dev_path, 
                        NDS_MAX_DEV_LENGTH);
                MS_ASSERT(m_mux_dev_name[NDS_MAX_DEV_LENGTH-1] == '\0');

		resolved_remux = XTRUE;
		XDEBUG_TRACE1_1("Resolved remux/muxer is %s",
						   m_mux_dev_name);
		break;
	    case E_MS_DEV_TYPE_DEMUX_OUTPUT:
                strncpy(m_output_buff_dev_name, 
                        p_results[i].dev_path, 
                        NDS_MAX_DEV_LENGTH);
                MS_ASSERT(m_output_buff_dev_name[NDS_MAX_DEV_LENGTH-1] == '\0');
                resolved_output = XTRUE;
	        XDEBUG_TRACE1_1("Resolved demux output is %s",
						   m_output_buff_dev_name);
		break;

	    case E_MS_DEV_TYPE_MUXER:
	    case E_MS_DEV_TYPE_TRANSCODER:
	    case E_MS_DEV_TYPE_CHUNK_INPUT:
	    case E_MS_DEV_TYPE_VIDEO_DECODER:
	    case E_MS_DEV_TYPE_AUDIO_DECODER:
	    case E_MS_DEV_TYPE_VIDEO_ENCODER:
	    case E_MS_DEV_TYPE_AUDIO_ENCODER:
	    case E_MS_DEV_TYPE_CLOCK_SYNC:
	    case E_MS_DEV_TYPE_IP_FRONTEND:
	    case E_MS_DEV_TYPE_IP_DGREADER:
	    case E_MS_DEV_TYPE_GPDMA:
	    case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	    case E_MS_DEV_TYPE_CMD:
	    case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	    case E_MS_DEV_TYPE_IPTV_INPUT:
	        MS_ASSERT_ZERO("Did not expect to resolve this device");
		XERR_RAISE(status, MS_STATUS_ERROR);
		break;
		
	    case E_MS_DEV_TYPE_INVALID:
	    case E_MS_DEV_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid dev type");
		XERR_RAISE(status, MS_STATUS_ERROR);
		break;
	}
    }
    
    if (!resolved_remux || !resolved_output)
    {
        MS_ASSERT_ZERO("Did not resolve all the required devices");
	XERR_RAISE(status, MS_STATUS_ERROR);
    }
    
    
XDEBUG_EXIT_POINT:    
    NotifyJobDone(MS_JOB_ID_RESOLVE_OUTPUT_DEVICES,status);
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::HandleSetThresholdSubscribeEventsJob(uint32_t job_id,
														JOB_OPERATION operation)
/*!<
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetThresholdSubscribeEventsJob");
    MS_ASSERT(job_id == MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS);
    switch (operation)
	{
	case E_JOB_OPERATION_DO:
		CDISERVER_OutputSetThresholdAndSubEvents(
			E_MS_DEV_TYPE_DEMUX_OUTPUT,
			m_output_buff_fd,
			m_push_threshold,
			DEMUX_EVENT_DATA_DISCARDED,
			OutputSetThresholdSubscribeEventsCallback,
			this);
		break;
	case E_JOB_OPERATION_UNDO:
		/* No operation is required for UNDO, but it is still need to be called - in order 
		   to update the ref-count of this job */
		NotifyJobUndone(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS);
		break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
		MS_ASSERT_ZERO("Invalid operatino");
		break;
    }
}



/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::OutputSetThresholdSubscribeEventsCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the threshold has been set
  and events have been subscribed
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC_INFO_STATIC("OutputSetThresholdSubscribeEventsCallback");

	 DESCRAMBLER_FILTER *p_descrambler = (DESCRAMBLER_FILTER *)p_data->p_user_data;

	 XDEBUG_TRACE3_0("IN");

	 MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_THRESHOLD_SET);

	 if (p_data->ms_status != MS_STATUS_OK)
	 {
		  MS_ASSERT_ZERO("Failed to to set threshold and subscribe events");
	 }
	 p_descrambler->NotifyJobDone(MS_JOB_ID_OUTPUT_SET_THRESHOLD_SUBSCRIBE_EVENTS,
							p_data->ms_status);
}

/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::StartRemuxCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: callback from the cdi server when the start remux request
  is complete.
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("StartRemuxCallback");

    DESCRAMBLER_FILTER      *p_remux = (DESCRAMBLER_FILTER *)p_data->p_user_data;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_STARTED);

    if (p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to start remux");
    }
    p_remux->NotifyJobDone(MS_JOB_ID_START_OUTPUT, p_data->ms_status);
}


/*---------------------------------------------------------------------------*/
void DESCRAMBLER_FILTER::StopOutputDevicesCallbackHandler(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server when the remux stop request
  is complete
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StopOutputDevicesCallback");

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_OUTPUT_STOPPED);

    XDEBUG_TRACE3_0("E_CDISERVER_NFY_TYPE_OUTPUT_STOPPED");

    if(p_data->ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("failed to stop remux");
    }
    else
    {
        XDEBUG_TRACE1_1("remux has stopped, fd = %d", m_mux_fd);
    }

    NotifyJobUndone(MS_JOB_ID_START_OUTPUT);
}


/** 
 * @brief notify that job is undone.
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DESCRAMBLER_FILTER::NotifyOutputBufferEventsJobUndone(void)
{
    NotifyJobUndone(MS_JOB_ID_REGISTER_FOR_OUTPUT_EVENTS);
}


/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

void DESCRAMBLER_FILTER::PrintReservedBitmask(_in_ uint32_t chunks_bitmask,
						 _in_ uint32_t bitmask_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrintReservedBitmask");
    uint32_t base = 1;
    uint32_t counter;
    char mask_in_string[50]= {'\0'} ;
    char temp_string[5] = {'\0'};

    base <<= bitmask_size ;
    XDEBUG_TRACE1_0("reserved chunks bitmask is ");
    XDEBUG_TRACE1_0("-----------------------");
    for(counter=0 ; counter < bitmask_size ; ++counter)
    {
	sprintf(temp_string ,"%d-" , ( base & chunks_bitmask) ? 1 : 0);
	strcat(mask_in_string , temp_string ) ;
	base >>=1 ;
    }
    XDEBUG_TRACE1_1("%s " ,mask_in_string);
    XDEBUG_TRACE1_0("-----------------------");

}

/*---------------------------------------------------------------------------*/
const char *DESCRAMBLER_FILTER::DisplayStateToString(
    _in_ DESCRAMBLER_STATE display_state)
/*!<
  \Description: translate state enum value to its name string
  \Parameters:
  \- display_state
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayStateToString");

    switch (display_state)
    {
	case E_DESCRAMBLER_ST_INVALID:
	    return "E_DESCRAMBLER_ST_INVALID";
	case E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY:
	    return "E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY";
	case E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q:
	    return "E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q";
	case E_DESCRAMBLER_ST_Q_FULL:
	    return "E_DESCRAMBLER_ST_Q_FULL";
	case E_DESCRAMBLER_ST_EMPTYING_Q:
	    return "E_DESCRAMBLER_ST_EMPTYING_Q";
	case E_DESCRAMBLER_ST_ERROR:
	    return "E_DESCRAMBLER_ST_ERROR";
	case E_DESCRAMBLER_ST_LAST:
	    return "E_DESCRAMBLER_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid DESCRAMBLER_STATE to print");
    return "Illegal DESCRAMBLER_STATE";
}

/*---------------------------------------------------------------------------*/
const char *DESCRAMBLER_FILTER::DisplayReadEventTypeToString(
    _in_ DISPLAY_READ_EVENT_TYPE display_read_event_type)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- display_read_event_type
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DisplayReadEventTypeToString");

    switch (display_read_event_type)
    {
	case E_DESCRAMBLER_READ_EV_INVALID:
	    return "E_DESCRAMBLER_READ_EV_INVALID";
	case E_DESCRAMBLER_READ_EV_READ:
	    return "E_DESCRAMBLER_READ_EV_READ";
	case E_DESCRAMBLER_READ_EV_ADD_CHUNK_FAILED:
	    return "E_DESCRAMBLER_READ_EV_ADD_CHUNK_FAILED";
	case E_DESCRAMBLER_READ_EV_COMPLETED:
	    return "E_DESCRAMBLER_READ_EV_COMPLETED";
        case E_DESCRAMBLER_READ_EV_RELEASED:
	    return "E_DESCRAMBLER_READ_EV_RELEASED";
	case E_DESCRAMBLER_READ_EV_CANCEL_READ:
	    return "E_DESCRAMBLER_READ_EV_CANCEL_READ";
	case E_DESCRAMBLER_READ_EV_Q_EMPTY:
	    return "E_DESCRAMBLER_READ_EV_Q_EMPTY";
	case E_DESCRAMBLER_READ_EV_EMPTY_BUFFERS_COMMAND:
	    return "E_DESCRAMBLER_READ_EV_EMPTY_BUFFERS_COMMAND";
	case E_DESCRAMBLER_READ_EV_LAST:
	    return "E_DESCRAMBLER_READ_EV_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISPLAY_READ_EVENT_TYPE to print");
    return "Illegal DISPLAY_READ_EVENT_TYPE";
}


#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


