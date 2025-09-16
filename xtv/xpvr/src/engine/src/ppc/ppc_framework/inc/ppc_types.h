/*********************************************************/
/*					PPC Types							 */
/*********************************************************/
#ifndef _PPC_TYPES_H
#define _PPC_TYPES_H
/******************************************************************************\
  \Include files
\******************************************************************************/
#include "xtvtypes.h"
#include "ppc.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/***********************************/
/*   Service Registry Definitions  */
/***********************************/



typedef XULONG PPC_SERVICE_ID;

/* Illegal service Id. number */
#define  PPC_SERVICE_ID_ILLEGAL	 ((PPC_SERVICE_ID)0)

#define PPC_BIT(shift) (0x1 << (shift))
#define PPC_SOURCE_FIRST ((PPC_SOURCE) PPC_BIT(0))

/* These MUST be defined as single bits */
typedef enum _PPC_SOURCE {
	PPC_SOURCE_ILLEGAL				= 0,
	PPC_SOURCE_IMPORT_LISTENER		= PPC_BIT(0),
	PPC_SOURCE_REQUEST				= PPC_BIT(1),

	/* Ensure this one is at the end of the bit list, numerically. */
	PPC_SOURCE_LAST					= PPC_BIT(2)
} PPC_SOURCE;

typedef int PPC_SOURCE_LIST;
#define PPC_SOURCE_LIST_ILLEGAL PPC_SOURCE_LAST


/*********************************/
/*    Source Event Definitions   */
/*********************************/

typedef enum _PPC_SOURCE_EVENT {
	PPC_SOURCE_EVENT_NONE,

	/* Import Listener events */
	PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_STARTED,
	PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_STOPPED,
	PPC_SOURCE_EVENT_IMPORT_LISTENER_TRANSFER_PROGRESS,

	/* PPC Request Source events */
	PPC_SOURCE_EVENT_REQUEST_START_TRANSFER_MONITOR,
	PPC_SOURCE_EVENT_REQUEST_STOP_TRANSFER_MONITOR
} PPC_SOURCE_EVENT;
#endif
