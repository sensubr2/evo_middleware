#include <inttypes.h>
#include <stddef.h>

#include <fcntl.h>
#include "cmmapper.h"

#include "system_common.h"
#include "ipcutil_msg.h"

#include "ipcutil.h"
#include "gfx_ipc_client_config.h"
#include "gfx_ipc_client_debug.h"
#include "gfx_clientapi.h"
#include "gfx_ipc_msg_id.h"
#include "gfx_ipc_types.h" /* to pack the parameters to the message */
#include "gfx_ipc_client.h"
#include "gfx_ipc_client_mgmt.h"
#include "gfx_ipc_client_memory.h"
#include "gfx_ipc_client_blit.h"
#include "process.h"

#include<stdio.h>
#include <inttypes.h>

extern g_clientID ;
GraphicsContext g_context;


typedef struct
{
    int ClientID,size;
	int32_t expectedStatus;
}ContMemAllocateTest;
int32_t *g_MemoryPointer;


void test_ContMemAllocate()
{

#define CONTIGUOUS_ALLOCATE_TEST_COUNT 1
	int32_t *pointer;
	int i = 0,status=0;
	char *signature;
	//goodClientID = testCommon_createClient(signature,&clientID);
	GraphicsClientParams params[1] = {"s(Wp=M<fdsPe6*&sdf",malloc,free};
	
	
	 GFX_createClient(&params,&g_clientID);
	 if (g_clientID == 0)
	 {
	 	printf("Clinet not created\n");
		
	 }
	
   

	ContMemAllocateTest test[CONTIGUOUS_ALLOCATE_TEST_COUNT] =
	{
		{g_clientID,1024,CLIENT_ERROR_OK},
		//{goodClientID,123456789,CLIENT_ERROR_OUT_OF_MEMORY},
	};
	for ( i = 0; i < CONTIGUOUS_ALLOCATE_TEST_COUNT; i++)
	{
		status = GFX_allocateContiguousMemory(g_clientID,test[i].size,&g_MemoryPointer);
		if (status == test[i].expectedStatus)
		{
			printf("%d, CONTIGUOUS MEMORY ALLOCATION PASSED, %d,%p \n", i, status,g_MemoryPointer);
		}
		else
		{
			printf("%d, CONTIGUOUS MEMORY ALLOCATION FAILED, %d \n", i, status);
		}
	}
	/*PostCondition*/
	//testCommon_destroyClient();
}

typedef struct 
{
    int ClientID,*pointer;
    int32_t expectedStatus; 
}ContMemDeallocateTest;


void test_ContMemDeallocate()
{

#define CONTIGUOUS_DEALLOCATE_TEST_COUNT 1

	int32_t i,status=0,*pointer;
    char *signature;
    //goodclientID = testCommon_createClient(signature,malloc(),free(),&clientID);
	//testCommon_CreateGraphicsContext();
	//pointer= testCommon_AllocateContMemory();
	ContMemDeallocateTest test[CONTIGUOUS_DEALLOCATE_TEST_COUNT] = 
	{ 
		{g_clientID,g_MemoryPointer,CLIENT_ERROR_OK},
		//{goodclientID,0,CLIENT_ERROR_ACCESS_VIOLATION},
	};
	//test[1].pointer= 0;
	for ( i = 0; i < CONTIGUOUS_DEALLOCATE_TEST_COUNT; i++)
	{
		status = GFX_freeContiguousMemory(g_clientID,test[i].pointer);
		if (status == test[i].expectedStatus)
		{
			printf("%d, DEALLOCATE CONTIGUOUS MEMORY PASSED, %d\n", i, status);
		}
		else
		{
			printf("%d, DEALLOCATE CONTIGUOUS MEMORY FAILED, %d\n", i, status);
		}
	}	
	/*PostCondition*/
	//testCommon_destroyClient();


}

