/*******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file storageconfig.h
*   \brief  API header file for storage config.It Initializes the global structure
*    and exposes API functions of storage config.
*
*   \module name STORAGE_UTIL
*   \author Franklin Suvi J
*
*******************************************************************************/
/* System includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "api_ffs.h"
#include "apidlddg.h"
#include "apidld.h"
#include "apicontext.h"
#include "apixdbg.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "storage_debug.h"
#include "nvram.h"
#include "storage_config.h"
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

typedef struct _STORAGE_CONFIG_PARAMS
{
    STORAGE_COMPONENT_INFO ver_component_info;
}STORAGE_CONFIG_PARAMS;

static STORAGE_CONFIG_PARAMS f_storage_config_params;

void STORAGECONFIG_InitGlobals(void)
{
    memset((void*)&f_storage_config_params, 0, sizeof(STORAGE_CONFIG_PARAMS));
}

STATUS  STORAGE_API_SetConfigParams (STORARE_CONFIG_PARAM_MASK storage_config_params, void *value)
{
    STATUS status = OK;

    switch (storage_config_params)
    {
    case STORAGE_REC_SOFTWARE_ID:
        f_storage_config_params.ver_component_info = *((STORAGE_COMPONENT_INFO *)value);
        break;

    default:
        status = ERROR;
        break;
    }

    return status;
}

void STORAGECONFIG_GetSatCrDeviceInfo (_out_ SATCR_CONFIG_INFO * satcr_info, USHORT item_loop)
{
    SATCR_DEVICE_INFO *satcr_device_info = NULL;
    USHORT no_of_device = 0;
    USHORT nv_index = 0;
    USHORT satcr_info_index = 0;

    if(CLIENT_GetDefaultSATCRDeviceInfoIndex(item_loop, &satcr_info_index) == OK)
    {
        /* Based on client configuration SATCR info index will be used to return the data*/
        item_loop = satcr_info_index;
    }
    satcr_info->status= CLIENT_GetSATCRDevicesInfo(&satcr_device_info, &no_of_device);

    if ((satcr_info->status == OK) && (satcr_device_info!= NULL) && (no_of_device != 0))
    {
        /* Reset with the 1st SatCR Device */
        for (; nv_index < satcr_device_info[item_loop].maximum_user_band; nv_index++)
        {
            satcr_info->satcr_config.frequency[nv_index] = satcr_device_info[item_loop].user_band_freq[nv_index];
            satcr_info->satcr_config.tuner_id[nv_index] = satcr_device_info[item_loop].freq_to_tuner_map[nv_index];
            satcr_info->satcr_config.user_band[nv_index] = nv_index;
        }
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
        satcr_info->satcr_config.client_network_index = satcr_device_info[item_loop].client_network_idx;
#endif
        satcr_info->no_of_devices = no_of_device;
    }
}


void STORAGECONFIG_SecondaryPinControlToDefault(USHORT count, NVRAM_SECONDARY_PIN_CONTROL *nv_pin_info)
{
    SEC_PIN_CONTROL_DATA sec_pin_control_data = {{0}};

    if (nv_pin_info != NULL)
    {
        STORAGECONFIG_GetSecPinControl (count, &sec_pin_control_data);
        if (sec_pin_control_data.status[count] == OK)
        {
            *nv_pin_info = sec_pin_control_data.nv_pin_info[count];
        }
    }
}

void STORAGECONFIG_GetSecPinControl (_in_ USHORT client_index, _out_ SEC_PIN_CONTROL_DATA *sec_pin_control_data)
{
    CLIENT_SECONDARY_PIN_CONTROL_INFO client_pin_control = {{0},0};
    PINCODEOVERLAY pincode = {0};
    USHORT sec_pin_control= EPGE_NV_MAX_SECONDARY_PIN_CONTROL;
    USHORT counter = 0;

    memset ((void*)sec_pin_control_data, 0x00, sizeof(SEC_PIN_CONTROL_DATA));

    for (counter = 0; counter < sec_pin_control; counter++)
    {
        if(counter == client_index)
        {
            sec_pin_control_data->status[counter] = CLIENT_GetSecondaryPinControl(counter, (void *)&client_pin_control);

            if (OK == sec_pin_control_data->status[counter])
            {
                pincode.pincode_as_ulong = (ULONG)atol((const char*)client_pin_control.password);
                pincode.pincode_as_ulong = (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);
                memcpy(sec_pin_control_data->nv_pin_info[counter].password, pincode.pincode_as_byte_array, NVRAM_MAX_PIN_LENGTH);
                sec_pin_control_data->nv_pin_info[counter].pin_control_state = client_pin_control.pin_control_state;
            }
            break;
        }
    }
}

void STORAGECONFIG_GetDefSeConfig (_out_ STORAGE_SE_CONFIG *storage_se_config)
{
    CLIENT_DEFAULT_SE_CONFIG expiration_config = {0};

    storage_se_config->status = CLIENT_GetDefaultSubscriptionExpirationConfig(&expiration_config);
    if (OK == storage_se_config->status)
    {
        storage_se_config->se_info.feature_active = expiration_config.feature_active;
        storage_se_config->se_info.min_recharge_amount = expiration_config.min_recharge_amount;
        storage_se_config->se_info.threshold_format = expiration_config.threshold_format;
        storage_se_config->se_info.warning_threshold = expiration_config.warning_threshold;
        storage_se_config->se_info.critical_threshold = expiration_config.critical_threshold;
        storage_se_config->se_info.time_of_day = expiration_config.time_of_day;
        storage_se_config->se_info.periodicity = expiration_config.periodicity;
    }
}

