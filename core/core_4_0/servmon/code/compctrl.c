/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  compctrl.c
*  Author              :  John Wood
*  Originated          :  17/01/96 16:07:21
*
*  Description         :  Master control for all the SVM Component
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.76  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:38  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hdiaudio.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_av.h"
#endif
/* API includes */
#include "apitype.h"
#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE
#include "api_ffs.h"
#endif
#include "apisienq.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apigui.h"
#include "apicc.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "apirtc.h"

/* External includes */
#include "xt_t048.h"

/* Intermodule includes */
#include "coretask.h"
#include "database.h"
#include "comp_info.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "enqutils.h"
#include "rtc.h"
#include "dvb.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "si_nq.h"
#include "coredbg.h"
#include "svmccaps.h"
#include "ed_edid.h"
#include "hdtv.h"
#include "core_cfg.h"
#include "svmdvbsi.h"
#include "drv_adapt.h"
#include "xconn.h"
#include "xt_t048.h"
#ifdef ENABLED_WATER_MARKING_SUPPORT
#include "wm_api.h"
#endif /* ENABLED_WATER_MARKING_SUPPORT */

/* Intramodule includes */
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#include "svmnvram.h"
#include "compctrl.h"
#include "svmopctl.h"
#include "svmaudio.h"
#include "svmvideo.h"
#include "svmlsd.h"
#include "svmsub.h"
#include "svmttxt.h"
#include "context.h"
#include "svmdrm.h"
#ifdef ENABLE_SVM_LDAI_SUPPORT
#include "svmldai.h"
#endif
#include "private_data.h"

#ifdef ENABLE_DAI_SDK_SESSION
#include "api_dai_sdk.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
#include "hdwrctrl.h"

#define ADVANCE_OVERRIDE_MAX_COMPONENT_NUM   (2)     /* Maximum Number of components we store override language in advance*/
#define ADVANCE_OVERRIDE_AUDIO_COMP      (0)     /* To store Advance override language for Audio Component */
#define ADVANCE_OVERRIDE_SUBTITLE_COMP   (1)     /* To store Advance override language for Subtitle Component */

typedef struct ADVANCE_OVERRIDE_LANG_
{
    ISO639 override_language;
    SUBTITLE_INFO subtitle_info;
    COMPONENT_OVERRIDE_SELECTION_TYPE override_type;
    OVERRIDE_SELECTION_VALUE value;
    XCONNTYPE next_xconn_type;
    XCONNECTION next_xconnection;
    BOOLEAN is_set;
    BOOLEAN retain_subtitle_off;
}ADVANCE_OVERRIDE_LANG;

/* Global Structure to store Override language for audio and subtitle
   advance_override_lang[0]: Audio Override Language info
   advance_override_lang[1]: Subtitle override language info */

static ADVANCE_OVERRIDE_LANG advance_override_lang[ADVANCE_OVERRIDE_MAX_COMPONENT_NUM];

#if defined (ENABLE_SVM_LDAI_SUPPORT) || defined (FEATURE_DAI_SDK)
typedef struct PENDING_OVERRIDE_AUDIO_LANG_
{
    ISO639 language;
    ULONG preference;
    UBYTE audio_index;
}PENDING_OVERRIDE_AUDIO_LANG;

static PENDING_OVERRIDE_AUDIO_LANG f_pending_override_audio_lang = {{{0,0,0}}, DEFAULT_LANG, 0xFF};
#endif

#if defined (CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined (FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
#define SET_LANGUAGE(src, dest)      memcpy(dest, src, sizeof( ISO639 ) )
#endif

#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE

#define SET_SERVICE_REF(src, dest)   memcpy(dest, src, sizeof( SERVICE_REF ) )

#ifndef MAX_NUM_OVERRIDEN_SERVICES
#define MAX_NUM_OVERRIDEN_SERVICES ( 100 )
#endif

typedef struct _OVERRIDE_LANGAUGES_PER_SERVICE_
{
    BOOLEAN      in_use;
    SERVICE_REF service_ref;
    ISO639      audio_language;
    AUDIO_COMPONENT_TYPE   audio_type;
    ISO639      subtitle_language;
    SUBTITLE_INFO subtitle_info;
} OVERRIDE_LANGAUGES_PER_SERVICE;

/* Global Array to store the list of services & corresponding
 * overridden language for audio & subtitle.
 * Note: Array size is done plus 1 to prevent PC Lint warning.
 * The maximum number of services stored will be
 * MAX_NUM_OVERRIDEN_SERVICES only. */
static OVERRIDE_LANGAUGES_PER_SERVICE f_service_override_language[ MAX_NUM_OVERRIDEN_SERVICES + 1 ];

/* The logic to persist the audio override language per service
 * is to store for the MAX_SERVICE_PER_TS for MAX_TS_PER_NETWORK .
 */
#endif

#ifdef FEATURE_DAI_SDK_SWTSP
typedef struct _SWTSP_CA_CONFIGURE_DATA_
{
    USHORT                  current_aud_ecm_pid;
    USHORT                  current_vid_ecm_pid;
}SWTSP_CA_CONFIGURE_DATA;

SWTSP_CA_CONFIGURE_DATA f_swtsp_ca_config = { 0 };
#endif /* FEATURE_DAI_SDK_SWTSP */

#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE

#ifndef MAX_TS_PER_NETWORK
#define MAX_TS_PER_NETWORK    (25)
#endif

#ifndef MAX_SERVICE_PER_TS
#define MAX_SERVICE_PER_TS    (30)
#endif

#define AUDIO_OVERRIDEN_LANG_INFO_FILENAME     ("audio_lang.bin")

#define INVALID_TS_ID               (0)

#define INVALID_NETWORK_ID          (0)

#define INVALID_SERVICE_ID          (0)

#define AUDIO_LANG_CHECKSUM_SIZE    (4)

typedef struct _OVERRIDE_LANG_SLOT_INFO_
{
    USHORT ts_indx;
    USHORT serv_indx;
    BOOLEAN is_new_ts;
}OVERRIDE_LANG_SLOT_INFO;

typedef struct _SERVICE_AUDIO_LANG_INFO_
{
    AUDIO_COMPONENT_TYPE    audio_type;
    USHORT                  service_id;
    ISO639                  audio_language;
    BOOLEAN                 slot_in_use;
}SERVICE_AUDIO_LANG_INFO;

typedef struct _TRANSPORT_REF_INFO_
{
    SERVICE_AUDIO_LANG_INFO service_lang_info[MAX_SERVICE_PER_TS];
    USHORT                  service_count;
    USHORT                  network_id;
    USHORT                  transport_stream_id;
}TRANSPORT_REF_INFO;

typedef struct _CACHE_OVERRIDE_LANG_DATA_PER_SERVICE_
{
    ULONG checksum;
    TRANSPORT_REF_INFO  ts_info[MAX_TS_PER_NETWORK];
    USHORT              num_active_ts;
}CACHE_OVERRIDE_LANG_DATA_PER_SERVICE;

CACHE_OVERRIDE_LANG_DATA_PER_SERVICE f_audio_cache_data;

#ifdef PERSIST_AUDIO_LANG_TEST_CODE
CACHE_OVERRIDE_LANG_DATA_PER_SERVICE f_audio_cache_data_temp = {0};
#endif

extern FFS_ERROR COREFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                       const BOOLEAN create,  ULONG *file_id, const ULONG open_flag);
extern FFS_ERROR COREFFS_Close(const ULONG file_id);
extern FFS_ERROR COREFFS_Write(const ULONG file_id, const ULONG offset, const UBYTE *data,
                        const ULONG length,const ULONG write_flag);
extern FFS_ERROR COREFFS_Read(const ULONG file_id, const ULONG offset, UBYTE *data,  ULONG * length);
extern FFS_ERROR COREFFS_Delete(const UBYTE *filename);

#endif /* FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE */


#define INVALID_PCR_PID (0)

#define MATCH_MPEG_AUDIO( this_type ) ( ( this_type == MPEG_ONE_AUDIO ) || \
                                        ( this_type == MPEG_TWO_AUDIO ) || \
                                        ( this_type == MPEG_FOUR_AUDIO ) || \
                                        ( this_type == MPEG_TWO_AAC_AUDIO ) || \
                                        ( this_type == MPEG_FOUR_AAC_AUDIO ) )
#define SET_AUDIO_INDEX( variable,value ) { if ( *variable == INVALID_INDEX_TO_SELECT ) { *variable = value; } }


ISO639 NO_LANGUAGE = {{0,0,0}};
SUBTITLE_INFO DEFAULT_SUBTITLE_INFO = {STANDARD_NONE, SUBTITLE_TYPE_NONE};


extern SVM_TIMER svm_timers_array[MAX_TIMERS_SVM];

static BOOLEAN MatchDolbyAudio(AUDIO_COMPONENT_TYPE type);

/*Globle veriable for MONO Support in TataSky MPEG4 STBs*/
static AUDIO_ROUTING audio_routing_pref = AUDIO_NORMAL;
static DIGITAL_AUDIO_SOURCES f_iec958_audio_source = DECODED_PCM;

#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
static BOOLEAN f_is_audio_resource_released = FALSE; /*variable to store the state of the audio resources: if released or not*/
BOOLEAN f_is_audio_output_changed_due_to_release_audio_request = FALSE;
#endif


/* Function Prototypes */
#ifdef BOOTUP_PROFILING_ENABLED
static void Debug_UpdateDecodingInfo(TAG connection, USHORT elementary_pid);
#endif

static void GetComponentInfo(MODULE *self, USHORT service_id, USHORT *es_pid);

static void ProcessEsPid(MODULE *self, USHORT *new_es_pid);

#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE
static BOOLEAN IsAudioOverrideLangAvailable(SERVICE_REF *service_ref, OVERRIDE_LANG_SLOT_INFO *overidden_lang_info);
static void CalculateChecksum(UBYTE *buff, ULONG length, ULONG *checksum);
static STATUS PersistOverriddenAudioLangData(UBYTE* filename, CACHE_OVERRIDE_LANG_DATA_PER_SERVICE* data, ULONG size);
static BOOLEAN IsOverriddenAudioLangPresentinPMT(SERVICE_REF *service_ref,COMPONENT_OVERRIDE_TYPE *type, AUDIO_COMPONENT_IN_PMT* audio_info, UBYTE num_of_audios);
static STATUS GetAudioOverrideLangForService( SERVICE_REF *service_ref, ISO639 *language );
#endif /* FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE */

#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
static BOOLEAN IsRequestedAudioPresentInPMT(USHORT serv_indx, AUDIO_COMPONENT_IN_PMT* audio_info, UBYTE num_of_audios);
static STATUS GetOverrideLangForService( SERVICE_REF *service_ref, COMPONENT_TYPE component, ISO639 *language );
static STATUS GetOverrideTypeForService( SERVICE_REF *service_ref,
                                         COMPONENT_TYPE component,
                                         COMPONENT_OVERRIDE_TYPE *type,
                                          USHORT *serv_indx);
static STATUS FreeServiceIfNoOverride(USHORT indx );
#endif /* CACHE_OVERRIDE_LANGAUGE_PER_SERVICE */

#if defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT)
static void DetermineAudioByHDTVAudioCapsForDD(DIGITAL_AUDIO_SOURCES *audio_result, AUDIO_COMPONENT_TYPE ac3_found);
#endif /* #if defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT) */

static STATUS ClearPCRPid(XC_DECODER_CONSUMER *pdc);
static STATUS ClearComponentPids(MODULE *self);
static STATUS SelectLanguageMatchingAudio( ISO639* reqd_language, AUDIO_COMPONENT_IN_PMT* audio_info,
                                           UBYTE num_of_audios, AUDIO_AVAILABILTIY *availablility,
                                           COMPONENT_OVERRIDE_SELECTION_TYPE override_type,
                                           OVERRIDE_SELECTION_VALUE value );
static AUDIO_SELECTED DetermineActualAudio( DOLBYDIGITAL_STATUS dolby_preference, AUDIO_AVAILABILTIY* availability,
                                            AUDIO_PREFERENCE audio_lang_pref );
static BOOLEAN ContinueSearchingInShortlistedAudio(LANG_PREF pref_level, AUDIO_SELECTED selected_audio, DOLBYDIGITAL_STATUS dolby_preference,
                                                    AUDIO_AVAILABILTIY *availability, UBYTE *box_decode_index,
                                                    UBYTE *digital_port_index, XCONNTYPE conn_type );
/*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
static void ConfigureAudioOutputForAllPorts( ULONG device_number, AUDIO_SELECTED selected_audio,
                                             DOLBYDIGITAL_STATUS dolby_preference, AUDIO_COMPONENT_IN_PMT audio_component );
static STATUS ConfigureDigitalAudioPort( DEVICE_NO cons_device, AUDIO_SELECTED selected_audio, AUDIO_COMPONENT_TYPE audio_type);
static void ConfigureDownMixing (AUDIO_SELECTED audio_found);
static STATUS SetBoxOutputAudioRouting( UBYTE routing );
static AUDIO_ROUTING GetUserPreferredAudioRouting ( void );
static BOOLEAN ChangeInCurrentSubtitleType(SUBTITLE_INFO *new_subtitle_info ,SUBTITLE_INFO *current_subtitle_info);

#if defined(CDI) && defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT)
static void DetermineAudioPrefBasedOnHDTVCapabilities( DIGITAL_AUDIO_USER_PREFERNCE *pref, DIGITAL_AUDIO_FORMAT_PREFERNCE user_pref_format);
#endif

static BOOLEAN IsPidAlreadyUsed(USHORT es_pid, COMPONENT_TYPE *module_num, XC_DECODER_CONSUMER *pdc);
static void CheckAndClearMatchingESPidModules(COMPONENT_TYPE module_num, USHORT matching_es_pid,
                                            BOOLEAN is_pcr_pid, XC_DECODER_CONSUMER *pdc);

void update_dsmcc_component_running (COMPONENT_STATUS comp_status);

/* ULive01121467 */
#if ((defined (PLAYER_USED))||(defined (ENABLE_ABR_LIVE_STREAMING)))
void RestoreDefaultStopMode(VIDEO_STOP_MODES mode);
extern VIDEO_STOP_MODES GetCurrentDefaultFreezeFrameMode(void);
#endif
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
extern void InitSVMDsmccModule(void);
extern void    InitSVMNDSPrivateTriggerModule(void);
extern MODULE *GetSVMDsmccModule (UBYTE module_indx);
extern MODULE *GetSVMNDSPrivateTriggerModule(UBYTE module_indx);

#ifdef ENABLE_MEDIA_GATEWAY
extern STATUS SendPMTLangToCD(XCONNECTION xconnection,
                           ULONG comp_type,
                           void *comp_info,
                           ISO639 current_lang_info,
                           UBYTE total_num);
#endif

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
extern MODULE * GetSVMUserPrivateDataModule(UBYTE module_indx);
extern void InitSVMUserPrivateDataModule(void);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

#ifdef ENABLE_SYNC_AND_GO
static AUDIO_COMPONENT_TYPE MapXStreamTypeToAudioType(XSTREAM_ENCODING_TYPE  encoding_type);
static XSTREAM_ENCODING_TYPE MapAudioTypeToXStreamType(AUDIO_COMPONENT_TYPE audio_type);
static SUBTITLE_COMPONENT_TYPE MapXStreamTypeToSubtitleType(XSTREAM_ENCODING_TYPE  encoding_type);
static XSTREAM_ENCODING_TYPE MapSubtitleTypeToXStreamType(SUBTITLE_COMPONENT_TYPE subt_type);
#endif /* ENABLE_SYNC_AND_GO */

/* A list of all the component modules*/
static MODULE_SET f_modules[XC_MAX_NUM_CONSUMERS];

static STATUS GetAudioAndSubtitlePref(MODULE *self, LANG_PREF preference ,ISO639 *language);

#ifdef ENABLE_MEDIA_GATEWAY
static  STATUS GetUserPrefTranscodeLang( XCONNECTION xconnection, UBYTE comp_type, LANG_PREF preference, ISO639 *langauge);

#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
static STATUS GetIpcStreamingType(CORE_CONNECTION *pcc, XCON_CONTENT_TYPE *ipc_streaming_content_type);
#endif
/*Determine codec change for nw playback xconnection*/
static BOOLEAN IsCodecChangeDetected(XC_DECODER_CONSUMER *pdc, XCONNECTION xconnection, USHORT service_id);


/*CQ:1277469:PIP Enabling multiple decoder based component control*/
/*******************************************************************************
 *
 *  Function Name : InitSVMModules
 *  Description   :  Calls initalise for individual component modules. Also initalises f_modules with
 *                        pointers to component module structures
 *
 *  Parameters    : none
 *  Changes       : f_modules
 *  Returns       : none
 *
 ******************************************************************************/
void InitSVMModules (void)
{
    UBYTE    module_set_indx;

    /* Initialise Component Modules*/
    InitSVMVideoModule();
    InitSVMAudioModule();
    InitSVMLowSpdModule();
    InitSVMSubtitleModule();
    InitSVMTeletextModule();
    InitSVMDsmccModule();
    InitSVMNDSPrivateTriggerModule();
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
       InitSVMUserPrivateDataModule();
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
    /*Initialise f_modules with pointers to component module structures*/
    for (module_set_indx = 0; module_set_indx < XC_MAX_NUM_CONSUMERS; ++module_set_indx)
    {
        f_modules[module_set_indx][CT_VIDEO]        = GetSVMVideoModule(module_set_indx);
        f_modules[module_set_indx][CT_AUDIO]        = GetSVMAudioModule(module_set_indx);
        f_modules[module_set_indx][CT_DATA]            = GetSVMLowSpdModule(module_set_indx);
        f_modules[module_set_indx][CT_SUBTITLES]    = GetSVMSubtitleModule(module_set_indx);
        f_modules[module_set_indx][CT_TELETEXT]        = GetSVMTeletextModule(module_set_indx);
        f_modules[module_set_indx][CT_DSMCC]        = GetSVMDsmccModule(module_set_indx);
        f_modules[module_set_indx][CT_PRIVATE_TRIGGER]        = GetSVMNDSPrivateTriggerModule(module_set_indx);
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
        f_modules[module_set_indx][CT_PRIVATE_DATA] = GetSVMUserPrivateDataModule(module_set_indx);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
    }
}


/*
 * Service monitor and application shared memory incl. component status and audio and
 * subtitles data, semaphore.
 */

/* PMT availablity semaphore to supervise component selection related PMT enquiries */

/*******************************************************************************
 *
 *  Function Name : ProcessEsPid
 *  Description   :  called from UpdatePid. Stops decoding current pids,
 *                 prepares demux for processing new pids, and calls
 *                 StartModule where decoding of the new pids will start
 *
 *  Parameters    : MODULE *self, USHORT *new_es_pid
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static void ProcessEsPid(MODULE *self, USHORT *new_es_pid)
{
    /*
         * Function re-used by audio, video and low speed data modules
         */
    CONSUMER_DEV_TYPE cons_dev_type;
    UBYTE stream_type;
    UBYTE aac_type_byte;
    UBYTE ac3_type = 0;
    CORE_CONNECTION *pcc = self->pdc->cons.pcc;

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                    "Process the PIDs as received for module [%x] pid[%d] newespid[%d] xonn[%d]",
                                    self->type,self->current_es_pid,new_es_pid[0],pcc->conn_type));

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
    if ((self->current_es_pid != new_es_pid[0]) ||
        ((self->type == CT_AUDIO) && (self->extra_module_data.audio_data->ac3_pid != new_es_pid[1])) ||
    /*
         * In case of subtitle, stream type - STREAM_PRIVATE_DATA
         * In case of closed caption pid is video pid. stream type will be video.
         * This will result in to disabling of module and enabling of module,
         * While switching from CC1 to CC2.
         * Switching from Sub to CC will result in to PID change, so there is no problem.
         */
        ((self->current_es_pid == new_es_pid[0]) && (OK==ExtractStreamTypeFromPid(XCGetServiceId(pcc), &stream_type,&aac_type_byte, &ac3_type, self->current_es_pid, pcc->xconnection)) && (stream_type!=self->stream_type)) ||
        /* In case of DASH Playback, new period streams may continue with same PID */
        (XCIsNWFilePlaybackXConnection(pcc->xconnection) && IsNWFilePbkPMTUpdated(pcc->xconnection)))
    {
            /*
             * Module start/stop has been avoided to achieve seamless A/V decoding
             * on DASH period change(PMT UPDATE) and there is no codec change has been detected
             * for the xconn type-XCONNTYPE_NETWORK_FILE_PLAYBACK.
             * Note : For subtitle this is not needed. Because we have faced subtile module
             * not able to start issue for following dash multiperiod usecase.
             * Period 1 : Audio,Video Period 2 : Audio,Video,Subtitle
             */

             XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                            "[multiperiod_dbg:]NWF_XCONN Is PMT updated = %d, Is Codec Change Detected = %d, pid = %d",
                                            IsNWFilePbkPMTUpdated(pcc->xconnection),
                                            IsNWFilePlaybackCodecChangeDetected(pcc->xconnection),new_es_pid[0]));
            if(!(XCIsNWFilePlaybackXConnection(pcc->xconnection) && IsNWFilePbkPMTUpdated(pcc->xconnection)
                                                    && (self->type != CT_SUBTITLES) && (!IsNWFilePlaybackCodecChangeDetected(pcc->xconnection))))
            {
                /*stops the module decoding and clearing the timer related to that module*/
                 XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                                "[multiperiod_dbg:]StopmoduleTriggered for [%x] pid[%d] newespid[%d] xonn[%d]",
                                                self->type,self->current_es_pid,new_es_pid[0],pcc->conn_type));
                StopModule(self);
            }
            else
            {
                 XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                                "[multiperiod_dbg:]StopmoduleNotTriggered for [%x] pid[%d] newespid[%d] xonn[%d]",
                                                self->type,self->current_es_pid,new_es_pid[0],pcc->conn_type));
            }
        /*** CQ1278956 ***/
        /* Modules (next to current module) will be checked if new pid is already used. if used then
         those modules will be stopped and pid will be cleared from demux. */
        STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                        "servide statsu is[%x]",
                                        pcc->service_state.serv_status_mask));

        if(CHECK_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_UPDATE))
        {
            if ((self->current_es_pid != NOT_PRESENT) ||
                ((self->type == CT_AUDIO) && (self->extra_module_data.audio_data->ac3_pid != NOT_PRESENT)))
            {
                STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                                "go for calling ClearComponentPids for current moduele PID[%x]",
                                                self->current_es_pid));

                ClearComponentPids(self);
            }

            if(new_es_pid[0] != NOT_PRESENT)
            {
                STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                                "go for calling CheckAndClearMatchingESPidModules for new ES PID[%x]",
                                                self->current_es_pid));

                CheckAndClearMatchingESPidModules((COMPONENT_TYPE)((ULONG)self->type + 1), new_es_pid[0], FALSE, self->pdc);
            }

            if((self->type == CT_AUDIO)&&(new_es_pid[1] != NOT_PRESENT))
            {
                STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                                "go for calling CheckAndClearMatchingESPidModules for new ES PID[%x]",
                                                new_es_pid[1]));

                /* Decoding will be stopped and module Pid will be cleared from demux
                   if the pid matches with new AC3 pid of Audio module */
                CheckAndClearMatchingESPidModules((COMPONENT_TYPE)((ULONG)self->type + 1), new_es_pid[1], FALSE, self->pdc);
            }
        }

        /* update current running pid */
        (void)XCGetLock();
        if(self->current_es_pid != new_es_pid[0])
        {
            STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                            "Now assign the component current ES PID[%x]",
                                            new_es_pid[0]));

            self->current_es_pid = new_es_pid[0];
        }
        if((self->type == CT_AUDIO) && (self->extra_module_data.audio_data->ac3_pid != new_es_pid[1]))
        {
            self->extra_module_data.audio_data->ac3_pid = new_es_pid[1];
            /*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
            ExtractStreamTypeFromPid(XCGetServiceId(pcc), &stream_type,&aac_type_byte, &ac3_type, new_es_pid[1], pcc->xconnection);
            if(ac3_type == (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM)
            {
                self->extra_module_data.audio_data->ac3_type = AC3_PLUS_AUDIO;
            }
            else if((ac3_type == (UBYTE)DT_AC3_DVB_AUDIO_STREAM)||(stream_type == (UBYTE)STREAM_ATSC_AC3))
            {
                self->extra_module_data.audio_data->ac3_type = AC3_AUDIO;
            }
        }
        (void)XCFreeLock();

        if (self->method->control->SetDemuxPid)
        /* if function defined - i.e skip this for low speed data */
        {
            STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessEsPid",
                                            "Now Go for calling demux pid setting on respective module"));

            (void)(*self->method->control->SetDemuxPid)(self);
        }
    }
    /*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
    else if((self->type == CT_AUDIO) && (cons_dev_type == (ULONG)CDT_DECODER))
    {
        SetDigitalAudioPortConguration(self->pdc->cons.cons_device.dev_no);
    }
}

/*******************************************************************************
 *
 *  Function Name : SetDigitalAudioPortConguration
 *  Description   :  Sets the configurations to the digital output ports like HDMI and SPDIF
 *
 *  Parameters    : Device number[IN]
 *  Changes       : None
 *  Returns       : none
 *
 ******************************************************************************/
void SetDigitalAudioPortConguration(DEVICE_NO cons_device)
{
    DIGITAL_AUDIO_PORT_INFO audio_iec958_info, audio_hdmi_info;
    IEC958_SUPPORT iec958Support = NO_IEC958;
    DIGITAL_AUDIO_SOURCES audio_result = (DIGITAL_AUDIO_SOURCES)0xFF;
    USHORT status = NOT_OK;
#ifdef CDI
    DIGITAL_AUDIO_USER_PREFERNCE pref = DIGITAL_AUDIO_USER_PREF_PCM;
#endif

    if(TRUE == GetDigitalAudioInterfaceCapab())
    {
        GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);
        if(audio_hdmi_info.source_result.result_setting == TRUE)
        {
            status = HDISetDigitalAudioSourceXt(cons_device, HDMI_OUTPUT, audio_hdmi_info.source_result.audio_result);
            if(status != OK)
            {
                AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetDigitalAudioPortConguration", "Setting the configuration to HDMI port failed"));
            }
            audio_hdmi_info.current_set_format = (DIGITAL_AUDIO_FORMAT_PREFERNCE)audio_hdmi_info.source_result.audio_result;
            SetAudioPortInfo(audio_hdmi_info);
            audio_hdmi_info.source_result.result_setting = FALSE;
        }
        /*ULive01490300:Dolby loudness control*/
#ifdef CDI
#if defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT)
#ifdef ENABLE_AUTO_EDID_SUPPORT
        if(IsAutoEdidModeEnabled() == TRUE)
#endif
        {
#ifdef ENABLE_AUTO_EDID_SUPPORT
        if(IsAutoEdidModeEnabled() == TRUE)
#endif
        {
            SetAudioPrefBasedOnHDTVCapabilities(cons_device);
        }
        }
#else
        pref = (DIGITAL_AUDIO_USER_PREFERNCE)audio_hdmi_info.user_pref_format;
        /*The definition of this in SHIM is under feature diversity with the control in defines.mk.
        Also, if the macro is not enabled, SHIM by default returns OK*/
        status = HDISHIM_SetDigitalAudioOutputPreference(cons_device, HDMI_OUTPUT, pref);
        if(status != OK)
        {
            AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetDigitalAudioPortConguration", "HDISHIM_SetDigitalAudioOutputPreference HDMI port failed"));
        }
#endif
#endif
        GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_iec958_info);
        if(audio_iec958_info.source_result.result_setting == TRUE)
        {
            status = HDISetDigitalAudioSourceXt(cons_device, IEC958_OUTPUT, audio_iec958_info.source_result.audio_result);
            if(status != OK)
            {
                AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetDigitalAudioPortConguration", "Setting the configuration to IEC958 port failed"));
            }
            audio_iec958_info.current_set_format = (DIGITAL_AUDIO_FORMAT_PREFERNCE)audio_iec958_info.source_result.audio_result;
            SetAudioPortInfo(audio_iec958_info);
            audio_iec958_info.source_result.result_setting = FALSE;
        }
        /*ULive01490300:Dolby loudness control*/
#ifdef CDI
        pref = (DIGITAL_AUDIO_USER_PREFERNCE)audio_iec958_info.user_pref_format;
        /*The definition of this in SHIM is under feature diversity with the control in defines.mk.
            Also, if the macro is not enabled, SHIM by default returns OK*/
        status = HDISHIM_SetDigitalAudioOutputPreference(cons_device, IEC958_OUTPUT, pref);
        if(status != OK)
        {
            AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetDigitalAudioPortConguration", "HDISHIM_SetDigitalAudioOutputPreference IEC958 port failed"));
        }
#endif
    }
    else
    {
        iec958Support = (IEC958_SUPPORT)GetIEC958Support();
        if (iec958Support == SWITCHABLE || iec958Support == FIXED_PCM)
        {
            GetIEC958AudioSourceResult(&audio_result);
            status = HDISetIEC958AudioSourceXt(cons_device, audio_result);
            if(status != OK)
            {
                AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetDigitalAudioPortConguration", "Setting the configuration to IEC958 port failed"));
            }
            SetIEC958AudioSource(audio_result);
        }
    }
}

/*ULive01490300:Dolby loudness control*/
#if defined(CDI) && defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : SetAudioPrefBasedOnHDTVCapabilities
 *  Description   : Sets the audio preference based on HDTV capabilities
 *
 *  Parameters    : DEVICE_NO cons_device
 *  Changes       : Audio output preference
 *  Returns       : none
 *
 ******************************************************************************/
