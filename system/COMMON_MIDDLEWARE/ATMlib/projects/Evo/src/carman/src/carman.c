/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdint.h"
#include "stdbool.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"

/* project include files */
#include "atmlib_os_wl.h"
#include "atm_common.h"
#include "atm_debug.h"

#include "carman.h" 
#include "carman_common.h"
#include "carman_parser.h"
#include "carman_mgr.h"
#include "carman_mhc_listener.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

static SYSTEMUTIL_THR_Mutex_t  CarmanMutex;

/*current & previous run level request*/
static ATM_RUN_LEVEL_REQUEST_STATE CarmanRunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;
static ATM_RUN_LEVEL_REQUEST_STATE CarmanRunLevelStateLast    = E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;

/*run level request handle*/
static uint8_t CarmanHandle = ATM_INVALID_COMP_HANDLE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void CARMAN_ReceiveMessage(const ATMLIB_MSG * msg);
static void CARMAN_RunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);

static SYSTEM_STATUS RunLevelRequestInitialise(void);
static SYSTEM_STATUS RunLevelRequestPrepare(void);
static SYSTEM_STATUS RunLevelRequestActive(void);
static SYSTEM_STATUS RunLevelRequestPVR(void);
static SYSTEM_STATUS RunLevelRequestLowPower(void);
static SYSTEM_STATUS RunLevelRequestStandby(void);
static SYSTEM_STATUS RunLevelRequestShutdown(void);
static SYSTEM_STATUS CarmanModulesRunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);
static void NotifyRunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE run_level_request,
										SYSTEM_STATUS status);

static void* CARMAN_Main(void* data);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CARMAN_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request, 
									 uint8_t comp_handle)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_RunLevelRequest)
	
	SYSTEM_STATUS status = CARMAN_STATUS_OK;	/*function status*/
	bool is_reset_level_needed = false;		/*if current run-level fails, we ant to set back to previous state*/
	
	ATM_XERR_GO(CarmanRunLevelStateCurrent == CarmanRunLevelStateLast);
	
	CarmanHandle = comp_handle;
	is_reset_level_needed = true;
	
	switch (run_level_request)
	{
    case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
		CarmanRunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_INIT;
		
		status = RunLevelRequestInitialise();
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
        break;
		
    case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
		CarmanRunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE;
		
		status = RunLevelRequestPrepare();
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));     
        break; 
		
    case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:
		CarmanRunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE;
		
		status = RunLevelRequestActive();
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));     
        break;
		
    case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
		CarmanRunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_PVR;
		
		status = RunLevelRequestPVR();
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
        break;

    case E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER:
		CarmanRunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER;

		status = RunLevelRequestLowPower();
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
        break;

    case E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY:
		CarmanRunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY;
		
		status = RunLevelRequestStandby();
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		break;
		
    case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
		CarmanRunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN;
		
		status = RunLevelRequestShutdown();
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
        break;
		
		default:
            ATM_ASSERT_ZERO("Unknown run level request type");
            status = ATM_STATUS_NOT_SUPPORTED;
            break;
	}

	ATM_EXIT_POINT	
	if ((!SYSTEM_STATUS_IS_OK(status)) && (is_reset_level_needed == true))
	{
		/*reset current  run-level state to last state*/
		CarmanRunLevelStateCurrent = CarmanRunLevelStateLast;
	}
	
	return status;
}

