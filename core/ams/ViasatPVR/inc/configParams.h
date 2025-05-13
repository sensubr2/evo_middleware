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

const bool USE_AMS_FW_PARAMS = false;

#define     USE_AMS_INTERVAL_METHOD  true
const unsigned short TIMER_INTERVAL = 7200   /*Report every 2 hours*/;
const unsigned short SAFETY_VALUE = 15;

#define DEFAULT_LIVE_DURATION        15		/*Live duration to be 15 instead of 30*/
#define DEFAULT_PLAY_DURATION        30
#define DEFAULT_SPEED_DURATION       2
/*
"CSCvb1446- AMS posts on live viewing" DEFAULT_EVENT_CLASS FFFF --> FEFF
Ignore class 'DiskMngData' with class id 256

 Bit Class ClassValue     CppClassNames
 0    1    Amsdata(1)     Livedata.h,StbHistorydata.h
 1    2    Amsdata(2)     PlayData.h
 2    3    Amsdata(4)     Not supported
 3    4    Amsdata(8)     Not supported
 4    5    Amsdata(16)    Not supported
 5    6    Amsdata(32)    Not supported
 6    7    Amsdata(64)    Dvrdata.h
 7    8    Amsdata(128)   Sysinfodata.h(CompData),Signaldata.h.
 8    9    Amsdata(256)   diskMngData.h
 9   10    Amsdata(512)   appData.h
10   11    Amsdata(1024)  appData.h
11   12    Amsdata(2048)  Not supported
12   13    Amsdata(4096)  PDLpalyback.
13   14    NotSupported   NotSupported
14   15    NotSupported   NotSupported
15   16    NotSupported   NotSupported


*/
#define DEFAULT_EVENT_CLASS          0x1080  
#define DEFAULT_PANEL_ID             1
#define DEFAULT_SIGNAL_LOSS_DURATION 5
#define DEFAULT_RECORD_DURATION		15
#define SEND_EMPTY_FILE           0
#define ONCE_PER_CALLBACK_WINDOWS    0
#define FILL_FILE_TO_MAX_SIZE        0

#define MEDIA_TYPE_ SSF_RAM
#define TUNERS_NUM  2 
#define MAX_AMS_DESC_SIZE 150
#define MAX_COMPACTORS 3

#define HEADER_SIZE        16
#define MAXFILESIZE        1024
#define MAXFILENAME        2
#define THRESHOLD_SIZE     600
#define LARGEST_RECORD     150
#define LOG_FORMAT_VERSION  5
#define DATE_TIME_REC_SIZE  5

#ifdef MW_MAX_TUNERS
const unsigned int	 MAX_START_EVENT_COUNTER = ( MW_MAX_TUNERS - 1 + 3 );
				/* -1 is for RB, +3 -- is RB -- rec. SGT, EGT and body */
#else
const unsigned int	 MAX_START_EVENT_COUNTER = ( 4 - 1 + 3 );
#endif

#define CERTIFICATE         "00001D000000010000000200000001FF8F0000180000010100000302230104000C8952c1c570bf7b12aa78f3d35b2b0468907c9fcf9f5d336dbe6c02594abd09d96e6f1b23565b0629b6f7877f45f707c0483fcb2dadb8602c2b42ea6f2e762ed6185f731617a49a1d7ec7d9c9b3760fa412f1e2af956a7e5b02ab7c417ac5301ad8463572d8efa858d885c800"

#endif
