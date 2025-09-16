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

/***********************************************/
/*            Service Registration             */
/***********************************************/

/**************************************************************/
/* Service Registration occurs at startup of a PPC Service.   */
/* The registration informs the PPC Framework which inputs    */
/* the service needs when monitoring.                         */
/**************************************************************/

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS					PpcSVC_RegisterService(
									PPC_SOURCE_LIST			source_list,
									PPC_SOURCE_EVENT		start_monitor_event,
									PPC_SOURCE_EVENT		stop_monitor_event,
									PPC_LOGIC_PRIVATE_DATA	initial_private_data,
									PPC_SERVICE_ID			*pPpc_service_id);

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS					PpcSVC_UnregisterService(
									PPC_SERVICE_ID ppc_service_id);

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS					PpcSVC_UnregisterAllServices(void);

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS					PpcSVC_GetDestination(
									PPC_SERVICE_ID service_id,
									PPC_SOURCE_KEY source_key,
									XLOCATOR *pDest);

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS					PpcSVC_SetPrivateData(
									_in_ PPC_SERVICE_ID service_id,
									_in_  PPC_SOURCE_KEY source_key,
									_in_  PPC_LOGIC_PRIVATE_DATA private_data);

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS					PpcSVC_GetPrivateData(
									_in_  PPC_SERVICE_ID service_id,
									_in_  PPC_SOURCE_KEY source_key,
									_out_ PPC_LOGIC_PRIVATE_DATA *pPrivate_data);

/*----------------------------------------------------------------------------*/

PKGFUNC XSTATUS					PpcSVC_GetLastEvent(
									_in_ PPC_SERVICE_ID service_id,
									_in_ PPC_SOURCE_KEY source_key,
									_out_ PPC_SOURCE_EVENT *pSource_event);
