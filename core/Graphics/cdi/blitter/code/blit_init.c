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
*  File Name       : blit_init.c
*  Description     : blitter initialisation
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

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
#include "cdi_blitter.h" /*BLITTER PRTOTYPE*/
#include "cdi_blitter_cap_v1.h"
#include "blit_init.h"
#include "blit_list.h"

static DavinciBlitter  f_davinciBlit = { 0 };

static int32_t loadBlitterCapability(void)
{
    int32_t status = ERR_DAVINCI_FAILED;
    uint32_t capsVersion = 0;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    /* Retrieve the blitter version */
    status = ioctl (f_davinciBlit.fd, BLITTER_GET_CAPS_EX_VERSIONS, &capsVersion);
    if (status != CDI_OK)
    {
        DBG((CVR_FTL, MOD_DAL, "BLITTER_GET_CAPS_EX_VERSIONS ioctl failed, status = %d, errno = %d\n", status, errno));
        return ERR_DAVINCI_FAILED;
    }

    f_davinciBlit.capsVersion = capsVersion;

    switch (capsVersion)
    {
        case BLITTER_CAP_V1 :
        status = Blitter_UpdateBlitterCapsV1 (&f_davinciBlit);
        break;

        case BLITTER_CAP_V0 :
        default :
        DBG((CVR_FTL, MOD_DAL, "Blitter Capability=%x \n", capsVersion));
        status = ERR_DAVINCI_FAILED;

        break;
    }

    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_FTL, MOD_DAL, "Load capability failed[%d]\n", status));

        return ERR_DAVINCI_FAILED;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}


int32_t Blitter_Lock(uint16_t timeout)
{
    int32_t err = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    OSSemPend(f_davinciBlit.blitLock, timeout, (UBYTE *) &err);

#ifdef GRAPHICS_ENABLE_MEMORY_CACHE
    ContigMsync();
#endif
    DBG((CVR_FRQ, MOD_DAL, "err=%d\n", err));

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return err == OK? BLITTER_ERR_OK: BLITTER_ERR_FAILED;
}

int32_t Blitter_UnLock(void)
{
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    OSSemPost(f_davinciBlit.blitLock);
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return BLITTER_ERR_OK;
}


int32_t Blitter_APILock(uint16_t timeout)
{
    DBG((CVR_API, MOD_DAL, "Enter \n"));
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return Blitter_Convert2CDIErrorCode(BLITTER_ERR_OK);
}

void Blitter_APIUnLock(void)
{
    DBG((CVR_API, MOD_DAL, "Enter \n"));
    DBG((CVR_API, MOD_DAL, "Exit \n"));
}

/*****************************************************************************
* Function Name :   Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr
* Description   :   Populates the BlitterBufferEx structure expect bitmap data.
* Parameters    :
* Returns       :   Returns nothing. Fills BlitterBufferEx structure.
*****************************************************************************/
void Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(DavinciCanvas *canvas, BlitterBufferEx *blitBuffer)
{
    DBG((CVR_API, MOD_DAL, "Enter"));
    blitBuffer->type = BLITTER_BUFFER_TYPE_EX_BITMAP;
    blitBuffer->buffer.bitmap.pixelFormat = cdi_getDALOSDPixelFormat();
    blitBuffer->buffer.bitmap.clutPixelFormat = 0;
    blitBuffer->buffer.bitmap.clut = NULL;

    switch (canvas->driver->type)
    {
        case DRIVER_TYPE_ONSCREEN:
        case DRIVER_TYPE_OFFSCREEN:
        case DRIVER_TYPE_DYNAMIC_SURFACE:
        {
            CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

            blitBuffer->buffer.bitmap.dimension.width = cdi->pixWidth;
            blitBuffer->buffer.bitmap.dimension.height = cdi->pixHeight;
            blitBuffer->buffer.bitmap.numBytesPerLine = cdi->pixWidth * canvas->driver->pfBytesPerPixel();

        }
            break;

        case DRIVER_TYPE_DYNAMIC:
        {
            blitBuffer->buffer.bitmap.dimension.width = canvas->driverData->width;
            blitBuffer->buffer.bitmap.dimension.height = canvas->driverData->height;
            blitBuffer->buffer.bitmap.numBytesPerLine = canvas->driverData->width * canvas->driver->pfBytesPerPixel();

        }
            break;

        default:
            break;
    }

    DBG((CVR_FRQ, MOD_DAL, "Type=Bitmap CanvasType=0x%X pixel=0x%X BitmapWH[%d %d] BPP=%d",
                                canvas->driver->type,
                                blitBuffer->buffer.bitmap.pixelFormat,
                                blitBuffer->buffer.bitmap.dimension.width,
                                blitBuffer->buffer.bitmap.dimension.height,
                                blitBuffer->buffer.bitmap.numBytesPerLine));
    DBG((CVR_API, MOD_DAL, "Exit"));
}

