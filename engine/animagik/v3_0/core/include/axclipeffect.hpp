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
*  File Name        :	axclipEffect.hpp
*  Description		:	Interface to define clip effect class in Animagik
*  Author		    :	Isha Dave
*
***************************************************************************************/

#ifndef __AXCLIPEFFECT_HPP__
#define __AXCLIPEFFECT_HPP__

class AXClipEffect: public AXAbstractEffect
{
    public:
        /*
         * Multiframe effect constructor
         */
        AXClipEffect(AXRect startClipRect,  AXRect endClipRect);

        /*
         * To return the current frame for display wrt to current time.
         */
        AX_ERROR_CODE applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj);

        /*
            * Method to set the start params of animation effect
         */
        AX_ERROR_CODE setStartEffect(AXFrameProperties *currentFrame);

    private:
        AXRect startClipRect; // start params of the clipRect effect
        AXRect endClipRect;   // end params of the clipRect effect
        AX_BOOL stillEffect;  // flag true if start and end params same and vice versa
};

#endif  //__AXCLIPEFFECT_HPP__
