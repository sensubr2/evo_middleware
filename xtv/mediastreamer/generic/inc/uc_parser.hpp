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

/** @addtogroup uc_parser uc_parser
 * @{
 */
/**
 * 
 * @file   uc_parser.hpp
 * @author Yigal Reiss
 * @date   Mon Jan 10 13:11:09 2011
 * 
 * @brief  Decleration of UC Parser Filter
 * 
 */

#ifndef _UC_PARSER_HPP_
#define _UC_PARSER_HPP_

/*****************************************************************************\
\Include files								    
\*****************************************************************************/

/* system include files */							    

/* project include files */						    
#ifdef __cplusplus
extern "C" {
#endif
#include "ms_types.h"
#include "uc_server.h"
#include "ms_utils.hpp"
#ifdef __cplusplus
}
#endif
#include "filter.hpp"
#include "srcpull.hpp"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

typedef enum _UC_PLAY_STRATEGY
{
    E_UC_PLAY_STRATEGY_NONE=0,
    E_UC_PLAY_STRATEGY_SMOOTH,
    E_UC_PLAY_STRATEGY_JUMP_PLAY,
    E_UC_PLAY_STRATEGY_I_FRAME,
    E_UC_PLAY_STRATEGY_PAUSED,
    E_UC_PLAY_STRATEGY_LAST
} UC_PLAY_STRATEGY;


/* Considering 25 slots for caching subtitle segment timeline. With each having 20 frames PTS-SegTimeline pair */
#define MAX_DASH_SEG_TIMELINE_ENTRIES_LIST    25

#ifdef __cplusplus

namespace MSCPP
{
    class UC_PARSER_FILTER:public MS_FILTER, public MS_SRC_PULL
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

		/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PULL >>>>>>>>>>>>>>>>>*/
		virtual MS_FILTER *SrcPullCast2Filter();

		virtual void Command(_in_ MS_DEST_PULL   *p_caller,
				     _in_ const SRC_CMD        *p_command);

		virtual void QueryProp(
		    _in_     MS_DEST_PULL       *p_caller,
		    _in_out_ SRC_PULL_QUERY     *p_query);

		virtual void Read(_in_ MS_DEST_PULL             *p_caller,
				  _in_ const SRC_PULL_READ_INFO *p_info);

		virtual void CancelRead(
		    _in_ MS_DEST_PULL *p_caller);

		virtual void AttachDest(_in_ ITEM         *p_item,
					_in_ MS_DEST_PULL *p_dest);

		virtual void DetachDest(_in_ ITEM        *p_item);

		/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/

		/*
		 * @brief Initializes the UC PARSER Filter module
		 *
		 * @return MS_STATUS_OK on success.
		 *         MS_STATUS_ERROR on error.
		 *
		 * @temporal synchronous, immediate
		 */
		static MS_STATUS Init(void);

		/**
		 * @brief Terminates the UC PARSER Filter module
		 *
		 * @temporal synchronous, immediate
		 */
		static void Term(void);

		static MS_STATUS DeclareMemory(int num_instances);

		/**
		 * @brief Getting EsParams at response time if es_params NULL.
		 *
		 * @temporal synchronous, immediate
		 */
	    static AVCU_API_ES_PARAMS *GetEsParams(void *p_uc_parser,AVCU_API_STREAM_ID stream_id);

	    static XBOOL IsContentSecure(void *p_uc_parser);

		/**
		 * @brief Constructor of UC PARSER Filter
		 *
		 * @param p_this pre-allocated object to construct.
		 * @param p_item item managing the connection to which this filter is related.
		 *
		 * @temporal synchronous, immediate
		 */
		UC_PARSER_FILTER(_in_ ITEM             *p_item);

		/**
		 * @brief Destructs a filter object.
		 *
		 * @param p_this Filter to destroy
		 *
		 * @temporal synchronous, immediate
		 */
		~UC_PARSER_FILTER();

