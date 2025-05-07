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
*  File Name       : osd_clut8.c
*  Description     : It contains osd_clut8 functions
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
#include "osd_clut8.h"
#include "softwarerender.h"

int32_t
map_clut8_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                           uint32_t w, uint32_t h, uint32_t amount)
{
    uint8_t *data = NULL;
    uint32_t rc = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "map_clut8_AdjustBrightness"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    data = (uint8_t*)cdi->mem[y] + x;
    rc = daVinci2D_clut8_adjust(data, w, h, cdi->stride, amount);
    DBG((CVR_API, MOD_DAL, "map_clut8_AdjustBrightness - status:0x%0X", rc));
    return rc;
}

uint32_t clut8_FromDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return daVinci2D_DriverHook_getColorFromIndex( argb );
}

int32_t clut8_Fill2D(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        uint32_t w, uint32_t h, uint32_t driverColor )
{
    uint8_t *buffer = NULL;
    uint32_t l = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    buffer = (uint8_t*)cdi->readModifyWriteBuffer;
    for ( l = 0; l < w; l ++ ) buffer[l] = (uint8_t)driverColor;

    while ( h > 0 )
    {
        lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + x, SEEK_SET );
        write( cdi->fd, buffer, w );
        y++;
        h--;
    }
    return ERR_DAVINCI_OK;
}

int32_t map_clut8_Fill2D(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t driverColor )
{
    uint8_t *dest = NULL;
    uint32_t l = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    DBG((CVR_API, MOD_DAL, "Inside Map CLUT8 Fill2D"));
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    DBG((CVR_FRQ, MOD_DAL, "cdi->mem[0]=%d\n",cdi->mem[0]));

    /* Warning, assumes scanlines are all mod 4 aligned */
    if ( ( x & 3 ) || ( w & 3 ) )
    {
        h+=y;
        dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + x));
        while ( y != h )
        {
             memset( dest + (cdi->pixWidth * cdi->bytes_per_pixel * y), driverColor, w );
            y++;
        }
    } else {
        uint32_t *pd;
        driverColor = ( driverColor << 8 ) | driverColor;
        driverColor = ( driverColor << 16 ) | driverColor;
        w/=4;
        h+=y;
        while ( y != h )
        {
            pd = (uint32_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y) + x));
            for ( l = 0; l < w; l ++ ) pd[l] = driverColor; //Nalini: Possible to use memset?
            y++;
        }
    }
    return ERR_DAVINCI_OK;
}

int32_t map_clut8_Write8BPPScanline(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        void *data, uint32_t dataLen,
                                        uint8_t *translationTable,
                                        uint32_t *palette )
{
    uint8_t *dest = NULL;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint8_t *d = (uint8_t*)data;
    uint8_t *ed = d + dataLen;
    uint8_t pix = 0;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
    dest += x;

    if ( palette != NULL )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_clut8_Write8BPPScanline cannot deal with custom palette\n"));
        for(;;);
    }

    if ( translationTable == NULL )
    {
        while ( d != ed )
        {
            if ( d[0] ) *dest = d[0];
            dest++;
            d++;
        }
    } else {
        while ( d != ed )
        {
            pix = translationTable[ *d++ ];
            if ( pix ) *dest = pix;
            dest++;
        }
    }

    return ERR_DAVINCI_OK;
}

int32_t clut8_Write8BPPScanline(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void *data, uint32_t dataLen,
                                    uint8_t *translationTable,
                                    uint32_t *palette )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint32_t rwsize = dataLen * sizeof(uint8_t);
    uint8_t *d  = (uint8_t*)data;
    uint8_t *ed = d + dataLen;
    uint32_t pix = 0;

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)cdi->readModifyWriteBuffer;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)), SEEK_SET );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    rc = read( cdi->fd, dest, rwsize );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)), SEEK_SET );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;

    if ( palette != NULL )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: clut8_Write8BPPScanline cannot deal with custom palette\n"));
        for(;;);
    }

    if ( translationTable == NULL )
    {
        while ( d != ed )
        {
            if ( d[0] ) *dest++ = d[0];
            else dest++;
            d++;
        }
    } else {
        while ( d != ed )
        {
            pix = translationTable[ *d++ ];
            if ( pix ) *dest++ = pix;
            else dest++;
        }
    }

    dest = (uint8_t*)cdi->readModifyWriteBuffer;
    rc = write( cdi->fd, dest, rwsize );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    return ERR_DAVINCI_OK;
}

