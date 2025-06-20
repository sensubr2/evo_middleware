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
 *  Description	        :  Implementation for basic animation
 *  File Name           :  AXBasicAnimation.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/
#include <math.h>

#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "axinterpolator.hpp"
#include "nativeanimobject.hpp"
#include "axclient.hpp"
#include "aximage.hpp"
#include "axhostinterface.h"
#include "dynamicarray.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "axbasicanimation.hpp"
#include "axabstracteffect.hpp"
#include "axanimatorstate.hpp"
#include "axanimator.hpp"
#include "axrenderlist.hpp"
#include "axutil.hpp"
#include "axhost.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

extern "C" void PDdbg_msg(const char *msg, ...);

#ifdef AX_V3_DEBUG
/* 
 * To keep track of animations 
 * HIGH_BYTE = ANIMATION TYPE
 *  0x00 - BA
 *  0x10 - LA
 *  0x20 - DA
 *  0x40 - PA
 *  0x80 - SA
 *  0x08 - 3DBA 
 * LOW_BYTE = ANIMATION COUNTER
 */
static AX_UINT32 basicAnimTag = 0x0000; 

#define ASSIGN_AND_INCREMENT_BASIC_ANIM_COUNTER tag = basicAnimTag; basicAnimTag++;
#else
#define ASSIGN_AND_INCREMENT_BASIC_ANIM_COUNTER 
#endif /* AX_V3_DEBUG */

AXBasicAnimation::AXBasicAnimation()
{
    DBG((CVR_API, MOD_ANIM, "BA Constructor Enter\n"));
    
    isLastFrameCleared = AX_FALSE;
    newConfigStartFromCurrentFrame = AX_FALSE;
    animator = NULL;
    lastFrameCacheCanvas = NULL;
    isVisible = AX_TRUE;
    endFlag = AX_FALSE;
    isNewConfigAdded = AX_FALSE;

    parentAnimObj = NULL;
    isAnimationInsideBoundOnPrevFrame = AX_FALSE;
    currentFrameProp = new AXFrameProperties();
    prevFrameProp = new AXFrameProperties();

    isValidToRender = AX_FALSE;
    isAnimDeleted = AX_FALSE;
    isColorSrc = AX_FALSE;
    curTranAlpha = 0xFF;
    isTransitionStarted = AX_FALSE;
    userInfo = NULL;
    isReverseStarted = AX_FALSE;
    ASSIGN_AND_INCREMENT_BASIC_ANIM_COUNTER;
    DBG((CVR_API, MOD_ANIM, "BA Constructor Exit\n"));
}

AX_ERROR_CODE AXBasicAnimation::configure(AXAnimationConfiguration config)
{
    AXRect temp;
    AX_ERROR_CODE retStatus = AX_ERROR;
    AX_BOOL IsNullEffect = config.listEffect->isEmpty();

    DBG((CVR_API, MOD_ANIM, "BA Config Enter\n"));
        
    AXSys::pfExclusiveLock();

    if(IsNullEffect == AX_FALSE)
    {
        currentConfig = config;

        isLoopInfinite = AX_FALSE;
        
        if(currentConfig.loopPlayMode != AX_NO_LOOP_PLAY)
        {
            if(currentConfig.loopCount == 0)
            {
                isLoopInfinite = AX_TRUE;
            }
        }
                
        temp = config.dstImage.getInputRect();
        modifiedClip = clipArea = temp;
        objState = AX_ANIM_STATE_CONFIGURED;
        retStatus = AX_OK;

        DBG((CVR_MJR, MOD_ANIM, "BA Config Tag[%d] IsNullEffect[%d] State[%d]\n", tag, IsNullEffect, objState));
    }

    DBG_PRINT_CONFIG(((AX_INT8 *)"CONFIGURE", currentConfig));

    if(retStatus != AX_OK)
    {
        DBG((CVR_ERR, MOD_ANIM, "BA Config Tag[%d] IsNullEffect[%d] State[%d]\n", tag, IsNullEffect, objState));
    }

    AXSys::pfExclusiveUnLock();
    
    DBG((CVR_API, MOD_ANIM, "BA Config Exit\n"));
    
    return retStatus;
}

AX_ERROR_CODE AXBasicAnimation::reconfigure(AXAnimationConfiguration pnewConfig, AX_BOOL startFromCurrentFrame)
{
    AX_ERROR_CODE retStatus = AX_ERROR;
    AX_BOOL IsNullEffect = pnewConfig.listEffect->isEmpty();

    DBG((CVR_API, MOD_ANIM, "BA Re-Config Enter\n"));

    AXSys::pfExclusiveLock();

    if(currentConfig.listEffect != NULL && IsNullEffect == AX_FALSE)
    {
        this->newConfig = pnewConfig;

        isNewConfigAdded = AX_TRUE;
        newConfigStartFromCurrentFrame = startFromCurrentFrame;
        retStatus = AX_OK;

        DBG_PRINT_CONFIG(((AX_INT8 *)"RE-CONFIGURE", newConfig));
    }
    
    DBG((CVR_MJR, MOD_ANIM, "BA ReConfig Tag[%d] IsNullEffect[%d] StartCurFrame[%d]\n", tag, IsNullEffect, startFromCurrentFrame));
    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "BA Re-Config Exit\n"));
    return retStatus;
}

