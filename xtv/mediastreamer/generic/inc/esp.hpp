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

/** @addtogroup esp esp
 * @{
 */
/**
 * 
 * @file   esp.hpp
 * @author Keren Tal
 * @date   Wed Feb 23 17:23:38 2011
 * 
 * @brief  ES Processor Filter. 
 *         This filter is used for handling splicing streaming from different
 *         sources into the same decoders, using CDI ES Processor device.
 *         The main goal of this filter is to handle the state of the transition 
 *         between two sources and handle the ES processor device's state.
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/esp.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef ESP_H
#define ESP_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    

/* project include files */						    
#include "srcpush.hpp"
#include "destpush.hpp"
#include "item.hpp"
#include "event_mgr.hpp"
#include "timer.hpp"
#include "ms_utils.hpp"

/* C headers */
#ifdef __cplusplus
extern "C" {
#endif
#include "ms_types.h"
#ifdef __cplusplus
}
#endif

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/** 
 * @brief callback function for operation
 * @pre ESP_ResetSplicePoints
 * 
 * @param p_user_data pointer to user data
 * @param ms_status the status of the command
 */
typedef void (*ESP_OPERATION_DONE_CALLBACK)(
    _in_ void      *p_user_data,
    _in_ MS_STATUS  ms_status);

/**
 * @brief ESP_TRANSITION states
 */
typedef enum _ESP_TRANSITION_STATE
{
    E_ESP_TRANSITION_ST_INVALID,
    E_ESP_TRANSITION_ST_PASSTHROUGH,
    E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS,         /*!< @brief wait ProcessUntil satisfied. */
    E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR,        /*!< @brief either ProcesssUntil satisfied or its chunk completed */
    E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET,      /*!< @brief wait packet vboundary in DCH. */
    E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH,
    E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH,
    E_ESP_TRANSITION_ST_WAIT_IN_POINT,              /*!< @brief wait ProcessFrom satisfied. */
    E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING,
    E_ESP_TRANSITION_ST_WAIT_UNREGISTER,            /*!< @brief wait reset/unregister ProcessUntil/ProcessFrom */
    E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE, /*!< @brief wait source selected. */
    E_ESP_TRANSITION_ST_LAST
} ESP_TRANSITION_STATE;


namespace MSCPP {

/* security filter object */
class ESP_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
{
public:
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM              *p_item,
			      _in_ ATTACH_FILTER_TYPE type,
			      _in_ void              *p_other);
    virtual void DetachFilter(_in_ ITEM              *p_item,
			      _in_ ATTACH_FILTER_TYPE type);
    virtual MS_FILTER *GetSource(_in_ ITEM *p_item);
    virtual MS_FILTER *GetDest(_in_ ITEM *p_item);
    virtual void Command(_in_ CMD *p_cmd);

    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         *p_item,
			    _in_ MS_DEST_PUSH *p_dest);

    virtual void DetachDest(_in_ ITEM         *p_item);

    virtual MS_FILTER *SrcPushCast2Filter();

    virtual void Command(_in_ MS_DEST_PUSH    *p_caller,
			 _in_ const SRC_CMD   *p_command);

    virtual void QueryProp(_in_ MS_DEST_PUSH   *p_caller,
			   _in_out_ SRC_PUSH_QUERY *p_query);

    virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
			      _in_ XULONG        num_bytes);

    virtual void DataWasRead(
	_in_ MS_DEST_PUSH             		*p_caller,
	_in_ MS_STATUS               		 ms_status,
	_in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);

    virtual void EmptyBuffersDone(
	_in_ MS_DEST_PUSH   *p_caller,
	_in_ MS_STATUS       ms_status);

    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
	_in_ ITEM               *p_item,
	_in_ MSCPP::MS_SRC_PUSH *p_src);

    virtual void DetachSource(
	_in_ ITEM         *p_item);

    virtual MS_FILTER *DestPushCast2Filter();

    virtual void Command(
	_in_ MS_SRC_PUSH    *p_caller,
	_in_ const DEST_CMD *p_command);

    virtual void QueryProp(
	_in_ MS_SRC_PUSH       *p_caller,
	_in_ DEST_QUERY        *p_query);

    virtual void ReadNeeded(
	_in_ MS_SRC_PUSH                      *p_caller,
	_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    virtual void EmptyBuffers(
	_in_ MS_SRC_PUSH   *p_caller);

    virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);

    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    ESP_FILTER(_in_ ITEM *p_item);
    ~ESP_FILTER();

    void SwitchChain(_in_ XCONNECTION  xcon,
		     _in_ ITEM        *p_item,
		     _in_ MS_SRC_PUSH *p_src_push,
		     _in_ ESP_OPERATION_DONE_CALLBACK callback);
    void ConfigureComponents(_in_ uint32_t    video_pid,
			     _in_ ITEM_VIDEO_ENCODING_TYPE video_encoding,
			     _in_ uint32_t    audio_pid);
    void SetOutPoint(_in_ MS_SPLICE_DATA *p_splice_data);
    void SetInPoint(_in_ MS_SPLICE_DATA *p_splice_data);
    void ResetSplicePoints(_in_ ESP_OPERATION_DONE_CALLBACK callback,
			   _in_ void                        *p_user_data);
    void ForceReset(_in_ ESP_OPERATION_DONE_CALLBACK callback,
			   _in_ void                        *p_user_data);
    void NotifyDisplayedXconChanged(XCONNECTION xcon);

 
