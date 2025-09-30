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

#include <stdio.h>
#include <stdbool.h>

#include "hsa_api.h"
#include "hsa_int.h"
#include "hsa_util.h"
#include "hsa_diag_util.h"
#include "hsa_config_util.h"
#include "hsa_mem_util.h"
#include "hsa_os_util.h"
#include "hsa_httpserver_util.h"
#include "hsa_threadpool_util.h"

/* File Data Types */
typedef struct HSA_UTIL_INIT_STATUS_PARAM_
{
    uint32_t util_mask;
    HSA_UTIL_INIT_STATUS init_status;
}HSA_UTIL_INIT_STATUS_PARAM;

/* File-Scope Global Variables */
static bool f_hsa_module_init_done = false;
static uint32_t f_hsa_util_init_mask = 0;

/* Static Function Declarations */
static HSA_API_STATUS ConvertIntToApiStatus (HSA_INT_STATUS status);
static HSA_INT_STATUS InitializeUtil(void);
static HSA_INT_STATUS TerminateUtil (void);


/*******************************************************************************
 *
 *  Function Name : HSA_Init
 *  Description   : Initializes HSA component
 *  Parameters    : void
 *  Changes       : None
 *  Returns       : HSA_API_STATUS
 *
 ******************************************************************************/
HSA_API_STATUS HSA_Init (void)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;

    HSA_DECLARE_FUNCTION("HSA_Init");
    HSA_ENTRY();

    do
    {
        if(f_hsa_module_init_done == true)
        {
            status = HSA_INT_STATUS_OK;
            HSA_DBG_LOW(("HSA already inialized"));
            break;
        }

        status = InitializeUtil();

        if(status != HSA_INT_STATUS_OK)
        {
            HSA_ERROR(("HSA_UTIL_Init failed with status = %d",status));
            break;
        }

        /* Initialize Streaming only if Port initialization is complete */
        if (status == HSA_INT_STATUS_OK)
        {
            status = HSA_INT_StreamInit();

            if(status != HSA_INT_STATUS_OK)
            {
                (void)TerminateUtil();
                HSA_ERROR(("HSA_INT_StreamInit failed with status = %d",status));
                break;
            }

            /* All success */
            f_hsa_module_init_done = true;
        }
        else
        {
            HSA_DBG_HIGH(("HSA_UTIL_Init returned Async status."));
        }
        
    }while(0);
       
    HSA_EXIT(status);

    return ConvertIntToApiStatus(status);
}


/*******************************************************************************
 *
 *  Function Name : HSA_Term
 *  Description   : Terminates HSA High component
 *  Parameters    : void
 *  Changes       : None
 *  Returns       : HSA_API_STATUS
 *
 ******************************************************************************/
HSA_API_STATUS HSA_Term (void)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;

    HSA_DECLARE_FUNCTION("HSA_Term");
    HSA_ENTRY();

    do
    {
        if(f_hsa_module_init_done == false)
        {
            status = HSA_INT_STATUS_OK;
            HSA_DBG_LOW(("HSA_HIGH already Terminated"));
            break;
        }

        status = HSA_INT_StreamTerm();

        if(status != HSA_INT_STATUS_OK)
        {
            HSA_ERROR(("HSA_INT_StreamTerm failed with status = %d",status));
            break;
        }

        
        status = TerminateUtil();

        if(status != HSA_INT_STATUS_OK)
        {
            HSA_ERROR(("HSA_UTIL_Term failed with status = %d",status));
            break;
        }

        f_hsa_module_init_done = false;
        
    }while(0);

    HSA_EXIT(status);

    return ConvertIntToApiStatus(status);
}

/*******************************************************************************
 *
 *  Function Name : ConvertIntToApiStatus
 *  Description   : Converts the internal HSA status to API status
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_API_STATUS
 *
 ******************************************************************************/
