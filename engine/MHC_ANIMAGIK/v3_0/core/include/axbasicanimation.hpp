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

#ifndef __AX_BASICANIMATION_HXX__
#define __AX_BASICANIMATION_HXX__

class AXFrameProperties : public AXBase
{
    public:
        AXRect outputRect;
        AXRect inputRect;
        AXImage srcImage;
        AXRect clipArea;
        AX_UINT32 color;
        AX_UINT8 alpha;

    AXFrameProperties()
    {
        alpha = 0;
        color = 0;
    }
};

class AXBasicAnimation : public AXAbstractAnimation
{
    public:
        /*
         * Constructor to create a BA
         * User : Application
         */
        AXBasicAnimation();

        /*
         * Destructor for BA
         * User : Application
         */
        virtual ~AXBasicAnimation();

        /*
         * To configure the created BA object
         * User : Application
         */
        AX_ERROR_CODE configure(AXAnimationConfiguration config);

        /*
         * To reconfigure the BA.
         * If "startFromCurrentFrame" is set to AX_TRUE, animation will start from the current rendered position
         * Note: After reconfigure, restart has to be called through animator
         * User : Application
         */
        AX_ERROR_CODE reconfigure(AXAnimationConfiguration config, AX_BOOL startFromCurrentFrame);
        /*
         * To get the current animation boundary area
         * User : Application
         */		
        AX_ERROR_CODE getAnimationCurrentBounds(AX_RECT *currentBounds);

        /*
         * Set the animation boundary
         * If the boundary is set and when animation crossed this boundary,
         * callback will be sent to user (If registered)
         * User : Application
         */
        AX_ERROR_CODE setAnimationBoundary(AXRect boundary);

        /*
         * To get the current configuration
         * User : Application
         */
        AXAnimationConfiguration getAnimationConfig();

        /*
         * Method to cache the last rendered backgroung
         * User: Application
         */
        AX_ERROR_CODE setLastFrameCache(AXImage* lastFrameCacheCanvas);


        /*Overriden API, Please see AXAbstractAnimation::setClipArea*/
        void setClipArea(AXRect *clipArea);

        /*Overriden API, Please see AXAbstractAnimation::getDuration*/
        AX_UINT32 getDuration();

        /*Overriden API, Please see AXAbstractAnimation::isActive*/
        AX_BOOL isActive();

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
         * destroy() on BasicAnimation:
         *          - Mark the animation as destroy from the application stack(AppTask)
         *          - In the next Refresh Cycle, it will clear the rendered frame (Refresh Task)
         *          - Notify the application callback (Refresh Task)
         *          - Free the resources and mark the object as destroyed. (Refresh Task)
         *          - Notify parent if available.(Refresh Task)
         */
        AX_ERROR_CODE destroy();

        /*Overriden API, Please see AXAbstractAnimation::restart*/
        AX_ERROR_CODE restart();

        /*Overriden API, Please see AXAbstractAnimation::reverse*/
        AX_ERROR_CODE reverse();

        /*Overriden API, Please see AXAbstractAnimation::displayIntialFrame*/
        AX_ERROR_CODE displayIntialFrame();

        /*Overriden API, Please see AXAbstractAnimation::isAnimatorInstanceAlreadyAssosiated*/
        AX_BOOL isAnimatorInstanceAlreadyAssosiated();

        /*Overriden API, Please see AXAbstractAnimation::setAnimatorInstance*/
        void setAnimatorInstance(AXAnimator *animatorObj);

        /*
         * To get the Current Frame Property
         * User: Effects Module, Host Renders
         */
        AXFrameProperties *getCurrentFrameProperties();

        /*
         * To get the Previous Frame Property
         * User: Host Renders for clearing the previous frame
         */
        AXFrameProperties *getPrevFrameProperties();

        /*
         * Method to get the completion of the animation
         * Caller: Effect Controller Module
         */
        void setAnimEnd();

        void notifyLoopCompletion();

        /*
         * Method to tell render to use the color instead of image.
         * When Rectangle effect is configured then Color has to be used as src image
         * Caller: Effect Module
         */
        void useColorAsSrc();