		/**
		 * @brief Attaches a video destination pull filter to this UC PARSER Filter
		 *
		 * @param p_this The base filter of this UC PARSER Filter.
		 * @param p_dest_filter The destination filter which is to be attached to this filter.
		 *
		 * @temporal synchronous, immediate
		 */
		void AttachVideoDest(MS_DEST_PULL *p_dest_filter);

		/**
		 * @brief Attaches a audio destination pull filter to this UC PARSER Filter
		 *
		 * @param p_this The base filter of this UC PARSER Filter.
		 * @param p_dest_filter The destination filter which is to be attached to this filter.
		 *
		 * @temporal synchronous, immediate
		 */
		void AttachAudioDest(MS_DEST_PULL *p_dest_filter);

	     /**
		 * @brief Attaches a subtitles destination pull filter to this UC PARSER Filter
		 *
		 * @param p_this The base filter of this UC PARSER Filter.
		 * @param p_dest_filter The destination filter which is to be attached to this filter.
		 *
		 * @temporal synchronous, immediate
		 */
	    void AttachSubtitlesDest(MS_DEST_PULL *p_dest_filter);

		/**
		 * @brief Retreive the stream caps object from UC PARSER
		 *
		 * @param p_stream_caps out parameter. pointer to the streams caps place holder.
		 *
		 * @return MS_STATUS_OK on success.
		 *         MS_STATUS_ERROR on error.
		 *
		 * @temporal synchronous, immediate
		 *
		 */
		MS_STATUS GetStreamTMCaps(uint32_t  *p_stream_caps);

		/**
		 * @brief Retreive the stream info object from UC PARSER
		 *
		 * @param p_p_streams_info pointer to pointer to the streams info object returned.
		 *
		 * @return MS_STATUS_OK on success.
		 *         MS_STATUS_ERROR on error.
		 *
		 * @temporal synchronous, immediate
		 *
		 */
		MS_STATUS GetComponents(MS_USER_CONTENT_COMPONENTS  **p_p_components_info);

		/**
		 * @brief saves the time to seek upon  read request..
		 * @pre
		 *
		 * @param pos_time
		 *
		 * @temporal synchronous/asynchronous, immediate/long
		 * @sa
		 */
		void SetInitialPosition(XI64 pos_time, XBOOL is_playback_direction_forward);

		/**
		* @brief get the position with respect to type.
		* @pre
		*
		* @param position_type
		*
		* @temporal
		* @sa
		*/
		void GetPosition(AVCU_API_POSITION_TYPE position_type);

		/**
		* @brief get the position with respect to type.
		* @pre
		*
		* @param position_type
		*
		* @temporal
		* @sa
		*/
	    void GetPosition(AVCU_API_POSITION_TYPE position_type,
	                    FILTER_GET_POSITION_CALLBACK  callback,
	                    void *p_user_data);
		/**
		 * @brief
		 * @pre
		 *
		 * @param strategy
		 * @param duration
		 * @param gap
		 * @param pos_time
		 * @param speed
		 * @param is_smooth_speed_change
		 *
		 * @temporal synchronous/asynchronous, immediate/long
		 * @sa
		 */
		virtual void ConfigurePlayStrategy(	UC_PLAY_STRATEGY    strategy,
							MS_DURATION         duration,
							XLONG               gap,
							XI64                pos_time,
							XLONG               speed,
							XBOOL               is_smooth_speed_change);

		/**
		* @brief
		* @pre
		*
		*
		* @temporal synchronous/asynchronous, immediate/long
		* @sa
		*/
		UC_PLAY_STRATEGY GetCurrentPlayStrategy(void);

		/**
		* @brief
		* @pre
		*
		*
		* @temporal synchronous/asynchronous, immediate/long
		* @sa
		*/	XULONG GetCurrentTrickSpeed(void);

