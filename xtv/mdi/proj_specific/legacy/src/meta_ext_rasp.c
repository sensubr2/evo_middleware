/*
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
* META EXT RASP.
*/

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_ext_rasp.c"
static const char *helloString		= FILE_NAME;
#endif

#include <string.h>

#include "porting.h"    
#include "meta_def.h"   
#include "rasp_hil.h"   
#include "meta_utl.h"
#include "meta_sup.h"
#include "meta_rsp.h"
#include "meta_stb.h"
#include "meta_ind.h"
#include "meta_ext_rasp.h"
#include "meta_ext_rasp_int.h"


/******************************************************************************\
\Definitions
\******************************************************************************/


#define INVALID_RASP_TYPE						0xFFFF

typedef struct _META_EXT_RASP_EVENT_REQUEST_INFO
{
	META_EXT_RASP_PID		pid;
	META_EXT_RASP_EVENT		raspEventMask;
	META_EXT_RASP_EVENT		payloadMask;
}META_EXT_RASP_EVENT_REQUEST_INFO;


typedef struct _META_EXT_RASP_REQUESTED_EVENT
{
	META_EXT_RASP_EVENT_TYPE			raspEventType;
	META_EXT_RASP_EVENT_REQUEST_INFO	raspEvent[META_EXT_RASP_MAX_PIDS];
}META_EXT_RASP_REQUESTED_EVENT;

typedef struct _META_EXT_RASP_ClientContext
{
	META_EXT_RASP_HANDLE			clientHandle;
	META_EXT_RASP_EVENT_LISTENER	raspEventListener;
	META_EXT_RASP_FREE_LISTENER		raspFreeListener;
	META_EXT_RASP_USER_COOKIE		cookie;
	META_EXT_RASP_REQUESTED_EVENT	requestedRaspEvent[META_EXT_RASP_EVENT_TYPE_LAST-1];
} META_EXT_RASP_ClientContext;

typedef struct _META_EXT_RASP_REQUESTED_PIDS
{
	META_EXT_RASP_EVENT_TYPE	raspEventType;
	META_EXT_RASP_PID			pid[META_EXT_RASP_MAX_PIDS];
}META_EXT_RASP_REQUESTED_PIDS;

typedef struct _META_EXT_RASP_XconContext
{
	META_CONTEXT					masterConnHandle;
	XCONNECTION						xConnectionHandle;	/* There is no Invalid Value */
	RASP_HIGH_CONTEXT				raspHighConHandle;
	META_EXT_RASP_REQUESTED_PIDS	requestedPids[META_EXT_RASP_EVENT_TYPE_LAST-1];
	META_EXT_RASP_ClientContext	    raspClientContext[META_EXT_RASP_MAX_RASP_HANDLES];
} META_EXT_RASP_XconContext;

/******************************************************************************\
\Constants
\******************************************************************************/


/******************************************************************************\
\Functions prototypes
\******************************************************************************/


static META_STATUS registerRaspListeners(XCONNECTION					xconHandle,
										 META_EXT_RASP_EVENT_LISTENER	raspEventListener,
										 META_EXT_RASP_FREE_LISTENER	raspFreeListener,
										 META_EXT_RASP_USER_COOKIE	cookie,
										 META_EXT_RASP_HANDLE		   *pRaspHandle);

static META_STATUS unRegisterRaspListeners(META_EXT_RASP_HANDLE			raspHandle);

static META_STATUS configPayloadAndEventMask(
	RASP_HIGH_CONTEXT			raspHighConHandle,
	META_EXT_RASP_PID			pid,
	META_EXT_RASP_EVENT_TYPE	raspEventType,
	META_EXT_RASP_EVENT			raspEventMask,
	META_EXT_RASP_EVENT			payloadMask);

static META_STATUS addRaspEvent(META_EXT_RASP_HANDLE		raspHandle,
								META_EXT_RASP_PID			pid,
								META_EXT_RASP_EVENT_TYPE	raspEventType,
								META_EXT_RASP_EVENT		raspEventMask,
								META_EXT_RASP_EVENT		payloadMask,
								XBOOL						needStartStopSem);

static META_STATUS remRaspEvent(META_EXT_RASP_HANDLE		raspHandle,
								META_EXT_RASP_PID			pid,
								META_EXT_RASP_EVENT_TYPE	raspEventType,
								META_EXT_RASP_EVENT		raspEventMask, 
								META_EXT_RASP_EVENT		payloadMask);

static void addNewClient(META_EXT_RASP_EVENT_LISTENER	raspEventListener,
						 META_EXT_RASP_FREE_LISTENER	raspFreeListener,
						 META_EXT_RASP_USER_COOKIE		cookie,
						 XUSHORT						XconContextIndex,
						 META_EXT_RASP_HANDLE		   *pRaspHandle);

static void getContextByClientHandle(META_EXT_RASP_HANDLE			raspHandle, 
									 META_EXT_RASP_ClientContext  **pClientContext,
									 META_EXT_RASP_XconContext    **pXconContext);

static void openRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			srcUrl);

static void closeRecordNotify	(META_CONTEXT				masterConHandle);

static META_STATUS registerClientByCallback(META_CONTEXT	masterConHandle,
											XCONNECTION		connectionHandle,
											XULONG			xconHandleIndex);

static META_STATUS allocateRaspHandle (
									   int					xconContextIndex,
									   XULONG				*pRaspClientIndex,
									   META_EXT_RASP_HANDLE	*pRaspHandle);

static META_STATUS allocateRaspClient (
									   META_EXT_RASP_HANDLE				raspHandle,
									   XULONG							xconHandleIndex,
									   XULONG							raspClientIndex,
									   META_EXT_RASP_EVENT_LISTENER		raspEventListener,
									   META_EXT_RASP_FREE_LISTENER		raspFreeListener,
									   META_EXT_RASP_USER_COOKIE		cookie);

static META_STATUS releaseRaspHandle (META_EXT_RASP_HANDLE	raspHandle,
									  XULONG				xconHandleIndex,
									  XULONG				raspClientIndex);

static int raspNotify (META_CONTEXT				contextHandle,
					   const META_RASP_EVENT   *pMetaRaspEvent);

static XLONG requestSem(void);

static XLONG releaseSem(void);

static void getRaspTypeFromIndex(XUSHORT eventIndex, META_EXT_RASP_EVENT_TYPE *pRaspType);

static void getIndexFromRaspType(META_EXT_RASP_EVENT_TYPE raspType, XUSHORT *pIndex);

/******************************************************************************\
\Variables
\******************************************************************************/

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

static META_EXT_RASP_XconContext	XconContext[META_EXT_RASP_MAX_CONTEXTS];
static META_EXT_RASP_CONFIG_LISTENER	aConfigListener[META_EXT_RASP_MAX_LISTENER];

/*===========================================================================*/

/* Semaphore for global variables */
static void			*meta_ext_rasp_semaphore;



/******************** GLOBAL FUNCTIONS ****************************************/


META_STATUS META_EXT_RASP_Init (void)
{
	return META_SUCCESS;
}

/*===========================================================================*/

