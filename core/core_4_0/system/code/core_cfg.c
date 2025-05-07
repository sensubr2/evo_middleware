/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : SYSTEM
*  File Name        : core_cfg.c
*  Author           : Martin Finn
*  Originated       :
*
*  Description      : Configures CORE - stores configuration parameters
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.29  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:02:34  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdifront.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apisvm.h"
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
#include "api_upnp.h"
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */
/* Intermodule includes */
#include "core_cfg.h"
#include "coretask.h"
#include "subevent.h"
#include "ca_core.h"
#include "dldevent.h"
#include "hostconf.h"
#include "coredbg.h"
#include "dvb.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#ifdef OCT_USED
#include "dbm_if.h"
#endif

#if !defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
#include "ums_dm_mw_if.h"
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */
#endif
#define OS_TICK                    (100)
#define DLD_NORMAL_DELAY_TIME      (60 * OS_TICK/2) /* 20ms resolution timer */

#define EITSC_MASK_POSITION         (0)
#define CLEAR_EITSC_BIT(value, i) (value &= (UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_MASK)(~(1 << i)))

#define SYSTEM_UPDATE_NOTIFICATION_MAX_NUM_HANDLERS     1

#ifdef ENABLE_SYNC_AND_GO
/*
 * Current Implementation is made simple to support only sync and go feature
 * requirements. Can have multiple callback handlers in future.
 */
static  FP_SYSTEM_UPDATE_NOTIFICATION_CB    f_system_update_cb[SYSTEM_UPDATE_NOTIFICATION_MAX_NUM_HANDLERS];
static BOOLEAN  f_sync_n_go_feature_state = FALSE;
#endif /* ENABLE_SYNC_AND_GO */


#ifdef DEFAULT_DHCP_SET_ACCORDING_TO_BOX_SETTING
static OOB_CONFIG_PARAM    oob_cfg_param = {
                                        OOB_SI_GLOBAL_REGION_ID, /*Global region ID */
                                        0, /* reserved1 */
                                        0, /* reserved2 */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                                        {FALSE, FALSE}, /* DHCP*/
#else
                                        FALSE, /* DHCP*/
#endif
                                        TRUE /* OCT over satellite */
                                     };

#else
static OOB_CONFIG_PARAM    oob_cfg_param = {
                                        OOB_SI_GLOBAL_REGION_ID, /*Global region ID */
                                        0, /* reserved1 */
                                        0, /* reserved2 */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                                        {TRUE, TRUE}, /* DHCP*/
#else
                                        TRUE, /* DHCP*/
#endif
                                        TRUE /* OCT over satellite */
                                     };
#endif

static SUB_CC_DISPLAY_PREF display_pref_cfg_param = {{ STANDARD_DVB_SUBTITLE, STANDARD_TXT_SUBTITLE, STANDARD_TTML_SUBTITLE, STANDARD_NONE, STANDARD_NONE, STANDARD_NONE}};

CORE_CONFIG_PARAMS core_config_params = {
                                               TRUE,  /* acquire TDT on FTA service */
                                               TRUE,  /* acquire TOT on FTA service */
                                               FALSE, /* do not enable AMS by default */
                                               FALSE, /* non-java epg is default */
                                               FALSE, /* default state of fingerprint priority display */
                                               SELECT_LNB_A,   /* default LNB */
                                               FALSE,           /* No inter.apps running */
                                               0,               /* Download spoofing feature - Set invalid OUI so Linkage descriptor type 0x09 is not processed on NIT arrival */
                                               FALSE,           /*SSU_THROUGH_BAT*/
                                               CA_HOLE_SKIP_LEN,    /* Num of seconds to skip when CA hole encountered */
                                               0, /* default to 0, so not allowing 4:3 on 16:9 i.e. tv will do format control and pillar box lines rather than STB */
                                               (USHORT)0,     /* Do not acquire a second bouquet */
                                               FALSE, /* acquire SI */
                                               FALSE, /*enable_multiple_graphic_objects*/
                                               TRUE,   /*card_required_for_cam*/
                                               (TAG)&oob_cfg_param,
                                               AUDIO_LANGUAGE_PREFERRED_OVER_TYPE,
                                               FALSE, /* do not enable Teletext_Subtitle by default */
                                               TRUE, /* enable DVB_Subtitle by default */
                                               FALSE, /* do not enable TTML_Subtitle by default */
                                               FALSE,  /*third party Interactive */
                                               TXT_SUB_BG_TRANSPARENCY, /* Txt Subtitle Background transparency */
                                               DEFAULT_TELETEXT_TRANSPARENCY_LEVEL, /* default transparency for teletext */
                                               FALSE, /* HD Support flag */
                                               FALSE, /* FEC Auto Mode Flag */
                                               DLD_NORMAL_DELAY_TIME, /* 1 minutes waiting time for satndby SW update */
                                               FALSE,  /* User confirmation for forced update is FALSE to be in sync with previous behavior */
                                               DISABLE_SAT_GENERIC_TUNING, /* Enable/Disable Satellite Generic Tuning */
                                               FALSE, /* User confirmation for forced/normal update */
                                               {FALSE, /*Third party network id is not set by default*/
                                               0}, /*Third party network ID*/
                                               DVB_TEXT_PREFIX_DEFAULT, /* default for DVB_TEXT_PREFIX*/
                                               FALSE, /* default for the IGNORE_NDS_PRIVATE_DATA_SPECIFIER*/
                                               FALSE, /*  EV_NEW_EIT_SCH_SUB_TABLE is posted to application on EITSC sub-table complete */
                                               FALSE, /* To apply aspect ratio and display format in PIG window */
                                               FALSE, /* To clear the finger print timer if this is TRUE */
                                               ENABLE_EITPF_BASED_ON_SDT_FLAG, /*  to apply whether to schedule pf or not.Default To always check SDT flag while scheduling PF.*/
                                               {FALSE, 0}, /* CQ859305: VOD is not enabled by default */
                                               (TAG)&display_pref_cfg_param,
                                               FALSE,
                                               FALSE, /* CC 608 VBI Reinsertion Enable */
                                               UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_NONE, /* CQ1278957: By default all the tables are subscribed by the APP */
                                               FALSE,/*CQ1489956: By default this flag will be false */
                                               MAX_NO_OF_SR, /*CQ1493527: By default this value will be 2 */
                                               FALSE,  /* CQ1719368: To know the purchase for third party bit status 1. purchase for 3rd party bit state */
                                               FALSE,  /* Disable auto edid audio */
                                               FALSE,   /* Disable auto edid video */
                                               0, /* Sub_bouquet id based service filtering in BAT */
                                               ONSCREEN_APP_TYPE_EPG /* On bootup running app is EPG */
                                           };

