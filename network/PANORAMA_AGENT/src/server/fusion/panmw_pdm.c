/*
Copyright (c) NDS Limited 2013

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "pdm_devices.h"
#include "pan_common.h"
#include "pan_params.h"
#include "pan_enums.h"
#include "panmw.h"
#include "panmw_pdm.h"
#include "panorama_mwf_common.h"
#include "dcf.h"

typedef struct PAN_PDM_USB_DEVICES_TAG{
	PDM_DEVICES_USBInfo deviceUsbInfos[PDM_DEVICES_DEVMAXHANDLES];
	bool isUsb[PDM_DEVICES_DEVMAXHANDLES];
	uint32_t count;	
} PAN_PDM_USB_DEVICES_t;

static PAN_PDM_USB_DEVICES_t devices;
static bool devicesAcquired = false;

static SYSTEM_STATUS panGetUsbDevices(void);
static SYSTEM_STATUS panGetUsbDevice(uint32_t devIndex,PDM_DEVICES_USBInfo** devInfo);

SYSTEM_STATUS PANMW_PDM_Init(void)
{
	devicesAcquired = false;
	return PAN_STATUS_OK;
}

void PANMW_PDM_Term(void)
{
}

#define MAX_16BIT_HEX_VALUE_LEN sizeof("FFFF")
PANMW_STAT PANMW_PDM_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{		
	SYSTEM_STATUS sysStat = PAN_STATUS_OK;
	PAN_PARAM_VAL paramVal;
	char hexValue[MAX_16BIT_HEX_VALUE_LEN]; 
	PDM_DEVICES_USBInfo* devInfo = NULL;
	PANOS_DECLARE_FUNCTION("PANMW_PDM_GetParam");
	if (devicesAcquired == false)
	{
		sysStat = panGetUsbDevices();
		if (param != PAN_PARAM_E_USB_HOST_i_STATUS)
		{
			E(sysStat);
		}
		
	}
	if (param != PAN_PARAM_E_USB_HOST_i_STATUS)
	{
		sysStat = panGetUsbDevice(iVec[0] ,&devInfo);
		E(sysStat);
		E_AB_CND(devInfo!=NULL);
	}
	switch(param)
	{
	case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_CLASS:
		paramVal.string.buf = devInfo->uProduct;
		break;
	case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_CLASS:
		paramVal.string.buf = hexValue;
		snprintf(hexValue, sizeof(hexValue), "%02x", devInfo->usbClass);
		break;
	case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_PROTOCOL:
		paramVal.string.buf = hexValue;
		snprintf(hexValue, sizeof(hexValue), "%02x", devInfo->protocol);
		break;
	case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_SUBCLASS:
		paramVal.string.buf = hexValue;
		snprintf(hexValue, sizeof(hexValue), "%02x", devInfo->subClass);
		break;
	case PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER:
		paramVal.string.buf = devInfo->uManufacturer;
		break;
	case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID:
		paramVal.string.buf = hexValue;
		snprintf(hexValue, sizeof(hexValue), "%04x", devInfo->productId);
		break;
	case PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER:
		paramVal.string.buf = devInfo->serialNumber;
		break;
	case PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID:
		paramVal.string.buf = hexValue;
		snprintf(hexValue, sizeof(hexValue), "%04x", devInfo->vendorId);
		break;
	case PAN_PARAM_E_USB_HOST_i_STATUS:
		paramVal.panEnum = (devicesAcquired) ? PAN_ENUM_USB_HOST_i_STATUS_Active : PAN_ENUM_USB_HOST_i_STATUS_Error;
		break;
	default:
		sysStat=PAN_STATUS_FAILURE;
		E_AB(sysStat);
		break;
	}
E_EXIT:
	panParamGetParamSyncResponse(&sysStat, reqH, &paramVal, NULL);
	return sysStat;
}
PANMW_STAT PANMW_PDM_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
	SYSTEM_STATUS sysStat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PANMW_PDM_GetIndexRange");
	
	switch(param)
	{
	case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_CLASS:
	case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_CLASS:
	case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_PROTOCOL:
	case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_SUBCLASS:
	case PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER:
	case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID:
	case PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER:
	case PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID:
		if (dimension == 1)
		{
			sysStat = panGetUsbDevices();
			*pFirstIndex=1U;
			*pNumInstances=devices.count;
		}
		else
		{
			*pFirstIndex=1U;
			*pNumInstances=1U;			
		}
		break;
	case PAN_PARAM_E_USB_HOST_i_STATUS:
		*pFirstIndex=1U;
		*pNumInstances=1U;
		break;
	default:
		sysStat=PAN_STATUS_FAILURE;
		E_AB(sysStat);
		break;
	}
	PANOS_LOG_INFO("GIR param=%s, dim=%d, FirstIndex=%d, NumInstances=%d",DCF_GetParamName(param),dimension,*pFirstIndex,*pNumInstances);
E_EXIT:
	return sysStat;
}
static SYSTEM_STATUS panGetUsbDevice(uint32_t devIndex,PDM_DEVICES_USBInfo** devInfo)
{
	uint32_t i;
	uint32_t usbCount=0;
	SYSTEM_STATUS sysStat=PAN_STATUS_FAILURE;
	for (i=0;i<PDM_DEVICES_DEVMAXHANDLES;++i)
	{
		if(devices.isUsb[i])
		{
			++usbCount;
		}
		if(usbCount==devIndex) /* note: because PANMW_PDM_GetIndexRange's first index is 1U, iVec {1,0,0,0} is the first usbItem found.
							so, having "++usbCount" before "usbCount==devIndex" is ok */
		{
			*devInfo = &(devices.deviceUsbInfos[i]);
			sysStat = PAN_STATUS_OK;
			break;
		}
	}
	return sysStat;
}

