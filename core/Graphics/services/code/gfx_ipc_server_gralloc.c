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
*  File Name      : gfx_ipc_server_gralloc.c
*  Description    : Graphics memory services to clients in multiprocess environment.
*  Assumption   :
*  Author          : Toshiba R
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

#include <string.h> /*memset*/
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/  /*off_t*/
#include <errno.h>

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
#include "davinciapi_type.h"
#include "gfx_ipc_server_cdi_contiguous_memory.h"

static int f_fd_cmd = 0;

#define PAYLOAD_ERROR DBG((CVR_ERR, MOD_SRV, "Wrong Payload size is %d", payloadSize))
#define MAXIMUM_PLANE_NAME_SIZE 80

extern void* SHIM_getCMDStartAddress(void);
extern int SHIM_getContiguousMemoryDeviceFileDes(void);
static int32_t Server_CreateRegion(int32_t clientID,uint32_t *regionIDoutput, DeviceInstance *deviceInstanceOutput,int32_t type,
                             int32_t size, void *pointer, DAVINCI_MEM_HANDLE *bmhandle, void *planeID /*only 4 planes*/);
static int32_t server_DestroyRegion(int32_t clientID,uint32_t regionID,int32_t type, ServerCMRegion *region);


static off_t getOffset(void *allocatedMemory)
{
    static void *cmdStartAddressPointer;
#if defined(ANDROIDTV_SUPPORT_TEMP_FIX)
    /*
	 * In Android environment we don't require Graphics functionality,
	 * while doing cleanup activity this shall be rectified.
	 */
    return 0;
#else
    if (cmdStartAddressPointer == NULL)
    {
        cmdStartAddressPointer = SHIM_getCMDStartAddress(); /* To be implmented in SHIM */
        if (cmdStartAddressPointer == NULL)
        {
            DBG((CVR_FRQ, MOD_SRV, "Contig Memory was not initialized: SHIM_getCMDStartAddress - NULL\n"));
            return 0;
        }
    }
#endif
    return (char *)allocatedMemory - (char *)cmdStartAddressPointer;
}

int32_t GFXIPCServer_allocate(int32_t clientID, int32_t size, uint32_t *regionIDoutput, DeviceInstance *deviceInstanceoutput)
{
    int32_t status = CLIENT_ERROR_OK;
    DAVINCI_MEM_HANDLE *bmhandle = NULL;
    void *pointer = NULL;

    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_allocate entry\n"));
    if( size <= 0)
    {
        return CLIENT_ERROR_BAD_PARAM;
    }
    status = server_authorizeClient(clientID); // TODO:get IPCConnect and pass to ServerAttachCMRegion.
    if (status != CLIENT_ERROR_OK)
    {
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }

    bmhandle = daVinciHEAP_allocateMoveableBlock(size,DAVINCI_HEAP_USER_PLANE);
    if (bmhandle == NULL)
    {
        DBG((CVR_FTL, MOD_SRV, "FATAL - FAILED Out of CMM Memory - %d",size));
        return CLIENT_ERROR_OUT_OF_MEMORY;
    }

    pointer = daVinciHEAP_lock(bmhandle); /* permanent lock */

    if (pointer == NULL)
    {
        DBG((CVR_FTL, MOD_SRV, "FATAL - Could NOT lock CMM Memory - %d",size));
        status =  CLIENT_ERROR_UNKNOWN;
        goto exit_free_memory;
    }

#ifdef GRAPHICS_ALIGNMENT_PAGESIZE
    {
        uint32_t temp = (uint32_t) pointer;
        temp = temp + (GRAPHICS_ALIGNMENT_PAGESIZE - (temp % GRAPHICS_ALIGNMENT_PAGESIZE));
        pointer = (void*) temp;
    }
#endif

    status = Server_CreateRegion(clientID, regionIDoutput, deviceInstanceoutput, GFX_REGION_TYPE_CONTIG_MEMOYRY,
                             size, pointer, bmhandle, NULL);
    if (status != CLIENT_ERROR_OK)
    {
        DBG((CVR_FRQ, MOD_SRV, "CVR_ERR, MOD_SRV, GFXIPCServer_allocate :Server_CreateRegion Failed %d\n", status));
        goto exit_free_memory;
    }
    return status;

    exit_free_memory:
    if (pointer != NULL)
    {
        daVinciHEAP_unlock(bmhandle);
    }
    daVinciHEAP_releaseMoveableBlock(bmhandle);
    return status;

}

