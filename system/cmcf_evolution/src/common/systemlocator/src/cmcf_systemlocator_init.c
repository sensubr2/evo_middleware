/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    * Project Name  :   Darwin
    * Module Name   :   SYSTEMLOCATOR
    * Filename      :   systemlocator_init.c
    * Author        :   Y Pasquali
    * Creation Date :   May 2006
    * Description   :   This file contains the initrialisation function
                        that must be called before SYSTEMLOCATOR is run

    Change History

    Date        Author      Description
    03-05-06    Y.Pasquali  Creation

*************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include "diag_log.h"
#include "memman_api.h"
#include "memman.h"
#include "systemutil_handle.h"
#include "systemutil_thread.h"
#include "systemlocator.h"
#include "systemlocator_internal.h"
#include <systemlocator_uri.h>
#include "systemconfig.h"
#include "systemlocator_version.h"

/******************************************************************************/
/***************************** POOL DEFINES ***********************************/
/******************************************************************************/

/** @brief Defines the configuration filename */
#define SYSTEMLOCATOR_CONFIG_FILENAME                       "systemlocator.cfg"

/** @brief Defines the memory pool prefix namein the config file */
#define SYSTEMLOCATOR_MEMORY_POOL_PREFIX                    "SYSTEMLOCATOR"

/**
 * TODO: This is a temporary solution to make systemlocator pool size project configurable.
 * In the permanent fix, pool size will be read from configuration file.
 */
#if defined(SYSTEMLOCATOR_MAX_POOL_SIZE)
#define SYSTEMUTIL_THR_CreateMemoryPool(_a, _b, _c, _d)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(_a, "systemlocator", NULL, SYSTEMLOCATOR_MAX_POOL_SIZE)
#else
/** @brief Defines the create memory pool of fixed size */
#define SYSTEMUTIL_THR_CreateMemoryPool(_a, _b, _c, _d)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(_a, "systemlocator", NULL, 8192)
#endif

/** @brief Defines when NO clients are registered */
#define SYSTEMLOCATOR_NO_CLIENTS_REGISTERED  1U


/******************************************************************************/
/******************************************************************************/
/******************************************************************************/



/** @brief number of clients registered */
static uint32_t f_SYSTEMLOCATOR_ClientCount = 0U;

static void *SYSTEMLOCATOR_SystemUtil_AllocStaticP(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(SYSTEMLOCATOR_memoryPool, size);
}


static SYSTEM_STATUS SYSTEMLOCATOR_SystemUtil_FreeStaticP(void *ptr)
{

    return MEMMAN_API_FreeStaticP(SYSTEMLOCATOR_memoryPool, ptr);
}


static int SYSTEMLOCATOR_SystemUtil_PrintMsg(char *msg)
{
        DIAG_DECLARE_FUNCTION("myPrintMsg");
        DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);

        SYSTEMLOCATOR_ARG_COULD_BE_CONST(msg);

        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("%s", msg));

        DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, (""));

        return 0;
}

static int SYSTEMLOCATOR_SystemUtil_PrintError(char *msg)
{
        DIAG_DECLARE_FUNCTION("myPrintError");
        DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);

        SYSTEMLOCATOR_ARG_COULD_BE_CONST(msg);

        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("%s", msg));

        DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, (""));

        return 0;
}




/*****************************************************************************/
/*                                  COMMON FUNCTIONS                         */
/*****************************************************************************/

