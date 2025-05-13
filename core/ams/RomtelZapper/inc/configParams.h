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
const unsigned short TIMER_INTERVAL = 300;
const unsigned short SAFETY_VALUE = 5;

#define DEFAULT_LIVE_DURATION        30
#define DEFAULT_PLAY_DURATION        0
#define DEFAULT_SPEED_DURATION       2
#define DEFAULT_EVENT_CLASS          0xFFFF
#define DEFAULT_PANEL_ID             0
#define DEFAULT_SIGNAL_LOSS_DURATION 5
#define DEFAULT_RECORD_DURATION		15
#define SEND_EMPTY_FILE           1
#define ONCE_PER_CALLBACK_WINDOWS    0
#define FILL_FILE_TO_MAX_SIZE        0

#define MEDIA_TYPE_ SSF_NVRAM
#define TUNERS_NUM 2 
#define MAX_AMS_DESC_SIZE 30
#define MAX_COMPACTORS 3

#define	USE_AMS_INTERVAL_METHOD  true

#define HEADER_SIZE     16
#define MAXFILESIZE        1024
#define MAXFILENAME        10
#define THRESHOLD_SIZE     500
#define LARGEST_RECORD     35
#define LOG_FORMAT_VERSION  1
#define DATE_TIME_REC_SIZE  5

#ifdef MW_MAX_TUNERS
const unsigned int	AMS_MAX_TUNERS = MW_MAX_TUNERS;
#else
const unsigned int	AMS_MAX_TUNERS = 4;
#endif
const unsigned int	 MAX_START_EVENT_COUNTER = ( AMS_MAX_TUNERS - 1 + 3 );
				/* -1 is for RB, +3 -- is RB -- rec. SGT, EGT and body */
				
			

#define CERTIFICATE            "00001D00000001FFFFFFFFFFFFFFFFFF8F000007D00003020000030223011A000C18531eca687aa25234df34af01314dc5414bff41c2a2626e73708790e2949d36a0eb20fc331884385d19ac1b3130d105bfc775c2ad51f015bfc2bd547eec5542aa6458a153a9db561fefa3f95813539aa5e16c8ea8a30d7ddd43c64ef63b5f035c146600c237b7841f4a9200"


#endif
