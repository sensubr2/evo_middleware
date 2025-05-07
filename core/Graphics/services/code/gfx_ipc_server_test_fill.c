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


int32_t runServerTestCases_fill(void)
{   
    printf(">>>>>>>>>>>runServerTestCases_fill Entry>>>>>>>>\n");
    uint32_t OSD_Format = 0;
    int32_t status = CLIENT_ERROR_OK;

    int32_t clientID = 2;
    uint32_t regionID;
    DeviceInstance deviceInstance = 0;
    int32_t pixelWidth = 720;
    int32_t pixelHeight = 576;

    int32_t bpp = 0;
    
    int x = 00,y = 00,w = 720, h = 576;
    uint32_t color_argb = 0xBADC018;

    BlitterOp blitterOp;
    Buffer dest = {0};
    GFXArea destArea;
    BlitterOpFill fillOp;
    int numOfOps = 0;
    
    newConnection(1);
    daVinci2D_GetOSDFormat(&OSD_Format);
    bpp = daVinci2D_GetBytesPerPixel(OSD_Format);
    printf("bpp is %d\n",bpp);

    status = GFXIPCServer_allocate(clientID, pixelWidth * pixelHeight * bpp, &regionID, &deviceInstance);
    printf("region Id is %d\n",regionID);
    printf("GFXIPCServer_allocate status is %d\n",status);
    
    dest.pointer = 0;
    dest.width = pixelWidth;
    dest.height = pixelHeight;
    dest.reserved = regionID ;
    dest.pixelFormat = OSD_Format;
    dest.stride = pixelWidth*bpp;
    
    destArea.x = x; 
    destArea.y =  y;
    destArea.width = w;
    destArea.height = h;

    fillOp.dest = dest;
    fillOp.destArea = destArea;
    fillOp.color_argb = color_argb;

    blitterOp.opType = BLITTER_OP_TYPE_FILL;
    blitterOp.op.fill = fillOp;
    numOfOps = 1;

    status = GFXIPCServer_blit(clientID, &blitterOp, numOfOps);
    printf("status is %d\n", status);

    status = GFXIPCServer_free(clientID, regionID);
    printf("GFXIPCServer_free:status is %d\n",status);

    printf("runServerTestCases_fill Exit\n");

}


