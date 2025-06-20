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
*  File Name           :  AXLoopAnimation.cpp
*  Author              :  Uvaraja Pandian
*
******************************************************************************/
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axinterpolator.hpp"
#include "axrect.hpp"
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
#include "axloopanimation.hpp"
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
static AX_UINT32 lAnimTag = 0x1000; 

#define ASSIGN_AND_INCREMENT_LOOP_ANIM_COUNTER tag = lAnimTag; lAnimTag++;
#else
#define ASSIGN_AND_INCREMENT_LOOP_ANIM_COUNTER 
#endif /* AX_V3_DEBUG */

AXLoopAnimation::AXLoopAnimation()
{
    DBG((CVR_API, MOD_ANIM, "LA Constructor Enter\n"));
    objState = AX_ANIM_STATE_INVALID;
    animator = NULL;
    userInfo = NULL;
    currentLoopCnt = 0;
    animObj = NULL;
    ASSIGN_AND_INCREMENT_LOOP_ANIM_COUNTER;
    DBG((CVR_API, MOD_ANIM, "LA Constructor Exit\n"));    
}

AX_ERROR_CODE AXLoopAnimation::configure(AXAbstractAnimation* animationObj, AX_INT32 loopCount)
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;
    DBG((CVR_API, MOD_ANIM, "LA Configure Enter\n"));

    AXSys::pfExclusiveLock();

    if((animationObj->getState() == AX_ANIM_STATE_CONFIGURED) && (animationObj->parentAnimObj == NULL) &&(animationObj->animator == NULL))
    {
        animObj = animationObj;
        this->loopCnt = loopCount;
        animObj->parentAnimObj = this;
        animObj->setAnimatorInstance(animator); 
        animObj->delegateClip();
        objState = AX_ANIM_STATE_CONFIGURED;
        errorCode = AX_OK;

        DBG((CVR_MJR, MOD_ANIM, " Tag[%x] Anim_animator[0x%X] PObjTag[0x%x] State[0x%x] LoopCnt[%d] errorCode[%d]\n", 
                                        tag, animObj->animator, 
                                        animObj->parentAnimObj->tag, 
                                        animObj->getState(),
                                        loopCount,
                                        errorCode));
        isVisible = AX_TRUE;
    }
    else
    {
        errorCode = AX_BAD_PARAM;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "LA Configure Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXLoopAnimation::start()
{
    AX_ERROR_CODE errorCode = AX_OK;
    DBG((CVR_API, MOD_ANIM, "LA User Start Enter\n"));

    AXSys::pfExclusiveLock();

    DBG((CVR_MJR, MOD_ANIM, " Tag[%x] LoopCnt[%d] errorCode[%d]\n", tag, this->loopCnt, errorCode));

    currentLoopCnt = 0;
    errorCode = start(NULL);
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "LA User Start Exit\n"));

    return errorCode;
}

void AXLoopAnimation::doStart()
{
    if(animObj != NULL)
    {
        objState = AX_ANIM_STATE_STARTED;
        animObj->start(this);    
    }
}

AX_ERROR_CODE AXLoopAnimation::start(AXAbstractAnimation *parentAnimation)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "LA Internal Start Enter\n"));

    if ((objState == AX_ANIM_STATE_CONFIGURED)
            || (objState == AX_ANIM_STATE_ACTIVATED)
            || (objState == AX_ANIM_STATE_STOPPED)) 
    {
        if(animObj != NULL)
        {
            currentLoopCnt = 0;
            
            doStart();
            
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
            errorCode = AX_ERROR;
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
        }        
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    DBG((CVR_API, MOD_ANIM, "LA Internal Start Exit\n"));

    return errorCode;
}