void SetAudioPrefBasedOnHDTVCapabilities(DEVICE_NO cons_device)
{
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info;
    DIGITAL_AUDIO_USER_PREFERNCE pref = DIGITAL_AUDIO_USER_PREF_PCM;
    STATUS status  = NOT_OK;

    GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT, &audio_hdmi_info);
    DetermineAudioPrefBasedOnHDTVCapabilities(&pref, audio_hdmi_info.user_pref_format);
    /*The definition of this in SHIM is under feature diversity with the control in defines.mk.
    Also, if the macro is not enabled, SHIM by default returns OK*/
    status = HDISHIM_SetDigitalAudioOutputPreference(cons_device, HDMI_OUTPUT, pref);
    if(status != OK)
    {
        AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetAudioPrefBasedOnHDTVCapabilities", "HDISHIM_SetDigitalAudioOutputPreference HDMI port failed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : DetermineAudioPrefBasedOnHDTVCapabilities
 *  Description   : Gives the audio preference based on HDTV capabilities
 *
 *  Parameters    : pref[IN/OUT]
 *                  user_pref_format[IN]
 *  Changes       : None
 *  Returns       : none
 *
 ******************************************************************************/
static void DetermineAudioPrefBasedOnHDTVCapabilities(DIGITAL_AUDIO_USER_PREFERNCE *pref, DIGITAL_AUDIO_FORMAT_PREFERNCE user_pref_format)
{
    EDID_SAD sad = {0};
    USHORT status = NOT_OK;

    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DetermineAudioPrefBasedOnHDTVCapabilities", "Getting the preference"));
    if (user_pref_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF)
    {
        status = HDTVGetAudioSupport (EDID_AUDIO_AC3_PLUS, &sad);
        if(status == OK)
        {
            *pref = DIGITAL_AUDIO_USER_PREF_AC3_PLUS;
        }
        else
        {
            /* This means AC3+ decoding is not supported, check to see if AC3 decoding is supported. */
            status = HDTVGetAudioSupport (EDID_AUDIO_AC3, &sad);
            if(status == OK)
            {
                *pref = DIGITAL_AUDIO_USER_PREF_AC3;
            }
            else
            {
                /* This means that HDTV does not supports AC3/ AC3+ Decoding
                *  Override pref due to hardware limitations.*/
                *pref = DIGITAL_AUDIO_USER_PREF_PCM;
            }
        }
    }
    else if (user_pref_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF)
    {
        status = HDTVGetAudioSupport (EDID_AUDIO_AC3, &sad);
        if(status == OK)
        {
            *pref = DIGITAL_AUDIO_USER_PREF_AC3;
        }
        else
        {
        /* This means that HDTV does not supports AC3 Decoding.
         * Override pref due to hardware limitations.*/
            *pref = DIGITAL_AUDIO_USER_PREF_PCM;
        }
    }
    else /*PCM user preference*/
    {
        *pref = DIGITAL_AUDIO_USER_PREF_PCM;
    }
    AUDIO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DetermineAudioPrefBasedOnHDTVCapabilities", "preference %d", *pref));
}
#endif

/*******************************************************************************
 *
 *  Function Name    : ClearPCRPid
 *  Description         :  Clears the PCR pid
 *
 *  Parameters        : XC_DECODER_CONSUMER
 *  Returns             : status
 *
 ******************************************************************************/
STATUS ClearPCRPid(XC_DECODER_CONSUMER *pdc)
{
    ESDESC es_desc;
    HDI_STATUS status = NOT_OK;
    XC_DEMUX *pdemux = pdc->cons.pcc->pdemux;

    /* From Demux capabilites, check if the the clearing of Component PIDS is supported */
    if (NULL != pdemux)
    {
        if(TRUE == IsClearPidSupported(pdemux->demux_device.dev_no))
        {
            /* ULive01170731-OTT VOD development in CORE */
            if((pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING)||
               (pdc->cons.pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)||
               (pdc->cons.pcc->conn_id == GetXconnIdForAbrVod()))
            {
                /* Disable the PCR recovery, before clearing the PCR Pids */
                if(TRUE == pdemux->pcr_recovery_enabled )
                {
                    (void)HDIDisablePcrRecoveryXt(pdemux->demux_device.dev_no);
                    (void)XCGetLock();
                    pdemux->pcr_pid = INVALID_PCR_PID;
                    pdemux->pcr_recovery_enabled = FALSE;
                    (void) XCFreeLock();
                }

                es_desc.type = ESD_PCR;
                es_desc.es_pid = ESD_CLEAR_PID;

                /* CR 1273069 - IP PVR - Demux Sharing support */
                status = SetConsumerPids (pdemux->demux_device.dev_no, pdc->cons.pcc->xconnection, 1, &es_desc);

                XCONN_LEVEL1_DBG ((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ClearPCRPid", " SetConsumerPids returns %d", status));

            }
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ClearPCRPid",
                                                "Clearing of PIDS Not Supported by Drivers for device_no %ld",
                                                pdemux->demux_device.dev_no));
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ClearPCRPid",
                                        "Demux is not yet configured for xconn [%d]",pdc->cons.pcc->xconnection));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name    : ClearComponentPids
 *  Description         :  Clears the Component pids
 *
 *  Parameters        : MODULE *self
 *  Returns             : status
 *
 ******************************************************************************/
STATUS ClearComponentPids(MODULE *self)
{
    ESDESC es_desc;
    HDI_STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = self->pdc->cons.pcc;

    if((self != NULL) && (pcc != NULL))
    {

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
        /* For Private data , Currently ES_PID value is not set to the Demux so clearing the
                ES_PID should not be called */
        if( self->type == CT_PRIVATE_DATA )
        {
            status = OK;
        }
        else
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
        {
        /* From Demux capabilites, check if the the clearing of Component PIDS is supported */
            if(TRUE == IsClearPidSupported(pcc->pdemux->demux_device.dev_no))
            {
                if(self->type == CT_AUDIO)
                {
                    switch (self->stream_type)
                    {
                        case STREAM_ATSC_AC3:
                            es_desc.type = ESD_AUDIO_AC3;
                        break;
                        case STREAM_ATSC_AC3_PLUS:
                        case STREAM_PRIVATE_DATA:
                        {
                            UBYTE ac3_type, aac_type,stream_type;

                            /* Rely on self->current_es_pid in ExtractStreamTypeFromPid() */
                            ExtractStreamTypeFromPid(XCGetServiceId(pcc),
                                                        &stream_type,
                                                        &aac_type,
                                                        &ac3_type,
                                                        self->current_es_pid,
                                                        pcc->xconnection);

                            if(ac3_type == (UBYTE)DT_AC3_PLUS_DVB_AUDIO_STREAM)
                            {
                                es_desc.type = ESD_AUDIO_DOLBY_PLUS;
                            }
                            else
                            {
                                es_desc.type = ESD_AUDIO_AC3;
                            }
                        }
                        break;

                        case MPEG_4_AUDIO:
                            es_desc.type = ESD_AUDIO_MPEG4;
                        break;

                        case MPEG_4_AAC_AUDIO:
                            es_desc.type = ESD_AUDIO_MPEG4_HE_AAC;
                        break;

                        case MPEG_2_AAC_AUDIO:
                            es_desc.type = ESD_AUDIO_MPEG2_AAC;
                        break;

                        default:
                            es_desc.type = ESD_AUDIO;
                        break;
                    }
                }
                else if(self->type == CT_VIDEO)
                {
                    switch (self->stream_type)
                    {
                        case HEVC_VIDEO:
                            es_desc.type = ESD_VIDEO_HEVC;
                            break;
                        case MPEG_4_VIDEO:
                            es_desc.type = ESD_VIDEO_MPEG4;
                            break;

                        case MPEG_4_PART2_VIDEO:
                            es_desc.type = ESD_VIDEO_MPEG4_P2;
                            break;

                        default:
                            es_desc.type = ESD_VIDEO;
                            break;
                    }
                }
                else if(self->type == CT_TELETEXT)
                {
                    es_desc.type = ESD_TELETEXT;
                }
                else if(self->type == CT_SUBTITLES)
                {
                    es_desc.type = ESD_SUBTITLE;
                }

                es_desc.es_pid = ESD_CLEAR_PID;

                 XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ClearComponentPids",
                                                "Component_Type %d Stream_Type %d",
                                                self->type,es_desc.type));

                /* CR 1273069 - IP PVR - Demux Sharing support */
                status = SetConsumerPids (pcc->pdemux->demux_device.dev_no,
                                          pcc->xconnection,
                                          1,
                                          &es_desc);
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ClearComponentPids",
                                                    "Clearing of PIDS Not Supported by Drivers for device_no %ld",
                                                    pcc->pdemux->demux_device.dev_no));
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : DisableModule
 *  Description   :  Stops module decoding and updates module data
 *
 *  Parameters    : MODULE *self
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DisableModule(MODULE *self)
{
    UBYTE i;

#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif
    if ((self->current_es_pid != NOT_PRESENT) ||
        ((self->type == CT_AUDIO) && (self->extra_module_data.audio_data->ac3_pid != NOT_PRESENT)))
    /* unless a pid is defined, we need not do anything */
    {
        /* Check if we need to clear down a timer */
        if (ComponentState(self) == CS_WAITING_RUNNING)
        {
            for (i = 0; i < MAX_TIMERS_SVM; i++)
            {
                /* find a timer in svm_timers_array if there is one*/
                if ((svm_timers_array[i].in_use) &&
                    (svm_timers_array[i].timer_id == self->timer_id))
                {
                   /* found a timer we need to clear */
                   break;
                }
            }

            if (i != MAX_TIMERS_SVM)
            {
                /* timer to clear was found */
                (void)TimerClearTimerEx(SVM_TASK, svm_timers_array[i].timer_id);
                self->timer_id = NULL_TIMER;
                svm_timers_array[i].in_use = FALSE;
            }
        }

        (void)XCGetLock();

        if ((self->type == CT_AUDIO) && (self->extra_module_data.audio_data->ac3_pid != NOT_PRESENT))
        {
            self->extra_module_data.audio_data->ac3_pid = NOT_PRESENT;
            self->extra_module_data.audio_data->ac3_type = NO_AUDIO;
        }
        /* ULive01477257: [SK7019] Audio is not consistent with highlighted cell on Mosaic service after re-insert signal feed. */
        /* For mosaic services, pids.Get() should not be reset here since it's using different method to retrieve audio's pid */

        (void)XCFreeLock();

#ifdef ENABLE_DAI_SDK_SESSION
        /* disable the component on dai-sdk before stop decoding */
        (void)XCONN_GetDAISessionCallback(&callback);

        if((callback != NULL) && (self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
           ((self->type == CT_VIDEO) || (self->type == CT_AUDIO)))
        {
            data.xconn = self->pdc->cons.pcc->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            data.comp_type = self->type;
            data.comp_control = E_XCONN_DAI_SESSION_CONTROL_STOP;
            callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL, data);
        }
#endif

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: XCONN event needed by IRIS-WRAPPER to stop injection in SWESP */
#ifdef IRIS_LIVE
        /* disable the component on dai-sdk before stop decoding */
        XCON_IRIS_HandleStopDecoding(self->pdc->cons.pcc, self->type,
                                    self->running_status);
#endif
        /* END_IRIS_LIVE */

        (void)self->method->control->StopDecoding(self);

        /* Clear the Component Pids */
        (void)ClearComponentPids(self);

        self->current_es_pid = NOT_PRESENT;
    }

    /*** CQ1278956 ***/
    /* If any module's old es pid matches with other module's newly selected pid then
       the module will be stopped, pid will be cleared and pid will be reset before
       processing the other module. But component state will be other than CS_NOT_RUNNING.
       So Reset component state to CS_NOT_RUNNING and current language to NO_LANGUAGE
       (incase of subtitle or audio module) if no pid is selected for the module. */
    if(CS_NOT_RUNNING != ComponentState(self))
    {
        if (( self->type == CT_AUDIO ) || ( self->type == CT_SUBTITLES ))
        /* for audio and subtitles modules that include a LanguageData struct */
        {
            UpdateCurrentLanguageData(self, DEFAULT_LANG, NO_LANGUAGE, DEFAULT_SUBTITLE_INFO);
        }

        UpdateComponentStatus(self, CS_NOT_RUNNING);
    }
}


/*******************************************************************************
 *
 *  Function Name : UpdatePid
 *  Description   :  updates pids of the given elementary stream for the given xconnection
 *
 *  Parameters    : MODULE *self, USHORT service_id
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void UpdatePid(MODULE *self, USHORT service_id)
{
    USHORT new_es_pid[2];

    /* new_es_pid[0] is used by all modules to store the PID.
      * new_es_pid[1] currently used only by audio_module
      */

    new_es_pid[0] = new_es_pid[1] = NOT_PRESENT;

    /* GetPid */
    self->method->update->pids.Get(self, service_id, new_es_pid);

    if (new_es_pid[0] != NOT_PRESENT || new_es_pid[1] != NOT_PRESENT )
    {
        ProcessEsPid(self, new_es_pid);
    }
    else /* new_es_pid == NOT_PRESENT */
    {
        /* we have lost the PID for video */
        DisableModule(self);
    }
}

#if defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT)
/*******************************************************************************
 *
 *  Function Name     : DetermineAudioByHDTVAudioCapsForDD
 *  Description       : Identifies the Dolby Audio Decoding capability of HDTV
 *                      depending on the EDID data; sets audio_result accordingly.
 *                      CQ1469859
 *
 *  Parameters        : IN-   ac3_found,IN/ OUT - *audio_result
 *  Changes           : *audio_result
 *  Returns           : hdtv_supports_ac3_decoding
 *
 ******************************************************************************/
static void DetermineAudioByHDTVAudioCapsForDD(DIGITAL_AUDIO_SOURCES *audio_result, AUDIO_COMPONENT_TYPE ac3_found)
{
    STATUS status = NOT_OK;
    EDID_SAD sad = {0};

    if(DECODED_PCM != *audio_result)
    {
        if (ac3_found == AC3_PLUS_AUDIO)
        {
            status = HDTVGetAudioSupport (EDID_AUDIO_AC3_PLUS, &sad);
            if(status == ILLEGAL_FEATURE)
        {
                /* This means AC3+ decoding is not supported, check to see if AC3 decoding is supported. */
         status = HDTVGetAudioSupport (EDID_AUDIO_AC3, &sad);
         if(status == OK)
         {
                    *audio_result = TRANSCODED_AC3;
                }
                else
                {
                    /* This means that HDTV does not supports AC3/ AC3+ Decoding
                    *  Override audio_result due to hardware limitations.*/
                    *audio_result = DECODED_PCM;
                }
            }
        }
        else if (ac3_found == AC3_AUDIO)
        {
            status = HDTVGetAudioSupport (EDID_AUDIO_AC3, &sad);
            /* This means that HDTV does not supports AC3 Decoding.
            *  Override audio_result due to hardware limitations.*/
            if(status == ILLEGAL_FEATURE)
            {
                *audio_result = DECODED_PCM;
            }
         }
    }
}
#endif /* #if defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT) */

#ifdef ENABLE_SYNC_AND_GO
/*******************************************************************************
 *
 *  Function Name     : SetTranscodeResumeLanguage
 *  Description       : Queries the Language in which transcoding should be done for
 *                      a Transcode Resume session and sets the same in MODULE so the
 *                      component PIDS are selected accordingly.
 *  Parameters        : pcc- CORE_CONNECTION structure for the Xconn
 *                      self - Module for which the language is set
 *  Changes           :
 *  Returns           : OK - Success
 *                      NOT_OK - Failure
 ******************************************************************************/
STATUS SetTranscodeResumeLanguage(XCONNECTION xconn, COMPONENT_TYPE comp_type, LANGUAGE_DATA *lang_data)
{
    STATUS ret_status = NOT_OK;
    XSTATUS x_status = X_OK;
    XCONN_EXT_INFO xconn_ext_info;
    XTVSTREAM_INFO audio_stream_info[MW_MAX_STREAM_ENCODING_TYPE_SIZE];
    XTVSTREAM_INFO subt_stream_info[MW_MAX_STREAM_ENCODING_TYPE_SIZE];
    XTVSTREAM_INFO *p_stream_info = NULL;
    UBYTE indx = 0;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "SetTranscodeResumeLanguage","comp_type %d",comp_type));

    memset(&xconn_ext_info, 0 , sizeof(xconn_ext_info));
    memset(audio_stream_info, 0 , sizeof(audio_stream_info));
    memset(subt_stream_info, 0 , sizeof(subt_stream_info));

    xconn_ext_info.INFO.transcode.trans_info_mask = (XULONG)(TRANSCODE_INFO_TYPE_IS_APPEND |
                                                             TRANSCODE_INFO_TYPE_STREAM_INFO);
    xconn_ext_info.INFO.transcode.cur_transcode_stream_info.num_of_audio_stream_info =
        xconn_ext_info.INFO.transcode.cur_transcode_stream_info.num_of_subtitle_stream_info = MW_MAX_STREAM_ENCODING_TYPE_SIZE;
    xconn_ext_info.INFO.transcode.cur_transcode_stream_info.audio_stream_info_array = audio_stream_info;
    xconn_ext_info.INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array = subt_stream_info;

    x_status = X48_GetXconnExtendedInfo(xconn,
                                        TRANSCODE_EXT_INFO,
                                        &xconn_ext_info);

    if (x_status == X_OK)
    {
        if (xconn_ext_info.INFO.transcode.is_append == XTRUE)
        {
            if (comp_type == CT_AUDIO)
            {
                for(indx = 0; indx < xconn_ext_info.INFO.transcode.cur_transcode_stream_info.num_of_audio_stream_info;
                    indx++)
                {
                    p_stream_info = &(xconn_ext_info.INFO.transcode.cur_transcode_stream_info.audio_stream_info_array[indx]);

                    if ((p_stream_info->encoding_type >= XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3) &&
                         (p_stream_info->encoding_type <= XSTREAM_ENCODING_TYPE_AUDIO_EAC3))
                    {
                        (void)XCGetLock();
                        lang_data->override_language.lang[0] = p_stream_info->lang[0];
                        lang_data->override_language.lang[1] = p_stream_info->lang[1];
                        lang_data->override_language.lang[2] = p_stream_info->lang[2];

                        lang_data->override_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
                        lang_data->value.audio_comp_type = MapXStreamTypeToAudioType(p_stream_info->encoding_type);
                        (void)XCFreeLock();
                        ret_status = OK;
                        break;
                    }
                }
            }
            else if (comp_type == CT_SUBTITLES)
            {
                for(indx = 0; indx < xconn_ext_info.INFO.transcode.cur_transcode_stream_info.num_of_subtitle_stream_info;
                    indx++)
                {
                    p_stream_info = &(xconn_ext_info.INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array[indx]);

                    if ((p_stream_info->encoding_type  == XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_743) ||
                         (p_stream_info->encoding_type == XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_706))
                    {
                        (void)XCGetLock();
                        lang_data->override_language.lang[0] = p_stream_info->lang[0];
                        lang_data->override_language.lang[1] = p_stream_info->lang[1];
                        lang_data->override_language.lang[2] = p_stream_info->lang[2];

                        lang_data->override_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
                        lang_data->value.sub_type = MapXStreamTypeToSubtitleType(p_stream_info->encoding_type);
                        (void)XCFreeLock();
                        ret_status = OK;
                        break;
                    }
                }
            }
        }
        else
        {
            ret_status = OK;
        }
    }
    else
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                         "SetTranscodeResumeLanguage",
                         "X48_GetXconnExtendedInfo !!!"));
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name     : SetTranscodeLanguageInCatalog
 *  Description       : Update the audio language and audio component type in catalog
 *                      if its a new Transcoding
 *  Parameters        : pcc- CORE_CONNECTION structure for the Xconn
 *                      self - Module from which the language is retrieved
 *  Changes           :
 *  Returns           : OK - Success
 *                      NOT_OK - Failure
 ******************************************************************************/
STATUS SetTranscodeLanguageInCatalog(XCONNECTION xconn, ISO639 *audio_lang, ISO639 *subtitle_lang)
{
    STATUS ret_status = NOT_OK;
    XSTATUS x_status = X_OK;
    XCONN_EXT_INFO xconn_ext_info;
    XTVSTREAM_INFO audio_stream_info[MW_MAX_STREAM_ENCODING_TYPE_SIZE];
    XTVSTREAM_INFO subt_stream_info[MW_MAX_STREAM_ENCODING_TYPE_SIZE];
    AUDIO_COMPONENT_TYPE audio_comp_type = NO_AUDIO;
    SELECTED_COMPONENT_INFO subtitle_comp_info = {0};

    memset(&xconn_ext_info, 0 , sizeof(xconn_ext_info));

    xconn_ext_info.INFO.transcode.trans_info_mask = (XULONG)(TRANSCODE_INFO_TYPE_IS_APPEND);
    x_status = X48_GetXconnExtendedInfo(xconn,
                                        TRANSCODE_EXT_INFO,
                                        &xconn_ext_info);

    if (x_status == X_OK)
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "SetTranscodeLanguageInCatalog",
                         "IS Append is %u",xconn_ext_info.INFO.transcode.is_append));

        /* Check to ensure its a fresh transcode and not a resume of suspended booking */
        if (xconn_ext_info.INFO.transcode.is_append == XFALSE)
        {
            memset(&xconn_ext_info, 0 , sizeof(xconn_ext_info));

            if (audio_lang != NULL)
            {
                (void)XCGetAudioType(xconn, (USHORT *)&audio_comp_type);
                audio_stream_info[0].encoding_type = MapAudioTypeToXStreamType(audio_comp_type);

                memset(audio_stream_info, 0 , sizeof(audio_stream_info));
                audio_stream_info[0].lang[0] = audio_lang->lang[0];
                audio_stream_info[0].lang[1] = audio_lang->lang[1];
                audio_stream_info[0].lang[2] = audio_lang->lang[2];

                XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "SetTranscodeLanguageInCatalog",
                                 "audio_comp_type %u encoding_type = %u lang = %s",
                                 audio_comp_type, audio_stream_info[0].encoding_type,
                                 audio_stream_info[0].lang));

                xconn_ext_info.INFO.transcode.cur_transcode_stream_info.num_of_audio_stream_info = MW_MAX_STREAM_ENCODING_TYPE_SIZE;
                xconn_ext_info.INFO.transcode.cur_transcode_stream_info.audio_stream_info_array = audio_stream_info;
            }
            if (subtitle_lang != NULL)
            {
                memset(subt_stream_info, 0 , sizeof(subt_stream_info));
                /* Determine the subtitle encoding type */
                ExtractSelectedComponentInfo(0, xconn, &subtitle_comp_info);
                subt_stream_info[0].encoding_type = MapSubtitleTypeToXStreamType(subtitle_comp_info.info.sub_info.standard);

                memset(subt_stream_info, 0 , sizeof(subt_stream_info));
                subt_stream_info[0].lang[0] = subtitle_lang->lang[0];
                subt_stream_info[0].lang[1] = subtitle_lang->lang[1];
                subt_stream_info[0].lang[2] = subtitle_lang->lang[2];

                 XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "SetTranscodeLanguageInCatalog",
                                 "subtitle_comp_type %u encoding_type = %u lang = %s",
                                 subtitle_comp_info.info.sub_info.standard, subt_stream_info[0].encoding_type,
                                 subt_stream_info[0].lang));

                xconn_ext_info.INFO.transcode.cur_transcode_stream_info.num_of_subtitle_stream_info = MW_MAX_STREAM_ENCODING_TYPE_SIZE;
                xconn_ext_info.INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array = subt_stream_info;
            }

            xconn_ext_info.INFO.transcode.trans_info_mask = (XULONG)(TRANSCODE_INFO_TYPE_STREAM_INFO);
            x_status = X48_SetXconnExtendedInfo(xconn,
                                                TRANSCODE_EXT_INFO,
                                                &xconn_ext_info);
            if (x_status != X_OK)
            {
                XCONN_LEVEL3_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                 "SetTranscodeLanguageInCatalog",
                                 "X48_SetXconnExtendedInfo Failed to set the Transcode language !!!"));
            }
            else
            {
                ret_status = OK;
            }
        }
        else
        {
            ret_status = OK;
        }
    }
    else
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                         "SetTranscodeLanguageInCatalog",
                         "X48_GetXconnExtendedInfo !!!"));
    }
    return ret_status;
}

#endif /* ENABLE_SYNC_AND_GO */

/*******************************************************************************
 *
 *  Function Name : SetIEC958AudioSource
 *  Description   : Used to memorize the audio source set for IEC958 port
 *  Arguments     : iec958_audio_source
 *  Modifies      : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/
void SetIEC958AudioSource(DIGITAL_AUDIO_SOURCES iec958_audio_source)
{
    f_iec958_audio_source = iec958_audio_source;
}

/*******************************************************************************
 *
 *  Function Name : GetIEC958AudioSource
 *  Description   : Used to get the audio source set for IEC958 port
 *  Arguments     : None
 *  Modifies      : None
 *  Returns       : f_iec958_audio_source
 *
 ******************************************************************************/
DIGITAL_AUDIO_SOURCES GetIEC958AudioSource(void)
{
    return(f_iec958_audio_source);
}

/*******************************************************************************
 *
 *  Function Name : MapStreamValueToAudioType
 *  Description   : Converts the DVB standard audio stream type as obtained in the
 *                  stream to the AUDIO_COMPONENT_TYPE enum used within Core.
 *
 *  Parameters    : UBYTE stream_type
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE MapStreamValueToAudioType(UBYTE stream_type)
{
    AUDIO_COMPONENT_TYPE audio_type = NO_AUDIO;

    AUDIO_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
               "MapStreamValueToAudioType", "stream_type = %d", stream_type));

    switch ( stream_type )
    {
        case MPEG_1_AUDIO:
            audio_type = MPEG_ONE_AUDIO;
            break;

        case MPEG_2_AUDIO:
            audio_type = MPEG_TWO_AUDIO;
            break;

        case MPEG_4_AUDIO:
            audio_type = MPEG_FOUR_AUDIO;
            break;

        case MPEG_2_AAC_AUDIO:
            audio_type = MPEG_TWO_AAC_AUDIO;
            break;

        case MPEG_4_AAC_AUDIO:
            audio_type = MPEG_FOUR_AAC_AUDIO;
            break;

        case STREAM_ATSC_AC3:
            audio_type = AC3_AUDIO;
            break;

        default:
            audio_type = NO_AUDIO;
            break;
    }

    AUDIO_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
               "MapStreamValueToAudioType", "audio_type = %d", audio_type));

    return (UBYTE)(audio_type);
}

/*******************************************************************************
 *
 *  Function Name : MapAudioTypeToStreamValue
 *  Description   : Converts AUDIO_COMPONENT_TYPE to the AUDIO_SELECTED type.
 *
 *  Parameters    : AUDIO_COMPONENT_TYPE audio_type
 *  Changes       :
 *  Returns       : AUDIO_SELECTED stream_type
 *
 ******************************************************************************/
AUDIO_SELECTED MapAudioTypeToStreamValue(AUDIO_COMPONENT_TYPE audio_type)
{
    AUDIO_SELECTED stream_type = AUDIO_SELECTED_NONE;

    AUDIO_DBG(( CORE_SEVERITY_ENTRY, INS_FILE_LINE, "MapAudioTypeToStreamValue",
                "audio_type = %d", audio_type));

    switch (audio_type)
    {
        case MPEG_ONE_AUDIO:
        case MPEG_TWO_AUDIO:
        case MPEG_FOUR_AUDIO:
             stream_type = AUDIO_SELECTED_MPEG_ONLY;
             break;

        case MPEG_TWO_AAC_AUDIO:
        case MPEG_FOUR_AAC_AUDIO:
             stream_type = AUDIO_SELECTED_BOTH_DOLBY_MPEG;
             break;

        case AC3_AUDIO:
        case AC3_PLUS_AUDIO:
             stream_type = AUDIO_SELECTED_DOLBY_ONLY;
             break;

        default:
            stream_type = AUDIO_SELECTED_NONE;
            break;
    }

    AUDIO_DBG(( CORE_SEVERITY_EXIT, INS_FILE_LINE, "MapAudioTypeToStreamValue",
                "stream_type = %d", stream_type));

    return stream_type;
}

#ifdef ENABLE_SYNC_AND_GO
/*******************************************************************************
 *
 *  Function Name : MapXStreamTypeToAudioType
 *  Description   : Converts the XSTREAM ENCODING TYPE to the AUDIO_COMPONENT_TYPE enum used within Core.
 *
 *  Parameters    : XSTREAM_ENCODING_TYPE encoding_type
 *  Changes       :
 *  Returns       : AUDIO_COMPONENT_TYPE
 *
 ******************************************************************************/
static AUDIO_COMPONENT_TYPE MapXStreamTypeToAudioType(XSTREAM_ENCODING_TYPE  encoding_type)
{
    AUDIO_COMPONENT_TYPE audio_type = NO_AUDIO;

    switch ( encoding_type )
    {
        case XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3:
            audio_type = MPEG_ONE_AUDIO;
            break;

        case XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3:
            audio_type = MPEG_TWO_AUDIO;
            break;

        case XSTREAM_ENCODING_TYPE_AUDIO_AAC:
            audio_type = MPEG_TWO_AAC_AUDIO;
            break;

        case XSTREAM_ENCODING_TYPE_AUDIO_AC3:
            audio_type = AC3_AUDIO;
            break;

        case XSTREAM_ENCODING_TYPE_AUDIO_EAC3:
            audio_type = AC3_PLUS_AUDIO;
            break;

        default:
            audio_type = NO_AUDIO;
            break;
    }
    return audio_type;
}

/*******************************************************************************
 *
 *  Function Name : MapXStreamTypeToSubtitleType
 *  Description   : Converts the XSTREAM ENCODING TYPE to the SUBTITLE_COMPONENT_TYPE
 *                  enum used within Core.
 *
 *  Parameters    : XSTREAM_ENCODING_TYPE encoding_type
 *  Changes       :
 *  Returns       : SUBTITLE_COMPONENT_TYPE
 *
 ******************************************************************************/
static SUBTITLE_COMPONENT_TYPE MapXStreamTypeToSubtitleType(XSTREAM_ENCODING_TYPE  encoding_type)
{
    SUBTITLE_COMPONENT_TYPE subtitle_type;

    switch ( encoding_type )
    {
        case XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_743:
            subtitle_type = DVB_SUBTITLE;
            break;

        case XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_706:
            subtitle_type = TTXT_SUBTITLE;
            break;

        default:
            subtitle_type = 0xFF;
            break;
    }
    return subtitle_type;
}

/*******************************************************************************
 *
 *  Function Name : MapAudioTypeToXStreamType
 *  Description   : Converts the AUDIO_COMPONENT_TYPE to XSTREAM ENCODING TYPE
 *
 *  Parameters    : AUDIO_COMPONENT_TYPE audio_type
 *  Changes       :
 *  Returns       : XSTREAM_ENCODING_TYPE
 *
 ******************************************************************************/
static XSTREAM_ENCODING_TYPE MapAudioTypeToXStreamType(AUDIO_COMPONENT_TYPE audio_type)
{
    XSTREAM_ENCODING_TYPE  encoding_type = XSTREAM_ENCODING_TYPE_UNDEF;

    switch ( audio_type )
    {
        case MPEG_ONE_AUDIO:
            encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3;
            break;

        case MPEG_TWO_AUDIO:
            encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3;
            break;

        case MPEG_TWO_AAC_AUDIO:
            encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_AAC;
            break;

        case AC3_AUDIO:
            encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_AC3;
            break;

        case AC3_PLUS_AUDIO:
            encoding_type = XSTREAM_ENCODING_TYPE_AUDIO_EAC3;
            break;

        default:
            encoding_type = XSTREAM_ENCODING_TYPE_UNDEF;
            break;
    }
    return encoding_type;
}

/*******************************************************************************
 *
 *  Function Name : MapSubtitleTypeToXStreamType
 *  Description   : Converts the SUBTITLE_COMPONENT_TYPE to XSTREAM ENCODING TYPE
 *
 *  Parameters    : SUBTITLE_COMPONENT_TYPE subt_type
 *  Changes       :
 *  Returns       : XSTREAM_ENCODING_TYPE
 *
 ******************************************************************************/
static XSTREAM_ENCODING_TYPE MapSubtitleTypeToXStreamType(SUBTITLE_COMPONENT_TYPE subt_type)
{
    XSTREAM_ENCODING_TYPE  encoding_type = XSTREAM_ENCODING_TYPE_UNDEF;

    switch (subt_type)
    {
        case DVB_SUBTITLE:
            encoding_type = XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_743;
            break;

        case TTXT_SUBTITLE:
            encoding_type = XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_706;
            break;

        default:
            encoding_type = XSTREAM_ENCODING_TYPE_UNDEF;
            break;
    }
    return encoding_type;
}

