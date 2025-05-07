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
*  File Name       : cdi_blitter_cap_v1.c
*  Description     : blitter version 1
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

#define INVALID_FORMAT 0xFFFFFFFF

static BOOLEAN isScalingPossible (const BlitterScalingCaps *scalingCaps,
                                         int32_t srcWidth,
                                         int32_t srcHeight,
                                         int32_t dstWidth,
                                         int32_t dstHeight)
{
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    /* Horizontal scaling */
    if (srcWidth < dstWidth)
    {
        /* Upscaling */
        if (scalingCaps->horizontalUpScaleFactorMax == 1UL)
        {
            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return FALSE; /* no upscaling */
        }

        if ((srcWidth * (int32_t) scalingCaps->horizontalUpScaleFactorMax) < dstWidth)
        {
            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return FALSE; /* too large */
        }
    }

    if (srcWidth > dstWidth)
    {
        /* Downscaling */
        if (scalingCaps->horizontalDownScaleFactorMax == 1UL)
        {
            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return FALSE; /* no downscaling */
        }

        if ((dstWidth * (int32_t) scalingCaps->horizontalDownScaleFactorMax) < srcWidth)
        {
            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return FALSE; /* too small */
        }
    } /* else: no resize */

    /* Vertical scaling */
    if (srcHeight < dstHeight)
    {
        /* Upscaling */
        if (scalingCaps->verticalUpScaleFactorMax == 1UL)
        {
            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return FALSE; /* no upscaling */
        }

        if ((srcHeight * (int32_t) scalingCaps->verticalUpScaleFactorMax) < dstHeight)
        {
            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return FALSE; /* too large */
        }
    }

    if (srcHeight > dstHeight)
    {
        /* Downscaling */
        if (scalingCaps->verticalDownScaleFactorMax == 1UL)
        {
            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return FALSE; /* no downscaling */
        }

        if ((dstHeight * (int32_t) scalingCaps->verticalDownScaleFactorMax) < srcHeight)
        {
            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return FALSE; /* too small */
        }
    } /* else: no resize */
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return TRUE;
}




static int32_t getPixelFormatIndex(uint32_t pixelFormat)
{
    int32_t indexCount = -1;

    /* Convert CDI/DV3 pixel format to an indexCount  */
    for (indexCount = -1L; pixelFormat != 0UL; indexCount++)
    {
        pixelFormat = pixelFormat >> 1UL;   /* <=> pixelFormat / 2 */
    }

    return indexCount;
}

static int32_t getRuleIndex(uint32_t rule)
{
    int32_t indexCount = -1;

    /* Convert CDI/DV3 pixel format to an indexCount  */
    for (indexCount = -1L; rule != 0UL; indexCount++)
    {
        rule = rule >> 1UL;   /* <=> rule / 2 */
    }

    return indexCount;
}

static BOOLEAN hasFormatConstraintsV1 (DavinciCanvas *srcCanvas,
                                               int32_t XPos,
                                               int32_t YPos,
                                               int32_t width,
                                               int32_t height)
{
    int32_t count;
    int32_t pixelFormat = cdi_getDALOSDPixelFormat();
    DavinciBlitter * blitContext = Blitter_GetCapabilities();
    BOOLEAN hasFormatConstraints = TRUE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    XPos += srcCanvas->driverData->x;
    YPos += srcCanvas->driverData->y;



    /* The only way to create a surface from (contiguous) memory also checks
    * the memory alignments constraints (base address and number of bytes
    * per line) and make sure the surface is mapped.
    * Thus, for a surface created from memory, we don't need to check memory
    * alignment again here. Only check for x and y constraints.
    * For other kind of surfaces, we don't have to check the memory alignments
    * either. Only check for x and y constraints too.
    */

    /* Convert CDI/GFX pixel format to an index in arrays has_xy_constraints and formatconstraints */
    count = getPixelFormatIndex(pixelFormat);

  /* has_xy_constraints [count] and formatconstraints [count] are now valid and set to the pixel format of aSurface */

    /* Is there any x or y constraints? */
    if (blitContext->caps.v1.has_xy_constraints [count] == FALSE)
    {
        hasFormatConstraints = FALSE;
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return hasFormatConstraints; /* No: just return */
    }

    /* Yes: Are they fullfilled? */
    if (((XPos % (int32_t) blitContext->caps.v1.formatconstraints [count].xAlignment) != 0) ||
      ((YPos % (int32_t) blitContext->caps.v1.formatconstraints [count].yAlignment) != 0) ||
      ((width % (int32_t) blitContext->caps.v1.formatconstraints [count].xAlignment) != 0) ||
      ((height % (int32_t) blitContext->caps.v1.formatconstraints [count].yAlignment) != 0))
    {
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return hasFormatConstraints; /* No: no need to check further constraints */
    }

  /* Yes there are */
  hasFormatConstraints = FALSE;
  DBG((CVR_API, MOD_DAL, "Exit \n"));

  return hasFormatConstraints;
}

