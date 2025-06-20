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
*  File Name        :	axclipeffect.cpp
*  Description		:	It contains clip effect class in Animagik
*  Author		    :	Isha Dave
*
***************************************************************************************/
#include "string.h"

#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axinterpolator.hpp"
#include "axrect.hpp"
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
#include "axclipeffect.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"


AXClipEffect::AXClipEffect(AXRect startClipRect, AXRect endClipRect)
{
	this->startClipRect = startClipRect;
	this->endClipRect = endClipRect;
	this->stillEffect = AX_FALSE;

	if (!(memcmp(&startClipRect, &endClipRect, sizeof(startClipRect))))
		this->stillEffect = AX_TRUE;

	DBG((CVR_FRQ, MOD_EFFECT, "Constructor with startRect - x[%d] y[%d] w[%d] h[%d] endRect - x[%d] y[%d] w[%d] h[%d]\n", \
											startClipRect.x, startClipRect.y, startClipRect.width, startClipRect.height, \
											endClipRect.x, endClipRect.y, endClipRect.width, endClipRect.height ));
	DBG((CVR_FRQ, MOD_EFFECT, " stillEffect flag - %d\n",this->stillEffect));
	DBG((CVR_API, MOD_EFFECT, " Constructor Exit\n"));
}

AX_ERROR_CODE AXClipEffect::applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj)
{
	AXFrameProperties *currentFrame;
	AXRect rangeClipRect;
	AXRect currentClipRect;
	AX_ERROR_CODE status = AX_BAD_PARAM;

	if ((this->stillEffect) || (currentProgressionTime == 0))
	{
		currentClipRect = this->startClipRect; // intial time return start params or still params
		status = AX_OK;
	}
	else if (currentProgressionTime >= animObj->getUpdatedDuration())
	{
		currentClipRect = this->endClipRect; // final time return end params
		status = AX_OK;
	}
	else // nothing above worked so compute
	{
        AX_INT32 animDuration = animObj->getUpdatedDuration();

		rangeClipRect.x = this->endClipRect.x - this->startClipRect.x;
		rangeClipRect.y = this->endClipRect.y - this->startClipRect.y;
		rangeClipRect.width = this->endClipRect.width - this->startClipRect.width;
		rangeClipRect.height = this->endClipRect.height - this->startClipRect.height;

		currentClipRect.x = ((this->startClipRect.x * animDuration) + (rangeClipRect.x * currentProgressionTime)) / animDuration;
		currentClipRect.y = ((this->startClipRect.y * animDuration) + (rangeClipRect.y * currentProgressionTime)) / animDuration;
		currentClipRect.width = ((this->startClipRect.width * animDuration) + (rangeClipRect.width * currentProgressionTime)) / animDuration;
		currentClipRect.height = ((this->startClipRect.height * animDuration) + (rangeClipRect.height * currentProgressionTime)) / animDuration;
		status = AX_OK;
	}

	/* fill the application current frame properties with effect current params */
	currentFrame = animObj->getCurrentFrameProperties();
	currentFrame->clipArea = currentClipRect;

	DBG((CVR_FRQ, MOD_EFFECT, "currentProgressionTime[%d] currentClipRect x[%d] y[%d] w[%d] h[%d]\n",currentProgressionTime, \
		        currentClipRect.x, currentClipRect.y, currentClipRect.width, currentClipRect.height));
	DBG((CVR_API, MOD_EFFECT, "applyCurrentFrameProp Exit with status[%d]\n", status));
	return status;
}

AX_ERROR_CODE AXClipEffect::setStartEffect(AXFrameProperties *currentFrame)
{
	if (currentFrame != NULL)
	{
		this->startClipRect = currentFrame->clipArea;

		stillEffect = AX_FALSE;
		if (!(memcmp(&startClipRect, &endClipRect, sizeof(startClipRect))))
			stillEffect = AX_TRUE;
		DBG((CVR_FRQ, MOD_EFFECT, "clipArea x[%d] y[%d] w[%d] h[%d]\n", this->startClipRect.x, this->startClipRect.y, this->startClipRect.width, this->startClipRect.height));
		DBG((CVR_API, MOD_EFFECT, "setStarteffect Exit with status[%d]\n", AX_OK));
		return AX_OK;
	}
	else
	{
		DBG((CVR_API, MOD_EFFECT, "setStartEffect Exit with status[%d]\n", AX_BAD_PARAM));
		return AX_BAD_PARAM;
	}
}


