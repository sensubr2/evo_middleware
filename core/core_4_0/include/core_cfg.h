/*****************************************************************************
*  Copyright (c) 1996-99  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : NDS Core  3.1
*  Task/Module Name    : System
*  File Name           : core_cfg.h
*  Author              : Martin Finn
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:18  $
*
******************************************************************************/
#ifndef _CORE_CFG_H_
#define _CORE_CFG_H_

typedef enum
{
    SELECT_LNB_A,
    SELECT_LNB_B,
    SELECT_LNB_C,
    SELECT_LNB_D,
    SELECT_LNB_NONE
} SELECT_LNB_AB;

#define CA_HOLE_SKIP_LEN        (150)   /* Num of seconds to skip when CA hole encountered */

/* Transperancy for teletext subtitle background.
** Valid rage 0-255 and Default is 128 ie., 50% */
#define TXT_SUB_BG_TRANSPARENCY    (128)
/* Transperancy for teletext magazine background.
** Valid rage 0-255 and Default is 255 ie., 100%(opaque) */
#define DEFAULT_TELETEXT_TRANSPARENCY_LEVEL (255)
/* Default value for the DVB_TEXT_PREFIX config param */
#define DVB_TEXT_PREFIX_DEFAULT  (0XFFFF)
#define MAX_NO_OF_SR  (0x02)

typedef struct third_party_network_param
{
    BOOLEAN            third_party_network_id_set;
    USHORT             third_party_network_id;
}THIRD_PARTY_NETWORK_INFO;

typedef struct vod_network_param
{
    BOOLEAN vod_network_id_set;
    USHORT  vod_network_id;
}VOD_NETWORK_INFO;

typedef struct
{
    ULONG              acquire_tdt;
    ULONG              acquire_tot;
    ULONG              ams_enabled;
    ULONG              enable_interactive_apps_subtitles;
    ULONG              hi_prio_fprint_enabled;
    SELECT_LNB_AB      lnb_selected;
    BOOLEAN            interactiveapp_running;
    ULONG              oui_for_ssu;
    BOOLEAN            ssu_signaling_bat;
    ULONG              ca_hole_skip_length;
    /* for unified engine the structure variable added */
    USHORT             allow_4_3_video_on_16_9_device;
    USHORT             volume_bouquet;
    BOOLEAN            no_si_acquire_for_other_network;
    BOOLEAN            enable_multiple_go_for_subtitles;
    BOOLEAN            card_required_for_cam;
    TAG                oob_cfg_param;
    AUDIO_PREFERENCE   audio_preference;
    BOOLEAN            teletext_subtitle_enabled;
    BOOLEAN            dvb_subtitle_enabled;
    BOOLEAN            ttml_subtitle_enabled;
    BOOLEAN            third_party_interactive;
    UBYTE              txt_subtitle_bg_transparency; /* Default is 128 ie., 50% */
    UBYTE              teletext_transparency_level; /* STB teletext transparency level */
    BOOLEAN            enable_hd_support;
    BOOLEAN            fec_auto_mode_flag; /* Application preference to indicate the FEC to be used */
    ULONG              software_download_delay_time;
    BOOLEAN            user_confirm_immediate_download;
    SAT_GENERIC_TUNING_MODE set_satellite_generic_tuning; /* RAYSAT_TUNING_SUPPORT */
    BOOLEAN            user_confirm_download; /* User confirmation for forced/normal update */
    THIRD_PARTY_NETWORK_INFO third_party_ntw_info;
    USHORT             prefix_for_dvb_text; /* DVB prefix value to be inserted into the DVB Text Strings default 0xFF*/
    BOOLEAN            ignore_nds_private_data_specifier;
    BOOLEAN            unsubscribe_eit_sched_notifications; /* Refrain from posting EV_NEW_EIT_SCH_SUB_TABLE if set to TRUE */
    /* To apply aspect ratio and display format in pig window , For example if display format is
    set as pillar box, the pillar box should apply in quarter screen also */
    BOOLEAN            keep_display_format_in_downscaled_video;
    BOOLEAN            full_screen_osd_state;
    EITPF_SCHEDULING_MODE      eit_pf_scheduling_mode;
    VOD_NETWORK_INFO   vod_ntw_info; /* CQ859305: network-id assigned for VOD services. Core doesn't use this for SI monitoring */
    TAG                display_cfg_pref; /* Client display preference for Subtiles  */
    BOOLEAN            disable_subtitles_in_default_lang; /* Flag for disabling display of subtitles in default language */
    BOOLEAN            enable_cc_vbi; /*  Enable CC 608 VBI Reinsertion */
    UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_MASK unsubscribe_table_acq_notification_mask; /* CQ1278957 */
    BOOLEAN            tuner_loop_through_status;/* To know the tuner loop through connection in CORE */
    UBYTE              max_SR; /* Get the maximum possible no of simultanuous recording count */
    BOOLEAN            third_party_purchase_bit_status;/* To know the purchase for third party bit status 1. purchase for 3rd party bit state */
    BOOLEAN            enable_auto_audio_mode;/* Enable auto EDID support for audio*/
    BOOLEAN            enable_auto_video_mode;/* Enable auto EDID support for video*/
    USHORT             sub_bouquet_id;/* Default is  ZERO */
    ONSCREEN_APP_TYPE  currently_running_app_type; /* Default is EPG */
}CORE_CONFIG_PARAMS;

