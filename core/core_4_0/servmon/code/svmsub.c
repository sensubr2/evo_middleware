/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmsub.c
*  Author              :  John Wood
*  Originated          :  17/01/96 16:07:21
*
*  Description         : Subtitles stream control and monitoring
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.29  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:22:30  $
*
******************************************************************************/

/*ANSI includes*/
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
#include "hdishim_demux.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "apigui.h"

/* Intermodule includes */
#include "enqutils.h"
#include "coretask.h"
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "subevent.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "plbsvm.h"
#include "si_nq.h"
#include "dfiltbuf.h"

/* Intramodule includes */
#include "svmnvram.h"
#include "svmcmpnt.h"
#include "apihdtv.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"
#include "svmsub.h"
#include "servctrl.h"

#ifdef FEATURE_DAI_SDK
#include "api_dai_sdk.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#define DVB_SUB_PAGE_INFO_DIFFERS(pcurrent_subtitles_pages, new_subtitles_pages)    \
(    ((pcurrent_subtitles_pages)->composition_page_id != (new_subtitles_pages)->composition_page_id)||\
    ((pcurrent_subtitles_pages)->ancillary_page_id != (new_subtitles_pages)->ancillary_page_id)    )

#define TTXT_SUB_PAGE_INFO_DIFFERS(pcurrent_ttxt_data, new_teletext_pages)    \
(    ((pcurrent_ttxt_data)->magazine_no != (new_teletext_pages)->magazine_no)||\
    ((pcurrent_ttxt_data)->page_no != (new_teletext_pages)->page_no)    )

#define IS_VALID_ES_PID(pid)                    ((pid != NOT_PRESENT) ? TRUE: FALSE)
#define IS_708_CC(cc_standard)                  ((cc_standard == STANDARD_CC708)  ? TRUE: FALSE)
#define IS_608_CC(cc_standard)                  ((cc_standard == STANDARD_CC608)  ? TRUE: FALSE)
#define IS_DVB_SUBTITLE(sub_standard)           ((sub_standard == STANDARD_DVB_SUBTITLE)  ? TRUE:FALSE)
#define IS_TTXT_SUBTITLE(sub_standard)          ((sub_standard == STANDARD_TXT_SUBTITLE)  ? TRUE:FALSE)
#define IS_SCTE_SUBTITLE(sub_standard)          ((sub_standard == STANDARD_SCTE_SUBTITLE) ? TRUE:FALSE)
#define IS_TTML_SUBTITLE(sub_standard)          ((sub_standard == STANDARD_TTML_SUBTITLE) ? TRUE:FALSE)

/* Validation of the Subtitle pid with the corresponding display standard */
#define IS_VALID_SUB_PID(display_std, dvb_sub_pid, ttx_sub_pid, scte_sub_pid,ttml_sub_pid)(   \
    ((IS_DVB_SUBTITLE(display_std)) && IS_VALID_ES_PID(dvb_sub_pid))             \
    ||                                                                           \
    ((IS_TTXT_SUBTITLE(display_std)) && IS_VALID_ES_PID(ttx_sub_pid))            \
    ||                                                                           \
    ((IS_SCTE_SUBTITLE(display_std)) && IS_VALID_ES_PID(scte_sub_pid))           \
    ||                                                                           \
    ((IS_TTML_SUBTITLE(display_std)) && IS_VALID_ES_PID(ttml_sub_pid))           \
    )                                                                            \

#ifdef CLOSED_CAPTIONS_USED
#define CC1_LANG      (('C' << 16) | ('C' << 8) | ('1'))
#define CC2_LANG      (('C' << 16) | ('C' << 8) | ('2'))
#define CC3_LANG      (('C' << 16) | ('C' << 8) | ('3'))
#define CC4_LANG      (('C' << 16) | ('C' << 8) | ('4'))
#endif /* CLOSED_CAPTIONS_USED */

#ifdef ENABLE_SUBT_SUPPORT
/* Function Prototypes */
static BOOLEAN IsValidSubLangStandard(SUBTITLE_STANDARD standard);

static STATUS GetSubtitleInfo( MODULE *  subtitle_module,
                                LANG_PREF pref_level,
                                SUBTITLE_STANDARD * subtitle_standard,
                                SUB_TYPE * sub_type
                               );

static void ExtractSubtitlesPid( MODULE * subtitle_module,
                                   LANG_PREF pref_level,
                                   UBYTE num_pmt_elem,
                                   PMT_COMPONENT_DATA * subtitle_data,
                                   PMT_SUBTITLE_DATA  * dvb_selected_sub,
                                   PMT_SUBTITLE_DATA  * txt_selected_sub,
                                   PMT_SUBTITLE_DATA  * scte_selected_sub,
                                   PMT_SUBTITLE_DATA  * ttml_selected_sub
                                 );

static void GetSelectedSubtitleType( SUBTITLE_STANDARD sub_standard,
                                         UBYTE subtitle_type,
                                         SUB_TYPE * selected_subtitle_type
                                       );

static SUBTITLE_TYPE_MATCH FindMatchBasedOnStandardAndSubType( UBYTE subtitle_type,
                                                               SUBTITLE_COMP_TYPE sub_comp_type,
                                                               ASPECT_RATIOS aspect_ratio,
                                                               SUBTITLE_STANDARD user_selected_subtitle_standard,
                                                               SUB_TYPE user_selected_sub_type
                                                             );

static SUBTITLE_TYPE_MATCH FindMatchBasedOnStandard( UBYTE subtitle_type,
                                                     SUBTITLE_COMP_TYPE sub_comp_type,
                                                     ASPECT_RATIOS aspect_ratio,
                                                     SUBTITLE_STANDARD user_selected_subtitle_standard
                                                   );

static SUBTITLE_TYPE_MATCH FindMatchBasedOnSubType( UBYTE subtitle_type,
                                                    SUBTITLE_COMP_TYPE sub_comp_type,
                                                    ASPECT_RATIOS aspect_ratio,
                                                    SUB_TYPE user_selected_sub_type
                                                  );



static BOOLEAN IsSubtitleEnabled(LANG_PREF pref_level);

static void UpdateSubtitlePrefType(SUBTITLE_TYPE_PREF sub_type_pref);

static void EnquireSubtitleTypePreference(SUBTITLE_TYPE_PREF *sub_type_pref);

static BOOLEAN DVBSubtitleAspectRatioMatch (UBYTE subtitle_type ,ASPECT_RATIOS aspect_ratio);

static BOOLEAN IsDVBSubtitleNormal(UBYTE subtitle_type);

static BOOLEAN IsDVBSubtitleHOH(UBYTE subtitle_type);

static BOOLEAN IsTTXTSubtitleHOH(UBYTE subtitle_type);

static BOOLEAN IsTTXTSubtitleNormal(UBYTE subtitle_type);
static BOOLEAN IsTTMLSubtitleHOH(UBYTE subtitle_type);
static BOOLEAN IsTTMLSubtitleNormal(UBYTE subtitle_type);

static void GetVideoAspectRatio(ASPECT_RATIOS *aspect_ratio);

static SUBTITLE_TYPE_MATCH SubtitleTypePrefMatch(UBYTE subtitle_type,
                                                    SUBTITLE_COMP_TYPE sub_comp_type,
                                                    BOOLEAN is_override_language,
                                                    SUBTITLE_TYPE_PREF sub_type_pref,
                                                    ASPECT_RATIOS aspect_ratio);

/* subtitles language related Global Data */
static SUBTITLE_USER_PREF subtitle_user_pref = PREF_ENABLE_NONE;
/*** CQ794569 ***/
static UBYTE f_cmp_subtitle = CMP_INVALID_SUBTITLE;
static SUBTITLE_TYPE_PREF f_sub_type_pref = SUB_TYPE_NONE;

/* Externed variables and functions */
extern OS_EVENT *SDF_EV_QUEUE;

extern STATUS PlbGetFileSpeed(XCONNECTION xconnection, LONG *speed);

#ifdef ENABLE_MEDIA_GATEWAY
extern STATUS SendPMTLangToCD(XCONNECTION xconnection,
                           ULONG comp_type,
                           void *comp_info,
                           ISO639 current_lang_info,
                           UBYTE total_num);
#endif

#endif /* ENABLE_SUBT_SUPPORT */

#ifdef ENABLE_SUBT_SUPPORT
extern STATUS smccStartDecoding(MODULE *self);
extern STATUS smccStopDecoding(MODULE *self);
#endif


#ifdef CLOSED_CAPTIONS_USED
static STATUS GetClosedCaptionServiceId( MODULE * sub_module,
                                              LANG_PREF pref_level,
                                              UBYTE no_of_cc_pmt_elements_available,
                                              SUBTITLE_STANDARD standard,
                                              EXTRA_CLOSED_CAPTION_STREAM_DATA * cc_selected_data,
                                              PMT_CLOSED_CAPTION_DATA * cc_pmt_data
                                            );
static BOOLEAN IsClosedCaptionEnabled(LANG_PREF pref_level);
#endif

static void GetSubtitlesPid(MODULE *self, USHORT service_id, USHORT *es_pid);
static STATUS SendSubtitlesEnable(MODULE *self);
static STATUS SendSubtitlesDisable(MODULE *self);
static HDI_STATUS SetSubtitlePid(MODULE *self);

#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
static STATUS SendSubtitlesStop(MODULE *self);
static STATUS SendSubtitlesStart(MODULE *self);
static STATUS SendSubtitlesBufferedStatus(MODULE *self, BOOLEAN buffered_status);
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */

/* SUBTITLE Module Data*/
static struct ComponentControl f_subtitles_control =
{
    SetSubtitlePid,
    SendSubtitlesEnable,
    SendSubtitlesDisable,
    IsPidValidModule
};

static struct UpdateMethods f_update_subtitles_methods[XC_MAX_NUM_CONSUMERS];
static struct ModuleMethods f_subtitles_methods[XC_MAX_NUM_CONSUMERS];
static LANGUAGE_DATA f_subtitles_language_data[XC_MAX_NUM_CONSUMERS];
static struct SubtitlesData f_subtitles_data[XC_MAX_NUM_CONSUMERS];

static MODULE f_subtitles_module[XC_MAX_NUM_CONSUMERS];

#ifdef CORE_FUTURE_USE
/*******************************************************************************
 *
 *  Function Name : GetLogoPid
 *  Description   : Get Logo ES pid from PMT
 *
 *  Parameters    : Subtitle module and present service id
 *  Changes       : *es_pid, *ca_desc
 *  Returns       : None.
 *
 ******************************************************************************/

static void GetLogoPid(MODULE *self, USHORT service_id, USHORT *es_pid)
{
    EXTRA_DVB_SUBTITLES_STREAM_DATA  page_info;
    struct SubtitlesData *psubtitles_data;

    if (ExtractLogoPid(service_id, es_pid, self->pdc->cons.pcc->xconnection) == OK)
    {
        psubtitles_data = self->extra_module_data.subtitles_data;

        page_info.composition_page_id = page_info.ancillary_page_id = psubtitles_data->logo_id;

        if (DVB_SUB_PAGE_INFO_DIFFERS(&psubtitles_data->page_info.stream_data.dvb, &page_info))
        {
            /* copy contents of temp buffer */
         psubtitles_data->page_info.stream_data.dvb = page_info;

            /* force update in UpdatePids by setting self->current_es_pid to NOT_PRESENT */
            self->current_es_pid = NOT_PRESENT;
        }
    }
}
#endif /* CORE_FUTURE_USE */

/*******************************************************************************
 *
 *  Function Name : GetSVMSubtitleModule
 *  Description   : Returns pointer to Subtitle module corresponding to module_indx
 *  Arguments     : module_indx
 *  Modifies      : None
 *  Returns       : MODULE *
 *
 ******************************************************************************/
MODULE * GetSVMSubtitleModule (UBYTE module_indx)
{
	/* This interface shall only be called during svmtask init*/
	MODULE *subtitle_module = NULL;

	if(module_indx < XC_MAX_NUM_CONSUMERS)
	{
		subtitle_module = &f_subtitles_module[module_indx];
	}
	return subtitle_module;
}

/*******************************************************************************
 *
 *  Function Name : InitSVMSubtitleModule
 *  Description   : Used to initialise Subtitle module in SVM
 *  Arguments     : None
 *  Modifies      : f_subtitles_module
 *  Returns       : Nothing
 *
 ******************************************************************************/
void InitSVMSubtitleModule(void)
{
    UBYTE module_indx;
    BOOLEAN display_subtitles;

    LANGUAGE_DATA subtitles_lang_data =
{
    {NULL_LANGUAGE},
    DEFAULT_LANG,
    {STANDARD_NONE, SUBTITLE_TYPE_NONE},
    {NULL_LANGUAGE},
    COMPONENT_OVERRIDE_SELECTION_NONE,
    {INVALID_LANGUAGE_INDEX}
};

    /*Read Subtitle display state from NVRAM*/
    if(GetNVSubtitlesState(&display_subtitles) != OK)
    {
        display_subtitles = FALSE;
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "InitSVMSubtitleModule", "Failed to read subtitles state from NVRAM - defaulting to FALSE"));
    }

    for (module_indx= 0; module_indx< XC_MAX_NUM_CONSUMERS; module_indx++)
    {

        /*Populate Subtitle Data in Subtitle module structure*/
        f_subtitles_language_data[module_indx]  = subtitles_lang_data;
        memset (&f_subtitles_data[module_indx].page_info, 0x00, sizeof (EXTRA_SUBTITLES_STREAM_DATA));
        f_subtitles_data[module_indx].display_subtitles = display_subtitles;
        f_subtitles_data[module_indx].sdf_state         = SDF_DISABLED;
        f_subtitles_data[module_indx].retain_subtitle_off = FALSE;
        f_subtitles_data[module_indx].logo_id           = 0;
        f_subtitles_data[module_indx].language_data     = &f_subtitles_language_data[module_indx];
        f_subtitles_module[module_indx].extra_module_data.subtitles_data= &f_subtitles_data[module_indx];

        /*Populate Subtitle methods in Subtitle module structure*/
        f_update_subtitles_methods[module_indx].Pids    = UpdatePid;
        f_update_subtitles_methods[module_indx].pids.GetDefault     = GetSubtitlesPid;
        f_update_subtitles_methods[module_indx].pids.Get            = GetSubtitlesPid;
        f_subtitles_methods[module_indx].Disable    = DisableModule;
        f_subtitles_methods[module_indx].update     = &f_update_subtitles_methods[module_indx];
        f_subtitles_methods[module_indx].control    = &f_subtitles_control;
        f_subtitles_methods[module_indx].status     = NULL;
        f_subtitles_module[module_indx].method = &f_subtitles_methods[module_indx];


        f_subtitles_module[module_indx].type = CT_SUBTITLES;
        f_subtitles_module[module_indx].running_status = CS_NOT_RUNNING;
        f_subtitles_module[module_indx].pdc = NULL;
        f_subtitles_module[module_indx].current_es_pid = NOT_PRESENT;
        f_subtitles_module[module_indx].waiting_running_timeout = 0;
        f_subtitles_module[module_indx].stream_type = STREAM_PRIVATE_DATA;
        f_subtitles_module[module_indx].component_tag = 0;
        f_subtitles_module[module_indx].api_component_enabled = (UBYTE)TRUE;
        f_subtitles_module[module_indx].timer_id = NULL_TIMER;
    }
}