AX_ERROR_CODE AXBasicAnimation::start()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "BA User Start Enter\n"));
    
    AXSys::pfExclusiveLock();
    
    if ((objState == AX_ANIM_STATE_CONFIGURED)
            || (objState == AX_ANIM_STATE_ACTIVATED)
            || (objState == AX_ANIM_STATE_STOPPED))
    {
        errorCode = start(parentAnimObj);

    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    DBG((CVR_MJR, MOD_ANIM, "BA User Start Tag[%d] errorCode[%d] objState[%d]\n", tag, errorCode, objState));
    AXSys::pfExclusiveUnLock();
    
    DBG((CVR_API, MOD_ANIM, "BA User Start Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXBasicAnimation::start(AXAbstractAnimation *parentAnimation)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXFrameProperties  resetVal;
    
    DBG((CVR_API, MOD_ANIM, "BA Internal Start Enter\n"));

    isReverseStarted = AX_FALSE;

    DBG_PRINT_CONFIG(((AX_INT8 *)"START", currentConfig));

    if ((objState == AX_ANIM_STATE_CONFIGURED)
                || (objState == AX_ANIM_STATE_ACTIVATED)
                || (objState == AX_ANIM_STATE_STOPPED))
    {
        if(currentConfig.loopPlayMode == AX_LOOP_PLAY_TO_AND_FRO)
        {
            duration = currentConfig.duration/2;
        }
        else
        {
            duration = currentConfig.duration;
        }

        currentConfig.listEffect->resetEffect();
        isAnimationInsideBoundOnPrevFrame = AX_FALSE;
        userRetainFrame = currentConfig.retainFrame;
        isTransitionStarted = AX_FALSE;
        objState = AX_ANIM_STATE_STARTED;
        isLastFrameCleared = AX_FALSE;
        this->axeffectcntrl.resetInterpolatorParameters();
        DBG((CVR_MJR, MOD_ANIM, "BA Start Tag: %d\n", tag));
        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification START Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STARTED, AX_FALSE);
        }

        axeffectcntrl.setState(ANIM_STATE_START);
        currentConfig.listEffect->applyStartFrameProp(this);
        isValidToRender = AX_FALSE;

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    DBG((CVR_MJR, MOD_ANIM, "BA parent Start Tag[%d] errorCode[%d] objState[%d]\n", tag, errorCode, objState));

    DBG((CVR_API, MOD_ANIM, "BA Internal Start Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXBasicAnimation::restart(AXAbstractAnimation *parentAnimation)
{
    DBG((CVR_API, MOD_ANIM, "BA Internal Restart Enter\n"));

    AXSys::pfExclusiveLock();
    objState = AX_ANIM_STATE_STARTED;

    /*1. Need to calculate the current frame to update the start animation area on dynamic reconfiguration*/
    if(newConfigStartFromCurrentFrame == AX_TRUE)
    {
        AX_UINT32  currentProgressionTime = axeffectcntrl.getCurrentProgressionTime((AX_INT32)(animator->getCurrentOSTime()), this);
        currentConfig.listEffect->applyCurrentFrameProp(currentProgressionTime, this);
    }

    /*2. update the Effects list according to the given configuration*/
    if(isNewConfigAdded == AX_TRUE)
    {
        /*a.Destroy the prev effect list*/
        currentConfig.listEffect->removeAll();
        delete currentConfig.listEffect;
        /*b.Add new configuration(effects list is part of configuration)*/
        currentConfig = newConfig;
		
        DBG_PRINT_CONFIG(((AX_INT8 *)"RESTART", currentConfig));
		
        isLoopInfinite = AX_FALSE;        
        if(currentConfig.loopPlayMode != AX_NO_LOOP_PLAY)
        {
            if(currentConfig.loopCount == 0)
            {
                isLoopInfinite = AX_TRUE;
            }
        }
        /*c. Reset the interpolator parametes */		
        axeffectcntrl.resetInterpolatorParameters();
        isNewConfigAdded = AX_FALSE;
       
    }
    else
    {
        currentConfig.listEffect->resetEffect();
    }
    isLastFrameCleared = AX_FALSE;
    isReverseStarted = AX_FALSE;
    
    axeffectcntrl.setState(ANIM_STATE_START);

    userRetainFrame = currentConfig.retainFrame;

    if(currentConfig.loopPlayMode == AX_LOOP_PLAY_TO_AND_FRO)
    {
        duration = currentConfig.duration/2;
    }
    else
    {
        duration = currentConfig.duration;
    }

    /*4. a. Update/overwrite the start animation frame in the given configuration with the current animation fame,
            which has been calculated at begining of this function before updating the Effects list.
            b. Update the animation start time with the current OS time */
    if(newConfigStartFromCurrentFrame == AX_TRUE)
    {
        currentConfig.listEffect->setStartEffect(currentFrameProp);
        axeffectcntrl.getCurrentProgressionTime((AX_INT32)(animator->getCurrentOSTime()), this);
    }
    /*5 Update the animation's current/first frame with the given animation configuration*/	
	currentConfig.listEffect->applyStartFrameProp(this);

    isTransitionStarted = AX_FALSE;
    isValidToRender = AX_FALSE;
    endFlag = AX_FALSE;
    
    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "BA Internal Restart Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AXBasicAnimation::stop()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "BA Stop Enter\n"));

    AXSys::pfExclusiveLock();

    if ((objState == AX_ANIM_STATE_STARTED) || (objState == AX_ANIM_STATE_PAUSED))
    {
        axeffectcntrl.setState(ANIM_STATE_STOPPED);
        objState = AX_ANIM_STATE_STOPPED;

        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification STOP Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STOPPED, AX_FALSE);
        }

        //PDdbg_msg("Notify Stop Tag:%d\n", tag);

        if(parentAnimObj != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "Notify Stop Tag:%d\n", tag));
            parentAnimObj->notifyParent(this, &objState);
        }
        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();
    
    DBG((CVR_API, MOD_ANIM, "BA Stop Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AXBasicAnimation::pause()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "BA Pause Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_STARTED)
    {
        axeffectcntrl.setState(ANIM_STATE_PAUSED);
        objState = AX_ANIM_STATE_PAUSED;

        isLastFrameCleared = AX_FALSE;

        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification PAUSE Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_PAUSED, AX_FALSE);
        }
        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "BA Pause Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AXBasicAnimation::resume()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "BA Resume Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_PAUSED)
    {
        objState = AX_ANIM_STATE_STARTED;
        axeffectcntrl.setState(ANIM_STATE_RESUME);
        errorCode = AX_OK;
        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification RESUME/START Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STARTED, AX_FALSE);
        }
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "BA Resume Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AXBasicAnimation::show()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "BA Show Enter\n"));

    AXSys::pfExclusiveLock();

    if((objState != AX_ANIM_STATE_DESTROYED) && (isVisible != AX_TRUE))
    {
        DBG((CVR_MJR, MOD_ANIM, "Show Animation Userdata[%d]\n", tag));
        isVisible = AX_TRUE;
        isLastFrameCleared = AX_FALSE;

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "BA Show Exit\n"));    
    
    return errorCode;
}

