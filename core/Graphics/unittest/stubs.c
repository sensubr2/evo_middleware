#include "stubs.h"
#include "graphics.h"
#include "davinci2d.h"
#include "mocks.h"
#include "blitter.h"
#include "davinciglob.h"

void OSSemPend(void * pevent, USHORT timeout, UBYTE * err)
{
    *err = 0;
}

OS_STATUS OSSemPost(OS_EVENT * pevent)
{
    return 0;  
}

/*PU-1445-Testing*/
#if 0
OS_EVENT * OSSemCreate(USHORT cnt)
{

    return malloc(sizeof(OS_EVENT));
}
#endif /* #if 0 */


void daVinciHEAP_free(void *p)
{
  //  free (p);
}

UBYTE OSGetTaskID (void)
{
    return 100;
}

int swRenderAxxx32CanvasShadeRect(DavinciCanvas *canvas, int x, int y, unsigned int w, unsigned int h, unsigned int color)
{
    return ERR_DAVINCI_OK;
}

void daVinciHEAP_getScratchSpace(void **pbuffer, int *psize)
{
	*pbuffer = malloc (1000);
	*psize = 1000;
}

void scale_blit_data(uint8_t *source, int32_t sourceWidth, uint8_t *dest, int32_t destWidth, int32_t bytesPerPixel)
{

}

static uint32_t pixel_format_lookup[DAVINCI_MAX_PIXEL_FORMAT] = {0,
        PIXEL_FORMAT_CLUT_8,
        PIXEL_FORMAT_ARGB_8888_PACKED,
        PIXEL_FORMAT_AYUV_8888_PACKED,
        PIXEL_FORMAT_AYCbCr_8888_PACKED,
        PIXEL_FORMAT_Y4UV2_PLANAR,
        PIXEL_FORMAT_ARGB_4444_PACKED,
        PIXEL_FORMAT_RGB_565_PACKED,
        PIXEL_FORMAT_CbY0CrY1_8888,
        PIXEL_FORMAT_YUV_888 ,
        PIXEL_FORMAT_RGB_888,
        PIXEL_FORMAT_YCbCr_888,
        PIXEL_FORMAT_YUV420_MB,
        PIXEL_FORMAT_YUV422_MB,
        PIXEL_FORMAT_BGR888,
        PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT,
        PIXEL_FORMAT_ARGB_4444_PACKED_PREMULT,
        0xFFFFFFFF,
    };

#define PIXEL_FORMAT_DAVINCI_2_CDI( _X_)  ((_X_) >= DAVINCI_MAX_PIXEL_FORMAT ? -1 : pixel_format_lookup[_X_])

BOOLEAN davinci_isValidPixelFormat(davinci_PixelFormat pixFormat)
{
    if ((pixFormat >= DAVINCI_PIXEL_FORMAT_CLUT8) && (pixFormat <= DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

BOOLEAN davinci_IsRuleValid (davinci_AlphaBlendRule rule)
{
    switch (rule)
    {
        case DAVINCI_ALPHA_BLEND_SRC_OVER:
        case DAVINCI_ALPHA_BLEND_SRC_IN:
        case DAVINCI_ALPHA_BLEND_SRC_OUT:
        case DAVINCI_ALPHA_BLEND_DST_OVER:
        case DAVINCI_ALPHA_BLEND_DST_IN:
        case DAVINCI_ALPHA_BLEND_DST_OUT:
            return TRUE;

        default:
            break;
    }

    return FALSE;
}

int32_t BytesPerPixel1( void )
{
	return 4;
}

int32_t BlitterSW_FillArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY, int32_t srcWidth,
                            int32_t srcHeight, uint32_t fillColor)
{
	return ERR_DAVINCI_OK;
}

int32_t BlitterHW_FillArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY, int32_t srcWidth,
                            int32_t srcHeight, uint32_t fillColor)
{
	return ERR_DAVINCI_OK;
}

int32_t BlitterSW_Operation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY, int32_t srcWidth, int32_t srcHeight, DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY, uint8_t globalAlpha, int8_t Opmode, int32_t blitParams)
{
	return 0;
}

int32_t BlitterHW_CopyArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY, int32_t srcWidth,
 int32_t srcHeight, DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY, uint8_t globalAlpha)
{
	return 0;
}

