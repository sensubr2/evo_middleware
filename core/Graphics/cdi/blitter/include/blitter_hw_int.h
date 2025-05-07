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

#ifndef __BLIT_HW_H__
#define __BLIT_HW_H__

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

#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER
#define GRAPHICS_MEMCPY_THRESHOLD 125
#define GRAPHICS_MAX_OPERATION_FOR_BLITTER_LIST 25
#endif
int32_t BlitterHW_FillArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                            int32_t srcWidth, int32_t srcHeight, uint32_t fillColor);

int32_t BlitterHW_CopyArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                            int32_t srcWidth, int32_t srcHeight,
                            DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                            uint8_t globalAlpha);

int32_t BlitterHW_ResizeArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                              int32_t srcWidth, int32_t srcHeight,
                              DavinciCanvas * dstCanvas, int32_t dstX, int32_t dstY,
                              int32_t dstWidth, int32_t dstHeight, uint8_t globalAlpha);

int32_t BlitterHW_ShadeArea(DavinciCanvas *srcCanvas, int32_t XPos, int32_t YPos,
                             int32_t width, int32_t height, uint32_t color,
                             davinci_AlphaBlendRule rule);

int32_t BlitterHW_BlendArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight, DavinciCanvas *dstCanvas,
                             int32_t dstX, int32_t dstY, davinci_AlphaBlendRule rule,
                             uint8_t globalAlpha);

int32_t BlitterHW_ResizeAndBlendArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                                     int32_t srcWidth, int32_t srcHeight, DavinciCanvas *dstCanvas,
                                     int32_t dstX, int32_t dstY, int32_t dstWidth,
                                     int32_t dstHeight, davinci_AlphaBlendRule rule,
                                     uint8_t globalAlpha);

int32_t BlitterHW_ResizeAreaCanvasToBuffer(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                              int32_t srcWidth, int32_t srcHeight,
                              BlitterBufferEx *destBuffer, int32_t dstX, int32_t dstY,
                              int32_t dstWidth, int32_t dstHeight, uint8_t globalAlpha);

#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER
void *BlitterHW_BatchMemmove(void *dstMem, const void *srcMem,uint32_t sourceSize);
#endif
#endif /* __BLIT_HW_H__ */

