/* ***************************************************************************

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: daVinci2D.c,v 1.24 2005/11/08 16:41:31 james Exp $

*************************************************************************** */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "hditype.h"

#include "apigui.h"
#include "apigfx.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciconfig.h"
#include "davincidebug.h"
#include "cdi.h"
#ifdef GRAPHICS_BLITTER_DIMENSIONS_TEST
#include "cdi_blitter.h"
#include "blit_init.h"
extern uint8_t *testmem;
#endif

#ifdef GRAPHICS_PERFORMANCE_REPORT
#ifndef GRAPHICS_PERFORMANCE_REPORT_LINEAR
#define GRAPHICS_PERFORMANCE_REPORT_QUICK
#endif

extern STATUS APIDavinci_CreateCanvas(UBYTE *driverType, LONG x, LONG y,
                               LONG width, LONG height,
                               DavinciCanvas **returnResult);
extern STATUS APIGetOSTime(ULONG *ticks);

/******CONFIGURABLE VARIABLES******** */
static uint32_t loop_count = 200;  /* */
static uint32_t set_width = 200; /* canvas width */
static uint32_t set_height = 200; /* canvas width */
static uint16_t delay = 100;       /* delay between tests in ticks (10ms) */
static uint32_t max_loop_count = 100;
/***************************************/
BOOLEAN  guseBlitter;
static uint32_t softwareFillTime , blitterFillTime, fillThreshold,
                softwareCopyTime , blitterCopyTime, copyThreshold,
                softwareResizeTime , blitterResizeTime, resizeThreshold,
                forloopTime4byte, forloopTime1byte , memcpyTime, total_time;
static uint32_t OSD_height = 720;
#ifdef GRAPHICS_RESOLUTION_SD_NTSC
static uint32_t OSD_width = 576;
#elif GRAPHICS_RESOLUTION_SD_PAL
static uint32_t OSD_width = 480;
#endif


 void testing(void)
{
    uint32_t i = 0;

    int32_t status = ERR_DAVINCI_OK;

    status = daVinciGLOB_Lock( 1 );
    
    if ( status == ERR_DAVINCI_OK )
    {
        cdi_refreshLock(0);
        printf("\n Test STARTED \n");
        for(i = 100 ; i <= max_loop_count ; i = i * 2)
        {
            loop_count = i;
            total_time = 0;
            fillTest();   
            Blitter_Vs_SoftwareBlitting_Test(); /* Fill Test */
            Blitter_Vs_SoftwareResizing_Test(150); /*upscaling to 150% */
            Blitter_Vs_SoftwareResizing_Test(66); /*downscaling to 66% */
            copyTest();

            printf("\n*************** Summary ***************\n\n");
         #ifdef GRAPHICS_PERFORMANCE_REPORT_QUICK   
            printf("\n1.Define the switch PLATFORM_GRAPHICS_HW_BLITTER_THRESHOLD:=%d \n", fillThreshold );        
            printf("\n2.Define the switch PLATFORM_GRAPHICS_HW_BLITTER_RESIZE_THRESHOLD:=%d \n", resizeThreshold);
            printf("\n3.Define the switch PLATFORM_GRAPHICS_HW_BLITTER_COPY_THRESHOLD:=%d \n", copyThreshold);
         #endif
            if(forloopTime4byte < memcpyTime)
                printf("\n4.memcpy is found to be slow.Remove the switch -fno-builtin from compiler options and try.\n");
            printf("\n*************** Test Completed ***************\n\n");
            
        }
        cdi_refreshUnLock();
        
        daVinciGLOB_Unlock();
    }    

}
static void fillTest(void)
{
    USHORT rc;
    ULONG ticks1, ticks2, ticks3, ticks4;
    uint32_t  j, width = set_width, height = set_height;
    uint32_t bpp;
    int32_t  factor,max_limit,min_limit; 
    DavinciCanvas* offscreenObj;

    printf("\nFill Operation  [loop count - %d] \n\n", loop_count);  
    rc = APIDavinci_CreateCanvas((UBYTE*)"DYNAMIC_MEMORY", 0, 0, height, width, &offscreenObj);
    if(rc != OK)
    {
        printf("\nFailed to create dynamic memory canvas \n");
        return ;
    }

    max_limit = height;
    min_limit = 0;
#ifdef  GRAPHICS_PERFORMANCE_REPORT_QUICK       
    while(1)                    /* binary search */
    {  
        factor = (max_limit + min_limit)/2;
        
#endif 

#ifdef GRAPHICS_PERFORMANCE_REPORT_LINEAR
    for(factor = 0; factor < set_height; factor++)
    {   
#endif  
        width = factor;
        height = (factor * OSD_width) / OSD_height;

        /* Capturing the time taken by Blitter */
        guseBlitter = TRUE;
        APIGetOSTime(&ticks1);
        for(j = 0; j < loop_count; j++)        
        {
            daVinci2D_FillRect(offscreenObj, 0, 0, width, height);
        }
        APIGetOSTime(&ticks2);
        blitterFillTime= (ticks2 - ticks1)*10;

        OSTimeDly(delay);
        /***************************************/

        /* Capturing the time taken by software */
        guseBlitter = FALSE;
        APIGetOSTime(&ticks3);
        for(j = 0; j < loop_count; j++)        
        {
            daVinci2D_FillRect(offscreenObj, 0, 0, width, height);
        }
        APIGetOSTime(&ticks4);
        softwareFillTime = (ticks4 - ticks3) * 10;
        /****************************************/
        DEBUG_INFO(("\n width - %d, height - %d, s/w time - %d , h/w time - %d\n", width, height, softwareFillTime, blitterFillTime));

        total_time = total_time + (ticks4 - ticks1)*10;
#ifdef  GRAPHICS_PERFORMANCE_REPORT_QUICK
        if( (blitterFillTime == softwareFillTime) || ((max_limit - min_limit) == 1) )/* Threshold found*/
        {
            break;
        }

        if(blitterFillTime > softwareFillTime)
        {
            min_limit = factor;
        }
        else
        {
            max_limit = factor;
        }
    }
    bpp = offscreenObj->driver->pfBytesPerPixel();
    fillThreshold = width * height * bpp;
#endif 
#ifdef GRAPHICS_PERFORMANCE_REPORT_LINEAR
    }
#endif

}





