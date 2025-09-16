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
*  File Name         : ppsc_store.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the declarations of functions for the PPSC store.
*                      PPSC store is used to store all the PPSC configurations
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

typedef struct ppsc_config_store
{
    uint8_t *pps_server_uri;
    uint8_t *pps_server_uri_addi_param; // To get the additional path of server
    uint16_t num_retry;
    uint16_t time_out;
    uint8_t *hh_id;
    uint32_t device_id;
}PPSC_CONFIG_STORE;

typedef enum
{
    PPSC_PPS_SERVER_ROOT_ADDR,
    PPSC_PPS_SERVER_URI,
    PPSC_PPS_SERVER_ADDR_ADDI_PARAM,
    PPSC_PPS_SERVER_TIMEOUT,
    PPSC_PPS_SERVER_NUM_RETRY,
    PPSC_DEVICE_ID,
    PPSC_PPS_HH_ID
}PPSC_CONFIG_STORE_DATA_TYPE;

typedef struct
{
    PPSC_CONFIG_STORE_DATA_TYPE config_data_type;
    union
    {
        uint8_t *pps_server_root_addr;
        uint8_t *pps_server_uri;
        uint8_t *pps_server_addr_addi_param;        
        uint8_t *household_id;
        uint16_t time_out;
        uint16_t num_retry;
        uint32_t device_id;
    }config_data;
}PPSC_CONFIG_STORE_DATA;

bool PPSC_IsPPSServerRequiredParamsSet(PPSC_API_REQUEST_TYPE req_type);

PPSC_INT_STATUS PPSC_StoreConfigInfo(PPSC_API_CONFIG_INFO_PARAMS *config);

void PPSC_GetPPSStoreData(PPSC_CONFIG_STORE_DATA *store_data);

PPSC_INT_STATUS PPSC_CopyConfigInfoParams(PPSC_API_CONFIG_INFO_PARAMS   *src_config,
                                          uint32_t                      num_src_params,
                                          PPSC_API_CONFIG_INFO_PARAMS   *dest_config,
                                          uint32_t                      *num_dest_params);

PPSC_INT_STATUS PPSC_DestroyConfigInfoParams(PPSC_API_CONFIG_INFO_PARAMS   *config_params,
                                             uint32_t                      num_params);

