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
    int32_t x,y,width,height,expectedStatus;
}UnFreezeTest;


void test_UnFreezeOSD()
{

#define UNFREEZE_OSD_TEST_COUNT 2
	int32_t ClientID = 0,goodClientID,status=0,*pointer1,*pointer2;
	int32_t MemoryPointer = {0};
	int i = 0;
    char *signature;
	goodClientID = testCommon_createClient(signature,&ClientID);
	pointer1= testCommon_CreateGraphicsContext();
	pointer2= testCommon_AllocateContMemory();
	UnFreezeTest test[UNFREEZE_OSD_TEST_COUNT] =
	{
		{goodClientID,10,10,20,20,CLIENT_ERROR_OK},
		{goodClientID,2000,2400,2386,3476,CLIENT_ERROR_ACCESS_VIOLATION},
	};
	for ( i = 0; i < UNFREEZE_OSD_TEST_COUNT; i++)
	{
		status = GFX_unfreezeOSD(test[i].ClientID,test[i].x,test[i].y,test[i].width,test[i].height);
		if (status == test[i].expectedStatus)
		{
			printf("%d,UNFREEZE OSD PASSED, %d\n", i, status);
		}
		else
		{
			printf("%d,UNFREEZE OSD FAILED, %d\n", i, status);
		}
	}
	/*PostCondition*/
	testCommon_destroyClient();
}