static STATUS SetInteractiveAppRunning(TAG state);
static STATUS SetCardRequiredForCAM(TAG state);
static BOOLEAN IsHiPriorityFPActive(void);

static void SetFullScreenOSDState(TAG state); /* CQ 795489*/

static void SetDisplayPrefConfigParams(TAG config_data);

STATUS EnableSsuBat(void);
void UpdateFeatureState(FEATURE_ID feature, BOOLEAN enabled);
void UpdateSystemState(ULONG event_group_mask, FP_SYSTEM_UPDATE_NOTIFICATION_CB notify_cb);

#ifdef CDI
extern HDI_STATUS HDISHIM_SetSatSingleRFInletMode(BOOLEAN bSingleRFInletModeFlag);
#endif /* CDI */

/***************************************************************************
Function Name   : SetOOBConfigParams
Description     : Function to set the OOB configuration parameters.
Pre             :
Post            :
Parameters      :
Global Effects  :
Returns         : None
***************************************************************************/
void SetOOBConfigParams(TAG config_data)
{
    memcpy(core_config_params.oob_cfg_param, config_data, sizeof(OOB_CONFIG_PARAM));

    /* Schedule OCT ... */
#ifdef OCT_USED
    if(TRUE == ((OOB_CONFIG_PARAM *)(core_config_params.oob_cfg_param))->oct_over_satellite)
    {
        DBMAN_EnableOctRegion(((OOB_CONFIG_PARAM *)(core_config_params.oob_cfg_param))->oct_region_id);
    }
#endif/*OCT_USED*/
}

/***************************************************************************
Function Name   : SetDisplayPrefConfigParams
Description     : Function to set the Subtitle Display Pref configuration parameters.
Pre             :
Post            :
Parameters      : config_data Subtitle Display Preference configurations.
Global Effects  :
Returns         : None
***************************************************************************/
static void SetDisplayPrefConfigParams(TAG config_data)
{
    if (NULL != config_data)
    {
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "SetDisplayPrefConfigParams", "Setting Display preference from APISetCoreConfigParams"));
        memcpy( core_config_params.display_cfg_pref,
                config_data, sizeof(SUB_CC_DISPLAY_PREF)
              );
    }
}

