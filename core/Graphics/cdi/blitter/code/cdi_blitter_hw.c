/* ******************************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  Project Name        : MHC-Graphics
*  Task/Module Name    : blitter
*  File Name           : blitter.h
*  Description         :This file would be used to define  Graphics interface for blitter.
*  Author              :Isha
*********************************************************************************************/

#include <string.h> /*memset*/
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/
#include <errno.h> /*Required for real function*/
#include <blitter.h>
#include "davincidebug.h" /*GRAPHICS_CDI_DEBUG_OUTPUT*/
#include "cdi_config.h"
#include "cdi.h" /*CDI_OK*/
#include "cdi_blitter.h" /*BLITTER PROTOTYPE*/
#include "blitter_hw_int.h"
#include "blit_init.h"
#include "blit_list.h"
#include "davinci_profiling.h"

#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER

static uint32_t numOfOperations = 0;
static BlitterCopyAreaOperation copyAreaOp[MAX_OPERATION_FOR_BLITTER_LIST] = {{{ 0 }}};
static BlitterOperation blitOperation[MAX_OPERATION_FOR_BLITTER_LIST] = {{ 0 }};
static BlitterOperationList blitOpList = { 0 };

static BOOLEAN isMemoryOverlap(uint8_t *dstMem,uint8_t *srcMem,uint32_t size);

static void blitterListMemmove(uint8_t *dstMem,uint8_t *srcMem,uint32_t blitterCopyWidth, uint32_t blitterCopyHeight);

static STATUS getBestRectangleDimensions(uint32_t size,uint32_t *blitterCopyWidth,uint32_t *blitterCopyHeight);

static STATUS getBlitterDimensionsForNonOverlappedCopy(uint32_t sourceSizeInPixels,
                                        uint32_t *blitterCopyWidth,
                                        uint32_t *blitterCopyHeight,
                                        uint32_t *pixelsRemaining);

static STATUS getBlitterDimensionsForOverlappedCopy(uint32_t sourceSizeInPixels,
                                        uint32_t overlapSizeInPixels,
                                        uint32_t *blitterCopyWidth,
                                        uint32_t *blitterCopyHeight,
                                        uint32_t *pixelsRemaining);

#endif

int32_t BlitterHW_FillArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY, int32_t srcWidth,
                    int32_t srcHeight, uint32_t fillColor)
{
    int32_t status = BLITTER_ERR_OK;
    BlitterFillAreaOperation fillOperation = {{0} };
    BlitterOperationList operationList = { 0 };
    BlitterOperation blitOp = { 0 };

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    fillOperation.area.position.x = srcX + srcCanvas->driverData->x;
    fillOperation.area.position.y = srcY + srcCanvas->driverData->y;
    fillOperation.area.dimension.width = srcWidth;
    fillOperation.area.dimension.height = srcHeight;
    fillOperation.solidColourPixel = fillColor;

    DBG((CVR_FRQ, MOD_DAL, "HW FillArea XYWH[%d %d %d %d]\n", srcX, srcY, srcWidth, srcHeight));

    Blitter_GetBlitBufferExFromCanvas(srcCanvas, &fillOperation.dst);

    blitOp.operation = BLITTER_OPERATION_FILL_AREA;
    blitOp.parameters = &fillOperation;
    operationList.operationList  = &blitOp;
    operationList.operationListLength = 1UL;

    Blitter_Lock(0);


    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
    {
        DBG((CVR_FTL, MOD_DAL, "FillArea failed: errno = %d\n", errno));

        status = BLITTER_ERR_FAILED;
    }

    Blitter_UnLock();
    Blitter_ReleaseCanvas(srcCanvas);

    DBG((CVR_API, MOD_DAL, "Exit \n"));


    return status;
}