int32_t map_clut8_GetPointer(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                void **result, DavinciCanvas *destCanvas )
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
/* *******************************************************************************
 *
 * Get scanline row buffer
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          -   using file system interface
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using file system interface
 *  PIXEL_FORMAT_YUV            -   using file system interface
 *  PIXEL_FORMAT_CLUT8          -   using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            -   using memory mapped framebuffer
 *
 ****************************************************************************** */
int32_t clut8_GetPointer(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            void **result, DavinciCanvas *destCanvas )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint32_t rwsize = 0;
    uint32_t numPixels = 0, sizemem = 0;

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    canvas->driverData->cachePtrX = x;
    canvas->driverData->cachePtrY = y;

    numPixels = canvas->driverData->width - x;
    rwsize = numPixels * sizeof(uint8_t);

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    result[0] = NULL;

    dest = (uint8_t*)cdi->readModifyWriteBuffer;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)), SEEK_SET );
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

/* *******************************************************************************
 *
 * Scanline write routine ( write native format horizontal data, left to right )
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          -   using file system interface
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using file system interface
 *  PIXEL_FORMAT_YUV            -   using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using file system interface
 *  PIXEL_FORMAT_CLUT8          -   using memory mapped frame buffer
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using memory mapped frame buffer
 *  PIXEL_FORMAT_YUV            -   using memory mapped frame buffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using memory mapped frame buffer
 *
 ******************************************************************************* */
int32_t map_clut8_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                 uint32_t len, void *data, int32_t mode,
                                 uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint8_t *source = (uint8_t*)data;
    uint8_t *end = source + len;

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
    dest += x;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        memmove( dest, source, len );
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( source != end )
        {
            if ( source[0] ) dest[0] = source[0];
            dest++;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_clut8_WriteImageLine - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_clut8__WriteImageLine - transp-is-color\n")); for(;;);
    }
    else if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
     {

        while (len-- > 0)
        {
             register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa;
             s_alpha =  *source;
             if (s_alpha == 0)/* Source alpha = 0 */
             {
                dest++;
                source++;
                continue;
             }
             else /* Source alpha > 0 */
             {
                if( s_alpha == 0xff)
                {
                    /*  If source pixels is completely opaque , just fill dest with text color. No need to blend    */
                    *dest++ = replaceZeroColor;
                    source++;
                    continue;
                }

                /* Source alpha is not Opaque */
                /* only do calculation if source alpha level > 0 (otherwise source completely invisible) */


                da = (uint8_t)(*dest >> 24);
                dr  = (uint8_t)(*dest >> 16); /* Auto ending is used */
                dg  = (uint8_t)(*dest >> 8 );
                db  = (uint8_t)*dest;

                sr = (uint8_t)(replaceZeroColor >> 16);
                sg = (uint8_t)(replaceZeroColor >> 8 );
                sb = (uint8_t)replaceZeroColor;
                sa =(uint8_t)(replaceZeroColor >> 24);
                da =(uint8_t) (((255-s_alpha)*da+sa*s_alpha)/255);
                dr = (uint8_t)((dr * (255-s_alpha)+sr * s_alpha)/255);
                dg = (uint8_t)((dg * (255-s_alpha)+sg * s_alpha)/255);
                db = (uint8_t)((db * (255-s_alpha)+sb * s_alpha)/255);


                /* slap pixel values together */
                *dest++ = (da << 24) | (dr <<16) | (dg <<8 ) | db;
                source++;
             }
         }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    return rc;
}

