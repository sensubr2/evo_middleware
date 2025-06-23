/******************************************************************************
*           Copyright (c) 2016       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco.                          *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for system context util Module     *
*  File Name           :  appe_sysutil.c                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with MGW server discovery         *
*                         and getting the services of it.                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/

#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "api_cmm.h"
/* CMC */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

/* AppEngine Specific */
#include "appbase.h"
#include "appevent.h"
#include "appe_sysutil.h"

/*For Logger*/
#include "appenglog.h"

/* Macro Definitions */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPESYSUTIL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*Static defines*/
static void *AllocateMemory(uint32_t size_to_allocate);
static SYSTEM_STATUS FreeMemory(void *alloc_ptr);

static SYSTEMUTIL_CTX_Context f_appe_sysutil_context = NULL;

/*******************************************************************************
 *  Function Name : CreateSysUtilContext
 *  Description   : Creates the SystemUtil Context for NAVCLIENT
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
SYSTEM_STATUS APPENGINE_CreateSysUtilContext(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    static UBYTE is_initialised = FALSE;

    if (FALSE == is_initialised)
    {
        /*Create the event queue for NAVCLIENT*/
        if (SYSTEMUTIL_STATUS_OK == (status = SYSTEMUTIL_CTX_ContextCreate(
                                                &f_appe_sysutil_context,
                                                AllocateMemory,
                                                FreeMemory,
                                                NULL,
                                                NULL)))
        {
            is_initialised = TRUE;
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : DestroySysUtilContext
 *  Description   :
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void APPENGINE_DestroySysUtilContext(void)
{
    /*Create the event queue for NAVCLIENT*/
    if (NULL != f_appe_sysutil_context)
    {
        SYSTEMUTIL_CTX_ContextDestroy(f_appe_sysutil_context);
    }
}

SYSTEMUTIL_CTX_Context APPENGINE_GetSysUtilContext(void)
{
    return f_appe_sysutil_context;
}

/******************************************************************************
 *  Function Name : AllocateMemory
 *
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static void *AllocateMemory(uint32_t size_to_allocate)
{
    void *alloc_ptr = NULL;

    alloc_ptr = APIMalloc(size_to_allocate);

    return alloc_ptr;
}

/******************************************************************************
 *  Function Name : FreeMemory
 *
 *  \brief        : Free memory pool
 *
 *  \param[in]    : alloc_ptr
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 ****************************************************************************/
static SYSTEM_STATUS FreeMemory(void *alloc_ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    if (NULL != alloc_ptr)
    {
        APIFree(alloc_ptr);
        status = SYSTEM_STATUS_OK;
    }

    return (status);
}
