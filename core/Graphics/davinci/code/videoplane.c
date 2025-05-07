/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: videoplane.c,v 1.9 2005/08/22 11:03:04 james Exp $

*************************************************************************** */

#include <stddef.h>
#include "type.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "davinciheap.h"

#include "cdi.h"
#include "cdi_surface.h"
/* ************************************************************************ */

DavinciDriver davinciDriver_videoplane;

static CDISurface video;

/* ************************************************************************ */

static
int32_t GetOutputWindow( int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight )
{
#ifdef VIDEO_DECODER_FROM_DAVINCI
	return CDISurface_generic_getOutputWindow( &video, px, py, pwidth, pheight );
#else
	return ERR_DAVINCI_OK;
#endif
}

/* ************************************************************************ */

static
int32_t SetOutputWindow( int32_t x, int32_t y, int32_t width, int32_t height )
{
#ifdef VIDEO_DECODER_FROM_DAVINCI
	return CDISurface_generic_setOutputWindow( &video, x, y, width, height );
#else
	return ERR_DAVINCI_OK;
#endif
}

/* ************************************************************************ */

static
int32_t GetInputWindow( int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight )
{
#ifdef VIDEO_DECODER_FROM_DAVINCI
	return CDISurface_generic_getInputWindow( &video, px, py, pwidth, pheight );
#else
	return ERR_DAVINCI_OK;
#endif
}

/* ************************************************************************ */

static
int32_t SetInputWindow( int32_t x, int32_t y, int32_t w, int32_t h )
{
#ifdef VIDEO_DECODER_FROM_DAVINCI
	return CDISurface_generic_setInputWindow( &video, x, y, w, h );
#else
	return ERR_DAVINCI_OK;
#endif
}

/* ************************************************************************ */

static
int32_t GetMixWeight( uint8_t *res )
{
#ifdef VIDEO_DECODER_FROM_DAVINCI
	return CDISurface_generic_getMixWeight( &video, res );
#else
	return ERR_DAVINCI_OK;
#endif
}

/* ************************************************************************ */

static
int32_t SetMixWeight( uint8_t mix )
{
#ifdef VIDEO_DECODER_FROM_DAVINCI
	return CDISurface_generic_setMixWeight( &video, mix );
#else
	return ERR_DAVINCI_OK;
#endif
}

/* ************************************************************************ */

static
int32_t GetEnableStatus( BOOLEAN *res )
{
#ifdef VIDEO_DECODER_FROM_DAVINCI
	return CDISurface_generic_getEnableStatus( &video, res );
#else
	return ERR_DAVINCI_OK;
#endif
}

/* ************************************************************************ */

static
int32_t Enable( BOOLEAN status )
{
#ifdef VIDEO_DECODER_FROM_DAVINCI
	return CDISurface_generic_enable( &video, status );
#else
	return ERR_DAVINCI_OK;
#endif
}

/* ************************************************************************ */

