#include <string.h> /*memset*/
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/
#include <errno.h> /*Required for real function*/
#include <blitter.h>
#include "davincidebug.h" /*GRAPHICS_CDI_DEBUG_OUTPUT*/
#include <surface.h>
#include "cdi_config.h"
#include "cdi.h" /*CDI_OK*/
#include "cdi_init.h"
#include "cdi_blitter.h" /*BLITTER PRTOTYPE*/
#include "blitter_hw_int.h"
#include "cdi_blitter_cap_v1.h"
#include "blit_init.h"
#include "davinci_profiling.h"
#include "blit_list.h"

PROFILING_EXTERN_BLITLOCK_TIME_VARIABLE;

#ifdef GRAPHICS_DEBUG_USE_PRINTF
static printOps(BlitterOperationList *opList);
#endif

int32_t Blitter_FillOperation (DavinciCanvas *srcCanvas, int32_t XPos,
                      int32_t YPos, int32_t width, int32_t height, uint32_t color)
{
    int32_t status = BLITTER_ERR_NOT_SUPPORTED;
    BOOLEAN isSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter"));

    Blitter_APILock(0);

    /*Hardware Blitter support checking*/

    isSupported = Blitter_IsBlitterSupported();

    if(davinci_isValidPixelFormat(GenUtil_GetSystemPixelFormat()) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "pixel format = 0x%x is not valid", GenUtil_GetSystemPixelFormat()));
        DBG((CVR_API, MOD_DAL, "Exit "));
        Blitter_APIUnLock();
        return Blitter_Convert2CDIErrorCode(BLITTER_ERR_INVALID_PIXEL_FORMAT);
    }

    DBG((CVR_FRQ, MOD_DAL, "Fill : XYWH=[%d %d %d %d]\n", XPos, YPos, width, height));

    if(isSupported == TRUE)
    {
        isSupported = FALSE;
        /*Check: Is operation supported*/
        if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
        {
            isSupported = Blitter_CheckFillOperationV1(srcCanvas, XPos, YPos, width, height);
        }

        if(isSupported == TRUE)
        {
            status = BlitterHW_FillArea(srcCanvas, XPos, YPos, width, height, color);
            status = Blitter_Convert2CDIErrorCode(status);
        }
    }

    if (isSupported == FALSE)
    {
        status = BlitterSW_FillArea_32axxx(srcCanvas, XPos, YPos, width, height, color);
    }

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return status;
}

/*-----------------------------------------------------------------------------*/
int32_t Blitter_CopyOperation (DavinciCanvas *srcCanvas,
                               int32_t srcX, int32_t srcY,
                               int32_t srcWidth, int32_t srcHeight,
                               DavinciCanvas *dstCanvas,
                               int32_t dstX, int32_t dstY)
{
    int32_t status = BLITTER_ERR_NOT_SUPPORTED;
    BOOLEAN isSupported = FALSE;

    uint8_t globalAlpha = 0xFF; /*TODO: To get it from blitter*/
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    Blitter_APILock(0);

    isSupported = Blitter_IsBlitterSupported();

    /* TODO: Check for source and dest pixel format */
    if(davinci_isValidPixelFormat(GenUtil_GetSystemPixelFormat()) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "pixel format = 0x%x is not valid\n", GenUtil_GetSystemPixelFormat()));

        DBG((CVR_API, MOD_DAL, "Exit \n"));
        Blitter_APIUnLock();

        return Blitter_Convert2CDIErrorCode(BLITTER_ERR_INVALID_PIXEL_FORMAT);
    }


    if(isSupported == TRUE)
    {
        isSupported = FALSE;
        if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
        {
            isSupported = Blitter_CheckCopyAreaOperationV1(srcCanvas, srcX, srcY,
                                                        srcWidth, srcHeight, dstCanvas,
                                                        dstX, dstY, globalAlpha/*TODO : set the capability*/);
        }

        if(isSupported == TRUE)
        {
            status = BlitterHW_CopyArea(srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, globalAlpha/*TODO : set the capability*/);
            status = Blitter_Convert2CDIErrorCode(status);
        }
    }

    if (isSupported == FALSE)
    {
        status = BlitterSW_CopyOperation (srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, globalAlpha, 0);
    }


    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t Blitter_ResizeOperation ( DavinciCanvas *srcCanvas,
                                  int32_t srcX, int32_t srcY,
                                  int32_t srcWidth, int32_t srcHeight,
                                  DavinciCanvas *dstCanvas,
                                  int32_t dstX, int32_t dstY,
                                  int32_t dstWidth, int32_t dstHeight)
{
    int32_t status = BLITTER_ERR_NOT_SUPPORTED;
    BOOLEAN isSupported = FALSE;
    uint8_t globalAlpha = 0xFF; /*TODO: get it from global alpha*/
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    Blitter_APILock(0);

    isSupported = Blitter_IsBlitterSupported();

    /* TODO: Check for source and dest pixel format */

    if(davinci_isValidPixelFormat(GenUtil_GetSystemPixelFormat()) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "pixel format = 0x%x is not valid\n", GenUtil_GetSystemPixelFormat()));

        DBG((CVR_API, MOD_DAL, "Exit \n"));
        Blitter_APIUnLock();
        return Blitter_Convert2CDIErrorCode(BLITTER_ERR_INVALID_PIXEL_FORMAT);
    }

    if(isSupported == TRUE)
    {
        isSupported = FALSE;
        if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
        {
            isSupported = Blitter_CheckResizeAreaOperationV1 (srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, dstWidth, dstHeight, globalAlpha);
        }

        if(isSupported == TRUE)
        {
            status = BlitterHW_ResizeArea(srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, dstWidth, dstHeight, globalAlpha);
            status = Blitter_Convert2CDIErrorCode(status);
        }
    }

    if (isSupported == FALSE)
    {
        status = BlitterSW_ResizeOperation(srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, dstWidth, dstHeight, globalAlpha, 0);
    }

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}


int32_t Blitter_ShadeOperation (DavinciCanvas *srcCanvas,
                                int32_t XPos, int32_t YPos,
                                int32_t width, int32_t height,
                                uint32_t color, davinci_AlphaBlendRule rule)
{
    int32_t status = BLITTER_ERR_NOT_SUPPORTED;
    BOOLEAN isSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    Blitter_APILock(0);

    isSupported = Blitter_IsBlitterSupported();

    /* TODO: Check for source and dest pixel format */

    if(davinci_isValidPixelFormat(GenUtil_GetSystemPixelFormat()) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "pixel format = 0x%x is not valid\n", GenUtil_GetSystemPixelFormat()));


        DBG((CVR_API, MOD_DAL, "Exit \n"));
        Blitter_APIUnLock();
        return Blitter_Convert2CDIErrorCode(BLITTER_ERR_INVALID_PIXEL_FORMAT);
    }


    if(davinci_IsRuleValid(rule) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Blend Rule = 0x%x is not valid\n", rule));
    }

    if(isSupported == TRUE)
    {
        isSupported = FALSE;

        if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
        {
            isSupported = Blitter_CheckShadeAreaOperationV1 (srcCanvas, XPos, YPos, width, height, rule);
        }

        if(isSupported == TRUE)
        {
            status = BlitterHW_ShadeArea(srcCanvas, XPos, YPos, width, height, color, rule);

            status = Blitter_Convert2CDIErrorCode(status);
        }
    }

    if (isSupported == FALSE)
    {
        status = BlitterSW_ShadeArea(srcCanvas, XPos, YPos, width, height, color, rule);
    }

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}


