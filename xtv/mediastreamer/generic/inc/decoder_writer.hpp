/*****************************************************************************\
Copyright (C) 2011  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose:


\*****************************************************************************/

#ifndef _DECODER_WRITER_HPP
#define _DECODER_WRITER_HPP


/*****************************************************************************\
\Include files
*****************************************************************************/


#ifdef __cplusplus
extern "C"
{
#endif

#include "cdi_server.h"
#include "thread_pool.h"
#include "event_mgr.hpp"
#include "device_resolver.h"
#include "ms_utils.hpp"
#include "timer.hpp"
#include "ms_xdebug.h"
#ifdef __cplusplus
}
#endif /*__cplusplus*/

/* includes of cpp header files */

#include "destpush.hpp"
#include "srcpush.hpp"
#include "filter.hpp"
#include "item.hpp"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define MAX_PES_HEADER (14)

typedef void (*RATE_BUFFER_STATE_CALLBACK)(void *p_user_data, XBOOL is_rate_buffer_full);
typedef void (*RATE_BUFFER_FULL_CALLBACK)(void *p_user_data);

enum DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE
{
	E_DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE_DECODER,
	E_DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE_TIMEOUT
};
typedef void (*FRAME_PRESENTED_CALLBACK)(void *p_user_data, DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE event_source);
/***************************************************************************** \
\Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP
{

    class DECODER_WRITER_FILTER:public MS_FILTER, public MS_DEST_PUSH
    {
    public:



	/************      VIRTUAL METHODS       *************/
	/* inherited from MS_FILTER */
	virtual void AttachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type,
				  _in_ void                 *p_other);

	virtual void DetachFilter(_in_ ITEM                 *p_item,
				  _in_ ATTACH_FILTER_TYPE   type);

	virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);

	virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);

	virtual void Command(_in_ CMD          *p_cmd) ;

	virtual void GetPosition(_in_ GET_POSITION_METHOD           method,
				 _in_ FILTER_GET_POSITION_CALLBACK  callback,
				 _in_ void                          *p_user_data);

	/*inherited from MS_DEST_PUSH */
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

	/**
	 * @brief called upon set position etc. note that we'll stop the decoders without
	 *        checking there state since the decoders can be in state decoding  / stoped or stepping.
	 *        since we're not support steping yet, and since stop can be called on stoped state, then it's
	 *        a reasnable assumption.
 	 * @param p_caller  the filter who requested this command
	 *
	 * @temporal asynchronous, long
	 * @sa
	 */
	virtual void EmptyBuffers(
	    _in_ MS_SRC_PUSH   *p_caller);

	virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);


	/**
	 * @brief Initializes the DECODER WRITER Filter module
	 *
	 * @return MS_STATUS_OK on success.
	 *         MS_STATUS_ERROR on error.
	 *
	 * @temporal synchronous, immediate
	 */
	static MS_STATUS Init();

	/**
	 * @brief Terminates the DECODER WRITER Filter module
	 *
	 * @temporal synchronous, immediate
	 */
	static void Term();

	/**
	 * @brief Constructor of DECODER WRITER Filter OBJECT
	 *
	 * @param p_item item managing the connection to which this filter is related.
	 * @param role specifies the purpose of the filter (e.g. video, audio or subtitles)
	 *
	 * @temporal synchronous, immediate
	 */
	DECODER_WRITER_FILTER(_in_ ITEM                    *p_item,
			      _in_ FILTER_ROLE              role);


	/**
	 * @brief Destructs a DECODER WRITER filter object.
	 *
	 *
	 * @temporal synchronous, immediate
	 */

	virtual ~DECODER_WRITER_FILTER();



	static MS_STATUS 	DeclareMemory(int num_instances);

	/**
	 * @brief Sets new play speed arguments
	 *
	 * @param decoder_speed new decoder speed
	 * @param user_speed new user speed
	 *
	 * @temporal synchronous, immediate
	 */
	void SetSpeed(XLONG  decoder_speed,
		      XLONG  user_speed);


	void ResetStepFsm(void);

	void RegisterRateBufferStateCallback(RATE_BUFFER_STATE_CALLBACK callback, void *p_user_data);
	void UnregisterDataWrittenCallback();

	void RegisterRateBufferFullEvent(RATE_BUFFER_FULL_CALLBACK callback, void *p_user_data);
	void UnregisterBufferFullCallback();

	void RegisterFramePresentedEvent(FRAME_PRESENTED_CALLBACK callback, void *p_user_data, XULONG timeout_in_milli);
	void UnregisterFramePresentedCallback();

	XBOOL ShouldWaitForWrite();
	XI64 GetLastDisplayedPts(void);
	void SetLastWrittenPts(XI64 decoded_pts);

    XBOOL IsInterlacedScanType();
    static void CheckVideoProfileChangeTimerCallback(TIMER_EVENT timer_event, void *p_timer_owner);

    MS_STATUS GetVideoDecoderInfo(MS_DIAGNOSTICS_INFO *ms_diag_info);
    MS_STATUS GetAudioDecoderInfo(MS_DIAGNOSTICS_INFO *ms_diag_info);
    MS_STATUS GetSubtitleDecoderInfo(MS_DIAGNOSTICS_INFO *ms_diag_info);

    protected:

	enum DECODER_WRITER_STEP_STATE
	{
	    E_DECODER_WRITER_STEP_STATE_IDLE,
	    E_DECODER_WRITER_STEP_STATE_WAIT_DISCONTINUITY,
	    E_DECODER_WRITER_STEP_STATE_STALLING,
	    E_DECODER_WRITER_STEP_STATE_STEPPING_IFRAME
	};

	/************          MEMBERS           *************/

	ITEM    			*m_p_item;	/* A pointer to our item */
	DECODER_WRITER_STEP_STATE        m_step_state;       /* decoder writer state */
	MS_SRC_PUSH     		*m_p_attached_src;	/* Source Push filter attached to this filter. */
	FILTER_ROLE      		 m_role;	/* This filter may behave differently according to its role. E.g. AUDIO or VIDEO. */
	XBOOL   	 		 m_stop_sign;	/* communicates to the decoder thread that it should stop writing to the disk */
	char    	 		 m_decoder_dev_name[NDS_MAX_DEV_LENGTH];	/* String containing path to the device */
	char 		 		 m_clock_sync_dev_name[NDS_MAX_DEV_LENGTH];	/* String containing path to the device */
	int 		 		 m_decoder_fd;	/* file descriptor for the opened device */
	int              		 m_clock_sync_fd;	/* file descriptor for the opened device */
	XLONG   	 		 m_decoder_speed;	/* Current decoder speed */
	int                              m_encoding_type;         /* Media codec format */
	uint32_t                         m_decoder_skipMode;      /* Either SKIP_NONE or SKIP_AUTO */
	XBOOL                            m_decoder_is_support_enhanced_modes; /*Decoder enhanced set stream mode support (CDI 17+, WP1874) iarosov*/
	XBOOL                            m_decoder_is_codec_configurable; /* video decoder support codec configure (CDI 19, WP2859) */
	bool                             m_should_register_events; /* set to false after a job of unregister event is being run */
	XLONG                            m_user_speed;          /* Current user speed */
	XI64                             m_actual_time_anchor;
	XI64                             m_chunk_time_anchor;
	TIMER                            m_step_timer;
	DEST_PUSH_READ_NEEDED_INFO       m_stalled_read_needed_info;
	XBOOL                            m_decoder_enabled;

