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


#ifndef __AX_DELAYED_ANIMATION_HXX__
#define __AX_DELAYED_ANIMATION_HXX__

class AXDelayedAnimation : public AXAbstractAnimation
{
    public:
        /*
         * Constructor to create a animation
         * User : Application
         */
        AXDelayedAnimation();

        /*
         * Destructor to destroy this animation
         * User : Application
         */
        virtual ~AXDelayedAnimation();

        AX_ERROR_CODE setStartDelay(AX_INT32 startDelay);
        /*
         * Configures the animation and delay
         * User : Application
         */
        AX_ERROR_CODE configure(AXAbstractAnimation* config, AX_INT32 startDelay);

        /*
         * Get the configured animation
         * User : Application
         */
        AXAbstractAnimation* getAnimation();
        AX_ERROR_CODE setTransitionAlpha(AX_UINT8 curAlpha);

        /*Overriden API, Please see AXAbstractAnimation::setClipArea*/
        void setClipArea(AXRect *clipArea);

        /*Overriden API, Please see AXAbstractAnimation::getDuration*/
        AX_UINT32 getDuration();

        /*Overriden API, Please see AXAbstractAnimation::isActive*/
        AX_BOOL isActive();

        /* 
         * API to dispose the animation object and its resources. 
         * Animation will not be disposed, either there is parent animation nor animator associated to it.
         *    
         * Overriden API, Please see AXAbstractAnimation::dispose
         */ 
        AX_ERROR_CODE dispose();

        /*         
         * Method to terminate the animations.
         * It is same as the destroy() interface except that animator(player) instance will not be removed.
         *
         * Overriden API, Please see AXAbstractAnimation::terminate
         */
        AX_ERROR_CODE terminate(AXAbstractAnimation *pAnimObj);

    protected:
        /*Overriden API, Please see AXAbstractAnimation::start*/
        AX_ERROR_CODE start();

        /*Overriden API, Please see AXAbstractAnimation::resume*/
        AX_ERROR_CODE resume();

        /*Overriden API, Please see AXAbstractAnimation::pause*/
        AX_ERROR_CODE pause();

        /*Overriden API, Please see AXAbstractAnimation::applyEffect*/
        AX_ERROR_CODE applyEffect();

        /*Overriden API, Please see AXAbstractAnimation::render*/
        AX_ERROR_CODE render(AX_IMAGE_HANDLE planeToRender);

        /*Overriden API, Please see AXAbstractAnimation::stop*/
        AX_ERROR_CODE stop();

        /*Overriden API, Please see AXAbstractAnimation::hide*/
        AX_ERROR_CODE hide();

        /*Overriden API, Please see AXAbstractAnimation::show*/
        AX_ERROR_CODE show();

        /*
         * Method to destroy the animations. 
         * It is same as the terminate() interface and the animator(player) instance will be removed.
         *
         * Overriden API, Please see AXAbstractAnimation::destroy
         */
        AX_ERROR_CODE destroy();

        /*Overriden API, Please see AXAbstractAnimation::restart*/
        AX_ERROR_CODE restart();

        /*Overriden API, Please see AXAbstractAnimation::displayIntialFrame*/
        AX_ERROR_CODE displayIntialFrame();

        /*Overriden API, Please see AXAbstractAnimation::isAnimatorInstanceAlreadyAssosiated*/
        AX_BOOL isAnimatorInstanceAlreadyAssosiated();

        /*Overriden API, Please see AXAbstractAnimation::setAnimatorInstance*/
        void setAnimatorInstance(AXAnimator *animatorObj);


    private:
        AXAbstractAnimation* animObj;
        AX_INT32 delayInMS;
        AX_INT32 startTimeInMS;
        AX_BOOL isAnimationStarted;
        AX_BOOL isRestart;
        /*Internal function */
        /*
         * Method used to start the Animation. This is called from the parent to start the child animations
         * User: Group Animation(Parallel, Sequential) and Delayed Animation
         */
        AX_ERROR_CODE start(AXAbstractAnimation *parentAnimation);


        /*
         * Method used to restart the Animation. This is called from the parent to start the child animations
         * On restart, if the animation is reconfigured, it will consider the new configurations
         * User: Group Animation(Parallel, Sequential) and Delayed Animation
         */
        AX_ERROR_CODE restart(AXAbstractAnimation *parentAnimation);

        /*
         * This method is not required.
         * Since this function is pure virtual in AA, this has to be stubbed
         */
        void sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex);

        /*
         * This method is not required.
         * Since this function is pure virtual in AA, this has to be stubbed
         */
        void bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex);

        /*
         * This method is not required.
         * Since this function is pure virtual in AA, this has to be stubbed
         */
        void setZIndex(AXAbstractAnimation *animObj, AX_INT32 newZIndex);

        /*
         * On stop of the configured animation, this animation has to be stopped.
         */
        void notifyParent(AXAbstractAnimation *animObj, AX_ANIM_STATE* state);

        /*
         * Method used to delegate the clip.
         * Gets the intersection of the parent's final clip and its final clip.
         * Caller: Group Animation(Parallel, Sequential) and Delayed Animation
         */
        void delegateClip();

        AX_ERROR_CODE reverse();

        void doClearFrame();
        
};


#endif /*!__AX_DELAYED_ANIMATION_HXX__*/
