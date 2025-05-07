/*****************************************************************************
*  Copyright (c) 1995  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  Service Monitor
*  File Name           :  svmcmpnt.h
*  Author              :  John Wood
*  Originated          :  09/12/96 15:55:08
*
*  Description         : Component state machine functions and data
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   EDWARDSL  $$Date:   Oct 07 2003 10:07:56  $
*
******************************************************************************/


#ifndef SVMCMPNT_HEADER
#define SVMCMPNT_HEADER

#define NULL_TIMER  255 /* Just a way of indicating that the timer is not set */

#define ONE_SECOND    100                  /* moved from system.h */
#define MS_IN_ONE_SECOND	(1000)
#define TIMER_MS_TICKS 		(20)

#define VIDEO_RUNNING_MAX_WAIT          ((3 * MS_IN_ONE_SECOND)/TIMER_MS_TICKS) /*(3 * ONE_SECOND)*/
#define AUDIO_RUNNING_MAX_WAIT          ((1 * MS_IN_ONE_SECOND)/TIMER_MS_TICKS) /*(1 * ONE_SECOND)*/
#define LOW_SPEED_RUNNING_MAX_WAIT      ((5 * MS_IN_ONE_SECOND)/TIMER_MS_TICKS) /*(5 * ONE_SECOND)*/
#define SUBTITLES_RUNNING_MAX_WAIT      ((2 * MS_IN_ONE_SECOND)/TIMER_MS_TICKS)/*(2*ONE_SECOND) *//* unused */
#define TELETEXT_RUNNING_MAX_WAIT		((10 * MS_IN_ONE_SECOND)/TIMER_MS_TICKS)/*(10*ONE_SECOND) *//* unused */
#define DSMCC_RUNNING_MAX_WAIT          ((10 * MS_IN_ONE_SECOND)/TIMER_MS_TICKS)/*(10*ONE_SECOND)*/
/*#define CC_RUNNING_MAX_WAIT             (1*ONE_SECOND)*/  /* 1 second */

/* #define used in svmaudio.c and svmsub.c */
#define NULL_LANGUAGE   {0, 0, 0}

/* A Generic object class to be used for each elementary stream */
typedef union extra_module_data
{
    void *extra_module_data;
    struct VideoData *video_data;
    struct AudioData *audio_data;
    struct LSDData *lsd_data;
    struct SubtitlesData *subtitles_data;
#ifdef ENABLE_STB_TTXT_SUPPORT
    struct TeletextData *teletext_data;
#endif /*ENABLE_STB_TTXT_SUPPORT*/
    /*struct DSMCCData *dsmcc_data;*/
#ifdef CLOSED_CAPTIONS_USED
    struct ClosedCaptionData *cc_data;
#endif
} EXTRA_MODULE_DATA;

typedef struct LanguageData
{
    ISO639 current_language;
    LANG_PREF current_preference;
    SUBTITLE_INFO current_subtitle_info;
    ISO639 override_language;
    COMPONENT_OVERRIDE_SELECTION_TYPE override_type;
    OVERRIDE_SELECTION_VALUE value;
}LANGUAGE_DATA;

typedef struct module
{
    COMPONENT_TYPE      type;
    UBYTE               stream_type;
    UBYTE               component_tag;
    UBYTE               api_component_enabled;
    ULONG               timer_id;
    USHORT              current_es_pid;
    COMPONENT_STATUS    running_status;
    USHORT              waiting_running_timeout;
    struct decoder_consumer     *pdc;
    struct ModuleMethods        *method;
    EXTRA_MODULE_DATA           extra_module_data;
} MODULE;

typedef MODULE *MODULE_SET[CT_END];

/*CQ 966971: Hot plugin support for  ESATA device*/
/*making the enum generic for any device*/
typedef enum tagHdiPnPDeviceEvent
{
    DEVICE_EVENT_PLUGGED,
    DEVICE_EVENT_UNPLUGGED
}HDI_PNP_DEVICE_EVENT;

struct ModuleMethods
{
    void (*Disable)(MODULE *self);
    struct UpdateMethods *update;
    struct ComponentControl *control;
    struct DecodeStatus *status;
};

struct UpdateMethods
{
    void (*Pids)(MODULE *self, USHORT service_id);
    struct UpdatePidMethods
    {
        void (*GetDefault)(MODULE *self, USHORT service_id, USHORT *new_es_pid);
        void (*Get)(MODULE *self, USHORT service_id, USHORT *new_es_pid);
    } pids;
};

struct ComponentControl
{
    HDI_STATUS (*SetDemuxPid)(MODULE *self);
    HDI_STATUS (*StartDecoding)(MODULE *self);
    HDI_STATUS (*StopDecoding)(MODULE *self);
    BOOLEAN    (*IsPidValid)(MODULE *self);
};


struct DecodeStatus
{
    void (*ComponentRunning)(MODULE *self);
    void (*ComponentNotRunning)(MODULE *self);
};

/* CQ 1261808 */
/* Subtitle Display state's */
typedef enum
{
    SDF_DISABLED,
    SDF_ENABLED,
    SDF_PAUSED
}SDF_STATE;

/* the following struct definition will in future reside in svmsub.h */
struct SubtitlesData
{
    EXTRA_SUBTITLES_STREAM_DATA page_info;
    BOOLEAN display_subtitles;
    SDF_STATE sdf_state;
    USHORT logo_id;
    LANGUAGE_DATA *language_data;
    SUBTITLE_TYPE_PREF sub_type_pref;
    SUBTITLE_INFO subtitle_info;
    BOOLEAN retain_subtitle_off;
};

#ifdef ENABLE_STB_TTXT_SUPPORT
struct TeletextData
{
    TAG osd_tag;
    BOOLEAN sdf_enabled;
};
#endif /*ENABLE_STB_TTXT_SUPPORT*/

struct VideoData
{
	VIDEO_CONFIG current_video_config;
};

struct AudioData
{
	USHORT ac3_pid;
    AUDIO_COMPONENT_TYPE ac3_type;
	LANGUAGE_DATA *language_data;
};

struct LSDData
{
    BOOLEAN enabled;
};

void UpdateCaSystem(XCONNECTION xconnection);
BOOLEAN IsClearPidSupported(DEVICE_NO device_no);
#ifdef HOME_NETWORK_SCAN
void ResetNullConsumerDescriptorKeepTag(void);
#endif


#endif


