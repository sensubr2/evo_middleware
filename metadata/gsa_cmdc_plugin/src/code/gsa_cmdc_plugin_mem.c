/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA CMDC Plugin
*  Task/Module Name    : Memory Interfaces implementation
*  File Name           :
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         :
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "diag_log.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_common.h"
#include "memman_api.h"
#include "memman.h"

/* API includes */
#include "cmdc_api_pb.h"
#include "gsa.h"
#include "gsa_plugin.h"

/* Internal Includes */
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_cfg.h"
#include "gsa_cmdc_plugin_mem.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#define GSA_CMDC_PLUGIN_MEMPOOL_SECTION_NAME        "MEMORY_CONFIGURATION"

/************************** GLOBAL VARIABLES ***********************************/ 
static MEMMAN_API_MemoryPoolHandle *f_gsa_cmdc_plugin_mempoolhandle = NULL;

extern DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;

/* Function Definitions */
/*******************************************************************************
*
*    Function Name : GSA_CMDC_Plugin_MemInit()
*    Description   : This function will initialise memory pool for GSA CMDC Plugin.
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MemInit(void)
{
    uint8_t                 pool_name[MEMMAN_API_MAX_POOL_NAME_LEN] = {0U};
    uint32_t                pool_name_len = MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t                pool_size = 0U, pool_flags = 0U;
    SYSTEMCONFIG_HANDLE     config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_ILLEGAL_OPERATION;
    SYSTEM_STATUS sys_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_MemInit");

    sys_status = MEMMAN_API_Init();

    if( MEMMAN_API_STATUS_OK == sys_status )
    {
        if (SYSTEMCONFIG_OpenFile(GSA_CMDC_PLUGIN_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            GCPL_DBG_ERROR(("Cannot open config file"));
        }
        else if (SYSTEMCONFIG_GetStringValue(config_handle, GSA_CMDC_PLUGIN_MEMPOOL_SECTION_NAME,
                "POOL_NAME", &pool_name_len, (char *)pool_name) != SYSTEMCONFIG_STATUS_OK)
        {
            GCPL_DBG_ERROR(("Cannot read pool name"));
        }
        else if (SYSTEMCONFIG_GetIntegerValue(config_handle, GSA_CMDC_PLUGIN_MEMPOOL_SECTION_NAME,
                "POOL_SIZE", &pool_size) != SYSTEMCONFIG_STATUS_OK)
        {
            GCPL_DBG_ERROR(("Cannot read pool size"));
        }
        else if (SYSTEMCONFIG_GetIntegerValue(config_handle, GSA_CMDC_PLUGIN_MEMPOOL_SECTION_NAME,
                "POOL_FLAGS", &pool_flags) != SYSTEMCONFIG_STATUS_OK)
        {
            GCPL_DBG_ERROR(("Cannot read pool flags"));
        }
        else if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            GCPL_DBG_ERROR(("Cannot close config file"));
        }
        else
        {
            sys_status = MEMMAN_API_MemoryPoolCreateP(&f_gsa_cmdc_plugin_mempoolhandle,
                                                  (char *)pool_name,
                                                  pool_flags,
                                                  NULL,
                                                  pool_size,
                                                  MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                  0U);

            if ((sys_status != MEMMAN_API_STATUS_OK) && (sys_status != MEMMAN_API_STATUS_POOL_EXISTS))
            {
                status = GSA_CMDC_PLUGIN_STATUS_FAILED;
            }
            else
            {
                GCPL_DBG_INFO(("Memory pool successfully initialized f_gsa_cmdc_plugin_mempoolhandle = %d",
                                                                            f_gsa_cmdc_plugin_mempoolhandle));
                status = GSA_CMDC_PLUGIN_STATUS_OK;
            }
        }
    }

    GCPL_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_MemTerm()
*
******************************************************************************/
/*!
*  \brief         This function will free memory pool of GSA CMDC Plugin.
*
*  \param[in]     
*  
*  \return        
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MemTerm(void)
{
    GSA_CMDC_PLUGIN_INT_STATUS ret_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS memman_status = MEMMAN_API_STATUS_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_MemTerm");

    memman_status = MEMMAN_API_MemoryPoolDestroyP(f_gsa_cmdc_plugin_mempoolhandle);
    if(MEMMAN_API_STATUS_OK == memman_status)
    {
        f_gsa_cmdc_plugin_mempoolhandle = NULL;

        memman_status = MEMMAN_API_Term();
        if(MEMMAN_API_STATUS_OK == memman_status)
        {
            ret_status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
        else
        {
            GCPL_DBG_ERROR(("MEMMAN_API_Term failed, status = 0x%X", memman_status));
        }
    }
    else
    {
        GCPL_DBG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed, status = 0x%X", memman_status));
    }

    GCPL_DBG_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_Malloc()
*
******************************************************************************/
/*!
*  \brief         This function will allocate memory for requested size.
*
*  \param[in]     
*  
*  \return        
*
******************************************************************************/
void *GSA_CMDC_Plugin_Malloc(uint32_t size)
{
    uint32_t *ptr = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Malloc");

    ptr = MEMMAN_API_AllocStaticP(f_gsa_cmdc_plugin_mempoolhandle, size);
    if(NULL != ptr)
    {
        memset(ptr, 0x0U, size);
        GCPL_DBG_INFO(("allocated ptr = 0x%x, size = %lu", ptr, size));
    }
    else
    {
        GCPL_DBG_ERROR(("MEMMAN_API_AllocStaticP failed, out-of-memory error"));
    }

    GCPL_DBG_EXIT(0);
    return (void *)ptr;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_Free
*
******************************************************************************/
/*!
*  \brief         This function will free allocated memory.
*
*  \param[in]     
*  
*  \return        
*
******************************************************************************/
void GSA_CMDC_Plugin_Free(void *ptr)
{
   SYSTEM_STATUS sys_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Free");

    sys_status = MEMMAN_API_FreeStaticP(f_gsa_cmdc_plugin_mempoolhandle, ptr);
    if(MEMMAN_API_STATUS_OK != sys_status)
    {
        GCPL_DBG_ERROR(("MEMMAN_API_FreeStaticP failed sys_status 0x%x", sys_status));
    }

    GCPL_DBG_EXIT(sys_status);
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SYSTEMUTIL_CTX_Free
*
******************************************************************************/
/*!
*  \brief         This function will free allocated memory used by systemutils.
*
*  \param[in]     
*  
*  \return        
*
******************************************************************************/
SYSTEM_STATUS GSA_CMDC_Plugin_SYSTEMUTIL_CTX_Free(void *ptr)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_OK;

    GSA_CMDC_Plugin_Free(ptr);

    return (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_CMDC_PLUGIN_IF_ID, SEVERITY_NONE, int_status));
}