int32_t Server_CreateRegion(int32_t clientID,uint32_t *regionIDoutput, DeviceInstance *deviceInstanceOutput,int32_t type,
                             int32_t size, void *pointer, DAVINCI_MEM_HANDLE *bmhandle, void *planeID /*only 4 planes*/)
{
    uint32_t regionID = 0;
    ServerCMRegion region = {0};
    int32_t status = CLIENT_ERROR_OK;
    DBG((CVR_FRQ, MOD_SRV, "Server_CreateRegion Entry\n"));

#if defined(ANDROIDTV_SUPPORT_TEMP_FIX)
    /*
	 * In Android environment we don't require Graphics functionality,
	 * while doing cleanup activity this shall be rectified.
	 */
	status = CLIENT_ERROR_UNKNOWN;
	goto exit;
#else
    DBG((CVR_FRQ, MOD_SRV, "Server_CreateRegion - pointer at server: %p\n", pointer));
    f_fd_cmd = SHIM_getContiguousMemoryDeviceFileDes();

    regionID = CMD_createRegion(size, getOffset(pointer), f_fd_cmd);

    if (regionID == 0)
    {
        DBG((CVR_ERR, MOD_SRV, "services_AllocateContiguousMemory:CreateRegion Failed status is %d",status));
        status = CLIENT_ERROR_UNKNOWN;
       goto exit;
    }

    *regionIDoutput = regionID;
    status = CMD_getCMDDeviceInstance(f_fd_cmd, deviceInstanceOutput);
    if (status != 0)
    {
        DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_allocate CONTIGUOUS_MEMORY_GET_DEVICE_INSTANCE Failed status - %d",status));
        status =  CLIENT_ERROR_UNKNOWN;
       goto exit;
    }
    if (type == GFX_REGION_TYPE_CONTIG_MEMOYRY)
    {
    region.type = GFX_REGION_TYPE_CONTIG_MEMOYRY;
        region.data.memoryHandle = bmhandle;
    }
    if (type == GFX_REGION_TYPE_CONTEXT)
    {
        region.type = GFX_REGION_TYPE_CONTEXT;
        region.data.gc.planeID = planeID;  // TODO: Low priority: Other plane parameters (ie. region.gc) needs to be filled
    }

    region.regionID = regionID;
    region.length = size;
    region.pointerStart = pointer;
    region.pointerEnd = (char *)region.pointerStart + region.length - 1;
    region.cmdDeviceInstance = *deviceInstanceOutput;

    status = server_attachCMRegion(clientID, &region);
    if (status != CLIENT_ERROR_OK)
    {
        DBG((CVR_FRQ, MOD_SRV, "CVR_ERR, MOD_SRV, GFXIPCServer_allocate :server_attachCMRegion Failed %d\n", status));
    }
#endif
    exit:
    DBG((CVR_FRQ, MOD_SRV, "Server_CreateRegion Exit is %d\n",status));
    return status;

}

