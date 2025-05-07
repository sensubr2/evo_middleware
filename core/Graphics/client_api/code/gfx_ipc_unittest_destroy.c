#include<stdio.h>
#include <inttypes.h>
typedef enum
{
    CLIENT_ERROR_OK = 0,
    CLIENT_ERROR_UNKNOWN,
    CLIENT_ERROR_BAD_PARAM,
    CLIENT_ERROR_NOT_CONNECTED,
    CLIENT_ERROR_TOO_MANY_CLIENTS,
    CLIENT_ERROR_ACCESS_VIOLATION,
    CLIENT_ERROR_DOES_NOT_EXIST,
    CLIENT_ERROR_OUT_OF_MEMORY,
}CLIENT_STATUS;

typedef struct 
{
    int ClientID;
	int32_t expectedStatus; 
}destroyClientTest;


void test_destroyClient()
{

#define DESTROY_CLIENT_TEST_COUNT 2
	int i = 0,goodclientID,status=0;
	destroyClientTest test[DESTROY_CLIENT_TEST_COUNT] = 
	{ 
		{100,CLIENT_ERROR_OK},
		{0,CLIENT_ERROR_DOES_NOT_EXIST}
	};
	/* PRECONDITIONS */
     goodclientID = testCommon_createClient();
	test[0].ClientID = goodclientID;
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
