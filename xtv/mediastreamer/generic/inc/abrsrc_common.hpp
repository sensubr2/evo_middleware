/*
  Copyright (c) 2017: Cisco Systems Limited
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Systems Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Systems Limited.
  Use of this material without an express licence from Cisco Systems Limited.
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/**
 *
 * @file   abrsrc_common.hpp
 * @author ashok jain
 * @date   Tuse Feb 7 12:08:30 2017
 *
 * @brief
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/abr_src.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef ABRSRC_COMMON_H
#define ABRSRC_COMMON_H
#include "ms_system_defs.h"

/* we're not expecting more than 5 ECMs in a chunk, so allocate place for 10 to be on the safe side needed for ecms buffer allocation */
#define MAX_ECMS_EXPECTED_IN_CHUNK 5	
		
/* MSCQ1932594: This ifdef, ENABLE_LONG_URL, is mapped to the evolution FD which brings support for URL lengths of 4KBytes, which means that MS_MAX_HTTP_URL_LEN will get defined as 4096 Bytes if this define is enabled. Otherwise MS_MAX_HTTP_URL_LEN is 1024 Bytes. This is required for playing back of content in user content connection type. MS_MAX_HTTP_URL_LEN is used for implementation of all kinds of streaming inside MS. The ABR implementation in MS places an array of this length on the stack in many places. To not increase the stack usage by threads running the ABR code, when ENABLE_LONG_URL is defined, the ABR related code in MS will use 1024 bytes length for URLs */
#ifdef ENABLE_LONG_URL
#define ABR_MS_MAX_HTTP_URL_LEN 1024
#else
#define ABR_MS_MAX_HTTP_URL_LEN MS_MAX_HTTP_URL_LEN
#endif /* ENABLE_LONG_URL */

#define MAX_HTTP_SEGMENTS_TO_BUFFER 4 

	/*
	   in the beginning of the streaming there are 2 ABR callbacks (streamingReady and StartChunk)
	   that reqiuere to raise tha same PMT,
	   but we should raise it only once.
	   In the rest of the streaming we should raise the PMT always when there is PMT update.
	   So a small state machine helps heare.
	*/
	enum PMT_FSM_STATE
	{
	    E_PMT_STATE_INVALID,
	    E_PMT_FSM_STATE_STREAMING_NOT_READY,
	    E_PMT_FSM_STATE_SHOULD_NOT_RAISE,
	    E_PMT_FSM_STATE_SHOULD_RAISE,
	    E_PMT_FSM_STATE_LAST
	};
	
	enum ABR_SPEED_COMMAND_TYPE
	{
	    ABR_SPEED_COMMAND_TYPE_INVALID,
	    ABR_SPEED_COMMAND_TYPE_PAUSE,
	    ABR_SPEED_COMMAND_TYPE_RESUME,
	    ABR_SPEED_COMMAND_TYPE_TRICK_MODES,
	    ABR_SPEED_COMMAND_TYPE_LAST
	};
	
	enum SPEED_TRANSITION_TYPE
	{
	    SPEED_TRANSITION_TYPE_INVALID,
	    SPEED_TRANSITION_TYPE_NO_CHANGE,
	    SPEED_TRANSITION_TYPE_PAUSE_TO_NORMAL,
	    SPEED_TRANSITION_TYPE_NORMAL_TO_PAUSE,
	    SPEED_TRANSITION_TYPE_ANY_TO_TM,
	    SPEED_TRANSITION_TYPE_TM_TO_NORMAL,
	    SPEED_TRANSITION_TYPE_TM_TO_PAUSE,
	    SPEED_TRANSITION_TYPE_LAST
	};
	enum EMPTY_BUFFERS_REASON
	{
	    E_EMPTY_BUFFERS_REASON_INVALID,
	    E_EMPTY_BUFFERS_REASON_SET_POSITION,
	    E_EMPTY_BUFFERS_REASON_SPEED_TRANSITION,
	    E_EMPTY_BUFFERS_REASON_BETWEEN_IFRAMES,
	    E_EMPTY_BUFFERS_REASON_LAST
	};
	
	enum EMPTY_BUFFER_DEST
	{
	    E_EMPTY_BUFFER_DEST_NO_DEST = 0,
	    E_EMPTY_BUFFER_DEST_ONLY_ONE_DEST = 1,
	    E_EMPTY_BUFFER_DEST_VIDEO = 2,
	    E_EMPTY_BUFFER_DEST_AUDIO = 4,
	    E_EMPTY_BUFFER_DEST_SUBS = 8
	};

    enum MS_ABR_STREAMING_MODE
    {
	MS_ABR_STREAMING_MODE_INVALID,
	MS_ABR_STREAMING_MODE_NDS_ABR,
	MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_PLAYBACK,
	MS_ABR_STREAMING_MODE_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD,
	MS_ABR_STREAMING_MODE_LAST
    };
	enum DATA_DELIVERY_TYPE
    {
	DATA_DELIVERY_TYPE_INVALID,
	DATA_DELIVERY_TYPE_TS_PLAYBACK,
	DATA_DELIVERY_TYPE_ES_PLAYBACK,
	DATA_DELIVERY_TYPE_ES_DOWNLOAD,
	DATA_DELIVERY_TYPE_LAST
    };	
	
    enum NON_TS_ABR_COMPONENT_TYPE
    {
	NON_TS_ABR_COMPONENT_TYPE_VIDEO = 1,
	NON_TS_ABR_COMPONENT_TYPE_AUDIO = 2,
	NON_TS_ABR_COMPONENT_TYPE_SUBTITLES = 4
    };
#endif
