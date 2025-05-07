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
*  Task/Module Name    : blitter
*  File Name           : blitter.h
*  Description         : This file would be used to maintain prototypes
*                        for blitter interface APIs.
*  Author              : Isha
******************************************************************************/

#ifndef CDI_BLITTER_H_INCLUDED
#define CDI_BLITTER_H_INCLUDED

#include "blitter_hw_int.h"
#include "blitter_sw_int.h"
#include "dal_blitter.h"
#include "genutil.h"
#define BLITTER_DEVICE_PATH "/dev/nds/blitter"
#define BLITTER_ERR_OK (0)
#define BLITTER_ERR_PARAM_ERROR (1)
#define BLITTER_ERR_NOT_SUPPORTED (2)
#define BLITTER_ERR_UNIMPLEMENTED (3)
#define BLITTER_ERR_NO_MEM (4)
#define BLITTER_ERR_INVALID_PIXEL_FORMAT (5)
#define BLITTER_ERR_OVERFLOW (6)
#define BLITTER_ERR_OPERATION (7)
#define BLITTER_ERR_CAPS (8)


#define BLITTER_ERR_FAILED (-1)

typedef struct
{
    BlitterArea src1Area;
    BlitterArea src2Area;
    BlitterArea dstArea;
} OperationArea;

typedef struct blitter_CapV1Tag
{
    BlitterCapsEx capsEx;
    BlitterCapsV1 capsV1;

    BOOLEAN has_xy_constraints [DAVINCI_MAX_PIXEL_FORMAT];

    int32_t twosrcresizeandblendcapsStatus;
    int32_t twosrcshaderesizeandblendcapsStatus;

    BlitterBlendAreaOperationCaps blendAreaCaps [DAVINCI_CDI_BLENDING_RULES][DAVINCI_MAX_PIXEL_FORMAT];
    BlitterCopyAreaOperationCaps copyAreaCaps [DAVINCI_MAX_PIXEL_FORMAT];
    BlitterFillAreaOperationCaps fillAreaCaps;
    BlitterPixelFormatConstraints formatconstraints [DAVINCI_MAX_PIXEL_FORMAT];
    BlitterResizeAreaOperationCaps resizeAreaCaps [DAVINCI_MAX_PIXEL_FORMAT];
    BlitterResizeAndBlendAreaOperationCaps resizeAndBlendAreaCaps [DAVINCI_CDI_BLENDING_RULES][DAVINCI_MAX_PIXEL_FORMAT];
    BlitterShadeAreaOperationCaps shadeAreaCaps [DAVINCI_CDI_BLENDING_RULES];
    Blitter2SrcResizeAndBlendAreaOperationCaps twoSrcResizeAndBlendAreaCaps;
    Blitter2SrcShadeResizeAndBlendAreaOperationCaps twoSrcShadeResizeAndBlendAreaCaps;
} CapV1;

typedef struct blitter_CapV0Tag
{
    BlitterCaps caps;
    uint32_t clutFormats;

    BOOLEAN has_xy_constraints;

    int32_t blendcapsStatus;
    int32_t copycapsStatus;
    int32_t formatconstraintsStatus;
    int32_t resizecapsStatus;
    int32_t resizeandblendcapsStatus;
    int32_t shadecapsStatus;

    BlitterBlendAreaCaps blendcaps;
    BlitterCopyAreaCaps copycaps;
    BlitterFillAreaCaps fillcaps;
    BlitterPixelFormatConstraints formatconstraints;
    BlitterResizeAreaCaps resizecaps;
    BlitterResizeAndBlendAreaCaps resizeandblendcaps;
    BlitterShadeAreaCaps shadecaps;
} CapV0;


typedef struct davinci_BlitterTag
{
    OS_EVENT * blitLock;
    OS_EVENT * blitAPILock;
    int32_t fd;
    uint32_t capsVersion;

    union
    {
        CapV0 v0;
        CapV1 v1;
    } caps;
} DavinciBlitter;

BOOLEAN Blitter_IsBlitterSupported (void);
BOOLEAN Blitter_IsFormatSupported (davinci_PixelFormat pixelFormat);
BOOLEAN Blitter_IsFillOpSupported (davinci_PixelFormat davinciPixelFormat);
BOOLEAN Blitter_IsCopyOpSupported ( davinci_PixelFormat srcPixelFormat,
                                    davinci_PixelFormat dstPixelFormat,
                                    BOOLEAN* isGlobalBlendingSupported);
BOOLEAN Blitter_IsResizeOpSupported (davinci_PixelFormat srcPixelFormat,
                                       davinci_PixelFormat dstPixelFormat,
                                       BOOLEAN* isGlobalBlendingSupported);

BOOLEAN Blitter_IsShadeOpSupported (davinci_PixelFormat davinciPixelFormat,
                                      davinci_AlphaBlendRule rule);

BOOLEAN Blitter_IsBlendOpSupported (davinci_PixelFormat srcPixelFormat,
                                    davinci_PixelFormat dstPixelFormat,
                                    davinci_AlphaBlendRule rule,
                                    BOOLEAN* isGlobalBlendingSupported);
BOOLEAN Blitter_IsResizeAndBlendOpSupported (davinci_PixelFormat srcPixelFormat,
                                             davinci_PixelFormat dstPixelFormat,
                                             davinci_AlphaBlendRule rule,
                                             BOOLEAN* isGlobalBlendingSupported);
BOOLEAN Blitter_Is2SrcResizeAndBlendOpSupported (davinci_PixelFormat src1PixelFormat,
                                                 uint32_t src1ClutPixelFormat,
                                                 davinci_PixelFormat src2PixelFormat,
                                                 uint32_t src2ClutPixelFormat,
                                                 davinci_AlphaBlendRule rule,
                                                 davinci_PixelFormat dstPixelFormat,
                                                 BOOLEAN* isGlobalBlendingSupported);
