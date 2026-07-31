/******************************************************************************
*           Copyright (c) 2013       : CISCo systems inc                      *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Statistics Engine Initialiser                       *
*  File Name           :  statengineinit.c......                              *
*  Author              :  Supreet Kaur                                        *
*  Originated          :  20/05/2019 .                                        *
*                                                                             *
*  Description         :   Infrastructure for initialisation of stat Engine.  *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:          $$Author:           $$Date:                        $   *
*                                                                             *
******************************************************************************/

/* Standard header files. */
#include <time.h>
#include <string.h>

/* System specefic headers */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* Core specefic headers*/
#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidld.h"
#include "apievent.h"
#include "apisienq.h"
#include "apimodem.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* SE Specefic */
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "statengineinit.h"



/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  printf params;printf("\n")
#else
    #define EPGE_DBG(params)
#endif

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
#define EPGE_ENTRY_DBG(params) printf params;printf("\n")
#else
#define EPGE_ENTRY_DBG(params)
#endif

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
#define EPGE_EXIT_DBG(params) printf params;printf("\n")
#else
#define EPGE_EXIT_DBG(params)
#endif


/****************************Static Functions Declaration *************************************/
static SESTATUS GetServiceInfo(_in_ const SE_SERVICE_REF *se_svc_ref,
                    _out_ SE_DVB_SERVICE_INFO *se_dvb_svc_info);

static SESTATUS GetCurrentTime(_in_out_ SE_TIME_STAMP *t_time);

static SESTATUS PseudoChannelToServiceRef(_in_ SEUSHORT pseudo_ch_no, _out_ SE_SERVICE_REF *svc_ref);

static STATUS SetSuppressionListsWithStatEngine(void);

static void CopySuppressedSvcListToSESuppressedSvcList(_in_ STAT_ENG_SERVICE_SUPPRESSION_LIST *supp_svc,
            _out_ SE_CFG_SERVICE_SUPPRESS *se_svc_suppression_list);

static STATUS getServiceGenreInfo (SERVICE_REF *svc_ref,DVB_SERVICE_GENRE_INFO *svc_genre_info);

static STATUS PopulateSEListParamFromChannelType(_in_     SE_CHANNEL_LIST_TYPE  list_type,
                                         _out_    SE_LIST_PARAM        *se_list_param,
                                         _in_out_ USHORT               *max_count);

#ifdef STATENGINEINIT_DEBUG
static void PRINT_SUPP_SVC_LIST(STAT_ENG_SERVICE_SUPPRESSION_LIST *autofav_suppressed_svcs);
static void PRINT_SUPP_GENRE_LIST(STAT_ENG_GENRE_SUPPRESSION_LIST *autofav_suppressed_genres);
#endif /*STATENGINEINIT_DEBUG*/


/****************************************************************************************
                                INTERNAL FUNCTIONS EXPOSED
*****************************************************************************************/