/* This two variables(m_subtitle_is_sync and m_subtitle_sync_pts) used only in video_decoder_writer for subtitle sync purpose */
	XBOOL                            m_subtitle_is_sync; /* To resume the subtitle delivery when displayed video pts is matching with upcoming data start pts. Subtitle sync is applicable to only normal play speed (1x) so this flag will be false for forward and rewind trick play cases.*/
	XI64                             m_subtitle_sync_pts; /* start pts of upcoming period video data, to be set as reference for subtitle sync */


	int                              m_diagnostics_fd;  /* file descriptor used for writing to a file everything that's written to the decoder */
	XI64                             m_last_written_chunk_time; /* time of last chunk written to the decoders */
	XI64                             m_last_displayed_pts;
	TIMER                            m_cache_last_displayed_pts_timer;
	XI64                             m_last_written_pts;
	RATE_BUFFER_STATE_CALLBACK       m_p_data_written_callback;
	void                                       *m_p_data_written_callback_user_data;
	RATE_BUFFER_FULL_CALLBACK        m_p_buffer_full_callback;
	void                            *m_p_buffer_full_callback_user_data;
	FRAME_PRESENTED_CALLBACK         m_frame_presented_callback;
	void                            *m_frame_presented_callback_user_data;
	XBOOL                            m_is_decoder_flushed;
	int                              m_video_decoder_registered_events;
	int                              m_audio_decoder_registered_events;

	TIMER                            m_frame_presented_timer;
	
	/*As per CDI spec driver to send NO_FRAME_TO_PRESENT only after FramePresented event so driver
	does not post NO_FRAME_TO_PRESENT event in few scenarios like trick to smooth playback ,audio
	language change , position jump etc but Client expect so show buffering. MS to simulate the same
	from Code. m_is_underflow_notify_needed used to identify trick to play scenario underflow needed or
	not. As of now we are using this trick to smooth play scenario.*/
	XBOOL                            m_is_underflow_notify_needed;

	/* I-TM related members */
	XBOOL                            m_is_in_iframe_tm;
	TIMER                            m_frame_decoded_timer;
	uint32_t                         m_step_iframe_monitor_id;
	uint32_t                         m_last_cancelled_step_monitor_id;
    uint32_t                         m_decoder_stream_mode; /* Store the current stream mode of the decoder, so we know whether it needs to be reconfigured. */
    uint32_t                         m_caps_version; /* Store the decoder capability version */
    uint32_t                         m_parameter_version; /* Store the parameter version from decoder. */
    XI64                             m_last_profile_checked_pts; /* stores last pts value for which video profile change is checked */
    TIMER                            m_video_profile_check_timer; /* timer for checking video profile change */

    private:
	enum DECODER_WRITER_STEP_EVENT_TYPE
	{
	    E_DW_STEP_EVENT_TYPE_UNDEFINED,
        E_DW_STEP_EVENT_TYPE_NEW_CHUNK,
        E_DW_STEP_EVENT_TYPE_SAME_CHUNK,
        E_DW_STEP_EVENT_TYPE_TIMER_ARRIVED,
        E_DW_STEP_EVENT_TYPE_CANCEL_READ_NEEDED,
	    E_DW_STEP_EVENT_TYPE_RESET_FSM,
	    E_DW_STEP_EVENT_TYPE_STEP_IFRAME,
	    E_DW_STEP_EVENT_TYPE_FRAME_DECODED,
	    E_DW_STEP_EVENT_TYPE_STEP_FRAME_ABORTED
	};

	enum DECODER_WRITER_OP_TYPE
	{
	    E_DECODER_WRITER_OP_WRITE_TO_DECODER,
	    E_DECODER_WRITER_OP_PREPARE_DECODER_JOB,
	    E_DECODER_WRITER_OP_STEP_IFRAME,
	    E_DECODER_WRITER_OP_ABORT_STEP_IFRAME
	};


	struct DECODER_WRITER_STEP_EVENT
	{
	    DECODER_WRITER_STEP_EVENT_TYPE type;
	    union {
		const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info;
	    } data;
	};

    typedef struct _MS_DECODER_VIDEO_BUFFER_INFO
    {
        XULONG       bufferSize;
        XULONG       currentUsage;
        XULONG       lastWrittenPosition;
        XULONG       lastDisplayedPosition;
    }MS_DECODER_VIDEO_BUFFER_INFO;

    typedef struct _MS_DECODER_AUDIO_BUFFER_INFO
    {
        XULONG       bufferSize;
        XULONG       currentUsage;
        XULONG       lastWrittenPosition;
    }MS_DECODER_AUDIO_BUFFER_INFO;

    typedef struct _MS_DECODER_SUBTITLE_BUFFER_INFO
    {
        XULONG       bufferSize;
        XULONG       currentUsage;
    }MS_DECODER_SUBTITLE_BUFFER_INFO;

    MS_DECODER_VIDEO_BUFFER_INFO     ms_video_decoder_buffer;
    MS_DECODER_AUDIO_BUFFER_INFO     ms_audio_decoder_buffer;
    MS_DECODER_SUBTITLE_BUFFER_INFO  ms_subtitle_decoder_buffer;


	void ConfigureDecoder(XLONG decoder_speed, XBOOL decoder_enabled);

	void PrepareForIframeTrickModes();

	void WriteToDecoder(const DEST_PUSH_READ_NEEDED_INFO *p_info);

	void StepIframe();

	void AbortStep();

	void DecoderWriterStepFsm(DECODER_WRITER_STEP_EVENT *p_event);

	void SetAnchors(const XI64 *p_chunk_time, const XI64 *p_current_time);

	void EmptyBuffersInternal(CDI_SERVER_NFY_FUNC p_func);
        /*Will be called only for discontinuity case like DAI period change*/
    	void EmptyBuffersInternalX(CDI_SERVER_NFY_FUNC p_func);

	void FlushAndWriteStalledInfo(void);
        /*Will be called only for discontinuity case like DAI period change*/
    	void FlushAndWriteStalledInfoX(void);

	XULONG GetTimeLeftForChunk(const XI64 *p_current_chunk, const XI64 *p_current_time, XLONG speed);

	XBOOL IsAudioOnly(void);

	const char *GetShortRoleName(void);
	const char *StepEventTypeToString(DECODER_WRITER_STEP_EVENT_TYPE event_type);
	const char *StepStateToString(void);
	const char* GetFilterRoleToString(int filter_role);
	/**
	 * @brief this function is called after frame presented to updade the m_last_displayed_pts Cached value.
	 */
	void UpdateLastDisplayedPtsOnFramePresented(void);

	void PollLastDisplayedPts(void);
	static void CacheLastDisplayedPts(CDISERVER_NFY_DATA *p_data);
	static void CacheLastDisplayedPtsTimerCallback(TIMER_EVENT timer_event, void *p_timer_owner);

	static void TimerExpired(TIMER_EVENT event, void *p_timer_owner);

	static void FrameDecodedTimerCallback(_in_ TIMER_EVENT  event,
					      _in_ void         *p_timer_owner);

	static void FramePresentedTimerCallback(_in_ TIMER_EVENT event,
					      _in_ void         *p_timer_owner);

	static void DecoderWriterStepAborted(EVENTMGR_NFY_DATA nfy_data);

	void HandleEmptyBufferCallback(MS_STATUS ms_status);
	uint32_t ConvertMsFrameRateToDecoderFrameRate(uint32_t frame_rate);

	/**
	 * @brief Job handler for MS_JOB_ID_PREPARE_VIDEO_DECODER and MS_JOB_ID_PREPARE_AUDIO_DECODER
	 *
	 * @param job_id Job ID
	 * @param operation Do or Undo
	 * @param p_user_data Should be pointer to this filter
	 *
	 * @temporal synchronous, immediate
	 */
	static void HandlePrepareDecoderJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	/* clock sync jobs */
	static void HandleResolveClockSyncJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	static void ResolveClockSyncCallback(
	    void       			*p_user_data,
	    XCONNECTION            	 xconn,
	    RESOLVE_DEVICE_RESULT 	*p_results,
	    int                    	 num_results);

	static void HandlePrepareClockSyncJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	static void 	PrepareClockSyncCallback(CDISERVER_NFY_DATA *p_data);
	static void 	TerminateClockSyncCallback(CDISERVER_NFY_DATA *p_data);
	static void  	EmptyBufferCallback(CDISERVER_NFY_DATA *p_data);
	static void  	FlushBeforeWriteCompleted(CDISERVER_NFY_DATA *p_data);
    /*Will be called only for discontinuity case like DAI period change*/
	static void     FlushBeforeWriteCompletedX(CDISERVER_NFY_DATA *p_data);

    /**
	 * @brief Job handler for MS_JOB_ID_RESOLVE_VIDEO_DECODER and MS_JOB_ID_RESOLVE_AUDIO_DECODER
	 *
	 * @param job_id Job ID
	 * @param operation Do or Undo
	 * @param p_user_data Should be pointer to this filter
	 *
	 * @temporal synchronous, immediate
	 */
	static void HandleResolveDecoderJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	/**
	 * @brief Callback for resolve decoder function
	 *
	 * @param p_user_data See resolve decoder definition
	 * @param xconn       See resolve decoder definition
	 * @param p_results   See resolve decoder definition
	 * @param num_results See resolve decoder definition
	 *
	 * @temporal synchronous/asynchronous, immediate/long
	 * @sa
	 */
	static void ResolveDecoderCallback(
	    void                  *p_user_data,
	    XCONNECTION            xconn,
	    RESOLVE_DEVICE_RESULT *p_results,
	    int                    num_results);

	/**
	 * @brief Job handler for MS_JOB_ID_START_VIDEO_DECODER and MS_JOB_ID_START_AUDIO_DECODER
	 * @param job_id Job ID
	 * @param operation Do or Undo
	 * @param p_user_data Should be pointer to this filter
	 *
	 * @temporal synchronous, immediate
	 *
	 */
	static void HandleStartDecoderJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	/**
	 * @brief Job handler for MS_JOB_ID_QUERY_VIDEO_DECODER_CAPABILITIES
	 * @param job_id Job ID
	 * @param operation Do
	 * @param p_user_data Should be pointer to this filter
	 *
	 * @temporal synchronous, immediate
	 *
	 */
	static void HandleQueryVideoDecoderCapabilities(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	/**
	 * @brief Job handler for MS_JOB_ID_QUERY_VIDEO_DECODER_CAPABILITIES
	 * @param job_id Job ID
	 * @param operation UnDo
	 * @param p_user_data Should be pointer to this filter
	 *
	 * @temporal synchronous, immediate
	 *
	 */
	static void HandleRegisterDecodersEventsJob(
	    uint32_t        job_id,
	    JOB_OPERATION   operation,
	    void           *p_user_data);

	static void QueryDecoderCallback(CDISERVER_NFY_DATA *p_data);

	/**
	 * @brief Get number of available bytes in decoder's rate buffer.
	 *        Called on worker thread's context.
	 *        Wrapper to equivalent (per decoder type) calls to CDI proxy.
	 *
	 * @param xcon           xcon of decoder
	 * @param fd             file descriptor of decoder
	 * @param decoder_type   video or audio
	 *
	 * @return Number of available bytes in rate buffer
	 *
	 */
	static int GetAvailableBytesInRateBuffer(XCONNECTION xcon,
						 int         fd,
						 FILTER_ROLE decoder_type,
						 XBOOL is_secure);

	int PrintSingleHeader(const char *buf, XULONG size);
	void PrintPesHeadersInSingleBuffer(char *buf, XULONG size);
	void PrintPesHeadersToLog(const DEST_CONTENT_HEADER *p_dest_cont_header);

	/*****************************************************************************\
		\Decoder Server Functions
        \*****************************************************************************/

	/**
	 * @brief Called on a worker thread and writes to the decoder.
	 *
	 * @param data See THREAD_POOL_NFY_DATA
	 *
	 * @temporal asynchronous
	 * @post DecoderWriterWriteCompleted is called once operation completes
	 * @sa DecoderWriterWriteCompleted
	 */
	static void DecoderServerWriteToDecoder(THREAD_POOL_NFY_DATA data);

	/**
	 * @brief Writes to a decoder.
	 *        Called on worker thread's context.
	 *        Wrapper to equivalent (per decoder type) calls to CDI proxy.
	 *
	 * @param xcon           xcon of decoder
	 * @param fd             file descriptor of decoder
	 * @param decoder_type   video or audio
	 * @param buf            buffer to write
	 * @param nbyte          number of bytes to write
	 *
	 * @return number of bytes written, -1 on error.
	 *
	 * @temporal synchronous, long
	 */
	static int WriteByDecoderType(XCONNECTION xcon,
				      int fd,
				      FILTER_ROLE decoder_type,
				      const void *buf,
				      size_t nbyte,
	                              int diagnostics_fd);


	/**
	 * @brief Called on event manager thread to notify the completion of write to decoder
	 *
	 * @param nfy_data See EVENTMGR_NFY_DATA
	 *
	 */
	static void DecoderWriterWriteCompleted(EVENTMGR_NFY_DATA nfy_data);

	/**
	 * @brief CDI SERVER callback for Start Decoders call
	 *
	 * @param p_data Callback's data
	 *
	 */

	/**
	 * @brief  calls to Step Iframe from the decoder writer thread
	 * @pre
	 *
	 * @param data msg from the event manegr including the needed data for the operation
	 *
	 * @temporal synchronous/asynchronous, immediate/long
	 * @sa
	 */
	static void DecoderServerStepIframe(THREAD_POOL_NFY_DATA data);

	/**
	 * @brief  writes an EOS (end of stream should be writen to the decoder after every iframe in I-TM mode) marker into the decoder.
	           the EOS is being packed in a PES packet
	 * @pre
	 *
	 * @param xcon
	 * @param video_dcecoder_fd
	 * @param diagnostics_fd
	 *
	 * @return 0 on success -1 on failure
	 *
	 * @temporal synchronous
	 * @sa
	 */
    static int DecoderServerWriteEosMarkerIntoVideoDecoder(XCONNECTION      xcon,
                                   int              video_dcecoder_fd,
                                   int              diagnostics_fd,
                                   int              cdi_encoding_type,
                                   XBOOL            is_secure);
	/**
	 * @brief calles the AbortStep CDI proxy func from the decoder writer thread
	 * @pre
	 *
	 * @param data msg from the event manegr including the needed data for the operation
	 *
	 * @temporal synchronous/asynchronous, immediate/long
	 * @sa
	 */
	static void DecoderServerAbortStepIframe(THREAD_POOL_NFY_DATA data);
	/**
	 * @brief Called on a worker thread and opens a decoder.
	 *
	 * @param data See THREAD_POOL_NFY_DATA
	 *
	 * @temporal asynchronous
	 * @post DecoderWriterOpenCompleted is called once operation completes
	 * @sa DecoderWriterOpenCompleted
	 */
	static void DecoderServerOpenDecoder(THREAD_POOL_NFY_DATA data);

	/**
	 * @brief Called on event manager thread to notify the completion of opening decoder
	 *
	 * @param nfy_data See EVENTMGR_NFY_DATA
	 *
	 */
	static void DecoderWriterOpenCompleted(EVENTMGR_NFY_DATA nfy_data);

	/**
	 * @brief CDI SERVER callback for Start Decoders call
	 *
	 * @param p_data Callback's data
	 *
	 */
	static void StartDecodersCallback(CDISERVER_NFY_DATA *p_data);

	/**
	 * @brief CDI SERVER callback for Stop Decoders call
	 *
	 * @param p_data Callback's data
	 *
	 */

	static void StopDecodersCallback(CDISERVER_NFY_DATA *p_data);

	/**
	 * @brief Empty CDI SERVER callback
	 *
	 * @param p_data Callback's data
	 *
	 */
	static void CdiServerStubCb(CDISERVER_NFY_DATA *p_data);

    static void GetLastWrittenPts(DECODER_WRITER_FILTER  *p_this, XBOOL *p_has_advanced, XI64 *p_last_written_pts);
	static void GetLastChunkTime(DECODER_WRITER_FILTER  *p_this, XBOOL *p_has_advanced, XI64 *p_last_chunk_pts);

	/**
			 * @brief Callback for starting decoder
			 *
			 * @param p_data Callback's data
			 *
			 */
	static void StartDecodersCb(CDISERVER_NFY_DATA *p_data);

	/**
		 * @brief Callback for stopping decoder
		 *
		 * @param p_data Callback's data
		 *
		 */
	static void StopDecodersCb(CDISERVER_NFY_DATA *p_data);


	/**
	 * @brief general callback for retrieving PTS from the decoders.
	 *
	 * @param p_data notification data
	 *
	 * @temporal asynchronous, immediate/
	 */
	static void GetPtsCallbackForUserPosByPts(CDISERVER_NFY_DATA *p_data);

	/**
	 * @brief callback from CDI when event registration complete
	 * @pre   StartDecoderMonitoring
	 *
	 * @param p_data
	 *
	 * @temporal synchronous, immediate
	 */
	static void RegisterDecoderEventsCallback(CDISERVER_NFY_DATA *p_data);
	/**
	 * @brief will start listening on the registered events held by the
	 * @pre decoders are started.
	 *
	 * @return MS STATUS
	 *
	 * @temporal synchronous, immediate
	 */

	MS_STATUS StartDecoderMonitoring(int new_video_events_to_register, int new_audio_events_to_register);
	/**
	 * @brief unregisters on no frame/no sample events.
	 * @pre StartDecoderMonitoring
	 *
	 * @return status of the operation
	 *
	 * @temporal asynchronous, immediate
	 * @note There is no check for whether there is audio/video. there is an assumption that if this method
	 * was called , then we're registered. also , if this method is called, than according to the filter's
	 * role we can unregister...
	 */

	MS_STATUS StopDecoderMonitoring(int video_events_to_stop_listen, int audio_events_to_stop_listen);

	/**
	 * @brief callback function on CDI proxy thread that the monitor FSM has event.
	 * @pre StartDecoderMonitoring.
	 *
	 * @param fd             vidoe/audio decoder on which we received the event.
	 * @param p_user_data    cookie.
	 * @param events         specific event. we can expect only no frame event.
	 * @param monitor_handle the monitor handle. we're not using it here.
	 *
	 * @temporal synchronous/asynchronous, immediate/long
	 */
	static void CdiProxyMonitorCallback(int    fd,
				     void  *p_user_data,
				     int    events,
				     int    monitor_handle);
	/**
	 * @brief The event itself from the event manager thread.
	 * @pre  CdiProxyMonitorCallback
	 *
	 * @param nfy_data  event manager data.
	 *
	 * @temporal synchronous, immediate
	 * @sa
	 */
	static void DecoderEventHandler(EVENTMGR_NFY_DATA nfy_data);

	/**
	 * @brief Decoder event handling from teh monitor FSM.
	 * @pre DecoderEventHandler
	 *
	 * @temporal synchronous, immediate
	 */

	void HandleDecoderEventArrived();

	/**
	 * @brief returns a string representation of the given operation
	 *
	 * @param op The Decoder Writer operation type
	 *
	 * @return a string representation of the given operation
	 *
	 * @temporal synchronous, immediate
	 */
	static const char* DecoderWriterOperationToString(_in_ DECODER_WRITER_OP_TYPE op);

	int ConvertItemEncodingType2CdiEncodingType(ITEM_VIDEO_ENCODING_TYPE item_enc_type);

	static MS_COMPONENT_TYPE FilterRole2MSComponentType(FILTER_ROLE filter_role);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	/* Handling procfs debug */
	static TIMER DriverDebugTimer;
	static XBOOL DriverDebugIsStarted;
	static XULONG DriverDebugFrequency;

	void HandleDecoderProcfsDebug(
	    _in_ JOB_OPERATION operation,
	    _in_ XBOOL         is_video_decoder,
	    _in_ XBOOL         is_audio_decoder);

	static void DriverDebugTimerTick(
	    _in_ TIMER_EVENT event,
	    _in_ void *p_timer_owner);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

	/*Callback for get position call*/
	FILTER_GET_POSITION_CALLBACK m_get_position_callback;

	void * m_p_get_position_user_data;

	int m_diagnostics_print_pes_header_frequency;
	int m_diagnostics_print_pes_header_counter;

	/*
	   Number of bytes in the next buffer that belong to the previous pes packet.
	*/
	int    m_bytes_of_reported_pes_packet;

	/*
	   buffer containing partial pes header which was not processed
	 */
	unsigned char   m_pes_header_buffer[MAX_PES_HEADER];
	XULONG    m_stored_bytes_in_pes_header_buffer;
	/*this variable will be true when decode is not really started but only the start decoder job is marked as done. Decoder will be really started only when source has given data and some data is written to decoders. Then this variable will be marked as false*/
	XBOOL m_decoder_fake_started;

	XBOOL m_frame_presented;
	XBOOL m_user_decoder_enabled;       /* the decoder status requested by user */
    };
};
#endif

#endif  /* DECODER_WRITER_H */

