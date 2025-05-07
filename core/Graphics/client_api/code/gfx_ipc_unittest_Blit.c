#include<stdio.h>
#include<inttypes.h>
#include "gfx_clientapi.h"

typedef struct
{
    int ClientID;
    BlitterOp Oplist;
	int32_t expectedStatus;
}BlitpopulateTest;
#define BLITTERPOPULATE_TEST_COUNT 22

void test_Blit()
{
int32_t goodClientID = 1,status=0,*pointer1,*pointer2;
	int i = 0;

    goodClientID = testCommon_createClient();

    pointer1 = testCommon_CreateGraphicsContext();
   
    pointer2 = testCommon_AllocateContMemory();
    
    printf("INSIDE:test_Blit >>>>>>>>>\n");
    
    BlitpopulateTest test[BLITTERPOPULATE_TEST_COUNT]=
	{
            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 ,15, 1280,720,1280,720,0xFFFFFFFF},CLIENT_ERROR_OK},
            {1,1,{.fill = pointer1,0,0,1281,720, 1280*4 ,15, 0,0,1280,720,0xFFFFFFFF},CLIENT_ERROR_DOES_NOT_EXIST},
            {1,1,{.fill = pointer1,0,0,1280,721, 1280*4 ,15, 0,0,1280,720,0xFFFFFFFF},CLIENT_ERROR_DOES_NOT_EXIST},  
            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 ,15, 0,0,1281,720,0xFFFFFFFF}, CLIENT_ERROR_OK},  
            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 ,15, 0,0,1280,721,0xFFFFFFFF}, CLIENT_ERROR_OK}, 

            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 ,15,1,0,1280,720,0xFFFFFFFF}, CLIENT_ERROR_OK}, 
            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 ,15, 0,1,1280,720,0xFFFFFFFF}, CLIENT_ERROR_OK}, 
            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 ,15 ,-1,0,1280,720,0xFFFFFFFF},CLIENT_ERROR_OK}, 
            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 ,15,0,-1,1280,720,0xFFFFFFFF}, CLIENT_ERROR_OK}, 
            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 ,15, -1,-1,1280,720,0xFFFFFFFF}, CLIENT_ERROR_OK},
            {1,1,{.fill = 0XAAAA,  0,0,1280,720,1280*4 ,15, 0,-1,1280,720,0xFFFFFFFF}, CLIENT_ERROR_DOES_NOT_EXIST},
            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 ,15, 0,0,1279,719,0xFF000000}, CLIENT_ERROR_OK},
            {1,1,{.fill = pointer1,0,0,1280,720, 1280*4 , 15,0,0,300,300,0xFFFFFFFF},CLIENT_ERROR_OK},

            {1,4,{.blend = pointer1,0,0,1280,720, 1280*4 ,15,600,600,100,100,pointer1,0,0,1280,720, 1280*4,15 ,0,0,1281,721, 255},CLIENT_ERROR_OK},

            {1,3,{.copy = pointer1,0,0,1280,720, 1280*4 ,15,600,600,100,100,pointer1,0,0,1280,720, 1280*4, 15 ,1,0,1280,720},CLIENT_ERROR_OK},

            {1,2,{.shade = pointer1,0,0,1280,720,1280*4,15,300,300,1200,200,0x0AFF0000},CLIENT_ERROR_OK},

            {1,4,{.blend = pointer1,0,0,1280,720, 1280*4 ,15,600,600,100,100,pointer1,0,0,1281,720, 1280*4,15 ,0,0,1280,720, 255},CLIENT_ERROR_DOES_NOT_EXIST},
            
            {1,3,{.copy = pointer1,0,0,1280,720, 1280*4 ,15,600,600,100,100,pointer1,0,0,1280,721, 1280*4, 15 ,1,0,1280,720},CLIENT_ERROR_DOES_NOT_EXIST},

            {1,2,{.shade = pointer1,0,0,1282,720,1280*4,15,300,300,1200,200,0x0AFF0000},CLIENT_ERROR_DOES_NOT_EXIST},
            
            {1,2,{.shade = pointer1,0,0,1280,720,1280*4,15,300,300,200,200,0x0AFF0000},CLIENT_ERROR_OK},

            {1,3,{.copy = pointer1,0,0,1280,720, 1280*4,15,500,500,100,100,pointer1,0,0,1280,720,1280*4,15,0,0,300,300},CLIENT_ERROR_OK},

            {1,4,{.blend = pointer1,0,0,1280,720, 1280*4 ,15,600,600,100,100,pointer1,0,0,1280,720, 1280*4,15 ,0,0,300,300, 255},CLIENT_ERROR_OK},
        
       #if 0
            /* Structure is according to previous API Format when enabled need to use the current API format */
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
            {goodClientID,{3,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},{{100,200,50,70,2}},CLIENT_ERROR_OK}},
            {goodClientID,{3,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},{{100,200,50,70,2}},CLIENT_ERROR_OK}},
            {goodClientID,{3,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,1}},{{100,200,50,70,1}},CLIENT_ERROR_OK}},
            {goodClientID,{3,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},{{100,200,50,70,2}},CLIENT_ERROR_OK}},
            {goodClientID,{3,{{1055,0,40,500000,20,2}},{{70,80,100,120,2}},{{2000,20,800,500000,20,2}},{{100,200,50,70,2}},CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{3,{{1055,0,40,50,2000000,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},{{100,200,50,70,2}},CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{3,{{1055,0,40,50,20,4}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},{{100,200,50,70,2}},CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{3,{{1055,0,40,50,20,2}},{{70000000,80,100,120,2}},{{2000,20,80,50,20,2}},{{100,200,50,70,2}},CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{3,{{1055,0,40,50,20,2}},{{70,80,100,120,5}},{{2000,20,80,50,20,2}},{{100,200,50,70,2}},CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{3,{{1055,0,40,50,2000000,2}},{{70,8000000,100,120,2}},{{2000,20,80,50,20,2}},{{100,200,50,70,2}},CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{4,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},255,CLIENT_ERROR_OK}},
            {goodClientID,{4,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},1,CLIENT_ERROR_OK}},
            {goodClientID,{4,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,1}},128,CLIENT_ERROR_OK}},
            {goodClientID,{4,{{1055,0,40,50,20,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},255,CLIENT_ERROR_OK}},
            {goodClientID,{4,{{1055,0,40,500000,20,2}},{{70,80,100,120,2}},{{2000,20,800,500000,20,2}},128,CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{4,{{1055,0,40,50,2000000,2}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},300,CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{4,{{1055,0,40,50,20,4}},{{70,80,100,120,2}},{{2000,20,80,50,20,2}},1,CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{4,{{1055,0,40,50,20,2}},{{70000000,80,100,120,2}},{{2000,20,80,50,20,2}},1,CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{4,{{1055,0,40,50,20,2}},{{70,80,100,120,5}},{{2000,20,80,50,20,2}},255,CLIENT_ERROR_BAD_PARAM}},
            {goodClientID,{4,{{1055,0,40,50,2000000,2}},{{70,8000000,100,120,2}},{{2000,20,80,50,20,2}},1,CLIENT_ERROR_BAD_PARAM}},
    #endif    

    };

    int blitTestStat[BLITTERPOPULATE_TEST_COUNT] =
    {
        
        CLIENT_ERROR_UNKNOWN,
        -1,
        -1,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_OK,
        CLIENT_ERROR_OK,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_UNKNOWN,
        CLIENT_ERROR_UNKNOWN,
        -1,
        -1,
        -1,
        CLIENT_ERROR_OK,
        CLIENT_ERROR_OK,
        CLIENT_ERROR_OK
    };
    
    printf("After initialization >>>>>>>>>\n");
    for (i = 0; i < BLITTERPOPULATE_TEST_COUNT; i++)
	{
        printf("\n\n New blit - %d \n\n",i );

        printf("SourceBuffer:ClientID - %d OpType - %d Pointer %p [width height] - %d %d\n",test[i].ClientID,test[i].Oplist.opType,test[i].Oplist.op.copy.source.pointer,test[i].Oplist.op.copy.source.width,test[i].Oplist.op.copy.source.height);
        printf("srcArea:x y - [%d %d] width height - [%d %d]\n",test[i].Oplist.op.copy.sourceArea.x,test[i].Oplist.op.copy.sourceArea.y,test[i].Oplist.op.copy.sourceArea.width,test[i].Oplist.op.copy.sourceArea.height);
       
        printf("DestBuffer:ClientID - %d OpType - %d Pointer %p [width height] - %d %d\n",test[i].ClientID,test[i].Oplist.opType,test[i].Oplist.op.copy.dest.pointer,test[i].Oplist.op.copy.dest.width,test[i].Oplist.op.copy.dest.height);
        printf("DestArea:x y - [%d %d] width height - [%d %d]\n",test[i].Oplist.op.copy.destArea.x,test[i].Oplist.op.copy.destArea.y,test[i].Oplist.op.copy.destArea.width,test[i].Oplist.op.copy.destArea.height);
        printf("color is %x\n",test[i].Oplist.op.fill.color_argb);

        status = GFX_populateBlitterOp(test[i].ClientID, &test[i].Oplist);
        
        if (status == test[i].expectedStatus )
        {
            printf("GFX_populateBlitterOp Passed %d\n",status);
        }
        else
        {
            
            printf("GFX_populateBlitterOp  %d Testcase Failed  %d\n",i, status);
        }

        if (status != CLIENT_ERROR_OK)
        {
            continue;
        }
        
        status = GFX_freezeOSD(1);
        if (status != CLIENT_ERROR_OK)
        {
                printf("GFX_freezePlane: status is %d\n", status);
      
        }
        status = GFX_blit(test[i].ClientID);
		if (status == blitTestStat[i])
		{
			printf("%d, BLIT OPERATION PASSED, %d\n", i, status);
		}
		else
		{
			printf("%d, BLIT OPERATION FAILED, %d\n", i, status);
		}
        GFXArea updatedArea;
        updatedArea.height = 720;
        updatedArea.width = 1280;
        updatedArea.x = 0;
        updatedArea.y = 0;
        status = GFX_unfreezeOSD(1, &updatedArea);
        if (status != CLIENT_ERROR_OK)
        {
            printf("GFX_unfreezePlane status is %d\n",status);
        }    
	}
	/*PostCondition*/
	testCommon_destroyClient();
}

