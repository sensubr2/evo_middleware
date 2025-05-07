#ifndef OUT_RECORDS_H
#define OUT_RECORDS_H


typedef enum{
	NO_CHANGE               = 0,
	HEADER					= 1,
	DATE_TIME				= 2,
	EV_FULL_LIVE_DVB        = 4,
	EV_FULL_PLAYBACK_DVB    = 6, //TODO
	EV_RETURN_TO_LIVE       = 12,
	EV_XPONDER_SVR          = 14,
	VIDEO_TRACK             = 15,
	EV_VIDEO_TRACK          = 16,
	AUDIO_TRACK             = 17,
	EV_AUDIO_TRACK          = 18,
	DATA_TRACK              = 19,
	EV_DATA_TRACK           = 20,
	TRACK_TAGS              = 21,
	EV_TRACK_TAG            = 22,
	EV_FLAGS                = 23,
	FLAGS                   = 24,
	EV_POWER_UP				= 25,
	EV_SURF                 = 26,
	EV_PRODUCER_APP         = 27,
	PRODUCER_APP            = 28,
	EV_STANDBY_IN           = 30,
	EV_STANDBY_OUT          = 31,
	EV_SERVICE_ID           = 34,
	EV_IDLE                 = 35,
	EV_EOF
} RecordType;


#endif