int32_t server_DestroyRegion(int32_t clientID,uint32_t regionID,int32_t type, ServerCMRegion *region)
{
    int32_t status = CLIENT_ERROR_OK;
    DBG((CVR_FRQ, MOD_SRV, "server_DestroyRegion Entry\n"));

    status = server_detachCMRegion(clientID, regionID, type, region);
    if (status != CLIENT_ERROR_OK)
    {
        DBG((CVR_FTL, MOD_SRV, "GFXIPCServer_free:DetachFAILED"));
       DBG((CVR_FRQ, MOD_SRV, "server_DestroyRegion server_detachCMRegion status -%d\n", status));
       status = CLIENT_ERROR_UNKNOWN;
       goto exit;
    }

    status = CMD_destroyRegion(f_fd_cmd, regionID);
    if (status != CLIENT_ERROR_OK)
    {
       DBG((CVR_FTL, MOD_SRV, "GFXIPCServer_free:Unlock Failed status -%d", status));
       DBG((CVR_FRQ, MOD_SRV, "server_DestroyRegion:CMD_destroyRegion Failed status -%d\n", status));
       status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    DBG((CVR_FRQ, MOD_SRV, "server_DestroyRegion Exit status is %d\n",status));
    exit:
    return status;

}


int32_t GFXIPCServer_free(int32_t clientID, uint32_t regionID) /* Context can not be freeed */
{

    int32_t status = CLIENT_ERROR_OK;
    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_free Entry\n"));

    ServerCMRegion region = {0};
    status = server_DestroyRegion(clientID, regionID, GFX_REGION_TYPE_CONTIG_MEMOYRY, &region);
    if (status != CLIENT_ERROR_OK)
    {
        DBG((CVR_FTL, MOD_SRV, "GFXIPCServer_free:server_DestroyRegion Failed status -%d", status));
        goto exit;
    }
    status = daVinciHEAP_unlock(region.data.memoryHandle);
    if (status != CLIENT_ERROR_OK)
    {
        DBG((CVR_FTL, MOD_SRV, "GFXIPCServer_free:Unlock Failed status -%d", status));
        goto exit;
    }
    status = daVinciHEAP_releaseMoveableBlock(region.data.memoryHandle);
    if (status != CLIENT_ERROR_OK)
    {
       DBG((CVR_FTL, MOD_SRV, "GFXIPCServer_free:daVinciHEAP_releaseMoveableBlock Failed status -%d", status));
       goto exit;
    }
    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_free Exit\n"));
    return CLIENT_ERROR_OK;
    exit:
        return CLIENT_ERROR_UNKNOWN;

}


/* VARIABLE PIXEL_FORMAT IS NOT A REQUIREMENT - JUST CREATE ARGB32_PREMULT, the default format */
/* Futuristic - implement a plane that can take input memory pointer and the desired pixel format */
int32_t GFXIPCServer_createContext(int32_t clientID, ServerGraphicsContextParams *params, GFX_IPC_FN_TYPE_CEATE_CONTEXT_RETURN *output)
{
    int32_t status = CLIENT_ERROR_OK;
    DavinciPlaneParams planeParams = {0};
    void *planeID = NULL;
    int32_t dv3_status = ERR_DAVINCI_OK;
    int32_t bytesPerPixel = 0;
    uint32_t osdFormat = 0;
    void *frameBufferPointer = NULL;
    GFXIPCServerConnectionNode *serverConnectionNode = NULL;
    static uint32_t plane_no = 0;
    UBYTE plane_name[MAXIMUM_PLANE_NAME_SIZE] = {0};

    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_createContext Entry\n"));
    serverConnectionNode = GFXIPCServer_getClientNode(clientID);

    if (serverConnectionNode == NULL)
    {
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }

    planeParams.appID = (void *)DAVINCI_APP_ID_IPC_CLIENT;
    planeParams.globalAlpha = 255;
    planeParams.inputWindow.x = 0;
    planeParams.inputWindow.y = 0;
    planeParams.inputWindow.width = params->area.width;
    planeParams.inputWindow.height = params->area.height;
    planeParams.outputWindow.x = params->area.x;
    planeParams.outputWindow.y = params->area.y;
    planeParams.outputWindow.width = params->area.width;
    planeParams.outputWindow.height = params->area.height;
    planeParams.size.width = params->area.width;
    planeParams.size.height = params->area.height;
    planeParams.type = PLANE_TYPE_SURFACE;
    planeParams.visible = serverConnectionNode->maximized;
    planeParams.zOrder = params->zOrder;
    snprintf(plane_name, MAXIMUM_PLANE_NAME_SIZE, "%s_%d", "IPC_CLIENT_PLANE", plane_no);
    planeParams.name = plane_name;
    ++plane_no;

    dv3_status = DavinciPlane_Create(&planeParams, &planeID);
    if (dv3_status != ERR_DAVINCI_OK)
    {
        DBG((CVR_FRQ, MOD_SRV, "Error creating plane - size (%d x %d) at location (%d, %d) name(%s)\n", params->area.width, params->area.height, params->area.x, params->area.y, planeParams.name));
        return CLIENT_ERROR_UNKNOWN;
    }

    DavinciPlane_AlignAndGetPermanentPointer(planeID, &frameBufferPointer);
    if (frameBufferPointer == NULL)
    {
        DBG((CVR_FRQ, MOD_SRV, "Plane creation ERROR planeID = %p\n", planeID));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit_free_memory;
    }

    // TODO:Support Pixel Format
    daVinci2D_GetOSDFormat(&osdFormat);
    bytesPerPixel = daVinci2D_GetBytesPerPixel(osdFormat);

    /* Below code needs examination */
    status = Server_CreateRegion(clientID, &output->regionID, &output->deviceInstance, GFX_REGION_TYPE_CONTEXT,
                            (params->area.width * params->area.height * bytesPerPixel), frameBufferPointer, NULL, planeID);


    if (status == CLIENT_ERROR_OK)
    {
        output->bytesPerPixel = 4; // TODO: handle this
        // TODO:output->deviceinstance
        output->height = params->area.height;
        output->width = params->area.width;
        output->pixelFormat = CLIENT_PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT; // TODO: handle this
        output->stride = params->area.width * 4;
        output->size =  params->area.height * output->stride;

        goto exit;
    }

    exit_free_memory:
    if (frameBufferPointer != NULL)
    {
        DavinciPlane_ReleasePointer(planeID);
    }
    DavinciPlane_Destroy(planeID);
    exit:
    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_createContext Exit: status =%d \n", status));
        return status;
}

int32_t GFXIPCServer_destroyContext(int32_t clientID, uint32_t regionID)
{
    ServerCMRegion region = {0};
    int32_t status = CLIENT_ERROR_OK;

    status = server_DestroyRegion(clientID, regionID, GFX_REGION_TYPE_CONTEXT, &region);
    if (status != CLIENT_ERROR_OK)
    {
        DBG((CVR_FTL, MOD_SRV, "GFXIPCServer_destroyContext:server_DestroyRegion Failed status -%d", status));
        goto exit;
    }
    status = DavinciPlane_ReleasePointer(region.data.gc.planeID);
    if (status != ERR_DAVINCI_OK)
    {
       DBG((CVR_FTL, MOD_SRV,"GFXIPCServer_destroyContext:ReleasePointer Failed status is %d\n",status));
       goto exit;
    }
    status = DavinciPlane_Destroy(region.data.gc.planeID);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_FTL, MOD_SRV,"GFXIPCServer_destroyContext:Plane Destroy Failed status is %d\n",status));
        goto exit;
    }
    return status;
    exit:
        return CLIENT_ERROR_UNKNOWN;

 }