int32_t BlitterHW_CopyArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY, int32_t srcWidth,
                    int32_t srcHeight, DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY, uint8_t globalAlpha)
{
    BlitterCopyAreaOperation copyAreaOperation = {{ 0 }};
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };
    int32_t status = BLITTER_ERR_OK;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    copyAreaOperation.srcArea.position.x = srcX + srcCanvas->driverData->x;
    copyAreaOperation.srcArea.position.y = srcY + srcCanvas->driverData->y;
    copyAreaOperation.srcArea.dimension.width = srcWidth;
    copyAreaOperation.srcArea.dimension.height = srcHeight;
    copyAreaOperation.dstPosition.x = dstX + dstCanvas->driverData->x;
    copyAreaOperation.dstPosition.y = dstY + dstCanvas->driverData->y;
    copyAreaOperation.globalBlendingFactor = globalAlpha;

    Blitter_GetBlitBufferExFromCanvas(srcCanvas, &copyAreaOperation.src);

    Blitter_GetBlitBufferExFromCanvas(dstCanvas, &copyAreaOperation.dst);

    DBG((CVR_FRQ, MOD_DAL, "HW CopyArea SRC XYWH[%d %d %d %d] DST XY[%d %d] Alpha[%d]\n", srcX, srcY, srcWidth, srcHeight, dstX, dstY, globalAlpha));

    operation.operation = BLITTER_OPERATION_COPY_AREA;
    operation.parameters = &copyAreaOperation;
    operationList.operationList = &operation;
    operationList.operationListLength = 1UL;

    Blitter_Lock(0);
    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
    {
        DBG((CVR_FTL, MOD_DAL, "CopyArea failed: errno = %d", errno));

        status = BLITTER_ERR_FAILED;
    }
    Blitter_UnLock();
    Blitter_ReleaseCanvas(dstCanvas);
    Blitter_ReleaseCanvas(srcCanvas);

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t BlitterHW_ResizeArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                              int32_t srcWidth, int32_t srcHeight,
                              DavinciCanvas * dstCanvas, int32_t dstX, int32_t dstY,
                              int32_t dstWidth, int32_t dstHeight, uint8_t globalAlpha)
{
    BlitterResizeAreaOperation resizeAreaOperation = { {0} };
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };
    int32_t status = BLITTER_ERR_OK;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    resizeAreaOperation.srcArea.position.x = srcX + srcCanvas->driverData->x;
    resizeAreaOperation.srcArea.position.y = srcY + srcCanvas->driverData->y;
    resizeAreaOperation.srcArea.dimension.width = srcWidth;
    resizeAreaOperation.srcArea.dimension.height = srcHeight;
    resizeAreaOperation.dstArea.position.x = dstX + dstCanvas->driverData->x;
    resizeAreaOperation.dstArea.position.y = dstY + dstCanvas->driverData->y;
    resizeAreaOperation.dstArea.dimension.width = dstWidth;
    resizeAreaOperation.dstArea.dimension.height = dstHeight;
    resizeAreaOperation.globalBlendingFactor = globalAlpha;

    operation.operation = BLITTER_OPERATION_RESIZE_AREA;

    Blitter_GetBlitBufferExFromCanvas(srcCanvas, &resizeAreaOperation.src);

    Blitter_GetBlitBufferExFromCanvas(dstCanvas, &resizeAreaOperation.dst);

    DBG((CVR_FRQ, MOD_DAL, "HW ResizeArea SRC XYWH[%d %d %d %d] DST XY[%d %d %d %d] Alpha[%d]\n", srcX, srcY, srcWidth, srcHeight, dstX, dstY, dstWidth, dstHeight, globalAlpha));

    operation.operation = BLITTER_OPERATION_RESIZE_AREA;
    operation.parameters = &resizeAreaOperation;
    operationList.operationList = &operation;
    operationList.operationListLength = 1UL;

    Blitter_Lock(0);

    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
    {
        DBG((CVR_FTL, MOD_DAL, "ResizeArea failed: errno = %d", errno));

        status = BLITTER_ERR_FAILED;
    }

    Blitter_UnLock();
    Blitter_ReleaseCanvas(dstCanvas);
    Blitter_ReleaseCanvas(srcCanvas);

    DBG((CVR_API, MOD_DAL, "Exit \n"));


    return status;
}

