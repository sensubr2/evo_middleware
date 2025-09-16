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

#ifndef _XDEVMAN_INT_H_
#define _XDEVMAN_INT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifdef XDEVMAN_LABRAT_BUILD
#include "x37_xdevman.h"
#else
#include "xtv1_037.h"
#endif
#include "xtvser_common.h"

/* project include files */
#include "xdevman_xtv.h"
#include "xdev_PD_mass_storage_def.h"
#include "xdev_LD_exp_disk_def.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#if defined XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define XDEVMAN_TASK_MAX_MSGS_IN_QUEUE   64
#define XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES 1
#define XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES 1
#else
#define XDEVMAN_TASK_MAX_MSGS_IN_QUEUE   32
#endif /*XTVSER_CONFIG_PROJECT_FOXTEL*/
#elif defined XTVSER_CONFIG_PROJECT_MOR
#define XDEVMAN_TASK_MAX_MSGS_IN_QUEUE   64
#define XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES 2
#define XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES 2
#else
#error "INVALID CONFIG CHOSEN.Must Be XTVSER_CONFIG_PROJECT_MOR or XTVSER_CONFIG_MW_OPENTV"
#endif /* XTVSER_CONFIG_MW_OPENTV */

#define XDEVMAN_MAX_USERS  23

#define XDEVMAN_MAX_LETTERS 26

#ifdef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER

#ifdef XTVSER_FEATURE_HDD_EXTENDER 
#define XDEVMAN_START_LETTER 1
#else 
#define XDEVMAN_START_LETTER 0
#endif

#else
/*Currently A: is reserved for internal disk, so start from 1 not from 0 */
#define XDEVMAN_START_LETTER 1

//#define XDEVMAN_INTERNAL_DISK_HANDLE 0
#endif /*XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER*/

#define X_IS_ERR(s)						((s & 0x8000) != 0)

#define XDEVMAN_MOUNT_POINT_LENGTH  		( 16 )

#ifdef XTVSER_ENABLE_PARTITION_MGMT
#define XDEVMAN_PARTITIONS_PER_PHY_DEVICE 	(  4 )
#define XDEVMAN_MAX_PARTITIONS 	 	( XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES *\
											XDEVMAN_PARTITIONS_PER_PHY_DEVICE )
#endif /*XTVSER_ENABLE_PARTITION_MGMT*/


typedef union XDEVMAN_PHYSICAL_DEVICE_UNION_
{
	XDEVMAN_PHYSICAL_DEVICE_MASS_STORAGE massStorage;
} XDEVMAN_PHYSICAL_DEVICE_UNION;

typedef union _XDEVMAN_LOGICAL_DEVICE_UNION
{
	XDEVMAN_LOGICAL_DEVICE_EXPANSION_DISK expansionDisk;
}XDEVMAN_LOGICAL_DEVICE_UNION;

typedef struct _XDEVMAN_LOGICAL_DEVICE
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice;
	XDEVMAN_LOGICAL_DEVICE_TYPE deviceType;
	XBOOL bStopped;
	XULONG nCapabilitiesFlags;
	XSTATUS nLastErrorStatus; 
	XBOOL bErrorReported;
	XDEVMAN_DEVICE_NEED pDeviceNeed[XDEVMAN_MAX_USERS];
	XBOOL bNeedChangeRequested[XDEVMAN_MAX_USERS];
	XDEVMAN_LOGICAL_DEVICE_UNION device;
	XDEVMAN_FILE_SYSTEM_TYPE logDevFsType;
    XBOOL      bIsForeignFormat; /*this means throw forign disk notification
                                        without trying to mount*/  
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT  
    XULONG     nSharing_STBs_Count;
    XBOOL      bIsNewStb;
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
}XDEVMAN_LOGICAL_DEVICE;

typedef struct _XDEVMAN_PHYSICAL_DEVICE
{
	XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice;
	XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType;
	XBOOL isExtraInfoValid;
	XDEVMAN_PHYSICAL_DEVICE_SPECIFIC_INFO extraInfo;
	XDEVMAN_PHYSICAL_DEVICE_UNION deviceInfo;
	XDEVMAN_POWER_STATE powerState;
	XBOOL isPermissionExpected;
	XBOOL isPrepareDisconnection;
	XDEVMAN_LOGICAL_DEVICE pLogicalDevices[XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES];
}XDEVMAN_PHYSICAL_DEVICE;

