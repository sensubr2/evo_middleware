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
*  File Name       : osd_yuv.c
*  Description     : osd_yuv functions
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
#include <sys/types.h>
#include <fcntl.h>
#include<unistd.h>
#include<string.h>
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "osd_yuv.h"
#include "softwarerender.h"
/* *******************************************************************************
 *
 * Convert from ARGB_32 to driver color.
 *
 * Implemented:
 *      PIXEL_FORMAT_CLUT8
 *      PIXEL_FORMAT_ARGB
 *      PIXEL_FORMAT_YUV
 *      PIXEL_FORMAT_ARGB4444
 *
 ****************************************************************************** */
uint32_t yuv_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return ARGB2AYUV(argb)|0xFF000000;
}
/* *******************************************************************************
 *
 * Convert driver color to davinci (ARGB32) color
 *
 * Implemented:
 *      PIXEL_FORMAT_CLUT8
 *      PIXEL_FORMAT_ARGB32_PACKED
 *      PIXEL_FORMAT_YUV
 *      PIXEL_FORMAT_ARGB4444_PACKED
 *
 ****************************************************************************** */

uint32_t yuv_FromDriverColor( DavinciCanvas *canvas, uint32_t yuv )
{
    return AYUV2ARGB( yuv | 0xFF000000 );
}
/* *******************************************************************************
 *
 * Fill2D Implementation
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          using file system interface
 *  PIXEL_FORMAT_ARGB32_PACKED  using file system interface
 *  PIXEL_FORMAT_YUV            using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    using file system interface
 *  PIXEL_FORMAT_CLUT8          using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    using memory mapped framebuffer
 *
 ******************************************************************************* */

int32_t yuv_Fill2D(     DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        uint32_t w, uint32_t h, uint32_t driverColor )
{
    uint8_t *buffer = NULL;
    uint32_t l = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    buffer = (uint8_t*)cdi->readModifyWriteBuffer;
    for ( l = 0; l < w; l ++ )
    {
        *buffer++ = (uint8_t) ((driverColor>>16)&255);
        *buffer++ = (uint8_t) ((driverColor>> 8)&255);
        *buffer++ = (uint8_t) ((driverColor    )&255);
    }
    buffer = (uint8_t*)cdi->readModifyWriteBuffer;

    while ( h > 0 )
    {
        lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)*3), SEEK_SET );
        write( cdi->fd, buffer, w * sizeof(uint8_t) * 3 );
        y++;
        h--;
    }
    return ERR_DAVINCI_OK;
}

int32_t map_yuv_Fill2D(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t driverColor)
{
    uint8_t *dest = NULL;
    uint32_t l = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    while ( h > 0 )
    {
        dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
        dest += ( x * 3 );

        for ( l = 0; l < w; l ++ )
        {
            *dest++ = ( (driverColor >> 16 ) & 255 );
            *dest++ = ( (driverColor >>  8 ) & 255 );
            *dest++ = ( (driverColor       ) & 255 );
        }
        y++;
        h--;
    }
    return ERR_DAVINCI_OK;
}

int32_t yuv_Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                void *data, uint32_t dataLen,
                                uint8_t *translationTable,
                                uint32_t *palette)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint32_t rwsize = dataLen * sizeof(uint8_t) * 3;
    uint8_t *d = (uint8_t*)data;
    uint8_t *ed = d + dataLen;
    uint32_t pix = 0;

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)cdi->readModifyWriteBuffer;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)*3), SEEK_SET );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    rc = read( cdi->fd, dest, rwsize );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)*3), SEEK_SET );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;

    if ( palette != NULL )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: yuv_Write8BPPScanline cannot deal with custom palette\n"));
        for(;;);
    }

    if ( translationTable == NULL )
    {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( *d++ );
            if ( pix & 0xFF000000 )
            {
                pix = ARGB2AYUV( pix );
                dest[0] = ((pix>>16)&255);
                dest[1] = ((pix>> 8)&255);
                dest[2] = ((pix    )&255);
            }
            dest+=3;
        }
    } else {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( translationTable[*d++] );
            if ( pix & 0xFF000000 )
            {
                pix = ARGB2AYUV( pix );
                dest[0] = ((pix>>16)&255);
                dest[1] = ((pix>> 8)&255);
                dest[2] = ((pix    )&255);
            }
            dest+=3;
        }
    }

    dest = (uint8_t*)cdi->readModifyWriteBuffer;
    rc = write( cdi->fd, dest, rwsize );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    return ERR_DAVINCI_OK;
}

