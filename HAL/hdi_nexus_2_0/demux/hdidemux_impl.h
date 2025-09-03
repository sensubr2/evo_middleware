#ifndef _HDI_DEMUX_IMPLEMENTATION_
#define _HDI_DEMUX_IMPLEMENTATION_

#include "type.h"         /* DEVICE_NO */
#include "hditype.h"
#include "xtvtypes.h"    /* XCONNECTION */
#include "hdidemux.h"

#include "bstd.h"
#include "nexus_pid_channel.h"
#include "nexus_stc_channel.h"

#include "nexus_simple_stc_channel.h"

#include "nexus_timebase.h"
#include "nexus_pid_channel.h"
#include "nexus_stc_channel.h"
#include "nexus_parser_band.h"
#include "nexus_remux.h"

#include "hdishim_demux.h"

#include "hdiaudio_impl.h"
#include "hdivideo_impl.h"
#include "hdifront_impl.h"

#include "nexus_file.h"
#include "nexus_record.h"
#include "nexus_recpump.h"
#include "shim_ip.h"

#include "nexus_playback.h"
#include "nexus_playpump.h"
#include "shim_ip.h"

#include "nexus_cfg_2.h"
#include "stdio.h"
#include "stdlib.h"

typedef struct tDemuxPidStruct
{
    USHORT    Pid;
    UBYTE    Type;
    USHORT    PidCh;
} tDemuxPidStruct;

#define cMaxPids    32

/* up to 5 transport inputs, but can use 2 parser bands for some input bands */
/* THIS NEEDS TO BE FIXED. WE CAN'T HAVE THIS DEFINE IN THE COMMON CODE */
#define NUMDEMUXDEV            (5)

typedef void (*DEMUX_Callback)(void *context, int param);

typedef struct
{
    NEXUS_PidChannelHandle  videoPidChannel;
    NEXUS_PidChannelHandle  audioPidChannel;
    NEXUS_PidChannelHandle  pcrPidChannel;
    BOOLEAN                 TeletextPidSet;
    NEXUS_StcChannelHandle  stcChannel;
    NEXUS_VideoCodec        videoCodec;
    NEXUS_AudioCodec        audioCodec;

} DEMUX_DemuxStatus;

HDI_STATUS DEMUX_Init(void);

HDI_STATUS DEMUX_GetDemuxStatus(XCONNECTION xconn, DEMUX_DemuxStatus *pStatus);

HDI_STATUS DEMUX_RegisterVideoCallback(DEMUX_Callback callback, void *context, int param);

HDI_STATUS DEMUX_RegisterAudioCallback(DEMUX_Callback callback, void *context, int param);

HDI_STATUS DEMUX_RegisterTeletextCallback(DEMUX_Callback callback, void *context, int param);

HDI_STATUS DEMUX_RegisterDemuxRouteCallback(DEMUX_Callback callback, void *context);

HDI_STATUS DEMUX_RegisterDemuxUnrouteCallback(DEMUX_Callback callback, void *context);

HDI_STATUS DEMUXGetDeviceNo(XCONNECTION xconnection, DEVICE_NO *device_no);

BOOLEAN DEMUXGetAudioPid(XCONNECTION xconnection, USHORT *pCount, tDemuxPidStruct *pDemuxPid);

ULONG DEMUXGetTotalDemuxDeviceNum(void);

/* Get which input band the xconnection is using */
ULONG DEMUXGetCompInputBand(XCONNECTION xconnection);

/* Tell caller if this demux is currently routed */
HDI_STATUS DEMUXIsRouted(DEVICE_NO demux_no);

/* Route the tuner's xpt to the CI device */
HDI_STATUS DEMUXRouteCiSlot(DEVICE_NO tuner);

/* Restore original routing for tuner's xpt */
HDI_STATUS DEMUXUnRouteCiSlot(DEVICE_NO tuner);

BERR_Code DEMUXGetParserBandFromDemux(DEVICE_NO demux_no, ULONG *parser_band);
BERR_Code DEMUXInputBandFromTuner(DEVICE_NO tuner_no, ULONG *input_band);
BERR_Code DEMUXGetTunerFromDemux(DEVICE_NO demux_no, ULONG *tunerNum);

