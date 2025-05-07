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
*  File Name       : dynamicrgba4444.c
*  Description     : dynamicdriverRGBA4444 and its functions.
*  Author          : 
*  Module/Component: Graphics
*  Date            : 24-10-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include "type.h"
#include "davinciapi.h"

#include "davinci2d.h"
#include "softwarerender.h"
#include "dynamic16bitcommon.h"
#include "dynamic4444common.h"
#include "hdi.h"    /* hdi_blit_ex */

/************************************************************************************/
#if defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) && defined (HDI_IMPLEMENTATION)
#define RGBA16_DYNAMIC_BLIT hdi_blit_ex
#define RGBA16_DYNAMIC_FILL2D hdi_Fill2DEx   
#else
#define RGBA16_DYNAMIC_BLIT blit16
#define RGBA16_DYNAMIC_FILL2D swFill2D4444
#endif

/************Prototypes START******************************/
static uint32_t rgba4444GetPixelFormat(void);
static uint32_t convertARGB32ToRGBA4444(DavinciCanvas *canvas, uint32_t pixARGB32);
static uint32_t convertRGBA4444ToARGB32(DavinciCanvas *canvas, uint32_t color);
static int32_t writeScanLineXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                    void *data, uint32_t dataLen, uint8_t *translationTable, uint32_t *optionalPalette, int32_t mode);
static int32_t blit16(DavinciCanvas *dcanvas, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
                    DavinciCanvas *scanvas, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitMode);
static
int32_t writeImageLineVerticalXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                     uint32_t dataLen, void *data, int32_t mode,  uint32_t color);
static
int32_t writeImageLineXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                    uint32_t dataLen, void *data, int32_t mode, uint32_t color);
static
int32_t writeImageLineReverseXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                    uint32_t dataLen, void *data, int32_t mode, uint32_t color);
static int32_t
writeImageLineVerticalReverseXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                     uint32_t dataLen, void *data, int32_t mode, uint32_t color);

/************Prototypes END******************************/

/* ***********************************************************************************************************************************
 *  Function Name : rgba4444GetPixelFormat                                                                      
 *  Returns           : Returns pixel format of dynamic driver memory
 *********************************************************************************************************************************** */
static
uint32_t rgba4444GetPixelFormat(void)
{
    return DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED;
}

/* ***********************************************************************************************************************************
 *  Function Name : convertARGB32ToRGBA4444   
 *  Description      : Converts TrueColor to Driver color.
 *  Parameters      :  Pointer to Dynamiccanvas ,
                          : pixel in TrueColor (ARGB8888)
 *  Returns           : pixel in RGBA4444 format
 *********************************************************************************************************************************** */
static
uint32_t convertARGB32ToRGBA4444( DavinciCanvas *canvas, uint32_t pixARGB32)
{
    uint16_t a = ((pixARGB32 >> 28) & 0xF);
    uint16_t r = ((pixARGB32 >> 20) & 0xF);
    uint16_t g = ((pixARGB32 >> 12) & 0xF);
    uint16_t b = ((pixARGB32 >>  4) & 0xF);
    pixARGB32 = (r << 12 ) | (g << 8) | (b << 4) | a;
    return pixARGB32;   /*returning rgba4444 color */
}

/* ***********************************************************************************************************************************
 *  Function Name : convertRGBA4444ToARGB32   
 *  Description      : Converts Driver color to Truecolor.
 *  Parameters      : Pointer to Dynamiccanvas,
                          : pixel in RGBA4444
 *  Returns           : pixel in Truecolor(ARGB8888) format
 *********************************************************************************************************************************** */
static
uint32_t convertRGBA4444ToARGB32(DavinciCanvas *canvas, uint32_t color)
{
    static uint32_t scale_4bit_to_8bit[] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    uint32_t r = (color >> 12) & 15;
    uint32_t g = (color >> 8) & 15;
    uint32_t b = (color >> 4) & 15;
    uint32_t a = color & 15;

    a = scale_4bit_to_8bit[a];
    r = scale_4bit_to_8bit[r];
    g = scale_4bit_to_8bit[g];
    b = scale_4bit_to_8bit[b];

    return (a << 24) | (r << 16) | (g << 8) | b;
}

/* ***********************************************************************************************************************************
 *  Function Name : writeScanLineXXXA4444   
 *  Description      : Converts Data in Pallete to RGBA4444 and copies it to Canvas if the pixel is opaque(alpha > 0).
 *  Parameters      : Pointer to Dynamiccanvas,
                          : x ,y     - Point where coping starts from.
                          : Data    - array of Pallete indices
                          : datalen - No of Pallete indices
                          : translationTable - Translation for pallete indices passed in Data
*  Returns            : Appropriate Davinci Error code
 *********************************************************************************************************************************** */
static
int32_t writeScanLineXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
							void *data, uint32_t dataLen, uint8_t *translationTable,
						       uint32_t *optionalPalette, int32_t mode)
{
    Dynamic16bitDriverData *dd = (Dynamic16bitDriverData*)canvas->driverData;
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *d = (uint8_t*)data;
    uint8_t *ed = d+dataLen;
    uint16_t *dest = NULL;
    uint32_t pix = 0;

    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;

    if (optionalPalette != NULL)
    {
    	DBG((CVR_ERR, MOD_DV3, "CRASH&BURN: DynamicARGB::writeScanLineXXXA4444 cannot yet handle custom palette\n"));
        for(;;);
    }

    dest = (uint16_t*)&dd->bitmap[(y * dd->width) + x];

    if (translationTable == NULL)
    {
        while (d != ed)
        {
        	pix = daVinci2D_DriverHook_getColorFromIndex( *d++ );
        	pix = canvas->driver->pfToDriverColor( canvas, pix );
            if (pix & 0x000F) 
            {   
                *dest++ = pix; 
            }    
            else 
            {   
                dest++;
            }
        }
        rc = ERR_DAVINCI_OK;
    } 
    else 
    {
        while (d != ed)
        {
            pix = daVinci2D_DriverHook_getColorFromIndex(translationTable[*d++]);
            pix = canvas->driver->pfToDriverColor(canvas, pix);
            if (pix & 0x000F) 
            {
                *dest++ = pix; 
            }
            else
            {
                dest++;
            }
        }
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

/* ***********************************************************************************************************************************
 *  Function Name : writeImageLineXXXA4444 
 *  Description      : Writes Data to Dest using given parameters
 *  Parameters      : Canvas - Pointer to Dynamiccanvas,
                          : x ,y     - Point where coping starts from.
                          : Data    - pixels in RGBA4444
                          : datalen - No. of pixels
                          : mode    - Different writeImageLine Copy modes
*  Returns            : Appropriate Davinci Error Code
 *********************************************************************************************************************************** */
static
int32_t writeImageLineXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                       uint32_t dataLen, void *data, int32_t mode,
                       uint32_t color)
{
    Dynamic16bitDriverData *dd = NULL;
    uint16_t *dest = NULL;

    if (canvas->driverData == NULL)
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
            dest = (uint16_t*)&dd->bitmap[(y * dd->width) + x];  
            return swRenderXXXA4444Writeline(dest, dataLen, data, mode, color, 1);
        }
        else
        {
            return ERR_DAVINCI_BADPARAM;
        }
    }
}

/* ***********************************************************************************************************************************
 *  Function Name : writeImageLineVerticalXXXA4444   
 *  Description      : Writes Data to Dest vertically using given parameters 
 *  Parameters      : Canvas - Pointer to Dynamiccanvas,
                          : x ,y     - Point where coping starts from.
                          : Data    - pixels in RGBA4444
                          : datalen - No. of pixels
                          : mode    - Different writeImageLineVertical Copy modes
*  Returns            : Appropriate Davinci Error Code
 *********************************************************************************************************************************** */
static
int32_t writeImageLineVerticalXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                                       uint32_t dataLen, void *data, int32_t mode,
                                                       uint32_t color)
{
    Dynamic16bitDriverData *dd = NULL;
    uint16_t *dest = NULL;
    if (canvas->driverData == NULL)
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
            dest = (uint16_t*)&dd->bitmap[(y * dd->width) + x]; 
            return swRenderXXXA4444Writeline(dest, dataLen, data, mode, color, dd->width);
        }
        else
        {
            return ERR_DAVINCI_BADPARAM;
        }
     }
}

/* ***********************************************************************************************************************************
 *  Function Name : writeImageLineReverseXXXA4444   
 *  Description      : Writes Data to Dest in reverse order ie from right to left using given parameters
 *  Parameters      : Canvas - Pointer to Dynamiccanvas,
                          : x ,y     - Point where coping starts from.
                          : Data    - pixels in RGBA4444
                          : datalen - No. of pixels
                          : mode    - Different writeImageLine Copy modes
*  Returns            : Appropriate Davinci Error Code
 *********************************************************************************************************************************** */
static
int32_t writeImageLineReverseXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t dataLen, void *data, int32_t mode,
                              uint32_t color)
{
    Dynamic16bitDriverData *dd = NULL;
    uint16_t *dest = NULL;
    if (canvas->driverData == NULL)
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
            dest = (uint16_t*)&dd->bitmap[(y * dd->width) + x]; 
            return swRenderXXXA4444Writeline(dest, dataLen, data, mode, color, -1);
        }
        else
        {
            return ERR_DAVINCI_BADPARAM;
        }
    }
}

