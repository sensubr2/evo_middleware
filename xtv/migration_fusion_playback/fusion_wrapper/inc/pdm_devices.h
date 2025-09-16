/*
Copyright (c) NDS Limited 2005-2008

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/



#ifndef PDM_DEVICES_H
#define PDM_DEVICES_H

#include "common.h"
#include <unistd.h>
#include <stdbool.h>

#include "system_common.h"
#include "pdm_common.h"

/** @defgroup PDM_DEVICES PDM_DEVICES : PDM Devices
 *
 * @{
 */

/** @brief PDM DEVICES string size which is depends on storage helper and usb helper */
#define PDM_DEV_MAXSNOSTRING            (256U)
#define PDM_DEV_MAXPRODSTRING           (256U)
#define PDM_DEV_MAXMANUSTRING           (256U)
#define PDM_DEV_MAXMODSTRING            (44U)
#define PDM_DEV_MAXHDDSNOSTRING         (24U)
#define PDM_DEV_MAXWWNSTRING            (8U)

/** @brief PDM DEVICES Interface status type
  */
typedef uint32_t PDM_DEVICES_STATUS;

/** @brief PDM DEVICES Interface status types */
#define PDM_DEVICES_STATUS_OK                       (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_DEVICES_ID,      SEVERITY_NONE,   0)) /*!< @brief Success status for PDM Notify */
#define PDM_DEVICES_STATUS_FAILURE                  (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_DEVICES_ID,      SEVERITY_SEVERE, 1)) /*!< @brief General failure status for PDM Notify */
#define PDM_DEVICES_STATUS_DEVICE_LIST_CHANGED      (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_DEVICES_ID,      SEVERITY_SEVERE, 2)) /*!< @brief An attempt has been made to add a filter that is not support by this bus type */
#define PDM_DEVICES_STATUS_UNSUPPORTED              (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_DEVICES_ID,      SEVERITY_SEVERE, 3)) /*!< @brief The client library has failed to communicate with the PDM component */
#define PDM_DEVICES_STATUS_REMOVED                  (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_DEVICES_ID,      SEVERITY_SEVERE, 4)) /*!< @brief The device has been removed and the requested information can no longer be extracted*/
#define PDM_DEVICES_STATUS_ACCESS_NOT_ALLOWED       (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_DEVICES_ID,      SEVERITY_SEVERE, 5)) /*!< @brief The client has attempted to retrieve some information (such as the device path) that will facilitate access to a disallowed device */
#define PDM_DEVICES_STATUS_NOT_FOUND                (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_DEVICES_ID,      SEVERITY_SEVERE, 6)) /*!< @brief The client provided unknown handle */


/** @brief handle for a notification listener */
typedef uint32_t PDM_DEVICES_NotificationHandle;

#define PDM_DEVICES_NOTIFICATION_HANDLE_INVALID (0xFFFFFFFFU)

/**  @brief An enumeration describing Supported Sector Size */
typedef enum PDM_DEVICES_SectorSizeTag
{
    PDM_DEVICES_SectorSizeUNDEF=0,
    PDM_DEVICES_SectorSize512,
    PDM_DEVICES_SectorSize4K,
    PDM_DEVICES_SectorSizeLastValue
} PDM_DEVICES_SectorSize;

/**  @brief An enumeration describing events of device */
typedef enum PDM_DEVICES_EventTag
{
    PDM_DEVICES_EventUNDEF=0,
    PDM_DEVICES_EventConnected, /* @brief device connected */
    PDM_DEVICES_EventDisconnected, /* @brief device disconnected */
    PDM_DEVICES_EventLastValue
} PDM_DEVICES_Event;

