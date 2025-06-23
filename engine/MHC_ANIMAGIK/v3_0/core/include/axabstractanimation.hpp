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


#ifndef __AX_ABSTRACT_ANIMATION_HXX__
#define __AX_ABSTRACT_ANIMATION_HXX__

class AXAnimator;

class AXAbstractAnimation : public AXBase
{
    public:
        /*Parent object for this animation*/
        AXAbstractAnimation *parentAnimObj;

        /* Method to get the object state of the animation */
        AX_ANIM_STATE getState();

#ifdef ENABLE_UNIT_TEST_CASE
        /* Method to Set the object state of the animation */
        void setState(AX_ANIM_STATE animState);
#endif /* ENABLE_UNIT_TEST_CASE */

        /* Method to get the ZOrder index of the animation object */
        AX_INT32 getZIndex();

        /*
         * Method to set the clip area.
         * When a composite animation has a clip area, its descendants will obey the clip.
         * If the parent animation clip is not intersecting the descendant animation clip then it will not be rendered
         */
        virtual void setClipArea(AXRect *clipArea) = 0;

        /*Method to get the final clip area.*/
        AXRect getFinalClip();

        /* Method to get the user clip area.*/
        AXRect getClipArea(void);

        /*To store the Native JNI object*/
        void setUserData(void* userInfo);

        /*To retrieve the Native JNI object*/
        void* getUserData();

        /*
         * Method to set the Z-Index.
         * If the animation has the Parent Object then it will be ordered based on the parent object.
         * If the animator object is set then it will be ordered based on the animator object.
         */
        void setZIndex(AX_INT32 newZIndex);

        /*User to identify the anim object*/
        void setUserTag(AX_UINT32 tag);

        /*To get the User identify of the anim object*/
        AX_INT32 getUserTag();

        /*Has anim object active*/
        virtual AX_BOOL isActive() = 0;

        /*
         * Method to send the animation back of the display.
         * If the animation has the Parent Object then it will be ordered based on the parent object.
         * If the animator object is set then it will be ordered based on the animator object.
         */
        void sendToBack();

        /*
         * Method to bring the animation front of the display.
         * If the animation has the Parent Object then it will be ordered based on the parent object.
         * If the animator object is set then it will be ordered based on the animator object.
         */
        void bringToFront();

        /* Method to check whether animator is already assosiated to the child animations*/
        virtual AX_BOOL isAnimatorInstanceAlreadyAssosiated() = 0;

        /*Constructor */
        AXAbstractAnimation();

        /* 
         * Virtual Destructor for the de-allocating the Animation resources.
         * Why it was virtual destructor?
         * Since the animation object allocation is done through derived class(BasicAnimation) 
         * and de-allocation is done through the base class(AbstractAnimation).
         */
        virtual ~AXAbstractAnimation();

        /* Method to start the animations */
        virtual AX_ERROR_CODE start() = 0;

        /* Method to resume the animations */
        virtual AX_ERROR_CODE resume() = 0;

        /* Method to pause the animations */
        virtual AX_ERROR_CODE pause() = 0;

        /*To calculate the advance cycle of the animation*/
        virtual AX_ERROR_CODE applyEffect() = 0;

        /*
         * To display the computed animation
         * If the animation is of type 3DBasicAnimation the behavior is as below,
         *      - Rendering is done at host level, so the render would be used 
         *         only for destroying the allocated memory during the destroy state.
         *
         * If the animation is of type BasicAnimation the behavior is as below,
         *      - Animagik will compute the frame based on the effects and duration associated to it. 
         *         Also it would destroy the animation on destroy state and callback to 
         *         application if required on the animation state change.
         *
         * If the animation is of type ParallelAnimation the behavior is as below,
         *      - Triggers all its child animation for rendering.
         *
         * If the animation is of type SequenceAnimation the behavior is as below,
         *      - Triggers its child animation for rendering however it will be rendered only if 
         *        the computation has been done by the applyEffect().
         *
         * If the animation is of type DelayAnimation the behavior is as below,
         *      - Triggers its child animation for rendering. 
         *
         * If the animation is of type LoopAnimation the behavior is as below,
         *      - Triggers its child animation for rendering.
         *         
         */
        virtual AX_ERROR_CODE render(AX_IMAGE_HANDLE planeToRender) = 0;

        /* Method to stop the animations */
        virtual AX_ERROR_CODE stop() = 0;

        /* Method to hide the animations */
        virtual AX_ERROR_CODE hide() = 0;

        /* Method to show the animation */
        virtual AX_ERROR_CODE show() = 0;

