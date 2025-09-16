/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

    
\*****************************************************************************/

#ifndef _INDEXING_SYNC_HPP_
#define _INDEXING_SYNC_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
#include "ms_types.h"
    /* includes of c header files */ 
#ifdef __cplusplus
}
#endif
/* includes of cpp header files */
/* project include files */
#include "srcpush.hpp"
#include "destpush.hpp"
#include "timer.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP 
{
       
    class INDEXING_SYNC_FILTER: public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
    {
    public:
	
	/*************         METHODS           *************/

	/** 
	 * @brief class constructor
	 */
	INDEXING_SYNC_FILTER();
	INDEXING_SYNC_FILTER(_in_ ITEM              *p_item);
	
	/** 
	 * @brief class destructor
	 */
	virtual ~INDEXING_SYNC_FILTER();

	static MS_STATUS Init(void);
	static void Term(void);
	static MS_STATUS DeclareMemory(int num_instances);

         /************      VIRTUAL METHODS       *************/

	/** 
	 * @brief  attach filter to this filter
	 * @param p_item item which 
	 * @param type 
	 * @param p_other 
	 */
	virtual void AttachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE    type,
				  _in_ void          *p_other);
	/** 
	 * @brief 
	 * @param p_item 
	 * @param type 
	 */
	virtual void DetachFilter(_in_ ITEM           *p_item,
				  _in_ ATTACH_FILTER_TYPE    type);

	virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);

	virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);

	virtual void         Command(_in_ CMD          *p_cmd) ;

	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachDest(_in_ ITEM         *p_item,
				_in_ MS_DEST_PUSH *p_dest);
    
	virtual void DetachDest(_in_ ITEM        *p_item);
    
	virtual MS_FILTER *SrcPushCast2Filter();
	MS_SRC_PUSH         *SrcPushCast2SrcPush();
    
	virtual void Command(_in_ MS_DEST_PUSH *p_caller,
			     _in_ const SRC_CMD     *p_command);
    
	virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
			       _in_out_  SRC_PUSH_QUERY     *p_query);
    
	virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				  _in_ XULONG       num_bytes);

	virtual void DataWasRead(_in_ MS_DEST_PUSH                *p_caller,
				 _in_ MS_STATUS                   ms_status,
				 _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info);
	
	virtual void EmptyBuffersDone(
	    _in_ MS_DEST_PUSH   *p_caller,
	    _in_ MS_STATUS        ms_status);
    
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachSource(
	    _in_ ITEM         *p_item,
	    _in_ MSCPP::MS_SRC_PUSH *p_src);

	virtual void DetachSource(
	    _in_ ITEM       *p_item);

	virtual MS_FILTER *DestPushCast2Filter();

	virtual void Command(
	    _in_ MS_SRC_PUSH  *p_caller,
	    _in_ const DEST_CMD     *p_command);

	virtual void QueryProp(
	    _in_ MS_SRC_PUSH       *p_caller,
	    _in_ DEST_QUERY        *p_query);

	virtual void ReadNeeded(
	    _in_ MS_SRC_PUSH                *p_caller,
	    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

	virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);
        
	virtual void EmptyBuffers(   _in_ MS_SRC_PUSH   *p_caller);

    protected:
	
    private:
	/*************        DEFINTIONS         *************/

	/* tag & data sturcture to pass event to the FSM */
	enum INDEXING_SYNC_EVENT_TAG
	{
	    E_INDEXING_SYNC_EVENT_TAG_INVALID ,
	    E_INDEXING_SYNC_EVENT_TAG_COORDINATE_FIRST_PACKET,
	    E_INDEXING_SYNC_EVENT_TAG_COORDINATE_LAST_PACKET,
	    E_INDEXING_SYNC_EVENT_TAG_READ_NEEDED,
	    E_INDEXING_SYNC_EVENT_TAG_DATA_WAS_READ,
            E_INDEXING_SYNC_EVENT_TAG_MDI_CLBK_RECEIVED,
	    E_INDEXING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED,
	    E_INDEXING_SYNC_EVENT_TAG_ERROR_CMD,
	    E_INDEXING_SYNC_EVENT_TAG_LAST
	};
	
	struct DATA_WAS_READ_INFO
	{
	    MS_STATUS                          	ms_status;
	    SRC_PUSH_DATA_WAS_READ_INFO 	info;
	};

	struct MDI_CLBK_INFO
	{
	    XI64 		synced_packet;
	    MS_META_STATUS 	ms_meta_status;
	};


	struct INDEXING_SYNC_EVENT
	{
	    INDEXING_SYNC_EVENT_TAG tag;
	    union u
	    {
		const DEST_PUSH_READ_NEEDED_INFO      	*p_read_needed;
		DATA_WAS_READ_INFO 			 dwr_info;
		MDI_CLBK_INFO 				 mdi_clbk_info;
	    };
	    u data;	
	};
	
	enum INDEXING_SYNC_STATE
	{
	    E_INDEXING_SYNC_STATE_INVALID,
	    E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST, /*just like idle , but more meaningfull name */
	    E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET, /* after retrieving next packet , issue a call to MDI to coordinate*/
	    E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR, /* in case got error from source while waiting for cb from mdi*/
	    E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET, /* in case MDI first packet is bigger than the RN */
	    E_INDEXING_SYNC_STATE_PASS_THROUGH,
	    E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET, /* issue a call to MDI to get last packet*/
	    E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED, 
	    E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET, /* in case MDI last packet is bigger than the RN */
	    E_INDEXING_SYNC_STATE_DISCARD, /* in case MDI last packet is smaller than the RN */
	    E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR, /* in case got error from source while waiting for cb from mdi*/
	    E_INDEXING_SYNC_STATE_ERROR, /* In case got error cmd from source filter*/
	    E_INDEXING_SYNC_STATE_LAST
	}; 

	/* this msg is being used to pass context to event mgr thread */
	enum MSG_TYPE
	{
	    E_MSG_TYPE_UNDEFINED,
	    E_MSG_TYPE_COORDINATED_LAST,
	    E_MSG_TYPE_LAST   
	};

	struct COORDINATED_LAST_PACKET
	{
	    META_CONTEXT         context_handle;
	    XI64 		 packet;
	    MS_META_STATUS 	 ms_meta_status;
	};

	struct MSG
	{
	    MSG_TYPE type;
	    union 
	    {
		COORDINATED_LAST_PACKET coordinated_last_packet;
	    } data;
	};
	

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/
	void Fsm(_in_ INDEXING_SYNC_EVENT 	*p_event);
	
	void FsmChangeState(_in_ INDEXING_SYNC_STATE  new_state);
	
	/* indexing sync fsm's events handlers */
	void HandleCoordinateFirstPacketEvent(); 
	void HandleCoordinateLastPacketEvent(); 
	void HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);
	void HandleDataWasReadEvent(_in_ DATA_WAS_READ_INFO *p_dwr_info);
	void HandleCancelReadNeededEvent();
	void HandleMDICbkArrived(_in_ XI64 *p_synced_packet, _in_ MS_META_STATUS ms_meta_status); 
	void HandleErrorCmdEvent();

        /** 
	 * @brief we have cached RN , the following is possilbe
	 * 	      1. the RN can be fully servered
	 * 	      2. the RN can be partialy served
	 *	      3. the RN can not be serverd. 
	 * @pre MDI calback returned. 
	 * 
	 * @temporal synchronous, immediate
	 */
	void PushMaximumDataAllowedFromPacket();

	void PushMaximumDataAllowedTillPacket();
	void SendHitMeCmd();

	void CalcHeaderEndPacket(_in_ DEST_CONTENT_HEADER *p_header, _out_ XI64 *p_end_packet);

	void IssueDWR(_in_ XULONG num_bytes);
 
	/* mdi callbacks and notification functions */
	static void MdiCoordinateFirstAvailablePacketCompleteClbk (
	    _in_   void  *user_data,
	    _in_   const MDI_SERVER_INFO *p_info);


	static void HandleMdiCoordinateFirstPacketJob(uint32_t        job_id, 
						      JOB_OPERATION   operation,
						      void           *p_user_data);

	static void HandleWriteLastCoordinateMDIPacketJob(uint32_t        job_id, 
							  JOB_OPERATION   operation,
							  void           *p_user_data);
	
	static void HandleWaitTillLastPacketWrittenJob(uint32_t        job_id, 
						       JOB_OPERATION   operation,
						       void           *p_user_data);

	static void MdiCoordinateLastRecordedPacketCompleteClbk (
	    _in_ META_CONTEXT 		context_handle,
	    _in_ META_PACKET_NUM 	stop_packet_number,
	    _in_ META_STATUS 		meta_status);


	static void WaitCoordinateLastPacketTimerTick(    
	    _in_ TIMER_EVENT event,
	    _in_ void *p_timer_owner);

	void NotifyLastPacketWasWritten();
    
	/** 
	 * @brief cb on event mgr, after context switch 
	 * 
	 * @param nfy_data 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
	static void EventMgrCallback(_in_ EVENTMGR_NFY_DATA nfy_data);

	/** 
	 * @brief print indexing sync event 
	 */
	const char *EventToString(INDEXING_SYNC_EVENT_TAG tag); 
	/** 
	 * @brief print indexing sync state 
	 */
	const char *StateToString(INDEXING_SYNC_STATE state); 
    
	/************          MEMBERS           *************/
	MS_SRC_PUSH     *m_p_attached_src;
	MS_DEST_PUSH    *m_p_attached_dest;
	ITEM        	*m_p_item;

	INDEXING_SYNC_STATE 	m_state; 
	/* save from command passing through the filter*/
	XULONG 			m_jump_interval_packet; 

	XI64 				m_first_availble_packet_reported64;
	/* synced packet with MDI for recording edge (first or last - depends on state)*/
	XI64                    	m_synced_packet;
	DEST_PUSH_READ_NEEDED_INFO   	m_stalled_read;
	XULONG 				m_waiting_dwr_till_eof;

	/* timer in order to give up on getting the coordinated_last_packet */
	TIMER m_wait_coordinated_last_packet_timer;
	
	/* Note: m_synced_first_available_packet is relative to the start of the media connection */
	XI64                    	 m_synced_first_available_packet;

	bool m_last_packet_was_written;
	bool m_should_notify_last_packet_was_written;

    };
    
};



#endif // __cplusplus

#endif /* _INDEXING_SYNC_HPP_*/
