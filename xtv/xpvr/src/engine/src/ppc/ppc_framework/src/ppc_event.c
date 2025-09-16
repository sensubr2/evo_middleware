/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: ppc_event.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module implements the PPC event handling
  API. It is part of the PPC Framework. Events are handled synchronously. If
  asynchronous handling is required, a front end context switcher should be
  implemented before making the call the PpcEVENT. (See IMPORT_LISTENER, a
  generic front end to the CTM which, among other things, performs a context
  switch to free the CTM before calling to the PPC Framework).

  General Event Handling
  ----------------------

  Events are classified and grouped by their source. A single API is used
  for events from a specific source, using a data type declared in
  "ppc_event.h" to input the information into "PpcEVENT".

  Event handling proceeds through the following standard steps:

	(1) Translate the name of the event from PpcEVENT name space to
		PpcSOURCE_EVENT name space.

	(1) Build an EVENT KEY from the event. This key contains unique
		values which identify the entity on which the event occurred.
		(Example: a download progress event is keyed by prog id.). An
		event key may contain more than one data item.) The Event Key
		also contains the name of the event which occurred.

	(2) Adjust monitoring based on the source event/event_key pair.
		If the event indicates that a monitor should be started, start one.
		If it indicates that one or more monitors should be stopped, stop them.

	(3) Notify existing (or new) monitors which have a configuration that
		expresses an interest in the given event. 

	(4) Destroy any monitors which self-indicate that they should now be removed.

  See PpcEVENT_TriggerFromImportListener() for an example.
 

  Query Events
  ------------
  Query events are different than general event handling. They are processed 
  by a direct call to the project-specific logic, PpcLOGIC. See PpcEVENT_StateQuery.


  Data Lookup Events
  ------------------
  Data lookups proceed through the following general steps

  (1) Iterate through the existing monitors to find one (or more) which match
      the given input data (usually a key value such as prog Id).

  (2) Extract the data needed by the lookup API and return it.

  See PpcEVENT_GetProgramByMonitorHandle() for an example.

 \******************************************************************************/

/*********************************************************/
/*						  Events						 */
/*********************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "pvr_common.h"

#include "ppc_logic_interface.h"	/* Declares APIs which must be implemented
									 * by the project-specific PpcLogic */

#include "ppc_service_package.h"	/* Declares Service Interface (internal). */
#include "ppc_monitor.h"			/* Declares Monitoring Interface */
#include "ppc_source_key.h"			/* Declares Source Event/Information Interface */

#include "ppc_event_key.h"			/* Declares Event Key Type */

/* The following APIs are implemented within this file. */
#include "ppc_event.h"


/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC_EVENT", PVR)

PRVFUNC XBOOL					PpcEVENTsourceKeyIsMatch(
									XUSHORT monitor_index,
									PPC_SOURCE_KEY source_key);

/* Framework functions: Do not change */
PRVFUNC XSTATUS					PpcEVENTadjustMonitors(
									PPC_EVENT_KEY		event_key,
									XLOCATOR *			pDest,
									PBAG_HANDLE			pbag_handle);

PRVFUNC void					PpcEVENTfindAndTriggerMonitors(PPC_EVENT_KEY event_key);

PRVFUNC void					PpcEVENTtriggerMonitor(
									PPC_SERVICE_ID		service_id,
									PPC_SOURCE_KEY		source_key,
									XUSHORT				monitor_index,
									XBOOL				*pRemove);

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/

/******************************************************************************/
/*								General Event Handling						  */
/******************************************************************************/

