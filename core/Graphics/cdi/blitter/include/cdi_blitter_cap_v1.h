/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : cdi_blitter_cap_v1.h
*  Description     : blitter version 1
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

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

BOOLEAN Blitter_IsFormatSupportedV1 (uint32_t pixelFormat, uint32_t clutPixelFormat);

BOOLEAN Blitter_IsFillSupportedV1 (uint32_t pixelFormat);


BOOLEAN Blitter_IsCopyOpSupportedV1 ( uint32_t srcPixelFormat,
                                      uint32_t srcClutPixelFormat,
                                      uint32_t dstPixelFormat,
                                      BOOLEAN* isGlobalBlendingSupported);

BOOLEAN Blitter_IsResizeOpSupportedV1 (  uint32_t srcPixelFormat,
                                         uint32_t srcClutPixelFormat,
                                         uint32_t dstPixelFormat,
                                         BOOLEAN* isGlobalBlendingSupported);

BOOLEAN Blitter_IsBlendSupportedV1(uint32_t srcPixelFormat,
                                   uint32_t internalCDIClutFormat,
                                   uint32_t dstPixelFormat,
                                   uint32_t rule,
                                   BOOLEAN *isGlobalBlendingSupported);


BOOLEAN Blitter_IsShadeOpSupportedV1 (uint32_t pixelFormat);

int32_t Blitter_GetFormatConstraintsV1 (uint32_t pixelFormat,
                                        int32_t count,
                                        uint32_t* XAlignment,
                                        uint32_t* YAlignment,
                                        uint32_t* baseAlignment,
                                        uint32_t* bytesPerLine);

BOOLEAN Blitter_IsResizeAndBlendSupportedV1 (uint32_t srcPixelFormat,
                                             uint32_t srcClutPixelFormat,
                                             uint32_t dstPixelFormat,
                                             uint32_t rule,
                                             BOOLEAN* isGlobalBlendingSupported);

BOOLEAN Blitter_CheckBlendAreaOperationV1 (DavinciCanvas *srcCanvas,
                                           int32_t srcX,
                                           int32_t srcY,
                                           int32_t srcWidth,
                                           int32_t srcHeight,
                                           DavinciCanvas *dstCanvas,
                                           int32_t dstX,
                                           int32_t dstY,
                                           uint32_t rule,
                                           uint8_t globalBlending);

BOOLEAN Blitter_CheckCopyAreaOperationV1 (DavinciCanvas *srcCanvas,
                                          int32_t srcX, int32_t srcY,
                                          int32_t srcW, int32_t srcH,
                                          DavinciCanvas *dstCanvas,
                                          int32_t dstX, int32_t dstY,
                                          uint8_t globalBlending);

BOOLEAN Blitter_CheckFillOperationV1 (DavinciCanvas *srcCanvas,
                                      int32_t XPos, int32_t YPos,
                                      int32_t width, int32_t height);

BOOLEAN Blitter_CheckResizeAreaOperationV1  (DavinciCanvas *srcCanvas,
                                            int32_t srcX, int32_t srcY,
                                            int32_t srcWidth, int32_t srcHeight,
                                            DavinciCanvas *dstCanvas,
                                            int32_t dstX, int32_t dstY,
                                            int32_t dstWidth, int32_t dstHeight,
                                            uint8_t globalBlending);

BOOLEAN Blitter_CheckResizeAndBlendAreaOperationV1  (DavinciCanvas *srcCanvas,
                                                    int32_t srcX, int32_t srcY,
                                                    int32_t srcWidth, int32_t srcHeight,
                                                    DavinciCanvas *dstCanvas,
                                                    int32_t dstX, int32_t dstY,
                                                    int32_t dstWidth, int32_t dstHeight,
                                                    uint32_t rule, uint8_t globalBlending);


BOOLEAN Blitter_CheckShadeAreaOperationV1  (DavinciCanvas *srcCanvas,
                                           int32_t XPos, int32_t YPos,
                                           int32_t width, int32_t height,
                                           uint32_t rule);

int32_t Blitter_UpdateBlitterCapsV1(DavinciBlitter *dvblit);

BOOLEAN Blitter_IsScalingSupportedV1(uint8_t srcPixelFormat, int32_t srcWidth, 
                                         int32_t srcHeight,uint8_t dstPixelFormat, 
                                         int32_t dstWidth, int32_t dstHeight);




