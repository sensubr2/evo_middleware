/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

    
\*****************************************************************************/

#ifndef _DIAGNOSTIC_HPP_
#define _DIAGNOSTIC_HPP_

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
    class DIAGNOSTIC_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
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

	/** 
	 * @brief class constructor
	 *
	 */
	DIAGNOSTIC_FILTER(_in_ ITEM            	*p_item);
	
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~DIAGNOSTIC_FILTER();	

	static MS_STATUS Init(void);
	static void Term(void);
	static MS_STATUS DeclareMemory(int num_instances);

	/************          MEMBERS           *************/



    protected:

	/* for streaming monitor */
	typedef enum _DIAG_STREAMING_OP
	{
	    E_DIAG_STREAMING_OP_INVALID= 0,
	    E_DIAG_STREAMING_OP_RN,
	    E_DIAG_STREAMING_OP_DWR,
	    E_DIAG_STREAMING_OP_LAST
	}DIAG_STREAMING_OP;
	
	typedef struct _STREAMING_MONITOR
	{
	    bool      is_on;      /* indicate if monitor is activated */
	    XULONG    left_bytes_to_complete;  /* amount of bytes left to CDI to complete */
	    bool      is_eof;   /* indicate if EOF was received from BP */
	    DIAG_STREAMING_OP  last_opr; /* save last streaming operation ( RN or DWR) */
	    TIMER     timer;              /* timer to wait for CDI / buffer pump notification
					     if timer ticked print streaming stuck error */
	    XULONG    buffer_capacity;         /* according to item */
	}STREAMING_MONITOR;

	/*************        DEFINTIONS         *************/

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
	static void WaitEdgeNotificationTimerTick(
	    _in_ TIMER_EVENT event,
	    _in_ void *p_timer_owner);
	
	void HandleWaitEdgeNotificationTimerTick();	   
	
	/**
	 * @brief timer's timeout function
	 *
	 * @param event event causing timer to be called
	 * @param p_timer_owner pointer to diagnostic filter
	 *
	 * @temporal synchronous, immediate
	 */
	static void InjectionBitrateTimerTick(
	    _in_ TIMER_EVENT event,
	    _in_ void *p_timer_owner);
	
	/**
	 * @brief timer's timeout function
	 *
	 * @param event event causing timer to be called
	 * @param p_timer_owner pointer to diagnostic filter
	 *
	 * @temporal synchronous, immediate
	 */
	static void StreamingMonitorTimerTick(
	    _in_ TIMER_EVENT event,
	    _in_ void *p_timer_owner);

	void HandleStreamingMonitorTimerTick();	   

	/**
	 * @brief initialize streaming monitor timer's parameters 
	 * @temporal synchronous, immediate
	 */
	void ClearStreamingMonitorInfo();
 
	/**
	 * @brief set or cancel streaming monitor timer according to the speed change
	 *
	 * @param old_speed
	 * @param new_speed
	 *
	 * @temporal synchronous, immediate
	 */
	void UpdateStreamingMonitorTimer(XLONG old_speed, XLONG new_speed);
	/**
	 * @brief clear the internal informationm.
	 1. if wait_edge_notification_timer is set, cancel it
	 2. check the current injection bitrate, if it's too high print error msg
	 3. reset the params for injection_bitrate_timer.
	 4. if injection_bitrate_timer is set, cancel it and set it again.
	 * @pre  set speed or set position was identified
	 *
	 *
	 * @temporal synchronous, immediate
	 */
	void ClearInfo();	

	/**
	 * @brief calculate the injection bitrate = (num_injected_bytes*8 )/InjectionBitrateRefreshTimeout
	 if the bitrate is bigger then the warn value - print error msg
	 *
	 *
	 * @temporal synchronous, immediate
	 */
	void CheckInjectionBitrate();


	/************          MEMBERS           *************/
	MS_SRC_PUSH     *m_p_attached_src;
	MS_DEST_PUSH    *m_p_attached_dest;
	ITEM        	*m_p_item;

	TIMER 		 m_wait_edge_notification_timer; /* timer to wait for edge notification
							  if timer ticked and didn't got the
							  notification, print error*/
	TIMER 		 m_injection_bitrate_timer; /* periodic timer to check the injection
						     bitrate since last timer tick*/
	XULONG 		 m_num_injected_bytes;	/* number of bytes that were injected since the last timer tick*/
	XBOOL 		 m_should_set_injection_timer; /* for setting injection bitrate
							set to true in construct or after set position/speed */
	XLONG 		 m_speed; /* save playback speed, in order to disable EOF timer_event when playback speed is 0 */

	static XLONG 	EdgeNotificationDelay; /* after EdgeNotificationDelay timeout,
						  print error that we didn't recive Edge */
	static XLONG 	InjectionBitrateRefreshTimeout; /* check the injection bitrate every timeout */
	static XLONG 	InjectionBitrateWarnValue; /* if injection bitrate > InjectionBitrateWarnValue print error */

	/* streaming monitor members  */
	STREAMING_MONITOR  m_streaming_monitor; /* holds monitor info and timer */
	static XLONG 	StreamingMonitorTimeout ; /* timeout (in ms) to indicate streaming is stuck */
	static XLONG 	StreamingMonitorBuffThresholdPercentage ; /* buffer threshold (percentage) to indicate buffering is stuck */
	
    private:
	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/
    
	/* job */
	static void HandleStartDiagnosticTimeoutJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	void UndoStartDiagnosticTimeoutJob();
	void DoStartDiagnosticTimeoutJob();

	static const char *DiagStreamingOpToString(_in_ DIAG_STREAMING_OP diag_stream_opr);

	/************          MEMBERS           *************/

	    
    };
    
};


#endif   /* _cplusplus_ */
#endif /* _DIAGNOSTIC_FILTER_HPP_ */