STATUS STATISTICS_ENGINE_Init(void)
{
    STATUS status = OK;
    SESTATUS se_status = SESTATUS_ERROR;
    STAT_ENG_CONFIG_PARAMS se_client_config_params = {0, 0, 0, 0, {0},{0}};
    UBYTE  week_imp_index = 0;
    UBYTE  srv_type_index = 0;
    NVRAM_ACTIVE_USER active_user = {0};
    UBYTE user_id = 0;
    STAT_ENG_GENRE_COMBOS client_all_genre_combos[SE_MAX_MAIN_GENRES] = {0};
    UBYTE size_of_genre_combos = 0;
    SE_CFG_ALL_GENRE_COMBOS se_all_genre_combos= {0,0};

    EPGE_ENTRY_DBG(("STATISTICS_ENGINE_Init()"));

    if (CLIENT_IsMultiUserStatisticsEngineSupported() == TRUE)
    {
        EPGE_DBG(("STATISTICS_ENGINE_Init(): Multi user SE supported"));
        /* Initialize the user id. */
        status = NVRAM_GetActiveUser (&active_user);
        if(status == OK)
        {
            user_id = (UBYTE)active_user.user_id;

            se_status = SECONFIGAPI_SetConfigParam(SE_CFG_USER_ID,(SEUBYTE*) &user_id);
            EPGE_DBG(("STATISTICS_ENGINE_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_USER_ID)"
                " returned status [%d]", se_status ));
        }
    }

    if(status == OK)
    {

        EPGE_DBG(("STATISTICS_ENGINE_Init() :: Read value from Client"));
        status = CLIENT_GetSEConfigParams(&se_client_config_params);
    }

    if(status == OK)
    {
        se_status = SECONFIGAPI_SetConfigParam(SE_CFG_MIN_THRESHOLD_TIME,
            &se_client_config_params.min_threshold_time);
        EPGE_DBG(("STATISTICS_ENGINE_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_MIN_THRESHOLD_TIME)"
            " returned status [%d]", se_status ));

        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_MAX_IDLE_TIME,
            &se_client_config_params.idle_time);
        EPGE_DBG(("STATISTICS_ENGINE_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_MAX_IDLE_TIME)"
            " returned status [%d]", se_status ));

        /* Set Channel change weitage details with Statistics Engine. */
        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE,
                        (SE_CH_CHANGE_WEIGHTAGE*) &se_client_config_params.channel_change_weightage);
        EPGE_DBG(("STATISTICS_ENGINE_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE)"
            " returned status [%d]", se_status ));

        /* Set Week Importance details with Statistics Engine. */
        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE,
                        (SE_CH_CHANGE_WEEK_IMPORTANCE*) &se_client_config_params.stat_eng_week_imp);
        EPGE_DBG(("STATISTICS_ENGINE_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE)"
            " returned status [%d]", se_status ));

        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION,
            &se_client_config_params.data_overwrite_duration);
        EPGE_DBG(("STATISTICS_ENGINE_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION)"
            " returned status [%d]", se_status ));

        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_MIN_PERSIST_DURATION,
            &se_client_config_params.min_persist_duration);
        EPGE_DBG(("STATISTICS_ENGINE_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_MIN_PERSIST_DURATION)"
            " returned status [%d]", se_status ));

        se_status |= SEHPAPI_RegisterSvcQueryFunc(GetServiceInfo);
        se_status |= SEHPAPI_RegisterTimeQueryFunc(GetCurrentTime);
        se_status |= SEHAPI_RegisterPseudoChannelToSvcRefFunc(PseudoChannelToServiceRef);

        status = SetSuppressionListsWithStatEngine();

        EPGE_DBG(("STATISTICS_ENGINE_Init(): SEHPAPI_RegisterSvcQueryFunc() &"
            " SEHPAPI_RegisterTimeQueryFunc() returned status [%d]", se_status ));

        status = CLIENT_GetSEAllGenreCombinations(client_all_genre_combos, &size_of_genre_combos);
        if(status == OK)
        {
            se_all_genre_combos.size = size_of_genre_combos;
            memcpy(se_all_genre_combos.all_genres, client_all_genre_combos, sizeof(STAT_ENG_GENRE_COMBOS)*SE_MAX_MAIN_GENRES);
            se_status = SECONFIGAPI_SetConfigParam(SE_CFG_ALL_GENRE_COMBINATIONS, &se_all_genre_combos);
        }
    }
    if(se_status == SESTATUS_OK)
    {
        /* Initialize Statistics Engine. */
        SEINIT_InitSe();
    }
    else
    {
        status = ERROR;
    }

    EPGE_EXIT_DBG(("STATISTICS_ENGINE_Init: status [%d]", status));
    return status;
}

