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
*  File Name           : deviceman_ms_stubs.h
*  Author              : Dafna Kidron 
*  Originated          : 4/14/2010 1:59:08 PM
*  
*  Description         : Simulation of some deviceman's functions - based on the simulation developed in RCM for labrat-testing.
*                      : The simulation is based on setting values for the deviceman's vars, by the MY_deviceman_Set<> functions below,
*                      : and then getting them by the standard deviceman's APIs.
*  
******************************************************************************
\*****************************************************************************/
#ifndef _DEVICEMAN_MS_STUBS_H_
#define _DEVICEMAN_MS_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_deviceman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS DEVICEMAN_MS_STUB_GetDeviceInfo (_out_ XDEVMAN_LOGICAL_DEVICE_INFO *p_device_info);
PUBFUNC XSTATUS DEVICEMAN_MS_STUB_GetExternalDeviceInfo (_out_ XDEVMAN_LOGICAL_DEVICE_INFO *p_device_info);


PUBFUNC XSTATUS DEVICEMAN_MS_STUB_SetDeviceInfo (_in_ XDEVMAN_LOGICAL_DEVICE_INFO device_info);
PUBFUNC XSTATUS DEVICEMAN_MS_STUB_SetExternalDeviceInfo (_in_ XDEVMAN_LOGICAL_DEVICE_INFO device_info);

/**************************************************************************/

#endif /* _DEVICEMAN_MS_STUBS_H_ */



