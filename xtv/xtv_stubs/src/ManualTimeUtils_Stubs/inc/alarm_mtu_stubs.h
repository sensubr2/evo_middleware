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
*  File Name           : alarm_mtu_stubs.h
*  Author              : Dafna Kidron 
*  Originated          : 4/14/2010 1:59:08 PM
*  
*  Description         : Simulation of some Alarm functions - based on the simulation developed in RCM for labrat-testing.
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _ALARM_MTU_STUBS_H_
#define _ALARM_MTU_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"

/* project include files */
#include "xtvser_common.h"
#include "alarm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS ALARM_MTU_STUB_SetABS(ALARM_ABS *pTimer);

PUBFUNC XSTATUS ALARM_MTU_STUB_ClearABS(ALARM_ABS *pTimer);

PUBFUNC XSTATUS ALARM_MTU_STUB_SetREL(ALARM_REL *pTimer);

PUBFUNC XSTATUS ALARM_MTU_STUB_ClearREL(ALARM_REL *pTimer);

#endif /* _ALARM_MTU_STUBS_H_ */



