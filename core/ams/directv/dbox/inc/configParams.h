#ifndef CONFIG_PARAMS_H
#define CONFIG_PARAMS_H

extern "C" {
#include "ssfapi.h"
}

#define AMS_FORWARD_SCHEMA		0x0100
#define	AMS_TEST_NP				0x8103
#define	AMS_CONFIGURATION_NP	0x8101
#define AMS_FORWARD_NP			0x8105
#define FS_GROUP_ID             0x12

#define   CB_PFVOID  NC_NOTIFY*
#define   SSF_60_API


/* If project included dtune module set "true", otherwise standby events not always recorded after power on (CQ408026). */
#define DTUNE_IN_PROJECT   false

#define USE_AMS_FW_PARAMS  false
#define TIMER_INTERVAL     1800
#define SAFETY_VALUE       15


#define DEFAULT_LIVE_DURATION        30
#define DEFAULT_PLAY_DURATION        30
#define DEFAULT_SPEED_DURATION       2
#define DEFAULT_EVENT_CLASS          0xFFFF
#define DEFAULT_PANEL_ID             0
#define DEFAULT_SIGNAL_LOSS_DURATION 5
#define DEFAULT_RECORD_DURATION		 15
#define SEND_EMPTY_FILE              0
#define ONCE_PER_CALLBACK_WINDOWS    1
#define FILL_FILE_TO_MAX_SIZE        1

#define MAX_AMS_DESC_SIZE   25
#define MAX_COMPACTORS      3
#define MAXFILENAME         10
#define LARGEST_RECORD      30
#define LOG_FORMAT_VERSION  8
#define HEADER_SIZE         16
#define DATE_TIME_REC_SIZE  5

#define TUNERS_NUM			  5 
#define MAXFILESIZE        1024
#define THRESHOLD_SIZE     1024
#define MEDIA_TYPE_      SSF_FLASH

#ifdef MW_MAX_TUNERS
#define	 MAX_START_EVENT_COUNTER ( MW_MAX_TUNERS - 1 + 3 )
				/* -1 is for RB, +3 -- is RB -- rec. SGT, EGT and body */
#else
#define	 MAX_START_EVENT_COUNTER  ( 4 - 1 + 3 )
#endif


#define CERTIFICATE  "00001D00000001FFFFFFFFFFFFFFFFFE2300002800000403000003022F010a0108d1120537368d816e35cba058a3c21fa77e09a2faeeb8b1612169ff0e12202eda9b76a36edab0b947321e84376e85a8b07337bdba059ddfcbc19933638cebe5a111f0138d3ebb4e3cecde4bdb6cf7f2ceddacfa74eaef864dbdece1e99544c4ecc37156dfce198d20791b4110e5a7639849aa83847e8e9f200bc34459c85ff1c0d7d98cbc442a0500" // 10 K only FLASH using 

#endif