        /*
         * Method to tell whether color source to use or image src has to use.
         * User: Host Render
         */
        AX_BOOL isColorSrcToUse();

        /*
         * Method used to get the updated duration.
         * In case of to and fro the user duration will modified by half.
         * Caller: Effect Module
         */
        AX_INT32 getUpdatedDuration();

        /*
         * Method used to modify the updated duration.
         * In case of Reverse elapsed time has to be the duration.
         * Caller: Effect Module
         */
        void modifyUpdatedDuration(AX_INT32 duration);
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
        AX_BOOL isLoopInfinite;

        /* 
         * Method to terminate the animations.
         * It is same as the destroy() interface except that animator(player) instance will not be removed.         
         *
         * terminate() on BasicAnimation:
         *          - Mark the animation as destroy from the application stack(AppTask)
         *          - In the next Refresh Cycle, it will clear the rendered frame (Refresh Task)
         *          - Notify the application callback (Refresh Task)
         *          - Free the resources and mark the object as destroyed. (Refresh Task)
         *          - Notify parent if available.(Refresh Task)
         */
        AX_ERROR_CODE terminate(AXAbstractAnimation *pAnimObj);
        
    private:
        AXRect animBound;
        AXAnimationConfiguration currentConfig;
        AXAnimationConfiguration newConfig;
        AXFrameProperties *currentFrameProp;
        AXFrameProperties *prevFrameProp;
        AXEffectController axeffectcntrl;
        AXImage *lastFrameCacheCanvas;
        AX_BOOL newConfigStartFromCurrentFrame;
        AX_BOOL isLastFrameCleared;
        AX_BOOL isNewConfigAdded;
        AX_BOOL isUserHasStopped;
        AX_BOOL endFlag;
        AX_BOOL isColorSrc;
        AX_BOOL isValidToRender;
        AX_BOOL isAnimDeleted; // Zombie state
        AX_BOOL isOutOfBoundRegistered; // For Out of Bound callback
        AX_INT32 duration;
        AX_BOOL userRetainFrame;
        AX_UINT8 curTranAlpha;
        AX_BOOL isTransitionStarted;
        AX_BOOL isReverseStarted;
        
	AX_BOOL isAnimationInsideBoundOnPrevFrame;
        /*Internal function*/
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
         * For BA this method is not required.
         * Since this function is pure virtual in AA, this has to be stubbed
         */
        void sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex);

        /*
         * For BA this method is not required.
         * Since this function is pure virtual in AA, this has to be stubbed
         */
        void bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex);

        /*
         * For BA this method is not required.
         * Since this function is pure virtual in AA, this has to be stubbed
         */
        void setZIndex(AXAbstractAnimation *animObj, AX_INT32 newZIndex);

        /*
         * For BA this method is not required.
         * Since this function is pure virtual in AA, this has to be stubbed
         */
        void notifyParent(AXAbstractAnimation *animObj, AX_ANIM_STATE * state);

        /*
         * Method used to delegate the clip.
         * Gets the intersection of the parent's final clip and its final clip.
         * Caller: Group Animation(Parallel, Sequential) and Delayed Animation
         */
        void delegateClip();

        void doClearFrame();
        /*
         * Method used to get whether the current frame can be rendered or not.
         * This method validates the image handle associated with image class.
         * Caller: Internal
         */
         AX_BOOL isEqual(AX_IMAGE_HANDLE dstPlnID, AX_IMAGE_HANDLE configedPlane);

#ifdef AX_V3_DEBUG
        /* prints the current configuration*/
        void printCfg(AX_INT8 *callerFn, AXAnimationConfiguration cfg);

 #define DBG_PRINT_CONFIG(__X__) printCfg __X__;
#else
 #define DBG_PRINT_CONFIG(__X__) 
#endif /* AX_V3_DEBUG */
};

#define IS_ANIMATION_OUT_OF_BOUND(isAnimationInsideBoundaryONCurrentFrame, isAnimationInsideBoundOnPrevFrame) ((isAnimationInsideBoundaryONCurrentFrame == AX_FALSE) && (isAnimationInsideBoundOnPrevFrame == AX_TRUE))



#endif /*!__AX_ANIMATION_HXX__*/