		void SetStreamSelection(AVCU_API_STREAM_ID  video_stream_id,
					AVCU_API_STREAM_ID  audio_stream_id,
					AVCU_API_STREAM_ID  subs_stream_id,
					int32_t             audio_offset,
					int32_t             subs_offset);

		/**
		* @brief stream selection for next period(prior download) when mpd has multi-period with different adaptation set order
		* across periods.
		* @pre
		*
		* @temporal synchronous, immediate
		* @sa
		*/
		void SetNewPeriodStreamSelection(AVCU_API_STREAM_ID			video_id
								,AVCU_API_STREAM_ID audio_id,AVCU_API_STREAM_ID subtitle_id);

		/**
		* @brief Updating new period streamIDs in UCParser. When mpd has multi-period with different adaptation set order
		* across periods.
		* @pre
		*/
		void UpdateNewPeriodStreamID(AVCU_API_STREAM_ID video_stream_id,
								AVCU_API_STREAM_ID audio_stream_id,
								AVCU_API_STREAM_ID subs_stream_id,
								int32_t audio_offset,
								int32_t subs_offset);
		/**
		* @brief Refresh list of components being selected for playback
		* @pre
		*
		*
		* @temporal synchronous, immediate
		* @sa
		*/
		void RefreshComponent(MS_COMPONENT_TYPE  comp_type,
			AVCU_API_STREAM_ID	stream_id);

		void SetIsStreaming(XBOOL is_streaming);

	    /**
	    * @brief Discard the time_line infos, for the pts requested. It will clear the
	    * expired pts(less pts) values also.
	    * @pre
	    *
	    *
	    * @temporal synchronous, immediate
	    * @sa
	    */
	    void DiscardSegmentTimeline(XI64 segment_pts_to_discard);

	    MS_STATUS GetSegmentTimeline(MS_DASH_SEGMENT_TIMELINE *dash_seg_time);

	    /**
	    * @brief Sends the new period stream update to item, Once NO_FRAME_TO_PRESENT
	    * received from decoder.
	    * @pre
	    */
	    void SendNewPeriodUpdatedStreamToItem();

	    /**
	    * @brief store the new period stream details.
	    * @pre
	    */
	    void StoreNewPeriodStreams(AVCU_API_STREAM_INFO* avcu_stream_info,AVCU_API_SELECTED_STREAM *new_period_stream_info);

	    /**
	    * @brief To Free the extra Data info of MS_USER_CONTENT_COMPONENTS.
	    * @pre
	    */
	    void FreeExtraData(
	        MS_USER_CONTENT_COMPONENTS *p_components);

	    /**
	    * @brief Update the MS_USER_CONTENT_COMPONENTS extraData to items variable.
	    * @pre
	    */
	    void UpdateExtraDataToItem(
	        MS_USER_CONTENT_COMPONENTS *p_components);

	    /**
	    * @brief Build only MS user content component stream details only from AVCU stream struct.
	    * @pre
	    */
	    void BuildMsUserContentComponentsFromAvcuStreamsEx(
	        AVCU_API_STREAM_INFO *p_avcu_streams_info,MS_USER_CONTENT_COMPONENTS *p_components,XBOOL *is_should_swap_endianes);

	    void ClearSegmentTimelineCache(void);
	    void ClearSegmentPeriodInfo(UC_SERVER_STREAM uc_clearstream);
	    void ClearStreamProfileInfoCache(void);
	    void CheckVideoProfileChange(XI64 last_displayed_pts_as_xi64, XBOOL *is_profile_changed, STREAM_PROFILE* video_profile);
	    void UpdateIfVideoProfileChanged(uint16_t indx, XBOOL *is_profile_changed, STREAM_PROFILE* video_profile);
        MS_ABR_ASSET_TYPE ConvertAVCUAssetTypeToMS(AVCU_API_ABR_ASSET_TYPE abr_asset_type);
	    private:
		enum UC_PARSER_FSM_STATE
		{
		    E_UC_PARSER_ST_INVALID = 0,
		    E_UC_PARSER_ST_IDLE,
		    E_UC_PARSER_ST_READING,
		    E_UC_PARSER_ST_READING_AND_STALLED,
		    E_UC_PARSER_ST_STALLED,
		    E_UC_PARSER_ST_STALLING,
		    E_UC_PARSER_ST_CANCELED,
		    E_UC_PARSER_ST_CANCELED_AND_STALLED,
		    E_UC_PARSER_ST_LAST
		};

