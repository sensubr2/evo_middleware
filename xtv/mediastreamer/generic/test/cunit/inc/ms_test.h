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

/** @addtogroup ms_test ms_test
 * @{
 */
/**
 * 
 * @file   ms_test.h
 * @author Gal Moshitch
 * @date   Mon Aug 30 08:57:18 2010
 * 
 */

#ifndef _MS_TEST_H_
#define _MS_TEST_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */
    
#include "xtvtypes.h"
#include <stdint.h>    
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MS_TEST_PRINT_HEADER " mscunit "

/* return statuses */
#define MIN_XH_ERROR_STATUS 100
    
#define MS_TEST_SESSION_ILLEGAL (-1)
#define MS_TEST_SESSION_DUMMY_LIVE (-2)

    typedef int MS_TEST_SESSION;

    typedef enum _ms_test_stats {
	MS_TEST_OK,
	MS_TEST_ERROR,
	MS_TEST_NO_FREE_XCONNECTION_SLOTS,
	MS_TEST_XCONNECTION_SLOT_NOT_FOUND,
	MS_TEST_ALREADY_INITIALIZED,
	MS_TEST_DES_PARAMETERS_SET_FAILED,
	MS_TEST_OUT_PTS_TIMEOUT,
	MS_TEST_IN_PTS_TIMEOUT,
	MS_TEST_MAX_CONNECTION_COUNT_EXCEED = MIN_XH_ERROR_STATUS
    }MS_TEST_STATUS;

    typedef enum _ms_test_channel_type {
	MS_TEST_CHANNEL_TYPE_INVALID,
	MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
	MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED,
	MS_TEST_CHANNEL_TYPE_MPEG4_CLEAR,
	MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED,
	MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_CLEAR,
	MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_SCRAMBLED,
	MS_TEST_CHANNEL_TYPE_LIVE_SD_FOR_SUBST,
	MS_TEST_CHANNEL_TYPE_ABR_LIVE,
	MS_TEST_CHANNEL_TYPE_ABR_VOD,
	MS_TEST_CHANNEL_TYPE_LAST
    } MS_TEST_CHANNEL_TYPE;

    typedef enum _ms_test_encoding_type{
	MS_TEST_ENCODING_MPEG2_SD,               /* Standard definition under MPEG2 */
	MS_TEST_ENCODING_MPEG2_HD,               /* High definition under MPEG2 */
	MS_TEST_ENCODING_AVC_SD,                 /* Standard definition under AVC */
	MS_TEST_ENCODING_AVC_HD,                 /* High definition under AVC */
	MS_TEST_ENCODING_LAST
    } MS_TEST_ENCODING_TYPE;

    typedef enum _ms_test_transport_type{
	MS_TEST_TRANSPORT_DSS,
	MS_TEST_TRANSPORT_ATSC,                  /* Subtype of DVB for terrestrial */
	MS_TEST_TRANSPORT_MPEG2,                 /* Subtype of DVB for satellite */
	MS_TEST_TRANSPORT_LAST
    } MS_TEST_TRANSPORT_TYPE;

