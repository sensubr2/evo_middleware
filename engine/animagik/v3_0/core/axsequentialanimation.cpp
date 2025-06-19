/*****************************************************************************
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
 *  Description         :  Class represents the implementation for sequential animation
 *  File Name           :  axsequentialanimation.cpp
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
#include "axsequentialanimation.hpp"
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
static AX_UINT32 seqAnimTag = 0x8000; 

#define ASSIGN_AND_INCREMENT_SEQUENTIAL_ANIM_COUNTER tag = seqAnimTag; seqAnimTag++;
#else
#define ASSIGN_AND_INCREMENT_SEQUENTIAL_ANIM_COUNTER  
#endif /* AX_V3_DEBUG */

AXSequentialAnimation::AXSequentialAnimation()
{
    DBG((CVR_API, MOD_ANIM, "SA Constructor Enter\n"));
    animator = NULL;
    objState = AX_ANIM_STATE_INVALID;
    notifyAnimObj = NULL;
    maxDuration = 0;
    isVisible = AX_TRUE;
    parentAnimObj = NULL;
    isRestart = AX_FALSE;
    userInfo = NULL;
    direction = AX_FORWARD;
    ASSIGN_AND_INCREMENT_SEQUENTIAL_ANIM_COUNTER;
    DBG((CVR_API, MOD_ANIM, "SA Constructor Exit\n"));
}