#endif /* ENABLE_SYNC_AND_GO */

/*******************************************************************************
 *
 *  Function Name : GetPreferedAudioLanguagePid
 *  Description   : extracts  pid of the Audio stream if any
 *
 *  Parameters    : In: ptr to section, out ptr to audio_pid.
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void GetPreferedAudioLanguagePid(XCONNECTION xconnection, UBYTE *section, USHORT *audio_pid)
{
    STATUS                              status = NOT_OK;
    UBYTE                               total_num_audio = 0;
    UBYTE                               count = 0;
    UBYTE                               digital_port_index = INVALID_INDEX_TO_SELECT;
    UBYTE                               box_decode_index = INVALID_INDEX_TO_SELECT;
    CORE_CONNECTION                     *pcc = NULL;
    MODULE                              *audio_mod = NULL;
    XC_DECODER_CONSUMER                 *dec_cons = NULL;
    ISO639                              language = { { 0 } };
    ISO639                              LANGUAGE_NONE = {{0}};
    LANGUAGE_DATA                       *language_data = NULL;
    LANG_PREF                           pref_level = OVERRIDE_LANG;
    OVERRIDE_SELECTION_VALUE            override_value = {0};
    DOLBYDIGITAL_STATUS                 dolby_preference = DD_PREFERRED;
    AUDIO_PREFERENCE                    audio_lang_pref = AUDIO_LANGUAGE_PREFERRED_OVER_TYPE;
    AUDIO_SELECTED                      selected_audio =  AUDIO_SELECTED_NONE;
    AUDIO_AVAILABILTIY                  availability = { FALSE, FALSE, NO_AUDIO, NO_AUDIO,NO_AUDIO, INVALID_INDEX_TO_SELECT, INVALID_INDEX_TO_SELECT };
    COMPONENT_OVERRIDE_SELECTION_TYPE   override_type = COMPONENT_OVERRIDE_SELECTION_NONE;
    AUDIO_COMPONENT_IN_PMT              audio_info[MAXIMUM_AUDIO_IN_SINGLE_PMT + 1] = {0};

    do
    {
        ParsePMTForAudioComponents(section, audio_info, &total_num_audio, MAXIMUM_AUDIO_IN_SINGLE_PMT);
        if (total_num_audio == 0)
        {   /* No audio found! Some error in PMT parsing or PMT has no Audio components! */
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "No Audio Found in PMT" ));
            break;
        }

        for (count = 0; count < total_num_audio; count++)
        {
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid",
                        "indx:%d; lang:%c%c%c; pid:%d; type:%d; routing:%d",
                        count, audio_info[count].language.lang[0],
                        audio_info[count].language.lang[1],
                        audio_info[count].language.lang[2],
                        audio_info[count].pid,
                        audio_info[count].type,
                        audio_info[count].routing ));
        }

        if(XCGetCoreConnection(xconnection, &pcc) != OK)
        {
            break;
        }

        if((dec_cons = XCGetDecoderConsumer(pcc)) == NULL)
        {
            break;
        }

        if((audio_mod = dec_cons->modules[CT_AUDIO]) == NULL)
        {
            break;
        }
        status = OK;
    }while(0);

    if(status == OK)
    {
        language_data = audio_mod->extra_module_data.audio_data->language_data;
        for (pref_level = OVERRIDE_LANG; pref_level <= DEFAULT_LANG; pref_level++)
        {
            if (pref_level == DEFAULT_LANG)
            {
                (language = LANGUAGE_NONE);
            }
            else
            {
                EnquirePreferenceLanguage(audio_mod, pref_level, &language);
            }

            if (((pref_level > OVERRIDE_LANG) && (pref_level < DEFAULT_LANG)) &&
                 (LanguageEquivalent(&language, &LANGUAGE_NONE) == TRUE))
            {   /* No preference level set for this level, so jump to next one. */
                AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "No lang for pref_level:%d", pref_level ));
                continue;
            }

            if (pref_level == OVERRIDE_LANG)
            {
                if  ((LanguageEquivalent(&language, &LANGUAGE_NONE) == TRUE) &&
                      (language_data->override_type == COMPONENT_OVERRIDE_SELECTION_NONE))
                {
                    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid",
                                "No language to override. Move to next preference level." ));
                    continue;
                }
            }

            override_type  = language_data->override_type;
            override_value = language_data->value;

            if (SelectLanguageMatchingAudio( &language, &audio_info[0], total_num_audio, &availability,
                                              override_type, override_value ) != OK)
            {   /* 1. Even if we do not find any audio matching the language of the
                 *    current preference level, this function will try & return data about
                 *    audio for languages with return status OK.
                 * 2. So, if the return status is <> OK, then there is something fundamentally
                 *    wrong, no point in running the for loop. So BREAK.
                 */
                AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "Wrong Params or Erroneous PMT" ));
                break;
            }
            audio_lang_pref = ((pref_level == OVERRIDE_LANG) ? AUDIO_LANGUAGE_PREFERRED_OVER_TYPE : GetAudioTypePreference());

            dolby_preference = GetDolbyDigitalEnableStatus();
            selected_audio = DetermineActualAudio( dolby_preference, &availability, audio_lang_pref );

            if (ContinueSearchingInShortlistedAudio( pref_level,selected_audio, dolby_preference, &availability,
                                         &box_decode_index, &digital_port_index, audio_mod->pdc->cons.pcc->conn_type) == FALSE)
            {
                break;
            }
        } /* End of "for" loop */

        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "box_decode_index:%d; digital_port_index:%d",
                    box_decode_index, digital_port_index ));
        if((digital_port_index < INVALID_INDEX_TO_SELECT) &&
                (selected_audio == AUDIO_SELECTED_DOLBY_ONLY || selected_audio == AUDIO_SELECTED_BOTH_DOLBY_MPEG))
        {
            *audio_pid = audio_info[digital_port_index].pid;
        }
        else if(box_decode_index < INVALID_INDEX_TO_SELECT)
        {
            *audio_pid = audio_info[box_decode_index].pid;
        }
        else
        {
            *audio_pid = NOT_PRESENT;
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : GetAudioLanguagePid
 *  Description   :  gets pid of the preference language
 *
 *  Parameters    : MODULE *self, USHORT service_id, USHORT *es_pid
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void GetAudioLanguagePid(MODULE *self, USHORT service_id, USHORT *es_pid)
{   /* structures used in this function */
    AUDIO_COMPONENT_IN_PMT audio_info[MAXIMUM_AUDIO_IN_SINGLE_PMT + 1]; /* +1 to prevent PC-Lint warnings */
    AUDIO_AVAILABILTIY availability = { FALSE, FALSE, NO_AUDIO, NO_AUDIO,NO_AUDIO, INVALID_INDEX_TO_SELECT, INVALID_INDEX_TO_SELECT };
    ISO639 language = { { 0 } };
    XC_PMT_TABLE_ACCESS pmt_access = { 0 };
    DB_ACCESS_CONTROL access = { 0 };

    /* unions */
    OVERRIDE_SELECTION_VALUE override_value;
#if defined (CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined (FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
    COMPONENT_OVERRIDE_TYPE user_override_audio;
    SERVICE_REF service_ref;
#endif
#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
     USHORT indx = 0;
#endif

    /* Enumerations */
    LANG_PREF pref_level;
    AUDIO_SELECTED selected_audio =  AUDIO_SELECTED_NONE;
    AUDIO_PREFERENCE audio_lang_pref = AUDIO_LANGUAGE_PREFERRED_OVER_TYPE;
    COMPONENT_OVERRIDE_SELECTION_TYPE override_type;
    DOLBYDIGITAL_STATUS dolby_preference = DD_PREFERRED;

    CONSUMER_DEV_TYPE cons_dev_type;

    /* count or index variables */
    UBYTE total_num_audio = 0;
    UBYTE box_decode_index = INVALID_INDEX_TO_SELECT;
    UBYTE digital_port_index = INVALID_INDEX_TO_SELECT;
    UBYTE *section_data = NULL;
#ifdef CORE_AUDIO_DBG
    UBYTE count = 0;
#endif
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    LANGUAGE_DATA *language_data;

    CORE_CONNECTION *pcc = self->pdc->cons.pcc;

    language_data = self->extra_module_data.audio_data->language_data;

    SetAdvanceOverrideLanguageToModule(self);

#ifdef ENABLE_SYNC_AND_GO
    if (pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
    {
        if (SetTranscodeResumeLanguage(pcc->xconnection, self->type, language_data) != OK)
        {
            AUDIO_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetAudioLanguagePid",
                       "Failed to set the Transcode resume language !!!"));
        }
    }
#endif /* ENABLE_SYNC_AND_GO */

        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", " override language: %c%c%c",
                language_data->override_language.lang[0],
                language_data->override_language.lang[1],
                language_data->override_language.lang[2]));

    do
    {
        if ( XCGetPmtContext(pcc->xconnection,&pmt_access) != OK )
        {
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "PMT failed to be located" ));
            break;
        }

        if ( (*(pmt_access.Lock))(pcc->xconnection, &section_data, &access, service_id) != OK )
        {
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "Could not get PMT Data" ));
            break;
        }

        ParsePMTForAudioComponents(section_data, &audio_info[0], &total_num_audio, MAXIMUM_AUDIO_IN_SINGLE_PMT );
        (*(pmt_access.Unlock))(pcc->xconnection, &access);


        if ( total_num_audio == 0 )
        {   /* No audio found! Some error in PMT parsing or PMT has no Audio components! */
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "No Audio Found in PMT" ));
            break;
        }

#ifdef CORE_AUDIO_DBG  /* Enable this to see the list of audio obtained from parsing the PMT */
        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "total_num_audio_in_pmt:%d", total_num_audio));

        for ( count = 0; count < total_num_audio; count++ )
        {
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid",
                        "indx:%d; lang:%c%c%c; pid:%d; type:%d; routing:%d",
                        count, audio_info[count].language.lang[0],
                        audio_info[count].language.lang[1],
                        audio_info[count].language.lang[2],
                        audio_info[count].pid,
                        audio_info[count].type,
                        audio_info[count].routing ));
        }
#endif
        for (pref_level = OVERRIDE_LANG; pref_level <= DEFAULT_LANG; pref_level++ )
        {
            if ( pref_level == DEFAULT_LANG )
            {
                ( language = NO_LANGUAGE );
            }
            else
            {
                (void)EnquirePreferenceLanguage( self, pref_level, &language );
            }

            if ( ( ( pref_level > OVERRIDE_LANG ) && ( pref_level < DEFAULT_LANG ) ) &&
                 ( LanguageEquivalent( &language, &NO_LANGUAGE ) == TRUE ) )
            {   /* No preference level set for this level, so jump to next one. */
                AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "No lang for pref_level:%d", pref_level ));

                continue;
            }

            if ( pref_level == OVERRIDE_LANG )
            {
                if  ( ( LanguageEquivalent( &language, &NO_LANGUAGE ) == TRUE ) &&
                      ( language_data->override_type == COMPONENT_OVERRIDE_SELECTION_NONE ) )

                {
                    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid",
                                "No language to override. Move to next preference level." ));
                    continue;
                }
            }


#if defined CACHE_OVERRIDE_LANGAUGE_PER_SERVICE || defined (FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
            /* ULive01484787: overriden audio & subtitle information per service is retrieved from
               cache when user has not overridden for current viewing service else use the overridden info */
#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
            if ( ( pref_level == OVERRIDE_LANG ) && /*CQ956135*/
                 (language_data->override_type == COMPONENT_OVERRIDE_SELECTION_NONE) && /* CQ01484787 */
                 ( XCGetCurrentServiceRef(pcc->xconnection, &service_ref) == OK ) &&
                 ( GetOverrideTypeForService( &service_ref, CT_AUDIO, &user_override_audio, &indx) == OK ) &&
                 ( IsRequestedAudioPresentInPMT(indx, &audio_info[0], total_num_audio)))
#else /* FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE */
            if ( ( pref_level == OVERRIDE_LANG ) &&
                 (language_data->override_type == COMPONENT_OVERRIDE_SELECTION_NONE) &&
                 ( XCGetCurrentServiceRef(pcc->xconnection, &service_ref) == OK ) &&
                 ( IsOverriddenAudioLangPresentinPMT( &service_ref, &user_override_audio, &audio_info[0], total_num_audio) == true ))
#endif
            {
                /* Q: Why a different variable is required instead of using audio module itself?
                 * A: If this feature is enabled, we will be picking the type upon tuning itself.
                 *    From user perspective, it is not overriding in the current tune.
                 *    Hence we cannot modify the audio module.
                 */
                override_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
                override_value.audio_comp_type = user_override_audio.audio_type;
            }
            else
#endif
            {
                override_type  = language_data->override_type;
                override_value = language_data->value;
            }
            if ( SelectLanguageMatchingAudio( &language, &audio_info[0], total_num_audio, &availability,
                                              override_type, override_value ) != OK )
            {   /* 1. Even if we do not find any audio matching the language of the
                 *    current preference level, this function will try & return data about
                 *    audio for languages with return status OK.
                 * 2. So, if the return status is <> OK, then there is something fundamentally
                 *    wrong, no point in running the for loop. So BREAK.
                 */
                AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "Wrong Params or Erroneous PMT" ));
                break;
            }
            /* Local STB settings should not affect companion devices user language preference. So add this checking */
#ifdef ENABLE_MEDIA_GATEWAY
            if ((self->pdc->cons.pcc->conn_type != XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE) &&
                (self->pdc->cons.pcc->conn_type != XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK))
#endif /* ENABLE_MEDIA_GATEWAY */
            {
                audio_lang_pref = ( ( pref_level == OVERRIDE_LANG ) ? AUDIO_LANGUAGE_PREFERRED_OVER_TYPE : GetAudioTypePreference() );
            }

            dolby_preference = GetDolbyDigitalEnableStatus();

            selected_audio = DetermineActualAudio( dolby_preference, &availability, audio_lang_pref );

            if ( ContinueSearchingInShortlistedAudio( pref_level,selected_audio, dolby_preference, &availability,
                                         &box_decode_index, &digital_port_index, self->pdc->cons.pcc->conn_type) == FALSE )
            {
                break;
            }
        } /* End of "for" loop */

        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "box_decode_index:%d; digital_port_index:%d",
                    box_decode_index, digital_port_index ));

        es_pid[0] = ( ( box_decode_index < INVALID_INDEX_TO_SELECT ) ? audio_info[box_decode_index].pid  : NOT_PRESENT );
        es_pid[1] = ( ( digital_port_index < INVALID_INDEX_TO_SELECT ) ? audio_info[digital_port_index].pid  : NOT_PRESENT );

        if ( ( es_pid[0] != NOT_PRESENT ) || ( es_pid[1] != NOT_PRESENT ) )
        {
            memcpy(&language, &audio_info[box_decode_index].language, sizeof(ISO639) );

            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioLanguagePid", "pref_level:%d; lang:%c%c%c",
                        pref_level, language.lang[0], language.lang[1], language.lang[2] ));

            UpdateCurrentLanguageData(self, pref_level, language, DEFAULT_SUBTITLE_INFO);

            ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);

            if (cons_dev_type == CDT_DECODER)
            {   /* If by chance this function is called for any xconnection type for which
                 * DECODER is not the consumer, then we should not tinker the outputs. */
                /*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/

                CheckAndStopAudioFilePlay();
                ConfigureAudioOutputForAllPorts(self->pdc->cons.cons_device.dev_no, selected_audio, dolby_preference,
                                             audio_info[box_decode_index]);
            }

        }
#ifdef ENABLE_MEDIA_GATEWAY
    if (self->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
    {
        SendPMTLangToCD(pcc->xconnection,
        CT_AUDIO, &audio_info[0],
        self->extra_module_data.audio_data->language_data->current_language,
        total_num_audio);
    }
#endif
    } while ( 0 );
}

/*******************************************************************************
 *
 *  Function Name : IsAppComponentControlAllowed
 *  Description   : To check wether application can control the decoding on a
 *                  given xconn type
 *
 *  Parameters    : xconnection type
 *  Changes       : None
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN IsAppComponentControlAllowed(XCONNTYPE conn_type)
{
    BOOLEAN is_allowed = TRUE;
    /*CQ 2237988: Transcode does not start when in blocked service*/
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    if ((conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
        || (conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE))
    {
        is_allowed = FALSE;
    }
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

    return is_allowed;
}

/*******************************************************************************
 *
 *  Function Name : RequestToStartDecoding
 *  Description   :  calls update pids which will call StartDecoding
 *
 *  Parameters    : ptr to module
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS RequestToStartDecoding(MODULE *self)
{
#ifndef COMP_ENABLE_NEW_HANDLING
    USHORT service_id;
#endif
    /* sanity check for 'self' is also necessary here */
    if (((ServiceControlState(self->pdc->cons.pcc) == RUNNING_ES_PIDS)
            || (self->pdc->cons.pcc->conn_type == XCONNTYPE_PLAYBACK))
        && (IsAppComponentControlAllowed(self->pdc->cons.pcc->conn_type) == TRUE)
        && (self->method->control->IsPidValid(self) == TRUE))
    {
#ifdef COMP_ENABLE_NEW_HANDLING
        /* Already the module PID is updated to verifier. Just start decoding of the module. */
        StartModule(self);
#else
        /* Update the module pid to verfier. */
        (void)GetCurrentServiceId(self->pdc->cons.pcc, &service_id);
        UpdatePid(self, service_id);
#endif /* COMP_ENABLE_NEW_HANDLING */
    }

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : RequestToStopDecoding
 *  Description   :  calles Disable module which will stop decoding
 *
 *  Parameters    : ptr to module
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS RequestToStopDecoding(MODULE *self)
{
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

    if (IsAppComponentControlAllowed(self->pdc->cons.pcc->conn_type) == TRUE)
    {
#ifdef ENABLE_DAI_SDK_SESSION
        /* disable the component on dai-sdk before stop decoding */
        (void)XCONN_GetDAISessionCallback(&callback);

        /* Exception case where we need to allow to send STOP notification to dai-sdk:
         *    1.when module starts but 'running_status' doesn't change to CS_RUNNING for any reason
         *      and moved to CS_RUNNING_TIMEOUT state after timer expires.Then we should allow to
         *      send stop notification to dai-sdk for stop module.
         *    2.when module started and 'running_status' is CS_RUNNING and for some reason again we
         *      start module then running_status waits for CS_RUNNING but as its already in running
         *      state it wont get the status.so,after timer expires it changes running_status to
         *      CS_RUNNING_TIMEOUT.In this case also we have to allow stop notofication to dai-sdk for
         *      stop module.
         *    3.when module started and 'running_status' is CS_WAITING_RUNNING then running_status
         *      waits for CS_RUNNING, where decoders are moved to CS_RUNNING only after decoders
         *      are actually started and if for some reason again we start module then in this
         *      case also we have to allow stop notofication to dai-sdk for stop module.
         */
        if((callback != NULL) && (self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
            ((self->running_status == CS_RUNNING)||(self->running_status == CS_RUNNING_TIMEOUT)||
            (self->running_status == CS_WAITING_RUNNING)) &&
            ((self->type == CT_VIDEO) || (self->type == CT_AUDIO)))
        {
            data.xconn = self->pdc->cons.pcc->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            data.comp_type = self->type;
            data.comp_control = E_XCONN_DAI_SESSION_CONTROL_STOP;
            callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL, data);
        }
#endif /* ENABLE_DAI_SDK_SESSION */

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: XCONN event needed by IRIS-WRAPPER to stop injection in SWESP */
#ifdef IRIS_LIVE
        /* disable the component on dai-sdk before stop decoding */
        XCON_IRIS_HandleStopDecoding(self->pdc->cons.pcc, self->type,
                                    self->running_status);
#endif
        /* END_IRIS_LIVE */

#ifdef COMP_ENABLE_NEW_HANDLING
        /* Just stop decoding. */
        (void)self->method->control->StopDecoding(self);
        UpdateComponentStatus(self, CS_NOT_RUNNING);
#else
        /* Disable the module completely. */
        DisableModule(self);
#endif /* COMP_ENABLE_NEW_HANDLING*/
    }

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : StartModule
 *  Description   : prepares for the module decoding
 *
 *  Parameters    : ptr to module
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void StartModule(MODULE *self)
{
    UBYTE slot;
#ifdef ENABLE_NWFILE_PLAYBACK
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;
    STATUS sub_type_status;
#endif /* ENABLE_NWFILE_PLAYBACK */

    UpdateComponentStatus(self, CS_WAITING_RUNNING);

#ifdef ENABLE_NWFILE_PLAYBACK
    /* For HTTP Streaming we need to notify MS about PMT Processing completion
       After this notification MS will stop pumping the same content into Demux
       which it was doing for PMT aquisition.
    */
    sub_type_status = XCGetNwProducerSubType(self->pdc->cons.pcc, &nw_prod_sub_type);

    /* ULive01170731-OTT VOD development in CORE */
    if((sub_type_status == OK)&&
       ((HTTP_TS_PLAYBACK == nw_prod_sub_type)||
        (HTTP_ABR_PLAYBACK == nw_prod_sub_type)||
        (HTTP_ABR_VOD_PLAYBACK == nw_prod_sub_type)||
        (HTTP_NONTS_PLAYBACK == nw_prod_sub_type)||
        (HTTP_NONTS_PLAYBACK_SECURE == nw_prod_sub_type)))
    {
        if( (((XC_NWFILE_PRODUCER *)(self->pdc->cons.pcc->pprod))->notify_pmt_complete == FALSE) &&
            (((XC_NWFILE_PRODUCER *)(self->pdc->cons.pcc->pprod))->PMT_Processed != NULL))
        {
            if (OK == (((XC_NWFILE_PRODUCER *)(self->pdc->cons.pcc->pprod))->PMT_Processed(((XC_NWFILE_PRODUCER*)(self->pdc->cons.pcc)))))
            {
                XCGetLock();
                ((XC_NWFILE_PRODUCER *)(self->pdc->cons.pcc->pprod))->notify_pmt_complete = TRUE;
                XCFreeLock();
            }
        }
    }
#endif /* ENABLE_NWFILE_PLAYBACK */

   (void)self->method->control->StartDecoding(self);

    if(self->type != CT_DSMCC)
    {
        /* Check if we need to set a timer */
        if (self->waiting_running_timeout > 0)
        {
            for (slot = 0; slot < MAX_TIMERS_SVM; slot++)
            {
                if (!svm_timers_array[slot].in_use)
                {
                    break;
                }
            }

            if (slot < MAX_TIMERS_SVM)
            {
                if (TimerSetTimerEx(&self->timer_id, self->waiting_running_timeout,
                    SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_VALS_START_TIMEOUT) == OK)
                {
                    svm_timers_array[slot].timer_id = self->timer_id;
                    svm_timers_array[slot].xconnection = self->pdc->cons.pcc->xconnection;
                    svm_timers_array[slot].in_use = TRUE;
                }
            }
        }

        else /* self->waiting_running_timeout = 0 */
        {
            UpdateComponentStatus(self, CS_RUNNING);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : ProcessDecodeStatus
 *  Description   :  updates running status of the given component module
 *
 *  Parameters    :MODULE *self, BOOLEAN component_running
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void ProcessDecodeStatus(MODULE *self, BOOLEAN component_running)
{
    if (component_running)
    {
        (*self->method->status->ComponentRunning)(self);
    }
    else
    {
        (*self->method->status->ComponentNotRunning)(self);
    }
}


/*******************************************************************************
 *
 *  Function Name : ComponentRunning
 *  Description   :  updates running status of the given component module
 *
 *  Parameters    : ptr to module
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void ComponentRunning(MODULE *self)
{
   UBYTE slot;

    switch(ComponentState(self))
    {
        case CS_NOT_RUNNING:
        case CS_AWAITING_CW_VALID:
            break; /* component is not running so clear timer used for timeout */
        case CS_WAITING_RUNNING:
            /* find a timer in svm_timers_array if there is one*/
            for (slot=0; slot < MAX_TIMERS_SVM; slot++)
            {
                if ((svm_timers_array[slot].in_use) &&
                    (svm_timers_array[slot].timer_id == self->timer_id))
                {
                    /* found a timer we need to clear */
                    break;
                }
            }
            if (slot != MAX_TIMERS_SVM)
            {
                /* timer to clear is  found */
                (void)TimerClearTimerEx(SVM_TASK, svm_timers_array[slot].timer_id);
                self->timer_id = NULL_TIMER;
                svm_timers_array[slot].in_use = FALSE;
            }

            /* NO BREAK: this case drops through to the next */
        case CS_RUNNING_TIMEOUT:
            UpdateComponentStatus(self, CS_RUNNING);
            break;
        case CS_RUNNING:
        default:
            break; /* do nothing */
    }
}


/*******************************************************************************
 *
 *  Function Name : ComponentNotRunning
 *  Description   :  updates running status of the given component module
 *
 *  Parameters    : ptr to module
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void ComponentNotRunning(MODULE *self)
{
    UBYTE slot;

    if (ComponentState(self) == CS_RUNNING)
    {
        /* then update status to WAITING RUNNING and start timer to signal timeout */
        UpdateComponentStatus(self, CS_WAITING_RUNNING);

        /* if (self->waiting_running_timeout) */
        /*
         * if waiting_running_timeout == 0 component to remain in CS_WAITING_RUNNING state
         */

        for (slot = 0; slot < MAX_TIMERS_SVM; slot++)
        {
            if (!svm_timers_array[slot].in_use)
            {
               break;
            }
        }

        if (slot < MAX_TIMERS_SVM)
        {
            if (TimerSetTimerEx(&self->timer_id, self->waiting_running_timeout,
                SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_VALS_START_TIMEOUT) == OK)
            {
                svm_timers_array[slot].timer_id = self->timer_id;
                svm_timers_array[slot].xconnection = self->pdc->cons.pcc->xconnection;
                svm_timers_array[slot].in_use = TRUE;
            }
        }
    }
}

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
/*******************************************************************************
 *
 *  Function Name : GetIpcStreamingType
 *  Description   : Returns the content type of ipc streaming : whether it is
                        live streaming (or) content streaming (or) rb streaming
 *
 *  Parameters    : [IN]  CORE_CONNECTION *pcc
                    [OUT] ipc_streaming_content_type
 *  Changes       :
 *  Returns       : X_OK if operation is successful. Else NOT_OK
 *
 ******************************************************************************/
static STATUS GetIpcStreamingType(CORE_CONNECTION *pcc, XCON_CONTENT_TYPE *ipc_streaming_content_type)
{
    STATUS status = NOT_OK;
    XCONN_EXT_INFO xconn_ext_info;

    if((pcc!=NULL) && (ipc_streaming_content_type!=NULL))
    {
        if(pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
        {
            status = X48_GetXconnExtendedInfo(pcc->xconnection, LIVESTREAMING_IPC_INFO, &xconn_ext_info);
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetStreamingTypeInIpc",
                    "ipc_streaming_content_type %d",
                    xconn_ext_info.INFO.ipc_param.ipc_streaming_content_type));
            if(status == X_OK)
            {
                *ipc_streaming_content_type = xconn_ext_info.INFO.ipc_param.ipc_streaming_content_type;
            }
        }
        else
        {
            status = X_OK;
        }
    }
    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : DisableAllComponents
 *  Description   : Disables Video, Audio, Subtitles, Low Speed Data components
 *
 *  Parameters    : pointer to decoder consumer
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void DisableAllComponents(XC_DECODER_CONSUMER *dec_cons)
{
    COMPONENT_TYPE mod_num;
    MODULE **cons_modules;
    /* module semaphore employed to prevent simultaneous access of module data by verifier task */
#ifdef CORE_CONFIG_DISABLE_PCR_PID_SETTING
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;
#endif
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    STATUS status = X_OK;
    XCON_CONTENT_TYPE ipc_streaming_content_type = CONTENT_TYPE_LAST;
#endif

    cons_modules = dec_cons->modules;

/* ULive01121467 */
#ifdef PLAYER_USED
    /* CORE changes default video stop mode to FZ_FRAME at the start of VOD/TSTV playback.
       So it has to reset it back to the original video stop mode on stopping VOD/TSTV playback. */
    RestoreDefaultStopMode(GetCurrentDefaultFreezeFrameMode());
#endif

    for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
    {
        cons_modules[mod_num]->method->Disable(cons_modules[mod_num]);
    }

#ifdef CORE_CONFIG_DISABLE_PCR_PID_SETTING
    /* ULive01480312 - Do not set the PCR PID with SHIM if HTTP_ABR_PLAYBACK */
    (void)XCGetNwProducerSubType(dec_cons->cons.pcc, &nw_prod_sub_type);
    if (HTTP_ABR_PLAYBACK != nw_prod_sub_type)
#endif /* CORE_CONFIG_DISABLE_PCR_PID_SETTING */
    {
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        status = GetIpcStreamingType(dec_cons->cons.pcc,&ipc_streaming_content_type);
        if((status == X_OK) && (ipc_streaming_content_type == CONTENT_TYPE_LIVE))
#endif
        {
            /* Clear the PCR pid */
            (void)ClearPCRPid(dec_cons);
        }
    }

#ifdef ENABLE_DRM_ABR
    /*Need not inform verifier if service is DRM protected*/
    if(VGSS_IsServiceDrmProtected(dec_cons->cons.pcc) != TRUE)
#endif
    {
        /* inform verifier through CASM that current service has ceased */
        (void)CA_DisableService((TAG)dec_cons->cons.pcc->xconnection);
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateSubtitlePidForTranscoding
 *  Description   : Update the Subtitle Pid with the new one
 *
 *  Parameters    :    MODULE *self, USHORT service_id
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void UpdateSubtitlePidForTranscoding(MODULE *self, USHORT service_id)
{
    USHORT new_es_pid = NOT_PRESENT;

    /* GetPid */
    self->method->update->pids.Get(self, service_id, &new_es_pid);
    if (self->current_es_pid != new_es_pid)
    {
        self->current_es_pid = new_es_pid;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateSubtitlePidForTranscoding",
                                            "Component_Type %d new_es_pid  %d", self->type, new_es_pid));
}
/*******************************************************************************
 *
 *  Function Name : IsCodecChangeDetected
 *  Description   : Return true if any of the stream type are different, false otherwise.
 *
 *  Parameters    : XC_DECODER_CONSUMER *pdc, USHORT service_id, XCONNECTION xconnection.
 *  Changes       : Enable codec change flag if detected.
 *  Returns       : none
 *
 ******************************************************************************/

static BOOLEAN IsCodecChangeDetected(XC_DECODER_CONSUMER *pdc, XCONNECTION xconnection, USHORT service_id)
{
    COMPONENT_TYPE  mod_num;
    UBYTE           new_stream_type = 0;
    UBYTE           aac_type_byte = 0;
    UBYTE           ac3_desc_type = 0;
    USHORT          new_es_pid[2] = {NOT_PRESENT,NOT_PRESENT};
    MODULE          **cons_modules;
    CONTEXT         *p_context = NULL;
    STATUS          status = NOT_OK;
    BOOLEAN         is_codec_change_detected = FALSE;

    status = CONTEXT_GetContextByXconnection(xconnection, &p_context);
    if(status == OK)
    {
        cons_modules = pdc->modules;
        for(mod_num = CT_VIDEO; mod_num <= CT_SUBTITLES; mod_num++)
        {
            if(IsModuleEnabled(cons_modules[mod_num], p_context) == TRUE)
            {
                cons_modules[mod_num]->method->update->pids.Get(cons_modules[mod_num], service_id, new_es_pid);
                if(new_es_pid[1] != NOT_PRESENT)
                {
                    new_es_pid[0] = new_es_pid[1];
                }
                if(new_es_pid[0] != NOT_PRESENT)
                {
                    ExtractStreamTypeFromPid(service_id, &new_stream_type,&aac_type_byte,
                                                &ac3_desc_type, new_es_pid[0] , xconnection);

                    if(new_stream_type != cons_modules[mod_num]->stream_type)
                    {
                        is_codec_change_detected = TRUE;
                        break;
                    }
                }
            }
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsCodecChangeDetected",
                                   "[multiperiod_dbg:] Is Codec Change Detected on period change = %d",
                                  is_codec_change_detected));
    return is_codec_change_detected;
}


/*******************************************************************************
 *
 *  Function Name : UpdateAllComponentPids
 *  Description   : calles relevant member functions which will update pids for the componenet modules
 *
 *  Parameters    :    USHORT service_id, XC_DECODER_CONSUMER *pdc
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void UpdateAllComponentPids(USHORT service_id, XC_DECODER_CONSUMER *pdc)
{
    COMPONENT_TYPE mod_num;
    MODULE **cons_modules;
    USHORT new_pcr_pid;
    ESDESC es_desc;
    SVM_PL_CA_DECODING_CONTROL payload = {0};
    CORE_CONNECTION *pcc = pdc->cons.pcc;
    CONTEXT *p_context = NULL;
    USHORT status = NOT_OK;
#ifdef CORE_CONFIG_DISABLE_PCR_PID_SETTING
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;
#endif
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    XCON_CONTENT_TYPE ipc_streaming_content_type = CONTENT_TYPE_LAST;
#endif

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateAllComponentPids",
                                    "Update PIds for demux:[%x]", pcc->pdemux->demux_device.dev_no));

    /* Update PIDs for all enabled modules */
    cons_modules = pdc->modules;

    /* Configure PCR PID only in live-viewing. Playback doesn't use PCRs */
    /* ULive01170731-OTT VOD development in CORE */
    if((pcc->conn_type == XCONNTYPE_LIVE_VIEWING)||
       (pcc->conn_id == GetXconnIdForAbrVod()) ||
       (pcc->conn_id == GetXconnIdForStreamFromVerticalDevice()) )
    {
#ifdef CORE_CONFIG_DISABLE_PCR_PID_SETTING
        /* ULive01480312 - Do not set the PCR PID with SHIM if HTTP_ABR_PLAYBACK */
        (void)XCGetNwProducerSubType(pdc->cons.pcc, &nw_prod_sub_type);
    if((HTTP_ABR_PLAYBACK != nw_prod_sub_type) &&
       (HTTP_ABR_VOD_PLAYBACK != nw_prod_sub_type))
#endif /* CORE_CONFIG_DISABLE_PCR_PID_SETTING */
        {
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
            status = GetIpcStreamingType(pdc->cons.pcc,&ipc_streaming_content_type);
            if((status == X_OK) && (ipc_streaming_content_type == CONTENT_TYPE_LIVE))
#endif
            {
            /* Find the PCR PID and update PCR filter (if necessary) */
                if(ExtractPcrPid(service_id, &new_pcr_pid, pcc->xconnection) == OK)
                {
                    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateAllComponentPids",
                                                    "Retrieved PCR PID as :[%x], demux current pcr pid:[%x]",
                                                    new_pcr_pid,
                                                    pcc->pdemux->pcr_pid));

                    if(new_pcr_pid <= MAX_VALID_PCR)
                    {
                    /* Check for a change of PCR PID */
                        if (new_pcr_pid != pcc->pdemux->pcr_pid)
                        {
                            /*** CQ1278956 ***/
                            if(CHECK_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_UPDATE))
                            {
                                /* Clearing of old PCR pid */
                                ClearPCRPid(pdc);
                                CheckAndClearMatchingESPidModules(CT_VIDEO, new_pcr_pid, TRUE, pdc);
                            }
                            (void)XCGetLock();
                            pcc->pdemux->pcr_pid = new_pcr_pid;
                            (void)XCFreeLock();
                            es_desc.es_pid = new_pcr_pid;
                            es_desc.type = ESD_PCR;
                        (void)SetConsumerPids (pcc->pdemux->demux_device.dev_no, pcc->xconnection, 1, &es_desc);
                        }

                        /* We need to enable pcr recovery only in live-viewing */
                        if (pcc->pdemux->pcr_recovery_enabled == FALSE)
                        {
                            (void)HDIEnablePcrRecoveryXt(pcc->pdemux->demux_device.dev_no);
                            (void)XCGetLock();
                            pcc->pdemux->pcr_recovery_enabled = TRUE;
                            (void)XCFreeLock();
                        }
                    }
                    else
                    {
                        (void)HDIDisablePcrRecoveryXt(pcc->pdemux->demux_device.dev_no);
                        (void)XCGetLock();
                        pcc->pdemux->pcr_pid = INVALID_PCR_PID;
                        pcc->pdemux->pcr_recovery_enabled = FALSE;
                        (void) XCFreeLock();
                    }
                }
            }
        }
    }

    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    status = CONTEXT_GetContextByXconnection(pcc->xconnection, &p_context);
    if(status == OK)
    {
        /*
         * Enable codec change flag, if there is a codec change detected in any of the elementary stream.
         * This flag will be used to start/stop module on PMT update condition,
         * for the xconn type XCONNTYPE_NETWORK_FILE_PLAYBACK.
         */
        if( XCIsNWFilePlaybackXConnection(pcc->xconnection) && IsNWFilePbkPMTUpdated(pcc->xconnection)
            && IsCodecChangeDetected(pdc, pcc->xconnection, service_id))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateAllComponentPids",
                                           "[multiperiod_dbg:] Update codec change flag to TRUE"));
            UpdateNWFilePlaybackCodecChangeFlag(pcc->xconnection,TRUE);
        }

        for(mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
        {
            /*
             * Enabling/ Disabling component handled in two different ways.
             *  1. by not updating the component PID to the verifier. [old logic]
             *  2. by just controling the decoder of the component. [new handling]
             *      2.1 if component is enabled start the decoder.
             *      2.2 if component is disabled dont start the decoder.
             */
            STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateAllComponentPids",
                                            "Update PID for module[%x]",
                                            mod_num));

                /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
            if(IsModuleEnabled(cons_modules[mod_num], p_context) == TRUE)
            {
#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
                /*If audio resources are in released state, then don't call the update->Pids method as this will try to set PID to
                demux and start the audio decoding. Also since core will determine and store the audio pid as part of the
                update->Pids method, it will not be able set the PID and start the audio when the audio resources are later reacquired.
                */
                if ((cons_modules[mod_num]->type == CT_AUDIO) && (f_is_audio_resource_released == TRUE))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateAllComponentPids","Skipping update Audio PID as audio decoder is in released state!"));
                }
                else
                {
#endif
                cons_modules[mod_num]->method->update->Pids(cons_modules[mod_num], service_id);

                /* We start decoding the component by default, Verifer will raise exception if there any problem */
                if((cons_modules[mod_num]->current_es_pid != NOT_PRESENT) ||
                    ((cons_modules[mod_num]->type == CT_AUDIO) && (cons_modules[mod_num]->extra_module_data.audio_data->ac3_pid != NOT_PRESENT)))
                {
                     payload.xconnection = (TAG)pcc->xconnection;
                     payload.elementary_pid = cons_modules[mod_num]->current_es_pid;

                    if((cons_modules[mod_num]->type == CT_AUDIO) && (cons_modules[mod_num]->extra_module_data.audio_data->ac3_pid != NOT_PRESENT) && (cons_modules[mod_num]->current_es_pid == NOT_PRESENT))
                    {
                        payload.elementary_pid = cons_modules[mod_num]->extra_module_data.audio_data->ac3_pid;
                    }

                    /* This option to be removed once fixed by Broadcom for LIP Sync problem */
                    /* This hack was done for DBS HD Zapper */

/* BEGIN_IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH */
/* PURPOSE: Start Decoder only after getting CA Authorization */
                    /* Start decoder without receiving CW status will cause decoder will receive
                     * encrypted data and causes random macroblock issue at the start of
                     * every channel change. To avoid this macroblock issue avoided to
                     * to start decoder without receiving CW status
                     */

#if defined (TEMP_FIX_LIP_SYNC) || defined(AVOID_DECODER_START_WITHOUT_CA_STATUS) || defined(IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH)
                    if(cons_modules[mod_num]->type != CT_VIDEO && cons_modules[mod_num]->type != CT_AUDIO)
#endif /* TEMP_FIX_LIP_SYNC || AVOID_DECODER_START_WITHOUT_CA_STATUS */
/* END_IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH */
                    {
                        (void)ActionCaStartDecoding (&payload);
                    }
                }
#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
                }
