/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*
******************************************************************************/

#include <stdint.h>
#include <string.h>

#include "hsa_api.h"
#include "hsa_int.h"
#include "hsa_config_util.h"

#include "systemconfig.h"

#define HSA_MAX_MEM_POOL_NAME_LEN                                  (16)
#define HSA_COMPONENT_CONFIG_FILE_NAME                             ("http_server_agent.cfg")

/*key name in kttpclient.cfg file */
#define HSA_MEM_POOL_SIZE_IN_KB                                    ("MEM_POOL_SIZE_IN_KB")
#define HSA_MEM_POOL_NAME                                          ("MEM_POOL_NAME")
#define HSA_HTTP_STREAMING_REG_URI                                 ("STREAMING_REG_URI")

/* sections in hsa.cfg file */
#define HSA_MEMORY_POOL_CONFIGURATION                              ("MEMORY_POOL")
#define HSA_HTTP_CONFIGURATION                                     ("HTTP_CONFIGURATION")

typedef struct _HSA_INT_CONFIG_PARAMS_
{
    uint32_t mem_pool_size_in_kb;
    uint8_t mem_pool_name[HSA_MAX_MEM_POOL_NAME_LEN];
    uint8_t http_streaming_reg_uri[HSA_MAX_HTTP_STREAMING_REG_URI_LEN];
}HSA_INT_CONFIG_PARAMS;

/* function declarations*/
static HSA_INT_STATUS ReadConfigFile(void);

/* Configuration structure */
static HSA_INT_CONFIG_PARAMS f_hsa_config_params;


/*******************************************************************************
*
*  Function Name : HSA_CONFIG_UTIL_Init
*  Description   : 
*  Parameters    : 
*  Changes       : None
*  Returns       : HSA_INT_STATUS
*
******************************************************************************/
HSA_INT_STATUS HSA_CONFIG_UTIL_Init(void)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_OK;

    HSA_DECLARE_FUNCTION("HSA_CONFIG_UTIL_Init");
    HSA_ENTRY();
    
    status = ReadConfigFile();

    HSA_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : HSA_CONFIG_UTIL_Term
*  Description   : 
*  Parameters    : 
*  Changes       : None
*  Returns       : HSA_INT_STATUS
*
******************************************************************************/
HSA_INT_STATUS HSA_CONFIG_UTIL_Term(void)
{
    memset(&f_hsa_config_params,0,sizeof(f_hsa_config_params));
    return HSA_INT_STATUS_OK;
}


