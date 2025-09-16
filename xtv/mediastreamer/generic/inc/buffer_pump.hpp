/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: The buffer pump filter can work in two modes:
    (a) In a pull to push mode
    (b) In a push to push mode

    In mode a, the buffer pump's purposes are as follows:
      (1) Monitor the buffer level and pull data into the buffer if the
          buffer level is below a certain level
      (2) Handle the situation when the file is done and buffering should
          stop

    In mode b, the buffer pump's purposes are as follows:
      (1) Gather data from the source and copy it the buffer pump's buffer.
          Note that copying may be done using a general purpose DMA and can
          perform secondary de/scrambling.

   In any of the modes it also has the following purposes:
      (1) Control the streaming of all the filters in the chain. This allows
          the buffer pump to start the buffering at the beginning, start the
          pumping when Run is received. It also allow to stop all filters
          when flushing or stop all filter when the item is being cancelled.
          Note: this means that the buffer pump knows the sequence which is
          required to cancel a streaming cycle that is in progress.
      (2) Push content when enough data is gathered in the buffer.
      (3) When pushing content, the destination may report that data that was
          read before it finishes the processing of all the data that was
          pushed. In such a case the buffer pump should push another chunk
          while being aware that some of the previous chunk is still being
          processed. If the buffer pump does not push another chunk it knows
          to expect another event from the destination that notifies that
          rest of the chunk is processed. The buffer pump handles this push
          sequence.

  ===========================================================================
  VSS file:    $Workfile: BUFFERPUMP.h $    $Revision: 5 $
  VSS last change:    $Author: gmoshitc $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef BUFFERPUMP_HPP
#define BUFFERPUMP_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#ifdef __cplusplus
extern "C" {
#endif

/* project include files */
#include "graphs.h"
#include "ms_types.h"
#ifdef __cplusplus
}
#endif
#include "timer.hpp"
#include "buffer_mgr.hpp"
#include "secure_buffer_mgr.hpp"
#include "srcpush.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "destpush.hpp"
#include "hfifo.hpp"
#include "item.hpp"
#include "shared_filter.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*
   prototype of the callback function which is called when the buffer pump
   completes an aysnch operation (like stop pumping).
*/
typedef void (*BUFFERPUMP_OPERATION_DONE_CALLBACK)(
    void      *p_user_data,
    MS_STATUS  result);

/* States of the pumping fsm */
typedef enum _BUFFERPUMP_PUMPING_FSM_STATE
{
    E_BP_PUMP_ST_INVALID= 200,
    E_BP_PUMP_ST_HALTED,
    E_BP_PUMP_ST_ON_WAIT_FOR_DATA,
    E_BP_PUMP_ST_ON_WAIT_DATA_WAS_READ,
    E_BP_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE,
    E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA,
    E_BP_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ,
    E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA,
    E_BP_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ,
    E_BP_PUMP_ST_HALTING,
    E_BP_PUMP_ST_ERROR,
    E_BP_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA,
    E_BP_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ,
    E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTING,
    E_BP_PUMP_ST_DASH_PERIOD_CHANGE_HALTED,
    E_BP_PUMP_ST_LAST
} BUFFERPUMP_PUMPING_FSM_STATE;

/* States of the pull from disk */
typedef enum _BUFFERPUMP_BUFFERING_FSM_STATE
{
    E_BP_BUFFERING_ST_INVALID= 300,
    E_BP_BUFFERING_ST_HALTED,
    E_BP_BUFFERING_ST_WAITING_READ_DONE,
    E_BP_BUFFERING_ST_BUFFER_FILLED,
    E_BP_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED, // if buffering side has received more then one dash period then stop Reading
    E_BP_BUFFERING_ST_HALTING,
    E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN,
    E_BP_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ,
    E_BP_BUFFERING_ST_ERROR,
    E_BP_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN,
    E_BP_BUFFERING_ST_LAST
} BUFFERPUMP_BUFFERING_FSM_STATE;

enum BP_API_CALL_ID
{
    E_BP_API_ID_INVALID = 0,
    E_BP_API_ID_CONTROL_BUFFERING,
    E_BP_API_ID_CONTROL_PUMPING,
    E_BP_API_ID_LAST
};

