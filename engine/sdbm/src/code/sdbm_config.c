/*******************************************************************************
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************/

/*! \file sdbm_config.c
 *  \brief This file maintains the configuration values for the sdbm.
 *
 *  This module is responsible for updating the states and setting up the
 *  configuration values from apptask(appengine)
 *
 *  \author RavichandranR
 */


/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <string.h>

#include "type.h"
#include "device.h"
#include "apitype.h"

/* XTV specific headers */
#include "xtv1_037.h"

#include "apisienq.h"
#include "apidbm.h"
#include "apisvm.h"
#include "ucos.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "sdbm_util.h"
#include "sdbm.h"
#include "sdbm_common.h"
#include "sdbm_config.h"
#include "sdbm_debug.h"
#include "sdbm_init.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#define CARD_PERSONAL_AREA_B_SIZE         (32)
#define CARD_PERSONAL_AREA_SIZE             (32)

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

/*!
 *  @brief - SDBM_CONFIG_PARAMS info used for configuration
 */
typedef struct _SDBM_CONFIG_PARAMS
{
    USHORT bouquet_id;
    /* all new configuration should be added here*/
}SDBM_CONFIG_PARAMS;

/*******************************************************************************
 *                            Global Variables                                 *
 ******************************************************************************/
 #ifdef FEATURE_CHANNEL_SUBSCRIPTION
 /*An callback to provide the service(functionality) to get the CA status for a channel */
SDBM_ServiceCAStatusCLBKFUNC g_sdbm_service_castatus_clbk = NULL;
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
SDBM_ServiceAsRCValidationCLBKFUNC g_sdbm_service_owr_rc_clbk = NULL;
#endif
/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/

#if defined (FEATURE_EPG_COLOURING)  || defined (FEATURE_SKIP_CHANNEL_BY_CARDBIT)
static UBYTE f_sdbm_region_data_block[CARD_PERSONAL_AREA_SIZE] = {0};
#endif

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
static BOOLEAN f_sdbm_region_data_block_cached = FALSE;
#endif

static SDBM_CONFIG_PARAMS f_sdbm_config_params;
static BOOLEAN f_sdbm_network_scan_started = FALSE;
static BOOLEAN f_sdbm_process_new_table = TRUE;
static BOOLEAN f_sdbm_si_table_load_status[SDBM_SI_TABLE_ALL] = {FALSE};

/*******************************************************************************
 *                   Public Function Definitions (Inter-module)                *
 ******************************************************************************/

void SDBM_API_EnableNewTableProcessing (BOOLEAN enable)
{
    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_EnableNewTableProcessing", "Entry"));

    f_sdbm_process_new_table = enable;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_EnableNewTableProcessing", "Exit"));
}

void SDBM_API_UpdateNetworkSearchStatus (BOOLEAN is_search_started)
{
    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_UpdateNetworkSearchStatus", "Entry"));

    f_sdbm_network_scan_started = is_search_started;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_UpdateNetworkSearchStatus", "Exit"));
}

STATUS SDBM_API_SetConfigParams (SDBM_COMMIT_PARAMS sdbm_commit_params, void *value)
{
    STATUS status = OK;

    switch (sdbm_commit_params)
    {
        case SDBM_COMMIT_PARAMS_BOUQUET_ID:
            f_sdbm_config_params.bouquet_id = *((USHORT*)value);
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBM_API_SetConfigParams:", " f_sdbm_config_params.bouquet_id [%d]",f_sdbm_config_params.bouquet_id));
            break;

        /* New configuration should be handled here */
        default:
            status = ERROR;
            break;
    }

    return status;
}

STATUS SDBM_API_UpdateRegionDataBlock (UBYTE *region_data_block)
{
    STATUS status = ILLEGAL_FEATURE;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_UpdateRegionDataBlock:", " "));

#if defined (FEATURE_EPG_COLOURING)  || defined (FEATURE_SKIP_CHANNEL_BY_CARDBIT)
     if (region_data_block != NULL)
    {
        memcpy ((void*)f_sdbm_region_data_block,
            (void*)region_data_block, CARD_PERSONAL_AREA_SIZE);
        status = OK;
        #ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
            f_sdbm_region_data_block_cached = TRUE;
        #endif
    }
    else
    {
        status = ERROR;
    }
#endif

    return status;
}