int32_t BlitterSW_ResizeOperation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY, int32_t srcWidth, int32_t srcHeight, DavinciCanvas * dstCanvas, int32_t dstX, int32_t dstY, int32_t dstWidth, int32_t dstHeight, uint8_t globalAlpha, int8_t Opmode, int32_t blitParams)
{
	return 0;
}

int32_t BlitterHW_ResizeArea(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                              int32_t srcWidth, int32_t srcHeight,
                              DavinciCanvas * dstCanvas, int32_t dstX, int32_t dstY,
                              int32_t dstWidth, int32_t dstHeight, uint8_t globalAlpha)
{
	return 0;
}

int32_t BlitterSW_ShadeArea(DavinciCanvas *dstCanvas,
                             int32_t XPos, int32_t YPos,
                             int32_t width, int32_t height,
                             uint32_t color, davinci_AlphaBlendRule rule)
{
	return 0;
}

int32_t BlitterHW_ShadeArea(DavinciCanvas *srcCanvas,
                             int32_t XPos, int32_t YPos,
                             int32_t width, int32_t height,
                             uint32_t color, davinci_AlphaBlendRule rule)
{
	return 0;
}

int32_t BlitterHW_BlendArea(DavinciCanvas *srcCanvas,
                             int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas,
                             int32_t dstX, int32_t dstY,
                             davinci_AlphaBlendRule rule,
                             uint8_t globalAlpha)
{
	return 0;
}

int32_t BlitterSW_FillArea_32axxx(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                            int32_t srcWidth, int32_t srcHeight, uint32_t fillColor)
{
	return 0;
}

int32_t BlitterSW_CopyOperation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                                 int32_t srcWidth, int32_t srcHeight,
                                 DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                                 uint8_t globalAlpha, int32_t blitParams)
{
	return 0;
}

int32_t BlitterSW_BlendOperation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                                 int32_t srcWidth, int32_t srcHeight,
                                 DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                                 uint8_t globalAlpha, int32_t blitParams)
{
	return 0;
}

int32_t BlitterSW_ResizeBlendOperation(DavinciCanvas *srcCanvas, int32_t srcX,
                                   int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                   DavinciCanvas * dstCanvas, int32_t dstX,
                                   int32_t dstY, int32_t dstWidth, int32_t dstHeight,
                                   uint8_t globalAlpha, int32_t blitParams)
{
	return 0;
}

int32_t BlitterHW_ResizeAndBlendArea(DavinciCanvas *srcCanvas,
                             int32_t srcX, int32_t srcY,
                             int32_t srcWidth, int32_t srcHeight,
                             DavinciCanvas *dstCanvas,
                             int32_t dstX, int32_t dstY,
                             int32_t dstWidth, int32_t dstHeight,
                             davinci_AlphaBlendRule rule,
                             uint8_t globalAlpha)
{
	return 0;
}

uint32_t cdi_getDALOSDPixelFormat(void)
{
    int8_t f_davinciOSDPixelFormat =  2;
	return getDALPixelFormat(f_davinciOSDPixelFormat);
}

int32_t Onscreen_UnLock( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}

/* ************************************************************************ */
int32_t Onscreen_Lock( DavinciCanvas *canvas )
{
   	return ERR_DAVINCI_OK;
}

int32_t GetPointer(	DavinciCanvas *canvas, uint32_t x, uint32_t y, 
					void **result, DavinciCanvas *target )
{
	//result[0] = (void*)zeros;
	return ERR_DAVINCI_OK;
}

int32_t ReleasePointer( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}

int32_t Lock( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}
 int32_t planeSurfaceLock(DavinciCanvas *canvas)
{

   return ERR_DAVINCI_OK;
}

int32_t daVinciGLOB_OSWrapMutexSemWait(DAVINCI_MUTEX_WRAP *mutexSem, uint16_t timeout)
{
	return ERR_DAVINCI_OK;
}

int32_t daVinciGLOB_OSWrapMutexSemSignal(DAVINCI_MUTEX_WRAP *mutexSem)
{
	return ERR_DAVINCI_OK;
}

int32_t planeSurfaceUnLock(DavinciCanvas *canvas)
{
	return ERR_DAVINCI_OK;
}


int32_t UnLock( DavinciCanvas *canvas )
{
	return ERR_DAVINCI_OK;
}


