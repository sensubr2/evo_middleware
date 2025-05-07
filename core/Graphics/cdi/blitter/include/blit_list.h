/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MHC-Graphics
*  Task/Module Name    : batch blit
*  File Name           : blit_list.h
*  Description         : This file would be used to maintain prototypes
*                        for batch blit APIs.
*  Author              : Uvaraja P
******************************************************************************/

#ifndef __BLIT_LIST_H__
#define __BLIT_LIST_H__

#include <string.h> /*memset*/
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/
#include <errno.h> /*Required for real function*/
#include <blitter.h>
#include "davincidebug.h" /*GRAPHICS_CDI_DEBUG_OUTPUT*/
#include "cdi.h" /*CDI_OK*/
#include "cdi_blitter.h" /*BLITTER PRTOTYPE*/
#include "blit_init.h"

typedef struct DavinciBlitBufferOpTag
{
    BlitterBufferEx* srcBuf;
    BlitterBufferEx* dstBuf;
    OperationArea* opArea;
    uint32_t color;
    uint32_t blend_rule; 
    uint32_t operation;
    uint8_t global_blend_factor;    
} DavinciBlitBufferOp;

typedef struct BatchBlitTag
{
    uint8_t taskID;
    BOOLEAN isBatchBlitStarted;
    uint32_t noOfOperation;
    BlitterOperation blitOperation[MAX_OPERATION_FOR_BLITTER_LIST];
    DavinciCanvas *srcCanvas[MAX_OPERATION_FOR_BLITTER_LIST];
    DavinciCanvas *dstCanvas[MAX_OPERATION_FOR_BLITTER_LIST];
    BlitterOperationParameter opParamList[MAX_OPERATION_FOR_BLITTER_LIST];
    DavinciRect dirtyRect[MAX_OPERATION_FOR_BLITTER_LIST];
} BatchBlit;


int32_t BlitterList_Init(void);

BatchBlit* BlitterList_Get(void);

int32_t BlitterList_AddFillOperation(DavinciCanvas *srcCanvas, int32_t XPos,
                                     int32_t YPos, int32_t width, int32_t height,
                                     uint32_t color, DavinciRect *dirtyRect);

int32_t BlitterList_AddBlendArea ( DavinciCanvas *srcCanvas, int32_t srcX,
                                   int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                   DavinciCanvas *dstCanvas, int32_t dstX,
                                   int32_t dstY, davinci_AlphaBlendRule rule,
                                   uint8_t globalAlpha, DavinciRect *dirtyRect);

int32_t BlitterList_AddCopyOperation ( DavinciCanvas *srcCanvas, int32_t srcX,
                                       int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                       DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY, DavinciRect *dirtyRect);

int32_t BlitterList_AddResizeArea ( DavinciCanvas *srcCanvas, int32_t srcX,
                                    int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                    DavinciCanvas *dstCanvas, int32_t dstX,
                                    int32_t dstY, int32_t dstWidth, int32_t dstHeight, DavinciRect *dirtyRect);

int32_t BlitterList_AddResizeAndBlendArea (DavinciCanvas *srcCanvas, int32_t srcX,
                                           int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                           DavinciCanvas *dstCanvas, int32_t dstX,
                                           int32_t dstY, int32_t dstWidth, int32_t dstHeight,
                                           davinci_AlphaBlendRule rule, uint8_t globalAlpha, DavinciRect *dirtyRect);

int32_t BlitterList_AddShadeArea ( DavinciCanvas *srcCanvas, int32_t XPos,
                                   int32_t YPos, int32_t width, int32_t height,
                                   uint32_t color, davinci_AlphaBlendRule rule, DavinciRect *dirtyRect);

int32_t BlitterList_AddOperation ( DavinciBlitBufferOp *paramDvBlitBufOp,
                                  DavinciCanvas *srcCanvasToRelease,
                                  DavinciCanvas *dstCanvasToRelease );

int32_t BatchList_BeginActiveList (void);

BOOLEAN BlitterList_IsBegin (void);

int32_t BatchList_ExecuteList(void);

int32_t BatchList_ExecutePartialList(void);


#endif /* __BLIT_LIST_H__ */

