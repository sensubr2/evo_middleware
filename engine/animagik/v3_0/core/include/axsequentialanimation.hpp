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


#ifndef __AX_SEQUENTIAL_ANIMATION_HXX__
#define __AX_SEQUENTIAL_ANIMATION_HXX__

class AXSequentialAnimation : public AXAbstractAnimation
{
    public:

        /*Constructor to create the group*/
        AXSequentialAnimation();

        /*Destructor to destroy the group*/
        virtual ~AXSequentialAnimation();

        /*
         * Add the animation to the front of the display (ie at the and of the list)
         * If the animation is already in running state
         * it will not reflect until restart from the animator is called.
         * If the animation is not running on start it will be reflected.
         * Caller: Animator
         */
        AX_ERROR_CODE add(AXAbstractAnimation *animObj);


        /*
         * Add the animation to the group wrt Zindex.
         * If the animation is already in running state
         * it will not reflect until restart from the animator is called.
         * If the animation is not running on start it will be reflected.
         * Caller: Animator
         */
        AX_ERROR_CODE add(AXAbstractAnimation *animObj, AX_INT32 zOrderIndex);

        /*
         * Remove the animation from this group.
         * If the animation is already in running state
         * it will not reflect until restart from the animator is called.
         * If the animation is not running on start it will be reflected.
         * Caller: Animator
         */
        AX_ERROR_CODE remove(AXAbstractAnimation *animObj);

        /*Overriden API, Please see AXAbstractAnimation::setClipArea*/
        void setClipArea(AXRect *clipArea);

        /*Overriden API, Please see AXAbstractAnimation::getDuration*/
        AX_UINT32 getDuration();

        /*Overriden API, Please see AXAbstractAnimation::isActive*/
        AX_BOOL isActive();

        /*Method to display the configured child animation properties*/
        void displayChildAnimationProperties();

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

        /*****************************************************************************
        * Function Name :   destroy
        * Description   :   Method to destroy the animations.
        *                   This is called from the App Task Context.
        * Parameters    :   void
        * Returns       :   AX_INVALID_STATE - If the Group is destroyed already.
        * Core Logic    :   1. If the Group object is in destroyed state, throw Invalid Error  
        *                   2. Trigger the destroy call for the child nodes(AppTask)
        *                   3. Free the resources and notify the application and parent if available.
        *****************************************************************************/
        AX_ERROR_CODE destroy();

        /*Overriden API, Please see AXAbstractAnimation::restart*/
        AX_ERROR_CODE restart();

        /*Overriden API, Please see AXAbstractAnimation::displayIntialFrame*/
        AX_ERROR_CODE displayIntialFrame();

        /*Overriden API, Please see AXAbstractAnimation::isAnimatorInstanceAlreadyAssosiated*/
        AX_BOOL isAnimatorInstanceAlreadyAssosiated();

        /*Overriden API, Please see AXAbstractAnimation::setAnimatorInstance*/
        void setAnimatorInstance(AXAnimator *animatorObj);

        AX_ERROR_CODE setTransitionAlpha(AX_UINT8 curAlpha);
        
        /* 
         * API to dispose the animation object and its resources. 
         * Animation will not be disposed, either there is parent animation nor animator associated to it.
         *    
         * dispose() on BasicAnimation:
         *          - Sync free the resources. (AppTask)
         *          - Notify the application callback (AppTask)
         *
         * dispose() on GroupAnimation:
         *          - Sync notify the child animation for releasing its resources. (AppTask)
         *          - Notify the application callback (AppTask)
         */ 
        AX_ERROR_CODE dispose();
        
        /*****************************************************************************
        * Function Name : doTerminate
        * Description   : Method to terminate the animation from the list.
        *                   Which in turn clears the previously rendered frame and destroy its resources.
        *                   This is called from the Refresh Context.
        * Parameters    : Void
        * Returns       : Void  
        * Core Logic    : 1. It triggers the applyEffect and render() for an animation.
        *                 2. The above functionality will be continued until list is empty.  
        *****************************************************************************/  
        void doTerminate();

