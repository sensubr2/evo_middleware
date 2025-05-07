#ifndef PROJECT_RECORDS_H
#define PROJECT_RECORDS_H


typedef enum{
	NO_CHANGE               = 0x00,
	HEADER					= 0x01,
	DATE_TIME				= 0x02,
	EV_DISK_MNG				= 0x03,
	EV_STANDBYIN			= 0x04,
	EV_STANDBYOUT			= 0x05,
	EV_SIGNAL_LOSS	    	= 0x06,   /* Leave 0x07 for future implementation of Signal loss end */
	EV_APG_BOOT_SCAN		= 0x08,
	EV_APG_BOOT_END			= 0x09,
	EV_CHANNEL		        = 0x10,
	EV_SURF                 = 0x11,
	EV_COMPONENT_DATA       = 0x18,
	EV_POWER_UP 		    = 0x19,
	EV_STREAM_CHANGE		= 0x20,
	EV_AUDIO		        = 0x21,
	EV_VIDEO 	            = 0x22,
	EV_DATA		            = 0x23,
	EV_APP_STARTING	        = 0x40,
	EV_APP_END              = 0x41,
	EV_APP_DATA             = 0x42,
	EV_PLAYBACK             = 0x50,
	EV_END_PLAYBACK_FILE	= 0x51,
	EV_RECORD	    		= 0x60,
	EV_DELETE_PROG			= 0x65,
	EV_DELETE_AMS_FILE      = 0x85,
	EV_CALLBACK_FAILURE     = 0x86,
	EV_LOG_ADN				= 0xC0,
	EV_ADD_SUBSTITUTION_REC = 0xC1,
	EV_ADD_SUBSTITUTION_DEL = 0xC2,
	EV_EOF

} RecordType;



#endif