STATUS SDBM_API_GetRegionDataBuffer (UBYTE *region_data_block)
{
    STATUS status = ILLEGAL_FEATURE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBM_API_GetRegionDataBuffer", "Entry"));

#if defined (FEATURE_EPG_COLOURING)  || defined (FEATURE_SKIP_CHANNEL_BY_CARDBIT)
     if (region_data_block != NULL)
    {
        memcpy ((void*)region_data_block ,
            (void*)f_sdbm_region_data_block, CARD_PERSONAL_AREA_SIZE);
        status = OK;
    }
    else
    {
        status = ERROR;
    }
#endif
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBM_API_GetRegionDataBuffer", "Exit"));

    return status;
}

/*******************************************************************************
 *                   Public Function Definitions (Intra-module)                *
 ******************************************************************************/
/* Function to initialize unitialized sdbm config global variables */
void SDBMCONFIG_InitGlobals(void)
{
    memset( &f_sdbm_config_params, 0, sizeof(SDBM_CONFIG_PARAMS));
}

STATUS SDBMCONFIG_SetSITableLoadStatus (BOOLEAN load_status, ULONG table_id)
{
    STATUS status  = ERROR;

    switch (table_id)
    {
        case SDBM_SI_TABLE_INDEX_BAT: /* NoBreak-FallThrough */
        case SDBM_SI_TABLE_INDEX_NIT:/* NoBreak-FallThrough */
        case SDBM_SI_TABLE_INDEX_SDT:/* NoBreak-FallThrough */
        case SDBM_SI_TABLE_INDEX_SCH:/* NoBreak-FallThrough */
        case SDBM_SI_TABLE_INDEX_REF:
            f_sdbm_si_table_load_status[table_id] = load_status;
            status = OK;
            break;

        default:
            break;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_SetSITableLoadStatus:", "status[%d]"
              "table index[%lu],load_status[%d]",
              status, table_id,load_status));

    return status;
}

STATUS SDBMCONFIG_GetSITableLoadStatus (BOOLEAN *load_status, ULONG table_id)
{
    STATUS status  = ERROR;

    switch (table_id)
    {
        case SDBM_SI_TABLE_INDEX_BAT: /* NoBreak-FallThrough */
        case SDBM_SI_TABLE_INDEX_NIT:
            *load_status = f_sdbm_si_table_load_status[table_id];
            status = OK;
            break;
        /* SI table load status is set only for BAT & NIT in
           ENGAPIDvbSimSetSITableLoadStatus()*/
        case SDBM_SI_TABLE_INDEX_SDT: /* NoBreak-FallThrough */
        case SDBM_SI_TABLE_INDEX_SCH: /* NoBreak-FallThrough */
        case SDBM_SI_TABLE_INDEX_REF: /* NoBreak-FallThrough */
        default:
            break;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_SetSITableLoadStatus:", "status[%d]"
              "table index[%lu],load_status[%d]",
              status, table_id, *load_status));

    return status;
}

#if defined (FEATURE_EPG_COLOURING)  || defined (FEATURE_SKIP_CHANNEL_BY_CARDBIT)
UBYTE SDBMCONFIG_GetByteFromRegionDataBlock (UBYTE offset)
{
    return f_sdbm_region_data_block[offset];
}
#endif

USHORT SDBMCONFIG_GetBouquetId (void)
{
    return f_sdbm_config_params.bouquet_id;
}


USHORT SDBMCONFIG_GetNetworkId (void)
{
    STATUS status =   ERROR;
    USHORT  broadcaster_network_id  = 0;
    NVRAM_GENERAL_SETTINGS  nvram_data  ={0};

    status =  STORAGE_API_GetGeneralSettings(&nvram_data);
    if (status == OK)
    {
        broadcaster_network_id = nvram_data.broadcaster_network_id;
    }
    else
    {
        broadcaster_network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
    }
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"SDBMCONFIG_GetNetworkId:",
        "Broadcaster_network_id = %d",broadcaster_network_id));

    return broadcaster_network_id;
}