/*-----------------------------------------------------------------------------*/
int32_t Blitter_BlendOperation (DavinciCanvas *srcCanvas,
                                int32_t srcX, int32_t srcY,
                                int32_t srcWidth, int32_t srcHeight,
                                DavinciCanvas *dstCanvas,
                                int32_t dstX, int32_t dstY,
                                davinci_AlphaBlendRule rule, uint8_t globalAlpha)
{
    int32_t status = BLITTER_ERR_NOT_SUPPORTED;
    BOOLEAN isSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    Blitter_APILock(0);

    isSupported = Blitter_IsBlitterSupported();

    /* TODO: Check for source and dest pixel format */
    if(davinci_isValidPixelFormat(GenUtil_GetSystemPixelFormat()) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "pixel format = 0x%x is not valid\n", GenUtil_GetSystemPixelFormat()));


        DBG((CVR_API, MOD_DAL, "Exit \n"));
        Blitter_APIUnLock();
        return Blitter_Convert2CDIErrorCode(BLITTER_ERR_INVALID_PIXEL_FORMAT);
    }


    if(davinci_IsRuleValid(rule) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Blend Rule = 0x%x is not valid\n", rule));
    }

    if(isSupported == TRUE)
    {
        isSupported = FALSE;
        if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
        {
            isSupported = Blitter_CheckBlendAreaOperationV1(srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, rule, globalAlpha);
        }

        if(isSupported == TRUE)
        {
            status = BlitterHW_BlendArea(srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, rule, globalAlpha);
            status = Blitter_Convert2CDIErrorCode(status);
        }
    }

    if (isSupported == FALSE)
    {
        status = BlitterSW_BlendOperation(srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, globalAlpha, 0);
    }

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}


int32_t Blitter_ResizeAndBlendOperation (DavinciCanvas *srcCanvas,
                                         int32_t srcX, int32_t srcY,
                                         int32_t srcWidth, int32_t srcHeight,
                                         DavinciCanvas *dstCanvas,
                                         int32_t dstX, int32_t dstY,
                                         int32_t dstWidth, int32_t dstHeight,
                                         davinci_AlphaBlendRule rule,
                                         uint8_t globalAlpha)
{
    int32_t status = BLITTER_ERR_NOT_SUPPORTED;
    BOOLEAN isSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    Blitter_APILock(0);

    isSupported = Blitter_IsBlitterSupported();

    /* TODO: Check for source and dest pixel format */
    if(davinci_isValidPixelFormat(GenUtil_GetSystemPixelFormat()) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "pixel format = 0x%x is not valid\n", GenUtil_GetSystemPixelFormat()));


        DBG((CVR_API, MOD_DAL, "Exit \n"));
        Blitter_APIUnLock();
        return Blitter_Convert2CDIErrorCode(BLITTER_ERR_INVALID_PIXEL_FORMAT);
    }

    if(davinci_IsRuleValid(rule) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "Blend Rule = 0x%x is not valid\n", rule));
    }

    if(isSupported == TRUE)
    {
        isSupported = FALSE;
        if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
        {
            isSupported = Blitter_CheckResizeAndBlendAreaOperationV1 (srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, dstWidth, dstHeight, rule, globalAlpha);
        }

        if(isSupported == TRUE)
        {
            status = BlitterHW_ResizeAndBlendArea(srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, dstWidth, dstHeight, rule, globalAlpha);
            status = Blitter_Convert2CDIErrorCode(status);
        }
    }

    if (isSupported == FALSE)
    {
        status = BlitterSW_ResizeBlendOperation(srcCanvas, srcX, srcY, srcWidth, srcHeight, dstCanvas, dstX, dstY, dstWidth, dstHeight, globalAlpha, 0);
    }

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return status;

}

/*****************************************************************************
* Function Name :   Blitter_CheckFillOperation
* Description   :   Check whether the fill operation for the given coordinate & pixel format is supported by the blitter
* Parameters    :
* Changes       :
* Returns       :   Returns whether the operation is suppotred or not.
*****************************************************************************/
BOOLEAN Blitter_CheckFillOperation (DavinciCanvas *srcCanvas, int32_t XPos,
                      int32_t YPos, int32_t width, int32_t height)
{
    BOOLEAN isSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter"));

    Blitter_APILock(0);

    /*Hardware Blitter support checking*/
    isSupported = Blitter_IsBlitterSupported();

    if(davinci_isValidPixelFormat(GenUtil_GetSystemPixelFormat()) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "pixel format = 0x%x is not valid", GenUtil_GetSystemPixelFormat()));

        DBG((CVR_FRQ, MOD_DAL, "CheckFill : XYWH=[%d %d %d %d] isSupported[%d]\n", XPos, YPos, width, height, isSupported));

        DBG((CVR_API, MOD_DAL, "Exit "));
        Blitter_APIUnLock();
        return isSupported;
    }

    if(isSupported == TRUE)
    {
        isSupported = FALSE;
        /*Check: Is operation supported*/
        if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
        {
            isSupported = Blitter_CheckFillOperationV1(srcCanvas, XPos, YPos, width, height);
        }
    }

    DBG((CVR_FRQ, MOD_DAL, "CheckFill : XYWH=[%d %d %d %d] isSupported[%d]\n", XPos, YPos, width, height, isSupported));
    Blitter_APIUnLock();

    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return isSupported;
}

/*****************************************************************************
* Function Name :   Blitter_AddFillOperation
* Description   :   Add the fill operation to the batch list
* Parameters    :
* Changes       :
* Returns       :
*****************************************************************************/
int32_t Blitter_AddFillOperation (DavinciCanvas *srcCanvas, int32_t XPos,
                      int32_t YPos, int32_t width, int32_t height, uint32_t color, DavinciRect *dirtyRect)
{
    int32_t status = BLITTER_ERR_NOT_SUPPORTED;
    DBG((CVR_API, MOD_DAL, "Enter"));

    Blitter_APILock(0);

    status = BlitterList_AddFillOperation(srcCanvas, XPos, YPos, width, height, color, dirtyRect);
    DBG((CVR_MJR, MOD_DAL, "AddFill : XYWH=[%d %d %d %d] dirtyRect[%d %d %d %d]\n",
                    XPos, YPos, width, height, dirtyRect->x, dirtyRect->y, dirtyRect->width, dirtyRect->height));
    status = Blitter_Convert2CDIErrorCode(status);

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return status;
}

/*****************************************************************************
* Function Name :   Blitter_CheckBlitOperation
* Description   :   Checks whether the blit operation for the given coordinate & pixel format were supported by the blitter
* Parameters    :
* Changes       :
* Returns       :   Returns whether the operation is suppotred or not.
*****************************************************************************/
BOOLEAN Blitter_CheckBlitOperation(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw , int32_t dh ,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh,int32_t blitparam, int32_t blitmode)
{
    uint8_t globalAlpha = ALPHA_MAX;
    BOOLEAN isResizeRequired = FALSE;
    BOOLEAN isSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));
    Blitter_APILock(0);

    isResizeRequired = ((sw == dw ) && (sh == dh )) ? FALSE : TRUE;

    DBG((CVR_FRQ, MOD_DAL, "CheckBlit SRC Canvas[%p] XYWH[%d %d %d %d] src_type[0x%x] DST Canvas[%p] XYWH[%d %d %d %d] dst_type[0x%x] blitParam[%d] blitMode[%d] isResizeRequired[%d] \n",
                            src, sx, sy, sw, sh, src->driver->type,
                            dst, dx, dy, dw, dh, dst->driver->type,
                            blitparam, blitmode, isResizeRequired));

    /*Hardware Blitter support checking*/
    isSupported = Blitter_IsBlitterSupported();

    if(davinci_isValidPixelFormat(GenUtil_GetSystemPixelFormat()) == FALSE)
    {
        isSupported = FALSE;
        DBG((CVR_ERR, MOD_DAL, "pixel format = 0x%x is not valid", GenUtil_GetSystemPixelFormat()));
        DBG((CVR_API, MOD_DAL, "Exit "));
        Blitter_APIUnLock();
        return isSupported;
    }

    if(isSupported == TRUE)
    {
        isSupported = FALSE;
        /*Check: Is operation supported*/
        if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
        {
            switch (blitmode)
            {
                case WRITEIMAGELINEMODE_COPY_MULTIPLES:
                case WRITEIMAGELINEMODE_COPY:
                {
                    if(isResizeRequired == FALSE)
                    {
                        isSupported = Blitter_CheckCopyAreaOperationV1(src, sx, sy, sw, sh, dst, dx, dy, globalAlpha);
                    }
                    else
                    {
                        isSupported = Blitter_CheckResizeAreaOperationV1(src, sx, sy, sw, sh, dst, dx, dy, dw, dh, globalAlpha);
                    }
                }
                    break;

                case WRITEIMAGELINEMODE_ADJUST_ALPHA:
                {
                    globalAlpha = (uint8_t)blitparam;
                }
                /*No Break b/w WRITEIMAGELINEMODE_ADJUST_ALPHA & WRITEIMAGELINEMODE_TRANSP_BLEND*/

                case WRITEIMAGELINEMODE_TRANSP_BLEND:
                {
                    if(isResizeRequired == FALSE)
                    {
                        isSupported = Blitter_CheckBlendAreaOperationV1(src, sx, sy, sw, sh, dst, dx, dy, BLITTER_ALPHA_BLEND_SRC_OVER, globalAlpha);
                    }
                    else
                    {
                        isSupported = Blitter_CheckResizeAndBlendAreaOperationV1(src, sx, sy, sw, sh, dst, dx, dy, dw, dh, BLITTER_ALPHA_BLEND_SRC_OVER, globalAlpha);
                    }
                }
                    break;

                default:
                    break;
            }
        }
    }

    DBG((CVR_FRQ, MOD_DAL, "CheckBlit isSupported[%d]", isSupported));

    DBG((CVR_API, MOD_DAL, "Exit \n"));
    Blitter_APIUnLock();

    return isSupported;
}

