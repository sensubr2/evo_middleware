/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "stdint.h"
#include "atm_debug.h" 

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

uint32_t ATM_LoggingId = 0U;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool IsInit = false;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
 void ATM_DEBUG_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_DEBUG_Init)
	SYSTEM_STATUS	status;

	ATM_XJMP_GO_S(IsInit == false);
	IsInit = true;

	status = DIAG_LOG_Init();
    if (status != DIAG_LOG_STATUS_SUCCESS)
    {
        ATM_LOG_WARNING_1("ATM_DEBUG_Init: DIAG_LOG_Init failed (status = %d)", status);
    }

	status = DIAG_LOG_RegisterTraceSegment(ATM_NAME, (uint32_t)strlen(ATM_NAME), NULL, &ATM_LoggingId);
	if (status != DIAG_LOG_STATUS_SUCCESS)
	{
		ATM_LOG_WARNING_1("ATM_DEBUG_Init: DIAG_LOG_RegisterTraceSegment failed (status = %d)", status);
	}
	else
	{
		ATM_LOG_LOW_REPORT_0("ATM Debug Registerd");
	}

	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
void ATM_DEBUG_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_DEBUG_Term)
	SYSTEM_STATUS	status;

	ATM_XJMP_GO_S(IsInit == true);
	IsInit = false;
	status = DIAG_LOG_UnregisterTraceSegment(ATM_LoggingId);
	if (status != DIAG_LOG_STATUS_SUCCESS)
	{
		ATM_LOG_WARNING_1("ATM_DEBUG_Term: DIAG_LOG_UnregisterTraceSegment failed (status = %d)", status);
	}
	else
	{
		ATM_LOG_LOW_REPORT_0("ATM_DEBUG_Term: ATM Debug UnRegisterd");
	}

    (void)DIAG_LOG_Term();

	ATM_EXIT_POINT
	return;
}

 #ifdef ATM_CONFIG_DEBUG_ON
 #ifdef	ATMLIB_DEBUG_ASSERT_ABORT_ON
/*===========================================================================*/
PUBFUNC void ATM_Abort_With_Arg(const char *text, char *file_name, int line_num, const char *expression)
{	
	/* This abort mechanism is used instead of assert.h, because the latter does 
	not cause an exception the debugger can catch. In this mechanism the calling
	stack is available for the debugger. */
	ATM_DEBUG_DEFINE_FUNC(ATM_Abort_With_Arg)
	int x = 0;

	ATM_LOG_FATAL_4("%s %s %d %s\n", text, file_name, line_num, expression);

	/* lint --e(414) yes, we know a division by zero may happen in the next line */
	x = 5/x; /* Halt execution */
}
#endif	/* ATMLIB_DEBUG_ASSERT_ABORT_ON */
#endif	/* ATM_CONFIG_DEBUG_ON */


