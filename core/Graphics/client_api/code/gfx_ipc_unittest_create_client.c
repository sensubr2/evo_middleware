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

/*
int test_createClient()
{

	char *clientSignature_Valid = "UNIT_TEST_CLIENT";
	char *clientSignature_Invalid = "OIJFLDSJ DSFOSDFUKL";
	int32_t status = 0;
	int32_t clientID = 0;
	
	status = GFX_createClient(clientSignature, &clientSignature_Valid);
	if (status == CLIENT_ERROR_OK)
	{
		printf("%s PASSED", testName);
	}
	else
	{
		printf(" FAILED \n");
	}		
	status = GFX_createClient(clientSignature, &clientSignature_Invalid);
	if (status == CLIENT_ERROR_ACCESS_VIOLATION)
	{
		printf(" PASSED");
	}
	else
	{
		printf(" FAILED  0\n", status);
	}		
}
*/
#if 0
typedef struct
{
malloc;
}Mymalloc;

typedef struct
{
free;
}Myfree;
#endif


typedef struct 
{
    GraphicsClientParams params;
    int32_t expectedStatus;
}CreateClientTest;

int32_t g_clientID = 0;

void test_createClientEasy()
{

#define CREATE_CLIENT_TEST_COUNT 1	

	int i = 0;	
	int32_t status = 0;
	
	CreateClientTest test[CREATE_CLIENT_TEST_COUNT] = 
	{ 
		{{"s(Wp=M<fdsPe6*&sdf",malloc,free}, CLIENT_ERROR_OK}
	
	};

	printf("\n\ntest_createClientEasy - Test Count %d\n==============\n", CREATE_CLIENT_TEST_COUNT);
	for ( i = 0; i < CREATE_CLIENT_TEST_COUNT; i++)
	{
		status = GFX_createClient(&test[i].params, &g_clientID);
		if (status == test[i].expectedStatus)
		{
			printf("%d, CLIENT CREATE PASSED, %d\n", i, status);
		}
		else
		{
			printf("%d,CLIENT CREATE FAILED, %d\n", i, status);
		}
	}	
}


typedef struct 
{
    int ClientID;
	int32_t expectedStatus; 
}destroyClientTest;


void test_destroyClient()
{

#define DESTROY_CLIENT_TEST_COUNT 1
	int i = 0,goodclientID,status=0;
	destroyClientTest test[DESTROY_CLIENT_TEST_COUNT] = 
	{ 
		{0,CLIENT_ERROR_OK},
		//{100,CLIENT_ERROR_DOES_NOT_EXIST}
	};
	/* PRECONDITIONS */
	 
     //goodclientID = testCommon_createClient();
	test[0].ClientID  = g_clientID;
	for ( i = 0; i < DESTROY_CLIENT_TEST_COUNT; i++)
	{
		status = GFX_destroyClient(test[i].ClientID);
		if (status == test[i].expectedStatus)
		{
			printf("%d,CLIENT DESTROY  PASSED, %d\n", i, status);
		}
		else
		{
			printf("%d, CLIENT DESTROY FAILED, %d\n", i, status);
		}
	}	
	
	/* CLEANUP */
	//testCommon_destroyClient();
	
}

