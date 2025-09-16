/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
    
\*****************************************************************************/

#ifndef _USER_CONTENT_STATE_MACHINE_HPP_
#define _USER_CONTENT_STATE_MACHINE_HPP_

/*****************************************************************************\
  	\Include files
\*****************************************************************************/

/* includes of cpp header files */
#include "ms_utils.hpp"
#include "buffer_pump.hpp"
#include "decoder_writer.hpp"
#include "uc_parser.hpp"
#include "ms.h"

typedef void (*USER_CONTENT_TRANSCONT_SET_POSITION_COMPLETE)(
	MSCPP::ITEM 	*p_item,
	XI64  	 position_milli,
	MS_STATUS 	 result);

typedef void (*USER_CONTENT_TRANSCONT_SET_SPEED_COMPLETE)(
	MSCPP::ITEM 	*p_item,
	uint32_t 	 speed,
	MS_STATUS 	 result);

typedef void (*USER_CONTENT_TRANSCONT_GET_POSITION_COMPLETE)(
	MSCPP::ITEM 	*p_item,
	XI64  	 position_milli,
	MS_STATUS 	 result);

typedef void (*USER_CONTENT_TRANSCONT_JOB_COMPLETE)(
	MSCPP::ITEM 	*p_item,
	MS_STATUS 	 result);

typedef void (*USER_CONTENT_TRANSCONT_REFRESH_STREAM_COMPLETE)(
    MSCPP::ITEM *p_item,
    MS_COMPONENT_TYPE comp_type,
    MS_STATUS result);
typedef void (*USER_CONTENT_TRANSCONT_SUBTITLE_SYNC_COMPLETE)(
    MSCPP::ITEM *p_item,
    XBOOL is_halt,
    MS_STATUS result);

typedef void (*USER_CONTENT_TRANSCONT_STOP_COMPLETE)(
    MSCPP::ITEM*p_item,
    XI64  	 position_milli,
    MS_STATUS 	 result);

typedef enum E_TRANSITION_TYPE {
    E_TRANSITION_TYPE_NONE,
    E_TRANSITION_TYPE_SET_SPEED,
    E_TRANSITION_TYPE_SET_POSITION,
    E_TRANSITION_TYPE_STOP,
    E_TRANSITION_TYPE_START,
    E_TRANSITION_TYPE_GET_POSITION,
    E_TRANSITION_TYPE_SET_SPEED_WITHOUT_STOPPING,
    E_TRANSITION_TYPE_CONFIGURE_INITIAL_STRATEGY,
    E_TRANSITION_TYPE_TRIGGER_REFRESH_STREAM
} E_TRANSITION_TYPE;

typedef enum STATE_MACHINE_TYPE
{
    E_STATE_MACHINE_TYPE_NONE,
    E_STATE_MACHINE_TYPE_VIDEO,     
    E_STATE_MACHINE_TYPE_AUDIO,     
    E_STATE_MACHINE_TYPE_SUBTITLES, 
} STATE_MACHINE_TYPE;

typedef enum TRANSITION_STREAM
{
    TRANSITION_STREAM_VIDEO,
    TRANSITION_STREAM_AUDIO,
    TRANSITION_STREAM_SUBTITLES
}TRANSITION_STREAM;

typedef struct UC_TRANSITION_DATA
{
    E_TRANSITION_TYPE 	transition;
    int32_t             requested_speed;
    int32_t             decoder_speed;
    UC_PLAY_STRATEGY    strategy;
    MS_DURATION         chunk_duration;
    XLONG               gap_duration;
    XI64                position;
    MS_REF_POINT        ref_point;
    MS_COMPONENT_TYPE   comp_type;
    uint32_t		pid;
    XBOOL   bufferpump_pumping_state;
    TRANSITION_STREAM   transition_stream;
    union {
        USER_CONTENT_TRANSCONT_JOB_COMPLETE job_complete;
        USER_CONTENT_TRANSCONT_GET_POSITION_COMPLETE get_position_complete;
        USER_CONTENT_TRANSCONT_SET_POSITION_COMPLETE set_position_complete;
        USER_CONTENT_TRANSCONT_SET_SPEED_COMPLETE set_speed_complete;
        USER_CONTENT_TRANSCONT_REFRESH_STREAM_COMPLETE refresh_stream_complete;
        USER_CONTENT_TRANSCONT_SUBTITLE_SYNC_COMPLETE subtitle_sync_complete;
        USER_CONTENT_TRANSCONT_STOP_COMPLETE stop_complete;
    } callback;

} UC_TRANSITION_DATA;

typedef struct USER_CONTENT_CALLBACK_DATA
{
    XBOOL                   	is_finished;	/* indicates if the transition is done*/
    STATE_MACHINE_TYPE    	state_machine_type;	/* the type of the state machine so the transition controler 
							   					can know that they are all done*/
    XI64                    	position;	/* the position setted/returned in this transaction */
    int32_t                 	speed;	/* the speed setted in this transaction */
    XBOOL                       is_position_valid; /* boolean  */
    MS_COMPONENT_TYPE           component_type;
} USER_CONTENT_CALLBACK_DATA;