static HSA_API_STATUS ConvertIntToApiStatus (HSA_INT_STATUS status)
{
    HSA_API_STATUS api_status = HSA_API_STATUS_ERROR;

    switch(status)
    {
        case HSA_INT_STATUS_OK:
        {
            api_status = HSA_API_STATUS_OK;
            break;
        }

        case HSA_INT_STATUS_ILLEGAL_OPERATION:
        {
            api_status = HSA_API_STATUS_ILLEGAL_OPERATION;
            break;
        }

        case HSA_INT_STATUS_INVALID_PARAM:
        {
            api_status = HSA_API_STATUS_INVALID_PARAM;
            break;
        }

        case HSA_INT_STATUS_OUT_OF_MEMORY:
        {
            api_status = HSA_API_STATUS_OUT_OF_MEMORY;
            break;
        }

        case HSA_INT_STATUS_ERROR:
        {
            api_status = HSA_API_STATUS_ERROR;
            break;
        }

        case HSA_INT_STATUS_FEATURE_NOT_SUPPORTED:
        {
            api_status = HSA_API_STATUS_FEATURE_NOT_SUPPORTED;
            break;
        }
        
        case HSA_INT_STATUS_ASYNC:
        {
            api_status = HSA_API_STATUS_ASYNC;
            break;
        }

        default:
        {
            api_status = HSA_API_STATUS_ERROR;
            break;
        }
    }

    return api_status;
}


/*******************************************************************************
 *
 *  Function Name : InitializeUtil
 *  Description   : Iniatializes the util layer of HSA
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
static HSA_INT_STATUS InitializeUtil(void)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    HSA_DECLARE_FUNCTION("InitializeUtil");
    HSA_ENTRY();
    
    do
    {
        HSA_DIAG_UTIL_Init();
        f_hsa_util_init_mask = HSA_DIAG_UTIL; /* Diag Port is always initialized */
        
        status = HSA_CONFIG_UTIL_Init();
        if (status != HSA_INT_STATUS_OK)
        {
            HSA_DIAG_UTIL_Term();
            HSA_ERROR((" HSA_CONFIG_UTIL_Init failed with status = %d",status));
            break;
        }
        f_hsa_util_init_mask |= HSA_CONFIG_UTIL;
        
        status = HSA_MEM_UTIL_Init();
        if (status != HSA_INT_STATUS_OK)
        {
            HSA_CONFIG_UTIL_Term();
            HSA_DIAG_UTIL_Term();
            HSA_ERROR((" HSA_MEM_UTIL_Init failed with status = %d",status));
            break;
        }
        f_hsa_util_init_mask |= HSA_MEM_UTIL;

         status = HSA_InitializeThreadPool();
         if (status != HSA_INT_STATUS_OK)
         {
            HSA_MEM_UTIL_Term();
            HSA_CONFIG_UTIL_Term();
            HSA_DIAG_UTIL_Term();
            HSA_ERROR((" HSA_OS_UTIL_Init failed with status = %d",status));
            break;
         }
        f_hsa_util_init_mask |= HSA_OS_UTIL;

        status = HSA_HTTPSERVER_UTIL_Init();
        if (status != HSA_INT_STATUS_OK)
        {
            HSA_CONFIG_UTIL_Term();
#if 1
            HSA_TermThreadPool();
#else
            HSA_OS_UTIL_Term();
#endif
            HSA_MEM_UTIL_Term();
            HSA_DIAG_UTIL_Term();
            HSA_ERROR((" HSA_HTTPSERVER_UTIL_Init failed with status = %d",status));
            break;
        }
        f_hsa_util_init_mask |= HSA_HTTPSERVER_UTIL;

        /* All utils intialized */
        f_hsa_util_init_mask = HSA_ALL_UTILS;
    }while(0);

    if (status != HSA_INT_STATUS_OK)
    {
        f_hsa_util_init_mask = 0;
    }

    HSA_EXIT(status);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : TerminateUtil
 *  Description   : Terminates the util layer of HSA
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
static HSA_INT_STATUS TerminateUtil (void)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    
    HSA_DECLARE_FUNCTION("TerminateUtil");
    HSA_ENTRY();
    do
    {
        status = HSA_HTTPSERVER_UTIL_Term();
        
        if(status != HSA_INT_STATUS_OK)
        {
            HSA_ERROR((" HSA_HTTPSERVER_UTIL_Term failed with status = %d",status));
            break;
        }

        status = HSA_TermThreadPool();
        if(status != HSA_INT_STATUS_OK)
        {
            HSA_ERROR((" HSA_OS_UTIL_Term failed with status = %d",status));
            break;
        }

        status = HSA_MEM_UTIL_Term();
        
        if(status != HSA_INT_STATUS_OK)
        {
            HSA_ERROR((" HSA_MEM_UTIL_Term failed with status = %d",status));
            break;
        }

        status = HSA_CONFIG_UTIL_Term();
            
        if(status != HSA_INT_STATUS_OK)
        {
            HSA_ERROR((" HSA_CONFIG_UTIL_Term failed with status = %d",status));
            break;
        }

        HSA_DIAG_UTIL_Term();
        
    }while(0);

    HSA_EXIT(status);
    return status;
}