/* CDIBlit SHOULD NOT BE USED to blit dynamic canvases, IF CONTIGMEMORY IS NOT USED FOR DYNAMIC CANVASES */
/*****************************************************************************
* Function Name :   Blitter_AddBlitOperation
* Description   :   Adds the blit operation to the batch list
* Parameters    :
* Changes       :
* Returns       :
*****************************************************************************/
int32_t Blitter_AddBlitOperation(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw , int32_t dh ,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh,int32_t blitparam, int32_t blitmode, DavinciRect *dirtyRect)
{
    uint8_t globalAlpha = ALPHA_MAX;
    int32_t status = ERR_DAVINCI_NOT_SUPPORTED;
    BOOLEAN isResizeRequired = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));
    Blitter_APILock(0);

    isResizeRequired = ((sw == dw ) && (sh == dh )) ? FALSE : TRUE;

    DBG((CVR_MJR, MOD_DAL, "CheckBlit SRC Canvas[%p] XYWH[%d %d %d %d] src_type[0x%x] DST Canvas[%p] XYWH[%d %d %d %d] dst_type[0x%x] blitParam[%d] blitMode[%d] isResizeRequired[%d] \n",
                            src, sx, sy, sw, sh, src->driver->type,
                            dst, dx, dy, dw, dh, dst->driver->type,
                            blitparam, blitmode, isResizeRequired));

    switch (blitmode)
    {
        case WRITEIMAGELINEMODE_COPY_MULTIPLES:
        case WRITEIMAGELINEMODE_COPY:
        {
            if(isResizeRequired == FALSE)
            {
                status = BlitterList_AddCopyOperation(src, sx, sy, sw, sh, dst, dx, dy, dirtyRect);
            }
            else
            {
                status = BlitterList_AddResizeArea(src, sx, sy, sw, sh, dst, dx, dy, dw, dh, dirtyRect);
            }
        }
            break;

        case WRITEIMAGELINEMODE_ADJUST_ALPHA:
        {
            globalAlpha = (uint8_t)blitparam;
        }
        /*No Break b/w WRITEIMAGELINEMODE_ADJUST_ALPHA & WRITEIMAGELINEMODE_TRANSP_BLEND*/

        case WRITEIMAGELINEMODE_TRANSP_BLEND:
        {
            if(isResizeRequired == FALSE)
            {
                status = BlitterList_AddBlendArea(src, sx, sy, sw, sh, dst, dx, dy, BLITTER_ALPHA_BLEND_SRC_OVER, globalAlpha, dirtyRect);
            }
            else
            {
                status = BlitterList_AddResizeAndBlendArea(src, sx, sy, sw, sh, dst, dx, dy, dw, dh, BLITTER_ALPHA_BLEND_SRC_OVER, globalAlpha, dirtyRect);
            }
        }
            break;

        default:
            break;
    }

    DBG((CVR_MJR, MOD_DAL, "AddBlit : status=[%d] dirtyRect[%d %d %d %d]\n",
                    status, dirtyRect->x, dirtyRect->y, dirtyRect->width, dirtyRect->height));

    status = Blitter_Convert2CDIErrorCode(status);

    DBG((CVR_API, MOD_DAL, "Exit \n"));
    Blitter_APIUnLock();

    return status;
}

/* CDIBlit SHOULD NOT BE USED to blit dynamic canvases, IF CONTIGMEMORY IS NOT USED FOR DYNAMIC CANVASES */
int32_t CDIBlit(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw , int32_t dh ,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh,int32_t blitparam, int32_t blitmode)
{
    uint8_t globalAlpha = ALPHA_MAX;
    int32_t status = ERR_DAVINCI_NOT_SUPPORTED;
    BOOLEAN isResizeRequired = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    isResizeRequired = ((sw == dw ) && (sh == dh )) ? FALSE : TRUE;

    DBG((CVR_FRQ, MOD_DAL, "SRC XYWH[%d %d %d %d] src_type[%d] DST XYWH[%d %d %d %d] dst_type[%d] blitParam[%d] blitMode[%d] \n",
                            sx, sy, sw, sh, src->driver->type, dx, dy, dw, dh, dst->driver->type, blitparam, blitmode));

    switch (blitmode)
    {
        case WRITEIMAGELINEMODE_COPY_MULTIPLES:
        case WRITEIMAGELINEMODE_COPY:
        {
            if(isResizeRequired == FALSE)
            {
                status = Blitter_CopyOperation(src, sx, sy, sw, sh, dst, dx, dy);
            }
            else
            {
                status = Blitter_ResizeOperation(src, sx, sy, sw, sh, dst, dx, dy, dw, dh);
            }
        }
            break;

        case WRITEIMAGELINEMODE_TRANSP_BLEND:
        {
            if(isResizeRequired == FALSE)
            {
                status = Blitter_BlendOperation(src, sx, sy, sw, sh, dst, dx, dy, BLITTER_ALPHA_BLEND_SRC_OVER, globalAlpha);
            }
            else
            {
                status = Blitter_ResizeAndBlendOperation(src, sx, sy, sw, sh, dst, dx, dy, dw, dh, BLITTER_ALPHA_BLEND_SRC_OVER, globalAlpha);
            }
        }
            break;

        case WRITEIMAGELINEMODE_ADJUST_ALPHA:
        {
            globalAlpha = (uint8_t)blitparam;

            if(isResizeRequired == FALSE)
            {
                status = Blitter_BlendOperation(src, sx, sy, sw, sh, dst, dx, dy, BLITTER_ALPHA_BLEND_SRC_OVER, globalAlpha);
            }
            else
            {
                status = Blitter_ResizeAndBlendOperation(src, sx, sy, sw, sh, dst, dx, dy, dw, dh, BLITTER_ALPHA_BLEND_SRC_OVER, globalAlpha);
            }
        }
            break;

        default:
            break;
    }
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return status;
}