AX_ERROR_CODE AXSequentialAnimation::add(AXAbstractAnimation *animObj, AX_INT32 zOrderIndex)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation * animIterObject = NULL, *animBackIterObj = NULL, *animFrontIterObj = NULL;

    DBG((CVR_API, MOD_ANIM, "SA AddzIndex Enter\n"));

    if((animObj->parentAnimObj != NULL) 
                || (animObj->animator != NULL))
    {
        DBG((CVR_ERR, MOD_ANIM, "SA AddzIndex Invalid Obj for Add Parent[0x%x] Animator[0x%x]\n", animObj->parentAnimObj, animObj->animator));

        DBG((CVR_API, MOD_ANIM, "SA AddzIndex Exit\n"));

        return AX_BAD_PARAM;
    }
    

    if(animObj->getState() == AX_ANIM_STATE_CONFIGURED) 
    {    
        animObj->parentAnimObj = this;
        animObj->setAnimatorInstance(animator);
        animObj->delegateClip();

        newConfigList.push_back(animObj);

        listSize = newConfigZIndexList.getSize();

        if(listSize != 0)
        {
            animFrontIterObj = newConfigZIndexList.front();
            animBackIterObj = newConfigZIndexList.back();

            if(animFrontIterObj->getZIndex() > zOrderIndex)
            {
                newConfigZIndexList.push_front(animObj);
            }
            else if(animBackIterObj->getZIndex() <= zOrderIndex)
            {
                newConfigZIndexList.push_back(animObj);
            }
            else
            {
                while(count < listSize)
                {
                    animIterObject = newConfigZIndexList.getData(count);

                    if(animIterObject->getZIndex() <= zOrderIndex)
                    {
                        count++;
                        continue;
                    }
                    break;
                }
                newConfigZIndexList.add(count, animObj);
            }
        }
        else
        {
            newConfigZIndexList.add(animObj);
        }

        listSize = animList.getSize();
        count = 0;

        if((objState == AX_ANIM_STATE_CONFIGURED) || (objState == AX_ANIM_STATE_INVALID))
        {
            animList.push_back(animObj);

            if(listSize != 0)
            {
                animFrontIterObj = animZIndex.front();
                animBackIterObj = animZIndex.back();

                if(animFrontIterObj->getZIndex() > zOrderIndex)
                {
                    animZIndex.push_front(animObj);
                }
                else if(animBackIterObj->getZIndex() <= zOrderIndex)
                {
                    animZIndex.push_back(animObj);
                }
                else
                {
                    while(count < listSize)
                    {
                        animIterObject = animZIndex.getData(count);

                        if(animIterObject->getZIndex() <= zOrderIndex)
                        {
                            count++;
                            continue;
                        }
                        break;
                    }
                    animZIndex.add(count, animObj);
                }
            }
            else
            {
                animZIndex.add(animObj);
            }
        }
        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    
    /*Object state should not be modified after inital configuration */    
    if(objState == AX_ANIM_STATE_INVALID)
    {
        objState = AX_ANIM_STATE_CONFIGURED;
    }

    DBG((CVR_API, MOD_ANIM, "SA AddzIndex Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXSequentialAnimation::add(AXAbstractAnimation *animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "SA Add Enter\n"));

    AXSys::pfExclusiveLock();
    errorCode = add(animObj, animObj->getZIndex());
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Add Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXSequentialAnimation::remove(AXAbstractAnimation *animObj)
{
    DBG((CVR_API, MOD_ANIM, "SA Remove Enter\n"));

    if(animObj->parentAnimObj != this)
    {
        DBG((CVR_ERR, MOD_ANIM, "SA Remove Invalid Param for Remove Obj[0x%x]\n", animObj));
        
        DBG((CVR_API, MOD_ANIM, "SA Remove Exit\n"));
        
        return AX_BAD_PARAM;
    }

    AXSys::pfExclusiveLock();

    if(AX_ANIM_STATE_DESTROYED != objState)
    {
        newConfigList.remove(animObj);
        newConfigZIndexList.remove(animObj);

        if(objState == AX_ANIM_STATE_CONFIGURED)
        {
            animList.remove(animObj);
            animZIndex.remove(animObj);
            animObj->reset();
        }        
        else if((animObj->parentAnimObj != NULL) && (animObj->animator != NULL))
        {
            animObj->markToRemove = AX_TRUE;
        }
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Remove Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AXSequentialAnimation::start(AXAbstractAnimation *parentAnimation)
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_ANIM, "SA Internal Start Enter\n"));

    AXSys::pfExclusiveLock();

    listSize = animList.getSize();

    if(listSize == 0)
    {
        AXSys::pfExclusiveUnLock();
        DBG((CVR_API, MOD_ANIM, "SA Internal Start Exit\n"));
        return AX_BAD_PARAM;
    }

    if ((objState == AX_ANIM_STATE_CONFIGURED)
            || (objState == AX_ANIM_STATE_ACTIVATED)
            || (objState == AX_ANIM_STATE_STOPPED))
    {
        direction = AX_FORWARD;

        currentIndex = 0;

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->objState = AX_ANIM_STATE_CONFIGURED;            
            count++;
        }

        animIterObj = animList.getData(currentIndex);
        runningAnimation = animIterObj;

        animIterObj->start(this);
        isRestart = AX_FALSE;
        notifyAnimObj = getParentNotificationObject();

        objState = AX_ANIM_STATE_STARTED;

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
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Internal Start Exit\n"));

    return errorCode;
}


AX_ERROR_CODE AXSequentialAnimation::start()
{
    DBG((CVR_API, MOD_ANIM, "SA User Start Enter\n"));

    AXSys::pfExclusiveLock();
    
    if ((objState == AX_ANIM_STATE_CONFIGURED)
            || (objState == AX_ANIM_STATE_ACTIVATED)
            || (objState == AX_ANIM_STATE_STOPPED))
    {
        start(NULL);
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA User Start Exit\n"));
    return AX_OK;
}

AX_ERROR_CODE AXSequentialAnimation::pause()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_ANIM, "SA Pause Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_STARTED)
    {
        AXAbstractAnimation *object = NULL;
        objState = AX_ANIM_STATE_PAUSED;

        object = animationAt(currentIndex);

        object->pause();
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
        DBG((CVR_ERR, MOD_ANIM, "SA Pause RetStatus[Invalid State] CurState[0x%x]\n", objState));
        errorCode = AX_INVALID_STATE;
    }

    DBG((CVR_FRQ, MOD_ANIM, "SA Pause RetStatus[%d]\n", errorCode));

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Pause Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXSequentialAnimation::resume()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "SA Resume Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_PAUSED)
    {
        AXAbstractAnimation *object = NULL;
        objState = AX_ANIM_STATE_STARTED;

        object = animationAt(currentIndex);

        object->resume();

        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification RESUME/START Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STARTED, AX_FALSE);
        }

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Resume Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXSequentialAnimation::render(AX_IMAGE_HANDLE planeToRender)
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;

    DBG((CVR_API, MOD_ANIM, "SA Render Enter\n"));

    listSize = animZIndex.getSize();

    if((objState == AX_ANIM_STATE_PAUSED)
                || (objState == AX_ANIM_STATE_STARTED)
                || (objState == AX_ANIM_STATE_STOPPED)
                || (objState == AX_ANIM_STATE_DESTROYED)
                || (objState == AX_ANIM_STATE_ACTIVATED))
    {
        while(count < listSize)
        {
            animIterObj = animZIndex.getData(count);
            animIterObj->render(planeToRender);
            count++;
        }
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
    DBG((CVR_API, MOD_ANIM, "SA Render Exit\n"));
    return AX_OK;
}


AX_ERROR_CODE AXSequentialAnimation::applyEffect()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;

    DBG((CVR_API, MOD_ANIM, "SA ApplyEffect Enter\n"));
    doTerminate();
    doClearFrame();
        
    listSize = animList.getSize();

    /*Can be optimized here by using the objState*/
    if((objState == AX_ANIM_STATE_PAUSED)
                || (objState == AX_ANIM_STATE_STARTED)
                || (objState == AX_ANIM_STATE_STOPPED)
                || (objState == AX_ANIM_STATE_DESTROYED)
                || (objState == AX_ANIM_STATE_ACTIVATED))
    {

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->applyEffect();
            count++;
        }

        /*
         * This will trigger to destroy the animation on next rendering
         */
        if(objState == AX_ANIM_STATE_DESTROYED)
        {
            animator->getClient()->setAnimDirty();
        }
    }
    DBG((CVR_API, MOD_ANIM, "SA ApplyEffect Exit\n"));
    return AX_OK;
}