/*****************************************************************************
* Function Name :   Blitter_LockCanvasAndUpdateBlitBufferExWithDataPtr
* Description   :   Lock the handle and updates the bitmap data in BlitterBufferEx.
* Parameters    :
* Returns       :   Returns nothing. Updates BlitterBufferEx structure.
*****************************************************************************/
void Blitter_LockCanvasAndUpdateBlitBufferExWithDataPtr(DavinciCanvas *canvas, BlitterBufferEx *blitBuffer)
{
    DBG((CVR_API, MOD_DAL, "Enter"));

    canvas->driver->pfLock(canvas);

    switch (canvas->driver->type)
    {
        case DRIVER_TYPE_ONSCREEN:
        case DRIVER_TYPE_OFFSCREEN:
        case DRIVER_TYPE_DYNAMIC_SURFACE:
        {
            CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
            blitBuffer->buffer.bitmap.data = (uint8_t*)cdi->mem[0];
        }
            break;

        case DRIVER_TYPE_DYNAMIC:
        {
            canvas->driver->pfGetPointer(canvas, 0, 0, (void **)&blitBuffer->buffer.bitmap.data, canvas );
        }
            break;

        default:
            break;
    }

    DBG((CVR_FRQ, MOD_DAL, "Type=Bitmap CanvasType=0x%X Data=%p", canvas->driver->type, blitBuffer->buffer.bitmap.data));
    DBG((CVR_API, MOD_DAL, "Exit"));
}

/*****************************************************************************
* Function Name :   Blitter_GetSrcAndDestBlitterBufferEx
* Description   :   From the blitOperation it extracts the src and dest BlitterBufferEx structure
* Parameters    :
* Changes       :
* Returns       :   if Operation is not valid, returns ERR_DAVINCI_BADPARAM.
*                   Updates srcBlitBuffer and dstBlitBuffer
*****************************************************************************/
int32_t Blitter_GetSrcAndDestBlitterBufferEx(BlitterOperation *blitOperation, BlitterBufferEx **srcBlitBuffer, BlitterBufferEx **dstBlitBuffer)
{
    BlitterBlendAreaOperation *blendAreaOp = NULL;
    BlitterResizeAndBlendAreaOperation *resizeBlendAreaOp = NULL;
    BlitterCopyAreaOperation *copyAreaOp = NULL;
    BlitterResizeAreaOperation *resizeAreaOp = NULL;
    BlitterShadeAreaOperation *shadeAreaOp = NULL;
    BlitterFillAreaOperation *fillAreaOp = NULL;
    int32_t rc = ERR_DAVINCI_OK;

    DBG((CVR_API, MOD_DAL, "Enter"));

    switch (blitOperation->operation)
    {
        case BLITTER_OPERATION_FILL_AREA:
        {
            fillAreaOp = blitOperation->parameters;
            *dstBlitBuffer = &fillAreaOp->dst;
        }
        break;

        case BLITTER_OPERATION_COPY_AREA:
        {
            copyAreaOp = blitOperation->parameters;
            *srcBlitBuffer = &copyAreaOp->src;
            *dstBlitBuffer = &copyAreaOp->dst;
        }
        break;

        case BLITTER_OPERATION_BLEND_AREA:
        {
            blendAreaOp = blitOperation->parameters;
            *srcBlitBuffer = &blendAreaOp->src;
            *dstBlitBuffer = &blendAreaOp->dst;
        }
        break;

        case BLITTER_OPERATION_RESIZE_AREA:
        {
            resizeAreaOp = blitOperation->parameters;
            *srcBlitBuffer = &resizeAreaOp->src;
            *dstBlitBuffer = &resizeAreaOp->dst;

        }
        break;

        case BLITTER_OPERATION_RESIZE_AND_BLEND_AREA:
        {
            resizeBlendAreaOp = blitOperation->parameters;
            *srcBlitBuffer = &resizeBlendAreaOp->src;
            *dstBlitBuffer = &resizeBlendAreaOp->dst;
        }
        break;

        case BLITTER_OPERATION_SHADE_AREA:
        {
            shadeAreaOp = blitOperation->parameters;
            *dstBlitBuffer = &shadeAreaOp->dst;
        }
        break;
        default:
        {
            DBG((CVR_ERR, MOD_DAL, "INCORRECT BLIT MODE"));
            rc = ERR_DAVINCI_BADPARAM;
        }
        break;
    }

    DBG((CVR_FRQ, MOD_DAL, "Operation[%d] Src[%p] Dst[%p]",
                                                blitOperation->operation,
                                                *srcBlitBuffer,
                                                *dstBlitBuffer));


    DBG((CVR_API, MOD_DAL, "EXIT - status:0x%0X", rc));
    return rc;
}
/*
 * TODO: If the canvas can be created from surface this API has to be changed
 * Assuming canvas support only BLITTER_BUFFER_TYPE_EX_BITMAP.
 * Caller has to release the canvas memory by Blitter_releaseCanvas()
 */
