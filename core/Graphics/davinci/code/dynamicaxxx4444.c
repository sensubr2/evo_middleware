/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: DynamicARGB16.c,v 1.1 2005/06/10 14:14:52 steve Exp $

*************************************************************************** */

#include <stddef.h>
#include <string.h>	/* for memmove */
#include "type.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "softwarerender.h"
#include "davinciheap.h"
#include "davinciglob.h"
#include "dynamic16bitcommon.h"
#include "dynamic4444common.h"
#include "hdi.h"

#if defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) && defined (HDI_IMPLEMENTATION)
#define AXXX16_DYNAMIC_BLIT hdi_blit_ex
#define AXXX16_DYNAMIC_FILL2D hdi_Fill2DEx   
#else
#define AXXX16_DYNAMIC_BLIT Blit16
#define AXXX16_DYNAMIC_FILL2D swFill2D4444
#endif

/************************************************************************** */
static int32_t Blit16(DavinciCanvas *dcanvas, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
     DavinciCanvas *scanvas, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitMode);
/* ************************************************************************ */

static
uint32_t argb4444GetPixelFormat( void )
{
	return DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED;
}
/* ************************************************************************ */

static
uint32_t abgr4444GetPixelFormat( void )
{
	return DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED;
}

/* ************************************************************************ */
 /* Here we are taking most significant 4 bits from 8 bit alpha and assigning to variable a.
 Since in ARGB4444 format alpha has 4 bits */
static
uint32_t convertARGB32ToARGB4444( DavinciCanvas *canvas, uint32_t argb )
{
	uint16_t a = ( (argb >> 28 ) & MAX_ARGB4444_COMPONENT );
	uint16_t r = ( (argb >> 20 ) & MAX_ARGB4444_COMPONENT );
	uint16_t g = ( (argb >> 12 ) & MAX_ARGB4444_COMPONENT );
	uint16_t b = ( (argb >>  4 ) & MAX_ARGB4444_COMPONENT );
	argb = ( a << 12 ) | ( r << 8 ) | ( g << 4 ) | b;
	return argb;
}

/* ************************************************************************ */

static
uint32_t convertARGB4444ToARGB32( DavinciCanvas *canvas, uint32_t color )
{
	static uint32_t scale_4bit_to_8bit[] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF };
	uint32_t a = ( color >> 12 ) & MAX_ARGB4444_COMPONENT;
	uint32_t r = ( color >>  8 ) & MAX_ARGB4444_COMPONENT;
	uint32_t g = ( color >>  4 ) & MAX_ARGB4444_COMPONENT;
	uint32_t b = ( color       ) & MAX_ARGB4444_COMPONENT;

	a = scale_4bit_to_8bit[ a ];
	r = scale_4bit_to_8bit[ r ];
	g = scale_4bit_to_8bit[ g ];
	b = scale_4bit_to_8bit[ b ];

	return ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;
}
/* ************************************************************************ */
 /* Here we are taking most significant 4 bits from 8 bit alpha and assigning to variable a.
 Since in ABGR4444 format alpha has 4 bits */
static
uint32_t convertARGB32ToABGR4444( DavinciCanvas *canvas, uint32_t argb )
{
	uint16_t a = ( (argb >> 28 ) & 15 );
	uint16_t r = ( (argb >> 20 ) & 15 );
	uint16_t g = ( (argb >> 12 ) & 15 );
	uint16_t b = ( (argb >>  4 ) & 15 );
	argb = ( a << 12 ) | ( b << 8 ) | ( g << 4 ) | r;
	return argb;
}

/* ************************************************************************ */

static
uint32_t convertABGR4444ToARGB32( DavinciCanvas *canvas, uint32_t color )
{
	static uint32_t scale_4bit_to_8bit[] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF };
	uint32_t a = ( color >> 12 ) & 15;
	uint32_t b = ( color >>  8 ) & 15;
	uint32_t g = ( color >>  4 ) & 15;
	uint32_t r = ( color       ) & 15;

	a = scale_4bit_to_8bit[ a ];
	r = scale_4bit_to_8bit[ r ];
	g = scale_4bit_to_8bit[ g ];
	b = scale_4bit_to_8bit[ b ];

	return ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;
}

/* ************************************************************************ */

