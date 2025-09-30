/**
 * @file        http_sysinit.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       SYSINIT runlevel transition handler for HTTP component
 */
/*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

/* 
** Component	   : HTTP
** Interface	   : http_sysinit.c
** Creation		   : 11 Jan 2007
** Author  		   : Jerome DUBOST
** Description  : Sysinit management
*/


/*****************************************************************************/
/*** I N C L U D E S *********************************************************/
/*****************************************************************************/

/* #define NDEBUG */

/* Includes */
#include <stdlib.h>
#include <assert.h>
#include <pthread.h>
#include <semaphore.h>

#include <sysinit_common.h>
#include <sysinit_api.h>

#include <http_sysinit.h>



/*****************************************************************************/
/*** P R I V A T E  V A R I A B L E S ****************************************/
/*****************************************************************************/

#define HTTP_INVALID_STATE	   (-1)

/* SYSINIT state transition machine as defined into SK-T661 (Issue 2 : 28/02/2006) document */
static HTTP_tStateTransition_t gatStateTransitionTable[] = {
    {"UNDEFINED to INITIALISED state transition", SYSINIT_RunLevelRequestUndef, SYSINIT_RunLevelRequestInitialise},
    {"INITIALISED to PREPARED state transition", SYSINIT_RunLevelRequestInitialise, SYSINIT_RunLevelRequestPrepare},
    {"PREPARED to ACTIVE state transition", SYSINIT_RunLevelRequestPrepare, SYSINIT_RunLevelRequestActive},
    {"PREPARED to STANDBY state transition", SYSINIT_RunLevelRequestPrepare, SYSINIT_RunLevelRequestStandby},
    {"ACTIVE to SHUTDOWN state transition", SYSINIT_RunLevelRequestActive, SYSINIT_RunLevelRequestShutdown},
    {"ACTIVE to STANDBY state transition", SYSINIT_RunLevelRequestActive, SYSINIT_RunLevelRequestStandby},
    {"STANDBY to ACTIVE state transition", SYSINIT_RunLevelRequestStandby, SYSINIT_RunLevelRequestActive},
    {"STANDBY to SHUTDOWN state transition", SYSINIT_RunLevelRequestStandby, SYSINIT_RunLevelRequestShutdown},
    {"SHUTDOWN to UNDEFINED state transition", SYSINIT_RunLevelRequestShutdown, SYSINIT_RunLevelRequestUndef},
    {"Invalid state transition !", HTTP_INVALID_STATE, HTTP_INVALID_STATE}      /* sentinel */
};

/* Current component state */
static SYSINIT_RunLevelRequest goComponentState = SYSINIT_RunLevelRequestUndef;

/* Required component state */
static SYSINIT_RunLevelRequest goRunLevelRequest;

/* Component handle */
static SYSINIT_ComponentHandle goHandle;

/* Thread responsible for runlevel changes notification */
static pthread_t goRunLevelRequestNotifierThread;

/* Semaphore to inform notiifer thread that it can notify SYSINIT server */
static sem_t goRunLevelRequestNotifier;

/* Semaphore to insure that notifier thread is up */
static sem_t goRunLevelRequestThreadStarted;

/* State of the notifier thread */
static int giNotifierThreadIsAlive = 0;

/* Protect all internal ressources */
static pthread_mutex_t goRunLevelRequestLock = PTHREAD_MUTEX_INITIALIZER;

/*****************************************************************************/
/*** M A C R O S *************************************************************/
/*****************************************************************************/

#ifdef DEBUG
#define HTTP_DBG_FN_ENTER(msg) printf(msg)
#define HTTP_DBG_FN_QUIT(msg)  printf(msg)
#define HTTP_DBG_PRINT         printf
#else
#define HTTP_DBG_FN_ENTER(msg) 
#define HTTP_DBG_FN_QUIT(msg)  
#define HTTP_DBG_PRINT
#endif