/**
 Initialises the system locator. This must be called before any of the
 other systemlocator interfaces are used.

 This is a BLOCKING method.

 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_Init(void)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;
    extern SYSTEMUTIL_HDL_ClientID_t   g_SYSTEMLOCATOR_client_id;
    extern SYSTEMUTIL_CTX_Context      g_SYSTEMLOCATOR_ctxContext;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_Init");

    /* ULive01131650 */
    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    if (SYSTEMLOCATOR_initialised == false)
    {

        if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
        {
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else
        {
            status = DIAG_LOG_RegisterTraceSegment("SYSL", (uint32_t)strlen((const char *)"SYSL"), NULL, &SYSTEMLOCATOR_diagSegId);

            if((status == DIAG_LOG_STATUS_AEXIST_FAILURE) ||
                (status == DIAG_LOG_STATUS_VERSION_FAILURE) ||
                (status == DIAG_LOG_STATUS_ADONE_FAILURE) ||
                (status == DIAG_LOG_STATUS_SUCCESS))
            {
                if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
                {
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }
                else if (SYSTEMUTIL_THR_Init()!= SYSTEMUTIL_STATUS_OK)
                {
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }
                else
                {
                    SYSTEM_STATUS sysutil_status;
                    sysutil_status = SYSTEMUTIL_THR_CreateMemoryPool(&SYSTEMLOCATOR_memoryPool, /* handle */
                                                                 SYSTEMLOCATOR_CONFIG_FILENAME, /* name of cfg file */
                                                                 SYSTEMLOCATOR_MEMORY_POOL_PREFIX,   /* pool frefix */
                                                                 true);                       /* append process */
                    if (sysutil_status != MEMMAN_API_STATUS_OK)
                    {    
                        status = SYSTEMLOCATOR_STATUS_FAILED;
                    }
                    /* Initialise the common encode / decode memory */
                    else if( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_initUriMem() )
                    {
                        status = SYSTEMLOCATOR_STATUS_FAILED;
                    }
                    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&g_SYSTEMLOCATOR_ctxContext,
                              SYSTEMLOCATOR_SystemUtil_AllocStaticP,
                              SYSTEMLOCATOR_SystemUtil_FreeStaticP,
                              SYSTEMLOCATOR_SystemUtil_PrintMsg,
                              SYSTEMLOCATOR_SystemUtil_PrintError))
                    {
                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed to create CTX context!"));
                        status = SYSTEMLOCATOR_STATUS_FAILED;
                    }
                    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Init())
                    {
                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed to initialise SYSTEMUTIL_HDL API!"));
                        status = SYSTEMLOCATOR_STATUS_FAILED;
                    }
                    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_CreateClient(&g_SYSTEMLOCATOR_client_id,g_SYSTEMLOCATOR_ctxContext))
                    {
                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed to create SYSTEMUTIL_HDL_Client!"));
                        status = SYSTEMLOCATOR_STATUS_FAILED;
                    }
                    else
                    {
                        SYSTEMLOCATOR_initialised = true;
                        status = SYSTEMLOCATOR_STATUS_OK;

                        /* Increment the number of clients calling init() */
                        f_SYSTEMLOCATOR_ClientCount++;
                    }
                }
            }
            else
            {
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
        }
    }
    else
    {
        /* Increment the number of clients calling init() */
        f_SYSTEMLOCATOR_ClientCount++;
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();
    return status;
}

/**
 Terminates the system locator.

 This is a NON-BLOCKING method.

 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_Term(void)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_Term");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId, ("Destroying SystemLocator Pool"));

    /* ULive01131650 */
    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* If there are currently many clients, then the pool should NOT be destroyed */
    if(f_SYSTEMLOCATOR_ClientCount > SYSTEMLOCATOR_NO_CLIENTS_REGISTERED)
    {
        f_SYSTEMLOCATOR_ClientCount--;
    }
    else if ( SYSTEMLOCATOR_initialised ==  true )
    {
        /* Destroy SYSTEMUTIL resources */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_DestroyClient(g_SYSTEMLOCATOR_client_id))
        {
            DIAG_LOG_WARN(SYSTEMLOCATOR_diagSegId, ("Failed to destroy SYSTEMUTIL_HDL client"));
        }
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Term())
        {
            DIAG_LOG_WARN(SYSTEMLOCATOR_diagSegId, ("Failed to terminate SYSTEMUTIL_HDL"));
        }
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextDestroy(g_SYSTEMLOCATOR_ctxContext))
        {
            DIAG_LOG_WARN(SYSTEMLOCATOR_diagSegId, ("Failed to destroy SYSTEMUTIL context"));
        }
        /*Remove blocks within pool */
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_termUriMem())
        {
            DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId, ("UriMem Term Failed"));
        }

        /* Destroy the pool */
        if(MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolDestroyP(SYSTEMLOCATOR_memoryPool))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("MemoryPoolDestroP failed"));
            status =  SYSTEMLOCATOR_STATUS_FAILED;
        }
        else
        {
            f_SYSTEMLOCATOR_ClientCount--;
            SYSTEMLOCATOR_initialised = false;

            (void)DIAG_LOG_UnregisterTraceSegment(SYSTEMLOCATOR_diagSegId);
            (void)DIAG_LOG_Term();
        }
    }    
    else
    {
       status = SYSTEMLOCATOR_STATUS_FAILED;
    }

    /* ULive01131650 */
    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();
    return status;
}



#ifdef __cplusplus
}
#endif