int32_t Blitter_Convert2CDIErrorCode(int32_t blitterErrorCode)
{
    int32_t CDIErrorCode = ERR_DAVINCI_FAILED;

    switch (blitterErrorCode)
    {
        case BLITTER_ERR_OK:
        {
            CDIErrorCode = ERR_DAVINCI_OK;
        }
        break;

        case BLITTER_ERR_PARAM_ERROR:
        {
            CDIErrorCode = ERR_DAVINCI_BADPARAM;
        }
        break;

        case BLITTER_ERR_NOT_SUPPORTED:
        {
            CDIErrorCode = ERR_DAVINCI_NOT_SUPPORTED;
        }
        break;

        case BLITTER_ERR_UNIMPLEMENTED:
        {
            CDIErrorCode = ERR_DAVINCI_UNIMPLEMENTED;
        }
        break;

        case BLITTER_ERR_NO_MEM:
        {
            CDIErrorCode = ERR_DAVINCI_NOMEM;
        }
        break;

        case BLITTER_ERR_INVALID_PIXEL_FORMAT:
        {
            CDIErrorCode = ERR_DAVINCI_INVALID_PIXEL_FORMAT;
        }
        break;

        case BLITTER_ERR_OPERATION:
        {
            CDIErrorCode = ERR_DAVINCI_BLIT_FAILED;
        }
        break;

        case BLITTER_ERR_OVERFLOW:
        case BLITTER_ERR_CAPS:
        {
            CDIErrorCode = ERR_DAVINCI_BLIT_FAILED;
        }
        break;


        case BLITTER_ERR_FAILED:
        default:
        {
            CDIErrorCode = ERR_DAVINCI_FAILED;
        }
        break;
    }

    return CDIErrorCode;
}


int32_t blitter_executeOperationList(BlitterOperation *blitterOp, uint32_t num_of_operations)
{

    BlitterOperationList blitterOpList = {0};
    int32_t retval = 0;
    /* BlitterOperation            *ptr = NULL;
    ULONG                 temp; */
    PROFILING_TIME_DECLARATION(prev_time_blitLock,curr_time_blitLock,diff_time_blitLock);

    if(Blitter_GetBlitterDeviceFD() == CDI_INVALID_SURFACE)
    {
        DBG((CVR_WRN, MOD_DAL, "CdiExecuteBlitterOpList:: Please Open the blitter\n"));
        return ERR_DAVINCI_FAILED;
    }

    if(blitterOp == NULL || num_of_operations == 0)
    {
        DBG((CVR_FTL, MOD_DAL, "Please pass the right parameters"));
        return ERR_DAVINCI_BADPARAM;
    }

    blitterOpList.operationList         = blitterOp;
    blitterOpList.operationListLength     = num_of_operations;
    /* ptr = blitterOp; */

    PROFILING_GET_START_TIME(prev_time_blitLock);
    Blitter_Lock(0);
    PROFILING_GET_TIME_DIFFERENCE(prev_time_blitLock,curr_time_blitLock,diff_time_blitLock);
    PROFILING_UPDATE_BLITLOCK_TIME;

    DBG((CVR_FRQ, MOD_DAL, "Nunber of Operations %d", num_of_operations));


    if((retval = ioctl(Blitter_GetBlitterDeviceFD(),BLITTER_EXECUTE_OPERATION_LIST,&blitterOpList)) != 0)
    {
        DBG((CVR_FTL, MOD_DAL, "Error in BLITTER_EXECUTE_OPERATION_LIST retval = %d, ErrNo = %d", retval, errno));
        retval = ERR_DAVINCI_FAILED;
    }

    /* for(temp =0; temp < num_of_operations ;temp++)
    {
        if((ptr)->parameters != NULL)
        {
            daVinciHEAP_free ((ptr)->parameters);
            (ptr)->parameters = NULL;
        }
        (ptr)++;
    } */

    Blitter_UnLock();

    return retval;
}


/************************************************************************************************************************************
 *  Function Name : blitter_populateOperations                                                                                    *
 *                                                                                                                                  *
 *  Description   : This cdi layer function is used to populate the structures used by blitter during execute                       *
 *                                                                                                                                  *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 ************************************************************************************************************************************/

/* CQ-252119 :Do not use APIMalloc from RefreshTask , blitter_populateOperations should not call APIMalloc
   when called in Resfreshtask context
   Note: blitterOp->parameters should be allocated with memory by caller function , blitter_populateOperations
   is not allocating memory */