static HDI_STATUS SetSubtitlePid(MODULE *self)
{
#ifdef ENABLE_TTML_SUBTITLES
    ESDESC es_desc;
    HDI_STATUS status;
    UBYTE stream_type;
    UBYTE aac_type_byte;
    UBYTE ac3_type = 0;
    SDF_PL_TTML_SERVICE_CHANGE ttml_payload = { 0 };
    CORE_CONNECTION  *pcc = self->pdc->cons.pcc;

    if((XCONNTYPE_NETWORK_FILE_PLAYBACK==pcc->conn_type) &&
		(self->extra_module_data.subtitles_data->page_info.Type == CMP_TTML_SUBTITLE))
    {
        es_desc.es_pid = self->current_es_pid;
        es_desc.type = ESD_SUBTITLE_TTML;

        STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSubtitlePid",
                                                                "Stream type[%x] ES PID[%x]",
                                                                 self->stream_type, self->current_es_pid));

        ttml_payload.pid = self->current_es_pid;
        ttml_payload.xconnection = self->pdc->cons.pcc->xconnection;
        TTML_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetSubtitlePid", "...CMP_TTML_SUBTITLE"));

        OSQEasyPostDlyLoop(&ttml_payload, sizeof(SDF_PL_TTML_SERVICE_CHANGE),
                                       SDF_EV_QUEUE, SVM_TASK, SDF_TASK,
                                       SDF_EV_SET_TTML_SUBTITLE_PID, 1, 0);

    }
    return OK;
#else
    return NOT_OK;
#endif /* ENABLE_TTML_SUBTITLES */
}

#ifdef ENABLE_SUBT_SUPPORT
/*********************************************************************
 * Function: APISuspendSubtitles

 ******************************************************************************/
 /*!
 *
 * \brief                    This function used to suspend subtitle, without updating NVRAM.
 *
 * \param[in]            NA
 *
 * \return                  OK
 *********************************************************************/
STATUS APISuspendSubtitles(void)

{
    SuspendSubtitles();
    return (OK);
}

/*********************************************************************
 * Function: APIResumeSubtitles

 ******************************************************************************/
 /*!
 *
 * \brief                    This function used to resume subtitle, without updating NVRAM.
 *
 * \param[in]            NA
 *
 * \return                  OK
 *********************************************************************/
STATUS APIResumeSubtitles(void)
{
    ResumeSubtitles();
    return (OK);
}

/***********************************************************************************
 *
 *  Function Name : GetPreferedSubtitlePid
 *
 *  Description   : Get Subtitle ES PID from PMT section
 *
 *                  Subtitle PID selection is prioritized in the following way:
 *
 *                  a) Priority 1 : Subtitle LANGUAGE match to user preferred language.
 *
 *                      - The subtitle available in the PMT should match the pref level
 *                        lang.
 *                      - When a subtitle lang matches a given language level, check
 *                        the type match (ref SUB_TYPE_MATCH) to user type pref. If
 *                        a type matche is found (anything except NO_MATCH) take it and do not
 *                        search in any other language levels.
 *                      - The only exception to the above is if the level is OVERRIDE_LANG.
 *                        Here, for a lang match, even if there is no type match (NO_MATCH), we
 *                        will still take the PID.
 *                      - For any other lang level other than Override, there should be
 *                        some type match (> NO_MATCH).
 *
 *                   b) Priority 2 : Subtitle TYPE match to user type preference.
 *
 *                      - Once the lang is matched, the type is matched to user type
 *                        preference setting (ref SUBTITLE_TYPE_PREF).
 *                      - The subtitle whose type most closely matches the user pref
 *                        setting is taken (i.e highest match value)
 *                      - In case the user preference is not set (PREF_NOT_SET), we'll
 *                        follow leagacy flow, where DVB subtitle 'type' is not validated.
 *                        (ref SubTypePrefMatch() for details determining subtitle type match)
 *
 *                   c) Priority 3 : Preference of DVB over Teletext subtitles.
 *
 *                      - If a DVB and TTXT subtitle both match the pref langauge and
 *                        have same type match value (ref. SUB_TYPE_MATCH), then the DVB
 *                        subtitle is preferred.
 *
 *                   d) Priority 4 : For DVB subtitles, match of subtitle ASPECT RATIO
 *                       to video aspect ratio (set by EPG) is preferred.
 *
 *                      - If there are multiple DVB subtitles that equally  match the pref
 *                        lang and user type preference, then the DVB subtitle that matches
 *                        the video aspect ratio is selected.(Refer DVB doc:
 *                        ETSI EN 300 468, page 34)
 *                      - If none of the DVB subtitles match the video aspect ratio,
 *                        then the first available in the stream is selected.
 *
 *
 *                  After applying all the above criteria, if a DVB PID is got from PMT, then
 *                  the corresponding composition and ancilliary IDs are updated to the
 *                  subtitle module.
 *                  If a Teletext PID is got from PMT, then the corresponding magazine and
 *                  page number is updated to the subtitle module.
 *
 *  Parameters    : IN xcon        : xconnection
 *                  IN section   :   PMT section
 *                  OUT subtitle_pid     : Subtitle PID returned.
 *
 *
 ************************************************************************************/
void GetPreferedSubtitlePid(XCONNECTION xconnection, UBYTE *section, USHORT *subtitle_pid)
{
    STATUS status                                                = NOT_OK;
    UBYTE  idx                                                   = 0;
    UBYTE  search_idx                                            = 0;
    UBYTE num_pmt_elem                                           = MAX_SUBTITLE_ELEM;
    LANG_PREF pref_level                                         = OVERRIDE_LANG;
    ISO639 LANGUAGE_NONE                                         = {{0}};
    ISO639 pref_lang                                             = {{0}};
    UBYTE num_pmt_elem_available                                 = 0;
    SUBTITLE_STANDARD selected_standard                          = STANDARD_NONE;
    SUBTITLE_STANDARD display_standard                           = STANDARD_NONE;
    SUB_CC_DISPLAY_PREF display_order                            = {{STANDARD_NONE}};
    PMT_SUBTITLE_DATA dvb_selected_sub                           = {0};
    PMT_SUBTITLE_DATA ttml_selected_sub                          = {0};
    PMT_SUBTITLE_DATA txt_selected_sub                           = {0};
    PMT_SUBTITLE_DATA scte_selected_sub                          = {0};
    SUB_TYPE user_selected_sub_type                              = SUBTITLE_TYPE_NONE;
    SUBTITLE_STANDARD user_selected_subtitle_standard            = STANDARD_NONE;
    UBYTE no_of_cc_pmt_element                                   = MAX_CLOSED_CAPTION_ELEM;
    PMT_COMPONENT_DATA subtitle_data[MAX_SUBTITLE_ELEM]          = {0};
    PMT_CLOSED_CAPTION_DATA cc_pmt_data[MAX_CLOSED_CAPTION_ELEM] = {0};
    BOOLEAN is_sub_enabled                                       = FALSE;
    MODULE * subtitle_module                                     = NULL;
    CORE_CONNECTION   *pcc                                       = NULL;
    XC_DECODER_CONSUMER *dec_cons                                = NULL;
#ifdef CLOSED_CAPTIONS_USED
    EXTRA_CLOSED_CAPTION_STREAM_DATA cc_selected_data            = {0};
#endif

    do{

        if(xconnection == XCONNECTION_INVALID || section == NULL || subtitle_pid == NULL)
        {
            break;
        }

        if(XCGetCoreConnection(xconnection, &pcc) != OK)
        {
            break;
        }

        if((dec_cons = XCGetDecoderConsumer(pcc)) == NULL)
        {
            break;
        }

        if((subtitle_module = dec_cons->modules[CT_SUBTITLES]) == NULL)
        {
            break;
        }

        /*
            First extract a list of ALL available subtitles from PMT.
            We will then scan through this list and pick the subtitle
            PID that best matches the selection criteria.
          */
        memset(cc_pmt_data, 0, sizeof(cc_pmt_data));

        status = ExtractComponentInfo(section, PMT_COMPONENT_SUBTITLE,
                                        &num_pmt_elem, &num_pmt_elem_available, &no_of_cc_pmt_element,  subtitle_data, cc_pmt_data);

        if (num_pmt_elem != num_pmt_elem_available)
        {
            SUB_DBG(( CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,    \
                      "GetSubtitlesPid",                          \
                      "All subtitles are not extracted from PMT", \
                      "num subtitles extracted from PMT = %d ,    \
                       num subtitles available in PMT = %d" ,     \
                       num_pmt_elem ,num_pmt_elem_available       \
                    ));
        }

    }while(0);

    if(status == OK)
    {
        /* Get display pref from core cfg */
        CoreGetDisplayPref((void *)&display_order);

        /* Subtitle pid based on display preference */
        for (pref_level = OVERRIDE_LANG; pref_level <= DEFAULT_LANG; pref_level++)
        {
            /* If subtitle language is selected as off/none from player banner and do Live-Pause,
               Restart playback & catch-up to Live on same channel, subtitle should be
               retained as off/none */
            if (subtitle_module->extra_module_data.subtitles_data->retain_subtitle_off == TRUE)
            {
                /* Set core config param ENABLE_INTERACTIVE_APPS_SUBTITLES as FALSE to retain
                   subtitle language off, if advance override language is selected as OFF */
                APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES, (TAG)FALSE);
                /* Reset this variable, so that during channel change subtitle will be decoding as
                   per the preference level */
                subtitle_module->extra_module_data.subtitles_data->retain_subtitle_off = FALSE;
                break;
            }

            pref_lang = LANGUAGE_NONE;

            if (pref_level != DEFAULT_LANG)
            {
                /*Find the language for the preference level.*/
                EnquirePreferenceLanguage(subtitle_module, pref_level, &pref_lang);
                if (TRUE == LanguageEquivalent(&pref_lang, &LANGUAGE_NONE))
                {
                    /*
                    *preference level contains an invalid language
                    *so skip to next level
                    */
                    continue;
                }
            }
            else if(DisableSubtitlesInDefaultLang() == TRUE)
            {
                /*
                * Some projects doesn't want the subtitles to be displayed in the
                * default language.In those cases, we dont need to start decoding of the Subtitles
                */
                break;
            }

            dvb_selected_sub.pid = NOT_PRESENT;
            ttml_selected_sub.pid = NOT_PRESENT;
            txt_selected_sub.pid  = NOT_PRESENT;
            scte_selected_sub.pid = NOT_PRESENT;

            if (pref_level == OVERRIDE_LANG)
            {
                /* Get subtitle standard and subtitle type for specified pref */
               (void)GetSubtitleInfo( subtitle_module,
                                      pref_level,
                                      &user_selected_subtitle_standard,
                                      &user_selected_sub_type);

                if (IsValidSubLangStandard(user_selected_subtitle_standard))
                {
                    /* Override Language Standard is not none */
                   for (idx = 0; idx < (UBYTE)MAX_STANDARD; idx++)
                   {
                       if (user_selected_subtitle_standard == display_order.display_pref[idx])
                       {
                           search_idx = idx;
                           break;
                       }
                   }
                }
            }
            is_sub_enabled = IsSubtitleEnabled(pref_level);

            /* Extract subtitle pid for the specified pref lang */
            if (is_sub_enabled)
            {
                ExtractSubtitlesPid( subtitle_module,
                                     pref_level,
                                     num_pmt_elem,
                                     &subtitle_data[0],
                                     &dvb_selected_sub,
                                     &txt_selected_sub,
                                     &scte_selected_sub,
                                     &ttml_selected_sub
                                   );
            }

            if (OVERRIDE_LANG == pref_level)
            {
                display_standard  = display_order.display_pref[search_idx];
                /* Check if a Valid Subtitle PID is present with user_selected_subtitle_standard */
                if (IS_VALID_SUB_PID(display_standard, dvb_selected_sub.pid, txt_selected_sub.pid, scte_selected_sub.pid,ttml_selected_sub.pid))
                {
                    selected_standard = display_standard;
                }
#ifdef CLOSED_CAPTIONS_USED
                else
                {
                    if (IsClosedCaptionEnabled(pref_level) &&
                        (OK == GetClosedCaptionServiceId( subtitle_module,
                                                            pref_level,
                                                            no_of_cc_pmt_element,
                                                            display_standard,
                                                            &cc_selected_data,
                                                            cc_pmt_data
                                                          )))
                    {
                        selected_standard = display_standard;
                    }
                }
#endif
            }

            /* If either pref_level is not overridden or in overridden none match */

            for (idx = 0; (idx < (UBYTE)MAX_STANDARD) && (STANDARD_NONE == selected_standard); idx++)
            {
                display_standard  = display_order.display_pref[idx];
                if (STANDARD_NONE == display_standard)
                {
                    /* Display preference is none */
                    break;
                }
                switch (display_standard)
                {
                    case STANDARD_TTML_SUBTITLE:
                    case STANDARD_DVB_SUBTITLE:
                    case STANDARD_TXT_SUBTITLE:
                    case STANDARD_SCTE_SUBTITLE:
                    {
                        if (is_sub_enabled)
                        {
                            if(IS_VALID_SUB_PID(display_standard, dvb_selected_sub.pid, txt_selected_sub.pid, scte_selected_sub.pid,ttml_selected_sub.pid))
                            {
                                selected_standard = display_standard;
                            }
                        }
                    }
                    break;
#ifdef CLOSED_CAPTIONS_USED
                    case STANDARD_CC608:
                    case STANDARD_CC708:
                    {
                        if (IsClosedCaptionEnabled(pref_level))
                        {
                            status = GetClosedCaptionServiceId( subtitle_module,
                                                                pref_level,
                                                                no_of_cc_pmt_element,
                                                                display_standard,
                                                                &cc_selected_data,
                                                                cc_pmt_data
                                                              );
                            if (OK == status)
                            {
                               selected_standard = display_standard;
                            }
                        }
                    }
                    break;
#endif
                    default:
                    /* Should not come here */
                    break;
                }
            }

            if (STANDARD_NONE != selected_standard)
            {
                break;
            }
        }

        switch (selected_standard)
        {
            case STANDARD_DVB_SUBTITLE:
                *subtitle_pid = dvb_selected_sub.pid;
            break;
            case STANDARD_TXT_SUBTITLE:
                *subtitle_pid = txt_selected_sub.pid;
            break;
            case STANDARD_TTML_SUBTITLE:
                *subtitle_pid = ttml_selected_sub.pid;
            break;
            case STANDARD_SCTE_SUBTITLE:
                *subtitle_pid = scte_selected_sub.pid;
            break;
#ifdef CLOSED_CAPTIONS_USED
            case STANDARD_CC608:
            case STANDARD_CC708:
                *subtitle_pid = subtitle_module->pdc->modules[CT_VIDEO]->current_es_pid;
            break;
#endif
            default:
            {
#ifdef CLOSED_CAPTIONS_USED
                /* If Closed caption is enabled then select CC1 */
                if(IsClosedCaptionEnabled(DEFAULT_LANG))
                {
                    *subtitle_pid = subtitle_module->pdc->modules[CT_VIDEO]->current_es_pid;
                }
#endif
                *subtitle_pid = NOT_PRESENT;
            }
            break;
        }
    }

}

