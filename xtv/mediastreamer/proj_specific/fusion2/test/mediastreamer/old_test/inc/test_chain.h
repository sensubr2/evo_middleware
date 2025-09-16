#include <stdint.h>
#include "xtvtypes.h"

/*
  currently supported stream types:

                    VIDEO_STREAM_TYPE    AUDIO_STREAM_TYPE
                    -----------------    -----------------
  DSS:              DTV_SD               DTV_SD
  ATSC:             ATSC                 ATSC_AC3
  DVB:              AVC                  AVC

  not_supported:    DTV_HD               DTV_HD/ATSC_MPEG
*/
typedef enum _TEST_STREAM_TYPE
{
    TEST_STREAM_TYPE_INVALID = 0,

    TEST_STREAM_TYPE_DSS,
    TEST_STREAM_TYPE_DSS_HD,
    TEST_STREAM_TYPE_ATSC_MPEG,
    TEST_STREAM_TYPE_ATSC_AC3,
    TEST_STREAM_TYPE_AVC,
    TEST_STREAM_TYPE_LAST
} TEST_STREAM_TYPE;

typedef enum _TEST_ENCODING_TYPE
{
    TEST_ENCODING_TYPE_INVALID = 0,

    TEST_ENCODING_TYPE_MPEG2,
    TEST_ENCODING_TYPE_MPEG4,

    TEST_ENCODING_TYPE_LAST
} TEST_ENCODING_TYPE;

typedef struct _TEST_PMT_DATA
{
    int              v_tpid;
    int              a_tpid;
    int              c_tpid;
    TEST_STREAM_TYPE stream_type;
    TEST_ENCODING_TYPE encoding_type;
    uint32_t         frequency;
    uint32_t         symbol_rate;
} TEST_PMT_DATA;

#define MAX_FILE_NAME 100 /* NOTE: must be synchronized with item.h */
#define NUM_CHANNELS 8

typedef struct _TEST_CHANNEL_DESCRIPTOR
{
    char             channel_name[MAX_FILE_NAME];
    TEST_PMT_DATA    pmt;
} TEST_CHANNEL_DESCRIPTOR;

void TEST_CHAIN_GetXconPids(XCONNECTION xcon,
			    int         *p_v_tpid,
			    int         *p_a_tpid,
			    int         *p_c_tpid);

uint8_t TEST_CHAIN_GetDemuxChannelId(XCONNECTION xcon);

TEST_STREAM_TYPE TEST_CHAIN_GetStreamType(XCONNECTION xcon);

TEST_ENCODING_TYPE TEST_CHAIN_GetEncodingType(XCONNECTION xcon);

void TEST_CHAIN_CwStatusUpdated(XCONNECTION xcon, 
				XBOOL view_cw_valid, 
				XBOOL rec_cw_valid);

/* external function declarations */
void InitN3t008(void);
int initDevices(void);
XSTATUS CDIP_init(int numVideoDecoders, int numAudioDecoders,
		  int numClockSync, int numDemuxRemux);
void CDIP_term(void);

int openAndConfigureTuningDevices(TEST_STREAM_TYPE stream_type, 
				  uint32_t         frequency,
				  uint32_t         symbol_rate);
int openDisplayDevices(TEST_STREAM_TYPE stream_type);
int closeDisplayDevices(void);
int closeLnbAndTuner(TEST_STREAM_TYPE stream_type);
int openRecordDevices(void);
int closeRecordDevices(TEST_STREAM_TYPE stream_type, XBOOL stop_tuning);
int termRecord(void);
int startLiveDevices(void);
int closeLiveDevices(TEST_STREAM_TYPE stream_type, XBOOL stop_tuning);

int attachAndConfigureRecordDevices(uint32_t v_tpid, uint32_t a_tpid,
				    TEST_STREAM_TYPE  stream_type);

int openLiveDevices(uint32_t v_tpid,   uint32_t a_tpid,
		    TEST_STREAM_TYPE   stream_type);

void attachAndConfigurePlaybackDevices(uint32_t         v_tpid,
				       uint32_t         a_tpid,
				       TEST_STREAM_TYPE stream_type);