META_STATUS META_EXT_RASP_Terminate (void)
{
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS META_EXT_RASP_RegisterConfigListener(
	META_EXT_RASP_CONFIG_LISTENER     configListener)
{
	XULONG			i;
	META_STATUS		metaStatus;

	metaStatus = META_FAILURE;

	for (i = 0U; i < META_EXT_RASP_MAX_LISTENER; i++)
	{
		if (NULL == aConfigListener[i])
		{
			aConfigListener[i]  = configListener;
			metaStatus = META_SUCCESS;
			break;
		}
	}

	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_0 (
			META_MESSAGE_ERROR,
			"META_EXT_RASP_RegisterConfigListener failed to find a free "
			"slot for new client");
	}

	return (metaStatus);
}

/*===========================================================================*/

META_STATUS META_EXT_RASP_RegisterRaspListeners(
	XCONNECTION					xconHandle,
	META_EXT_RASP_EVENT_LISTENER	raspEventListener,
	META_EXT_RASP_FREE_LISTENER	raspFreeListener,
	META_EXT_RASP_USER_COOKIE		cookie,
	META_EXT_RASP_HANDLE		   *pRaspHandle)
{

	META_STATUS status;

	status = META_SUCCESS;

	META_PRINT_1  (moduleDebug, "meta_ext_rasp META_EXT_RASP_RegisterRaspListeners (xcon=%#x)...",
		xconHandle);

	if (requestSem() == NDS_OS_STATUS_OK)
	{

		status = registerRaspListeners(xconHandle,
			raspEventListener,
			raspFreeListener,
			cookie,
			pRaspHandle);

		if (releaseSem() == NDS_OS_STATUS_OK)
		{
			META_PRINT_1  (moduleDebug, "meta_ext_rasp META_EXT_RASP_RegisterRaspListeners (client handle =%#x)...",
				*pRaspHandle);
		}
		else
		{
			status = META_FAILURE;
		}
	}
	else
	{
		status = META_FAILURE;
	}

	return status;
}

/*===========================================================================*/
META_STATUS META_EXT_RASP_UnRegisterRaspListeners(META_EXT_RASP_HANDLE		raspHandle)
{

	META_STATUS status;

	META_PRINT_1  (moduleDebug, "meta_ext_rasp META_EXT_RASP_UnRegisterRaspListeners (client handle=%#x)...",
		raspHandle);

	status = META_SUCCESS;

	if (status == META_SUCCESS)
	{
		if (requestSem() == NDS_OS_STATUS_OK)
		{
			status = unRegisterRaspListeners(raspHandle);

			if (releaseSem() != NDS_OS_STATUS_OK)
			{
				status = META_FAILURE;
			}
		}
		else
		{
			status = META_FAILURE;
		}
	}
	return status;
}

/*===========================================================================*/
META_STATUS META_EXT_RASP_AddRaspEvent(	META_EXT_RASP_HANDLE		raspHandle,
									   META_EXT_RASP_PID			pid,
									   META_EXT_RASP_EVENT_TYPE	raspEventType,
									   META_EXT_RASP_EVENT			raspEventMask,
									   META_EXT_RASP_EVENT			payloadMask)
{
	META_STATUS status;

	META_PRINT_5 (moduleDebug, "meta_ext_rasp META_EXT_RASP_AddRaspEvent (client handle=%#x, pid=%#x, raspEventType=%#x, rasp event mask=%#x, payload mask = %#x)...", 
		raspHandle, 
		pid,
		raspEventType,
		raspEventMask,
		payloadMask);

	status = META_SUCCESS;

	if (status == META_SUCCESS)
	{
		if (requestSem() == NDS_OS_STATUS_OK)
		{
			status = addRaspEvent(raspHandle, pid, raspEventType, raspEventMask, payloadMask, XTRUE);

			if (releaseSem() != NDS_OS_STATUS_OK)
			{

				status = META_FAILURE;
			}
		}
		else
		{
			status = META_FAILURE;
		}
	}

	return status;
}


/*===========================================================================*/

META_STATUS META_EXT_RASP_RemRaspEvent(META_EXT_RASP_HANDLE		raspHandle,
									   META_EXT_RASP_PID		pid,         
									   META_EXT_RASP_EVENT_TYPE raspEventType,
									   META_EXT_RASP_EVENT		raspEventMask, 
									   META_EXT_RASP_EVENT		payloadMask)
{
	META_STATUS status;

	META_PRINT_5 (moduleDebug, "meta_ext_rasp META_EXT_RASP_RemRaspEvent (client handle=%#x, pid=%#x, rasp event type=%#x, rasp event mask=%#x, payload mask = %#x)...", 
		raspHandle, 
		pid, 
		raspEventType,
		raspEventMask,
		payloadMask);

	status = META_SUCCESS;

	if (status == META_SUCCESS)
	{
		if (requestSem() == NDS_OS_STATUS_OK)
		{

			status = remRaspEvent(raspHandle, pid, raspEventType, raspEventMask, payloadMask);

			if (releaseSem() != NDS_OS_STATUS_OK)
			{

				status = META_FAILURE;
			}
		}
		else
		{
			status = META_FAILURE;
		}
	}


	return status;

}


/*===========================================================================*/

META_STATUS	MetaExtRaspInit(void)
{

	META_STATUS		status = META_SUCCESS;
	XUSHORT		i, j, k, l;


	META_PRINT_1  (moduleDebug, "%s", helloString);

	/* Init the xconnection contexts */
	for (i = 0; i < META_EXT_RASP_MAX_CONTEXTS; i++)
	{
		XconContext[i].raspHighConHandle = RASP_NULL_HANDLE;
		XconContext[i].masterConnHandle	 = META_NULL_HANDLE;

		for (j = 0; j < (META_EXT_RASP_EVENT_TYPE_LAST - 1); j++)
		{
			getRaspTypeFromIndex(j, &(XconContext[i].requestedPids[j].raspEventType));

			for (k = 0; k < META_EXT_RASP_MAX_PIDS; k++)
			{
				XconContext[i].requestedPids[j].pid[k] = META_EXT_RASP_INVALID_PID;
			}
		}

		for (j = 0; j < META_EXT_RASP_MAX_RASP_HANDLES; j++)
		{
			XconContext[i].raspClientContext[j].clientHandle			= META_EXT_RASP_INVALID_RASP_HANDLE;
			XconContext[i].raspClientContext[j].raspEventListener	= NULL;
			XconContext[i].raspClientContext[j].raspFreeListener	= NULL;
			XconContext[i].raspClientContext[j].cookie				= 0;

			for (k = 0; k < (META_EXT_RASP_EVENT_TYPE_LAST-1); k++)
			{
				getRaspTypeFromIndex(k, &(XconContext[i].raspClientContext[j].requestedRaspEvent[k].raspEventType));

				for (l = 0; l < META_EXT_RASP_MAX_PIDS; l++)
				{
					XconContext[i].raspClientContext[j].requestedRaspEvent[k].raspEvent[l].pid				= META_EXT_RASP_INVALID_PID;
					XconContext[i].raspClientContext[j].requestedRaspEvent[k].raspEvent[l].raspEventMask	= 0;
					XconContext[i].raspClientContext[j].requestedRaspEvent[k].raspEvent[l].payloadMask	= 0;
				}
			}
		}
	}


	/* Register to RASP to get event notification */
	status = MetaRaspRegEventNotify(raspNotify);


	if (status == META_SUCCESS)
	{
		/*
		Now register for notification of Context opening and closing, to act on
		start and stop of Recording.
		*/

		status = MetaRegAppRecordNotify(openRecordNotify,closeRecordNotify);
		META_PRINT_0  (moduleDebug, "in MetaExtRaspInit");


	}
	else
	{
		status = META_FAILURE;

		META_PRINT_0  (META_MESSAGE_ERROR, "MetaExtRaspInit can not register for RASP event notification");

	}

	if (NDS_OS_CreateSemaphore (&meta_ext_rasp_semaphore, 1) != NDS_OS_STATUS_OK)
	{
		status = META_FAILURE;

		META_PRINT_0  (META_MESSAGE_ERROR, "MetaExtRaspInit can not allocate semaphore");
	}

	for (i = 0U; i < META_EXT_RASP_MAX_LISTENER; i++)
	{
		aConfigListener[i] = NULL;  
	}

	return status;
}

