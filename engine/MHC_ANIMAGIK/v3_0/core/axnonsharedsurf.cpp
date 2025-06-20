/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  animagik
 *  Task/Module Name    :  animagik
 *  Description         :  Class represents the implementation of non-shared surface
 *  File Name           :  axnonsharedsurf.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/
#include "string.h"

#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "axinterpolator.hpp"
#include "nativeanimobject.hpp"
#include "axclient.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "aximage.hpp"
#include "dynamicarray.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "axbasicanimation.hpp"
#include "axutil.hpp"
#include "axhost.hpp"
#include "axnonsharedsurf.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"
#include "axhostinterface.h"

extern "C" void PDdbg_msg(const char *msg, ...);

AX_ERROR_CODE AXNonSharedSurfHost::renderAnimationFrame(AXBasicAnimation *animObj)
{
    AX_BLIT_STRUCT axBlitStructArray = {{0}};
    AX_ERROR_CODE er_code = AX_BAD_PARAM;
    AX_BOOL isClippedAreaVisible = AX_FALSE, isIntersecting = AX_FALSE;
    AXRect intersectRect,clipRect;
    AXFrameProperties *curFrame = animObj->getCurrentFrameProperties();
    AXImage dstImage = animObj->getAnimationConfig().dstImage;
    AXRect dstInRect = dstImage.getInputRect();
    AX_RECT planeOutParams = { 0 };
    
    if(AXSys::pfGetDestOutRect != NULL)
    {        
        AXSys::pfGetDestOutRect( dstImage.getImageHandle(), &planeOutParams);
    }

    axBlitStructArray.srcArea1.bitmapWidth = curFrame->srcImage.getBitmapWidth();
    axBlitStructArray.srcArea1.bitmapHeight = curFrame->srcImage.getBitmapHeight();
    axBlitStructArray.srcArea1.pixelFormat = curFrame->srcImage.getPixelFormat();
    axBlitStructArray.srcArea1.bitmap = curFrame->srcImage.getBitmapBuffer();
    axBlitStructArray.srcArea1.paletteData = curFrame->srcImage.getPaletteData();

    axBlitStructArray.srcArea1.inputRect.x = curFrame->inputRect.x;
    axBlitStructArray.srcArea1.inputRect.y = curFrame->inputRect.y;
    axBlitStructArray.srcArea1.inputRect.width = curFrame->inputRect.width;
    axBlitStructArray.srcArea1.inputRect.height = curFrame->inputRect.height;

    axBlitStructArray.dstArea.bitmapWidth = dstImage.getBitmapWidth();
    axBlitStructArray.dstArea.bitmapHeight = dstImage.getBitmapHeight();
    axBlitStructArray.dstArea.pixelFormat = dstImage.getPixelFormat();
    axBlitStructArray.dstArea.bitmap = dstImage.getBitmapBuffer();
    axBlitStructArray.dstArea.userData = dstImage.getUserData();
    axBlitStructArray.dstArea.paletteData = dstImage.getPaletteData();

    axBlitStructArray.dstArea.inputRect.x = dstInRect.x;
    axBlitStructArray.dstArea.inputRect.y = dstInRect.y;
    axBlitStructArray.dstArea.inputRect.width = dstInRect.width;
    axBlitStructArray.dstArea.inputRect.height = dstInRect.height;
    /*Translating Output rect coordinates according to plane coordinates*/
    axBlitStructArray.outputRect.x = curFrame->outputRect.x + planeOutParams.x;
    axBlitStructArray.outputRect.y = curFrame->outputRect.y + planeOutParams.y;
    axBlitStructArray.outputRect.width = curFrame->outputRect.width;
    axBlitStructArray.outputRect.height = curFrame->outputRect.height;

    DBG((CVR_FRQ, MOD_ANIM, "Render Tag[%d] XYWH[%d %d %d %d] Clr[0x%X] Alpha[%d]\n", animObj->getUserTag(), curFrame->outputRect.x, curFrame->outputRect.y, curFrame->outputRect.width, curFrame->outputRect.height, curFrame->color, curFrame->alpha));
    AXUtil::getIntersection(animObj->getFinalClip(), curFrame->clipArea, &clipRect, &isIntersecting);
    DBG((CVR_FRQ, MOD_ANIM, "Render Anim: animObj->getFinalClip()[%d %d %d %d]  curFrame->clipArea[%d %d %d %d]\n", animObj->getFinalClip().x,animObj->getFinalClip().y,animObj->getFinalClip().width,animObj->getFinalClip().height,curFrame->clipArea.x,curFrame->clipArea.y,curFrame->clipArea.width,curFrame->clipArea.height));

    if(isIntersecting == AX_TRUE)
    {
        /*Translating clip coordinates according to plane position*/
        clipRect.x += planeOutParams.x;
        clipRect.y += planeOutParams.y;

        /*get the intersection of clip and plane output parameters.*/
        AXUtil::getIntersection(clipRect, planeOutParams, &intersectRect, &isIntersecting);
        DBG((CVR_FRQ, MOD_ANIM, "Render Anim: clipRect[%d %d %d %d]	planeOutParams[%d %d %d %d] intersectRect[%d %d %d %d]\n",clipRect.x,clipRect.y,clipRect.width,clipRect.height,planeOutParams.x,planeOutParams.y,planeOutParams.width,planeOutParams.height,intersectRect.x,intersectRect.y,intersectRect.width,intersectRect.height));
        if(isIntersecting == AX_TRUE)
        {
            axBlitStructArray.clipRect.x = intersectRect.x;
            axBlitStructArray.clipRect.y = intersectRect.y;
            axBlitStructArray.clipRect.width = intersectRect.width;
            axBlitStructArray.clipRect.height = intersectRect.height;
            
            axBlitStructArray.blendMode         = AX_BLEND_MODE_SRC_OVER;
            axBlitStructArray.globalAlpha       = curFrame->alpha;
        
            if(animObj->isColorSrcToUse()== AX_TRUE)
            {
                axBlitStructArray.blitMode = AX_BLIT_MODE_FILL_AREA;
                axBlitStructArray.color             = curFrame->color;
            }
            else
            {
                axBlitStructArray.blitMode = AX_BLIT_MODE_RESIZE_BLEND_AREA;
            }
            
            DBG((CVR_FRQ, MOD_ANIM, "Render Anim: Tag = %d output[%d %d %d %d]\n", animObj->getUserTag(),  axBlitStructArray.outputRect.x, axBlitStructArray.outputRect.y,
                                                    axBlitStructArray.outputRect.width, axBlitStructArray.outputRect.height));
            
            AXRect blitInput(axBlitStructArray.srcArea1.inputRect);
            AXRect blitOutput(axBlitStructArray.outputRect);
            
            er_code = AXUtil::applyClipOnSourceAndDestination(intersectRect, &blitInput, &blitOutput, &isClippedAreaVisible);
            
            if(isClippedAreaVisible == AX_TRUE)
            {
                axBlitStructArray.outputRect.x = blitOutput.x ;
                axBlitStructArray.outputRect.y = blitOutput.y;
                axBlitStructArray.outputRect.width = blitOutput.width;
                axBlitStructArray.outputRect.height = blitOutput.height;
                
                axBlitStructArray.srcArea1.inputRect.x = blitInput.x;
                axBlitStructArray.srcArea1.inputRect.y = blitInput.y;
                axBlitStructArray.srcArea1.inputRect.width = blitInput.width;
                axBlitStructArray.srcArea1.inputRect.height = blitInput.height;
            }
            
            if((er_code == AX_OK) && (isClippedAreaVisible == AX_TRUE))
            {
                er_code = AXHost_RenderImageList(&axBlitStructArray, 1);
            }
        }
    }
    return er_code;
}

