/*********************************************************************************
*           Copyright (c) 2024       : NDS - News Digital Systems                *
*                                                                                *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                 *
**********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.          *
* without whose prior written permission its contents must not be published,     *
* adapted or reproduced in any form or disclosed or issued to any third party.   *
******************************************************************************   *
*                                                                                *
*  Project Name             :  AppEngine                                         *
*  Task/Module Name         :  main interface for channel segmentation           *
*  File Name                :  channelsegmentation.c                             *
*  Author                   :  Basavantakumar                                    *
*  Originated               :                                                    *
*                                                                                *
*  Description              :  Interface for channel segmentation module         *
*                                                                                *
*********************************************************************************/

/* General Includes */

#include <time.h>
#include "type.h"
#include "device.h"

#include<stdio.h> 
#include <string.h> 

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicagen.h"
#include "locator.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "states.h"
#include "appevent.h"
#include "caservicemapping.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "cscampaign.h"
#include "csprofile.h"
#include "csutil.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CHANNELSEGMENTATION_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/************ Enums definations ******************************/

/********************* typedef and structures *****************************/


/************ static Global variables *******************************/
static BOOLEAN f_bootup_cs_generate_list = TRUE;
static TIMEUTIL_TIMER f_tune_callback_timer = {0, NULL, NULL};
static BOOLEAN f_tune_callback_timer_running = FALSE;
static LOCATOR f_original_serv_loc;
static ServiceTunebackStatusListener f_tuneback_listener;

/***************************static function declarations ***********************/
static STATUS StartTuneBackTimer(_in_ ULONG timer_end_time, _in_ LOCATOR *original_serv_loc);
static STATUS TuneBackTimeoutProc(_in_ TIMEUTIL_TIMER *Timer);
static STATUS GetUserProfiles(_out_ UBYTE *num_profiles, _out_ UBYTE *user_profiles);
static void StopTuneBackTimer(void);

/***********************Interface implemenation ***************************/

STATUS ENGAPICSGetSwitchedServiceInfo(_in_ LOCATOR *serv_loc,
                                                   _out_ SWITCHED_SERVICE_INFO *switched_serv_info)
{
    STATUS status = ERROR;
    SERVICE_REF srv_ref = {0};
    CS_PROFILE_ID_LIST profile_id_list = {0, {0}};
    SERVICE_CAMPAIGNS switched_campaign = {0, 0, 0, {0}, {0}};
    BOOLEAN found = FALSE;
    UBYTE card_status = CA_CARD_REMOVED;

    EPGE_ENTRY_DBG(("ENGAPICSGetSwitchedServiceInfo"));
    PRINT_START_TIMESTAMP(__func__);

    do {
        if ((NULL == serv_loc) || (NULL == switched_serv_info))
        {
            EPGE_DBG(("ENGAPICSGetSwitchedServiceInfo: NULL parameter passed"));
            break;
        }
        
        ENGAPIVideoguardGetCardStatus(&card_status);
        if (CA_CARD_REMOVED == card_status)
        {
            EPGE_DBG(("ENGAPICSGetSwitchedServiceInfo: card is removed"));
            break;
        }
        
        EPGE_DBG(("ENGAPICSGetSwitchedServiceInfo:original service_id = %d",serv_loc->loc.srv_ref.service_id));
        srv_ref = serv_loc->loc.srv_ref;
        
        status = CSPROFILE_GetApplicableProfiles(&profile_id_list);
        if (OK != status)
        {
            EPGE_DBG(("ENGAPICSGetSwitchedServiceInfo: user applicable profles not available"));
            break;
        }
        
        if (TRUE == CSCAMPAIGN_IsEnhancedSegmentedservice(srv_ref.service_id))
        {
            found = CSCAMPAIGN_GetSwitchedServiceCampaign(srv_ref.service_id, &profile_id_list, &switched_campaign);
        }
        else
        {
            EPGE_DBG(("ENGAPICSGetSwitchedServiceInfo: no segment available"));
            status = NOT_OK;
        }
        
        if (TRUE == found)
        {
            status = DVBSIM_GetLocatorByDVBServiceId(switched_campaign.service_id, &switched_serv_info->switched_serv_loc);
            EPGE_DBG(("ENGAPICSGetSwitchedServiceInfo: DVBSIM_GetLocatorByDVBServiceId: status = %d",status));
            if (OK == status)
            {
                memcpy_s(&switched_serv_info->original_serv_loc, sizeof(LOCATOR), serv_loc, sizeof(LOCATOR));
                switched_serv_info->slot_end_time = switched_campaign.end_time;
                memcpy_s(&switched_serv_info->audio_lang, sizeof(ISO639), &switched_campaign.audio_lang ,sizeof(ISO639));
            }
        }
        else
        {
            status = NOT_OK;
        }
    }while (FALSE);
    
    PRINT_END_TIMESTAMP(__func__);
    EPGE_DBG(("ENGAPICSGetSwitchedServiceInfo: status = %d",status));
    EPGE_EXIT_DBG(("ENGAPICSGetSwitchedServiceInfo"));
    return status;
}