/******************** LOCAL FUNCTIONS *****************************************/

static META_STATUS registerRaspListeners(
	XCONNECTION						xconHandle,
	META_EXT_RASP_EVENT_LISTENER	raspEventListener,
	META_EXT_RASP_FREE_LISTENER		raspFreeListener,
	META_EXT_RASP_USER_COOKIE		cookie,
	META_EXT_RASP_HANDLE		   *pRaspHandle)
{

	XUSHORT					i;
	META_EXT_RASP_XconContext  *pXconContext = NULL;
	META_STATUS			status = META_SUCCESS;


	if ((raspEventListener == NULL) || (raspFreeListener == NULL))
	{
		/* At least one of the notify function is null - 
		return error and don't register */
		status = META_FAILURE;

		META_PRINT_0  (META_MESSAGE_ERROR, "registerRaspListeners registeration functions are null");
	}
	else
	{
		for (i = 0; i < META_EXT_RASP_MAX_CONTEXTS; i++)
		{
			if (XconContext[i].xConnectionHandle == xconHandle)
			{
				pXconContext = &(XconContext[i]);

				/* Add new client to the client info array */
				addNewClient(raspEventListener,
					raspFreeListener,
					cookie,
					i,
					pRaspHandle);

				if (*pRaspHandle == META_EXT_RASP_INVALID_RASP_HANDLE)
				{
					/* No room for another client for this connection */
					status = META_MAX_RASP_HANDLES_EXCEEDED;

					META_PRINT_0  (META_MESSAGE_ERROR, "registerRaspListeners max client for xconnection exedded");
				}
				break;
			}
		}

		if (pXconContext == NULL)
		{
			status = META_FAILURE;

			META_PRINT_0 (META_MESSAGE_ERROR, "registerRaspListeners invalid xcon handle");
		}

	}
	return status;
}

/*===========================================================================*/

static META_STATUS unRegisterRaspListeners(META_EXT_RASP_HANDLE		raspHandle)
{

	META_EXT_RASP_ClientContext	   *pClientContext = NULL;
	META_EXT_RASP_XconContext	   *pXconContext = NULL;
	META_STATUS						status = META_SUCCESS;
	XUSHORT							i;
	XUSHORT							j;

	/* Get xcon connection context and client context */
	getContextByClientHandle(raspHandle, &pClientContext, &pXconContext);

	if ((pClientContext == NULL) || (pXconContext == NULL))
	{
		status = META_INVALID_RASP_HANDLE;

		META_PRINT_1  (META_MESSAGE_ERROR, "unRegisterRaspListeners invalid client handle %u.",
			raspHandle);
	}

	if (status == META_SUCCESS)
	{
		/* Remove all evenst of this clients from the correct RASP */

		for (i = 0; i < (META_EXT_RASP_EVENT_TYPE_LAST-1); i++)
		{
			for (j = 0; j < META_EXT_RASP_MAX_PIDS; j++)
			{
				if (pClientContext->requestedRaspEvent[i].raspEvent[j].pid != META_EXT_RASP_INVALID_PID)
				{
					remRaspEvent(raspHandle,
						pClientContext->requestedRaspEvent[i].raspEvent[j].pid,
						pClientContext->requestedRaspEvent[i].raspEventType,
						pClientContext->requestedRaspEvent[i].raspEvent[j].raspEventMask,
						pClientContext->requestedRaspEvent[i].raspEvent[j].payloadMask);
				}
			}
		}

		/* Remove all client info */

		pClientContext->clientHandle		= META_EXT_RASP_INVALID_RASP_HANDLE;
		pClientContext->raspEventListener	= NULL;
		pClientContext->raspFreeListener	= NULL;
		pClientContext->cookie				= 0;
	}

	return status;
}

/*===========================================================================*/
static META_STATUS configPayloadAndEventMask(
	RASP_HIGH_CONTEXT			raspHighConHandle,
	META_EXT_RASP_PID			pid,
	META_EXT_RASP_EVENT_TYPE	raspEventType,
	META_EXT_RASP_EVENT			raspEventMask,
	META_EXT_RASP_EVENT			payloadMask)
{
	META_STATUS				metaStatus;
	XSTATUS					raspStatus;
	META_EXT_RASP_EVENT		tempEventMask;

	metaStatus = META_SUCCESS;

	if (payloadMask != 0)
	{
		/* Check if some bits in payload mask are switched on , while are off in eventMask */ 
		if ((payloadMask & ~raspEventMask) != 0)
		{
			metaStatus = META_FAILURE;
			META_PRINT_2(META_MESSAGE_ERROR, 
				"configPayloadAndEventMask: Wrong paylod mask - "
				"payloadMask=%#x, raspEventMask=%#x",
				payloadMask,
				raspEventMask);						
		}
		else
		{
			/* Call RaspAddPidFilter with eventMask on events with payload */
			tempEventMask = (raspEventMask & payloadMask) | EVENT_MASK_PAYLOAD;
			raspStatus =  RaspAddPidFilter(
				raspHighConHandle,
				pid,
				tempEventMask,
				raspEventType);

			if (raspStatus != META_SUCCESS)
			{
				metaStatus = META_FAILURE;
				META_PRINT_0  (META_MESSAGE_ERROR, "configPayloadAndEventMask: Can't add PID filter to RASP");
			}
			else
			{
				/*update event mask with events without payload */
				raspEventMask = raspEventMask & ~payloadMask;
			}
		}
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(raspEventMask != 0)
		)
	{
		raspStatus =  RaspAddPidFilter(
			raspHighConHandle,
			pid,
			raspEventMask,
			raspEventType);
	}

	if (raspStatus != META_SUCCESS)
	{
		metaStatus = META_FAILURE;
		META_PRINT_0  (META_MESSAGE_ERROR, "configPayloadAndEventMask: Can't add PID filter to RASP");
	}

	return (metaStatus);
}

