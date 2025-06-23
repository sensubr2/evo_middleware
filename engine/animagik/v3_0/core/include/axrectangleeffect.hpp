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
*  File Name        :	axrectangleeffect.hpp
*  Description		:	Interface to define rectangle effect class in Animagik
*  Author		    :	Isha Dave
*
***************************************************************************************/

#ifndef __AXRECTANGLEEFFECT_HPP__
#define __AXRECTANGLEEFFECT_HPP__

class AX_ColRect
{
    public:
        AXRect rect;
        AX_UINT32 color;
};

class AXRectangleEffect: public AXAbstractEffect
{
    public:
        /*
         * Rectangle effect Constructor
         */
        AXRectangleEffect(AX_ColRect startRect, AX_ColRect endRect);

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

        /*
         * Method to get the start of animation effect
         */
        AX_ERROR_CODE getTransitionColor(AX_UINT32 startColor, AX_UINT32 endColor, AX_INT32 gradientRange, AX_INT32 currentProgressionTime, AX_UINT32* curTransistionColor);

        AX_ColRect startColRect, userStart; // rectangle effect params at start
        AX_ColRect endColRect, userEnd;	 // rectangle effect params at end
        AX_BOOL stillEffect;     // flag true if start and end params same and vice versa

};

#endif  //__AXRECTANGLEEFFECT_HPP__