typedef enum _XDEVMAN_MESSAGE_CLASS
{
	E_XDEVMAN_MESSAGE_CLASS_NONE,
	E_XDEVMAN_MESSAGE_CLASS_TASK,
	E_XDEVMAN_MESSAGE_CLASS_MANAGER,
	E_XDEVMAN_MESSAGE_CLASS_DISCOVERY,
	E_XDEVMAN_MESSAGE_CLASS_LOGICAL_DEVICE,
	E_XDEVMAN_MESSAGE_CLASS_PHYSICAL_DEVICE,

	E_XDEVMAN_MESSAGE_CLASS_LAST
}XDEVMAN_MESSAGE_CLASS;

typedef enum _XDEVMAN_MESSAGE
{
	E_XDEVMAN_MESSAGE_NONE,
	E_XDEVMAN_MESSAGE_DEVICE_CONNECTED,
	E_XDEVMAN_MESSAGE_DEVICE_DISCONNECTED,
	E_XDEVMAN_MESSAGE_DEVICE_NEED_CHANGE,
	E_XDEVMAN_MESSAGE_DEVICE_POWER_CHANGE,
	E_XDEVMAN_MESSAGE_DEVICE_ACTIVATION_STATE_CHANGE,
	E_XDEVMAN_MESSAGE_DEVICE_TERMINATED,
	E_XDEVMAN_MESSAGE_CHECK_QUEUE,
	E_XDEVMAN_MESSAGE_DEVICE_PERMITTED,
	E_XDEVMAN_MESSAGE_DEVICE_FORBIDDEN,
	E_XDEVMAN_MESSAGE_SEND_NOTIFICATION,
	E_XDEVMAN_MESSAGE_POWER_CHANGE_REQUESTED,
	E_XDEVMAN_MESSAGE_POWER_OFF_IMMEDIATELY,/*For Passive standby suspend need to power off device immediately without checking client's power need*/

	E_XDEVMAN_MESSAGE_LAST
}XDEVMAN_MESSAGE;

typedef enum _XDEVMAN_LOGICAL_DEVICE_MESSAGE
{
	XDEVMAN_LOGICAL_DEVICE_MESSAGE_NONE = 0,
	XDEVMAN_LOGICAL_DEVICE_MESSAGE_COMMON_START = 1,
	XDEVMAN_LOGICAL_DEVICE_MESSAGE_COMMON_END = 100,
	XDEVMAN_LOGICAL_DEVICE_MESSAGE_EXP_DISK_START = 101,
	XDEVMAN_LOGICAL_DEVICE_MESSAGE_EXP_DISK_END = 120,

	XDEVMAN_LOGICAL_DEVICE_MESSAGE_LAST
}XDEVMAN_LOGICAL_DEVICE_MESSAGE;

typedef enum _XDEVMAN_PHYSICAL_DEVICE_MESSAGE
{
	XDEVMAN_PHYSICAL_DEVICE_MESSAGE_NONE,
	XDEVMAN_PHYSICAL_DEVICE_MESSAGE_FSM,

	XDEVMAN_PHYSICAL_DEVICE_MESSAGE_LAST
}XDEVMAN_PHYSICAL_DEVICE_MESSAGE;

#if defined( XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)||defined(XTVSER_ENABLE_PARTITION_MGMT)
typedef struct XDEV_DISCOVERY_PARTITION_INFO__
{
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phyDeviceHandle;
	XDEVMAN_FILE_SYSTEM_TYPE fileSysType;
	XDEVMAN_MASS_STORAGE_MEDIA_TYPE mediaType;
	XULONG partitionIndex;
	XUCHAR phyDeviceName[XDEV_DEVICE_NAME_LENGTH];	
	XUCHAR logicalDeviceName[XDEV_DEVICE_NAME_LENGTH];
	XUCHAR mountPoint[XDEVMAN_MOUNT_POINT_LENGTH];
	XULONG sectorSizeInBytes;
	XULONG nNumberSectorsHi;
	XULONG nNumberSectorsLow;	
    XUCHAR isValid;
	XUCHAR unUsedBytes[3];
} XDEV_DISCOVERY_PARTITION_INFO;
#endif /*XTVSER_ENABLE_PARTITION_MGMT*/

