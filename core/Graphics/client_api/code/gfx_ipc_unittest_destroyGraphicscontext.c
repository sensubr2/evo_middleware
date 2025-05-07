#include<stdio.h>
#include <inttypes.h>
typedef enum
{
    PIXEL_FORMAT_ARGB_8888_PACKED = 1,
    PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT = 2
} PIXEL_FORMAT;

typedef struct
{
    int32_t clientID;
    void *frameBufferPointer;
    int32_t width, height;
    PIXEL_FORMAT pixelFormat;
    int32_t stride; /* helps in jumping to the next line */
    int32_t bytesPerPixel;
}GraphicsContext;

typedef struct _GraphicsContext_
{
    int32_t ClientID;
    void *frameBufferPointer;
    int32_t width, height, stride, bytesPerPixel;
    PIXEL_FORMAT pixelFormat;
    int expectedStatus;
}GraphicsContextTest;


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




void test_destroyGraphicscontext()
{
    #define DESTROYGRAPHICCONTEXT_CLIENT_TEST_COUNT 4
	int32_t ClientID = 0,goodclientID,*pointer,status=0;
    GraphicsContext context;
	int i = 0;
	char *signature;
	goodclientID = testCommon_createClient(signature,malloc(),free(),&ClientID);
	pointer= testCommon_CreateGraphicsContext();
	GraphicsContextTest test[DESTROYGRAPHICCONTEXT_CLIENT_TEST_COUNT] =
	{
		{goodclientID,pointer,10,10,100,100,1, CLIENT_ERROR_OK},
		//{goodclientID,pointer,10,10,100,100,2, CLIENT_ERROR_OK},
		//{500,2000,5000,2400,2,1,CLIENT_ERROR_DOES_NOT_EXIST},
		//{5600,20,50,20,2,1,CLIENT_ERROR_DOES_NOT_EXIST},
	};

	for ( i = 0; i < DESTROYGRAPHICCONTEXT_CLIENT_TEST_COUNT; i++)
	{
		status = GFX_destroyContext(test[i].ClientID,&context);
		if (status == test[i].expectedStatus)
		{
			printf("%d, DESTROY GRAPHICS CONTEXT PASSED, %d\n", i, status);
		}
		else
		{
			 printf("%d, DESTROY GRAPHICS CONTEXT FAILED, %d\n", i, status);
	    }
	}
}





