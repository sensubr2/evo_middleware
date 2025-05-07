#ifndef PROJECT_RECORDS_H
#define PROJECT_RECORDS_H


typedef enum{
	NO_CHANGE               = 0x00,
	HEADER					= 0x01,
	DATE_TIME				= 0x02,
	EV_CHANNEL		        = 0x10,
	EV_SURF                 = 0x11,
	EV_STREAM_CHANGE		= 0x12,
	EV_AUDIO		        = 0x13,
	EV_VIDEO 	            = 0x14,
	EV_DATA		            = 0x15,
	EV_PLAYBACK             = 0x20,
	EV_STANDBYIN			= 0x80,
	EV_STANDBYOUT			= 0x81,
	EV_POWER_UP             = 0x82,
	EV_APP_STARTING	        = 0xA0,
	EV_EOF

} RecordType;


#endif
