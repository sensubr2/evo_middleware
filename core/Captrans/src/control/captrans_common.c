/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
 * CAPTRANS Common functions
 */
#include <stdint.h>
#include <string.h>
#include <nds/xstd.h>

#include "systemitc_api.h"
#include "memman_api.h"
#include "diag_log.h"
#include "diag_config.h"
#include "systemlocator.h"
#include "systemobject.h"
#include "systemconfig.h"
#include "systemutil_handle.h"
#include "systemutil_tbx.h"
#include "systemutil_xml.h"
#include "httpserver_api.h"
#include "captrans_private_common.h"
#include "captrans_itc.h"
#include "captrans_common.h"
#include "captrans_utils.h"
#include "captrans_config.h"
#include "captrans_input.h"


MEMMAN_API_MemoryPoolHandle  *p_captrans_mem_pool_handle;

static bool f_modules_initialised = false;

/*===========================================================================*/
/* Diag stuff */
uint32_t CAPTRANS_LogID;
uint32_t CAPTRANS_INPUT_LogID;
uint32_t CAPTRANS_OUTPUT_LogID;

#define TRACE_ALL ( (uint32_t)DIAG_CMN_TRACE_FATAL | \
                    (uint32_t)DIAG_CMN_TRACE_ERROR | \
                    (uint32_t)DIAG_CMN_TRACE_WARN  | \
                    (uint32_t)DIAG_CMN_TRACE_INFO  | \
                    (uint32_t)DIAG_CMN_TRACE_MILESTONE | \
                    (uint32_t)DIAG_CMN_TRACE_FN_ENTRY  | \
                    (uint32_t)DIAG_CMN_TRACE_FN_EXIT   | \
                    (uint32_t)DIAG_CMN_TRACE_EVENT     | \
                    (uint32_t)DIAG_CMN_TRACE_PARAMS    | \
                    (uint32_t)DIAG_CMN_TRACE_RETURN    )


static SYSTEM_STATUS CAPTRANS_InitDiag(void);
static SYSTEM_STATUS CAPTRANS_InitOther(void);


/*===========================================================================*/
/**
 * @brief Set up diagnostic logging
 *
 * @params[out] logging_id Set to the logging ID for our component
 */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_FAILURE;
    SYSTEM_STATUS l_status = DIAG_LOG_STATUS_SUCCESS;

    l_status |= DIAG_LOG_Init();
    l_status |= DIAG_LOG_RegisterTraceSegment((const char *)CAPTRANS_NAME,
                                          (uint32_t)strlen((const char *)CAPTRANS_NAME),
                                          NULL,
                                          &CAPTRANS_LogID);
    l_status |= DIAG_LOG_SetTraceSettings(CAPTRANS_LogID, TRACE_ALL);

    l_status |= DIAG_LOG_RegisterTraceSegment((const char *)CAPTRANS_INPUT_NAME,
                                          (uint32_t)strlen((const char *)CAPTRANS_INPUT_NAME),
                                          NULL,
                                          &CAPTRANS_INPUT_LogID);
    l_status |= DIAG_LOG_SetTraceSettings(CAPTRANS_INPUT_LogID, TRACE_ALL);

    l_status |= DIAG_LOG_RegisterTraceSegment((const char *)CAPTRANS_OUTPUT_NAME,
                                          (uint32_t)strlen((const char *)CAPTRANS_OUTPUT_NAME),
                                          NULL,
                                          &CAPTRANS_OUTPUT_LogID);
    l_status |= DIAG_LOG_SetTraceSettings(CAPTRANS_OUTPUT_LogID, TRACE_ALL);




    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = DIAG_LOG_STATUS_SUCCESS;
    }

    return status;
}

/*===========================================================================*/
/**  @brief Initialises the remaining CAPTRANS functionality once diag
  *  has been enabled
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
 */
/*===========================================================================*/
static SYSTEM_STATUS CAPTRANS_InitOther(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_InitOther");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);


    /* Initialize memory manager */
    l_status |= MEMMAN_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Couldn't initialise MEMMAN"));
    }

    l_status |= SYSTEMSTRING_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise SYSTEMSTRING"));
    }

    /* Init system locator */
    l_status |= SYSTEMLOCATOR_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise SYSTEMLOCATOR"));
    }

    l_status |= SYSTEMITC_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise SYSTEMITC_API"));
    }

    l_status |= HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise HTTPSERVER"));
    }

    l_status |= SYSTEMOBJECT_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise SYSTEMOBJECT"));
    }

    l_status |= SYSTEMUTIL_TBX_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise SYSTEMUTIL_TBX"));
    }

    l_status |= SYSTEMUTIL_TBX_ALGO_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise SYSTEMUTIL_TBX_ALGO"));
    }

    l_status |= SYSTEMUTIL_XML_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise SYSTEMUTIL_XML"));
    }

    l_status |= SYSTEMCONFIG_Init();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to init SYSTEMCONFIG"));
    }

    l_status |= SYSTEMUTIL_THR_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise SYSTEMUTIL_THR"));
    }

    l_status |= SYSTEMUTIL_HDL_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_Init() failed."));
    }

    l_status |= SYSTEMUTIL_DLIST_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("SYSTEMUTIL_DLIST_Init() failed."));
    }

    l_status |= CAPTRANS_CONFIG_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to read CAPTRANS config file"));
    }

    l_status |= MEMMAN_API_MemoryPoolCreateP(&p_captrans_mem_pool_handle,      /* Mem pool handle */
                                     (char *)CAPTRANS_NAME,                  /* Name - must be unique */
                                     0U,                                     /* Flags - reserved for future use */
                                     NULL,                                   /* Let MemMan decide address */
                                     captrans_pool_size,
                                     MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                     0U);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to create MEMMAN pool"));
    }

    l_status |= CAPTRANS_UTILS_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise CAPTRANS_UTILS"));
    }

    l_status |= CAPTRANS_ITC_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise CAPTRANS_ITC"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return (status);
}