typedef void (*USER_CONTENT_STATE_MACHINE_STEP_DONE_CALLBACK)(
    void                        *p_user_data,
    USER_CONTENT_CALLBACK_DATA  *p_data);

/***************************************************************************** \
  \Class
\*****************************************************************************/
#ifdef __cplusplus
    /* Forward declaration */
namespace MSCPP
{
    class USER_CONTENT_STATE_MACHINE
    {
	    public:

	 	/*************        DEFINTIONS         *************/

		/*************         METHODS           *************/

		USER_CONTENT_STATE_MACHINE();

		/**
		 * @brief class initializer.
		 * @note will initialize all members even if no audio/video selected in the stream.
		 *       upon control buffering/pumping get position we'll query the selection.
		 */
		void initialize(ITEM                                    *p_item,
				BUFFERPUMP_FILTER 	                       	    *p_buffer_pump,
				DECODER_WRITER_FILTER                          	*p_decoder_writer,
				UC_PARSER_FILTER                               	*p_uc_parser,
				STATE_MACHINE_TYPE                          	 state_machine_type,
				void                                           	*p_user_data,
				USER_CONTENT_STATE_MACHINE_STEP_DONE_CALLBACK  	 p_callback);

		/**
		 * @brief class destructor
		 */
		virtual ~USER_CONTENT_STATE_MACHINE();

		/**
		 * @brief set the param is_main in the class indicating if this is the main chain in this connection
		 *
		 * @param is_main - a boolean indicating if this is the main chain - in a connection with video it will be the video
		                    and in a audio only connection it will be the audio chain
		 *
		 * @temporal synchronous, immediate
		 */
		void updateIsMain(XBOOL is_main);

		/**
		 * @brief initializes the transition that's about to be done.
		 *
		 * @param data    - the data for the transition - the new speed/position
		 * @param is_main - a boolean indicating if this is the main chain - in a connection with video it will be the video
		                    and in a audio only connection it will be the audio chain
		 *
		 * @temporal synchronous, immediate
		 */
		void DoTransition(UC_TRANSITION_DATA   *p_data);


		/**
		 * @brief does the next step in the chain
		 *
		 *
		 * @temporal asynchronous, long
		 */
		void 	DoNextStep();

		/**
		 * @brief callback for the get position from decoder writer.
		 *
		 * @param p_user_data - the caller object in order to go back to this instance
		 * @param has_advanced - a flag indicating if the position has advanced since the last time we checked
		 * @param *p_data - the data returned from the get position call
		 * @param ms_status - the status of the transition
		 *
		 * @temporal synchronous, immediate
		 */
		static void GetPositionCallback(
		    void 		        *p_user_data,
		    XBOOL     	         	 has_advanced,
		    FILTER_GET_POSITION_DATA 	 data,
		    MS_STATUS 	         	 ms_status);

		/**
		 * @brief handler for the callback of the get position from decoder writer.
		 *
		 * @param has_advanced - a flag indicating if the position has advanced since the last time we checked
		 * @param p_data - the data returned from the get position call
		 * @param ms_status - the status of the transition
		 *
		 * @temporal synchronous, immediate
		 */

		void HandleGetPositionCallback(
		    XBOOL     	         	 has_advanced,
		    FILTER_GET_POSITION_DATA 	*p_data,
		    MS_STATUS 	         	 ms_status);

		/**
		 * @brief callback for the buffer pump jobs.
		 *
		 * @param p_caller - the caller object in order to go back to this instance
		 * @param ms_status - the status of the transition
		 *
		 * @temporal synchronous, immediate
		 */
		static void BufferPumpJobComplete(                    void 	*p_user_data,
	                                                              MS_STATUS  ms_status);

		/**
		 * @brief  notifies the user content transition controler that a step has been done.
		 *
		 * @temporal asynchronous, long
		 */
		void 	NotifyTransitionControlerOfStepCompleted();

		/**
		 * @brief  Transition from Trick to smooth has been offset with 4secs because ABR unable to report proper PTS
		 *
		 * @temporal synchronous, immediate
		 */
		XI64 SmoothIFrameTransPosOffset();

	    protected:

		/*************        DEFINTIONS         *************/

		/************      VIRTUAL METHODS       *************/

		/*************         METHODS           *************/

		/************          MEMBERS           *************/

	    private:
		/*************        DEFINTIONS         *************/

	    /* The state of the transition */

		enum E_UC_TRANS_ST_TYPE
		{
		   	E_UC_TRANS_ST_INVALID,
			E_UC_TRANS_ST_IDLE,

