/*****************************************************************************\
Copyright (C) 2011  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================


\*****************************************************************************\
\Include files
\*****************************************************************************/


#include "xdebug_ng.h"
#include "sam.h"
#include "sam_common.h"
#include "sam_init.h"
#include "xporting.h"
#include "xtvfsapi.h"
#include "sam_config.h"
#include "sam_task.h"
#include "sam_version.h"
#include "sam_fs.h"
#include <string.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>


/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(SAM)
XDEBUG_DEFINE_FILE("sam_init.c",SAM)




/*****************************************************************************\
\Constants
\*****************************************************************************/


SAM_DEVICE_LIST deviceList[MAX_DEVICE_SUPPORTED];
extern void * s_FileSemaphore ;

/*****************************************************************************\
  \C API - Function bodies
\*****************************************************************************/
 
 /*****************************************************************************\
 \Functions bodies
 \*****************************************************************************/

/*
This function is added to support limited Exit mode when moving From PVR to LIVE mode.
1. It removes the XTVFS file System
2. Unitilize sam quota client
3. Unintialize the sam task
*/

PRVFUNC XSTATUS SAM_ExitMode(void)
{
	XDEBUG_DEFINE_FUNC(SAM_ExitMode)
	XLONG status = SAM_NOT_INITIALISED;

#ifndef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
		SAM_RemoveDevice (XTVFS_DEVICE_HANDLE);
#endif
#if defined (XTVSER_FEATURE_SAM_QUOTA_ONLY) || defined (XTVSER_FEATURE_SAM_TASK)
			status = SamQuotaOnlyExit();
			if( 0 != status )
			{	
				XDEBUG_LOW_REPORT_1(0u,"SAM Quota Exit failed Err:%d",status  );
			}
#endif
	return status;
}

/*===========================================================================*/
XSTATUS SAM_Terminate(void)
{
	XDEBUG_DEFINE_FUNC(SAM_Terminate)
	SAM_STATUS status;
	status = SAMTaskTerminate();
	if(status)
		{	
			return XSTATUS_ERROR;
		}
	return XSTATUS_OK;
}

/*===========================================================================*/

XSTATUS SAM_EnterMode( XSYSTEM_MODE_BITMASK mode, XSYSTEM_MODE_ACTION action )
{
	XDEBUG_DEFINE_FUNC(SAM_EnterMode)
	XLONG status = SAM_OK;
	static SAM_INIT_MODE sam_current_mode = SAM_INIT_MODE_INVALID;
	static XBOOL is_first_init = XFALSE;

	XDEBUG_APIENTER_0(0u,"Enter Sam");

	switch(sam_current_mode)
	{
		case SAM_INIT_MODE_INVALID:
#ifdef RUNTIME_XDEBUG_SUPPORT
			XDEBUG_REGISTER(SAM,XFALSE,FULL_DEBUG,SAM_VERSION,XDEBUG_UNIT_TEST_NONE);
#else
			XDEBUG_REGISTER(SAM,XTRUE,FULL_DEBUG,SAM_VERSION,XDEBUG_UNIT_TEST_NONE);
#endif
			if (( E_XMODE_LIVE == ( mode & (E_XMODE_LIVE))) && ( E_XMODE_ACTION_RUN == action )) 
			{
				/*To initialize the client*/		
				memset(&deviceList,0xFF,(MAX_DEVICE_SUPPORTED * sizeof(SAM_DEVICE_LIST))); /*TODO : this is a clean entry moving this elsewhere*/
				status = SAM_InternalInit( SAM_LIVE_MODE );
			    if( SAM_OK == status) {
					InitialiseSam ( );
					sam_current_mode = SAM_INIT_MODE_LIVE;
				}
			}
			break;
		case SAM_INIT_MODE_LIVE:		
#ifdef XTVSER_FEATURE_USE_TMPFS
                        if (( E_XMODE_PVR == ( mode & (E_XMODE_PVR))) && (E_XMODE_ACTION_PREPARE == action))
#else
                        if (( E_XMODE_PVR == ( mode & (E_XMODE_PVR))) && (E_XMODE_ACTION_RUN == action))
#endif
			{
				if(XFALSE == is_first_init)
				{
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_FEATURE_USE_TMPFS)
					status = X_NDS_OS_CreateSemaphore (&s_FileSemaphore, 1);

					if( SAM_OK  != status) 
						{
							XDEBUG_LOW_REPORT_0(0u,"!!! ExtentInit:NDS_OS_CreateSemaphore(s_FileSemaphore) failed !!!");
							status = SAM_NOT_INITIALISED;
						} 
					else
#endif

					{
						status = SAM_InternalInit( SAM_PVR_MODE );

						if( SAM_OK == status) 
						{ 		
						sam_current_mode = SAM_INIT_MODE_PVR;
						is_first_init = XTRUE;
						}
					}

				}
				else
				{
					status = SAM_InternalInit( SAM_LIMITED_INIT_MODE );
					if( SAM_OK == status) {		
						sam_current_mode = SAM_INIT_MODE_PVR;
					}
				}
			}
			break;
		case SAM_INIT_MODE_PVR :
			if (( E_XMODE_LIVE == ( mode & (E_XMODE_LIVE))) && ( E_XMODE_ACTION_RUN == action )) 
			{
				/*To uninitialized all the initialization happen during PVR mode but limited*/				
				status = SAM_ExitMode();
                if( SAM_OK == status) {
					sam_current_mode = SAM_INIT_MODE_LIVE;
				}
			}
			break;
		default :
			XDEBUG_LOW_REPORT_1(0u,"Improper state : %d",sam_current_mode);
			break;
	}
	XDEBUG_LOW_REPORT_3(0u,"mode requested = %d, action = %d, stat = %d", mode, action, status);
	return status;
}

