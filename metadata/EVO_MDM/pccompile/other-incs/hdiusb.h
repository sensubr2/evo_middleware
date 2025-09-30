/*****************************************************************************
*  Copyright (c) 2006  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IBC-DEMO-KAON-EMMA2+S
*  Task/Module Name    : HDI/CORE
*  File Name           : hdiusb.h
*  Author              : Young-Kug Lee
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   jhoonshin  $$Date:   Dec 23 2008 10:45:04  $
*
******************************************************************************/

#ifndef _HDIUSB_H
#define _HDIUSB_H

/* typedef void (*HDI_USB_FP)(void ); */
typedef void (*HDI_USB_FP)(DEVICE_NO device_no);

typedef enum {
	HDI_USBHC_OHCI = 0,
	HDI_USBHC_EHCI = 1,
	HDI_USBHC_UHCI = 2
} HDI_USBHC_TYPE;

extern HDI_STATUS CORESetUSBHostController(DEVICE_NO device_no,
										   HDI_USBHC_TYPE hc_type,
										   ULONG *reg_address_p);

extern HDI_STATUS HDIInitUSBHostController(DEVICE_NO device_no,
										   HDI_USB_FP function_p);

#endif /* #ifndef _HDIUSB_H */

