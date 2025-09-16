/*********************************************************/
/*						  Services						 */
/*********************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "xtvtypes.h"
#include "ppc_types.h"
#include "ppc_logic_types.h"

/******************************************************************************\
  \Function prototypes
\******************************************************************************/

/*----------------------------------------------------------------------------*/

PKGFUNC PPC_SERVICE_ID			PpcSVC_GetServiceId(XUSHORT ppc_index);

/*----------------------------------------------------------------------------*/

PKGFUNC PPC_SOURCE_LIST			PpcSVC_GetSourceList(XUSHORT ppc_index);

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS					PpcSVC_GetInitialPrivateData(
									XUSHORT ppc_index,
									PPC_LOGIC_PRIVATE_DATA *pData);

/*----------------------------------------------------------------------------*/

PKGFUNC XBOOL					PpcSVC_IsStartEvent(
										XUSHORT ppc_index,
										PPC_SOURCE_EVENT source_event);

/*----------------------------------------------------------------------------*/

PKGFUNC XBOOL					PpcSVC_IsStopEvent(
										XUSHORT ppc_index,
										PPC_SOURCE_EVENT source_event);

/* Service Iteration */
/*----------------------------------------------------------------------------*/
PKGFUNC XUSHORT					PpcSVC_GetIterator(PPC_SERVICE_ID ppc_service_id);
PKGFUNC XUSHORT					PpcSVC_Begin(void);
PKGFUNC XUSHORT					PpcSVC_End(void);
PKGFUNC XUSHORT					PpcSVC_Next(XUSHORT ppc_index);
