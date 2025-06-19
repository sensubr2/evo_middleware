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
*  Description	       :  Class represents the delayed animation
*  File Name           :  AXDelayedAnimation.cpp
*  Author              :  Uvaraja Pandian
*
******************************************************************************/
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
#include "axdelayedanimation.hpp"
#include "axabstracteffect.hpp"
#include "axanimatorstate.hpp"
#include "axanimator.hpp"
#include "axutil.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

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
static AX_UINT32 dAnimTag = 0x2000; 

#define ASSIGN_AND_INCREMENT_DELAY_ANIM_COUNTER tag = dAnimTag; dAnimTag++;                                                            
#else
#define ASSIGN_AND_INCREMENT_DELAY_ANIM_COUNTER 
#endif /* AX_V3_DEBUG */


AXDelayedAnimation::AXDelayedAnimation()
{
    DBG((CVR_API, MOD_ANIM, "DA Constructor Enter\n"));
    objState = AX_ANIM_STATE_INVALID;
    animator = NULL;
    isAnimationStarted = AX_FALSE;
    parentAnimObj = NULL;
    animObj = NULL;
    isRestart = AX_FALSE;
    userInfo = NULL;
    ASSIGN_AND_INCREMENT_DELAY_ANIM_COUNTER;
    DBG((CVR_API, MOD_ANIM, "DA Constructor Exit\n"));

}

