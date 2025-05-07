/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: DynamicARGB1555.c,v 1.1 2007/02/16 12:58:25 steve Exp $

*************************************************************************** */

#include <stddef.h>
#include <string.h> /* for memmove */
#include "type.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include "davinciglob.h"
#include "dynamic16bitcommon.h"

/* ************************************************************************ */

static
int32_t BytesPerPixel( void )
{
    return 2;
}

/* ************************************************************************ */

static
uint32_t GetPixelFormat( void )
{
    return DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED;
}

/* ************************************************************************ */

static
int32_t Create( DavinciCanvas *canvas,
                int32_t x, int32_t y, int32_t width, int32_t height )
{
    int32_t rc = ERR_DAVINCI_SCREENSIZE;
    Dynamic16bitDriverData *dd;

    if ( ( x >= 0 && y >= 0 ) && ( width >= 0 ) && ( height >= 0 ) )
    {
        /* seems to fit! */
        dd = ( Dynamic16bitDriverData*)daVinciHEAP_allocate( sizeof(Dynamic16bitDriverData),
                                                            DAVINCI_HEAP_USER_CANVAS_DRIVER );
        canvas->driverData = (DavinciDriverData*)dd;

        if ( canvas->driverData == NULL )
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {
            
            dd->bmHandle = daVinciHEAP_allocateMoveableBlock(height*width*sizeof(uint16_t), DAVINCI_HEAP_USER_CANVAS_BITMAP);

            if ( dd->bmHandle == INVALID_DAVINCI_MEM_HANDLE )
            {
                daVinciHEAP_free( dd );
                rc = ERR_DAVINCI_NOMEM;
            } else {
                dd->readCache = NULL;
                dd->readLine = NULL;
                dd->getPointerCount = 0;
                dd->lockCount = 0;
                dd->x = x;
                dd->y = y;
                dd->width = width;
                dd->height = height;
                dd->referenceCount = 1;
                rc = ERR_DAVINCI_OK;
            }
        }
    }
    return rc;
}

/* ************************************************************************ */

static
int32_t Destroy( DavinciCanvas *canvas )
{
    Dynamic16bitDriverData *dd = (Dynamic16bitDriverData *)(canvas->driverData);

    if(dd != NULL )
    {
        if(dd->bmHandle != NULL)
            daVinciHEAP_releaseMoveableBlock(dd->bmHandle);

        if ( dd->readLine != NULL )
            daVinciHEAP_free( dd->readLine );

        daVinciHEAP_free( dd );
    }

    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
uint32_t ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    uint16_t a = ( (argb >> 24)?1:0);
    uint16_t r = ( (argb >> 19 ) & 0x1F );
    uint16_t g = ( (argb >> 11 ) & 0x1F );
    uint16_t b = ( (argb >>  3 ) & 0x1F );
    argb = ( a << 15 ) | ( r << 10 ) | ( g << 5 ) | b;
    return argb;
}

/* ************************************************************************ */

static
uint32_t ToARGBColor( DavinciCanvas *canvas, uint32_t color )
{
    /*static uint32_t scale_4bit_to_8bit[] = { 0x00, 0x10, 0x20, 0x34, 0x44, 0x54, 0x68, 0x78, 0x88, 0x9C, 0xAC, 0xBC, 0xCF, 0xDF, 0xEF, 0xFF };*/ /* Balaguru - FIX ME */
    uint32_t a = ( color >> 15 ) & 0x01;
    uint32_t r = ( color >> 10 ) & 0x1F;
    uint32_t g = ( color >>  5 ) & 0x1F;
    uint32_t b = ( color       ) & 0x1F;

    a = (a?255:0);
    r = r << 3;
    g = g << 3;
    b = b << 3;

    /* a = scale_4bit_to_8bit[ a ]; *//* Balaguru - FIX ME ???*/
  /*r = scale_4bit_to_8bit[ r ];
    g = scale_4bit_to_8bit[ g ];
    b = scale_4bit_to_8bit[ b ];*/

    return ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;

}

/* ************************************************************************ */