/* pid definitions */
    typedef struct ms_test_pid
    {
	XUSHORT     pidType;
	XUSHORT     pid;
	XUSHORT     ecmPid;
    } MS_TEST_PID;

    typedef enum _ms_test_polarity{
	MS_TEST_POLARITY_VERTICAL,
	MS_TEST_POLARITY_HORIZONTAL,
	MS_TEST_POLARITY_LHCP,                            /* Left hand circular polarization */
	MS_TEST_POLARITY_RHCP,                             /* Right hand circular polarization */
	MS_TEST_POLARITY_NONE
    } MS_TEST_POLARITY;

    typedef enum _ms_test_fec{
	MS_TEST_FEC_1_2,
	MS_TEST_FEC_2_3,
	MS_TEST_FEC_3_4,
	MS_TEST_FEC_5_6,
	MS_TEST_FEC_7_8,
	MS_TEST_FEC_6_7,
	MS_TEST_FEC_NONE = 256
    } MS_TEST_FEC_RATES;

    typedef enum _MS_TEST_SESSION_TYPE
    {
	E_MS_TEST_SESSION_TYPE_INVALID,
	MS_TEST_SESSION_TYPE_RECORD,
	MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK,
	MS_TEST_SESSION_TYPE_LOCAL_LIVE,
	MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK,
	MS_TEST_SESSION_TYPE_PLAY_MS_DIRECTLY,
	MS_TEST_SESSION_TYPE_STREAM_FROM_NET,
	MS_TEST_SESSION_TYPE_STREAM_ABR_LIVE,
	MS_TEST_SESSION_TYPE_STREAM_ABR_VOD,
	MS_TEST_SESSION_TYPE_SHARED_PLANNER_SERVER,
	MS_TEST_SESSION_TYPE_SHARED_PLANNER_CLIENT,
	MS_TEST_SESSION_TYPE_UDP_MULTICAST,
	MS_TEST_SESSION_TYPE_LIVE_TO_NET,
	MS_TEST_SESSION_TYPE_LAST
    } MS_TEST_SESSION_TYPE;

    typedef enum _MS_TEST_SUBST_MODE
    {
	MS_TEST_SUBST_MODE_INVALID = 0, 
	MS_TEST_SUBST_MODE_WINDOW, 
	MS_TEST_SUBST_MODE_TIMING, 
	MS_TEST_SUBST_MODE_LAST
    } MS_TEST_SUBST_MODE ; 

    typedef struct ms_test_tuning_config{
	XULONG frequency;                   /* Frequency to tune to */
	MS_TEST_POLARITY polarity;               /* Polarity to use */
	MS_TEST_FEC_RATES FEC;                   /* FEC rate */
	XULONG symbol_rate;                 /* Symbol Rate */
    } MS_TEST_TUNING_CONFIG;

/*
 * Stream configuration
 */

    typedef struct _ms_test_stream_config{
	MS_TEST_ENCODING_TYPE videoCoding;            /* Stream coding */
	MS_TEST_ENCODING_TYPE audioCoding;            /* Stream coding */
	MS_TEST_TRANSPORT_TYPE transport;        /* Stream transport */
	MS_TEST_TUNING_CONFIG tuningConfig;      /* Tuning settings' data */
    } MS_TEST_STREAM_CONFIG;

    typedef void (*recording_enumeration_callback)(char *file_name);

#define MAX_FILE_NAME 25 /* should be enough for directory name and file name in 8.3 format */    
    
#define WAIT_FOR_CW_TIMEOUT				10

/* speed definitions */
#define	MS_TEST_SPEED_PAUSE	0
#define	MS_TEST_SPEED_NORMAL 1000

/* Seek modes */
    typedef enum ms_test_seek_mode
    {
	MS_TEST_SEEK_START,
	MS_TEST_SEEK_CURRENT,
	MS_TEST_SEEK_END 
/* NOTE: When using SEEK_END, positive numbers shall be used for position at helpers/ms_test API level. 
   There is a catch though - in evolution, the core expects positive numbers while in Fusion 
   negative numbers are expected for seek operations. Therefore it is the responsibility of the
   Fusion porting to turn the position into negative. 
*/
    } MS_TEST_SEEK_MODE;
    
    typedef enum _MS_TEST_ITEM_STATE
    {
	MS_TEST_ITEM_STATE_INVALID=0, /*!< @brief invalid value (don't use it)*/
	
	MS_TEST_ITEM_OPENED,  /*!< @brief Item has been opened succesfully */
	MS_TEST_ITEM_PREPARED,/*!< @brief Item has prepared and hadware is configured */
	MS_TEST_ITEM_RUNNING, /*!< @brief Data is being pumped to the destination device
				(could be section filter, decoder or disk) */
	MS_TEST_ITEM_STOPPED, /*!< @brief Item stopped pumping data and is prepared again 
				to run again */
	MS_TEST_ITEM_CLOSED,  /*!< @brief Item has been closed */
	MS_TEST_ITEM_ERROR,   /*!< @brief Item has encountered an error and must be
				cancelled*/

	MS_TEST_ITEM_STATE_LAST/*!< @brief Last value (don't use it)*/
    } MS_TEST_ITEM_STATE;

/* pid type definitions */
    typedef enum ms_type_pid_type
    {
	MS_TEST_PID_TYPE_VIDEO,
	MS_TEST_PID_TYPE_AUDIO,
	MS_TEST_PID_TYPE_PCR,
	MS_TEST_PID_TYPE_DATA
    } MS_TEST_PID_TYPE;


