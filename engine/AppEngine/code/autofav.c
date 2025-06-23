/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :
*
*  File Name           :  autofav.c
*  Author              :  Vijay Prakash
*  Originated          :  23/06/09
*
*  Description         :  Infrastructure for Statistic Engine.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vijayp  $$Date:   Jun 22 2009  03:38:20  $
*
******************************************************************************/

/* Standard header files. */
#include <time.h>
#include <string.h>

#ifdef FEATURE_AUTO_FAVOURITES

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

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* SE Specefic */
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "seinit.h"
/*LPS*/
#include "lpsapi_util.h"
/* AppEngine Specefic */
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "blocked.h"
#include "streamstate.h"
#include "onsim.h"
#include "system.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "applog.h"
#include "data2ird.h"
#include "clientdef.h"

/* Macro Definitions */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_AUTOFAVOURITES_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/* Global Variables */
static SERVICE_REF *f_auto_fav_svc_list = NULL;
static AUTOFAV_SUPPRESSED_SVC_TYPES f_suppressed_svc_types;
static USHORT f_autofav_list_size;
static BOOLEAN f_is_TDT_loaded = FALSE;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static FILTERED_AUTO_FAVOURITE_LIST f_filt_auto_fav_list;
#endif

/****************************Static Functions Declaration *************************************/
static STATUS InitAutoFavouriteList(void);

static STATUS SetSuppressionListsWithStatEngine(void);

static SESTATUS GetServiceInfo(_in_ const SE_SERVICE_REF *se_svc_ref,
                    _out_ SE_DVB_SERVICE_INFO *se_dvb_svc_info);

static SESTATUS GetCurrentTime(_in_out_ SE_TIME_STAMP *t_time);

static STATUS PendLogRequest(_in_ SERVICE_REF *svc_ref, _in_ BOOLEAN is_tdt_loaded);

static void CopySuppressedSvcListToSESuppressedSvcList(_in_ AUTO_FAVOURITE_SUPPRESSED_SERVICES *supp_svc,
            _out_ SE_CFG_SERVICE_SUPPRESS *se_svc_suppression_list);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

static STATUS GetAutoFavouriteList(_out_ AUTO_FAVOURITE_LIST *auto_fav_list,
            _in_ LIST_SORT_CRITERIA *sort_criteria, _in_ ULONG fav_user_id_mask);

static void SortAutoFavouriteList(_in_out_ SE_SERVICE_RECORD *se_fav_list,
    _in_ USHORT n_services, _in_ LIST_SORT_CRITERIA *sort_criteria);

static void ReverseAutoFavouriteList(_in_out_ SE_SERVICE_RECORD *se_fav_list,
    _in_ USHORT max_svcs);

static void GetSortFields(_in_ LIST_SORT_CRITERIA *sort_criteria, _in_ SE_SERVICE_RECORD *svc_rec1,
    _in_ SE_SERVICE_RECORD *svc_rec2, _out_ ULONG *sort_field1, _out_ ULONG *sort_field2);

static STATUS IsServiceNeedToAddInFilteredAutoFavList(_in_ LOCATOR *svc_loc,
    _in_ ULONG network_type, _in_ EPG_SERVICE_LIST_FILTER *bat_filter,
    _in_ EPG_SERVICE_LIST_FILTER *ons_filter, _out_ SERVICE_CHANNEL_NUM *channel_num,
    _out_ BOOLEAN *add_to_filtered_list);

static SESTATUS NotifyAutoFavRecordDelete(void);

static STATUS RefreshFilteredCachedAutoFavList(void);

static void ResetAllFilteredAutoFavLists(void);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

static BOOLEAN IsProfileServicePresent(_in_ LOCATOR *svc_loc, _in_ UBYTE fav_user_id);

/******************************* Local Macros ****************************************/

#ifdef AUTOFAV_DEBUG
static void PRINT_SUPP_SVC_LIST(AUTO_FAVOURITE_SUPPRESSED_SERVICES *autofav_suppressed_svcs);
static void PRINT_SUPP_GENRE_LIST(AUTO_FAVOURITE_SUPPRESSED_GENRES *autofav_suppressed_genres);
#else
#define PRINT_SUPP_SVC_LIST(x)
#define PRINT_SUPP_GENRE_LIST(x)
#endif

/****************************************************************************************
                                INTERNAL FUNCTIONS EXPOSED
*****************************************************************************************/

