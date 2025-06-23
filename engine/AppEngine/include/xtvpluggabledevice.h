/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Device information module                           *
*  File Name           :  xtvpluggabledevice.h                                *
*  Author              :  Anoop Samar                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module interacts with XTV devices              *
*                                                                             *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
******************************************************************************/
#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING

#ifndef _XTVPLUGGABLEDEVICE_H_
#define _XTVPLUGGABLEDEVICE_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef struct _PL_XTV_PVR_STATUS
{
    XINIT_PVR_STATUS    pvr_status;
    XULONG              payload;
    XULONG              user_data;
}PL_XTV_PVR_STATUS;

/* Enumerations for convert XTV status to XTVPLUGGABLEDEVICE_STATUS status */
typedef enum _XTVPLUGGABLEDEVICE_STATUS
{
   XTVPLUGGABLEDEVICE_STATUS_OK                     = 0,
   XTVPLUGGABLEDEVICE_STATUS_ERROR,
   XTVPLUGGABLEDEVICE_STATUS_OPERATION_NOT_SUPPORTED,
   XTVPLUGGABLEDEVICE_STATUS_INVALID_OPERATION
} XTVPLUGGABLEDEVICE_STATUS;

#define  E_HDD_USAGE_CONTROL_DESC_TAG (1)

#define PVR_CAPABILITIES_FLAGS (XDEVMAN_LD_CAPABILITY_DATABASE | XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE | XDEVMAN_LD_CAPABILITY_PVR)

/****************Function Internal to APPEngine******************************/

/****************************************************************************/
/* Function:     XTVPLUGGABLEDEVICE_StorageDeviceStatusHandler              */
/*                                                                          */
/* Description:  Function to handle  storage device status  notifications   */
/*                                                                          */
/* Parameters:                                                              */
/*          _in_ ULONG event                                                */
/*          _in_ void *payload                                              */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS
    XTVPLUGGABLEDEVICE_StorageDeviceStatusHandler(_in_ ULONG event, _in_ void *payload);

/****************************************************************************/
/*  Function    : XTVPLUGGABLEDEVICE_DeviceFormat                           */
/*                                                                          */
/*  Description : Method to Start the Format.                               */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG device_handle                                        */
/*          _in_ USHORT format_mode                                         */
/*          _in_ BOOLEAN reboot_required                                    */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred  */
/****************************************************************************/
STATUS
    XTVPLUGGABLEDEVICE_DeviceFormat(_in_ ULONG device_handle, _in_ BOOLEAN format_mode, _in_ BOOLEAN reboot_required);

/****************************************************************************/
/*  Function    :XTVPLUGGABLEDEVICE_SetStorageDeviceMode                    */
/*                                                                          */
/*  Description : Method to Set Device Modes.                               */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG device_handle                                        */
/*          _in_ USHORT device_mode                                         */
/*          _in_ BOOLEAN proceed                                            */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS
	XTVPLUGGABLEDEVICE_SetStorageDeviceMode(_in_ ULONG device_handle, USHORT device_mode, _in_ BOOLEAN proceed);

/****************************************************************************/
/*  Function    :XTVPLUGGABLEDEVICE_GetXTVPhysicalDeviceHandleFromCoreHandle*/
/*                                                                          */
/*  Description : Method to Set Device Modes.                               */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ENG_PLUGGABLE_DEVICE *device                               */
/*          _out_ BOOLEAN *xtv_physical_handle                              */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
STATUS
    XTVPLUGGABLEDEVICE_GetXTVPhysicalDeviceHandleFromCoreHandle(_in_ ENG_PLUGGABLE_DEVICE *device,
                                                                    _out_ XULONG *xtv_physical_handle);

/****************************************************************************/
/*  Function    :XTVPLUGGABLEDEVICE_GetDeviceInfo                           */
/*                                                                          */
/*  Description : Method to Get the device information and activation       */
/*  state corresponding to passed xtv physical handle                       */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG xtv_physical_handle                                  */
/*          _out_ XDEVMAN_LOGICAL_DEVICE_INFO *xtv_device_info              */
/*                                                                          */
/*  Returns     :   OK on success, Other STATUS value if an error occurred. */
/****************************************************************************/
XSTATUS XTVPLUGGABLEDEVICE_GetDeviceInfo(_in_ ULONG xtv_physical_handle,
    _in_ ULONG capabilitiesFlags, _out_ XDEVMAN_LOGICAL_DEVICE_INFO *xtv_device_info);


/****************************************************************************/
/*  Function    :XTVPLUGGABLEDEVICE_GetDeviceStatus                         */
/*                                                                          */
/*  Description : Method to get device activation status.                   */
/*                                                                          */
/*  Parameters  :                                                           */
/*          _in_ ULONG xtv_physical_handle                                  */
/*          _out_ STORAGE_DEVICE_STATUS *device_status                      */
/*                                                                          */
/*  Returns     :   OK on success, else ERROR                           .   */
/****************************************************************************/
STATUS XTVPLUGGABLEDEVICE_GetDeviceStatus(_in_ ULONG xtv_physical_handle,
    _out_ STORAGE_DEVICE_STATUS *device_status);