STATUS STATISTICS_ENGINE_HandleChannelChange(_in_ SERVICE_REF *svc_ref)
{
    STATUS status = OK;
    SESTATUS se_status = SESTATUS_ERROR;
    SE_DVB_SERVICE_INFO se_dvb_svc_info = {0,{0},0,0};
    SE_CHANNEL_CHANGE_LOG_PL se_payload = {{0},{0}};
    USHORT count = 0;
    BOOLEAN log_channel = TRUE;

    EPGE_ENTRY_DBG(("STATISTICS_ENGINE_HandleChannelChange()"));

    if (svc_ref != NULL)
    {
        EPGE_DBG(("STATISTICS_ENGINE_HandleChannelChange: called with svc_ref [%d, %d, %d]",
              svc_ref->service_id, svc_ref->transport_stream_id, svc_ref->original_network_id));
        se_payload.se_svc_ref.service_id = svc_ref->service_id;
        se_payload.se_svc_ref.transport_stream_id = svc_ref->transport_stream_id;
        se_payload.se_svc_ref.original_network_id = svc_ref->original_network_id;


        se_status = GetCurrentTime(&se_payload.time_stamp);
        EPGE_DBG(("STATISTICS_ENGINE_HandleChannelChange: GetCurrentTime() returned "
            "time stamp (Day, Min, Sec): [%d, %d, %ld]",se_payload.time_stamp.day,
            se_payload.time_stamp.mins, se_payload.time_stamp.secs));

        if (se_status == SESTATUS_OK)
        {
            status = GetServiceInfo(&se_payload.se_svc_ref, &se_dvb_svc_info);
            EPGE_DBG(("STATISTICS_ENGINE_HandleChannelChange: GetCurrentTime()"
                " returned status [%d], svc_type [0x%x]",status, se_dvb_svc_info.serv_type));

            se_status = SEFEEDERAPI_LogChannelChange(&se_payload);
            EPGE_DBG(("SEFEEDERAPI_LogChannelChange() returned se_status [%d]", se_status));
        }
    }

    if (se_status != SESTATUS_OK)
    {
        status = ERROR;
    }

    EPGE_EXIT_DBG(("STATISTICS_ENGINE_HandleChannelChange: status [%d]", status));
    return status;
}

STATUS STATISTICS_ENGINE_HandleStandby(OPERATING_MODES operating_mode)
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;

    SE_STANDBY_LOG_PL se_payload = {0, {0}};

    EPGE_ENTRY_DBG(("STATISTICS_ENGINE_HandleStandby()"));

    EPGE_DBG(("STATISTICS_ENGINE_HandleStandby(): called with operating_mode[%d]", operating_mode));

    se_status = GetCurrentTime(&se_payload.time_stamp);

    if (se_status == SESTATUS_OK)
    {
        switch(operating_mode)
        {
            case NORMAL_MODE:
                se_payload.se_mode = SE_NORMAL_MODE;
                break;
            case STANDBY_MODE:
                se_payload.se_mode = SE_STANDBY_MODE;
                break;
            case SHUTDOWN_MODE:
                se_payload.se_mode = SE_SHUTDOWN_MODE;
                break;
            default: break;
        }

        se_status = SEFEEDERAPI_LogStandby(&se_payload);
        EPGE_DBG(("STATISTICS_ENGINE_HandleStandby(): SEFEEDERAPI_LogStandby()"
                " returns status [%d]", se_status));

        if (se_status == SESTATUS_OK)
        {
            status = OK;
        }
    }

    EPGE_EXIT_DBG(("STATISTICS_ENGINE_HandleStandby: status [%d]",status));
    return status;
}

