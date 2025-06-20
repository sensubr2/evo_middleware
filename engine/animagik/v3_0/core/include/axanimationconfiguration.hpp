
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
*  Project Name        :  animagik
*  Task/Module Name    :  animagik
*  Description	       :  Internal basic data types for composite model Modules
*  File Name           :  abstractanim.hxx
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/


#ifndef __AX_ANIMATION_CONFIGURATION_HXX__
#define __AX_ANIMATION_CONFIGURATION_HXX__

class AXAbstractConfiguration
{

};


class AXAnimationConfiguration : public AXAbstractConfiguration
{
    public:
        AXAnimationConfiguration()
        {
            outputStartX = 0;
            outputStartY = 0;
            outputStartWidth = 0;
            outputStartHeight = 0;
            duration = 0;
            loopPlayMode = AX_NO_LOOP_PLAY;
            progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
            loopCount = 0;
            retainFrame = AX_FALSE;
            listEffect = (AXEffectList *)NULL;
        }

        /* src image is valid for all effect except the multiframe effect*/
        AXImage srcImage;

        /* actual output start X of src image on animation plane */
        AX_INT32 outputStartX;

        /* actual output start Y of src image on animation plane */
        AX_INT32 outputStartY;

        /* actual output start width of src image on animation plane */
        AX_INT32 outputStartWidth;

        /* actual output start height of src image on animation plane */
        AX_INT32 outputStartHeight;

        /* Duration of animation in MilliSeconds */
        AX_INT32 duration;

        /* Loop Play Mode */
        AX_ANIM_LOOP_PLAY_MODE loopPlayMode;

        /* Progression Type */
        AX_ANIMATION_PROGRESSION_TYPE progressionType;

        /*
         * Method to set loop counter value.
         * Indicates the no. of times animation to repeat Default value is considered as infinite loop counter
         * on LOOP_PLAY_FORWARD or LOOP_PLAY_TO_AND_FRO. No effect on NO_LOOP_PLAY
         */
        AX_INT32 loopCount;

        /* whether to retain the last animation frame or not */
        AX_BOOL retainFrame;

        /* animation effects */
        AXEffectList *listEffect;

        /* dst image where the animation have to be rendered*/
        AXImage dstImage;
};
#endif /*!__AX_ANIMATION_CONFIGURATION_HXX__*/


