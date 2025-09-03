/************************************************************************
*Copyright (c) 2010    : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : hdi_droid
*  File Name           : testsuite.c
*  Author              : abhisgu6
*  Originated          : 22/05/2017
*
*  Description         : Gets the test case id and calls the
*                        corresponding testcase suite.
*
**************************************************************************/

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "tv_core.h"
#include "xt_t048.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "droidapi.h"
#include "apisvm.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdifront.h"
#include "hdisectn.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "testsuite.h"


/* MACRO DECLARATIONS */
#define DROID_FE_SIZE           (200)
#define DROID_TASK_PRIORITY     (167)
#define DROID_STACK_SIZE           (2048)
#define NO_OF_EVENT_SLOTS        20
#define DROID_QUEUE_TIMEOUT     90


/* STATIC VARIABLE DECLERATIONS */
static void                 *droid_fe_queue[DROID_FE_SIZE];
static ULONG                 TaskDroidStack[DROID_STACK_SIZE];


/* GLOBAL VARIABLE DECLERATIONS */
OS_EVENT                    *droid_fe_tune_sem;
OS_EVENT                    *droid_demux_section_sem;
DROID_CallbackParams        gDROID_CallbackParams[NO_OF_EVENT_SLOTS]     = {{0}};
OS_EVENT                    *DROID_EV_QUEUE;


void PostMessageToDroidTestSuite(ULONG event, void *payload, USHORT payload_size);
STATUS Init_SHIM_Suite(void);
BOOLEAN DroidEventsTask(void);
extern void DEMUX_Section_Acquired_Callback(DROID_CallbackParams *ptrCallback);


