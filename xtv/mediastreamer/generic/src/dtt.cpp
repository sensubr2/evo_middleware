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

/** @addtogroup dtt dtt
 * @{
 */
/**
 * 
 * @file   dtt.cpp
 * @author Haggai Maron
 * @date   Sun Dec 25 11:46:10 2011
 * 
 * @brief  Implementation of dtt filter
 * 
 * 
 */
/*****************************************************************************\
\Include files    
\*****************************************************************************/
/* system include files */
#include "dtt.hpp"
extern "C" 
{
#include <string.h>
#include <stdlib.h>
/* project include files */
#include "graphs.h"
#include "ms_types.h"
#include "ms_xdebug.h"
#include "thread_pool.h"
#include "demuxcommon.h"
#include "config_mgr.h"
}; 
#include "event_mgr.hpp"
#include "item.hpp"
#include "memory_mgr.hpp"  /* for memory allocation */
#include "ms_common.hpp" /* for StatusToString  */

using namespace MSCPP;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DTT_FILE_ID, "DTT_FILTER");


/*****************************************************************************\
\Definitions    
\*****************************************************************************/

/* #define MS_DTT_EXTRA_DEBUG     */

#define MS_DTT_MAX_CHUNK_LIST_ID (65536)
#define MS_DTT_DEMUX_PACKET_SIZE (188)
#define MS_DTT_INVALID_CHUNK_ID (0xFFFFFFFF)
#define MS_DTT_MAX_CHUNKLISTS_IN_Q (MS_DTT_CHUNKLIST_QUEUE_SIZE -1) /*maximum number of chunks that can be at once in the Q  */

/* calculates the next index according to array size  */
#define MS_DTT_INCREMENT_INDEX_IN_Q(index)\
    ((index+1)%(MS_DTT_CHUNKLIST_QUEUE_SIZE))
/*calculate the number of elemntes between first and last according to the array size  */
#define MS_DTT_CALCULATE_DIFFERENCE_IN_Q(last,first)			\
    ((first<=last)?(last-first):(last-first+MS_DTT_CHUNKLIST_QUEUE_SIZE))
/*
  info we pass to threadpool thread for egistering for dtt callbacks
*/
struct REGISTER_FOR_CALLBACKS_INFO
{
    XCONNECTION  xcon;
    char 	*p_buffer;
};
/*
  info we get from the thread pool after registering for dt callbacks
*/
struct REGISTER_DONE_INFO
{
    MS_STATUS status;
    uint32_t  max_jitter;
};
/*
  info we get from the thread pool thread after asking for the buffersize
*/
struct BUFFER_SIZE_INFO
{
    MS_STATUS status;
    uint32_t buffer_size;
};
/*
  info we pas to the thread pool thread for notifying transfer complete
*/
struct NOTIFY_TRANSFER_COMPLETE_INFO
{
    XCONNECTION xcon;
    uint32_t 	chunk_list_ids[MS_DTT_CHUNKLIST_QUEUE_SIZE];
    uint32_t 	num_chunklists;
    bool 	should_return_to_event_mgr;
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XLONG 				DTT_FILTER::m_s_DemuxInputBufferMaxQueueSize;
DTT_FILTER::DTT_XCON_INFO 	DTT_FILTER::m_s_dtt_xcon_info;
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
void DTT_FILTER::AttachFilter(_in_ ITEM                 	*p_item,
				 _in_ ATTACH_FILTER_TYPE   	 type,
				 _in_ void                 	*p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_ASSERT_ZERO("DTT is a one filter chain");
    return;
}

void DTT_FILTER::DetachFilter(_in_ ITEM                 		*p_item,
				 _in_ ATTACH_FILTER_TYPE   	 type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");
    MS_ASSERT_ZERO("DTT is a one filter chain");
    return;
}
	
MS_FILTER *DTT_FILTER::GetSource(_in_ ITEM       *p_item)
{
    return (MSCPP::MS_FILTER *)XNULL;
}

MS_FILTER *DTT_FILTER::GetDest(_in_ ITEM         *p_item)
{
    return (MSCPP::MS_FILTER *)XNULL;
}


MS_STATUS DTT_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    
    MS_STATUS ms_status;
    
    XDEBUG_TRACE1_0("IN");
    /*init the dtt filter to xcon translation array*/
    memset(&m_s_dtt_xcon_info,0,sizeof(m_s_dtt_xcon_info));
    /* Load DemuxInputBufferMaxQueueSize */
    ms_status = CONFIG_MGR_GetValueSignedInt32("DemuxInputBufferMaxQueueSize",
					    &m_s_DemuxInputBufferMaxQueueSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("DemuxInputBufferMaxQueueSize=%d",
		    m_s_DemuxInputBufferMaxQueueSize);
    /*register job handlers */
    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_GET_DTT_BUFFER_SIZE,
				  E_MS_FILTER_TYPE_DTT,
				  HandleGetDTTBufferSizeJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_REGISTER_FOR_DTT_CALLBACKS,
				  E_MS_FILTER_TYPE_DTT,
				  HandleRegisterForDTTCallbacksJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_START_DTT_FILTER,
				  E_MS_FILTER_TYPE_DTT,
				  HandleStartDTTJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_STOP_DTT_FILTER,
				  E_MS_FILTER_TYPE_DTT,
				  HandleStopDTTJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_DTT_PREPARE_CHUNK_INPUT_FOR_INJECTION,
				  E_MS_FILTER_TYPE_DTT,
				  HandlePrepareChunkInputForInjectionJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_DTT_REGISTER_FOR_CHUNK_INPUT_EVENTS, 
				  E_MS_FILTER_TYPE_DTT,
				  HandleRegisterForChunkInputEventsJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_DTT_OPEN_AND_CONFIGURE_CHUNK_INPUT, 
				  E_MS_FILTER_TYPE_DTT,
				  HandleOpenAndConfigureChunkInputJob);
    
    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_DTT_RESOLVE_CHUNK_INPUT, 
				  E_MS_FILTER_TYPE_DTT,
				  HandleResolveChunkInputJob);
    
    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_DTT_FLUSH_CHUNK_INPUT_QUEUE, 
				   E_MS_FILTER_TYPE_DTT,
				   HandleFlushChunkInputQueueJob);
    
    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_DTT_NOTIFY_TRANSFER_COMPLETE_ON_ALL_CHUNKLISTS, 
				  E_MS_FILTER_TYPE_DTT,
				  HandleNotifyTransferCompleteOnAllChunklists);
    
#ifdef MS_DTT_TEST
 
    /* video decoder related jobs */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_VIDEO_DECODER,
				   E_MS_FILTER_TYPE_DTT,
				   DISPLAY_FILTER::HandleJob);
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_VIDEO_DECODER,
				   E_MS_FILTER_TYPE_DTT,
				   DISPLAY_FILTER::HandleJob);
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_VIDEO_ES_FILTER,
				   E_MS_FILTER_TYPE_DTT,
				   DISPLAY_FILTER::HandleJob);
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_UPDATE_TPID_MONITORING,
				   E_MS_FILTER_TYPE_DTT,
				  DISPLAY_FILTER::HandleJob);
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_VIDEO_DECODER,
				   E_MS_FILTER_TYPE_DTT,
				   DISPLAY_FILTER::HandleJob);
    
    /* audio decoder related jobs */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_RESOLVE_AUDIO_DECODER,
				   E_MS_FILTER_TYPE_DTT,
				   DISPLAY_FILTER::HandleJob);
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_AUDIO_DECODER,
				   E_MS_FILTER_TYPE_DTT,
				   DISPLAY_FILTER::HandleJob);
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_AUDIO_ES_FILTER,
				   E_MS_FILTER_TYPE_DTT,
				   DISPLAY_FILTER::HandleJob);
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_START_AUDIO_DECODER,
				   E_MS_FILTER_TYPE_DTT,
				   DISPLAY_FILTER::HandleJob);
    #endif
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

void DTT_FILTER::Term(void)
{
    /*Do nothing */
}