AX_ERROR_CODE AXBasicAnimation::hide()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "BA Hide Enter\n"));

    AXSys::pfExclusiveLock();

    if((objState != AX_ANIM_STATE_DESTROYED) && (isVisible != AX_FALSE))
    {
        isVisible = AX_FALSE;
        DBG((CVR_MJR, MOD_ANIM, "Hidden Animation Userdata[%d]\n", tag));

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "BA Hide Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AXBasicAnimation::applyEffect()
{
    AX_UINT32 currentTime = 0;
    AXSys *initInfo = animator->getClient()->axSys;
    AXHost* host = initInfo->getHostRender();
    AX_BOOL isClearReqd = initInfo->isClearAnimBufRequired();

    DBG((CVR_API, MOD_ANIM, "BA ApplyEffect Enter\n"));

    isTransitionStarted = AX_FALSE; 

    DBG((CVR_FRQ, MOD_ANIM, "Tag[%d] objState[%d] NativeState[%d]\n", tag, objState, axeffectcntrl.getState()));

    if(AX_ANIM_STATE_INVALID != objState)
    {
        isValidToRender = AX_FALSE;
        
        switch(objState)
        {
            case AX_ANIM_STATE_DESTROYED:
            {
                /*Object is in zombie state*/
                if((isAnimDeleted == AX_FALSE) && (currentConfig.listEffect != NULL))
                {
                    isValidToRender = AX_TRUE;
                    /*obj has to be dirty as in render() it has to be copied to the app canvas and destroy itself*/
                    animator->getClient()->setAnimDirty();
                    currentConfig.listEffect->applyEndFrameProp(this);
                    AXUtil::updateDirtyRect(this, &currentFrameProp->outputRect);

                    /*Clear the prev frame if anim object is visible*/
                    if(isVisible == AX_TRUE)
                    {
                        host->clearFrame(this, isClearReqd);
                    }
                }
            }
            break;

            case AX_ANIM_STATE_ACTIVATED:
            {
                isValidToRender = AX_TRUE;
                animator->getClient()->setAnimDirty();

                currentConfig.listEffect->applyStartFrameProp(this);

                if (isVisible == AX_TRUE)
                {
                    DBG((CVR_FRQ, MOD_ANIM, "ApplyEffect Running Clear Userdata[%d]\n", tag));
                    host->clearFrame(this, isClearReqd);
                }
                else
                {
                    if(isLastFrameCleared == AX_FALSE)
                    {
                        DBG((CVR_FRQ, MOD_ANIM, "ApplyEffect Running & Hidden Clear Userdata[%d]\n", tag));
                        host->clearFrame(this, isClearReqd);
                        isLastFrameCleared = AX_TRUE;
                    }
                }
                AXUtil::updateDirtyRect(this, &currentFrameProp->outputRect);
            }
            break;

            case AX_ANIM_STATE_STARTED:
            case AX_ANIM_STATE_PAUSED:
            {
                AX_UINT32 curOSTime = animator->getClient()->getRenderView()->getCurrentOSTime();

                currentTime = axeffectcntrl.getCurrentProgressionTime(curOSTime, this);
                DBG((CVR_FRQ, MOD_ANIM, "BA Start Tag: %d currentTime = %d\n", tag, currentTime));
                currentConfig.listEffect->applyCurrentFrameProp(currentTime, this);
                isValidToRender = AX_TRUE;
                animator->getClient()->setAnimDirty();

                DBG((CVR_FRQ, MOD_ANIM, "BA Curr Color = 0x%X \n", currentFrameProp->color));

                if (isVisible == AX_TRUE)
                {
                    DBG((CVR_FRQ, MOD_ANIM, "ApplyEffect Running Clear Userdata[%d]\n", tag));
                    host->clearFrame(this, isClearReqd);
                }
                else
                {
                    if(isLastFrameCleared == AX_FALSE)
                    {
                        DBG((CVR_FRQ, MOD_ANIM, "ApplyEffect Running & Hidden Clear Userdata[%d]\n", tag));
                        host->clearFrame(this, isClearReqd);
                        isLastFrameCleared = AX_TRUE;
                    }
                }
                AXUtil::updateDirtyRect(this, &currentFrameProp->outputRect);
            }
            break;

            case AX_ANIM_STATE_STOPPED:
            {
                AX_UINT32 curOSTime = animator->getClient()->getRenderView()->getCurrentOSTime();

                DBG((CVR_FRQ, MOD_ANIM, "BA Stop Curr Tag = %d Color = 0x%X \n", tag, currentFrameProp->color));

                DBG((CVR_FRQ, MOD_ANIM,"Animation Stopped Tag:%d\n", tag));

                //isValidToRender = AX_TRUE;
                currentTime = axeffectcntrl.getCurrentProgressionTime(curOSTime, this);
                DBG((CVR_FRQ, MOD_ANIM, "CurTime-%d\n",currentTime));
                currentConfig.listEffect->applyCurrentFrameProp(currentTime, this);

                if(isVisible == AX_TRUE)
                {
                    if(userRetainFrame == AX_TRUE)
                    {
                        isValidToRender = AX_TRUE;
                        animator->getClient()->setAnimDirty();
                        DBG((CVR_FRQ, MOD_ANIM, "ApplyEffect Stop Clear Userdata[%d]\n", tag));
                        host->clearFrame(this, isClearReqd);
                    }
                    else
                    {
                        if(isLastFrameCleared == AX_FALSE)
                        {
                            isValidToRender = AX_TRUE;
                            animator->getClient()->setAnimDirty();
                            DBG((CVR_FRQ, MOD_ANIM, "ApplyEffect Stop Clear Userdata[%d]\n", tag));
                            host->clearFrame(this, isClearReqd);
                            isLastFrameCleared = AX_TRUE;
                        }
                    }
                }
                else
                {
                    if(isLastFrameCleared == AX_FALSE)
                    {
                        isValidToRender = AX_TRUE;
                        animator->getClient()->setAnimDirty();
                        DBG((CVR_FRQ, MOD_ANIM, "ApplyEffect Stop Clear Userdata[%d]\n", tag));
                        host->clearFrame(this, isClearReqd);
                        isLastFrameCleared = AX_TRUE;
                    }
                }
                AXUtil::updateDirtyRect(this, &currentFrameProp->outputRect);
            }
            break;

            default:
            {
                isValidToRender = AX_FALSE;
            }
            break;
        }
    }

    DBG((CVR_API, MOD_ANIM, "BA ApplyEffect Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AXBasicAnimation::render(AX_IMAGE_HANDLE planeToRender)
{
    AXSys *initInfo = animator->getClient()->axSys;

    DBG((CVR_API, MOD_ANIM, "BA Render Enter\n"));

    DBG((CVR_FRQ, MOD_ANIM, "BA Tag[%d] objState[%d] isValidToRender[%d] \n", tag, objState, isValidToRender));

    if((AX_ANIM_STATE_INVALID != objState) && (isValidToRender == AX_TRUE))
    {
        if(isTransitionStarted == AX_TRUE)
        {
            currentFrameProp->alpha = curTranAlpha;
        }

        switch(objState)
        {
            case AX_ANIM_STATE_DESTROYED:
            {
                isAnimDeleted = AX_TRUE;

                if(lastFrameCacheCanvas != NULL)
                {
                    initInfo->getHostRender()->renderAnimToCanvas(this, lastFrameCacheCanvas);
                }

                if(isNewConfigAdded == AX_TRUE)
                {
                   newConfig.listEffect->removeAll(); 
                   delete newConfig.listEffect;
                   newConfig.listEffect = NULL;
                }

                if(currentConfig.listEffect != NULL)
                {
                    currentConfig.listEffect->removeAll();
                    delete currentConfig.listEffect;
                    currentConfig.listEffect = NULL;
                }

                DBG((CVR_MJR, MOD_ANIM, "Mark Object for Destroy Tag[%d]\n", tag));
                
                freeResources();
                
                markToDestroy = AX_TRUE;
                
                if(parentAnimObj != NULL)
                {
                    DBG((CVR_MJR, MOD_ANIM, "Parent Notification DESTROY Tag[0x%x]\n", tag));
                    parentAnimObj->notifyParent(this, &objState);
                }
                objState = AX_ANIM_STATE_INVALID;
            }
            break;

            case AX_ANIM_STATE_ACTIVATED:
            case AX_ANIM_STATE_STARTED:
            case AX_ANIM_STATE_PAUSED:
            {
                AX_BOOL canRenderFrame = AX_FALSE;
                AXImage& configPlane = currentConfig.dstImage;
                
                canRenderFrame = isEqual(planeToRender, configPlane.getImageHandle());
                if(isVisible == AX_TRUE && canRenderFrame == AX_TRUE)
                {                    
                    DBG((CVR_FRQ, MOD_ANIM, "ApplyEffect Render Userdata[%d]\n", tag));
                    initInfo->getHostRender()->renderAnimationFrame(this);
                    *prevFrameProp = *currentFrameProp;
                }
            }
            break;

            case AX_ANIM_STATE_STOPPED:
            {
                AX_BOOL canRenderFrame = AX_FALSE;
                AXImage& configPlane = currentConfig.dstImage;

                canRenderFrame = isEqual(planeToRender, configPlane.getImageHandle());
                
                if((isVisible == AX_TRUE) && (userRetainFrame == AX_TRUE))
                {
                    if(canRenderFrame == AX_TRUE)
                    {
                        DBG((CVR_FRQ, MOD_ANIM, "ApplyEffect Render Userdata[%d]\n", tag));
                        initInfo->getHostRender()->renderAnimationFrame(this);
                        *prevFrameProp = *currentFrameProp;
                    }
                }
            }
            break;
        }
		if(objState != AX_ANIM_STATE_DESTROYED)
		{
			/* Notify the callback method when the animation crossed the boundary */
			if(isOutOfBoundRegistered == AX_TRUE)
			{
				AX_BOOL isAnimationInsideBoundary = AXUtil::isRectIntersecting(currentFrameProp->outputRect, animBound);
				if(IS_ANIMATION_OUT_OF_BOUND(isAnimationInsideBoundary, isAnimationInsideBoundOnPrevFrame) == AX_TRUE)/* out of bound case */
				{
					if (AXSys::pfAnimationStatusUpdate != NULL)
					{
                                                DBG((CVR_MJR, MOD_ANIM, "User Notification OOB Tag[0x%x]\n", tag));
						(AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_OUT_OF_BOUND, AX_FALSE);
					}
				}
				isAnimationInsideBoundOnPrevFrame = isAnimationInsideBoundary;						
			}
		}
        if(endFlag == AX_TRUE)
        {
            DBG((CVR_MJR, MOD_ANIM, "ApplyEffect Stop Userdata[%d]\n", tag));
            stop();

            endFlag = AX_FALSE;
        }
    }

    DBG((CVR_API, MOD_ANIM, "BA Render Exit\n"));

    return AX_OK;
}

void AXBasicAnimation::useColorAsSrc()
{
    isColorSrc = AX_TRUE;
}


AX_ERROR_CODE AXBasicAnimation::getAnimationCurrentBounds(AX_RECT *currentBounds)
{
    AX_ERROR_CODE errCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "BA GetCurrentBound Enter\n"));
    if((currentBounds != NULL) && (AX_ANIM_STATE_INVALID != objState) && (AX_ANIM_STATE_DESTROYED != objState))
    {
        AXFrameProperties *currentFrame = (AXFrameProperties *)NULL;
        currentFrame = this->getCurrentFrameProperties();
        currentBounds->x  = currentFrame->outputRect.x;
        currentBounds->y  = currentFrame->outputRect.y;
        currentBounds->width = currentFrame->outputRect.width;
        currentBounds->height  = currentFrame->outputRect.height;
        errCode = AX_OK;
    }
    DBG((CVR_API, MOD_ANIM, "BA GetCurrentBound Exit\n"));

    return errCode;
}

AXAnimationConfiguration AXBasicAnimation::getAnimationConfig()
{
    return currentConfig;
}

AXFrameProperties *AXBasicAnimation::getCurrentFrameProperties()
{
    return currentFrameProp;
}

AXFrameProperties *AXBasicAnimation::getPrevFrameProperties()
{
    return prevFrameProp;
}

/*****************************************************************************
 * Function Name : AXBasicAnimation::destroy()
 * Description   : Method to destroy the animations.  
 *                 It is same as the terminate() interface and the animator(player) instance will be removed. 
 * Parameters    : void 
 * Returns       : AX_ERROR - if the object is already destroyed or marked for destroy.  
 *                 AX_OK - Normal flow ie object will be destroyed.
 * Core Logic    : - Mark the animation as destroy from the application stack(AppTask)
 *                 - In the next Refresh Cycle, it will clear the rendered frame (Refresh Task)
 *                 - Notify the application callback (Refresh Task)
 *                 - Free the resources and mark the object as destroyed. (Refresh Task)
 *                 - Notify parent if available.(Refresh Task)
 *****************************************************************************/ 
AX_ERROR_CODE AXBasicAnimation::destroy()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "BA Destroy Enter\n"));

    if((objState != AX_ANIM_STATE_DESTROYED) && (markToDestroy != AX_TRUE))
    {
        objState = AX_ANIM_STATE_DESTROYED;
        axeffectcntrl.setState(ANIM_STATE_DESTROYED);
        DBG((CVR_MJR, MOD_ANIM, " Tag[%d]\n", tag));
        errorCode =AX_OK;
		/* Notify the callback method when the animation status changes */
		if (AXSys::pfAnimationStatusUpdate != NULL)
		{
			DBG((CVR_MJR, MOD_ANIM, "User Notification DESTROY Tag[0x%x]\n", tag));
			(AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_DESTROYED, AX_FALSE);
		}
    }

    DBG((CVR_API, MOD_ANIM, "BA Destroy Exit\n"));    
    return errorCode;
}

