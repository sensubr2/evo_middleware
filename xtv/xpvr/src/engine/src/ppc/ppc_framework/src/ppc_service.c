/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: ppc_service.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module implements the PPC Service
  Class API. It is part of the PPC Framework. A PPC Service is created
  during startup of the PPC, by the PpcLOGIC. A service describes a set
  of related events of interest to the PPC, including specification of
  a "monitor starting event" and a "monitor stopping event".

  Relationship to PPC Monitors
  ----------------------------
  A service consists of a set of monitors, which are automatically started and
  stopped according the service configuration as events are delivered to the
  PPC Framework (See PpcEVENTS).

  Front-End API for interacting with Monitors
  -------------------------------------------
  As shown below, the PPC Service API is the API which the project-specific
  "PpcLOGIC" uses for all it's PPC Framework operations. This API is in 
  "inc/ppc_service.h."

  Monitor Start/Stop Events
  -------------------------
  When a service is registered (PpcSVC_RegisterService) a start event and stop
  event are given.  Currently there is one event for "start" and one for "stop".
  Should the need arise for more than one start or stop event per service, this
  can be implemented using a PPC_SOURCE_EVENT_LIST (not existing today). Such a
  list mechanism is already implemented (and used) elsewhere. See datatype
  PPC_SOURCE_LIST for an example of how this was done.


  Service APIs
  ------------
  The API is divided into two parts - one internal to the PPC Framework
  ("ppc_services_package.h") and one for use by the PPC Logic ("ppc_services.h").

  PPC Logic may:

		(1) register or unregister a service;

		(2) get the destination locator associated with a monitor for
			use in sending messages;

		(3) get/set private data stored with a monitor; or

		(4) get the event which caused a monitoring notification to the PpcLOGIC
			within a monitor running within a service.

		See "ppc_services.h"

  Other PPC Framework subcomponents may:

		(1) get an iterator to a service based on service Id;

		(2) iterate through the services;

		(3) use a service Iterator to:

			(3a) get the service Id;
			(3b) get the list of event sources watched by a service;
			(3c) get the PpcLOGIC private data to be used when setting up a monitor; or
			(3d) determine if an event is a starting or ending event for a service.

		See "ppc_service_package.h"

 \******************************************************************************/

/*********************************************************/
/*						  Services						 */
/*********************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "pvr_common.h"
#include "ppc.h"					/* Declares PPC error codes. */
#include "ppc_types.h"				/* Declares PPC internal types */
#include "ppc_source_key.h"
#include "ppc_logic_types.h"		/* Declares project-specific PpcLogic Types */
#include "ppc_monitor.h"			/* Declares Monitor Interface */

/* The following APIs are implemented within this file. */
#include "ppc_service.h"			/* Declares Service Interface */
#include "ppc_service_package.h"	/* Declares Service Internal API */

/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC_SERVICE", PVR)

/***********************************/
/*   Service Registry Definitions  */
/***********************************/

typedef struct _PPC_SERVICE {
	PPC_SERVICE_ID			ppc_service_id;			/* Service Id */
	PPC_SOURCE_LIST			source_list;			/* Required sources */
	PPC_LOGIC_PRIVATE_DATA	initial_private_data;
	PPC_SOURCE_EVENT		start_monitor_event;
	PPC_SOURCE_EVENT		stop_monitor_event;
} PPC_SERVICE;

#define PPC_SERVICE_INDEX_MAX			PPC_LOGIC_SERVICES_MAX

/******************************************************************************\
  \Variables
\******************************************************************************/

static PPC_SERVICE          PPC_Services[PPC_SERVICE_INDEX_MAX];

static XBOOL initialized = XFALSE;  /* Indicates whether module is initialized. */

/******************************************************************************\
  \Function prototypes
\******************************************************************************/

/* Module initialization */
PRVFUNC void PpcSVCinitialize(void);

/* Services Id's */
PRVFUNC PPC_SERVICE_ID		PpcSVCnextSvcId(XUSHORT ppc_index);

/* Iterator support */
PRVFUNC void PpcSVCmoveToNext(XUSHORT *pIndex);

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/***********************************************/
/*            Service Registration             */
/***********************************************/

/**************************************************************/
/* Service Registration occurs at startup of a PPC Service.   */
/* The registration informs the PPC Framework which inputs    */
/* the service needs when monitoring.                         */
/**************************************************************/

/*----------------------------------------------------------------------------*/
/* Start of functions exposed to the PPC Logic */