AX_ERROR_CODE AXSequentialAnimation::show()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    DBG((CVR_API, MOD_ANIM, "SA Show Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        isVisible = AX_TRUE;
        listSize = animList.getSize();

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "SA Show Exit\n"));
            return AX_BAD_PARAM;
        }

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->show();
            count++;
        }

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Show Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXSequentialAnimation::hide()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    DBG((CVR_API, MOD_ANIM, "SA Hide Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        isVisible = AX_FALSE;

        listSize = animList.getSize();

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "SA Hide Exit\n"));
            return AX_BAD_PARAM;
        }

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->hide();
            count++;
        }

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Hide Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXSequentialAnimation::restart()
{
    DBG((CVR_API, MOD_ANIM, "SA User Restart Enter\n"));

    AXSys::pfExclusiveLock();
    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        restart(NULL);
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA User Restart Exit\n"));
    return AX_OK;
}

void AXSequentialAnimation::doClearFrame()
{
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    listSize = removeList.getSize();

    while(count < listSize)
    {
        animIterObj = removeList.getData(count);
        animIterObj->doClearFrame();
        animIterObj->markToRemove = AX_FALSE;
        animIterObj->reset();

        count++;
    }
    
    removeList.clear();
}

AX_ERROR_CODE AXSequentialAnimation::restart(AXAbstractAnimation *parentAnimation)
{
    AX_ERROR_CODE errorCode = AX_INVALID_STATE;
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    DBG((CVR_API, MOD_ANIM, "SA Internal Restart Enter\n"));

    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        objState = AX_ANIM_STATE_STARTED;

        direction = AX_FORWARD;

        listSize = animList.getSize();
        
        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            if(animIterObj->markToRemove == AX_TRUE)
            {
                removeList.push_back(animIterObj);
            }
            
            count++;
        }
            
        /*Empty the current list*/
        animList.clear();
        animZIndex.clear();
        
        listSize = newConfigList.getSize();
        count = 0;
        /*Update the current list with user configured list*/
        if(listSize != 0)
        {
            while(count < listSize)
            {
                animList.push_back(newConfigList.getData(count));
                animZIndex.push_back(newConfigZIndexList.getData(count));
                count++;
            }
        }

        listSize = animList.getSize();
        count = 0;

        /*Reset the anim state so that anim objects will be cleared from the screen*/
        isRestart = AX_TRUE;
        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->objState = AX_ANIM_STATE_CONFIGURED;            
            count++;
        }
        
        /*Restart the animations*/
        if(listSize != 0)
        {
            currentIndex = 0;
            count = 0;
            animIterObj = animList.getData(count);
            animIterObj->restart(this);
            runningAnimation = animIterObj;

            maxDuration = calculateMaxDuration();
            notifyAnimObj = getParentNotificationObject();

            errorCode = AX_OK;
         }
    }
    DBG((CVR_API, MOD_ANIM, "SA Internal Restart Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXSequentialAnimation::stop()
{
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AX_ERROR_CODE errorCode = AX_INVALID_STATE;
    
    DBG((CVR_API, MOD_ANIM, "SA Stop Enter\n"));

    AXSys::pfExclusiveLock();

    if ((objState == AX_ANIM_STATE_STARTED) || (objState == AX_ANIM_STATE_PAUSED))
    {
        listSize = animList.getSize();
        objState = AX_ANIM_STATE_STOPPED;

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "SA Stop Exit\n"));
            return AX_ERROR;
        }

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->stop();
            count++;
        }

        if(parentAnimObj != NULL)
        {
            parentAnimObj->notifyParent(this, &objState);
        }

        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification STOP Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STOPPED, AX_FALSE);
        }
        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
        DBG((CVR_ERR, MOD_ANIM, "SA Stop RetStatus[Invalid State] CurState[0x%x]\n", objState));
    }

    DBG((CVR_FRQ, MOD_ANIM, "SA Stop RetStatus[%d]\n", errorCode));

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Stop Exit\n"));
    return errorCode;
}

void AXSequentialAnimation::notifyParent(AXAbstractAnimation *pAnimObj, AX_ANIM_STATE * state)
{
    DBG((CVR_API, MOD_ANIM, "SA Notify Parent Enter\n"));

    DBG((CVR_FRQ, MOD_ANIM, "Notification Rcvd Tag[%d] ObjState[%d] RcvdState[%d] RcvdAnimTag[%d]\n", tag, objState, *state, pAnimObj->tag));

    /*if obj is already destroyed don't process any notifications*/
    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        /*
         * if notified obj is stopped, trigger the next animation.
         * if notified obj is stopped and it is the parent notification object 
         *                              then send STOP to parent.
         * if the notified obj is destroyed and it is not in running state, ignore it.
         * if the notified obj is destroyed and it is in running state, 
         *         trigger next animation if available. Else send STOP to parent
         * if the notified obj is destroyed and it is already in stopped state, 
         *         ignore it         
         */
        if((*state == AX_ANIM_STATE_STOPPED) || (*state == AX_ANIM_STATE_DESTROYED))
        {
            updateParentOrTriggerNext(pAnimObj);
        }
    }

    if(pAnimObj->objState == AX_ANIM_STATE_DESTROYED)
    {
        DBG((CVR_MJR, MOD_ANIM, "Destroyed the object Tag[0x%x] from parent\n", pAnimObj->tag));
        delete pAnimObj;
        pAnimObj = NULL;
    }
    
    DBG((CVR_API, MOD_ANIM, "SA Notify Parent Exit\n"));
}