void ENGAPICSRegisterTunebackStatusListener(_in_ ServiceTunebackStatusListener tune_listener)
{
    EPGE_ENTRY_DBG(("ENGAPICSRegisterTunebackStatusListener"));

    EPGE_DBG(("ENGAPICSRegisterTunebackStatusListener handler = %u",tune_listener));
    f_tuneback_listener = tune_listener;
    EPGE_EXIT_DBG(("ENGAPICSRegisterTunebackStatusListener"));
}

void ENGAPICSSetSwitchedServiceData(_in_ SWITCHED_SERVICE_INFO *switched_serv_info)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPICSSetSwitchedServiceData"));
    if (NULL != switched_serv_info)
    {
        if (f_tune_callback_timer_running == TRUE )
        {
            StopTuneBackTimer();
        }    
        status = StartTuneBackTimer(switched_serv_info->slot_end_time, &switched_serv_info->original_serv_loc);
    }
    EPGE_DBG(("ENGAPICSSetSwitchedServiceData: status = %d", status));
    EPGE_EXIT_DBG(("ENGAPICSSetSwitchedServiceData"));
}

STATUS ENGAPICSGetDiagnosticsInfo(_out_ CS_DIAGNOSTICS_INFO *diagnostics)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPICSGetDiagnosticsInfo: Entry"));
    EPGE_DBG(("ENGAPICSGetDiagnosticsInfo: diagnostics = %p",diagnostics));
    if (NULL != diagnostics)
    {
        status = CSCAMPAIGN_GetCampaignFileInfo(&diagnostics->campaign_version, diagnostics->campaign_file_name);
        status |= CSCAMPAIGN_GetSchemaVersion(&diagnostics->schema_version);
        status |= CSPROFILE_GetProfileFileInfo(&diagnostics->profile_version, diagnostics->profile_file_name);
        status |= GetUserProfiles(&diagnostics->num_profile, diagnostics->applicable_profiles);
    }
    EPGE_EXIT_DBG(("ENGAPICSGetDiagnosticsInfo: Exit"));
    return status;
}

/***********************Internal module speciifc functions implemenation ***************************/