void Blitter_GetBlitBufferExFromCanvas(DavinciCanvas *canvas, BlitterBufferEx *blitBuffer)
{
    canvas->driver->pfLock(canvas);

    blitBuffer->type = BLITTER_BUFFER_TYPE_EX_BITMAP;
    blitBuffer->buffer.bitmap.pixelFormat = cdi_getDALOSDPixelFormat();
    blitBuffer->buffer.bitmap.clutPixelFormat = 0;
    blitBuffer->buffer.bitmap.clut = NULL;

    switch (canvas->driver->type)
    {
        case DRIVER_TYPE_ONSCREEN:
        case DRIVER_TYPE_OFFSCREEN:
        case DRIVER_TYPE_DYNAMIC_SURFACE:
        {
            CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
			blitBuffer->buffer.bitmap.data = (uint8_t*)cdi->mem[0];

            blitBuffer->buffer.bitmap.dimension.width = cdi->pixWidth;
            blitBuffer->buffer.bitmap.dimension.height = cdi->pixHeight;
            blitBuffer->buffer.bitmap.numBytesPerLine = cdi->pixWidth * canvas->driver->pfBytesPerPixel();

        }
            break;

        case DRIVER_TYPE_DYNAMIC:
        {
			canvas->driver->pfGetPointer(canvas, 0, 0, (void **)&blitBuffer->buffer.bitmap.data, canvas );
            blitBuffer->buffer.bitmap.dimension.width = canvas->driverData->width;
            blitBuffer->buffer.bitmap.dimension.height = canvas->driverData->height;
            blitBuffer->buffer.bitmap.numBytesPerLine = canvas->driverData->width * canvas->driver->pfBytesPerPixel();

        }
            break;

        default:
            break;
    }

    DBG((CVR_FRQ, MOD_DAL, "Type=Bitmap pixel=0x%X BitmapWH[%d %d] BPP=%d data=%p\n",
                                blitBuffer->buffer.bitmap.pixelFormat,
                                blitBuffer->buffer.bitmap.dimension.width,
                                blitBuffer->buffer.bitmap.dimension.height,
                                blitBuffer->buffer.bitmap.numBytesPerLine,
                                blitBuffer->buffer.bitmap.data));

}

void Blitter_ReleaseCanvas(DavinciCanvas *canvas)
{
    if(canvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
        canvas->driver->pfReleasePointer(canvas);
    }

    DBG((CVR_FRQ, MOD_DAL, "Release CanvasName[%s] dirtyRect XYWH[%d %d %d %d]",
                                    (char *)canvas->driver->ansiName,
                                    canvas->driverData->dirtyRect.x,
                                    canvas->driverData->dirtyRect.y,
                                    canvas->driverData->dirtyRect.width,
                                    canvas->driverData->dirtyRect.height));

    canvas->driver->pfUnLock(canvas);
}

int32_t Blitter_GetBlitterDeviceFD(void)
{
    return f_davinciBlit.fd;
}

DavinciBlitter * Blitter_GetCapabilities(void)
{
    return &f_davinciBlit;
}

uint32_t Blitter_GetCapVersion(void)
{
    return f_davinciBlit.capsVersion;
}

