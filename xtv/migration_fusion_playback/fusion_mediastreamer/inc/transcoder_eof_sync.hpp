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

/** @addtogroup transcoder_eof_sync transcoder_eof_sync
 * @{
 */
/**
 * 
 * @file   transcoder_eof_sync.hpp
 * @author Shali Mor
 * @date   Tue Apr  9 19:23:05 2013
 * 
 * @brief   The goal of this filter is to monitor EOF at transcoding chain. EOF is usually raised by 
 *          buffer pump when no data is available from the disk and decoder returned with NO_FRAME_TO_PRESENT
 *          event. in transcoding chain it's not enought as data , even though decoders consumed it , 
 *          data was not sent to the client as there are still a need to push the data to the client. 
 *          this filter's goal is to identify the last chunk processed by the transcoder output buffer 
 *          and attach to it 'is_end_of_file' mark at the dest contnet header. 
 *          it is importat for the last chunk to carry the eof flag and not to receive the eof notification 
 *          thoughout a command without having any data to carry this command. 
 *          the main reason for this constrain is that we would like the last filter in the chain to pigiback 
 *          the last chunk with an indication that client disconneced . 
 * 
 *          Note: TBD for code review : 
 *                make sure transcoder filter doesn't send in any case end of file flag lit on DCH. 
 *                (for example , if flush job is called ... ) 
 * 
 * <b>Module's FSM:</b> 
 *          a. Start with E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH state. 
 *          b. Upon  EOF command recieved (sent on NO_FRAME_TO_PRESENT event received at demux filter) , 
 *             state is changed to E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED. 
 *          c. On the next RN request, state is changed to E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED, 
 *             and count is started for the amount of data carried in the RN request. 
 *          d. If for X time the amount is the same, state is changed E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT,
 *             and no more data is expected to be recieved (as the dest filter will not acknoledge the last chunk 
 *             until client is disconnected. 
 * 
 *  \htmlonly <a href="../../low_level_design/transcoder_eof_sync.mdl"> Link to FSM diagram </a> \endhtmlonly
 */


#ifndef _TRANSCODER_EOF_SYNC_HPP_
#define _TRANSCODER_EOF_SYNC_HPP_


/*****************************************************************************\
  \Include files
\*****************************************************************************/



