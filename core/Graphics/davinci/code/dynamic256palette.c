/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: Dynamic256PALETTE.c,v 1.7 2005/06/03 17:27:25 steve Exp $

*************************************************************************** */

#include <stddef.h>
#include <string.h>
#include "type.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "softwarerender.h"
#include "davinciheap.h"
#include "davinciglob.h"

#if defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) && defined (HDI_IMPLEMENTATION)
extern hdi_blit_ex(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
         DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitmode);
extern int32_t hdi_Fill2DEx(DavinciCanvas *canvas, int32_t x, int32_t y,
                   uint32_t w, uint32_t h, uint32_t color);
#endif
#if defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) && defined (HDI_IMPLEMENTATION)
#define PALETTE_DYNAMIC_BLIT hdi_blit_ex
#define PALETTE_DYNAMIC_FILL2D   hdi_Fill2DEx
#else
#define PALETTE_DYNAMIC_FILL2D   Fill2D
#define PALETTE_DYNAMIC_BLIT     NULL
#endif

/* ************************************************************************ */

typedef struct tagDynamic256PALETTEDriverData
{
	COMMON_DRIVER_DATA_FIELDS
	uint8_t						*bitmap;
    DAVINCI_MEM_HANDLE bmhandle;
} Dynamic256PALETTEDriverData;

/* ************************************************************************ */

static
int32_t BytesPerPixel( void )
{
	return 1;
}

/* ************************************************************************ */

static
uint32_t GetPixelFormat( void )
{
	return DAVINCI_PIXEL_FORMAT_CLUT8;
}

/* ************************************************************************ */

