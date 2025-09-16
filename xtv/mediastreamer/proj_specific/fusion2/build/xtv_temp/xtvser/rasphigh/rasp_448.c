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
#include "rasp_mw.h"
#include "xt_t448.h"


/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * RaspMwInit -- 
 *
 * Doesn't perform anything at init time.
 *
 * OUTPUTS
 *		returns				X_OK if successful,
 *							
 *	
 ******************************************************************************/
XSTATUS RaspMwInit()
{
	MwRaspNotify(0, INIT_SUCCEED);

	return(X_OK);
}

/******************************************************************************
 *
 * RaspMwGetDeviceOwnership -- request ownership of a device.
 *
 * This function is called by the Rasp High level component at start time to
 * get ownership of the rasp device 
 *
 * INPUTS
 *		connectionHandle   the XCONNECTION of the record
 *		device             the device type (RASP)
 *      deviceId           the device ID of the requested device
 *
 * OUTPUTS
 *		returns				X_OK if successful,
 *							
 *	
 ******************************************************************************/

XSTATUS RaspMwGetDeviceOwnership (XCONNECTION			connectionHandle,
								  int                   device,
								  XULONG                deviceId)
{
	XDEVICE_REF       device_ref;
	XSTATUS           xStatus; 
	

	if(device != DEVICE_DEMUX_RASP)
	{
		MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwGetDeviceOwnership: unexpected device type: %d",
					device);

		MwRaspReqOwnership (connectionHandle, -1,-1);

	}
	else
	{		
		device_ref.device_type = XDEVICE_TYPE_RASP;
		device_ref.device_id = deviceId;

		if((xStatus = XMW_CONN_AllocateDevice(connectionHandle,&device_ref)) != X_OK )
		{
			MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwGetDeviceOwnership: XMW_CONN_AllocateDevice failed : status = %u",
					xStatus);

			MwRaspReqOwnership (connectionHandle, device, -1);
		}
		else
		{
			MwRaspPrint(RHI_DEBUG_MSG,connectionHandle,
				    "RaspMwGetDeviceOwnership: XMW_CONN_AllocateDevice succeeded !");

			MwRaspReqOwnership (connectionHandle, device, device_ref.device_id);
		}

	}

	return(X_OK);

}

/******************************************************************************
 *
 * RaspMwGetDeviceInfo -- request info about the specified device.
 *
 * This function is called by the Rasp High level component to
 * get information (device ID, device name) about a specified device. 
 *
 * INPUTS
 *		connectionHandle   the XCONNECTION of the record
 *		device             the device type (RASP)
 *      
 * OUTPUTS
 *		pdeviceId           the device ID of the requested device
 *		pdeviceName         the device name of the requested device
 *      returns				X_OK if successful,
 *							failure status if not
 *	
 ******************************************************************************/

XSTATUS RaspMwGetDeviceInfo      (XCONNECTION			connectionHandle,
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
		MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwGetDeviceInfo: unexpected device type: %d",
					device);

		return(X_ERROR);
	}

	

	if((xStatus = XMW_CONN_GetDeviceInfo(connectionHandle,&device_ref, &device_info)) != X_OK)
	{
		MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwGetDeviceInfo: XMW_CONN_GetDeviceInfo failed: status = %u",
					xStatus);
		return(X_ERROR);
	}
	else
	{
		*pdeviceId = device_info.device_id;

		strcpy(pdeviceName,device_info.device_name);
		
		MwRaspPrint(RHI_DEBUG_MSG,connectionHandle,
				    "RaspMwGetDeviceInfo: XMW_CONN_GetDeviceInfo succeeded !");
		
		return(X_OK);
	}

	
}

/******************************************************************************
 *
 * RaspMwReleaseDevice -- request ownership of a device.
 *
 * This function is called by the Rasp High level component at start time to
 * get ownership of the rasp device 
 *
 * INPUTS
 *		connectionHandle   the XCONNECTION of the record
 *		device             the device type (RASP)
 *      deviceId           the device ID of the requested device
 *
 * OUTPUTS
 *		returns				X_OK if successful,
 *							
 *	
 ******************************************************************************/

XSTATUS RaspMwReleaseDevice (XCONNECTION                 connectionHandle,
							 int                         device,
							 XULONG                      deviceId)
{
	XDEVICE_REF       device_ref;
	XSTATUS           xStatus; 
	

	if(device != DEVICE_DEMUX_RASP)
	{
		MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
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
			MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwReleaseDevice: XMW_CONN_ReleaseDevice failed : status = %u",
					xStatus);

			return(X_ERROR);
		}
		else
		{
			MwRaspPrint(RHI_DEBUG_MSG,connectionHandle,
				    "RaspMwReleaseDevice: XMW_CONN_ReleaseDevice succeeded !");

		}

	}

	return(X_OK);

}