/********************************************************************************
Function Name   : APIEnableFeature
Description     : Function to set/reset feature content streaming/ Side Loading.
Pre             :
Post            :
Parameters      : config_data Subtitle Display Preference configurations.
Global Effects  :
Returns         : None
********************************************************************************/
STATUS APIEnableFeature(FEATURE_ID feature, BOOLEAN enabled)
{
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    ULONG   ums_dm_feature_id = 0;
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

    STATUS  status = OK;

    switch (feature)
    {
#ifdef ENABLE_CONTENT_STREAMING
        case FEATURE_ID_CONTENT_STREAMING:
#ifdef ENABLE_MEDIA_GATEWAY
            HNSMS_EnableFeature(feature,enabled);
#endif
#if !defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
            ums_dm_feature_id = UMS_DM_FEATURE_CONTENT_STREAMING;
#endif
            break;
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
        case FEATURE_ID_SYNC_AND_GO:
#if !defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
            ums_dm_feature_id = UMS_DM_FEATURE_SYNC_AND_GO;
#endif
            f_sync_n_go_feature_state = enabled;
#ifdef ENABLE_MEDIA_GATEWAY
            HNSMS_EnableFeature(feature,enabled);
#endif
            UpdateFeatureState(feature, enabled);
            break;
#endif /* ENABLE_SYNC_AND_GO */

        case FEATURE_ID_LIVE_STREAMING:
#ifdef ENABLE_MEDIA_GATEWAY
            HNSMS_EnableFeature(feature,enabled);
#endif
            break;


        default:
            feature = feature;
            enabled = enabled;
            status = ILLEGAL_PARAMETER;
            break;

    }

#if !defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    if (status == OK)
    {
        UMS_DM_MW_IF_SetFeatureEnableState(ums_dm_feature_id,enabled);
    }
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */
#endif
    return status;
}
/***************************************************************************
Function Name   : APISetCoreConfigParam
Description     : API to set core configuration parameters.
Pre             :
Post            :
Parameters      :
Global Effects  :
Returns         :
***************************************************************************/
STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data)
{
    STATUS  status  = OK;
#ifdef ENABLE_SUBT_SUPPORT
    SUB_PL_REM_GO_AND_SET_CALLBACK sub_ev_pl = {FALSE, FALSE};
#endif /* ENABLE_SUBT_SUPPORT */

#ifdef LAJV_CBAND
    TAG     tag;
    UBYTE   diseqc_cmd[3] = {0xE0,0x10, 0x22}; /* select satellite A diseqc command */
#endif /* LAJV_CBAND */

#ifdef CDI
    HDI_STATUS hdi_status;
#endif /* CDI */

    switch(param)
    {
        case ACQUIRE_TDT     :
            core_config_params.acquire_tdt = (ULONG)config_data;
            break;

        case ACQUIRE_TOT     :
            core_config_params.acquire_tot = (ULONG)config_data;
            break;

        case ENABLE_AMS      :
            core_config_params.ams_enabled = (ULONG)config_data;
            break;

        case ENABLE_INTERACTIVE_APPS_SUBTITLES :
            core_config_params.enable_interactive_apps_subtitles = (ULONG)config_data;
#ifdef ENABLE_SUBT_SUPPORT
            sub_ev_pl.set_subtitle_callback = TRUE;
            /* On Interactive subtitles termination, clear the graphic objects used if any */
            if (core_config_params.enable_interactive_apps_subtitles == FALSE)
            {
                sub_ev_pl.remove_graphic_object = TRUE;
            }

            /* CQ1277984 : CC data  is not displaying properly (2nd line is missing-Intermittent).*/
            OSQEasyPost(&sub_ev_pl, \
                        sizeof(SUB_PL_REM_GO_AND_SET_CALLBACK), \
                        SUB_EV_QUEUE, \
                        OSGetTaskID(), \
                        SUB_TASK, \
                        SUB_EV_REM_GO_AND_SET_CALLBACK);

            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APISetCoreConfigParam", "ENABLE_INTERACTIVE_APPS_SUBTITLES"));
#endif /* ENABLE_SUBT_SUPPORT */
            break;
        case ENABLE_FPRINT_PRIORITY:
            core_config_params.hi_prio_fprint_enabled = (ULONG)config_data;
            break;

        case SELECT_LNB:
            /* removed lnb selection in channel hop, port will be selected by core from LNB information */
                        status = NOT_OK;
        break;

        case INTERACTIVE_APP_RUNNING:
            SetInteractiveAppRunning(config_data);
            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APISetCoreConfigParam", "INTERACTIVE_APP_RUNNING"));

            break;

        case CA_HOLE_SKIP_LENGTH_SECONDS:
            core_config_params.ca_hole_skip_length = (ULONG)config_data;
            break;

        case DOWNLOAD_SPOOFING:
            core_config_params.oui_for_ssu = (ULONG)config_data;
            break;

        case SET_VOLUME_BOUQUET:
#ifdef VOLUME_COMPENSATION_SDT
            ConfigureAudioModule(VOL_ADJ_ENABLE);
            core_config_params.volume_bouquet = 0;
#else
            /*
             * If we have a current volume_control bouquet, we need to disable it first.
             * (I'm assuming that we will only ever have one at a time).
             */
            if (core_config_params.volume_bouquet != 0)
            {
                /*
                 * Don't really care if this fails - can't do anything.
                 */
                (void)DisableCoreBouquet(core_config_params.volume_bouquet);
                /*
                 * Need to reset the volume adjustment back to zero.
                 * (The EPG might be disabling volume adjustment by setting a bouquet_id of zero).
                 */
                 ConfigureAudioModule(VOL_ADJ_DISABLE);
            }
            if (config_data != NULL)
            {
                /*
                 * If the volume control bouquet is non-zero, then tell DBMAN to add to bouquet list.
                 * However, do not update current_bouquet_id.
                 */
                status = EnableCoreBouquet((USHORT)(ULONG)config_data);

                ConfigureAudioModule(VOL_ADJ_ENABLE);
            }
            core_config_params.volume_bouquet = (USHORT)(ULONG)config_data;
#endif
            break;

        case NDS_CARD_REQUIRED_FOR_CAM:
            SetCardRequiredForCAM(config_data);
            break;

        case NO_SI_ACQUIRE_FOR_OTHER_NETWORK:
            core_config_params.no_si_acquire_for_other_network = (BOOLEAN)((ULONG)config_data);
            break;

        case SELECT_AUDIO_PREFERENCE:
            core_config_params.audio_preference = (ULONG)config_data;
             break;

        case ENABLE_TELETEXT_SUBTITLE:
            core_config_params.teletext_subtitle_enabled = (BOOLEAN)((ULONG)config_data);

            TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APISetCoreConfigParam", "teletext_subtitle_enabled: %d",
                                                                                core_config_params.teletext_subtitle_enabled));
            break;

        case ENABLE_TTML_SUBTITLE:
            core_config_params.ttml_subtitle_enabled = (BOOLEAN)((ULONG)config_data);

            TTML_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APISetCoreConfigParam", "ttml_subtitle_enabled: %d",
                                                                                core_config_params.ttml_subtitle_enabled));
            break;

        case TELETEXT_SUBTITLE_BG_TRANSPARENCY:
            core_config_params.txt_subtitle_bg_transparency = (UBYTE)(ULONG)config_data;
            break;

        case ENABLE_DVB_SUBTITLE:
            core_config_params.dvb_subtitle_enabled = (BOOLEAN)((ULONG)config_data);

            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APISetCoreConfigParam", "dvb_subtitle_enabled: %d", core_config_params.dvb_subtitle_enabled));

            break;

        case OCT_SATELLITE:
            SetOOBConfigParams(config_data);
            break;

        case ENABLE_MULTIPLE_GO_FOR_SUBTITLES:
#ifdef ENABLE_LP64_SUPPORT
			core_config_params.enable_multiple_go_for_subtitles = (BOOLEAN)((uintptr_t)config_data);
#else
            core_config_params.enable_multiple_go_for_subtitles = (BOOLEAN)((int)config_data);
#endif /* ENABLE_LP64_SUPPORT */


#ifdef ENABLE_SUBT_SUPPORT
            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APISetCoreConfigParam", "ENABLE_MULTIPLE_GO_FOR_SUBTITLES"));

            /* CQ1277984 : CC data  is not displaying properly (2nd line is missing-Intermittent).*/
            sub_ev_pl.set_subtitle_callback = TRUE;
            OSQEasyPost(&sub_ev_pl, \
                        sizeof(SUB_PL_REM_GO_AND_SET_CALLBACK), \
                        SUB_EV_QUEUE, \
                        OSGetTaskID(), \
                        SUB_TASK, \
                        SUB_EV_REM_GO_AND_SET_CALLBACK);
#endif /* ENABLE_SUBT_SUPPORT */
            break;

        case ENABLE_HD_SUPPORT:
            core_config_params.enable_hd_support = (BOOLEAN)(ULONG)config_data;
            break;

#ifdef THIRD_PARTY_SERVICES
        case ENABLE_THIRD_PARTY_INTERACTIVE:
            if ((ULONG)config_data == 0)
            {
                core_config_params.third_party_interactive = FALSE;
            }
            else
            {
                core_config_params.third_party_interactive = TRUE;
            }
            break;
