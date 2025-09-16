/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: OutputBuff filter header file

  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef OUTPUTBUFF_H
#define OUTPUTBUFF_H

/* #define OUTPUTBUFF_PRINTOUTS */
/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */

#include "buffer_mgr.hpp"
#include "item.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include "ms_port.h" /* for NDS_MAX_DEV_LENGTH */
#include "ms_utils.hpp"
#include "ms_types.h"
#ifdef __cplusplus
}
#endif

#include "hfifo.hpp"
#include "destpush.hpp"
#include "srcpush.hpp"
#include "event_mgr.hpp"
#include "cdi_server.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Defines how many jobs the outputbuff filter should monitor.
   This should be the maximum of all children of this filter.
   Today the filter has around 7 jobs, if jobs are added the define
   should have a larger value to make sure all jobs can be monitored
   in the m_jobs_status array */
#define OUTPUTBUFF_FILTER_MAX_JOBS 15


/* remux FSM states */
enum OUTPUTBUFF_FSM_STATE
{
    E_OUTPUTBUFF_FSM_STATE_INVALID,
    E_OUTPUTBUFF_FSM_STATE_IDLE,
    E_OUTPUTBUFF_FSM_STATE_WAIT_STATUS_AND_EVENTS,
    E_OUTPUTBUFF_FSM_STATE_WAIT_DATA_WAS_READ,
    E_OUTPUTBUFF_FSM_STATE_WAIT_CHUNK_RELEASED,
    E_OUTPUTBUFF_FSM_STATE_ERROR,
    E_OUTPUTBUFF_FSM_STATE_LAST
};

namespace MSCPP
{

/* OutputBuff object */
class OUTPUTBUFF_FILTER : public MS_FILTER, public MS_SRC_PUSH
{
public:
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type,
			      _in_ void                 *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type);
    virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);
    virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);

    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         *p_item,
			    _in_ MS_DEST_PUSH *p_dest);
    virtual void DetachDest(_in_ ITEM        *p_item);
    virtual MS_FILTER *SrcPushCast2Filter();
    virtual void Command(_in_ MS_DEST_PUSH *p_caller,
			 _in_ const SRC_CMD      *p_command);

    virtual void Command (_in_ CMD* p_command) ; 
    virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
			   _in_out_  SRC_PUSH_QUERY     *p_query);
    virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
			      _in_ XULONG       num_bytes);
    virtual void DataWasRead(
        _in_ MS_DEST_PUSH                	*p_caller,
        _in_ MS_STATUS                  	 ms_status,
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);


    /*<<<<<<<<<<<<<<<<<<<<<<<< public data types methods >>>>>>>>>>*/
    typedef void (*GRACEFUL_HALT_CALLBACK)(void *user_data);

    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>>>>>>*/
	virtual void AttachSource(_in_ ITEM            	*p_item,
							  _in_ MS_SRC_PUSH   *p_src);
	virtual void DetachSource(_in_ ITEM            *p_item);
    static MS_STATUS InitGeneric(void);
    static void Term(void);
    OUTPUTBUFF_FILTER(_in_ ITEM            *p_item);
    ~OUTPUTBUFF_FILTER();

    /** 
     * @brief Set the item which is now running jobs. Job Done/Undone will
     * be returned to this item.
     * 
     * @param p_item Pointer to the item which is about to do/undo jobs.
     * 
     * @temporal synchronous, immediate
     */
    virtual void SetItemRunningJobs(_in_ ITEM *p_item);
    /** 
     * @brief Returns the output buffer address and size. 
     * if the buffer was not allocated yet, NULL should be returned for the address
     * 
     * @param p_output_name 
     * @param p_p_address 
     * @param p_size 
     * 
     * @temporal synchronous, immediate
     */
    virtual void GetDeviceParams(_out_ char 	 **p_output_name,
			 _out_ char      **p_p_address, 
			 _out_ uint32_t   *p_size,
			 _out_ DeviceInstance *p_device_instance);

    
    /** 
     * @brief register error notification callback, which will be called upon error
     * 
     * @param p_user_data user data of the user 
     * @param error_cb function to be called when error occur 
     * 
     * @temporal synchronous, immediate
     */
    virtual void RegisterErrorNfyCb(_in_ void           *p_user_data,
				    _in_ ERROR_NFY_CB 	 error_cb);

    /** 
     * @brief Halt the output buffer gracefuly. The output bufffer will not cancel an 
     * an ongoing ReadNeeded cycle, it will simply not issue a new cycle. 
     * 
     * @param p_user_data user data of the user 
     * @param callback function to be called when the filter is halted 
     * 
     * @temporal synchronous, immediate
     */
    virtual void GracefulHalt(_in_ void                   *p_user_data,
			      _in_ GRACEFUL_HALT_CALLBACK callback);
	
