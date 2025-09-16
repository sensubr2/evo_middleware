/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: ppc_monitor.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module implements the PPC Monitor
  Class API. It is part of the PPC Framework. A PPC Monitor is activated
  whenever an event occurs which is listed in the PPC Services Registry
  as a "start monitor event". PPC Monitors are stopped when a "stop monitor
  event" occurs, or when the project-specific PpcLOGIC indicates that a monitor
  should be stopped. [This is controlled in PpcEVENT].

  Relationship to PPC Services Registry
  -------------------------------------
  There is a many-to-one relationship between monitors and services, the service
  dictating the type of monitoring to take place, and the monitor performing the
  job for a particular set of external entities (such as downloads or playbacks).
  See "ppc_services.h/c"

  Relationship to Source Registry
  -------------------------------
  Monitors set up source registries which tie the monitor to the external entities
  that they monitor. For example, a monitor which watches a download will set up a 
  source registry with the Import Listener. A monitor which watches a playback
  would set up a source registry with the Play module.  Monitors typically watch
  more than one source simultaneously, as dictated by the PPC Service Registry.

  Private Data
  ------------
  Monitors hold project-specific data, given to it by the PpcLogic. The data type
  of this data is given in a project-specific type traits file, "ppc_logic_types.h".

  Relationship to Parameter Bags (PBAGS)
  --------------------------------------
  Monitors hold a pbag (optional) given when the monitor is started (must be passed
  in the start event). The type and contents of the PBAG are project specific and
  are not used by the PPC Monitor, nor any other part of the PPC Framework. They are
  passed to the PpcLOGIC when needed.

  Role of the Monitor Key
  -----------------------
  Monitor Keys identify a monitor or set of monitors. A quick example will 
  illustrate. If a monitor key contains a prog Id, all monitors which use that
  prog Id will match, regardless of xconnection. On the other hand, if a monitor
  key also contains an xconnection, only the single monitor which matches
  that xconnection will match, assuming the prog Id also matches.

  Currently (as of this writing), the PPC Framework does not handle (does not need to
  handle) xconnections, so monitor key's generally will match exactly one monitor.
  The flexibility, though, is built in for the future, when a monitor key may match
  more than one monitor. The reason for this is historical. Originally the PPC was
  designed to handle Xconnections and Prog Ids, but this need was removed in a 
  redesign. The future, however, may dictate a need to reenable this feature.

  See PpcEVENT, where monitor key matching is performed.

 \******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "pvr_common.h"
#include "pvr_utils.h"
#include "pbag.h"

#include "ppc.h"					/* Declares PPC error codes. */

#include "ppc_logic_types.h"		/* Declares project-specific PpcLogic Types */

#include "ppc_source_registry.h"	/* Declares Source Event/Information Interface */

#include "ppc_source_key.h"			/* Declares Source Key API */

#include "ppc_service_package.h"	/* Declares the Services Package API */

/* The following APIs are implemented within this file. */
#include "ppc_monitor.h"			/* Declares Monitoring Interface to PPC Logic*/

#include "ppc_pbag.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

typedef XULONG PPC_MONITOR_ID;

/* Illegal monitor Id. number */
#define PPC_MONITOR_ID_ILLEGAL	0

typedef struct _PPC_MONITOR {
	PPC_MONITOR_ID				ppc_monitor_id;
	PPC_LOGIC_PRIVATE_DATA		private_data;	/* Private to PpcLogic. */
	PPC_SERVICE_ID				service_id;
	PPC_SOURCE_KEY				source_key;
	PBAG_HANDLE					pbag_handle;
	XLOCATOR					dest;
	PPC_SOURCE_EVENT			last_event; /* Last event received by the monitor */
} PPC_MONITOR;

#define PPC_MONITOR_INDEX_MAX 10
#define PPC_MONITOR_INDEX_ILLEGAL PPC_MONITOR_INDEX_MAX

/******************************************************************************\
  \Variables
\******************************************************************************/

static PPC_MONITOR			PPC_Monitor[PPC_MONITOR_INDEX_MAX];

static XBOOL initialized = XFALSE;  /* Indicates whether module is initialized. */