static int32_t updateBlitterCapability(DavinciBlitter *davinciBlitter)
{
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    davinciBlitter->caps.v1.capsEx.version = BLITTER_CAP_V1;
    davinciBlitter->caps.v1.capsEx.capability = (void*) &davinciBlitter->caps.v1.capsV1;
    davinciBlitter->caps.v1.capsEx.capabilitySize = sizeof (BlitterCapsV1);

    if (ioctl (davinciBlitter->fd, BLITTER_GET_CAPS_EX, &davinciBlitter->caps.v1.capsEx) != CDI_OK)
    {
        DBG((CVR_FTL, MOD_DAL, "BLITTER_GET_CAPS_EX Error : errno = %d\n", errno));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return BLITTER_ERR_CAPS;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return BLITTER_ERR_OK;
}

static int32_t updateBlendAreaOperation(DavinciBlitter *davinciBlitter)
{
    uint32_t countPF = 0,
             countBR = 0,
             srcPixelFormat = 0,
             srcClutPixelFormat = 0,
             blendingRule = 0;
    BlitterOperationCaps operationCaps = {0};

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    /* Update obvious capabilities */
    if ((davinciBlitter->caps.v1.capsV1.operations & BLITTER_OPERATION_BLEND_AREA) == 0UL)
    {
      /* BlendArea operation is not supported */
        for (countBR = 0UL; countBR < DAVINCI_CDI_BLENDING_RULES; countBR++)
        {
            for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT ; countPF++)
            {
                davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].srcFormat = INVALID_FORMAT;  /* All source pixel formats */
                davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].srcClutFormat = INVALID_FORMAT;  /* All source pixel formats */
                davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].blendingRule = INVALID_FORMAT;  /* All blending rules */
                davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].dstFormatsNoGlobalBlending = 0UL;
                davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].dstFormatsGlobalBlending = 0UL;
            }
        }
    }
    else
    {
        /* BlendArea operation is supported: Load once for all its capabilities for all blending rules and pixel formats */
        for (countBR = 0UL; countBR < DAVINCI_CDI_BLENDING_RULES; countBR++)
        {
            blendingRule = 1UL << countBR;
            if ((davinciBlitter->caps.v1.capsV1.blendingRules & blendingRule) == blendingRule)
            {
                for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT ; countPF++)
                {
                    srcPixelFormat = 1UL << countPF;
                    if (srcPixelFormat & PIXEL_FORMAT_CLUT_8)
                    {
                        srcClutPixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED;
                    }
                    else
                    {
                        srcClutPixelFormat = 0UL;
                    }

                    davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].srcFormat     = srcPixelFormat;
                    davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].srcClutFormat = srcClutPixelFormat;
                    davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].blendingRule  = blendingRule;

                    if (((davinciBlitter->caps.v1.capsV1.srcFormats & srcPixelFormat)           == srcPixelFormat) &&
                        ((davinciBlitter->caps.v1.capsV1.clutPixelFormats & srcClutPixelFormat) == srcClutPixelFormat))
                    {
                        operationCaps.operation  = BLITTER_OPERATION_BLEND_AREA;
                        operationCaps.capability = &davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF];
                        if (ioctl (davinciBlitter->fd, BLITTER_GET_OPERATION_CAPS, &operationCaps) != 0)
                        {
                            DBG((CVR_ERR, MOD_DAL, "Get Blend Caps (rule 0x%x - pixel format 0x%x - 0x%x) Error : errno = %d\n",
                                                    blendingRule, srcPixelFormat, srcClutPixelFormat, errno));

                            DBG((CVR_API, MOD_DAL, "Exit \n"));

                            return BLITTER_ERR_CAPS;
                        }
                    }
                    else
                    {
                        davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].dstFormatsNoGlobalBlending = 0UL;
                        davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].dstFormatsGlobalBlending   = 0UL;
                    }
                }
            }
            else
            {
                for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT ; countPF++)
                {
                    srcPixelFormat = 1UL << countPF;
                    srcClutPixelFormat = 0UL;
                    davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].srcFormat = srcPixelFormat;
                    davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].srcClutFormat = srcClutPixelFormat;
                    davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].blendingRule = blendingRule;
                    davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].dstFormatsNoGlobalBlending = 0UL;
                    davinciBlitter->caps.v1.blendAreaCaps [countBR][countPF].dstFormatsGlobalBlending = 0UL;
                }
            }
        }

        DBG((CVR_FRQ,MOD_DAL, "Blend Caps Updated\n"));

    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return BLITTER_ERR_OK;

}

static int32_t updateCopyAreaOperation(DavinciBlitter *davinciBlitter)
{
    uint32_t countPF = 0,
             srcPixelFormat = 0,
             srcClutPixelFormat = 0;
    BlitterOperationCaps operationCaps = {0};
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if ((davinciBlitter->caps.v1.capsV1.operations & BLITTER_OPERATION_COPY_AREA) == 0UL)
    {
        /* CopyArea operation is not supported */
        for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT; countPF++)
        {
            davinciBlitter->caps.v1.copyAreaCaps [countPF].srcFormat                  = INVALID_FORMAT;  /* All source pixel formats */
            davinciBlitter->caps.v1.copyAreaCaps [countPF].srcClutFormat              = INVALID_FORMAT;  /* All source pixel formats */
            davinciBlitter->caps.v1.copyAreaCaps [countPF].dstFormatsNoGlobalBlending = 0UL;
            davinciBlitter->caps.v1.copyAreaCaps [countPF].dstFormatsGlobalBlending   = 0UL;
        }
    }
    else
    {
        /* CopyArea operation is supported: Load once for all its capabilities for all pixel formats */
        for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT; countPF++)
        {
            srcPixelFormat = 1UL << countPF;

            if (srcPixelFormat & PIXEL_FORMAT_CLUT_8)
            {
                srcClutPixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED;
            }
            else
            {
                srcClutPixelFormat = 0UL;
            }


            davinciBlitter->caps.v1.copyAreaCaps [countPF].srcFormat     = srcPixelFormat;
            davinciBlitter->caps.v1.copyAreaCaps [countPF].srcClutFormat = srcClutPixelFormat;

            if (((davinciBlitter->caps.v1.capsV1.srcFormats & srcPixelFormat)           == srcPixelFormat) &&
                ((davinciBlitter->caps.v1.capsV1.clutPixelFormats & srcClutPixelFormat) == srcClutPixelFormat))
            {
                operationCaps.operation  = BLITTER_OPERATION_COPY_AREA;
                operationCaps.capability = &davinciBlitter->caps.v1.copyAreaCaps [countPF];
                if (ioctl (davinciBlitter->fd, BLITTER_GET_OPERATION_CAPS, &operationCaps) != 0)
                {
                    DBG((CVR_ERR, MOD_DAL, "Get Copy Caps (pixel format 0x%x - 0x%x) Error : errno = %d\n",
                                      srcPixelFormat, srcClutPixelFormat, errno));

                    DBG((CVR_API, MOD_DAL, "Exit \n"));
                    return BLITTER_ERR_CAPS;
                }
            }
            else
            {
                davinciBlitter->caps.v1.copyAreaCaps [countPF].dstFormatsNoGlobalBlending = 0UL;
                davinciBlitter->caps.v1.copyAreaCaps [countPF].dstFormatsGlobalBlending   = 0UL;
            }
        }
        DBG((CVR_FRQ, MOD_DAL, "Copy Caps Updated\n"));

    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return BLITTER_ERR_OK;
}