/******************************************************************************
*
*  Function Name    : DroidEventsTask
*
*  Description      : This function will wait for the messages in message queue
*
*  Parameters       : None.
*
*  Changes          : None.
*
*  Returns          : status - OK / NOT_OK.
*
******************************************************************************/
BOOLEAN DroidEventsTask(void)
{
    OSMsg     *msg;
    UBYTE     err;
    BOOLEAN status = NOT_OK;

    err = OS_NO_ERR;

    /* process events until failure, timeout, or event is received */
    while (1)
    {
        /* wait for an event on the queue */
        msg = OSQPend(DROID_EV_QUEUE, DROID_QUEUE_TIMEOUT, &err);

        if (err == OS_NO_ERR)
        {
            USHORT loop = 0;
            for(loop = 0; loop < NO_OF_EVENT_SLOTS; ++loop)
            {
                if(gDROID_CallbackParams[loop].event == msg->msg_ev)
                {                
                    switch(msg->msg_ev)
                    {
                        case HDI_EV_SAT_FRONT_END_LOCKED_XT:
                            memcpy(gDROID_CallbackParams[loop].param, msg->msg_pl, sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
                        break;
                        
                        case HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT:
                            memcpy(gDROID_CallbackParams[loop].param, msg->msg_pl, sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
                        break;

                        case HDI_EV_SECTION_ACQUIRED_XT:
                            memcpy(gDROID_CallbackParams[loop].param, msg->msg_pl, sizeof(HDI_PL_SECTION_ACQUIRED_XT));
                        break;

                        default:
                        break;
                    }

                    gDROID_CallbackParams[loop].callback(&gDROID_CallbackParams[loop]);
                    status = OK;
                    break;
                }
            }

            /* free the event message */
            OSFreeMsgBuffer(msg);
        }
        else if (err == OS_TIMEOUT)
        {
            /*No events received*/
            USHORT loop = 0;
            for(loop = 0; loop < NO_OF_EVENT_SLOTS; ++loop)
            {
                if(gDROID_CallbackParams[loop].callback == DEMUX_Section_Acquired_Callback)
                {
                    gDROID_CallbackParams[loop].callback(&gDROID_CallbackParams[loop]);
                    break;
                }
            }
        }
    }

    return status;
}

/******************************************************************************
*
*  Function Name    : PostMessageToDroidTestSuite
*
*  Description      : This function will post messages received in message queue
*
*  Parameters       : [IN] ULONG event, void *payload, USHORT payload_size
*
*  Changes          : None.
*
*  Returns          : None.
*
******************************************************************************/
void PostMessageToDroidTestSuite(ULONG event, void *payload, USHORT payload_size)
{
    STATUS        status     =      OK;
      
    switch(event)
    {
        case HDI_EV_SECTION_ACQUIRED_XT:
        case HDI_EV_SAT_FRONT_END_LOCKED_XT:
        case HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT:            
        {
            status = OSQPostPayload(DROID_EV_QUEUE, event, payload, payload_size);
            if(status != OS_NO_ERR)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PostMessageToDroidTestSuite", "SUSPICIOUS!!!Posting Section failed with %u", status));
            }
        }
        break;

        default:
        break;
    }
}

/******************************************************************************
*
*  Function Name    : Droid_Register_Function
*
*  Description      : This function will register a callback function
*
*  Parameters       : [IN] ULONG event, DROID_Callback    callback, OS_EVENT *droid_sem
*
*  Changes          : None.
*
*  Returns          : DROID_CallbackHandle.
*
******************************************************************************/
DROID_CallbackHandle Droid_Register_Function(ULONG     event, void (*funcptr)(DROID_CallbackParams *ptrCallback))
{    
    USHORT loop = 0;
    
    for(loop = 0; loop < NO_OF_EVENT_SLOTS; ++loop)
    {
        if(!gDROID_CallbackParams[loop].flag)
        {
            gDROID_CallbackParams[loop].flag        = TRUE;
            gDROID_CallbackParams[loop].event         = event;
            gDROID_CallbackParams[loop].callback    = funcptr;
            break;
        }
    }

    if(loop >= NO_OF_EVENT_SLOTS)
    {
        return NULL;
    }
    
    return &gDROID_CallbackParams[loop];
}

/******************************************************************************
*
*  Function Name    : Droid_Unregister_Function
*
*  Description      : This function will unregister a callback function
*
*  Parameters       : [IN] ULONG event, DROID_Callback callback
*
*  Changes          : None.
*
*  Returns          : status - OK / NOT_OK.
*
******************************************************************************/
STATUS    Droid_Unregister_Function(ULONG event, void (*funcptr)(DROID_CallbackParams *ptrCallback))
{    
    USHORT loop     = 0;
    STATUS status     = NOT_OK;
      
    for(loop = 0; loop < NO_OF_EVENT_SLOTS; ++loop)
    {
        if((gDROID_CallbackParams[loop].event == event) && (gDROID_CallbackParams[loop].callback == funcptr))
        {
            gDROID_CallbackParams[loop].flag        = FALSE;
            gDROID_CallbackParams[loop].event         = 0;
            gDROID_CallbackParams[loop].callback    = NULL;
            gDROID_CallbackParams[loop].droid_sem     = NULL;
            gDROID_CallbackParams[loop].param         = NULL;
            status = OK;
            break;
        }
    }

    return status;
}

/******************************************************************************
*
*  Function Name    : Init_SHIM_Suite
*
*  Description      : This function will create a message queue to receive events from FE and Demux.
*                     It will also create a task and semaphores.
*
*  Parameters       : None.
*
*  Changes          : None.
*
*  Returns          : status - OK / NOT_OK.
*
******************************************************************************/
STATUS Init_SHIM_Suite(void)
{
    STATUS         status             = NOT_OK;
    OS_STATUS     task_status;
    
    if (!DROID_EV_QUEUE)
    {
        DROID_EV_QUEUE  =  OSQCreate(droid_fe_queue, DROID_FE_SIZE);
        
        if (!DROID_EV_QUEUE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                                "Init_SHIM_Suite",
                                "status:[%d] -- Exit",
                                    status));
            return status;
        }
    }
    
    task_status                    = OSAddTask(DroidEventsTask, DROID_TASK_PRIORITY, TaskDroidStack, DROID_STACK_SIZE);

    droid_fe_tune_sem            = OSSemCreate(0);
    
    droid_demux_section_sem      = OSSemCreate(0);

    return status;
}

/******************************************************************************
*
*  Function Name :  Execute_SHIM_TestCase
*
*  Description   :  This function will be used by engine to call corresponding
*                   test suite.
*
*  Param[in]     : ULONG testcase_id, gives test case id.
*
*  Return        : status - OK / NOT_OK, return status of the test case.
*                           If OK the test case Passes or If NOT_OK the
*                           test case fails.
******************************************************************************/
STATUS  Execute_SHIM_TestCase(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "DROID_API_Execute_TestSuite",
    "TestCase_ID:[%d] -- Entry",
    testcase_id));
    
    Init_SHIM_Suite();

    /* FRONTEND test suite */
    if( (testcase_id >=  FRONTEND_TESTCASE_ID_START) &&
    (testcase_id <= FRONTEND_TESTCASE_ID_END))
    {
        status = TestSuite_Frontend(testcase_id);
    }

    /* AV test suite */
    if( (testcase_id >=  AV_TESTCASE_ID_START) &&
    (testcase_id <= AV_TESTCASE_ID_END))
    {
        status = TestSuite_AV(testcase_id);
    }

    /* Demux test suite */
    if( (testcase_id >=  DEMUX_TESTCASE_ID_START) &&
    (testcase_id <= DEMUX_TESTCASE_ID_END))
    {
        status = TestSuite_Demux(testcase_id);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "DROID_API_Execute_TestSuite",
    "status:[%d], testcase_id:[%d] -- Exit",
    status, testcase_id));
    
    return(status);
}


