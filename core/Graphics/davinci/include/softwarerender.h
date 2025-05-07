
/* ***************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name   :       Graphics
 *File Name       :       softwarerender.h
 *Author          :       Sindhura
 *Creation Date   :       2/16/2010
 *
 *Description     :       This file includes all function prototypes of softwarerender.c
 *
 *
 ************************************************************************** */
#ifndef SOFTWARERENDER_H
#define SOFTWARERENDER_H


extern int32_t axxx32CanvasWriteline(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t length, void *data,
                                                       int32_t mode, uint32_t replaceZeroColor,int32_t stride);
extern int32_t axxx32PremultCanvasWriteline(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t length, void *data,
                                                        int32_t mode, uint32_t replaceZeroColor,int32_t stride);
extern uint32_t ARGB2AYUV(uint32_t argb);
extern uint32_t AYUV2ARGB(uint32_t ayuv);
extern int32_t daVinci2D_clut8_writeline(uint8_t *dest, uint32_t len,
                                         void *data, int32_t mode,
                                         uint32_t color, int32_t stride);
extern int32_t daVinci2D_clut8_writeline8bpp(uint8_t *dest, uint32_t len,
                                             uint8_t *data, uint8_t *ttable,
                                             uint32_t *palette, int32_t mode);
extern int32_t daVinci2D_clut8_fill(uint8_t *dest, int32_t stride, uint32_t w,
                                    uint32_t h, uint32_t color);
extern int32_t daVinci2D_clut8_adjust(uint8_t *data, int32_t w, uint32_t h,
                                      uint32_t stride, uint32_t amount);
extern int32_t daVinci2D_argb32Premult_adjust(uint32_t *data, int32_t w, uint32_t h,
                                uint32_t stride, uint32_t amount);
extern int32_t swRenderBlendLineAxxx32ToAxxx32Premult(uint32_t *dest, uint32_t length, void *data, uint32_t color, int32_t stride);
extern int32_t swRenderAxxx32Line(uint32_t *dest, uint32_t len, void *data, int32_t mode, uint32_t color, int32_t stride);
extern int32_t swRenderAxxx32CanvasShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color);
extern int32_t swRenderAxxx16CanvasShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color);
extern int32_t swRenderAxxx32PremultLine(uint32_t *dest, uint32_t length, void *data, int32_t mode, uint32_t color, int32_t stride);
/*CQ:00277718 Application Crasher when loading a marquee Interactive application*/
extern int32_t swRenderAxxx32BufferLine (uint32_t *dest, uint32_t len,
                                                          void *data, int32_t mode,
                                                          uint32_t color, int32_t stride);
extern int32_t swRenderAxxx32PremultBufferLine (uint32_t *dest, uint32_t len,
                                                          void *data, int32_t mode,
                                                          uint32_t color, int32_t stride);
extern int32_t swRenderAxxx4444BufferWriteline (uint16_t *dest, uint16_t len, void *data,
                                                           int32_t mode, uint32_t replaceZeroColor,
                                                           int32_t stride);
/* Balaguru - 1555ARGB */
extern int32_t daVinci2D_argb1555_writeline(uint16_t *dest, uint32_t len,
                                            void *data, int32_t mode,
                                            uint32_t replaceZeroColor, int32_t stride);
extern int32_t swRenderAxxx4444Writeline(uint16_t *dest, uint32_t len, void *data,
                                   int32_t mode, uint32_t replaceZeroColor,
                                   int32_t stride);

extern int32_t daVinci2D_argb1555_writeline8bpp(uint16_t *dest, uint32_t len,
                                              uint8_t *data, uint8_t *ttable,
                                              uint32_t *palette, int32_t mode);

extern int32_t swRenderAxxx4444Writeline8bpp(uint16_t *dest, uint32_t len, uint8_t *data,
                                                uint8_t *translationTable, uint32_t *palette,
                                                int32_t mode);

extern int32_t daVinci2D_argb32_writeline8bpp(uint32_t *dest, uint32_t len,
                                              uint8_t *data, uint8_t *ttable,
                                              uint32_t *palette, int32_t mode);