/***********************************************************************************
 *
 *  Function Name : GetSubtitlesPid
 *
 *  Description   : Get Subtitle ES PID from PMT
 *
 *                  Subtitle PID selection is prioritized in the following way:
 *
 *                  a) Priority 1 : Subtitle LANGUAGE match to user preferred language.
 *
 *                      - The subtitle available in the PMT should match the pref level
 *                        lang.
 *                      - When a subtitle lang matches a given language level, check
 *                        the type match (ref SUB_TYPE_MATCH) to user type pref. If
 *                        a type matche is found (anything except NO_MATCH) take it and do not
 *                        search in any other language levels.
 *                      - The only exception to the above is if the level is OVERRIDE_LANG.
 *                        Here, for a lang match, even if there is no type match (NO_MATCH), we
 *                        will still take the PID.
 *                      - For any other lang level other than Override, there should be
 *                        some type match (> NO_MATCH).
 *
 *                   b) Priority 2 : Subtitle TYPE match to user type preference.
 *
 *                      - Once the lang is matched, the type is matched to user type
 *                        preference setting (ref SUBTITLE_TYPE_PREF).
 *                      - The subtitle whose type most closely matches the user pref
 *                        setting is taken (i.e highest match value)
 *                      - In case the user preference is not set (PREF_NOT_SET), we'll
 *                        follow leagacy flow, where DVB subtitle 'type' is not validated.
 *                        (ref SubTypePrefMatch() for details determining subtitle type match)
 *
 *                   c) Priority 3 : Preference of DVB over Teletext subtitles.
 *
 *                      - If a DVB and TTXT subtitle both match the pref langauge and
 *                        have same type match value (ref. SUB_TYPE_MATCH), then the DVB
 *                        subtitle is preferred.
 *
 *                   d) Priority 4 : For DVB subtitles, match of subtitle ASPECT RATIO
 *                       to video aspect ratio (set by EPG) is preferred.
 *
 *                      - If there are multiple DVB subtitles that equally  match the pref
 *                        lang and user type preference, then the DVB subtitle that matches
 *                        the video aspect ratio is selected.(Refer DVB doc:
 *                        ETSI EN 300 468, page 34)
 *                      - If none of the DVB subtitles match the video aspect ratio,
 *                        then the first available in the stream is selected.
 *
 *
 *                  After applying all the above criteria, if a DVB PID is got from PMT, then
 *                  the corresponding composition and ancilliary IDs are updated to the
 *                  subtitle module.
 *                  If a Teletext PID is got from PMT, then the corresponding magazine and
 *                  page number is updated to the subtitle module.
 *
 *  Parameters    : IN self        : Subtitle module
 *                  IN service_id  : current service id
 *                  OUT es_pid     : Subtitle PID returned.
 *
 *
 ************************************************************************************/
