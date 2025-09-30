/**
*   @file hotplug_usb_priv.h
*
*   Defines the constants and structres used by both hotplug and usb helpers
*   
*/

#ifndef _HOTPLUG_USB_PRIV_H
#define _HOTPLUG_USB_PRIV_H

/*Returns the usb device name for a given operating system device name(ex, /dev/sda for storage device)*/
#define HOTPLUG_PRIV_GET_USB_DEVICE_NAME    (0x00000001)


extern int32_t hotplug_priv_get_device_info(const DeviceName * const device,  int request, void *data);
#endif
