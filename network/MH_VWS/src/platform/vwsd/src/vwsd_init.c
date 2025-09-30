/*****************************************************************************
*  Copyright (c) 2015  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Evolution
*  Task/Module Name     	: VSOAPI Device
*  File Name                : vwsd_init.c
*  Author                   : Senthil Nathan D
*  Originated               : 02/04/2015
*
*  Description              : Calls related to service start / stop and service actions
*
******************************************************************************/
#include "system_common.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include <string.h>
#include "vwsd_init.h"
#include "vwsd_task.h"
#include "vwsd_common.h"
#include "vwsd_service.h"
#include "ssm_upnp.h"



#define VWSD_VERSION_STRING    "1.0.0"

DIAG_LOG_uiSegmentId_t g_vwsd_api_diag_segment_id;


/* Variable to store the current run level of VWSD */
static VWSD_RUN_LEVEL g_vwsd_run_level = VWSD_RUN_LEVEL_START;
SYSTEMUTIL_THR_Mutex_t g_VWSD_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
static bool b_VWSDevice_Init = false;
char * VWSD_GetVersion ( void );


/******************************************************************************
 *  Function Name : VWSD_API_Init
 *****************************************************************************/
 /*!
 *  \brief        : create task and queues and all other necessary support
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_API_Init(void){
    SYSTEM_STATUS ret_status = VWSD_API_STATUS_NOT_OK;
    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_API_Init"));

    if (g_vwsd_run_level == VWSD_RUN_LEVEL_INITIALISE)
    {
                        /* Create VWSD task */
        if (SSM_STATUS_OK != SSM_UPNP_Init())
        {
            /*cleanup inited CMC components*/
            ret_status = VWSD_CMC_Terminate();
            /*Error status should be returned as NOT_OK, and we are already having failure. SO whether CMC_Terminate
             succeeded or failed does not matter*/
            ret_status = VWSD_API_STATUS_NOT_OK;
            VWSD_DIAG_LOG_ERROR(("SSM Init has failed, so no point starting VWSD"));

        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(&g_VWSD_mutex,NULL,NULL))
        {
            VWSD_DIAG_LOG_ERROR(("Unable to init Mutex to protect VWSD Init. Shutdown SSM_UPNP since we called init for it"));
            ret_status = SSM_UPNP_Term();
            VWSD_DIAG_LOG_ERROR(("Unable to init Mutex to protect VWSD Init. Shutdown VWSD_CMC since we called init for it"));
            /*cleanup inited CMC components*/
            ret_status = VWSD_CMC_Terminate();
            /*Set return status to NOT_OK since we have to return error as this is error case*/
            ret_status = VWSD_API_STATUS_NOT_OK;
        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&g_VWSD_mutex))
        {
            VWSD_DIAG_LOG_ERROR(("Unable to lock Mutex to protect VWSD Init. Shutdown SSM_UPNP since we called init for it"));
            ret_status = SSM_UPNP_Term();
            VWSD_DIAG_LOG_ERROR(("Unable to lock Mutex to protect VWSD Init. Shutdown VWSD_CMC since we called init for it"));
            /*cleanup inited CMC components*/
            ret_status = VWSD_CMC_Terminate();
            /*Set return status to NOT_OK since we have to return error as this is error case*/
            ret_status = VWSD_API_STATUS_NOT_OK;
        }
        else
        {
            if (!b_VWSDevice_Init)
            {
                ret_status = VWSD_Task_Create();
                if (VWSD_TASK_STATUS_OK != ret_status)
                {
                    VWSD_DIAG_LOG_FATAL(("Failed to register create task. Shutdown SSM_UPNP since we called init for it"));
                    ret_status = SSM_UPNP_Term();
                    VWSD_DIAG_LOG_ERROR(("Failed to register create task Shutdown VWSD_CMC since we called init for it"));
                    /*cleanup inited CMC components*/
                    ret_status = VWSD_CMC_Terminate();
                    ret_status = VWSD_API_STATUS_NOT_OK;
                }
                else
                {
                    VWSD_DIAG_LOG_INFO(("VWSD_API_Init succeeded"));
                    b_VWSDevice_Init = true;
                    ret_status = VWSD_API_STATUS_OK;
                }
            }
            else
            {
                VWSD_DIAG_LOG_INFO(("VWSD already initialized"));
                ret_status = VWSD_API_STATUS_OK;
            }

            if (SYSTEMUTIL_THR_MutexUnlock(&g_VWSD_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                ret_status = VWSD_API_STATUS_NOT_OK;
                VWSD_DIAG_LOG_ERROR(("Failed to unlock VWSD  mutex"));
            }
        }
    }
    else
    {
        VWSD_DIAG_LOG_ERROR(("RUN level must be atleast initialized before this is called so that CMCF are all initialized"));
    }
    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
 *  Function Name : VWSD_API_CreateService
 *****************************************************************************/
 /*!
 *  \brief        : Called to create RemoteUIService itself.
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_API_CreateService(void){
    SYSTEM_STATUS ret_status = VWSD_API_STATUS_OK;
    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_API_CreateService"));
    /* This is to inform VWSD to start service. No payload required*/
    if (VWSD_RUN_LEVEL_PREPARE== g_vwsd_run_level ||
                VWSD_RUN_LEVEL_ACTIVE== g_vwsd_run_level ||
                VWSD_RUN_LEVEL_PVR == g_vwsd_run_level ||
                VWSD_RUN_LEVEL_STANDBY== g_vwsd_run_level)
    {
        if(VWSD_TASK_STATUS_OK != VWSD_API_PostEventToVWSD (
                        (uint32_t)VWSD_EV_CREATE_SERVICE,
                        NULL,
                        0))
        {
            VWSD_DIAG_LOG_ERROR(("Failed to post to queue"));
            ret_status = VWSD_API_STATUS_NOT_OK;
        }
    }
    else
    {
        VWSD_DIAG_LOG_ERROR(("Invalid run level for VWSD_API_CreateService"));
    }
    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
 *  Function Name : VWSD_API_TERM
 *****************************************************************************/
 /*!
 *  \brief        : tear down everything set up during init
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_API_Term(void){
	VWSD_STATUS ret_status = VWSD_API_STATUS_NOT_IMPLEMENTED;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_API_Term"));

	/*TODO*/
   
    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}