void AXSequentialAnimation::triggerNextAnimation(AXAbstractAnimation *pAnimObj)
{
    AXAbstractAnimation* currentAnimation = NULL;
    
    /*If the recived animation is destroyed*/
    if(pAnimObj->objState == AX_ANIM_STATE_DESTROYED)
    {
        DBG((CVR_MJR, MOD_ANIM, "Recvd Notification for DESTROY\n"));
        /*
         * If the received animation is not the running animation ignore it.
         * If the received animation is the running animation then do the below things depends the runningState
         * If the runningState is normal and not reverse, 
         *                  get the currentIndex by parsing the list.
         *                  If the currentIndex is the last animation, send the STOP notification
         *                  Else increment it and trigger the animation.
         * If the runningState is reverse, 
         *                  get the currentIndex by parsing the list.
         *                  If the currentIndex is the last animation, send the STOP notification
         *                  Else decrement it and trigger the animation.         
         */      

        if(runningAnimation == pAnimObj)
        {
            /*Running in normal flow and not reverse*/
            if(direction == AX_FORWARD)
            {
                currentAnimation = animationAt(currentIndex);

                /*It has rendered all the animation so send the notification to the parent and user*/
                if(NULL == currentAnimation)
                {
                    DBG((CVR_MJR, MOD_ANIM, "Send Stop to Parent\n"));
                    sendStopNotification();
                }
                else
                {
                    DBG((CVR_MJR, MOD_ANIM, "Index[%d] CurAnimTag[%d] ReceivedObjTag[%d]\n", currentIndex, currentAnimation->tag, pAnimObj->tag));
                    triggerCurAnimation(currentAnimation);
                }
            }
            /*Running in Reverse flow*/
            else
            {
                if(currentIndex == 0 )
                {
                    DBG((CVR_MJR, MOD_ANIM, "Send Stop to Parent\n"));
                    sendStopNotification();
                }
                else
                {
                    for(AX_UINT32 loopCnt = currentIndex; loopCnt >= 0; loopCnt--) 
                    {
                        currentAnimation = animationAt(loopCnt);
                        if(currentAnimation != NULL)
                        {
                            currentIndex = loopCnt;    

                            break;
                        }
                    }
                    
                    if((currentIndex == 0 ) || (currentAnimation == NULL))
                    {
                        DBG((CVR_MJR, MOD_ANIM, "Send Stop to Parent\n"));
                        sendStopNotification();                    
                    }
                    else
                    {
                        DBG((CVR_MJR, MOD_ANIM, "Reverse NextObj Index[%d] CurAnimTag[%d]\n", currentIndex, currentAnimation->tag));

                        currentAnimation->reverse();
                        runningAnimation = currentAnimation;
                    }
                }
            }            
        }
        else
        {
            DBG((CVR_MJR, MOD_ANIM, "No Effect RunTag[%x] RcvdTag[%x]\n", runningAnimation->tag, pAnimObj->tag));
        }
    }
    else if(pAnimObj->objState == AX_ANIM_STATE_STOPPED) 
    {
        DBG((CVR_MJR, MOD_ANIM, "Recvd Notification for STOP\n"));
        
        DBG((CVR_MJR, MOD_ANIM, "RunTag[%x] RcvdTag[%x]\n", runningAnimation->tag, pAnimObj->tag));

        /*
         * If the received animation is not the running animation ignore it. Whether this scenario can hit ?
         * If the received animation is the running animation then do the below things depends the runningState
         * If the runningState is normal and not reverse, 
         *                  get the currentIndex by parsing the list.
         *                  If the currentIndex is the last animation, send the STOP notification
         *                  Else increment it and trigger the animation.
         * If the runningState is reverse, 
         *                  get the currentIndex by parsing the list.
         *                  If the currentIndex is the last animation, send the STOP notification
         *                  Else decrement it and trigger the animation.         
         */                
        if(runningAnimation == pAnimObj)
        {
            AX_INT32 index = animList.indexOf(pAnimObj);
            
            /*Running in normal flow and not reverse*/
            if(direction == AX_FORWARD)
            {
                index++;
                currentIndex = index;

                currentAnimation = animationAt(currentIndex);

                /*It has rendered all the animation so send the notification to the parent and user*/
                if(NULL == currentAnimation)
                {
                    DBG((CVR_MJR, MOD_ANIM, "Send Stop to Parent\n"));
                    sendStopNotification();
                }
                else
                {
                    DBG((CVR_MJR, MOD_ANIM, "Index[%d] CurAnimTag[%d] ReceivedObjTag[%d]\n", currentIndex, currentAnimation->tag, pAnimObj->tag));
                    triggerCurAnimation(currentAnimation);
                }
            }
            /*Running in Reverse flow*/
            else
            {
                index--;
                currentIndex = index;

                currentAnimation = animationAt(currentIndex);
                
                DBG((CVR_MJR, MOD_ANIM, "Reverse NextObj Index[%d] CurAnimTag[%d]\n", currentIndex, currentAnimation->tag));

                currentAnimation->reverse();
                runningAnimation = currentAnimation;
            }
        }
        else
        {
            /*This scenario may not hit because it is valided in the notifyParent() method*/
            DBG((CVR_MJR, MOD_ANIM, "No Effect RunTag[%x] RcvdTag[%x]\n", runningAnimation->tag, pAnimObj->tag));
        }
    }
}