        /*****************************************************************************
        * Function Name :   terminate
        * Description   :   Method to destroy an animation from the group.
        *                   This is called from the App Task Context.
        * Parameters    :   "pAnimObj" - AbstractAnimation which has to be removed. 
        * Returns       :   AX_INVALID_STATE - If the Group is destroyed already.
        *                   errorCode - If the input animation is not available in the list.
        * Core Logic    :   1. If the Group object is in destroyed state, throw Invalid Error  
        *                   2. If the object is available in the active list 
        *                       or Configured List remove it from the list.
        *                   3. Recompute the duration and notification object.
        *****************************************************************************/
        AX_ERROR_CODE terminate(AXAbstractAnimation *pAnimObj);        
        
    private:
        typedef DynamicArray<AXAbstractAnimation*> SequentialAnimList;
        /* This is the Active list. */
        SequentialAnimList animList;
        
        /*
         * During the runtime if a animation is added it would be added to the below list.
         * It would become active only after Restart().
         */
        SequentialAnimList newConfigList;

        /*
         * Child animation will be in the z-Order.
         */
        SequentialAnimList animZIndex, newConfigZIndexList;

        /*
         * When the active animation has been removed from the list
         * It will be marked as tobeRemoved and after restart the anim object will be added to the 
         * removeList and on next refresh cycle it will be cleared and removed.
         */
        SequentialAnimList removeList;
        /*
         * Terminated Animation will be added to the list.
         * On the next refresh it will be terminated/destroyed. 
         */        
        SequentialAnimList terminateList;
        AX_INT32 currentIndex;
        AXAbstractAnimation* notifyAnimObj;
        AXAbstractAnimation* runningAnimation;
        AX_UINT32 maxDuration;
        AX_BOOL isRestart;
        AX_DIRECTION direction;/* direction of triggering the animations in the sequence Animaton, either froward or reverse*/
        /*Internal function*/

        AX_ERROR_CODE reverse();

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
         * Send the animation to the back of the display.
         * All the child animation will be wrt the parent animation.
         * User: Animation (Group, Basic and Delayed)
         */
        void sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex);

        /*
         * Bring the animation to the front of the display.
         * All the child animation will be wrt the parent animation.
         * User: Animation (Group, Basic and Delayed)
         */
        void bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex);

        /*
         * Reorder the animation wrt to the ZIndex
         * All the child animation will be wrt the parent animation.
         * User: Animation (Group, Basic and Delayed)
         */
        void setZIndex(AXAbstractAnimation *animObj, AX_INT32 newZIndex);

        /*
         * Notify the parent animation about the state change.
         * On completeion of the first child, next chile has to be started.
         * Also notify has to be sent to the parent/user about the completion of this group
         * on stop notify for the last animation.
         * User: Animation (Group, Basic and Delayed)
         */
        void notifyParent(AXAbstractAnimation *animObj, AX_ANIM_STATE* state);

        /*
         * Method used to delegate the clip.
         * Gets the intersection of the parent's final clip and its final clip.
         * Request the child to calculate the new clip using the current final clip.
         * Caller: Group Animation(Parallel, Sequential) and Delayed Animation
         */
        void delegateClip();

        /*
         * Method to validate whether the given animation is available in the list
         * User: Internal
         */
        AX_BOOL validate(AXAbstractAnimation *animObj);

        /*
         * Method to calculate the duration of the animation
         * User: Internal
         */
        AX_UINT32 calculateMaxDuration();

        /*
         * Method to get the notification object.
         * Used to send the calback on the status change
         * User: Internal
         */
        AXAbstractAnimation* getParentNotificationObject();

        void rearrangeAnimObj(SequentialAnimList *pAnimList, AXAbstractAnimation *animObj, AX_INT32 newZIndex);


        /*
         * Method to get the animation at the index.
         * User: Internal
         */
        AXAbstractAnimation *animationAt(AX_INT32 index);

        void doClearFrame();
        
        /*Triggeres the next refresh*/
        void triggerNextAnimation(AXAbstractAnimation *pAnimObj);
        void updateParentOrTriggerNext(AXAbstractAnimation *pAnimObj);

        /*Send stop notification to the parent object/user*/
        void sendStopNotification();
        /*Trigger the current animation and update the running animation*/
        void triggerCurAnimation( AXAbstractAnimation* currentAnimation);
};

#endif /*!__AX_SEQUENTIAL_ANIMATION_HXX__*/

