/* ******************************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : gfx_ipc_client_memory.c
*  Description     : Graphics client CMMmapper Operations. 
*  Assumption     :   
*  Author            : 
*  Module/Component: Graphics
*  Date            : 26-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <stdio.h>
#include <stddef.h>
#include <unistd.h>
#include <string.h>     /* memset */
#include <fcntl.h>
#include <errno.h>
#include <sys/mman.h>   
#include <sys/ioctl.h>
#include "cmmapper.h"
#include <inttypes.h>
#include <common.h>
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include <xegl.h>
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#include "gfx_ipc_client_config.h"
#include "gfx_ipc_client_debug.h"
#include "gfx_clientapi.h"
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "gfx_ipc_msg_id.h"
#include "gfx_ipc_client.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_client_mgmt.h"
#include "gfx_ipc_client_memory.h"

#define CM_MAPPER_PATH "/dev/nds/cmmapper"



#define IOCTL(x, fn, z) ioctl(x, fn, z); CLIENT_DBG(( "ioctl: (%d, %s:0x%08X, %p)", x, #fn, fn, z));

#define CDI_CMMAPPER_ID 'e'

int32_t openAndConfigureCMMapperDevice(int32_t size, uint32_t regionID, DeviceInstance deviceInstance, int memoryType, void **pointer, int *mapperFD)
{

    int32_t status = CLIENT_ERROR_OK;
    void *pointer_local = NULL;
    CMMapperConfigure cmmapperConfigurations = {0};
    int f_fd_cmm = -1; 

    f_fd_cmm = open(CM_MAPPER_PATH, O_RDWR); 
    *mapperFD = f_fd_cmm;
    if (f_fd_cmm == -1)
    {
        CLIENT_DBG(("CLIENT_AllocateContiguousMemory::Open CMMapper device failed "));
        return CLIENT_ERROR_UNKNOWN;    
    }
    
    /*Configure CMM */
    cmmapperConfigurations.deviceInstance = deviceInstance;
    cmmapperConfigurations.regionID = (uint32_t)regionID;
    cmmapperConfigurations.length = (size_t)size;
    cmmapperConfigurations.memoryType = (uint32_t)memoryType;  

    CLIENT_DBG(("CLIENT_AllocateContiguousMemory :regionID = %d size = %d mapper fd = %d \n", regionID, size, f_fd_cmm));

    status = IOCTL(f_fd_cmm, CM_MAPPER_CONFIGURE, &cmmapperConfigurations);
    if (status != 0)
    {
        CLIENT_DBG(("CLIENT_AllocateContiguousMemory CM_MAPPER_CONFIGURE status = %d errno = %d \n",status, errno));
        return CLIENT_ERROR_UNKNOWN;
    }

    pointer_local = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, f_fd_cmm, 0);   //TODO:check processId & offset

    if (pointer_local != MAP_FAILED)
    {
        *pointer = pointer_local;
    }
    else
    {
        *pointer = NULL;
         status = CLIENT_ERROR_UNKNOWN;
    }

    CLIENT_DBG(("Allocated Pointer through CM Mapper: %p \n", *pointer));

    return status;

}

static int32_t closeCMMapperDevice(void *mem, int32_t length, int mapperFD)
{
    int32_t status = CLIENT_ERROR_OK;
    status = msync(mem, (size_t)length, MS_SYNC);
    if (status != CLIENT_ERROR_OK)
    {
        goto exit;         
        CLIENT_DBG(("closeCMMapperDevice:msync Failed status = %d ", status));        
    }
    status = munmap(mem, (size_t)length);
    if (status != CLIENT_ERROR_OK)
    {
        goto exit;         
        CLIENT_DBG(("closeCMMapperDevice:munmap Failed status = %d ", status));        
    }
   status = close(mapperFD); 
    
    if (status != 0)
    {
        CLIENT_DBG(("closeCMMapperDevice mem:%p, len:0x%x - %s errno:%d\n", mem, length, (status == 0)?"SUCCESS":"FAILED", errno));
        goto exit;
    }
    
    exit:
    return status;
}

#ifndef  GFX_SERVER_TEST_RUN
/* clientContext shall be ignored if type is not CONTEXT */
int32_t GFXClient_createRegion(int32_t clientID, int32_t size, int32_t regionID, int32_t type, DeviceInstance deviceInstance, void **outputPointer, ClientGraphicsContext *clientContext)
{
    ClientCMRegion *clientRegion = NULL;
    GFXClient *Connection = NULL;
    uint32_t memoryType = CM_MAPPER_TYPE_CACHED;
    void *pointer = NULL;
    int32_t status = CLIENT_ERROR_UNKNOWN;
    int mapperFD = 0;
    Connection = getGFXClientNode(clientID);
    if (Connection == NULL)
    {
        CLIENT_DBG(("GFXClient_createRegion:Wrong"));
        goto exit;
    }

    CLIENT_DBG(("GFXClient_createRegion: clientID:%d, size:%d, regionID:%d", clientID, size, regionID));
    status = openAndConfigureCMMapperDevice(size, regionID, deviceInstance, memoryType, &pointer, &mapperFD);
    
    if (status != CLIENT_ERROR_OK) 
    {
        CLIENT_DBG(("GFXClient_createRegion: open and configure CMM failed - %d \n",status));
        goto exit;
    }

    if (pointer == NULL)
    {
        goto exit;
    }
    clientRegion = Connection->pf_allocate(sizeof(*clientRegion));  
    memset((void *)clientRegion, 0, (size_t)sizeof(*clientRegion));
    if (clientRegion == NULL)
    {
        status = CLIENT_ERROR_OUT_OF_MEMORY;
        goto exit;
    }
    
    clientRegion->type = type; 
    clientRegion->regionID = regionID;
    clientRegion->deviceInstance = deviceInstance;
    clientRegion->length = size;
    clientRegion->pointerStart = pointer;
    clientRegion->pointerEnd = (void *)((uint8_t *)clientRegion->pointerStart + clientRegion->length - 1);
    clientRegion->mapperFD = mapperFD;

    if (type == GFX_REGION_TYPE_CONTEXT)
    {
        clientRegion->data.gc = *clientContext;
    }

    status = GFXClient_attachRegion(clientID, clientRegion);
    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("GFXClient_createRegion:  FATAL - could not be added to the Client List\n"));       
    }

    exit:
    *outputPointer = pointer;
    return status;
}

int32_t GFXClient_destroyRegion(int32_t clientID, void *pointerStart, uint32_t *regionID /* OUTPUT */)
{
    int32_t status = CLIENT_ERROR_OK;
    ClientCMRegion *region = NULL;
    GFXClient *Connection = NULL;
    Connection = getGFXClientNode(clientID);
    if (Connection == NULL)
    {
        CLIENT_DBG(("GFXClient_destroyRegion:Wrong"));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit;
        
    }

    region  = GFXClient_detachRegion(clientID, pointerStart);
    *regionID = (uint32_t)region->regionID;
    status = closeCMMapperDevice(pointerStart, region->length, region->mapperFD); /* TODO: Unmap and close the device - analysis required */
    Connection->pf_free(region);
    region = NULL;

    exit:
    return status;
}
#endif 

