/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: ppc_event_key.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module implements the PPC event key
  API. It is part of the PPC Framework. Event keys, as the name implies,
  contain the key information associated with an event. The data within enables
  the project-specific implementation of PpcLOGIC to obtain all the data needed
  from the event-generating sources in order to process the event further.
  See PpcEVENTfindAndTriggerMonitors(), where the event key is handed to the 
  PpcLOGIC to generate information which can help identify which monitors need
  to be informed of the event.

  Event keys are tagged by the event for which the key is created. This tag
  dictates which data items are allowed. For example, a download progress report
  has with it a program id, but no monitor handle. To aid in software reliability,
  this fact is encoded in the Event Key API implementations, below. See, for
  example PpcEventKeyValidForPpcMonitorHandle() which prohibits download
  progress report events from setting the PpcMonitorHandle.

 \******************************************************************************/

/*********************************************************/
/*						  Event Keys					 */
/*********************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "pvr_common.h"
#include "xtvtypes.h"
#include "ppc.h"					/* Declares PPC public types */
#include "ppc_types.h"
#include "ppc_event_key.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC_EVENT_KEY", PVR)

/*****************************************************************************\
  Private Function Declarations
\*****************************************************************************/
PRVFUNC void PpcEventKeyValidForProgId(PPC_EVENT_KEY *pKey, XBOOL *pValid);
PRVFUNC void PpcEventKeyValidForPpcMonitorHandle(PPC_EVENT_KEY *pKey, XBOOL *pValid);

/*----------------------------------------------------------------------------*/

PKGFUNC void PpcEventKey_InitKey(
			PPC_EVENT_KEY *pKey,
			PPC_SOURCE source,
			PPC_SOURCE_EVENT source_event)
{
	XDEBUG_DEFINE_FUNC("PpcEventKey_InitKey")
	XBOOL valid = XFALSE;

	/* Verify relationship between source and source event */
	switch (source) {
		case PPC_SOURCE_IMPORT_LISTENER:
			switch (source_event) {
				case PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_STARTED:
				case PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_STOPPED:
				case PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_PROGRESS:
					valid = XTRUE;
					break;

				default:
					XDEBUG_ASSERT_ZERO("missing or incorrect source event "
										"for PPC_SOURCE_IMPORT_LISTENER");
					break;
			}
			break;

		case PPC_SOURCE_REQUEST:
			switch (source_event) {
				case PPC_SOURCE_EVENT_REQUEST_START_TRANSFER_MONITOR:
				case PPC_SOURCE_EVENT_REQUEST_STOP_TRANSFER_MONITOR:
					valid = XTRUE;
					break;

				default:
					XDEBUG_ASSERT_ZERO("missing or incorrect source event "
										"for PPC_SOURCE_REQUEST");
					break;
			}
			break;

		default:
			XDEBUG_ERROR_1(0u,"unknown source type: %d", source);
			XDEBUG_ASSERT( 0 );
			break;
	}

	if (valid) {
		pKey->source				  = source;
		pKey->source_event			  = source_event;
		pKey->data.prog_id			  = XPROGRAM_ID_ILLEGAL;
		pKey->data.ppc_monitor_handle = PPC_MONITOR_HANDLE_ILLEGAL;
	} else {
		pKey->source		= PPC_SOURCE_ILLEGAL;
		pKey->source_event	= PPC_SOURCE_EVENT_NONE;
	}

	return;
}

/*----------------------------------------------------------------------------*/

PKGFUNC void PpcEventKey_SetProgId(
			PPC_EVENT_KEY *pKey,
			XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC("PpcEventKey_SetProgId")
	XBOOL valid = XFALSE;
	PpcEventKeyValidForProgId(pKey, &valid);

	if (valid)
		pKey->data.prog_id = prog_id;
}

/*----------------------------------------------------------------------------*/

PKGFUNC void PpcEventKey_SetPpcMonitorHandle(
			PPC_EVENT_KEY *pKey,
			PPC_MONITOR_HANDLE ppc_monitor_handle)
{
	XDEBUG_DEFINE_FUNC("PpcEventKey_SetPpcMonitorHandle")
	XBOOL valid = XFALSE;
	PpcEventKeyValidForPpcMonitorHandle(pKey, &valid);

	if (valid)
		pKey->data.ppc_monitor_handle = ppc_monitor_handle;

	return;
}

/*----------------------------------------------------------------------------*/

PKGFUNC PPC_SOURCE	PpcEventKey_GetSource(PPC_EVENT_KEY key)
{
	return key.source;
}

/*----------------------------------------------------------------------------*/

PKGFUNC PPC_SOURCE_EVENT PpcEventKey_GetSourceEvent(PPC_EVENT_KEY key)
{
	return key.source_event;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XPROGRAM_ID	PpcEventKey_GetProgId(PPC_EVENT_KEY key)
{
	XDEBUG_DEFINE_FUNC("PpcEventKey_GetProgId")
	XBOOL valid = XFALSE;
	PpcEventKeyValidForProgId(&key, &valid);

	if (!valid)
		XDEBUG_ASSERT_ZERO("Tried to get prog Id from wrong type of event key");

	return key.data.prog_id;
}

/*----------------------------------------------------------------------------*/

PKGFUNC PPC_MONITOR_HANDLE	PpcEventKey_GetPpcMonitorHandle(PPC_EVENT_KEY key)
{
	XDEBUG_DEFINE_FUNC("PpcEventKey_GetPpcMonitorHandle")
	XBOOL valid = XFALSE;
	PpcEventKeyValidForPpcMonitorHandle(&key, &valid);

	if (!valid)
		XDEBUG_ASSERT_ZERO("Tried to get monitor handle from wrong type of event key");

	return key.data.ppc_monitor_handle;
}

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcEventKeyValidForProgId(PPC_EVENT_KEY *pKey, XBOOL *pValid)
{
	XDEBUG_DEFINE_FUNC("PpcEventKeyValidForProgId")
	*pValid = XFALSE;
	switch(pKey->source) {
		case PPC_SOURCE_IMPORT_LISTENER:
			*pValid = XTRUE;
			break;

		case PPC_SOURCE_REQUEST:
			switch(pKey->source_event) {
				case PPC_SOURCE_EVENT_REQUEST_START_TRANSFER_MONITOR:
					*pValid = XTRUE;
					break;

				case PPC_SOURCE_EVENT_REQUEST_STOP_TRANSFER_MONITOR:
					XDEBUG_ASSERT_ZERO("not valid to set prog id for event"
										"PPC_SOURCE_EVENT_REQUEST_STOP_TRANSFER_MONITOR");
					break;

				default:
					break;
			}
      break;

		default:
			XDEBUG_ASSERT_ZERO("unknown source type in event key. initialized?");
			break;
	}
	return;
}

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcEventKeyValidForPpcMonitorHandle(PPC_EVENT_KEY *pKey, XBOOL *pValid)
{
	XDEBUG_DEFINE_FUNC("PpcEventKeyValidForPpcMonitorHandle")
	*pValid = XFALSE;
	switch(pKey->source) {
		case PPC_SOURCE_IMPORT_LISTENER:
			XDEBUG_ASSERT_ZERO("not valid to set ppc monitor handle on "
				"import listener event");
			break;

		case PPC_SOURCE_REQUEST:
			*pValid = XTRUE;
			break; /* Always allows ppc monitor handle */

		default:
			XDEBUG_ASSERT_ZERO("unknown source type in event key. initialized?");
			break;
	}
	return;
}
