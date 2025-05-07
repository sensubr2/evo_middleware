#include<sys/types.h>   /*off_t*/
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
//#include "apiipc.h"

#include "gfx_clientapi.h"
#include "gfx_ipc_types.h"
#include "gfx_ipc_server_client_manager.h"
#include "gfx_ipc_server_gralloc.h"
#include "davinciapi_type.h"

uint32_t g_OSD_Format;
int32_t g_bpp = 0;
int32_t clientID = 2;
uint32_t regionID;
uint32_t regionID2;
DeviceInstance deviceInstance = 0;
DeviceInstance deviceInstance2 = 0;
int32_t pixelWidth = 1280;
int32_t pixelHeight = 720;
uint32_t color = 0xFFFF0000;

BlitterOp blitterOp;
Buffer dest = {0};
Buffer source = {0};
GFXArea area;
BlitterOpCopy copyOp;
int numOfOps = 1;

int32_t runServerTestCases_copy(void)
{   
    printf("runServerTestCases_copy Entry\n");
    int32_t status = CLIENT_ERROR_OK;

    newConnection(1);
    daVinci2D_GetOSDFormat(&g_OSD_Format);
    g_bpp = daVinci2D_GetBytesPerPixel(g_OSD_Format);

    status = GFXIPCServer_allocate(clientID, pixelWidth * pixelHeight * g_bpp, &regionID, &deviceInstance);
    if (status != 0)
    {
        goto exit;
    } 

    status = GFXIPCServer_allocate(clientID, pixelWidth * pixelHeight * g_bpp, &regionID2, &deviceInstance2);
    if (status != 0)
    {
        goto exit;
    }    
    copyParams_init();
    status = GFXIPCServer_blit(clientID, &blitterOp, numOfOps);
    if (status != 0)
    {
        goto exit;
    } 
    status = GFXIPCServer_free(clientID, regionID);
    if (status != 0)
    {
        goto exit;
    }
    status = GFXIPCServer_free(clientID, regionID2);
    if (status != 0)
    {
        goto exit;
    }
  
    exit:
    printf("runServerTestCases_copy Exit status is %d\n",status);
 
}

void copyParams_init()
{
    dest.pointer = 0;
    dest.width = pixelWidth;
    dest.height = pixelHeight;
    dest.reserved = regionID;
    dest.pixelFormat = g_OSD_Format;
    dest.stride = pixelWidth*g_bpp;

    source.pointer = 0;
    source.width = pixelWidth;
    source.height = pixelHeight;
    source.reserved = regionID2;
    source.pixelFormat = g_OSD_Format;
    source.stride = pixelWidth*g_bpp;

    area.x = 0; 
    area.y =  0;
    area.width = 200;
    area.height = 200;

    copyOp.dest = dest;
    copyOp.destArea = area;

    copyOp.source = source; 
    copyOp.sourceArea = area;

    blitterOp.opType = BLITTER_OP_TYPE_COPY;
    blitterOp.op.copy = copyOp;
    numOfOps = 1;
}


