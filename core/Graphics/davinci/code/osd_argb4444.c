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
*  File Name       : osd_argb4444.c
*  Description     : osd_argb4444 functions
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
#include <string.h> /*memmove*/
#include <unistd.h>	/*lseek read write*/
#include <sys/types.h>
#include <fcntl.h>
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "osd_argb4444.h"

uint32_t argb4444_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    uint16_t a = (uint16_t) ( (argb >> 28 ) & 15 );
    uint16_t r = (uint16_t) ( (argb >> 20 ) & 15 );
    uint16_t g = (uint16_t) ( (argb >> 12 ) & 15 );
    uint16_t b = (uint16_t) ( (argb >>  4 ) & 15 );
    argb = ( a << 12 ) | ( r << 8 ) | ( g << 4 ) | b;
    return argb;
}

uint32_t argb4444_FromDriverColor( DavinciCanvas *canvas, uint32_t s )
{
    static uint32_t scale_4bit_to_8bit[] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF };
    uint32_t a = ( s >> 12 ) & 15;
    uint32_t r = ( s >>  8 ) & 15;
    uint32_t g = ( s >>  4 ) & 15;
    uint32_t b = ( s       ) & 15;

    a = scale_4bit_to_8bit[ a ];
    r = scale_4bit_to_8bit[ r ];
    g = scale_4bit_to_8bit[ g ];
    b = scale_4bit_to_8bit[ b ];

    return ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;
}

int32_t argb4444_Fill2D(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        uint32_t w, uint32_t h, uint32_t driverColor )
{
    uint16_t *buffer = NULL;
    uint32_t l = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    buffer = (uint16_t*)cdi->readModifyWriteBuffer;
    for ( l = 0; l < w; l ++ ) buffer[l] = (uint16_t)driverColor;

    while ( h > 0 )
    {
        lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint16_t)), SEEK_SET );
        write( cdi->fd, buffer, w * sizeof(uint16_t) );
        y++;
        h--;
    }
    return ERR_DAVINCI_OK;
}

int32_t map_argb4444_Fill2D(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t driverColor )
{
    uint16_t *dest = NULL;
    uint32_t l = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    while ( h > 0 )
    {
        dest = (uint16_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
        dest += x;

        for ( l = 0; l < w; l ++ ) dest[l] = (uint16_t)driverColor;
        y++;
        h--;
    }
    return ERR_DAVINCI_OK;
}
/* *******************************************************************************
 *
 * Write8BPP Scanline Data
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
 * NOTE:
 *  No implementation supports the optional transform palette yet but this isn't
 *  used anywhere in daVinci either yet.
 *
 ****************************************************************************** */

int32_t argb4444_Write8BPPScanline( DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void *data, uint32_t dataLen,
                                    uint8_t *translationTable,
                                    uint32_t *palette )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *dest = NULL;
    uint32_t rwsize = dataLen * sizeof(uint16_t);
    uint8_t *d = (uint8_t*)data;
    uint8_t *ed = d + dataLen;
    uint32_t pix = 0;

    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint16_t*)cdi->readModifyWriteBuffer;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint16_t)), SEEK_SET );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    rc = read( cdi->fd, dest, rwsize );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint16_t)), SEEK_SET );
    if ( rc == -1 ) return ERR_DAVINCI_FAILED;

    if ( palette != NULL )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_Write8BPPScanline cannot deal with custom palette\n"));
        for(;;);
    }

    if ( translationTable == NULL )
    {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( *d++ );
            pix = canvas->driver->pfToDriverColor(canvas, pix );
            if ( pix & 0xF000 )
            {
                dest[0] = pix;
            }
            dest++;
        }
    } else {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex(translationTable[*d++]);
            pix = canvas->driver->pfToDriverColor(canvas, pix);
            if ( pix & 0xF000 )
            {
                dest[0] = pix;
            }
            dest++;
        }
    }

    dest = (uint16_t*)cdi->readModifyWriteBuffer;
    rc = write( cdi->fd, dest, rwsize );
    if ( rc == -1 )
    {
        return ERR_DAVINCI_FAILED;
    }
    return ERR_DAVINCI_OK;
}

int32_t map_argb4444_Write8BPPScanline( DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        void *data, uint32_t dataLen,
                                        uint8_t *translationTable,
                                        uint32_t *palette )
{
    uint16_t *dest = NULL;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint8_t *d = (uint8_t*)data;
    uint8_t *ed = d + dataLen;
    uint32_t pix = 0;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint16_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
    dest += x;

    if ( palette != NULL )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_argb16_Write8BPPScanline cannot deal with custom palette\n"));
        for(;;);
    }

    if ( translationTable == NULL )
    {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( *d++ );
            pix = canvas->driver->pfToDriverColor( canvas, pix );
            if ( pix & 0xF000 ) *dest++ = pix;
            else dest++;
        }
    } else {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( translationTable[*d++] );
            pix = canvas->driver->pfToDriverColor( canvas, pix );
            if ( pix & 0xF000 ) *dest++ = pix;
            else dest++;
        }
    }

    return ERR_DAVINCI_OK;
}

