#ifndef CONFIG_PARAMS_H
#define CONFIG_PARAMS_H

extern "C" {
#include "ssfapi.h"
#include "ssftypes.h"
}

const unsigned long AMS_INPUT_NP = 0x8101;
const unsigned long AMS_FORWARD_SCHEMA_0 = 0x0100;

typedef enum{
	PANEL_ID_NP,
	EVENT_CLASS_NP,
	FORWARD_SCHEMA_NP
} NPParm;


const unsigned short DEFAULT_LIVE_DURATION = 10;
const unsigned short DEFAULT_PLAY_DURATION = 30;
const unsigned short DEFAULT_SPEED_DURATION = 2;
const unsigned long DEFAULT_EVENT_CLASS = 0xFFFF;

//TODO: Temporary should be set to zero!!!
const unsigned short DEFAULT_PANEL_ID = 1;

const unsigned short DEFAULT_SIGNAL_LOSS_DURATION = 5;
const unsigned short SEND_EMPTY_FILE = 1;
const unsigned short ONCE_PER_CALLBACK_WINDOWS = 1;
const unsigned short MEDIA_TYPE_ = SSF_NVRAM;
const unsigned short HEADER_SIZE = 21;
const unsigned short TUNERS_NUM = 1;
const unsigned short MAX_AMS_DESC_SIZE = 25;
const unsigned short MAX_COMPACTORS = 3;

//TODO: Temporary should be 10 K
const unsigned short MAXFILESIZE = 1024; 

//TODO: should be 90% of TOTAL MAXFILESIZE
const unsigned short THRESHOLD_SIZE = 500; 

const unsigned short MAXFILENAME = 9;
const unsigned short MAXFILENAMESIZE = 10;
const unsigned short LARGEST_RECORD = 35;
const unsigned short LOG_FORMAT_VERSION = 1;
const unsigned short FILL_FILE_TO_MAX_SIZE = 1;

//New CERTIFICATE FOR TDMB (10k, NVRAM)
#define CERTIFICATE "00001D00000001FFFFFFFFFFFFFFFFFE2300002800000202000003022F011104105c9b4baf61971f67ebdc75e83dc1ed3268331125f030bf6c8062f4aeb94db1dc14c9b460dec74df33fb5d68e7718b6016a5471b0b778a2005d1d31e2da8836b8c7f774988cddd7caa261c1e227e80faff2b67d562e53fcb8c3890fae806293a4d54906b3603c39da65d078acfaf3e9f4a16f2e0ecb57c7965db74f48e2e5c27775507f7efe2a1dada39463d13a604b00"


#endif
