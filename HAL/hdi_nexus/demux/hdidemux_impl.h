#ifndef _HDI_DEMUX_IMPLEMENTATION_
#define _HDI_DEMUX_IMPLEMENTATION_

#include "type.h" 		/* DEVICE_NO */
#include "hditype.h"
#include "xtvtypes.h"	/* XCONNECTION */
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

#include "hdiaudio_impl.h"
#include "hdivideo_impl.h"
#include "hdistill_impl.h"
#include "hdifront_impl.h"

#ifdef ENABLE_NEXUS_DRIVER
#include "nexus_cfg.h"
#else
#Need the config file to compile hdi_nexus nexus_config.c/.h
#endif

typedef struct tDemuxPidStruct
{
	USHORT	Pid;
	UBYTE	Type;
	USHORT	PidCh;
} tDemuxPidStruct;

#define cMaxPids	32

/* up to 5 transport inputs, but can use 2 parser bands for some input bands */
/* THIS NEEDS TO BE FIXED. WE CAN'T HAVE THIS DEFINE IN THE COMMON CODE */
#define NUMDEMUXDEV			(5)

typedef void (*DEMUX_Callback)(void *context, int param);

typedef struct
{
	NEXUS_PidChannelHandle 	videoPidChannel;
	NEXUS_PidChannelHandle 	audioPidChannel;
	NEXUS_PidChannelHandle	pcrPidChannel;
	BOOLEAN					TeletextPidSet;
	NEXUS_StcChannelHandle 	stcChannel;
	NEXUS_VideoCodec 		videoCodec;
	NEXUS_AudioCodec 		audioCodec;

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

/* Get which parser band the xconnection is using */
ULONG DemuxGetCompBand(XCONNECTION xconnection);

/* Get which input band the xconnection is using */
ULONG DEMUXGetCompInputBand(XCONNECTION xconnection);

/* Get the XCONNECTION associated with a demux device */
HDI_STATUS DemuxGetXconn(DEVICE_NO demux_no, XCONNECTION *xconn);

/* Get the number of supported demux devices */
ULONG DemuxGetNumDevices(void);

/* Get the max number of data & section filters */
HDI_STATUS DemuxGetMaxFilters(DEVICE_NO demux_no, UBYTE * pNumDataFilters, UBYTE * pNumSectFilters);

/* Tell caller if this demux is currently routed */
HDI_STATUS DEMUXIsRouted(DEVICE_NO demux_no);

/* Route the tuner's xpt to the CI device */
HDI_STATUS DEMUXRouteCiSlot(DEVICE_NO tuner);

/* Restore original routing for tuner's xpt */
HDI_STATUS DEMUXUnRouteCiSlot(DEVICE_NO tuner);

BERR_Code DEMUXGetParserBandFromDemux(DEVICE_NO demux_no, ULONG *parser_band);
BERR_Code DEMUXInputBandFromTuner(DEVICE_NO tuner_no, ULONG *input_band);
BERR_Code DEMUXGetTunerFromDemux(DEVICE_NO demux_no, ULONG *tunerNum);
BERR_Code DEMUXGetIcamBandFromDemux(DEVICE_NO demux_no, ULONG *icam_band);

#ifdef NDS_XTV_SUPPORTED
BERR_Code BCMIsVCRPlaybackDemux(DEVICE_NO demux_no, BOOLEAN *pIsVCRPlaybackDemux);
BERR_Code BCMIsVCRRecordDemux(DEVICE_NO demux_no, BOOLEAN *pIsVCRRecordDemux);
BERR_Code BCMSetEcmPid(ESDESC *pPid, USHORT EcmPid);
BERR_Code BCMGetVideoEcmPid(USHORT *pEcmPid);
BERR_Code BCMGetAudioEcmPid(USHORT *pEcmPid);
BERR_Code DEMUXGetDemuxFromXconn(XCONNECTION 		Xconn,
									DEVICE_NO 			*pDemuxNumber,
									DEVICE_NO       	*pprod_dev,
									PRODUCER_DEV_TYPE 	*pprod_type,
									DEVICE_NO         	*pcons_dev,
									CONSUMER_DEV_TYPE 	*pcons_type);

BERR_Code BCMVCRGetPlaybackDemux(DEVICE_NO *pdemux_no);
#endif


/*
	BELOW ARE ADDED BY AYAPPANC
*/
#if defined (NSK2_NEXUS) || (FEATURE_MEDIACAS_SUPPORT)

#define INVALID_PARSER_BAND 0

/* APIs to get Nexus handles to pass to CA process*/
ULONG HDISHIM_GetParserBand(XCONNECTION xconn);
NEXUS_PidChannelHandle HDISHIM_GetPidChannel(XCONNECTION xconn,USHORT es_pid,UBYTE hdi_es_type);

#endif


#define MAX_FE_SUPPORTED            64
#define MAX_DECODERS_SUPPORTED      64

/****************************************************************************
    Defines and Constants
****************************************************************************/
#define MIN_PID_VALUE           	(0x0010) 	/* MPEG4, MPEG2 */
#define MAX_PID_VALUE           	(0x1FFE) 	/* MPEG4, MPEG2 */
#define MIN_AUDIO_VIDEO_PID_VALUE	(0x0020)
#define MAX_AUDIO_VIDEO_PID_VALUE	(0x1FFE)
#define NULL_PID_VALUE          	(0x1FFF)
#define MIN_TT_PID_VALUE        	(0x0020)
#define MAX_PIDLIST_NUM 			(16) 		/* Maximum pids per demux */

/****************************************************************************
	Transport Configuration
****************************************************************************/
#define DEMUX_NUM_OF_DEVICES    				5
#define DEMUX_NUM_OF_SUPPORTED_DATA_FILTERS		4
#define DEMUX_NUM_OF_SUPPORTED_SECTION_FILTERS	32

typedef struct
{
    DEMUX_Callback	callback;
    void 			*context;
    int 			param;
} DEMUX_Cb;

/* Define a demux connection */
typedef struct
{
	const DemuxConnectionConfig 	*pDemuxConnectionConfig;
    XCONNECTION       				xconn;           /* Identifying tag */
    DEVICE_NO         				demux_dev;       /* Which Device */
    DEVICE_NO         				prod_dev;        /* Input */
    PRODUCER_DEV_TYPE 				prod_type;
    DEVICE_NO         				cons_dev;        /* Output */
    CONSUMER_DEV_TYPE 				cons_type;
    DEMUX_CAPABILITY				cap;				/* Each demux has a set of capabilities */

    /* A live-only demux has at most 1 audio, 1 video & 1 pcr pid */
    ESDESC 							audioPid;
    NEXUS_PidChannelHandle			audioPidChannel;
    ESDESC 							videoPid;
    NEXUS_PidChannelHandle 			videoPidChannel;
    ESDESC 							pcrPid;
    NEXUS_PidChannelHandle 			pcrPidChannel;
    ESDESC 							teletextPid;
 	BOOLEAN							TeletextPidSet;
	NEXUS_SimpleStcChannelHandle	stcChannel;

    /* Each connection has a list of PIDs associated with it */
    ESDESC 			pid_list[MAX_PIDLIST_NUM];
    ULONG           no_comp;

    /* Used only when in an XTV environment */
    uint32_t        PidCh[MAX_PIDLIST_NUM];

    /* Keep track of whether or not PCR recovery has been enabled */
    BOOLEAN 		bPcrRecovery;

    BOOLEAN 		bIsRouted;
    BOOLEAN 		bIsClosed; /* demux is closed, but may still have filters */

    /* Chip configuration associated with this device */
    ULONG   		uParserBand;
    ULONG   		uInputBand;
    ULONG   		uIcamBand;

    /* Handle DVB-CI routing */
    BOOLEAN 		bCiRouted;
    ULONG   		uOrgInputBand;
} DemuxConnection;

/* DVB-CI path	uInputBand -> uAllpassParserband -> remux1 -> CAM -> uPpktInputband -> uPaserband */
typedef struct
{
	NEXUS_RemuxHandle 		hRemux;
	NEXUS_PidChannelHandle 	hAllpassPidchannel;
	ULONG					uAllpassParserband;		/*Paserband number to feed data to remux1*/
	ULONG					uPpktInputband;		/*Inputband number to be feed from Cam output*/

}DemuxRemuxCfg;

/****************************************************************************
    Component Context
****************************************************************************/
typedef struct
{
	const DemuxConfig	*pDemuxConfig;
    DemuxConnection   	astDemux[DEMUX_NUM_OF_DEVICES];
    DemuxRemuxCfg		remuxCfg;
    DEMUX_Cb 			videoCallback;
    DEMUX_Cb 			audioCallback;
    DEMUX_Cb 			teletextCallback;
    DEMUX_Cb 			demuxRouteCallback;
    DEMUX_Cb 			demuxUnrouteCallback;

} DEMUX_Context;

typedef struct demux_capability_ex
{
    ULONG		capability;               			/* Demux Capabilities */
    UBYTE 		num_data_filters;         			/* num Data filters to core */
    UBYTE 		num_section_filters;      			/* num section filters to core*/
    DEVICE_NO   rf_frontends[MAX_FE_SUPPORTED];
    DEVICE_NO   memory_frontends[MAX_FE_SUPPORTED];
    DEVICE_NO   ip_frontends[MAX_FE_SUPPORTED];		/* List of FE devices can be connected to the demux,
												       INVALID_DEVICE_NUMBER should be added in the end of
												       device list */
    DEVICE_NO   decoders[MAX_DECODERS_SUPPORTED];	/* List of Decoder devices can be connected to the
													    demux, INVALID_DEVICE_NUMBER should be added in the end
													    of device list */
} DEMUX_CAPABILITY_EX;

/* Demux Info */
typedef struct demux_info
{
    DEVICE_NO     		demux_no;      /* demux number */
    DEMUX_CAPABILITY_EX *capabilties_ex;

} DemuxInfo;

/* Demux Group structure */
typedef struct _demux_group_capabilities
{
    USHORT     num_section_filters;      	/* Number of section filters supported in the demux group */
    USHORT     num_demuxes;              	/* Number of demuxes supported in the demux group */
    DemuxInfo  *demux_info;           		/* list of Caps/Info of demuxes supported for this Demux group */

}DEMUX_GROUP_CAPABILITIES;

#define INVALID_DEVICE		(0xFFFFFFFF)

/* maximum length of the section filter configuration that can be set */
#define DEMUX_SECT_FILTER_CONFIG_LENGTH          12

/* If this flag is set then the filter would stop filtering after one section has been matched */
#define DEMUX_SECT_FILTER_CW_ONE_SHOT            0x01

/* Flag is set for tables where CRC fields are available, so that driver performs the CRC validation */
#define DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED     0x02

/* Flag is set if CORE requires the CRC failure notification */
#define DEMUX_SECT_FILTER_CW_IS_CRC_FAILURE_NOTIFY_REQUIRED  0x04

typedef struct
{
/*  each bits of control_word shall have a meaning as defined in DEMUX_SECT_FILTER_CW_*** */
	ULONG  control_word;

/* Array of bytes that the section shall match when qualified with the mask */
/* Select positive (mode bit = 0) or negative (mode bit =1) filtering. Each bits of this array relates to the bit in the same position in the value array.
Note:- In the CDI drivers, the mode bits are unused after first 8 values and positive filtering is selected by default  */
	UBYTE   value[DEMUX_SECT_FILTER_CONFIG_LENGTH];
	UBYTE   mode [DEMUX_SECT_FILTER_CONFIG_LENGTH];

/* The qualifying mask, which defines, which bits to filter on, has to match the section being filtered. Each bit of this array relates to the bit in the same position in the value array */
    UBYTE   mask [DEMUX_SECT_FILTER_CONFIG_LENGTH];

/* the pid corresponding to the section filter */
    USHORT   pid;
}SECTION_FILTER_PARAMS;

#endif /* #ifndef _HDI_DEMUX_IMPLEMENTATION_ */