AX_ERROR_CODE AXLoopAnimation::restart(AXAbstractAnimation *parentAnimation)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "LA Internal Restart Enter\n"));

    if(animObj != NULL)
    {
        AXSys::pfExclusiveLock();
        objState = AX_ANIM_STATE_STARTED;
        currentLoopCnt = 0;
        parentAnimObj = parentAnimation;
        errorCode  = animObj->restart(parentAnimation);
        
        AXSys::pfExclusiveUnLock();
    }
    DBG((CVR_API, MOD_ANIM, "LA Internal Restart Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXLoopAnimation::stop()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "LA Stop Enter\n"));

    AXSys::pfExclusiveLock();

    if ((objState == AX_ANIM_STATE_STARTED) || (objState == AX_ANIM_STATE_PAUSED)) 
    {
        if(animObj != NULL)
        {
            objState = AX_ANIM_STATE_STOPPED;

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
            errorCode = AX_ERROR;
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
        }        
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "LA Stop Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXLoopAnimation::pause()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "LA Pause Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_STARTED)
    {
        if(animObj != NULL)
        {
            objState = AX_ANIM_STATE_PAUSED;
            errorCode = animObj->pause();
        }
        else
        {
            errorCode = AX_ERROR;
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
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
    DBG((CVR_API, MOD_ANIM, "LA Pause Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXLoopAnimation::resume()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_ANIM, "LA Resume Enter\n"));
    AXSys::pfExclusiveLock();
    if(objState == AX_ANIM_STATE_PAUSED)
    {
        if(animObj != NULL)
        {
            objState = AX_ANIM_STATE_STARTED;
            errorCode = animObj->resume();
        }    
        else
        {
            errorCode = AX_ERROR;
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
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
    DBG((CVR_API, MOD_ANIM, "LA Resume Exit\n"));

    
    return errorCode;
}

AX_ERROR_CODE AXLoopAnimation::show()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_ANIM, "LA Show Enter\n"));
    AXSys::pfExclusiveLock();
    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        if(animObj != NULL)
        {
            isVisible = AX_TRUE;
            errorCode = animObj->show();
        }
        else
        {
            errorCode = AX_ERROR;
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
        }
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "LA Show Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AXLoopAnimation::hide()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_ANIM, "LA Hide Enter\n"));
    AXSys::pfExclusiveLock();

    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        if(animObj != NULL)
        {
            isVisible = AX_FALSE;
            errorCode = animObj->hide();
        }
        else
        {
            errorCode = AX_ERROR;
            DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
        }
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "LA Hide Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AXLoopAnimation::applyEffect()
{
    DBG((CVR_API, MOD_ANIM, "LA ApplyEffect Enter\n"));
    if((((objState == AX_ANIM_STATE_PAUSED)
                || (objState == AX_ANIM_STATE_STARTED)
                || (objState == AX_ANIM_STATE_STOPPED)
                || (objState == AX_ANIM_STATE_DESTROYED))
                || (AX_ANIM_STATE_ACTIVATED == objState)) && (animObj != NULL))
    {
        animObj->applyEffect();
    }

    if(objState == AX_ANIM_STATE_DESTROYED)
    {
        animator->getClient()->setAnimDirty();
    }

    DBG((CVR_API, MOD_ANIM, "LA ApplyEffect Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AXLoopAnimation::render(AX_IMAGE_HANDLE planeToRender)
{
    DBG((CVR_API, MOD_ANIM, "LA Render Enter\n"));
    
    if(((objState == AX_ANIM_STATE_PAUSED)
                || (objState == AX_ANIM_STATE_STARTED)
                || (objState == AX_ANIM_STATE_STOPPED)
                || (objState == AX_ANIM_STATE_DESTROYED)
                || (AX_ANIM_STATE_ACTIVATED == objState)) && (animObj != NULL))
    {
        animObj->render(planeToRender);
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
    DBG((CVR_API, MOD_ANIM, "LA Render Exit\n"));
    
    return AX_OK;
}

AX_ERROR_CODE AXLoopAnimation::destroy()
{
    objState = AX_ANIM_STATE_DESTROYED;
    DBG((CVR_API, MOD_ANIM, "LA Destroy Enter\n"));

    AXSys::pfExclusiveLock();
    if(animObj != NULL)
    {
        animObj->destroy();
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "LA Destroy Exit\n"));

    return AX_OK;
}


AX_BOOL AXLoopAnimation::isAnimatorInstanceAlreadyAssosiated()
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

void AXLoopAnimation::sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    /*Do nothing*/
}

void AXLoopAnimation::bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    /*Do nothing*/
}

void AXLoopAnimation::notifyParent(AXAbstractAnimation *panimObj, AX_ANIM_STATE * state)
{
    DBG((CVR_API, MOD_ANIM, "LA NotifyParent Enter\n"));
    
    if(*state == AX_ANIM_STATE_STOPPED)
    {
    if( objState != AX_ANIM_STATE_STOPPED)
    {
        currentLoopCnt++;
    
        if((currentLoopCnt < this->loopCnt) || (this->loopCnt == 0))
        {
                DBG((CVR_MJR, MOD_ANIM, " Tag[%x] CurCnt[%d] LoopCnt[%d]\n", tag, currentLoopCnt, this->loopCnt));
            doStart();            
        }
        else
        {
                DBG((CVR_MJR, MOD_ANIM, " Tag[%x] NotifyApp Abt ObjStop\n", tag));
                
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
            }
        }
        else
        {
            DBG((CVR_MJR, MOD_ANIM, " Tag[%x] Obj is Already Stopped\n", tag));
        }
    }
    else if (*state == AX_ANIM_STATE_DESTROYED)
    {
        DBG((CVR_MJR, MOD_ANIM, "Destroyed the object Tag[0x%x] from parent\n", panimObj->tag));
        delete panimObj;
        panimObj = NULL;
    
        DBG((CVR_MJR, MOD_ANIM, " Tag[%x] RcvdState[0x%X] SET CONFIG TO NULL\n", tag, *state));
        this->animObj = NULL;
    }
    else 
    {
        DBG((CVR_MJR, MOD_ANIM, " Tag[%x] RcvdState[0x%X]\n", tag, *state));
    }
    DBG((CVR_API, MOD_ANIM, "LA NotifyParent Exit\n"));

}

void AXLoopAnimation::setZIndex(AXAbstractAnimation *animObj, AX_INT32 zOrderIndex)
{
    /*Do Nothing*/
}

void AXLoopAnimation::setAnimatorInstance(AXAnimator *animatorObj)
{
    animator = animatorObj;
    
    if(animObj != NULL)
    {
        animObj->setAnimatorInstance(animatorObj);    
    }
}

AX_UINT32 AXLoopAnimation::getDuration()
{
    AX_UINT32 retDuration = 0;
    
    if((loopCnt != 0) && (animObj != NULL))
    {
        retDuration = loopCnt * animObj->getDuration();
    }
    else
    {
        retDuration = 0xFFFFFFFF;
    }
    return retDuration;
}

void AXLoopAnimation::setClipArea(AXRect *clipArea)
{
    AXRect parentClip;
    AX_BOOL isIntersecting = AX_FALSE;
    DBG((CVR_API, MOD_ANIM, "LA SetClipArea Enter\n"));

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
    DBG((CVR_API, MOD_ANIM, "LA SetClipArea Exit\n"));    
}

void AXLoopAnimation::delegateClip()
{
    AX_BOOL isIntersecting = AX_FALSE;
    
    DBG((CVR_API, MOD_ANIM, "LA DelegateClip Enter\n"));

    AXUtil::getIntersection(parentAnimObj->getFinalClip(), modifiedClip, &modifiedClip, &isIntersecting);

    animObj->delegateClip();
    DBG((CVR_API, MOD_ANIM, "LA DelegateClip Exit\n"));    
}


AX_ERROR_CODE AXLoopAnimation::displayIntialFrame()
{
    AX_ERROR_CODE returnCode = AX_INVALID_STATE;

    DBG((CVR_API, MOD_ANIM, "LA DisplayInitialFrame Enter\n"));
    AXSys::pfExclusiveLock();
    
    if(animObj != NULL)
    {
        objState = AX_ANIM_STATE_ACTIVATED;
        returnCode = animObj->displayIntialFrame();
    }
    else
    {
        returnCode = AX_ERROR;
        DBG((CVR_WRN, MOD_ANIM, "animObj Not config Tag[0x%x]\n", tag));
    }        
    
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "LA DisplayInitialFrame Exit\n"));

    return returnCode;
}

AX_BOOL AXLoopAnimation::isActive()
{
    AX_BOOL activeStatus = AX_FALSE;

    AXSys::pfExclusiveLock();
    if(animObj != NULL)
        activeStatus = animObj->isActive();
    AXSys::pfExclusiveUnLock();

    return activeStatus;
}

AX_ERROR_CODE AXLoopAnimation::restart()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "LA User Restart Enter\n"));

    AXSys::pfExclusiveLock();

    parentAnimObj = NULL;
    errorCode = restart(parentAnimObj);

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "LA User Restart Exit\n"));

    return errorCode;
}

