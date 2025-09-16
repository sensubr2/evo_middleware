/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Contains API to FileCopy component.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "xdebug_ng.h"
#include "fsm.h"
#include "xfc_fsm.h"
#include "xfc_api.h"
#include "xfc_common.h"
#include "xporting.h"
#include "xfc_version.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* file name for debug prints */

XDEBUG_DEFINE_VAR(XFC)
XDEBUG_DEFINE_FILE(__FILE__, XFC)

#define ILLEGAL_TASK_HANDLE 0 /* This should be defined in the Xporting */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* version string for WHAT.COM */
extern const char *XFC_VersionString = XTVSER_VERSION_STRING(XFC_COMPONENT_STR, XFC_VERSION);

static int XfcTaskHandle = ILLEGAL_TASK_HANDLE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XfcTaskMain( _in_ void* pReserved);
PRVFUNC void XfcRunTest(_in_ XULONG test_number);

/*****************************************************************************\
  \Functions
\*****************************************************************************/

PUBFUNC XFC_STATUS XFC_Init(void){
	
	XDEBUG_DEFINE_FUNC(XFC_Init)
	
	static XBOOL is_initialized = XFALSE; /* Whether XFC module was initialized */
	int task_handle;
	int stat = X_NDS_OS_STATUS_OK;
	
	XDEBUG_REGISTER(XFC, XTRUE, NORMAL_DEBUG, XFC_VersionString, (XDEBUG_UNIT_TEST)XfcRunTest);
	
	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Start.");
	
	if (is_initialized == XFALSE) {
		is_initialized = XTRUE;
	} else {
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR, "XFC already initialized");
		return XFC_STATUS_OK;
	}
	
	/* create xfc task */
    stat = X_NDS_OS_CreateProcess ("XFC_TASK",
		XfcTaskMain,
		X_NDS_OS_PRIORITY_81 /*NDS_OS_PRIORITY_15*/,
		XFC_TASK_STACK_SIZE,
		XFC_TASK_QUEUE_SIZE, /* No Of items in Q */
		sizeof (XMSG), /* Size of Item */
		&task_handle);
	
	if (stat != X_NDS_OS_STATUS_OK) {
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR, "Error in creating process!");
		return XFC_STATUS_ERROR;
	}
	
	XfcTaskHandle = task_handle;

	return XFC_STATUS_OK;

}

/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_Term(void){
	XDEBUG_DEFINE_FUNC(XFC_Term)

	int i;

	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Stub.");

	// stop current sessions and send notifications to clients?
	// terminate process?

	RFS_Terminate();

	return XFC_STATUS_OK;
}
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_ReceiveMessage(_in_ XMSG *msg){
	XDEBUG_DEFINE_FUNC(XFC_ReceiveMessage)

	XFC_INPUT input;
	XFC_HANDLE handle;
	XFC_SESSION *xfc_sesion;

	handle = (XFC_HANDLE)msg->info.l[0];
	xfc_sesion = XfcGetXFCSession(handle);
	if (!xfc_sesion)
	{
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR, "Active session for fc_handle=%d is not found", handle);
		return XFC_STATUS_ERROR;
	}
  
  //if (pTrec->num_messages-- < 0)
  //{
  //  OCP_LOG_ERROR_1("[%s] Message underflow detected. Should be impossible", pTrec->pipeName_);
  //}
  
	input = (XFC_INPUT)(msg->info.l[1]);
  
	if (input == E_XFC_INPUT_NONE)
	{
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_WARNING, "E_XFC_INT_ST_NONE is received.");
		return XFC_STATUS_OK;
	}
  
	XDEBUG_LOW_REPORT_2(XDEBUG_LEVEL_HIGH_REPORT,"[%s] Input is: %s", xfc_sesion->fsm_data.name, XfcFsmInputToString(input));

	// call FSM_Input to appropriate FSM
	FSM_Input(xfc_sesion->fsm_data.XfcFsm, input);
	
	return XFC_STATUS_OK;
	
}
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_SendMessage(_in_ XMSG *msg){
	XDEBUG_DEFINE_FUNC(XFC_SendMessage)
	
	XFC_STATUS stat = XFC_STATUS_ERROR;
	int     os_state    = X_NDS_OS_STATUS_OK;
	
	if ( XfcTaskHandle != ILLEGAL_TASK_HANDLE)
    {
        os_state = X_NDS_OS_Send_MessageEx(XfcTaskHandle, msg, sizeof(XMSG));
        XERR_OK_GO(os_state);
		stat = XFC_STATUS_OK;
    }
	else
	{
		XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_ERROR,"Process is not initialized!!!");
		return stat;
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_ERROR,"Error sending message to the task queue!");
	return stat;

}

PRVFUNC void XfcTaskMain( _in_ void* pReserved)
{
    XDEBUG_DEFINE_FUNC(XfcTaskMain)
	
    int     task_state;
    XMSG    msg;
	
    /* Wait till the task is ready */
    while (XfcTaskHandle == ILLEGAL_TASK_HANDLE)
    {
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}

	/* Init xfc modules */
	XfcInitAPI();
	RFS_Init();

    /* This is the task's main message loop */
    while ( XTRUE )
	{
        /* Get a message from the queue */
        task_state = X_NDS_OS_Get_MessageEx(XfcTaskHandle, (void *)&msg, sizeof(XMSG));
        XERR_OK_GO(task_state);
		
        /* Process the message */
        XFC_ReceiveMessage(&msg);
        
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_0(0u, "ERROR in the main task!!!");
	
}

/*---------------------------------------------------------------------------*/
/** @brief run a certain test on the archive manager
    @param[in] test_id the test id
    @return None 
*/
PRVFUNC void XfcRunTest(_in_ XULONG test_number)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XfcRunTest)

	static XFC_HANDLE fc_handle = XFC_ILLEGAL_HANDLE;
	XFC_FOLDER_LOCATOR src;
	XFC_FOLDER_LOCATOR dest;
	XFC_DATA data;

	XDEBUG_LOW_REPORT_1(0u, "Run test number %d", test_number);

	// fill src
	src.folder_type = RFS_FOLDER;
	o_strcpy(&(src.folder_name.rfs_folder[0]), "src");

	// fill dest
	dest.folder_type = XTVFS_FOLDER;
	o_strcpy(&(dest.folder_name.xtvfs_folder[0]), "dest");

	switch(test_number) {
	case 1:
		XFC_CreateFolderCopySession(&fc_handle, NULL, NULL);
		break;
	case 2:
		XFC_SetSrcFolder(fc_handle, &src);
		break;
	case 3:
		XFC_SetDestFolder(fc_handle, &dest);
		break;
	case 4:
		XFC_StartFolderCopy(fc_handle);
		break;
	case 5:
		XFC_GetCopyDataInfo(fc_handle, &data);
		break;
	case 6:
		XFC_StopFolderCopy(fc_handle);
		break;
	case 7:
		XFC_ReleaseFolderCopySession(fc_handle);
		break;
	default:
		break;
	}
  
	return;
}
