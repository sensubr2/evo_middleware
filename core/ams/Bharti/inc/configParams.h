#ifndef CONFIG_PARAMS_H
#define CONFIG_PARAMS_H

extern "C" {
#include "ssfapi.h"
}

#define AMS_FORWARD_SCHEMA		0x0100
#define	AMS_TEST_NP			0x8103
#define AMS_FORWARD_NP			0x8105
#define	AMS_CONFIGURATION_NP	        0x8101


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
#define DEFAULT_RECORD_DURATION		15
#define SEND_EMPTY_FILE				1
#define ONCE_PER_CALLBACK_WINDOWS    0
#define FILL_FILE_TO_MAX_SIZE        1

#define MEDIA_TYPE_ SSF_NVRAM
#define TUNERS_NUM 2 
#define MAX_AMS_DESC_SIZE 30
#define MAX_COMPACTORS 3

#define HEADER_SIZE     16
#define MAXFILESIZE        500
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

#define CERTIFICATE            "00001D000000010000000200000001FF8F000007D00003020000030223010400105C49E4525F4B99FED8F6C0702D7639E93CF44384E34A47ED430F4F374374A909BD1B70728F45348C4F6A063ABD76C0C4207780AAFB4AF3BE2D2785E07D6B0615A3791340D3031AEABBA285A1BD94AAFC77F0824DE7ED29A00B72FF8A758B6053A4F0E792D3903B02DA854BFE21CD7E00"


#endif