static SESTATUS GetServiceInfo(_in_ const SE_SERVICE_REF *se_svc_ref,
            _out_ SE_DVB_SERVICE_INFO *se_dvb_svc_info)
{
    STATUS status = ERROR;
    SEUBYTE genre_index = 0;
    SESTATUS se_status = SESTATUS_ERROR;
    DVB_SERVICE_GENRE_INFO svc_genre_info = {0};
    USHORT bouquet_id = 0;

    if (se_svc_ref != NULL && se_dvb_svc_info != NULL)
    {    
        se_dvb_svc_info->serv_ref = *se_svc_ref;

        status =  APIServiceRefToPseudoCh((const SERVICE_REF *)&se_dvb_svc_info->serv_ref,&se_dvb_svc_info->pseudo_ch,BAT);
        if (OK == VIDEOGUARD_GetBouquetID(&bouquet_id))
        {
            APIBouquetServiceType(bouquet_id,(const SERVICE_REF *)&se_dvb_svc_info->serv_ref,(UBYTE*)&se_dvb_svc_info->serv_type);
        }

        getServiceGenreInfo((const SERVICE_REF *)&se_dvb_svc_info->serv_ref,&svc_genre_info);
        se_dvb_svc_info->num_of_genres = svc_genre_info.genre_list_size;
        for (genre_index = 0; genre_index < se_dvb_svc_info->num_of_genres; genre_index++)
        {
            se_dvb_svc_info->service_genre[genre_index] = svc_genre_info.genre_list[genre_index];
        }

        if (status == OK)
        {
            se_status = SESTATUS_OK;
        }
        EPGE_DBG(("GetServiceInfo : status = %d, pseudo_ch = %d, Serv_Ref = {%d,%d,%d}, serv_type=%d, num_of_genres=%d",
            status,se_dvb_svc_info->pseudo_ch,se_dvb_svc_info->serv_ref.service_id, se_dvb_svc_info->serv_ref.transport_stream_id,
            se_dvb_svc_info->serv_ref.original_network_id,se_dvb_svc_info->serv_type,se_dvb_svc_info->num_of_genres));
    }    

    return se_status;
}

static STATUS getServiceGenreInfo (SERVICE_REF *svc_ref,
        DVB_SERVICE_GENRE_INFO *svc_genre_info)
{
    STATUS              status                  = ERROR;
    EPG_INFO_FROM_SDT   genre_epg_info_from_sdt = {0};
    UBYTE               count = 0;

    status = APIGetSDTEpgInformation(*svc_ref, &genre_epg_info_from_sdt);

    EPGE_DBG(("getServiceGenreInfo: APIGetSDTEpgInformation() status [%d] No. of genres [%d]", 
        status, genre_epg_info_from_sdt.num_of_genres));

    for (count = 0; count < genre_epg_info_from_sdt.num_of_genres; count++)
    {
        svc_genre_info->genre_list[count] =
            genre_epg_info_from_sdt.service_genre_bytes[count];
    }

    svc_genre_info->genre_list_size = genre_epg_info_from_sdt.num_of_genres;

    return status;
}

static SESTATUS GetCurrentTime(_in_out_ SE_TIME_STAMP *t_time)
{
    SESTATUS se_status = SESTATUS_ERROR;
    STATUS status = ERROR;
    NDS_TIME nds_time = {0};

    if (t_time != NULL)
    {
        status = APIGetUtcNdsCurrentTime(&nds_time);
        EPGE_DBG(("GetCurrentTime(): APIGetUtcNdsCurrentTime() returns"
                            "status [%d], Time (mutc, mjd) [%ld, %d]",status, nds_time.mutc, nds_time.mjd));
        if (status == OK)
        {
            t_time->day     = nds_time.mjd;
            t_time->mins    = nds_time.mutc / 60;
            t_time->secs    = nds_time.mutc;

            se_status = SESTATUS_OK;
        }
    }

    return se_status;
}

static SESTATUS PseudoChannelToServiceRef(_in_ SEUSHORT pseudo_ch_no, _out_ SE_SERVICE_REF *svc_ref)
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;
   
    status = APIPseudoChToServiceRef((USHORT)pseudo_ch_no,(SERVICE_REF*)svc_ref,BAT);
    if (status == OK)
    {
        se_status = SESTATUS_OK;
    }
    EPGE_DBG(("PseudoChannelToServiceRef : pseudo_ch = %d, Serv_Ref = {%d,%d,%d}",
        pseudo_ch_no, svc_ref->service_id, svc_ref->transport_stream_id, svc_ref->original_network_id));

    return se_status;
}

