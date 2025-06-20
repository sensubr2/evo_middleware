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
 *  Description         :  Class represents the implementation for parallel animations
 *  File Name           :  axparallelanimation.cpp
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
#include "axparallelanimation.hpp"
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
static AX_UINT32 pAnimTag = 0x4000; 

#define ASSIGN_AND_INCREMENT_PARALLEL_ANIM_COUNTER tag = pAnimTag; pAnimTag++;
#else
#define ASSIGN_AND_INCREMENT_PARALLEL_ANIM_COUNTER   
#endif /* AX_V3_DEBUG */

AXParallelAnimation::AXParallelAnimation()
{
    DBG((CVR_API, MOD_ANIM, "PA Constructor Enter\n"));
    animator = NULL;
    objState = AX_ANIM_STATE_INVALID;
    isVisible = AX_TRUE;
    notifyAnimObj = NULL;
    maxDuration = 0;
    direction = AX_FORWARD;
    parentAnimObj = NULL;
    userInfo = NULL;
    ASSIGN_AND_INCREMENT_PARALLEL_ANIM_COUNTER;
    DBG((CVR_API, MOD_ANIM, "PA Constructor Exit\n"));
}

AX_ERROR_CODE AXParallelAnimation::add(AXAbstractAnimation *animObj, AX_INT32 zIndex)
{
    AXAbstractAnimation * animIterObject = NULL, *animBackIterObj = NULL, *animFrontIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AX_ERROR_CODE errorCode = AX_ERROR;    

    DBG((CVR_API, MOD_ANIM, "PA AddzIndex Enter\n"));

    if((animObj->parentAnimObj != NULL) 
                || (animObj->animator != NULL))
    {
        DBG((CVR_ERR, MOD_ANIM, "PA AddzIndex Invalid Obj for Add Parent[0x%x] Animator[0x%x]\n", animObj->parentAnimObj, animObj->animator));

        DBG((CVR_API, MOD_ANIM, "PA AddzIndex Exit\n"));

        return AX_BAD_PARAM;
    }

    if(animObj->getState() == AX_ANIM_STATE_CONFIGURED) 
    {
        animObj->parentAnimObj = this;
        animObj->setAnimatorInstance(animator);
        animObj->delegateClip();

        listSize = animList.getSize();

        if((objState == AX_ANIM_STATE_CONFIGURED) || (objState == AX_ANIM_STATE_INVALID))
        {
            if(listSize != 0)
            {
                animFrontIterObj = animList.front();
                animBackIterObj = animList.back();

                if(animFrontIterObj->getZIndex() > zIndex)
                {
                    animList.push_front(animObj);
                }
                else if(animBackIterObj->getZIndex() <= zIndex)
                {
                    animList.push_back(animObj);
                }
                else
                {
                    while(count < listSize)
                    {
                        animIterObject = animList.getData(count);

                        if(animIterObject->getZIndex() <= zIndex)
                        {
                            count++;
                            continue;
                        }
                        break;
                    }
                    animList.add(count, animObj);
                }
            }
            else
            {
                animList.add(animObj);
            }

            /*If the maxduration is calculated at the start, for delayed animation, the notification is coming wrong as the maxduration is 0*/
            if(animObj->getDuration() >= maxDuration)
            {
                maxDuration = animObj->getDuration();
                notifyAnimObj = animObj;
            }
        }

        DBG((CVR_MJR, MOD_ANIM, "PTag[%d] AddedTag[%d]\n", tag, animObj->tag));

        count = 0;
        listSize = newConfigList.getSize();

        if(listSize != 0)
        {
            animFrontIterObj = newConfigList.front();
            animBackIterObj = newConfigList.back();

            if(animFrontIterObj->getZIndex() > zIndex)
            {
                newConfigList.push_front(animObj);
            }
            else if(animBackIterObj->getZIndex() <= zIndex)
            {
                newConfigList.push_back(animObj);
            }
            else
            {
                while(count < listSize)
                {
                    animIterObject = newConfigList.getData(count);

                    if(animIterObject->getZIndex() <= zIndex)
                    {
                        count++;
                        continue;
                    }
                    break;
                }

                newConfigList.add(count, animObj);
            }
        }
        else
        {
            newConfigList.add(animObj);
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

    DBG((CVR_API, MOD_ANIM, "PA AddzIndex Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXParallelAnimation::add(AXAbstractAnimation *animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "PA Add Enter\n"));
    AXSys::pfExclusiveLock();
    errorCode = add(animObj, animObj->getZIndex());
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA Add Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXParallelAnimation::remove(AXAbstractAnimation *animObj)
{
    DBG((CVR_API, MOD_ANIM, "PA Remove Enter\n"));

    if(animObj->parentAnimObj != this)
    {
        DBG((CVR_ERR, MOD_ANIM, "PA Remove Invalid Param for Remove Obj[0x%x]\n", animObj));
        
        DBG((CVR_API, MOD_ANIM, "PA Remove Exit\n"));
        
        return AX_BAD_PARAM;
    }

    AXSys::pfExclusiveLock();

    if(AX_ANIM_STATE_DESTROYED != objState)
    {        
        if(objState == AX_ANIM_STATE_CONFIGURED)
        {
            animList.remove(animObj);
            animObj->reset();
        }
        else if((animObj->parentAnimObj != NULL) && (animObj->animator != NULL))
        {
            animObj->markToRemove = AX_TRUE;
        }

        newConfigList.remove(animObj);
    }

    DBG((CVR_MJR, MOD_ANIM, "PTag[%d] RemoveTag[%d]\n", tag, animObj->tag));

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA Remove Exit\n"));
    return AX_OK;
}

AX_ERROR_CODE AXParallelAnimation::start(AXAbstractAnimation *parentAnimation)
{
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "PA Internal Start Enter\n"));

    AXSys::pfExclusiveLock();

    if ((objState == AX_ANIM_STATE_CONFIGURED) 
            || (objState == AX_ANIM_STATE_ACTIVATED)
            || (objState == AX_ANIM_STATE_STOPPED))
    {
        listSize = animList.getSize();

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "PA Internal Start Exit\n"));
            return errorCode;
        }

        direction = AX_FORWARD;

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->start(this);
            count++;
        }

        /*Notification object has to be calculated after start as the maxDuration is updated only after the start*/
        maxDuration = calculateMaxDuration();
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
    DBG((CVR_API, MOD_ANIM, "PA Internal Start Exit\n"));
    return errorCode;
}