PKGFUNC XSTATUS PpcSVC_RegisterService(
			PPC_SOURCE_LIST			source_list,
			PPC_SOURCE_EVENT		start_monitor_event,
			PPC_SOURCE_EVENT		stop_monitor_event,
			PPC_LOGIC_PRIVATE_DATA	initial_private_data,
			PPC_SERVICE_ID			*pPpc_service_id)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_RegisterService")
	XUSHORT i;

	XSTATUS stat = X_OK;

	if (!initialized) {
		PpcSVCinitialize();
	}

	if (pPpc_service_id == XNULL) {
		stat = X_ERROR;
		//ASSERT
	}

	*pPpc_service_id = PPC_SERVICE_ID_ILLEGAL; 

	/* Check that only valid source type bits are used. */
	if (source_list >= PPC_SOURCE_LAST)
	{
		stat = X_ERROR;
		/* Assert: invalid source type list */
	}

	/* Find an open slot */
	for (i = 0; (stat == X_OK) && (i < PPC_SERVICE_INDEX_MAX); i++)
	{
		if (PPC_Services[i].ppc_service_id == PPC_SERVICE_ID_ILLEGAL)
		{
			break;  /* Open slot found. */
		}
	}

	/* If an open slot was found... */
	if (stat == X_OK)
	{
		if (i != PPC_SERVICE_INDEX_MAX)
		{
			/* Allocate and initialize the service, pointing the output parameter to it. */
			PPC_Services[i].ppc_service_id			= PpcSVCnextSvcId(i);
			PPC_Services[i].source_list				= source_list;
			PPC_Services[i].start_monitor_event		= start_monitor_event;
			PPC_Services[i].stop_monitor_event		= stop_monitor_event;
			PPC_Services[i].initial_private_data	= initial_private_data;

		} else {/* If no open slot is available, issue error. */
			stat = PPC_ERR_CANT_ALLOCATE;
			/* ASSERT: no room for new service. increase size of service list */
		}
	}

	if (stat == X_OK)
	{
		(*pPpc_service_id) = PPC_Services[i].ppc_service_id;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcSVC_UnregisterService(PPC_SERVICE_ID ppc_service_id)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_UnregisterService")
	XSTATUS stat = X_OK;
	XUSHORT ppc_index = PpcSVC_GetIterator(ppc_service_id);
	
	/* Validate the service Id. */
	if (ppc_index == PpcSVC_End())
	{
		stat = PPC_ERR_INVALID_PARAMS;
		/* ASSERT: invalid service id. possible memory corruption. */

	} else {
		/* If the service is still active... */
		if (PPC_Services[ppc_index].ppc_service_id == ppc_service_id)
		{
			stat = PpcMON_StopSvcMonitors(ppc_service_id);

			/* Deallocate the service. Even in case of error, */
			/* since the service is certainly invalid then.   */
			PPC_Services[ppc_index].ppc_service_id = PPC_SERVICE_ID_ILLEGAL;
		}
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcSVC_UnregisterAllServices(void)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_UnregisterAllServices")
	XSTATUS stat = X_OK;
	XSTATUS unregister_stat;
	XUSHORT ppc_index;

	for(ppc_index = PpcSVC_Begin();
		ppc_index != PpcSVC_End();
		ppc_index = PpcSVC_Next(ppc_index))
	{
		if (PPC_Services[ppc_index].ppc_service_id != PPC_SERVICE_ID_ILLEGAL)
		{
			unregister_stat = PpcSVC_UnregisterService(
									PPC_Services[ppc_index].ppc_service_id);
			if (stat == X_OK)
			{
				stat = unregister_stat;
			}
		}
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcSVC_GetDestination(PPC_SERVICE_ID service_id,
									 PPC_SOURCE_KEY source_key,
									 XLOCATOR *pDest)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_GetDestination")
	XUSHORT ppc_index;

	ppc_index = PpcMON_GetIterator(service_id, source_key);
	return PpcMON_GetDestByIndex(ppc_index, pDest);
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcSVC_SetPrivateData(_in_  PPC_SERVICE_ID service_id,
									 _in_  PPC_SOURCE_KEY source_key,
									 _in_  PPC_LOGIC_PRIVATE_DATA private_data)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_SetPrivateData")
	XUSHORT ppc_index;

	ppc_index = PpcMON_GetIterator(service_id, source_key);
	return PpcMON_SetPrivateDataByIndex(ppc_index, private_data);
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcSVC_GetPrivateData(_in_  PPC_SERVICE_ID service_id,
									 _in_  PPC_SOURCE_KEY source_key,
									 _out_ PPC_LOGIC_PRIVATE_DATA *pPrivate_data)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_GetPrivateData")
	XUSHORT ppc_index;

	ppc_index = PpcMON_GetIterator(service_id, source_key);
	return PpcMON_GetPrivateDataByIndex(ppc_index, pPrivate_data);
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcSVC_GetLastEvent(_in_ PPC_SERVICE_ID service_id,
								   _in_ PPC_SOURCE_KEY source_key,
								   _out_ PPC_SOURCE_EVENT *pSource_event)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_GetLastEvent")
	XUSHORT ppc_index;

	ppc_index = PpcMON_GetIterator(service_id, source_key);
	return PpcMON_GetLastEventByIndex(ppc_index, pSource_event);
}

/*----------------------------------------------------------------------------*/
/* End of functions exposed to PPC Logic */

/* Start of functions used internal to the PPC Framework */

/*----------------------------------------------------------------------------*/

PKGFUNC PPC_SERVICE_ID	PpcSVC_GetServiceId(XUSHORT ppc_index)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_GetServiceId")
	PPC_SERVICE_ID id;
	if (ppc_index < PPC_SERVICE_INDEX_MAX)
		id = PPC_Services[ppc_index].ppc_service_id;
	else
		id = PPC_SERVICE_ID_ILLEGAL;

	return id;
}

/*----------------------------------------------------------------------------*/

PKGFUNC PPC_SOURCE_LIST	PpcSVC_GetSourceList(XUSHORT ppc_index)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_GetSourceList")
	PPC_SOURCE_LIST list;
	if (ppc_index < PPC_SERVICE_INDEX_MAX)
		list = PPC_Services[ppc_index].source_list;
	else
		list = PPC_SOURCE_LIST_ILLEGAL;

	return list;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS	PpcSVC_GetInitialPrivateData(
					XUSHORT ppc_index,
					PPC_LOGIC_PRIVATE_DATA *pData)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_GetInitialPrivateData")
	XSTATUS stat = X_OK;;
	if (ppc_index < PPC_SERVICE_INDEX_MAX) {
		*pData = PPC_Services[ppc_index].initial_private_data;
	} else {
		stat = PPC_ERR_INVALID_PARAMS;
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XBOOL PpcSVC_IsStartEvent(
				XUSHORT ppc_index,
				PPC_SOURCE_EVENT source_event)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_IsStartEvent")
	XBOOL is_start_event = XFALSE;

	if (ppc_index < PPC_SERVICE_INDEX_MAX) {
		if (PPC_Services[ppc_index].start_monitor_event == source_event)
		{
			is_start_event = XTRUE;
		}
	}

	return is_start_event;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XBOOL PpcSVC_IsStopEvent(
				XUSHORT ppc_index,
				PPC_SOURCE_EVENT source_event)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_IsStopEvent")
	XBOOL is_stop_event = XFALSE;

	if (ppc_index < PPC_SERVICE_INDEX_MAX) {
		if (PPC_Services[ppc_index].
					stop_monitor_event == source_event)
		{
			is_stop_event = XTRUE;
		}
	}

	return is_stop_event;
}

/*----------------------------------------------------------------------------*/
PKGFUNC XUSHORT PpcSVC_GetIterator(PPC_SERVICE_ID ppc_service_id)
/*!<
  \Description: Convert service id to it's access iterator.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcSVC_GetIterator")
	XUSHORT ppc_index = ppc_service_id >> 24;

	/* Validate the service id. */
	if ((ppc_index >= PPC_SERVICE_INDEX_MAX) ||
		(PPC_Services[ppc_index].ppc_service_id == PPC_SERVICE_ID_ILLEGAL) ||
		(PPC_Services[ppc_index].ppc_service_id != ppc_service_id)) {

		XDEBUG_ASSERT_ZERO("Fatal: Bad service Id");
		ppc_index = PPC_SERVICE_INDEX_MAX;
	}
	return ppc_index;
}
/*----------------------------------------------------------------------------*/