static STATUS SetSuppressionListsWithStatEngine()
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;
    STAT_ENG_SERVICE_SUPPRESSION_LIST client_service_suppression_list = {0,0};
    SE_CFG_SERVICE_SUPPRESS se_svc_suppression_list = {0};
    SE_SERVICE_REF  se_suppressed_svcs[SAFE_ARRAY_SIZE(MAX_SE_SUPPRESSED_SERVICES)] = {{0}};
    
    STAT_ENG_GENRE_SUPPRESSION_LIST client_genre_suppression_list = {0,0};
    SE_CFG_SERVICE_GENRE_SUPPRESS se_genre_suppression_list = {0};

    STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST client_svc_type_suppression_list = {0,{0}}; 
    SE_CFG_SERVICE_TYPE_SUPPRESS se_svc_type_suppression_list = {0};

    /*Read client specific suppressed service list from client.h and set it in Statistics Engine*/
    status = CLIENT_GetSEServiceSuppressionList(&client_service_suppression_list);
    EPGE_DBG(("SetSuppressionListsWithStatEngine(): CLIENT_GetSEServiceSuppressionList()"
            " returned status [%d]", status));
#ifdef STATENGINEINIT_DEBUG
    PRINT_SUPP_SVC_LIST(&client_service_suppression_list);
#endif
    if (status == OK && client_service_suppression_list.size > 0)
    {
        se_svc_suppression_list.se_service_ref = se_suppressed_svcs;
        CopySuppressedSvcListToSESuppressedSvcList(&client_service_suppression_list,
            &se_svc_suppression_list);

        se_status = SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_SUPPRESSION ,
            &se_svc_suppression_list);
        EPGE_DBG(("SetSuppressionListsWithStatEngine(): SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_SUPPRESSION)"
            " returned status [%d]", se_status ));
    }


    /* Read client specific  Genre Suppression List from client.h and set it in Statistics Engine*/

    status = CLIENT_GetSEGenreSuppressionList(&client_genre_suppression_list);
    EPGE_DBG(("SetSuppressionListsWithStatEngine(): CLIENT_GetSEGenreSuppressionList()"
        " returned status [%d]", status));
    if ((status == OK) && (client_genre_suppression_list.size > 0))
    {
        se_genre_suppression_list.genre = client_genre_suppression_list.genre;
        se_genre_suppression_list.size = (SEUBYTE) client_genre_suppression_list.size;

        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_GENRE_SUPPRESSION,
            &se_genre_suppression_list);
        EPGE_DBG(("SetSuppressionListsWithStatEngine(): SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_GENRE_SUPPRESSION)"
            " returned status [%d]", se_status ));
    }

    /* Read client specific Service Type Suppression List from client.h and set it in Statistics Engine*/
    
        status = CLIENT_GetSEServiceTypeSuppressionList(&client_svc_type_suppression_list);
        EPGE_DBG(("SetSuppressionListsWithStatEngine(): CLIENT_GetSEServiceTypeSuppressionList()"
            " returned status [%d]", status));
        if ((status == OK) && (client_svc_type_suppression_list.size > 0))
        {
            se_svc_type_suppression_list.service_type = client_svc_type_suppression_list.service_type;
            se_svc_type_suppression_list.size = (SEUBYTE) client_svc_type_suppression_list.size;
    
            se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_TYPE_SUPPRESSION,
                &se_svc_type_suppression_list);
            EPGE_DBG(("SetSuppressionListsWithStatEngine(): SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_TYPE_SUPPRESSION)"
                " returned status [%d]", se_status ));
        }

    if (se_status != SESTATUS_OK)
    {
        status = ERROR;
    }
    return status;
}


