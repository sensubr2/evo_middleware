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
*  File Name        :	axrectangleeffect.cpp
*  Description		:	It contains rectangle effect class in animagik
*  Author		    :	Isha Dave
*
***************************************************************************************/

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
#include "axrectangleeffect.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"


AXRectangleEffect::AXRectangleEffect(AX_ColRect startColRect, AX_ColRect endColRect)
{
	userStart = this->startColRect = startColRect;
	userEnd = this->endColRect = endColRect;
	this->stillEffect = AX_FALSE;

	if (!(memcmp(&startColRect, &endColRect, sizeof(startColRect))))
		this->stillEffect = AX_TRUE;

	DBG((CVR_FRQ, MOD_EFFECT, "Constructor with startRect - x[%d] y[%d] w[%d] h[%d] color[%d] endRect - x[%d] y[%d] w[%d] h[%d] color[%d]\n", \
											startColRect.rect.x, startColRect.rect.y, startColRect.rect.width, startColRect.rect.height, startColRect.color, \
											endColRect.rect.x, endColRect.rect.y, endColRect.rect.width, endColRect.rect.height, endColRect.color ));
	DBG((CVR_API, MOD_EFFECT, " Constructor Exit\n"));
}

AX_ERROR_CODE AXRectangleEffect::applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj)
{
	AX_ColRect rangeColRect;
	AX_ColRect currentColRect;
	AX_ERROR_CODE status = AX_OK;
	AXFrameProperties *currentFrame;

	if ( (this->stillEffect) || (currentProgressionTime == 0))
	{
		currentColRect = this->startColRect; // intial time send start params or still effect
		status = AX_OK;
	}
	else if (currentProgressionTime >= animObj->getUpdatedDuration())
	{
		currentColRect = this->endColRect; // final time send final params
		status = AX_OK;
	}
	else // nothing above works so compute
	{
        AX_INT32 animDuration = animObj->getUpdatedDuration();
		AXRect offset;
		rangeColRect.rect.x = this->endColRect.rect.x - this->startColRect.rect.x;
		rangeColRect.rect.y = this->endColRect.rect.y - this->startColRect.rect.y;
		rangeColRect.rect.width = this->endColRect.rect.width - this->startColRect.rect.width;
		rangeColRect.rect.height = this->endColRect.rect.height - this->startColRect.rect.height;
		rangeColRect.color = this->endColRect.color - this->startColRect.color;

		offset.x = (rangeColRect.rect.x * currentProgressionTime) / animDuration;
		offset.y = (rangeColRect.rect.y * currentProgressionTime) / animDuration;
		offset.width = (rangeColRect.rect.width * currentProgressionTime) / animDuration;
		offset.height = (rangeColRect.rect.height * currentProgressionTime) / animDuration;
		
		currentColRect.rect.x = this->startColRect.rect.x + offset.x;
		currentColRect.rect.y = this->startColRect.rect.y + offset.y;
		currentColRect.rect.width = this->startColRect.rect.width + offset.width;
		currentColRect.rect.height = this->startColRect.rect.height + offset.height;

		/* calculate the color from the gradient range wrt current time */
		status = getTransitionColor( this->startColRect.color, this->endColRect.color, animDuration, currentProgressionTime, &currentColRect.color);
	}
	/* fill the application current frame properties with effect current params */
	currentFrame = animObj->getCurrentFrameProperties();
	currentFrame->color = currentColRect.color;
	currentFrame->outputRect = currentColRect.rect;
	animObj->useColorAsSrc();

	DBG((CVR_FRQ, MOD_EFFECT, "RectangleEffect currentColor - %x\n",currentColRect.color));
	DBG((CVR_FRQ, MOD_EFFECT, "RectangleEffect Rect - x[%d], y[%d], w[%d], h[%d] - %d\n",currentColRect.rect.x, currentColRect.rect.y, currentColRect.rect.width, currentColRect.rect.height));
	DBG((CVR_API, MOD_EFFECT, "applyCurrentFrameProp Exit with status[%d]\n", status));
	return status;
}



