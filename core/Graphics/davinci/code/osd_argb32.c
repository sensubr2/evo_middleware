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
*  File Name       : osd_argb32.c
*  Description     : OnScreen Display argb32 functions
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
#include <blitter.h>
#include "cdi_blitter.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "cdi_surface.h"
#include "cdi_blitter.h"
#include "osd_argb32.h"
#include "davinciconfig.h"
#include "softwarerender.h"

uint32_t argb32_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return argb;
}

int32_t
map_argb32_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t amount)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint32_t *data = NULL;
    uint32_t rc = 0;
    DBG((CVR_API, MOD_DAL, "map_argb32_AdjustBrightness"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    data = (uint32_t*)cdi->mem[y] + x;
    rc = daVinci2D_argb32_adjust(data, w, h, cdi->stride, amount);
    DBG((CVR_API, MOD_DAL, "map_argb32_AdjustBrightness - status:0x%0X", rc));
    return rc;
}

int32_t argb32_Fill2D(  DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        uint32_t w, uint32_t h, uint32_t driverColor )
{
    uint32_t *buffer = NULL;
    uint32_t l = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    buffer = (uint32_t*)cdi->readModifyWriteBuffer;
    for ( l = 0; l < w; l ++ )
        buffer[l] = driverColor;

    while ( h > 0 )
    {
        lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint32_t)), SEEK_SET );
        write( cdi->fd, buffer, w * sizeof(uint32_t) );
        y++;
        h--;
    }
    return ERR_DAVINCI_OK;
}

uint32_t argb32_FromDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return argb;
}

int32_t map_argb32_Fill2D(  DavinciCanvas *canvas, int32_t x, int32_t y,
                            uint32_t w, uint32_t h, uint32_t driverColor )
{
    uint32_t status = ERR_DAVINCI_OK;
    BOOLEAN useBlitter = FALSE;

    useBlitter = GenUtil_CheckBlitterThreshold(canvas, WRITEIMAGELINEMODE_FILL_COLOR, w, h);

    GRAPHICS_PERFORMANCE_REPORT_SET_BLITTER_USAGE(useBlitter);

    if(useBlitter)
    {
        Blitter_FillOperation( canvas, x, y, w, h, driverColor);
    }
    else
    {
        status = contigMsync(canvas, "map_argb32_Fill2D");
        if(status == ERR_DAVINCI_OK)
        {
            status = BlitterSW_FillArea_32axxx(canvas, x, y, w, h, driverColor);
        }
    }
    return status;
}

int32_t map_argb32_Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        void *data, uint32_t dataLen,
                                        uint8_t *translationTable,
                                        uint32_t *palette)
{
    uint32_t *dest = NULL;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint8_t *d = (uint8_t*)data;
    uint8_t *ed = d + dataLen;
    uint32_t pix = 0;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint32_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
    dest += x;

    if ( palette != NULL )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_argb32_Write8BPPScanline cannot deal with custom palette\n"));
        for(;;);
    }

    if ( translationTable == NULL )
    {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( *d++ );
            if ( pix & 0xFF000000 ) *dest++ = pix;
            else dest++;
        }
    } else {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( translationTable[*d++] );
            if ( pix & 0xFF000000 ) *dest++ = pix;
            else dest++;
        }
    }

    return ERR_DAVINCI_OK;
}

int32_t argb32_Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void *data, uint32_t dataLen,
                                    uint8_t *translationTable,
                                    uint32_t *palette)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint32_t *dest = NULL;
    uint32_t rwsize = dataLen * sizeof(uint32_t);
    uint8_t *d = (uint8_t*)data;
    uint8_t *ed = d + dataLen;
    uint32_t pix = 0;

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint32_t*)cdi->readModifyWriteBuffer;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint32_t)), SEEK_SET );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    rc = read( cdi->fd, dest, rwsize );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint32_t)), SEEK_SET );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;

    if ( palette != NULL )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32_Write8BPPScanline cannot deal with custom palette\n"));
        for(;;);
    }

    if ( translationTable == NULL )
    {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( *d++ );
            if ( pix & 0xFF000000 )
            {
                dest[0] = pix;
            }
            dest++;
        }
    } else {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( translationTable[*d++] );
            if ( pix & 0xFF000000 )
            {
                dest[0] = pix;
            }
            dest++;
        }
    }

    dest = (uint32_t*)cdi->readModifyWriteBuffer;
    rc = write( cdi->fd, dest, rwsize );
    if ( rc == -1 )
    {
        return ERR_DAVINCI_FAILED;
    }
    return ERR_DAVINCI_OK;
}

int32_t map_argb32_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                void **result, DavinciCanvas *destCanvas)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint32_t *dest;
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
        dest = (uint32_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
        dest += x;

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

int32_t argb32_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            void **result, DavinciCanvas *destCanvas)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint32_t *dest = NULL;
    uint32_t rwsize = 0;
    uint32_t numPixels = 0, sizemem = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    canvas->driverData->cachePtrX = x;
    canvas->driverData->cachePtrY = y;

    numPixels = canvas->driverData->width - x;
    rwsize = numPixels * sizeof(uint32_t);

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    result[0] = NULL;

    dest = (uint32_t*)cdi->readModifyWriteBuffer;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint32_t)), SEEK_SET );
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

