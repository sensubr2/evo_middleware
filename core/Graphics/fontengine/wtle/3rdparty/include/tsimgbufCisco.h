/*****************************************************************************
 *
 *  tsimgbuf.h  - Declares the interface to an image buffer representation
 *
 *  Copyright (C) 2002, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSIMGBUFCISCO_H
#define TSIMGBUFCISCO_H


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
typedef struct TsImageBufferCisco_
{
    TsLength xSize;     /* number of columns or pixels per scanline */
    TsLength ySize;     /* number of rows or scanlines */
    TsByte **rows;      /* image data */
    TsUInt8  bpp;       /* bytes per pixel, 3 for RGB and 4 for RGBA */
    TsBool   userDefinedBuffer; /* TRUE if the buffer was supplied by the user */
#ifdef DEBUG_PIXEL_EXTREMES
    TsInt32 minx;
    TsInt32 miny;
    TsInt32 maxx;
    TsInt32 maxy;
#endif
} TsImageBufferCisco;

/*****************************************************************************
 *
 *  Enumeration of color type.
 *
 *  <GROUP imagebuf>
 */
typedef enum
{
	TS_COLOR_TYPE_ALPHA_CISCO = 1,
    TS_COLOR_TYPE_RGB_CISCO = 3,                  /* RGB color type */
    TS_COLOR_TYPE_RGBA_CISCO = 4                  /* RGBA color type */
} TsColorTypeCisco;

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
 *      bgColor         - [in] 1-bit background color
 *      colorType       - [in] number of bytes for one pixel, for Cisco always 1
 *      buffer          - [in] pointer to optional user supplied buffer
 *      bufferSize      - [in] size of user supplied buffer in bytes
 *      applyBkgColor   - [in] TsBool flag to apply the bkgColor or not.
 *
 *  Return value:
 *      TS_OK if the function completes successfully;
 *      TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG if pD is NULL;
 *      TS_ERR_ARGUMENT_OUT_OF_RANGE if colorType is not TS_COLOR_TYPE_ALPHA_CISCO.
 *
 *  <GROUP imagebuffer>
 */
TS_EXPORT(TsResult)
TsImageBufferCisco_initEx(TsImageBufferCisco *pD, TsLength width, TsLength height,
                   TsUInt8 bgColor, TsColorTypeCisco colorType, TsByte *buffer, TsUInt32 bufferSize, TsBool applyBkgColor);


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
 *      bgColor         - [in] 1-bit background color
 *      buffer          - [in] pointer to optional user supplied buffer
 *      bufferSize      - [in] size of user supplied buffer in bytes
 *      applyBkgColor   - [in] TsBool flag to apply the bkgColor or not.
 *
 *  Return value:
 *      TS_OK or error code.
 *
 *  <GROUP imagebuffer>
 */
TS_EXPORT(TsResult)
TsImageBufferCisco_init(TsImageBufferCisco *pD, TsLength width, TsLength height, TsUInt8 bkgColor,
                   TsByte *buffer, TsUInt32 bufferSize, TsBool applyBkgColor);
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
TsImageBufferCisco_done(TsImageBufferCisco *pD);


TS_END_HEADER

#endif /* TSIMGBUF_H */
