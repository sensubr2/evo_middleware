/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name	:	Animagik
*  File Name        :	axabstracteffect.hpp
*  Description		:	Interface to abstract different effects from application
*  Author		    :	Isha Dave
*
******************************************************************************/

#ifndef __AXABSTRACTEFFECT_HXX__
#define __AXABSTRACTEFFECT_HXX__

class AXAbstractEffect : public AXBase
{
    public:
        /* Method to get the current frame for display from the effect */
        virtual AX_ERROR_CODE applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj)  = 0;

        /* Method to set the start params of animation effect */
        virtual AX_ERROR_CODE setStartEffect(AXFrameProperties *currentFrame) = 0;

        /*ReSet the effect properties after the Reverse*/
        virtual AX_ERROR_CODE resetEffect()
        {
            /*Do Nothing*/
            return AX_OK;
        }

        /* Virtual Destructor for de-allocating the resources created by the Effect. */
        virtual ~AXAbstractEffect()
        {
            
        }

};

#endif //__AXABSTRACTEFFECT_HPP__