/* callback function for notifying EOF */
    typedef void (*ms_test_nfy_eof_cb)(MS_TEST_SESSION  test_session, XBOOL            isEof);

/* transition point definition */ 
    typedef struct _MS_TEST_TRANSITION_POINT_DEFINITION 
    {
	XBOOL is_pts_valid ; 
	XBOOL is_packet_number_valid ;
	XBOOL is_pos_time_valid ; 
	XI64 pts ; 
	XI64 packet_number ; 
	XI64 pos_time ; 
    } MS_TEST_TRANSITION_POINT_DEFINITION ; 

/* callback notification */ 
    typedef enum _MS_TEST_SPLICE_EVENT 
    {
	MS_TEST_SPLICE_EVENT_INVALID = 0, 
	MS_TEST_SPLICE_EVENT_START_DISPLAYING_ASSET,
	MS_TEST_SPLICE_EVENT_STOP_DISPLAYING_ASSET,
	MS_TEST_SPLICE_EVENT_SET_POSITION,
	MS_TEST_SPLICE_EVENT_SPLICE,
	MS_TEST_SPLICE_EVENT_SPEED_CHANGE,
	MS_TEST_SPLICE_EVENT_MISSED,
	MS_TEST_SPLICE_EVENT_TOO_LATE,
        MS_TEST_SPLICE_EVENT_TOO_CLOSE_TO_LIVE,
	MS_TEST_SPLICE_EVENT_LAST,
    } MS_TEST_SPLICE_EVENT ;

    typedef void (*MS_TEST_SPLICE_EVENT_MESSAGES)(XCONNECTION                  main_asset_xcon,
						  MS_TEST_STATUS               status,
						  XLONG                        speed,
						  MS_TEST_SPLICE_EVENT         event_type,
						  unsigned int                 cur_displayed_playlist_entry_id,
						  XCONNECTION                  cur_media_connection,
						  XI64                         position_in_cur_entry,
						  unsigned int                 prev_displayed_playlist_entry_id,
						  XCONNECTION                  prev_media_connection,
						  XI64                         position_in_prev_entry,
						  unsigned int                 to_playlist_entry_id_too_late,
						  unsigned int                 from_playlist_entry_id_too_late); 

#define MAX_PIDS 5
    
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
    
/**   
      @brief Initializes the environment
      
      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_Init(void);


/**
      @brief return the output file name for test result (where to locate the test output file - xml & status file )

      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_GetOutputFileName(_out_ char* file_name);
    
/** 
 * @brief register callback function for EOF notification. 
 * Function may be overriden with no further questions.
 * 
 * @param eof_nfy_cb registered function
 * 
 */
    void MS_TEST_RegisterEofNfyCb(ms_test_nfy_eof_cb eof_nfy_cb);
    
/** 
 * @brief Force MS_TEST to send EOF message to client
 * 
 * @param test_session session for which to send notification
 * @param is_eof see definition of ms_test_nfy_eof_cb
 * 
 */
    void MS_TEST_NotifyEOF(MS_TEST_SESSION  test_session,
                           XBOOL            is_eof);

/**   
      @brief check if the record given file name size is above 0 

      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_ValidateRecordedFileSize(char* file_name);

/**   
      @brief Decreases debug level of the low level components to warning

      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_DecreaseDebugLevel(void);

/**   
      @brief Decreases debug level of the low level components to warning

      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_IncreaseDebugLevel(void);
    
/** 
 * @brief start recording
 *
 * @param[in]  channel_type 
 * @param[in]  fileName 
 * @param[in]  isAppend 
 * @param[out] p_ms_test_session 
 * 
 * @return  MS_TEST_OK if ok, other if error
 *
 */
    MS_TEST_STATUS MS_TEST_RecordBegin(
	MS_TEST_CHANNEL_TYPE  	 channel_type,
	char               	*fileName,
	XULONG			 isAppend,
	MS_TEST_SESSION         *p_ms_test_session);
    
    
/** 
 * @brief Close an active recording
 * 
 * @param ms_test_session 
 * 
 * @return  MS_TEST_OK if ok, other if error
 *
 */
    MS_TEST_STATUS MS_TEST_RecordEnd(MS_TEST_SESSION          ms_test_session);