MS_STATUS DTT_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}
/** 
 * @brief construct a DTT filter
 * @pre 
 * 
 * @param p_item the item of this DTT xcon
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
DTT_FILTER::DTT_FILTER(_in_ ITEM *p_item) :
#ifdef MS_DTT_TEST
    DISPLAY_FILTER(p_item)     
#else
    MS_FILTER(p_item)
#endif
{
    XDEBUG_DEFINE_FUNC_INFO("DTT_FILTER");
    XDEBUG_TRACE1_1("IN, got p_item = 0x%x",p_item);
    /*filter's members  */
    m_type 			     = E_MS_FILTER_TYPE_DTT;
    /* dtt filter logic  */
    m_p_item 			     = p_item;
    m_state 			     = E_DTT_FSM_STATE_TYPE_STOPPED;
    m_first_in_q 		     = 0;
    m_first_not_pushed_in_q 	     = 0;
    m_first_free_slot_in_q 	     = 0;
    m_next_ms_chunklist_id 	     = 0u;
    m_last_completed_chunk_id 	     = MS_DTT_INVALID_CHUNK_ID;
    memset(m_chunklist_q,0,sizeof(m_chunklist_q));
    /* clock sync  */
    m_dtt_jitter 		     = 0;
    /* chunk input  */
    m_p_buffer 			     = NULL;
    m_buffer_size 		     = 0;
    m_chunk_input_fd 		     = -1;
    m_register_demux_input_events    = true;
    m_max_chunks_in_chunk_input_q 		     = 0;
    m_chunk_input_required_alignment = 0;
    memset(m_demux_chunk_input_dev_name,0,NDS_MAX_DEV_LENGTH);
    
}
/** 
 * @brief destruct a DTT filter
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
DTT_FILTER::~DTT_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("~DTT_FILTER");
    XDEBUG_TRACE1_0("IN");
}
/** 
 * @brief cahnges a state in the DTT fsm
 * @pre 
 * 
 * @param new_state the new state
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::SetFsmState(_in_ DTT_FSM_STATE_TYPE    new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");
    XDEBUG_TRACE1_2(
	"Changing DTT FSM state: "
	"from old state = %s to new state = %s",
	DTTStateToString(m_state),
	DTTStateToString(new_state));

    m_state = new_state;
    
}
/** 
 * @brief implements the DTT fsm
 * @pre 
 * 
 * @param p_event the new event we received
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::Fsm(_in_ DTT_FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");
    
    XDEBUG_TRACE1_3("DTTSRC %#x in FSM state = %s received event = %s",
		    this,
		    DTTStateToString(m_state),
		    DTTEventToString(p_event->type));
    /* sanity checks */
    MS_ASSERT((m_state > E_DTT_FSM_STATE_TYPE_INVALID) &&
	      (m_state < E_DTT_FSM_STATE_TYPE_LAST));
    
    MS_ASSERT((p_event->type > E_DTT_FSM_EVENT_TYPE_INVALID) &&
	      (p_event->type < E_DTT_FSM_EVENT_TYPE_LAST));

    PrintDttQ();
    
    switch(p_event->type)
    {
	
	case E_DTT_FSM_EVENT_TYPE_DATA_READY:
	    HandleDTTEventDataReady(p_event->u.p_data_ready_info);
	    break;
	case E_DTT_FSM_EVENT_TYPE_CHUNK_COMPLETE:
	    HandleDTTEventChunkComplete(p_event->u.p_chunk_complete_info);
	    break;
	case E_DTT_FSM_EVENT_TYPE_STOP:
	    HandleDTTEventStop();
	    break;
	case E_DTT_FSM_EVENT_TYPE_START:
	    HandleDTTEventStart();
	    break;
	case E_DTT_FSM_EVENT_TYPE_FATAL_ERROR:
	    HandleDTTEventFatalError(p_event->status);
	    break;
	case E_DTT_FSM_EVENT_TYPE_INVALID:
	case E_DTT_FSM_EVENT_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("invalid event");
	    break;
    }
}


/** 
 * @brief handles the Fatal error event
 * @pre 
 * 
 * @param status the error status
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleDTTEventFatalError(MS_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDTTEventFatalError");
    
    XDEBUG_TRACE1_0("IN");
    
    switch(m_state)
    {
	case E_DTT_FSM_STATE_TYPE_STARTED:
	case E_DTT_FSM_STATE_TYPE_STOPPED:
	    SetFsmState(E_DTT_FSM_STATE_TYPE_ERROR);
	    m_p_item->FatalError(status);
	    break;
	case E_DTT_FSM_STATE_TYPE_ERROR:
	    XDEBUG_TRACE1_0("got Fatal error in error state - ignoring");
	    break;
	case E_DTT_FSM_STATE_TYPE_INVALID:
	case E_DTT_FSM_STATE_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("invalid state");
	    break;
    }
    
}


/** 
 * @brief handles the data ready event
 * @pre 
 * 
 * @param p_data_ready_info info of the data ready event
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleDTTEventDataReady(_in_ const DATA_READY_INFO *p_data_ready_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDTTEventDataReady");
    
    XDEBUG_TRACE3_0("IN");
    
    switch(m_state)
    {
	case E_DTT_FSM_STATE_TYPE_STARTED:
	    ProcessDataReady(p_data_ready_info);
	    PushChunkListsToChunkInputIfPossible();
	    break;
	case E_DTT_FSM_STATE_TYPE_ERROR:
	case E_DTT_FSM_STATE_TYPE_STOPPED:
	    /*Ignore - we can get this event due to race condition */
	    XDEBUG_TRACE1_0("Ignoring data ready event");
	    break;
	case E_DTT_FSM_STATE_TYPE_INVALID:
	case E_DTT_FSM_STATE_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("invalid state");
	    break;
    }
    
}

