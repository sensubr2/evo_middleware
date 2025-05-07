#ifndef OUT_RECORDS_H
#define OUT_RECORDS_H

typedef enum{
	EV_EOF	                = 0x00, /* checked */
	HEADER					= 0x01, /* checked */
	DATE_TIME				= 0x02, /* checked */

	EV_CHANNEL		        = 0x10, /* checked */
	EV_SURF                 = 0x11,
	EV_STREAM_CHANGE		= 0x12, /* checked */
	EV_AUDIO		        = 0x13, /* checked */
	EV_VIDEO 	            = 0x14, /* checked */
	EV_DATA		            = 0x15, /* checked */

	EV_PLAYBACK             = 0x20,
	EV_END_PLAYBACK_FILE	= 0x21,

	EV_RECORD				= 0x70,
	EV_DELETE_PROG			= 0x71,
	EV_BOOKING				= 0x73,
	EV_STANDBYIN			= 0x80,
	EV_STANDBYOUT			= 0x81,
	EV_POWER_UP				= 0x82,

	EV_DISK_MNG				= 0x90,
	EV_APP_STARTING	        = 0xA0,
/*	EV_APP_END              = 0xA1,
	EV_APP_DATA             = 0xB0, */
	EV_PLAYBACK_PDL			= 0xD0, 
	EV_END_PLAYBACK_PDL		= 0xD1,
	NO_CHANGE
} RecordType;


#endif
