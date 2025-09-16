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
#include "xarcman_version.h"
#include "xarcman_common.h"
#include "x37_arcman.h"
#include "xarchiveman.h"
#include "xarcman_fsm.h"
#include "xarcman_benchmark.h"
#include "bgtask.h"
#include "fsm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(XARC)
XDEBUG_DEFINE_FILE(__FILE__, XARC)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* version string for WHAT.COM */
static const char *XARCMAN_VersionString = XTVSER_VERSION_STRING("XARCHIVEMAN", XARCHIVEMAN_VERSION);

static XCATHANDLE XARCMAN_CatHandle = XCATHANDLE_ILLEGAL; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XARCMAN_RunTest(_in_ XULONG test_number);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_Init(void)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_Init)
	XSTATUS	status;

	status = XDEBUG_REGISTER(XARC, XTRUE, NORMAL_DEBUG, XARCMAN_VersionString, (XDEBUG_UNIT_TEST)XARCMAN_RunTest);
	if (status != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "XDEBUG_REGISTER failed (status = %d)", status);
	}

	return(XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_Run(void)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_Run)
	XSTATUS	status;

	XDEBUG_LOW_REPORT_0(0u, "start");

	status = XCATALOG_Open(&XARCMAN_CatHandle, (XUCHAR *)"XARCMAN");
	XERR_AB_P(status, XSTATUS_OK);

	status = XCATALOG_FilterSortType(XARCMAN_CatHandle, E_XFILTER_EPG_ALL, E_XSORT_ALPHABETICALLY);
    XERR_AB_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_Start(void)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_Start)

	XSTATUS	status = XSTATUS_OK;

	XDEBUG_LOW_REPORT_0(0u, "start");
	XARCMAN_FSM_Init();		/* Init the Archive Manager FSM */

	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_Term(void)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_Term)

	XSTATUS	status;

	XDEBUG_LOW_REPORT_0(0u, "start");
	status = XCATALOG_Close(XARCMAN_CatHandle);
	XERR_AB_P(status, XSTATUS_OK);
	XARCMAN_CatHandle = XCATHANDLE_ILLEGAL;

	XARCMAN_FSM_Term();

	XDEBUG_EXIT_POINT;
	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_ReceiveMessage(_in_ XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_ReceiveMessage)
	XSTATUS	status = XSTATUS_PARAM_ERROR;

	XERR_GO_P(pMsg->XCLASS, BGTASK_MSG_CLASS_XARCHIVEMAN);
	status = XSTATUS_OK;
	switch (pMsg->XTYPE)
	{
		case E_XARCMAN_MSG_TYPE_FSM_NOTIFY:
			status = XARCMAN_FSM_HandleNotify(pMsg);
			break;

		case E_XARCMAN_MSG_TYPE_FSM_RUN_TEST:
			XARCMAN_BENCHMARK_RunTest(pMsg->info.s[0]);
			break;

		default:
			XDEBUG_WARNING_1(0u, "Message type %d no allowed", pMsg->type);
			status = XSTATUS_PARAM_ERROR;
            break;
	}

	XDEBUG_EXIT_POINT;
	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_SendMessage(_in_ XUSHORT type, 
									_in_ XUSHORT notify)
{	
	XDEBUG_DEFINE_FUNC(XARCMAN_SendMessage)

	XSTATUS	status;
	XMSG	msg;

	msg.XCLASS = BGTASK_MSG_CLASS_XARCHIVEMAN; 
	msg.XTYPE  = type;
	msg.info.s[0] = notify;

	status = BGTASK_SendMessage(&msg);

	return(status);
}

/*===========================================================================*/
PUBFUNC XCATHANDLE XARCMAN_GetCatalogHandle(void)
{
	return(XARCMAN_CatHandle);
}

