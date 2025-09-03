 /*****************************************************************************

*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  Fusion 1 (F1)
*  Task/Module Name         :  HDI to CDI Conversion Layer
*  File Name                :  osw_partition.c
*  Author                   :  nagarajh
*  Originated               :  30/May/2013
*
******************************************************************************/

/*
    CQ=>ULive01721808-interface for internal storage partition support CI_349 , CI_353, CI_358
    CQ=>ULive01731158-[CI] STB crashes on bringing up the latest enppb5 (tatasky) image.(EVO_22.01.12) - vCI_352
    CQ=>ULive01738439-Warning removal CI_368
    CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_501
    
*/



#ifdef STBS
#include <stdio.h>                /* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */
#endif


#include <stdbool.h>
#include "osw_iface.h"
#include "osw_pnp.h"
#include "nds/xstore.h"
#include "common.h"
#include "ucos.h"
#include "drvinit.h"
#include "shim_debug.h"




OS_EVENT *partition_sem=NULL;
OSW_STATUS OSW_StorePartitionInit(void)
{
#if defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)||defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    
	if ( NULL == partition_sem )
	{
    partition_sem = OSSemCreate(1);
	}
    if(partition_sem==NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Semaphore creation failed");
        return OSW_NOT_OK;
    }    
    
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Sucess");   
    return OK;
#else
    USB_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Feature not Required, returning success");    
    return OK;
#endif    
}


 OSW_STATUS OSW_StoreGetDevInfo(OSW_STORAGE_PARTITION_DEV_TYPE dev_type,uint8_t *count, OSW_STORAGE_PARTITION_DEV_INFO * dev)
{

#if defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)||defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)
   	uint32_t  num_drives = 0; 
   	UBYTE err=OS_NO_ERR; 
   	int32_t ret_val = 0; 
   	uint32_t i=0;	 
   	uint32_t dev_no=0; 
   	XStoreDeviceInfo xdevInfo; 
	


	if((count==NULL)&&(dev==NULL))
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameters");       
		return OSW_NOT_OK;		
	}
	
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Number of  Max devices is %u",*count);   	

	xdevInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH); 
   	xdevInfo.device.length = NDS_MAX_DEV_LENGTH; 
   

    OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
        return OSW_NOT_OK;
    }
    ret_val=xstore_get_num_devices((uint32_t * const)&num_drives);
    if(ret_val==-1)
    {        
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_num_devices failed errno:%d",errno);                        
        OSSemPost(partition_sem);
        return OSW_NOT_OK;
    }

	USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of drives is  %d ",num_drives);

	for(i=0;i<num_drives;i++)
	{
		ret_val= xstore_get_device_info_by_num(i,&xdevInfo);
		if(ret_val==-1)
		{		
		       USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_device_info_by_num failed errno:%d",errno);                        
		       OSSemPost(partition_sem);
			return OSW_NOT_OK;
		}
		if(dev_type==OSW_PARTITION_DEV_TYPE_MSD)
		{
			if(xdevInfo.deviceType == XSTORE_STORAGE_TYPE_NVRAM)
			{
				continue;
			}
			else
			{				
				strcpy(dev[dev_no].name,xdevInfo.device.name);
				USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," device name is %s",dev[dev_no].name);	
				dev_no++;
			}
		}
		else if(dev_type == OSW_PARTITION_DEV_TYPE_ALL)
		{
			strcpy(dev[dev_no].name,xdevInfo.device.name);
			USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," device name is %s",dev[dev_no].name);	
			dev_no++;
		}

	}
    	OSSemPost(partition_sem);
	*count = num_drives;
	
	USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Total Number of devices is %d",*count);	
	

    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");    	
	return OK;
#else
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");	
	return OSW_NOT_OK;
#endif	
}

OSW_STATUS SHIMStoreGetNumberOfDevices(uint32_t * const numDrives)
{

#if defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)||defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)
	int32_t ret_val = 0;	
	
		USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    
	if(numDrives==NULL)
	{		
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                        
		return OSW_PARAMETER_ERROR;
	}

	ret_val=xstore_get_num_devices(numDrives);
	if(ret_val==-1)
	{		
	   	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_num_devices failed errno:%d",errno);     
		return OSW_NOT_OK;
	}
	USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of drives is %d",*numDrives);

	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");        
	return OK;
#else
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;
#endif    
}


