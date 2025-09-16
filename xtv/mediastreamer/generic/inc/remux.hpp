/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Remux filter header file

  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef REMUX_H
#define REMUX_H

/* #define REMUX_PRINTOUTS */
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

/* Defines how many jobs the remux should monitor.
   Today the filter has around 7 jobs, if jobs are added the define
   should have a larger value to make sure all jobs can be monitored
   in the m_jobs_status array */
#define REMUX_FILTER_MAX_JOBS 15


/* remux FSM states */
enum REMUX_FSM_STATE
{
    E_REMUX_FSM_STATE_INVALID,
    E_REMUX_FSM_STATE_IDLE,
    E_REMUX_FSM_STATE_WAIT_STATUS_AND_EVENTS,
    E_REMUX_FSM_STATE_WAIT_DATA_WAS_READ,
    E_REMUX_FSM_STATE_WAIT_CHUNK_RELEASED,
    E_REMUX_FSM_STATE_ERROR,
    E_REMUX_FSM_STATE_LAST
};

namespace MSCPP
{

/* Remux object */
class REMUX_FILTER : public MS_FILTER, public MS_SRC_PUSH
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
    virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
			   _in_out_  SRC_PUSH_QUERY     *p_query);
    virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
			      _in_ XULONG       num_bytes);
    virtual void DataWasRead(
        _in_ MS_DEST_PUSH                		*p_caller,
        _in_ MS_STATUS                  		 ms_status,
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);

    /*<<<<<<<<<<<<<<<<<<<<<<<< additional methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    REMUX_FILTER(_in_ ITEM            *p_item);
    ~REMUX_FILTER();

    /** 
     * @brief Set the item which is now running jobs. Job Done/Undone will
     * be returned to this item.
     * 
     * @param p_item Pointer to the item which is about to do/undo jobs.
     * 
     * @temporal synchronous, immediate
     */
    void SetItemRunningJobs(_in_ ITEM *p_item);

    /** 
     * @brief Returns the demux output buffer address and size. 
     * if the buffer was not allocated yet, NULL should be returned for the address
     * 
     * @param p_demux_output_name 
     * @param p_p_address 
     * @param p_size 
     * 
     * @temporal synchronous, immediate
     */
    void GetDeviceParams(_out_ char 	 **p_demux_output_name,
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
    void RegisterErrorNfyCb(_in_ void           *p_user_data,
			    _in_ ERROR_NFY_CB 	 error_cb);

protected:

    /*<<<<<<<<<<<<<<<<<<<<<<<< private members: >>>>>>>>>>>>>>>>>*/
    MS_DEST_PUSH       *m_p_attached_dest;
    MS_FILTER          *m_p_attached_src;
    /* pointer to current running job item - this pointer should be valid 
       only while doing graph as remux should return to item with jobdone API with p_item 
       this p_item shouldn't be use for any other purpuse- as we can't no if it valid or not. */
    ITEM               *m_p_item_running_jobs;
    REMUX_FSM_STATE     m_fsm_state;
    XULONG              m_packet_size;

    /* destination qunatum size */
    unsigned int        m_dest_quantum_size;
    /* destination read timout */
    XLONG 		m_dest_read_timeout;

    /* number of bytes already read but not released yet due to
       packet-alignment limitation on demux output release */
    XULONG              m_bytes_wait_release;

    /* number of bytes already pushed to destination, 
       but didn't got dwr yet */
    XULONG              m_bytes_waiting_dwr;

    /* minimum number of bytes to be pushed to destination,
       set at runtime by destination */
    XULONG              m_push_threshold;


    /* flag indicates if the remux is running. When TRUE we only
       flush to disk whatever left in buffer and not poll again. */
    XBOOL               m_flushing_buffer_to_disk;
    
    /* flag indicates that the remux is not running and we got an instruction to discard all of the data in the buffer
       (normally the goal of this action is to avoid playing data from one media connection in the next one). */
    XBOOL               m_cleaning_buffer;

    /* indicate whether we are doing the REGISTER_FOR_REMUX_EVENTS.
       after the cancel job it is FALSE, so that we don't re-register
       by mistake. */
    XBOOL               m_should_register_to_demux_output_event;
    XULONG              m_demux_output_event_reg_handle;

    /* 
       flag indicates if the remux need to issue read needed, as a result of 
       hit me command. the read needed will send data even if buffer is less than LCM
    */
    XBOOL               m_is_hit_me;

    MMAPED_BUFFER       m_remux_mmaped_buffer;
    char                m_demux_output_dev_name[NDS_MAX_DEV_LENGTH];
    int                 m_demux_output_fd;
    char                m_remux_dev_name[NDS_MAX_DEV_LENGTH];
    DeviceInstance      m_remux_dev_instance;
    int                 m_remux_fd;

    /* used for creating read_needed request headers */
    MS_PACKET_NUMBER	m_last_whole_packet_read;
    XULONG              m_last_offset_into_packet_read;

#ifdef REMUX_PRINTOUTS
    XULONG              m_remux_printouts_timeout_reg_handle;
    unsigned int        m_threshold_crossed_time;
    unsigned int        m_last_release_chunk_time;
    unsigned int        m_last_timeout_cback_time;
#endif

    /* jobs status - since the filter is shared it should only do the job
       on the first time it is called - afterwards it just return OK and raise the reference count.
       Similary for undo - it should only decrease the reference count and undo the job when the counter
       reaches zero */
    JOB_STATUS 	m_jobs_status[REMUX_FILTER_MAX_JOBS];

    void 		*m_p_error_user_data;
    ERROR_NFY_CB 	 m_error_nfy_cb;


private:
    typedef enum _FSM_EVENT
    {
        E_FSM_EVENT_INVALID,
        E_FSM_EVENT_DEMUX_OUTPUT_DEVICE_EVENT,
        E_FSM_EVENT_DATA_DISCARDED,
        E_FSM_EVENT_DEMUX_OUTPUT_STATUS_ARRIVED,
        E_FSM_EVENT_DATA_WAS_READ,
        E_FSM_EVENT_CHUNK_RELEASED,
        E_FSM_EVENT_FLUSH_BUFFER_TO_DISK,
        E_FSM_EVENT_CLEAN_DEMUX_OUTPUT_LAST_BUFFER,
        E_FSM_EVENT_HIT_ME,	
        E_FSM_EVENT_LAST
    }FSM_EVENT;

    typedef struct _NEXT_CHUNK_DATA
    {
        int    events;
        XULONG offset;
        XULONG length;
        XULONG length_aux;
		XBOOL is_threshold_crossed;
    } NEXT_CHUNK_DATA;

    typedef struct _FSM_DATA
    {
        MS_STATUS ms_status;
        union
        {
        const SRC_PUSH_DATA_WAS_READ_INFO     *p_data_was_read_info;
        const NEXT_CHUNK_DATA       *p_next_chunk_data;
        } u;		
    } FSM_DATA;
    
/*****************************************************************************\
  \Private methods
\*****************************************************************************/
    static XLONG  MaxDemuxOutputBufferSize130;
    static XLONG  MaxDemuxOutputBufferSize188;
    static XLONG  WriteThresholdPercentage;
    static XULONG InitialBurstTimeoutFactor;
/* Remux FSM functions */
    void SetFsmState(_in_ REMUX_FSM_STATE    new_state);
    
    void Fsm(_in_ FSM_EVENT       event,
	     _in_ FSM_DATA        *p_data);
    
    void FsmIdleState(_in_ FSM_EVENT       event,
		      _in_ FSM_DATA        *p_data);
    
    void FsmWaitStatusAndEventsState(_in_ FSM_EVENT       event,
				     _in_ FSM_DATA        *p_data);
    
    void FsmWaitDataWasReadState(_in_ FSM_EVENT       event,
				 _in_ FSM_DATA        *p_data);
    
    void FsmWaitChunkReleasedState(_in_ FSM_EVENT       event,
				   _in_ FSM_DATA        *p_data);
    
    void FsmErrorState(_in_ FSM_EVENT       event,
		       _in_ FSM_DATA        *p_data);
    
/* other private functions */
    static MS_STATUS LoadConfiguration(void);
    
    void ReportErrorAndGoToErrorState(_in_ MS_STATUS        error_stat); 

	 void IssueReadNeeded(
	_in_ const NEXT_CHUNK_DATA    *p_next_chunk_data);
    
    void ReleaseChunk(
	_in_ const SRC_PUSH_DATA_WAS_READ_INFO    *p_data_was_read_info);
    
    void HandleDemuxOutputStatusAndEvents(
	_in_ MS_STATUS                           cdi_status,
	_in_ int                                 events,
	_in_ NEXT_CHUNK_DATA           *p_next_chunk);
    
    void HandleChunkReleased(
	_in_ MS_STATUS                           cdi_status,
	_in_ int                                 events,
	_in_ NEXT_CHUNK_DATA           *p_next_chunk);
    
    void CheckEnoughDataAndIssueReadNeeded(
	_in_ const NEXT_CHUNK_DATA     *p_next_chunk,
	_in_ XULONG                    data_atomic_unit);
    
    void FlushBufferAndCancelJob(
	_in_ const NEXT_CHUNK_DATA     *p_next_chunk);
    
/* callback functions  */
    static void CDIServerCallback(CDISERVER_NFY_DATA *p_data);
    
    static void DemuxOutputEventHandler(EVENTMGR_NFY_DATA data);
    
#ifdef  REMUX_PRINTOUTS
    static void EventManagerTimeoutCallback(EVENTMGR_NFY_DATA data);
#endif

    static void ResolveDevicesCallback(void                  *p_user_data,
				       XCONNECTION            xconn,
				       RESOLVE_DEVICE_RESULT *p_results,
				       int                    num_results);
    
    static void OutputSetThresholdSubscribeEventsCallback(CDISERVER_NFY_DATA *p_data);

    void NotifyError(_in_ MS_STATUS ms_status);
    
    uint32_t GetJobRefCount(uint32_t job_id);
    void NotifyJobDone(
	uint32_t        job_id,
	MS_STATUS       result);
    void NotifyJobUndone(
	uint32_t        job_id);
    
    static void HandleJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);
	