AXLoopAnimation::~AXLoopAnimation()
{
    DBG((CVR_API, MOD_ANIM, "LA Destructor Enter\n"));
    DBG((CVR_API, MOD_ANIM, "LA Destructor Exit\n"));
}

AX_ERROR_CODE AXLoopAnimation::setTransitionAlpha(AX_UINT8 curAlpha)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    AXSys::pfExclusiveLock();
    if(animObj != NULL)
        errorCode = animObj->setTransitionAlpha(curAlpha);

    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXLoopAnimation::dispose()
{
    AX_ERROR_CODE errorCode = AX_OK;
    DBG((CVR_API, MOD_ANIM, "LA Dispose Enter\n"));
    AXSys::pfExclusiveLock();
    if((parentAnimObj == NULL) && (animator == NULL))
    {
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
    DBG((CVR_API, MOD_ANIM, "LA Dispose Exit\n"));

    return errorCode;
}

void AXLoopAnimation::doClearFrame()
{
    if(animObj != NULL)
    {        
        animObj->doClearFrame();
    }
    reset();
}

AX_ERROR_CODE AXLoopAnimation::terminate(AXAbstractAnimation *pAnimObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_ANIM, " Enter\n"));

    DBG((CVR_MJR, MOD_ANIM, "Tag[%X] ConfigTag[%x] argObjTag[%x]\n", this->tag, animObj->tag, pAnimObj->tag));        

    errorCode = animObj->destroy();
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_ANIM, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_ANIM, " Exit errorCode[%d]\n", errorCode));
    return errorCode;
}