AX_ERROR_CODE AXNonSharedSurfHost::clearFrame(AXBasicAnimation *animObj, AX_BOOL isClearReqd)
{
    AX_ERROR_CODE er_code = AX_OK;
    AXRect outRect(animObj->getPrevFrameProperties()->outputRect);

    if ((animObj->getPrevFrameProperties()->outputRect.width != 0) || (animObj->getPrevFrameProperties()->outputRect.height != 0))
    {
        AXUtil::updateDirtyRect(animObj, &outRect);
    }

    return er_code;
}

AX_ERROR_CODE AXNonSharedSurfHost::renderAnimToCanvas(AXBasicAnimation *animObj, AXImage *lastFrameCacheCanvas)
{
    AX_BLIT_STRUCT axBlitStructArray = {{0}};
    AX_ERROR_CODE er_code = AX_BAD_PARAM;
    AX_BOOL isClippedAreaVisible = AX_FALSE, isIntersecting = AX_FALSE;
    AXRect intersectRect;
    AXFrameProperties *curFrame = animObj->getCurrentFrameProperties();
    AXRect lastFrameInRect = lastFrameCacheCanvas->getInputRect();

    if(lastFrameCacheCanvas != NULL)
    {
        axBlitStructArray.srcArea1.bitmapWidth = curFrame->srcImage.getBitmapWidth();
        axBlitStructArray.srcArea1.bitmapHeight = curFrame->srcImage.getBitmapHeight();
        axBlitStructArray.srcArea1.pixelFormat = curFrame->srcImage.getPixelFormat();
        axBlitStructArray.srcArea1.bitmap = curFrame->srcImage.getBitmapBuffer();
        axBlitStructArray.srcArea1.paletteData = curFrame->srcImage.getPaletteData();

        axBlitStructArray.srcArea1.inputRect.x = curFrame->inputRect.x;
        axBlitStructArray.srcArea1.inputRect.y = curFrame->inputRect.y;
        axBlitStructArray.srcArea1.inputRect.width = curFrame->inputRect.width;
        axBlitStructArray.srcArea1.inputRect.height = curFrame->inputRect.height;

        axBlitStructArray.dstArea.bitmapWidth = lastFrameCacheCanvas->getBitmapWidth();
        axBlitStructArray.dstArea.bitmapHeight = lastFrameCacheCanvas->getBitmapHeight();
        axBlitStructArray.dstArea.pixelFormat = lastFrameCacheCanvas->getPixelFormat();
        axBlitStructArray.dstArea.bitmap = lastFrameCacheCanvas->getBitmapBuffer();
        axBlitStructArray.dstArea.userData = lastFrameCacheCanvas->getUserData();
        axBlitStructArray.dstArea.paletteData = lastFrameCacheCanvas->getPaletteData();

        axBlitStructArray.dstArea.inputRect.x = lastFrameInRect.x;
        axBlitStructArray.dstArea.inputRect.y = lastFrameInRect.y;
        axBlitStructArray.dstArea.inputRect.width = lastFrameInRect.width;
        axBlitStructArray.dstArea.inputRect.height = lastFrameInRect.height;

        axBlitStructArray.outputRect.x = curFrame->outputRect.x;
        axBlitStructArray.outputRect.y = curFrame->outputRect.y;
        axBlitStructArray.outputRect.width = curFrame->outputRect.width;
        axBlitStructArray.outputRect.height = curFrame->outputRect.height;

        AXUtil::getIntersection(animObj->getFinalClip(), curFrame->clipArea, &intersectRect, &isIntersecting);

        if(isIntersecting == AX_TRUE)
        {
            axBlitStructArray.clipRect.x = intersectRect.x;
            axBlitStructArray.clipRect.y = intersectRect.y;
            axBlitStructArray.clipRect.width = intersectRect.width;
            axBlitStructArray.clipRect.height = intersectRect.height;

            axBlitStructArray.blendMode         = AX_BLEND_MODE_SRC_OVER;
            axBlitStructArray.globalAlpha       = curFrame->alpha;


            if(animObj->isColorSrcToUse()== AX_TRUE)
            {
                axBlitStructArray.blitMode = AX_BLIT_MODE_FILL_AREA;
                axBlitStructArray.color             = curFrame->color;
            }
            else
            {
                axBlitStructArray.blitMode = AX_BLIT_MODE_RESIZE_BLEND_AREA;
            }

            AXRect blitInput(axBlitStructArray.srcArea1.inputRect);
            AXRect blitOutput(axBlitStructArray.outputRect);

            er_code = AXUtil::applyClipOnSourceAndDestination(intersectRect, &blitInput, &blitOutput, &isClippedAreaVisible);

            if(isClippedAreaVisible == AX_TRUE)
            {
                axBlitStructArray.outputRect.x = blitOutput.x;
                axBlitStructArray.outputRect.y = blitOutput.y;
                axBlitStructArray.outputRect.width = blitOutput.width;
                axBlitStructArray.outputRect.height = blitOutput.height;

                axBlitStructArray.srcArea1.inputRect.x = blitInput.x;
                axBlitStructArray.srcArea1.inputRect.y = blitInput.y;
                axBlitStructArray.srcArea1.inputRect.width = blitInput.width;
                axBlitStructArray.srcArea1.inputRect.height = blitInput.height;
            }

            if((er_code == AX_OK) && (isClippedAreaVisible == AX_TRUE))
            {
                er_code = AXHost_RenderImageList(&axBlitStructArray, 1);
            }

        }

    }
    return er_code;

}

