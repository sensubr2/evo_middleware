/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: Null.c,v 1.4 2005/04/12 16:20:59 steve Exp $

*************************************************************************** */

#include <stddef.h>
#include "type.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciheap.h"

static uint8_t zeros[1024];

typedef struct dd
{
	COMMON_DRIVER_DATA_FIELDS
} DriverData;

/* ************************************************************************ */

static
int32_t BytesPerPixel( void )
{
	return 0;
}

static
uint32_t GetPixelFormat( void )
{
	return 0;	/* something nice and illegal */
}

static
int32_t Create( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height )
{
    unsigned int i;
    for ( i = 0; i < sizeof(zeros); i ++ ) zeros[i] = 0;

    canvas->driverData = daVinciHEAP_allocate(sizeof(DriverData), DAVINCI_HEAP_USER_CANVAS_DRIVER);

    if(canvas->driverData == NULL)
        return ERR_DAVINCI_NOMEM;
    canvas->driverData->readCache = NULL;
    canvas->driverData->readLine = NULL;
    canvas->driverData->x = x;
    canvas->driverData->y = y;
    canvas->driverData->width = width;
    canvas->driverData->height = height;
    canvas->driverData->referenceCount = 1;
    canvas->driverData->lockCount = 0;

    return ERR_DAVINCI_OK;
}

static
int32_t Destroy( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}

static
int32_t Lock( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}

static
int32_t UnLock( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}

static
uint32_t ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
	return argb;
}

static
uint32_t ToARGBColor( DavinciCanvas *canvas, uint32_t color )
{
	return color;
}

static
int32_t Fill2D( DavinciCanvas *canvas, int32_t x, int32_t y,
				uint32_t width, uint32_t height, uint32_t color )
{
	return ERR_DAVINCI_OK;
}

static
int32_t WriteScanLine8BPP( 	DavinciCanvas *canvas, uint32_t x, uint32_t y, 
							void *data, uint32_t dataLen, 
							uint8_t *translationTable,
							uint32_t *optionalPalette, int32_t mode)
{
	return ERR_DAVINCI_OK;
}

static
int32_t GetPointer(	DavinciCanvas *canvas, uint32_t x, uint32_t y, 
					void **result, DavinciCanvas *target )
{
	result[0] = (void*)zeros;
	return ERR_DAVINCI_OK;
}

static
int32_t WriteBackPointer( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}

static
int32_t ReleasePointer( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}

static
int32_t WriteImageLine(	DavinciCanvas *canvas, uint32_t x, uint32_t y, 
						uint32_t len, void *data, int32_t copyZeros, 
						uint32_t replaceZeroColor )
{
	return ERR_DAVINCI_OK;
}

static
int32_t WriteImageLineVertical(	DavinciCanvas *canvas, uint32_t x, uint32_t y, 
								uint32_t len, void *data, int32_t copyZeros, 
								uint32_t replaceZeroColor )
{
	return ERR_DAVINCI_OK;
}

static
int32_t WriteImageLineReverse(	DavinciCanvas *canvas, uint32_t x, uint32_t y, 
								uint32_t len, void *data, int32_t copyZeros, 
								uint32_t replaceZeroColor )
{
	return ERR_DAVINCI_OK;
}

static
int32_t WriteImageLineVerticalReverse(	DavinciCanvas *canvas, uint32_t x, uint32_t y, 
										uint32_t len, void *data, int32_t copyZeros, 
										uint32_t replaceZeroColor )
{
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

DavinciDriver davinciDriver_null = { (uint8_t*)"NULL",
		DRIVER_MODE_EXCLUSIVE | DRIVER_MODE_WINDOWED,
		DRIVER_TYPE_UNKNOWN, /* TODO: Need to find out the driver type */
		NULL,			/* pfConnect */
		NULL, 			/* pfDisconnect */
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
		NULL,			/* pfGetMixWeight */
		NULL,			/* pfSetInputWindow */
		NULL,			/* pfGetInputWindow */
		NULL,			/* pfSetOutputWindow */
		NULL,			/* pfGetOutputWindow */
		NULL, 			/* pfGetDimensions */
		NULL,			/* pfSync */
		NULL,			/* pfDecodeIFrame */
		NULL,			/* pfBlit */
		NULL,			/* pfAdjustBrightness */
		NULL, 			/* pfMove */
		NULL,			/* pfShadeRect */
};
