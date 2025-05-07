/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: stillplane.c,v 1.12 2005/08/22 11:03:04 james Exp $

*************************************************************************** */

#include <stddef.h>
#include "type.h"

#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include <davinciconfig.h>

#include "davincidebug.h"
#include "cdi.h"
#include "dal_surface.h"
#include "davincidriver_proc.h"
#include "ucos.h"
#include "stillplane.h" /* asynchronuous iframe decoding */

#ifdef GRAPHICS_IFRAME_CACHE_USED
#include "iframecachemgr.h"
#include "cdi_iframecache.h"
#endif
/* ************************************************************************ */

DavinciDriver davinciDriver_stillplane;

static CDISurface still;
int32_t StillSurface_enable( CDISurface *THIS, BOOLEAN flag );
extern STATUS GFXSendMessage(ULONG msg_event, void *payload, USHORT payload_size, OS_EVENT *queue);
extern OS_EVENT *OSD_EV_QUEUE;
extern OS_EVENT *GFX_EV_QUEUE;
/* ************************************************************************ */
/***************************************************************************
 *
 *  Function Name : DecodeIFrame
 *
 *  Description   : Routine to decode Iframe.
 ***************************************************************************/

int32_t DecodeIFrame(DavinciCanvas *canvas, int32_t x, int32_t y, void *data, uint32_t len, uint32_t resourceID)
{ 
    int32_t status = ERR_DAVINCI_FAILED;
    IframeDecodePayload payload = {0, 0, NULL, 0};
    
    payload.x = x;
    payload.y = y;
    payload.data = data;
    payload.length = len;
#ifdef GRAPHICS_IFRAME_CACHE_USED
    payload.resourceID = resourceID;
#endif

#ifdef REFRESHTASK_ASYN_IFRAME_DECODE    
    status = OSQPostPayload(OSD_EV_QUEUE, IFRAME_DECODE_EVENT, &payload, sizeof(payload));    /* Posting message to Refresh task */
#else
    status = GFXSendMessage(IFRAME_DECODE_EVENT, &payload, sizeof(payload), GFX_EV_QUEUE);   /* Posting message to Gfx - Task   */  
#endif  
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3, "DecodeIFrame:Message posting failed. Status = %d",status));
    }
    
    return status;
}

/******************************************************************************
 *
 *  Function Name : decodeIFrameFromTask
 *
 *  Description   : This routine is called from GFXtask or refreshTask  for asynchronous iframe 
 *                  decoding when IFRAME_DECODE_EVENT is received
 ******************************************************************************/
void decodeIFrameFromTask(IframeDecodePayload *iframe)
{
#ifdef GRAPHICS_IFRAME_CACHE_USED
    iframecache_decode(NULL, iframe->x, iframe->y, iframe->data, iframe->length, iframe->resourceID);
#else 
    stillplane_decodeIFrame(NULL, iframe->x, iframe->y, iframe->data, iframe->length); 
#endif
}

/* ************************************************************************ */

static
int32_t GetDimensions( int32_t *pwidth, int32_t *pheight )
{
	return CDISurface_generic_getDimensions( &still, pwidth, pheight );
}

/* ************************************************************************ */

static
int32_t GetOutputWindow( int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight )
{
	return CDISurface_generic_getOutputWindow( &still, px, py, pwidth, pheight );
}

/* ************************************************************************ */

static
int32_t SetOutputWindow( int32_t x, int32_t y, int32_t width, int32_t height )
{
	return CDISurface_generic_setOutputWindow( &still, x, y, width, height );
}

/* ************************************************************************ */

static
int32_t GetInputWindow( int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight )
{
	return CDISurface_generic_getInputWindow( &still, px, py, pwidth, pheight );
}

/* ************************************************************************ */

static
int32_t SetInputWindow( int32_t x, int32_t y, int32_t w, int32_t h )
{
	return CDISurface_generic_setInputWindow( &still, x, y, w, h );
}

/* ************************************************************************ */

static
int32_t GetMixWeight( uint8_t *res )
{
	return CDISurface_generic_getMixWeight( &still, res );
}

/* ************************************************************************ */

static
int32_t SetMixWeight( uint8_t mix )
{
	return CDISurface_generic_setMixWeight( &still, mix );
}

/* ************************************************************************ */

static
int32_t GetEnableStatus( BOOLEAN *res )
{
	return CDISurface_generic_getEnableStatus( &still, res );
}

/* ************************************************************************ */

static
int32_t Enable( BOOLEAN status )
{	
	return CDISurface_generic_enable( &still, status );
}

/* ************************************************************************ */

static
int32_t UnLock( DavinciCanvas *canvas )
{
	CDISurface_generic_updated( &still );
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
int32_t stillCreate( 	DavinciCanvas *canvas, 
				    	int32_t x, int32_t y, int32_t w, int32_t h )
{
	int32_t rc = ERR_DAVINCI_SCREENSIZE;

	if ( ( x>=0 && y>=0 ) && ( w >= 0 ) && ( h >= 0 ) &&
		 ( (x+w)<=still.pixWidth ) && ( (y+h)<=still.pixHeight ) )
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
			canvas->driverData->implementationData = (void*)&still;
			canvas->driverData->readLine = NULL;
			canvas->driverData->readCache = NULL;
			canvas->driverData->referenceCount= 1;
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
	return still.pixelFormat;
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
	return CDISurface_finalize( &still );
}

/* ************************************************************************ */

static
int32_t stillConnect( int32_t w, int32_t h )
{	
	int32_t rc = CDISurface_new( &still, w, h, STILL_INDEX );
	if ( ( rc == ERR_DAVINCI_OK ) || ( rc == ERR_DAVINCI_NOACCESS ) )
	{
		CDISurface_generic_setInputWindow( &still, 0, 0, w, h );
		CDISurface_generic_setOutputWindow( &still, 0, 0, w, h );
		CDISurface_generic_setMixWeight( &still, still.globalAlphaMax );
		/*davinciDriver_stillplane.pfRegisterPalette				=	CDISurface_proc_RegisterPalette( &still );*/
		davinciDriver_stillplane.pfRegisterPalette				=	NULL;
		davinciDriver_stillplane.pfToDriverColor 				=	CDISurface_proc_ToDriverColor( &still );
		davinciDriver_stillplane.pfToARGBColor	 				=	CDISurface_proc_FromDriverColor( &still );
	}
	if ( rc == ERR_DAVINCI_OK )
	{
		davinciDriver_stillplane.pfFill2D		 				= 	CDISurface_proc_Fill2D( &still );
		davinciDriver_stillplane.pfWriteScanLine8BPP			=	CDISurface_proc_Write8BPPScanline( &still );
        davinciDriver_stillplane.pfAdjustBrightness             =   CDISurface_proc_AdjustBrightness( &still );
		davinciDriver_stillplane.pfGetPointer					=	CDISurface_proc_GetPointer( &still );
		davinciDriver_stillplane.pfReleasePointer				=	CDISurface_proc_ReleasePointer( &still );
		davinciDriver_stillplane.pfWriteBackPointer				=	CDISurface_proc_WriteBackPointer( &still );
		davinciDriver_stillplane.pfWriteImageLine				=	CDISurface_proc_WriteImageLine( &still );
		davinciDriver_stillplane.pfWriteImageLineVertical		=	CDISurface_proc_WriteImageLineVert( &still );
		davinciDriver_stillplane.pfWriteImageLineReverse		=	CDISurface_proc_WriteImageLineReverse( &still );
		davinciDriver_stillplane.pfWriteImageLineVerticalReverse=	CDISurface_proc_WriteImageLineVertReverse( &still );
	}

	if ( rc == ERR_DAVINCI_NOACCESS ) rc = ERR_DAVINCI_OK;	/* not an error */
	return rc;
}

/* ************************************************************************ */

DavinciDriver davinciDriver_stillplane = { (uint8_t*)"STILL_PLANE",
		DRIVER_MODE_EXCLUSIVE | DRIVER_MODE_WINDOWED,
		DRIVER_MEMORY_TYPE_STILL,	
		stillConnect,
		Disconnect,
		BytesPerPixel,
		GetPixelFormat,
		NULL,			/* pfScreenFlip */
		NULL,			/* pfRegisterPalette */
		stillCreate,
		Destroy,
		Lock,
		UnLock,
		NULL,							/* ToDriverColor -- filled on connect() */
	 	NULL,							/* FromDriverColor -- filled on connect() */
		NULL,							/* Fill2D -- filled on connect() */
		NULL,							/* WriteScanLine8BPP -- filled on connect() */
		NULL,							/* GetPointer -- filled on connect() */
		NULL,							/* ReleasePointer -- filled on connect() */
		NULL,							/* WriteBackPointer */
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
		DecodeIFrame, /* pfDecodeIFrame */ 
	    NULL,		  /* pfBlit */
		NULL,		  /* pfAdjustBrightness */
		NULL, 		  /* pfMove */
		NULL,		  /* pfShadeRect */
};