AX_ERROR_CODE AXNonSharedSurfHost::clearAnimPlane(AXImage *destPlane, AXRect *clearRect, AX_BOOL isClearRequired)
{
    AX_BLIT_STRUCT axBlitStructArray = {{0}};
    AX_ERROR_CODE er_code = AX_OK;
    AXRect inputRect = destPlane->getInputRect();

    if(isClearRequired == AX_TRUE)
    {
        DBG((CVR_FRQ, MOD_ANIM, "Clear Anim Plane: output[%d %d %d %d]\n", clearRect->x, clearRect->y, clearRect->width, clearRect->height));

        if((clearRect->width > 0) || (clearRect->height > 0))
        {
            memset((void *) &axBlitStructArray, 0, sizeof(axBlitStructArray));

            axBlitStructArray.dstArea.bitmapWidth = destPlane->getBitmapWidth();
            axBlitStructArray.dstArea.bitmapHeight = destPlane->getBitmapHeight();
            axBlitStructArray.dstArea.pixelFormat = destPlane->getPixelFormat();
            axBlitStructArray.dstArea.bitmap = destPlane->getBitmapBuffer();
            axBlitStructArray.dstArea.paletteData = destPlane->getPaletteData();
            axBlitStructArray.dstArea.userData = destPlane->getUserData();

            axBlitStructArray.dstArea.inputRect.x = inputRect.x;
            axBlitStructArray.dstArea.inputRect.y = inputRect.y;
            axBlitStructArray.dstArea.inputRect.width = inputRect.width;
            axBlitStructArray.dstArea.inputRect.height = inputRect.height;

            axBlitStructArray.clipRect.x = inputRect.x;
            axBlitStructArray.clipRect.y = inputRect.y;
            axBlitStructArray.clipRect.width = inputRect.width;
            axBlitStructArray.clipRect.height = inputRect.height;

            axBlitStructArray.outputRect.x = clearRect->x;
            axBlitStructArray.outputRect.y = clearRect->y;
            axBlitStructArray.outputRect.width = clearRect->width;
            axBlitStructArray.outputRect.height = clearRect->height;
            axBlitStructArray.color = 0x00000000;
            axBlitStructArray.globalAlpha       = AX_ALPHA_MAX;

            axBlitStructArray.blitMode          = AX_BLIT_MODE_FILL_AREA;
            er_code = AXHost_RenderImageList(&axBlitStructArray, 1);
        }
    }

    return er_code;
}

