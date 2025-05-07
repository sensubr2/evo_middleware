#include <string.h>
#include "type.h"

#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "api_dvci.h"
#include "apigfx.h"
#include "apigui32.h"
#include "davinciheap.h"
#include "davinci_canvascache.h"



/*
 * Logic: 
 *  1. Create an image1 with cacheID as 255 
 *      Expected Behavior:
 *          Image has to be created        
 *  2. Create an image2 with cacheID as 256 
 *      Expected Behavior:
 *          Image has to be created
 *  3. Decode the images
 *      Expected Behavior:
 *          Both the images has to be decoded
 *  4. Render the images in the visible screen
 *      Expected Behavior:
 *          Both the images has to be displayed in the visible screen 
 *  4_1. Destroy the canvas
 *      Expected Behavior:
 *          Both the canvas has to be destroyed
 *  5. Purge the cache
 *      Expected Behavior:
 *          Both the images has to be flushed from the cache 
 *  6. Create and decode an image3 with cacheID as 255 
 *      Expected Behavior:
 *          New Image has to be decoded
 *  7. Render the image in the visible screen
 *      Expected Behavior:
 *          New Image has to be displayed in the screen 
 *  7_1. Destroy the canvas
 *      Expected Behavior:
 *          New canvas has to be destroyed
 */
#include "image1.h"
#include "image2.h"
#include "image3.h"

void FuntionalTest_PurgeImageCaching(void);
void FuntionalTest_Purge_WO_FreeImageCaching(void);


void FuntionalTest_PurgeImageCaching(void)
{
    DavinciCanvas *returnCanvasID1 = NULL;
    DavinciCanvas *returnCanvasID2 = NULL;
    DavinciCanvas *returnCanvasID3 = NULL;
    DavinciCanvas *visibleScreenCanvas = NULL;
    STATUS errorCode = ERR_DAVINCI_BADPARAM;
    LONG ImageWidth = 0;
    LONG ImageHeigth = 0;
    LONG destStartX = 100;
    LONG destStartY = 100;

    printf("Enter the test case FuntionalTest_PurgeImageCaching\n");

    errorCode = APIDavinci_CreateCanvas("VISIBLE_SCREEN", 0, 0, 1280, 716, &visibleScreenCanvas);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To create visible canvas [%d]\n", __LINE__, errorCode);
    }

    APIDavinci_ClearRect(visibleScreenCanvas, 0, 0, 1280, 716);
    
    errorCode = APIDavinci_CreateCachedCanvasFromImageData("DYNAMIC_MEMORY", 
                                                image1, image1_size, 0, 255, 255, &returnCanvasID1);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To create canvas image1[%d]\n", __LINE__, errorCode);
    }
    errorCode = APIDavinci_CreateCachedCanvasFromImageData("DYNAMIC_MEMORY", 
                                                image2, image2_size, 0, 256, 255, &returnCanvasID2);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To create canvas image2[%d]\n", __LINE__, errorCode);
    }

    errorCode = APIDavinci_GetRealCanvasDimensions(returnCanvasID1, &ImageWidth, &ImageHeigth);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To get image1 dimesnsion [%d]\n", __LINE__, errorCode);
    }

    errorCode = APIDavinci_Blit(visibleScreenCanvas, destStartX, destStartY, 
                                                destStartX + ImageWidth - 1, 
                                                destStartY + ImageHeigth - 1, 
                                returnCanvasID1, 0, 0, ImageWidth - 1, ImageHeigth - 1, 
                                                0, BLITMODE_NO_TRANSPARENT);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To blit Image1 to visible [%d]\n", __LINE__, errorCode);
    }

    destStartX += 300;

    errorCode = APIDavinci_GetRealCanvasDimensions(returnCanvasID2, &ImageWidth, &ImageHeigth);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To get image2 dimesnsion [%d]\n", __LINE__, errorCode);
    }


    
    errorCode = APIDavinci_Blit(visibleScreenCanvas, destStartX, destStartY, 
                                                destStartX + ImageWidth - 1, 
                                                destStartY + ImageHeigth - 1, 
                                returnCanvasID2, 0, 0, ImageWidth - 1, ImageHeigth - 1, 
                                                0, BLITMODE_NO_TRANSPARENT);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To blit Image2 to visible [%d]\n", __LINE__, errorCode);
    }

    OSTimeDly(1000);

    APIDavinci_ClearRect(visibleScreenCanvas, 0, 0, 1280, 716);

    APIDavinci_DestroyCanvas(&returnCanvasID1);
    returnCanvasID1 = NULL;
    APIDavinci_DestroyCanvas(&returnCanvasID2);
    returnCanvasID2 = NULL;
    
    APIDavinci_PurgeCanavsCache(NULL, 0);
    
    errorCode = APIDavinci_CreateCachedCanvasFromImageData("DYNAMIC_MEMORY", 
                                                image3, image3_size, 0, 255, 255, &returnCanvasID1);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To create canvas image3[%d]\n", __LINE__, errorCode);
    }

    destStartX = 100;

    errorCode = APIDavinci_GetRealCanvasDimensions(returnCanvasID1, &ImageWidth, &ImageHeigth);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To get image2 dimesnsion [%d]\n", __LINE__, errorCode);
    }


    
    errorCode = APIDavinci_Blit(visibleScreenCanvas, destStartX, destStartY, 
                                                destStartX + ImageWidth - 1, 
                                                destStartY + ImageHeigth - 1, 
                                returnCanvasID1, 0, 0, ImageWidth - 1, ImageHeigth - 1, 
                                                0, BLITMODE_NO_TRANSPARENT);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_PurgeImageCaching %d> Unable To blit Image3 to visible [%d]\n", __LINE__, errorCode);
    }

    OSTimeDly(1000);

    APIDavinci_DestroyCanvas(&returnCanvasID1);
    returnCanvasID1 = NULL;

    APIDavinci_PurgeCanavsCache(NULL, 0);

    printf("Exit the test case FuntionalTest_PurgeImageCaching\n");
}