STATUS AUTOFAVOURITES_Init(void)
{
    STATUS status = OK;
    SESTATUS se_status = SESTATUS_ERROR;
    STAT_ENG_CONFIG_PARAMS se_client_config_params = {0, 0, 0, 0, {0},{0}};
    NVRAM_AUTO_FAV_CONFIG nvram_auto_fav_config = {0};
    UBYTE  week_imp_index = 0;
    UBYTE  srv_type_index = 0;
    NVRAM_ACTIVE_USER active_user = {0};
    UBYTE user_id = 0;

    EPGE_ENTRY_DBG(("AUTOFAVOURITES_Init()"));

    /* Initialize the user id. */
    status = NVRAM_GetActiveUser (&active_user);
    if(status == OK)
    {
        user_id = (UBYTE)active_user.user_id;

        se_status = SECONFIGAPI_SetConfigParam(SE_CFG_USER_ID,(SEUBYTE*) &user_id);
        EPGE_DBG(("AUTOFAVOURITES_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_USER_ID)"
            " returned status [%d]", se_status ));

        if(se_status == SESTATUS_OK)
        {
            /* Initialize Statistics Engine. */
            SEINIT_InitSe();
        }
        else
        {
            status = ERROR;
        }
    }

    if(status == OK)
    {
        if(EPGE_NV_NUM_AUTO_FAV_CONFIG > 0)
        {
            status = NVRAM_GetAutoFavConfig(&nvram_auto_fav_config);
            EPGE_DBG(("AUTOFAVOURITES_Init() :: NVRAM_GetAutoFavConfig() returns [%d] ", status));

            if(status == OK)
            {
                EPGE_DBG(("AUTOFAVOURITES_Init() :: Read value from NVRAM"));
                se_client_config_params.min_threshold_time                               = nvram_auto_fav_config.min_threshold_time;
                se_client_config_params.idle_time                                        = nvram_auto_fav_config.idle_time;
                se_client_config_params.channel_change_weightage.weightage_mask          = nvram_auto_fav_config.weightage_mask;
                se_client_config_params.channel_change_weightage.weightage_of_duration   = nvram_auto_fav_config.weightage_of_duration;
                se_client_config_params.channel_change_weightage.weightage_of_hit        = nvram_auto_fav_config.weightage_of_hit;
                se_client_config_params.channel_change_weightage.weightage_of_start_time = nvram_auto_fav_config.weightage_of_start_time;
                se_client_config_params.stat_eng_week_imp.size                           = nvram_auto_fav_config.num_week_imp;


                for(week_imp_index = 0 ; week_imp_index < se_client_config_params.stat_eng_week_imp.size; week_imp_index++)
                {
                    se_client_config_params.stat_eng_week_imp.week_importance[week_imp_index] = nvram_auto_fav_config.week_importance[week_imp_index];
                }

                se_client_config_params.data_overwrite_duration  = nvram_auto_fav_config.data_overwrite_duration;
                se_client_config_params.autofav_list_size        = nvram_auto_fav_config.autofav_list_size;
                f_suppressed_svc_types.num_svc_types             = nvram_auto_fav_config.num_svc_types;


                for(srv_type_index = 0 ; srv_type_index < f_suppressed_svc_types.num_svc_types; srv_type_index++)
                {
                    f_suppressed_svc_types.svc_types[srv_type_index] = nvram_auto_fav_config.svc_types[srv_type_index];
                }
            }
        }
        else
        {
            EPGE_DBG(("AUTOFAVOURITES_Init() :: Read value from Client"));
            status = CLIENT_GetSEConfigParams(&se_client_config_params);
            status |= CLIENT_GetAutoFavSuppressedServiceTypes(&f_suppressed_svc_types);
        }
    }

    if(status == OK)
    {
        f_autofav_list_size = se_client_config_params.autofav_list_size;
        if (f_autofav_list_size > MAX_AUTO_FAV_SERVICES)
        {
            f_autofav_list_size = MAX_AUTO_FAV_SERVICES;
        }

            if (f_suppressed_svc_types.num_svc_types > EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES)
        {
               f_suppressed_svc_types.num_svc_types = EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES;
        }

        InitAutoFavouriteList();

        se_status = SECONFIGAPI_SetConfigParam(SE_CFG_MIN_THRESHOLD_TIME,
            &se_client_config_params.min_threshold_time);
        EPGE_DBG(("AUTOFAVOURITES_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_MIN_THRESHOLD_TIME)"
            " returned status [%d]", se_status ));

        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_MAX_IDLE_TIME,
            &se_client_config_params.idle_time);
        EPGE_DBG(("AUTOFAVOURITES_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_MAX_IDLE_TIME)"
            " returned status [%d]", se_status ));

        /* Set Channel change weitage details with Statistics Engine. */
        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE,
                        (SE_CH_CHANGE_WEIGHTAGE*) &se_client_config_params.channel_change_weightage);
        EPGE_DBG(("AUTOFAVOURITES_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_WEIGHTAGE)"
            " returned status [%d]", se_status ));

        /* Set Week Importance details with Statistics Engine. */
        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE,
                        (SE_CH_CHANGE_WEEK_IMPORTANCE*) &se_client_config_params.stat_eng_week_imp);
        EPGE_DBG(("AUTOFAVOURITES_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_TAB_FIELD_IMPORTANCE)"
            " returned status [%d]", se_status ));

        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION,
            &se_client_config_params.data_overwrite_duration);
        EPGE_DBG(("AUTOFAVOURITES_Init(): SECONFIGAPI_SetConfigParam(SE_CFG_CH_CHANGE_DATA_OVERRIDE_DURATION)"
            " returned status [%d]", se_status ));

        se_status |= SEHPAPI_RegisterSvcQueryFunc(GetServiceInfo);
        se_status |= SEHPAPI_RegisterTimeQueryFunc(GetCurrentTime);
        se_status |= SEHPAPI_RegisterAutoFavRecordDeleteFunc(NotifyAutoFavRecordDelete);

        status = SetSuppressionListsWithStatEngine();

        EPGE_DBG(("AUTOFAVOURITES_Init(): SEHPAPI_RegisterSvcQueryFunc() &"
            " SEHPAPI_RegisterTimeQueryFunc() returned status [%d]", se_status ));
    }
    if (se_status != SESTATUS_OK)
    {
        status = ERROR;
    }

    EPGE_EXIT_DBG(("AUTOFAVOURITES_Init: status [%d]", status));
    return status;
}

STATUS AUTOFAVOURITES_HandleChannelChange(_in_ SERVICE_REF *svc_ref)
{
    STATUS status = OK;
    SESTATUS se_status = SESTATUS_ERROR;
    SE_DVB_SERVICE_INFO se_dvb_svc_info = {0,{0},0,0};
    SE_CHANNEL_CHANGE_LOG_PL se_payload = {{0},{0}};
    USHORT count = 0;
    BOOLEAN log_channel = TRUE;

    EPGE_ENTRY_DBG(("AUTOFAVOURITES_HandleChannelChange()"));

    if (svc_ref != NULL)
    {
        EPGE_DBG(("AUTOFAVOURITES_HandleChannelChange: called with svc_ref [%d, %d, %d]",
              svc_ref->service_id, svc_ref->transport_stream_id, svc_ref->original_network_id));
        se_payload.se_svc_ref.service_id = svc_ref->service_id;
        se_payload.se_svc_ref.transport_stream_id = svc_ref->transport_stream_id;
        se_payload.se_svc_ref.original_network_id = svc_ref->original_network_id;

        /* No channel should be logged, if TDT is not loaded. */
        if (f_is_TDT_loaded)
        {
            se_status = GetCurrentTime(&se_payload.time_stamp);
            EPGE_DBG(("AUTOFAVOURITES_HandleChannelChange: GetCurrentTime() returned "
                "time stamp (Day, Min, Sec): [%d, %d, %ld]",se_payload.time_stamp.day,
                se_payload.time_stamp.mins, se_payload.time_stamp.secs));

            if (se_status == SESTATUS_OK)
            {
                status = GetServiceInfo(&se_payload.se_svc_ref, &se_dvb_svc_info);
                EPGE_DBG(("AUTOFAVOURITES_HandleChannelChange: GetCurrentTime()"
                    " returned status [%d], svc_type [0x%x]",status, se_dvb_svc_info.serv_type));

                if (status == OK)
                {
                    for (count = 0; count < f_suppressed_svc_types.num_svc_types; count++)
                    {
                        if (se_dvb_svc_info.serv_type == f_suppressed_svc_types.svc_types[count])
                        {
                            log_channel = FALSE;
                            break;
                        }
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("AUTOFAVOURITES_HandleChannelChange: GetServiceInfo() returned ERROR"));
                }

                if (log_channel)
                {
                    se_status = SEFEEDERAPI_LogChannelChange(&se_payload);
                    EPGE_DBG(("SEFEEDERAPI_LogChannelChange() returned se_status [%d]", se_status));
                }
                else
                {
                    EPGE_DBG(("AUTOFAVOURITES_HandleChannelChange(): Service is"
                        " not logged with SE, as its Service type is Suppressed."));
                }
            }
        }
        else
        {
            status = PendLogRequest(svc_ref, FALSE);
            EPGE_DBG(("AUTOFAVOURITES_HandleChannelChange: TDT is not loaded yet."
                " Kept the log request in pending."));
        }
    }

    if (se_status != SESTATUS_OK)
    {
        status = ERROR;
    }

    EPGE_EXIT_DBG(("AUTOFAVOURITES_HandleChannelChange: status [%d]", status));
    return status;
}


STATUS AUTOFAVOURITES_HandleStandby(OPERATING_MODES operating_mode)
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;

    SE_STANDBY_LOG_PL se_payload = {0, {0}};

    EPGE_ENTRY_DBG(("AUTOFAVOURITES_HandleStandby()"));

    EPGE_DBG(("AUTOFAVOURITES_HandleStandby(): called with operating_mode[%d]", operating_mode));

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
        EPGE_DBG(("AUTOFAVOURITES_HandleStandby(): SEFEEDERAPI_LogStandby()"
                " returns status [%d]", se_status));

        if (se_status == SESTATUS_OK)
        {
            status = OK;
        }
    }

    EPGE_EXIT_DBG(("AUTOFAVOURITES_HandleStandby: status [%d]",status));
    return status;
}

