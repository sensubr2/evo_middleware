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
}FreezeTest;


void test_FreezeOSD()
{

    #define FREEZE_OSD_TEST_COUNT 2
	int32_t ClientID = 0,goodClientID,*pointer;
	int32_t MemoryPointer = {0};
	char *signature;
	int i = 0,status=0;	
	goodClientID = testCommon_createClient(signature,&ClientID);
	pointer= testCommon_CreateGraphicsContext();
	pointer= testCommon_AllocateContMemory();
	FreezeTest test[FREEZE_OSD_TEST_COUNT] = 
	{ 
		{goodClientID,CLIENT_ERROR_OK},
		{goodClientID,CLIENT_ERROR_OUT_OF_MEMORY},
	};
	test[1].ClientID=0;
	for ( i = 0; i < FREEZE_OSD_TEST_COUNT; i++)
	{
		status = GFX_freezeOSD(test[i].ClientID);
		if (status == test[i].expectedStatus)
		{
			printf("%d, FREEZE OSD PASSED, %d\n", i, status);
		}
		else
		{
			printf("%d, FREEZE OSD FAILED, %d\n", i, status);
		}
	}	
	/*PostCondition*/
	testCommon_destroyClient();
}