AX_BOOL AXBasicAnimation::isAnimatorInstanceAlreadyAssosiated()
{
    if(animator == NULL)
    {
        return AX_FALSE;
    }
    else
    {
        return AX_TRUE;
    }
}

void AXBasicAnimation::sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    /*Do nothing*/
}

void AXBasicAnimation::bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    /*Do nothing*/
}

void AXBasicAnimation::notifyParent(AXAbstractAnimation *animObj, AX_ANIM_STATE * state)
{
    return;
}

void AXBasicAnimation::setZIndex(AXAbstractAnimation *animObj, AX_INT32 zOrderIndex)
{
    /*Do Nothing*/
}

void AXBasicAnimation::setAnimatorInstance(AXAnimator *animatorObj)
{
    animator = animatorObj;
}

AX_UINT32 AXBasicAnimation::getDuration()
{
    return currentConfig.duration;
}

void AXBasicAnimation::setClipArea(AXRect *clipArea)
{
    AXRect parentClip;
    AX_BOOL isIntersecting = AX_FALSE;
    DBG((CVR_API, MOD_ANIM, "BA SetClipArea Enter\n"));

    AXSys::pfExclusiveLock();

    if(clipArea != NULL)
    {
        this->clipArea.x = clipArea->x;
        this->clipArea.y = clipArea->y;
        this->clipArea.width = clipArea->width;
        this->clipArea.height = clipArea->height;

        if(parentAnimObj != NULL)
        {
            parentClip = parentAnimObj->getFinalClip();
            AXUtil::getIntersection(parentClip, *clipArea, &modifiedClip, &isIntersecting);
        }
        else
        {
            modifiedClip.x = this->clipArea.x;
            modifiedClip.y = this->clipArea.y;
            modifiedClip.width = this->clipArea.width;
            modifiedClip.height = this->clipArea.height;
        }
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "BA SetClipArea Exit\n"));

}

