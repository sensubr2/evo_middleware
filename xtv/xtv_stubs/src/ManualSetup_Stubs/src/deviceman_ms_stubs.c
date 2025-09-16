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

*  Description         : Simulation of some deviceman's functions - based on the simulation developed in RCM for labrat-testing.
*                      : The simulation is based on setting values for the deviceman's vars, by the MY_deviceman_Set<> functions below,
*                      : and then getting them by the standard deviceman's APIs.
    
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h" 

/* project include files */
#include "deviceman_ms_stubs.h"
#include "x37_xdevman.h"
#include "x37_setup.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, STUB)


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static	XDEVMAN_LOGICAL_DEVICE_INFO	XdevStubDeviceInfo;
static	XDEVMAN_LOGICAL_DEVICE_INFO	XdevStubExtDeviceInfo;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS DEVICEMAN_MS_STUB_GetDeviceInfo (_out_ XDEVMAN_LOGICAL_DEVICE_INFO *p_device_info)
{
	*p_device_info = XdevStubDeviceInfo;
	return X_OK;
}

PUBFUNC XSTATUS DEVICEMAN_MS_STUB_GetExternalDeviceInfo (_out_ XDEVMAN_LOGICAL_DEVICE_INFO *p_device_info)
{
	*p_device_info = XdevStubExtDeviceInfo;
	return X_OK;
}


PUBFUNC XSTATUS DEVICEMAN_MS_STUB_SetDeviceInfo (_in_ XDEVMAN_LOGICAL_DEVICE_INFO device_info)
{
	XdevStubDeviceInfo = device_info;
	return X_OK;
}

PUBFUNC XSTATUS DEVICEMAN_MS_STUB_SetExternalDeviceInfo (_in_ XDEVMAN_LOGICAL_DEVICE_INFO device_info)
{
	XdevStubExtDeviceInfo = device_info;
	return X_OK;
}