static void Blitter_Vs_SoftwareBlitting_Test(void) 
{
    USHORT rc;
    ULONG ticks1, ticks2, ticks3, ticks4;
    uint32_t  j, width = set_width, height = set_height;
    uint32_t bpp;
    int32_t  factor,max_limit = height,min_limit = 0; 
    DavinciCanvas *offscreenObj, *onscreenObj;

    printf("\nSimple Copy [loop count - %d] \n\n", loop_count);  
    rc = APIDavinci_CreateCanvas((UBYTE*)"DYNAMIC_MEMORY", 0, 0, height, width, &offscreenObj);
    if(rc != OK)
    {
        printf("Failed to create dynamic memory canvas \n");
        return;
    }
        
    rc = APIDavinci_CreateCanvas((UBYTE*)"VISIBLE_SCREEN", 0, 0, height, width, &onscreenObj);
    if(rc != OK)
    {
        printf("Failed to create onscreen canvas \n");  
        return;
    }

    offscreenObj->brushColor = 0xFFFFFF00;
    daVinci2D_FillRect(offscreenObj, 0, 0, width, height);


#ifdef  GRAPHICS_PERFORMANCE_REPORT_QUICK       
    while(1)                    /* binary search */
    {  
        factor = (max_limit + min_limit)/2;        
#endif 

#ifdef GRAPHICS_PERFORMANCE_REPORT_LINEAR
    for(factor = 0; factor < set_height; factor++)
    {   
#endif
        width = factor;
        height = (factor * OSD_width)/OSD_height;
        /* Capturing the time taken by Blitter */
        guseBlitter = TRUE;
        APIGetOSTime(&ticks1);
        for(j = 0; j < loop_count; j++)
        {
            daVinci2D_Blit(onscreenObj, 0, 0, width, height, offscreenObj, 0, 0, width, height,0 , BLITMODE_NO_TRANSPARENT);        
        }
        APIGetOSTime(&ticks2);
        blitterCopyTime= (ticks2 - ticks1)*10;
        /********************************/
        
        OSTimeDly(delay);

        /* Capturing the time taken by software*/
        guseBlitter = FALSE;
        APIGetOSTime(&ticks3);
        for(j = 0; j < loop_count; j++)        
        {
            daVinci2D_Blit(onscreenObj, 0, 0, width, height, offscreenObj, 0, 0, width, height,0 , BLITMODE_NO_TRANSPARENT);        
        }
        APIGetOSTime(&ticks4);
        softwareCopyTime = (ticks4 - ticks3)*10;
        /********************************/        
        
        total_time = total_time + (ticks4 - ticks1)*10;
        DEBUG_INFO(("\n width - %d, height - %d, s/w time - %d , h/w time - %d\n", width, height, softwareCopyTime, blitterCopyTime));
#ifdef  GRAPHICS_PERFORMANCE_REPORT_QUICK                           
        if( (blitterCopyTime == softwareCopyTime) || ((max_limit - min_limit) == 1) )/* Threshold found*/
        {
            break;
        }

        if(blitterCopyTime > softwareCopyTime)
        {
            min_limit = factor;
        }
        else
        {
            max_limit = factor;
        }

    }
    bpp = onscreenObj->driver->pfBytesPerPixel();
    copyThreshold = width*height*bpp;
#endif
#ifdef GRAPHICS_PERFORMANCE_REPORT_LINEAR
    }
#endif     

}