static
int32_t WriteScanLine8BPP( 	DavinciCanvas *canvas, uint32_t x, uint32_t y,
							void *data, uint32_t dataLen,
							uint8_t *translationTable,
						  uint32_t *optionalPalette, int32_t mode)
{
	Dynamic16bitDriverData	*dd = (Dynamic16bitDriverData*)canvas->driverData;

	int32_t rc = ERR_DAVINCI_FAILED;

	uint8_t	*d			= (uint8_t*)data;
	uint8_t	*ed			= d+dataLen;
	uint16_t	*dest;
	uint32_t	pix;

	x = x + canvas->driverData->x;
	y = y + canvas->driverData->y;

	if ( optionalPalette != NULL )
	{
		DBG((CVR_FTL, MOD_DV3, "CRASH&BURN: DynamicARGB::WriteScanLine8BPP cannot yet handle custom palette\n"));
        for(;;);
    }

	dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ];

	if ( translationTable == NULL )
	{
		while ( d != ed )
		{
			pix = daVinci2D_DriverHook_getColorFromIndex( *d++ );
			pix = canvas->driver->pfToDriverColor( canvas, pix );
			if ( pix & 0xF000 ) *dest++ = pix;
			else dest++;
		}
		rc = ERR_DAVINCI_OK;
	} else {
		while ( d != ed )
		{
			pix = daVinci2D_DriverHook_getColorFromIndex( translationTable[*d++] );
			pix = canvas->driver->pfToDriverColor( canvas, pix );
			if ( pix & 0xF000 ) *dest++ = pix;
			else dest++;
		}
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

/* ************************************************************************ */

static
int32_t WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                       uint32_t dataLen, void *data, int32_t mode,
                       uint32_t color )
{
    Dynamic16bitDriverData *dd ;
    uint16_t *dest = NULL ;

    if ( canvas->driverData == NULL )
    {
        return ERR_DAVINCI_BADPARAM;
    } 
    else 
    {
        if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {

            dd = (Dynamic16bitDriverData*)canvas->driverData;
            x = x + canvas->driverData->x;
            y = y + canvas->driverData->y;
            dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ];  
            return swRenderAxxx4444Writeline(dest, dataLen, data, mode, color, 1);

        }
        else
        {
            return ERR_DAVINCI_BADPARAM;
        }


    }
}

/* ************************************************************************ */

static
int32_t WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                               uint32_t dataLen, void *data, int32_t mode,
                               uint32_t color )
{
	Dynamic16bitDriverData	*dd ;
    uint16_t *dest = NULL;
    if ( canvas->driverData == NULL )
    {
       return ERR_DAVINCI_BADPARAM;
    } 
    else 
    {
        if ( canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
           
            dd = (Dynamic16bitDriverData*)canvas->driverData;
            x = x + canvas->driverData->x;
            y = y + canvas->driverData->y;
            dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ]; 
            return swRenderAxxx4444Writeline(dest, dataLen, data, mode, color,
                                                      dd->width);
           
        }
        else
        {
            return ERR_DAVINCI_BADPARAM;
        }
        
        
    }
}

/* ************************************************************************ */

static
int32_t WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t dataLen, void *data, int32_t mode,
                              uint32_t color )
{
	Dynamic16bitDriverData	*dd ;
    uint16_t *dest = NULL;
    if ( canvas->driverData == NULL )
    {
        return ERR_DAVINCI_BADPARAM;
    } 
    else 
    {
        if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {

            dd = (Dynamic16bitDriverData*)canvas->driverData;
            x = x + canvas->driverData->x;
            y = y + canvas->driverData->y;

            dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ]; 

            return swRenderAxxx4444Writeline(dest, dataLen, data, mode, color, -1);

        }
        else
        {
            return ERR_DAVINCI_BADPARAM;
        }

    }
}

/* ************************************************************************ */

static int32_t
WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t dataLen, void *data, int32_t mode,
                              uint32_t color )
{
	Dynamic16bitDriverData	*dd ;
	uint16_t *dest = NULL;
    if ( canvas->driverData == NULL )
    {
        return ERR_DAVINCI_NOMEM;
    } 
    else 
    {
        if (canvas->driver->type == DRIVER_TYPE_DYNAMIC )
        {
            dd = (Dynamic16bitDriverData*)canvas->driverData;
            x = x + canvas->driverData->x;
            y = y + canvas->driverData->y;

            dest = (uint16_t*)&dd->bitmap[ ( y * dd->width ) + x ];  

            return swRenderAxxx4444Writeline(dest, dataLen, data, mode, color,
                                                -dd->width);


        }
        else
        {
            return ERR_DAVINCI_BADPARAM;
        }
        
       
    }
}