#define HTTP_RUNLEVEL_LOCK()	do { \
    if(pthread_mutex_lock(&goRunLevelRequestLock) != 0)			        \
      {									                                                  \
        HTTP_DBG_PRINT("HTTP_SERVER_HANDLE_LOCK : lock error\n"); \
        return HTTP_STATUS_SYSINIT_INTERNAL_ERR;                        \
      }                                                           \
  } while(0)

#define HTTP_RUNLEVEL_UNLOCK()	do { \
    if(pthread_mutex_unlock(&goRunLevelRequestLock) != 0)               \
      {                                                                 \
        HTTP_DBG_PRINT("HTTP_SERVER_HANDLE_LOCK : lock error\n");       \
        return HTTP_STATUS_SYSINIT_INTERNAL_ERR;                              \
      }                                                                 \
  } while(0)


/*****************************************************************************/
/*** P R I V A T E  I M P L E M E N T A T I O N ******************************/
/*****************************************************************************/

static HTTP_tStateTransition_t *HTTP_CheckStateTransition(HTTP_tStateTransition_t *, SYSINIT_RunLevelRequest);
static void HTTP_DoTransitionState(SYSINIT_RunLevelRequest);
static void *HTTP_RunLevelRequestNotifierThread(void *pArgs);
static SYSTEM_STATUS HTTP_RunLevelStateMachineCreate(void);
static SYSTEM_STATUS HTTP_RunLevelStateMachineDestroy(void);

/*****************************************************************************/



/*
 *
 */
HTTP_tStateTransition_t *HTTP_CheckStateTransition(HTTP_tStateTransition_t * ptStateTransitionTable, SYSINIT_RunLevelRequest toState)
{
    HTTP_DBG_FN_ENTER("HTTP_CheckStateTransition");

    assert(ptStateTransitionTable);

    if (toState != HTTP_INVALID_STATE)
    {
        while (ptStateTransitionTable->FromState != HTTP_INVALID_STATE)
        {
            if (ptStateTransitionTable->FromState == goComponentState && ptStateTransitionTable->ToState == toState)
                break;
            ptStateTransitionTable++;
        }
    }

    assert(ptStateTransitionTable->ToState != HTTP_INVALID_STATE);

    HTTP_DBG_FN_QUIT("HTTP_CheckStateTransition");

    return ptStateTransitionTable;
}

/*****************************************************************************/

/*
 *
 */
void HTTP_DoTransitionState(SYSINIT_RunLevelRequest newState)
{
    HTTP_DBG_FN_ENTER("HTTP_DoTransitionState");

    if (newState != HTTP_INVALID_STATE)
    {
        goComponentState = newState;
    }

    HTTP_DBG_FN_QUIT("HTTP_DoTransitionState");
}

/*****************************************************************************/

void *HTTP_RunLevelRequestNotifierThread(void *pArgs)
{
    SYSTEM_STATUS ret = -1;

    giNotifierThreadIsAlive = 1;

    sem_post(&goRunLevelRequestThreadStarted);

    while (giNotifierThreadIsAlive)
    {
        sem_wait(&goRunLevelRequestNotifier);
        if (!giNotifierThreadIsAlive)
            break;

        ret = SYSINIT_API_NotifyRunLevelChanged(goHandle, goRunLevelRequest);
        if (ret != SYSINIT_STATUS_OK)
        {
            HTTP_DBG_PRINT("%s : can not notify run level change state\n", "HTTP_RunLevelRequest");
            HTTP_DBG_FN_QUIT("HTTP_RunLevelRequest");
            pthread_exit((void *)ret);
        }
    }

    pthread_exit((void *)HTTP_STATUS_SYSINIT_SUCCESS);
}

/*****************************************************************************/