BOOLEAN SDBMCONFIG_IsNetworkScanStarted (void)
{
    return f_sdbm_network_scan_started;
}

BOOLEAN SDBMCONFIG_IsTableProcessingAllowed (void)
{
    return f_sdbm_process_new_table;
}

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
BOOLEAN SDBMCONFIG_IsCachedRegionBlockDataValid(void)
{
    return f_sdbm_region_data_block_cached;
}

STATUS SDBMCONFIG_GetSkipRegionBlockUpdateStatus(_in_ UBYTE *region_data_block, _out_ BOOLEAN *is_updated)
{
    STATUS status = ERROR;
    UBYTE sdbm_temp_data_block[CARD_PERSONAL_AREA_SIZE] = {0};
    USHORT idx = 0;
    UBYTE oldbyte_val =0;
    UBYTE newbyte_val =0; 
    UBYTE skip_ch_start_bit = 0;
    UBYTE total_no_skip_bits = 0;		

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMCONFIG_GetSkipRegionBlockUpdateStatus:", " "));

    if (region_data_block == NULL || is_updated == NULL)
    {
        return status;
    }    

    *is_updated = TRUE;
    
    if (f_sdbm_region_data_block_cached == TRUE)
    {
        memcpy ((void*)sdbm_temp_data_block,
                (void*)region_data_block, CARD_PERSONAL_AREA_SIZE);

        skip_ch_start_bit = CLIENT_GetSkipChannelStartBitOnCardRegion();
        total_no_skip_bits = CLIENT_GetTotalNumOfSkipBitsOnCardRegion();
        idx = skip_ch_start_bit;
        
        while (idx < (skip_ch_start_bit + total_no_skip_bits))
        {
            oldbyte_val = f_sdbm_region_data_block [idx/NUM_OF_BITS_IN_BYTE];
            newbyte_val = sdbm_temp_data_block [idx/NUM_OF_BITS_IN_BYTE];

            if (idx % NUM_OF_BITS_IN_BYTE == 0)
            {
                if ((idx + NUM_OF_BITS_IN_BYTE) <= (skip_ch_start_bit + total_no_skip_bits))
                {
                    
                    if (oldbyte_val != newbyte_val)
                    {
                        /* If there is any modification found in the bytes, break the loop */
                        break;
                    }
                    idx= idx + NUM_OF_BITS_IN_BYTE;					
                }
                else
                {
                    /* Bitwise comparison */
                    if ((oldbyte_val & (0x01<< (idx % NUM_OF_BITS_IN_BYTE))) == (newbyte_val & (0x01<< (idx % NUM_OF_BITS_IN_BYTE))))
                    {
                        idx++;
                    }
                    else 
                    {
                        break;
                    }
                }
            }
            else
            {
                /* Bitwise comparison */
                if ((oldbyte_val & (0x01<< (idx % NUM_OF_BITS_IN_BYTE))) == (newbyte_val & (0x01<< (idx % NUM_OF_BITS_IN_BYTE))))	
                {
                            idx++;
                }
                else
                {
                    break;
                }
            }
        }

        if (idx == (skip_ch_start_bit + total_no_skip_bits))
        {
            *is_updated = FALSE;
        } 
    }
    status = OK;
	
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMCONFIG_GetSkipRegionBlockUpdateStatus:", "is_updated [%d]", *is_updated));             
             
    return status;
}
#endif /* FEATURE_SKIP_CHANNEL_BY_CARDBIT */

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
STATUS SDBM_API_RegisterServiceCAStatusCallback(SDBM_ServiceCAStatusCLBKFUNC clbk)
{
    g_sdbm_service_castatus_clbk = clbk;

    return OK;
}
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
STATUS SDBM_API_RegisterOWRRCValidationcallback(SDBM_ServiceAsRCValidationCLBKFUNC clbk)
{
    g_sdbm_service_owr_rc_clbk = clbk;

    return OK;
}
#endif