#endif
            }
#ifdef ENABLE_SUBTITLE_TRANSCODING
            else if ((cons_modules[mod_num]->type == CT_SUBTITLES) &&
                ((cons_modules[mod_num]->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
                        || (cons_modules[mod_num]->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)))
            {
                UpdateSubtitlePidForTranscoding(cons_modules[mod_num], service_id);

                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateAllComponentPids",
                                        "Subtitle pid %d",
                                        cons_modules[mod_num]->current_es_pid));
                if(cons_modules[mod_num]->current_es_pid != NOT_PRESENT)
                {
                    payload.xconnection = (TAG)pcc->xconnection;
                    payload.elementary_pid = cons_modules[mod_num]->current_es_pid;

                    /* This option to be removed once fixed by Broadcom for LIP Sync problem */
                    /* This hack was done for DBS HD Zapper */

#ifdef TEMP_FIX_LIP_SYNC
                    if(cons_modules[mod_num]->type != CT_VIDEO && cons_modules[mod_num]->type != CT_AUDIO)
#endif /* TEMP_FIX_LIP_SYNC */
                    {
                        (void)ActionCaStartDecoding (&payload);
                    }
                }
            }
            else
            {
                /* MISRA C */
            }
#endif
        }

        /*
         * Reset the codec change flag for the xconn type XCONNTYPE_NETWORK_FILE_PLAYBACK.
         */

        if( XCIsNWFilePlaybackXConnection(pcc->xconnection) && IsNWFilePbkPMTUpdated(pcc->xconnection) )
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateAllComponentPids",
                                           "[multiperiod_dbg:] Update codec change flag to FALSE"));
            UpdateNWFilePlaybackCodecChangeFlag(pcc->xconnection,FALSE);
        }

#ifdef FEATURE_DAI_SDK_SWTSP
        f_swtsp_ca_config.current_aud_ecm_pid = 0;
        f_swtsp_ca_config.current_vid_ecm_pid = 0;
#endif /*FEATURE_DAI_SDK_SWTSP */

        /* notify Verifier of ES through CASM */
        UpdateCaSystem(pcc->xconnection);
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionEnableComponent
 *  Description   :  will start /stop decode of the given componenet
 *
 *  Parameters    :SVM_PL_ENABLE_COMPONENT * payload
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS ActionEnableComponent(void *payload)
{
    CORE_CONNECTION *pcc;
    MODULE *comp_module;
    STATUS status = NOT_OK;
    SVM_PL_ENABLE_COMPONENT *enable_comp_pl = payload;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    if ((enable_comp_pl->component_type < CT_END)
        && XCGetCoreConnection(enable_comp_pl->xconnection, &pcc) == OK)
    {
        dec_cons = XCGetDecoderConsumer(pcc);

        if(NULL != dec_cons)
        {
            comp_module = dec_cons->modules[enable_comp_pl->component_type];

            (void)XCGetLock();
            if((NULL != comp_module))
            {
                if ((enable_comp_pl->enable))
                {
                    comp_module->api_component_enabled = (UBYTE)TRUE;
                }
                else
                {
                    comp_module->api_component_enabled = (UBYTE)FALSE;
                }
            }
            (void)XCFreeLock();

            /* Allow this only if xconnection has a decoder associated and
                     if it is totally configured */
            if(pcc->state > XC_PENDING)
            {

                if ((enable_comp_pl->enable) && ( NULL != comp_module ) )
                {
                    (void)RequestToStartDecoding(comp_module);
                }
                else if (NULL != comp_module)/* disable component */
                {
                    (void)RequestToStopDecoding(comp_module);
                }

                /* if the PMT has arrived then notify CA with new list of PIDs */
                if (ServiceControlState(pcc) == RUNNING_ES_PIDS)
                {
                    UpdateCaSystem(enable_comp_pl->xconnection);
                }
                status = OK;
             }
        }
#ifdef COMP_ENABLE_NEW_HANDLING
        else
        {
            /* with the new implementation update the component state even when xconnection not proper */
            XCSetAVComponentAPIState(enable_comp_pl->enable);
        }
#endif /* COMP_ENABLE_NEW_HANDLING */
    }
#ifdef COMP_ENABLE_NEW_HANDLING
    else
    {
        /* with the new implementation update the component state even when xconnection not proper */
        XCSetAVComponentAPIState(enable_comp_pl->enable);
    }
#endif /* COMP_ENABLE_NEW_HANDLING */

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ComponentState
 *  Description   :  returns running status of the module
 *
 *  Parameters    : ptr to module
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
COMPONENT_STATUS ComponentState(MODULE *self)
{
    COMPONENT_STATUS component_state;

    component_state = self->running_status;
    return(component_state);
}


/*******************************************************************************
 *
 *  Function Name : UpdateComponentStatus
 *  Description   :    Function to change state of a component's state machine
 *
 *  Parameters    :    COMPONENT_STATUS status
 *  Changes       : _module.running_status
 *  Returns       :
 *
 ******************************************************************************/
void UpdateComponentStatus(MODULE *self, COMPONENT_STATUS status)
{
    PL_COMPONENT_STATUS payload;
    SERVICE_REF current_service;
    DVB_EVENT_REF dvb_event_ref = {0};
    CORE_CONNECTION *pcc = self->pdc->cons.pcc;
    /* Change component state machine state */
    CONSUMER_DEV_TYPE cons_dev_type;

    (void)XCGetLock();
    self->running_status = status; /* assign component status */
    (void)XCFreeLock();

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);

    if (cons_dev_type == CDT_DECODER)
    {
        /* Set up payload for event to application */
        GetCurrentServiceRef(pcc, &current_service);
        /* CQ780842: For invalidated service on live xconnection, retrieve
            the proper service id to notify correctly to application. */
        if((XCONNTYPE_LIVE_VIEWING == pcc->conn_type) &&
                    (INVALID_SERVICE == current_service.service_id))
        {
            ConvertXLocatorToDVB (&(pcc->src_cfg.type.event), &dvb_event_ref);
            current_service.service_id = dvb_event_ref.service_id;
        }

        payload.service_ref = current_service;
        payload.component = self->type;
        payload.status = status;
        payload.xconnection = pcc->xconnection;

        /* Post the event */
        (void)OSQEasyPostDlyLoop(&payload , sizeof(PL_COMPONENT_STATUS), APP_EV_QUEUE,
                           SVM_TASK, APP_TASK, EV_COMPONENT_STATUS,
                           SVM_API_WAIT_TICKS, SVM_API_TRY_TIMES);

        /*let the AMS manager know about the component (stream) status change.*/
        (void)AMSMGR_GenerateStreamStatus(self->current_es_pid, &payload);
    }

#ifdef ENABLED_WATER_MARKING_SUPPORT
    /* Posting the Component status to Watermark to enable/disable
       RWM watermarking based on the video running status. */
    payload.component = self->type;
    payload.status = status;
    payload.xconnection = pcc->xconnection;
    (void)WaterMark_API_UpdateComponentStatus(&payload);
#endif /* ENABLED_WATER_MARKING_SUPPORT */
}