static
int32_t Blit16(DavinciCanvas *dcanvas, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
     DavinciCanvas *scanvas, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitMode)
{
    Dynamic16bitDriverData *sdd = (Dynamic16bitDriverData*)scanvas->driverData;
    Dynamic16bitDriverData *ddd = (Dynamic16bitDriverData*)dcanvas->driverData;
    uint16_t *src = NULL; 
    uint16_t *dst = NULL; 
    int sstride = 0 ; 
    int dstride = 0 ; 

    #if defined (CDI_IMPLEMENTATION)
        /* In CDI implemntation , Blit can be called for Scaled Blit also between Dynamic to dynamic canvas, 
           if CMM memory is not supported for Dynamic Canvas and this is not currently supported */
    if ( (sw != dw) || (sh != dh ) )
    {
        return (ERR_DAVINCI_NOT_SUPPORTED);
    }
    #endif
    sx = sx + scanvas->driverData->x ;
    sy = sy + scanvas->driverData->y ;
    dx = dx + dcanvas->driverData->x ;
    dy = dy + dcanvas->driverData->y ;    
    if ( scanvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
         src = sdd->bitmap + sy * sdd->width + sx;
         dst = ddd->bitmap + dy * ddd->width + dx;
         sstride = sdd->width;
         dstride = ddd->width;
    }
    else
    {
        return ERR_DAVINCI_BADPARAM;
    }
    
    if(sdd == ddd )
	{
	    if ( sy < dy )
		{
	        sstride = -sstride;
	        dstride = -dstride;
            if ( scanvas->driver->type == DRIVER_TYPE_DYNAMIC)
            {
	        src += (sh - 1) * sdd->width; /* Bottom up copy */
	        dst += (sh - 1) * ddd->width;
	        }
        } 
        /*CQ:00277718 Application Crasher when loading a marquee Interactive application*/
        else if((sy == dy) && (sx < dx))
	    {
	        while(sh--)
	        {
	            swRenderAxxx4444BufferWriteline(dst, sw, src, blitMode, 0, 1); /* copy from right to left */
	            src += sstride;
	            dst += dstride;
	        }
	        return ERR_DAVINCI_OK;
	    }
    }
    
    while(sh--)
    {
        swRenderAxxx4444Writeline(dst, sw, src, blitMode, 0, 1);
        src += sstride;
        dst += dstride;
    }

    return ERR_DAVINCI_OK;
}


/* ************************************************************************ */
              
DavinciDriver davinciDriver_memory_argb_4444 = { (uint8_t*)"DYNAMIC_MEMORY_PIXEL_ARGB_4444",
    DRIVER_MODE_EXCLUSIVE | DRIVER_MODE_WINDOWED,
    DRIVER_TYPE_DYNAMIC,
    NULL,				/* pfConnect */
    NULL,				/* pfDisconnect */
    bytesPerPixel4444,
    argb4444GetPixelFormat,
    NULL,				/* pfScreenFlip */
    NULL,				/* pfRegisterPalette */
    create4444,         /*alloc Dynamic memoryBuffer*/
    destroy4444,        /*Rels Dynamic memoryBuffer*/
    dyn16bitLock,
    dyn16bitUnLock,
    convertARGB32ToARGB4444,
    convertARGB4444ToARGB32,
    AXXX16_DYNAMIC_FILL2D,
    WriteScanLine8BPP,
    getPointer4444,
    releasePointer4444,
    writeBackPointer4444,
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
    NULL,			/* pfGetDimensions */
    NULL,			/* pfSync */
    NULL,			/* pfDecodeIFrame */
    AXXX16_DYNAMIC_BLIT,        /* pfBlit */
    NULL,		    /* pfAdjustBrightness */
    NULL, 		    /* pfMove */
    swRenderAxxx16CanvasShadeRect,		    /* pfShadeRect */
    NULL,           /* pfWriteImage */
};

/* ************************************************************************ */
              
DavinciDriver davinciDriver_memory_abgr_4444 = { (uint8_t*)"DYNAMIC_MEMORY_PIXEL_ABGR_4444",
    DRIVER_MODE_EXCLUSIVE | DRIVER_MODE_WINDOWED,
    DRIVER_TYPE_DYNAMIC,
    NULL,				/* pfConnect */
    NULL,				/* pfDisconnect */
    bytesPerPixel4444,
    abgr4444GetPixelFormat,
    NULL,				/* pfScreenFlip */
    NULL,				/* pfRegisterPalette */
    create4444,
    destroy4444,
    dyn16bitLock,
    dyn16bitUnLock,
    convertARGB32ToABGR4444,
    convertABGR4444ToARGB32,
    AXXX16_DYNAMIC_FILL2D,
    WriteScanLine8BPP,
    getPointer4444,
    releasePointer4444,
    writeBackPointer4444,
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
    NULL,			/* pfGetDimensions */
    NULL,			/* pfSync */
    NULL,			/* pfDecodeIFrame */
    AXXX16_DYNAMIC_BLIT,
    NULL,		    /* pfAdjustBrightness */
    NULL, 		    /* pfMove */
    swRenderAxxx16CanvasShadeRect,		    /* pfShadeRect */
    NULL,           /* pfWriteImage */
};