static int32_t updateFillAreaOperation(DavinciBlitter *davinciBlitter)
{
    BlitterOperationCaps operationCaps = {0};

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if ((davinciBlitter->caps.v1.capsV1.operations & BLITTER_OPERATION_FILL_AREA) == 0UL)
    {
        /* FillArea operation is not supported */
        davinciBlitter->caps.v1.fillAreaCaps.dstFormats = 0UL;
    }
    else
    {
        /* FillArea operation is supported: Load once for all its capabilities */
        operationCaps.operation  = BLITTER_OPERATION_FILL_AREA;
        operationCaps.capability = &davinciBlitter->caps.v1.fillAreaCaps;
        if (ioctl (davinciBlitter->fd, BLITTER_GET_OPERATION_CAPS, &operationCaps) != 0)
        {
            DBG((CVR_ERR, MOD_DAL, "Get Fill Caps V1 Error : errno = %d\n", errno));

            DBG((CVR_API, MOD_DAL, "Exit \n"));
            return BLITTER_ERR_CAPS;
        }
        DBG((CVR_FRQ, MOD_DAL, "Fill Caps V1 Updated dstFormats = 0x%x\n", davinciBlitter->caps.v1.fillAreaCaps.dstFormats));

    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return BLITTER_ERR_OK;
}

static int32_t updateResizeAreaOperation(DavinciBlitter *davinciBlitter)
{
    uint32_t countPF = 0,
             srcPixelFormat = 0,
             srcClutPixelFormat = 0;

    BlitterOperationCaps operationCaps = {0};

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if ((davinciBlitter->caps.v1.capsV1.operations & BLITTER_OPERATION_RESIZE_AREA) == 0UL)
    {
        /* ResizeArea operation is not supported */
        for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT; countPF++)
        {
            davinciBlitter->caps.v1.resizeAreaCaps [countPF].srcFormat                                = INVALID_FORMAT;  /* All source pixel formats */
            davinciBlitter->caps.v1.resizeAreaCaps [countPF].srcClutFormat                            = INVALID_FORMAT;  /* All source pixel formats */
            davinciBlitter->caps.v1.resizeAreaCaps [countPF].dstFormatsNoGlobalBlending               = 0UL;
            davinciBlitter->caps.v1.resizeAreaCaps [countPF].dstFormatsGlobalBlending                 = 0UL;
            davinciBlitter->caps.v1.resizeAreaCaps [countPF].scalingCaps.horizontalDownScaleFactorMax = 1UL;
            davinciBlitter->caps.v1.resizeAreaCaps [countPF].scalingCaps.horizontalUpScaleFactorMax   = 1UL;
            davinciBlitter->caps.v1.resizeAreaCaps [countPF].scalingCaps.verticalDownScaleFactorMax   = 1UL;
            davinciBlitter->caps.v1.resizeAreaCaps [countPF].scalingCaps.verticalUpScaleFactorMax     = 1UL;
        }
    }
    else
    {
        /* ResizeArea operation is supported: Load once for all its capabilities for all pixel formats */
        for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT; countPF++)
        {
            srcPixelFormat = 1UL << countPF;

            if (srcPixelFormat & PIXEL_FORMAT_CLUT_8)
            {
                srcClutPixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED;
            }
            else
            {
                srcClutPixelFormat = 0UL;
            }

            davinciBlitter->caps.v1.resizeAreaCaps [countPF].srcFormat     = srcPixelFormat;
            davinciBlitter->caps.v1.resizeAreaCaps [countPF].srcClutFormat = srcClutPixelFormat;

            if (((davinciBlitter->caps.v1.capsV1.srcFormats & srcPixelFormat)           == srcPixelFormat) &&
                ((davinciBlitter->caps.v1.capsV1.clutPixelFormats & srcClutPixelFormat) == srcClutPixelFormat))
            {
                operationCaps.operation  = BLITTER_OPERATION_RESIZE_AREA;
                operationCaps.capability = &davinciBlitter->caps.v1.resizeAreaCaps [countPF];

                if (ioctl (davinciBlitter->fd, BLITTER_GET_OPERATION_CAPS, &operationCaps) != 0)
                {
                    DBG((CVR_ERR, MOD_DAL, "Get Resize Caps (pixel format 0x%x - 0x%x) Error : errno = %d\n",
                                          srcPixelFormat, srcClutPixelFormat, errno));

                    DBG((CVR_API, MOD_DAL, "Exit \n"));

                    return BLITTER_ERR_CAPS;
                }
            }
            else
            {
                davinciBlitter->caps.v1.resizeAreaCaps [countPF].dstFormatsNoGlobalBlending               = 0UL;
                davinciBlitter->caps.v1.resizeAreaCaps [countPF].dstFormatsGlobalBlending                 = 0UL;
                davinciBlitter->caps.v1.resizeAreaCaps [countPF].scalingCaps.horizontalDownScaleFactorMax = 1UL;
                davinciBlitter->caps.v1.resizeAreaCaps [countPF].scalingCaps.horizontalUpScaleFactorMax   = 1UL;
                davinciBlitter->caps.v1.resizeAreaCaps [countPF].scalingCaps.verticalDownScaleFactorMax   = 1UL;
                davinciBlitter->caps.v1.resizeAreaCaps [countPF].scalingCaps.verticalUpScaleFactorMax     = 1UL;
            }
        }

        DBG((CVR_FRQ, MOD_DAL, "Resize Caps Updated\n"));

    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return BLITTER_ERR_OK;
}