AX_ERROR_CODE AXParallelAnimation::start()
{
    DBG((CVR_API, MOD_ANIM, "PA User Start Enter\n"));

    AXSys::pfExclusiveLock();
    if ((objState == AX_ANIM_STATE_CONFIGURED)
            || (objState == AX_ANIM_STATE_ACTIVATED)
            || (objState == AX_ANIM_STATE_STOPPED))
    {
        start(NULL);
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA User Start Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AXParallelAnimation::pause()
{
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "PA Pause Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_STARTED)
    {
        objState = AX_ANIM_STATE_PAUSED;

        listSize = animList.getSize();

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "PA Pause Exit\n"));
            return errorCode;
        }

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->pause();
            count++;
        }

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
        DBG((CVR_ERR, MOD_ANIM, "PA Pause RetStatus[Invalid State] CurState[0x%x]\n", objState));
        errorCode = AX_INVALID_STATE;
    }

    DBG((CVR_FRQ, MOD_ANIM, "PA Pause RetStatus[%d]\n", errorCode));

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA Pause Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXParallelAnimation::resume()
{
    AX_ERROR_CODE errorCode = AX_BAD_PARAM;
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    DBG((CVR_API, MOD_ANIM, "PA Resume Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_PAUSED)
    {
        objState = AX_ANIM_STATE_STARTED;

        listSize = animList.getSize();

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "PA Resume Exit\n"));
            return errorCode;
        }

        errorCode = AX_OK;
        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->resume();
            count++;
        }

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

    DBG((CVR_API, MOD_ANIM, "PA Resume Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXParallelAnimation::render(AX_IMAGE_HANDLE planeToRender)
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;

    DBG((CVR_API, MOD_ANIM, "PA Render Enter\n"));

    listSize = animList.getSize();

    if((objState == AX_ANIM_STATE_PAUSED)
                || (objState == AX_ANIM_STATE_STARTED) ||
                    (objState == AX_ANIM_STATE_STOPPED) ||
                    (objState == AX_ANIM_STATE_DESTROYED)||
                    (objState == AX_ANIM_STATE_ACTIVATED))
    {
        while(count < listSize)
        {
            animIterObj = animList.getData(count);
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
        /*Mark the animation for destroy*/
        freeResources();

        /*TODO: Not required */
        markToDestroy = AX_TRUE;

        /*Notify Parent about the destroy of the animation*/
        if(parentAnimObj != NULL)
        {
            DBG((CVR_MJR, MOD_ANIM, "Parent Notification DESTROY Tag[0x%x]\n", tag));
            parentAnimObj->notifyParent(this, &objState);
        }

        objState = AX_ANIM_STATE_INVALID;
    }
    
    DBG((CVR_API, MOD_ANIM, "PA Render Exit\n"));
    return AX_OK;
}

AX_ERROR_CODE AXParallelAnimation::applyEffect()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;

    DBG((CVR_API, MOD_ANIM, "PA ApplyEffect Enter\n"));

    doTerminate();
    doClearFrame();

    listSize = animList.getSize();


    if((objState == AX_ANIM_STATE_PAUSED)
                || (objState == AX_ANIM_STATE_STARTED) ||
                    (objState == AX_ANIM_STATE_STOPPED)||
                    (objState == AX_ANIM_STATE_DESTROYED)||
                    (objState == AX_ANIM_STATE_ACTIVATED))
    {
        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->applyEffect();
            count++;
        }
        if(objState == AX_ANIM_STATE_DESTROYED)
        {
            animator->getClient()->setAnimDirty();
        }
    }
    DBG((CVR_API, MOD_ANIM, "PA ApplyEffect Exit\n"));
    return AX_OK;
}

