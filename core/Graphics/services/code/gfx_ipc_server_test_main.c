
#if 0
#include<sys/types.h>   /*off_t*/

#include "type.h"
#include "apitype.h" 
//#include "davinciheap.h"
//#include "cdi.h"
#include "davinciapi_type.h"
#include "gfx_ipc_server_stubs.c"

#include "gfx_ipc_server_blitter.h"
#include "gfx_ipc_server_client_manager.h"
#include "cdi_blitter.h"
#endif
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



#define CL_HANDLE 0xDEAD7BAD


static int test_alloc()
{

}
void createTestProcess()
{
    
    int32_t clientID = 0;
    int32_t status = 0;
    int32_t regionID = 0;
    DeviceInstance deviceInstance; 
    void *pointer = NULL;
    int pid = 0;

    int32_t size = 1024*1024; 
    printf("MULTIPROCESS TEST RUNNING FROM SERVER\n");
    status = newConnection(CL_HANDLE);
    if (status != CLIENT_ERROR_OK) printf(" ERROR: file %s, line %d, error:%d\n", __FILE__, __LINE__, status);
    clientID = getClientID(CL_HANDLE);
    
    status =  GFXIPCServer_allocate(clientID, size, &regionID, &deviceInstance);
    printf("deviceInstance is %d, regionID: %d, size:%dKB, clientID:%d\n",deviceInstance, regionID, size/1024, clientID);

    pid = fork();
    if( pid == 0)
    {
    status = openAndConfigureCMMapperDevice(size, regionID, deviceInstance, 0x00000002U /* 2 = CM_MAPPER_TYPE_NON_CACHED *//* TODO: Try with CACHED also */, &pointer);
        printf("openAndConfigureCMMapperDevice -    returns: %d poin\n", status);
        while(1)
        {
            sleep(100);
        }
    }

    
    //GFXIPCServerTest_getPointer(regionID);
}


void testGraphicsServerMain()
{
    ServerContextTest();
   // createTestProcess();
    //runServerTestCases_fill();
    //runServerTestCases_copy();
    //runServerTestCases_blend();
    printf("TEST COMPLETEED \n");
}

