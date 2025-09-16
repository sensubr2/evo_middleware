/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

    
\*****************************************************************************/

#ifndef _USER_CONTENT_TRANSITION_CONTROLLER_HPP_
#define _USER_CONTENT_TRANSITION_CONTROLLER_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
#include "ms_types.h"    /* includes of c header files */
#include "ms_utils.hpp"
#ifdef __cplusplus
}
#endif
/* includes of cpp header files */
#include "buffer_pump.hpp"
#include "decoder_writer.hpp"
#include "uc_parser.hpp"
#include "user_content_state_machine.hpp"
#include "user_content_decoder_starter.hpp"

#ifdef __cplusplus
namespace MSCPP
{
#endif
/*****************************************************************************\
  \Definitions

\*****************************************************************************/
#define PTS_FREQUENCY_IN_MILLI 90

#define NUM_OF_STATE_MACHINES (3)

#define INVALID_SAVED_POSITION (-1)

#define INVALID_SAVED_TIME (-1)

typedef void (*USER_CONTENT_TRANSCONT_SET_POSITION_COMPLETE)(
    ITEM 	*p_item,
    XI64  	 position_milli,
    MS_STATUS 	 result);

typedef void (*USER_CONTENT_TRANSCONT_SET_SPEED_COMPLETE)(
    ITEM 	*p_item,
    uint32_t 	 speed,
    MS_STATUS 	 result);

typedef void (*USER_CONTENT_TRANSCONT_GET_POSITION_COMPLETE)(
    ITEM 	*p_item,
    XI64  	 position_milli,
    MS_STATUS 	 result);
typedef void (*USER_CONTENT_TRANSCONT_JOB_COMPLETE)(
    ITEM 	*p_item,
    MS_STATUS 	 result);


/* Can not forward declare within the class as C style */
/* typedef struct _ITEM ITEM; */

/*****************************************************************************\
  \Class
\*****************************************************************************/
    /* Forward declaration */

#ifdef __cplusplus
    class USER_CONTENT_TRANSITION_CONTROLLER : private virtual NonCopyable
    {
    public:

 	/*************        DEFINTIONS         *************/

	/*************         METHODS           *************/

	/** 
	 * @brief class constructor. 
	 * @note constructor will initialize all members even if no subtitles/audio/video selected in the stream. 
	 *       upon control buffering/pumping get position we'll query the selection.
	 */
	USER_CONTENT_TRANSITION_CONTROLLER(ITEM  			*p_item,
					   UC_PARSER_FILTER             *p_uc_parser,
					   BUFFERPUMP_FILTER 		*p_vid_buffer_pump,
					   BUFFERPUMP_FILTER 		*p_aud_buffer_pump,
					   BUFFERPUMP_FILTER 		*p_sub_buffer_pump,
					   DECODER_WRITER_FILTER 	*p_vid_decoder_writer,
					   DECODER_WRITER_FILTER 	*p_aud_decoder_writer,
					   DECODER_WRITER_FILTER 	*p_sub_decoder_writer); 
	/** 
	 * @brief class destructor
	 */
	virtual ~USER_CONTENT_TRANSITION_CONTROLLER();	

	/** 
	 * @brief initilaize the object . static method. 
	 * @temporal synchronous, immediate 
	 */
	static MS_STATUS Init(void);

        /** 
	 * @brief  terminate the object. 
	 * 
	 * @temporal synchronous, immediate 
	 */
	static void Term(void);

	/** 
	 * @brief declare the amount of memory needed by this object. 
	 * 
	 * @param num_instances input parameter on the number of 
	 *                      instances of this type in the system 
	 * 
	 * @return actuall memory to be declared. 
	 * 
	 * @temporal synchronous, immediate 
	 */
	static MS_STATUS DeclareMemory(int num_instances);

	/** 
	 * @brief starts the decoders and buffering and pupmping. 
	 * 
	 * @param callback  callback to return when transition completes. 
	 * 
	 * @temporal asynchronous, long 
	 */
	void Start(
	    _in_  USER_CONTENT_TRANSCONT_JOB_COMPLETE    callback);	

	/** 
	 * @brief stops the decoders and buffering and pupmping. 
	 * 
	 * @param callback  callback to return when transition completes. 
	 * 
	 * @temporal asynchronous, long 
	 */
	void Stop(
	    _in_  USER_CONTENT_TRANSCONT_JOB_COMPLETE    callback);	