		enum UC_PARSER_FSM_EVENTS
		{
		    E_UC_PARSER_EV_INVALID = 0,
		    E_UC_PARSER_EV_READ,
		    E_UC_PARSER_EV_READ_DONE,
		    E_UC_PARSER_EV_STALL,
		    E_UC_PARSER_EV_RESUME,
		    E_UC_PARSER_EV_CANCEL,
		    E_UC_PARSER_EV_LAST
		};

		enum UC_PARSER_FSM_ACTION
		{
		    E_UC_PARSER_ACT_INVALID = 0,
		    E_UC_PARSER_ACT_AVCU_READ,
		    E_UC_PARSER_ACT_AVCU_STALL,
		    E_UC_PARSER_ACT_AVCU_RESUME,
		    E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE,
		    E_UC_PARSER_ACT_HALT_AVCU_CONTEXT,
		    E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT,
		    E_UC_PARSER_ACT_LAST
		};

		struct EVENT_EXTRA_DATA
		{
		    MS_STATUS status;
		    union
		    {
				UCSRV_READ_RESPONSE_NFY_DATA *read_respone_data;
		    } u;
		};

		void EventsFsm(UC_PARSER_FSM_EVENTS event,EVENT_EXTRA_DATA *event_data);
		void EventsFsm_SetState(UC_PARSER_FSM_STATE new_state);
		void EventsFsm_DoAction(UC_PARSER_FSM_ACTION action,EVENT_EXTRA_DATA *event_data);
		void EventsFsm_HandleRead(EVENT_EXTRA_DATA *event_data);
		void EventsFsm_HandleReadDone(EVENT_EXTRA_DATA *event_data);
		void EventsFsm_HandleStall(EVENT_EXTRA_DATA *event_data);
		void EventsFsm_HandleResume(EVENT_EXTRA_DATA *event_data);
		void EventsFsm_HandleCancel(EVENT_EXTRA_DATA *event_data);
		const char *EventsFsm_EventToString(UC_PARSER_FSM_EVENTS event);
		const char *EventsFsm_StateToString(UC_PARSER_FSM_STATE state);
		const char *EventsFsm_ActionToString(UC_PARSER_FSM_ACTION action);

		struct MS_FRAME_RATE
		{
			float						frame_rate_val;
			MS_DECODER_FRAME_RATE_VALUE decoder_frame_rate;
		};

		#define UC_PARSER_NUM_FRAME_RATE_VALUES	(E_MS_DECODER_FRAME_RATE_VALUE_LAST - 1)

		MS_FRAME_RATE m_frame_rate_matrix[UC_PARSER_NUM_FRAME_RATE_VALUES];

		void InitFrameRateMatrixEntry(MS_FRAME_RATE *p_fr_entry, float frmae_rate_val, MS_DECODER_FRAME_RATE_VALUE decoder_frame_rate);

		MS_DECODER_FRAME_RATE_VALUE ConvertAvcuFrameRateToMsFrameRate(float frame_rate);
		/**
		 * @brief Job handler for MS_JOB_ID_OPEN_AVCU_CONTEXT.
		 *
		 * @see Job Handler Function Prototype (HandleJobFunc in graph_engine.h)
		 */
		static void HandleOpenContextJob(
		    uint32_t        job_id,
		    JOB_OPERATION   operation,
		    void           *p_user_data);

