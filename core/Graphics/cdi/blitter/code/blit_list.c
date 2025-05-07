/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  DV3 -
*  File Name           : blit_list.c
*  Author              :  Uvaraja P
*  Originated          :
*
*  Description         :  APIs to support batch blit.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
******************************************************************************/

#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/
#include <errno.h> /*Required for real function*/
#include <blitter.h>
#include "davincidebug.h" /*GRAPHICS_CDI_DEBUG_OUTPUT*/
#include "cdi_config.h"
#include "cdi.h" /*CDI_OK*/
#include "cdi_blitter.h" /*BLITTER PRTOTYPE*/
#include "davinciglob.h"
#include "blit_list.h"
#include "blit_init.h"

#define INVALID_TASK_ID 0xFF

static BatchBlit f_blitterList[MAX_NO_OF_BATCHBLIT_CLIENT] = {{0}};

static DAVINCI_MUTEX_WRAP f_blitterListMutexLock = { 0 };

static void* getMemoryForOperation(BatchBlit *activeList, int32_t operation);

static int32_t addOperationToBlitList(DavinciCanvas *srcCanvas, DavinciCanvas *dstCanvas,
                                 BatchBlit *batchList, int32_t operation,
                                 void *blitParams, DavinciRect *dirtyRect);
static BatchBlit * getActiveBatchList (void);
static int32_t lockBlitList(uint16_t timeout);
static int32_t unLockBlitList( void);


static int32_t lockBlitList(uint16_t timeout)
{
    return(daVinciGLOB_OSWrapMutexSemWait(&f_blitterListMutexLock, timeout));
}

static int32_t unLockBlitList( void)
{
    return (daVinciGLOB_OSWrapMutexSemSignal(&f_blitterListMutexLock));
}


static void* getMemoryForOperation(BatchBlit * batchList, int32_t operation)
{
    void * operationMem = NULL;

    if((batchList->noOfOperation >= Blitter_GetMaxOpList()) ||
                ( batchList->noOfOperation >= MAX_OPERATION_FOR_BLITTER_LIST))
    {
        BatchList_ExecutePartialList();
    }

    operationMem = &batchList->opParamList[batchList->noOfOperation];

    DBG((CVR_FRQ, MOD_DAL, "Alloc for OperationMem[%p] op[%d]\n", operationMem, operation));

    return operationMem;
}

static int32_t addOperationToBlitList(DavinciCanvas *srcCanvas, DavinciCanvas *dstCanvas,
                                 BatchBlit*batchList, int32_t operation,
                                 void *blitParams, DavinciRect *dirtyRect)
{
        /*TODO in operation list add the canvas structure*/
    BlitterOperation *opList = NULL;

    DBG((CVR_API,MOD_DAL, "Enter \n"));

    lockBlitList(0);

    if((batchList->noOfOperation >= Blitter_GetMaxOpList()) ||
                ( batchList->noOfOperation >= MAX_OPERATION_FOR_BLITTER_LIST))
    {
        BatchList_ExecutePartialList();
    }
    opList = &(batchList->blitOperation[batchList->noOfOperation]);

    opList->operation = operation;
    opList->parameters = blitParams;
    batchList->srcCanvas[batchList->noOfOperation] = srcCanvas;
    batchList->dstCanvas[batchList->noOfOperation] = dstCanvas;

    if(dirtyRect != NULL)
    {
        batchList->dirtyRect[batchList->noOfOperation] = *dirtyRect;

        DBG((CVR_FRQ, MOD_DAL, "Add_Op dirtyRect OpNumber[%d] I/P XYWH[%d %d %d %d] O/P XYWH[%d %d %d %d]",
                                                batchList->noOfOperation,
                                                dirtyRect->x, dirtyRect->y,
                                                dirtyRect->width, dirtyRect->height,
                                                batchList->dirtyRect[batchList->noOfOperation].x,
                                                batchList->dirtyRect[batchList->noOfOperation].y,
                                                batchList->dirtyRect[batchList->noOfOperation].width,
                                                batchList->dirtyRect[batchList->noOfOperation].height));

    }

    batchList->noOfOperation++;
    DBG((CVR_FRQ, MOD_DAL, "AddOp: Total Operation Added[%d]\n", batchList->noOfOperation));


    unLockBlitList();
    DBG((CVR_API,MOD_DAL, "Exit \n"));

    return ERR_DAVINCI_OK;
}

