/*****************************************************************************
 *
 *  tsimgbuf.c - Implements TsImageBuffer object.
 *
 *  Copyright (C) 2003, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsimgbuf.h"
#include "tsmem.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsResult
TsImageBuffer_initEx(TsImageBuffer *buf, TsLength width, TsLength height,
                   TsUInt8 bgColor, TsColorType colorType)
{
    TsIndex k;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(buf);

    if ((colorType != TS_COLOR_TYPE_RGB) && (colorType != TS_COLOR_TYPE_RGBA) && (TS_COLOR_TYPE_A != colorType))
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    buf->bpp = colorType;
    buf->xSize = width;
    buf->ySize = height;

    buf->rows = TS_MALLOC((TsUInt32)height * sizeof(TsByte *));
    if (buf->rows == NULL)
    {
        TS_PRINTF_DEBUG(("Failed to malloc buf->rows (%lu bytes) in TsImageBuffer_init\n",
                         (TsUInt32)height * sizeof(TsByte *)));
        return(TS_ERR_MALLOC_FAIL);
    }
    buf->rows[0] = TS_MALLOC((TsInt32)(height * width * buf->bpp) * sizeof(TsByte));
    if (buf->rows[0] == NULL)
    {
        TS_FREE(buf->rows); /* Klocwork reports 'Inconsistent Freeing of Memory' here. Code has been reviewed and
                               is working as intended. This function cleans up if there is an error. */
        buf->rows = NULL;
        TS_PRINTF_DEBUG(("Failed to malloc buf->rows[0] (%lu bytes) in TsImageBuffer_init\n",
                         (TsInt32)(height * width * buf->bpp) * sizeof(TsByte)));
        return(TS_ERR_MALLOC_FAIL);
    }
    TS_MEMSET(buf->rows[0], bgColor, ((TsUInt32)(height * width * buf->bpp) * sizeof(TsByte)));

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
TsImageBuffer_init(TsImageBuffer *buf, TsLength width, TsLength height,
                   TsUInt8 bgColor)
{
    return(TsImageBuffer_initEx(buf, width, height, bgColor, TS_COLOR_TYPE_A));
}

void
TsImageBuffer_done(TsImageBuffer *buf)
{
    if (buf == NULL)
        return;

#ifdef DEBUG_PIXEL_EXTREMES
    TS_PRINTF_DEBUG("ImageBuffer saw minx (%d) miny (%d) maxx (%d) maxy (%d)\n",
           buf->minx, buf->miny, buf->maxx, buf->maxy);
#endif
    if (buf->rows != NULL)
    {
        if (buf->rows[0] != NULL)
        {
            TS_FREE(buf->rows[0]);
        }
        TS_FREE(buf->rows);
        buf->rows = NULL;
    }
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
