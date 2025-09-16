/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Sync filter header file.
  This filter is in charge of:
  Making sure that content will pass through the demux/descrambler only if
  a specific condition (related to stream-sync) is fulfilled.
    
\*****************************************************************************/

#ifndef _STREAMING_SYNC_HPP_
#define _STREAMING_SYNC_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif
#include "ms_types.h"    /* includes of c header files */ 
#ifdef __cplusplus
}
#endif
/* includes of cpp header files */
#include "ms_utils.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
#include "timer.hpp"   /* for the TIMER object */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP 
{
       
/* sync filter object */
    class STREAMING_SYNC_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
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
	virtual void Command(_in_ CMD          *p_cmd) ;
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachDest(_in_ ITEM         *p_item,
				_in_ MS_DEST_PUSH *p_dest);
	
	virtual void DetachDest(_in_ ITEM        *p_item);
	
	virtual MS_FILTER *SrcPushCast2Filter();
	
	virtual void Command(_in_ MS_DEST_PUSH *p_caller,
			     _in_ const SRC_CMD      *p_command);
	
	virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
			       _in_out_  SRC_PUSH_QUERY     *p_query);
	
	virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				  _in_ XULONG       num_bytes);
	
	virtual void DataWasRead(
	    _in_ MS_DEST_PUSH                		*p_caller,
	    _in_ MS_STATUS                  		 ms_status,
	    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);

	virtual void EmptyBuffersDone(
	    _in_ MS_DEST_PUSH   *p_caller,
	    _in_ MS_STATUS       ms_status);
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachSource(
	    _in_ ITEM         *p_item,
	    _in_ MSCPP::MS_SRC_PUSH  *p_src);
	virtual void DetachSource(
	    _in_ ITEM         *p_item);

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
	
	virtual void EmptyBuffers(
	    _in_ MS_SRC_PUSH   *p_caller);
	
	virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);
	
	/*************         METHODS           *************/

	/** 
	 * @brief class constructor
	 *
	 */
	STREAMING_SYNC_FILTER(_in_ ITEM            	*p_item);
	
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~STREAMING_SYNC_FILTER();

	/** 
	 * @brief Initializes static data of STREAMING_SYNC_FILTER class
	 * 
	 * @temporal synchronous, immediate 
	 */
	static MS_STATUS Init(void);

	/** 
	 * @brief Terminates the STREAMING_SYNC_FILTER class
	 * 
	 * @temporal synchronous, immediate 
	 */
	static void Term(void);

	/** 
	 * @brief Uses Memory Manager to declare any additional memory required by
		the object, e.g. for dynamic allocation of polymorphic objects.
	 * 
	 * @param num_instances 
	 * 
	 * @return MS_STATUS_OK if ok, other if error
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 */
	static MS_STATUS DeclareMemory(int num_instances);

	/** 
	 * @brief Updates the current sync number inside the STREAMING_SYNC_FILTER object
	 * 
	 * @param current_sync_num the new sync number
	 * 
	 * @temporal synchronous, immediate 
	 */
	MS_STATUS SetSyncNumber(
	    _in_ int current_sync_num);

	void SendStalledCommand();

	/************          MEMBERS           *************/

    private:
	/*************        DEFINTIONS         *************/

	/* sync filter FSM state */
	enum STREAMING_SYNC_STATE
	{
	    E_STREAMING_SYNC_STATE_INVALID = 0,
	    /* normal state: passthrough, as long as ReadNeeded's sync_num equals the current sync number */
	    E_STREAMING_SYNC_STATE_PASS_THROUGH,
	    /* stalling ReadNeeded and DataWasRead because ReadNeeded's sync_num is higher than current sync number */
	    E_STREAMING_SYNC_STATE_STALLED,
	    /*discarding ReadNeeded because ReadNeeded's sync_num is lower than current sync number */
	    E_STREAMING_SYNC_STATE_DISCARD,
	    /*discarding ReadNeeded because ReadNeeded's sync_num is lower than current sync number, 
	      and also stalling DEST_FINISHED_CONSUMING_DATA arrived from dest */
	    E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED,
	    /* waiting dest to complete cancelReadNeeded operation and meanwhile - aggregating DataWasRead */
	    E_STREAMING_SYNC_STATE_CANCELING,
	    /* error state (no recovery) */
	    E_STREAMING_SYNC_STATE_ERROR,
	    E_STREAMING_SYNC_STATE_LAST
	};
	
	enum STREAMING_SYNC_EVENT_TAG
	{
	    E_STREAMING_SYNC_EVENT_TAG_INVALID = 0,
	    E_STREAMING_SYNC_EVENT_TAG_DATA_WAS_READ,
	    E_STREAMING_SYNC_EVENT_TAG_READ_NEEDED,
	    E_STREAMING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED,
	    E_STREAMING_SYNC_EVENT_TAG_LAST
	};
	
	struct STREAMING_SYNC_EVENT_DATA_WAS_READ
	{
	    MS_STATUS                    ms_status;
	    SRC_PUSH_DATA_WAS_READ_INFO  info;
	};
	
	struct STREAMING_SYNC_EVENT
	{
	    STREAMING_SYNC_EVENT_TAG tag;
	    union
	    {
		const STREAMING_SYNC_EVENT_DATA_WAS_READ 	      *p_data_was_read;
		const DEST_PUSH_READ_NEEDED_INFO      *p_read_needed;
	    } u;
	};

	/************      VIRTUAL METHODS       *************/
	/*************         METHODS           *************/
	/* sync fsm */
	void SyncFsm(_in_ STREAMING_SYNC_EVENT 	*p_event);
	
	void SyncFsmChangeState(_in_ STREAMING_SYNC_STATE  new_state);
	
	/* sync fsm's events handlers */
	void HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);
	
	void HandleDataWasReadEvent(_in_ const STREAMING_SYNC_EVENT_DATA_WAS_READ   *p_data_was_read);
	
	void HandleCancelReadNeededEvent();
	
	
	/* Internal functions */
	void SendReadNeeded(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
	
	void CreateAndSendDataWasRead(_in_ MS_STATUS        ms_status,
				      _in_ XULONG 		num_bytes_to_report);
	
	void ReadNeededRequiredAction(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
	
	void DataWasReadRequiredAction(_in_ MS_STATUS                         ms_status, 
				       _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info);

	static void DestFinishedCommandStalledTimerTick (_in_ TIMER_EVENT       event,
							 _in_ void              *p_timer_owner);


	/* Printing functions (not compiled in non_debug version) */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	static const char *SyncStateToString(_in_ STREAMING_SYNC_STATE sync_state);
	static const char *SyncEventToString(_in_ STREAMING_SYNC_EVENT_TAG sync_event_tag);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


	/************          MEMBERS           *************/
	MS_SRC_PUSH     	*m_p_attached_src;
	MS_DEST_PUSH    	*m_p_attached_dest;
	ITEM        	*m_p_item;
	
	/* FSM state of the sync filter */
	STREAMING_SYNC_STATE     	 	 m_sync_state;
	
	/* current sync number (to be checked against the data-stream's sync-number and to toggle the 'tap'-state accordingly) */
	int                          m_sync_num;
	
	/* holds number of bytes that were pushed, and still DataWasRead was not received on them from dest */
	XULONG                       m_pushed_bytes_in_dest;
	
	/* holds number of bytes that were pushed, and DataWasRead was received
	   from dest filter, but they were still unreported to the source filter */
	XULONG                       m_unreported_read_bytes;
	    
	/* This timer is used when DEST_FINISHED_CONSUMING_DATA command arrives from dest, while the current state is E_STREAMING_SYNC_STATE_DISCARD.
	   In this case we are stalling the command, as long as the data is still discarded or no data is received during the timer's interval. 
	   This is required in order to aviod EOF event to be raised by BufferPump, due to EOF flags inside "old-and-irrelevant" chunks */
	TIMER                        m_stalling_finished_cmd_timer;

	/* A command from dest (DEST_FINISHED_CONSUMING_DATA) might be stalled by this filter */
	SRC_CMD                      m_stalled_cmd_from_dest;	    
    };
    
};
#endif // __cplusplus

#endif /* _STREAMING_SYNC_HPP_ */