/** 
 * @brief handles the chunk complete event
 * @pre 
 * 
 * @param p_chunk_complete_info info about the chunk complete event
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleDTTEventChunkComplete(_in_ const CHUNK_COMPLETE_INFO *p_chunk_complete_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDTTEventChunkComplete");
    
    XDEBUG_TRACE3_0("");
    
    switch(m_state)
    {
	case E_DTT_FSM_STATE_TYPE_STARTED:
	    /*  */
	    ProcessChunkComplete(p_chunk_complete_info);
	    PushChunkListsToChunkInputIfPossible();
	    break;
	case E_DTT_FSM_STATE_TYPE_ERROR:
	case E_DTT_FSM_STATE_TYPE_STOPPED:
	    XDEBUG_TRACE1_0("Ignoring chunk completed event");
	    /*Ignore - we can get this event due to race condition */
	    break;
	case E_DTT_FSM_STATE_TYPE_INVALID:
	case E_DTT_FSM_STATE_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("invalid state");
	    break;
    }
    
}
/** 
 * @brief handle the DTT dtop event
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleDTTEventStop()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDTTEventStop");
    
    XDEBUG_TRACE3_0("");
    
    switch(m_state)
    {
	case E_DTT_FSM_STATE_TYPE_ERROR:
	case E_DTT_FSM_STATE_TYPE_STARTED:
	    SetFsmState(E_DTT_FSM_STATE_TYPE_STOPPED);
	    break;    
	case E_DTT_FSM_STATE_TYPE_STOPPED:
	case E_DTT_FSM_STATE_TYPE_INVALID:
	case E_DTT_FSM_STATE_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("invalid state");
	    break;
    }
    
}
/** 
 * @brief handles the DTT dtart event
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleDTTEventStart()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDTTEventStart");
    
    XDEBUG_TRACE3_0("");
    
    switch(m_state)
    {
	case E_DTT_FSM_STATE_TYPE_STARTED:
	case E_DTT_FSM_STATE_TYPE_ERROR:
	    XDEBUG_ASSERT_ZERO("invalid state");
	    break;
	case E_DTT_FSM_STATE_TYPE_STOPPED:
	    SetFsmState(E_DTT_FSM_STATE_TYPE_STARTED);
	    break;
	case E_DTT_FSM_STATE_TYPE_INVALID:
	case E_DTT_FSM_STATE_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("invalid state");
	    break;
    }
}

/** 
 * @brief updates the filter and does all the actions needed when receiving a new chunk completed event
 * @pre 
 * 
 * @param p_chunk_complete_info info about the last completed chunk
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::ProcessChunkComplete(_in_ const CHUNK_COMPLETE_INFO *p_chunk_complete_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessChunkComplete");
    
    int 				i 		     	   = m_first_in_q;
    uint32_t 				last_complete_chunklist_id = (p_chunk_complete_info->last_completed_chunk_id)>>16u;
    uint32_t    			num_chunklists_to_release  = 0;
    NOTIFY_TRANSFER_COMPLETE_INFO 	transfer_complete_info;
    
    XDEBUG_TRACE1_2("last completed chunk is 0x%x, converting to ms_chunklist id = %lu",
		    p_chunk_complete_info->last_completed_chunk_id,
		    last_complete_chunklist_id);
    /*
      if we get the same chunk id for the second time we dont have to do nothing
      ont the first time the m_last_completed_chunk_id si initialized to invalid chunklist id so 
      it works
     */
    if(m_last_completed_chunk_id != p_chunk_complete_info->last_completed_chunk_id)
    {
	m_last_completed_chunk_id = p_chunk_complete_info->last_completed_chunk_id;
	/*we want to notify transfer complete on all the chunks that came before the chunklist that holds this chunk */
	XDEBUG_TRACE3_1("Searching for chunk list with ms_chunklist_id %lu in the chunklist Q",last_complete_chunklist_id);
	/*init the array */
	memset(&transfer_complete_info,0,sizeof(transfer_complete_info));
	
	/*go over the Q from the first chunk to the chunk that corresponds to the chunklist we got and add to array*/
	while(m_chunklist_q[i].ms_chunklist_id != last_complete_chunklist_id)
	{
	    RemoveChunklistFromQueue(&m_chunklist_q[i], &transfer_complete_info.chunk_list_ids[num_chunklists_to_release]);
	    ++num_chunklists_to_release;
	    /*increment index  */
	    i = MS_DTT_INCREMENT_INDEX_IN_Q(i);
	}
	
	/*
	  now i points to the chunklist that contains the last completed chunk 
	  and we can check if this chunk is the last in this chunk list.
	*/
	XDEBUG_TRACE3_0("arrived to the chunk descriptor that corresponds to the last completed chunk - checking if it cn be released");
	if(m_chunklist_q[i].chunks[m_chunklist_q[i].num_chunks-1].chunkID == 
	   p_chunk_complete_info->last_completed_chunk_id)
	{
	    RemoveChunklistFromQueue(&m_chunklist_q[i], &transfer_complete_info.chunk_list_ids[num_chunklists_to_release]);
	    ++num_chunklists_to_release;
	}
	/* ask thread pool to notify transfer complete on this chunk list   */
	if(num_chunklists_to_release != 0)
	{   
	    XDEBUG_TRACE3_0("Calling thread pool to Notify transfer complete");
	    transfer_complete_info.xcon = m_p_item->GetXconnection();
	    transfer_complete_info.num_chunklists = num_chunklists_to_release;
	    transfer_complete_info.should_return_to_event_mgr = false;
	    THREAD_POOL_SwitchToThread(thread_pool_ctx_NotitifyTransferComplete,
				       E_THREAD_POOL_TYPE_GENERAL_POOL,
				       this, /* user data */
				       (void*)&transfer_complete_info,
				       sizeof(transfer_complete_info),
				       DTTOperationToString(E_DTT_OPERATION_NOTIFY_TRANSFER_COMPLETE));
	}
    }
    else /* we already received this chunk id from chunk input ot this is the first chunk  */
    {
	XDEBUG_TRACE1_0("Got the same chunk id - ignoring.");
    }
}
/** 
 * @brief removes a chunklist from the Q and updates filter data members
 * @pre 
 * 
 * @param i the index of the chunklist to remove
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::RemoveChunklistFromQueue(_in_ CHUNKLIST_QUEUE_ENTRY* p_chunklist_entry,
					      _out_ uint32_t* p_chunklist_id)
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveChunklistFromQueue");
    
    *p_chunklist_id = p_chunklist_entry->dtt_chunklist_id;
    
    XDEBUG_TRACE2_2("about to remove chunklist with ms chunklist id=%lu ,dtt_chunk_list_id=%lu, from the Q",
		    p_chunklist_entry->ms_chunklist_id,
		    p_chunklist_entry->dtt_chunklist_id);
    
    /* delete the entry in the Q */
    memset(p_chunklist_entry,0,sizeof(CHUNKLIST_QUEUE_ENTRY));
    /*update filter members */
    m_first_in_q = MS_DTT_INCREMENT_INDEX_IN_Q(m_first_in_q);
}
/** 
 * @brief pushes all possible chunklists 
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::PushChunkListsToChunkInputIfPossible()
{
    XDEBUG_DEFINE_FUNC_INFO("PushChunkListsToChunkInputIfPossible");
    
    XDEBUG_TRACE3_0("");
    
    while(CanPushData())
    {
	XDEBUG_TRACE1_3("about to add chunklist with dtt id=%lu, ms id=%lu, from slot=%d",
			m_chunklist_q[m_first_not_pushed_in_q].dtt_chunklist_id,
			m_chunklist_q[m_first_not_pushed_in_q].ms_chunklist_id,
			m_first_not_pushed_in_q);
	/*sanity check  */
	MS_ASSERT(m_chunklist_q[m_first_not_pushed_in_q].was_already_pushed == false);
	/*ask cdi server to add the chunklist to the chunk input Q  */
	CDISERVER_AddChunkListToChunkInput(m_chunk_input_fd,
					   m_chunklist_q[m_first_not_pushed_in_q].ms_chunklist_id,
					   m_chunklist_q[m_first_not_pushed_in_q].num_chunks,
					   m_chunklist_q[m_first_not_pushed_in_q].chunks,
					   AddingChunkListCompleteCallback,
					   this);	
	m_chunklist_q[m_first_not_pushed_in_q].was_already_pushed = true;
	/*increment index  */
	m_first_not_pushed_in_q = MS_DTT_INCREMENT_INDEX_IN_Q(m_first_not_pushed_in_q); 
    }
}
/** 
 * @brief callback for CDI server for adding a chunk to the chunk input Q
 * @pre 
 * 
 * @param p_data 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::AddingChunkListCompleteCallback(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddChunkToChunkInputCallback");

    DTT_FILTER *p_this = (DTT_FILTER*)p_data->p_user_data;
    DTT_FSM_EVENT event;
    
    memset(&event,0,sizeof(event));

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_LIST_ADDED_TO_CHUNK_INPUT:
	    /* make sure CDI did not return error status. Report otherwise. */
	    if (p_data->ms_status != MS_STATUS_OK)
	    {
                MS_ASSERT_ZERO("Error from CDIServer on adding chunkList to Q");
		event.type = E_DTT_FSM_EVENT_TYPE_FATAL_ERROR;
		event.status = p_data->ms_status;
		p_this->Fsm(&event);		    
	    }
	    break;

        default:
            MS_ASSERT_ZERO("Unknown notification from CDI Server");
            break;
    }
}

/** 
 * @brief updates filter members and does al actions needed when getting a new chunklist from the DTT
 * @pre 
 * 
 * @param p_info info about the new chunklist
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::ProcessDataReady(_in_ const DATA_READY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessDataReady");
    
    uint32_t 			 i 		     = 0u;
    DemuxChunkDescriptorEx 	*chunk_array;
    uint32_t 			 base_id 	     = 0;
    int 			 num_chunklists_in_q = MS_DTT_CALCULATE_DIFFERENCE_IN_Q(m_first_free_slot_in_q,m_first_in_q);
    DTT_FSM_EVENT 		 event;
    
    memset(&event,0,sizeof(event));

    XDEBUG_TRACE1_1("num in q=%d",num_chunklists_in_q);
    
    /* we need to check that there is a free slot in the Q for the incoming chunk */
    if(num_chunklists_in_q < MS_DTT_MAX_CHUNKLISTS_IN_Q  )
    {
	XDEBUG_TRACE1_2("about to add chunklist to Q chunkList id = %d to slot number %d in the Q",
			p_info->chunk_list_id,
			m_first_free_slot_in_q);
	
	/* fill chunklist info   */
	m_chunklist_q[m_first_free_slot_in_q].dtt_chunklist_id = p_info->chunk_list_id;
	m_chunklist_q[m_first_free_slot_in_q].ms_chunklist_id = m_next_ms_chunklist_id;
	m_chunklist_q[m_first_free_slot_in_q].num_chunks = p_info->num_chunks;
	m_chunklist_q[m_first_free_slot_in_q].was_already_pushed = false;
	
	chunk_array = m_chunklist_q[m_first_free_slot_in_q].chunks;
	/* calculate the base id for the chunks  */
	base_id = (m_chunklist_q[m_first_free_slot_in_q].ms_chunklist_id)<<16u;
	XDEBUG_TRACE1_2(" chunklist with id=%lu received new ms id=%lu",
			p_info->chunk_list_id,
			m_chunklist_q[m_first_free_slot_in_q].ms_chunklist_id);
	for(i=0U; i < p_info->num_chunks; ++i)
	{
	    chunk_array[i].command = DEMUX_CHUNKINPUT_CMD_DATA;
	    chunk_array[i].length  = p_info->chunks[i].length;
	    chunk_array[i].ptr 	   = p_info->chunks[i].buffer;
	    chunk_array[i].chunkID = base_id + i;
	}
	
	/*update filter members*/
	/*increment the member for the next chunk list  */
	m_next_ms_chunklist_id = (m_next_ms_chunklist_id +1) % MS_DTT_MAX_CHUNK_LIST_ID;
	/*increment num of elements in Q  */
	m_first_free_slot_in_q = MS_DTT_INCREMENT_INDEX_IN_Q(m_first_free_slot_in_q);
    }
    else /*filter Q is full - droping chunklist  */
    {
	XDEBUG_ERR1_1("chunk list with dtt id %lu arrived but there is no free slot in the Q - droping chunk list",p_info->chunk_list_id);
	/* @todo notify transfer complete/raise error*/
	event.type = E_DTT_FSM_EVENT_TYPE_FATAL_ERROR;
	event.status = MS_STATUS_ERROR;
	Fsm(&event);		    
    }
}