OSW_STATUS SHIMStoreGetDeviceInfoByIndex(const uint32_t val,
                                      OSW_STORAGE_DEVICE_INFO * const deviceInfo)
{
    
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)||defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)
	int32_t ret_val = 0;
	

	XStoreDeviceInfo xdevInfo;
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");
	if(deviceInfo==NULL)
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                        
		return OSW_PARAMETER_ERROR;
	}

	xdevInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
	xdevInfo.device.length = NDS_MAX_DEV_LENGTH;
	ret_val= xstore_get_device_info_by_num(val,&xdevInfo);
	if(ret_val==-1)
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_device_info_by_num failed errno:%d",errno);                        
		return OSW_NOT_OK;
	}	


	strcpy(deviceInfo->device.name,xdevInfo.device.name);
	deviceInfo->device.length     = xdevInfo.device.length;
	deviceInfo->features         = xdevInfo.features;
	deviceInfo->powerState    = xdevInfo.powerState;
	deviceInfo->sectorCount    = xdevInfo.sectorCount;
	deviceInfo->sectorSize    = xdevInfo.sectorSize;
	deviceInfo->deviceType = xdevInfo.deviceType;

	USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," sectorCount:%llu device:%s  sectorSize:%d deviceType:%d features:%d powerState:%d",
	    deviceInfo->sectorCount,deviceInfo->device.name, deviceInfo->sectorSize,
	    deviceInfo->deviceType,deviceInfo->features,deviceInfo->powerState);

	free(xdevInfo.device.name);

	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");        
	return OSW_OK;    
#else
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;
#endif
    
}


OSW_STATUS OSW_StoreGetDeviceInfoByName(const SHIMDeviceName deviceName,
                                      OSW_STORAGE_DEVICE_INFO * const deviceInfo)
{
#if defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)||defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)
	int retval=0;
	UBYTE err=OS_NO_ERR;
	DeviceName cdi_deviceName;
	XStoreDeviceInfo xdevInfo;

	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Device Name is %s",deviceName.name);
	if((deviceInfo==NULL)||(deviceName.name==NULL))
	{       
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                        
		return OSW_PARAMETER_ERROR;
	}
	cdi_deviceName.name    = (char *)deviceName.name;
	cdi_deviceName.length   = deviceName.length;
	xdevInfo.device.name    = (char *)malloc(NDS_MAX_DEV_LENGTH);
	xdevInfo.device.length   = NDS_MAX_DEV_LENGTH;

	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");        
		return OSW_NOT_OK;
	}
	   retval  = xstore_get_device_info_by_name(cdi_deviceName,&xdevInfo);
	if(retval==-1)
	{       
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_device_info_by_name failed errno:%d",errno);                         
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}    
	OSSemPost(partition_sem);
	strcpy(deviceInfo->device.name,xdevInfo.device.name);
	deviceInfo->device.length     = xdevInfo.device.length;
	deviceInfo->features         = xdevInfo.features;
	deviceInfo->powerState        = xdevInfo.powerState;
	deviceInfo->sectorCount        = xdevInfo.sectorCount;
	deviceInfo->sectorSize        = xdevInfo.sectorSize;
	deviceInfo->deviceType = xdevInfo.deviceType;

	USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," sectorCount:%llu device:%s  sectorSize:%d deviceType:%d features:%d powerState:%d",
	deviceInfo->sectorCount,deviceInfo->device.name, deviceInfo->sectorSize,
	deviceInfo->deviceType,deviceInfo->features,deviceInfo->powerState);

	free(xdevInfo.device.name);

	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");    
	return OSW_OK;
#else    
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif    
}