void STORAGECONFIG_GetNvramAutoFavConfig (_out_ NVRAM_AUTO_FAV_CONFIG *nvram_auto_config_data)
{
    STATUS status = ERROR;
    STAT_ENG_CONFIG_PARAMS se_client_config_params = {0};
    AUTOFAV_SUPPRESSED_SVC_TYPES autofav_suppres_svc_types = {0};
    UBYTE  srv_type_index = 0;
    UBYTE  week_imp_index = 0;

    if (EPGE_NV_NUM_AUTO_FAV_CONFIG == 0)
    {
        return;
    }

    status = CLIENT_GetSEConfigParams(&se_client_config_params);

    if (status == OK)
    {
        nvram_auto_config_data->cfg_version              = 0;
        nvram_auto_config_data->data_overwrite_duration  = se_client_config_params.data_overwrite_duration;
        nvram_auto_config_data->autofav_list_size        = se_client_config_params.autofav_list_size;
        nvram_auto_config_data->min_threshold_time       = se_client_config_params.min_threshold_time;
        nvram_auto_config_data->idle_time                = se_client_config_params.idle_time;
        nvram_auto_config_data->weightage_mask           = se_client_config_params.channel_change_weightage.weightage_mask;
        nvram_auto_config_data->weightage_of_duration    = se_client_config_params.channel_change_weightage.weightage_of_duration;
        nvram_auto_config_data->weightage_of_hit         = se_client_config_params.channel_change_weightage.weightage_of_hit;
        nvram_auto_config_data->weightage_of_start_time  = se_client_config_params.channel_change_weightage.weightage_of_start_time;
        nvram_auto_config_data->num_week_imp             = ((se_client_config_params.stat_eng_week_imp.size > EPGE_NV_MAX_AUTO_FAV_WEEKS) ?
        EPGE_NV_MAX_AUTO_FAV_WEEKS : se_client_config_params.stat_eng_week_imp.size);
        /* Weeks of importance */
        for(week_imp_index = 0 ; week_imp_index < nvram_auto_config_data->num_week_imp; week_imp_index++)
        {
            nvram_auto_config_data->week_importance[week_imp_index] = se_client_config_params.stat_eng_week_imp.week_importance[week_imp_index];
        }
        status = CLIENT_GetAutoFavSuppressedServiceTypes(&autofav_suppres_svc_types);
        if (status == OK)
        {
            nvram_auto_config_data->num_svc_types = ((autofav_suppres_svc_types.num_svc_types > EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES) ?
            EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES : autofav_suppres_svc_types.num_svc_types);
            /* Service types */
            for(srv_type_index = 0 ; srv_type_index < nvram_auto_config_data->num_svc_types; srv_type_index++)
            {
                nvram_auto_config_data->svc_types[srv_type_index] = autofav_suppres_svc_types.svc_types[srv_type_index];
            }
        }
    }
}


void STORAGECONFIG_GetNvramPrepaidSvcExpInfo(_out_ NVRAM_PREPAID_SERVICE_EXPIRATION *nv_ps_expiration_info)
{
    STATUS status = ERROR;
    CLIENT_DEFAULT_PS_CONFIG expiration_config = {0};

    status = CLIENT_GetDefaultPrepaidServiceExpirationConfig(&expiration_config);
    if (OK == status)
    {
        nv_ps_expiration_info->start_date = expiration_config.start_date;
        nv_ps_expiration_info->threshold_days = expiration_config.threshold_days;
        nv_ps_expiration_info->timeout = expiration_config.timeout;
        nv_ps_expiration_info->periodicity = expiration_config.periodicity;
    }
}

void STORAGECONFIG_GetNvramEPGServiceListInfo(_out_ NVRAM_EPG_SERVICE_LIST_INFO *epg_nvram_data)
{
    UBYTE list_index = 0;
    USHORT max_srv_list = EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT;
    EPG_SERVICE_LIST_INFO client_list_info = {0};

    CLIENT_GetDefaultEPGServiceListInfo((void*)&client_list_info);

    for (list_index = 0; list_index < max_srv_list; list_index++)
    {
        /*First Nibble is sort type*/
        epg_nvram_data->sort_criteria = (client_list_info.sort_type) & 0x0F;
        /*Second nibble is sort order*/
        epg_nvram_data->sort_criteria |= ((client_list_info.sort_order) << 4 ) & 0xF0;
        epg_nvram_data->surf_mode = client_list_info.surf_mode;
    }
}


void STORAGECONFIG_GetNvramEDIDConfig (_out_ NVRAM_EDID_CONFIG *edid_settings)
{
    edid_settings->mode = CLIENT_GetClientDefaultEDIDMode();
}


void STORAGECONFIG_GetNvramScartSettings (_out_ NVRAM_SCART_SETTINGS *scart_settings)
{
    SCART_VIDEO_FORMATS vcr_video_format, tv_video_format;
    SCART_PIN8_LEVELS vcr_pin8_level, tv_pin8_level;

    CLIENT_GetClientDefaultScartScreenFormat(&vcr_pin8_level, &tv_pin8_level);
    CLIENT_GetClientDefaultScartVideoFormat(&vcr_video_format, &tv_video_format);

    scart_settings->tv_pin8_level    = tv_pin8_level;
    scart_settings->vcr_pin8_level   = vcr_pin8_level;
    scart_settings->tv_video_format  = tv_video_format;
    scart_settings->vcr_video_format = vcr_video_format;
}

void STORAGECONFIG_GetNvramPPCConfigControl (_out_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc)
{
    STATUS status = ERROR ;
    SHORT ppc_set = 0;
    CLIENT_PPCCONFIG_CONTROL ppc_config_control = {0};

    status = CLIENT_GetDefaultPPCConfig(&ppc_config_control);

    if (status == OK)
    {
        nvram_ppc->ppc_target_set = ppc_config_control.ppc_target_set;

        for (ppc_set = 0; ppc_set < NVRAM_PPC_TARGET_SET; ppc_set++)
        {
            nvram_ppc->ppc_params[ppc_set].min_resident_duration =
                ppc_config_control.ppc_params[ppc_set].min_resident_duration;

            nvram_ppc->ppc_params[ppc_set].min_future_duration =
                ppc_config_control.ppc_params[ppc_set].min_future_duration;

            nvram_ppc->ppc_params[ppc_set].min_download_duration =
                ppc_config_control.ppc_params[ppc_set].min_download_duration;
        }

    }
}

