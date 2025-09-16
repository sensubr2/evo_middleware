#ifndef _PPC_SOURCE_KEY_H
#define _PPC_SOURCE_KEY_H
/******************************************************************************\
  \Include files
\******************************************************************************/
#include "xtvtypes.h"
#include "ppc_types.h"

/* Source Keys */

typedef struct _PPC_SOURCE_KEY {
	XPROGRAM_ID			prog_id;
	PPC_MONITOR_HANDLE  monitor_handle;
} PPC_SOURCE_KEY;

PKGFUNC void	PpcSourceKey_KeyInit(
					PPC_SOURCE_KEY *source_key);

PKGFUNC void	PpcSourceKey_SetProgId(
					PPC_SOURCE_KEY *source_key, XPROGRAM_ID prog_id);

PKGFUNC void	PpcSourceKey_SetMonitorHandle(
					PPC_SOURCE_KEY *source_key, PPC_MONITOR_HANDLE monitor_handle);

PKGFUNC XPROGRAM_ID PpcSourceKey_GetProgId(
				PPC_SOURCE_KEY source_key);

PKGFUNC PPC_MONITOR_HANDLE PpcSourceKey_GetMonitorHandle(
				PPC_SOURCE_KEY source_key);

PKGFUNC XBOOL PpcSourceKey_IsSame(PPC_SOURCE_KEY key1, PPC_SOURCE_KEY key2);

#endif