#endif /* THIRD_PARTY_SERVICES */

#ifdef ENABLE_STB_TTXT_SUPPORT
        case TELETEXT_MAGAZINE_BG_TRANSPARENCY:
            core_config_params.teletext_transparency_level = (UBYTE)(ULONG)config_data;
            break;
#endif /*ENABLE_STB_TTXT_SUPPORT*/

        case FEC_AUTO_MODE_FLAG:
            core_config_params.fec_auto_mode_flag = (BOOLEAN)(ULONG)config_data;
            break;

        case SOFTWARE_DOWNLOAD_WAIT_TIME:
            /* Core expects the delay time to be in seconds. The seconds value is converted to RTC here itself */
            core_config_params.software_download_delay_time = ((ULONG)config_data * OS_TICK/2);
            break;

        case USER_CONFIRM_IMMEDIATE_DOWNLOAD:
            core_config_params.user_confirm_immediate_download = (BOOLEAN)(ULONG)config_data;
            break;

        case SET_SATELLITE_GENERIC_TUNING:   /* RAYSAT_TUNING_SUPPORT */
            core_config_params.set_satellite_generic_tuning = (SAT_GENERIC_TUNING_MODE)(ULONG)config_data;
            break;
        case ENABLE_SSU_BAT:
            BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APISetCoreConfigParam", "ENABLE_SSU_BAT 0x%X", (ULONG)config_data));
            core_config_params.oui_for_ssu = (ULONG)config_data;
            core_config_params.ssu_signaling_bat = TRUE;
            (void)EnableSsuBat();
            break;

        case USER_CONFIRM_DOWNLOAD:
            core_config_params.user_confirm_download = (BOOLEAN)(ULONG)config_data;
            break;
        case THIRD_PARTY_NETWORK_ID:
            core_config_params.third_party_ntw_info.third_party_network_id = (USHORT) (ULONG)config_data;
            core_config_params.third_party_ntw_info.third_party_network_id_set = TRUE;
            break;

        case DVB_TEXT_PREFIX:
             core_config_params.prefix_for_dvb_text = (USHORT)(ULONG)config_data;
             break;

        case IGNORE_NDS_PRIVATE_DATA_SPECIFIER:
             core_config_params.ignore_nds_private_data_specifier = (BOOLEAN)(ULONG)config_data;
             break;

        /* CQ1278957 - Update bitmask (unsubscribe_table_acq_notification_mask) based on UNSUBSCRIBE_EIT_SCHED_NOTIFICATIONS. */
        /* Engine can use UNSUBSCRIBE_EIT_SCHED_NOTIFICATIONS or bitmask interface for unsubscribing to eitsc table
         * notifications. To make it simpler in Core, we update the bitmask interface for eitsc when older method
         * UNSUBSCRIBE_EIT_SCHED_NOTIFICATIONS is used. */
        case UNSUBSCRIBE_EIT_SCHED_NOTIFICATIONS:
            core_config_params.unsubscribe_eit_sched_notifications = (BOOLEAN)(ULONG)config_data;

            if(TRUE == core_config_params.unsubscribe_eit_sched_notifications)
            {
                core_config_params.unsubscribe_table_acq_notification_mask |= UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_EITSC;
            }
            else
            {
                CLEAR_EITSC_BIT(core_config_params.unsubscribe_table_acq_notification_mask, EITSC_MASK_POSITION);
            }
            break;

#ifndef AR_BACKWARD_COMPATIBILITY
        case KEEP_DISPLAY_FORMAT_IN_DOWNSCALED_VIDEO:
            core_config_params.keep_display_format_in_downscaled_video = (BOOLEAN)(ULONG)config_data;
            AR_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APISetCoreConfigParam",
            "keep display format in PIG window : %d", core_config_params.keep_display_format_in_downscaled_video));

            break;
#endif /* AR_BACKWARD_COMPATIBILITY */


        case FULL_SCREEN_OSD_STATE:
            /* CQ795489 To set the status, so as to clear finger print timer if any active.*/
            SetFullScreenOSDState(config_data);
            break;

#ifdef PSEUDO_PF
       case PF_SCHEDULING_MODE_FOR_PSEUDO_PF_ENABLED:
 /*CQ899281*/
            core_config_params.eit_pf_scheduling_mode = (EITPF_SCHEDULING_MODE)(ULONG)config_data;
            break;

#endif /* #ifdef PSEUDO_PF */

       /* CQ859305 */
       case VOD_NETWORK_ID:
            core_config_params.vod_ntw_info.vod_network_id = (USHORT)((ULONG)config_data);
            core_config_params.vod_ntw_info.vod_network_id_set = TRUE;
            break;
       case SELECT_SUB_CC_DISPLAY_PREFERENCE:
            SetDisplayPrefConfigParams(config_data);
            break;
       case DISABLE_SUBTITLES_IN_DEFAULT_LANGUAGE:
            core_config_params.disable_subtitles_in_default_lang = (BOOLEAN)(ULONG)config_data;
            break;
       case ENABLE_CC_VBI:
            core_config_params.enable_cc_vbi = (BOOLEAN)(ULONG)config_data;
            break;

       /* CQ1278957 */
       case UNSUBSCRIBE_TABLE_ACQ_NOTIFICATIONS:
            core_config_params.unsubscribe_table_acq_notification_mask =
                (UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_MASK)((ULONG)config_data);
            break;
       /*CQ1489956-Implementation of Multi-switch handling in Core for TrueVision project*/
       case TUNER_LOOP_THROUGH_STATUS:
           core_config_params.tuner_loop_through_status = (BOOLEAN)(ULONG)config_data;
