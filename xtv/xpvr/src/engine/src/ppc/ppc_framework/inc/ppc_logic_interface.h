#ifndef _PPC_LOGIC_INTERFACE_H
#define _PPC_LOGIC_INTERFACE_H
/******************************************************************************\
  \Include files
\******************************************************************************/
#include "xtvtypes.h"
#include "pbag.h"
#include "ppc.h"
#include "ppc_types.h"
#include "ppc_event_key.h"
#include "ppc_source_key.h"

/*-------------------------------------------------------*/
/* Logic Implementation API - Project Specific PPC Logic */
/*-------------------------------------------------------*/

/* These functions must be defined by the PPC Logic Implementation.        */
/* They perform algorithmic calcuations, send messages to clients and      */
/* make decisions whether the PPC should monitor a given program.		   */

PUBFUNC XSTATUS PpcLogic_Initialize(void);
PUBFUNC XSTATUS PpcLogic_Terminate(void);

PUBFUNC XSTATUS PpcLogic_Evaluate(
					_in_ PPC_SERVICE_ID service_id,
					_in_ PPC_SOURCE_KEY source_key,
					_in_ PBAG_HANDLE pbag_handle,
					_in_ XBOOL *pRemove);

PUBFUNC XSTATUS PpcLogic_StateQuery(
					PPC_STATE_QUERY state_query,
					PPC_SOURCE_KEY source_key,
					PBAG_HANDLE pbag_handle,
					PPC_STATE *pState);

PUBFUNC XBOOL PpcLogic_ValidateStartEvent(
					_in_ PPC_SERVICE_ID			ppc_service_id,
					_in_ PPC_SOURCE_EVENT		ppc_source_event,
					_in_ PPC_SOURCE_KEY			source_key,
					_in_ PBAG_HANDLE			pbag_handle);

PUBFUNC XSTATUS PpcLogic_GetTimeForReadyForPB ( 
					_in_ PPC_SOURCE_KEY		source_key,
					_in_ PPC_SERVICE_ID		service_id,
					_out_ XDURATION			*readyforpbinMs );


PUBFUNC XSTATUS PpcLogic_GetEventSourceKey(
					PPC_SERVICE_ID service_id,
					PPC_EVENT_KEY	event_key,
					PPC_SOURCE_KEY *pSource_key);
#endif