static int32_t updateResizeBlendAreaOperation(DavinciBlitter *davinciBlitter)
{
    uint32_t countPF = 0,
         countBR = 0,
         srcPixelFormat = 0,
         blendingRule = 0,
         srcClutPixelFormat = 0;

    BlitterOperationCaps operationCaps = {0};

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if ((davinciBlitter->caps.v1.capsV1.operations & BLITTER_OPERATION_RESIZE_AND_BLEND_AREA) == 0UL)
    {
        /* ResizeAndBlendArea operation is not supported */
        for (countBR = 0UL; countBR < DAVINCI_CDI_BLENDING_RULES ; countBR++)
        {
            for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT; countPF++)
            {
                davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].srcFormat                                = INVALID_FORMAT;  /* All source pixel formats */
                davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].srcClutFormat                            = INVALID_FORMAT;  /* All source pixel formats */
                davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].blendingRule                             = INVALID_FORMAT;  /* All blending rules */
                davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].dstFormatsNoGlobalBlending               = 0UL;
                davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].dstFormatsGlobalBlending                 = 0UL;
                davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.horizontalDownScaleFactorMax = 1UL;
                davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.horizontalUpScaleFactorMax   = 1UL;
                davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.verticalDownScaleFactorMax   = 1UL;
                davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.verticalUpScaleFactorMax     = 1UL;
            }
        }
    }
    else
    {
        /* ResizeAndBlendArea operation is supported: Load once for all its capabilities for all blending rules and pixel formats */
        for (countBR = 0UL; countBR < DAVINCI_CDI_BLENDING_RULES ; countBR++)
        {
            blendingRule = 1UL << countBR;
            if ((davinciBlitter->caps.v1.capsV1.blendingRules & blendingRule) == blendingRule)
            {
                for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT; countPF++)
                {
                    srcPixelFormat = 1UL << countPF;

                    if (srcPixelFormat & PIXEL_FORMAT_CLUT_8)
                    {
                        srcClutPixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED;
                    }
                    else
                    {
                        srcClutPixelFormat = 0UL;
                    }


                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].srcFormat     = srcPixelFormat;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].srcClutFormat = srcClutPixelFormat;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].blendingRule  = blendingRule;

                    if (((davinciBlitter->caps.v1.capsV1.srcFormats & srcPixelFormat)           == srcPixelFormat) &&
                        ((davinciBlitter->caps.v1.capsV1.clutPixelFormats & srcClutPixelFormat) == srcClutPixelFormat))
                    {
                        operationCaps.operation  = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;
                        operationCaps.capability = &davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF];

                        if (ioctl (davinciBlitter->fd, BLITTER_GET_OPERATION_CAPS, &operationCaps) != 0)
                        {
                            DBG((CVR_ERR, MOD_DAL, "Get ResizeAndBlend Caps (rule 0x%x - pixel format 0x%x - 0x%x) Error : errno = %d\n",
                                      blendingRule, srcPixelFormat, srcClutPixelFormat, errno));

                            DBG((CVR_API, MOD_DAL, "Exit \n"));
                            return BLITTER_ERR_CAPS;
                        }
                    }
                    else
                    {
                        davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].dstFormatsNoGlobalBlending               = 0UL;
                        davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].dstFormatsGlobalBlending                 = 0UL;
                        davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.horizontalDownScaleFactorMax = 1UL;
                        davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.horizontalUpScaleFactorMax   = 1UL;
                        davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.verticalDownScaleFactorMax   = 1UL;
                        davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.verticalUpScaleFactorMax     = 1UL;
                    }
                }
            }
            else
            {
                for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT; countPF++)
                {
                    srcPixelFormat = 1UL << countPF;

                    if (srcPixelFormat & PIXEL_FORMAT_CLUT_8)
                    {
                        srcClutPixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED;
                    }
                    else
                    {
                        srcClutPixelFormat = 0UL;
                    }


                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].srcFormat                                = srcPixelFormat;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].srcClutFormat                            = srcClutPixelFormat;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].blendingRule                             = blendingRule;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].dstFormatsNoGlobalBlending               = 0UL;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].dstFormatsGlobalBlending                 = 0UL;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.horizontalDownScaleFactorMax = 1UL;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.horizontalUpScaleFactorMax   = 1UL;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.verticalDownScaleFactorMax   = 1UL;
                    davinciBlitter->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps.verticalUpScaleFactorMax     = 1UL;
                }
            }
        }

        DBG((CVR_FRQ, MOD_DAL, "ResizeAndBlend Caps Updated\n"));

    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return BLITTER_ERR_OK;
}