int32_t BlitterHW_ShadeArea(DavinciCanvas *srcCanvas,
                             int32_t XPos, int32_t YPos,
                             int32_t width, int32_t height,
                             uint32_t color, davinci_AlphaBlendRule rule)
{
    BlitterShadeAreaOperation shadeAreaOperation = { {0} };
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };
    int32_t status = BLITTER_ERR_OK;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    shadeAreaOperation.area.position.x = XPos + srcCanvas->driverData->x;
    shadeAreaOperation.area.position.y = YPos + srcCanvas->driverData->y;
    shadeAreaOperation.area.dimension.width = width;
    shadeAreaOperation.area.dimension.height = height;
    shadeAreaOperation.solidColourPixel = color;
    shadeAreaOperation.blendingRule = rule;

    operation.operation = BLITTER_OPERATION_SHADE_AREA;

    Blitter_GetBlitBufferExFromCanvas(srcCanvas, &shadeAreaOperation.dst);

    DBG((CVR_FRQ, MOD_DAL, "HW ShadeArea SRC XYWH[%d %d %d %d] AlphaRule[%d]\n", XPos, YPos, width, height, rule));

    operation.parameters = &shadeAreaOperation;
    operationList.operationList = &operation;
    operationList.operationListLength = 1UL;

    Blitter_Lock(0);

    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
    {
        DBG((CVR_FTL, MOD_DAL, "ShadeArea failed: errno = %d", errno));

        status = BLITTER_ERR_FAILED;
    }

    Blitter_UnLock();

    Blitter_ReleaseCanvas(srcCanvas);

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t BlitterHW_BlendArea(DavinciCanvas *srcCanvas,
                             int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas,
                             int32_t dstX, int32_t dstY,
                             davinci_AlphaBlendRule rule,
                             uint8_t globalAlpha)
{
    BlitterBlendAreaOperation blendAreaOperation = { {0} };
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };
    int32_t status = BLITTER_ERR_OK;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    blendAreaOperation.srcArea.position.x = srcX + srcCanvas->driverData->x;
    blendAreaOperation.srcArea.position.y  = srcY + srcCanvas->driverData->y;
    blendAreaOperation.srcArea.dimension.width = srcWidth;
    blendAreaOperation.srcArea.dimension.height = srcHeight;
    blendAreaOperation.dstPosition.x = dstX  + dstCanvas->driverData->x;
    blendAreaOperation.dstPosition.y = dstY + dstCanvas->driverData->y;
    blendAreaOperation.blendingRule = rule;
    blendAreaOperation.globalBlendingFactor = globalAlpha;

    Blitter_GetBlitBufferExFromCanvas(srcCanvas, &blendAreaOperation.src);
    Blitter_GetBlitBufferExFromCanvas(dstCanvas, &blendAreaOperation.dst);

    DBG((CVR_FRQ, MOD_DAL, "HW BlendArea SRC XYWH[%d %d %d %d] AlphaRule[%d] dst XY[%d %d] GlobalAlpha[%d]\n",
                                srcX, srcY, srcWidth, srcHeight, rule, dstX, dstY, globalAlpha));

    operation.operation = BLITTER_OPERATION_BLEND_AREA;
    operation.parameters = &blendAreaOperation;
    operationList.operationList = &operation;
    operationList.operationListLength = 1UL;


    Blitter_Lock(0);

    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
    {
        DBG((CVR_FTL, MOD_DAL, "BlendArea failed: errno = %d", errno));

        status = BLITTER_ERR_FAILED;
    }
    Blitter_UnLock();

    Blitter_ReleaseCanvas(dstCanvas);
    Blitter_ReleaseCanvas(srcCanvas);
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return status;

}

int32_t BlitterHW_ResizeAndBlendArea(DavinciCanvas *srcCanvas,
                             int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas,
                             int32_t dstX, int32_t dstY,
                             int32_t dstWidth, int32_t dstHeight,
                             davinci_AlphaBlendRule rule,
                             uint8_t globalAlpha)
{
    BlitterResizeAndBlendAreaOperation resizeAndBlendAreaOperation = { {0} };
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };
    int32_t status = BLITTER_ERR_OK;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    resizeAndBlendAreaOperation.srcArea.position.x = srcX + srcCanvas->driverData->x;
    resizeAndBlendAreaOperation.srcArea.position.y = srcY + srcCanvas->driverData->y;
    resizeAndBlendAreaOperation.srcArea.dimension.width = srcWidth;
    resizeAndBlendAreaOperation.srcArea.dimension.height = srcHeight;
    resizeAndBlendAreaOperation.dstArea.position.x = dstX + dstCanvas->driverData->x;
    resizeAndBlendAreaOperation.dstArea.position.y = dstY + dstCanvas->driverData->y;
    resizeAndBlendAreaOperation.dstArea.dimension.width = dstWidth;
    resizeAndBlendAreaOperation.dstArea.dimension.height = dstHeight;
    resizeAndBlendAreaOperation.blendingRule = rule;
    resizeAndBlendAreaOperation.globalBlendingFactor = globalAlpha;

    Blitter_GetBlitBufferExFromCanvas(srcCanvas, &resizeAndBlendAreaOperation.src);
    Blitter_GetBlitBufferExFromCanvas(dstCanvas, &resizeAndBlendAreaOperation.dst);

    DBG((CVR_FRQ, MOD_DAL, "HW ResizeBlendArea SRC XYWH[%d %d %d %d] AlphaRule[%d] dst XYWH[%d %d %d %d] GlobalAlpha[%d]\n",
                                srcX, srcY, srcWidth, srcHeight, rule, dstX, dstY, dstWidth, dstHeight, globalAlpha));

    operation.operation = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;
    operation.parameters = &resizeAndBlendAreaOperation;
    operationList.operationList = &operation;
    operationList.operationListLength = 1UL;

    Blitter_Lock(0);

    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
    {
        DBG((CVR_FTL, MOD_DAL, "ResizeAndBlendArea failed: errno = %d", errno));

        status = BLITTER_ERR_FAILED;
    }

    Blitter_UnLock();

    Blitter_ReleaseCanvas(dstCanvas);
    Blitter_ReleaseCanvas(srcCanvas);
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return status;
}