		/**
		 * @brief Callback passed to AVCU Server
		 *
		 * @param p_data Avcu Server callback data
		 *
		 * @temporal synchronous, immediate
		 *
		 * @note: UcSrvCb is called in response to asynchronous calls to AVCU Server.
		 *        It is called on the event manager's context.
		 */
		static void UcSrvCb(UCSRV_NFY_DATA *p_data);

		/**
		 * @brief Callback passed to AVCU Server
		 *
		 * @param p_data Avcu Server callback data
		 * @param[out] pts Last displayed PTS.
		 *
		 * @return MS_STATUS_OK on success.
		 *         MS_STATUS_ERROR on error.
		 *
		 * @note: UcSrvGetLastDisplayedPtsCb is called when AVCU needs to know last displayed PTS.
		 */
		static SYSTEM_STATUS UcSrvGetLastDisplayedPtsCb(void *p_data, xint64_t *pts);

		/**
		 * @brief Finds an AVCU stream params by the stream id
		 *
		 * @param p_this This filter
		 * @param id Id of the stream
		 *
		 * @return Pointer to the stream params. NULL if not found.
		 *
		 * @temporal synchronous, immediate
		 */
		AVCU_API_ES_PARAMS *FindAvcuStreamById(AVCU_API_STREAM_ID id);

		/**
		 * @brief Handle completion of AVCU Server read request
		 *
		 * @param p_this this filter
		 * @param p_response read response data
		 *
		 */
		void HandleRequestCompleted(
		    UCSRV_READ_RESPONSE_NFY_DATA *p_response,
		    MS_STATUS ms_status);

		/**
		 * @brief Calls the DESTPULL_ReadDone of the 'p_dest' destination.
		 *
		 * @param p_last_request Last request from the destination.
		 * @param p_response     AVCU Server response for the request from the destination
		 * @param p_dest         The destination
		 * @param is_eof         Whether to report EOF in the dest content header
		 * @param is_discontinuous Whether to set the discontinuity flag. Set when seek was done
		 * @param stream_type_str "VIDEO", "AUDIO" or "SUBTITLES" (for print purpuses)
		 *
		 */
		void HandleReadDone(
		    SRC_PULL_READ_INFO              *p_last_request,
		    UCSRV_SINGLE_STREAM_RESPONSE    *p_response,
		    MS_DEST_PULL                    *p_dest,
		    int                              is_eof,
		    XBOOL                            is_discontinuous,
		    const int                      stream_type,
		    MS_STATUS                        ms_status);

		/**
		 * @brief Creates a MS_USER_CONTENT_COMPONENTS object from a AVCU_API_STREAM_INFO object
		 *
		 * @param p_avcu_streams_info AVCU Strems Info used for updating "m_components"
		 *
		 */
		void BuildMsUserContentComponentsFromAvcuStreams(
		    AVCU_API_STREAM_INFO        *p_avcu_streams_info);

		void ConvertMsUserContentComponentsFromAvcuStreams(
		    AVCU_API_STREAM_INFO		*p_avcu_streams_info,
		    MS_USER_CONTENT_COMPONENTS *p_components);

		/**
		 * @brief Maps AVCU encoding values to MS encoding values
		 *
		 * @param avcu_enc_type AVCU Encoding Type
		 *
		 * @return MS Enecoding Type. May be MS_COMPONENT_ENC_TYPE_INVALID if the mapping is not known.
		 *
		 */
		static MS_COMPONENT_ENCODING_TYPE AvcuEncToMsEnc(AVCU_API_STREAM_ENCODING_TYPE avcu_enc_type);

		static ITEM_VIDEO_ENCODING_TYPE AvcuEncToItemEnc(AVCU_API_STREAM_ENCODING_TYPE avcu_enc_type);
		static ITEM_VIDEO_ENCODING_TYPE MSEncToItemEnc(MS_COMPONENT_ENCODING_TYPE avcu_enc_type);