static void CopySuppressedSvcListToSESuppressedSvcList(_in_ STAT_ENG_SERVICE_SUPPRESSION_LIST *supp_svc,
            _out_ SE_CFG_SERVICE_SUPPRESS *se_svc_suppression_list)
{
    USHORT count = 0;

    se_svc_suppression_list->size = supp_svc->size;
    for (count = 0; count < supp_svc->size; count++)
    {
        se_svc_suppression_list->se_service_ref[count].service_id =
                supp_svc->se_service_ref[count].service_id;
        se_svc_suppression_list->se_service_ref[count].transport_stream_id =
                supp_svc->se_service_ref[count].transport_stream_id;
        se_svc_suppression_list->se_service_ref[count].original_network_id =
                supp_svc->se_service_ref[count].original_network_id;
    }
}

/****************************************************************************
 * Function      : PopulateSEListParamFromChannelType
 * Description   : Resolves the StatEngine query parameters and the request
 *                 cap for a given channel list type. Also reads the active
 *                 user ID from StatEngine config and sets list_user_id.
 *
 * Parameters    : list_type     [in]     SE_CHANNEL_LIST_TYPE_MOST_WATCHED or
 *                                        SE_CHANNEL_LIST_TYPE_RECENT_WATCHED.
 *                 se_list_param [out]    StatEngine query parameters for the
 *                                        resolved route (including list_user_id).
 *                 max_count     [in/out] In:  Caller-requested maximum entry
 *                                        count.
 *                                        Out: min(requested max, route hard
 *                                        cap).
 *
 * Returns       : OK    - list_type was recognised.
 *                 ERROR - list_type is not supported.
 ****************************************************************************/
static STATUS PopulateSEListParamFromChannelType(_in_     SE_CHANNEL_LIST_TYPE  list_type,
                                         _out_    SE_LIST_PARAM        *se_list_param,
                                         _in_out_ USHORT               *max_count)
{
    STATUS  status = OK;
    USHORT  requested_max = *max_count;
    SEUBYTE active_user_id = 0;

    SECONFIGAPI_GetConfigParam(SE_CFG_USER_ID, &active_user_id);
    se_list_param->list_user_id = active_user_id;
    se_list_param->sort_order   = DESCENDING;
    se_list_param->filter       = NON_RADIO_CHANNELS;

    if (list_type == SE_CHANNEL_LIST_TYPE_MOST_WATCHED)
    {
        se_list_param->list_type  = MOST_WATCHED_CHANNEL;
        se_list_param->sort_type  = SE_LIST_SORT_TYPE_RANK;

        *max_count = (requested_max < (USHORT)SE_MAX_MOST_WATCHED_CHANNELS) ?
                       requested_max : (USHORT)SE_MAX_MOST_WATCHED_CHANNELS;
    }
    else if (list_type == SE_CHANNEL_LIST_TYPE_RECENT_WATCHED)
    {
        se_list_param->list_type  = RECENT_WATCHED_CHANNEL;
        se_list_param->sort_type  = SE_LIST_SORT_TYPE_TIME;

        *max_count = (requested_max < (USHORT)SE_MAX_RECENT_WATCHED_CHANNELS) ?
                       requested_max : (USHORT)SE_MAX_RECENT_WATCHED_CHANNELS;
    }
    else
    {
        /* Defensive branch: caller passed a list_type this API does not support. */
        EPGE_DBG(("PopulateSEListParamFromChannelType: unsupported list_type [%d]", list_type));
        status = ERROR;
    }

    return status;
}

/****************************************************************************
 * Function      : ENGAPIStatisticsEngineGetChannelLcnList
 * Description   : Returns channel LCNs for the requested watched/recent
 *                 list type by querying StatEngine.
 *
 * Parameters    : list_type [in]      Requested AppEngine channel list type.
 *                 count     [in/out]  In: maximum number of LCNs requested.
 *                                      Out: number of LCNs returned.
 *                 lcn_list  [out]     Caller-allocated LCN output buffer.
 *
 * Returns       : OK    - query completed successfully.
 *                 ERROR - invalid parameters or StatEngine failure.
 ****************************************************************************/