static int32_t updateShadeAreaOperation(DavinciBlitter *davinciBlitter)
{
    uint32_t countBR = 0,
            blendingRule = 0;

    BlitterOperationCaps operationCaps = {0};
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if ((davinciBlitter->caps.v1.capsV1.operations & BLITTER_OPERATION_SHADE_AREA) == 0UL)
    {
        /* ShadeArea operation is not supported */
        for (countBR = 0UL; countBR < DAVINCI_CDI_BLENDING_RULES ; countBR++)
        {
            davinciBlitter->caps.v1.shadeAreaCaps [countBR].blendingRule = INVALID_FORMAT;  /* All blending rules */
            davinciBlitter->caps.v1.shadeAreaCaps [countBR].dstFormats   = 0UL;
        }
    }
    else
    {
        /* ShadeArea operation is supported: Load once for all its capabilities for all blending rules */
        for (countBR = 0UL; countBR < DAVINCI_CDI_BLENDING_RULES ; countBR++)
        {
            blendingRule = 1UL << countBR;

            davinciBlitter->caps.v1.shadeAreaCaps [countBR].blendingRule = blendingRule;
            if ((davinciBlitter->caps.v1.capsV1.blendingRules & blendingRule) == blendingRule)
            {
                operationCaps.operation = BLITTER_OPERATION_SHADE_AREA;
                operationCaps.capability = &davinciBlitter->caps.v1.shadeAreaCaps [countBR];

                if (ioctl (davinciBlitter->fd, BLITTER_GET_OPERATION_CAPS, &operationCaps) != 0)
                {
                    DBG((CVR_ERR, MOD_DAL, "Get Shade Caps (blending rule 0x%x) Error : errno = %d\n", blendingRule, errno));
                    DBG((CVR_API, MOD_DAL, "Exit \n"));
                    return BLITTER_ERR_CAPS;
                }
            }
            else
            {
                davinciBlitter->caps.v1.shadeAreaCaps [countBR].dstFormats   = 0UL;
            }
        }
        DBG((CVR_FRQ, MOD_DAL, "Shade Caps Updated\n"));
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return BLITTER_ERR_OK;
}

static int32_t update2SrcResizeBlendAreaOperation(DavinciBlitter *davinciBlitter)
{
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if ((davinciBlitter->caps.v1.capsV1.operations & BLITTER_OPERATION_2SRC_RESIZE_AND_BLEND_AREA) == 0UL)
    {
        /* 2SrcResizeAndBlendArea operation is not supported */
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.src1Format = INVALID_FORMAT;  /* All source pixel formats */
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.src1ClutFormat = INVALID_FORMAT;  /* All source pixel formats */
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.src1Format = INVALID_FORMAT;  /* All source pixel formats */
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.src1ClutFormat = INVALID_FORMAT;  /* All source pixel formats */
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.blendingRule = INVALID_FORMAT;  /* All blending rules */
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.dstFormatsNoGlobalBlending = 0UL;
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.dstFormatsGlobalBlending = 0UL;
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.scalingCaps.horizontalDownScaleFactorMax = 1UL;
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.scalingCaps.horizontalUpScaleFactorMax = 1UL;
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.scalingCaps.verticalDownScaleFactorMax = 1UL;
        davinciBlitter->caps.v1.twoSrcResizeAndBlendAreaCaps.scalingCaps.verticalUpScaleFactorMax = 1UL;
        davinciBlitter->caps.v1.twosrcresizeandblendcapsStatus = ERR_DAVINCI_OK;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return BLITTER_ERR_OK;

}

static int32_t update2SrcShadeResizeBlendAreaOperation(DavinciBlitter *davinciBlitter)
{
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if ((davinciBlitter->caps.v1.capsV1.operations & BLITTER_OPERATION_2SRC_SHADE_RESIZE_AND_BLEND_AREA) == 0UL)
    {
        /* 2SrcShadeResizeAndBlendArea operation is not supported */
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.src1Format = INVALID_FORMAT;  /* All source pixel formats */
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.src1ClutFormat = INVALID_FORMAT;  /* All source pixel formats */
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.src1Format = INVALID_FORMAT;  /* All source pixel formats */
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.src1ClutFormat = INVALID_FORMAT;  /* All source pixel formats */
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.blendingRule = INVALID_FORMAT;  /* All blending rules */
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.dstFormatsNoGlobalBlending = 0UL;
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.dstFormatsGlobalBlending = 0UL;
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.scalingCaps.horizontalDownScaleFactorMax = 1UL;
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.scalingCaps.horizontalUpScaleFactorMax = 1UL;
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.scalingCaps.verticalDownScaleFactorMax = 1UL;
        davinciBlitter->caps.v1.twoSrcShadeResizeAndBlendAreaCaps.scalingCaps.verticalUpScaleFactorMax = 1UL;
        davinciBlitter->caps.v1.twosrcshaderesizeandblendcapsStatus = ERR_DAVINCI_OK;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return BLITTER_ERR_OK;

}

static int32_t getFormatConstraint(DavinciBlitter * davinciBlitter)
{
    uint32_t countPF = 0,
            srcPixelFormat = 0,
            srcClutPixelFormat = 0;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    /* Format constraints: Load them once for all (only for the supported pixel formats) */
    for (countPF = 0UL; countPF < DAVINCI_MAX_PIXEL_FORMAT; countPF++)
    {
        srcPixelFormat = 1UL << countPF;

        if (srcPixelFormat & PIXEL_FORMAT_CLUT_8)
        {
            srcClutPixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED;
        }
        else
        {
            srcClutPixelFormat = 0UL;
        }

        davinciBlitter->caps.v1.formatconstraints [countPF].srcFormat = srcPixelFormat;
        if ((davinciBlitter->caps.v1.capsV1.srcFormats & srcPixelFormat) == srcPixelFormat)
        {
            if (ioctl (davinciBlitter->fd, BLITTER_GET_FORMAT_CONSTRAINTS, &davinciBlitter->caps.v1.formatconstraints [countPF]) != 0)
            {
                DBG((CVR_FRQ, MOD_DAL, "Get Format Constraints (pixel format 0x%x) Error : errno = %d\n", srcPixelFormat, errno));

                DBG((CVR_API, MOD_DAL, "Exit \n"));
                return BLITTER_ERR_CAPS;
            }
            else
            {
                davinciBlitter->caps.v1.has_xy_constraints [countPF] = ((davinciBlitter->caps.v1.formatconstraints [countPF].xAlignment != 1UL) ||
                                                                   (davinciBlitter->caps.v1.formatconstraints [countPF].yAlignment != 1UL));
            }
        }
        else
        {
            davinciBlitter->caps.v1.formatconstraints [countPF].xAlignment = INVALID_FORMAT;
            davinciBlitter->caps.v1.formatconstraints [countPF].yAlignment = INVALID_FORMAT;
            davinciBlitter->caps.v1.formatconstraints [countPF].baseAlignment = INVALID_FORMAT;
            davinciBlitter->caps.v1.formatconstraints [countPF].numBytesPerLineAlignment = INVALID_FORMAT;

            davinciBlitter->caps.v1.has_xy_constraints [countPF] = TRUE;
        }
        DBG((CVR_FRQ, MOD_DAL, "Blitter alignment for pixel format %d = 0x%x: x = %d, y = %d, base = %d, nbBytesPerLine = %d\n",
                        davinciBlitter->caps.v1.formatconstraints [countPF].srcFormat, davinciBlitter->caps.v1.formatconstraints [countPF].srcFormat,
                        davinciBlitter->caps.v1.formatconstraints [countPF].xAlignment, davinciBlitter->caps.v1.formatconstraints [countPF].yAlignment,
                        davinciBlitter->caps.v1.formatconstraints [countPF].baseAlignment, davinciBlitter->caps.v1.formatconstraints [countPF].numBytesPerLineAlignment));

    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return BLITTER_ERR_OK;
}


/* Assume that isSupported has been set to FALSE prior to the call */
BOOLEAN Blitter_IsFormatSupportedV1 (uint32_t pixelFormat, uint32_t clutPixelFormat)
{
    DavinciBlitter * blitContext = Blitter_GetCapabilities();
    BOOLEAN isSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if ((blitContext->caps.v1.capsV1.srcFormats & pixelFormat) == pixelFormat)
    {
        isSupported = TRUE;
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isSupported;
}

BOOLEAN Blitter_IsFillSupportedV1 (uint32_t pixelFormat)
{
    DavinciBlitter * blitContext = Blitter_GetCapabilities();
    BOOLEAN isOpSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if ((blitContext->caps.v1.fillAreaCaps.dstFormats & pixelFormat) == pixelFormat)
    {
        isOpSupported = TRUE;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}


BOOLEAN Blitter_IsCopyOpSupportedV1 ( uint32_t srcPixelFormat,
                                      uint32_t srcClutPixelFormat,
                                      uint32_t dstPixelFormat,
                                      BOOLEAN* isGlobalBlendingSupported)
{
    int32_t count = 0;
    DavinciBlitter * blitContext = Blitter_GetCapabilities();
    BOOLEAN isOpSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    count = getPixelFormatIndex(srcPixelFormat);

    if ((blitContext->caps.v1.copyAreaCaps [count].dstFormatsGlobalBlending & dstPixelFormat) == dstPixelFormat)
    {
        *isGlobalBlendingSupported = TRUE;
        isOpSupported = TRUE;
    }
    else if ((blitContext->caps.v1.copyAreaCaps [count].dstFormatsNoGlobalBlending & dstPixelFormat) == dstPixelFormat)
    {
        isOpSupported = TRUE;
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}

BOOLEAN Blitter_IsResizeOpSupportedV1 (  uint32_t srcPixelFormat,
                                         uint32_t srcClutPixelFormat,
                                         uint32_t dstPixelFormat,
                                         BOOLEAN* isGlobalBlendingSupported)
{
    DavinciBlitter * blitContext = Blitter_GetCapabilities();
    int32_t count = 0;
    BOOLEAN isOpSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    count = getPixelFormatIndex(srcPixelFormat);

    if ((blitContext->caps.v1.resizeAreaCaps [count].dstFormatsGlobalBlending & dstPixelFormat) == dstPixelFormat)
    {
        *isGlobalBlendingSupported = TRUE;
        isOpSupported = TRUE;
    }
    else if ((blitContext->caps.v1.resizeAreaCaps [count].dstFormatsNoGlobalBlending & dstPixelFormat) == dstPixelFormat)
    {
        isOpSupported = TRUE;
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}

BOOLEAN Blitter_IsBlendSupportedV1(uint32_t srcPixelFormat,
                                   uint32_t internalCDIClutFormat,  /* We only support that GFXClutFormat */
                                   uint32_t dstPixelFormat,
                                   uint32_t rule,
                                   BOOLEAN *isGlobalBlendingSupported)
{
    int32_t countBR = 0, countPF = 0;
    DavinciBlitter * blitContext = Blitter_GetCapabilities();
    BOOLEAN isOpSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    countPF = getPixelFormatIndex(srcPixelFormat);
    countBR = getRuleIndex(rule);








    if ((blitContext->caps.v1.blendAreaCaps [countBR][countPF].dstFormatsGlobalBlending & dstPixelFormat) == dstPixelFormat)
    {
        *isGlobalBlendingSupported = TRUE;
        isOpSupported = TRUE;
    }
    else if ((blitContext->caps.v1.blendAreaCaps [countBR][countPF].dstFormatsNoGlobalBlending & dstPixelFormat) == dstPixelFormat)
    {
        isOpSupported = TRUE;
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}


BOOLEAN Blitter_IsShadeOpSupportedV1 (uint32_t pixelFormat)
{
    DavinciBlitter * blitContext = Blitter_GetCapabilities();
    int32_t countPF = 0;
    BOOLEAN isOpSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    countPF = getPixelFormatIndex(pixelFormat);

    if ((blitContext->caps.v1.shadeAreaCaps [countPF].dstFormats & pixelFormat) == pixelFormat)
    {
        isOpSupported = TRUE;
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}

int32_t Blitter_GetFormatConstraintsV1 (uint32_t pixelFormat,
                                        int32_t count,
                                        uint32_t* XAlignment,
                                        uint32_t* YAlignment,
                                        uint32_t* baseAlignment,
                                        uint32_t* bytesPerLine)
{
    DavinciBlitter * blitContext = Blitter_GetCapabilities();

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    /* formatconstraints [count] is now valid and set to the pixel format pixelFormat */
    *XAlignment = blitContext->caps.v1.formatconstraints [count].xAlignment;
    *YAlignment = blitContext->caps.v1.formatconstraints [count].yAlignment;
    *baseAlignment = blitContext->caps.v1.formatconstraints [count].baseAlignment;
    *bytesPerLine = blitContext->caps.v1.formatconstraints [count].numBytesPerLineAlignment;

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return BLITTER_ERR_OK;
}

BOOLEAN Blitter_IsResizeAndBlendSupportedV1 (uint32_t srcPixelFormat,
                                             uint32_t srcClutPixelFormat,
                                             uint32_t dstPixelFormat,
                                             uint32_t rule,
                                             BOOLEAN* isGlobalBlendingSupported)
{
    int32_t countPF = 0, countBR = 0;
    DavinciBlitter * blitContext = Blitter_GetCapabilities();
    BOOLEAN isOpSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    countPF = getPixelFormatIndex(srcPixelFormat);
    countBR = getRuleIndex(rule);









    if ((blitContext->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].dstFormatsGlobalBlending & dstPixelFormat) == dstPixelFormat)
    {
        *isGlobalBlendingSupported = TRUE;
        isOpSupported = TRUE;
    }
    else if ((blitContext->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].dstFormatsNoGlobalBlending & dstPixelFormat) == dstPixelFormat)
    {
        isOpSupported = TRUE;
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}

BOOLEAN Blitter_CheckBlendAreaOperationV1 (DavinciCanvas *srcCanvas,
                                           int32_t srcX, int32_t srcY,
                                           int32_t srcWidth, int32_t srcHeight,
                                           DavinciCanvas *dstCanvas,
                                           int32_t dstX, int32_t dstY,
                                           uint32_t rule, uint8_t globalBlending)
{
    BOOLEAN isGlobalBlending = FALSE,
            hasFormatConstraints = FALSE,
            isSupported = FALSE;
    int32_t pixelFormat = cdi_getDALOSDPixelFormat();

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    isSupported = Blitter_IsBlendSupportedV1 (pixelFormat, 0, pixelFormat,
                                        rule, &isGlobalBlending);
    if (isSupported == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "BlendArea operation not supported for src pixel format = 0x%x to dst pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat(), GenUtil_GetSystemPixelFormat()));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }

    if ((isGlobalBlending == FALSE) && (globalBlending != 0xFF))
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "BlendArea operation not supported for src pixel format = 0x%x to dst pixel format = 0x%x with blend factor = %d\n", GenUtil_GetSystemPixelFormat(), GenUtil_GetSystemPixelFormat(), globalBlending));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }

    hasFormatConstraints = hasFormatConstraintsV1 (srcCanvas, srcX, srcY, srcWidth, srcHeight);
    if (hasFormatConstraints != FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Source alignment constraints not supported for pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat()));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isSupported;
    }

    hasFormatConstraints = hasFormatConstraintsV1 (dstCanvas, dstX, dstY, srcWidth, srcHeight);

    if (hasFormatConstraints != FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_FTL, MOD_DAL, "Destination alignment constraints not supported\n"));
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isSupported;
}

BOOLEAN Blitter_CheckCopyAreaOperationV1 (DavinciCanvas *srcCanvas,
                                          int32_t srcX, int32_t srcY,
                                          int32_t srcW, int32_t srcH,
                                          DavinciCanvas *dstCanvas,
                                          int32_t dstX, int32_t dstY,
                                          uint8_t globalBlending)
{
    BOOLEAN isGlobalBlending = FALSE,
            hasFormatConstraints = FALSE;
    int32_t pixelFormat = cdi_getDALOSDPixelFormat();
    BOOLEAN isSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    isSupported = Blitter_IsCopyOpSupportedV1 (pixelFormat, 0, pixelFormat, &isGlobalBlending);
    if (isSupported == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "CopyArea operation not supported for src pixel format = 0x%x to dst pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat(), GenUtil_GetSystemPixelFormat()));

        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }

    if ((isGlobalBlending == FALSE) && (globalBlending != ALPHA_MAX))
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "CopyArea operation not supported for src pixel format = 0x%x to dst pixel format = 0x%x with blend factor = %d\n", GenUtil_GetSystemPixelFormat(), GenUtil_GetSystemPixelFormat(), globalBlending));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }


    hasFormatConstraints = hasFormatConstraintsV1 (srcCanvas, srcX, srcY, srcW, srcH);
    if (hasFormatConstraints != FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Source alignment constraints not supported for src pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat()));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }
    hasFormatConstraints = hasFormatConstraintsV1 (dstCanvas, dstX, dstY, srcW, srcH);

    if (hasFormatConstraints != FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Destination alignment constraints not supported\n"));

        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isSupported;
}