PKGFUNC XSTATUS PpcEVENT_TriggerFromImportListener(PPC_IMPORT_LISTENER_EVENT event)
{
	XDEBUG_DEFINE_FUNC("PpcEVENT_TriggerFromImportListener")
	XSTATUS					stat         = X_OK;

	PPC_EVENT_KEY			event_key;

	if (stat == X_OK)
	{
		/* Create event key from the event. */
		switch (event.event_code)
		{
			case PPC_IMPORT_LISTENER_EVENT_TRANSFER_STARTED:

				PpcEventKey_InitKey(&event_key,
					PPC_SOURCE_IMPORT_LISTENER,
					PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_STARTED);

				PpcEventKey_SetProgId(&event_key, event.prog_id);
				break;

			case PPC_IMPORT_LISTENER_EVENT_TRANSFER_STOPPED:
				PpcEventKey_InitKey(&event_key,
					PPC_SOURCE_IMPORT_LISTENER,
					PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_STOPPED);

				PpcEventKey_SetProgId(&event_key, event.prog_id);
				break;

			case PPC_IMPORT_LISTENER_EVENT_TRANSFER_PROGRESS:
				PpcEventKey_InitKey(&event_key,
					PPC_SOURCE_IMPORT_LISTENER,
					PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_PROGRESS);

				PpcEventKey_SetProgId(&event_key, event.prog_id);
				break;
		}
	}

	
	if (stat == X_OK)
	{
		/* Start or stop monitors as needed. */
		stat = PpcEVENTadjustMonitors(
							event_key,
							(XLOCATOR *) 0,
							PBAG_HANDLE_ILLEGAL);
	}

	if (stat == X_OK) {
		/* Trigger evaluation. */
		PpcEVENTfindAndTriggerMonitors(event_key);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcEVENT_TriggerFromRequest(PPC_REQUEST_EVENT event)
{
	XDEBUG_DEFINE_FUNC("PpcEVENT_TriggerFromRequest")
	XSTATUS				stat				= X_OK;

	PPC_EVENT_KEY		event_key;

	PPC_MONITOR_HANDLE	monitor_handle = PPC_MONITOR_HANDLE_ILLEGAL;
	XPROGRAM_ID			prog_id = XPROGRAM_ID_ILLEGAL;

	XLOCATOR *			pDest				= (XLOCATOR *) 0;
	PBAG_HANDLE			pbag_handle			= PBAG_HANDLE_ILLEGAL;

	if (stat == X_OK)
	{
		/* Create event key from the event. */
		switch(event.event_code)
		{
			case PPC_REQUEST_EVENT_START_MONITORING_DOWNLOAD:
				monitor_handle	= event.monitor_handle;
				prog_id			= event.data.monitor_download.prog_id;

				pDest			= event.data.monitor_download.pDest;
				pbag_handle		= event.data.monitor_download.pbag_handle;

				PpcEventKey_InitKey(&event_key,
						PPC_SOURCE_REQUEST,
						PPC_SOURCE_EVENT_REQUEST_START_TRANSFER_MONITOR);

				PpcEventKey_SetProgId(&event_key, prog_id);
				PpcEventKey_SetPpcMonitorHandle(&event_key, monitor_handle);

				break;

			case PPC_REQUEST_EVENT_STOP_MONITORING_DOWNLOAD:
				monitor_handle	= event.monitor_handle;
				PpcEventKey_InitKey(&event_key,
						PPC_SOURCE_REQUEST,
						PPC_SOURCE_EVENT_REQUEST_STOP_TRANSFER_MONITOR);

				PpcEventKey_SetPpcMonitorHandle(&event_key, monitor_handle);

				break;
		}
	}

	if (stat == X_OK)
	{
		/* Start or stop monitors as needed. */
		stat = PpcEVENTadjustMonitors(
						event_key,
						pDest,
						pbag_handle);
	}

	if (stat == X_OK) {
		/* Trigger evaluation. */
		PpcEVENTfindAndTriggerMonitors(event_key);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/

/******************************************************************************/
/*								Data Lookup Event Handling					  */
/******************************************************************************/
PKGFUNC XSTATUS PpcEVENT_GetProgramByMonitorHandle(
					PPC_MONITOR_HANDLE monitor_handle,
					XPROGRAM_ID *pProg_id)
{
	XDEBUG_DEFINE_FUNC("PpcEVENT_GetProgramByMonitorHandle")
	XSTATUS				stat = X_OK;
	XUSHORT				monitor_index;
	PPC_SOURCE_KEY		source_key;

	stat = XSTATUS_INVALID_HANDLE;

	*pProg_id = XPROGRAM_ID_ILLEGAL;

	for (monitor_index = PpcMON_Begin();
		 monitor_index != PpcMON_End();
		 monitor_index = PpcMON_Next(monitor_index))
	{
		(void) PpcMON_GetSourceKey(monitor_index, &source_key);
		
		if (PpcSourceKey_GetMonitorHandle(source_key) == monitor_handle)
		{
			*pProg_id = PpcSourceKey_GetProgId(source_key);
			stat = X_OK;
		}
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
/* Framework Function - do not change */

/******************************************************************************/
/*								Query Event Handling						  */
/******************************************************************************/
PKGFUNC XSTATUS PpcEVENT_StateQuery(
					PPC_STATE_QUERY state_query,
					XPROGRAM_ID prog_id,
					PBAG_HANDLE pbag_handle,
					PPC_STATE *pAnswer)
{
	XDEBUG_DEFINE_FUNC("PpcEVENT_StateQuery")
	XSTATUS			stat = X_OK;
	PPC_SOURCE_KEY	source_key;

	PpcSourceKey_KeyInit(&source_key);
	PpcSourceKey_SetProgId(&source_key, prog_id);

	/* API call to PPC Logic */
	stat = PpcLogic_StateQuery(
				state_query,
				source_key,
				pbag_handle,
				pAnswer);

	return stat;
}


/******************************************************************************/
/*								Playback time estimation 				  */
/******************************************************************************/

PKGFUNC XSTATUS PpcEVENT_GetTimeForReadyForPB(
					PPC_MONITOR_HANDLE monitor_handle,
					XDURATION	*readforpbinMs)
{
	XDEBUG_DEFINE_FUNC("PpcEVENT_GetTimeForReadyForPB")
	XSTATUS				stat = XSTATUS_INVALID_HANDLE;
	XUSHORT				monitor_index;
	PPC_SOURCE_KEY		source_key;
	PPC_SERVICE_ID 		Service_id;

	for (monitor_index = PpcMON_Begin();
		 monitor_index != PpcMON_End();
		 monitor_index = PpcMON_Next(monitor_index))
	{
		(void) PpcMON_GetSourceKey(monitor_index, &source_key);
		
		if (PpcSourceKey_GetMonitorHandle(source_key) == monitor_handle)
		{
			stat = X_OK;
			break;
		}
	}

	if(stat == X_OK)
	{
		stat = PpcMON_GetServiceId(monitor_index,&Service_id);

	}		 
	if(stat == X_OK)
	{
		stat = PpcLogic_GetTimeForReadyForPB(
									source_key,
									Service_id,
									readforpbinMs );	
	}
	
	return stat;
}



/******************************************************************************\
  \Private function bodies
\******************************************************************************/

/********************************/
/* Private Service Functions    */
/********************************/

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL PpcEVENTsourceKeyIsMatch(
					XUSHORT monitor_index,
					PPC_SOURCE_KEY source_key)
{
	XDEBUG_DEFINE_FUNC("PpcEVENTsourceKeyIsMatch")
	XBOOL				is_matched = XFALSE;
	PPC_SOURCE_KEY		monitor_source_key;
	XBOOL				at_least_one_matched = XFALSE;

	XPROGRAM_ID			monitor_prog_id;
	XPROGRAM_ID			source_key_prog_id;

	PPC_MONITOR_HANDLE	monitor_ppc_monitor_handle;
	PPC_MONITOR_HANDLE	source_key_ppc_monitor_handle;

	(void) PpcMON_GetSourceKey(monitor_index, &monitor_source_key);

	monitor_prog_id					= PpcSourceKey_GetProgId(monitor_source_key);
	monitor_ppc_monitor_handle		= PpcSourceKey_GetMonitorHandle(monitor_source_key);

	source_key_prog_id				= PpcSourceKey_GetProgId(source_key);
	source_key_ppc_monitor_handle	= PpcSourceKey_GetMonitorHandle(source_key);


	/* Check constraints and break as soon as one fails. */
	/* Only if all succeed will "is_matched" be set to XTRUE. */

	do {
		/* Check Prog Id */
		if ((monitor_prog_id != XPROGRAM_ID_ILLEGAL) &&
			(source_key_prog_id  != XPROGRAM_ID_ILLEGAL))
		{
			if (monitor_prog_id != 
				source_key_prog_id) {
				break; /* Prog Id's don't match */
			}
			at_least_one_matched = XTRUE;
		}

		/* Check Monitor Handle */
		if ((monitor_ppc_monitor_handle    != PPC_MONITOR_HANDLE_ILLEGAL) &&
			(source_key_ppc_monitor_handle != PPC_MONITOR_HANDLE_ILLEGAL))
		{
			if (monitor_ppc_monitor_handle !=
				source_key_ppc_monitor_handle) {
				break; /* Monitor Handle's don't match */
			}
			at_least_one_matched = XTRUE;
		}

		/* All constraints succeeded. */

		/*
		 * Only indicate a "match" if at least one value matched, otherwise
		 * it's a "null match", which should fail.
		 */
		if (at_least_one_matched) {
			is_matched = XTRUE;
		}

		break;

	} while(1);

	return is_matched;
}

/*----------------------------------------------------------------------------*/

/* Framework functions. Do not change. */

/**************************/
/*  Monitoring Adjustment */
/**************************/

PRVFUNC XSTATUS PpcEVENTadjustMonitors(
					PPC_EVENT_KEY	event_key,
					XLOCATOR		 *pDest,
					PBAG_HANDLE		 pbag_handle)
/*!<
  \Description: Adjust monitoring based on the event.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcEVENTadjustMonitors")
	XSTATUS						stat					= X_OK;
	XUSHORT						service_index;
	XUSHORT						monitor_index;
	
	PPC_SERVICE_ID				service_id;
	PPC_SOURCE_KEY				source_key;

	PPC_SOURCE_EVENT			source_event = PpcEventKey_GetSourceEvent(event_key);

	/* Iterate over the list of active services... */
	for (service_index = PpcSVC_Begin();
		 (stat == X_OK) && (service_index != PpcSVC_End());
		 service_index = PpcSVC_Next(service_index))
	{
		if (PpcSVC_IsStartEvent(service_index, source_event))
		{
			/* Convert to service Id (which the PpcLogic interface requires.) */
			service_id = PpcSVC_GetServiceId(service_index);

			/* Project specific:										   */
			/* Determine the source key values associated with the event.  */
			/* e.g. the program id or other data used to identify sources. */

			stat = PpcLogic_GetEventSourceKey(service_id, event_key, &source_key);

			if ((stat == X_OK) &&
				PpcLogic_ValidateStartEvent(
						service_id,
						source_event,
						source_key,
						pbag_handle))
			{
				stat = PpcMON_StartMonitor(
						service_id,
						source_key,
						pDest,
						source_event,  /* Save "last event" */
						pbag_handle);
			}

		} else if (PpcSVC_IsStopEvent(service_index, source_event)) {
			/* Convert to service Id (which the PpcLogic interface requires.) */
			service_id = PpcSVC_GetServiceId(service_index);

			/* Project specific:										   */
			/* Determine the source key values associated with the event.  */
			/* e.g. the program id or other data used to identify sources. */

			stat = PpcLogic_GetEventSourceKey(service_id, event_key, &source_key);

			/* Skip this if the PpcLogic had any problem converting the event_key    */
			/* to a source key, since the stop decision is based on the source key.  */
			if (stat == X_OK) {
				/* Traverse the running monitors to find those	*/
				/* which need to stop and stop them.			*/

				for (monitor_index = PpcMON_BeginByServiceId(service_id);
					 monitor_index != PpcMON_End();
					 monitor_index = PpcMON_NextByServiceId(service_id, monitor_index))
				{
					if (PpcEVENTsourceKeyIsMatch(monitor_index, source_key)) {
						stat = PpcMON_StopMonitor(monitor_index);
					}
				}
			}
		}
	}
	return stat;
}


/***************/
/*  Evaluation */
/***************/

/*----------------------------------------------------------------------------*/
PRVFUNC void PpcEVENTfindAndTriggerMonitors(PPC_EVENT_KEY  event_key)
/*!<
  \Description: Trigger interested monitors.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcEVENTfindAndTriggerMonitors")
	XSTATUS				stat = X_OK;
	XSTATUS				stop_stat = X_OK; /* Debugging assist */

	XUSHORT				service_index;

	XUSHORT				monitor_index;
	PPC_SOURCE_KEY		monitor_source_key;
	PPC_SERVICE_ID		monitor_service_id;

	PPC_SOURCE_KEY		source_key;
	XBOOL				remove_it;

	/* Iterate through the current list of monitors. */
	for (monitor_index = PpcMON_Begin();
		 monitor_index != PpcMON_End();
		 monitor_index = PpcMON_Next(monitor_index))
	{
		(void) PpcMON_GetServiceId(monitor_index, &monitor_service_id);
		(void) PpcMON_GetSourceKey(monitor_index, &monitor_source_key);

		/* Get an iterator which points to the current monitor's service. */
		service_index = PpcSVC_GetIterator(monitor_service_id);

		/*
		 * Extract the "sources" associated with the monitor and see if the
		 * "source" of the event being processed is among those in the list.
		 * This is what constitutes potential "Interest" in the event.
		 *
		 * Enter the body of the "IF" to check if the entity which caused this
		 * event is being monitored by the currently-iterated monitor, and trigger
		 * the monitor to handle the event. This determination is a two-step process:
		 *
		 * (1) Generate a source key from the event key. This is project-specific
		 *     and is performed by the PpcLogic. It's purpose is to produce
		 *     project-specific data (prog Id's, monitor handles, etc) from the event.
		 *
		 * (2) Check the resulting source key against the currently iterated monitor.
		 *     If there is a match, notify the monitor of the event.
		 *
		 */
		if (PpcSVC_GetSourceList(service_index) & PpcEventKey_GetSource(event_key)) {

			/* Generate a source key dataset from the event key */
			/* This source key will be used to match against monitors. */
			stat = PpcLogic_GetEventSourceKey(
						monitor_service_id,
						event_key,
						&source_key);

			/*
			 * If the (generated) source key matches the monitor, this constitutes
			 * definite "Interest" in the event. The monitor logic will be notified.
			 */
			if (PpcEVENTsourceKeyIsMatch(monitor_index, source_key)) {

				/* Save the event in the monitor, for use by the PpcLogic if needed. */
				PpcMON_SetLastEventByIndex(
							monitor_index,
							PpcEventKey_GetSourceEvent(event_key));

				/*
				 * Notify the monitoring "logic" that an event of interest occurred...
				 * "Remove" indicates whether the PpcLogic requests the monitor to be
				 * removed.
				 */

				remove_it = XFALSE;

				PpcEVENTtriggerMonitor(
					monitor_service_id,
					monitor_source_key,
					monitor_index,
					&remove_it);

				if (remove_it == XTRUE)
				{
					stop_stat = PpcMON_StopMonitor(monitor_index);

					/* Update stat if there have been no errors until now. */
					if (stat == X_OK)
						stat = stop_stat;
				}
			}
		}
	}
	return;
}


/*----------------------------------------------------------------------------*/

PRVFUNC void PpcEVENTtriggerMonitor(
					PPC_SERVICE_ID	service_id,
					PPC_SOURCE_KEY  source_key,
					XUSHORT			monitor_index,
					XBOOL			*pRemove)
{
	XDEBUG_DEFINE_FUNC("PpcEVENTtriggerMonitor")
	PBAG_HANDLE pbag_handle;

	*pRemove = XFALSE;

	PpcMON_GetPbagByIndex(monitor_index, &pbag_handle);

	/* API call to PPC Logic. */

	PpcLogic_Evaluate(
			service_id,
			source_key,
			pbag_handle,
			pRemove);

	return;
}