void AUTOFAVOURITES_UpdateTDTLoadStatus(BOOLEAN is_tdt_loaded)
{
    f_is_TDT_loaded = is_tdt_loaded;
    EPGE_DBG(("AUTOFAVOURITES_UpdateTDTLoadStatus: is_tdt_loaded [%d]", is_tdt_loaded));

    if (f_is_TDT_loaded == TRUE)
    {
        PendLogRequest(NULL, TRUE);
    }
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

STATUS AUTOFAVOURITES_GetFilteredServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
            _in_ UBYTE filter_count, _in_ ULONG sort_field, _in_ ULONG sort_order,
            _out_ FILTERED_AUTO_FAVOURITE_LIST **auto_fav_serv_list)
{
    STATUS status = ERROR;
    USHORT  service_count = 0;
    USHORT  filtered_index = 0;
    LOCATOR svc_loc = {0};
    BOOLEAN add_to_filtered_list = TRUE;
    ULONG   network_type    = NETWORK_TYPE_MASK_UNKNOWN;
    EPG_SERVICE_LIST_FILTER bat_filter = {0};
    EPG_SERVICE_LIST_FILTER ons_filter = {0};
    SERVICE_CHANNEL_NUM channel_num = 0;
    LIST_SORT_CRITERIA sort_criteria = {0};

    AUTO_FAVOURITE_LIST auto_fav_list = {0};

    EPGE_ENTRY_DBG(("AUTOFAVOURITES_GetFilteredServiceList"));

    EPGE_DBG(("AUTOFAVOURITES_GetFilteredFavouriteServiceList: f_filt_auto_fav_list.in_use [%d],"
        " srv_filter[0].list_sub_type [%d]", f_filt_auto_fav_list.in_use, srv_filter[0].list_sub_type));

    if ((srv_filter != NULL) && (auto_fav_serv_list != NULL))
    {
        if (!f_filt_auto_fav_list.in_use)
        {
            memset(&f_filt_auto_fav_list,0,sizeof(FILTERED_AUTO_FAVOURITE_LIST));
            sort_criteria.type = sort_field;
            sort_criteria.order = sort_order;

            status = GetAutoFavouriteList(&auto_fav_list, &sort_criteria, srv_filter[0].fav_user_id_mask);
            EPGE_DBG(("AUTOFAVOURITES_GetFilteredServiceList: "
                "GetAutoFavouriteList() status [%d]", status));

            status |= SERVICEQUERY_GetEPGServiceListFilterDetails(srv_filter, filter_count,
                        &network_type, &bat_filter, &ons_filter);
            EPGE_DBG(("AUTOFAVOURITES_GetFilteredServiceList: "
                "SERVICEQUERY_GetEPGServiceListFilterDetails() status [%d]", status));

            if (status == OK)
            {
                svc_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                for (service_count = 0;service_count < auto_fav_list.num_fav_svc; service_count++)
                {
                    svc_loc.loc.srv_ref  = auto_fav_list.fav_svc_list[service_count];
                    add_to_filtered_list = FALSE;

                    IsServiceNeedToAddInFilteredAutoFavList(&svc_loc,network_type,
                        &bat_filter , &ons_filter, &channel_num, &add_to_filtered_list);

                    if (add_to_filtered_list == TRUE)
                    {
                        f_filt_auto_fav_list.channel_num[filtered_index++] = channel_num;
                    }
                }

                f_filt_auto_fav_list.in_use = TRUE;
                f_filt_auto_fav_list.num_services   = filtered_index;
                f_filt_auto_fav_list.list_type = (UBYTE)srv_filter[0].list_type;
                f_filt_auto_fav_list.list_sub_type = (UBYTE)srv_filter[0].list_sub_type;
                f_filt_auto_fav_list.filter_count = filter_count;

                memcpy(&(f_filt_auto_fav_list.service_filter), srv_filter,
                                (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));

                *auto_fav_serv_list = &f_filt_auto_fav_list;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AUTOFAVOURITES_GetFilteredServiceList: Filtered List "
                "is already in USE. Existing list has to be destroyed first."));
        }
    }

    EPGE_EXIT_DBG(("AUTOFAVOURITES_GetFilteredServiceList: status [%d]", status));
    return status;
}

STATUS AUTOFAVOURITES_HandleProfileChange(_in_ USHORT user_id)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("AUTOFAVOURITES_HandleProfileChange"));

    EPGE_DBG(("AUTOFAVOURITES_HandleProfileChange: userID = %u",user_id));

    status = (STATUS)SEDBM_HandleProfileChange(user_id);
    if(status == OK)
    {
        ResetAllFilteredAutoFavLists();
    }

    EPGE_DBG(("AUTOFAVOURITES_HandleProfileChange: status = %u", status));
    EPGE_EXIT_DBG(("AUTOFAVOURITES_HandleProfileChange"));

    return status;
}

STATUS AUTOFAVOURITES_HandleViewingStateChange(_in_ BOOLEAN is_allowed)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("AUTOFAVOURITES_HandleViewingStateChange"));

    EPGE_DBG(("AUTOFAVOURITES_HandleViewingStateChange: is_allowed = %u",is_allowed));


    status = (STATUS)SEDBM_HandleViewingStateChange(is_allowed);

    EPGE_DBG(("AUTOFAVOURITES_HandleViewingStateChange: status = %u", status));
    EPGE_EXIT_DBG(("AUTOFAVOURITES_HandleViewingStateChange"));

    return status;
}

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */


STATUS AUTOFAVOURITES_ProcessEMM(_in_ UBYTE *payload)
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;
    NVRAM_AUTO_FAV_CONFIG nvram_auto_fav_config ={0};
    NVRAM_AUTO_FAV_CONFIG nvram_payload_auto_fav_config  = {0};
    SE_AUTO_FAV_CONFIG_LOG_PL se_auto_fav_config_payload = {0};
    USHORT payload_offset = 0;
    UBYTE  srv_type_index = 0;
    UBYTE  srv_type_size  = 0;
    UBYTE  week_imp_index = 0;

    EPGE_ENTRY_DBG(("AUTOFAVOURITES_ProcessEMM"));

    if(payload != NULL)
    {
        status = NVRAM_GetAutoFavConfig(&nvram_auto_fav_config);
        EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM_GetAutoFavConfig() returns[%d]",status));

        if(status == OK)
        {
            /* Skip Action Type */
            payload_offset += sizeof(UBYTE);

            /* Configuration Version */
            PAYLOAD_COPY(&(nvram_payload_auto_fav_config.cfg_version), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

            EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM AutoFav config Version[%02x] ",nvram_auto_fav_config.cfg_version));
            EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): EMM Config Version[%02x] ",nvram_payload_auto_fav_config.cfg_version));

            if(nvram_auto_fav_config.cfg_version != nvram_payload_auto_fav_config.cfg_version)
            {
                /* Autofav List Size */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.autofav_list_size), (payload + payload_offset), payload_offset, (sizeof(USHORT)));
                APPBASE_ChangeEndianShort(&(nvram_payload_auto_fav_config.autofav_list_size));

                if (nvram_payload_auto_fav_config.autofav_list_size > MAX_AUTO_FAV_SERVICES)
                {
                    nvram_payload_auto_fav_config.autofav_list_size = MAX_AUTO_FAV_SERVICES;
                }
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM autofav_list_size[%04x] ",nvram_payload_auto_fav_config.autofav_list_size));

                /* Tune Threshold Time */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.min_threshold_time), (payload + payload_offset), payload_offset, (sizeof(ULONG)));
                APPBASE_ChangeEndianLong(&(nvram_payload_auto_fav_config.min_threshold_time),sizeof(ULONG));

                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM min_threshold_time[%08x] ",nvram_payload_auto_fav_config.min_threshold_time));

                /* Idle Time */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.idle_time), (payload + payload_offset), payload_offset, (sizeof(ULONG)));
                APPBASE_ChangeEndianLong(&(nvram_payload_auto_fav_config.idle_time),sizeof(ULONG));
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM idle_time[%08x] ",nvram_payload_auto_fav_config.idle_time));

                /* Number of service types */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.num_svc_types), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM num_svc_types[%02x] ",nvram_payload_auto_fav_config.num_svc_types));

                srv_type_size = nvram_payload_auto_fav_config.num_svc_types;
                nvram_payload_auto_fav_config.num_svc_types = ((nvram_payload_auto_fav_config.num_svc_types > EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES) ?
                                                               EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES : nvram_payload_auto_fav_config.num_svc_types);

                /* Service types */
                for(srv_type_index = 0 ; srv_type_index < nvram_payload_auto_fav_config.num_svc_types; srv_type_index++)
                {
                    PAYLOAD_COPY(&(nvram_payload_auto_fav_config.svc_types[srv_type_index]), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
                    EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM svc_types[%02x] ",nvram_payload_auto_fav_config.svc_types[srv_type_index]));
                }

                /*Skip Service types if it exceeds max memory allocation*/
                if(srv_type_size > nvram_payload_auto_fav_config.num_svc_types)
                    payload_offset += (srv_type_size - nvram_payload_auto_fav_config.num_svc_types);


                /* Data Overwirte Duration */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.data_overwrite_duration), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM data_overwrite_duration[%02x] ",nvram_payload_auto_fav_config.data_overwrite_duration));

                /* Weightage Mask */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.weightage_mask), (payload + payload_offset), payload_offset, (sizeof(USHORT)));
                APPBASE_ChangeEndianShort(&(nvram_payload_auto_fav_config.weightage_mask));

                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM weightage_mask[%04x] ",nvram_payload_auto_fav_config.weightage_mask));

                /* Weightage Duration */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.weightage_of_duration), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM weightage_of_duration[%02x] ",nvram_payload_auto_fav_config.weightage_of_duration));

                /* Weightage Hit */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.weightage_of_hit), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM weightage_of_hit[%02x] ",nvram_payload_auto_fav_config.weightage_of_hit));

                /* Weightage Start Time */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.weightage_of_start_time), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM weightage_of_start_time[%02x] ",nvram_payload_auto_fav_config.weightage_of_start_time));

                /* Number of Weeks */
                PAYLOAD_COPY(&(nvram_payload_auto_fav_config.num_week_imp), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM stat_eng_week_imp.size[%02x] ",nvram_payload_auto_fav_config.num_week_imp));

                nvram_payload_auto_fav_config.num_week_imp = ((nvram_payload_auto_fav_config.num_week_imp > EPGE_NV_MAX_AUTO_FAV_WEEKS)?
                                                              EPGE_NV_MAX_AUTO_FAV_WEEKS : nvram_payload_auto_fav_config.num_week_imp);

                /* Weeks of importance */
                for(week_imp_index = 0 ; week_imp_index < nvram_payload_auto_fav_config.num_week_imp; week_imp_index++)
                {
                    PAYLOAD_COPY(&(nvram_payload_auto_fav_config.week_importance[week_imp_index]), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
                    EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM stat_eng_week_imp.week_importance[%02x] ",nvram_payload_auto_fav_config.week_importance[week_imp_index]));
                }


                /*Assinging auto fav conig values from EMM to Statistics Engine  */
                se_auto_fav_config_payload.se_autofav_list_size                        = nvram_payload_auto_fav_config.autofav_list_size;
                se_auto_fav_config_payload.se_idle_time                                = nvram_payload_auto_fav_config.idle_time;
                se_auto_fav_config_payload.se_min_threshold_time                       = nvram_payload_auto_fav_config.min_threshold_time;
                se_auto_fav_config_payload.se_data_overwrite_duration                  = nvram_payload_auto_fav_config.data_overwrite_duration;
                se_auto_fav_config_payload.se_change_week_imp.size                     = nvram_payload_auto_fav_config.num_week_imp;


                /* Weeks of importance */
                for(week_imp_index = 0 ; week_imp_index < se_auto_fav_config_payload.se_change_week_imp.size; week_imp_index++)
                {
                    se_auto_fav_config_payload.se_change_week_imp.week_importance[week_imp_index] = nvram_payload_auto_fav_config.week_importance[week_imp_index];
                }
                se_auto_fav_config_payload.se_change_weightage.weightage_mask          = nvram_payload_auto_fav_config.weightage_mask;
                se_auto_fav_config_payload.se_change_weightage.weightage_of_duration   = nvram_payload_auto_fav_config.weightage_of_duration;
                se_auto_fav_config_payload.se_change_weightage.weightage_of_hit        = nvram_payload_auto_fav_config.weightage_of_hit;
                se_auto_fav_config_payload.se_change_weightage.weightage_of_start_time = nvram_payload_auto_fav_config.weightage_of_start_time;

                se_status = SEFEEDERAPI_LogConfigUpdate(&se_auto_fav_config_payload);
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): SEFEEDERAPI_LogConfigUpdate returns [%d] ",se_status));

                if(se_status == SESTATUS_OK)
                {
                    status = NVRAM_PutAutoFavConfig(&nvram_payload_auto_fav_config);
                }
            }
            else
            {
                EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): NVRAM autofav config version & EMM Config Version are same "));
            }
        }

    }
    else
    {
        EPGE_DBG(("AUTOFAVOURITES_ProcessEMM(): Not a valid payload "));
    }

    EPGE_EXIT_DBG(("AUTOFAVOURITES_ProcessEMM: status [%d]", status));

    return status;
}

STATUS AUTOFAVOURITES_HandleDeleteNotification(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("AUTOFAVOURITES_HandleDeleteNotification"));

    status = RefreshFilteredCachedAutoFavList();
    EPGE_DBG(("AUTOFAVOURITES_HandleDeleteNotification(): RefreshFilteredCachedAutoFavList() returns [%d] ",status));
    ResetAllFilteredAutoFavLists();

    if(status == OK)
    {
        status = DATA2IRD_NotifyEPG(DATA2IRD_AUTOFAV_CONFIG_UPDATE);
    }
    EPGE_EXIT_DBG(("AUTOFAVOURITES_HandleDeleteNotification: status [%d]", status));

    return status;
}

/****************************************************************************************
                                                    EXTERNAL FUNCTIONS
*****************************************************************************************/

STATUS ENGAPIAutoFavouritesGetSuppressedServiceListSize(_out_ USHORT *list_size)
{
    STATUS status = ERROR;

    status = STORAGE_GetAutoFavServiceSuppressionListSize(list_size);

    return status;
}

STATUS ENGAPIAutoFavouritesGetSuppressedServiceList(AUTO_FAVOURITE_SUPPRESSED_SERVICES *autofav_suppressed_svcs)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAutoFavouritesGetSuppressedServiceList()"));

    if (autofav_suppressed_svcs != NULL)
    {
        status = STORAGE_GetAutoFavServiceSuppressionList(autofav_suppressed_svcs);
        EPGE_DBG(("ENGAPIAutoFavouritesGetSuppressedServiceList(): "
            "STORAGE_GetAutoFavServiceSuppressionList() returned status [%d]", status));
        if (status == OK)
        {
            PRINT_SUPP_SVC_LIST(autofav_suppressed_svcs);
        }
    }

    EPGE_EXIT_DBG(("ENGAPIAutoFavouritesGetSuppressedServiceList: status [%d]",status));
    return status;
}

