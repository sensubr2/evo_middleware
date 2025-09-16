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
#include "xarcman_common.h"
#include "xarcman_fsm.h"
#include "fsm.h"
#include "xfc_api.h"
#include "xt_t048.h"
#include "rfs_wrapper.h"
#include "xi64api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XARC)

typedef struct XARCMAN_SESSION_
{
	XHANDLE					fsm;
	XFC_HANDLE				xfc_handle;

	XPROGHANDLE				prog_handle;
	XCATALOG_ARCHIVE_STATUS	archive_status; 
} XARCMAN_SESSION;



/*****************************************************************************\
  \Archive Manager FSM
\*****************************************************************************/

/* FSM States */
typedef enum XARCMAN_FSM_STATE_ {
  E_XARCMAN_FSM_STATE_IDLE = 0,
  E_XARCMAN_FSM_STATE_GET_FIRST_EVENT,
  E_XARCMAN_FSM_STATE_COPY_START,
  E_XARCMAN_FSM_STATE_COPYING,
  E_XARCMAN_FSM_STATE_COPY_END
} XARCMAN_FSM_STATE;

/* FSM inputs */
typedef enum XARCMAN_FSM_INPUT_ {
  E_XARCMAN_FSM_INPUT_NULL = 0,
  E_XARCMAN_FSM_INPUT_NEW_REQUEST,
  E_XARCMAN_FSM_INPUT_NO_MORE_REQUESTS,
  E_XARCMAN_FSM_INPUT_START_TRANSFERRING_EVENT,
  E_XARCMAN_FSM_INPUT_TRANSFERRING,
  E_XARCMAN_FSM_INPUT_COMPLETE_TRANSFER,
  E_XARCMAN_FSM_INPUT_DONE
} XARCMAN_FSM_INPUT;

/* FSM Actions */
PRVFUNC void XARCMAN_FsmActionGetFirstRequest(_in_ XARCMAN_SESSION *this);
PRVFUNC void XARCMAN_FsmActionStartCopy(_in_ XARCMAN_SESSION *this);
PRVFUNC void XARCMAN_FsmActionEndCopy(_in_ XARCMAN_SESSION *this);

/* FSM definition */
#define E(w,x,y,z) {w,x,y,z,#w,#x}	/* Use this macro for make array of FSM_ENTRY */
static FSM_ENTRY ArcmanFsmEntries[] = {
 E(	E_XARCMAN_FSM_STATE_IDLE,						/* Current State */
	E_XARCMAN_FSM_INPUT_NEW_REQUEST,				/* Input */	
	E_XARCMAN_FSM_STATE_GET_FIRST_EVENT,			/* New State */
	(FSM_ACTION)XARCMAN_FsmActionGetFirstRequest),	/* Action */

 E(	E_XARCMAN_FSM_STATE_GET_FIRST_EVENT,			/* Current State */
	E_XARCMAN_FSM_INPUT_START_TRANSFERRING_EVENT,	/* Input */
	E_XARCMAN_FSM_STATE_COPY_START,					/* New State */
	(FSM_ACTION)XARCMAN_FsmActionStartCopy),		/* Action */

 E(	E_XARCMAN_FSM_STATE_GET_FIRST_EVENT,			/* Current State */
	E_XARCMAN_FSM_INPUT_NO_MORE_REQUESTS,			/* Input */	
	E_XARCMAN_FSM_STATE_IDLE,						/* New State */
	NULL),											/* Action */

 E(	E_XARCMAN_FSM_STATE_COPY_START,					/* Current State */
	E_XARCMAN_FSM_INPUT_TRANSFERRING,				/* Input */
	E_XARCMAN_FSM_STATE_COPYING,					/* New State */
	NULL),											/* Action */

 E(	E_XARCMAN_FSM_STATE_COPYING,					/* Current State */
	E_XARCMAN_FSM_INPUT_COMPLETE_TRANSFER,			/* Input */
	E_XARCMAN_FSM_STATE_COPY_END,					/* New State */
	(FSM_ACTION)XARCMAN_FsmActionEndCopy),			/* Action */

 E(	E_XARCMAN_FSM_STATE_COPY_END,					/* Current State */
	E_XARCMAN_FSM_INPUT_DONE,						/* Input */
	E_XARCMAN_FSM_STATE_GET_FIRST_EVENT,			/* New State */
	(FSM_ACTION)XARCMAN_FsmActionGetFirstRequest)	/* Action */
};

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XARCMAN_SESSION XarcmanSession; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS CallbackFileCopyStatusNotify(_in_ XFC_HANDLE fc_handle, 
											 _in_ XFC_DATA	 *fc_data, 
											 _in_ void		 *priv_data);