static
int32_t UnLock( DavinciCanvas *canvas )
{
	CDISurface_generic_updated( &video );
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t Lock( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t Destroy( DavinciCanvas *canvas )
{
	daVinciHEAP_free( canvas->driverData );
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t Create( 	DavinciCanvas *canvas, 
			    	int32_t x, int32_t y, int32_t w, int32_t h )
{
	int32_t rc = ERR_DAVINCI_SCREENSIZE;

	if ( ( x>=0 && y>=0 ) && ( w >= 0 ) && ( h >= 0 ) &&
		 ( (x+w)<=video.pixWidth ) && ( (y+h)<=video.pixHeight ) )
	{
		canvas->driverData = (DavinciDriverData*)daVinciHEAP_allocate( sizeof(DavinciDriverData), DAVINCI_HEAP_USER_CANVAS_DRIVER );
		
		if ( canvas->driverData == NULL )
		{
			rc = ERR_DAVINCI_NOMEM;
        }
        else
        {
			canvas->driverData->x = x;
			canvas->driverData->y = y;
			canvas->driverData->width = w;
			canvas->driverData->height = h;
			canvas->driverData->implementationData = (void*)&video;
			canvas->driverData->readLine = NULL;
			canvas->driverData->readCache = NULL;
			canvas->driverData->referenceCount = 1;			
                        canvas->driverData->lockCount = 0;
			rc = ERR_DAVINCI_OK;
		}
	}
	return rc;
}

/* ************************************************************************ */

static
uint32_t GetPixelFormat( void )
{
	return video.pixelFormat;
}

/* ************************************************************************ */

static
int32_t BytesPerPixel( void )
{
	return 2;
}

/* ************************************************************************ */

static
int32_t Disconnect( void )
{
	return CDISurface_finalize( &video );
}

/* ************************************************************************ */

static
int32_t Connect( int32_t w, int32_t h )
{
	int32_t rc;

	rc = CDISurface_new( &video, w, h, 1 );
	if ( ( rc == ERR_DAVINCI_OK ) || ( rc == ERR_DAVINCI_NOACCESS ) )
	{
		CDISurface_generic_setInputWindow( &video, 0, 0, w, h );
		CDISurface_generic_setOutputWindow( &video, 0, 0, w, h );
		CDISurface_generic_setMixWeight( &video, video.globalAlphaMax );
		davinciDriver_videoplane.pfRegisterPalette				=	CDISurface_proc_RegisterPalette( &video );
		davinciDriver_videoplane.pfToDriverColor 				=	CDISurface_proc_ToDriverColor( &video );
		davinciDriver_videoplane.pfToARGBColor	 				=	CDISurface_proc_FromDriverColor( &video );
	}

	if ( rc == ERR_DAVINCI_OK )
	{
		davinciDriver_videoplane.pfFill2D		 				= 	CDISurface_proc_Fill2D( &video );
		davinciDriver_videoplane.pfWriteScanLine8BPP			=	CDISurface_proc_Write8BPPScanline( &video );
        davinciDriver_videoplane.pfAdjustBrightness             =   CDISurface_proc_AdjustBrightness( &video );
		davinciDriver_videoplane.pfGetPointer					=	CDISurface_proc_GetPointer( &video );
		davinciDriver_videoplane.pfReleasePointer				=	CDISurface_proc_ReleasePointer( &video );
		davinciDriver_videoplane.pfWriteBackPointer				=	CDISurface_proc_WriteBackPointer( &video );
		davinciDriver_videoplane.pfWriteImageLine				=	CDISurface_proc_WriteImageLine( &video );
		davinciDriver_videoplane.pfWriteImageLineVertical		=	CDISurface_proc_WriteImageLineVert( &video );
		davinciDriver_videoplane.pfWriteImageLineReverse		=	CDISurface_proc_WriteImageLineReverse( &video );
		davinciDriver_videoplane.pfWriteImageLineVerticalReverse=	CDISurface_proc_WriteImageLineVertReverse( &video );
	}
	
	if ( rc == ERR_DAVINCI_NOACCESS ) rc = ERR_DAVINCI_OK;	/* not an error */

	return rc;

}

/* ************************************************************************ */

DavinciDriver davinciDriver_videoplane = { (uint8_t*)"VIDEO_PLANE",
		DRIVER_MODE_EXCLUSIVE | DRIVER_MODE_WINDOWED,
		DRIVER_MEMORY_TYPE_VIDEO,
		Connect,
		Disconnect,
		BytesPerPixel,
		GetPixelFormat,
		NULL,			/* pfScreenFlip */
		NULL,			/* pfRegisterPalette */
		Create,
		Destroy,
		Lock,
		UnLock,
		NULL,							/* ToDriverColor -- filled on connect() */
	 	NULL,							/* FromDriverColor -- filled on connect() */
		NULL,							/* Fill2D -- filled on connect() */
		NULL,							/* WriteScanLine8BPP -- filled on connect() */
		NULL,							/* GetPointer -- filled on connect() */
		NULL,							/* ReleasePointer -- filled on connect() */
		NULL,							/* WriteBackPointer -- filled on connect() */
		NULL,							/* WriteImageLine -- filled on connect() */
		NULL,							/* WriteImageLineVertical -- filled on connect() */
		NULL,							/* WriteImageLineReverse -- filled on connect() */
		NULL,							/* WriteImageLineVerticalReverse -- filled on connect() */
		Enable,
		GetEnableStatus,
		SetMixWeight,
		GetMixWeight,
		SetInputWindow,
		GetInputWindow,
		SetOutputWindow,
		GetOutputWindow,
		GetDimensions,
		NULL,			/* pfSync */
		NULL,		  /* pfDecodeIFrame */
	    NULL,		  /* pfBlit */
		NULL,		  /* pfAdjustBrightness */
		NULL, 		  /* pfMove */
		NULL,		  /* pfShadeRect */
};