/** 
 * @brief checks if the next unpushed chunklist can be pushed
 * @pre 
 * 
 * 
 * @return true iff the chunklist can be pushed
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
bool DTT_FILTER::CanPushData()
{
    XDEBUG_DEFINE_FUNC_INFO("CanPushData");
    
    int 	num_pushed_chunklists_in_q   = MS_DTT_CALCULATE_DIFFERENCE_IN_Q(m_first_not_pushed_in_q, m_first_in_q);
    int 	num_unpushed_chunklists_in_q = MS_DTT_CALCULATE_DIFFERENCE_IN_Q(m_first_free_slot_in_q,m_first_not_pushed_in_q);
        
    XDEBUG_TRACE1_6("m_max_chunks_in_chunk_input_q=%d, m_first_in_q=%d, m_first_not_pushed_in_q=%d, m_first_free_slot_in_q=%d , num pushed=%d,num_unpushed=%d",
		    m_max_chunks_in_chunk_input_q,
		    m_first_in_q,
		    m_first_not_pushed_in_q,
		    m_first_free_slot_in_q,
		    num_pushed_chunklists_in_q,
		    num_unpushed_chunklists_in_q);
    /*
      need to check 2 things:  
      1. chunk input Q is not full.
      2. there are chunklists in the filter Q that are wainting to be pushed.
    */
    return((num_pushed_chunklists_in_q < (int)m_max_chunks_in_chunk_input_q)&&(num_unpushed_chunklists_in_q >0));
    
}

/** 
 * @brief a callback we pass to the DTT library for notifying us about a new chunklist
 * @pre 
 * 
 * @param xcon xcon of the dtt connection this chunklist is intended for
 * @param chunkListId id of the new chunklist
 * @param numChunks number of chunks in the new chunklist
 * @param chunkList pinter to the new chunklist
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::DataReadyCallback(
    XCONNECTION 		 xcon,
    uint32_t 			 chunkListId,
    uint32_t 			 numChunks,
    XUSBTunerChunkDescriptor 	*chunkList)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DataReadyCallback");
    
    DATA_READY_INFO 	 data_ready_info;
    	
    XDEBUG_TRACE1_4("Data ready callback arrived with: xcon=%d, chunklistId=%lu, numChunks=%lu, chunkList ptr=0x%x",
		    xcon,
		    chunkListId,
		    numChunks,
		    chunkList);
    
    /*we pass the event to the event manager and there check if the xcon is valid 
      in order to avoid race conditions */
    MS_ASSERT(numChunks <=MS_DTT_MAX_CHUNKS_IN_CHUNKLIST);
    /*build the data ready inf struct and notify the filter that data is ready on the buffer */
    memset(&data_ready_info,0,sizeof(data_ready_info));
    data_ready_info.chunk_list_id = chunkListId;
    data_ready_info.num_chunks = numChunks;
    data_ready_info.xcon = xcon;
    memcpy(data_ready_info.chunks,chunkList,numChunks*sizeof(XUSBTunerChunkDescriptor));
    
    EVENTMGR::CallNfyFunc(event_mgr_ctx_DataReady,
			  NULL,
			  &data_ready_info,
			  sizeof(data_ready_info));
  

}
/** 
 * @brief executed on the threadpool context and notifies transfer complete on the given chunklist ids
 * @pre 
 * 
 * @param data information about the chunklists we want to release
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::thread_pool_ctx_NotitifyTransferComplete(THREAD_POOL_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("thread_pool_ctx_NotitifyTransferComplete");
    
    uint32_t 			 i 	= 0;
    NOTIFY_TRANSFER_COMPLETE_INFO 	*p_info = NULL;
    DTT_FILTER 		        	*p_this = NULL;
    
    XDEBUG_TRACE3_0("");
    
    /* Sanity checks */
    MS_ASSERT(data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(data.nfy_requested_data.arg_size ==
	      sizeof(NOTIFY_TRANSFER_COMPLETE_INFO));
    /*get  info  */
    p_this = (DTT_FILTER*)data.nfy_requested_data.p_user_data;
    p_info = (NOTIFY_TRANSFER_COMPLETE_INFO*)data.nfy_requested_data.p_arg;
    /*go over the array  */
    while(i<(p_info->num_chunklists))
    {
	/*call the DTT library  */
	XDEBUG_TRACE1_2("Notify transfer complete on chunklist %lu, xcon=%d",
			p_info->chunk_list_ids[i],
			p_info->xcon);
	USBTuner_TransferComplete(p_info->xcon,p_info->chunk_list_ids[i]);
	++i;
    }
    if(p_info->should_return_to_event_mgr == true)
    {
	EVENTMGR::CallNfyFunc(event_mgr_ctx_NotifyTransferCompleteOnAllChunklistsCallback,
			      p_this,
			      NULL,
			      0);
    }
}
/** 
 * @brief executed on the thread_pool context and configures the DTT library
 * @pre 
 * 
 * @param data information needed for the configuration
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::thread_pool_ctx_RegisterForDTT(THREAD_POOL_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("thread_pool_ctx_RegisterForDTT");
    
    DTT_FILTER 			*p_this     = NULL;
    REGISTER_FOR_CALLBACKS_INFO *p_info     = NULL;
    int 			 result     = 0;
    uint32_t                     max_jitter = 0;
    REGISTER_DONE_INFO           register_done_info;
        
    /* Sanity checks */
    MS_ASSERT(data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(data.nfy_requested_data.arg_size ==
	      sizeof(REGISTER_FOR_CALLBACKS_INFO));
    /*get registration info  */
    p_this = (DTT_FILTER*)data.nfy_requested_data.p_user_data;
    p_info = (REGISTER_FOR_CALLBACKS_INFO*)data.nfy_requested_data.p_arg;
    /*configure the DTT library  */
    result = USBTuner_Configure(p_info->xcon,
			   p_this->m_chunk_input_required_alignment, 
			   p_info->p_buffer,
			   DataReadyCallback,
			   &max_jitter);
    /*check if error occured  */
    if(result == 0)
    {
	XDEBUG_TRACE1_0("DTT callback registration returned with status OK");
	register_done_info.status = MS_STATUS_OK;
	
    }
    else
    {
	XDEBUG_TRACE1_0("DTT callback registration returned with ERROR status");
	register_done_info.status = MS_STATUS_ERROR;
    }
    register_done_info.max_jitter = max_jitter;
    /*notify the filter that the library was configured and pass status */
    EVENTMGR::CallNfyFunc(event_mgr_ctx_RegisterForDTTCallback,
			  p_this,
			  &register_done_info,
			  sizeof(register_done_info));
    
}
/** 
 * @brief callback we get after configuring th dtt library
 * @pre 
 * 
 * @param nfy_data holds the jitter the DTT library needs
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::event_mgr_ctx_RegisterForDTTCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("event_mgr_ctx_RegisterForDTTCallback");
    
    REGISTER_DONE_INFO 	*p_register_done_info = NULL;
    DTT_FILTER 		*p_this 	      = NULL;
        
    XDEBUG_TRACE1_0("IN");
    
    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(REGISTER_DONE_INFO));
    p_register_done_info = (REGISTER_DONE_INFO*)nfy_data.data.nfy_requested_data.p_arg;
    p_this = (DTT_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    
    p_this->m_dtt_jitter = p_register_done_info->max_jitter;
    
    /*notify job done */
    (p_this->m_p_item)->JobDone(
         
        (uint32_t)MS_JOB_ID_REGISTER_FOR_DTT_CALLBACKS,
        p_register_done_info->status);
}

