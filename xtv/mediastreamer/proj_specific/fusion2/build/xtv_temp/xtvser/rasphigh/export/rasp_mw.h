/*******************************************************************************
 *
 * rasp_mw.h -- RASP High Level Component porting include file
 *
 * This file contains APIs from the RASP High Level component to the middleware.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					
 *
 ******************************************************************************/


#include "rasp_hil.h"

/******************** TYPE DEFINITIONS ****************************************/

#define DEVICE_DEMUX_REMUX              0
#define DEVICE_DEMUX_RASP               1

typedef enum
{
	INIT_FAILED,
	INIT_SUCCEED
}MW_NOTIFY_MSG;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/******************************************************************************
 From the porting layer to Rasp High 
*******************************************************************************/

/*
	The MwRaspReqOwnership returns -1 in case of failure, otherwise it returns the device ID 
	which has been allocated.
*/
XSTATUS MwRaspReqOwnership (XCONNECTION			connectionHandle,
							int                 device,
						    XULONG              allocatedDeviceId);


XSTATUS MwRaspPrint(RHI_NOTIFY_ID               notifyId,
					XCONNECTION                 connectionHandle,
					const char			        *formatString, ...);

XSTATUS MwRaspNotify(XCONNECTION			connectionHandle,
					 MW_NOTIFY_MSG			msg);


/*******************************************************************************
 From Rasp High to the porting layer
********************************************************************************/

XSTATUS RaspMwInit();

XSTATUS RaspMwGetDeviceOwnership (XCONNECTION			connectionHandle,
								  int                   device,
								  XULONG                deviceId);

XSTATUS RaspMwGetDeviceInfo      (XCONNECTION			connectionHandle,
								  int                   device,
								  XULONG                *pdeviceId,
								  char                  *pdeviceName);

XSTATUS RaspMwReleaseDevice (XCONNECTION                 connectionHandle,
							 int                         device,
							 XULONG                      deviceId);