protected:
    MS_SRC_PUSH     		*m_p_attached_src;
    MS_DEST_PUSH    		*m_p_attached_dest;

private:

    class ESP_NOTIFICATIONS_ARRAY : public TRACE_ASSOCIATION
    {
    public:
 	static MS_STATUS EspNotificationArrayInit(void);
 	static void EspNotificationArrayTerm(void);
	static ESP_NOTIFICATIONS_ARRAY *GetInstance(void);
	~ESP_NOTIFICATIONS_ARRAY();
	MS_STATUS AllocateNotificationSlot(_in_  XCONNECTION xcon,
					   _in_  XBOOL   has_video, 
					   _in_  XBOOL   has_audio,
					   _in_  ESP_FILTER *p_esp_filter,
					   _out_ XULONG *p_slot_id);
	void FreeSlotComponentById(_in_  XULONG slot_id,
				   _in_  XBOOL  should_free_video, 
				   _in_  XBOOL  should_free_audio,
				   _out_ XBOOL *p_was_slot_deleted);
	void FreeAllConnectionSlots(_in_ XCONNECTION xcon);
	void *GetSlotPrivateDataById(_in_ XULONG slot_id);
    private:
	static XLONG MaxSlots; /* max number of notification slots */
	static XBOOL InstanceFlag;
	static ESP_NOTIFICATIONS_ARRAY *pSingletone;
	/* singletone has private constructor, since no one 
	   should recall the construct after the first object was created. */
	ESP_NOTIFICATIONS_ARRAY();

	typedef struct _ESP_NOTIFICATION_SLOT
	{
	    XBOOL       is_valid;
	    XCONNECTION xcon;
	    XBOOL       has_video;
	    XBOOL       has_audio;
	    void       *p_user_data;
	} ESP_NOTIFICATION_SLOT;
	
	ESP_NOTIFICATION_SLOT *m_p_slots_array;
	XULONG                 m_slots_array_length;
    };

    /**
     * @brief ESP notifications data
     */    
    ESP_NOTIFICATIONS_ARRAY *m_p_notification_array_instance;

    /**
     * @brief ESP Config file values
     */    
