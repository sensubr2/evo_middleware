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


BOOLEAN Blitter_IsBlitterSupported (void)
{
    BOOLEAN isSupported = FALSE;
    /*
     * Assuming the input parameter is valid
     * as the input is from the internal client
     */
    DBG((CVR_API, MOD_DAL, "Enter \n"));

/*
 * Assuming that only one blitter is available in the system and
 * if open blitter device fails box will not boot for cdi devices
 * so always return true from here.
 * TODO: Whenever we have another blitter device please enable the code
 */
#if 0
    Blitter_APILock(0);
    if (Blitter_GetBlitterDeviceFD() >= 0)
    {
        isSupported = TRUE;
    }
    Blitter_APIUnLock();
#else
    isSupported = TRUE;
#endif /* #if 0 */
    DBG((CVR_FRQ, MOD_DAL, "BlitSupport=%d\n", isSupported));
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isSupported;
}

BOOLEAN Blitter_IsFormatSupported (davinci_PixelFormat pixelFormat)
{
    BOOLEAN isSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if (davinci_isValidPixelFormat(pixelFormat) == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "pixel format validation failed pixFormat=%x\n", pixelFormat));

        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isSupported;
    }


    Blitter_APILock(0);

    if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
    {
      isSupported = Blitter_IsFormatSupportedV1 (getDALPixelFormat (pixelFormat), 0);
    }
    else
    {
        DBG((CVR_FTL, MOD_DAL, "BLITTER_CAP_V0 not supported\n"));
    }

    DBG((CVR_FRQ, MOD_DAL, "FormatSupport=%d\n", isSupported));

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isSupported;
}

