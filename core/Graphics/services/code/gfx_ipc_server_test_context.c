#include <common.h>
#include "type.h"
#include "apitype.h"
#include "davinciapi.h"
#include "davincidebug.h"
#include "davinciheap.h"

#include "davinciapi_type.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "gfx_clientapi.h"

#include "gfx_ipc_server_client_manager.h"
#include "gfx_ipc_types.h"


static IPCUTIL_CLIENT_HANDLE f_dummyClientHandle = 1;
static int32_t f_clientID = 0;

#define DV3_ASSERT(x) while(0){ if (!x) {printf("####Test  Failed #####\n");} else {printf("*****Test Passed*****\n");} }
#define DV3_ABORT(x,y) while(0){ if (x != y){printf("##### Aborting Test ####\n"); return;}}

void ServerContextTest()
{
    int32_t status = ERR_DAVINCI_FAILED;
    printf("ServerContextTest start\n");
    ServerGraphicsContextParams params = {{0}};

    GFX_IPC_FN_TYPE_CEATE_CONTEXT_RETURN output = {0};
    status = newConnectionTest();
    DV3_ABORT(status,ERR_DAVINCI_OK );
    printf("ServerContextTest getting clientID\n");
    f_clientID = getClientID(f_dummyClientHandle);
    DV3_ABORT(f_clientID, 2 );

    printf("ServerContextTest create Context start\n");

    params.area.width = 720;
    params.area.height = 572;
    params.area.x = params.area.y = 0;
    params.pixelFormat = CLIENT_PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;
    params.zOrder = 1;
    
    status = GFXIPCServer_createContext(f_clientID, &params,&output);
    if (status != 0)
        printf("Test Failed\n");
    printf("regionID is %d\n",output.regionID);
    DV3_ASSERT((status == CLIENT_ERROR_OK));


    if (output.frameBufferPointer != NULL)
    {
        printf("ServerContextTest Frame buffer created\n");
        memset(output.frameBufferPointer, 0xFF, (200 * 200 *4));
        printf("Sleeping before destroy \n");
        sleep(10);
        status = GFXIPCServer_destroyContext(f_clientID, 2);
        if (status != 0)
        printf("Test Failed\n");
        DV3_ASSERT((status == CLIENT_ERROR_OK));
    }
    else
    {
         printf("ServerContextTest Frame buffer creation failed \n");
    }
    status = deleteConnection(f_dummyClientHandle);
    DV3_ASSERT((status == CLIENT_ERROR_OK));
      printf("ServerContextTest create Context End\n");
    
}

int32_t newConnectionTest()
{
    int32_t status = ERR_DAVINCI_FAILED;

    printf("newConnectionTest:: new valid connection\n");
    status = newConnection(f_dummyClientHandle);
    DV3_ASSERT((status == ERR_DAVINCI_OK));
    return status;
}

