#ifndef PROJECT_RECORDS_H
#define PROJECT_RECORDS_H


typedef enum{
	NO_CHANGE               = 0x00,
	HEADER					= 0x01,
	DATE_TIME				= 0x02,
	EV_DISK_MNG 		    = 0x03,
	EV_STANDBY_IN			= 0x04,
	EV_STANDBY_OUT			= 0x05,
    EV_SIGNAL_LOSS	    	= 0x06,
	EV_CHANNEL		        = 0x10,
	EV_SURF                 = 0x11,
	EV_PRG_OFF				= 0X20, //The original was STREAM_CHANGE
	EV_AUDIO		        = 0x21,
	EV_VIDEO 	            = 0x22,
	EV_DATA		            = 0x23,
	EV_APP_STARTING	        = 0x40,
	EV_APP_END              = 0x41,
	EV_APP_DATA             = 0x42,
	EV_PLAYBACK             = 0x50,
	EV_RECORD	    		= 0x60,
	EV_DELETE_PROG			= 0x65,
	EV_EOF

} RecordType;


#endif
