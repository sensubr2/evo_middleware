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
*  Task/Module Name  : VCPWSC(voice command parsing web server client)
*  File Name         : vcpwsc_init.c
*  Author            : vasundhara kamat
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/* General includes */
#include "type.h"

/* Intermodule includes */
#include "http_api_async.h"
#include "memman.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemlocator.h"

/* Intramodule includes */
#include "vcpwsc_init.h"
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_http.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"

/*Defines*/
#define VCPWSC_DBG(params) //printf("vcpwsc_init.c %d> ", __LINE__); printf params; printf("\n");

/*Enums*/
typedef enum
{
    VCPWSC_INIT_LEVEL_NONE,
    VCPWSC_INIT_LEVEL_CONFIG,
    VCPWSC_INIT_LEVEL_MEMMAN,
    VCPWSC_INIT_LEVEL_QUEUE,
    VCPWSC_INIT_LEVEL_CONTEXT,
    VCPWSC_INIT_LEVEL_DLIST,
    VCPWSC_INIT_LEVEL_DONE
} VCPWSC_INIT_LEVEL;

/* static declarations */
static SYSTEMUTIL_THR_Thread_t f_vcpwsc_thread_hdl;
static BOOLEAN f_vcpwsc_init_status = FALSE;

static SYSTEM_STATUS VCPWSC_CreateTask(void);
static SYSTEM_STATUS VCPWSC_DListInit(void);
static SYSTEM_STATUS VCPWSC_DListTerm(void);
static void VCPWSC_Term(VCPWSC_INIT_LEVEL init_level);

/******************************************************************************
 *  Function Name : VCPWSC_CreateTask
 *
 *  \brief        : Create VCPWSC task and run it.
 *
 *  \param[in]    : void
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/

static SYSTEM_STATUS VCPWSC_CreateTask(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS util_thr_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_THR_Thread_t *vcpwsc_thread_hdl = &f_vcpwsc_thread_hdl;

    util_thr_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(vcpwsc_thread_hdl,
                                      VCPWSC_CONFIG_FILE,(const char*)g_vcpwsc_configurations.task_name);
    if(SYSTEM_STATUS_IS_OK(util_thr_status))
    {
        VCPWSC_DBG(("VCPWSC_CreateTask:Thread init done. Thread prio: %d, Thread stacksize: %u",
                                                                    vcpwsc_thread_hdl->prio,vcpwsc_thread_hdl->stacksize));
        util_thr_status = SYSTEMUTIL_THR_Create(vcpwsc_thread_hdl,
                                                (const char*)g_vcpwsc_configurations.task_name,
                                                VCPWSC_Task,NULL,VCPWSC_GetSysUtilContext());

        if(SYSTEM_STATUS_IS_OK(util_thr_status))
        {
            status = SYSTEM_STATUS_OK;
        }
        else
        {
            VCPWSC_DBG(("VCPWSC_CreateTask:Thread creation failed"));
        }
    }
    else
    {
        VCPWSC_DBG(("VCPWSC_CreateTask:Thread handle not intialized status[0x%x]", util_thr_status));
    }
    return status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_Init
 *  Description   : Initializes VCPWSC and communicates with VCPWSC Client to establish
 *                  contact with VCPWS server
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS VCPWSC_DListInit(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMUTIL_DLIST_Init();

    return status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_DListTerm
 *  Description   : Terminates the Dlist created for VCPWSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS VCPWSC_DListTerm(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMUTIL_DLIST_Term();

    return status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_GetInitStatus
 *  Description   : Gets the intialization status for VCPWSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : TRUE => If intialized else FALSE
 ******************************************************************************/
BOOLEAN VCPWSC_GetInitStatus(void)
{
    return f_vcpwsc_init_status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_SetInitStatus
 *  Description   : Sets the intialization status for VCPWSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void VCPWSC_SetInitStatus(BOOLEAN init_status)
{
    f_vcpwsc_init_status = init_status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_Term
 *  Description   : Terminates VCPWSC
 *
 *  Parameters    : [in] init_level => Initialization level
 *                  [in] nw_cb_handle => Network callback handle
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void VCPWSC_Term(VCPWSC_INIT_LEVEL init_level)
{
    switch (init_level)
    {
        case VCPWSC_INIT_LEVEL_DLIST:
            VCPWSC_DListTerm();
            /*lint -fallthrough */
        case VCPWSC_INIT_LEVEL_CONTEXT:
            VCPWSC_DestroySysUtilContext();
            /*lint -fallthrough */
        case VCPWSC_INIT_LEVEL_QUEUE:
            VCPWSC_DestroyQueue();
            /*lint -fallthrough */
        case VCPWSC_INIT_LEVEL_MEMMAN:
            VCPWSC_MemTerm();
            /*lint -fallthrough */
        case VCPWSC_INIT_LEVEL_CONFIG:
            VCPWSC_ConfigTerm();
            /*lint -fallthrough */
        default:
            break;
    }
}


/*******************************************************************************
 *  Function Name : VCPWSC_Init
 *  Description   : Initializes VCPWSC by intializing components required for
 *                  VCPWSC functionality and creates the VCPWSC Queue and Thread.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void VCPWSC_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    VCPWSC_INIT_LEVEL init_level = VCPWSC_INIT_LEVEL_NONE;

    VCPWSC_DBG(("VCPWSC_Init: Initializing VCPWSC"));

    do
    {
        /*First initialize the system config, as the confugration values need to be
          read from config file*/
        status = VCPWSC_ConfigInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,VCPWSC_INIT_LEVEL_CONFIG);

        /*Initialize VCPWSC memory pool*/
        status = VCPWSC_MemInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,VCPWSC_INIT_LEVEL_MEMMAN);

        /*Cretae the queue used for VCPWSC Task*/
        status = VCPWSC_CreateQueue();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,VCPWSC_INIT_LEVEL_QUEUE);

        /*Create a system util context*/
        status = VCPWSC_CreateSysUtilContext();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,VCPWSC_INIT_LEVEL_CONTEXT);

        /*Initialise Dlist*/
        status = VCPWSC_DListInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,VCPWSC_INIT_LEVEL_DLIST);

        /*Create VCPWSC Task*/
        status = VCPWSC_CreateTask();
        if (status == SYSTEM_STATUS_OK)
        {
            VCPWSC_SetInitStatus(TRUE);
            init_level = VCPWSC_INIT_LEVEL_DONE;
        }
    }while (false);

    if (init_level != VCPWSC_INIT_LEVEL_DONE)
    {
        /*If status is not OK, something has gone wrong in intialization.
          Terminating the components which were successfully initialized*/
        VCPWSC_Term(init_level);
        VCPWSC_SetInitStatus(FALSE);
    }
    VCPWSC_DBG(("VCPWSC_Init: Init status: %X, init level: %d",status,init_level));
}

