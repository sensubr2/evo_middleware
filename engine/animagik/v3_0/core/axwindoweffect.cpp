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
*  File Name        :	AXWindowEffect.cpp
*  Description		:	erface to define macros for logging
*  Author		    :	Isha Dave
*
***************************************************************************************/

#include "string.h"
#include <math.h>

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
#include "axwindoweffect.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

#ifndef abs
#define abs(a) ((a)<0?(-a):(a))
#endif
static int test = 0;

AXWindowEffect::AXWindowEffect( AX_WindowProp startWindow,  AX_WindowProp endWindow)
{
	userStartWindow = this->startWindow = startWindow;
	userEndWindow = this->endWindow = endWindow;
	this->stillDst = AX_FALSE;
	this->stillSrc = AX_FALSE;
	this->srcCenterZoom = AX_FALSE;
	this->dstCenterZoom = AX_FALSE;

	if (!(memcmp(&startWindow.dstRect, &endWindow.dstRect, sizeof(startWindow.dstRect))))
		this->stillDst = AX_TRUE;
	else if ((startWindow.dstRect.x * 2 + startWindow.dstRect.width == endWindow.dstRect.x * 2 + endWindow.dstRect.width) && \
		    (startWindow.dstRect.y * 2 + startWindow.dstRect.height == endWindow.dstRect.y * 2 + endWindow.dstRect.height))
		this->dstCenterZoom = AX_TRUE;

	if (!(memcmp(&startWindow.srcRect, &endWindow.srcRect, sizeof(startWindow.srcRect))))
		this->stillSrc = AX_TRUE;
	else if ((startWindow.srcRect.x * 2 + startWindow.srcRect.width == endWindow.srcRect.x * 2 + endWindow.srcRect.width) && \
		    (startWindow.srcRect.y * 2 + startWindow.srcRect.height == endWindow.srcRect.y * 2 + endWindow.srcRect.height))
		this->srcCenterZoom = AX_TRUE;

	DBG((CVR_FRQ, MOD_EFFECT, "Constructor with startWindow dstRect - x[%d] y[%d] w[%d] h[%d] endWindow dstRect - x[%d] y[%d] w[%d] h[%d]\n", \
											startWindow.dstRect.x, startWindow.dstRect.y, startWindow.dstRect.width, startWindow.dstRect.height, \
											endWindow.dstRect.x, endWindow.dstRect.y, endWindow.dstRect.width, endWindow.dstRect.height ));
	DBG((CVR_FRQ, MOD_EFFECT, "Constructor with startWindow srcRect - x[%d] y[%d] w[%d] h[%d] endWindow srcRect - x[%d] y[%d] w[%d] h[%d]\n", \
											startWindow.srcRect.x, startWindow.srcRect.y, startWindow.srcRect.width, startWindow.srcRect.height, \
											endWindow.srcRect.x, endWindow.srcRect.y, endWindow.srcRect.width, endWindow.srcRect.height ));
	DBG((CVR_FRQ, MOD_EFFECT, "flags::stillSrc[%d] stillDst[%d] srcCenterZoom[%d] dstCenterZoom[%d]\n",this->stillSrc, this->stillDst, this->srcCenterZoom, this->dstCenterZoom));

	DBG((CVR_API, MOD_EFFECT, " Constructor Exit\n"));
}

