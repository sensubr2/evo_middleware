/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : 
*  Task/Module Name    : 
*  File Name           : stubs_def.h
*  Author              : Aharon Mazor 
*  Originated          : 2/13/2007 9:21:08 AM
*  
*  Description         : Stubs definitions
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XT_T048_CI_STUBS_UTILS_H_
#define _XT_T048_CI_STUBS_UTILS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

unsigned int XT_T048_COMMON_IMPL_UTILS_SetTimer(unsigned long nValue, 
	unsigned int nIDEvent, unsigned int uElapse, void* lpTimerFunc);

void XT_T048_COMMON_IMPL_UTILS_KillTimer(unsigned long nValue, unsigned int nIDEvent);


#endif /* _XT_T048_CI_STUBS_UTILS_H_ */



