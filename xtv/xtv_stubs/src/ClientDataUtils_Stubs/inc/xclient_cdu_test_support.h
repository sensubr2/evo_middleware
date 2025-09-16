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
*  File Name           : xclient_cdu_test_support.h
*  Author              : Dafna Kidron 
*  Originated          : 4/14/2010 1:59:08 PM
*  
*  Description         : Simulation of some XClient's functions - based on the simulation developed in RCM for labrat-testing.
*                      : When using this simulation - you can also use the xpvr_cdu_stubs which is based on this xclient simulation (see xpvr_cdu_stubs.h file).
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XCLIENT_CDU_TEST_SUPPORT_H_
#define _XCLIENT_CDU_TEST_SUPPORT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "x37_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS XCLIENT_CDU_Add(_in_ XUCHAR *client_name,
							   _in_ int dest,
							   _out_ XCLIENT_ID *pClient_id);


#endif /* _XCLIENT_CDU_TEST_SUPPORT_H_ */