/**  @brief An enumeration describing device types. */
typedef enum PDM_DEVICES_DeviceTypeTag
{
    PDM_DEVICES_DeviceTypeUNDEF=0,
    PDM_DEVICES_DeviceTypeUnsupported,
    PDM_DEVICES_DeviceTypeUSBStorage,
    PDM_DEVICES_DeviceTypeESATA,
    PDM_DEVICES_DeviceTypeSATA,
    PDM_DEVICES_DeviceTypeNVRAM,
    PDM_DEVICES_DeviceTypeFLASH,
    PDM_DEVICES_DeviceTypeUSB_HID,
    PDM_DEVICES_DeviceTypeUSBSerial,
    PDM_DEVICES_DeviceTypeUSBTuner,
    PDM_DEVICES_DeviceTypeUSBWifi,
    PDM_DEVICES_DeviceTypeRCUHID,
    PDM_DEVICES_DeviceTypeBT,                    /* Bluetooth adaptor detected */
    PDM_DEVICES_DeviceTypeLastValue
} PDM_DEVICES_DeviceType;

/**  @brief Structure containing USB device info. */
typedef struct PDM_DEVICES_USBInfoTag
{
    uint16_t vendorId;  /* @brief vendor ID */
    uint16_t productId; /* @brief product ID */
    uint8_t usbClass; /* @brief class ID */
    uint8_t subClass; /* @brief sub class ID */
    uint8_t protocol; /* @brief protocol */
    char serialNumber[PDM_DEV_MAXSNOSTRING]; /* @brief serial number string */
    char uManufacturer[PDM_DEV_MAXMANUSTRING]; /* @brief manufacturer string */
    char uProduct[PDM_DEV_MAXPRODSTRING]; /* @brief product string */
} PDM_DEVICES_USBInfo;

/**  @brief Structure containing device info. */
typedef struct PDM_DEVICES_DeviceInfoTag
{
    SYSTEMCOMMON_DEVICE_HANDLE deviceHandle; /* @brief handle of device. */
    PDM_DEVICES_DeviceType deviceType; /* @brief type of device. */
    char deviceName[NDS_MAX_DEV_LENGTH]; /* @brief name of device. */
    bool isSupported; /* @brief Whether device is supported or not. */
    bool isConnected; /* @brief Device is currently connected or has been physically removed */
    PDM_DEVICES_Event lastEvent;
} PDM_DEVICES_DeviceInfo;

/**  @brief Structure describing device wide events. */
typedef struct PDM_DEVICES_NotificationEventTag
{
    SYSTEMCOMMON_DEVICE_HANDLE deviceHandle; /* @brief handle of device. */
    PDM_DEVICES_DeviceType deviceType; /* @brief type of device. */
    char deviceName[NDS_MAX_DEV_LENGTH]; /* @brief name of device. */
    bool isSupported; /* @brief Whether device is supported or not. */
    PDM_DEVICES_Event event; /* @brief event on device. */
} PDM_DEVICES_NotificationEvent;

/** @brief The prototype of a callback function to be passed by the client by PDM_DEVICES_RegisterConnectionListener().
*  @param[in] handle The handle provided by PDM_DEVICES_RegisterConnectionListener().
*  @param[in] event The event
*
*  The callback shall be called when a device is connected or disconnected.
*/
typedef void (*PDM_DEVICES_EventListener)(PDM_DEVICES_NotificationHandle handle, const PDM_DEVICES_NotificationEvent *event);

/** @brief Initializes the interface PDM_DEVICES
*  @retval #PDM_DEVICES_STATUS_OK
*  @retval #PDM_DEVICES_STATUS_FAILURE
*/
SYSTEM_STATUS PDM_DEVICES_Init(void);

/** @brief Terminates the interface PDM_DEVICES
*  @retval #PDM_DEVICES_STATUS_OK
*  @retval #PDM_DEVICES_STATUS_FAILURE
*  @pre PDM_DEVICES Interface must be initialized
*/

SYSTEM_STATUS PDM_DEVICES_Term(void);

