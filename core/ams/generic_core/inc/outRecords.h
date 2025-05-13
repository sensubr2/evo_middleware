#ifndef PROJECT_RECORDS_H
#define PROJECT_RECORDS_H


typedef enum{
	EV_EOF                  = 0x00, /* checked */
	HEADER                  = 0x01, /* checked */
	DATE_TIME               = 0x02, /* checked */
	EV_CHANNEL              = 0x10, /* checked */
	EV_SURF                 = 0x11, /* checked */
	EV_STREAM_CHANGE        = 0x12, /* checked */
	EV_AUDIO                = 0x13, /* checked */
	EV_VIDEO                = 0x14, /* checked */
	EV_DATA                 = 0x15, /* checked */
	EV_PLAYBACK             = 0x20, /* checked */
	EV_END_PLAYBACK_FILE    = 0x21, /* added !!! checked */
	EV_PLAYBACK_EX          = 0x24, /* added */
	EV_RECORD               = 0x70, /* checked */
	EV_DELETE_PROG          = 0x71, /* checked */
	EV_STANDBYIN            = 0x80, /* checked */
	EV_STANDBYOUT           = 0x81, /* checked */
	EV_POWER_UP             = 0x82, /* checked */
	EV_SIGNAL_LOSS          = 0x83,
	EV_DELETE_AMS_FILE      = 0x85,
	EV_CALLBACK_FAILURE     = 0x86,
	EV_COMPONENT_DATA       = 0x87,
	EV_DISK_MNG             = 0x90, /* checked */
	EV_APP_STARTING         = 0xA0, /* checked */
	EV_APP_END              = 0xA1, /* checked */
	EV_APP_DATA             = 0xB0, /* checked */
	EV_ADD_SUBSTITUTION_REC = 0xC0, /* added !!! checked */
	EV_PLAY_SUBSTITUTION    = 0xC1, /* checked */
	EV_SUBSTITUTION_FAILURE = 0xC2, /* checked */
	EV_SPLICE_FAILURE       = 0xC3, /* added !!! checked */
	EV_EVALUATION_FAILURE   = 0xC4, /* added !!! checked */
	EV_ADT_UPDATE           = 0xC5, /* added !!! checked */
	EV_ATTRIBUTE_UPDATE     = 0xC6, /* added !!! checked */
	EV_PLAYBACK_PDL         = 0xD0, /* added !!! checked */
	EV_END_PLAYBACK_PDL     = 0xD1, /* added !!! checked */
	EV_VOD_DOWNLOAD         = 0xD4, /* added !!! checked */
	EV_STOP_PLAYBACK_PDL    = 0xD5, /* checked */
	EV_VOD_PURCHASE         = 0xD6,
	EV_VOD_BOOKING          = 0xD7,
	EV_PLAYBACK_PDL_EX      = 0xD8, /* added */

	NO_CHANGE

} RecordType;


#endif