void AXBasicAnimation::delegateClip()
{
    AX_BOOL isIntersecting = AX_FALSE;

    DBG((CVR_API, MOD_ANIM, "BA DelegateClip Enter\n"));

    AXSys::pfExclusiveLock();

    if(parentAnimObj!= NULL)
    {
        AXUtil::getIntersection(parentAnimObj->getFinalClip(), modifiedClip, &modifiedClip, &isIntersecting);

    }
    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "BA DelegateClip Exit\n"));
}

AX_ERROR_CODE AXBasicAnimation::displayIntialFrame()
{
    AX_ERROR_CODE returnCode = AX_INVALID_STATE;

    DBG((CVR_API, MOD_ANIM, "BA DisplayInitialFrame Enter\n"));

    if(AX_ANIM_STATE_CONFIGURED == objState)
    {
        AXSys::pfExclusiveLock();

        objState = AX_ANIM_STATE_ACTIVATED;

        returnCode = AX_OK;

        AXSys::pfExclusiveUnLock();
    }
    
    DBG((CVR_API, MOD_ANIM, "BA DisplayInitialFrame Exit\n"));

    return returnCode;
}

void AXBasicAnimation::setAnimEnd()
{
    this->endFlag = AX_TRUE;
}

AX_BOOL AXBasicAnimation::isColorSrcToUse()
{
    return isColorSrc;
}

