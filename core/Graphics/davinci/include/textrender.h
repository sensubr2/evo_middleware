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
*  Task/Module Name    : davinci
*  File Name           : textrender.h
*  Description         : This file would be used to maintain prototypes
*                        renderglyph functions.
*  Author              : 
******************************************************************************/

#ifndef __TEXT_RENDER_H__
#define __TEXT_RENDER_H__

#define USE_GLYPH_WIDTH    (-1)

int32_t renderGlyphARGB1555(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enable_cache);

int32_t renderGlyphAxxx4444(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enable_cache);
                    
int32_t renderGlyph(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enable_cache);

int32_t renderGlyphTrueColor(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enable_cache);

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444  
int32_t renderGlyphXXXA4444(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enableCache);    
#endif              

#endif /* __TEXT_RENDER_H__ */
