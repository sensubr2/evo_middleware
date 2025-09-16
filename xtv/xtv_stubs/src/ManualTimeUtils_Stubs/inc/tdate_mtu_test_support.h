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
*  File Name           : tdate_mtu_test_support.h
*  Author              : Dafna Kidron 
*  Originated          : 4/14/2010 1:59:08 PM
*  
*  Description         : Simulation of some TDATE functions and some TIME simulators - based on the simulation developed in RCM for labrat-testing.
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _TDATE_MTU_TEST_SUPPORT_H_
#define _TDATE_MTU_TEST_SUPPORT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS TIME_MTU_SetClock(XULONG current_time_in_sec);

PUBFUNC XSTATUS TIME_MTU_AddMinute(void);

PUBFUNC XSTATUS TIME_MTU_AddHour(void);


#endif /* _TDATE_MTU_TEST_SUPPORT_H_ */