protected:

    /*<<<<<<<<<<<<<<<<<<<<<<<< private members: >>>>>>>>>>>>>>>>>*/
    MS_DEST_PUSH       		*m_p_attached_dest;
    MS_SRC_PUSH       		*m_p_attached_src;
    /* pointer to current running job item - this pointer should be valid 
       only while doing graph as remux should return to item with jobdone API with p_item 
       this p_item shouldn't be use for any other purpuse- as we can't no if it valid or not. */
    ITEM               		*m_p_item_running_jobs;
    OUTPUTBUFF_FSM_STATE     	 m_fsm_state;
    XULONG              	 m_packet_size;
	XULONG                   m_initial_burst_timeout_factor;
    /* destination qunatum size */
    unsigned int        m_dest_quantum_size;
    /* destination read timout */
    XLONG 		m_dest_read_timeout;

    /* number of bytes already read but not released yet due to
       packet-alignment limitation on demux output release */
    XULONG      m_bytes_wait_release;

    /* number of bytes already pushed to destination, 
       but didn't got dwr yet */
    XULONG      m_bytes_waiting_dwr;

    /* minimum number of bytes to be pushed to destination,
       set at runtime by destination */
    XULONG      m_push_threshold;


    /* flag indicates if the remux is running. When TRUE we only
       flush to disk whatever left in buffer and not poll again. */
    XBOOL       m_flushing_buffer_to_disk;

    /* indicate whether we are doing the REGISTER_FOR_OUTPUTBUFF_EVENTS.
       after the cancel job it is FALSE, so that we don't re-register
       by mistake. */
    XBOOL       m_should_register_to_output_buff_event;
    XULONG      m_output_buff_event_reg_handle;

    /* 
       flag indicates if the remux need to issue read needed, as a result of 
       hit me command. the read needed will send data even if buffer is less than LCM
    */
    XBOOL       m_is_hit_me;

    /* output buffer device: demux or transcode */
    char                m_output_buff_dev_name[NDS_MAX_DEV_LENGTH];
    int                 m_output_buff_fd;
    MMAPED_BUFFER       m_mmaped_output_buffer;
    /* "pre"-output device: muxer or remux */
    char                m_mux_dev_name[NDS_MAX_DEV_LENGTH];
    int                 m_mux_fd;

    /* used for creating read_needed request headers */
    MS_PACKET_NUMBER	m_last_whole_packet_read;
    XULONG              m_last_offset_into_packet_read;
	DeviceInstance      m_outputbuffer_dev_instance;
#ifdef OUTPUTBUFF_PRINTOUTS
    XULONG              m_output_printouts_timeout_reg_handle;
    unsigned int        m_threshold_crossed_time;
    unsigned int        m_last_release_chunk_time;
    unsigned int        m_last_timeout_cback_time;