/** 
 * @brief executed on the thread pool context and asks the dtt lib to stop transferring data
 * @pre 
 * 
 * @param data holds the struct we need for this operation
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::thread_pool_ctx_StopTransfer(THREAD_POOL_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("thread_pool_ctx_StopTransfer");
        
    DTT_FILTER 			*p_this = NULL;
    REGISTER_FOR_CALLBACKS_INFO *p_info = NULL;
        
    /* Sanity checks */
    MS_ASSERT(data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(data.nfy_requested_data.arg_size ==
	      sizeof(REGISTER_FOR_CALLBACKS_INFO));
    /*get  info  */
    p_this = (DTT_FILTER*)data.nfy_requested_data.p_user_data;
    p_info = (REGISTER_FOR_CALLBACKS_INFO*)data.nfy_requested_data.p_arg;
    /*stop  the DTT library  */
    USBTuner_Stop(p_info->xcon);
    /*notify the filter that the library was stopped */
    EVENTMGR::CallNfyFunc(event_mgr_ctx_StopTransferCallback,
			 p_this,
			 NULL,
			 0);    
    
}
/** 
 * @brief callback we get after stop transfer was called
 * @pre 
 * 
 * @param nfy_data data about the operation that was done
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::event_mgr_ctx_StopTransferCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("event_mgr_ctx_StopTransferCallback");
    
    DTT_FILTER *p_this = NULL;
    
    XDEBUG_TRACE1_0("IN");
    
    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == 0);
        
    p_this = (DTT_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    /*notify job undone */
    (p_this->m_p_item)->JobUndone(
         
        (uint32_t)MS_JOB_ID_REGISTER_FOR_DTT_CALLBACKS);
}
/** 
 * @brief handles arrival of new chunklist on the event mgr thread 
 * @pre 
 * 
 * @param nfy_data info about the new chunklist
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::event_mgr_ctx_DataReady(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("event_mgr_ctx_DataReady");
    DATA_READY_INFO *p_data_ready_info = NULL;
    DTT_FILTER *p_this = NULL;
    DTT_FSM_EVENT event;

    XDEBUG_TRACE3_0("IN");

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(DATA_READY_INFO));

    p_data_ready_info = (DATA_READY_INFO*)nfy_data.data.nfy_requested_data.p_arg;

    if(p_data_ready_info->xcon != m_s_dtt_xcon_info.xcon)
    {
	XDEBUG_WARN1_2("got data ready on invalid xcon. request received on xcon %d but the active dtt xcon is %d",
		       p_data_ready_info,
		       m_s_dtt_xcon_info.xcon);
    }
    else
    {
	p_this = m_s_dtt_xcon_info.p_dtt_filter;
	/*create a data ready event and fire it  */
	memset(&event,0,sizeof(event));
	event.type = E_DTT_FSM_EVENT_TYPE_DATA_READY;
	event.u.p_data_ready_info = p_data_ready_info;
	p_this->Fsm(&event);       
    }
}
/** 
 * @brief callback we get after asking the DTT lib for buffer size 
 * @pre 
 * 
 * @param nfy_data holds the buffer size
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::event_mgr_ctx_GetBufferSizeCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("event_mgr_ctx_GetBufferSizeCallback");
    
    BUFFER_SIZE_INFO 	*p_buffer_size_info = NULL;
    DTT_FILTER 		*p_this 	    = NULL;
        
    XDEBUG_TRACE1_0("IN");
    
    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(BUFFER_SIZE_INFO));
    
    p_buffer_size_info = (BUFFER_SIZE_INFO*)nfy_data.data.nfy_requested_data.p_arg;
    p_this = (DTT_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
    
    if(p_buffer_size_info->status == MS_STATUS_OK)
    {
	XDEBUG_TRACE1_1("DTT returned buffer size = %lu",p_buffer_size_info->buffer_size);
	p_this->m_buffer_size = ROUND_UP(p_buffer_size_info->buffer_size, MS_PORT_GetPageSize());
	XDEBUG_TRACE1_1("this value needs to be aligned to page size and rounded up to be %lu",p_this->m_buffer_size);
    }
    else
    {
	XDEBUG_ERR1_0("Get buffer size returned with ERROR status");
    }
    
    /*notify job done */
    (p_this->m_p_item)->JobDone(
         
        (uint32_t)MS_JOB_ID_GET_DTT_BUFFER_SIZE,
        p_buffer_size_info->status);
}

/** 
 * @brief callback that runs on the event manageer after notifying transfer complete on all chunklists
 * @pre 
 * 
 * @param nfy_data event mgr data 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::event_mgr_ctx_NotifyTransferCompleteOnAllChunklistsCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("event_mgr_ctx_NotifyTransferCompleteOnAllChunklistsCallback");
        
    DTT_FILTER 		*p_this 	    = NULL;
        
    XDEBUG_TRACE1_0("IN");
    
    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == 0);
        
    p_this = (DTT_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;
            
    /*notify job done */
    (p_this->m_p_item)->JobUndone((uint32_t)MS_JOB_ID_DTT_NOTIFY_TRANSFER_COMPLETE_ON_ALL_CHUNKLISTS);
}

/** 
 * @brief asks the dtt library for the wantd buffer size on the thread pool ctx
 * @pre 
 * 
 * @param data info about this xcon
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::thread_pool_ctx_GetBufferSize(THREAD_POOL_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("thread_pool_ctx_GetBufferSize");
            
    DTT_FILTER 		        *p_this = NULL;
    XCONNECTION                 *p_xcon = NULL;;
    BUFFER_SIZE_INFO             buffer_size_info; 
    int                          result = 0;
    uint32_t                     buffer_size = 0;
    
    /* Sanity checks */
    MS_ASSERT(data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(data.nfy_requested_data.arg_size == sizeof(XCONNECTION));
    /*get  info  */
    p_this = (DTT_FILTER*)data.nfy_requested_data.p_user_data;
    p_xcon = (XCONNECTION*)data.nfy_requested_data.p_arg;
    /* get buffer size */
    result = USBTuner_GetBufferSize(*p_xcon,&buffer_size);
    /*check if error occured  */
    memset(&buffer_size_info,0,sizeof(buffer_size_info));
    if(result == 0)
    {
	XDEBUG_TRACE1_0("get buffer size returned with status OK");
	buffer_size_info.status = MS_STATUS_OK;
	buffer_size_info.buffer_size = buffer_size;
    }
    else
    {
	XDEBUG_TRACE1_0("get buffer size returned with error status");
	buffer_size_info.status = MS_STATUS_ERROR;
    }
    /* pass the buffer size to the filter */
    EVENTMGR::CallNfyFunc(event_mgr_ctx_GetBufferSizeCallback,
			 p_this,
			 &buffer_size_info,
			 sizeof(buffer_size_info));    
}
/** 
 * @brief handles the get buffer size job
 * @pre 
 * 
 * @param job_id the job id to handle
 * @param operation do/undo
 * @param p_user_data this filter
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleGetDTTBufferSizeJob(
    uint32_t        	 job_id,
    JOB_OPERATION   	 operation,
    void           	*p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetDTTBufferSizeJob");
    
    DTT_FILTER 	*p_this = (DTT_FILTER*)p_user_data;
    XCONNECTION  xcon 	= (p_this->m_p_item)->GetXconnection();

    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_GET_DTT_BUFFER_SIZE);
    
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    THREAD_POOL_SwitchToThread(thread_pool_ctx_GetBufferSize,
				       E_THREAD_POOL_TYPE_GENERAL_POOL,
				       p_this, /* user data */
				       (void*)&xcon,
				       sizeof(XCONNECTION),
				       p_this->DTTOperationToString(E_DTT_OPERATION_GET_BUFFER_SIZE));
	    break;
	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
    break;
    }
    
}

/** 
 * @brief handles the rgister for dtt callbacks job
 * @pre 
 * 
 * @param job_id the job id to handle
 * @param operation do/undo
 * @param p_user_data this filter
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleRegisterForDTTCallbacksJob(
    uint32_t        	 job_id,
    JOB_OPERATION   	 operation,
    void           	*p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterForDTTCallbacksJob");
    
    DTT_FILTER 			*p_this = (DTT_FILTER*)p_user_data;
    REGISTER_FOR_CALLBACKS_INFO  register_for_callback_info;
    
    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_REGISTER_FOR_DTT_CALLBACKS);
    
    memset(&register_for_callback_info,0,sizeof(register_for_callback_info));
    register_for_callback_info.xcon = (p_this->m_p_item)->GetXconnection();
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /*fill registration info */
	    register_for_callback_info.p_buffer = p_this->m_p_buffer;
	    /*switch to server thread  */
	    THREAD_POOL_SwitchToThread(thread_pool_ctx_RegisterForDTT,
				       E_THREAD_POOL_TYPE_GENERAL_POOL,
				       p_this, /* user data */
				       (void*)&register_for_callback_info,
				       sizeof(register_for_callback_info),
				       p_this->DTTOperationToString(E_DTT_OPERATION_CONFIGURE));
	    break;
	case E_JOB_OPERATION_UNDO:
	    /*switch to server thread  */
	    THREAD_POOL_SwitchToThread(thread_pool_ctx_StopTransfer,
				       E_THREAD_POOL_TYPE_GENERAL_POOL,
				       p_this, /* user data */
				       (void*)&register_for_callback_info,
				       sizeof(register_for_callback_info),
				       p_this->DTTOperationToString(E_DTT_OPERATION_STOP_TRANSFER));
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    
}