/******************************************************************************\
  \Function prototypes
\******************************************************************************/
/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC_MONITOR", PVR)

PRVFUNC void					PpcMONinitialize(void);

PRVFUNC PPC_MONITOR_ID			PpcMONnextMonId(XUSHORT ppc_index);

PRVFUNC XUSHORT					PpcMONcreateMonitor(
									PPC_SERVICE_ID		service_id,
									PPC_SOURCE_KEY		source_key,
									XLOCATOR			*pDest,
									PPC_SOURCE_EVENT	ppc_source_event,
									PBAG_HANDLE			pbag_handle);

PRVFUNC void					PpcMONdestroyMonitor(XUSHORT ppc_index);

PRVFUNC XBOOL					PpcMONmonitorExists(PPC_SERVICE_ID service_id,
													PPC_SOURCE_KEY source_key);

PRVFUNC void					PpcMONmoveToNext(XUSHORT *pIndex);

PRVFUNC void					PpcMONmoveToNextByServiceId(
									PPC_SERVICE_ID service_id,
									XUSHORT *pIndex);

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/

/*********************************/
/*   Private Monitor Functions   */
/*********************************/

/***********************************************/
/*             Monitor Registration            */
/***********************************************/

/******************************************************************/
/* NOTE: Repeated registration results in an error.				  */
/* Unregistration may be requested on a monitor not				  */
/* registered.													  */
/******************************************************************/

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_StartMonitor(
					PPC_SERVICE_ID		service_id,
					PPC_SOURCE_KEY		source_key,
					XLOCATOR			*pDest,
					PPC_SOURCE_EVENT	ppc_source_event,
					PBAG_HANDLE			pbag_handle)
{
	XDEBUG_DEFINE_FUNC("PpcMON_StartMonitor")
	XSTATUS			stat = X_OK;
	XUSHORT			service_index;
	PPC_SOURCE_LIST source_list;
	XUSHORT			monitor_index;

	if (!initialized) {
		PpcMONinitialize();
	}

	/* If the requested monitor is not already running, set up the monitor. */
	/* If the monitor already exists, return X_OK. */
	if (PpcMONmonitorExists(service_id, source_key) == XFALSE)
	{
		/* If the monitor doesn't yet exist, then create it. */
		monitor_index = PpcMONcreateMonitor(
							service_id, source_key, pDest, ppc_source_event, pbag_handle);

		if (monitor_index != PPC_MONITOR_INDEX_ILLEGAL)
		{
			service_index = PpcSVC_GetIterator(service_id);
			if (service_index != PpcSVC_End()) {
				source_list = PpcSVC_GetSourceList(service_index);
				stat = PpcSR_MonitorSources(source_list, source_key);
			}

			if (stat != X_OK) { 
				PpcMONdestroyMonitor(monitor_index);
			}

		} else {
			stat = PPC_ERR_CANT_ALLOCATE;
		}

	} else {
		stat = X_OK;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_StopMonitor(XUSHORT ppc_index)
{
	XDEBUG_DEFINE_FUNC("PpcMON_StopMonitor")
	XSTATUS			stat = X_OK;
	XUSHORT			service_index;
	PPC_SOURCE_LIST	source_list;
	PPC_SERVICE_ID	service_id;
	PPC_SOURCE_KEY	source_key;

	if ((ppc_index < PPC_MONITOR_INDEX_MAX) &&
		(PPC_Monitor[ppc_index].ppc_monitor_id != PPC_MONITOR_ID_ILLEGAL)) {

		PpcMON_GetServiceId(ppc_index, &service_id);
		service_index = PpcSVC_GetIterator(service_id);

		if (service_index != PpcSVC_End()) {
			source_list = PpcSVC_GetSourceList(service_index);
			PpcMON_GetSourceKey(ppc_index, &source_key);
			stat = PpcSR_UnmonitorSources(
							source_list,
							source_key);
		}

		PpcMONdestroyMonitor(ppc_index);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_StopSvcMonitors(PPC_SERVICE_ID service_id)
{
	XSTATUS stat = X_OK;
	XUSHORT ppc_index;

	if (!initialized) {
		PpcMONinitialize();
	}

	for (ppc_index = PpcMON_BeginByServiceId(service_id);
		ppc_index != PpcMON_End();
		ppc_index = PpcMON_NextByServiceId(service_id, ppc_index))
	{
		if (PPC_Monitor[ppc_index].service_id == service_id)
		{
			stat = PpcMON_StopMonitor(ppc_index);
		}
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_GetPbagHandle(
					PPC_SERVICE_ID service_id,
					PPC_SOURCE_KEY source_key,
					PBAG_HANDLE *pPbag_handle)
{
	XSTATUS stat = X_OK;
	XUSHORT ppc_index;

	if (!initialized) {
		PpcMONinitialize();
	}

	ppc_index = PpcMON_GetIterator(service_id, source_key);
	if (ppc_index != PpcMON_End())
		stat = PpcMON_GetPbagByIndex(ppc_index, pPbag_handle);
	else
		stat = PPC_ERR_NO_MATCH;
	return stat;
}


/*----------------------------------------------------------------------------*/



/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_SetPrivateDataByIndex(
					XUSHORT ppc_index,
					PPC_LOGIC_PRIVATE_DATA data)
{
	XSTATUS stat = X_OK;
	if (ppc_index < PPC_MONITOR_INDEX_MAX)
		PPC_Monitor[ppc_index].private_data = data;
	else
		stat = PPC_ERR_INVALID_PARAMS;
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_GetPrivateDataByIndex(
					XUSHORT ppc_index,
					PPC_LOGIC_PRIVATE_DATA *pData)
{
	XSTATUS stat = X_OK;
	if (ppc_index < PPC_MONITOR_INDEX_MAX)
		*pData = PPC_Monitor[ppc_index].private_data;
	else
		stat = PPC_ERR_INVALID_PARAMS;
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_GetPbagByIndex(
	XUSHORT ppc_index, PBAG_HANDLE *pHandle)
{
	XSTATUS stat = X_OK;
	if (ppc_index < PPC_MONITOR_INDEX_MAX)
		*pHandle = PPC_Monitor[ppc_index].pbag_handle;
	else
		stat = PPC_ERR_INVALID_PARAMS;
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_GetDestByIndex(
					XUSHORT ppc_index, XLOCATOR *pDest) 
{
	XDEBUG_DEFINE_FUNC("PpcMON_GetDestByIndex")

	XSTATUS stat = X_OK;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	if (ppc_index < PPC_MONITOR_INDEX_MAX) {

			TYPE2STR_EAPI_XLOCATOR(&PPC_Monitor[ppc_index].dest, src_str);
			XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

		 XMW_LOCATOR_Copy (pDest, &PPC_Monitor[ppc_index].dest);

		TYPE2STR_EAPI_XLOCATOR(pDest, dest_str);
		XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_Copy. dest:%s", dest_str);

	} else {
		stat = PPC_ERR_INVALID_PARAMS;
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_SetLastEventByIndex(
					XUSHORT ppc_index,
					PPC_SOURCE_EVENT last_event)
{
	XSTATUS stat = X_OK;
	if (ppc_index < PPC_MONITOR_INDEX_MAX)
		PPC_Monitor[ppc_index].last_event = last_event;
	else
		stat = PPC_ERR_INVALID_PARAMS;
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcMON_GetLastEventByIndex(
					XUSHORT ppc_index, PPC_SOURCE_EVENT *pLast_event)
{
	XSTATUS stat = X_OK;
	if (ppc_index < PPC_MONITOR_INDEX_MAX)
		*pLast_event = PPC_Monitor[ppc_index].last_event;
	else
		stat = PPC_ERR_INVALID_PARAMS;
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS	PpcMON_GetServiceId(
					XUSHORT ppc_index,
					PPC_SERVICE_ID *pService_id)
{
	XSTATUS stat = X_OK;
	if (ppc_index < PPC_MONITOR_INDEX_MAX)
		*pService_id = PPC_Monitor[ppc_index].service_id;
	else
		stat = PPC_ERR_INVALID_PARAMS;
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS	PpcMON_GetSourceKey(
					XUSHORT ppc_index,
					PPC_SOURCE_KEY *pSource_key)
{
	XSTATUS stat = X_OK;
	if (ppc_index < PPC_MONITOR_INDEX_MAX)
		*pSource_key = PPC_Monitor[ppc_index].source_key;
	else
		stat = PPC_ERR_INVALID_PARAMS;
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XUSHORT PpcMON_GetIterator(PPC_SERVICE_ID service_id, PPC_SOURCE_KEY source_key)
{
	XUSHORT ppc_index;

	if (!initialized) {
		PpcMONinitialize();
	}

	ppc_index = PpcMON_End();

	for (ppc_index = PpcMON_Begin(); ppc_index != PpcMON_End(); ppc_index = PpcMON_Next(ppc_index))
	{
		/* If there is an exact match... */
		if (PPC_Monitor[ppc_index].service_id == service_id)
		{
			if (PpcSourceKey_IsSame(PPC_Monitor[ppc_index].source_key, source_key))
			{
				break;
			}
		}
	}

	return ppc_index;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XUSHORT	PpcMON_Begin(void)
{
	XUSHORT ppc_index = 0;
	if (!initialized)
		PpcMONinitialize();

	PpcMONmoveToNext(&ppc_index);
	return ppc_index;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XUSHORT	PpcMON_Next(XUSHORT ppc_index)
{
	XUSHORT new_index = ppc_index;
	if (ppc_index < PPC_MONITOR_INDEX_MAX) {
		new_index++;
		PpcMONmoveToNext(&new_index);
	}

	return new_index;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XUSHORT	PpcMON_BeginByServiceId(PPC_SERVICE_ID service_id)
{
	XUSHORT ppc_index = 0;
	if (!initialized)
		PpcMONinitialize();

	PpcMONmoveToNextByServiceId(service_id, &ppc_index);
	return ppc_index;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XUSHORT	PpcMON_NextByServiceId(
						PPC_SERVICE_ID service_id, XUSHORT ppc_index)
{
	XUSHORT new_index = ppc_index;

	if (ppc_index < PPC_MONITOR_INDEX_MAX) {
		new_index++;
		PpcMONmoveToNextByServiceId(service_id, &new_index);
	}

	return new_index;
}



/*----------------------------------------------------------------------------*/

PKGFUNC XUSHORT	PpcMON_End(void)
{
	return PPC_MONITOR_INDEX_MAX;
}

/***********************************/
/*  Private Monitor Functions	   */
/***********************************/

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcMONinitialize(void)
{
	XUSHORT ppc_index;
	for (ppc_index = 0; ppc_index < PPC_MONITOR_INDEX_MAX; ppc_index++)
	{
		PPC_Monitor[ppc_index].ppc_monitor_id = PPC_MONITOR_ID_ILLEGAL;
	}
	initialized = XTRUE;
	return;
}


/*----------------------------------------------------------------------------*/
PRVFUNC PPC_MONITOR_ID PpcMONnextMonId(XUSHORT ppc_index)
/*!<
  \Description: Generate a monitor Id.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	static PPC_MONITOR_ID next_monitor_id = 1;
	PPC_MONITOR_ID new_id;

	if (next_monitor_id == (0x1 << 24))
	{
		next_monitor_id = 1;
	}

	new_id = next_monitor_id | (ppc_index << 24);

	next_monitor_id++;

	return new_id;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XUSHORT PpcMONcreateMonitor(
					PPC_SERVICE_ID		service_id,
					PPC_SOURCE_KEY		source_key,
					XLOCATOR			*pDest,
					PPC_SOURCE_EVENT	ppc_source_event,
					PBAG_HANDLE			pbag_handle)
{
	XDEBUG_DEFINE_FUNC("PpcMONcreateMonitor")
	XSTATUS	stat			  = X_OK;
	XSTATUS pbag_stat		  = X_ERROR;
	int		ppc_index		  = 0;
	int		ppc_service_index = PpcSVC_GetIterator(service_id);

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XPVR_STAT_VERIFY(
		ppc_service_index != PpcSVC_End(),
		PPC_ERR_INVALID_PARAMS);

	/* Find an open slot */
	for (ppc_index = 0; ppc_index < PPC_MONITOR_INDEX_MAX; ppc_index++)
	{
		if (PPC_Monitor[ppc_index].ppc_monitor_id == PPC_MONITOR_ID_ILLEGAL)
		{
			break;  /* Open slot found. */
		}
	}

	/* Verify that an open slot was found... */
	XPVR_STAT_VERIFY(ppc_index != PPC_MONITOR_INDEX_MAX, PPC_ERR_CANT_ALLOCATE);

	/* Allocate and initialize the monitor. */
	PPC_Monitor[ppc_index].ppc_monitor_id	= PpcMONnextMonId(ppc_index);
	PPC_Monitor[ppc_index].service_id		= service_id;
	PPC_Monitor[ppc_index].source_key		= source_key;

	PpcSVC_GetInitialPrivateData(
		ppc_service_index, 
		&PPC_Monitor[ppc_index].private_data);

	PPC_Monitor[ppc_index].last_event		= ppc_source_event;

	XPVR_STAT_GO(pbag_stat = 
		PPC_PlaybackPossible_Pbag_Copy(pbag_handle, &PPC_Monitor[ppc_index].pbag_handle));

	TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
	XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

	stat = XMW_LOCATOR_Copy (&PPC_Monitor[ppc_index].dest, pDest);

	TYPE2STR_EAPI_XLOCATOR(&PPC_Monitor[ppc_index].dest, dest_str);
	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, dest:%s", stat, dest_str);

	XPVR_STAT_GO(stat);

XPVR_EXIT_POINT;

	/* If something went wrong, release resources. */
	if (stat != X_OK)
	{
		if (pbag_stat == X_OK) {
			pbag_stat = PPC_PlaybackPossible_Pbag_Destroy(PPC_Monitor[ppc_index].pbag_handle);
		}

		PPC_Monitor[ppc_index].ppc_monitor_id = PPC_MONITOR_ID_ILLEGAL;

		XDEBUG_ERROR_1(0u,"Monitor create failed. stat = %d", stat);
		XDEBUG_ASSERT( 0 );
	}

	if (stat != X_OK)
		ppc_index = PPC_MONITOR_INDEX_ILLEGAL;

	return ppc_index;
}

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcMONdestroyMonitor(XUSHORT ppc_index)
{
	XDEBUG_DEFINE_FUNC("PpcMONdestroyMonitor")
	XSTATUS stat = X_OK;
	XSTATUS pbag_stat = X_OK;

	pbag_stat = PPC_PlaybackPossible_Pbag_Destroy(PPC_Monitor[ppc_index].pbag_handle);

	/* Deallocate the monitor even in case of error. */
	PPC_Monitor[ppc_index].ppc_monitor_id = PPC_MONITOR_ID_ILLEGAL;

	XPVR_STAT_UPDATE(pbag_stat);

	if (stat != X_OK) {
		XDEBUG_ERROR_1(0u,"Monitor destroy failed. stat = %d", stat);
		XDEBUG_ASSERT( 0 );
	}

	return;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XBOOL PpcMONmonitorExists(PPC_SERVICE_ID service_id, PPC_SOURCE_KEY source_key)
{
	XUSHORT ppc_index;
	XBOOL is_monitored = XFALSE;

	ppc_index = PpcMON_GetIterator(service_id, source_key);
	if (ppc_index != PpcMON_End()) {
		is_monitored = XTRUE;
	}
	
	return is_monitored;
}

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcMONmoveToNext(XUSHORT *pIndex)
{
	for (; *pIndex < PPC_MONITOR_INDEX_MAX; (*pIndex)++) {
		if (PPC_Monitor[*pIndex].ppc_monitor_id != PPC_MONITOR_ID_ILLEGAL) {
			break;
		}
	}
	return;
}

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcMONmoveToNextByServiceId(PPC_SERVICE_ID service_id, XUSHORT *pIndex)
{
	do {
		PpcMONmoveToNext(pIndex);
	} while ((*pIndex < PPC_MONITOR_INDEX_MAX) && 
			 (PPC_Monitor[*pIndex].service_id != service_id));

	return;
}