		/**
		 * @brief Converts AVCU_API_CONTEXT_CAPS to MS_STREAM_TM_CAPS
		 *
		 * @param p_avcu_stream_caps in parameter. AVCU Strems caps
		 * @param p_ms_stream_tm_caps out parameter. MS Strems caps
		 *
		 */
	#if defined(SYSTEM_TYPE_FUSION) || defined(MS_ENABLE_MPEG_DASH)
		static void AVCUStreamCapsToMSStreamCaps(AVCU_API_CONTEXT_CAPS *p_avcu_stream_caps,
							 uint32_t *p_ms_stream_tm_caps);
	#endif

	    static MS_STATUS LoadConfiguration();

		/**
		 * @brief Initializes header with default values
		 *
		 * @param p_header header to initialize
		 *
		 * @temporal synchronous, immediate/
		 */
		static void InitDestContentHeader(DEST_CONTENT_HEADER *p_header);

		void StoreReadRequest(MS_DEST_PULL *p_caller, const SRC_PULL_READ_INFO *p_params);

		XBOOL AllActiveComponentsRequested(void);

		void BuildRequestAndUpdateTmInfo(UCSRV_READ_REQUEST *p_request, XBOOL *p_is_jump_to_bof);

		void BuildVideoRequest(UCSRV_SINGLE_STREAM_REQUEST *p_request);

		void BuildAudioRequest(UCSRV_SINGLE_STREAM_REQUEST *p_request);

		void BuildSubtitlesRequest(UCSRV_SINGLE_STREAM_REQUEST *p_request);

		void UpdateTmInfoByResponse(UCSRV_SINGLE_STREAM_RESPONSE  *p_response);

		void ActionFsm();

		void HandleRead();

	    void StoreSegmentPeriodInfo(UCSRV_SINGLE_STREAM_RESPONSE   *p_response,UC_SERVER_STREAM type);

	    MS_STATUS StoreSegmentTimeline(UCSRV_DASH_SEG_TIMELINE *segment_time_line);

	    MS_STATUS StoreStreamProfile(UCSRV_STREAM_PROFILE_LIST *video_profile);

		ITEM                    *p_m_item;            /* A pointer to our item */

		MS_DEST_PULL            *p_m_video_dest;      /* video destination filter. Setting this member to null indicates no
								 video destination. */
		MS_DEST_PULL            *p_m_audio_dest;      /* audio destination filter. Setting this member to null indicates no
								 audio destination. */
		MS_DEST_PULL            *p_m_subtitles_dest;  /* subtitles destination filter. Setting this member to null indicates no
	                                                         subtitles destination. */

		AVCU_API_STREAM_ID      m_video_stream_id;    /* Identification of the video stream as provided by the AVCU component / server.
								  In the case of no video stream, this member should be set to
								  AVCU_API_STREAM_ID_ILLEGAL*/
		AVCU_API_STREAM_ID      m_audio_stream_id;    /* Identification of the audio stream as provided by the AVCU component / server.
								  In the case of no audio stream, this member should be set to
								  AVCU_API_STREAM_ID_ILLEGAL*/

		AVCU_API_STREAM_ID      m_subs_stream_id;    /* Identification of the subtitles stream as provided by the AVCU component / server.
								 In the case of no subtitles stream, this member should be set to
								 AVCU_API_STREAM_ID_ILLEGAL*/

	    AVCU_API_STREAM_ID      m_new_period_video_stream_id;    /* Identification of the new period video stream_id as provided by the AVCU component / server.
	                            In the case of no upcoming video stream, this member should be set to
	                            AVCU_API_STREAM_ID_ILLEGAL*/
	    AVCU_API_STREAM_ID      m_new_period_audio_stream_id;    /* Identification of the new period audio stream_id as provided by the AVCU component / server.
	                            In the case of no upcoming audio stream, this member should be set to
	                            AVCU_API_STREAM_ID_ILLEGAL*/
	    AVCU_API_STREAM_ID      m_new_period_subs_stream_id;	  /* Identification of the new period subtitles stream_id as provided by the AVCU component / server.
	                            In the case of no upcoming subtitles stream, this member should be set to
	                            AVCU_API_STREAM_ID_ILLEGAL*/