	/** 
	 * @brief request to set speed in user content 
	 * 
	 * @param new_speed  requested speed to play
	 * @param callback   callback to return when transition completes. 
	 * 
	 * @temporal asynchronous, immediate 
	 
	*/
	void SetSpeed(
	    _in_  int32_t            	 	 new_speed,
	    _in_  USER_CONTENT_TRANSCONT_SET_SPEED_COMPLETE 	 callback);
	
	
	/** 
	 * @brief request to retrieve played position 
	 * 
	 * @param callback  callback to return when transition completes. 
	 * 
	 * @temporal asynchronous, long 
	 */
	
	void GetPosition(
	    USER_CONTENT_TRANSCONT_GET_POSITION_COMPLETE   callback);
	


	/** 
	 * @brief set position in user content is only by time.
	 * 
	 * @param time64    position to jump to 
	 * @param ref_point reference point (current, end , start) 
	 * @param callback 
	 * 
	 * @temporal synchronous, immediate
	 */
	void SetPosition(
	    XI64                   	   		 	time64,
	    MS_REF_POINT           	   		 	ref_point,
	    USER_CONTENT_TRANSCONT_SET_POSITION_COMPLETE   	callback);


	/** 
	 * @brief  currently will set the start position against AVCU. later on we'll use the information 
	 *         received to set the speed. 
	 * 
	 * @param initial_speed - speed to start with . currently ignored, assumed 1000. 
	 * @param start_time    - time to start with . 
	 * @param ref_point     - relativity point. (start, current or end) 
	 * @param callback      - caller's callback. 
	 * 
	 * @temporal asynchronous, long 
	 */
	void PrepareInitialStrategy(
	    int32_t                     		 initial_speed,
	    XI64                        		 start_time,
	    MS_REF_POINT                		 ref_point,
	    USER_CONTENT_TRANSCONT_JOB_COMPLETE  	 callback); 
	
	
    protected:
	
	/*************        DEFINTIONS         *************/

	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/

	/************          MEMBERS           *************/

    private:
	/*************        DEFINTIONS         *************/

	struct SPEED_PARAMS
	{
	    int32_t          requested_speed;
	    int32_t          decoder_speed;
	    UC_PLAY_STRATEGY strategy; 
	    MS_DURATION      chunk_duration;
	    XLONG            gap_duration;   
	};

	enum E_INDEX_CHAIN
	{
	    E_INDEX_VIDEO_CHAIN       = 0,
	    E_INDEX_AUDIO_CHAIN       = 1,
	    E_INDEX_SUBTITLES_CHAIN   = 2
	};

	struct UC_TRANS_CONTR_STATE_MACHINE
	{
	    USER_CONTENT_STATE_MACHINE          state_machine;
	    STATE_MACHINE_TYPE                  state_machine_type;
	    XBOOL                               is_active;
	    XBOOL                               is_working;
	    XBOOL                               has_finished_transition;
	};
	/************      VIRTUAL METHODS       *************/

	/*************         METHODS           *************/
	/** 
	 * @brief will activate the registered callback for get position. 
	 * @param position_milli  displayed position in milli. 
	 * @param ms_status       status of the transition
	 * 
	 * @temporal synchronous , immediate 
	 * @sa 
	 */
	void NotifyGetPositionComplete(
	    XI64         		 position_milli64,
	    MS_STATUS 	 		 ms_status);

	/** 
	 * @brief will activate registered callback for set position
	 * @pre   result of position in mili . 
	 * 
	 * @param time_in_milli64  time we changed to 
	 * @param ms_status        status of the transition
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	void NotifySetPositionComplete(    
	    XI64         		 time_in_milli64,
	    MS_STATUS 	 		 ms_status); 

	/** 
	 * @brief will activate registered callback for set speed
	 * 
	 * @param speed            new speed that was set
	 * @param ms_status        status of the transition
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	void NotifySetSpeedComplete(int32_t speed, MS_STATUS ms_status);

	/** 
	 * @brief will activate registered callback for start/stop
	 * 
	 * @param ms_status        status of the transition
	 * 
	 * @temporal synchronous, immediate 
	 * @sa 
	 */
	void NotifyTransitionComplete(MS_STATUS ms_status);

	void QueryUserPositionDuetoPositionChanges(); 
    

	/** 
	 * @brief callback function for DoNextStep.
	 * 
	 * @param p_user_data            current working object.
	 * @param p_data                   additional information. 
	 * 
	 * @temporal asynchronous, long 
	 */