AX_ERROR_CODE AXRectangleEffect::setStartEffect(AXFrameProperties *currentframe)
{
	if (currentframe != NULL)
	{
		this->startColRect.color = currentframe->color;
		this->startColRect.rect = currentframe->outputRect;

		this->endColRect = userEnd;

		stillEffect = AX_FALSE;
		
		if (!(memcmp(&startColRect, &endColRect, sizeof(startColRect))))
			stillEffect = AX_TRUE;

		DBG((CVR_FRQ, MOD_EFFECT, "startRect x[%d] y[%d] w[%d] h[%d]\n", this->startColRect.rect.x, this->startColRect.rect.y, this->startColRect.rect.width, this->startColRect.rect.height));
		DBG((CVR_FRQ, MOD_EFFECT, "startRect color[%d]\n", this->startColRect.color));
		DBG((CVR_API, MOD_EFFECT, "setStartDstRect Exit with status[%d]\n", AX_OK));

		return AX_OK;
	}
	else
	{
		DBG((CVR_API, MOD_EFFECT, "setStartDstRect Exit with status[%d]\n", AX_BAD_PARAM));
		return AX_BAD_PARAM;
	}
}

AX_ERROR_CODE AXRectangleEffect::getTransitionColor(AX_UINT32 startColor,
													AX_UINT32 endColor,
													AX_INT32 gradientRange,
													AX_INT32 currentProgressionTime,
													AX_UINT32* curTransistionColor)
{
    AX_ERROR_CODE   erCode = AX_BAD_PARAM;
    AX_UINT8           a1=0,a2=0,a=0;
    AX_UINT8           r1=0,r2=0,r=0;
    AX_UINT8           g1=0,g2=0,g=0;
    AX_UINT8           b1=0,b2=0,b=0;

    if((gradientRange!= 0) && (currentProgressionTime<=gradientRange) && (curTransistionColor!=NULL))
    {
        if(startColor == endColor) /* The most common case, when there is no color transistion  */
        {
            *curTransistionColor = startColor;
        }
        else // the above not work so compute
        {
            a1 = (AX_UINT8)((startColor >> 24) & 255);
            r1 = (AX_UINT8)((startColor >> 16) & 255);
            g1 = (AX_UINT8)((startColor >> 8) & 255);
            b1 = (AX_UINT8)(startColor & 255);

            a2 = (AX_UINT8)((endColor >> 24) & 255);
            r2 = (AX_UINT8)((endColor >> 16) & 255);
            g2 = (AX_UINT8)((endColor >> 8) & 255);
            b2 = (AX_UINT8)(endColor & 255);

            a = a1 + (AX_UINT8)(((a2-a1)*currentProgressionTime)/gradientRange);
            r = r1 + (AX_UINT8)(((r2-r1)*currentProgressionTime)/gradientRange);
            g = g1 + (AX_UINT8)(((g2-g1)*currentProgressionTime)/gradientRange);
            b = b1 + (AX_UINT8)(((b2-b1)*currentProgressionTime)/gradientRange);

            *curTransistionColor = ( ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b );
        }
		DBG((CVR_FRQ, MOD_EFFECT, "currentColor[%d]\n", *curTransistionColor));
        erCode = AX_OK;
    }
	DBG((CVR_API, MOD_EFFECT, "getTransitionColor Exit with status[%d]\n", erCode));

    return erCode;
}

AX_ERROR_CODE AXRectangleEffect::resetEffect()
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;

    DBG((CVR_API, MOD_EFFECT, "resetEffect Enter\n"));

    startColRect = userStart;
    endColRect = userEnd;

    this->stillEffect = AX_FALSE;

    if (!(memcmp(&startColRect, &endColRect, sizeof(startColRect))))
        stillEffect = AX_TRUE;
    errorCode = AX_OK;

    DBG((CVR_FRQ, MOD_EFFECT, "startRect x[%d] y[%d] w[%d] h[%d]\n", this->startColRect.rect.x, this->startColRect.rect.y, this->startColRect.rect.width, this->startColRect.rect.height));
    DBG((CVR_FRQ, MOD_EFFECT, "startRect color[%d]\n", this->startColRect.color));
    DBG((CVR_API, MOD_EFFECT, "resetEffect Exit with status[%d]\n", errorCode));
    return errorCode;
}