AX_ERROR_CODE AXNonSharedSurfHost::blitUserCanvasToVisibleScreen(AXImage *srcData, AXImage *visibleScreen)
{
    AX_BLIT_STRUCT axBlitStructArray = {{0}};
    AX_ERROR_CODE er_code = AX_OK;
    AXRect srcInputRect = srcData->getInputRect();
    AXRect visibleInputRect = visibleScreen->getInputRect();

    if((srcData != NULL) && (visibleScreen != NULL))
    {
        axBlitStructArray.srcArea1.bitmapWidth = srcData->getBitmapWidth();
        axBlitStructArray.srcArea1.bitmapHeight = srcData->getBitmapHeight();
        axBlitStructArray.srcArea1.pixelFormat = srcData->getPixelFormat();
        axBlitStructArray.srcArea1.bitmap = srcData->getBitmapBuffer();
        axBlitStructArray.srcArea1.paletteData = srcData->getPaletteData();

        axBlitStructArray.srcArea1.inputRect.x = srcInputRect.x;
        axBlitStructArray.srcArea1.inputRect.y = srcInputRect.y;
        axBlitStructArray.srcArea1.inputRect.width = srcInputRect.width;
        axBlitStructArray.srcArea1.inputRect.height = srcInputRect.height;

        axBlitStructArray.dstArea.bitmapWidth = visibleScreen->getBitmapWidth();
        axBlitStructArray.dstArea.bitmapHeight = visibleScreen->getBitmapHeight();
        axBlitStructArray.dstArea.pixelFormat = visibleScreen->getPixelFormat();
        axBlitStructArray.dstArea.bitmap = visibleScreen->getBitmapBuffer();
        axBlitStructArray.dstArea.userData = visibleScreen->getUserData();
        axBlitStructArray.dstArea.paletteData = visibleScreen->getPaletteData();

        axBlitStructArray.dstArea.inputRect.x = visibleInputRect.x;
        axBlitStructArray.dstArea.inputRect.y = visibleInputRect.y;
        axBlitStructArray.dstArea.inputRect.width = visibleInputRect.width;
        axBlitStructArray.dstArea.inputRect.height = visibleInputRect.height;

        axBlitStructArray.outputRect.x = srcInputRect.x;
        axBlitStructArray.outputRect.y = srcInputRect.y;
        axBlitStructArray.outputRect.width = srcInputRect.width;
        axBlitStructArray.outputRect.height = srcInputRect.height;

        axBlitStructArray.blendMode         = AX_BLEND_MODE_SRC_OVER;
        axBlitStructArray.globalAlpha       = AX_ALPHA_MAX;
        axBlitStructArray.blitMode = AX_BLIT_MODE_RESIZE_BLEND_AREA;

        er_code = AXHost_RenderImageList(&axBlitStructArray, 1);
    }
    return er_code;
}