STATUS ENGAPIAutoFavouritesSetSuppressedServiceList(AUTO_FAVOURITE_SUPPRESSED_SERVICES *autofav_suppressed_svcs)
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;
    SE_CFG_SERVICE_SUPPRESS se_svc_suppression_list = {0};
    SE_SERVICE_REF  se_suppressed_svcs[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES)] = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIAutoFavouritesSetSuppressedServiceList()"));
    EPGE_DBG(("ENGAPIAutoFavouritesSetSuppressedServiceList(): list_size [%d]",
            autofav_suppressed_svcs->size));
    if (autofav_suppressed_svcs != NULL)
    {
        se_svc_suppression_list.se_service_ref = se_suppressed_svcs;

        PRINT_SUPP_SVC_LIST(autofav_suppressed_svcs);

        CopySuppressedSvcListToSESuppressedSvcList(autofav_suppressed_svcs, &se_svc_suppression_list);
        se_status = SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_SUPPRESSION , &se_svc_suppression_list);
        EPGE_DBG(("ENGAPIAutoFavouritesSetSuppressedServiceList(): "
            "SECONFIGAPI_SetConfigParam() returned status [%d]",se_status));

        if (se_status == SESTATUS_OK)
        {
            status = STORAGE_SetAutoFavServiceSuppressionList(autofav_suppressed_svcs);
            EPGE_DBG(("ENGAPIAutoFavouritesSetSuppressedServiceList(): "
                "STORAGE_SetAutoFavServiceSuppressionList() returned status [%d]",status));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIAutoFavouritesSetSuppressedServiceList: status [%d]",status));
    return status;
}


STATUS ENGAPIAutoFavouritesGetSuppressedGenreList(AUTO_FAVOURITE_SUPPRESSED_GENRES *autofav_suppressed_genres)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAutoFavouritesGetSuppressedGenreList()"));

    if (autofav_suppressed_genres != NULL)
    {
        status = STORAGE_GetAutoFavGenreSuppressionList(autofav_suppressed_genres);
        EPGE_DBG(("ENGAPIAutoFavouritesGetSuppressedGenreList(): "
            "STORAGE_GetAutoFavGenreSuppressionList() returned status [%d]",status));

        if (status == OK)
        {
            PRINT_SUPP_GENRE_LIST(autofav_suppressed_genres);
        }
    }

    EPGE_EXIT_DBG(("ENGAPIAutoFavouritesGetSuppressedGenreList: status [%d]",status));
    return status;
}

STATUS ENGAPIAutoFavouritesSetSuppressedGenreList(AUTO_FAVOURITE_SUPPRESSED_GENRES *autofav_suppressed_genres)
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;
    SE_CFG_SERVICE_GENRE_SUPPRESS se_genre_suppression_list = {0, 0};

    EPGE_ENTRY_DBG(("ENGAPIAutoFavouritesSetSuppressedGenreList()"));

    if (autofav_suppressed_genres != NULL)
    {
        PRINT_SUPP_GENRE_LIST(autofav_suppressed_genres);

        se_genre_suppression_list.size  = autofav_suppressed_genres->size;
        se_genre_suppression_list.genre = autofav_suppressed_genres->genre_list;

        se_status = SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_GENRE_SUPPRESSION, &se_genre_suppression_list);

        if (se_status == SESTATUS_OK)
        {
            status = STORAGE_SetAutoFavGenreSuppressionList(autofav_suppressed_genres);
            EPGE_DBG(("ENGAPIAutoFavouritesSetSuppressedGenreList(): "
                "STORAGE_SetAutoFavGenreSuppressionList() returned status [%d]",status));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIAutoFavouritesSetSuppressedGenreList: status [%d]",status));
    return status;
}


STATUS ENGAPIAutoFavouritesEnableStatEngine(BOOLEAN enable)
{
    STATUS      status      = ERROR;
    SESTATUS  se_status = SESTATUS_ERROR;
    SE_ENABLE_LOG se_enable_log = {0};

    EPGE_ENTRY_DBG(("ENGAPIAutoFavouritesEnableStatEngine()"));
    EPGE_DBG(("ENGAPIAutoFavouritesEnableStatEngine() is called with enable [%d]",enable));
    se_enable_log.enable_mode = (enable == TRUE)? SE_TRUE : SE_FALSE;
    se_enable_log.clear_rec = SE_FALSE;

    se_status = SECONFIGAPI_SetConfigParam(SE_CFG_ENABLE_LOGGING, &se_enable_log);

    EPGE_DBG(("ENGAPIAutoFavouritesEnableStatEngine() : "
        "SECONFIGAPI_SetConfigParam(SE_CFG_ENABLE_LOGGING) returned status [%d]",se_status));
    if (se_status == SESTATUS_OK)
    {
        status = OK;
    }

    EPGE_EXIT_DBG(("ENGAPIAutoFavouritesEnableStatEngine: status [%d]",status));
    return status;
}

STATUS ENGAPIAutoFavouritesIsStatEngineEnabled(BOOLEAN *is_enabled)
{
    STATUS      status      = ERROR;
    SESTATUS  se_status = SESTATUS_ERROR;
    SE_ENABLE_LOG se_enable_log = {0};

    EPGE_ENTRY_DBG(("ENGAPIAutoFavouritesIsStatEngineEnabled()"));

    if (is_enabled != NULL)
    {
        se_status = SECONFIGAPI_GetConfigParam(SE_CFG_ENABLE_LOGGING, &se_enable_log);

        *is_enabled = se_enable_log.enable_mode;
        EPGE_DBG(("ENGAPIAutoFavouritesIsStatEngineEnabled() : SECONFIGAPI_GetConfigParam"
            "(SE_CFG_ENABLE_LOGGING) returned status [%d] & is_enabled [%d]",se_status,*is_enabled));
        if (se_status == SESTATUS_OK)
        {
            status = OK;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIAutoFavouritesIsStatEngineEnabled: status [%d]",status));
    return status;
}

/****************************************************************************************
                                    STATIC FUNCTIONS
*****************************************************************************************/
static STATUS InitAutoFavouriteList()
{
    STATUS status = ERROR;

    if (f_auto_fav_svc_list == NULL)
    {
        f_auto_fav_svc_list = (SERVICE_REF*)APIMalloc(f_autofav_list_size * sizeof(SERVICE_REF));
    }

    if (f_auto_fav_svc_list != NULL)
    {
        /* Clear Previous results*/
        memset(f_auto_fav_svc_list, 0, f_autofav_list_size * sizeof(SERVICE_REF));
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("InitAutoFavouriteList: No Memory! f_auto_fav_svc_list is NULL. :("));
    }

    return status;
}

static STATUS SetSuppressionListsWithStatEngine()
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;
    AUTO_FAVOURITE_SUPPRESSED_SERVICES autofav_suppressed_svcs = {0};
    SE_CFG_SERVICE_SUPPRESS se_svc_suppression_list = {0};
    SERVICE_REF  suppressed_svcs[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES)] = {{0}};
    SE_SERVICE_REF  se_suppressed_svcs[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES)] = {{0}};
    AUTO_FAVOURITE_SUPPRESSED_GENRES autofav_suppressed_genres = {0};
    SE_CFG_SERVICE_GENRE_SUPPRESS se_genre_suppression_list = {0};
    SEUBYTE suppressed_genres[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES)] = {0};

    /* Read Auto Fav Service Suppression List from NVRAM and set it with Statistics Engine. */
    autofav_suppressed_svcs.svc_list = suppressed_svcs;
    status = STORAGE_GetAutoFavServiceSuppressionList(&autofav_suppressed_svcs);
    EPGE_DBG(("SetSuppressionListsWithStatEngine(): STORAGE_GetAutoFavServiceSuppressionList()"
            " returned status [%d]", status));

    if (status == OK && autofav_suppressed_svcs.size > 0)
    {
        se_svc_suppression_list.se_service_ref = se_suppressed_svcs;
        CopySuppressedSvcListToSESuppressedSvcList(&autofav_suppressed_svcs,
            &se_svc_suppression_list);

        se_status = SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_SUPPRESSION ,
            &se_svc_suppression_list);
        EPGE_DBG(("SetSuppressionListsWithStatEngine(): SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_SUPPRESSION)"
            " returned status [%d]", se_status ));
    }

    /* Read Auto Fav Genre Suppression List from NVRAM and set it with Statistics Engine. */
    autofav_suppressed_genres.genre_list = suppressed_genres;

    status = STORAGE_GetAutoFavGenreSuppressionList(&autofav_suppressed_genres);
    EPGE_DBG(("SetSuppressionListsWithStatEngine(): STORAGE_GetAutoFavGenreSuppressionList()"
        " returned status [%d]", status));
    if (status == OK)
    {
        se_genre_suppression_list.genre = autofav_suppressed_genres.genre_list;
        se_genre_suppression_list.size = (SEUBYTE) autofav_suppressed_genres.size;

        se_status |= SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_GENRE_SUPPRESSION,
            &se_genre_suppression_list);
        EPGE_DBG(("SetSuppressionListsWithStatEngine(): SECONFIGAPI_SetConfigParam(SE_CFG_SERVICE_GENRE_SUPPRESSION)"
            " returned status [%d]", se_status ));
    }

    if (se_status != SESTATUS_OK)
    {
        status = ERROR;
    }

    return status;
}