/*===========================================================================*/
/**  @brief Initialises the CAPTRANS functionality
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @post The CAPTRANS component will have been initialised.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    /* Initialise logging */
    if (CAPTRANS_InitDiag() != DIAG_LOG_STATUS_SUCCESS)
    {
        /* We're in trouble, and can't even tell anyone about it... bah! */
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_InitOther();
    }

    return status;
}

/*===========================================================================*/
/**  @brief Initialises the CAPTRANS mudules functionality
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_InitModules(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_InitModules");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    f_modules_initialised = true;

    l_status |= CAPTRANS_CONTROL_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to initialise CAPTRANS_CONTROL"));
    }

    l_status |= CAPTRANS_INPUT_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to initialise CAPTRANS_INPUT"));
    }

    l_status |= CAPTRANS_HTTP_Init(CAPTRANS_CONTROL_ConnectionRequest, CAPTRANS_CONTROL_ConnectionClosed);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to initialise CAPTRANS_HTTP"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return (status);
}




/*===========================================================================*/
/**  @brief Terminates the CAPTRANS functionality.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  *
  *  @post The CAPTRANS component will have been terminated.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    uint32_t poolsize;
    uint32_t poolfree;

    DIAG_DECLARE_FUNCTION("CAPTRANS_Term");

    if(f_modules_initialised)
    {
        l_status |= CAPTRANS_HTTP_Term();
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to terminate CAPTRANS_HTTP"));
        }

        l_status |= CAPTRANS_INPUT_Term();
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to terminate CAPTRANS_INPUT"));
        }

        l_status |= CAPTRANS_CONTROL_Term();
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to terminate CAPTRANS_CONTROL"));
        }
        f_modules_initialised = false;
    }

    l_status |= CAPTRANS_UTILS_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to terminate CAPTRANS_UTILS"));
    }

    l_status |= CAPTRANS_ITC_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to kill CAPTRANS threads"));
    }

    l_status |= SYSTEMUTIL_DLIST_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("SYSTEMUTIL_DLIST_Term() failed."));
    }

    l_status |= SYSTEMUTIL_HDL_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_Term() failed."));
    }

    l_status |= SYSTEMUTIL_XML_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to terminate SYSTEMUTIL_XML"));
    }

    l_status |= SYSTEMUTIL_TBX_ALGO_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate SYSTEMUTIL_TBX_ALGO"));
    }

    l_status |= SYSTEMUTIL_TBX_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate SYSTEMUTIL_TBX"));
    }

    l_status |= HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to terminate HTTPSERVER"));
    }

    l_status |= SYSTEMOBJECT_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_FATAL(CAPTRANS_LogID, ("Failed to terminate SYSTEMOBJECT"));
    }

    l_status |= SYSTEMLOCATOR_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate SYSTEMLOCATOR"));
    }

    l_status |= SYSTEMSTRING_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate SYSTEMSTRING"));
    }

    l_status |= SYSTEMITC_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate SYSTEMITC_API"));
    }

    l_status |= SYSTEMCONFIG_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate SYSTEMCONFIG"));
    }

    l_status |= SYSTEMUTIL_THR_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate SYSTEMUTIL_THR"));
    }

    /* Destroy memory pool */
    poolsize = MEMMAN_API_GetMemorySizeP(p_captrans_mem_pool_handle, MEMMAN_API_MemInfoPoolTotalSize);
    poolfree = MEMMAN_API_GetMemorySizeP(p_captrans_mem_pool_handle, MEMMAN_API_MemInfoPoolFreeSize);
    if (poolfree != poolsize)
    {
        status = CAPTRANS_STATUS_NOT_OK;
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to successfully empty memory pool (free:%u poolsize:%u)", poolfree, poolsize));
    }

    l_status |= MEMMAN_API_MemoryPoolDestroyP(p_captrans_mem_pool_handle);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to destroy memory pool"));
    }

    l_status |= MEMMAN_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to terminate MEMMAN"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    l_status |= DIAG_LOG_UnregisterTraceSegment(CAPTRANS_LogID);
    l_status |= DIAG_LOG_UnregisterTraceSegment(CAPTRANS_INPUT_LogID);
    l_status |= DIAG_LOG_UnregisterTraceSegment(CAPTRANS_OUTPUT_LogID);
    l_status |= DIAG_LOG_Term();

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    return status;
}


