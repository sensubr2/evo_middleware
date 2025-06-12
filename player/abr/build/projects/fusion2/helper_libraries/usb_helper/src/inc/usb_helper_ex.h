#ifndef _USB_HELPER_EX_H_
#define _USB_HELPER_EX_H_


#ifdef FUSION_HOTPLUG_SUPPORTED
#include "libusb/libusb.h"
#include "libusb/libusbi.h"
#endif


#ifdef __cplusplus
extern "C"
{
#endif


#include "nds/xusb.h"
#include <assert.h>

/**
 * @brief Debug logging macros.
 */
#ifdef USB_HELPER_DEBUG
#define USBH_INFO(fmt) \
    do { \
        printf("USB_HELPER: info: %s(%d): ", __FUNCTION__, __LINE__); \
        printf fmt; \
        printf ("\n"); \
    } while(0)

#define USBH_ERROR(fmt) \
    do { \
        printf("USB_HELPER: error: %s(%d): errno = %d:[%s]\n", __FUNCTION__, __LINE__,errno,strerror(errno)); \
        printf fmt; \
        printf ("\n"); \
    } while(0)

#define DEBUG_ASSERT() assert(0);
#else
#define USBH_INFO(fmt)
#define USBH_ERROR(fmt)
#define DEBUG_ASSERT()
#endif
#define USBH_ENTER(a) USBH_INFO(("> enter"))
#define USBH_EXIT(retStat) USBH_INFO(("< exit. return value=%d", retStat))

/**
 * @brief Error Handling and goto macros
 */
#define E_GO do {goto E_EXIT;} while(0)
#define E_MSG(msg) do {printf("USB_HELPER: error: %s(%d): " msg "\n", __FUNCTION__, __LINE__); E_GO;} while(0)
#define E_CND(cond) do {if ((cond)) E_MSG(#cond);} while(0)
#define E_SET(cond, var, val) do {if ((cond)) {(var)=(val); E_MSG(#cond " setting " #var " to " #val);}} while(0)

#define E_MSG_BREAK(msg) printf("USB_HELPER: error: %s(%d): " msg " errno = %s\n", __FUNCTION__, __LINE__,strerror(errno))
#define E_CND_BREAK(cond) if((cond)) { E_MSG_BREAK(#cond); break;}

/**
 * @brief Macros for strncpy and strncat.
 */
#define usbhelperstrcpy(to, from)   strncpy(to, from, sizeof(to)-1)
#define usbhelperstrcat(to, from)    strncat(to, from, sizeof(to) - strlen(to)-1)









/**
 * 	@brief Internal variable used by USB_Helper
 */
typedef struct USB_DEVICE_INFO_INT_TAG {
    XUSBDeviceInfo devInfo;
	XUSBExtraDeviceInfo extraDevInfo;
    libusb_device *libUsbDev;
} USB_DEVICE_INFO_INT;




/**
*	@brief topology tag ids
*
*	Each proc usb topology  tag is represented with a id, which is used as an index to get the value of the tag from the proc_usb_tag_names array
*/

enum proc_usb_device_tags
{
	USB_DEV_BUS_NO,			/**< index 0 for tag Bus*/
	USB_DEV_LEVEL_NO,		/**< index 1 for tag Level*/
	USB_DEV_PARENT_ID,		/**< index 2 for tag Prnt*/
	USB_DEV_PORT_NO,		/**< index 3 for tag Port*/
	USB_DEV_DEVICE_NO,		/**< index 4 for tag Device No*/

	/*!< Add new tags above this*/
	USB_DEV_MAX_TAGS		/**< maximum number of tags */
};

/**
	@brief structure which represents a topology tag in the devices file of the usbfs 
*/
typedef struct ProcUSBTagInfo
{
	int id;  	/**< one of  proc_usb_device_tags enums*/
	char *tag;  /**< tag name, eg. "Bus=*/
}ProcUSBTagInfo;




#ifdef USB_HELPER_DEBUG
	extern int usb_validate_device_index(int index);
#endif
extern int usb_extract_device_topology(void);
extern int usbhelper_getDeviceIndexByDeviceName(const DeviceName * const device);
#ifdef __cplusplus
};
#endif
#endif