/*******************************************************************************
 *
 *  Function Name : ChangeInCurrentSubtitleType
 *  Description   : Check for a change in the current subtitle standard and subtype.
 *  Parameters    : const SUBTITLE_INFO *new_subtitle_info :
                    pointer to the struct SUBTITLE_INFO thats contains new subtitle information ,
                    const SUBTITLE_INFO *current_subtitle_info :
                    pointer to the struct SUBTITLE_INFO thats contains current subtitle information.
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN ChangeInCurrentSubtitleType(SUBTITLE_INFO *new_subtitle_info ,SUBTITLE_INFO *current_subtitle_info)
{
    BOOLEAN change_present = FALSE;
    if((new_subtitle_info->standard != current_subtitle_info->standard)||
       (new_subtitle_info->sub_type != current_subtitle_info->sub_type))
    {
        change_present = TRUE;
    }
    return change_present;
}


/*******************************************************************************
 *
 *  Function Name : UpdateCurrentLanguageData
 *  Description   : Check for a change in the current audio language and preference
 *                  An event is sent to the application if necessary
 *                  [Semaphore protected]
 *  Parameters    : option, lang
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void UpdateCurrentLanguageData( MODULE *self,
                                       LANG_PREF new_pref,
                                       ISO639 new_lang,
                                       SUBTITLE_INFO new_subtitle_info)
{
    PL_LANG_STATUS payload;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    LANGUAGE_DATA *lang_data = NULL;
    ULONG msg_ev;
    BOOLEAN change_present = FALSE;

    payload.lang = new_lang;
    payload.opt = new_pref;

    if ( self->type == CT_AUDIO )
    {
        lang_data = self->extra_module_data.audio_data->language_data;
    }
    else if ( self->type == CT_SUBTITLES )
    {
        lang_data = self->extra_module_data.subtitles_data->language_data;
    }

    /* Check to see if language or preference of language has changed */
    /* We might need to check for subtitle type change for Viasat */
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    if(lang_data != NULL)
    {
        if((LanguageEquivalent(&new_lang, &(lang_data->current_language)) == FALSE)||
            (new_pref != lang_data->current_preference))
        {
            if (self->type == CT_AUDIO)
            /* send current audio language event to Application */
            {
                (void)XCGetLock();
                self->extra_module_data.audio_data->language_data->current_language = new_lang;
                self->extra_module_data.audio_data->language_data->current_preference = new_pref;
                (void)XCFreeLock();

                msg_ev = EV_CURRENT_AUDIO_LANGUAGE;
            }
            else /* If there is change in Subtitle Language */
            {
                (void)XCGetLock();
                self->extra_module_data.subtitles_data->language_data->current_language = new_lang;
                self->extra_module_data.subtitles_data->language_data->current_preference = new_pref;
                (void)XCFreeLock();

                msg_ev = EV_CURRENT_SUBTITLE_LANGUAGE;
            }
            (void)OSQEasyPostDlyLoop(&payload, sizeof(PL_LANG_STATUS), APP_EV_QUEUE,
                               SVM_TASK, APP_TASK, msg_ev,
                               SVM_API_WAIT_TICKS, SVM_API_TRY_TIMES);
        }
        /*CQ1464907 - Subtitle type was not stored in module. This was resulting in passing wrong
                      current subtitle info to App, thus storing the current subtitle info*/
        /*If there is change in subtype of subtitle*/
        if(self->type == CT_SUBTITLES)
        {
            change_present = ChangeInCurrentSubtitleType(&new_subtitle_info,&(lang_data->current_subtitle_info) );
            if( change_present == TRUE )
            {
                /*CQ:1277469:PIP Enabling multiple decoder based component control*/
                (void)XCGetLock();
                self->extra_module_data.subtitles_data->language_data->current_subtitle_info = new_subtitle_info;
                (void)XCFreeLock();
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : EnquireCurrentLanguage
 *  Description   : function used to acquire the current audio/subtitles language
 *                  only if the audio/subtitles component is running
 *  Parameters    : OUT: lang
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EnquireCurrentLanguage(MODULE *self, LANG_PREF *preference, ISO639 *language)
{
    STATUS status;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    LANGUAGE_DATA *language_data;

    if(CT_AUDIO == self->type)
    {
        language_data = self->extra_module_data.audio_data->language_data;
    }
    else
    {
        language_data = self->extra_module_data.subtitles_data->language_data;
    }

    if (ComponentState(self) != CS_NOT_RUNNING)
    {
        *preference = language_data->current_preference;
        *language = language_data->current_language;
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : EnquireCurrentAudioIndex
 *  Description   : function used to acquire the current audio index
 *                      only if the audio/component is running
 *  Parameters    : OUT: audio index
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EnquireCurrentAudioIndex(XCONNECTION xconn, MODULE *self, USHORT *audio_index, USHORT service_id)
{
    STATUS status = NOT_OK;
    CURRENT_AUDIO_INFO audio_info;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    LANGUAGE_DATA *language_data;

    language_data = self->extra_module_data.audio_data->language_data;

    if (ComponentState(self) != CS_NOT_RUNNING)
    {
#ifdef FEATURE_DAI_SDK
        /* When substitution is happening override change request is cached. if there is cached request
        Return cached index to ensure user sees the previous change that he had done in EPG banner */
        if((XCONN_IsSubstitutionRunning() == TRUE) &&
        ((f_pending_override_audio_lang.preference == OVERRIDE_LANG) || (f_pending_override_audio_lang.preference == OVERRIDE_LANG_BY_INDEX) || (f_pending_override_audio_lang.preference == OVERRIDE_LANG_BY_TYPE)))
        {
            *audio_index = f_pending_override_audio_lang.audio_index;
            return OK;
        }
#endif
        if ( SearchPmtForCurrentAudioInfo( xconn, self->current_es_pid,
                                      language_data->current_language,
                                      &audio_info, service_id ) == OK )
        {
            *audio_index = audio_info.index;
            status = OK;
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : EnquireCurrentAudioType
 *  Description   : function used to acquire the current audio type
 *                  only if the audio component is running
 *  Parameters    : OUT: *audio_type
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS EnquireCurrentAudioType(XCONNECTION xconn, MODULE *self, AUDIO_COMPONENT_TYPE *audio_type, USHORT service_id)
{
    STATUS status = NOT_OK;
    CURRENT_AUDIO_INFO audio_info;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    LANGUAGE_DATA *language_data;

    language_data = self->extra_module_data.audio_data->language_data;

    if (ComponentState(self) != CS_NOT_RUNNING)
    {
        if ( SearchPmtForCurrentAudioInfo( xconn, self->current_es_pid,
                                      language_data->current_language,
                                      &audio_info, service_id ) == OK )
        {
            *audio_type =  audio_info.type;
            status = OK;
        }
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : EnquirePreferenceLanguage
 *  Description   :  finds out the preferential language
 *
 *  Parameters    :MODULE *self, LANG_PREF preference, ISO639 *language
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS EnquirePreferenceLanguage(MODULE *self, LANG_PREF preference, ISO639 *language)
{
    STATUS status = OK;
#if defined CACHE_OVERRIDE_LANGAUGE_PER_SERVICE || defined (FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
    SERVICE_REF serv_ref;
#endif
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    LANGUAGE_DATA *language_data = NULL;

    if(CT_AUDIO == self->type)
    {
        language_data = self->extra_module_data.audio_data->language_data;
    }
    else if(CT_SUBTITLES == self->type)
    {
        language_data = self->extra_module_data.subtitles_data->language_data;
    }

    if ( (language_data != NULL) && ( self != NULL ) && ( language != NULL ) )
    {
        if (preference == OVERRIDE_LANG)
        {
            *language = language_data->override_language;

#if defined CACHE_OVERRIDE_LANGAUGE_PER_SERVICE || defined (FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)
        /* ULive01463594 [COMP-QC-CI-056-Stability Phase] Audio loss observed when language is changed via language banner on few channels
        For audio, Cached override language should not be processed while the override type passed by application is COMPONENT_OVERRIDE_SELECTION_BY_INDEX.
        when application passes COMPONENT_OVERRIDE_SELECTION_BY_INDEX, the language returned should be NULL otherwise it will try to get the PID corresponding
        to index within the language which is cached override language for that service and hence no audio PID is selected*/
            if ((LanguageEquivalent(language, &NO_LANGUAGE) == TRUE) && (language_data->override_type == COMPONENT_OVERRIDE_SELECTION_NONE))
            {
                if ( ( XCGetCurrentServiceRef( self->pdc->cons.pcc->xconnection, &serv_ref) == OK ) &&
#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
                     ( GetOverrideLangForService( &serv_ref, self->type, language ) == OK )
#else /*FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE*/
                      ((self->type == CT_AUDIO) && (GetAudioOverrideLangForService( &serv_ref, language ) == OK ))
#endif
                )
                {
                    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "EnquirePreferenceLanguage",
                                       "GetOverrideLangForService returns %c%c%c for %s",
                                       language->lang[0], language->lang[1], language->lang[2],
                                       ( ( self->type == CT_AUDIO ) ? "Audio" : "Subtitles") ));
                }
            }
#endif
        }
        else
        {
            status = GetAudioAndSubtitlePref(self, preference, language);
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetAudioAndSubtitlePref
 *  Description   :  finds out the preferential language of audio and subtitle
 *
 *  Parameters    :MODULE *self, LANG_PREF preference, ISO639 *language
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS GetAudioAndSubtitlePref(MODULE *self, LANG_PREF preference ,ISO639 *language)
{
    STATUS status = OK;

    if (self->type == CT_AUDIO)
    {
#ifdef ENABLE_MEDIA_GATEWAY
        if (self->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
        {
            status = SVMHNSM_GetStreamingPreferredLang(self->pdc->cons.pcc->xconnection,
                                                    preference, language, CT_AUDIO);
        }
        else if (self->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
        {
            status = GetUserPrefTranscodeLang( self->pdc->cons.pcc->xconnection,
                                                    CT_AUDIO,
                                                    preference,
                                                    language);
        }
        else
#endif
        {
            status = GetAudioPref(preference, language);
        }
    }
    else if (self->type == CT_SUBTITLES)
    {
#ifdef ENABLE_MEDIA_GATEWAY
        if (self->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
        {
            status = SVMHNSM_GetStreamingPreferredLang(self->pdc->cons.pcc->xconnection,
                                                    preference, language, CT_SUBTITLES);
        }
        else if (self->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
        {
             status = GetUserPrefTranscodeLang( self->pdc->cons.pcc->xconnection,
                                                CT_SUBTITLES,
                                                    preference,
                                                    language);
        }
        else
#endif
        {
            status = GetSubtitlesPref(preference, language);
        }
    }

    else
    {
        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioAndSubtitlePref",
                    " invalid comp type : %d", self->type));
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAudioAndSubtitlePref",
                       "returns [ %d]  Xconn type [%d] lan: %c%c%c for %s",
                       status,
                       self->pdc->cons.pcc->conn_type,
                       language->lang[0], language->lang[1], language->lang[2],
                       ( ( self->type == CT_AUDIO ) ? "Audio" : "Subtitles") ));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RequestNewLanguage
 *  Description   :  updates NVRAM ith the new language and lays ground for it's decoding
 *
 *  Parameters    :MODULE *self, ISO639 language, LANG_PREF preference
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS RequestNewLanguage(MODULE *self, ISO639 language, LANG_PREF preference, UBYTE indx)
{
    USHORT service_id;
    STATUS api_status = OK;
    STATUS override_status = NOT_OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    LANGUAGE_DATA *language_data = NULL;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    if(CT_AUDIO == self->type)
    {
#ifdef FEATURE_DAI_SDK
        /* When substitution is happening if user changes audio language, change request will be stored and
        it will be applied only after substitution is complete*/
        if((XCONN_IsSubstitutionRunning() == TRUE) &&
        ((preference == OVERRIDE_LANG) || (preference == OVERRIDE_LANG_BY_INDEX) || (preference == OVERRIDE_LANG_BY_TYPE)))
        {
            memcpy(&f_pending_override_audio_lang.language, &language, sizeof(language));
            f_pending_override_audio_lang.preference = preference;
            f_pending_override_audio_lang.audio_index = indx;
            AUDIO_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "RequestNewLanguage", "Substitution happening so don't change the audio language"));
            return(OK);
        }
#endif
        language_data = self->extra_module_data.audio_data->language_data;
    }
    else if(CT_SUBTITLES == self->type)
    {
        language_data = self->extra_module_data.subtitles_data->language_data;
    }
    if(language_data != NULL)
    {
        /* Update NVRAM with language settings from payload */
        switch ((int)preference)
        {
            case OVERRIDE_LANG:
                (void)XCGetLock();
                language_data->override_language = language;
                language_data->override_type = COMPONENT_OVERRIDE_SELECTION_NONE;
                (void)XCFreeLock();
                if(LanguageEquivalent(&language, &NO_LANGUAGE) == FALSE)
                {
                    override_status = OK;
                }
                break;

            case ((LANG_PREF)OVERRIDE_LANG_BY_INDEX):
                (void)XCGetLock();
                language_data->override_language = language;
                language_data->override_type = COMPONENT_OVERRIDE_SELECTION_BY_INDEX;
                language_data->value.index = indx;
                (void)XCFreeLock();
                override_status = OK;
                break;

            case ((LANG_PREF)OVERRIDE_LANG_BY_TYPE):
                (void)XCGetLock();
                language_data->override_language = language;
                language_data->override_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
                language_data->value.audio_comp_type = (AUDIO_COMPONENT_TYPE)indx;
                (void)XCFreeLock();
                override_status = OK;
                break;

            case DEFAULT_LANG:
                api_status = NOT_OK;
                break;
            default:
                break;
        }

        if((OK == override_status) && (NULL != self->pdc->cons.pcc))
        {
            /* If overriden of a audio language happens before calling GetAudioLanguagePid(),
             *  We have to explicitly reset the advance override information(if available) */
            ClearAdvanceOverrideLanguageInfo(self->type, self->pdc->cons.pcc->xconnection);
        }

        /* Update component pids only if:
         *    1. Lang preference is not DEFAULT_LANG for the component.
         *    2. Component is in any state other than NOT_RUNNING.
         *    3. CQ1466900 If Subtitle is disabled by application, and user changes any override/ pref. languages. */
        if ( (api_status == OK) &&
                ( (ComponentState(self) != CS_NOT_RUNNING)  ||
                  ((self->type == CT_SUBTITLES)  &&  (LanguageEquivalent(&language, &NO_LANGUAGE) == FALSE))  ) )
            {
                /*CQ 1124754 - To support defaulting of the component overriding*/
                self->method->update->pids.Get = self->method->update->pids.GetDefault;
                (void)GetCurrentServiceId(self->pdc->cons.pcc, &service_id);
                UpdatePid(self, service_id);

                /* BEGIN_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA  */
                /* PURPOSE: UpdateCaSystem after SetDemuxPid for subtitle (like AV) */
#if defined(DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE) || defined(IRIS_LIVE_FIX_DYNAMIC_SUBT_WA)
                /* In Caldero V3 platform with dai enabled flow, video was freeze when
                 * change the scrambled subtitle. For video and audio component, call
                 * sequence will be SetDemuxPid, updatecasystem, StartDecoding. But existing,
                 * call sequence for subtitle, updatecasystem and then PID filter configuration (startmodule).
                 * After modify the subtitle component sequence flow Like video and audio the issue
                 * was not observed. In update ca system, the start module was avoided if subtitle is running state.
                */
                if (self->type == CT_SUBTITLES)
                {
                    HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus(FALSE);
                    StartModule(self);
                }
#endif
                /* END_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */

                /* inform verifier of change of ES */
                UpdateCaSystem(self->pdc->cons.pcc->xconnection);
            }

#ifdef FEATURE_EMS_TEST_FRAME_WORK
        if((api_status == OK) && (EMS_RunLevelState_IsRunning()))
        {
            ems_msg.msg_class = E_EMS_SRV_CLASS_REQUEST_LANG_CHANGE;
            ems_msg.type = ((self->type == CT_AUDIO) ? E_EMS_SRV_MSG_CLASS_TYPE_AUDIO_LANG_CHANGE : E_EMS_SRV_MSG_CLASS_TYPE_SUBTITLE_LANG_CHANGE);
            memcpy(&ems_msg.info.lang_data, (EMS_SRV_LANG_DATA*)language_data, sizeof(EMS_SRV_LANG_DATA));
            EMS_SRV_SendMessage(&ems_msg);
        }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    }
    return(api_status);
}

/*******************************************************************************
 *
 *  Function Name : RequestNewSubtitleType
 *  Description   : Does the following things:
 *                  a) store the user subtitle type preference in the subtitle
 *                      module.
 *                  b) Updates the PIDs if the subtitle component is running
 *
 *  Parameters    : MODULE *self
 *                  SUBTITLE_TYPE_PREF sub_type_pref
 *  Returns       : status
 *
 ******************************************************************************/
STATUS RequestNewSubtitleType(MODULE *self, SUBTITLE_TYPE_PREF sub_type_pref)
{

    USHORT service_id;

    /* Remove PC Lint */
    sub_type_pref = sub_type_pref;

    /* Update component pids only if component running */
    if (ComponentState(self) != CS_NOT_RUNNING)
    {
        (void)GetCurrentServiceId(self->pdc->cons.pcc, &service_id);

        UpdatePid(self, service_id);
        /* inform verifier of change of ES */
        UpdateCaSystem(self->pdc->cons.pcc->xconnection);
    }

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : ActionSelectComponent
 *  Description   : New component selected from application
 *
 *  Parameters    :SVM_PL_SELECT_COMPONENT * payload
 *  Changes       :
 *  Returns       :status
 *
 ******************************************************************************/
STATUS ActionSelectComponent(void *payload)
{
    COMPONENT_TYPE component_type;
    SVM_PL_SELECT_COMPONENT *component = payload;
    MODULE **cons_modules, *module;
    STATUS status ;
    CORE_CONNECTION *pcc = NULL;
    CONTEXT *p_context = NULL;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    if (XCGetCoreConnection(component->xconnection, &pcc) == OK)
    {
        dec_cons = XCGetDecoderConsumer(pcc);
        /* Allow this only if xconnection has a decoder associated and
            if it is totally configured */
        if ((dec_cons != NULL) &&
            (pcc->state > XC_PENDING))
        {
            cons_modules = dec_cons->modules;
            status = ExtractComponentType(component->service_ref.service_id, component->tag, &component_type,
                                          component->xconnection);
            if (status == OK)
            {
                module = cons_modules[component_type];
                /* disabling module at this point prevents video/audio
                        * glitches when changing demux PID
                         module->method->Disable(module); */
                (void)XCGetLock();
                module->component_tag = component->tag;
                module->method->update->pids.Get = GetComponentInfo;
                (void)XCFreeLock();

                /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
                status = CONTEXT_GetContextByXconnection(component->xconnection, &p_context);
                if(status == OK)
                {
                    if (IsModuleEnabled(module, p_context) == TRUE)
                    {
                        /* about to write to shared module data */
                        (void)XCGetLock();
                        module->method->update->Pids(module, component->service_ref.service_id);
                        (void)XCFreeLock();
                        UpdateCaSystem(module->pdc->cons.pcc->xconnection);
                    }
                }
            }
        }
        else
        {
            status = NOT_OK;
        }
    }
    else
    {
        status = NOT_OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetComponentInfo
 *  Description   : gets component informations
 *
 *  Parameters    : MODULE *self, USHORT service_id, USHORT *es_pid
 *  Changes       :
 *  Returns       : none
 *
 *  Important Note:Handling of dual mono case is not handled properly
 *  in this flow. In future if any project wants to support this it
 *  needs to be addressed properly.
 *
 ******************************************************************************/
static void GetComponentInfo(MODULE *self, USHORT service_id, USHORT *es_pid)
{
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    LANGUAGE_DATA *language_data = NULL;
    STATUS        status = NOT_OK;
    AUDIO_SELECTED selected_audio = AUDIO_SELECTED_NONE;
    DOLBYDIGITAL_STATUS dolby_preference = DD_PREFERRED;
    AUDIO_COMPONENT_IN_PMT audio_component;
    SELECTED_COMPONENT_INFO comp_info;

    if(CT_AUDIO == self->type)
    {
        language_data = self->extra_module_data.audio_data->language_data;
    }
    else if(CT_SUBTITLES == self->type)
    {
        language_data = self->extra_module_data.subtitles_data->language_data;
    }

    memset(&comp_info, 0, sizeof(SELECTED_COMPONENT_INFO));
    comp_info.component_tag = self->component_tag;
    comp_info.type = self->type;

    /* Initialise the sub_type and subtitle standard here and later
       update standard from the PMT */
    comp_info.info.sub_info.sub_type = SUBTITLE_TYPE_NORMAL;
    comp_info.info.sub_info.standard = STANDARD_NONE;

    status = ExtractSelectedComponentInfo(service_id, self->pdc->cons.pcc->xconnection, &comp_info);

    if(OK == status)
    {
        *es_pid = comp_info.es_pid;
        if(CT_AUDIO == self->type)
        {
            memset(&audio_component, 0, sizeof(AUDIO_COMPONENT_IN_PMT));
            audio_component.component_tag = self->component_tag;
            audio_component.language      = comp_info.language;
            audio_component.pid           = *es_pid;
            audio_component.routing       =
                        ( ( comp_info.info.audio_info.no_of_audio_in_es ==
                            AUDIO_IN_ES_LOOP_EQUALS_1 ) ? 0xFF : (0xFF + comp_info.info.audio_info.no_of_audio_in_es ) );

            audio_component.type          = comp_info.info.audio_info.audio_type;

            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetComponentInfo",
                        "ExtractSelectedComponentInfo language[0x%x 0x%x 0x%x] es_pid[0x%x] no_of_audio_in_es = %d",
                        comp_info.language.lang[0],comp_info.language.lang[1],comp_info.language.lang[2],*es_pid,comp_info.info.audio_info.no_of_audio_in_es));

            dolby_preference = GetDolbyDigitalEnableStatus();

            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetComponentInfo",
                        "GetDolbyDigitalEnableStatus dolby_preference : %d audio_type [%d]",
                        dolby_preference, audio_component.type));

            selected_audio = MapAudioTypeToStreamValue(audio_component.type);

            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetComponentInfo",
                        "MapAudioTypeToStreamValue selected_audio : %d", selected_audio));

            CheckAndStopAudioFilePlay();

            ConfigureAudioOutputForAllPorts(self->pdc->cons.cons_device.dev_no, selected_audio,
                                            dolby_preference, audio_component);
        }

        if ((LanguageEquivalent(&comp_info.language, &NO_LANGUAGE) == FALSE) && (language_data))
        {
            /* We need to update subtitle type correctly based on PMT */
            UpdateCurrentLanguageData(self, OVERRIDE_LANG, comp_info.language, comp_info.info.sub_info);
        }
    }
    else
    {
        /* in case of NOT_OK update the es_pid with INVALID PID */
        *es_pid = INVALID_PID;
        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetComponentInfo",
                    "ExtractSelectedComponentInfo status : %d", status));
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateCaSystem
 *  Description   : Checks CA related info and informs CA of any updates
 *
 *  Parameters    : xconnection
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UpdateCaSystem(XCONNECTION xconnection)
{
    SVM_PL_ENABLE_CA_SERVICE pld_enable_ca;

    /* Notify Verifier through CASM. Use an event to itself (SVM) because the
    xconn structures are locked at this point and the DBM accesses them */
    pld_enable_ca.xconnection = xconnection;
    (void)ActionEnableCaService((void *)&pld_enable_ca);
}

/*******************************************************************************
 *
 *  Function Name : DisableCaSystem
 *  Description   : Notifies CASM that this xconn has been destroyed. We do
 *                  this through an event to avoid dead lock because CASM
 *                  is calling DBM and DBM could be locked at this point
 *                  waiting to access the xconn structures. This needs to
 *                  be improved in the future.
 *
 *  Parameters    : xconnection
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DisableCaSystem(XCONNECTION xconnection)
{
    SVM_PL_DISABLE_CA_SERVICE pld_disable_ca;

    /* Notify Verifier through CASM. Use an event to itself (SVM) because the
    xconn structures are locked at this point and the DBM accesses them */
    pld_disable_ca.xconnection = xconnection;
    (void)OSQEasyPost (&pld_disable_ca, sizeof(pld_disable_ca), SVM_EV_QUEUE,
        SVM_TASK, SVM_TASK, SVM_EV_DISABLE_CA_SERVICE);
}


/*******************************************************************************
 *
 *  Function Name : ActionControlTimeout
 *  Description   : only sent during ts active.
 *
 *  Parameters    : payload of the type *EV_PL_TIMER_TIMEOUT
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS ActionControlTimeout(void *payload)
{
    EV_PL_TIMER_TIMEOUT    *CheckTimer;
    COMPONENT_TYPE mod_num;
    CORE_CONNECTION *pcc;
    MODULE **cons_modules;
    UBYTE i;
    STATUS status = NOT_OK;

    XC_DECODER_CONSUMER *dec_cons = NULL;

    CheckTimer = payload;

    for (i = 0; i < MAX_TIMERS_SVM; i++)
    {
         if ((svm_timers_array[i].timer_id == CheckTimer->TimerId) &&
             (svm_timers_array[i].in_use == TRUE))
         {
            break;
         }
    }

    if (i < MAX_TIMERS_SVM)
    {

        if (XCGetCoreConnection(svm_timers_array[i].xconnection, &pcc) == OK)
        {
            dec_cons = XCGetDecoderConsumer(pcc);

            cons_modules = dec_cons->modules;

            for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
            {
                if (CheckTimer->TimerId == cons_modules[mod_num]->timer_id)
                {
                    if (ComponentState(cons_modules[mod_num]) == CS_WAITING_RUNNING)
                    {
                        UpdateComponentStatus(cons_modules[mod_num], CS_RUNNING_TIMEOUT);
                        (void)XCGetLock();
                        cons_modules[mod_num]->timer_id = NULL_TIMER;
                        svm_timers_array[i].in_use        = FALSE;
                        (void)XCFreeLock();
                    }
                    break;
                }
            }

            status = OK;
        }

    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : LanguageEquivalent
 *  Description   : Checks language equivalent
 *
 *  Parameters    :
 *     *language_a - Pointer to a ISO Language
 *     *language_b - Pointer to a ISO Language
 *
 *  Changes       :
 *  Returns       :
 *     TRUE - If language_a is equal to language_b.
 *     FALSE - If language_a is not equal to language_b.
 *
 ******************************************************************************/
BOOLEAN LanguageEquivalent(ISO639 *language_a, ISO639 *language_b)
{
    BOOLEAN status = FALSE;

    if ( (language_a->lang[0] == language_b->lang[0]) &&
         (language_a->lang[1] == language_b->lang[1]) &&
         (language_a->lang[2] == language_b->lang[2]) )
    {
        status = TRUE;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : LanguageEquivalentWithString
 *  Description   : Checks language equivalent to given language string
 *
 *  Parameters    :
 *     *language_a - Pointer to a ISO Language
 *     *language_b - Pointer to language string. Eg: "eng", "nor" etc.
 *
 *  Changes       :
 *  Returns       :
 *     TRUE - If language_a is equal to language_b language string.
 *     FALSE - If language_a is not equal to language_b language string.
 *
 ******************************************************************************/
BOOLEAN LanguageEquivalentWithString(ISO639 *language_a, UBYTE *language_b)
    {
    BOOLEAN status = FALSE;

    if ( (language_a->lang[0] == language_b[0]) &&
         (language_a->lang[1] == language_b[1]) &&
         (language_a->lang[2] == language_b[2]) )
    {
        status = TRUE;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetCompModules
 *  Description   :  Called on decoder initialisation - sets decoder modules pointing to itself
 *
 *  Parameters    : pointer to decoder consumer
 *  Changes       :
 *  Returns       :  void
 *
 ******************************************************************************/
void GetCompModules(XC_DECODER_CONSUMER *pdc)
{
    COMPONENT_TYPE mod_num = CT_END;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    ULONG decoder_no;

    (void)XCGetLock();

    decoder_no = pdc->cons.cons_device.dev_no;

    pdc->modules = f_modules[decoder_no];

    for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
    {
        pdc->modules[mod_num]->pdc = pdc;
    }
    (void)XCFreeLock();
}

#if defined (ENABLE_SVM_LDAI_SUPPORT) || defined (FEATURE_DAI_SDK)
/*******************************************************************************
 *
 *  Function Name : ClearStoredAudioLanguageChangeInfo
 *  Description   :  Clear the audio language change details stored during substitution
  *
 *  Parameters    : None
 *  Changes       :
 *  Returns       :  void
 *
 ******************************************************************************/
void ClearStoredAudioLanguageChangeInfo(void)
{
    memset(&f_pending_override_audio_lang, 0, sizeof(f_pending_override_audio_lang));
    f_pending_override_audio_lang.preference = DEFAULT_LANG;
    f_pending_override_audio_lang.audio_index = 0xFF;
}

/*******************************************************************************
 *
 *  Function Name : RestoreAudioLanguageChange
 *  Description   :  Called after substitution to Live transition to
 *                   restore audio language change done during substitution
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       :  void
 *
 ******************************************************************************/
void RestoreAudioLanguageChange(void)
{
    SVM_PL_OVERRIDE_AUDIO_LANG payload;
    BOOLEAN audio_change_stored = TRUE;

    AUDIO_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "RestoreAudioLanguageChange", "Entry"));

    payload.xconn = XCONNECTION_INVALID;

    switch (f_pending_override_audio_lang.preference)
    {
        case OVERRIDE_LANG:
            payload.type = COMPONENT_OVERRIDE_SELECTION_NONE;
            break;
        case OVERRIDE_LANG_BY_INDEX:
            payload.type = COMPONENT_OVERRIDE_SELECTION_BY_INDEX;
            payload.value.index = f_pending_override_audio_lang.audio_index;
            break;
        case OVERRIDE_LANG_BY_TYPE:
            payload.type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
            payload.value.comp_type = (AUDIO_COMPONENT_TYPE)f_pending_override_audio_lang.audio_index;
            break;
        default:
            audio_change_stored = FALSE;
            AUDIO_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "RestoreAudioLanguageChange", "There is no pending audio language change request"));
            break;
    }
    if(audio_change_stored == TRUE)
    {
        AUDIO_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "RestoreAudioLanguageChange", "There is pending language change request, process the change"));
        payload.lang_selected = f_pending_override_audio_lang.language;
        if(OSQEasyPost(&payload,
                     sizeof(SVM_PL_OVERRIDE_AUDIO_LANG),
                     SVM_EV_QUEUE,
                     SVM_TASK,
                     SVM_TASK,
                     SVM_EV_OVERRIDE_AUDIO_LANG)  != OS_NO_ERR)
        {
            AUDIO_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "RestoreAudioLanguageChange", "OSQEasyPost failed"));
        }
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : CORE_NotifyCADRMFingerPrintInfo
 *  Description   : Called by CASM to inform CA and DRM to send finger print to Vertical devices.
 *
 *  Parameters    : TAG connection, OVERT_FINGER_PRINT_INFO cadrm_finger_print_info
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void CORE_NotifyCADRMFingerPrintInfo(ULONG xconnection, OVERT_FINGER_PRINT_INFO * cadrm_finger_print_info)
{
    SVM_PL_CADRM_FINGER_PRINT_INFO   pl_ca_finger_print_info = {0};

    pl_ca_finger_print_info.xconnection = (XCONNECTION) xconnection;
    pl_ca_finger_print_info.ofp_info    = (OVERT_FINGER_PRINT_INFO) *(cadrm_finger_print_info);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_NotifyCADRMFingerPrintInfo",
        "xconnection=%d ofp_source=[%d] ofp_active=[%d] region_data=[%d] text=[%s] text_length=[%d]",
        xconnection,pl_ca_finger_print_info.ofp_info.ofp_source,pl_ca_finger_print_info.ofp_info.ofp_active,
        pl_ca_finger_print_info.ofp_info.region_data[0],pl_ca_finger_print_info.ofp_info.text,pl_ca_finger_print_info.ofp_info.text_length));

    (void)OSQEasyPost(&pl_ca_finger_print_info,
             sizeof(SVM_PL_CADRM_FINGER_PRINT_INFO),
             SVM_EV_QUEUE,
             CASM_TASK,
             SVM_TASK,
             SVM_EV_CADRM_FINGER_PRINT);

}


/*******************************************************************************
 *
 *  Function Name : ActionCADRMFingerPrint
 *  Description   : Executed when the verifier notifies Finger print info to vertical devices.
 *
 *  Parameters    : SVM_PL_CA_DECODING_CONTROL *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionCADRMFingerPrint(void *payload)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_MEDIA_GATEWAY
    SVM_PL_CADRM_FINGER_PRINT_INFO *fp_info = (SVM_PL_CADRM_FINGER_PRINT_INFO *)payload;

    status = XCNetworkConsumerHandleCADRMFingerPrintInfo(fp_info);
#endif /* ENABLE_MEDIA_GATEWAY */

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CORE_NotifyCADRMViewingProblem
 *  Description   : Called by CASM to inform CA and DRM viewing problem to CORE.
 *
 *  Parameters    : TAG connection, ULONG ca_viewing_problem, ULONG drm_license_status
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_NotifyCADRMViewingProblem(ULONG xconnection, ULONG ca_viewing_problem, ULONG drm_license_status)
{
    SVM_PL_CADRM_VIEWING_PROBLEM   pl_ca_viewing_problem = {0};

    pl_ca_viewing_problem.xconnection           = (XCONNECTION) xconnection;
    pl_ca_viewing_problem.ca_viewing_problem    = ca_viewing_problem;
    pl_ca_viewing_problem.drm_license_status    = drm_license_status;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_NotifyCAViewingProblem",
                    "xconnection=%d ca_viewing_problem=0x%x drm_license_status x%x",
                    xconnection,
                    ca_viewing_problem,
                    drm_license_status));

    (void)OSQEasyPost(&pl_ca_viewing_problem,
                        sizeof(SVM_PL_CADRM_VIEWING_PROBLEM),
                        SVM_EV_QUEUE,
                        CASM_TASK,
                        SVM_TASK,
                        SVM_EV_CADRM_VIEWING_PROBLEM);

}


/*******************************************************************************
 *
 *  Function Name : ActionCaStartDecoding
 *  Description   : Executed when the verifier notifies that an ES is being
 *                  properly decrypted. It enables the decoding of that stream.
 *
 *  Parameters    : SVM_PL_CA_DECODING_CONTROL *
 *  Changes       : module whose pid is given
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionCADRMViewingproblem(void *payload)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_MEDIA_GATEWAY
    SVM_PL_CADRM_VIEWING_PROBLEM *problem = payload;
    XCONNTYPE xconn_type;

    if(OK == (status = XCGetXconnType(problem->xconnection, &xconn_type)))
    {
        if((XCONNTYPE_LIVE_TO_VERTICAL_DEVICE == xconn_type) || (XCONNTYPE_PLAY_TO_VERTICAL_DEVICE == xconn_type))
        {
            status = XCNetworkConsumerHandleCADRMViewingProblem(problem);
        }
    }
#endif /* ENABLE_MEDIA_GATEWAY */

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CORE_CaStartDecoding
 *  Description   : CASM function indicating that the elementary stream
 *                  whose PID is given is being decrypted properly by
 *                  the verifier.
 *  Parameters    : TAG connection, USHORT elementary_pid
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_CaStartDecoding(TAG connection, USHORT elementary_pid)
{
    SVM_PL_CA_DECODING_CONTROL payload;

    payload.xconnection = connection;
    payload.elementary_pid = elementary_pid;

#if (defined (CORE_XCONN_LEVEL1_DBG) || defined (CORE_XCONN_LEVEL2_DBG))
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CaStartDecoding", "CCA CASM authorises X:%d PID:%d", connection, elementary_pid));
#endif
    (void)OSQEasyPost(&payload, sizeof(SVM_PL_CA_DECODING_CONTROL), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
        SVM_EV_CA_START_DECODING);

#ifdef BOOTUP_PROFILING_ENABLED
    Debug_UpdateDecodingInfo(connection,elementary_pid);
#endif

}

#ifdef BOOTUP_PROFILING_ENABLED

static void Debug_UpdateDecodingInfo(TAG connection, USHORT elementary_pid)
{
    CORE_CONNECTION *pcc = NULL;
    CONSUMER_DEV_TYPE cons_dev_type;

    if(XCGetCoreConnection(connection, &pcc) == OK)
    {
        ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
        if(cons_dev_type == CDT_DECODER)
        {
            if(((((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_VIDEO])->current_es_pid)==elementary_pid)
            {
                Debug_UpdateBootupTime("Decoding_VIDEO","CORE");
            }
            if(((((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_AUDIO])->current_es_pid)==elementary_pid)
            {
                Debug_UpdateBootupTime("Decoding_AUDIO","CORE");
            }
       }
    }
    BOOTUP_DBG((INS_FILE_LINE, "CORE_CaStartDecoding", "CASM authorises XCONN:%d PID:%d\n",connection,elementary_pid));

}

#endif


/*******************************************************************************
 *
 *  Function Name : CORE_CaStopDecoding
 *  Description   : CASM function indicating that the elementary stream
 *                  whose PID is given is not being decrypted by
 *                  the verifier.
 *
 *  Parameters    : TAG connection, USHORT elementary_pid
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_CaStopDecoding(TAG connection, USHORT elementary_pid)
{
    SVM_PL_CA_DECODING_CONTROL payload;

    payload.xconnection = connection;
    payload.elementary_pid = elementary_pid;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CaStopDecoding", "CASM doesn't authorise X:%d PID:%d", connection, elementary_pid));
    (void)OSQEasyPost(&payload, sizeof(SVM_PL_CA_DECODING_CONTROL), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
        SVM_EV_CA_STOP_DECODING);
}


/*******************************************************************************
 *
 *  Function Name : ActionCaStartDecoding
 *  Description   : Executed when the verifier notifies that an ES is being
 *                  properly decrypted. It enables the decoding of that stream.
 *
 *  Parameters    : SVM_PL_CA_DECODING_CONTROL *
 *  Changes       : module whose pid is given
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionCaStartDecoding(void *payload)
{
    CONSUMER_CLASS *cons_class;
    SVM_PL_CA_DECODING_CONTROL *control = payload;
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;

#ifdef ENABLE_IP_ABR_SCRAMBLED
    XC_NWFILE_PRODUCER *nwfile_prod = NULL;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCaStartDecoding",
                                    "Request to start decoding for ES PID [%x]",
                                    control->elementary_pid));

    if (XCGetCoreConnection((XCONNECTION)control->xconnection, &pcc) == OK)
    {
        if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
        {
            status = (*(cons_class->ca_run))(pcc->pcons,control->elementary_pid);
        }
#ifdef ENABLE_IP_ABR_SCRAMBLED
        /* ULive01170731-OTT VOD development in CORE */
        if((NULL != pcc->pprod)&&
           (OK == XCGetNwProducerSubType(pcc, &nw_prod_sub_type))&&
           ((HTTP_ABR_PLAYBACK == nw_prod_sub_type)||(HTTP_ABR_VOD_PLAYBACK == nw_prod_sub_type)))
        {
            nwfile_prod = ( XC_NWFILE_PRODUCER * )pcc->pprod;
            nwfile_prod->nw_pb_ca_status_request = FALSE;
        }
#endif /*ENABLE_IP_ABR_SCRAMBLED*/
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ActionCaStopDecoding
 *  Description   : Executed when the verifier notifies that an ES is not being
 *                  decrypted. It disables the decoding of that stream.
 *
 *                    Note: No notifications are being sent to the PSC regarding
 *                    the CA. This will be done directly to the application by
 *                    the verifier. So, the messages XCONN_CONNECT_RESULT_ERROR_CA
 *                    and XCONN_CONNECT_RESULT_WARN_CA are not being sent ever.
 *
 *  Parameters    : SVM_PL_CA_DECODING_CONTROL *
 *  Changes       : module whose pid is given
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionCaStopDecoding(void *payload)
{
    CONSUMER_CLASS *cons_class;
    SVM_PL_CA_DECODING_CONTROL *control = payload;
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc;

#ifdef ENABLE_IP_ABR_SCRAMBLED
    XC_NWFILE_PRODUCER *nwfile_prod = NULL;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;
#endif

    if (XCGetCoreConnection((XCONNECTION)control->xconnection, &pcc) == OK)
    {
        if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
        {
            status = (*(cons_class->ca_stop))(pcc->pcons,control->elementary_pid);
        }
#ifdef ENABLE_IP_ABR_SCRAMBLED
        /* ULive01170731-OTT VOD development in CORE */
        if((NULL != pcc->pprod) &&
           (OK == XCGetNwProducerSubType(pcc, &nw_prod_sub_type))&&
           ((HTTP_ABR_PLAYBACK == nw_prod_sub_type)||(HTTP_ABR_VOD_PLAYBACK == nw_prod_sub_type)))
        {
            nwfile_prod = ( XC_NWFILE_PRODUCER* ) pcc->pprod;
            nwfile_prod->nw_pb_ca_status_request = TRUE;
        }
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : StopModule
 *  Description   : stops the module decoding and clearing the timer related to that module
 *
 *  Parameters    :ptr to module
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void StopModule (MODULE *self)
{
    UBYTE slot;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

#ifdef ENABLE_DAI_SDK_SESSION
    /* disable the component on dai-sdk before stop decoding */
    (void)XCONN_GetDAISessionCallback(&callback);
    if((callback != NULL) && (self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
        ((self->running_status == CS_RUNNING) || (self->running_status == CS_WAITING_RUNNING)|| (self->running_status == CS_RUNNING_TIMEOUT)) &&
        ((self->type == CT_VIDEO) || (self->type == CT_AUDIO)))
    {
        data.xconn = self->pdc->cons.pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        data.comp_type = self->type;
        data.comp_control = E_XCONN_DAI_SESSION_CONTROL_STOP;
        callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL, data);
    }
#endif /* ENABLE_DAI_SDK_SESSION */

    /* BEGIN_IRIS_LIVE */
    /* PURPOSE: XCONN event needed by IRIS-WRAPPER to stop injection in SWESP */
#ifdef IRIS_LIVE
    /* disable the component on dai-sdk before stop decoding */
    XCON_IRIS_HandleStopDecoding(self->pdc->cons.pcc, self->type,
                                self->running_status);
#endif
    /* END_IRIS_LIVE */

    (void)(*self->method->control->StopDecoding)(self);

    if (self->timer_id != NULL_TIMER)
    {
        for (slot=0; slot < MAX_TIMERS_SVM; slot++)
        {
            if ((svm_timers_array[slot].in_use) &&
                (svm_timers_array[slot].timer_id == self->timer_id))
            {
                /* found a timer we need to clear */
                break;
            }
        }
        if (slot != MAX_TIMERS_SVM)
        {
            /* timer to clear is  found */
            (void)TimerClearTimerEx(SVM_TASK, svm_timers_array[slot].timer_id);
            svm_timers_array[slot].in_use = FALSE;
            self->timer_id = NULL_TIMER;
        }
    }

    UpdateComponentStatus(self, CS_AWAITING_CW_VALID);
}

/*******************************************************************************
 *
 *  Function Name : GetUserPreferredAudioRouting
 *  Description   : To Get the User Preferred Audio Routing(TSky MPEG4 STBs)
 *
 *  Parameters    : AUDIO_ROUTING *ar
 *  Changes       : ar
 *  Returns       : OK
 *
 ******************************************************************************/
static AUDIO_ROUTING GetUserPreferredAudioRouting ()
{
    return ( audio_routing_pref );
}

/*******************************************************************************
 *
 *  Function Name : SetUserPreferredAudioRouting
 *  Description   : To Set the User Preferred Audio Routing(TSky MPEG4 STBs)
 *
 *  Parameters    : AUDIO_ROUTING ar
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS SetUserPreferredAudioRouting (AUDIO_ROUTING ar)
{
    audio_routing_pref = ar;
    return ((STATUS)HDISetAudioRouting(ar));
}

#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE

#ifdef PERSIST_AUDIO_LANG_TEST_CODE
static void printdata(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE* data)
{
    USHORT count1 = 0, count2 = 0;
    printf("============PRINT DATA==========\n");
    printf("Num of active ts %d\n",data->num_active_ts);
    printf("checksum %lu\n",data->checksum);
    for(count1 = 0; count1 < data->num_active_ts; count1++)
    {
        for(count2 = 0; count2 < MAX_SERVICE_PER_TS; count2++)
        {
            if(data->ts_info[count1].service_lang_info[count2].slot_in_use == true)
            {
                printf("<%d %d %d> lang %c%c%c\n",
                data->ts_info[count1].transport_stream_id,
                data->ts_info[count1].network_id,
                data->ts_info[count1].service_lang_info[count2].service_id,
                data->ts_info[count1].service_lang_info[count2].audio_language.lang[0],
                data->ts_info[count1].service_lang_info[count2].audio_language.lang[1],
                data->ts_info[count1].service_lang_info[count2].audio_language.lang[2]);
            }
        }
    }
    printf("============PRINT DATA==========\n");
}
#endif

/*******************************************************************************
 *
 *  Function Name : IsAudioOverrideLangAvailable
 *  Description   : For the given service reference, this function checks
 *                  if overriden language exists and returns the slot information
 *                  for same otherwise returns the next free available slot
 *
 *  Parameters    : serv_ref - Service reference
 *                  lang_info - overriden language Info
 *
 *  Returns       : OK.     => If service and/or language is registered.
 *                  NOT_OK. => If the parameter validation fails
 *
 ******************************************************************************/
static BOOLEAN IsAudioOverrideLangAvailable(SERVICE_REF *service_ref, OVERRIDE_LANG_SLOT_INFO *overidden_lang_info)
{
    USHORT ts_indx = 0;
    USHORT service_indx = 0;
    USHORT free_slot_indx = MAX_SERVICE_PER_TS;
    BOOLEAN serv_found = false;
    BOOLEAN free_slot_indx_found = false;
    BOOLEAN new_ts = true;

    for (ts_indx = 0; ts_indx < f_audio_cache_data.num_active_ts; ts_indx++)
    {
        if (f_audio_cache_data.ts_info[ts_indx].transport_stream_id == service_ref->transport_stream_id)
        {
            if(f_audio_cache_data.ts_info[ts_indx].network_id == service_ref->original_network_id)
            {
                new_ts = false;
                for (service_indx = 0; service_indx < MAX_SERVICE_PER_TS; service_indx++)
                {
                    if(f_audio_cache_data.ts_info[ts_indx].service_lang_info[service_indx].slot_in_use == true)
                    {
                        if(f_audio_cache_data.ts_info[ts_indx].service_lang_info[service_indx].service_id ==
                                        service_ref->service_id)
                        {
                            serv_found = true;
                            break;
                        }
                    }
                    else
                    {
                        if(!free_slot_indx_found)
                        {
                            free_slot_indx = service_indx;
                            free_slot_indx_found = true;
                        }
                    }
                }
                break;
            }
        }
    }

    overidden_lang_info->ts_indx = ts_indx;
    if(serv_found)
    {
        overidden_lang_info->serv_indx = service_indx;
    }
    else
    {
        overidden_lang_info->is_new_ts = new_ts;
        if(overidden_lang_info->is_new_ts)
        {
            overidden_lang_info->serv_indx = 0;
        }
        else
        {
            overidden_lang_info->serv_indx = free_slot_indx;
        }
    }

    return serv_found;
}

/*******************************************************************************
 *
 *  Function Name : CalculateChecksum
 *  Description   : calculates the checksum for the data to be persisted
 *
 *  Parameters    : buffer - Input data buffer
 *                  buffer length -Input buffer length
 *                  checksum - checksum for the data buffer
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void CalculateChecksum(UBYTE *buff, ULONG length, ULONG *checksum)
{
    for(;length--;)
    {
      *checksum += *buff++;
    }
}

/*******************************************************************************
 *
 *  Function Name : PersistOverriddenAudioLangData
 *  Description   : Stores the audio language data in flash.
 *
 *  Parameters    : filename - File name of the file to be persisted
 *                  data - data to be written
 *                  data size - size of the data to be written
 *
 *  Returns       : OK.     => If data is stored successfully in flash
 *                  NOT_OK. => If data storage is failure
 *
 ******************************************************************************/
static STATUS PersistOverriddenAudioLangData(UBYTE* filename, CACHE_OVERRIDE_LANG_DATA_PER_SERVICE* data, ULONG size)
{
    STATUS      status = NOT_OK;
    FFS_ERROR   ffs_status;
    ULONG       file_id;

#ifdef PERSIST_AUDIO_LANG_TEST_CODE
    printdata(&f_audio_cache_data);
#endif

    ffs_status = COREFFS_Open((UBYTE *)filename, O_RDWR, 0, FALSE, &file_id, 0 );
    if (ffs_status == FFS_ERR_OK)
    {
        ffs_status = COREFFS_Write(file_id, 0, (UBYTE *)data, size, 0);
        if (ffs_status == FFS_ERR_OK)
        {
            status = OK;
        }
        ffs_status = COREFFS_Close(file_id);
    }


#ifdef PERSIST_AUDIO_LANG_TEST_CODE
    ULONG len;
    printf("==========TEST===============\n");
    memset(&f_audio_cache_data_temp, 0, sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE));
            /*read audio flash header*/
    len = sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE);

    ffs_status = COREFFS_Open((UBYTE *)filename, O_RDWR, 0, FALSE, &file_id, 0 );
    if (ffs_status == FFS_ERR_OK)
    {
        memset(&f_audio_cache_data_temp, 0, sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE));

        /*read data from flash*/
        ffs_status = COREFFS_Read( file_id, 0,  (UBYTE *)&f_audio_cache_data_temp, &len);
        if( ( ffs_status == FFS_ERR_OK ) && (len == sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE)))
        {
            f_audio_cache_data_temp.checksum = 0;
            CalculateChecksum(((UBYTE*)&f_audio_cache_data_temp + AUDIO_LANG_CHECKSUM_SIZE), (sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE) - AUDIO_LANG_CHECKSUM_SIZE),&f_audio_cache_data_temp.checksum);
            printdata(&f_audio_cache_data_temp);
        }
        printf("==========TEST===============\n");
        ffs_status = COREFFS_Close(file_id);
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetOverrideLangForService
 *  Description   : For the given service reference, this function returns the
 *                  overriding langauge that is set by Application for the
 *                  requested component.
 *
 *  Parameters    : service_ref - Input service refernec
 *                  language - overridden language for the service if any
 *
 *  Changes       : langauge.
 *  Returns       : OK.     => if overridden language is found
 *                  NOT_OK. => if service is not found OR if service is present
 *                  but no language for the given component
 *
 ******************************************************************************/
static STATUS GetAudioOverrideLangForService( SERVICE_REF *service_ref, ISO639 *language )
{
    STATUS                  status = NOT_OK;
    OVERRIDE_LANG_SLOT_INFO overidden_lang_info = {0};

#ifdef PERSIST_AUDIO_LANG_TEST_CODE
    printdata(&f_audio_cache_data);
#endif
    if ( ( service_ref != NULL ) && ( language != NULL ) )
    {
        if(IsAudioOverrideLangAvailable(service_ref, &overidden_lang_info))
        {
            SET_LANGUAGE(
            &(f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_language),
            language);
            if ( LanguageEquivalent( language, &NO_LANGUAGE ) == FALSE )
            {
                /* No point in saying status as OK if the language is not set! */
                status = OK;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsOverriddenAudioLangPresentinPMT
 *  Description   : For the given service reference, this function checks
 *                  if overriding langauge that is set by Application for the
 *                  audio component is present in the PMT
 *
 *  Parameters    : service_ref - service reference
 *                  type - audio override type
 *                  audio info - audio info to be retried for num_audios
 *                  num_audios - max number of audios
 *
 *  Returns       : OK.     => If service and/or language is registered.
 *                  NOT_OK. => If the parameter validation fails
 *
 ******************************************************************************/
static BOOLEAN IsOverriddenAudioLangPresentinPMT(SERVICE_REF *service_ref,COMPONENT_OVERRIDE_TYPE *type, AUDIO_COMPONENT_IN_PMT* audio_info, UBYTE num_of_audios)
{
    OVERRIDE_LANG_SLOT_INFO overidden_lang_info = {0};
    USHORT                  count;
    bool                    requested_audio_present = false;

    if ( ( service_ref != NULL ) && ( type != NULL ) && ( audio_info != NULL ) )
    {
        if(IsAudioOverrideLangAvailable(service_ref, &overidden_lang_info))
        {
            type->audio_type =
                f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_type;
            for ( count = 0; count < num_of_audios; count++ )
            {
                if ( ( LanguageEquivalent( &(audio_info[count].language), &(f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_language) ) ) &&
                    ( audio_info[count].type == f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_type))
                {
                    requested_audio_present = TRUE;
                    break;
                }
            }
        }
    }

    return requested_audio_present;
}

/*******************************************************************************
 *
 *  Function Name : InitAudioLangDataStruct
 *  Description   : On box boot up : if the audio data does not exist in persistence storage
 *                  the file is created .
 *                  If it exists the data is copied in local buffer.
 *
 *  Parameters    : None
 *
 *  Returns       : OK. NOT_OK.
 *
 ******************************************************************************/
STATUS InitAudioLangDataStruct(void)
{
    STATUS              status = NOT_OK;
    FFS_ERROR           ffs_status;
    ULONG               file_id;
    ULONG               file_size = 0;
    ULONG               checksum = 0;
    BOOLEAN             need_file_recovery = false;

    memset(&f_audio_cache_data, 0, sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE));

    ffs_status = COREFFS_Open((UBYTE *)AUDIO_OVERRIDEN_LANG_INFO_FILENAME, O_RDWR, 0, FALSE, &file_id, 0 );
    file_size = sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE);

    if(ffs_status == FFS_ERR_FILE_NOT_FOUND)
    {
        ffs_status = COREFFS_Open((UBYTE *)AUDIO_OVERRIDEN_LANG_INFO_FILENAME, O_RDWR, file_size, TRUE, &file_id, 0 );
    }
    else if(ffs_status == FFS_ERR_OK)
    {
        /*read data from flash*/
        ffs_status = COREFFS_Read( file_id, 0,  (UBYTE *)&f_audio_cache_data,&file_size );
        if (( ffs_status == FFS_ERR_OK ) && (file_size == sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE)))
        {
            CalculateChecksum(((UBYTE *)&f_audio_cache_data + AUDIO_LANG_CHECKSUM_SIZE), (sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE) - AUDIO_LANG_CHECKSUM_SIZE),&checksum);
#ifdef PERSIST_AUDIO_LANG_TEST_CODE
            printdata(&f_audio_cache_data);
#endif
            /* If the checksum stored in the header does not match with the one calculated
             * for the data, delete the data as it might be corrupted
             */
            if(f_audio_cache_data.checksum != checksum)
            {
                need_file_recovery = true;
            }
        }
        else
        {
            need_file_recovery = true;
        }

        if(need_file_recovery)
        {
            COREFFS_Delete((UBYTE *)AUDIO_OVERRIDEN_LANG_INFO_FILENAME);
            memset(&f_audio_cache_data, 0,sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE));

            /* Open a new file for persisting the data */
            file_size = sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE);
            ffs_status = COREFFS_Open((UBYTE *)AUDIO_OVERRIDEN_LANG_INFO_FILENAME, O_RDWR, file_size, TRUE, &file_id, 0 );
        }
    }

    if (ffs_status == FFS_ERR_OK)
    {
        (void)COREFFS_Close(file_id);
        status = OK;
    }

    return status;
}
#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE
/*******************************************************************************
*
* Function Name :  ResetOverrideAudioData
* Description   :  If FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE is enabled, delete the
*                  stored preference for all services and reset the RAM cache.
*                  This API will not reset the current service overridden language.
*Parameters    :  None
*
* Changes       :
* Returns       :  OK                 successful set of audio language.
*                  ILLEAGAL_FEATURE   if the feature is not supported
*
******************************************************************************/
STATUS  ResetOverrideAudioDataInFlash(void)
{
    FFS_ERROR           ffs_status;
    ULONG               file_size = 0;
    ULONG               file_id;

    ffs_status = COREFFS_Delete((UBYTE *)AUDIO_OVERRIDEN_LANG_INFO_FILENAME);
    if(ffs_status == FFS_ERR_OK)
    {
        memset(&f_audio_cache_data, 0,sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE));

        /* Open a new file for persisting the data */
        file_size = sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE);
        COREFFS_Open((UBYTE *)AUDIO_OVERRIDEN_LANG_INFO_FILENAME, O_RDWR, file_size, TRUE, &file_id, 0 );
    }
    return ffs_status;
}

