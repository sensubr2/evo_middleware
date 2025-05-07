/*****************************************************************************
 *
 *  tsimgbufCisco.c - Implements TsImageBuffer object.
 *
 *  Copyright (C) 2003, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsimgbufCisco.h"
#include "tsmem.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsResult
TsImageBufferCisco_initEx(TsImageBufferCisco *buf, TsLength width, TsLength height,
                   TsUInt8 bgColor, TsColorTypeCisco colorType, TsByte *buffer, TsUInt32 bufferSize, TsBool applyBkgColor)
{
    TsIndex k;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(buf);

    if (colorType != TS_COLOR_TYPE_ALPHA_CISCO)
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    buf->bpp = colorType;
    buf->xSize = width;
    buf->ySize = height;

	/* check to see that the user-supplied buffer is the right size */
	if(buffer != NULL && bufferSize != (TsUInt32)(colorType * height * width))
	{
		TS_PRINTF(("Input buffer is not the correct size\n"));
		return TS_ERR_DATA_SIZE_INVALID;
	}

    buf->rows = TS_MALLOC((TsUInt32)height * sizeof(TsByte *));
    if (buf->rows == NULL)
    {
        TS_PRINTF_DEBUG(("Failed to malloc buf->rows (%lu bytes) in TsImageBuffer_init\n",
                         (TsUInt32)height * sizeof(TsByte *)));
        return(TS_ERR_MALLOC_FAIL);
    }
    
    if(buffer != NULL)
    {
    	buf->rows[0] = buffer;
        buf->userDefinedBuffer = TRUE;
    }
    else
    {
        buf->rows[0] = TS_MALLOC((TsInt32)(height * width * buf->bpp) * sizeof(TsByte));
        buf->userDefinedBuffer = FALSE;
    }
    

    if (buf->rows[0] == NULL)
    {
        TS_FREE(buf->rows); /* Klocwork reports 'Inconsistent Freeing of Memory' here. Code has been reviewed and
                               is working as intended. This function cleans up if there is an error. */
        buf->rows = NULL;
        TS_PRINTF_DEBUG(("Failed to malloc buf->rows[0] (%lu bytes) in TsImageBuffer_init\n",
                         (TsInt32)(height * width * buf->bpp) * sizeof(TsByte)));
        return(TS_ERR_MALLOC_FAIL);
    }

    /* Apply background color as required.  Note that this is a 1-bit color, really a level of gray */
	if(applyBkgColor == TRUE)
		TS_MEMSET(buf->rows[0], bgColor, bufferSize);

    /* (k = 0) row pointer set already */
    for (k = 1; k < height; k++)
    {
        buf->rows[k] = buf->rows[k - 1] + (width * buf->bpp);
    }
#ifdef DEBUG_PIXEL_EXTREMES
    buf->minx =  999999999;
    buf->miny =  999999999;
    buf->maxx = -999999999;
    buf->maxy = -999999999;
#endif
    return(TS_OK);

}

TsResult
TsImageBufferCisco_init(TsImageBufferCisco *buf, TsLength width, TsLength height, TsUInt8 bkgColor,
                   TsByte *buffer, TsUInt32 bufferSize, TsBool applyBkgColor)
{
    return(TsImageBufferCisco_initEx(buf, width, height, bkgColor, TS_COLOR_TYPE_ALPHA_CISCO, buffer, bufferSize, applyBkgColor));
}



void
TsImageBufferCisco_done(TsImageBufferCisco *buf)
{
    if (buf == NULL)
        return;

#ifdef DEBUG_PIXEL_EXTREMES
    TS_PRINTF_DEBUG("ImageBuffer saw minx (%d) miny (%d) maxx (%d) maxy (%d)\n",
           buf->minx, buf->miny, buf->maxx, buf->maxy);
#endif
    if (buf->rows != NULL)
    {
        if (buf->rows[0] != NULL && buf->userDefinedBuffer == FALSE)
        {
            TS_FREE(buf->rows[0]); /* only free the buffer if it is ours */
        }
        TS_FREE(buf->rows);
        buf->rows = NULL;
    }
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