int32_t BlitterHW_ResizeAreaCanvasToBuffer(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                              int32_t srcWidth, int32_t srcHeight,
                              BlitterBufferEx *destBuffer, int32_t dstX, int32_t dstY,
                              int32_t dstWidth, int32_t dstHeight, uint8_t globalAlpha)
{
    BlitterResizeAreaOperation resizeAreaOperation = { {0} };
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };
    int32_t status = 0;

    DBG((CVR_API, MOD_DAL, ">>")); 

    if (srcCanvas == NULL || srcCanvas->driverData == 0)
         return ERR_DAVINCI_BADPARAM;
    
    resizeAreaOperation.srcArea.position.x = srcX + srcCanvas->driverData->x;
    resizeAreaOperation.srcArea.position.y = srcY + srcCanvas->driverData->y;
    resizeAreaOperation.srcArea.dimension.width = srcWidth;
    resizeAreaOperation.srcArea.dimension.height = srcHeight;
    resizeAreaOperation.dstArea.position.x = dstX;
    resizeAreaOperation.dstArea.position.y = dstY;
    resizeAreaOperation.dstArea.dimension.width = dstWidth;
    resizeAreaOperation.dstArea.dimension.height = dstHeight;
    resizeAreaOperation.globalBlendingFactor = globalAlpha;

    operation.operation = BLITTER_OPERATION_RESIZE_AREA;

    Blitter_GetBlitBufferExFromCanvas(srcCanvas, &resizeAreaOperation.src);
    memcpy(&(resizeAreaOperation.dst), destBuffer, sizeof(*destBuffer));

    DBG((CVR_FRQ, MOD_DAL, "HW ResizeArea SRC XYWH[%d %d %d %d] DST XY[%d %d %d %d] Alpha[%d]\n", srcX, srcY, srcWidth, srcHeight, dstX, dstY, dstWidth, dstHeight, globalAlpha));

    operation.operation = BLITTER_OPERATION_RESIZE_AREA;
    operation.parameters = &resizeAreaOperation;
    operationList.operationList = &operation;
    operationList.operationListLength = 1UL;

    Blitter_Lock(0);

    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
    {
        DBG((CVR_ERR, MOD_DAL,"ResizeArea failed: errno = %d, destY, dest Height = %d , %d", errno, dstY, dstHeight));
        status = BLITTER_ERR_FAILED;
    }

    Blitter_UnLock();
    Blitter_ReleaseCanvas(srcCanvas);
	DBG((CVR_FRQ, MOD_DAL, "<<")); 
    return status;
}

#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER

/*
    BOOLEAN isMemoryOverlap(uint8_t *dst_mem,uint8_t *src_mem,uint32_t size)
    Given source and destination  addresses and the size, the function returns TRUE if the addresses overlap, FALSE otherwise

    Note: This algorithm works for Source and Destination growing in the forward direction

*/

static BOOLEAN isMemoryOverlap(uint8_t *dstMem,uint8_t *srcMem,uint32_t size)
{
    return (((dstMem > srcMem) && (dstMem < (srcMem + size)))?TRUE:FALSE);
}

/*
    void blitterListMemmove(uint8_t *dst_mem,uint8_t *src_mem,uint32_t blitter_copy_width, uint32_t blitter_copy_height)
    Given the height and width of the buffer to be configured for blitter, this function takes care of SRC and DST Buffer construction 
    and adds the copy operation to list for batch blit.
    */

