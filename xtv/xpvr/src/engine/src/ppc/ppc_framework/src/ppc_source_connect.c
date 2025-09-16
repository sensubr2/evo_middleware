/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: ppc_source_connect.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module implements the PPC Source Connection
  Adapters. It is part of the PPC Framework. A source connection is made when
  a supplier of events requires registration (example: CTM). The PPC Source
  Registry type which deals with the particular source uses the PpcSC (Source
  Connect) to manage the connection details for interaction with a foreign source
  which must be registered.

  Connection Adapter APIS
  -----------------------
  A connection adapter has two APIs
	(1) Create Session
	(2) Destroy Session

  and one internal event handling function
	(3) Input adaptation

	The parameters of each API are dictated by the end source requirement. For example,
	Import Listener requires a ProgID and returns a Listener Handle when creating a
	session. Destroy, understandably, takes only a listener handle. 

	The input adaptation receives the event in the format dictated by the external source
	and converts it to a PpcEVENT format (see "ppc_event.h")

  Note about context switching:
  -----------------------------
  The Source Connect does not do context switches, but rather acts synchronously
  to deliver events to the PpcEVENT input associated with the source, similar to the
  PPC.H APIs.  If a context switch is needed, a front end context switch submodule
  should do that job. See, for example IMPORT_LISTENER, which acts in this capacity
  on behalf of CTM so that clients (such as the PPC) will not need to do a context
  switch.

  List of Connection Adapters Implemented
  ---------------------------------------
  Import Listener:
	Session Creation:	 PpcSC_CreateImportListenerSession()
	Session Destruction: PpcSC_DestroyImportListenerSession()
	Input Adaptation:	 PpcScImportListenerInput()


  (Extend this list as adapters are added.)

 \******************************************************************************/

/******************************/
/* Source Connections Adapter */
/******************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "pvr_common.h"
#include "ppc_event.h"

/* Adapted External Sources */
#include "import_listener.h"

/* The following APIs are implemented within this file. */
#include "ppc_source_connect.h"  /* Declares Source Connect Interfaces */

/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC_SOURCE_CONNECT", PVR)

/*****************************************************************/

/******************************************************************************\
  \Variables
\******************************************************************************/

/******************************************************************************\
  \Constants
\******************************************************************************/

/******************************************************************************\
  \Function prototypes
\******************************************************************************/
PRVFUNC void PpcScImportListenerInput(
					IMPORT_LISTENER_HANDLE handle,
					IMPORT_LISTENER_EVENT event,
					IMPORT_LISTENER_USER_DATA user_data);

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/**************************************************************************/

/*****************************************/
/* External Component Session Management */
/*****************************************/

/* Import Listener */
PKGFUNC XSTATUS PpcSC_CreateImportListenerSession(
					_in_ XPROGRAM_ID prog_id,
					IMPORT_LISTENER_USER_DATA user_data,
					_out_ IMPORT_LISTENER_HANDLE *pHandle)
{
	XDEBUG_DEFINE_FUNC("PpcSC_CreateImportListenerSession")
	XSTATUS stat = X_OK;
	if (stat == X_OK) {
		stat = ImportListener_AttachListener(
					prog_id,
					PpcScImportListenerInput,
					user_data,
					pHandle);
	}
	return stat;
}

PKGFUNC XSTATUS PpcSC_DestroyImportListenerSession(IMPORT_LISTENER_HANDLE handle) {
	return ImportListener_Detach(handle);
}

/*----------------------------------------------------------------------------*/
/* Import Listener Input Channel (Callback) */
PRVFUNC void PpcScImportListenerInput(
					IMPORT_LISTENER_HANDLE handle,
					IMPORT_LISTENER_EVENT event,
					IMPORT_LISTENER_USER_DATA user_data)
/*!<
  \Description: Import Listener Input Channel. Data is input here from the
				the Import Listener. This function must be supplied to the
				Import Listener by the PPC Fm whenever it wants 
				Import Listener inputs.

  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcScImportListenerInput")
	XSTATUS stat = X_OK;
	PPC_IMPORT_LISTENER_EVENT import_listener_event;
	XPROGRAM_ID prog_id;
	stat = ImportListener_GetProgId(handle, &prog_id);
	if (stat == X_OK)
	{
		/* Translate the IMPORT LISTENER call to a PpcSR data format */
		switch (event) {
			case IMPORT_LISTENER_EVENT_TRANSFER_STARTED:
				import_listener_event.event_code = PPC_IMPORT_LISTENER_EVENT_TRANSFER_STARTED;
				import_listener_event.prog_id	 = prog_id;
				import_listener_event.data.transfer_started.user_data	   = user_data;
        XDEBUG_HIGH_REPORT_1(0u,"IMPORT_LISTENER_EVENT_TRANSFER_STARTED - prog_id =%ld",prog_id);
				stat = PpcEVENT_TriggerFromImportListener(import_listener_event);
				break;

			case IMPORT_LISTENER_EVENT_TRANSFER_STOPPED:
				import_listener_event.event_code = PPC_IMPORT_LISTENER_EVENT_TRANSFER_STOPPED;
				import_listener_event.prog_id	 = prog_id;
				import_listener_event.data.transfer_stopped.user_data	   = user_data;
        XDEBUG_HIGH_REPORT_1(0u,"IMPORT_LISTENER_EVENT_TRANSFER_STOPPED - prog_id =%ld",prog_id);
				stat = PpcEVENT_TriggerFromImportListener(import_listener_event);
				break;

			case IMPORT_LISTENER_EVENT_TRANSFER_PROGRESS:
				import_listener_event.event_code = PPC_IMPORT_LISTENER_EVENT_TRANSFER_PROGRESS;
				import_listener_event.prog_id	 = prog_id;
				import_listener_event.data.transfer_progress.user_data		= user_data;
        XDEBUG_HIGH_REPORT_1(0u,"IMPORT_LISTENER_EVENT_TRANSFER_PROGRESS - prog_id =%ld",prog_id);
				stat = PpcEVENT_TriggerFromImportListener(import_listener_event);
				break;
			default:
				XDEBUG_ASSERT_ZERO("Unknown import listener event");
				break;
		}
	}
	return;
}


