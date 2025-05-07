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
    int ClientID,pointer;
    int32_t expectedStatus; 
}ContMemDeallocateTest;


void test_ContMemDeallocate()
{

#define CONTIGUOUS_DEALLOCATE_TEST_COUNT 2	
	int32_t clientID = 0,i,goodclientID,status=0,*pointer;
    char *signature;
    goodclientID = testCommon_createClient(signature,malloc(),free(),&clientID);
	testCommon_CreateGraphicsContext();
	pointer= testCommon_AllocateContMemory();
	ContMemDeallocateTest test[CONTIGUOUS_DEALLOCATE_TEST_COUNT] = 
	{ 
		{goodclientID,pointer,CLIENT_ERROR_OK},
		{goodclientID,0,CLIENT_ERROR_ACCESS_VIOLATION},
	};
	test[1].pointer= 0;
	for ( i = 0; i < CONTIGUOUS_DEALLOCATE_TEST_COUNT; i++)
	{
		status = GFX_freeContiguousMemory(test[i].ClientID,test[i].pointer);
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
	testCommon_destroyClient();

}