AX_ERROR_CODE AXBasicAnimation::setAnimationBoundary(AXRect boundary)
{
    DBG((CVR_API, MOD_ANIM, "BA SetBoundary Enter\n"));
    
    animBound.x = boundary.x;
    animBound.y = boundary.y;
    animBound.width = boundary.width;
    animBound.height = boundary.height;

    isOutOfBoundRegistered = AX_TRUE;
    DBG((CVR_API, MOD_ANIM, "BA SetBoundary Exit\n"));

    return AX_OK;
}

AX_BOOL AXBasicAnimation::isActive()
{
    AX_BOOL activeStatus = AX_FALSE;

    AXSys::pfExclusiveLock();

    if((AX_ANIM_STATE_STARTED == objState)
            || (AX_ANIM_STATE_PAUSED == objState)
            || ((AX_ANIM_STATE_STOPPED == objState) && (userRetainFrame == AX_TRUE))
            || ((AX_ANIM_STATE_DESTROYED == objState) && (isAnimDeleted == AX_FALSE))
            || ((AX_ANIM_STATE_STOPPED == objState) && (userRetainFrame == AX_FALSE) && (isLastFrameCleared == AX_FALSE)))
    {
        activeStatus = AX_TRUE;
    }

    AXSys::pfExclusiveUnLock();

    return activeStatus;
}

