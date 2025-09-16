/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xporting.h"
#include "xt_t048.h"
#include "x37_xdevman.h"

/* project include files */
#include "XDevmanConmgrTestCfg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef XDEVMAN_CONNECTION_MANAGER_ON

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XBOOL bMessageStored = XFALSE;

XCONMGR_MESSAGE StoredMessage;

XCONMGR_EXTRAINFO ExtraInfo;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void CONMGR_FillMessage(XCONMGR_MESSAGE *msg);

PRVFUNC void CONMGR_FillExtraInfo(XCONMGR_EXTRAINFO* pExtraInfo, 
	XCONMGR_EXTRAINFO** ppStoredInfo);

PRVFUNC void XDEVMAN_CONMGR_TEST_ConnectUsbFlash();

PRVFUNC void XDEVMAN_CONMGR_TEST_DisconnectUsbFlash();

PRVFUNC void XDEVMAN_CONMGR_TEST_DetectInternalFlash();

PRVFUNC void XDEVMAN_CONMGR_TEST_DisconnectInternalFlash();

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XMW_CONMGR_Init()
{
	memset(StoredMessage.sysfs_dev, 0, XCONMGR_MAX_PATH);
	memset(StoredMessage.device_name, 0, XCONMGR_MAX_PATH);
	memset(StoredMessage.usb_port, 0, XCONMGR_MAX_USB_STR);

	memset(ExtraInfo.info.usb_dev.productName, 0, XDEV_MAX_PRODUCT_NAME_LENGTH);
	memset(ExtraInfo.info.usb_dev.manufacturer, 0, XDEV_MAX_MANUFACTURER_LENGTH);
	memset(ExtraInfo.info.usb_dev.serialNumber, 0, XDEV_MAX_SERIAL_NUMBER_LENGTH);

	bMessageStored = XFALSE;
	return X_OK;
}

/*===========================================================================*/
PUBFUNC void XMW_CONMGR_Close(void)
{
}

/*===========================================================================*/
PUBFUNC void XMW_CONMGR_FreeEvent (XCONMGR_MESSAGE *msg)
{
	if(msg == &StoredMessage)
	{
		StoredMessage.extra_info = XNULL;
		bMessageStored = XFALSE;
	}
	else
	{
		while(1)
		{
			printf("Unexpected message!!! \n");
		}
	}
}

