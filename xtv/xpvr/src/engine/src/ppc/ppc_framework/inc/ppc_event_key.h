/*********************************************************/
/*						  Events						 */
/*********************************************************/
#ifndef _PPC_EVENT_KEY_H
#define _PPC_EVENT_KEY_H

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "xtvtypes.h"
#include "ppc.h"					/* Declares PPC public types */
#include "ppc_types.h"				/* Declares PPC Framework types */

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/* Internal representation DO NOT USE! */
typedef struct _PPC_EVENT_KEY {
	PPC_SOURCE		 source;
	PPC_SOURCE_EVENT source_event;

	struct _PPC_EVENT_KEY_EVENT_ITEMS {
		XPROGRAM_ID			prog_id;
		PPC_MONITOR_HANDLE  ppc_monitor_handle;
	} data;
} PPC_EVENT_KEY;


PKGFUNC void				PpcEventKey_InitKey(
								PPC_EVENT_KEY		*pKey,
								PPC_SOURCE			source,
								PPC_SOURCE_EVENT	source_event);

PKGFUNC void				PpcEventKey_SetProgId(
								PPC_EVENT_KEY		*pKey,
								XPROGRAM_ID			prog_id);

PKGFUNC void				PpcEventKey_SetPpcMonitorHandle(
								PPC_EVENT_KEY *		pKey,
								PPC_MONITOR_HANDLE	ppc_monitor_handle);

PKGFUNC PPC_SOURCE			PpcEventKey_GetSource(
								PPC_EVENT_KEY key);

PKGFUNC PPC_SOURCE_EVENT	PpcEventKey_GetSourceEvent(
								PPC_EVENT_KEY key);

PKGFUNC XPROGRAM_ID			PpcEventKey_GetProgId(
								PPC_EVENT_KEY key);

PKGFUNC PPC_MONITOR_HANDLE	PpcEventKey_GetPpcMonitorHandle(
								PPC_EVENT_KEY key);

#endif
