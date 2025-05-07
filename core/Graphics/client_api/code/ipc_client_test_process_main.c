#include  <stdio.h>
#include  <sys/types.h>
#include <unistd.h>

#include <inttypes.h>
#include <stddef.h>

#include <fcntl.h>
#include "cmmapper.h"
//#include "stubs.h"
#include "system_common.h"
#include "ipcutil_msg.h"

#include "ipcutil.h"


#include "gfx_clientapi.h"

extern void * malloc ();

extern void free(void *);
extern void test_Blit(void);
static void runTestCases(void)
{
    GraphicsClientParams params = {0};
    int32_t clientID;
    GraphicsContextParams inputContextParams = {{0,0,1280, 720}};  /*Area*/
    GraphicsContext  context = {0};
    int32_t status = -1;

    params.handle = 1;
    params.pf_allocate = malloc;
    params.pf_free = free;
    

    status = GFX_createClient(&params, &clientID);
    if (status)
    {
        printf("GFX_createClient Failed %d\n", status);
    }
    else
    {
        printf("GFX_createClient success clientID = %d\n", clientID);
    }

    status = GFX_createContext(clientID, &inputContextParams, &context);
    if (status)
    {
        printf("GFX_createContext Failed %d\n", status);
    }
    else
    {
        printf("GFX_createContext success\n");
    }
    memset(context.frameBufferPointer, 0xFFFF, sizeof(context.bytesPerPixel *context.width *context.height));
    
}
static void testProcessInit(void)
{
    unsigned int sleepseconds = 3; 
    printf("Test Process Created - sleeping for %d seconds...\n", sleepseconds);
    sleep(sleepseconds);
    printf("testProcess wokeup \n");
    return;
}

void createTestProcess(void)
{
        printf("##################GFX TESTING STARTED ##########################\n");
        testProcessInit();
        test_Blit();
        //runTestCases();
        
   
}