int32_t clut8_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                             uint32_t len, void *data, int32_t mode,
                             uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint8_t *source = (uint8_t*)data;
    uint32_t rwsize = len * sizeof(uint8_t);

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)cdi->readModifyWriteBuffer;

    if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        /* seed the buffer with original scanline content */
        rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)), SEEK_SET );
        if ( rc == -1 )
            return ERR_DAVINCI_FAILED;
        rc = read( cdi->fd, dest, rwsize );
        if ( rc == -1 )
            return ERR_DAVINCI_FAILED;
    }

    /* perform op */

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        /* optimise, no need to read the original line for this case */
        while ( len-- > 0 )
        {
            *dest++ = *source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] != 0 ) dest[0] = source[0];
            source++;
            dest++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: clut8_WriteImageLine - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: clut8_WriteImageLine - transp-is-color\n")); for(;;);
    }

    if ( rc == ERR_DAVINCI_OK )
    {
        dest = (uint8_t*)cdi->readModifyWriteBuffer;
        rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)), SEEK_SET );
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

/* *******************************************************************************
 *
 * Write a vertical line of data, top to bottom, in native format
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          using filesystem interface
 *  PIXEL_FORMAT_ARGB32_PACKED  using file system interface
 *  PIXEL_FORMAT_YUV            using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    using file system interface
 *  PIXEL_FORMAT_CLUT8          using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            using memory mapped framebuffer
 *
 ****************************************************************************** */

int32_t map_clut8_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                         uint32_t len, void *data, int32_t mode,
                                         uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
            dest += x;
            *dest = *source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] )
            {
                dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
                dest += x;
                *dest = source[0];
            }
            source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_clut8_WriteImageLineVertical - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_clut8_WriteImageLineVertical - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t clut8_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                     uint32_t len, void *data, int32_t mode,
                                     uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint8_t) ), SEEK_SET );
            write( cdi->fd, source, sizeof(uint8_t) );
            source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] )
            {
                lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint8_t) ), SEEK_SET );
                write( cdi->fd, source, sizeof(uint8_t) );
            }
            source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineVertical - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineVertical - transp-is-color\n")); for(;;);
    }
    return rc;
}

/* *******************************************************************************
 *
 * Write a horizontal scanline of data, right to left, in native format.
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          using filesystem interface
 *  PIXEL_FORMAT_ARGB32_PACKED  using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    using file system interface
 *  PIXEL_FORMAT_YUV            using file system interface
 *  PIXEL_FORMAT_CLUT8          using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            using memory mapped framebuffer
 ****************************************************************************** */
int32_t map_clut8_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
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
    dest += x;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            *dest-- = *source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] ) *dest-- = source[0];
            else dest--;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_clut8_WriteImageLineReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_clut8_WriteImageLineReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t clut8_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    uint32_t len, void *data, int32_t mode,
                                    uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *source = (uint8_t*)data;

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint8_t)), SEEK_SET );

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        /* optimise, no need to read the original line for this case */
        while ( len-- > 0 )
        {
            write( cdi->fd, source, 1 );
            lseek( cdi->fd, -2, SEEK_CUR );
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] != 0 )
            {
                write( cdi->fd, source, 1 );
                lseek( cdi->fd, -1, SEEK_CUR );
            }
            lseek( cdi->fd, -1, SEEK_CUR );
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

/* *******************************************************************************
 *
 * Write a vertical line of data, bottom to top, in native format.
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          using filesystem interface
 *  PIXEL_FORMAT_ARGB32_PACKED  using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    using file system interface
 *  PIXEL_FORMAT_YUV            using file system interface
 *  PIXEL_FORMAT_CLUT8          using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            using memory mapped framebuffer
 *
 ****************************************************************************** */
int32_t map_clut8_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                                uint32_t len, void *data, int32_t mode,
                                                uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *dest = NULL;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
            dest += x;
            *dest = *source++;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] )
            {
                dest = (uint8_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
                dest += x;
                *dest = source[0];
            }
            source++;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_clut8_WriteImageLineVerticalReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_clut8__WriteImageLineVerticalReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t clut8_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                            uint32_t len, void *data, int32_t mode,
                                            uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint8_t) ), SEEK_SET );
            write( cdi->fd, source, sizeof(uint8_t) );
            source++;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] )
            {
                lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint8_t) ), SEEK_SET );
                write( cdi->fd, source, sizeof(uint8_t) );
            }
            source++;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineVerticalReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineVerticalReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}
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

uint32_t clut8_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return daVinci2D_DriverHook_getGlobalPaletteIndexForColor( argb );
}