/*EPG will request for switched service info from first tune, prepare the list*/
void CS_HandleTableUpdate(_in_ USHORT table_id)
{
    STATUS status = NOT_OK;
    BOOLEAN is_loaded = FALSE;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;

    EPGE_ENTRY_DBG(("CS_HandleTableUpdate: Entry"));
    EPGE_DBG(("CS_HandleTableUpdate: table_id = %d, f_bootup_cs_generate_list = %d",table_id, f_bootup_cs_generate_list));

    if (TRUE == f_bootup_cs_generate_list)
    {
        if (NIT_TABLE_ID == table_id)
        {
            status = ENGAPIDvbSimGetSITableLoadStatus(TDT_TABLE_ID, &is_loaded);
        }
        else if (TDT_TABLE_ID == table_id)
        {
            status = ENGAPIDvbSimGetSITableLoadStatus(NIT_TABLE_ID, &is_loaded);
        }
        EPGE_DBG(("CS_HandleTableUpdate: is_loaded = %d, status = %d",is_loaded, status));
        if (OK == status && TRUE == is_loaded)
        {
            CSPROFILE_LoadApplicableProfileList();
            CSCAMPAIGN_ProcessStoredCampaignFile(&result);
            f_bootup_cs_generate_list = FALSE;
        }
    }
    EPGE_EXIT_DBG(("CS_HandleTableUpdate: Exit"));
}

void CS_HandleStartLive(void)
{
    EPGE_DBG(("CS_HandleStartLive: Entry"));
    CSACQUISITION_AcquisitionStart();
    EPGE_EXIT_DBG(("CS_HandleStartLive: Exit"));
}

void CS_HandleCardStaus(UBYTE card_status)
{
    EPGE_ENTRY_DBG(("CS_HandleCardStaus: Entry"));
    CSPROFILE_HandleCardStatus(card_status);
    EPGE_EXIT_DBG(("CS_HandleCardStaus: Exit"));
}

void CS_HandleStreamEvent(void)
{
    EPGE_DBG(("CS_HandleStreamEvent: Entry"));
    if(f_tune_callback_timer_running == TRUE)
    {
        StopTuneBackTimer();
    }
    EPGE_EXIT_DBG(("CS_HandleStreamEvent: Exit"));
}

STATUS ENGAPICSGetCampaignPromoTextInfo(_out_ CAMPAIGN_PROMOTEXT_INFO *campaign_promotext_info)
{
    STATUS status = NOT_OK;
    NVRAM_GENERAL_SETTINGS general_settings = {0};
#ifdef CS_DBUG_PRINT
    USHORT text_index = 0;
    const UBYTE *promo_text_bytes = NULL;
#endif
    EPGE_DBG(("ENGAPICSGetCampaignPromoTextInfo: entry, output = %p", (void *)campaign_promotext_info));
    do
    {
        if (NULL == campaign_promotext_info)
        {
            EPGE_ERROR_DBG(("ENGAPICSGetCampaignPromoTextInfo: output argument is NULL"));
            break;
        }

        campaign_promotext_info->length = 0;
        campaign_promotext_info->text = NULL;

        status = STORAGE_API_GetGeneralSettings(&general_settings);
        EPGE_DBG(("ENGAPICSGetCampaignPromoTextInfo: STORAGE_API_GetGeneralSettings status = %d", (int)status));
        if (OK != status)
        {
            EPGE_ERROR_DBG(("ENGAPICSGetCampaignPromoTextInfo: cannot retrieve box language, status = %d", (int)status));
            break;
        }
        EPGE_DBG(("ENGAPICSGetCampaignPromoTextInfo: box language = %c%c%c",
            general_settings.box_language.lang[0], general_settings.box_language.lang[1],
            general_settings.box_language.lang[2]));

        status = CSCAMPAIGN_GetPromoTextInfo(&general_settings.box_language, campaign_promotext_info);
        if (OK == status)
        {
            EPGE_DBG(("ENGAPICSGetCampaignPromoTextInfo: language = %c%c%c, length = %u, showBalance = %u, showDueDate = %u",
                campaign_promotext_info->lang_code.lang[0], campaign_promotext_info->lang_code.lang[1],
                campaign_promotext_info->lang_code.lang[2], (unsigned int)campaign_promotext_info->length,
                (unsigned int)campaign_promotext_info->showBalance, (unsigned int)campaign_promotext_info->showDueDate));
#ifdef CS_DBUG_PRINT
            promo_text_bytes = campaign_promotext_info->text;
            if (NULL != promo_text_bytes)
            {
                printf("\n ENGAPICSGetCampaignPromoTextInfo: promo text bytes of length [%u]=", campaign_promotext_info->length);
                for (text_index = 0; text_index < campaign_promotext_info->length; text_index++)
                {
                    printf(" %02X", (unsigned int)promo_text_bytes[text_index]);
                }
                printf("\n");
            }
#endif
        }
        else
        {
            EPGE_DBG(("ENGAPICSGetCampaignPromoTextInfo: no applicable promo text returned , status = %d", (int)status));
        }
    } while (FALSE);

    return status;
}