STATUS ENGAPIStatisticsEngineGetChannelLcnList(
    _in_     SE_CHANNEL_LIST_TYPE  list_type,
    _in_out_ USHORT *count,
    _out_    USHORT *lcn_list)
{
    STATUS             status = OK;
    SESTATUS           se_status = SESTATUS_OK;
    SE_LIST_PARAM      se_list_param = {0};
    SEUSHORT           num_items = 0;
    USHORT             capped_max = 0;

    if ((lcn_list == NULL) || (count == NULL))
    {
        EPGE_DBG(("ENGAPIStatisticsEngineGetChannelLcnList: NULL output pointer supplied"));
        return ERROR;
    }

    EPGE_ENTRY_DBG(("ENGAPIStatisticsEngineGetChannelLcnList: list_type[%d] count[%d]",
        list_type, *count));

    capped_max = *count;
    *count = 0;

    if (capped_max == 0U)
    {
        EPGE_DBG(("ENGAPIStatisticsEngineGetChannelLcnList: count must be non-zero"));
        return ERROR;
    }

    status = PopulateSEListParamFromChannelType(list_type, &se_list_param, &capped_max);
    if (status != OK)
    {
        EPGE_DBG(("ENGAPIStatisticsEngineGetChannelLcnList: PopulateSEListParamFromChannelType failed with status=[%d] for list_type=[%d]", status, list_type));
        return ERROR;
    }

    /* StatEngine returns the LCN (pseudo channel) list directly for
     * MOST_WATCHED_CHANNEL / RECENT_WATCHED_CHANNEL list types, so lcn_list
     * is passed straight through as the output buffer - no intermediate
     * SE_SERVICE_RECORD conversion is required. */
    num_items = (SEUSHORT)capped_max;
    /* Start index is 0 because this API always requests the list from the first entry. */
    se_status = SEQUERYAPI_GetList(&se_list_param, 0, &num_items, (void *)lcn_list);

    if (se_status == SESTATUS_OK)
    {
        *count = (USHORT)num_items;
    }
    else
    {
        EPGE_DBG(("ENGAPIStatisticsEngineGetChannelLcnList: SEQUERYAPI_GetList failed, se_status[%d]",
            se_status));
        status = ERROR;
    }

    EPGE_EXIT_DBG(("ENGAPIStatisticsEngineGetChannelLcnList: status[%d] count[%d]",
        status, *count));
    return status;
}

#ifdef STATENGINEINIT_DEBUG
static void PRINT_SUPP_SVC_LIST(STAT_ENG_SERVICE_SUPPRESSION_LIST *autofav_suppressed_svcs)
{
    USHORT count = 0;

    if(autofav_suppressed_svcs != NULL)
    {
        EPGE_DBG(("Suppressed Service List: "));
        for (count = 0; count < autofav_suppressed_svcs->size; count++)
        {
            EPGE_DBG(("%d. Svc_Ref [%d, %d, %d]",count,
                autofav_suppressed_svcs->se_service_ref[count].service_id,
                autofav_suppressed_svcs->se_service_ref[count].transport_stream_id,
                autofav_suppressed_svcs->se_service_ref[count].original_network_id));
        }
    }
    else
    {
        EPGE_DBG(("Suppressed Service List is NULL. "));
    }
}

static void PRINT_SUPP_GENRE_LIST(STAT_ENG_GENRE_SUPPRESSION_LIST *autofav_suppressed_genres)
{
    USHORT count = 0;

    if(autofav_suppressed_genres != NULL)
    {
        EPGE_DBG(("Suppressed Genre List: "));
        for (count =0; count < autofav_suppressed_genres->size; ++count)
        {
            EPGE_DBG(("%d. Genre [%d]",count, autofav_suppressed_genres->genre[count]));
        }
    }
    else
    {
        EPGE_DBG(("Suppressed Genre List is NULL. "));
    }

}
#endif /*STATENGINEINIT_DEBUG*/