static SYSTEM_STATUS panGetUsbDevices(void)
{
	PANOS_DECLARE_FUNCTION("panGetUsbDevices");
	SYSTEM_STATUS sysStat = PAN_STATUS_OK; /* For success/failure of getting devices */
	SYSTEM_STATUS sysStat2 = PAN_STATUS_OK; /* For success/failure of getting current device */
	uint32_t countAny = PDM_DEVICES_DEVMAXHANDLES, devI = 0U, devJ = 0U, countUSB=0U;
	bool alreadyFound = false;
	SYSTEMCOMMON_DEVICE_HANDLE devHandles[PDM_DEVICES_DEVMAXHANDLES];

	devicesAcquired = false;
	sysStat = PDM_DEVICES_GetList(&countAny, devHandles);
	E(sysStat);
	devicesAcquired = true;
	for (devI=0U;devI<countAny;++devI)
	{		
		devices.isUsb[devI] = false;
		sysStat2 = PDM_DEVICES_USBGetInfo(devHandles[devI], &(devices.deviceUsbInfos[devI]));
		if(SYSTEM_STATUS_IS_OK(sysStat2))
		{
			/**/
			/* check if already found is the list of usb devices. Will only take the first,
			as of WP1886, PDM will have some devices 3 times. */
			alreadyFound = false;
			for (devJ=0U; devJ<devI; ++devJ)
			{
				if(devices.deviceUsbInfos[devJ].productId == devices.deviceUsbInfos[devI].productId
					&& devices.deviceUsbInfos[devJ].vendorId == devices.deviceUsbInfos[devI].vendorId)
				{
					alreadyFound = true;
					PANOS_LOG_INFO("unify two devices, productId=%d, vendorId=%d, i=%d, j=%d",
						devices.deviceUsbInfos[devJ].productId, devices.deviceUsbInfos[devJ].vendorId, devI, devJ);
					break;
				}
			}				
		}
		if(!alreadyFound && SYSTEM_STATUS_IS_OK(sysStat2))
		{
			devices.isUsb[devI] = true;
			++countUSB;
		}
	}
	devices.count = countUSB;
E_EXIT:
	return sysStat;
}

