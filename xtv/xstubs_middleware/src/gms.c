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
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "gms_version.h"
#include "gms_common.h"
#include "gms_test_support.h"
#include "xt_t048.h"
#include "xporting.h"
#include "xtvfsapi.h"
#include "gms_time.h"
#include "xmwinit.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(GMS)
XDEBUG_DEFINE_FILE(__FILE__, GMS)

/* XTV main process definitions */
#define ILLEGAL_TASK_HANDLE			0 /* This should be defined in the Xporting */
#define GMS_TASK_NAME				"GMS"  /* control task */
#define GMS_TASK_PRIORITY			X_NDS_OS_PRIORITY_70
#define GMS_STACK_SIZE				(1024*8)	//2048
#define GMS_MAX_MSGS_IN_QUEUE		30
#define GMS_MSG_SIZE				sizeof(XMSG)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* version string for WHAT.COM */
static const char *GMS_VersionString = XTVSER_VERSION_STRING("GENERAL_MIDDLEWARE_STUBS", GMS_VERSION);
const char *OCP_VersionString = "OCP_NONE";

static XULONG	 TaskHandle = ILLEGAL_TASK_HANDLE;

static GMS_INIT_FUNC		InitFunc = NULL;
static GMS_HANDLE_MSG_FUNC	Dispatchers[GMS_MAX_HANDLE_MSG_FUNCTIONS];
static XUSHORT				NumOfDispatchers = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void GMS_main(_in_ void *pData);
PRVFUNC XBOOL GMS_XTVServicesMWHook(_in_ XMSG *msg);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifdef GMS_IN_COMPONENT_MODE
/*===========================================================================*/
PUBFUNC void GMS_Init(void)
{
	XDEBUG_DEFINE_FUNC(GMS_Init)
	int task_state;

	XDEBUG_LOW_REPORT_0(0u, "Component Mode, Start");
	GMS_TIME_Init();

	XDEBUG_LOW_REPORT_0(0u, "*** Create the GMS task ***");
	task_state = X_NDS_OS_CreateProcess(GMS_TASK_NAME,
										GMS_main,
										GMS_TASK_PRIORITY,
										GMS_STACK_SIZE,
										GMS_MAX_MSGS_IN_QUEUE,
										GMS_MSG_SIZE,
										&TaskHandle);
	XERR_AB_P(task_state, X_NDS_OS_STATUS_OK);

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_0(0u, "Init Complete");
}

/*===========================================================================*/
PUBFUNC void GMS_RegisterInitFunc(_in_ GMS_INIT_FUNC init_func)
{
	InitFunc = init_func;
}

/*===========================================================================*/
PUBFUNC void GMS_RegisterDispatcherFunc(_in_ GMS_HANDLE_MSG_FUNC dispatcher)
{
	XDEBUG_DEFINE_FUNC(GMS_RegisterDispatcherFunc)
	
	XERR_AB(NumOfDispatchers < GMS_MAX_HANDLE_MSG_FUNCTIONS);
	Dispatchers[NumOfDispatchers] = dispatcher;
	NumOfDispatchers++;
	
	XDEBUG_EXIT_POINT;
}

/*===========================================================================*/
XSTATUS XTVServicesMWSendMsg (XMSG *msg)
{
    #ifdef RCM_TESTS
        RCM_ReceiveMessage(msg);
    #else    
    /* Not in GMS_IN_COMPONENT_MODE this function will be implemented in the xmwinit.c */	
	GMS_SendMessage((XMSG *)msg);	
    #endif
	return(XSTATUS_OK);
}