/** @brief Returns information about a device
* @param[in] devHandle Device handle
* @param[out] info The device info
* @retval #PDM_DEVICES_STATUS_OK
* @retval #PDM_DEVICES_STATUS_OK
* @retval #PDM_DEVICES_STATUS_NOT_FOUND - No device match to given handle
*/
SYSTEM_STATUS PDM_DEVICES_GetInfo(SYSTEMCOMMON_DEVICE_HANDLE devHandle, PDM_DEVICES_DeviceInfo *info);

/**  @brief Maximum number of device handles returned by #PDM_DEVICES_GetList. */
#define PDM_DEVICES_DEVMAXHANDLES (16U)

/** @brief Get a list of currently connected storage devices.
 *
 *  A maximum of #PDM_DEVICES_DEVMAXHANDLES handles are returned. The array pointed to by
 *  the input parameter devices should be this big.
 *
 *  @param[out] devicesSize number of handles returned.
 *  @param[out] devices Array of SYSTEMCOMMON_DEVICE_HANDLE types.
 *
 *  @retval #PDM_FS_STATUS_OK
 *  @retval #PDM_FS_STATUS_NOT_INITIALISED
 *  @retval #PDM_FS_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised. Device handle must be valid.
 */
SYSTEM_STATUS PDM_DEVICES_GetList(uint32_t *devHandleSize, SYSTEMCOMMON_DEVICE_HANDLE *devHandles);

/** @brief Registers a device connection listener.
*  @param[in] listener The client method called on notification of device connection and disconnection.
*  @param[out] handle The notification handle that identifies the notification.
*  @retval #PDM_DEVICES_STATUS_OK
*  @retval #PDM_DEVICES_STATUS_FAILURE
*  @pre PDM_DEVICES Interface must be initialized.
*  Note that a client will receive a PDM_DEVICES_EventConnected event for each currently connected device,
*  when this function is called.
*/
SYSTEM_STATUS PDM_DEVICES_RegisterListener(PDM_DEVICES_EventListener listener, PDM_DEVICES_NotificationHandle *handle);

/** @brief Removes a device connection listener.
*  @param[in] handle The handle to a previously registered listener.
*  @retval #PDM_DEVICES_STATUS_OK
*  @retval #PDM_DEVICES_STATUS_NOT_FOUND
*  @retval #PDM_DEVICES_STATUS_FAILURE
*  @pre A listener function must previously have been registered.
*/
SYSTEM_STATUS PDM_DEVICES_UnregisterListener(PDM_DEVICES_NotificationHandle handle);

/** @brief Returns the device type
* @param[in] devHandle Device handle
* @param[out] type The type of the device
* @retval #PDM_DEVICES_STATUS_OK
* @retval #PDM_DEVICES_STATUS_OK
* @retval #PDM_DEVICES_STATUS_NOT_FOUND - No device match to given handle
*/
SYSTEM_STATUS PDM_DEVICES_GetType(SYSTEMCOMMON_DEVICE_HANDLE devHandle, PDM_DEVICES_DeviceType *type);

/** @brief Returns the device name
*    @param[in] devHandle Device handle
*    @param[out] name The name of the device. Size of given buffer is expected to be at least
*        #NDS_MAX_DEV_LENGTH long. The returned result is null terminated.
*    @retval #PDM_DEVICES_STATUS_OK
*    @retval #PDM_DEVICES_STATUS_NOT_FOUND - No device match to given handle
*/
SYSTEM_STATUS PDM_DEVICES_GetName(SYSTEMCOMMON_DEVICE_HANDLE devHandle, char *name);

/** @brief Get the WWN field reported by an ATA device.
 *
 *  @param[in] devHandle Device handle
 *  @param[out] wwn The world wide name field of ATA device information as string of size 8 bytes.
 *
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_UNSUPPORTED
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised. Device handle must be valid
 *       and refer to an ATA/SATA/eSATA device. If the device does not report a
*     WWN field, then #PDM_DEVICES_STATUS_UNSUPPORTED is returned.
 */