static
int32_t Fill2D( DavinciCanvas *canvas, int32_t x, int32_t y,
                uint32_t width, uint32_t height, uint32_t color )
{
    uint16_t    *address = ((Dynamic16bitDriverData*)(canvas->driverData))->bitmap;
    uint32_t    pitch    = ((Dynamic16bitDriverData*)(canvas->driverData))->width;
	uint16_t * temp=NULL;
	int32_t rc = 0;
	uint32_t temp_width;
	DBG((CVR_API, MOD_DV3, "Fill2D"));
    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;
    address = address + (y*pitch) + x;
	while(height--)
	{
		temp=(uint16_t *)address;
		temp_width=width;
		while( temp_width--)
			{
			    *temp++=color ;
			}
		address += pitch;
	}
    DBG((CVR_API, MOD_DV3, "Fill2D - status:0x%0X", rc));
    return rc;


    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t WriteScanLine8BPP(  DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            void *data, uint32_t dataLen,
                            uint8_t *translationTable,
                          uint32_t *optionalPalette, int32_t mode)
{
    Dynamic16bitDriverData   *dd = (Dynamic16bitDriverData*)canvas->driverData;

    int32_t rc = ERR_DAVINCI_FAILED;

    uint8_t *d          = (uint8_t*)data;
    uint8_t *ed         = d+dataLen;
    uint16_t    *dest;
    uint32_t    pix;

    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;

    if ( optionalPalette != NULL )
    {
        DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: DynamicARGB::WriteScanLine8BPP cannot yet handle custom palette\n"));
        return ERR_DAVINCI_FAILED;
    }

    dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ];

    if ( translationTable == NULL )
    {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( *d++ );
            pix = ToDriverColor( canvas, pix );
            if ( pix & 0x8000 ) *dest++ = pix;
            else dest++;
        }
        rc = ERR_DAVINCI_OK;
    } else {
        while ( d != ed )
        {
            pix = daVinci2D_DriverHook_getColorFromIndex( translationTable[*d++] );
            pix = ToDriverColor( canvas, pix );
            if ( pix & 0x8000 ) *dest++ = pix;
            else dest++;
        }
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

/* ************************************************************************ */

static
int32_t GetPointer( DavinciCanvas *canvas, uint32_t x, uint32_t y,
                    void **result, DavinciCanvas *target )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    Dynamic16bitDriverData   *dd;

    dd = (Dynamic16bitDriverData*)canvas->driverData;

    dd->cachePtrX = x;
    dd->cachePtrY = y;

     /* Allow multiple pointers if pixelformat is same. */
    if ((dd->readLine != NULL) && (dd->readLine != dd->readCache))
    {
        rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
    } else {
        /* Obtain memory pointer to requested scanline */

        dd->readCache = (void *)&dd->bitmap[ ( y * dd->width ) + x ];

        /* If the pixel encoding is the same as the requested we can set the cache
           as the read buffer, otherwise we need to malloc() a read buffer and
           convert the cache to the required pixel format */

        if ( canvas->driver->pfGetPixelFormat() == target->driver->pfGetPixelFormat() )
        {
            dd->readLine = dd->readCache;
            *result = dd->readLine;
            rc = ERR_DAVINCI_OK;
        } else {
            uint32_t    numpixels   =   dd->width - x;
            uint32_t    size;

            size        =   numpixels * target->driver->pfBytesPerPixel();

            dd->readLine = daVinciHEAP_allocate( size,
                                DAVINCI_HEAP_USER_CANVAS_LINE_CACHE );

            if ( dd->readLine == NULL )
            {
                rc = ERR_DAVINCI_NOMEM;
            } else {
                daVinci2D_DriverHook_pixelEncodingTranslation(  canvas, dd->readCache, numpixels,
                                                                target, dd->readLine );
                *result = dd->readLine;
                rc = ERR_DAVINCI_OK;
            }
        }
        dd->getPointerCount++;
    }

    return rc;
}

/* ************************************************************************ */

static
int32_t WriteBackPointer( DavinciCanvas *canvas )
{
    /* Only the window manager uses writeback so far - therefore we only need
     * implementation for the visible screen driver */
    DBG((CVR_ERR, MOD_DV3, "Davinci Warning: DynamicARGB16 WriteBackPointer not implemented\n"));
    return ERR_DAVINCI_FAILED;
}

/* ************************************************************************ */