void STORAGECONFIG_GetNvramIPConfigControl (_out_ NVRAM_IPCONFIG_CONTROL *nvram_ip,
_in_ USHORT ip_index)
{
    CLIENT_IPCONFIG_CONTROL ip_config_control[EPGE_NV_IP_CONFIG]= {{0}} ;

    CLIENT_DefaultIPConfig((void*)&ip_config_control);

    nvram_ip->source = ip_config_control[ip_index].source;
    nvram_ip->version = ip_config_control[ip_index].version;
    memcpy(&nvram_ip->ip_address, &ip_config_control[ip_index].ip_address,  MAX_IP_ADDR_LEN);
    memcpy(&nvram_ip->subnet,     &ip_config_control[ip_index].subnet,      MAX_IP_ADDR_LEN);
    memcpy(&nvram_ip->gateway,    &ip_config_control[ip_index].gateway,     MAX_IP_ADDR_LEN);
    memcpy(&nvram_ip->pri_dns,    &ip_config_control[ip_index].pri_dns,     MAX_IP_ADDR_LEN);
    memcpy(&nvram_ip->sec_dns,    &ip_config_control[ip_index].sec_dns,     MAX_IP_ADDR_LEN);
    nvram_ip->device_type = ip_config_control[ip_index].device_type;
}

STATUS STORAGECONFIG_GetScreenSaverSettings (_out_ NVRAM_SCREENSAVER_SETTINGS *nv_ss_settings)
{
    USHORT max_scr_setting = EPGE_NV_NUM_SCREENSAVER_SETTINGS;
    APPMGR_SCREENSAVER_SETTINGS scr_saver_settings = {0};

    if (max_scr_setting == 0)
     {
        return ERROR;
     }

    CLIENT_GetDefaultScreenSaverSettings(&scr_saver_settings);

    nv_ss_settings->is_enabled = scr_saver_settings.is_enabled;
    nv_ss_settings->time_out = scr_saver_settings.time_out;
    nv_ss_settings->screensaver_type = scr_saver_settings.screensaver_type;
    return OK;
}

void STORAGECONFIG_GetHDSettings (_out_ NVRAM_HD_SETTINGS *nv_hd_settings, ULONG field_reset_mask)
{

    if ((field_reset_mask & E_NV_HD_SCREEN_OFFSET_FIELD_MASK) == E_NV_HD_SCREEN_OFFSET_FIELD_MASK)
    {
        CLIENT_GetScreenOffset(&(nv_hd_settings->screen_vertical_offset),
            &(nv_hd_settings->screen_horizontal_offset));
    }

    if ((field_reset_mask & E_NV_HD_DISPLAY_FORMAT_FIELD_MASK) == E_NV_HD_DISPLAY_FORMAT_FIELD_MASK)
    {
        nv_hd_settings->display_format = CLIENT_GetHdDisplayFormat();
    }

    if ((field_reset_mask & E_NV_HD_ASPECT_RATIO_FIELD_MASK) == E_NV_HD_ASPECT_RATIO_FIELD_MASK)
    {
        nv_hd_settings->aspect_ratio = CLIENT_GetHdAspectRatio();
    }

    if ((field_reset_mask & E_NV_HD_PORT_TYPE_FIELD_MASK) == E_NV_HD_PORT_TYPE_FIELD_MASK)
    {
        nv_hd_settings->port_type = CLIENT_GetActiveHDPort();
    }

    if ((field_reset_mask & E_NV_HD_ACTIVE_VIDEO_MODE_FIELD_MASK) == E_NV_HD_ACTIVE_VIDEO_MODE_FIELD_MASK)
    {
        nv_hd_settings->active_video_mode = CLIENT_GetDefaultVideoMode();
    }
}

