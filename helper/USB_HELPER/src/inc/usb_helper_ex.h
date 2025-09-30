#ifndef _USB_HELPER_EX_H_
#define _USB_HELPER_EX_H_

#include<stdlib.h>
#ifdef USB_SUPPORTED
/* Fix the Compiler warning in libusb header files by undefining _GNU_SOURCE if defined */
#ifdef _GNU_SOURCE
#undef _GNU_SOURCE
#endif

#include "libusb/libusb.h"
#include "libusb/libusbi.h"
#endif


#ifdef __cplusplus
extern "C"
{
#endif


#include "nds/xusb.h"
#include "usb_config.h"
#include <assert.h>
#include <dirent.h>
#include<sys/types.h>
#include <sys/utsname.h>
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
extern void usbhelper_print_libusb_error_codes(int errorCode,char *functionName);
#else
#define USBH_INFO(fmt)
#define USBH_ERROR(fmt)
#define DEBUG_ASSERT()
#define usbhelper_print_libusb_error_codes(a,b) 
#endif
#define USBH_ENTER() USBH_INFO(("> enter"))
#define USBH_EXIT(retStat) USBH_INFO(("< exit. return value=%d", (retStat)))
#define USBH_EXIT_VOID() USBH_INFO(("< exit."))
/**
 * @brief Error Handling and goto macros
 */
#define E_GO do {goto E_EXIT;} while(0)
#define E_CND(cond) if ((cond)) {printf("USB_HELPER: error: %s(%d): " #cond "\n", __FUNCTION__, __LINE__);break;}
#define E_SET(cond, var, val) if ((cond)) {(var)=(val); printf("USB_HELPER: error: %s(%d): "#cond " setting " #var " to " #val"\n", __FUNCTION__, __LINE__);break;}

#define E_MSG_BREAK(msg) printf("USB_HELPER: error: %s(%d): " msg " errno = %s\n", __FUNCTION__, __LINE__,strerror(errno))
#define E_CND_BREAK(cond) if((cond)) { E_MSG_BREAK(#cond); break;}

/**
* @brief Max size of the USB device path.
*/
#define USBHELPER_MAX_PATH_SIZE 255


static inline void *usb_malloc(int size);
static inline void usb_free(void *ptr);
/**
*   @brief Wrapper function for malloc
*/
static inline void *usb_malloc(int size)
{
    return malloc(size);
}

/**
*   @brief Wrapper function for free
*/
static inline void usb_free(void *ptr)
{
    free(ptr);
}

#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
typedef struct USBIfaceInfoTag {
	uint8_t ifaceNum;
	uint8_t ifaceClass;
	uint8_t ifaceSubClass;
	uint8_t ifaceProtocol;
	DeviceName device;
}USBIfaceInfo;

typedef struct USBDevInfoTag {
	uint16_t vendorID;
	uint16_t productID;
	uint8_t devClass;
	uint8_t devSubClass;
	uint8_t devProtocol;
	char serialNumber[256];
	DeviceName device;
	uint32_t flags;
	uint32_t features;	
	uint8_t busSpeed;
	uint8_t numConfigs;
	uint8_t activeConfigNum;	
	uint8_t numIfaces;
	USBIfaceInfo *ifaceList;
}USBDevInfo;
#endif /* XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */

typedef struct USB_DEVICE_INFO_INT_TAG {
    XUSBExtraDeviceInfo extraDevInfo;
    libusb_device *libUsbDev;
#ifdef XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE
	USBDevInfo usbDevInfo;
#else
	XUSBDeviceInfo devInfo;
#endif /* XUSB_WP1886_MULTIPLE_INTF_SUPPORT_ENABLE */
} USB_DEVICE_INFO_INT;




/**
*   @brief topology tag ids
*
*   Each proc usb topology  tag is represented with a id, which is used as an index to get the value of the tag from the proc_usb_tag_names array
*/

enum proc_usb_device_tags
{
    USB_DEV_BUS_NO,         /**< index 0 for tag Bus*/
    USB_DEV_LEVEL_NO,       /**< index 1 for tag Level*/
    USB_DEV_PARENT_ID,      /**< index 2 for tag Prnt*/
    USB_DEV_PORT_NO,        /**< index 3 for tag Port*/
    USB_DEV_DEVICE_NO,      /**< index 4 for tag Device No*/

    /*!< Add new tags above this*/
    USB_DEV_MAX_TAGS        /**< maximum number of tags */
};

/**
    @brief structure which represents a topology tag in the devices file of the usbfs 
*/
typedef struct ProcUSBTagInfo
{
    int id;     /**< one of  proc_usb_device_tags enums*/
    char *tag;  /**< tag name, eg. "Bus=*/
}ProcUSBTagInfo;


#ifdef USB_HELPER_DEBUG
    extern int usb_validate_device_index(int index);
#endif
extern int usb_extract_device_topology(void);
extern int usbhelper_getDeviceIndexByDeviceName(const DeviceName * const device);
extern int usb_extract_device_topology_from_sysfs(void);

/**
*   @brief structure to store the data for usb modeswitch
*/
typedef struct
{
    uint16_t defaultVendorId;      /* default vendor id of the usb device */
    uint16_t defaultProductId;     /* default product id of the usb device */
    uint16_t targerVendorId;       /* target vendor id of the usb device */ 
    uint16_t targetProductId;      /* target product id of the usb device */ 
    char *messageContent;       /* message content for the mode switch */
}usbModeSwitchData;


/* function to check if the venndor id and product id are in switchable list or not */
extern int usb_is_device_switchable(uint16_t vendorId, uint16_t productId);

#ifdef SKIP_WIFIDIRECT_RCU_ENUMERATION
#ifdef SKIP_WIFI_ADAPTER_DEVICE_VENDOR_ID
#define WIFI_ADAPTER_VENDOR_ID SKIP_WIFI_ADAPTER_DEVICE_VENDOR_ID
#else
#error SKIP_WIFI_ADAPTER_DEVICE_VENDOR_ID is not defined in helpers_config.mk. Please define it.
#endif
#ifdef SKIP_WIFI_ADAPTER_DEVICE_PRODUCT_ID
#define WIFI_ADAPTER_PRODUCT_ID SKIP_WIFI_ADAPTER_DEVICE_PRODUCT_ID
#else
#error SKIP_WIFI_ADAPTER_DEVICE_PRODUCT_ID is not defined in helpers_config.mk. Please define it.
#endif
#define WIFI_DIRECT_RCU_VENDOR_ID (0x06E7U)
#define WIFI_DIRECT_RCU_PRODUCT_ID (0x8017U)
#endif


#ifdef __cplusplus
};
#endif
#endif