static
int32_t ReleasePointer( DavinciCanvas *canvas )
{
    Dynamic16bitDriverData   *dd = (Dynamic16bitDriverData*)canvas->driverData;
    if(dd->getPointerCount == 0)
    {
        return ERR_DAVINCI_OK;  /* Already zero.Prevent rollover */
    }
    dd->getPointerCount--;
    if ((dd!= NULL && dd->readLine != NULL) && dd->getPointerCount == 0)
    {
        if ( dd->readLine != dd->readCache )
        {
            daVinciHEAP_free( dd->readLine );
        }
        dd->readLine = NULL;
    }
    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t WriteImageLine( DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        uint32_t dataLen, void *data, int32_t mode,
                        uint32_t color )
{
    Dynamic16bitDriverData   *dd = (Dynamic16bitDriverData*)canvas->driverData;
    uint16_t *d = (uint16_t*)data;
    uint16_t *dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ];
    uint16_t *ed = d + dataLen;


    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        memmove( dest, d, dataLen * sizeof(uint16_t) );
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while( d!=ed )
        {
            if ( d[0] &0x8000 ) dest[0] = d[0];
            d++;
            dest++;
        }
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        while( dataLen != 0 )
        {
            if ( d[0] & 0x8000 ) *dest = color;
            dest++;
            dataLen--;
            d++;
        }
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        while( dataLen != 0 )
        {
            if ( d[0] &0x8000 ) *dest++ = d[0];
            else             *dest++ = color;
            dataLen--;
            d++;
        }
    } else {
        return ERR_DAVINCI_BADPARAM;
    }
    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t WriteImageLineVertical( DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                uint32_t dataLen, void *data, int32_t mode,
                                uint32_t color )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    Dynamic16bitDriverData   *dd = (Dynamic16bitDriverData*)canvas->driverData;
    uint16_t *d = (uint16_t*)data;
    uint16_t *dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ];

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while( dataLen != 0 )
        {
            *dest = *d++;
            dest+=dd->width;
            dataLen--;
        }
    } else if ( WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while( dataLen != 0 )
        {
            if ( d[0] & 0x8000 ) dest[0] = d[0];
            dataLen--;
            x++;
            d++;
            dest+=dd->width;
        }
    } else {
        return ERR_DAVINCI_UNIMPLEMENTED;
    }
    rc = ERR_DAVINCI_OK;
    return rc;
}

/* ************************************************************************ */

static
int32_t WriteImageLineReverse(  DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                uint32_t dataLen, void *data, int32_t mode,
                                uint32_t color )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    Dynamic16bitDriverData   *dd = (Dynamic16bitDriverData*)canvas->driverData;
    uint16_t *d = (uint16_t*)data;
    uint16_t *dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ];

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while( dataLen != 0 )
        {
            *dest-- = *d++;
            dataLen--;
        }
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while( dataLen != 0 )
        {
            if ( d[0] & 0x8000 ) dest[0] = d[0];
            dataLen--;
            d++;
            dest--;
        }
    } else {
        return ERR_DAVINCI_UNIMPLEMENTED;
    }
    rc = ERR_DAVINCI_OK;
    return rc;
}

/* ************************************************************************ */

static
int32_t WriteImageLineVerticalReverse(  DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        uint32_t dataLen, void *data, int32_t mode,
                                        uint32_t color )
{
    int32_t rc = ERR_DAVINCI_FAILED;
    Dynamic16bitDriverData   *dd = (Dynamic16bitDriverData*)canvas->driverData;
    uint16_t *d = (uint16_t*)data;
    uint16_t *dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ];

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while( dataLen != 0 )
        {
            *dest = *d++;
            dest-=dd->width;
            dataLen--;
        }
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while( dataLen != 0 )
        {
            if ( d[0] & 0x8000 ) dest[0] = d[0];
            dataLen--;
            x++;
            d++;
            dest-=dd->width;
        }
    } else {
        return ERR_DAVINCI_UNIMPLEMENTED;
    }
    rc = ERR_DAVINCI_OK;
    return rc;
}

/* ************************************************************************ */

DavinciDriver davinciDriver_memory_argb_1555 = { (uint8_t*)"DYNAMIC_MEMORY_PIXEL_ARGB_1555",
    DRIVER_MODE_EXCLUSIVE | DRIVER_MODE_WINDOWED,
    DRIVER_TYPE_DYNAMIC,
    NULL,               /* pfConnect */
    NULL,               /* pfDisconnect */
    BytesPerPixel,
    GetPixelFormat,
    NULL,               /* pfScreenFlip */
    NULL,               /* pfRegisterPalette */
    Create,
    Destroy,
    dyn16bitLock,
    dyn16bitUnLock,
    ToDriverColor,
    ToARGBColor,
    Fill2D,
    WriteScanLine8BPP,
    GetPointer,
    ReleasePointer,
    WriteBackPointer,
    WriteImageLine,
    WriteImageLineVertical,
    WriteImageLineReverse,
    WriteImageLineVerticalReverse,
    NULL,           /* pfEnable */
    NULL,           /* pfGetEnableStatus */
    NULL,           /* pfSetMixWeight */
    NULL,           /* pfGetMixWeight */
    NULL,           /* pfSetInputWindow */
    NULL,           /* pfGetInputWindow */
    NULL,           /* pfSetOutputWindow */
    NULL,           /* pfGetOutputWindow */
    NULL,           /* pfGetDimensions */
    NULL,           /* pfSync */
    NULL,           /* pfDecodeIFrame */
    NULL,    		/* pfBlit */
    NULL,		    /* pfAdjustBrightness */
    NULL, 		    /* pfMove */
    Fill2D,		    /* pfShadeRect */ /* no alpha, so, use fill rect */
    NULL,           /* pfWriteImage */
};



