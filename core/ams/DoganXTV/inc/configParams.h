#ifndef CONFIG_PARAMS_H
#define CONFIG_PARAMS_H

extern "C" {
#include "ssfapi.h"
}

#define AMS_FORWARD_SCHEMA		0x0100
#define	AMS_CONFIGURATION_NP	0x8101
#define	AMS_TEST_NP				0x8103
#define AMS_FORWARD_NP			0x8105

/* If project included dtune module set "true", otherwise standby events not always recorded after power on (CQ408026). */
const bool	DTUNE_IN_PROJECT = false;

typedef enum{
	PANEL_ID_NP,
	EVENT_CLASS_NP,
	FORWARD_SCHEMA_NP
} NPParm;

const bool			 USE_AMS_FW_PARAMS = false;
const unsigned short TIMER_INTERVAL = 1800;
const unsigned short SAFETY_VALUE = 5;

#define DEFAULT_LIVE_DURATION        30
#define DEFAULT_PLAY_DURATION        0
#define DEFAULT_SPEED_DURATION       2
#define DEFAULT_EVENT_CLASS          0xFFFF
#define DEFAULT_PANEL_ID             0
#define DEFAULT_SIGNAL_LOSS_DURATION 5
#define DEFAULT_RECORD_DURATION		 15
#define SEND_EMPTY_FILE              1
#define ONCE_PER_CALLBACK_WINDOWS    0
#define FILL_FILE_TO_MAX_SIZE        0

#define MEDIA_TYPE_ SSF_NVRAM
#define TUNERS_NUM 2 
#define MAX_AMS_DESC_SIZE 100
#define MAX_COMPACTORS 3

#define HEADER_SIZE			16
#define MAXFILESIZE        800
#define MAXFILENAME        10
#define THRESHOLD_SIZE     200
#define LARGEST_RECORD     35
#define LOG_FORMAT_VERSION  2
#define DATE_TIME_REC_SIZE  5

#ifdef MW_MAX_TUNERS
const unsigned int	AMS_MAX_TUNERS = MW_MAX_TUNERS;
#else
const unsigned int	AMS_MAX_TUNERS = 4;
#endif
const unsigned int	 MAX_START_EVENT_COUNTER = ( AMS_MAX_TUNERS - 1 + 3 );
				/* -1 is for RB, +3 -- is RB -- rec. SGT, EGT and body */

#define CERTIFICATE         "00001D000000010000000200000001FF8F000007D000030200000302230118000C3925448F5023B75DBE90451273EA01A16D76AC6A4A7FFCEA7F481F327FB9EC335F5AA022D32FEDEE87FE94F1E0409EBF45929D3CD6A7BA48E660FAECCE39A5DB806434C8DA82ADAEA567FE9E712CEF6BE93253AC57BE7B437A62647C9964770A71F0E737641274B50FE67400"


#endif