static void Blitter_Vs_SoftwareResizing_Test(ULONG zoom_percent) 
{
    USHORT rc;
    ULONG ticks1, ticks2, ticks3, ticks4;
    uint32_t  j, width = set_width, height = set_height;
    uint32_t bpp;
    int32_t  factor,max_limit = height,min_limit = 0; 
    int32_t SX1, SY1, SX2, SY2, DX1, DY1, DX2, DY2;
    DavinciCanvas *offscreenObj, *onscreenObj;

    printf("\nResize Copy for zoom %d percent ,  [loop count - %lu] \n\n", loop_count, zoom_percent);  
    rc = APIDavinci_CreateCanvas((UBYTE*)"DYNAMIC_MEMORY", 0, 0, height, width, &offscreenObj);
    if(rc != OK)
    {
        printf("Failed to create dynamic memory canvas \n");
        return;
    }
        
    rc = APIDavinci_CreateCanvas((UBYTE*)"VISIBLE_SCREEN", 0, 0, height, width, &onscreenObj);
    if(rc != OK)
    {
        printf("Failed to create onscreen canvas \n");  
        return;
    }
    
        max_limit = height;
        min_limit = 0;
#ifdef  GRAPHICS_PERFORMANCE_REPORT_QUICK       
    while(1)                    /* binary search */
    {  
        factor = (max_limit + min_limit)/2;        
#endif 

#ifdef GRAPHICS_PERFORMANCE_REPORT_LINEAR
    for(factor = 0; factor < set_height; factor++)
    {   
#endif
            width = factor;
            height = (factor * OSD_width)/OSD_height;
            SX1 = 0; SX2 = width;
            SY1 = 0; SY2 = height;

            DX1 = 0; DX2 = (width * zoom_percent) / 100;
            DY1 = 0; DY2 = (height * zoom_percent) / 100;
            
            /* Capturing the time taken by Blitter */
            guseBlitter = TRUE;
            APIGetOSTime(&ticks1);
            for(j = 0; j < loop_count; j++)        
            {
              daVinci2D_Blit(onscreenObj,DX1, DY1, DX2, DY2 , offscreenObj, SX1, SY1, SX2, SY2, 0 , BLITMODE_NO_TRANSPARENT);
            }
            APIGetOSTime(&ticks2);
            blitterResizeTime = (ticks2 - ticks1)*10;
            /********************************/
                    
            /* Capturing the time taken by software*/
            guseBlitter = FALSE;
            
            OSTimeDly(delay);
            
            APIGetOSTime(&ticks3);
            for(j = 0; j < loop_count; j++)        
            {
              daVinci2D_Blit(onscreenObj, DX1, DY1, DX2, DY2 , offscreenObj, SX1, SY1, SX2, SY2, 0 , BLITMODE_NO_TRANSPARENT);
            }
            APIGetOSTime(&ticks4);
            softwareResizeTime = (ticks4 - ticks3)*10;
            /********************************/
                    
            total_time = total_time + (ticks4 - ticks1)*10;
            DEBUG_INFO(("\n width - %d, height - %d, s/w time - %d , h/w time - %d\n", width, height, softwareResizeTime, blitterResizeTime));
#ifdef  GRAPHICS_PERFORMANCE_REPORT_QUICK                   
            if( (blitterResizeTime == softwareResizeTime) || ((max_limit - min_limit) == 1) )/* Threshold found*/
            {
                break;
            }

            if(blitterResizeTime > softwareResizeTime)
            {
                min_limit = factor;
            }
            else
            {
                max_limit = factor;
            }
            

        }
        bpp = onscreenObj->driver->pfBytesPerPixel();
       resizeThreshold = width*height*bpp;
#endif
#ifdef GRAPHICS_PERFORMANCE_REPORT_LINEAR
    }
#endif    

}