BOOLEAN Blitter_CheckFillOperationV1 (DavinciCanvas *srcCanvas,
                                      int32_t XPos, int32_t YPos,
                                      int32_t width, int32_t height)
{
    BOOLEAN isOpSupported = FALSE;
    BOOLEAN hasFormatConstraints = FALSE;
    int32_t pixelFormat = cdi_getDALOSDPixelFormat();


    DBG((CVR_API, MOD_DAL, "Enter \n"));

    isOpSupported = Blitter_IsFillSupportedV1(pixelFormat);

    if (isOpSupported == TRUE)
    {
        hasFormatConstraints = hasFormatConstraintsV1 (srcCanvas, XPos, YPos, width, height);

        if (hasFormatConstraints != FALSE)
        {
            isOpSupported = FALSE;
            DBG((CVR_ERR, MOD_DAL, "Alignment constraints not supported for pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat()));
        }
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}

BOOLEAN Blitter_CheckResizeAreaOperationV1  (DavinciCanvas *srcCanvas,
                                            int32_t srcX, int32_t srcY,
                                            int32_t srcWidth, int32_t srcHeight,
                                            DavinciCanvas *dstCanvas,
                                            int32_t dstX, int32_t dstY,
                                            int32_t dstWidth, int32_t dstHeight,
                                            uint8_t globalBlending)
{
    BOOLEAN isGlobalBlending = FALSE,
            hasFormatConstraints = FALSE;
    BOOLEAN isSupported = 0;
    int32_t count = 0;
    int32_t pixelFormat = cdi_getDALOSDPixelFormat();
    DavinciBlitter * blitContext = Blitter_GetCapabilities();

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    isSupported = Blitter_IsResizeOpSupportedV1(pixelFormat, 0,
                                         pixelFormat, &isGlobalBlending);
    if (isSupported == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "Resize operation not supported for src pixel format = 0x%x to dst pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat(), GenUtil_GetSystemPixelFormat()));

        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }

    if ((isGlobalBlending == FALSE) && (globalBlending != 0xFFU))
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "ResizeArea operation not supported for src pixel format = 0x%x to dst pixel format = 0x%x with blend factor = %d\n", GenUtil_GetSystemPixelFormat(), GenUtil_GetSystemPixelFormat(), globalBlending));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }


    hasFormatConstraints = hasFormatConstraintsV1 (srcCanvas, srcX, srcY, srcWidth, srcHeight);
    if (hasFormatConstraints != FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Source alignment constraints not supported for pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat()));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }

    hasFormatConstraints = hasFormatConstraintsV1 (dstCanvas, dstX, dstY, dstWidth, dstHeight);
    if (hasFormatConstraints != FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Destination alignment constraints not supported\n"));

        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isSupported;
    }

    count = getPixelFormatIndex(pixelFormat);

    isSupported = isScalingPossible (&blitContext->caps.v1.resizeAreaCaps [count].scalingCaps,
                                 srcWidth, srcHeight, dstWidth, dstHeight);
    if (isSupported == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "Resize operation not supported: %dx%d to %dx%d", srcWidth, srcHeight, dstWidth, dstHeight));
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isSupported;
}

