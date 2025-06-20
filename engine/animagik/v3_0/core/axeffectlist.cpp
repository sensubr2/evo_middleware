
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axinterpolator.hpp"
#include "axrect.hpp"
#include "nativeanimobject.hpp"
#include "aximage.hpp"
#include "dynamicarray.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "axbasicanimation.hpp"
#include "axabstracteffect.hpp"
#include "axutil.hpp"
#include "axinterpolator.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

#define ALPHA_DEFAULT 255


void AXEffectList::addEffect(AXAbstractEffect *effect)
{
    animEffectList->push_back(effect); // add the new effect to the list
}

AX_ERROR_CODE AXEffectList::copy(AXEffectList *src)
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractEffect *effectIterObj;

    listSize = src->animEffectList->getSize();

    if(listSize == 0)
    {
        return AX_ERROR;
    }

    while(count < listSize)
    {
        effectIterObj = src->animEffectList->getData(count);
        animEffectList->push_back(effectIterObj);
        count++;
    }

    /*Empty the current list*/
    src->animEffectList->clear();
	return AX_OK;
}

AX_BOOL AXEffectList::isEmpty()
{
	AX_INT32 listSize = 0;
	AX_BOOL retStatus = AX_FALSE;
		
    listSize = animEffectList->getSize();

    if(listSize == 0)
    {
        retStatus = AX_TRUE;
    }

	return retStatus;
}

void AXEffectList::removeAll()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractEffect *effectIterObj;

    listSize = animEffectList->getSize();

    if(listSize == 0)
    {
        return;
    }

    while(count < listSize)
    {
        effectIterObj = animEffectList->getData(count);
        delete effectIterObj;
        count++;
    }

    /*Empty the current list*/
    animEffectList->clear();
}

AX_ERROR_CODE AXEffectList::applyCurrentFrameProp(AX_UINT32 currentProgressionTime, AXBasicAnimation *animObj)
{
    AXFrameProperties *currentFrame = animObj->getCurrentFrameProperties();
    AX_ERROR_CODE status = AX_OK;
    AX_INT32 listSize = 0, count = 0;
    AXAbstractEffect *effectIterObj;

    listSize = animEffectList->getSize();

    if(listSize == 0)
    {
        return AX_BAD_PARAM;
    }

    if (currentProgressionTime == 0) // at intial time fill the frame with default params
    {
        currentFrame->outputRect.x = animObj->getAnimationConfig().outputStartX;
        currentFrame->outputRect.y = animObj->getAnimationConfig().outputStartY;
        currentFrame->outputRect.width = animObj->getAnimationConfig().outputStartWidth;
        currentFrame->outputRect.height = animObj->getAnimationConfig().outputStartHeight;

        currentFrame->srcImage = animObj->getAnimationConfig().srcImage;
        currentFrame->inputRect = animObj->getAnimationConfig().srcImage.getInputRect();
        currentFrame->alpha = ALPHA_DEFAULT;
        currentFrame->clipArea = animObj->getFinalClip();
    }


    while(count < listSize)
    {
        effectIterObj = animEffectList->getData(count);
        effectIterObj->applyCurrentFrameProp(currentProgressionTime, animObj); // iterate the list for all different effect and apply the current properties for it
        count++;
    }

    DBG((CVR_FRQ, MOD_EFFECT, "currentProgressionTime[%d] current frame outputRect x[%d] y[%d] w[%d] h[%d]\n",currentProgressionTime, \
                                currentFrame->outputRect.x, currentFrame->outputRect.y, currentFrame->outputRect.width, currentFrame->outputRect.height));
    DBG((CVR_FRQ, MOD_EFFECT, "current frame inputRect x[%d] y[%d] w[%d] h[%d]\n", \
                                currentFrame->inputRect.x, currentFrame->inputRect.y, currentFrame->inputRect.width, currentFrame->inputRect.height));
    DBG((CVR_FRQ, MOD_EFFECT, "current frame clipArea x[%d] y[%d] w[%d] h[%d]\n", \
                                currentFrame->clipArea.x, currentFrame->clipArea.y, currentFrame->clipArea.width, currentFrame->clipArea.height));
    DBG((CVR_FRQ, MOD_EFFECT, "current frame alpha[%d] color[%x]\n", currentFrame->alpha, currentFrame->color));
    DBG((CVR_API, MOD_EFFECT, "applyCurrentFrameProp Exit with status[%d]\n", status));
    return status;
}

AX_ERROR_CODE AXEffectList::applyStartFrameProp(AXBasicAnimation *animObj)
{
	return AXEffectList::applyCurrentFrameProp(0, animObj); // send the intial frame params
}

AX_ERROR_CODE AXEffectList::applyEndFrameProp(AXBasicAnimation *animObj)
{
	if (animObj->getAnimationConfig().loopPlayMode == 1)
		return AXEffectList::applyCurrentFrameProp(0, animObj); // send the intial frame params if it is to and fro
	else
		return AXEffectList::applyCurrentFrameProp(animObj->getUpdatedDuration(), animObj); // send the final frame params otherwise
}

AX_ERROR_CODE AXEffectList::setStartEffect(AXFrameProperties *currentFrame)
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractEffect *effectIterObj;

    listSize = animEffectList->getSize();

    if(listSize == 0)
    {
        return AX_BAD_PARAM;
    }

    while(count < listSize)
    {
        effectIterObj = animEffectList->getData(count);
        effectIterObj->setStartEffect(currentFrame); // iterate the list for all different effect and apply the current properties for it
        count++;
    }
    return AX_OK;
}

AX_ERROR_CODE AXEffectList::resetEffect()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractEffect *effectIterObj;

    listSize = animEffectList->getSize();

    if(listSize == 0)
    {
        return AX_BAD_PARAM;
    }

    while(count < listSize)
    {
        effectIterObj = animEffectList->getData(count);
        effectIterObj->resetEffect(); // iterate the list for all different effect and apply the current properties for it
        count++;
    }

    return AX_OK;
}


