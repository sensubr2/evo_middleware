#include<stdio.h>
#include <inttypes.h>
#include "gfx_clientapi.h"

typedef struct
{
    int ClientID;
    BlitterOp *Oplist;
	int32_t expectedStatus;
}BlitpopulateTest;

typedef struct 
{
    int clientID,size;
	int32_t expectedStatus; 
}ContMemAllocateTest;

typedef struct 
{
    int ClientID,pointer;
	int32_t expectedStatus; 
}ContMemDeallocateTest;



typedef struct
{
   GraphicsContextParams params;
   int32_t expectedStatus;
}CreateGraphicscontextTest;

//typedef void *(*GFX_allocate)(size_t size);
//typedef void (*GFX_free)(void *ptr);


extern void * malloc ();

extern void free(void *);


void testCommon_createClient()
{
    GraphicsClientParams params = {0};

    params.handle = 1;
    params.pf_allocate = malloc;
    params.pf_free = free;

	int32_t status = 0;
	int32_t clientID = 0;

    status = GFX_createClient(&params, &clientID);
	if (status == CLIENT_ERROR_OK)
	{
		printf("CLIENT CREATE PASSED clientID is %d\n", clientID);
	}
	else
	{
		printf("CLIENT CREATE FAILED clientID is %d\n", clientID);
	}
    
    return clientID;
}



void testCommon_destroyClient(int32_t clientID)
{
	int32_t status = 0;
	status = GFX_destroyClient(1);
	if (status == CLIENT_ERROR_OK)
	{
		printf("CLIENT DESTROY PASSED \n ");
	}
	else
		{
			printf("CLIENT DESTROY FAILED \n");
		}
}	

void* testCommon_CreateGraphicsContext()
{
	int32_t status=0,clientID = 1;
    
    GraphicsContextParams inputContextParams = {{0,0,1280, 720}};  /*Area*/
    CreateGraphicscontextTest test = {{0,0,1280, 720,2,1}, CLIENT_ERROR_OK};
    GraphicsContext context = {0};

    status = GFX_createContext(clientID, &inputContextParams , &context);

	if (status == test.expectedStatus)
	{
	    printf("CREATE GRAPHICS CONTEXT PASSED, %d\n", status);
	}
	else
	{
	    printf("CREATE GRAPHICS CONTEXT FAILED, %d\n", status);
	}
    
    return context.frameBufferPointer;
}

#if 0
void testCommon_destroyGraphicsContext()
{
    int32_t status =0,clientID;
    GraphicsContext *context;
	CreateGraphicscontextTest test =
	{ 
		{10,10,100,100,2,1,CLIENT_ERROR_OK}
	};
	status=GFX_createContext(clientID, test,&context);
	if (status == test.expectedStatus)
		{
			printf(" PASSED, %d\n", status);
		}
		else
		{
			  printf(" FAILED, %d\n",status);
		}
}
#endif
void* testCommon_AllocateContMemory()
{
    int32_t goodClientID = 1 ,status=0;
    void *memoryPointer = NULL;
	ContMemAllocateTest test[] =
	{ 
		{goodClientID,1024,CLIENT_ERROR_OK},
	};
	    status = GFX_allocateContiguousMemory(test[0].clientID,test[0].size,&memoryPointer);
		if (status == test[0].expectedStatus)
		{
			printf("PASSED, %d\n",status);
		}
		else
		{
			printf("FAILED, %d\n",status);
	    }
        return memoryPointer;
}		

#if 0
void test_CommonDeallocateMemory()
{
#define CONTIGUOUS_DEALLOCATE_TEST_COUNT 1
	int32_t clientID = 0,status=0,i=0,goodClientID,*pointer;
	ContMemDeallocateTest test[CONTIGUOUS_DEALLOCATE_TEST_COUNT] = 
	{ 
		{goodClientID,pointer,CLIENT_ERROR_OK},
	};
	for ( i = 0; i < CONTIGUOUS_DEALLOCATE_TEST_COUNT; i++)
	{
		status = GFX_freeContiguousMemory(test[i].ClientID,test[i].pointer);
		if (status == test[i].expectedStatus)
		{
			printf("%d, PASSED, %d\n", i, status);
		}
		else
		{
			printf("%d, FAILED, %d\n", i, status);
		}
	}	
}
		
#endif


	
	

