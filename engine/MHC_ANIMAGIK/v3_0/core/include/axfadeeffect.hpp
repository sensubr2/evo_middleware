/* ***********************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************************
*
*  Task/Module Name	:	Animagik
*  File Name        :	axplayer.hpp
*  Description		:	Interface to define fade effect in Animagik
*  Author		    :	Isha Dave
*
****************************************************************************************************/

#ifndef __AXFADEEFFECT_HPP__
#define __AXFADEEFFECT_HPP__

class AXFadeEffect: public AXAbstractEffect
{
    public:
        /* Fade effect Constructor */
        AXFadeEffect(AX_UINT8 startAlpha, AX_UINT8 endAlpha);

        /* To return the current frame for display wrt to current time. */
        AX_ERROR_CODE applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj);

        /* Method to set the start params of animation effect */
        AX_ERROR_CODE setStartEffect(AXFrameProperties *currentFrame);

        /*ReSet the effect properties after the Reverse*/
        AX_ERROR_CODE resetEffect();


    private:
        AX_UINT8 userStartAlpha;  // alpha value at start set by user
        AX_UINT8 userEndAlpha;    // alpha value at end set by user
        AX_UINT8 startAlpha;  // alpha value at start
        AX_UINT8 endAlpha;    // alpha value at end
        AX_BOOL stillEffect;  // flag true if start and end alpha same and vice versa
};

#endif  //__AXFADEEFFECT_HPP__