BOOLEAN Blitter_Is2SrcShadeResizeAndBlendOpSupported (davinci_PixelFormat src1PixelFormat,
                                                      uint32_t src1ClutPixelFormat,
                                                      davinci_PixelFormat src2PixelFormat,
                                                      uint32_t src2ClutPixelFormat,
                                                      davinci_AlphaBlendRule rule,
                                                      davinci_PixelFormat dstPixelFormat,
                                                      BOOLEAN* isGlobalBlendingSupported);

int32_t Blitter_GetFormatConstraints (davinci_PixelFormat davincipixelFormat,
                                      uint32_t* XAlignment,
                                      uint32_t* YAlignment,
                                      uint32_t* baseAlignment,
                                      uint32_t* bytesPerLine);

int32_t Blitter_FillOperation (DavinciCanvas *srcCanvas, int32_t XPos,
                      int32_t YPos, int32_t width, int32_t height, uint32_t color);

int32_t Blitter_CopyOperation (DavinciCanvas *srcCanvas,
                               int32_t srcX, int32_t srcY,
                               int32_t srcWidth, int32_t srcHeight,
                               DavinciCanvas *dstCanvas,
                               int32_t dstX, int32_t dstY);

int32_t Blitter_ResizeOperation ( DavinciCanvas *srcCanvas,
                                  int32_t srcX, int32_t srcY,
                                  int32_t srcWidth, int32_t srcHeight,
                                  DavinciCanvas *dstCanvas,
                                  int32_t dstX, int32_t dstY,
                                  int32_t dstWidth, int32_t dstHeight);

int32_t Blitter_ShadeOperation (DavinciCanvas *srcCanvas,
                                int32_t XPos, int32_t YPos,
                                int32_t width, int32_t height,
                                uint32_t color, davinci_AlphaBlendRule rule);

int32_t Blitter_BlendOperation (DavinciCanvas *srcCanvas,
                                int32_t srcX, int32_t srcY,
                                int32_t srcWidth, int32_t srcHeight,
                                DavinciCanvas *dstCanvas,
                                int32_t dstX, int32_t dstY,
                                davinci_AlphaBlendRule rule, uint8_t globalAlpha);

int32_t Blitter_ResizeAndBlendOperation (DavinciCanvas *srcCanvas,
                                         int32_t srcX, int32_t srcY,
                                         int32_t srcWidth, int32_t srcHeight,
                                         DavinciCanvas *dstCanvas,
                                         int32_t dstX, int32_t dstY,
                                         int32_t dstWidth, int32_t dstHeight,
                                         davinci_AlphaBlendRule rule,
                                         uint8_t globalAlpha);
BOOLEAN Blitter_CheckFillOperation (DavinciCanvas *srcCanvas, int32_t XPos,
                      int32_t YPos, int32_t width, int32_t height);

int32_t Blitter_AddFillOperation (DavinciCanvas *srcCanvas, int32_t XPos,
                      int32_t YPos, int32_t width, int32_t height, uint32_t color, DavinciRect *dirtyRect);

BOOLEAN Blitter_CheckBlitOperation(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw , int32_t dh ,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh,int32_t blitparam, int32_t blitmode);
int32_t Blitter_AddBlitOperation(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw , int32_t dh ,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh,int32_t blitparam, int32_t blitmode, DavinciRect *dirtyRect);
int32_t Blitter_ExecutePartialBatchList(void);

int32_t CDIBlit(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw , int32_t dh ,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh,int32_t blitparam, int32_t blitmode);

int32_t blitter_populateOperations(BlitterBufferEx* src1,BlitterBufferEx* src2,BlitterBufferEx* dst,
                                           OperationArea* opArea,uint32_t color,uint8_t global_blend_factor,uint32_t blend_rule,
                                           uint32_t operation,BlitterOperation* blitterOp);

int32_t Blitter_getBlitterOperationCaps(BlitterOperationCaps *blitterOperationCaps);
int32_t blitter_executeOperationList(BlitterOperation *blitterOp, uint32_t num_of_operations);
int32_t executeAndPrintOpList(BlitterOperation *blitterOp, uint32_t totalNoOfOperations, uint8_t *funcName);

#ifdef GRAPHICS_DEBUG
#define DEBUG_PRINT_OPERATION_PARAM(__Z__, __X__, __Y__, __FUNCNAME__) printOperationList(__Z__, __X__, __Y__, __FUNCNAME__);

int32_t printOperationList(uint8_t logSeverity, int32_t operation, void *blitOpParams, uint8_t *funcName);
#else
#define DEBUG_PRINT_OPERATION_PARAM(__Z__, __X__, __Y__, __FUNCNAME__) 
#endif /* GRAPHICS_DEBUG */

#ifdef GRAPHICS_DEBUG
#define DEBUG_EXECUTE_OPERATIONS_ON_FAILURE(__X__, __Y__, __FUNCNAME__) executeAndPrintOpList(__X__, __Y__, __FUNCNAME__);
#else
#define DEBUG_EXECUTE_OPERATIONS_ON_FAILURE(__X__, __Y__, __FUNCNAME__) 
#endif /* GRAPHICS_DEBUG */


int8_t GenUtil_GetSystemPixelFormat(void);

int32_t Blitter_Convert2CDIErrorCode(int32_t blitterErrorCode);
BOOLEAN Blitter_IsScalingSupported (uint8_t srcPixelFormat, int32_t srcWidth, 
                  int32_t srcHeight,uint8_t dstPixelFormat, int32_t dstWidth,int32_t dstHeight);

int32_t Blitter_blast(BlitterOperationList *opList);


#endif /* CDI_BLITTER_H_INCLUDED */