/******************************************************************************/
/*  Function    :   XTVPLUGGABLEDEVICE_GetDiskSpaceInfo                       */
/*                                                                            */
/*  Description : Function to get the device information                      */
/*                                                                            */
/*  Parameters  :                                                             */
/*          _in_ USHORT partition_type                                        */
/*          _in_ ULONG device_handle                                          */
/*          _out_ DISKSPACE_INFO *disk_space                                  */
/*                                                                            */
/*  Returns     :   OK on success, error on failure                           */
/******************************************************************************/
XSTATUS XTVPLUGGABLEDEVICE_GetDiskSpaceInfo(_in_ USHORT partition_type,
    _in_ XULONG xtv_physical_handle,
    _out_ DISKSPACE_INFO *disk_space);


/****************************************************************************
 *  Function Name : XTVPLUGGABLEDEVICE_GetActualFreeDiskSize
 *  Description   : Get Free disk size by adding the marked to
 *                  delete(ghost) events size.
 *  Returns       : XSTATUS
 *  Param         : [IN] partition_type
 *                  [OUT] actual free disk size
 ****************************************************************************/
XSTATUS XTVPLUGGABLEDEVICE_GetActualFreeDiskSize(_in_ USHORT partition_type,
    _out_ XULONG* disk_size);

#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
/*****************************************************************************/
/*  Function    :   XTVPLUGGABLEDEVICE_HandleDataTransferEMM                 */
/*  Description :   This function process the data transfer to eHDD EMM and  */
/*                  persist the the data in NVRAM.                           */
/*  Parameters  :  _in_ void *payload                                        */
/*  Returns     :   OK on success, else ERROR                                */
/*****************************************************************************/
STATUS XTVPLUGGABLEDEVICE_HandleDataTransferEMM(_in_ UBYTE *payload);
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

/*****************************************************************************/
/*  Function    :   XTVPLUGGABLEDEVICE_DiskValiditionAndNotifyApplication                 */
/*  Description :   This function will return whether or not notification to application,*/
/*                       and validation of disk is required based on the Feature enabled    */
/*  Parameters  :  _in_ location, ULONG core_device_handle,   */
/*                       _out_ BOOLEAN  *validation_required,_out_ BOOLEAN *notifyApp   */
/*                                 */
/*****************************************************************************/
STATUS XTVPLUGGABLEDEVICE_IsValidationAndNotificationRequired(_in_ ENG_PLUGGABLE_DEVICE *plug_device, 
_out_ BOOLEAN  *validation_required,_out_ BOOLEAN *notify_app);

/*****************************************************************************/
/*  Function    :   XTVPLUGGABLEDEVICE_ValidateCapability                    */
/*  Description :   This function will validate the capabilities set by XTV  */
/*                      this validity flag, will determine Internal or       */
/*                      external based on the based on the capabilites       */
/*                      that we pass as Input parameter                      */
/*  Parameters  :  _in_ ULONG xtv_physical_handle,                           */
/*                       _in_ ULONG capabilities_flags                       */
/*  Returns     :   TRUE if capabitites match with XTV device, else FALSE    */
/*****************************************************************************/
BOOLEAN XTVPLUGGABLEDEVICE_ValidateCapability(_in_ ULONG xtv_physical_handle, _in_ ULONG capabilities_flags);

/*****************************************************************************/
/*  Function    :   XTVPLUGGABLEDEVICE_RemoveMassStorageDevice               */
/*  Description :   This function removes the mass storage device.           */
/*  Parameters  :   None                                                     */
/*  Returns     :   xstatus                                                  */
/*****************************************************************************/
XSTATUS XTVPLUGGABLEDEVICE_RemoveMassStorageDevice(void);

/*****************************************************************************/
/*  Function    :   XTVPLUGGABLEDEVICE_GetDeviceCapbility                    */
/*  Description :   This function returns device capabilites                  */
/*  Parameters  :   None                                                     */
/*  Returns     :   xstatus                                                  */
/*****************************************************************************/
STATUS XTVPLUGGABLEDEVICE_GetDeviceCapbility(_in_ ULONG xtv_physical_handle, _out_ XULONG *capability);

/*****************************************************************************/
/*  Function    :   XTVPLUGGABLEDEVICE_RemoveStorageDevice                   */
/*  Description :   This function ejects the Hard Disk and moves the box to  */
/*                  LIVE Mode                                                */
/*  Parameters  :   None                                                     */
/*  Returns     :   xstatus                                                  */
/*****************************************************************************/
XSTATUS XTVPLUGGABLEDEVICE_RemoveStorageDevice(void);

#endif /* _XTVPLUGGABLEDEVICE_H_ */

#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING */

