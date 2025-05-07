/*****************************************************************************
 *
 *  tsdc.c - Implements TsDC object.
 *
 *  Copyright (C) 2003, 2009, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"
#include "tsdc.h"

/***** TsDC base class functions *****/

TsResult
TsDC_init(TsDC *dc, TS_CONST TsDC_Funcs *f, TsMemMgr *memMgr)
{
    TsResult result;

    dc->alpha = 0xFF;
    dc->alphaTransferBitsPerPixel = 0xFF;
    dc->gamma = TS_FIXED_ONE;
    dc->memMgr = memMgr;
    dc->func = f;
    dc->isClipRectDefined = FALSE;
    dc->gammaT = NULL;
    dc->invgammaT = NULL;
    dc->colorIconCallback.view = NULL;
    dc->colorIconCallback.drawColorIcon = NULL;

    /* Initialize the clipping rectangle */
    result = TsDC_setClipRect(dc, NULL);

    return result;
}

TsResult
TsDC_done(TsDC *dc)
{
    if (dc->gammaT != NULL)
    {
        TsMemMgr_free(dc->memMgr, dc->gammaT);
        dc->gammaT = NULL;
    }
    /* Only one allocation was made for both gammaT and invgammaT */

    return TS_OK;
}


/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsResult
TsDC_getClipRect(TS_CONST TsDC *dc, TsRect *clipRect, TsBool *haveClip)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(clipRect);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(haveClip);

    if (dc->isClipRectDefined == FALSE)
    {
        *haveClip = FALSE;
    }
    else
    {
        *clipRect = dc->clipRect;
        *haveClip = TRUE;
    }
    return TS_OK;
}

TsResult
TsDC_setClipRect(TsDC *dc, TS_CONST TsRect *clipRect)
{
    TsBool haveClip;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);

    result = TS_OK;
    haveClip = FALSE;
    if (clipRect == NULL)
    {
        result = TsDC_getDeviceClip(dc, &dc->clipRect, &haveClip);
        if((result == TS_OK) && haveClip)
        {
            dc->isClipRectDefined = TRUE;
        }
        else
        {
            dc->isClipRectDefined = FALSE;
        }
    }
    else
    {
        dc->clipRect = *clipRect;
        dc->isClipRectDefined = TRUE;
    }
    return result;
}


#include "math.h"  /* temporary */

TsResult
TsDC_setGamma(TsDC *dc, TsFixed gamma)
{
    int i;
    double gamma_f, invgamma_f;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);

    /* If value is invalid then set the gamma to default value: 1.0 */
    if (gamma <= 0)
        gamma = TS_FIXED_ONE;

    if ((gamma != dc->gamma) || ((gamma != TS_FIXED_ONE) && (dc->gamma != TS_FIXED_ONE)))
    {
        TsByte *gammaT, *invgammaT;

        if (dc->gammaT == NULL)
        {
            gammaT = TsMemMgr_malloc(dc->memMgr, 2*256);
            if (gammaT == NULL)
                return(TS_ERR_MALLOC_FAIL);

            invgammaT = &gammaT[256];

            dc->gammaT = gammaT;
            dc->invgammaT = invgammaT;
        }
        else
        {
            gammaT = dc->gammaT;
            invgammaT = dc->invgammaT;
        }

        dc->gamma = gamma;
        dc->invgamma = TsFixed_div(1, gamma);

        gamma_f = (double)gamma / 65536.0;
        invgamma_f = 1.0 / gamma_f;
        dc->gamma = gamma;

        for (i = 0; i<256; i++)
        {
            *gammaT++ = (TsByte)((pow(((double)i / 255.0), gamma_f) * 255.0) + 0.5);
            *invgammaT++ = (TsByte)((pow(((double)i / 255.0), invgamma_f) * 255.0) + 0.5);
        }
    }

    return(TS_OK);
}


static TS_CONST TsByte alphaT_1[2] = {0, 255};
static TS_CONST TsByte alphaT_2[4] = {0, 85, 170, 255};
static TS_CONST TsByte alphaT_4[16] = {0, 17, 34, 51, 68, 85, 102, 119, 136, 153, 170, 187, 204, 221, 238, 255}; /* Linear */


TS_CONST TsByte *
TsDC_getAlphaTransfer(TsDC *dc, TsByte alpha, TsInt32 bitsPerPixel)
{
    int i, n;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(dc);

    if (dc->gamma == TS_FIXED_ONE && alpha == 0xFF)
    {
        switch(bitsPerPixel)
        {
        case 1:
            return(alphaT_1);
        case 2:
            return(alphaT_2);
        case 4:
            return(alphaT_4);
        default:
            ; /* do nothing */
        }
    }

    if (alpha != dc->alpha || bitsPerPixel != dc->alphaTransferBitsPerPixel)
    {
        dc->alphaTransferBitsPerPixel = (TsByte)MIN(bitsPerPixel, 8);
        dc->alpha = alpha;
        n = 1U << dc->alphaTransferBitsPerPixel;

        for (i = 0; i<n; i++)
        {
            if (n>1)
                dc->alphaT[i] = (TsByte)((i * alpha) / (n-1));
        }
    }

    return(dc->alphaT);
}

TS_EXPORT(TsResult)
TsDC_registerColorIconCallback(TsDC *dc, TsDC_colorIconCallback colorIconCallback)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(colorIconCallback.drawColorIcon);

    dc->colorIconCallback.view = colorIconCallback.view;
    dc->colorIconCallback.drawColorIcon = colorIconCallback.drawColorIcon;

    return TS_OK;
}

TS_EXPORT(TsResult)
TsDC_unregisterColorIconCallback(TsDC *dc)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);

    dc->colorIconCallback.view = NULL;
    dc->colorIconCallback.drawColorIcon = NULL;

    return TS_OK;
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