/** 
 * @brief start live to net
 *
 * @param[in]  channel_type 
 * @param[in]  fileName 
 * @param[in]  isAppend 
 * @param[out] p_ms_test_session 
 * 
 * @return  MS_TEST_OK if ok, other if error
 *
 */
    MS_TEST_STATUS MS_TEST_LiveToNetBegin(
	MS_TEST_CHANNEL_TYPE  	 channel_type,
	int 			 cm_id,
	int 			 uri_tag,
	MS_TEST_SESSION         *p_ms_test_session);
    
    
/** 
 * @brief Close an active live to net
 * 
 * @param ms_test_session 
 * 
 * @return  MS_TEST_OK if ok, other if error
 *
 */
    MS_TEST_STATUS MS_TEST_LiveToNetEnd(MS_TEST_SESSION          ms_test_session);

    
    
/** 
 * @brief start a playback
 * @pre 
 * 
 * @param[in] session_type local playback or non TS
 * @param[in] file_name file to play
 * @param[in] speed     initial speed
 * @param[in] seek_mode seek mode
 * @param[in] position  initial position in milliseconds
 * @param[out] p_ms_test_play_session playback session for later reference
 * 
 * @return  MS_TEST_OK if ok, other if error
 */
    MS_TEST_STATUS MS_TEST_PlaybackBegin(
	MS_TEST_SESSION_TYPE 	 session_type,
	char	    		*file_name,
	int          		 speed,
	MS_TEST_SEEK_MODE 	 seek_mode,
	int          		 position,
	MS_TEST_SESSION  	*p_ms_test_session);
    
/** 
 * @brief Close a playback session
 * 
 * @param[in] ms_test_session   ms test playback session handle
 * 
 * @return  MS_TEST_OK if ok, other if error
 * 
 */
    MS_TEST_STATUS MS_TEST_PlaybackEnd(
	MS_TEST_SESSION     ms_test_session);    

/** 
 * @brief seek to playback position
 * 
 * @param[in] ms_test_session   ms test playback session handle
 * @param[in] position   the value in mili-seconds.
 * @param[in] seekMode   MS_TEST_SEEK_ABSOLUTE, MS_TEST_SEEK_FORWARD, or MS_TEST_SEEK_BACKWORD.
 *
 * @return  MS_TEST_OK if ok, other if error
 */
    MS_TEST_STATUS MS_TEST_Seek(
	MS_TEST_SESSION   ms_test_session,
        XLONG             position,
	MS_TEST_SEEK_MODE seekMode
	); 
/** 
 * @brief seek and immidialtely get the position on ABR playback 
 (special functinon was created, because the ABRlib high priority thread 
 causes to MSL to wait long time until it's back from waiting to the SetPosition notification, so in this function
 we're not waiting to notification, but immidaiately calls to GetPosition after the SetPosition call is done)
 * @pre 
 * 
 * @param ms_test_session ms test playback session handle
 * @param position_to_set the value in mili-seconds. 
 * @param seekMode        MS_TEST_SEEK_ABSOLUTE, MS_TEST_SEEK_FORWARD, or MS_TEST_SEEK_BACKWORD.
 * @param p_actual_new_position out param for the actual position after the seek
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
    MS_TEST_STATUS MS_TEST_AbrSetAndGetPosition(
	MS_TEST_SESSION       ms_test_session,
	XLONG           	position_to_set,
	MS_TEST_SEEK_MODE  	seekMode,
	XLONG                 *p_actual_new_position);
/** 
 * @brief set playback speed
 * 
 * @param[in] ms_test_session   ms test playback session handle
 * @param[in] speed          speed (1000 is normal etc.)
 * 
 * @return  MS_TEST_OK if ok, other if error
 */    
    MS_TEST_STATUS MS_TEST_SetSpeed(
	int               ms_test_session,
	XLONG		  speed);
    
    
/** 
 * @brief get position in milliseconds
 *
 * @param[in] ms_test_session   ms test playback session handle
 * @param[out]  position     position in milliseconds
 * 
 * @return  MS_TEST_OK if ok, other if error
 *
 */  
    MS_TEST_STATUS MS_TEST_GetPosition(
	MS_TEST_SESSION  ms_test_session,
	XLONG		*position);


