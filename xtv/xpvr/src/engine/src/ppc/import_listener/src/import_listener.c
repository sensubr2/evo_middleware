/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: import_listener.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module is responsible for providing a callback
  notification API for clients about Import Events. Clients register for notification
  about Import  Events which are delivered via a callback function provided by the
  client.

  This module cooperates with "import_tracker" via an internal callback named
  "ImportTracker_Callback" declared in "import_tracker_package.h" and implemented
  within this module. The main role of the callback is to perform a context switch
  to release the external source of the event (e.g. CATALOG property update or
  CTM progress report.) Context switches are implemented via XMSGs

  Processing of events takes place when the context-switchin XMSG is received.
  Processing of events consists of scanning the list of Import Listener client
  registrations and notifying interested clients of the event.

  Initialization & Termination. This module depends on import_tracker.
  ImportListener_Init() should be called after ImportTracker_Init.
  ImportListener_Term() should be called before ImportTracker_Term().

 \******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include "pvr_common.h"

/* project include files */
#include "import_tracker_package.h"
#include "import_listener.h"
#include "pvr.h"
#include "xutils.h"
#include "xinit_int.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

/*------------------------------------------------------------------------*/
/*				Self-sent messages for asynchronous processing			  */
/*------------------------------------------------------------------------*/

/*------------------------------------------------*/
/*					Message Types				  */
/*------------------------------------------------*/

/* The message type field, filled in from E_IMPORT_LISTENER_MSG_TYPE */
#define IMPORT_LISTENER_MSG_TYPE XTYPE

typedef enum _E_IMPORT_LISTENER_MSG_TYPE {
	E_IMPORT_LISTENER_MSG_TYPE_TRANSFER_EVENT = E_PSC_NOTIFY_INTERNAL_IMPORT_LISTENER_TRANSFER_EVENT
} E_IMPORT_LISTENER_MSG_TYPE;

/*------------------------------------------------*/
/*					End: Message Types			  */
/*------------------------------------------------*/

/*---------------------------------------------------------*/
/*    E_IMPORT_LISTENER_MSG_TYPE_TRANSFER_EVENT messages   */
/*---------------------------------------------------------*/
typedef enum _E_IMPORT_LISTENER_TRANSFER_EVENT {
	E_IMPORT_LISTENER_TRANSFER_EVENT_ILLEGAL,
	E_IMPORT_LISTENER_TRANSFER_EVENT_TRANSFER_STARTED,
	E_IMPORT_LISTENER_TRANSFER_EVENT_TRANSFER_STOPPED,
	E_IMPORT_LISTENER_TRANSFER_EVENT_TRANSFER_PROGRESS,
	E_IMPORT_LISTENER_TRANSFER_EVENT_LAST
} E_IMPORT_LISTENER_TRANSFER_EVENT;

/* Parts of a E_IMPORT_LISTENER_MSG_TYPE_TRANSFER_EVENT msg */
#define TRANSFER_EVENT_MSG_HANDLE info.l[1]			 /* The ImportListener to which the message is sent */
#define TRANSFER_EVENT_MSG_TRANSFER_EVENT  info.s[1] /* The event sent to the ImportListener */
/*---------------------------------------------------------*/
/* End: E_IMPORT_LISTENER_MSG_TYPE_TRANSFER_EVENT messages */
/*---------------------------------------------------------*/

/*------------------------------------------------------------------------*/
/*			End: Self-sent messages for asynchronous processing			  */
/*------------------------------------------------------------------------*/

/* Import Listener data type */
typedef struct _IMPORT_LISTENER {
	/* Listener Data */
	IMPORT_LISTENER_HANDLE					handle;		/* Key */
	IMPORT_LISTENER_NOTIFY					listener_func;
	XPROGRAM_ID								prog_id;
	IMPORT_LISTENER_USER_DATA				user_data;
} IMPORT_LISTENER;

#define IMPORT_LISTENER_INDEX_MAX			4
#define IMPORT_LISTENER_INDEX_ILLEGAL		IMPORT_LISTENER_INDEX_MAX