SYSTEM_STATUS HTTP_RunLevelStateMachineCreate(void)
{
    SYSTEM_STATUS ret = HTTP_STATUS_SYSINIT_SUCCESS;

    HTTP_DBG_FN_ENTER("HTTP_RunLevelStateMachineCreate");

    sem_init(&goRunLevelRequestNotifier, 0, 0);

    if (giNotifierThreadIsAlive == 0)
    {
        sem_init(&goRunLevelRequestThreadStarted, 0, 0);

        if (pthread_create(&goRunLevelRequestNotifierThread, NULL, HTTP_RunLevelRequestNotifierThread, NULL) != 0)
        {
            sem_destroy(&goRunLevelRequestThreadStarted);
            HTTP_DBG_PRINT("%s : can not create state machine notifier thread\n", "HTTP_RunLevelStateMachineCreate");
            ret = HTTP_STATUS_SYSINIT_INTERNAL_ERR;
            goto onErrorLabel;
        }

        sem_wait(&goRunLevelRequestThreadStarted);
        sem_destroy(&goRunLevelRequestThreadStarted);

        HTTP_DBG_PRINT("%s : state machine notifier thread running\n", "HTTP_RunLevelStateMachineCreate");
        ret = HTTP_STATUS_SYSINIT_SUCCESS;
    }
    else
    {
        HTTP_DBG_PRINT("%s : already initialized\n", "HTTP_RunLevelStateMachineCreate");
        ret = HTTP_STATUS_SYSINIT_ALREADY_DONE;
    }

  onErrorLabel:
    HTTP_DBG_FN_QUIT("HTTP_RunLevelStateMachineCreate");
    return ret;
}

/*****************************************************************************/

SYSTEM_STATUS HTTP_RunLevelStateMachineDestroy(void)
{
    SYSTEM_STATUS ret = HTTP_STATUS_SYSINIT_SUCCESS;

    HTTP_DBG_FN_ENTER("HTTP_RunLevelStateMachineDestroy");

    if (giNotifierThreadIsAlive == 1)
    {
        giNotifierThreadIsAlive = 0;

        /* Awake notifier thread if it is sleeping */
        sem_post(&goRunLevelRequestNotifier);

        /* Wait for thread termination */
        if (pthread_join(goRunLevelRequestNotifierThread, (void **)NULL) != 0)
        {
            HTTP_DBG_PRINT("%s : can not join state machine notifier thread\n", "HTTP_RunLevelStateMachineDestroy");
            ret = HTTP_STATUS_SYSINIT_INTERNAL_ERR;
            goto onErrorLabel;
        }


        HTTP_DBG_PRINT("%s : state machine notifier thread terminated\n", "HTTP_RunLevelStateMachineDestroy");
        ret = HTTP_STATUS_SYSINIT_SUCCESS;
    }
    else
    {
        HTTP_DBG_PRINT("%s : already destroyed\n", "HTTP_RunLevelStateMachineDestroy");
        ret = HTTP_STATUS_SYSINIT_ALREADY_DONE;
    }

  onErrorLabel:
    sem_destroy(&goRunLevelRequestNotifier);
    HTTP_DBG_FN_QUIT("HTTP_RunLevelStateMachineDestroy");
    return ret;
}

/*****************************************************************************/
/*** P U B L I C  I M P L E M E N T A T I O N ********************************/
/*****************************************************************************/

/*
 * State of the HTTP client process into the global system
 */
