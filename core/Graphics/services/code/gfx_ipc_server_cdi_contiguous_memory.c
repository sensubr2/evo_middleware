/* ******************************************************************************************
*  Copyright (c) 2013  : Cisco Video Technologies India Private Limited.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Private Limited, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name      : gfx_ipc_server_cdi_contiguous_memory.c
*  Description    : Graphics Contiguous memory device controls.      
*  Assumption   :   
*  Author          : Toshiba R
*  Module/Component: Graphics
*  Date            : 5-04-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <string.h> /*memset*/
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/  /*off_t*/
#include <errno.h>    /*off_t*/
#include "contiguousmemory.h"

#include "type.h"
#include "apitype.h" 
#include "davinciheap.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "plane.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"

#include "gfx_clientapi.h"
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#include "gfx_ipc_types.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_server_client_manager.h"
#include "gfx_ipc_server_gralloc.h"
#include "gfx_ipc_server_cdi_contiguous_memory.h"
#include "davinciapi_type.h"

#include "gfx_ipc_server_config.h"

uint32_t getUniqueRegionID(void)
{
    static uint32_t id = 1;
    id ++;
    return id;
}

int32_t CMD_getCMDDeviceInstance(int cmd_fd, DeviceInstance *deviceInstance)
{
    int32_t status = 0;
    status = IOCTL(cmd_fd, CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE, deviceInstance);
    if (status != 0)
    {
        DBG((CVR_FRQ, MOD_SRV, "CMD_getCMDDeviceInstance status is %d errno is %d\n",status,errno));
    }  
    return status;
}

uint32_t CMD_createRegion(int size, off_t offset ,int fd_cmd)
{
    uint32_t regionID = 0;
    int32_t status = 0;     
    ContiguousMemoryCreateRegion cdiRegionParams = {0}; /* cdi structure for ioctl CREATE REGION */

    regionID = getUniqueRegionID();      /* Region Creation parameters */
    cdiRegionParams.regionID = regionID;    
    cdiRegionParams.length = size + (PAGESIZE - (size%PAGESIZE));
    cdiRegionParams.offset = offset;  

    DBG((CVR_FRQ, MOD_SRV, "CONTIGUOUS_MEMORY_CREATE_REGION fd_cmd:%p, ID:%d, len:0x%x, offset:0x%x \n", fd_cmd, cdiRegionParams.regionID, cdiRegionParams.length, cdiRegionParams.offset));
    status = IOCTL(fd_cmd, CONTIGUOUS_MEMORY_CREATE_REGION, &cdiRegionParams); 

    if (status != 0)
    {
        regionID = 0;
        DBG((CVR_FRQ, MOD_SRV, "CMD_createRegion: Failed status is %d errno is %d\n",status,errno));
    }
    return regionID;
}

int32_t CMD_destroyRegion(int fd_cmd, uint32_t regionID)
{
    int32_t status = 0;

    status = IOCTL(fd_cmd, CONTIGUOUS_MEMORY_DESTROY_REGION, &regionID);

    if (status != 0)
    {
        DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_free CONTIGUOUS_MEMORY_DESTROY_REGION failed:%d errno is %d\n", status, errno));
        
    }
    return status;

}


