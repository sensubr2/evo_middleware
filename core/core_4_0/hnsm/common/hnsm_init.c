/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* System includes */
#include <string.h>
#include <stdlib.h>
#include <time.h>

/*xtv include include */
#include "xtvtypes.h"

/* Core Includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"

#include "stdint.h"
#include "ssm_upnp.h" /*for hnsm_client.h*/
#include "ssm_upnp_client.h"
#include "systemutil_xml.h"
#include "apitype.h"
#include "parambagtypes.h"
#include "parambagapi.h"



#include "navitypes.h"
#include "naviapi.h"

/* cmcf component include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemutil_xml.h"

/* Hnsm includes */
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_init.h"
#include "hnsm_log.h"
#include "hnsm_mem.h"
#include "hnsm_xml.h"
/*
*  ! static  variable.
*/
static BOOLEAN f_hnsm_init_flag = FALSE;

static HNSM_OPERATION_STATE f_hnsm_state = HNSM_STATE_INVALID;

/*
*  ! static function declarations.
*/
static HNSM_INT_STATUS HNSM_InitializeRequiredLibrary(void);
static HNSM_INT_STATUS HNSM_TerminateRequiredLibrary(void);
static void HNSM_UpdateOperationState(_HNSM_IN_ HNSM_OPERATION_STATE new_state);

/****************************************************************************
*
*  Function Name:  HNSM_Init
*  Description   :    initialise HNSM module which internally initialises HNSM server and/or HNSM client.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS HNSM_Init(void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_Init");
    HNSM_LOG_FN_ENTRY() ;

    do{
        if (TRUE == f_hnsm_init_flag)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM module already initialized"));
            break;
        }

        if(HNSM_INT_STATUS_OK != HNSM_InitializeRequiredLibrary())
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_InitializeRequiredLibrary failed"));
            break;
        }

    #ifdef ENABLE_MEDIA_GATEWAY
        status = HNSMS_Init();
    #endif

    #ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        status = HNSMC_Init();
    #endif

        if (HNSM_INT_STATUS_OK != status)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMS_Init/HNSMC_Init  failed"));
            (void)HNSM_TerminateRequiredLibrary();
            break;
        }

        if (HNSM_INT_STATUS_OK != HNSM_TaskInit())
        {
            HNSM_TerminateRequiredLibrary();

        #ifdef ENABLE_MEDIA_GATEWAY
            HNSMS_Term();
        #endif

            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_TaskInit failed"));
            break;
        }

        f_hnsm_init_flag = TRUE;
        status = HNSM_INT_STATUS_OK;

    }while(FALSE);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," HNSM Inlilization  %s", (status == HNSM_INT_STATUS_OK)?"success": "failed"));
    HNSM_LOG_FN_EXIT();
    return (status == HNSM_INT_STATUS_OK) ? OK : ERROR;
}


/*Terminate is not proper , TODO*/
/****************************************************************************
*
*  Function Name:  HNSM_Term
*  Description   : Termination of HNSM related Session,Library
*  Parameters    :
*  Returns       : STATUS
*
*****************************************************************************/
STATUS HNSM_Term(void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_Term");
    HNSM_LOG_FN_ENTRY() ;

    do{

        if (FALSE == f_hnsm_init_flag)
        {
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSM module is not in intialized state"));
            break;
        }

        status = HNSM_TerminateRequiredLibrary();

        #ifdef ENABLE_MEDIA_GATEWAY
        status |= HNSMS_Term();
        #endif

        #ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        //status|= HNSMClint_Term();
        #endif

        if (status == HNSM_INT_STATUS_OK)
        {
            f_hnsm_init_flag = FALSE;
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSM module terminated succesfully"));
        }


    }while(FALSE);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," HNSM termination :: %s",(status == HNSM_INT_STATUS_OK)?"succes": "failed"));
    HNSM_LOG_FN_EXIT();
    return (status == HNSM_INT_STATUS_OK) ? OK : ERROR;

}