/*
 * Logic: 
 *  1. Create an image1 with cacheID as 255 
 *      Expected Behavior:
 *          Image has to be created        
 *  2. Create an image2 with cacheID as 256 
 *      Expected Behavior:
 *          Image has to be created
 *  3. Decode the images
 *      Expected Behavior:
 *          Both the images has to be decoded
 *  4. Render the images in the visible screen
 *      Expected Behavior:
 *          Both the images has to be displayed in the visible screen 
 *  5. Purge the cache
 *      Expected Behavior:
 *          Purge should not work 
 *  6. Create and decode an image3 with cacheID as 255 
 *      Expected Behavior:
 *          Image1 has to be decoded
 *  7. Render the image in the visible screen
 *      Expected Behavior:
 *          Image1 has to be displayed in the screen 
 *  7_1. Destroy all canvas
 *      Expected Behavior:
 *          All the canvas has to be destroyed
 
 */
 
void FuntionalTest_Purge_WO_FreeImageCaching(void)
{
    DavinciCanvas *returnCanvasID1 = NULL;
    DavinciCanvas *returnCanvasID2 = NULL;
    DavinciCanvas *returnCanvasID3 = NULL;
    DavinciCanvas *visibleScreenCanvas = NULL;
    STATUS errorCode = ERR_DAVINCI_BADPARAM;
    LONG ImageWidth = 0;
    LONG ImageHeigth = 0;
    LONG destStartX = 100;
    LONG destStartY = 100;

    printf("Enter the test case FuntionalTest_Purge_WO_FreeImageCaching\n");

    errorCode = APIDavinci_CreateCanvas("VISIBLE_SCREEN", 0, 0, 1280, 716, &visibleScreenCanvas);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To create visible canvas [%d]\n", __LINE__, errorCode);
    }
    APIDavinci_ClearRect(visibleScreenCanvas, 0, 0, 1280, 716);
    errorCode = APIDavinci_CreateCachedCanvasFromImageData("DYNAMIC_MEMORY", 
                                                image1, image1_size, 0, 255, 255, &returnCanvasID1);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To create canvas image1[%d]\n", __LINE__, errorCode);
    }
    errorCode = APIDavinci_CreateCachedCanvasFromImageData("DYNAMIC_MEMORY", 
                                                image2, image2_size, 0, 256, 255, &returnCanvasID2);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To create canvas image2[%d]\n", __LINE__, errorCode);
    }

    errorCode = APIDavinci_GetRealCanvasDimensions(returnCanvasID1, &ImageWidth, &ImageHeigth);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To get image1 dimesnsion [%d]\n", __LINE__, errorCode);
    }

    errorCode = APIDavinci_Blit(visibleScreenCanvas, destStartX, destStartY, 
                                                destStartX + ImageWidth - 1, 
                                                destStartY + ImageHeigth - 1, 
                                returnCanvasID1, 0, 0, ImageWidth - 1, ImageHeigth - 1, 
                                                0, BLITMODE_NO_TRANSPARENT);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To blit Image1 to visible [%d]\n", __LINE__, errorCode);
    }

    destStartX += 300;

    errorCode = APIDavinci_GetRealCanvasDimensions(returnCanvasID2, &ImageWidth, &ImageHeigth);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To get image2 dimesnsion [%d]\n", __LINE__, errorCode);
    }


    
    errorCode = APIDavinci_Blit(visibleScreenCanvas, destStartX, destStartY, 
                                                destStartX + ImageWidth - 1, 
                                                destStartY + ImageHeigth - 1, 
                                returnCanvasID2, 0, 0, ImageWidth - 1, ImageHeigth - 1, 
                                                0, BLITMODE_NO_TRANSPARENT);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To blit Image2 to visible [%d]\n", __LINE__, errorCode);
    }

    OSTimeDly(1000);

   APIDavinci_ClearRect(visibleScreenCanvas, 0, 0, 1280, 716);

    APIDavinci_PurgeCanavsCache(NULL, 0);
    
    errorCode = APIDavinci_CreateCachedCanvasFromImageData("DYNAMIC_MEMORY", 
                                                image3, image3_size, 0, 255, 255, &returnCanvasID3);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To create canvas image3[%d]\n", __LINE__, errorCode);
    }

    destStartX = 100;

    errorCode = APIDavinci_GetRealCanvasDimensions(returnCanvasID3, &ImageWidth, &ImageHeigth);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To get image2 dimesnsion [%d]\n", __LINE__, errorCode);
    }


    
    errorCode = APIDavinci_Blit(visibleScreenCanvas, destStartX, destStartY, 
                                                destStartX + ImageWidth - 1, 
                                                destStartY + ImageHeigth - 1, 
                                returnCanvasID3, 0, 0, ImageWidth - 1, ImageHeigth - 1, 
                                                0, BLITMODE_NO_TRANSPARENT);
    if(errorCode != ERR_DAVINCI_OK)
    {
        printf("FuntionalTest_Purge_WO_FreeImageCaching %d> Unable To blit Image3 to visible [%d]\n", __LINE__, errorCode);
    }

    OSTimeDly(1000);

    APIDavinci_DestroyCanvas(&returnCanvasID3);
    returnCanvasID3 = NULL;
    APIDavinci_DestroyCanvas(&returnCanvasID1);
    returnCanvasID1 = NULL;
    APIDavinci_DestroyCanvas(&returnCanvasID2);
    returnCanvasID2 = NULL;
    APIDavinci_PurgeCanavsCache(NULL, 0);

    printf("Exit the test case FuntionalTest_Purge_WO_FreeImageCaching\n");
}

/* Please add the below code in eventman.c */
/*
STATUS KeyHandler(ULONG event, void *payload)
{
        case EV_IR_KEY_MUTE:
        {
            static int testFn = 0;

            if(testFn == 0)
            {
                FuntionalTest_PurgeImageCaching();
                testFn = 1;
            }
            else if (testFn == 1)
            {
                FuntionalTest_Purge_WO_FreeImageCaching();
                testFn = 0;
            }
            ret_status = STATUS_DEFER_DEFAULT;
        }
}        
*/



