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
*  File Name        :	axmultiframeeffect.hpp
*  Description		:	Interface to define multiframe effect in animagik
*  Author		    :	Isha Dave
*
***************************************************************************************/

#ifndef __AXMULTIFRAMEEFFECT_HPP__
#define __AXMULTIFRAMEEFFECT_HPP__


class AXMultiFrameEffect:  public AXAbstractEffect
{
    public:
        /* Multiframe effect constructor */
        AXMultiFrameEffect(AXImage *srcImageFrame, AX_UINT32 totalFrames);

        /* To return the current frame for display wrt to current time.*/
        AX_ERROR_CODE applyCurrentFrameProp(AX_INT32 currentProgressionTime, AXBasicAnimation *animObj);

        /* Method to set the start paramerters of animation effect */
        AX_ERROR_CODE setStartEffect(AXFrameProperties *currentframe);

        /* Multiframe effect Destructor */
        virtual ~AXMultiFrameEffect();

    private:
        AXImage *srcImage;     // image frames array
        AX_UINT32 totalFrames; // no of image frames
};

#endif  //__AXMULTIFRAMEEFFECT_HPP__
