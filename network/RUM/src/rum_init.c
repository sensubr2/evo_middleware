/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Evolution
*  Task/Module Name     : Remote Ui Manager
*  File Name                : rum_init.c
*  Author                       : Sujit P
*  Originated               : 16/09/2011
*
*  Description              : Calls related to service start / stop and service actions
*
*                         21/12/2011 - Rework after review
******************************************************************************/

#include <string.h>
#include "rum_init.h"
#include "rum_task.h"
#include "rum_protocol.h"
#include "rum_config.h"
#include "rum_fifo.h"
#include "rum_service.h"
#include "ssm_upnp.h"

/* Variable to store the current run level of RUM */
static RUM_RUN_LEVEL g_rum_run_level = RUM_RUN_LEVEL_START;
SYSTEMUTIL_THR_Mutex_t g_RUM_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
DIAG_LOG_uiSegmentId_t g_rum_api_diag_segment_id;
static bool b_Rum_Init = false;

static SYSTEM_STATUS RUM_ConfigureKeyInputDevice(void);
static SYSTEM_STATUS RUM_CloseKeyInputDevice(void);

extern char * RUM_GetVersion(void);
/******************************************************************************
 *  Function Name : RUM_API_Init
 *****************************************************************************/
 /*!
 *  \brief        : create task and queues and all other necessary support
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_Init(void){
    SYSTEM_STATUS ret_status = RUM_API_STATUS_NOT_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_API_Init"));

    if (g_rum_run_level == RUM_RUN_LEVEL_INITIALISE)
    {
                        /* Create RUM task */
        if (SSM_STATUS_OK != SSM_UPNP_Init())
        {
            /*cleanup inited CMC components*/
            ret_status = RUM_CMC_Terminate();
            /*Error status should be returned as NOT_OK, and we are already having failure. SO whether CMC_Terminate
             succeeded or failed does not matter*/
            ret_status = RUM_API_STATUS_NOT_OK;
            RUM_DIAG_LOG_ERROR(("SSM Init has failed, so no point starting RUM"));

        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(&g_RUM_mutex,NULL,NULL))
        {
            RUM_DIAG_LOG_ERROR(("Unable to init Mutex to protect RUM Init. Shutdown SSM_UPNP since we called init for it"));
            ret_status = SSM_UPNP_Term();
            RUM_DIAG_LOG_ERROR(("Unable to init Mutex to protect RUM Init. Shutdown RUM_CMC since we called init for it"));
            /*cleanup inited CMC components*/
            ret_status = RUM_CMC_Terminate();
            /*Set return status to NOT_OK since we have to return error as this is error case*/
            ret_status = RUM_API_STATUS_NOT_OK;
        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&g_RUM_mutex))
        {
            RUM_DIAG_LOG_ERROR(("Unable to lock Mutex to protect RUM Init. Shutdown SSM_UPNP since we called init for it"));
            ret_status = SSM_UPNP_Term();
            RUM_DIAG_LOG_ERROR(("Unable to lock Mutex to protect RUM Init. Shutdown RUM_CMC since we called init for it"));
            /*cleanup inited CMC components*/
            ret_status = RUM_CMC_Terminate();
            /*Set return status to NOT_OK since we have to return error as this is error case*/
            ret_status = RUM_API_STATUS_NOT_OK;
        }
        else
        {
            if (!b_Rum_Init)
            {
                ret_status = RUM_Task_Create();
                if (RUM_TASK_STATUS_OK != ret_status)
                {
                    RUM_DIAG_LOG_FATAL(("Failed to register create task. Shutdown SSM_UPNP since we called init for it"));
                    ret_status = SSM_UPNP_Term();
                    RUM_DIAG_LOG_ERROR(("Failed to register create task Shutdown RUM_CMC since we called init for it"));
                    /*cleanup inited CMC components*/
                    ret_status = RUM_CMC_Terminate();
                    ret_status = RUM_API_STATUS_NOT_OK;
                }
                else
                {
                    RUM_DIAG_LOG_INFO(("RUM_API_Init succeeded"));
                    b_Rum_Init = true;
                    ret_status = RUM_API_STATUS_OK;
                }
            }
            else
            {
                RUM_DIAG_LOG_INFO(("RUM already initialized"));
                ret_status = RUM_API_STATUS_OK;
            }

            if (SYSTEMUTIL_THR_MutexUnlock(&g_RUM_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                ret_status = RUM_API_STATUS_NOT_OK;
                RUM_DIAG_LOG_ERROR(("Failed to unlock RUM  mutex"));
            }
        }
    }
    else
    {
        RUM_DIAG_LOG_ERROR(("RUN level must be atleast initialized before this is called so that CMCF are all initialized"));
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_API_CreateService
 *****************************************************************************/
 /*!
 *  \brief        : Called to create RemoteUIService itself.
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_CreateService(void){
    SYSTEM_STATUS ret_status = RUM_API_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_API_CreateService"));
    /* This is to inform RUM to start service. No payload required*/
    if (RUM_RUN_LEVEL_PREPARE== g_rum_run_level ||
                RUM_RUN_LEVEL_ACTIVE== g_rum_run_level ||
                RUM_RUN_LEVEL_PVR == g_rum_run_level ||
                RUM_RUN_LEVEL_STANDBY== g_rum_run_level)
    {
        if(RUM_TASK_STATUS_OK != RUM_API_PostEventToRUM (
                        (uint32_t)RUM_EV_CREATE_SERVICE,
                        NULL,
                        0))
        {
            RUM_DIAG_LOG_ERROR(("Failed to post to queue"));
            ret_status = RUM_API_STATUS_NOT_OK;
        }
    }
    else
    {
        RUM_DIAG_LOG_ERROR(("Invalid run level for RUM_API_CreateService"));
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_API_TERM
 *****************************************************************************/
 /*!
 *  \brief        : tear down everything set up during init
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_Term(void){
    SYSTEM_STATUS ret_status = RUM_API_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_API_Term"));

    if (SYSTEMUTIL_THR_MutexLock(&g_RUM_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if (b_Rum_Init)
        {

            if (RUM_API_STATUS_OK != (ret_status = RUM_API_DestroyService()))
            {
                RUM_DIAG_LOG_ERROR(("Failed to terminate remote ui service"));
                ret_status = RUM_API_STATUS_NOT_OK;
            }
            else if (RUM_TASK_STATUS_OK != RUM_API_PostEventToRUM (
                    (uint32_t)RUM_EV_SHUTDOWN_TASK,
                    NULL,
                    0))
            {
                RUM_DIAG_LOG_ERROR(("Failed to post event RUM_EV_SHUTDOWN_TASK"));
                ret_status = RUM_API_STATUS_NOT_OK;
            }
            else if (RUM_TASK_STATUS_OK != RUM_ThreadJoin())
            {
                ret_status = RUM_API_STATUS_NOT_OK;
                RUM_DIAG_LOG_ERROR(("thread join failed"));
            }
            else if (RUM_TASK_STATUS_OK != RUM_Task_Destroy())
            {
                ret_status = RUM_API_STATUS_NOT_OK;
                RUM_DIAG_LOG_ERROR(("RUM_Task_Destroy failed"));
            }
            else
            {
                RUM_DIAG_LOG_INFO(("RUM_API_Term DONE -- BYE"));
                b_Rum_Init = false; /*Reset for next init call*/
                ret_status = RUM_API_STATUS_OK;
            }
        }
        else
        {
            RUM_DIAG_LOG_INFO(("RUM not initialized"));
            ret_status = RUM_API_STATUS_OK;
        }
        if (SYSTEMUTIL_THR_MutexUnlock(&g_RUM_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            ret_status = RUM_API_STATUS_NOT_OK;
            RUM_DIAG_LOG_ERROR(("Failed to unlock RUM  mutex"));
        }
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}