static
int32_t Create(	DavinciCanvas *canvas,
				int32_t x, int32_t y, int32_t width, int32_t height )
{
    int32_t rc = ERR_DAVINCI_SCREENSIZE;
    Dynamic256PALETTEDriverData	*dd;

    if ( ( x >= 0 && y >= 0 ) && ( width >= 0 ) && ( height >= 0 ) )
    {
        dd = (Dynamic256PALETTEDriverData*)daVinciHEAP_allocate( sizeof(Dynamic256PALETTEDriverData),
        														 DAVINCI_HEAP_USER_CANVAS_DRIVER );
        canvas->driverData = (DavinciDriverData*)dd;

        if ( dd == NULL )
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {
            dd->bmhandle = daVinciHEAP_allocateMoveableBlock(height*width, DAVINCI_HEAP_USER_CANVAS_BITMAP);
           
            if (dd->bmhandle == NULL)
            {
                daVinciHEAP_free( dd );
                rc = ERR_DAVINCI_NOMEM;
            } else {
                dd->readCache = NULL;
                dd->readLine = NULL;
                dd->bitmap = NULL;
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
    Dynamic256PALETTEDriverData	*dd;
    dd = (Dynamic256PALETTEDriverData*)(canvas->driverData);

    daVinciHEAP_releaseMoveableBlock(dd->bmhandle);
    if ( dd->readLine != NULL ) daVinciHEAP_free( dd->readLine );
    daVinciHEAP_free( dd );
    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t Lock( DavinciCanvas *canvas )
{
    Dynamic256PALETTEDriverData *dd = (Dynamic256PALETTEDriverData *)canvas->driverData;

    return acquireCMMBitmapBuffer(dd->bmhandle, &dd->lockCount, (void **)&dd->bitmap);
}

/* ************************************************************************ */

static
int32_t UnLock( DavinciCanvas *canvas )
{
    Dynamic256PALETTEDriverData *dd = (Dynamic256PALETTEDriverData *)canvas->driverData;

    return releaseCMMBitmapBuffer(dd->bmhandle, &dd->lockCount, (void **)&dd->bitmap);
}

/* ************************************************************************ */

static
uint32_t ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
	return daVinci2D_DriverHook_getGlobalPaletteIndexForColor( argb );
}

static
uint32_t ToARGBColor( DavinciCanvas *canvas, uint32_t color )
{
	return daVinci2D_DriverHook_getColorFromIndex( color );
}

/* ************************************************************************ */

static
int32_t Fill2D( DavinciCanvas *canvas, int32_t x, int32_t y,
				uint32_t width, uint32_t height, uint32_t color )
{
	Dynamic256PALETTEDriverData	*dd;
	uint8_t *address;

	dd = (Dynamic256PALETTEDriverData*)(canvas->driverData);

	x = x + canvas->driverData->x;
	y = y + canvas->driverData->y;

	address = (uint8_t*)&dd->bitmap[ ( y * dd->width ) + x ];

    daVinci2D_clut8_fill(address, dd->width, width, height, color);

	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t WriteScanLine8BPP( 	DavinciCanvas *canvas, uint32_t x, uint32_t y,
							void *data, uint32_t dataLen,
							uint8_t *translationTable,
						    uint32_t *optionalPalette, int32_t mode)
{
	Dynamic256PALETTEDriverData	*dd =
        (Dynamic256PALETTEDriverData*)canvas->driverData;
    uint8_t *dest;
	int32_t rc;

	x += canvas->driverData->x;
	y += canvas->driverData->y;
    dest = &dd->bitmap[y * dd->width + x];

    rc = daVinci2D_clut8_writeline8bpp(dest, dataLen, data, translationTable,
                                       optionalPalette, mode);

	return rc;
}

/* ************************************************************************ */

static
int32_t GetPointer(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
					void **result, DavinciCanvas *target )
{
	int32_t rc = ERR_DAVINCI_FAILED;
	Dynamic256PALETTEDriverData	*dd;

	dd = (Dynamic256PALETTEDriverData*)canvas->driverData;

	if ((dd->readLine != NULL) && (dd->readLine != dd->readCache))
	{
		rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
	} else {
		/* Obtain memory pointer to requested scanline */

		dd->readCache = (void *)&dd->bitmap[ ( y * dd->width ) + x ];

		/* If the pixel encoding is the same as the requested we can set
		   the cache as the read buffer, otherwise we need to malloc() a
		   read buffer and convert the cache to the required pixel format
		*/

		if ( canvas->driver->pfGetPixelFormat() == target->driver->pfGetPixelFormat() )
		{
			dd->readLine = dd->readCache;
			*result = dd->readLine;
			rc = ERR_DAVINCI_OK;
		} else {

			uint32_t	numpixels	=	dd->width - x;
			uint32_t	size;

			size		=	numpixels * target->driver->pfBytesPerPixel();
			dd->readLine = daVinciHEAP_allocate( size,
										DAVINCI_HEAP_USER_CANVAS_LINE_CACHE );

			if ( dd->readLine == NULL )
			{
				rc = ERR_DAVINCI_NOMEM;
			} else {
				daVinci2D_DriverHook_pixelEncodingTranslation( 	canvas, dd->readCache, numpixels,
																target, dd->readLine );
				*result = dd->readLine;
				rc = ERR_DAVINCI_OK;
			}
		}
        dd->getPointerCount++;
	}

	if ( rc == ERR_DAVINCI_OK )
	{
		dd->cachePtrX = x;
		dd->cachePtrY = y;
	}

	return rc;

}

/* ************************************************************************ */

static
int32_t WriteBackPointer( DavinciCanvas *canvas )
{
	/* Only the window manager uses writeback so far - therefore we only need
	 * implementation for the visible screen driver */
	DBG((CVR_ERR, MOD_DV3, "Davinci Warning: Dynamic256 WriteBackPointer not implemented\n"));
	return ERR_DAVINCI_FAILED;
}

/* ************************************************************************ */

static
int32_t ReleasePointer( DavinciCanvas *canvas )
{
	Dynamic256PALETTEDriverData	*dd;

	dd = (Dynamic256PALETTEDriverData*)canvas->driverData;
	if(dd->getPointerCount == 0)
	{
	    return ERR_DAVINCI_OK;  /* Already zero.Prevent rollover */
	}
	dd->getPointerCount--;
	if (dd->readLine != NULL && dd->getPointerCount == 0)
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
int32_t WriteImageLine(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
						uint32_t dataLen, void *data, int32_t mode,
						uint32_t color )
{
	Dynamic256PALETTEDriverData	*dd = (Dynamic256PALETTEDriverData*)canvas->driverData;
	uint8_t *dest = (uint8_t*)&dd->bitmap[ ( y * dd->width ) + x ];

    return daVinci2D_clut8_writeline(dest, dataLen, data, mode, color, 1);
}

/* ************************************************************************ */

static
int32_t WriteImageLineVertical(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
								uint32_t dataLen, void *data, int32_t mode,
								uint32_t color )
{
	int32_t rc = ERR_DAVINCI_FAILED;
	Dynamic256PALETTEDriverData	*dd = (Dynamic256PALETTEDriverData*)canvas->driverData;
	uint8_t *d = (uint8_t*)data;
	uint8_t *dest = (uint8_t*)&dd->bitmap[ ( y * dd->width ) + x ];

	if ( mode == WRITEIMAGELINEMODE_COPY )
	{
		while( dataLen != 0 )
		{
			*dest = *d++;
			dest+=dd->width;
			dataLen--;
		}
	} else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
	{
		while( dataLen != 0 )
		{
			if ( d[0] != 0 ) dest[0] = d[0];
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
int32_t WriteImageLineReverse(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
								uint32_t dataLen, void *data, int32_t mode,
								uint32_t color )
{
	int32_t rc = ERR_DAVINCI_FAILED;
	Dynamic256PALETTEDriverData	*dd = (Dynamic256PALETTEDriverData*)canvas->driverData;
	uint8_t *d = (uint8_t*)data;
	uint8_t *dest = (uint8_t*)&dd->bitmap[ ( y * dd->width ) + x ];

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
			if ( d[0] != 0 ) dest[0] = d[0];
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
int32_t WriteImageLineVerticalReverse(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
										uint32_t dataLen, void *data, int32_t mode,
										uint32_t color )
{
	int32_t rc = ERR_DAVINCI_FAILED;
	Dynamic256PALETTEDriverData	*dd = (Dynamic256PALETTEDriverData*)canvas->driverData;
	uint8_t *d = (uint8_t*)data;
	uint8_t *dest = (uint8_t*)&dd->bitmap[ ( y * dd->width ) + x ];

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
			if ( d[0] != 0 ) dest[0] = d[0];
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

DavinciDriver davinciDriver_memory_palette_8 = {
        (uint8_t*)"DYNAMIC_MEMORY_PIXEL_256_PALETTE",
		DRIVER_MODE_EXCLUSIVE | DRIVER_MODE_WINDOWED,
		DRIVER_TYPE_DYNAMIC,
		NULL,			/* pfConnect */
		NULL,			/* pfDisconnect */
		BytesPerPixel,
		GetPixelFormat,
		NULL,			/* pfScreenFlip */
		NULL,			/* pfRegisterPalette */
		Create,
		Destroy,
		Lock,
		UnLock,
		ToDriverColor,
		ToARGBColor,
		PALETTE_DYNAMIC_FILL2D,
		WriteScanLine8BPP,
		GetPointer,
		ReleasePointer,
		WriteBackPointer,
		WriteImageLine,
		WriteImageLineVertical,
		WriteImageLineReverse,
		WriteImageLineVerticalReverse,
		NULL,			/* pfEnable */
	 	NULL,			/* pfGetEnableStatus */
		NULL,			/* pfSetMixWeight */
		NULL,			/* GetMixWeight */
		NULL,			/* SetInputWindow */
		NULL,			/* GetInputWindow */
		NULL,			/* SetOutputWindow */
		NULL,			/* GetOutputWindow */
		NULL,			/* pfGetDimensions */
		NULL,			/* pfSync */
        NULL,			/* pfDecodeIFrame */
   	    PALETTE_DYNAMIC_BLIT,		    /* pfBlit */
		NULL,		    /* pfAdjustBrightness */
		NULL, 		    /* pfMove */
		Fill2D,		    /* pfShadeRect - so use Fill */
        NULL,           /* pfWriteImage */
};


