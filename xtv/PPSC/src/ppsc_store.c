/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PPSC
*  File Name         : ppsc_store.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the implementations of functions for the PPSC store.
*                      PPSC store is used to store all the PPSC configurations
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "memman.h"
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "http_api_async.h"
#include "ppsc_api.h"
#include "ppsc_int.h"
#include "ppsc_store.h"
#include "ppsc_init.h"
#include "ppsc_task.h"

#define MAX_PPS_SERVER_ROOT_ADDR_LEN        256
#define SERVER_LOCATOR_ADDI_PARAM           "/pps"

static PPSC_CONFIG_STORE f_config_store = { 0 };
static uint8_t ppsc_server_root[MAX_PPS_SERVER_ROOT_ADDR_LEN] = {0};

SYSTEMUTIL_THR_Mutex_t ppsc_store_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
#define PPSC_STORE_LOCK()   SYSTEMUTIL_THR_MutexLock(&ppsc_store_mutex);
#define PPSC_STORE_UNLOCK() SYSTEMUTIL_THR_MutexUnlock(&ppsc_store_mutex);

/*******************************************************************************
 *  Function Name : GetDecodedString
 *  Description   : Gets a string in the specified encoding type from a system string
 *                  handle
 *
 *  Parameters    : [in] string_hdl => SystemString handle
 *                  [in] enc_type => Required encoding type of the output string
 *                  [out] buffer => Buffer containing the decoded string
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Success else PPSC_INT_STATUS_NOT_OK
 ******************************************************************************/