void STORAGECONFIG_GetBissConfig (_in_ USHORT client_index, _out_ NVRAM_BISS_CONFIG *nvram_biss_config)
{
    BISS_CONFIG *biss_config = NULL;

    if (EPGE_NV_MAX_BISS_WORDS > client_index)
    {
        biss_config = (BISS_CONFIG *)CLIENT_GetBissWord(client_index);
        if (biss_config != NULL)
        {
            nvram_biss_config->service_id = biss_config->biss_serv_ref.service_id;
            nvram_biss_config->original_network_id = biss_config->biss_serv_ref.original_network_id;
            nvram_biss_config->transport_stream_id = biss_config->biss_serv_ref.transport_stream_id;
            memcpy(nvram_biss_config->biss_word, biss_config->biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
        }
        nvram_biss_config->biss_key_type =
            (client_index < BISS_MAX_BROADCASTER_ENTRIES)?
                BISS_KEY_TYPE_BROADCASTED : BISS_KEY_TYPE_USER_EDITED;
    }
}

#ifdef FEATURE_IP_SUPPORT
void STORAGECONFIG_GetOCTServerInfo(_in_ USHORT client_index, _out_ NVRAM_OCT_SERVER_INFO *nvram_oct_server_info)
{
    OCT_SERVER_TYPE *oct_server_type = NULL;
    OCT_SERVER_INFO serverInfo = {{0}};

    memset (nvram_oct_server_info, 0x00, sizeof(NVRAM_OCT_SERVER_INFO));
    CLIENT_GetOCTServerClientOrder((void**)&oct_server_type);

    if (EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO > client_index)
    {
        if (OK == CLIENT_GetDefaultOCTServerInfo(oct_server_type[client_index], (void*)&serverInfo))
        {
            nvram_oct_server_info->_inuse_and_checksum = (UBYTE)0;
            APIStrCpy (nvram_oct_server_info->server_address, (const UBYTE *) serverInfo.serverName);
            APIStrCpy (nvram_oct_server_info->port_number, (const UBYTE *) serverInfo.portNumber);
        }
    }
}
#endif

void STORAGECONFIG_GetStorageDeviceControl (_out_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    UBYTE validation_mode = 0;

    validation_mode = CLIENT_GetDefaultValidationMode();
    nv_storage_device_control->validation_mode = validation_mode;
    nv_storage_device_control->reserved[0] = 0;
    nv_storage_device_control->reserved[1] = 0;
}

void STORAGECONFIG_GetAutoStandbySettings (_out_ NVRAM_AUTO_STANDBY_SETTINGS *auto_stdby, ULONG field_reset_mask)
{
    PERSISTENT_AUTO_STANDBY_CONTROL auto_standby_settings = {0};

    /* Get the default AUTO STANDBY SETTINGS from client */
    if(OK == CLIENT_GetDefaultAutoStandbySettings((void*)&auto_standby_settings))
    {
        if ((field_reset_mask & E_NV_AUTO_STANDBY_MODE_FIELD_MASK) == E_NV_AUTO_STANDBY_MODE_FIELD_MASK)
        {
            auto_stdby->auto_standby_mode = auto_standby_settings.autoStandbyMode;
        }
        if ((field_reset_mask & E_NV_AUTO_STANDBY_INACTIVITY_PERIOD_FIELD_MASK) == E_NV_AUTO_STANDBY_INACTIVITY_PERIOD_FIELD_MASK)
        {
            auto_stdby->auto_standby_inactivity_period = auto_standby_settings.inactivePeriod;
        }
        if ((field_reset_mask & E_NV_AUTO_STANDBY_WARNING_PERIOD_FIELD_MASK) == E_NV_AUTO_STANDBY_WARNING_PERIOD_FIELD_MASK)
        {
            auto_stdby->auto_standby_warning_period = auto_standby_settings.warningPeriod;
        }
        if ((field_reset_mask & E_NV_AUTO_STANDBY_END_TIME_FIELD_MASK) == E_NV_AUTO_STANDBY_END_TIME_FIELD_MASK)
        {
            auto_stdby->operating_period_end_time = auto_standby_settings.operatingEndTime;
        }
        if ((field_reset_mask & E_NV_AUTO_STANDBY_START_TIME_FIELD_MASK) == E_NV_AUTO_STANDBY_START_TIME_FIELD_MASK)
        {
            auto_stdby->operating_period_start_time = auto_standby_settings.operatingStartTime;
        }
    }
}

void STORAGECONFIG_GetReturnPathConfiguration(_out_ NVRAM_RETURNPATH_CONFIG *ret_path_config)
{
    STATUS status = ERROR;
    PERSISTENT_RETURNPATH_CONFIG rpath_config = {0};

    status = CLIENT_DefaultReturnPathConfiguration((void*)&rpath_config);
    if (status == OK)
    {
        ret_path_config->port_index  = rpath_config.port_index;
        ret_path_config->device_type = rpath_config.device_type;
    }
}

void STORAGECONFIG_GetNetworkInfo (_in_ USHORT client_index, _out_ NVRAM_NETWORK_INFO *nv_network_info)
{
    DISEQC_MODE diseqc_mode = DISEQC_MODE_NONE;
    USHORT nvram_index = 0;
    CLIENT_NETWORK_INFO data = {{0}};
    CLIENT_NETWORK_CONFIG default_nw_config = {{0}};
    USHORT max_network_info = EPGE_NV_MAX_NETWORK_INFO;

#ifdef ENABLE_LP64_SUPPORT
    memset (nv_network_info, 0x00, (size_t)sizeof(*nv_network_info));
#else
    memset (nv_network_info, 0x00, sizeof(nv_network_info));
#endif /* ENABLE_LP64_SUPPORT */

    for(nvram_index = 0; nvram_index < max_network_info; nvram_index++)
    {
        if(nvram_index == client_index)
        {
            CLIENT_GetClientNetworkConfigByIndex(nvram_index, &default_nw_config);
            CLIENT_GetClientNetworkInfoByIndex(default_nw_config.network_info_index, &data);
            CLIENT_GetClientDiseqCModeByIndex(nvram_index, &diseqc_mode);

            nv_network_info->index       = nvram_index;
            nv_network_info->network_id  = data.network_id;
            nv_network_info->diseqc_mode = diseqc_mode;
            break;
        }
    }
}

void STORAGECONFIG_GetNetworkConfig(_in_ USHORT client_index, _out_ NVRAM_NETWORK_CONFIG *nv_network_config)
{
    USHORT nvram_index = 0;
    CLIENT_NETWORK_INFO data = {{0}};
    CLIENT_NETWORK_CONFIG default_nw_config = {{0}};
    USHORT max_network_info = EPGE_NV_MAX_NETWORK_INFO;

#ifdef ENABLE_LP64_SUPPORT
    memset (nv_network_config, 0x00, (size_t)sizeof(*nv_network_config));
#else
    memset (nv_network_config, 0x00, sizeof(nv_network_config));
#endif /* ENABLE_LP64_SUPPORT */

    for(nvram_index = 0; nvram_index < max_network_info; nvram_index++)
    {
        if(nvram_index == client_index)
        {
            CLIENT_GetClientNetworkConfigByIndex(nvram_index, &default_nw_config);
            CLIENT_GetClientNetworkInfoByIndex(default_nw_config.network_info_index, &data);

            nv_network_config->network_id  = data.network_id;
            nv_network_config->tuning_data = data.tuning_data;
            break;
        }
    }
}

void STORAGECONFIG_GetLnbConfig(_in_ USHORT client_index, _out_ LNB_CONFIG_EX *lnb_config)
{
    USHORT nvram_index = 0;
    USHORT max_lnb_config =  EPGE_NV_MAX_LNB_CONFIG;
    LNB_CONFIG_EX client_lnb_config = {0};

    memset (lnb_config, 0x00, sizeof(LNB_CONFIG_EX));

    for(nvram_index = 0; nvram_index < max_lnb_config; nvram_index++)
    {
        if(nvram_index == client_index)
        {
            CLIENT_GetClientLnbConfigByIndex (nvram_index, &client_lnb_config);
            *lnb_config = client_lnb_config;
            break;
        }
    }
}

void STORAGECONFIG_GetDefFrontEndType (_out_ NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    ULONG *client_front_end_type = NULL;
    UBYTE num_of_front_end = 0;
    USHORT count = 0;
    USHORT max_supported_front_ends  = MAX_SUPPORTED_FRONT_ENDS;

    CLIENT_GetDefaultFrontEndType(&num_of_front_end, &client_front_end_type);

    nv_front_end_type->front_end_type = FRONT_END_TYPE_UNKNOWN;
    for(count = 0; count < num_of_front_end && count < max_supported_front_ends ;count++)
    {
        nv_front_end_type->front_end_type = nv_front_end_type->front_end_type << NV_SHIFT_ONE_NIBBLE;
        nv_front_end_type->front_end_type = nv_front_end_type->front_end_type | client_front_end_type[count];
    }
}

void STORAGECONFIG_GetDefTuningParams (_in_ USHORT client_index, _out_ NVRAM_ENTRY_POINT *default_entry_point)
{
    STATUS status = ERROR;
    UBYTE *entry_point_name = NULL;
    USHORT entry_point_type = CLIENT_EntryPointType();

    if (client_index < EPGE_NV_MAX_ENTRY_POINTS)
    {
        default_entry_point->tuning_data.tag = entry_point_type;

        status = CLIENT_getDefaultTuningData(
            client_index, &default_entry_point->tuning_data);
        /* get default entry point at index */
        if (status == OK)
        {
            /* default descriptor name at index */
            entry_point_name =
                (UBYTE*) CLIENT_DefaultEntryPointName(client_index);
            if (entry_point_name != NULL)
            {
                memcpy(default_entry_point->satellite_name,
                    entry_point_name, EPGE_NV_MAX_SATELLITE_NAME);
            }
            default_entry_point->_inuse_and_checksum = 0;
        }
    }
}

STORAGE_COMPONENT_INFO *STORAGECONFIG_GetSoftwareVersionInfo(void)
{
    return &f_storage_config_params.ver_component_info;
}

void STORAGECONFIG_UpnpDeviceSettings(_in_out_ NVRAM_UPNP_DEVICE_SETTINGS *upnp_settings, _in_ ULONG field_reset_mask)
{
    if ((field_reset_mask & E_NV_UPNP_ENABLED_SERVICES_FIELD_MASK) == E_NV_UPNP_ENABLED_SERVICES_FIELD_MASK)
    {
        upnp_settings->enabled_services = CLIENT_GetDefaultEnabledUpnpServices();
    }
    if ((field_reset_mask & E_NV_UPNP_FRIENDLY_NAME_FIELD_MASK) == E_NV_UPNP_FRIENDLY_NAME_FIELD_MASK)
    {
        memset((void *)upnp_settings->friendly_name, 0, EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
    }
}


void STORAGECONFIG_BTAdapterDeviceSettings(_in_out_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_settings, _in_ ULONG field_reset_mask)
{
    if ((field_reset_mask & E_NV_BT_ADAPTER_AUTO_CONNECT_FIELD_MASK) == E_NV_BT_ADAPTER_AUTO_CONNECT_FIELD_MASK)
    {
        bt_adapter_settings->auto_connect = CLIENT_GetDefaultBTAutoConnectStatus();
    }
    if ((field_reset_mask & E_NV_BT_ADAPTER_ADDRESS_FIELD_MASK) == E_NV_BT_ADAPTER_ADDRESS_FIELD_MASK)
    {
        memset((void *)bt_adapter_settings->address, 0, EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH);
    }
    if ((field_reset_mask & E_NV_BT_ADAPTER_FRIENDLY_NAME_FIELD_MASK) == E_NV_BT_ADAPTER_FRIENDLY_NAME_FIELD_MASK)
    {
        memset((void *)bt_adapter_settings->friendly_name, 0, EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
        CLIENT_GetDefaultBTAdapterFriendlyName(bt_adapter_settings->friendly_name);
    }
}

void STORAGECONFIG_RecommendationSettings(_in_out_ NVRAM_RECOMMENDATION_SETTINGS *nv_recommendation_settings, _in_ ULONG field_reset_mask)
{
    STORAGE_RECOMMENDATION_SETTINGS recommendation_settings = {0};

    if (OK == CLIENT_GetDefaultRecommendationSettings(&recommendation_settings))
    {
        if ((field_reset_mask & E_NV_RECOMMENDATION_SETTINGS_ENABLED_MASK) == E_NV_RECOMMENDATION_SETTINGS_ENABLED_MASK)
        {
            nv_recommendation_settings->enabled_status = recommendation_settings.enabled_status;
        }
    }
}

/* EULA - End User License Agreement */
void STORAGECONFIG_EULASettings(_in_ USHORT client_index, _out_ NVRAM_EULA_SETTINGS *nv_eula_settings)
{
    EULA_STATUS eula_status = EULA_STATUS_REMIND_LATER;

    if (EPGE_NV_NUM_EULA_SETTINGS > client_index)
    {
        if (OK == CLIENT_GetDefaultEULASettings(client_index, &eula_status))
        {
            nv_eula_settings->_inuse_and_checksum = (UBYTE)0;
            nv_eula_settings->eula_status= eula_status;
        }
    }
}

void STORAGECONFIG_MOCASettings(_in_out_ NVRAM_MOCA_SETTINGS *nv_moca_settings, _in_ ULONG field_reset_mask)
{
    STORAGE_MOCA_SETTINGS moca_settings = {0};

    if (OK == CLIENT_GetDefaultMOCASettings(&moca_settings))
    {
        if ((field_reset_mask & E_NV_MOCA_BRIDGE_SETTINGS_ENABLED_MASK) == E_NV_MOCA_BRIDGE_SETTINGS_ENABLED_MASK)
        {
            nv_moca_settings->bridging_status = moca_settings.bridging_status;
        }
        if ((field_reset_mask & E_NV_MOCA_ACTIVATION_SETTINGS_ENABLED_MASK) == E_NV_MOCA_ACTIVATION_SETTINGS_ENABLED_MASK)
        {
            nv_moca_settings->activation_status = moca_settings.activation_status;
        }
    }
}

void STORAGECONFIG_WIFIAPSettings(_in_out_ NVRAM_WIFI_ACCESS_POINT_PARAMS *nv_wifi_ap_settings, _in_ ULONG field_reset_mask)
{
    CLIENT_WIFI_AP_CONFIG_PARAMS client_wp_ap_params = {0};
    CLIENT_WIFI_AP_PREFERENCE client_ap_pref = {0};

    if (OK == CLIENT_GetWifiAPConfigParams(&client_wp_ap_params))
    {
        if ((field_reset_mask & E_NV_WIFI_AP_CHANNNEL_SETTINGS_ENABLED_MASK) == E_NV_WIFI_AP_CHANNNEL_SETTINGS_ENABLED_MASK)
        {
            nv_wifi_ap_settings->ap_channel = (UBYTE)client_wp_ap_params.apChannel;
        }

        if ((field_reset_mask & E_NV_WIFI_AP_PWD_SETTINGS_ENABLED_MASK) == E_NV_WIFI_AP_PWD_SETTINGS_ENABLED_MASK)
        {
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(nv_wifi_ap_settings->pwd,CLIENT_WIFI_WPA_ASCII_KEY_LENGTH,client_wp_ap_params.apConnectionKey.u.WPA.u.passphrase.key,CLIENT_WIFI_WPA_ASCII_KEY_LENGTH);
#else
            memcpy(nv_wifi_ap_settings->pwd,client_wp_ap_params.apConnectionKey.u.WPA.u.passphrase.key,CLIENT_WIFI_WPA_ASCII_KEY_LENGTH);
#endif
        }

        if ((field_reset_mask & E_NV_WIFI_AP_SSID_SETTINGS_ENABLED_MASK) == E_NV_WIFI_AP_SSID_SETTINGS_ENABLED_MASK)
        {
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(nv_wifi_ap_settings->ssid,CLIENT_WIFI_MAX_SSID_LENGTH,client_wp_ap_params.apSSID,CLIENT_WIFI_MAX_SSID_LENGTH);
#else
            memcpy(nv_wifi_ap_settings->ssid,client_wp_ap_params.apSSID,CLIENT_WIFI_MAX_SSID_LENGTH);
#endif
        }
    }

    if (OK == CLIENT_GetWifiAPPreference(&client_ap_pref))
    {
        if ((field_reset_mask & E_NV_WIFI_AP_INTERFACE_PREF_SETTINGS_ENABLED_MASK) == E_NV_WIFI_AP_INTERFACE_PREF_SETTINGS_ENABLED_MASK)
        {
            nv_wifi_ap_settings->ap_interface = client_ap_pref.interface;
        }

        if ((field_reset_mask & E_NV_WIFI_AP_INTERFACE_POWER_SETTINGS_ENABLED_MASK) == E_NV_WIFI_AP_INTERFACE_POWER_SETTINGS_ENABLED_MASK)
        {
            nv_wifi_ap_settings->ap_interface = (UBYTE)nv_wifi_ap_settings->ap_interface | (UBYTE)(client_ap_pref.power_state << 4) ;
        }
    }
}

void STORAGECONFIG_NUANCESettings(_in_out_ NVRAM_NUANCE_SETTINGS *nv_nuance_settings, _in_ ULONG field_reset_mask)
{
    STORAGE_NUANCE_SETTINGS nuance_settings = {{0},{0}};

    if (OK == CLIENT_GetDefaultNUANCESettings(&nuance_settings))
    {
        if ((field_reset_mask & E_NV_NUANCE_APPID_SETTINGS_ENABLED_MASK) == E_NV_NUANCE_APPID_SETTINGS_ENABLED_MASK)
        {
            memcpy(nv_nuance_settings->nuance_app_id, nuance_settings.nuance_app_id, EPGE_NV_MAX_NUANCE_APPID_SIZE);
        }
        if ((field_reset_mask & E_NV_NUANCE_APPKEY_SETTINGS_ENABLED_MASK) == E_NV_NUANCE_APPKEY_SETTINGS_ENABLED_MASK)
        {
            memcpy(nv_nuance_settings->nuance_app_key, nuance_settings.nuance_app_key, EPGE_NV_MAX_NUANCE_APPKEY_SIZE);
        }
    }
}
void STORAGECONFIG_GetFrontEndsConfiguration(_out_ STORAGE_FRONTEND_CONFIGURATION *storage_frontend_config)
{
    USHORT loop_index = 0;
    USHORT total_frontends = 0;
    FRONTEND_CONFIGURATION *frontend_config = NULL;

    if( OK == CLIENT_GetFrontEndsConfiguration( &frontend_config, &total_frontends ))
    {
        total_frontends = ( total_frontends > EPGE_NV_FRONTEND_CONFIG_TYPE )?
            EPGE_NV_FRONTEND_CONFIG_TYPE : total_frontends;

        for(loop_index = 0; loop_index < total_frontends ; loop_index++)
        {
            storage_frontend_config->nv_config[loop_index].frontend_type = frontend_config[loop_index].tuner_info.frontend_type;
            storage_frontend_config->nv_config[loop_index].num_active_tuners = frontend_config[loop_index].num_active_tuners ;
            storage_frontend_config->nv_config[loop_index].num_recordings = frontend_config[loop_index].num_recordings ;
        }
        storage_frontend_config->total_frontends = total_frontends;
        storage_frontend_config->status = OK;
    }
}

void STORAGECONFIG_GetNetworkConnectionPath(_out_ STORAGE_NETWORK_CONNECTION_PATH *storage_config)
{
	USHORT idx = 0;
	USHORT loop_index = 0;
    USHORT network_idx = 0;
    USHORT port_idx = 0;
    CLIENT_SWITCH_MODES *modes = NULL;
    USHORT total_modes = 0;
    USHORT max_port = EPGE_NV_MAX_PORT;
    USHORT max_path = EPGE_NV_MAX_NETWORK_CONNECTION_PATH;

    if(NULL != storage_config)
    {
	    /*Initialise with default value. This is required later to differentiate on INVALID_TYPE*/
        for(loop_index = 0; loop_index < max_path ; loop_index++)
        {
            for( idx = 0; idx < max_port; idx++ )
			{
                storage_config[loop_index].port_info[idx].connection_type = DEVICE_ID(NOTCONNECTED);
			}
        }

        if( OK == CLIENT_GetDefaultSwitchModes( &modes, &total_modes ))
        {
            total_modes = ( total_modes > (EPGE_NV_MAX_NETWORK_CONNECTION_PATH*EPGE_NV_MAX_PORT) )?
            (EPGE_NV_MAX_NETWORK_CONNECTION_PATH*EPGE_NV_MAX_PORT) : total_modes;

            for(idx = 0; idx < total_modes ; idx++)
		{
                network_idx = modes[idx].network_index;
                port_idx = modes[idx].port_index;

                if((network_idx < max_path) && (port_idx < max_port))
                {
                    storage_config[network_idx].port_info[port_idx].connection_type = modes[idx].connection_type;
                }
            }
		}
    }
}


void STORAGECONFIG_CurrencyFormatInfoToDefault(NVRAM_CURRENCY_FORMAT *currency_format)
{
    currency_format->decimal_char        = NVRAM_ILLEGAL_DECIMAL_CHAR;
    currency_format->decimal_places      = NVRAM_ILLEGAL_DECIMAL_PLACES;
    currency_format->thousands_char      = NVRAM_ILLEGAL_THOUSANDS_CHAR;
    currency_format->_inuse_and_checksum = (UBYTE)0;
    memset(currency_format->post_symbol, 0, NVRAM_MAX_SYMBOL_CHARS);
    memset(currency_format->pre_symbol, 0, NVRAM_MAX_SYMBOL_CHARS);
}

#ifdef FEATURE_TIME_BASED_BLOCK
STATUS STORAGECONFIG_TimeBasedBlockSetting(UBYTE mode,_out_ NVRAM_TIME_BASED_BLOCKED_CONFIG *nv_time_based_block_config)
{
    STATUS status = ERROR;
    STORAGE_TIME_BASED_BLOCK_CONFIG time_based_block_config = {0};

    if(mode == NV_TIME_BASED_BLOCKED_MODE_SERVICE_LOCK)
    {
        status = CLIENT_GetDefaultTimeBasedServiceBlockConfig(&time_based_block_config);
    }

    if(mode == NV_TIME_BASED_BLOCKED_MODE_MASTER_LOCK)
    {
        status = CLIENT_GetDefaultTimeBasedMasterBlockConfig(&time_based_block_config);
    }

    if (status == OK)
    {
        /*copy the client value to the nvram structure*/
        nv_time_based_block_config->enabled= time_based_block_config.enabled;
        nv_time_based_block_config->block_mode= time_based_block_config.block_mode;
        nv_time_based_block_config->recurrence_mode= time_based_block_config.recurrence_mode;
        nv_time_based_block_config->repeat_days= time_based_block_config.repeat_days;
        nv_time_based_block_config->start_time = time_based_block_config.start_time;
        nv_time_based_block_config->end_time= time_based_block_config.end_time;
    }
    else
    {
       NVRAM_MSG((CORE_SEVERITY_WARNING, INS_FILE_FUN_LINE,
        "NvUtil_InitTimeBasedBlockSetting :Error in getting defeault value"));
    }
    return status;
}
#endif

void STORAGECONFIG_SystemSettings(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings,
    _in_ ULONG field_reset_mask)
{
    ISO639 lang_pref[MAX_AUDIO_PREF_LANG] = {{{0}}};
    ISO639 sub_lang_pref[MAX_SUBTITLE_PREF_LANG] = {{{0}}};
    DEF_LINE_STD def_line_std = dls_525_line;

    /* Init the default audio language */
    CLIENT_getDefaultAudioPrefLang((ISO639*)&lang_pref);

    if (field_reset_mask & E_NV_CGS_PREFERRED_AUDIO_LANG_1_FIELD_MASK)
    {
        nvram_system_settings->audio_language_1 = lang_pref[0];
    }

    if (field_reset_mask & E_NV_CGS_PREFERRED_AUDIO_LANG_2_FIELD_MASK)
    {
        nvram_system_settings->audio_language_2 = lang_pref[1];
    }

    if (field_reset_mask & E_NV_CGS_PREFERRED_AUDIO_LANG_3_FIELD_MASK)
    {
        nvram_system_settings->audio_language_3 = lang_pref[2];
    }

    /* Init the default subtitle language */
    CLIENT_getDefaultSubtitlePrefLang((ISO639*)&sub_lang_pref);

    if (field_reset_mask & E_NV_CGS_PREFERRED_SUBT_LANG_1_FIELD_MASK)
    {
        nvram_system_settings->subtitle_language_1 = sub_lang_pref[0];
    }

    if (field_reset_mask & E_NV_CGS_PREFERRED_SUBT_LANG_2_FIELD_MASK)
    {
        nvram_system_settings->subtitle_language_2 = sub_lang_pref[1];
    }

    if (field_reset_mask & E_NV_CGS_PREFERRED_SUBT_LANG_3_FIELD_MASK)
    {
        nvram_system_settings->subtitle_language_3 = sub_lang_pref[2];
    }

    /* Init the composite video output */
    if (field_reset_mask & E_NV_CGS_COMPOSITE_VIDEO_OUTPUT_FIELD_MASK)
    {
        nvram_system_settings->channel_number = CLIENT_DefaultUHFChannel();
        nvram_system_settings->channel_mode = CLIENT_DefaultUHFBandPlan();
    }

    /* Init the default volume level */
    if (field_reset_mask & E_NV_CGS_VOLUME_LEVEL_FIELD_MASK)
    {
        nvram_system_settings->volume_level = CLIENT_DefaultPercentageVolLevel();
    }

    /* Init the default line standard and video standard type */
    if (field_reset_mask & E_NV_CGS_VIDEO_STANDARD_TYPE_MASK)
    {
        def_line_std = CLIENT_DefaultLineStd();

        nvram_system_settings->line_standard = (def_line_std == dls_525_line) ? 0x1 : 0x0;

        if (def_line_std == dls_625_line)
        {
            nvram_system_settings->line_standard |= 0x02;
        }
        else
        {
            nvram_system_settings->line_standard |= 0x04;
        }

        nvram_system_settings->video_standard = CLIENT_DefaultVideoStandardType();
    }

    /* Init the default video stop mode */
    if (field_reset_mask & E_NV_CGS_FREEZE_FRAME_MODE_FIELD_MASK)
    {
        nvram_system_settings->video_stop_mode = CLIENT_GetVideoStopMode();
    }

    if (field_reset_mask & E_NV_CGS_AUDIO_PREFERENCE_MASK)
    {
        nvram_system_settings->audio_preference = AUDIO_LANGUAGE_PREFERRED_OVER_TYPE;
        if(TRUE == CLIENT_IsAudioTypePrefOverLanguage()){
            nvram_system_settings->audio_preference = AUDIO_TYPE_PREFERRED_OVER_LANGUAGE;
        }
    }
}

/*To Do*/
XSTATUS STORAGECONFIG_BookedProgramDataToDefault(NVRAM_BOOKED_PROGRAM *booked_program)
{
    XSTATUS     xstatus     = XSTATUS_ERROR;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," STORAGECONFIG_BookedProgramDataToDefault","Entry"));
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    if(booked_program != NULL)
    {
        booked_program->_inuse_and_checksum                 = (UBYTE)0;
        booked_program->booking_status                      = NVRAM_ILLEGAL_BOOKING_STATUS;
        booked_program->event_ref.event_id                  = NVRAM_ILLEGAL_EVENT_ID;
        booked_program->event_ref.service_id                = NVRAM_ILLEGAL_SERVICE_ID;
        booked_program->event_ref.transport_stream_id       = NVRAM_ILLEGAL_TRANSPORT_STREAM_ID;
        booked_program->event_ref.original_network_id       = NVRAM_ILLEGAL_ORIGINAL_NETWORK_ID;
        memset(booked_program->extra_data,0,EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM);
        booked_program->pseudo_ch                           = NVRAM_ILLEGAL_PSEUDO_CHANNEL;
        memset(booked_program->event_name,0,EPGE_NV_MAX_EVENT_NAME_SIZE);
        booked_program->content                             = NVRAM_ILLEGAL_CONTENT;
        booked_program->rating                              = NVRAM_ILLEGAL_RATING;
        booked_program->booking_flags                       = NVRAM_ILLEGAL_BOOKING_FLAG;
        booked_program->start_date                          = NVRAM_ILLEGAL_START_DATE;
        booked_program->start_time                          = NVRAM_ILLEGAL_START_TIME;
        booked_program->duration                            = NVRAM_ILLEGAL_DURATION;
        booked_program->ppv_slot                            = NVRAM_ILLEGAL_PPV_SLOT;
        booked_program->currency_format_num                 = NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM;
        booked_program->price_value                         = NVRAM_ILLEGAL_PRICE_VALUE;
        booked_program->prog_handle                         = NVRAM_ILLEGAL_PROG_HANDLE;
        booked_program->commited                            = (UBYTE)FALSE;
        xstatus = XSTATUS_OK;
    }
#endif /* FEATURE_BOOKED_PROGRAMS_IN_NVRAM */
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," STORAGECONFIG_BookedProgramDataToDefault","Exit"));
    return (xstatus);
}