/*===========================================================================*/
static void CARMAN_ReceiveMessage(const ATMLIB_MSG * msg)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ReceiveMessage)
	
    switch(msg->msg_class)
    {
	case E_CARMAN_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST:
		CARMAN_RunLevelRequestChange((ATM_RUN_LEVEL_REQUEST_STATE)msg->type);
		break;

    case E_CARMAN_MSG_CLASS_MHC_LISTENER:
        CARMAN_ML_HandleMessage(msg);
        break;

	case E_CARMAN_MSG_CLASS_MGR:
        CARMAN_MGR_HandleMessage(msg);
        break;

    case E_CARMAN_MSG_CLASS_SCD_LISTENER:
        CARMAN_ML_HandleMessage(msg);
        break;

    default:
		ATM_LOG_WARNING_1("Unknown message class: %d", msg->msg_class);
        break;
    }
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_Lock(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = SYSTEMUTIL_THR_MutexLock(&CarmanMutex);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS CARMAN_Unlock(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = SYSTEMUTIL_THR_MutexUnlock(&CarmanMutex);

	return status;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
 static SYSTEM_STATUS RunLevelRequestInitialise(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestInitialise)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    /*char versionString[COMPONENT_MAX_VERSION_STRING_LENGTH + 1];*/
    ATMLIB_MSG msg;
	static SYSTEMUTIL_CTX_Context 		CarmanContext;   /*context need for mutex creation*/

    /* Check run level */
	ATM_XERR_CHECK_RAISE( (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_NONE) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN),
						  status, ATM_STATUS_NOT_SUPPORTED);

	ATM_LOG_LOW_REPORT_0("Start the Carman task");
	status = ATMLIB_OS_WL_CreateThread(E_ATMLIB_COMP_ID_CARMAN, CARMAN_Main);
	ATM_XERR_AB_P(status, ATM_STATUS_OK);

	status = ATMLIB_OS_WL_GetContext(E_ATMLIB_COMP_ID_CARMAN, &CarmanContext);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));


	status = SYSTEMUTIL_THR_MutexInit (&CarmanMutex, NULL, CarmanContext);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*send msg*/
    msg.msg_class = E_CARMAN_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_INIT;
	
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
	return ((status == ATM_STATUS_OK) ? CARMAN_STATUS_ASYNC : CARMAN_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestPrepare(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestPrepare)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATMLIB_MSG msg;
   
    /*check run level*/
	ATM_XERR_CHECK_RAISE( (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_INIT),
							status, ATM_STATUS_NOT_SUPPORTED);

    /*send msg*/
    msg.msg_class = E_CARMAN_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
    
    ATM_EXIT_POINT
	return ((status == ATM_STATUS_OK) ? CARMAN_STATUS_ASYNC : CARMAN_STATUS_ERROR);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestActive(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestActive)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATMLIB_MSG msg;

    /*check run level*/
	ATM_XERR_CHECK_RAISE( (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);
    
     /*send msg*/
    msg.msg_class = E_CARMAN_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
	return ((status == ATM_STATUS_OK) ? CARMAN_STATUS_ASYNC : CARMAN_STATUS_ERROR);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestPVR(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestPVR)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATMLIB_MSG msg;

    /*check run level*/
	ATM_XERR_CHECK_RAISE( (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY),
						  status, ATM_STATUS_NOT_SUPPORTED);
     /*send msg*/
    msg.msg_class = E_CARMAN_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_PVR;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
	return ((status == ATM_STATUS_OK) ? CARMAN_STATUS_ASYNC : CARMAN_STATUS_ERROR);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestLowPower(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestLowPower)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATMLIB_MSG msg;

    /*check run level*/
	ATM_XERR_CHECK_RAISE( (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);
     /*send msg*/
    msg.msg_class = E_CARMAN_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
	return ((status == ATM_STATUS_OK) ? CARMAN_STATUS_ASYNC : CARMAN_STATUS_ERROR);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestStandby(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestStandby)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATMLIB_MSG msg;

    /*check run level*/
	/* Check run level */
	ATM_XERR_CHECK_RAISE( (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);
     /*send msg*/
    msg.msg_class = E_CARMAN_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
	return ((status == ATM_STATUS_OK) ? CARMAN_STATUS_ASYNC : CARMAN_STATUS_ERROR);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestShutdown(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestShutdown)

    SYSTEM_STATUS status = ATM_STATUS_OK;
	ATMLIB_MSG msg;
    
	/*check run level*/
	ATM_XERR_CHECK_RAISE( (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER) ||
						  (CarmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);

    /*send msg*/
    msg.msg_class = E_CARMAN_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    /* terminate the Campman task */
	status = ATMLIB_OS_WL_TerminateThread(E_ATMLIB_COMP_ID_CARMAN);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);


    ATM_EXIT_POINT
	return ((status == ATM_STATUS_OK) ? CARMAN_STATUS_ASYNC : CARMAN_STATUS_ERROR);
}
/*---------------------------------------------------------------------------*/
static void CARMAN_RunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_RunLevelRequestChange)
 	
	switch (run_level_request)
	{
    case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
	case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
	case E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY:
	case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
	case E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER:
		(void)CarmanModulesRunLevelRequest(run_level_request);
		break;
		
    case E_ATM_RUN_LEVEL_REQUEST_STATE_NONE:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_LAST:		
		default:
		ATM_LOG_WARNING_1("Wrong run level request[%d]", run_level_request);
            break;
	}
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CarmanModulesRunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
	ATM_DEBUG_DEFINE_FUNC(CarmanModulesRunLevelRequest)

    SYSTEM_STATUS status = ATM_STATUS_OK;
	ATMLIB_MSG msg;

	/*call to all modules are syncrounous*/
	CARMAN_ParserRunLevelRequest(run_level_request);
		
	status = CARMAN_MgrRunLevelRequest(run_level_request);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "CARMAN Mgr RunLevel failed:[%d]", status);	
	
	status = CARMAN_ML_RunLevelRequest(run_level_request); 
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "MHC listener failed:[%d]", status);	
				
	ATM_EXIT_POINT
	
	if (run_level_request == E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN)
	{
		/*send message to abort task loop*/
   		msg.msg_class = E_CARMAN_MSG_CLASS_RUN_LEVEL_REQUEST_SHUTDOWN;
		(void)ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
	}
	
	/*send status as parameter - in order to pass on errors to atm*/
	NotifyRunLevelRequestChange(run_level_request, status);
		
	return status;
}
/*---------------------------------------------------------------------------*/
static void NotifyRunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE run_level_request,
												 SYSTEM_STATUS status)
{
	ATM_DEBUG_DEFINE_FUNC(NotifyRunLevelRequestChange)

    if(CarmanHandle != ATM_INVALID_COMP_HANDLE)
	{
		/*store last state*/
		CarmanRunLevelStateLast = run_level_request;
		ATMLIB_NotifyRunLevelChanged(run_level_request, CarmanHandle, ATM_STATUS_OK);
	}
	else
	{
		ATM_LOG_ERROR_0("CarmanHandle invalid");
	}
}
/*---------------------------------------------------------------------------*/
/*
static void *CarmanMalloc( uint32_t size )
{
  return MEMMAN_API_AllocStaticP(CARMAN_MEMMAN_GetCarmanMemoryPoolHandle(), size);
}

static SYSTEM_STATUS CarmanFree( void *ptr )
{
  return MEMMAN_API_FreeStaticP(CARMAN_MEMMAN_GetCarmanMemoryPoolHandle(), ptr);
}

static int CarmanPrintMsg(char *msg )
{
  ATM_DEBUG_DEFINE_FUNC(AtmPrintMsg)
  ATM_LOG_LOW_REPORT_1("%s", msg);
  return 0;
}

static int CarmanPrintError(char *msg)
{
  ATM_DEBUG_DEFINE_FUNC(AtmPrintError)
  ATM_LOG_ERROR_1("%s", msg);
  return 0;
}
*/
/*---------------------------------------------------------------------------*/ 
 static void* CARMAN_Main(void* data)
{
  	ATM_DEBUG_DEFINE_FUNC(CARMAN_Main)
	
	SYSTEM_STATUS status = ATM_STATUS_OK;
    ATMLIB_MSG msg;
	bool loop = true;

	ATM_LOG_LOW_REPORT_0("Start running CARMAN main...");
		
	/* task's main message loop */
    while (loop == true)
	{
        /* Get a message from the queue */
		status = ATMLIB_OS_WL_GetMsg(E_ATMLIB_COMP_ID_CARMAN, &msg);
		ATM_ASSERT(status == ATM_STATUS_OK);

		if (msg.msg_class == E_CARMAN_MSG_CLASS_RUN_LEVEL_REQUEST_SHUTDOWN)
		{
			loop = false;
		}
		else
		{
			CARMAN_ReceiveMessage(&msg);
		}
    }
    
	/*destroy mutex*/
	ATM_LOG_LOW_REPORT_0("Destroy carman mutex");  
	status = SYSTEMUTIL_THR_MutexDestroy(&CarmanMutex);
    
	ATM_LOG_LOW_REPORT_0("Abort CARMAN loop...");  

	return NULL;
}