/****************************************************************************
*
*  Function Name:  HNSM_Enable
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS HNSM_Enable(_HNSM_IN_ BOOLEAN enable)
{
    HNSM_OPERATION_STATE hnsm_state = HNSM_STATE_INVALID;

    HNSM_DECLARE_FUNCTION("HNSM_EnableServices");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"enable [%d] ", enable));

    hnsm_state = (enable == TRUE) ? HNSM_STATE_RUNNING : HNSM_STATE_STOPPED;
    HNSM_UpdateOperationState(hnsm_state);

    HNSM_LOG_FN_EXIT();
    return  OK ;
}


/****************************************************************************
*
*  Function Name:  HNSM_ControlServices
*  Description   :    start or stop the server.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/

#ifdef ENABLE_MEDIA_GATEWAY

STATUS HNSM_ControlServices(_HNSM_IN_ BOOLEAN enable)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_ControlServices");
    HNSM_LOG_FN_ENTRY();

    if (enable == TRUE)
    {
        status = HNSMS_StartService();
    }
    else
    {
        status = HNSMS_StopService();
    }
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"retrun enable [%d] status [%d] ", enable, status));
    HNSM_LOG_FN_EXIT();
    return (status == HNSM_INT_STATUS_OK) ? OK : ERROR;
}
#endif

/****************************************************************************
*
*  Function Name:  HNSM_IsOperationStateRunning
*  Description   :Checks HNSM State Running
*  Parameters    :
*  Returns       : BOOLEAN
*
*****************************************************************************/
BOOLEAN HNSM_IsOperationStateRunning(void)
{
    BOOLEAN ret_val = FALSE;
    HNSM_DECLARE_FUNCTION("HNSM_IsOperationStateRunning");

    if (HNSM_STATE_RUNNING == f_hnsm_state)
    {
        ret_val = TRUE;
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSM Services are not configured [current state:%d]", f_hnsm_state));
    }
    return ret_val;
}

/****************************************************************************
*
*  Function Name:  HNSM_UpdateOperationState
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSM_UpdateOperationState(_HNSM_IN_ HNSM_OPERATION_STATE new_state)
{
    HNSM_DECLARE_FUNCTION("HNSM_UpdateOperationState");

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Updating HNSM state [From:%d to To:%d]",
                        f_hnsm_state, new_state));

    f_hnsm_state = new_state;
}

/****************************************************************************
*
*  Function Name:  HNSM_InitializeRequiredLibrary
*  Description   :    Start all the dependent module.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static HNSM_INT_STATUS HNSM_InitializeRequiredLibrary(void)
{
    HNSM_INT_STATUS     status          = HNSM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS       sysutil_status  = SYSTEMUTIL_STATUS_FAILED;

	/*For removing PCLint sysutil_status not accessed*/
	sysutil_status = sysutil_status;

    HNSM_DECLARE_FUNCTION("HNSM_InitializeRequiredLibrary");
    HNSM_LOG_FN_ENTRY() ;

   do
    {
        /*Intilize the cmcf system uutil thread module  for task creation */
        if (SYSTEMUTIL_STATUS_OK != (sysutil_status = SYSTEMUTIL_THR_Init()))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_THR_Init failed err_val = 0x%x",sysutil_status));
            break;
        }

        /* Intilize the cmcf alaram module for alaram utilities  */

        if (SYSTEMALARM_STATUS_OK != (sysutil_status = SYSTEMALARM_Init()))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMALARM_Init failed err_val = 0x%x", sysutil_status));
            SYSTEMUTIL_THR_Term();
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != (sysutil_status = SYSTEMUTIL_XML_Init()))
        {

            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Init failed err_val = 0x%x", sysutil_status));
            SYSTEMUTIL_THR_Term();
            SYSTEMALARM_Term();
            break;
        }

        /*Intialize the  memeory pool for dynamic allocation for HNSM task */
        if (HNSM_INT_STATUS_OK != (status = HNSM_Mem_Init()))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_Mem_Init failed Error = 0x%x",status));
            SYSTEMUTIL_THR_Term();
            SYSTEMALARM_Term();
            SYSTEMUTIL_XML_Term();
            break;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSM component is sucessful Initialized "));

    }while(FALSE);

    HNSM_LOG_FN_EXIT();

    return status;
}

/****************************************************************************
*
*  Function Name:  HNSM_TerminateRequiredLibrary
*  Description   :    terminate all the dependent module.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/

static HNSM_INT_STATUS HNSM_TerminateRequiredLibrary(void)
{
    HNSM_INT_STATUS     status          = HNSM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS       sysutil_status  = SYSTEMUTIL_STATUS_FAILED;

	/*For removing PCLint sysutil_status not accessed*/
	sysutil_status = sysutil_status;

    HNSM_DECLARE_FUNCTION("HNSM_TerminateRequiredLibrary");
    HNSM_LOG_FN_ENTRY() ;

    do
    {
        if(SYSTEMUTIL_STATUS_OK != (sysutil_status = SYSTEMUTIL_THR_Term()))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_THR_Term failed Error = 0x%x",sysutil_status));
        }

        if(SYSTEMALARM_STATUS_OK != (sysutil_status = SYSTEMALARM_Term()))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_THR_Term failed Error = 0x%x",sysutil_status));
        }
        if(SYSTEMALARM_STATUS_OK != (sysutil_status = SYSTEMUTIL_XML_Term()))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Term failed Error = 0x%x",sysutil_status));
        }

        /*Terminate the  memery pool for dynamic allocation for HNSM task , Exit if initization fails */
        if (HNSM_INT_STATUS_OK != (status = HNSM_Mem_Term()))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_Memory_Term failed Error = 0x%x",status));
        }
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSM component is sucessful terminated "));

    }while(FALSE);

    HNSM_LOG_FN_EXIT();
    return status;
}