AX_ERROR_CODE AXParallelAnimation::show()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    DBG((CVR_API, MOD_ANIM, "PA Show Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        isVisible = AX_TRUE;
        listSize = animList.getSize();

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "PA Show Exit\n"));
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
    DBG((CVR_API, MOD_ANIM, "PA Show Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AXParallelAnimation::hide()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    DBG((CVR_API, MOD_ANIM, "PA Hide Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        isVisible = AX_FALSE;

        listSize = animList.getSize();

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "PA Hide Exit\n"));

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
    DBG((CVR_API, MOD_ANIM, "PA Hide Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AXParallelAnimation::restart()
{
    DBG((CVR_API, MOD_ANIM, "PA User Restart Enter\n"));

    AXSys::pfExclusiveLock();
    
    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        restart(NULL);
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA User Restart Exit\n"));
    return AX_OK;
}

void AXParallelAnimation::doClearFrame()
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
        DBG((CVR_MJR, MOD_ANIM, "PTag[%d] FinalRemoveTag[%d]\n", tag, animIterObj->tag));
        count++;
    }
    
    removeList.clear();
}

AX_ERROR_CODE AXParallelAnimation::restart(AXAbstractAnimation *parentAnimation)
{
    AX_ERROR_CODE errorCode = AX_INVALID_STATE;
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    DBG((CVR_API, MOD_ANIM, "PA Internal Restart Enter\n"));

    if(objState != AX_ANIM_STATE_DESTROYED)
    {
        objState = AX_ANIM_STATE_STARTED;

        listSize = animList.getSize();

        /*Reset parentObj, animator and clip*/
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

        direction = AX_FORWARD;

        /*Update the current list with user configured list*/
        count = 0;
        listSize = newConfigList.getSize();
        while(count < listSize)
        {
            animList.push_back(newConfigList.getData(count));
            count++;
        }

        /*Restart the animations*/
        listSize = animList.getSize();
        count = 0;

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->restart(this);
            count++;
        }
        
        /*Calculate the max duration and notify object for Parent*/
        maxDuration = calculateMaxDuration();
        notifyAnimObj = getParentNotificationObject();

        errorCode = AX_OK;
    }
    DBG((CVR_API, MOD_ANIM, "PA Internal Restart Exit\n"));
    return errorCode;
}


AX_ERROR_CODE AXParallelAnimation::stop()
{
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AX_ERROR_CODE errorCode = AX_INVALID_STATE;

    DBG((CVR_API, MOD_ANIM, "PA Stop Enter\n"));

    AXSys::pfExclusiveLock();

    if ((objState == AX_ANIM_STATE_STARTED) || (objState == AX_ANIM_STATE_PAUSED))
    {
        listSize = animList.getSize();
        objState = AX_ANIM_STATE_STOPPED;

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "PA Stop Exit\n"));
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

        DBG((CVR_ERR, MOD_ANIM, "PA Stop RetStatus[Invalid State] CurState[0x%x]\n", objState));
    }

    DBG((CVR_FRQ, MOD_ANIM, "PA Stop RetStatus[%d]\n", errorCode));
    
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA Stop Exit\n"));
    return errorCode;
}

void AXParallelAnimation::notifyParent(AXAbstractAnimation *panimObj, AX_ANIM_STATE* state)
{
    DBG((CVR_API, MOD_ANIM, "PA NotifyParent Enter\n"));
    AXSys::pfExclusiveLock();

    switch (*state)
    {
        case AX_ANIM_STATE_STOPPED:
        {
            AXAbstractAnimation *notify = NULL;

            if(direction == AX_FORWARD)
            {
                notify = notifyAnimObj;
            }
            else
            {
                notify = revNotifyAnimObj;
            }            

            DBG((CVR_MJR, MOD_ANIM, "STOPPED Tag[%x] notifyTag[0x%x] direction[%d] panimObj[%x]\n", tag, notify->tag, direction, panimObj->tag));

            if(notify == panimObj)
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
            }
        }
            break;

        case AX_ANIM_STATE_DESTROYED:            
        {
            AXAbstractAnimation *notify = NULL;

            if(direction == AX_FORWARD)
            {
                notify = notifyAnimObj;
            }
            else
            {
                notify = revNotifyAnimObj;
            }            
            
            if(notify != NULL) 
            {
                DBG((CVR_MJR, MOD_ANIM, "DESTROYED Tag[%x] notifyTag[0x%x] NotifyState[%d] direction[%d] panimObj[%x]\n", tag, notify->tag, notify->objState, direction, panimObj->tag));
            }
            else
            {
                DBG((CVR_MJR, MOD_ANIM, "DESTROYED Tag[%x] notifyTag[NULL]  direction[%d] panimObj[%x]\n", tag, notify, direction, panimObj->tag));
            }

            if((notify == NULL) || (notify->objState == AX_ANIM_STATE_STOPPED))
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
            }
            
            DBG((CVR_MJR, MOD_ANIM, "Destroyed the object Tag[0x%x] from parent\n", panimObj->tag));
            delete panimObj;
            panimObj = NULL;
        }
            break;
        
        default:
        {

        }
            break;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA NotifyParent Exit\n"));
}


AX_ERROR_CODE AXParallelAnimation::destroy()
{
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIM, "PA Destroy Enter\n"));
    AXSys::pfExclusiveLock();

    if(objState != AX_ANIM_STATE_DESTROYED)
    {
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
        errorCode = AX_OK;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA Destroy Exit\n"));

    return errorCode;
}

void AXParallelAnimation::sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    AX_BOOL validationStatus = AX_FALSE;

    DBG((CVR_API, MOD_ANIM, "PA SendToBack Enter\n"));

    AXSys::pfExclusiveLock();

    validationStatus = validate(childAnim);

    if(validationStatus == AX_TRUE)
    {
        AXAbstractAnimation *startAnimObj = NULL;
        AX_INT32 modifyZIndex = 0;

        startAnimObj = animList.front();
        modifyZIndex = startAnimObj->getZIndex();

        animList.remove(childAnim);
        animList.push_front(childAnim);

        *modifiedZIndex = modifyZIndex;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA SendToBack Exit\n"));
}

void AXParallelAnimation::bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    AX_BOOL validationStatus = AX_FALSE;

    DBG((CVR_API, MOD_ANIM, "PA BringToFront Enter\n"));
    
    AXSys::pfExclusiveLock();

    validationStatus = validate(childAnim);

    if(validationStatus == AX_TRUE)
    {
        AXAbstractAnimation *endAnimObj = NULL;
        AX_INT32 modifyZIndex = 0;

        endAnimObj = animList.back();
        modifyZIndex = endAnimObj->getZIndex();

        animList.remove(childAnim);
        animList.push_back(childAnim);

        *modifiedZIndex = modifyZIndex;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA BringToFront Exit\n"));
}


AX_BOOL AXParallelAnimation::isAnimatorInstanceAlreadyAssosiated()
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

void AXParallelAnimation::rearrangeAnimObj(ParallelAnimList *pAnimList, AXAbstractAnimation *animObj, AX_INT32 newZIndex)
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

