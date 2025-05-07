/*******************************************************************************
* Copyright (C), 2003-2013, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_ts_over_usb.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2013-11-23
* Description:  SM1670 USB module driver for USB CAM/USB Dongle APIs header file.
* History:
*               Jollen Wang   2013-11-23  v1.0 created
*******************************************************************************/

#ifndef __SM_TS_OVER_USB_H
#define __SM_TS_OVER_USB_H

#include "sm_common.h"

#ifdef  __cplusplus
extern "C" {
#endif

enum applyScene {
    APPLY_SCENE_USBCAM,
    APPLY_SCENE_USBDONGLE,
};

enum tsBufOpt {
    TSI_BUF,
    TSO_BUF,
};

unsigned long SM_TSOverUSBBufNodeCntSet(enum tsBufOpt i_bufOpt, unsigned long i_count);
unsigned long SM_TSOverUSBInit(enum applyScene i_scene);
unsigned long SM_TSOverUSBInputSwitch(enum ioSwitch i_swh);
unsigned long SM_TSOverUSBOutputSwitch(enum ioSwitch i_swh);

#ifdef  __cplusplus
}
#endif

#endif // __SM_TS_OVER_USB_H