AX_ERROR_CODE AXDelayedAnimation::configure(AXAbstractAnimation* animationObj, AX_INT32 startDelay)
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;
    DBG((CVR_API, MOD_ANIM, "DA Configure Enter\n"));

    AXSys::pfExclusiveLock();

    if((animationObj->getState() == AX_ANIM_STATE_CONFIGURED) 
                && (animationObj->parentAnimObj == NULL) 
                &&(animationObj->animator == NULL))
    {
        animObj = animationObj;
        delayInMS = startDelay;
        animObj->parentAnimObj = this;
        animObj->setAnimatorInstance(animator);
        animObj->delegateClip();

        objState = AX_ANIM_STATE_CONFIGURED;
        isVisible = AX_TRUE;
        errorCode = AX_OK;

        DBG((CVR_MJR, MOD_ANIM, " Tag[%x] Anim_animator[0x%X] PObjTag[0x%x] State[0x%x] errorCode[%d]\n", 
                                        tag, animObj->animator, 
                                        animObj->parentAnimObj->tag, 
                                        animObj->getState(),
                                        errorCode));
        
    }
    else
    {
        DBG((CVR_ERR, MOD_ANIM, " Anim_animator[0x%X] PObj[0x%x] State[0x%x] errorCode[%d] Input param Error\n", 
                                        animationObj->animator, 
                                        animationObj->parentAnimObj, 
                                        animationObj->getState(),
                                        errorCode));
        errorCode = AX_BAD_PARAM;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA Configure Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::setStartDelay(AX_INT32 startDelay)
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;
    DBG((CVR_API, MOD_ANIM, "DA SetStartDelay Enter\n"));
    AXSys::pfExclusiveLock();

    delayInMS = startDelay;
    errorCode = AX_OK;
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA SetStartDelay Exit\n"));

    return errorCode;
}
AX_ERROR_CODE AXDelayedAnimation::start()
{
    AX_ERROR_CODE errorCode = AX_OK;

    DBG((CVR_API, MOD_ANIM, "DA User Start Enter\n"));
    AXSys::pfExclusiveLock();

    errorCode = start(parentAnimObj);
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA User Start Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::start(AXAbstractAnimation *parentAnimation)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "DA Internal Start Enter\n"));

    if ((objState == AX_ANIM_STATE_CONFIGURED) 
            || (objState == AX_ANIM_STATE_ACTIVATED)
            || (objState == AX_ANIM_STATE_STOPPED))
    {
        if(animObj != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, " Tag[%x] ConfigObj[0x%x] \n", tag, animObj->tag));
            objState = AX_ANIM_STATE_STARTED;
            startTimeInMS = AXSys::pfOSTime();
            isAnimationStarted = AX_FALSE;
            isRestart = AX_FALSE;
            /* Notify the callback method when the animation status changes */
            if (AXSys::pfAnimationStatusUpdate != NULL)
            {
                DBG((CVR_MJR, MOD_ANIM, "User Notification START Tag[0x%x]\n", tag));
                (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STARTED, AX_FALSE);
            }

            errorCode = AX_OK;
        } 
        else
        {
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
            errorCode = AX_ERROR;
        }        
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    DBG((CVR_API, MOD_ANIM, "DA Internal Start Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::restart(AXAbstractAnimation *parentAnimation)
{    
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "DA Internal Restart Enter\n"));

    if(animObj != NULL)    
    {
        AXSys::pfExclusiveLock();
        objState = AX_ANIM_STATE_STARTED;

        startTimeInMS = AXSys::pfOSTime();
        isAnimationStarted = AX_FALSE;
        isRestart = AX_TRUE;
        AXSys::pfExclusiveUnLock();
    }
    else
    {
        DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
        errorCode = AX_ERROR;
    }        
    
    DBG((CVR_API, MOD_ANIM, "DA Internal Restart Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::stop()
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "DA Stop Enter\n"));

    AXSys::pfExclusiveLock();

    if ((objState == AX_ANIM_STATE_STARTED) || (objState == AX_ANIM_STATE_PAUSED))
    {
        if(animObj != NULL)
        {
            objState = AX_ANIM_STATE_STOPPED;
            DBG((CVR_MJR, MOD_ANIM, "ConfigObj Tag[%x] ConfigTag[%x]\n", tag, animObj->tag));
            errorCode = animObj->stop();

            /* Notify the callback method when the animation status changes */
            if (AXSys::pfAnimationStatusUpdate != NULL)
            {
                DBG((CVR_MJR, MOD_ANIM, "User Notification STOP Tag[0x%x]\n", tag));
                (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STOPPED, AX_FALSE);
            }

            if(parentAnimObj != NULL)
            {
                parentAnimObj->notifyParent(this, &objState);
            }
        }
        else
        {
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
            errorCode = AX_ERROR;
        }
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "DA Stop Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::pause()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "DA Pause Enter\n"));
    
    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_STARTED)
    {
        if(animObj != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "ConfigObj Tag[%x] ConfigTag[%x]\n", tag, animObj->tag));
            objState = AX_ANIM_STATE_PAUSED;        
            errorCode = animObj->pause();
        }    
        else
        {
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
            errorCode = AX_ERROR;
        }
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    /* Notify the callback method when the animation status changes */
    if (AXSys::pfAnimationStatusUpdate != NULL)
    {
        DBG((CVR_MJR, MOD_ANIM, "User Notification PAUSE Tag[0x%x]\n", tag));
        (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_PAUSED, AX_FALSE);
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "DA Pause Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::resume()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "DA Resume Enter\n"));
    
    AXSys::pfExclusiveLock();
    if(objState == AX_ANIM_STATE_PAUSED)
    {
        if(animObj != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "ConfigObj Tag[%x] ConfigTag[%x]\n", tag, animObj->tag));
            errorCode = animObj->resume();
            objState = AX_ANIM_STATE_STARTED;
        }
        else
        {
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
            errorCode = AX_ERROR;
        }
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    /* Notify the callback method when the animation status changes */
    if (AXSys::pfAnimationStatusUpdate != NULL)
    {
        DBG((CVR_MJR, MOD_ANIM, "User Notification RESUME/START Tag[0x%x]\n", tag));
        (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STARTED, AX_FALSE);
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA Resume Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::show()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "DA Show Enter\n"));

    AXSys::pfExclusiveLock();
    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        if(animObj != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "ConfigObj Tag[%x] ConfigTag[%x]\n", tag, animObj->tag));
            errorCode = animObj->show();
            isVisible = AX_TRUE;
        }
        else
        {
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
            errorCode = AX_ERROR;
        }
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA Show Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::hide()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "DA Hide Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        if(animObj != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "ConfigObj Tag[%x] ConfigTag[%x]\n", tag, animObj->tag));
            errorCode = animObj->hide();
            isVisible = AX_FALSE;
        }
        else
        {
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
            errorCode = AX_ERROR;
        }
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA Hide Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::applyEffect()
{
    DBG((CVR_API, MOD_ANIM, "DA ApplyEffect Enter\n"));

    if(animObj != NULL)
    {
        if(((objState == AX_ANIM_STATE_STARTED) || (AX_ANIM_STATE_ACTIVATED == objState))&& (isAnimationStarted == AX_FALSE))
        {
            AX_INT32 currentOSTime = AXSys::pfOSTime(); 
            AX_INT32 timeToStart = (currentOSTime - startTimeInMS);
            
            if(timeToStart >= delayInMS)
            {
                if(objState != AX_ANIM_STATE_ACTIVATED)
                {
                    if(isRestart == AX_TRUE)
                    {   
                        animObj->restart(this);
                        isRestart = AX_FALSE;
                    }
                    else
                    {
                        animObj->start(this);
                    }
                }
                else
                {
                    animObj->applyEffect();
                }
                isAnimationStarted = AX_TRUE;
            }
        }
        else
        {
            if(((objState == AX_ANIM_STATE_PAUSED)
                        || (objState == AX_ANIM_STATE_STARTED)
                        || (objState == AX_ANIM_STATE_STOPPED)
                        || (objState == AX_ANIM_STATE_DESTROYED)
                        || (AX_ANIM_STATE_ACTIVATED == objState)) && (isAnimationStarted == AX_TRUE))
            {
                animObj->applyEffect();
            }
        }
    }
    else
    {
        DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
    }

    if(objState == AX_ANIM_STATE_DESTROYED)
    {
        animator->getClient()->setAnimDirty();
    }

    DBG((CVR_API, MOD_ANIM, "DA ApplyEffect Exit\n"));
    return AX_OK;
}

