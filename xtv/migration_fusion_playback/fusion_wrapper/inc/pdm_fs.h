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

#ifndef PDM_FS_H
#define PDM_FS_H

#include <stdbool.h>
#include "pdm_common.h"
#include "pdm_devices.h"
#include "nds/xstd.h"
#include "systemutil_tbx_uid.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup PDM_FS PDM_FS : PDM File System Interface
 * @{
 *
 * The PDM_FS File System interface provides functionality for file
 * system management including disck partitioning, file system creation,
 * file system checking, file system partition mounting and unmounting.
 * It also provides some configuration options for limits of disk sizes
 * a platform will support.
 *
 * The file system are configured using the configuration file "pdm_fs.cfg".
 * This lists all the file system partitions and there mount points.
 *
 * Example configuration file:
@code

[Header]
numpartitions = 3
nvram_file = "99"
format_pattern = "Demo"
idle_timer = 30
temp_timer = 60
smart_timer = 30
read_known_disks = yes
default_pvr_model = "PVR4"
read_pvr_model_hw_ver = yes
automount_disks = no
usb_support = yes
esata_support = yes
max_supported_devices = 2
temperature_Threshold = 55
idle_unmount_disk = no

[HardwareModel_30]
num_pvr_models = 2
pvr_type1 = "PVR4"
pvr_type1_range1_min = 0x00
pvr_type1_range1_max = 0xAF
pvr_type2 = "PVR5"
pvr_type2_range1_min = 0xB0
pvr_type2_range1_max = 0xFF

[HardwareModel_31]
num_pvr_models = 2
pvr_type1 = "PVR5"
pvr_type1_range1_min = 0x00
pvr_type1_range1_max = 0x4F
pvr_type1_range2_min = 0xA0
pvr_type1_range2_max = 0xFF
pvr_type2 = "PVR6"
pvr_type2_range1_min = 0x50
pvr_type2_range1_max = 0x9F

[PVRDiskSizes_PVR4]
disk_min_size = 300
disk_nominal_size = 500
disk_limit_size = 1000

[PVRDiskSizes_PVR5]
disk_min_size = 500
disk_nominal_size = 800
disk_limit_size = 1000

[PVRDiskSizes_PVR6]
disk_min_size = 600
disk_nominal_size = 1000
disk_nominal_size = 1500

[Partition0]
device_type = 0x05
name0 = "NVRAM"
name1 = "FLASH"
name2 = "VG_PARTITION"
fs_type = 0xA2
pctminsize = 10000
pctfmtsize = 10000
flags = 0x00000000

[Partition1]
device_type = 0x10
name0 = "DATA FSN_DATA"
name1 = "RECORDING"
name2 = "DATA_CLONE"
fs_type = 0x01
pctminsize = 500
pctfmtsize = 2000
flags = 0x00000002

[Partition2]
device_type = 0x00
name0 = "RAM /tmp"



@endcode
 *
 * Example code for obtaining the above mount point
@code

uint8_t mountPoint[255];

if(PDM_FS_STATUS_OK != PDM_FS_GetMountPoint( "TEST_PARTITION", &mountPoint, sizeof(mountPoint) ))
{
    ...
}

@endcode
 * <br>
 * Config file Format: <br>
 * <br>
 * numpartitions = Number of partitions listed in file.
 * nvram_file = Name of PDM's permanent storage file on NVRAM device.
 * format_pattern = Name of LED pattern to display when formatting a device.
 * idle_timer = Time for disk to stay powered up when box is in standby (seconds).
 * temp_timer = Interval between disk temperature readings (seconds).
 * smart_timer = Interval between background disk checks (hours).
 * read_known_disks = PDM will read the list of expected disk models from fusion_os_cdi_labels.cfg
 * read_pvr_model_hw_ver = read system version device to determine which model box this is
 * default_pvr_model = if the system version device cannot be read, take default figures from this model
 * automount_disks = either mount all FS automatically, or wait until called to mount mass storage devices
 * (nvram disk is always mounted automatically)
 * usb_support = support usb ports and devices
 * esata_support = support external sata port and devices
 * max_supported_devices = total number of mass storage devices allowed on box
 * temperature_Threshold = maximum temperature allowed for internal disk
 * idle_unmount_disk = unmount the mass storage disk's FS when disk is idle
 *
 * [HardwareModel_XX] = example section header for model version XX
 * num_pvr_models = possible number of variants of this model
 * pvr_typeY = name string of variant Y
 * pvr_typeY_rangeZ_min = minimum variant version number of this variant
 * pvr_typeY_rangeZ_max = maximum variant version number of this variant
 *
 * [PVRDiskSizes_AAAAA] = example section header for variant with name string AAAAA
 * disk_min_size = minimum allowed disk size on this variant (Gb)
 * disk_nominal_size = manufacturer supplied disk size on this variant (Gb)
 * disk_limit_size = maximum allowed disk size on this variant (Gb)
 *
 * [PartitionX] = Partition number. Partitions are processed in
 *                order; lowest number value first.<br>
 * name = Unique string to represent file system partition. Used in interface calls
 *        to find the correct partition. <br>
 * fs_type = The file system type of the partition (see storage helper header file xstore.h for
 *           file system type values). <br>
 * device_type = Type of physical device to contain this partition (see storage helper
 *               header file xstore.h for device types values). Note that "device_type = 0" will
 *               prevent this partition from being matched to a physical device; it will serve only
 *               as a placeholder for a mount point - useful for a FS mounted before Fusion MW starts
 *               (such as the RAM drive on linux). <br>
 * pctminsize = Minimum size, as a percentage of physical device, that this partition must be.
 *           If no partition
 *           large enough is found, this partition will be marked as failed. In percentage
 *           of device size.
 *           Note: This value is specified in hundredths of a percent.
 * pctfmtsize = Size of physical device, in percentage, that will be allocated for this
 *           partition when performing a system reset.
 *           Note: This value is specified in hundredths of a percent.
 * <br>
 *
 * <br>
 * Notes on using the State Listener API:
 *
 * There are two scenarios for clients of PDM:
 *
 * Dumb clients:
 *  - will call PDM_FS_RegisterStateListener() with a NULL listener function.
 *  - will not receive any notifications (owing to no listener function)
 *  - will surround their disk use with PDM_FS_SetForcedRequest(true) and PDM_FS_SetForcedRequest(false).
 *
 * State aware clients:
 *  - will call PDM_FS_RegisterStateListener() with a valid listener function.
 *  - will receive any state change notifications
 *  - will use the disk as much as they like at any time when the state PDM_FS_StateActive has been received
 *  - will cease disk use when they receive the state PDM_FS_StateIdlePending/PDM_FS_StateIdleUnmountPending, when disk use is ceased, they
 *    must call PDM_FS_AcknowledgeStateChange() to indicate that they have completed active disk use.
 *  - any subsequently use the disk, must be surrounded by calling PDM_FS_SetForcedRequest(true) and PDM_FS_SetForcedRequest(false).
 *
 * Notes on disk power down:
 *
 * If the PVR is put in standby mode, and PDM would like to power down the disk then the PDM will send
 *   a notification of PDM_FS_StateIdlePending or PDM_FS_StateIdleUnmountPending.
 * Any "dumb" clients who continue to use the disk can do so without the disk state changing.
 * Any "state aware" components who have registered a listener function, must call PDM_FS_AcknowledgeStateChange()
 *   before the disk can be put into idle mode.
 * The disk will remain in PDM_FS_StateIdlePending until all "state aware" clients have called
 *   PDM_FS_AcknowledgeStateChange(), AND all "dumb"
 *   clients have finished their disk access by calling PDM_FS_SetForcedRequest(false).
 * The disk can only transition from IdlePending to Active, if a "state aware" component has called
 *   PDM_FS_AcknowledgeIdlePending() and then calls PDM_FS_SetForcedRequest(true), before 1 all other clients
 *   acknowledge the state change, or 2 all "dumb" clients have finished using the disk.
 * Once the disk has gone to idle, it will be spun down (or possibly unmounted). Any subsequent calls to PDM_FS_SetForcedRequest(true) will
 *   spin the disk back up, and place it in PDM_FS_StateActive (with associated notifications to "state aware" clients).
 *
 * If the PVR is going to health check mode (ie PDM will be unmounting disk very shortly), PDM will send
 * a notification of PDM_FS_StateIdlePending, as per standby. Subsequent calls to PDM_FS_SetForcedRequest() call will fail,
 * indicating disk access IS NOT allowed. After all components have finished disk use and acknowledged
 */


/*****************************************************************************/
/* Status codes                                                              */
/*****************************************************************************/

#define PDM_FS_STATUS_OK                   (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_NONE,   0U)) /*!< @brief Success status for PDM_FS */
#define PDM_FS_STATUS_FAILURE              (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_SEVERE, 1U)) /*!< @brief Failure status for PDM_FS - Generic */
#define PDM_FS_STATUS_NOT_INITIALISED      (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_SEVERE, 2U)) /*!< @brief Failure status for PDM_FS - Interface not initialised */
#define PDM_FS_STATUS_NOT_IMPLEMENTED      (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_SEVERE, 3U)) /*!< @brief Failure status for PDM_FS - Interface function not implemented */
#define PDM_FS_STATUS_NOT_FOUND            (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_SEVERE, 4U)) /*!< @brief Failure status for PDM_FS - File System not found */
#define PDM_FS_STATUS_PART_ERROR           (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_SEVERE, 5U)) /*!< @brief Failure status for PDM_FS - An error with the partition */
#define PDM_FS_STATUS_NOT_MOUNTED          (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_WARNING,6U)) /*!< @brief Failure status for PDM_FS - Partition not mounted */
#define PDM_FS_STATUS_NOT_MATCHED          (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_WARNING,7U)) /*!< @brief Failure status for PDM_FS - Partition not matched to physical */
#define PDM_FS_STATUS_HEALTH_CHECK         (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_WARNING,8U)) /*!< @brief Failure status for PDM_FS - System is in health check state */
#define PDM_FS_STATUS_STORAGE_HELPER_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_SEVERE, 9U)) /*!< @brief Failure status for PDM_FS - helper library returned error */
#define PDM_FS_STATUS_USB_HELPER_ERROR     (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_SEVERE, 10U)) /*!< @brief Failure status for PDM_FS - helper library returned error */
#define PDM_FS_STATUS_HOTPLUG_HELPER_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_SEVERE, 11U)) /*!< @brief Failure status for PDM_FS - helper library returned error */
#define PDM_FS_STATUS_MEMORY_ERROR         (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_SEVERE, 12U)) /*!< @brief Failure status for PDM_FS - out of memory */
#define PDM_FS_STATUS_IN_PROGRESS          (SYSTEM_MAKE_COMPONENT_STATUS(PDM_COMP_ID, PDM_FS_ID, SEVERITY_WARNING,13U)) /*!< @brief Activity is in progress for PDM_FS */

/*****************************************************************************/
/* Interface specific types                                                  */
/*****************************************************************************/

/**  @brief A handle uniquely identifying a notification request
 */
typedef uint32_t PDM_FS_NotifyHandle;

/**  @brief An enumeration describing the state of a file system.
 */
typedef enum PDM_FS_StateTag
{
    PDM_FS_StateUNDEF = 0,
    PDM_FS_StateActive,             /*!< @brief The file system is active */
    PDM_FS_StateComponentActive,    /*!< @brief The file system is forced to be active by a component request *** DEPRECATED *** */
    PDM_FS_StateIdle,               /*!< @brief The file system is idle */
    PDM_FS_StateIdlePending,        /*!< @brief The file system is trying to transition to idle */
    PDM_FS_StateIdleUnmountPending, /*!< @brief The fils system is trying to transition to idle, and will unmount the disk when it does so */
    PDM_FS_StateNotMounted,         /*!< @brief The file system is not yet mounted */
    PDM_FS_StateFailed,             /*!< @brief The file system has failed */
    PDM_FS_StateLastValue
} PDM_FS_State;

/* MSCQ378818 - PDM_FS_StateActive and PDM_FS_StateComponentActive are being deprecated, compatibility macro below: */
#define PDM_FS_StateSystemActive PDM_FS_StateActive


/**  @brief An enumeration describing the system state.
 */
typedef enum PDM_FS_SystemStateTag
{
    PDM_FS_SystemStateUNDEF=0,
    PDM_FS_SystemStateActive, /*!< @brief The system state is active. */
    PDM_FS_SystemStateStandby, /*!< @brief The system state is standby. */
    PDM_FS_SystemStateHealthCheck,     /*!< @brief The system state is health check. */
    PDM_FS_SystemStateLastValue
} PDM_FS_SystemState;

/**  @brief The prototype of a callback function to be passed by the client to
  *         #PDM_FS_RegisterStateListener().
  *  @param[in] handle The handle proivided by #PDM_FS_RegisterStateListener().
  *  @param[in] state The new state of the file system.
  *
  *  The callback shall be called immediately after registration and when a
  *  file system changes state.
  */
typedef void (*PDM_FS_Notify_Callback)(PDM_FS_NotifyHandle handle, PDM_FS_State state);

/** @brief An enumeration describing events that can occur on storage devices.
 */
typedef enum PDM_FS_DeviceEventTag
{
    PDM_FS_DeviceEventUNDEF=0,
    PDM_FS_DeviceEventDiscoveryStart,   /*!< @brief PDM is discovering storage devices. */
    PDM_FS_DeviceEventDiscoverySuccess, /*!< @brief Discovery succeeded. */
    PDM_FS_DeviceEventDiscoveryFailed,  /*!< @brief Discovery failed. */
    PDM_FS_DeviceEventMountingStart,    /*!< @brief PDM is mounting the device's partitions. */
    PDM_FS_DeviceEventMountingSuccess,  /*!< @brief Mounting a device succeeded. */
    PDM_FS_DeviceEventMountingFailed,   /*!< @brief Mounting a device failed. */
    PDM_FS_DeviceEventUnmountingStart,  /*!< @brief PDM is unmounting the device's partitions */
    PDM_FS_DeviceEventUnmountingSuccess,/*!< @brief unmounting succeeded */
    PDM_FS_DeviceEventUnmountingFailed, /*!< @brief unmounting failed */
    PDM_FS_DeviceEventFormatStart,      /*!< @brief PDM is formatting the device's partitions. */
    PDM_FS_DeviceEventFormatSuccess,    /*!< @brief Formatting the device succeeded. */
    PDM_FS_DeviceEventFormatFailed,             /*!< @brief Formatting the device failed. */
    PDM_FS_DeviceEventLastValue
} PDM_FS_DeviceEvent;

/** @brief An enumeration describing the FS device activity.
*/
typedef enum PDM_FS_DeviceActivityTag
{
    PDM_FS_DeviceActivityUNDEF=0,
    PDM_FS_DeviceActivityMount, /*!< @brief PDM is mounting/mounted the device's partitions */
    PDM_FS_DeviceActivityUnmount, /*!< @brief PDM is unmounting/unmounted the device's partitions */
    PDM_FS_DeviceActivityFormat, /*!< @brief PDM is formatting/formatted the device's partitions */
    PDM_FS_DeviceActivityLastValue
} PDM_FS_DeviceActivity;

/**  @brief Structure binding FS Device UID. Two  UID objects are representing the same UID if they are in the same length
            and the contents of the byte array are identical */
typedef struct PDM_FS_UID_Tag
{
    uint8_t bytes[SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN]; /** @brief byte array containing the UID */
    uint32_t len; /** @brief UID length */
} PDM_FS_UID;

/** @brief Structure used to notify a client that an event has occured on a device.
 */
typedef struct PDM_FS_DeviceEventInfo_Tag
{
    PDM_FS_DeviceEvent event;                   /*!< @brief The event that has occured. */
    PDM_FS_UID uid;                             /*!< @brief UID of device event occured on. */
    SYSTEMCOMMON_DEVICE_HANDLE deviceHandle;    /*!< @brief Handle of the device that the event has occured on. */
    bool isPrimary;                             /*!< @brief To check if this is primary device */
} PDM_FS_DeviceEventInfo;

/** @brief Prototype of a callback function to be passed by the client to
 *  #PDM_FS_RegisterDeviceListener().
 *
 *  @param[in] handle The handle provided by #PDM_FS_RegisterDeviceListener().
 *  @param[in] event The event that has occured.
 *
 *  That callback shall be called when an event occurs on a storage device.
 */
typedef void (*PDM_FS_DeviceListener)(PDM_FS_NotifyHandle handle, const PDM_FS_DeviceEventInfo *event);

/**  @brief The prototype of a callback function to be passed by the client to
  *         #PDM_FS_RunSMARTShortTest().
  *  @param[in] handle The handle proivided by #PDM_FS_RunSMARTShortTest().
  *  @param[in] result A code indicating the result of the short test.
  *
  *  The callback shall be called immediately after registration and when a
  *  file system changes state.
  */
typedef void (*PDM_FS_RunSMARTShortTest_Callback)(PDM_FS_NotifyHandle handle, uint8_t result);

/**  @brief Structure containing info about a device, see #PDM_FS_DevGetInfo. */
typedef struct PDM_FS_DeviceInfo_tag
{
    SYSTEMCOMMON_DEVICE_HANDLE deviceHandle; /*!< @brief handle */
    PDM_FS_State state; /*!< @brief State of the disks's file system(s) */
    PDM_FS_DeviceEvent lastEvent; /*!< @brief last event to occur on the device */
    PDM_FS_DeviceActivity activity; /*!< @brief current activity on the device's partitions */
    SYSTEM_STATUS activityStatus; /*!< @brief status of the current activity - IN_PROGRESS, OK, or FAILURE */
} PDM_FS_DeviceInfo;

/**  @brief Maximum length of partition name strings. */
#define PDM_FS_MAXPARTLENGTH  (32U)

/**  @brief Maximum length of partition mount point strings. */
#define PDM_FS_MAXMOUNTLENGTH (64U)

#define PDM_FS_HANDLE_INVALID (0xFFFFFFFFU)
/*****************************************************************************/
/* Function declarations                                                     */
/*****************************************************************************/

/**  @brief Initializes the interface PDM_FS
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *
  *  Initializes the interface PDM_FS. This method is blocking.
  */
SYSTEM_STATUS PDM_FS_Init(void);

/**  @brief Terminates the interface PDM_FS
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre PDM_FS Interface must be initialised. This method is blocking.
  */
SYSTEM_STATUS PDM_FS_Term(void);

/**  @brief Retrieves the directory mount point of a file system partition.
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[out] mountPoint Buffer to store mount of the file system partition.
  *  @param[in] bufferSize Maximum size of the mountBuffer including NULL terminator.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_NOT_INITIALISED
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre The File System partition name matches the entries pdm_fs.cfg file.
  *  @pre PDM_FS Interface must be initialised.
  *  @pre The file system partition has been mounted on the primary device.
  *  This method is blocking.
  */
SYSTEM_STATUS PDM_FS_GetMountPoint( const uint8_t *partition, uint8_t *mountPoint, size_t bufferSize );

/**  @brief Retrieves the directory mount point of a file system partition.
  *  @param[in] devHandle The device handle
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[out] mountPoint Buffer to store mount of the file system partition.
  *  @param[in] bufferSize Maximum size of the mountBuffer including NULL terminator.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_NOT_INITIALISED
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre The File System partition name matches the entries pdm_fs.cfg file.
  *  @pre PDM_FS Interface must be initialised.
  */
SYSTEM_STATUS PDM_FS_DevGetMountPoint(SYSTEMCOMMON_DEVICE_HANDLE devHandle, const uint8_t *partition, uint8_t *mountPoint, size_t bufferSize );

/**  @brief Retrieves the size of a file system partition.
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[out] partSize size of the partition in bytes.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_NOT_INITIALISED
  *  @retval #PDM_FS_STATUS_FAILURE
  *
  *  @pre The File System partition name matches the entries pdm_fs.cfg file.
  *  @pre PDM_FS Interface must be initialised.
  *  This method is blocking.
  */
SYSTEM_STATUS PDM_FS_GetPartitionSize( const uint8_t *partition, xint64_t *partSize );

/**  @brief Retrieves the size of a file system partition.
  *  @param[in] devHandle The device handle
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[out] partSize size of the partition in bytes.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_NOT_INITIALISED
  *  @retval #PDM_FS_STATUS_FAILURE
  *
  *  @pre The File System partition name matches the entries pdm_fs.cfg file.
  *  @pre PDM_FS Interface must be initialised.
  */
SYSTEM_STATUS PDM_FS_DevGetPartitionSize(SYSTEMCOMMON_DEVICE_HANDLE devHandle, const uint8_t *partition, xint64_t *partSize );

/**  @brief Get the dirty flag.
  *  @param[out] isDirty If true, a data cleanup operation is required.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre PDM_FS Interface must be initialised.
  *  This method is blocking.
  */
SYSTEM_STATUS PDM_FS_GetDirtyFlag(bool *isDirty);

/**  @brief Set the dirty flag.
   *  @retval #PDM_FS_STATUS_OK
   *  @retval #PDM_FS_STATUS_FAILURE
   *  @pre PDM_FS Interface must be initialised.
   *  Intended only to be called PDM->STM
   */
SYSTEM_STATUS PDM_FS_RecordCleanShutdown(void);

/**  @brief Request a device is partitioned/formatted next time the box is rebooted.
  *  @param[in] devHandle The device handle
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre PDM_FS Interface must be initialised. devHandle must be a valid device handle.
  *  For devices that support repartitioning E.G disks then the device will first have partition(s)
  *  created and then each partition will be formatted.
  *
  *  For historical reasons you cannot format the FLASH device by this call.
  *  Instead you will need to use PDM_FS_DevDeferredFormatSpecificPartition(devHandle, "FLASH")
  *
  *  CQ1933150 An immediate disk format will occur under the following conditions:
  *  The STB has SATA or ESATA
  *  PDM_FS_EnableAutoMount() has not been called IE the disk is not mounted.
  *  PDM_FS_DevDeferredFormatPartitions(SYSTEMCOMMON_DEVICE_HANDLE_INVALID) is called.
  *  The disk format will occur when PDM_FS_EnableAutoMount() is subsequently called
  */
SYSTEM_STATUS PDM_FS_DevDeferredFormatPartitions(SYSTEMCOMMON_DEVICE_HANDLE devHandle);

/**  @brief Request a partition on a device is formatted next time the box is rebooted.
  *  @param[in] devHandle The device handle
  *  @param[in] partition A string representing the file system partition.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre PDM_FS Interface must be initialised. devHandle must be a valid device handle.
  *  @pre The File System partition name matches the entries pdm_fs.cfg file.
  */
SYSTEM_STATUS PDM_FS_DevDeferredFormatSpecificPartition(SYSTEMCOMMON_DEVICE_HANDLE devHandle, const uint8_t *partition);

/**  @brief Sets the system state.
  *  @param[in] systemState The new system state.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre PDM_FS Interface must be initialised.
  *
  *  In response to this command PDM changes the state of the file system(s) it
  *  controls and notifies registered listeners.
  */
SYSTEM_STATUS PDM_FS_SetSystemState(PDM_FS_SystemState systemState);

/**  @brief Registers a file system state listener.
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[in] listener The client method called on notification of file system state change.
  *  @param[out] handle The notification handle that identifies the notification.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre PDM_FS Interface must be initialised.
  *  @pre The File System partition name matches the entries pdm_fs.cfg file.
  *
  *  If the client supplies a listener function, then the client must acknowledge
  *  a notification of #PDM_FS_StateIdlePending, using #PDM_FS_AcknowledgeStateChange.
  *
  *  If the client supplies a NULL listener function, this is valid, and indicates the
  *  client is not interested in receiving notifications. Clients will then not have to
  *  acknowledge #PDM_FS_StateIdlePending notifications. This method is blocking.
  */
SYSTEM_STATUS PDM_FS_RegisterStateListener( const uint8_t *partition, PDM_FS_Notify_Callback listener, PDM_FS_NotifyHandle *handle );

/**  @brief Un-registers a file system state listener.
  *  @param[in] handle The handle provided by #PDM_FS_RegisterStateListener().
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *
  *  @pre The File System partition name matches the entries pdm_fs.cfg file.
  *  @pre PDM_FS Interface must be initialised.
  *  @pre The handle must be one previously obtained using #PDM_FS_RegisterStateListener.
  */
SYSTEM_STATUS PDM_FS_UnregisterStateListener( PDM_FS_NotifyHandle handle );

/**  @brief Acknowledge a recent file system state change.
  *  @param[in] handle The handle provided by #PDM_FS_RegisterStateListener().
  *  @param[in] state The state which a client is acknowledging.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre PDM_FS Interface must be initialised.
  *  @pre The handle must be one previously obtained using #PDM_FS_RegisterStateListener.
  */
SYSTEM_STATUS PDM_FS_AcknowledgeStateChange(PDM_FS_NotifyHandle handle, PDM_FS_State state);

/**  @brief Forces a file system to be active, regardless of the system state.
  *  @param[in] handle The handle provided by #PDM_FS_RegisterStateListener().
  *  @param[in] requested True to start the forced request, false to end it.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @retval #PDM_FS_STATUS_HEALTH_CHECK
  *  @pre PDM_FS Interface must be initialised.
  *  @pre The handle must be one previously obtained using #PDM_FS_RegisterStateListener.
  *
  *  PDM considers the forced request for a file system ended, when the requested
  *  flag is clear for all the notification handles registered with the file system.
  *  When a notification handle is created, the requested flag is set to false.
  *  This method is blocking.
  *  Disk may be powered up as necessary to satisfy a request (if requested = true).
  *  Method may block while this happens. If requested = false, method is effectively
  *  non blocking.
  *
  */
SYSTEM_STATUS PDM_FS_SetForcedRequest(PDM_FS_NotifyHandle handle, bool requested);

/**  @deprecated Deprecated function. Use #PDM_FS_SetForcedRequest.
  */
SYSTEM_STATUS PDM_FS_SynchronousSetForcedRequest(PDM_FS_NotifyHandle handle, bool requested);

/**  @brief Get the current state of a partition.
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[out] state The current state of partition.
  *  @retval #PDM_FS_STATUS_OK - \p state contains the partition state.
  *  @retval #PDM_FS_STATUS_NOT_FOUND - \p partition does not match any entry in pdm_fs.cfg
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @pre The File System partition name matches an entry in pdm_fs.cfg file.
  *  This method is blocking.
  */
SYSTEM_STATUS PDM_FS_GetCurrentState( const uint8_t *partition, PDM_FS_State *state);

/**  @brief Retrieves the current temperature of a hard disk.
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[out] temp The current temperature reading in degrees.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @retval #PDM_FS_STATUS_PART_ERROR
  *  @pre The File System partition name matches an entry in the pdm_fs.cfg file.
  *  @pre PDM_FS Interface must be initialised.
  *
  *  The partition parameter is dereferenced to the appropriate physical device.
  *  This device must be of the correct type (ATA).
  *  This method is blocking.
  */
SYSTEM_STATUS PDM_FS_GetCurrentTemperature( const uint8_t *partition, int32_t *temperature);

/**  @brief Retrieves the maximum temperature of a hard disk.
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[out] temp The maximum temperature reading in degrees.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @retval #PDM_FS_STATUS_PART_ERROR
  *  @pre The File System partition name matches an entry in the pdm_fs.cfg file.
  *  @pre PDM_FS Interface must be initialised.
  *
  *  The partition parameter is dereferenced to the appropriate physical device.
  *  This device must be of the correct type (ATA).
  *  This method is blocking.
  */
SYSTEM_STATUS PDM_FS_GetMaxTemperature( const uint8_t *partition, int32_t *temperature);

/**  @brief Retrieves the maximum agreed working temperature of a hard disk.
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[out] temp The maximum temperature reading in degrees.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @retval #PDM_FS_STATUS_PART_ERROR
  *  @pre The File System partition name matches an entry in the pdm_fs.cfg file.
  *  @pre PDM_FS Interface must be initialised.
  *
  *  The partition parameter is dereferenced to the appropriate physical device.
  *  This device must be of the correct type (ATA). The temperature is dereferenced
  *  depending on make and model of hard disk.
  *  This method is blocking.
  */
SYSTEM_STATUS PDM_FS_GetMaxAgreedTemperature( const uint8_t *partition, int32_t *temperature);

/**  @brief Request that a SMART short self test is run on a hard disk.
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[in] listener The client method called on completion of self test.
  *  @param[out] handle A handle provided to identify the test.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @retval #PDM_FS_STATUS_PART_ERROR
  *  @pre The file system partition name matches an entry in the pdm_fs.cfg file.
  *  @pre The respective device must be powered up.
  *  @pre The system must be in health check mode.
  *  @pre PDM_FS Interface must be initialised.
  *
  *  The partition parameter is dereferenced to the appropriate physical device.
  *  This device must be of the correct type (ATA). The result returned may be
  *  dependant on the disk's implementation of SMART. The result is returned using
  *  the client supplied listener function, asynchronously, when the test
  *  completes.
  */
SYSTEM_STATUS PDM_FS_RunSMARTShortTest( const uint8_t *partition, PDM_FS_RunSMARTShortTest_Callback listener, PDM_FS_NotifyHandle *handle);

/**  @brief Determine whether a hard disk is of a known type.
  *  @param[in] partition A Null terminated string representing the file system partition.
  *  @param[out] known Disk is known (true) or unknown (false)
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_NOT_FOUND
  *  @retval #PDM_FS_STATUS_FAILURE
  *  @retval #PDM_FS_STATUS_PART_ERROR
  *  @pre The File System partition name matches an entry in the pdm_fs.cfg file.
  *  @pre PDM_FS Interface must be initialised.
  *
  *  The partition parameter is dereferenced to the appropriate physical device.
  *  This method is blocking.
  */
SYSTEM_STATUS PDM_FS_IsKnownDiskType( const uint8_t *partition, bool *known);

/**  @brief Instructs PDM to mount partitions on any discovered FS device
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  */
SYSTEM_STATUS PDM_FS_EnableAutoMount(void);

/**  @brief Allow a client to request that device s repartitioned formatted, and then mounted
  *  @param[in] handle The device handle.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *
  *  The device must be in one of the following states:
  *  PDM_FS_DeviceEventMountingFailed
  *  PDM_FS_DeviceEventUnmountingSuccess
  *  PDM_FS_DeviceEventUnmountingFailed
  *  The call does not block until the operation is complete. The effect of this action is finally
  *  achieved when PDM_FS_DeviceEventMountingSuccess is propagated.
  *
  *  Typically this API will be called if disk fails on boot. EPG will prompt user and then this
  *  API called to repartition and format disk.
  */
SYSTEM_STATUS PDM_FS_DevRepartition(SYSTEMCOMMON_DEVICE_HANDLE devHandle);

/**  @brief Allow a client to request that device is formatted, and then mounted
  *  @param[in] devHandle The device handle.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *
  *  The device must be in one of the following states:
  *  PDM_FS_DeviceEventMountingFailed
  *  PDM_FS_DeviceEventUnmountingSuccess
  *  PDM_FS_DeviceEventUnmountingFailed
  *  The call does not block until the operation is complete. The effect of this action is finally
  *  achieved when PDM_FS_DeviceEventMountingSuccess is propagated
  */
SYSTEM_STATUS PDM_FS_DevFormatPartitions(SYSTEMCOMMON_DEVICE_HANDLE devHandle);

/**  @brief Allow a client to request that partitions on a device is mounted
  *  @param[in] devHandle The device handle.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *
  *  The effect of this action is finally achieved when PDM_FS_DeviceEventMountingSuccess is propagated
  */
SYSTEM_STATUS PDM_FS_DevMountPartitions(SYSTEMCOMMON_DEVICE_HANDLE devHandle);

/**  @brief Allow a client to request that partitions on a device are unmounted
  *  @param[in] devHandle The device handle.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *
  *  The effect of this action is finally achieved when PDM_FS_DeviceEventUnmountingSuccess is propagated
  *  and thr status returned from this call does not reflect the final status. I.E the call does not block
  *  until the operation is complete
  */
SYSTEM_STATUS PDM_FS_DevUnmountPartitions(SYSTEMCOMMON_DEVICE_HANDLE devHandle);

/**  @brief Allow a client to request that a device is safely disconnected (applies to external devices only)
  *  @param[in] devHandle The device handle.
  *  @retval #PDM_FS_STATUS_OK
  *  @retval #PDM_FS_STATUS_FAILURE
  *
  *  The effect of this action is finally achieved when PDM_FS_DeviceEventUnmountingSuccess is propagated
  */
SYSTEM_STATUS PDM_FS_DevDisconnect(SYSTEMCOMMON_DEVICE_HANDLE devHandle);

/** @brief Returns the device UID
 *  @param[in] devHandle Device handle
 *  @param[out] uid uid of given device
 *  @retval #PDM_FS_STATUS_OK
 *  @retval #PDM_FS_STATUS_FAILURE
 */
SYSTEM_STATUS PDM_FS_DevGetUID(SYSTEMCOMMON_DEVICE_HANDLE devHandle, PDM_FS_UID *uid);

/** @brief Returns the device with given UID
 *  @param[in] uid The UID to look for
 *  @param[out] devHandle Device handle
 *  @retval #PDM_FS_STATUS_OK
 *  @retval #PDM_FS_STATUS_FAILURE
 */
SYSTEM_STATUS PDM_FS_GetDevByUID(const PDM_FS_UID *uid, SYSTEMCOMMON_DEVICE_HANDLE *devHandle);

/** @brief Get a handle referencing the primary storage device. The handle may be
 *  used to identify the storage device on which events have occurred.
 *
 *  PDM must have achieved at least the "active" run-level for this method to return
 *  a valid SYSTEMCOMMON_DEVICE_HANDLE.
 *
 *  @param[out] devHandle Handle referencing the primary storage device.
 *
 *  @retval #PDM_FS_STATUS_OK
 *  @retval #PDM_FS_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised.
 */
SYSTEM_STATUS PDM_FS_GetPrimaryDevice(SYSTEMCOMMON_DEVICE_HANDLE *devHandle);

/** @brief Get the state and other information about a storage device.
 *
 *  @param[out] devInfo Structure containing information on the storage device.
 *
 *  @retval #PDM_FS_STATUS_OK
 *  @retval #PDM_FS_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised. Device handle must be valid.
 */
SYSTEM_STATUS PDM_FS_DevGetInfo(SYSTEMCOMMON_DEVICE_HANDLE devHandle, PDM_FS_DeviceInfo *devInfo);

/** @brief Get the size of disk that the STB manufacturer designated for this STB.
 *  If the disk has been replaced by an "after market" version the size returned will
 *  still be that of the original manufacturer disk, rather than the replacement disk.
 *
 *  @param[out} diskSize The size in GB (GigaBytes) of the manufacturer disk.
 *
 *  @retval #PDM_FS_STATUS_OK
 *  @retval #PDM_FS_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised.
 */
SYSTEM_STATUS PDM_FS_GetManufacturedDiskSize(uint32_t *diskSize);

/** @brief Register a listener for status events on a particular storage device.
 *
 *  @param[in] listener Listener function to be called when status events occur.
 *  @param[out] handle Unique handle to identify the registered listener.
 *
 *  @retval #PDM_FS_STATUS_OK
 *  @retval #PDM_FS_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised.
 */
SYSTEM_STATUS PDM_FS_RegisterDeviceListener( PDM_FS_DeviceListener listener, PDM_FS_NotifyHandle *handle );

/** @brief Unregister a storage event status event listener.
 *
 *  @param[in] handle Unique handle to identify the registered listener.
 *
 *  @retval #PDM_FS_STATUS_OK
 *  @retval #PDM_FS_STATUS_FAILURE
 *  @pre PDM_FS Interface must be initialised.
 */
SYSTEM_STATUS PDM_FS_UnregisterDeviceListener( PDM_FS_NotifyHandle handle );

/** @brief Returns first FP button press that was read from the driver
 *
 *  @param[in,out] buttonCode.
 *
 *  @retval #PDM_FS_STATUS_OK
 *  @retval #PDM_FS_STATUS_FAILURE if there is no first button.
 *  @pre PDM_FS Interface must be initialised.
 */
SYSTEM_STATUS PDM_FS_GetFirstButton(uint32_t *buttonCode);
/* @} */

#ifdef __cplusplus
}
#endif

#endif /* PDM_FS_H */

