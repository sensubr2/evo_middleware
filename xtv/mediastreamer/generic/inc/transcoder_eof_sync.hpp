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


/**
 * @brief Set by the application , it will information that data
 *  is growing or not (content is from live feed or recorded content)
 *
 * @param new status system is going to move
 */

    virtual void SetGrowingStatus(XBOOL growing_status);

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

	/**
	 * @brief timer's timeout function.
	 *
	 * @param event event causing timer to be called
	 * @param p_timer_owner pointer to diagnostic filter.
	 *
	 * @temporal synchronous, immediate
	 */

	static void WaitEdgeNotificationTimerTick(_in_ TIMER_EVENT event,
                                                  _in_ void *p_timer_owner);


	/************          MEMBERS           *************/
	MS_SRC_PUSH     *m_p_attached_src;

	MS_DEST_PUSH    *m_p_attached_dest;

	ITEM        	*m_p_item;

	TIMER 		 m_wait_edge_notification_timer; /* timer to wait for edge notification
							  if timer ticked and didn't got the
							  notification, print error*/

        XULONG           m_start_timer_tick;   /*ancor when the timer was taken. */

    private:
	/*************        DEFINTIONS         *************/
        enum TRANSCODER_EOF_SYNC_FSM_STATE
        {
            E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID,
            E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH,   /*initial state. */
            E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED, /*moved when EOF command recieved. */
            E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED,  /*move to this state upon the first RN received after EOF commnad*/
            E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT,  /*last state , EOF was issued to dest. */
            E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING,   /* Once data is grwoing aka Live streaming  */
            E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST
        };
        enum TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE
        {
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_INVALID = 0,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_READ_NEEDED,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESET_EDGE_OF_FILE,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_GROWING,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_STOP_GROWING,
            E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_LAST
        };

        struct TRANSCODER_EOF_SYNC_FSM_EVENT
        {
            TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE type;
            MS_STATUS              ms_status;
            union {
	        const DEST_PUSH_READ_NEEDED_INFO         *p_read_needed_info;
	        const SRC_PUSH_DATA_WAS_READ_INFO        *p_data_was_read_info;
	    } data;
        };

        TRANSCODER_EOF_SYNC_FSM_STATE    m_fsm_state;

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
         * @brief  Recieved the first RN after the EOF command.
         *         we will set a timer to mesure the amount of time passes since receiving the command till we get the
         *         stage where eof is notified to dest. the reason for modeling the first RN and all others in diferent state is
         *         to enable better seperation of the required actions.
         *         In the first RN , we take timer , set the ancor for the amount of data required to be consequtive , and start counting.
         *         on all other RN , we should simply compare the counter to MAX. .  - TBD for code review : do we  really need this state ?
         *
         * @param p_info the read needed
         */
        MS_STATUS HandleFirstRNAfterEOFCmdReceived(
            _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);


        /**
         * @brief We have already handled at least one RN after EOF commnad.
         *        we still didn't reach the max counter to send it to the client.
         *        the counter increases upon consecutive RN level.
         * @param p_info Read needed information
         */

        MS_STATUS HandleRNWhilePendingEOFToBeIssued(
            _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

	 /**
         * @brief  Recieved the first RN after the EOF is sent to Dest filter.
         *
         * @param p_info the read needed
         */
        MS_STATUS HandleRNAfterEOFIsSent(
            _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

        /**
         * @brief EOF command recieved from display-chunk. we'll set a timeout and move to a new state.
         */

        MS_STATUS HandleEOFCommandArrived();

        /**
         * @brief EOF command with RESET flag received. should reset current EOF state back to pass_through.
         */

        MS_STATUS HandleResetEOFEvent();

        /**
         * @brief method to handle data was read event.
         *
         * @param p_data_was_read_info DWR info.
	 * @param ms_status status of the DWR event
         */

        MS_STATUS HandleDataWasReadEvent(
					 _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_data_was_read_info,
					 _in_ MS_STATUS ms_status);


	/**
	 * @brief Check if EOF needs to be sent to Dest Filter or not.
	 *
	 * @param address to eof variable to set
	 *
	 * @temporal synchronous, immediate
	 */
	 void ShouldSendEofCmdToDest(XBOOL *is_end_of_file);

    /**
     * @brief Growing event is recieved, should handle all the states for EOF
     *
     */
    MS_STATUS HandleContentGrowingEvent(void);

    /**
     * @brief Growing not event is recieved, should handle all the states for EOF
     *
     */
    MS_STATUS HandleContentStopGrowingEvent(void);

    /**
     * @brief Cancel current notification running if any
     *
     */
    void CancelNotificationTimerIfRequired(void);

	/************          MEMBERS           *************/

	static XBOOL DetectEofBasedOnPts;
        /*This variable will be the amount of data to compare with upon RN after EOF command received. */
        unsigned int m_cached_pending_bytes ;

	/* the recommended num of bytes tro chash after EOF command received. shuld take in acount dest quantum size */
	int m_recommended_num_bytes_to_cach;

        /*will count the number of times the m_cached_pending_bytes received in RN request. */
        int m_read_needed_counter_after_eof_received ;

		bool        m_is_playing_from_rb;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    /* printing functions are not compiled in non_debug version */
    static const char *FsmEventToString(_in_ TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE fsm_event);
    static const char *FsmStateToString(_in_ TRANSCODER_EOF_SYNC_FSM_STATE fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    };

};


#endif   /* _cplusplus_ */
#endif /* _TRANSCODER_EOF_SYNC_HPP_ */