static void blitterListMemmove(uint8_t *dstMem,uint8_t *srcMem,uint32_t blitterCopyWidth, uint32_t blitterCopyHeight)
{
    uint32_t nonOverlapSrcDist;
    BOOLEAN isOverlap = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));
    isOverlap = isMemoryOverlap(dstMem,srcMem,(blitterCopyWidth*blitterCopyHeight*BYTES_PER_PIXEL_ARGB32));

    if(isOverlap)
    {
        nonOverlapSrcDist = dstMem - srcMem; /*Non Overlap size  In Bytes*/

        copyAreaOp[numOfOperations].dstPosition.x = 0;
        copyAreaOp[numOfOperations].dstPosition.y =  ((nonOverlapSrcDist / BYTES_PER_PIXEL_ARGB32) / blitterCopyWidth); /*Height from src_mem in pixels */

        copyAreaOp[numOfOperations].src.buffer.bitmap.data = (uint8_t*)srcMem;
        copyAreaOp[numOfOperations].src.buffer.bitmap.dimension.width = blitterCopyWidth;
        copyAreaOp[numOfOperations].src.buffer.bitmap.dimension.height = blitterCopyHeight + copyAreaOp[numOfOperations].dstPosition.y;/*Total height of the buffer(SRC + DST)*/

        copyAreaOp[numOfOperations].dst.buffer.bitmap.data = (uint8_t*)srcMem;/*Source and destination buffer should be same for Overlapped copy*/
        copyAreaOp[numOfOperations].dst.buffer.bitmap.dimension.width = blitterCopyWidth;
        copyAreaOp[numOfOperations].dst.buffer.bitmap.dimension.height = blitterCopyHeight + copyAreaOp[numOfOperations].dstPosition.y;/*Total height of the buffer(SRC + DST)*/
    }
    else
    {
        copyAreaOp[numOfOperations].dstPosition.x = 0;
        copyAreaOp[numOfOperations].dstPosition.y = 0;

        copyAreaOp[numOfOperations].src.buffer.bitmap.data = (uint8_t*)srcMem;
        copyAreaOp[numOfOperations].src.buffer.bitmap.dimension.width = blitterCopyWidth;
        copyAreaOp[numOfOperations].src.buffer.bitmap.dimension.height = blitterCopyHeight;

        copyAreaOp[numOfOperations].dst.buffer.bitmap.data = (uint8_t*)dstMem;
        copyAreaOp[numOfOperations].dst.buffer.bitmap.dimension.width = blitterCopyWidth;
        copyAreaOp[numOfOperations].dst.buffer.bitmap.dimension.height = blitterCopyHeight;

    }

    copyAreaOp[numOfOperations].srcArea.position.x = 0;
    copyAreaOp[numOfOperations].srcArea.position.y = 0;
    copyAreaOp[numOfOperations].srcArea.dimension.width = blitterCopyWidth;
    copyAreaOp[numOfOperations].srcArea.dimension.height = blitterCopyHeight;

    copyAreaOp[numOfOperations].globalBlendingFactor = ALPHA_MAX;

    copyAreaOp[numOfOperations].src.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
    copyAreaOp[numOfOperations].src.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED ;
    copyAreaOp[numOfOperations].src.buffer.bitmap.clutPixelFormat = 0;
    copyAreaOp[numOfOperations].src.buffer.bitmap.clut = NULL;
    copyAreaOp[numOfOperations].src.buffer.bitmap.numBytesPerLine = blitterCopyWidth * BYTES_PER_PIXEL_ARGB32;

    copyAreaOp[numOfOperations].dst.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
    copyAreaOp[numOfOperations].dst.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED ;
    copyAreaOp[numOfOperations].dst.buffer.bitmap.clutPixelFormat = 0;
    copyAreaOp[numOfOperations].dst.buffer.bitmap.clut = NULL;
    copyAreaOp[numOfOperations].dst.buffer.bitmap.numBytesPerLine = blitterCopyWidth * BYTES_PER_PIXEL_ARGB32;

    blitOperation[numOfOperations].operation = BLITTER_OPERATION_COPY_AREA;
    blitOperation[numOfOperations].parameters = &copyAreaOp[numOfOperations];

    DBG((CVR_FRQ, MOD_DAL, "HW CopyArea SRC XYWH[%d %d %d %d] DST XY[%d %d] Alpha[%d]\n", copyAreaOp[numOfOperations].srcArea.position.x, copyAreaOp[numOfOperations].srcArea.position.y, copyAreaOp[numOfOperations].srcArea.dimension.width, copyAreaOp[numOfOperations].srcArea.dimension.height, copyAreaOp[numOfOperations].dstPosition.x, copyAreaOp[numOfOperations].dstPosition.y, copyAreaOp[numOfOperations].globalBlendingFactor));

    numOfOperations++;
    DBG((CVR_API, MOD_DAL, "Exit \n"));

}


/*
    STATUS getBestRectangleDimensions(uint32_t size,uint32_t *blitterCopyWidth,uint32_t *blitterCopyHeight)

    Given the source size in pixels this function returns the dimensions of the best rectangle that can be used for blitter copy.
    Finds a suitable width and height such that the remaining pixels is less than the defined GRAPHICS_MEMCPY_THRESHOLD
*/

