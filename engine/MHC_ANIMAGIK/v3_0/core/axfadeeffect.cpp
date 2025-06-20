/* ***************************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************************
*
*  Task/Module Name    :  Animagik
*  File Name           :  axfadeeffect.cpp
*  Description         :  It contains fade effect class to support fade in Animagik
*  Author              :  Isha Dave
*
******************************************************************************************/

#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "axinterpolator.hpp"
#include "aximage.hpp"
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
#include "axfadeeffect.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

AXFadeEffect::AXFadeEffect(AX_UINT8 startAlpha, AX_UINT8 endAlpha)
{
    this->startAlpha = startAlpha;
    this->endAlpha = endAlpha;

    userStartAlpha = startAlpha;
    userEndAlpha = endAlpha;

    this->stillEffect = AX_FALSE;

	if (startAlpha == endAlpha)
		this->stillEffect = AX_TRUE;

	DBG((CVR_FRQ, MOD_EFFECT, "Constructor with startAlpha[%d] endAlpha[%d]\n",startAlpha, endAlpha));
	DBG((CVR_API, MOD_EFFECT, " Constructor Exit\n"));
}

AX_ERROR_CODE AXFadeEffect::applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj)
{
	AXFrameProperties *currentFrame = NULL;
	AX_INT32 alphaRange = 0;
	AX_INT32 currentAlpha = 0;
	AX_ERROR_CODE status = AX_OK;

	if ((this->stillEffect) || (currentProgressionTime == 0))
	{
		currentAlpha = this->startAlpha; // initial time return start params or for still effect
	}
	else if (currentProgressionTime >= animObj->getUpdatedDuration())
	{
		currentAlpha = this->endAlpha; // final time return end params
	}
	else // nothing above works so compute
	{
		AX_INT32 animDuration = animObj->getUpdatedDuration();

    	alphaRange = this->endAlpha - this->startAlpha;
		currentAlpha = (this->startAlpha * animDuration + (alphaRange * currentProgressionTime)) / animDuration;


        //PDdbg_msg("currentAlpha:%d\n", currentAlpha);
	}

    //PDdbg_msg("Cur Time: %d transitionStartAlpha: %d transitionEndAlpha:%d alphaRange:%d\n", currentProgressionTime, startAlpha, endAlpha, alphaRange);
	/* fill the application current frame properties with effect current params */
	currentFrame = animObj->getCurrentFrameProperties();
	currentFrame->alpha = (AX_UINT8)currentAlpha;

	
    DBG((CVR_FRQ, MOD_EFFECT, "currentProgressionTime[%d] currentAlpha[%d]\n",currentProgressionTime, currentAlpha));
	DBG((CVR_API, MOD_EFFECT, "applyCurrentFrameProp Exit with status[%d]\n", status));
	return status;
}

AX_ERROR_CODE AXFadeEffect::setStartEffect(AXFrameProperties *currentFrame)
{
	if (currentFrame != NULL)
	{
		this->startAlpha = currentFrame->alpha;
		endAlpha = userEndAlpha;

		stillEffect = AX_FALSE;

		if (startAlpha == endAlpha)
			stillEffect = AX_TRUE;

		DBG((CVR_FRQ, MOD_EFFECT, "start fade value[%d]\n", this->startAlpha));
		DBG((CVR_API, MOD_EFFECT, "setStartEffect Exit with status[%d]\n", AX_OK));

		return AX_OK;
    }
	else
    {
		    DBG((CVR_API, MOD_EFFECT, "setStartEffect Exit with status[%d]\n", AX_BAD_PARAM));
		    return AX_BAD_PARAM;
    }
}

AX_ERROR_CODE AXFadeEffect::resetEffect()
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;

    DBG((CVR_API, MOD_EFFECT, "resetEffect Enter\n"));

    startAlpha = userStartAlpha;
    endAlpha = userEndAlpha;

    this->stillEffect = AX_FALSE;

	if (startAlpha == endAlpha)
		this->stillEffect = AX_TRUE;    

    DBG((CVR_API, MOD_EFFECT, "resetEffect Exit with status[%d]\n", errorCode));
    return errorCode;
}