#endif
    bool m_workaround_for_truncate_sharing_wp ; 
    /* jobs status - since the filter is shared it should only do the job
       on the first time it is called - afterwards it just return OK and raise the reference count.
       Similary for undo - it should only decrease the reference count and undo the job when the counter
       reaches zero */
    JOB_STATUS 	m_jobs_status[OUTPUTBUFF_FILTER_MAX_JOBS];

    void 		*m_p_error_user_data;
    ERROR_NFY_CB 	 m_error_nfy_cb;

    bool                   m_during_graceful_halt;
    void                   *m_graceful_halt_caller;
    GRACEFUL_HALT_CALLBACK m_graceful_halt_callback;

    XBOOL                  m_cleaning_buffer;

    typedef struct _NEXT_CHUNK_DATA
    {
        int    events;
        XULONG offset;
        XULONG length;
        XULONG length_aux;
	XI64   first_packet_time_stamp;
	XI64   last_packet_time_stamp;
#ifdef ENABLE_TRANSCODING
	//const CDISERVER_TRANSCODER_METADATA *p_transcoder_metadata;
	XI64 encoded_PTS;
#endif /*ENABLE_TRANSCODING*/
    } NEXT_CHUNK_DATA_EX;

    static void HandleJob(uint32_t        job_id,
			  JOB_OPERATION   operation,
			  void           *p_user_data);

    virtual XBOOL HandleJobInternal(
		uint32_t        job_id,
		JOB_OPERATION   operation) = 0;
    
    //virtual void CDIServerCallback(CDISERVER_NFY_DATA *p_data) = 0; /*made pure after metadata reading*/
    static void PrepareOutputDevicesCallback(CDISERVER_NFY_DATA *p_data);
    static void TerminateOutputDevicesCallback(CDISERVER_NFY_DATA *p_data);
    static void StartOutputDevicesCallback(CDISERVER_NFY_DATA *p_data);
    static void StopOutputDevicesCallback(CDISERVER_NFY_DATA *p_data);
    static void CleanBufferCallback(CDISERVER_NFY_DATA *p_data);
    
    /*made this child-impl b/c of event in the muxer we need b4 report stop*/
    virtual void StopOutputDevicesCallbackHandler(CDISERVER_NFY_DATA *p_data) = 0; 
    static void OutputBufferEventHandler(EVENTMGR_NFY_DATA data);

    static void ResolveDevicesCallback(void                  *p_user_data,
				       XCONNECTION            xconn,
				       RESOLVE_DEVICE_RESULT *p_results,
				       int                    num_results);
    virtual void NotifyJobDone(uint32_t        job_id,
			       MS_STATUS       result);

    virtual void NotifyJobUndone(uint32_t        job_id);

    virtual void SetFsmState(_in_ OUTPUTBUFF_FSM_STATE    new_state);

    virtual void HandleOutputBufferStatusAndEvents(
        _in_ MS_STATUS           cdi_status,
        _in_ int                 events,
        _in_ NEXT_CHUNK_DATA_EX    *p_next_chunk);

    virtual void HandleChunkReleased(
	_in_ MS_STATUS           cdi_status,
	_in_ int                 events,
	_in_ NEXT_CHUNK_DATA_EX    *p_next_chunk);

private:
    typedef enum _FSM_EVENT_OB
    {
        E_FSM_EVENT_OB_INVALID,
        E_FSM_EVENT_OB_OUTPUT_BUFF_DEVICE_EVENT,
        E_FSM_EVENT_OB_DATA_DISCARDED,
        E_FSM_EVENT_OB_OUTPUT_BUFF_STATUS_ARRIVED,
        E_FSM_EVENT_OB_DATA_WAS_READ,
        E_FSM_EVENT_OB_CHUNK_RELEASED,
        E_FSM_EVENT_OB_FLUSH_BUFFER,
	E_FSM_EVENT_OB_HIT_ME,
	E_FSM_EVENT_OB_GRACEFUL_HALT,
	E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER,
        E_FSM_EVENT_OB_LAST
    }FSM_EVENT_OB;

    typedef struct _GRACEFUL_HALT_DATA
    {
	void                   *user_data;
	GRACEFUL_HALT_CALLBACK callback;
    }GRACEFUL_HALT_DATA;


    typedef struct _FSM_DATA
    {
        MS_STATUS ms_status;
        union
        {
	    const SRC_PUSH_DATA_WAS_READ_INFO *p_data_was_read_info;
	    const NEXT_CHUNK_DATA_EX          *p_next_chunk_data;
	    GRACEFUL_HALT_DATA                graceful_halt_data;
        } u;
    } FSM_DATA;
    
