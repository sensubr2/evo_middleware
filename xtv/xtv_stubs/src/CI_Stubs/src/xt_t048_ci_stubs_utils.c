/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifdef _MSC_VER
#include <stdio.h>
#include <windows.h>
#include <time.h>
#endif


/* project include files */
#include "xt_t048_ci_stubs_utils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
unsigned int XT_T048_COMMON_IMPL_UTILS_SetTimer(unsigned long nValue, 
					  unsigned int nIDEvent,
					  unsigned int uElapse,
					  void* lpTimerFunc)
{
	return SetTimer(nValue, nIDEvent, uElapse, (TIMERPROC)lpTimerFunc);
}

void XT_T048_COMMON_IMPL_UTILS_KillTimer(unsigned long nValue, unsigned int nIDEvent)
{
	KillTimer(nValue, nIDEvent);
}