#ifdef CDI
            hdi_status = HDISHIM_SetSatSingleRFInletMode(core_config_params.tuner_loop_through_status);
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetCoreConfigParam", "return status of HDISHIM_SetSatSingleRFInletMode is %d", hdi_status));
#endif /* CDI */
           break;
       /*CQ1493527-Enhancement of 10+ audio and 10+ subtitle support in Core*/
       case SET_MAX_SR:
            core_config_params.max_SR =((UBYTE)(ULONG)config_data);
            break;
       /*CQ1719368-Suppression PSI/SI tables collection except PAT, PMT & CAT for 3rd patry network in Truevision*/
       case THIRD_PARTY_PURCHASE_BIT_STATUS:
            core_config_params.third_party_purchase_bit_status = (BOOLEAN)(ULONG)config_data;
            break;
       case ENABLE_AUTO_AUDIO_MODE:
            core_config_params.enable_auto_audio_mode = (BOOLEAN)(ULONG)config_data;
            break;
       case ENABLE_AUTO_VIDEO_MODE:
            core_config_params.enable_auto_video_mode = (BOOLEAN)(ULONG)config_data;
            break;
        case SET_SUB_BOUQUET_ID:
            core_config_params.sub_bouquet_id =  (USHORT)((ULONG)config_data);
            break;
        case RUNNING_APP_TYPE:
            core_config_params.currently_running_app_type =  (ONSCREEN_APP_TYPE)((ULONG)config_data);
           break;
        default:
            status = NOT_OK;
            break;
    }
    return status;
}

#ifdef PSEUDO_PF
/*********************************************************************************
Function Name   : GetEitPFSchedulingMode
Description     : Returns mode of scheduling eit pf.
Pre             :
Post            :
Parameters      : nothing
Global Effects  :
Returns         : eit_pf_scheduling_mode set by application
           ENABLE_EITPF_BASED_ON_SDT_FLAG is the default value if application has not set
***********************************************************************************/
EITPF_SCHEDULING_MODE GetEitPFSchedulingMode(void)
{
    return(core_config_params.eit_pf_scheduling_mode);
}

#endif /* PSEUDO_PF*/

/***************************************************************************
Function Name   : CoreGetOOBCfgParams
Description     : Function to get current OOB configuration parameters.
Pre             :
Post            :
Parameters      :
Global Effects  :
Returns         : None.
***************************************************************************/
void CoreGetOOBCfgParams(OOB_CONFIG_PARAM *oct_region_info)
{
    memcpy(oct_region_info,core_config_params.oob_cfg_param,sizeof(OOB_CONFIG_PARAM));
}

/***************************************************************************
Function Name   : IsInteractiveAppRunning
Description     : Returns whether interactive app is running or not.
Pre             :
Post            :
Parameters      :
Global Effects  :
Returns         : TRUE if an interactive application is running.
***************************************************************************/
BOOLEAN IsInteractiveAppRunning(void)
{
   return core_config_params.interactiveapp_running;
}

BOOLEAN CoreOSDDisabled(void)
{
    return ((core_config_params.enable_interactive_apps_subtitles) &&
            IsInteractiveAppRunning());
}

/*****************************************************
     Function : SetInteractiveAppRunning
     Inputs   : state (boolean cast as TAG)
     Outputs  : status
     Discription : Changes the interaction app state flag
                   - call when app starts or ends.
 *****************************************************/
STATUS SetInteractiveAppRunning(TAG state)
{
    BOOLEAN flag;
#ifdef ENABLE_SUBT_SUPPORT
    SUB_PL_REM_GO_AND_SET_CALLBACK sub_ev_pl = {FALSE, FALSE};

    sub_ev_pl.set_subtitle_callback = TRUE;
#endif /* ENABLE_SUBT_SUPPORT */

    if((ULONG)state != 0)
    {
        flag = TRUE;
#ifndef ENABLE_NATIVE_FP_SUPPORT
        CA_NewInteractiveState(flag);
#endif
        core_config_params.interactiveapp_running = flag;
    }
    else
    {
                /* This way round because of the way the flag is handled in casm. */
        flag = FALSE;

        core_config_params.interactiveapp_running = flag;

        /* On Interactive exit, clear the graphic objects used to display Subtitles, if any */
        if (core_config_params.enable_interactive_apps_subtitles == TRUE)
        {

#ifdef ENABLE_SUBT_SUPPORT
            sub_ev_pl.remove_graphic_object = TRUE;
#endif /* ENABLE_SUBT_SUPPORT */
            core_config_params.enable_interactive_apps_subtitles = FALSE;
        }
#ifndef ENABLE_NATIVE_FP_SUPPORT
        CA_NewInteractiveState(flag);
#endif
    }

#ifdef ENABLE_SUBT_SUPPORT
    /* CQ1277984 : CC data  is not displaying properly (2nd line is missing-Intermittent).*/
    OSQEasyPost(&sub_ev_pl, \
                sizeof(SUB_PL_REM_GO_AND_SET_CALLBACK), \
                SUB_EV_QUEUE, \
                OSGetTaskID(), \
                SUB_TASK, \
                SUB_EV_REM_GO_AND_SET_CALLBACK);
#endif /* ENABLE_SUBT_SUPPORT */

   return OK;
}

/****************************************************
* Function : SetFullScreenOSDState
* Inputs   : state (boolean cast as TAG)
* Outputs  : NONE
* Description : Changes the full screen osd state flag
*****************************************************/
/* CQ795489: This function will either set or reset the timer
 * based on the state.*/
static void SetFullScreenOSDState(TAG state)
{
#ifndef ENABLE_NATIVE_FP_SUPPORT
    BOOLEAN flag;

    if((ULONG)state != 0)
    {
        flag = TRUE;
    }
    else
    {
        flag = FALSE;
    }
    core_config_params.full_screen_osd_state = flag;
    (void)CA_NewFullScreenState(flag);
#endif /* ENABLE_NATIVE_FP_SUPPORT */
}

/******************************************************
* Function : CORE_IsFullScreenOSD
* Inputs   : state (boolean cast as TAG)
* Outputs  : BOOLEAN full_screen_osd_state
* Description : returns the value set by application.
*******************************************************/
BOOLEAN CORE_IsFullScreenOSD(void)
{
   return (core_config_params.full_screen_osd_state);
}

/*****************************************************
     Function : CORE_IsInteractiveAppRunning
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if a app is running.
 *****************************************************/
BOOLEAN CORE_IsInteractiveAppRunning(void)
{
   return IsInteractiveAppRunning();
}

