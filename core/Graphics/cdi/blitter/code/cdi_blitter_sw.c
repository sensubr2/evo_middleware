/* ******************************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  Project Name        : MHC-Graphics
*  Task/Module Name    : blitter
*  File Name           : blitter.h
*  Description         :This file would be used to define  Graphics interface for blitter.
*  Author              :Isha
*********************************************************************************************/

#include <string.h> /*memset*/
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/
#include <errno.h> /*Required for real function*/
#include <blitter.h>
#include "davincidebug.h" /*GRAPHICS_CDI_DEBUG_OUTPUT*/
#include "cdi_config.h"
#include "cdi.h" /*CDI_OK*/
#include "softwarerender.h"



void scale_blit_data(uint8_t *source, int32_t sourceWidth, uint8_t *dest, int32_t destWidth, int32_t bytesPerPixel);

/*TODO: get the pixel format from Canvas structure*/

int32_t BlitterSW_FillArea_32axxx(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                            int32_t srcWidth, int32_t srcHeight, uint32_t fillColor)
{
    uint32_t pixelPos = 0;
    uint32_t pixels_per_line = 0;
    uint32_t *src_base_address = NULL;
    uint32_t *dest = NULL;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    srcX += srcCanvas->driverData->x;
    srcY += srcCanvas->driverData->y;

    switch (srcCanvas->driver->type)
    {
        case DRIVER_TYPE_ONSCREEN:
        case DRIVER_TYPE_OFFSCREEN:
        case DRIVER_TYPE_DYNAMIC_SURFACE:
        {
            CDISurface *cdi = (CDISurface*)srcCanvas->driverData->implementationData;

            pixels_per_line = cdi->pixWidth ;
            src_base_address = cdi->mem[0] ;
        }
            break;

        case DRIVER_TYPE_DYNAMIC:
        {
            pixels_per_line = srcCanvas->driverData->width ;
            srcCanvas->driver->pfGetPointer(srcCanvas, 0, 0, (void **)&src_base_address, srcCanvas);
        }
            break;

        default:
            return ERR_DAVINCI_BADDRIVER;
    }

    dest = src_base_address + ((pixels_per_line * srcY) + srcX);
    while ( srcHeight-- > 0 )
    {
        for ( pixelPos = 0; pixelPos < srcWidth; pixelPos++ )
        {
            dest[pixelPos] = fillColor;
        }
        dest = dest + pixels_per_line;
    }

    if (srcCanvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
        srcCanvas->driver->pfReleasePointer(srcCanvas);
    }

    DBG((CVR_FRQ, MOD_DAL, "Software fill \n"));

    return ERR_DAVINCI_OK;
}