static void GetSubtitlesPid( MODULE * subtitle_module,
                               USHORT   service_id,
                               USHORT * es_pid
                             )
{
    STATUS status                                                = OK;
    UBYTE  idx                                                   = 0;
    UBYTE  search_idx                                            = 0;
    UBYTE num_pmt_elem                                           = MAX_SUBTITLE_ELEM;
    LANG_PREF pref_level                                         = OVERRIDE_LANG;
    ISO639 LANGUAGE_NONE                                         = {{0}};
    ISO639 selected_lang                                         = {{0}};
    ISO639 pref_lang                                             = {{0}};
    UBYTE num_pmt_elem_available                                 = 0;
    SUBTITLE_STANDARD selected_standard                          = STANDARD_NONE;
    SUBTITLE_STANDARD display_standard                           = STANDARD_NONE;
    SUB_CC_DISPLAY_PREF display_order                            = {{STANDARD_NONE}};
    PMT_SUBTITLE_DATA dvb_selected_sub                           = {0};
    PMT_SUBTITLE_DATA ttml_selected_sub                           = {0};
    PMT_SUBTITLE_DATA txt_selected_sub                           = {0};
    PMT_SUBTITLE_DATA scte_selected_sub                          = {0};
    EXTRA_SUBTITLES_STREAM_DATA * pmt_selected_sub               = NULL;
    SUB_TYPE user_selected_sub_type                              = SUBTITLE_TYPE_NONE;
    SUBTITLE_STANDARD user_selected_subtitle_standard            = STANDARD_NONE;
    UBYTE no_of_cc_pmt_element                                   = MAX_CLOSED_CAPTION_ELEM;
    SUBTITLE_INFO selected_subtitle_info                         = {STANDARD_NONE, SUBTITLE_TYPE_NONE};
    PMT_COMPONENT_DATA subtitle_data[MAX_SUBTITLE_ELEM];
    PMT_CLOSED_CAPTION_DATA cc_pmt_data[MAX_CLOSED_CAPTION_ELEM];
    BOOLEAN is_sub_enabled = FALSE;
    LANGUAGE_DATA *lang_data;

#ifdef CLOSED_CAPTIONS_USED
    EXTRA_CLOSED_CAPTION_STREAM_DATA cc_selected_data = {0};
#endif

    lang_data = subtitle_module->extra_module_data.subtitles_data->language_data;

    SetAdvanceOverrideLanguageToModule(subtitle_module);

#if defined (ENABLE_SYNC_AND_GO) && defined (ENABLE_MEDIA_GATEWAY)
        if (subtitle_module->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
        {
            if (SetTranscodeResumeLanguage(subtitle_module->pdc->cons.pcc->xconnection, subtitle_module->type,lang_data) != OK)
            {
                SUB_DBG(( CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSubtitlesPid",
                           "Failed to set the Transcode resume language !!!"));
            }
        }
#endif /* ENABLE_SYNC_AND_GO & ENABLE_MEDIA_GATEWAY*/

    /*
            First extract a list of ALL available subtitles from PMT.
            We will then scan through this list and pick the subtitle
            PID that best matches the selection criteria.
      */
    memset(cc_pmt_data, 0, sizeof(cc_pmt_data));
    status = GetSubtitlePidList( service_id,
                                 subtitle_module->pdc->cons.pcc->xconnection,
                                 &num_pmt_elem, &num_pmt_elem_available,
                                 &no_of_cc_pmt_element,
                                 subtitle_data,
                                 cc_pmt_data
                               );
    if (OK != status)
    {
        SUB_DBG(( CORE_SEVERITY_LOW_REPORT, \
                  INS_FILE_LINE,            \
                  "GetSubtitlesPid",        \
                  "Could not lock PMT!"     \
                ));
        return;
    }

    if (num_pmt_elem != num_pmt_elem_available)
    {
        SUB_DBG(( CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,    \
                  "GetSubtitlesPid",                          \
                  "All subtitles are not extracted from PMT", \
                  "num subtitles extracted from PMT = %d ,    \
                   num subtitles available in PMT = %d" ,     \
                   num_pmt_elem ,num_pmt_elem_available       \
                ));
    }

    pmt_selected_sub = &subtitle_module->extra_module_data.subtitles_data->page_info;

    /* Get display pref from core cfg */
    CoreGetDisplayPref((void *)&display_order);

    /* Subtitle pid based on display preference */
    for (pref_level = OVERRIDE_LANG; pref_level <= DEFAULT_LANG; pref_level++)
    {
        /* If subtitle language is selected as off/none from player banner and do Live-Pause,
           Restart playback & catch-up to Live on same channel, subtitle should be
           retained as off/none */
        if (subtitle_module->extra_module_data.subtitles_data->retain_subtitle_off == TRUE)
        {
            /* Set core config param ENABLE_INTERACTIVE_APPS_SUBTITLES as FALSE to retain
               subtitle language off, if advance override language is selected as OFF */
            APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES, (TAG)FALSE);
            /* Reset this variable, so that during channel change subtitle will be decoding as
               per the preference level */
            subtitle_module->extra_module_data.subtitles_data->retain_subtitle_off = FALSE;
            break;
        }

        pref_lang = LANGUAGE_NONE;

        if (DEFAULT_LANG != pref_level)
        {
            /*Find the language for the preference level.*/
            EnquirePreferenceLanguage(subtitle_module, pref_level, &pref_lang);
            if (TRUE == LanguageEquivalent(&pref_lang, &LANGUAGE_NONE))
            {
                /*
                                preference level contains an invalid language
                                so skip to next level
                            */
                continue;
            }
        }
        else if(DisableSubtitlesInDefaultLang())
        {
            /*
                       * Some projects doesn't want the subtitles to be displayed in the
                       * default language.In those cases, we dont need to start decoding of the Subtitles
                       */
            break;
        }

        dvb_selected_sub.pid = NOT_PRESENT;
	 ttml_selected_sub.pid = NOT_PRESENT;
        txt_selected_sub.pid  = NOT_PRESENT;
        scte_selected_sub.pid = NOT_PRESENT;

        if (pref_level == OVERRIDE_LANG)
        {
            /* Get subtitle standard and subtitle type for specified pref */
           (void)GetSubtitleInfo( subtitle_module,
                                  pref_level,
                                  &user_selected_subtitle_standard,
                                  &user_selected_sub_type
                                );
            if (IsValidSubLangStandard(user_selected_subtitle_standard))
            {
                /* Override Language Standard is not none */
               for (idx = 0; idx < (UBYTE)MAX_STANDARD; idx++)
               {
                   if (user_selected_subtitle_standard == display_order.display_pref[idx])
                   {
                       search_idx = idx;
                       break;
                   }
               }
            }
        }

        /* Extract subtitle pid for the specified pref lang */
        if (TRUE ==(is_sub_enabled = IsSubtitleEnabled(pref_level)))
        {
            ExtractSubtitlesPid( subtitle_module,
                                 pref_level,
                                 num_pmt_elem,
                                 &subtitle_data[0],
                                 &dvb_selected_sub,
                                 &txt_selected_sub,
                                 &scte_selected_sub,
                                 &ttml_selected_sub
                               );
        }

        if (OVERRIDE_LANG == pref_level)
        {
            display_standard  = display_order.display_pref[search_idx];
            /* Check if a Valid Subtitle PID is present with user_selected_subtitle_standard */
            if (IS_VALID_SUB_PID(display_standard, dvb_selected_sub.pid, txt_selected_sub.pid, scte_selected_sub.pid,ttml_selected_sub.pid))
            {
                selected_standard = display_standard;
            }
#ifdef CLOSED_CAPTIONS_USED
            else
            {
                if (IsClosedCaptionEnabled(pref_level) &&
                    (OK == GetClosedCaptionServiceId( subtitle_module,
                                                        pref_level,
                                                        no_of_cc_pmt_element,
                                                        display_standard,
                                                        &cc_selected_data,
                                                        cc_pmt_data
                                                      )))
                {
                    selected_standard = display_standard;
                }
            }
#endif
        }

        /* If either pref_level is not overridden or in overridden none match */

        for (idx = 0; (idx < (UBYTE)MAX_STANDARD) && (STANDARD_NONE == selected_standard); idx++)
        {
            display_standard  = display_order.display_pref[idx];
            if (STANDARD_NONE == display_standard)
            {
                /* Display preference is none */
                break;
            }
            switch (display_standard)
            {
                case STANDARD_TTML_SUBTITLE:
                case STANDARD_DVB_SUBTITLE:
                case STANDARD_TXT_SUBTITLE:
                case STANDARD_SCTE_SUBTITLE:
                {
                    if (is_sub_enabled)
                    {
                        if(IS_VALID_SUB_PID(display_standard, dvb_selected_sub.pid, txt_selected_sub.pid, scte_selected_sub.pid,ttml_selected_sub.pid))
                        {
                            selected_standard = display_standard;
                        }
                    }
                }
                break;
#ifdef CLOSED_CAPTIONS_USED
                case STANDARD_CC608:
                case STANDARD_CC708:
                {
                    if (IsClosedCaptionEnabled(pref_level))
                    {
                        status = GetClosedCaptionServiceId( subtitle_module,
                                                            pref_level,
                                                            no_of_cc_pmt_element,
                                                            display_standard,
                                                            &cc_selected_data,
                                                            cc_pmt_data
                                                          );
                        if (OK == status)
                        {
                           selected_standard = display_standard;
                        }
                    }
                }
                break;
#endif
                default:
                /* Should not come here */
                break;
            }
        }

        if (STANDARD_NONE != selected_standard)
        {
            break;
        }
    }

    switch (selected_standard)
    {
        case STANDARD_DVB_SUBTITLE:
        {
            *es_pid = dvb_selected_sub.pid;
            pmt_selected_sub->Type = CMP_DVB_SUBTITLE;
            pmt_selected_sub->subtitle_type = dvb_selected_sub.subtitle_type;
            selected_subtitle_info.standard = STANDARD_DVB_SUBTITLE;
            GetSelectedSubtitleType(STANDARD_DVB_SUBTITLE,
                                    dvb_selected_sub.subtitle_type,
                                    &selected_subtitle_info.sub_type);
            /* Notify Lang to Application */
            BinaryToIso639(dvb_selected_sub.language, &selected_lang);
            UpdateCurrentLanguageData(subtitle_module, pref_level, selected_lang, selected_subtitle_info);
            if(DVB_SUB_PAGE_INFO_DIFFERS( &dvb_selected_sub.subtitle_detail.dvb,
                                            &pmt_selected_sub->stream_data.dvb )
                                        )
            {
                /* copy contents to self */
                memcpy( &pmt_selected_sub->stream_data.dvb,
                        &dvb_selected_sub.subtitle_detail.dvb,
                        sizeof(EXTRA_DVB_SUBTITLES_STREAM_DATA)
                      );
                /*
                                force update in UpdatePids by setting
                                self->current_es_pid to NOT_PRESENT
                            */
                subtitle_module->current_es_pid = NOT_PRESENT;
            }
        }
        break;
        case STANDARD_TXT_SUBTITLE:
        {
            /* Copy TXT subtitle data */
            *es_pid = txt_selected_sub.pid;
            pmt_selected_sub->Type          = CMP_TTXT_SUBTITLE;
            pmt_selected_sub->subtitle_type = txt_selected_sub.subtitle_type;
            selected_subtitle_info.standard = STANDARD_TXT_SUBTITLE;
            GetSelectedSubtitleType(STANDARD_TXT_SUBTITLE,
                                    txt_selected_sub.subtitle_type,
                                    &selected_subtitle_info.sub_type);
            /* Notify Lang to Application */
            BinaryToIso639(txt_selected_sub.language, &selected_lang);
            UpdateCurrentLanguageData(subtitle_module, pref_level, selected_lang, selected_subtitle_info);

            if(TTXT_SUB_PAGE_INFO_DIFFERS( &txt_selected_sub.subtitle_detail.ttxt,
                                           &pmt_selected_sub->stream_data.ttxt )
              )
            {
                /* copy contents to self*/
                memcpy( &pmt_selected_sub->stream_data.ttxt,
                        &txt_selected_sub.subtitle_detail.ttxt,
                        sizeof(EXTRA_TELETEXT_SUBTITLES_STREAM_DATA)
                      );
               /*
                               Force update in UpdatePids by setting
                               self->current_es_pid to NOT_PRESENT
                           */
                subtitle_module->current_es_pid = NOT_PRESENT;
            }
        }
        break;
        case STANDARD_TTML_SUBTITLE:
        {
            /* Copy SCTE subtitle data */
            *es_pid = ttml_selected_sub.pid;
            pmt_selected_sub->Type          = CMP_TTML_SUBTITLE;
            pmt_selected_sub->subtitle_type = ttml_selected_sub.subtitle_type;
            selected_subtitle_info.standard = STANDARD_TTML_SUBTITLE;

            GetSelectedSubtitleType(STANDARD_TTML_SUBTITLE,
                                    ttml_selected_sub.subtitle_type,
                                    &selected_subtitle_info.sub_type);

            /* Notify Lang to Application */
            BinaryToIso639(ttml_selected_sub.language, &selected_lang);
            UpdateCurrentLanguageData(subtitle_module, pref_level, selected_lang, selected_subtitle_info);
        }
        break;

        case STANDARD_SCTE_SUBTITLE:
        {
            /* Copy SCTE subtitle data */
            *es_pid = scte_selected_sub.pid;
            pmt_selected_sub->Type          = CMP_SCTE_SUBTITLE;
            pmt_selected_sub->subtitle_type = scte_selected_sub.subtitle_type;
            selected_subtitle_info.standard = STANDARD_SCTE_SUBTITLE;
            selected_subtitle_info.sub_type = SUBTITLE_TYPE_NORMAL;
            /* Notify Lang to Application */
            BinaryToIso639(scte_selected_sub.language, &selected_lang);
            UpdateCurrentLanguageData(subtitle_module, pref_level, selected_lang, selected_subtitle_info);
        }
        break;
#ifdef CLOSED_CAPTIONS_USED
        case STANDARD_CC708:
        {
            /*
                         Copy CC708 subtitle data
                         1. Populate Video Pid
                         2. Populate service id
                         3. Update Language
                     */
            pmt_selected_sub->Type          = CMP_CLOSED_CAPTION_708;
            pmt_selected_sub->subtitle_type = (UBYTE)SUBTITLE_TYPE_NONE;
            pmt_selected_sub->stream_data.closed_caption.cc_service_id   = cc_selected_data.cc_service_id;
            pmt_selected_sub->stream_data.closed_caption.cc_service_type = cc_selected_data.cc_service_type;
            *es_pid = subtitle_module->pdc->modules[CT_VIDEO]->current_es_pid;
            selected_subtitle_info.standard = STANDARD_CC708;
            selected_subtitle_info.sub_type = SUBTITLE_TYPE_NONE;
            /* Notify Lang to Application */
            BinaryToIso639(cc_selected_data.cc_lang, &selected_lang);
            UpdateCurrentLanguageData(subtitle_module, pref_level, selected_lang, selected_subtitle_info);
        }
        break;
        case STANDARD_CC608:
        {
            /*
                        Copy CC608 subtitle data
                       1. Populate Video Pid
                       2. Populate service id
                       3. Update Language (i.e. CC1-CC4)
                    */
            pmt_selected_sub->Type          = CMP_CLOSED_CAPTION_608;
            pmt_selected_sub->subtitle_type = (UBYTE)SUBTITLE_TYPE_NONE;
            selected_subtitle_info.standard = STANDARD_CC608;
            selected_subtitle_info.sub_type = SUBTITLE_TYPE_NONE;
            pmt_selected_sub->stream_data.closed_caption.cc_service_id = cc_selected_data.cc_service_id;
            pmt_selected_sub->stream_data.closed_caption.cc_service_type = cc_selected_data.cc_service_type;
            *es_pid = subtitle_module->pdc->modules[CT_VIDEO]->current_es_pid;
            /* Notify Lang to Application */
            BinaryToIso639(cc_selected_data.cc_lang, &selected_lang);
            UpdateCurrentLanguageData(subtitle_module, pref_level, selected_lang, selected_subtitle_info);
        }
        break;
#endif
        default:
        {
#ifdef CLOSED_CAPTIONS_USED
            /* If Closed caption is enabled then select CC1 */
            if(IsClosedCaptionEnabled(DEFAULT_LANG))
            {
                pmt_selected_sub->Type          = CMP_CLOSED_CAPTION_608;
                pmt_selected_sub->subtitle_type = (UBYTE)SUBTITLE_TYPE_NONE;
                selected_subtitle_info.standard = STANDARD_CC608;
                selected_subtitle_info.sub_type = SUBTITLE_TYPE_NONE;
                pmt_selected_sub->stream_data.closed_caption.cc_service_id   = CC608_SERVICE_ID_1;
                pmt_selected_sub->stream_data.closed_caption.cc_service_type = CLOSED_CAPTION_SERVICE_608;
                *es_pid = subtitle_module->pdc->modules[CT_VIDEO]->current_es_pid;
                /* Notify Lang to Application */
                cc_selected_data.cc_lang = CC1_LANG;
                BinaryToIso639(cc_selected_data.cc_lang, &selected_lang);
                UpdateCurrentLanguageData(subtitle_module, pref_level, selected_lang, selected_subtitle_info);
            }
            else
            {
                *es_pid = NOT_PRESENT;
            }
#else
            *es_pid = NOT_PRESENT;
#endif
        }
        break;
    }
#ifdef ENABLE_MEDIA_GATEWAY
    if (subtitle_module->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
    {
        SendPMTLangToCD(subtitle_module->pdc->cons.pcc->xconnection,
            CT_SUBTITLES, &subtitle_data[0],
            subtitle_module->extra_module_data.subtitles_data->language_data->current_language,
            num_pmt_elem_available);
    }
#endif
}

static void GetSelectedSubtitleType( SUBTITLE_STANDARD sub_standard,
                                         UBYTE subtitle_type,
                                         SUB_TYPE * selected_subtitle_type
                                       )
{
    *selected_subtitle_type = SUBTITLE_TYPE_NONE;
    switch(sub_standard)
    {
        case STANDARD_DVB_SUBTITLE:
        {
            if (IsDVBSubtitleNormal(subtitle_type))
            {
                *selected_subtitle_type = SUBTITLE_TYPE_NORMAL;
            }
            else if (IsDVBSubtitleHOH(subtitle_type))
            {
                *selected_subtitle_type = SUBTITLE_TYPE_HARD_OF_HEARING;
            }
        }
        break;
        case STANDARD_TXT_SUBTITLE:
        {
            if (IsTTXTSubtitleNormal(subtitle_type))
            {
                *selected_subtitle_type = SUBTITLE_TYPE_NORMAL;
            }
            else if (IsTTXTSubtitleHOH(subtitle_type))
            {
                *selected_subtitle_type = SUBTITLE_TYPE_HARD_OF_HEARING;
            }
        }
        break;
        case STANDARD_TTML_SUBTITLE:
        {
            if (IsTTMLSubtitleNormal(subtitle_type))
            {
                *selected_subtitle_type = SUBTITLE_TYPE_NORMAL;
            }
            else if (IsTTMLSubtitleHOH(subtitle_type))
            {
                *selected_subtitle_type = SUBTITLE_TYPE_HARD_OF_HEARING;
            }
        }
        break;

        default:
        break;
    }
}
static void ExtractSubtitlesPid( MODULE * subtitle_module,
                                   LANG_PREF pref_level,
                                   UBYTE num_pmt_elem,
                                   PMT_COMPONENT_DATA * subtitle_data,
                                   PMT_SUBTITLE_DATA  * dvb_selected_sub,
                                   PMT_SUBTITLE_DATA  * txt_selected_sub,
                                   PMT_SUBTITLE_DATA  * scte_selected_sub,
                                   PMT_SUBTITLE_DATA  * ttml_selected_sub
                                 )
{
    BOOLEAN is_override_lang                          = FALSE;
    UBYTE count                                       = 0;
    ULONG pmt_lang                                    = 0;
    ULONG req_lang                                    = 0;
    SUBTITLE_COMP_TYPE comp_type                      = SUBTITLE_NONE;
    SUBTITLE_TYPE_PREF sub_type_pref                  = SUB_TYPE_NONE;
    SUBTITLE_TYPE_MATCH match                         = NO_MATCH;
    SUBTITLE_TYPE_MATCH dvb_sub_match                 = NO_MATCH;
    SUBTITLE_TYPE_MATCH ttml_sub_match                 = NO_MATCH;
    SUBTITLE_TYPE_MATCH txt_sub_match                 = NO_MATCH;
    SUBTITLE_TYPE_MATCH scte_sub_match                = NO_MATCH;
    SUB_TYPE user_selected_sub_type                   = SUBTITLE_TYPE_NONE;
    SUBTITLE_STANDARD user_selected_subtitle_standard = STANDARD_NONE;
    ASPECT_RATIOS aspect_ratio                        = AR4_3;
    ISO639 pref_lang                                  = {{0,0,0}};

    dvb_selected_sub->pid  = NOT_PRESENT;
    txt_selected_sub->pid  = NOT_PRESENT;
    scte_selected_sub->pid = NOT_PRESENT;

    SetAdvanceOverrideLanguageToModule(subtitle_module);

    SUB_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                           \
              "ExtractSubtitlesPid", " override language: %c%c%c",             \
              subtitle_module->extra_module_data.subtitles_data->language_data->override_language.lang[0],   \
              subtitle_module->extra_module_data.subtitles_data->language_data->override_language.lang[1],   \
              subtitle_module->extra_module_data.subtitles_data->language_data->override_language.lang[2]));

    /*
            Get the user preference for subtitle type This is set
            by the EPG through APISetSubtitleTypePreference). If it
            is set, then we need to select the subtitle PID whose type
            most closely matches the preference (ref SUBTITLE_TYPE_PREF)
       */
    EnquireSubtitleTypePreference(&sub_type_pref);

    /*
            Get the video aspect ratio. In selecting DVB subtitle PID,
            we give preference to the one that matches the video aspect
            ratio set in EPG (ref. DVB doc: ETSI EN 300 468, page 34)
            [Note: in case the aspect ratio setting is "All Ratios" then
            the below function will return 4:3]
       */
    GetVideoAspectRatio(&aspect_ratio);

    /*
            (Note: below assignment to is_override_lang will need to be changed
            for GET HOH Phase2 requirement where the override language and 'type
            (Normal/HOH)' will be set by EPG)
       */
    is_override_lang = ((pref_level == OVERRIDE_LANG)? (TRUE) : (FALSE));

    /*
            For each language level, loop through Subtitle list and:
                1. First find subtitle PIDS whose language matches the preference level lanaguage.
                2. Then compare the subtitle type with the user subtitle type preference
                   (and in case of DVB subtitles, the current video aspect ratio also). Determine the
                   kind of match obtained (ref. SUB_TYPE_MATCH )
                3. The subtitle with the highest 'match' value will be selected.
       */
    EnquirePreferenceLanguage(subtitle_module, pref_level, &pref_lang);

    /*
            Get Subtitle standard and subtitle type information
            Valid only Override Language
       */
    (void)GetSubtitleInfo( subtitle_module,
                           pref_level,
                           &user_selected_subtitle_standard,
                           &user_selected_sub_type
                         );

    for (count = 0; count < num_pmt_elem ; count++)
    {
        pmt_lang  = subtitle_data[count].comp_data.sub_data.language;
        comp_type = subtitle_data[count].comp_data.sub_data.sub_comp_type;

        Iso639ToBinary(pref_lang,&req_lang);
        if (!((TRUE  ==  LanguageMatch(pmt_lang, &pref_lang)) ||
              (0      == pref_lang.lang[0]) ||
              (TRUE   == isAlternateLanguageMatched(req_lang, pmt_lang)))
           )
        {
            /* Language Not Matched */
            continue;
        }

        if( (STANDARD_NONE == user_selected_subtitle_standard) &&
            (SUBTITLE_TYPE_NONE == user_selected_sub_type)
          )
        {
            /* Next find Type match*/
            match = SubtitleTypePrefMatch(subtitle_data[count].comp_data.sub_data.subtitle_type,
                                            comp_type,
                                            is_override_lang,
                                            sub_type_pref,
                                   aspect_ratio
                                 );
        }
        else if( (STANDARD_NONE != user_selected_subtitle_standard) &&
                 (SUBTITLE_TYPE_NONE != user_selected_sub_type)
                             )
        {
            /* Find Match based on standard and subtitle type */
            match = FindMatchBasedOnStandardAndSubType( subtitle_data[count].comp_data.sub_data.subtitle_type,
                                                        comp_type,
                                                        aspect_ratio,
                                                        user_selected_subtitle_standard,
                                                        user_selected_sub_type
                                                      );
        }
        else if( (STANDARD_NONE != user_selected_subtitle_standard) &&
                 (SUBTITLE_TYPE_NONE == user_selected_sub_type)
                           )
        {
            /* Find Match based on standard */
            match = FindMatchBasedOnStandard( subtitle_data[count].comp_data.sub_data.subtitle_type,
                                              comp_type,
                                              aspect_ratio,
                                              user_selected_subtitle_standard
                                            );
        }
        else
        {
            /* Find Match based on subtitle type */
            match = FindMatchBasedOnSubType ( subtitle_data[count].comp_data.sub_data.subtitle_type,
                                              comp_type,
                                              aspect_ratio,
                                              user_selected_sub_type
                                            );
        }

        switch (comp_type)
        {
           case SUBTITLE_TTML:
	    {
                if( (match > ttml_sub_match)     ||
                    ((NO_MATCH == match)        &&
                     (TRUE == is_override_lang) &&
                     (NOT_PRESENT == ttml_selected_sub->pid))
                  )
                {
                    SUB_DBG(( CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,                  \
                              "ExtractSubtitlesPid", "Selecting/Overriding ttml PID: %d",    \
                              "previous match= %d , new match= %d",                     \
                              subtitle_data[count].comp_data.sub_data.pid,              \
                              ttml_sub_match, match                                      \
                           ));

                    memcpy( ttml_selected_sub,
                            &subtitle_data[count].comp_data.sub_data,
                            sizeof(PMT_SUBTITLE_DATA)
                          );
                            ttml_sub_match = match;
                }
            }
            break;
            case SUBTITLE_DVB:
            {
                /*
                                Found a DVB subtitle type match.
                            Override a previous selection only if
                            1. we find a better match.
                            2. it is the override language and no match has been found till now (because
                                for override lang we have to return 'something')
                            */
                if( (match > dvb_sub_match)     ||
                    ((NO_MATCH == match)        &&
                     (TRUE == is_override_lang) &&
                     (NOT_PRESENT == dvb_selected_sub->pid))
                  )
                {
                    SUB_DBG(( CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,                  \
                              "ExtractSubtitlesPid", "Selecting/Overriding DVB PID: %d",    \
                              "previous match= %d , new match= %d",                     \
                              subtitle_data[count].comp_data.sub_data.pid,              \
                              dvb_sub_match, match                                      \
                           ));

                    memcpy( dvb_selected_sub,
                            &subtitle_data[count].comp_data.sub_data,
                            sizeof(PMT_SUBTITLE_DATA)
                          );
                            dvb_sub_match = match;
                }
            }
            break;
            case SUBTITLE_TTXT:
            {
                /*
                                Found a Teletext subtitle type match.
                            Override a previous selection only if
                            1. we find a better match.
                            2. it is the override language and no match has been found till now (because
                                for override lang we have to return 'something')
                            */
                if( (match > txt_sub_match)     ||
                    ((NO_MATCH == match)        &&
                     (TRUE == is_override_lang) &&
                     (NOT_PRESENT == txt_selected_sub->pid))
                  )
                {
                    SUB_DBG(( CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,                   \
                              "ExtractSubtitlesPid", "Selecting/Overriding TTXT PID: %d",    \
                              "previous match= %d , new match= %d",                     \
                              subtitle_data[count].comp_data.sub_data.pid,              \
                              txt_sub_match, match                                      \
                           ));
                    memcpy( txt_selected_sub,
                            &subtitle_data[count].comp_data.sub_data,
                            sizeof(PMT_SUBTITLE_DATA)
                          );
                    txt_sub_match = match;
                }
            }
            break;
            case SUBTITLE_SCTE:
            {
                if( (match > scte_sub_match)    ||
                    ((NO_MATCH == match)        &&
                     (TRUE == is_override_lang) &&
                     (NOT_PRESENT == scte_selected_sub->pid))
                  )
                {
                    SUB_DBG(( CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,                   \
                              "ExtractSubtitlesPid", "Selecting/Overriding SCTE PID: %d",    \
                               "previous match= %d , new match= %d",                     \
                               subtitle_data[count].comp_data.sub_data.pid,              \
                               txt_sub_match, match                                      \
                           ));

                    memcpy( scte_selected_sub,
                            &subtitle_data[count].comp_data.sub_data,
                            sizeof(PMT_SUBTITLE_DATA)
                          );
                    scte_sub_match = match;
                }
            }
            break;
            default:
            /* Invalid Comp Type */
            break;
        }
    }
}

