/*  ==============================================================================
  \Implementation Details:
	Implemenatation of interfaces exposed by URCM.

\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* project include files */

#include "urcm_common.h"
#include "urcm_gw.h"
#include "xtvtypes.h"
#include "xdebug_ng.h"


/******************************************************************************\
  \Definitions
\******************************************************************************/


/* debug definitions */
XDEBUG_DEFINE_FILE("urcm_gw", URCM)

/******************************************************************************\
  \Function prototypes
\******************************************************************************/

/******************************************************************************\
  \Variables
\******************************************************************************/
/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*============================================================================*/
URCM_STATUS URCM_GW_Init (void)
{
	XDEBUG_DEFINE_FUNC("URCM_GW_Init")

	URCM_STATUS stat = URCM_STATUS_OK;

	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_GW_Term (void)
{
	XDEBUG_DEFINE_FUNC("URCM_GW_Term")

	URCM_STATUS stat = URCM_STATUS_OK;

	return stat;
}

/*============================================================================*/
void URCM_GW_HandleMsg (URCM_MSG* msg)
{
	XDEBUG_DEFINE_FUNC("URCM_GW_HandleMsg")

	URCM_STATUS stat = URCM_STATUS_OK;
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
}

/*============================================================================*/
URCM_STATUS URCM_GW_HandleCheckConflictRequest (URCM_REQUEST_INDEX reqIndex,ULONG *conflict_mask)
{
	XDEBUG_DEFINE_FUNC("URCM_GW_HandleCheckConflictRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_REQUEST_TYPE request_type = URCM_REQUEST_TYPE_START;
	URCM_REQUEST request;
		
	XDEBUG_LOW_REPORT_1(0u,"Called with reqIndex: %d",reqIndex);
	
	stat = URCM_GetRequest(reqIndex,&request);

	if(URCM_STATUS_OK == stat)
	{
		request_type = request.initiator.request_type;
		
		if(URCM_REQUEST_TYPE_LIVE_STREAM == request_type)
		{
			*conflict_mask = 0;			
		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_GW_HandleGetConflictSetsRequest (URCM_REQUEST_INDEX reqIndex,URCM_INT_CONFLICTED_SET *sug_sets,USHORT *num_of_sets)
{
	XDEBUG_DEFINE_FUNC("URCM_GW_HandleGetConflictSetsRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_GW_HandleGetConflictItemsRequest (URCM_REQUEST_INDEX reqIndex,URCM_INT_CONFLICTED_ITEM *conf_items,USHORT *num_of_items)
{
	XDEBUG_DEFINE_FUNC("URCM_GW_HandleGetConflictItemsRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_GW_HandleResolveConflictRequest (URCM_REQUEST_INDEX reqIndex,URCM_CONFLICT_STATUS *conf_status)
{
	XDEBUG_DEFINE_FUNC("URCM_GW_HandleResolveConflictRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*============================================================================*/
