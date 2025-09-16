/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: ppc_source_registry.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module implements the PPC Source Registry
  It is part of the PPC Framework. A Source Registry is shared by all monitors
  which need to relate to an entity from a foreign source (such as CTM).

  Each source registry type is keyed by a particular data item (example: CTM is keyed
  by Prog Id).  When a monitor stops or starts, the necessary source registry entries
  are created (or shared if already existing).

  If a connection to the external source is needed, the Source Connect adapter
  for that source is used.  See "ppc_source_connect.h/c"

  When a shared item is no longer needed (when it's not being used by any monitor),
  the item is released and any connection to the external source via Source Connect
  is also cancelled.

 \******************************************************************************/
/*********************************************************/
/*						  Source Registration			 */
/*********************************************************/

/********************************************************************/
/* For those sources which require registration (i.e. Import		*/
/* Listener) the PPC Framework performs the registration			*/
/* on behalf of all PPC Services.									*/
/********************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "pvr_common.h"

#include "ppc_logic_types.h"		/* Declares project-specific PpcLogic Types */

#include "ppc_logic_interface.h"	/* Declares APIs which must be implemented
									 * by the project-specific PpcLogic */

#include "ppc_source_connect.h"		/* Declares Source Connect API */
#include "ppc_monitor.h"			/* Declares Monitoring Interface to PPC Logic*/

/* The following APIs are implemented within this file. */
#include "ppc_source_registry.h"	/* Declares Source Event/Information Interface */

/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC_SOURCE_REGISTRY", PVR)

/************************************/
/*    Source Registry Definitions   */
/************************************/

#define PPC_SOURCE_REGISTRY_MAX 20
#define PPC_SOURCE_REGISTRY_INDEX_ILLEGAL PPC_SOURCE_REGISTRY_MAX

typedef XULONG PPC_SOURCE_REGISTRY_ID;

/* Import Listener source data */
typedef struct _PPC_SOURCE_REGISTRY_IMPORT_LISTENER {
	XPROGRAM_ID				prog_id;		/* Registry Key */
	IMPORT_LISTENER_HANDLE	listener_handle;
} PPC_SOURCE_REGISTRY_IMPORT_LISTENER;

/* Request source data */
typedef struct _SOURCE_REGISTRY_PPC_REQUEST {
	PPC_MONITOR_HANDLE		monitor_handle;	/* Registry key. */
	XPROGRAM_ID				prog_id;
} PPC_SOURCE_REGISTRY_REQUEST;

/* Source Registry Entries */
typedef struct _PPC_SOURCE_REGISTRY {
	PPC_SOURCE_REGISTRY_ID	source_registry_id;
	XUSHORT				use_count;
	PPC_SOURCE			tag;

	union _SOURCE_REGISTRY_UNION {
		PPC_SOURCE_REGISTRY_IMPORT_LISTENER	import_listener;
		PPC_SOURCE_REGISTRY_REQUEST			request;
	} data;

} PPC_SOURCE_REGISTRY;

/* PPC Framework Typedefs. Do not change */
typedef XSTATUS (*PpcSRcreator)   (PPC_SOURCE_KEY source_key, XUSHORT ppc_index);
typedef XSTATUS (*PpcSRdestroyer) (XUSHORT ppc_index);
typedef XBOOL	(*PpcSRfinder)    (PPC_SOURCE_KEY source_key, XUSHORT ppc_index);

/******************************************************************************\
  \Constants
\******************************************************************************/

/* Illegal source registry Id. number */
const PPC_SOURCE_REGISTRY_ID	 PPC_SOURCE_REGISTRY_ID_ILLEGAL	= 0;

/******************************************************************************\
  \Variables
\******************************************************************************/

static PPC_SOURCE_REGISTRY		PPC_Source_Registry[PPC_SOURCE_REGISTRY_MAX];

static XBOOL initialized = XFALSE;  /* Indicates whether module is initialized. */

/******************************************************************************\
  \Function prototypes
\******************************************************************************/


/* External Sources */
/*
 * Each external source supported needs three functions:

 * (1) creation function.				Example: PpcSRcreateImportListener()
 * (2) destruction function (optional). Example: PpcSRdestroyImportListener()
 * (3) find function.					Example: PpcSRfindImportListenerByProgramId()
 *
 * The typedefs PpcSRcreate, PpcSRdestroyer and PpcSRfinder are used for
 * each of these three. In case there is no destruction function needed, XNULL
 * will be used in it's place See case PPC_SOURCE_REQUEST: in PpcSR_UnmonitorSources
 * for an example where XNULL is used as the destruction function.
 */


/*----------------------------------------------------------------------------*/


/* Source Creation (required): see typedef PpcSRcreator. */
PRVFUNC XSTATUS					PpcSRcreateImportListener(
									PPC_SOURCE_KEY source_key,
									XUSHORT ppc_index);

PRVFUNC XSTATUS					PpcSRcreateRequest(
									PPC_SOURCE_KEY source_key,
									XUSHORT ppc_index);

/* Source Destruction (optional): see typedef PpcSRdestroyer. */
PRVFUNC XSTATUS					PpcSRdestroyImportListener(XUSHORT ppc_index);

/* Source Registry Key searches (required). see typedef PpcSRfinder */
PRVFUNC XBOOL					PpcSRfindImportListenerByProgramId(
									PPC_SOURCE_KEY source_key,
									XUSHORT ppc_index);

PRVFUNC XBOOL					PpcSRfindRequestByMonitorHandle(
									PPC_SOURCE_KEY source_key,
									XUSHORT ppc_index);

/* End of editable section of Function Prototypes */

/*------------------------------------------------------------------------------*/

/* Framework functions. Do not change. */

PRVFUNC void					PpcSRinitialize(void);

PRVFUNC XSTATUS					PpcSRregister(
										PPC_SOURCE		source,
										PPC_SOURCE_KEY	source_key,
										PpcSRfinder		finder_func,
										PpcSRcreator	creator_func);

PRVFUNC XSTATUS					PpcSRunregister(
										PPC_SOURCE		source,
										PPC_SOURCE_KEY	source_key,
										PpcSRfinder		finder,
										PpcSRdestroyer	destroyer);

PRVFUNC XSTATUS					PpcSRcreateEntry(
                    PPC_SOURCE		source,
										PPC_SOURCE_KEY	source_key,
										PpcSRcreator	source_creator,
										XUSHORT			*pIndex);

PRVFUNC XSTATUS					PpcSRdestroyEntry(
										XUSHORT			ppc_index,
										PpcSRdestroyer	source_destroyer);

PRVFUNC XSTATUS					PpcSRfindEntry(
										PPC_SOURCE		source,
										PPC_SOURCE_KEY	source_key,
										PpcSRfinder		finder,
										XUSHORT			*ppc_index);

PRVFUNC PPC_SOURCE_REGISTRY_ID	PpcSRnextSrId(XUSHORT ppc_index);

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcSR_MonitorSources(PPC_SOURCE_LIST source_list,
									 PPC_SOURCE_KEY source_key)
{
	XDEBUG_DEFINE_FUNC("PpcSR_MonitorSources")
	XSTATUS					stat = X_OK;
	PPC_SOURCE				source_type;
	PPC_SOURCE_LIST			source_rollback_list;

	if (!initialized)
	{
		PpcSRinitialize();
	}

	source_rollback_list = 0x0;

	for (source_type = PPC_SOURCE_FIRST;
		 (stat == X_OK) && (source_type < PPC_SOURCE_LAST); source_type <<= 0x1)
	{
		if (source_list & source_type)
		{
			switch (source_type)
			{
				case PPC_SOURCE_IMPORT_LISTENER:
					stat = PpcSRregister(
								PPC_SOURCE_IMPORT_LISTENER,
								source_key,
								PpcSRfindImportListenerByProgramId,
								PpcSRcreateImportListener);

					break;

				case PPC_SOURCE_REQUEST:
					stat = PpcSRregister(
								PPC_SOURCE_REQUEST,
								source_key,
								PpcSRfindRequestByMonitorHandle,
								PpcSRcreateRequest);

					break;

				default:
					stat = X_ERROR;
					/* Assert: corrupted master sources enum list */
					break;
			}

			if (stat == X_OK)
			{
				/* Include the source as successfully registered. */
				source_rollback_list |= source_type;
			}
		}

		/* In case of error, undo source registrations. */
		if (stat != X_OK)
		{
			/* Ignore status, which is already not OK */
			(void) PpcSR_UnmonitorSources(source_rollback_list, source_key);
		}

	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS PpcSR_UnmonitorSources(PPC_SOURCE_LIST source_list,
									   PPC_SOURCE_KEY source_key)
{
	XDEBUG_DEFINE_FUNC("PpcSR_UnmonitorSources")
	XSTATUS stat = X_OK;
	XSTATUS unregister_stat = X_OK;
/*[AG] Error: DBS_SD_PVR "ppc_source_registry.c", line 286: error: declaration may not appear after
        executable statement in block PPC_SOURCE source_type; */
	
	PPC_SOURCE source_type;

	if (!initialized)
	{
		PpcSRinitialize();
	}

	for (source_type = PPC_SOURCE_FIRST;
			 source_type < PPC_SOURCE_LAST; source_type <<= 0x1)
	{
		if (source_list & source_type)
		{
			switch (source_type)
			{
				case PPC_SOURCE_IMPORT_LISTENER:
					unregister_stat = PpcSRunregister(
											PPC_SOURCE_IMPORT_LISTENER,
											source_key,
											PpcSRfindImportListenerByProgramId,
											PpcSRdestroyImportListener);
					break;
				case PPC_SOURCE_REQUEST:
					unregister_stat = PpcSRunregister(
											PPC_SOURCE_REQUEST,
											source_key,
											PpcSRfindRequestByMonitorHandle,
											XNULL);
					break;
				default:
					stat = X_ERROR;
					/* Assert: corrupted master source type enum list */

			}

			if (stat == X_OK)
			{
				stat = unregister_stat;
			}
		}

	}
	return stat;
}


/******************************************************************************\
  \Private function bodies
\******************************************************************************/

/************************************************/
/*       Private Source Registry Management        */
/************************************************/

/* Import Listener Registry Entry Create/Destroy */

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpcSRcreateImportListener(PPC_SOURCE_KEY source_key, XUSHORT ppc_index)
/*!<
  \Description: Create an Import Listener Source Registry entry.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcSRcreateImportListener")
	XSTATUS	stat = X_OK;

	PPC_Source_Registry[ppc_index].data.import_listener.prog_id = PpcSourceKey_GetProgId(source_key);

	/* Requires connection to outside source. See "ppc_source_connect.h/c" */
	stat = PpcSC_CreateImportListenerSession(
					PPC_Source_Registry[ppc_index].data.import_listener.prog_id,
					(IMPORT_LISTENER_USER_DATA) ppc_index,
					&PPC_Source_Registry[ppc_index].data.import_listener.listener_handle);
	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpcSRdestroyImportListener(XUSHORT ppc_index)
/*!<
  \Description: Destroy an Import Listener Source Registry entry.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcSRdestroyImportListener")
	XSTATUS stat = X_OK;

	/* Disconnect from the outside source (the Import Listener). */
	stat = PpcSC_DestroyImportListenerSession(
					PPC_Source_Registry[ppc_index].data.import_listener.listener_handle);
	return stat;
}

/* Request Registry Entry Create/Destroy */

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpcSRcreateRequest(PPC_SOURCE_KEY source_key, XUSHORT ppc_index)
/*!<
  \Description: Create a Request Source Registry entry.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcSRcreateRequest")
	XSTATUS			  stat = X_OK;

	PPC_Source_Registry[ppc_index].data.request.prog_id			= PpcSourceKey_GetProgId(source_key);
	PPC_Source_Registry[ppc_index].data.request.monitor_handle	= PpcSourceKey_GetMonitorHandle(source_key);

	return stat;
}

/* Request Registry Entry: No destruction. Default used. */

/********************************************/
/* Private Source Registry Search Functions */
/********************************************/
/* 
 * There is a search function for each type of source. The search
 * function will be based on the key type from that source (e.g. prog id).
 * from Import Listener)  See PpcSRfindEntry.
 */

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL PpcSRfindImportListenerByProgramId(PPC_SOURCE_KEY source_key, XUSHORT ppc_index)
/*!<
  \Description: Find Import Listener source registry entry by program id.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	return (PPC_Source_Registry[ppc_index].data.import_listener.prog_id == 
					PpcSourceKey_GetProgId(source_key)) ? XTRUE : XFALSE;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XBOOL PpcSRfindRequestByMonitorHandle(PPC_SOURCE_KEY source_key, XUSHORT ppc_index)
/*!<
  \Description: Find request source registry entry by PPC Monitor Handle.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	return (PPC_Source_Registry[ppc_index].data.request.monitor_handle == 
					PpcSourceKey_GetMonitorHandle(source_key)) ? XTRUE : XFALSE;
}


/*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
/*					Framework functions - do not change						  */
/*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/

PRVFUNC void PpcSRinitialize(void)
{
	XUSHORT ppc_index;
	for (ppc_index = 0; ppc_index < PPC_SOURCE_REGISTRY_MAX; ppc_index++)
	{
		PPC_Source_Registry[ppc_index].source_registry_id = PPC_SOURCE_REGISTRY_ID_ILLEGAL;
	}
	initialized = XTRUE;
	return;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcSRregister(
					PPC_SOURCE		source,
					PPC_SOURCE_KEY	source_key,
					PpcSRfinder		finder,
					PpcSRcreator	creator)
{
	XDEBUG_DEFINE_FUNC("PpcSRregister")
	XSTATUS stat = X_OK;
	XUSHORT ppc_index;

	stat = PpcSRfindEntry(source, source_key, finder, &ppc_index);

	if ((stat == X_OK) && (ppc_index == PPC_SOURCE_REGISTRY_INDEX_ILLEGAL)) {
		stat = PpcSRcreateEntry(source, source_key, creator, &ppc_index);
	}

	if (stat == X_OK) {
		PPC_Source_Registry[ppc_index].use_count++;
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcSRunregister(
					PPC_SOURCE		source,
					PPC_SOURCE_KEY	source_key,
					PpcSRfinder		finder,
					PpcSRdestroyer	destroyer)
{
	XDEBUG_DEFINE_FUNC("PpcSRunregister")
	XSTATUS stat = X_OK;
	XUSHORT ppc_index;

	stat = PpcSRfindEntry(source,
						  source_key,
						  finder,
						  &ppc_index);

	if (ppc_index == PPC_SOURCE_REGISTRY_INDEX_ILLEGAL)
	{
		stat = X_ERROR;
	}

	if (stat == X_OK)
	{
		PPC_Source_Registry[ppc_index].use_count--;
		if (PPC_Source_Registry[ppc_index].use_count == 0)
		{
			stat = PpcSRdestroyEntry(ppc_index, destroyer);
		}
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcSRcreateEntry(
          PPC_SOURCE		source,
					PPC_SOURCE_KEY	source_key,
					PpcSRcreator	source_creator,
					XUSHORT			*pIndex)
/*!<
  \Description: Create a Source Registry entry.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcSRcreateEntry")
	XSTATUS						stat = X_OK;
	int							i;

	*pIndex = PPC_SOURCE_REGISTRY_INDEX_ILLEGAL;

	/* Find an open slot */
	for (i = 0; i < PPC_SOURCE_REGISTRY_MAX; i++)
	{
		if (PPC_Source_Registry[i].source_registry_id == PPC_SOURCE_REGISTRY_ID_ILLEGAL)
		{
			break;  /* Open slot found. */
		}
	}

	/* If an open slot was found... */
	if (i != PPC_SOURCE_REGISTRY_MAX)
	{
		/* Allocate and initialize the monitor, pointing the output parameter to it. */
		PPC_Source_Registry[i].source_registry_id			= PpcSRnextSrId(i);
		PPC_Source_Registry[i].use_count					= 0;
    PPC_Source_Registry[i].tag  = source;

		if (source_creator != XNULL)
			stat = source_creator(source_key, i);
		else  {
			XDEBUG_ASSERT_ZERO("Error: Creator function null.");
		}

		if (stat == X_OK)
		{
			/* Point the output parameter to the source registry entry. */
			*pIndex      = i;

		} else {

			PPC_Source_Registry[i].source_registry_id = PPC_SOURCE_REGISTRY_ID_ILLEGAL;
			/* ASSERT */
		}
	} else {/* If no open slot is available, issue error. */
		stat = PPC_ERR_CANT_ALLOCATE;
		/* ASSERT */
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PpcSRdestroyEntry(XUSHORT ppc_index, PpcSRdestroyer source_destroyer)
/*!<
  \Description: Destroy a Source Registry entry.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcSRdestroyEntry")
	XSTATUS stat = X_OK;
	if (ppc_index >= PPC_SOURCE_REGISTRY_MAX)
	{
		stat = X_ERROR;
	}

	if (stat == X_OK) {
		/* Insure that the source exists, but that its reference count is zero. */
		if ((PPC_Source_Registry[ppc_index].source_registry_id != PPC_SOURCE_REGISTRY_ID_ILLEGAL) &&
			(PPC_Source_Registry[ppc_index].use_count == 0))
		{
			if (source_destroyer != XNULL)
				stat = source_destroyer(ppc_index);

			/* Deallocate the monitor. */
			PPC_Source_Registry[ppc_index].source_registry_id = PPC_SOURCE_REGISTRY_ID_ILLEGAL;
		} else {
			stat = X_ERROR;
			/* ASSERT */
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PpcSRfindEntry(
					PPC_SOURCE		source,
					PPC_SOURCE_KEY	source_key,
					PpcSRfinder		finder,
					XUSHORT *		ppc_index)
/*!<
  \Description: Find source registry entry.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcSRfindEntry")
	XUSHORT i;
	XSTATUS stat = X_OK;

	if (ppc_index != XNULL)
	{
		*ppc_index = PPC_SOURCE_REGISTRY_INDEX_ILLEGAL;
		for (i = 0; i < PPC_SOURCE_REGISTRY_MAX; i++)
		{
			if ((PPC_Source_Registry[i].source_registry_id != PPC_SOURCE_REGISTRY_ID_ILLEGAL) &&
				(PPC_Source_Registry[i].tag == source))
			{
				if (finder(source_key, i) == XTRUE)
				{
					break;
				}
			}
		}
		if (i < PPC_SOURCE_REGISTRY_MAX)
			*ppc_index = i;
	} else {
		stat = X_ERROR;
		XDEBUG_ASSERT_ZERO("Null parameter");
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC PPC_SOURCE_REGISTRY_ID PpcSRnextSrId(XUSHORT ppc_index)
/*!<
  \Description: Generate a Source Registry entry Id.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PpcSRnextSrId")
	static PPC_SOURCE_REGISTRY_ID next_source_registry_id = 1;
	PPC_SOURCE_REGISTRY_ID new_id;

	if (next_source_registry_id == (0x1 << 24))
	{
		next_source_registry_id = 1;
	}

	new_id = next_source_registry_id | (ppc_index << 24);

	next_source_registry_id++;

	return new_id;
}