BOOLEAN Blitter_CheckResizeAndBlendAreaOperationV1 (DavinciCanvas *srcCanvas,
                                                    int32_t srcX, int32_t srcY,
                                                    int32_t srcWidth, int32_t srcHeight,
                                                    DavinciCanvas *dstCanvas,
                                                    int32_t dstX, int32_t dstY,
                                                    int32_t dstWidth, int32_t dstHeight,
                                                    uint32_t rule, uint8_t globalBlending)
{
    BOOLEAN isGlobalBlending = FALSE,
            hasFormatConstraints = FALSE,
            isOpSupported = FALSE;
    int32_t countBR = 0, countPF = 0, pixelFormat = cdi_getDALOSDPixelFormat();
    DavinciBlitter * blitContext = Blitter_GetCapabilities();

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    isOpSupported = Blitter_IsResizeAndBlendSupportedV1 (pixelFormat, 0, pixelFormat,
                                                  rule, &isGlobalBlending);
    if (isOpSupported == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "ResizeAndBlendArea operation not supported for src pixel format = 0x%x to dst pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat(), GenUtil_GetSystemPixelFormat()));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    if ((isGlobalBlending == FALSE) && (globalBlending != 0xFFU))
    {
        isOpSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "ResizeAndBlendArea operation not supported for src pixel format = 0x%x to dst pixel format = 0x%x with blend factor = %d\n", GenUtil_GetSystemPixelFormat(), GenUtil_GetSystemPixelFormat(), globalBlending));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isOpSupported;
    }


    hasFormatConstraints = hasFormatConstraintsV1 (srcCanvas, srcX, srcY, srcWidth, srcHeight);

    if (hasFormatConstraints != FALSE)
    {
        isOpSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Source alignment constraints not supported for pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat()));

        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isOpSupported;
    }

    hasFormatConstraints = hasFormatConstraintsV1 (dstCanvas, dstX, dstY, dstWidth, dstHeight);

    if (hasFormatConstraints != FALSE)
    {
        isOpSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Destination alignment constraints not supported\n"));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    countBR = getRuleIndex (rule);
    countPF = getPixelFormatIndex(pixelFormat);









    isOpSupported = isScalingPossible (&blitContext->caps.v1.resizeAndBlendAreaCaps [countBR][countPF].scalingCaps,
                                                 srcWidth, srcHeight, dstWidth, dstHeight);
    if (isOpSupported == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "ResizeAndBlend operation not supported: %dx%d to %dx%d", srcWidth, srcHeight, dstWidth, dstHeight));

        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}


BOOLEAN Blitter_CheckShadeAreaOperationV1  (DavinciCanvas *srcCanvas,
                                           int32_t XPos, int32_t YPos,
                                           int32_t width, int32_t height,
                                           uint32_t rule)
{
    BOOLEAN hasFormatConstraints = FALSE,
            isSupported = FALSE;
    int32_t count = 0, pixelFormat = cdi_getDALOSDPixelFormat();


    DBG((CVR_API, MOD_DAL, "Enter \n"));

    count = getRuleIndex(rule);

    isSupported = Blitter_IsShadeOpSupportedV1(pixelFormat);

    if(isSupported == TRUE)
    {
        hasFormatConstraints = hasFormatConstraintsV1 (srcCanvas, XPos, YPos, width, height);
        if (hasFormatConstraints != FALSE)
        {
            isSupported = FALSE;
            DBG((CVR_ERR, MOD_DAL, "Alignment constraints not supported for pixel format = 0x%x\n", GenUtil_GetSystemPixelFormat()));
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "ShadeArea operation not supported for pixel format and blending rule = 0x%x\n", GenUtil_GetSystemPixelFormat(), rule));
    }

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isSupported;
}


int32_t Blitter_UpdateBlitterCapsV1(DavinciBlitter *dvblit)
{
    int32_t status = BLITTER_ERR_OK;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    status = updateBlitterCapability(dvblit);

    updateFillAreaOperation(dvblit);

    updateCopyAreaOperation(dvblit);

    updateResizeAreaOperation(dvblit);

    updateShadeAreaOperation(dvblit);

    updateBlendAreaOperation(dvblit);

    updateResizeBlendAreaOperation(dvblit);

    update2SrcResizeBlendAreaOperation(dvblit);

    update2SrcShadeResizeBlendAreaOperation(dvblit);

    getFormatConstraint(dvblit);

    DBG((CVR_FRQ, MOD_DAL, "Blitter Caps V1 updated\n"));

    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;

}

BOOLEAN Blitter_IsScalingSupportedV1(uint8_t srcPixelFormat, int32_t srcWidth, 
                                         int32_t srcHeight,uint8_t dstPixelFormat,  
                                         int32_t dstWidth, int32_t dstHeight)
{
    BOOLEAN isGlobalBlending = FALSE;
    BOOLEAN isSupported = 0;
    int32_t count = 0;
    
    int32_t srcDALPixelFormat = getDALPixelFormat(srcPixelFormat);
    int32_t dstDALPixelFormat = getDALPixelFormat(dstPixelFormat);
    DavinciBlitter * blitContext = Blitter_GetCapabilities();

    DBG((CVR_API, MOD_DAL, "Enter"));

    isSupported = Blitter_IsResizeOpSupportedV1(srcDALPixelFormat, 0, dstDALPixelFormat, &isGlobalBlending);
    if(isSupported == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "Resize operation not supported for src pixel format = 0x%x to dst pixel format = 0x%x", 
                  srcDALPixelFormat, dstDALPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit "));
        return isSupported;
    }

    count = getPixelFormatIndex(dstDALPixelFormat);

    isSupported = isScalingPossible (&blitContext->caps.v1.resizeAreaCaps [count].scalingCaps,
                                 srcWidth, srcHeight, dstWidth, dstHeight);
    if(isSupported == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "Resize operation not supported: %dx%d to %dx%d", srcWidth, srcHeight, dstWidth, dstHeight));
    }
    DBG((CVR_API, MOD_DAL, "Exitn"));

    return isSupported;
}