extern int32_t daVinci2D_ayuv32_writeline8bpp(uint32_t *dest, uint32_t len,
                                              uint8_t *data, uint8_t *ttable,
                                              uint32_t *palette, int32_t mode);
/* Balaguru - 1555ARGB */
extern int32_t daVinci2D_argb1555_adjust(uint16_t *data, int32_t w, uint32_t h,
                                uint32_t stride, uint32_t amount);
extern int32_t swRenderAxxx4444Adjust(uint16_t *data, int32_t w, uint32_t h,
                                uint32_t stride, uint32_t amount);

extern int32_t daVinci2D_argb32_adjust(uint32_t *data, int32_t w, uint32_t h,
                                       uint32_t stride, uint32_t amount);
extern int32_t daVinci2D_ayuv32_adjust(uint32_t *data, int32_t w, uint32_t h,
                                       uint32_t stride, uint32_t amount);
extern void swRenderBlendARGB( uint32_t *dest, uint32_t pixLength, void *data, int32_t stride);
extern void swRenderBlendARGBPremult( uint32_t *dest, uint32_t pixLength, void *data,int32_t stride);

int32_t BlitterSW_FillArea_32axxx(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                            int32_t srcWidth, int32_t srcHeight, uint32_t fillColor);

int32_t BlitterSW_Operation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                             uint8_t globalAlpha, int8_t Opmode, int32_t blitParams);


int32_t BlitterSW_CopyOperation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                                 int32_t srcWidth, int32_t srcHeight,
                                 DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                                 uint8_t globalAlpha, int32_t blitParams);

int32_t BlitterSW_BlendOperation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                                 int32_t srcWidth, int32_t srcHeight,
                                 DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                                 uint8_t globalAlpha, int32_t blitParams);

int32_t BlitterSW_ResizeOperation(DavinciCanvas *srcCanvas, int32_t srcX,
                                   int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                   DavinciCanvas * dstCanvas, int32_t dstX,
                                   int32_t dstY, int32_t dstWidth, int32_t dstHeight,
                                   uint8_t globalAlpha, int32_t blitParams);

int32_t BlitterSW_ResizeBlendOperation(DavinciCanvas *srcCanvas, int32_t srcX,
                                   int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                   DavinciCanvas * dstCanvas, int32_t dstX,
                                   int32_t dstY, int32_t dstWidth, int32_t dstHeight,
                                   uint8_t globalAlpha, int32_t blitParams);

int32_t BlitterSW_ShadeArea(DavinciCanvas *dstCanvas,
                             int32_t XPos, int32_t YPos,
                             int32_t width, int32_t height,
                             uint32_t color, davinci_AlphaBlendRule rule);

int32_t swRenderARGB4444ToABGR4444Writeline(uint16_t *destDataABGR4444, uint32_t len, void *srcDataARGB4444,
           int32_t mode, uint32_t replaceZeroColor, int32_t stride);


typedef int32_t (*writeLineFn)(void *dest, uint32_t length, void *data,
                                          int32_t mode, uint32_t replaceZeroColor,
                                          int32_t stride);

int32_t swRenderLine(void *dest, uint32_t destPixelFormat, uint32_t length,
                                   void *src, uint32_t srcPixelFormat, 
                                   int32_t mode, uint32_t color,
                                   int32_t stride); 


#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444 
/*RGBA4444 format*/
extern int32_t swRenderXXXA4444BufferWriteline (uint16_t *dest, uint16_t len, void *data,
                                   int32_t mode, uint32_t replaceZeroColor, int32_t stride);
extern int32_t swRenderXXXA4444Writeline(uint16_t *dest, uint32_t len, void *data,
                                   int32_t mode, uint32_t replaceZeroColor, int32_t stride);
extern int32_t
swRenderRGBA4444Writeline8bpp(uint16_t *dest, uint32_t len, uint8_t *data, uint8_t *translationTable, 
                                   uint32_t *palette, int32_t mode);
extern int32_t swRenderXXXA4444CanvasShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t w, 
                                   uint32_t height, uint32_t color);
#endif      

int32_t BlitterSW_ScaledOperation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                             int32_t dstWidth, int32_t dstHeight,uint8_t globalAlpha, int8_t Opmode, int32_t blitParams);

#endif