/******************************************************************************
 *  Function Name : VWSD_API_DestroyService
 *****************************************************************************/
 /*!
 *  \brief        : Called to Destroy VWS device service itself
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_API_DestroyService(void){
	VWSD_STATUS ret_status = VWSD_API_STATUS_NOT_IMPLEMENTED;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_API_DestroyService"));

	/*TODO*/

    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
 *  Function Name : VWSD_API_RunLevelRequest
 *****************************************************************************/
 /*!
 *  \brief        : run level set during init and action based on run level. Needed to be CMC
 *
 *  \param[in]    : new_run_level
 *  \param[in]    : component handle
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK/INVALID_STATE.
 *
 *****************************************************************************/

SYSTEM_STATUS VWSD_API_RunLevelRequest (VWSD_RUN_LEVEL new_run_level, uint32_t component_handle)
{
    SYSTEM_STATUS ret_status = VWSD_API_STATUS_OK;
    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_API_RunLevelRequest"));

    /* To Avoid PC Lint Warning */
    component_handle = component_handle;
    /* Take action based on new run level */
    switch (new_run_level)
    {
        case VWSD_RUN_LEVEL_START:
            g_vwsd_run_level = new_run_level;
            VWSD_DIAG_LOG_INFO(("VWSD_RUN_LEVEL_START done"));
            break;
        case VWSD_RUN_LEVEL_INITIALISE:
            if (VWSD_RUN_LEVEL_SHUTDOWN == g_vwsd_run_level ||
                VWSD_RUN_LEVEL_STANDBY  == g_vwsd_run_level ||
                VWSD_RUN_LEVEL_START    == g_vwsd_run_level )
            {

                if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
                {
                    VWSD_DIAG_LOG_ERROR(("Middleware Diag initialize  failed"));
                    ret_status = VWSD_API_STATUS_NOT_OK;
                }
                else if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                                        (const char*)VWSD_COMP_NAME,
                                                        (uint32_t)strlen((const char*)VWSD_COMP_NAME),
                                                        NULL,
                                                        &g_vwsd_api_diag_segment_id ))
                {
                    VWSD_DIAG_LOG_ERROR(("Middleware Diag Registration failed"));
                    ret_status = VWSD_API_STATUS_NOT_OK;
                }
                else if (VWSD_TASK_STATUS_OK != (ret_status = VWSD_CMC_Initialize()))
                {
                    VWSD_DIAG_LOG_ERROR(("CMCF components init failed!!"));
                    ret_status = VWSD_API_STATUS_NOT_OK;
                }
                else
                {

                    g_vwsd_run_level = new_run_level;
                    VWSD_DIAG_LOG_INFO(("VWSD_RUN_LEVEL_INITIALISE done"));
                    ret_status = VWSD_API_STATUS_OK;
                }
            }
            else
            {
                ret_status = VWSD_API_STATUS_INVALID_STATE;
                VWSD_DIAG_LOG_ERROR(("Invalid run level. present runlevel: %d",g_vwsd_run_level));
            }
            break;

        case VWSD_RUN_LEVEL_PREPARE:
            /* This run level will create the required resources for MHC
                             like semaphores, queues and task. */

            if (VWSD_RUN_LEVEL_INITIALISE == g_vwsd_run_level )
            {
                if (VWSD_API_STATUS_OK != VWSD_API_Init())
                {
                    /*Note: Releasing all resources of CMC/ SSM_UPNP in case of failure done inside VWSD_API_Init*/
                    ret_status = VWSD_API_STATUS_NOT_OK;
                    VWSD_DIAG_LOG_ERROR(("VWSD_Task_Create() request failed"));
                }
                else
                {
                    /* Update globals */
                    g_vwsd_run_level = new_run_level;
                    VWSD_DIAG_LOG_INFO(("VWSD_RUN_LEVEL_PREPARE done"));

                    /* Update the status */
                    ret_status = VWSD_API_STATUS_OK;
                }
            }
            else
            {
                ret_status = VWSD_API_STATUS_INVALID_STATE;
                VWSD_DIAG_LOG_ERROR(("Invalid run level. present runlevel: %d",g_vwsd_run_level));
            }
            break;

        case VWSD_RUN_LEVEL_ACTIVE:
            /* In this run level, init VNC and start the service. */

            if (VWSD_RUN_LEVEL_PREPARE == g_vwsd_run_level )
            {

				 if (VWSD_API_STATUS_OK != (ret_status = VWSD_API_CreateService()))
                {
                    VWSD_DIAG_LOG_FATAL(("Failed to start remote ui service"));
				    ret_status = VWSD_API_STATUS_NOT_OK;
                }
                else
                {
                    /* Update globals */
                    g_vwsd_run_level = new_run_level;
                    VWSD_DIAG_LOG_INFO(("VWSD_RUN_LEVEL_ACTIVE done"));

                    /* Update the status */
                    ret_status = VWSD_API_STATUS_OK;
                }
            }
            else
            {
                ret_status = VWSD_API_STATUS_INVALID_STATE;
                VWSD_DIAG_LOG_ERROR(("Invalid run level. present runlevel: %d", g_vwsd_run_level));
            }
            break;

        case VWSD_RUN_LEVEL_PVR:
        case VWSD_RUN_LEVEL_STANDBY:
        case VWSD_RUN_LEVEL_SHUTDOWN:
        case VWSD_RUN_LEVEL_END:
            break;
        default:
            ret_status = VWSD_API_STATUS_INVALID_STATE;
            VWSD_DIAG_LOG_ERROR(("Invalid run level. Current : %d New: %d",
                                g_vwsd_run_level, new_run_level));
            break;
    }


    VWSD_DIAG_LOG_FN_EXIT(ret_status);

    return ret_status;
}