			E_UC_TRANS_ST_GET_POSITION,
			E_UC_TRANS_ST_HALT_PUMPING,
			E_UC_TRANS_ST_HALT_BUFFERING,
			E_UC_TRANS_ST_STOP_DECODER,
			E_UC_TRANS_ST_FLUSH_DECODER,
			E_UC_TRANS_ST_SET_UC_PARSER_STRATEGY,
			E_UC_TRANS_ST_SET_STREAMING_STATUS,
			E_UC_TRANS_ST_RESUME_BUFFERING,
			E_UC_TRANS_ST_RESUME_PUMPING
		} ;

		/************      VIRTUAL METHODS       *************/

		/*************         METHODS           *************/

		/**
		 * @brief prepares the restart transition -
		 *        sets the start and end steps as necesary
		*/
		void 	PrepareRestart();

		/**
		 * @brief prepares the stop transition -
		 *        sets the start and end steps as necesary
		*/
		void 	PrepareStop();

		/**
		 * @brief prepares the start transition -
		 *        sets the start and end steps as necesary
		*/
		void 	PrepareStart();

		/**
		 * @brief prepares the set speed without stopping -
		 *        sets the start and end steps as necesary
		*/
		void 	PrepareSetSpeedWithoutStopping();

		/**
		 * @brief prepares the set initial strategy -
		 *        sets the start and end steps as necesary
		*/
		void 	PreapreSetInitialStrategy();

		/**
		 * @brief prepares the get position -
		 *        sets the start and end steps as necesary
		*/
	    void    PrepareGetPosition();

	    void    PrepareRefreshStream();

		/**
		 * @brief This function determines if its a smooth speed change transition.
		 *        "Smooth speed change transition" is where the operation is SET_SPEED, and the transition
		 *        is Play->Pause, or Pause->Play, or Play->Play, or Pause->Pause.
		 *        In the smooth speed change transition, we do not need to flush decoder buffers and we don't need
		 *        to perform SEEK. XTRUE is returned on smooth speed change transition.
		 *
		 *        When operation is SET_SPEED, but transition is not a smooth one (like IFRAME->PLAY), or when
		 *        the operation is not SET_SPEED (eg, SET_POSITION), then it returns XFALSE to indicate that
		 *        the decoder buffers should be flushed, and SEEK should be performed.
		*/
		XBOOL IsSmoothSpeedChange();

		/**
		 * @brief handle the get position step
		*/
		void 	HandleGetPosition();

		/**
		 * @brief handle the halt pumping step
		*/
		void 	HandleHaltPumping();

		/**
		 * @brief handle the halt buffering step
		*/
		void 	HandleHaltBuffering();

		/**
		 * @brief handle the stop decoder step
		*/
		void 	HandleStopDecoder();

		/**
		 * @brief handle the flush decoder step
		*/
		void 	HandleFlushDecoder();

		/**
		 * @brief handle the set uc parser strategy step
		*/
		void 	HandleSetUcParserStrategy();

		/**
		 * @brief handle the set streaming status step
		*/
		void HandleSetStreamingStatus();

		/**
		 * @brief handle the resume buffering step
		*/
		void 	HandleResumeBuffering();

		/**
		 * @brief handle the resume pumping step
		*/
		void 	HandleResumePumping();

		/**
		 * @brief calcula2tes the position to be set while starting the decoders
		 *
		 * @param - data - contains the data returned from the decoders in GetPosition()
		*/
		void 	CalculatePositionToBeSet(FILTER_GET_POSITION_DATA *p_data, XBOOL has_advanced);

		/**
		 * @brief updates the EOF status in item if necesary.
		*/
		void 	UpdateEofStatus();

		/**
		 * @brief translates a step name to a string.
		*/
		const char* TranslateStepToString(E_UC_TRANS_ST_TYPE step);

		/************          MEMBERS           *************/
		ITEM    *m_p_item;

		UC_PARSER_FILTER        *m_uc_parser;
	        /* pointer to buffer-pump filter serving the video chain (demuxed stream) */
		BUFFERPUMP_FILTER   	*m_buffer_pump;
	        /* pointer to decoder writer filter serving the audio chain (demuxed stream) */
		DECODER_WRITER_FILTER 	*m_decoder_writer;

		/* the current stage in which the transition is..*/
		E_UC_TRANS_ST_TYPE 	m_current_state;

		E_UC_TRANS_ST_TYPE 	m_end_state;

		STATE_MACHINE_TYPE    m_state_machine_type;

		UC_TRANSITION_DATA       m_requested_transition_data;

		XBOOL 	m_is_main;

		void    *m_p_user_data;

		USER_CONTENT_STATE_MACHINE_STEP_DONE_CALLBACK  	m_step_done_callback;

		XI64    m_calculated_position;

		XBOOL  m_was_position_calculated;

		XBOOL  m_was_buffer_pump_started;
	#ifdef MS_ENABLE_PTS_OFFSET_CORRECTION
        XBOOL m_ref_play_pos_updated;

        XI64 m_ref_play_pos;
	#endif
	};
};

#endif /* _cplusplus_ */
#endif /* _USER_CONTENT_STATE_MACHINE_HPP_ */