#endif
/*******************************************************************************
 *
 *  Function Name : SetOverrideAudioDataForService
 *  Description   : For the given service reference, this function sets the
 *                  overriding langauge that is set by Application for the
 *                  audio component.
 *
 *  Parameters    : serv_lang_pref
 *                  override_type
 *                  language
 *
 *  Changes       : f_audio_cache_data, the global structure and the Flash content.
 *  Returns       : OK.     => If service and/or language is registered.
 *                  NOT_OK. => If the parameter validation fails
 *
 ******************************************************************************/
STATUS SetOverrideAudioDataForService(  SERVICE_REF *service_ref,
                                        COMPONENT_OVERRIDE_TYPE *type,
                                        ISO639 *language)
{
    STATUS                  status = NOT_OK;
    OVERRIDE_LANG_SLOT_INFO overidden_lang_info = {0};

    if ( ( service_ref != NULL ) && ( type != NULL ) && ( language != NULL ) )
    {
        if(IsAudioOverrideLangAvailable(service_ref, &overidden_lang_info))
        {
            SET_LANGUAGE(language,&(f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_language));
            f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_type = type->audio_type;
            status = OK;
        }
        else
        {
            if((overidden_lang_info.ts_indx < MAX_TS_PER_NETWORK) && (overidden_lang_info.serv_indx < MAX_SERVICE_PER_TS))
            {
                SET_LANGUAGE(language,&(f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_language));
                f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].transport_stream_id = service_ref->transport_stream_id;
                f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].network_id= service_ref->original_network_id;
                f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].service_id = service_ref->service_id;
                f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].slot_in_use = true;
                f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_type = type->audio_type;
                f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_count++;
                if(overidden_lang_info.is_new_ts)
                {
                    f_audio_cache_data.num_active_ts++;
                }
                status = OK;
            }
        }
    }

    if(status == OK)
    {
#ifdef PERSIST_AUDIO_LANG_TEST_CODE
        printdata(&f_audio_cache_data);
#endif
        f_audio_cache_data.checksum = 0;
        CalculateChecksum(((UBYTE*)&f_audio_cache_data + AUDIO_LANG_CHECKSUM_SIZE),(sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE) - AUDIO_LANG_CHECKSUM_SIZE),&f_audio_cache_data.checksum);
        status = PersistOverriddenAudioLangData((UBYTE*)AUDIO_OVERRIDEN_LANG_INFO_FILENAME,&f_audio_cache_data,sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE));
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : RemoveOverridenAudioLangDataFromStorage
 *  Description   : For the given service reference, this function removes the
 *                  entry for the service from the persisted data - BAT Update
 *
 *  Parameters    : service_ref
 *
 *  Returns       : OK.     => If service is successfully removed from the storage
 *                  NOT_OK. => If the parameter validation fails
 *
 ******************************************************************************/
STATUS RemoveOverridenAudioLangDataFromStorage(SERVICE_REF *service_ref)
{
    STATUS                  status = NOT_OK;
    OVERRIDE_LANG_SLOT_INFO overidden_lang_info = {0};
    ISO639                  language = NO_LANGUAGE;

    if(service_ref != NULL)
    {
        if(IsAudioOverrideLangAvailable(service_ref, &overidden_lang_info))
        {
            /* clear the data */
            SET_LANGUAGE(&(f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_language),&language);
            f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].audio_type = NO_AUDIO;
            f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].service_id = INVALID_SERVICE_ID;
            f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_lang_info[overidden_lang_info.serv_indx].slot_in_use = false;
            f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].network_id = INVALID_NETWORK_ID;
            f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].transport_stream_id = INVALID_TS_ID;
            f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_count--;

            if((f_audio_cache_data.ts_info[overidden_lang_info.ts_indx].service_count == 0) &&
                (f_audio_cache_data.num_active_ts))
            {
                f_audio_cache_data.num_active_ts--;
            }

#ifdef PERSIST_AUDIO_LANG_TEST_CODE
            printdata(&f_audio_cache_data);
#endif
            f_audio_cache_data.checksum = 0;
            CalculateChecksum((UBYTE*)&f_audio_cache_data, sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE),&f_audio_cache_data.checksum);
            status = PersistOverriddenAudioLangData((UBYTE*)AUDIO_OVERRIDEN_LANG_INFO_FILENAME,&f_audio_cache_data,sizeof(CACHE_OVERRIDE_LANG_DATA_PER_SERVICE));
        }
    }

    return status;
}
#endif

#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
/*******************************************************************************
 *
 *  Function Name : IsRequestedAudioPresentInPMT
 *  Description   : Checks if the requested overriden audio is present in PMT or not
 *
 *  Parameters    :        service_ref        service triplet for which audio needs to be checked
 *                     audio_info        pointer to the audio info present in PMT
 *                    num_of_audios    number of audios present in PMT
 *  Changes       : None
 *  Returns       : TRUE or FALSE
 *
 ******************************************************************************/
static BOOLEAN IsRequestedAudioPresentInPMT(USHORT serv_indx, AUDIO_COMPONENT_IN_PMT* audio_info, UBYTE num_of_audios)
{
    BOOLEAN requested_audio_present = FALSE;
    UBYTE count = 0;

    for ( count = 0; count < num_of_audios; count++ )
    {
        if ( ( LanguageEquivalent( &(audio_info[count].language), &(f_service_override_language[serv_indx].audio_language) ) ) &&
            ( audio_info[count].type == f_service_override_language[serv_indx].audio_type))
        {
            requested_audio_present = TRUE;
            break;
        }
    }

    return requested_audio_present;
}
/*******************************************************************************
 *
 *  Function Name : FreeGivenService
 *  Description   : According the functionality of the APIRegisterOverrideLanguage,
 *                  If both audio & subtitle overridden language is { 0, 0, 0 }
 *                  that particular service will be deleted from the list.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS FreeServiceIfNoOverride(USHORT indx )
{
    SERVICE_REF null_serv_ref = { 0, 0, 0};

    if ( ( LanguageEquivalent(&(f_service_override_language[indx].subtitle_language), &NO_LANGUAGE ) == TRUE ) &&
         ( LanguageEquivalent(&(f_service_override_language[indx].audio_language), &NO_LANGUAGE ) == TRUE  ) )
    {
        f_service_override_language[indx].in_use = FALSE;
        SET_SERVICE_REF( &null_serv_ref, &(f_service_override_language[indx].service_ref ) );
    }

    return ( OK );
}

/*******************************************************************************
 *
 *  Function Name : GetOverrideLangForService
 *  Description   : For the given service reference, this function returns the
 *                  overriding langauge that is set by Application for the
 *                  requested component.
 *
 *  Parameters    : service_ref
 *                  component_type
 *
 *  Changes       : langauge.
 *  Returns       : OK.     => if language is found.
 *                  NOT_OK. => if service is not found OR if service is present
 *                  but no language for the given component
 *
 ******************************************************************************/
static STATUS GetOverrideLangForService( SERVICE_REF *service_ref, COMPONENT_TYPE component, ISO639 *language )
{
    USHORT indx = 0;
    BOOLEAN serv_found = FALSE;
    STATUS status = NOT_OK;

    for ( indx = 0; indx < MAX_NUM_OVERRIDEN_SERVICES; indx++ )
    {
        if ( ( f_service_override_language[indx].in_use == TRUE ) &&
             ( ( f_service_override_language[indx].service_ref.service_id          == service_ref->service_id ) &&
               ( f_service_override_language[indx].service_ref.transport_stream_id == service_ref->transport_stream_id ) &&
               ( f_service_override_language[indx].service_ref.original_network_id == service_ref->original_network_id ) ) )
        {
            serv_found = TRUE;
            break;
        }
    }

    if ( serv_found == TRUE )
    {
        if ( component == CT_AUDIO )
        {
            SET_LANGUAGE(&(f_service_override_language[indx].audio_language), language );
        }
        else if ( component == CT_SUBTITLES )
        {
            SET_LANGUAGE(&(f_service_override_language[indx].subtitle_language), language );
        }
        /* ULive01125866 */
        if ( LanguageEquivalent( language, &NO_LANGUAGE ) == FALSE )
        {    /* No point in saying status as OK if the language is not set! */
            status = OK;
        }
    }
    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : GetSubtitleInfoForService
 *  Description   : For the given service reference, this function returns the
 *                  overriding langauge that is set by Application for the
 *                  requested component.
 *
 *  Parameters    : service_ref
 *                  component_type
 *
 *  Changes       : langauge.
 *  Returns       : OK.     => if language is found.
 *                  NOT_OK. => if service is not found OR if service is present
 *                  but no language for the given component
 *
 ******************************************************************************/
STATUS GetSubtitleInfoForService( SERVICE_REF *service_ref,
                                     COMPONENT_TYPE component,
                                     SUBTITLE_INFO * subtitle_info
                                   )
{
    USHORT indx = 0;
    BOOLEAN serv_found = FALSE;
    STATUS status = NOT_OK;

    for ( indx = 0; indx < MAX_NUM_OVERRIDEN_SERVICES; indx++ )
    {
        if ( ( f_service_override_language[indx].in_use == TRUE ) &&
             ( ( f_service_override_language[indx].service_ref.service_id          == service_ref->service_id ) &&
               ( f_service_override_language[indx].service_ref.transport_stream_id == service_ref->transport_stream_id ) &&
               ( f_service_override_language[indx].service_ref.original_network_id == service_ref->original_network_id ) ) )
        {
            serv_found = TRUE;
            break;
        }
    }

    if ( serv_found == TRUE )
    {
        if ( component == CT_SUBTITLES )
        {
            *subtitle_info = f_service_override_language[indx].subtitle_info;
            status = OK;
        }
    }
    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : GetOverrideTypeForService
 *  Description   : For the given service reference, this function returns the
 *                  overriding type that is set by Application for the
 *                  requested component.
 *
 *  Parameters    : service_ref
 *                  component_type
 *
 *  Changes       : langauge.
 *  Returns       : OK.     => if language is found.
 *                  NOT_OK. => if service is not found OR if service is present
 *                  but no language for the given component
 *
 ******************************************************************************/
static STATUS GetOverrideTypeForService( SERVICE_REF *service_ref,
                                         COMPONENT_TYPE component,
                                         COMPONENT_OVERRIDE_TYPE *type,
                                         USHORT *serv_indx)
{
    USHORT indx = 0;
    BOOLEAN serv_found = FALSE;
    STATUS status = NOT_OK;

    for ( indx = 0; indx < MAX_NUM_OVERRIDEN_SERVICES; indx++ )
    {
        if ( ( f_service_override_language[indx].in_use == TRUE ) &&
             ( ( f_service_override_language[indx].service_ref.service_id          == service_ref->service_id ) &&
               ( f_service_override_language[indx].service_ref.transport_stream_id == service_ref->transport_stream_id ) &&
               ( f_service_override_language[indx].service_ref.original_network_id == service_ref->original_network_id ) ) )
        {
            serv_found = TRUE;
            *serv_indx = indx;
            break;
        }
    }

    if ( serv_found == TRUE )
    {
        if ( component == CT_AUDIO )
        {
            type->audio_type = f_service_override_language[indx].audio_type;
            status = OK;
        }
        else if ( component == CT_SUBTITLES )
        {
            status = NOT_OK; /* currently, type override is not supported. */
        }
    }

    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : SetOverrideLangForService
 *  Description   : For the given service reference, this function sets the
 *                  overriding langauge that is set by Application for the
 *                  requested component.
 *
 *  Parameters    : serv_lang_pref
 *                  component_type
 *
 *  Changes       : f_service_override_languagem, the global array.
 *  Returns       : OK.     => If service and/or language is registered.
 *                  NOT_OK. => If the component is neither audio nor subtitle.
 *
 ******************************************************************************/
STATUS SetOverrideDataForService( COMPONENT_TYPE component,
                                  SERVICE_REF *service_ref,
                                  COMPONENT_OVERRIDE_TYPE *type,
                                       ISO639 *language,
                                       SUBTITLE_INFO * subtitle_info
                                     )
{
    USHORT indx = 0;
    BOOLEAN serv_found = FALSE;
    STATUS status = NOT_OK;
    USHORT first_free_index = ERROR;

    if ( ( service_ref != NULL ) && ( type != NULL ) && ( language != NULL ) )
    {
        for ( indx = 0; indx < MAX_NUM_OVERRIDEN_SERVICES; indx++ )
        {
            if ( f_service_override_language[indx].in_use == TRUE )
            {
                if ( ( f_service_override_language[indx].service_ref.service_id          == service_ref->service_id ) &&
                     ( f_service_override_language[indx].service_ref.transport_stream_id == service_ref->transport_stream_id ) &&
                     ( f_service_override_language[indx].service_ref.original_network_id == service_ref->original_network_id ) )
                {
                    serv_found = TRUE;
                    break;
                }
            }
            else if ( first_free_index == ERROR )
            {
                first_free_index = indx;
            }
        }

        if ( ( serv_found == FALSE ) &&
             ( first_free_index < MAX_NUM_OVERRIDEN_SERVICES ) )
        {
            serv_found = TRUE;
            indx = first_free_index;
            f_service_override_language[indx].in_use = TRUE;
            SET_SERVICE_REF( service_ref,
                             &(f_service_override_language[indx].service_ref ) );
        }

        if ( serv_found == TRUE )
        {
            if ( component == CT_AUDIO )
            {
                SET_LANGUAGE(language,&(f_service_override_language[indx].audio_language) );
                f_service_override_language[indx].audio_type = type->audio_type;
                status = OK;
            }
            else if ( component == CT_SUBTITLES )
            {
                SET_LANGUAGE(language,&(f_service_override_language[indx].subtitle_language) );
                f_service_override_language[indx].subtitle_info = *subtitle_info;
                /* override by type is currently not supported. */
                status = OK;
            }

            (void)FreeServiceIfNoOverride( indx );
        }
    }

    return ( status );
}

#ifdef OVERRIDE_LANGAUGUAGE_DEBUG_DUMP
/*******************************************************************************
 *  Function Name : DumpOverrideLanguageList
 *  Description   : Utility function to dump the lobal array:
 *                  f_service_override_language.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void DumpOverrideLanguageList()
{
    USHORT indx = 0;

    printf("\n\n------------- START OF OVERRIDE LANGUAGES ARRAY ------------- \n\n");

    for ( indx = 0; indx < MAX_NUM_OVERRIDEN_SERVICES; indx++ )
    {
        if ( f_service_override_language[indx].in_use == TRUE )
        {
            printf("[%d %d %d]; Audio:%c%c%c; Subtitle:%c%c%c\n",
            f_service_override_language[indx].service_ref.service_id,
            f_service_override_language[indx].service_ref.transport_stream_id,
            f_service_override_language[indx].service_ref.original_network_id,
            f_service_override_language[indx].audio_language.lang[0],
            f_service_override_language[indx].audio_language.lang[1],
            f_service_override_language[indx].audio_language.lang[2],
            f_service_override_language[indx].subtitle_language.lang[0],
            f_service_override_language[indx].subtitle_language.lang[1],
            f_service_override_language[indx].subtitle_language.lang[2] );
        }
    }

    printf("\n\n-------------  END OF OVERRIDE LANGUAGES ARRAY  ------------- \n\n");
}
#endif

#endif /* FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE */

/*******************************************************************************
 *
 *  Function Name : SelectLanguageMatchingAudio
 *  Description   : For a given language, this will return the various combinations
 *                  for the given set of audios.
 *
 *  Parameters    : [IN]reqd_language   : This will the language for which we are supposed
 *                                        to find appropriate data in "audio_info'
 *                  [IN]audio_info      : Pointer to the array of structures, contains info
 *                                        about audios available(all languages, all types)
 *                  [IN]num_of_audios   : size of "audio_info"
 *                  [OUT]availability   : This structure will be filled & returned as
 *                                        appropriate.
 *                  [IN]override_type   : indicates the overriding type. If no overriding,
 *                                        its value will be None.
 *                  [IN]value           : used if the "override_type" is anything other than
 *                                        None.
 *
 *  Changes       : availability    : Will be filled with appropriate data for the given
 *                                    language. The member index indicates to the index in
 *                                    the structure "audio_info".
 *
 *  Returns       : OK              : If all the data given is correct.
 *                  NOT_OK          : Some data given is wrong.
 *
 ******************************************************************************/
static STATUS SelectLanguageMatchingAudio( ISO639* reqd_language, AUDIO_COMPONENT_IN_PMT* audio_info,
                                           UBYTE num_of_audios, AUDIO_AVAILABILTIY *availability,
                                           COMPONENT_OVERRIDE_SELECTION_TYPE override_type,
                                           OVERRIDE_SELECTION_VALUE value )
{
    UBYTE count = 0;
    STATUS status = NOT_OK;
    UBYTE select_from_index = 0;
    UBYTE alternate_audio_index = INVALID_INDEX_TO_SELECT;
    BOOLEAN index_in_lang_found = FALSE;
    ULONG pref_lang = ( ( reqd_language->lang[0] * (ULONG)SHORT_OFFSET ) +
                        ( reqd_language->lang[1] * (ULONG)BYTE_OFFSET ) +
                        ( reqd_language->lang[2] ) );
    ULONG this_lang;

    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SelectLanguageMatchingAudio",
                "Lang:%c%c%c; override_type:%d audio_comp_type:%d",
                reqd_language->lang[0], reqd_language->lang[1], reqd_language->lang[2], override_type, value.audio_comp_type));

    switch( override_type )
    {
        case COMPONENT_OVERRIDE_SELECTION_NONE:
        {
            for ( count = 0; count < num_of_audios; count++ )
            {
                this_lang = ( ( audio_info[count].language.lang[0] * (ULONG)SHORT_OFFSET ) +
                              ( audio_info[count].language.lang[1] * (ULONG)BYTE_OFFSET ) +
                              ( audio_info[count].language.lang[2] ) );

                if ( MatchDolbyAudio( audio_info[count].type ) && (availability->highest_dolby_type < audio_info[count].type) )
                {
                    availability->highest_dolby_type = audio_info[count].type;
                }

                if ( ( LanguageEquivalent( &(audio_info[count].language), reqd_language ) ) ||
                     ( isAlternateLanguageMatched(pref_lang, this_lang ) ) ||
                     ( pref_lang == 0x00 ) )
                {   /* Language found or there is no language given(in which assume every language to be correct!) */

                    if ( MATCH_MPEG_AUDIO( audio_info[count].type ) &&
                         ( audio_info[count].type > availability->mpeg_type ) )
                    {
                        /* The if statement here takes care of 2 things:
                         * 1. Only MPEG audio is dealt in this loop
                         * 2. The priority of audio type is maintained: MPEG4 > MPEG2 > MPEG1 */
                        availability->mpeg_type  = audio_info[count].type;
                        availability->mpeg_index = count;
                    }
                    if ( MatchDolbyAudio( audio_info[count].type ) &&
                         ( audio_info[count].type > availability->dolby_type ) )
                    {
                        /* The if statement here takes care of 2 things:
                         * 1. Only Dolby audio is dealt in this loop
                         * 2. The priority of audio type is maintained: AC3+ > AC3 */
                        availability->dolby_type   = audio_info[count].type;
                        availability->dolby_index  = count;
                    }
                }
                else
                {   /* this particular audio is of different audio. Let us try to keep type available */
                    if ( MATCH_MPEG_AUDIO( audio_info[count].type ) &&
                         ( availability->any_mpeg_available == FALSE ) )
                    {
                        availability->any_mpeg_available = TRUE;
                    }
                    if ( MatchDolbyAudio( audio_info[count].type ) &&
                         ( availability->any_dolby_available == FALSE ) )
                    {
                        availability->any_dolby_available = TRUE;
                    }
                }

                status = OK;
            }
        }
            break;

        case COMPONENT_OVERRIDE_SELECTION_BY_INDEX:
        {
            if ( value.index >= num_of_audios )
            {   /* We can't select an audio beyond PMT!! So forcefully select the first audio */
                select_from_index = 0x00;
            }

            else if ( pref_lang == 0x00 )
            { /* If no language is given, we consider the index w.r.t PMT directly. */
                select_from_index = value.index;
            }
            else
            {   /* 1. Language has been provided then, the index is applicable within the language.
                 */
                select_from_index = 0; /* to start off! */

                for ( count = 0; count < num_of_audios; count++ )
                {
                    this_lang = ( ( audio_info[count].language.lang[0] * (ULONG)SHORT_OFFSET ) +
                              ( audio_info[count].language.lang[1] * (ULONG)BYTE_OFFSET ) +
                              ( audio_info[count].language.lang[2] ) );

                    if ( ( LanguageEquivalent( &(audio_info[count].language), reqd_language ) ) ||
                         ( isAlternateLanguageMatched(pref_lang, this_lang ) ) )
                    {
                        if ( select_from_index == value.index )
                        {   /* Found the required index within the language! */
                            index_in_lang_found = TRUE;
                            select_from_index = count;
                            break;
                        }
                        else if( alternate_audio_index == INVALID_INDEX_TO_SELECT )
                        {
                            /* in case if an exact match is not found, we can select this index*/
                            alternate_audio_index = count;
                        }
                        select_from_index++;
                    }
                }

                if ( index_in_lang_found == FALSE )
                {
                    if(alternate_audio_index != INVALID_INDEX_TO_SELECT)
                    {
                        /* We counld not find the index for the given language
                                            * since another audio of the same language is present, select that index */
                        select_from_index = alternate_audio_index;
                    }
                    else
                    {
                        /* We could not find the index for the given language.
                                            * So, just give the 1st one in PMT. */
                        select_from_index = 0;
                    }
                }
            }

            if ( MATCH_MPEG_AUDIO( audio_info[select_from_index].type ) )
            {
                availability->mpeg_index = select_from_index;
                availability->mpeg_type  = audio_info[select_from_index].type;
            }
            else if ( MatchDolbyAudio( audio_info[select_from_index].type ) )
            {
                availability->dolby_index = select_from_index;
                availability->dolby_type  = audio_info[select_from_index].type;
            }
            status = OK;

        }
            break;

        case COMPONENT_OVERRIDE_SELECTION_BY_TYPE:
        {
            for ( count = 0; count < num_of_audios; count++ )
            {
                this_lang = ( ( audio_info[count].language.lang[0] * (ULONG)SHORT_OFFSET ) +
                              ( audio_info[count].language.lang[1] * (ULONG)BYTE_OFFSET ) +
                              ( audio_info[count].language.lang[2] ) );

                if ( ( LanguageEquivalent( &(audio_info[count].language), reqd_language ) ) ||
                    ( isAlternateLanguageMatched(pref_lang, this_lang ) ) )
                {
                    if ( audio_info[count].type == value.audio_comp_type )
                    {
                        /* Found the required language & matching type! */
                        index_in_lang_found = TRUE;
                        select_from_index = count;
                        break;
                    }
                    else if( alternate_audio_index == INVALID_INDEX_TO_SELECT )
                    {
                        alternate_audio_index = count;
                    }
                }
            }

            if ( index_in_lang_found == FALSE )
            {
                if(alternate_audio_index != INVALID_INDEX_TO_SELECT)
                {
                    select_from_index = alternate_audio_index;
                }
                else
                {
                    select_from_index = 0;
                }
            }

            if ( MATCH_MPEG_AUDIO( audio_info[select_from_index].type ) )
            {
                availability->mpeg_index = select_from_index;
                availability->mpeg_type  = audio_info[select_from_index].type;
            }
            else if ( MatchDolbyAudio( audio_info[select_from_index].type ) )
            {
                availability->dolby_index = select_from_index;
                availability->dolby_type  = audio_info[select_from_index].type;
            }

            status = OK;
        }
            break;

        default:
            break;
    }

    if ( ( availability->mpeg_index == MAXIMUM_AUDIO_IN_SINGLE_PMT ) &&
         ( availability->dolby_index == MAXIMUM_AUDIO_IN_SINGLE_PMT ) &&
         ( availability->any_dolby_available == FALSE ) &&
         ( availability->any_mpeg_available == FALSE ) )
    {   /* This piece of code should never be executed because:
         * 1. The above if case can be TRUE only if we find zero audios
         * 2. If number of audios are zero, we would not even have come here.
         *    Hence, not possible.         */
         status = NOT_OK;
    }

    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SelectLanguageMatchingAudio",
                 "status:%d; Mpeg[%d %d]; Dolby[%d %d]; Any[%d %d]", status,
                 availability->mpeg_type, availability->mpeg_index,
                 availability->dolby_type, availability->dolby_index,
                 availability->any_mpeg_available, availability->any_dolby_available ));
    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : DetermineActualAudio
 *  Description   : For a given language, this will return the various combinations
 *                  for the given set of audios.
 *
 *  Parameters    : [IN]dolby_preference : Enumeration to indicate the preference.
 *                                         Note: This is a project configuration.
 *                  [IN]availability     : This structure contains the data which is used
 *                                         to make the decision.
 *                  [IN]audio_lang_pref  : Enumeration which indicates the language-type
 *                                         preference. i.e., whether language is preferred
 *                                         over encoding type or the other way round.
 *                                         Note: This is a project configuration.
 *
 *  Changes       : availability    : None.
 *
 *  Returns       : AUDIO_SELECTED  : Enumeration which indicates which type of audio
 *                                    must be selected.
 *
 ******************************************************************************/
