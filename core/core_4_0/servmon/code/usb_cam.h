/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  core_4_0
*  Task/Module Name :  Service Monitor (Core) (Servmon)
*  File Name              :  usb_cam.h
*  Author                   :  Ramesh Babu H
*  Originated              :  16-02-23
*
*  Description         :  This file contain the prototypes of public functions
*                              in module usbcam.c (usbcam consumer handling code).
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   rababu2  $$Date:   Feb 16 2023 12:40:10  $
******************************************************************************/

#ifndef USB_CAM_H
#define USB_CAM_H


void InitUsbCamPmtStructures(void);
void UsbCamHandleXconnError(XC_CONSUMER *pcons, HDISHIM_FILE_STATUS error);
STATUS UsbCamHandleOpenandSelectStream (XC_CONSUMER *pcons);
STATUS UsbCamHandleStopLiveandClose (XC_CONSUMER *pcons);
STATUS UsbCamHandleEnd (XC_CONSUMER *pcons);

STATUS UsbCamHandleNotifyNewPmt(XC_CONSUMER *pcons);
STATUS UsbCamHandleStartLiveConnection (XC_CONSUMER * pcons, USHORT elementary_pid);
STATUS UsbCamHandleStopConnection (XC_CONSUMER * pcons, USHORT elementary_pid);
STATUS ActionStopLiveUsbCam(void *payload);
STATUS ActionStartLiveUsbCam(void *payload);
STATUS ActionOpenUsbCam(void *payload);
STATUS ActionCloseUsbCam(void *payload);

#endif /* USB_CAM_H */