PRVFUNC void SendNotify(_in_ XUSHORT notify);
PRVFUNC XSTATUS GetFirstProg(_out_ XPROGHANDLE *prog_handle);
PRVFUNC XSTATUS StartFolderCopy(_in_out_ XARCMAN_SESSION *this);

PRVFUNC XSTATUS DeleteOldDirectoryFromStb(_in_ XUCHAR *file_name);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XARCMAN_FSM_Init(void)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_FSM_Init)
	FSM_INIT fsm_init;

	XDEBUG_LOW_REPORT_0(0u, "start");

	/* create the finite state machine */
  	memset( &fsm_init, 0, sizeof(FSM_INIT) );
	strcpy( (char*)fsm_init.name, "ARCHIVING_FSM" );	
	fsm_init.num_entries		= XELEMENTS(ArcmanFsmEntries);
	fsm_init.entries			= ArcmanFsmEntries;
	fsm_init.data				= (void *) (&XarcmanSession);

	memset( &XarcmanSession, 0, sizeof(XARCMAN_SESSION) );
	XarcmanSession.fsm = FSM_Init(&fsm_init);
	XarcmanSession.xfc_handle = XFC_SESSION_INDEX_ILLEGAL;
}

/*===========================================================================*/
PUBFUNC void XARCMAN_FSM_Term(void)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_FSM_Term)

	XDEBUG_LOW_REPORT_0(0u, "start");
	FSM_Term(XarcmanSession.fsm);
}

/*===========================================================================*/
PUBFUNC void XARCMAN_FSM_PrintDebug(void)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_FSM_PrintDebug)

	XDEBUG_LOW_REPORT_1(0u, "XarcmanSession.fsm            = %d", XarcmanSession.fsm);
	XDEBUG_LOW_REPORT_1(0u, "XarcmanSession.xfc_handle     = %d", XarcmanSession.xfc_handle);
	XDEBUG_LOW_REPORT_1(0u, "XarcmanSession.prog_handle    = %d", XarcmanSession.prog_handle);
	XDEBUG_LOW_REPORT_1(0u, "XarcmanSession.archive_status = %d", XarcmanSession.archive_status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_FSM_HandleNotify(_in_ XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_FSM_HandleNotify)

	XSTATUS	status = XSTATUS_PARAM_ERROR;
	XUSHORT notify;

	XERR_GO_P(pMsg->XTYPE, E_XARCMAN_MSG_TYPE_FSM_NOTIFY);
	XERR_GO( (pMsg->info.s[0] > E_XARCMAN_NOTIFY_FIRST) && (pMsg->info.s[0] < E_XARCMAN_NOTIFY_LAST) );

	notify = ((XUSHORT)pMsg->info.s[0]) - E_XARCMAN_NOTIFY_FIRST + E_XARCMAN_FSM_INPUT_NULL;
	status = FSM_Input(XarcmanSession.fsm, notify);

	XDEBUG_EXIT_POINT;
	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_FSM_GetTransferringInfo(_in_  XPROGHANDLE 				prog_handle,
												_out_ XARCMAN_ARCHIVING_INFO 	*info)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_FSM_GetTransferringInfo)

	XARCMAN_SESSION *this = &XarcmanSession; 
	XFC_STATUS		xfc_status = XFC_STATUS_OK;
	XSTATUS			status = XSTATUS_PARAM_ERROR;
	XFC_DATA		xfc_info;
	XULONG			temp;

	XERR_GO_P(this->prog_handle, prog_handle);
	XERR_GO( (this->archive_status == E_XCATALOG_ARCHIVE_STATUS_ARCHIVING) ||
			 (this->archive_status == E_XCATALOG_ARCHIVE_STATUS_RETRIEVING) );
	status = XSTATUS_OK;

	xfc_status = XFC_GetCopyDataInfo(this->xfc_handle, &xfc_info);
	XERR_GO_P(xfc_status, XFC_STATUS_OK);

	info->archive_status = this->archive_status;
	XI64GetLong(&xfc_info.copied_data_size, &info->actual_program_size,		&temp);
	XI64GetLong(&xfc_info.total_data_size,  &info->estimated_program_size,	&temp);

	XDEBUG_EXIT_POINT;
	status = (xfc_status == XFC_STATUS_OK) ? status : XSTATUS_ERROR;
	return(status);
}