	static void DoNextStepCallback (void 		        				*p_user_data,
					USER_CONTENT_CALLBACK_DATA 	*p_data);
	/** 
	 * @brief Handles the callback of the DoNextStep. 
	 * 
	 * @param p_data                   additional information. 
	 * 
	 * @temporal synchronous, immediate 
	 */
	void HandleDoNextStepCallback(USER_CONTENT_CALLBACK_DATA 	 *p_data);

	/** 
	 * @brief resolve the speed params that need to be sent to the uc parser. 
	 * 
	 * @param new-speed     the new speed that will be set to the decoders 
	 * @param p_speed_params     the new speed params for the given speed 
	 * 
	 * @temporal synchronous, immediate 
	 */
	void ResolveSpeedParams( 
	    _in_  int32_t           new_speed, 
	    _out_ UC_TRANSITION_DATA *p_speed_params);

	/** 
	 * @brief does a transition - calls all the participating chains to the DoTransition method. 
	 * 
	 * @temporal synchronous, immediate 
	 */

	void DoTransition(UC_TRANSITION_DATA *p_transition_data);

	/** 
	 * @brief updates list of active chains participating in this connection, as result of selection change.
	 * 
	 * @temporal synchronous, immediate 
	 */
 	void UpdateWorkingChains();

	/** 
	 * @brief checks if all state machines that are working has finished working.
	 * 
	 * @temporal synchronous, immediate 
	 */
 	XBOOL AllStateMachinesFinished();

	/** 
	 * @brief checks if all state machines have finished all the transition.
	 * 
	 * @temporal synchronous, immediate 
	 */
	XBOOL IsTansitionFinished();
	/** 
	 * @brief converts state machine type to the index used in the class member of this class.
	 * 
	 * @temporal synchronous, immediate 
	 */
 	int convertStateMachineTypeToIndex(STATE_MACHINE_TYPE type);

	/* the struct will hold the set position pending information*/
	struct SET_POS_PARAM{
	    XI64                   time64;
	    MS_REF_POINT           ref_point;
	}; 

	XBOOL NeedToCallStartMachine();
	XBOOL NeedToStopTheStartMachine();
	int PrepareStartMachineInput(DW_START_PARAMS *start_machine_input);
	static void FramePresentedCallback(void *p_user_data, DECODER_WRITER_FRAME_PRESENTED_EVENT_SOURCE event_source);
	static void StartDecoderStartTimeCallback(void *p_user_data, XI64 start_time);


	void SetAnchor(int32_t start_time);
	void CalculateCurrentPositionByTimeSinceAnchor(int32_t anchor_speed, XULONG *p_current_pos);
	void RegisterStartTimeCallback();
	void UnRegisterStartTimeCallback();
	/************          MEMBERS           *************/
	/* pointer the item that uses this controller */
	ITEM    *m_p_item;
	
	USER_CONTENT_TRANSCONT_SET_POSITION_COMPLETE 		m_set_position_complete;

	USER_CONTENT_TRANSCONT_SET_SPEED_COMPLETE               m_set_speed_complete;

	USER_CONTENT_TRANSCONT_GET_POSITION_COMPLETE 		m_get_position_complete;

	USER_CONTENT_TRANSCONT_JOB_COMPLETE    			m_job_complete;

	UC_TRANS_CONTR_STATE_MACHINE                            m_state_machines[NUM_OF_STATE_MACHINES];

	int32_t                                                 m_current_speed;

	E_TRANSITION_TYPE                                       m_transition_type_working;

	XI64                                                    m_position_calculated;

    /* following three members, used for storing speed change,
    while prev. request has ended, but data wasn't written to decoders yet
    we need to delay it's processing till frame will be presented */
    bool                                                 m_frame_presented_arrived;
    int32_t                                              m_pending_speed;
	
	/*
	   The following four members are required for calculating position based on
	   last known position and the time it was set in.
	   It is not possible to use m_position_calculated as it is set through the
	   normal mechanisms which we cannot rely on for getting position. 
	*/
	XULONG                                          m_last_saved_position;
	int32_t                                         m_last_position_anchor_time;
	bool                                            m_track_position_time_paused;
	bool                                            m_track_position_time_enabled;
	
	USER_CONTENT_DECODER_STARTER                    m_start_machine;	
	DECODER_WRITER_FILTER 		*m_p_vid_decoder_writer;
	DECODER_WRITER_FILTER 		*m_p_aud_decoder_writer;
	DECODER_WRITER_FILTER 		*m_p_sub_decoder_writer;
     };
    
};
#endif
#endif /* _USER_CONTENT_TRANSITION_CONTROLLER_HPP_ */