AX_ERROR_CODE AXWindowEffect:: applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj)
{
	AX_WindowProp rangeWindow;
	AX_WindowProp currentWindow;
	AXRect offsetRect;
	AXFrameProperties *currentFrame = (AXFrameProperties *)NULL;
	AX_ERROR_CODE status = AX_BAD_PARAM;

	DBG((CVR_FRQ, MOD_EFFECT, "currentProgressionTime - %d\n",currentProgressionTime));
	if (this->stillDst)
	{
        DBG((CVR_FRQ, MOD_EFFECT, "Dest is Still\n"));

		currentWindow.dstRect = this->startWindow.dstRect; // dst is still dont compute
		status = AX_OK;
	}

	if (this->stillSrc)
	{
        DBG((CVR_FRQ, MOD_EFFECT, "Src is Still\n"));
		currentWindow.srcRect = this->startWindow.srcRect; // src is still dont compute
		status = AX_OK;
	}

    if (this->stillSrc && this->stillDst) // still window effect return
    {
        /* fill the application current frame properties with effect current params */
        currentFrame = animObj->getCurrentFrameProperties();
        currentFrame->inputRect = currentWindow.srcRect;
        currentFrame->outputRect = currentWindow.dstRect;    

        DBG((CVR_FRQ, MOD_EFFECT, "currentWindow srcRect - x[%d], y[%d], w[%d], h[%d] \n",currentWindow.srcRect.x, currentWindow.srcRect.y, currentWindow.srcRect.width, currentWindow.srcRect.height));
        DBG((CVR_FRQ, MOD_EFFECT, "currentWindow dstRect - x[%d], y[%d], w[%d], h[%d] \n",currentWindow.dstRect.x, currentWindow.dstRect.y, currentWindow.dstRect.width, currentWindow.dstRect.height));
        
        DBG((CVR_API, MOD_EFFECT, " Exit with status[%d]\n", status));
        return status;
    }
    
    DBG((CVR_FRQ, MOD_EFFECT, "Duration: %d\n", animObj->getUpdatedDuration()));

	if (currentProgressionTime == 0)
	{
		currentWindow = this->startWindow; // intial time return start params
		status = AX_OK;
	}
	else if (currentProgressionTime >= animObj->getUpdatedDuration())
	{
		currentWindow = this->endWindow; // final time return end params
		status = AX_OK;
	}
	else  // nothing above works so compute
	{
        AX_INT32 animDuration = animObj->getUpdatedDuration();

		if (!this->stillSrc) // compute only if there is change in start and end of src
		{
			rangeWindow.srcRect.x = this->endWindow.srcRect.x - this->startWindow.srcRect.x;
			rangeWindow.srcRect.y = this->endWindow.srcRect.y - this->startWindow.srcRect.y;
			rangeWindow.srcRect.width = this->endWindow.srcRect.width - this->startWindow.srcRect.width;
			rangeWindow.srcRect.height = this->endWindow.srcRect.height - this->startWindow.srcRect.height;

			if (!srcCenterZoom)
			{
				offsetRect.x = (rangeWindow.srcRect.x * currentProgressionTime) / animDuration;
				offsetRect.y = (rangeWindow.srcRect.y * currentProgressionTime) / animDuration;				
				offsetRect.width = (rangeWindow.srcRect.width * currentProgressionTime) / animDuration;
				offsetRect.height = (rangeWindow.srcRect.height * currentProgressionTime) / animDuration;				
				currentWindow.srcRect.x = this->startWindow.srcRect.x  + offsetRect.x;
				currentWindow.srcRect.y = this->startWindow.srcRect.y  + offsetRect.y;
				currentWindow.srcRect.width = this->startWindow.srcRect.width + offsetRect.width;
				currentWindow.srcRect.height = this->startWindow.srcRect.height + offsetRect.height;				
			}
			else //  if src has zoom effect with center anchor point calculate the current window srcRect after passing through antishake filter
			{
				currentWindow.srcRect.x = (rangeWindow.srcRect.x * currentProgressionTime) / animDuration;
				currentWindow.srcRect.y = (rangeWindow.srcRect.y * currentProgressionTime) / animDuration;
				currentWindow.srcRect.width = (rangeWindow.srcRect.width * currentProgressionTime) / animDuration;
				currentWindow.srcRect.height = (rangeWindow.srcRect.height * currentProgressionTime) / animDuration;

				status = calculateCenterZoom(&currentWindow.srcRect, &previousWindow.srcRect, &offsetRect);
				currentWindow.srcRect.x = this->startWindow.srcRect.x - offsetRect.x;
				currentWindow.srcRect.y = this->startWindow.srcRect.y - offsetRect.y;
				currentWindow.srcRect.width = this->startWindow.srcRect.width + offsetRect.width;
				currentWindow.srcRect.height = this->startWindow.srcRect.height + offsetRect.height;

				/*this->previousWindow.srcRect.width = currentWindow.srcRect.width;
				this->previousWindow.srcRect.height = currentWindow.srcRect.height;*/
			}
		}

		if (!this->stillDst) // compute only if there is change in start and end of dst
		{
			rangeWindow.dstRect.x = this->endWindow.dstRect.x - this->startWindow.dstRect.x;
			rangeWindow.dstRect.y = this->endWindow.dstRect.y - this->startWindow.dstRect.y;
			rangeWindow.dstRect.width = this->endWindow.dstRect.width - this->startWindow.dstRect.width;
			rangeWindow.dstRect.height = this->endWindow.dstRect.height - this->startWindow.dstRect.height;

			if (!this->dstCenterZoom)
			{
				offsetRect.x = (rangeWindow.dstRect.x * currentProgressionTime) / animDuration;
				offsetRect.y = (rangeWindow.dstRect.y * currentProgressionTime) / animDuration;				
				offsetRect.width = (rangeWindow.dstRect.width * currentProgressionTime) / animDuration;
				offsetRect.height = (rangeWindow.dstRect.height * currentProgressionTime) / animDuration;				
				currentWindow.dstRect.x = this->startWindow.dstRect.x  + offsetRect.x;
				currentWindow.dstRect.y = this->startWindow.dstRect.y  + offsetRect.y;
				currentWindow.dstRect.width = this->startWindow.dstRect.width + offsetRect.width;
				currentWindow.dstRect.height = this->startWindow.dstRect.height + offsetRect.height;
			}
			else //  if dst has zoom effect with center anchor point calculate the current window dstRect after passing through antishake filter
			{
				/*currentWindow.dstRect.x = (rangeWindow.dstRect.x * currentProgressionTime) / animDuration;
				currentWindow.dstRect.y = (rangeWindow.dstRect.y * currentProgressionTime) / animDuration;*/
				currentWindow.dstRect.width = (rangeWindow.dstRect.width * currentProgressionTime) / animDuration;
				currentWindow.dstRect.height = (rangeWindow.dstRect.height * currentProgressionTime) / animDuration;

				status = calculateCenterZoom(&currentWindow.dstRect, &previousWindow.dstRect, &offsetRect);
				currentWindow.dstRect.x = this->startWindow.dstRect.x - offsetRect.x;
				currentWindow.dstRect.y = this->startWindow.dstRect.y - offsetRect.y;
				currentWindow.dstRect.width = this->startWindow.dstRect.width + offsetRect.width;
				currentWindow.dstRect.height = this->startWindow.dstRect.height + offsetRect.height;

				/*this->previousWindow.dstRect.width = currentWindow.dstRect.width;
				this->previousWindow.dstRect.height = currentWindow.dstRect.height;*/
			}
		}
		status = AX_OK;
	}
    /* fill the application current frame properties with effect current params */
    currentFrame = animObj->getCurrentFrameProperties();
    currentFrame->inputRect = currentWindow.srcRect;
    currentFrame->outputRect = currentWindow.dstRect;

    DBG((CVR_FRQ, MOD_EFFECT, "currentWindow srcRect - x[%d], y[%d], w[%d], h[%d] \n",currentWindow.srcRect.x, currentWindow.srcRect.y, currentWindow.srcRect.width, currentWindow.srcRect.height));
    DBG((CVR_FRQ, MOD_EFFECT, "currentWindow dstRect - x[%d], y[%d], w[%d], h[%d] \n",currentWindow.dstRect.x, currentWindow.dstRect.y, currentWindow.dstRect.width, currentWindow.dstRect.height));
    return status;
}