void AXSequentialAnimation::updateParentOrTriggerNext(AXAbstractAnimation *pAnimObj)
{
    AX_BOOL isNotificationNeeded = AX_FALSE;

#ifdef AX_V3_DEBUG
    if(notifyAnimObj != NULL)    
        DBG((CVR_FRQ, MOD_ANIM, " direction[%d] notifyAnimTag[%x] RunningTag[%d] RecivedTag[%d]\n", direction, notifyAnimObj->tag, runningAnimation ->tag, pAnimObj->tag));
#endif /*AX_V3_DEBUG*/

    /*Is the last animation received*/
    if((notifyAnimObj == pAnimObj) || (notifyAnimObj == NULL))
    {
        isNotificationNeeded = AX_TRUE;
        DBG((CVR_MJR, MOD_ANIM, " Notify has to be sent to Parent \n"));
    }
    else
    {
        DBG((CVR_MJR, MOD_ANIM, " Notify will not be sent to Parent \n"));
    }

    if(isNotificationNeeded == AX_TRUE)
    {
        sendStopNotification();
    }
    else
    {
        DBG((CVR_MJR, MOD_ANIM, " Trigger Next Animation Tag[%x]\n", tag));
        triggerNextAnimation(pAnimObj);
    }
}

AX_ERROR_CODE AXSequentialAnimation::destroy()
{
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "SA Destroy Enter\n"));

    AXSys::pfExclusiveLock();

    listSize = animList.getSize();

    objState = AX_ANIM_STATE_DESTROYED;

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        animIterObj->destroy();
        count++;
    }

    count=0;
    listSize = newConfigList.getSize();
    if(listSize != 0)
    {
        while(count < listSize)
        {
            animIterObj = newConfigList.getData(count);
            if(animIterObj->getState() ==AX_ANIM_STATE_CONFIGURED)
            {
                animIterObj->setAnimatorInstance(NULL);
                animIterObj->parentAnimObj=NULL;
                errorCode = animIterObj->dispose();
 
                if(errorCode == AX_OK)
                {
                    delete animIterObj;
                }
            }
            count++;
        }
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Destroy Exit\n"));
    return AX_OK;
}

void AXSequentialAnimation::sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    AX_BOOL validationStatus = AX_FALSE;
    DBG((CVR_API, MOD_ANIM, "SA SendToBack Enter\n"));

    validationStatus = validate(childAnim);

    if(validationStatus == AX_TRUE)
    {
        AXAbstractAnimation *startAnimObj = NULL;
        AX_INT32 modifyZIndex = 0;

        startAnimObj = animZIndex.front();
        modifyZIndex = startAnimObj->getZIndex();

        animZIndex.remove(childAnim);
        animZIndex.push_front(childAnim);

        *modifiedZIndex = modifyZIndex;
    }
    DBG((CVR_API, MOD_ANIM, "SA SendToBack Exit\n"));
}

void AXSequentialAnimation::bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    AX_BOOL validationStatus = AX_FALSE;
    DBG((CVR_API, MOD_ANIM, "SA BringToFront Enter\n"));

    validationStatus = validate(childAnim);

    if(validationStatus == AX_TRUE)
    {
        AXAbstractAnimation *endAnimObj = NULL;
        AX_INT32 modifyZIndex = 0;

        endAnimObj = animZIndex.back();
        modifyZIndex = endAnimObj->getZIndex();

        animZIndex.remove(childAnim);
        animZIndex.push_back(childAnim);

        *modifiedZIndex = modifyZIndex;
    }
    DBG((CVR_API, MOD_ANIM, "SA BringToFront Exit\n"));
}

AX_BOOL AXSequentialAnimation::isAnimatorInstanceAlreadyAssosiated()
{
    AX_BOOL animatorStatus = AX_FALSE;
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    if(this->animator != NULL)
    {
        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animatorStatus = animIterObj->isAnimatorInstanceAlreadyAssosiated();

            if(animatorStatus == AX_TRUE)
            {
                break;
            }

            count++;
        }
    }

    return animatorStatus;
}

void AXSequentialAnimation::rearrangeAnimObj(SequentialAnimList *pAnimList, AXAbstractAnimation *animObj, AX_INT32 newZIndex)
{
    AXAbstractAnimation * animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animFrontIterObj = NULL,
                        *animBackIterObj = NULL;

    listSize = pAnimList->getSize();

    if(listSize == 0)
    {
        AXSys::pfExclusiveUnLock();
        return;
    }
    else if (listSize == 1)
    {
        AXSys::pfExclusiveUnLock();
        return;
    }

    pAnimList->remove(animObj);

    listSize = pAnimList->getSize();

    animFrontIterObj = pAnimList->front();
    animBackIterObj = pAnimList->back();

    if(animFrontIterObj->getZIndex() >= newZIndex)
    {
        pAnimList->push_front(animObj);
    }
    else if(animBackIterObj->getZIndex() <= newZIndex)
    {
        pAnimList->push_back(animObj);
    }
    else
    {
        while(count < listSize)
        {
            animIterObj = pAnimList->getData(count);

            if(animIterObj->getZIndex() <= newZIndex)
            {
                count++;
                continue;
            }
            break;
        }
        pAnimList->add(count, animObj);
    }
}

