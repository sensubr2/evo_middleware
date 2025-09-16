#ifndef _PPC_MON_H
#define _PPC_MON_H
/******************************************************************************\
  \Include files
\******************************************************************************/
#include "xtvtypes.h"
#include "ppc_types.h"
#include "ppc_logic_types.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/* Monitoring */
PKGFUNC XSTATUS					PpcMON_StartMonitor(
									PPC_SERVICE_ID			service_id,
									PPC_SOURCE_KEY			source_key,
									XLOCATOR				*pDest,
									PPC_SOURCE_EVENT		ppc_source_event,
									PBAG_HANDLE				pbag_handle);

PKGFUNC XSTATUS					PpcMON_StopMonitor(
									XUSHORT ppc_index);

PKGFUNC XSTATUS					PpcMON_GetPbagHandle(
									PPC_SERVICE_ID service_id,
									PPC_SOURCE_KEY source_key,
									PBAG_HANDLE *pPbag_handle);

PKGFUNC XSTATUS					PpcMON_StopSvcMonitors(
									PPC_SERVICE_ID ppc_service_id);

PKGFUNC XUSHORT					PpcMON_GetIterator(
									PPC_SERVICE_ID service_id,
									PPC_SOURCE_KEY source_key);

PKGFUNC XSTATUS					PpcMON_GetPrivateDataByIndex(
									XUSHORT ppc_index, PPC_LOGIC_PRIVATE_DATA *pData);

PKGFUNC XSTATUS					PpcMON_SetPrivateDataByIndex(
									XUSHORT ppc_index, PPC_LOGIC_PRIVATE_DATA data);

PKGFUNC XSTATUS					PpcMON_GetPbagByIndex(
									XUSHORT ppc_index, PBAG_HANDLE *pHandle);

PKGFUNC XSTATUS					PpcMON_GetDestByIndex(
									XUSHORT ppc_index, XLOCATOR *pDest);

PKGFUNC XSTATUS					PpcMON_GetLastEventByIndex(
									XUSHORT ppc_index, PPC_SOURCE_EVENT *pLast_event);

PKGFUNC XSTATUS					PpcMON_SetLastEventByIndex(
									XUSHORT ppc_index, PPC_SOURCE_EVENT last_event);
					
PKGFUNC XSTATUS					PpcMON_GetServiceId(
									XUSHORT ppc_index,
									PPC_SERVICE_ID *pService_id);

PKGFUNC XSTATUS					PpcMON_GetSourceKey(
									XUSHORT ppc_index,
									PPC_SOURCE_KEY *pSource_key);

/* Monitor Iteration */
PKGFUNC XUSHORT					PpcMON_Begin(void);

PKGFUNC XUSHORT					PpcMON_Next(XUSHORT ppc_index);

PKGFUNC XUSHORT					PpcMON_BeginByServiceId(PPC_SERVICE_ID service_id);

PKGFUNC XUSHORT					PpcMON_NextByServiceId(
									PPC_SERVICE_ID service_id,
									XUSHORT monitor_index);

PKGFUNC XUSHORT					PpcMON_End(void);
#endif