static STATUS GetSubtitleInfo( MODULE * subtitle_module,
                               LANG_PREF pref_level,
                               SUBTITLE_STANDARD * subtitle_standard,
                               SUB_TYPE * sub_type
                             )
{
    STATUS status = OK;
#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
    ISO639 NO_LANGUAGE           = {{0,0,0}};
    ISO639 language              = {{0,0,0}};
    SERVICE_REF   serv_ref       = {0,0,0};
    SUBTITLE_INFO subtitle_info  = {STANDARD_NONE, SUBTITLE_TYPE_NONE};
#endif

    if((subtitle_module == NULL) || (subtitle_standard == NULL) || (sub_type == NULL))
    {
        return (NOT_OK);
    }

    if (OVERRIDE_LANG == pref_level)
    {
#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
        language = subtitle_module->extra_module_data.subtitles_data->language_data->override_language;
        /* If Override Language is None */
        if (LanguageEquivalent(&language, &NO_LANGUAGE) == TRUE)
        {
            if( (XCGetCurrentServiceRef(subtitle_module->pdc->cons.pcc->xconnection, &serv_ref) == OK ) &&
                (GetSubtitleInfoForService(&serv_ref, subtitle_module->type, &subtitle_info)    == OK)
              )
            {
                *subtitle_standard = subtitle_info.standard;
                *sub_type          = subtitle_info.sub_type;
            }
        }
        else
#endif
        {
            *subtitle_standard = subtitle_module->extra_module_data.subtitles_data->subtitle_info.standard;
            *sub_type          = subtitle_module->extra_module_data.subtitles_data->subtitle_info.sub_type;
        }
    }
    else
    {
        /*
                     Subtitle standard and sub type is not cached for
                     prefered language. Return standard and subtitle
                     type as none for pref >= Pref1 and pref <= Default
                */
        *subtitle_standard = STANDARD_NONE;
        *sub_type          = SUBTITLE_TYPE_NONE;
    }

    return (status);
}

static SUBTITLE_TYPE_MATCH FindMatchBasedOnStandardAndSubType( UBYTE subtitle_type,
                                                               SUBTITLE_COMP_TYPE sub_comp_type,
                                                               ASPECT_RATIOS aspect_ratio,
                                                               SUBTITLE_STANDARD user_selected_subtitle_standard,
                                                               SUB_TYPE user_selected_sub_type
                                                             )
{
    SUBTITLE_TYPE_MATCH match = NO_MATCH;

    switch (user_selected_subtitle_standard)
    {
        case STANDARD_DVB_SUBTITLE:
        {
            if( (SUBTITLE_TYPE_NORMAL == user_selected_sub_type) &&
                (IsDVBSubtitleNormal(subtitle_type))
              )
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type, aspect_ratio))
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
            else if( (SUBTITLE_TYPE_HARD_OF_HEARING == user_selected_sub_type) &&
                     (IsDVBSubtitleHOH(subtitle_type))
                   )
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type, aspect_ratio))
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
        }
        break;
        case STANDARD_TXT_SUBTITLE:
        {
            if( (SUBTITLE_TYPE_NORMAL == user_selected_sub_type) &&
                (IsTTXTSubtitleNormal(subtitle_type))
              )
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if( (SUBTITLE_TYPE_HARD_OF_HEARING == user_selected_sub_type) &&
                     (IsTTXTSubtitleHOH(subtitle_type))
                   )
            {
                match = PREFERRED_TYPE_MATCH;
            }
        }
        break;
        case STANDARD_TTML_SUBTITLE:
        {
            if( (SUBTITLE_TYPE_NORMAL == user_selected_sub_type) &&
                (IsTTMLSubtitleNormal(subtitle_type))
              )
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if( (SUBTITLE_TYPE_HARD_OF_HEARING == user_selected_sub_type) &&
                     (IsTTMLSubtitleHOH(subtitle_type))
                   )
            {
                match = PREFERRED_TYPE_MATCH;
            }
        }
        break;
        case STANDARD_SCTE_SUBTITLE:
        {
            if (SUBTITLE_SCTE == sub_comp_type)
            {
                /*
                                In case of SCTE-27 subtitle standard, user will always be
                                specifying sub_type as Normal. If required, we can add
                                explicit check for subtitle type = NORMAL.
                           */
                match = PREFERRED_TYPE_MATCH;
             }
        }
        break;
        default:
        break;
    }
    return (match);
}

static SUBTITLE_TYPE_MATCH FindMatchBasedOnStandard( UBYTE subtitle_type,
                                                     SUBTITLE_COMP_TYPE sub_comp_type,
                                                     ASPECT_RATIOS aspect_ratio,
                                                     SUBTITLE_STANDARD user_selected_subtitle_standard
                                                   )
{
    SUBTITLE_TYPE_MATCH match = NO_MATCH;

    switch (user_selected_subtitle_standard)
    {
        case STANDARD_DVB_SUBTITLE:
        {
            if (SUBTITLE_DVB == sub_comp_type)
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type, aspect_ratio))
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
        }
        break;
        case STANDARD_TXT_SUBTITLE:
        {
            if (SUBTITLE_TTXT == sub_comp_type)
            {
                if( (IsTTXTSubtitleHOH(subtitle_type)) ||
                    (IsTTXTSubtitleNormal(subtitle_type))
                    )
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
        }
        break;
        case STANDARD_TTML_SUBTITLE:
        {
            if (SUBTITLE_TTML == sub_comp_type)
            {
                if( (IsTTMLSubtitleHOH(subtitle_type)) ||
                    (IsTTMLSubtitleNormal(subtitle_type))
                    )
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
        }
        break;
        case STANDARD_SCTE_SUBTITLE:
        {
            if (SUBTITLE_SCTE == sub_comp_type)
            {
                /*
                                  For SCTE, sub type will always
                                  be normal
                            */
                match = PREFERRED_TYPE_MATCH;
            }
        }
        break;
        default:
        break;
    }

    return (match);
}

static SUBTITLE_TYPE_MATCH FindMatchBasedOnSubType( UBYTE subtitle_type,
                                                    SUBTITLE_COMP_TYPE sub_comp_type,
                                                    ASPECT_RATIOS aspect_ratio,
                                                    SUB_TYPE user_selected_sub_type
                                                  )
{
    SUBTITLE_TYPE_MATCH match = NO_MATCH;

    switch (user_selected_sub_type)
    {
        case SUBTITLE_TYPE_NORMAL:
        {
            if( IsDVBSubtitleNormal(subtitle_type) )
            {
                if( DVBSubtitleAspectRatioMatch(subtitle_type, aspect_ratio) )
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
            else if (IsTTMLSubtitleNormal(subtitle_type))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if (IsTTXTSubtitleNormal(subtitle_type))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            /* For SCTE, check for component type = SCTE_SUB */
            else if (SUBTITLE_SCTE == sub_comp_type)
            {
                match = PREFERRED_TYPE_MATCH;
            }
        }
        break;
        case SUBTITLE_TYPE_HARD_OF_HEARING:
        {
            if( IsDVBSubtitleHOH(subtitle_type) )
            {
                if( DVBSubtitleAspectRatioMatch(subtitle_type, aspect_ratio) )
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
            else if( IsTTMLSubtitleHOH(subtitle_type) )
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if( IsTTXTSubtitleHOH(subtitle_type) )
            {
                match = PREFERRED_TYPE_MATCH;
            }
        }
        break;
        default:
        break;
    }

    return (match);
}

/*******************************************************************************
 *
 *  Function Name : IsSCTESubtitlesEnabled
 *  Description   : returns true if scte Subtitle is enabled
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : BOOLEAN.
 *
 ******************************************************************************/
BOOLEAN IsSCTESubtitlesEnabled( void )
{
#ifdef ENABLE_SCTE_SUBTITLES
    BOOLEAN status = TRUE;
#else
    BOOLEAN status = FALSE;
#endif

    return ( status );
}

/*******************************************************************************
*
*  Function Name : ActionSubtitlesLang
*  Description   : A function to handle the subtitles language event
*
******************************************************************************/

STATUS ActionSubtitlesLang(void *payload)
{
    SVM_PL_CHOSEN_SUBTITLES_LANG *language = NULL;
    CORE_CONNECTION              *pcc = NULL;
    MODULE                       *subtitle_mod = NULL;
    /*ULive01708188: During FTI xconnection is not created. Store the preference in NVRAM and return OK*/
    STATUS                       status = OK;

    language = payload;
    (void)UpdateSubtitlesPref(language->preference_level, &language->lang_selected);
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if((OK == XCGetDefaultContextPcc(&pcc))&&(pcc->pcons != NULL))
    {
        subtitle_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];
        /* Copy Subtitle Info to Subtitle structure */
        if (OVERRIDE_LANG == language->preference_level)
        {
            /* Copy Subtitle Info to Subtitle Structure for  Override Lang Preference */
            subtitle_mod->extra_module_data.subtitles_data->subtitle_info = language->subtitle_info;
        }
        status = RequestNewLanguage(subtitle_mod, language->lang_selected, language->preference_level, INVALID_LANGUAGE_INDEX);
    }

    return status;
}

/*******************************************************************************
 *
*  Function Name : ActionSubtitlesPrefType
*  Description   : A function to handle the subtitles type event
*
*  Parameters    :
*  Changes       :
*  Returns       :
*
******************************************************************************/

STATUS ActionSubtitlesPrefType(void *payload)
{
    SVM_PL_CHOSEN_SUBTITLES_TYPE *sub_type;
    CORE_CONNECTION              *pcc;
    MODULE                       *subtitle_mod;
    /*ULive01708188: During FTI xconnection is not created. Store the preference in NVRAM and return OK*/
    STATUS                       status = OK;

    sub_type = (SVM_PL_CHOSEN_SUBTITLES_TYPE*)payload;
    UpdateSubtitlePrefType(sub_type->sub_type_pref);
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if((OK == XCGetDefaultContextPcc(&pcc))&&(pcc->pcons != NULL))
    {
        subtitle_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];
        status = RequestNewSubtitleType(subtitle_mod, sub_type->sub_type_pref);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SendSubtitlesEnable
 *  Description   : Send an enable event to the Subtitles task
 *
 *  Parameters    : es_pid, composition_page_id, ancillary_page_id
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static STATUS SendSubtitlesEnable(MODULE *self)
{
    SDF_PL_SERVICE_CHANGE payload;
    SDF_PL_TTXT_SERVICE_CHANGE ttxt_payload;
    SDF_PL_TTML_SERVICE_CHANGE ttml_payload = { 0 };
    SUB_PL_SCTE_SERVICE_CHANGE scte_payload = { 0 };
    LANGUAGE_DATA *lang_data;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#ifdef ENABLE_XTV_SUPPORT
    XCONNECTION dec_xconn = XCONNECTION_INVALID;
    XCONNECTION plb_xconn = XCONNECTION_INVALID;
    LONG speed = PLB_REAL_TIME_SPEED;

    /* CQ290193, This CQ was mainly raised on DBS */
    /*  XMW_CONN_Run() is called after XMW_CONN_SetSpeed(). This is causing all modules to be updated.
           This was causing subtitle enable in trick modes(in playback RB, speed other than normal).
           Thus the below check is done. */
    (void)XCGetXconnByType( &plb_xconn, XCONNTYPE_PLAYBACK );
    dec_xconn = XCGetDefaultDecoderXconnection();
    (void)PlbGetFileSpeed( dec_xconn, &speed );
#endif/*ENABLE_XTV_SUPPORT*/

#ifdef FEATURE_DAI_SDK
    if(XCONN_IsSubstitutionRunning() == TRUE)
    {
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesEnable", "Substitution happening so don't enable subtitle"));
        return(OK);
    }
#endif

    lang_data = self->extra_module_data.subtitles_data->language_data;
    /* CQ 1261808 */
    if (self->extra_module_data.subtitles_data->sdf_state == SDF_DISABLED)
    {
#ifdef ENABLE_XTV_SUPPORT
        if (!(( dec_xconn == plb_xconn ) && ( speed != PLB_REAL_TIME_SPEED )))
#endif/*ENABLE_XTV_SUPPORT*/
        {
            /* Check if SCTE is enabled */
            if ( IsSCTESubtitlesEnabled() == TRUE )
            {
                if ( self->extra_module_data.subtitles_data->page_info.Type == CMP_SCTE_SUBTITLE )
                {
                    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SendSubtitlesEnable",
                                      "Sending Enable SCTE Request" ));

                    scte_payload.pid         = self->current_es_pid;
                    scte_payload.xconnection = self->pdc->cons.pcc->xconnection;
                    scte_payload.enable      = TRUE;

                    OSQEasyPostDlyLoop( &scte_payload,
                                        sizeof(SUB_PL_SCTE_SERVICE_CHANGE),
                                        SUB_EV_QUEUE, SVM_TASK, SUB_TASK,
                                        SUB_EV_SCTE_SERVICE_CHANGE, 1, 0);

                    f_cmp_subtitle = CMP_SCTE_SUBTITLE;
                }
            }

            /* Checking for DVB subtitle Enable/Disable */
            if((IsDvbSubtitleEnabled() == TRUE))
            {
                if (self->extra_module_data.subtitles_data->page_info.Type == CMP_DVB_SUBTITLE)
                {
                    payload.pid = self->current_es_pid;
                    payload.composition_pg_id = self->extra_module_data.subtitles_data->page_info.stream_data.dvb.composition_page_id;
                    payload.ancillary_pg_id = self->extra_module_data.subtitles_data->page_info.stream_data.dvb.ancillary_page_id;
                    payload.lang = lang_data->current_language;
                    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesEnable", "...CMP_DVB_SUBTITLE"));

                    OSQEasyPostDlyLoop(&payload, sizeof(SDF_PL_SERVICE_CHANGE),
                                       SDF_EV_QUEUE, SVM_TASK, SDF_TASK,
                                       SDF_EV_SERVICE_CHANGE, 1, 0);
                   /*** CQ794569 ***/
                   f_cmp_subtitle = CMP_DVB_SUBTITLE;
                }

                if (self->extra_module_data.subtitles_data->page_info.Type == CMP_TTML_SUBTITLE)
                {
                    ttml_payload.pid = self->current_es_pid;
                    ttml_payload.lang = lang_data->current_language;
                    ttml_payload.xconnection = self->pdc->cons.pcc->xconnection;
                    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesEnable", "...CMP_TTML_SUBTITLE"));

                    OSQEasyPostDlyLoop(&ttml_payload, sizeof(SDF_PL_TTML_SERVICE_CHANGE),
                                       SDF_EV_QUEUE, SVM_TASK, SDF_TASK,
                                       SDF_EV_TTML_SERVICE_CHANGE, 1, 0);
                   /*** CQ794569 ***/
                   f_cmp_subtitle = CMP_TTML_SUBTITLE;
                }
            }

            /* Checking for Teletext subtitle Enable/Disable */
            if(IsTtxtSubtitleEnabled() == TRUE)
            {
                if (self->extra_module_data.subtitles_data->page_info.Type == CMP_TTXT_SUBTITLE)
                {
                    ttxt_payload.pid = self->current_es_pid;
                    ttxt_payload.magazine_no= self->extra_module_data.subtitles_data->page_info.stream_data.ttxt.magazine_no;
                    ttxt_payload.page_no= self->extra_module_data.subtitles_data->page_info.stream_data.ttxt.page_no;
                    ttxt_payload.lang =lang_data->current_language;
                    TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesEnable", "...CMP_TTXT_SUBTITLE"));

                    OSQEasyPostDlyLoop( &ttxt_payload,
                                        sizeof(SDF_PL_TTXT_SERVICE_CHANGE),
                                        SDF_EV_QUEUE,
                                        SVM_TASK,
                                        SDF_TASK,
                                        SDF_EV_TTXT_SERVICE_CHANGE,
                                        1,
                                        0);
                    /*** CQ794569 ***/
                    f_cmp_subtitle = CMP_TTXT_SUBTITLE;
                }
            }
#ifdef CLOSED_CAPTIONS_USED
            if (CMP_CLOSED_CAPTION_708 == self->extra_module_data.subtitles_data->page_info.Type)
            {
                /*
                             * 1. Enable Video User Data
                             * 2. Set Service Id
                             */
                smccStartDecoding(self);
                f_cmp_subtitle = CMP_CLOSED_CAPTION_708;
            }

            if (CMP_CLOSED_CAPTION_608 == self->extra_module_data.subtitles_data->page_info.Type)
            {
                /*
                              * 1. Enable Video User Data
                              * 2. Set Service Id
                              */
                smccStartDecoding(self);
                f_cmp_subtitle = CMP_CLOSED_CAPTION_608;
            }
#endif /* CLOSED_CAPTIONS_USED */

            self->extra_module_data.subtitles_data->sdf_state = SDF_ENABLED;

            /*
             * SDF State variable is introduced to track the state of the subtitle display.
             * This will take care the issue like, the subtitle control functions (StartSubtitles() / StopSubtitles() /
             * ResumeSubtitles()/SuspendSubtitles()/SendSubtitlesEnable()/SendSubtitlesDisable() ) called multiple times,
             * or invoked wrongly.
             */

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if(EMS_RunLevelState_IsRunning())
            {
                ems_msg.msg_class = E_EMS_SRV_CLASS_SUBTITLE_STATUS;
                ems_msg.type = E_EMS_SRV_MSG_CLASS_TYPE_SUBTITLE_ENABLED;
                EMS_SRV_SendMessage(&ems_msg);
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

        }
    }
    return(OK);
}

#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
/*******************************************************************************
 *
 *  Function Name : SendSubtitlesStart
 *  Description   : Called from StartSubtitles when moved from pause--> play.
 *
 *  Parameters    : MODULE *subtitles_module
 *  Changes       : subtitles_module
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS SendSubtitlesStart(MODULE *self)
{
    switch(self->extra_module_data.subtitles_data->sdf_state)
    {
        case SDF_DISABLED:
            if(ComponentState(self) == CS_RUNNING)
            {
                SendSubtitlesEnable(self);
            }
            break;

        case SDF_PAUSED:
            /* Checking for DVB subtitle Enable/Disable */
            if((IsDvbSubtitleEnabled() == TRUE))
            {
                if (self->extra_module_data.subtitles_data->page_info.Type == CMP_DVB_SUBTITLE)
                {
                    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesStart", "...CMP_DVB_SUBTITLE"));

                    OSQEasyPostDlyLoop(NULL, 0,
                                    SDF_EV_QUEUE, SVM_TASK, SDF_TASK,
                                    SDF_EV_START_SUBTITLES, 1, 0);

                }

                if (self->extra_module_data.subtitles_data->page_info.Type == CMP_TTML_SUBTITLE)
                {
                    TTML_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesStart", "...CMP_TTML_SUBTITLE"));

                    OSQEasyPostDlyLoop(NULL, 0,
                                    SDF_EV_QUEUE, SVM_TASK, SDF_TASK,
                                    SDF_EV_START_TTML_SUBTITLES, 1, 0);

                }

            }
            self->extra_module_data.subtitles_data->sdf_state = SDF_ENABLED;
            /*
             * SDF State variable is introduced to track the state of the subtitle display.
             * This will take care the issue like, the subtitle control functions (StartSubtitles() / StopSubtitles() /
             * ResumeSubtitles()/SuspendSubtitles()/SendSubtitlesEnable()/SendSubtitlesDisable() ) called multiple times,
             * or invoked wrongly.
             */
            break;

        default:
            break;
    }
    return(OK);
}