int32_t blitter_populateOperations(BlitterBufferEx* src1,BlitterBufferEx* src2,BlitterBufferEx* dst,OperationArea* opArea,

                                     uint32_t color,uint8_t global_blend_factor,uint32_t blend_rule,
                                     uint32_t operation,BlitterOperation* blitterOp)
{
    BlitterFillAreaOperation *fillAreaOp = NULL;
    BlitterCopyAreaOperation *copyAreaOp = NULL;
    BlitterShadeAreaOperation *shadeAreaOp = NULL;
    BlitterBlendAreaOperation *blendAreaOp = NULL;
    BlitterResizeAreaOperation *resizeAreaOp = NULL;
    BlitterResizeAndBlendAreaOperation *resizeblendAreaOp = NULL;
    Blitter2SrcResizeAndBlendAreaOperation *twoSrcResizeBlendAreaOp = NULL;
    Blitter2SrcShadeResizeAndBlendOperationArea *twoSrcShadeResizeBlendAreaOp = NULL;
    int32_t rv = ERR_DAVINCI_FAILED;

    /*The memory created for any operation should be freed by the caller after blitter_executeOperationList is called*/
    if (blitterOp == NULL)
        return ERR_DAVINCI_FAILED;

    if (operation == BLITTER_OPERATION_FILL_AREA)
    {
        /* fillAreaOp = (BlitterFillAreaOperation*) malloc(sizeof(BlitterFillAreaOperation)); */
        /* fillAreaOp = (BlitterFillAreaOperation*) daVinciHEAP_allocate ( sizeof(BlitterFillAreaOperation) , DAVINCI_HEAP_USER_SCRATCH) ;*/
        fillAreaOp = (BlitterFillAreaOperation*) blitterOp->parameters ;
        if (fillAreaOp != NULL)
        {
            if (dst != NULL && opArea != NULL)
            {
                fillAreaOp->dst	= *dst;
                fillAreaOp->area = opArea->dstArea;
                fillAreaOp->solidColourPixel = color;

                blitterOp->operation = operation;
                /* blitterOp->parameters			= fillAreaOp; */

                rv = ERR_DAVINCI_OK;
            }
            else
            {
                /* daVinciHEAP_free(fillAreaOp); */
                rv = ERR_DAVINCI_FAILED;
            }
        }
    }
    else if(operation == BLITTER_OPERATION_COPY_AREA)
    {
        /*copyAreaOp = (BlitterCopyAreaOperation*) malloc(sizeof(BlitterCopyAreaOperation));*/
        /* copyAreaOp = (BlitterCopyAreaOperation*) daVinciHEAP_allocate (sizeof(BlitterCopyAreaOperation) , DAVINCI_HEAP_USER_SCRATCH); */
        copyAreaOp = (BlitterCopyAreaOperation*) blitterOp->parameters ;
        if(copyAreaOp != NULL)
        {
            if(src1 != NULL && dst != NULL && opArea != NULL)
            {
                copyAreaOp->src = *src1;
                copyAreaOp->dst = *dst;
                copyAreaOp->srcArea	= opArea->src1Area;
                copyAreaOp->dstPosition	= opArea->dstArea.position;
                copyAreaOp->globalBlendingFactor = global_blend_factor;

                blitterOp->operation = operation;
                /* blitterOp->parameters				= copyAreaOp; */

                rv = ERR_DAVINCI_OK;
            }
            else
            {
                /* daVinciHEAP_free (copyAreaOp); */
                rv = ERR_DAVINCI_FAILED;
            }
        }
    }
    else if(operation == BLITTER_OPERATION_BLEND_AREA)
    {
        /*blendAreaOp= (BlitterBlendAreaOperation*) malloc(sizeof(BlitterBlendAreaOperation));*/
        /* blendAreaOp= (BlitterBlendAreaOperation*) daVinciHEAP_allocate (sizeof(BlitterBlendAreaOperation) , DAVINCI_HEAP_USER_SCRATCH ); */
        blendAreaOp= (BlitterBlendAreaOperation*) blitterOp->parameters ;
        if(blendAreaOp != NULL)
        {
            if(src1 != NULL && dst != NULL && opArea != NULL)
            {
                blendAreaOp->src = *src1;
                blendAreaOp->dst = *dst;
                blendAreaOp->srcArea = opArea->src1Area;
                blendAreaOp->dstPosition = opArea->dstArea.position;
                blendAreaOp->globalBlendingFactor = global_blend_factor;
                blendAreaOp->blendingRule = blend_rule;

                blitterOp->operation = operation;
                /* blitterOp->parameters				= blendAreaOp; */

                rv = ERR_DAVINCI_OK;
            }
            else
            {
                /* daVinciHEAP_free (blendAreaOp); */
                rv = ERR_DAVINCI_FAILED;
            }
        }
    }
    else if(operation == BLITTER_OPERATION_SHADE_AREA)
    {
        /*shadeAreaOp = (BlitterShadeAreaOperation*) malloc(sizeof(BlitterShadeAreaOperation));*/
        /* shadeAreaOp = (BlitterShadeAreaOperation*) daVinciHEAP_allocate (sizeof(BlitterShadeAreaOperation), DAVINCI_HEAP_USER_SCRATCH); */
        shadeAreaOp = (BlitterShadeAreaOperation*) blitterOp->parameters ;
        if(shadeAreaOp != NULL)
        {
            if(dst != NULL && opArea != NULL)
            {
                shadeAreaOp->dst = *dst;
                shadeAreaOp->area = opArea->dstArea;

                shadeAreaOp->solidColourPixel = color;
                shadeAreaOp->blendingRule = blend_rule;

                blitterOp->operation = operation;
                /* blitterOp->parameters			= shadeAreaOp; */

                rv = ERR_DAVINCI_OK;
            }
            else
            {
                /* daVinciHEAP_free (shadeAreaOp); */
                rv = ERR_DAVINCI_FAILED;
            }
        }
    }
    else if(operation == BLITTER_OPERATION_RESIZE_AREA)
    {
        /*resizeAreaOp = (BlitterResizeAreaOperation*) malloc(sizeof(BlitterResizeAreaOperation));*/
        /* resizeAreaOp = (BlitterResizeAreaOperation*) daVinciHEAP_allocate (sizeof(BlitterResizeAreaOperation) , DAVINCI_HEAP_USER_SCRATCH);  */
        resizeAreaOp = (BlitterResizeAreaOperation*) blitterOp->parameters ;
        if(resizeAreaOp != NULL)
        {
            if(src1 != NULL && dst != NULL && opArea != NULL)
            {
                resizeAreaOp->src = *src1;
                resizeAreaOp->dst = *dst;
                resizeAreaOp->srcArea = opArea->src1Area;
                resizeAreaOp->dstArea = opArea->dstArea;
                resizeAreaOp->globalBlendingFactor = global_blend_factor;

                blitterOp->operation = operation;
                /* blitterOp->parameters				= resizeAreaOp; */

                rv = ERR_DAVINCI_OK;
            }
            else
            {
                /* daVinciHEAP_free (resizeAreaOp); */
                rv = ERR_DAVINCI_FAILED;
            }
        }
    }
    else if(operation == BLITTER_OPERATION_RESIZE_AND_BLEND_AREA)
    {
        /* resizeblendAreaOp = (BlitterResizeAndBlendAreaOperation*) malloc(sizeof(BlitterResizeAndBlendAreaOperation)); */
        /* resizeblendAreaOp = (BlitterResizeAndBlendAreaOperation*) daVinciHEAP_allocate (sizeof (BlitterResizeAndBlendAreaOperation) , DAVINCI_HEAP_USER_SCRATCH ); */
        resizeblendAreaOp = (BlitterResizeAndBlendAreaOperation*) blitterOp->parameters ;

        if(resizeblendAreaOp != NULL)
        {
            if(src1 != NULL && dst != NULL && opArea != NULL)
            {
                resizeblendAreaOp->src = *src1;
                resizeblendAreaOp->dst = *dst;
                resizeblendAreaOp->srcArea	= opArea->src1Area;
                resizeblendAreaOp->dstArea 	= opArea->dstArea;
                resizeblendAreaOp->globalBlendingFactor	= global_blend_factor;
                resizeblendAreaOp->blendingRule	= blend_rule;

                blitterOp->operation = operation;
                /* blitterOp->parameters					= resizeblendAreaOp; */

                rv = ERR_DAVINCI_OK;
            }
            else
            {
                /* daVinciHEAP_free (resizeblendAreaOp); */
                rv = ERR_DAVINCI_FAILED;
            }
        }
    }
    else if(operation == BLITTER_OPERATION_2SRC_RESIZE_AND_BLEND_AREA)
    {
        /*twoSrcResizeBlendAreaOp = (Blitter2SrcResizeAndBlendAreaOperation*) malloc(sizeof(Blitter2SrcResizeAndBlendAreaOperation));*/
        /* twoSrcResizeBlendAreaOp = (Blitter2SrcResizeAndBlendAreaOperation*) daVinciHEAP_allocate (sizeof(Blitter2SrcResizeAndBlendAreaOperation) , DAVINCI_HEAP_USER_SCRATCH); */
        twoSrcResizeBlendAreaOp = (Blitter2SrcResizeAndBlendAreaOperation*) blitterOp->parameters ;

        if(twoSrcResizeBlendAreaOp  != NULL)
        {
            if(src1 != NULL && src2 != NULL && dst != NULL && opArea != NULL)
            {
                twoSrcResizeBlendAreaOp->src1 = *src1;
                twoSrcResizeBlendAreaOp->src2 = *src2;
                twoSrcResizeBlendAreaOp->dst = *dst;
                twoSrcResizeBlendAreaOp->src1Area = opArea->src1Area;
                twoSrcResizeBlendAreaOp->src2Area = opArea->src2Area;
                twoSrcResizeBlendAreaOp->dstPosition = opArea->dstArea.position;
                twoSrcResizeBlendAreaOp->globalBlendingFactor = global_blend_factor;
                twoSrcResizeBlendAreaOp->blendingRule = blend_rule;

                blitterOp->operation = operation;
                /* blitterOp->parameters					= twoSrcResizeBlendAreaOp; */

                rv = ERR_DAVINCI_OK;
            }
            else
            {
                /* daVinciHEAP_free (twoSrcResizeBlendAreaOp); */
                rv = ERR_DAVINCI_FAILED;
            }
        }
    }
    else if(operation == BLITTER_OPERATION_2SRC_SHADE_RESIZE_AND_BLEND_AREA)
    {
        /*twoSrcShadeResizeBlendAreaOp = (Blitter2SrcShadeResizeAndBlendOperationArea*) malloc(sizeof(Blitter2SrcShadeResizeAndBlendOperationArea));*/
        /* twoSrcShadeResizeBlendAreaOp = (Blitter2SrcShadeResizeAndBlendOperationArea*) daVinciHEAP_allocate (sizeof(Blitter2SrcShadeResizeAndBlendOperationArea) , DAVINCI_HEAP_USER_SCRATCH ); */
        twoSrcShadeResizeBlendAreaOp = (Blitter2SrcShadeResizeAndBlendOperationArea*) blitterOp->parameters ;
        if(twoSrcShadeResizeBlendAreaOp  != NULL)
        {
            if(src1 != NULL && src2 != NULL && dst != NULL && opArea != NULL)
            {
                twoSrcShadeResizeBlendAreaOp->src1 = *src1;
                twoSrcShadeResizeBlendAreaOp->src2 = *src1;
                twoSrcShadeResizeBlendAreaOp->dst = *dst;
                twoSrcShadeResizeBlendAreaOp->src1Area	= opArea->src1Area;
                twoSrcShadeResizeBlendAreaOp->src2Area	= opArea->src2Area;
                twoSrcShadeResizeBlendAreaOp->dstPosition 	= opArea->dstArea.position;
                twoSrcShadeResizeBlendAreaOp->solidColourPixel	= color;
                twoSrcShadeResizeBlendAreaOp->globalBlendingFactor	= global_blend_factor;
                twoSrcShadeResizeBlendAreaOp->blendingRule	= blend_rule;

                blitterOp->operation = operation;
                /* blitterOp->parameters					= twoSrcShadeResizeBlendAreaOp; */

                rv = ERR_DAVINCI_OK;
            }
            else
            {
                /* daVinciHEAP_free (twoSrcShadeResizeBlendAreaOp); */
                rv = ERR_DAVINCI_FAILED;
            }
        }
    }

    return rv;
}

