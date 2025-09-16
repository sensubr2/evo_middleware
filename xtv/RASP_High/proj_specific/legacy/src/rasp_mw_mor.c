/******************************************************************************
 *
 * rasp_mor.c -- Rasp High interface with the mdm device manager, for MOR project
 * 
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 
 ******************************************************************************/

#include <string.h>
#include <stdint.h>
#include <stdarg.h>

#include "rasp_mw.h"
#include "rasp_com_int.h"
#include "mdm_device.h"

/******************** TYPE DEFINITIONS ****************************************/

#define FILE_NAME				"rasp_mor.c"

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
XSTATUS RaspMwInit(void)
{
	MwRaspNotify(RASP_NULL_HANDLE, INIT_SUCCEED);

	return(X_OK);
}

/*===========================================================================*/
XSTATUS RaspMwGetDeviceOwnership (XCONNECTION			connectionHandle,
								  RASP_HIGH_CONTEXT	    raspHighConHandle,
								  int                   device,
								  XULONG                deviceId)
{
	if(device != DEVICE_DEMUX_RASP)
	{
		RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwGetDeviceOwnership: unexpected device type: %d",
					device);
		
		MwRaspReqOwnership (raspHighConHandle, -1,-1);

		return(X_ERROR);

	}

		RASP_MW_PRINT_0(RHI_DEBUG_MSG,raspHighConHandle,
				   "RaspMwGetDeviceOwnership: XMW_CONN_AllocateDevice succeeded !");

	MwRaspReqOwnership (raspHighConHandle, device, deviceId);


	return(X_OK);

}

/*===========================================================================*/
XSTATUS RaspMwGetDeviceInfo      (XCONNECTION			connectionHandle,
								  RASP_HIGH_CONTEXT     raspHighConHandle,
								  int                   device,
								  XULONG                *pdeviceId,
								  char                  *pdeviceName)
{
	MDM_DEVICE_TYPE	  device_type = MDM_DEVICE_UNKNOWN;
	uint32_t		  mdm_device_id = 0U;
	XSTATUS           xStatus; 


	if(device == DEVICE_DEMUX_RASP )
	{
		device_type = MDM_DEVICE_DEMUX_RASP;
	}

	else if(device == DEVICE_DEMUX_REMUX)
	{
		device_type = MDM_DEVICE_DEMUX_REMUX;

	}

	else
	{
		RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwGetDeviceInfo: unexpected device type: %d",
					device);

		return(X_ERROR);
	}

	

	if((xStatus = iMDM_DEVICE_ResolveID(connectionHandle,device_type, &mdm_device_id)) != X_OK)
	{
		RASP_MW_PRINT_1(RHI_EXTAFTER_MSG,raspHighConHandle,
				    "RaspMwGetDeviceInfo: iMDM_DEVICE_ResolveID failed: status = %u",
					xStatus);
		RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwGetDeviceInfo: iMDM_DEVICE_ResolveID failed: status = %u",
					xStatus);
		return(X_ERROR);
	}

	/* KTAL: the iMDM_DEVICE_ResolveID() returns id as uint8_t and rasp takes it as ulong */
	*pdeviceId = 0;
	*pdeviceId = (XULONG)mdm_device_id;

	if((xStatus = iMDM_DEVICE_ResolveName(connectionHandle,device_type, pdeviceName)) != X_OK)
	{
		RASP_MW_PRINT_1(RHI_EXTAFTER_MSG,raspHighConHandle,
				    "RaspMwGetDeviceInfo: iMDM_DEVICE_ResolveName failed: status = %u",
					xStatus);
		RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwGetDeviceInfo: iMDM_DEVICE_ResolveName failed: status = %u",
					xStatus);
		return(X_ERROR);
	}

	return(X_OK);

	
}

/*===========================================================================*/
XSTATUS RaspMwReleaseDevice (XCONNECTION                 connectionHandle,
							 RASP_HIGH_CONTEXT	         raspHighConHandle,
							 int                         device,
							 XULONG                      deviceId)
{

	if(device != DEVICE_DEMUX_RASP)
	{
		RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwReleaseDevice: unexpected device type: %d",
					device);

		return(X_ERROR);	
	}

		RASP_MW_PRINT_0(RHI_DEBUG_MSG,raspHighConHandle,
			    "RaspMwReleaseDevice: XMW_CONN_ReleaseDevice succeeded !");

	return(X_OK);

}