		int32_t                 m_audio_offset;      /* audio offset in milliseconds. The play is delayed by the offset if it is positive
							         and displayed earlier when the value is negative*/

		int32_t                 m_subs_offset;       /* subtitles offset in milliseconds. The display is delayed by the offset if it is positive
							         and displayed earlier when the value is negative*/

	    XBOOL                   m_is_eop_download_triggered; /* Its used to identify subtitle refresh triggered for new stream_id in first period.
							         When already next period(2nd period) data received. */

		/**
		 * NOTE:
		 * Stream read requests (video and audio) from the UC PARSER Filter are made independently by the different destination filters.
		 * However the requests are forwarded to the AVCU component / server collectively, when all destination streams made their requests.
		 * Only a single request can be handled by the AVCU component / server at any time and every destination can make a read request only
		 * after the previous request has been answered.
		 * Consequently, at most a single request can be pending (requested from UC PARSER Filter but not forwarded to AVCU
		 * Component / server)
		 * for every stream. This request is stored in the fields below and
		 */

		SRC_PULL_READ_INFO      m_last_video_request; /* Copy of a read request that was issued by the video destination and which
								 was not yet forwarded to the AVCU component / server.  */

		XBOOL                   m_is_pending_video_request; /* indicates whether a video request is pending (@see m_last_video_request)  */

		SRC_PULL_READ_INFO      m_last_audio_request; /* Copy of a read request that was issued by the audio destination and which
								 was not yet forwarded to the AVCU component / server. */

		XBOOL                   m_is_pending_audio_request; /* indicates whether a audio request is pending (@see m_last_audio_request)  */

		SRC_PULL_READ_INFO      m_last_subtitles_request; /* Copy of a read request that was issued by the subtitles destination and which
	                                                         was not yet forwarded to the AVCU component / server. */

	    XBOOL                   m_is_pending_subtitles_request; /* indicates whether a subtitles request is pending (@see m_last_subtitles_request)  */

		AVCU_API_CONTEXT_HANDLE m_avcu_context;       /* Context for the played content */

		XBOOL                   m_is_right_after_continuity; /* This flag should be set after discontinuity (including first
								       read from 0 position)
								       and unset once a request from AVCU is made. */

		XBOOL                   m_cancel_token;      /* A pointer to this field is passed to the AVCU with every read request.
								When set to TRUE, the AVCU component / server should stop the read if possible. */

		uint32_t                m_stream_caps;  /* The stream capablities, as defined in WP2611. The bitfield holds the stream
							       support of trick modes actions, such as pause and 2X */


		AVCU_API_STREAM_INFO    *p_m_streams_info; /* Pointer to a struct retrieved from the AVCU component which contains
							      information on the  streams included in the container file.
							      This AVCU component via the server grants ownership of this pointer
							      to the UC PARSER filter.
							      This object is opaque to UC PARSER and it parses it by making synchronous
							      calls to the AVCU server.
							      The UC PARSER is responsible to free this object when the OPEN CONTEXT job is
							      undone.
							      Although part of the information is copied into m_components, the pointer is
							      still kept.
							      The pointer value (whether it is NULL or not) also indicate whether m_components
							      is valid.
							   */

		AVCU_API_STREAM_INFO    *p_m_new_period_streams_info; /* Pointer to a struct retrieved from the AVCU component which contains
							      information on the new period streams included in the container file.
							      This object is opaque to UC PARSER and it parses it by making synchronous
							      calls to the AVCU server.
							      The MS is responsible to free this object when new period info copied to
							      primary structure.
							   */

		MS_USER_CONTENT_COMPONENTS 	m_new_period_components;