static PPSC_INT_STATUS GetDecodedString(SYSTEMSTRING_Handle string_hdl,SYSTEMSTRING_Encoding enc_type,uint8_t **buffer)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status;
    uint32_t string_len = 0;
    uint32_t actual_string_len = 0;

    PPSC_FN_ENTRY("GetDecodedString");

    if (string_hdl != NULL)
    {
        sys_status = SYSTEMSTRING_GetByteLength(string_hdl,enc_type,&string_len);
        if (SYSTEM_STATUS_IS_OK(sys_status)&&(string_len))
        {
            if ((*buffer == NULL)||(strlen((char *)*buffer) != string_len))
            {
                *buffer = PPSC_REALLOC(*buffer,string_len + 1);
            }

            if(*buffer != NULL)
            {
                (*buffer)[string_len] = 0;
                sys_status = SYSTEMSTRING_GetBytes(string_hdl,enc_type,string_len,
                                            &actual_string_len,*buffer);
                if(SYSTEM_STATUS_IS_OK(sys_status) && (actual_string_len == string_len))
                {
                    PPSC_DBG_INFO(("Decoded String: %s",*buffer));
                    status = PPSC_INT_STATUS_OK;
                }
                else
                {
                    PPSC_FREE(*buffer);
                    *buffer = NULL;
                }
            }
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : CreatePPSServerRootAddress
 *  Description   : Creates the root address(Root URI) of the PPS server for
 *                  for communicating with the PPS server
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void CreatePPSServerRootAddress(void)
{
    uint16_t                        pps_server_len;

    PPSC_FN_ENTRY("CreatePPSServerRootAddress");

    pps_server_len = snprintf((char *)ppsc_server_root,MAX_PPS_SERVER_ROOT_ADDR_LEN,"%s%s/households/%s/",
                              f_config_store.pps_server_uri, f_config_store.pps_server_uri_addi_param, f_config_store.hh_id);
    if (pps_server_len >= MAX_PPS_SERVER_ROOT_ADDR_LEN)
    {
        strcpy((char *)ppsc_server_root,"");
    }
    else
    {
        PPSC_DBG_INFO(("PPS Server root address: %s",ppsc_server_root));
    }
}

/*******************************************************************************
 *  Function Name : PPSC_GetPPSStoreData
 *  Description   : Fetched the required data from the PPSC Store
 *
 *  Parameters    : [in-out] store_data => This structure contains the type of
 *                                         data required from store. The data is also
 *                                         updated in this same structure
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_GetPPSStoreData(PPSC_CONFIG_STORE_DATA *store_data)
{
    switch (store_data->config_data_type)
    {
        case PPSC_PPS_SERVER_ROOT_ADDR:
            if (strlen((char *)ppsc_server_root))
            {
                store_data->config_data.pps_server_root_addr = ppsc_server_root;
            }
            break;
        case PPSC_PPS_SERVER_URI:
            if (strlen((char *)f_config_store.pps_server_uri))
            {
                store_data->config_data.pps_server_uri = f_config_store.pps_server_uri;
            }            
            break;
        case PPSC_PPS_SERVER_ADDR_ADDI_PARAM:
            if (strlen((char *)f_config_store.pps_server_uri_addi_param))
            {
                store_data->config_data.pps_server_addr_addi_param = f_config_store.pps_server_uri_addi_param;
            }            
            break;
        case PPSC_PPS_SERVER_TIMEOUT:
            store_data->config_data.time_out = f_config_store.time_out;
            break;
        case PPSC_PPS_SERVER_NUM_RETRY:
            store_data->config_data.num_retry = f_config_store.num_retry;
            break;
        case PPSC_DEVICE_ID:
            store_data->config_data.device_id = f_config_store.device_id;
            break;
        case PPSC_PPS_HH_ID:
            store_data->config_data.household_id = f_config_store.hh_id;
            break;
        default:
            break;
    }
}

/*******************************************************************************
 *  Function Name : PPSC_StoreConfigInfo
 *  Description   : Stores config data in the PPSC store
 *
 *  Parameters    : [in] config => Contains the data to be stored in the PPSC store
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Stored succesfully
 ******************************************************************************/
PPSC_INT_STATUS PPSC_StoreConfigInfo(PPSC_API_CONFIG_INFO_PARAMS *config)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_StoreConfigInfo");

    PPSC_STORE_LOCK();

    switch (config->param_type)
    {
        case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC_ADDI_PARAM:
            status = GetDecodedString(config->param.ppsc_server_loc_addi_param, SYSTEMSTRING_ENCODING_UTF8, 
                            &(f_config_store.pps_server_uri_addi_param));
            
            if ((status == PPSC_INT_STATUS_OK) && (f_config_store.hh_id != NULL) && (f_config_store.pps_server_uri != NULL))
            {
                CreatePPSServerRootAddress();
            }
            break;
        case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC:
            status = GetDecodedString(config->param.ppsc_server_loc,SYSTEMSTRING_ENCODING_UTF8,&(f_config_store.pps_server_uri));

            if (NULL == f_config_store.pps_server_uri_addi_param)
            {
                f_config_store.pps_server_uri_addi_param = PPSC_MALLOC(strlen(SERVER_LOCATOR_ADDI_PARAM) + 1);
                if (NULL != f_config_store.pps_server_uri_addi_param)
                {
                    /* Set addiionl path as "pps" by default if OCT doesn't passes */
                    strcpy((char *)f_config_store.pps_server_uri_addi_param, (const char *)SERVER_LOCATOR_ADDI_PARAM);
                }
            }
            
            if ((status == PPSC_INT_STATUS_OK)&&(f_config_store.hh_id != NULL))
            {
                CreatePPSServerRootAddress();
            }
            break;
        case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_HH_ID:
            status = GetDecodedString(config->param.household_id,SYSTEMSTRING_ENCODING_UTF8,&(f_config_store.hh_id));
            if ((status == PPSC_INT_STATUS_OK)&&(f_config_store.pps_server_uri != NULL))
            {
                CreatePPSServerRootAddress();
            }
            break;
        case PPSC_API_CONFIG_INFO_PARAM_TYPE_I_NO_OF_RETRY:
            f_config_store.num_retry = config->param.no_of_retry;
            break;
        case PPSC_API_CONFIG_INFO_PARAM_TYPE_I_TIME_OUT:
            f_config_store.time_out = config->param.time_out;
            break;
        case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_DEVICE_ID:
            f_config_store.device_id = config->param.device_id;
            break;
        default:
            break;
    }

    PPSC_STORE_UNLOCK();

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_IsPPSServerRequiredParamsSet
 *  Description   : Checkes if the config params stored in the PPSC store to process
 *                  the specified request type
 *
 *  Parameters    : [in] req_type => Request type
 *  Changes       :
 *  Returns       : true => Required params present in PPSC store
 *                  false => true => Required params not present in PPSC store
 ******************************************************************************/
bool PPSC_IsPPSServerRequiredParamsSet(PPSC_API_REQUEST_TYPE req_type)
{
    bool required_params_set = false;

    PPSC_FN_ENTRY("PPSC_IsPPSServerRequiredParamsSet");

    PPSC_STORE_LOCK();

    switch (req_type)
    {
        case PPSC_API_REQUEST_TYPE_ADD_BOOKING:
        case PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM:
        case PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM:
        case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
        case PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM:
        case PPSC_API_REQUEST_TYPE_GET_PVRS:
            required_params_set = strlen((char *)ppsc_server_root)?true:false;
            PPSC_DBG_INFO(("PPS Server root address: [%s]",ppsc_server_root));
            break;
        default:
            break;
    }

    PPSC_STORE_UNLOCK();

    PPSC_FN_EXIT(required_params_set);
    return required_params_set;
}

/*******************************************************************************
 *  Function Name : PPSC_CopyConfigInfoParams
 *  Description   : Stores config Info params from source to destination
 *
 *  Parameters    : [in] src_config => Source config info params
 *                  [in] num_src_params => Number of source params
 *                  [in] dest_config => Destination config info params
 *                  [out] num_dest_params => Number of destination params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => copied successfully
 *                  PPSC_INT_STATUS_NOT_OK => copy failed
 ******************************************************************************/
PPSC_INT_STATUS PPSC_CopyConfigInfoParams(PPSC_API_CONFIG_INFO_PARAMS   *src_config,
                                          uint32_t                      num_src_params,
                                          PPSC_API_CONFIG_INFO_PARAMS   *dest_config,
                                          uint32_t                      *num_dest_params)
{
    PPSC_INT_STATUS  status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS    sys_status = PPSC_INT_STATUS_OK;
    uint32_t         src_idx = 0;

    PPSC_FN_ENTRY("PPSC_CopyConfigInfoParams");

    for (src_idx = 0;src_idx < num_src_params;src_idx++)
    {
        status = PPSC_INT_STATUS_OK;

        switch (src_config->param_type)
        {
            case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC:
                sys_status = SYSTEMSTRING_Clone(src_config->param.ppsc_server_loc, &(dest_config->param.ppsc_server_loc));
                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                }
                break;

            case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC_ADDI_PARAM:
                sys_status = SYSTEMSTRING_Clone(src_config->param.ppsc_server_loc_addi_param, 
                                        &(dest_config->param.ppsc_server_loc_addi_param));
                
                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                }
                break;
                
            case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_HH_ID:
                sys_status = SYSTEMSTRING_Clone(src_config->param.household_id, &(dest_config->param.household_id));
                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    status = PPSC_INT_STATUS_NOT_OK;
                }
              break;

            case PPSC_API_CONFIG_INFO_PARAM_TYPE_I_NO_OF_RETRY:
                dest_config->param.no_of_retry = src_config->param.no_of_retry;
                break;

            case PPSC_API_CONFIG_INFO_PARAM_TYPE_I_TIME_OUT:
                dest_config->param.time_out = src_config->param.time_out;
                break;

            case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_DEVICE_ID:
                dest_config->param.device_id = src_config->param.device_id;
                break;

            default:
                break;
        }

        if (PPSC_INT_STATUS_OK != status)
        {
            PPSC_DBG_INFO(("Failed to copy param type %lu",src_config->param_type));
            break;
        }

        dest_config->param_type = src_config->param_type;
        src_config++;
        dest_config++;
        (*num_dest_params)++;
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_DestroyConfigInfoParams
 *  Description   : Destroys config Info params
 *
 *  Parameters    : [in] config_params => config info params
 *                  [in] num_params => Number of config params
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => destroy successfully
 *                  PPSC_INT_STATUS_NOT_OK => destroy failed
 ******************************************************************************/
PPSC_INT_STATUS PPSC_DestroyConfigInfoParams(PPSC_API_CONFIG_INFO_PARAMS   *config_params,
                                             uint32_t                      num_params)
{
    PPSC_INT_STATUS  status = PPSC_INT_STATUS_NOT_OK;
    uint32_t         cfg_idx = 0;

    PPSC_FN_ENTRY("PPSC_DestroyConfigInfoParams");

    if (NULL != config_params)
    {
        status = PPSC_INT_STATUS_OK;
        for (cfg_idx = 0;cfg_idx < num_params;cfg_idx++)
        {
            switch (config_params[cfg_idx].param_type)
            {
                case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC:
                    if (SYSTEMSTRING_NULL_HANDLE != config_params[cfg_idx].param.ppsc_server_loc)
                    {
                        (void)SYSTEMSTRING_Destroy(config_params[cfg_idx].param.ppsc_server_loc);
                        config_params[cfg_idx].param.ppsc_server_loc = SYSTEMSTRING_NULL_HANDLE;
                    }
                    break;

                case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_HH_ID:
                    if (SYSTEMSTRING_NULL_HANDLE != config_params[cfg_idx].param.household_id)
                    {
                        (void)SYSTEMSTRING_Destroy(config_params[cfg_idx].param.household_id);
                        config_params[cfg_idx].param.household_id = SYSTEMSTRING_NULL_HANDLE;
                    }
                  break;
                  
                case PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC_ADDI_PARAM:
                    if (SYSTEMSTRING_NULL_HANDLE != config_params[cfg_idx].param.ppsc_server_loc_addi_param)
                    {
                        (void)SYSTEMSTRING_Destroy(config_params[cfg_idx].param.ppsc_server_loc_addi_param);
                        config_params[cfg_idx].param.ppsc_server_loc_addi_param = SYSTEMSTRING_NULL_HANDLE;
                    }                    
                    break;
                    
                default:
                    break;
            }
        }
        PPSC_FREE(config_params);
    }

    PPSC_FN_EXIT(status);
    return status;
}