void AXParallelAnimation::setZIndex(AXAbstractAnimation *animObj, AX_INT32 newZIndex)
{
    rearrangeAnimObj(&animList, animObj, newZIndex);
    rearrangeAnimObj(&newConfigList, animObj, newZIndex);
}

void AXParallelAnimation::setAnimatorInstance(AXAnimator *animatorObj)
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

AX_BOOL AXParallelAnimation::validate(AXAbstractAnimation *animObj)
{
    AX_BOOL returnStatus = AX_FALSE;

    if(animObj->parentAnimObj == this)
    {
        returnStatus = AX_TRUE; //TODO: Validate this change
    }

    return returnStatus;
}

void AXParallelAnimation::displayChildAnimationProperties()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj = NULL;

    listSize = animList.getSize();

    if(listSize == 0)
    {
        return;
    }

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        DBG((CVR_MJR, MOD_ANIM, "count:%d z-index:%d Tag:%x\n", count, animIterObj->getZIndex(), animIterObj->getUserTag()));
        count++;
    }
}

AX_UINT32 AXParallelAnimation::getDuration()
{
    return maxDuration;
}

void AXParallelAnimation::setClipArea(AXRect *clipArea)
{
    AXRect parentClip;
    AX_BOOL isIntersecting = AX_FALSE;
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj = NULL;

    DBG((CVR_API, MOD_ANIM, "PA SetClipArea Enter\n"));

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
        DBG((CVR_API, MOD_ANIM, "PA SetClipArea Exit\n"));
        return;
    }


    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        animIterObj->delegateClip();
        count++;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "PA SetClipArea Exit\n"));    
}

void AXParallelAnimation::delegateClip()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj = NULL;
    AX_BOOL isIntersecting = AX_FALSE;

    DBG((CVR_API, MOD_ANIM, "PA DelegateClip Enter\n"));

    listSize = animList.getSize();

    if(listSize == 0)
    {
        DBG((CVR_API, MOD_ANIM, "PA DelegateClip Exit\n"));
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
    DBG((CVR_API, MOD_ANIM, "PA DelegateClip Exit\n"));
}

AX_UINT32 AXParallelAnimation::calculateMaxDuration()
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
        duration = AX_MAX(animIterObj->getDuration(), duration);
        count++;
    }

    return duration;
}

AXAbstractAnimation* AXParallelAnimation::getParentNotificationObject()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;
    AX_UINT32 iterMaxDuration = 0;
    AXAbstractAnimation* notifyObj = NULL;

    listSize = animList.getSize();

    if(listSize == 0)
    {
        return 0;
    }

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        if(animIterObj->getDuration() >= iterMaxDuration)
        {
            iterMaxDuration = animIterObj->getDuration();
            notifyObj = animIterObj;
        }
        count++;
    }

    return notifyObj;
}

AXAbstractAnimation* AXParallelAnimation::getRevParentNotifObject()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;
    AX_UINT32 iterMaxDuration = 0xFFFFFFFF;
    AXAbstractAnimation* notifyObj = NULL;

    listSize = animList.getSize();

    if(listSize == 0)
    {
        return 0;
    }

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        if(animIterObj->getDuration() <= iterMaxDuration)
        {
            iterMaxDuration = animIterObj->getDuration();
            notifyObj = animIterObj;
        }
        count++;
    }

    return notifyObj;
}


AX_ERROR_CODE AXParallelAnimation::displayIntialFrame()
{
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj = NULL;

    DBG((CVR_API, MOD_ANIM, "PA DisplayInitialFrame Enter\n"));

    AXSys::pfExclusiveLock();

    listSize = animList.getSize();

    if(listSize == 0)
    {
        AXSys::pfExclusiveUnLock();
        DBG((CVR_API, MOD_ANIM, "PA DisplayInitialFrame Exit\n"));
        return AX_ERROR;
    }

    objState = AX_ANIM_STATE_ACTIVATED;

    while(count < listSize)
    {
        animIterObj = animList.getData(count);
        animIterObj->displayIntialFrame();
        count++;
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "PA DisplayInitialFrame Exit\n"));
    
    return AX_OK;
}

AX_BOOL AXParallelAnimation::isActive()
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

AXParallelAnimation::~AXParallelAnimation()
{
    DBG((CVR_API, MOD_ANIM, "PA Destructor Enter\n"));
    DBG((CVR_API, MOD_ANIM, "PA Destructor Exit\n"));
}