void AXSequentialAnimation::setZIndex(AXAbstractAnimation *animObj, AX_INT32 newZIndex)
{
    DBG((CVR_API, MOD_ANIM, "SA SetZIndex Enter\n"));

    rearrangeAnimObj(&animZIndex, animObj, newZIndex);
    rearrangeAnimObj(&newConfigZIndexList, animObj, newZIndex);
    
    DBG((CVR_API, MOD_ANIM, "SA SetZIndex Exit\n"));
}


void AXSequentialAnimation::setAnimatorInstance(AXAnimator *animatorObj)
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj = NULL;

    animator = animatorObj;

    listSize = animList.getSize();

    if(listSize == 0)
    {
        return;
    }

    while(count < listSize)
    {
        animIterObj = animList.getData(count);

        animIterObj->setAnimatorInstance(animatorObj);
        count++;
    }
}

AX_BOOL AXSequentialAnimation::validate(AXAbstractAnimation *animObj)
{
    AX_BOOL returnStatus = AX_FALSE;

    if(animObj->parentAnimObj == this)
    {
        returnStatus = AX_TRUE; //TODO: Validate this change
    }

    return returnStatus;
}

void AXSequentialAnimation::displayChildAnimationProperties()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj = NULL;

    listSize = animList.getSize();

    if(listSize == 0)
    {
        return;
    }

    DBG((CVR_MJR, MOD_ANIM, "Execution Order\n"));

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        DBG((CVR_MJR, MOD_ANIM, "count:%d z-index:%d userData:%d\n", count, animIterObj->getZIndex(), animIterObj->getUserData()));
        count++;
    }

    DBG((CVR_MJR, MOD_ANIM, "Display Order\n"));
    count = 0;
    while(count < listSize)
    {
        animIterObj = animZIndex.getData(count);
        DBG((CVR_MJR, MOD_ANIM, "count:%d z-index:%d userData:%d\n", count, animIterObj->getZIndex(), animIterObj->getUserData()));
        count++;
    }

}

AX_UINT32 AXSequentialAnimation::getDuration()
{
    return maxDuration;
}

void AXSequentialAnimation::setClipArea(AXRect *clipArea)
{
    AXRect parentClip;
    AX_BOOL isIntersecting = AX_FALSE;
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj = NULL;
    
    DBG((CVR_API, MOD_ANIM, "SA SetClipArea Enter\n"));
    
    AXSys::pfExclusiveLock();

    listSize = animList.getSize();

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

    DBG((CVR_MJR, MOD_ANIM, "Parallel Animation ParentClip[%d %d %d %d]\n",
                                        parentClip.x, parentClip.y,
                                        parentClip.width, parentClip.height));


    DBG((CVR_MJR, MOD_ANIM, "Parallel Animation User Clip[%d %d %d %d]\n",
                                        clipArea->x, clipArea->y,
                                        clipArea->width, clipArea->height));


    DBG((CVR_MJR, MOD_ANIM, "Parallel Animation Final Clip[%d %d %d %d]\n",
                                        modifiedClip.x, modifiedClip.y,
                                        modifiedClip.width, modifiedClip.height));

    if(listSize == 0)
    {
        AXSys::pfExclusiveUnLock();
        DBG((CVR_API, MOD_ANIM, "SA SetClipArea Exit\n"));
        return;
    }


    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        animIterObj->delegateClip();
        count++;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA SetClipArea Exit\n"));
}

void AXSequentialAnimation::delegateClip()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj = NULL;
    AX_BOOL isIntersecting = AX_FALSE;
    
    DBG((CVR_API, MOD_ANIM, "SA DelegateClip Enter\n"));

    listSize = animList.getSize();

    if(listSize == 0)
    {
        DBG((CVR_API, MOD_ANIM, "SA DelegateClip Exit\n"));
        return;
    }

    AXUtil::getIntersection(parentAnimObj->getFinalClip(), modifiedClip, &modifiedClip, &isIntersecting);

    DBG((CVR_MJR, MOD_ANIM, "Parallel Animation ParentClip[%d %d %d %d]\n",
                                        parentAnimObj->getClipArea().x, parentAnimObj->getClipArea().y,
                                        parentAnimObj->getClipArea().width, parentAnimObj->getClipArea().height));

    DBG((CVR_MJR, MOD_ANIM, "Parallel Animation Final Clip[%d %d %d %d]\n",
                                        modifiedClip.x, modifiedClip.y,
                                        modifiedClip.width, modifiedClip.height));

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        animIterObj->delegateClip();
        count++;
    }
    DBG((CVR_API, MOD_ANIM, "SA DelegateClip Exit\n"));
}


AX_UINT32 AXSequentialAnimation::calculateMaxDuration()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;
    AX_UINT32 duration = 0;

    listSize = animList.getSize();

    if(listSize == 0)
    {
        return 0;
    }

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        duration += animIterObj->getDuration();
        count++;
    }

    return duration;
}