static STATUS SendSubtitlesBufferedStatus(MODULE *self, BOOLEAN buffered_status)
{
    STATUS ret_value = OK;
    uint32_t buffered_status_event;

    if (self->extra_module_data.subtitles_data->sdf_state == SDF_ENABLED)
    {
        if(IsDvbSubtitleEnabled() == TRUE)
        {
            if (self->extra_module_data.subtitles_data->page_info.Type == CMP_TTML_SUBTITLE)
            {
                TTML_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesBufferedStatus", "...CMP_TTML_SUBTITLE buffered_status %d",buffered_status));
                buffered_status_event = (buffered_status == TRUE)?SDF_EV_UNDERFLOW_TTML_SUBTITLES:SDF_EV_UNDERFLOW_RECOVERED_TTML_SUBTITLES;
                OSQEasyPostDlyLoop(NULL, 0, SDF_EV_QUEUE, SVM_TASK, SDF_TASK,buffered_status_event, 1, 0);
            }
        }
    }
    else
    {
        ret_value = NOT_OK;
    }

    return(ret_value);
}

/*******************************************************************************
 *
 *  Function Name : SendSubtitlesStop
 *  Description   : Called from StopSubtitles when moved from play -> pause.
 *
 *  Parameters    : MODULE *subtitles_module
 *  Changes       : subtitles_module
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS SendSubtitlesStop(MODULE *self)
{
    STATUS ret_value = OK;

    if (self->extra_module_data.subtitles_data->sdf_state == SDF_ENABLED)
    {
        if(IsDvbSubtitleEnabled() == TRUE)
        {
            if (self->extra_module_data.subtitles_data->page_info.Type == CMP_DVB_SUBTITLE)
            {
                DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesStop", "...CMP_DVB_SUBTITLE"));

                OSQEasyPostDlyLoop(NULL, 0, SDF_EV_QUEUE, SVM_TASK, SDF_TASK,
                           SDF_EV_STOP_SUBTITLES, 1, 0);
            }

            if (self->extra_module_data.subtitles_data->page_info.Type == CMP_TTML_SUBTITLE)
            {
                TTML_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesStop", "...CMP_TTML_SUBTITLE"));

                OSQEasyPostDlyLoop(NULL, 0, SDF_EV_QUEUE, SVM_TASK, SDF_TASK,
                           SDF_EV_STOP_TTML_SUBTITLES, 1, 0);
            }

        }
        self->extra_module_data.subtitles_data->sdf_state = SDF_PAUSED;
        /*
         * SDF State variable is introduced to track the state of the subtitle display.
         * This will take care the issue like, the subtitle control functions (StartSubtitles() / StopSubtitles() /
         * ResumeSubtitles()/SuspendSubtitles()/SendSubtitlesEnable()/SendSubtitlesDisable() ) called multiple times,
         * or invoked wrongly.
         */
    }
    else
    {
        ret_value = NOT_OK;
    }

    return(ret_value);
}

/*******************************************************************************
 *
 *  Function Name : NotifyPlaybackBufferedStatus
 *  Description   : Called on change in Player buffered status
 *  Parameters    : buffered_status - Underflow/ Underflow recovery
 *  Changes       : subtitles_module
 *  Returns       : None
 *
 ******************************************************************************/
void NotifyPlaybackBufferedStatus(BOOLEAN buffered_status)
{
    CORE_CONNECTION          *pcc;
    MODULE                   *subtitle_mod;

    SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NotifyPlaybackBufferedStatus", "buffered_status %d",buffered_status));
    if((OK == XCGetDefaultContextPcc(&pcc))&&(pcc->pcons != NULL))
    {
        subtitle_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];
        (void)SendSubtitlesBufferedStatus(subtitle_mod,buffered_status);
    }
    else
    {
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NotifyPlaybackBufferedStatus", "Failed to get default context PCC"));
    }
}

/*******************************************************************************
 *
 *  Function Name : StopSubtitles
 *  Description   : Called on pause.
 *  Parameters    : None
 *  Changes       : subtitles_module
 *  Returns       : None
 *
 ******************************************************************************/
void StopSubtitles(void)
{
    CORE_CONNECTION          *pcc;
    MODULE                   *subtitle_mod;

    SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StopSubtitles", "..."));
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if((OK == XCGetDefaultContextPcc(&pcc))&&(pcc->pcons != NULL))
    {
        subtitle_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];
        (void)SendSubtitlesStop(subtitle_mod);
    }
    else
    {
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StopSubtitles", "Failed to get default context PCC"));
    }
}

/*******************************************************************************
 *
 *  Function Name : StartSubtitles
 *  Description   : Called on moving from pause--> play and no trick mode was done.
 *  Parameters    : None
 *  Changes       : subtitles_module
 *  Returns       : None
 *
 ******************************************************************************/
void StartSubtitles(void)
{
    CORE_CONNECTION          *pcc;
    MODULE                   *subtitle_mod;


    SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StartSubtitles", "..."));
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if((OK == XCGetDefaultContextPcc(&pcc))&&(pcc->pcons != NULL))
    {
        subtitle_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];
        SendSubtitlesStart(subtitle_mod);
    }
    else
    {
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StartSubtitles", "Failed to get default context PCC"));
    }
}
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */


/*******************************************************************************
 *
 *  Function Name : SendSubtitlesDisable
 *  Description   : Send a disable event to the Subtitles task
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static STATUS SendSubtitlesDisable(MODULE *self)
{
    SUB_PL_SCTE_SERVICE_CHANGE scte_payload;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif

    if(self->extra_module_data.subtitles_data->sdf_state != SDF_DISABLED)
    {
        if ( IsSCTESubtitlesEnabled() == TRUE )
        {
            if ( f_cmp_subtitle == CMP_SCTE_SUBTITLE )
            {
                SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "SendSubtitlesDisable",
                                      "Sending Disable SCTE Request" ));

                /* not required to fill scte_payload.pid for disable case */
                scte_payload.xconnection = self->pdc->cons.pcc->xconnection;
                scte_payload.enable      = FALSE;

                OSQEasyPostDlyLoop( &scte_payload,
                                    sizeof(SUB_PL_SCTE_SERVICE_CHANGE),
                                    SUB_EV_QUEUE, SVM_TASK, SUB_TASK,
                                    SUB_EV_SCTE_SERVICE_CHANGE, 1, 0);

                f_cmp_subtitle = CMP_INVALID_SUBTITLE;
            }
        }

        if(IsDvbSubtitleEnabled() == TRUE)
        {
            /*** CQ794569 ***/
            /* GetSubtitlesPid() updates page info with new subtitle type information and it is
               disabled before getting enabled, when subtitle language having different subtitle
               type is selected through language banner. But previous subtitle type should be
               disabled before enabling new subtitle type. */
            if (f_cmp_subtitle == CMP_DVB_SUBTITLE)
            {

                DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesDisable", "...CMP_DVB_SUBTITLE"));

                OSQEasyPostDlyLoop(NULL, 0, SDF_EV_QUEUE, SVM_TASK, SDF_TASK,
                           SDF_EV_DISABLE_SUBTITLES, 1, 0);
                f_cmp_subtitle = CMP_INVALID_SUBTITLE;
            }

            if (f_cmp_subtitle == CMP_TTML_SUBTITLE)
            {
                SDF_PL_TTML_SERVICE_CHANGE	ttml_payload;

                DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesDisable", "...CMP_TTML_SUBTITLE"));

                ttml_payload.xconnection = self->pdc->cons.pcc->xconnection;
                OSQEasyPostDlyLoop(&ttml_payload,sizeof(SDF_PL_TTML_SERVICE_CHANGE) , SDF_EV_QUEUE, SVM_TASK, SDF_TASK,SDF_EV_TTML_DISABLE_SUBTITLES, 1, 0);
                f_cmp_subtitle = CMP_INVALID_SUBTITLE;
            }

        }
        if(IsTtxtSubtitleEnabled() == TRUE)
        {
            /*** CQ794569 ***/
            /* GetSubtitlesPid() updates page info with new subtitle type information and it is
               disabled before getting enabled, when subtitle language having different subtitle
               type is selected through language banner. But previous subtitle type should be
               disabled before enabling new subtitle type. */
            if (f_cmp_subtitle == CMP_TTXT_SUBTITLE)
            {
                TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SendSubtitlesDisable", "...CMP_TTXT_SUBTITLE"));

                OSQEasyPostDlyLoop (    NULL,
                                                        0,
                                                        SDF_EV_QUEUE,
                                                        SVM_TASK,
                                                        SDF_TASK,
                                                        SDF_EV_DISABLE_TTXT_SUBTITLES,
                                                        1,
                                                        0);
                f_cmp_subtitle = CMP_INVALID_SUBTITLE;
            }
        }

#ifdef CLOSED_CAPTIONS_USED
        if (CMP_CLOSED_CAPTION_708 == f_cmp_subtitle)
        {
            /*
                       1. Disable Video User Data
                       2. Rest CC Stack
                    */
            smccStopDecoding(self);

            f_cmp_subtitle = CMP_INVALID_SUBTITLE;
        }

        if (CMP_CLOSED_CAPTION_608 == f_cmp_subtitle)
        {
            /*
                        1. Disable Video User Data
                        2. Rest CC Stack
                    */
            smccStopDecoding(self);
            f_cmp_subtitle = CMP_INVALID_SUBTITLE;
        }
#endif

        self->extra_module_data.subtitles_data->sdf_state = SDF_DISABLED;
        /*
         * SDF State variable is introduced to track the state of the subtitle display.
         * This will take care the issue like, the subtitle control functions (StartSubtitles() / StopSubtitles() /
         * ResumeSubtitles()/SuspendSubtitles()/SendSubtitlesEnable()/SendSubtitlesDisable() ) called multiple times,
         * or invoked wrongly.
         */