int32_t map_argb4444_GetPointer(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void **result, DavinciCanvas *destCanvas )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *dest;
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
        dest = (uint16_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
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

int32_t argb4444_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            void **result, DavinciCanvas *destCanvas )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *dest = NULL;
    uint32_t rwsize = 0;
    uint32_t numPixels = 0, sizemem = 0;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    canvas->driverData->cachePtrX = x;
    canvas->driverData->cachePtrY = y;

    numPixels = canvas->driverData->width - x;
    rwsize = numPixels * sizeof(uint16_t);

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    result[0] = NULL;

    dest = (uint16_t*)cdi->readModifyWriteBuffer;
    rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint16_t)), SEEK_SET );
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
int32_t map_argb4444_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    uint32_t len, void *data, int32_t mode,
                                    uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *dest = NULL;
    uint16_t *source = NULL;
    uint8_t *source8Bit = NULL;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint16_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
    dest += x;
    if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
    {
        source8Bit=(uint8_t*)data;
    }
    else
    {
        source = (uint16_t*)data;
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
            if ( source[0] & 0xF000 ) *dest++ = source[0];
            else dest++;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLine - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLine - transp-is-color\n")); for(;;);
    }
     else if(mode == WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA)
     {

        while (len-- > 0)
        {
             register uint8_t sr, sg, sb, db, dg, dr, s_alpha, da, sa;
             s_alpha =  *source8Bit;
             if (s_alpha == 0)/* Source alpha = 0 */
             {
                dest++;
                source8Bit++;
                continue;
             }
             else /* Source alpha > 0 */
             {
                if( s_alpha == 0xff)
                {
                    /*  If source pixels is completely opaque , just fill dest with text color. No need to blend    */
                    *dest++ = replaceZeroColor;
                    source8Bit++;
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
                source8Bit++;
             }
         }
        return ERR_DAVINCI_OK; /* Early return for optimisation */
    }
    return rc;
}

int32_t argb4444_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                uint32_t len, void *data, int32_t mode,
                                uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *dest = NULL;
    uint16_t *source = (uint16_t*)data;
    uint32_t rwsize = len * sizeof(uint16_t);
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;
    dest = (uint16_t*)cdi->readModifyWriteBuffer;
    if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint16_t)), SEEK_SET );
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
            if ( source[0] & 0xF000 ) *dest++ = source[0];
            else dest++;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xF000 ) *dest++ = replaceZeroColor;
            else *dest++ = source[0];
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xF000 ) *dest++ = source[0];
            else *dest++ = replaceZeroColor;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    }

    if ( rc == ERR_DAVINCI_OK )
    {
        dest = (uint16_t*)cdi->readModifyWriteBuffer;
        rc = lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*sizeof(uint16_t)), SEEK_SET );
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

int32_t argb4444_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        uint32_t len, void *data, int32_t mode,
                                        uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *source = (uint16_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint16_t) ), SEEK_SET );
            write( cdi->fd, source, sizeof(uint16_t) );
            source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xF000 )
            {
                lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint16_t) ), SEEK_SET );
                write( cdi->fd, source, sizeof(uint16_t) );
            }
            y++;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLineVertical - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLineVertical - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t map_argb4444_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                            uint32_t len, void *data, int32_t mode,
                                            uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *dest = NULL;
    uint16_t *source = (uint16_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            dest = (uint16_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
            dest += x;
            dest[0] = *source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xF000 )
            {
                dest = (uint16_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
                dest += x;
                dest[0] = source[0];
            }
            y++;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_argb4444_WriteImageLineVertical - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_argb4444_WriteImageLineVertical - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t argb4444_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                       uint32_t len, void *data, int32_t mode,
                                       uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *source = (uint16_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint16_t) ), SEEK_SET );

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            write( cdi->fd, source, sizeof(uint16_t) );
            source++;
            lseek( cdi->fd, (-2 * (off_t)sizeof(uint16_t)), SEEK_CUR );
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xF000 )
            {
                write( cdi->fd, source, sizeof(uint16_t) );
                lseek( cdi->fd, (-2 * (off_t)sizeof(uint16_t)), SEEK_CUR );
            } else {
                lseek( cdi->fd, (-1 * (off_t)sizeof(uint16_t)), SEEK_CUR );
            }
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLineReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLineReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t map_argb4444_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                           uint32_t len, void *data, int32_t mode,
                                           uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *dest = NULL;
    uint16_t *source = (uint16_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint16_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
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
            if ( source[0] & 0xF000 )
            {
                dest[0] = source[0];
            }
            dest--;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_argb4444_WriteImageLineReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: map_argb4444_WriteImageLineReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t argb4444_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                               uint32_t len, void *data, int32_t mode,
                                               uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *source = (uint16_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint16_t) ), SEEK_SET );
            write( cdi->fd, source, sizeof(uint16_t) );
            source++;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xF000 )
            {
                lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + ( x * sizeof(uint16_t) ), SEEK_SET );
                write( cdi->fd, source, sizeof(uint16_t) );
            }
            y--;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLineVerticalReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLineVerticalReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

int32_t map_argb4444_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                                   uint32_t len, void *data, int32_t mode,
                                                   uint32_t replaceZeroColor )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t *dest = NULL;
    uint16_t *source = (uint16_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            dest = (uint16_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
            dest += x;
            dest[0] = *source++;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] & 0xF000 )
            {
                dest = (uint16_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
                dest += x;
                dest[0] = source[0];
            }
            y--;
            source++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLineVerticalReverse - opaque-is-color\n")); for(;;);
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb4444_WriteImageLineVerticalReverse - transp-is-color\n")); for(;;);
    }
    return rc;
}