static AUDIO_SELECTED DetermineActualAudio( DOLBYDIGITAL_STATUS dolby_preference, AUDIO_AVAILABILTIY* availability,
                                            AUDIO_PREFERENCE audio_lang_pref )
{
    AUDIO_SELECTED return_value = AUDIO_SELECTED_NONE;

    switch ( dolby_preference )
    {
        case DD_PREFERRED:

            if ( availability->dolby_type != NO_AUDIO )
            {
                return_value = AUDIO_SELECTED_DOLBY_ONLY;
            }
            else if ( availability->mpeg_type != NO_AUDIO )
            {
                if ( audio_lang_pref == AUDIO_LANGUAGE_PREFERRED_OVER_TYPE )
                {
                    return_value = AUDIO_SELECTED_MPEG_ONLY;
                }

                if ( ( audio_lang_pref == AUDIO_TYPE_PREFERRED_OVER_LANGUAGE ) &&
                     ( availability->any_dolby_available == FALSE ) )
                {   /* User desperately wants Dolby, but available for this service in the stream!
                     * So, select MPEG itself. */
                    return_value = AUDIO_SELECTED_MPEG_ONLY;
                }
            }
            break;

        case DD_NOT_PREFERRED:
            if ( availability->mpeg_type != NO_AUDIO )
            {
                return_value = AUDIO_SELECTED_MPEG_ONLY;
            }
            else if ( availability->dolby_type != NO_AUDIO )
            {
                if ( audio_lang_pref == AUDIO_LANGUAGE_PREFERRED_OVER_TYPE )
                {
                    return_value = AUDIO_SELECTED_DOLBY_ONLY;
                }

                if ( ( audio_lang_pref == AUDIO_TYPE_PREFERRED_OVER_LANGUAGE ) &&
                     ( availability->any_mpeg_available == FALSE ) )
                {   /* User desperately wants Dolby, but available for this service in the stream!
                     * So, select MPEG itself. */
                    return_value = AUDIO_SELECTED_DOLBY_ONLY;
                }
            }
            break;

        case DD_NEVER:
            if ( availability->mpeg_type != NO_AUDIO )
            {
                return_value = AUDIO_SELECTED_MPEG_ONLY;
            }
            else if ( availability->any_mpeg_available == FALSE )
            {
                /* There is no MPEG at all in this stream, convey that to caller! */
                return_value = AUDIO_SELECTED_INVALID;
            }
            break;

        case DD_ONLY:
            if ( availability->dolby_type != NO_AUDIO )
            {
                return_value = AUDIO_SELECTED_DOLBY_ONLY;
            }
            else if ( availability->any_dolby_available == FALSE )
            {
                /* There is no AC3 at all in this stream, convey that to caller! */
                return_value = AUDIO_SELECTED_INVALID;
            }
            break;

        case DD_AND_MPEG:
            if ( ( availability->dolby_type != NO_AUDIO ) &&
                 ( availability->mpeg_type != NO_AUDIO ) )
            {
                return_value = AUDIO_SELECTED_BOTH_DOLBY_MPEG;
            }
            else if ( availability->dolby_type != NO_AUDIO )
            {
                return_value = AUDIO_SELECTED_DOLBY_ONLY;
            }
            else if ( availability->mpeg_type != NO_AUDIO )
            {
                return_value = AUDIO_SELECTED_MPEG_ONLY;

            }
            break;

        default:
            break;
    }

     AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "DetermineActualAudio",
                "dolby_preference:%d; audio_lang_pref:%d; return_value:%d", dolby_preference, audio_lang_pref, return_value ));
    return ( return_value );
}

/*******************************************************************************
 *
 *  Function Name : ConfigureAudioOutputForAllPorts
 *  Description   : Configures
 *                  1. Analog ports
 *                     a. Configure Down Mixing
 *                     b. Configure the Audio Routing
 *                  2. Digital Ports.
 *                     a. Configure each port - HDMI, IEC958(SPDIF)
 *                     b. Encoding Type to be sent on digital port.
 *
 *  Parameters    : [IN]device_number     : Decoder number for which the settings must be
 *                                          applied.
 *                  [IN]selected_audio    : Whether Dolby or MPEG will is the audio that is
 *                                          available that has to be set as output.
 *                  [IN]dolby_preference  : Used to decide whether the digital ports must be
 *                                          configured or not. For DD_AND_MPEG case, it is
 *                                          done in StartAudio() and not here.
 *                  [IN]routing           : Routing of audio to be applied over analog port.
 *
 *  Changes       : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
/*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
static void ConfigureAudioOutputForAllPorts( ULONG device_number, AUDIO_SELECTED selected_audio,
                                             DOLBYDIGITAL_STATUS dolby_preference, AUDIO_COMPONENT_IN_PMT audio_component )
{
    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ConfigureAudioOutputForAllPorts",
                        "selected_audio = %d\n", selected_audio ));

    if ( ( selected_audio > AUDIO_SELECTED_NONE ) && ( selected_audio < AUDIO_SELECTED_INVALID ) )
    {
        if ( GetDolbyDigitalDecoderSupport() == TRUE )
        {   /* If if have the Dolby decoding capability in the box, we can down mix! */
            ConfigureDownMixing( selected_audio );
        }
        else
        {
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ConfigureAudioOutputForAllPorts",
                        "Down Mixing not possible" ));
        }

        /* For DD_AND_MPEG case, we handle it in StartAudio() */
        if ( dolby_preference != DD_AND_MPEG )
        {
            /*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
            ConfigureDigitalAudioPort( device_number, selected_audio,audio_component.type );
        }

        SetBoxOutputAudioRouting( audio_component.routing );
    }
    else
    {
        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ConfigureAudioOutputForAllPorts", "Invalid Audio is given"));
    }
}

/*******************************************************************************
 *
 *  Function Name : ConfigureDownMixing
 *  Description   : Configures Down Mixing
 *
 *  Parameters    : [IN]audio_found : Down Mixing can/must be applied only for Dolby
 *                                    audio only. For MPEG, it does not take any action.
 *
 *  Changes       : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
static void ConfigureDownMixing( AUDIO_SELECTED audio_found )
{
    DOLBYDIGITAL_OPMODE dolby_op_mode = (DOLBYDIGITAL_OPMODE)0xFF; /* Some invalid value to initialise */
    HDI_STATUS status = NOT_OK;

    /*
     * 1. If we have found a dolby audio then update, the downmixing method
     *    according to the preference.
     * 2. The case is considered if audio_found is Dolby since in case of
     *    "AUDIO_SELECTED_BOTH_DOLBY_MPEG", the dolby is sent to external
     *    decoders. The internal decoder will decode MPEG only.
     * 3. This function will be called only if decoder is available in the
     *    box, this check must be done by the caller function.
     */
    if ( audio_found == AUDIO_SELECTED_DOLBY_ONLY )
    {
        /* Read the OperationalMode  (OPMODE_LINE or OPMODE_RF) */
        dolby_op_mode = GetDolbyDigitalOperationalMode();

        if (dolby_op_mode == OPMODE_LINE_MONO)
        {
            status = HDISetDolbyDigitalOpMode(ENHANCE_LINE_MONO);
        }
        else if (dolby_op_mode == OPMODE_LINE_STEREO)
        {
            status = HDISetDolbyDigitalOpMode(ENHANCE_LINE_STEREO);
        }
        else if (dolby_op_mode == OPMODE_RF)
        {
            status = HDISetDolbyDigitalOpMode(ENHANCE_RF);
        }
    }
    else
    {
        /* No down mixing is required since the audio is not Dolby,
         * so this function must act like a stub. so lets return OK. */

        status = OK;
    }

    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ConfigureDownMixing",
                "audio_found:%d; dolby_op_mode:%d; status:%d", audio_found, dolby_op_mode, status ));
}

/*******************************************************************************
 *
 *  Function Name : ConfigureDigitalAudioPort
 *  Description   : Configures Digital Ports - HDMI & IEC958(SPDIF)
 *
 *  Parameters    : [IN]selected_audio : The audio encoding type that will is available
 *                                       to be output on the digital port. The combination
 *                                       of this, along with port capability & user
 *                                       preference decides how the port is configured.
 *                  [IN]cons_device    : device number for which, these settings has to be
 *                                       applied.
 *
 *  Changes       : None.
 *
 *  Returns       : OK             : If configuration setting is successful.
 *                  NOT_OK         : If configuration setting is unsuccessful.
 *
 ******************************************************************************/
/*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
/*Actual settings of the configurations to audio ports is taken care after the consumer PID's are set through SetDigitalAudioPortConguration call */
static STATUS ConfigureDigitalAudioPort( DEVICE_NO cons_device, AUDIO_SELECTED selected_audio, AUDIO_COMPONENT_TYPE audio_type)
{
    HDI_STATUS                  status = OK;
    DIGITAL_AUDIO_PORT_INFO digital_port_info = { FALSE, DIGITAL_AUDIO_HDMI_OUTPUT, DIGITAL_AUDIO_FORMAT_NO_SUPPORT, DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF, DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF, { 0, 0 }, TRUE } ;
    DIGITAL_AUDIO_SOURCES   audio_result = (DIGITAL_AUDIO_SOURCES)0xFF; /* There is no macro, so assign to some magic invalid value */
    IEC958_SUPPORT          iec958Support = NO_IEC958;
    IEC958_OUTPUT_PREF      iec958Pref = DECODED_PCM_PREF;

    /*
     * The selected_audio value is not checked against AUDIO_SELECTED_NONE
     * and AUDIO_SELECTED_INVALID since it is already done at the caller
     * level of this function.
     */
    /* Removing PC Lint */
    cons_device = cons_device;

    if (GetDigitalAudioInterfaceCapab()) /* Dual SPDIF output case */
    {
        /* Get IEC 958 support provided, as this is needed for both cases i.e. with or without an AC3 decoder */
        GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&digital_port_info);

        /*Set audio Output and its format*/
        if (( digital_port_info.output_inuse == TRUE ) &&
             ( digital_port_info.output_format != DIGITAL_AUDIO_FORMAT_NO_SUPPORT ))
        {
            if( digital_port_info.output_format == DIGITAL_AUDIO_FORMAT_SWITCHABLE )
            {
                if (( digital_port_info.user_pref_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF ) &&
                     ( selected_audio == AUDIO_SELECTED_DOLBY_ONLY ))
                {   /* User wants Undecoded & AC3 is available! */
                    if(audio_type == AC3_PLUS_AUDIO)
                    {
                        audio_result = TRANSCODED_AC3;
                    }
                    else
                    {
                        audio_result = PASS_THROUGH_AUDIO;
                    }
                }
                else if(( digital_port_info.user_pref_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF ) &&
                         ( selected_audio == AUDIO_SELECTED_DOLBY_ONLY ))
                {
                    audio_result = PASS_THROUGH_AUDIO;
                }
                else
                {   /* Either user wants decoded or AC3 is not available! */
                    audio_result = DECODED_PCM;
                }
#if defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT)
                /* CQ1469859 - Check the HDTV capability for AC3/ AC3+ passthrough via EDID TI tag */
#ifdef ENABLE_AUTO_EDID_SUPPORT
                if(IsAutoEdidModeEnabled() == TRUE)
#endif
                {
#ifdef ENABLE_AUTO_EDID_SUPPORT
                if(IsAutoEdidModeEnabled() == TRUE)
#endif
                {
                    DetermineAudioByHDTVAudioCapsForDD(&audio_result, audio_type);
                }
                }
#endif
            }
            else if( digital_port_info.output_format == DIGITAL_AUDIO_FORMAT_FIXED_PCM )
            {   /* User Preference Don't care because the box is not able to switch.
                             * So don't bother about any input, set result as decoded PCM! */
                audio_result = DECODED_PCM;
            }
            digital_port_info.source_result.result_setting = TRUE;
            digital_port_info.source_result.audio_result = audio_result;
            SetAudioPortInfo(digital_port_info);
        }

        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ConfigureDigitalAudioPort",
                    "HDMI: selected_audio:%d; audio_result:%d; status:%d", selected_audio, audio_result, status ));

        GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&digital_port_info);

        if (( digital_port_info.output_inuse == TRUE ) &&
             ( digital_port_info.output_format != DIGITAL_AUDIO_FORMAT_NO_SUPPORT ))
        {
            audio_result = (DIGITAL_AUDIO_SOURCES)0xFF;
            if(digital_port_info.output_format == DIGITAL_AUDIO_FORMAT_SWITCHABLE)
            {
                if (( digital_port_info.user_pref_format == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF ) &&
                     ( selected_audio == AUDIO_SELECTED_DOLBY_ONLY ))
                {
                    if(audio_type==AC3_PLUS_AUDIO)
                    {
                        audio_result = TRANSCODED_AC3;
                    }
                    else
                    {
                        audio_result = PASS_THROUGH_AUDIO;
                    }
                }
                else
                {
                    audio_result = DECODED_PCM;
                }
            }
            else if(digital_port_info.output_format == DIGITAL_AUDIO_FORMAT_FIXED_PCM)
            {   /* User Preference Don't care because the box is not able to switch.
                 * So don't bother about any input, set result as decoded PCM! */
                audio_result = DECODED_PCM;
            }
            digital_port_info.source_result.result_setting = TRUE;
            digital_port_info.source_result.audio_result = audio_result;
            SetAudioPortInfo(digital_port_info);
        }

        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ConfigureDigitalAudioPort",
                    "958 :selected_audio:%d; audio_result:%d; status:%d", selected_audio, audio_result, status ));
    }
    else /* Single SPDIF formatter case */
    {
        iec958Support = (IEC958_SUPPORT)GetIEC958Support();

        if ( iec958Support == SWITCHABLE )
        {   /* The hardware supports switchable format, So go ahead and see what the user wants. */
            GetIEC958OutputPref(&iec958Pref);

            if ( ( iec958Pref == UNDECODED_AC3_PREF ) &&
                 ( selected_audio == AUDIO_SELECTED_DOLBY_ONLY ) )
            {    /* User wants Undecoded & AC3 is available! */
                if(audio_type==AC3_PLUS_AUDIO)
                {
                    audio_result = TRANSCODED_AC3;
                }
                else
                {
                    audio_result = PASS_THROUGH_AUDIO;
                }
            }
            else
            {   /* Either user wants decoded or AC3 is not available! */
                audio_result = DECODED_PCM;
            }
        }
        else if ( iec958Support == FIXED_PCM )
        {   /* User Preference don't care because the box is not able to switch.
             * So don't bother about any input, set result as decoded PCM! */
            audio_result = DECODED_PCM;
        }
        SetIEC958AudioSourceResult(audio_result);
        AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ConfigureDigitalAudioPort",
                    "958 Only: selected_audio:%d; audio_result:%d; status:%d", selected_audio, audio_result, status ));
    }

    return ( (STATUS)status );
}

/*******************************************************************************
 *
 *  Function Name : SetBoxOutputAudioRouting
 *  Description   : Configures Routing of audio over analog ports.
 *
 *  Parameters    : [IN]routing : Routing to be configured.
 *
 *  Changes       : None.
 *
 *  Returns       : OK      : If setting is successful.
 *                  NOT_OK  : If setting is unsuccessful.
 *
 ******************************************************************************/
static STATUS SetBoxOutputAudioRouting( UBYTE routing )
{
    HDI_STATUS status = NOT_OK;

    switch( routing )
    {
        case 0:
        {
           status = HDISetAudioRouting( AUDIO_LEFT ) ;
           break;
        }
        case 1:
        {
           status = HDISetAudioRouting( AUDIO_RIGHT ) ;
           break;
        }
        default:
        {
            /*Checking the user preference for audio type(for TSky MPEG4 STBs)*/

            /* CQ969254: Core should use the user preferred routing if set by
               application . But in case of dual mono audio if the route
               preference is selected then it might override the language preference
               so the route preference will only be used for stereo audio */

            status  = HDISetAudioRouting(GetUserPreferredAudioRouting());
            break;
        }
    }

    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SetBoxOutputAudioRouting",
                "routing:%d; status:%d", routing, status ));

    return ( (STATUS)status );
}

/*******************************************************************************
 *
 *  Function Name : ContinueSearchingInShortlistedAudio
 *  Description   : This function will decide whether the search for audio based
 *                  on the given info.
 *
 *  Parameters    : [IN]pref_level          : language preference
                    [IN]selected_audio      : indicates the audio selection
 *                  [IN]dolby_preference    : dolby preference
 *                                            Note: This is project specific
 *                  [IN]availability        : availability of audio in the
 *                                            shortlisted array.
 *                  [OUT]box_decode_index   : will be filled based on the inputs
 *                  [OUT]digital_port_index : will be filled based on the inputs
 *                  [IN] conn_type          : to check if its transcode related xcons
 *  Changes       : None.
 *
 *  Returns       : OK      : If setting is successful.
 *                  NOT_OK  : If setting is unsuccessful.
 *
 ******************************************************************************/
static BOOLEAN ContinueSearchingInShortlistedAudio(LANG_PREF pref_level, AUDIO_SELECTED selected_audio, DOLBYDIGITAL_STATUS dolby_preference,
                                                    AUDIO_AVAILABILTIY *availability, UBYTE *box_decode_index,
                                                    UBYTE *digital_port_index, XCONNTYPE conn_type)
{
    BOOLEAN ret_value = FALSE;

    if ( selected_audio == AUDIO_SELECTED_NONE)
    {
        /* This means there is no selection possible for current language,
         * but it is posible for other language, so continue the search for
         * next preference language. */
        ret_value = TRUE;
    }

    if ( selected_audio == AUDIO_SELECTED_DOLBY_ONLY )
    {
        /* for streaming or transcode xcons whatever is selected by user is to be given higher preference than finding the highest dolby type
        hence continue the search only if its not transcode xcons */
        if(( availability->highest_dolby_type > availability->dolby_type) && (pref_level != OVERRIDE_LANG)&&
            (conn_type != XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE) && (conn_type != XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK))
        {
            ret_value = TRUE;
        }
        if ( dolby_preference == DD_AND_MPEG )
        {
            /* We should not break our search if we have found only Dolby for
             * DD_AND_MPEG case. We need to continue searching for MPEG audio.
             * In this case, there will one language via digital port &
             * another language through analog ports of the STB. */
            SET_AUDIO_INDEX(digital_port_index, availability->dolby_index);
            ret_value = TRUE;
        }
        else
        {
            if( (availability->highest_dolby_type == availability->dolby_type) &&
                (*box_decode_index != availability->dolby_index))
            {
                *box_decode_index = availability->dolby_index;
            }
            SET_AUDIO_INDEX(box_decode_index, availability->dolby_index );
        }
    }

    if ( selected_audio == AUDIO_SELECTED_MPEG_ONLY )
    {
        SET_AUDIO_INDEX( box_decode_index, availability->mpeg_index );
    }

    if ( selected_audio == AUDIO_SELECTED_BOTH_DOLBY_MPEG )
    {
        SET_AUDIO_INDEX( box_decode_index, availability->mpeg_index );
        SET_AUDIO_INDEX( digital_port_index, availability->dolby_index );
    }

    if ( selected_audio == AUDIO_SELECTED_INVALID )
    {
        /* The resultant of all the params given is erroneous.
         * Hence DetermineActualAudio() is returning invalid;
         * No point in continuing the for loop, so break the search. */
    }

    return ( ret_value );
}

/*******************************************************************************
 *
 *  Function Name : StoreAdvanceOverrideLanguage
 *  Description   : This function is used to store override language in advance
 *                  in a global structure
 *
 *  Parameters    : [IN]language            : Specifies the overridden language
 *                  [IN]info                : To specify the component override
 *                                            selection info for which the language
 *                                            should be set.
 *                  [IN]                    subtitle_info : subtitle standard and subtitle type
 *                  [IN]next_xconn_type     : Specify the upcoming Xconnection type
 *
 *  Changes       : None.
 *
 *  Returns       : OK                : If storing is successful.
 *                  ILLEGAL_PARAMETER : one or more parameters is errorneous
 *
 ******************************************************************************/
STATUS StoreAdvanceOverrideLanguage( ISO639* language,
                                             COMPONENT_OVERRIDE_SELECTION_INFO * info,
                                             SUBTITLE_INFO * subtitle_info,
                                     XCONNTYPE next_xconn_type
                                   )
{
    STATUS status = ILLEGAL_PARAMETER;
    COMPONENT_OVERRIDE_SELECTION_TYPE     type;

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"StoreAdvanceOverrideLanguage", "Entry" ));

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"StoreAdvanceOverrideLanguage", "lang: %s info->comp_override_sel_type: %d, info->comp_type: %d, next_xconn_type: %d",
        language->lang, info->comp_override_sel_type, info->comp_type, next_xconn_type));

    type = info->comp_override_sel_type;
    switch(info->comp_type)
        {
            case CT_AUDIO :
                    advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].is_set = TRUE;
                    advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].override_language = *language;
                    advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].override_type = type;
                    advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].next_xconn_type = next_xconn_type;
                    if (COMPONENT_OVERRIDE_SELECTION_BY_INDEX == type)
                    {
                        advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].value.index = info->value.index;
                    }
                    else if (COMPONENT_OVERRIDE_SELECTION_BY_TYPE == type)
                    {
                        advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].value.audio_comp_type = info->value.audio_comp_type;
                    }
                    status = OK;
                    break;
            case CT_SUBTITLES :
                    advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].is_set = TRUE;
                    advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].override_language = *language;
                    advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].subtitle_info     = *subtitle_info;
                    advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].next_xconn_type = next_xconn_type;
                    /* Subtitle language "off" should be retained during Live-Pause, Restart Playback
                       & Catchup with Live. So, New variable "retain_subtitle_off" added to cache &
                       retain subtitle language "off" selected in player banner.
                       Initially extra condition (!IsInteractiveSubtitleEnabled()) was added as safe check
                       for Evo projects since disable of CORE flag (IsInteractiveSubtitleEnabled()) done
                       only on IVP projects. Since it is creating regression on blocked usecase
                       where CORE flag gets disabled during PIN popup, we have removed the condition.
                       Note: Subtitle collection will be stopped on making retain_subtitle_off to TRUE.
                    */
                    if (LanguageEquivalent(language, &NO_LANGUAGE))
                    {
                        advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].retain_subtitle_off = TRUE;
                    }
                    else
                    {
                        advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].retain_subtitle_off = FALSE;
                    }

                    status = OK;
                    break;
            default :
                    break;
        }

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"StoreAdvanceOverrideLanguage", "Exit" ));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetAdvanceOverrideLanguageToModule
 *  Description   : This function is called in GetAudioLanguagePid() to set audio module
 *                  with override type and GetSubtitlesPid() to set subtitle module with
 *                  override type before selecting component PID from PMT.
 *
 *  Parameters    : ptr to module
 *
 *  Changes       : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void SetAdvanceOverrideLanguageToModule(MODULE *self)
{
    STATUS    status = NOT_OK;

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAdvanceOverrideLanguageToModule", "Entry" ));

    if( (CT_AUDIO == self->type) && (TRUE == advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].is_set) &&
        (self->pdc->cons.pcc->conn_type == advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].next_xconn_type) )
    {
        status = SetOverrideLanguage(self);
        if(OK == status)
        {
            CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAdvanceOverrideLanguageToModule", "[AUDIO]next xconnection is %d",
                        advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].next_xconnection));

            ClearAdvanceOverrideLanguageInfo(CT_AUDIO, advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].next_xconnection);
        }
    }

    if( (CT_SUBTITLES == self->type) && (TRUE == advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].is_set) &&
        (self->pdc->cons.pcc->conn_type == advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].next_xconn_type) )
    {
        /*CQ:1277469:PIP Enabling multiple decoder based component control*/
        self->extra_module_data.subtitles_data->language_data->override_language = advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].override_language;
        self->extra_module_data.subtitles_data->subtitle_info = advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].subtitle_info;
        /* Cache "retain_subtitle_off" to subtitle module to retain subtitle "off", which was selected in player banner */
        self->extra_module_data.subtitles_data->retain_subtitle_off = advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].retain_subtitle_off;

        CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAdvanceOverrideLanguageToModule", "[SUBTITLE]next xconnection is %d",
                        advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].next_xconnection));

        ClearAdvanceOverrideLanguageInfo(CT_SUBTITLES, advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].next_xconnection);
    }

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetAdvanceOverrideLanguageToModule", "Exit" ));
}

/*******************************************************************************
 *
 *  Function Name : SetOverrideLanguage
 *  Description   : This function is used to set the advance override language
 *                  information of a component to its module
 *
 *  Parameters    : MODULE *self
 *
 *  Changes       : None.
 *
 *  Returns       : OK      : If set to module is successful.
 *                  NOT_OK  : If set to module is unsuccessful.
 *
 ******************************************************************************/
STATUS SetOverrideLanguage(MODULE *self)
{
    STATUS    status = NOT_OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    LANGUAGE_DATA *language_data = NULL;

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetOverrideLanguage", "Entry" ));

    if(CT_AUDIO == self->type)
    {
        language_data = self->extra_module_data.audio_data->language_data;
    }
    else if(CT_SUBTITLES == self->type)
    {
        language_data = self->extra_module_data.subtitles_data->language_data;
    }

    if(language_data != NULL)
    {
        switch (advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].override_type)
        {
            case COMPONENT_OVERRIDE_SELECTION_NONE:
            {
                (void)XCGetLock();
                language_data->override_language = advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].override_language;
                language_data->override_type = COMPONENT_OVERRIDE_SELECTION_NONE;
                (void)XCFreeLock();
                status = OK;
            }
            break;

            case COMPONENT_OVERRIDE_SELECTION_BY_INDEX:
            {
                (void)XCGetLock();
                   language_data->override_language = advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].override_language;
                language_data->override_type = COMPONENT_OVERRIDE_SELECTION_BY_INDEX;
                language_data->value.index = advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].value.index;
                (void)XCFreeLock();
                status = OK;
            }
            break;

            case COMPONENT_OVERRIDE_SELECTION_BY_TYPE:
            {
                (void)XCGetLock();
                language_data->override_language = advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].override_language;
                language_data->override_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
                language_data->value.audio_comp_type = advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].value.audio_comp_type;
                (void)XCFreeLock();
                status = OK;
            }
            break;

            default :
                break;
        }
    }

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetOverrideLanguage", "Exit" ));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ClearAdvanceOverrideLanguageInfo
 *  Description   : This function is used to reset the advance override language
 *                  information of a component.
 *
 *  Parameters    : [IN]comp_type   : component type
 *                  [IN]xconnection  : xconnection
 *
 *  Changes       : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void ClearAdvanceOverrideLanguageInfo(COMPONENT_TYPE comp_type, XCONNECTION xconnection)
{
    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearAdvanceOverrideLanguageInfo", "Entry" ));

    switch(comp_type)
    {
        case CT_AUDIO:
            if( (TRUE == advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].is_set) &&
                (advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].next_xconnection == xconnection) )
            {
                /* Resetting the structure fileds to default */
                CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearAdvanceOverrideLanguageInfo", "Audio overriden will be flushed out" ));
                memset (&advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP],0,sizeof(ADVANCE_OVERRIDE_LANG));
                advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].is_set = FALSE; /* explicitly reseting */
            }
            break;

        case CT_SUBTITLES:
            if( (TRUE == advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].is_set) &&
                (advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].next_xconnection == xconnection) )
            {
                /* Resetting the structure fileds to default */
                CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearAdvanceOverrideLanguageInfo", "Subtitle overriden will be flushed out" ));
                memset (&advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP],0,sizeof(ADVANCE_OVERRIDE_LANG));
                advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].is_set = FALSE; /* explicitly reseting */
            }
            break;

        default:
            break;
    }

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearAdvanceOverrideLanguageInfo", "Exit" ));
}