/*******************************************************************************
*  Function Name   : VWSD_GetVersionString
*  Description     : Returns the MHC version.
*
*  Parameters      : pVersionString
*
*  Returns         : VWSD_API_STATUS_OK
*
******************************************************************************/
SYSTEM_STATUS VWSD_GetVersionString ( char *pVersionString )
{
    SYSTEM_STATUS ret_status = VWSD_API_STATUS_OK;
    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_GetVersionString"));

    pVersionString = (char *)VWSD_GetVersion();
    if (pVersionString == NULL)
    {
        VWSD_DIAG_LOG_ERROR(("Unable to get version"));
        ret_status = VWSD_API_STATUS_NOT_OK;
    }
    VWSD_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}


/*******************************************************************************
*  Function Name   : VWSD_GetVersion
*  Description     : Returns the VWSD version.
*
*  Parameters      : None
*
*  Returns         : Version string.
*
******************************************************************************/
char * VWSD_GetVersion ( void )
{
    return (VWSD_VERSION_STRING);
}




/******************************************************************************
 *  Function Name : VWSD_API_StartService
 *****************************************************************************/
 /*!CQ 1257882
 *  \brief        : Called to Start the RemoteUIService
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSD_API_StartService(void)
{
    SYSTEM_STATUS status = VWSD_API_STATUS_OK;

    VWSD_DIAG_LOG_FN_ENTRY("VWSD_API_StartService");

    /* CQ 1296894 */
    if (VWSD_TASK_STATUS_OK != VWSD_API_PostEventToVWSD ((uint32_t)VWSD_EV_START_SERVICE,
                                                       NULL,
                                                       0))
    {
        VWSD_DIAG_LOG_ERROR(("VWSD_API_PostEventToVWSD failed for VWSD_EV_START_PROTOCOL!!!"));

        status = VWSD_API_STATUS_NOT_OK;
    }

    VWSD_DIAG_LOG_FN_EXIT(status);

    return status;
}

/******************************************************************************
 *  Function Name : VWSD_API_StopService
 *****************************************************************************/
 /*! CQ 1257882
 *  \brief        : Called to stop the RemoteUIService.
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_API_STATUS_OK/ VWSD_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSD_API_StopService(void)
{
    SYSTEM_STATUS status = VWSD_API_STATUS_OK;

    VWSD_DIAG_LOG_FN_ENTRY("VWSD_API_StopService");

    /* CQ 1296894 */
    if (VWSD_TASK_STATUS_OK != VWSD_API_PostEventToVWSD ((uint32_t)VWSD_EV_STOP_SERVICE,
                                                       NULL,
                                                       0))
    {
        VWSD_DIAG_LOG_ERROR(("VWSD_API_PostEventToVWSD failed for VWSD_EV_START_PROTOCOL!!!"));

        status = VWSD_API_STATUS_NOT_OK;
    }

    VWSD_DIAG_LOG_FN_EXIT(status);

    return status;
}

