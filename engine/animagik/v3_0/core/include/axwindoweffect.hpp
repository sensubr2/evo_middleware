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
*  File Name        :	axwindowEffect.hpp
*  Description		:	Interface to define macros for logging
*  Author		    :	Isha Dave
*
***************************************************************************************/

#ifndef __AXWINDOWEFFECT_HPP__
#define __AXWINDOWEFFECT_HPP__

class AX_WindowProp
{
    public:
        AXRect srcRect;
        AXRect dstRect;
};

class AXWindowEffect : public AXAbstractEffect
{
    public:
        /*
         * Window effect constructor
         */
        AXWindowEffect(AX_WindowProp startWindow, AX_WindowProp endWindow);

        /*
         * To return the current frame for display wrt to current time.
         */
        AX_ERROR_CODE applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj);

        /*
         * Method to set the start params of animation effect
         */
        AX_ERROR_CODE setStartEffect(AXFrameProperties *currentFrame);

        /*ReSet the effect properties after the Reverse*/
        AX_ERROR_CODE resetEffect();

    private:

        AX_ERROR_CODE antiShakeFilter(AX_INT32 *coordinate, AX_INT32 *length, AX_INT32 prevLength);
        AX_ERROR_CODE calculateCenterZoom(AXRect *currentRect, AXRect *previousRect, AXRect *offsetRect);

        AX_WindowProp userStartWindow;
        AX_WindowProp userEndWindow;
        AX_WindowProp startWindow;    // window effect params at the intial time
        AX_WindowProp endWindow;      // window effect params at the final time
        AX_WindowProp previousWindow; // window params for the time before the current time
        AX_BOOL srcCenterZoom;        // flag to determine if src animation is zoom with center anchor point
        AX_BOOL dstCenterZoom;        // flag to determine if dst animation is zoom with center anchor point
        AX_BOOL stillDst;             // flag to determine if dst start and end params are same
        AX_BOOL stillSrc;             // flag to determine if src start and end params are same
};

#endif  //_AXWINDOWEFFECT_HPP_