struct CONTROL_BUFFERING_PARAMS
{
    XBOOL                                   is_buffering_enabled;
    BUFFERPUMP_OPERATION_DONE_CALLBACK      callback;
    void                                    *p_user_data;
};

struct CONTROL_PUMPING_PARAMS
{
    XBOOL                                   is_pumping_enabled;
    BUFFERPUMP_OPERATION_DONE_CALLBACK      callback;
    void                                    *p_user_data;
};

struct BUFFERPUMP_API_PARAMS
{
    union
    {
	CONTROL_BUFFERING_PARAMS control_buffering;
	CONTROL_PUMPING_PARAMS control_pumping;
    } u;
};

/* bufferpump object */
#ifdef __cplusplus
namespace MSCPP
{
    class BUFFERPUMP_FILTER : public SHARED_FILTER, public MS_SRC_PUSH, public MS_DEST_PULL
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
            virtual void Command(_in_ CMD          *p_cmd);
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
                _in_ MS_DEST_PUSH                           *p_caller,
                _in_ MS_STATUS                               ms_status,
                _in_ const SRC_PUSH_DATA_WAS_READ_INFO      *p_info);

            virtual void EmptyBuffersDone(
                _in_ MS_DEST_PUSH   *p_caller,
                _in_ MS_STATUS       ms_status);
            /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PULL >>>>>>>>>>>>>>>>>*/
            virtual void AttachSource(
                _in_ ITEM           *p_item,
                _in_ MS_SRC_PULL    *p_src);

            virtual void DetachSource(
                _in_ ITEM           *p_item);

            virtual MS_FILTER *DestPullCast2Filter();

            virtual void Command(
                _in_ MS_SRC_PULL    *p_caller,
                _in_ const DEST_CMD *p_command);

            virtual void ReadDone (
                _in_ MS_SRC_PULL                    *p_caller,
                _in_ MS_STATUS                       ms_status,
                _in_ const DEST_PULL_READ_DONE_INFO *p_info);

            virtual void QueryProp(   _in_ MS_SRC_PULL              *p_caller,
                                               _in_out_   DEST_QUERY        *p_query);

            virtual void EmptyBuffers(
                _in_ MS_SRC_PULL    *p_caller){}

            /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
            static MS_STATUS Init(void);
            static void Term(void);
            static MS_STATUS DeclareMemory(int num_instances);
            BUFFERPUMP_FILTER(ITEM *p_item);
            ~BUFFERPUMP_FILTER();
            void ControlBuffering(
                _in_ XBOOL                                   is_buffering_enabled,
        	_in_ BUFFERPUMP_OPERATION_DONE_CALLBACK      callback,
        	_in_ void                                    *p_user_data);
            void ControlPumping(
                _in_ XBOOL                                   is_pumping_enabled,
                _in_ BUFFERPUMP_OPERATION_DONE_CALLBACK      callback,
                _in_ void                                    *p_user_data);
            void EmptyBuffers(
                _in_ XBOOL                               should_flush_chunk_input,
        	_in_ BUFFERPUMP_OPERATION_DONE_CALLBACK      callback,
        	_in_ void                                    *p_user_data);

            void SetRefreshStreamFlag();

            void ReSetRefreshStreamFlag();

            void EmptyInternalBuffers();

            void PrepareVideoBuffer();

            void FreeVideoBuffer();

            void PrepareAudioBuffer();

            void FreeAudioBuffer();

            void PrepareSubtitlesBuffer();

            void FreeSubtitlesBuffer();
            XBOOL IsPumpingFSMHalted();
            XBOOL IsBufferingFSMHalted();

            void ResumePumpingAfterUpdatePidForUCContent();
            XBOOL IsPumpingStateSetToChangeInPeriod();
            void ResetBufferPumpChangeInPeriodFlag();

            MS_DEST_PULL *FilterCast2DestPull();
            XBOOL IsNewPeriodDetected();
        #ifdef ENABLE_STREAM_TO_NETWORK
            void GetDeviceParams(_out_ char         **p_p_address,
                 _out_ uint32_t      *p_size,
                 _out_ DeviceInstance *p_device_instance);
        #endif
            MS_STATUS GetVideoBufferInfo(MS_DIAGNOSTICS_INFO *ms_diag_info);
            MS_STATUS GetAudioBufferInfo(MS_DIAGNOSTICS_INFO *ms_diag_info);
            MS_STATUS GetSubtitleBufferInfo(MS_DIAGNOSTICS_INFO *ms_diag_info);

        protected:
            /* members */
            MS_SRC_PULL         *m_p_attached_src_pull;
            MS_SRC_PUSH         *m_p_attached_src_push;
            MS_DEST_PUSH        *m_p_attached_dest_push;

            BUFFERPUMP_PUMPING_FSM_STATE        m_pump_state;
            BUFFERPUMP_BUFFERING_FSM_STATE  	m_buffering_state;

            /*
                bytes_waiting_data_was_read - counts the number of bytes that
                were already pushed to the client buy not yet acked
            */
            XULONG      m_bytes_waiting_data_was_read;
            XI64        m_packet_pushed_to_client64;
            XI64        m_time_pushed_to_client64 ;

            /* header of the current pre read request */
            DEST_CONTENT_HEADER m_current_pre_read_header;

            /*
        	When buffering is done via push - the following member
        	stores the current ReadNeeded request
            */
            DEST_PUSH_READ_NEEDED_INFO  m_current_read_needed_from_source;

            /*
                push_threshold_in_bytes - minimum number of bytes that should be
                pushed to the client. This value is set at runtime by the
                destination
            */
            XULONG      m_push_threshold_in_bytes;

            /*
                smooth_push_threshold_in_bytes - minimum number of bytes that should be
                buffered before start pushing to the client. This value is set in the config-file
                and affect only smooth forward playing.
            */
            XULONG      m_smooth_push_threshold_in_bytes;

            BUFFER_MGR *m_buffer;

            HFIFO       m_header_fifo;

            /* pointer to user space buffer's allocated memory.
               saved so it could be freed
            */
            char*               m_p_allocated_memory;
            XULONG      m_buffer_size;
            /* size of buffer to allocate , and size to use -
               save them for reporting to ITEM, and for BUFFER_MGR constructing */
            XULONG 	        m_buffer_size_to_allocate;
            unsigned int        m_buffer_size_to_use;

            XULONG      m_source_quantum_size;	/*TODO: check */
            XULONG      m_push_required_alignment;
            XULONG      m_push_quantum_size;

            /* maximum size o push: When pushing to display or server,
               defined by MaxPacketsToPush * packet size. Do not apply with I-Frames.
               When pushing to disk, defined by MaxBytesToPushToDisk. */
            XULONG      m_push_max_recommended_bytes;
            XULONG      m_max_read_recommended_bytes;
            /* maximum chunk size to push by time. in XI64 format */
            XI64        m_push_max_recommended_time64;
            /* determines whether we'll push by bytes or by time. */
            XBOOL       m_push_by_size;

            /* @hack KTAL if the current chain is file transfer, use different
               threshold method - do not calculate according to stream component.
               this calculation is not consistent with the diskdest threshold that is set
               to 50% the buffer size.
               @todo to remove when the function CalculateRecommendedNumberOfBytesToPush
               is removed, or move this calculation to display_chunk and set the
               src threshold when A/V components are being added/removed. */
            XBOOL       m_is_playback_connection;

            /*
               this filter is used for non transport stream playback.
             */
            XBOOL       m_is_non_ts_playback;


        	/*in use in mediashare. this member holds the time in msec of the last underflow recovery
             used in order to ignore dest_finished_consuming_data commands whithin 10msec */
            XULONG      m_last_underflow_recovered_event;

            /* save the time when the resume starts. this is used to track underflow */
            XULONG      m_resume_after_halt_timestamp;

            /*
              if not in I-frame mode, this is the playback speed.
               The buffer pump will raise EOF only if all data was
               pushed and item is not paused (smooth with speed 0)
               Note that if we raise EOF even if we are paused - we would raise EOF
               in live pause and middleware will imediately switch to back to live
               TODO: Consider moving EOF notification to the last filter
            */
            XLONG       m_speed;

            /*
              When the buffer pump pushes data it first determines if there
              is enough data to push. In i-frame mode any byte in the buffer
              is considered enough data to push. In all other modes, the
              minium number of bytes id defined by the destination. Therefore
              the buffer pump always remembers the current playback mode
            */
            XBOOL       m_is_i_frame_mode;

            /* whether smooth rewind. affects max header size to push, and that
               end_of_reverse_block should be pushed even if below threshold.
            */
            XBOOL       m_is_reverse_blocks;

            /* flags that marks cop(change of period) is triggered */
            XBOOL       m_is_cop_triggered;
            /* flags that marks resume pumping required or not after stream_id updated during period_change.
            This will be used only by video_buffer_pump. Because there only we will know when playback will
            underflow and when playback will resume.
            */
            XBOOL       m_is_uc_resume_pumping_after_streamid_update;

            /*
            * Set to true if dash period data is not fully delivered to respective decoder when CancelReadNeeded is called ,This varialble helps
            * bufferpump to resume delivery of left over data (if any) when m_is_cop_triggered is marked true and user do resume.
            */
            XBOOL       m_is_period_data_left;

            /*
              when buffering fsm enters the EDGE_OF_FILE_SEEN state, it records
              what edge (begin or end) was reached.
            */
            XBOOL       m_is_end_of_file;

            /* flag that determine whether the buffer pump should try 	and
               pull periodically more data after buffering reached EOF */
            XBOOL       m_is_read_retrial_needed;
            /*
              timer which the buffer pump uses to periodically try to read
              more data after it reached edge of file
            */
            TIMER       m_file_done_timer;

            /*
              flag that marks if the buffer pump already notified EOF to
              item. This is set to true on the first event raised, and set
              to false whenever we exit EOF
            */
            XBOOL       m_raised_edge_of_file;

            /* flags for pacing the pumping */
            XBOOL       m_pumping_in_progress;
            XBOOL       m_pump_again;

            /* flag to signal if we're interested in handling underflow
               events */
            XBOOL       m_is_tracking_underflow;

            /* flag to signal the first chunk puhsed, i.e. when inital buffering
               has completed */
            XBOOL  	m_initial_buffering_complete;
            /*
              the callback of the current operation executed by buffer pump
              If no operation is being executed, this callback will be null
            */
            /*if we are in underflow pump state and do the transition graph in mediashare we need
              to remember to raise underflow recovered */
            bool m_should_raise_underflow_recovered;

            /* flag to ignore the buffer threshold to request read to the client
             * in the case when a particular component stream is in refresh mode
             */
            XBOOL     m_refresh_stream_in_progress;

            BUFFERPUMP_OPERATION_DONE_CALLBACK 	m_current_operation_callback;

            void*     m_p_current_operation_user_data;

            /*this value is used in mediasahre and user content in orser to exit underflow state.
              it is set by a job*/
            XULONG m_underflow_threshold_percentage;

            /* flag to signal that a step command has been received - controls behaviour of
             * pushing Iframe and sending step command on down the filter chain. */
            XBOOL  m_step_command_pending;

            /*
               streaming monitor to indicate data is being streamed from src to dest.

               The monitor will be activated when streaming is expected. There are 3 conditions:
               1. buffering started (StartBuffering).
               2. pumping started (StartPumping).
               3. speed is not 0.

               The monitor will be inactivated when one of the 3 conditions is no longer exist.

               NOTE1: Streaming monitor will not react to EOF/BOF nor error cases, as we want the monitor to be symmetric
               (set on run and cancel on stop) and to be trigger only by the upper layer (errors arrives from the chain).
               In case of EOF/BOF:
               speed 0 (pause) is expected to follow (by upper later).
               in case of horizontal client (HN) one of the following is expected:
               - client disconnection, which will result with closing the media connection.
               - new request from the client, which will result with resuming streaming (Stop-Run operations).
               In case of error:
               halt of streaming is expected to follow (by upper layer).

               NOTE2: It's the upper layer to sync between the errors/events raised BP.

               The timeout period will be take from config file (StreamingInactivityTimeout)
               The timer will be set when monitor is set as active.
               The timer will be reset (cancel and set) every time ReadNeeded is issued (indicate there is streaming).
               The timer will be canceled when monitor is set as inactive.

               On timer tick StreamingMonitorTimerTickCallback will be called and
               STEAMING_INACTIVITY event will be raised to item.

            */
            typedef struct _BP_STREAMING_MONITOR
            {
        	TIMER     timer;              /* timer to wait next RN / DWR notifications
        					 if timer ticked, notify item with error */
        	bool      is_streaming_paused; /* on set speed 0 */
            }BP_STREAMING_MONITOR;

            BP_STREAMING_MONITOR m_streaming_monitor;

        private:
        	XLONG m_xcon_type;

            /* Event types of the pump fsm */
            typedef enum _BUFFERPUMP_PUMP_EV_TYPE
            {
                E_BP_PUMP_EV_INVALID= 250,
                E_BP_PUMP_EV_HALT,
                E_BP_PUMP_EV_DASH_CHANGE_IN_PERIOD,
                E_BP_PUMP_EV_RESUME_STREAMING_PERIOD_CONSUMED,
                E_BP_PUMP_EV_RESUME_STREAMING,
                E_BP_PUMP_EV_DATA_WAS_READ,
                E_BP_PUMP_EV_DATA_WRITTEN_TO_BUFFER,
                E_BP_PUMP_EV_FILE_CONSUMED,
                E_BP_PUMP_EV_UNDERFLOW,
                E_BP_PUMP_EV_SPEED_CHANGED,
                E_BP_PUMP_EV_STEP_IFRAME,
                E_BP_PUMP_EV_FRAME_DECODED,
                E_BP_PUMP_EV_LAST
            } BUFFERPUMP_PUMP_EV_TYPE;

            /* Events of the pumping fsm */
            typedef struct _BUFFERPUMP_PUMPING_FSM_EVENT
            {
                BUFFERPUMP_PUMP_EV_TYPE type;
                MS_STATUS               ms_status;
                union
                {
                    const SRC_PUSH_DATA_WAS_READ_INFO *p_data_was_read_info;
                    const DEST_CMD *p_cmd;
                } data;
            }BUFFERPUMP_PUMPING_FSM_EVENT;

            /* Events of the pull 2 buffer fsm */
            typedef enum _BUFFERPUMP_BUFFERING_EV_TYPE
            {
                E_BP_BUFFERING_EV_INVALID= 350,
                E_BP_BUFFERING_EV_HALT,
                E_BP_BUFFERING_EV_RESUME_STREAMING,
                E_BP_BUFFERING_EV_READ_DONE,
                E_BP_BUFFERING_EV_DATA_READ_FROM_BUFFER,
                E_BP_BUFFERING_EV_SPEED_CHANGED,
                E_BP_BUFFERING_EV_TIMER_TICKED,
                E_BP_BUFFERING_EV_LAST
            } BUFFERPUMP_BUFFERING_EV_TYPE;

            typedef struct _BUFFERPUMP_BUFFERING_EVENT
            {
                BUFFERPUMP_BUFFERING_EV_TYPE type;
                MS_STATUS               ms_status;
                union
                {
                    const DEST_PULL_READ_DONE_INFO *p_read_done_info;
                } data;
            }BUFFERPUMP_BUFFERING_EVENT;

            typedef struct _MS_DEMUX_VIDEO_BUFFER_INFO
            {
                XULONG       bufferSize;
                XULONG       currentUsage;
                MS_BUFFER_BUFFERING_STATE  currentBufferingState;
                MS_BUFFER_PUMP_STATE       currentPumpingState;
            }MS_DEMUX_VIDEO_BUFFER_INFO;

            typedef struct _MS_DEMUX_AUDIO_BUFFER_INFO
            {
                XULONG       bufferSize;
                XULONG       currentUsage;
                MS_BUFFER_BUFFERING_STATE  currentBufferingState;
                MS_BUFFER_PUMP_STATE       currentPumpingState;
            }MS_DEMUX_AUDIO_BUFFER_INFO;

            typedef struct _MS_DEMUX_SUBTITLE_BUFFER_INFO
            {
                XULONG       bufferSize;
                XULONG       currentUsage;
                MS_BUFFER_BUFFERING_STATE  currentBufferingState;
                MS_BUFFER_PUMP_STATE       currentPumpingState;
            }MS_DEMUX_SUBTITLE_BUFFER_INFO;

            MS_DEMUX_VIDEO_BUFFER_INFO     ms_video_buffer;
            MS_DEMUX_AUDIO_BUFFER_INFO     ms_audio_buffer;
            MS_DEMUX_SUBTITLE_BUFFER_INFO  ms_subtitle_buffer;

            /* Pointer to item - needed to retrieve connection type to know if there is a drm push filter downstream */
            ITEM               	*m_p_item;

            /* alignment is calculated at init and used at preparation jobs */
            static XULONG   UserSpaceBufferAlignment;
            /*
               the size of the userspace buffer is calculated at init time
               and used in preparation jobs. The value is a function of values from
               the config mgr and the UserSpaceBufferAlignment
            */
            static XULONG   CalculatedMaxBufferSizeServer;
            static XULONG   CalculatedMaxBufferSizeFileXfer;

            /* variables loaded from MS config */
            static XLONG    BufferingMinBufferLevelPercentage;
            static XULONG   MinBufferedBytesForStartPumping;

            /* minimum buffer level maintained in SVP flow */
            static XLONG BufferingSVPMinBufferLevelPercentage;


            /* determine how much user space buffers are needed, and their sizes */
            static XLONG    MaxServerPlaybacks;
            static XLONG    MaxUserContentPlaybacks;
            static XULONG   UserSpaceBufferSize130;
            static XULONG   UserSpaceBufferSize188;
            static XULONG   UserSpaceBufferSizeUserContentVideo;
            static XULONG   UserSpaceBufferSizeUserContentAudio;
            static XULONG   UserSpaceBufferSizeUserContentSubtitles;

            static XLONG    MaxFileTransfers;
            static XULONG   UserSpaceBufferSizeFileXfer;
            static XLONG    MaxDiskCopies;

            static XLONG    MaxTransfersToNet;

            /* number of I-frames that the buffer pump will aim to buffer */
            static XULONG   NumIFramesToBuffer;

            /*
              max number of packets that the buffer pump will push at a
              time during playback
            */
            static XLONG    MaxPacketsToPushInPlaybackBySize;
            /*
              retrieve packets to push in playback time dependant.
            */

            static XLONG    MaxPacketsToPushInPlaybackByTime ;

            static XBOOL    IsPlaybackPushBySize ;

            static XBOOL HasSecondaryScramblingQuantumConstraints;
        	/*config file value that determines how much data we need to have in the buffer in underflow state in
             order to raise underflow recovered and ersume pumping*/
            static XULONG UnderflowRecoveredThresholdPercentage;
             /* the same as above for audio only streams (should recoverd on smaller percentage as the bitrate is much lower) */
            static XULONG AudioOnlyRecoveryUnderflowThreashold;


            /*config file value that determines how much data we need to have in the buffer in underflow state in
             order to raise underflow recovered and ersume pumping in user content*/
            static XULONG UnderflowRecoveredThresholdUserContent;

            /*
              max number of packets that the buffer pump will push at a
              time during audio only playback. This number will be smaller to
              decrease the size of injections in audio only. Large injections
              would cause get position to be less accuracy (even when using
              TPID monitoring

              @todo - Shali will remove this when he adds injection by time
              to buffer pump. Also need to remove the value again and the
              related code.
            */
            static XLONG    MaxPacketsToPushInAudioOnlyPlayback;

            /*
              Maximum bytes that the buffer pump is allowed to push at a single
              time during file transfer
            */
            static XLONG    MaxBytesToPushInFileXfer;

            /*
               Delay in milliseconds after which the buffer pump filter will try to read
               more data if it reached EOF.
               should be low enough to allow playback as close as possible to live
            */
            static XLONG    ReadRetrialAfterEOFSeen;

            static XLONG    MaxPlaybacksToNetwork;

            static XULONG   CalculatedBufferSizeNetPlay;

            static XULONG   MaxReadSizePercentage;

            static XULONG   TimeToIgnoreUnderflow;

            static XULONG   StreamingInactivityTimeout;
            static XULONG   MaxReadSizeAudioOnlyPercentage;

            /***************************************************************************** \
              \private API functions
            \*****************************************************************************/

            void DoControlBuffering(
                _in_ XBOOL                                   is_buffering_enabled,
            _in_ BUFFERPUMP_OPERATION_DONE_CALLBACK 	 callback,
            _in_ void                                    *p_user_data);
            void DoControlPumping(
                _in_ XBOOL                                   is_pumping_enabled,
                _in_ BUFFERPUMP_OPERATION_DONE_CALLBACK      callback,
        	_in_ void                                    *p_user_data);

            /*****************************************************************************\
              \private internal functions
            \*****************************************************************************/

            /* fsm of the pumping mechanism */
            void PumpingFsm(
                const _in_ BUFFERPUMP_PUMPING_FSM_EVENT   *p_event);

            void PumpingFsmSetState(
                _in_ BUFFERPUMP_PUMPING_FSM_STATE   new_state);

            void HandlePumpEventHalt();

            void handlePumpEventChangeInPeriod();
            void HandlePumpEventResumeStreamingPeriodConsumed();

            void HandlePumpEventResumeStreaming();

            void HandlePumpEventDataWasRead(
                _in_ MS_STATUS                               ms_status,
                _in_ const SRC_PUSH_DATA_WAS_READ_INFO      *p_info);

            void HandlePumpEventDataWrittenToBuffer();

            void HandlePumpEventFileConsumed();

            void HandlePumpEventUnderflow();

            void HandlePumpEventSpeedChanged();

            /* fsm of the pull to buffer mechanism */
            void BufferingFsm(
                const _in_ BUFFERPUMP_BUFFERING_EVENT   *p_event);

            void BufferingFsmSetState(
                _in_ BUFFERPUMP_BUFFERING_FSM_STATE     new_state);

            void HandleBufferingEventHalt();

            void HandleBufferingEventResumeStreaming();

            void HandleBufferingEventReadDone(
                _in_ MS_STATUS                        ms_status,
                _in_ const DEST_PULL_READ_DONE_INFO  *p_info);

            void HandleBufferingEventDataReadFromBuffer();

            void HandleBufferingEventSpeedChanged();

            void HandleBufferingEventTimerTicked();

            void HandlePumpEventFrameDecoded();

            void HandlePumpEventStepIFrame();

            /*-------------------*/
            /* Private functions */
            /*-------------------*/

            static MS_STATUS LoadConfiguration(void);

            static MS_STATUS InitUserSpaceBuffers(void);

            MS_STATUS ProcessReadDone(_in_ const DEST_PULL_READ_DONE_INFO    *p_info);

            void ProcessDataWasRead(_in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info);

            void CalculateRecommendedNumberOfBytesToPush();

            void ResumePumping();

            void GetMaxSizeHeaderToPush(_in_ DEST_CONTENT_HEADER *p_result_header);

        #ifdef ENABLE_PVR
            void SetHeaderByTimeToPush(_in_ DEST_CONTENT_HEADER    *p_result_header,
                _in_ XULONG                  max_bytes_to_request);
        #endif

            void SetHeaderBySizeToPush(_out_ DEST_CONTENT_HEADER   *p_result_header ,
                _in_  XULONG                 max_bytes_to_request);

            XBOOL SplitHeaderIfNeeded(_in_ DEST_CONTENT_HEADER    *p_result_header,
                _in_ XULONG                  max_bytes_to_request,
                _in_ XULONG                  recommended_bytes_to_request) ;

            void TrimHeaderToPushQuantumSize(_in_ DEST_CONTENT_HEADER *p_header);

            void TrimHeaderToWholePackets(_in_ DEST_CONTENT_HEADER *p_header);

            void GetNextHeaderToPush(_in_ DEST_CONTENT_HEADER *p_result_header);

            XBOOL ShouldHeaderBePushed(_in_ const DEST_CONTENT_HEADER *p_header);

            void PushData(const _in_ DEST_CONTENT_HEADER *p_header);

            void ResumeBuffering();

            XBOOL IsBufferBelowThreshold();

            void GetMaximumReadSizes(SRC_PULL_READ_INFO *p_read_info);

            void RequestMaximumRead();

            void CalculateDestAlignment();

            XBOOL IsAudioOnlyFile();

            unsigned int GetAtomicUnitSize();

            static void TimerTickCallback(TIMER_EVENT event, void *p_timer_owner);

            XBOOL IsEOFCondition();

            XBOOL IsUnderflowCondition();

            /* jobs */
            void HandlePrepareBufferForPlaybackJob(
                uint32_t        job_id,
                JOB_OPERATION   operation,
                void           *p_user_data);

            void DoPrepareBufferForPlaybackJob();

            void HandlePrepareBufferForFileXferJob(
                uint32_t      job_id,
                JOB_OPERATION operation,
                void          *p_user_data);

            void HandleAllocateBufForPlaybackToNetworkJob(
        	uint32_t      job_id,
        	JOB_OPERATION operation,
        	void          *p_user_data);

            void HandleStartTrackingUnderflowsJob(
        	uint32_t      job_id,
        	JOB_OPERATION operation,
        	void          *p_user_data);

            void PrepareBPToHorizontalSpeedTransitionJob(uint32_t        job_id,
        						 JOB_OPERATION   operation,
        						 void           *p_user_data);
            void DoPrepareBufferForFileXferJob();

            void UndoPrepareBufferForFileXferJob();

            MS_STATUS AllocateBufferForFileXfer();

            MS_STATUS AllocateBufferForNetPlay();
        #ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
            MS_STATUS AllocateCMDBufferForNetPlay();
        #endif
            void FreeBufferForFileXfer();

            void FreeBufferForNetPlay();

            MS_STATUS PrepareBufferGeneric();

            void TerminateBufferGeneric();

            void HandleQuerySrcFilterQuantumJob(uint32_t        job_id,
        					JOB_OPERATION   operation,
        					void           *p_user_data);
            void DoQuerySrcFilterQuantumJob();

            void NotifyOperationCompleted(MS_STATUS          result);

            bool HasEnoughToResumeAfterUnderflow();

            /* streaming monitor functions (see note where m_streaming_monitor is defined) */
            static void StreamingMonitorTimerTickCallback(TIMER_EVENT event, void *p_timer_owner);
            void HandleStreamingMonitorTimerTickCallback();
            /* ActivateStreamingMonitor
               is_do true - activate streaming monitor under 3 conditions:
                1. m_streaming_monitor.is_streaming_paused == false
                2. m_buffering_state != E_BP_BUFFERING_ST_HALTED
                3. m_pump_state != E_BP_PUMP_ST_HALTED
               is_do false - incativate streaming monitor if one of the 3 doesn't exist.
            */
            void ActivateStreamingMonitor(bool is_do);
            void UpdateStreamingMonitor(XLONG old_speed, XLONG new_speed);
            void SetStreamingMonitorTimer(bool is_do);

            virtual void DoHandleJob(
        	uint32_t        job_id,
        	JOB_OPERATION   operation,
        	void           *p_user_data);

            virtual void DoHandleAPICall(uint32_t        API_call_id,
        			 SHARED_FILTER_API_OPERATION   operation,
        			 void           *API_params);

            virtual void DoNotHandleAPICall(uint32_t        API_call_id,
        			 SHARED_FILTER_API_OPERATION   operation,
        			 void           *API_params);

            /* printing functions */
            /* printing functions are not compiled in non_debug version */
        #if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

            static const char *BPPumpingFsmStateToString(
                _in_ BUFFERPUMP_PUMPING_FSM_STATE bufferpump_pumping_fsm_state);

            static const char *BPBufferingFsmStateToString(
                _in_ BUFFERPUMP_BUFFERING_FSM_STATE bufferpump_buffering_fsm_state);

            static const char *BPPumpingFsmEventToString(
                _in_ BUFFERPUMP_PUMP_EV_TYPE bufferpump_pump_ev_type);

            static const char *BPBufferingFsmEventToString(
                _in_ BUFFERPUMP_BUFFERING_EV_TYPE bufferpump_pull_disk_ev_type);

            virtual const char* MS_APIIDToString(uint32_t        API_call_id);

        #endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

            MS_BUFFER_PUMP_STATE MapBufferPumpingStateToMSPumpingState(
                _in_ BUFFERPUMP_PUMPING_FSM_STATE pumping_fsm_state);

            MS_BUFFER_BUFFERING_STATE MapBufferBufferingStateToMSBufferingState(
                _in_ BUFFERPUMP_BUFFERING_FSM_STATE buffering_fsm_state);
    };
};
#endif
#endif  /* BUFFERPUMP_HPP */