#ifdef GRAPHICS_DEBUG
static void printBlendOpParam(uint8_t logSeverity, BlitterBlendAreaOperation* blendAreaOp)
{
    DBG((logSeverity, MOD_DAL, "DUMPING Blend Area operation Params"));

    if(blendAreaOp != NULL)
    {
         DBG((logSeverity, MOD_DAL," SRC Type[0x%x] DST Type[0x%x]",
                     blendAreaOp->src.type, blendAreaOp->dst.type));
         DBG((logSeverity, MOD_DAL," Src Area[%d %d %d %d]",
            blendAreaOp->srcArea.position.x, blendAreaOp->srcArea.position.y,
            blendAreaOp->srcArea.dimension.width ,blendAreaOp->srcArea.dimension.height));
         DBG((logSeverity, MOD_DAL," Dst Position[%d %d]",
            blendAreaOp->dstPosition.x, blendAreaOp->dstPosition.y));
         DBG((logSeverity, MOD_DAL," Blending Factor[0x%X] Blending Rule[0x%X]",
             blendAreaOp->globalBlendingFactor, blendAreaOp->blendingRule));
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL,"Invalid Operation Param"));
    }
}

static void printCopyOpParam(uint8_t logSeverity, BlitterCopyAreaOperation* areaOp)
{
    DBG((logSeverity, MOD_DAL, "DUMPING Copy Area operation Params"));

    if(areaOp != NULL)
    {
        DBG((logSeverity, MOD_DAL," SRC Type[0x%x] DST Type[0x%x]",
                             areaOp->src.type, areaOp->dst.type));
        DBG((logSeverity, MOD_DAL," Src Area[%d %d %d %d]",
                            areaOp->srcArea.position.x, areaOp->srcArea.position.y,
                            areaOp->srcArea.dimension.width ,areaOp->srcArea.dimension.height));
        DBG((logSeverity, MOD_DAL," Dst Position[%d %d]",
                            areaOp->dstPosition.x, areaOp->dstPosition.y));
        DBG((logSeverity, MOD_DAL," Blending Factor[0x%X]",
                            areaOp->globalBlendingFactor));
    }
    else
    {
        DBG((logSeverity, MOD_DAL,"Invalid Operation Param"));
    }
}

static void printResizeOpParam(uint8_t logSeverity, BlitterResizeAreaOperation* areaOp)
{
    DBG((logSeverity, MOD_DAL, "DUMPING Resize Area operation Params"));

    if(areaOp != NULL)
    {
        DBG((logSeverity, MOD_DAL," SRC Type[0x%x] DST Type[0x%x]",
                             areaOp->src.type, areaOp->dst.type));
        DBG((logSeverity, MOD_DAL," SRC Area[%d %d %d %d]",
                            areaOp->srcArea.position.x, areaOp->srcArea.position.y,
                            areaOp->srcArea.dimension.width ,areaOp->srcArea.dimension.height));
        DBG((logSeverity, MOD_DAL," DST Area[%d %d %d %d]",
                            areaOp->dstArea.position.x, areaOp->dstArea.position.y,
                            areaOp->dstArea.dimension.width ,areaOp->dstArea.dimension.height));
        DBG((logSeverity, MOD_DAL," Blending Factor[0x%X]", areaOp->globalBlendingFactor));
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL,"Invalid Operation Param"));
    }
}

static void printResizeAndBlendOpParam(uint8_t logSeverity, BlitterResizeAndBlendAreaOperation* areaOp)
{
    DBG((logSeverity, MOD_DAL, "DUMPING ResizeBlend Area operation Params"));

    if(areaOp != NULL)
    {
        DBG((logSeverity, MOD_DAL," SRC Type[0x%x] DST Type[0x%x]",
                             areaOp->src.type, areaOp->dst.type));
        DBG((logSeverity, MOD_DAL," SRC Area[%d %d %d %d]",
                            areaOp->srcArea.position.x, areaOp->srcArea.position.y,
                            areaOp->srcArea.dimension.width ,areaOp->srcArea.dimension.height));
        DBG((logSeverity, MOD_DAL," DST Area[%d %d %d %d]",
                            areaOp->dstArea.position.x, areaOp->dstArea.position.y,
                            areaOp->dstArea.dimension.width ,areaOp->dstArea.dimension.height));
        DBG((logSeverity, MOD_DAL," Blending Factor[0x%X] Blending Rule[0x%X]",
                            areaOp->globalBlendingFactor, areaOp->blendingRule));
    }
    else
    {
        DBG((logSeverity, MOD_DAL,"Invalid Operation Param"));
    }
}

static void printFillOpParam(uint8_t logSeverity, BlitterFillAreaOperation* areaOp)
{
    DBG((logSeverity, MOD_DAL, "DUMPING Fill Area operation Params"));

    if(areaOp != NULL)
    {
        DBG((logSeverity, MOD_DAL," DST Type[0x%x]", areaOp->dst.type));

        DBG((logSeverity, MOD_DAL," Area[%d %d %d %d]",
                                areaOp->area.position.x, areaOp->area.position.y,
                                areaOp->area.dimension.width ,areaOp->area.dimension.height));

        DBG((logSeverity, MOD_DAL," Color[0x%X]", areaOp->solidColourPixel));
    }
    else
    {
        DBG((logSeverity, MOD_DAL,"Invalid Operation Param"));
    }
}

static void printShadeOpParam(uint8_t logSeverity, BlitterShadeAreaOperation* areaOp)
{
    DBG((logSeverity, MOD_DAL, "DUMPING Shade Area operation Params"));

    if(areaOp != NULL)
    {
        DBG((logSeverity, MOD_DAL," DST Type[0x%x]", areaOp->dst.type));

        DBG((logSeverity, MOD_DAL," Area[%d %d %d %d]",
                                areaOp->area.position.x, areaOp->area.position.y,
                                areaOp->area.dimension.width ,areaOp->area.dimension.height));

        DBG((logSeverity, MOD_DAL," Color[0x%X] Blending Rule[0x%X]",
                                areaOp->solidColourPixel, areaOp->blendingRule));
    }
    else
    {
        DBG((logSeverity, MOD_DAL,"Invalid Operation Param"));
    }
}


int32_t printOperationList(uint8_t logSeverity, int32_t operation, void *blitOpParams, uint8_t *funcName)
{
    DBG((logSeverity, MOD_DAL, "printOperationList called from[%s]", funcName));

    switch(operation)
    {
        case BLITTER_OPERATION_FILL_AREA:
            printFillOpParam(logSeverity, blitOpParams);
        break;

        case BLITTER_OPERATION_COPY_AREA:
            printCopyOpParam(logSeverity, blitOpParams);
        break;

        case BLITTER_OPERATION_RESIZE_AREA:
            printResizeOpParam(logSeverity, blitOpParams);
        break;

        case BLITTER_OPERATION_SHADE_AREA:
            printShadeOpParam(logSeverity, blitOpParams);
        break;

        case BLITTER_OPERATION_BLEND_AREA:
            printBlendOpParam(logSeverity, blitOpParams);
        break;

        case BLITTER_OPERATION_RESIZE_AND_BLEND_AREA:
            printResizeAndBlendOpParam(logSeverity, blitOpParams);
        break;

        default:
            DBG((logSeverity, MOD_DAL, "Invalid Operation"));
        break;
    }

    return ERR_DAVINCI_OK;
}