/******************************************************************************
 *  Function Name : RUM_API_DestroyService
 *****************************************************************************/
 /*!
 *  \brief        : Called to Destroy RemoteUIService itself
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_DestroyService(void){
    SYSTEM_STATUS ret_status = RUM_API_STATUS_OK;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_API_DestroyService"));
    /* This is to inform RUM to start service. No payload required*/
    if (RUM_RUN_LEVEL_ACTIVE== g_rum_run_level ||
                RUM_RUN_LEVEL_PVR == g_rum_run_level ||
                RUM_RUN_LEVEL_STANDBY== g_rum_run_level ||
                RUM_RUN_LEVEL_SHUTDOWN== g_rum_run_level)
    {
        if(RUM_TASK_STATUS_OK != RUM_API_PostEventToRUM (
                        (uint32_t)RUM_EV_DESTROY_SERVICE,
                        NULL,
                        0))
        {
            RUM_DIAG_LOG_ERROR(("Failed to post to queue"));
            ret_status = RUM_API_STATUS_NOT_OK;
        }
    }
    else
    {
        RUM_DIAG_LOG_ERROR(("Invalid run level for RUM_API_DestroyService"));
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_API_RunLevelRequest
 *****************************************************************************/
 /*!
 *  \brief        : run level set during init and action based on run level. Needed to be CMC
 *
 *  \param[in]    : new_run_level
 *  \param[in]    : component handle
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK/INVALID_STATE.
 *
 *****************************************************************************/

SYSTEM_STATUS RUM_API_RunLevelRequest (RUM_RUN_LEVEL new_run_level, uint32_t component_handle)
{
    SYSTEM_STATUS ret_status = RUM_API_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_API_RunLevelRequest"));

    /* To Avoid PC Lint Warning */
    component_handle = component_handle;
    /* Take action based on new run level */
    switch (new_run_level)
    {
        case RUM_RUN_LEVEL_START:
            g_rum_run_level = new_run_level;
            RUM_DIAG_LOG_INFO(("RUM_RUN_LEVEL_START done"));
            break;
        case RUM_RUN_LEVEL_INITIALISE:
            if (RUM_RUN_LEVEL_SHUTDOWN == g_rum_run_level ||
                RUM_RUN_LEVEL_STANDBY  == g_rum_run_level ||
                RUM_RUN_LEVEL_START    == g_rum_run_level )
            {

                if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
                {
                    RUM_DIAG_LOG_ERROR(("Middleware Diag initialize  failed"));
                    ret_status = RUM_API_STATUS_NOT_OK;
                }
                else if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                                        (const char*)RUM_COMP_NAME,
                                                        (uint32_t)strlen((const char*)RUM_COMP_NAME),
                                                        NULL,
                                                        &g_rum_api_diag_segment_id ))
                {
                    RUM_DIAG_LOG_ERROR(("Middleware Diag Registration failed"));
                    ret_status = RUM_API_STATUS_NOT_OK;
                }
                else if (RUM_TASK_STATUS_OK != (ret_status = RUM_CMC_Initialize()))
                {
                    RUM_DIAG_LOG_ERROR(("CMCF components init failed!!"));
                    ret_status = RUM_API_STATUS_NOT_OK;
                }
                else
                {

                    g_rum_run_level = new_run_level;
                    RUM_DIAG_LOG_INFO(("RUM_RUN_LEVEL_INITIALISE done"));
                    ret_status = RUM_API_STATUS_OK;
                }
            }
            else
            {
                ret_status = RUM_API_STATUS_INVALID_STATE;
                RUM_DIAG_LOG_ERROR(("Invalid run level. present runlevel: %d",g_rum_run_level));
            }
            break;

        case RUM_RUN_LEVEL_PREPARE:
            /* This run level will create the required resources for MHC
                             like semaphores, queues and task. */

            if (RUM_RUN_LEVEL_INITIALISE == g_rum_run_level )
            {
                if (RUM_API_STATUS_OK != RUM_API_Init())
                {
                    /*Note: Releasing all resources of CMC/ SSM_UPNP in case of failure done inside RUM_API_Init*/
                    ret_status = RUM_API_STATUS_NOT_OK;
                    RUM_DIAG_LOG_ERROR(("RUM_Task_Create() request failed"));
                }
                else
                {
                    /* Update globals */
                    g_rum_run_level = new_run_level;
                    RUM_DIAG_LOG_INFO(("RUM_RUN_LEVEL_PREPARE done"));

                    /* Update the status */
                    ret_status = RUM_API_STATUS_OK;
                }
            }
            else
            {
                ret_status = RUM_API_STATUS_INVALID_STATE;
                RUM_DIAG_LOG_ERROR(("Invalid run level. present runlevel: %d",g_rum_run_level));
            }
            break;

        case RUM_RUN_LEVEL_ACTIVE:
            /* In this run level, init VNC and start the service. */

            if (RUM_RUN_LEVEL_PREPARE == g_rum_run_level )
            {
                if (RUM_CONFIG_STATUS_OK != RUM_ConfigRead())
                {
                    RUM_DIAG_LOG_FATAL(("Failed to read  config details"));
                    ret_status = RUM_API_STATUS_NOT_OK;
                }
                else
                {
                    if (RUM_API_STATUS_OK != RUM_ConfigureKeyInputDevice())
                    {
                        RUM_DIAG_LOG_FATAL(("Unable to configure device for handling key input"));
                        /*
                        We need can still go ahead and enable VNC for FB support. The key write to FIFO will fail anyway
                        if we could not configure it.
                        */
                    }

                    if (RUM_PROTOCOL_STATUS_OK != (ret_status = RUM_InitProtocol()))
                    {
                        RUM_DIAG_LOG_FATAL(("Failed to init protocol So no point in starting service itself"));
                        ret_status = RUM_CloseKeyInputDevice();
                        ret_status = RUM_API_STATUS_NOT_OK;
                    }
                    else if (RUM_API_STATUS_OK != (ret_status = RUM_API_CreateService()))
                    {
                        RUM_DIAG_LOG_FATAL(("Failed to start remote ui service"));
                        ret_status = RUM_CloseKeyInputDevice();
                        ret_status = RUM_TermProtocol();
                        /*Return NOT_OK in any case . Above return status does not matter, since this is anyway a failure*/
                        ret_status = RUM_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        /* Update globals */
                        g_rum_run_level = new_run_level;
                        RUM_DIAG_LOG_INFO(("RUM_RUN_LEVEL_ACTIVE done"));

                        /* Update the status */
                        ret_status = RUM_API_STATUS_OK;
                    }
                }
            }
            else
            {
                ret_status = RUM_API_STATUS_INVALID_STATE;
                RUM_DIAG_LOG_ERROR(("Invalid run level. present runlevel: %d", g_rum_run_level));
            }
            break;

        case RUM_RUN_LEVEL_PVR:
            if (g_rum_run_level != RUM_RUN_LEVEL_ACTIVE)
            {
                RUM_DIAG_LOG_ERROR(("Invalid state for activating run level %d, the existing state is %d",
                        new_run_level, g_rum_run_level));
                ret_status = RUM_API_STATUS_INVALID_STATE;
            }
            else
            {
                g_rum_run_level = new_run_level;
                ret_status = RUM_API_STATUS_OK;
            }
            break;

        case RUM_RUN_LEVEL_STANDBY:
            g_rum_run_level = new_run_level;
            ret_status = RUM_API_STATUS_OK;
            RUM_DIAG_LOG_INFO(("run level %d is not supported.", new_run_level));
            break;

        case RUM_RUN_LEVEL_SHUTDOWN:
            if (RUM_RUN_LEVEL_SHUTDOWN != g_rum_run_level)
            {
                if (RUM_API_STATUS_OK != RUM_CloseKeyInputDevice())
                {
                    ret_status = RUM_API_STATUS_NOT_OK;
                    RUM_DIAG_LOG_ERROR(("task delete failed"));
                }
                else if (RUM_API_STATUS_OK != RUM_API_Term())
                {
                    ret_status = RUM_API_STATUS_NOT_OK;
                    RUM_DIAG_LOG_ERROR(("task delete failed"));
                }
                else if (RUM_TASK_STATUS_OK != RUM_CMC_Terminate())
                {
                    ret_status = RUM_API_STATUS_NOT_OK;
                    RUM_DIAG_LOG_ERROR(("CMCF terminate failed."));
                }
                else if(DIAG_LOG_STATUS_SUCCESS !=
                DIAG_LOG_UnregisterTraceSegment(g_rum_api_diag_segment_id))
                {
                    ret_status = RUM_API_STATUS_NOT_OK;
                    RUM_DIAG_LOG_ERROR(("Middleware Diag Unregistration failed"));
                }
                else if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Term())
                {
                    ret_status = RUM_API_STATUS_NOT_OK;
                    RUM_DIAG_LOG_ERROR(("Middleware Diag Termination failed"));
                }
                else
                {
                    ret_status = RUM_API_STATUS_OK;
                    g_rum_run_level = new_run_level;
                }
            }
            else
            {
                ret_status = RUM_API_STATUS_INVALID_STATE;
                RUM_DIAG_LOG_ERROR(("Invalid run level. present runlevel: %d",
                                    g_rum_run_level));
            }
            break;
        case RUM_RUN_LEVEL_END:
            break;
        default:
            ret_status = RUM_API_STATUS_INVALID_STATE;
            RUM_DIAG_LOG_ERROR(("Invalid run level. Current : %d New: %d",
                                g_rum_run_level, new_run_level));
            break;
    }


    RUM_DIAG_LOG_FN_EXIT(ret_status);

    return ret_status;
}