SYSTEM_STATUS HTTP_RunLevelRequest(SYSINIT_RunLevelRequest runLevelRequest, SYSINIT_ComponentHandle handle)
{
    HTTP_tStateTransition_t *ptStateTransition = NULL;

    HTTP_DBG_FN_ENTER("HTTP_RunLevelRequest");

    HTTP_RUNLEVEL_LOCK();

    if (handle == SYSINIT_INVALID_COMPONENT_HANDLE)
    {
        /* error : can not open IPC channel */
        HTTP_RUNLEVEL_UNLOCK();
        HTTP_DBG_PRINT("%s : invalid component handle", "HTTP_RunLevelRequest");
        HTTP_DBG_FN_QUIT("HTTP_RunLevelRequest");
        return SYSINIT_STATUS_NOT_OK;
    }

    goRunLevelRequest = runLevelRequest;
    goHandle = handle;

    switch (runLevelRequest)
    {
    case SYSINIT_RunLevelRequestUndef:
        /* Do nothing : HTTP component is first started */
        break;

    case SYSINIT_RunLevelRequestInitialise:
        /*
         * HTTP has it's external interfaces and begun listening on these interfaces,
         * this includes launching any listener threads and preparing any data required 
         */
        ptStateTransition = HTTP_CheckStateTransition(gatStateTransitionTable, runLevelRequest);
        HTTP_DBG_PRINT("%s : %s\n", "HTTP_RunLevelRequest", ptStateTransition->pStateTransitionDescription);

        if (ptStateTransition->ToState != HTTP_INVALID_STATE)
        {
            SYSTEM_STATUS ret = -1;

            /* Start notifier thread */
            ret = HTTP_RunLevelStateMachineCreate();
            if (ret != HTTP_STATUS_SYSINIT_SUCCESS && ret != HTTP_STATUS_SYSINIT_ALREADY_DONE)
            {
                HTTP_RUNLEVEL_UNLOCK();
                HTTP_DBG_PRINT("%s : can not create state machine notifier\n", "HTTP_RunLevelRequest");
                HTTP_DBG_FN_QUIT("HTTP_RunLevelRequest");
                return SYSINIT_STATUS_NOT_OK;
            }

            /* Inform thread notifier that it have to notify SYSINIT server */
            sem_post(&goRunLevelRequestNotifier);

            HTTP_DoTransitionState(ptStateTransition->ToState);
        }
        else
        {
            HTTP_RUNLEVEL_UNLOCK();
            return SYSINIT_STATUS_NOT_OK;
        }
        break;

    case SYSINIT_RunLevelRequestPrepare:
        /*
         * HTTP is ready to enter in the running state, all data and threads 
         * required to run should have been initialised, all client interfaces
         * should have been initialised with a call the COMP_IF_Init
         */
        ptStateTransition = HTTP_CheckStateTransition(gatStateTransitionTable, runLevelRequest);
        HTTP_DBG_PRINT("%s : %s\n", "HTTP_RunLevelRequest", ptStateTransition->pStateTransitionDescription);

        if (ptStateTransition->ToState != HTTP_INVALID_STATE)
        {
            SYSTEM_STATUS ret = -1;

            ret = HTTP_Init();
            if (ret != HTTP_STATUS_SYSINIT_SUCCESS)
            {
                HTTP_RUNLEVEL_UNLOCK();
                HTTP_DBG_PRINT("%s : can not initialize component\n", "HTTP_RunLevelRequest");
                HTTP_DBG_FN_QUIT("HTTP_RunLevelRequest");
                return SYSINIT_STATUS_NOT_OK;
            }

            /* Inform thread notifier that it has to notify SYSINIT server */
            sem_post(&goRunLevelRequestNotifier);

            HTTP_DoTransitionState(ptStateTransition->ToState);
        }
        else
        {
            HTTP_RUNLEVEL_UNLOCK();
            return SYSINIT_STATUS_NOT_OK;
        }
        break;

    case SYSINIT_RunLevelRequestActive:
        /* 
         * This state indicates that HTTP is operating normally, 
         * the component may use external Interfaces and client libraries fully in this state
         */
        ptStateTransition = HTTP_CheckStateTransition(gatStateTransitionTable, runLevelRequest);
        HTTP_DBG_PRINT("%s : %s\n", "HTTP_RunLevelRequest", ptStateTransition->pStateTransitionDescription);

        if (ptStateTransition->ToState != HTTP_INVALID_STATE)
        {
#ifdef __HTTP_TESTS
            HTTP_InvokeTestRunner();
#endif
            /* Inform thread notifier that it have to notify SYSINIT server */
            sem_post(&goRunLevelRequestNotifier);
        }
        else
        {
            HTTP_RUNLEVEL_UNLOCK();
            return SYSINIT_STATUS_NOT_OK;
        }
        HTTP_DoTransitionState(ptStateTransition->ToState);
        break;

    case SYSINIT_RunLevelRequestStandby:
        /* 
         * This state indicates that the HTTP should enter the in standby state,
         * The component may use external interfaces and client libraries fully
         */
        ptStateTransition = HTTP_CheckStateTransition(gatStateTransitionTable, runLevelRequest);
        HTTP_DBG_PRINT("%s : %s\n", "HTTP_RunLevelRequest", ptStateTransition->pStateTransitionDescription);

        if (ptStateTransition->ToState != HTTP_INVALID_STATE)
        {
            /* Inform thread notifier that it have to notify SYSINIT server */
            sem_post(&goRunLevelRequestNotifier);

            HTTP_DoTransitionState(ptStateTransition->ToState);
        }
        else
        {
            HTTP_RUNLEVEL_UNLOCK();
            return SYSINIT_STATUS_NOT_OK;
        }
        break;

    case SYSINIT_RunLevelRequestShutdown:
        /*
         * HTTP is ready to be shut down, the component should have terminated
         * all of its threads, freed all of it's dynamic memory, and terminated all
         * client library interfaces it has been using before entering this state
         */
        ptStateTransition = HTTP_CheckStateTransition(gatStateTransitionTable, runLevelRequest);
        HTTP_DBG_PRINT("%s : %s\n", "HTTP_RunLevelRequest", ptStateTransition->pStateTransitionDescription);

        if (ptStateTransition->ToState != HTTP_INVALID_STATE)
        {
            SYSTEM_STATUS ret = -1;

            ret = HTTP_Terminate();
            if (ret != HTTP_STATUS_SYSINIT_SUCCESS)
            {
                HTTP_RUNLEVEL_UNLOCK();
                HTTP_DBG_PRINT("%s : can not terminate component\n", "HTTP_RunLevelRequest");
                HTTP_DBG_FN_QUIT("HTTP_RunLevelRequest");
                return SYSINIT_STATUS_NOT_OK;
            }

            /* Inform thread notifier that it have to notify SYSINIT server */
            sem_post(&goRunLevelRequestNotifier);

            /* Stop notifier thread */
            ret = HTTP_RunLevelStateMachineDestroy();
            if (ret != HTTP_STATUS_SYSINIT_SUCCESS && ret != HTTP_STATUS_SYSINIT_ALREADY_DONE)
            {
                HTTP_RUNLEVEL_UNLOCK();
                HTTP_DBG_PRINT("%s : can not destroy state machine notifier\n", "HTTP_RunLevelRequest");
                HTTP_DBG_FN_QUIT("HTTP_RunLevelRequest");
                return SYSINIT_STATUS_NOT_OK;
            }

            /* Reset component state */
            goComponentState = SYSINIT_RunLevelRequestUndef;

            HTTP_DoTransitionState(ptStateTransition->ToState);
        }
        else
        {
            HTTP_RUNLEVEL_UNLOCK();
            return SYSINIT_STATUS_NOT_OK;
        }
        break;
    default:
        HTTP_RUNLEVEL_UNLOCK();
        HTTP_DBG_PRINT("%s : state '%d' unknown\n", "HTTP_RunLevelRequest", runLevelRequest);
        HTTP_DBG_FN_QUIT("HTTP_RunLevelRequest");
        return SYSINIT_STATUS_ACTION_NOT_ALLOWED;
        break;
    };

    HTTP_RUNLEVEL_UNLOCK();

    HTTP_DBG_FN_QUIT("HTTP_RunLevelRequest");

    return SYSINIT_STATUS_OK;
}