static SESTATUS GetServiceInfo(_in_ const SE_SERVICE_REF *se_svc_ref,
            _out_ SE_DVB_SERVICE_INFO *se_dvb_svc_info)
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;

    LOCATOR   serv_loc    = {0};
    DVB_SERVICE_INFO    serv_info   = {0};

    if (se_svc_ref != NULL && se_dvb_svc_info != NULL)
    {
        serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        serv_loc.loc.srv_ref.service_id             = (USHORT)se_svc_ref->service_id;
        serv_loc.loc.srv_ref.transport_stream_id    = (USHORT)se_svc_ref->transport_stream_id;
        serv_loc.loc.srv_ref.original_network_id    = (USHORT)se_svc_ref->original_network_id;

        status = DVBSIM_getDVBServiceInfo(&serv_loc, &serv_info);
        EPGE_DBG(("GetServiceInfo(): DVBSIM_getDVBServiceInfo() returned status [%d]",status));
    }

    if (status == OK)
    {
        se_dvb_svc_info->serv_ref.service_id           = serv_info.serv_ref.service_id;
        se_dvb_svc_info->serv_ref.transport_stream_id  = serv_info.serv_ref.transport_stream_id;
        se_dvb_svc_info->serv_ref.original_network_id  = serv_info.serv_ref.original_network_id;

        se_dvb_svc_info->pseudo_ch     = serv_info.pseudo_ch;
        se_dvb_svc_info->service_genre[0] = serv_info.service_genre.genre_list[0];
        se_dvb_svc_info->num_of_genres = 1;
        se_dvb_svc_info->serv_type     = serv_info.serv_type;

        se_status = SESTATUS_OK;
    }

    return se_status;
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

/* Function to hold Channel Change Log request, in case TDT is not loaded.
This function makes a log request to SE through AUTOFAVOURITES_HandleChannelChange,
when TDT is loaded.
*/
static STATUS PendLogRequest(_in_ SERVICE_REF *svc_ref, _in_ BOOLEAN is_tdt_loaded)
{
    STATUS status = ERROR;
    static SERVICE_REF pending_log_req_svc = {0};
    static BOOLEAN is_log_req_pending = FALSE;

    if (is_tdt_loaded)
    {
        status = OK;
        EPGE_DBG(("PendLogRequest: TDT is loaded"));

        if (is_log_req_pending)
        {
            status = AUTOFAVOURITES_HandleChannelChange(&pending_log_req_svc);
        }
    }
    else
    {
        EPGE_DBG(("PendLogRequest: TDT is NOT loaded yet."));
        if (svc_ref != NULL)
        {
            pending_log_req_svc = *svc_ref;
            is_log_req_pending = TRUE;
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("PendLogRequest: INVALID Service."));
        }
    }

    return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

/* Function to fetch Auto Favorite List from Statistics Engine,
   based on Rank calculated. */