/** 
 * @brief handles the start dtt job 
 * @pre 
 * 
 * @param job_id the job id to handle
 * @param operation do/undo
 * @param p_user_data this filter
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleStartDTTJob(
    uint32_t        	 job_id,
    JOB_OPERATION   	 operation,
    void           	*p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartDTTJob");
    
    DTT_FILTER 		*p_this = (DTT_FILTER*)p_user_data;
    DTT_FSM_EVENT 	 event;    
    
    memset(&event,0,sizeof(event));

    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_START_DTT_FILTER);
        
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /*update the xcon info struct  */
	    XDEBUG_TRACE1_1("adding xcon %d to the xcon-dtt filter trnaslation table",
			    (p_this->m_p_item)->GetXconnection());
	    MS_ASSERT(m_s_dtt_xcon_info.xcon == 0);
	    m_s_dtt_xcon_info.xcon = (p_this->m_p_item)->GetXconnection();
	    m_s_dtt_xcon_info.p_dtt_filter = p_this;
	    /*send start event to the fsm  */
	    event.type = E_DTT_FSM_EVENT_TYPE_START;
	    p_this->Fsm(&event);

#ifdef MS_DTT_TEST
	    /*@hack in order to start the decoders in ms test mode   */
	    DEST_CMD 		command;
	    	       
        command.tag = E_DEST_CMD_SET_SPEED_TAG;
        command.data.set_speed_data.p_item = p_this->m_p_item;
        command.data.set_speed_data.speed = 1000;
        command.data.set_speed_data.is_reverse_blocks = XFALSE;
        command.data.set_speed_data.is_key_frame = XFALSE;
        command.data.set_speed_data.display_slave_mode = false;
        p_this->m_decoder_monitor_state = E_DISPLAY_DECODER_MONITOR_ST_WAIT_Q_EMPTY_AND_SMOOTH;
        p_this->Command(NULL,&command);
#endif

	    (p_this->m_p_item)->JobDone( 
		MS_JOB_ID_START_DTT_FILTER,
		MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    
}

/** 
 * @brief 
 * @pre 
 * 
 * @param job_id the job id to handle
 * @param operation do/undo
 * @param p_user_data this filter
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleStopDTTJob(
    uint32_t        	 job_id,
    JOB_OPERATION   	 operation,
    void           	*p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStartDTTJob");
    DTT_FILTER 		*p_this = (DTT_FILTER*)p_user_data;
    DTT_FSM_EVENT 	 event;    
    
    memset(&event,0,sizeof(event));

    XDEBUG_TRACE1_0("IN");

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_STOP_DTT_FILTER);
        
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
	case E_JOB_OPERATION_UNDO:
	    /*update the xcon info struct */
	    XDEBUG_TRACE1_1("removing xcon %d from the xcon-dtt filter trnaslation table",
			    (p_this->m_p_item)->GetXconnection());
	    MS_ASSERT(m_s_dtt_xcon_info.xcon != 0);
	    memset(&m_s_dtt_xcon_info,0,sizeof(m_s_dtt_xcon_info));
	    /*send stop event to the fsm  */
	    event.type = E_DTT_FSM_EVENT_TYPE_STOP;
	    p_this->Fsm(&event);
	    (p_this->m_p_item)->JobUndone(MS_JOB_ID_STOP_DTT_FILTER);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    
}



/*---------------------------------------------------------------------------*/
void DTT_FILTER::HandleRegisterForChunkInputEventsJob(
    uint32_t        	 job_id,
    JOB_OPERATION   	 operation,
    void           	*p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_DTT_REGISTER_FOR_CHUNK_INPUT_EVENTS job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterForChunkInputEventsJob");
    DTT_FILTER *p_this = (DTT_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_DTT_REGISTER_FOR_CHUNK_INPUT_EVENTS);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* Make initial registration for demux input events */
	    if (p_this->m_chunk_input_fd != -1)
	    {
		EVENTMGR::RegisterEventNfyFunc(
		    DemuxEventHandler,
		    p_this->m_chunk_input_fd,
		    MS_PORT_POLLPRI,
		    -1,
		    p_this,
		    &p_this->m_demux_chunk_event_reg_handle);
		p_this->m_register_demux_input_events = XTRUE;
		(p_this->m_p_item)->JobDone( 
			     MS_JOB_ID_DTT_REGISTER_FOR_CHUNK_INPUT_EVENTS,
			     MS_STATUS_OK);
	    }
	    else
	    {
		(p_this->m_p_item)->JobDone( 
		    MS_JOB_ID_DTT_REGISTER_FOR_CHUNK_INPUT_EVENTS,
		    MS_STATUS_ERROR);
	    }
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* Mark we are waiting for unregister ack, in order to ignore
	       events if they arrive in this state, and to finish the job */
	    p_this->m_register_demux_input_events = XFALSE;

	    /* Send unregister request to the event manager (unless we're unregistered!) */
	    if (p_this->m_demux_chunk_event_reg_handle == 0)
	    {
		XDEBUG_WARN1_0("display chunk is already unregistered to demux events");
		(p_this->m_p_item)->JobUndone( MS_JOB_ID_DTT_REGISTER_FOR_CHUNK_INPUT_EVENTS);
	    }
	    else
	    {
		EVENTMGR::UnregisterEventNfyFunc(p_this->m_demux_chunk_event_reg_handle);
		/* Mark we are unregistered */
		p_this->m_demux_chunk_event_reg_handle = 0;
	    }
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void DTT_FILTER::DemuxEventHandler (EVENTMGR_NFY_DATA data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DemuxEventHandler");

    MS_STATUS    status = MS_STATUS_OK;
    DTT_FILTER  *p_this = (DTT_FILTER*)XNULL;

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

	/* get a pointer to this filter */
        p_this = (DTT_FILTER*)data.data.event_occured_data.p_user_data;

	/* Mark that we are unregistered, in case cancel job is requested
	   before we re-register */
	p_this->m_demux_chunk_event_reg_handle = 0;

	/* problem is: we might have already started the Unregister Cancel Job,
	   and then a notification arrived (this is more likely to happen if we
	   reported FatalError and started to be cancelled, in the middle of streaming).
	   In this case we might go on and re-register incorrectly here,
	   on an event arriving instead of unregistration event.
	   So we have to refer to an event as Unregistration after we
	   started the CancelJob.*/
	if (p_this->m_register_demux_input_events == XFALSE)
 	{
	    XDEBUG_TRACE1_0("dtt filter is unregistered to demux events");
	    (p_this->m_p_item)->JobUndone( MS_JOB_ID_DTT_REGISTER_FOR_CHUNK_INPUT_EVENTS);
 	}
	else
 	{
	    CDISERVER_GetChunkInputEvents(p_this->m_chunk_input_fd,
				          GetChunkInputEventsCallback,
				          p_this);
        }
    }
    else
    {
	MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);
	/* get a pointer to this DTT filter */
	p_this = (DTT_FILTER*)data.data.registration_cancel_data.p_user_data;

	XDEBUG_TRACE1_0("dtt filter canceled registration to demux events");
	(p_this->m_p_item)->JobUndone( MS_JOB_ID_DTT_REGISTER_FOR_CHUNK_INPUT_EVENTS);
    }
XDEBUG_EXIT_POINT:
    return;
}


void DTT_FILTER::GetChunkInputEventsCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the cdi server with the results of the
  get events of the demux chunk input device
  \Parameters:
  \- p_data : results of the event the occured on the demux chunk input device.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetChunkInputEventsCallback");

    DTT_FILTER       	*p_this = (DTT_FILTER*)p_data->p_user_data;
    int                  events;
    DTT_FSM_EVENT        event;
    CHUNK_COMPLETE_INFO  chunk_complete_info;
    
    XDEBUG_TRACE3_0("");
    
    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_EVENT:

	    /* register for events again */
	    if ((p_this->m_register_demux_input_events == XTRUE) &&
		(p_this->m_demux_chunk_event_reg_handle == 0))
	    {
		EVENTMGR::RegisterEventNfyFunc(
		    DemuxEventHandler,
		    p_this->m_chunk_input_fd,
		    MS_PORT_POLLPRI,
		    -1,
		    p_this,
		    &p_this->m_demux_chunk_event_reg_handle);
	    }

	    /* make sure CDI did not return error status */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
		event.type = E_DTT_FSM_EVENT_TYPE_FATAL_ERROR;
		event.status = p_data->ms_status;
		p_this->Fsm(&event);		    
            }
	    /* get the events that occured */
	    events = p_data->data.chunk_input_events_data.events;
	    
	    XDEBUG_TRACE1_6(
		"events=%x, queue empty=%s, chunk list completed=%s, "
		"TPID monitor threshold=%s, TPID monitor overflow=%s "
		"last completed chunk id %d",
		events,
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_QUEUE_EMPTY)),
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_LIST_COMPLETED)),
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_TPIDMONITOR_THRESHOLD_REACHED)),
		XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_TPIDMONITOR_OVERFLOW)),
		p_data->data.chunk_input_events_data.chunk_id);
	    
	    /* if we got a queue empty event - raise it to the fsm */
	    if (XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_QUEUE_EMPTY))
	    {
		/*hmaron : Ignore for now */
		XDEBUG_TRACE1_0("got Q empty event - ignoring...");
	    }
	    
	    if (XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_LIST_COMPLETED))
	    {
		/* init the chunk complete info struct  */
		memset(&chunk_complete_info,0,sizeof(chunk_complete_info));
		chunk_complete_info.last_completed_chunk_id = p_data->data.chunk_input_events_data.chunk_id;
		/*Build and fire the event tp the fsm  */
		event.type = E_DTT_FSM_EVENT_TYPE_CHUNK_COMPLETE;
		event.status = MS_STATUS_OK;
		event.u.p_chunk_complete_info = &chunk_complete_info;
		p_this->Fsm(&event);
	    }
	    
	    break;
	    
	default:
	    MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
	    break;
    }
}