/*****************************************************************************\
  \Private methods
\*****************************************************************************/
    /* OutputBuff FSM functions */
    
    virtual void Fsm(_in_ FSM_EVENT_OB     event,
		     _in_ FSM_DATA        *p_data);
    
    virtual void FsmIdleState(_in_ FSM_EVENT_OB     event,
			      _in_ FSM_DATA        *p_data);
    
    virtual void FsmWaitStatusAndEventsState(_in_ FSM_EVENT_OB     event,
					     _in_ FSM_DATA        *p_data);
    
    virtual void FsmWaitDataWasReadState(_in_ FSM_EVENT_OB     event,
					 _in_ FSM_DATA        *p_data);
    
    virtual void FsmWaitChunkReleasedState(_in_ FSM_EVENT_OB     event,
					   _in_ FSM_DATA        *p_data);

    virtual void FsmErrorState(_in_ FSM_EVENT_OB     event,
			       _in_ FSM_DATA        *p_data);
    
    /* other private functions */
    static MS_STATUS LoadConfigurationGeneric(void);
    
    virtual void ReportErrorAndGoToErrorState(_in_ MS_STATUS        error_stat);
    
    virtual void IssueReadNeeded(
	_in_ const NEXT_CHUNK_DATA_EX    *p_next_chunk_data);
    
    virtual void ReleaseChunk(
	_in_ const SRC_PUSH_DATA_WAS_READ_INFO    *p_data_was_read_info);
    
    virtual void ChunkReleased(
        _in_ const NEXT_CHUNK_DATA_EX    *p_next_chunk);

    virtual void GetOutputBufferStatus() = 0;

    virtual void OutputBuffReleaseChunk(XULONG bytes_to_release) = 0;

          
    virtual void CheckEnoughDataAndIssueReadNeeded(
	_in_ const NEXT_CHUNK_DATA_EX     *p_next_chunk,
	_in_ XULONG                    data_atomic_unit);
    
    virtual void FlushBufferAndCancelJob(
	_in_ const NEXT_CHUNK_DATA_EX     *p_next_chunk);
    

    virtual void HandleGracefulHalt(const GRACEFUL_HALT_DATA *p_graceful_halt_data);
    virtual void FinalizeGracefulHalt();

    /* callback functions  */
    
    static void OutputBuffEventHandler(EVENTMGR_NFY_DATA data);
    
#ifdef  OUTPUTBUFF_PRINTOUTS
    static void EventManagerTimeoutCallback(EVENTMGR_NFY_DATA data);
#endif
        
    static void OutputSetThresholdSubscribeEventsCallback(CDISERVER_NFY_DATA *p_data);

    virtual void NotifyError(_in_ MS_STATUS ms_status);
    
    virtual uint32_t GetJobRefCount(uint32_t job_id);
    	
    /* jobs */
    virtual void HandleSetBufferSizeJob(
	uint32_t        job_id,
	JOB_OPERATION   operation);
    
    virtual XULONG CalculateBufferSize(void) = 0;

    virtual void HandleFlushBufferJob(
	uint32_t        job_id,
	JOB_OPERATION   operation);
    virtual void HandleShareBufferInfoJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);
    virtual XBOOL IsDataDiscardedEvent(int events) = 0;
    virtual XBOOL IsHighThresholdCrossedEvent(int events) = 0;
    virtual XBOOL IsCdiOutputBufferStatus(CDISERVER_NFY_TYPE type) = 0;
    virtual XBOOL IsCdiOutputBufferChunkReleased(CDISERVER_NFY_TYPE type) = 0;
    virtual void HandleDevicesResolved(RESOLVE_DEVICE_RESULT *p_results,
				       int                    num_results) = 0;
    virtual XBOOL IsMetadataMonitorOverflow(int events) = 0;
    virtual XBOOL IsMetadataMonitorThresholdReached(int events) = 0;

    virtual void NotifyOutputBufferEventsJobUndone(void) = 0;

    virtual void HandlePrepareOutputDevicesJob(uint32_t        job_id,
					       JOB_OPERATION   operation);

    virtual void HandleRegisterForOutputEventsJob(uint32_t        job_id,
						 JOB_OPERATION   operation);
    virtual void DoRegisterForOutputEvents();
    virtual void UndoRegisterForOutputEvents();
    virtual void HandleStartOutputJob(uint32_t        job_id,
				     JOB_OPERATION   operation);
    virtual void HandleCancelReadNeeededJob(
		uint32_t        job_id,
		JOB_OPERATION   operation);

    virtual void HandleCleanBufferJob(uint32_t        job_id,
                                      JOB_OPERATION   operation);

	//virtual void HandleSetThresholdSubscribeEventsJob(uint32_t job_id, JOB_OPERATION operation) = 0;

    static XULONG InitialBurstTimeoutFactor;
/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *OutputBuffFsmEventToString(_in_ FSM_EVENT_OB fsm_event);
    
    static const char *OutputBuffFsmStateToString(_in_ OUTPUTBUFF_FSM_STATE remux_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
    
};
};
#endif /* OUTPUTBUFF_H */