#ifdef FEATURE_EMS_TEST_FRAME_WORK
        if(EMS_RunLevelState_IsRunning())
        {
            ems_msg.msg_class = E_EMS_SRV_CLASS_SUBTITLE_STATUS;
            ems_msg.type = E_EMS_SRV_MSG_CLASS_TYPE_SUBTITLE_DISABLED;
            EMS_SRV_SendMessage(&ems_msg);
        }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    }

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : ActionActivateSubtitles
 *  Description   : Switch on all messages to the subtitles task (and if required
 *                  send an enable signal message immediately)
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS ActionActivateSubtitles(void *payload)
{
    SVM_PL_ACTIVATE_SUBTITLES *activate_subtitle = payload;
    STATUS status = NOT_OK;
    SVM_PL_CHOSEN_SUBTITLES_CC_PREF subtitle_pref;

    SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ActionActivateSubtitles", "..."));

    subtitle_pref.xconnection   = activate_subtitle->xconnection;
    subtitle_pref.sub_user_pref = PREF_ENABLE_SUBTITLE;
    status = ActionSetSubCCUserPref((void *) &subtitle_pref);

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ActionSetSubCCUserPref
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS ActionSetSubCCUserPref(void *payload)
{
    STATUS             status     = NOT_OK;
    USHORT             service_id = 0;
    MODULE            *sub_module = NULL;
    CORE_CONNECTION   *pcc        = NULL;
    SUBTITLE_INFO     sub_info    = {STANDARD_NONE, SUBTITLE_TYPE_NONE};
    ISO639            iso_lang    = {{0,0,0}};

    SVM_PL_CHOSEN_SUBTITLES_CC_PREF *subtitle_pref = NULL;

    subtitle_pref = (SVM_PL_CHOSEN_SUBTITLES_CC_PREF *)payload;

    SUB_DBG(( CORE_SEVERITY_HIGH_REPORT,           \
              INS_FILE_LINE,                       \
              "ActionSetSubCCUserPref", "..."   \
           ));

    if (subtitle_pref->sub_user_pref == subtitle_user_pref)
        {
        return (OK);
    }

    /* Store new subtitle pref */
    subtitle_user_pref = subtitle_pref->sub_user_pref;

    (void)XCGetLock();

    if(OK != XCGetCoreConnection(subtitle_pref->xconnection, &pcc))
            {
        (void)XCFreeLock();
        return (status);
    }

    if( ((XCONNTYPE_LIVE_VIEWING == pcc->conn_type)          ||
         (XCONNTYPE_VOD_PLAYBACK  == pcc->conn_type)         ||
         (XCONNTYPE_NETWORK_FILE_PLAYBACK == pcc->conn_type) ||
         (XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE == pcc->conn_type) ||
         (XCONNTYPE_PLAYBACK == pcc->conn_type))             &&
         (pcc->state > XC_ESTABLISHED)
      )
                {
                    status = OK;

        /* Get Subtitle Moudle Instance */
        sub_module = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];

        if (PREF_ENABLE_NONE == subtitle_pref->sub_user_pref)
        {
            if (CMP_INVALID_SUBTITLE != f_cmp_subtitle)
            {
                /* Disable Subtitle Decoding */
                SendSubtitlesDisable(sub_module);
                DisableModule(sub_module);
                }
            }
        else
        {
            /*
                         1. ENABLE_SUB_ONLY
                         2. ENABLE_CC_ONLY
                         3. ENABLE_SUB_CC
                    */
            sub_module->method->update->pids.Get = sub_module->method->update->pids.GetDefault;
            (void)GetCurrentServiceId(sub_module->pdc->cons.pcc, &service_id);
            UpdatePid(sub_module, service_id);
            /* Inform verifier of change of ES */
            UpdateCaSystem(sub_module->pdc->cons.pcc->xconnection);
        }
    }

    (void)XCFreeLock();

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : IsSubtitleEnabled
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static BOOLEAN IsSubtitleEnabled(LANG_PREF pref_level)
{
    BOOLEAN ret_status = FALSE;
    SUBTITLE_USER_PREF sub_user_pref = PREF_ENABLE_NONE;

    sub_user_pref = subtitle_user_pref;

    if( (pref_level == OVERRIDE_LANG)           ||
        (PREF_ENABLE_SUBTITLE == sub_user_pref) ||
        (PREF_ENABLE_SUB_CLOSED_CAPTION == sub_user_pref)
      )
    {
        ret_status = TRUE;
    }

   return (ret_status);
}

#ifdef CLOSED_CAPTIONS_USED
/*******************************************************************************
 *
 *  Function Name : IsClosedCaptionEnabled
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static BOOLEAN IsClosedCaptionEnabled(LANG_PREF pref_level)
{
    BOOLEAN ret_status = FALSE;
    SUBTITLE_USER_PREF sub_user_pref = PREF_ENABLE_NONE;

    sub_user_pref = subtitle_user_pref;

    if( (pref_level == OVERRIDE_LANG) ||
        (PREF_ENABLE_CLOSED_CAPTION == sub_user_pref) ||
        (PREF_ENABLE_SUB_CLOSED_CAPTION == sub_user_pref)
      )
    {
        ret_status = TRUE;
    }

    return (ret_status);
}
#endif

/*******************************************************************************
 *
 *  Function Name : ActionDeactivateSubtitles
 *  Description   : Switch off all messages to the subtitles task (after a disable
 *                  event has been sent if required)
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS ActionDeactivateSubtitles(void *payload)
{
    SVM_PL_DEACTIVATE_SUBTITLES *deactvt_subtitles = payload;
    STATUS status = NOT_OK;
    SVM_PL_CHOSEN_SUBTITLES_CC_PREF subtitle_pref;

    SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ActionDeactivateSubtitles", "..."));

    subtitle_pref.xconnection   = deactvt_subtitles->xconnection;
    subtitle_pref.sub_user_pref = PREF_ENABLE_NONE;
    status = ActionSetSubCCUserPref((void *) &subtitle_pref);

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : SuspendSubtitles
 *  Description   : Called from playback task
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void SuspendSubtitles(void)
{
    CORE_CONNECTION          *pcc;
    MODULE                   *subtitle_mod;

    SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SuspendSubtitles", "..."));
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if((OK == XCGetDefaultContextPcc(&pcc))&&(pcc->pcons != NULL))
    {
        subtitle_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];
        SendSubtitlesDisable(subtitle_mod);
    }
    else
    {
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SuspendSubtitles", "Failed to get default context PCC"));
    }
}


/*******************************************************************************
 *
 *  Function Name : ResumeSubtitles
 *  Description   : Called from playback task
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void ResumeSubtitles(void)
{
    CORE_CONNECTION          *pcc;
    MODULE                   *subtitle_mod;

    SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ResumeSubtitles", "..."));
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if((OK == XCGetDefaultContextPcc(&pcc))&&(pcc->pcons != NULL))
    {
        subtitle_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];

        if(ComponentState(subtitle_mod) == CS_RUNNING)
        {
            SendSubtitlesEnable(subtitle_mod);
        }
    }
    else
    {
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ResumeSubtitles", "Failed to get default context PCC"));
    }
}
/*******************************************************************************
 *
 *  Function Name : XCGetSubtitleLang
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS XCGetSubtitleLang(XCONNECTION xconnection, LANG_PREF *preference, ISO639 *lang)
{
    CORE_CONNECTION *pcc;
    MODULE *subtitles_mod;
    STATUS status = NOT_OK;
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if ((XCGetCoreConnection(xconnection, &pcc) == OK)&&(pcc->pcons != NULL))
    {
        /* Allow this only if xconnection has a decoder associated and
        if it is totally configured */
        if (((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
            (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_PLAYBACK) ||
            (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)) &&
            (pcc->state > XC_PENDING))
        {
            subtitles_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];
            status = EnquireCurrentLanguage(subtitles_mod, preference, lang);
            status = (status == OK) ? OK : SUBTITLES_NOT_IN_USE;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : UpdateSubtitlePrefType
 *  Description   : Sets the user preference for subtitle type for the subtitle
 *                  module.This value will be used to determine the type of
 *                  subtitles displayed for the current service.
 *
 *  Parameters    : MODULE *self
 *                  SUBTITLE_TYPE_PREF sub_type_pref
 *  Returns       : void
 *
 ******************************************************************************/
static void UpdateSubtitlePrefType(SUBTITLE_TYPE_PREF sub_type_pref)
{
    f_sub_type_pref = sub_type_pref;
}

/*******************************************************************************
 *
 *  Function Name : EnquireSubtitleTypePreference
 *  Description   : Returns the user subtitle preference setting which is stored
 *                  in the subtitle module.
 *
 *  Parameters    : SUBTITLE_TYPE_PREF *sub_type_pref
 *  Changes       : -
 *  Returns       : -
 *
 ******************************************************************************/

static void EnquireSubtitleTypePreference(SUBTITLE_TYPE_PREF *sub_type_pref)
{
    *sub_type_pref = f_sub_type_pref;
}

/************************************************************************************
 *  Function Name : DVBSubtitleAspectRatioMatch
 *
 *  Description   : DVB subtitle types have different values for each aspect ratio
 *                  (ref DVB doc: ETSI EN 300 468, page 34)
 *                  This function compares the input DVB subtitle_type value with the
 *                  input aspect ratio and returns the result of comparison
 *
 *
 *
 *  Parameters    : UBTYE subtitle_type : DVB subtitle type value to be compared.
 *                  ASPECT_RATIOS aspect_ratio: input aspect ratio.
 *
 *  Changes       : -
 *  Returns       : TRUE : if DVB subtitle type matches the inout aspect ratio
 *                  FALSE : if otherwise.
 *
 ************************************************************************************/

static BOOLEAN DVBSubtitleAspectRatioMatch (UBYTE subtitle_type, ASPECT_RATIOS aspect_ratio)
{
    BOOLEAN result = FALSE;

    if (((subtitle_type == DVB_SUBTITLE_TYPE_NOR_4_3) || (subtitle_type == DVB_SUBTITLE_TYPE_HOH_4_3))
        && (aspect_ratio == AR4_3) )
    {
        result = TRUE;
    }
    else if (((subtitle_type == DVB_SUBTITLE_TYPE_NOR_16_9) || (subtitle_type == DVB_SUBTITLE_TYPE_HOH_16_9))
        && ( aspect_ratio == AR16_9))
    {
        result = TRUE;
    }

    return (result);
}

/************************************************************************************
 *  Function Name : IsDVBSubtitleNormal
 *
 *  Description   : Checks if input subtitle type is Normal DVB
 *
 *  Returns       : TRUE : if Normal DVB
 *                  FALSE: if otherwise
 *
 ************************************************************************************/
static BOOLEAN IsDVBSubtitleNormal(UBYTE subtitle_type)
{
    BOOLEAN ret = FALSE;

    if ((DVB_SUBTITLE_TYPE_NOR <= subtitle_type) && (DVB_SUBTITLE_TYPE_NOR_HD >= subtitle_type))
    {
        ret = TRUE;
    }

    return(ret);
}

/************************************************************************************
 *  Function Name : IsDVBSubtitleHOH
 *
 *  Description   : Checks if input subtitle type is Hard of hearing DVB
 *
 *  Returns       : TRUE : if HOH DVB
 *                  FALSE: if otherwise
 *
 ************************************************************************************/
static BOOLEAN IsDVBSubtitleHOH(UBYTE subtitle_type)
{
    BOOLEAN ret = FALSE;

    if ((DVB_SUBTITLE_TYPE_HOH <= subtitle_type) && (DVB_SUBTITLE_TYPE_HOH_HD >= subtitle_type) )
    {
        ret = TRUE;
    }
    return(ret);
}

/************************************************************************************
 *  Function Name : IsTTXTSubtitleNormal
 *
 *  Description   : Checks if input subtitle type is Normal Teletext
 *
 *  Returns       : TRUE : if Normal TTXT
 *                  FALSE: if otherwise
 *
 ************************************************************************************/
static BOOLEAN IsTTXTSubtitleNormal(UBYTE subtitle_type)
{
    BOOLEAN ret = FALSE;

    if (TTXT_SUBTITLE_TYPE_NOR == subtitle_type)
    {
        ret = TRUE;
    }
    return(ret);
}

/************************************************************************************
 *  Function Name : IsTTXTSubtitleHOH
 *
 *  Description   : Checks if input subtitle type is Hard of hearing TTXT
 *
 *  Returns       : TRUE : if HOH TTXT
 *                  FALSE: if otherwise
 *
 ************************************************************************************/
static BOOLEAN IsTTXTSubtitleHOH(UBYTE subtitle_type)
{
    BOOLEAN ret = FALSE;

    if (TTXT_SUBTITLE_TYPE_HOH == subtitle_type)
    {
        ret = TRUE;
    }
    return(ret);
}



/************************************************************************************
 *  Function Name : IsTTMLSubtitleNormal
 *
 *  Description   : Checks if input subtitle type is Normal TTML
 *
 *  Returns       : TRUE : if Normal TTML
 *                  FALSE: if otherwise
 *
 ************************************************************************************/
static BOOLEAN IsTTMLSubtitleNormal(UBYTE subtitle_type)
{
    BOOLEAN ret = FALSE;

    if ((TTML_SUBTITLE_NORMAL_1 <= subtitle_type) && (TTML_SUBTITLE_NORMAL_3 >= subtitle_type))
    {
        ret = TRUE;
    }
    return(ret);
}

/************************************************************************************
 *  Function Name : IsTTMLSubtitleHOH
 *
 *  Description   : Checks if input subtitle type is Hard of hearing TTML
 *
 *  Returns       : TRUE : if HOH TTML
 *                  FALSE: if otherwise
 *
 ************************************************************************************/
static BOOLEAN IsTTMLSubtitleHOH(UBYTE subtitle_type)
{
    BOOLEAN ret = FALSE;

    if ((TTML_SUBTITLE_HOH_1 <= subtitle_type) && (TTML_SUBTITLE_HOH_3 >= subtitle_type))
    {
        ret = TRUE;
    }
    return(ret);
}


/************************************************************************************
 *  Function Name : GetVideoAspectRatio
 *
 *  Description   : This function gets the video aspect ratio (set by EPG).
 *
 *
 *  Parameters    : ASPECT_RATIOS aspect_ratio: pointer to aspect ratio
 *                  which will be updated by the function.
 *
 ************************************************************************************/

static void GetVideoAspectRatio(ASPECT_RATIOS *aspect_ratio)
{
    TV_ASPECT_RATIOS display_type;

    GetNvDisplayType(&display_type);

    switch (display_type)
    {
        case TV_4_3:
            *aspect_ratio = AR4_3;
            break;

        case TV_16_9:
            *aspect_ratio = AR16_9;
            break;

        case TV_ALL_RATIOS:
            *aspect_ratio = AR4_3;
            break;
    }
}

/************************************************************************************
 *  Function Name : SubtitleTypePrefMatch
 *
 *  Description   : The function checks the input subtitle_type value and returns
 *                  the type of match (ref. SUBTITLE_TYPE_MATCH)
 *
 *                  a) For Teletext subtitle_type : Compares the input subtitle type with
 *                     the user preference set by ApiSetSubtitleTypePreference and returns
 *                     the type of match
 *
 *                  b) For DVB subtitle_type : Compares the input subtitle type with the
 *                      user preference set by ApiSetSubtitleTypePreference and the
 *                      video Aspect Ratio and returns the type of match.
 *
 *
 *
 *  Parameters    : subtitle_type : subtitle type value to be matched.
 *                  is_override_lang : TRUE: if subtitle type is for the
 *                                          override lang.
 *                                          FALSE : if otherwise.
 *                  sub_comp_type : indicates whether subtitle type is DVB or TTXT
 *                  sub_type_pref : user subtitle type preference.
 *                  aspect_ratio : video aspect ratio.
 *
 *  Returns       : SUBTITLE_TYPE_MATCH
 *
 ************************************************************************************/
static SUBTITLE_TYPE_MATCH SubtitleTypePrefMatch (UBYTE subtitle_type,
                                                    SUBTITLE_COMP_TYPE sub_comp_type,
                                                    BOOLEAN is_override_lang,
                                                    SUBTITLE_TYPE_PREF sub_type_pref,
                                                    ASPECT_RATIOS aspect_ratio)
{

    SUBTITLE_TYPE_MATCH match = NO_MATCH;

    /*  Problem: The TTML and Teletext Types are clashing causing issue that Teletext Magazine
     *  subtitles types are getting displayed if it is enabled in the Stream. The values are
     *  clashing in the SPEC/STANDARD itself.
     *  Below are the list of subtitle types for both TTML and Teletext subtitles for reference.
     *
     *  TTML Subtitle type          Description
     *  0X00                        same-lang-dialogue
     *  0X01                        other-lang-dialogue
     *  0X02                        all-dialogue
     *  0X03 - 0X0F                 reserved for future use
     *
     *  Teletext Subtitle type      Description
     *  0X00                        reserved for future use
     *  0X01                        initial Teletext page
     *  0X02                        Teletext subtitle page
     *  0X03                        additional information page
     *  0X04                        programme schedule page
     *  0X05                        Teletext subtitle page for hearing impaired people
     *  0X06 - 0X1F                 reserved for future use
     *
     *  Solution: Whenever there is a check for the TTML subtitle type, one more check for
     *  subtitle component type is added to make sure only subtitles of type TTML are filtered. */

    switch (sub_type_pref)
    {
        case SUB_TYPE_NORMAL_ONLY:
        {
            if (IsTTMLSubtitleNormal(subtitle_type) && (sub_comp_type == SUBTITLE_TTML))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if (IsTTXTSubtitleNormal(subtitle_type))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if (IsDVBSubtitleNormal(subtitle_type))
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type,aspect_ratio))
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
            else if (SUBTITLE_SCTE == sub_comp_type)
            {
                /* By default returrn Preferred Type Match, since this entire
                 * thing is not even applicable to us! */
                match = PREFERRED_TYPE_MATCH;
            }

            /* In case of override language, language overrides subtitle type. Therefore
             * even a NO_MATCH is considered for display. So for DVB subtitles, we will check
             * if the aspect ratio atleast matches (AR_MATCH)so that this will be preferred over
             * a NO_MATCH. */

            if (is_override_lang)
            {
                if (IsDVBSubtitleHOH(subtitle_type))
                {
                    if(DVBSubtitleAspectRatioMatch(subtitle_type,aspect_ratio))
                    {
                        match = AR_MATCH;
                    }
                }
            }
        }
        break;

        case SUB_TYPE_HARD_OF_HEARING_ONLY:
        {
            if (IsTTMLSubtitleHOH(subtitle_type) && (sub_comp_type == SUBTITLE_TTML))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if (IsTTXTSubtitleHOH(subtitle_type))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if (IsDVBSubtitleHOH(subtitle_type))
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type,aspect_ratio))
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }

            /* In case of override language, language overrides subtitle type. Therefore
             * even a NO_MATCH is considered for display. So for DVB subtitles, we will check
             * if the aspect ratio atleast matches (AR_MATCH)so that this will be preferred over
             * a NO_MATCH. */

            if (is_override_lang)
            {
                if (IsDVBSubtitleNormal(subtitle_type))
                {
                    if(DVBSubtitleAspectRatioMatch(subtitle_type,aspect_ratio))
                    {
                        match = AR_MATCH;
                    }
                }
            }
        }
        break;

        case SUB_TYPE_NORMAL_PREFERRED:
        {
            if (IsTTMLSubtitleNormal(subtitle_type) && (sub_comp_type == SUBTITLE_TTML))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if (IsTTXTSubtitleNormal(subtitle_type))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if (IsTTXTSubtitleHOH(subtitle_type))
            {
                match = TYPE_MATCH;
            }
            else if (IsDVBSubtitleNormal(subtitle_type))
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type,aspect_ratio))
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
            else if (IsDVBSubtitleHOH(subtitle_type))
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type,aspect_ratio))
                {
                    match = TYPE_AR_MATCH;
                }
                else
                {
                    match = TYPE_MATCH;
                }
            }
            else if (SUBTITLE_SCTE == sub_comp_type)
            {
                /* By default returrn Preferred Type Match, since this entire
                 * thing is not even applicable to us! */
                match = PREFERRED_TYPE_MATCH;
            }
        }
        break;

        case SUB_TYPE_HARD_OF_HEARING_PREFERRED:
        {
            if (IsTTMLSubtitleHOH(subtitle_type) && (sub_comp_type == SUBTITLE_TTML))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if (IsTTXTSubtitleHOH(subtitle_type))
            {
                match = PREFERRED_TYPE_MATCH;
            }
            else if (IsTTXTSubtitleNormal(subtitle_type))
            {
                match = TYPE_MATCH;
            }
            else if (IsDVBSubtitleHOH(subtitle_type))
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type,aspect_ratio))
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
            else if (IsDVBSubtitleNormal(subtitle_type))
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type,aspect_ratio))
                {
                    match = TYPE_AR_MATCH;
                }
                else
                {
                    match = TYPE_MATCH;
                }
            }
            else if (SUBTITLE_SCTE == sub_comp_type)
            {
                /*
                                By default returrn Type Match, since this entire
                                thing is not even applicable to us!
                            */
                match = TYPE_MATCH;
            }
        }
        break;

        case SUB_TYPE_PREF_NOT_SET:
        {
            /*  The PREF_NOT_SET option is used to retain legacy flow (for projects not supporting HOH subtitles).
             *  In the old implementation, there was no distinction between Normal and HOH subtitle types. To retain
             *  this behaviour, we will always return "Preferred" match for both DVB and Teletext.
             *  But in the case of DVB subtitles we will also consider an aspect ratio match (even though this was
             *  not the original behaviour) */

            if (SUBTITLE_TTXT == sub_comp_type)
            {
                if ((IsTTXTSubtitleHOH(subtitle_type)) || (IsTTXTSubtitleNormal(subtitle_type)))
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
            else if (SUBTITLE_TTML == sub_comp_type)
            {
                if ((IsTTMLSubtitleHOH(subtitle_type)) || (IsTTMLSubtitleNormal(subtitle_type)))
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
            else if ( SUBTITLE_DVB == sub_comp_type )
            {
                if(DVBSubtitleAspectRatioMatch(subtitle_type,aspect_ratio))
                {
                    match = PREFERRED_TYPE_AR_MATCH;
                }
                else
                {
                    match = PREFERRED_TYPE_MATCH;
                }
            }
            else if ( SUBTITLE_SCTE == sub_comp_type )
            {
                /* By default returrn Preferred Type Match, since this entire
                 * thing is not even applicable to us! */
                match = PREFERRED_TYPE_MATCH;
            }
        }
        break;

        default:
            match = NO_MATCH;
        break;
    }

    return (match);
}


