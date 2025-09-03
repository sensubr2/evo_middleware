/****************************************************************************
 *     Copyright (c) 2008, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: core_faked_usb.c $
 * $brcm_Revision: cnovak_97454_NDS_HDI4/1 $
 * $brcm_Date: 2/7/08 1:28p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/core_faked/core_faked_usb.c $
 * 
 * cnovak_97454_NDS_HDI4/1   2/7/08 1:28p cnovak
 * CSP153372: Initial Revision - USB driver.
 * 
 ***************************************************************************/

#include "type.h"
#include "hditype.h"
#include "hdiusb.h"

#include "bstd.h"
#include "bkni.h"
#include "bdbg.h"

BDBG_MODULE(core_usb);


/****************************************************************************
****************************************************************************/
HDI_STATUS 
CORESetUSBHostController(DEVICE_NO device_no, HDI_USBHC_TYPE hc_type, ULONG *reg_address_p)
{
	switch (hc_type) {
		case HDI_USBHC_OHCI:
			BDBG_WRN(("Registering OHCI Controller"));
			break;
		case HDI_USBHC_EHCI:
			BDBG_WRN(("Registering EHCI Controller"));
			break;
		case HDI_USBHC_UHCI:
			BDBG_WRN(("Registering UHCI Controller"));
			break;
		default:
			BDBG_WRN(("Registering UNK Controller"));
	}
	BDBG_WRN(("  DeviceNo: %d BaseAddr: %p", device_no, reg_address_p));

	return OK;
}