/*===========================================================================*/

PUBFUNC XSTATUS SAM_AddDevice ( XDEVMAN_LOGICAL_DEVICE_HANDLE device_handle, XCHAR* mount_path, XDEVMAN_FILE_SYSTEM_TYPE file_system_type, XULONG capability)
{
	XDEBUG_DEFINE_FUNC(SAM_AddDevice)

	XLONG sam_status = X_ERROR;
	XLONG i = 0;

	CHECK_SAM_INIT("SAM_AddDevice")
		
	if(device_handle == XDEVMAN_ILLEGAL_HANDLE || NULL == mount_path || 0 == strlen((char *)mount_path) ) {
		XDEBUG_LOW_REPORT_0(0u, "Error Invalid input argument");
		return sam_status;
	}

	for(i=0 ; i < MAX_DEVICE_SUPPORTED ;i++)
	{
		if(deviceList[i].IsInitialised != XTRUE)
		{	
			deviceList[i].devicehandle = device_handle;
			strcpy((char *)deviceList[i].mountPath,(char *)mount_path);
			deviceList[i].caps = capability;
			
			if(file_system_type == XDEVMAN_FILE_SYSTEM_TYPE_XTVFS)
			{
				deviceList[i].FsType = XTVFS;
				deviceList[i].fsObject = SAM_XTVFS_OBJECT;
			}
			else if(file_system_type == XDEVMAN_FILE_SYSTEM_TYPE_EXT2 || file_system_type == XDEVMAN_FILE_SYSTEM_TYPE_EXT3 
					||file_system_type == XDEVMAN_FILE_SYSTEM_TYPE_EXT4 ||file_system_type == XDEVMAN_FILE_SYSTEM_TYPE_FAT32)
			{
				deviceList[i].FsType = LINUX;
				deviceList[i].fsObject = SAM_LINUX_OBJECT;
			}
			else
			{
				XDEBUG_LOW_REPORT_1(0u, "NON Supported File System Type = %d",file_system_type);
				sam_status = X_ERROR;
				break;
			}
			deviceList[i].IsInitialised = XTRUE;
			sam_status = XSTATUS_OK;
			break;
		}
	}
	
	return sam_status;
}
			
/*===========================================================================*/			
PUBFUNC XSTATUS SAM_RemoveDevice ( XDEVMAN_LOGICAL_DEVICE_HANDLE device_handle)
{
	XDEBUG_DEFINE_FUNC(SAM_RemoveDevice)

	XLONG sam_status = X_ERROR;

	XLONG i = 0;

	CHECK_SAM_INIT("SAM_RemoveDevice")
	
	if(device_handle == XDEVMAN_ILLEGAL_HANDLE  ) {
		XDEBUG_LOW_REPORT_0(0u, "Error Invalid input argument");
		return sam_status;
	}

	
	for(i =0 ; i < MAX_DEVICE_SUPPORTED ;i++)
	{
		if((deviceList[i].IsInitialised == XTRUE) && (deviceList[i].devicehandle == device_handle))
		{	
			deviceList[i].IsInitialised = XFALSE;
			deviceList[i].devicehandle = 0;
			strcpy((char *)deviceList[i].mountPath,"\0");
			deviceList[i].caps = 0;
			deviceList[i].FsType = NON_SUPPORTED_FILE_SYSTEM;
			deviceList[i].fsObject = SAM_INVALID_OBJECT;
			sam_status = XSTATUS_OK;
			break;
		}
	}
	return sam_status;	
}