/* includes of cpp header files */
#include "timer.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP 
{    
    class TRANSCODER_EOF_SYNC_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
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


	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/

	virtual void AttachSource(
	    _in_ ITEM         *p_item,
	    _in_ MS_SRC_PUSH  *p_src);
	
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

	/**  @brief class constructor   */
	TRANSCODER_EOF_SYNC_FILTER(_in_ ITEM            	*p_item);
	
	/** @brief class destructor     */
	virtual ~TRANSCODER_EOF_SYNC_FILTER();	


	static MS_STATUS Init(void);

	static void Term(void);

	static MS_STATUS DeclareMemory(int num_instances);

	/** 
	 * @brief notification from item that src injection stopped.
	 *        we'll start EOF detection and eventually send EOF notification.
	 *        see details in HandleSrcInjectionToStoppedEvent.
	 * 
	 * @temporal synchronous,immediate 
      	 */
	void DataInjectionStopped();
        
        /** @brief Explicitly handle the case of a growing data source being stopped.
          *        If this happens when EOF has been detected, we should terminate the connection
          *        as in the RB case (i.e. wait for client disconnection). */
        void GrowingSourceStoppedGrowing();

	/************          MEMBERS           *************/

    protected:


	/*************        DEFINTIONS         *************/

        /*when recieving MAX_EOF_COUNTER times teh same amount of data (after EOF command was received) , we issue 
          RN on that data with EOF flag. */
        static const int MAX_EOF_COUNTER=4;

        /*debug utility. mesures the time from EOF commnad until the EOF flag is actually passes to the destination. */
        static const int EOF_DEFAULT_TIMEOUT = 2000; 

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/**
	 * @brief Load global params from the configuration manager and perform sanity checks.
	 *
	 * @return MS_STATUS_OK, MS_STATUS_ERROR
	 *
	 * @temporal synchronous, immediate
	 */
	static MS_STATUS LoadConfiguration(void);

	/************          MEMBERS           *************/
	MS_SRC_PUSH     *m_p_attached_src;

	MS_DEST_PUSH    *m_p_attached_dest;

	ITEM        	*m_p_item;

	/*
	  timer to monitor for next ReadNeeded, after starting EOF detection.
	  set on DWR, canceled on RN.
	 */
	TIMER 		 m_monitor_next_read_needed_timer; 
	
        XULONG           m_start_timer_tick;   /*ancor when the timer was taken. */
    private:
	/*************        DEFINTIONS         *************/
	enum TRANSCODER_EOF_SYNC_FSM_STATE
        {
            E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID,
            E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN,   /*initial state. */
	    E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR,
            E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN, /* EOF command recieved, waiting a RN. */
            E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR, /* EOF command recieved, waiting a DWR. */
            E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED,  /* DataInjectionStopped was called */
            E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST,  /* last state , EOF was issued to dest. */
            E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST
        }; 
        enum TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE
        {
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_INVALID = 0,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_READ_NEEDED,
	    E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD,  
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_STOP_EOF_DETECTION,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESTART_EOF_DETECTION,
	    E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_SRC_INJECTION_STOPPED,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_GROWING_SOURCE_STOPPED_GROWING,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_LAST
        }; 
	struct DWR_DATA
	{
	    MS_STATUS                           ms_status;
	    const SRC_PUSH_DATA_WAS_READ_INFO   *p_info;
	};

        struct RN_DATA
        {
            const DEST_PUSH_READ_NEEDED_INFO *p_info;
        };

        struct TRANSCODER_EOF_SYNC_FSM_EVENT
        {
            TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE type;
            MS_STATUS              ms_status;
            union {
		RN_DATA      rn_data;
		DWR_DATA    dwr_data;
            }data;
        };
        
        struct STALLED_LAST_CHUNK
        {
                bool is_set;
                DEST_CONTENT_HEADER header;
        };

        TRANSCODER_EOF_SYNC_FSM_STATE    m_fsm_state;
        STALLED_LAST_CHUNK     m_stalled_last_chunk;

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

        /** 
         * @brief FSM to of this filter. 
         * 
         * @param event the entry event  to the FSM. 
         * 
         */
        MS_STATUS Fsm(_in_ 
                      TRANSCODER_EOF_SYNC_FSM_EVENT event); 

        /** 
         * @brief Set the state. this method will print the 'old' and 'new' states. 
         *
         * @param new_state state you would like to move to . 
         * 
         */
        void FsmSetState(_in_ TRANSCODER_EOF_SYNC_FSM_STATE new_state);
        
        /** 
         * @brief method to handle RN requests. 
         * 
         * @param p_read_needed_info RN info. 
         */

        MS_STATUS HandleReadNeededEvent(
            _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info); 
        
        /** 
         * @brief method to handle DWR requests. 
         * 
	 * @param ms_status_dwr DWR status.
         * @param p_data_was_read_info DWR info. 
         */
        MS_STATUS HandleDataWasReadEvent(
	    _in_ MS_STATUS                           ms_status_dwr,
	    _in_ const SRC_PUSH_DATA_WAS_READ_INFO   *p_data_was_read_info);

        /** 
         * @brief EOF command recieved from display-chunk. 
	 *        We assume that at the time we got the command there is still data to read from OUTPUT_BUFFER.
	 *        We'll start EOF detection and eventually send EOF notification to destination via DEST_CONTENT_HEADER.      
	 */
	MS_STATUS HandleEOFCommandEvent();        

        /** 
         * @brief data injection stopped notification arrived from item.
	 *        there is posibility that at the time we got the notification there is no data to read from OUTPUT_BUFFER.
	 *        we'll start EOF detection and eventually send EOF notification to destination via COMMAND (as we dont necessarily 
	 *        have data for sending it via DEST_CONTENT_HEADER), and infrom dest it should send the client the next position 
	 *        after the last sent chunk. In addition, will send notification to item.
         */
	MS_STATUS HandleSrcInjectionStoppedEvent();     

        /** @brief A growing source has been stopped; if EOF has been previously detected while the source was growing,
         *         the last RN would have been stalled. In this case we forward to dest the last RN with the EOF bit set. */
        MS_STATUS HandleGrowingSourceStoppedGrowing();
        
        /** 
         * @brief EOF command with RESET flag received. should stop EOF detection and move state back to pass_through. 
         */
	MS_STATUS HandleStopEOFDetectionEvent();

        /** 
         * @brief EOF command with RESET and EOF flags received. Should restart EOF detection and stay in the same state. 
         */        
        MS_STATUS HandleRestartEOFDetectionEvent();

	/** 
	 * @brief start EOF detection. 
	 *        we'll set a timer to monitor the next ReadNeed call and move to a new state.
	 *
	 * @param new_state - the new state to move to
	 * 
	 * @return MS_STATUS_OK 
	 * 
	 * @temporal synchronous, immediate 
	 */
        MS_STATUS StartEofDetection(_in_ TRANSCODER_EOF_SYNC_FSM_STATE new_state);

	/** 
         * @brief set m_monitor_next_read_needed_timer. 
         */
	void SetMonitorNextReadNeededTimer();
	
	/**
         * @brief cancel m_monitor_next_read_needed_timer.
         */
        void CancelMonitorNextReadNeededTimer();

	/**
	 * @brief handle RN after EOF command arrived:
	 *         1. cancel RN monitor timer.
	 *         2. In the first RN, we set the anchor for the amount of data required to be consequtive.
	 *         3. on all RN, we check whether this is the last chunk so EOF notification can be issue to dest.
	 *            the method to detect EOF:
	 *            1. if RN size is > anchor, issue RN while subtracting the anchor size.
	 *            2. if RN size = anchor, start counting and issue back DWR 0.
	 *               when the counter reaches MAX_EOF_COUNTER, issue RN with set EOF flag in DEST_CONTENT_HEADER.
	 *
	 * @pre SRC_REACHED_EOF notification was already issued.
	 *
	 * @param p_info Read needed information
	 *
	 * @return status
	 *
	 * @temporal synchronous, immediate
	 */
	MS_STATUS HandleReadNeededAfterSrcReachedEof(
            _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
	
	/**
	 * @brief timer's timeout function.
	 *        if we got here it means that for EOF_DEFAULT_TIMEOUT ms, ReadNeed was not issue.
	 *        this can imply one of two options:
	 *        1. there is no more data in OUTPUT_BUFFER.
	 *        2. there is data but something went wrong.
	 *        This case will be handled according to the current state,
	 *        which indicate whether we expect option 1 or 2.
	 * @param event event causing timer to be called
	 * @param p_timer_owner pointer to transcoder_eof_sync filter.
	 *
	 * @temporal synchronous, immediate
	 */
	static void MonitorNextReadNeededTimerTick(_in_ TIMER_EVENT event,
                                                  _in_ void *p_timer_owner);
	/**
	 * @brief sending EOF command to destination and notify item. called in case of SRC_INJECTION_STOPPED.
	 */
	void SendEofCommandToDestAndNotifyItem();

        /** @brief send the last stalled chunk set when EOF has been detected for a growing source.
          *
          * @param is_eof should we set the EOF bit in the header before sending it.
          */
        void SendStalledLastChunk(_in_ XBOOL is_eof);
        
	/************          MEMBERS           *************/
        
        /*This variable will be the amount of data to compare with upon RN after EOF command received. */
        unsigned int m_cached_pending_bytes ; 

	/* the recommended num of bytes tro chash after EOF command received. shuld take in acount dest quantum size */
	int m_recommended_num_bytes_to_cach;

        /*will count the number of times the m_cached_pending_bytes received in RN request. */
        int m_read_needed_counter_after_eof_received ; 

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    /* printing functions are not compiled in non_debug version */
    static const char *FsmEventToString(_in_ TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE fsm_event); 
    static const char *FsmStateToString(_in_ TRANSCODER_EOF_SYNC_FSM_STATE fsm_state); 
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
        
    };
    
};


#endif   /* _cplusplus_ */
#endif /* _TRANSCODER_EOF_SYNC_HPP_ */