/** 
 * @brief Start live
 * 
 * @param[in]   channel_type      channel type from list
 * @param[out]  p_ms_test_session session handle
 * 
 * @return status
 *
 */
    MS_TEST_STATUS MS_TEST_LiveBegin(
	MS_TEST_CHANNEL_TYPE channel_type, 
	MS_TEST_SESSION *p_ms_test_session);

/** 
 * @brief End live session
 * 
 * @param ms_test_session session to end
 * 
 * @return status
 */
    MS_TEST_STATUS MS_TEST_LiveEnd(MS_TEST_SESSION ms_test_session);
    
/**   
      @brief Configure a download session.

      @param[in] url : http url to download from {SIZECONST(100)}
      @param[in] downloadOffset : Offset to start download from. 0 is BOF.
      @param[in] downloadLength : http file size - the amount of bytes to download in hex.
      @param[in] fileName         : Target File to download to. {SIZECONST(100)}

      @param[in] xConnection 		: xConnection to start download on.

      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_DownloadOpen(
	XUCHAR      	*url,
	XULONG           downloadOffset,
	XULONG           downloadLength,
	XBOOL            is_stream,
        XUCHAR          *fileName,
	XCONNECTION	 xConnection);

/**   
      @brief Configure a download session.

      @param[in] max_bit_per_sec : Max bitrate to download
      @param[in] granularity_bytes : Size of chunk to download at each read request

      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_DownloadSetParams(
	XULONG           max_bit_per_sec,
	XULONG           granularity_bytes);


/**   
      @brief 
      Start a download.

      @param[in] xConnection	 	: xConnection to start the download on.

      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_DownloadRun(XCONNECTION xConnection);


/**   
      @brief 
      stop a download.

      @param[in] xConnection	 	: xConnection to stop the download on.

      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_DownloadStop(XCONNECTION xConnection);

/**   
      @brief 
      Close a download session.

      @param[in] xConnection	 	: xConnection to start the download on.

      @return  MS_TEST_OK if ok, other if error
      *===========================================================================*/
    MS_TEST_STATUS MS_TEST_DownloadClose(XCONNECTION xConnection); 
    
/** 
 * @brief returns the number of channels listed
 * 
 * @return number of channels
 * 
 */    
    int MS_TEST_GetNumChannels(void);

/** 
 * @brief get channel textual name by index
 *
 * @param[in] channel_index 
 * 
 * @return channel name
 * 
 */
    const char* MS_TEST_GetChannelName(int channel_index);
    
/** 
 * @brief returns the matching channel type
 * 
 * @param[in] channel_name 
 * 
 * @return channel type (or MS_TEST_CHANNEL_TYPE_INVALID if not found)
 * 
 */
    MS_TEST_CHANNEL_TYPE MS_TEST_GetChannelTypeByName(char *channel_name);

/** 
 * @brief enumerates recordings by callnig the callback for each recording found
 * 
 * @param callback 
 * 
 */
    void MS_TEST_EnumerateRecordings(recording_enumeration_callback callback);


/** 
 * @brief starts a substitution session
 * 
 * @param channel_type the type of the main asset
 * @param scenario_number defines the avails and slots, and the substitutions in this run according to config file
 * @param switch_def_timeout_sec how long before the switch should occur the switch point definition is given
 * @param p_ms_test_session [out]  the session id 
 * @return status OK if and only if the operation was successful
 * 
 */

    MS_TEST_STATUS MS_TEST_LiveSubstBegin(
	MS_TEST_CHANNEL_TYPE     channel_type,
	int                      scenario_number,
	int                      switch_def_timeout_sec,
	int         		 *p_ms_test_session); 

/** 
 * @brief starts a substitution session
 * 
 * @param channel_type the type of the main asset
 * @param scenario_number defines the avails and slots, and the substitutions in this run according to config file
 * @param switch_def_timeout_sec how long before the switch should occur the switch point definition is given
 * @param p_ms_test_session [out]  the session id 
 * @return status OK if and only if the operation was successful
 * 
 */

    MS_TEST_STATUS MS_TEST_PlaybackSubstBegin(
	char*                    filename,
	int                      scenario_number,
	int                      switch_def_timeout_sec,
	MS_TEST_SUBST_MODE       strategy, 
	int         		 *p_ms_test_session); 