		MS_USER_CONTENT_COMPONENTS 	m_components;	/* description of all the components in the container.
								   	This structure copies the information from
									the AVCU stream info. The reason for the copy is that the information
									should be represented by Media Streamer definitions in order not to
									cross levels from high level APIs (ms.c and ms_fusion.c)
									to AVCU.
									TBD: This member will move to item once item-per-chain is ready. */

		XBOOL                   m_is_after_seek;

		int                     m_position_in_incomplete_frame;

		UC_PLAY_STRATEGY        m_current_strategy;

		/* the following struct contains data that is relevant only when the m_current_strategy is not "smooth". */
		struct {
		    /* the following members are not changed through the play session */
		    MS_DURATION         m_requested_duration;
		    XLONG		m_requested_gap;
		    XULONG		m_requested_seek_time;

		    /* the following members are updated upon request */
		    XULONG              m_prev_requested_seek_time;

		    /* the following members are copied from the response */
		    XULONG              m_coordinated_start_time;
		    MS_DURATION         m_updated_duration;
		    XLONG               m_updated_gap;
		    XULONG              m_gaps_counter;
		    XULONG              m_accumulated_chunk_time;   /* number of milliseconds already acquired for current chunk.
								     When chunk completes, must be set to zero.
								     I.e., zero also indicates that previous chunk was completed. */
		    XULONG              m_accumulated_chunk_frames;
		    XULONG              m_vid_prev_first_frame_time;
		    XULONG              m_vid_prev_last_frame_time;
		    XBOOL               m_is_skip_needed;

            XLONG              m_Iframe_speed;             /* Speed requested for Iframe trick modes */

            /* The following members are used to track frame delivery in I-frame
             * mode, with a view to raising an error notification if the delivery
             * of the frame takes longer than a specified time */
            XBOOL               m_is_monitoring_current_Iframe;
            XBOOL               m_is_Iframe_monitor_timeout_raised;
            uint32_t            m_Iframe_monitor_timeout;
            uint32_t            m_Iframe_monitor_start_time;

		} m_tm_info;

		UC_PARSER_FSM_STATE m_current_state;

		UCSRV_CONTEXT_CONFIGURATION m_ctx_configuration;

		XBOOL m_need_to_cancel_avcu;

		XBOOL m_should_swap_endianes;
	    //To store swap_endianes info. Because update cb may be received before data exhaust in rate_buffer.
	    XBOOL m_should_swap_endianes_new_period;
	    FILTER_GET_POSITION_CALLBACK  m_position_callback;
	    void                          *m_user_data;

		static XULONG m_audio_only_first_burst_timeout_in_milli;
		static XULONG m_audio_only_continuous_burst_timeout_in_milli;
		static XULONG m_duration_limit_for_iframe_trickmode;
	    UCSRV_DASH_SEG_TIMELINE seg_time_line_enteries_list[MAX_DASH_SEG_TIMELINE_ENTRIES_LIST]; /* Cache for DASH subtitle segment timeline */

        UCSRV_STREAM_PROFILE_LIST m_video_profile_list; /* Cache for DASH video profile */
        STREAM_PROFILE m_current_video_profile;      /* Profile of the current playing video. */

        uint32_t m_periodLength[UC_STREAM_MAX];//To store last received period length of each stream_type
        unsigned char m_periodID[UC_STREAM_MAX][DASH_PERIOD_ID_SIZE]; /* Cache for DASH subtitle segment timeline */

        unsigned char m_lastperiodID[DASH_PERIOD_ID_SIZE]; // To store period id of just received period from any stream type.
        uint32_t m_lastperiod_length;//To store just received period_length from any stream type.

        XBOOL m_set_speed_in_progress;
        XBOOL m_set_position_in_progress;
    };
};
#endif

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

    XBOOL UCPARSER_IsContentSecure(void *p_uc_parser);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _UC_PARSER_HPP */