#ifdef NDS_XTV_SUPPORTED
BERR_Code BCMIsVCRPlaybackDemux(DEVICE_NO demux_no, BOOLEAN *pIsVCRPlaybackDemux);
BERR_Code BCMIsVCRRecordDemux(DEVICE_NO demux_no, BOOLEAN *pIsVCRRecordDemux);
BERR_Code BCMSetEcmPid(ESDESC *pPid, USHORT EcmPid);
BERR_Code BCMGetVideoEcmPid(USHORT *pEcmPid);
BERR_Code BCMGetAudioEcmPid(USHORT *pEcmPid);
BERR_Code DEMUXGetDemuxFromXconn(XCONNECTION         Xconn,
                                    DEVICE_NO             *pDemuxNumber,
                                    DEVICE_NO           *pprod_dev,
                                    PRODUCER_DEV_TYPE     *pprod_type,
                                    DEVICE_NO             *pcons_dev,
                                    CONSUMER_DEV_TYPE     *pcons_type);

BERR_Code BCMVCRGetPlaybackDemux(DEVICE_NO *pdemux_no);
#endif


/*
    BELOW ARE ADDED BY AYAPPANC
*/
#if defined(NSK2_NEXUS) || defined(FEATURE_MEDIACAS_SUPPORT)

#define INVALID_PARSER_BAND 0

/* APIs to get Nexus handles to pass to CA process*/
ULONG HDISHIM_GetParserBand(XCONNECTION xconn);
NEXUS_PidChannelHandle HDISHIM_GetPidChannel(XCONNECTION xconn,USHORT es_pid,UBYTE hdi_es_type);
#endif //

#define MAX_FE_SUPPORTED            64
#define MAX_DECODERS_SUPPORTED      64

#define MIN_PID_VALUE               (0x0010)     /* MPEG4, MPEG2 */
#define MAX_PID_VALUE               (0x1FFE)     /* MPEG4, MPEG2 */
#define MIN_AUDIO_VIDEO_PID_VALUE   (0x0020)
#define MAX_AUDIO_VIDEO_PID_VALUE   (0x1FFE)
#define NULL_PID_VALUE              (0x1FFF)
#define MIN_TT_PID_VALUE            (0x0020)
#define MAX_PIDLIST_NUM             (16)         /* Maximum pids per demux */

#define DEMUX_NUM_OF_SUPPORTED_SECTION_FILTERS    32

#define MAX_NO_OF_PID_CHANNEL_PER_DEMUX         32
#define MAX_NO_OF_XCONN                         16
#define NEXUS_NO_OF_DATA_FILTERS_IN_DEMUX       5

typedef struct
{
    DEMUX_Callback  callback;
    void            *context;
    int             param;

} DEMUX_Cb;

typedef enum _x_conn_type
{
        XCONN_TYPE_UNKNOWN          = 0
    ,   XCONN_TYPE_LIVE             = 1
    ,   XCONN_TYPE_RECORD           = 2
    ,   XCONN_TYPE_PLAYBACK         = 3
    ,   XCONN_TYPE_NULL_CONSUMER    = 4

}XCONN_TYPE;

#include "hdisectn_impl.h"

typedef struct _demux_xcon
{
    BOOLEAN             in_use;

    DEVICE_NO           cons_dev;       /* output device no */
    CONSUMER_DEV_TYPE   cons_type;      /* output device type */

    DEVICE_NO           dmx_no;
    unsigned int        xconn_no;
    unsigned int        xconn_type;

} xconn_info;

#define  MAX_FILE_NAME_SIZE  256

typedef enum _record_state
{
        RECORD_STATE_UNKNOWN        = 0x00
    ,   RECORD_STATE_FILE_OPENED    = (0x01 << 0)
    ,   RECORD_STATE_PID_CONFIGURED = (0x01 << 1)
    ,   RECORD_STATE_STARTED        = (0x01 << 2)
    ,   RECORD_STATE_STOPPED        = (0x01 << 3)
    ,   RECORD_STATE_CLOSED         = (0x01 << 4)

}RECORD_STATE;