AXAbstractAnimation* AXSequentialAnimation::getParentNotificationObject()
{
    AX_INT32 listSize = 0;
    AXAbstractAnimation* notifyObj = NULL;

    listSize = animList.getSize();

    if(listSize == 0)
    {
        return NULL;
    }

    if(direction == AX_FORWARD)
    {
        notifyObj = animList.back();
    }
    else
    {
        notifyObj = animList.front();
    }
    
    return notifyObj;
}

AX_ERROR_CODE AXSequentialAnimation::displayIntialFrame()
{
    AX_INT32 listSize = 0;
    AXAbstractAnimation* animObj = NULL;

    DBG((CVR_API, MOD_ANIM, "SA DisplayInitialFrame Enter\n"));

    listSize = animList.getSize();
    
    objState = AX_ANIM_STATE_ACTIVATED;

    if(listSize == 0)
    {
        DBG((CVR_API, MOD_ANIM, "PA DisplayInitialFrame Exit\n"));
        return AX_ERROR;
    }

    animObj = animList.front();

    animObj->displayIntialFrame();
    DBG((CVR_API, MOD_ANIM, "SA DisplayInitialFrame Exit\n"));

    return AX_OK;
}

AX_BOOL AXSequentialAnimation::isActive()
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;

    AXSys::pfExclusiveLock();

    listSize = animList.getSize();

    if(listSize == 0)
    {
        AXSys::pfExclusiveUnLock();
        return AX_FALSE;
    }

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        activeStatus = animIterObj->isActive();

        if(activeStatus == AX_TRUE)
        {
            break;
        }

        count++;
    }

    AXSys::pfExclusiveUnLock();
    return activeStatus;
}

AXAbstractAnimation * AXSequentialAnimation::animationAt(AX_INT32 index)
{
    AX_INT32 listSize = 0;
    AXAbstractAnimation *animIterObj;

    listSize = animList.getSize();

    if((index >= listSize) || (listSize == 0))
    {
        return NULL;
    }

    animIterObj = animList.getData(index);

    return animIterObj;
}

AXSequentialAnimation::~AXSequentialAnimation()
{
    DBG((CVR_API, MOD_ANIM, "SA Destructor Enter\n"));
    DBG((CVR_API, MOD_ANIM, "SA Destructor Exit\n"));
}

AX_ERROR_CODE AXSequentialAnimation::reverse()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "SA Reverse Enter\n"));

    AXSys::pfExclusiveLock();

    if((objState == AX_ANIM_STATE_STARTED) || (objState == AX_ANIM_STATE_STOPPED))
    {
        AXAbstractAnimation *object = NULL;
        direction = (direction == AX_FORWARD) ? AX_REVERSE : AX_FORWARD;

        //PDdbg_msg("Cur Index: %d\n", currentIndex);
        object = animationAt(currentIndex);
        runningAnimation = object;
        notifyAnimObj = getParentNotificationObject();
        errorCode = object->reverse();
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "SA Reverse Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXSequentialAnimation::setTransitionAlpha(AX_UINT8 curAlpha)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;

    AXSys::pfExclusiveLock();

    listSize = animList.getSize();

    if(listSize == 0)
    {
        AXSys::pfExclusiveUnLock();
        return errorCode;
    }

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        errorCode = animIterObj->setTransitionAlpha(curAlpha);

        count++;
    }

    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXSequentialAnimation::dispose()
{
    AX_ERROR_CODE errorCode = AX_OK;
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;

    DBG((CVR_API, MOD_ANIM, "SA Dispose Enter\n"));

    AXSys::pfExclusiveLock();

    if((parentAnimObj == NULL) && (animator == NULL))
    {
        listSize = animList.getSize();

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->parentAnimObj = NULL;
            errorCode = animIterObj->dispose();

            if(errorCode == AX_OK)
            {
                delete animIterObj;
            }

            count++;
        }

        /* Notify the callback method when the animation status changes */
        if (AXSys::pfAnimationStatusUpdate != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "User Notification DESTROY Tag[0x%x]\n", tag));
            (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_DESTROYED, AX_FALSE);
        }        
    }
    AXSys::pfExclusiveUnLock();
    
    DBG((CVR_API, MOD_ANIM, "SA Dispose Exit\n"));

    return errorCode;
}