OSW_STATUS OSW_StoreGetNumberOfPartitions(SHIMDeviceName deviceName, uint32_t * const numPartitions)
{
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
	DeviceName cdi_deviceName;
	int32_t ret_val=0;
	UBYTE err=OS_NO_ERR;

	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"deviceName is %s",deviceName.name);
	if((numPartitions==NULL)||(deviceName.name==NULL))
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                        
		return OSW_PARAMETER_ERROR;
	}
	cdi_deviceName.name     = (char *)deviceName.name;
	cdi_deviceName.length   = deviceName.length;

	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}   
	ret_val = xstore_get_num_partitions((const DeviceName)cdi_deviceName, numPartitions);
	if(ret_val==-1)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_num_partitions failed errno:%d",errno);                        
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}
	OSSemPost(partition_sem);
	USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of Partitions is %d",*numPartitions);        
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,""); 
	return OSW_OK;
#else    
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif        
}


OSW_STATUS OSW_StoreGetPartitionInfo(SHIMDeviceName deviceName,
                                  const uint32_t partitionNumber,
                                  OSW_STORAGE_PARTITION_INFO * const partitionInfo)
{
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)

    	int32_t retval=0;
	UBYTE err=OS_NO_ERR;
	DeviceName cdi_deviceName;
	XStorePartitionInfo xpartitionInfo={0};
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"deviceName is %s, partition number is %d",deviceName.name,partitionNumber);
	if((partitionInfo==NULL)||(deviceName.name==NULL))
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
		return OSW_PARAMETER_ERROR;
	}
	cdi_deviceName.name         = (char *)deviceName.name;
	cdi_deviceName.length       	 = deviceName.length;
	xpartitionInfo.device.name    = (char *)malloc(NDS_MAX_DEV_LENGTH);
	xpartitionInfo.device.length	  = NDS_MAX_DEV_LENGTH;
	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}    
	retval=xstore_get_partition_info((const DeviceName)cdi_deviceName,partitionNumber, &xpartitionInfo);    
	if(retval==-1)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_get_partition_info failed errno:%d",errno);                        
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}    
	OSSemPost(partition_sem);

	/*USB_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"partition_name:%s features:%d device:%s  numSectores:%llu filesystem_type:%d startSector:%llu",
	    partitionInfo->deviceName.name,partitionInfo->features,partitionInfo->numSectors, partitionInfo->type,partitionInfo->startSector);*/
	strcpy(partitionInfo->deviceName.name,xpartitionInfo.device.name);
	partitionInfo->deviceName.length    	= xpartitionInfo.device.length;
	partitionInfo->features             		= xpartitionInfo.features;
	partitionInfo->numSectors            		= xpartitionInfo.numSectors;
	partitionInfo->startSector            		= xpartitionInfo.startSector;
	partitionInfo->type                    		= xpartitionInfo.type;

	free(xpartitionInfo.device.name);
    
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,""); 
	return OSW_OK;
#else    
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif        
}


OSW_STATUS OSW_StoreStartPartitionSession(SHIMDeviceName deviceName, ShimStoragePartitionSessionId * const sessionId)
{
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
    	int32_t retval=0;
    	UBYTE err=OS_NO_ERR;
       DeviceName cdi_deviceName;

    	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"deviceName is %s",deviceName.name);
	if((sessionId==NULL)||(deviceName.name==NULL))
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
		return OSW_PARAMETER_ERROR;
	}    
	cdi_deviceName.name   = (char *)deviceName.name;
	cdi_deviceName.length   = deviceName.length;
	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}          
    	retval  =   xstore_start_partition_session((const DeviceName)cdi_deviceName,(XStorePartitionSessionId *)sessionId);
	if(retval==-1)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_start_partition_session failed errno:%d",errno);                        
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}
   	OSSemPost(partition_sem);
    	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"sessionId is %d",(*sessionId));
    	return OSW_OK;
#else    
    	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
    	return OSW_NOT_OK;    
#endif        
}


