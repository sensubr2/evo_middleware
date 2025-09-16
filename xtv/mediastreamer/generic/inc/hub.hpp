/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Hub filter header file.
  This filter is in charge of:

  ===========================================================================
  VSS file:    $Workfile:  $    $Revision: 1.1 $
  VSS last change:    $Author: akatz $    $Date: 2011/10/20 10:10:47 $    $Modtime: $

\*****************************************************************************/

#ifndef HUB_HPP
#define HUB_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C"
{
#endif
    /* includes of c header files */
#include "ms_types.h"

#ifdef __cplusplus
}
#endif

/* includes of cpp header files */
#include "buffer_mgr.hpp"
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

    /* hub filter object */
    class HUB_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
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
	virtual void GetPosition(_in_ GET_POSITION_METHOD      		method,
				 _in_ FILTER_GET_POSITION_CALLBACK  	callback,
				 _in_ void                              *p_user_data);
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachDest(_in_ ITEM         *p_item,
				_in_ MS_DEST_PUSH *p_dest);

	virtual void DetachDest(_in_ ITEM        *p_item);

	virtual MS_FILTER *SrcPushCast2Filter();
	MS_SRC_PUSH *SrcPushCast2SrcPush();

	virtual void Command(_in_ MS_DEST_PUSH 	*p_caller,
			     _in_ const SRC_CMD *p_command);

	virtual void QueryProp(_in_ MS_DEST_PUSH       	*p_caller,
			       _in_out_  SRC_PUSH_QUERY *p_query);

	virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				  _in_ XULONG       num_bytes);

	virtual void DataWasRead(
	    _in_ MS_DEST_PUSH                		*p_caller,
	    _in_ MS_STATUS                  	 	 ms_status,
	    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);

	virtual void EmptyBuffersDone(
	    _in_ MS_DEST_PUSH   *p_caller,
	    _in_ MS_STATUS       ms_status);
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachSource(
	    _in_ ITEM         		*p_item,
	    _in_ MSCPP::MS_SRC_PUSH  	*p_src);

	virtual void DetachSource(
	    _in_ ITEM         *p_item);

	virtual MS_FILTER *DestPushCast2Filter();

	virtual void Command(
	    _in_ MS_SRC_PUSH  	*p_caller,
	    _in_ const DEST_CMD *p_command);

	virtual void QueryProp(
	    _in_ MS_SRC_PUSH       *p_caller,
	    _in_ DEST_QUERY        *p_query);

	virtual void ReadNeeded(
	    _in_ MS_SRC_PUSH                		*p_caller,
	    _in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_info);

	virtual void EmptyBuffers(
	    _in_ MS_SRC_PUSH   *p_caller);

	virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);


	/*************         METHODS           *************/

	static MS_STATUS Init(void);
	static void Term(void);
	static MS_STATUS DeclareMemory(int num_instances);
	void SetItemRunningJobs(_in_ ITEM *p_item);

	/**
	 * @brief class constructor
	 *
	 */
	HUB_FILTER(_in_ ITEM            	*p_item);

	/**
	 * @brief class destructor
	 *
	 */
	virtual ~HUB_FILTER();

	/************          MEMBERS           *************/


    protected:
	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/************          MEMBERS           *************/

    private:

	/*************     NEASTED CLASS         *************/
	class BUFFER_INFO : public TRACE_ASSOCIATION, private virtual MSCPP::NonCopyable
	{
	public:

	    /*************        DEFINTIONS         *************/

	    /************      VIRTUAL METHODS       *************/

	    /*************         METHODS           *************/

	    /**
	     * @brief class constructor
	     */
	    BUFFER_INFO();

	    /**
	     * @brief class destructor
	     */
	    virtual ~BUFFER_INFO();


	    /**
	     * @brief print the buffer
	     */
	    void Print();

	    /**
	     * @brief update the buffer info with the given header
	     * @param p_header the header to add
	     *
	     * @return
	     * @temporal synchronous, immediate
	     */
	    MS_STATUS AddHeader(_in_ const DEST_CONTENT_HEADER 	*p_header);


	    /**
	     * @brief trim the buffer info with the given offset
	     * @param bytes_read
	     *
	     * @return
	     * @temporal synchronous, immediate
	     */
	    MS_STATUS Trim(_in_ XULONG bytes_read);

	    /**
	     * @brief generate header from buffer info from the given offset
	     *
	     * @param offset offset to generate from
	     * @param p_header output generated header
	     *
	     * @return
	     * @temporal synchronous, immediate
	     */
	    MS_STATUS GenerateHeaderByOffset(_in_ XULONG offset, _out_ DEST_CONTENT_HEADER *p_header);

	    /**
	     * @brief set initial paramter of the buffer - capacity & base address
	     *
	     * @param buffer_capacity
	     * @param buffer_address
	     *
	     * @return error in case setting more then once
	     * @temporal synchronous, immediate
	     */
	    MS_STATUS SetBufferInfo(_in_ XULONG buffer_capacity, _in_ char * buffer_address);

	    /**
	     * @brief Gets the maximum number of the bytes that the buffer can hold.
	     *
	     * @return
	     * @temporal synchronous, immediate
	     */
	    XULONG GetBufferCapacity();

	    /**
	     * @brief Gets the maximum number of the bytes that the buffer can hold.
	     *
	     * @return
	     * @temporal synchronous, immediate
	     */
	    XULONG GetBufferSize();


	    /**
	     * @brief Gets the next data address number of the bytes currently in the buffer.
	     *
	     * @return
	     * @temporal synchronous, immediate
	     */
	    XULONG GetNextAlignOffset(XULONG alignment_bytes);

	    /**
	     * @brief
	     *
	     * @param offset
	     * @param p_first_packet_number
	     *
	     * @return
	     * @temporal synchronous, immediate
	     */
	    MS_STATUS CalcFirstPacketNumberByOffset(_in_ XULONG offset, _out_ XI64 *p_first_packet_number);
	    /************          MEMBERS           *************/
	protected:

	    /*************        DEFINTIONS         *************/

	    /************      VIRTUAL METHODS       *************/

	    /*************         METHODS           *************/

	    /************          MEMBERS           *************/

	private:
	    /*************        DEFINTIONS         *************/

	    /************      VIRTUAL METHODS       *************/

	    /*************         METHODS           *************/

	    /************          MEMBERS           *************/

	    BUFFER_MGR  	m_buffer;

	    MS_PACKET_NUMBER  	m_first_packet_number;	/*first packet number matching to p_src */
	};


	/*************        DEFINTIONS         *************/
	static const int MAX_DEST_NUMBER=20;

	enum DEST_STATE
	{
	    E_DEST_STATE_INVALID,
	    E_DEST_STATE_IDLE,
	    E_DEST_STATE_WAITING_RN,
	    E_DEST_STATE_WAITING_DWR,
	    E_DEST_STATE_CANCELING,
	    E_DEST_STATE_ERROR,
	    E_DEST_STATE_THRESHOLD_CROSSED_CANCELING,
	    E_DEST_STATE_THRESHOLD_CROSSED_IDLE,
	    E_DEST_STATE_LAST,
	};

	struct DEST_INFO
	{
	    MS_DEST_PUSH    	*p_dest;
	    ITEM        	*p_item;
	    /* Read requirements */
	    XULONG 		 quantum_size_bytes;
	    XULONG 		 alignment_bytes;
	    XULONG 		 read_timeout;
	    bool 		 should_ignore_condition;
	    bool        did_pumping_undone;
	    DEST_STATE 	state;
	    uint32_t 	time_rn_was_issued;
	    XULONG 	offset;
	    XULONG 	bytes_waiting_dwr;
	    XI64        initial_packet_offset;
	    XULONG  buffer_threshold_crossed_percentage;
	    XULONG  buffer_threshold_crossed_time_factor; /*if destination is stuck and RN is not issued till (readtimeoput*TimeFactor) then raise threshold crossed */
	    /* Max bytes to push in each chunk header. Derived as minimum of config MaxRecommendedBytesForLiveToNet(config only for LiveToNet) and dest buffer size */
	    XULONG          max_push_bytes; /* Zero indicates no limit */

	    /* Minimum data required in buffer to Push even if not enough time crossed */
	    XULONG      min_push_bytes;

	};

	/* hub filter FSM state */
	enum HUB_STATE
	{
	    E_HUB_STATE_INVALID = 0,
	    E_HUB_STATE_IDLE,
	    E_HUB_STATE_SINGLE_DEST_WAITING_RN,
	    E_HUB_STATE_SINGLE_DEST_WAITING_DWR,
	    E_HUB_STATE_MULTIPLE_DEST_WAITING_RN,
	    E_HUB_STATE_LAST
	};

	enum HUB_EVENT_TAG
	{
	    E_HUB_EVENT_TAG_INVALID = 0,
	    E_HUB_EVENT_TAG_DATA_WAS_READ,
	    E_HUB_EVENT_TAG_READ_NEEDED,
	    E_HUB_EVENT_TAG_CANCEL_READ_NEEDED,
	    E_HUB_EVENT_TAG_DEST_COMMAND,
	    E_HUB_EVENT_TAG_LAST
	};

	struct HUB_EVENT_DATA_WAS_READ
	{
	    MSCPP::MS_DEST_PUSH         	*p_caller;
	    MS_STATUS                    	 ms_status;
	    const SRC_PUSH_DATA_WAS_READ_INFO  	*p_info;
	};

	struct HUB_EVENT_DEST_COMMAND
	{
	    MSCPP::MS_DEST_PUSH *p_caller;
	    const SRC_CMD	*p_command;
	};

	struct HUB_EVENT
	{
	    HUB_EVENT_TAG tag;
	    union
	    {
		HUB_EVENT_DATA_WAS_READ 	      	*p_data_was_read;
		const DEST_PUSH_READ_NEEDED_INFO      	*p_read_needed;
		HUB_EVENT_DEST_COMMAND 			*p_dest_command;
	    } u;
	};

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/* hub fsm */
	void HubFsm(_in_ HUB_EVENT 	*p_event);

	void HubFsmSetState(_in_ HUB_STATE  new_state);

	XCONNECTION GetDestXconnection(_in_ int index);

	XBOOL CheckStreamThresholdCrossedPerDest(_in_ int index);

	XBOOL HandleThresholdCrossedErrorPerDest(_in_ int index );
	/* hub fsm's events handlers */
	void HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

	void HandleDataWasReadEvent(_in_ HUB_EVENT_DATA_WAS_READ   *p_data_was_read);

	void HandleCancelReadNeededEvent();

	void HandleDestCommandEvent(_in_ HUB_EVENT_DEST_COMMAND   *p_dest_command);

	/* helper functions */
	bool IsEnoughTimePassed(_in_ int index);
	bool IsEnoughTimePassedToRaiseThresholdCrossed(_in_ int index);

	bool IsStillEnoughDataToPush(_in_ int arr_index);

	MS_STATUS TrimHeaderToPushQuantomSize(_in_out_ DEST_CONTENT_HEADER 	*p_header,
					      _in_ XULONG 			 quantum_size_bytes);

	/* Trim Header if destination is LIVE_TO_NET and header bytes exceed recommended Max Bytes configured */
	void TrimHeaderToMaxPushBytes(_in_out_ DEST_CONTENT_HEADER *p_header, _in_ int index);

	void IssueDWR(_in_ MS_STATUS ms_status);

	void CalcMinPushingParams(_out_ XULONG *p_min_quntum, _out_ XULONG *p_min_read_timeout);

	void CalcMinOffset(_out_ XULONG *p_min_offset);

	void HandleReadRequiermentsCmd(_in_ MSCPP::MS_DEST_PUSH   	*p_caller,
				       _in_ const SRC_CMD  		*p_command);

	/* functions per dest*/
	/* return true iff issued RN per dest */
	void IssueRNPerDest(_in_ int index, _in_ DEST_PUSH_READ_NEEDED_INFO read_needed_info);
	bool ShouldIssueRNPerDest(_in_ int index,_in_ XBOOL should_consume_all_data, _out_ DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

	void DestSetState(_in_ int index, _in_ DEST_STATE  new_state);

	void DestRaiseError(_in_ int index, _in_ MS_STATUS status);

	MS_STATUS AdvanceOffsetPerDest(_in_ int 				 index,
				       _in_ const SRC_PUSH_DATA_WAS_READ_INFO  	*p_info);

	MS_STATUS GenerateHeaderToPush(_in_ int 			 index,
				       _out_ DEST_CONTENT_HEADER 	*p_header);

	void HandleDWRPerDest(_in_ int 					 index,
			      _in_ const SRC_PUSH_DATA_WAS_READ_INFO  	*p_info);

	/* helper function for dest info array */

	MS_STATUS AddDestToArray(_in_ ITEM *p_item,
				 _in_ MS_DEST_PUSH *p_attached_dest);
	MS_STATUS RemoveDestFromArray(_in_ ITEM *p_item);
	MS_STATUS FindDestInArray(_in_ MS_DEST_PUSH *p_attached_dest,
				  _out_ int *p_index);
	MS_STATUS FindDestInArray(_in_ ITEM *p_item,
				  _out_ int *p_index);
	void ClearDestInfo(_in_ int index);

	static void HandleEnablePumpingJob(uint32_t        job_id,
					   JOB_OPERATION   operation,
					   void           *p_user_data);
	static void HandlePumpingWithoutConditionJob(uint32_t        job_id,
						     JOB_OPERATION   operation,
						     void           *p_user_data);
	static MS_STATUS LoadConfiguration(void);

	void SendHitMeCmd();
	XBOOL IsAnyDestStateWaitingDWR();

	/* Printing functions (not compiled in non_debug version) */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	const char *DestStateToString(_in_ DEST_STATE dest_state);
	const char *HubStateToString(_in_ HUB_STATE hub_state);
	const char *HubEventToString(_in_ HUB_EVENT_TAG hub_event_tag);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1) */

	/************          MEMBERS           *************/

	MS_SRC_PUSH     *m_p_attached_src;
	ITEM 		*m_p_item_running_jobs;

	/* FSM state of the hub filter */
	HUB_STATE     	 m_hub_state;
	/* data structure for all dest info */
 	DEST_INFO 	m_dest_info_array[MAX_DEST_NUMBER];
        int             m_dest_counter;
	BUFFER_INFO 	m_buffer_info;
	/*Set to True on moving from multiple to single dest.reset on RN due to hit me.
	 * if flag is set then RN will be handled based on the destnation states like waiting DWR or RN.
	 */
	XBOOL m_did_move_from_multiple_to_single;

        /*Set to True when attaching second destination, in order to make sure error will be raised by hub from this stage
	 * (i.e. error handling as in multiple destination mode). This flag will be set to False, when HandleDestCommandEvent
	 * will be called for second destination, or when detach will be called for second destination
	 */
	XBOOL m_did_move_from_single_to_multiple;

    static XULONG MaxRecommendedBytesForLiveToNet;

};

}; // namespace

#endif // __cplusplus

#endif /* HUB_HPP */
