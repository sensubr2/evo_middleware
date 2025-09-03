/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_dmx_main.c
*  Author              :  Babu Shanmugam
*  Originated          :  01/09/2008
*
*  Description         :  Demux code
*
*******************************************************************************/
/*
CQ=>ULive00621527: SHIM 2.0: Feature diversity changes to be implemented in main stream
CQ=>ULive00621500: SHIM 2.0: IP Front End changes - Version 1.12
CQ=>ULive00652892: Drivers/CORE not supporting the number of tschannels reported through capabilities - Version 1.17
CQ=>ULive00654614: Live black screen issue - Version 1.18
CQ=>ULive00659803: Delay in audio language change in playback - Version 1.20
CQ=>ULive00666659: Invalid invoking of the Disable PCR api sfrom the upper layers - Version 1.23
CQ=>ULive00677406: CDI Proxy support for notifying a client when other client  performs an interested ioctl operation - Version 1.28
CQ=>ULive00670965: Video freeze observed while performing RB Playback & playback of recorded content crashes - Version 1.29
CQ=>ULive00665799: Feature Diversity in PES- Version 1.29
CQ=>ULive00680153: Teletext Stop Start Handling not proper - Version 1.31
CQ=>ULive00680531: Audio is getting mute on Radio service after a playback - Version 1.35
CQ=>ULive00476450: Shim has to use cdi proxy for polling on audio and video decoders - Version 1.35
CQ=>ULive00678089: STB does not receive ANY EMMs in Standby - Version 1.36
CQ=> ULive00691076 - Clock primed event handling based on the configuration v1.36
CQ=> ULive00692978 - Demux code error handling v1.37
CQ=>ULive00694022 : DEMUX_ATTACH_SOURCE fails because of improper length of the source device v1.37
CQ=>ULive00652912: Sometimes Review buffer doesnot split at all, when we pause the Live channel. v1.38
CQ=>ULive00695875: No AV after bootup and standby out. v1.38
CQ=>ULive00752616 - Demux ICAM allocation not freed on failure of Demuxroute v1.42
CQ=>ULive00758846 - Audio/ video Loss during continuous fast channel zaps  - v1.44
CQ=>ULive00770518 - [GET HD ZAP] Image gets killed on DU update popup on reboot - v1.52
CQ=>ULive00767817 - Oslo - DVB subtitle are not displayed on selecting it from Language banner if service has DVB and EBU subtitles - v1.53
CQ=>ULive00776707 - CLONE of 776397: During 2 SR if the STB is rebooted, the AV is not available after resolving the live tuner conflict-v1.55
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00785566 - [SHIM 2.0] Increase the maximum size for PES buffer and validate CRC required in section filter v1.60
CQ=>ULive00795607 - PVR/DVRLite changes on shim 2.0 for ST v1.72
CQ=>ULive00857488 - Compilation warnings are observed in SHIM v1.72
CQ=>ULive00857488 - Compilation warnings are observed in SHIM v1.73
CQ=>ULive00854091 - [Customer] No Audio is heard for few BAT radio services like Number one, Show Radya, Radyo 5 v1.75
CQ=>ULive00782570 - No video observed while switching from playback to blocked radio service and then back to playback service v1.75
CQ=>ULive00863867 - Compatibility of SHIM code for both Little and big endian - v1.76
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00882638=>Box crashes on continuous channel zap. v1.87
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89
CQ=>ULive00797577- CLONE of 770887: Dual mode (cable and ATSC Terrestrial) tuner Implementation v1.90
CQ=>ULive00879890 - CDI Issue 15 updates in SHIM 2.0 - v1.91
CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95
CQ=>ULive00970911 - ABR Chunk loss error handling v2.06
CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10
CQ=>ULive00996120 - On Pause/playback of HTTP video, Video frames are forwarded till the duration AV was paused.- v2.24
CQ=>ULive01115741 - SHIM Configuration for selecting the audio/video decoders as source for clock sync in case of invalid/no PCR pid v2.32
CQ=>ULive00998993 - NonTS playback not working v2.34
CQ=>ULive00998462 - SHIM changes for NSK2.0 support - v2.38
CQ=>ULive01137027 - remove misleading loglevels v2.45
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive01253403 - SHIM2.0 initial changes to support nSR - v2.60
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01150507 - Configuration of PCR Mode to be avoided incase of IP VOD Playback[SCTV VOD solution] v2.76
CQ=>ULive01148353-CLONE of 1142430: [IN] Unable to playback any content after removing and re-inserting the Ethernet cable during the  ... v2.79
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01294022 - Xdebug support of Open, Close and IOCTL for SHIM subcomponents - vCI_230
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01287715 - [OSLO] Video freezes for a moment while changing the audio format for asset playback. - CQ used to checkin to main ULive01300518 - CI_245
CQ=>ULive01302342 - SHIM2.0 changes to avoid ICAM allocation for NULL xconn incase of Non-NSK2.0 projects - vCI_247
CQ=>ULive01300457 - [Astro_DMT5_SATPVR] Observed audio loss on doing live pause & catch up to live on red button service. - VCI_250
CQ=>ULive01468700 - Reporting total Section filters in a demux group to CORE through new API - vCI_262
CQ=>ULive01289435 - CORESetDemuxesXt() return value should be handled CI_283
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01483169 - [OTT CA] AV freeze is observed when changing the Audio Language from Finnish to English (Service 12) - CI_285
CQ=>ULive01278472 - Supporting new encoding formats for nonts playback vCI_291
New HDISHIM_ API added, CQ=>ULive01492515 - Box crashes on 2-SR in specific scenario on Memory FE boxes - CI_293
CQ=>ULive01493858 - Adding debug statements to improve the readability v3.65_CI_298
CQ=>ULive01497154 - Added new API to control all the segments of LED digits. vCI_306
CQ=>ULive01476542 - SHIM2.0 changes to support OTT VOD Playback - CI_314
CQ=>ULive01712511 - Debug statement Correction - CI_319
CQ=>ULive01713977 - [IN] STB gets stuck after selecting Play option for the second time in the client box. CI_320
CQ=>ULive01491540-issue 19 changes on clockSync device  CI_332
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
CQ=>ULive01486621 - SHIM_2.0 changes to support Ntuners CI_347
CQ=>ULive01735634 - CLONE of 1734810: CLONE of 1506317: [HTTP Streaming] Initially only audio is heard for few mins but no video seen - CI_360
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01491540 - issue 19 changes on demux PES injection for nonTS phase-2 CI_377
Fix for compilation issue - used CQ ULive01745809 - CI_379
CQ=> ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=>ULive01486621-Initial changes to support for NSR support CI_403,CI_404
CQ=>ULive01918827 -  using this CQ to rectify the format specifier
CQ=> ULive01916756- Live streaming support for both Gateway server STB and IP Client STB CI_408
CQ=>ULive01921547 - using CQ to fix the issue of assigning the capability of demux group capability
Warning Removal - CI_420
CQ=>ULive01932505 - Changes required to call PrepareItem with License Identifier for Smooth Streaming case - CI_425
CQ=> ULive01738313 - Watermarking feature support - CI_0427
CQ=>ULive01936623 Recording doesnt happen while demux sharing happens
CQ=>ULive01919063 - Changes for nSR feature for cable and terrestrial CI_437
CQ=>ULive01942233 - Changes to Attach the audio decoder to clocksync while setting the Audio PID - CI_438
CQ=> ULive01943783 - Resolve the SHIM warnings - CI_442
CQ=>ULive01925091 - Live streaming MS interface updates CI_454
CQ=>ULive02078385 - Handling MDI_ERROR for transcoding playback CI_461
CQ=>ULive02084122 - Fixing the issues found for  tuner and demux caps refactoring CI_469
CQ=>ULive02091254 - CLONE of 2091238: [SHIM]: EIT data is not getting acquired on Viasat IPMulticast when ported to StPalma platform CI_472
CQ=>ULive02061761 - Reporting Proper section fitlers in a demux group to core
CQ=>ULive02210192 - Genie Tool Support: For HDMI CI_481 . For this file added an error statement inside DemuxInit for DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS check.
CQ=>ULive02208141 - US5284-Playback implementation for DRM to Disk live streaming CI_486
CQ=>ULive02219895 - Depracation of few API's to support changes for nSR CI_490,CI_491,CI_492
CQ=>ULive02225595 - Re initializing a variable value in order to avoid a function call with previous value set. CI_495
CQ=>ULive02225595 - Using this CQ to fix temporarily a demuxInit failure due to support for issue 20 drivers. These changes are to be removed once DRIVER has fixed the issue
CQ=>ULive02231759 - Storing the number of section filters available in the demux group which can be used later while allocation - CI _ 497
CQ=>ULive02232440- Streaming dos not start while play back is in progress in STB CI_498
CQ=>ULive02224691 - CDI Issue21 changes for Demux and Surface  CI_506
CQ=>ULive02244584 - Changes for assigning device number for nSR. CI_508
CQ=>ULive02248564 - Using 4th memory front end fails in demux route CI_513
CQ=>ULive02232437 - Adding a project config to define the number of section filters CI_514
CQ=>ULive02249913 - HEVC decoding support and Issue 21 Ammendment 1 for videodecoder changes from SHIM CI_519
CQ=>ULive02224691 - CDI Issue21 changes for Demux and Surface CI_520
CQ=>ULive02325415 - To pass the correct device number to get dummy xconnection for PDT_DTTVFRONTEND CI_526
CQ=>ULive02331417 - Logical device number updation for nSR changes for USB Tuner CI_528
CQ=>ULive02344101 - [Sprint-7]IP mode is not working
CQ=>ULive02350009 - Adding support for EIT Canning in all components  CI_548
CQ=>Ulive02387274 - No sound on DTT services [5/10] CI_577
CQ=>ULive02399860 - Deprecated IOCTL DEMUX_TSCHANNEL_GET_CAPS being called under DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS
CQ=>ULive02393952 - [ST-418] On latest CDI Issue DEMUX_TSCHANNEL_GET_CAPS is not supported, but MW is still calling this IOCTL. // Complete fix for the above.
*/



#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <string.h>
#include <pthread.h>
#include <poll.h>
#include <errno.h>
#include <sys/select.h>
#include <stdarg.h>
#include <sys/mman.h>

#include "xtvtypes_new_xi64.h"
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "ucos.h"
#include "hdicore.h" /* driver sync sem */
#include "common.h"
#include "demuxcommon.h"
#include "demuxcontrol.h"
#include "demuxtschannel.h"
#include "demuxelementaryfilter.h"
#include "demuxremux.h"
#include "clocksync.h"
#include "shim_decoder.h"
#include "shim_audiodecoder.h"
#include "hdishim_demux.h"
#include "demuxchunkinput.h"
#include "hx_vcr.h"
#include "ms.h"
#include "shim_ip.h"
#include "shim_mswrapper.h"
#include "shim_dmx_common.h"
#include "hdiusrio.h"
#include "hdishim_common.h"
#include "shim_fe_inc.h"
#include "shim_dmx_priv.h"
#include "shim_dmx_interface.h"
#include "shim_clocksync.h"
#include "shim_debug.h"
#include "shim_terrestrial_fe_inc.h"
#include "hdishim_transcoder.h"
#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT
#include "apitype.h"
#include "shim_eit_canning.h"
#define INVALID_SF_ACQUISTION_TAG           (0xFFFFFFFF)

extern volatile UBYTE section_acquisition_index[MAX_REQUEST_CANCEL_ACQUISITION];
extern volatile USHORT section_event_qualifier[MAX_REQUEST_CANCEL_ACQUISITION];
extern OS_EVENT *eit_canning_sem;


#endif
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /*ENABLE_LP64_SUPPORT */
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
#include "systemconfig.h"
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

/* es filter buffer assigned to video 1 MB */
#ifndef VIDEO_ES_FILTER_BUFFER_SIZE
#define VIDEO_ES_FILTER_BUFFER_SIZE     1048576
#endif /* VIDEO_ES_FILTER_BUFFER_SIZE */

/* es filter buffer assigned to audio 160 KB */
#ifndef AUDIO_ES_FILTER_BUFFER_SIZE
#define AUDIO_ES_FILTER_BUFFER_SIZE     163840
#endif /* AUDIO_ES_FILTER_BUFFER_SIZE */

#ifdef FEATURE_SWESP
/* Virtual demux count should be same as how many active substitution xconnection. Each substitution xcon will use separate virtual demux */
#define DAI_VIRTUAL_DEMUX_COUNT            2 /* Virtual demux count used for substitution xcon */
#endif /* FEATURE_SWESP */

#define SHIM_INVALID_ICAM_DEVICE_GROUP_ID (0xFF)

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
/* SHIM is responsible to set the buffer size to driver and DAI MPL is resposible to mmap/unmap the driver buffer
 * and share buffer params to dai-sdk-core. So ensure both SHIM and MPL using same buffer params.
 * Buffer size should be MPEG TS packet size 188 bytes multiple.

 * Below buffer size values are common for all SWTSP enabled platform. */
#define SHIM_DAI_SDK_TUNER_DEMUXOUT_BUFFER_SIZE     (2068000) /* Bytes */

#define SHIM_DAI_SDK_DECODER_DEMUXIN_BUFFER_SIZE    (1128000) /* Bytes */

#define SHIM_DAI_SDK_DEMUXOUT_BUFFER_HIGH_THRESHOLD (50) /* percentage */

#define SHIM_DAI_SDK_DAI_CONFIG_FILENAME           "dai.cfg"
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
#define IS_HTTP_NONTS_PLAYBACK_TYPE(TYPE,SUB_TYPE)       ((TYPE == PDT_MEMORYFRONTEND) \
                                                                && (SUB_TYPE ==  PRODUCER_DEV_SUB_TYPE_NONTS \
                                                                    || SUB_TYPE ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE ))

static HDI_STATUS dashSuspendMSAudioOnVideoPidUpdate(int cons_dev_no, XCONNECTION xconnection, PRODUCER_DEV_SUB_TYPE prod_sub_type);
static HDI_STATUS dashResumeMSAudioOnVideoPidUpdate(int cons_dev_no, XCONNECTION xconnection, PRODUCER_DEV_SUB_TYPE prod_sub_type);
#endif


int dmx_proc_entry_init(void);

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(DEMUX_SHIM)
XDEBUG_DEFINE_FILE("shim_dmx_main.c", DEMUX_SHIM)
static const char *shim_ver = "DEMUX_SHIM 2.0";
SHIM_XDebugLog(demux,DEMUX_SHIM)
#endif

SHIM_DMX_GROUP  shim_vdmx[MAX_NUM_DEMUX_GROUPS];
XCONNECTION xconnection_playback;
ULONG current_position;
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern TYPE_MAP typeMap[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
#else
extern SHIM_RF_FRONTEND gTunerInfo[];
#endif
DEVICE_NO gttxt_deviceno = SHIM_INVALID_TTXT_DEVICE_NO;/*Teletext device number passed from upper layer should be stored here*/
extern SHIM_AUDIO_DECODER gAudioDecoder[MAX_NO_AUDIO_DECODER];

/* to hold the details of device & filter details for TTML Subtitle Data */
static SHIM_DMX_ESFILTER_MW_INFO *ttml_mw_info = NULL;
OS_EVENT *ttmlSem;
bool is_ttml_disabled = true;
OS_EVENT *ttmlDisableSem;
static void HDISHIM_TTML_SUBTITLE_Set_Disable_Status(bool is_disabled);
static USHORT pseudo_pid;

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
/* playback demux device is reserved for live from rb playback in shim.  This will be used by SHIM internally for SWTSP playback chain
 * CORE won't allocate this device for any connection
 */
static DEVICE_NO  f_reserved_vdemux_for_live_via_swtsp = -1;
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
SHIM_DAI_SDK_SWTSP_PARAM f_swtsp_param = { 0 };
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#ifdef FEATURE_DAI_SDK
typedef struct _SHIM_DAI_SDK_CONFIG_PARAM
{
    uint32_t clock_user_jitter_in_ms;           /* PCR clock user jitter in ms */
    bool     is_config_descrambler_in_pb_chain; /* whether configure the descrambler in playback chain or record chain */
    SHIM_CLOCKSYNC_SOURCE clocksync_source;     /* selected clocksync source for the DAI service  */
    bool     is_avoid_dolby_plus_config;        /* whether configure the dolby plus audio support or not */
    bool     dynamic_baseline_enabled;
}SHIM_DAI_SDK_CONFIG_PARAM;

SHIM_DAI_SDK_CONFIG_PARAM f_dai_config_param = {0};
#endif/* FEATURE_DAI_SDK */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
static bool SHIM_IsPidConfigureToRecordChainOfSWTSP (UBYTE pid_type);
static HDI_STATUS SHIMDemuxRouteLiveViaSwtsp (DEVICE_NO vdemux_id,
                                              XCONNECTION xconnection);
static HDI_STATUS SHIMDemuxUnrouteLiveViaSwtsp (DEVICE_NO play_demux_device,
                                                DEVICE_NO record_demux_device,
                                                XCONNECTION xconnection);
static HDI_STATUS SHIMDmxRouteConfigureSwtsp(DEVICE_NO vdemux_id,
                                             XCONNECTION xconnection);
static  HDI_STATUS SHIM_SwtspGetChunkInputCaps(int chunk_input_dev_fd);
static BOOLEAN SHIM_SWTSP_IsPIDConfiguredInRemux (int tpid,
                                                  HDISHIM_RECORD_TS_CHANNEL_PID_TYPE pid_type);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

/* Convert SHIM HDI Component type to MS Component type */
static SHIM_HDI2MS_COMPONENT GetMSComponentType(UBYTE stream_type);

HDI_STATUS HDISHIM_RequestSectionAcquisitionXtEx
                                (
                                    DEVICE_NO          device_no,
                                    XCONNECTION        xconnection,
                                    SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                    ACQUISITION_PARAMS *acquisition_filter_params_p,
                                    USHORT             event_qualifier,
                                    TAG                request_tag,
                                    TAG                *acquisition_tag_p
                                );
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIM_SetClockSyncFeedBackControl( int clkSourceIndex, intptr_t feedbackControlType,bool bSetNRT);
#else
HDI_STATUS SHIM_SetClockSyncFeedBackControl( int clkSourceIndex, int feedbackControlType,bool bSetNRT);
#endif /*ENABLE_LP64_SUPPORT*/
void SHIM_CopyDemuxControlV2ToV3(DemuxControlCapsV2 *demuxcontrolv2,DemuxControlCapsV3 *demuxcontrolv3);
#if defined(TERRESTRIAL_FRONTEND_SUPPORTED)
extern SHIM_TERRESTRIAL_FE_STATUS gTERRFE[];
#endif

extern HDI_STATUS SHIMAttachAudioDecoderToClocksync(int decoder,int clocksync);

#ifdef SHIM_TRANSCODING_FEATURE
extern SHIM_TRANSCODER_INFO   gTransCodeInfo[MAX_NUM_OF_TRANSCODERS];
extern int  SHIM_GetLogicalDecoderFromXconn(XCONNECTION xconn);
#endif /* SHIM_TRANSCODING_FEATURE */

extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[];

DEMUX_GROUP_CAPABILITIES  *demux_group_caps = NULL;


#ifdef ENABLE_LP64_SUPPORT_HACK_TUNE
#define SHIM_CONFIG_TSCHANNEL_SUPPORT_WORKAROUND
#endif /*ENABLE_LP64_SUPPORT_HACK_TUNE*/

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
bool is_pcr_pid_set = FALSE;
#endif/*SHIM_ENABLE_DAI_SDK_SWESP */

#ifdef DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE
static bool is_ca_enabled_for_subtitle = FALSE;
#endif /* DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE */

/*************************/
/*  FUNCTION PROTOTYPES  */
/*************************/
void        shim_dmx_write_section_fifo(void);
void        shim_dmx_write_pes_fifo(void);
void        SectionTask(void *data);
void        PesDataTask(void *data);
int         H2CAV_GetClockValue(DEVICE_NO decoder,
                                ClockValue *clock_value);

BOOLEAN SHIM_IsPluggableTunerDevice( DEVICE_NO device_num );

HDI_STATUS H2CAV_ConfigureDecoder(DEVICE_NO decoder, UBYTE pidType, int tsMode, USHORT esPid);
HDI_STATUS DemuxInit(void);
HDI_STATUS HDI2MSSetPids(XCONNECTION xconnection,SHIM_HDI2MS_COMPONENT type,uint32_t pid);
extern HDI_STATUS shim_set_remux_tpidfilter(DEVICE_NO device_no,XCONNECTION xconnection, UBYTE no_components, ESDESC *pid_list);
extern HDI_STATUS SHIMSaveAudioESfilterConfig(DEVICE_NO decoder,
                                        int es_filter_fd,
                                        DemuxElementaryfilter demux_elementry_filter);
extern HDI_STATUS dmx_es_filter_get_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS *pcons_run_status);
extern HDI_STATUS dmx_es_filter_set_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status);
extern bool SHIM_IsClockSyncPrimed(DEVICE_NO clkSyncDevice);
extern void SHIM_FreePesFilterBuffer(SHIM_DMX_ESFILTER   *pes_filter);
extern HDI_STATUS SHIMGetVideoDecoderState(DEVICE_NO decoder, VIDEO_STATE *videoDecState);
DEVICE_NO SHIM_GetTypeMapIndex ( PRODUCER_DEV_TYPE prod_type,int prod_device );
HDI_STATUS SHIMDemuxUnrouteXt(DEVICE_NO demux_device,XCONNECTION xconnection);
#ifdef SHIM_TRANSCODING_FEATURE
extern int  SHIM_GetTranscoderNumber(XCONNECTION xconn);
extern HDI_STATUS SHIM_ConfigureVideoEncoder(int transcoder);
extern HDI_STATUS SHIM_ConfigureAudioEncoder (int transcoder);
#endif /* SHIM_TRANSCODING_FEATURE */

int SHIM_GetFreeChunkInputByTschannel( int demux_group, int tschannel_no );

#ifdef IP_FRONTEND_SUPPORTED
extern HDI_STATUS getIPFEConfiguredMode(int dev_no, unsigned long *mode);
#endif
#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
extern void SHIM_UpdateClockSyncParams(DEVICE_NO vdemux_id, uint8_t clockSyncIndex);
HDI_STATUS SHIM_ClockSync_SourceReAttach(uint8_t audioDecoder, uint8_t videoDecoder, uint8_t clkSyncIndex,DEVICE_NO demux_device);
#endif
extern HDI_STATUS SHIMStopAudioXt(DEVICE_NO decoder);
extern HDI_STATUS SHIMGetAudioDecoderState(DEVICE_NO decoder, AUDIO_STATE *audioDecState);
extern HDI_STATUS SHIMStartAudioXt(DEVICE_NO decoder);
extern HDI_STATUS SHIMStopVideoXt (DEVICE_NO decoder, VIDEO_STOP_MODES video_stop_mode);
extern HDI_STATUS SHIMStartVideoXt (DEVICE_NO decoder);
extern XCONNECTION SHIM_GetDummyXconnetion ( PRODUCER_DEV_TYPE devtype,DEVICE_NO prod_device,XCONNECTION xconnection );

#ifndef SHIM_NSK_2_0_SUPPORT
static HDI_STATUS SHIM_AllocateICAMdevice(XCONNECTION xconnection,
                                          PRODUCER_DEV_TYPE prod_type,
                                          DEVICE_NO prod_device,
                                          CONSUMER_DEV_TYPE cons_type,
                                          int dmx_group_no,
                                          SHIM_DMX_TSCHANNEL *tschannel);
#endif /* !SHIM_NSK_2_0_SUPPORT */
HDI_STATUS SHIM_ResetICAMdeviceUserInfo( SHIM_DMX_TSCHANNEL *tschannel, int dmx_group_no );

bool IsPidSet(DEVICE_NO device_no, UBYTE decoder);
int SHIM_ConvertESDToStreamType( ULONG ESDType);

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
#endif /* IP_FRONTEND_SUPPORTED, SHIM_MEMORY_FRONDEND_SUPPORTED */
static HDI_STATUS SHIMDemuxRouteXt(DEVICE_NO demux_device,
                                  XCONNECTION xconnection,
                                  PRODUCER_DEV_TYPE prod_type,
                                  DEVICE_NO prod_device,
                                  CONSUMER_DEV_TYPE cons_type,
                                  DEVICE_NO cons_device);

HDI_STATUS SHIM_ConfigureChunkInput  ( SHIM_DMX_TSCHANNEL  *tschannel,
                                                                            DEVICE_NO vdemux_id,
                                                                            XCONNECTION xconnection,
                                                                            PRODUCER_DEV_TYPE prod_type,
                                                                            DEVICE_NO prod_device,
                                                                            CONSUMER_DEV_TYPE cons_type,
                                                                            DEVICE_NO cons_device );
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
HDI_STATUS SHIM_ConfigureChunkInput_USBCAM  ( SHIM_DMX_TSCHANNEL  *tschannel,
                                                                            DEVICE_NO vdemux_id,
                                                                            XCONNECTION xconnection,
                                                                            PRODUCER_DEV_TYPE prod_type,
                                                                            DEVICE_NO prod_device,
                                                                            CONSUMER_DEV_TYPE cons_type,
                                                                            DEVICE_NO cons_device );
#endif

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
#endif /* IP_FRONTEND_SUPPORTED, SHIM_MEMORY_FRONDEND_SUPPORTED */

#ifdef PVR_SUPPORTED
extern HDI_STATUS shim_remux_release(int tschannel_no, int dmx_group_no );
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
extern HDI_STATUS shim_dai_swtsp_remove_remux_tpid (DEVICE_NO device_no, uint32_t tpid);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */
#endif

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
DEVICE_NO SHIM_GetReservedDemuxForLiveViaSWTSP(void);
int SHIM_GetFDByDeviceType (MDM_DEVICE_TYPE device_type, int *p_dev_fd, uint8_t **p_device_mmap_buff);
HDI_STATUS SHIM_ConfigureTunerDmxOut (void);
HDI_STATUS SHIM_ConfigureDecoderDmxIn (void);
HDI_STATUS SHIM_RemuxRemoveConfiguredTpid (void);
bool SHIM_SwtspGetConfigDescramblerInPlaybackChain (void);
bool SHIM_SwtspIsDolbyAudioDecodingSupported (void);
HDI_STATUS SHIM_DAIRoutePlaybackChain (XCONNECTION xconnection,
                                       uint32_t *p_chunk_ip_max_queue_size,
                                       uint32_t *p_chunk_ip_alignment,
                                       uint32_t *p_chunk_ip_max_buffer_size);
HDI_STATUS SHIM_DAIUnRoutePlaybackChain (XCONNECTION xconnection);
bool SHIM_SWTSP_IsAvoidDolbyPlusSupport ( void );
bool SHIM_SWTSP_IsBaselineSwitchEnabled (void);

static HDI_STATUS HDISHIM_SWTSP_ReconfigurePCRBaseLine (int dmx_group_no,
                                                        SHIM_DMX_TSCHANNEL *tschannel,
                                                        XCONNECTION xconnection,
                                                        USHORT es_pid,
                                                        int cons_dev_no,
                                                        uint32_t jittermode,
                                                        BOOLEAN UserJitter);

static HDI_STATUS HDISHIM_SWTSP_StopClockFilter (int dmx_group_no,
                                                 SHIM_DMX_TSCHANNEL  *tschannel);

static bool SHIM_SWTSP_IsDolbyAudioType (UBYTE audio_type);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#ifdef FEATURE_DAI_SDK
static bool SHIM_IsAttachAudioDecoderAsClockSource (XCONNECTION xconnection,
                                                    USHORT es_pid);

void SHIM_DaiSdkSetDeviceConfigParams(uint32_t clock_user_jitter_in_ms ,
                                      bool is_config_descrambler_in_pb_chain,
                                      bool is_config_pcr_baseline );
#endif /* FEATURE_DAI_SDK */

/* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
/* PURPOSE: Selection of preferred clock source for swtsp based on project config */
#ifdef IRIS_LIVE_SWTSP
extern void SHIM_Iris_GetPreferredDaiClockSyncSource(XCONNECTION xconnection, SHIM_CLOCKSYNC_SOURCE *p_preferred_clock_source);
extern void SHIM_Iris_SwitchPreferredDaiClockSyncSource(XCONNECTION xconnection, UBYTE audio_type, SHIM_CLOCKSYNC_SOURCE *p_selected_clock_source, SHIM_CLOCKSYNC_SOURCE *p_preferred_clock_source);
#endif /* IRIS_LIVE_SWTSP */
/* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
HDI_STATUS dashAudioPidChangeSuspendPlayback(int cons_dev_no, XCONNECTION xconnection)
{
    HDI_STATUS retval=OK;
    VIDEO_STATE videoDecState;
    MS_ITEM_STATE   item_state = MS_ITEM_STATE_INVALID;
    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY," xconnection = %d",xconnection);

        if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
        {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                                                                                (int)cons_dev_no);
                return PARAMETER_ERROR;
        }

    cons_dev_no = gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
    do
    {

        SHIMGetVideoDecoderState(cons_dev_no,&videoDecState);
        if(videoDecState == VIDEO_RUNNING)
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_LOW_MSG,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_VIDEO FALSE ",xconnection);
            retval= HDI2MSItemControlComponent(xconnection, SHIM_HDI2MS_VIDEO, FALSE);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"HDI2MSItemControlComponent:SHIM_HDI2MS_VIDEO FALSE failed retval= %d ",retval);
                break;
                /* exit(0);*/
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"HDI2MSItemControlComponent:SHIM_HDI2MS_VIDEO FALSE Success  retval= %d",retval);
            }
        }

        /*
         * Stop the MS ITEM, only if it is not stopped.
         * In case of DASH multi period, ITEM will be stopped while setting video pid.
         */
        retval = HDI2MSGetItemState(xconnection, &item_state);
        if( item_state == MS_ITEM_RUNNING )
        {
            /* Stop the Item */
            retval = HDI2MSStopItem(xconnection);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"HDI2MSStopItem failed  retval= %d ",retval);
                break;
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"HDI2MSStopItem Success  retval= %d, xconnection %d  ",retval, xconnection);
            }
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"[multiperiod_dbg:] HDI2MSStopItem done before while setting video pid");
        }

        /* Above stop call will result in clearing all the ttml subtitle data from the FIFO.
        So, we need to clear TTML subtitles mw info now for resetting the pending ttml packet reads from SHIM. */
        HDISHIM_Clear_TTML_SUBTITLE_MwInfo();

        /* Post event to core to clear cappress decoder buffer */
        OSQPostToCore(HDISHIM_EV_CLEAR_TTML_DEVICE, NULL, 0);

    }while(0);

    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT," retval= %d",retval);

    return retval;
}


HDI_STATUS dashAudioPidChangeResumePlayback(int cons_dev_no,XCONNECTION xconnection)
{
    HDI_STATUS retval=OK;
    MS_POSITION new_position;
    VIDEO_STATE videoDecState;

    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY,"xconnection = %d", xconnection);

        if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
        {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                                                                                (int)cons_dev_no);
                return PARAMETER_ERROR;
        }

    cons_dev_no = gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
    do
    {
        retval = HDI2MSRunItem(xconnection);
        if(retval!= OK)
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"HDI2MSRunItem failed  retval= %d \n",retval);
            break;
            /* exit(0);*/
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"HDI2MSRunItem Success retval= %d \n",retval);
        }


        SHIMGetVideoDecoderState(cons_dev_no,&videoDecState);
        if(videoDecState == VIDEO_RUNNING)
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_LOW_MSG,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_VIDEO TRUE ",xconnection);
            retval = HDI2MSItemControlComponent(xconnection, SHIM_HDI2MS_VIDEO, TRUE);
            if(retval!= OK)
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"HDI2MSItemControlComponent:SHIM_HDI2MS_VIDEO TRUE failed retval= %d \n",retval);
                break;
                /*exit(0);*/
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"HDI2MSItemControlComponent:SHIM_HDI2MS_VIDEO TRUE Success  retval= %d\n",retval);
            }
        }

    }while(0);

    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT," retval= %d",retval);
    return OK;
}

static HDI_STATUS dashSuspendMSAudioOnVideoPidUpdate(int cons_dev_no, XCONNECTION xconnection, PRODUCER_DEV_SUB_TYPE prod_sub_type)
{
    HDI_STATUS      retval = OK;
    AUDIO_STATE     audio_decoder_state;
    DEVICE_NO       audio_decoder_number;
    MS_ITEM_STATE   item_state = MS_ITEM_STATE_INVALID;

    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY," xconnection = %d, cons_dev_no = %d ",xconnection, cons_dev_no);

    do
    {
        if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                                    (int)cons_dev_no);
            retval = PARAMETER_ERROR;
            break;
        }

        retval = HDI2MSGetItemState(xconnection, &item_state);
        if( item_state != MS_ITEM_RUNNING )
        {
            break;
        }

        audio_decoder_number = gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr;
        SHIMGetAudioDecoderState(audio_decoder_number,&audio_decoder_state);
        if(audio_decoder_state != AUDIO_RUNNING)
        {
            break;
        }

        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,
                    "[multiperiod_dbg:] Disable AUDIO, item_state = %d, audio_decoder_state = %d",
                    item_state,audio_decoder_state);

        retval= HDI2MSItemControlComponent(xconnection, SHIM_HDI2MS_AUDIO, FALSE);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"[multiperiod_dbg:] Disable AUDIO failed");
            break;
        }

        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"[multiperiod_dbg:] HDI2MSStopItem");
        retval = HDI2MSStopItem(xconnection);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"[multiperiod_dbg:] HDI2MSStopItem failed");
            break;
        }
    }while(FALSE);

    return retval;
}


static HDI_STATUS dashResumeMSAudioOnVideoPidUpdate(int cons_dev_no, XCONNECTION xconnection, PRODUCER_DEV_SUB_TYPE prod_sub_type)
{
    HDI_STATUS      retval = OK;
    AUDIO_STATE     audio_decoder_state;
    DEVICE_NO       audio_decoder_number;

    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY," xconnection = %d, cons_dev_no = %d ",xconnection, cons_dev_no);

    do
    {
        if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
        {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                                        (int)cons_dev_no);
                retval = PARAMETER_ERROR;
                break;
        }

        audio_decoder_number = gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr;

        SHIMGetAudioDecoderState(audio_decoder_number,&audio_decoder_state);
        if(audio_decoder_state != AUDIO_RUNNING)
        {
            break;
        }

        retval = HDI2MSItemControlComponent(xconnection, SHIM_HDI2MS_AUDIO, TRUE);
        if(retval != OK)
        {
             DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,
                         "[multiperiod_dbg:] HDI2MSItemControlComponent(SHIM_HDI2MS_AUDIO, TRUE) failed retval= %d \n",retval);
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,
                        "[multiperiod_dbg:] HDI2MSItemControlComponent(SHIM_HDI2MS_AUDIO, TRUE) Succeeded retval= %d \n",retval);
        }
    }while(FALSE);

    return retval;
}
#endif

/* abhiram: REDUCE_PLAYBACK_AUDIO_LANG_DELAY */
static HDI_STATUS playbackAudioPidChangeGetPosition(int cons_dev_no, XCONNECTION xconnection)
{
    HDI_STATUS retval=OK;
    VIDEO_STATE videoDecState;
    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY," xconnection = %d",xconnection);

	if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
	{
		DEMUX_DBG(FEATURE_DMX_REST_ALL,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
		 														(int)cons_dev_no);
		return PARAMETER_ERROR;
	}

    cons_dev_no = gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
    do
    {
        /* Get position of stream*/
        retval=HDI2MSGetPosition(xconnection, &current_position);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"HDI2MSGetPosition failed  retval= %d ",retval);
            break;
            /*exit(0);*/
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"HDI2MSGetPosition Success  retval= %d   pos = %d xconnection %d  ",retval,current_position,xconnection);
        }

        SHIMGetVideoDecoderState(cons_dev_no,&videoDecState);
        if(videoDecState == VIDEO_RUNNING)
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_LOW_MSG,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_VIDEO FALSE ",xconnection);
            retval= HDI2MSItemControlComponent(xconnection, SHIM_HDI2MS_VIDEO, FALSE);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"HDI2MSItemControlComponent failed retval= %d ",retval);
                break;
                /* exit(0);*/
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"HDI2MSItemControlComponent Success  retval= %d",retval);
            }
        }

    }while(0);

    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT," retval= %d",retval);

    return retval;
}


static HDI_STATUS playbackAudioPidChangeSetPosition(int cons_dev_no,XCONNECTION xconnection)
{
    HDI_STATUS retval=OK;
    MS_POSITION new_position;
    VIDEO_STATE videoDecState;
#ifdef SHIM_IP_OTT_PLAYBACK
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif
    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY,"xconnection = %d", xconnection);
#ifdef SHIM_IP_OTT_PLAYBACK
     retval =  COREGetProducerDevInfo(
                         xconnection,
                         &prod_dev_type,
                         &prod_sub_type);


     if (OK != retval )
     {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR," COREGetProducerDevInfo failed xconnection %d",xconnection);
     }
#endif/*#if defined(SHIM_IP_OTT_PLAYBACK) */

	if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
	{
		DEMUX_DBG(FEATURE_DMX_REST_ALL,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
		 														(int)cons_dev_no);
		return PARAMETER_ERROR;
	}

    cons_dev_no = gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
    do
    {
        SHIMGetVideoDecoderState(cons_dev_no,&videoDecState);
        if(videoDecState == VIDEO_RUNNING)
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_LOW_MSG,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_VIDEO TRUE ",xconnection);
            retval = HDI2MSItemControlComponent(xconnection, SHIM_HDI2MS_VIDEO, TRUE);
            if(retval!= OK)
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"HDI2MSItemControlComponent failed retval= %d \n",retval);
                break;
                /*exit(0);*/
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"HDI2MSItemControlComponent Success  retval= %d\n",retval);
            }
        }

#ifdef SHIM_IP_OTT_PLAYBACK
        if((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR))
        {
             new_position.fromWhere=MS_REF_POINT_END;
             new_position.offset= -1 * (current_position+100);

        }
        else
#endif /* SHIM_IP_OTT_PLAYBACK */
        {
             /*Set position to original position + 100ms */
             /* Get position of stream*/

             new_position.fromWhere=MS_REF_POINT_START;
             new_position.offset= current_position+100;
        }

        retval = HDI2MSSetPosition(xconnection, new_position,FALSE);
        if(retval!= OK)
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"HDI2MSSetPosition failed  retval= %d \n",retval);
            break;
            /* exit(0);*/
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"HDI2MSSetPosition Success retval= %d \n",retval);
        }
    }while(0);

    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT," retval= %d",retval);
    return OK;
}


/**************************/
/*  FUNCTION DEFINITIONS  */
/**************************/

HDI_STATUS DemuxInit(void){
    int        uLoop = 0;
    char       control_dev_path[NDS_MAX_DEV_LENGTH];
    int        control_fd = -1;
    OS_STATUS  os_err;
    int        vdemux_no = 0; /* The demux number which is passed to core */
    int        total_tschannels = 0,Temp_total_tschannels=0;
    int        retval           = 0;
    int        idx=0;
    int        count;
    int        temp_num_section_filters;
#ifdef PVR_SUPPORTED
    char       remux_dev_path[NDS_MAX_DEV_LENGTH];
    int        remux_fd = -1;

    int        rmx_id;
    bool       frontend_capable = FALSE;
#endif


    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_NTRY, "Entering DemuxInit function");

    dmx_proc_entry_init();


    /* Allocating Memory to the number of Demux groups */
    demux_group_caps = DMX_MALLOC(sizeof(DEMUX_GROUP_CAPABILITIES)* MAX_NUM_DEMUX_GROUPS);
    if(demux_group_caps == NULL)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG,SHIM_LOG_ERROR,"Failed to allocate memory for demux_group_caps ");
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
        return NOT_OK;
    }
    else
    {
      memset(demux_group_caps,0x0,sizeof(DEMUX_GROUP_CAPABILITIES)* MAX_NUM_DEMUX_GROUPS);
    }


    while(uLoop < MAX_NUM_DEMUX_GROUPS)
    {
        DemuxControlCapsV2 control_caps;
        DemuxControlCapsV3 control_capsV3;
        DemuxControlCapsEx control_caps_ex;
		uint32_t version;

        sprintf(control_dev_path, "%s%d%s", DEMUX_DEVICE_NAME, uLoop,
                                              CONTROL);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Opening control device at %s", control_dev_path);
        control_fd = DEMUX_OPEN(control_dev_path, O_RDWR);

        if ( control_fd < 0  )
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL Demux Control Open failed err = %d", errno);
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
            return NOT_OK;
        }

	retval = DEMUX_CONFIG_IOCTL(control_fd, DEMUX_CONTROL_GET_CAPS_EX_VERSIONS, &version);
	if(retval == -1)
	{
		DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "DEMUX_CONTROL_GET_CAPS_EX_VERSIONS failed");
		 DMX_FREE(demux_group_caps);
		 demux_group_caps = NULL;
           DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
           return NOT_OK;

	}
	else
	{
		DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "DEMUX_CONTROL_GET_CAPS_EX_VERSIONS version is %d",version);
	}

	switch(version)
	{
	   case DEMUX_CONTROL_CAP_V2:
	   {
	control_caps_ex.version 		= DEMUX_CONTROL_CAP_V2;
	control_caps_ex.capabilitySize	= sizeof(DemuxControlCapsV2);
	control_caps_ex.capability		= (void *)&control_caps;
	   }
	      break;
	    case DEMUX_CONTROL_CAP_V3:
	    {
      	control_caps_ex.version 		= DEMUX_CONTROL_CAP_V3;
      	control_caps_ex.capabilitySize	= sizeof(DemuxControlCapsV3);
      	control_caps_ex.capability		= (void *)&control_capsV3;
	    }
	      break;
	     default:
	     {
		   DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Not Supported Demuxcontrol version:%d",version);
            DMX_FREE(demux_group_caps);
            demux_group_caps = NULL;
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
            return NOT_OK;

	     }
	}
    retval = DEMUX_CONFIG_IOCTL(control_fd, DEMUX_CONTROL_GET_CAPS_EX, &control_caps_ex);
    if(retval == -1)
	{
		DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_CONTROL_GET_CAPS_EX failed err = %d", errno);

            DMX_FREE(demux_group_caps);
            demux_group_caps = NULL;

		DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
		return NOT_OK;
	}
	else/*TEMP: This is a temporary code needed till V3 is fully followed*/
	{
         if (version == DEMUX_CONTROL_CAP_V2 )
         {
            control_capsV3.numTransportStreamsMax = control_caps.numTransportStreamsMax;
         }
	}
#ifdef SHIM_CONFIG_DUAL_MODE_CABLE_ATSC_T_TUNER_SUPPORT /* CJH workaround */
        control_capsV3.numTransportStreamsMax = 2;
#endif



        /* Allocating Memory to Demuxes */

                /* Allocating Memory to Demux capability */

        total_tschannels += control_capsV3.numTransportStreamsMax;

        retval = DEMUX_CLOSE(control_fd);
        if ( -1 == retval )
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL Demux Control Close failed err = %d", errno);
        }

			demux_group_caps[uLoop].num_demuxes=0;

        uLoop++;
    }

    /* Tell CORE about the number of demuxes: Temporary Work around until fixes avialable CORE and Driver (6.2 and 6.3) */
#ifdef SHIM_CONFIG_TSCHANNEL_SUPPORT_WORKAROUND
    if(total_tschannels > 5)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Demux Channles are more than 5 ", control_dev_path);
        total_tschannels =5;
    }
#endif

    /*ret = CORESetDemuxesXt(total_tschannels);
    if ( NOT_OK == ret )
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "CORESetDemuxesXt returned error retval = %d,total_tschannels = %d",ret,total_tschannels);
    }*/

    uLoop = 0;

    Temp_total_tschannels =total_tschannels;
    while((uLoop < MAX_NUM_DEMUX_GROUPS) && (Temp_total_tschannels >0))
    {
        DemuxControlCapsV2 control_caps;
        DemuxControlCapsV3 control_capsV3;
        DemuxControlCapsEx control_caps_ex;
	 uint32_t version;


        sprintf(control_dev_path, "%s%d%s", DEMUX_DEVICE_NAME, uLoop,
                                              CONTROL);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Opening control device at %s", control_dev_path);
        control_fd = DEMUX_OPEN(control_dev_path, O_RDWR);

        if ( control_fd < 0 )
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL Demux Control Open failed err = %d", errno);
            return NOT_OK;
        }
	retval = DEMUX_CONFIG_IOCTL(control_fd, DEMUX_CONTROL_GET_CAPS_EX_VERSIONS, &version);
	if(retval == -1)
	{
		DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "DEMUX_CONTROL_GET_CAPS_EX_VERSIONS failed");
	}
	else
	{
		DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "DEMUX_CONTROL_GET_CAPS_EX_VERSIONS version is %d",version);
	}
	switch(version)
	{
	   case DEMUX_CONTROL_CAP_V2:
	   {
	control_caps_ex.version 		= DEMUX_CONTROL_CAP_V2;
	control_caps_ex.capabilitySize	= sizeof(DemuxControlCapsV2);
	control_caps_ex.capability		= (void *)&control_caps;
	   }
	      break;
	    case DEMUX_CONTROL_CAP_V3:
	    {
      	control_caps_ex.version 		= DEMUX_CONTROL_CAP_V3;
      	control_caps_ex.capabilitySize	= sizeof(DemuxControlCapsV3);
      	control_caps_ex.capability		= (void *)&control_capsV3;
	    }
	      break;
	     default:
	     {
		   DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Not Supported Demuxcontrol version:%d",version);

            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
            return NOT_OK;
	     }
	}

        retval = DEMUX_CONFIG_IOCTL(control_fd, DEMUX_CONTROL_GET_CAPS_EX, &control_caps_ex);
        if(retval == -1)
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_CONTROL_GET_CAPS_EX failed err = %d", errno);
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
            return NOT_OK;
        }
         else/*TEMP: This is a temporary code needed till V3 is fully followed*/
         {
            if (DEMUX_CONTROL_CAP_V2 == version)
        {
               SHIM_CopyDemuxControlV2ToV3(&control_caps, &control_capsV3);
            }
            else
            {
                shim_vdmx[uLoop].MaxelemenfilterBuffPoolsize  =   control_capsV3.elementaryFilterBufferPoolSize;
                shim_vdmx[uLoop].MaxsectfilterBuffPoolsize =   control_capsV3.sectionFilterBufferPoolSize;
               DEMUX_DBG(FEATURE_DMX_CONFIG,SHIM_LOG_DEBUG_HIGH,"MaxelemenfilterBuffPoolsize:%lu MaxsectfilterBuffPoolsize:%lu",
                                                                     control_capsV3.elementaryFilterBufferPoolSize
                                                                     ,control_capsV3.sectionFilterBufferPoolSize);

            }
         }

        if(control_capsV3.numTransportStreamsMax > (uint8_t)Temp_total_tschannels)
        {
               control_capsV3.numTransportStreamsMax =(uint8_t)Temp_total_tschannels;
			demux_group_caps[uLoop].num_demuxes = Temp_total_tschannels;
        }
        else
        {

		  demux_group_caps[uLoop].num_demuxes = control_capsV3.numTransportStreamsMax;
              Temp_total_tschannels-=control_capsV3.numTransportStreamsMax;
        }

        demux_group_caps[uLoop].demux_info = DMX_MALLOC(sizeof(DemuxInfo)* demux_group_caps[uLoop].num_demuxes );
        if(demux_group_caps[uLoop].demux_info == NULL)
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,SHIM_LOG_ERROR,"Failed to allocate memory for demuxes ");
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
            return NOT_OK;
        }
        else
        {
            for(count = 0; count < demux_group_caps[uLoop].num_demuxes ; count++)
            {
                demux_group_caps[uLoop].demux_info[count].capabilties_ex = DMX_MALLOC(sizeof(DEMUX_CAPABILITY_EX)* 1);
                if(demux_group_caps[uLoop].demux_info[count].capabilties_ex == NULL)
                {
                    DEMUX_DBG(FEATURE_DMX_CONFIG,SHIM_LOG_ERROR,"Failed to allocate memory for demux capabilities ");
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
                    return NOT_OK;
                }
	 	 memset(demux_group_caps[uLoop].demux_info[count].capabilties_ex,-1,sizeof(DEMUX_CAPABILITY_EX));
            }
        }


        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "The caps of control device %d follows:", uLoop);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "bitrateTransportStreamsMax     = %d",
            control_capsV3.bitrateTransportStreamsMax);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "functionalityMask              = %x",
            control_capsV3.functionalityMask);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "numDescramblers                = %d",
            control_capsV3.numDescramblers);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "numElementaryfilters           = %d",
            control_capsV3.numElementaryfilters);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "elementaryFilterBufferPoolSize = %d",
            shim_vdmx[uLoop].MaxelemenfilterBuffPoolsize);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "numExternalTransportStreamsMax = %d",
            control_capsV3.numExternalTransportStreamsMax);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "numInternalTransportStreamsMax = %d",
            control_capsV3.numInternalTransportStreamsMax);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "numSectionfilters              = %d",
            control_capsV3.numSectionfilters);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "numSectionFiltersPerTpidMax    = %d",
            control_capsV3.numSectionFiltersPerTpidMax);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "sectionFilterBufferPoolSize    = %d",
            shim_vdmx[uLoop].MaxsectfilterBuffPoolsize);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "numTpidsPerDescramblerMax      = %d",
            control_capsV3.numTpidsPerDescramblerMax);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "numTransportStreamsMax         = %d",
            control_capsV3.numTransportStreamsMax);

        if(control_capsV3.functionalityMask & DEMUX_CONTROL_FEATURE_SECTIONFILTER_BANKS)
        {
            uint8_t    num_section_filter_banks;
            shim_vdmx[uLoop].is_section_bank_supported = TRUE;

            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Section Filter Banks are supported");

            retval = DEMUX_CONFIG_IOCTL(control_fd, DEMUX_CONTROL_GET_NUM_SECTIONFILTER_BANKS, &num_section_filter_banks);
            if(retval == -1)
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_CONTROL_GET_NUM_SECTIONFILTER_BANKS failed err = %d", errno);
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
                return NOT_OK;
            }
            else
            {
                DemuxControlSectionfilterBankCaps caps_section_filter_bank;
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "IOCTL DEMUX_CONTROL_GET_NUM_SECTIONFILTER_BANKS Success");

                shim_vdmx[uLoop].total_sectionfilter_banks = num_section_filter_banks;

                if(num_section_filter_banks != 0)
                {
                    shim_vdmx[uLoop].section_filter_bank = DMX_MALLOC(sizeof(SHIM_DMX_SECTION_FILTER_BANK)* num_section_filter_banks);

                    if(shim_vdmx[uLoop].section_filter_bank == NULL)
                    {
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Error allocating memory to the section filter banks");
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "Returning NOT_OK");
                        return NOT_OK;
                    }

                    memset(shim_vdmx[uLoop].section_filter_bank,0,(sizeof(SHIM_DMX_SECTION_FILTER_BANK)* num_section_filter_banks));

                    for(count = 0 ; count < num_section_filter_banks ; count++)
                    {
                        caps_section_filter_bank.sectionfilterBank = count;
                        retval = DEMUX_CONFIG_IOCTL(control_fd, DEMUX_CONTROL_GET_SECTIONFILTER_BANK_CAPS, &caps_section_filter_bank);
                        if(retval == -1)
                        {
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_CONTROL_GET_SECTIONFILTER_BANK_CAPS failed err = %d", errno);
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
                            return NOT_OK;
                        }

                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "IOCTL DEMUX_CONTROL_GET_SECTIONFILTER_BANK_CAPS Success, Num Sections = %d, Bank = %d", caps_section_filter_bank.numSectionfilters, count);

                        shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters = caps_section_filter_bank.numSectionfilters;
                        shim_vdmx[uLoop].section_filter_bank[count].num_section_filters_inuse = 0;
                        shim_vdmx[uLoop].section_filter_bank[count].num_verifier_section_filters_inuse = 0;
                        shim_vdmx[uLoop].section_filter_bank[count].num_verifier_section_filters = 0;

                         if(count < (num_section_filter_banks - 1))
                        {
                            shim_vdmx[uLoop].total_section_filters+=shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters;
                        }
                    }
                    /* As per initial requirement set the last bank as verifier bank. Later can be changed  */
                    shim_vdmx[uLoop].section_filter_bank[num_section_filter_banks - 1].num_verifier_section_filters = shim_vdmx[uLoop].section_filter_bank[num_section_filter_banks - 1].num_shim_section_filters;
                    shim_vdmx[uLoop].section_filter_bank[num_section_filter_banks - 1].num_shim_section_filters = 0;
                    shim_vdmx[uLoop].section_filter_bank[num_section_filter_banks - 1].num_verifier_section_filters_inuse = 0;
                    shim_vdmx[uLoop].verifier_bank_id = (num_section_filter_banks - 1);
                    shim_vdmx[uLoop].total_section_filters_verifier= shim_vdmx[uLoop].section_filter_bank[num_section_filter_banks - 1].num_verifier_section_filters;
                    /*currently one bank is completely given to verifier, if more than one bank or extra partial bank is required then we have to enabled MAX_NUM_SECTION_FILTERS_FOR_VERIFIER and set the
                    required values of filters */
                    #ifdef MAX_NUM_SECTION_FILTERS_FOR_VERIFIER
                    if (MAX_NUM_SECTION_FILTERS_FOR_VERIFIER  >    shim_vdmx[uLoop].section_filter_bank[num_section_filter_banks - 1].num_verifier_section_filters)
                    {
                        int lessFilters = 0;
                        lessFilters =  MAX_NUM_SECTION_FILTERS_FOR_VERIFIER - shim_vdmx[uLoop].section_filter_bank[num_section_filter_banks - 1].num_verifier_section_filters;
                        for(count =  num_section_filter_banks - 2;count > 0 ; count--)
                        {
                            if(lessFilters > shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters)
                             {
                                    lessFilters  = lessFilters - shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters;
                                     shim_vdmx[uLoop].total_section_filters_verifier+= shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters;
                                     shim_vdmx[uLoop].total_section_filters = shim_vdmx[uLoop].total_section_filters  - shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters;
                                     shim_vdmx[uLoop].section_filter_bank[count].num_verifier_section_filters = shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters;
                                     shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters= 0;
                             }
                            else
                             {
                                shim_vdmx[uLoop].total_section_filters_verifier+= lessFilters;
                                shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters= shim_vdmx[uLoop].section_filter_bank[count].num_shim_section_filters - lessFilters;
                                shim_vdmx[uLoop].total_section_filters = shim_vdmx[uLoop].total_section_filters - lessFilters;
                                shim_vdmx[uLoop].section_filter_bank[count].num_verifier_section_filters = lessFilters;
                             }
                        }
                    }
                    #endif
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Driver bug!!--> Invalid Number of section filter banks returned  num_section_filter_banks = %d", num_section_filter_banks);
                    return NOT_OK;
                }
            }

            /* Below check is to avoid wrong projects config when compared to the acutal capability */
            if(SHIM_CONFIG_NUM_SECTION_FILTERS > shim_vdmx[uLoop].total_section_filters)
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Please check as Project config %d not matching with actual driver capability - %d ", SHIM_CONFIG_NUM_SECTION_FILTERS, shim_vdmx[uLoop].total_section_filters);
            }
            if (shim_vdmx[uLoop].total_section_filters < MAX_OPEN_FILTERS_POSSIBLE)
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Please check as Project config %d not matching with actual driver capability - %d ", MAX_OPEN_FILTERS_POSSIBLE, shim_vdmx[uLoop].total_section_filters);

            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "setting to maximum section filters as per project configuration ");
                shim_vdmx[uLoop].total_section_filters = MAX_OPEN_FILTERS_POSSIBLE;
            }

            shim_vdmx[uLoop].sect_filter_data = DMX_MALLOC(sizeof(SHIM_DMX_SECTION_FILTER)* (shim_vdmx[uLoop].total_section_filters));
             demux_group_caps[uLoop].num_section_filters = shim_vdmx[uLoop].total_section_filters ;
        }
        else
        {

            shim_vdmx[uLoop].is_section_bank_supported = FALSE;
            /* Below check is to avoid wrong projects config when compared to the acutal driver capability */
            if(SHIM_CONFIG_NUM_SECTION_FILTERS > control_capsV3.numSectionfilters)
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Please check as Project config %d not matching with actual driver capability - %d ", SHIM_CONFIG_NUM_SECTION_FILTERS, control_capsV3.numSectionfilters);
            }
            shim_vdmx[uLoop].total_section_filters = control_capsV3.numSectionfilters;
            shim_vdmx[uLoop].sect_filter_data = DMX_MALLOC(sizeof(SHIM_DMX_SECTION_FILTER)* (shim_vdmx[uLoop].total_section_filters - MAX_FILTERS_FOR_VERIFIER));
             demux_group_caps[uLoop].num_section_filters = shim_vdmx[uLoop].total_section_filters - MAX_FILTERS_FOR_VERIFIER;
        }


        shim_vdmx[uLoop].caps               = control_capsV3;
        shim_vdmx[uLoop].demux_phys_id      = uLoop;
        /*This memory will not be freed at all*/
        shim_vdmx[uLoop].tpid_data          =
            DMX_MALLOC(sizeof(SHIM_DMX_TPID_FILTER)* MAX_NUM_TPID_FILTERS);

        shim_vdmx[uLoop].clock_filter_data  =
            DMX_MALLOC(sizeof(SHIM_DMX_CLOCK_FILTER)* MAX_NUM_CLOCK_FILTERS);
        shim_vdmx[uLoop].ts_channel         =
            DMX_MALLOC(sizeof(SHIM_DMX_TSCHANNEL)*(control_capsV3.numTransportStreamsMax));
        shim_vdmx[uLoop].icam_data          =
            DMX_MALLOC(sizeof(SHIM_ICAM_GROUP_DEVICE) * MAX_NUM_ICAM_GROUPS);

#ifdef DEMUX_PES_INJECTION_SUPPORT
        if(control_capsV3.functionalityMask & DEMUX_CONTROL_FEATURE_ELEMENTARYFILTER_PES_MODE)
        {
            shim_vdmx[uLoop].is_PES_mode_supported = TRUE;
            shim_vdmx[uLoop].es_filter_data  =
	            DMX_MALLOC(sizeof(SHIM_DMX_ESFILTER)* MAX_NUM_ES_FILTERS);

            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "ES Filter supports PES mode");
	 }
	else
	{
            shim_vdmx[uLoop].is_PES_mode_supported = FALSE;
            shim_vdmx[uLoop].es_filter_data  = NULL;

            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "ES Filter not supports PES mode");
	}
#endif /* DEMUX_PES_INJECTION_SUPPORT */

#ifdef PVR_SUPPORTED

        shim_vdmx[uLoop].nb_remux_dev = 0;
        for(rmx_id = 0; TRUE; rmx_id++)
        {
            sprintf(remux_dev_path, "%s%d%s%d", DEMUX_DEVICE_NAME, uLoop, REMUX,
                                                  rmx_id);
            remux_fd = DEMUX_OPEN(remux_dev_path, O_RDWR);

            if ( remux_fd != -1 )
            {
                DemuxRemuxCaps          remuxCaps;
                if((retval = DEMUX_CONFIG_IOCTL(remux_fd,DEMUX_REMUX_GET_CAPS,&remuxCaps)) == -1)
                {
                    REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ERROR: shim_remux_open: IOCTL DEMUX_REMUX_GET_CAPS failed, error no = %d ",errno);
                }
                else
                {
                    REMUX_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Remuxcaps {\n \
                            Number Of TPID filters = %d\n \
                            Number Of Sink Devices = %d\n \
                            Functionality Mask = %d \
                            }",\
                            remuxCaps.numTpidsMax,remuxCaps.numSinkConnections,remuxCaps.functionalityMask);

                    if(remuxCaps.numTpidsMax <= 0)
                    {
                        REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"RemuxDeviceinternal tpids is not suffice");
                        retval = NOT_OK;
                    }
                    else if (remuxCaps.numTpidsMax <= MIN_RECORD_ITEMS)
                    {
                        REMUX_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"RemuxDeviceinternal tpids is too low. Available tpids : %d ",remuxCaps.numTpidsMax);
                    }
                }

                if (retval == OK)
                {
                    shim_vdmx[uLoop].nb_remux_dev++;
                }
                else
                {
                    REMUX_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Remux device %s is available but will not be reported to CORE",remux_dev_path);
                }
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "%s exists. fd : %d", remux_dev_path,remux_fd);

                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "%s exists", remux_dev_path);
                retval = DEMUX_CLOSE(remux_fd);
                if(retval == -1)
                {
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Failed to close %s errno= %d fd : %d", remux_dev_path,errno,remux_fd);
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
                    return NOT_OK;
                }

            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "%s does not exists. Breaking the search for remux devices", remux_dev_path);
                /* Break the execution if a open fails */
                break;
            }
        }

        if (shim_vdmx[uLoop].nb_remux_dev != 0)
        {
            shim_vdmx[uLoop].remux_data         =
            DMX_MALLOC(sizeof(SHIM_DMX_REMUX)* shim_vdmx[uLoop].nb_remux_dev);
            shim_vdmx[uLoop].rasp_device        =
            DMX_MALLOC(sizeof(SHIM_RASP_DEVICE)*(shim_vdmx[uLoop].nb_remux_dev));
            shim_vdmx[uLoop].output_device      =
            DMX_MALLOC(sizeof(SHIM_DMX_OUPUT_DEVICE)*(shim_vdmx[uLoop].nb_remux_dev));
        }
        else
        {
            shim_vdmx[uLoop].remux_data = NULL;
            shim_vdmx[uLoop].rasp_device = NULL;
            shim_vdmx[uLoop].output_device = NULL;
        }

#endif

        if(!shim_vdmx[uLoop].tpid_data         ||
           !shim_vdmx[uLoop].clock_filter_data ||
           !shim_vdmx[uLoop].ts_channel
#ifdef DEMUX_PES_INJECTION_SUPPORT
           || !shim_vdmx[uLoop].es_filter_data
#endif
#ifdef PVR_SUPPORTED
           || ((shim_vdmx[uLoop].nb_remux_dev != 0) && (shim_vdmx[uLoop].remux_data == NULL))
#endif
           ){
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Error allocating memory to the structures");
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "Returning NOT_OK");
            return NOT_OK;
        }

        /*set all the structure to 0*/
        memset(shim_vdmx[uLoop].tpid_data,
               0,
               (sizeof(SHIM_DMX_TPID_FILTER)* MAX_NUM_TPID_FILTERS));
        if(shim_vdmx[uLoop].is_section_bank_supported == FALSE)
        {
           temp_num_section_filters = shim_vdmx[uLoop].total_section_filters - MAX_FILTERS_FOR_VERIFIER;
        }
        else
        {
           temp_num_section_filters = shim_vdmx[uLoop].total_section_filters;
        }


        memset(shim_vdmx[uLoop].sect_filter_data,
               0,
               (sizeof(SHIM_DMX_SECTION_FILTER)* (temp_num_section_filters)));

        for (idx= 0;idx<(temp_num_section_filters);idx++)
        {
            shim_vdmx[uLoop].sect_filter_data[idx].sem = OSSemCreate(1);
            if (shim_vdmx[uLoop].sect_filter_data[idx].sem == NULL)
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "section filter Sem creation failed for uloop %d idx : %d",uLoop,idx);
            }
        }

        memset(shim_vdmx[uLoop].clock_filter_data,
               0,
               (sizeof(SHIM_DMX_CLOCK_FILTER)* MAX_NUM_CLOCK_FILTERS));
        memset(shim_vdmx[uLoop].ts_channel,
               0,
               (sizeof(SHIM_DMX_TSCHANNEL)* control_capsV3.numTransportStreamsMax));
        memset(shim_vdmx[uLoop].icam_data,
               0,
               (sizeof(SHIM_ICAM_GROUP_DEVICE) * MAX_NUM_ICAM_GROUPS));
#ifdef DEMUX_PES_INJECTION_SUPPORT
        memset(shim_vdmx[uLoop].es_filter_data,
               0,
               (sizeof(SHIM_DMX_ESFILTER)* MAX_NUM_ES_FILTERS));
#endif /* DEMUX_PES_INJECTION_SUPPORT */

#ifdef PVR_SUPPORTED
        if (shim_vdmx[uLoop].nb_remux_dev != 0)
        {
            memset(shim_vdmx[uLoop].remux_data,
                   0,
                   (sizeof(SHIM_DMX_REMUX)* shim_vdmx[uLoop].nb_remux_dev));
        memset(shim_vdmx[uLoop].rasp_device,
               0,
               (sizeof(SHIM_RASP_DEVICE) * shim_vdmx[uLoop].nb_remux_dev));

        memset(shim_vdmx[uLoop].output_device,
               0,
               (sizeof(SHIM_DMX_OUPUT_DEVICE) * shim_vdmx[uLoop].nb_remux_dev));
        }


        for(count = 0; count < shim_vdmx[uLoop].nb_remux_dev; count++)
        {
            shim_vdmx[uLoop].remux_data[count].fd = -1;
            shim_vdmx[uLoop].remux_data[count].state = SHIM_DMX_FILTER_CLOSED;
            shim_vdmx[uLoop].remux_data[count].user = 0;
            shim_vdmx[uLoop].remux_data[count].phy_remux_id = count;
            shim_vdmx[uLoop].remux_data[count].numTpids = 0;
            shim_vdmx[uLoop].remux_data[count].pidConfigure = 0x00;

            shim_vdmx[uLoop].output_device[count].fd = -1;
            shim_vdmx[uLoop].output_device[count].output_device_phys_id = count;

            shim_vdmx[uLoop].rasp_device[count].fd = -1;
            shim_vdmx[uLoop].rasp_device[count].rasp_phys_id = count;
        }


#endif
        /*Reseting the chunk input device values*/
        for(count = 0; count < SHIM_MAX_NUM_CHUNK_INPUTS; count++)
        {
            shim_vdmx[uLoop].chunk_input_device[count].Isused = FALSE;
            shim_vdmx[uLoop].chunk_input_device[count].chunk_input_hardware_id = -1;
        }
        version=0;
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        int vLoop          = 0;

        while(vLoop < control_capsV3.numTransportStreamsMax)
        {
            /* Open the tschannel device
             * Get the caps
             * post it to the middleware
             * close the tschannel device
             */
            int                 tschannel_fd = 0;
            char                tschannel_path[NDS_MAX_DEV_LENGTH];
            DemuxTschannelCaps  caps;
		uint8_t numSourceConnections=-1;
#ifdef SHIM_DMX_GET_CAPS_HACK
            int8_t numSourceConnections_new= -1;
            int8_t numSourceConnections_old =-1;
#endif
#ifdef DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS
		DemuxTschannelCapsV0 capsV0;
		DemuxTschannelCapsV1 capsV1;
		DemuxTschannelCapsEx caps_ex;
#endif
            int                 wLoop = 0;
            DEMUX_CAPABILITY    core_cap;
            ULONG               hdi_caps_mask = 0x0;

#ifdef PVR_SUPPORTED
            frontend_capable = FALSE;
#endif
            sprintf(tschannel_path, "%s%d%s%d", DEMUX_DEVICE_NAME, uLoop,
                                                TS_CHANNEL, vLoop);
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Opening a tschannel device at %s", tschannel_path);
            tschannel_fd = DEMUX_OPEN(tschannel_path, O_RDWR);

            if(tschannel_fd <0)
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Failed to open TSChannel:%d on demux :%d err = %d", vLoop,uLoop,errno);
                return NOT_OK;
            }

#ifdef DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS
	 	retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS, &version);
		if((retval == -1)||(version==0))
		{
			DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, " This error can be ignored if the drivers are 19 and below");
			retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS, &caps);
			if(retval == -1)
			{
				DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_TSCHANNEL_GET_CAPS failed err = %d", errno);
				DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
				return NOT_OK;
			}
			numSourceConnections = caps.numSourceConnections;
			DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Caps of tschannel %d of demux group %d follows;", vLoop, uLoop);
			DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "bitrateMax           = %d", caps.bitrateMax);
			DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "numSourceConnections = %d", caps.numSourceConnections);
			DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", caps.transportStreamModes);
		}
		else
		{

			if(version&DEMUX_TSCHANNEL_CAP_V1)
			{
				caps_ex.version = DEMUX_TSCHANNEL_CAP_V1;
				caps_ex.capabilitySize = sizeof(DemuxTschannelCapsV1);
				caps_ex.capability = (void *)&capsV1;
			}
			else if(version&DEMUX_TSCHANNEL_CAP_V0)
			{
				caps_ex.version = DEMUX_TSCHANNEL_CAP_V0;
				caps_ex.capabilitySize = sizeof(DemuxTschannelCapsV0);
				caps_ex.capability = (void *)&capsV0;
			}

			retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS_EX, &caps_ex);
			if(retval == -1)
			{
				DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_TSCHANNEL_GET_CAPS failed err = %d", errno);
				DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
				return NOT_OK;
			}
			if(version&DEMUX_TSCHANNEL_CAP_V1)
			{
#ifdef SHIM_DMX_GET_CAPS_HACK
                        numSourceConnections_new = capsV1.numSourceConnections; /*THIS IS A HACK numSourceConnections_new should be numSourceConnections.*/
#endif
                        numSourceConnections = capsV1.numSourceConnections;
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Caps of tschannel %d of demux group %d follows;", vLoop, uLoop);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "features  = %d",capsV1.features);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "bitrateMax           = %d", capsV1.bitrateMax);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "numSourceConnections = %d", capsV1.numSourceConnections);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", capsV1.transportStreamModes);
                    }
                    if(version&DEMUX_TSCHANNEL_CAP_V0)
                    {
#ifdef SHIM_DMX_GET_CAPS_HACK
                        numSourceConnections_new = capsV0.numSourceConnections;/*THIS IS A HACK numSourceConnections_new should be numSourceConnections.*/
#endif
                        numSourceConnections = capsV0.numSourceConnections;
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Caps of tschannel %d of demux group %d follows;", vLoop, uLoop);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "bitrateMax           = %d", capsV0.bitrateMax);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "numSourceConnections = %d", capsV0.numSourceConnections);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", capsV0.transportStreamModes);
                    }
#ifdef SHIM_DMX_GET_CAPS_HACK
                    retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS, &caps);
                    if(retval == -1)
                    {
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_TSCHANNEL_GET_CAPS failed err = %d", errno);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
                    }
                    else
                    {
                            numSourceConnections_old= caps.numSourceConnections;
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Caps of tschannel %d of demux group %d follows;", vLoop, uLoop);
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "bitrateMax           = %d", caps.bitrateMax);
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "numSourceConnections = %d", caps.numSourceConnections);
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", caps.transportStreamModes);
                  }
                   if(numSourceConnections_old==-1)
                    {
                        numSourceConnections = numSourceConnections_new;
                    }
                    else
                    {
                        numSourceConnections = numSourceConnections_old;
                        if(numSourceConnections_new !=numSourceConnections_old)
                            {
                             DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "THIS IS DRIVER BUG. PLEASE GET IT RECTIFIED");
                            }
                    }
#endif
              }

#else
              retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS, &caps);
        if(retval == -1)
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_TSCHANNEL_GET_CAPS failed err = %d", errno);
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
            return NOT_OK;
        }
        numSourceConnections = caps.numSourceConnections;
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Caps of tschannel %d of demux group %d follows;", vLoop, uLoop);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "bitrateMax           = %d", caps.bitrateMax);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "numSourceConnections = %d", caps.numSourceConnections);
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", caps.transportStreamModes);
#endif

            /* Initialise the semaphores for this tschannel device */
            shim_vdmx[uLoop].ts_channel[vLoop].es_sem   = OSSemCreate(1);
            shim_vdmx[uLoop].ts_channel[vLoop].sect_sem = OSSemCreate(1);
            shim_vdmx[uLoop].ts_channel[vLoop].chunk_input_hw_id = -1;

            while(wLoop < numSourceConnections)
            {
                /* Get the source connections possible */
                ConnectionName conn_name;
                char           device_name[NDS_MAX_DEV_LENGTH];
                char           *temp_ptr = NULL;
                int            temp_int  = 0;
                char           dmx_chunk_path[NDS_MAX_DEV_LENGTH];

                conn_name.connectionIndex   = (uint8_t)wLoop;
                conn_name.device.name       = device_name;
                conn_name.device.length     = NDS_MAX_DEV_LENGTH;
                retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_GET_SOURCE_CONNECTION_NAME, &conn_name);
                if(retval == -1)
                {
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_GET_SOURCE_CONNECTION_NAME failed err = %d", errno);
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
                    return NOT_OK;
                }

                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Connection index = %d, name = %s", wLoop, conn_name.device.name);

                if((temp_ptr = strstr(conn_name.device.name, DMX_TUNER_PATH)))
                {
                    /* Means the connection name is equal to the tuner path*/
                    temp_ptr += strlen(DMX_TUNER_PATH);
                    temp_int  = atoi(temp_ptr);

#ifdef SHIM_CONFIG_DUAL_MODE_CABLE_ATSC_T_TUNER_SUPPORT
                    if(temp_int == 0 && vLoop == 0)
                    {
                        hdi_caps_mask |= DMC_CABLE_FRONTEND_0 | DMC_DTTV_FRONTEND_0 | DMC_FRONTEND;
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "tuner[%d] tschannel[%d] Cable0 Terr0 \n", temp_int, vLoop);
                    }

                    if(temp_int == 1 && vLoop == 1)
                    {
                        hdi_caps_mask |= DMC_CABLE_FRONTEND_1 | DMC_FRONTEND;
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "tuner[%d] tschannel[%d] Cable1 \n", temp_int, vLoop);
                    }
#else
                    if(temp_int == 0)
                    {
                        hdi_caps_mask |= DMC_CABLE_FRONTEND_0 | DMC_SAT_FRONTEND_0 | DMC_DTTV_FRONTEND_0 | DMC_FRONTEND;
                    }
                    if(temp_int == 1)
                    {
                        hdi_caps_mask |= DMC_CABLE_FRONTEND_1 | DMC_SAT_FRONTEND_1 | DMC_DTTV_FRONTEND_1 | DMC_FRONTEND;
                    }
                    if(temp_int == 2)
                    {
                        hdi_caps_mask |= DMC_CABLE_FRONTEND_2 | DMC_SAT_FRONTEND_2 | DMC_DTTV_FRONTEND_2 | DMC_FRONTEND;
                    }
                    if(temp_int == 3)
                    {
                        hdi_caps_mask |= DMC_CABLE_FRONTEND_3 | DMC_SAT_FRONTEND_3 | DMC_DTTV_FRONTEND_3 | DMC_FRONTEND;
                    }
#ifdef PVR_SUPPORTED
                    frontend_capable = TRUE;
#endif
#endif /* !SHIM_CONFIG_DUAL_MODE_CABLE_ATSC_T_TUNER_SUPPORT */
                }
                sprintf(dmx_chunk_path, "%s%d%s", DEMUX_DEVICE_NAME, uLoop, CHUNK_INPUT);
                if((temp_ptr = strstr(conn_name.device.name, dmx_chunk_path)))
                {
                    /* Means the connection name is equal to the chunk input path*/
                    hdi_caps_mask |= DMC_HDPLAYBACK;

                    /*This checking is now always needed to configure the chunkinput dynamically based on availability*/
                    temp_ptr += strlen(dmx_chunk_path);
                    temp_int  = atoi(temp_ptr);
                    if(temp_int == 0)
                    {
                        hdi_caps_mask |= DMC_MEMORY_FRONTEND_0;
#ifdef SHIM_CONFIG_ST_IP_LIVE_WITH_MEMORY_FE
                        if(SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES>1)
                        {
                            hdi_caps_mask |= DMC_MEMORY_FRONTEND_1;
                        }
#endif  /*SHIM_CONFIG_ST_IP_LIVE_WITH_MEMORY_FE*/
                    }
                    else if(temp_int == 1)
                    {
                        hdi_caps_mask |= DMC_MEMORY_FRONTEND_1;

                    }
                    else if(temp_int == 2)
                    {
                        hdi_caps_mask |= DMC_MEMORY_FRONTEND_2;
                    }
                    else if(temp_int == 3)
                    {
                        hdi_caps_mask |= DMC_MEMORY_FRONTEND_3;
                    	}
                    else
                    {
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Connection name : %s does not match any of memory frontends",conn_name.device.name);
                    }
                    if ( temp_int < SHIM_MAX_NUM_CHUNK_INPUTS )
                    {
                        /*Updating the number of the chunk inputs in the vdemux device*/
                        if ( -1 == shim_vdmx[uLoop].chunk_input_device[temp_int].chunk_input_hardware_id )
                        {

                            shim_vdmx[uLoop].chunk_input_device[temp_int].chunk_input_hardware_id = temp_int;
                            ++shim_vdmx[uLoop].nb_chunk_inputs;
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Connection name : %s chunk_input_hardware_id:%d  added to the chunkinput caps nb_chunk_inputs:%d"
                                                        ,conn_name.device.name,temp_int,shim_vdmx[uLoop].nb_chunk_inputs);

                        }
                    }
#ifdef PVR_SUPPORTED
                    frontend_capable = TRUE;
#endif
                }
#ifdef IP_FRONTEND_SUPPORTED
                if((temp_ptr = strstr(conn_name.device.name, DMX_IPFRONT_PATH)))
                {
                    /* Means the connection name is equal to the tuner path*/
                    temp_ptr += strlen(DMX_IPFRONT_PATH);
                    temp_int  = atoi(temp_ptr);
                    if(temp_int == 0)
                    {
                        hdi_caps_mask |= DMC_IP_FRONTEND_0 | DMC_FRONTEND;
                    }
                    if(temp_int == 1)
                    {
                        hdi_caps_mask |= DMC_IP_FRONTEND_1 | DMC_FRONTEND;
                    }
                    if(temp_int == 2)
                    {
                        hdi_caps_mask |= DMC_IP_FRONTEND_2 | DMC_FRONTEND;
                    }
                    if(temp_int == 3)
                    {
                        hdi_caps_mask |= DMC_IP_FRONTEND_3 | DMC_FRONTEND;
                    }
#ifdef PVR_SUPPORTED
                    frontend_capable = TRUE;
#endif

                }
#endif   /* IPFRONT_END_SUPPORTED */
                if(MAX_NUM_TPID_FILTERS > 0)
                {
                    hdi_caps_mask |= DMC_PIDFILTER;
                }
                if(control_capsV3.numDescramblers > 0)
                {
                    hdi_caps_mask |= DMC_DESCRAMBLE;
                }
                if(control_capsV3.numSectionfilters > 0)
                {
                    hdi_caps_mask |= DMC_SECTFILTER;
                    hdi_caps_mask |= DMC_HARDWARE_CRC;
#ifdef NEGATIVE_FILTERING_SUPPORTED
                     hdi_caps_mask |= DMC_SECTFILTER_NEGATIVE;
#endif
                }
                if(control_capsV3.elementaryfilterModes & (DEMUX_ELEMENTARYFILTER_MODE_ES
                    | DEMUX_ELEMENTARYFILTER_MODE_PES))
                {
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Demux group  = %d, Tschannel no: %d Supported ES filter nodes : 0x%x ",uLoop,vLoop,control_capsV3.elementaryfilterModes);
                    /* Include other decoder numbers, based on project needs*/

#ifdef SHIM_CONFIG_DUAL_MODE_CABLE_ATSC_T_TUNER_SUPPORT /* Dual mode tuner-CJH */
                    if (vLoop!= 1)
                    {
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Tuner[%d]: capable of connecting to decoder hdi_caps_mask[0x%x] tschannel[%d] sourceConnection[%d]\n", temp_int, hdi_caps_mask, vLoop, wLoop);

                        hdi_caps_mask |= DMC_DECODER | DMC_DECODER_0;
                    }
                    else
                    {
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Tuner[%d]: Null Consumer - Not capable of connecting to decoder hdi_caps_mask[0x%x] tschannel[%d] sourceConnection[%d]\n",temp_int, hdi_caps_mask, vLoop, wLoop);
                    }
#else
                    switch(MAX_NUM_AV_DECODERS)
                    {
                    	case  1:
                    hdi_caps_mask |= DMC_DECODER | DMC_DECODER_0;
                        break;
                    	case  2:
                    	hdi_caps_mask |= DMC_DECODER | DMC_DECODER_0 | DMC_DECODER_1;
                        break;
                        default:
                        break;
               	    }
#endif /*!SHIM_CONFIG_DUAL_MODE_CABLE_ATSC_T_TUNER_SUPPORT*/
                }
                wLoop++;
            }
/*reporting the demux capability for clearing the PIDs */
            hdi_caps_mask |= DMC_CLEAR_PID;

#ifdef PVR_SUPPORTED

            if((TRUE == frontend_capable) && (shim_vdmx[uLoop].nb_remux_dev > 0))
            {
                hdi_caps_mask |= DMC_HDRECORD;
                shim_vdmx[uLoop].ts_channel[vLoop].remux_no = SHIM_INVALID_REMUX_ID;
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Tschannel[%d].remux_no:%d",
                    vdemux_no, shim_vdmx[uLoop].ts_channel[vLoop].remux_no);
            }
#endif

            /* Send the capability of each tschannels to CORE */
            core_cap.capability = hdi_caps_mask;
            /*At the most we might be needing 5 es filter
             * 1 - Audio decoder
             * 1 - Video decoder
             * 1 - Clock filter
             * 1 - PES filtering
             * 1 - Teletext filtering
             */

            core_cap.num_data_filters    = control_capsV3.numElementaryfilters;


            if(shim_vdmx[uLoop].is_section_bank_supported == FALSE)
            {
                    core_cap.num_section_filters = SHIM_CONFIG_NUM_SECTION_FILTERS /*control_caps.numSectionfilters*/ - MAX_FILTERS_FOR_VERIFIER;
            }
            else
            {
                     core_cap.num_section_filters = SHIM_CONFIG_NUM_SECTION_FILTERS ;
             /* REVISIT: When CORE is capable of handling more sections we will have to send the max available sectionfilter i.e shim_vdmx[uLoop].total_section_filters */
            }

            demux_group_caps[uLoop].demux_info[vLoop].demux_no = vdemux_no;
/* If required remove the comment


            demux_group_caps[uLoop].demux_info[vLoop].capabilties_ex->num_data_filters = control_caps.numElementaryfilters;
            if(shim_vdmx[uLoop].is_section_bank_supported == FALSE)
            {
                demux_group_caps[uLoop].demux_info[vLoop].capabilties_ex->num_section_filters= control_caps.numSectionfilters - MAX_FILTERS_FOR_VERIFIER;
			if(demux_group_caps[uLoop].demux_info[vLoop].capabilties_ex->num_section_filters>24)
			{
				demux_group_caps[uLoop].demux_info[vLoop].capabilties_ex->num_section_filters = 24;
			}
            }
            else
            {
                demux_group_caps[uLoop].demux_info[vLoop].capabilties_ex->num_section_filters = 24;
            }

*/
            CORESetDemuxCapabilitiesXt(vdemux_no, &core_cap);

            vdemux_no++;

            shim_vdmx[uLoop].ts_channel[vLoop].hdi_caps_mask = hdi_caps_mask;
            /* We got all the data we needed, close the tschannel device*/
            retval =  DEMUX_CLOSE(tschannel_fd);
            if ( -1 == retval )
            {
               DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "DMX CLOSE for tschannel failed");
            }
            vLoop++;
        }


#else /* SHIM_CONFIG_DEMUX_CAPS_REFACTORING */

   if(demux_group_caps[uLoop].demux_info == NULL)
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,SHIM_LOG_ERROR,"Memory not allocated for demuxes ");
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
            return NOT_OK;
        }
        else
        {
            for(count = 0; count < demux_group_caps[uLoop].num_demuxes ; count++)
            {
                int                 tschannel_fd = 0;
                char                tschannel_path[NDS_MAX_DEV_LENGTH];
                DemuxTschannelCaps  caps;
                int                 wLoop = 0;

#ifdef IP_FRONTEND_SUPPORTED
                int num_IP_frontends=0;
#endif
                int num_mem_frontend=0,num_rf_frontends=0;
                uint8_t numSourceConnections=-1;
#ifdef SHIM_DMX_GET_CAPS_HACK
                int8_t         numSourceConnections_new =-1;
                int8_t         numSourceConnections_old =-1;
#endif

#ifdef DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS
		DemuxTschannelCapsV0 capsV0;
		DemuxTschannelCapsV1 capsV1;
		DemuxTschannelCapsEx caps_ex;
#endif


#ifdef PVR_SUPPORTED
                frontend_capable = FALSE;
#endif
                sprintf(tschannel_path, "%s%d%s%d", DEMUX_DEVICE_NAME, uLoop,
                                                    TS_CHANNEL, count);
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Opening a tschannel device at %s", tschannel_path);
                tschannel_fd = DEMUX_OPEN(tschannel_path, O_RDWR);

                if(tschannel_fd <0)
                {
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Failed to open TSChannel:%d on demux :%d err = %d", count,uLoop,errno);
                    return NOT_OK;
                }

#ifdef DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS
			  retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS_EX_VERSIONS, &version);
			  if((retval == -1)||(version==0))
			  {
				  retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS, &caps);
				  if(retval == -1)
				  {
					  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_TSCHANNEL_GET_CAPS failed err = %d", errno);
					  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
					  return NOT_OK;
				  }
				  numSourceConnections = caps.numSourceConnections;
				  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "Caps of tschannel %d of demux group %d follows;", count, uLoop);
                  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "bitrateMax           = %d", caps.bitrateMax);
				  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "numSourceConnections = %d", caps.numSourceConnections);
				  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", caps.transportStreamModes);
			  }
			  else
			  {

				  if(version&DEMUX_TSCHANNEL_CAP_V1)
				  {
					  caps_ex.version = DEMUX_TSCHANNEL_CAP_V1;
					  caps_ex.capabilitySize = sizeof(DemuxTschannelCapsV1);
					  caps_ex.capability = (void *)&capsV1;
				  }
				  else if(version&DEMUX_TSCHANNEL_CAP_V0)
				  {
					  caps_ex.version = DEMUX_TSCHANNEL_CAP_V0;
					  caps_ex.capabilitySize = sizeof(DemuxTschannelCapsV0);
					  caps_ex.capability = (void *)&capsV0;
				  }

				  retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS_EX, &caps_ex);
				  if(retval == -1)
				  {
					  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_TSCHANNEL_GET_CAPS failed err = %d", errno);
					  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
					  return NOT_OK;
				  }
				   if(version&DEMUX_TSCHANNEL_CAP_V1)
				  {
#ifdef SHIM_DMX_GET_CAPS_HACK
                        numSourceConnections_new = capsV1.numSourceConnections; /*THIS IS A HACK numSourceConnections_new should be numSourceConnections.*/
#endif
                        numSourceConnections = capsV1.numSourceConnections;
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "Caps of tschannel %d of demux group %d follows;", count, uLoop);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "features  = %d",capsV1.features);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "bitrateMax           = %d", capsV1.bitrateMax);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "numSourceConnections = %d", capsV1.numSourceConnections);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", capsV1.transportStreamModes);
                    }
                    if(version&DEMUX_TSCHANNEL_CAP_V0)
                    {
#ifdef SHIM_DMX_GET_CAPS_HACK
                        numSourceConnections_new = capsV0.numSourceConnections;/*THIS IS A HACK numSourceConnections_new should be numSourceConnections.*/
#endif
                        numSourceConnections = capsV0.numSourceConnections;
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "Caps of tschannel %d of demux group %d follows;", count, uLoop);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "bitrateMax           = %d", capsV0.bitrateMax);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "numSourceConnections = %d", capsV0.numSourceConnections);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", capsV0.transportStreamModes);
                    }
#ifdef SHIM_DMX_GET_CAPS_HACK
                    retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS, &caps);
                    if(retval == -1)
                    {
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_TSCHANNEL_GET_CAPS failed err = %d", errno);
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
                    }
                    else
                    {
                            numSourceConnections_old= caps.numSourceConnections;
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "Caps of tschannel %d of demux group %d follows;", count, uLoop);
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "bitrateMax           = %d", caps.bitrateMax);
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "numSourceConnections = %d", caps.numSourceConnections);
                            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", caps.transportStreamModes);
                  }

                   if(numSourceConnections_old==-1)
                    {
                        numSourceConnections = numSourceConnections_new;
                    }
                    else
                    {
                        numSourceConnections = numSourceConnections_old;
                        if(numSourceConnections_new !=numSourceConnections_old)
                            {
                             DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "THIS IS DRIVER BUG. PLEASE GET IT RECTIFIED");
                            }
                    }
#endif
              }
#else
                    retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_TSCHANNEL_GET_CAPS, &caps);
              if(retval == -1)
              {
                  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_TSCHANNEL_GET_CAPS failed err = %d", errno);
                  DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
                  return NOT_OK;
              }
              numSourceConnections = caps.numSourceConnections;
              DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "Caps of tschannel %d of demux group %d follows;", count, uLoop);
              DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "bitrateMax           = %d", caps.bitrateMax);
              DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "numSourceConnections = %d", caps.numSourceConnections);
              DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "transportStreamModes = 0x%x", caps.transportStreamModes);
#endif

                /* Initialise the semaphores for this tschannel device */
                shim_vdmx[uLoop].ts_channel[count].es_sem   = OSSemCreate(1);
                shim_vdmx[uLoop].ts_channel[count].sect_sem = OSSemCreate(1);
                shim_vdmx[uLoop].ts_channel[count].chunk_input_hw_id = -1;
                demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability=0;
            while(wLoop < numSourceConnections)
            {
                /* Get the source connections possible */
                ConnectionName conn_name;
                char           device_name[NDS_MAX_DEV_LENGTH];
                char           *temp_ptr = NULL;
                int            temp_int  = 0;
                char           dmx_chunk_path[NDS_MAX_DEV_LENGTH];


                conn_name.connectionIndex   = (uint8_t)wLoop;
                conn_name.device.name       = device_name;
                conn_name.device.length     = NDS_MAX_DEV_LENGTH;

                retval = DEMUX_CONFIG_IOCTL(tschannel_fd, DEMUX_GET_SOURCE_CONNECTION_NAME, &conn_name);
                if(retval == -1)
                {
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "IOCTL DEMUX_GET_SOURCE_CONNECTION_NAME failed err = %d", errno);
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "returning NOT_OK");
                    return NOT_OK;
                }

                DEMUX_DBG(FEATURE_DMX_CONFIG, DMX_MIL, "Connection index = %d, name = %s", wLoop, conn_name.device.name);

                 if((temp_ptr = strstr(conn_name.device.name, DMX_TUNER_PATH)))
                 {
                    /* Means the connection name is equal to the tuner path*/
                    temp_ptr += strlen(DMX_TUNER_PATH);
                    temp_int  = atoi(temp_ptr);
                    if(num_rf_frontends < SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS)
                    {
                        demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|= DMCX_FRONTEND;
#ifdef SHIM_CONFIG_DUAL_MODE_CABLE_ATSC_T_TUNER_SUPPORT /* Dual mode tuner-CJH */
				if(count==0)
				{
                    if(temp_int==0)
                    {
					demux_group_caps[uLoop].demux_info[count].capabilties_ex->rf_frontends[num_rf_frontends]=0;
                     }
				}
				else
				{
					if(temp_int==1)
					{
                        demux_group_caps[uLoop].demux_info[count].capabilties_ex->rf_frontends[num_rf_frontends]= temp_int;
					}
				}
#else
				demux_group_caps[uLoop].demux_info[count].capabilties_ex->rf_frontends[num_rf_frontends]= temp_int;
#endif
                    }
                     DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Tuner Device Number is %lu",demux_group_caps[uLoop].demux_info[count].capabilties_ex->rf_frontends[num_rf_frontends]);
                    num_rf_frontends++;
#ifdef PVR_SUPPORTED
                    frontend_capable = TRUE;
#endif
                }


                sprintf(dmx_chunk_path, "%s%d%s", DEMUX_DEVICE_NAME, uLoop, CHUNK_INPUT);
                if((temp_ptr = strstr(conn_name.device.name, dmx_chunk_path)))
                {
                    /* Means the connection name is equal to the chunk input path*/
                    demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|= DMCX_HDPLAYBACK;
                    /*This checking is now always needed to configure the chunkinput dynamically based on availability*/
                    temp_ptr += strlen(dmx_chunk_path);
                    temp_int  = atoi(temp_ptr);

                    if(temp_int < SHIM_MAX_NUM_CHUNK_INPUTS)
                    {
                        /*Updating the number of the chunk inputs in the vdemux device*/
                        if ( -1 == shim_vdmx[uLoop].chunk_input_device[temp_int].chunk_input_hardware_id )
                        {
                            shim_vdmx[uLoop].chunk_input_device[temp_int].chunk_input_hardware_id = temp_int;
                            ++shim_vdmx[uLoop].nb_chunk_inputs;
                                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Connection name : %s chunk_input_hardware_id:%d  added to the chunkinput caps nb_chunk_inputs:%d",conn_name.device.name,temp_int,shim_vdmx[uLoop].nb_chunk_inputs);

                        }
                        if(num_mem_frontend<SHIM_MAX_NUM_CHUNK_INPUTS)
                        {
                            demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|=DMCX_MEMORY_FRONTEND;
                            demux_group_caps[uLoop].demux_info[count].capabilties_ex->memory_frontends[num_mem_frontend]= temp_int;
				num_mem_frontend++;
                         }

                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Chunk Input Device Number is %lu",demux_group_caps[uLoop].demux_info[count].capabilties_ex->memory_frontends[num_mem_frontend]);
                  }

#ifdef PVR_SUPPORTED
                    frontend_capable = TRUE;
#endif
                }
#ifdef IP_FRONTEND_SUPPORTED
                if((temp_ptr = strstr(conn_name.device.name, DMX_IPFRONT_PATH)))
                {
                    /* Means the connection name is equal to the tuner path*/
                    temp_ptr += strlen(DMX_IPFRONT_PATH);
                    temp_int  = atoi(temp_ptr);
                    if(num_IP_frontends<SHIM_MAX_IP_FRONT_ENDS)
                     {
                          demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|=DMCX_IP_FRONTEND;
                          demux_group_caps[uLoop].demux_info[count].capabilties_ex->ip_frontends[num_IP_frontends]= temp_int;
                     }
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Chunk Input Device Number is %lu",demux_group_caps[uLoop].demux_info[count].capabilties_ex->ip_frontends[num_IP_frontends]);
                    num_IP_frontends++;

#ifdef PVR_SUPPORTED
                    frontend_capable = TRUE;
#endif

                }
#endif   /* IPFRONT_END_SUPPORTED */
                if(MAX_NUM_TPID_FILTERS > 0)
                {
                    demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|= DMCX_PIDFILTER;
                }
                if(control_capsV3.numDescramblers > 0)
                {
                   demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|= DMCX_DESCRAMBLE;
                }
                if(control_capsV3.numSectionfilters > 0)
                {
                    demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|= DMCX_SECTFILTER;
                    demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|= DMCX_HARDWARE_CRC;
#ifdef NEGATIVE_FILTERING_SUPPORTED
                    demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|= DMC_SECTFILTER_NEGATIVE;
#endif
                }
                if(control_capsV3.elementaryfilterModes & (DEMUX_ELEMENTARYFILTER_MODE_ES
                    | DEMUX_ELEMENTARYFILTER_MODE_PES))
                {
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Demux group  = %d, Tschannel no: %d Supported ES filter nodes : 0x%x ",uLoop,count,control_capsV3.elementaryfilterModes);
                    /* Include other decoder numbers, based on project needs*/

#ifdef SHIM_CONFIG_DUAL_MODE_CABLE_ATSC_T_TUNER_SUPPORT /* Dual mode tuner-CJH */
                    if (count!= 1)
                    {
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Tuner[%d]: capable of connecting to decoder tschannel[%d] sourceConnection[%d]\n", temp_int,  count, wLoop);

                       demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability  |= DMCX_DECODER ;
                        for(temp_int=0;temp_int<MAX_NUM_AV_DECODERS;temp_int++)
                        {
                            demux_group_caps[uLoop].demux_info[count].capabilties_ex->decoders[temp_int]=temp_int;
                        }
                    }
                    else
                    {
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Tuner[%d]: Null Consumer - Not capable of connecting to decoder tschannel[%d] sourceConnection[%d]\n",temp_int,  count, wLoop);
                    }
#else
                      demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability |= DMCX_DECODER;
                    for(temp_int=0;temp_int<MAX_NUM_AV_DECODERS;temp_int++)
                    {
                        demux_group_caps[uLoop].demux_info[count].capabilties_ex->decoders[temp_int]=temp_int;
                    }
    #endif /*!SHIM_CONFIG_DUAL_MODE_CABLE_ATSC_T_TUNER_SUPPORT*/
                    }
                    wLoop++;
                }
/*reporting the demux capability for clearing the PIDs */
                    demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability  |= DMC_CLEAR_PID;

#ifdef PVR_SUPPORTED

                    if((TRUE == frontend_capable) && (shim_vdmx[uLoop].nb_remux_dev > 0))
                    {
#ifdef SHIM_CONFIG_PREF_DEMUX_FOR_RECORDING
			if( uLoop==SHIM_CONFIG_PREF_DEMUXGROUP_FOR_RECORDING && count==SHIM_CONFIG_PREF_DEMUX_FOR_RECORDING)
#endif
			{
                           demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability  |= DMCX_HDRECORD;
                        }
                        shim_vdmx[uLoop].ts_channel[count].remux_no = SHIM_INVALID_REMUX_ID;
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "Tschannel[%d].remux_no:%d",
                            count, shim_vdmx[uLoop].ts_channel[count].remux_no);
                    }
#endif
            /*At the most we might be needing 5 es filter
             * 1 - Audio decoder
             * 1 - Video decoder
             * 1 - Clock filter
             * 1 - PES filtering
             * 1 - Teletext filtering
             */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
                demux_group_caps[uLoop].demux_info[count].capabilties_ex->reserved_for_live_via_swtsp = FALSE;
                if((f_reserved_vdemux_for_live_via_swtsp == -1) && (demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability & DMCX_HDPLAYBACK))
                {
                    f_reserved_vdemux_for_live_via_swtsp = vdemux_no;
                    demux_group_caps[uLoop].demux_info[count].capabilties_ex->reserved_for_live_via_swtsp = TRUE;
                    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MIL, "Reserved vdemux for live from swtsp = %d demux group no = %d  Tschannel = %d",
                                                                    f_reserved_vdemux_for_live_via_swtsp,uLoop, count  );
                }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

                demux_group_caps[uLoop].demux_info[count].demux_no = vdemux_no;

                demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_data_filters = control_capsV3.numElementaryfilters;
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Data Filters reported are %d, demux number is %d", demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_data_filters,vdemux_no);
                if(shim_vdmx[uLoop].is_section_bank_supported == FALSE)
                {
                    demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_section_filters= control_capsV3.numSectionfilters ;
                    /*
                        "SHIM_CONFIG_NUM_SECTION_FILTERS This macro was introduced for zapper boxes which reported 32 section filters and
                        all the section filters were utilised than restricting it to 24 "
                    */
                    if(demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_section_filters> SHIM_CONFIG_NUM_SECTION_FILTERS )
                    {
                        demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_section_filters = SHIM_CONFIG_NUM_SECTION_FILTERS-MAX_FILTERS_FOR_VERIFIER;
                    }
                    else
                    {
                        demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_section_filters -= MAX_FILTERS_FOR_VERIFIER;
                    }
                }
                else
                {
                    demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_section_filters= SHIM_CONFIG_NUM_SECTION_FILTERS ;
                }
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Section Filters reported %d, demux number is %d", demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_section_filters,vdemux_no);
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Capabilities reported %lu, demux number is %d", demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability,vdemux_no);
                vdemux_no++;


                shim_vdmx[uLoop].ts_channel[count].hdi_caps_mask =demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability;
                /* We got all the data we needed, close the tschannel device*/
                retval =  DEMUX_CLOSE(tschannel_fd);
                if ( -1 == retval )
                {
                   DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "DMX CLOSE for tschannel failed");
                }

            }
        }

#endif /*  SHIM_CONFIG_DEMUX_CAPS_REFACTORING  */




                 /* REVISIT: When CORE is capable of handling more sections we will have to send the max available sectionfilter i.e shim_vdmx[uLoop].total_section_filters */


        /* Close the  control device as its not needed anymore*/
        retval = DEMUX_CLOSE(control_fd);
        if ( -1 == retval )
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "DMX CLOSE for demux control failed");
        }

        shim_vdmx[uLoop].ts_sem = OSSemCreate(1);
        if(!shim_vdmx[uLoop].ts_sem)
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "ts sem creation failed!!");
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "Returning NOT_OK");
            return NOT_OK;
        }
        shim_vdmx[uLoop].tpid_sem = OSSemCreate(1);
        if(!shim_vdmx[uLoop].tpid_sem)
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "tpid sem creation failed!!");
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "Returning NOT_OK");
            return NOT_OK;
        }
        uLoop++;
    }
    for (uLoop=0;uLoop<MAX_NUM_DEMUX_GROUPS;uLoop++)
    {
        int num_rf_frontends=0;
        int num_mem_frontend =0;
#ifdef IP_FRONTEND_SUPPORTED
        int num_ip_frontends =0;
#endif
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Demux Group[%d], number of demuxes[%d]",uLoop,demux_group_caps[uLoop].num_demuxes);
        for(count=0;count<demux_group_caps[uLoop].num_demuxes;count++)
        {
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Demux/TSChannel number[%d]",demux_group_caps[uLoop].demux_info[count].demux_no);
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Number of section filters[%d]", demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_section_filters );
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Number of data filters[%d]",demux_group_caps[uLoop].demux_info[count].capabilties_ex->num_data_filters );
            DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Demux capability [%lu]",demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability );
            for(num_rf_frontends=0;num_rf_frontends < SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;num_rf_frontends++)
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"RF Fronteds available[%lu]",demux_group_caps[uLoop].demux_info[count].capabilties_ex->rf_frontends[num_rf_frontends]);
                if(demux_group_caps[uLoop].demux_info[count].capabilties_ex->rf_frontends[num_rf_frontends]==-1)
                    break;
            }
            for(num_mem_frontend=0;num_mem_frontend < SHIM_MAX_NUM_CHUNK_INPUTS;num_mem_frontend++)
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"Memory Fronteds available[%lu]",demux_group_caps[uLoop].demux_info[count].capabilties_ex->memory_frontends[num_mem_frontend]);
                if(demux_group_caps[uLoop].demux_info[count].capabilties_ex->memory_frontends[num_mem_frontend]==-1)
                {
#ifdef SHIM_NONTS_ON_PLATFORM_WITHOUT_CHUNKINPUT_DEVICE

                    /* Enable only for platforms which DOES NOT support CHUNKINPUT_DEVICE*/
                    /* This loop assigns capability for MEMORY_FRONTEND to  all demux devices on demuxgroup 0 */
                    /* demux_group_caps[0].demux_info[0 - num_demuxes in the group].capabilties_ex*/
                    /* NOTE: This is a workaround to minimize changes across SHIM and CORE */

                    if((uLoop == 0) /*demux_group*/
                        && (num_mem_frontend == 0) )
                    {
                        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"%s: DUMMY MEMORY_FRONTEND: demux_group_caps[%d].demux_info[%d]",__FUNCTION__,uLoop, count);
                        demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|=DMCX_MEMORY_FRONTEND;
                        demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability|=DMC_HDPLAYBACK;
                        demux_group_caps[uLoop].demux_info[count].capabilties_ex->memory_frontends[num_mem_frontend]= 0;
                        shim_vdmx[uLoop].ts_channel[count].hdi_caps_mask =demux_group_caps[uLoop].demux_info[count].capabilties_ex->capability;
                        num_mem_frontend++;
                     }
#endif

                    break;
                }
            }
#ifdef IP_FRONTEND_SUPPORTED
            for(num_ip_frontends=0;num_ip_frontends < SHIM_MAX_IP_FRONT_ENDS;num_ip_frontends++)
            {
                DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG,"IP Fronteds available[%lu]",demux_group_caps[uLoop].demux_info[count].capabilties_ex->ip_frontends[num_ip_frontends]);
                if(demux_group_caps[uLoop].demux_info[count].capabilties_ex->ip_frontends[num_ip_frontends]==-1)
                    break;
            }
#endif

        }

    }

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    f_swtsp_param.tuner_dmxout_fd         = -1;
    f_swtsp_param.tuner_dmx_remux_fd      = -1;
    f_swtsp_param.decoder_dmx_chunkinput_fd = -1;
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

    CORESetDemuxGroupCapabilities(MAX_NUM_DEMUX_GROUPS,demux_group_caps);

    /* Create the section task */
    if((os_err = (UBYTE)OSAddTask(SectionTask, 48, NULL, 0)) != OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Unable to create section task!!");
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    ttmlSem = OSSemCreate(1);
    if(!ttmlSem)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG, DMX_ERR, "ttml sem creation failed!!");
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    ttmlDisableSem = OSSemCreate(1);
    if(!ttmlDisableSem)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG, DMX_ERR, "ttmlDisableSem  creation failed!!");
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    if((os_err = (UBYTE)OSAddTask(PesDataTask, 130, NULL, 0)) != OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_ERR, "Unable to create pes data task!!");
        DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_IMP_MSG, "End of demux initialisation");
    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_XIT, "Returning OK");
    return OK;
}

void SHIM_CopyDemuxControlV2ToV3(DemuxControlCapsV2 *demuxcontrolv2,DemuxControlCapsV3 *demuxcontrolv3)
{
   demuxcontrolv3->bitrateTransportStreamsMax = demuxcontrolv2 ->bitrateTransportStreamsMax;
   demuxcontrolv3->descramblerKeyLength = demuxcontrolv2->descramblerKeyLength;
   demuxcontrolv3->elementaryfilterModes = demuxcontrolv2->elementaryfilterModes;
   demuxcontrolv3->functionalityMask = demuxcontrolv2->functionalityMask;
   demuxcontrolv3->numDescramblers = demuxcontrolv2->numDescramblers;
   demuxcontrolv3->numElementaryfilters = demuxcontrolv2->numElementaryfilters;
   demuxcontrolv3->numExternalTransportStreamsMax = demuxcontrolv2->numExternalTransportStreamsMax;
   demuxcontrolv3->numInternalTransportStreamsMax = demuxcontrolv2->numInternalTransportStreamsMax;
   demuxcontrolv3->numSectionfilters = demuxcontrolv2->numSectionfilters;
   demuxcontrolv3->numSectionFiltersPerTpidMax = demuxcontrolv2->numSectionFiltersPerTpidMax;
   demuxcontrolv3->numTpidsPerDescramblerMax = demuxcontrolv2->numTpidsPerDescramblerMax ;
   demuxcontrolv3->numTransportStreamsMax = demuxcontrolv2->numTransportStreamsMax;

   return;
}

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
static HDI_STATUS SHIMDemuxRouteLiveViaSwtsp(
                                             DEVICE_NO vdemux_id,
                                             XCONNECTION xconnection)
{

    int                 tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL  *tschannel = NULL;
    int t_cons_type;
    char device_path[NDS_MAX_DEV_LENGTH] = { 0 };
    int  result = OK;
    HDI_STATUS retval = OK;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_ENTRY, "DEVICE_CHAIN Reserved rb  vdemux_id    = %d"
                      "xconnection  = %d\n",
                       vdemux_id, xconnection);

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    /* We don' t need any semaphore protection because,
     * the route and unroute fuctions are called on
     * the same thread context
     */
    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);


    if(!(tschannel->hdi_caps_mask & (DMCX_HDPLAYBACK)))
    {
        DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Returning HARWARE_RESTRICTION");
        retval = HARDWARE_RESTRICTION;
    }
    else
    {
            char        chunk_path[NDS_MAX_DEV_LENGTH];
            DeviceName  source;
            int chunkinput_index = -1;


            chunkinput_index = SHIM_GetFreeChunkInputByTschannel(dmx_group_no, tschannel_no);

            if ( -1 != chunkinput_index )
            {
                sprintf(chunk_path, "%s%d%s%d", DEMUX_DEVICE_NAME, dmx_group_no, CHUNK_INPUT
                    , shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id);

                shim_vdmx[dmx_group_no].ts_channel[tschannel_no].chunk_input_hw_id = shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id;
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                    "Failed to get free chunkinput for xconnection:%d dmx_group_no:%d tschannel_no:%d ",xconnection,dmx_group_no,tschannel_no );
                retval = NOT_OK;
            }

        if (0 != (result = iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_OUTPUT, device_path)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "Demux Output device_path %s", device_path);

            f_swtsp_param.tuner_dmxout_fd = DEMUX_OPEN (device_path, O_RDWR);
            if (f_swtsp_param.tuner_dmxout_fd == -1)
            {
                result = NOT_OK;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "TUNER_DMXOUT: Device open failed");
            }
        }

        if (0 != (result = iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_REMUX, device_path)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "Muxer device_path %s", device_path);

            /* Remux device opened in shim_record_device_open itself, This extra call to
             * iCDIP_open api will reference count and get remux fd of already opened
             * remux device. To avoid extern fd this extra call is used
             */
            f_swtsp_param.tuner_dmx_remux_fd = MUXER_OPEN (device_path, O_RDWR);
            if (f_swtsp_param.tuner_dmx_remux_fd == -1)
            {
                result = NOT_OK;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_REMUX: device open failed");
            }
        }

        if (0 != (result = iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_CHUNK_INPUT, device_path)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "Chunk Input device_path %s", device_path);

            f_swtsp_param.decoder_dmx_chunkinput_fd = DEMUX_OPEN (device_path, O_RDWR);
            if (f_swtsp_param.decoder_dmx_chunkinput_fd == -1)
            {
                result = NOT_OK;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_CHUNKINPUT: device open failed");
            }
            else
            {
                if( OK != SHIM_SwtspGetChunkInputCaps(f_swtsp_param.decoder_dmx_chunkinput_fd))
                {
                    memset(&f_swtsp_param.chunk_config_info, 0x00, sizeof(CHUNK_CONFIG_INFO));
                    DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, " SHIM_SwtspGetChunkInputCaps failed fd{%d} "
                                                           , f_swtsp_param.decoder_dmx_chunkinput_fd);
                }
            }
        }

        if (OK == result)
        {
            if (OK != (result = SHIM_ConfigureTunerDmxOut ()))
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "SHIM_ConfigureTunerDmxOut Failed");
            }

            if (OK != (result = SHIM_ConfigureDecoderDmxIn ()))
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "SHIM_ConfigureTunerDmxOut Failed");
            }
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DAI_SDK SWTSP Device open Failed");
        }

            /* Open and attach the ts channel */
            source.name     = chunk_path;
            /* device name length should be  passed always including null character as per CDI spec*/
            source.length   = strlen(chunk_path) + 1;

            if(dmx_tschannel_open_attach(dmx_group_no, tschannel_no, xconnection, DEMUX_TS_MODE_MPEG,
                                           &source) != SHIM_DMX_OK)
            {
                DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
                retval = NOT_OK;
            }
       }

    return retval;
}
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
static HDI_STATUS SHIMDmxRouteConfigureSwtsp(DEVICE_NO vdemux_id,
                                             XCONNECTION xconnection)
{
    HDI_STATUS retval = OK;

    if( (retval = shim_record_device_open(vdemux_id, FALSE, TRUE))!= NOT_OK)
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_DEBUG_LOW, "Record device open is successfull");
    }
    else
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_ERROR, "Record device open not successfull");
    }

    if( SHIMDemuxRouteLiveViaSwtsp(SHIM_GetReservedDemuxForLiveViaSWTSP(),
                                   xconnection) != OK )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "SHIMDemuxRouteLiveViaSwtsp failed");
    }

    if( (retval = shim_record_device_prepare(vdemux_id))!= NOT_OK)
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_DEBUG_LOW, "SWTSP Record device configure is successful");
    }
    else
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_ERROR, "SWTSP Record device configure is not successful");
    }

    return retval;
}
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */


/********************************************************************************/
/*  FUNCTION    :   SHIMDemuxRouteXt()                                           */
/*  DESCRIPTION :   This function allows core to specify the routing of the     */
/*                  data from a source via the demultiplexer to a destination   */
/*  INPUTS      :   vdemux_id   :   Identifies the demux device to configure    */
/*                  xconnection :   The xconnection to associate with this      */
/*                                  demultiplexer   device and its associated   */
/*                                  hardware filters                            */
/*                  prod_type   :   Identifies the type of device that produces */
/*                                  the data (example: frontend or file )       */
/*                  prod_device :   Identifies the device of type prod_type     */
/*                                  that produces data                          */
/*                  cons_type   :   Identifies the type of the device that      */
/*                                  consumes the data                           */
/*                  cons_device :   Identifies the device of type cons_type     */
/*                                  that consumes data                          */
/*  VALID RANGE :   vdemux_id   :   0 to (number of demultiplexers -1)          */
/*                  prod_device :   0 to (number of devices of particular type, */
/*                                  zero when the producer is a file            */
/*                  cons_device :   0 to (number of devices of particular type, */
/*                                  zero when the consumer is a file            */
/*  OUTPUTS     :   None.                                                       */
/*  RETURNS     :   HDI_STATUS                                                  */
/*                  OK - Success.                                               */
/*                  NOT_OK                                                      */
/*                  PARAMETER_ERROR                                             */
/*                  HARDWARE_RESTRICTION                                        */
/*  NOTES       :   None.                                                       */
/*  Called By   :   Core.                                                       */
/********************************************************************************/
static HDI_STATUS SHIMDemuxRouteXt(
                            DEVICE_NO vdemux_id,
                            XCONNECTION xconnection,
                            PRODUCER_DEV_TYPE prod_type,
                            DEVICE_NO prod_device,
                            CONSUMER_DEV_TYPE cons_type,
                            DEVICE_NO cons_device
                           )
{
    int                 tschannel_no = 0, dmx_group_no = 0, tuner_device_no = 0,device_num=0,device_no=0;
    SHIM_DMX_TSCHANNEL  *tschannel = NULL;
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    FRONTEND_TYPE type;
    UBYTE feIndex = SHIM_INVALID_FE_INDEX;
#else
    FRONTEND_TYPE_EX type;
#endif

    int t_cons_type;
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
	XCONNECTION temp_xconn = 0;
#endif
#ifdef IP_FRONTEND_SUPPORTED
    unsigned long IP_FE_mode = 0;
#endif
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE  t_prod_dev_type;
    PRODUCER_DEV_SUB_TYPE t_prod_sub_type;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
    HDI_STATUS retval = OK;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_ENTRY, "DEVICE_CHAIN vdemux_id    = %d, "
                      "xconnection  = %d\n"
                      "prod_type    = %d\n"
                      "prod_device  = %d\n"
                      "cons_type    = %d\n"
                      "cons_device  = %d",
                       vdemux_id, xconnection, prod_type,
                       prod_device, cons_type, cons_device);

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

      t_cons_type = cons_type;
    /* We don' t need any semaphore protection because,
     * the route and unroute fuctions are called on
     * the same thread context
     */
    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);

    if(tschannel->isRouted)
    {
#ifndef SHIM_CONFIG_DEMUX_SHARING_SUPPORT
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "Demux already routed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "returning OK");
        return OK;
#else
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "Demux already routed and Needs to be shared ");

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: IRIS_DATA_FILTER_ON_SCD_XCONN demux share handling */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        /* LDAI_SCD xconnection has cons_type CDT_PES_FILTER but can share DEMUX
           with LIVE (CDT_DECODER) and RECORD (CDT_FILE). We consider LIVE and
           RECORD as the MAIN xcon and SCD is sharing with MAIN if possible.
           So always keep shared cons_type value to be cons_type of MAIN xcon */
        if ((cons_type != CDT_PES_FILTER) && (tschannel->cons_type != cons_type))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MIL, "vdemux_id %d: changing cons_type from %d to %d",
                      vdemux_id, tschannel->cons_type, cons_type);
            tschannel->cons_type = cons_type;
        }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifndef SHIM_NSK_2_0_SUPPORT
        /* If there is no ICAM device allocated yet, then allocate it if needed */
        if (SHIM_INVALID_ICAM_DEVICE_GROUP_ID == tschannel->icam_device_group_id)
        {
            retval = SHIM_AllocateICAMdevice(xconnection, prod_type, prod_device,
                                             cons_type, dmx_group_no, tschannel);
            if (retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "XCON %u: SHIM_AllocateICAMdevice() failed retval:%d",
                          xconnection,retval);
                return retval;
            }
        }
        else
        {
            /* If there is a valid ICAM device allocated, then increment user count.
               We do not allocate ICAM device for LDAI_SCD xconnection since there
               is no scrambling involved and also CORE does not use LDAI_SCD as
               global/common SI tables xcon */
            if (t_cons_type != CDT_PES_FILTER) /* SCD xconnection does not use ICAM */
            {
                shim_vdmx[dmx_group_no].icam_data[tschannel->icam_device_group_id].userCount++;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_IMP_MSG,
                          "XCON %u: icam_device_group_id %d, userCount increased to %d",
                          xconnection, tschannel->icam_device_group_id,
                          shim_vdmx[dmx_group_no].icam_data[tschannel->icam_device_group_id].userCount);
            }
        }
#endif /* !SHIM_NSK_2_0_SUPPORT */

     /* BEGIN_IRIS_LIVE_SWTSP */
     /* PURPOSE: tschannel->xconn is used in SWTSP to determine the current Live is IRIS service or not.
                 For example, IsPidSet() uses the tschannel->xconn to check whether it is IRIS service
                 during the decoder start (SHIMStartVideoXt). If the xcon is not updated means it will
                 hold the previous xconnection and it will lead to misbehave in SWTSP platforms */
#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined (IRIS_LIVE_SWTSP)
        /* During demux sharing, need to update the active xconn details in selected tschannel struct.
         * otherwise tschannel struct having destroyed previous xconn details and it will leads to misbehave
         * in SHIM if use the xconn details assigned in tschannel struct.
         */
        if (TRUE == XCIsLiveSubstitutionAvailable(xconnection))
        {
            tschannel->prod_device = prod_device;
            tschannel->cons_device = cons_device;
            tschannel->prod_type   = prod_type;
            tschannel->cons_type   = t_cons_type;
            tschannel->xconn       = xconnection;
        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || IRIS_LIVE_SWTSP */
    /* END_IRIS_LIVE_SWTSP */

        tschannel->num_shares++;
        return OK;
#endif
    }

    tschannel->prod_device = prod_device;
    tschannel->cons_device = cons_device;
    tschannel->prod_type   = prod_type;
    tschannel->cons_type   = t_cons_type;
    tschannel->xconn         = xconnection;

#ifdef SHIM_TRANSCODING_FEATURE
if((cons_type == CDT_DECODER_TO_DRM_TO_NETWORK) || (cons_type == CDT_DECODER_TO_DRM_TO_FILE))
{
	tschannel->cons_device = cons_device = SHIM_GetLogicalDecoderFromXconn(xconnection);
}
#endif /* SHIM_TRANSCODING_FEATURE */

    /*Get the producer subtype for the HTTP player related playbacks*/
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
     retval = COREGetProducerDevInfo(
                    xconnection,
                    &t_prod_dev_type,
                    &t_prod_sub_type );

    if ( retval != OK )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "xconnection:%d COREGetProducerDevInfo failed retval:%d", xconnection,retval);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "ProducerDevInfo t_prod_dev_type:%d t_prod_sub_type:%d",t_prod_dev_type,t_prod_sub_type);
    }
#endif /* #if (defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK)) */

#ifndef SHIM_NSK_2_0_SUPPORT
    retval = SHIM_AllocateICAMdevice(xconnection, prod_type, prod_device,
                                     cons_type, dmx_group_no, tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "XCON %u: SHIM_AllocateICAMdevice() failed retval:%d",
                  xconnection,retval);
        return retval;
    }
#endif /* !SHIM_NSK_2_0_SUPPORT */

#ifndef SHIM_NSK_2_0_SUPPORT
#ifdef IP_FRONTEND_SUPPORTED
#ifndef SHIM_IP_REFACTORING
    if (t_prod_sub_type ==PRODUCER_DEV_SUB_TYPE_IPSTREAMING) /* ( prod_type ==PDT_IPFRONTEND ) */
#else
    if  ( prod_type == PDT_IPFRONTEND )
#endif /* SHIM_IP_REFACTORING */
    {
        if(getIPFEConfiguredMode(prod_device,&IP_FE_mode) != OK)
        {
            retval = SHIM_ResetICAMdeviceUserInfo( tschannel, dmx_group_no );
            if ( OK != retval )
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"SHIM_ResetICAMdeviceUserInfo failed tschannel:0x%x  dmx group no:%d",tschannel,dmx_group_no);
            }
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"***SetDecoderConsumerPids getIPFEConfiguredMode function call failed for xconnection %d",shim_vdmx[vdemux_id].ts_channel->xconn);
            return NOT_OK;
        }
    }
#endif /* IP_FRONTEND_SUPPORTED */
#endif /* !SHIM_NSK_2_0_SUPPORT */

    /* Check for the producer type */
    switch(prod_type)
    {
        case PDT_SATFRONTEND:
        case PDT_CABLEFRONTEND:
        case PDT_DTTVFRONTEND:
        {
            device_num = SHIM_GetTypeMapIndex(prod_type, prod_device);

            if ( -1 != device_num )
            {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                  if ( FALSE == typeMap[device_num].bIsPluggable )
#else
		if(FALSE==gTunerInfo[device_num].isPluggable)
#endif
                  {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                        if(!(tschannel->hdi_caps_mask & DMC_FRONTEND))
#else
			   if(!(tschannel->hdi_caps_mask&DMCX_FRONTEND))
#endif
                        {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Prod type %d is not supported", prod_type);
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
                            retval = HARDWARE_RESTRICTION;
                        }
                        else
                        {
                            char        tuner_path[NDS_MAX_DEV_LENGTH] = "\0";
                            DeviceName  source;

                            if(prod_type == PDT_SATFRONTEND)
                            {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                                type = SHIM_SATELLITE_FE;
                                /* Check whether the prod_device number is supported or not */
                                if(!(tschannel->hdi_caps_mask & (DMC_SAT_FRONTEND_0 << prod_device)))
                                {
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Satellite Producer device ID is not supported");
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
                                    retval = HARDWARE_RESTRICTION;
                                }
#else   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
				type=FRONTEND_SATELLITE;
					if(gTunerInfo[device_num].satFeIndex==-1)
					{
						DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Satellite Producer device ID is not supported");
						DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
						retval = HARDWARE_RESTRICTION;
					}
#endif    /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                            }
                            else if(prod_type == PDT_CABLEFRONTEND)
                            {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                                 type = SHIM_CABLE_FE;
                                /* Check whether the prod_device number is supported or not */
                                if(!(tschannel->hdi_caps_mask & (DMC_CABLE_FRONTEND_0 << prod_device))){
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Cable Producer device ID is not supported");
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
                                      retval = HARDWARE_RESTRICTION;
                                }
#else  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
				type = FRONTEND_CABLE;
				if(gTunerInfo[device_num].cableFeIndex==-1)
				{
					DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Satellite Producer device ID is not supported");
					DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
					retval = HARDWARE_RESTRICTION;
				}
#endif		 /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                            }
                            else
                            {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                                type = SHIM_TERRESTRIAL_FE;
                                if(!(tschannel->hdi_caps_mask & (DMC_DTTV_FRONTEND_0 << prod_device)))
                                {
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Terrestrial Producer device ID is not supported");
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
                                    retval = HARDWARE_RESTRICTION;
                                }
#else    /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
					type = FRONTEND_TERRISTRIAL;
					if(gTunerInfo[device_num].TerrFeIndex==-1)
                            {
						DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Satellite Producer device ID is not supported");
						DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
						retval = HARDWARE_RESTRICTION;
					}
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
                            }

                            if (retval == OK )
                            {
#ifndef    SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                                for(device_num=0;device_num<SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;device_num++)
                                {
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG,
                                            "type[%d] typeMap.type[%d] device_num[%d] prod_device[%d] indexWithinFEType[%d]\n",
                                            type, typeMap[device_num].type, device_num, prod_device,typeMap[device_num].indexWithinFEType);

                                    if (type & typeMap[device_num].type)
                                    {
                                        switch(type)
                                        {
                                            case SHIM_SATELLITE_FE:
                                                feIndex = (typeMap[device_num].indexWithinFEType & SHIM_BYTE_MASK_FE_INDEX);
                                                break;
                                            case SHIM_CABLE_FE:
                                                feIndex = ((typeMap[device_num].indexWithinFEType >> SHIM_CABLE_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX);
                                                break;
                                            case SHIM_TERRESTRIAL_FE:
                                                feIndex = ((typeMap[device_num].indexWithinFEType >> SHIM_TERRESTRIAL_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX);
                                                break;

                                            case SHIM_INVALID_FE:
                                            default:
                                                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                                                        "Invalid type[%d]! typeMap.type[%d] device_num[%d] prod_device[%d] indexWithinFEType[%d]\n",
                                                        type, typeMap[device_num].type, device_num, prod_device,typeMap[device_num].indexWithinFEType);

                                                break;
                                        }

                                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG,
                                                "feIndex[%d] device_num[%d] type[%d] prod_device[%d]\n", feIndex, device_num,type, prod_device );

                                        if (prod_device == feIndex)
                                        {
                                             tuner_device_no =typeMap[device_num].device_num;
                                             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "tuner_device_no[%d] type[%d] typeMap[%d].type:[%d]",
                                                tuner_device_no, type, device_num, typeMap[device_num].type);
                                             break;
                                        }
                                    }
                                    else
                                    {
                                         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "TYPE is not matched!! type[%d] device_num[%d]typeMap.type:[%d]",
                                            type, device_num, typeMap[device_num].type);
                                    }
                                }
#else
                                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG,
                                        " gTunerInfo.fe_type[%d] device_num[%d] prod_device[%d] active_fe_type[%d]\n",
                                        gTunerInfo[device_num].fe_type, device_num, prod_device,gTunerInfo[device_num].active_fe_type);
                                        tuner_device_no = device_num;

                                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG,
                                                            "device_num[%d] type[%d] prod_device[%d]\n",device_num,type, prod_device );
#endif


                                if ( device_num == SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS )
                                {
                                    retval = NOT_OK;
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Not able to find the front end device");
                                }
                                else
                                {
                                    sprintf(tuner_path, "%s%d", DMX_TUNER_PATH, tuner_device_no );
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "attaching tschannel to %s", tuner_path);
                                    /* Open and attach the ts channel */
                                    source.name            = tuner_path;
                                 /* device name length should be  passed always including null character as per CDI spec*/
                                    source.length          = strlen(tuner_path) + 1;
                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "DEVICE_CHAIN tuner_path = %s dmx_group_no[%d] tschannel_no[%d] xconnection[%d]\n",
                                    tuner_path, dmx_group_no,tschannel_no, xconnection);

                                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "tuner_path = %s dmx_group_no[%d] tschannel_no[%d] xconnection[%d]\n",
										tuner_path, dmx_group_no,
										   tschannel_no, xconnection);

                                    if(dmx_tschannel_open_attach(dmx_group_no, tschannel_no, xconnection, DEMUX_TS_MODE_MPEG,
                                                                    &source) != SHIM_DMX_OK)
                                    {
                                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Error in opening and configuring the TSChannel");
                                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
                                         retval = NOT_OK;
                                    }
                                }
                            }
                        }

                        if ( retval != OK)
                        {
                            retval = SHIM_ResetICAMdeviceUserInfo( tschannel, dmx_group_no );
                            if ( OK != retval )
                            {
                                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"SHIM_ResetICAMdeviceUserInfo failed tschannel:0x%x  dmx group no:%d",tschannel,dmx_group_no);
                            }
                            return NOT_OK;
                        }

                 }
                  else
                 {
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
                        int count;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

                        /*Store the demux no in the particular frontend to use when unplug is happening while tuned*/
                        switch( prod_type )
                        {
                           case PDT_SATFRONTEND:
                           break;
                           case PDT_CABLEFRONTEND:
                           break;
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
                           case PDT_DTTVFRONTEND:
                           {
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                                device_no=SHIM_GetRfDeviceNum(prod_device,TERRESTRIAL);
#endif
                              /*siva: When demux sharing is merged should change this code accordingly*/
                              for ( count = 0; count < gTERRFE[device_no].num_shares; ++count)
                              {
                                 if ( xconnection == gTERRFE[device_no].xconnection[count] )
                                 {
                                    break;
                                 }
                              }
                               gTERRFE[device_no].vdemux_no[count] = vdemux_id;
                           }
                           break;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
                           default:
                             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "prod_type:%d not supported here",prod_type);
                      }

                        /*Change the xconnection to dummy for MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX ie USB TUNER(pluggable)*/
                        xconnection =  SHIM_GetDummyXconnetion(prod_type, device_no, xconnection);

                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "SHIM_GetDummyXconnetion  XCONNECTION %u",xconnection);

                        retval =  SHIM_ConfigureChunkInput ( tschannel, vdemux_id, xconnection,
                                                                      prod_type, device_no,
                                                                      t_cons_type, cons_device);
                        if ( OK != retval )
                       {
                              DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "SHIM_ConfigureChunkInput  failed");
                       }
                       else
                       {
                           retval = HDI2MSRunItem(xconnection);

                           if ( OK != retval )
                           {
                              DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "HDI2MSRunItem  failed");
                           }
                        }
                  }
               }
            }
            break;
        case PDT_FILE:
        {
             retval =  SHIM_ConfigureChunkInput ( tschannel, vdemux_id, xconnection,
                                                            prod_type, prod_device,
                                                            t_cons_type, cons_device);
                if ( OK != retval )
             {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "SHIM_ConfigureChunkInput  failed");
                return retval;
             }
             xconnection_playback=xconnection;
       }
        break;

        case PDT_MEMORYFRONTEND: /* PDT_IPFRONTEND:*/
        case PDT_IPFRONTEND:
        {
#ifdef IP_FRONTEND_SUPPORTED
#ifndef SHIM_IP_REFACTORING
    if (t_prod_sub_type ==PRODUCER_DEV_SUB_TYPE_IPSTREAMING) /* ( prod_type ==PDT_IPFRONTEND ) */
#else
    if  ( prod_type == PDT_IPFRONTEND )
#endif /* SHIM_IP_REFACTORING */
            {
                if(IP_FE_mode & IP_FRONT_END_MODE_DIRECT)
                {
                    if(!(tschannel->hdi_caps_mask & DMCX_IP_FRONTEND))
                    {
                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Prod type %d is not supported", prod_type);
                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "HARWARE_RESTRICTION");
                        retval = HARDWARE_RESTRICTION;
                    }
                    else
                    {
                        char        tuner_path[NDS_MAX_DEV_LENGTH] = "\0";
                        DeviceName  source;

                        sprintf(tuner_path, "%s%u", DMX_IPFRONT_PATH, (unsigned int)prod_device );
                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "attaching tschannel to %s", tuner_path);
                        /* Open and attach the ts channel */
                        source.name            = tuner_path;
                         /* device name length should be  passed always including null character as per CDI spec*/
                        source.length          = strlen(tuner_path) + 1;
                        if(dmx_tschannel_open_attach(dmx_group_no, tschannel_no, xconnection, DEMUX_TS_MODE_MPEG,
                                                           &source) != SHIM_DMX_OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Error in opening and configuring the TSChannel");
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
                            retval = NOT_OK;
                        }
                        else
                        {
                            /* Start the front End device */
                            if (  OK != IPFEStart(prod_device) )
                            {
                                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "IPFEStart Failed()");
                            }
                        }
                    }

                    if ( retval != OK)
                    {
                        retval = SHIM_ResetICAMdeviceUserInfo( tschannel, dmx_group_no );
                        if ( OK != retval )
                        {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"SHIM_ResetICAMdeviceUserInfo failed tschannel:0x%x  dmx group no:%d",tschannel,dmx_group_no);
                        }
                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
                        return NOT_OK;
                    }
                }
            }
            else
#endif
            {
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
                if(!(tschannel->hdi_caps_mask & DMC_HDPLAYBACK))
                {
                    PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR, "Prod Deivce id %d is not supported", prod_device);
                    DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
                    retval = HARDWARE_RESTRICTION;
                }
                else
                {
                    char        chunk_path[NDS_MAX_DEV_LENGTH];
                    DeviceName  source;
		      uint32_t tsMode;
                    SHIM_HDI2MS_XCONN_DEVICE_INFO xconn_devices_info;

                    xconn_devices_info.producer = prod_device;
                    xconn_devices_info.demux    = vdemux_id;
                    xconn_devices_info.consumer = cons_device;
                    xconn_devices_info.prod_dev_type = prod_type;
                    xconn_devices_info.cons_dev_type = t_cons_type;

                    if (( PRODUCER_DEV_SUB_TYPE_ABR  == t_prod_sub_type  )
				|| ( PRODUCER_DEV_SUB_TYPE_ABR_VOD == t_prod_sub_type  )
				|| ( PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET== t_prod_sub_type  ))
                    {
                        xconn_devices_info.prepareItemCount = 1;
                    }

                    PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_IMP_MSG,
                    "XConn Device Info : XConn = %d Prod = %d Cons = %d Demux = %d CT = %d PT = %d",
                                                    xconnection,
                                                    xconn_devices_info.producer,
                                                    xconn_devices_info.consumer,
                                                    xconn_devices_info.demux,
                                                    xconn_devices_info.cons_dev_type,
                                                    xconn_devices_info.prod_dev_type);


                     {
                            int chunkinput_index = -1;


                            chunkinput_index = SHIM_GetFreeChunkInputByTschannel(dmx_group_no, tschannel_no);

                            if ( -1 != chunkinput_index )
                            {
                                sprintf(chunk_path, "%s%d%s%d", DEMUX_DEVICE_NAME, dmx_group_no, CHUNK_INPUT
                                    , shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id);

                                shim_vdmx[dmx_group_no].ts_channel[tschannel_no].chunk_input_hw_id = shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id;

                          }
                          else
                          {
                              DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                                  "Failed to get free chunkinput for xconnection:%d dmx_group_no:%d tschannel_no:%d ",xconnection,dmx_group_no,tschannel_no );

                                      retval = NOT_OK;
                          }

                    }

                    if ( PRODUCER_DEV_SUB_TYPE_IP_LIVE == t_prod_sub_type )
                    {
                         temp_xconn = xconnection;
                         xconnection = SHIM_GetDummyXconnetion(prod_type,prod_device,xconnection);
                    }
                    if(PRODUCER_DEV_SUB_TYPE_MSS_VOD != t_prod_sub_type)
                    {
                        retval = HDI2MSPrepareItem(xconnection, xconn_devices_info);
                    }

                    if(retval != OK)
                    {
                        PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR, "HDI2MSPrepareItem returned status NOT_OK");
                        /*MS may have closed the chunkinput device by this time*/
                        if ( -1 != tschannel->chunk_input_hw_id )
                        {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG,"Resetting the chunk_input_hw_id and Isused status ");

                            shim_vdmx[dmx_group_no].chunk_input_device[tschannel->chunk_input_hw_id].Isused = FALSE;
                            tschannel->chunk_input_hw_id = -1;
                        }
                        retval = NOT_OK;
                    }
                    else
                    {
                        if ( PRODUCER_DEV_SUB_TYPE_IP_LIVE == t_prod_sub_type )
                        {
                             /* put back the original xconnection  */
                             xconnection = temp_xconn;
                        }

                        /* Open and attach the ts channel */
                        source.name     = chunk_path;
                        /* device name length should be  passed always including null character as per CDI spec*/
                        source.length   = strlen(chunk_path) + 1;

#ifdef DEMUX_PES_INJECTION_SUPPORT
			   if ((PRODUCER_DEV_SUB_TYPE_NONTS == t_prod_sub_type
					|| PRODUCER_DEV_SUB_TYPE_NONTS_SECURE== t_prod_sub_type
					|| PRODUCER_DEV_SUB_TYPE_MSS_VOD == t_prod_sub_type)
			   	&& (shim_vdmx[dmx_group_no].is_PES_mode_supported == TRUE))
			   {
			   	tsMode = DEMUX_TS_MODE_MPEG_PES;
			   }
			   else
#endif /* DEMUX_PES_INJECTION_SUPPORT */
			   {
			   	tsMode = DEMUX_TS_MODE_MPEG; /* DEMUX_TS_MODE_MPEG_TS */
			   }

                        if(dmx_tschannel_open_attach(dmx_group_no, tschannel_no, xconnection, tsMode,
                                                       &source) != SHIM_DMX_OK)
                        {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "Error in opening and configuring the TSChannel");
                            DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
                            retval = NOT_OK;
                        }

                        if(!((t_prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_VOD) || (t_prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE)))
                        {
                            xconnection_playback=xconnection;
                        }
                    }
                }

                if ( retval != OK)
                {
                    retval = SHIM_ResetICAMdeviceUserInfo( tschannel, dmx_group_no );
                    if ( OK != retval )
                    {
                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"SHIM_ResetICAMdeviceUserInfo failed tschannel:0x%x  dmx group no:%d",tschannel,dmx_group_no);
                    }
                    return NOT_OK;
                }
#endif/*defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) */
            }
        }
        break;

        case PDT_UNSPECIFIED:
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Prod type %d is not supported", prod_type);
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
            retval = SHIM_ResetICAMdeviceUserInfo( tschannel, dmx_group_no);
            if ( OK != retval )
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"SHIM_ResetICAMdeviceUserInfo failed tschannel:0x%x  dmx group no:%d",tschannel,dmx_group_no);
            }
            return HARDWARE_RESTRICTION;

        default:
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Prod type %d is ivalid", prod_type);
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning PARAMETER_ERROR");
            retval = SHIM_ResetICAMdeviceUserInfo( tschannel, dmx_group_no);
            if ( OK != retval )
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"SHIM_ResetICAMdeviceUserInfo failed tschannel:0x%x  dmx group no:%d",tschannel,dmx_group_no);
            }
            return PARAMETER_ERROR;
    }

    /* Check for the consumer type, on error, close the allocated tschannel */
    switch(t_cons_type)
    {
        case CDT_DECODER:
        case CDT_DECODER_TO_DRM_TO_NETWORK:
        case CDT_DECODER_TO_DRM_TO_FILE:
        {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            if(!(tschannel->hdi_caps_mask & DMC_DECODER))
#else
		if(!(tschannel->hdi_caps_mask & DMCX_DECODER))
#endif
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Consumer type %d is not supported", t_cons_type);
                dmx_tschannel_close(vdemux_id,xconnection);
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARDWARE_RESTRICTION");
                return HARDWARE_RESTRICTION;
            }
            else
            {
                /* Check whether the cons_device is valid */
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                if(!(tschannel->hdi_caps_mask & (DMC_DECODER_0 << cons_device)))
#else
		if(demux_group_caps[dmx_group_no].demux_info[tschannel_no].capabilties_ex->decoders[cons_device]==-1)
#endif
                {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Decoder consumer device ID is not supported");
                    dmx_tschannel_close(vdemux_id,xconnection);
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARDWARE_RESTRICTION");
                    return HARDWARE_RESTRICTION;
                }
            }
        }
        break;
        case CDT_FILE:
	 case CDT_DRM_TO_NETWORK:
        {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            if(!(tschannel->hdi_caps_mask & DMC_HDRECORD))
#else
		if(!(tschannel->hdi_caps_mask & DMCX_HDRECORD))
#endif
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Consumer type %d is not supported", t_cons_type);
                dmx_tschannel_close(vdemux_id,xconnection);
                PVR_DBG(FEATURE_PVR_RECORD,LOG_FUNCTION_EXIT, "Returning HARDWARE_RESTRICTION");
                return HARDWARE_RESTRICTION;
            }
            else
            {
                /* Check whether the cons_device is valid */
                if(cons_device != 0)
                {
                    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Record consumer device ID is not supported");
                    dmx_tschannel_close(vdemux_id,xconnection);
                    PVR_DBG(FEATURE_PVR_RECORD,LOG_FUNCTION_EXIT, "Returning HARDWARE_RESTRICTION");
                    return HARDWARE_RESTRICTION;
                }
            }
        }
        break;

        case CDT_UNSPECIFIED:
            /*DEMUX_DBG(ALL_FEATURES,DMX_ERR, "Cons type %d is not supported\n", t_cons_type);
            dmx_tschannel_close(dmx_group_no, tschannel_no);
            DEMUX_DBG(ALL_FEATURES,DMX_HDI_EXIT, "Returning HARDWARE_RESTRICTION\n");
            return HARDWARE_RESTRICTION;            */
            break;

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: CORE will check DEMUX suitability. From SHIM perspective, no restriction */
        case CDT_PES_FILTER:
            break;
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        default:
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Cons type %d is invalid", t_cons_type);
            dmx_tschannel_close(vdemux_id,xconnection);
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning PARAMETER_ERROR");
            return PARAMETER_ERROR;
    }
    tschannel->isRouted    = TRUE;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "All success, returning OK");

    return OK;
}

HDI_STATUS HDIDemuxRouteXt(DEVICE_NO demux_device,
								 XCONNECTION xconnection,
								 PRODUCER_DEV_TYPE prod_type,
								 DEVICE_NO prod_device,
								 CONSUMER_DEV_TYPE cons_type,
								 DEVICE_NO cons_device)
{
    HDI_STATUS retval = OK;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_ENTRY, "vdemux_id    = %d"
                      "xconnection  = %d\n"
                      "prod_type    = %d\n"
                      "prod_device  = %d\n"
                      "cons_type    = %d\n"
                      "cons_device  = %d",
                       demux_device, xconnection, prod_type,
                       prod_device, cons_type, cons_device);

    retval = SHIMDemuxRouteXt(demux_device,
								 xconnection,
								 prod_type,
								 prod_device,
								 cons_type,
								 cons_device);

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "retval = %d",retval);

    return retval;
}


HDI_STATUS HDISHIM_DemuxRouteXt(DEVICE_NO demux_device,
								 XCONNECTION xconnection,
								 PRODUCER_DEV_TYPE prod_type,
								 DEVICE_NO prod_device,
								 CONSUMER_DEV_TYPE cons_type,
								 DEVICE_NO cons_device)
{
    HDI_STATUS retval = OK;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_ENTRY, "vdemux_id    = %d, "
                      "xconnection  = %d\n"
                      "prod_type    = %d\n"
                      "prod_device  = %d\n"
                      "cons_type    = %d\n"
                      "cons_device  = %d",
                       demux_device, xconnection, prod_type,
                       prod_device, cons_type, cons_device);

    retval = SHIMDemuxRouteXt(demux_device,
								 xconnection,
								 prod_type,
								 prod_device,
								 cons_type,
								 cons_device);

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "retval = %d",retval);

    return retval;
}

/****************************************************************************/
/*  FUNCTION    :   HDIDemuxUnrouteXt()                                     */
/*  DESCRIPTION :   This function disassociates the current xconnection     */
/*                  tag from a demultiplexer device and indicates that      */
/*                  the demultiplexer device is no longer in use.           */
/*  INPUTS      :   demux_device :  Identifies the demux device to          */
/*                  disassociate                                            */
/*  VALID RANGE :   demux_device :  0 to (number of demultiplexers -1)      */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDIDemuxUnrouteXt(DEVICE_NO demux_device)
{
   HDI_STATUS hdistatus;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_ENTRY, "vdemux_id    = %d", demux_device);

   hdistatus = SHIMDemuxUnrouteXt(demux_device,SHIM_NULL_XCONNECTION_VALUE);

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "All success, returning OK");

    return hdistatus;
}

/****************************************************************************/
/*  FUNCTION    :   SHIMDemuxUnrouteXt()                                     */
/*  DESCRIPTION :   This function disassociates the current xconnection     */
/*                  tag from a demultiplexer device and indicates that      */
/*                  the demultiplexer device is no longer in use.           */
/*  INPUTS      :   demux_device :  Identifies the demux device to          */
/*                  disassociate                                            */
/*  VALID RANGE :   demux_device :  0 to (number of demultiplexers -1)      */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS SHIMDemuxUnrouteXt(DEVICE_NO demux_device,XCONNECTION xconnection)
{
#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
    int       tschannel_no = 0, dmx_group_no = 0;
    uint8_t clkSyncIndex;
    SHIM_DMX_TSCHANNEL  *tschannel = NULL;
#endif

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "DEVICE_CHAIN vdemux_id    = %d", demux_device);

    if(dmx_tschannel_close(demux_device,xconnection) != SHIM_DMX_OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Error returned from dmx_tschannel_close");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    /* shim_dmx_write_section_fifo(); */ /* Sect filter task need not be waken up now. Its done for the removal of every sect filter */
    shim_dmx_write_pes_fifo();

#ifdef PVR_SUPPORTED
#ifdef FEATURE_OPEN_APP_SUPPORT
/* IPDTH-5279 : Video frame jumps 10 sec forward every time when Audio language is changed during recorded content playback.
 *    During recorded content playback when recording stops in background, blindly xconnection_playback was getting overridden to -1 so added a condition here.
 *    Currently these changes are done only for IVP projects.
 */
         if(xconnection_playback == xconnection)
         {
             xconnection_playback= -1;
         }
#else
         xconnection_playback= -1;
#endif /* FEATURE_OPEN_APP_SUPPORT */
#endif /* PVR_SUPPORTED */

    if ( gttxt_deviceno == demux_device  )
    {
        gttxt_deviceno = SHIM_INVALID_TTXT_DEVICE_NO;
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "Resetting ttxt device no");
    }

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
/* reset the master clock */
    VALIDATE_DMX_TSCHANNEL_NO(demux_device);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_device, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
    if(tschannel->isRouted == FALSE) /* make ensure tschannel is already closed - dmx_tschannel_close*/
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "Demux already closed");
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "returning OK");
        return OK;
    }

	clkSyncIndex = gSHIMDecoderContext[tschannel->cons_device].ClockSyncDeviceNr;
	gClockSync[clkSyncIndex].bIsUsed = FALSE;

   /* ?? The client may later use ioctl MASTER_CLOCK_SELECT_CLOCK to change the master clock to a different Clock Sync Device */

#endif

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "All success, returning OK");

    return OK;
}

/****************************************************************************/
/*  FUNCTION    :   HDISHIM_DemuxUnrouteXt()                                     */
/*  DESCRIPTION :   This function disassociates the current xconnection     */
/*                  tag from a demultiplexer device and indicates that      */
/*                  the demultiplexer device is no longer in use.           */
/*  INPUTS      :   demux_device :  Identifies the demux device to          */
/*                  disassociate                                            */
/*  VALID RANGE :   demux_device :  0 to (number of demultiplexers -1)      */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDISHIM_DemuxUnrouteXt(DEVICE_NO demux_device, XCONNECTION xconnection)
{

    HDI_STATUS                      retval = OK;
#ifdef SHIM_CONFIG_DEMUX_SHARING_SUPPORT
    int                             dmx_group_no=0;
    int                             tschannel_no=0;
    SHIM_DMX_TSCHANNEL  *tschannel   = NULL;
    UBYTE                           os_err = -1;
    DEVICE_NO  device_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
#endif  /* SHIM_CONFIG_DEMUX_SHARING_SUPPORT */

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_ENTRY, "vdemux_id    = %d, xconnection = %d", demux_device, xconnection);

    do
    {
#ifdef SHIM_CONFIG_DEMUX_SHARING_SUPPORT
         VALIDATE_DMX_TSCHANNEL_NO(demux_device);
         DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_device, tschannel_no, dmx_group_no);

         VALIDATE_DMX_GROUP(dmx_group_no);
         VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);
        if(!shim_vdmx[dmx_group_no].ts_channel)
        {
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel structure is empty, check whether initialization failed");
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
             retval = SHIM_DMX_NOT_OK;
         }

        if(!shim_vdmx[dmx_group_no].ts_channel)
        {
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Tschannel for %d demux id is not initialised,\
                 Check for initialisation errors", dmx_group_no);
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "Returning PARAMETER_ERROR");
             retval = SHIM_DMX_NOT_OK;
         }
         /* The parameters passed are correct, proceeding to the actual part */

         OSSemPend(shim_vdmx[dmx_group_no].ts_sem,
                    0, &os_err);

        if(os_err != OS_NO_ERR)
        {
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on the semaphore failed");
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
             retval = SHIM_DMX_NOT_OK;
         }

        tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
        if(!tschannel || !tschannel->isRouted)
        {
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "The tschannel is not routed, check whether HDIDemuxRouteXt passed");

             os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
             if(os_err != OS_NO_ERR)
             {
                 DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");
             }

             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");
             retval = NOT_OK;
             break;
         }

        if(tschannel->num_shares > 0)
        {
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "The tschannel is being shared, hence just reduce the num_shares and retrun success ");
                retval = COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
                if(retval != OK)
                {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u\n", retval);
                    os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
                    if(os_err != OS_NO_ERR)
                    {
                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");
                    }
                    retval = NOT_OK;
                    break;
                }

#ifndef SHIM_NSK_2_0_SUPPORT
                /* If a valid ICAM device was allocated, then release it when the last user
                   does DemuxUnroute. LDAI_SCD xconnection which has cons_type CDT_PES_FILTER
                   does not allocate/use ICAM so nothing to do when SCD does DemuxUnroute */
                if ((SHIM_INVALID_ICAM_DEVICE_GROUP_ID != tschannel->icam_device_group_id) &&
                    (x_cons_type != CDT_PES_FILTER))
                {
                    if (shim_vdmx[dmx_group_no].icam_data[tschannel->icam_device_group_id].userCount > 1)
                    {
                        shim_vdmx[dmx_group_no].icam_data[tschannel->icam_device_group_id].userCount--;
                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_IMP_MSG,
                                  "XCON %u: icam_device_group_id %d, userCount decreased to %d",
                                  xconnection, tschannel->icam_device_group_id,
                                  shim_vdmx[dmx_group_no].icam_data[tschannel->icam_device_group_id].userCount);
                    }
                    else
                    {
                        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_IMP_MSG,
                                  "XCON %u: releasing icam_device_group_id %d",
                                  xconnection, tschannel->icam_device_group_id);
                        retval = SHIM_ResetICAMdeviceUserInfo( tschannel, dmx_group_no );
                        if (OK != retval)
                        {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,
                                      "SHIM_ResetICAMdeviceUserInfo failed tschannel:%p, dmx group no:%d",
                                      tschannel, dmx_group_no);
                        }
                    }
                }
#endif /* !SHIM_NSK_2_0_SUPPORT */

#ifdef PVR_SUPPORTED
               if (x_cons_type == CDT_FILE
                   || x_cons_type == CDT_DRM_TO_NETWORK)
               {
                   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_MSG, "RECORDING: Resetting record device userinfo for virtual dmxNo[%d] dmx_groupno[%d] cons_type[%d] prod_type[%d]\n",
                           device_no,dmx_group_no,x_cons_type,x_prod_type);

                   retval = shim_remux_release(tschannel_no, dmx_group_no);

                   if ( OK != retval)
                   {
                       DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"RECORDING: shim_reset_record_device_userinfo failed tschannel:0x%x  dmx group no:%d",
                           tschannel,dmx_group_no);
                   }

               }
#endif

            if ((x_cons_type == CDT_DECODER)
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Removing only es and clock filters for SCD xconn */
                ||(x_cons_type == CDT_PES_FILTER)
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
                ||(x_cons_type == CDT_DECODER_TO_DRM_TO_NETWORK) ||
                (x_cons_type == CDT_DECODER_TO_DRM_TO_FILE))
            {
                /*  Removing only es and clock filters   */
                 OSSemPend(tschannel->es_sem, 0, &os_err);
                 if(os_err != OS_NO_ERR)
                 {
                     DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Pending on es_sem semaphore failed");
                     os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
                     if(os_err != OS_NO_ERR)
                     {
                         DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "ts_sem Semaphore posting failed");
                     }
                     retval = NOT_OK;
                     break;
                 }
                if(tschannel->tpid_list_es_clock)
                {
                     SHIM_DMX_TPID_FILTER_LIST *list = tschannel->tpid_list_es_clock;
                     SHIM_DMX_TPID_FILTER *tpidfilter;

                    while(list)
                    {
                         tpidfilter = shim_vdmx[dmx_group_no].tpid_data + list->_tpid_id;

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: IRIS_DATA_FILTER_ON_SCD_XCONN demux share handling */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
                        /* When FEATURE_DAI_SCD is enabled, LIVE and SCD xconnections will share
                         * TUNER and DEMUX but esfilter is not a shared resource so only one
                         * xconnection can own the esfilter.
                         * Below block makes sure we only release an esfilter if it is owned (ie.)
                         * configured by the same xconnection which does DemuxUnroute.
                         * Note that esfilters which are not associated with xcon (such as subtitle
                         * filter configured by HDIConfigurePesFilterXt) are expected to be freed
                         * by CORE before the call to DemuxUnroute. In that case, owning_xcon will
                         * be XCONNECTION_INVALID and so will be skipped by below check.
                         */
                        if ((tpidfilter->filter_type & SHIM_DMX_FILTER_TYPE_ES_FILTER) &&
                            (NULL != tpidfilter->es_filter))
                        {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_IMP_MSG,
                                      "DemuxUnroute xcon %u, p_esfilter %p, fd %d, owning_xcon %u",
                                      xconnection, tpidfilter->es_filter, tpidfilter->es_filter->fd,
                                      tpidfilter->es_filter->owning_xcon);

                            if (tpidfilter->es_filter->owning_xcon != xconnection)
                            {
                                list = list->next;
                                continue;
                            }
                        }

                        /* Skip freeing of CLOCK_FILTER for DemuxUnroute of SCD xcon
                         * (which has cons_type CDT_PES_FILTER).
                         * Reason: When FEATURE_DAI_SCD is enabled, LIVE and SCD xcon
                         * may share TUNER and DEMUX but clockfilter is not used by
                         * SCD xconn. So DemuxUnroute of SCD should not disturb the
                         * clockfilter used by LIVE on the same TSCHANNEL.
                         */
                        if ((tpidfilter->filter_type & SHIM_DMX_FILTER_TYPE_CLOCK_FILTER) &&
                            (x_cons_type == CDT_PES_FILTER))
                        {
                            list = list->next;
                            continue;
                        }
#endif /* FEATURE_DAI_SCD || IRIS_DATA_FILTER_ON_SCD_XCONN */
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

                         retval = dmx_tschannel_remove_tpid(tschannel, list->_tpid_id, SHIM_DMX_FILTER_TYPE_ES_FILTER | SHIM_DMX_FILTER_TYPE_CLOCK_FILTER);
                         if(retval != OK)
                         {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tschannel_remove_tpid FAILED");
                         }
                         retval = dmx_tpid_close(tpidfilter);
                         if(retval != OK)
                         {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tpid_close FAILED");
                         }
                         list = tschannel->tpid_list_es_clock;
                     }

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: IRIS_DATA_FILTER_ON_SCD_XCONN demux share handling */
/* When FEATURE_DAI_SCD/IRIS_DATA_FILTER_ON_SCD_XCONN is enabled, only esfilters
 * owned by xcon which does DemuxUnroute are freed as explained in the while
 * block above. So it is valid to have some esfilters not yet freed and so
 * skipping below check */
#if !defined(FEATURE_DAI_SCD) && !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
                     if(tschannel->tpid_list_es_clock)
                     {
                       DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "TS channel close went WRONG for es/clock filters.. FIX IT");
                     }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
                 }

#ifdef DEMUX_PES_INJECTION_SUPPORT
                if(tschannel->es_list)
                {
                     SHIM_DMX_ES_FILTER_LIST *list = tschannel->es_list;
                     SHIM_DMX_ESFILTER *esfilter;

                    while(list)
                    {
                         esfilter = shim_vdmx[dmx_group_no].es_filter_data + list->esFilterId;
                         retval = dmx_tschannel_remove_esFilter(tschannel, list->esFilterId );
                         if(retval != OK)
                         {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_tschannel_remove_esFilter FAILED");
                         }
                         retval = dmx_es_filter_close(esfilter, esfilter->consumer_type);
                         if(retval != OK)
                         {
                            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "dmx_es_filter_close FAILED");
                         }
                         list = tschannel->es_list;
                     }
                     if(tschannel->es_list)
                     {
                       DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "TS channel close went WRONG for es filters.. FIX IT");
                     }
                 }
#endif /* DEMUX_PES_INJECTION_SUPPORT */

                 OSSemPost(tschannel->es_sem);
             }

             tschannel->num_shares--;
             os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
             if(os_err != OS_NO_ERR)
             {
                 DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");
             }

             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning SHIM_DMX_OK");
             retval = SHIM_DMX_OK;
             break;
         }

         if(retval == OK )
         {
               os_err = OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
               if(os_err != OS_NO_ERR)
               {
                   DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "Semaphore posting failed");
               }
         }
#endif /* SHIM_CONFIG_DEMUX_SHARING_SUPPORT */

         if(dmx_tschannel_close(demux_device,xconnection) != SHIM_DMX_OK)
         {
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Error returned from dmx_tschannel_close");
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
             retval = NOT_OK;
         }

         shim_dmx_write_section_fifo();
         shim_dmx_write_pes_fifo();

#ifdef PVR_SUPPORTED
#ifdef FEATURE_OPEN_APP_SUPPORT
/* IPDTH-5279 : Video frame jumps 10 sec forward every time when Audio language is changed during recorded content playback.
 *    During recorded content playback when recording stops in background, blindly xconnection_playback was getting overridden to -1 so added a condition here.
 *    Currently these changes are done only for IVP projects.
 */
         if(xconnection_playback == xconnection)
         {
             xconnection_playback= -1;
         }
#else
         xconnection_playback= -1;
#endif /* FEATURE_OPEN_APP_SUPPORT */
#endif /* PVR_SUPPORTED */

         if ( gttxt_deviceno == demux_device  )
         {
             gttxt_deviceno = SHIM_INVALID_TTXT_DEVICE_NO;
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "Resetting ttxt device no");
         }
    }while(0);

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning %d",retval);

    return retval;
}

/************************************************************************************/
/*  FUNCTION    :   HDISHIM_ SetConsumerPidsXt()                                          */
/*  DESCRIPTION :   This function defines the PIDs that the given demultiplexer     */
/*                  should extract from the device that    produces data and forward*/
/*                  to the device that consumes    data. The function passes a      */
/*                  list of    PIDs, each PID has a defined type of data            */
/*  INPUTS      :   vdemux_id       :   Identifies the demux device to configure    */
/*                   :   xconnection       :   The xconnection associate with the demux device (vdemux_id) */
/*                  no_components   :   The number of component or PIDs in list     */
/*                  pid_list        :   Pointer to the PID list                     */
/*  VALID RANGE :   vdemux_id       :   demux device previously configured by a call*/
/*                                      to HDIDemuxRouteXt()                        */
/*                  no_components   :   Number of pids in list                      */
/*                  pid_list        :   Where a consumer device has a restriction in*/
/*                                      the number of PIDs it can process.          */
/*  OUTPUTS     :   None.                                                           */
/*  RETURNS     :   HDI_STATUS                                                      */
/*                  OK - Success.                                                   */
/*                  NOT_OK                                                          */
/*                  PARAMETER_ERROR                                                 */
/*                  HARDWARE_RESTRICTION                                            */
/*  NOTES       :   None.                                                           */
/*  Called By   :   Core.                                                           */
/************************************************************************************/
HDI_STATUS HDISHIM_SetConsumerPidsXt(DEVICE_NO vdemux_id, XCONNECTION xconnection, UBYTE no_components, ESDESC *pid_list)
{
    int                 tschannel_no = 0, dmx_group_no = 0, retval, clock_filter_id,audioPID_playback =-1;
    SHIM_DMX_TSCHANNEL                *tschannel = NULL;
    SHIM_DMX_TPID_FILTER                *tpidfilter=NULL;
    SHIM_DMX_TPID_FILTER                *tpid_data = NULL;
    SHIM_DMX_ESFILTER                      *es_filter=NULL;
    SHIM_DMX_CLOCK_FILTER             *clockfilter=NULL;
    ESDESC              *pid_list_temp = NULL;
    CONSUMER_DEV_TYPE   cons_type;

    PRODUCER_DEV_TYPE   prod_type;
	DEVICE_NO device_no;
	PRODUCER_DEV_TYPE x_prod_type;
	DEVICE_NO x_prod_dev_no;
	CONSUMER_DEV_TYPE x_cons_type;
	DEVICE_NO x_cons_dev_no;
    SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type=0;
    SHIM_DMX_FILTER_TYPE         filter_type=0;
    int                 streamType=0, filterMode=0, prod_dev_no, cons_dev_no, tschannel_xconn, ts_mode;
    size_t              bufsize=MAX_PES_BUFFER_SIZE;
    char consumer_device_path[NDS_MAX_DEV_LENGTH];
    UBYTE temp_components = no_components;
    ESDESC *temp_pid_list;
    DemuxElementaryfilter demux_elementry_filter;
    int                     found = TRUE;
    BOOLEAN ConfigurePCRMode = TRUE,UserJitter = FALSE;
    uint32_t jittermode = CLOCK_SYNC_PCRMODE_INVALID;
    int type_device_num = -1,IsPluggableTuner = FALSE;
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

    MS_ITEM_STATE item_state = MS_ITEM_STATE_INVALID;

    HDI_STATUS HdiStatus = OK;
    uint8_t loopCount;
    BOOLEAN isClockSyncDeviceFound = FALSE;

   SHIM_CLOCKSYNC_SOURCE selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
   SHIM_CLOCKSYNC_SOURCE preferred_clock_source;//=  SHIM_GetPreferredClockSyncSource();

#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL /* issue19 onwards ..*/
   int   feedbackControlType = 0;
#endif

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    int                 pb_tschannel_no = 0;
    int                 pb_dmx_group_no = 0;
    int                 rec_tschannel_no = 0;
    int                 rec_dmx_group_no = 0;
    int                 clk_filter_dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL  *rec_tschannel = NULL;
    SHIM_DMX_TSCHANNEL  *clk_filter_tschannel = NULL;
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

    ULONG shim_ms_item_flags = 0;

    DEMUX_DBG(FEATURE_DMX_TPID, DMX_HDI_ENTRY, "DEVICE_CHAIN :"
                      "vdemux_id     = %d\n"
                      "no_components = %d\n"
                      "type          = %d\n"
                      "pid           = %d",
                      vdemux_id, no_components, pid_list->type, pid_list->es_pid);

     /* BEGIN_IRIS_LIVE_SWTSP_FIX_DDP */
     /* PURPOSE: Not to configure DDP audio pid in case decoder is not supported */

/* In chunk input mode playback AC3 plus audio is not consumed by
decoder, so set the AC3 plus PID as clear */
#if defined (SHIM_ENABLE_DAI_SDK_SWTSP) || defined (IRIS_LIVE_SWTSP_FIX_DDP)
    if (XCIsLiveSubstitutionAvailable(xconnection) &&
        (TRUE == SHIM_SWTSP_IsAvoidDolbyPlusSupport()) &&
        (ESD_AUDIO_DOLBY_PLUS == pid_list->type))
    {
        pid_list->es_pid =  ESD_CLEAR_PID;
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || IRIS_LIVE_SWTSP_FIX_DDP */
    /* END_IRIS_LIVE_SWTSP_FIX_DDP */

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);
    VALIDATE_PARAM(pid_list);

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    if(XCIsLiveSubstitutionAvailable(xconnection))
    {
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(SHIM_GetReservedDemuxForLiveViaSWTSP(),pb_tschannel_no, pb_dmx_group_no);
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */
    do
    {
        retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
            break;
        }
        retval = dmx_tschannel_get_prod_type_prod_no(tschannel, &prod_type, &prod_dev_no);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_prod_type_prod_no() FAILED");
            break;
        }
        retval = dmx_tschannel_get_cons_type_cons_no(tschannel,&cons_type, &cons_dev_no);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_cons_type_cons_no() FAILED");
            break;
        }

        /* BEGIN_IRIS_LIVE_SWTSP */
        /* PURPOSE: Switch to tschannel no and demux instance to playback demux of swtsp  */
#ifdef IRIS_LIVE_SWTSP
        SHIM_Iris_SwitchTschannelForPlayback(xconnection, pid_list->type, &tschannel_no, &dmx_group_no, &tschannel );
#endif /* IRIS_LIVE_SWTSP */
        /* END_IRIS_LIVE_SWTSP */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
        if (XCIsLiveSubstitutionAvailable (xconnection))
        {
            /* configure the devices with playback ts channel no only for audio, video and teletext. */
            if (TRUE == SHIM_IsPidConfigureToRecordChainOfSWTSP(pid_list->type))
            {
                rec_tschannel_no = tschannel_no;
                rec_dmx_group_no = dmx_group_no;

                retval = dmx_tschannel_get_instance (rec_dmx_group_no, rec_tschannel_no, &rec_tschannel);
                if (retval != OK)
                {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
                    break;
                }

                tschannel_no = pb_tschannel_no;
                dmx_group_no = pb_dmx_group_no;

                retval = dmx_tschannel_get_instance (dmx_group_no, tschannel_no, &tschannel);
                if (retval != OK)
                {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
                    break;
                }
            }
        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#ifdef SHIM_TRANSCODING_FEATURE
        if (( CDT_DECODER_TO_DRM_TO_NETWORK == cons_type) || ( CDT_DECODER_TO_DRM_TO_FILE== cons_type))
        {
	 cons_dev_no = SHIM_GetLogicalDecoderFromXconn(xconnection);
        }
#endif

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "HDISetConsumerPidsXt: audioDecoderNr[%d] videoDecoderNr[%d]\n",
            gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,
            gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

        retval = dmx_tschannel_get_xconn(tschannel, &tschannel_xconn);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_cons_type() FAILED");
            break;
        }
        retval = dmx_tschannel_get_ts_mode(tschannel, &ts_mode);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_ts_mode() FAILED");
            break;
        }
    }while(0);

    if ( OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
        return retval;
    }

#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    retval =  COREGetProducerDevInfo(
                        xconnection,
                        &prod_dev_type,
                        &prod_sub_type);

    if (OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR," COREGetProducerDevInfo failed xconnection %d",xconnection);
    }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))*/

   type_device_num = SHIM_GetTypeMapIndex(prod_type, prod_dev_no);

   if ( -1 != type_device_num )
   {
      if ( TRUE == SHIM_IsPluggableTunerDevice(type_device_num))
      {
         IsPluggableTuner = TRUE;
      }
   }

   if ( IsPluggableTuner == TRUE )
   {
       preferred_clock_source=SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
   }
   else
   {
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
       if ( XCIsLiveSubstitutionAvailable(xconnection) &&
          ( f_dai_config_param.clocksync_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER ))
       {
           preferred_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
       }
       else if ( XCIsLiveSubstitutionAvailable(xconnection) &&
          ( f_dai_config_param.clocksync_source == SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER ))
       {
           preferred_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
       }
       else
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */
       {
           preferred_clock_source=  SHIM_GetPreferredClockSyncSource(gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr);
       }

        /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
        /* PURPOSE: Selection of preferred clock source for swtsp based on project config */
#ifdef IRIS_LIVE_SWTSP
        SHIM_Iris_GetPreferredDaiClockSyncSource(xconnection, &preferred_clock_source);
#endif /* IRIS_LIVE_SWTSP */
        /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */

   }

   if ( (prod_type ==  PDT_MEMORYFRONTEND)
   || (prod_type ==  PDT_IPFRONTEND)
   || (IsPluggableTuner == TRUE ))
   {
      jittermode = CLOCK_SYNC_PCRMODE_HIGH_JITTER;
      if ( IsPluggableTuner == TRUE )
      {
         UserJitter = TRUE;
      }
#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL /* issue19 onwards ..*/
	if(gClockSync[gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr].bIsFeedbackControl == TRUE)
	{
/*
 *Set feedbackControlType to PULL mode,ONLY for NON-TS memory frontend PB.VIASAT IPMC has
 *TS Memory frontend and so it has to be in PUSH mode.So included the code within FD
 */
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
         /*As per the CDI spec, use CLOCK_SYNC_FEEDBACK_PULL for NON-TS playback*/
         /*TBD. Add a check for playback from memory sub type and set the feedback mode*/
         if(prod_type==PDT_MEMORYFRONTEND)
         {
           feedbackControlType = CLOCK_SYNC_FEEDBACK_PULL;
         }
         else
#endif/*SHIM_IP_HTTP_NONTS_PLAYBACK*/
         {
           feedbackControlType = CLOCK_SYNC_FEEDBACK_PUSH;
         }
	}
#endif
   }
#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL /* issue19 onwards ..*/
   else if  ( prod_type == PDT_SATFRONTEND
	     	|| prod_type == PDT_CABLEFRONTEND
	     	|| prod_type == PDT_DTTVFRONTEND)
   {
	jittermode = CLOCK_SYNC_PCRMODE_BROADCAST_JITTER;

	if(gClockSync[gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr].bIsFeedbackControl == TRUE)
        {
		feedbackControlType = CLOCK_SYNC_FEEDBACK_PUSH;
	}
   }
#endif
   else /*if ( prod_type == PDT_FILE )*/
   {
	jittermode = CLOCK_SYNC_PCRMODE_BROADCAST_JITTER;
#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL /* issue19 onwards ..*/
	if(gClockSync[gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr].bIsFeedbackControl == TRUE)
	{
		feedbackControlType = CLOCK_SYNC_FEEDBACK_PULL;
	}
#endif
   }

    temp_pid_list = pid_list;
    while(temp_components--)
    {
        if(temp_pid_list->es_pid == ESD_CLEAR_PID)
        {
            DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG,"HDISetConsumerPIDsXt  ESD_CLEAR_PID request from core for PID Type = 0x%x \n",temp_pid_list->type);
        }
        else
        {
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            if (prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
			&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
			&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
            {
#ifndef ENABLE_LIVESTREAMING_WITH_PAT_PMT
                if ((temp_pid_list->es_pid < MINIMUM_MPEG_PID) || (temp_pid_list->es_pid > MAXIMUM_MPEG_PID))
#else
                if (((temp_pid_list->es_pid < MINIMUM_MPEG_PID) || (temp_pid_list->es_pid > MAXIMUM_MPEG_PID)) &&
                    (temp_pid_list->es_pid != PAT_PID))
#endif /*ENABLE_LIVESTREAMING_WITH_PAT_PMT*/
                {
                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Pid value for es_type %d is wrong", temp_pid_list->type);
                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning PARAMETER_ERROR");
                    return PARAMETER_ERROR;
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG,"XCon: %d, pid = 0x%x, pid_type = 0x%x\n",xconnection, temp_pid_list->es_pid,temp_pid_list->type);
                }
            }
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            else
            {
                DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG,"Producer subtype is NONTS/MSS_VOD so no PID check performed");
            }
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
        }

        if(temp_pid_list->type == ESD_VIDEO_MPEG4_HD)
        {
            temp_pid_list->type = ESD_VIDEO_MPEG4;
        }
        temp_pid_list++;
    }

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

	retval = COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
	if(retval != OK)
	{
	PVR_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"COREResolveXconnectionXt returned %u\n", retval);
	return NOT_OK;
	}
	cons_type = x_cons_type;
	cons_dev_no = x_cons_dev_no;
	prod_type = x_prod_type;
	prod_dev_no = x_prod_dev_no;

    switch(cons_type)
    {
        case CDT_DECODER_TO_DRM_TO_NETWORK:
		case CDT_DECODER_TO_DRM_TO_FILE:
        case CDT_DECODER:
        {
            char                    clock_source_path[NDS_MAX_DEV_LENGTH];
            DeviceName              deviceName;
            uint8_t clkSourceIndex = 0xFF;
#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
            uint8_t clkSourceIndexInMasterClock = 0xFF;
#endif

            pid_list_temp = pid_list;
            while(pid_list_temp < (pid_list + no_components))
            {
                switch(pid_list_temp->type)
                {
#ifdef SHIM_CONFIG_NEW_STREAM_TYPES_SUPPORT
                    case ESD_VIDEO:
                    case ESD_VIDEO_HD:
                    case ESD_VIDEO_MPEG1:
                    /*Private ESD types*/
                    case ESD_VIDEO_VC1:
                    case ESD_VIDEO_SO_SPARK:
                    case ESD_VIDEO_ON2_VP6:
                    case ESD_VIDEO_YUV422:
                    case ESD_VIDEO_YUV420:
                    case ESD_VIDEO_MPEG4:
                    case ESD_VIDEO_MPEG4_HD:
                    case ESD_VIDEO_MPEG4_P2:
                    case ESD_VIDEO_HEVC:
                            streamType = SHIM_ConvertESDToStreamType((ULONG)pid_list_temp->type);
#else
                    case ESD_VIDEO:
                    case ESD_VIDEO_HD:
                        if (ESD_VIDEO == pid_list_temp->type || pid_list_temp->type == ESD_VIDEO_HD)
                        {
                            streamType = MPEG2_13181_1;
                        }
                    case ESD_VIDEO_MPEG4:
                    case ESD_VIDEO_MPEG4_HD:
                        if(pid_list_temp->type == ESD_VIDEO_MPEG4 || pid_list_temp->type == ESD_VIDEO_MPEG4_HD)
                        {
                            streamType = MPEG4_13181_1;
                        }
                    case ESD_VIDEO_HEVC:
                        if(pid_list_temp->type == ESD_VIDEO_HEVC)
                        {
                             streamType = MPEGH_23008_2;
                        }
#endif/*SHIM_CONFIG_NEW_STREAM_TYPES_SUPPORT*/
                        if (( cons_type ==  CDT_DECODER_TO_DRM_TO_NETWORK) || ( cons_type ==  CDT_DECODER_TO_DRM_TO_FILE))
                        {
                           filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                        }
                        else
                        {
                           filterMode = DEMUX_ELEMENTARYFILTER_MODE_ES;
                        }

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
                        if(XCIsLiveSubstitutionAvailable(xconnection))
                        {
                           filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                           streamType = DEMUX_STREAM_TYPE_UNDEFINED;
                        }
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */
                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;
                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER;
			DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_MSG,"ESD_VIDEO : FILTER_TYPE:ES_FILTER filter_cons_type:VIDEO_DECODER" );
                        //sprintf(consumer_device_path,"%s%d",VIDEO_DECODER_DEVICE_X, cons_dev_no);

			DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG, "filter_cons_type:[Video] %d\n", filter_cons_type);

                        /* BEGIN_IRIS_LIVE_SWESP*/
                        /* PURPOSE: To configure esfilter in alternate output mode  */
#if defined(IRIS_LIVE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
                        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL,"Consumer Video Decoder "
                                    "PID = %d, Xcon = %u",
                                    pid_list_temp->es_pid, xconnection);
                        if(XCIsLiveSubstitutionAvailable(xconnection))
                        {
                           filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                           streamType = DEMUX_STREAM_TYPE_UNDEFINED;
                            *consumer_device_path = '\0';
                        }
                        else
#endif /* defined(IRIS_LIVE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */
                        /* END_IRIS_LIVE_SWESP*/
                        {
                             sprintf(consumer_device_path,"%s%d",VIDEO_DECODER_DEVICE_X, (int) gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);
                        }

                        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG," consumer_device_path = %s filterMode = %d streamType = %d ", consumer_device_path, filterMode, streamType );

                        if(H2CAV_ConfigureDecoder(cons_dev_no,
                                                  pid_list_temp->type,
                                                  ts_mode,
                                                  pid_list_temp->es_pid) != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Unable to configure the video decoder");
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }

                        if((prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */

#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET))
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
                            )
                        {
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                            /*
                             * In case of DASH period change(PMT UPDATE with codec change in video),
                             * suspend audio before configuring video PID.
                             * There is no multi period for HLS playback.
                             */
                            if (IS_HTTP_NONTS_PLAYBACK_TYPE(prod_dev_type, prod_sub_type))
                            {
                                dashSuspendMSAudioOnVideoPidUpdate(cons_dev_no, tschannel_xconn, prod_sub_type);
                            }
#endif
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemConfigComponent for xcon:%d ,SHIM_HDI2MS_VIDEO,COMPONENT_REMOVE",tschannel_xconn);
                            retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                        SHIM_HDI2MS_VIDEO,
                                        (((ESD_VIDEO == pid_list_temp->type) || ESD_VIDEO_HD == pid_list_temp->type) ?
                                        SHIM_HDI2MS_ENCODING_VIDEO_MPEG2 :
                                        ((ESD_VIDEO_HEVC == pid_list_temp->type) ? SHIM_HDI2MS_ENCODING_VIDEO_HEVC :
					     SHIM_HDI2MS_ENCODING_VIDEO_MPEG4)),
                                        COMPONENT_REMOVE);

                            if(retval != OK)/* There is an error so we are aborting the configuration. */
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                   "HDI2MSItemConfigComponent failed for removing ESD_VIDEO");

                               //arun: temporarily: find out the scenario
                               //return retval;
                            }
                            /* Set clock sync's source to Video decoder in case of playback -
                              as per CDI spec */

                            /* In case of memory frontends and file producer types,
                                video decoder shall be the clocksync source if PCR pid is unavailable */

                            if(FALSE
#ifdef SHIM_IP_OTT_PLAYBACK
            ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR))
#endif /* SHIM_IP_OTT_PLAYBACK */
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
            ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR_VOD))
#endif /* SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_VOD))
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_IP_UDP_MULTICAST */
                            )
                            {
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
                            }
                            else
                            {
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                            }
                        }
                        else
                        {
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
                        }

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
                        /* Now we are in, this api called for video pid. Here, dmx_group_no has playback ts channel and
                         * rec_dmx_group_no has rec ts channel. We need to check pcr baseline is already set or not.
                         * PCR clock is always configuring in record ts channel irrsepective of any prepared baseline.
                         * So get the correct group no and ts channel which is connected with PCR.
                         */
                        if (TRUE == XCIsLiveSubstitutionAvailable(xconnection) &&
                           (FALSE == SHIM_IsPidConfigureToRecordChainOfSWTSP(ESD_PCR)))
                        {
                            clk_filter_dmx_group_no = rec_dmx_group_no;
                            clk_filter_tschannel    = rec_tschannel;
                        }
                        else
                        {
                            clk_filter_dmx_group_no = dmx_group_no;
                            clk_filter_tschannel    = tschannel;
                        }

                        tpid_data = shim_vdmx[clk_filter_dmx_group_no].tpid_data;

                        retval = dmx_tschannel_find_consumer_type(clk_filter_tschannel,
                                                            SHIM_DMX_FILTER_CONSUMER_CLOCK,
                                                            &tpid_data,
                                                            &found);

                        /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
                        /* PURPOSE: To configure clock source in record chain where tuner is connected */
#elif defined (IRIS_LIVE_SWTSP)
                        SHIM_Iris_IsClockFilterAttachedInLiveTschannel(xconnection, dmx_group_no, tschannel,&found);
#else
                        tpid_data = shim_vdmx[dmx_group_no].tpid_data;

                        retval = dmx_tschannel_find_consumer_type(tschannel,
                                                            SHIM_DMX_FILTER_CONSUMER_CLOCK,
                                                            &tpid_data,
                                                            &found);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */
                        /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */

                        if (retval == OK  && found == FALSE)
                        {
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                             "Video: PCR pid is not present keeping video as source");
                        }
                        else
                        {
                            /* Clock filter is always the prefered clocksync source
                            subject to availability */
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER;
                        }

                        /* In Case of live without PCR PID, Check the preferred clock sync source  */
                        if (selected_clock_source == SHIM_CLOCKSYNC_SOURCE_INVALID)
                        {
                            if (preferred_clock_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER)
                            {
                                selected_clock_source= SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                            }
                        }

                        /* BEGIN_IRIS_LIVE_SWESP_FIX */
                        /* PURPOSE: Avoid configure clock source for audio only service in SWESP mode */
#if defined(IRIS_LIVE_SWESP_FIX) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
                        /* When some platforms such as TataSky ASLAN are configured with SWESP
                           memory mode, decoder stops consuming data when we tune from radio
                           service without PCR to AV service.
                           Fix was to not configure decoder as clock source and leave it free
                           running. Applying same fix for VIDEO service without PCR. */
                        if ((XCIsLiveSubstitutionAvailable(xconnection)) &&
                            (selected_clock_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER))
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG,
                                      "skipping VIDEO clock source check for audio only service xcon %u",
                                      xconnection);
                        }
                        else
#endif /* defined(IRIS_LIVE_SWESP_FIX) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */
                        /* END_IRIS_LIVE_SWESP_LIVE_FIX */
                        /* Set Video decoder as clock sync source if its selected */
                        if ( selected_clock_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER )
                        {
                            memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);

                            //sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, cons_dev_no);

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
                            SHIM_FIND_FREE_CLOCKSYNC_TO_SELECT_MASTER_CLOCK(clkSourceIndex, clkSourceIndexInMasterClock);

							if (clkSourceIndex != 0xFF && clkSourceIndexInMasterClock != 0xFF)
	                  		{
	                  		  	if (gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary == TRUE)
	                  		  	{
			                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] isPrimary[%d]",
									gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock], gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary);

									gSHIMDecoderContext[cons_dev_no].bIsMasterClock = TRUE;

									retval = MASTER_CLOCK_IOCTL (gMasterClock[0].fd, MASTER_CLOCK_SELECT_CLOCK,
				                    										&gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
		                 		if(retval < 0)
		                             	{
				                    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"clkSourceIndex[%d]: clockSync[%s] MASTER CLOCK [%s]",
				                                             clkSourceIndex, gClockSync[clkSourceIndex].devName, gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
		                             	}
		                              	else
	                                	{
			                  	    gClockSync[clkSourceIndex].bIsUsed = TRUE;
			                            sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

				                    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"VideoDecoder[%d]: clockSync[%s] MASTER CLOCK",
		                                				(int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr, gClockSync[clkSourceIndex].devName);
	                                	}
	                  		  	}
	                           	else
	                           	{
	                           		gSHIMDecoderContext[cons_dev_no].bIsMasterClock = FALSE;
		                  		  	gClockSync[clkSourceIndex].bIsUsed = TRUE;
		                           	sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

		                          		CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"VideoDecoder[%d]: clockSync[%s]",
		                                				(int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr, gClockSync[clkSourceIndex].devName);
	                           	}
	                  		}
                           else
                           {
	                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"free clockSync not found");
                           }
#else
			CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN cons_dev_no[%d] for Video clock source VideoDecoderNr[%d]\n",
						  		cons_dev_no,gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

				clkSourceIndex = (uint8_t)  gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
                            sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);
#endif

                            deviceName.name = clock_source_path;
                            deviceName.length = strlen(clock_source_path) + 1;
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                                "AttachDecoderDemux() Clock Sync source device is %s ", deviceName.name);

                             ConfigurePCRMode = FALSE;

#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL
                     if(gClockSync[gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr].bIsFeedbackControl == TRUE)
                     {
#ifdef SHIM_TRANSCODING_FEATURE
                                if (( CDT_DECODER_TO_DRM_TO_NETWORK != cons_type) && ( CDT_DECODER_TO_DRM_TO_FILE != cons_type))
#endif /* SHIM_TRANSCODING_FEATURE */
                              {
                                 SHIM_SetClockSyncFeedBackControl(clkSourceIndex, feedbackControlType, FALSE);
                              }
                      }
#endif/*CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL*/

#ifdef SHIM_TRANSCODING_FEATURE
                              if (( CDT_DECODER_TO_DRM_TO_NETWORK != cons_type ) && ( CDT_DECODER_TO_DRM_TO_FILE!= cons_type ))
#endif /* SHIM_TRANSCODING_FEATURE */
                               {
                                  if(OK == H2CAV_AttachClockSource(clkSourceIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER,ConfigurePCRMode,jittermode,UserJitter))
                                  {
                                      unsigned long reprimemode = CLOCK_SYNC_REPRIMING_MODE_ENABLED;
                                      PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                                         "AttachDecoderDemux() - H2CAV_AttachClockSource succeeded .. ");

#ifdef CLOCK_SYNC_FEATURE_REPRIMING_MODE_CONTROL
   							if(gClockSync[clkSourceIndex].bIsRePrimingModeControl == TRUE)
   							{
   								retval = CLOCKSYNC_IOCTL (gClockSync[clkSourceIndex].fd, CLOCK_SYNC_REPRIMING_MODE_CONTROL, &reprimemode);
   								if(retval < 0)
   								{
   									CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CLOCK_SYNC_REPRIMING_MODE_CONTROL failed! clkSourceIndex[%d]",
   														 clkSourceIndex);
   								}
   							}
#endif /* CLOCK_SYNC_FEATURE_REPRIMING_MODE_CONTROL */
                                  }
                                  else
                                  {
                                      PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                         "AttachDecoderDemux() - ERROR !!! Failed to set CLOCK SYNC source .. ");
                                  }
                              }

                        }
                        break;
#ifdef SHIM_CONFIG_NEW_STREAM_TYPES_SUPPORT
                   /*Private Audio stream types*/
                    case ESD_AUDIO_DTS:
                    case ESD_AUDIO_DOLBY_TRUE_HD:
                    case ESD_AUDIO_WMA9:
                    case ESD_AUDIO_WMA_PRO:
                    case ESD_AUDIO_FLAC:
                    case ESD_AUDIO_VORBIS:
                   /*Standard audio stream type*/
                    case ESD_AUDIO:
                    case ESD_AUDIO_AC3:
                    case ESD_AUDIO_DOLBY_PLUS:
                    case ESD_AUDIO_MPEG4:
                    case ESD_AUDIO_MPEG4_HE_AAC:
                    case ESD_AUDIO_MPEG4_HE_AAC_V2:
                    case ESD_AUDIO_MPEG2_AAC:
                       streamType = SHIM_ConvertESDToStreamType(pid_list_temp->type);
#else
                    case ESD_AUDIO:
                    case ESD_AUDIO_AC3:
                    case ESD_AUDIO_DOLBY_PLUS:
                    case ESD_AUDIO_MPEG4:
                    case ESD_AUDIO_MPEG4_HE_AAC:
                    case ESD_AUDIO_MPEG4_HE_AAC_V2:
                    case ESD_AUDIO_MPEG2_AAC:
                        if((pid_list_temp->type==ESD_AUDIO_AC3) ||(pid_list_temp->type==ESD_AUDIO_DOLBY_PLUS))
                        {
                            streamType=AC3_AUDIO_STREAM_TYPE;
                        }
                        else if(pid_list_temp->type==ESD_AUDIO_MPEG4)
                        {
                            streamType=MPEG4_AUDIO_STREAM_TYPE;
                        }
                        else
                        {
                            /* Middleware will give ESD_AUDIO for mpeg 2 or mpeg1 so better to apply this which
                                is completly valid from CDI*/
#if defined(PLATFORM_STBS_FLIP) || defined(ENABLE_VSTB_PROFILE)
                            streamType=MPEG2_13181_3_AUDIO;  /* With stream type DEMUX_STREAM_TYPE_UNDEFINED issues seen in FLIP & STBS. Need to REVISIT */
#else
                            streamType=DEMUX_STREAM_TYPE_UNDEFINED;
#endif
                        }
#endif/*SHIM_CONFIG_NEW_STREAM_TYPES_SUPPORT*/
                        /*arunm: why is PES for audio and ES for video?*/
                        filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
                        if(XCIsLiveSubstitutionAvailable(xconnection))
                        {
                           filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                           streamType = DEMUX_STREAM_TYPE_UNDEFINED;
                        }
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */

                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER;
                        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_MSG,"ESD_AUDIO : FILTER_TYPE:ES_FILTER filter_cons_type:AUDIO_DECODER" );
                        if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                        {

                            /* BEGIN_IRIS_LIVE_SWESP */
                            /* PURPOSE: To configure esfilter as alternate output for swesp */
#if defined(IRIS_LIVE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL,"Consumer Audio Decoder "
                                        "PID = %d, Xcon = %u",
                                        pid_list_temp->es_pid, xconnection);
                            if(XCIsLiveSubstitutionAvailable(xconnection))
                            {
                               filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                               streamType = DEMUX_STREAM_TYPE_UNDEFINED;
                                *consumer_device_path = '\0';
                            }
                            else
#endif /* defined(IRIS_LIVE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */
                            /* END_IRIS_LIVE_SWESP */
                            {
                                sprintf(consumer_device_path,"%s%d",AUDIO_DECODER_DEVICE_X, (int) gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
                            }
                        }
                        else
                        {
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Unable to configure the audio decoder - INVALID");
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }

                        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG," consumer_device_path = %s filterMode = %d streamType = %d ", consumer_device_path, filterMode, streamType );

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                        if ((prod_dev_type == PDT_MEMORYFRONTEND ) && ( (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS
                                    || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE)) )
                        {
                            retval = HDI2MSGetItemState(tschannel_xconn, &item_state);
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH, "Item run status : %d,  retval = %d\n", item_state, retval);

                            if(retval != OK)
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK, DMX_ERR, "HDI2MSGetItemState() FAILED !!! ");
                            }

                            if( (retval == OK) && (item_state == MS_ITEM_RUNNING) )
                            {
                                retval = dashAudioPidChangeSuspendPlayback(cons_dev_no,tschannel_xconn);
                                if(retval != OK)
                                {
                                     PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR," dashAudioPidChangeSuspendPlayback failed  \n");
                                }
                            }
                            else
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_MSG,"First audio pid is set, Initial Selection case...\n");
                            }
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_MSG," Different xconnection. NOT NON_TS\n");
                        }
#endif
                        if(H2CAV_ConfigureDecoder(cons_dev_no,
                                                      pid_list_temp->type,
                                                      ts_mode,
                                                      pid_list_temp->es_pid) != OK)
                        {
                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Unable to configure the audio decoder");

#if defined (SHIM_ENABLE_DAI_SDK_SWTSP)|| defined (IRIS_LIVE_SWTSP )
                                /* If audio decoder fails to configure, expected to stop here and return NOT_OK for SWTSP
                                 * platforms. Only for DMT4 platform, below condition will fail and continue further to
                                 * configure clock in case of Dolby plus audio.
                                 */
                                if ((XCIsLiveSubstitutionAvailable(xconnection)) &&
                                    (!((TRUE == SHIM_SWTSP_IsBaselineSwitchEnabled()) &&
                                   (TRUE == SHIM_SWTSP_IsAvoidDolbyPlusSupport()) &&
                                   (ESD_AUDIO_DOLBY_PLUS == pid_list->type))))
                                {
                                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                    return NOT_OK;
                                }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || IRIS_LIVE_SWTSP */
                        }

                        for (loopCount = 0; loopCount < MAX_NO_VIDEO_DECODER; loopCount++ )
                        {
                            if(gVideoDecoder[loopCount].xconnection == xconnection)
                            {
                                isClockSyncDeviceFound = TRUE;
                                break;
                            }
                        }

                        if(isClockSyncDeviceFound == TRUE)
                        {
                            HdiStatus=SHIMAttachAudioDecoderToClocksync(gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,gVideoDecoder[loopCount].clockSyncDeviceNr);
                            if (HdiStatus != OK)
                            {
                                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAttachAudioDecoderToClocksync returned error ");
                                HdiStatus=NOT_OK;
                                break;
                            }
                        }

                        if((prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET))
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */

                            )
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemConfigComponent for xcon:%d ,SHIM_HDI2MS_AUDIO,COMPONENT_REMOVE",tschannel_xconn);
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                            if ((prod_dev_type == PDT_MEMORYFRONTEND )
					&& (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS
					        || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
		   					|| prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_MSS_VOD))
                            {
                                retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                                        SHIM_HDI2MS_AUDIO,
                                                        SHIM_ConvertEncTypeESDTypetoSHIM(pid_list_temp->type),
                                                        COMPONENT_REMOVE);
                            }
                            else
#endif
                            {
                                retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                                    SHIM_HDI2MS_AUDIO,
                                                    SHIM_HDI2MS_ENCODING_AUDIO_ANY,
                                                    COMPONENT_REMOVE);
                            }
                            if(retval != OK)/* There is an error so we are aborting the configuration. */
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                    "HDI2MSItemConfigComponent failed for removing ESD_VIDEO");
                                 //arun: temporarily
                                //return retval;
                            }

                            /* abhiram: REDUCE_PLAYBACK_AUDIO_LANG_DELAY */
                            retval = dmx_get_audio_pid(tschannel, dmx_group_no, &audioPID_playback);

                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_get_audio_pid() FAILED");
                            }

                            if(xconnection_playback==tschannel_xconn)
                            {
                                if((audioPID_playback != -1) && (uint32_t)pid_list->es_pid != audioPID_playback && (pid_list->es_pid != ESD_CLEAR_PID))
                                {
                                    retval=playbackAudioPidChangeGetPosition(cons_dev_no,tschannel_xconn);
                                    if(retval != OK)
                                    {
                                        PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR," playbackAudioPidChangeGetPosition failed  \n");
                                    }
                                }
                                else
                                {
                                    PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_MSG,"First audio pid is set  audioPID_playback = %d  \n",audioPID_playback);
                                }
                            }
                            else
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_MSG," xconnection_playback   =%d  tschannel_xconnection=%d  \n",xconnection_playback,tschannel_xconn);
                            }

                            if (FALSE
#ifdef SHIM_IP_OTT_PLAYBACK
                            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR))
#endif /* SHIM_IP_OTT_PLAYBACK */
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
                            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR_VOD))
#endif /* SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_VOD))
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
                            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_IP_UDP_MULTICAST */
                            )
                            {
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
                            }
                            else
                            {
                                /* Shall not override the clocksync source if video pid is already available */
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                            }
                        }
                        else
                        {
                            /* Its live scenario, so invalidate the clocksync source and
                            look for the presence of clock filter */
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
                        }

                        /* Check if the clock filter or video decoder is set as clock source. Incase none of them is available for the service,
                        set audio decoder as the clock source */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
                        /* Now we are in, this api called for audio pid. Here, dmx_group_no has playback ts channel and
                         * rec_dmx_group_no has rec ts channel. We need to check pcr baseline is already set or not.
                         * PCR clock is always configuring in record ts channel irrsepective of any prepared baseline.
                         * So get the correct group no and ts channel which is connected with PCR.
                         */
                        if (TRUE == XCIsLiveSubstitutionAvailable(xconnection) &&
                           (FALSE == SHIM_IsPidConfigureToRecordChainOfSWTSP(ESD_PCR)))
                        {
                            clk_filter_dmx_group_no = rec_dmx_group_no;
                            clk_filter_tschannel = rec_tschannel;
                        }
                        else
                        {
                            clk_filter_dmx_group_no = dmx_group_no;
                            clk_filter_tschannel = tschannel;
                        }

                        tpid_data = shim_vdmx[clk_filter_dmx_group_no].tpid_data;

                        retval = dmx_tschannel_find_consumer_type(clk_filter_tschannel,
                                                    SHIM_DMX_FILTER_CONSUMER_CLOCK,
                                                    &tpid_data,
                                                    &found);

                        /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
                        /* PURPOSE: To configure clock source in record chain where tuner is connected */
#elif defined (IRIS_LIVE_SWTSP)
                        SHIM_Iris_IsClockFilterAttachedInLiveTschannel(xconnection, dmx_group_no, tschannel,&found);

                        /* We set 'tpid_data' to our DEMUX group data to support
                         * further calls to dmx_tschannel_find_consumer_type */
                        tpid_data = shim_vdmx[dmx_group_no].tpid_data;
#else
                        tpid_data = shim_vdmx[dmx_group_no].tpid_data;

                        retval = dmx_tschannel_find_consumer_type(tschannel,
                                                    SHIM_DMX_FILTER_CONSUMER_CLOCK,
                                                    &tpid_data,
                                                    &found);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP ||  IRIS_LIVE_SWTSP */
                        /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */


                        if (retval == OK  && found == FALSE)
                        {
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                     "Audio: PCR pid is not present trying for video pid");
                        }
                        else
                        {
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER;
                        }
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
                        /* For DAI_SDK_SWTSP also, audio decoder will be used as clock source
                         *
                         * Audio decoder will used as a clock source for live via swtsp if audio present.
                         * This may change if platform support Jitter
                         */
                        if (XCIsLiveSubstitutionAvailable(xconnection))
                        {
                            if (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER != f_dai_config_param.clocksync_source)
                            {
                                if (SHIM_SWTSP_IsBaselineSwitchEnabled () && SHIM_SWTSP_IsDolbyAudioType (pid_list_temp->type))
                                {
                                    selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                                }
                                else
                                {
                                    preferred_clock_source = f_dai_config_param.clocksync_source;
                                    selected_clock_source = f_dai_config_param.clocksync_source;
                                }
                            }
                            else
                            {
                                if (SHIM_SWTSP_IsBaselineSwitchEnabled())
                                {
                                    if (SHIM_SWTSP_IsDolbyAudioType (pid_list_temp->type))
                                    {
                                        if (OK != HDISHIM_SWTSP_StopClockFilter (rec_dmx_group_no, rec_tschannel))
                                        {
                                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "HDISHIM_SWTSP_StopClockFilter Failed");
                                        }
                                        selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                                    }
                                }
                            }
                        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

                        /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
                        /* PURPOSE: To select the preferred clock source of swtsp live */
#ifdef IRIS_LIVE_SWTSP
                        SHIM_Iris_SwitchPreferredDaiClockSyncSource(xconnection,pid_list_temp->type,&selected_clock_source,&preferred_clock_source);
#endif /* IRIS_LIVE_SWTSP */
                        /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */

                        if (selected_clock_source != SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER)
                        {
                            /* If Clock filter is already available, skip finding the new clock sync source */

                            /* In the absence of PCR Pid for LIVE scenario find the
                            suitable alternative clock sync source */
                            if ((SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER == selected_clock_source) ||
                                ( SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER == preferred_clock_source) )
                            {
                                retval = dmx_tschannel_find_consumer_type(tschannel,
                                                            SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER,
                                                            &tpid_data,
                                                            &found);
                                if (retval == OK  && found == FALSE)
                                {
                                   CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                             "Audio: Video pid is not present keeping audio as source");

                                  /*
                                   * Alternate clock source ( other then clock filter) will be configured from
                                   * Shim_Config.mk. If nothing is set then By default it will be audio decoder.
                                   * For NON-TS if the preferred clock sync source is configured to Video decoder
                                   * in shim_config.mk then set the master to Video decoder. For Audio only
                                   * content(MP3 etc) stick to Audio decoder
                                   */
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                                   if((prod_sub_type == PRODUCER_DEV_SUB_TYPE_NONTS
                                        || prod_sub_type == PRODUCER_DEV_SUB_TYPE_NONTS_SECURE) &&
                                      ((pid_list_temp->type != ESD_AUDIO) ||
                                      (pid_list_temp->es_pid != 0)))
                                   {
                                        /*
                                         * Check if VIDEO component is added or not NonTS playback
                                         * if added keep the clock source as default (video decoder)
                                         * otherwise only audio playback is initiated so
                                         * change the clock source to audio decoder
                                         */

                                        retval = HDI2MSGetItemFlags(xconnection, &shim_ms_item_flags);
                                        if (retval == OK )
                                        {
                                            if (shim_ms_item_flags & SHIM_MS_ITEM_CONFIG_ADD_VIDEO)
                                            {
                                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                                            }
                                            else
                                            {
                                                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                                          "Audio: Video component is not present keeping audio as source");
                                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
                                            }
                                        }
                                        else
                                        {
                                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                                        }
                                   }
                                   else
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK*/
                                   {
                                     selected_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
                                   }
                                }
                                else
                                {
                                    selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;

                                    /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
                                    /* PURPOSE: To switch video baseline incase unsupported audio  */
#if defined (SHIM_ENABLE_DAI_SDK_SWTSP) || defined (IRIS_LIVE_SWTSP)
                                    /* Setting video baseline incase of baseline swirch required scenario. */
                                    if ((XCIsLiveSubstitutionAvailable(xconnection)) &&
                                       (SHIM_SWTSP_IsBaselineSwitchEnabled()) &&
                                       (pid_list_temp->es_pid != ESD_CLEAR_PID))
                                    {
                                        HDISHIM_SWTSP_SetVideoBaseLineForUnSupportedAudio (cons_dev_no, 0, 0);
                                    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP ||  IRIS_LIVE_SWTSP */
                                    /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
                                }
                            }
                            else
                            {
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
                            }
                        }
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
                        else
                        {
                            /* DOLBY audio decoding not supported platform, we are attaching video decoder as clock source when dolby audio is selcted.
                             * When switch from dolby to MPEG audio, we need to reattch the clock filter source again here for other than dolby audio.
                             */
                            if (OK != HDISHIM_SWTSP_ReconfigurePCRBaseLine (rec_dmx_group_no,
                                                                            rec_tschannel,
                                                                            xconnection,
                                                                            pid_list->es_pid,
                                                                            cons_dev_no,
                                                                            CLOCK_SYNC_PCRMODE_HIGH_JITTER,
                                                                            TRUE))
                            {
                                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISHIM_SWTSP_ReconfigurePCRBaseLine Failed");
                            }
                        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

                        if ((selected_clock_source == SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER)
                            /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
                            /* PURPOSE: To configure baseline  */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE_SWTSP) || defined (IRIS_LIVE_SWESP_FIX)
                            && (TRUE == SHIM_IsAttachAudioDecoderAsClockSource (xconnection, pid_list->es_pid))
#endif /* FEATURE_DAI_SDK || IRIS_LIVE_SWESP_FIX */
                            /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
                            )
                        {
                            /* Set clock sync's source to audio decoder in case of audio only services
                            (i.e Radio service without PCR) - as per CDI spec

                            OR

                            If the PCR pid is unavailable in LIVE for an Audio-Video Service and the
                            SHIM configuration prefers audio source
                            */
                            memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);
                            //sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, cons_dev_no);

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
                            SHIM_FIND_FREE_CLOCKSYNC_TO_SELECT_MASTER_CLOCK(clkSourceIndex, clkSourceIndexInMasterClock);
					  if (clkSourceIndex != 0xFF
                  				&& clkSourceIndexInMasterClock != 0xFF)
					  {
					  	if(gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary == TRUE)
	                     		{
			                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] isPrimary[%d]",
									gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock], gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary);

		                           		gSHIMDecoderContext[cons_dev_no].bIsMasterClock = TRUE;

								retval = MASTER_CLOCK_IOCTL (gMasterClock[0].fd, MASTER_CLOCK_SELECT_CLOCK,
		                    										&gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
		                 			if(retval < 0)
		                             	{
				                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"clkSourceIndex[%d]: clockSync[%s] MASTER CLOCK [%s]",
				                                             clkSourceIndex, gClockSync[clkSourceIndex].devName, gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
		                             	}
		                              	else
		                                {
			                  		gClockSync[clkSourceIndex].bIsUsed = TRUE;
                                    		if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                                             {
                                                          sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
					                     CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clock_source_path[%s] AudioDecoder[%d]: clockSync[%s] MASTER CLOCK",
			                                				clock_source_path,
			                                				gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,
			                                				gClockSync[clkSourceIndex].devName);
                                            }
                                            	else
                                             {
		                          			CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"INVALID audio decoder");
                                              }
		                                }
	                     		}
	                  			else
	                  			{
			                           	gSHIMDecoderContext[cons_dev_no].bIsMasterClock = FALSE;
			                  		gClockSync[clkSourceIndex].bIsUsed = TRUE;
                                    		if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                                                 {
			                                 	sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
					                     CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clock_source_path[%s] AudioDecoder[%d]: clockSync[%s] ",
			                                				clock_source_path,
			                                				gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,
			                                				gClockSync[clkSourceIndex].devName);
                                                 }
                                            	else
                                            {
		                          			CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"INVALID audio decoder");
                                             }

	                  			}
                  		  	}
	                           else
	                           {
		                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"free clockSync not found");
	                           }
#else
					if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
					{
						clkSourceIndex = (uint8_t)  gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr;
	                            	sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
						CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN clock_source_path[%s] cons_dev_no[%d] for audio clock source AudioDecoderNr[%d]\n",
										  clock_source_path,
										  cons_dev_no,
										  gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
					}
					else
					{
						CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"INVALID audio decoder");
					}
#endif

                            deviceName.name = clock_source_path;
                            deviceName.length = strlen(clock_source_path) + 1;
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                         "Clock Sync source device is %s ", deviceName.name);

#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL
#ifdef SHIM_TRANSCODING_FEATURE
                                if (( CDT_DECODER_TO_DRM_TO_NETWORK != cons_type) && ( CDT_DECODER_TO_DRM_TO_FILE!= cons_type))
#endif /* SHIM_TRANSCODING_FEATURE */
                              {
                                 SHIM_SetClockSyncFeedBackControl(clkSourceIndex, feedbackControlType, FALSE);
                              }
#endif/*CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL*/

                           /*Only for clock filter the PCR mode should be configured for other */
#ifdef SHIM_TRANSCODING_FEATURE
                             if (( CDT_DECODER_TO_DRM_TO_NETWORK != cons_type) && ( CDT_DECODER_TO_DRM_TO_FILE!= cons_type))
#endif /* SHIM_TRANSCODING_FEATURE */
                            {
                               ConfigurePCRMode = FALSE;
                                  if(OK == H2CAV_AttachClockSource(clkSourceIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER,ConfigurePCRMode,jittermode,UserJitter))
                                  {
                                     CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"H2CAV_AttachClockSource succeeded for audio decoder.. ");
                                   }
                                   else
                                   {
                                     CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ERROR !!! Failed to set Audio decoder as CLOCK SYNC source .. ");
                                  }
                               }

#ifdef CLOCK_SYNC_FEATURE_REPRIMING_MODE_CONTROL
					if(gClockSync[clkSourceIndex].bIsRePrimingModeControl == TRUE)
					{
                                             unsigned long reprimemode = CLOCK_SYNC_REPRIMING_MODE_ENABLED;
                                		retval = CLOCKSYNC_IOCTL (gClockSync[clkSourceIndex].fd, CLOCK_SYNC_REPRIMING_MODE_CONTROL, &reprimemode);
						if(retval < 0)
						{
							CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CLOCK_SYNC_REPRIMING_MODE_CONTROL failed! clkSourceIndex[%d]",
												 clkSourceIndex);
						}
					}
#endif /* CLOCK_SYNC_FEATURE_REPRIMING_MODE_CONTROL */
                        }
                        break;

                    case ESD_TELETEXT:
                        streamType = MPEG_PRIVATE_STREAM_TYPE;
                        filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                        if ( pid_list->es_pid == ESD_CLEAR_PID )
                        {
                            gttxt_deviceno = SHIM_INVALID_TTXT_DEVICE_NO;
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "gttxt_deviceno set to %d", gttxt_deviceno);
                        }
                        else
                        {
                            gttxt_deviceno = vdemux_id;
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "gttxt_deviceno set to %d", gttxt_deviceno);
                        }
                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;
                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_MW_SHIM;
                        sprintf(consumer_device_path," ");
                        break;

#ifdef SHIM_TRANSCODING_FEATURE
                    case ESD_SUBTITLE:
                    {
                        streamType = MPEG_PRIVATE_STREAM_TYPE;
                        filterMode = DEMUX_ELEMENTARYFILTER_MODE_ES;
                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;

                        if (( CDT_DECODER_TO_DRM_TO_NETWORK == cons_type) || ( CDT_DECODER_TO_DRM_TO_FILE == cons_type))
                        {
                           retval = HDI2MSItemConfigComponent(tschannel_xconn,
                           SHIM_HDI2MS_SUBTITLE,
                           SHIM_ConvertEncTypeESDTypetoSHIM(pid_list_temp->type),
                           COMPONENT_REMOVE);
                        }
                    }
                    break;
#endif /* SHIM_TRANSCODING_FEATURE */

                    case ESD_PCR:
                        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_MSG,"ESD_PCR : FILTER_TYPE:CLOCK_FILTER filter_cons_type:CLOCK" );
                        filter_type = SHIM_DMX_FILTER_TYPE_CLOCK_FILTER;
                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_CLOCK;
                        sprintf(consumer_device_path," ");
                        break;

                    default:
                        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "ESDEC type is not valid %d", pid_list_temp->type);
                        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "returning NOT_OK");
                        return PARAMETER_ERROR;
                }

                    retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, filter_type, filter_cons_type, -1);
                    if(retval != OK)
                    {
                        DEMUX_DBG(FEATURE_DMX_TPID, DMX_WARN, "dmx_tpid_resource_deallocate() FAILED");
                    }
                /*SATS : if PID is ESD_CLEAR_PID or if the  video_filter_id is valid then close the ES filter and TPID
                      video_filter_id valid  case may not come if core properly clears the video PID using ESD_CLEAR_PID*/

                if(pid_list->es_pid== ESD_CLEAR_PID)
                {
                    pid_list_temp++;
                    DEMUX_DBG(FEATURE_DMX_TPID, DMX_MSG,"clear pid success: pid_list_temp = 0x%x ", pid_list_temp );
                    continue;
                }

                if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_CLOCK)
                {
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
                        /*
                         * If DAI clock configuration supports clock filter as clock source
                         * than use PCR as clock source and select PCR clock source for
                         * non DAI service
                         */
                     if (!(XCIsLiveSubstitutionAvailable(xconnection)) ||
                        (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER == f_dai_config_param.clocksync_source))
                    /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
                    /* PURPOSE: To configure clock source for iris live in swtsp mode  */
#elif defined (IRIS_LIVE_SWTSP)
                     if ( SHIM_Iris_IsConfigureClockFilterSource(xconnection, IsPluggableTuner) == TRUE )
#else
                     if ( IsPluggableTuner == FALSE )
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP  */
                     /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
                     {
#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL
                           SHIM_SetClockSyncFeedBackControl(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                           gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                           gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                           feedbackControlType,FALSE);

#endif /* CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL */
                          retval = dmx_clock_filter_open_attach_clock(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                           gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                           gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                           dmx_group_no,&clockfilter);
                          if(retval != OK)
                          {
                              DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_clock_filter_open_attach_clock() FAILED");
                              DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                              return NOT_OK;
                          }

                          /* BEGIN_IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL */
                          /* PURPOSE: configure the clock filter in playback TS channel  */
#ifdef IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL
                          SHIM_Iris_SwitchTschannelForPlayback(xconnection, ESD_PCR, &tschannel_no, &dmx_group_no, &tschannel );
#endif /* IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL */
                          /* END_IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL */

                          retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, pid_list_temp->es_pid , SHIM_DMX_FILTER_TYPE_CLOCK_FILTER, clockfilter, NULL,xconnection);
                          if(retval != OK)
                          {
                              DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_tpid_open_to_configure_and_attach_filter FAILED! close clock_filter:%d", clockfilter->filter_id);

                              if( (retval =  dmx_clock_filter_close(clockfilter) ) != OK)
                              {
                                  DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_close FAILED");
                              }
                              DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                              return NOT_OK;
                          }

                          do
                          {
                              retval = dmx_clock_filter_get_filter_id(clockfilter, &clock_filter_id);
                              if(retval != OK)
                              {
                                  DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_get_filter_id FAILED");
                                  break;
                              }

                              memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);
                              //sprintf(clock_source_path, "%s%u%s%u", DEMUX_DEVICE_NAME, dmx_group_no, CLOCK_FILTER,clock_filter_id);

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
                        SHIM_FIND_FREE_CLOCKSYNC_TO_SELECT_MASTER_CLOCK(clkSourceIndex, clkSourceIndexInMasterClock);
				  if (clkSourceIndex != 0xFF
              				&& clkSourceIndexInMasterClock != 0xFF)
				  {
				  	if(gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary == TRUE)
	                  		{
		                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] isPrimary[%d]",
								gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock], gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary);

		                       	gSHIMDecoderContext[cons_dev_no].bIsMasterClock = TRUE;

						retval = MASTER_CLOCK_IOCTL (gMasterClock[0].fd, MASTER_CLOCK_SELECT_CLOCK,
		                										&gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
		             			if(retval < 0)
		                         	{
			                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"clkSourceIndex[%d]: clockSync[%s] MASTER CLOCK [%s]",
			                                             clkSourceIndex, gClockSync[clkSourceIndex].devName, gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
		                         	}
		                          	else
		                          {
		                  		  	gClockSync[clkSourceIndex].bIsUsed = TRUE;
		                           		sprintf(clock_source_path, "%s%u%s%u", DEMUX_DEVICE_NAME, dmx_group_no, CLOCK_FILTER,clock_filter_id);

			                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] MASTER CLOCK", gClockSync[clkSourceIndex].devName);
		                          }
	                  		}
               			else
               			{
						gSHIMDecoderContext[cons_dev_no].bIsMasterClock = FALSE;
                  		  		gClockSync[clkSourceIndex].bIsUsed = TRUE;
                              sprintf(clock_source_path, "%s%u%s%u", DEMUX_DEVICE_NAME, dmx_group_no, CLOCK_FILTER,clock_filter_id);

	                          		CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] ", gClockSync[clkSourceIndex].devName);
               			}
              		  }
                       else
                       {
                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "free clockSync not found");
                       }
#else

#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
			CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN cons_dev_no[%d] for Demux clock source ClockSyncDeviceNr[%d]\n",
				   		cons_dev_no, gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr);

			clkSourceIndex = 	(uint8_t) gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr;

#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
			CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN cons_dev_no[%d] for Demux clock source VideoDecoderNr[%d]\n",
				   		cons_dev_no,gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

			clkSourceIndex = 	(uint8_t) gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                     sprintf(clock_source_path, "%s%u%s%u", DEMUX_DEVICE_NAME, dmx_group_no, CLOCK_FILTER,clock_filter_id);
#endif
                              deviceName.name = clock_source_path;
                              deviceName.length = strlen(clock_source_path) + 1;
                              DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_IMP_MSG,
                                                          "AttachDecoderDemux() Clock Sync source device is %s ", deviceName.name);
#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
                              SHIM_UpdateClockSyncParams(vdemux_id,clkSourceIndex);
#endif


#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                              if((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_UDP_VOD))
                              {
                                  ConfigurePCRMode = FALSE;
                              }
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */

#ifdef FEATURE_DAI_SDK
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
                              if((XCIsLiveSubstitutionAvailable(xconnection)) &&
                                 (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER == f_dai_config_param.clocksync_source))
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */
#ifdef SHIM_ENABLE_DAI_SDK_SWESP
                              if((XCIsLiveSubstitutionAvailable(xconnection)) &&
                                 (0 != f_dai_config_param.clock_user_jitter_in_ms))
#endif /*SHIM_ENABLE_DAI_SDK_SWESP */
                              {
                                  SHIM_SetUserClockSyncJitterValue (clkSourceIndex,
                                                                    f_dai_config_param.clock_user_jitter_in_ms);
                                  ConfigurePCRMode = TRUE;
                                  jittermode = CLOCK_SYNC_PCRMODE_HIGH_JITTER;
                                  UserJitter = TRUE;
                              }
#if defined (SHIM_ENABLE_DAI_SDK_SWTSP) || defined (SHIM_ENABLE_DAI_SDK_SWESP)
                              else
                              {
                                  /* Reset the user jitter value here */
                                  SHIM_SetUserClockSyncJitterValue (clkSourceIndex, 0);
                              }
#endif /* defined (SHIM_ENABLE_DAI_SDK_SWTSP) || defined (SHIM_ENABLE_DAI_SDK_SWESP) */

#endif /* FEATURE_DAI_SDK */


                             /* BEGIN_IRIS_LIVE */
                             /* PURPOSE: Configure Clock Jitter for IRIS enabled service  */
#ifdef IRIS_LIVE
                              SHIM_Iris_ConfigureClockSyncJitter(xconnection, clkSourceIndex,&jittermode,&UserJitter, &ConfigurePCRMode);
#endif /* IRIS_LIVE */
                             /* END_IRIS_LIVE */

                              if(OK == H2CAV_AttachClockSource(clkSourceIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER,ConfigurePCRMode,jittermode,UserJitter))
                              {
                                  DEMUX_DBG(FEATURE_PVR_PLAYBACK,DMX_MSG,
                                      "AttachDecoderDemux() - H2CAV_AttachClockSource succeeded .. ");
                              }
                              else
                              {
                                  DEMUX_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR,
                                      "AttachDecoderDemux() - ERROR !!! Failed to set CLOCK SYNC source .. ");
                                  break;
                              }
#ifdef SHIM_ENABLE_DAI_SDK_SWESP
                              /* As from CDI spec 8.1.1.9*/
                              /* Enable the decoder lock mode if it is not alredy enabled. */
                              if((XCIsLiveSubstitutionAvailable(xconnection)))
                              {
                                  HDIEnableClockSyncDecoderLock(clkSourceIndex);
                              }
#endif
                              retval = dmx_clock_filter_start(clockfilter);
                              if(retval != OK)
                              {
                                  DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_start FAILED");
                                  break;
                              }
                          }while(0);

                          if ( OK != retval )
                          {
                              DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"Calling resource dealloc Closing tpid filter and clock filter");

                              /* BEGIN_IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL */
                              /* PURPOSE: configure the clock filter in playback TS channel  */
#ifdef IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL
                              SHIM_Iris_SwitchTschannelForPlayback(xconnection, ESD_PCR, &tschannel_no, &dmx_group_no, &tschannel );
#endif /* IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL */
                              /* END_IRIS_LIVE_SWTSP_CLOCKFILTER_CONFIG_IN_PLAYBACK_TSCHANNEL */

                              if ( (retval = dmx_tpid_resource_deallocate (dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_CLOCK_FILTER, filter_cons_type, -1 ) ) != OK )
                              {
                                  DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR,"dmx_tpid_resource_deallocate failed ");
                              }
                              DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                              return NOT_OK;
                          }
                     } /* ( IsPluggableTuner == FALSE ) */
            	} /* SHIM_DMX_FILTER_CONSUMER_CLOCK */
            else
            {
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
#ifndef DEMUX_PES_INJECTION_SUPPORT
                if (prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
                	&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
                	&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                {
                    if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM)
                    {
                        tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
                        retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_MW_CORE, -1,&tpidfilter);
                        if(retval != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG, "CORE is not consumer yet FAILED");
                        }

                        if(tpidfilter)
                        {
                            int tpid_pid;

                            retval = dmx_tpid_get_pid(tpidfilter, &tpid_pid);
                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "tpid not set for the tpidfilter error");

                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                return NOT_OK;
                            }

                            if(tpid_pid == pid_list_temp->es_pid)
                            {
                                retval = dmx_tpid_get_opened_es_filter(tpidfilter,&es_filter);
                                if(retval != OK)
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");

                                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                    return NOT_OK;
                                }
                            }
                            else
                            {
                                tpidfilter = NULL;
                            }
                        }

                    }

                    retval = dmx_es_filter_open(dmx_group_no, &es_filter, filter_cons_type);
                    if(retval != OK)
                    {
                        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_open() FAILED");
                        return NOT_OK;
                    }

                    if (es_filter->mw_info)
                    {
                        /* Set vdemux_id in esfilter mw_info. pes_data_filter_id and filter_qualifier
                           are unused in this usecase so we set them to -1 */
                        if (OK != dmx_es_filter_set_filterId_filterQualifier_vdemuxNo(es_filter, -1, -1,
                                                                                      vdemux_id))
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,
                                      "dmx_es_filter_set_filterId_filterQualifier_vdemuxNo() FAILED");
                            return NOT_OK;
                        }
                    }

#if defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
                       if(XCIsLiveSubstitutionAvailable(xconnection))
                       {
                            if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER)
                            {
                                retval = dmx_es_filter_set_bufSize(es_filter, VIDEO_ES_FILTER_BUFFER_SIZE);
                                if(retval != OK)
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_bufSize() FAILED for video");
                                }
                                else
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL, "Video esfilter configured for memory output with buffer size %d",VIDEO_ES_FILTER_BUFFER_SIZE );
                                }
                            }
                            if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER)
                            {
                                retval = dmx_es_filter_set_bufSize(es_filter, AUDIO_ES_FILTER_BUFFER_SIZE);
                                if(retval != OK)
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_bufSize() FAILED for audio");
                                }
                                else
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL, "Audio esfilter configured for memory output with buffer size %d",AUDIO_ES_FILTER_BUFFER_SIZE );
                                }
                            }
                        }
#endif /* defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */

                   /* BEGIN_IRIS_LIVE_SWESP */
                   /* PURPOSE: Configure esfilter device as alternate memory output mode for IRIS  */
#ifdef IRIS_LIVE_SWESP
                    SHIM_Iris_ConfigureEsfilterAsAlternate(xconnection,filter_cons_type, es_filter );
#endif /* IRIS_LIVE_SWESP */
                   /* END_IRIS_LIVE_SWESP */

                    if(tpidfilter == NULL)
                    {
                        if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM)
                        {
                            ULONG tempelemfilterbuffsize = 0;

                            /*Do this checking for backward compatible with DemuxControlv2*/
                            if (shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize )
                            {
                                tempelemfilterbuffsize = shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize + bufsize;
                            }

                            /*Only checking is done for elementary buff size capability*/
                            if (tempelemfilterbuffsize > shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize)
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Trying to allocate more elem buff size:%lu Max;%lu",tempelemfilterbuffsize,shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize);
                            }

                            retval = dmx_es_filter_set_bufSize(es_filter, bufsize);
                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_setBufSize() FAILED");

                                /*Since this condition is entered only on new section filter open passed -1*/
                                if ((retval =  dmx_es_filter_close(es_filter, -1)) != OK )
                                {
                                   DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_close() FAILED");
                                }
                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                return NOT_OK;
                            }

                            shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize += bufsize;

                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_IMP_MSG,
                                      "ESFILTER MaxPoolSize %u, AllocatedPoolSize is %u after allocating %u bytes",
                                      shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize,
                                      shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize,
                                      bufsize);
                        }
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
			if (prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
                && prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
				&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
			  {
                    /* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
                    /* PURPOSE: For SWESP clock configure  */
#ifdef IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN
                    SHIM_Iris_ConfigurePidForDecramblerInPlaybackChain(xconnection, vdemux_id,pid_list_temp->type,pid_list_temp->es_pid );
#endif /* IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
                    /* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
                        if (XCIsLiveSubstitutionAvailable(xconnection))
                        {
                            /* Need to set teletext pids in REMUX if descrambler
                               is attached to the playback chain.
                               Other pid (VIDEO/AUDIO) config done from DAI SDK */
                            if ((ESD_TELETEXT == pid_list_temp->type) &&
                                (SHIM_SwtspGetConfigDescramblerInPlaybackChain()))
                            {
                                if ((retval = HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice (vdemux_id,
                                                                                             pid_list_temp->es_pid,
                                                                                             HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_TELETEXT)) != OK)
                                {
                                    DEMUX_DBG (FEATURE_DMX_TPID, DMX_ERR, "HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice Failed");
                                }
                            }
                        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */
                        retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, pid_list_temp->es_pid, SHIM_DMX_FILTER_TYPE_ES_FILTER, es_filter, NULL,xconnection);
                        if(retval != OK)
                        {
	                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_open_to_configure_and_attach_filter FAILED");
                            if( (retval = dmx_es_filter_close(es_filter, filter_cons_type)) != OK  )
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_close FAILED");
                            }

                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }

                        retval = dmx_es_filter_set_filter(es_filter, streamType, filterMode, consumer_device_path);
                        if(retval != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_set_filter FAILED");

                            if ((retval =  dmx_tpid_resource_deallocate (dmx_group_no, tschannel_no, filter_type, filter_cons_type, -1 )) != OK )
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_resource_deallocate FAILED");
                            }
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }

			   }
#ifdef DEMUX_PES_INJECTION_SUPPORT
			   else
			   {
				if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER
					|| filter_cons_type == SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER) /* currently AV is only considered for non-TS */
				{
					es_filter->filterMode  = filterMode;
					es_filter->streamType  = streamType;

	                        	retval = dmx_find_esfilter_and_attach_tsChannel(dmx_group_no, tschannel_no, pid_list_temp->es_pid, es_filter, consumer_device_path);

	                        if(retval != OK)
	                        {
	                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tschannel_get_esfilter_from_filterId FAILED");
	                            if( (retval = dmx_es_filter_close(es_filter, filter_cons_type)) != OK  )
	                            {
	                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_close FAILED");
	                            }

	                            return NOT_OK;
	                        }
				}
			   }
#endif
                    }

                    if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM )
                    {
                        SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS  cons_run_status;

                        retval = dmx_es_filter_get_consumers_run_status(es_filter, &cons_run_status);
                        if ( OK != retval )
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tschannel_get_esfilter_from_filterId FAILED");
                        }

                        retval = dmx_es_filter_start_stop_filter(es_filter, 1);
                        if(retval != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_start_stop_filter FAILED");
                            if ( (retval = dmx_es_filter_close(es_filter, SHIM_DMX_FILTER_CONSUMER_MW_SHIM )) != OK )
                            {
                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "dmx_es_filter_close failed");
                            }

                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }
                        else
                        {
                            cons_run_status |= SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING;
                            dmx_es_filter_set_consumers_run_status(es_filter  ,cons_run_status);
                        }
                        shim_dmx_write_pes_fifo();
                   }
                }
            }

            switch(pid_list_temp->type)
            {
                case ESD_VIDEO:
                case ESD_VIDEO_HD:
		case ESD_VIDEO_HEVC:
                case ESD_VIDEO_MPEG1:
                case ESD_VIDEO_VC1:
                case ESD_VIDEO_SO_SPARK:
                case ESD_VIDEO_ON2_VP6:
                case ESD_VIDEO_YUV422:
                case ESD_VIDEO_YUV420:
                case ESD_VIDEO_MPEG4:
                case ESD_VIDEO_MPEG4_HD:
                case ESD_VIDEO_MPEG4_P2:
                    if((prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET))
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
                                     )
                    {
                        retval = HDI2MSSetPids(tschannel_xconn,SHIM_HDI2MS_VIDEO,(uint32_t)pid_list_temp->es_pid);
                        if(retval != OK)
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                "HDI2MSSetPids() - status = %d", retval);
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                                "HDI2MSSetPids() ");
                        }
                        PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemConfigComponent for xcon:%d ,SHIM_HDI2MS_VIDEO,COMPONENT_ADD",tschannel_xconn);
                        retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                        SHIM_HDI2MS_VIDEO,
                                        (((ESD_VIDEO == pid_list_temp->type) || ESD_VIDEO_HD == pid_list_temp->type) ?
                                        SHIM_HDI2MS_ENCODING_VIDEO_MPEG2 : (ESD_VIDEO_HEVC == pid_list_temp->type) ? SHIM_HDI2MS_ENCODING_VIDEO_HEVC : SHIM_HDI2MS_ENCODING_VIDEO_MPEG4),
                                        COMPONENT_ADD);

                        if(retval != OK)
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                "HDI2MS_ItemConfigComponent(VIDEO) - status = %d", retval);
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH, "HDI2MS_ItemConfigComponent(VIDEO) ");

#ifdef SHIM_TRANSCODING_FEATURE
                            /*Encoder source attach and configure */

#endif /* SHIM_TRANSCODING_FEATURE */
                        }
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                        /*
                         * In case of DASH period change(PMT UPDATE with codec change in video),
                         * resume the audio which was already suspended(if any).
                         * There is no multi period for HLS playback.
                         */
                        if (IS_HTTP_NONTS_PLAYBACK_TYPE(prod_dev_type, prod_sub_type))
                        {
                            dashResumeMSAudioOnVideoPidUpdate(cons_dev_no, tschannel_xconn, prod_sub_type);
                        }
#endif
                    }
                    break;
                case ESD_AUDIO_DTS:
                case ESD_AUDIO_DOLBY_TRUE_HD:
                case ESD_AUDIO_WMA9:
                case ESD_AUDIO_WMA_PRO:
                case ESD_AUDIO_FLAC:
                case ESD_AUDIO_VORBIS:
                case ESD_AUDIO:
                case ESD_AUDIO_AC3:
                case ESD_AUDIO_DOLBY_PLUS:
                case ESD_AUDIO_MPEG4:
                case ESD_AUDIO_MPEG4_HE_AAC:
                case ESD_AUDIO_MPEG4_HE_AAC_V2:
                case ESD_AUDIO_MPEG2_AAC:
				{
					uint8_t devNo = 0xFF;
                    demux_elementry_filter.streamType = streamType;
                    demux_elementry_filter.filterMode = filterMode;
                    demux_elementry_filter.outputDevice.length = strlen(consumer_device_path);
                    demux_elementry_filter.outputDevice.name = consumer_device_path;

					if(gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
					{
						devNo = gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr;
						gAudioDecoder[devNo].xconnection = xconnection;
						DEMUX_DBG(FEATURE_DMX_TPID,SHIM_LOG_DEBUG_HIGH, "audio xconn[%d] devNo[%d] logical-cons_dev_no[%d]\n",
							      tschannel_xconn,devNo, cons_dev_no);
					}
					else
					{
						DEMUX_DBG(FEATURE_DMX_TPID,SHIM_LOG_DEBUG_HIGH, "devNo[%d] cons_dev_no[%d]\n",devNo, cons_dev_no);
					}

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
			if (prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
                && prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
				&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                    {
		                        if( devNo == 0xFF ||OK!=SHIMSaveAudioESfilterConfig(devNo,es_filter->fd,demux_elementry_filter))
                        {
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "SHIMSaveAudioESfilterConfig failed");
                        }
                    }

                    if((prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			|| ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET))
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
                        )
                    {
                        retval = HDI2MSSetPids(tschannel_xconn,SHIM_HDI2MS_AUDIO,(uint32_t)pid_list_temp->es_pid);
                        if(retval != OK)
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "HDI2MSSetPids() - status = %d", retval);
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH, "HDI2MSSetPids() ");
                        }
                        PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemConfigComponent for xcon:%d ,SHIM_HDI2MS_AUDIO,COMPONENT_ADD",tschannel_xconn);

        #ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                        if ((prod_dev_type == PDT_MEMORYFRONTEND ) &&
					(PRODUCER_DEV_SUB_TYPE_NONTS == prod_sub_type
					|| PRODUCER_DEV_SUB_TYPE_NONTS_SECURE== prod_sub_type
					|| PRODUCER_DEV_SUB_TYPE_MSS_VOD == prod_sub_type))
                        {
                            retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                                                SHIM_HDI2MS_AUDIO,
                                                                SHIM_ConvertEncTypeESDTypetoSHIM(pid_list_temp->type),
                                                                COMPONENT_ADD);
                        }
                        else
        #endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                        {
                            retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                                                SHIM_HDI2MS_AUDIO,
                                                                SHIM_HDI2MS_ENCODING_AUDIO_ANY,
                                                                COMPONENT_ADD);
                        }


                        if(retval != OK)
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                "HDI2MS_ItemConfigComponent(VIDEO) - status = %d", retval);
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH, "HDI2MS_ItemConfigComponent(VIDEO) ");
                        }

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                        if ((prod_dev_type == PDT_MEMORYFRONTEND ) &&
                                        (PRODUCER_DEV_SUB_TYPE_NONTS == prod_sub_type
                                        || PRODUCER_DEV_SUB_TYPE_NONTS_SECURE== prod_sub_type))
                        {
                            retval = HDI2MSGetItemState(tschannel_xconn, &item_state);

                            if(retval != OK)
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK, DMX_ERR, "HDI2MSGetItemState() FAILED !!! ");
                            }

                            if( (retval == OK) && (item_state == MS_ITEM_STOPPED) )
                            {
                                /*change in audio language during playback*/
                                retval= dashAudioPidChangeResumePlayback(cons_dev_no,tschannel_xconn);
                                if(retval != OK)
                                {
                                    PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR," dashAudioPidChangeResumePlayback failed ");
                                }
                            }
                            else
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_WARN,"First audio pid is set ");
                            }
                        }
#endif

                        if(xconnection_playback==tschannel_xconn)
                        {
                            if((audioPID_playback != -1) &&(uint32_t)pid_list->es_pid != audioPID_playback)
                            {
                                /*change in audio language during playback*/
	                                retval= playbackAudioPidChangeSetPosition(cons_dev_no,tschannel_xconn);
                                if(retval != OK)
                                {
                                    PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR," playbackAudioPidChangeSetPosition failed ");
                                }
                            }
                            else
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_WARN,"First audio pid is set  audioPID_playback = %d ",audioPID_playback);
                            }
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR,"xconnection_playback = %d  tschannel_xconnection = %d ",xconnection_playback,tschannel_xconn);
                        }
                    }
	                } /* case ESD_AUDIO_x */
                }
                pid_list_temp++;
        	}  /* while(pid_list_temp < (pid_list + no_components)) */
        }
            break;
        case CDT_FILE:
        case CDT_DRM_TO_NETWORK:
#ifdef PVR_SUPPORTED
            if((retval = shim_set_remux_tpidfilter(vdemux_id,xconnection, no_components, pid_list)) != OK)
            {
                REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetConsumerPidXt(): setRemuxTpidFilter () failed for demux =%d",(int)vdemux_id);
            }
#else
            DEMUX_DBG(FEATURE_DMX_TPID,SHIM_LOG_ERROR,"Remux device is not supported ");
#endif
            break;
        default:
            break;
    }

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "All success, returning OK");

    return OK;
}

/************************************************************************************/
/*  FUNCTION    :   HDISetConsumerPidsXt()                                          */
/*  DESCRIPTION :   This function defines the PIDs that the given demultiplexer     */
/*                  should extract from the device that    produces data and forward*/
/*                  to the device that consumes    data. The function passes a      */
/*                  list of    PIDs, each PID has a defined type of data            */
/*  INPUTS      :   vdemux_id       :   Identifies the demux device to configure    */
/*                  no_components   :   The number of component or PIDs in list     */
/*                  pid_list        :   Pointer to the PID list                     */
/*  VALID RANGE :   vdemux_id       :   demux device previously configured by a call*/
/*                                      to HDIDemuxRouteXt()                        */
/*                  no_components   :   Number of pids in list                      */
/*                  pid_list        :   Where a consumer device has a restriction in*/
/*                                      the number of PIDs it can process.          */
/*  OUTPUTS     :   None.                                                           */
/*  RETURNS     :   HDI_STATUS                                                      */
/*                  OK - Success.                                                   */
/*                  NOT_OK                                                          */
/*                  PARAMETER_ERROR                                                 */
/*                  HARDWARE_RESTRICTION                                            */
/*  NOTES       :   None.                                                           */
/*  Called By   :   Core.                                                           */
/************************************************************************************/
HDI_STATUS HDISetConsumerPidsXt(DEVICE_NO vdemux_id, UBYTE no_components, ESDESC *pid_list)
{
    int                 tschannel_no = 0, dmx_group_no = 0, retval, clock_filter_id,audioPID_playback =-1;
    SHIM_DMX_TSCHANNEL                *tschannel = NULL;
    SHIM_DMX_TPID_FILTER                *tpidfilter=NULL;
    SHIM_DMX_TPID_FILTER                *tpid_data = NULL;
    SHIM_DMX_ESFILTER                      *es_filter=NULL;
    SHIM_DMX_CLOCK_FILTER             *clockfilter=NULL;
    ESDESC              *pid_list_temp = NULL;
    CONSUMER_DEV_TYPE   cons_type;
    int t_cons_type = 0;
    PRODUCER_DEV_TYPE   prod_type;
    SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type=0;
    SHIM_DMX_FILTER_TYPE         filter_type=0;
    int                 streamType=0, filterMode=0, prod_dev_no, cons_dev_no, tschannel_xconn, ts_mode;
    size_t              bufsize=MAX_PES_BUFFER_SIZE;
    char consumer_device_path[NDS_MAX_DEV_LENGTH];
    UBYTE temp_components = no_components;
    ESDESC *temp_pid_list;
    DemuxElementaryfilter demux_elementry_filter;
    int                     found = TRUE;
    BOOLEAN ConfigurePCRMode = TRUE,UserJitter = FALSE;
    uint32_t jittermode = CLOCK_SYNC_PCRMODE_INVALID;
    int type_device_num = -1,IsPluggableTuner = FALSE;
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

   SHIM_CLOCKSYNC_SOURCE selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
   SHIM_CLOCKSYNC_SOURCE preferred_clock_source;

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_ENTRY, "DEVICE_CHIAIN :"
                      "vdemux_id     = %d\n"
                      "no_components = %d\n"
                      "type          = %d\n"
                      "pid           = %d",
                      vdemux_id, no_components, pid_list->type, pid_list->es_pid);

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);
    VALIDATE_PARAM(pid_list);

    do
    {
        retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
            break;
        }
        retval = dmx_tschannel_get_prod_type_prod_no(tschannel, &prod_type, &prod_dev_no);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_prod_type_prod_no() FAILED");
            break;
        }
        retval = dmx_tschannel_get_cons_type_cons_no(tschannel,&cons_type, &cons_dev_no);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_cons_type_cons_no() FAILED");
            break;
        }

      t_cons_type = cons_type;

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "HDISetConsumerPidsXt: audioDecoderNr[%d] videoDecoderNr[%d]\n",
            gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,
            gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

        retval = dmx_tschannel_get_xconn(tschannel, &tschannel_xconn);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_cons_type() FAILED");
            break;
        }
        retval = dmx_tschannel_get_ts_mode(tschannel, &ts_mode);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_ts_mode() FAILED");
            break;
        }
    }while(0);

    if ( OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
        return retval;
    }
	preferred_clock_source=  SHIM_GetPreferredClockSyncSource(gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr);

#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    retval =  COREGetProducerDevInfo(
                        tschannel_xconn,
                        &prod_dev_type,
                        &prod_sub_type);

    if (OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR," COREGetProducerDevInfo failed xconnection %d",tschannel_xconn);
    }
#endif/* IP_FRONTEND_SUPPORTED || SHIM_MEMORY_FRONDEND_SUPPORTED */

   type_device_num = SHIM_GetTypeMapIndex(prod_type, prod_dev_no);

   if ( -1 != type_device_num )
   {
      if ( TRUE == SHIM_IsPluggableTunerDevice(type_device_num))
      {
         IsPluggableTuner = TRUE;
      }
   }

   if ( (prod_type ==  PDT_MEMORYFRONTEND)
   || (prod_type ==  PDT_IPFRONTEND)
   || (IsPluggableTuner == TRUE ))
   {
      jittermode = CLOCK_SYNC_PCRMODE_HIGH_JITTER;
   }
   else
   {
      jittermode = CLOCK_SYNC_PCRMODE_BROADCAST_JITTER;
   }

    temp_pid_list = pid_list;
    while(temp_components--)
    {
        if(temp_pid_list->es_pid == ESD_CLEAR_PID)
        {
            DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG,"HDISetConsumerPIDsXt  ESD_CLEAR_PID request from core for PID Type = 0x%x \n",temp_pid_list->type);
        }
        else
        {
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            if (prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
                && prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
                && prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
            {
                if ((temp_pid_list->es_pid < MINIMUM_MPEG_PID) || (temp_pid_list->es_pid > MAXIMUM_MPEG_PID))
                {
                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Pid value for es_type %d is wrong", temp_pid_list->type);
                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning PARAMETER_ERROR");
                    return PARAMETER_ERROR;
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG,"XCon: %d, pid = 0x%x, pid_type = 0x%x\n",tschannel_xconn, temp_pid_list->es_pid,temp_pid_list->type);
                }
            }
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            else
            {
                DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG,"Producer subtype is NONTS/MSS VOD so no PID check performed");
            }
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
        }

        if(temp_pid_list->type == ESD_VIDEO_MPEG4_HD)
        {
            temp_pid_list->type = ESD_VIDEO_MPEG4;
        }
        temp_pid_list++;
    }

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    switch(t_cons_type)
    {
        case CDT_DECODER_TO_DRM_TO_NETWORK:
	case CDT_DECODER_TO_DRM_TO_FILE:
        case CDT_DECODER:
        {
            char                    clock_source_path[NDS_MAX_DEV_LENGTH];
            DeviceName              deviceName;
            uint8_t clkSourceIndex = 0xFF;
#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
            uint8_t clkSourceIndexInMasterClock = 0xFF;
#endif

            pid_list_temp = pid_list;
            while(pid_list_temp < (pid_list + no_components))
            {
                switch(pid_list_temp->type)
                {
                    case ESD_VIDEO:
                    case ESD_VIDEO_HD:
                           streamType = MPEG2_13181_1;
                    case ESD_VIDEO_MPEG4:
                    case ESD_VIDEO_MPEG4_HD:
                        if(pid_list_temp->type == ESD_VIDEO_MPEG4 || pid_list_temp->type == ESD_VIDEO_MPEG4_HD)
                        {
                            streamType = MPEG4_13181_1;
                        }
			case ESD_VIDEO_HEVC:
				streamType = MPEGH_23008_2;
                        filterMode = DEMUX_ELEMENTARYFILTER_MODE_ES;
                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;
                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER;

			DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG, "filter_cons_type:[Video] %d\n", filter_cons_type);

                        sprintf(consumer_device_path,"%s%d",VIDEO_DECODER_DEVICE_X, (int) gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

                        if(H2CAV_ConfigureDecoder(cons_dev_no, /* logical decoder */
                                                      pid_list_temp->type,
                                                      ts_mode,
                                                      pid_list_temp->es_pid) != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Unable to configure the video decoder");
                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                return NOT_OK;
                            }

                        if((prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
                            )
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemConfigComponent for xcon:%d ,SHIM_HDI2MS_VIDEO,COMPONENT_REMOVE",tschannel_xconn);
                            retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                        SHIM_HDI2MS_VIDEO,
                                        (((ESD_VIDEO == pid_list_temp->type) || ESD_VIDEO_HD == pid_list_temp->type) ?
                                        SHIM_HDI2MS_ENCODING_VIDEO_MPEG2 : ((ESD_VIDEO_HEVC == pid_list_temp->type) ? SHIM_HDI2MS_ENCODING_VIDEO_HEVC : SHIM_HDI2MS_ENCODING_VIDEO_MPEG4)),
                                        COMPONENT_REMOVE);

                            if(retval != OK)/* There is an error so we are aborting the configuration. */
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                   "HDI2MSItemConfigComponent failed for removing ESD_VIDEO");

                               //arun: temporarily: find out the scenario
                               //return retval;
                            }
                            /* Set clock sync's source to Video decoder in case of playback -
                              as per CDI spec */

                            /* In case of memory frontends and file producer types,
                                video decoder shall be the clocksync source if PCR pid is unavailable */

                            if(FALSE
#ifdef SHIM_IP_OTT_PLAYBACK
            ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR))
#endif /* SHIM_IP_OTT_PLAYBACK */
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
            ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR_VOD))
#endif /* SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
            ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_VOD))
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_IP_UDP_MULTICAST */
                            )
                            {
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
                            }
                            else
                            {
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                             }
                        }
                        else
                        {
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
                        }

                        tpid_data = shim_vdmx[dmx_group_no].tpid_data;

                        retval = dmx_tschannel_find_consumer_type(tschannel,
                                                            SHIM_DMX_FILTER_CONSUMER_CLOCK,
                                                            &tpid_data,
                                                            &found);

                        if (retval == OK  && found == FALSE)
                        {
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                             "Video: PCR pid is not present keeping video as source");
                        }
                        else
                        {
                            /* Clock filter is always the prefered clocksync source
                            subject to availability */
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER;
                        }

                        /* In Case of live without PCR PID, Check the preferred clock sync source  */
                        if (selected_clock_source == SHIM_CLOCKSYNC_SOURCE_INVALID)
                        {
                            if (preferred_clock_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER)
                            {
                                selected_clock_source= SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                            }
                        }

                        /* Set Video decoder as clock sync source if its selected */
                        if ( selected_clock_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER )
                        {
                            memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
                            SHIM_FIND_FREE_CLOCKSYNC_TO_SELECT_MASTER_CLOCK(clkSourceIndex, clkSourceIndexInMasterClock);
					  if (clkSourceIndex != 0xFF
                  				&& clkSourceIndexInMasterClock != 0xFF)
                  		  {
                  		  	if (gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary == TRUE)
                  		  	{
		                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] isPrimary[%d]",
								gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock], gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary);

							gSHIMDecoderContext[cons_dev_no].bIsMasterClock = TRUE;

							retval = MASTER_CLOCK_IOCTL (gMasterClock[0].fd, MASTER_CLOCK_SELECT_CLOCK,
	                    										&gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
	                 		if(retval < 0)
	                             	{
			                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"clkSourceIndex[%d]: clockSync[%s] MASTER CLOCK [%s]",
			                                             clkSourceIndex, gClockSync[clkSourceIndex].devName, gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
	                             	}
	                              	else
	                                {
		                  		gClockSync[clkSourceIndex].bIsUsed = TRUE;
		                           	sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

			                        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"VideoDecoder[%d]: clockSync[%s] MASTER CLOCK",
	                                				gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr, gClockSync[clkSourceIndex].devName);
	                                }
                  		  	}
                           	else
                           	{
                           		gSHIMDecoderContext[cons_dev_no].bIsMasterClock = FALSE;
	                  		  	gClockSync[clkSourceIndex].bIsUsed = TRUE;
	                           	sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

	                          		CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"VideoDecoder[%d]: clockSync[%s]",
	                                				gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr, gClockSync[clkSourceIndex].devName);
                           	}
                  		  }
                           else
                           {
	                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"free clockSync not found");
                           }
#else
					 CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN cons_dev_no[%d] for Video clock source VideoDecoderNr[%d]\n",
						  cons_dev_no,gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

					 clkSourceIndex = (uint8_t)  gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
                            sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);
#endif

                            deviceName.name = clock_source_path;
                            deviceName.length = strlen(clock_source_path) + 1;
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                                "AttachDecoderDemux() Clock Sync source device is %s ", deviceName.name);

                            ConfigurePCRMode = FALSE;
                            if(OK == H2CAV_AttachClockSource(clkSourceIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER,ConfigurePCRMode,jittermode,UserJitter))
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                                   "AttachDecoderDemux() - H2CAV_AttachClockSource succeeded .. ");
                            }
                            else
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                   "AttachDecoderDemux() - ERROR !!! Failed to set CLOCK SYNC source .. ");
                            }
                        }
                        break;
                    case ESD_AUDIO:
                    case ESD_AUDIO_AC3:
                    case ESD_AUDIO_DOLBY_PLUS:
                    case ESD_AUDIO_MPEG4:
                    case ESD_AUDIO_MPEG4_HE_AAC:
                    case ESD_AUDIO_MPEG4_HE_AAC_V2:
                    case ESD_AUDIO_MPEG2_AAC:
                        if((pid_list_temp->type==ESD_AUDIO_AC3) ||(pid_list_temp->type==ESD_AUDIO_DOLBY_PLUS))
                        {
                            streamType=AC3_AUDIO_STREAM_TYPE;
                        }
                        else if(pid_list_temp->type==ESD_AUDIO_MPEG4)
                        {
                            streamType=MPEG4_AUDIO_STREAM_TYPE;
                        }
                        else
                        {
                            /* Middleware will give ESD_AUDIO for mpeg 2 or mpeg1 so better to apply this which
                                is completly valid from CDI*/
#if defined(PLATFORM_STBS_FLIP) || defined(ENABLE_VSTB_PROFILE)
                            streamType=MPEG2_13181_3_AUDIO;  /* With stream type DEMUX_STREAM_TYPE_UNDEFINED issues seen in FLIP & STBS. Need to REVISIT */
#else
                            streamType=DEMUX_STREAM_TYPE_UNDEFINED;
#endif
                        }
                        /*arunm: why is PES for audio and ES for video?*/
                        filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;

                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER;
			if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                  	{
                        	sprintf(consumer_device_path,"%s%d",AUDIO_DECODER_DEVICE_X, (int) gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
                        }
                        else
                        {
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Unable to configure the audio decoder");
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }


                              if(H2CAV_ConfigureDecoder(cons_dev_no,
                                                      pid_list_temp->type,
                                                      ts_mode,
                                                      pid_list_temp->es_pid) != OK)
                        {
                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Unable to configure the audio decoder");
                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                return NOT_OK;
                            }

                        if((prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
                            )
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemConfigComponent for xcon:%d ,SHIM_HDI2MS_AUDIO,COMPONENT_REMOVE",tschannel_xconn);
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                            if ((prod_dev_type == PDT_MEMORYFRONTEND )
					&& 	(PRODUCER_DEV_SUB_TYPE_NONTS == prod_sub_type
						|| PRODUCER_DEV_SUB_TYPE_NONTS_SECURE == prod_sub_type
						|| PRODUCER_DEV_SUB_TYPE_MSS_VOD == prod_sub_type))
                            {
                                retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                                        SHIM_HDI2MS_AUDIO,
                                                        SHIM_ConvertEncTypeESDTypetoSHIM(pid_list_temp->type),
                                                        COMPONENT_REMOVE);
                            }
                            else
#endif
                            {
                                retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                                    SHIM_HDI2MS_AUDIO,
                                                    SHIM_HDI2MS_ENCODING_AUDIO_ANY,
                                                    COMPONENT_REMOVE);
                            }
                            if(retval != OK)/* There is an error so we are aborting the configuration. */
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                    "HDI2MSItemConfigComponent failed for removing ESD_VIDEO");
                                 //arun: temporarily
                                //return retval;
                            }

                            /* abhiram: REDUCE_PLAYBACK_AUDIO_LANG_DELAY */
                            retval = dmx_get_audio_pid(tschannel, dmx_group_no, &audioPID_playback);

                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_get_audio_pid() FAILED");
                            }

                            if(xconnection_playback==tschannel_xconn)
                            {
                                if((audioPID_playback != -1) && (uint32_t)pid_list->es_pid != audioPID_playback && (pid_list->es_pid != ESD_CLEAR_PID))
                                {
                                    retval=playbackAudioPidChangeGetPosition(cons_dev_no,tschannel_xconn);
                                    if(retval != OK)
                                    {
                                        PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR," playbackAudioPidChangeGetPosition failed  \n");
                                    }
                                }
                                else
                                {
                                    PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_MSG,"First audio pid is set  audioPID_playback = %d  \n",audioPID_playback);
                                }
                            }
                            else
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_MSG," xconnection_playback   =%d  tschannel_xconnection=%d  \n",xconnection_playback,tschannel_xconn);
                            }

                            if (FALSE
#ifdef SHIM_IP_OTT_PLAYBACK
                            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR))
#endif /* SHIM_IP_OTT_PLAYBACK */
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
                            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR_VOD))
#endif /* SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_VOD))
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_MULTICAST
                            || ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_IP_UDP_MULTICAST */
                            )
                            {
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
                            }
                            else
                            {
                                /* Shall not override the clocksync source if video pid is already available */
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                            }
                        }
                        else
                        {
                            /* Its live scenario, so invalidate the clocksync source and
                            look for the presence of clock filter */
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
                        }

                        /* Check if the clock filter or video decoder is set as clock source. Incase none of them is available for the service,
                        set audio decoder as the clock source */

                        tpid_data = shim_vdmx[dmx_group_no].tpid_data;

                        retval = dmx_tschannel_find_consumer_type(tschannel,
                                                    SHIM_DMX_FILTER_CONSUMER_CLOCK,
                                                    &tpid_data,
                                                    &found);

                        if (retval == OK  && found == FALSE)
                        {
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                     "Audio: PCR pid is not present trying for video pid");
                        }
                        else
                        {
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER;
                        }

                        if (selected_clock_source != SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER)
                        {
                            /* If Clock filter is already available, skip finding the new clock sync source */

                            /* In the absence of PCR Pid for LIVE scenario find the
                            suitable alternative clock sync source */
                            if ((SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER == selected_clock_source) ||
                                ( SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER == preferred_clock_source) )
                            {
                                retval = dmx_tschannel_find_consumer_type(tschannel,
                                                            SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER,
                                                            &tpid_data,
                                                            &found);
                                if (retval == OK  && found == FALSE)
                                {
                                    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                             "Audio: Video pid is not present keeping audio as source");

                                    selected_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
                                }
                                else
                                {
                                    selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                                }
                            }
                            else
                            {
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
                            }
                        }

                        if (selected_clock_source == SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER)
                        {
                            /* Set clock sync's source to audio decoder in case of audio only services
                            (i.e Radio service without PCR) - as per CDI spec

                            OR

                            If the PCR pid is unavailable in LIVE for an Audio-Video Service and the
                            SHIM configuration prefers audio source
                            */

                            memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
                        	 SHIM_FIND_FREE_CLOCKSYNC_TO_SELECT_MASTER_CLOCK(clkSourceIndex, clkSourceIndexInMasterClock);
				  if (clkSourceIndex != 0xFF
              				&& clkSourceIndexInMasterClock != 0xFF)
				  {
				  	if(gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary == TRUE)
                     		{
		                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] isPrimary[%d]",
								gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock], gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary);

	                           		gSHIMDecoderContext[cons_dev_no].bIsMasterClock = TRUE;

						retval = MASTER_CLOCK_IOCTL (gMasterClock[0].fd, MASTER_CLOCK_SELECT_CLOCK,
	                    										&gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
	                 			if(retval < 0)
	                             	{
			                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"clkSourceIndex[%d]: clockSync[%s] MASTER CLOCK [%s]",
			                                             clkSourceIndex, gClockSync[clkSourceIndex].devName, gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
	                             	}
	                              	else
		                            {
			                  		gClockSync[clkSourceIndex].bIsUsed = TRUE;
                                    		if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                                                 {
								sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
								CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clock_source_path[%s] AudioDecoder[%d]: clockSync[%s] MASTER CLOCK",
										clock_source_path,
										gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,
										gClockSync[clkSourceIndex].devName);
							}
			                           else
			                           {
				                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"INVALID audio decoder");
			                           }
		                            }
                     		}
          				else
                  			{
		                           	gSHIMDecoderContext[cons_dev_no].bIsMasterClock = FALSE;
		                  		gClockSync[clkSourceIndex].bIsUsed = TRUE;
						if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
						{
							sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
							CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clock_source_path[%s] AudioDecoder[%d]: clockSync[%s] ",
												clock_source_path,
												gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,
												gClockSync[clkSourceIndex].devName);
						}
						else
						{
							CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"INVALID audio decoder");
						}
                  			}
              		}
                           else
                           {
	                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"free clockSync not found");
                           }
#else
				if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
				{
					clkSourceIndex = (uint8_t)  gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr;
					sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
					CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN clock_source_path[%s] cons_dev_no[%d] for audio clock source AudioDecoderNr[%d]\n",
						clock_source_path,
						cons_dev_no,
						gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
				}
				else
				{
					CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"INVALID audio decoder");
				}
#endif

                            deviceName.name = clock_source_path;
                            deviceName.length = strlen(clock_source_path) + 1;
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                         "Clock Sync source device is %s ", deviceName.name);

                             ConfigurePCRMode = FALSE;
                            if(OK == H2CAV_AttachClockSource(clkSourceIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER,ConfigurePCRMode,jittermode,UserJitter))
                            {
                                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                "H2CAV_AttachClockSource succeeded for audio decoder.. ");
                            }
                            else
                            {
                                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,
                                "ERROR !!! Failed to set Audio decoder as CLOCK SYNC source .. ");
                            }
                        }
                        break;
                    case ESD_TELETEXT:
                        streamType = MPEG_PRIVATE_STREAM_TYPE;
                        filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                        if ( pid_list->es_pid == ESD_CLEAR_PID )
                        {
                            gttxt_deviceno = SHIM_INVALID_TTXT_DEVICE_NO;
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "gttxt_deviceno set to %d", gttxt_deviceno);
                        }
                        else
                        {
                            gttxt_deviceno = vdemux_id;
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "gttxt_deviceno set to %d", gttxt_deviceno);
                        }

                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;
                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_MW_SHIM;
                        sprintf(consumer_device_path," ");
                        break;
                    case ESD_PCR:
                        filter_type = SHIM_DMX_FILTER_TYPE_CLOCK_FILTER;
                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_CLOCK;
                        sprintf(consumer_device_path," ");
                        break;
                    default:
                        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "ESDEC type is not valid %d", pid_list_temp->type);
                        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "returning NOT_OK");
                        return PARAMETER_ERROR;
                }

                    retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, filter_type, filter_cons_type, -1);
                    if(retval != OK)
                    {
                        DEMUX_DBG(FEATURE_DMX_TPID, DMX_WARN, "dmx_tpid_resource_deallocate() FAILED");
                    }
                /*SATS : if PID is ESD_CLEAR_PID or if the  video_filter_id is valid then close the ES filter and TPID
                      video_filter_id valid  case may not come if core properly clears the video PID using ESD_CLEAR_PID*/

                if(pid_list->es_pid== ESD_CLEAR_PID)
                {
                    pid_list_temp++;
                    DEMUX_DBG(FEATURE_DMX_TPID, DMX_MSG,"clear pid success pid_list_temp = 0x%x \n",pid_list_temp);
                    continue;
                }

                if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_CLOCK)
                {
                    if (IsPluggableTuner == FALSE )
                    {
                          retval = dmx_clock_filter_open_attach_clock(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
						  gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
						  gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
						  dmx_group_no,&clockfilter);
                          if(retval != OK)
                          {
                              DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_clock_filter_open_attach_clock() FAILED");
                              DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                              return NOT_OK;
                          }

                          retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, pid_list_temp->es_pid , SHIM_DMX_FILTER_TYPE_CLOCK_FILTER, clockfilter, NULL,0);
                          if(retval != OK)
                          {
                              DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_tpid_open_to_configure_and_attach_filter FAILED! close clock_filter:%d", clockfilter->filter_id);

                              if( (retval =  dmx_clock_filter_close(clockfilter) ) != OK)
                              {
                                  DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_close FAILED");
                              }
                              DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                              return NOT_OK;
                          }

                          do
                          {
                              retval = dmx_clock_filter_get_filter_id(clockfilter, &clock_filter_id);
                              if(retval != OK)
                              {
                                  DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_get_filter_id FAILED");
                                  break;
                              }

                              memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
                        SHIM_FIND_FREE_CLOCKSYNC_TO_SELECT_MASTER_CLOCK(clkSourceIndex, clkSourceIndexInMasterClock);
				  if (clkSourceIndex != 0xFF
              				&& clkSourceIndexInMasterClock != 0xFF)
				  {
				  	if(gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary == TRUE)
	                  		{
		                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] isPrimary[%d]",
								gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock], gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary);

		                       	gSHIMDecoderContext[cons_dev_no].bIsMasterClock = TRUE;

						retval = MASTER_CLOCK_IOCTL (gMasterClock[0].fd, MASTER_CLOCK_SELECT_CLOCK,
		                										&gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
		             			if(retval < 0)
		                         	{
			                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"clkSourceIndex[%d]: clockSync[%s] MASTER CLOCK [%s]",
			                                             clkSourceIndex, gClockSync[clkSourceIndex].devName, gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
		                         	}
		                          	else
		                          {
		                  		  	gClockSync[clkSourceIndex].bIsUsed = TRUE;
                              sprintf(clock_source_path, "%s%u%s%u", DEMUX_DEVICE_NAME, dmx_group_no, CLOCK_FILTER,clock_filter_id);

			                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] MASTER CLOCK", gClockSync[clkSourceIndex].devName);
		                          }
	                  		}
               			else
               			{
						gSHIMDecoderContext[cons_dev_no].bIsMasterClock = FALSE;
                  		  		gClockSync[clkSourceIndex].bIsUsed = TRUE;
                        			sprintf(clock_source_path, "%s%u%s%u", DEMUX_DEVICE_NAME, dmx_group_no, CLOCK_FILTER,clock_filter_id);

	                          		CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] ", gClockSync[clkSourceIndex].devName);
               			}
              		  }
	                       else
	                       {
	                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "free clockSync not found");
	                       }
#else
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
			CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN cons_dev_no[%d] for Demux clock source ClockSyncDeviceNr[%d]\n",
				   		cons_dev_no,gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr);

			clkSourceIndex = 	(uint8_t) gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr;
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
			CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN cons_dev_no[%d] for Demux clock source VideoDecoderNr[%d]\n",
				   		cons_dev_no,gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

			clkSourceIndex = 	(uint8_t) gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                     sprintf(clock_source_path, "%s%u%s%u", DEMUX_DEVICE_NAME, dmx_group_no, CLOCK_FILTER,clock_filter_id);
#endif

                              deviceName.name = clock_source_path;
                              deviceName.length = strlen(clock_source_path) + 1;
                              DEMUX_DBG(FEATURE_PVR_PLAYBACK,DMX_IMP_MSG,
                                                          "AttachDecoderDemux() Clock Sync source device is %s ", deviceName.name);
#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
                              SHIM_UpdateClockSyncParams(vdemux_id,clkSourceIndex);
#endif
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
                              if((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_IP_UDP_VOD))
                              {
                                  ConfigurePCRMode = FALSE;
                              }
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */
                              if(OK == H2CAV_AttachClockSource(clkSourceIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER,ConfigurePCRMode,jittermode,UserJitter))
                              {
                                  DEMUX_DBG(FEATURE_PVR_PLAYBACK,DMX_MSG,
                                      "AttachDecoderDemux() - H2CAV_AttachClockSource succeeded .. ");
                              }
                              else
                              {
                                  DEMUX_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR,
                                      "AttachDecoderDemux() - ERROR !!! Failed to set CLOCK SYNC source .. ");
                                  break;
                              }

                              retval = dmx_clock_filter_start(clockfilter);
                              if(retval != OK)
                              {
                                  DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_start FAILED");
                                  break;
                              }
                          }while(0);

                          if ( OK != retval )
                          {
                              DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"Calling resource dealloc Closing tpid filter and clock filter");

                              if ( (retval = dmx_tpid_resource_deallocate (dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_CLOCK_FILTER, filter_cons_type, -1 ) ) != OK )
                              {
                                  DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR,"dmx_tpid_resource_deallocate failed ");
                              }
                              DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                              return NOT_OK;
                          }
                     } /* ( IsPluggableTuner == FALSE ) */
            	} /* SHIM_DMX_FILTER_CONSUMER_CLOCK */
            else
            {
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
		if (prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
            && prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
			&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                {
                    if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM)
                    {
                        tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
                        retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_MW_CORE, -1,&tpidfilter);
                        if(retval != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG, "CORE is not consumer yet FAILED");
                        }
                        if(tpidfilter)
                        {
                            int tpid_pid;

                            retval = dmx_tpid_get_pid(tpidfilter, &tpid_pid);
                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "tpid not set for the tpidfilter error");

                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                return NOT_OK;
                            }

                            if(tpid_pid == pid_list_temp->es_pid)
                            {
                                retval = dmx_tpid_get_opened_es_filter(tpidfilter,&es_filter);
                                if(retval != OK)
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");

                                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                    return NOT_OK;
                                }
                            }
                            else
                            {
                                tpidfilter = NULL;
                            }
                        }

                    }
                    retval = dmx_es_filter_open(dmx_group_no, &es_filter, filter_cons_type);
                    if(retval != OK)
                    {
                        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_open() FAILED");
                        return NOT_OK;
                    }
                    if(tpidfilter == NULL)
                    {
                        if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM)
                        {
                            retval = dmx_es_filter_set_bufSize(es_filter, bufsize);
                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_setBufSize() FAILED");
                                /*Since this condition is entered only on new section filter open passed -1*/
                                if ((retval =  dmx_es_filter_close(es_filter, -1)) != OK )
                                {
                                   DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_close() FAILED");
                                }
                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                return NOT_OK;
                            }
                        }
                        retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, pid_list_temp->es_pid, SHIM_DMX_FILTER_TYPE_ES_FILTER, es_filter, NULL,0);
                        if(retval != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_open_to_configure_and_attach_filter FAILED");
                            if( (retval = dmx_es_filter_close(es_filter, filter_cons_type)) != OK  )
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_close FAILED");
                            }

                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }

                        retval = dmx_es_filter_set_filter(es_filter, streamType, filterMode, consumer_device_path);
                        if(retval != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_set_filter FAILED");

                            if ((retval =  dmx_tpid_resource_deallocate (dmx_group_no, tschannel_no, filter_type, filter_cons_type, -1 )) != OK )
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_resource_deallocate FAILED");
                            }

                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }

                    }

                    if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM )
                    {
                        SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS  cons_run_status;

                        retval = dmx_es_filter_get_consumers_run_status(es_filter, &cons_run_status);
                        if ( OK != retval )
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tschannel_get_esfilter_from_filterId FAILED");
                        }

                        retval = dmx_es_filter_start_stop_filter(es_filter, 1);
                        if(retval != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_start_stop_filter FAILED");
                            if ( (retval = dmx_es_filter_close(es_filter, SHIM_DMX_FILTER_CONSUMER_MW_SHIM )) != OK )
                            {
                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "dmx_es_filter_close failed");
                            }

                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }
                        else
                        {
                            cons_run_status |= SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING;
                            dmx_es_filter_set_consumers_run_status(es_filter  ,cons_run_status);
                        }
                        shim_dmx_write_pes_fifo();
                   }
                }
            }

            switch(pid_list_temp->type)
            {
                case ESD_VIDEO:
                case ESD_VIDEO_HD:
                case ESD_VIDEO_MPEG4:
                case ESD_VIDEO_MPEG4_HD:
                 case ESD_VIDEO_MPEG4_P2:
                 case ESD_VIDEO_MPEG1:
		 case ESD_VIDEO_HEVC:
                 /*Private ESD types*/
                 case ESD_VIDEO_VC1:
                 case ESD_VIDEO_SO_SPARK:
                 case ESD_VIDEO_ON2_VP6:
                 case ESD_VIDEO_YUV422:
                 case ESD_VIDEO_YUV420:
                    if((prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
                                     )
                    {
                        retval = HDI2MSSetPids(tschannel_xconn,SHIM_HDI2MS_VIDEO,(uint32_t)pid_list_temp->es_pid);
                        if(retval != OK)
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                "HDI2MSSetPids() - status = %d", retval);
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                                "HDI2MSSetPids() ");
                        }
                        PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemConfigComponent for xcon:%d ,SHIM_HDI2MS_VIDEO,COMPONENT_ADD",tschannel_xconn);
                        retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                        SHIM_HDI2MS_VIDEO,
                                        (((ESD_VIDEO == pid_list_temp->type) || ESD_VIDEO_HD == pid_list_temp->type) ?
                                        SHIM_HDI2MS_ENCODING_VIDEO_MPEG2 : ((ESD_VIDEO_HEVC == pid_list_temp->type) ? SHIM_HDI2MS_ENCODING_VIDEO_HEVC : SHIM_HDI2MS_ENCODING_VIDEO_MPEG4)),
                                        COMPONENT_ADD);

                        if(retval != OK)
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                "HDI2MS_ItemConfigComponent(VIDEO) - status = %d", retval);
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH, "HDI2MS_ItemConfigComponent(VIDEO) ");
                        }
                    }
                    break;

                    /*Private Audio stream types*/
                 case ESD_AUDIO_DTS:
                 case ESD_AUDIO_DOLBY_TRUE_HD:
                 case ESD_AUDIO_WMA9:
                 case ESD_AUDIO_WMA_PRO:
                 case ESD_AUDIO_FLAC:
                 case ESD_AUDIO_VORBIS:
                /*Standard audio stream type*/
                case ESD_AUDIO:
                case ESD_AUDIO_AC3:
                case ESD_AUDIO_DOLBY_PLUS:
                case ESD_AUDIO_MPEG4:
                case ESD_AUDIO_MPEG4_HE_AAC:
                case ESD_AUDIO_MPEG4_HE_AAC_V2:
                case ESD_AUDIO_MPEG2_AAC:
			{
				uint8_t devNo = 0xFF;
                    demux_elementry_filter.streamType = streamType;
                    demux_elementry_filter.filterMode = filterMode;
                    demux_elementry_filter.outputDevice.length = strlen(consumer_device_path);
                    demux_elementry_filter.outputDevice.name = consumer_device_path;

				if(gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
				{
					devNo = gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr;

					gAudioDecoder[devNo].xconnection = tschannel_xconn;

					DEMUX_DBG(FEATURE_DMX_TPID,SHIM_LOG_DEBUG_HIGH, "audio xconn[%d] devNo[%d] logical-cons_dev_no[%d]\n",
						tschannel_xconn,devNo, cons_dev_no);
				}
				else
				{
					DEMUX_DBG(FEATURE_DMX_TPID,SHIM_LOG_ERROR, "devNo[%d] cons_dev_no[%d]\n",devNo, cons_dev_no);
				}

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                    if (prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
                        && prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
                        && prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                    {
		                if( devNo == 0xFF ||OK!=SHIMSaveAudioESfilterConfig(devNo,es_filter->fd,demux_elementry_filter))
                        {
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "SHIMSaveAudioESfilterConfig failed");
                        }
                    }
                    if((prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			|| ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
                        )
                    {
                        retval = HDI2MSSetPids(tschannel_xconn,SHIM_HDI2MS_AUDIO,(uint32_t)pid_list_temp->es_pid);
                        if(retval != OK)
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "HDI2MSSetPids() - status = %d", retval);
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH, "HDI2MSSetPids() ");
                        }
                        PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemConfigComponent for xcon:%d ,SHIM_HDI2MS_AUDIO,COMPONENT_ADD",tschannel_xconn);

        #ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                        if ((prod_dev_type == PDT_MEMORYFRONTEND )
					&& (PRODUCER_DEV_SUB_TYPE_NONTS == prod_sub_type
					    || PRODUCER_DEV_SUB_TYPE_NONTS_SECURE== prod_sub_type
						|| PRODUCER_DEV_SUB_TYPE_MSS_VOD == prod_sub_type))
                        {
                            retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                                                SHIM_HDI2MS_AUDIO,
                                                                SHIM_ConvertEncTypeESDTypetoSHIM(pid_list_temp->type),
                                                                COMPONENT_ADD);
                        }
                        else
        #endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                        {
                            retval = HDI2MSItemConfigComponent(tschannel_xconn,
                                                                SHIM_HDI2MS_AUDIO,
                                                                SHIM_HDI2MS_ENCODING_AUDIO_ANY,
                                                                COMPONENT_ADD);
                        }

                        if(retval != OK)
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                "HDI2MS_ItemConfigComponent(VIDEO) - status = %d", retval);
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH, "HDI2MS_ItemConfigComponent(VIDEO) ");
                        }

                        if(xconnection_playback==tschannel_xconn)
                        {
                            if((audioPID_playback != -1) &&(uint32_t)pid_list->es_pid != audioPID_playback)
                            {
                                /*change in audio language during playback*/
	                                retval= playbackAudioPidChangeSetPosition(cons_dev_no, tschannel_xconn);
                                if(retval != OK)
                                {
                                    PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR," playbackAudioPidChangeSetPosition failed ");
                                }
                            }
                            else
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_WARN,"First audio pid is set  audioPID_playback = %d ",audioPID_playback);
                            }
                        }
                        else
                        {
                            PVR_DBG(FEATURE_PVR_PLAYBACK,DMX_ERR,"xconnection_playback = %d  tschannel_xconnection = %d ",xconnection_playback,tschannel_xconn);
                        }
                    }
	                } /* case ESD_AUDIO_x */
                }
                pid_list_temp++;
        	}  /* while(pid_list_temp < (pid_list + no_components)) */
        }
            break;
        case CDT_FILE:
#ifdef PVR_SUPPORTED
            if((retval = shim_set_remux_tpidfilter(vdemux_id,tschannel_xconn, no_components, pid_list)) != OK)
            {
                REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetConsumerPidXt(): setRemuxTpidFilter () failed for demux =%d",(int)vdemux_id);
            }
#else
            DEMUX_DBG(FEATURE_DMX_TPID,SHIM_LOG_ERROR,"Remux device is not supported ");
#endif
            break;
        default:
            break;
    }

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "All success, returning OK");

    return OK;
}
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
HDI_STATUS HDISetConsumerPidsUsbCamXt(DEVICE_NO vdemux_id, UBYTE no_components, ESDESC *pid_list, USB_CAM_OPTION_TYPE type)
{
    int                 tschannel_no = 0, dmx_group_no = 0, retval, clock_filter_id,audioPID_playback =-1;
    SHIM_DMX_TSCHANNEL                *tschannel = NULL;
    SHIM_DMX_TPID_FILTER                *tpidfilter=NULL;
    SHIM_DMX_TPID_FILTER                *tpid_data = NULL;
    SHIM_DMX_ESFILTER                      *es_filter=NULL;
    SHIM_DMX_CLOCK_FILTER             *clockfilter=NULL;
    ESDESC              *pid_list_temp = NULL;
    CONSUMER_DEV_TYPE   cons_type;
    int t_cons_type = 0;
    PRODUCER_DEV_TYPE   prod_type;
    SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type=0;
    SHIM_DMX_FILTER_TYPE         filter_type=0;
    int                 streamType=0, filterMode=0, prod_dev_no, cons_dev_no, tschannel_xconn, ts_mode;
    size_t              bufsize=MAX_PES_BUFFER_SIZE;
    char consumer_device_path[NDS_MAX_DEV_LENGTH];
    UBYTE temp_components = no_components;
    ESDESC *temp_pid_list;
    DemuxElementaryfilter demux_elementry_filter;
    int                     found = TRUE;
    BOOLEAN ConfigurePCRMode = TRUE,UserJitter = FALSE;
    uint32_t jittermode = CLOCK_SYNC_PCRMODE_INVALID;
    int type_device_num = -1,IsPluggableTuner = FALSE;
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

   SHIM_CLOCKSYNC_SOURCE selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
   SHIM_CLOCKSYNC_SOURCE preferred_clock_source;

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_ENTRY, "DEVICE_CHIAIN :"
                      "vdemux_id     = %d\n"
                      "no_components = %d\n"
                      "type          = %d\n"
                      "pid           = %d",
                      vdemux_id, no_components, pid_list->type, pid_list->es_pid);

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);
    VALIDATE_PARAM(pid_list);

    do
    {
        retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
            break;
        }
        retval = dmx_tschannel_get_prod_type_prod_no(tschannel, &prod_type, &prod_dev_no);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_prod_type_prod_no() FAILED");
            break;
        }
        retval = dmx_tschannel_get_cons_type_cons_no(tschannel,&cons_type, &cons_dev_no);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_cons_type_cons_no() FAILED");
            break;
        }

        t_cons_type = cons_type;

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "HDISetConsumerPidsUsbCamXt: audioDecoderNr[%d] videoDecoderNr[%d]\n",
            gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,
            gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

        retval = dmx_tschannel_get_xconn(tschannel, &tschannel_xconn);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_cons_type() FAILED");
            break;
        }
        retval = dmx_tschannel_get_ts_mode(tschannel, &ts_mode);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_ts_mode() FAILED");
            break;
        }
    }while(0);

    if ( OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
        return retval;
    }

#ifdef SHIM_ENABLE_USB_CAM_AUDIO_MASTER
    preferred_clock_source =  SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
#else
    preferred_clock_source =  SHIM_GetPreferredClockSyncSource(gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr);
#endif

#if (defined(IP_FRONTEND_SUPPORTED)  || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    retval =  COREGetProducerDevInfo(
                        tschannel_xconn,
                        &prod_dev_type,
                        &prod_sub_type);

    if (OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR," COREGetProducerDevInfo failed xconnection %d",tschannel_xconn);
    }
#endif/* IP_FRONTEND_SUPPORTED || SHIM_MEMORY_FRONDEND_SUPPORTED */

   type_device_num = SHIM_GetTypeMapIndex(prod_type, prod_dev_no);

   if ( -1 != type_device_num )
   {
      if ( TRUE == SHIM_IsPluggableTunerDevice(type_device_num))
      {
         IsPluggableTuner = TRUE;
      }
   }

   if ( (prod_type ==  PDT_MEMORYFRONTEND)
   || (prod_type ==  PDT_IPFRONTEND)
   || (IsPluggableTuner == TRUE ))
   {
      jittermode = CLOCK_SYNC_PCRMODE_HIGH_JITTER;
   }
   else
   {
      jittermode = CLOCK_SYNC_PCRMODE_BROADCAST_JITTER;
   }

    temp_pid_list = pid_list;
    while(temp_components--)
    {
        if(temp_pid_list->es_pid == ESD_CLEAR_PID)
        {
            DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG,"HDISetConsumerPIDsXt  ESD_CLEAR_PID request from core for PID Type = 0x%x \n",temp_pid_list->type);
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR,"XCon: %d, pid = 0x%x, pid_type = 0x%x\n",tschannel_xconn, temp_pid_list->es_pid,temp_pid_list->type);
        }

        if(temp_pid_list->type == ESD_VIDEO_MPEG4_HD)
        {
            temp_pid_list->type = ESD_VIDEO_MPEG4;
        }
        temp_pid_list++;
    }

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    switch(type)
    {
        case USB_CAM_PLAY:
        {
            char                    clock_source_path[NDS_MAX_DEV_LENGTH];
            DeviceName              deviceName;
            uint8_t clkSourceIndex = 0xFF;
#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
            uint8_t clkSourceIndexInMasterClock = 0xFF;
#endif
            pid_list_temp = pid_list;
            while(pid_list_temp < (pid_list + no_components))
            {
                switch(pid_list_temp->type)
                {
                    case ESD_VIDEO:
                    case ESD_VIDEO_HD:
                           streamType = MPEG2_13181_1;
                    case ESD_VIDEO_MPEG4:
                    case ESD_VIDEO_MPEG4_HD:
                        if(pid_list_temp->type == ESD_VIDEO_MPEG4 || pid_list_temp->type == ESD_VIDEO_MPEG4_HD)
                        {
                            streamType = MPEG4_13181_1;
                        }
                    case ESD_VIDEO_HEVC:
                        streamType = MPEGH_23008_2;
                        filterMode = DEMUX_ELEMENTARYFILTER_MODE_ES;
                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;
                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER;

                        DEMUX_DBG(FEATURE_DMX_TPID,DMX_IMP_MSG, "filter_cons_type:[Video] %d\n", filter_cons_type);

                        sprintf(consumer_device_path,"%s%d",VIDEO_DECODER_DEVICE_X, (int) gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);
                        if(H2CAV_ConfigureDecoder(cons_dev_no, /* logical decoder */
                                                      pid_list_temp->type,
                                                      ts_mode,
                                                      pid_list_temp->es_pid) != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Unable to configure the video decoder");
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }
#ifndef SHIM_ENABLE_USB_CAM_AUDIO_MASTER
                        selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;

                        tpid_data = shim_vdmx[dmx_group_no].tpid_data;

                        retval = dmx_tschannel_find_consumer_type(tschannel,
                                                            SHIM_DMX_FILTER_CONSUMER_CLOCK,
                                                            &tpid_data,
                                                            &found);

                        if (retval == OK  && found == FALSE)
                        {
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                             "Video: PCR pid is not present keeping video as source");
                        }
                        else
                        {
                            /* Clock filter is always the prefered clocksync source
                            subject to availability */
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                             "Video: PCR pid is present keeping clock as source");
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER;
                        }

                        /* Set Video decoder as clock sync source if its selected */
                        if ( selected_clock_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER )
                        {
                            memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
                            SHIM_FIND_FREE_CLOCKSYNC_TO_SELECT_MASTER_CLOCK(clkSourceIndex, clkSourceIndexInMasterClock);
                            if (clkSourceIndex != 0xFF
                                && clkSourceIndexInMasterClock != 0xFF)
                            {
                                if (gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary == TRUE)
                                {
                                    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] isPrimary[%d]",
                                    gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock], gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary);

                                    gSHIMDecoderContext[cons_dev_no].bIsMasterClock = TRUE;

                                    retval = MASTER_CLOCK_IOCTL (gMasterClock[0].fd, MASTER_CLOCK_SELECT_CLOCK,
                                    &gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
                                    if(retval < 0)
                                    {
                                        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"clkSourceIndex[%d]: clockSync[%s] MASTER CLOCK [%s]",
                                        clkSourceIndex, gClockSync[clkSourceIndex].devName, gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
                                    }
                                    else
                                    {
                                        gClockSync[clkSourceIndex].bIsUsed = TRUE;
                                        sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

                                        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"VideoDecoder[%d]: clockSync[%s] MASTER CLOCK",
                                        gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr, gClockSync[clkSourceIndex].devName);
                                    }
                                }
                                else
                                {
                                gSHIMDecoderContext[cons_dev_no].bIsMasterClock = FALSE;
                                gClockSync[clkSourceIndex].bIsUsed = TRUE;
                                sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

                                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"VideoDecoder[%d]: clockSync[%s]",
                                gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr, gClockSync[clkSourceIndex].devName);
                                }
                            }
                           else
                           {
                                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"free clockSync not found");
                           }
#else
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN cons_dev_no[%d] for Video clock source VideoDecoderNr[%d]\n",
                                cons_dev_no,gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

                            clkSourceIndex = (uint8_t)  gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
                            sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);
#endif
                            deviceName.name = clock_source_path;
                            deviceName.length = strlen(clock_source_path) + 1;
                            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                                "AttachDecoderDemux() Clock Sync source device is %s ", deviceName.name);

                            ConfigurePCRMode = FALSE;
                            if(OK == H2CAV_AttachClockSource(clkSourceIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER,ConfigurePCRMode,jittermode,UserJitter))
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                                   "AttachDecoderDemux() - H2CAV_AttachClockSource succeeded .. ");
                            }
                            else
                            {
                                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                                   "AttachDecoderDemux() - ERROR !!! Failed to set CLOCK SYNC source .. ");
                            }
                        }
#endif //SHIM_ENABLE_USB_CAM_AUDIO_MASTER
                        break;
                    case ESD_AUDIO:
                    case ESD_AUDIO_AC3:
                    case ESD_AUDIO_DOLBY_PLUS:
                    case ESD_AUDIO_MPEG4:
                    case ESD_AUDIO_MPEG4_HE_AAC:
                    case ESD_AUDIO_MPEG4_HE_AAC_V2:
                    case ESD_AUDIO_MPEG2_AAC:
                        if((pid_list_temp->type==ESD_AUDIO_AC3) ||(pid_list_temp->type==ESD_AUDIO_DOLBY_PLUS))
                        {
                            streamType=AC3_AUDIO_STREAM_TYPE;
                        }
                        else if(pid_list_temp->type==ESD_AUDIO_MPEG4)
                        {
                            streamType=MPEG4_AUDIO_STREAM_TYPE;
                        }
                        else
                        {
                            /* Middleware will give ESD_AUDIO for mpeg 2 or mpeg1 so better to apply this which
                                is completly valid from CDI*/
#if defined(PLATFORM_STBS_FLIP) || defined(ENABLE_VSTB_PROFILE)
                            streamType=MPEG2_13181_3_AUDIO;  /* With stream type DEMUX_STREAM_TYPE_UNDEFINED issues seen in FLIP & STBS. Need to REVISIT */
#else
                            streamType=DEMUX_STREAM_TYPE_UNDEFINED;
#endif
                        }
                        /*arunm: why is PES for audio and ES for video?*/
                        filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;

                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER;
                        if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                        {
                            sprintf(consumer_device_path,"%s%d",AUDIO_DECODER_DEVICE_X, (int) gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
                        }
                        else
                        {
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Unable to configure the audio decoder");
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }


                        if(H2CAV_ConfigureDecoder(cons_dev_no,
                                              pid_list_temp->type,
                                              ts_mode,
                                              pid_list_temp->es_pid) != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Unable to configure the audio decoder");
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                            return NOT_OK;
                        }
#ifndef SHIM_ENABLE_USB_CAM_AUDIO_MASTER
                        selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
#endif

                        /* Check if the clock filter or video decoder is set as clock source. Incase none of them is available for the service,
                        set audio decoder as the clock source */

                        tpid_data = shim_vdmx[dmx_group_no].tpid_data;

                        retval = dmx_tschannel_find_consumer_type(tschannel,
                                                    SHIM_DMX_FILTER_CONSUMER_CLOCK,
                                                    &tpid_data,
                                                    &found);
                        if (retval == OK  && found == FALSE)
                        {
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                     "Audio: PCR pid is not present trying for video pid");
                        }
                        else
                        {
                            selected_clock_source = SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER;
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                 "Audio: PCR pid is present trying for clock source");
                        }

                        if (selected_clock_source != SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER)
                        {
                            /* If Clock filter is already available, skip finding the new clock sync source */

                            /* In the absence of PCR Pid for LIVE scenario find the
                            suitable alternative clock sync source */
                            if ((SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER == selected_clock_source) ||
                                ( SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER == preferred_clock_source) )
                            {
                                retval = dmx_tschannel_find_consumer_type(tschannel,
                                                            SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER,
                                                            &tpid_data,
                                                            &found);
                                if (retval == OK  && found == FALSE)
                                {
                                    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                             "Audio: Video pid is not present keeping audio as source");
                                    selected_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
                                }
                                else
                                {
                                    selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
                                    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                             "Audio: Video pid is present keeping video as source");
                                }
                            }
                            else
                            {
                                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                            "Audio: preferred clock source is Audio so keeping audio as source");
                                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
                            }
                        }

                        if (selected_clock_source == SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER)
                        {
                            /* Set clock sync's source to audio decoder in case of audio only services
                            (i.e Radio service without PCR) - as per CDI spec

                            OR

                            If the PCR pid is unavailable in LIVE for an Audio-Video Service and the
                            SHIM configuration prefers audio source
                            */

                            memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
                            SHIM_FIND_FREE_CLOCKSYNC_TO_SELECT_MASTER_CLOCK(clkSourceIndex, clkSourceIndexInMasterClock);
                            if (clkSourceIndex != 0xFF
                                        && clkSourceIndexInMasterClock != 0xFF)
                            {
                                if(gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary == TRUE)
                                {
                                    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clockSync[%s] isPrimary[%d]",
                                    gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock], gSHIMDecoderContext[cons_dev_no].decoderContext.isPrimary);

                                    gSHIMDecoderContext[cons_dev_no].bIsMasterClock = TRUE;

                                    retval = MASTER_CLOCK_IOCTL (gMasterClock[0].fd, MASTER_CLOCK_SELECT_CLOCK,
                                            &gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
                                    if(retval < 0)
                                    {
                                        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"clkSourceIndex[%d]: clockSync[%s] MASTER CLOCK [%s]",
                                                 clkSourceIndex, gClockSync[clkSourceIndex].devName, gMasterClock[0].clockSyncDeviceName[clkSourceIndexInMasterClock]);
                                    }
                                    else
                                    {
                                        gClockSync[clkSourceIndex].bIsUsed = TRUE;
                                        if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                                        {
                                            sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
                                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clock_source_path[%s] AudioDecoder[%d]: clockSync[%s] MASTER CLOCK",
                                            clock_source_path,
                                            gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,
                                            gClockSync[clkSourceIndex].devName);
                                        }
                                        else
                                        {
                                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"INVALID audio decoder");
                                        }
                                    }
                                }
                                else
                                {
                                    gSHIMDecoderContext[cons_dev_no].bIsMasterClock = FALSE;
                                    gClockSync[clkSourceIndex].bIsUsed = TRUE;
                                    if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                                    {
                                        sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
                                        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"clock_source_path[%s] AudioDecoder[%d]: clockSync[%s] ",
                                                        clock_source_path,
                                        gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr,
                                        gClockSync[clkSourceIndex].devName);
                                    }
                                    else
                                    {
                                        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"INVALID audio decoder");
                                    }
                                }
                            }
                           else
                           {
	                          CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"free clockSync not found");
                           }
#else
                        if (gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                        {
                            clkSourceIndex = (uint8_t)  gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr;
                            sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN clock_source_path[%s] cons_dev_no[%d] for audio clock source AudioDecoderNr[%d]\n",
                                                clock_source_path,
                                                cons_dev_no,
                                                gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr);
                        }
                        else
                        {
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"INVALID audio decoder");
                        }
#endif
                            deviceName.name = clock_source_path;
                            deviceName.length = strlen(clock_source_path) + 1;
                            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                         "Clock Sync source device is %s ", deviceName.name);

                             ConfigurePCRMode = FALSE;
                            if(OK == H2CAV_AttachClockSource(clkSourceIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER,ConfigurePCRMode,jittermode,UserJitter))
                            {
                                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                                "H2CAV_AttachClockSource succeeded for audio decoder.. ");
                            }
                            else
                            {
                                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,
                                "ERROR !!! Failed to set Audio decoder as CLOCK SYNC source .. ");
                            }
                        }
                        break;
                    case ESD_TELETEXT:
                        streamType = MPEG_PRIVATE_STREAM_TYPE;
                        filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
                        if ( pid_list->es_pid == ESD_CLEAR_PID )
                        {
                            gttxt_deviceno = SHIM_INVALID_TTXT_DEVICE_NO;
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "gttxt_deviceno set to %d", gttxt_deviceno);
                        }
                        else
                        {
                            gttxt_deviceno = vdemux_id;
                            DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "gttxt_deviceno set to %d", gttxt_deviceno);
                        }

                        filter_type = SHIM_DMX_FILTER_TYPE_ES_FILTER;
                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_MW_SHIM;
                        sprintf(consumer_device_path," ");
                        break;
                    case ESD_PCR:
                        filter_type = SHIM_DMX_FILTER_TYPE_CLOCK_FILTER;
                        filter_cons_type = SHIM_DMX_FILTER_CONSUMER_CLOCK;
                        sprintf(consumer_device_path," ");
                        break;
                    default:
                        DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "ESDEC type is not valid %d", pid_list_temp->type);
                        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "returning NOT_OK");
                        return PARAMETER_ERROR;
                }

                retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, filter_type, filter_cons_type, -1);
                if(retval != OK)
                {
                    DEMUX_DBG(FEATURE_DMX_TPID, DMX_WARN, "dmx_tpid_resource_deallocate() FAILED");
                }
                /*SATS : if PID is ESD_CLEAR_PID or if the  video_filter_id is valid then close the ES filter and TPID
                      video_filter_id valid  case may not come if core properly clears the video PID using ESD_CLEAR_PID*/

                if(pid_list->es_pid== ESD_CLEAR_PID)
                {
                    pid_list_temp++;
                    DEMUX_DBG(FEATURE_DMX_TPID, DMX_MSG,"clear pid success pid_list_temp = 0x%x \n",pid_list_temp);
                    continue;
                }

                if((filter_cons_type == SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER)
                    ||(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER)
                    )
                {
                    if (IsPluggableTuner == FALSE )
                    {
                          retval = dmx_es_filter_open(dmx_group_no, &es_filter, filter_cons_type);
                          if(retval != OK)
                          {
                              DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_open() FAILED");
                              return NOT_OK;
                          }
                          
                          if (es_filter->mw_info)
                          {
                              /* Set vdemux_id in esfilter mw_info. pes_data_filter_id and filter_qualifier
                                 are unused in this usecase so we set them to -1 */
                              if (OK != dmx_es_filter_set_filterId_filterQualifier_vdemuxNo(es_filter, -1, -1,
                                                                                            vdemux_id))
                              {
                                  DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,
                                            "dmx_es_filter_set_filterId_filterQualifier_vdemuxNo() FAILED");
                                  return NOT_OK;
                              }
                            }

                          retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, pid_list_temp->es_pid, SHIM_DMX_FILTER_TYPE_ES_FILTER, es_filter, NULL,tschannel_xconn);
                          if(retval != OK)
                          {
                                  DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_open_to_configure_and_attach_filter FAILED");
                              if( (retval = dmx_es_filter_close(es_filter, filter_cons_type)) != OK  )
                              {
                                  DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_close FAILED");
                              }

                              DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                              return NOT_OK;
                          }

                          retval = dmx_es_filter_set_filter(es_filter, streamType, filterMode, consumer_device_path);
                          if(retval != OK)
                          {
                              DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_set_filter FAILED");

                              if ((retval =  dmx_tpid_resource_deallocate (dmx_group_no, tschannel_no, filter_type, filter_cons_type, -1 )) != OK )
                              {
                                  DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_resource_deallocate FAILED");
                              }
                              DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                              return NOT_OK;
                          }

                     } /* ( IsPluggableTuner == FALSE ) */
                } /* SHIM_DMX_FILTER_CONSUMER_CLOCK */
                else
                {
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                    if (prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
                    && prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
                    && prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                    {
                        if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM)
                        {
                            tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
                            retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_MW_CORE, -1,&tpidfilter);
                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG, "CORE is not consumer yet FAILED");
                            }
                            if(tpidfilter)
                            {
                                int tpid_pid;

                                retval = dmx_tpid_get_pid(tpidfilter, &tpid_pid);
                                if(retval != OK)
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "tpid not set for the tpidfilter error");

                                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                    return NOT_OK;
                                }

                                if(tpid_pid == pid_list_temp->es_pid)
                                {
                                    retval = dmx_tpid_get_opened_es_filter(tpidfilter,&es_filter);
                                    if(retval != OK)
                                    {
                                        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");

                                        DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                        return NOT_OK;
                                    }
                                }
                                else
                                {
                                    tpidfilter = NULL;
                                }
                            }

                        }
                        retval = dmx_es_filter_open(dmx_group_no, &es_filter, filter_cons_type);
                        if(retval != OK)
                        {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_open() FAILED");
                            return NOT_OK;
                        }
                        if(tpidfilter == NULL)
                        {
                            if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM)
                            {
                                retval = dmx_es_filter_set_bufSize(es_filter, bufsize);
                                if(retval != OK)
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_setBufSize() FAILED");
                                    /*Since this condition is entered only on new section filter open passed -1*/
                                    if ((retval =  dmx_es_filter_close(es_filter, -1)) != OK )
                                    {
                                       DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_close() FAILED");
                                    }
                                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                    return NOT_OK;
                                }
                            }
                            retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, pid_list_temp->es_pid, SHIM_DMX_FILTER_TYPE_ES_FILTER, es_filter, NULL,0);
                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_open_to_configure_and_attach_filter FAILED");
                                if( (retval = dmx_es_filter_close(es_filter, filter_cons_type)) != OK  )
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_close FAILED");
                                }

                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                return NOT_OK;
                            }

                            retval = dmx_es_filter_set_filter(es_filter, streamType, filterMode, consumer_device_path);
                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_set_filter FAILED");

                                if ((retval =  dmx_tpid_resource_deallocate (dmx_group_no, tschannel_no, filter_type, filter_cons_type, -1 )) != OK )
                                {
                                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_resource_deallocate FAILED");
                                }

                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                return NOT_OK;
                            }

                        }

                        if(filter_cons_type == SHIM_DMX_FILTER_CONSUMER_MW_SHIM )
                        {
                            SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS  cons_run_status;

                            retval = dmx_es_filter_get_consumers_run_status(es_filter, &cons_run_status);
                            if ( OK != retval )
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tschannel_get_esfilter_from_filterId FAILED");
                            }

                            retval = dmx_es_filter_start_stop_filter(es_filter, 1);
                            if(retval != OK)
                            {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_start_stop_filter FAILED");
                                if ( (retval = dmx_es_filter_close(es_filter, SHIM_DMX_FILTER_CONSUMER_MW_SHIM )) != OK )
                                {
                                    DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "dmx_es_filter_close failed");
                                }

                                DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "Returning NOT_OK");
                                return NOT_OK;
                            }
                            else
                            {
                                cons_run_status |= SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING;
                                dmx_es_filter_set_consumers_run_status(es_filter  ,cons_run_status);
                            }
                            shim_dmx_write_pes_fifo();
                       }
                    }
                }

                switch(pid_list_temp->type)
                {
                    case ESD_VIDEO:
                    case ESD_VIDEO_HD:
                    case ESD_VIDEO_MPEG4:
                    case ESD_VIDEO_MPEG4_HD:
                    case ESD_VIDEO_MPEG4_P2:
                    case ESD_VIDEO_MPEG1:
                    case ESD_VIDEO_HEVC:
                    /*Private ESD types*/
                    case ESD_VIDEO_VC1:
                    case ESD_VIDEO_SO_SPARK:
                    case ESD_VIDEO_ON2_VP6:
                    case ESD_VIDEO_YUV422:
                    case ESD_VIDEO_YUV420:
                        break;

                    /*Private Audio stream types*/
                    case ESD_AUDIO_DTS:
                    case ESD_AUDIO_DOLBY_TRUE_HD:
                    case ESD_AUDIO_WMA9:
                    case ESD_AUDIO_WMA_PRO:
                    case ESD_AUDIO_FLAC:
                    case ESD_AUDIO_VORBIS:
                    /*Standard audio stream type*/
                    case ESD_AUDIO:
                    case ESD_AUDIO_AC3:
                    case ESD_AUDIO_DOLBY_PLUS:
                    case ESD_AUDIO_MPEG4:
                    case ESD_AUDIO_MPEG4_HE_AAC:
                    case ESD_AUDIO_MPEG4_HE_AAC_V2:
                    case ESD_AUDIO_MPEG2_AAC:
                    {
                        uint8_t devNo = 0xFF;
                        demux_elementry_filter.streamType = streamType;
                        demux_elementry_filter.filterMode = filterMode;
                        demux_elementry_filter.outputDevice.length = strlen(consumer_device_path);
                        demux_elementry_filter.outputDevice.name = consumer_device_path;

                        if(gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr != SHIM_DECODER_INVALID)
                        {
                            devNo = gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr;

                            gAudioDecoder[devNo].xconnection = tschannel_xconn;

                            DEMUX_DBG(FEATURE_DMX_TPID,SHIM_LOG_DEBUG_HIGH, "audio xconn[%d] devNo[%d] logical-cons_dev_no[%d]\n",
                                    tschannel_xconn,devNo, cons_dev_no);
                        }
                        else
                        {
                            DEMUX_DBG(FEATURE_DMX_TPID,SHIM_LOG_ERROR, "devNo[%d] cons_dev_no[%d]\n",devNo, cons_dev_no);
                        }



	                } /* case ESD_AUDIO_x */
                }
            pid_list_temp++;
            }  /* while(pid_list_temp < (pid_list + no_components)) */
        }
        break;
        case USB_CAM_RECORD:
            if((retval = shim_set_remux_tpidfilter(vdemux_id,tschannel_xconn, no_components, pid_list)) != OK)
            {
                REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetConsumerPidXt(): setRemuxTpidFilter () failed for demux =%d",(int)vdemux_id);
            }
            break;
        default:
            break;
    }

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "All success, returning OK");

    return OK;
}
#endif
/****************************************************************************/
/*  FUNCTION    :   HDIEnablePcrRecoveryXt                                  */
/*  DESCRIPTION    :   This function allows to enable a PCR recovery for a  */
/*                  particular demux                                        */
/*  INPUTS      :   demux_device : demux number for which PCR to be enabled */
/*  VALID RANGE :   demux_device : 0 to (number of demultiplexers -1)       */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  NO_PID                                                  */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDIEnablePcrRecoveryXt(DEVICE_NO demux_device)
{
    int                 tschannel_no = 0, dmx_group_no = 0;
    HDI_STATUS    status = OK;
    SHIM_DMX_TSCHANNEL          *tschannel=NULL;
    SHIM_DMX_TPID_FILTER  *tpidfilter=NULL;
    SHIM_DMX_CLOCK_FILTER *clockfilter=NULL;
    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_ENTRY, "vdemux_id     = %d", demux_device);

    VALIDATE_DMX_TSCHANNEL_NO(demux_device);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_device, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    do
    {
        status = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
        if(status != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
            break;
        }

      /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
      /* PURPOSE: Ignore  clock filter start when decoder preferred as clock source */
#ifdef IRIS_LIVE_SWTSP
       if ( SHIM_Iris_IsPCRBaseLineConfiguredForIrisService(tschannel->xconn) == FALSE )
       {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "EnablePcrRecovery is not needed for DAI sevices");
            break;
       }
#endif /* IRIS_LIVE_SWTSP */
      /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
        /* Some platforms use audio or video clock source for live viewing and PCR recovery is not needed. */
        if (XCIsLiveSubstitutionAvailable (tschannel->xconn) &&
           (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER != f_dai_config_param.clocksync_source))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "EnablePcrRecovery is not needed for DAI sevices");
            break;
        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

        tpidfilter = (void *)shim_vdmx[dmx_group_no].tpid_data;
        status = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_CLOCK, -1, &tpidfilter);
        if((status != OK) || ( NULL == tpidfilter ))
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_tpid_of_clockfilter() FAILED");
            status = NO_PID;
            break;
        }
        status = dmx_tpid_get_clockfilter(tpidfilter,&clockfilter);
        if( (status != OK) || (NULL == clockfilter) )
        {
            status = NOT_OK;
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tpid_get_clockfilter() FAILED");
            break;
        }

        /*Whenever switching from non pcr radio service to dai service we observe that CLOCK_PRIMED event is not
           received which operates with memory injection mode, so if we forcefully stop clock filter and start it again
           CLOCK_PRIMED event is received and AV synchronisation is proper*/
#ifdef SHIM_ENABLE_DAI_SDK_SWESP
        if ((XCIsLiveSubstitutionAvailable(tschannel->xconn) && (is_pcr_pid_set == TRUE)))
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_MSG, "dmx_clock_filter_stop: clock_filter:%d state = %u", clockfilter->filter_id, clockfilter->state);
            status = dmx_clock_filter_stop(clockfilter);
            if(status != OK)
            {
                DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_stop FAILED");
                break;
            }
        }
#endif /*SHIM_ENABLE_DAI_SDK_SWESP */


        /* BEGIN_IRIS_LIVE_SWESP_FIX */
        /* PURPOSE: Clock is not primed after switching from NON PCR serivce to DAI service with PCR */
#ifdef IRIS_LIVE_SWESP_FIX
        SHIM_Iris_CheckAndRestartClockFilter(tschannel->xconn, clockfilter );
#endif /* IRIS_LIVE_SWESP_FIX */
        /* END_IRIS_LIVE_SWESP_FIX */

         DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_MSG, "dmx_clock_filter_start: clock_filter:%d", clockfilter->filter_id);
        status = dmx_clock_filter_start(clockfilter);
        if(status != OK)
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_start FAILED");
            break;
        }

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
        is_pcr_pid_set = FALSE;
#endif /*SHIM_ENABLE_DAI_SDK_SWESP */
    }while(0);

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "status %d",status);
    return status;
}

/****************************************************************************/
/*  FUNCTION    :   HDIDisablePcrRecoveryXt()                               */
/*  DESCRIPTION :   This function allows to disable a PCR recovery for a    */
/*                  particular demux                                        */
/*  INPUTS      :   demux_device : demux number for which PCR to be disabled*/
/*  VALID RANGE :   demux_device : 0 to (number of demultiplexers -1)       */
/*  OUTPUTS     :   None.                                                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/

HDI_STATUS HDIDisablePcrRecoveryXt(DEVICE_NO demux_device)
{
    int                 tschannel_no = 0, dmx_group_no = 0;
    HDI_STATUS    status = OK;
    SHIM_DMX_TSCHANNEL      *tschannel=NULL;
    SHIM_DMX_TPID_FILTER     *tpidfilter=NULL;
    SHIM_DMX_CLOCK_FILTER  *clockfilter=NULL;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_ENTRY, "vdemux_id     = %d", demux_device);

    VALIDATE_DMX_TSCHANNEL_NO(demux_device);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_device, tschannel_no, dmx_group_no);
    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    do
    {
        status = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
        if(status != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
            break;
        }

        /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
        /* PURPOSE: Ignore  clock filter start when decoder preferred as clock source */
#ifdef IRIS_LIVE_SWTSP
        if ( SHIM_Iris_IsPCRBaseLineConfiguredForIrisService(tschannel->xconn) == FALSE )
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "EnablePcrRecovery is not needed for DAI sevices");
            break;
        }
#endif /* IRIS_LIVE_SWTSP */
        /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
        /* Some platforms use audio or video clock source for live viewing and PCR recovery is not needed. */
        if (XCIsLiveSubstitutionAvailable (tschannel->xconn) &&
           (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER != f_dai_config_param.clocksync_source))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "DisablePcrRecovery is not needed for DAI sevices");
            break;
        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

        tpidfilter = (void *)shim_vdmx[dmx_group_no].tpid_data;
        status = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_CLOCK, -1, &tpidfilter);
        if( (status != OK) || (NULL ==  tpidfilter) )
        {
            /* BEGIN_IRIS_LIVE_SWESP_FIX */
            /* PURPOSE: Clock is not primed after switching from NON PCR serivce to DAI service with PCR */
#ifdef IRIS_LIVE_SWESP_FIX
            SHIM_UpdateLastServicePCRAvailableStatus(TRUE);
#endif /* IRIS_LIVE_SWESP_FIX */
            /* END_IRIS_LIVE_SWESP_FIX */

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
            is_pcr_pid_set = TRUE;
#endif/*SHIM_ENABLE_DAI_SDK_SWESP */
            status = NO_PCR;
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_tpid_of_consumer_filter() FAILED. PCR PID is not set");
            break;
        }
        status = dmx_tpid_get_clockfilter(tpidfilter,&clockfilter);
        if( (status != OK) || (NULL ==  clockfilter) )
        {
            status = NOT_OK;
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tpid_get_clockfilter() FAILED");
            break;
        }
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_MSG, "dmx_clock_filter_stop: clock_filter:%d", clockfilter->filter_id);
        status = dmx_clock_filter_stop(clockfilter);
        if(status != OK)
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_clock_filter_stop() FAILED");
        }
    }while(0);

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "status %d",status);
    return status;
}

#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
HDI_STATUS SHIM_ClockSync_SourceReAttach(uint8_t audioDecoder, uint8_t videoDecoder, uint8_t clkSyncIndex,DEVICE_NO demux_device)
{
    SHIM_DMX_TPID_FILTER      *tpidfilter=NULL;
    SHIM_DMX_CLOCK_FILTER     *clockfilter=NULL;
    SHIM_DMX_TSCHANNEL        *tschannel = NULL;
    int                 tschannel_no = 0, dmx_group_no = 0;
    char                    clock_source_path[NDS_MAX_DEV_LENGTH];
    DeviceName              deviceName;
    int                     found = TRUE;
    AUDIO_STATE audioDecState;
    VIDEO_STATE videoDecState;
    HDI_STATUS retval = OK;

    SHIM_CLOCKSYNC_SOURCE selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
    SHIM_CLOCKSYNC_SOURCE preferred_clock_source = SHIM_GetPreferredClockSyncSource(clkSyncIndex);

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_NTRY, "vdemux_id     = %d", demux_device);

    VALIDATE_DMX_TSCHANNEL_NO(demux_device);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_device, tschannel_no, dmx_group_no);
    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
    if(retval != OK)
    {
        CLOCKSYNC_DBG(ALL_FEATURES, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        return NOT_OK;
    }

    tpidfilter = (void *)shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_CLOCK, -1, &tpidfilter);
    if( (retval != OK) || ( NULL == tpidfilter ) )
    {
        DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tschannel_get_tpid_of_clockfilter() FAILED");
        return NOT_OK;
    }
    retval = dmx_tpid_get_clockfilter(tpidfilter,&clockfilter);
    if( (retval != OK) || (NULL == clockfilter) )
    {

        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tpid_get_clockfilter() FAILED");
        return NOT_OK;
    }
    retval = dmx_clock_filter_stop(clockfilter);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_clock_filter_stop() FAILED");
        return NOT_OK;
    }

    if (SHIM_IsClockSyncPrimed((DEVICE_NO)clkSyncIndex))
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "Clock Sync is not primed");
        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "restarting the clock filter as clock primed event is received ");
        retval =  dmx_clock_filter_start(clockfilter);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tpid_get_clockfilter() FAILED");
            return NOT_OK;
        }
        return OK;
    }

    tpidfilter = (void *)shim_vdmx[dmx_group_no].tpid_data;
    if(tpidfilter)
    {
        if (preferred_clock_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER)
        {
            retval = dmx_tschannel_find_consumer_type(tschannel,
                                        SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER,
                                        &tpidfilter,
                                        &found);

            if (retval == OK  && found == TRUE)
            {
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,
                    "Video pid is available and valid PCR data is not available. Need to handle this strange behaviour");
                    selected_clock_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
            }
            else
            {
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Video pid is not available");
                    selected_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
            }
        }
        else
        {
            retval = dmx_tschannel_find_consumer_type(tschannel,
                                        SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER,
                                       &tpidfilter,
                                        &found);
            if (retval == OK  && found == FALSE)

            {
                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_INVALID;
            }
            else
            {
                selected_clock_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
            }
        }
        /* Check the audio decoder status   */
        /* If already in stopped state do not stop it. If not stop the Audio decoder */
        if (selected_clock_source == SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER)
        {
            if ((SHIMGetAudioDecoderState(audioDecoder,&audioDecState) == OK ) && ( audioDecState == AUDIO_RUNNING) )
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio Decoder is currently running, stopping the decoder.");
                retval = SHIMStopAudioXt(audioDecoder);
                if(retval != OK)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_StopAudioXt failed");
                }
            }

            /* Set clock sync's source to audio decoder in case of audio only services
            (i.e Radio service without PCR) - as per CDI spec */
            memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);

            sprintf(clock_source_path, "%s%d", AUDIO_DECODER_DEVICE_X, (int) audioDecoder);

            deviceName.name = clock_source_path;
            deviceName.length = strlen(clock_source_path) + 1;
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                         "Clock Sync source device is %s ", deviceName.name);
            if(OK == H2CAV_AttachClockSource(clkSyncIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER, FALSE,CLOCK_SYNC_PCRMODE_INVALID,FALSE))
            {
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                "H2CAV_AttachClockSource succeeded for audio decoder.. ");
            }
            else
            {
                retval = NOT_OK;
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,
                "ERROR !!! Failed to set Audio decoder as CLOCK SYNC source .. ");
            }

            /* Start the audio decoder */
            /* Only if SHIM stopped audio decoder to change the clocksync soucre, then SHIM has to start it back */
            if (audioDecState == AUDIO_RUNNING)
            {
                retval = SHIMStartAudioXt(audioDecoder);
                if(retval != OK)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_StartAudioXt failed");
                }
            }
        }
        else if (selected_clock_source == SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER)
        {
            if ((SHIMGetVideoDecoderState(videoDecoder,&videoDecState) == OK ) && ( videoDecState == VIDEO_RUNNING) )
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video Decoder is currently running, stopping the decoder.");
                retval = SHIMStopVideoXt(videoDecoder,FZ_FRAME);
                if(retval != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMStopVideoXt failed");
                }
            }

            /* Set clock sync's source to video decoder in case of services without valid PCR
               This is based on the shim configuration */
            memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);
            sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int) videoDecoder);
            deviceName.name = clock_source_path;
            deviceName.length = strlen(clock_source_path) + 1;
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                         "Clock Sync source device is %s ", deviceName.name);
            if(OK == H2CAV_AttachClockSource(clkSyncIndex, &deviceName,SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER,FALSE,CLOCK_SYNC_PCRMODE_INVALID,FALSE))
            {
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                "H2CAV_AttachClockSource succeeded for Video decoder.. ");
            }
            else
            {
                retval = NOT_OK;
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,
                    "ERROR !!! Failed to set Video decoder as CLOCK SYNC source .. ");
            }

            /* Start the Video decoder */
            /* Only if SHIM stopped video decoder to change the clocksync soucre, then SHIM has to start it back */
            if (videoDecState == VIDEO_RUNNING)
            {
                retval = SHIMStartVideoXt(videoDecoder);
                if(retval != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMStartVideoXt failed");
                }
            }
        }
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "TPID filter data is invalid");
        retval = NOT_OK;
    }
    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_XIT, "status %d",retval);
    return retval;
}
#endif /*SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT*/

/****************************************************************************/
/*  FUNCTION    :   HDIGetPcrXt()                                           */
/*  DESCRIPTION :   This function retreives most recent PCR filed from the  */
/*                  transport stream of a particular demux                  */
/*  INPUTS      :   demux_device : demux device number                      */
/*  VALID RANGE :   demux_device : 0 to (number of demultiplexers -1)       */
/*  OUTPUTS     :   pcr_p   :   Current PCR value                           */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  PARAMETER_ERROR                                         */
/*                  NO_PCR                                                  */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core.                                                   */
/****************************************************************************/
HDI_STATUS HDIGetPcrXt(DEVICE_NO demux_device, PCR *pcr_p)
{
    int                     tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL      *tschannel = NULL;
    ClockValue              clock_value;
    int retval, cons_dev_no;
    DEVICE_NO clkSyncDevice;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_ENTRY, "vdemux_id     = %d", demux_device);

    VALIDATE_DMX_TSCHANNEL_NO(demux_device);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_device, tschannel_no, dmx_group_no);
    VALIDATE_PARAM(pcr_p);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
    }
    retval = dmx_tschannel_get_cons_type_cons_no(tschannel, NULL, &cons_dev_no);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_cons_type_cons_no() FAILED");
    }

	if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
	{
		VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
         														(int)cons_dev_no);
		return PARAMETER_ERROR;
	}

    clkSyncDevice	= gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr;

#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
    if (!SHIM_IsClockSyncPrimed(clkSyncDevice))
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "Clock Sync is not primed");
        return NO_PCR;
    }
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */

    if(H2CAV_GetClockValue(
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                            clkSyncDevice,
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                            cons_dev_no,
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                            &clock_value) != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Unable to get the PCR value from the clock sync device");
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning NO_PCR");
        return NO_PCR;
    }

    /* If the clock sync values are not 0 */
    if((clock_value.low == 0) && (clock_value.high == 0))
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "PCR value given by clock sync device is not correct");
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning NO_PCR");
        return NO_PCR;
    }

    /* PCR value is given by a 33 bit clock reference, calculate accordingly*/
    memset(pcr_p,0,sizeof(PCR));
    memcpy(pcr_p,&(clock_value.low),4);
    memcpy(&(pcr_p->pcr_value[4]),&(clock_value.high),1);

    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"gSHIMDecoderContext[%d].ClockSyncDeviceNr: %d",
				cons_dev_no, gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr);


    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PCR value given by clock: 0x%02x%02x%02x%02x%x",
				pcr_p->pcr_value[4], pcr_p->pcr_value[3], pcr_p->pcr_value[2], pcr_p->pcr_value[1], pcr_p->pcr_value[0]);

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "All success, returning OK");
    return OK;
}

#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY


/****************************************************************************/
/*  FUNCTION    :   SHIM_FetchClockSyncDeviceNr()                           */
/*  DESCRIPTION :   This function retreives clocksync index for             */
/*                  a particular demux                                      */
/*  INPUTS      :   demux_device : demux device number                      */
/*  VALID RANGE :   demux_device : 0 to (number of demultiplexers -1)       */
/*  RETURNS     :   DEVICE_NO   :   ClockSyncIndex  for  a particular demux */
/*  NOTES       :   None.                                                   */
/*  Called By   :   HandleValidPesPackets()                                 */
/****************************************************************************/

DEVICE_NO SHIM_FetchClockSyncDeviceNr(DEVICE_NO demux_device)
{
    DEVICE_NO               ClockSyncDeviceNr = 0xff;
    SHIM_DMX_TSCHANNEL      *tschannel = NULL;
    int                     tschannel_no = 0, dmx_group_no = 0, cons_dev_no = 0, retval = 0;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_ENTRY, "vdemux_id     = %d", demux_device);

    VALIDATE_DMX_TSCHANNEL_NO(demux_device);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_device, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning invalid");
        return 0xff;
    }

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
    }

    retval = dmx_tschannel_get_cons_type_cons_no(tschannel, NULL, &cons_dev_no);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_cons_type_cons_no() FAILED");
    }

    if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                (int)cons_dev_no);
        return 0xff;
    }

    ClockSyncDeviceNr   = gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr;

    DEMUX_PES_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT,"ClockSyncDeviceNr : %d",ClockSyncDeviceNr);

    return ClockSyncDeviceNr;

}

/****************************************************************************/
/*  FUNCTION    :   SHIM_FetchVideoDecoderNr()								*/
/*  DESCRIPTION :   This function retreives Video decoder number for        */
/*                  a particular demux                                      */
/*  INPUTS      :   demux_device : demux device number                      */
/*  VALID RANGE :   demux_device : 0 to (number of demultiplexers -1)       */
/*  RETURNS     :   DEVICE_NO   :   Audio Decoder Number                    */
/*  NOTES       :   None.                                                   */
/*  Called By   :   HandleValidPesPackets()                                 */
/****************************************************************************/

DEVICE_NO SHIM_FetchVideoDecoderNr(DEVICE_NO demux_device)
{
    DEVICE_NO               VideoDecoderNr = 0xff;
    SHIM_DMX_TSCHANNEL      *tschannel = NULL;
    int                     tschannel_no = 0, dmx_group_no = 0, cons_dev_no = 0, retval = 0;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_ENTRY, "vdemux_id     = %d", demux_device);

    VALIDATE_DMX_TSCHANNEL_NO(demux_device);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_device, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning invalid");
        return 0xff;
    }

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
    }

    retval = dmx_tschannel_get_cons_type_cons_no(tschannel, NULL, &cons_dev_no);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_cons_type_cons_no() FAILED");
    }

	if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
	{
		VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
         														(int)cons_dev_no);
		return 0xff;
	}

    VideoDecoderNr	= gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;

    DEMUX_PES_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT,"VideoDecoderNr : %d",VideoDecoderNr);

    return VideoDecoderNr;

}

/****************************************************************************/
/*  FUNCTION    :   SHIM_FetchAudioDecoderNr()								*/
/*  DESCRIPTION :   This function retreives Audio decoder number for        */
/*                  a particular demux                                      */
/*  INPUTS      :   demux_device : demux device number                      */
/*  VALID RANGE :   demux_device : 0 to (number of demultiplexers -1)       */
/*  RETURNS     :   DEVICE_NO   :   Audio Decoder Number                    */
/*  NOTES       :   None.                                                   */
/*  Called By   :   HandleValidPesPackets()                                 */
/****************************************************************************/

DEVICE_NO SHIM_FetchAudioDecoderNr(DEVICE_NO demux_device)
{
    DEVICE_NO               AudioDecoderNr = 0xff;
    SHIM_DMX_TSCHANNEL      *tschannel = NULL;
    int                     tschannel_no = 0, dmx_group_no = 0, cons_dev_no = 0, retval = 0;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_ENTRY, "vdemux_id     = %d", demux_device);

    VALIDATE_DMX_TSCHANNEL_NO(demux_device);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_device, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning invalid");
        return 0xff;
    }

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
    }

    retval = dmx_tschannel_get_cons_type_cons_no(tschannel, NULL, &cons_dev_no);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_cons_type_cons_no() FAILED");
    }

	if (!IS_VALID_LOGICAL_DECODER(cons_dev_no))
	{
		VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
         														(int)cons_dev_no);
		return 0xff;
	}

    AudioDecoderNr	= gSHIMDecoderContext[cons_dev_no].decoderContext.AudioDecoderNr;

    DEMUX_PES_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT,"AudioDecoderNr : %d",AudioDecoderNr);

    return AudioDecoderNr;

}

#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */

/********************************************************************************/
/*  FUNCTION    :    HDIAllocatePesFilterXt()                                   */
/*  DESCRIPTION :    This function allows to allocate a specific PES data filter*/
/*  INPUTS      :    device_no    :    demux device number                      */
/*                   pes_data_filter_id : ID of PES filter                      */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers-1)        */
/*                   pes_data_filter_id : 0 to(number of data filters for this  */
/*                                                demux -1)                     */
/*  OUTPUTS   :    None.                                                        */
/*  RETURNS   :    HDI_STATUS                                                   */
/*                   OK - Success.                                              */
/*                   NOT_OK                                                     */
/*                   PARAMETER_ERROR                                            */
/*                   FILTER_IN_USE                                              */
/*                   NO_XCONNECTION                                             */
/*  NOTES     :    None.                                                        */
/*  Called By :    Core                                                         */
/********************************************************************************/
HDI_STATUS HDIAllocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    return OK;
}
/****************************************************************************/
/*  FUNCTION    :    HDIConfigurePesFilterXt()                              */
/*  DESCRIPTION :    Function configures previously allocated PES filter    */
/*  INPUTS      :    device_no    :    demux device number                  */
/*                   pes_data_filter_id : PES data filter to configure      */
/*                   filter_qualifier : Qualifier for this request          */
/*                   pid    :    PID for filtering data                     */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers-1)    */
/*                   pes_data_filter_id : 0 to number of data filter ids -1 */
/*                   pid    :    0x20 to 0x1ffe                             */
/*  OUTPUTS     :    None.                                                  */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   FILTER_NOT_ALLOCATED                                   */
/*                   PARAMETER_ERROR                                        */
/*                   NO_XCONNECTION                                         */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/

 HDI_STATUS HDIConfigurePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                  USHORT filter_qualifier,
                                  USHORT pid)
{
    int                     retval,tschannel_no = 0, dmx_group_no = 0;
    size_t                  bufsize=MAX_PES_BUFFER_SIZE;
    SHIM_DMX_TSCHANNEL                *tschannel = NULL;
    SHIM_DMX_ESFILTER                    *es_filter=NULL;
    SHIM_DMX_TPID_FILTER               *tpidfilter=NULL;

    OS_EVENT                *filter_sem;
    UBYTE                    err;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS  cons_run_status;

    DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_ENTRY, "\nHDIConfigurePesFilterXt :"
                      "vdemux_id          = %d\n"
                      "pes_data_filter_id = %d\n"
                      "filter_qualifier   = %d\n"
                      "pid                = %d",
                       device_no, pes_data_filter_id, filter_qualifier, pid);

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_PES_DBG(FEATURE_PES_CONFIG,SHIM_LOG_ERROR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }
    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
    if(retval != OK)
    {
        DEMUX_PES_DBG(FEATURE_PES_CONFIG, SHIM_LOG_ERROR, "dmx_tschannel_get_instance() FAILED");
    }

    /* BEGIN_IRIS_LIVE_SWTSP */
    /* PURPOSE: Configure subtitle/teletext pid when descrambler connected in playback chain */
#if defined (SHIM_ENABLE_DAI_SDK_SWTSP)|| defined (IRIS_LIVE_SWTSP)
    if (XCIsLiveSubstitutionAvailable(tschannel->xconn) &&
        SHIM_SwtspGetConfigDescramblerInPlaybackChain())
    {
        if ((shim_config_remux_tpid (device_no, pid)) != OK)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_config_remux_tpid failed for pid %d", pid);
        }

        /* Reset the value here and retrieve again using playback ts channel */
        tschannel_no = 0;
        dmx_group_no = 0;
        tschannel = NULL;

         /* Subtitle PES filter should be attached to playback demux for live via SWTSP */
        device_no = SHIM_GetReservedDemuxForLiveViaSWTSP();

        /* Validate the retrieve the tschannel ptr again using playback ts channel no */
        VALIDATE_DMX_TSCHANNEL_NO(device_no);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

        if(!shim_vdmx[dmx_group_no].ts_channel)
        {
            DEMUX_PES_DBG(FEATURE_PES_CONFIG,SHIM_LOG_ERROR, "Tschannel for %d demux id is not initialised,\
                Check for initialisation errors", dmx_group_no);
            DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_EXIT, "Returning NOT_OK");
            return NOT_OK;
        }
        retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
        if(retval != OK)
        {
            DEMUX_PES_DBG(FEATURE_PES_CONFIG, SHIM_LOG_ERROR, "dmx_tschannel_get_instance() FAILED");
        }
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP | IRIS_LIVE_SWTSP */
    /* END_IRIS_LIVE_SWTSP */

    retval = dmx_tschannel_get_sem(tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
    if(retval != OK)
    {
        DEMUX_PES_DBG(FEATURE_PES_CONFIG, SHIM_LOG_ERROR, "dmx_tschannel_get_sem() FAILED");
    }

    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_MW_CORE, pes_data_filter_id, &tpidfilter);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tschannel_get_esfilter_from_filterId() FAILED");
    }
    if(tpidfilter == NULL)
    {
        char consumer_device_path[NDS_MAX_DEV_LENGTH];

        tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
        retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_MW_SHIM, -1, &tpidfilter);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tschannel_get_esfilter_from_filterId() FAILED");
        }

        if(tpidfilter)
        {
            int tpid_pid;

            retval = dmx_tpid_get_pid(tpidfilter, &tpid_pid);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
            }
            if(tpid_pid == pid)
            {
                retval = dmx_tpid_get_opened_es_filter(tpidfilter,&es_filter);
                if(retval != OK)
                {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
                }
            }
            else
            {
                tpidfilter = NULL;
            }
        }

        retval = dmx_es_filter_open(dmx_group_no, &es_filter, SHIM_DMX_FILTER_CONSUMER_MW_CORE);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_open() FAILED");
            return NOT_OK;
        }
        retval = dmx_es_filter_set_filterId_filterQualifier_vdemuxNo(es_filter, pes_data_filter_id, filter_qualifier, device_no);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_esfilter_set_filter_qualifier FAILED");
        }
        if(tpidfilter == NULL)
        {
            ULONG tempelemfilterbuffsize = 0;

            /*Do this checking for backward compatible with DemuxControlv2*/
            if (shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize )
            {
               tempelemfilterbuffsize = shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize + bufsize;
            }

           /*Only checking is done for elementary buff size capability*/
           if (tempelemfilterbuffsize > shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize)
           {
               DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Trying to allocate more elem buff size:%lu Max;%lu",tempelemfilterbuffsize,shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize);
           }

            retval = dmx_es_filter_set_bufSize(es_filter, bufsize);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_setBufSize() FAILED");
            }

            shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize += bufsize;

            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_IMP_MSG,
                      "ESFILTER MaxPoolSize %u, AllocatedPoolSize is %u after allocating %u bytes",
                      shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize,
                      shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize,
                      bufsize);

            retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, pid, SHIM_DMX_FILTER_TYPE_ES_FILTER, es_filter, NULL,0);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_open_to_configure_and_attach_filter FAILED");
                if ( (retval =  dmx_es_filter_close(es_filter, SHIM_DMX_FILTER_CONSUMER_MW_CORE)) != OK )
                {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_close() FAILED");
                }
                return NOT_OK;
            }

            *consumer_device_path = '\0';
            retval = dmx_es_filter_set_filter(es_filter, MPEG_PRIVATE_STREAM_TYPE, DEMUX_ELEMENTARYFILTER_MODE_PES, consumer_device_path);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_esfilter_set_and_start_filter FAILED");

                if ((retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_ES_FILTER, SHIM_DMX_FILTER_CONSUMER_MW_CORE, pes_data_filter_id)) != OK )
                {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_resource_deallocate() FAILED");
                }

                DEMUX_PES_DBG(FEATURE_PES_CONFIG,LOG_FUNCTION_EXIT, "retval %d",retval);
                return NOT_OK;
            }
        }
    }
    else
    {
        retval = dmx_tpid_set_pid(tpidfilter, pid);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR,"dmx_tpid_set_filter FAILED");
        }
        retval = dmx_tpid_get_opened_es_filter(tpidfilter,&es_filter);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_get_opened_es_filter FAILED");
        }
        retval = dmx_es_filter_set_filterId_filterQualifier_vdemuxNo(es_filter, pes_data_filter_id, filter_qualifier, device_no);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_esfilter_set_filter_qualifier FAILED");
        }
    }
    OSSemPend(filter_sem, 0, &err);

    retval = dmx_es_filter_get_consumers_run_status(es_filter, &cons_run_status);
    if ( OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_get_consumers_run_status FAILED");
    }
    if ( !(cons_run_status & SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING) )
    {
        retval = dmx_es_filter_start_stop_filter(es_filter, 1);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_start_stop_filter FAILED");
        }
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"ESFILTER already running");
    }

    if ( OK == retval )
    {
        cons_run_status |= SHIM_DMX_ESFILTER_CONSUMER_CORE_RUNNING;
        retval = dmx_es_filter_set_consumers_run_status(es_filter  ,cons_run_status);
    }

    if ( OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_set_consumers_run_status FAILED");
    }

    OSSemPost(filter_sem);
    shim_dmx_write_pes_fifo();

    DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_EXIT, "retval %d",retval);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :    HDISHIM_GetClockValue()                              */
/*  DESCRIPTION :    Function returns the PCR in units of CLockValue    */
/*  INPUTS      :    device_no    :    demux device number                  */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers-1)    */
/*  OUTPUTS     :    clock_value                                                 */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   FILTER_NOT_ALLOCATED                                   */
/*                   PARAMETER_ERROR                                        */
/*                   NO_XCONNECTION                                         */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDISHIM_GetClockValue(DEVICE_NO demux_device, ClockValue *clock_value)
{
    DEVICE_NO clkSyncDevice=0;

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_ENTRY, "vdemux_id     = %d", demux_device);

/* NOTE: Projects having multiple decoders must enable the below FD compulsarily */
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
    clkSyncDevice = SHIM_FetchClockSyncDeviceNr(demux_device);
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */


#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
    if (!SHIM_IsClockSyncPrimed(clkSyncDevice))
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "Clock Sync is not primed");
        return NOT_OK;
    }
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */

    if(H2CAV_GetClockValue(clkSyncDevice, clock_value) != OK)
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "Unable to get the PCR value from the clock sync device");
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning NO_PCR");
        return NOT_OK;
    }

    /* If the clock sync values are not 0 */
    if((clock_value->low == 0) && (clock_value->high == 0))
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_ERR, "PCR value given by clock sync device is not correct");
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "Returning NO_PCR");
        return NOT_OK;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_MSG,"Clock Value: High:Low = 0x%x:0x%x", clock_value->high, clock_value->low);
    }

    DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER,DMX_HDI_EXIT, "All success, returning OK");
    return OK;
}

/****************************************************************************/
/*  FUNCTION    :    HDISHIM_ConfigureTpidFilter()                              */
/*  DESCRIPTION : a) Function configures Tpid filter i.e, it opens and */
/*                          configures the TpidFilters for a particular device num and PES Filter ID  */
/*                          b) the Tpid id of tpid filter assigned here can be fetched anytime           */
/*                          by HDISHIM_DmxGetTpid call                                                            */
/*                          c) BUT, opening of  EsFilter and attaching  the tpidfilter are       */
/*                          not done                                           */
/*  INPUTS      :    device_no    :    demux device number                  */
/*                   pes_data_filter_id : PES data filter to configure        */
/*                   pid    :    PID for filtering data                             */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers-1)    */
/*                   pes_data_filter_id : 0 to number of data filter ids -1 */
/*                   pid    :    0x20 to 0x1ffe                             */
/*  OUTPUTS     :    None.                                                  */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   FILTER_NOT_ALLOCATED                                   */
/*                   PARAMETER_ERROR                                        */
/*                   NO_XCONNECTION                                         */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDISHIM_ConfigureTpidFilter(DEVICE_NO device_no, UBYTE pes_data_filter_id, USHORT pid)
{
    HDI_STATUS                            retval;
    int                                           tschannel_no    = 0;
    int                                           dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL             *tschannel       = NULL;
    SHIM_DMX_TPID_FILTER            *tpidfilter        =NULL;
    SHIM_DMX_ESFILTER                 *es_filter         =NULL;

    DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_ENTRY, "\HDISHIM_ConfigureTpidFilter :"
                      "vdemux_id          = %d\n"
                      "pid                = %d",
                       device_no, pid);
    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_PES_DBG(FEATURE_PES_CONFIG,SHIM_LOG_ERROR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }
    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
    if(retval != OK)
    {
        DEMUX_PES_DBG(FEATURE_PES_CONFIG, SHIM_LOG_ERROR, "dmx_tschannel_get_instance() FAILED");
    }

    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_MW_CORE, pes_data_filter_id, &tpidfilter);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tschannel_get_tpid_of_consumer_filter() FAILED");
    }

    if(tpidfilter == NULL)
    {
        tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
        retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_MW_SHIM, -1, &tpidfilter);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tschannel_get_tpid_of_consumer_filter() FAILED");
        }

        if (tpidfilter == NULL)
        {
            retval = dmx_tpid_open_and_configure_tpidfilter(dmx_group_no, tschannel_no, pid, SHIM_DMX_FILTER_TYPE_ES_FILTER);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_tpid_open_and_configure_tpidfilter FAILED");
                return NOT_OK;
            }
        }
    }
    shim_dmx_write_pes_fifo();

    DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_EXIT, "retval %d",retval);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :    HDISHIM_GetEsFilterPath()                              */
/*  DESCRIPTION :    Function returns the es filter path    */
/*  INPUTS      :    device_no    :    demux device number                  */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers-1)    */
/*  OUTPUTS     : Path for ESfilter which has to be opened later          */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   FILTER_NOT_ALLOCATED                                   */
/*                   PARAMETER_ERROR                                        */
/*                   NO_XCONNECTION                                         */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDISHIM_GetEsFilterPath(DEVICE_NO device_no,UBYTE* es_filter_path)
{
    int     tschannel_no = 0;
    int     dmx_group_no = 0;

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);
/* to fix the warning type [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
    sprintf((char*)es_filter_path, "%s%d%s", DEMUX_DEVICE_NAME, dmx_group_no, ES_FILTER);
#else
    sprintf(es_filter_path, "%s%d%s", DEMUX_DEVICE_NAME, dmx_group_no, ES_FILTER);
#endif /* ENABLE_LP64_SUPPORT */
    return OK;
}

/****************************************************************************/
/*  FUNCTION    :    HDISHIM_DmxGetTpid()                              */
/*  DESCRIPTION :    Function returns the tpid value                   */
/*  INPUTS      :    device_no    :    demux device number                  */
/*                   pid    :    PID for filtering data                     */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers-1)    */
/*  OUTPUTS     :     tpid value of tpidfilter                                         */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   FILTER_NOT_ALLOCATED                                   */
/*                   PARAMETER_ERROR                                        */
/*                   NO_XCONNECTION                                         */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDISHIM_DmxGetTpid(DEVICE_NO device_no, int pid, UBYTE *tpid)
{
    USHORT                            tschannel_no = 0;
    int                                    dmx_group_no = 0;
    HDI_STATUS                     retval = NOT_OK;
    SHIM_DMX_TSCHANNEL    *tschannel = NULL;
    SHIM_DMX_TPID_FILTER   *tpidfilter = NULL;

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);

    /* pass pointer to the beginning of tpid list in the demux group as arg to the below function */
    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;

    dmx_tschannel_find_tpid(tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, pid, &tpidfilter);
    if (tpidfilter != NULL)
    {
        *tpid = (UBYTE) tpidfilter->_tpid_id;
        retval = OK;
    }

    DEMUX_DBG(FEATURE_DMX_TPID, DMX_MSG, "HDISHIM_DmxGetTpid returns status %d with tpid value %d",retval, *tpid);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :    HDIDisablePesFilterXt()                                */
/*  DESCRIPTION :    Function disables the reception of data by a PES filter*/
/*  INPUTS      :    device_no    :    demux device number                  */
/*                   pes_data_filter_id : ID of PES data filter to disable  */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers -1)   */
/*                   pes_data_filter_id : 0 to (number of data filter ids-1)*/
/*  OUTPUTS     :    None.                                                  */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   PARAMETER_ERROR                                        */
/*                   FILTER_NOT_ALLOCATED                                   */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDIDisablePesFilterXt(DEVICE_NO device_no,
                                UBYTE pes_data_filter_id)
{
    int                     tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL                   *tschannel = NULL;
    SHIM_DMX_ESFILTER                   *es_filter=NULL;
    SHIM_DMX_TPID_FILTER   *tpidfilter;
    int                     retval;
    OS_EVENT                *filter_sem;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS  cons_run_status = SHIM_DMX_ESFILTER_CONSUMER_NOT_RUNNING;
    UBYTE                   err;

    /* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN  */
    /* PURPOSE: Configure subtitle/teletext pid when descrambler connected in playback chain  */
#if defined (SHIM_ENABLE_DAI_SDK_SWTSP)|| defined (IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN )
    DEVICE_NO swtsp_rec_device_no;
    int       tpid_pid;
    BOOLEAN   is_live_xconn = FALSE;
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN  */
    /* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN  */

    DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_ENTRY, "\nHDIDisablePesFilterXt :"
                       "vdemux_id          = %d\n"
                       "pes_data_filter_id = %d",
                       device_no, pes_data_filter_id);

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_PES_DBG(FEATURE_PES_CONFIG,SHIM_LOG_ERROR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_PES_DBG(FEATURE_PES_CONFIG,LOG_FUNCTION_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
    if(retval != OK)
    {
        DEMUX_PES_DBG(FEATURE_PES_CONFIG, SHIM_LOG_ERROR, "dmx_tschannel_get_instance FAILED");
    }

    /* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
    /* PURPOSE: To use playback ts channel to configure pes filter */
#if defined (SHIM_ENABLE_DAI_SDK_SWTSP)|| defined (IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
    if (XCIsLiveSubstitutionAvailable(tschannel->xconn) &&
        SHIM_SwtspGetConfigDescramblerInPlaybackChain())
    {
        is_live_xconn = TRUE;
        /* Reset the value here and retrieve again using playback ts channel */
        tschannel_no = 0;
        dmx_group_no = 0;
        tschannel = NULL;

        swtsp_rec_device_no = device_no;
         /* Subtitle PES filter should be attached to playback demux for live via SWTSP */
        device_no = SHIM_GetReservedDemuxForLiveViaSWTSP();

        /* Validate the retrieve the tschannel ptr again using playback ts channel no */
        VALIDATE_DMX_TSCHANNEL_NO(device_no);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

        if(!shim_vdmx[dmx_group_no].ts_channel)
        {
            DEMUX_PES_DBG(FEATURE_PES_CONFIG,SHIM_LOG_ERROR, "Tschannel for %d demux id is not initialised,\
                Check for initialisation errors", dmx_group_no);
            DEMUX_PES_DBG(FEATURE_PES_CONFIG,LOG_FUNCTION_EXIT, "Returning NOT_OK");
            return NOT_OK;
        }

        retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
        if(retval != OK)
        {
            DEMUX_PES_DBG(FEATURE_PES_CONFIG, SHIM_LOG_ERROR, "dmx_tschannel_get_instance FAILED");
        }
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
    /* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_MW_CORE, pes_data_filter_id,&tpidfilter);
    if(retval != OK)
    {
        DEMUX_PES_DBG(FEATURE_PES_CONFIG, SHIM_LOG_ERROR, "dmx_tschannel_get_tpid_esfilter_from_ESfilterId FAILED");
    }

    if(tpidfilter)
    {
        /* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
        /* PURPOSE: Configure subtitle/teletext pid when descrambler connected in playback chain  */
#if defined (SHIM_ENABLE_DAI_SDK_SWTSP)|| defined (IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN )
        if (TRUE == is_live_xconn)
        {
            if ((dmx_tpid_get_pid (tpidfilter, &tpid_pid)) != OK)
            {
                DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_get_pid() Failed");
            }
            else
            {
                if ((shim_dai_swtsp_remove_remux_tpid (swtsp_rec_device_no, tpid_pid)) != OK)
                {
                    REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_dai_swtsp_remove_remux_tpid failed for pid %d", tpid_pid);
                }
            }
        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN  */
        /* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN  */

        retval = dmx_tpid_get_opened_es_filter(tpidfilter,&es_filter);
        if(retval != OK)
        {
            DEMUX_PES_DBG(FEATURE_PES_CONFIG, SHIM_LOG_ERROR, "dmx_tpid_get_opened_es_filter() FAILED");
        }
        retval = dmx_tschannel_get_sem(tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
        if(retval != OK)
        {
            DEMUX_PES_DBG(FEATURE_PES_CONFIG, SHIM_LOG_ERROR, "dmx_tschannel_get_sem() FAILED");
        }
        OSSemPend(filter_sem, 0, &err);

        retval = dmx_es_filter_get_consumers_run_status(es_filter, &cons_run_status);
        if ( OK != retval )
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_get_consumers_run_status FAILED");
        }
        if ( !(cons_run_status & SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING) )
        {
            retval = dmx_es_filter_start_stop_filter(es_filter, 0);
            if(retval != OK)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_start_stop_filter FAILED");
            }
            else
            {
                SHIM_FreePesFilterBuffer(es_filter );
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG,"Flushed PES buffer for ttxt");
            }
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"ESFILTER has to run since VBI Insertion is enabled");
        }
        cons_run_status &= (~SHIM_DMX_ESFILTER_CONSUMER_CORE_RUNNING);
        retval = dmx_es_filter_set_consumers_run_status(es_filter  ,cons_run_status);
        OSSemPost(filter_sem);

        if ( OK != retval )
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_set_consumers_run_status FAILED");
        }
        else
        {
            retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no,
                                         SHIM_DMX_FILTER_TYPE_ES_FILTER,
                                          SHIM_DMX_FILTER_CONSUMER_MW_CORE, pes_data_filter_id);
            if(retval != OK)
            {
                DEMUX_PES_DBG(FEATURE_PES_CONFIG,SHIM_LOG_ERROR, "dmx_tpid_resource_deallocate FAILED");
            }
        }
        shim_dmx_write_pes_fifo();
    }
    DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_EXIT, "retval %d", retval);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :    HDIDeallocatePesFilterXt()                             */
/*  DESCRIPTION :    Function deallocates a specific PES filter             */
/*  INPUTS      :    device_no    :    demux device number                  */
/*                   pes_data_filter_id :ID of PES data filter to deallocate*/
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers -1)   */
/*                   pes_data_filter_id : 0 to (number of data filter ids-1)*/
/*  OUTPUTS     :    None.                                                  */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   PARAMETER_ERROR                                        */
/*                   FILTER_NOT_ALLOCATED                                   */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDIDeallocatePesFilterXt(DEVICE_NO device_no,
                                    UBYTE pes_data_filter_id)
{
    int                     tschannel_no = 0, dmx_group_no = 0, retval;

    DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_ENTRY, "\nHDIDeallocatePesFilterXt\n :"
                      "vdemux_id          = %d\n"
                      "pes_data_filter_id = %d",
                       device_no, pes_data_filter_id);

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
       DEMUX_PES_DBG(FEATURE_PES_CONFIG,SHIM_LOG_ERROR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no,
                                  SHIM_DMX_FILTER_TYPE_ES_FILTER,
                                   SHIM_DMX_FILTER_CONSUMER_MW_CORE, pes_data_filter_id);
    if(retval != OK)
    {
        DEMUX_PES_DBG(FEATURE_PES_CONFIG,SHIM_LOG_ERROR, "dmx_tpid_resource_deallocate FAILED");
    }

    shim_dmx_write_pes_fifo();
    DEMUX_PES_DBG(FEATURE_PES_CONFIG,DMX_HDI_EXIT, "retval %d ",retval);
    return retval;
}

HDI_STATUS HDISHIM_RequestSectionAcquisitionXt (
                                            DEVICE_NO device_no,
                                            XCONNECTION xconnection,
                                            SECTION_FILTER_PARAMS *filter_params_p,
                                            USHORT  event_qualifier,
                                            TAG request_tag,
                                            TAG  *acquisition_tag_p)
{
#if (defined SHIM_RUNTIME_DEBUG_SUPPORT) || (defined SHIM_COMPILE_TIME_DEBUG_SUPPORT)
    uint32_t idx = 0;
    char dbg_buffer[200];
    uint32_t dbg_buf_length = 0;
#endif
    SHIM_DMX_TSCHANNEL     *LocalTsChannel = NULL;
    uint8_t section_bank_id = SHIM_INVALID_SECTION_BANK_ID;
    int maxval, temp_bank_id;
    int                     dmx_group_no = 0,tschannel_no = 0;
    SHIM_DMX_SECTION_FILTER      *section_filter = NULL;
    int                     retval, tag;

   DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_ENTRY,"Vdemux : %d \n"
                                                     "filter_params_p : %p \n"
                                                     "event_qualifier : %u\n"
                                                     "request_tag : %p\n"
                                                     "acquisition_tag_p : %p\n"
                                                     "xconnection %d\n",
                                                     device_no,filter_params_p,
                                                     event_qualifier,request_tag,
                                                     acquisition_tag_p,xconnection);
    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    VALIDATE_PARAM(filter_params_p);
    VALIDATE_PARAM(acquisition_tag_p);

#if (defined SHIM_RUNTIME_DEBUG_SUPPORT) || (defined SHIM_COMPILE_TIME_DEBUG_SUPPORT)
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG,"PID : %#x",filter_params_p->pid);
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG,"control_word : %#x",filter_params_p->control_word);


    for (idx = 0,dbg_buf_length=0;idx <DEMUX_SECT_FILTER_CONFIG_LENGTH;idx++)
    {
        dbg_buf_length += sprintf(dbg_buffer+dbg_buf_length,"%#x  ",filter_params_p->value[idx]);
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG,"Value : %s",dbg_buffer);

    for (idx = 0,dbg_buf_length=0;idx <DEMUX_SECT_FILTER_CONFIG_LENGTH;idx++)
    {
        dbg_buf_length += sprintf(dbg_buffer+dbg_buf_length,"%#x  ",filter_params_p->mode[idx]);
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG,"Mode : %s",dbg_buffer);

    for (idx = 0,dbg_buf_length=0;idx <DEMUX_SECT_FILTER_CONFIG_LENGTH;idx++)
    {
        dbg_buf_length += sprintf(dbg_buffer+dbg_buf_length,"%#x  ",filter_params_p->mask[idx]);
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG,"mask : %s",dbg_buffer);
#endif



     /*find dmx_group_no,tschannel_no from device_no*/
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "virtual_dmx_no %d, tschannel_no = %d, dmx_group_no = %d",device_no, tschannel_no,dmx_group_no);
    /*find tschannel*/
    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    LocalTsChannel = shim_vdmx[dmx_group_no].ts_channel + tschannel_no;

    if ( TRUE == LocalTsChannel ->isRouted )
    {
        if(shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE)
        {
            SHIM_DMX_TPID_FILTER *tpidfilter=NULL;

            /* pass pointer to the beginning of tpid list in the demux group as arg to the below function */
            tpidfilter = shim_vdmx[dmx_group_no].tpid_data;

            retval = dmx_tschannel_find_tpid(LocalTsChannel, SHIM_DMX_FILTER_TYPE_SECTION_FILTER, filter_params_p->pid, &tpidfilter);
            if(retval != OK)
            {
              DEMUX_DBG(FEATURE_DMX_TPID, DMX_MSG, "Warning dmx_tpid_find_tpid_in_tschannel() Failed May be first time pid set");
              retval = OK;
            }
            if(tpidfilter != NULL)
            {

                if(tpidfilter->sect_filter != NULL)
                {
                    DEMUX_DBG(FEATURE_DMX_TPID, DMX_LOW_MSG, " Tpid filter found, section bank id = %d ",tpidfilter->sect_filter->sect_filter->bank_id);
                    section_bank_id = tpidfilter->sect_filter->sect_filter->bank_id;
                    if(shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse >= shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_shim_section_filters)
                    {
                        DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "NO Section Filter Available in bank = %d", section_bank_id);
                        return NO_SECTION_FILTER;
                    }
                }
            }
            else
            {
                temp_bank_id = 0;
                section_bank_id = temp_bank_id;

                maxval = (shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_shim_section_filters - shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse);
                for(temp_bank_id = 1; temp_bank_id < shim_vdmx[dmx_group_no].total_sectionfilter_banks - 1; temp_bank_id++)
                {

                    if(maxval < (shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_shim_section_filters - shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse))
                    {
                        maxval = (shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_shim_section_filters - shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse);
                        section_bank_id = temp_bank_id;
                    }

                }
                if(maxval <= 0)
                {
                    section_bank_id = SHIM_INVALID_SECTION_BANK_ID;
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_TPID, DMX_LOW_MSG, "Bank chosen = %d, Max filters available in this bank = %d, Section filters in use = %d",section_bank_id, maxval,shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse);

                }
            }

        }

        /* section_bank_id is set to 0xFF i.e SHIM_INVALID_SECTION_BANK_ID when section banking is not supported and when there is no valid section bank available */
        retval = dmx_section_filter_open_buffAlloc(dmx_group_no,&section_filter, section_bank_id);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_open_buffAlloc() FAILED");
            return NO_SECTION_FILTER;
        }
        //check whether section filter is not null
        retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, filter_params_p->pid, SHIM_DMX_FILTER_TYPE_SECTION_FILTER,section_filter, &tag, xconnection);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_tpid_open_to_start_and_attach_filter() FAILED");
            if ((retval = dmx_section_filter_close(section_filter)) != OK )
            {
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_close() FAILED");
            }

            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d", retval);
            return NO_SECTION_FILTER;
        }
        //merge negative filering code
        retval = dmx_section_filter_setfilter_start_ex(section_filter, filter_params_p, event_qualifier, request_tag);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_setfilter_start() FAILED");

            if ((retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_SECTION_FILTER, SHIM_DMX_FILTER_CONSUMER_NONE, tag) ) != OK )
            {
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_tpid_resource_deallocate() FAILED");
            }

            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d", retval);
            return NO_SECTION_FILTER;
        }

        shim_dmx_write_section_fifo();
        *((int *)acquisition_tag_p) = tag;

        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "vdemux_id  = %d event_qualifier= %d acq tag: 0x%x pid:0x%x",
        device_no, event_qualifier, tag, filter_params_p->pid);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "TSChannel not routed device number:%d",device_no);
        retval = NO_SECTION_FILTER;
    }


	if((shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE) && (retval == OK))
    {
        shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse++;

	}

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d, acq tag: %d ", retval,tag);
    return retval;

}
#ifdef SHIM_BYPASS_OLD_INTERFACE

static int IsCRCRequired(UBYTE tableId)
{
    UBYTE crcEnabled=FALSE;

    switch(tableId)
    {
        case 0x70: /*TDT*/
        case 0x71: /*RST*/
        case 0x72: /*ST*/
        case 0x73: /*TOT*/
        case 0x7E: /*DST*/
            crcEnabled= FALSE;
            break;
        default:
            crcEnabled= TRUE;
            break;
    }
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "crcEnabled : %d",crcEnabled);
    return crcEnabled;
}
#endif /* SHIM_BYPASS_OLD_INTERFACE */


HDI_STATUS HDISHIM_RequestSectionAcquisitionXtEx
                                (
                                    DEVICE_NO          device_no,
                                    XCONNECTION        xconnection,
                                    SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                    ACQUISITION_PARAMS *acquisition_filter_params_p,
                                    USHORT             event_qualifier,
                                    TAG                request_tag,
                                    TAG                *acquisition_tag_p
                                )
{

    SHIM_DMX_SECTION_FILTER      *section_filter = NULL;
    int                     retval, tag;
    int                     dmx_group_no = 0,tschannel_no = 0;
    SHIM_DMX_TSCHANNEL     *LocalTsChannel = NULL;
    uint8_t section_bank_id = SHIM_INVALID_SECTION_BANK_ID;
    int maxval, temp_bank_id;

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_ENTRY, "vdemux_id          = %d\n"
                      "event_qualifier    = %d\n"
                      "request_tag        = %x\n"
                      "table id           = 0x%x\n"
                      "xconnection        = %d",
                       device_no, event_qualifier, request_tag,
                       sub_table_filter_params_p->table_id,xconnection);


#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT

	PL_EIT_CANNING_SECTION pl_eit_section;
    HDI_STATUS status = OK;
	/*Ignore EITPF table as we will be acquiring complete schedule through EITSC table*/
	if((sub_table_filter_params_p->table_id >= TABLEID_EITPF_FIRST) && (sub_table_filter_params_p->table_id <= TABLEID_EITPF_LAST))
	{
		*acquisition_tag_p = (void *)INVALID_SF_ACQUISTION_TAG;
		return status;
	}
	/*For EITSC, TDT, TOT table , post sections from our stored database instead of acquiring from RF stream*/

	if((((sub_table_filter_params_p->table_id >= TABLEID_EITSC_FIRST) && (sub_table_filter_params_p->table_id <= TABLEID_EITSC_LAST)) && (SECTIONS_TO_WRITE && WRITE_EIT_SECTION))
			|| ((sub_table_filter_params_p->table_id == TABLEID_TDT) && (SECTIONS_TO_WRITE && WRITE_TDT_SECTION))
			|| ((sub_table_filter_params_p->table_id == TABLEID_TOT) && (SECTIONS_TO_WRITE && WRITE_TOT_SECTION)) )
	{
		pl_eit_section.event_qualifier = event_qualifier;
		pl_eit_section.request_tag = request_tag;
		pl_eit_section.table_id = sub_table_filter_params_p->table_id;
		pl_eit_section.xconnection = xconnection;
		pl_eit_section.serv_id = sub_table_filter_params_p->table_id_extension_1;
		pl_eit_section.tsid = sub_table_filter_params_p->table_id_extension_2;
		pl_eit_section.onid = sub_table_filter_params_p->table_id_extension_3;
		pl_eit_section.section_acquisition_tag_index = SHIMGetFreeSlotForEITCanning(pl_eit_section.event_qualifier);
		status = post_sections(&pl_eit_section);
		* acquisition_tag_p =  (void *) (0xFFFF0000 | pl_eit_section.section_acquisition_tag_index);
		return status;
	}


#endif

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    VALIDATE_PARAM(sub_table_filter_params_p);
    VALIDATE_PARAM(acquisition_filter_params_p);
    VALIDATE_PARAM(acquisition_tag_p);

    if((sub_table_filter_params_p->sub_table_id_mask < EXTENSIONS_NONE) ||
    (sub_table_filter_params_p->sub_table_id_mask > EXTENSIONS_123))
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "TableId = %x subTableID mask=%d",
                        sub_table_filter_params_p->table_id,
                        sub_table_filter_params_p->sub_table_id_mask);
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }
    if((acquisition_filter_params_p->acquisition_mask < ACQUIRE_SUB_TABLE) ||
#ifdef NEGATIVE_FILTERING_SUPPORTED
        ( acquisition_filter_params_p->acquisition_mask > ACQUIRE_SUB_TABLE_VERSION_NEGATIVE))
#else
        ( acquisition_filter_params_p->acquisition_mask > ACQUIRE_SECTIONS_VERSION))
#endif /* NEGATIVE_FILTERING_SUPPORTED */
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"pid            =  %x\n"
                        "FirstSecNumber =  %d\n"
                        "LastSecNumber  =  %d\n"
                        "version number =  %d\n"
                        "acqu mask      =  %d",
                        acquisition_filter_params_p->pid,
                        acquisition_filter_params_p->first_section_number,
                        acquisition_filter_params_p->last_section_number,
                        acquisition_filter_params_p->version_number,
                        acquisition_filter_params_p->acquisition_mask);
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }

     /*find dmx_group_no,tschannel_no from device_no*/
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "virtual_dmx_no %d, tschannel_no = %d, dmx_group_no = %d",device_no, tschannel_no,dmx_group_no);
    /*find tschannel*/
    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    LocalTsChannel = shim_vdmx[dmx_group_no].ts_channel + tschannel_no;

    if ( TRUE == LocalTsChannel ->isRouted )
    {
        if(shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE)
        {
            SHIM_DMX_TPID_FILTER *tpidfilter=NULL;

            /* pass pointer to the beginning of tpid list in the demux group as arg to the below function */
            tpidfilter = shim_vdmx[dmx_group_no].tpid_data;

            retval = dmx_tschannel_find_tpid(LocalTsChannel, SHIM_DMX_FILTER_TYPE_SECTION_FILTER, acquisition_filter_params_p->pid, &tpidfilter);
            if(retval != OK)
            {
              DEMUX_DBG(FEATURE_DMX_TPID, DMX_MSG, "Warning dmx_tpid_find_tpid_in_tschannel() Failed May be first time pid set");
              retval = OK;
            }
            if(tpidfilter != NULL)
            {
                if(tpidfilter->sect_filter != NULL)
                {
                    DEMUX_DBG(FEATURE_DMX_TPID, DMX_LOW_MSG, " Tpid filter found, section bank id = %d ",tpidfilter->sect_filter->sect_filter->bank_id);
                    section_bank_id = tpidfilter->sect_filter->sect_filter->bank_id;
                    if(shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse >= shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_shim_section_filters)
                    {
                        DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "NO Section Filter Available in bank = %d", section_bank_id);
                        return NO_SECTION_FILTER;
                    }
                }

            }
            else
            {
                temp_bank_id = 0;
                section_bank_id = temp_bank_id;

                maxval = (shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_shim_section_filters - shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse);
                for(temp_bank_id = 1; temp_bank_id < shim_vdmx[dmx_group_no].total_sectionfilter_banks - 1; temp_bank_id++)
                {

                    if(maxval < (shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_shim_section_filters - shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse))
                    {
                       maxval = (shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_shim_section_filters - shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse);
                       section_bank_id = temp_bank_id;
                    }

                }
                if(maxval <= 0)
                {
                     section_bank_id = SHIM_INVALID_SECTION_BANK_ID;
                }
                else
                {
                     DEMUX_DBG(FEATURE_DMX_TPID, DMX_LOW_MSG, "Bank chosen = %d, Max filters available in this bank = %d, Section filters in use = %d",section_bank_id, maxval,shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse);

                }
            }

        }

        /* section_bank_id is set to 0xFF i.e SHIM_INVALID_SECTION_BANK_ID when section banking is not supported and when there is no valid section bank available */
        retval = dmx_section_filter_open_buffAlloc(dmx_group_no,&section_filter, section_bank_id);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_open_buffAlloc() FAILED");
            return NO_SECTION_FILTER;
        }
        //check whether section filter is not null
#ifndef SHIM_CONFIG_DEMUX_SHARING_SUPPORT
        retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, acquisition_filter_params_p->pid, SHIM_DMX_FILTER_TYPE_SECTION_FILTER,section_filter, &tag, 0);
#else
        retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, acquisition_filter_params_p->pid, SHIM_DMX_FILTER_TYPE_SECTION_FILTER,section_filter, &tag, xconnection);
#endif

        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_tpid_open_to_start_and_attach_filter() FAILED");
            if ((retval = dmx_section_filter_close(section_filter)) != OK )
            {
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_close() FAILED");
            }

            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d", retval);
            return NO_SECTION_FILTER;
        }
        //merge negative filering code
        retval = dmx_section_filter_setfilter_start(section_filter, sub_table_filter_params_p, acquisition_filter_params_p, event_qualifier, request_tag);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_setfilter_start() FAILED");

            if ((retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_SECTION_FILTER, SHIM_DMX_FILTER_CONSUMER_NONE, tag) ) != OK )
            {
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_tpid_resource_deallocate() FAILED");
            }

            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d", retval);
            return NO_SECTION_FILTER;
        }

        shim_dmx_write_section_fifo();
        *((int *)acquisition_tag_p) = tag;

        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "vdemux_id  = %d event_qualifier= %d acq tag: %d table id= 0x%x pid:0x%x",
        device_no, event_qualifier, tag, sub_table_filter_params_p->table_id, acquisition_filter_params_p->pid);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "TSChannel not routed device number:%d",device_no);
        retval = NO_SECTION_FILTER;
    }

    if((shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE) && (retval == OK))
    {
         shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse++;
    }

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d, acq tag: %d ", retval,tag);
    return retval;
}




HDI_STATUS HDIRequestSectionAcquisitionXt
                                (
                                    DEVICE_NO          device_no,
                                    SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                    ACQUISITION_PARAMS *acquisition_filter_params_p,
                                    USHORT             event_qualifier,
                                    TAG                request_tag,
                                    TAG                *acquisition_tag_p
                                )
{
#ifdef SHIM_BYPASS_OLD_INTERFACE

    SECTION_FILTER_PARAMS filter_params_p = {0};
    UBYTE MSB_BYTE, LSB_BYTE;
    int retval = OK;

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_ENTRY, "vdemux_id          = %d\n"
                  "event_qualifier    = %d\n"
                  "request_tag        = %x\n"
                  "table id           = 0x%x",
                   device_no, event_qualifier, request_tag,
                   sub_table_filter_params_p->table_id);



     if(IsCRCRequired(sub_table_filter_params_p->table_id))
    {
        filter_params_p.control_word =  DEMUX_SECTIONFILTER_CONTROL_CHECK_CRC;
    }

    filter_params_p.pid = acquisition_filter_params_p->pid;

   /* Only in case of Section acquisition we should set the first section number. */
    if((acquisition_filter_params_p->acquisition_mask == ACQUIRE_SECTIONS) ||
       (acquisition_filter_params_p->acquisition_mask == ACQUIRE_SECTIONS_VERSION)){
        filter_params_p.mask[4]    = 0xFF;
        filter_params_p.value[4]   = acquisition_filter_params_p->first_section_number;
    }
#ifdef NEGATIVE_FILTERING_SUPPORTED


	if (acquisition_filter_params_p->acquisition_mask != ACQUIRE_SUB_TABLE &&
	acquisition_filter_params_p->acquisition_mask != ACQUIRE_SECTIONS)
    {
        filter_params_p.mask[3]=0x3e;
        filter_params_p.mode[3]=0x3e;
        filter_params_p.value[3]=acquisition_filter_params_p->version_number;
        /*version number is 3rd to 7th bit of 3rd byte*/
        filter_params_p.value[3]= filter_params_p.value[3] <<1;
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "version no=%d",(filter_params_p.value[3] & 0x3e )>>1);
    }
#endif
    switch (sub_table_filter_params_p->sub_table_id_mask)
    {
        case EXTENSIONS_123:
            filter_params_p.mask[8] = 0xFF;
            filter_params_p.mask[9] = 0xFF;
            MSB_BYTE=sub_table_filter_params_p->table_id_extension_3>>8;
            LSB_BYTE=sub_table_filter_params_p->table_id_extension_3 & 0x00FF;
            memcpy(&(filter_params_p.value[8]),&MSB_BYTE,1);
            memcpy(&(filter_params_p.value[9]),&LSB_BYTE,1);
            /* No break here */
        case EXTENSIONS_12:
            filter_params_p.mask[6] = 0xFF;
            filter_params_p.mask[7] = 0xFF;
            MSB_BYTE=sub_table_filter_params_p->table_id_extension_2>>8;
            LSB_BYTE=sub_table_filter_params_p->table_id_extension_2 & 0x00FF;
            memcpy(&(filter_params_p.value[6]),&MSB_BYTE,1);
            memcpy(&(filter_params_p.value[7]),&LSB_BYTE,1);
            /* No break here */
        case EXTENSIONS_1:
            MSB_BYTE=sub_table_filter_params_p->table_id_extension_1>>8;
            LSB_BYTE=sub_table_filter_params_p->table_id_extension_1 & 0x00FF;
            memcpy(&(filter_params_p.value[1]),&MSB_BYTE,1);
            memcpy(&(filter_params_p.value[2]),&LSB_BYTE,1);
            filter_params_p.mask[1] = 0xFF;
            filter_params_p.mask[2] = 0xFF;
            /* No break here */
        case EXTENSIONS_NONE:
            filter_params_p.value[0]  = sub_table_filter_params_p->table_id;
            filter_params_p.mask[0] = 0xFF;
            break;
        default:
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_IMP_MSG, "Invalid subtable mask");
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_XIT, "Returning PARAMETER_ERROR");
            return PARAMETER_ERROR;
    }


retval =   HDISHIM_RequestSectionAcquisitionXt (
                                             device_no,
                                             0,
                                            &filter_params_p,
                                              event_qualifier,
                                             request_tag,
                                            acquisition_tag_p);

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d, acq tag: %d ", retval,*acquisition_tag_p);
    return retval;

#else

    SHIM_DMX_SECTION_FILTER      *section_filter = NULL;
    int                     retval, tag;
    int                     dmx_group_no = 0,tschannel_no = 0;
    SHIM_DMX_TSCHANNEL     *LocalTsChannel = NULL;
    uint8_t section_bank_id = SHIM_INVALID_SECTION_BANK_ID;
    int maxval, temp_bank_id;

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_ENTRY, "vdemux_id          = %d\n"
                      "event_qualifier    = %d\n"
                      "request_tag        = %x\n"
                      "table id           = 0x%x",
                       device_no, event_qualifier, request_tag,
                       sub_table_filter_params_p->table_id);

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    VALIDATE_PARAM(sub_table_filter_params_p);
    VALIDATE_PARAM(acquisition_filter_params_p);
    VALIDATE_PARAM(acquisition_tag_p);

    if((sub_table_filter_params_p->sub_table_id_mask < EXTENSIONS_NONE) ||
    (sub_table_filter_params_p->sub_table_id_mask > EXTENSIONS_123))
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "TableId = %x subTableID mask=%d",
                        sub_table_filter_params_p->table_id,
                        sub_table_filter_params_p->sub_table_id_mask);
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }
    if((acquisition_filter_params_p->acquisition_mask < ACQUIRE_SUB_TABLE) ||
#ifdef NEGATIVE_FILTERING_SUPPORTED
        ( acquisition_filter_params_p->acquisition_mask > ACQUIRE_SUB_TABLE_VERSION_NEGATIVE))
#else
        ( acquisition_filter_params_p->acquisition_mask > ACQUIRE_SECTIONS_VERSION))
#endif /* NEGATIVE_FILTERING_SUPPORTED */
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR,"pid            =  %x\n"
                        "FirstSecNumber =  %d\n"
                        "LastSecNumber  =  %d\n"
                        "version number =  %d\n"
                        "acqu mask      =  %d",
                        acquisition_filter_params_p->pid,
                        acquisition_filter_params_p->first_section_number,
                        acquisition_filter_params_p->last_section_number,
                        acquisition_filter_params_p->version_number,
                        acquisition_filter_params_p->acquisition_mask);
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }

     /*find dmx_group_no,tschannel_no from device_no*/
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_LOW_MSG, "virtual_dmx_no %d, tschannel_no = %d, dmx_group_no = %d",device_no, tschannel_no,dmx_group_no);
    /*find tschannel*/
    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    LocalTsChannel = shim_vdmx[dmx_group_no].ts_channel + tschannel_no;

    if ( TRUE == LocalTsChannel ->isRouted )
    {
        if(shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE)
        {
            SHIM_DMX_TPID_FILTER *tpidfilter=NULL;

            /* pass pointer to the beginning of tpid list in the demux group as arg to the below function */
            tpidfilter = shim_vdmx[dmx_group_no].tpid_data;

            retval = dmx_tschannel_find_tpid(LocalTsChannel, SHIM_DMX_FILTER_TYPE_SECTION_FILTER, acquisition_filter_params_p->pid, &tpidfilter);
            if(retval != OK)
            {
              DEMUX_DBG(FEATURE_DMX_TPID, DMX_MSG, "Warning dmx_tpid_find_tpid_in_tschannel() Failed May be first time pid set");
              retval = OK;
            }
            if(tpidfilter != NULL)
            {
                if(tpidfilter->sect_filter != NULL)
                {
                    DEMUX_DBG(FEATURE_DMX_TPID, DMX_LOW_MSG, " Tpid filter found, section bank id = %d ",tpidfilter->sect_filter->sect_filter->bank_id);
                    section_bank_id = tpidfilter->sect_filter->sect_filter->bank_id;
                    if(shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse >= shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_shim_section_filters)
                    {
                        DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "NO Section Filter Available in bank = %d", section_bank_id);
                        return NO_SECTION_FILTER;
                    }
                }

            }
            else
            {
                temp_bank_id = 0;
                section_bank_id = temp_bank_id;

                maxval = (shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_shim_section_filters - shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse);
                for(temp_bank_id = 1; temp_bank_id < shim_vdmx[dmx_group_no].total_sectionfilter_banks - 1; temp_bank_id++)
                {

                    if(maxval < (shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_shim_section_filters - shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse))
                    {
                       maxval = (shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_shim_section_filters - shim_vdmx[dmx_group_no].section_filter_bank[temp_bank_id].num_section_filters_inuse);
                       section_bank_id = temp_bank_id;
                    }

                }
                if(maxval <= 0)
                {
                     section_bank_id = SHIM_INVALID_SECTION_BANK_ID;
                }
                else
                {
                     DEMUX_DBG(FEATURE_DMX_TPID, DMX_LOW_MSG, "Bank chosen = %d, Max filters available in this bank = %d, Section filters in use = %d",section_bank_id, maxval,shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse);

                }
            }

        }

        /* section_bank_id is set to 0xFF i.e SHIM_INVALID_SECTION_BANK_ID when section banking is not supported and when there is no valid section bank available */
        retval = dmx_section_filter_open_buffAlloc(dmx_group_no,&section_filter, section_bank_id);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_open_buffAlloc() FAILED");
            return NO_SECTION_FILTER;
        }
        //check whether section filter is not null
        retval = dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no, acquisition_filter_params_p->pid, SHIM_DMX_FILTER_TYPE_SECTION_FILTER,section_filter, &tag, 0);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_tpid_open_to_start_and_attach_filter() FAILED");
            if ((retval = dmx_section_filter_close(section_filter)) != OK )
            {
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_close() FAILED");
            }

            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d", retval);
            return NO_SECTION_FILTER;
        }
        //merge negative filering code
        retval = dmx_section_filter_setfilter_start(section_filter, sub_table_filter_params_p, acquisition_filter_params_p, event_qualifier, request_tag);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_section_filter_setfilter_start() FAILED");

            if ((retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_SECTION_FILTER, SHIM_DMX_FILTER_CONSUMER_NONE, tag) ) != OK )
            {
                DEMUX_DBG(FEATURE_DMX_SECT_FILTER, DMX_ERR, "dmx_tpid_resource_deallocate() FAILED");
            }

            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d", retval);
            return NO_SECTION_FILTER;
        }

        shim_dmx_write_section_fifo();
        *((int *)acquisition_tag_p) = tag;

        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "vdemux_id  = %d event_qualifier= %d acq tag: %d table id= 0x%x pid:0x%x",
        device_no, event_qualifier, tag, sub_table_filter_params_p->table_id, acquisition_filter_params_p->pid);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "TSChannel not routed device number:%d",device_no);
        retval = NO_SECTION_FILTER;
    }

    if((shim_vdmx[dmx_group_no].is_section_bank_supported == TRUE) && (retval == OK))
    {
         shim_vdmx[dmx_group_no].section_filter_bank[section_bank_id].num_section_filters_inuse++;
    }

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d, acq tag: %d ", retval,tag);
    return retval;
#endif
}

/****************************************************************************/
/*  FUNCTION    :    HDICancelSectionAcquisitionXt()                        */
/*  DESCRIPTION :    This function allow to cancel a request previously made*/
/*                   subtable acquition table                               */
/*  INPUTS      :    devive_no        :    demux number to be configured    */
/*                   acquisiton_tag    :    Identification of tag for which */
/*                                      acquisition to be cancelled         */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers -1)   */
/*  OUTPUTS     :    None.                                                  */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   PARAMETER_ERROR                                        */
/*                   NO_ACQUISITION                                         */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDICancelSectionAcquisitionXt(DEVICE_NO device_no,
                                        TAG acquisition_tag)
{
    int retval, tag, tschannel_no=0, dmx_group_no=0;
    SHIM_DMX_TSCHANNEL *LocalTsChannel = NULL;

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_ENTRY, "vdemux_id          =   %d\n"
                      "acquisition_tag        = 0x%x",
                       device_no, acquisition_tag);
#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT
	UBYTE err;
	UBYTE index1 = 0;
	if(((ULONG)acquisition_tag & 0xFFFF0000) != 0)
	{
		index1 =  (UBYTE) ( (ULONG) acquisition_tag & 0x000000FF);
		OSSemPend (eit_canning_sem, OS_NO_TIMEOUT, &err);

		section_event_qualifier[index1] = 0;
		section_acquisition_index[index1] = 0;

		OSSemPost(eit_canning_sem);
		return OK;
	}

#endif

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);
    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "tschannel_no %d dmx_group_no %d",tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

   LocalTsChannel = shim_vdmx[dmx_group_no].ts_channel + tschannel_no;

   if ( TRUE == LocalTsChannel ->isRouted )
   {
    #ifdef ENABLE_LP64_SUPPORT
        tag = ((intptr_t)acquisition_tag);
	#else
		tag = ((int)acquisition_tag);
	#endif

        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_MSG, "acq tag: 0x%x ",tag);
        retval = dmx_tpid_resource_deallocate(dmx_group_no, tschannel_no,
                                  SHIM_DMX_FILTER_TYPE_SECTION_FILTER,
                                  SHIM_DMX_FILTER_CONSUMER_MW_CORE,tag);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "dmx_tpid_resource_deallocate FAILED.. retval %d",retval);
        }
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_ERR, "TSChannel is not routed device no:%d",device_no);
        retval = NO_XCONNECTION;
    }

    DEMUX_DBG(FEATURE_DMX_SECT_FILTER,DMX_HDI_EXIT, "retval %d",retval);
    return retval;
}


HDI_STATUS dmx_get_audio_pid(SHIM_DMX_TSCHANNEL *tschannel, int dmx_group_no, int *pid)
{
    int retval = OK;
    SHIM_DMX_TPID_FILTER *tpidfilter = NULL;
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_NTRY, " ");

    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER, -1, &tpidfilter);

    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tschannel_get_audio_pid() FAILED");
    }

    if(tpidfilter != NULL)
    {
        retval = dmx_tpid_get_pid(tpidfilter, pid);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tpid_get_audio_pid() FAILED");
        }
    }
    else
    {
        *pid = -1;
    }
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_XIT, "returning from dmx_get_audio_pid");
    return retval;
}


HDI_STATUS HDISetEncryptionMode(DEVICE_NO demux_device, SCRAMBLE_MODE mode)
{
    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_HDI_ENTRY, "");
    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_HDI_EXIT, "");
    return OK;
}

#ifndef SHIM_NSK_2_0_SUPPORT
static HDI_STATUS SHIM_AllocateICAMdevice(XCONNECTION xconnection,
                                          PRODUCER_DEV_TYPE prod_type,
                                          DEVICE_NO prod_device,
                                          CONSUMER_DEV_TYPE cons_type,
                                          int dmx_group_no,
                                          SHIM_DMX_TSCHANNEL *tschannel)
{
    HDI_STATUS retval = OK;
    int iCamDevCnt = 0;
    int t_cons_type = cons_type;

/*
Basically EMM filtering happens via icam or section filtering. In boxes where SHIM_CONFIG_NON_ICAM_EMM macro is enabled would be where icam is not used and section filtering is used for EMM filtering.
In the existing implementation shim allocated icam for each xcon irrespective of this macro enabled or not. But  there is  in no need to allocate ICAM if EMM filtering  happends via section filtering and not icam.

So if SHIM_CONFIG_NO_ICAM_FOR_NULL_XCON macro is enabled icam will no longer be allocated to the EMM filtering xcon, basically it would be NULL xcon. If EMM filtering is shared with live/record icam will be allocated for that xcon anyways.

As and when any one requires we can enable this macro and hopefully as many are moving to new chipsets with NSK2.0 this may not be required in future for projects.
*/

    /* We do not allocate ICAM device for LDAI_SCD xconnection since there
       is no scrambling involved and also CORE does not use LDAI_SCD as
       global/common SI tables xcon */
    if ((t_cons_type != CDT_PES_FILTER) /* SCD xconnection does not use ICAM */
#ifdef SHIM_CONFIG_NO_ICAM_FOR_NULL_XCON
       && (t_cons_type != CDT_UNSPECIFIED)  /* NULL xconnection */
#endif
       )
    {
        /* Reserve an icam group */
        /*This customization should be removed and handled properly in the future */
#ifdef SHIM_CONFIG_DYNAMIC_ICAM_ALLOCATION
        for(iCamDevCnt = 0; iCamDevCnt < MAX_NUM_ICAM_GROUPS; ++iCamDevCnt)
        {
            if(shim_vdmx[dmx_group_no].icam_data[iCamDevCnt].userCount == 0)
            {
                    break;
            }
        }

        if(iCamDevCnt == MAX_NUM_ICAM_GROUPS)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "All icam groups are allocated", prod_type);
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
            return HARDWARE_RESTRICTION;
        }
        else
        {
            tschannel->icam_device_group_id = iCamDevCnt;
            shim_vdmx[dmx_group_no].icam_data[iCamDevCnt].userCount = 1;
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG,"allocated icamdevcnt:%d cons type:%d",iCamDevCnt,t_cons_type);
        }
#elif !defined (SHIM_CONFIG_DUAL_MODE_CABLE_ATSC_T_TUNER_SUPPORT) \
        && !defined (ZAPPER_SECOND_DEMUX_USED) \
        && !defined (PVR_SUPPORTED) \
        &&  !(defined (SAT_FRONTEND_SUPPORTED) \
        && defined( TERRESTRIAL_FRONTEND_SUPPORTED ))
        if(shim_vdmx[dmx_group_no].icam_data[0].userCount == 0)
        {
            tschannel->icam_device_group_id = 0;
            shim_vdmx[dmx_group_no].icam_data[0].userCount = 1;
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_IMP_MSG, "icam group 0 allocated ");
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "IcamGroup allocation Failed for live demux");
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
            return HARDWARE_RESTRICTION;
        }
#else
        if((t_cons_type == CDT_DECODER) || (t_cons_type == CDT_DECODER_TO_DRM_TO_NETWORK) || (t_cons_type == CDT_DECODER_TO_DRM_TO_FILE))
        {
            if(shim_vdmx[dmx_group_no].icam_data[0].userCount == 0)
            {
                tschannel->icam_device_group_id = 0;
                shim_vdmx[dmx_group_no].icam_data[0].userCount = 1;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_IMP_MSG,
                          "icam group 0 allocated for tschannel %p in dmx_group_no %d",
                          tschannel, dmx_group_no);
            }
            else
            {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "IcamGroup allocation Failed for live demux");
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
                    return HARDWARE_RESTRICTION;
            }
        }
        else
        {
            for(iCamDevCnt = 1; iCamDevCnt < MAX_NUM_ICAM_GROUPS; ++iCamDevCnt)
            {
                if(shim_vdmx[dmx_group_no].icam_data[iCamDevCnt].userCount == 0)
                {
                    break;
                }
            }
            if(iCamDevCnt == MAX_NUM_ICAM_GROUPS)
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "All icam groups are allocated", prod_type);
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
                return HARDWARE_RESTRICTION;
            }
            else
            {
                tschannel->icam_device_group_id = iCamDevCnt;
                shim_vdmx[dmx_group_no].icam_data[iCamDevCnt].userCount = 1;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG,
                          "allocated icamdevcnt:%d cons type:%d for tschannel %p in dmx_group_no %d",
                          iCamDevCnt, t_cons_type, tschannel, dmx_group_no);
            }
        }

#endif/*!defined (ZAPPER_SECOND_DEMUX_USED) && !defined (PVR_SUPPORTED) &&  ! (defined ( SAT_FRONTEND_SUPPORTED ) && defined( TERRESTRIAL_FRONTEND_SUPPORTED ))*/
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG,"XCON %u: cons_type %d so not allocating icam device",
                  xconnection, t_cons_type);
        tschannel->icam_device_group_id = SHIM_INVALID_ICAM_DEVICE_GROUP_ID;
    }

    return retval;
}
#endif /* !SHIM_NSK_2_0_SUPPORT */

/****************************************************************************/
/*  FUNCTION         :    SHIM_ResetICAMdeviceUserInfo()                        */
/*  DESCRIPTION   :    This function allow to reset the ICAM allocated to a particular tschannel*/
/*  INPUTS             :    SHIM_DMX_TSCHANNEL *tschannel, int dmx_group_no    */
/*  OUTPUTS          :    None.                                                  */
/*  RETURNS          :    HDI_STATUS                                        */
/*                               OK - Success.                                      */
/*                               NOT_OK                                               */
/*  Called By    :          Inside SHIM                                          */
/****************************************************************************/
HDI_STATUS SHIM_ResetICAMdeviceUserInfo( SHIM_DMX_TSCHANNEL *tschannel, int dmx_group_no )
{
   HDI_STATUS   Status = OK;

   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY, "tschannel:0x%x dmx_group_no:%d",tschannel,dmx_group_no);

#ifndef SHIM_NSK_2_0_SUPPORT
   if(tschannel->icam_device_group_id != SHIM_INVALID_ICAM_DEVICE_GROUP_ID)
   {
      if (  (NULL != tschannel)  && ( dmx_group_no < MAX_NUM_DEMUX_GROUPS) )
      {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG,
                    "Reset ICAM user success icam_device_group_id:%d tschannel:0x%x dmx_group_no:%d",
                    tschannel->icam_device_group_id, tschannel, dmx_group_no);
          shim_vdmx[dmx_group_no].icam_data[tschannel ->icam_device_group_id].userCount = 0;
          tschannel->icam_device_group_id = SHIM_INVALID_ICAM_DEVICE_GROUP_ID;
      }
      else
      {
          DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Reset ICAM user failed tschannel:0x%x dmx_group_no:%d",tschannel,dmx_group_no);
          Status = NOT_OK;
      }
   }
   else
   {
       DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG, " tschannel->icam_device_group_id =  0x%x", tschannel->icam_device_group_id);
   }
#endif /* !SHIM_NSK_2_0_SUPPORT */
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "status:%d  ",Status);
    return Status;
}
/****************************************************************************/
/*  FUNCTION         :    IsPidSet()                        */
/*  DESCRIPTION   :    This function allow to check if valid PID is set before starting the decoders*/
/*  INPUTS             :    DEVICE_NO device_no,UBYTE decoder*/
/*  OUTPUTS          :    None.                                                  */
/*  RETURNS          :    int                                        */
/*                               OK - Success.                                      */
/*                               NOT_OK                                               */
/*  Called By    :          Inside SHIM                                          */
/****************************************************************************/
bool IsPidSet(DEVICE_NO device_no, UBYTE decoder)
{
    int tschannel_no = 0, dmx_group_no = 0;
    int retval=OK;
    SHIM_DMX_TSCHANNEL  *tschannel = NULL;
    SHIM_DMX_TPID_FILTER *tpid_data = NULL;
    SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type;/*variable to hold filter consumer type*/
    bool pidSet = FALSE;
    int found;
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY,"Demux No:%d  decoder:%d",device_no,decoder);

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
    if(retval!=OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,"dmx_tschannel_get_instance failed with retval=%d",retval);
        return pidSet;
    }

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    if (XCIsLiveSubstitutionAvailable (tschannel->xconn))
    {
        /* Reset the value here and retrieve again using playback ts channel */
        tschannel_no = 0;
        dmx_group_no = 0;
        tschannel    = NULL;

        device_no = SHIM_GetReservedDemuxForLiveViaSWTSP();

        /* Validate the retrieve the tschannel ptr again using playback ts channel no */
        VALIDATE_DMX_TSCHANNEL_NO(device_no);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

        retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
        if(retval!=OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,"dmx_tschannel_get_instance failed with retval=%d",retval);
            return pidSet;
        }
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

    /* BEGIN_IRIS_LIVE_SWTSP */
    /* PURPOSE: To switch to playback ts channel for iris swtsp live  */
#ifdef IRIS_LIVE_SWTSP
    SHIM_Iris_GetPlaybackTschannel(tschannel->xconn, &tschannel);
#endif /*IRIS_LIVE_SWTSP */
        /* END_IRIS_LIVE_SWTSP */


    switch(decoder)
    {
        case AUDIO_DECODER:
            filter_cons_type=SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER;
            break;
        case VIDEO_DECODER:
            filter_cons_type=SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER;
            break;
        default :
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,"Invalid decoder :%d",decoder);
            return pidSet;
    }

    tpid_data = shim_vdmx[dmx_group_no].tpid_data;

    retval = dmx_tschannel_find_consumer_type(tschannel,filter_cons_type, &tpid_data,&found);
    if (retval == OK  && found == TRUE)
    {
        pidSet=TRUE;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG,"Filter consumer type not found");
    }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"Status  :%d",pidSet);
    return pidSet;
}


HDI_STATUS SHIM_ConfigureChunkInput  ( SHIM_DMX_TSCHANNEL  *tschannel,
                                                                            DEVICE_NO vdemux_id,
                                                                            XCONNECTION xconnection,
                                                                            PRODUCER_DEV_TYPE prod_type,
                                                                            DEVICE_NO prod_device,
                                                                            CONSUMER_DEV_TYPE cons_type,
                                                                            DEVICE_NO cons_device )
{
    HDI_STATUS retval = OK,temp_rval;
    int tschannel_no = 0,dmx_group_no = 0;
    int chunkinput_index = -1;
    DEVICE_NO  device_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;


    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY," ");

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);




   if( OK != COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no) )
   {
      PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "COREResolveXconnectionXt failed for xconn %x", xconnection);
   }

    do
    {
#ifndef    SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        if(!(tschannel->hdi_caps_mask & (DMC_HDPLAYBACK << prod_device)))
#else /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
	 if(!(tschannel->hdi_caps_mask & (DMCX_HDPLAYBACK)))
#endif
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "Prod Device id %d is not supported", prod_device);
            DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
            retval = HARDWARE_RESTRICTION;
            break;
        }
        else
        {
            char        chunk_path[NDS_MAX_DEV_LENGTH];
            DeviceName  source;
            SHIM_HDI2MS_XCONN_DEVICE_INFO xconn_devices_info;


            xconn_devices_info.producer = prod_device;
            xconn_devices_info.demux    = vdemux_id;
            xconn_devices_info.consumer = cons_device;
            xconn_devices_info.prod_dev_type = prod_type;
            xconn_devices_info.cons_dev_type = cons_type;



            chunkinput_index = SHIM_GetFreeChunkInputByTschannel(dmx_group_no, tschannel_no);

            if ( -1 != chunkinput_index )
            {
                sprintf(chunk_path, "%s%d%s%d", DEMUX_DEVICE_NAME, dmx_group_no, CHUNK_INPUT
                    , shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id);

                shim_vdmx[dmx_group_no].ts_channel[tschannel_no].chunk_input_hw_id = shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id;
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                    "Failed to get free chunkinput for xconnection:%d dmx_group_no:%d tschannel_no:%d ",xconnection,dmx_group_no,tschannel_no );
                retval = NOT_OK;
                break;
            }

            /*For transcoding two times prepare item should be called so ,second time for sending DRM */
            if (( CDT_DECODER_TO_DRM_TO_NETWORK == x_cons_type )
                || ( CDT_DECODER_TO_DRM_TO_FILE == x_cons_type )
#ifdef SHIM_PVR_WITH_DRM
                || ( CDT_DECODER == x_cons_type )
#endif
            )
            {
               xconn_devices_info .prepareItemCount = 1;
            }

            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                "XConn Device Info : XConn = %d Prod = %d Cons = %d Demux = %d CT = %d PT = %d prepareitemcount:%d",
                                                xconnection,
                                                xconn_devices_info.producer,
                                                xconn_devices_info.consumer,
                                                xconn_devices_info.demux,
                                                xconn_devices_info.cons_dev_type,
                                                xconn_devices_info.prod_dev_type,
                                                xconn_devices_info .prepareItemCount);

            retval = HDI2MSPrepareItem(xconnection, xconn_devices_info);
            if(retval != OK)
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "HDI2MSPrepareItem returned status %d",retval);
                break;
            }
            else
            {

                /* Open and attach the ts channel */
                source.name     = chunk_path;
                /* device name length should be  passed always including null character as per CDI spec*/
                source.length   = strlen(chunk_path) + 1;
                if(dmx_tschannel_open_attach(dmx_group_no, tschannel_no, xconnection, DEMUX_TS_MODE_MPEG,
                                               &source) != SHIM_DMX_OK)
                {
                    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "Error in opening and configuring the TSChannel");
                    DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
                    retval = NOT_OK;
                    break;
                }
            }
        }
    }
    while(0);

     if ( retval != OK)
     {
        temp_rval = SHIM_ResetICAMdeviceUserInfo( tschannel, dmx_group_no );
        if ( OK != temp_rval )
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"SHIM_ResetICAMdeviceUserInfo failed tschannel:0x%x  dmx group no:%d",tschannel,dmx_group_no);
        }

        if ( -1 != chunkinput_index )
        {
            shim_vdmx[dmx_group_no].ts_channel[tschannel_no].chunk_input_hw_id = -1;
            shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].Isused = FALSE;
        }
        return retval;
     }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"Status  :%d",retval);

   return retval;
}

#ifdef SHIM_USBCAM_DEVICE_SUPPORT
HDI_STATUS SHIM_ConfigureChunkInput_USBCAM  ( SHIM_DMX_TSCHANNEL  *tschannel,
                                                                            DEVICE_NO vdemux_id,
                                                                            XCONNECTION xconnection,
                                                                            PRODUCER_DEV_TYPE prod_type,
                                                                            DEVICE_NO prod_device,
                                                                            CONSUMER_DEV_TYPE cons_type,
                                                                            DEVICE_NO cons_device )
{
    HDI_STATUS retval = OK,temp_rval;
    int tschannel_no = 0,dmx_group_no = 0;
    int chunkinput_index = -1;
    DEVICE_NO  device_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;


    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY," ");

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);


   if( OK != COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no) )
   {
      PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "COREResolveXconnectionXt failed for xconn %x", xconnection);
   }

    do
    {
    
        if(!(tschannel->hdi_caps_mask & (DMCX_HDPLAYBACK)))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "Prod Device id %d is not supported", prod_device);
            DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning HARWARE_RESTRICTION");
            retval = HARDWARE_RESTRICTION;
            break;
        }
        else
        {
            char        chunk_path[NDS_MAX_DEV_LENGTH];
            DeviceName  source;
            SHIM_HDI2MS_XCONN_DEVICE_INFO xconn_devices_info;


            xconn_devices_info.producer = prod_device;
            xconn_devices_info.demux    = vdemux_id;
            xconn_devices_info.consumer = cons_device;
            xconn_devices_info.prod_dev_type = prod_type;
            xconn_devices_info.cons_dev_type = cons_type;

            chunkinput_index = SHIM_GetFreeChunkInputByTschannel(dmx_group_no, tschannel_no);

            if ( -1 != chunkinput_index )
            {
                sprintf(chunk_path, "%s%d%s%d", DEMUX_DEVICE_NAME, dmx_group_no, CHUNK_INPUT
                    , shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id);

                shim_vdmx[dmx_group_no].ts_channel[tschannel_no].chunk_input_hw_id = shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].chunk_input_hardware_id;
            }
            else
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                    "Failed to get free chunkinput for xconnection:%d dmx_group_no:%d tschannel_no:%d ",xconnection,dmx_group_no,tschannel_no );
                retval = NOT_OK;
                break;
            }



            /* Open and attach the ts channel */
            source.name     = chunk_path;
            /* device name length should be  passed always including null character as per CDI spec*/
            source.length   = strlen(chunk_path) + 1;
            if(dmx_tschannel_open_attach(dmx_group_no, tschannel_no, xconnection, DEMUX_TS_MODE_MPEG,
                                           &source) != SHIM_DMX_OK)
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "Error in opening and configuring the TSChannel");
                DMX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
                retval = NOT_OK;
                break;
            }
         }
    }
    while(0);

    if ( retval != OK)
    {
       if ( -1 != chunkinput_index )
       {
           shim_vdmx[dmx_group_no].ts_channel[tschannel_no].chunk_input_hw_id = -1;
           shim_vdmx[dmx_group_no].chunk_input_device[chunkinput_index].Isused = FALSE;
       }
       return retval;
    }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"Status  :%d",retval);

   return retval;
}
#endif

DEVICE_NO SHIM_GetTypeMapIndex ( PRODUCER_DEV_TYPE prod_type,int prod_device )
{
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    FRONTEND_TYPE type;
    DEVICE_NO feIndex = -1;
#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    DEVICE_NO device_num = -1;

	DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY,"");

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING

    if(prod_type == PDT_SATFRONTEND)
    {
        type = SHIM_SATELLITE_FE;
    }
    else if(prod_type == PDT_CABLEFRONTEND)
    {
        type = SHIM_CABLE_FE;
    }
    else
    {
        type = SHIM_TERRESTRIAL_FE;
    }


    for(device_num=0;device_num<SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS;device_num++)
    {

        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG,
                "type[%d] typeMap.type[%d] device_num[%d] prod_device[%d] indexWithinFEType[%d]\n",
                type, typeMap[device_num].type, device_num, prod_device,typeMap[device_num].indexWithinFEType);

        if (type & typeMap[device_num].type)
        {
            switch(type)
            {
                case SHIM_SATELLITE_FE:
                    feIndex = (typeMap[device_num].indexWithinFEType & SHIM_BYTE_MASK_FE_INDEX);
                    break;
                case SHIM_CABLE_FE:
                    feIndex = ((typeMap[device_num].indexWithinFEType >> SHIM_CABLE_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX);
                    break;
                case SHIM_TERRESTRIAL_FE:
                    feIndex = ((typeMap[device_num].indexWithinFEType >> SHIM_TERRESTRIAL_FE_INDEX_POSITION) & SHIM_BYTE_MASK_FE_INDEX);
                    break;

                case SHIM_INVALID_FE:
                default:
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                            "Invalid type[%d]! typeMap.type[%d] device_num[%d] prod_device[%d] indexWithinFEType[%d]\n",
                            type, typeMap[device_num].type, device_num, prod_device,typeMap[device_num].indexWithinFEType);

                    break;
            }

            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG,
                    "feIndex[%d] device_num[%d] type[%d] prod_device[%d]\n", feIndex, device_num,type, prod_device );

            if (prod_device == feIndex)
            {

                 DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "tuner_device_no[%d] type[%d] typeMap[%d].type:[%d]",
                    type, device_num, typeMap[device_num].type);

                 break;
            }
        }
        else
        {
             DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "TYPE is not matched!! type[%d] device_num[%d]typeMap.type:[%d]",
                type, device_num, typeMap[device_num].type);
        }
         }
        if ( SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS == device_num )
        {
           device_num = -1;
           DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"(WARN)Not able to find the tuner,ignore if MEMORY FRONT END");
        }
#else
    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG,
                    " gTunerInfo.fe_type[%d] device_num[%d] prod_device[%d] active_fe_type[%d]\n",
                     gTunerInfo[device_num].fe_type, device_num, prod_device,gTunerInfo[device_num].active_fe_type);

            switch(prod_type)
                {
                case PDT_SATFRONTEND:
                case PDT_CABLEFRONTEND:
                case PDT_DTTVFRONTEND:
                    device_num = prod_device;
                        break;

                    default:
                    device_num = -1;
                        break;
                }
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_LOW_MSG,
                        "device_num[%d] prod_device[%d]\n",device_num, prod_device );
#endif

	DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"");

    return device_num;
}


int SHIM_GetFreeChunkInputByTschannel( int demux_group, int tschannel_no )
{
    int chunkinputindex = -1;

#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
	uint8_t mem_fe_id;
    	uint8_t i;

#endif   /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
  DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY,"demux_group:%d tschannel_no:%d",demux_group, tschannel_no);
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
  if(shim_vdmx[demux_group].ts_channel[tschannel_no].hdi_caps_mask & SHIM_CHUNKINPUT_MASK)
  {
        do
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,SHIM_LOG_DEBUG_HIGH," hdi_caps_maks = 0x%x , DMC_MEMORY_FRONTEND_0 = 0x%x , DMC_MEMORY_FRONTEND_1 = 0x%x,DMC_MEMORY_FRONTEND_2 = 0x%x , DMC_MEMORY_FRONTEND_3 = 0x%x ", shim_vdmx[demux_group].ts_channel[tschannel_no].hdi_caps_mask, DMC_MEMORY_FRONTEND_0, DMC_MEMORY_FRONTEND_1, DMC_MEMORY_FRONTEND_2,DMC_MEMORY_FRONTEND_3);

            /*Get the supported chunkinput for the tschannel*/
            if ( shim_vdmx[demux_group].ts_channel[tschannel_no].hdi_caps_mask & DMC_MEMORY_FRONTEND_0 )
            {
                if ( FALSE == shim_vdmx[demux_group].chunk_input_device[0].Isused )
                {
                    shim_vdmx[demux_group].chunk_input_device[0].Isused = TRUE;
                    chunkinputindex = 0;
                    break;
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_WARN,"chunkinput0 is under use already");
                }
            }

            if ( shim_vdmx[demux_group].ts_channel[tschannel_no].hdi_caps_mask & DMC_MEMORY_FRONTEND_1 )
            {
                if ( FALSE == shim_vdmx[demux_group].chunk_input_device[1].Isused )
                {
                    shim_vdmx[demux_group].chunk_input_device[1].Isused= TRUE;
                    chunkinputindex = 1;
                    break;
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_WARN,"chunkinput1 is under use already");
                }
            }

            if ( shim_vdmx[demux_group].ts_channel[tschannel_no].hdi_caps_mask & DMC_MEMORY_FRONTEND_2 )
            {
                if ( FALSE == shim_vdmx[demux_group].chunk_input_device[2].Isused )
                {
                    shim_vdmx[demux_group].chunk_input_device[2].Isused= TRUE;
                    chunkinputindex = 2;
                    break;
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_WARN,"chunkinput2 is under use already");
                }
            }
            if ( shim_vdmx[demux_group].ts_channel[tschannel_no].hdi_caps_mask & DMC_MEMORY_FRONTEND_3 )
            {
                if ( FALSE == shim_vdmx[demux_group].chunk_input_device[3].Isused )
                {
                    shim_vdmx[demux_group].chunk_input_device[3].Isused= TRUE;
                    chunkinputindex = 3;
                    break;
                }
                else
                {
                    DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_WARN,"chunkinput3 is under use already");
                }
            }
            /*Add other masks also below if HDI interface is enhanced*/
        }
        while (0);
  }
  #else        /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
  	if(shim_vdmx[demux_group].ts_channel[tschannel_no].hdi_caps_mask& DMCX_MEMORY_FRONTEND)
	{
		for(i=0;i<shim_vdmx[demux_group].nb_chunk_inputs;i++)
		{
			mem_fe_id = demux_group_caps[demux_group].demux_info[tschannel_no].capabilties_ex->memory_frontends[i];
			if((shim_vdmx[demux_group].chunk_input_device[mem_fe_id ].Isused!=TRUE)&&
				(demux_group_caps[demux_group].demux_info[tschannel_no].capabilties_ex->memory_frontends[i]!=-1))
			{
                shim_vdmx[demux_group].chunk_input_device[mem_fe_id ].Isused = TRUE;
				chunkinputindex = i;
				break;
			}
		}
  	}
  #endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
  else
  {
     DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "No Chunkinput capability for demux_group:%d tschannel_no:%d",demux_group, tschannel_no);
  }

  if ( -1 == chunkinputindex )
  {
     DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "No free Chunkinput available for demux_group:%d tschannel_no:%d",demux_group, tschannel_no);
  }
  else
  {
     DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "got free chunkinput demux_group:%d tschannel_no:%d chunkinputindex:%d",demux_group, tschannel_no,chunkinputindex);
  }

  DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"demux_group:%d tschannel_no:%d chunkinputindex:%d",demux_group, tschannel_no,chunkinputindex);

  return chunkinputindex;
}

BOOLEAN SHIM_IsPluggableTunerDevice( DEVICE_NO device_num )
{
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY,"device_num :%d",device_num);
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"pluggable:%d",typeMap[device_num].bIsPluggable);
   return typeMap[device_num].bIsPluggable;
#else
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_NTRY,"device_num :%d",device_num);
   DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT,"pluggable:%d",gTunerInfo[device_num].isPluggable);
      return gTunerInfo[device_num].isPluggable;
#endif
}


/****************************************************************************/
/*  FUNCTION         :    SHIM_ConvertESDToStreamType()                        */
/*  DESCRIPTION   :    This function is used to convert the Video/Audio ESD type to corresponding stream type*/
/*  INPUTS             :    ULONG ESDType    */
/*  OUTPUTS          :    None.                                                  */
/*  RETURNS          :    streamType*/
/*  Called By    :          Inside SHIM                                          */
/****************************************************************************/

int SHIM_ConvertESDToStreamType( ULONG ESDType)
{
   int streamType = -1;

   switch(ESDType)
   {
     case ESD_VIDEO:
     case ESD_VIDEO_HD:
            streamType = MPEG2_13181_1;
         break;
     case ESD_VIDEO_MPEG1:
            streamType = MPEG1_11172_1;
         break;
     /*Private ESD types*/
     case ESD_VIDEO_VC1:
             streamType = VC_1_VIDEO;
         break;
     case ESD_VIDEO_SO_SPARK:
             streamType = SO_SPARK_VIDEO;
          break;
     case ESD_VIDEO_ON2_VP6:
             streamType = ON2_VP6_VIDEO;
           break;
     case ESD_VIDEO_YUV422:
             streamType = YUV422_VIDEO;
            break;
     case ESD_VIDEO_YUV420:
             streamType = YUV420_VIDEO;
            break;
        case ESD_VIDEO_HEVC:
            streamType = MPEGH_23008_2;
            break;
     case ESD_VIDEO_MPEG4:
     case ESD_VIDEO_MPEG4_HD:
             streamType = MPEG4_13181_1;
             break;
     case ESD_VIDEO_MPEG4_P2:
             streamType = MPEG4_14496_2;
             break;
                    case ESD_AUDIO_DTS:
                            streamType=DTS_AUDIO;
             break;
                    case ESD_AUDIO_DOLBY_TRUE_HD:
                            streamType=DOLBY_TRUE_HD_AUDIO;
             break;
                    case ESD_AUDIO_WMA9:
                            streamType=WMA9_AUDIO;
             break;
                    case ESD_AUDIO_WMA_PRO:
                            streamType=WMA_PRO_AUDIO;
             break;
                    case ESD_AUDIO_FLAC:
                            streamType=FLAC_AUDIO;
             break;
                    case ESD_AUDIO_VORBIS:
                            streamType=VORBIS_AUDIO;
             break;
                   /*Standard audio stream type*/
                    case ESD_AUDIO:
                            /* Middleware will give ESD_AUDIO for mpeg 2 or mpeg1 so better to apply this which
                                is completly valid from CDI*/
#if defined(PLATFORM_STBS_FLIP) || defined(ENABLE_VSTB_PROFILE)
                            streamType=MPEG2_13181_3_AUDIO;  /* With stream type DEMUX_STREAM_TYPE_UNDEFINED issues seen in FLIP & STBS. Need to REVISIT */
#else
                            streamType=DEMUX_STREAM_TYPE_UNDEFINED;
#endif
             break;
     case ESD_AUDIO_AC3:
     case ESD_AUDIO_DOLBY_PLUS:
             streamType=AC3_AUDIO_STREAM_TYPE;
             break;
     case ESD_AUDIO_MPEG4:
             streamType=MPEG4_AUDIO_STREAM_TYPE;
             break;
     case ESD_AUDIO_MPEG4_HE_AAC:
     case ESD_AUDIO_MPEG4_HE_AAC_V2:
             streamType=MPEG4_14496_3;
             break;
     case ESD_AUDIO_MPEG2_AAC:
             streamType=MPEG2_13818_7;
             break;
      default:
              DEMUX_DBG(FEATURE_DMX_TPID,DMX_ERR, "Not a valid ESD type:%d", ESDType);

   }
   return streamType;
}

/****************************************************************************/
/*  FUNCTION        :    HDISHIM_SetPositionForAVSync()                        */
/*  DESCRIPTION    :    This function is used to reduce playback Audio delay and get insyn with video */
/*  INPUTS             :   xconnection       :   The xconnection associate with the demux device (vdemux_id) */
/*  OUTPUTS          :    None.                                                  */
/*  RETURNS          :    Status                                                */
/*  Called By          :    From core                                          */
/****************************************************************************/

HDI_STATUS HDISHIM_SetPositionForAVSync(XCONNECTION xconnection)
{
    HDI_STATUS retval=OK;

#ifdef SHIM_IP_OTT_PLAYBACK
    MS_POSITION new_position;

    new_position.fromWhere=MS_REF_POINT_END;
    /*picked the same  position offset value (-100), HDI2MSSetPosition() uses in playbackAudioPidChangeSetPosition()
           to handle audio language change */
    new_position.offset= -100;

    retval = HDI2MSSetPosition(xconnection, new_position,FALSE);

    if(retval == OK || retval == ASYNCHRONOUS)
    {
        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG,"HDI2MSSetPosition Success retval= %d \n",retval);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"HDI2MSSetPosition failed  retval= %d \n",retval);
    }
#endif /* SHIM_IP_OTT_PLAYBACK */

    return retval;
}


/****************************************************************************/
/*  FUNCTION    :    HDISHIMEnablePesFilterParams()                         */
/*  DESCRIPTION :    Function configures previously allocated PES filter    */
/*  INPUTS      :    device_no    :    demux device number                  */
/*                   pes_data_filter_id : PES data filter to configure      */
/*                   filter_qualifier : Qualifier for this request          */
/*                   pid    :    PID for filtering data                     */
/*                   xconnection       :   The xconnection associate with the demux device (vdemux_id)        */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers-1)    */
/*                   pes_data_filter_id : 0 to number of data filter ids -1 */
/*                   pid    :    0x20 to 0x1ffe                             */
/*  OUTPUTS     :    None.                                                  */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   FILTER_NOT_ALLOCATED                                   */
/*                   PARAMETER_ERROR                                        */
/*                   NO_XCONNECTION                                         */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDISHIMEnablePesFilterParams(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                  USHORT filter_qualifier,
                                  USHORT pid,
                                  XCONNECTION xconnection)
{
    int retval = OK;
    UBYTE ttml_err;

    DEMUX_DBG(FEATURE_PES_CONFIG,DMX_HDI_ENTRY, "PesFifoFilter :"
                      "device_no     = %d\n"
                      "pes_data_filter_id = %u\n"
                      "filter_qualifier          = %d\n"
                      "pid           = %d"
                      "xconn    = %d",
                      device_no, pes_data_filter_id, filter_qualifier,pid,xconnection);

    pseudo_pid = pid;

    /* Allocate memory for ttml_mw_info and store device_no, filter_id, filter qualifier and xconnection in it. */
    OSSemPend(ttmlSem,OS_NO_TIMEOUT,&ttml_err);
    if(ttml_err!=OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "HDISHIMEnablePesFilterParams(): OSSemPend ttmlSem failed  with err value " , ttml_err);
        retval = NOT_OK;
    }

    ttml_mw_info = DMX_CALLOC(1, sizeof(SHIM_DMX_ESFILTER_MW_INFO));
    if (ttml_mw_info == NULL)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "Failed to allocate memory of size %d bytes ",sizeof(SHIM_DMX_ESFILTER_MW_INFO));
        retval = NOT_OK;
    }
    else
    {
        ttml_mw_info->demux_no = device_no;
        ttml_mw_info->pes_filter_id = pes_data_filter_id;
        ttml_mw_info->filter_qualifier = filter_qualifier;
        ttml_mw_info->xconnection = xconnection;
    }

    ttml_err = OSSemPost(ttmlSem);
    if(ttml_err != OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "HDISHIMEnablePesFilterParams(): OSSemPost ttmlSem failed  with err value %d ",ttml_err);
        retval = NOT_OK;
    }

    HDISHIM_TTML_SUBTITLE_Set_Disable_Status(false);

    return retval;
}

/****************************************************************************/
/*  FUNCTION    :    HDISHIMDisablePesFilterParams()                        */
/*  DESCRIPTION :    Function disables the reception of data by a PES filter*/
/*  INPUTS      :    device_no    :    demux device number                  */
/*                   pes_data_filter_id : ID of PES data filter to disable  */
/*                   xconnection       :   The xconnection associate with the demux device (vdemux_id)        */
/*  VALID RANGE :    device_no    :    0 to (number of demultiplexers -1)   */
/*                   pes_data_filter_id : 0 to (number of data filter ids-1)*/
/*  OUTPUTS     :    None.                                                  */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   PARAMETER_ERROR                                        */
/*                   FILTER_NOT_ALLOCATED                                   */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDISHIMDisablePesFilterParams(DEVICE_NO device_no,
                                UBYTE pes_data_filter_id,
                                XCONNECTION xconnection)
{
    int retval = OK;
    UBYTE ttml_err;

    pseudo_pid = 0xff;

    /* Set the disable status to true immediately after enetring this functio,
    so that PesDataTask can stop waiting for free space in PES_RX buffer and return */
    HDISHIM_TTML_SUBTITLE_Set_Disable_Status(true);

    OSSemPend(ttmlSem,OS_NO_TIMEOUT,&ttml_err);
    if(ttml_err!=OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "HDISHIMDisablePesFilterParams(): OSSemPend ttmlSem failed  with err value " , ttml_err);
        retval = NOT_OK;
    }

    if(ttml_mw_info)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_MSG, "Freeing mw_info");
        free(ttml_mw_info);
        ttml_mw_info = NULL;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "cannot free a NULL pointer, It has already freed");
    }

    ttml_err = OSSemPost(ttmlSem);
    if(ttml_err != OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "HDISHIMDisablePesFilterParams(): OSSemPost ttmlSem failed  with err value %d ",ttml_err);
        retval = NOT_OK;
    }

    return retval;
}

/*****************************************************************************************/
/*  FUNCTION    :   HDISHIM_Get_TTML_SUBTITLE_MwInfo()                                   */
/*  DESCRIPTION :   This function returns middleware info associated with TTML subtitle. */
/*  RETURNS     :   SHIM_DMX_ESFILTER_MW_INFO                                            */
/*  Called By   :   SHIM.                                                                */
/*****************************************************************************************/
HDI_STATUS HDISHIM_Get_TTML_SUBTITLE_MwInfo(SHIM_DMX_ESFILTER_MW_INFO** ttml_mw_info_ptr)
{
    int retval = OK;

    if(NULL != ttml_mw_info_ptr)
    {
        *ttml_mw_info_ptr = ttml_mw_info;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "HDISHIM_Get_TTML_SUBTITLE_MwInfo(): ERROR! Input ttml_mw_info_ptr is NULL.");
        retval = NOT_OK;
    }

    return retval;
}

/****************************************************************************************/
/*  FUNCTION    :   HDISHIM_Clear_TTML_SUBTITLE_MwInfo()                                */
/*  DESCRIPTION :   This function clears middleware info associated with TTML subtitle. */
/*  RETURNS     :   HDI_STATUS                                                          */
/*  Called By   :   SHIM.                                                               */
/****************************************************************************************/
HDI_STATUS HDISHIM_Clear_TTML_SUBTITLE_MwInfo(void)
{
    int retval = OK;
    UBYTE ttml_err;
    int demux_no;
    UBYTE pes_filter_id;
    USHORT filter_qualifier;
    XCONNECTION xconnection;

    OSSemPend(ttmlSem,OS_NO_TIMEOUT,&ttml_err);
    if(ttml_err!=OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "HDISHIM_Clear_TTML_SUBTITLE_MwInfo(): OSSemPend ttmlSem failed  with err value " , ttml_err);
        retval = NOT_OK;
    }

    if(NULL != ttml_mw_info)
    {
        /* This will be called during audio language change of DASH NONTS playback to reset the pending
        PES read of TTML/SMPTE subtitles. Since no Enable/Disable of subttle is involved in this operation
        we should not clear the device id, filter id, filter qualifier and xconnection. So, before Clearing
        Mw info take backup of demux_no, pes_filter_id, filter_qualifier, and xconnection. */
        demux_no = ttml_mw_info->demux_no;
        pes_filter_id = ttml_mw_info->pes_filter_id;
        filter_qualifier = ttml_mw_info->filter_qualifier;
        xconnection = ttml_mw_info->xconnection;

        memset(ttml_mw_info, 0, sizeof(SHIM_DMX_ESFILTER_MW_INFO) );

        /* Set demux_no, pes_filter_id, filter_qualifier, and xconnection. */
        ttml_mw_info->demux_no = demux_no;
        ttml_mw_info->pes_filter_id = pes_filter_id;
        ttml_mw_info->filter_qualifier = filter_qualifier;
        ttml_mw_info->xconnection = xconnection;
    }

    ttml_err = OSSemPost(ttmlSem);
    if(ttml_err != OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "HDISHIM_Clear_TTML_SUBTITLE_MwInfo(): OSSemPost ttmlSem failed  with err value %d ",ttml_err);
        retval = NOT_OK;
    }

    return retval;
}

/****************************************************************************************/
/*  FUNCTION    :   HDISHIM_TTML_SUBTITLE_Get_Disable_Status()                       */
/*  DESCRIPTION :   This function returns true if Disable is called for TTML subtitles  */
/*  RETURNS     :   bool                                                                */
/*  Called By   :   SHIM.                                                               */
/****************************************************************************************/
bool HDISHIM_TTML_SUBTITLE_Get_Disable_Status(void)
{
    bool disable_status = false;
    UBYTE ttml_err;

    OSSemPend(ttmlDisableSem,OS_NO_TIMEOUT,&ttml_err);
    if(ttml_err!=OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "HDISHIM_TTML_SUBTITLE_Get_Disable_Status(): OSSemPend ttmlDisableSem failed  with err value " , ttml_err);
    }

    disable_status = is_ttml_disabled;

    ttml_err = OSSemPost(ttmlDisableSem);
    if(ttml_err != OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "HDISHIM_TTML_SUBTITLE_Get_Disable_Status(): OSSemPost ttmlDisableSem failed  with err value %d ",ttml_err);
    }

    return disable_status;
}

/***************************************************************************************************/
/*  FUNCTION    :   HDISHIM_TTML_SUBTITLE_Set_Disable_Status()                                     */
/*  DESCRIPTION :   This function sets true when ttml subtitle is disabled/disable is in progress  */
/*  RETURNS     :   void                                                                           */
/*  Called By   :   SHIM.                                                                          */
/***************************************************************************************************/
static void HDISHIM_TTML_SUBTITLE_Set_Disable_Status(bool is_disabled)
{
    UBYTE ttml_err;

    OSSemPend(ttmlDisableSem,OS_NO_TIMEOUT,&ttml_err);
    if(ttml_err!=OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "HDISHIM_TTML_SUBTITLE_Set_Disable_Status(): OSSemPend ttmlDisableSem failed  with err value " , ttml_err);
    }

    is_ttml_disabled = is_disabled;

    ttml_err = OSSemPost(ttmlDisableSem);
    if(ttml_err != OS_NO_ERR)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR, "HDISHIM_TTML_SUBTITLE_Set_Disable_Status(): OSSemPost ttmlDisableSem failed  with err value %d ",ttml_err);
    }

}

/****************************************************************************/
/*  FUNCTION    :    HDISHIM_ConfigureTTMLSubtitle()                              */
/*  DESCRIPTION :    Function to add subtitle pid to the MS  */
/*  INPUTS      :    pid    :    PID for filtering data                     */
/*                   xconnection       :   The xconnection associate with the demux device (vdemux_id)        */
/*  VALID RANGE :    pid    :    0x20 to 0x1ffe                             */
/*  OUTPUTS     :    None.                                                  */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   FILTER_NOT_ALLOCATED                                   */
/*                   PARAMETER_ERROR                                        */
/*                   NO_XCONNECTION                                         */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDISHIM_SetTTMLConsumerPid(XCONNECTION xconnection,
                                  ULONG pid)
{
    int                 retval;
    MS_ITEM_STATE       item_state = MS_ITEM_STATE_INVALID;


    /* NOTE::: Use below logic to handle subtitle flow in case of bootup flow/subtitle lang change case ===>
        if [ MS_ITEM_STATE == MS_ITEM_RUNNING ] i.e. when in RUNNING_STATE aka subtitle lang change case
        then do below actions,
            1. Set_Pids
            2. Configure_Change
            3. Trigger_Refresh_Subtitle_Component

        else if [ MS_ITEM_STATE == MS_ITEM_PREPARED ] i.e. when in CONFIGURED_STATE aka bootup flow
        then do below actions,
            1. Set_Pids
            2. Configure_Add
     */

    retval = HDI2MSGetItemState(xconnection, &item_state);
    if( (retval == OK) && (item_state == MS_ITEM_RUNNING) )
    {
        /* ================== */
        /* << 1. Set_Pids >> */
        /* ================== */
        retval = HDI2MSSetPids(xconnection,SHIM_HDI2MS_SUBTITLE,pid);
        if(retval != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
               "HDI2MSSetPids() - status = %d", retval);
        }
        else
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
               "HDI2MSSetPids() ");
        }

        /* ================== */
        /* << 2. HDI2MSItemConfigComponent >> */
        /* ================== */
        retval = HDI2MSItemConfigComponent(xconnection,
                                      SHIM_HDI2MS_SUBTITLE,
                                      SHIM_ConvertEncTypeESDTypetoSHIM(ESD_SUBTITLE_TTML),
                                      COMPONENT_CHANGE);
        if(retval != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
               "HDI2MSItemConfigComponent() - status = %d", retval);
        }
        else
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
               "HDI2MSItemConfigComponent() ");
        }

        /* ================== */
        /* << 3. HDI2MSTriggerRefreshStream >> */
        /* ================== */
        retval = HDI2MSTriggerRefreshStream(xconnection,MS_COMPONENT_SUBTITLES);
        if(retval != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
               "HDI2MSTriggerRefreshStream() - status = %d", retval);
        }
        else
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
               "HDI2MSTriggerRefreshStream() ");
        }
    }
    else if ( (retval == OK) && (item_state == MS_ITEM_PREPARED) )
    {
        /* ================= */
        /* << 1. Set_Pids >> */
        /* ================= */

        retval = HDI2MSSetPids(xconnection,SHIM_HDI2MS_SUBTITLE,pid);
        if(retval != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                "HDI2MSSetPids() - status = %d", retval);
        }
        else
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                "HDI2MSSetPids() ");
        }

        /* ======================= */
        /* << 2. Configure_Add >> */
        /* ======================= */

        retval = HDI2MSItemConfigComponent(xconnection,
                                      SHIM_HDI2MS_SUBTITLE,
                                      SHIM_ConvertEncTypeESDTypetoSHIM(ESD_SUBTITLE_TTML),
                                      COMPONENT_ADD);

        if(retval != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,
                    "HDI2MS_ItemConfigComponent(SUBTITLE_ADD) - status = %d", retval);
        }
        else
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,
                "HDI2MS_ItemConfigComponent(SUBTITLE_ADD) ");
        }
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_REST_ALL,SHIM_LOG_ERROR,"HDI2MSGetItemState failed retval= %d ",retval);
        retval = NOT_OK;
    }

    return retval;
}

/****************************************************************************/
/*  FUNCTION    :    HDISHIM_DisableTTMLSubtitle()                                */
/*  DESCRIPTION :    Function remove the item details in MS*/
/*  INPUTS      :    xconnection       :   The xconnection associate with the demux device (vdemux_id)        */
/*  OUTPUTS     :    None.                                                  */
/*  RETURNS     :    HDI_STATUS                                             */
/*                   OK - Success.                                          */
/*                   NOT_OK                                                 */
/*                   PARAMETER_ERROR                                        */
/*                   FILTER_NOT_ALLOCATED                                   */
/*  NOTES        :   None.                                                  */
/*  Called By    :   Core                                                   */
/****************************************************************************/
HDI_STATUS HDISHIM_DisableTTMLSubtitle(XCONNECTION xconnection)
{
    int retval ;

    retval = HDI2MSItemConfigComponent(xconnection,
                                      SHIM_HDI2MS_SUBTITLE,
                                      SHIM_ConvertEncTypeESDTypetoSHIM(ESD_SUBTITLE_TTML),
                                      COMPONENT_REMOVE);
    return retval;
}

/**************************************************************************************************************/
/*  FUNCTION    :    GetMSComponentType()                                                                     */
/*  DESCRIPTION :    Convert SHIM HDI Component type to MS Component type.                                    */
/*  INPUTS      :    stream type    :   SHIM stream type                                                      */
/*  OUTPUTS     :    None.                                                                                    */
/*  RETURNS     :    SHIM_HDI2MS_COMPONENT                                                                    */
/*  Called By    :   Local                                                                                    */
/**************************************************************************************************************/
static SHIM_HDI2MS_COMPONENT GetMSComponentType(UBYTE stream_type)
{
    SHIM_HDI2MS_COMPONENT ms_component_type = SHIM_HDI2MS_INVALID_COMPONENT;

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_ENTRY, "stream_type = %d",stream_type);
    switch(stream_type)
    {
        case ESD_VIDEO:
        case ESD_VIDEO_HD:
        case ESD_VIDEO_HEVC:
        case ESD_VIDEO_MPEG1:
        case ESD_VIDEO_VC1:
        case ESD_VIDEO_SO_SPARK:
        case ESD_VIDEO_ON2_VP6:
        case ESD_VIDEO_YUV422:
        case ESD_VIDEO_YUV420:
        case ESD_VIDEO_MPEG4:
        case ESD_VIDEO_MPEG4_HD:
        case ESD_VIDEO_MPEG4_P2:
            ms_component_type = SHIM_HDI2MS_VIDEO;
        break;

        case ESD_AUDIO_DTS:
        case ESD_AUDIO_DOLBY_TRUE_HD:
        case ESD_AUDIO_WMA9:
        case ESD_AUDIO_WMA_PRO:
        case ESD_AUDIO_FLAC:
        case ESD_AUDIO_VORBIS:
        case ESD_AUDIO:
        case ESD_AUDIO_AC3:
        case ESD_AUDIO_DOLBY_PLUS:
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        case ESD_AUDIO_MPEG2_AAC:
            ms_component_type = SHIM_HDI2MS_AUDIO;
        break;

        case ESD_SUBTITLE_TTML:
        case ESD_SUBTITLE:
            ms_component_type = SHIM_HDI2MS_SUBTITLE;
        break;
        default :
            ms_component_type = SHIM_HDI2MS_INVALID_COMPONENT;
        break;

    }
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "ms_component_type = %d",ms_component_type);

    return ms_component_type;

}

/**************************************************************************************************************/
/*  FUNCTION    :    HDISHIM_SetConsumerPidsOnPmtUpdate()                                                     */
/*  DESCRIPTION :    Updates ES pids to SHIM and MS,                                                          */
/*                   on DASH MPD period(adaptation-set)change for user content playback.                      */
/*  INPUTS      :    pid    :    PID for filtering data                                                       */
/*                   xconnection       :   The xconnection associate with the demux device (vdemux_id)        */
/*  VALID RANGE :    pid    :    0x20 to 0x1ffe                                                               */
/*  OUTPUTS     :    None.                                                                                    */
/*  RETURNS     :    HDI_STATUS                                                                               */
/*                   OK - Success.                                                                            */
/*                   NOT_OK  -Otherwise                                                                       */
/*  NOTES        :   None.                                                                                    */
/*  Called By    :   Core                                                                                     */
/**************************************************************************************************************/
HDI_STATUS HDISHIM_SetConsumerPidsOnPmtUpdate(XCONNECTION xconnection, UBYTE no_components, ESDESC *pid_list)
{
    int                   retval = NOT_OK, index = 0;
    MS_ITEM_STATE         item_state = MS_ITEM_STATE_INVALID;
    SHIM_HDI2MS_COMPONENT ms_component_type = SHIM_HDI2MS_INVALID_COMPONENT;

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_ENTRY, "xconnection = %d, no_components = %d",xconnection,no_components);

    /* NOTE::: Update only the pids to the MS component ===>
        PreCondition : ITEM should be in running state.
        Actions,
            1. Set new Pids to shim.
            2. Update new Pids to MS(Config Change).
     */

    retval = HDI2MSGetItemState(xconnection, &item_state);
    if( (retval == OK) && (item_state == MS_ITEM_RUNNING) )
    {
        for(;index < no_components ; index++)
        {
            ms_component_type = GetMSComponentType(pid_list->type);
            if(ms_component_type != SHIM_HDI2MS_INVALID_COMPONENT)
            {
                /* << 1. Set new Pids to shim. >> */
                retval = HDI2MSSetPids(xconnection,ms_component_type,pid_list->es_pid);
                if(retval == OK)
                {
                    /* << 2. Update new Pids to MS(COMPONENT_UPDATE) >> */
                    retval = HDI2MSItemConfigComponent(xconnection,
                                                          ms_component_type,
                                                          SHIM_ConvertEncTypeESDTypetoSHIM(pid_list->type),
                                                          COMPONENT_UPDATE);
                    if(retval != OK)
                    {
                        PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSItemConfigComponent()Failed - status = %d", retval);
                    }
                }
                else
                {
                    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSSetPids() Failed- status = %d", retval);
                }
            }
            pid_list++;
        }
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_REST_ALL,SHIM_LOG_ERROR,"HDI2MSGetItemState failed or invalid state retval= %d, state = %d ", retval, item_state);
        retval = NOT_OK;
    }

    DEMUX_DBG(FEATURE_DMX_TPID,DMX_HDI_EXIT, "HDISHIM_SetConsumerPidsOnPmtUpdate retval = %d",retval);

    return retval;
}

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
/*************************************************************************************************/
/*  FUNCTION    :   SHIM_GetReservedDemuxForLiveViaSWTSP()                                                             */
/*  DESCRIPTION :   return internally reserved demux device used for live via swtsp .                                  */
/*  INPUTS      :                                                                                                      */
/*  OUTPUTS     :   Demux device id reserved for swtsp                                                                 */
/*  NOTES       :   None.                                                                                              */
/*  Called By   :   SHIM                                                                                               */
/*************************************************************************************************/
DEVICE_NO SHIM_GetReservedDemuxForLiveViaSWTSP(void)
{
    return f_reserved_vdemux_for_live_via_swtsp;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIMDemuxUnrouteLiveViaSwtsp()                                               */
/*  DESCRIPTION :   Unroute the playback TS channel and record device                            */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   None.                                                                        */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS SHIMDemuxUnrouteLiveViaSwtsp(DEVICE_NO play_demux_device, DEVICE_NO record_demux_device, XCONNECTION xconnection)
{
    HDI_STATUS                      retval = OK;
    int                             dmx_group_no=0;
    int                             tschannel_no=0;

    /* record device */
    VALIDATE_DMX_TSCHANNEL_NO(record_demux_device);

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(record_demux_device, tschannel_no, dmx_group_no);

    VALIDATE_DMX_GROUP(dmx_group_no);
    VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);

    /* Release SWTSP related live record resources here. Depends on demux device no,
    * differentiate the record and playback demux device chain connection which is used for live.
    * so only remux device which is used to record the live will be freed and available for next allocation.
    */
    if ((retval = shim_deallocate_record_device(record_demux_device)) != NOT_OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "SWTSP - Live Record device deallocate is successfull");
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "SWTSP - Live Record device deallocate is failed");
    }

    retval = DEMUX_CLOSE (f_swtsp_param.decoder_dmx_chunkinput_fd);
    if (-1 == retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "close of chunkinput device returned %u", retval);
    }

    /* Remux close is handled in shim_deallocate_record_device
     * Extra remux close to clear reference count of extra remux
     * opened for to get remux fd
     */
    f_swtsp_param.decoder_dmx_chunkinput_fd = -1;
    retval = REMUX_CLOSE (f_swtsp_param.tuner_dmx_remux_fd);
    if (-1 == retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "close of remux device returned %u", retval);
    }

    f_swtsp_param.tuner_dmx_remux_fd      = -1;
    retval = DEMUX_CLOSE (f_swtsp_param.tuner_dmxout_fd);
    if ( -1 == retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "close of demux output device returned %u", retval);
    }
    f_swtsp_param.tuner_dmxout_fd         = -1;

    retval = shim_remux_release (tschannel_no, dmx_group_no);
    if (OK != retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"shim_remux_release failed. tschannel_no:%d dmx_group_no:%d", tschannel_no, dmx_group_no);
    }
     /* playback device */
     /* Release SWTSP related live playback resources here. Depends on demux device no,
       * differentiate the record and playback demux device chain connection which is used for live.
       * so only chunk input device which is used to playback the live will be freed and available for next allocation.
       */
     if(dmx_tschannel_close_reserved_for_live_swtsp(play_demux_device, xconnection) != SHIM_DMX_OK)
     {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Error returned from dmx_tschannel_close");
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_HDI_EXIT, "Returning NOT_OK");
         retval = NOT_OK;
     }
     else
     {
         DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_IMP_MSG, "Demux unroute live via swtsp success");
     }

    return retval;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_GetFDByDeviceType()                                                     */
/*  DESCRIPTION :   return the fd and mmaped buffer for requested device type .                  */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   device id and mmapped buffer address                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
int SHIM_GetFDByDeviceType (MDM_DEVICE_TYPE device_type, int *p_dev_fd, uint8_t **p_device_mmap_buff)
{
    int ret_stat = OK;

    switch (device_type)
    {
        case MDM_DEVICE_DEMUX_OUTPUT:
        {
            if (f_swtsp_param.tuner_dmxout_fd != -1)
            {
                *p_dev_fd = f_swtsp_param.tuner_dmxout_fd;
                *p_device_mmap_buff = NULL;
            }
            else
            {
                ret_stat = NOT_OK;
                *p_dev_fd = -1;
                *p_device_mmap_buff = NULL;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "TUNER_DMXOUT: Device Not Opened");
            }
            break;
        }

        case MDM_DEVICE_DEMUX_REMUX:
        {
            if (f_swtsp_param.tuner_dmx_remux_fd != -1)
            {
                *p_dev_fd = f_swtsp_param.tuner_dmx_remux_fd;
            }
            else
            {
                ret_stat = NOT_OK;
                *p_dev_fd = -1;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_REMUX: Device Not Opened");
            }
            break;
        }

        case MDM_DEVICE_DEMUX_CHUNK_INPUT:
        {
            if (f_swtsp_param.decoder_dmx_chunkinput_fd != -1)
            {
                *p_dev_fd = f_swtsp_param.decoder_dmx_chunkinput_fd;
                *p_device_mmap_buff = NULL;
            }
            else
            {
                ret_stat = NOT_OK;
                *p_dev_fd = -1;
                *p_device_mmap_buff = NULL;
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "CHUNK_INPUT: Device Not Opened");
            }
            break;
        }

        default:
            ret_stat = NOT_OK;
            break;
    }

    return ret_stat;
}


/*************************************************************************************************/
/*  FUNCTION    :   SHIM_RemuxRemoveConfiguredTpid ()                                            */
/*  DESCRIPTION :   Remove configured tpid in remux device                                       */
/*  INPUTS      :   None                                                                         */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None                                                                         */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS SHIM_RemuxRemoveConfiguredTpid (void)
{
    HDI_STATUS result = OK;
    int loop = 0;
    int tpid = 0;
    int rv = -1;

    if (TRUE == SHIM_SwtspGetConfigDescramblerInPlaybackChain())
    {
        if (-1 != f_swtsp_param.tuner_dmx_remux_fd)
        {
            for (loop = 0; loop < HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_LAST; loop ++)
            {
                tpid = f_swtsp_param.configured_pid_info[loop].pid;

                if (tpid != 0)
                {
                    if ((rv = REMUX_IOCTL (f_swtsp_param.tuner_dmx_remux_fd, DEMUX_REMUX_REMOVE_TPID, &tpid)) == -1)
                    {
                        REMUX_DBG (ALL_FEATURES, LOG_ERROR, "IOCTL DEMUX_REMUX_REMOVE_TPID failed for PID %d, errno %d", tpid, errno);
                        result = NOT_OK;
                    }
                }

                /* reset to 0, irrespective of ioctl return status */
                f_swtsp_param.configured_pid_info[loop].pid = 0 ;
                f_swtsp_param.configured_pid_info[loop].pid_type = HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_INVALID;
            }

            f_swtsp_param.remux_config_pid_count = 0;
        }
        else
        {
            REMUX_DBG (ALL_FEATURES, LOG_ERROR, "tuner_dmx_remux_fd is invalid");
            result = NOT_OK;
        }
    }

    return result;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SwtspGetConfigDescramblerInPlaybackChain()                              */
/*  DESCRIPTION :   Whether configure the descrambler in record ts chain or playback ts chain.   */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_SwtspGetConfigDescramblerInPlaybackChain (void)
{
    return f_dai_config_param.is_config_descrambler_in_pb_chain;
}


/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SwtspIsDolbyAudioDecodingSupported()                                    */
/*  DESCRIPTION :   Whether platform is support to decode the dolby audio (AC3, AC3PLUS) or not. */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_SwtspIsDolbyAudioDecodingSupported (void)
{
    /* In DMT4 KAON STB, AC3 audio decoding capability is set in device capability struct in SHIM. And AC3 PLUS
     * capability is not set. But driver doesnt support AC3 decoding. So taking dolby audio decode support decision
     * from project defines instaed of driver device capability struct.
     */
#ifdef SWTSP_DOLBY_AUDIO_NOT_SUPPORT
    return FALSE;
#else
    return TRUE;
#endif /* SWTSP_DOLBY_AUDIO_NOT_SUPPORT */
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_ConfigureTunerDmxOut()                                                  */
/*  DESCRIPTION :   Configure the Demux output device.                                           */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   None.                                                                        */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS SHIM_ConfigureTunerDmxOut (void)
{
    HDI_STATUS result = OK;
#ifdef ENABLE_LP64_SUPPORT
    intptr_t   tuner_dmxout_buffer_size = 0;
#else
    int        tuner_dmxout_buffer_size = 0;
#endif /* ENABLE_LP64_SUPPORT */

    tuner_dmxout_buffer_size = SHIM_DAI_SDK_TUNER_DEMUXOUT_BUFFER_SIZE;
    /* set the demux output buffer size */
    if ((DEMUX_CONFIG_IOCTL (f_swtsp_param.tuner_dmxout_fd, DEMUX_SET_BUFFER_SIZE, &tuner_dmxout_buffer_size)) < 0)
    {
        result = NOT_OK;
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "TUNER_DMXOUT: DEMUX_SET_BUFFER_SIZE Failed");
    }

    return result;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_ConfigureDecoderDmxIn()                                                 */
/*  DESCRIPTION :   Configure the Chunk input device.                                            */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS SHIM_ConfigureDecoderDmxIn (void)
{
    HDI_STATUS result = OK;
#ifdef ENABLE_LP64_SUPPORT
    size_t       decoder_dmxin_buffer_size = 0;
#else
    unsigned int decoder_dmxin_buffer_size = 0;
#endif /* ENABLE_LP64_SUPPORT */

    decoder_dmxin_buffer_size = SHIM_DAI_SDK_DECODER_DEMUXIN_BUFFER_SIZE;
    /* set the demux chunk input buffer size */
    if ((DEMUX_CONFIG_IOCTL (f_swtsp_param.decoder_dmx_chunkinput_fd, DEMUX_SET_BUFFER_SIZE, &decoder_dmxin_buffer_size)) < 0)
    {
        result = NOT_OK;
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DECODER_DMXIN: DEMUX_SET_BUFFER_SIZE Failed");
    }

    return result;
}

/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice()                              */
/*  DESCRIPTION :   Set the TS pids in remux device                                              */
/*  INPUTS      :   vdemux_id - demux device no                                                  */
/*                  tpid - TS pid                                                                */
/*                  pid_type - type of the pid                                                   */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS HDISHIM_DEMUX_SwtspConfigureTpidToRemuxDevice (DEVICE_NO vdemux_id,
                                                          int tpid,
                                                          HDISHIM_RECORD_TS_CHANNEL_PID_TYPE pid_type)
{
    HDI_STATUS result = OK;
    BOOLEAN is_same_pid_found = FALSE;
    int rv;

    if (TRUE == SHIM_SwtspGetConfigDescramblerInPlaybackChain())
    {
        do
        {
            if ((pid_type > HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_INVALID) &&
                (pid_type < HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_LAST))
            {
                if (HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_EMM == pid_type)
                {
                    if (-1 != f_swtsp_param.tuner_dmx_remux_fd)
                    {
                        if (0 != f_swtsp_param.configured_emm_pid)
                        {
                            if ((rv = REMUX_IOCTL (f_swtsp_param.tuner_dmx_remux_fd,
                                                   DEMUX_REMUX_REMOVE_TPID,
                                                   &f_swtsp_param.configured_emm_pid)) == -1)
                            {
                                REMUX_DBG (ALL_FEATURES, LOG_ERROR, "IOCTL DEMUX_REMUX_REMOVE_TPID failed for PID %d, errno %d",
                                                                  f_swtsp_param.configured_emm_pid, errno);
                                result = NOT_OK;
                            }
                            f_swtsp_param.configured_emm_pid = 0;
                        }
                    }
                    else
                    {
                        break;
                    }
                }

                /* Configure the PID only after remove the already configured pid
                 * for same type. EMM PID was removal and configure was happen in existing code.
                 * so avoid this handle for EMM.
                */
                if (HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_EMM != pid_type)
                {
                    is_same_pid_found = SHIM_SWTSP_IsPIDConfiguredInRemux (tpid,pid_type);

                    if (is_same_pid_found == TRUE)
                    {
                        REMUX_DBG (ALL_FEATURES, LOG_DEBUG_MSG, " same pid %d was found in the tpid list", tpid);
                        break;
                    }
                    else
                    {
                        /* if already the pid is avialble for same type so remove the existing pid
                         * before configure the new pid
                        */
                        if ((f_swtsp_param.configured_pid_info[pid_type].pid != 0) &&
                           (-1 != f_swtsp_param.tuner_dmx_remux_fd))
                        {
                            if ((rv = REMUX_IOCTL (f_swtsp_param.tuner_dmx_remux_fd,
                                                   DEMUX_REMUX_REMOVE_TPID,
                                                   &f_swtsp_param.configured_pid_info[pid_type].pid)) == -1)
                            {
                                REMUX_DBG (ALL_FEATURES, LOG_ERROR, "IOCTL DEMUX_REMUX_REMOVE_TPID failed for PID %d, errno %d",
                                                                  f_swtsp_param.configured_pid_info[pid_type].pid, errno);
                                result = NOT_OK;
                            }
                            else
                            {
                                f_swtsp_param.configured_pid_info[pid_type].pid = 0;
                            }
                        }
                    }
                }

                if (-1 != f_swtsp_param.tuner_dmx_remux_fd)
                {
                    if ((result = shim_config_remux_tpid (vdemux_id, tpid)) != OK)
                    {
                        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_config_remux_tpid failed for pid %d", tpid);
                    }
                    else
                    {
                        if (HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_EMM != pid_type)
                        {
                            f_swtsp_param.configured_pid_info[pid_type].pid = tpid;
                            f_swtsp_param.configured_pid_info[pid_type].pid_type =  pid_type;
                        }
                        else
                        {
                            f_swtsp_param.configured_emm_pid = tpid;
                        }
                    }
                }
            }
            else
            {
                result = NOT_OK;
            }

        }while (0);
    }

    return result;
}

/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_DEMUX_IsDynamicBLSwitchEnabled()                                     */
/*  DESCRIPTION :   Get the status of dynamic baseline switch.                                   */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   TRUE/FALSE                                                                   */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   CORE_4_0                                                                     */
/*************************************************************************************************/
BOOLEAN HDISHIM_DEMUX_IsDynamicBaseLineSwitchEnabled (void)
{
  return SHIM_SWTSP_IsBaselineSwitchEnabled();
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_IsPidConfigureToRecordChainOfSWTSP()                                    */
/*  DESCRIPTION :   Check whether given pid is need to configure in REMUX                        */
/*                  device for not to record it.                                                 */
/*  INPUTS      :   pid_type - type of pid                                                       */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static bool SHIM_IsPidConfigureToRecordChainOfSWTSP (UBYTE pid_type)
{
    switch (pid_type)
    {
#ifdef SHIM_CONFIG_NEW_STREAM_TYPES_SUPPORT
        case ESD_VIDEO:
        case ESD_VIDEO_HD:
        case ESD_VIDEO_MPEG1:
        /* Private ESD types */
        case ESD_VIDEO_VC1:
        case ESD_VIDEO_SO_SPARK:
        case ESD_VIDEO_ON2_VP6:
        case ESD_VIDEO_YUV422:
        case ESD_VIDEO_YUV420:
        case ESD_VIDEO_MPEG4:
        case ESD_VIDEO_MPEG4_HD:
        case ESD_VIDEO_MPEG4_P2:
        case ESD_VIDEO_HEVC:
        /* Private Audio stream types */
        case ESD_AUDIO_DTS:
        case ESD_AUDIO_DOLBY_TRUE_HD:
        case ESD_AUDIO_WMA9:
        case ESD_AUDIO_WMA_PRO:
        case ESD_AUDIO_FLAC:
        case ESD_AUDIO_VORBIS:
        /* Standard audio stream type */
        case ESD_AUDIO:
        case ESD_AUDIO_AC3:
        case ESD_AUDIO_DOLBY_PLUS:
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        case ESD_AUDIO_MPEG2_AAC:
#else
        case ESD_VIDEO:
        case ESD_VIDEO_HD:
        case ESD_VIDEO_MPEG4:
        case ESD_VIDEO_MPEG4_HD:
        case ESD_VIDEO_HEVC:
        case ESD_AUDIO:
        case ESD_AUDIO_AC3:
        case ESD_AUDIO_DOLBY_PLUS:
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        case ESD_AUDIO_MPEG2_AAC:
#endif /* SHIM_CONFIG_NEW_STREAM_TYPES_SUPPORT */
            return TRUE;

        /* We only need to add TELETEXT PID in REMUX if descrambler attached to
           Playback chain (DECODER DEMUX) */
        case ESD_TELETEXT:
            return SHIM_SwtspGetConfigDescramblerInPlaybackChain();

        default:
            return FALSE;
    }
}

/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_SWTSP_SetVideoBaseLineForUnSupportedAudio()                          */
/*  DESCRIPTION :   Set the vidoe baseline for AC3 Audio Language                                */
/*  INPUTS      :   cons_dev_no - Consumer Device number                                         */
/*                        jittermode    -  type of Jitter mode                                   */
/*                        userjitter      - user jitter                                          */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS HDISHIM_SWTSP_SetVideoBaseLineForUnSupportedAudio (int cons_dev_no,
                                                              uint32_t jittermode,
                                                              BOOLEAN UserJitter)
{
    uint8_t    clkSourceIndex = 0xFF;
    DeviceName deviceName;
    HDI_STATUS retstatus = OK;
    char       clock_source_path[NDS_MAX_DEV_LENGTH];

    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DEVICE_CHAIN cons_dev_no[%d] for Video clock source VideoDecoderNr[%d]\n",
                  cons_dev_no,gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

    memset(clock_source_path, 0, NDS_MAX_DEV_LENGTH);
    clkSourceIndex = (uint8_t)  gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
    sprintf(clock_source_path, "%s%d", VIDEO_DECODER_DEVICE_X, (int)gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr);

    deviceName.name = clock_source_path;
    deviceName.length = strlen(clock_source_path) + 1;

    if (OK == H2CAV_AttachClockSource (clkSourceIndex, &deviceName, SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER, FALSE, jittermode, UserJitter))
    {
         CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "H2CAV_AttachClockSource succeeded");
    }
    else
    {
        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "ERROR !!! Failed to set CLOCK SYNC source");
        retstatus = NOT_OK;
    }

    return retstatus;
}

/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_SWTSP_ReconfigurePCRBaseLine()                                       */
/*  DESCRIPTION :   Set the PCR baseline                                                         */
/*  INPUTS      :   dmx_group_no - Demux group no                                                */
/*                  tschannel - selected ts_channel for clock filter                             */
/*                  xconnection - current xcon number                                            */
/*                  es_pid - elementary stream pid                                               */
/*                  cons_dev_no - Consumer Device number                                         */
/*                  jittermode    -  type of Jitter mode                                         */
/*                  userjitter      - user jitter                                                */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS HDISHIM_SWTSP_ReconfigurePCRBaseLine (int dmx_group_no,
                                                        SHIM_DMX_TSCHANNEL *tschannel,
                                                        XCONNECTION xconnection,
                                                        USHORT es_pid,
                                                        int cons_dev_no,
                                                        uint32_t jittermode,
                                                        BOOLEAN UserJitter)
{
    HDI_STATUS            retval = OK;
    uint8_t               clkSourceIndex = 0xFF;
    DeviceName            deviceName;
    char                  clock_source_path[NDS_MAX_DEV_LENGTH];
    SHIM_DMX_CLOCK_FILTER *clockfilter = NULL;
    int                   clock_filter_id = 0;
    SHIM_DMX_TPID_FILTER  *tpidfilter=NULL;

    if ((XCIsLiveSubstitutionAvailable(xconnection)) &&
       (SHIM_SWTSP_IsBaselineSwitchEnabled()) &&
       (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER == f_dai_config_param.clocksync_source) &&
       (es_pid != ESD_CLEAR_PID))
    {
        do
        {
            tpidfilter = (void *)shim_vdmx[dmx_group_no].tpid_data;

            retval = dmx_tschannel_get_tpid_of_consumer_filter (tschannel, SHIM_DMX_FILTER_CONSUMER_CLOCK, -1, &tpidfilter);
            if ((retval != OK) || (NULL == tpidfilter))
            {
                DEMUX_DBG (FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_tpid_of_clockfilter() FAILED");
                retval = NO_PID;
                break;
            }

            retval = dmx_tpid_get_clockfilter (tpidfilter, &clockfilter);
            if ((retval != OK) || (NULL == clockfilter))
            {
                retval = NOT_OK;
                DEMUX_DBG (FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tpid_get_clockfilter() FAILED");
                break;
            }

            retval = dmx_clock_filter_get_filter_id (clockfilter, &clock_filter_id);
            if (retval != OK)
            {
                DEMUX_DBG (FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_get_filter_id FAILED");
                break;
            }

#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
            clkSourceIndex = (uint8_t) gSHIMDecoderContext[cons_dev_no].ClockSyncDeviceNr;
#else
            clkSourceIndex = (uint8_t) gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
#endif /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */

            memset (clock_source_path, 0, NDS_MAX_DEV_LENGTH);
            sprintf (clock_source_path, "%s%u%s%u", DEMUX_DEVICE_NAME, dmx_group_no, CLOCK_FILTER, clock_filter_id);

            deviceName.name = clock_source_path;
            deviceName.length = strlen(clock_source_path) + 1;

            if (OK == H2CAV_AttachClockSource (clkSourceIndex, &deviceName, SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER, TRUE, jittermode, UserJitter))
            {
                 CLOCKSYNC_DBG (ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "H2CAV_AttachClockSource succeeded");
            }
            else
            {
                CLOCKSYNC_DBG (ALL_FEATURES, SHIM_LOG_ERROR, "ERROR !!! Failed to set CLOCK SYNC source");
                retval = NOT_OK;
            }

            /* Clock filter is not stopped when MPEG to MPEG audio switch */
            if (SHIM_DMX_FILTER_STOPPED == clockfilter->state)
            {
                retval = dmx_clock_filter_start (clockfilter);
                if (retval != OK)
                {
                    DEMUX_DBG (FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_start FAILED");
                    break;
                }
            }
        }while (0);
    }

    return retval;
}

/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_SWTSP_StopClockFilter()                                              */
/*  DESCRIPTION :   Set the vidoe baseline for AC3 Audio Language                                */
/*  INPUTS      :   dmx_group_no - Demux group no                                                */
/*                  tschannel - selected ts_channel for clock filter                             */
/*  OUTPUTS     :   None                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static HDI_STATUS HDISHIM_SWTSP_StopClockFilter (int dmx_group_no,
                                                 SHIM_DMX_TSCHANNEL  *tschannel)
{
    HDI_STATUS            retval = OK;
    SHIM_DMX_CLOCK_FILTER *clockfilter = NULL;
    SHIM_DMX_TPID_FILTER  *tpidfilter=NULL;

    do
    {
        tpidfilter = (void *)shim_vdmx[dmx_group_no].tpid_data;

        retval = dmx_tschannel_get_tpid_of_consumer_filter (tschannel, SHIM_DMX_FILTER_CONSUMER_CLOCK, -1, &tpidfilter);
        if ((retval != OK) || (NULL == tpidfilter))
        {
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tschannel_get_tpid_of_clockfilter() FAILED");
            retval = NO_PID;
            break;
        }

        retval = dmx_tpid_get_clockfilter (tpidfilter, &clockfilter);
        if ((retval != OK) || (NULL == clockfilter))
        {
            retval = NOT_OK;
            DEMUX_DBG(FEATURE_DMX_CLOCK_FILTER, DMX_ERR, "dmx_tpid_get_clockfilter() FAILED");
            break;
        }

        retval = dmx_clock_filter_stop (clockfilter);
        if (retval != OK)
        {
            DEMUX_DBG (FEATURE_DMX_CLOCK_FILTER, DMX_ERR,"dmx_clock_filter_stop FAILED");
            break;
        }
    }while (0);

    return retval;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SWTSP_IsDolbyAudioType ()                                               */
/*  DESCRIPTION :   check whether audio encoding type is dolby or not                            */
/*  INPUTS      :   audio_type - requested audio type                                            */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static bool SHIM_SWTSP_IsDolbyAudioType (UBYTE audio_type)
{
    bool is_dolby_audio = FALSE;

    if ((ESD_AUDIO_AC3 == audio_type) || (ESD_AUDIO_DOLBY_PLUS == audio_type))
    {
        is_dolby_audio = TRUE;
    }

    return is_dolby_audio;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_DAIRoutePlaybackChain()                                                 */
/*  DESCRIPTION :   Prepare playback chain for swtsp                                             */
/*  INPUTS      :   xconnection - xconnection id                                                 */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/

HDI_STATUS SHIM_DAIRoutePlaybackChain (XCONNECTION xconnection,
                                       uint32_t *p_chunk_ip_max_queue_size,
                                       uint32_t *p_chunk_ip_alignment,
                                       uint32_t *p_chunk_ip_max_buffer_size)
{
    HDI_STATUS        retval = OK;
    DEVICE_NO         vdemux_no;
    PRODUCER_DEV_TYPE x_prod_type;
    DEVICE_NO         x_prod_dev_no;
    CONSUMER_DEV_TYPE x_cons_type;
    DEVICE_NO         x_cons_dev_no;

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);

    retval = SHIMDmxRouteConfigureSwtsp(vdemux_no, xconnection);
    if (OK != retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,
                  "SHIMDmxRouteConfigureSwtsp() failed retval %u", retval);

        return retval;
    }

    *p_chunk_ip_max_buffer_size = f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size;
    *p_chunk_ip_max_queue_size = f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size;
    *p_chunk_ip_alignment = f_swtsp_param.chunk_config_info.chunk_ip_required_alignment;
    return retval;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_DAIUnRoutePlaybackChain()                                               */
/*  DESCRIPTION :   Release and close playback chain for swtsp                                   */
/*  INPUTS      :   xconnection - xconnection id                                                 */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
HDI_STATUS SHIM_DAIUnRoutePlaybackChain (XCONNECTION xconnection)
{
    HDI_STATUS retstatus = OK;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;

    retstatus = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retstatus != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retstatus);
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);

    retstatus = SHIMDemuxUnrouteLiveViaSwtsp(SHIM_GetReservedDemuxForLiveViaSWTSP(), vdemux_no, xconnection);
    if (retstatus != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "SHIMDemuxUnrouteLiveViaSwtsp returned %u", retstatus);
    }

    f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = 0;
    f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = 0;
    f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size = 0;
    return retstatus;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SWTSP_IsAvoidDolbyPlusSupport()                                    */
/*  DESCRIPTION :  check the dolby plus support                 */
/*  INPUTS      :   -                      */
/*  OUTPUTS     :   TRUE or FALSE                                                                         */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_SWTSP_IsAvoidDolbyPlusSupport ( void )
{
  return f_dai_config_param.is_avoid_dolby_plus_config;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SWTSP_IsBaselineSwitchEnabled()                                         */
/*  DESCRIPTION :   check whether platform supports dynamic baseline switch support or not        */
/*  INPUTS      :                                                                                */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
bool SHIM_SWTSP_IsBaselineSwitchEnabled (void)
{
    return f_dai_config_param.dynamic_baseline_enabled;
}

static  HDI_STATUS SHIM_SwtspGetChunkInputCaps( int chunk_input_dev_fd )
{
    HDI_STATUS ret_status = OK;
    uint32_t chunk_input_caps_version;
    DemuxChunkinputCapsEx chunk_input_caps_ex;
    DemuxChunkinputCapsV0 caps_v0;
    DemuxChunkinputCapsV1 caps_v1;
    DemuxChunkinputCapsV2 caps_v2;
    DemuxChunkinputCapsV3 caps_v3; /* from cdi issue8:
    contains smooth rewind and tpid monitoring */
    DemuxChunkinputCapsV4 caps_v4;

    /* buffer size max is supported only for DEMUX_CHUNKINPUT_CAP_V4 */
    f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size = 0;

    /* get the max entries in queue and the required alignment */
    if (DEMUX_CONFIG_IOCTL(chunk_input_dev_fd, DEMUX_CHUNKINPUT_GET_CAPS_EX_VERSIONS, &chunk_input_caps_version) < 0)
    {
        DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, " DEMUX_CHUNKINPUT_GET_CAPS_EX_VERSIONS failed =%d ", chunk_input_caps_version);
        return NOT_OK;
    }

    /* according to the fill chunk input caps version, fill the structure to be passed
    to DEMUX_CHUNKINPUT_GET_CAPS_EX */
    if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V4)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V4;
        chunk_input_caps_ex.capability = (void*)&caps_v4;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v4);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V3)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V3;
        chunk_input_caps_ex.capability = (void*)&caps_v3;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v3);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V2)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V2;
        chunk_input_caps_ex.capability = (void*)&caps_v2;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v2);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V1)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V1;
        chunk_input_caps_ex.capability = &caps_v1;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v1);
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V0)
    {
        chunk_input_caps_ex.version = DEMUX_CHUNKINPUT_CAP_V0;
        chunk_input_caps_ex.capability = (void*)&caps_v0;
        chunk_input_caps_ex.capabilitySize = sizeof(caps_v0);
    }
    else
    {
        DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, "unsupported chunk input caps version =%d ", chunk_input_caps_version);
        return NOT_OK;
    }

    /* Get the demux chunk input capabilities */
    if ((DEMUX_CONFIG_IOCTL(chunk_input_dev_fd, DEMUX_CHUNKINPUT_GET_CAPS_EX, &chunk_input_caps_ex)) < 0)
    {
        DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, "Failed to get chunk input caps ex fd=%d ", chunk_input_dev_fd);
        return NOT_OK;
    }

    /* retrieve caps' info according to caps version */
    if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V4)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = caps_v4.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v4.chunkStartAlignment;
        f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size = caps_v4.bufferSizeMax;
    }

    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V3)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size= caps_v3.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v3.chunkStartAlignment;
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V2)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = caps_v2.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v2.chunkStartAlignment;
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V1)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = caps_v1.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v1.chunkStartAlignment;
    }
    else if (chunk_input_caps_version & DEMUX_CHUNKINPUT_CAP_V0)
    {
        f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size = caps_v0.numChunkQueueEntriesMax;
        f_swtsp_param.chunk_config_info.chunk_ip_required_alignment = caps_v0.chunkStartAlignment;
    }
    else
    {
        DEMUX_DBG (FEATURE_DMX_CONFIG,DMX_ERR, "unsupported chunk input caps");
        return NOT_OK;
    }

    DEMUX_DBG(FEATURE_DMX_CONFIG,DMX_MSG, "Chunk_info MaxQ{%u} Alignment{%u} Max Buf Size{%u}"
                                       ,f_swtsp_param.chunk_config_info.chunk_ip_max_queue_size
                                       , f_swtsp_param.chunk_config_info.chunk_ip_required_alignment
                                       ,f_swtsp_param.chunk_config_info.chunk_ip_max_buffer_size);

    return OK;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_SWTSP_IsPIDConfiguredInRemux()                                          */
/*  DESCRIPTION :   Check the PID was already configured or not in Remux                         */
/*  INPUTS      :   tpid     - TS pid                                                            */
/*                  pid_type - type of the pid                                                   */
/*  OUTPUTS     :   TRUE or FALSE                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static BOOLEAN SHIM_SWTSP_IsPIDConfiguredInRemux (int tpid,
                                                  HDISHIM_RECORD_TS_CHANNEL_PID_TYPE pid_type)
{
    int pid_index = 0;
    int is_same_pid_found = FALSE;

    if (TRUE == SHIM_SwtspGetConfigDescramblerInPlaybackChain())
    {
        for (pid_index = 0; pid_index < HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_LAST; pid_index ++)
        {
            if (f_swtsp_param.configured_pid_info[pid_index].pid_type == pid_type)
            {
                /* same pid for same type */
                if (f_swtsp_param.configured_pid_info[pid_index].pid == tpid)
                {
                    is_same_pid_found = TRUE;
                    break;
                }
            }
        }
    }

    return is_same_pid_found;
}
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#ifdef DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE
/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_DEMUX_GetSubtitleCAEnableStatus()                                    */
/*  DESCRIPTION :   Get the Subtitle ca enabled status.                                          */
/*  INPUTS      :   None                                                                         */
/*  OUTPUTS     :   None.                                                                        */
/*  RETURNS     :   1) Scrambled subtitle if CA Verify done = TRUE, CA Verify not done = FALSE   */
/*                  2) Clear Subtitle = TRUE                                                     */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
BOOLEAN  HDISHIM_DEMUX_GetSubtitleCAEnableStatus (void)
{
    return is_ca_enabled_for_subtitle;
}

/*************************************************************************************************/
/*  FUNCTION    :   HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus()                                 */
/*  DESCRIPTION :   Set the Subtitle ca enabled status                                           */
/*  INPUTS      :   ca_status - Set or Reset the subtitle CA status flag                         */
/*  OUTPUTS     :   None.                                                                        */
/*  RETURNS     :   None.                                                                        */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   CORE_4_0                                                                     */
/*************************************************************************************************/
void HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus (BOOLEAN ca_status)
{
    is_ca_enabled_for_subtitle = ca_status;
}
#endif /* DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE */

#ifdef FEATURE_DAI_SDK
/*************************************************************************************************/
/*  FUNCTION    :   SHIM_IsAttachAudioDecoderAsClockSource()                                     */
/*  DESCRIPTION :   taking decision to attach audio decoder as  clock source.                    */
/*  INPUTS      :   xconnection - valid xcon                                                     */
/*                  es_pid - elementary pid                                                      */
/*  OUTPUTS     :   None.                                                                        */
/*  RETURNS     :   TRUE/FALSE                                                                   */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
static bool SHIM_IsAttachAudioDecoderAsClockSource (XCONNECTION xconnection,
                                                    USHORT es_pid)
{
    bool isAttach = TRUE;

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
    /* When some platforms such as TataSky ASLAN are configured with SWESP memory mode, decoder
     * stops consuming data when we tune from radio service without PCR to AV service.
     * Fix was to not configure decoder as clock source and leave the chain in free running mode.
     */
    if (XCIsLiveSubstitutionAvailable(xconnection))
    {
        isAttach = FALSE;
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG,
                  "skipping AUDIO clock source check for audio only service xcon %u",
                  xconnection);
    }
#elif SHIM_ENABLE_DAI_SDK_SWTSP
    /* During clear pid call for audio, again clock sync device source is reattached with audio
     * decoder. This reattach call causing descrambling failure issue only in DAI enabled service
     * (SW mode). So skipping attach clock source call for audio decoder during clear pid.
     */
    if (XCIsLiveXConnection(xconnection) && (ESD_CLEAR_PID == es_pid))
    {
        isAttach = FALSE;
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */

    return isAttach;
}

/*************************************************************************************************/
/*  FUNCTION    :   SHIM_DaiSdkSetDeviceConfigParams()                                           */
/*  DESCRIPTION :   set the configuration params specific to platform.                           */
/*  INPUTS      :   clock_user_jitter_in_ms - Clock Jitter  in MS                                */
/*                  is_config_descrambler_in_pb_chain -  SWTSP specific device config            */
/*                  is_config_pcr_baseline - SWTSP PCR clock used as clock source or not         */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  Called By   :   SHIM                                                                         */
/*************************************************************************************************/
void SHIM_DaiSdkSetDeviceConfigParams(uint32_t clock_user_jitter_in_ms ,
                                      bool is_config_descrambler_in_pb_chain,
                                      bool is_config_pcr_baseline)
{
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
       SYSTEM_STATUS sysconf_status;
       SYSTEMCONFIG_HANDLE dai_cfg_file_handle;
       bool is_audio_decoder_clock_source = TRUE;
#endif /*SHIM_ENABLE_DAI_SDK_SWTSP*/

#ifdef FEATURE_DRV_KERNEL_TYPE_PACE
    is_config_descrambler_in_pb_chain = FALSE;
#endif /* FEATURE_DRV_KERNEL_TYPE_PACE */

    f_dai_config_param.is_config_descrambler_in_pb_chain = is_config_descrambler_in_pb_chain;
    f_dai_config_param.clock_user_jitter_in_ms           = clock_user_jitter_in_ms;

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    sysconf_status = SYSTEMCONFIG_OpenFile(SHIM_DAI_SDK_DAI_CONFIG_FILENAME,
                                           &dai_cfg_file_handle);
    if (!SYSTEM_STATUS_IS_OK(sysconf_status))
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR,
                  "Could not open DAI config file, status=0X%08x", sysconf_status);
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                               "DAI_DEVICE_CONFIG",
                                                                               "DAI_AVOID_DOLBY_PLUS_CONFIG",
                                                                               &f_dai_config_param.is_avoid_dolby_plus_config)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                      "DAI_DEVICE config read failed for DAI_AVOID_DOLBY_PLUS_CONFIG  stat=0X%08x", sysconf_status);
        }
        else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                               "DAI_DEVICE_CONFIG",
                                                                               "DAI_CONFIG_DYNAMIC_BASELINE",
                                                                               &f_dai_config_param.dynamic_baseline_enabled)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                      "DAI_DEVICE config read failed for DAI_CONFIG_DYNAMIC_BASELINE stat=0X%08x", sysconf_status);
        }
        else if (!SYSTEM_STATUS_IS_OK(sysconf_status = SYSTEMCONFIG_GetBooleanValue(dai_cfg_file_handle,
                                                                               "DAI_DEVICE_CONFIG",
                                                                               "DAI_CONFIG_AUDIO_DECODER_BASELINE",
                                                                               &is_audio_decoder_clock_source)))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,
                      "DAI_DEVICE config read failed for DAI_CONFIG_DYNAMIC_BASELINE stat=0X%08x", sysconf_status);
        }
        sysconf_status = SYSTEMCONFIG_CloseFile(dai_cfg_file_handle);
        if (!SYSTEM_STATUS_IS_OK(sysconf_status))
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR,"Could not close config file status=0X%08x", sysconf_status);
        }
    }
    if( is_config_pcr_baseline == TRUE )
    {
        f_dai_config_param.clocksync_source            = SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER;
    }
    else
    {
        if ( is_audio_decoder_clock_source == TRUE )
        {
            f_dai_config_param.clocksync_source            = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
        }
        else
        {
            f_dai_config_param.clocksync_source            = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
        }
    }
#endif /*SHIM_ENABLE_DAI_SDK_SWTSP*/

    DEMUX_DBG(FEATURE_DMX_CONFIG,
              DMX_IMP_MSG,
              "DAI Device Config: descrambler_in_pb_chain %u, clocksync source %u, clock_user_jitter %ums, avoid_dolby_plus_config %u, dynamic_bl_enabled %u",
              f_dai_config_param.is_config_descrambler_in_pb_chain,
              f_dai_config_param.clocksync_source,
              f_dai_config_param.clock_user_jitter_in_ms,
              f_dai_config_param.is_avoid_dolby_plus_config,
              f_dai_config_param.dynamic_baseline_enabled);
}
#endif /* FEATURE_DAI_SDK */
/* EOF */