OSW_STATUS OSW_StoreCreatePartition(const ShimStoragePartitionSessionId sessionId,
                                    OSW_STORAGE_PARTITION_INFO * const partition)
{ 
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
    int32_t retval=0;
    UBYTE err=OS_NO_ERR;
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    if(partition==NULL)
    {        
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
        return OSW_PARAMETER_ERROR;
    }
    OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
        return OSW_NOT_OK;
    }
    /*print the input values from partition
    xpartitionInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
    xpartitionInfo.device.length = NDS_MAX_DEV_LENGTH;
    memset(&xpartitionInfo ,0 ,sizeof(XStorePartitionInfo));
    xpartitionInfo.features        = partition->features;
    xpartitionInfo.numSectors     = partition->numSectors;
    xpartitionInfo.startSector     = partition->startSector;
    xpartitionInfo.type         = partition->type;
    */
    retval=xstore_create_partition(sessionId,(XStorePartitionInfo *)partition);
    if(retval==-1)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_create_partition failed errno:%d",errno);                        
            OSSemPost(partition_sem);
        return OSW_NOT_OK;
    }
    /*strncpy(partition->deviceName.name,&xpartitionInfo.device.name,sizeof(xpartitionInfo.device.length));
    partition->deviceName.length = xpartitionInfo.device.length;
    partition->numSectors = xpartitionInfo.numSectors;
    partition->startSector = xpartitionInfo.startSector;*/
    
    OSSemPost(partition_sem);
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
    return OSW_OK;
#else    
    USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
    return OSW_NOT_OK;    
#endif        
}    


OSW_STATUS OSW_StoreFinishPartitionSession(const ShimStoragePartitionSessionId sessionId,const int commit)
{
#if defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
    	int32_t retval=0;
    	UBYTE err=OS_NO_ERR;
        
    	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Session Id:%d , commit_val :%d ",commit);

	if(commit<0)
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
		return OSW_PARAMETER_ERROR;
	}    
	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}
    	retval=xstore_finish_partition_session(sessionId,commit);
    
	if(retval==-1)
	{	    
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_finish_partition_session failed errno:%d",errno);                        
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}    
	OSSemPost(partition_sem);
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
	return OSW_OK;
#else    
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif    

}


OSW_STATUS OSW_StoreDeletePartition(const ShimStoragePartitionSessionId sessionId,
                                    const OSW_STORAGE_PARTITION_INFO * const partition)
{
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)

	int32_t retval=0;
	UBYTE err=OS_NO_ERR;
	XStorePartitionInfo xpartitionInfo;
    
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    
	if(partition==NULL)
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
		return OSW_PARAMETER_ERROR;
	}
	xpartitionInfo.features             =     partition->features;
	xpartitionInfo.numSectors         =     partition->numSectors;
	xpartitionInfo.startSector        =     partition->startSector;
	xpartitionInfo.type                =     partition->type;
	xpartitionInfo.device.name         =     partition->deviceName.name;
	xpartitionInfo.device.length        =       partition->deviceName.length;
	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}
	retval=xstore_delete_partition(sessionId,&xpartitionInfo);

	if(retval==-1)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_delete_partition failed errno:%d",errno);                        
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}

	OSSemPost(partition_sem);
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
	return OSW_OK;
#else    
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif    

}


OSW_STATUS OSW_StoreMountPartition(const ShimStoragePartitionMountPoint mountPoint,
                               const OSW_STORAGE_PARTITION_INFO * const partition,
                               const uint32_t mountFlags,
                               const void * const mountData)
{
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
    
	int32_t retval=0;
	UBYTE err=OS_NO_ERR;
	XStorePartitionInfo xpartitionInfo;

	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    
	if((partition==NULL)||(mountPoint==NULL))
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
		return OSW_PARAMETER_ERROR;
	}
	xpartitionInfo.features             =     partition->features;
	xpartitionInfo.numSectors         =     partition->numSectors;
	xpartitionInfo.startSector        =     partition->startSector;
	xpartitionInfo.type                =     partition->type;
	xpartitionInfo.device.name         =     partition->deviceName.name;
	xpartitionInfo.device.length        =       partition->deviceName.length;
	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}
	retval=xstore_mount_partition(mountPoint,&xpartitionInfo,mountFlags, mountData);

	if(retval==-1)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_mount_partition failed errno:%d",errno);                        
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}
    
	OSSemPost(partition_sem);
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
	return OSW_OK;
#else    
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif        
}