#else
/*===========================================================================*/
void main(void)
{
	XDEBUG_DEFINE_FUNC(main)
	int			task_state;
	void		*Semaphore = NULL;	
	XTVFSSTATUS xtvfs_status;

	printf("  Tree Mode, Start  \n");
	printf("--------------------\n\n");

	InitFunc = XTVServicesMWRun;
	Dispatchers[0] = GMS_XTVServicesMWHook;
	NumOfDispatchers = 1;

	GMS_TIME_Init();

	printf("*** Call: XTVFS_Init ***\n");
	xtvfs_status = XTVFS_Init();
	XERR_AB_P(xtvfs_status, XTVFS_SUCCEED);

	printf("*** Create the GMS task ***\n");
	task_state = X_NDS_OS_CreateProcess(GMS_TASK_NAME,
										GMS_main,
										GMS_TASK_PRIORITY,
										GMS_STACK_SIZE,
										GMS_MAX_MSGS_IN_QUEUE,
										GMS_MSG_SIZE,
										&TaskHandle);
	XERR_AB_P(task_state, X_NDS_OS_STATUS_OK);

	X_NDS_OS_CreateSemaphore(&Semaphore, 0);
	X_NDS_OS_RequestSemaphore(Semaphore);	/* lock the main task */

	XDEBUG_EXIT_POINT;
	printf("\t--- EXIT ---\n");
}
#endif GMS_IN_COMPONENT_MODE

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC const char* GMS_GetVersionString()
{
	return(GMS_VersionString);
}

/*===========================================================================*/
PUBFUNC void GMS_SendMessage(_in_ XMSG *msg)
{
	XDEBUG_DEFINE_FUNC(GMS_SendMessage)
	int	 task_state = X_NDS_OS_STATUS_OK;
	
	task_state = X_NDS_OS_Send_MessageEx(TaskHandle, msg, GMS_MSG_SIZE);
	XDEBUG_CHECK_P(task_state, X_NDS_OS_STATUS_OK);
	XDEBUG_ASSERT (task_state == X_NDS_OS_STATUS_OK);	
}

/*****************************************************************************/
/***********************	Test support functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS GMS_SetTimeMode(_in_ int time_mode)
{
	return(GMS_TIME_SetTimeMode(time_mode));
}

/*===========================================================================*/
PUBFUNC void GMS_TimeJumpForward(_in_ int sec, _in_ int milli)
{
	GMS_TIME_TimeJumpForward(sec, milli);
}

/*****************************************************************************/
PUBFUNC void GMS_ResetDispatcherCount() {
	NumOfDispatchers=0;
}
/***********************	common stub functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void XPSC_DBG_On (_in_ int on)
{
	XDEBUG_DEFINE_FUNC(XPSC_DBG_On)
	XDEBUG_LOW_REPORT_0(0u, "Do Nothing");
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief This is the main function of this task
    @param[in] pData not used
    @return none
*/
PRVFUNC void GMS_main(_in_ void *pData)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GMS_main)
    XMSG		msg;
    int			task_state;
	int			i;
	XBOOL		is_handled;
	
	printf("*** Run GMS task ***\n");
	
	/* Wait till the task is ready */
	while (TaskHandle == ILLEGAL_TASK_HANDLE)
    {
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()/2);		/* sleep for half second */
	}

	printf("*** Init XTV ***\n");	
	printf("\n*** Call: XTVServicesMWRun ***\n\n");
	if (InitFunc != NULL)
	{
		InitFunc();
	}

    /* This is the task's main message loop */
    while ( XTRUE )
	{
		task_state = X_NDS_OS_Get_MessageEx(TaskHandle, (void *)&msg, sizeof(XMSG));
		XERR_AB_P(task_state, X_NDS_OS_STATUS_OK);
		i = 0;
		is_handled = XFALSE;
		while ( (i < GMS_MAX_HANDLE_MSG_FUNCTIONS) && (is_handled == XFALSE) )
		{
			if (Dispatchers[i] != NULL)
			{
				is_handled = Dispatchers[i](&msg);
			}
			i++;
		}
	}

	XDEBUG_EXIT_POINT;
	printf("  Tree Mode, End  \n");
	printf("------------------\n");
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL GMS_XTVServicesMWHook(_in_ XMSG *msg)
{
	XTVServicesMWHook(msg);
	return(XTRUE);
}