AX_ERROR_CODE AXBasicAnimation::restart()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "BA User Restart Enter\n"));
    AXSys::pfExclusiveLock();

    errorCode = restart(parentAnimObj);

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "BA User Restart Exit\n"));

    return errorCode;
}

AXBasicAnimation::~AXBasicAnimation()
{
    DBG((CVR_API, MOD_ANIM, "BA Destructor Enter\n"));
    delete currentFrameProp;
    delete prevFrameProp;

    if(lastFrameCacheCanvas != NULL)
    {
        delete lastFrameCacheCanvas;
        lastFrameCacheCanvas = NULL;
    }
    DBG((CVR_API, MOD_ANIM, "BA Destructor Exit\n"));
}

AX_INT32 AXBasicAnimation::getUpdatedDuration()
{
    return duration;
}

AX_ERROR_CODE AXBasicAnimation::setLastFrameCache(AXImage* lastFrameCacheCanvas)
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;

    DBG((CVR_API, MOD_ANIM, "BA SetLastFrameCache Enter\n"));

    if(this->lastFrameCacheCanvas == NULL)
    {
        this->lastFrameCacheCanvas = new AXImage();
    }

    if((lastFrameCacheCanvas != NULL) && (this->lastFrameCacheCanvas != NULL))
    {
        *this->lastFrameCacheCanvas = *lastFrameCacheCanvas;
        errorCode = AX_OK;
    }

    DBG((CVR_API, MOD_ANIM, "BA SetLastFrameCache Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AXBasicAnimation::reverse()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "BA Reverse Enter\n"));
    
    AXSys::pfExclusiveLock();
    if ((objState == AX_ANIM_STATE_STARTED) || (objState == AX_ANIM_STATE_STOPPED))
    {
        DBG((CVR_MJR, MOD_ANIM,"BA Start Tag: %d Set Reverse\n", tag));
		isReverseStarted = AX_TRUE;
        axeffectcntrl.setState(ANIM_STATE_REVERSE);
        errorCode = AX_OK;
		objState = AX_ANIM_STATE_STARTED;
		/*scenario: Animator revese called after Animator has been stopped,
		if the retain flag is false then one more refresh has to come and clear the last frame 
		*/
		if(userRetainFrame == AX_FALSE)
		{
			isLastFrameCleared = AX_FALSE;
		}
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();
    
    DBG((CVR_API, MOD_ANIM, "BA Reverse Exit\n"));

    return errorCode;
}

void AXBasicAnimation::modifyUpdatedDuration(AX_INT32 duration)
{
    this->duration = duration;
}

AX_ERROR_CODE AXBasicAnimation::setTransitionAlpha(AX_UINT8 curAlpha)
{
    isTransitionStarted = AX_TRUE;
    //userRetainFrame = AX_TRUE;
    curTranAlpha = curAlpha;
    return AX_OK;
}


/*
 * Prerequestics: 
 * 1. Parent should be NULL
 * 2. Animator should not be associated
*/
AX_ERROR_CODE AXBasicAnimation::dispose()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "BA Dispose Enter\n"));

    if((parentAnimObj == NULL) && (animator == NULL))
    {
        if(currentConfig.listEffect != NULL)
        {
            currentConfig.listEffect->removeAll();
            delete currentConfig.listEffect;
            currentConfig.listEffect = NULL;
        }

        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification DESTROY Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_DESTROYED, AX_FALSE);
        }
   
        errorCode = AX_OK;
    }
    DBG((CVR_API, MOD_ANIM, "BA Dispose Exit\n"));
    return errorCode;
}