uint32_t Blitter_GetSourcePixelFormat(void)
{
    uint32_t srcPixelFormat = 0;

    if (f_davinciBlit.capsVersion == BLITTER_CAP_V1)
    {
        srcPixelFormat = f_davinciBlit.caps.v1.capsV1.srcFormats;
    }

    return srcPixelFormat;
}

int32_t blitter_getBlitterOperationCaps(BlitterOperationCaps *blitterOperationCaps)
{
    return ioctl(f_davinciBlit.fd, BLITTER_GET_OPERATION_CAPS, blitterOperationCaps);
}

uint32_t Blitter_GetMaxOpList(void)
{
    if (f_davinciBlit.capsVersion == BLITTER_CAP_V1)
    {
        return f_davinciBlit.caps.v1.capsV1.operationListMax;
    }

    return 0;
}

/************************************************************************************************************************************
 *  Function Name : blitter_Init                                                                                                 *
 *                                                                                                                                  *
 *  Description   : This cdi layer function is used to initialize hardware blitter and store the file descriptor                    *
 *                  of the same in global filescope variable                                                                        *
 *                                                                                                                                  *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 ************************************************************************************************************************************/
int32_t Blitter_Init(void)
{
    int32_t status = ERR_DAVINCI_OK;
    OS_EVENT * blitLock = NULL;

    DBG((CVR_API, MOD_DAL, "Enter\n"));

    f_davinciBlit.fd = openBlitterDevice();

    if (f_davinciBlit.fd == CDI_INVALID)
    {
        DBG((CVR_FTL, MOD_DAL, "Can't open blitter Device errno = %u\n", errno));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return ERR_DAVINCI_FAILED;
    }

    if (f_davinciBlit.blitLock == NULL)
    {
        blitLock = OSSemCreate(1);

        /*Don't use it for API Lock*/

        if(blitLock == NULL)
        {
            DBG((CVR_FTL, MOD_DAL, "Unable to create semaphore blitter_lock\n"));
            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return ERR_DAVINCI_FAILED;
        }
        f_davinciBlit.blitLock = blitLock;

        /*Currently it is not required, on need basis create as mutex also make sure that api lock should be proper*/
        f_davinciBlit.blitAPILock = NULL;
    }
    status = loadBlitterCapability();

    if(status != ERR_DAVINCI_OK)
    {
        /*TODO: Destroy the semaphore created*/
        DBG((CVR_FTL, MOD_DAL, "Unable to load blitter capability\n"));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return status;
    }

    status = BlitterList_Init();
    if(status != ERR_DAVINCI_OK)
    {
        /*TODO: Destroy the semaphore created*/
        DBG((CVR_FTL, MOD_DAL, "Unable to load blitter list\n"));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return status;

    }

    DBG((CVR_API, MOD_DAL, "Exit\n"));
    return ERR_DAVINCI_OK;
}

void Blitter_DeInit(void)
{
    /*Close the Blitter Device*/
    int32_t retval = ERR_DAVINCI_OK;

    if(f_davinciBlit.fd != CDI_INVALID )
    {
        retval = close(f_davinciBlit.fd);
        f_davinciBlit.fd = CDI_INVALID;
        if(retval != CDI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, " Failed:: Not able to close Blitter Device with  fd - %d rv - %d.  Error Ignored\n",f_davinciBlit.fd,retval));
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "Blitter_DeInit() Error Ignored: Already closed. \n"));
    }

}
#ifndef FEATURE_ANDROID_PROFILE
int32_t openBlitterDevice(void)
{
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif
    return open(BLITTER_DEVICE_PATH, flags);
}
#endif

#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER

/************************************************************************************************************************************
 *  Function Name : getBlitterMemmoveFunction                                                                                                 *
 *                                                                                                                                  *
 *  Description   : This cdi layer function is used to get pointer to the Graphics defined Memmove function
                           to be used for Compaction                                                                        *
 *                                                                                                                                  *
 *  Returns       : Pointer to the memmove function                                                                          *
 ************************************************************************************************************************************/
OVERRIDE_MEMMOVE getBlitterMemmoveFunction(void)
{
    OVERRIDE_MEMMOVE overrideMemmoveFn = &BlitterHW_BatchMemmove;
    return overrideMemmoveFn;
}

#endif