AX_ERROR_CODE AXWindowEffect::setStartEffect(AXFrameProperties *currentframe)
{
	if (currentframe != NULL)
	{
		this->startWindow.dstRect = currentframe->outputRect;

		stillDst = AX_FALSE;

		if (!(memcmp(&startWindow.dstRect, &endWindow.dstRect, sizeof(startWindow.dstRect))))
			stillDst = AX_TRUE;

		DBG((CVR_FRQ, MOD_EFFECT, "dstStartRect x[%d] y[%d] w[%d] h[%d]\n", this->startWindow.dstRect.x, this->startWindow.dstRect.y, this->startWindow.dstRect.width, this->startWindow.dstRect.height));
		DBG((CVR_API, MOD_EFFECT, "setStartEffect Exit with status[%d]\n", AX_OK));
		return AX_OK;
	}
	else
	{
		DBG((CVR_API, MOD_EFFECT, "setStartEffect Exit with status[%d]\n", AX_OK));
		return AX_ERROR;
	}
}

AX_ERROR_CODE AXWindowEffect::antiShakeFilter(AX_INT32 *coordinate, AX_INT32 *length, AX_INT32 prevLength)
{
    AX_ERROR_CODE status = AX_BAD_PARAM;

    if((coordinate != NULL) && (length != NULL))
    {
        status = AX_OK;

        /* To make sure the change in animation is linear from the center of the animated object */
        if(*length % 2 == 1)
        {
            if((abs(*length - prevLength)) > 1)
            {
                    (*length)--;
            }
            else
            {
                *coordinate = prevLength / 2;
                *length = prevLength;
            }
        }
    }
    return status;
}

AX_ERROR_CODE AXWindowEffect::calculateCenterZoom(AXRect *currentRect, AXRect *previousRect, AXRect *offsetRect)
{
	AX_INT32 offsetWidth = 0;
	AX_INT32 offsetHeight = 0;
	AX_INT32 currentOffsetX = 0;
	AX_INT32 currentOffsetY = 0;
	AX_INT32 offsetX = 0;
	AX_INT32 offsetY = 0;
	AX_ERROR_CODE status = AX_ERROR;

	offsetWidth = currentRect->width; // extract the change in width wrt current time
	offsetHeight = currentRect->height; // extract the change in height wrt current time

	currentOffsetX = offsetWidth / 2; // change in x for center zoom will be half of width
	currentOffsetY = offsetHeight / 2; // change in y for center zoom will be half of height

	status = antiShakeFilter(&currentOffsetX, &offsetWidth, previousRect->width);
	status = antiShakeFilter(&currentOffsetY, &offsetHeight, previousRect->height);

	offsetX = currentOffsetX;
	offsetY = currentOffsetY;

	previousRect->width = offsetWidth; // fill data for next usage
	previousRect->height = offsetHeight; // fill data for next usage

	offsetRect->x 	= offsetX; // the change in rect for current time
    offsetRect->y 	= offsetY;
    offsetRect->width = offsetWidth;
    offsetRect->height = offsetHeight;
	return status;
}

/*ReSet the effect properties after the Reverse*/
AX_ERROR_CODE AXWindowEffect::resetEffect()
{
    startWindow = userStartWindow;
	endWindow = userEndWindow;

    return AX_OK;
}