void AXBasicAnimation::notifyLoopCompletion()
{
    /*if reverse has been configured and restart has been called, it has to go to the user provided position*/
    if(isReverseStarted != AX_TRUE)
        currentConfig.listEffect->resetEffect();
}

void AXBasicAnimation::doClearFrame()
{
    AXSys *initInfo = animator->getClient()->axSys;
    AX_BOOL isClearReqd = initInfo->isClearAnimBufRequired();
    
    initInfo->getHostRender()->clearFrame(this, isClearReqd);
    reset();
}

AX_BOOL AXBasicAnimation::isEqual(AX_IMAGE_HANDLE dstPlnID, AX_IMAGE_HANDLE configedPlane)
{
    AX_BOOL renderStatus = AX_FALSE;

    DBG((CVR_FRQ, MOD_ANIM, "BA isEqual: Tag[%d] UserData planeToRender[%p] configPlane[%p]\n", this->tag, dstPlnID, configedPlane));
    
    if(dstPlnID == configedPlane)
    {
        renderStatus = AX_TRUE;
    }
    
    DBG((CVR_FRQ, MOD_ANIM, "isEqual: Tag[%d] renderStatus[%d]\n", this->tag, renderStatus));

    return renderStatus;
}

#ifdef AX_V3_DEBUG
void AXBasicAnimation::printCfg(AX_INT8 *callerFn, AXAnimationConfiguration cfg)
{
    DBG((CVR_MJR, MOD_ANIM, "BA callerFn[%s] obj[0x%X] Tag[%d] duration[%d] loopCount[%d] loopPlayMode[%d] Display[%d %d %d %d] Progression[%d] RetainFrame[%d] dstHandle[%p]\n",
                                callerFn, this, tag, cfg.duration, cfg.loopCount,
                                cfg.loopPlayMode, cfg.outputStartX, cfg.outputStartY,
                                cfg.outputStartWidth, cfg.outputStartHeight,
                                cfg.progressionType, cfg.retainFrame,
                                cfg.dstImage.getImageHandle()));
}
#endif /* AX_V3_DEBUG */

/*****************************************************************************
 * Function Name : AXBasicAnimation::terminate()
 * Description   : Method to terminate the animations.  
 *                 It is same as the destroy() interface except that animator(player) instance will not be removed. 
 * Parameters    : Not validated as it is taken care from the caller. 
 * Returns       : AX_ERROR - if the object is already destroyed or marked for destroy.  
 *                 AX_OK - Normal flow ie object will be destroyed.
 * Core Logic    : - Mark the animation as destroy from the application stack(AppTask)
 *                 - In the next Refresh Cycle, it will clear the rendered frame (Refresh Task)
 *                 - Notify the application callback (Refresh Task)
 *                 - Free the resources and mark the object as destroyed. (Refresh Task)
 *                 - Notify parent if available.(Refresh Task)
 *****************************************************************************/
AX_ERROR_CODE AXBasicAnimation::terminate(AXAbstractAnimation *pAnimObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_ANIM, " Enter\n"));
    DBG((CVR_MJR, MOD_ANIM, "Tag[%d] argObjTag[%d]\n", this->tag, pAnimObj->tag));
    
    errorCode = destroy();
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_ANIM, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_ANIM, " Exit errorCode[%d]\n", errorCode));
    return errorCode;
}