/*===========================================================================*/
static META_STATUS addRaspEvent(META_EXT_RASP_HANDLE		raspHandle,
								META_EXT_RASP_PID			pid,
								META_EXT_RASP_EVENT_TYPE	raspEventType,
								META_EXT_RASP_EVENT		raspEventMask,
								META_EXT_RASP_EVENT		payloadMask,
								XBOOL						needStartStopSem)
{

	META_STATUS					status = META_SUCCESS;
	META_EXT_RASP_ClientContext	*pClientContext = NULL;
	META_EXT_RASP_XconContext  *pXconContext = NULL;
	XUSHORT						i;
	XUSHORT						raspIndex;
	XBOOL						PIDAlreadyRequestedByClient = XFALSE;
	XBOOL						PIDAlreadyRequestedForOtherClient = XFALSE;
	XUSHORT						NumOfRequestedPID = 0;

	/* Get xconnection context and client context */
	getContextByClientHandle(raspHandle, &pClientContext, &pXconContext);

	if ((pClientContext == NULL) || (pXconContext == NULL))
	{
		status = META_INVALID_RASP_HANDLE;
		META_PRINT_1  (META_MESSAGE_ERROR, 
			"addRaspEvent invalid client handle %u.",
			raspHandle);

	}
	else
	{

		/* call meta_rsp the first time to get the rasp high context handle */
		if (pXconContext->raspHighConHandle == RASP_NULL_HANDLE)
		{
			status = MetaRaspGetRaspHighConHandle (pXconContext->xConnectionHandle,
				pXconContext->masterConnHandle,
				needStartStopSem,
				&(pXconContext->raspHighConHandle));

			if (status != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_ERROR, "addRaspEvent: failed to get the rasp high context handle (status=%u).",
					status);
			}
			else
			{
				META_PRINT_1  (moduleDebug, "addRaspEvent: succeed to get the rasp high context handle (rasp con=%u).",
					pXconContext->raspHighConHandle);
			}

		}

		/* Check if events for this PID and RASP type was already asked by the client */
		if (status == META_SUCCESS)
		{
			getIndexFromRaspType(raspEventType, &raspIndex);

			if (raspIndex != INVALID_RASP_TYPE)
			{
				for (i = 0; i < META_EXT_RASP_MAX_PIDS; i++)
				{
					if (pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].pid == pid)
					{
						status = configPayloadAndEventMask(
							pXconContext->raspHighConHandle,
							pid,
							raspEventType,
							raspEventMask,
							payloadMask);

						if (status != META_SUCCESS)
						{
							META_PRINT_0  (META_MESSAGE_ERROR, "addRaspEvent Can't add PID filter to RASP");
						}
						else
						{
							pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].raspEventMask = 
								(pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].raspEventMask | raspEventMask);
							pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].payloadMask = 
								(pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].payloadMask | payloadMask);
						}

						PIDAlreadyRequestedByClient = XTRUE;
						break;
					}
				}
			}
			else
			{
				status = META_INVALID_RASP_TYPE;
			}
		}

		if ((PIDAlreadyRequestedByClient == XFALSE) && (status == META_SUCCESS))
		{
			/* This is a new PID for this RASP type and client - check that for this 
			xconnection we did not exceed the maximum requested PID */

			for (i = 0; i < META_EXT_RASP_MAX_PIDS; i++)
			{
				if (pXconContext->requestedPids[raspIndex].pid[i] == pid)
				{
					/* PID already used for other client */
					PIDAlreadyRequestedForOtherClient = XTRUE;
					break;
				}
				else
				{
					if (pXconContext->requestedPids[raspIndex].pid[i] != META_EXT_RASP_INVALID_PID)
					{
						NumOfRequestedPID++;
					}	
				}
			}

			if ((PIDAlreadyRequestedForOtherClient == XFALSE) && 
				(NumOfRequestedPID == META_EXT_RASP_MAX_PIDS))
			{
				/* PID was never requested for this xconnection and RASP type by any 
				client - and we reached the maximum number of PID for this connection */
				status = META_MAX_PIDS_EXCEEDED;

				META_PRINT_0  (META_MESSAGE_ERROR, "addRaspEvent maximum PIDs exceeded");

			}
			else
			{

				if (PIDAlreadyRequestedForOtherClient == XFALSE)
				{
					/* Add PID to xconnection context for relevant RASP type */
					for (i = 0; i < META_EXT_RASP_MAX_PIDS; i++)
					{
						if (pXconContext->requestedPids[raspIndex].pid[i] == META_EXT_RASP_INVALID_PID)
						{
							pXconContext->requestedPids[raspIndex].pid[i] = pid;
							break;
						}
					}
				}

				/* Add PID information to client */
				for (i = 0; i < META_EXT_RASP_MAX_PIDS; i++)
				{
					if (pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].pid == META_EXT_RASP_INVALID_PID)
					{
						/* Found free space - call RASP high to add this event */

						status = configPayloadAndEventMask(
							pXconContext->raspHighConHandle,
							pid,
							raspEventType,
							raspEventMask,
							payloadMask);

						if (status != META_SUCCESS)
						{
							META_PRINT_0  (META_MESSAGE_ERROR, "addRaspEvent can not add PID filter to RASP");
						}
						else
						{
							pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].pid = pid;
							pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].raspEventMask = raspEventMask;
							pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].payloadMask = payloadMask;
						}

						break;
					}
				}

			}
		}

	}

	return status;
}



/*===========================================================================*/
static META_STATUS remRaspEvent(  META_EXT_RASP_HANDLE		raspHandle,
								META_EXT_RASP_PID			pid,
								META_EXT_RASP_EVENT_TYPE	raspEventType,
								META_EXT_RASP_EVENT		raspEventMask, 
								META_EXT_RASP_EVENT		payloadMask)
{

	META_STATUS					status = META_SUCCESS;
	XSTATUS						RASPStatus;
	META_EXT_RASP_ClientContext	   *pClientContext = NULL;
	META_EXT_RASP_XconContext  *pXconContext = NULL;
	XUSHORT						i;
	XUSHORT						j;
	XUSHORT						k;
	XUSHORT						raspIndex;
	XBOOL						FoundPID = XFALSE;
	XBOOL						RemovePIDFromConnectionList = XTRUE;
	META_EXT_RASP_EVENT			RaspEventRequestedByOtherClients = 0;

	/* Get xconnection context and client context */
	getContextByClientHandle(raspHandle, &pClientContext, &pXconContext);

	if ((pClientContext == NULL) || (pXconContext == NULL))
	{
		status = META_INVALID_RASP_HANDLE;

		META_PRINT_1  (META_MESSAGE_ERROR, "remRaspEvent invalid client handle %u.",
			raspHandle);
	}
	else
	{
		getIndexFromRaspType(raspEventType, &raspIndex);

		if (raspIndex != INVALID_RASP_TYPE)
		{
			for (i = 0; i < META_EXT_RASP_MAX_PIDS; i++)
			{
				if (pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].pid == pid)
				{
					/* Found the required PID to be removed */
					FoundPID = XTRUE;

					/* Check if the requested event to be removed was asked by the client */
					if(pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].raspEventMask & raspEventMask)
					{
						/* Check if other clients requested those events */
						for (j = 0; j < META_EXT_RASP_MAX_RASP_HANDLES; j++)
						{
							/* Check other clients */
							if (pXconContext->raspClientContext[j].clientHandle != pClientContext->clientHandle)
							{
								for (k = 0; k < META_EXT_RASP_MAX_PIDS; k++)
								{
									if (pXconContext->raspClientContext[j].requestedRaspEvent[raspIndex].raspEvent[k].pid == pid)
									{
										RaspEventRequestedByOtherClients = RaspEventRequestedByOtherClients |
											pXconContext->raspClientContext[j].requestedRaspEvent[raspIndex].raspEvent[k].raspEventMask;

									}
								}
							}
						}

						RASPStatus = RaspRemovePidFilter(
							pXconContext->raspHighConHandle,
							pid,
							((XULONG)raspEventMask & ~((XULONG)RaspEventRequestedByOtherClients)),
							raspEventType);

						if (RASPStatus != META_SUCCESS)
						{
							status = META_FAILURE;

							META_PRINT_0  (META_MESSAGE_ERROR, "META_EXT_RASP_RemRaspEvent can not remove PID filter from RASP");
						}
						else
						{
							pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].raspEventMask = 
								pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].raspEventMask & ~raspEventMask;
							pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].payloadMask = 
								pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].payloadMask & ~payloadMask;

							/* check if no more events for this PID */
							if (pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].raspEventMask == 0)
							{
								pClientContext->requestedRaspEvent[raspIndex].raspEvent[i].pid = META_EXT_RASP_INVALID_PID;

								/* If no more clients requested this PID for this connection and RASP - 
								remove it from the xconnection list */
								for (j = 0; j < META_EXT_RASP_MAX_RASP_HANDLES; j++)
								{
									for (k = 0; k < META_EXT_RASP_MAX_PIDS; k++)
									{
										if (pXconContext->raspClientContext[j].requestedRaspEvent[raspIndex].raspEvent[k].pid == pid)
										{
											RemovePIDFromConnectionList = XFALSE;
											break;
										}
									}
								}
							}
							if (RemovePIDFromConnectionList == XTRUE)
							{
								for (j = 0; j < META_EXT_RASP_MAX_PIDS; j++)
								{
									if (pXconContext->requestedPids[raspIndex].pid[j] == pid)
									{
										pXconContext->requestedPids[raspIndex].pid[j] = META_EXT_RASP_INVALID_PID;
										break;
									}
								}
							}
						}
						break;
					}
				}
			}
			if (FoundPID == XFALSE)
			{
				status = META_FAILURE;

				META_PRINT_1  (META_MESSAGE_ERROR, "remRaspEvent RASP PID is not set for client %u.",
					raspHandle);
			}
		}
		else
		{
			status = META_INVALID_RASP_TYPE;
			META_PRINT_1  (META_MESSAGE_ERROR, "remRaspEvent RASP event for PID is not set for client %u.",
				raspHandle);
		}
	}
	return status;
}