/* jobs */
    static void HandleSetBufferSizeJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);
    static void HandleResolveDevicesJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);
    static void HandlePrepareRecordDevicesJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);
    static void PrepareRecordDevicesCallback(
	CDISERVER_NFY_DATA *p_data);
    static void TerminateRecordDevicesCallback(
	CDISERVER_NFY_DATA *p_data);
    static void HandleOuputSetThresholdSubscribeEventsJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);
    static void HandleRegisterForRemuxEventsJob(
	uint32_t        job_id,
    JOB_OPERATION   operation,
	void           *p_user_data);
    void DoRegisterForRemuxEvents();
    void UndoRegisterForRemuxEvents();
    static void HandleFlushBufferToDiskJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);
    static void HandleCleanBufferJob(
	uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);
    static void HandleShareBufferInfoJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);
    static void HandleStartRemuxJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);
    static void StartRemuxCallback(
	CDISERVER_NFY_DATA *p_data);
    static void StopRemuxCallback(
	CDISERVER_NFY_DATA *p_data);
    
    
/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *RemuxFsmEventToString(_in_ FSM_EVENT fsm_event);
    
    static const char *RemuxFsmStateToString(_in_ REMUX_FSM_STATE remux_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
    
};
};
#endif /* REMUX_H */