static STATUS GetAutoFavouriteList(_out_ AUTO_FAVOURITE_LIST *auto_fav_list,
            _in_ LIST_SORT_CRITERIA *sort_criteria, _in_ ULONG fav_user_id_mask)
{
    STATUS status = ERROR;
    SESTATUS se_status = SESTATUS_ERROR;
    SE_LIST_PARAM se_list_param = {0,0,0,0,0};
    USHORT start_index = 0;
    USHORT num_items = 0;
    SE_SERVICE_RECORD se_svc_list[MAX_AUTO_FAV_SERVICES] = {{{0},0,0,0}};
    USHORT auto_fav_count = 0;
    USHORT auto_fav_list_count = 0;
    LOCATOR svc_loc   = {0};

    EPGE_DBG(("GetAutoFavouriteList: fav_user_id_mask: %u", fav_user_id_mask));

    status = FAVOURITES_GetUserIDFromFavouriteUserIDMask(fav_user_id_mask, &(se_list_param.list_user_id));
    EPGE_DBG(("GetAutoFavouriteList: FAVOURITES_GetUserIDFromFavouriteUserIDMask() returns "
                "status [%d] and list_user_id [%d]", status, se_list_param.list_user_id));

    if((status == OK) && (se_list_param.list_user_id != ALL_USER_ID))
    {
        se_list_param.list_type = FAOURITE_CHANNEL;
        se_list_param.sort_order = DESCENDING;
        se_list_param.sort_type = SE_LIST_SORT_TYPE_RANK;
        se_list_param.filter = NON_RADIO_CHANNELS;

        start_index = 0;
        num_items = f_autofav_list_size;

        EPGE_DBG(("GetAutoFavouriteList() : sort_criteria (type, order): [%d, %d]",
            sort_criteria->type, sort_criteria->order));

        se_status = SEQUERYAPI_GetList(&se_list_param, start_index, &num_items, (void*)se_svc_list);
        EPGE_DBG(("GetAutoFavouriteList: SEQUERYAPI_GetList() returns "
                "status [%d] and num_items [%d]", se_status, num_items));

        if (se_status == SESTATUS_OK)
        {
            /* Resets the Auto favourite list.*/
            status = InitAutoFavouriteList();

            if ((status == OK) && (f_auto_fav_svc_list != NULL))
            {
                if ((sort_criteria->type != LIST_SORT_TYPE_NONE) &&
                    (sort_criteria->order != LIST_SORT_ORDER_NONE))
                {
                    if (sort_criteria->type == LIST_SORT_TYPE_RANK)
                    {
                        if(sort_criteria->order == LIST_SORT_ORDER_ASCENDING)
                        {
                            /* Reverse the list, as it is queried in Descending order*/
                            ReverseAutoFavouriteList(se_svc_list, num_items);
                        }
                    }
                    else
                    {
                        SortAutoFavouriteList(se_svc_list, num_items, sort_criteria);
                    }
                }

                EPGE_DBG(("GetAutoFavouriteList: Sorted Service List: "));
                /* Populate Auto Favourite List in the required sorted order.*/
                for (auto_fav_count = 0; auto_fav_count < num_items; auto_fav_count++)
                {
                    svc_loc.loc_type                        = LOCATOR_TYPE_DVB_SERVICE;
                    svc_loc.loc.srv_ref.service_id          = (USHORT)se_svc_list[auto_fav_count].serv_ref.service_id;
                    svc_loc.loc.srv_ref.transport_stream_id = (USHORT)se_svc_list[auto_fav_count].serv_ref.transport_stream_id;
                    svc_loc.loc.srv_ref.original_network_id = (USHORT)se_svc_list[auto_fav_count].serv_ref.original_network_id;

                    if(IsProfileServicePresent(&svc_loc, (UBYTE)se_list_param.list_user_id) == TRUE)
                    {
                        f_auto_fav_svc_list[auto_fav_list_count].service_id =
                            (USHORT) se_svc_list[auto_fav_count].serv_ref.service_id;
                        f_auto_fav_svc_list[auto_fav_list_count].transport_stream_id =
                            (USHORT) se_svc_list[auto_fav_count].serv_ref.transport_stream_id;
                        f_auto_fav_svc_list[auto_fav_list_count].original_network_id =
                            (USHORT) se_svc_list[auto_fav_count].serv_ref.original_network_id;

                         auto_fav_list_count++;

                        EPGE_DBG(("%d. Svc Ref: [%d, %d, %d], Duration [%u], Hits [%d]",
                            auto_fav_count+1, se_svc_list[auto_fav_count].serv_ref.service_id,
                            se_svc_list[auto_fav_count].serv_ref.transport_stream_id,
                            se_svc_list[auto_fav_count].serv_ref.original_network_id,
                            se_svc_list[auto_fav_count].duration, se_svc_list[auto_fav_count].hit));
                    }
                }

                auto_fav_list->fav_svc_list = f_auto_fav_svc_list;
                auto_fav_list->num_fav_svc = auto_fav_list_count;
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("GetAutoFavouriteList: No Memory!"
                    " f_auto_fav_svc_list is NULL. :("));
            }
        }
    }

    EPGE_DBG(("GetAutoFavouriteList() returns status [%d] and "
        "auto_fav_list->num_fav_svc  [%d]", status, auto_fav_list->num_fav_svc ));

    return status;
}

static void SortAutoFavouriteList(_in_out_ SE_SERVICE_RECORD *se_fav_list,
    _in_ USHORT n_services, _in_ LIST_SORT_CRITERIA *sort_criteria)
{
    SE_SERVICE_RECORD *sort_list[MAX_AUTO_FAV_SERVICES] = {0};
    SE_SERVICE_RECORD *temp = NULL;
    SE_SERVICE_RECORD *sorted_svc_list = NULL;
    USHORT count = 0;
    ULONG sort_field1 = 0;
    ULONG sort_field2 = 0;
    USHORT sort_pass = 0;
    USHORT sort_index = 0;
    USHORT max_sort_passes;

    /* Initialize the sort list to hold the pointers of SE service records.*/
    for (count = 0; count < n_services; count++)
    {
        sort_list[count] = &se_fav_list[count];
    }

    /* BUBBLE SORT*/
    max_sort_passes = n_services;

    /* Make 'max_sort_passes' passes through the array */
    for (sort_pass = 0; sort_pass < max_sort_passes; sort_pass++)
    {
        /* Loop from the first element to the end of the unsorted section, and bubble the correct element. */
        for (sort_index = 1; sort_index < (max_sort_passes - sort_pass); sort_index++)
        {
            GetSortFields(sort_criteria, sort_list[sort_index-1],
                sort_list[sort_index], &sort_field1, &sort_field2);

            /* Swap the Sort Fields, if the Auto Fav list is requested in Descending order. */
            if (sort_criteria->order == LIST_SORT_ORDER_DESCENDING)
            {
                sort_field1 = sort_field1 ^ sort_field2;
                sort_field2 = sort_field1 ^ sort_field2;
                sort_field1 = sort_field1 ^ sort_field2;
            }
            /* If adjacent items are out of order, swap them */
            if (sort_field1 > sort_field2)
            {
                temp = sort_list[sort_index-1];
                sort_list[sort_index-1] = sort_list[sort_index];
                sort_list[sort_index] = temp;
            }
        }
    }

    sorted_svc_list = (SE_SERVICE_RECORD*) APIMalloc(n_services * sizeof(SE_SERVICE_RECORD));

    if (sorted_svc_list)
    {
        /* Copy services in sorted order into temporary sorted service list. */
        for (sort_index = 0; sort_index < n_services; sort_index++)
        {
            sorted_svc_list[sort_index] = *sort_list[sort_index];
        }

        /* Copy sorted list back to actual service list. */
        memcpy(se_fav_list, sorted_svc_list, n_services * sizeof(SE_SERVICE_RECORD));
        APIFree(sorted_svc_list);
    }

}

static void ReverseAutoFavouriteList(_in_out_ SE_SERVICE_RECORD *se_fav_list,
    _in_ USHORT max_svcs)
{
    USHORT count = 0;
    SE_SERVICE_RECORD temp_se_svc = {{0},0,0,0};

    for (count = 0; count < max_svcs/2; count++)
    {
        temp_se_svc = se_fav_list[count];
        se_fav_list[count] = se_fav_list[(max_svcs-1) - count];
        se_fav_list[(max_svcs-1) - count] = temp_se_svc;
    }
}

static void GetSortFields(_in_ LIST_SORT_CRITERIA *sort_criteria, _in_ SE_SERVICE_RECORD *svc_rec1,
    _in_ SE_SERVICE_RECORD *svc_rec2, _out_ ULONG *sort_field1, _out_ ULONG *sort_field2)
{
    SESTATUS se_status = SESTATUS_ERROR;
    SE_DVB_SERVICE_INFO se_dvb_svc_info1 = {0, {0},0,0};
    SE_DVB_SERVICE_INFO se_dvb_svc_info2 = {0, {0},0,0};

    switch (sort_criteria->type)
    {
    case LIST_SORT_TYPE_CHANNEL_NUMBER:
        se_status = GetServiceInfo(&svc_rec1->serv_ref, &se_dvb_svc_info1);
        se_status |= GetServiceInfo(&svc_rec2->serv_ref, &se_dvb_svc_info2);
        if (se_status == SESTATUS_OK)
        {
            *sort_field1 = se_dvb_svc_info1.pseudo_ch;
            *sort_field2 = se_dvb_svc_info2.pseudo_ch;
        }
        break;

    case LIST_SORT_TYPE_TIME_SPENT:
        *sort_field1 = svc_rec1->duration;
        *sort_field2 = svc_rec2->duration;
        break;

    case LIST_SORT_TYPE_NO_OF_HITS:
        *sort_field1 = svc_rec1->hit;
        *sort_field2 = svc_rec2->hit;
        break;

    default:
        break;
    }
}