/******************************************************************************
*
* openRecordNotify -- initiates connection information in the Media 
*					   connection context
*
* This function is called at the start of Recording. The function 
* initiates all relevant information in the media connection context.
*
*
* INPUTS
*		masterConHandle		master context handle
*		connectionHandle	xconnection handle
*		srcUrl
*
* OUTPUTS
*		returns			none
*
******************************************************************************/
static void openRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			srcUrl)
{
	META_STATUS			metaStatus;
	XBOOL				bFoundFreeXconContext;
	XULONG				xconHandleIndex;
	XULONG				j;
	XULONG				k;
	MASTER_CONTEXT_INFO	masterConInfo;

	bFoundFreeXconContext = XFALSE;
	xconHandleIndex = 0;

	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle, 
										XTRUE, 
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		if	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING)
		{
			return;
		}
	}
	else
	{
		return;
	}


	META_PRINT_2  (moduleDebug, "meta_ext_rasp openRecordNotify (xcon handle=%u, master handle=%#x)...",
		connectionHandle, 
		masterConHandle);
	/*
	Get an available xcon Context Descriptor, returning error if none.
	*/		

	if (requestSem() == NDS_OS_STATUS_OK)
	{

		for (xconHandleIndex = 0; xconHandleIndex < META_EXT_RASP_MAX_CONTEXTS; xconHandleIndex++)
		{
			if (XconContext[xconHandleIndex].masterConnHandle == META_NULL_HANDLE)
			{
				XconContext[xconHandleIndex].xConnectionHandle = (XCONNECTION)connectionHandle;
				XconContext[xconHandleIndex].masterConnHandle  = masterConHandle;

				for (j = 0; j < (META_EXT_RASP_EVENT_TYPE_LAST-1); j++)
				{
					for (k = 0; k < META_EXT_RASP_MAX_PIDS; k++)
					{
						XconContext[xconHandleIndex].requestedPids[j].pid[k] = META_EXT_RASP_INVALID_PID;
					}
				}

				for (j = 0; j < META_EXT_RASP_MAX_RASP_HANDLES; j++)
				{
					XconContext[xconHandleIndex].raspClientContext[j].clientHandle = META_EXT_RASP_INVALID_RASP_HANDLE;
				}
				bFoundFreeXconContext = XTRUE;
				break;
			}
		}

		if (bFoundFreeXconContext == XFALSE)
		{
			metaStatus = META_FAILURE;

			META_PRINT_1  (META_MESSAGE_ERROR, 
				"openRecordNotify can not find free space for new con %#x.",
				masterConHandle);

		}

		if (releaseSem() != NDS_OS_STATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_ERROR, 
				"openRecordNotify failed to release semaphore for con %#x.",
				masterConHandle);

			metaStatus = META_FAILURE;
			if (bFoundFreeXconContext == XTRUE)
			{
				XconContext[xconHandleIndex].masterConnHandle = META_NULL_HANDLE;
			}
		}
	}
	else
	{
		META_PRINT_1  (META_MESSAGE_ERROR, 
			"openRecordNotify failed to acquire semaphore for con %#x.",
			masterConHandle);

		metaStatus = META_FAILURE;
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = registerClientByCallback (
			masterConHandle,
			connectionHandle,
			xconHandleIndex);

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_3  (META_MESSAGE_ERROR, 
				"OpenRecordNotify: [xcon handle=%u, master handle=%#x] "
				"registerClientByCallback failed, return status %#x",
				connectionHandle,
				masterConHandle,
				metaStatus);
		}
	}

	return;
}