/* File name */
XDEBUG_DEFINE_FILE("IMPORT_LISTENER", PVR)

/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Function prototypes
\******************************************************************************/
/* Local functions */
PRVFUNC void								ImportListenerCallClient(
												IMPORT_LISTENER_HANDLE listener_handle,
												IMPORT_LISTENER_EVENT listener_event);

/* Session management */
PRVFUNC XUSHORT								ImportListenerAllocateEntry(
												IMPORT_LISTENER_HANDLE *pHandle);

PRVFUNC void								ImportListenerDeallocateEntry(XUSHORT ppc_index);
PRVFUNC XBOOL								ImportListenerIsInUse(XUSHORT ppc_index);

PRVFUNC IMPORT_LISTENER_HANDLE				ImportListenerGenerateHandle(XUSHORT ppc_index);

/* Session Lookup */
PRVFUNC XUSHORT								ImportListenerExtractIndexFromHandle(
												IMPORT_LISTENER_HANDLE handle);

PRVFUNC XUSHORT								ImportListenerFindByHandle(
												IMPORT_LISTENER_HANDLE handle);

/* Session data sets/gets */
PRVFUNC void								ImportListenerSetHandle(
												XUSHORT ppc_index,
												IMPORT_LISTENER_HANDLE  handle);

PRVFUNC void								ImportListenerSetProgId(
												XUSHORT ppc_index,
												XPROGRAM_ID prog_id);

PRVFUNC void								ImportListenerSetListenerFunc(
												XUSHORT ppc_index,
												IMPORT_LISTENER_NOTIFY listener_func);

PRVFUNC void								ImportListenerSetUserData(
												XUSHORT ppc_index,
												IMPORT_LISTENER_USER_DATA user_data);

PRVFUNC IMPORT_LISTENER_HANDLE				ImportListenerGetHandle(XUSHORT ppc_index);
PRVFUNC XPROGRAM_ID							ImportListenerGetProgId(XUSHORT ppc_index);
PRVFUNC IMPORT_LISTENER_NOTIFY				ImportListenerGetListenerFunc(XUSHORT ppc_index);
PRVFUNC IMPORT_LISTENER_USER_DATA			ImportListenerGetUserData(XUSHORT ppc_index);

/* Event handling */
PRVFUNC void								ImportListenerHandleTransferStarted(XMSG *pMsg);
PRVFUNC void								ImportListenerHandleTransferStopped(XMSG *pMsg);
PRVFUNC void								ImportListenerHandleTransferProgress(XMSG *pMsg);

/* Context Switching */
PRVFUNC XSTATUS								ImportListenerSendMessage(_in_  XMSG *pMsg);
PRVFUNC void								ImportListenerReceiveMessage(_in_ XMSG *pMsg);

/************************************************************/
/* Asynchronous message field set/gets						*/
/* Message Type */
PRVFUNC void								setMsgType(XMSG *pMsg, E_IMPORT_LISTENER_MSG_TYPE type);
PRVFUNC E_IMPORT_LISTENER_MSG_TYPE			getMsgType(XMSG *pMsg);

/* Type: E_IMPORT_LISTENER_MSG_TYPE_TRANSFER_EVENT fields Set/Get */
PRVFUNC void								setTransferEventMsgSessionHandle(XMSG *pMsg, IMPORT_LISTENER_HANDLE handle);
PRVFUNC void								setTransferEventMsgTransferEvent(XMSG *pMsg, E_IMPORT_LISTENER_TRANSFER_EVENT event);

PRVFUNC IMPORT_LISTENER_HANDLE				getTransferEventMsgSessionHandle(XMSG *pMsg);
PRVFUNC E_IMPORT_LISTENER_TRANSFER_EVENT	getTransferEventMsgTransferEvent(XMSG *pMsg);
/* End: Asynchronous message field set/gets					*/
/************************************************************/

/* Module Locking */
PRVFUNC XSTATUS								ImportListenerLock(void);
PRVFUNC XSTATUS								ImportListenerUnlock(void);