/*     static XBOOL EspEnablePlaybackPTSOutPoint; /\* should splice with PTS on playback (main asset only)? *\/  */
/*     static XLONG EspPlaybackPTSRegOffsetMilli; /\* when to register to PTS on playback *\/ */
    static XBOOL EspIsStartWithSubstitutionByPTS; /* Should register to ProcessFrom PTS when starting with substitution? */
    static XLONG EspProcUntilPTSToleranceVideo; /* PTS tolerance to give to the drivers */
    static XLONG EspProcUntilPTSToleranceAudio; /* PTS tolerance to give to the drivers */
    static XLONG EspProcFromPTSToleranceVideo; /* PTS tolerance to give to the drivers */
    static XLONG EspProcFromPTSToleranceAudio; /* PTS tolerance to give to the drivers */
    static XBOOL EspSpliceAudioPTS;
    static XLONG EspAudioPTSDiffMpeg2; /* Audio PTS offset from video PTS */
    static XLONG EspAudioPTSDiffMpeg4; /* Audio PTS offset from video PTS */
    static XLONG EspStcDelta; /* STC offset to register clock sync */
    static XULONG OutInPtsTimeoutInMilli; /* timeout in milliseconds waiting for in/out pts */
    static XULONG EspPTSIntervalForJITNotification;  /* PTS interval before the out point PTS for raising Just in Time event*/

    /**
     * @brief ESP notification from CDI data
     */
    typedef struct _ESP_NOTIFICATION_DATA
    {
	uint32_t notification_id;
	PTS      trigger_pts;
	XBOOL    is_audio;
	XBOOL    is_video;
    } ESP_NOTIFICATION_DATA;

    /**
     * @brief ESP notification from CDI data
     */
    typedef struct _CLOCKSYNC_ALARM_DATA
    {
	XULONG alarm_handle;
	XI64   pts;
    } CLOCKSYNC_ALARM_DATA;

    /**
     * @brief ESP Transition FSM events
     */
    typedef enum _ESP_TRANSITION_EVENT_TYPE
    {
        E_ESP_TRANSITION_EV_INVALID = 0,
	E_ESP_TRANSITION_EV_READ_NEEDED, 
	E_ESP_TRANSITION_EV_DATA_WAS_READ, 
	E_ESP_TRANSITION_EV_CANCEL_READ_NEEDED,
	E_ESP_TRANSITION_EV_SET_OUT_POINT, 
	E_ESP_TRANSITION_EV_OUT_POINT_REACHED, /*!< @brief virtual boundary reached in DCH or ProcessUntil satisfied. */
	E_ESP_TRANSITION_EV_SWITCH_CHAIN,      /*!< @brief switch chain */
	E_ESP_TRANSITION_EV_SET_IN_POINT,      /*!< @brief @tbd may be unified with SET_OUT_POINT? */
	E_ESP_TRANSITION_EV_IN_POINT_REACHED,  /*!< @brief ProcessFrom satisfied. @tbd may be unified with OUT_POINT_REACHED? */
	E_ESP_TRANSITION_EV_RESET,             /*!< @brief unregister all ES processor events. */
	E_ESP_TRANSITION_EV_FORCED_RESET,             /*!< @brief unregister all ES processor events disregarding the state */
	E_ESP_TRANSITION_EV_RESET_DONE,        /*!< @brief unregister done. */
	E_ESP_TRANSITION_EV_JIT_EXPIRED,       /*!< @brief jit alarm has expired. */
        E_ESP_TRANSITION_EV_SELECT_SOURCE_DONE, /*!< @brief source selected */
        E_ESP_TRANSITION_EV_LAST
    } ESP_TRANSITION_EVENT_TYPE;

    typedef struct _ESP_TRANSITION_EVENT_DATA_WAS_READ
    {
        MS_STATUS                    ms_status;
        SRC_PUSH_DATA_WAS_READ_INFO  info;
    } ESP_TRANSITION_EVENT_DATA_WAS_READ;

    typedef struct _ESP_TRANSITION_EVENT_SWITCH_CHAIN_DATA
    {
	XCONNECTION xcon;
	ITEM        *p_item; /* @tbd for ITEM_RaiseEvent, to be removed when item-per-chain! */
	MS_SRC_PUSH *p_src_push;
    } ESP_TRANSITION_EVENT_SWITCH_CHAIN_DATA;
 
    typedef struct _ESP_TRANSITION_EVENT
    {
        ESP_TRANSITION_EVENT_TYPE type;
	MS_STATUS                 ms_status;
        union
        {
            const DEST_PUSH_READ_NEEDED_INFO 	  *p_read_needed_event;
	    ESP_TRANSITION_EVENT_DATA_WAS_READ    *p_data_was_read_event;
	    MS_SPLICE_DATA                        *p_splice_data_event;
	    ESP_TRANSITION_EVENT_SWITCH_CHAIN_DATA *p_switch_chain_event;
	} u;
    } ESP_TRANSITION_EVENT;

    /* FSM state of the esp filter */
    ESP_TRANSITION_STATE     m_esp_transition_state; 

    /* current connection data */
    ITEM                    *m_p_item; /* @tbd for ITEM_RaiseEvent, to be removed with item-per-chain */
    XCONNECTION              m_current_xcon;
    XCONNECTION              m_primary_xcon;
    XULONG                   m_video_pid;
    XULONG                   m_audio_pid;
    ITEM_VIDEO_ENCODING_TYPE m_video_encoding_type;
    DEST_CMD_SET_SPEED_DATA  m_current_speed;
    /* read state */
    XULONG                   m_bytes_waiting_dwr;
    /* splice data */
    MS_SPLICE_DATA           m_current_splice_data;
    MS_SPLICE_DATA           m_splice_data_for_start_live_in_subst; 
    /* next out point may arrive while the previous in-point
       is not satisfied yet. Need to save the out point as pending */
    MS_SPLICE_DATA           m_pending_out_point;
    /* we must check primary out-points for the "too late" condition,
     * so save the out-point until we have injected packets to test against */
    MS_SPLICE_DATA           m_primary_out_point;
    /* callback data */
    ESP_OPERATION_DONE_CALLBACK m_reset_callback;
    ESP_OPERATION_DONE_CALLBACK m_switch_chain_callback;
    void                       *m_reset_p_user_data;
    void                       *m_switch_chain_p_user_data;

    /* handle to pts alarm - for cancellation */
    XULONG                     m_pts_alarm_handle;
    XBOOL                      m_is_pts_alarm_set;

    /* handles the JIT alarm */
    XBOOL                      m_jit_alarm_set ; 
    XBOOL                      m_splice_discontinuity_was_sent; 
    XBOOL                      m_is_splice_point_crossed; /*needed for smooth reverse where vboundary report might not align with splice point packet*/
    /* handles cancel read needed when in out point packet */
    XBOOL                      m_is_in_cancel_read_needed_out_point_packet;
    /* handles cancel read needed when DWR for discont chunk still has to be received */
    XBOOL                      m_is_in_cancel_read_needed_discont_chunk;
    /* too late data */
    XI64                       m_leading_injected_packet_number;

    /* flag to mark the first read-needed after switch, in order to 
       add splice discontinuity at that point */
    XBOOL                      m_splice_discontinuity_required; 
    /* flag to mark whether an out boundary was detected at 
       read-needed time, so that at dwr we can raise injection
       completed event */
    XBOOL                      m_vboundary_detected; 
    /* if header is split due to vboundary, or an in-band command
       should be added, need to allocate new header here */
    DEST_CONTENT_HEADER        m_header;
    /* a timer for PTS timeout. If the esp waits for a pts, and due to some error case the PTS did not arrive
       for a certain pertiod of time (configured in the config file), the timer will notify the upper layers. */
    TIMER                      m_pts_timeout_timer; 
    /* true if and only if a timer is set */
    XBOOL                      m_pts_timeout_is_set; 
    XBOOL                      m_should_raise_fp_on_dwr;
    XBOOL                      m_is_live_main_asset ; 
	int                        m_waiting_for_out_point_reached_after_jit; /*when outPTS after jit is confirmed prior to DWR complete on the discont chunk that sent it, we need this*/
	XBOOL m_wait_last_chunks_in_cancel; /*used to postpone cancel after until PTS reached*/
    /* esp transition fsm */
    void EspTransitionFsm_SetState(_in_ ESP_TRANSITION_STATE new_state);
    void EspTransitionFsm(_in_ ESP_TRANSITION_EVENT *p_event);
    void EspTransitionFsm_HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
    void EspTransitionFsm_HandleDataWasReadEvent(_in_ const ESP_TRANSITION_EVENT_DATA_WAS_READ *p_data_was_read);
    void EspTransitionFsm_HandleCancelReadNeededEvent();
    void EspTransitionFsm_HandleSetOutPointEvent(_in_ MS_SPLICE_DATA *p_splice_data_event);
    void EspTransitionFsm_HandleOutPointReachedEvent();
    void EspTransitionFsm_HandleSwitchChainEvent(_in_ ESP_TRANSITION_EVENT_SWITCH_CHAIN_DATA *p_switch_chain_data);
    void EspTransitionFsm_HandleSetInPointEvent(_in_ MS_SPLICE_DATA *p_splice_data_event);
    void EspTransitionFsm_HandleInPointReachedEvent();
    void EspTransitionFsm_HandleResetEvent();
    void EspTransitionFsm_HandleForcedResetEvent();
    void EspTransitionFsm_HandleResetDoneEvent(_in_ MS_STATUS ms_status);
    void EspTransitionFsm_HandleSelectSourceDoneEvent(_in_ MS_STATUS ms_status);
    void EspTransitionFsm_HandleJitExpiredEvent(); 

    /* helper functions */
    XBOOL  HasReachedRealEnd( _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info ,
			      _in_ XI64 end_packet64); 

    void SetLeadingInjectedPacket(const XI64 *p_curr_injection_first_packet,
				      const XI64 *p_curr_injection_last_packet); 

    void SendEmptyDataWasReadAtBoundary(void);

    void SendDataWasRead(_in_ MS_STATUS ms_status,
			 _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info);

    void CalcHeaderEndPacket(_in_ const DEST_CONTENT_HEADER *p_header, _out_ XI64 *p_end_packet);

    XBOOL IsOutPtsEnabledAndShouldRegistered(_in_ const DEST_CONTENT_HEADER *p_header);
    XBOOL ShouldRegisterOutPTS(_in_ const DEST_CONTENT_HEADER *p_header);
    XBOOL IsOutPointTooLate(_in_ const MS_SPLICE_DATA *p_splice_out_point);
    XBOOL IsSplicePointValid(_in_ const MS_SPLICE_DATA *p_splice_data, 
			     _in_ MS_SPLICE_POINT_TYPE type);
    XBOOL SplicePointIsEqual(_in_ const MS_SPLICE_DATA *p_splice_a, 
			     _in_ const MS_SPLICE_DATA *p_splice_b);
    void SelectSource(_in_ ITEM       *p_new_item,
		      _in_ XCONNECTION new_xcon,
		      _in_ MSCPP::MS_SRC_PUSH *p_attached_src);
    void RegisterProcessUntil(_in_ MS_ESP_PROXY_TRIGGER_TYPE type);
    void RegisterProcessFrom(_in_ MS_ESP_PROXY_TRIGGER_TYPE type);
    void ResetEspConditions();
    void CalculateAudioPts(_in_ const XI64 *p_video_pts,
			   _out_ XI64 *p_audio_pts);
    void BuildDiscontinuityCmd(
	_out_ DEST_IN_BAND_CMD             *p_in_band_cmd,
	_in_  DEST_IN_BAND_CMD_ACTION_TIME  due_time_bitmask,
	_in_  uint32_t                      cmd_bitmask,
	_in_  uint32_t                      validity_bitmask);
    void BuildPtsDiscontinuity(
	_out_ DemuxChunkSpliceInfo *p_splice_info);
    void BuildPcrOffsetDiscontinuity(
	_out_ DemuxChunkSpliceInfo *p_splice_info);
    uint32_t ConvertXconTypeToSpliceSrc(
	_in_ MS_XCON_TYPE xcon_type);
    XBOOL IsSpeedStrategyChanged(_in_ const DEST_CMD_SET_SPEED_DATA *p_orig, 
				 _in_ const DEST_CMD_SET_SPEED_DATA *p_new);
    void SplitForwardHeaderIfNeeded(
	_in_  DEST_CONTENT_HEADER *p_header,
	_out_ XBOOL               *p_is_vboundary_reached,
	_out_ XBOOL               *p_should_header_be_pushed);
    void SplitReverseHeaderIfNeeded(
	_in_out_  DEST_CONTENT_HEADER *p_rn_header,
	_out_  DEST_CONTENT_HEADER *p_dwr_header,
	_out_ XBOOL               *p_dwr_todo,
	_out_ XBOOL               *p_rn_todo,
	_out_ XBOOL   *p_is_vboundary_reached);
    void RegisterClockSyncEvent(_in_ const XI64 *p_pts);
    void CancelClockSyncEvent();
    void RegisterJitAlarm(void);

    /* timer callback functions */ 
    static void OutPtsTimeoutTimerCallback(_in_ TIMER_EVENT event,
					   _in_ void *p_timer_owner);
    static void InPtsTimeoutTimerCallback(_in_ TIMER_EVENT event,
					  _in_ void *p_timer_owner);
    /* handle just in time alarm */
    void HandleJitAlarmExpired(); 

    /* timer helper functions */ 
    void PtsTimeoutTimerCalled(TIMER_EVENT event, ITEM_EVENT_TYPE event_type);
    void SetPtsTimeoutTimer(TIMER::TIMER_CALLBACK callback_function); 
    void PtsTimeoutTimerCancel(void); 
    static void TimeoutResetcallback(void *p_user_data, MS_STATUS ms_status); 
    /**
     * @brief CDI server callback functions
     */
    static void CDIServerDoneCallback(_in_ CDISERVER_NFY_DATA *p_data);
    static void wt_ctxt_VideoProcUntilReachedCallback(
	uint32_t notificationID, 
	PTS      triggerPTS);
    static void wt_ctxt_AudioProcUntilReachedCallback(
	uint32_t notificationID, 
	PTS      triggerPTS);
    static void wt_ctxt_VideoProcFromReachedCallback(
	uint32_t notificationID, 
	PTS      triggerPTS);
    static void wt_ctxt_AudioProcFromReachedCallback(
	uint32_t notificationID, 
	PTS      triggerPTS);
    static void EspProcUntilSatisfiedCallback(EVENTMGR_NFY_DATA nfy_data);
    static void EspProcFromSatisfiedCallback(EVENTMGR_NFY_DATA nfy_data);
    static void wt_ctxt_ClockSyncAlarmCallback(
	_in_ uint32_t   alarm_handle,
	_in_ ClockValue pts,
	_in_ void*      p_user_data);
    static void ClockSyncAlarmCallback(EVENTMGR_NFY_DATA nfy_data);

    static MS_STATUS LoadConfiguration();

    /* Printing functions (not compiled in non_debug version) */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *EspTransitionStateToString(_in_ ESP_TRANSITION_STATE state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)
    static const char *EspTransitionEventToString(_in_ ESP_TRANSITION_EVENT_TYPE event_type);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1) */

}; /* ESP_FILTER */

}; // namespace



#endif /* ESP_H */

/** @} end addtogroup esp
 */