PKGFUNC XUSHORT	PpcSVC_Begin(void)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_Begin")
	XUSHORT ppc_index = 0;

	if (!initialized)
		PpcSVCinitialize();

	PpcSVCmoveToNext(&ppc_index);

	return ppc_index;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XUSHORT	PpcSVC_End(void)
{
	return PPC_SERVICE_INDEX_MAX;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XUSHORT	PpcSVC_Next(XUSHORT ppc_index)
{
	XDEBUG_DEFINE_FUNC("PpcSVC_Next")
	XUSHORT new_index = ppc_index;
	if (ppc_index < PPC_SERVICE_INDEX_MAX) {
		new_index++;
		PpcSVCmoveToNext(&new_index);
	}

	return new_index;
}

/******************************************************************************\
  \Private function bodies
\******************************************************************************/

/********************************/
/* Private Service Functions    */
/********************************/

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcSVCinitialize(void)
{
	XUSHORT ppc_index;
	for (ppc_index = 0; ppc_index < PPC_SERVICE_INDEX_MAX; ppc_index++)
	{
		PPC_Services[ppc_index].ppc_service_id = PPC_SERVICE_ID_ILLEGAL;
	}
	initialized = XTRUE;
	return;
}

/*----------------------------------------------------------------------------*/

PRVFUNC PPC_SERVICE_ID PpcSVCnextSvcId(XUSHORT ppc_index)
/*!<
  \Description: Generate a Service Id.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcSVCnextSvcId")
	static PPC_SERVICE_ID next_service_id = 1;
	PPC_SERVICE_ID new_id;

	if (next_service_id == (0x1 << 24))
	{
		next_service_id = 1;
	}

	new_id = next_service_id | (ppc_index << 24);

	next_service_id ++;

	return new_id;
}

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcSVCmoveToNext(XUSHORT *pIndex)
{
	XDEBUG_DEFINE_FUNC("PpcSVCmoveToNext")
	for (; *pIndex < PPC_SERVICE_INDEX_MAX; (*pIndex)++) {
		if (PPC_Services[*pIndex].ppc_service_id != PPC_SERVICE_ID_ILLEGAL) {
			break;
		}
	}
	return;
}

