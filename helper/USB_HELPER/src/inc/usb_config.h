#ifndef __USB_CONFIG__
#define __USB_CONFIG__

#include <linux/version.h>

#if defined (LINUX_VERSION_CODE) && defined (KERNEL_VERSION)
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,32)
    #define USB_TOPOLOGY_FROM_USBFS
#else
    #define USB_TOPOLOGY_FROM_SYSFS
#endif /* PLATFORM_KERNEL_VERSION_REVISION */
#else
#define USB_TOPOLOGY_FROM_USBFS
#define USB_TOPOLOGY_FROM_SYSFS
#endif /* LINUX_VERSION_CODE | KERNEL_VERSION */

#endif /* __USB_CONFIG__ */