/*****************************************************************************
* Function Name :   AXSequentialAnimation::terminate
* Description   :   Method to destroy the animation from the group.
*                   This is called from the App Task Context.
* Parameters    :   "pAnimObj" - AbstractAnimation which has to be removed. 
* Returns       :   AX_INVALID_STATE - If the Group is destroyed already.
*                   errorCode - If the input animation is not available in the list.
* Core Logic    :   1. If the Group object is in destroyed state, throw Invalid Error  
*                   2. If the object is available in the active list 
*                       or Configured List remove it from the list.
*                   3. Recompute the duration and notification object.
*****************************************************************************/
AX_ERROR_CODE AXSequentialAnimation::terminate(AXAbstractAnimation *pAnimObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    SequentialAnimList *animationList = NULL;
    AX_BOOL canDestroy = AX_FALSE;
    
    DBG((CVR_API, MOD_ANIM, " Enter\n"));

    if(AX_ANIM_STATE_DESTROYED != objState)
    {
        /*
         * 1. Need to validate first whether the animation object is avaiable in the animList or in newConfigList
         * 2. If available in animList set the child to destroy state and does nothing for newConfigList
         * 3. Add it to the terminate list
         * 4. Detach the node from all
         */
        
        AX_BOOL isAvailable = animList.isAvailable(pAnimObj);

        if(isAvailable == AX_TRUE)
        {
            DBG((CVR_FRQ, MOD_ANIM, " Available in ActiveList\n"));
            canDestroy = AX_TRUE;            
        }
        else
        {
            isAvailable = newConfigList.isAvailable(pAnimObj);
            if(isAvailable == AX_TRUE)
            {
                DBG((CVR_FRQ, MOD_ANIM, " Available in Non-ActiveList\n"));
                canDestroy = AX_TRUE;
            }
            else
            {
                DBG((CVR_ERR, MOD_ANIM, " Not Available in the list\n"));
            }
        }


        if(canDestroy == AX_TRUE)
        {
            errorCode = pAnimObj->destroy();
            
            if(errorCode == AX_OK)
            {
                terminateList.push_back(pAnimObj);

                DBG((CVR_MJR, MOD_ANIM, " Tag[%x] pAnimObj[%x]\n", tag, pAnimObj->tag));

                /*Remove the object from the list*/    
                animList.remove(pAnimObj);
                newConfigList.remove(pAnimObj);
                newConfigZIndexList.remove(pAnimObj);
                animZIndex.remove(pAnimObj);
                
                /*Recalculate the duration and the notification object*/
                maxDuration = calculateMaxDuration();
                notifyAnimObj = getParentNotificationObject();
            }
            else
            {
                DBG((CVR_ERR, MOD_ANIM, " Child Destroy Error[0X%X]\n", errorCode));
            }
        }
        else
        {
            errorCode = AX_BAD_PARAM;
            DBG((CVR_ERR, MOD_ANIM, " Not Available in this Group\n"));
        }        
    }
    else
    {
        errorCode = AX_INVALID_STATE;
        DBG((CVR_ERR, MOD_ANIM, " Invalid State objState[%d] ParentTag[%d] curTag[%d]\n", objState, pAnimObj->parentAnimObj->tag, tag));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_ANIM, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_ANIM, " Exit errorCode[%d]\n", errorCode));
    return errorCode;
}


/*****************************************************************************
* Function Name : AXSequentialAnimation::doTerminate
* Description   : Method to terminate the animation from the list.
*                   Which in turn clears the previously rendered frame and destroy its resources.
*                   This is called from the Refresh Context.
* Parameters    : Void
* Returns       : Void  
* Core Logic    : 1. It triggers the applyEffect and render() for an animation.
*                 2. The above functionality will be continued until list is empty.  
*****************************************************************************/
void AXSequentialAnimation::doTerminate()
{
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    listSize = terminateList.getSize();
    while(count < listSize)
    {
        DBG((CVR_FRQ, MOD_ANIM, " Terminating Tag[%d] listSize[%d]\n", tag, listSize));
        animIterObj = terminateList.getData(count);
        /* The animIterObj will be in DESTROYED state
         * Updates the dirty Rect to clear from the screen.
         */
        animIterObj->applyEffect();
        /* Free the resources */        
        animIterObj->render(0);
        DBG((CVR_FRQ, MOD_ANIM, " Terminating Index[%d] ObjTag[%d] \n", count, animIterObj->tag));

        count++;
    }
    
    terminateList.clear();
}

void AXSequentialAnimation::sendStopNotification()
{
    objState = AX_ANIM_STATE_STOPPED;
    if (AXSys::pfAnimationStatusUpdate != NULL)
    {
        DBG((CVR_MJR, MOD_ANIM, "User Notification STOP Tag[0x%x]\n", tag));
        (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_STOPPED, AX_FALSE);
    }

    if(parentAnimObj != NULL)
    {
        DBG((CVR_MJR, MOD_ANIM, " Notify Parent STOP Tag[%x] ParentTag[%x]\n", tag, parentAnimObj->tag));
        parentAnimObj->notifyParent(this, &objState);
    }
    
    isRestart = AX_FALSE;
}


void AXSequentialAnimation::triggerCurAnimation( AXAbstractAnimation* currentAnimation)
{
    if (isRestart == AX_TRUE)
    {
        AX_TIME currentOSTime = AXSys::pfOSTime();
        DBG((CVR_FRQ, MOD_ANIM, "Restart NextObj Index[%d] CurAnimTag[%d]\n", currentIndex, currentAnimation->tag));
        animator->setCurrentOSTime(currentOSTime);

        currentAnimation->restart(this);
    }
    else
    {
        DBG((CVR_FRQ, MOD_ANIM, "Start NextObj Index[%d] CurAnimTag[%d]\n", currentIndex, currentAnimation->tag));
        currentAnimation->start(this);
    }
    runningAnimation = currentAnimation;
}

