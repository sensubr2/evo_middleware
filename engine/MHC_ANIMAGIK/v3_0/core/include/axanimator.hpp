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
*  Description	       :  Class to control the animation objects
*  File Name           :  axanimator.hxx
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/


#ifndef __AX_ANIMATOR_HXX__
#define __AX_ANIMATOR_HXX__

class AXAnimator : public AXBase
{
    public:
        ~AXAnimator();
        /**
        * Default constructor to create a container for controlling the animations
        */
        AXAnimator(AXClient *clientID, AXAbstractAnimation *animObj);

        /**
        * Start the animator and in-turn start the associated animations
        */
        AX_ERROR_CODE start();

        /**
        * Stop the animator and in-turn stop the associated animations
        */
        AX_ERROR_CODE stop();

        /**
        * Restart the animator and in-turn restart the associated animations from beginning
        */
        AX_ERROR_CODE restart();

        /**
        * Hide the animator and in-turn hides the associated animations
        */
        AX_ERROR_CODE hide();

        /**
        * Show the hidden animator and in-turn shows the associated animations
        */
        AX_ERROR_CODE show();

        /**
        * Pause the animator and its animations
        */
        AX_ERROR_CODE pause();

        /**
        * Resume the paused animator and in-turn pauses the associated animations
        */
        AX_ERROR_CODE resume();

        /**
        * Destroy the animator and in-turn destroys the associated animations
        */
        AX_ERROR_CODE destroy();

        /*
         * Terminate the animation from the group if it is available in this animator scope on the next cycle.
         * However the from the active list it would be removed sync.
         *    If the pAnimObj is not a part of the given animator, error would be thrown.
         *    If the pAnimObj is the Animator's configured object, then its animator instance would not be destroyed.
         *    If the pAnimObj is the part of the Group Animation, 
         *          then it would be removed from the list and not the Group Animation.
         */
        AX_ERROR_CODE terminateAnimation(AXAbstractAnimation *pAnimObj);

        /*Method to get the configured animation object */
        AXAbstractAnimation *getAnimationObj();

        /*Method used to display the initial frame of the configured animation*/
        AX_ERROR_CODE displayIntialFrame();

#ifdef AX_DEBUG_PRINT_CHILD
        /*For debug only. Used to print the configured animation properties*/
        AX_ERROR_CODE printChildZIndex();
#endif /* AX_DEBUG_PRINT_CHILD */

        /*Method to reverse the animation.*/
        AX_ERROR_CODE reverse();

        /*Method to have a transition effect*/
        AX_ERROR_CODE doTransitionEffect(AX_INT32 duration, AX_UINT8 startAlpha, AX_UINT8 endAlpha);
        
        AX_ERROR_CODE applyTransEffect();
        
        /*Rearranges the animator objects based on the flag*/
        void rearrange(AXAnimator *animatorObj, AX_INT32 newZOrderIndex, AXRearrangeAnimator flag, AX_INT32 *modifyZOrderIndex);

        AXClient *getClient();
        void setAnimTransitionEnd();

		void setCurrentOSTime(AX_TIME time);
        AX_TIME getCurrentOSTime();

        /*Returns the "killAnimator", Method to update whether the animator instance has to be deleted or not*/
        AX_BOOL getKillFlag();

#ifdef ENABLE_UNIT_TEST_CASE
        void setAnimObj(AXAbstractAnimation *panimObj);
#endif /* ENABLE_UNIT_TEST_CASE */

    private:
        AXAbstractAnimation *animObj;
        AXAnimatorState objState;
        AX_BOOL isVisible;
        AXClient *client;
        AX_BOOL isTransitionStarted;
        AX_BOOL userTran;
        AX_INT32 transitionDuration;
        AX_UINT8 transitionStartAlpha;
        AX_UINT8 transitionEndAlpha;
        AXTransitionController transCtrlr;
        AX_TIME currentOSTime;
        AX_BOOL killAnimator;

};

#endif /*!__AX_ANIMATOR_HXX__*/

