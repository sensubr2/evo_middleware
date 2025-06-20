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

#ifndef __AX_3DBASICANIMATION_HXX__
#define __AX_3DBASICANIMATION_HXX__

#include "ax3dabsanimcfg.hpp"

class AX3DBasicAnimation : public AXAbstractAnimation
{
    public:
        /*
         * Constructor to create a BA
         * User : Application
         */
        AX3DBasicAnimation();

        /*
         * Destructor for BA
         * User : Application
         */
        virtual ~AX3DBasicAnimation();

        /*
         * To configure the created BA object
         * User : Application
         */
        AX_ERROR_CODE configure(AX3DSceneAnimCfg config);

        /*
         * To reconfigure the BA.
         * If "startFromCurrentFrame" is set to AX_TRUE, animation will start from the current rendered position
         * Note: After reconfigure, restart has to be called through animator
         * User : Application
         */
        AX_ERROR_CODE reconfigure(AX3DSceneAnimCfg config, AX_BOOL startFromCurrentFrame);

        /*
         * To get the current configuration
         * User : Application
         */
        AX3DAbsAnimCfg getAnimationConfig();

        /*Overriden API, Please see AXAbstractAnimation::setClipArea*/
        void setClipArea(AXRect *clipArea);

        /*Overriden API, Please see AXAbstractAnimation::getDuration*/
        AX_UINT32 getDuration();

        /*Overriden API, Please see AXAbstractAnimation::isActive*/
        AX_BOOL isActive();

        void callbackFromHost(AX_ANIM_STATE animState);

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

        /*Overriden API, Please see AXAbstractAnimation::displayIntialFrame*/
        AX_ERROR_CODE displayIntialFrame();

        /*Overriden API, Please see AXAbstractAnimation::isAnimatorInstanceAlreadyAssosiated*/
        AX_BOOL isAnimatorInstanceAlreadyAssosiated();

        /*Overriden API, Please see AXAbstractAnimation::setAnimatorInstance*/
        void setAnimatorInstance(AXAnimator *animatorObj);
        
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
        AX_ERROR_CODE terminate(AXAbstractAnimation *pAnimObj);
        

    private:
        AX3DSceneAnimCfg currentConfig;
        AX3DSceneAnimCfg newConfig;
        AX_BOOL newConfigStartFromCurrentFrame;
        AX_BOOL isNewConfigAdded;
        AX_BOOL isUserHasStopped;
        AX_BOOL isAnimDeleted; // Zombie state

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

};



#endif /*!__AX_3DBASICANIMATION_HXX__*/

