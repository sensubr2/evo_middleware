/*
  Copyright (c) NDS Limited 2006

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/
#include "fusion2core.h"

#include "cappres_common.h"
#include "systemutil_ctx.h"

/******************************************************************************/
SYSTEM_STATUS CAPPRES_GetVersionString (char *pStaticVersionString)
{
  if (pStaticVersionString == NULL) {
    return CAPPRES_STATUS_ERROR;
  }

  CREATE_VERSION_STRING ("CAPPRES", "January 20th 2009", "Iteration25", pStaticVersionString);
  return CAPPRES_STATUS_OK;
}


/******************************************************************************/
typedef struct Run_LevelContextTag_
{
    SYSINIT_API_RunLevelNotification    new_run_level;
    SYSINIT_ComponentHandle             handle;

} Run_LevelContextTag;


static SYSTEMUTIL_CTX_Context   cap_systemutil_context; /* A general SYSTEMUTIL context for threads */
static Run_LevelContextTag      Run_LevelC;


/******************************************************************************/
/**  @brief Sysinit callback thread.
 */
/******************************************************************************/
static void* CAPPRES_SysinitThreadCallback(void* data)
{
    Run_LevelContextTag *run_level_context = (Run_LevelContextTag *)data;
    SYSTEM_STATUS       status;

    DIAG_DECLARE_FUNCTION ("GFX_SysInitCBThread");

    if(run_level_context != NULL)
    {
        status = SYSINIT_API_NotifyRunLevelChanged(run_level_context->handle, run_level_context->new_run_level);
        if (status !=  SYSINIT_STATUS_OK) {
            DIAG_LOG_ERROR (CAPPRES_segId, ("SYSINIT_API_NotifyRunLevelChanged (%d, %d) = %d = 0x%x", run_level_context->handle, run_level_context->new_run_level, status, status));
        }
    }

    return (NULL);
}

/*-------------------------------------------------------*/
static void *cap_Malloc (uint32_t aSize) {
  return MEMMAN_API_AllocStatic (aSize);
}


/*-------------------------------------------------------*/
static SYSTEM_STATUS cap_Free (void *aPtr) {
   MEMMAN_API_FreeStatic (aPtr);
   return 0;
}


/*-------------------------------------------------------*/
static int cap_PrintMsg (char *aMsg) {
  /*printf ("CAPPRES Info: %s\n", aMsg); */
  (void) aMsg;
  return 0;
}

/*-------------------------------------------------------*/
static int cap_PrintError (char *aMsg) {
  /*printf ("CAPPRES Error: %s\n", aMsg); */
  (void) aMsg;
  return 0;
}

void Fct_Calling_previous_Fcts_To_BCov_cappres(void);
void Fct_Calling_previous_Fcts_To_BCov_cappres(void)
{
    (void)cap_Malloc ((uint32_t)0);
    (void)cap_Free (NULL);
    (void)cap_PrintMsg (NULL);
    (void)cap_PrintError (NULL);
}

SYSINIT_STATUS  CAPPRES_NotifyNewState (SYSINIT_API_RunLevelNotification  state,
                                        SYSINIT_ComponentHandle           handle);
/******************************************************************************/
/**
 * @brief Notify the sysinit component of a new state, this has to be done in
 * a seperate thread, as it is not allowed or recommended to make calls to an
 * interface whilest in the context of it.
 */
/******************************************************************************/
SYSINIT_STATUS  CAPPRES_NotifyNewState (SYSINIT_API_RunLevelNotification  state,
                                        SYSINIT_ComponentHandle           handle)
{
    SYSTEMUTIL_THR_Thread_t   sysinit_thread = SYSTEMUTIL_THR_INITIALIZER;
    SYSINIT_STATUS            status = CAPPRES_STATUS_ERROR;

    Run_LevelC.new_run_level = state;
    Run_LevelC.handle        = handle;

    /* Start a thread */
    status = SYSTEMUTIL_THR_SetDetachState (&sysinit_thread, SYSTEMUTIL_THR_STATE_DETACHED);
    if (SYSTEM_STATUS_IS_OK (status)) {
      status = SYSTEMUTIL_THR_Create (&sysinit_thread, "CAPPRES_NotifyInit_Thread",
                                      CAPPRES_SysinitThreadCallback, (void*) &Run_LevelC, cap_systemutil_context);
    }

    return(status);
}


/******************************************************************************/
SYSINIT_STATUS CAPPRES_RunLevelRequest(SYSINIT_RunLevelRequest    newstate,
                                       SYSINIT_ComponentHandle    handle)
{
    SYSINIT_STATUS      status;
    static int          isCreated = 0;
      
    if (isCreated == 0) {
    status = SYSTEMUTIL_CTX_ContextCreate (&cap_systemutil_context,
                                           cap_Malloc, cap_Free, cap_PrintMsg, cap_PrintError);
    if (SYSTEM_STATUS_IS_OK (status)) {
      isCreated = 1;
    }
    } else {
    status = SYSINIT_STATUS_OK;
    }

      
    /* Depending on the desired state, do something */
    switch(newstate)
    {
    case SYSINIT_RunLevelRequestInitialise:
        /*if(CAPPRES_Init() == CAPPRES_STATUS_OK)
        { */
          status = CAPPRES_NotifyNewState(SYSINIT_API_RunLevelNotificationInitialised, handle);
        /*} */
        break;

    case SYSINIT_RunLevelRequestPrepare:
        status = CAPPRES_NotifyNewState(SYSINIT_API_RunLevelNotificationPrepared, handle);
        break;

    case SYSINIT_RunLevelRequestActive:
        status = CAPPRES_NotifyNewState(SYSINIT_API_RunLevelNotificationActive, handle);
        break;

    case SYSINIT_RunLevelRequestStandby:
        status = CAPPRES_NotifyNewState(SYSINIT_API_RunLevelNotificationStandby, handle);
        break;

    case SYSINIT_RunLevelRequestShutdown:
        /*if(CAPPRES_Term() == CAPPRES_STATUS_OK)
        {*/
          status = CAPPRES_NotifyNewState(SYSINIT_API_RunLevelNotificationShutdown, handle);
        /*} */
        if (isCreated != 0) {
        (void) SYSTEMUTIL_CTX_ContextDestroy (cap_systemutil_context);
        isCreated = 0;
        }
        break;
        
    default:
        status = CAPPRES_STATUS_ERROR;
        break;

    }

    return(status);
}