static int32_t SWResize(DavinciCanvas *srcCanvas, int32_t srcX,
                                   int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                   DavinciCanvas * dstCanvas, int32_t dstX,
                                   int32_t dstY, int32_t dstWidth, int32_t dstHeight,
                                   uint8_t globalAlpha, int8_t Opmode, int32_t blitParams)
{
    int32_t rc = ERR_DAVINCI_FAILED;

    uint8_t *scaledData = NULL;
    int32_t direction = 1;
    int32_t fracSY = 0;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if (dstWidth != srcWidth)
    {
        int scaledDataSize;
        daVinciHEAP_getScratchSpace((void**)&scaledData, &scaledDataSize);
    }
    /* CQ784430: Source  has to be divided into n-1 parts if destination has n lines */
            /* dh and sh values should not be greater than 16 bits */
    if (dstHeight != 1)
    {
        fracSY = ((srcHeight - 1) << 16) / (dstHeight - 1);
    }
    if ((srcCanvas->driver == dstCanvas->driver) && (srcY < dstY) && (srcCanvas == dstCanvas))
    {
        srcY = srcY + srcHeight - 1;
        dstY = dstY + dstHeight - 1;
        direction = -1;
        fracSY *= -1;
    }

    srcY <<= 16;

    while (dstHeight > 0)
    {
        uint8_t *sourceData = NULL;
        rc = srcCanvas->driver->pfGetPointer(srcCanvas, (uint32_t)srcX, (uint32_t)(srcY>>16), (void**)&sourceData, dstCanvas);
        if (rc != ERR_DAVINCI_OK)
        {
            break;
        }

        if (dstWidth == srcWidth)
        {
            rc = dstCanvas->driver->pfWriteImageLine(dstCanvas, dstX, dstY, srcWidth, sourceData, Opmode, blitParams);
        }
        else
        {
            scale_blit_data(sourceData, srcWidth, scaledData, dstWidth, dstCanvas->driver->pfBytesPerPixel());
            rc = dstCanvas->driver->pfWriteImageLine(dstCanvas, dstX, dstY, dstWidth, scaledData, Opmode, blitParams);
        }
        srcCanvas->driver->pfReleasePointer(srcCanvas);
        dstHeight--;
        srcY += fracSY;
        dstY += direction;
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return rc;
}



int32_t BlitterSW_CopyOperation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                                 int32_t srcWidth, int32_t srcHeight,
                                 DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                                 uint8_t globalAlpha, int32_t blitParams)
{
    return BlitterSW_Operation(srcCanvas, srcX, srcY, srcWidth, srcHeight,
                                dstCanvas, dstX, dstY, globalAlpha, WRITEIMAGELINEMODE_COPY, blitParams);
}

int32_t BlitterSW_BlendOperation(DavinciCanvas *srcCanvas, int32_t srcX, int32_t srcY,
                                 int32_t srcWidth, int32_t srcHeight,
                                 DavinciCanvas *dstCanvas, int32_t dstX, int32_t dstY,
                                 uint8_t globalAlpha, int32_t blitParams)
{
    return BlitterSW_Operation(srcCanvas, srcX, srcY, srcWidth, srcHeight,
                                dstCanvas, dstX, dstY, globalAlpha, WRITEIMAGELINEMODE_TRANSP_BLEND, blitParams);
}

int32_t BlitterSW_ResizeOperation(DavinciCanvas *srcCanvas, int32_t srcX,
                                   int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                   DavinciCanvas * dstCanvas, int32_t dstX,
                                   int32_t dstY, int32_t dstWidth, int32_t dstHeight,
                                   uint8_t globalAlpha, int32_t blitParams)
{
    return SWResize(srcCanvas, srcX, srcY, srcWidth, srcHeight,
                                dstCanvas, dstX, dstY, dstWidth, dstHeight, globalAlpha, WRITEIMAGELINEMODE_COPY, blitParams);
}

int32_t BlitterSW_ResizeBlendOperation(DavinciCanvas *srcCanvas, int32_t srcX,
                                   int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                   DavinciCanvas * dstCanvas, int32_t dstX,
                                   int32_t dstY, int32_t dstWidth, int32_t dstHeight,
                                   uint8_t globalAlpha, int32_t blitParams)
{
    return SWResize(srcCanvas, srcX, srcY, srcWidth, srcHeight,
                                dstCanvas, dstX, dstY, dstWidth, dstHeight, globalAlpha, WRITEIMAGELINEMODE_TRANSP_BLEND, blitParams);
}


int32_t BlitterSW_ShadeArea(DavinciCanvas *dstCanvas,
                             int32_t XPos, int32_t YPos,
                             int32_t width, int32_t height,
                             uint32_t color, davinci_AlphaBlendRule rule)
{
    int32_t status = ERR_DAVINCI_FAILED;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    switch(cdi_getDALOSDPixelFormat())
    {
        case PIXEL_FORMAT_ARGB_8888_PACKED:
        {
            status = swRenderAxxx32CanvasShadeRect(dstCanvas, XPos, YPos, width, height, color);
        }
            break;

        case PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT:
        {
            status = swRenderAxxx32CanvasShadeRect(dstCanvas, XPos, YPos, width, height, color);
        }
            break;

    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