int32_t map_argb32_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                  uint32_t len, void *data, int32_t mode,
                                  uint32_t Color)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DAL, "map_argb32_WriteImageLine"));
    rc = axxx32CanvasWriteline(canvas, x, y, len, data, mode, Color, 1);
    DBG((CVR_API, MOD_DAL, "map_argb32_WriteImageLine - status:0x%0X", rc));
    return rc;
}

int32_t argb32_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t len, void *data, int32_t mode,
                              uint32_t replaceZeroColor)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint32_t *dest = NULL;
    uint32_t *source = (uint32_t*)data;
    uint32_t rwsize = len * sizeof(uint32_t);

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint32_t*)cdi->readModifyWriteBuffer;

    if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint32_t)), SEEK_SET );
        if ( rc == -1 )
            return ERR_DAVINCI_FAILED;
        rc = read( cdi->fd, dest, rwsize );
        if ( rc == -1 )
            return ERR_DAVINCI_FAILED;
    }

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            *dest++ = *source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xFF000000 ) *dest++ = source[0];
            else dest++;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xFF000000 ) *dest++ = replaceZeroColor;
            else *dest++ = source[0];
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xFF000000 ) *dest++ = source[0];
            else *dest++ = replaceZeroColor;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    }

    if ( rc == ERR_DAVINCI_OK )
    {
        dest = (uint32_t*)cdi->readModifyWriteBuffer;
        rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint32_t)), SEEK_SET );
        if ( rc == -1 )
            return ERR_DAVINCI_FAILED;
        rc = write( cdi->fd, dest, rwsize );
        if ( rc == -1 )
        {
            return ERR_DAVINCI_FAILED;
        }
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t argb32_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                      uint32_t len, void *data, int32_t mode,
                                      uint32_t replaceZeroColor)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint32_t *source = (uint32_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint32_t) ), SEEK_SET );
            write( cdi->fd, source, sizeof(uint32_t) );
            source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xFF000000 )
            {
                lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint32_t) ), SEEK_SET );
                write( cdi->fd, source, sizeof(uint32_t) );
            }
            y++;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32_WriteImageLineVertical - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32_WriteImageLineVertical - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t map_argb32_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                          uint32_t len, void *data, int32_t mode,
                                          uint32_t Color)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    CDISurface *cdi = NULL;
    DBG((CVR_API, MOD_DAL, "map_argb32_WriteImageLineVertical"));
    cdi = canvas->driverData->implementationData;
    rc = axxx32CanvasWriteline(canvas, x, y, len, data, mode, Color, cdi->stride);
    DBG((CVR_API, MOD_DAL, "map_argb32_WriteImageLineVertical - status:0x%0X", rc));
    return rc;
}

int32_t argb32_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                     uint32_t len, void *data, int32_t mode,
                                     uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint32_t *source = (uint32_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint32_t) ), SEEK_SET );

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            write( cdi->fd, source, sizeof(uint32_t) );
            source++;
            lseek( cdi->fd, (-2 * (off_t)sizeof(uint32_t)), SEEK_CUR );
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xFF000000 )
            {
                write( cdi->fd, source, sizeof(uint32_t) );
                lseek( cdi->fd, (-2 * (off_t)sizeof(uint32_t)), SEEK_CUR );
            } else {
                lseek( cdi->fd, (-1 * (off_t)sizeof(uint32_t)), SEEK_CUR );
            }
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32_WriteImageLineReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32_WriteImageLineReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t map_argb32_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                         uint32_t len, void *data, int32_t mode,
                                         uint32_t Color)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DAL, "map_argb32_WriteImageLineReverse"));
    rc = axxx32CanvasWriteline(canvas, x, y, len, data, mode, Color, -1);
    DBG((CVR_API, MOD_DAL, "map_argb32_WriteImageLineReverse - status:0x%0X", rc));
    return rc;
}

int32_t argb32_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                             uint32_t len, void *data, int32_t mode,
                                             uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint32_t *source = (uint32_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint32_t) ), SEEK_SET );
            write( cdi->fd, source, sizeof(uint32_t) );
            source++;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xFF000000 )
            {
                lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint32_t) ), SEEK_SET );
                write( cdi->fd, source, sizeof(uint32_t) );
            }
            y--;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32_WriteImageLineVerticalReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32_WriteImageLineVerticalReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}
int32_t map_argb32_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                                 uint32_t len, void *data, int32_t mode,
                                                 uint32_t Color)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    CDISurface *cdi = NULL;
    DBG((CVR_API, MOD_DV3, "map_argb32_WriteImageLineVerticalReverse"));
    cdi = canvas->driverData->implementationData;
    rc = axxx32CanvasWriteline(canvas, x, y, len, data, mode, Color, -cdi->stride);
    DBG((CVR_API, MOD_DV3, "map_argb32_WriteImageLineVerticalReverse - status:0x%0X", rc));
    return rc;
}

