/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog addins module
							Implementation of additional catalog interface functionality.

  ===========================================================================
  VSS file:    $Workfile: programs.c $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 16/01/08 12:14 $    $Modtime: 16/01/08 12:14 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "mil_xtv_xcatalog_milestones.h"
#include "mil_debug_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/* Maximum number of callback functions which will be called before actual deletion of event 
Can be increased if needed, however, might have impact on the deletion time*/
#define MAX_DELETE_CONFIRM_REGISTRATIONS (5)

typedef struct XCATALOG_CONFIRM_DELETION_INFO_
{ 
	DELETE_CONFIRMATION_CB_HANDLE callback_handle; /* confirm deletion callback handle */
	XCATALOG_CONFIRM_DELETION_FUNCTION confirm_deletion_callback; /* confirm deletion callback function */
	XUCHAR callback_name[XCATALOG_MAX_HANDLE_DESC_NAME]; /* confirm deletion callback description */
} XCATALOG_CONFIRM_DELETION_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Array of callbacks registered by clients who request confirmation before deletion of events */
static XCATALOG_CONFIRM_DELETION_INFO confirm_deletion_callbacks_info[MAX_DELETE_CONFIRM_REGISTRATIONS];
static XULONG confirmDeletionSequentialHandles = 0;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS CATALOG_ResetDeleteConfirmationInfo(_in_out_ XCATALOG_CONFIRM_DELETION_INFO * confirm_deletion_info);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/

PUBFUNC XSTATUS XCATALOG_InitConfirmDeletion(void)
{
	int i; 
	
	for (i=0; i<MAX_DELETE_CONFIRM_REGISTRATIONS; i++){
		CATALOG_ResetDeleteConfirmationInfo(&confirm_deletion_callbacks_info[i]);
	}
	return X_OK;

}

PUBFUNC XSTATUS XCATALOG_RegisterConfirmDeletion(_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,  _in_ const XUCHAR * cb_name, _out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_RegisterConfirmDeletion)
	XSTATUS stat = X_OK;
	int i=0;
	
	XDEBUG_APIENTER_1(0u, "(XCATALOG_CONFIRM_DELETION_FUNCTION:-,XUCHAR*:%s)",cb_name);

	*cb_handle = E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL;

	/* If callback is NULL - do not insert in array */
	if (callback == XNULL)
	{
		XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
			"Trying to register a confirm deletion callback which is NULL, name: %s", cb_name);
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	if ((strcmp((char *) cb_name,"") == 0))
	{
		XDEBUG_ASSERT_ZERO("No name given for confirm deletion callback function");
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	if (stat == X_OK)
	{
		for(i=0; i < MAX_DELETE_CONFIRM_REGISTRATIONS; i++)
		{
			/* Add callback to first empty space */
			if (confirm_deletion_callbacks_info[i].confirm_deletion_callback == XNULL)
			{
				confirm_deletion_callbacks_info[i].confirm_deletion_callback = callback;
				strncpy((char *)confirm_deletion_callbacks_info[i].callback_name, (const char *)cb_name, XCATALOG_MAX_HANDLE_DESC_NAME);
				confirm_deletion_callbacks_info[i].callback_name[XCATALOG_MAX_HANDLE_DESC_NAME-1] = '\0';
				confirmDeletionSequentialHandles++;
				*cb_handle = confirm_deletion_callbacks_info[i].callback_handle = confirmDeletionSequentialHandles;
			 			
				/*debugging*/
				XDEBUG_LOW_REPORT_4(XDEBUG_LABU_MSG_FLAG , 
					"Registering callback for delete confirmation. callback: 0x%x, name: %s, cb_handle: %d, index:%d",
					callback, cb_name, *cb_handle, i);
				break;
			}
		} /* end for loop */
	} /*end if (stat == X_OK) */

	if (i >= MAX_DELETE_CONFIRM_REGISTRATIONS)
	{
        /* If reached this assert increase MAX_DELETE_CONFIRM_REGISTRATIONS */
        XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG , 
				       "Cannot register callback: 0x%x, name: %s",
				        callback, cb_name);
		XDEBUG_ASSERT_ZERO("Cannot register callback function for deletion confirmation");
		stat = X_ERROR;
	}
	
	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, DELETE_CONFIRMATION_CB_HANDLE*:0x%x)", stat, cb_handle);
	return stat;
	
}

PUBFUNC XSTATUS XCATALOG_UnregisterConfirmDeletion(_in_ DELETE_CONFIRMATION_CB_HANDLE cb_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_UnregisterConfirmDeletion)
	int i = 0;
	XSTATUS stat = X_OK;
	
	XDEBUG_APIENTER_1(0u, "(DELETE_CONFIRMATION_CB_HANDLE:0x%x)",cb_handle);
	
	for(i=0; i < MAX_DELETE_CONFIRM_REGISTRATIONS; i++)
	{
		if (confirm_deletion_callbacks_info[i].callback_handle == cb_handle)
		{
			/* reset cb entry */
			stat = CATALOG_ResetDeleteConfirmationInfo(&confirm_deletion_callbacks_info[i]);
			break;
		}
	}
	if (i >= MAX_DELETE_CONFIRM_REGISTRATIONS)
	{
		XDEBUG_WARNING_1(0u,"Trying to unregister confirm deletion callback which does not exist.cb_handle: %d", cb_handle);
		stat = X_ERROR;
	}

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}
PUBFUNC XSTATUS CATALOG_GetDeleteConfirmation(_in_ XPROGRAM_ID prog_id,
												XCATALOG_CONFIRM_DELETION_STATUS *confirm_deletion_stat)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetDeleteConfirmation)

	int i = 0;

	XDEBUG_APIENTER_1(0u, "(XPROGRAM_ID:0x%x)",prog_id);

	*confirm_deletion_stat = E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL;
	
	/* iterate over the confirm_deletion_callbacks_info array; stop if a callback function returns E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT*/
	for (i=0; (i<MAX_DELETE_CONFIRM_REGISTRATIONS) && (*confirm_deletion_stat!=E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT); i++)
	{
		if (confirm_deletion_callbacks_info[i].callback_handle != DELETE_CONFIRMATION_CB_HANDLE_ILLEGAL)
		{
			*confirm_deletion_stat = confirm_deletion_callbacks_info[i].confirm_deletion_callback(prog_id);
			
			/*debugging */
			XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG , 
				"Delete confirmation callback 0x%x,cb_handle: 0x%x returned: %d ",
					confirm_deletion_callbacks_info[i].confirm_deletion_callback, confirm_deletion_callbacks_info[i].callback_handle, *confirm_deletion_stat);
		}
	}

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS_OK, XCATALOG_CONFIRM_DELETION_STATUS*:%d prog_id[0x%lx])", *confirm_deletion_stat, prog_id);
	return X_OK;

}
/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/

PRVFUNC XSTATUS CATALOG_ResetDeleteConfirmationInfo(_in_out_ XCATALOG_CONFIRM_DELETION_INFO * confirm_deletion_info)
{
	confirm_deletion_info->callback_handle = DELETE_CONFIRMATION_CB_HANDLE_ILLEGAL;
	confirm_deletion_info->confirm_deletion_callback = XNULL;
	confirm_deletion_info->callback_name[0] = '\0';
		
	return X_OK;
}

/* EOF */