static STATUS IsServiceNeedToAddInFilteredAutoFavList(_in_ LOCATOR *svc_loc,
    _in_ ULONG network_type, _in_ EPG_SERVICE_LIST_FILTER *bat_filter,
    _in_ EPG_SERVICE_LIST_FILTER *ons_filter, _out_ SERVICE_CHANNEL_NUM *channel_num,
    _out_ BOOLEAN *add_to_filtered_list)
{
    STATUS status = ERROR;

    *channel_num = 0;
    status = DVBSIM_GetPseudoChannelNumber(svc_loc, channel_num);
    EPGE_DBG(("IsServiceNeedToAddInFilteredAutoFavList: DVBSIM_GetPseudoChannelNumber() "
            "returns channel_num [%d], status = [%d]", *channel_num, status));

    if (status == OK)
    {
        if ((network_type & NETWORK_TYPE_MASK_BROADCASTER) == NETWORK_TYPE_MASK_BROADCASTER)
        {
            /*No need to handle the status of below API here, as status tells whether
            service is valid service or not which is not required it to handle it here.*/
            SERVICEQUERY_ProcessServiceBasedOnChannelNum(*channel_num,
                bat_filter, SERVICE_BELONGS_TO_BROADCASTER, add_to_filtered_list);
        }

        if ((FALSE == *add_to_filtered_list) &&
            ((network_type & NETWORK_TYPE_MASK_OTHER) == NETWORK_TYPE_MASK_OTHER))
        {
            /*No need to handle the status of below API here, as status tells whether
            service is valid service or not which is not required it to handle it here.*/
            SERVICEQUERY_ProcessServiceBasedOnChannelNum(*channel_num,
                ons_filter, SERVICE_BELONGS_TO_FTA, add_to_filtered_list);
        }
    }

    EPGE_DBG(("IsServiceNeedToAddInFilteredAutoFavList: add_to_filtered_list [%d]", *add_to_filtered_list));
    return status;
}

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

static void CopySuppressedSvcListToSESuppressedSvcList(_in_ AUTO_FAVOURITE_SUPPRESSED_SERVICES *supp_svc,
            _out_ SE_CFG_SERVICE_SUPPRESS *se_svc_suppression_list)
{
    USHORT count = 0;

    se_svc_suppression_list->size = supp_svc->size;
    for (count = 0; count < supp_svc->size; count++)
    {
        se_svc_suppression_list->se_service_ref[count].service_id =
                supp_svc->svc_list[count].service_id;
        se_svc_suppression_list->se_service_ref[count].transport_stream_id =
                supp_svc->svc_list[count].transport_stream_id;
        se_svc_suppression_list->se_service_ref[count].original_network_id =
                supp_svc->svc_list[count].original_network_id;
    }
}

static SESTATUS NotifyAutoFavRecordDelete()
{
    STATUS status      = OK;
    SESTATUS se_status = SESTATUS_ERROR;
    ULONG payload      = 0;

    status = APISendSelfEvent(AP_EV_MISC_AUTO_FAV_DELETE, (void *)&payload, sizeof(payload));

    if(status == OK)
        se_status = SESTATUS_OK;

    EPGE_DBG(("NotifyAutoFavRecordDelete() return se_status [%d]", se_status));

    return se_status;
}

static STATUS RefreshFilteredCachedAutoFavList(void)
{
    STATUS                       status = ERROR;
    NVRAM_AUTO_FAV_CONFIG        nvram_auto_fav_config ={0};

    status = NVRAM_GetAutoFavConfig(&nvram_auto_fav_config);
    EPGE_DBG(("RefreshFilteredCachedAutoFavList(): NVRAM_GetAutoFavConfig() returns [%d] ",status));

    if(status == OK)
    {
        f_autofav_list_size                  = nvram_auto_fav_config.autofav_list_size;
        f_suppressed_svc_types.num_svc_types = nvram_auto_fav_config.num_svc_types;

        if (f_autofav_list_size > MAX_AUTO_FAV_SERVICES)
        {
            f_autofav_list_size = MAX_AUTO_FAV_SERVICES;
        }
        if (f_suppressed_svc_types.num_svc_types > EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES)
        {
            f_suppressed_svc_types.num_svc_types = EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES;
        }

    }
    EPGE_DBG(("RefreshFilteredCachedAutoFavList() returns status [%d]", status));

    return status;
}


static void ResetAllFilteredAutoFavLists(void)
{
    EPGE_DBG(("ResetAllFilteredAutoFavLists()"));

    f_filt_auto_fav_list.num_services = 0;
    f_filt_auto_fav_list.in_use       = FALSE;
}

static BOOLEAN IsProfileServicePresent(_in_ LOCATOR *svc_loc, _in_ UBYTE fav_user_id)
{
	STATUS              status        = ERROR;
	BOOLEAN             service_found = FALSE;
	SERVICE_CHANNEL_NUM pseudo_ch     = 0;

	EPGE_DBG(("IsProfileServicePresent(): fav_user_id [%d] ", fav_user_id));

	if(PROFILE_IsProfileServiceListSupported(fav_user_id) == TRUE)
	{
		status = DVBSIM_GetPseudoChannelNumber(svc_loc, &pseudo_ch);
		EPGE_DBG(("IsProfileServicePresent(): DVBSIM_GetPseudoChannelNumber()"
			"pseudo_ch [%d] status [%d] ", pseudo_ch, status));

		if(status == OK)
		{
			status = PROFILE_CheckIfPseudoChIsInProfileServiceList(pseudo_ch, fav_user_id, &service_found);

			EPGE_DBG(("IsProfileServicePresent(): PROFILE_CheckIfPseudoChIsInProfileServiceList()"
				"service_found[%d] status [%d] ", service_found, status));
		}
	}
	else
	{
		service_found = TRUE;
	}

	return service_found;
}

/******************************************************************************/
/*                          DEBUG & HELPER FUNCTIONS                          */
/******************************************************************************/
#ifdef AUTOFAV_DEBUG
static void PRINT_SUPP_SVC_LIST(AUTO_FAVOURITE_SUPPRESSED_SERVICES *autofav_suppressed_svcs)
{
    USHORT count = 0;

    if(autofav_suppressed_svcs != NULL)
    {
        EPGE_DBG(("Suppressed Service List: "));
        for (count = 0; count < autofav_suppressed_svcs->size; count++)
        {
            EPGE_DBG(("%d. Svc_Ref [%d, %d, %d]",count,
                autofav_suppressed_svcs->svc_list[count].service_id,
                autofav_suppressed_svcs->svc_list[count].transport_stream_id,
                autofav_suppressed_svcs->svc_list[count].original_network_id));
        }
    }
    else
    {
        EPGE_DBG(("Suppressed Service List is NULL. "));
    }
}

static void PRINT_SUPP_GENRE_LIST(AUTO_FAVOURITE_SUPPRESSED_GENRES *autofav_suppressed_genres)
{
    USHORT count = 0;

    if(autofav_suppressed_genres != NULL)
    {
        EPGE_DBG(("Suppressed Genre List: "));
        for (count =0; count < autofav_suppressed_genres->size; ++count)
        {
            EPGE_DBG(("%d. Genre [%d]",count, autofav_suppressed_genres->genre_list[count]));
        }
    }
    else
    {
        EPGE_DBG(("Suppressed Genre List is NULL. "));
    }

}

#endif /* AUTOFAV_DEBUG */

#endif /* FEATURE_AUTO_FAVOURITES */