int32_t executeAndPrintOpList(BlitterOperation *blitterOp, uint32_t totalNoOfOperations, uint8_t *funcName)
{
    BlitterOperation *blitterOperation = NULL;
    BlitterOperationList blitterOpList = {0};
    uint32_t opCount = 0;
    int32_t retval = ERR_DAVINCI_OK;
    int32_t fd = CDI_INVALID_SURFACE;

    fd = Blitter_GetBlitterDeviceFD();

    if(fd == CDI_INVALID_SURFACE)
    {
        DBG((CVR_WRN, MOD_DAL, "Please Open the blitter"));
        return ERR_DAVINCI_FAILED;
    }

    if(blitterOp == NULL || totalNoOfOperations == 0 || funcName == NULL)
    {
        DBG((CVR_FTL, MOD_DAL, "Please pass the right parameters"));
        return ERR_DAVINCI_BADPARAM;
    }

    Blitter_Lock(0);

    DBG((CVR_FRQ, MOD_DAL, "executeAndPrintOpList called from[%s] totalNoOfOperations[%d]", funcName, totalNoOfOperations));

    blitterOperation = blitterOp;
    for(opCount = 0; opCount < totalNoOfOperations; opCount++)
    {
        blitterOpList.operationList = blitterOperation;
        blitterOpList.operationListLength = 1;

        DBG((CVR_FRQ, MOD_DAL, "Operation [%d] is %d", opCount, blitterOperation->operation));

        if((retval = ioctl(fd, BLITTER_EXECUTE_OPERATION_LIST, &blitterOpList)) != 0)
        {
            DBG((CVR_FTL, MOD_DAL, "Error in BLITTER_EXECUTE_OPERATION_LIST retval = %d, ErrNo = %d", retval, errno));

            DEBUG_PRINT_OPERATION_PARAM(CVR_ERR, blitterOperation->operation, blitterOperation->parameters, "executeAndPrintOpList")

            retval = ERR_DAVINCI_FAILED;
        }
        blitterOperation ++;
    }

    Blitter_UnLock();
    return retval;
}
#endif /*GRAPHICS_DEBUG*/

int32_t DAL_BlitBuffer(DavinciBlitParam *src, DavinciBlitParam *dst)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    BlitterOperation blitterOp = {0};
    BlitterBlendAreaOperation blendAreaOp = {{0}};
    BlitterResizeAndBlendAreaOperation resizeBlendAreaOp = {{0}};
    BlitterCopyAreaOperation copyAreaOp = {{0}};
    BlitterResizeAreaOperation resizeAreaOp = {{0}};
    OperationArea opArea = {{{0}}};
    uint32_t numOfOperations = 1;
    BlitterBufferEx srcPtrBuff = {0},dstPtrBuff = {0};
    uint8_t globalAlpha = ALPHA_MAX;
    uint32_t blendRule =0;
    uint32_t blitterOperation = 0;
    BOOLEAN isResizeRequired = FALSE;

    DBG((CVR_API, MOD_DV3, "DAL_BlitBuffer Enter"));

    isResizeRequired = ((src->width == dst->width) && (src->height == dst->height)) ? FALSE : TRUE;

    switch (dst->blitMode)
    {
        case WRITEIMAGELINEMODE_COPY:
        {
            if(isResizeRequired == FALSE)
            {
                blitterOperation = BLITTER_OPERATION_COPY_AREA;
                blitterOp.parameters = &copyAreaOp;
            }
            else
            {
                blitterOperation = BLITTER_OPERATION_RESIZE_AREA;
                blitterOp.parameters = &resizeAreaOp;
            }
        }
        break;

        case WRITEIMAGELINEMODE_TRANSP_BLEND:
        {
            if(isResizeRequired == FALSE)
            {
                blitterOp.parameters = &blendAreaOp ;
                blendRule = BLITTER_ALPHA_BLEND_SRC_OVER;
                blitterOperation = BLITTER_OPERATION_BLEND_AREA;
            }
            else
            {
                blitterOp.parameters = &resizeBlendAreaOp ;
                blendRule = BLITTER_ALPHA_BLEND_SRC_OVER;
                blitterOperation = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;
            }
        }
        break;

        default:
        DBG((CVR_ERR, MOD_DV3, "DAL_BlitBuffer - INCORRECT BLIT MODE"));
        return ERR_DAVINCI_BADPARAM;
        break;
    }


    switch (dst->buffer_type)
    {
        case DAVINCI_BUFFER_TYPE_CANVAS:
        {

            Blitter_GetBlitBufferExFromCanvas(dst->memory_buffer.canvas, &dstPtrBuff);

            srcPtrBuff.type = BLITTER_BUFFER_TYPE_EX_BITMAP;

            if (src->memory_buffer.bitmap->bytes_per_pixel == 1)
            {
                srcPtrBuff.buffer.bitmap.pixelFormat      = DAVINCI_PIXEL_FORMAT_CLUT8;
                srcPtrBuff.buffer.bitmap.clutPixelFormat  = PIXEL_FORMAT_ARGB_8888_PACKED;
                srcPtrBuff.buffer.bitmap.clut             = src->memory_buffer.bitmap->palette;
            }
            else
            {
                srcPtrBuff.buffer.bitmap.pixelFormat      = DAVINCI_PIXEL_FORMAT_ARGB32_PACKED;
                srcPtrBuff.buffer.bitmap.clutPixelFormat  = 0;
                srcPtrBuff.buffer.bitmap.clut             = NULL;
            }

            srcPtrBuff.buffer.bitmap.dimension.height = src->memory_buffer.bitmap->height;
            srcPtrBuff.buffer.bitmap.dimension.width  = src->memory_buffer.bitmap->width;
            srcPtrBuff.buffer.bitmap.numBytesPerLine  = src->memory_buffer.bitmap->width* src->memory_buffer.bitmap->bytes_per_pixel;
            srcPtrBuff.buffer.bitmap.data             = src->memory_buffer.bitmap->buffer;

            DBG((CVR_FRQ, MOD_DV3, "DAL_BlitBuffer - Dst :: BytesPerPixel %d  Src::BytesPerPixel %d",
                 dst->memory_buffer.canvas->driver->pfBytesPerPixel(), src->memory_buffer.bitmap->bytes_per_pixel));
            DBG((CVR_FRQ, MOD_DV3, "DAL_BlitBuffer - Dst :: pixelFormat %d  Src:: pixelFormat %d",
                   dstPtrBuff.buffer.bitmap.pixelFormat, src->memory_buffer.bitmap->pixelFormat));

            opArea.src1Area.position.x       = src->x;
            opArea.src1Area.position.y       = src->y;
            opArea.src1Area.dimension.width  = src->width;
            opArea.src1Area.dimension.height = src->height;

            opArea.dstArea.position.x        = dst->x + dst->memory_buffer.canvas->driverData->x;
            opArea.dstArea.position.y        = dst->y + dst->memory_buffer.canvas->driverData->y;
            opArea.dstArea.dimension.width   = dst->width;
            opArea.dstArea.dimension.height  = dst->height;

            DBG((CVR_FRQ, MOD_DV3, " DAL_BlitBuffer - Src  Area : x [%d], y [%d], w [%d], h [%d]",
                opArea.src1Area.position.x, opArea.src1Area.position.y,
                opArea.src1Area.dimension.width, opArea.src1Area.dimension.height));
            DBG((CVR_FRQ, MOD_DV3, " DAL_BlitBuffer - Dest Area : x [%d], y [%d], w [%d], h [%d]",
                    opArea.dstArea.position.x, opArea.dstArea.position.y,
                    opArea.dstArea.dimension.width, opArea.dstArea.dimension.height));


            if((rc = blitter_populateOperations(&srcPtrBuff, NULL, &dstPtrBuff, &opArea, 0,
                         globalAlpha, blendRule, blitterOperation, &blitterOp)) == ERR_DAVINCI_OK)
            {
                rc = blitter_executeOperationList(&blitterOp, numOfOperations);
                if(rc != ERR_DAVINCI_OK)
                {
                    DBG((CVR_ERR, MOD_DV3, "DAL_BlitBuffer - blitter_executeOperationList Failed rc: 0x%0x",rc));
                }
            }
            else
            {
                DBG((CVR_ERR, MOD_DV3, "DAL_BlitBuffer - blitter_populateOperations Failed with blendRule:%u  blitterOperation:%u returns:%d",
                    blendRule, blitterOperation, rc));
            }

            Blitter_ReleaseCanvas(dst->memory_buffer.canvas);
        }
        break;

        case DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM:
        rc = ERR_DAVINCI_NOT_SUPPORTED;
        break;

        default:
        break;
    }

    DBG((CVR_API, MOD_DV3, "DAL_BlitBuffer EXIT - status:0x%0X", rc));

    return rc;
}