/*Below funcation will reset the NVRAM BOOKED PROGRAM HISTORY STRUCTURE in nvram*/
XSTATUS STORAGECONFIG_InitializeBookedProgramHistoryDataToDefault(
    NVRAM_BOOKED_PROGRAM_HISTORY* booked_program_history)
{
    XSTATUS xstatus         =   XSTATUS_ERROR;
    if(booked_program_history != NULL)
    {
        booked_program_history->_inuse_and_checksum     = (UBYTE) 0 ;
        memset(booked_program_history->event_name,0,EPGE_NV_MAX_EVENT_NAME_SIZE);
        booked_program_history->price_value         = NVRAM_ILLEGAL_PRICE_VALUE;
        booked_program_history->currency_format_num = NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM;
        booked_program_history->content_type        = NVRAM_ILLEGAL_CONTENT;
        booked_program_history->program_id          = NVRAM_ILLEGAL_PROGRAM_ID;
        booked_program_history->catalog_id          = NVRAM_ILLEGAL_CATALOG_ID;
        memset(booked_program_history->ex_purchase_data,0,EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
        xstatus = XSTATUS_OK;
    }
    return(xstatus);
}

XSTATUS STORAGECONFIG_GetODUReprogramInfo(STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info_default)
{
    XSTATUS status = XSTATUS_OK;
    STORAGE_ODU_REPROGRAM_INFO reprogram_info_default = {0};

    /* Default values for dcss data version and odu vendor type */
    status = CLIENT_getDefaultDCSSReProgramStageVersion(&reprogram_info_default);
    if (status != XSTATUS_OK )
    {
       NVRAM_MSG((CORE_SEVERITY_WARNING, INS_FILE_FUN_LINE,
        "STORAGECONFIG_GetODUReprogramInfo : CLIENT_getDefaultDCSSReProgramStageVersion :Error in getting defeault value"));
    }
    else
    {
       odu_reprogram_info_default->dcss_data_version = reprogram_info_default.dcss_data_version;
       odu_reprogram_info_default->odu_vendor_type = reprogram_info_default.odu_vendor_type;
       odu_reprogram_info_default->dcss_last_successful_stage_version = reprogram_info_default.dcss_last_successful_stage_version;
    }
    return status;
}

void STORAGECONFIG_GetNonStdNITPID(USHORT *non_std_nit_pid)
{
   STATUS status = NOT_OK;
   USHORT pid_index = 0;
   TABLE_TYPE_PID table_typepid = {0};

   /*update non_std_nit_pid from client config if defined*/
   if (TRUE == CLIENT_EnableNonStdTablePID())
   {
       for(pid_index = 0; pid_index < CLIENT_GetMaxTablePidInfo(); pid_index++)
       {
           status = CLIENT_GetTablePidData(pid_index, &table_typepid);
           if(status == OK)
           {
               if ((NIT == table_typepid.table_type))
               {
                   *non_std_nit_pid = table_typepid.pid;
                   break;
               }
           }
       }
   }
}

void STORAGECONFIG_GetOnScreenLangEnabled(UBYTE *lang_enabled)
{
    (void) CLIENT_GetDefaultOnScreenLangEnable(lang_enabled);
}

STATUS STORAGECONFIG_GetUserConfig(_in_ USHORT client_index, _out_ NVRAM_USER *nv_user)
{
    STATUS status = ERROR;

    status = CLIENT_GetDefaultFavUserName(client_index, nv_user->user_name);

    if(EPGE_NV_MAX_AVATAR_ID > 0)
    {
        /* Keeping default value as DEFAULT */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        strcpy_s((char *)nv_user->avatar_id, (rsize_t)EPGE_NV_MAX_AVATAR_ID, (const char *)"DEFAULT");
#else
        strcpy((char *)nv_user->avatar_id, (const char *)"DEFAULT");
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
    }

    return status;
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
void STORAGECONFIG_GetHDMICECSettings(
    _out_ NVRAM_HDMI_CEC_SETTINGS *nv_cec)
{
    HDMI_CEC_CONFIG config = {0};
    if ((nv_cec != NULL) &&
        (OK == CLIENT_GetHdmiCecConfig(&config)))
    {
        nv_cec->cec_enable = config.hdmi_cec_enable;
        nv_cec->cec_one_touch_play_enable =
            config.hdmi_cec_one_touch_play_enable;
    }
    else
    {
        STORAGE_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "STORAGECONFIG_GetHDMICECSettings",
            "Failed: nv_cec[%p] or CLIENT_GetHdmiCecConfig error",
            (void *)nv_cec));
    }
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */

