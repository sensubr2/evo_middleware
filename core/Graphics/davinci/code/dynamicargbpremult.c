/* ***************************************************************************

      Q U I C K S I L V E R   (c) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: DynamicARGB.c,v 1.8 2005/06/03 17:27:25 steve Exp $

*************************************************************************** */

#include <stddef.h>
#include <string.h>/* for memmove */
#include "type.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "softwarerender.h"
#include "davinciheap.h"
#include "davinciglob.h"
#include "genutil.h"
#include "dynamicargb32common.h"

#if defined (GRAPHICS_CMM_PARTITION_USED) && defined (CDI_IMPLEMENTATION)
/* Only for CDI Platforms */
/* These functions are implemented in cdi_hd.c (and in cdi.c) using h/w blitters */
extern int32_t map_argb32_Fill2D(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t driverColor);
extern int32_t CDIBlit(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh, int32_t blitparam, int32_t blitmode);
extern int32_t CDIShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t driverColor);

#endif
#if defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) && defined (HDI_IMPLEMENTATION)
extern hdi_blit_ex(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
         DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitmode);
extern int32_t hdi_Fill2DEx(DavinciCanvas *canvas, int32_t x, int32_t y,
                   uint32_t w, uint32_t h, uint32_t color);
#endif

#if defined (GRAPHICS_CMM_PARTITION_USED) && defined (CDI_IMPLEMENTATION)
/* These functions are implemented in cdi_hd.c (and in cdi.c) using h/w blitters */
#define ARGB32_DYNAMIC_FILL2D   map_argb32_Fill2D
#define ARGB32_DYNAMIC_BLIT     CDIBlit
#define ARGB32PREMULT_SHADE_RECT CDIShadeRect
#elif defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) && defined (HDI_IMPLEMENTATION)
#define ARGB32_DYNAMIC_BLIT hdi_blit_ex
#define ARGB32_DYNAMIC_FILL2D   hdi_Fill2DEx
#define ARGB32PREMULT_SHADE_RECT NULL
#else
/* Implemented in software, in this file (dynamicargb.c) */
#define ARGB32_DYNAMIC_FILL2D   Fill2D
#define ARGB32_DYNAMIC_BLIT     Blit
#define ARGB32PREMULT_SHADE_RECT NULL
#endif

static uint32_t GetPixelFormat(void);

static uint32_t GetPixelFormat(void)
{
    return DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT;
}

uint32_t argb32ToPremultDriverColor(DavinciCanvas *canvas, uint32_t argb)
{
    uint8_t a, r, g, b;
    uint32_t returnColor = 0;

    a = (argb >> 24);

    if (a == 0xFF)
    {
        returnColor = argb;
    }
    else if(a)
    {
        r = ((((argb >> 16) & 0xFF) * a) / 255);
        g = ((((argb >> 8) & 0xFF)* a) / 255);
        b = (((argb & 0xFF) * a) / 255);
        returnColor = shiftLeft24Bits[a] | shiftLeft16Bits[r] | shiftLeft8Bits[g] | (b);
    }
    return returnColor;
}

uint32_t argb32FromPremultDriverColor(DavinciCanvas *canvas, uint32_t argb)
{
    uint32_t a = 0;
    uint32_t r = 0;
    uint32_t g = 0;
    uint32_t b = 0;
    uint32_t returnColor = 0;

    a = ((argb >> 24) & 0xFF);
    if (a == 0xFF)
    {
        returnColor = argb;
    }
    else if(a)
    {
         r = ((((argb >> 16) & 0xFF) * 0xFF) / a);
         g = ((((argb >> 8) & 0xFF) * 0xFF) / a);
         b = ((((argb) & 0xFF) * 0xFF) / a);
        returnColor = shiftLeft24Bits[a] | shiftLeft16Bits[r] | shiftLeft8Bits[g] | b;
    }

    return returnColor;
}

static
int32_t BytesPerPixel(void)
{
    return 4;
}


static
int32_t Create(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t rc = ERR_DAVINCI_SCREENSIZE;
    DynamicARGBDriverData *dd = NULL;
    /*Canvas can be created if x and y is greater than or equal to zero*/
    if ((x >= 0 && y >= 0) && (width >= 0) && (height >= 0))
    {
        /* seems to fit! */
        dd = daVinciHEAP_allocate(sizeof(DynamicARGBDriverData),
        DAVINCI_HEAP_USER_CANVAS_DRIVER);
        canvas->driverData = (DavinciDriverData*)dd;
        /*        canvas->driverData->implementationData = NULL;  */
        if (canvas->driverData == NULL)
        {
            rc = ERR_DAVINCI_NOMEM;
        }
        else
        {
            dd->bmhandle = daVinciHEAP_allocateMoveableBlock(height * width * sizeof(uint32_t), DAVINCI_HEAP_USER_CANVAS_BITMAP);

            if (dd->bmhandle == INVALID_DAVINCI_MEM_HANDLE)
            {
                daVinciHEAP_free(dd);
                rc = ERR_DAVINCI_NOMEM;
            }
            else
            {
                dd->readCache = NULL;
                dd->readLine = NULL;
                dd->getPointerCount = 0;
                dd->lockCount = 0;
                dd->x = 0;
                dd->y = 0;
                dd->width = width;
                dd->height = height;
                dd->referenceCount = 1;
                dd->implementationData = NULL ;
                rc = ERR_DAVINCI_OK;
            }
        }
    }
    return rc;
}

/* ************************************************************************ */

static
int32_t Destroy(DavinciCanvas *canvas)
{
    DynamicARGBDriverData *dd = (DynamicARGBDriverData *)(canvas->driverData);
    daVinciHEAP_releaseMoveableBlock(dd->bmhandle);
    if ((dd->readLine != NULL) && (dd->readLine != dd->readCache))
    {
        daVinciHEAP_free(dd->readLine);
    }
    daVinciHEAP_free(dd);

    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */
static
int32_t rgb_WriteScanLine8BPP(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              void *data, uint32_t dataLen,
                              uint8_t *translationTable,
                              uint32_t *optionalPalette, int32_t mode)
{
    DynamicARGBDriverData *dd = (DynamicARGBDriverData*)canvas->driverData;
    uint32_t *dest=NULL;

    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;
    if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
        dest = (uint32_t *)&dd->bitmap[(y * dd->width) + x];
    }
    else
    {
        return ERR_DAVINCI_BADPARAM ;
    }

    return daVinci2D_argb32_writeline8bpp(dest, dataLen, data,
                                                                            translationTable, optionalPalette, mode);
}

/* ************************************************************************ */
#if !defined (GRAPHICS_CMM_PARTITION_USED) && !defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) 
static
int32_t Fill2D(DavinciCanvas *canvas, int32_t x, int32_t y,
                                uint32_t width, uint32_t height, uint32_t color)
{
    uint32_t	*address = ((DynamicARGBDriverData*)(canvas->driverData))->bitmap;
    uint32_t	pitch=0;
    uint32_t	*tempAddress =NULL;

    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;

    if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
        pitch = ((DynamicARGBDriverData*)(canvas->driverData))->width;
    }
    address = address + (y*pitch) + x;
    tempAddress = address ;
    if (color == 0x00000000)
    {
        int wx4 = width*4;
        while(height-- != 0)
        {
            memset((void*)address, 0, wx4);
            address += pitch;
        }
    }
    else
    {
        int wx4 ;
        {
            uint16_t i;
            for (i = 0; i < width; i ++)
                address[i] = color;
        }
        address += pitch;
        height--;
        wx4 = width * 4;
        while(height-- != 0)
        {
            memcpy((void*)address, (void*)tempAddress, wx4);
            address += pitch;
        }
    }
    return ERR_DAVINCI_OK;
}
#endif
/* ************************************************************************ */