/******************************************************************************
*
* closeRecordNotify -- close the recording
*
* This function is called at the close stage of Recording. It un-register all clients,
* sends free notification to all clients and cleans all related connection 
* information
*
* INPUTS
*		masterConHandle			Metadata Context
*
* OUTPUTS
*		returns					none
******************************************************************************/
static void closeRecordNotify	(META_CONTEXT		masterConHandle)
{
	META_STATUS						metaStatus;
	META_EXT_RASP_HANDLE			clientHandle;
	META_EXT_RASP_FREE_LISTENER		raspFreeListener;
	META_EXT_RASP_USER_COOKIE		cookie;
	XUSHORT							i;
	XUSHORT							j;
	XUSHORT							k;
	XBOOL							bFoundXconContext;
	MASTER_CONTEXT_INFO				masterConInfo;

	bFoundXconContext = XFALSE;

	META_PRINT_1  (moduleDebug, "meta_ext_rasp closeRecordNotify (master handle=%#x)...",
		masterConHandle);

	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle, 
										XTRUE, 
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		if	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING)
		{
			return;
		}
	}
	else
	{
		return;
	}
	
	if (requestSem() == NDS_OS_STATUS_OK)
	{
		/* Should the free and un-registration should be here? */
		for (i = 0; i < META_EXT_RASP_MAX_CONTEXTS; i++)
		{
			if (XconContext[i].masterConnHandle == masterConHandle)
			{
				/* Un-register all clients */
				for (j = 0; j < META_EXT_RASP_MAX_RASP_HANDLES; j++)
				{
					raspFreeListener	= (XconContext[i].raspClientContext[j]).raspFreeListener;
					cookie				= (XconContext[i].raspClientContext[j]).cookie;
					clientHandle		= (XconContext[i].raspClientContext[j]).clientHandle;

					if (clientHandle != META_EXT_RASP_INVALID_RASP_HANDLE)
					{
						/* Notify the client about free */
						if (NULL != raspFreeListener)
						{
							META_PRINT_1(moduleDebug, 
								"closeRecordNotify: calling"
								" raspFreeListener for clientHandle=%#x",
								clientHandle);
							(*raspFreeListener) (clientHandle, cookie);
						}
						unRegisterRaspListeners(clientHandle);
					}
				}

				for (j = 0; j < (META_EXT_RASP_EVENT_TYPE_LAST-1); j++)
				{
					for (k = 0; k < META_EXT_RASP_MAX_PIDS; k++)
					{
						XconContext[i].requestedPids[j].pid[k] = META_EXT_RASP_INVALID_PID;
					}
				}
				if(XconContext[i].raspHighConHandle != RASP_NULL_HANDLE)
				{
					metaStatus = MetaRaspRelRaspHighConHandle (XconContext[i].raspHighConHandle);

					XconContext[i].raspHighConHandle = RASP_NULL_HANDLE;	
				}

				XconContext[i].masterConnHandle = META_NULL_HANDLE;				
				bFoundXconContext = XTRUE;
				break;
			}
		}

		if (bFoundXconContext == XFALSE)
		{
			metaStatus = META_FAILURE;

			META_PRINT_1  (META_MESSAGE_ERROR, 
				"closeRecordNotify can not find con %#x.",
				masterConHandle);
		}

		if (releaseSem() != NDS_OS_STATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_ERROR, 
				"closeRecordNotify failed to release semaphore for con %#x.",
				masterConHandle);

			metaStatus = META_FAILURE;
		}
	}
	else
	{
		META_PRINT_1  (META_MESSAGE_ERROR, 
			"closeRecordNotify failed to acquire semaphore for con %#x.",
			masterConHandle);

		metaStatus = META_FAILURE;
	}

	return;
}

/******************************************************************************
*
* registerClientByCallback -- register client to the rasp by callback
*
*
* INPUTS
*		masterConHandle		metadata master contex 
*		connectionHandle	recording xConnection
*
* OUTPUTS
*		META_SUCCESS		if success
*		META_FAUILER		otherwise
*
******************************************************************************/
static META_STATUS registerClientByCallback(META_CONTEXT	masterConHandle,
											XCONNECTION		connectionHandle,
											XULONG			xconHandleIndex)
{
	META_EXT_RASP_HANDLE			raspHandle;
	XULONG							configListenerIndex;
	XULONG							raspClientIndex;
	META_STATUS						metaStatus;
	META_STATUS						tempStatus;
	META_PACKET_NUM					initialPkt;
	META_TIME						initialTime;
	META_EXT_RASP_EVENT_CONF		aRequestedRaspEvents[META_EXT_RASP_MAX_PIDS];
	XULONG							actualPidsArraySize;
	META_EXT_RASP_EVENT_LISTENER	raspEventListener;
	META_EXT_RASP_FREE_LISTENER		raspFreeListener;
	META_EXT_RASP_USER_COOKIE		cookie;
	XULONG							requestedPidsIndex;

	raspHandle	= META_EXT_RASP_INVALID_RASP_HANDLE;

	metaStatus = MetaIndexGetRecordInitialPktAndTime(	masterConHandle,
		&initialPkt,
		&initialTime);
	if (META_SUCCESS == metaStatus)
	{
		for (	configListenerIndex = 0; 
			configListenerIndex < META_EXT_RASP_MAX_LISTENER;
			configListenerIndex++)
		{
			if (NULL != aConfigListener[configListenerIndex])
			{
				/*
				the raspHandle is allocated, if the client doesn't want to 
				register as a "rasp client" or the registration faile, we'll
				reuse the raspHandle
				*/
				if (META_EXT_RASP_INVALID_RASP_HANDLE == raspHandle)
				{
					metaStatus = allocateRaspHandle (xconHandleIndex, &raspClientIndex, &raspHandle);
				}

				if (META_SUCCESS == metaStatus)
				{
					tempStatus = (*aConfigListener[configListenerIndex]) (
						connectionHandle,
						raspHandle,
						initialPkt,
						initialTime,
						META_EXT_RASP_MAX_PIDS,
						aRequestedRaspEvents,
						&actualPidsArraySize,
						&raspEventListener,
						&raspFreeListener, 
						&cookie);

					if (META_SUCCESS != tempStatus)
					{
						META_PRINT_2 (	
							META_MESSAGE_ERROR,
							"registerClientByCallback: [masterConHandle=%#x, "
							"xConnHandle %#x] failed to register client. skipping "
							"this client",
							masterConHandle,
							connectionHandle);
					} 
					else
					{
						if (actualPidsArraySize > 0)
						{
							if (NULL != raspEventListener)
							{
								tempStatus = allocateRaspClient (
									raspHandle,
									xconHandleIndex,
									raspClientIndex,
									raspEventListener,
									raspFreeListener,
									cookie);

								if (META_SUCCESS == tempStatus)
								{
									for (	requestedPidsIndex = 0U;
										requestedPidsIndex < actualPidsArraySize;
										requestedPidsIndex++)
									{
										tempStatus = addRaspEvent (
											raspHandle,
											aRequestedRaspEvents[requestedPidsIndex].pid,
											aRequestedRaspEvents[requestedPidsIndex].raspEventType,
											aRequestedRaspEvents[requestedPidsIndex].raspEventMask,
											aRequestedRaspEvents[requestedPidsIndex].payloadMask,
											XFALSE);

										if (META_SUCCESS != tempStatus)
										{
											META_PRINT_4 (	
												META_MESSAGE_ERROR,
												"registerClientByCallback: [masterConHandle=%#x, "
												"xConnHandle %#x] failed to addRaspEvent [raspHandle=%u pid=%u]. skipping "
												"this event.",
												masterConHandle,
												connectionHandle,
												raspHandle,
												aRequestedRaspEvents[requestedPidsIndex].pid);
										} 
									} /* for */
									/* 
									the raspHadle is in use.
									we reset it in order to avoid reusing it
									*/
									raspHandle = META_EXT_RASP_INVALID_RASP_HANDLE;		
								} /* if META_SUCCESS */
							} /* NULL != raspEventListener */
							else
							{
								META_PRINT_0 (
									META_MESSAGE_ERROR,
									"registerClientByCallback: the client didn't give "
									"a callback function for raspEventListener. This "
									"client won't be registerd");
							}
						} /* actualPidsArraySize > 0 */
					} /* if META_SUCCESS */
				} /* if META_SUCCESS */
				else
				{
					META_PRINT_2 (	
						META_MESSAGE_ERROR,
						"registerClientByCallback: [masterConHandle=%#x, "
						"xConnHandle %#x] allocateRaspHandle failed",
						masterConHandle,
						connectionHandle);

				}
			} /* if listener != NULL */
		} /* for listener*/

		if (META_EXT_RASP_INVALID_RASP_HANDLE != raspHandle)
		{
			/*
			if we allocated a rasp handle that wasn't use, release it now
			*/
			releaseRaspHandle (	raspHandle,
				xconHandleIndex,
				raspClientIndex);
			/* if the release failed we can't handle it */
		}
	}/* if META_SUCCESS */
	else
	{
		META_PRINT_2 (	
			META_MESSAGE_ERROR,
			"registerClientByCallback: [masterConHandle=%#x, "
			"xConnHandle %#x] MetaIndexGetRecordInitialPktAndTime failed.",
			masterConHandle,
			connectionHandle);
	}

	return metaStatus;
}