/*****************************************************
     Function : CORE_GetRunningAppType
     Inputs   : none
     Outputs  : ONSCREEN_APP_TYPE
     Description : returns ONSCREEN_APP_TYPE_ITV if an ITV app is running
      returns ONSCREEN_APP_TYPE_EPG/ONSCREEN_APP_TYPE_NONE if EPG is running
 *****************************************************/
ONSCREEN_APP_TYPE CORE_GetRunningAppType(void)
{
   return core_config_params.currently_running_app_type;
}

static BOOLEAN IsHiPriorityFPActive(void)
{
   return core_config_params.hi_prio_fprint_enabled;
}

/*****************************************************
     Function : CORE_IsHiPriorityFPActive
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if finger print feature
                    is enabled.
 *****************************************************/
BOOLEAN CORE_IsHiPriorityFPActive(void)
{
   return IsHiPriorityFPActive();
}

/*****************************************************
     Function : GetCAHoleSkipLength
     Inputs   : address to store ca_skip_length in
     Outputs  : value in ca_skip_length
     Discription : returns OK.
 *****************************************************/
STATUS GetCAHoleSkipLength(ULONG *ca_skip_length)
{
    *ca_skip_length = core_config_params.ca_hole_skip_length;
    return OK;
}

/*****************************************************
     Function : IsDownloadSpoofingEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if download spoofing
                     feature is enabled.
 *****************************************************/
BOOLEAN IsDownloadSpoofingEnabled (void)
{
    BOOLEAN enabled = FALSE;

    if (core_config_params.oui_for_ssu != 0)
    {
        enabled = TRUE;
    }

    return enabled;
}

/*****************************************************
     Function : IsSsuSignalingBATEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if SSU signaling through BAT
                   feature is enabled.
 *****************************************************/
BOOLEAN IsSsuSignalingBATEnabled(void)
{
    BOOLEAN enabled = FALSE;
    if((core_config_params.ssu_signaling_bat == TRUE)
        && (core_config_params.oui_for_ssu != 0))
    {
        enabled = TRUE;
    }
    return enabled;
}

/*****************************************************
     Function : GetOuiForSsuProvider
     Inputs   : none
     Outputs  : ULONG - Organisation Unique Identifier
     Discription :     returns OUI who provides
                     System Software Upgrade.
 *****************************************************/
ULONG GetOuiForSsuProvider(void)
{
    return core_config_params.oui_for_ssu;
}

/*****************************************************
     Function : CORE_IsAMSEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if AMS is enabled
 *****************************************************/
BOOLEAN CORE_IsAMSEnabled(void)
{
   return core_config_params.ams_enabled;
}

/*****************************************************
     Function : GetAudioTypePreference
     Inputs   : none
     Outputs  : AUDIO_PREFERENCE
     Discription : returns the audio type preference
 *****************************************************/
AUDIO_PREFERENCE GetAudioTypePreference(void)
{
   return core_config_params.audio_preference;
}

/*****************************************************
     Function : SetCardRequiredForCAM
     Inputs   : state (boolean cast as TAG)
     Outputs  : status
     Discription : Changes the cam enable status
 *****************************************************/
static STATUS SetCardRequiredForCAM(TAG state)
{
    /* No need to initialize card_required_for_cam in TRUE case since the variable
       is already holding the value TRUE */
    if((ULONG)state == 0)
    {
        core_config_params.card_required_for_cam = FALSE;
        /* CQ1117394: Moving the logic of CQ765487 to CASM */
        CA_CIEnableStatus(FALSE);
    }
    return OK;
}

/*****************************************************
     Function : CORE_IsCardRequiredForCAM
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns false if NDS card is not
                     required to enable the CAM.
 *****************************************************/
BOOLEAN CORE_IsCardRequiredForCAM(void)
{
    return core_config_params.card_required_for_cam;
}


/*****************************************************
     Function : IsTtxtSubtitleEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if Teletext Subtitle is enabled
 *****************************************************/
BOOLEAN IsTtxtSubtitleEnabled(void)
{
    return (core_config_params.teletext_subtitle_enabled);
}

/****************************************************************************
     Function : GetTeletextSubtitleBgTransparency
     Inputs   : none
     Outputs  : UBYTE
     Discription : returns the backgrounf transparency for teletext subtitle.
 ******************************************************************************/
UBYTE GetTeletextSubtitleBgTransparency(void)
{
    return core_config_params.txt_subtitle_bg_transparency;
}

/*****************************************************
     Function : IsDvbSubtitleEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if dvb Subtitle is enabled
 *****************************************************/
BOOLEAN IsDvbSubtitleEnabled(void)
{
    return (core_config_params.dvb_subtitle_enabled);
}

/*****************************************************
     Function : IsTtmlSubtitleEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if TTML Subtitle is enabled
 *****************************************************/
BOOLEAN IsTtmlSubtitleEnabled(void)
{
    return (core_config_params.ttml_subtitle_enabled);
}

/*****************************************************
     Function : IsCCVBIReinsertionEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if cc 608 vbi reinsertion is enabled
 *****************************************************/
BOOLEAN IsCCVBIReinsertionEnabled(void)
{
    return (core_config_params.enable_cc_vbi);
}

/*****************************************************
     Function : IsAutoEdidModeEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if auto EDID support is enabled
 *****************************************************/
BOOLEAN IsAutoEdidModeEnabled(void)
{
    return (core_config_params.enable_auto_audio_mode);
}

/*******************************************************************************
 *  Function Name : IsAutoVideoModeEnabled
 *  Description   : This function returns TRUE if EPG Resolution settings is in AUTO mode
 *  Parameters    : NOne
 *  Changes       : None
 *  Returns       : BOOLEAN TRUE or FALSE
 ******************************************************************************/
BOOLEAN IsAutoResolutionEnabled(void)
{
    return (core_config_params.enable_auto_video_mode);
}

/****************************************************************************
     Function : IsInteractiveSubtitleEnabled
     Inputs   : none
     Outputs  : ULONG
     Discription : returns true if interactive subtitle is enabled
 ******************************************************************************/
