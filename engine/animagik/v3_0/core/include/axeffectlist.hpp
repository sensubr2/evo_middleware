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
*  File Name        :	axeffectlist.hpp
*  Description		:	Interface to define list of effects class in Animagik
*  Author		    :	Isha Dave
*
***************************************************************************************/

#ifndef __AXEFFECTLIST_HPP__
#define __AXEFFECTLIST_HPP__

class AXBasicAnimation;
class AXFrameProperties;
class AXAbstractEffect;

class AXEffectList : public AXBase
{
    public:
        typedef DynamicArray<AXAbstractEffect*> AnimationEffectList;
        AnimationEffectList *animEffectList;

		AXEffectList()
		{
			animEffectList = new AnimationEffectList();
		}
		~AXEffectList()
		{
			delete animEffectList;
		}
        /**
        * To add effect to the effect list.
        */
        void addEffect(AXAbstractEffect *effect);

        void removeAll();

         /*copy the effect list tothe dest and free the src*/
         AX_ERROR_CODE copy(AXEffectList *src);

        /**
         * To return the current frame for display wrt to current time.
         */
         AX_ERROR_CODE applyCurrentFrameProp(AX_UINT32 currentProgressionTime, AXBasicAnimation *animObj);

         /**
         * To return the start frame for display at intial time.
         */
         AX_ERROR_CODE applyStartFrameProp(AXBasicAnimation *animObj);

         /**
         * To return the end frame for display at final time.
         */
         AX_ERROR_CODE applyEndFrameProp(AXBasicAnimation *animObj);

         /*
          * Method to set the start params of animation effect
          */
         AX_ERROR_CODE setStartEffect(AXFrameProperties *currentFrame);


         /*ReSet the effect properties after the Reverse*/
         AX_ERROR_CODE resetEffect();

		 AX_BOOL isEmpty();
};

#endif //__AXEFFECTLIST_HPP__