void copyTest(void)
{
    uint32_t *src32, *dest32, *tempDest32, *tempSrc32, i, j;
    uint8_t  *src8, *dest8, *tempDest8, *tempsrc8;
    uint32_t memSize = 256 * 1024;
    ULONG ticks1, ticks2;
    uint32_t copyLoopCount = loop_count / 2;

    printf("\n Compare copy Test  [loop count - %d]  \n",copyLoopCount);  

    src32 = (uint32_t*)daVinciHEAP_allocate(memSize, DAVINCI_HEAP_USER_SCRATCH);
    dest32 = (uint32_t*)daVinciHEAP_allocate(memSize, DAVINCI_HEAP_USER_SCRATCH); 
    if(src32 == NULL || dest32 == NULL)
    {
        printf("\n Compare copy Test():Failed to allocate memory \n");
        return ;
    }
    tempSrc32 = src32;
    tempDest32 = dest32;
    
    src8 = (uint8_t *)src32;
    dest8 = (uint8_t *)dest32;
    tempsrc8 = src8;
    tempDest8 = dest8;

     memcpy(dest32, src32, memSize);
    
    /*** Capturing the copy time taken by memcpy ***/
    APIGetOSTime(&ticks1);
    for(j = 0; j < copyLoopCount; j++)
    {   
        memcpy(dest32, src32, memSize);
    }
    
    APIGetOSTime(&ticks2);
    memcpyTime = (ticks2 - ticks1)*10;
    /*************************************************/        

    /* Capturing the copy time taken by for-loop */
    APIGetOSTime(&ticks1);

    for(j = 0; j < copyLoopCount; j++)
    {
        src32 = tempSrc32;
        dest32 = tempDest32;

        for(i = 0; i < memSize/4 ; i++)
        {
            *dest32++ = *src32++;
        }
    }
    
    APIGetOSTime(&ticks2);
    forloopTime4byte = (ticks2 - ticks1)*10;
    /*********************************************/ 
    
    /* Capturing the copy time taken by for-loop */
    APIGetOSTime(&ticks1);

    for(j = 0; j < copyLoopCount; j++)
    {
        src8 = tempsrc8;
        dest8 = tempDest8;

        for(i = 0; i < memSize; i++)
        {
            *dest8++ = *src8++;
        }
    }
    APIGetOSTime(&ticks2);
    forloopTime1byte = (ticks2 - ticks1)*10;
    /*********************************************/

    printf("\ntime taken by for-loop copy for 4-byte - %d ms , for 1-byte - %d, memcpy - %d ms \n",forloopTime4byte, forloopTime1byte, memcpyTime);


}
#endif

#ifdef GRAPHICS_BLITTER_DIMENSIONS_TEST

/*
    void BlitterCopyAreaRectWidthThresholdTest(void)
    This function can be used to get the max width value that the Blitter can take.

    Approach: Source and destination rectangles are constructed with a constant height(height=1) and width incrementing by 1 in iterations and given to Blitter for copy operation.
    Blitter will return Bad Param error when the width value crosses the threshold.

*/

