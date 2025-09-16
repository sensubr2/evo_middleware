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
*  File Name           : xsetup_ms_test_support.h
*  Author              : Dafna Kidron 
*  Originated          : 4/14/2010 1:59:08 PM
*  
*  Description         : Simulation of some XSetup's functions - based on the simulation developed in RCM for labrat-testing.
*                      : The simulation is based on setting values for the XSetup's vars, by the MY_XSETUP_Set<> functions below,
*                      : and then getting them by the standard XSetup's APIs.
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XSETUP_MS_TEST_SUPPORT_H_
#define _XSETUP_MS_TEST_SUPPORT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "x37_setup.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS XSETUP_MS_SetMinimumRecordingDiskSize (_in_ XULONG size);

PUBFUNC XSTATUS XSETUP_MS_SetDeletionMode (_out_ XDEL_MODE mode);

#endif /* _XSETUP_MS_TEST_SUPPORT_H_ */