/******************************************************************************
*
* allocateRaspHandle -- allocate rasp client handle
*
* This function allocate rasp handle 
*
*
* INPUTS
*		xconHandleIndex		the index of the rasp handle in the xConn array 
*
* OUTPUTS
*		pRaspClientIndex	the index of the rasp handle in clients array
*		pRaspHandle			rasp handle
*		META_SUCCESS		if success
*		META_FAUILER		otherwise
*
******************************************************************************/

static META_STATUS allocateRaspHandle (
									   int						xconContextIndex,
									   XULONG					*pRaspClientIndex,
									   META_EXT_RASP_HANDLE	*pRaspHandle)
{
	XULONG			i;
	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

	*pRaspHandle = META_EXT_RASP_INVALID_RASP_HANDLE;

	for (i = 0U; i < (XUSHORT)META_EXT_RASP_MAX_RASP_HANDLES; i++)
	{
		if (XconContext[xconContextIndex].raspClientContext[i].clientHandle 
			== META_EXT_RASP_INVALID_RASP_HANDLE)
		{
			*pRaspHandle = (META_EXT_RASP_HANDLE)(((XconContext[xconContextIndex].masterConnHandle & 0xFFFF) << 16) | i);
			XconContext[xconContextIndex].raspClientContext[i].clientHandle = *pRaspHandle;
			META_PRINT_1 (
				moduleDebug,
				"allocateRaspHandle: new rasp handle (%#x) was allocated",
				*pRaspHandle);
			break;
		}
	}

	if (META_EXT_RASP_INVALID_RASP_HANDLE == *pRaspHandle)
	{
		metaStatus = META_FAILURE;
		META_PRINT_1 (
			META_MESSAGE_ERROR,
			"allocateRaspHandle: failed to find a free slot for new rasp handle. "
			"[xconContextIndex = %#x]",
			xconContextIndex);
	} 

	*pRaspClientIndex = i;

	return (metaStatus);
}

/******************************************************************************
*
* allocateRaspClient -- allocate rasp client
*
* This function allocat rasp client according to the location in the rasps array
*
*
* INPUTS
*		raspHandle			rasp handle
*		xconHandleIndex		the index of the rasp handle in the xConn array 
*		raspClientIndex		the index of the rasp handle in clients array
*		raspEventListener	listener to be called for each requested RASP event
*		raspFreeListener	listener to be called when RASP is closed
*		cookie				cookie that will be used when raspEventListener
*							and raspFreeListener are called
*
* OUTPUTS
*		META_SUCCESS		if success
*		META_FAUILER		otherwise
*
******************************************************************************/

static META_STATUS allocateRaspClient (
									   META_EXT_RASP_HANDLE				raspHandle,
									   XULONG							xconHandleIndex,
									   XULONG							raspClientIndex,
									   META_EXT_RASP_EVENT_LISTENER		raspEventListener,
									   META_EXT_RASP_FREE_LISTENER		raspFreeListener,
									   META_EXT_RASP_USER_COOKIE		cookie)
{
	META_STATUS	metaStatus;
	int			j;
	int			k;

	metaStatus = META_SUCCESS;

	if (XconContext[xconHandleIndex].raspClientContext[raspClientIndex].clientHandle != raspHandle)
	{
		META_PRINT_1 (
			META_MESSAGE_ERROR,
			"allocateRaspClient: failed to find mach to the given rasp handle [%#x]",
			raspHandle);

		metaStatus = META_FAILURE;
	}
	else
	{
		XconContext[xconHandleIndex].raspClientContext[raspClientIndex].raspEventListener = raspEventListener;
		XconContext[xconHandleIndex].raspClientContext[raspClientIndex].raspFreeListener  = raspFreeListener;
		XconContext[xconHandleIndex].raspClientContext[raspClientIndex].cookie = cookie;

		for (j = 0; j < (META_EXT_RASP_EVENT_TYPE_LAST-1); j++)
		{
			for (k = 0; k < META_EXT_RASP_MAX_PIDS; k++)
			{
				XconContext[xconHandleIndex].raspClientContext[raspClientIndex].requestedRaspEvent[j].raspEvent[k].pid = META_EXT_RASP_INVALID_PID;
			}
		}
	}

	return metaStatus;
}

/******************************************************************************
*
* releaseRaspHandle -- release rasp client handle
*
* This function release rasp handle according to the location in the rasps array
*
*
* INPUTS
*		raspHandle			rasp handle
*		xconHandleIndex		the index of the rasp handle in the xConn array 
*		raspClientIndex		the index of the rasp handle in clients array
*
* OUTPUTS
*		META_SUCCESS		if success
*		META_FAUILER		otherwise
*
******************************************************************************/

static META_STATUS releaseRaspHandle (	META_EXT_RASP_HANDLE	raspHandle,
									  XULONG					xconHandleIndex,
									  XULONG					raspClientIndex)
{
	META_STATUS		metaStatus;

	metaStatus	= META_SUCCESS;

	if (XconContext[xconHandleIndex].raspClientContext[raspClientIndex].clientHandle 
		!= raspHandle)
	{
		META_PRINT_1 (
			META_MESSAGE_ERROR,
			"allocateRaspClient: failed to find mach to the given rasp handle [%#x]",
			raspHandle);

		metaStatus = META_FAILURE;
	}
	else
	{
		XconContext[xconHandleIndex].raspClientContext[raspClientIndex].clientHandle 
			= META_EXT_RASP_INVALID_RASP_HANDLE;
	}

	return metaStatus;
}


/******************************************************************************
*
* AddNewClient -- add new client for specific connection
*
* This function add new client to open connection. it initiates the relevant 
* for that client and allocates new handle for that client

*
* INPUTS
*		raspEventListener		pointer to callback function that will be  
*								called when requested RASP event occurs
*		raspFreeListener		pointer to callback function that will be  
*								called when connection is closed
*		cookie					The cookie that will be used when 
*								raspEventListener and raspFreeListener 
*								are called
*		XconContextIndex		The index to the required connection in the 
*								connection array
*
* OUTPUTS
*		pRaspHandle				new allocated rasp handle
******************************************************************************/

static void addNewClient(META_EXT_RASP_EVENT_LISTENER	raspEventListener,
						 META_EXT_RASP_FREE_LISTENER	raspFreeListener,
						 META_EXT_RASP_USER_COOKIE		cookie,
						 XUSHORT						XconContextIndex,
						 META_EXT_RASP_HANDLE		   *pRaspHandle)
{
	META_STATUS		metaStatus;
	XULONG			raspClientIndex;





	allocateRaspHandle(	XconContextIndex,
		&raspClientIndex, 
		pRaspHandle);

	metaStatus = allocateRaspClient(	*pRaspHandle, 
		XconContextIndex, 
		raspClientIndex,
		raspEventListener,
		raspFreeListener,
		cookie);

	if (META_SUCCESS != metaStatus)
	{
		releaseRaspHandle(	*pRaspHandle,
			XconContextIndex,
			raspClientIndex);

		*pRaspHandle = META_EXT_RASP_INVALID_RASP_HANDLE;
		META_PRINT_1 (
			META_MESSAGE_ERROR,
			"addNewClient: allocateRaspClient failed. current status %#x",
			metaStatus);
	}
}