/* ***********************************************************************************************************************************
 *  Function Name : writeImageLineVerticalReverseXXXA4444  
 *  Description      : Writes Data to Dest vertically from bottom to top using given parameters 
 *  Parameters      : Canvas - Pointer to Dynamiccanvas,
                          : x ,y     - Point where coping starts from.
                          : Data    - pixels in RGBA4444
                          : datalen - No. of pixels
                          : mode    - Different writeImageLineVertical Copy modes
*  Returns            : Appropriate Davinci Error Code
 *********************************************************************************************************************************** */
static int32_t
writeImageLineVerticalReverseXXXA4444(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t dataLen, void *data, int32_t mode,
                              uint32_t color)
{
    Dynamic16bitDriverData *dd = NULL;
    uint16_t *dest = NULL;
    if (canvas->driverData == NULL)
    {
        return ERR_DAVINCI_NOMEM;
    } 
    else 
    {
        if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            dd = (Dynamic16bitDriverData*)canvas->driverData;
            x = x + canvas->driverData->x;
            y = y + canvas->driverData->y;
            dest = (uint16_t*)&dd->bitmap[(y * dd->width) + x];  
            return swRenderXXXA4444Writeline(dest, dataLen, data, mode, color, -dd->width);
        }
        else
        {
            return ERR_DAVINCI_BADPARAM;
        }
    }
}

/* ***********************************************************************************************************************************
 *  Function Name : blit16  
 *  Description      : Software blit
 *  Returns           : Appropriate Davinci Error Code
 *********************************************************************************************************************************** */

static int32_t
blit16(DavinciCanvas *dcanvas, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
     DavinciCanvas *scanvas, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitMode)
{
    Dynamic16bitDriverData *sdd = (Dynamic16bitDriverData*)scanvas->driverData;
    Dynamic16bitDriverData *ddd = (Dynamic16bitDriverData*)dcanvas->driverData;
    uint16_t *src = NULL; 
    uint16_t *dst = NULL; 
    int sstride = 0 ; 
    int dstride = 0 ; 

    sx = sx + scanvas->driverData->x ;
    sy = sy + scanvas->driverData->y ;
    dx = dx + dcanvas->driverData->x ;
    dy = dy + dcanvas->driverData->y ;    
    if (scanvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
         src = sdd->bitmap + (sy * sdd->width) + sx;
         dst = ddd->bitmap + (dy * ddd->width) + dx;
         sstride = sdd->width;
         dstride = ddd->width;
    }
    else
    {
        return ERR_DAVINCI_BADPARAM;
    }
    
    if (sdd == ddd)
    {
        if (sy < dy)
        {
            sstride = -sstride;
            dstride = -dstride;
            if (scanvas->driver->type == DRIVER_TYPE_DYNAMIC)
            {
                src += (sh - 1) * sdd->width; /* Bottom up copy */
                dst += (sh - 1) * ddd->width;
            }
        } 
        /*CQ:00277718 Application Crasher when loading a marquee Interactive application*/
        else if ((sy == dy) && (sx < dx))
        {
            while (sh--)
            {
                swRenderXXXA4444BufferWriteline(dst, sw, src, blitMode, 0, 1); /* copy from right to left */
                src += sstride;
                dst += dstride;
            }
            return ERR_DAVINCI_OK;
        }
    }
    
    while (sh--)
    {
        swRenderXXXA4444Writeline(dst, sw, src, blitMode, 0, 1);
        src += sstride;
        dst += dstride;
    }

    return ERR_DAVINCI_OK;
}

DavinciDriver davinciDriver_memory_rgba_4444 = { (uint8_t*)"DYNAMIC_MEMORY_PIXEL_RGBA_4444",
    DRIVER_MODE_EXCLUSIVE | DRIVER_MODE_WINDOWED,
    DRIVER_TYPE_DYNAMIC,
    NULL,				/* pfConnect */
    NULL,				/* pfDisconnect */
    bytesPerPixel4444,
    rgba4444GetPixelFormat,
    NULL,				/* pfScreenFlip */
    NULL,				/* pfRegisterPalette */
    create4444,
    destroy4444,
    dyn16bitLock,
    dyn16bitUnLock,
    convertARGB32ToRGBA4444,
    convertRGBA4444ToARGB32,
    RGBA16_DYNAMIC_FILL2D,
    writeScanLineXXXA4444,    
    getPointer4444,
    releasePointer4444,
    writeBackPointer4444,
    writeImageLineXXXA4444,
    writeImageLineVerticalXXXA4444,
    writeImageLineReverseXXXA4444,
    writeImageLineVerticalReverseXXXA4444,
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
    RGBA16_DYNAMIC_BLIT,        /* pfBlit */
    NULL,		    /* pfAdjustBrightness */
    NULL, 		    /* pfMove */
    swRenderXXXA4444CanvasShadeRect,		    /* pfShadeRect */
    NULL,           /* pfWriteImage */
};