typedef enum _volume_adjust
{
    VOL_ADJ_DISABLE,
    VOL_ADJ_ENABLE
} VOLUME_ADJUST;

extern CORE_CONFIG_PARAMS core_config_params;
extern STATUS EnableCoreBouquet(USHORT bouquet_id);
extern void ConfigureAudioModule(VOLUME_ADJUST mode);
extern STATUS DisableCoreBouquet(USHORT bouquet_id);



BOOLEAN CoreOSDDisabled(void);
STATUS CoreGetSDTSpecialPID(USHORT *pid);
STATUS CoreGetEITSpecialPID(USHORT *pid);
BOOLEAN IsDownloadSpoofingEnabled (void);
BOOLEAN CORE_IsAMSEnabled(void);

BOOLEAN IsTtxtSubtitleEnabled(void);
BOOLEAN GetFECmode(void);
UBYTE GetTeletextSubtitleBgTransparency(void);
BOOLEAN IsDvbSubtitleEnabled(void);
BOOLEAN IsTtmlSubtitleEnabled(void);
BOOLEAN IsCCVBIReinsertionEnabled(void);
BOOLEAN IsAutoEdidModeEnabled(void);
BOOLEAN IsAutoResolutionEnabled(void);
ULONG IsInteractiveSubtitleEnabled(void);
BOOLEAN IsInteractiveAppRunning(void);
BOOLEAN IsMultiple_GO_ForSubtitlesEnabled(void);
BOOLEAN IsHDSupportEnabled(void);
BOOLEAN DisableSubtitlesInDefaultLang(void);
#ifdef THIRD_PARTY_SERVICES
BOOLEAN GetThirdPartyInteractiveState(void);
#endif /* THIRD_PARTY_SERVICES */
#ifdef ENABLE_STB_TTXT_SUPPORT
UBYTE GetTeletextTransparencyLevel(void);
#endif /*ENABLE_STB_TTXT_SUPPORT*/

BOOLEAN IsSatGenericTuningEnabled(void);  /* RAYSAT_TUNING_SUPPORT */

void CORE_HandleDataToIrd(UBYTE *data, LONG length);

/* Organisation Unique Identifier */
ULONG GetOuiForSsuProvider(void);
BOOLEAN IsSsuSignalingBATEnabled(void);

STATUS GetThirdPartyNetworkID(USHORT * third_party_network_id);
STATUS GetCoreConfigVODNetworkID(USHORT *vod_network_id);

/* This switch CORE_DROID_TEST Callback registered in the app task context to
   notify the aysnc events back to appengine & above [Subtitle & others using it] */
#ifdef CORE_DROID_TEST
typedef void (* DROID_TESTCALLBACK)(ULONG event, void *payload);
void Droid_SetTestCallback(DROID_TESTCALLBACK callback);
#endif /*CORE_DROID_TEST*/
AUDIO_PREFERENCE GetAudioTypePreference(void);

void SetOOBConfigParams(TAG config_data);

void CoreGetOOBCfgParams(OOB_CONFIG_PARAM *oct_region_info);

/* Subtitle and CC display preference order */
void CoreGetDisplayPref(void * display_pref);

STATUS GetCAHoleSkipLength(ULONG *ca_skip_length);

BOOLEAN GetARConfigParam(void);
EITPF_SCHEDULING_MODE GetEitPFSchedulingMode(void);
BOOLEAN GetTunerLoopThroughStatus(void);
UBYTE GetMaxSRConfigParam(void);
USHORT CoreConfig_Get_VolumeBouquet( void );
BOOLEAN GetThirdPartyPurchaseStatus(void);
#endif /*_CORE_CFG_H_*/