ULONG IsInteractiveSubtitleEnabled(void)
{
    return core_config_params.enable_interactive_apps_subtitles;
}

/****************************************************************************
     Function : IsMultiple_GO_ForSubtitlesEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if multiple go for subtitle is enabled
 ******************************************************************************/
BOOLEAN IsMultiple_GO_ForSubtitlesEnabled(void)
{
    return core_config_params.enable_multiple_go_for_subtitles;
}

/****************************************************************************
     Function : IsHDSupportEnabled
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if HD support is enabled.
 ******************************************************************************/
BOOLEAN IsHDSupportEnabled(void)
{
    return core_config_params.enable_hd_support;
}

/****************************************************************************
     Function : DisableSubtitlesInDefaultLang
     Inputs   : none
     Outputs  : BOOLEAN
     Discription : returns true if Disabling of Subtitles in Default Language is enabled.
 ******************************************************************************/
BOOLEAN DisableSubtitlesInDefaultLang(void)
{
    return core_config_params.disable_subtitles_in_default_lang;
}

#ifdef THIRD_PARTY_SERVICES
/****************************************************************************
 *
 *  Function Name : GetThirdPartyInteractiveState
 *  Description   : To get the third party interactive state configured by APPLICATION
 *
 *  Arguments In  : void
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : TRUE if third party interactive is enabled
 *                  FALSE if third party interactive is disabled
 *
 ******************************************************************************/
BOOLEAN GetThirdPartyInteractiveState(void)
{
    return (core_config_params.third_party_interactive);
}
#endif /* THIRD_PARTY_SERVICES */

#ifdef ENABLE_STB_TTXT_SUPPORT
/*****************************************************
     Function : GetTeletextTransparencyLevel
     Inputs   : none
     Outputs  : UBYTE
     Discription : returns the level of teletext transparency
 *****************************************************/
UBYTE GetTeletextTransparencyLevel(void)
{
    return (core_config_params.teletext_transparency_level);
}
#endif /*ENABLE_STB_TTXT_SUPPORT*/



/*******************************************************************************
 *  Function Name : CORE_HandleDataToIrd
 *  Description   : This function will handle the DATA TO IRD EMM
 *
 *  Parameters    : Input : UBYTE *data
 *                          LONG length
 *                  Output: None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/

void CORE_HandleDataToIrd(UBYTE *data, LONG length)
{
    do
    {
        if(!data)
        {
            CoreDebug("Null pointer recieved for data - %x", data);
            break;
        }

        switch (data[0])
        {
#ifdef HOST_CONFIG_SUPPORTED
            case NAME_RESOLUTION:
                HandleNameResolutionEMM(data, length);
                break;
#endif

            default:
                break;
        }

    }while (FALSE);

    return;
}

/*******************************************************************************
 *
 *  Function Name : GetFECmode
 *  Description   : This function returns the FEC mode that is currently set.
 *                  returns True if the auto mode is set else returns False.
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : BOOLEAN TRUE: if the auto mode is set.
 *                          FALSE: if the auto mode is not set.
 *
 ******************************************************************************/
BOOLEAN GetFECmode(void)
{
    return (core_config_params.fec_auto_mode_flag);
}


/*******************************************************************************
 *
 *  Function Name : IsSatGenericTuningEnabled
 *  Description   : This function returns the status of satellite generic tuning
 *                  that is currently set.
 *                  returns True if the satellite generic tuning is enabled
 *                  else returns False.
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : BOOLEAN TRUE: if the satellite generic tuning is set.
 *                          FALSE: if the satellite generic tuning is not set.
 *
 ******************************************************************************/