BOOLEAN Blitter_IsFillOpSupported (davinci_PixelFormat davinciPixelFormat)
{
    BOOLEAN isOpSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if (davinci_isValidPixelFormat(davinciPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed pixFormat=%x\n", davinciPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isOpSupported;
    }

    Blitter_APILock(0);

    if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
    {
        isOpSupported = Blitter_IsFillSupportedV1( getDALPixelFormat (davinciPixelFormat));
    }
    else
    {                 /* BLITTER_CAP_V0 */
        DBG((CVR_FTL, MOD_DAL, "Version V0 not supported\n"));
    }

    DBG((CVR_FRQ, MOD_DAL, "FillSupport=%d\n", isOpSupported));

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}

BOOLEAN Blitter_IsCopyOpSupported ( davinci_PixelFormat srcPixelFormat,
                                    davinci_PixelFormat dstPixelFormat,
                                    BOOLEAN* isGlobalBlendingSupported)
{
    BOOLEAN isOpSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    *isGlobalBlendingSupported = FALSE;

    if (davinci_isValidPixelFormat(srcPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed srcPixelFormat=%x\n", srcPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isOpSupported;
    }

    if (davinci_isValidPixelFormat(dstPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed dstPixelFormat=%x\n", dstPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isOpSupported;
    }

    Blitter_APILock(0);

    if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
    {
        isOpSupported = Blitter_IsCopyOpSupportedV1 (getDALPixelFormat(srcPixelFormat), 0,
                                            getDALPixelFormat(dstPixelFormat),
                                            isGlobalBlendingSupported);
    }
    else
    {                 /* BLITTER_CAP_V0 */
        DBG((CVR_FTL, MOD_DAL, "Version V0 not supported\n"));
    }

    DBG((CVR_FRQ, MOD_DAL, "CopySupport=%d\n", isOpSupported));

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}


/*-----------------------------------------------------------------------------*/
BOOLEAN Blitter_IsResizeOpSupported (davinci_PixelFormat srcPixelFormat,
                                       davinci_PixelFormat dstPixelFormat,
                                       BOOLEAN* isGlobalBlendingSupported)
{
    BOOLEAN isOpSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    *isGlobalBlendingSupported = FALSE;

    if (davinci_isValidPixelFormat(srcPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed srcPixelFormat=%x\n", srcPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isOpSupported;
    }

    if (davinci_isValidPixelFormat(dstPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed dstPixelFormat=%x\n", dstPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isOpSupported;
    }

    Blitter_APILock(0);

    if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
    {
        isOpSupported = Blitter_IsResizeOpSupportedV1 (getDALPixelFormat(srcPixelFormat),
                                              0,  /* We only support that GFXClutFormat */
                                              getDALPixelFormat(dstPixelFormat),
                                              isGlobalBlendingSupported);
    }
    else
    {                 /* BLITTER_CAP_V0 */
        DBG((CVR_FTL, MOD_DAL, "Version V0 not supported\n"));
    }

    DBG((CVR_FRQ, MOD_DAL, "ResizeSupport=%d\n", isOpSupported));

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}


/*-----------------------------------------------------------------------------*/
BOOLEAN Blitter_IsShadeOpSupported (davinci_PixelFormat davinciPixelFormat,
                                      davinci_AlphaBlendRule rule)
{
    BOOLEAN isOpSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    if (davinci_isValidPixelFormat(davinciPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed srcPixelFormat=%x\n", davinciPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    if (davinci_IsRuleValid (rule) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "blend rule validation failed rule=%x\n", rule));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return isOpSupported;
    }

    Blitter_APILock(0);

    if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
    {
        /* shadeAreaCaps [count] is now valid and set to the rule aRule */
        isOpSupported = Blitter_IsShadeOpSupportedV1(getDALPixelFormat (davinciPixelFormat));
        /* else: aRule is a GFX rule but not a CDI rule */
    }
    else
    {                 /* BLITTER_CAP_V0 */
        DBG((CVR_FTL, MOD_DAL, "Version V0 not supported\n"));
    }
    DBG((CVR_FRQ, MOD_DAL, "ShadeSupport=%d\n", isOpSupported));
    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}

BOOLEAN Blitter_IsBlendOpSupported (davinci_PixelFormat srcPixelFormat,
                                    davinci_PixelFormat dstPixelFormat,
                                    davinci_AlphaBlendRule rule,
                                    BOOLEAN* isGlobalBlendingSupported)
{
    BOOLEAN isOpSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    *isGlobalBlendingSupported = FALSE;

    if (davinci_isValidPixelFormat(srcPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed srcPixelFormat=%x\n", srcPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    if (davinci_isValidPixelFormat(dstPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed dstPixelFormat=%x\n", dstPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    if (davinci_IsRuleValid (rule) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "blend rule validation failed rule=%x\n", rule));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    Blitter_APILock(0);

    if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
    {
        isOpSupported = Blitter_IsBlendSupportedV1 (getDALPixelFormat(srcPixelFormat),
                                             0,  /* We only support that GFXClutFormat */
                                             getDALPixelFormat(dstPixelFormat),
                                             rule, isGlobalBlendingSupported);
    }
    else
    {                 /* BLITTER_CAP_V0 */
        DBG((CVR_FTL, MOD_DAL, "Version V0 not supported\n"));
    }

    DBG((CVR_FRQ, MOD_DAL, "BlendSupport=%d\n", isOpSupported));

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}

BOOLEAN Blitter_IsResizeAndBlendOpSupported (davinci_PixelFormat srcPixelFormat,
                                             davinci_PixelFormat dstPixelFormat,
                                             davinci_AlphaBlendRule rule,
                                             BOOLEAN* isGlobalBlendingSupported)
{
    BOOLEAN isOpSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));

    *isGlobalBlendingSupported = FALSE;

    if (davinci_isValidPixelFormat(srcPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed srcPixelFormat=%x\n", srcPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    if (davinci_isValidPixelFormat(dstPixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed dstPixelFormat=%x\n", dstPixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    if (davinci_IsRuleValid (rule) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "blend rule validation failed rule=%x\n", rule));
        DBG((CVR_API, MOD_DAL, "Exit \n"));

        return isOpSupported;
    }

    Blitter_APILock(0);

    if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
    {
        isOpSupported = Blitter_IsResizeAndBlendSupportedV1 (getDALPixelFormat(srcPixelFormat),
                                                      0,  /* We only support that GFXClutFormat */
                                                      getDALPixelFormat(dstPixelFormat),
                                                      rule, isGlobalBlendingSupported);
    }
    else
    {                 /* BLITTER_CAP_V0 */
        DBG((CVR_FTL, MOD_DAL, "Version V0 not supported\n"));
    }

    DBG((CVR_FRQ, MOD_DAL, "ResizeBlendSupport=%d\n", isOpSupported));

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isOpSupported;
}

BOOLEAN Blitter_Is2SrcResizeAndBlendOpSupported (davinci_PixelFormat src1PixelFormat,
                                                 uint32_t src1ClutPixelFormat,
                                                 davinci_PixelFormat src2PixelFormat,
                                                 uint32_t src2ClutPixelFormat,
                                                 davinci_AlphaBlendRule rule,
                                                 davinci_PixelFormat dstPixelFormat,
                                                 BOOLEAN* isGlobalBlendingSupported)
{
    BOOLEAN isOpSupported = FALSE;
    DBG((CVR_API, MOD_DAL, "Enter \n"));
    DBG((CVR_ERR, MOD_DAL, "unimplemented\n"));

    DBG((CVR_FRQ, MOD_DAL, "2SrcResizeBlendSupport=%d\n", isOpSupported));
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return isOpSupported;
}

BOOLEAN Blitter_Is2SrcShadeResizeAndBlendOpSupported (davinci_PixelFormat src1PixelFormat,
                                                      uint32_t src1ClutPixelFormat,
                                                      davinci_PixelFormat src2PixelFormat,
                                                      uint32_t src2ClutPixelFormat,
                                                      davinci_AlphaBlendRule rule,
                                                      davinci_PixelFormat dstPixelFormat,
                                                      BOOLEAN* isGlobalBlendingSupported)
{
    BOOLEAN isOpSupported = FALSE;

    DBG((CVR_API, MOD_DAL, "Enter \n"));
    DBG((CVR_ERR, MOD_DAL, "unimplemented\n"));
    DBG((CVR_FRQ, MOD_DAL, "2SrcShadeResizeBlendSupport=%d\n", isOpSupported));
    DBG((CVR_API, MOD_DAL, "Exit \n"));
    return isOpSupported;
}

int32_t Blitter_GetFormatConstraints (davinci_PixelFormat davincipixelFormat,
                                      uint32_t* XAlignment,
                                      uint32_t* YAlignment,
                                      uint32_t* baseAlignment,
                                      uint32_t* bytesPerLine)
{
    int32_t status = 0;
    uint32_t pixelFormat = 0;
    int32_t count = 0;

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    *XAlignment = 1UL;
    *YAlignment = 1UL;
    *baseAlignment = 4UL;
    *bytesPerLine = 4UL;

    if (davinci_isValidPixelFormat(davincipixelFormat) == FALSE)
    {
        DBG((CVR_FTL, MOD_DAL, "pixel format validation failed pixelFormat=%x\n", davincipixelFormat));
        DBG((CVR_API, MOD_DAL, "Exit \n"));
        return Blitter_Convert2CDIErrorCode(BLITTER_ERR_NOT_SUPPORTED);
    }

    Blitter_APILock(0);

    pixelFormat = getDALPixelFormat(davincipixelFormat);

    /* Convert CDI/GFX pixel format to an index in arrays formatconstraints */
    count = davincipixelFormat - 1;
    if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
    {
        status = Blitter_GetFormatConstraintsV1(pixelFormat, count, XAlignment, YAlignment,
                                       baseAlignment, bytesPerLine);
    }
    else
    {                 /* BLITTER_CAP_V0 */
        status = BLITTER_ERR_UNIMPLEMENTED;
        DBG((CVR_FTL, MOD_DAL, "Version V0 not supported\n"));
    }

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return Blitter_Convert2CDIErrorCode(status);
}



BOOLEAN Blitter_IsScalingSupported (uint8_t srcPixelFormat, int32_t srcWidth, 
                           int32_t srcHeight,uint8_t dstPixelFormat, int32_t dstWidth,int32_t dstHeight)
{
    BOOLEAN isScalingSupported = FALSE;    

    DBG((CVR_API, MOD_DAL, "Enter \n"));

    Blitter_APILock(0);

    if (Blitter_GetCapVersion() == BLITTER_CAP_V1)
    {
        isScalingSupported = Blitter_IsScalingSupportedV1(srcPixelFormat, srcWidth, srcHeight, 
                                                 dstPixelFormat, dstWidth, dstHeight);
    }
    else
    {                 /* BLITTER_CAP_V0 */
        DBG((CVR_FTL, MOD_DAL, "Version V0 not supported\n"));
    }

    DBG((CVR_FRQ, MOD_DAL, "ReSizeScaling Supported=%d\n", isScalingSupported));

    Blitter_APIUnLock();
    DBG((CVR_API, MOD_DAL, "Exit \n"));

    return isScalingSupported;
}



