#ifndef AMS_EVENTS_H
#define AMS_EVENTS_H

typedef enum {
	/* N.B. If you change this enum pls update _AmsEventName !!! */
    NO_AMS_EVENT = 0,

	/* Live events */
	BOOTUP_DATA,
	PROGRAM_OPEN, 
	PROGRAM_OFF,
	STREAM_OPEN,
	STREAM_CLOSE,
	SURFING,
	LIVE_TIMERTICK,
	STANDBY_IN,
	STANDBY_OUT,
	VIDEO_STATUS,
	LIVE_OFF,

	/* Playback events */
	PLAY_OPEN,
	PLAY_START,
	OFFSET,
	SPEED,
	PLAY_OFF,
	PLAY_TIMERTICK,
	PLAY_SUSPECTED_TIMERTICK,
	PLAY_EOF,
   
	/* DVR events */
	RECORD,
	BOOKING,
	DELETE_PROG,

	/* Application events */
	APP_START,
	APP_END,
	APP_DATA,

	/* Signal events */
	SIGNAL_LOSS,
	SIGNAL_LOCK,
	SIGNAL_TIMERTICK,
	APG_BOOTSCAN,
	APG_BOOTEND,

	/* Config events */
	CALLBACK_TIMER,
	DAILY_TIMER,
	NP_PARAM,
	FS_UPDATE,
	RESTART_TIMER,
	INIT_SYSTEM,
	INIT_CONFIGURATION,
	IMMEDIATE_CALLBACK,
	RANDOMIZE_TIMER_CALLBACK,
	HEADEND_REQUESTED_SESSION,

	/*New Play events to replace play open/start to support Playing with and without wait for min duration*/
	PLAY_OPEN_MIN_DURATION,
	PLAY_OPEN_IMMEDIATE,

	RB_RECORDING_START,
	RECORDING_START,
	RECORDING_STOP,
	CUT_AND_SAVE,

	PREPARE_FORWARD,
/* Ghost file. CQ075540: AMS daily callback does not work */
	CLOSE_SSF_SESSION,
	GHOST_FILE_TIMER,
/* END_of Ghost file */

	/* XADDS */
	SUBSTITUTION_PLAY,
	SUBSTITUTION_FAILURE,
	SPLICE_FAILURE,
	EVALUATION_FAILURE,
	ADT_UPDATE,
	ATTRIBUTE_UPDATE,
	ADD_SUBSTITUTION_REC,
	ADD_SUBSTITUTION_DEL,
	LOG_ADN_DATA,
	AMS_FILE_DELETE,
	CLOSE_CALLBACK_SESSION,
        COMPONENT_DATA,
	PLAY_START_PDL,
	OFFSET_PDL,
	SPEED_PDL,
	PLAY_EOF_PDL,
	VOD_DOWNLOAD,
	PLAY_OFF_PDL,
	VOD_PURCHASE,
	VOD_BOOKING,
	STOP_DVR,
	LAST_EVENT

} AmsEvent;

#ifdef AMS_DEBUG
const char _AmsEventName[LAST_EVENT+1][32] = {
    "NO_AMS_EVENT",
	/* Live events */
	"BOOTUP_DATA", 
	"PROGRAM_OPEN", 
	"PROGRAM_OFF", 
	"STREAM_OPEN", 
	"STREAM_CLOSE", 
	"SURFING", 
	"LIVE_TIMERTICK", 
	"STANDBY_IN", 
	"STANDBY_OUT", 
	"VIDEO_STATUS", 
	"LIVE_OFF",
	/* Playback events */
	"PLAY_OPEN", 
	"PLAY_START", 
	"OFFSET", 
	"SPEED", 
	"PLAY_OFF", 
	"PLAY_TIMERTICK", 
	"PLAY_SUSPECTED_TIMERTICK",
	"PLAY_EOF", 
	/* DVR events */
	"RECORD", 
	"BOOKING", 
	"DELETE_PROG",
	/* Application events */
	"APP_START", 
	"APP_END", 
	"APP_DATA", 
	/* Signal events */
	"SIGNAL_LOSS", 
	"SIGNAL_LOCK", 
	"SIGNAL_TIMERTICK", 
	"APG_BOOTSCAN", 
	"APG_BOOTEND", 
	/* Config events */
	"CALLBACK_TIMER", 
	"DAILY_TIMER", 
	"NP_PARAM", 
	"FS_UPDATE", 
	"RESTART_TIMER", 
	"INIT_SYSTEM", 
	"INIT_CONFIGURATION", 
	"IMMEDIATE_CALLBACK", 
	"RANDOMIZE_TIMER_CALLBACK",
	"HEADEND_REQUESTED_SESSION",
	/*New Play events to replace play open/start to support Playing with and without wait for min duration*/
	"PLAY_OPEN_MIN_DURATION", 
	"PLAY_OPEN_IMMEDIATE", 

	"RB_RECORDING_START", 
	"RECORDING_START", 
	"RECORDING_STOP", 
	"CUT_AND_SAVE", 
	
	"PREPARE_FORWARD", 
	
	"CLOSE_SSF_SESSION",
	"GHOST_FILE_TIMER",
	/* XADDS */
	"SUBSTITUTION_PLAY",
	"SUBSTITUTION_FAILURE",
	"SPLICE_FAILURE",
	"EVALUATION_FAILURE",
	"ADT_UPDATE",
	"ATTRIBUTE_UPDATE",
	"ADD_SUBSTITUTION_REC",
	"ADD_SUBSTITUTION_DEL",
	"LOG_ADN_DATA",
	"AMS_FILE_DELETE",
	"CLOSE_CALLBACK_SESSION",
	"COMPONENT_DATA",
	"PLAY_START_PDL",
	"OFFSET_PDL",
	"SPEED_PDL",
	"PLAY_EOF_PDL",	
	"VOD_DOWNLOAD",
	"PLAY_OFF_PDL",
	"VOD_PURCHASE",
	"VOD_BOOKING",
	"STOP_DVR",
	"UNDEFINED_EVENT" };

#endif /* AMS_DEBUG */

char* getAmsEventName( AmsEvent ev );

typedef enum {
	EP_LIVE,
	EP_PLAY,
	EP_DVR,
	EP_APP,
	EP_SIGNAL,
	EP_CONFIG,
	EP_SSFMNGR,
	EP_XADS,
	EP_SYSINFO,
	EP_LAST
}EPIndex;



struct EventIdMap {
	AmsEvent  eventId_;
	EPIndex   ep_;
};

#endif