BOOLEAN IsSatGenericTuningEnabled (void)
{
    if ((core_config_params.set_satellite_generic_tuning == ENABLE_SAT_GENERIC_TUNING_WITHOUT_LNB) ||
        (core_config_params.set_satellite_generic_tuning == ENABLE_SAT_GENERIC_TUNING_WITH_LNB))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

/*******************************************************************************
 *
 *  Function Name : EnableSsuBat
 *  Description   : This function enables the SSU_BAT with id 0xFF00
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       :
 *
 ******************************************************************************/
STATUS EnableSsuBat(void)
{
#ifdef ENABLE_SARFT_SUPPORT
    SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableSsuBat","No need to Register SSU Bouquet Id(%u) for SARFT",SSU_BAT_ID));
    return (OK);
#else
    STATUS status = ERROR;
    DBM_PL_ENABLE_BOUQUET ev_pl;

    ev_pl.bouquet_id = SSU_BAT_ID;
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EnableSsuBat", "Bouquet_id:0x%X", ev_pl.bouquet_id));
    status = OSQEasyPostDlyLoop(&ev_pl,
                               sizeof(ev_pl),
                               DBM_EV_QUEUE,
                               APP_TASK,
                               DBM_TASK,
                               DBM_EV_ENABLE_BOUQUET,
                               1,
                               3);

    return(status);
#endif /* ENABLE_SARFT_SUPPORT */

}

/*******************************************************************************
 *
 *  Function Name : GetThirdPartyNetworkID
 *  Description   : This function gives the third party network id set by
 *                  application
 *
 *  Parameters    : USHORT * third_party_network_id
 *  Changes       : None
 *  Returns       : OK :- If third party network id is set by application
 *                : NOT_OK :- If third party network id is not set by a
 *                :          application
 *
 ******************************************************************************/
STATUS GetThirdPartyNetworkID(USHORT * third_party_network_id)
{
    STATUS ret_status = NOT_OK;

    if(core_config_params.third_party_ntw_info.third_party_network_id_set == TRUE)
    {
        ret_status = OK;
        *third_party_network_id = core_config_params.third_party_ntw_info.third_party_network_id;

    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetCoreConfigVODNetworkID
 *  Description   : This function returns the network-id assigned by Engine
 *                  for VOD services. So this helps CORE in not choosing this
 *                  xconnection for SI monitoring.
 *
 *  Parameters    : USHORT *vod_network_id
 *  Changes       : None
 *  Returns       : OK - If VOD network id is set by engine (i.e VOD is used)
 *                  NOT_OK - otherwise
 * ULive00859305
 ******************************************************************************/
STATUS GetCoreConfigVODNetworkID(USHORT *vod_network_id)
{
    STATUS ret_status = NOT_OK;

    if(TRUE == core_config_params.vod_ntw_info.vod_network_id_set)
    {
        *vod_network_id = core_config_params.vod_ntw_info.vod_network_id;
        ret_status = OK;
    }

    return ret_status;
}

/***************************************************************************
Function Name   : CoreGetDisplayPref
Description     : Function to get current subtitle display preference set by application
Pre             :
Post            :
Parameters      : display_pref - Out param  Subtitle Display pref
Global Effects  :
Returns         : None.
***************************************************************************/
void CoreGetDisplayPref(void * display_pref)
{
    if (NULL != display_pref)
    {
        memcpy( display_pref,
                core_config_params.display_cfg_pref,
                sizeof(SUB_CC_DISPLAY_PREF)
              );
    }
}

/*******************************************************************************
 *
 *  Function Name : GetARConfigParam
 *  Description   : returns the default AR config param
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEANs
 *
 ******************************************************************************/
BOOLEAN GetARConfigParam(void)
{
    return (core_config_params.keep_display_format_in_downscaled_video);
}

/*CQ1489956-Implementation of Multi-switch handling in Core for TrueVision project*/
/*******************************************************************************
 *
 *  Function Name : GetTunerLoopThroughStatus
 *  Description   : This function returns the loop through connection that is enabled or not.
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : BOOLEAN TRUE: if loop through connection is enabled.
 *                          FALSE: if loop through connection is disabled.
 *
 ******************************************************************************/
BOOLEAN GetTunerLoopThroughStatus(void)
{
    return (core_config_params.tuner_loop_through_status);
}

/*CQ1493527-Enhancement of 10+ audio and 10+ subtitle support in Core*/
/*******************************************************************************
 *
 *  Function Name : GetMaxSR
 *  Description   : returns the maximum SR config param
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEANs
 *
 ******************************************************************************/
UBYTE GetMaxSRConfigParam(void)
{
    return (core_config_params.max_SR);
}
/*******************************************************************************
 *
 *  Function Name : CoreConfig_Get_VolumeBouquet
 *  Description   : This function returns the volume bouquet.
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : Volume Bouquet
 *
 ******************************************************************************/
USHORT CoreConfig_Get_VolumeBouquet( void )
{
    return ( core_config_params.volume_bouquet );
}

/*CQ1719368-Suppression PSI/SI tables collection except PAT, PMT & CAT for 3rd patry network in Truevision*/
/*******************************************************************************
 *
 *  Function Name : GetThirdPartyPurchaseStatus
 *  Description   : This function returns the 3rd party purchase bit status.
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : BOOLEAN TRUE: if 3rd party purchase bit is enabled.
 *                          FALSE: if 3rd party purchase bit is disabled.
 *
 ******************************************************************************/
BOOLEAN GetThirdPartyPurchaseStatus(void)
{
    return (core_config_params.third_party_purchase_bit_status);
}

/*******************************************************************************
 *
 *  Function Name : UpdateFeatureState
 *  Description   : Update the change in feature state to the registered cbs.
 *
 *  Parameters    : feature, enabled
 *  Changes       : None
 *  Returns       :
 *
 *
 ******************************************************************************/
void UpdateFeatureState(FEATURE_ID feature, BOOLEAN enabled)
{
/*
 * Current Implementation is made simple to support only sync and go feature
 * requirements
 */
    feature = feature;
    enabled = enabled;
#ifdef ENABLE_SYNC_AND_GO

    PL_SIDELOADING_FEATURE_STATUS   pl_sideloading;

    if (f_system_update_cb[0] != NULL)
    {
        pl_sideloading.status   = enabled;
        f_system_update_cb[0](EV_SIDELOADING_FEATURE_STATUS_UPDATE,
                &pl_sideloading,
                sizeof (PL_SIDELOADING_FEATURE_STATUS));
    }
#endif
}

/*******************************************************************************
 *
 *  Function Name : UpdateSystemState
 *  Description   : sends the current system states one by one to the newly
 *					registered callback function.
 *
 *  Parameters    : event_mask, event_mask
 *  Changes       : None
 *  Returns       :
 *
 *
 ******************************************************************************/
void UpdateSystemState(ULONG event_group_mask, FP_SYSTEM_UPDATE_NOTIFICATION_CB notify_cb)
{
    /*
     * Current Implementation is made simple to support only sync and go feature
     * requirements.
     * event_group_mask is currently a don't care
     */
#ifdef ENABLE_SYNC_AND_GO
    PL_SIDELOADING_FEATURE_STATUS   pl_sideloading;

    pl_sideloading.status   = f_sync_n_go_feature_state;
    notify_cb(EV_SIDELOADING_FEATURE_STATUS_UPDATE,
            &pl_sideloading,
            sizeof (PL_SIDELOADING_FEATURE_STATUS));

#endif
}

/*******************************************************************************
 *
 *  Function Name : APIRegisterForSystemUpdates
 *  Description   : This function used to register callbacks to receive system updates
 *
 *  Parameters    : event_mask, notify_cb
 *  Changes       : None
 *  Returns       : ILLEGAL_FEATURE, ILLEGAL_PARAMETER, OK
 *
 *
 ******************************************************************************/
STATUS APIRegisterForSystemUpdates(ULONG event_group_mask, FP_SYSTEM_UPDATE_NOTIFICATION_CB notify_cb)
{
    STATUS  status = ILLEGAL_FEATURE;

    /*
     * Current Implementation is made simple to support only sync and go feature
     * requirements.
     * but the interface is designed to scale.
     * event_group_mask is currently a don't care
     */

    event_group_mask  = event_group_mask;
    notify_cb   = notify_cb;

    if (notify_cb != NULL)
    {
#ifdef ENABLE_SYNC_AND_GO
        f_system_update_cb[0] = notify_cb;
        UpdateSystemState(event_group_mask, notify_cb);
        status = OK;
#endif /* ENABLE_SYNC_AND_GO */
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