/*********************** static function implementation *******************/

static STATUS StartTuneBackTimer(_in_ ULONG timer_end_time, _in_ LOCATOR *original_serv_loc)
{
    STATUS status = NOT_OK;
    ULONG current_time = 0;

    if (NULL == original_serv_loc)
    {
        EPGE_DBG(("StartTuneBackTimer: original_serv_loc is NULL"));
        return NOT_OK;
    }

    status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);
    if (OK == status)
    {
        if (current_time < timer_end_time)
        {
            memset_s(&f_original_serv_loc, sizeof(LOCATOR), 0, sizeof(LOCATOR));
            memcpy_s(&f_original_serv_loc, sizeof(LOCATOR), original_serv_loc, sizeof(LOCATOR));
            f_tune_callback_timer.delay = (timer_end_time - current_time);
            f_tune_callback_timer.timer_proc = TuneBackTimeoutProc;
            TIMEUTIL_SetTimer(&f_tune_callback_timer);
            f_tune_callback_timer_running = TRUE;           
        }
        else
        {
            status = NOT_OK;
        }
    }

    return status;
}

static STATUS TuneBackTimeoutProc(_in_ TIMEUTIL_TIMER *Timer)
{
    STATUS status = ERROR;

    EPGE_DBG(("TuneBackTimeoutProc: Timer: %p", Timer));

    f_tune_callback_timer_running = FALSE;
    if (ENGAPIStatesGetApplicationType() == A_EPG)
    {
        EPGE_DBG(("TuneBackTimeoutProc: Notify EPG"));
        if (NULL != f_tuneback_listener)
        {
            f_tuneback_listener(&f_original_serv_loc);
            status = OK;
        }
        else
        {
            EPGE_DBG(("TuneBackTimeoutProc: Tune Callback not registered"));
        }       
    }
    else
    {
         EPGE_DBG(("TuneBackTimeoutProc: terminating ITV to notify the EPG"));
         /* ITV is running, exit it and reload EPG */
         ENGAPIAppStateSetLastITVExitEvent(AP_EV_ITV_EXIT_TUNE_BACK_TIMER_EXPIRED);
         ApplicationExitInteractive();
    }   
    EPGE_DBG(("TuneBackTimeoutProc: return status: %u", status));
    return status;
}

static void StopTuneBackTimer(void)
{
    TIMEUTIL_ClearTimer(&f_tune_callback_timer);
    f_tune_callback_timer_running = FALSE;  
}

static STATUS GetUserProfiles(_out_ UBYTE *num_profiles, _out_ UBYTE *user_profiles)
{
    STATUS status = NOT_OK;
    CS_PROFILE_ID_LIST profiles = {0, {0}};

    if ((NULL == num_profiles) || (NULL == user_profiles))
    {
        EPGE_ERROR_DBG(("GetUserProfiles: invalid output parameter"));
        return NOT_OK;
    }
    status = CSPROFILE_GetApplicableProfiles(&profiles);
    if (OK == status)
    {
        *num_profiles = profiles.num_profiles;
        if (profiles.num_profiles > 0)
        {
            memcpy_s(user_profiles, (EPGE_NV_MAX_CS_APPLICABLE_PROFILES * sizeof(UBYTE)),
                profiles.profile_ids, (profiles.num_profiles * sizeof(UBYTE)));
        }
    }
    else
    {
        *num_profiles = 0;
    }
    return status;
}