typedef enum _playback_state
{
        PLAYBACK_STATE_UNKNOWN          = 0x00
    ,   PLAYBACK_STATE_FILE_OPENED      = (0x01 << 0)
    ,   PLAYBACK_STATE_PID_CONFIGURED   = (0x01 << 1)
    ,   PLAYBACK_STATE_STARTED          = (0x01 << 2)
    ,   PLAYBACK_STATE_PAUSED           = (0x01 << 3)
    ,   PLAYBACK_STATE_STOPPED          = (0x01 << 4)
    ,   PLAYBACK_STATE_CLOSED           = (0x01 << 5)

}PLAYBACK_STATE;


typedef struct _record_info
{
    BOOLEAN                 in_use;
    unsigned int            xconn_no;
    unsigned int            record_state;
    FILE_OPEN_MODE          open_mode;
	unsigned char           pmt_name[MAX_FILE_NAME_SIZE + 1];
    unsigned char           file_name[MAX_FILE_NAME_SIZE + 1];
    unsigned char           index_name[MAX_FILE_NAME_SIZE + 1];
    void                    *record_handle;
    void                    *file_handle;
    void                    *recpump_handle;
    uint64_t                start_offset;
    unsigned int            time_stamp;
} record_info;

typedef struct _playback_info
{
    BOOLEAN                 in_use;
    unsigned int            xconn_no;
    unsigned int            playback_state;
    FILE_OPEN_MODE          open_mode;
	unsigned char           pmt_name[MAX_FILE_NAME_SIZE + 1];
    unsigned char           file_name[MAX_FILE_NAME_SIZE + 1];
    unsigned char           index_name[MAX_FILE_NAME_SIZE + 1];
    void                    *file_handle;

    LONG                    offset;
    OFFSET_TYPE             offset_type;

} playback_info;

/* Define a media connection */
typedef struct _media_pipe
{
    struct _media_pipe      *next;
    BOOLEAN                 is_configured;

    unsigned int            demux_group_no;
    DEVICE_NO               demux_dev;          /* Which Device - parserband_number     */
    DEMUX_CAPABILITY        cap;                /* Each demux has a set of capabilities */

    DEVICE_NO               prod_dev;
    PRODUCER_DEV_TYPE       prod_type;

    void                    *h_inputband;       /* front end handle */
    void                    *h_parserband;      /* demux handle     */

    void                    *playpump_handle;
    void                    *playback_handle;

    int                     xconn_cnt;

    unsigned int            max_pidchannels;
    unsigned int            pidchannel_cnt;

    unsigned int            max_psi_filters;
    unsigned int            psi_filtr_cnt;

    unsigned int            max_data_filters;
    unsigned int            data_filtr_cnt;

    BOOLEAN                 bPcrRecovery;

    NEXUS_StcChannelMode            stcChannelmode;
    NEXUS_SimpleStcChannelHandle    stcChannel;

} media_pipe;

typedef struct
{
    unsigned int        header;

    unsigned int        no_of_dat_filtr;
    unsigned int        no_of_psi_filtr;

    Mutex_t             *pipe_mutex;
    unsigned int        no_of_demux;
    media_pipe          *pst_demux_list;

    DEMUX_Cb             videoCallback;
    DEMUX_Cb             audioCallback;
    DEMUX_Cb             teletextCallback;
    DEMUX_Cb             demuxRouteCallback;
    DEMUX_Cb             demuxUnrouteCallback;

    unsigned int        footer;

} DEMUX_Context;

#define INVALID_DEVICE        (0xFFFFFFFF)

/* maximum length of the section filter configuration that can be set */
#define DEMUX_SECT_FILTER_CONFIG_LENGTH          12

/* If this flag is set then the filter would stop filtering after one section has been matched */
#define DEMUX_SECT_FILTER_CW_ONE_SHOT            0x01

/* Flag is set for tables where CRC fields are available, so that driver performs the CRC validation */
#define DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED     0x02

/* Flag is set if CORE requires the CRC failure notification */
#define DEMUX_SECT_FILTER_CW_IS_CRC_FAILURE_NOTIFY_REQUIRED  0x04

#endif /* #ifndef _HDI_DEMUX_IMPLEMENTATION_ */

