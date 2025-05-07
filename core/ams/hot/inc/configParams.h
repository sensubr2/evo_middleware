#ifndef _CONFIG_PARAMS_H
#define _CONFIG_PARAMS_H

#define AMS_FORWARD_SCHEMA		0x0100
#define	AMS_CONFIGURATION_NP	0x8101
#define	AMS_TEST_NP				0x8103
#define AMS_FORWARD_NP			0x8105

/* If project included dtune module set "true", otherwise standby events not always recorded after power on (CQ408026). */
const bool	DTUNE_IN_PROJECT = false;

/* Hmm...
typedef enum{
	PANEL_ID_NP,
	EVENT_CLASS_NP,
	FORWARD_SCHEMA_NP
} NPParm;
*/
typedef enum {
	VIDEO_STREAM =1,
	AUDIO_STREAM,
	DATA_STREAM=5
}STREAM_TYPE;

const bool			 USE_AMS_FW_PARAMS = false;
const unsigned short TIMER_INTERVAL = 1800;
const unsigned short SAFETY_VALUE = 15;

#define DEFAULT_LIVE_DURATION   5
#define DEFAULT_PLAY_DURATION   2
#define DEFAULT_SPEED_DURATION  2
#define DEFAULT_EVENT_CLASS     0xFFFF
#define DEFAULT_PANEL_ID        0
#define DEFAULT_SIGNAL_LOSS_DURATION 5
#define DEFAULT_RECORD_DURATION		 15
#define SEND_EMPTY_FILE              1
#define ONCE_PER_CALLBACK_WINDOWS    0
#define FILL_FILE_TO_MAX_SIZE        0

#define MAX_COMPACTORS		3
#define THRESHOLD_SIZE     500
#define LARGEST_RECORD     30
#define MAXFILENAME        20
#define MAX_AMS_DESC_SIZE  18
#define MAXFILESIZE       1024
#define HEADER_SIZE     21

#define LOG_FORMAT_VERSION  1
#define MEDIA_TYPE_ SSF_RAM

#ifdef MW_MAX_TUNERS
const unsigned int	AMS_MAX_TUNERS = MW_MAX_TUNERS;
#else
const unsigned int	AMS_MAX_TUNERS = 4;
#endif
const unsigned int	 MAX_START_EVENT_COUNTER = ( AMS_MAX_TUNERS - 1 + 3 );
				/* -1 is for RB, +3 -- is RB -- rec. SGT, EGT and body */

#define CERTIFICATE  "00001D000000010000000100000002FF8F0000180000010100000302230108010c6a8c6b7af5f46b3d8b3508090154ebe1cd6ad462f9c3cdbe648b1ff4daf915b3d2163c044e1b212c072b80a25f3654f1d4fa937178a4501bedb1949eee189c1fcb21bbf60263dd77c9c6bdca17b3179583b959ca85fe2b881d3519fbc94c97bba713d66e796a99a9b7687500"


#endif