/******************************************************************************\
  \Variables
\******************************************************************************/

/*-----------------------------------------------------------------------------*/

/* Listener sessions */
static IMPORT_LISTENER	    ppc_listener[IMPORT_LISTENER_INDEX_MAX];

/* Context Switching: debugger information */
static int ImportListener_sent_int_msg		= 0;
static int ImportListener_received_int_msg	= 0;
static int ImportListener_delivered_int_msg	= 0;
/*-----------------------------------------------------------------------------*/

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*------------------------------*/
/*        System Interface      */
/*------------------------------*/
PUBFUNC XSTATUS ImportListener_Init(void)
{
	XDEBUG_DEFINE_FUNC("ImportListener_Init")
	XSTATUS stat = X_OK;
	XUSHORT ppc_index;

	for (ppc_index = 0; ppc_index < IMPORT_LISTENER_INDEX_MAX; ppc_index++)
		ImportListenerDeallocateEntry(ppc_index);

	XDEBUG_LOW_REPORT_1(0u,"Initialized. stat = %d", stat);
	return stat;
}


/*-----------------------------------------------------------------------------*/

PUBFUNC XSTATUS ImportListener_Term(void)
{
	XDEBUG_DEFINE_FUNC("ImportListener_Term")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat;
	XUSHORT ppc_index;

	lock_stat = ImportListenerLock();
	stat = lock_stat;

	if (stat == X_OK) {
		for (ppc_index = 0; ppc_index < IMPORT_LISTENER_INDEX_MAX; ppc_index++) {
			if (ImportListenerIsInUse(ppc_index)) {
				ImportListenerDeallocateEntry(ppc_index);
			}
		}
	}

	if (lock_stat == X_OK) {
		lock_stat = ImportListenerUnlock();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Terminated. stat = %d", stat);
	return stat;
}

/*-----------------------------------------------------------------------------*/

PUBFUNC XSTATUS ImportListener_ReceiveMsg (_in_  XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC(ImportListener_ReceiveMsg)

	XSTATUS	stat = X_OK;
	XSTATUS	lock_stat = X_ERROR;

	/* lock data */
	if (stat == X_OK) {
		lock_stat = ImportListenerLock ();
		stat = lock_stat;
	}

	/* Count the internal message as received, even if locking fails. */
	ImportListener_received_int_msg++;
	
	if (stat == X_OK) {
		ImportListenerReceiveMessage(pMsg);
	}

	/* unlock data */
	if (lock_stat == X_OK) {
		lock_stat = ImportListenerUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	XDEBUG_HIGH_REPORT_1(0u,"Received message. stat = %d", stat);

	return stat;
}

/*-----------------------------------------------------------------------------*/

/*--------------------------*/
/*        Client API        */
/*--------------------------*/
PUBFUNC XSTATUS ImportListener_AttachListener(
	XPROGRAM_ID					prog_id,
	IMPORT_LISTENER_NOTIFY		listener_notify,
	IMPORT_LISTENER_USER_DATA	user_data,
	IMPORT_LISTENER_HANDLE		*pHandle)
{
	XDEBUG_DEFINE_FUNC("ImportListener_AttachListener")
	XSTATUS	stat		= X_OK;
	XSTATUS	lock_stat	= X_ERROR;
	XUSHORT ppc_index;

	/* Lock data. */
	if (stat == X_OK) {
		lock_stat = ImportListenerLock ();
		stat = lock_stat;
	}

	/* Create a session and store the user-supplied data. */
	if (stat == X_OK) {
		ppc_index = ImportListenerAllocateEntry(pHandle);
		if (ppc_index != IMPORT_LISTENER_INDEX_ILLEGAL) {
			ImportListenerSetProgId(ppc_index,   prog_id);
			ImportListenerSetListenerFunc(ppc_index, listener_notify);
			ImportListenerSetUserData(ppc_index, user_data);
		} else {
			XDEBUG_ASSERT_ZERO("Out of room");
			stat = IMPORT_LISTENER_ERR_CANT_ALLOCATE;
		}
	}

	/* Unlock data. */
	if (lock_stat == X_OK) {
		lock_stat = ImportListenerUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*-----------------------------------------------------------------------------*/

PUBFUNC XSTATUS ImportListener_Detach(IMPORT_LISTENER_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC("ImportListener_Detach")
	XSTATUS	stat = X_OK;
	XSTATUS	lock_stat = X_ERROR;
	XUSHORT ppc_index;
	/* lock data */
	if (stat == X_OK) {
		lock_stat = ImportListenerLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		ppc_index = ImportListenerFindByHandle(handle);
		if (ppc_index != IMPORT_LISTENER_INDEX_ILLEGAL) {
			ImportListenerDeallocateEntry(ppc_index);
		} else {
			XDEBUG_ASSERT_ZERO("Unknown handle");
			stat = IMPORT_LISTENER_ERR_INVALID_HANDLE;
		}
	}

	/* unlock data */
	if (lock_stat == X_OK) {
		lock_stat = ImportListenerUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	return stat;
}

/*-----------------------------------------------------------------------------*/

PUBFUNC XSTATUS ImportListener_GetProgId(
						IMPORT_LISTENER_HANDLE handle,
						XPROGRAM_ID *pProg_id)
{
	XDEBUG_DEFINE_FUNC("ImportListener_GetProgId")
	XSTATUS	stat = X_OK;
	XSTATUS	lock_stat = X_ERROR;
	XUSHORT ppc_index;
	/* lock data */
	if (stat == X_OK) {
		lock_stat = ImportListenerLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		ppc_index = ImportListenerFindByHandle(handle);
		if (ppc_index != IMPORT_LISTENER_INDEX_ILLEGAL) {
			*pProg_id = ImportListenerGetProgId(ppc_index);
		} else {
			XDEBUG_ASSERT_ZERO("Unknown handle");
			stat = IMPORT_LISTENER_ERR_INVALID_HANDLE;
		}
	}

	/* unlock data */
	if (lock_stat == X_OK) {
		lock_stat = ImportListenerUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	return stat;
}

/*----------------------------------------------------------------------------*\
  Package functions
\*----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------*/

/*--------------------------------------------*/
/*        Callback from Import Tracker        */
/*--------------------------------------------*/
PKGFUNC void ImportTracker_Callback(
			XPROGRAM_ID prog_id,
			IMPORT_TRACKER_EVENT event)
{
	XDEBUG_DEFINE_FUNC("ImportTracker_Callback")
	XSTATUS	stat		= X_OK;
	XSTATUS	lock_stat	= X_ERROR;
	XUSHORT ppc_index;
	XMSG	msg;

	/* lock data */
	if (stat == X_OK) {
		lock_stat = ImportListenerLock ();
		stat = lock_stat;
	}
	/*
	 * For each import listener that is watching the given program Id, self-send a
	 * message for asynchronous processing. This is done to allow Import_Tracker to
	 * release CTM and/or catalog without waiting for processing of Import Listener
	 * reports by clients.
	 */
	setMsgType(&msg, E_IMPORT_LISTENER_MSG_TYPE_TRANSFER_EVENT);
	for (ppc_index = 0; ppc_index < IMPORT_LISTENER_INDEX_MAX; ppc_index++)
	{
		if (ImportListenerIsInUse(ppc_index)) {
			if (ImportListenerGetProgId(ppc_index) == prog_id) {
				setTransferEventMsgSessionHandle(&msg, ImportListenerGetHandle(ppc_index));
				switch (event) {
					case IMPORT_TRACKER_EVENT_TRANSFER_STARTED:
						setTransferEventMsgTransferEvent(&msg, E_IMPORT_LISTENER_TRANSFER_EVENT_TRANSFER_STARTED);
						break;

					case IMPORT_TRACKER_EVENT_TRANSFER_STOPPED:
						setTransferEventMsgTransferEvent(&msg, E_IMPORT_LISTENER_TRANSFER_EVENT_TRANSFER_STOPPED);
						break;

					case IMPORT_TRACKER_EVENT_TRANSFER_PROGRESS:
						setTransferEventMsgTransferEvent(&msg, E_IMPORT_LISTENER_TRANSFER_EVENT_TRANSFER_PROGRESS);
						break;
					default:
						XDEBUG_ASSERT_ZERO("Import Listener Fatal: Import Tracker sent unknown event");
						break;
				}
				ImportListenerSendMessage(&msg);
			}
		}
	}

	/* unlock data */
	if (lock_stat == X_OK) {
		lock_stat = ImportListenerUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	return;
}

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------*/

/*------------------------------------------*/
/*              Callback to Clients         */
/*------------------------------------------*/
PRVFUNC void ImportListenerCallClient(
				IMPORT_LISTENER_HANDLE listener_handle,
				IMPORT_LISTENER_EVENT listener_event)
{
	XDEBUG_DEFINE_FUNC("ImportListenerCallClient")
	XUSHORT ppc_index;

	ppc_index = ImportListenerFindByHandle(listener_handle);
	if (ppc_index != IMPORT_LISTENER_INDEX_ILLEGAL)
	{
		/* Call back the client. */
		(*ImportListenerGetListenerFunc(ppc_index))
			(listener_handle, listener_event, ImportListenerGetUserData(ppc_index));
	}
	return;
}

/*-----------------------------------------------------------------------------*/

/*----------------------------------------------------*/
/*      Import Listener Allocation/Deallocation       */
/*----------------------------------------------------*/
PRVFUNC XUSHORT ImportListenerAllocateEntry(IMPORT_LISTENER_HANDLE *pHandle)
{
	XUSHORT ppc_index;
	XBOOL	found = XFALSE;
	for (ppc_index = 0; ppc_index < IMPORT_LISTENER_INDEX_MAX; ppc_index++)
	{
		if (! ImportListenerIsInUse(ppc_index) ) {
			ppc_listener[ppc_index].handle = ImportListenerGenerateHandle(ppc_index);
			*pHandle = ppc_listener[ppc_index].handle;
			found = XTRUE;
			break;
		}
	}

	if (!found)
		ppc_index = IMPORT_LISTENER_INDEX_ILLEGAL;

	return ppc_index;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC void ImportListenerDeallocateEntry(XUSHORT ppc_index) {
	ImportListenerSetHandle(ppc_index, IMPORT_LISTENER_HANDLE_ILLEGAL);
}

/*-----------------------------------------------------------------------------*/

PRVFUNC XBOOL ImportListenerIsInUse(XUSHORT ppc_index) {
	/* XBOOL is enum - to prevent warning must return explict value of enum */
	return ImportListenerGetHandle(ppc_index) != IMPORT_LISTENER_HANDLE_ILLEGAL ?
				XTRUE : XFALSE;
}

/*----------------------------------------------*/
/*        Import Listener Handle Management     */
/*----------------------------------------------*/

PRVFUNC IMPORT_LISTENER_HANDLE ImportListenerGenerateHandle(XUSHORT ppc_index)
/*!<
  \Description: Generate a listener handle with 24 bit "uniqueness",
				encoding the listener ppc_index, up to 256 listeners.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	static IMPORT_LISTENER_HANDLE next_handle = 1;
	IMPORT_LISTENER_HANDLE new_handle;

	if (next_handle == (0x1 << 24))
	{
		next_handle = 1;
	}

	new_handle = next_handle | (ppc_index << 24);

	next_handle++;
	return new_handle;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC XUSHORT ImportListenerExtractIndexFromHandle(IMPORT_LISTENER_HANDLE handle)
{
	return (handle >> 24) & 0xFF;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC XUSHORT ImportListenerFindByHandle(IMPORT_LISTENER_HANDLE handle)
{
	XUSHORT ppc_index = ImportListenerExtractIndexFromHandle(handle);

	/*
	 * If ppc_index section of the handle is out or range or doesn't match
	 * the handle value stored, then return "not found" indication.
	 * NOTE: This expression uses Standard C "partial evaluation".
	 */
	if ((ppc_index >= IMPORT_LISTENER_INDEX_MAX) ||
		(ImportListenerGetHandle(ppc_index) != handle)) {
		ppc_index = IMPORT_LISTENER_INDEX_ILLEGAL;
	}
	return ppc_index;
}
			
/*-----------------------------------------------------------------------------*/

/*----------------------------------------------------*/
/*                Internal Listener Set/Gets          */
/*----------------------------------------------------*/
PRVFUNC void ImportListenerSetHandle(XUSHORT ppc_index, IMPORT_LISTENER_HANDLE  handle)
{
	ppc_listener[ppc_index].handle = handle;
	return;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC void ImportListenerSetProgId(XUSHORT ppc_index, XPROGRAM_ID prog_id)
{
	ppc_listener[ppc_index].prog_id = prog_id;
	return;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC void ImportListenerSetListenerFunc(XUSHORT ppc_index, IMPORT_LISTENER_NOTIFY listener_func)
{
	ppc_listener[ppc_index].listener_func = listener_func;
	return;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC void ImportListenerSetUserData(XUSHORT ppc_index, IMPORT_LISTENER_USER_DATA user_data)
{
	ppc_listener[ppc_index].user_data = user_data;
	return;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC IMPORT_LISTENER_HANDLE ImportListenerGetHandle(XUSHORT ppc_index)
{
	return ppc_listener[ppc_index].handle;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC XPROGRAM_ID ImportListenerGetProgId(XUSHORT ppc_index)
{
	return ppc_listener[ppc_index].prog_id;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC IMPORT_LISTENER_NOTIFY ImportListenerGetListenerFunc(XUSHORT ppc_index)
{
	return ppc_listener[ppc_index].listener_func;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC IMPORT_LISTENER_USER_DATA ImportListenerGetUserData(XUSHORT ppc_index)
{
	return ppc_listener[ppc_index].user_data;
}


/*-----------------------------------------------------------------------------*/

/*----------------------------------------------------*/
/*             Message handling functions             */
/*----------------------------------------------------*/

PRVFUNC void ImportListenerHandleTransferStarted(XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC("ImportListenerHandleTransferStarted")
	IMPORT_LISTENER_HANDLE listener_handle = getTransferEventMsgSessionHandle(pMsg);
	ImportListenerCallClient(listener_handle, IMPORT_LISTENER_EVENT_TRANSFER_STARTED);
	return;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC void ImportListenerHandleTransferStopped(XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC("ImportListenerHandleTransferStopped")
	IMPORT_LISTENER_HANDLE listener_handle = getTransferEventMsgSessionHandle(pMsg);
	ImportListenerCallClient(listener_handle, IMPORT_LISTENER_EVENT_TRANSFER_STOPPED);
	return;
}


/*-----------------------------------------------------------------------------*/

PRVFUNC void ImportListenerHandleTransferProgress(XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC("ImportListenerHandleTransferProgress")
	IMPORT_LISTENER_HANDLE listener_handle = getTransferEventMsgSessionHandle(pMsg);
	ImportListenerCallClient(listener_handle, IMPORT_LISTENER_EVENT_TRANSFER_PROGRESS);
	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS ImportListenerSendMessage(_in_  XMSG *pMsg)
/*!<
  \Description: Sends an internal message to an Import Listener.
  \Parameters:
		pMsg - the message to be sent.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ImportListenerSendMessage)

	XSTATUS	stat = X_OK;

	/* Add general fields used for all the messages to Import Listeners. */
	pMsg -> XCLASS = PSC_MSG_CLASS;

	/* send the message */
	if (stat == X_OK) {
		stat = XTV_SendMessage (pMsg);
		if (stat == X_OK) {
			ImportListener_sent_int_msg++;  /* Count the internal message as sent. */
		}
	}

	return stat;
}

/*-----------------------------------------------------------------------------*/

PRVFUNC void ImportListenerReceiveMessage(_in_ XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC("ImportListenerReceiveMessage")
	XSTATUS stat = X_OK;
	/* Dispatch the message to the appropriate handler. */

	ImportListener_received_int_msg++;

	switch (getMsgType(pMsg)) {
		case E_IMPORT_LISTENER_MSG_TYPE_TRANSFER_EVENT:
			switch(getTransferEventMsgTransferEvent(pMsg)) {
				case E_IMPORT_LISTENER_TRANSFER_EVENT_TRANSFER_STARTED:
					ImportListenerHandleTransferStarted(pMsg);
					break;
				case E_IMPORT_LISTENER_TRANSFER_EVENT_TRANSFER_STOPPED:
					ImportListenerHandleTransferStopped(pMsg);
					break;
				case E_IMPORT_LISTENER_TRANSFER_EVENT_TRANSFER_PROGRESS:
					ImportListenerHandleTransferProgress(pMsg);
					break;
				default:
					XDEBUG_ASSERT_ZERO("Unknown import event");
					stat = X_ERROR;
					break;
			}
			break;
		default:
			XDEBUG_ASSERT_ZERO ("Unknown message type");
			stat = X_ERROR;
			break;
	}

	if (stat == X_OK) {
		ImportListener_delivered_int_msg++;  /* Count the internal message as delivered */
	}
	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgType(XMSG *pMsg, E_IMPORT_LISTENER_MSG_TYPE type)
/*!<
  \Description: Sets the message type of a message.
  \Parameters:
		pMsg - the message to be sent.
		type - the message type
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
{
	pMsg->IMPORT_LISTENER_MSG_TYPE = type;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setTransferEventMsgSessionHandle(XMSG *pMsg, IMPORT_LISTENER_HANDLE handle)
/*!<
  \Description: Sets the session handle of a message.
  \Parameters:
		pMsg - the message to be sent.
		handle - the session handle.
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
{
		pMsg->TRANSFER_EVENT_MSG_HANDLE = handle;
}


/*----------------------------------------------------------------------------*/
PRVFUNC void setTransferEventMsgTransferEvent(XMSG *pMsg, E_IMPORT_LISTENER_TRANSFER_EVENT event)
/*!<
  \Description: Sets the import listener event of a message.
  \Parameters:
		pMsg -  the message to be sent
		event - the import listener event
  \Returns:
\*----------------------------------------------------------------------------*/
{
	pMsg->TRANSFER_EVENT_MSG_TRANSFER_EVENT = event;
}

/*----------------------------------------------------------------------------*/
PRVFUNC E_IMPORT_LISTENER_MSG_TYPE getMsgType(XMSG *pMsg)
/*!<
  \Description: Extracts the message type from an import listener message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the message type from the message.
\*----------------------------------------------------------------------------*/
{
	return (E_IMPORT_LISTENER_MSG_TYPE) pMsg->IMPORT_LISTENER_MSG_TYPE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC IMPORT_LISTENER_HANDLE getTransferEventMsgSessionHandle(XMSG *pMsg)
/*!<
  \Description: Extracts the session handle from a transfer event message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the session handle.
\*----------------------------------------------------------------------------*/
{
		return (IMPORT_LISTENER_HANDLE) pMsg->TRANSFER_EVENT_MSG_HANDLE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC E_IMPORT_LISTENER_TRANSFER_EVENT getTransferEventMsgTransferEvent(XMSG *pMsg)
/*!<
  \Description: Extracts the event from an import listener transfer event message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the event from the message.
\*----------------------------------------------------------------------------*/
{
	return (E_IMPORT_LISTENER_TRANSFER_EVENT) pMsg->TRANSFER_EVENT_MSG_TRANSFER_EVENT;
}

/*---------------------------------------*/
/*        Import Listener Locking        */
/*---------------------------------------*/
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS ImportListenerLock(void)
/*!<
  \Description: Locks the module
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ImportListenerLock)

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
	}
	/* Lock */
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"ImportListenerLock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS ImportListenerUnlock(void)
/*!<
  \Description: Unlocks the module
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ImportListenerUnlock)

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
	}
	/* Unlock the module data. */
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"ImportListenerUnlock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}
