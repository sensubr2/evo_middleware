/******************************************************************************
 *
 * rasp_448.c -- Rasp High interface with Ucentric (XT-T448)
 * 
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 
 ******************************************************************************/

#include<string.h>
#include <stdarg.h>
#include "rasp_mw.h"
#include "rasp_com_int.h"
#include "xt_t448.h"

/******************** TYPE DEFINITIONS ****************************************/

#define FILE_NAME				"rasp_448.c"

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
	XDEVICE_REF       device_ref;
	XSTATUS           xStatus; 
	

	if(device != DEVICE_DEMUX_RASP)
	{
		RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwGetDeviceOwnership: unexpected device type: %d",
					device);
		
		MwRaspReqOwnership (raspHighConHandle, -1,-1);

	}
	else
	{		
		device_ref.device_type = XDEVICE_TYPE_RASP;
		device_ref.device_id = deviceId;

		if((xStatus = XMW_CONN_AllocateDevice(connectionHandle,&device_ref)) != X_OK )
		{
			RASP_MW_PRINT_1(RHI_EXTAFTER_MSG,raspHighConHandle,
				    "RaspMwGetDeviceOwnership: XMW_CONN_AllocateDevice failed : status = %u",
					xStatus);
			RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwGetDeviceOwnership: XMW_CONN_AllocateDevice failed : status = %u",
					xStatus);

			MwRaspReqOwnership (raspHighConHandle, device, -1);
		}
		else
		{
			RASP_MW_PRINT_0(RHI_DEBUG_MSG,raspHighConHandle,
				    "RaspMwGetDeviceOwnership: XMW_CONN_AllocateDevice succeeded !");

			MwRaspReqOwnership (raspHighConHandle, device, device_ref.device_id);
		}

	}

	return(X_OK);

}

/*===========================================================================*/
XSTATUS RaspMwGetDeviceInfo      (XCONNECTION			connectionHandle,
								  RASP_HIGH_CONTEXT     raspHighConHandle,
								  int                   device,
								  XULONG                *pdeviceId,
								  char                  *pdeviceName)
{
	XDEVICE_REF       device_ref;
	XDEVICE_INFO      device_info;

	XSTATUS           xStatus; 


	device_ref.device_id = XDEVICE_ID_ILLEGAL;
	device_ref.pid = XMW_PID_ILLEGAL;

	if(device == DEVICE_DEMUX_RASP )
	{
		device_ref.device_type = XDEVICE_TYPE_RASP;
	}

	else if(device == DEVICE_DEMUX_REMUX)
	{
		device_ref.device_type = XDEVICE_TYPE_REMUX;

	}

	else
	{
		RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwGetDeviceInfo: unexpected device type: %d",
					device);

		return(X_ERROR);
	}

	

	if((xStatus = XMW_CONN_GetDeviceInfo(connectionHandle,&device_ref, &device_info)) != X_OK)
	{
		RASP_MW_PRINT_1(RHI_EXTAFTER_MSG,raspHighConHandle,
				    "RaspMwGetDeviceInfo: XMW_CONN_GetDeviceInfo failed: status = %u",
					xStatus);
		RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwGetDeviceInfo: XMW_CONN_GetDeviceInfo failed: status = %u",
					xStatus);
		return(X_ERROR);
	}
	else
	{
		*pdeviceId = device_info.device_id;

		strcpy(pdeviceName,device_info.device_name);
		
		RASP_MW_PRINT_0(RHI_DEBUG_MSG,raspHighConHandle,
				    "RaspMwGetDeviceInfo: XMW_CONN_GetDeviceInfo succeeded !");
		
		return(X_OK);
	}

	
}

/*===========================================================================*/
XSTATUS RaspMwReleaseDevice (XCONNECTION                 connectionHandle,
							 RASP_HIGH_CONTEXT	         raspHighConHandle,
							 int                         device,
							 XULONG                      deviceId)
{
	XDEVICE_REF       device_ref;
	XSTATUS           xStatus; 
	

	if(device != DEVICE_DEMUX_RASP)
	{
		RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwReleaseDevice: unexpected device type: %d",
					device);

		return(X_ERROR);	
	}
	else
	{		
		device_ref.device_type = XDEVICE_TYPE_RASP;
		device_ref.device_id = deviceId;

		if((xStatus = XMW_CONN_ReleaseDevice(connectionHandle,&device_ref)) != X_OK )
		{
			RASP_MW_PRINT_1(RHI_EXTAFTER_MSG,raspHighConHandle,
				    "RaspMwReleaseDevice: XMW_CONN_ReleaseDevice failed : status = %u",
					xStatus);
			RASP_MW_PRINT_1(RHI_ERROR_MSG,raspHighConHandle,
				    "RaspMwReleaseDevice: XMW_CONN_ReleaseDevice failed : status = %u",
					xStatus);

			return(X_ERROR);
		}
		else
		{
			RASP_MW_PRINT_0(RHI_DEBUG_MSG,raspHighConHandle,
				    "RaspMwReleaseDevice: XMW_CONN_ReleaseDevice succeeded !");

		}

	}

	return(X_OK);

}