int32_t map_yuv_Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void *data, uint32_t dataLen,
                                    uint8_t *translationTable,
                                    uint32_t *palette)
{
    uint8_t *dest = NULL;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint8_t *d = (uint8_t*)data;
    uint8_t *ed = d + dataLen;
    uint32_t pix = 0;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
    dest += ( x * 3 );

    if ( palette != NULL )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_yuv_Write8BPPScanline cannot deal with custom palette\n"));
        for(;;);
    }

    if ( translationTable == NULL )
    {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( *d++ );
            if ( pix & 0xFF000000 )
            {
                pix = ARGB2AYUV( pix );
                dest[0] = ((pix>>16)&255);
                dest[1] = ((pix>> 8)&255);
                dest[2] = ((pix    )&255);
            }
            dest+=3;
        }
    } else {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( translationTable[*d++] );
            if ( pix & 0xFF000000 )
            {
                pix = ARGB2AYUV( pix );
                dest[0] = ((pix>>16)&255);
                dest[1] = ((pix>> 8)&255);
                dest[2] = ((pix    )&255);
            }
            dest+=3;
        }
    }

    return ERR_DAVINCI_OK;
}

int32_t yuv_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                       void **result, DavinciCanvas *destCanvas)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint32_t rwsize = 0;
    uint32_t numPixels = 0, sizemem = 0;

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    canvas->driverData->cachePtrX = x;
    canvas->driverData->cachePtrY = y;

    numPixels = canvas->driverData->width - x;
    rwsize = numPixels * sizeof(uint8_t) * 3;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    result[0] = NULL;

    dest = (uint8_t*)cdi->readModifyWriteBuffer;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)*3), SEEK_SET );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    rc = read( cdi->fd, dest, rwsize );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;

    sizemem = numPixels * destCanvas->driver->pfBytesPerPixel();
    canvas->driverData->readCache = NULL;
    canvas->driverData->readLine = daVinciHEAP_allocate( sizemem, DAVINCI_HEAP_USER_CANVAS_LINE_CACHE );
    if ( canvas->driverData->readLine == NULL )
    {
        rc = ERR_DAVINCI_NOMEM;
    } else {
        if ( canvas->driver->pfGetPixelFormat() == destCanvas->driver->pfGetPixelFormat() )
        {
            memmove( canvas->driverData->readLine, cdi->readModifyWriteBuffer, sizemem );
        } else {
            daVinci2D_DriverHook_pixelEncodingTranslation( canvas,
                                                           cdi->readModifyWriteBuffer,
                                                           numPixels,
                                                           destCanvas,
                                                           canvas->driverData->readLine );
        }
        rc = ERR_DAVINCI_OK;
    }

    result[0] = canvas->driverData->readLine;
    return rc;
}

int32_t map_yuv_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                           void **result, DavinciCanvas *destCanvas)
{
    int32_t rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
    uint8_t *dest = NULL;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    canvas->driverData->cachePtrX = x;
    canvas->driverData->cachePtrY = y;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    /* Allow multiple pointers if pixelformat is same. */
    if ((canvas->driverData->readLine != NULL) && (canvas->driverData->readCache != canvas->driverData->readLine))
    {
       rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
    }
    else
    {
        dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
        dest += ( x * 3 );

        if ( canvas->driver->pfGetPixelFormat() == destCanvas->driver->pfGetPixelFormat() )
        {
            canvas->driverData->readCache = (void*)dest;
            canvas->driverData->readLine  = (void*)dest;
            rc = ERR_DAVINCI_OK;
        } else {
            uint32_t numPixels = canvas->driverData->width - x;
            uint32_t sizemem = numPixels * destCanvas->driver->pfBytesPerPixel();
            canvas->driverData->readCache = NULL;
            canvas->driverData->readLine = daVinciHEAP_allocate( sizemem, DAVINCI_HEAP_USER_CANVAS_LINE_CACHE );
            if ( canvas->driverData->readLine == NULL )
            {
                rc = ERR_DAVINCI_NOMEM;
            } else {
                daVinci2D_DriverHook_pixelEncodingTranslation( canvas,
                                                               dest,
                                                               numPixels,
                                                               destCanvas,
                                                               canvas->driverData->readLine );
                rc = ERR_DAVINCI_OK;
            }
        }
        canvas->driverData->getPointerCount++;
    }
    result[0] = canvas->driverData->readLine;
    return rc;
}

