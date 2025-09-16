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
#ifndef _XUTIL_LOW_TR_STUBS_H_
#define _XUTIL_LOW_TR_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_IsTimeAvailable (XBOOL *is_init);

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_IsTuningInfoAvailable (XBOOL *is_init)

/*===========================================================================*/
PUBFUNC XUTIL_TR_STUB_SetTimeAvailable();

/*===========================================================================*/
PUBFUNC XUTIL_TR_STUB_SetTuningInfoAvailable();

#endif /* _XUTIL_LOW_TR_STUBS_H_ */



