#include<stdio.h>
#include<inttypes.h>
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

typedef enum
{
 BLITTER_OP_TYPE_FILL = 1,
 BLITTER_OP_TYPE_SHADE = 2,
 BLITTER_OP_TYPE_COPY = 3,
 BLITTER_OP_TYPE_BLEND = 4,
}BLITTER_OP_TYPE;

typedef enum
{
    PIXEL_FORMAT_ARGB_8888_PACKED = 1,
    PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT = 2
} PIXEL_FORMAT;

typedef struct
{
    int32_t x, y; /* position of top-left corner */
    int32_t width, height;
}GFXArea;

typedef struct
{
    void *pointer;
    int32_t reserved;   /* for regionID */
    int32_t width, height; /* Dimension of the buffer */
    int32_t stride; /* consider alignment restictions (if any) */
    PIXEL_FORMAT pixelFormat;
} Buffer;

typedef struct
{
 Buffer dest;
    GFXArea destArea;
    Buffer source;
    GFXArea sourceArea;
    uint8_t globalAlpha;
} BlitterOpBlend;

typedef struct
{
    Buffer dest;
    GFXArea destArea;
    int32_t color_argb; /* will be converted to destination format */
} BlitterOpFill;

typedef struct
{
    Buffer dest;
    GFXArea destArea;
    Buffer source;
    GFXArea sourceArea;
} BlitterOpCopy;

typedef struct
{
    Buffer dest;
    GFXArea destArea;
    int32_t color_argb; /* will be converted to destination format */
} BlitterOpShade;

typedef struct
{
    BLITTER_OP_TYPE opType;
    union
    {
        BlitterOpFill  fill;
        BlitterOpShade  shade;
    }op;
}BlitterOp;


typedef struct
{
    int ClientID;
    BlitterOp *Oplist;
	int32_t expectedStatus;
}BlitpopulateTest;

void test_PopulateBlitter()
{

    #define BLITTERPOPULATE_TEST_COUNT 40
	int32_t ClientID = 0,status=0,goodClientID,*pointer1,*pointer2;
	int i = 0;
	char *signature;
	goodClientID = testCommon_createClient(signature,malloc(),free(),&ClientID);
	pointer1= testCommon_CreateGraphicsContext();
	pointer2= testCommon_AllocateContMemory();
	BlitpopulateTest test[BLITTERPOPULATE_TEST_COUNT]=
	{
		{goodClientID,{1,{{1055,0,40,50,20,1}},{{70,80,100,120,1}},CLIENT_ERROR_OK}},
		{goodClientID,{1,{{1055,0,40,50,20,1}},{{70,80,100,120,2}},CLIENT_ERROR_OK}},
		{goodClientID,{1,{{1055,0,40,50,20,2}},{{70,80,100,120,1}},CLIENT_ERROR_OK}},
		{goodClientID,{1,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},CLIENT_ERROR_OK}},
		{goodClientID,{1,{{1055,0,40,500000,20,2}},{{70,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{1,{{1055,0,40,50,2000000,2}},{{70,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{1,{{1055,0,40,50,20,4}},{{70,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{1,{{1055,0,40,50,20,2}},{{70000000,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{1,{{1055,0,40,50,20,2}},{{70,80,100,120,5}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{1,{{1055,0,40,50,2000000,2}},{{70,8000000,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{2,{{1055,0,40,50,20,1}},{{70,80,100,120,1}},CLIENT_ERROR_OK}},
		{goodClientID,{2,{{1055,0,40,50,20,1}},{{70,80,100,120,2}},CLIENT_ERROR_OK}},
		{goodClientID,{2,{{1055,0,40,50,20,2}},{{70,80,100,120,1}},CLIENT_ERROR_OK}},
		{goodClientID,{2,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},CLIENT_ERROR_OK}},
		{goodClientID,{2,{{1055,0,40,500000,20,2}},{{70,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{2,{{1055,0,40,50,2000000,2}},{{70,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{2,{{1055,0,40,50,20,4}},{{70,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{2,{{1055,0,40,50,20,2}},{{70000000,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{2,{{1055,0,40,50,20,2}},{{70,80,100,120,5}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{2,{{1055,0,40,50,2000000,2}},{{70,8000000,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{3,{{1055,0,40,50,20,1}},{{70,80,100,120,1}},CLIENT_ERROR_OK}},
		{goodClientID,{3,{{1055,0,40,50,20,1}},{{70,80,100,120,2}},CLIENT_ERROR_OK}},
		{goodClientID,{3,{{1055,0,40,50,20,2}},{{70,80,100,120,1}},CLIENT_ERROR_OK}},
		{goodClientID,{3,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},CLIENT_ERROR_OK}},
		{goodClientID,{3,{{1055,0,40,500000,20,2}},{{70,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{3,{{1055,0,40,50,2000000,2}},{{70,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{3,{{1055,0,40,50,20,4}},{{70,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{3,{{1055,0,40,50,20,2}},{{70000000,80,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{3,{{1055,0,40,50,20,2}},{{70,80,100,120,5}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{3,{{1055,0,40,50,2000000,2}},{{70,8000000,100,120,2}},CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{4,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},1,CLIENT_ERROR_OK}},
		{goodClientID,{4,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,1}},128,CLIENT_ERROR_OK}},
		{goodClientID,{4,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},255,CLIENT_ERROR_OK}},
		{goodClientID,{4,{{1055,0,40,500000,20,2}},{{70,80,100,120,2}},{{2000,20,800,500000,20,2}},128,CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{4,{{1055,0,40,50,2000000,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},300,CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{4,{{1055,0,40,50,20,4}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},1,CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{4,{{1055,0,40,50,20,2}},{{70000000,80,100,120,2}},{{2000,20,80,50,20,2}},1,CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{4,{{1055,0,40,50,20,2}},{{70,80,100,120,5}},{{2000,20,80,50,20,2}},255,CLIENT_ERROR_BAD_PARAM}},
		{goodClientID,{4,{{1055,0,40,50,2000000,2}},{{70,8000000,100,120,2}},{{2000,20,80,50,20,2}},1,CLIENT_ERROR_BAD_PARAM}},
	};
	for ( i = 0; i < BLITTERPOPULATE_TEST_COUNT; i++)
	{
		status = GFX_populateBlitterOp(test[i].ClientID, test[i].Oplist);
		if (status == test[i].expectedStatus)
		{
			printf("%d, BLITPOPULATE PASSED, %d\n", i, status);
		}
		else
		{
			printf("%d, BLITPOPULATE FAILED, %d\n", i, status);
		}
	}
	/*PostCondition*/
	testCommon_destroyClient();
}