static BatchBlit * getActiveBatchList (void)
{
    uint8_t currentTaskID = INVALID_TASK_ID;
    int32_t loopCount = 0;
    BatchBlit *batchList = NULL;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    lockBlitList(0);

    currentTaskID = OSGetTaskID();

    for(loopCount = 0; loopCount < MAX_NO_OF_BATCHBLIT_CLIENT; loopCount++)
    {
        if(f_blitterList[loopCount].taskID == currentTaskID)
        {
            batchList = &f_blitterList[loopCount];
            break;
        }
    }
    unLockBlitList();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return batchList;
}

static int32_t executeActiveList(BatchBlit *batchList)
{
    int32_t count = 0, status = BLITTER_ERR_FAILED;
    BlitterOperationList blitExecuteList = { 0 };
    BlitterBufferEx * srcBlitBuffer = NULL;
    BlitterBufferEx  *dstBlitBuffer = NULL;

    DBG((CVR_API, MOD_DAL, "Enter \n"));


    if((batchList == NULL) || (batchList->noOfOperation == 0))
    {
        return BLITTER_ERR_OK;
    }

    blitExecuteList.operationListLength = batchList->noOfOperation;
    blitExecuteList.operationList = &batchList->blitOperation[0];

    for (count = 0; count < blitExecuteList.operationListLength; count++)
    {
        Blitter_GetSrcAndDestBlitterBufferEx(&batchList->blitOperation[count], &srcBlitBuffer, &dstBlitBuffer);

        if(batchList->srcCanvas[count] != NULL)
        {
            Blitter_LockCanvasAndUpdateBlitBufferExWithDataPtr(batchList->srcCanvas[count], srcBlitBuffer);
        }

        if(batchList->dstCanvas[count] != NULL)
        {
            Blitter_LockCanvasAndUpdateBlitBufferExWithDataPtr(batchList->dstCanvas[count], dstBlitBuffer);
        }
    }

    Blitter_Lock(0);

    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &blitExecuteList) != CDI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "Operation of list length %d failed: ignored\n",
                                                blitExecuteList.operationListLength));
        Blitter_UnLock();
        /*
         * As blitter lock is taken inside the macro "DEBUG_EXECUTE_OPERATIONS_ON_FAILURE",
         * Blitter_UnLock() has to be released before invoking this macro.
         */
        DEBUG_EXECUTE_OPERATIONS_ON_FAILURE(blitExecuteList.operationList,
                            blitExecuteList.operationListLength, "executeActiveList")
        status = BLITTER_ERR_OPERATION;
    }
    else
    {
        Blitter_UnLock();
        status = BLITTER_ERR_OK;
    }

    DBG((CVR_FRQ, MOD_DAL, "Release memory allocated for OperationLength[%d] status[0x%X]\n", blitExecuteList.operationListLength, status));

    for (count = 0; count < blitExecuteList.operationListLength; count++)
    {
        if(batchList->srcCanvas[count] != NULL)
        {
            Blitter_ReleaseCanvas(batchList->srcCanvas[count]);
            batchList->srcCanvas[count] = NULL;
        }

        if(batchList->dstCanvas[count] != NULL)
        {
            (batchList->dstCanvas[count])->driverData->dirtyRect.x = batchList->dirtyRect[count].x;
            (batchList->dstCanvas[count])->driverData->dirtyRect.y = batchList->dirtyRect[count].y;
            (batchList->dstCanvas[count])->driverData->dirtyRect.width = batchList->dirtyRect[count].width;
            (batchList->dstCanvas[count])->driverData->dirtyRect.height = batchList->dirtyRect[count].height;

            DBG((CVR_FRQ, MOD_DAL, "Execute_Op dirtyRect Op[%d] I/P XYWH[%d %d %d %d] O/P XYWH[%d %d %d %d]",
                                            count,
                                            batchList->dirtyRect[count].x, batchList->dirtyRect[count].y,
                                            batchList->dirtyRect[count].width, batchList->dirtyRect[count].height,
                                            (batchList->dstCanvas[count])->driverData->dirtyRect.x,
                                            (batchList->dstCanvas[count])->driverData->dirtyRect.y,
                                            (batchList->dstCanvas[count])->driverData->dirtyRect.width,
                                            (batchList->dstCanvas[count])->driverData->dirtyRect.height));
            Blitter_ReleaseCanvas(batchList->dstCanvas[count]);
            batchList->dstCanvas[count] = NULL;
        }
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

/*Included for BMOCK*/
BatchBlit* BlitterList_Get(void)
{
    return &f_blitterList[0];
}

int32_t BlitterList_Init(void)
{
    int32_t loopCount = 0;
    OS_EVENT *blitterListLock = NULL;

    DBG((CVR_API, MOD_DAL, "Enter\n"));

	if (f_blitterListMutexLock.sem == NULL)
	{
	    blitterListLock = OSSemCreate(1);

	    /*Don't use it for API Lock*/

	    if(blitterListLock == NULL)
	    {
	        DBG((CVR_FTL, MOD_DAL, "BlitList: Unable to create semaphore blitterListLock\n"));
	        DBG((CVR_API, MOD_DAL, "Exit \n"));
	        return ERR_DAVINCI_FAILED;
	    }

	    f_blitterListMutexLock.ownedTaskID = DAVINCI_INVALID_TASK_ID;
	    f_blitterListMutexLock.lockCount = 0;
	    f_blitterListMutexLock.sem = blitterListLock;
	}
    for(loopCount = 0; loopCount < MAX_NO_OF_BATCHBLIT_CLIENT; loopCount++)
    {
        memset(&f_blitterList[loopCount], 0, sizeof(BatchBlit));
        f_blitterList[loopCount].taskID = INVALID_TASK_ID;
    }

    DBG((CVR_API, MOD_DAL, "Exit\n"));

    return ERR_DAVINCI_OK;
}

int32_t BlitterList_AddFillOperation(DavinciCanvas *srcCanvas, int32_t XPos, int32_t YPos,
                                int32_t width, int32_t height, uint32_t color, DavinciRect *dirtyRect)
{
    BlitterFillAreaOperation *fillOperation = NULL;
    int32_t status = BLITTER_ERR_FAILED;
    BatchBlit * batchList = getActiveBatchList();

    DBG((CVR_API, MOD_DAL, "Enter\n"));

    fillOperation = (BlitterFillAreaOperation *)getMemoryForOperation(batchList, BLITTER_OPERATION_FILL_AREA);

    if(fillOperation != NULL)
    {
        fillOperation->area.position.x = XPos + srcCanvas->driverData->x;
        fillOperation->area.position.y = YPos + srcCanvas->driverData->y;

        fillOperation->area.dimension.width = width;
        fillOperation->area.dimension.height = height;

        fillOperation->solidColourPixel = color;

        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(srcCanvas, &fillOperation->dst);
        DBG((CVR_FRQ, MOD_DAL, "AddFill: XYWH[%d %d %d %d] Color[%X] \n",
                                XPos, YPos, width, height, color));

        status = addOperationToBlitList(NULL, srcCanvas, batchList, BLITTER_OPERATION_FILL_AREA, fillOperation, dirtyRect);
    }
    else
    {
        status = BLITTER_ERR_NO_MEM;
    }

    DBG((CVR_API, MOD_DAL, "Exit\n"));
    return status;
}


int32_t BlitterList_AddBlendArea ( DavinciCanvas *srcCanvas,
                                   int32_t srcX, int32_t srcY,
                                   int32_t srcWidth, int32_t srcHeight,
                                   DavinciCanvas *dstCanvas,
                                   int32_t dstX, int32_t dstY,
                                   davinci_AlphaBlendRule rule,
                                   uint8_t globalAlpha, DavinciRect *dirtyRect)
{
    BlitterBlendAreaOperation *blendOperation = NULL;
    int32_t status = BLITTER_ERR_FAILED;
    BatchBlit * batchList = getActiveBatchList();
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    blendOperation = (BlitterBlendAreaOperation *)getMemoryForOperation(batchList, BLITTER_OPERATION_BLEND_AREA);


    if(blendOperation != NULL)
    {
        blendOperation->srcArea.position.x = srcX + srcCanvas->driverData->x;
        blendOperation->srcArea.position.y = srcY + srcCanvas->driverData->y;
        blendOperation->srcArea.dimension.width = srcWidth;
        blendOperation->srcArea.dimension.height = srcHeight;

        blendOperation->dstPosition.x = dstX + dstCanvas->driverData->x;
        blendOperation->dstPosition.y = dstY + dstCanvas->driverData->y;

        blendOperation->blendingRule = rule;
        blendOperation->globalBlendingFactor = globalAlpha;

        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(srcCanvas, &blendOperation->src);
        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(dstCanvas, &blendOperation->dst);

        DBG((CVR_FRQ, MOD_DAL, "AddBlend: Src XYWH[%d %d %d %d] Dst XY[%d %d] Rule[%d] GlobalAlpha[%d] \n",
                                srcX, srcY, srcWidth, srcHeight, dstX, dstY, rule, globalAlpha));

        status = addOperationToBlitList(srcCanvas, dstCanvas, batchList, BLITTER_OPERATION_BLEND_AREA, blendOperation, dirtyRect);
    }
    else
    {
        status = BLITTER_ERR_NO_MEM;
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t BlitterList_AddCopyOperation ( DavinciCanvas *srcCanvas,
                                  int32_t srcX, int32_t srcY,
                                  int32_t srcWidth, int32_t srcHeight,
                                  DavinciCanvas *dstCanvas,
                                  int32_t dstX, int32_t dstY, DavinciRect *dirtyRect)
{
    BlitterCopyAreaOperation *copyOperation = NULL;
    int32_t status = BLITTER_ERR_FAILED;
    uint8_t globalAlpha = 0xFF;
    BatchBlit * batchList = getActiveBatchList();

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    copyOperation = (BlitterCopyAreaOperation *)getMemoryForOperation(batchList, BLITTER_OPERATION_COPY_AREA);

    if(copyOperation != NULL)
    {
        copyOperation->srcArea.position.x = srcX + srcCanvas->driverData->x;
        copyOperation->srcArea.position.y = srcY + srcCanvas->driverData->y;
        copyOperation->srcArea.dimension.width = srcWidth;
        copyOperation->srcArea.dimension.height = srcHeight;

        copyOperation->dstPosition.x = dstX + dstCanvas->driverData->x;
        copyOperation->dstPosition.y = dstY + dstCanvas->driverData->y;

        copyOperation->globalBlendingFactor = globalAlpha;/*TODO: fill from blitter*/

        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(srcCanvas, &copyOperation->src);
        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(dstCanvas, &copyOperation->dst);
        DBG((CVR_FRQ, MOD_DAL, "AddCopy: Src XYWH[%d %d %d %d] Dst XY[%d %d] GlobalAlpha[%d] \n",
                                srcX, srcY, srcWidth, srcHeight, dstX, dstY, globalAlpha));

        status = addOperationToBlitList(srcCanvas, dstCanvas, batchList, BLITTER_OPERATION_COPY_AREA, copyOperation, dirtyRect);
    }
    else
    {
        status = BLITTER_ERR_NO_MEM;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t BlitterList_AddResizeArea ( DavinciCanvas *srcCanvas,
                                    int32_t srcX, int32_t srcY,
                                    int32_t srcWidth, int32_t srcHeight,
                                    DavinciCanvas *dstCanvas,
                                    int32_t dstX, int32_t dstY,
                                    int32_t dstWidth, int32_t dstHeight, DavinciRect *dirtyRect)
{
    BlitterResizeAreaOperation *resizeOperation = NULL;
    int32_t status = BLITTER_ERR_FAILED;
    uint8_t globalAlpha = 0xFF;
    BatchBlit * batchList = getActiveBatchList();

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    resizeOperation = (BlitterResizeAreaOperation *)getMemoryForOperation(batchList, BLITTER_OPERATION_RESIZE_AREA);


    if(resizeOperation != NULL)
    {

        resizeOperation->srcArea.position.x = srcX + srcCanvas->driverData->x;
        resizeOperation->srcArea.position.y = srcY + srcCanvas->driverData->y;
        resizeOperation->srcArea.dimension.width = srcWidth;
        resizeOperation->srcArea.dimension.height = srcHeight;

        resizeOperation->dstArea.position.x = dstX + dstCanvas->driverData->x;
        resizeOperation->dstArea.position.y = dstY + dstCanvas->driverData->y;
        resizeOperation->dstArea.dimension.width = dstWidth;
        resizeOperation->dstArea.dimension.height = dstHeight;

        resizeOperation->globalBlendingFactor = globalAlpha;/*TODO: fill from blitter*/

        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(srcCanvas, &resizeOperation->src);
        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(dstCanvas, &resizeOperation->dst);
        DBG((CVR_FRQ, MOD_DAL, "AddResize: Src XYWH[%d %d %d %d] Dst XYWH[%d %d %d %d] GlobalAlpha[%d] \n",
                                srcX, srcY, srcWidth, srcHeight, dstX, dstY, globalAlpha));

        status = addOperationToBlitList(srcCanvas, dstCanvas, batchList, BLITTER_OPERATION_RESIZE_AREA, resizeOperation, dirtyRect);
    }
    else
    {
        status = BLITTER_ERR_NO_MEM;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t BlitterList_AddResizeAndBlendArea (DavinciCanvas *srcCanvas,
                                           int32_t srcX, int32_t srcY,
                                           int32_t srcWidth, int32_t srcHeight,
                                           DavinciCanvas *dstCanvas,
                                           int32_t dstX, int32_t dstY,
                                           int32_t dstWidth, int32_t dstHeight,
                                           davinci_AlphaBlendRule rule, uint8_t globalAlpha, DavinciRect *dirtyRect)
{
    int32_t status = BLITTER_ERR_FAILED;
    BlitterResizeAndBlendAreaOperation *resizeAndBlendOperation = NULL;
    BatchBlit * batchList = getActiveBatchList();
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    resizeAndBlendOperation = (BlitterResizeAndBlendAreaOperation *)getMemoryForOperation(batchList, BLITTER_OPERATION_RESIZE_AND_BLEND_AREA);


    if(resizeAndBlendOperation != NULL)
    {

        resizeAndBlendOperation->srcArea.position.x = srcX + srcCanvas->driverData->x;
        resizeAndBlendOperation->srcArea.position.y = srcY + srcCanvas->driverData->y;
        resizeAndBlendOperation->srcArea.dimension.width = srcWidth;
        resizeAndBlendOperation->srcArea.dimension.height = srcHeight;

        resizeAndBlendOperation->dstArea.position.x = dstX + dstCanvas->driverData->x;
        resizeAndBlendOperation->dstArea.position.y = dstY + dstCanvas->driverData->y;
        resizeAndBlendOperation->dstArea.dimension.width = dstWidth;
        resizeAndBlendOperation->dstArea.dimension.height = dstHeight;

        resizeAndBlendOperation->blendingRule = rule;
        resizeAndBlendOperation->globalBlendingFactor = globalAlpha;
        DBG((CVR_FRQ, MOD_DAL, "AddResizeBlend: Src XYWH[%d %d %d %d] Dst XY[%d %d %d %d] rule[%d] GlobalAlpha[%d] \n",
                                srcX, srcY, srcWidth, srcHeight, dstX, dstY, dstWidth, dstHeight, rule, globalAlpha));

        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(srcCanvas, &resizeAndBlendOperation->src);
        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(dstCanvas, &resizeAndBlendOperation->dst);

        status = addOperationToBlitList(srcCanvas, dstCanvas, batchList, BLITTER_OPERATION_RESIZE_AND_BLEND_AREA, resizeAndBlendOperation, dirtyRect);
    }
    else
    {
        status = BLITTER_ERR_NO_MEM;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t BlitterList_AddShadeArea ( DavinciCanvas *srcCanvas,
                                   int32_t XPos, int32_t YPos,
                                   int32_t width, int32_t height,
                                   uint32_t color, davinci_AlphaBlendRule rule, DavinciRect *dirtyRect)
{
    int32_t status = BLITTER_ERR_FAILED;
    BlitterShadeAreaOperation *shadeOperation = NULL;
    BatchBlit * batchList = getActiveBatchList();
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    shadeOperation = (BlitterShadeAreaOperation*)getMemoryForOperation(batchList, BLITTER_OPERATION_SHADE_AREA);

    if(shadeOperation != NULL)
    {
        shadeOperation->area.position.x = XPos + srcCanvas->driverData->x;
        shadeOperation->area.position.y = YPos + srcCanvas->driverData->y;

        shadeOperation->area.dimension.width = width;
        shadeOperation->area.dimension.height = height;

        shadeOperation->solidColourPixel = color;
        shadeOperation->blendingRule = rule;

        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(srcCanvas, &shadeOperation->dst);

        DBG((CVR_FRQ, MOD_DAL, "AddShade: Dst XYWH[%d %d %d %d] color[0x%X] rule[%d]\n",
                                XPos, YPos, width, height, color, rule));


        status = addOperationToBlitList(NULL, srcCanvas, batchList, BLITTER_OPERATION_SHADE_AREA, shadeOperation, dirtyRect);
    }
    else
    {
        status = BLITTER_ERR_NO_MEM;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t BlitterList_AddOperation ( DavinciBlitBufferOp *paramDvBlitBufOp,
                                  DavinciCanvas *srcCanvasToRelease,
                                  DavinciCanvas *dstCanvasToRelease )
{
    int32_t status = ERR_DAVINCI_FAILED;
    BatchBlit * batchList = getActiveBatchList();
    void * blitOpParam = NULL;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    /*Parameter validation*/
    if((paramDvBlitBufOp == NULL) || (batchList == NULL))
    {
        DBG((CVR_ERR, MOD_DAL, "AddOperation: paramDvBlitBufOp[%p] batchList[%p]\n",
                                    paramDvBlitBufOp, batchList));

        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return status;
    }

    DBG((CVR_FRQ, MOD_DAL, "AddOperation: Operation[0X%X] batchList[%p]\n",
                                paramDvBlitBufOp->operation, batchList));

    blitOpParam = getMemoryForOperation(batchList, paramDvBlitBufOp->operation);

    if(blitOpParam != NULL)
    {
        switch(paramDvBlitBufOp->operation)
        {
            case BLITTER_OPERATION_FILL_AREA:
            {
                BlitterFillAreaOperation* fillAreaOp = (BlitterFillAreaOperation*)blitOpParam;

                if((paramDvBlitBufOp->opArea != NULL) && (paramDvBlitBufOp->dstBuf != NULL))
                {
                    fillAreaOp->area = paramDvBlitBufOp->opArea->dstArea;
                    fillAreaOp->solidColourPixel = paramDvBlitBufOp->color;
                    fillAreaOp->dst = *paramDvBlitBufOp->dstBuf;

                    status = ERR_DAVINCI_OK;
                }
            }
                break;

            case BLITTER_OPERATION_COPY_AREA:
            {
                BlitterCopyAreaOperation* copyAreaOp = (BlitterCopyAreaOperation*) blitOpParam;

                if((paramDvBlitBufOp->srcBuf != NULL)
                            && (paramDvBlitBufOp->dstBuf != NULL)
                            && (paramDvBlitBufOp->opArea != NULL))
                {
                    copyAreaOp->src = *paramDvBlitBufOp->srcBuf;
                    copyAreaOp->dst = *paramDvBlitBufOp->dstBuf;
                    copyAreaOp->srcArea = paramDvBlitBufOp->opArea->src1Area;
                    copyAreaOp->dstPosition = paramDvBlitBufOp->opArea->dstArea.position;
                    copyAreaOp->globalBlendingFactor = paramDvBlitBufOp->global_blend_factor;

                    status = ERR_DAVINCI_OK;
                }
            }
                break;

            case BLITTER_OPERATION_BLEND_AREA:
            {
                BlitterBlendAreaOperation* blendAreaOp = (BlitterBlendAreaOperation*) blitOpParam;

                if((paramDvBlitBufOp->srcBuf != NULL)
                            && (paramDvBlitBufOp->dstBuf != NULL)
                            && (paramDvBlitBufOp->opArea != NULL))
                {
                    blendAreaOp->src = *paramDvBlitBufOp->srcBuf;
                    blendAreaOp->dst = *paramDvBlitBufOp->dstBuf;
                    blendAreaOp->srcArea = paramDvBlitBufOp->opArea->src1Area;
                    blendAreaOp->dstPosition = paramDvBlitBufOp->opArea->dstArea.position;
                    blendAreaOp->globalBlendingFactor = paramDvBlitBufOp->global_blend_factor;
                    blendAreaOp->blendingRule = paramDvBlitBufOp->blend_rule;

                    status = ERR_DAVINCI_OK;
                }
            }
                break;

            case BLITTER_OPERATION_RESIZE_AREA:
            {
                BlitterResizeAreaOperation* resizeAreaOp = (BlitterResizeAreaOperation*) blitOpParam;

                if((paramDvBlitBufOp->srcBuf != NULL)
                            && (paramDvBlitBufOp->dstBuf != NULL)
                            && (paramDvBlitBufOp->opArea != NULL))
                {
                    resizeAreaOp->src = *paramDvBlitBufOp->srcBuf;
                    resizeAreaOp->dst = *paramDvBlitBufOp->dstBuf;
                    resizeAreaOp->srcArea = paramDvBlitBufOp->opArea->src1Area;
                    resizeAreaOp->dstArea = paramDvBlitBufOp->opArea->dstArea;
                    resizeAreaOp->globalBlendingFactor = paramDvBlitBufOp->global_blend_factor;

                    status = ERR_DAVINCI_OK;
                }
            }
                break;

            case BLITTER_OPERATION_RESIZE_AND_BLEND_AREA:
            {
                BlitterResizeAndBlendAreaOperation * resizeblendAreaOp = (BlitterResizeAndBlendAreaOperation*) blitOpParam;

                if((paramDvBlitBufOp->srcBuf != NULL)
                                && (paramDvBlitBufOp->dstBuf != NULL)
                                && (paramDvBlitBufOp->opArea != NULL))
                {
                    resizeblendAreaOp->src = *paramDvBlitBufOp->srcBuf;
                    resizeblendAreaOp->dst = *paramDvBlitBufOp->dstBuf;
                    resizeblendAreaOp->srcArea = paramDvBlitBufOp->opArea->src1Area;
                    resizeblendAreaOp->dstArea = paramDvBlitBufOp->opArea->dstArea;
                    resizeblendAreaOp->globalBlendingFactor = paramDvBlitBufOp->global_blend_factor;
                    resizeblendAreaOp->blendingRule    = paramDvBlitBufOp->blend_rule;

                    status = ERR_DAVINCI_OK;
                }
            }
                break;

            case BLITTER_OPERATION_SHADE_AREA:
            {
                BlitterShadeAreaOperation * shadeAreaOp = (BlitterShadeAreaOperation*) blitOpParam;

                if((paramDvBlitBufOp->dstBuf != NULL)
                        && (paramDvBlitBufOp->opArea != NULL))
                {
                    shadeAreaOp->dst = *paramDvBlitBufOp->dstBuf;
                    shadeAreaOp->area = paramDvBlitBufOp->opArea->dstArea;

                    shadeAreaOp->solidColourPixel = paramDvBlitBufOp->color;
                    shadeAreaOp->blendingRule = paramDvBlitBufOp->blend_rule;

                    status = ERR_DAVINCI_OK;
                }
            }
                break;

            default:
                break;
        }

        DEBUG_PRINT_OPERATION_PARAM(CVR_FRQ, paramDvBlitBufOp->operation, blitOpParam, "BlitterList_AddOperation")

        if(status == ERR_DAVINCI_OK)
        {
            status = addOperationToBlitList(srcCanvasToRelease, dstCanvasToRelease,
                                        batchList, paramDvBlitBufOp->operation, blitOpParam, NULL);
        }
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t BatchList_BeginActiveList (void)
{
    int32_t loopCount = 0;
    int32_t status = BLITTER_ERR_FAILED;
    uint8_t currentTaskID = INVALID_TASK_ID;
    BOOLEAN isListCreated = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));


    /*Validate whether the list is already created*/
    isListCreated = BlitterList_IsBegin();

    if(isListCreated == FALSE)
    {
        currentTaskID = OSGetTaskID();
		lockBlitList(0);
		for(loopCount = 0; loopCount < MAX_NO_OF_BATCHBLIT_CLIENT; loopCount++)
		{
			if(f_blitterList[loopCount].taskID == INVALID_TASK_ID)
			{
					memset(&f_blitterList[loopCount], 0, sizeof(BatchBlit));
					f_blitterList[loopCount].isBatchBlitStarted = TRUE;
					f_blitterList[loopCount].taskID = currentTaskID;

					status = BLITTER_ERR_OK;

					break;
			}
		}
		unLockBlitList();
        if(loopCount >= MAX_NO_OF_BATCHBLIT_CLIENT)
        {
            status =  BLITTER_ERR_OVERFLOW;
        }
    }
    else
    {
        DBG((CVR_FRQ, MOD_DAL, "Blitter List Already Created \n"));
        status = BLITTER_ERR_OK;
    }


    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return status;
}

BOOLEAN BlitterList_IsBegin (void)
{
    uint8_t currentTaskID = INVALID_TASK_ID;
    int32_t loopCount = 0;
    BOOLEAN isBeginList = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    /*lockBlitList(0);*/

    currentTaskID = OSGetTaskID();

    for(loopCount = 0; loopCount < MAX_NO_OF_BATCHBLIT_CLIENT; loopCount++)
    {
        if((f_blitterList[loopCount].taskID == currentTaskID)
                && (f_blitterList[loopCount].isBatchBlitStarted == TRUE))
        {
            isBeginList = TRUE;
            DBG((CVR_FRQ, MOD_DAL, "isBeginList = TRUE\n"));
            break;
        }
    }
    /*unLockBlitList();*/
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isBeginList;
}


int32_t BatchList_ExecuteList(void)
{
    int32_t status = BLITTER_ERR_FAILED;
    BatchBlit *batchList = getActiveBatchList();

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if(batchList != NULL)
    {

        status = executeActiveList(batchList);

        lockBlitList(0);
        batchList->isBatchBlitStarted = FALSE;
        batchList->taskID = INVALID_TASK_ID;
        batchList->noOfOperation = 0;
        unLockBlitList();
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t BatchList_ExecutePartialList(void)
{
    BatchBlit *batchList = getActiveBatchList();
    int32_t status = BLITTER_ERR_FAILED;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if(batchList != NULL)
    {
        status = executeActiveList(batchList);
        lockBlitList(0);
        batchList->noOfOperation = 0;
        unLockBlitList();
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}


