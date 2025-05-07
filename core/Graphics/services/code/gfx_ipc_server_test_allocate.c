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

int32_t runServerTestCases_AllocateDeallocate(void)
{   
    uint32_t connectionhandle = 1;
    int32_t status = -1;
    DeviceInstance deviceInstance = 0;
    int32_t regionId = 0;
    int32_t size = 0x2000;

    Buffer dest = {0};
   
    BlitterOpFill *fillOp = NULL;
  
    printf("Allocate Deallocate TestCase Begin\n");
    status = newConnection(1);
    printf("newConnection :status is %d \n",status);
    
    
    status = GFXIPCServer_allocate(2, size, &regionId ,&deviceInstance);
    printf("GFXIPCServer_allocate :status is %d \n",status);

    //unsigned int sleepseconds = 60; 
    //printf("Test Process Created - sleeping for %d seconds...\n", sleepseconds);
    //sleep(sleepseconds);

    
    status = GFXIPCServer_free(2, regionId);
    printf("GFXIPCServer_free:status is %d \n",status);

    
    status = deleteConnection(1);
    printf("deleteConnection:status is %d \n",status);

    printf("Allocate Deallocate TestCase End\n");

    return status;
    
}