/*===========================================================================*/
PUBFUNC void XDEVMAN_CONMGR_TEST_SetConfig(XDEVMAN_CONMGR_TEST eTestCfg)
{
	switch (eTestCfg)
	{
		case E_XDEVMAN_CONMGR_TEST_CONNECT_USB_FLASH:
			XDEVMAN_CONMGR_TEST_ConnectUsbFlash();
			break;
		case E_XDEVMAN_CONMGR_TEST_DISCONNECT_USB_FLASH:
			XDEVMAN_CONMGR_TEST_DisconnectUsbFlash();
			break;
		case E_XDEVMAN_CONMGR_TEST_DETECT_INTERNAL_FLASH:
			XDEVMAN_CONMGR_TEST_DetectInternalFlash();
			break;
		case E_XDEVMAN_CONMGR_TEST_DISCONNECT_INTERNAL_FLASH:
			XDEVMAN_CONMGR_TEST_DisconnectInternalFlash();
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CONMGR_FillMessage(XCONMGR_MESSAGE *msg)
{
	while(bMessageStored==XTRUE)
	{
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/10);
	}

	strcpy(StoredMessage.sysfs_dev, msg->sysfs_dev);
	strcpy(StoredMessage.device_name, msg->device_name);
	strcpy(StoredMessage.usb_port, msg->usb_port);
	StoredMessage.dev_desc = msg->dev_desc;
	StoredMessage.event = msg->event;
	StoredMessage.sect_size = msg->sect_size;
	StoredMessage.num_sect_hi = msg->num_sect_hi;
	StoredMessage.num_sect_lo = msg->num_sect_lo;
	StoredMessage.extra_len = msg->extra_len;
	if(msg->extra_len > 0)
	{
		CONMGR_FillExtraInfo(msg->extra_info, &(StoredMessage.extra_info));
	}
	else
	{
		StoredMessage.extra_info = 0;
	}

	bMessageStored = XTRUE;

	X48_CONMGR_NotifyEvent(&StoredMessage);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CONMGR_FillExtraInfo(XCONMGR_EXTRAINFO* pExtraInfo, 
								  XCONMGR_EXTRAINFO** ppStoredInfo)
{
	switch(pExtraInfo->type)
	{
	case XCONMGR_EXINFO_USB_DEV:
		ExtraInfo.info.usb_dev.vendorId = pExtraInfo->info.usb_dev.vendorId;
		ExtraInfo.info.usb_dev.productId = pExtraInfo->info.usb_dev.productId;
		strncpy(ExtraInfo.info.usb_dev.productName, pExtraInfo->info.usb_dev.productName, XDEV_MAX_PRODUCT_NAME_LENGTH);
		strncpy(ExtraInfo.info.usb_dev.manufacturer, pExtraInfo->info.usb_dev.manufacturer, XDEV_MAX_MANUFACTURER_LENGTH);
		strncpy(ExtraInfo.info.usb_dev.serialNumber, pExtraInfo->info.usb_dev.serialNumber, XDEV_MAX_SERIAL_NUMBER_LENGTH);
		*ppStoredInfo = &ExtraInfo;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDEVMAN_CONMGR_TEST_ConnectUsbFlash()
{
	XCONMGR_MESSAGE message;
	static XCONMGR_EXTRAINFO info;
	
	message.event = XCONMGR_DEV_ADD;
	strcpy(message.sysfs_dev,"block/sda");
	strcpy(message.device_name, "/dev/sda");
	strcpy(message.usb_port, "3-2.1");
    message.dev_desc = XCONMGR_DEV_MEDIA_FLASH | XCONMGR_DEV_LINK_USB;
	message.sect_size = 512;
	message.num_sect_hi = 0;
    message.num_sect_lo = 1000000;
    message.extra_len = sizeof(XCONMGR_EXTRAINFO);
	info.info.usb_dev.vendorId = 12345;
	info.info.usb_dev.productId = 67890;
	strcpy(info.info.usb_dev.productName, "USB Flash disk bla-bla-bla 183");
	strcpy(info.info.usb_dev.manufacturer, "Seagate Inc.");
    strcpy(info.info.usb_dev.serialNumber, "AB-123891-DGA");
    message.extra_info = &info;

	CONMGR_FillMessage(&message);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDEVMAN_CONMGR_TEST_DisconnectUsbFlash()
{
	XCONMGR_MESSAGE message;
	static XCONMGR_EXTRAINFO info;
	
	message.event = XCONMGR_DEV_REMOVE;
	strcpy(message.sysfs_dev,"block/sda");
	strcpy(message.device_name, "/dev/sda");
	strcpy(message.usb_port, "3-2.1");
    message.dev_desc = 0;
	message.sect_size = 0;
	message.num_sect_hi = 0;
    message.num_sect_lo = 0;
    message.extra_len = 0;
    message.extra_info = 0;

	CONMGR_FillMessage(&message);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDEVMAN_CONMGR_TEST_DetectInternalFlash()
{
	XCONMGR_MESSAGE message;
	
	message.event = XCONMGR_DEV_ADD;
	strcpy(message.sysfs_dev,"block/hda");
	strcpy(message.device_name, "/dev/hda2");
	strcpy(message.usb_port, "1-1.1");
    message.dev_desc = XCONMGR_DEV_MEDIA_FLASH | XCONMGR_DEV_INTERNAL;
	message.sect_size = 512;
	message.num_sect_hi = 0;
    message.num_sect_lo = 100000;
    message.extra_len = 0;
    message.extra_info = XNULL;

	CONMGR_FillMessage(&message);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDEVMAN_CONMGR_TEST_DisconnectInternalFlash()
{
	XCONMGR_MESSAGE message;
	static XCONMGR_EXTRAINFO info;
	
	message.event = XCONMGR_DEV_REMOVE;
	strcpy(message.sysfs_dev,"block/hda");
	strcpy(message.device_name, "/dev/hda2");
	strcpy(message.usb_port, "1-1.1");
    message.dev_desc = 0;
	message.sect_size = 0;
	message.num_sect_hi = 0;
    message.num_sect_lo = 0;
    message.extra_len = 0;
    message.extra_info = 0;

	CONMGR_FillMessage(&message);
}

#else
PUBFUNC void XDEVMAN_CONMGR_TEST_SetConfig(XDEVMAN_CONMGR_TEST eTestCfg)
{
}

#endif