#ifdef CLOSED_CAPTIONS_USED
/************************************************************************************
 *  Function Name : GetClosedCaptionServiceId
 *
 *  Description   : The function checks the preference language corresponding to the preference level is
 *                        present in pmt (in case of 708) and gives back CC Service id , language and aspect ratio.
 *
 *  Parameters    : sub_module : subtitle module structure
 *                  pref_level : preference level
 *                  no_of_cc_pmt_elements_available : total no of 708 cc entries available in pmt
 *                  standard : CC 708 / 608
 *                  cc_selected_data : cc details corresponding to the pref level
 *                  cc_pmt_data : cc details from the pmt CC Descriptor.
 *
 *  Returns       : STATUS
 *
 ************************************************************************************/
static STATUS GetClosedCaptionServiceId( MODULE * sub_module,
                                              LANG_PREF pref_level,
                                              UBYTE no_of_cc_pmt_elements_available,
                                              SUBTITLE_STANDARD standard,
                                              EXTRA_CLOSED_CAPTION_STREAM_DATA * cc_selected_data,
                                              PMT_CLOSED_CAPTION_DATA * cc_pmt_data
                                            )
{

    STATUS    status        = NOT_OK;
    ISO639    pref_lang     = {{0}};
    UBYTE     count         = 0;
    ULONG     pmt_lang      = 0;

    EnquirePreferenceLanguage(sub_module, pref_level, &pref_lang);

    if (STANDARD_CC608 == standard)
    {

        if(LanguageMatch(CC1_LANG, &pref_lang))
        {
            cc_selected_data->cc_service_id   = CC608_SERVICE_ID_1;
            cc_selected_data->cc_service_type = CLOSED_CAPTION_SERVICE_608;
            cc_selected_data->aspect_ratio    = CLOSED_CAPTION_ASPECT_UNKNOWN;
            cc_selected_data->cc_lang         = pref_lang.lang[0] << 16 | pref_lang.lang[1] << 8 | pref_lang.lang[2];
            status = OK;
        }
        else if(LanguageMatch(CC2_LANG, &pref_lang))
        {
            cc_selected_data->cc_service_id   = CC608_SERVICE_ID_2;
            cc_selected_data->cc_service_type = CLOSED_CAPTION_SERVICE_608;
            cc_selected_data->aspect_ratio    = CLOSED_CAPTION_ASPECT_UNKNOWN;
            cc_selected_data->cc_lang         = pref_lang.lang[0] << 16 | pref_lang.lang[1] << 8 | pref_lang.lang[2];
            status = OK;
        }
        else if(LanguageMatch(CC3_LANG, &pref_lang))
        {
            cc_selected_data->cc_service_id   = CC608_SERVICE_ID_3;
            cc_selected_data->cc_service_type = CLOSED_CAPTION_SERVICE_608;
            cc_selected_data->aspect_ratio    = CLOSED_CAPTION_ASPECT_UNKNOWN;
            cc_selected_data->cc_lang         = pref_lang.lang[0] << 16 | pref_lang.lang[1] << 8 | pref_lang.lang[2];
            status = OK;
        }
        else if(LanguageMatch(CC4_LANG, &pref_lang))
        {
            cc_selected_data->cc_service_id   = CC608_SERVICE_ID_4;
            cc_selected_data->cc_service_type = CLOSED_CAPTION_SERVICE_608;
            cc_selected_data->aspect_ratio    = CLOSED_CAPTION_ASPECT_UNKNOWN;
            cc_selected_data->cc_lang         = pref_lang.lang[0] << 16 | pref_lang.lang[1] << 8 | pref_lang.lang[2];
            status = OK;
        }
    }
    else
    {

        /* CC-708 */

        for (count = 0; count < no_of_cc_pmt_elements_available; count++)
        {
            pmt_lang = cc_pmt_data[count].cc_details.cc_lang;
            /*
             * ULive01289826 : [SKY MEX] CC 708 language selection shall be similar
             * as that of Subtitles in case of Default language preference level.
             */
            if (LanguageMatch(pmt_lang, &pref_lang) || (DEFAULT_LANG == pref_level))
            {
                /* Language Match Found */
                /* In case of DEFAULT_LANG preference level, we will select the first 708 entry in the PMT CC Descriptor*/
                cc_selected_data->cc_service_id   = cc_pmt_data[count].cc_details.service_ID;
                cc_selected_data->aspect_ratio    = cc_pmt_data[count].cc_details.aspect_ratio;
                cc_selected_data->cc_service_type = CLOSED_CAPTION_SERVICE_708;
                cc_selected_data->easy_read       = cc_pmt_data[count].cc_details.easy_read;
                cc_selected_data->cc_lang         = pmt_lang;
                status                            = OK;
                break;
            }
        }
    }
    return (status);
}
#endif

static BOOLEAN IsValidSubLangStandard(SUBTITLE_STANDARD standard)
{
    BOOLEAN ret_status = FALSE;

    if ( (standard > STANDARD_NONE) && (standard <= STANDARD_TTML_SUBTITLE))
    {
        ret_status = TRUE;
    }
    return (ret_status);
}

#ifdef ENABLE_TTML_SUBTITLES
/*******************************************************************************
 *
 *  Function Name : ActionClearTTMLDevice
 *  Description   : Post and event to SDF task to clear TTML decoder
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS ActionClearTTMLDevice(void *payload)
{
    STATUS status = OK;

    TTML_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ActionClearTTMLDevice", "..."));

    TTML_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "Sending event SDF_EV_CLEAR_TTML_DEVICE","..."));

    OSQEasyPostDlyLoop(NULL, 0,
                            SDF_EV_QUEUE, SVM_TASK, SDF_TASK,
                            SDF_EV_CLEAR_TTML_DEVICE, 1, 0);

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ActionGetTtmlSegTimeline
 *  Description   : Get the ttml/smpte subtitle segment timelone from MS
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionGetTtmlSegTimeline(ClockValue pts ,ClockValue *seg_start_time)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc;
    TTML_Segment_Timeline   seg_timeline;

    if(OK == XCGetDefaultContextPcc(&pcc))
    {
        seg_timeline.segment_pts = pts;
        status = HDISHIM_GetDashSegTime(((XC_NWFILE_PRODUCER*)pcc->pprod)->nwfile_play_tag,&seg_timeline);
        if(status == OK)
        {
            *seg_start_time = seg_timeline.segment_start;
        }
    }

    return status;
}
#endif

#else /* ! ENABLE_SUBT_SUPPORT */

/*
 * Since subtitle is not enabled, returns invalid pid.
 */
void GetPreferedSubtitlePid(XCONNECTION xconnection, UBYTE *section, USHORT *subtitle_pid)
{
  if(subtitle_pid != NULL)
  {
     *subtitle_pid = 0xFFFF;
  }
  return;
}


/* Stubs for subtitle module */
/****************************************************************************
 *
 * Function Name: APISetSubtitleFont()
 *
 * Description: Function used to set the font for subtitle display. This will
 *    override all the previously registered lanagues through
 *    APIRegisterSubtitleFont().
 *
 * Parameter:
 *    font (IN) - font to be used.
 *
 * Returns:
 *    OK - Always
 *
 ***************************************************************************/
STATUS APISetSubtitleFont(const FONT *font)
{
    return (OK);
}

/****************************************************************************
 *
 * Function Name: APIRegisterSubtitleFonts()
 *
 * Description: This API is used to register the list of fonts with the
 *     Core for text based subtitles.
 *
 * Parameters:
 *    *subtitle_fonts (IN) - Pointer to a list of subtitle fonts. Each entry
 *                           in the list specifies the language and font details.
 *
 * Returns:
 *    OK - If the new font is registered with core.
 *    ILLEGAL_PARAMETER - If wrong parameter is passed or illegal flags for
 *                        subtitle fonts.
 *
 ***************************************************************************/
STATUS APIRegisterSubtitleFonts (
                const SUBTITLE_FONTS *subtitle_fonts,
                USHORT count )
{
    return (OK);
}

/****************************************************************************
 *
 * Function Name: APIRegisterTeletextTriplets()
 *
 * Description: This API added in Core 4.0 to have support for Latin G2
 *    character set for EBU subtitle. It will be used to register the multiple
 *    replacement triplets for different language with Core.
 *
 * Parameters:
 *    *teletext_triplet_details (IN) - Pointer to a list of replacement triplets
 *                                     . Each entry in the list specifies the
 *                                     language for which the triplete should
 *                                     be used.
 *
 * Returns:
 *    OK - If the new triplete list is registered with core.
 *    ILLEGAL_PARAMETER - If wrong parameter is passed or language is NULL for
 *                        an entries.
 *
 ***************************************************************************/
STATUS APIRegisterTeletextTriplets(
                    const TELETEXT_TRIPLET_DETAILS * teletext_triplet_details,
                    USHORT count)
{
    return (OK);
}

/*********************************************************************
 * Function: APISuspendSubtitles

 ******************************************************************************/
 /*!
 *
 * \brief                    This function used to suspend subtitle, without updating NVRAM.
 *
 * \param[in]            NA
 *
 * \return                  OK
 *********************************************************************/
STATUS APISuspendSubtitles(void)

{
    return (FEATURE_NOT_SUPPORTED);
}

/*********************************************************************
 * Function: APIResumeSubtitles

 ******************************************************************************/
 /*!
 *
 * \brief                    This function used to resume subtitle, without updating NVRAM.
 *
 * \param[in]            NA
 *
 * \return                  OK
 *********************************************************************/
STATUS APIResumeSubtitles(void)
{
    return (FEATURE_NOT_SUPPORTED);
}


/****************************************************************************
 *
 * Function Name: APISetAppExclusiveArea()
 *
 * Description: This API is used to set the exclusive screen area used by the application/epg
 *     and subtitles should not be displayed in this area when the player banner is up.
 *
 * Parameters:
 *    *app_exclusive_area (IN) - Pointer to the exclusive screen coordinates used by application.
 *
 * Returns:
 *    OK - If the exclusive area is successfulyy stored and appropriate and actions are taken.
 *    ILLEGAL_PARAMETER - If wrong parameter is passed.
 *
 *********************i******************************************************/
STATUS APISetAppExclusiveArea (
                OSD_WINDOW *app_exclusive_area )
{
    return (OK);
}
/**************************************************************************
 Function Name:    SubfiltbufTtxtPacketStatus ()
 Description:        Checks whether there is a whole, uncorrupt packet in the buffer
 Parameters:        DATA_FILTER_BUFFER *self
 Changes:
 Returns:            PS_PACKET_COMPLETE, PS_PACKET_INCOMPLETE

 ***************************************************************************/
STATUS SubfiltbufTtxtPacketStatus(DATA_FILTER_BUFFER *self)
{
    return (PS_PACKET_INCOMPLETE);
}

/****************************************************************************
 *
 * Function Name: SetSubtitleResolution()
 *
 * Description: Sets the subtitle OSD resolution.
 *
 * Parameters:
 *    new_resolution (IN) - New resolution value.
 *
 * Returns: None.
 *
 ***************************************************************************/
void SetSubtitleResolution (USHORT screen_width, USHORT screen_height)
{

}

static void GetSubtitlesPid( MODULE * subtitle_module,
                               USHORT   service_id,
                               USHORT * es_pid
                             )
{
    return;
}

static STATUS SendSubtitlesEnable(MODULE *self)
{
    return(OK);
}
#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
void StopSubtitles(void)
{
    return;
}
void StartSubtitles(void)
{
    return;
}
void NotifyPlaybackBufferedStatus(BOOLEAN buffered_status)
{
    return;
}
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */
static STATUS SendSubtitlesDisable(MODULE *self)
{
    return(OK);
}
void SuspendSubtitles(void)
{
    return;
}
void ResumeSubtitles(void)
{
    return;
}
BOOLEAN IsSCTESubtitlesEnabled( void )
{
    return FALSE;
}
#endif
