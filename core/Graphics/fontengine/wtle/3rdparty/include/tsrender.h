/*****************************************************************************
 *
 *  tsrender.h  - Declares Device context rendering functions.
 *
 *  Copyright (C) 2002-2005, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSRENDER_H
#define TSRENDER_H

#include "tstypes.h"
#include "ts2d.h"
#include "tsdc.h"
#include "tsimage.h"

TS_BEGIN_HEADER

TsResult
TsDC_drawGrayscaleImage(TsDC *dc, TS_CONST TsGlyphImage *img, TsInt32 x, TsInt32 y);

TsResult
TsDC_drawGrayscaleImage_4bpp(TsDC *dc, TS_CONST TsGlyphImage *img, TsInt32 x, TsInt32 y);


/******************************************************************************
*
 *  Draws an image that is compressed using UFST compression.
 *
 *  Description:
 *      UFST provides grayscale glyphs in a compressed form. This function
 *      decompresses the image and draws it to a TsDC.
 *
 *      This function is only used when UFST is the font engine. It is not
 *      used by iType.
 *
 *      The robustness of this routine could be improved to detect invalid
 *      data and avoid a potential buffer overrun. This function relies on
 *      UFST to generate graycale glyphs that are correctly compressed.
 *      Error detection could be put in place here, if needed, but that
 *      would slow down this function.
 *
 *  Parameters:
 *      dc          - [in]  pointer to device context
 *      img         - [in]  TsGlyphImage containing image data
 *      x           - [in]  x-position of upper-left hand corner of image, in output pixels
 *      x           - [in]  y-position of upper-left hand corner of image, in output pixels
 *
 *  Notes:
 *      The implementation in tsrender.c is reference implementation.
 *      It calls setPixel/getPixel. It is not optimized for a particular device context.
 *
 */
TsResult
TsDC_drawUFSTCompressedGrayscaleImage(TsDC *dc, TS_CONST TsGlyphImage *img, TsInt32 x, TsInt32 y);


TsResult
TsDC_drawBinaryImage(TsDC *dc, TS_CONST TsGlyphImage *img, TsInt32 x, TsInt32 y);


TS_END_HEADER

#endif /* TSRENDER_H */