int32_t yuv_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                           uint32_t len, void *data, int32_t mode,
                           uint32_t driverColor)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint8_t *source = (uint8_t*)data;
    uint32_t rwsize = len * sizeof(uint8_t) * 3;

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)cdi->readModifyWriteBuffer;

    /* this encoding has no alpha, so there is no transparent - hence all operations
     * write the entire scan line area, and we don't care what was there before.
     */

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            *dest++ = *source++;
            *dest++ = *source++;
            *dest++ = *source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        /* YUV has no alpha, therefore has no transparent pixels */
        while ( len-- > 0 )
        {
            *dest++ = *source++;
            *dest++ = *source++;
            *dest++ = *source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        /* YUV has not alpha, therefore no transparent, therefore all is opaque, therefore this is a fill */
        while ( len-- > 0 )
        {
            *dest++ = (driverColor>>16)&255;
            *dest++ = (driverColor>>8)&255;
            *dest++ = driverColor & 255;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        /* YUV has not alpha, therefore no transparent, therefore all is opaque, therefore this is a copy */
        while ( len-- > 0 )
        {
            *dest++ = *source++;
            *dest++ = *source++;
            *dest++ = *source++;
        }
        rc = ERR_DAVINCI_OK;
    }

    if ( rc == ERR_DAVINCI_OK )
    {
        dest = (uint8_t*)cdi->readModifyWriteBuffer;
        rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)*3), SEEK_SET );
        if ( rc == -1 )
            return ERR_DAVINCI_FAILED;
        rc = write( cdi->fd, dest, rwsize );
        if ( rc == -1 )
            return ERR_DAVINCI_FAILED;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}
int32_t map_yuv_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                               uint32_t len, void *data, int32_t mode,
                               uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
    dest += ( x * 3 );

    /* YUV has no perpixel alpha, so copy non transparent is the same as copy */
    if ( ( mode == WRITEIMAGELINEMODE_COPY ) || ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP ) )
    {
        while ( len-- > 0 )
        {
            *dest++ = *source++;
            *dest++ = *source++;
            *dest++ = *source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_yuv_WriteImageLine - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_yuv_WriteImageLine - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t yuv_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                   uint32_t len, void *data, int32_t mode,
                                   uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;
    /* YUV has no transparent pixel data, so copy-no-transparent is just a copy */
    if ( ( mode == WRITEIMAGELINEMODE_COPY ) || ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP ) )
    {
        while ( len-- > 0 )
        {
            lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint8_t) * 3 ), SEEK_SET );
            write( cdi->fd, source, sizeof(uint8_t) * 3 );
            source+=3;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: yuv_WriteImageLineVertical - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: yuv_WriteImageLineVertical - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t map_yuv_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                       uint32_t len, void *data, int32_t mode,
                                       uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;
    /* YUV has no per pixel alpha, so no pixels can be transparent */
    if ( ( mode == WRITEIMAGELINEMODE_COPY ) || ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP ) )
    {
        while ( len-- > 0 )
        {
            dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
            dest += ( x * 3 );
            dest[0] = *source++;
            dest[1] = *source++;
            dest[2] = *source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_yuv_WriteImageLineVertical - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_yuv_WriteImageLineVertical - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t yuv_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                  uint32_t len, void *data, int32_t mode,
                                  uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    /* YUV has no transparent pixel data, so copy-no-transparent is just a copy */
    if ( ( mode == WRITEIMAGELINEMODE_COPY ) || ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP ) )
    {
        lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint8_t) * 3 ), SEEK_SET );
        while ( len-- > 0 )
        {
            write( cdi->fd, source, sizeof(uint8_t) * 3 );
            lseek( cdi->fd, -6, SEEK_CUR );
            source+=3;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: yuv_WriteImageLineReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: yuv_WriteImageLineReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t map_yuv_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                      uint32_t len, void *data, int32_t mode,
                                      uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
    dest += ( x * 3 );

    /* YUV has no perpixel alpha, so copy non transparent is the same as copy */
    if ( ( mode == WRITEIMAGELINEMODE_COPY ) || ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP ) )
    {
        while ( len-- > 0 )
        {
            dest[0] = *source++;
            dest[1] = *source++;
            dest[2] = *source++;
            dest-=3;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_yuv_WriteImageLineReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_yuv_WriteImageLineReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t yuv_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                          uint32_t len, void *data, int32_t mode,
                                          uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;
    /* YUV has no transparent pixel data, so copy-no-transparent is just a copy */
    if ( ( mode == WRITEIMAGELINEMODE_COPY ) || ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP ) )
    {
        while ( len-- > 0 )
        {
            lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint8_t) * 3 ), SEEK_SET );
            write( cdi->fd, source, sizeof(uint8_t) * 3 );
            source+=3;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: yuv_WriteImageLineVertical - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: yuv_WriteImageLineVertical - transp-is-color\n")); for(;;);
    }
    return rc;
}


int32_t map_yuv_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                              uint32_t len, void *data, int32_t mode,
                                              uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;
    /* YUV has no transparent pixel data, so copy-no-transparent is just a copy */
    if ( ( mode == WRITEIMAGELINEMODE_COPY ) || ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP ) )
    {
        while ( len-- > 0 )
        {
            lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint8_t) * 3 ), SEEK_SET );
            write( cdi->fd, source, sizeof(uint8_t) * 3 );
            source+=3;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: yuv_WriteImageLineVerticalReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: yuv_WriteImageLineVerticalReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

