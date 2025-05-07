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

#define MAX_AMS_DESC_SIZE   50
#define MAX_COMPACTORS      3
#define MAXFILENAME         10
#define LARGEST_RECORD      50
#define LOG_FORMAT_VERSION  8
#define HEADER_SIZE         16
#define DATE_TIME_REC_SIZE  5

#define TUNERS_NUM			5 

 

#ifdef MW_MAX_TUNERS
const unsigned int	 MAX_START_EVENT_COUNTER = ( MW_MAX_TUNERS - 1 + 3 );
				/* -1 is for RB, +3 -- is RB -- rec. SGT, EGT and body */
#else
const unsigned int	 MAX_START_EVENT_COUNTER = ( 4 - 1 + 3 );
#endif

#ifdef DTV_LA
#define MEDIA_TYPE_         SSF_NVRAM 
#define MAXFILESIZE         800  
#define THRESHOLD_SIZE      200 
#define CERTIFICATE "00001D00000001FFFFFFFFFFFFFFFFFE2300000800000202000003022F01040408690045687030d5891537af9fec00317d4dc35871c2deab44da30de8d8e4ac889e6596901ae13f3bd524c7a196d81062bf7d0ceb81b0e19cc3de9e3dc813decb5d626a07a0696bb231ced9422ba6e8680f08d85c151e3f028d626c82ccd3e9a37d2a49f2aff44b500"
#else
#define MEDIA_TYPE_         SSF_HDISK 
#define MAXFILESIZE         6500 
#define THRESHOLD_SIZE      6500 
#define CERTIFICATE "00001D00000001FFFFFFFFFFFFFFFFFE2300010000002306000003022F010A0008e58966d32b169aa00e491e7f7a4df186a40a2744d671a5fb78dc73d3df6472138d084645802053209e31b3a1c5397b67b8c3c196ca4616bdc00c4a1b919c63c8e326aa2cd541021f9e923dc5900d847c4d758f8cf0a8866385470fe6c358e4dac7cd846f62233ec10ad6e7ad412337e7c1f6802678e5a53995ae7856fed498a53f8df502d4f3bb00" // 64K FS 0 Hard Disk supports
#endif

#endif