AX_ERROR_CODE AXDelayedAnimation::render(AX_IMAGE_HANDLE planeToRender)
{
    DBG((CVR_API, MOD_ANIM, "DA Render Enter\n"));
    if(animObj != NULL)
    {
        if(((objState == AX_ANIM_STATE_PAUSED)
                    || (objState == AX_ANIM_STATE_STARTED)
                    || (objState == AX_ANIM_STATE_STOPPED)
                    || (objState == AX_ANIM_STATE_DESTROYED)
                    || (AX_ANIM_STATE_ACTIVATED == objState)) && (isAnimationStarted == AX_TRUE))
        {
            animObj->render(planeToRender);
        }
    }
    else
    {
        DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
    }

    if(objState == AX_ANIM_STATE_DESTROYED)
    {
        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification DESTROY Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_DESTROYED, AX_FALSE);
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
    DBG((CVR_API, MOD_ANIM, "DA Render Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AXDelayedAnimation::destroy()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "DA Destroy Enter\n"));

    AXSys::pfExclusiveLock();
    objState = AX_ANIM_STATE_DESTROYED;
    
    if(animObj != NULL)
    {
        DBG((CVR_MJR, MOD_ANIM, "ConfigObj Tag[%x] ConfigTag[%x]\n", tag, animObj->tag));
        errorCode = animObj->destroy();
    }
    else
    {
        DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
        errorCode = AX_ERROR;
    }
  
    AXSys::pfExclusiveUnLock();
    
    DBG((CVR_API, MOD_ANIM, "DA Destroy Exit\n"));

    return errorCode;
}


AX_BOOL AXDelayedAnimation::isAnimatorInstanceAlreadyAssosiated()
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

void AXDelayedAnimation::sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    /*Do nothing*/
}

void AXDelayedAnimation::bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    /*Do nothing*/
}

void AXDelayedAnimation::notifyParent(AXAbstractAnimation *panimObj, AX_ANIM_STATE * state)
{
    DBG((CVR_API, MOD_ANIM, "DA NotifyParent Enter\n"));

    if(*state == AX_ANIM_STATE_STOPPED)
    {
        objState = AX_ANIM_STATE_STOPPED;

        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification STOP Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STOPPED, AX_FALSE);
        }

        if(parentAnimObj != NULL)
        {
            parentAnimObj->notifyParent(this, &objState);
        }
        isRestart = AX_FALSE;
    }
    else if (*state == AX_ANIM_STATE_DESTROYED)
    {
        DBG((CVR_MJR, MOD_ANIM, "Destroyed the object Tag[0x%x] from parent\n", panimObj->tag));
        delete panimObj;
        panimObj = NULL;
            
        DBG((CVR_MJR, MOD_ANIM, "ConfigObj is SET TO NULL Tag[%x]\n", tag));
        this->animObj = NULL;
    }
    DBG((CVR_API, MOD_ANIM, "DA NotifyParent Exit\n"));

}

void AXDelayedAnimation::setZIndex(AXAbstractAnimation *animObj, AX_INT32 zOrderIndex)
{
    /*Do Nothing*/
}

void AXDelayedAnimation::setAnimatorInstance(AXAnimator *animatorObj)
{
    animator = animatorObj;
    if(animObj != NULL)
    {
        animObj->setAnimatorInstance(animatorObj);
    }
}

AX_UINT32 AXDelayedAnimation::getDuration()
{
    return delayInMS + animObj->getDuration();
}