/*****************************************************************************/
/***********************		X37 functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_RequestArchiving(_in_ XPROGRAM_ID 			prog_id,
										 _in_ XARCMAN_REQUEST_TYPE 	req_type)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_RequestArchiving)

	XPROGHANDLE prog_handle;
	XULONG		arc_status;
	XSTATUS		status;


	XDEBUG_LOW_REPORT_2(0u, "[prog_id:%d] Request type - %d", prog_id, req_type);
	XERR_GO( (req_type > E_XARCMAN_REQUEST_TYPE_UNDEF) && (req_type < E_XARCMAN_REQUEST_TYPE_LAST) );

	status = XCATALOG_FindById (XARCMAN_CatHandle, &prog_handle, prog_id);
	XERR_GO_P(status, XSTATUS_OK);
	arc_status = (req_type == E_XARCMAN_REQUEST_TYPE_ARCHIVE) ? E_XCATALOG_ARCHIVE_STATUS_WAIT_TO_BE_ARCHIVED :
																E_XCATALOG_ARCHIVE_STATUS_WAIT_TO_BE_RETRIEVED;
	status = XCATALOG_SetPropLong(XARCMAN_CatHandle, prog_handle, E_XCATALOG_PROP_ARCHIVE_STATUS, arc_status);
	XERR_GO_P(status, XSTATUS_OK);

	status = XARCMAN_SendMessage(E_XARCMAN_MSG_TYPE_FSM_NOTIFY, E_XARCMAN_NOTIFY_NEW_REQUEST); 
	XERR_GO_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_GetArchivingInfo(_in_  XPROGRAM_ID 				prog_id,
										 _out_ XARCMAN_ARCHIVING_INFO 	*info)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_GetArchivingInfo)

	XPROGHANDLE prog_handle;
	XULONG		arc_status;
	XSTATUS		status;


	status = XCATALOG_FindById (XARCMAN_CatHandle, &prog_handle, prog_id);
	XERR_GO_P(status, XSTATUS_OK);
	status = XCATALOG_GetPropLong(XARCMAN_CatHandle, prog_handle, E_XCATALOG_PROP_ARCHIVE_STATUS, &arc_status);
	XERR_GO_P(status, XSTATUS_OK);

	switch (arc_status)
	{
		case E_XCATALOG_ARCHIVE_STATUS_UNDEF:
	info->archive_status		 = arc_status;
			info->actual_program_size	 = 0;
			info->estimated_program_size = 0;
			break;

		case E_XCATALOG_ARCHIVE_STATUS_AVAILABLE:
		case E_XCATALOG_ARCHIVE_STATUS_ARCHIVED:
			status = XCATALOG_GetProgramSize(XARCMAN_CatHandle, prog_handle, &info->actual_program_size);
			XERR_GO_P(status, XSTATUS_OK);
			info->estimated_program_size = info->actual_program_size;	
			info->archive_status		 = arc_status;
			break;

		case E_XCATALOG_ARCHIVE_STATUS_WAIT_TO_BE_ARCHIVED:
		case E_XCATALOG_ARCHIVE_STATUS_WAIT_TO_BE_RETRIEVED:
			status = XCATALOG_GetProgramSize(XARCMAN_CatHandle, prog_handle, &info->estimated_program_size);
			XERR_GO_P(status, XSTATUS_OK);
			info->actual_program_size	 = 0;	
			info->archive_status		 = arc_status;
			break;

		case E_XCATALOG_ARCHIVE_STATUS_ARCHIVING:
		case E_XCATALOG_ARCHIVE_STATUS_RETRIEVING:
			status = XARCMAN_FSM_GetTransferringInfo(prog_handle, info);
			XERR_GO_P(status, XSTATUS_OK);
			break;

		default:
			XDEBUG_WARNING_1(0u, "Archive status %d no allowed", arc_status);
			break;
	}

	XDEBUG_EXIT_POINT;
	return(status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief run a certain test on the archive manager
    @param[in] test_id the test id
    @return None 
*/
PRVFUNC void XARCMAN_RunTest(_in_ XULONG test_number)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XARCMAN_RunTest)

	XDEBUG_LOW_REPORT_1(0u, "Run test number %d", test_number);
  
	XARCMAN_SendMessage(E_XARCMAN_MSG_TYPE_FSM_RUN_TEST, test_number);
}


