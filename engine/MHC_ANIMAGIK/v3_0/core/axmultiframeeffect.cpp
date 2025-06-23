/* ***********************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************
*
*  Task/Module Name	:	Animagik
*  File Name        :	axmultiframeeffect.cpp
*  Description		:	Interface to define multiframe effect in animagik
*  Author		    :	Isha Dave
*
***************************************************************************************/

#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "aximage.hpp"
#include "axinterpolator.hpp"
#include "nativeanimobject.hpp"
#include "dynamicarray.hpp"
#include "axclient.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "axbasicanimation.hpp"
#include "axabstracteffect.hpp"
#include "axmultiframeeffect.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"


AXMultiFrameEffect::AXMultiFrameEffect(AXImage *srcImageFrames, AX_UINT32 totalFrames)
{
    this->srcImage = srcImageFrames;
    this->totalFrames = totalFrames;

    DBG((CVR_FRQ, MOD_EFFECT, "Constructor with totalFrames[%d]\n",totalFrames));
    DBG((CVR_API, MOD_EFFECT, "Constructor Exit\n"));
}

AX_ERROR_CODE AXMultiFrameEffect::applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj)
{
    AX_INT32 currentFrameIndex = 0;
    AX_ERROR_CODE status = AX_OK;
    AXFrameProperties *currentFrame;

    if (currentProgressionTime == 0)
        currentFrameIndex = 0;
    else if (currentProgressionTime >= animObj->getUpdatedDuration())
        currentFrameIndex = this->totalFrames - 1;
    else
        currentFrameIndex = ((this->totalFrames - 1) * currentProgressionTime) / animObj->getUpdatedDuration();

    currentFrame = animObj->getCurrentFrameProperties();
    currentFrame->srcImage = this->srcImage[currentFrameIndex];
    currentFrame->inputRect = this->srcImage[currentFrameIndex].getInputRect();

    DBG((CVR_FRQ, MOD_EFFECT, "MultiframeEffect currentFrame index - %x\n",currentFrameIndex));
    DBG((CVR_API, MOD_EFFECT, "applyCurrentFrameProp Exit with status[%d]\n", status));

    return status;
}

AX_ERROR_CODE AXMultiFrameEffect::setStartEffect(AXFrameProperties *currentframe)
{
    return AX_OK; //  multiframe effect
}

AXMultiFrameEffect::~AXMultiFrameEffect()
{
    DBG((CVR_API, MOD_EFFECT, "MFE Destructor Enter\n"));

    delete[] srcImage;
    DBG((CVR_FRQ, MOD_EFFECT, "MFE Destructor totalFrames[%d]\n",totalFrames));   
    DBG((CVR_API, MOD_EFFECT, "MFE Destructor Exit\n"));

}