AX_ERROR_CODE AXParallelAnimation::reverse()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXAbstractAnimation *animIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;

    DBG((CVR_API, MOD_ANIM, "PA Reverse Enter\n"));

    AXSys::pfExclusiveLock();

    if((objState == AX_ANIM_STATE_STARTED) || (objState == AX_ANIM_STATE_STOPPED))
    {
        direction = (direction == AX_FORWARD) ? AX_REVERSE : AX_FORWARD; 
        revNotifyAnimObj = getRevParentNotifObject();
#ifdef AX_V3_DEBUG
         if(revNotifyAnimObj != NULL)   
            DBG((CVR_MJR, MOD_ANIM, "RevNotify[%x]\n", revNotifyAnimObj->tag));
#endif /*AX_V3_DEBUG*/
        listSize = animList.getSize();

        if(listSize == 0)
        {
            AXSys::pfExclusiveUnLock();
            DBG((CVR_API, MOD_ANIM, "PA Reverse Exit\n")); 
            return AX_ERROR;
        }

        while(count < listSize)
        {
            animIterObj = animList.getData(count);
            animIterObj->reverse();
            count++;
        }

        objState = AX_ANIM_STATE_STARTED;
        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "PA Reverse Exit\n"));    
    return errorCode;
}

AX_ERROR_CODE AXParallelAnimation::setTransitionAlpha(AX_UINT8 curAlpha)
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

AX_ERROR_CODE AXParallelAnimation::dispose()
{
    AX_ERROR_CODE errorCode = AX_OK;
    AX_INT32 listSize = 0, count = 0;
    AXAbstractAnimation *animIterObj;

    DBG((CVR_API, MOD_ANIM, "PA Dispose Enter\n"));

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

    DBG((CVR_API, MOD_ANIM, "PA Dispose Exit\n"));    
    return errorCode;
}

/*****************************************************************************
* Function Name :   AXParallelAnimation::terminate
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
AX_ERROR_CODE AXParallelAnimation::terminate(AXAbstractAnimation *pAnimObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AX_BOOL canDestroy = AX_FALSE;
    
    DBG((CVR_API, MOD_ANIM, " Enter\n"));

    if(AX_ANIM_STATE_DESTROYED != objState)
    {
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

                /*Remove the object from the list*/    
                animList.remove(pAnimObj);
                newConfigList.remove(pAnimObj);

                DBG((CVR_MJR, MOD_ANIM, " Tag[%x] pAnimObj[%x]\n", tag, pAnimObj->tag));
                /*Recalculate the duration and the notification object*/
                maxDuration = calculateMaxDuration();
                if(direction == AX_FORWARD)
                {
                    notifyAnimObj = getParentNotificationObject();
#ifdef AX_V3_DEBUG
                    if(notifyAnimObj != NULL)    
                        DBG((CVR_MJR, MOD_ANIM, " Tag[%x] NotifyTag[%x]\n", tag, notifyAnimObj->tag));
#endif /*AX_V3_DEBUG*/
                }
                else
                {
                    revNotifyAnimObj = getRevParentNotifObject();
#ifdef AX_V3_DEBUG
                    if(revNotifyAnimObj != NULL)    
                        DBG((CVR_MJR, MOD_ANIM, " Tag[%x] Reverse NotifyTag[%x]\n", tag, revNotifyAnimObj->tag));
#endif /*AX_V3_DEBUG*/
                }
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
        DBG((CVR_ERR, MOD_ANIM, " Invalid State\n"));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_ANIM, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_ANIM, " Exit errorCode[%d]\n", errorCode));
    return errorCode;
}

/*****************************************************************************
* Function Name : AXParallelAnimation::doTerminate
* Description   : Method to terminate the animation from the list.
*                   Which in turn clears the previously rendered frame and destroy its resources.
*                   This is called from the Refresh Context.
* Parameters    : Void
* Returns       : Void  
* Core Logic    : 1. It triggers the applyEffect and render() for an animation.
*                 2. The above functionality will be continued until list is empty.  
*****************************************************************************/
void AXParallelAnimation::doTerminate()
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
        DBG((CVR_MJR, MOD_ANIM, " Terminating Index[%d] ObjTag[%x] \n", count, animIterObj->tag));

        count++;
    }
    
    terminateList.clear();
}

