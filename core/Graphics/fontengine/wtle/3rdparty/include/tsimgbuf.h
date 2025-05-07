/*****************************************************************************
 *
 *  tsimgbuf.h  - Declares the interface to an image buffer representation
 *
 *  Copyright (C) 2002, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSIMGBUF_H
#define TSIMGBUF_H


#include "ts2d.h"
#include "tsresult.h"

TS_BEGIN_HEADER

#define TS_COLOR_TYPE_DEFAULT TS_COLOR_TYPE_RGB

/*****************************************************************************
 *
 *  A structure that describes a simple color image.
 *
 *  <GROUP imagebuf>
 */
typedef struct TsImageBuffer_
{
    TsLength xSize;     /* number of columns or pixels per scanline */
    TsLength ySize;     /* number of rows or scanlines */
    TsByte **rows;      /* image data */
    TsUInt8  bpp;       /* bytes per pixel, 3 for RGB and 4 for RGBA */
#ifdef DEBUG_PIXEL_EXTREMES
    TsInt32 minx;
    TsInt32 miny;
    TsInt32 maxx;
    TsInt32 maxy;
#endif
} TsImageBuffer;

/*****************************************************************************
 *
 *  Enumeration of color type.
 *
 *  <GROUP imagebuf>
 */
typedef enum
{
TS_COLOR_TYPE_A = 1,
    TS_COLOR_TYPE_RGB = 3,                  /* RGB color type */
    TS_COLOR_TYPE_RGBA = 4                  /* RGBA color type */
} TsColorType;

/*****************************************************************************
 *
 *  Initializes an image buffer.
 *
 *  Description:
 *      This function initializes the values of an image buffer
 *      structure.  It also allocates space for the image data,
 *      given the width, height and bytes per pixel arguments. 
 *      Note that as this object is an example implementation 
 *      of a derived class that a WTLE client would typically 
 *      create, memory used by the object is dealt with by using 
 *      the TS_MALLOC and TS_FREE macros instead of TsMemMgr 
 *      calls. The effect of this is that when TS_MEM_DBG is 
 *      defined, the memory used by this object is not reported.
 *
 *      When finished the user should call the TsImageBuffer_delete
 *      function to free the image data memory.
 *
 *  Parameters:
 *      pD              - [in] pointer to existing structure
 *      width           - [in] image width in pixels
 *      height          - [in] image height in pixels
 *      bgColor         - [in] image background color
 *      colorType       - [in] number of bytes for one pixel, 3 for RGB and 4 for RGBA
 *
 *  Return value:
 *      TS_OK if the function completes successfully;
 *      TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG if pD is NULL;
 *      TS_ERR_ARGUMENT_OUT_OF_RANGE if colorType is neither TS_COLOR_TYPE_RGB nor TS_COLOR_TYPE_RGBA.
 *
 *  <GROUP imagebuffer>
 */
TS_EXPORT(TsResult)
TsImageBuffer_initEx(TsImageBuffer *pD, TsLength width, TsLength height,
                   TsUInt8 bgColor, TsColorType colorType);


/*****************************************************************************
 *
 *  Initializes an image buffer.
 *
 *  Description:
 *      This function initializes the values of an image buffer
 *      structure.  It also allocates space for the image data,
 *      given the width and height arguments. Note that as this
 *      object is an example implementation of a derived class
 *      that a WTLE client would typically create, memory used
 *      by the object is dealt with by using the TS_MALLOC and
 *      TS_FREE macros instead of TsMemMgr calls. The effect of
 *      this is that when TS_MEM_DBG is defined, the memory used
 *      by this object is not reported.
 *
 *      When finished the user should call the TsImageBuffer_delete
 *      function to free the image data memory.
 *
 *  Parameters:
 *      pD              - [in] pointer to existing structure
 *      width           - [in] image width in pixels
 *      height          - [in] image height in pixels
 *      bgColor         - [in] image background color
 *
 *  Return value:
 *      TS_OK or error code.
 *
 *  <GROUP imagebuffer>
 */
TS_EXPORT(TsResult)
TsImageBuffer_init(TsImageBuffer *pD, TsLength width, TsLength height,
                   TsUInt8 bgColor);


/*****************************************************************************
 *
 *  Finishes an image buffer.
 *
 *  Description:
 *      This function cleans up an image buffer structure.  Any
 *      memory owned by the structure is freed.
 *
 *      It is an unchecked runtime error to call this function
 *      without having first initialized the structure by
 *      calling TsImageBuffer_init.
 *
 *  Parameters:
 *      pD              - [in] pointer to existing structure
 *
 *  Return value:
 *      TS_OK or error code.
 *
 *  <GROUP imagebuffer>
 */
TS_EXPORT(void)
TsImageBuffer_done(TsImageBuffer *pD);


TS_END_HEADER

#endif /* TSIMGBUF_H */