static
int32_t GetPointer(	DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        void **result, DavinciCanvas *target)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    DynamicARGBDriverData *dd = NULL;

    dd = (DynamicARGBDriverData*)canvas->driverData;

    dd->cachePtrX = x;
    dd->cachePtrY = y;

    /* Allow multiple pointers if pixelformat is same. */
    if ((dd->readLine != NULL) && (dd->readLine != dd->readCache))
    {
        rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
    }
    else
    {
        /* Obtain memory pointer to requested scanline */
        if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            dd->readCache = (void *)&dd->bitmap[((y + canvas->driverData->y) * dd->width) + (x + canvas->driverData->x)];
        }
        /* If the pixel encoding is the same as the requested we can
        set the cache as the read buffer, otherwise we need to
        malloc() a read buffer and convert the cache to the
        required pixel format */

        if (canvas->driver->pfGetPixelFormat() == target->driver->pfGetPixelFormat())
        {
            dd->readLine = dd->readCache;
            *result = dd->readLine;
            rc = ERR_DAVINCI_OK;
        }
        else
        {
            uint32_t numpixels = dd->width - x;
            uint32_t size;
            size = numpixels * target->driver->pfBytesPerPixel();
            dd->readLine = daVinciHEAP_allocate(size, DAVINCI_HEAP_USER_CANVAS_LINE_CACHE);
            if (dd->readLine == NULL)
            {
                rc = ERR_DAVINCI_NOMEM;
            }
            else
            {
                daVinci2D_DriverHook_pixelEncodingTranslation(canvas, dd->readCache, numpixels, target, dd->readLine);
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
int32_t WriteBackPointer(DavinciCanvas *canvas)
{
    /* Only the window manager uses writeback so far - therefore we only need
     * implementation for the visible screen driver */
    DBG((CVR_ERR, MOD_DV3, "Davinci Warning: DynamicARGB WriteBackPointer not implemented\n"));
    return ERR_DAVINCI_FAILED;
}

/* ************************************************************************ */

static
int32_t ReleasePointer(DavinciCanvas *canvas)
{
    DynamicARGBDriverData *dd = (DynamicARGBDriverData*)canvas->driverData;
    if(dd->getPointerCount == 0)
    {
        return ERR_DAVINCI_OK;  /* Already zero.Prevent rollover */
    }
    dd->getPointerCount--;
    if (dd->readLine != NULL && dd->getPointerCount == 0)
    {
        if (dd->readLine != dd->readCache)
        {
            daVinciHEAP_free(dd->readLine);
        }
        dd->readLine = NULL;
    }
    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
int32_t WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                       uint32_t dataLen, void *data, int32_t mode,
                       uint32_t color)
{
    DynamicARGBDriverData *dd = (DynamicARGBDriverData *)canvas->driverData;
    uint32_t *dest = NULL;
    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;
    if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
        dest = (uint32_t *)&dd->bitmap[(y * dd->width) + x];
    }
    else
    {
        return ERR_DAVINCI_BADPARAM ;
    }

    return swRenderAxxx32PremultLine(dest, dataLen, data, mode, color, 1);
}

/* ************************************************************************ */
static
int32_t WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                               uint32_t dataLen, void *data, int32_t mode,
                               uint32_t color)
{
    DynamicARGBDriverData *dd = (DynamicARGBDriverData*)canvas->driverData;
    uint32_t *dest = NULL;
    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;
    if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
        dest = (uint32_t *)&dd->bitmap[(y * dd->width) + x];
    }
    else
    {
        return ERR_DAVINCI_BADPARAM ;
    }

    return swRenderAxxx32PremultLine(dest, dataLen, data, mode, color, dd->width);
}


/* ************************************************************************ */
static
int32_t WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t dataLen, void *data, int32_t mode,
                              uint32_t color)
{
    DynamicARGBDriverData *dd = (DynamicARGBDriverData*)canvas->driverData;
    uint32_t *dest = NULL ;
    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;
    if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
       dest = (uint32_t *)&dd->bitmap[(y * dd->width) + x];
    }
    else
    {
       return ERR_DAVINCI_BADPARAM ;
    }

    return swRenderAxxx32PremultLine(dest, dataLen, data, mode, color, -1);
}

/* ************************************************************************ */
static int32_t
WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t dataLen, void *data, int32_t mode, uint32_t color)
{
    DynamicARGBDriverData *dd = (DynamicARGBDriverData*)canvas->driverData;
    uint32_t *dest = NULL;
    x = x + canvas->driverData->x;
    y = y + canvas->driverData->y;
    if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
       dest = (uint32_t *)&dd->bitmap[(y * dd->width) + x];
    }
    else
    {
       return ERR_DAVINCI_BADPARAM ;
    }

    return swRenderAxxx32PremultLine(dest, dataLen, data, mode, color, -(dd->width));
}

#if !defined (GRAPHICS_CMM_PARTITION_USED) && !defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) 
static int32_t
Blit(DavinciCanvas *dcanvas, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
     DavinciCanvas *scanvas, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitMode)
{
    DynamicARGBDriverData *sdd = (DynamicARGBDriverData*)scanvas->driverData;
    DynamicARGBDriverData *ddd = (DynamicARGBDriverData*)dcanvas->driverData;
    uint32_t *src = NULL;
    uint32_t *dst = NULL;
    int sstride = 0;
    int dstride = 0;

#if defined (CDI_IMPLEMENTATION)
        /* In CDI implemntation , Blit can be called for Scaled Blit also between Dynamic to dynamic canvas,
           if CMM memory is not supported for Dynamic Canvas and this is not currently supported */
    if ((sw != dw) || (sh != dh))
    {
        return (ERR_DAVINCI_NOT_SUPPORTED);
    }
#endif
    sx = sx + scanvas->driverData->x;
    sy = sy + scanvas->driverData->y;
    dx = dx + dcanvas->driverData->x;
    dy = dy + dcanvas->driverData->y;
    if (scanvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
         src = sdd->bitmap + sy * sdd->width + sx;
         dst = ddd->bitmap + dy * ddd->width + dx;
         sstride = sdd->width;
         dstride = ddd->width;
    }

    if (src == NULL || dst == NULL)
    {
        return ERR_DAVINCI_BADPARAM ;
    }

    if(sdd == ddd)
    {
        if (sy < dy)
            {
                sstride = -sstride;
                dstride = -dstride;
                if (scanvas->driver->type == DRIVER_TYPE_DYNAMIC)
                {
                    src += (sh - 1) * sdd->width;/* Bottom up copy */
                    dst += (sh - 1) * ddd->width;
                }
            }
        /*CQ:00277718 Application Crasher when loading a marquee Interactive application*/
        else if((sy == dy) && (sx < dx))
        {
            while(sh--)
            {
                swRenderAxxx32PremultBufferLine(dst, sw, src, blitMode, blitparam , 1); /* copy from right to left */
                src += sstride;
                dst += dstride;
            }
            return ERR_DAVINCI_OK;
        }
    }

    while(sh--)
    {
        swRenderAxxx32PremultLine(dst, sw, src, blitMode, blitparam, 1);
        src += sstride;
        dst += dstride;
    }

    return ERR_DAVINCI_OK;
}
#endif
/* ************************************************************************ */
#if defined (GRAPHICS_CMM_PARTITION_USED) && defined (CDI_IMPLEMENTATION)
/* These functions are implemented in cdi_hd.c (and in cdi.c) using h/w blitters */
#   define ARGB32PREMULT_SHADE_RECT CDIShadeRect
#elif defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) && defined (HDI_IMPLEMENTATION)
#   define ARGB32_DYNAMIC_BLIT hdi_blit_ex
#   define ARGB32_DYNAMIC_FILL2D   hdi_Fill2DEx
#   define ARGB32PREMULT_SHADE_RECT NULL
#else
/* Implemented in software, in this file (dynamicargb.c) */

#   define ARGB32PREMULT_SHADE_RECT NULL
#endif

/* Define Dynamic Canvas Driver for CDI Platform */
DavinciDriver davinciDriver_memory_argb_32_premult = {
    (uint8_t*)"DYNAMIC_MEMORY_PIXEL_ARGB_32_PREMULT",
    DRIVER_MODE_EXCLUSIVE | DRIVER_MODE_WINDOWED,
    DRIVER_TYPE_DYNAMIC,
    NULL,				/* pfConnect */
    NULL,				/* pfDisconnect */
    BytesPerPixel,
    GetPixelFormat,
    NULL,				/* pfScreenFlip */
    NULL,				/* pfRegisterPalette */
    Create,
    Destroy,
    dyn32bitLock,
    dyn32bitUnLock,
    argb32ToPremultDriverColor,
    argb32FromPremultDriverColor,
    ARGB32_DYNAMIC_FILL2D,  /* pfFill2D */
    rgb_WriteScanLine8BPP,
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
    NULL,			/* pfGetDimensions */
    NULL,			/* pfSync */
    NULL,			/* pfDecodeIFrame */
    ARGB32_DYNAMIC_BLIT,    /* pfBlit */
    NULL,		    /* pfAdjustBrightness */
    NULL, 		    /* pfMove */
    ARGB32PREMULT_SHADE_RECT,   /* pfShadeRect */
    NULL,           /* pfWriteImage */
};