/*******************************************************************************
 *
 *  Function Name    : SetXconnectionToAdvanceOverrideLanguageInfo
 *  Description      : This function is used to set the xconnection number to
 *                     global advance override language structure.
 *
 *  Parameters       : [IN]xconn   : xconnection Number
 *
 *  Changes          : None.
 *
 *  Returns          : None.
 *
 ******************************************************************************/
void SetXconnectionToAdvanceOverrideLanguageInfo(XCONNECTION xconnection)
{
    XCONNTYPE xconn_type;
    STATUS    xconn_status = NOT_OK;

    xconn_status = XCGetXconnType(xconnection, &xconn_type);

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetXconnectionToAdvanceOverrideLangugaeInfo", "Entry" ));

    if ( (OK == xconn_status) &&
         ( (XCONNTYPE_PLAYBACK == xconn_type) ||
           (XCONNTYPE_LIVE_VIEWING == xconn_type) ||
           (XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE == xconn_type) ||
           (XCONNTYPE_NETWORK_FILE_PLAYBACK == xconn_type)) )
    {
        if( TRUE == advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].is_set )
        {
            CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetXconnectionToAdvanceOverrideLangugaeInfo", "Xconnection was updated to ADVANCE_OVERRIDE_AUDIO_COMP" ));
            advance_override_lang[ADVANCE_OVERRIDE_AUDIO_COMP].next_xconnection = xconnection;
        }
        if( TRUE == advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].is_set )
        {
            CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetXconnectionToAdvanceOverrideLangugaeInfo", "Xconnection was updated to ADVANCE_OVERRIDE_SUBTITLE_COMP" ));
            advance_override_lang[ADVANCE_OVERRIDE_SUBTITLE_COMP].next_xconnection = xconnection;
        }
    }

    CORE_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetXconnectionToAdvanceOverrideLangugaeInfo", "Exit" ));
}

/* ULive01121467 */
#if ((defined (PLAYER_USED))||(defined (ENABLE_ABR_LIVE_STREAMING)))
/*******************************************************************************
 *
 *  Function Name : RestoreDefaultStopMode
 *  Description   : Updates stop mode used when not decoding video ES.
 *
 *  Parameters    : VIDEO_STOP_MODES mode
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void RestoreDefaultStopMode(VIDEO_STOP_MODES mode)
{
    (void)HDISetDefaultStopModeXt(mode);
}
#endif

/*******************************************************************************
 *
 *  Function Name    : update_dsmcc_component_running
 *  Description      :
 *
 *  Parameters       :
 *
 *  Changes          : None.
 *
 *  Returns          : None.
 *
 ******************************************************************************/

void update_dsmcc_component_running(COMPONENT_STATUS comp_status)
{
    CORE_CONNECTION *pcc;
    MODULE *dsmcc_mod = NULL;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    if(OK == XCGetDefaultContextPcc(&pcc))
    {
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"update_dsmcc_component_running", " xconn : 0x%x comp_status : 0x%x",pcc->xconnection,comp_status));
        dec_cons = XCGetDecoderConsumer(pcc);

        dsmcc_mod = dec_cons->modules[CT_DSMCC];

        if (dsmcc_mod->running_status != comp_status)
        {
            if(comp_status == CS_RUNNING)
            {
                DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"update_dsmcc_component_running", " CS_RUNNING"));

                (*dsmcc_mod->method->status->ComponentRunning)(dsmcc_mod);
            }
            else if(comp_status == CS_RUNNING_TIMEOUT)
            {
                DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"update_dsmcc_component_running", " CS_NOT_RUNNING"));

                (*dsmcc_mod->method->status->ComponentNotRunning)(dsmcc_mod);
            }
        }
    }
    else
    {
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"update_dsmcc_component_running", " Unable to get default context pcc"));
    }
}

BOOLEAN IsAudioResourcesReleased(void)
{
#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsAudioResourcesReleased",
        "f_is_audio_resource_released:%d",f_is_audio_resource_released));
    return f_is_audio_resource_released;
#else
    return FALSE;
#endif /* ENABLE_AUDIO_RESOURCES_RELEASE */
}

/*******************************************************************************
 *
 *  Function Name    : ActionAudioResourceRelease
 *  Description      : Frees the audio resources: For the currently run xconn it
 *                     will stop the audio decoding, disable clock sync and then
 *                     release the audio resources
 *                     This is used for single audio decoder approach.
 *                     Not stopping audio decoder for XCONNTYPE_NETWORK_FILE_PLAYBACK.
 *
 *  Parameters       : none
 *
 *  Changes          : audio decoding stopped, clock sync disabled, audio resources
 *                     freed
 *
 *  Returns          : STATUS : OK: audio resources released
 *                              NOT_OK : error in executing operation
 *
 ******************************************************************************/
STATUS ActionAudioResourceRelease(void)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;
    XCONNECTION xconn = XCONNECTION_INVALID;
    DEVICE_NO decoder;
    HDI_STATUS hdi_status = OK;
    CONTEXT *pContext = NULL;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info = {0};
    DIGITAL_AUDIO_PORT_INFO audio_spdif_info = {0};

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceRelease",
            "f_is_audio_resource_released=%d", f_is_audio_resource_released));

    /* release devices only if resources not released */
    if ((f_is_audio_resource_released == FALSE) && (IsAllMediaDevicesClosed() == FALSE))
    {
        /*1. Get context associated with Audio decoder */
        xconn = XCGetAudioDecoderXconnection();
        if(xconn != XCONNECTION_INVALID)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceRelease",
                    "xconn=%d",xconn));
            CONTEXT_GetContextByXconnection(xconn,&pContext);
            if (pContext != NULL)
            {
                CORE_CONNECTION *pcc;
                if(OK == (status = XCGetCoreConnection(xconn, &pcc)))
                {
                    /**
                     * Not stopping audio decoder for XCONNTYPE_PLAYBACK.
                     * During PVR/RB playback, seeing a jump in the position upon invoking Alexa. Also, seeing the AV freeze near EOF.
                     * Playback will be paused from UI before releasing the audio resource.
                     * Also, audio resource will be acquired first before resuming the playback.
                     */
                    /**
                     * Not stopping audio decoder for XCONNTYPE_NETWORK_FILE_PLAYBACK.
                     * Seeing AV freeze issue during Alexa flash briefing usecase.
                     * Disabling and Enabling Audio component leads flushing of audio/video buffer.
                     * After audio component disabled and enabled back, MediaStreamer requesting
                     * set position to the last paused position. Blink browser currenly doesn't
                     * support streaming from previous position. So we had avoided disabling and
                     * enabling of audio decoder during release and reaquire.
                     */
                    if (!(pcc->conn_type == XCONNTYPE_PLAYBACK || pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK))
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceRelease",
                                "disable audio, xconn=%d",xconn));
                        /*2. Stop Audio decoding and update CA*/
                        DisableComponent(pContext,CT_AUDIO);
                    }

                    if (FALSE == f_is_audio_output_changed_due_to_release_audio_request)
                    {
                        GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);
                        GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_spdif_info);
                        if ((audio_hdmi_info.source_result.audio_result == UNDECODED_AC3) ||
                            (audio_hdmi_info.source_result.audio_result == TRANSCODED_AC3) ||
                            (audio_spdif_info.source_result.audio_result == UNDECODED_AC3) ||
                            (audio_spdif_info.source_result.audio_result == TRANSCODED_AC3))
                        {
                            if((audio_hdmi_info.source_result.audio_result == UNDECODED_AC3) ||
                               (audio_hdmi_info.source_result.audio_result == TRANSCODED_AC3))
                            {
                                status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT)HDMI_OUTPUT,DECODED_PCM);
                            }
                            if ((audio_spdif_info.source_result.audio_result == UNDECODED_AC3) ||
                                (audio_spdif_info.source_result.audio_result == TRANSCODED_AC3))
                            {
                                status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT)IEC958_OUTPUT,DECODED_PCM);
                            }
                            f_is_audio_output_changed_due_to_release_audio_request = TRUE;
                        }
                    }
                    /*3. Release all the Audio resources*/
                    hdi_status = HDIReleaseAudioResources(pContext->xconn);
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceRelease",
                        "After HDIReleaseAudioResources, hdi_status=%d",hdi_status));
                    f_is_audio_resource_released = TRUE;
                }
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceRelease",
                    "get context for this xconn, failed!!"));
                status = NOT_OK;
            }
        }
        else
        {
            if (FALSE == f_is_audio_output_changed_due_to_release_audio_request)
            {
                GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);
                GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_spdif_info);
                if ((audio_hdmi_info.source_result.audio_result == UNDECODED_AC3) ||
                    (audio_hdmi_info.source_result.audio_result == TRANSCODED_AC3) ||
                    (audio_spdif_info.source_result.audio_result == UNDECODED_AC3) ||
                    (audio_spdif_info.source_result.audio_result == TRANSCODED_AC3))
                {
                    if ((audio_hdmi_info.source_result.audio_result == UNDECODED_AC3) ||
                        (audio_hdmi_info.source_result.audio_result == TRANSCODED_AC3))
                    {
                        status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT)HDMI_OUTPUT,DECODED_PCM);
                    }
                    if ((audio_spdif_info.source_result.audio_result == UNDECODED_AC3) ||
                        (audio_spdif_info.source_result.audio_result == TRANSCODED_AC3))
                    {
                        status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT)IEC958_OUTPUT,DECODED_PCM);
                    }
                    f_is_audio_output_changed_due_to_release_audio_request = TRUE;
                }
            }
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceRelease","no decoder xconn but release audio resources alone"));
            hdi_status = HDIReleaseAudioResources(XCONNECTION_INVALID);
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceRelease",
                "After HDIReleaseAudioResources, hdi_status=%d",hdi_status));
            f_is_audio_resource_released = TRUE;
            status = OK;
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceRelease", "decoder was already released"));
        status = OK;
    }

    if (hdi_status != OK)
    {
        status = NOT_OK;
    }
#endif
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceRelease","Exit status=%d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name    : ActionAudioResourceReacquire
 *  Description      : Reacquires the audio resources: For the currently run xconn
 *                     if the audio resources has been freed, it will re-acquire
 *                     the audio resources, re-enable clock sync and then
 *                     start audio decoding
 *
 *  Parameters       : none
 *
 *  Changes          : audio resources reacquired, clock sync enabled, audio decoding
 *                     commence
 *
 *  Returns          : STATUS : OK: audio resources reacquired
 *                              NOT_OK : error in executing operation
 *
 ******************************************************************************/

STATUS ActionAudioResourceReacquire(void)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;
    XCONNECTION xconn = XCONNECTION_INVALID;
    DEVICE_NO decoder;
    HDI_STATUS hdi_status = OK;
    CONTEXT *pContext = NULL;
    DIGITAL_AUDIO_PORT_INFO audio_hdmi_info = {0};
    DIGITAL_AUDIO_PORT_INFO audio_spdif_info = {0};

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceReacquire",
            "f_is_audio_resource_released=%d", f_is_audio_resource_released));

    /* reacquire only if resources has been released */
    if ((f_is_audio_resource_released == TRUE) && (IsAllMediaDevicesClosed() == FALSE))
    {
        /*1. Get context associated with Audio decoder */
        xconn = XCGetAudioDecoderXconnection();
        if (xconn != XCONNECTION_INVALID)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceReacquire",
                    "xconn=%d",xconn));
            CONTEXT_GetContextByXconnection(xconn,&pContext);
            if (pContext != NULL)
            {
                if (TRUE == f_is_audio_output_changed_due_to_release_audio_request)
                {
                    GetAudioPortInfo(DIGITAL_AUDIO_HDMI_OUTPUT,&audio_hdmi_info);
                    GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_spdif_info);
                    if ((audio_hdmi_info.source_result.audio_result == UNDECODED_AC3) ||
                        (audio_hdmi_info.source_result.audio_result == TRANSCODED_AC3) ||
                        (audio_spdif_info.source_result.audio_result == UNDECODED_AC3) ||
                        (audio_spdif_info.source_result.audio_result == TRANSCODED_AC3))
                    {
                        if ((audio_hdmi_info.source_result.audio_result == UNDECODED_AC3) ||
                            (audio_hdmi_info.source_result.audio_result == TRANSCODED_AC3))
                        {
                            status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT)HDMI_OUTPUT,audio_hdmi_info.source_result.audio_result);
                        }
                        if ((audio_spdif_info.source_result.audio_result == UNDECODED_AC3) ||
                            (audio_spdif_info.source_result.audio_result == TRANSCODED_AC3))
                        {
                            status = HDISetDigitalAudioSourceXt((DEVICE_NO)0,(DIGITAL_AUDIO_OUTPUT)IEC958_OUTPUT,audio_spdif_info.source_result.audio_result);
                        }
                    }
                }
                f_is_audio_output_changed_due_to_release_audio_request = FALSE;
                /*1. Reaquire Audio resources anyway since it had been released, regardless of current xconn type*/
                hdi_status = HDIReaquireAudioResources();
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceReacquire",
                    "After HDIReaquireAudioResources, hdi_status=%d",hdi_status));

                if ((XCGetXconnType(xconn, &xconn_type) == OK) && xconn_type != XCONNTYPE_PLAYBACK && xconn_type != XCONNTYPE_NETWORK_FILE_PLAYBACK)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceReacquire",
                            "enable audio, xconn=%d",xconn));
                    /*2. start Audio decoding, update ca */
                    EnableComponent(pContext,CT_AUDIO);
                }
                f_is_audio_resource_released = FALSE;
                status= OK;
            }
            else
            {
                /* Audio enable is not handled for this xconn, just return ok*/
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceReacquire",
                    "invalid context!!"));
                    status = NOT_OK;
            }
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceReacquire",
                "Error in getting xconn type but reacquire audio resource"));
            hdi_status = HDIReaquireAudioResources();
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceReacquire",
                "After HDIReaquireAudioResources, hdi_status=%d",hdi_status));
            f_is_audio_resource_released = FALSE;
            f_is_audio_output_changed_due_to_release_audio_request = FALSE;
            status = OK;
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceReacquire",
            "Audio resources not released so returning OK"));
        status = OK;
    }

    if (hdi_status != OK)
    {
        status= NOT_OK;
    }
    CONTEXT_HandlePendingSwap();
#endif
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAudioResourceReacquire","Exit status=%d", status));

    return status;
}

/*CQ 1288043:Context implementation in CORE for Picture in Picture*/
/*******************************************************************************
 *  Function Name : DisableComponent
 *  Description   : Disables the component based on the type
 *  Parameters    : IN context
 *                    IN comp_type
 *  Returns       : NONE
 *
 ******************************************************************************/
void DisableComponent(CONTEXT *context, COMPONENT_TYPE comp_type)
{
    CORE_CONNECTION *pcc = NULL;
    MODULE **cons_modules = NULL;
    COMPONENT_TYPE mod_num = CT_END;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    if (XCGetCoreConnection(context->xconn, &pcc) == OK)
    {
        if (pcc->state > XC_ESTABLISHED)
        {
            dec_cons    = XCGetDecoderConsumer(pcc);
            cons_modules = dec_cons->modules;

            for (mod_num = CT_VIDEO; (mod_num < CT_END); mod_num++)
            {
                if((cons_modules[mod_num]->type == comp_type) &&
                (ComponentState(cons_modules[mod_num]) != CS_NOT_RUNNING))
                {
                    cons_modules[mod_num]->method->Disable(cons_modules[mod_num]);
                    /* notify Verifier of ES through CASM */
                    UpdateCaSystem(context->xconn);
                    break;
                }
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : EnableComponent
 *  Description   : Enables the component based on the type
 *  Parameters    : IN context
 *                    IN comp_type
 *  Returns       : NONE
 *
 ******************************************************************************/
void EnableComponent(CONTEXT *context, COMPONENT_TYPE comp_type)
{
    CORE_CONNECTION *pcc = NULL;
    MODULE **cons_modules = NULL;
    COMPONENT_TYPE mod_num = CT_END;
    USHORT service_id = 0;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    if (XCGetCoreConnection(context->xconn, &pcc) == OK)
    {
        if (pcc->state > XC_ESTABLISHED)
        {
            dec_cons = XCGetDecoderConsumer(pcc);
            cons_modules = dec_cons->modules;
            (void)GetCurrentServiceId(pcc, &service_id);

            for (mod_num = CT_VIDEO; (mod_num < CT_END); mod_num++)
            {
                /* Update the module pid to verfier.*/
                if(cons_modules[mod_num]->type == comp_type)
                {
                    cons_modules[mod_num]->method->update->Pids(cons_modules[mod_num], service_id);
                    /* notify Verifier of ES through CASM */
                    UpdateCaSystem(context->xconn);
                    break;
                }
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : IsPidValidDefault
 *  Description   : Default implementation of interface IsPidValid():
 *                   Just return TRUE since no need to check for given module.
 *  Parameters    : IN self: module
 *  Returns       : BOOLEAN: TRUE means current module has valid element stream
 *                            pid.
 *
 ******************************************************************************/
BOOLEAN IsPidValidDefault( MODULE *self )
{
    return (TRUE);
}

/*******************************************************************************
 *  Function Name : IsPidValidModule
 *  Description   : Implementation of interface IsPidValid() for
 *                   VIDEO, DSMCC, SUBTITLE, TELETEXT, etc modules:
 *                   Check if self->current_es_pid equals to NOT_PRESENT
 *  Parameters    : IN self: module
 *  Returns       : BOOLEAN: TRUE means current module has valid element stream
 *                            pid.
 *                           FALSE means current module does not have valid
 *                            element stream pid.
 *
 ******************************************************************************/
BOOLEAN IsPidValidModule( MODULE *self )
{
    BOOLEAN result = FALSE;

    if ( self != NULL )
    {
        if ( self->current_es_pid != NOT_PRESENT )
        {
            result = TRUE;
        }
    }

    return ( result );
}

/*******************************************************************************
 *
 *  Function Name   : IsPidAlreadyUsed
 *  Description     : This function is used to check if any module is using pid
 *                    which needs to be assigned to some other module after PMT
 *                    update.
 *
 *  Parameters      : es_pid [IN] - Pid to be compared with modules pids
 *                    *p_module_num [IN & OUT] - Module index from where comparison
 *                                is required. If new_pid is already used by some
 *                                module then this will indicate that module index.
 *                    *pdc [IN] - Information of decoder consumer.
 *
 *  Changes         : CQ1278956
 *  Returns         : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN IsPidAlreadyUsed(USHORT es_pid, COMPONENT_TYPE *p_module_num, XC_DECODER_CONSUMER *pdc)
{
    COMPONENT_TYPE mod_num = CT_END;
    MODULE **cons_modules;
    BOOLEAN pid_already_avail = FALSE;

    cons_modules = pdc->modules;

    if(NULL != p_module_num)
    {
        for (mod_num = *p_module_num; mod_num < CT_END; mod_num++)
        {
            if(((cons_modules[mod_num]->current_es_pid != NOT_PRESENT) && (es_pid == cons_modules[mod_num]->current_es_pid)) ||
               ((cons_modules[mod_num]->type == CT_AUDIO) &&
                (cons_modules[mod_num]->extra_module_data.audio_data->ac3_pid != NOT_PRESENT) &&
                (cons_modules[mod_num]->extra_module_data.audio_data->ac3_pid == es_pid)))
            {
                pid_already_avail = TRUE;
                *p_module_num = mod_num;
                break;
            }
        }
    }

    return(pid_already_avail);
}

/*******************************************************************************
 *
 *  Function Name : CheckAndClearMatchingESPidModules
 *  Description   : This function will be used for Checking and clearing pid from
 *                  demux if new pid of some module is same as current pid of some
 *                  other module.
 *
 *  Parameters    : USHORT module_num, USHORT matching_es_pid, BOOLEAN is_pcr_pid,
                    XC_DECODER_CONSUMER *pdc
 *  Changes       : CQ1278956
 *  Returns       : none
 *
 ******************************************************************************/
static void CheckAndClearMatchingESPidModules(COMPONENT_TYPE module_num, USHORT matching_es_pid,
                                            BOOLEAN is_pcr_pid, XC_DECODER_CONSUMER *pdc)
{
    MODULE **cons_modules = NULL;

    cons_modules = pdc->modules;

    do
    {
        /* Video and Subtitles (incase of Closed captions) or Subtitles and Teletext module(in case of
           VBI teletext and STB Teletext or teletext subtitles) shares same pid. All modules
           which uses same pid should also be stopped in this case. Clearing of subtitle pid is not possible
           as it is pes filter and not set using HDISetConsumerPidXt() */
        if(TRUE == IsPidAlreadyUsed(matching_es_pid, &module_num, pdc))
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckAndClearMatchingESPidModules",
                                                "module_num 0x%x es pid 0x%x is_pcr_pid 0x%x",
                                                module_num, matching_es_pid, is_pcr_pid));

            /* PCR pid can be same as video/audio pid. If new pcr pid is used by some module other
               than audio or video then module pid should be cleared before setting new PCR pid. */
            if((TRUE == is_pcr_pid) &&
               ((CT_VIDEO == module_num) || (CT_AUDIO == module_num)))
            {
                /* Set module number to maximum for breaking the loop */
                module_num = CT_END;
            }
            else
            {
                StopModule(cons_modules[module_num]);
                (void)ClearComponentPids(cons_modules[module_num]);

                (void)XCGetLock();
                cons_modules[module_num]->current_es_pid = NOT_PRESENT;
                (void)XCFreeLock();

                if((cons_modules[module_num]->type == CT_AUDIO) &&
                   (cons_modules[module_num]->extra_module_data.audio_data->ac3_pid != NOT_PRESENT))
                {
                    (void)XCGetLock();
                    cons_modules[module_num]->extra_module_data.audio_data->ac3_pid = NOT_PRESENT;
                    cons_modules[module_num]->extra_module_data.audio_data->ac3_type = NO_AUDIO;
                    (void)XCFreeLock();
                }
                module_num = (COMPONENT_TYPE)((ULONG)module_num + 1);
            }
        }
        else
        {
            /* Set module number to maximum for breaking the loop */
            module_num = CT_END;
        }
    }while(module_num < CT_END);
}

#ifdef FEATURE_DAI_SDK_SWTSP
/*******************************************************************************
 *
 *  Function Name : CORE_CaSwtspConfigureCAPid
 *  Description   : Configure the CA descriptor pid
 *
 *  Parameters    : TAG connection, USHORT ca_pid
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_CaSwtspConfigureCAPid (TAG connection, USHORT ca_pid, USHORT ca_pid_type)
{
    CORE_CONNECTION               *pcc = NULL;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    uint32_t pid_type = 0;
#endif

    if (XCGetCoreConnection(connection, &pcc) == OK)
    {
        if (NULL != pcc)
        {
            /* EMM pid update can happen any of time. so need to store it. but set it to remux in case of live viewing. */
            if (SWTSP_CA_PID_TYPE_EMM == ca_pid_type)
            {
#ifdef ENABLE_DAI_SDK_SESSION
                    (void)XCONN_GetDAISessionCallback(&callback);

                    data.xconn = connection;
                    data.es_pid = ca_pid;
                    data.comp_type = CA_PID_TYPE_EMM;
                    callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT, data);
#endif
            }
            else if (XCIsLiveSubstitutionAvailable(connection))
            {
                if (SWTSP_CA_PID_TYPE_AUDIO_ECM == ca_pid_type)
                {
                    pid_type = CA_PID_TYPE_AUDIO_ECM;
                    f_swtsp_ca_config.current_aud_ecm_pid = ca_pid;
                }
                else if (SWTSP_CA_PID_TYPE_VIDEO_ECM == ca_pid_type)
                {
                    pid_type = CA_PID_TYPE_VIDEO_ECM;
                    f_swtsp_ca_config.current_vid_ecm_pid = ca_pid;
                }

                if (((ca_pid != f_swtsp_ca_config.current_aud_ecm_pid) &&
                   (ca_pid != f_swtsp_ca_config.current_vid_ecm_pid)) ||
                   (f_swtsp_ca_config.current_vid_ecm_pid != f_swtsp_ca_config.current_aud_ecm_pid))
                {
#ifdef ENABLE_DAI_SDK_SESSION
                    (void)XCONN_GetDAISessionCallback(&callback);
                    data.xconn = connection;
                    data.es_pid = ca_pid;
                    data.comp_type = pid_type;
                    callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT, data);
#endif
                }
            }
        }
    }
}
#endif /* FEATURE_DAI_SDK_SWTSP */

#ifdef FEATURE_DAI_SDK
STATUS DAIControlCASystem (XCONNECTION xconnection, BOOLEAN to_enable)
{
    if (TRUE == to_enable)
    {
        UpdateCaSystem (xconnection);
    }
    else
    {
        DisableCaSystem (xconnection);
    }

    return OK;
}
#endif /* FEATURE_DAI_SDK */

#ifdef ENABLE_MEDIA_GATEWAY
/*******************************************************************************
 *
 *  Function Name : GetUserPrefTranscodeAudioLang
 *  Description   : This function will be used for get the user preferred audio languages for transcoding.
 *  Parameters    : XCONNECTION xconnection, LANG_PREF preference, ISO639 *langauge
 *  Changes       : CQ1278956
 *  Returns       : OK      - If successfully get audio languages
 *                  NOT_OK  - If failed to get audio languages
 *
 ******************************************************************************/
static STATUS GetUserPrefTranscodeLang( XCONNECTION xconnection, UBYTE comp_type, LANG_PREF preference, ISO639 *langauge)
{
    STATUS status = NOT_OK;
    XCONN_EXT_INFO xconn_ext_info;
    XTVSTREAM_INFO  stream_info_array = {0};
    CONTEXT *pcontext = NULL;

    if (OK == CONTEXT_GetContextByXconnection(xconnection, &pcontext))
    {
         XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "GetUserPrefTranscodeLang",
                           "preference %d xconnection %d context %d , comp_type %d",
                           preference,
                           xconnection,
                           pcontext->context_id, comp_type));

        memset(&xconn_ext_info, 0, sizeof(xconn_ext_info));
        xconn_ext_info.INFO.transcode.trans_info_mask = (XULONG)(TRANSCODE_INFO_TYPE_STREAM_INFO);
        if (comp_type == CT_AUDIO)
        {
            xconn_ext_info.INFO.transcode.cur_transcode_stream_info.audio_stream_info_array = &stream_info_array;
        }
        else if (comp_type == CT_SUBTITLES)
        {
            xconn_ext_info.INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array = &stream_info_array;
        }

        status = X48_GetXconnExtendedInfo(xconnection,
                                           TRANSCODE_EXT_INFO,
                                           &xconn_ext_info);

        if (status == OK)
        {
            switch(preference)
            {
                case PREF1_LANG:
                case PREF2_LANG:
                case PREF3_LANG:
                    memcpy(langauge, stream_info_array.lang, sizeof(ISO639));
                break;

                case OVERRIDE_LANG:
                case DEFAULT_LANG:
                default:
                    status = NOT_OK;
                break;
            }
        }
    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "GetUserPrefTranscodeLang",
                                    "After selection exit status [%d]"
                                    "lan =>[%c][%c][%c]",
                                     status, langauge->lang[0],
                                     langauge->lang[1],
                                     langauge->lang[2]));

    return status;
}

#endif

/*******************************************************************************
 *
 *  Function Name : MatchDolbyAudio
 *  Description   : This function will be used to check the given audio type
 *                  is supported dolby format or not
 *  Parameters    : AUDIO_COMPONENT_TYPE type
 *  Returns       : TRUE      - If dobly audio is supported
 *                  FALSE  - If dobly audio is not supported
 *
 ******************************************************************************/

static BOOLEAN MatchDolbyAudio(AUDIO_COMPONENT_TYPE type)
{
    EDID_SAD sad = {0};
    BOOLEAN is_match = FALSE;

#ifdef HDTV
   if(IsAutoEdidModeEnabled() == TRUE)
   {
       if(OK != HDTVGetAudioSupport (EDID_AUDIO_AC3_PLUS, &sad))
       {
/* When audio output preference mode is auto and connected device supports
only DD not DD+ then DD+ audio type is not considered as supported dolby audio*/
         if(OK == HDTVGetAudioSupport (EDID_AUDIO_AC3, &sad))
            {
               if(type == AC3_AUDIO)
               {
                   is_match = TRUE;
               }
            }
       }
       else
       {
           if((type == AC3_AUDIO ) || ( type == AC3_PLUS_AUDIO ))
           {
               is_match = TRUE;
           }
       }
   }
   else
#endif /* HDTV */
   {
       if((type == AC3_AUDIO ) || ( type == AC3_PLUS_AUDIO ))
       {
           is_match = TRUE;
       }
   }
   return is_match;
}

#ifdef ENABLE_USBCAM_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ActionNotifyUnknownCAS
 *  Description   : Informs about the 3rd party service for USB CAM
 *
 *  Parameters    : Payload
 *  Changes       :
 *  Returns       : Status
 *
 ******************************************************************************/
STATUS ActionNotifyUnknownCAS(void *payload)
{
    STATUS status;
    SVM_PL_NOTIFY_UNKNOWN_CAS *notify_event = payload;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNotifyUnknownCAS","Invoking X48_CONN_Notify_Running with XCONN_RUN_RESULT_WARN_UNKNOWN_CAS"));
    status = X48_CONN_Notify_Running(notify_event->xconnection,XCONN_RUN_RESULT_WARN_UNKNOWN_CAS);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CORE_SetUnknownCAS
 *  Description   : Set the 3rd party service for USB CAM
 *
 *  Parameters    : connection
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_SetUnknownCAS(ULONG connection)
{
    SVM_PL_NOTIFY_UNKNOWN_CAS   pld_unknown_ca;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetUnknownCAS", "connection:%d",connection));
    pld_unknown_ca.xconnection = connection;
    (void)OSQEasyPost (&pld_unknown_ca, sizeof(pld_unknown_ca), SVM_EV_QUEUE,
        SVM_TASK, SVM_TASK, SVM_EV_USB_CAM_UNKNOWN_CAS);
}

#endif /*ENABLE_USBCAM_SUPPORT*/