void DTT_FILTER::HandlePrepareChunkInputForInjectionJob(
    uint32_t        	 job_id,
    JOB_OPERATION   	 operation,
    void           	*p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_MMAP_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareChunkInputForInjectionJob");
    
    DTT_FILTER *p_this = (DTT_FILTER*)p_user_data;
    
    XDEBUG_TRACE1_0("");
    
    MS_ASSERT(job_id == MS_JOB_ID_DTT_PREPARE_CHUNK_INPUT_FOR_INJECTION);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    XDEBUG_TRACE1_0("Requesting CDIServer to mmap the chunk input");
	    CDISERVER_MmapChunkInput(
		p_this->m_chunk_input_fd,
		p_this->m_buffer_size,
		XFALSE,
		MmapChunkInputCallback,
		p_this);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* close chunk input */
	    XDEBUG_TRACE1_0("Asking CDIServer to unmap the chunk input");
	    CDISERVER_UnmapChunkInput(
		p_this->m_chunk_input_fd,
		p_this->m_p_buffer,
		p_this->m_buffer_size,
		UnmapChunkInputCallback,
		p_this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void DTT_FILTER::MmapChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MmapChunkInputCallback");

    DTT_FILTER  *p_this = (DTT_FILTER*)p_data->p_user_data;
    
    XDEBUG_TRACE1_0("");
    
    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_MMAPED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
 		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

	    p_this->m_p_buffer =
		p_data->data.chunk_input_mmaped_data.mmaped_buffer_address;
	    MS_ASSERT(p_this->m_p_buffer != 0);
	    break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    (p_this->m_p_item)->JobDone( 
		 MS_JOB_ID_DTT_PREPARE_CHUNK_INPUT_FOR_INJECTION,
		 p_data->ms_status);
}

void DTT_FILTER::UnmapChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UnmapChunkInputCallback");

    DTT_FILTER  *p_this = (DTT_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_UNMAPED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
		/* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
	    }

	    XDEBUG_TRACE1_0("job is done");

	    (p_this->m_p_item)->JobUndone( MS_JOB_ID_DTT_PREPARE_CHUNK_INPUT_FOR_INJECTION);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}






void DTT_FILTER::HandleOpenAndConfigureChunkInputJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenAndConfigureChunkInputJob");
    DTT_FILTER *p_this = (DTT_FILTER*)p_user_data;
    
    MS_ASSERT(job_id == MS_JOB_ID_DTT_OPEN_AND_CONFIGURE_CHUNK_INPUT);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    XDEBUG_TRACE1_3("Requesting CDIServer to prepare the chunk input "
			    "dev name=%s, buffer_size=%d, packet size=%d",
			    p_this->m_demux_chunk_input_dev_name,
			    p_this->m_buffer_size,
			    MS_DTT_DEMUX_PACKET_SIZE);

	    CDISERVER_PrepareChunkInput(
		p_this->m_demux_chunk_input_dev_name,
		p_this->m_buffer_size,
		MS_DTT_DEMUX_PACKET_SIZE,
		(int)m_s_DemuxInputBufferMaxQueueSize,
		PrepareChunkInputCallback,
		p_this);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* close chunk input */
	    XDEBUG_TRACE2_0("Asking CDIServer to terminate the chunk input");
	    CDISERVER_TerminateChunkInput(
		p_this->m_chunk_input_fd,
		TerminateChunkInputCallback,
		p_this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


void DTT_FILTER::PrepareChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareChunkInputCallback");

    DTT_FILTER  *p_this = (DTT_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_PREPARED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
 		XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

            p_this->m_chunk_input_fd =
		p_data->data.chunk_input_prepared_data.fd;

	    p_this->m_chunk_input_required_alignment =
		p_data->data.chunk_input_prepared_data.req_align;
	    p_this->m_max_chunks_in_chunk_input_q =
		p_data->data.chunk_input_prepared_data.max_q_size;
	    XDEBUG_TRACE1_5("Max queue is %d, required alignment is %d, "
			    "max_smooth_reverse_injection is %d, is_tpid_monitor_supported = %s, "
			    "max_pids_to_monitor is %d.",
			    p_this->m_max_chunks_in_chunk_input_q,
			    p_this->m_chunk_input_required_alignment,
			    p_data->data.chunk_input_prepared_data.max_reverse_injection,
			    XBOOL_TO_STRING(p_data->data.chunk_input_prepared_data.is_tpid_monitor_supported),
			    p_data->data.chunk_input_prepared_data.max_pids_to_monitor);
	    break;

        default:
            MS_ASSERT_ZERO("Unknown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    (p_this->m_p_item)->JobDone(  
		 MS_JOB_ID_DTT_OPEN_AND_CONFIGURE_CHUNK_INPUT,
		 p_data->ms_status);
}


void DTT_FILTER::TerminateChunkInputCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateChunkInputCallback");

    DTT_FILTER  *p_this = (DTT_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {

        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TERMINATED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
		/* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
	    }

	    XDEBUG_TRACE1_0("job is done");

	    /* set fd back to invalid */
	    p_this->m_chunk_input_fd = -1;

	    (p_this->m_p_item)->JobUndone(MS_JOB_ID_DTT_OPEN_AND_CONFIGURE_CHUNK_INPUT);
            break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}





void DTT_FILTER::HandleResolveChunkInputJob(
    uint32_t        	 job_id,
    JOB_OPERATION   	 operation,
    void           	*p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_RESOLVE_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveChunkInputJob");
    
    DTT_FILTER 	*p_this   = (DTT_FILTER*)p_user_data;
    MS_DEVICE_TYPE devs[] = { E_MS_DEV_TYPE_CHUNK_INPUT };

    MS_ASSERT(job_id == MS_JOB_ID_DTT_RESOLVE_CHUNK_INPUT);

    switch (operation)
    {
		
	case E_JOB_OPERATION_DO:
	    DEVRESOLVER_ResolveDevice(
		(p_this->m_p_item)->GetXconnection(),
		devs,
		1,
		p_this,
		ResolveChunkInputCallback);
	    break;
	case E_JOB_OPERATION_UNDO:
	    memset(p_this->m_demux_chunk_input_dev_name,
		   '\0',
		   NDS_MAX_DEV_LENGTH);
	    (p_this->m_p_item)->JobUndone( job_id); 
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void DTT_FILTER::ResolveChunkInputCallback(
    void                  *p_user_data,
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

    DTT_FILTER  *p_this = (DTT_FILTER*)p_user_data;
    MS_STATUS    status = MS_STATUS_OK;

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

    memcpy(p_this->m_demux_chunk_input_dev_name,
	   p_results[0].dev_path,
	   strlen(p_results[0].dev_path));
    XDEBUG_TRACE1_1("Resolved demux chunk input is %s",
		    p_this->m_demux_chunk_input_dev_name);

XDEBUG_EXIT_POINT:
    (p_this->m_p_item)->JobDone( MS_JOB_ID_DTT_RESOLVE_CHUNK_INPUT, status);
}




void DTT_FILTER::HandleFlushChunkInputQueueJob(
    uint32_t        	 job_id,
    JOB_OPERATION   	 operation,
    void           	*p_user_data)
/*!<
  \Description: Handles the flush CI job job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFlushChunkInputQueueJob");
    
    DTT_FILTER *p_this = (DTT_FILTER*)p_user_data;
    
    MS_ASSERT(job_id == MS_JOB_ID_DTT_FLUSH_CHUNK_INPUT_QUEUE);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
	case E_JOB_OPERATION_UNDO:
	    XDEBUG_TRACE1_0("requesting cdi server to flush Q");
	    CDISERVER_EmptyChunkInputQueue((p_this->m_p_item)->GetXconnection(),
					   p_this->m_chunk_input_fd,
					   -1,
					   EmptyChunkInputQueueCallback,
					   p_this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
/** 
 * @brief notifies transfer complete on all chunklists in the Q
 * @pre 
 * 
 * @param job_id Id of the job we want to do
 * @param operation do / unso
 * @param p_user_data this DTT filter
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::HandleNotifyTransferCompleteOnAllChunklists(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleNotifyTransferCompleteOnAllChunklists");
    
    NOTIFY_TRANSFER_COMPLETE_INFO 	 transfer_complete_info;
    DTT_FILTER 				*p_this 		   = (DTT_FILTER*)p_user_data;
    int                                  i;
    int 				 num_chunklists_to_release = 0;
    ITEM* 				 p_item 		   = p_this->m_p_item;
    
    memset(&transfer_complete_info,0,sizeof(transfer_complete_info));
    
    MS_ASSERT(job_id == MS_JOB_ID_DTT_NOTIFY_TRANSFER_COMPLETE_ON_ALL_CHUNKLISTS);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
	case E_JOB_OPERATION_UNDO:
	    XDEBUG_TRACE1_0("requesting thread pool to notify transfer complete on all chunklists");
	    /*fill the struct with all the chunklists */
	    for (i = p_this->m_first_in_q; i != p_this->m_first_free_slot_in_q; i=MS_DTT_INCREMENT_INDEX_IN_Q(i))
	    {
		p_this->RemoveChunklistFromQueue(&(p_this->m_chunklist_q[i]), &transfer_complete_info.chunk_list_ids[num_chunklists_to_release]);
		++num_chunklists_to_release;
	    }
	    /* ask thread pool to notify transfer complete on this chunk list   */
	    if(num_chunklists_to_release != 0)
	    {   
		XDEBUG_TRACE3_0("Calling thread pool to Notify transfer complete");
		transfer_complete_info.xcon = p_item->GetXconnection();
		transfer_complete_info.num_chunklists = num_chunklists_to_release;
		transfer_complete_info.should_return_to_event_mgr = true;
		THREAD_POOL_SwitchToThread(thread_pool_ctx_NotitifyTransferComplete,
					   E_THREAD_POOL_TYPE_GENERAL_POOL,
					   p_this, /* user data */
					   (void*)&transfer_complete_info,
					   sizeof(transfer_complete_info),
					   p_this->DTTOperationToString(E_DTT_OPERATION_NOTIFY_TRANSFER_COMPLETE));
	    }
	    else /*nothing to do  */
	    {
		p_item->JobUndone(MS_JOB_ID_DTT_NOTIFY_TRANSFER_COMPLETE_ON_ALL_CHUNKLISTS);
	    }
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }


}

void DTT_FILTER::EmptyChunkInputQueueCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies that chunk input
  queue was emptied (hopefully..)
  \Parameters:
  \- p_data : Data containing success status.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EmptyChunkInputQueueCallback");

    DTT_FILTER              *p_this = (DTT_FILTER*)p_data->p_user_data;
    
    XDEBUG_TRACE1_0("");
    
    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_QUEUE_EMPTIED:
	    XDEBUG_TRACE1_2("Flush Q done, status=%s, result=%d",
			    MS_COMMON::StatusToString(p_data->ms_status),
			    p_data->data.empty_chunk_input_q_data.flush_res);
	    /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer on emptying chunks queue");
	    }
	    (p_this->m_p_item)->JobUndone( MS_JOB_ID_DTT_FLUSH_CHUNK_INPUT_QUEUE);
	    break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}
/** 
 * @brief 
 * @pre 
 * 
 * @param operation 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
const char* DTT_FILTER::DTTOperationToString(DTT_OPERATION operation)
{
    XDEBUG_DEFINE_FUNC_INFO("DTTOperationToString");
    
    switch(operation)
    {
	case E_DTT_OPERATION_INVALID:
	    return "E_DTT_OPERATION_INVALID";
	case E_DTT_OPERATION_CONFIGURE:
	    return "E_DTT_OPERATION_CONFIGURE";
	case E_DTT_OPERATION_NOTIFY_TRANSFER_COMPLETE:
	    return "E_DTT_OPERATION_NOTIFY_TRANSFER_COMPLETE";
	case E_DTT_OPERATION_GET_BUFFER_SIZE:
	    return "E_DTT_OPERATION_GET_BUFFER_SIZE";
	case E_DTT_OPERATION_STOP_TRANSFER:
	    return "E_DTT_OPERATION_STOP_TRANSFER";
	case E_DTT_OPERATION_LAST:
	    return "E_DTT_OPERATION_LAST";
    }
    MS_ASSERT_ZERO("op name unknown");
    return "INVALID DTT OPERATION";
}
/** 
 * @brief 
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void DTT_FILTER::PrintDttQ()
{
    XDEBUG_DEFINE_FUNC_INFO("PrintDttQ");
            
    XDEBUG_TRACE1_3("current state of the dtt filter Q: m_first_in_q = %d, m_first_not_pushed_in_q = %d, m_first_free_slot_in_q = %d",
		    m_first_in_q,
		    m_first_not_pushed_in_q,
		    m_first_free_slot_in_q);
    
#ifdef MS_DTT_EXTRA_DEBUG
    uint32_t i = 0;
    XDEBUG_TRACE1_0("the Q now looks like:");
    
    for(i=0;i<MS_DTT_CHUNKLIST_QUEUE_SIZE;i++)
    {
	XDEBUG_TRACE1_5("entry #%d: dtt_chunklist id = %lu, ms_chunklist id = %lu, num chunks = %lu, was_already_pushed = %s ",
			i,
			m_chunklist_q[i].dtt_chunklist_id,
			m_chunklist_q[i].ms_chunklist_id,
			m_chunklist_q[i].num_chunks,
			(m_chunklist_q[i].was_already_pushed)?"true":"false");
    }

#endif
    
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
/** 
 * @brief 
 * @pre 
 * 
 * @param event 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
const char *DTT_FILTER::DTTEventToString(DTT_FSM_EVENT_TYPE event)
{
    XDEBUG_DEFINE_FUNC_INFO("DTTEventToString");
    switch(event)
    {
	case E_DTT_FSM_EVENT_TYPE_INVALID:
	    return "E_DTT_FSM_EVENT_TYPE_INVALID";
	case E_DTT_FSM_EVENT_TYPE_DATA_READY:
	    return "E_DTT_FSM_EVENT_TYPE_DATA_READY";
	case E_DTT_FSM_EVENT_TYPE_STOP:
	    return "E_DTT_FSM_EVENT_TYPE_STOP";
	case E_DTT_FSM_EVENT_TYPE_START:
	    return "E_DTT_FSM_EVENT_TYPE_START";
	case E_DTT_FSM_EVENT_TYPE_CHUNK_COMPLETE:
	    return "E_DTT_FSM_EVENT_TYPE_CHUNK_COMPLETE";
	case E_DTT_FSM_EVENT_TYPE_FATAL_ERROR:
	    return "E_DTT_FSM_EVENT_TYPE_FATAL_ERROR";
	case E_DTT_FSM_EVENT_TYPE_LAST:
	    return "E_DTT_FSM_EVENT_TYPE_LAST";
    }
    MS_ASSERT_ZERO("Invalid DTT event to print");
    return "Illegal DTT event";
}
/** 
 * @brief 
 * @pre 
 * 
 * @param state 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
const char *DTT_FILTER::DTTStateToString(DTT_FSM_STATE_TYPE state)
{
    XDEBUG_DEFINE_FUNC_INFO("DTTStateToString");
    switch(state)
    {
	case E_DTT_FSM_STATE_TYPE_INVALID:
	    return "E_DTT_FSM_STATE_TYPE_INVALID";
	case E_DTT_FSM_STATE_TYPE_STARTED:
	    return "E_DTT_FSM_STATE_TYPE_STARTED";
	case E_DTT_FSM_STATE_TYPE_STOPPED:
	    return "E_DTT_FSM_STATE_TYPE_STOPPED";
	case E_DTT_FSM_STATE_TYPE_LAST:
	    return "E_DTT_FSM_STATE_TYPE_LAST";
	case E_DTT_FSM_STATE_TYPE_ERROR:
	    return "E_DTT_FSM_STATE_TYPE_ERROR";
    }
    MS_ASSERT_ZERO("Invalid DTT state to print");
    return "Illegal DTT state";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