OSW_STATUS OSW_StoreUnmountPartition(const ShimStoragePartitionMountPoint mountPoint,const uint32_t unmountFlags)
{
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)

	int32_t retval=0;
	UBYTE err=OS_NO_ERR;

	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    
	if(mountPoint==NULL)
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
		return OSW_PARAMETER_ERROR;
	}

	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}
	retval=xstore_unmount_partition(mountPoint,unmountFlags);

	if(retval==-1)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_unmount_partition failed errno:%d",errno);                        
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}    
	OSSemPost(partition_sem);
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
	return OSW_OK;
#else    
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif        
    
}


OSW_STATUS OSW_StoreFormatPartition(const OSW_STORAGE_PARTITION_INFO * const partition,const void * const fsData)
{
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)

	int32_t retval=0;
	UBYTE err=OS_NO_ERR;
	XStorePartitionInfo xpartitionInfo;

	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");      
	if((partition==NULL)||(fsData==NULL))
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
		return OSW_PARAMETER_ERROR;
	}
	xpartitionInfo.features             =    partition->features;
	xpartitionInfo.numSectors        =    partition->numSectors;
	xpartitionInfo.startSector        =    partition->startSector;
	xpartitionInfo.type                 =    partition->type;
	xpartitionInfo.device.name        =    partition->deviceName.name;
	xpartitionInfo.device.length        =    partition->deviceName.length;

	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}
	retval=xstore_format_partition(&xpartitionInfo,fsData);

	if(retval==-1)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_format_partition failed errno:%d",errno);                        
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}

	OSSemPost(partition_sem);
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
	return OSW_OK;
#else    
    	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif        
}


OSW_STATUS OSW_StoreCheckPartition(const OSW_STORAGE_PARTITION_INFO * const partition,const uint32_t checkFlags)
{
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
    
	int32_t retval=0;
	UBYTE err=OS_NO_ERR;
	XStorePartitionInfo xpartitionInfo;
	
	if(partition==NULL)
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
		return OSW_PARAMETER_ERROR;
	}
	xpartitionInfo.features             =     partition->features;
	xpartitionInfo.numSectors         =     partition->numSectors;
	xpartitionInfo.startSector        =     partition->startSector;
	xpartitionInfo.type                =     partition->type;
	xpartitionInfo.device.name         =     partition->deviceName.name;
	xpartitionInfo.device.length        =       partition->deviceName.length;
	OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}
	retval=xstore_check_partition(&xpartitionInfo,checkFlags);

	if(retval==-1)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_check_partition failed errno:%d",errno);                        
		OSSemPost(partition_sem);
		return OSW_NOT_OK;
	}

	OSSemPost(partition_sem);
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
	return OSW_OK;
#else    
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif        

}


OSW_STATUS OSW_StoreGetDeviceGeometry(SHIMDeviceName deviceName, OSW_STORAGE_DEVICE_GEOMETRY * const geometry)
{
#if defined( SHIM_CONFIG_INTERNAL_HDD_NOTIFY)||defined(SHIM_ESATA_SUPPORT)||defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)
        DeviceName cdi_deviceName;
        int32_t    ret_val=0;
        UBYTE      err=OS_NO_ERR;
        XStoreDeviceGeometry xgeometry={0};

        USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"deviceName is %s",deviceName.name);

        if((geometry==NULL)||(deviceName.name==NULL))
        { 
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter"); 
            return OSW_PARAMETER_ERROR;
        }



        cdi_deviceName.name   = (char *)deviceName.name;
        cdi_deviceName.length = deviceName.length;

        OSSemPend(partition_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
            return OSW_NOT_OK;
        }
        ret_val = xstore_get_device_geometry((const DeviceName)cdi_deviceName, &xgeometry);
        if(ret_val==-1)
        {
            USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSW_StoreGetDeviceGeometry failed errno:%d",errno);    
            OSSemPost(partition_sem);
            return OSW_NOT_OK;
        }
        OSSemPost(partition_sem);

        geometry->heads = xgeometry.heads;
        geometry->sectors = xgeometry.sectors;
        geometry->cylinders = xgeometry.cylinders;

        USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,""); 
        return OSW_OK;
#else    
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");	 
        return OSW_NOT_OK;  
#endif        
}

