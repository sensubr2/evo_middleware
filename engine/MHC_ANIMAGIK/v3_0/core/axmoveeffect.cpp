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
*  File Name           :  axmoveeffect.cpp
*  Description         :  It contains move effect class to support move in Animagik
*  Author              :  Isha Dave
*
******************************************************************************************/
#include "string.h"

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
#include "axmoveeffect.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"



AXMoveEffect::AXMoveEffect(AX_Position startPosition, AX_Position endPosition)
{
	userStartPosition = this->startPosition = startPosition;
	userEndPosition = this->endPosition = endPosition;
    
	this->stillEffect = AX_FALSE;

	if (!(memcmp(&startPosition, &endPosition, sizeof(startPosition))))
		this->stillEffect = AX_TRUE;

	DBG((CVR_FRQ, MOD_EFFECT, "Constructor with startPosition x[%d] y[%d] endPosition x[%d] y[%d]\n", startPosition.x, startPosition.y, endPosition.x, endPosition.y));
	DBG((CVR_API, MOD_EFFECT, " Constructor Exit\n"));
}

AX_ERROR_CODE AXMoveEffect::applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj)
{
	AXFrameProperties *currentFrame = (AXFrameProperties *)NULL;
	AX_Position rangePosition = {0};
	AX_Position currentPosition = {0};
	AX_ERROR_CODE status = AX_OK;

	if ((this->stillEffect) || (currentProgressionTime == 0))
	{
		currentPosition = this->startPosition; // initial time return start params or for still effect
	}
	else if (currentProgressionTime >= animObj->getUpdatedDuration())
	{
		currentPosition = this->endPosition; // final time return end params
	}
	else // nothing above works so compute
	{
		 AX_INT32 animDuration = animObj->getUpdatedDuration();

		rangePosition.x = this->endPosition.x - this->startPosition.x;
		rangePosition.y = this->endPosition.y - this->startPosition.y;

		currentPosition.x = ((this->startPosition.x * animDuration) + (rangePosition.x * currentProgressionTime)) / animDuration;
		currentPosition.y = ((this->startPosition.y * animDuration) + (rangePosition.y * currentProgressionTime)) / animDuration;
	}
    
	/* fill the application current frame properties with effect current params */
	currentFrame = animObj->getCurrentFrameProperties();
	currentFrame->outputRect.x = currentPosition.x;
	currentFrame->outputRect.y = currentPosition.y;
	DBG((CVR_FRQ, MOD_EFFECT, "currentProgressionTime[%d] currentPosition x[%d] y[%d]\n",currentProgressionTime, currentPosition.x, currentPosition.y));
	DBG((CVR_API, MOD_EFFECT, "applyCurrentFrameProp Exit with status[%d]\n", status));
	return status;
}

AX_ERROR_CODE AXMoveEffect::setStartEffect(AXFrameProperties *currentFrame)
{
	if (currentFrame != NULL)
	{
		this->startPosition.x = currentFrame->outputRect.x;
		this->startPosition.y = currentFrame->outputRect.y;

		stillEffect = AX_FALSE;

		if (!(memcmp(&startPosition, &endPosition, sizeof(startPosition))))
			stillEffect = AX_TRUE;

		DBG((CVR_FRQ, MOD_EFFECT, "start move value x[%d] y[%d]\n", this->startPosition.x, this->startPosition.y));
		DBG((CVR_API, MOD_EFFECT, "setStartEffect Exit with status[%d]\n", AX_OK));

		return AX_OK;
	}
	else
	{
		DBG((CVR_API, MOD_EFFECT, "setStartEffect Exit with status[%d]\n", AX_BAD_PARAM));
		return AX_BAD_PARAM;
	}

}

/*ReSet the effect properties after the Reverse*/
AX_ERROR_CODE AXMoveEffect::resetEffect()
{
    startPosition = userStartPosition;
    endPosition = userEndPosition;
    this->stillEffect = AX_FALSE;

    if (!(memcmp(&startPosition, &endPosition, sizeof(startPosition))))
        this->stillEffect = AX_TRUE;


    return AX_OK;
}