void BlitterCopyAreaRectWidthThresholdTest(void)
{
    uint32_t maxWidth=0,tempWidth=1;
    BlitterCopyAreaOperation copyAreaOperation = { {0} };
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };
    do
    {
        copyAreaOperation.srcArea.position.x = 0;
        copyAreaOperation.srcArea.position.y = 0;
        copyAreaOperation.srcArea.dimension.width = tempWidth;
        copyAreaOperation.srcArea.dimension.height = 1;
        copyAreaOperation.globalBlendingFactor = 255;

        copyAreaOperation.src.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
        copyAreaOperation.src.buffer.bitmap.data = (uint8_t*)testmem;
        copyAreaOperation.src.buffer.bitmap.dimension.width = tempWidth;
        copyAreaOperation.src.buffer.bitmap.dimension.height = 1;
        copyAreaOperation.src.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED ;
        copyAreaOperation.src.buffer.bitmap.clutPixelFormat = 0;
        copyAreaOperation.src.buffer.bitmap.clut = NULL;
        copyAreaOperation.src.buffer.bitmap.numBytesPerLine = copyAreaOperation.src.buffer.bitmap.dimension.width * BYTES_PER_PIXEL_ARGB32;

        copyAreaOperation.dstPosition.x = 0;
        copyAreaOperation.dstPosition.y = 0;
        copyAreaOperation.dst.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
        copyAreaOperation.dst.buffer.bitmap.data = (uint8_t*)(testmem + (1*tempWidth*BYTES_PER_PIXEL_ARGB32));
        copyAreaOperation.dst.buffer.bitmap.dimension.width = tempWidth;
        copyAreaOperation.dst.buffer.bitmap.dimension.height = 1;
        copyAreaOperation.dst.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED ;
        copyAreaOperation.dst.buffer.bitmap.clutPixelFormat = 0;
        copyAreaOperation.dst.buffer.bitmap.clut = NULL;
        copyAreaOperation.dst.buffer.bitmap.numBytesPerLine = copyAreaOperation.dst.buffer.bitmap.dimension.width * BYTES_PER_PIXEL_ARGB32;

        operation.operation = BLITTER_OPERATION_COPY_AREA;
        operation.parameters = &copyAreaOperation;
        operationList.operationList = &operation;
        operationList.operationListLength = 1UL;
        Blitter_Lock(0);
        if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
        {
            DBG((CVR_FTL, MOD_DAL, "CopyArea failed: errno = %d\n", errno));
            maxWidth = tempWidth;
        }
        tempWidth++;
        Blitter_UnLock();
    }while(!maxWidth);

    printf("Blitter Width threshold for Copy operation:%d\n",(maxWidth -1));

}

/*
    void BlitterCopyAreaRectHeightThresholdTest(void)
    This function can be used to get the max height value that the Blitter can take.

    Approach: Source and destination rectangles are constructed with a constant width(width=1) and height incrementing by 1 in iterations and given to blitter for copy operation.
    Blitter will return Bad Param error when the height value crosses the threshold.

*/

void BlitterCopyAreaRectHeightThresholdTest(void)
{
    uint32_t maxHeight = 0,tempHeight=1;
    BlitterCopyAreaOperation copyAreaOperation = { {0} };
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };

    do
    {
        copyAreaOperation.srcArea.position.x = 0;
        copyAreaOperation.srcArea.position.y = 0;
        copyAreaOperation.srcArea.dimension.width = 1;
        copyAreaOperation.srcArea.dimension.height = tempHeight;
        copyAreaOperation.globalBlendingFactor = 255;

        copyAreaOperation.src.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
        copyAreaOperation.src.buffer.bitmap.data = (uint8_t*)testmem;
        copyAreaOperation.src.buffer.bitmap.dimension.width = 1;
        copyAreaOperation.src.buffer.bitmap.dimension.height = tempHeight;
        copyAreaOperation.src.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED ;
        copyAreaOperation.src.buffer.bitmap.clutPixelFormat = 0;
        copyAreaOperation.src.buffer.bitmap.clut = NULL;
        copyAreaOperation.src.buffer.bitmap.numBytesPerLine = copyAreaOperation.src.buffer.bitmap.dimension.width * BYTES_PER_PIXEL_ARGB32;

        copyAreaOperation.dstPosition.x = 0;
        copyAreaOperation.dstPosition.y = 0;
        copyAreaOperation.dst.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
        copyAreaOperation.dst.buffer.bitmap.data = (uint8_t*)(testmem + (1*tempHeight*BYTES_PER_PIXEL_ARGB32));
        copyAreaOperation.dst.buffer.bitmap.dimension.width = 1;
        copyAreaOperation.dst.buffer.bitmap.dimension.height = tempHeight;
        copyAreaOperation.dst.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED ;
        copyAreaOperation.dst.buffer.bitmap.clutPixelFormat = 0;
        copyAreaOperation.dst.buffer.bitmap.clut = NULL;
        copyAreaOperation.dst.buffer.bitmap.numBytesPerLine = copyAreaOperation.dst.buffer.bitmap.dimension.width * BYTES_PER_PIXEL_ARGB32;

        operation.operation = BLITTER_OPERATION_COPY_AREA;
        operation.parameters = &copyAreaOperation;
        operationList.operationList = &operation;
        operationList.operationListLength = 1UL;
        Blitter_Lock(0);
        if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
        {
            DBG((CVR_FTL, MOD_DAL, "CopyArea failed: errno = %d\n", errno));
            maxHeight = tempHeight;
        }
        tempHeight++;
        Blitter_UnLock();
    }while(!maxHeight);

    printf("Blitter Height threshold for Copy operation:%d\n",(maxHeight-1));

}

#endif



