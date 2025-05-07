#ifndef CONFIG_PARAMS_H
#define CONFIG_PARAMS_H

extern "C" {
#include "ssfapi.h"
}

#define AMS_FORWARD_SCHEMA		0x0100
#define	AMS_TEST_NP				0x8103
#define	AMS_CONFIGURATION_NP	0x8101
#define AMS_FORWARD_NP			0x8105

/* If project included dtune module set "true", otherwise standby events not always recorded after power on (CQ408026). */
const bool	DTUNE_IN_PROJECT = false;

const bool			 USE_AMS_FW_PARAMS = false;
const unsigned short TIMER_INTERVAL = 1800;
const unsigned short SAFETY_VALUE = 15;

#define DEFAULT_LIVE_DURATION          30
#define DEFAULT_PLAY_DURATION          30
#define DEFAULT_SPEED_DURATION         2
#define DEFAULT_EVENT_CLASS            0xFFFF
#define DEFAULT_PANEL_ID               0
#define DEFAULT_SIGNAL_LOSS_DURATION   5
#define DEFAULT_RECORD_DURATION		   15
#define SEND_EMPTY_FILE                0
#define ONCE_PER_CALLBACK_WINDOWS      1
#define FILL_FILE_TO_MAX_SIZE		   1

#define MAX_AMS_DESC_SIZE   25
#define MAX_COMPACTORS      3
#define MAXFILENAME         10
#define LARGEST_RECORD      30
#define LOG_FORMAT_VERSION  6
#define HEADER_SIZE         21
#define DATE_TIME_REC_SIZE  5

#define TUNERS_NUM			5 
#define MAXFILESIZE         800  
#define THRESHOLD_SIZE      200  
#define MEDIA_TYPE_         SSF_NVRAM 

#ifdef MW_MAX_TUNERS
const unsigned int	 MAX_START_EVENT_COUNTER = ( MW_MAX_TUNERS - 1 + 3 );
				/* -1 is for RB, +3 -- is RB -- rec. SGT, EGT and body */
#else
const unsigned int	 MAX_START_EVENT_COUNTER = ( 4 - 1 + 3 );
#endif

#define CERTIFICATE "00001D00000001FFFFFFFFFFFFFFFFFE2300000800000202000003022F010a010867366692544b09ff4e3f77a0987d4ae9b151753122790e5509e3d74f04a701bfe0b3e466930848602c2fb3a44a42ec449f0c12e18a1c0e79e37446131869bac225d966e73771b32995756486baadb7b430b112f1f861dd4364260e7da58275e047a4b767f9c66f3d32ff42ee00d00faa7e953ec925ead205d2cb74eb82030c77cda2750e53d35e00"  // 2K FS 0 NVRAM supports


#endif