/*****************************************************************************/
/***********************		FSM functions 		   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC void XARCMAN_FsmActionGetFirstRequest(_in_ XARCMAN_SESSION *this)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_FsmActionGetFirstRequest)
	XPROGHANDLE prog_handle;
	XSTATUS		status;

	XDEBUG_LOW_REPORT_0(0u, "start");
	status = GetFirstProg(&prog_handle);
	XERR_GO_P(status, XSTATUS_OK);

	if (prog_handle == XPROGHANDLE_ILLEGAL)
	{
		XDEBUG_LOW_REPORT_0(0u, "There are no more items for transfer");
		SendNotify(E_XARCMAN_NOTIFY_NO_MORE_REQUESTS);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "Start Transferring prog_handle - %d", prog_handle);
		this->prog_handle = prog_handle;
		status = XCATALOG_GetPropLong(XARCMAN_GetCatalogHandle(), 
									  prog_handle,
									  E_XCATALOG_PROP_ARCHIVE_STATUS, 
									  &this->archive_status);
		XERR_GO_P(status, XSTATUS_OK);
		SendNotify(E_XARCMAN_NOTIFY_START_TRANSFERRING_EVENT);
	}

	XDEBUG_EXIT_POINT;
	if (status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Function Failure - status = %d", status);
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XARCMAN_FsmActionStartCopy(_in_ XARCMAN_SESSION *this)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_FsmActionStartCopy)
	XCATHANDLE	cat_handle;
	XSTATUS		status;

	XDEBUG_LOW_REPORT_1(0u, "[prog_handle:%d] start", this->prog_handle);
	status = StartFolderCopy(this);			/* call to file copy */
	XERR_GO_P(status, XSTATUS_OK);

	cat_handle = XARCMAN_GetCatalogHandle();
	this->archive_status = (this->archive_status == E_XCATALOG_ARCHIVE_STATUS_WAIT_TO_BE_ARCHIVED) ?
								E_XCATALOG_ARCHIVE_STATUS_ARCHIVING :
								E_XCATALOG_ARCHIVE_STATUS_RETRIEVING;
	status = XCATALOG_SetPropLong(cat_handle, this->prog_handle, E_XCATALOG_PROP_ARCHIVE_STATUS, this->archive_status);
	XERR_GO_P(status, XSTATUS_OK);

	SendNotify(E_XARCMAN_NOTIFY_TRANSFERRING);

	XDEBUG_EXIT_POINT;
	if (status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Function Failure - status = %d", status);
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XARCMAN_FsmActionEndCopy(_in_ XARCMAN_SESSION *this)
{
	XDEBUG_DEFINE_FUNC(XARCMAN_FsmActionEndCopy)
    XUCHAR			file_name [XFILE_NAME_MAX_LEN];
	XCATHANDLE	cat_handle;
	XFC_STATUS	xfc_status = XFC_STATUS_OK;
	XSTATUS		status;

	XDEBUG_LOW_REPORT_1(0u, "[prog_handle:%d] start", this->prog_handle);
	cat_handle = XARCMAN_GetCatalogHandle();
	status = XCATALOG_GetPropString(cat_handle,	this->prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
	XERR_GO_P(status, XSTATUS_OK);

	xfc_status = XFC_ReleaseFolderCopySession(this->xfc_handle);
	XERR_GO_P(xfc_status, XFC_STATUS_OK);
	this->xfc_handle = XFC_SESSION_INDEX_ILLEGAL;

	if (this->archive_status == E_XCATALOG_ARCHIVE_STATUS_ARCHIVING)
	{
		status = DeleteOldDirectoryFromStb(file_name);
		XERR_GO_P(status, XSTATUS_OK);
		this->archive_status = E_XCATALOG_ARCHIVE_STATUS_ARCHIVED;
	}
	else
	{
		status = XARCMAN_DeleteOldDirectoryFromXsb(file_name);
		XERR_GO_P(status, XSTATUS_OK);
		this->archive_status = E_XCATALOG_ARCHIVE_STATUS_AVAILABLE;
	}

	status = XCATALOG_SetPropLong(cat_handle, this->prog_handle, E_XCATALOG_PROP_ARCHIVE_STATUS, this->archive_status);
	XERR_GO_P(status, XSTATUS_OK);

	SendNotify(E_XARCMAN_NOTIFY_DONE);

	XDEBUG_EXIT_POINT;
	if ( (status != XSTATUS_OK) || (xfc_status != XFC_STATUS_OK) )
	{
		XDEBUG_ERROR_2(0u, "Function Failure - status = %d, xfc_status = %d", status, xfc_status);
	}
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CallbackFileCopyStatusNotify(_in_ XFC_HANDLE fc_handle, 
											 _in_ XFC_DATA	 *fc_data, 
											 _in_ void		 *priv_data)
{
	XDEBUG_DEFINE_FUNC(CallbackFileCopyStatusNotify)
	XSTATUS			status = XSTATUS_PARAM_ERROR;
	XARCMAN_SESSION *this = (XARCMAN_SESSION*)priv_data;

	XERR_GO_P(fc_handle, this->xfc_handle);
	status = XSTATUS_OK;

	if (fc_data->session_status == XFC_SESSION_COMPLETED)
	{
		SendNotify(E_XARCMAN_NOTIFY_COMPLETE_TRANSFER);
	}

	XDEBUG_EXIT_POINT;
	return(status);
}										

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] notify - the message notification  
    @return none  
*/
PRVFUNC void SendNotify(_in_ XUSHORT notify)
/*---------------------------------------------------------------------------*/
{	
	XDEBUG_DEFINE_FUNC(SendNotify)
	XSTATUS		status;

	status = XARCMAN_SendMessage(E_XARCMAN_MSG_TYPE_FSM_NOTIFY, notify);
	XDEBUG_ASSERT(status == XSTATUS_OK);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[out] 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
PRVFUNC XSTATUS GetFirstProg(_out_ XPROGHANDLE *prog_handle)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetFirstProg)
	XCATHANDLE	cat_handle;
	XULONG		progs_num;
	XSTATUS		status;

	*prog_handle = XPROGHANDLE_ILLEGAL;
	cat_handle = XARCMAN_GetCatalogHandle();

	status = XCATALOG_FilterSortType(cat_handle, E_XFILTER_ARCHIVE_REQUESTS, E_XSORT_ARCHIVE_REQUESTS);
    XERR_GO_P(status, XSTATUS_OK);

	status = XCATALOG_GetNumItems(cat_handle, &progs_num);
	XERR_GO_P(status, XSTATUS_OK);

	if (progs_num > 0)
	{
		status = XCATALOG_GetItem(cat_handle, prog_handle, 0);
		XERR_GO_P(status, XSTATUS_OK);
	}

	status = XCATALOG_FilterSortType(cat_handle, E_XFILTER_EPG_ALL, E_XSORT_ALPHABETICALLY);
    XERR_GO_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in, out] this
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
PRVFUNC XSTATUS StartFolderCopy(_in_out_ XARCMAN_SESSION *this)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(StartFolderCopy)
	XFC_FOLDER_LOCATOR	stb_folder_locator;
	XFC_FOLDER_LOCATOR	xsb_folder_locator;
	XCATHANDLE			cat_handle;
	XFC_STATUS			xfc_status;
	XSTATUS				status = XSTATUS_OK;
	
	XDEBUG_LOW_REPORT_0(0u, "start");

	cat_handle = XARCMAN_GetCatalogHandle();
	xfc_status = XFC_CreateFolderCopySession(&this->xfc_handle, 
										 (XFC_COPY_STATUS_NOTIFY_FUNC)CallbackFileCopyStatusNotify,
										 (void*)this);
	XERR_GO_P(xfc_status, XFC_STATUS_OK);

	stb_folder_locator.folder_type = XTVFS_FOLDER;
	xsb_folder_locator.folder_type = RFS_FOLDER;
	status = XCATALOG_GetPropString(cat_handle,  this->prog_handle, E_XCATALOG_PROP_FILE_NAME, 
									stb_folder_locator.folder_name.xtvfs_folder);
	XERR_GO_P(status, XSTATUS_OK);
	strncpy(xsb_folder_locator.folder_name.rfs_folder, stb_folder_locator.folder_name.xtvfs_folder, XFC_MAX_FOLDER_NAME);

	if (this->archive_status == E_XCATALOG_ARCHIVE_STATUS_ARCHIVING)
	{
		xfc_status = XFC_SetSrcFolder(this->xfc_handle, &stb_folder_locator);	XERR_GO_P(xfc_status, XFC_STATUS_OK);
		xfc_status = XFC_SetDestFolder(this->xfc_handle, &xsb_folder_locator);	XERR_GO_P(xfc_status, XFC_STATUS_OK);
	}
	else
	{
		xfc_status = XFC_SetSrcFolder(this->xfc_handle, &xsb_folder_locator);	XERR_GO_P(xfc_status, XFC_STATUS_OK);
		xfc_status = XFC_SetDestFolder(this->xfc_handle, &stb_folder_locator);	XERR_GO_P(xfc_status, XFC_STATUS_OK);
	}

	xfc_status = XFC_StartFolderCopy(this->xfc_handle);
	XERR_GO_P(xfc_status, XFC_STATUS_OK);

	XDEBUG_EXIT_POINT;
	status = (xfc_status == XFC_STATUS_OK) ? status : XSTATUS_ERROR;
	return(status);
}


/*---------------------------------------------------------------------------*/
/** @brief delete the old directory
    @param[in] file_name Directory name
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
PRVFUNC XSTATUS DeleteOldDirectoryFromStb(_in_ XUCHAR *file_name)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DeleteOldDirectoryFromStb)
	XCDATA			xcdata_file_name;
	XLOCATOR_FILE	file_locator;
	XSTATUS			status;

	xcdata_file_name.data = (unsigned char *)file_name;
	xcdata_file_name.length = strlen((char *)file_name);
	status = XMW_LOCATOR_FILE_Make(&xcdata_file_name, XFILE_OPEN_MODE_LINEAR_APPEND, &file_locator);
	XERR_GO_P(status, XSTATUS_OK);

	status = XMW_PROGRAM_Delete(&file_locator);
	XERR_GO_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return(status);
}


