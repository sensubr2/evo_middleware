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

#ifndef USBCAMTASK_H
#define USBCAMTASK_H


#define USB_CAM_EV_OFFSET                       0xA4000000UL

#define USB_CAM_EV_NONE                              (USB_CAM_EV_OFFSET + 0x01)
#define USB_CAM_EV_SYNC_RETURN                (USB_CAM_EV_OFFSET + 0x02)
#define USB_CAM_EV_USB_CAM_OPEN              (USB_CAM_EV_OFFSET + 0x03)
#define USB_CAM_EV_START_LIVE                    (USB_CAM_EV_OFFSET + 0x04)
#define USB_CAM_EV_USB_CAM_STOP_LIVE      (USB_CAM_EV_OFFSET + 0x05)
#define USB_CAM_EV_USB_CAM_CLOSE             (USB_CAM_EV_OFFSET + 0x06)


typedef struct usb_cam_open
{
    XCONNECTION xconnection;
}USB_CAM_OPEN;

typedef struct
{
    STATUS status;
} USB_CAM_SYNC_RETURN;


typedef struct usb_cam_start_live
{
    XCONNECTION xconnection;
}USB_CAM_START_LIVE;

typedef struct usb_cam_close
{
    XCONNECTION xconnection;
}USB_CAM_CLOSE;


extern STATUS ActionStopLiveUsbCam(void *payload);
extern STATUS ActionStartLiveUsbCam(void *payload);
extern STATUS ActionOpenUsbCam(void *payload);
extern STATUS ActionCloseUsbCam(void *payload);

#endif /* USBCAMTASK_H */

