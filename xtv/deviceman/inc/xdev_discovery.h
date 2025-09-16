/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _XDEV_DISCOVERY_H_
#define _XDEV_DISCOVERY_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdevman_int.h"
#include "xdev_conn_info.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct _XDEV_DISCOVERY_LOGICAL_DEVICE
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice;
	XDEVMAN_LOGICAL_DEVICE_TYPE deviceType;
	XUCHAR pPDeviceName[XDEV_DEVICE_NAME_LENGTH];
	XUCHAR pcDeviceName[XDEV_DEVICE_NAME_LENGTH];
	XDEV_DISCOVERY_EXPANSION_DISK_INFO expDiskInfo;
	XDEVMAN_FILE_SYSTEM_TYPE lDeviceFsType;	
}XDEV_DISCOVERY_LOGICAL_DEVICE;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
XSTATUS XDEV_DISCOVERY_Init(void);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
XSTATUS XDEV_DISCOVERY_Term(void);
/*!<
  \Description: 
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEV_DISCOVERY_GetDeviceType(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
									 XDEVMAN_PHYSICAL_DEVICE_TYPE* pPDeviceType);
/*!<
  \Description: 
  \Parameters: 
      \- hPDevice : physical device handle
      \- pPDeviceType : pointer to physical device type
  \Returns: X_OK if succeeded
			XDEVMAN_ERR_INVALID_PARAM if invalid parameter was supplied to 
			the function
			XDEVMAN_ERR_NOT_FOUND if a wrong hPDevice was supplied to the 
			function or device was removed already and deleted from the list
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEV_DISCOVERY_GetDeviceInfo(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
									 XBOOL* pIsExtraInfoValid,
									 XDEVMAN_PHYSICAL_DEVICE_SPECIFIC_INFO* pExtraInfo,
									 XDEVMAN_PHYSICAL_DEVICE_UNION* pPDeviceInfo);
/*!<
  \Description: 
  \Parameters: 
      \- hPDevice : 
      \- pPDeviceInfo : 
  \Returns: X_OK if succeeded
			XDEVMAN_ERR_INVALID_PARAM if invalid parameter was supplied to 
			the function
			XDEVMAN_ERR_NOT_FOUND if a wrong hPDevice was supplied to the 
			function or device was removed already and deleted from the list
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEV_DISCOVERY_GetLogicalDevices(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
										 XDEV_DISCOVERY_LOGICAL_DEVICE * pDevices, 
										 int* pDevicesNumber);
/*!<
  \Description: Returns information about all the logical devices related to 
				the given physical device. 
  \Parameters: 
      \- hPDevice : 
      \- pDevices : 
      \- pDevicesNumber : 
  \Returns: X_OK if succeeded
			XDEVMAN_ERR_INVALID_PARAM if invalid parameter was supplied to 
			the function
			XDEVMAN_ERR_NOT_FOUND if a wrong hPDevice was supplied to the 
			function or device was removed already and deleted from the list
\*===========================================================================*/

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#if (defined XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND || defined ENABLE_EXT2_FOR_DVRLITE)

XSTATUS XDEV_DISCOVERY_ResetCachePartitionInfo ( XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice );

#endif
#endif


/*!<
  \Description: To reset discoveredPartitions array.

  \Parameters: 
      \- hPDevice : physical device handle
      \Returns: X_OK if succeeded
			XDEVMAN_ERR_INVALID_PARAM if invalid parameter was supplied to 
			the function
			XDEVMAN_ERR_NOT_FOUND if a wrong hPDevice was supplied to the 
			function or device was removed already and deleted from the list
  
===========================================================================*/


#endif /*_XDEV_DISCOVERY_H_*/