int32_t Blitter_blast(BlitterOperationList *opList)
{
    int32_t retval = ERR_DAVINCI_OK;
#ifdef GRAPHICS_DEBUG_USE_PRINTF
    printOps(opList);
#endif
    Blitter_Lock(0);

    retval = ioctl(Blitter_GetBlitterDeviceFD(),BLITTER_EXECUTE_OPERATION_LIST, opList);
    Blitter_UnLock();

    if(retval != 0)
    {
        DBG((CVR_FTL, MOD_DAL, "Error in BLITTER_EXECUTE_OPERATION_LIST retval = %d, ErrNo = %d", retval, errno));
        retval = ERR_DAVINCI_FAILED;
    }

    return retval;

}

#ifdef GRAPHICS_DEBUG_USE_PRINTF
static printOps(BlitterOperationList *opList)
{

    int i = 0;
    BlitterOperation *blitterOp = NULL;
    printf("printOps - printing Blitter Ops \n");
    for(i = 0; i < opList->operationListLength; i++)
    {
        blitterOp = &opList->operationList[i];
        switch(blitterOp->operation)
        {
        case BLITTER_OPERATION_RESIZE_AND_BLEND_AREA:
            printf("printOps - index:%d, BLITTER_OPERATION_RESIZE_AND_BLEND_AREA\n",i);
            printf("blitterOperation is %d\n",blitterOp->operation);
            printf("Global Alpha is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->globalBlendingFactor);
            printf("blend rule is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->blendingRule);
            printf("clut is %p\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.clut);
            printf("clutpixelformat is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.clutPixelFormat);
            printf("buffer type is %d\n", ((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->src.type);
            printf("bufferW is %d \n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.dimension.width);
            printf("bufferH is %d \n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.dimension.height);
            printf("dataPtr is %p \n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.data);
            printf("numberofBytesPerLine is %d \n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.numBytesPerLine);
            printf("pixel format is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.pixelFormat);
            printf("areax is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->srcArea.position.x);
            printf("areay is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->srcArea.position.y);
            printf("areaw is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->srcArea.dimension.width);
            printf("areah is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->srcArea.dimension.height);
            printf("clut is %p\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.clut);
            printf("clutpixelformat is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.clutPixelFormat);
            printf("buffer type is %d\n", ((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dst.type);
            printf("bufferW is %d \n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.dimension.width);
            printf("bufferH is %d \n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.dimension.height);
            printf("dataPtr is %p \n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.data);
            printf("numberofBytesPerLine is %d \n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.numBytesPerLine);
            printf("pixel format is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.pixelFormat);
            printf("areax is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dstArea.position.x);
            printf("areay is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dstArea.position.y);
              printf("areaw is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dstArea.dimension.width);
            printf("areah is %d\n",((BlitterResizeAndBlendAreaOperation *)(blitterOp->parameters))->dstArea.dimension.height);
        break;
        case BLITTER_OPERATION_SHADE_AREA:
            printf("printOps - index:%d, BLITTER_SHADE_AREA\n",i);
            printf("Color is %u\n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->solidColourPixel);
            printf(">>>>>operation is %d\n",blitterOp->operation);
            printf("blending rule %d\n",((BlitterShadeAreaOperation*)(blitterOp->parameters))->blendingRule);
            printf("clut is %p\n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.clut);
            printf("clutpixelformat is %d\n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.clutPixelFormat);
            printf("buffer type is %d\n", ((BlitterShadeAreaOperation *)(blitterOp->parameters))->dst.type);
            printf("bufferW is %d \n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.dimension.width);
            printf("bufferH is %d \n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.dimension.height);
            printf("dataPtr is %p \n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.data);
            printf("numberofBytesPerLine is %d \n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.numBytesPerLine);
            printf("pixel format is %d\n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.pixelFormat);
            printf("areax is %d\n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->area.position.x);
            printf("areay is %d\n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->area.position.y);
            printf("areaW is %d\n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->area.dimension.width);
            printf("areaH is %d\n",((BlitterShadeAreaOperation *)(blitterOp->parameters))->area.dimension.height);
        break;
        case BLITTER_OPERATION_FILL_AREA:
            printf("printOps - index:%d, BLITTER_FILL_AREA\n",i);
            printf("Color is %u\n",((BlitterFillAreaOperation *)(blitterOp->parameters))->solidColourPixel);
            printf(">>>>>operation is %d\n",blitterOp->operation);
            printf("clut is %p\n",((BlitterFillAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.clut);
            printf("clutpixelformat is %d\n",((BlitterFillAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.clutPixelFormat);
            printf("buffer type is %d\n", ((BlitterFillAreaOperation *)(blitterOp->parameters))->dst.type);
            printf("bufferW is %d \n",((BlitterFillAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.dimension.width);
            printf("bufferH is %d \n",((BlitterFillAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.dimension.height);
            printf("dataPtr is %p \n",((BlitterFillAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.data);
            printf("numberofBytesPerLine is %d \n",((BlitterFillAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.numBytesPerLine);
            printf("pixel format is %d\n",((BlitterFillAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.pixelFormat);
            printf("areax is %d\n",((BlitterFillAreaOperation *)(blitterOp->parameters))->area.position.x);
            printf("areay is %d\n",((BlitterFillAreaOperation *)(blitterOp->parameters))->area.position.y);
            printf("areaW is %d\n",((BlitterFillAreaOperation *)(blitterOp->parameters))->area.dimension.width);
            printf("areaH is %d\n",((BlitterFillAreaOperation *)(blitterOp->parameters))->area.dimension.height);
        break;
        case BLITTER_OPERATION_RESIZE_AREA:
            printf("printOps - index:%d, BLITTER_OPERATION_RESIZE_AREA\n",i);
            printf("clut is %p\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.clut);
            printf("clutpixelformat is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.clutPixelFormat);
            printf("buffer type is %d\n", ((BlitterResizeAreaOperation *)(blitterOp->parameters))->src.type);
            printf("bufferW is %d \n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.dimension.width);
            printf("bufferH is %d \n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.dimension.height);
            printf("dataPtr is %p \n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.data);
            printf("numberofBytesPerLine is %d \n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.numBytesPerLine);
            printf("pixel format is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->src.buffer.bitmap.pixelFormat);
            printf("areax is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->srcArea.position.x);
            printf("areay is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->srcArea.position.y);
            printf("areaw is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->srcArea.dimension.width);
            printf("areah is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->srcArea.dimension.height);
            printf("clut is %p\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.clut);
            printf("clutpixelformat is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.clutPixelFormat);
            printf("buffer type is %d\n", ((BlitterResizeAreaOperation *)(blitterOp->parameters))->dst.type);
            printf("bufferW is %d \n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.dimension.width);
            printf("bufferH is %d \n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.dimension.height);
            printf("dataPtr is %p \n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.data);
            printf("numberofBytesPerLine is %d \n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.numBytesPerLine);
            printf("pixel format is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dst.buffer.bitmap.pixelFormat);
            printf("areax is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dstArea.position.x);
            printf("areay is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dstArea.position.y);
              printf("areaw is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dstArea.dimension.width);
            printf("areah is %d\n",((BlitterResizeAreaOperation *)(blitterOp->parameters))->dstArea.dimension.height);
            break;
        } //switch
    }// FOR
}
#endif