        /* 
         * Method to destroy the animations. 
         * It is same as the terminate() interface and the animator(player) instance will be removed.
         *
         * destroy() on BasicAnimation:
         *          - Mark the animation as destroy from the application stack(AppTask)
         *          - In the next Refresh Cycle, it will clear the rendered frame (Refresh Task)
         *          - Notify the application callback (Refresh Task)
         *          - Free the resources and mark the object as destroyed. (Refresh Task)
         *          - Notify parent if available.(Refresh Task)
         */
        virtual AX_ERROR_CODE destroy() = 0;

        /* 
         * Method to terminate the running animation from the Group/Player.
         * It is same as the destroy() interface except that animator(player) instance will not be removed.         
         *
         * terminate() on BasicAnimation:
         *          - Mark the animation as destroy from the application stack(AppTask)
         *          - In the next Refresh Cycle, it will clear the rendered frame (Refresh Task)
         *          - Notify the application callback (Refresh Task)
         *          - Free the resources and mark the object as destroyed. (Refresh Task)
         *          - Notify parent if available.(Refresh Task)
         *
         * terminate() on GroupAnimation:
         *          - Remove the animation from the list sync.(AppTask)
         *          - On next refresh cycle it will clear the rendered frame(Refresh Task)
         *          - Notify the application callback (Refresh Task)
         *          - Free the resources and mark the object as destroyed. (Refresh Task)
         *          - Notify parent if available.(Refresh Task)
         *          - Note: The Group Animation will not destroyed.
         */
        virtual AX_ERROR_CODE terminate(AXAbstractAnimation *pAnimObj) = 0;

        /* Method to restart the animation */
        virtual AX_ERROR_CODE restart() = 0;

        /* Method to display the initial frame of the animations*/
        virtual AX_ERROR_CODE displayIntialFrame() = 0;

        /* Method to restart the animation */
        virtual AX_ERROR_CODE restart(AXAbstractAnimation *parentAnimation) = 0;

        /* Method to start the child animations */
        virtual AX_ERROR_CODE start(AXAbstractAnimation *parentAnimation) = 0;

        virtual void notifyParent(AXAbstractAnimation *animObj, AX_ANIM_STATE * state) = 0;

        /*Method to reverse the animation.*/
        virtual AX_ERROR_CODE reverse();

        /* Method to set the animator instance to the child animations*/
        virtual void setAnimatorInstance(AXAnimator *animatorObj) = 0;

        virtual void delegateClip() = 0;

        /* Method to set the ZOrder index of the animation object */
        virtual void setZIndex(AXAbstractAnimation *animObj, AX_INT32 newZIndex) = 0;

        /* Method to bring the animation to the top of the rendering */
        virtual void bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex) = 0;

        /* Method to send the animation to the back of the rendering */
        virtual void sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex) = 0;

        virtual AX_UINT32 getDuration() = 0;

        /*Set the animator instance to null. So on next refresh cycle it will be freed up*/
        void freeResources();

        /*Z-Index of the animation object*/
        AX_INT32 ZIndex;
        /* Clip area of the animation.
           When a composite animation has a clip area, its descendants will obey the clip.
           If the parent animation clip is not intersecting the descendant animation clip then it will not be rendered */
        AXRect clipArea;

        /*Final Intersection of the parent clips*/
        AXRect modifiedClip;
        /*To store the JNI structure*/
        void * userInfo;
        /*Unique tag associated by the user to identify the animation*/
        AX_UINT32 tag;

        /*Instance of the animator */
        AXAnimator *animator;

        /*Is the animation is hidden or visible to the screen*/
        AX_BOOL isVisible;

        /*Current state of the animation object*/
        AX_ANIM_STATE objState;

        AXAnimator* getAnimatorInstance();

        virtual AX_ERROR_CODE setTransitionAlpha(AX_UINT8 curAlpha);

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
        virtual AX_ERROR_CODE dispose() = 0;

        /*If the running animation has been removed from the list it has to be cleared in the next refresh cycle after restart*/
        AX_BOOL markToRemove;

        /*Reset the animation parameters like ParentObj, Animator, clip and object state*/
        virtual void reset();

        /*Clears the animation from the screen. The animation were from the removeList*/
        virtual void doClearFrame() = 0;

        /*If the object is set to destroy then it will destroyed in the next cycle*/
        AX_BOOL markToDestroy;     
   
        /*Returns the markToDestroy var, if returns TRUE the object will be destroyed in the next cycle */
        AX_BOOL getMarktoDestroyFlag();
};

#endif /*!__AX_ABSTRACT_ANIMATION_HXX__*/