/** 
 * @brief Sets the speed of a playback substitution connection 
 * 
 * @param ms_test_session Id of the session 
 * @param speed The speed to set
 * @return status OK if and only if the operation was successful
 * 
 */

    MS_TEST_STATUS MS_TEST_PlaybackSubstSetSpeed(int ms_test_session, int speed) ;


/** 
 * @brief Sets the position of a playback substitution connection 
 * 
 * @param ms_test_session Id of the session 
 * @param position The speed to set
 * @return status OK if and only if the operation was successful
 * 
 */

    MS_TEST_STATUS MS_TEST_PlaybackSubstSetPosition(int ms_test_session, XLONG position) ;

/** 
 * @brief ends a substitution connection. returns the status of the test.
 * 
 * @param ms_test_session the session id of the substitution connection to end.
 * @return OK if and only if the test was successful
 * 
 */
    
    MS_TEST_STATUS MS_TEST_SubstEnd(int ms_test_session); 

/** 
 * @brief wait for the end of the live scenario
 * 
 * @param ms_test_session the session id of the substitution connection to end.
 * @param timeout how much time to wait for the end of the scenario
 * @param status the status of the test
 * 
 */
    void MS_TEST_WaitForEndLiveScenario(int ms_test_session, uint32_t timeout, MS_TEST_STATUS* status); 

/** 
 * @brief calls MS directly to register a splice event callback
 * 
 * @param func callback upon a aplice event 
 * @return status
 * 
 */
    MS_TEST_STATUS MS_TEST_RegisterSpliceEventCallback(MS_TEST_SPLICE_EVENT_MESSAGES func);

/** 
 * @brief calls MS directly to create a situation where from MS perspective 
 * live is running (although from system perspective nothing is happening). 
 * In MOR, the xconnection shall be 1000 always for this dummy live. 
 * 
 * @param p_ms_test_session 
 * 
 * @return status
 * 
 */
    MS_TEST_STATUS MS_TEST_LiveDummyBegin(MS_TEST_SESSION *p_ms_test_session);

/** 
 * @brief add the entries on the box to DB
 *
 * @param ms_test_session 
 * 
 */

    MS_TEST_STATUS MS_TEST_Setup_DB_for_Dynamic(MS_TEST_SESSION *ms_test_session);


/** 
 * @brief Close dummy live
 *
 * @param ms_test_session 
 * 
 */
    MS_TEST_STATUS MS_TEST_LiveDummyEnd(MS_TEST_SESSION ms_test_session);


/** 
 * @brief Set a switch point.
 * @pre 
 * 
  * @param main_asset the connection of the main asset
 * @param ms_from_session the connection to switch from
 * @param ms_to_session the connection to switch into
 * @param from_playlist_entry_id the play list id to switch from
 * @param to_playlist_entry_id the play list id to switch to
 * @param from_transition_point out point
 * @param to_transition_point in point
 * @param main_transition_point switch point on main asset
 * @param splice_switch_listener callback when switch occurs
 * @param user_data user data for callback
 * 
 * @return MS_TEST_OK if and only if operation succeeded
 * 
 */
    MS_TEST_STATUS MS_TEST_SwitchDef(MS_TEST_SESSION main_asset,
				     MS_TEST_SESSION ms_from_session,
				     MS_TEST_SESSION ms_to_session,
				     unsigned int from_playlist_entry_id,
				     unsigned int to_playlist_entry_id,
				     MS_TEST_TRANSITION_POINT_DEFINITION from_transition_point,
				     MS_TEST_TRANSITION_POINT_DEFINITION to_transition_point,
				     MS_TEST_TRANSITION_POINT_DEFINITION main_transition_point); 
    
				     
    
    /**
       @brief Relvant only to ESP simulator. Set ESP Notificaion delay. 
       Delay until notification is given is not dependent on the switch point
       definition, but is predfined.
       
       @param[in] XULONG pts_timeout - notification delay for pts trigger
       *===========================================================================*/
    
    void MS_TEST_SetESPNotificationDelay(XULONG pts_timeout); 
    
#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _MS_TEST_H_ */

/** @} end addtogroup ms_test
 */
