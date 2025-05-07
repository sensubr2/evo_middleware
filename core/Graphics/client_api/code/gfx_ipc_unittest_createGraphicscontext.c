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
typedef struct 
{
	GraphicsContextParams params;
	int32_t expectedStatus;
}CreateGraphicscontextTest;


typedef struct
{
	int32_t clientID;
	void * pointer;
	int32_t expectedStatus;
}DestroyGraphicscontextTest;

extern g_clientID ;
GraphicsContext g_context;


void test_createGraphicscontext()
{

    #define CREATEGRAPHICCONTEXT_CLIENT_TEST_COUNT 1
	int32_t status=0;
	int i = 0;
	
    char *signature;
	GraphicsClientParams params[1] = {"s(Wp=M<fdsPe6*&sdf",malloc,free};
	
	
	 GFX_createClient(&params,&g_clientID);
	 if (g_clientID == 0)
	 {
	 	printf("Clinet not created\n");
		goto exit;
	 }
	CreateGraphicscontextTest test[CREATEGRAPHICCONTEXT_CLIENT_TEST_COUNT] =
	{ 
		{{{10,10,100,100},2,1},CLIENT_ERROR_OK},
//		{10,10,100,100,2,2,CLIENT_ERROR_OK},
	//	{500,2000,5000,2400,2,1,CLIENT_ERROR_OUT_OF_MEMORY},
	//	{5600,20,50,20,2,1,CLIENT_ERROR_OUT_OF_MEMORY},
	};

	printf("\n\test_createGraphicscontext - Test Count %d\n==============\n", CREATEGRAPHICCONTEXT_CLIENT_TEST_COUNT);
   
	for ( i = 0; i < CREATEGRAPHICCONTEXT_CLIENT_TEST_COUNT; i++)
	{
		status =GFX_createContext(g_clientID, &test[i].params,&g_context);
		if (status == test[i].expectedStatus)
		{
			printf("%d, GRAPHICSCREATECONTEXT PASSED, %d\n", i, status);
			printf("Pointer is %x\n",g_context.frameBufferPointer);
	
		}
		else
		{
			printf("%d, GRAPHICSCREATECONTEXT FAILED, %d\n", i, status);
			
			
		}
	/* Post Condition */
	//testCommon_destroyClient();
    }
	#if 0
	status = GFX_destroyClient(g_clientID);
	if (status != 0)
	{
	 printf("Destroy Client Failed\n");

	}
	#endif
	return;
	exit:
		if (g_context.frameBufferPointer == NULL)
	printf("GRAPHICSCREATECONTEXT FAILED\n");
}


void test_destroyGraphicscontext()
{
    #define DESTROYGRAPHICCONTEXT_CLIENT_TEST_COUNT 1
	int32_t *pointer,status=0;
    GraphicsContext context;
	int i = 0;

	DestroyGraphicscontextTest test[DESTROYGRAPHICCONTEXT_CLIENT_TEST_COUNT] =
	{
		{g_clientID,g_context.frameBufferPointer, CLIENT_ERROR_OK}
		//{goodclientID,pointer,10,10,100,100,2, CLIENT_ERROR_OK},
		//{500,2000,5000,2400,2,1,CLIENT_ERROR_DOES_NOT_EXIST},
		//{5600,20,50,20,2,1,CLIENT_ERROR_DOES_NOT_EXIST},
	};

	for ( i = 0; i < DESTROYGRAPHICCONTEXT_CLIENT_TEST_COUNT; i++)
	{
		status = GFX_destroyContext(g_clientID,g_context.frameBufferPointer);
		if (status == test[i].expectedStatus)
		{
			printf("%d, DESTROY GRAPHICS CONTEXT PASSED, %d\n", i, status);
		}
		else
		{
			 printf("%d, DESTROY GRAPHICS CONTEXT FAILED, %d\n", i, status);
	    }
	}
	status = GFX_destroyClient(g_clientID);
	if (status != CLIENT_ERROR_OK)
	{
	    printf("Destroy Client Failed\n");
	}
}

