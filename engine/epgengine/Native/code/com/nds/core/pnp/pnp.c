/*****************************************************************************
*  Copyright (c) 2006  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS IP Application Manager for IP components
*  Task/Module Name    :
*  File Name           :  pnp.c
*  Author              :  Rajesh Jain
*  Originated          :
*
*  Description         :	This module interacts with Core and gets the information related with
*					Plug and Play.
*
******************************************************************************
*
*
******************************************************************************/
#include <string.h>

#include "type.h"
#include "apitype.h"

#include "apievent.h"

/* XTV specific headers */
#include "xtv1_037.h"

#include "device.h"
#include "xtvtypes.h"
#include "apisvm.h"

#include "apisienq.h"

#include "memcfg.h"
#include "appbase.h"
#include "apidev.h"
#include "pnp.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "natdata.h"
#include "nds_comm.h"



PNP_DEVICE_INFO f_pnp_dev_info[MAX_NUMBER_OF_PNPDEVICES];


PnpHandler NotifyPnpHandler = NULL;


PNP_DEVICE_INFO* APIPnp_GetDeviceinfo(void)
{
	return f_pnp_dev_info;
}


STATUS ENGINE_GetDeviceInfo(UBYTE deviceNum, PNP_DEVICE_INFO *deviceInfo )
{
	UBYTE i = 0;
	STATUS xstatus = ERROR;
	USHORT num_of_dev = 0;



	xstatus = APIGetPnPDeviceInfo (f_pnp_dev_info,&num_of_dev);


	for(i = 0;i < MAX_NUMBER_OF_PNPDEVICES;i++ )
	{

		if(f_pnp_dev_info[i].device_no == deviceNum)
		{

			memcpy (&(deviceInfo->dev_info.usb_device_info.device_name), &(f_pnp_dev_info[i].dev_info.usb_device_info.device_name), MAX_LENGTH_USB_DEVICE_NAME);
			memcpy (&(deviceInfo->dev_info.usb_device_info.serialNumber), &(f_pnp_dev_info[i].dev_info.usb_device_info.serialNumber), MAX_LENGTH_USB_SERIAL_NUMBER);
			memcpy (&(deviceInfo->dev_info.usb_device_info.vendor_name), &(f_pnp_dev_info[i].dev_info.usb_device_info.vendor_name), MAX_LENGTH_USB_VENDOR_NAME);

			deviceInfo->dev_info.usb_device_info.productId = f_pnp_dev_info[i].dev_info.usb_device_info.productId;
			deviceInfo->dev_info.usb_device_info.protocol = f_pnp_dev_info[i].dev_info.usb_device_info.protocol;
			deviceInfo->dev_info.usb_device_info.subClass = f_pnp_dev_info[i].dev_info.usb_device_info.subClass;
			deviceInfo->dev_info.usb_device_info.vendorId = f_pnp_dev_info[i].dev_info.usb_device_info.vendorId;
			deviceInfo->dev_type = f_pnp_dev_info[i].dev_type;
			deviceInfo->sub_dev_type = f_pnp_dev_info[i].sub_dev_type;
			deviceInfo->device_no = f_pnp_dev_info[i].device_no;
			deviceInfo->dev_info.usb_device_info.deviceClass = f_pnp_dev_info[i].dev_info.usb_device_info.deviceClass;

			xstatus = OK;
			break;
		}
	}

	return xstatus;
}



void  APIRegisterPnpHandler ( PnpHandler handler)
    {
		NotifyPnpHandler = handler;

    }



STATUS Pnp_Handler(ULONG event,void *payload)
{
	STATUS status = OK;
	switch(event)
	{
		case EV_PNP_DEVICE_DETACH:
		case EV_PNP_DEVICE_ATTACH:
			Pnp_ParsePayload(( PL_PNP_DEVICE_STATUS* )payload);
			break;
	}
	return status;
}


STATUS Pnp_ParsePayload(PL_PNP_DEVICE_STATUS *pnp_payload)
{
	STATUS			retval = OK;
	UBYTE 			pnp_device_type = 0;
	UBYTE 			pnp_device_sub_type = 0;
	UBYTE 			pnp_device_action = 0;
	UBYTE			pnp_device_num = 0;
	if(pnp_payload != NULL)
	{

		pnp_device_type = pnp_payload->dev_type;
		pnp_device_sub_type = pnp_payload->sub_dev_type;
		pnp_device_action = pnp_payload->action;
		pnp_device_num   = pnp_payload->device_no;

		if (NotifyPnpHandler != NULL)
		{
			NotifyPnpHandler(pnp_device_action,pnp_device_num);
		}

	}
	else
	{
		retval = ERROR;
	}

	return retval;
}




STATUS APIPnp_DeviceInfo(PNP_DEVICE_INFO **pnp_dev_info,USHORT *num_of_dev)
{
	STATUS status = OK;

	status = APIGetPnPDeviceInfo (f_pnp_dev_info,num_of_dev);

	*pnp_dev_info = f_pnp_dev_info;

	return status;
}