void AXDelayedAnimation::setClipArea(AXRect *clipArea)
{
    AXRect parentClip;
    AX_BOOL isIntersecting = AX_FALSE;
    DBG((CVR_API, MOD_ANIM, "DA SetClipArea Enter\n"));

    AXSys::pfExclusiveLock();

    this->clipArea = *clipArea;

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

    if(animObj != NULL)
    {
        animObj->delegateClip();
    }
    
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA SetClipArea Exit\n"));
}

void AXDelayedAnimation::delegateClip()
{
    AX_BOOL isIntersecting = AX_FALSE;

    DBG((CVR_API, MOD_ANIM, "DA DelegateClip Enter\n"));

    AXUtil::getIntersection(parentAnimObj->getFinalClip(), modifiedClip, &modifiedClip, &isIntersecting);

    animObj->delegateClip();
    DBG((CVR_API, MOD_ANIM, "DA DelegateClip Exit\n"));    
}


AX_ERROR_CODE AXDelayedAnimation::displayIntialFrame()
{
    AX_ERROR_CODE returnCode = AX_INVALID_STATE;

    DBG((CVR_API, MOD_ANIM, "DA DisplayInitialFrame Enter\n"));

    AXSys::pfExclusiveLock();

    if(delayInMS == 0)
    {
        if(animObj != NULL)
        {
            returnCode = animObj->displayIntialFrame();
            objState = AX_ANIM_STATE_ACTIVATED;
        }
        else
        {
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
            returnCode = AX_ERROR;
        }        
    }
    else
    {
        DBG((CVR_WRN, MOD_ANIM, "animObj DelayInMS[%d] Tag[0x%x]\n", delayInMS, tag));
        returnCode = AX_INVALID_STATE;
    }        
    
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA DisplayInitialFrame Exit\n"));

    return returnCode;
}

AX_BOOL AXDelayedAnimation::isActive()
{
    AX_BOOL activeStatus = AX_FALSE;

    AXSys::pfExclusiveLock();
    if(animObj != NULL)
        activeStatus = animObj->isActive();
        
    AXSys::pfExclusiveUnLock();

    return activeStatus;
}

AX_ERROR_CODE AXDelayedAnimation::restart()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "DA User Restart Enter\n"));
    AXSys::pfExclusiveLock();

    errorCode = restart(parentAnimObj);

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA User Restart Exit\n"));

    return errorCode;
}

AXDelayedAnimation::~AXDelayedAnimation()
{
    DBG((CVR_API, MOD_ANIM, "DA Destructor Enter\n"));
    DBG((CVR_API, MOD_ANIM, "DA Destructor Exit\n"));
}

AX_ERROR_CODE AXDelayedAnimation::reverse()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "DA Reverse Enter\n"));

    AXSys::pfExclusiveLock();

    if((objState == AX_ANIM_STATE_STARTED) && (animObj != NULL))
    {
        errorCode = animObj->reverse();
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA Reverse Exit\n"));

    return errorCode;
}


AX_ERROR_CODE AXDelayedAnimation::setTransitionAlpha(AX_UINT8 curAlpha)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    AXSys::pfExclusiveLock();
    if(animObj != NULL)
        errorCode = animObj->setTransitionAlpha(curAlpha);

    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXDelayedAnimation::dispose()
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;
    DBG((CVR_API, MOD_ANIM, "DA Dispose Enter\n"));

    AXSys::pfExclusiveLock();        
    if((parentAnimObj == NULL) && (animator == NULL))
    {
        errorCode = AX_OK;

        if(animObj != NULL)
        {
            animObj->parentAnimObj = NULL;
            errorCode = animObj->dispose();
        }

        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification DESTROY Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_DESTROYED, AX_FALSE);
        }                
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "DA Dispose Exit\n"));
    
    return errorCode;
}

void AXDelayedAnimation::doClearFrame()
{
    if(animObj != NULL)
    {
        animObj->doClearFrame();
    }

    reset();
}

AX_ERROR_CODE AXDelayedAnimation::terminate(AXAbstractAnimation *pAnimObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_ANIM, " Enter\n"));

    DBG((CVR_MJR, MOD_ANIM, "Tag[%X] ConfigTag[%d] argObjTag[%x]\n", this->tag, animObj->tag, pAnimObj->tag));

    if(animObj != NULL)
        errorCode = animObj->destroy();
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_ANIM, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_ANIM, " Exit errorCode[%d]\n", errorCode));
    return errorCode;
}