/******************************************************************************
 *
 *  Function Name : HSA_CONFIG_UTIL_GetIntParam
 *  Description   : Gets the requested interger parameter 
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_CONFIG_UTIL_GetIntParam (_in_ HSA_CONFIG_PARAM param, 
                                              _in_ uint32_t *p_val)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_INVALID_PARAM;

    if (p_val != NULL)
    {
        status = HSA_INT_STATUS_OK;
        
        switch (param)
        {
            case HSA_CONFIG_PARAM_INT_MEMORY_PARTITION_SIZE_IN_KB:

                (*p_val) = f_hsa_config_params.mem_pool_size_in_kb;
                break;

            default:
                status = HSA_INT_STATUS_INVALID_PARAM;
                break;
        }
    }
    else
    {
        status = HSA_INT_STATUS_INVALID_PARAM;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_CONFIG_UTIL_GetStrParam
 *  Description   : Gets the requested string parameter 
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_CONFIG_UTIL_GetStrParam (_in_ HSA_CONFIG_PARAM param, 
                                              _in_out_ HSA_STRING_PARAM *p_string_param)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_INVALID_PARAM;
    uint16_t str_len = 0;

    HSA_DECLARE_FUNCTION("HSA_CONFIG_UTIL_GetStrParam");
    HSA_ENTRY();
    
    if ((p_string_param != NULL) && (p_string_param->p_data != NULL))
    {
        status = HSA_INT_STATUS_OK;
        
        switch (param)
        {

            case HSA_CONFIG_PARAM_STR_MEMORY_PARTITION_NAME:

                str_len = strlen((char*)f_hsa_config_params.mem_pool_name);
                if (p_string_param->length > str_len)
                {
                    p_string_param->length = str_len;
                    strcpy((char*)p_string_param->p_data, (char*)f_hsa_config_params.mem_pool_name);
                }
                else
                {
                    status = HSA_INT_STATUS_INVALID_PARAM;
                }
                break;

            case HSA_CONFIG_PARAM_STR_STREAMING_HTTP_REG_URI:
                str_len = strlen((char*)f_hsa_config_params.http_streaming_reg_uri);
                if (p_string_param->length > str_len)
                {
                    p_string_param->length = str_len;
                    strcpy((char*)p_string_param->p_data, (char*)f_hsa_config_params.http_streaming_reg_uri);
                }
                else
                {
                    status = HSA_INT_STATUS_INVALID_PARAM;
                }
                break;

            default:
                status = HSA_INT_STATUS_INVALID_PARAM;
                HSA_ERROR(("param is invalid"));
                break;
        }
    }
    else
    {
        status = HSA_INT_STATUS_INVALID_PARAM;
        HSA_ERROR(("invalid input params"));
    }

    HSA_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : ReadConfigFile
*  Description   : reads hsa config file and fills global config struct -> f_hsa_config_params
*  Parameters    : 
*  Changes       : None
*  Returns       : HSA_INT_STATUS
*
******************************************************************************/
static HSA_INT_STATUS ReadConfigFile(void)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t len_str_value = 0;
    
    HSA_DECLARE_FUNCTION("ReadConfigFile");
    HSA_ENTRY();

    do
    {
        if (SYSTEMCONFIG_OpenFile(HSA_COMPONENT_CONFIG_FILE_NAME, &config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            HSA_ERROR(("SYSTEMCONFIG_OpenFile failed to open cfg file"));
            break;
        }

        len_str_value = HSA_MAX_MEM_POOL_NAME_LEN;
        
        if(SYSTEMCONFIG_GetStringValue(config_handle,(const char *)HSA_MEMORY_POOL_CONFIGURATION,
                                      (const char *)HSA_MEM_POOL_NAME,(uint32_t*)&len_str_value,
                                      (char*)f_hsa_config_params.mem_pool_name) != SYSTEMCONFIG_STATUS_OK)
        {
            HSA_ERROR(("failed to get memory pool name from config file"));
            break;
        }
        else
        {
            HSA_DBG_LOW(("mem_pool_name[%s]", f_hsa_config_params.mem_pool_name));
        }

        if (SYSTEMCONFIG_GetIntegerValue(config_handle,(const char *)HSA_MEMORY_POOL_CONFIGURATION,
                                        (const char *)HSA_MEM_POOL_SIZE_IN_KB, 
                                        (uint32_t*)&f_hsa_config_params.mem_pool_size_in_kb) != SYSTEMCONFIG_STATUS_OK)
        {
            HSA_ERROR(("failed to getmemory pool size from config file"));
            break;
        }
        else
        {
            HSA_DBG_LOW(("mem_pool_size_in_kb[%d]", f_hsa_config_params.mem_pool_size_in_kb));
        }
        
        len_str_value = HSA_MAX_HTTP_STREAMING_REG_URI_LEN;
        
        if( SYSTEMCONFIG_GetStringValue(config_handle,(const char *)HSA_HTTP_CONFIGURATION,
                                    (const char *) HSA_HTTP_STREAMING_REG_URI,
                                    (uint32_t *)&len_str_value,(char *) f_hsa_config_params.http_streaming_reg_uri) != SYSTEMCONFIG_STATUS_OK)
        {
            HSA_ERROR(("failed to http client streaming register uri from config file"));
            break;
        }
        else
        {
            HSA_DBG_LOW(("http_streaming_reg_uri[%s]", f_hsa_config_params.http_streaming_reg_uri));
        }

        if (HSA_RetrieveConfigParams( &config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            HSA_ERROR(("Failed to get threadpool config"));
            break;
        }

        status = HSA_INT_STATUS_OK;
    }while(0);
    
    HSA_EXIT(status);
    return status;
}

