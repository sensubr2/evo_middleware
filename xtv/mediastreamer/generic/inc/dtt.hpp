/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

    
\*****************************************************************************/

#ifndef _DTT_FILTER_HPP_
#define _DTT_FILTER_HPP_



/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
    /* includes of c header files */ 
#include "ms.h"
#include "usbtuner.h"
#include "demuxchunkinput.h" /* needed for the DemuxChunkDescriptorEx struct  */
#include "thread_pool.h"    
#include "cdi_server.h"    
#ifdef __cplusplus
}
#endif
/* includes of cpp header files */
#include "filter.hpp"
#include "event_mgr.hpp"    
#include "item.hpp"

#ifdef MS_DTT_TEST
#include "display_chunk.hpp"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MS_DTT_MAX_CHUNKS_IN_CHUNKLIST (32)
#define MS_DTT_CHUNKLIST_QUEUE_SIZE (50)
/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP 
{
       
    class DTT_FILTER : private virtual NonCopyable ,
#ifdef MS_DTT_TEST
	/*
	  @note 
	  when we test the dtt feature in our test env we want to configure es filters and decoders
	  normally SHIM should do it but since we have an old version of SHIM we cannot do it when testing.
	  thus, we inherit from DC and use it to do all the jobs that are related for config/control component
	*/
	public DISPLAY_FILTER
#else
	public MS_FILTER
#endif
    {
    public:

 	/*************        DEFINTIONS         *************/
	/************      VIRTUAL METHODS       *************/
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
	virtual void AttachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type,
				  _in_ void                 *p_other);
	
	virtual void DetachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type);
	
	virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);
	
	virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);
		
	/*************         METHODS           *************/
	static MS_STATUS Init(void);
	static void Term(void);
	static MS_STATUS DeclareMemory(int num_instances);
	DTT_FILTER(_in_ ITEM            *p_item);
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~DTT_FILTER();	

	/************          MEMBERS           *************/
		
    protected:
	
	/*************        DEFINTIONS         *************/
	
	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/
	
	/************          MEMBERS           *************/

    private:
	/*************        DEFINTIONS         *************/
	/*
	  a struct that holds a mapping between a dtt cxon and the DTT filter associated with it
	*/
	struct DTT_XCON_INFO
	{
	    DTT_FILTER 	*p_dtt_filter;
	    XCONNECTION 	 xcon;
	};
	
	/*
	  contains info about a data ready event
	*/
	struct DATA_READY_INFO
	{
	    uint32_t 			chunk_list_id;
	    uint32_t 			num_chunks;
	    XCONNECTION                 xcon;
	    XUSBTunerChunkDescriptor 	chunks[MS_DTT_MAX_CHUNKS_IN_CHUNKLIST];
	};
	/*
	  a struct that holds info about structs that need to be pushed to the chunkinput
	  @note the dtt id is the one we get from the dtt lib. as we cannot assume anything on it we create a new id called ms_id
	  and use it internally untill we need to notify the dtt lib transfer complete on this chunklists - then we use the dtt_id
	*/
	struct CHUNKLIST_QUEUE_ENTRY
	{
	    uint32_t 			ms_chunklist_id;
	    uint32_t 			dtt_chunklist_id;
	    uint32_t 			num_chunks;
	    bool 			was_already_pushed; /*used only for debug for now  */
	    DemuxChunkDescriptorEx 	chunks[MS_DTT_MAX_CHUNKS_IN_CHUNKLIST];
	};
	/*
	  holds information about chunk complete event
	*/
	struct CHUNK_COMPLETE_INFO
	{
	    uint32_t last_completed_chunk_id;
	};
	
	/*
	  states of the dtt filter fsm
	*/
	enum DTT_FSM_STATE_TYPE
	{
	    E_DTT_FSM_STATE_TYPE_INVALID,
	    E_DTT_FSM_STATE_TYPE_STARTED,
	    E_DTT_FSM_STATE_TYPE_STOPPED,
	    E_DTT_FSM_STATE_TYPE_ERROR,
	    E_DTT_FSM_STATE_TYPE_LAST
	};
	/*
	  event for the dtt fsm
	*/
	enum DTT_FSM_EVENT_TYPE
	{
	    E_DTT_FSM_EVENT_TYPE_INVALID,
	    E_DTT_FSM_EVENT_TYPE_START,
	    E_DTT_FSM_EVENT_TYPE_STOP,
	    E_DTT_FSM_EVENT_TYPE_DATA_READY,
	    E_DTT_FSM_EVENT_TYPE_CHUNK_COMPLETE,
	    E_DTT_FSM_EVENT_TYPE_FATAL_ERROR,
	    E_DTT_FSM_EVENT_TYPE_LAST
	};
	/*
	  the dtt fsm event
	*/
	struct DTT_FSM_EVENT
	{
	    MS_STATUS status;
	    DTT_FSM_EVENT_TYPE type;
	    union _u
	    {
		CHUNK_COMPLETE_INFO             *p_chunk_complete_info;
		DATA_READY_INFO                  *p_data_ready_info; 
	    };
	    _u u;
	};	
	/*
	  dtt operations that are done on the thread pool context
	*/
	enum DTT_OPERATION
	{
	    E_DTT_OPERATION_INVALID,
	    E_DTT_OPERATION_CONFIGURE,
	    E_DTT_OPERATION_NOTIFY_TRANSFER_COMPLETE,
	    E_DTT_OPERATION_GET_BUFFER_SIZE,
	    E_DTT_OPERATION_STOP_TRANSFER,
	    E_DTT_OPERATION_LAST
	};

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/
	void 	SetFsmState(_in_ DTT_FSM_STATE_TYPE    new_state);
	
	void 	Fsm(_in_ DTT_FSM_EVENT *p_event);

	void 	HandleDTTEventDataReady(_in_ const DATA_READY_INFO *p_data_ready_info);

	void 	HandleDTTEventChunkComplete(_in_ const CHUNK_COMPLETE_INFO *p_chunk_complete_info);
	
	void 	HandleDTTEventStop();

	void 	HandleDTTEventStart();

	void    HandleDTTEventFatalError(MS_STATUS status);
	
	bool 	CanPushData();
	
	void 	ProcessDataReady(_in_ const DATA_READY_INFO *p_info);
	
	void 	ProcessChunkComplete(_in_ const CHUNK_COMPLETE_INFO *p_chunk_complete_info);

	void     RemoveChunklistFromQueue(_in_ CHUNKLIST_QUEUE_ENTRY* p_chunklist_entry, _out_ uint32_t* p_chunklist_id);

	void 	PushChunkListsToChunkInputIfPossible();
			
	/* functions that are not running on the event mgr and callbacks  */
	static void DataReadyCallback(
	    XCONNECTION xcon,
	    uint32_t chunkListId,
	    uint32_t numChunks,
	    XUSBTunerChunkDescriptor *chunkList);
	
	static void thread_pool_ctx_RegisterForDTT(THREAD_POOL_NFY_DATA data);

	static void thread_pool_ctx_NotitifyTransferComplete(THREAD_POOL_NFY_DATA data);
	
	static void thread_pool_ctx_StopTransfer(THREAD_POOL_NFY_DATA data);

	static void thread_pool_ctx_GetBufferSize(THREAD_POOL_NFY_DATA data);
	
	static void event_mgr_ctx_RegisterForDTTCallback(EVENTMGR_NFY_DATA nfy_data);
	
	static void event_mgr_ctx_StopTransferCallback(EVENTMGR_NFY_DATA nfy_data);
	
	static void event_mgr_ctx_DataReady(EVENTMGR_NFY_DATA nfy_data);
	
	static void event_mgr_ctx_GetBufferSizeCallback(EVENTMGR_NFY_DATA nfy_data);
	
	static void event_mgr_ctx_NotifyTransferCompleteOnAllChunklistsCallback(EVENTMGR_NFY_DATA nfy_data);

	static void AddingChunkListCompleteCallback(CDISERVER_NFY_DATA *p_data);
	
	/*job handlers  */
	
	static void HandleGetDTTBufferSizeJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);
	
	static void HandleRegisterForDTTCallbacksJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);
	
	static void HandleStartDTTJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);
	
	static void HandleStopDTTJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	static void HandlePrepareChunkInputForInjectionJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);
	
	static void HandleRegisterForChunkInputEventsJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	static void HandleOpenAndConfigureChunkInputJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);
	
	static void HandleResolveChunkInputJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	static void HandleFlushChunkInputQueueJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	static void HandleNotifyTransferCompleteOnAllChunklists(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);
	
	static void DemuxEventHandler (EVENTMGR_NFY_DATA data);

	static void GetChunkInputEventsCallback(CDISERVER_NFY_DATA *p_data);
	
	static void MmapChunkInputCallback(CDISERVER_NFY_DATA *p_data);

	static void UnmapChunkInputCallback(CDISERVER_NFY_DATA *p_data);

	static void PrepareChunkInputCallback(CDISERVER_NFY_DATA *p_data);
	
	static void TerminateChunkInputCallback(CDISERVER_NFY_DATA *p_data);
		
	static void ResolveChunkInputCallback(void                  *p_user_data,
					      XCONNECTION            xconn,
					      RESOLVE_DEVICE_RESULT *p_results,
					      int                    num_results);
			
	static void EmptyChunkInputQueueCallback(CDISERVER_NFY_DATA *p_data);
	/*ToString functions */
	    
	const char* DTTOperationToString(DTT_OPERATION operation);
	
	const char *DTTEventToString(DTT_FSM_EVENT_TYPE event);
	
	const char *DTTStateToString(DTT_FSM_STATE_TYPE state);

	void PrintDttQ();
	
	/************          MEMBERS           *************/
	/* next id we will give too an incoming chunklist  */
	uint32_t m_next_ms_chunklist_id;
	/* dtt fsm state */
	DTT_FSM_STATE_TYPE  	m_state;
	/* the item of this xcon  */
	ITEM    *m_p_item;
	/* the chunklist Q - holds incoming chunklists */
	CHUNKLIST_QUEUE_ENTRY m_chunklist_q[MS_DTT_CHUNKLIST_QUEUE_SIZE];
	/*index of the first element in the Q  */
	int m_first_in_q;
	/* index of the first elemnt in the Q we did not push yet  */
	int m_first_not_pushed_in_q;
	/* index of the next free slot in the Q */
	int m_first_free_slot_in_q;
	/* the last completed chunk id we got from the cdi server  */
	uint32_t m_last_completed_chunk_id;
			
	/* chunk input related members*/

	/* chunk input dev path  */
	char m_demux_chunk_input_dev_name[NDS_MAX_DEV_LENGTH];
	/* chunk input dev fd  */
	int m_chunk_input_fd;
	/* pointer to the chunk input buffer  */
	char    *m_p_buffer;	
	/* max chunks that the chunk input Q can hold at once  */
	uint32_t m_max_chunks_in_chunk_input_q;
	/* the chunk input dev requied alignment  */
	int m_chunk_input_required_alignment;
	/* a flag that holds info on whether we want to register to chunk input events  */
	bool m_register_demux_input_events;
	/* handle in the event mgr of the chunk input events */
	XULONG  m_demux_chunk_event_reg_handle;
	/* chunk input buffer size we got from the DTT library */
	uint32_t 	m_buffer_size;

	/* clock sync related members*/
	uint32_t m_dtt_jitter;
	
	/*static members  */
	/* config file value for the size of the chunk input Q  */
	static XLONG m_s_DemuxInputBufferMaxQueueSize;
	/* holds mapping of xcon to DTT filter  */
	static DTT_XCON_INFO 	m_s_dtt_xcon_info;
    };
    
};

#endif   /* _cplusplus_ */
#endif /* _DTT_FILTER_HPP_ */
