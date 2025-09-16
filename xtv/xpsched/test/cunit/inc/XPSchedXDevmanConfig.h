#ifndef _xdevman_config_h_
#define _xdevman_config_h_

#include "xtvtypes.h"
#include "xdevman_tr_iface.h"

#define XDEVMAN_INTERNAL_DISK_LABEL "INTERNAL.DSK"

#define XDEVMAN_INTERNAL_DRIVE_LETTER "A:"


XDEVMAN_LOGICAL_DEVICE_HANDLE XPschedXDevman_AddDeviceConfig(XDEV_RES_INFO* pInfo);

void XPSchedXDevman_RemoveDeviceConfig(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice);

void XPSchedXDevman_SetDeviceConfig(XDEV_RES_INFO* pInfo);

XDEV_RES_INFO* XPSchedXDevman_GetDeviceConfig(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice);

void XPSchedXDevman_SetEventConfig(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
	XDEVMAN_STATE_TYPE eEventType, XUSHORT nValue);

void XPSchedXDevman_ClearTestConfig(void);

#endif //_xdevman_config_h_