typedef void (*XDEVMAN_PowerChangeNotifyFunc)(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
											  XUSHORT oldState, 
											  XUSHORT newState,
											  XBOOL bSendToUsers);

typedef void (*XDEVMAN_StateChangeNotifyFunc)(XDEVMAN_LOGICAL_DEVICE* pLDevice,
											  XUSHORT oldState, 
											  XUSHORT newState,
											  XBOOL bSendToUsers);
typedef void (*XDEVMAN_NeedChangeNotifyFunc)(XDEVMAN_LOGICAL_DEVICE* pLDevice,
											 XUSHORT oldState, 
											 XUSHORT newState);



#define XDEVMAN_ERR_INIT_FAILURE		X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_INIT_FAILURE,"")
#define XDEVMAN_ERR_SYSTEM_FAILURE		X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_SYSTEM_FAILURE,"")
#define XDEVMAN_ERR_NOT_LOCKED			X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_NOT_LOCKED,"")
#define XDEVMAN_ERR_INCOMPATIBLE_DEVICE	X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_INCOMPATIBLE,"")
#define XDEVMAN_ERR_NO_FREE_ENTRY		X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_LIST_FULL,"")
#define XDEVMAN_ERR_TERMINATING			X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_IS_CLOSED,"")

#define XDEVMAN_WARN_NOT_RUNNING		X_WARN_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_NOT_RUNNING,"")
#define XDEVMAN_WARN_ALREADY_EXIST		X_WARN_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_PROGRAM_EXIST,"")

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XDEVMAN_Lock(XSTATUS* pStatus, XSTATUS* pCommonStatus);
/*!<
  \Description: 
  \Parameters: 
      \- pStatus : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  void XDEVMAN_Unlock(XSTATUS* pStatus);
/*!<
  \Description: 
  \Parameters: 
      \- pStatus : 
  \Returns: 
\*===========================================================================*/

PUBFUNC XSTATUS XDEVMAN_SendMessage(XMSG* msg);

#ifdef XTVSER_CONFIG_PROJECT_MOR	
PUBFUNC XSTATUS XDEVMAN_EXPANSION_DISK_GetExtendedError (
										XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
										XSTATUS last_operation_error,
										XSTATUS *extended_error_code );

PUBFUNC XSTATUS XDEVMAN_GetLogicalDevice(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
	XDEVMAN_PHYSICAL_DEVICE** ppPDevice, XDEVMAN_LOGICAL_DEVICE** ppLDevice);
PUBFUNC XSTATUS DEVICEMAN_GetPVRCapableDevInfo ( 
                                                                            XDEVMAN_PHYSICAL_DEVICE_INFO *phDeviceInfo, 
                                                                            XDEVMAN_LOGICAL_DEVICE_INFO *logDeviceInfo, 
                                                                            XUSHORT *logicalDevIndex);
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
PUBFUNC XSTATUS DEVICEMAN_UpdateLastHDDFormatTime ( void );
PUBFUNC XSTATUS XDEVMAN_RetrieveLastDiskSpinDownTime( XULONG device, void* last_DSD_time );
#endif  /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/
#endif /* XTVSER_CONFIG_PROJECT_MOR */

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
PUBFUNC XSTATUS XDEV_DISCOVERY_ResetLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice);
#endif
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)
PUBFUNC void XDEVMAN_InformDeviceConnection ( void );
PUBFUNC void XDEV_DISCOVERY_ResetDeviceEntries(void);
#endif
PUBFUNC XSTATUS XDEVMAN_XINIT_Entermode_Callback (XINIT_STATE xdev_xinit_state,XULONG user_data);
PUBFUNC void XDEVMAN_InformDeviceConnection ( void );

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
PUBFUNC XSTATUS XDEV_DISCOVERY_GetPartitions (  XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
												XUSHORT* noOfPartitions,  
												XDEV_DISCOVERY_PARTITION_INFO *partitionInfo);
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
#endif /*_XDEVMAN_INT_H_*/

