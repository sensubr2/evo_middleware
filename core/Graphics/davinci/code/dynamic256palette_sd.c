/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: Dynamic256PALETTE_SD.c,v 1.7 2005/06/03 17:27:25 steve Exp $

*************************************************************************** */

#include <stddef.h>
#include <string.h>
#include "type.h"

#include "davinci2d.h"
#include "davinciheap.h"
#include "davinciapi.h"
#include "davinciconfig.h"


/* ************************************************************************ */

typedef struct tagDynamicriverData
{
	COMMON_DRIVER_DATA_FIELDS
	uint8_t						**bitmap;
} DynamicDriverData;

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
    DynamicDriverData   *dd;

    if ( ( x >= 0 && y >= 0 ) && ( width >= 0 ) && ( height >= 0 ) )
    {
        dd = (DynamicDriverData*)daVinciHEAP_allocate( sizeof(DynamicDriverData),
                                                                 DAVINCI_HEAP_USER_CANVAS_DRIVER );
        canvas->driverData = (DavinciDriverData*)dd;

        if ( dd == NULL )
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {
            dd->bitmap = (uint8_t**)daVinciHEAP_allocate(   height*sizeof(uint8_t*),
                                                            DAVINCI_HEAP_USER_CANVAS_BITMAP );
            if ( dd->bitmap == NULL )
            {
                daVinciHEAP_free( dd );
                rc = ERR_DAVINCI_NOMEM;
            } else {
                dd->readCache = NULL;
                dd->readLine = NULL;
                dd->getPointerCount = 0;
                canvas->driverData->x       =   x;
                canvas->driverData->y       =   y;
                canvas->driverData->width   =   width;
                canvas->driverData->height  =   height;
                canvas->driverData->referenceCount = 1;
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
	DynamicDriverData	*dd;
	dd = (DynamicDriverData*)(canvas->driverData);

	if ( dd->bitmap   != NULL ) daVinciHEAP_free( dd->bitmap );
	if ( dd->readLine != NULL ) daVinciHEAP_free( dd->readLine );
	daVinciHEAP_free( dd );
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t Lock( DavinciCanvas *canvas )
{
    /* TODO - BRB - Need to add daVinciGLOB_dynMutexLock(0), on api's actual implementation */
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t UnLock( DavinciCanvas *canvas )
{
    /* TODO - BRB - Need to add daVinciGLOB_dynMutexUnLock(), on api's actual implementation */
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
uint32_t ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
	return daVinci2D_DriverHook_getGlobalPaletteIndexForColor( argb );
}

/* ************************************************************************ */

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
	return ERR_DAVINCI_UNIMPLEMENTED;
}

/* ************************************************************************ */

static
int32_t WriteScanLine8BPP( 	DavinciCanvas *canvas, uint32_t x, uint32_t y,
							void *data, uint32_t dataLen,
							uint8_t *translationTable,
						  uint32_t *optionalPalette, int32_t mode)
{
	if ( ( translationTable != NULL ) || ( optionalPalette != NULL ) ) return ERR_DAVINCI_UNIMPLEMENTED;
	if ( x != 0 ) return ERR_DAVINCI_UNIMPLEMENTED;
	((DynamicDriverData*)canvas->driverData)->bitmap[y] = (uint8_t*)data;
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t GetPointer(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
					void **result, DavinciCanvas *target )
{
	int32_t rc = ERR_DAVINCI_FAILED;
	DynamicDriverData	*dd;

	dd = (DynamicDriverData*)canvas->driverData;

	if (dd->readLine != NULL && dd->readLine != dd->readCache)
	{
		rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
	} else {
		/* Obtain memory pointer to requested scanline */

		dd->readCache = (void *)((dd->bitmap[ y ]) + x);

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
	DBG((CVR_ERR, MOD_DV3, "Davinci Warning: Dynamic256_SD WriteBackPointer not implemented\n"));
	return ERR_DAVINCI_FAILED;
}

/* ************************************************************************ */

static
int32_t ReleasePointer( DavinciCanvas *canvas )
{
	DynamicDriverData	*dd;

	dd = (DynamicDriverData*)canvas->driverData;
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
	return ERR_DAVINCI_UNIMPLEMENTED;
}

/* ************************************************************************ */

static
int32_t WriteImageLineVertical(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
								uint32_t dataLen, void *data, int32_t mode,
								uint32_t color )
{
	return ERR_DAVINCI_UNIMPLEMENTED;
}

/* ************************************************************************ */

static
int32_t WriteImageLineReverse(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
								uint32_t dataLen, void *data, int32_t mode,
								uint32_t color )
{
	return ERR_DAVINCI_UNIMPLEMENTED;
}

/* ************************************************************************ */

static
int32_t WriteImageLineVerticalReverse(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
										uint32_t dataLen, void *data, int32_t mode,
										uint32_t color )
{
	return ERR_DAVINCI_UNIMPLEMENTED;
}

/* ************************************************************************ */

DavinciDriver davinciDriver_memory_palette_8_sd = { (uint8_t*)"DYNAMIC_MEMORY_PIXEL_256_PALETTE_STATIC_DATA",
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
		Fill2D,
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
	    NULL,		    /* pfBlit */
		NULL,		    /* pfAdjustBrightness */
		NULL, 		    /* pfMove */
		Fill2D,		    /* pfShadeRect - no alpha - so use fill */
        NULL,           /* pfWriteImage */
};

/* ************************************************************************ */