SYSTEM_STATUS PDM_DEVICES_GetWWNString(SYSTEMCOMMON_DEVICE_HANDLE devHandle, char *wwn);

/** @brief Get the device info of a USB.
 *
 *  @param[out] info The information of the USB device.
 *
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 *
 *  @pre PDM_DEVICES Interface must be initialised. Device handle must be valid
 *       and refer to an USB device.
 */
SYSTEM_STATUS PDM_DEVICES_USBGetInfo(SYSTEMCOMMON_DEVICE_HANDLE devHandle,  PDM_DEVICES_USBInfo * info);

/** @brief Get the size of a device.
 *
 *  @param[out] size The size of the device in Mb.
 *
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 *
 *  @pre PDM_DEVICES Interface must be initialised. Device handle must be valid
 *       and refer to a device.
 */
SYSTEM_STATUS PDM_DEVICES_GetSize(SYSTEMCOMMON_DEVICE_HANDLE devHandle, PDM_DEVICES_DeviceType *internalType, uint32_t *size );


/** @brief Get the current temperature reported by an ATA device.
 *
 *  @param[out] temp The raw SMART attribute value for temperature.
 *
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised. Device handle must be valid
 *       and refer to an ATA/SATA/eSATA device.
 */
SYSTEM_STATUS PDM_DEVICES_GetTemperature(SYSTEMCOMMON_DEVICE_HANDLE devHandle, uint8_t *temp);


/** @brief Get the number of read errors reported by an ATA device.
 *
 *  @param[out] readErr The raw SMART attribute value for read error count.
 *
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised. Device handle must be valid
 *       and refer to an ATA/SATA/eSATA device.
 */
SYSTEM_STATUS PDM_DEVICES_GetReadErrorCount(SYSTEMCOMMON_DEVICE_HANDLE devHandle, uint8_t *readErr);

/** @brief Get the reallocation count reported by an ATA device.
 *
 *  @param[out] reallocCount The raw SMART attribute value for reallocation count.
 *
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 *  @pre PDM_DEVICES Interface must be initialised. Device handle must be valid
 *       and refer to an ATA/SATA/eSATA device.
 */
SYSTEM_STATUS PDM_DEVICES_GetReallocCount(SYSTEMCOMMON_DEVICE_HANDLE devHandle, uint8_t *reallocCount);


/** @brief Get the HDD type reported by an ATA device.
 *
 *  @param[out] type The type of ATA device as string of size 44 bytes.
 *
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised. Device handle must be valid
 *       and refer to an ATA/SATA/eSATA device.
 */
SYSTEM_STATUS PDM_DEVICES_GetModelString(SYSTEMCOMMON_DEVICE_HANDLE devHandle, char *model);

/** @brief Get the HDD serial number reported by an ATA device.
 *
 *  @param[out] serialnumber The serial number of ATA device as string of size 24 bytes.
 *
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised. Device handle must be valid
 *       and refer to an ATA/SATA/eSATA device.
 */
SYSTEM_STATUS PDM_DEVICES_GetSerialNumberString(SYSTEMCOMMON_DEVICE_HANDLE devHandle, char *serial);


/** @brief Request the size of disk sectors supported
 *
 *  @param[out] The size of disk sectors supported
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 **/
SYSTEM_STATUS PDM_DEVICES_GetSupportedPhysicalSectorSize(PDM_DEVICES_SectorSize *size);

/** @brief Sets LEDs on external HDD
 *
 *  @param[in] redOn To enable red LED.
 *  @param[in] greenOn. To enable green LED
 *
 *  @retval #PDM_DEVICES_STATUS_OK
 *  @retval #PDM_DEVICES_STATUS_FAILURE
 *  @pre PDM_DEVICES Interface must be initialised.
 */
SYSTEM_STATUS PDM_DEVICES_SetExternalHDDLeds(bool redOn, bool greenOn);

/** @} */

#endif
