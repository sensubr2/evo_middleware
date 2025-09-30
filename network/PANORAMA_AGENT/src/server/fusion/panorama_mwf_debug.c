/*****************************************************************************
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y		C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

**********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

#include <string.h>
#include <stdarg.h>

/* project include files */
#include "pan_common.h"
#include "panorama_mwf_debug.h"
#include "diag_log.h"
#include "panorama_agent.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/* definitions for DIAG module: */
#define PANORAMA_MWF_DIAG_TRACE_BIT_PATTERN ( (uint32_t)DIAG_CMN_TRACE_FATAL | \
	(uint32_t)DIAG_CMN_TRACE_ERROR | \
	(uint32_t)DIAG_CMN_TRACE_WARN   )

#define PAN_SEGMENT_NAME "PAN"
/*****************************************************************************\
\Variables
\*****************************************************************************/

static int PANORAMA_MWFDebugInitCalls = 0;

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
static char statusString[][40] =
{ {"OK"}, /*PCAT_VIEW_STATUS_OK*/
{"Failure"}, /*PCAT_VIEW_STATUS_FAILURE*/
{"Invalid parameters"}, /*PCAT_VIEW_STATUS_INVALID_PARAMS*/
{"Not supported API"},/*PCAT_VIEW_STATUS_NOT_SUPPORTED_API*/
{" "}
};
/*===========================================================================*/
void PANORAMA_MWF_XDEBUG_Init(void)
{
	/*TODO return error code and assert on error. */
	SYSTEM_STATUS sysStat;
	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_XDEBUG_Init");

	if (PANORAMA_MWFDebugInitCalls++ > 0){
		return;
	}

	/*init diag api:*/
	sysStat=DIAG_LOG_Init(); E(sysStat);
	{
		/* error, but can't display it */
	}

	/*init the PANORAMA_MWF DIAG segment: */
	sysStat=PANOS_SEG_Register(PAN_SEGMENT_NAME, &seg_pan); E(sysStat);
	sysStat=DIAG_LOG_SetTraceSettings(seg_pan, PANORAMA_MWF_DIAG_TRACE_BIT_PATTERN); E(sysStat);
	sysStat=DIAG_LOG_FormatTraceSegment(seg_pan,"", (char *)PAN_SEGMENT_NAME,"%m %f %l"); E(sysStat);

E_EXIT:
	return;

}

void PANORAMA_MWF_XDEBUG_Shut(void){
	SYSTEM_STATUS sysStat;
	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_XDEBUG_Shut");
	/*TODO return error code and assert on error. */

	if (--PANORAMA_MWFDebugInitCalls > 0){
		return;
	}

	sysStat=DIAG_LOG_UnregisterTraceSegment(seg_pan); E(sysStat);
	sysStat=DIAG_LOG_Term(); E(sysStat);

E_EXIT:
	return;

}

char* PANORAMA_MWF_ConvertStatusToStr(SYSTEM_STATUS stat) {

	char *statusStr;

	switch (stat) {
		case PANORAMA_AGENT_STATUS_OK: statusStr=statusString[0]; break;
		case PANORAMA_AGENT_STATUS_FAILURE: statusStr=statusString[1]; break;
		case PANORAMA_AGENT_STATUS_INVALID_PARAMETERS: statusStr=statusString[2]; break;
		case PANORAMA_AGENT_STATUS_NOT_SUPPORTED_API: statusStr=statusString[3]; break;
		default: statusStr=statusString[4]; break;

	}

	return statusStr;
}