/******************************************************************************
*
* GetContextByClientHandle -- Get xconnection context and client context 
*
* This function is called to get the xconnection context and its client 
* context if valid else the contexts are set to NULL.
* The upper 2 bytes contains the 2 low bytes of master context and the lower
* 2 bytes contains the client index for that connection
*
*
* INPUTS
*		raspHandle			client handle 
*
* OUTPUTS
*		pClientContext	pointer to client context if client handle valid
*		pClientContext	pointer to connection context if client handle valid
*
******************************************************************************/
static void	getContextByClientHandle(META_EXT_RASP_HANDLE				raspHandle, 
									 META_EXT_RASP_ClientContext		  **pClientContext,
									 META_EXT_RASP_XconContext    **pXconContext)
{

	XUSHORT	i;
	XUSHORT	XconContextIndex = META_EXT_RASP_MAX_CONTEXTS;
	XUSHORT	clientContextIndex;


	*pClientContext = NULL;
	*pXconContext = NULL;

	/* Get the xconnection context index */
	for (i = 0; i < META_EXT_RASP_MAX_CONTEXTS; i++)
	{
		if (((unsigned long)(XconContext[i].masterConnHandle) & 0xFFFF) == (((unsigned long)raspHandle >> 16) & 0xFFFF))
		{
			XconContextIndex = i;
			break;
		}
	}

	if (XconContextIndex < META_EXT_RASP_MAX_CONTEXTS)
	{
		/* Media conn context index is valid - now check that the client context is valid */
		clientContextIndex = (XUSHORT)(raspHandle & 0xFFFF);

		if ((clientContextIndex < META_EXT_RASP_MAX_RASP_HANDLES) &&
			(XconContext[XconContextIndex].raspClientContext[clientContextIndex].clientHandle != META_EXT_RASP_INVALID_RASP_HANDLE))
		{
			*pClientContext = &(XconContext[XconContextIndex].raspClientContext[clientContextIndex]);
			*pXconContext = &(XconContext[XconContextIndex]);
		}
	}

	return;
}


/******************************************************************************
*
* raspNotify -- callback function to notify about new RASP event
*
* This function is called when new RASP event is detected. 
*
* INPUTS
*		contextHandle		Metadata Context
*		pMetaRaspEvent		RASP events
*
* OUTPUTS
******************************************************************************/
static int raspNotify (META_CONTEXT				contextHandle,
					   const META_RASP_EVENT   *pMetaRaspEvent)
{

	META_EXT_RASP_XconContext  *pMedia_conn_context = NULL;
	META_EXT_RASP_EVENT_INFO	rasp_event_info;
	XUSHORT						i;
	XUSHORT						j;
	XUSHORT						raspIndex;



	if (requestSem() == NDS_OS_STATUS_OK)
	{

		/* Check which one of the clients register to the event */
		for (i = 0; i < META_EXT_RASP_MAX_CONTEXTS; i++)
		{
			if (XconContext[i].masterConnHandle == contextHandle)
			{
				pMedia_conn_context = &XconContext[i];
				break;
			}
		}

		if (pMedia_conn_context == NULL)
		{
			/* Rivki - what should I return ?? */
		}
		else
		{
			for (i = 0; i < META_EXT_RASP_MAX_RASP_HANDLES; i++)
			{
				getIndexFromRaspType(pMetaRaspEvent->event_type, &raspIndex);

				if (raspIndex != INVALID_RASP_TYPE)
				{
					for (j = 0; j < META_EXT_RASP_MAX_PIDS; j++)
					{
						if ((((pMedia_conn_context->raspClientContext[i]).requestedRaspEvent[raspIndex].raspEvent[j].pid == pMetaRaspEvent->pid) &&
							(((pMedia_conn_context->raspClientContext[i]).requestedRaspEvent[raspIndex].raspEvent[j].raspEventMask) & (pMetaRaspEvent->eventDescriptor))) != 0)
						{

							rasp_event_info.packetNumber = pMetaRaspEvent->packetNumber;
							rasp_event_info.time = pMetaRaspEvent->time;
							rasp_event_info.raspEventDescriptor	= (META_EXT_RASP_EVENT)(pMetaRaspEvent->eventDescriptor & 
								(pMedia_conn_context->raspClientContext[i]).requestedRaspEvent[raspIndex].raspEvent[j].raspEventMask);
							rasp_event_info.pid						= (META_EXT_RASP_PID)(pMetaRaspEvent->pid);
							rasp_event_info.pcr32					= (XULONG)(pMetaRaspEvent->pcr32);

							/* If client requested the payload */

							if ((((pMedia_conn_context->raspClientContext[i]).requestedRaspEvent[raspIndex].raspEvent[j].payloadMask) & (pMetaRaspEvent->eventDescriptor)) != 0) 
							{
								rasp_event_info.pPacketPayload = pMetaRaspEvent->pPacketPayload;
								rasp_event_info.payloadLength  = pMetaRaspEvent->payloadLength;
							}
							else
							{
								rasp_event_info.pPacketPayload			= NULL;
								rasp_event_info.payloadLength			= 0;
							}

							(pMedia_conn_context->raspClientContext[i]).raspEventListener(
								(pMedia_conn_context->raspClientContext[i]).clientHandle,
								(pMedia_conn_context->raspClientContext[i]).requestedRaspEvent[raspIndex].raspEventType,
								rasp_event_info,
								(pMedia_conn_context->raspClientContext[i]).cookie);
						}		
					}
				}
				else
				{
					/* Rivki - What should I return ??? */
				}

			}
		}

		releaseSem();
	}


	return 0;
}

static XLONG requestSem(void)
{
	return (NDS_OS_RequestSemaphore (meta_ext_rasp_semaphore));
}

static XLONG releaseSem(void)
{
	return (NDS_OS_ReleaseSemaphore (meta_ext_rasp_semaphore));
}

/******************************************************************************
*
* GetRaspTypeFromIndex -- Get RASP type
*
*
* INPUTS
*		eventIndex		Index of the RASP type
*
* OUTPUTS
*		pRaspType	RASP type
******************************************************************************/
static void getRaspTypeFromIndex(XUSHORT eventIndex, META_EXT_RASP_EVENT_TYPE *pRaspType)
{
	switch (eventIndex)
	{
	case 0:
		*pRaspType = META_EXT_RASP_EVENT_TYPE_RASP;
		break;
	default:
		*pRaspType = META_EXT_RASP_EVENT_TYPE_INVALID;
		break;
	}
	return;
}


/******************************************************************************
*
* GetIndexFromRaspType -- Get index to the relevant RASP array for the client.
*                         RASP arrays are ordered according to their type. This 
*						   is correct for each client in each connection
*
* INPUTS
*		raspType	RASP type
*
* OUTPUTS
*		pIndex		Index of the RASP type
******************************************************************************/
static void getIndexFromRaspType(META_EXT_RASP_EVENT_TYPE raspType, XUSHORT *pIndex)
{

	switch (raspType)
	{
	case META_EXT_RASP_EVENT_TYPE_RASP:
		*pIndex = 0;
		break;
	default:
		*pIndex = INVALID_RASP_TYPE;
		break;
	}
	return;
}