/*******************************************************************************
*  Function Name   : RUM_GetVersionString
*  Description     : Returns the MHC version.
*
*  Parameters      : pVersionString
*
*  Returns         : RUM_API_STATUS_OK
*
******************************************************************************/
SYSTEM_STATUS RUM_GetVersionString ( char *pVersionString )
{
    SYSTEM_STATUS ret_status = RUM_API_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_GetVersionString"));

    pVersionString = (char *)RUM_GetVersion();
    if (pVersionString == NULL)
    {
        RUM_DIAG_LOG_ERROR(("Unable to get version"));
        ret_status = RUM_API_STATUS_NOT_OK;
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}


/*******************************************************************************
*  Function Name   : RUM_ConfigureKeyInputDevice
*  Description     : Used to configure device for key input. Get fifo name and open for writing.
*
*  Parameters      : void
*
*  Returns         : RUM_API_STATUS_OK / NOT_OK
*
******************************************************************************/

static SYSTEM_STATUS RUM_ConfigureKeyInputDevice(void)
{
    RUM_STATUS ret_status = RUM_API_STATUS_OK;
    bool *keySupport = 0;
    char *keyfifoName=NULL;
    int32_t write_fd = 0;

    RUM_DIAG_LOG_FN_ENTRY("RUM_ConfigureKeyInputDevice");
    ret_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_KEY_SUPPORT,(void **)&keySupport);
    if (ret_status != RUM_CONFIG_STATUS_OK)
    {
        RUM_DIAG_LOG_ERROR(("Unable to get protocol value from config"));
        ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
    }
    else if (*keySupport != true)
    {
        RUM_DIAG_LOG_INFO(("No need for key input support. SO dont open FIFO, and we can return with success"));
        ret_status = RUM_API_STATUS_OK;
    }
    else if (RUM_FIFO_STATUS_OK != (ret_status = RUM_FIFO_GetName(&keyfifoName))) /* We will come here only if key input supported ie keySupport == true*/
    {
        RUM_DIAG_LOG_ERROR(("Error getting FIFO name"));
        ret_status = RUM_API_STATUS_NOT_OK;
    }
    else if (RUM_FIFO_STATUS_OK != (ret_status = RUM_FIFO_Open((char *)keyfifoName,(int32_t *)&write_fd))) /* We will come here only if key input supported ie keySupport == true*/
    {
        RUM_DIAG_LOG_ERROR(("Error opening FIFO "));
        ret_status = RUM_API_STATUS_NOT_OK;
    }
    else
    {
        RUM_DIAG_LOG_INFO(("Successfully openend FIFO for input"));
        RUM_ServiceSetWriteFD(write_fd);
        ret_status = RUM_API_STATUS_OK;
    }
    RUM_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS RUM_CloseKeyInputDevice(void)
{
    RUM_STATUS ret_status = RUM_API_STATUS_OK;
    bool *keySupport = 0;
    int32_t write_fd = 0;

    RUM_DIAG_LOG_FN_ENTRY("RUM_CloseKeyInputDevice");
    ret_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_KEY_SUPPORT,(void **)&keySupport);
    if (ret_status != RUM_CONFIG_STATUS_OK)
    {
        RUM_DIAG_LOG_ERROR(("Unable to get protocol value from config"));
        ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
    }
    else if (*keySupport == true)
    {
        ret_status = RUM_ServiceGetWriteFD(&write_fd);
        if (ret_status != RUM_SERVICE_STATUS_OK)
        {
            RUM_DIAG_LOG_ERROR(("Error getting fd value"));
            ret_status = RUM_API_STATUS_NOT_OK;
        }
        else
        {
            if (write_fd != 0)
            {
                ret_status = RUM_FIFO_Close(write_fd);
                if (ret_status != RUM_FIFO_STATUS_OK)
                {
                    RUM_DIAG_LOG_ERROR(("FIFO close fails"));
                    ret_status = RUM_API_STATUS_NOT_OK;
                }
            }
            else
            {
                RUM_DIAG_LOG_ERROR(("Write fd is 0"));
                ret_status = RUM_API_STATUS_NOT_OK;
            }
        }
    }
    else
    {
        RUM_DIAG_LOG_INFO(("Just exit as we do not support key inputs"));
    }
    RUM_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_API_StartService
 *****************************************************************************/
 /*!CQ 1257882
 *  \brief        : Called to Start the RemoteUIService
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS RUM_API_StartService(void)
{
    SYSTEM_STATUS status = RUM_API_STATUS_OK;

    RUM_DIAG_LOG_FN_ENTRY("RUM_API_StartService");

    /* CQ 1296894 */
    if (RUM_TASK_STATUS_OK != RUM_API_PostEventToRUM ((uint32_t)RUM_EV_START_SERVICE,
                                                       NULL,
                                                       0))
    {
        RUM_DIAG_LOG_ERROR(("RUM_API_PostEventToRUM failed for RUM_EV_START_PROTOCOL!!!"));

        status = RUM_API_STATUS_NOT_OK;
    }

    RUM_DIAG_LOG_FN_EXIT(status);

    return status;
}

/******************************************************************************
 *  Function Name : RUM_API_StopService
 *****************************************************************************/
 /*! CQ 1257882
 *  \brief        : Called to stop the RemoteUIService.
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS RUM_API_StopService(void)
{
    SYSTEM_STATUS status = RUM_API_STATUS_OK;

    RUM_DIAG_LOG_FN_ENTRY("RUM_API_StopService");

    /* CQ 1296894 */
    if (RUM_TASK_STATUS_OK != RUM_API_PostEventToRUM ((uint32_t)RUM_EV_STOP_SERVICE,
                                                       NULL,
                                                       0))
    {
        RUM_DIAG_LOG_ERROR(("RUM_API_PostEventToRUM failed for RUM_EV_START_PROTOCOL!!!"));

        status = RUM_API_STATUS_NOT_OK;
    }

    RUM_DIAG_LOG_FN_EXIT(status);

    return status;
}