static STATUS getBestRectangleDimensions(uint32_t size,uint32_t *blitterCopyWidth,uint32_t *blitterCopyHeight)
{
    uint32_t tempWidth;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    /*
            Find a suitable width and height such that the remaining pixels is les than the defined GRAPHICS_MEMCPY_THRESHOLD
        */

    for(tempWidth=(GRAPHICS_BLITTER_MAX_WIDTH - (GRAPHICS_BLITTER_MAX_WIDTH%BYTES_PER_PIXEL_ARGB32));tempWidth>1;tempWidth-=100)
    {
        if(((size/tempWidth) <= GRAPHICS_BLITTER_MAX_HEIGHT) && (size % tempWidth) < GRAPHICS_MEMCPY_THRESHOLD)
        {
            *blitterCopyWidth = tempWidth;
            *blitterCopyHeight = size/tempWidth;
            break;
        }
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return BLITTER_ERR_OK;
}

/*
    STATUS getBlitterDimensionsForNonOverlappedCopy(uint32_t source_in_pixels, uint32_t overlap_size_pixels,uint32_t *blitter_copy_width,uint32_t *blitter_copy_height,uint32_t *pixels_remaining)

    Given the source size in pixels this function returns the dimensions of the rectangle that can be used for blitter copy.

    This function takes care of following cases:
    1. Source_size < GRAPHICS_HW_BLITTER_THRESHOLD
        returns BLITTER_ERR_CAPS so that software Memmove can be used
    2.Source_size < GRAPHICS_BLITTER_MAX_WIDTH
        Entire source can be copied by blitter in one line
    3. Source_size > GRAPHICS_BLITTER_MAX_WIDTH
        Gets the best rectangle that can be constructed with given size using getBestRectangleDimensions()

*/
static STATUS getBlitterDimensionsForNonOverlappedCopy(uint32_t sourceSizeInPixels,uint32_t *blitterCopyWidth,uint32_t *blitterCopyHeight,uint32_t *pixelsRemaining)
{

    int32_t status = BLITTER_ERR_OK;

    DBG((CVR_API, MOD_DAL, "Enter \n"));
    /*
            Case 1: Source_size < GRAPHICS_HW_BLITTER_THRESHOLD
            Return BLITTER_ERR_CAPS so that software Memmove can be used
        */

    if((sourceSizeInPixels*BYTES_PER_PIXEL_ARGB32) < GRAPHICS_HW_BLITTER_THRESHOLD)
    {
        *blitterCopyWidth = sourceSizeInPixels;
        *blitterCopyHeight = 1;
        status = BLITTER_ERR_CAPS;
    }

    /*
            Case 2: Source_size < GRAPHICS_BLITTER_MAX_WIDTH
            The entire source can be copied by blitter in one line
        */

    else if(sourceSizeInPixels < GRAPHICS_BLITTER_MAX_WIDTH)
    {
        *blitterCopyWidth = sourceSizeInPixels;
        *blitterCopyHeight = 1;
    }
    /*
            Case 3: Source_size > GRAPHICS_BLITTER_MAX_WIDTH
            Get the dimensions of the best rectangle that can be constructed given the source size
        */
    else
    {
        getBestRectangleDimensions(sourceSizeInPixels,blitterCopyWidth,blitterCopyHeight);
    }

    *pixelsRemaining = sourceSizeInPixels - (*blitterCopyWidth * (*blitterCopyHeight));

    DBG((CVR_FRQ, MOD_DAL, "Blitter WH[%d %d] Remaining pixels:%d\n",*blitterCopyWidth,(*blitterCopyHeight),*pixelsRemaining));
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}


/*
    STATUS getBlitterDimensionsForOverlappedCopy(uint32_t source_in_pixels, uint32_t overlap_size_pixels,uint32_t *blitter_copy_width,uint32_t *blitter_copy_height,uint32_t *pixels_remaining)

    Given the source size in pixels this function returns the dimensions of the rectangle that can be used for blitter copy.

    This function takes care of,
    1. Max bytes per line that can be copied by the blitter
    2. In case Source and Destination are overlapped, it takes care of:
        a. Calculating the best rectangle that can be configured to fit into buffer of height MAX_PIXELS_PER_LINE.
        b. The calculated width of the copy area is such that, the destination rectangle starts at a position(0,offset) 

*/

static STATUS getBlitterDimensionsForOverlappedCopy(uint32_t sourceSizeInPixels, uint32_t overlapSizeInPixels,uint32_t *blitterCopyWidth,uint32_t *blitterCopyHeight,uint32_t *pixelsRemaining)
{
    uint32_t nonOverlapSizeInPixels = 0;
    uint32_t count=0;
    uint32_t temp=0,tempWidth,loop;
    int32_t status = BLITTER_ERR_OK;
    *pixelsRemaining = 0;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    nonOverlapSizeInPixels = sourceSizeInPixels - overlapSizeInPixels;

    /*
             Case 1: Source size in pixels less than GRAPHICS_HW_BLITTER_THRESHOLD
                            Return BLITTER_ERR_CAPS so that software Memmove can be used
          */

    if((sourceSizeInPixels*BYTES_PER_PIXEL_ARGB32) < GRAPHICS_HW_BLITTER_THRESHOLD)
    {
        *blitterCopyWidth = sourceSizeInPixels;
        *blitterCopyHeight = 1;
        status = BLITTER_ERR_CAPS;
    }

    /*
             Case 2: Source size in pixels less than MAX_PIXELS_PER_LINE
                            The entire source can be copied by blitter in one line
                            Check if calculated height goes beyong threshold and adjust accordingly
          */

    else if(sourceSizeInPixels < GRAPHICS_BLITTER_MAX_WIDTH)
    {
        *blitterCopyWidth = 1;
        *blitterCopyHeight = sourceSizeInPixels;

        /*
                     If the (Calculated height+Non-Overlapped height) goes beyond MAX_PIXELS_PER_LINE,
                     re-calculate the height of source area, since the total copy area buffer can have maximum height of MAX_PIXELS_PER_LINE
                  */

        if(((*blitterCopyHeight) + (nonOverlapSizeInPixels/ *blitterCopyWidth))> GRAPHICS_BLITTER_MAX_HEIGHT)
        {
            *blitterCopyHeight = GRAPHICS_BLITTER_MAX_HEIGHT - (nonOverlapSizeInPixels/ (*blitterCopyWidth));
        }
    }

    /*
             Case 3: Source size in pixels more than MAX_PIXELS_PER_LINE
                            Try to Find a perfect factor of  non_overlap_pixels < MAX_PIXELS_PER_LINE  in less than 30 iterations
                            If perfect factor found, calculate the corresponding height.
                                If the calculated rectangle covers only non-overlapped area,
                                    Do Non overlapped copy by getting the dimensions of the best rectangle that can be constructed given the non_overlap size
                                else
                                    Do overlapped Copy.
                            else
                               Do Non Overlapped copy by getting the dimensions of the best rectangle that can be constructed given the non_overlap size
          */

    else
    {
        temp = nonOverlapSizeInPixels;
        loop = 1;

        /*Find a perfect factor of  non_overlap_pixels < MAX_PIXELS_PER_LINE*/
        while(temp > GRAPHICS_BLITTER_MAX_WIDTH )
        {
            count++;
            if (count > 30)
                break;
            tempWidth = (nonOverlapSizeInPixels /++loop);
            if(!(nonOverlapSizeInPixels%loop))
                temp = tempWidth;
        }
        *blitterCopyWidth = temp;
        *blitterCopyHeight = (sourceSizeInPixels) / (*blitterCopyWidth);
        /* If Non_overlapped height goes beyond MAX_PIXELS_PER_LINE, overlapped copy not possible, do non -overlapped copy*/
        if((count > 30) || ((nonOverlapSizeInPixels/ *blitterCopyWidth) > GRAPHICS_BLITTER_MAX_HEIGHT))
        {
            status = getBlitterDimensionsForNonOverlappedCopy(nonOverlapSizeInPixels,blitterCopyWidth,blitterCopyHeight,pixelsRemaining);
        }
       /*
                    If the (Calculated height+Non-Overlapped height) goes beyond MAX_PIXELS_PER_LINE,
                    re-calculate the height of source area, since the total copy area buffer can have maximum height of MAX_PIXELS_PER_LINE
                 */
        else if(((*blitterCopyHeight) + (nonOverlapSizeInPixels/ *blitterCopyWidth))> GRAPHICS_BLITTER_MAX_HEIGHT)
        {
            *blitterCopyHeight = GRAPHICS_BLITTER_MAX_HEIGHT - (nonOverlapSizeInPixels/ (*blitterCopyWidth));
        }
    }

    /*Calculate the remaining pixels after configuring height and width of source area to be copied*/
    *pixelsRemaining = sourceSizeInPixels - (*blitterCopyWidth * (*blitterCopyHeight));

    DBG((CVR_FRQ, MOD_DAL, "Blitter WH[%d %d] Remaining pixels:%d\n",*blitterCopyWidth,(*blitterCopyHeight),*pixelsRemaining));
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

/*
    void *BlitterHW_BatchMemmove(void *dst_addr, const void *src_addr,uint32_t source_size)

    Given the Destination and source adresses with the source size in bytes, this function handles copying data from source to given destination using batch blit.

    This function takes care of:
    1. Copying the data in iterations, if the given source size cannot be copied by blitter at one shot.
    2. Overlapped memory area copy.
    3. Uses Operation List to copy data in batch

    Note: This algorithm works for Source and Destination growing in the forward direction

*/

void *BlitterHW_BatchMemmove(void *dstMem, const void *srcMem,uint32_t sourceSize)
{
    int32_t status = BLITTER_ERR_OK;
    uint32_t blitterCopyWidth = 0;
    uint32_t blitterCopyHeight = 0;
    uint8_t *srcTemp = NULL;
    uint8_t *dstTemp = NULL;
    uint8_t *dstTempEnd = NULL;
    uint8_t *srcTempEnd = NULL;
    uint32_t sizeTempInPixels = 0;
    uint32_t overlapSize = 0;
    uint32_t overlapSizeInPixels = 0;
    uint32_t pixelsRemaining = 0;
    uint32_t blitCount = 0;
    uint32_t memmoveCount = 0;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_TIME_DECLARATION(prev_time_blitExec,curr_time_blitExec,diff_time_blitExec);
    PROFILING_GET_START_TIME(prev_time);

    srcTemp = (uint8_t *)srcMem;
    dstTemp = (uint8_t *)dstMem;
    srcTempEnd = srcTemp + sourceSize;
    dstTempEnd = dstTemp + sourceSize;
    sizeTempInPixels = (sourceSize/BYTES_PER_PIXEL_ARGB32);

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    do
    {
        overlapSize = 0;
        overlapSizeInPixels= 0;

        /*We need the start addresses to calculate the overlap*/ 
        if(isMemoryOverlap(dstTemp,srcTemp,(sizeTempInPixels*BYTES_PER_PIXEL_ARGB32)))
        {
            /*Overlap Copy */
            overlapSize = (srcTemp + (sizeTempInPixels*BYTES_PER_PIXEL_ARGB32)) - (dstTemp);
            overlapSizeInPixels = overlapSize / BYTES_PER_PIXEL_ARGB32;
            status = getBlitterDimensionsForOverlappedCopy(sizeTempInPixels,overlapSizeInPixels,&blitterCopyWidth,&blitterCopyHeight,&pixelsRemaining);
        }
        else
        {
            /*Non Overlap Copy*/
            status = getBlitterDimensionsForNonOverlappedCopy(sizeTempInPixels,&blitterCopyWidth,&blitterCopyHeight,&pixelsRemaining);
        }

        /*Trying to move to start address from the end address - The same serves as the end address for the next iteration*/

        dstTempEnd = dstTempEnd - (blitterCopyWidth * blitterCopyHeight * BYTES_PER_PIXEL_ARGB32);
        srcTempEnd = srcTempEnd - (blitterCopyWidth * blitterCopyHeight * BYTES_PER_PIXEL_ARGB32);

        /*Call blitterListMemmove to copy using operation List in batch*/
        if(status == BLITTER_ERR_OK)
        {
            blitterListMemmove(dstTempEnd,srcTempEnd,blitterCopyWidth,blitterCopyHeight);
            blitCount++;
            if(pixelsRemaining == 0 || (pixelsRemaining*BYTES_PER_PIXEL_ARGB32) < GRAPHICS_HW_BLITTER_THRESHOLD || (numOfOperations == GRAPHICS_MAX_OPERATION_FOR_BLITTER_LIST))
            {
                PROFILING_GET_START_TIME(prev_time_blitExec);
                blitOpList.operationList = blitOperation;
                blitOpList.operationListLength = numOfOperations;
                Blitter_Lock(0);
                if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &blitOpList) < 0)
                {
                    DBG((CVR_ERR, MOD_DAL, "Operation of list length %d failed:\n",
                                                            blitOpList.operationListLength));
                    Blitter_UnLock();
                    DEBUG_EXECUTE_OPERATIONS_ON_FAILURE(blitOpList.operationList, 
                                        blitOpList.operationListLength, "BlitterHW_BatchMemmove")
                }
                else
                {
                    Blitter_UnLock();
                }
                numOfOperations = 0;
                PROFILING_GET_TIME_DIFFERENCE(prev_time_blitExec,curr_time_blitExec,diff_time_blitExec);
            }
        }

        /*Call memcpy for source_size<GRAPHICS_HW_BLITTER_THRESHOLD*/
        else if(status == BLITTER_ERR_CAPS)
        {
            memmoveCount++;
            memmove(dstTempEnd,srcTempEnd,(sizeTempInPixels * BYTES_PER_PIXEL_ARGB32));
        }
        sizeTempInPixels = pixelsRemaining;
    }while(pixelsRemaining);

    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_COMPACTION_NODE(sourceSize,(isMemoryOverlap(dstTemp,srcTemp,sourceSize)),blitCount,memmoveCount,diff_time,diff_time_blitExec);

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return dstMem;
}

#endif

