/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form ordisclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  animagik
*  Task/Module Name    :  animagik
*  Description	       :  controlling the animations
*  File Name           :  axanimator.cpp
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
#include "axabstractanimation.hpp"
#include "axanimatorstate.hpp"
#include "axtransitioncontroller.hpp"
#include "axanimator.hpp"
#include "dynamicarray.hpp"
#include "axrenderlist.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

extern "C" void PDdbg_msg(const char *msg, ...);

AXAnimator::AXAnimator(AXClient *client, AXAbstractAnimation *animObj)
{
    AXSys::pfExclusiveLock();

    objState = AX_ANIMATOR_STATE_CREATED;
    this->animObj = animObj;

    this->client = client;
    this->client->getRenderView()->addToAnimatorList(this);
    this->animObj->setAnimatorInstance(this);
    isTransitionStarted = AX_FALSE;
    userTran = AX_FALSE;
    killAnimator = AX_FALSE;

    AXSys::pfExclusiveUnLock();

    /*TODO: Need to raise a exception ??*/
}

AXAbstractAnimation *AXAnimator::getAnimationObj()
{
    return animObj;
}

AX_ERROR_CODE AXAnimator::start()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();

    if(this->animObj != NULL)
    {
#ifdef AX_DEBUG_PRINT_CHILD
        printChildZIndex();
#endif /* AX_DEBUG_PRINT_CHILD */
        objState = AX_ANIMATOR_STATE_RUNNING;
            
        if(isTransitionStarted == AX_TRUE)
        {
            animObj->setTransitionAlpha(0xFF);
        }
        
        errorCode = this->animObj->start();
        userTran = AX_FALSE;
    }
    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXAnimator::stop()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    if(this->animObj != NULL)
    {
        errorCode = this->animObj->stop();
    }
    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXAnimator::restart()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();
    if((this->animObj != NULL) && (objState == AX_ANIMATOR_STATE_RUNNING))
    {
		currentOSTime = AXSys::pfOSTime(); 
        errorCode = this->animObj->restart();
    }
    userTran = AX_FALSE;
    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXAnimator::hide()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();
    if(this->animObj != NULL)
    {
        errorCode = this->animObj->hide();
    }

    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXAnimator::show()
{

    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();
    if(this->animObj != NULL)
    {
        errorCode = this->animObj->show();
    }

    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXAnimator::pause()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();

    if(this->animObj != NULL)
    {
        errorCode = this->animObj->pause();
    }
    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXAnimator::resume()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();
    if(this->animObj != NULL)
    {
        errorCode = this->animObj->resume();
    }
    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXAnimator::destroy()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();

    objState = AX_ANIMATOR_STATE_DESTROYED;

    if(this->animObj != NULL)
    {
        errorCode = this->animObj->destroy();
    }
    
    killAnimator = AX_TRUE;
    userTran = AX_FALSE;
    errorCode = AX_OK;
    AXSys::pfExclusiveUnLock();

    return errorCode;
}

AX_ERROR_CODE AXAnimator::terminateAnimation(AXAbstractAnimation *pAnimObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_ANIMATOR, " Enter\n"));
    AXSys::pfExclusiveLock();

    DBG((CVR_FRQ, MOD_ANIMATOR, " Animator State[%d] \n", objState));
    
    if( (objState != AX_ANIMATOR_STATE_DESTROYED) && (pAnimObj != NULL))
    {
        /*Destroying the animation object in the same player reference*/
        if(pAnimObj->animator == this)
        {
            DBG((CVR_FRQ, MOD_ANIMATOR, " AnimAnimator[%p] This[%p] AnimTag[%x]\n", pAnimObj->animator, this, pAnimObj->tag));

            /*Parent is avaiable for this object, so destroy the object from the parent*/
            if(pAnimObj->parentAnimObj != NULL)
            {
                DBG((CVR_FRQ, MOD_ANIMATOR, " Destroy Parent AnimObj Instance\n"));
                errorCode = pAnimObj->parentAnimObj->terminate(pAnimObj);
                killAnimator = AX_FALSE;
            }
            /*It is the root object in the animator so mark the animation for destroy in the consiquent refresh cycles*/
            else if(pAnimObj == this->animObj)
            {
                DBG((CVR_FRQ, MOD_ANIMATOR, " Destroy AnimObj Instance\n"));
                errorCode = pAnimObj->destroy();
                killAnimator = AX_FALSE;
            }
            else
            {
                DBG((CVR_ERR, MOD_ANIMATOR, " Invalid Obj Tag[%x] ParentObj[%p]\n", pAnimObj->tag, pAnimObj->parentAnimObj));
            }
        }
        else
        {
            DBG((CVR_ERR, MOD_ANIMATOR, " Invalid param AnimAnimator[%p] This[%p]\n", pAnimObj->animator, this));
        }
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_ANIMATOR, " ObjState[%d] pAnimObj[%p]\n", objState, pAnimObj));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_ANIMATOR, " ErrorCode[%d]\n", errorCode));
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIMATOR, " Exit errorCode=0x%X\n", errorCode));
    return errorCode;
}

void AXAnimator::rearrange(AXAnimator *animatorObj, AX_INT32 newZOrderIndex, AXRearrangeAnimator flag, AX_INT32 *modifiedZIndex)
{
    AX_UINT32 listSize = 0, count = 0;
    AXAnimatorList *animatorList = NULL;
    AXAnimator *animatorIterObj = NULL,
                *animatorFrontIterObj = NULL,
                *animatorBackIterObj = NULL;

    AXSys::pfExclusiveLock();

    animatorList = client->getRenderView()->animatorList;

    listSize = animatorList->getSize();

    if(listSize == 0)
    {
        AXSys::pfExclusiveUnLock();
        return;
    }
	else if (listSize == 1)
	{
		*modifiedZIndex = newZOrderIndex;
		AXSys::pfExclusiveUnLock();
		return;
	}

    animatorList->remove(animatorObj);

    listSize = animatorList->getSize();

    switch(flag)
    {
        case AX_REARRANGE_THROUGH_SETZINDEX:
        {
            animatorFrontIterObj = animatorList->front();
            animatorBackIterObj = animatorList->back();

            if(animatorFrontIterObj->getAnimationObj()->getZIndex() >= newZOrderIndex)
            {
                animatorList->push_front(animatorObj);
            }
            else if(animatorBackIterObj->getAnimationObj()->getZIndex() <= newZOrderIndex)
            {
                animatorList->push_back(animatorObj);
            }
            else
            {
                while(count < listSize)
                {
                    animatorIterObj = animatorList->getData(count);

                    if(animatorIterObj->getAnimationObj()->getZIndex() <= newZOrderIndex)
                    {
                        count++;
                        continue;
                    }
                    break;
                }
                animatorList->add(count, animatorObj);
            }

            *modifiedZIndex = newZOrderIndex;
        }
        break;

        case AX_REARRANGE_THROUGH_SENDTOBACK:
        {
            AX_INT32 modifyZIndex = 0;
            AXAnimator *tempObj = NULL;

            tempObj = animatorList->front();
            modifyZIndex = tempObj->getAnimationObj()->getZIndex();

            animatorList->push_front(animatorObj);

            *modifiedZIndex = modifyZIndex;
        }
        break;

        case AX_REARRANGE_THROUGH_BRINGTOFRONT:
        {
            AX_INT32 modifyZIndex = 0;
            AXAnimator* tempObj = NULL;

            tempObj = animatorList->back();
            modifyZIndex = tempObj->getAnimationObj()->getZIndex();

            animatorList->push_back(animatorObj);


            *modifiedZIndex = modifyZIndex;
        }
        break;
    }

    AXSys::pfExclusiveUnLock();
}

AX_ERROR_CODE AXAnimator::displayIntialFrame()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();
    if(this->animObj != NULL)
    {
        errorCode = this->animObj->displayIntialFrame();
        userTran = AX_FALSE;
    }
    AXSys::pfExclusiveUnLock();
    return errorCode;
}

#ifdef AX_DEBUG_PRINT_CHILD
AX_ERROR_CODE AXAnimator::printChildZIndex()
{
    AXAnimatorList *animatorList = NULL;
    AX_UINT32 listSize = 0, loopCount = 0;
    AXAnimator *animatorIterObj;

    AXSys::pfExclusiveLock();

    animatorList = client->getRenderView()->animatorList;

    listSize = animatorList->getSize();

    while(loopCount < listSize)
    {
        animatorIterObj = animatorList->getData(loopCount);

        if( animatorIterObj->getAnimationObj()->getMarktoDestroyFlag() != AX_TRUE)
        {
            DBG((CVR_MJR, MOD_ANIMATOR, "Cnt = %d Tag: %d \n", loopCount, animatorIterObj->getAnimationObj()->getUserTag()));
        }
        
        loopCount++;
    }

    AXSys::pfExclusiveUnLock();
    return AX_OK;
}
#endif /* AX_DEBUG_PRINT_CHILD */

AXAnimator::~AXAnimator()
{

}

AXClient *AXAnimator::getClient()
{
    return client;
}


AX_ERROR_CODE AXAnimator::reverse()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();

    if(animObj != NULL)
    {
        errorCode = animObj->reverse();
    }
    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXAnimator::doTransitionEffect(AX_INT32 duration, AX_UINT8 startAlpha, AX_UINT8 endAlpha)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();

    if(animObj != NULL)
    {
        isTransitionStarted = AX_TRUE;
        userTran = AX_TRUE;

        transitionDuration = duration;
        transitionStartAlpha = startAlpha;
        transitionEndAlpha = endAlpha;
        transCtrlr.setDuration(duration);
        errorCode = AX_OK;
    }
    AXSys::pfExclusiveUnLock();
    return errorCode;
}

AX_ERROR_CODE AXAnimator::applyTransEffect()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXSys::pfExclusiveLock();

    if((animObj != NULL) && (isTransitionStarted == AX_TRUE))
    {
        AX_INT32 alphaRange = 0;
        AX_INT32 currentAlpha = 0;
        AX_UINT32 curTime = 0;


        curTime = transCtrlr.getCurrentProgressionTime(this);

        alphaRange = transitionEndAlpha - transitionStartAlpha;

        //PDdbg_msg("Cur Time: %d transitionStartAlpha: %d transitionEndAlpha:%d alphaRange:%d\n", curTime, transitionStartAlpha, transitionEndAlpha, alphaRange);

        if ((curTime == 0))
        {
            currentAlpha = transitionStartAlpha; // initial time return start params or for still effect
        }
        else if (curTime >= transitionDuration)
        {
            currentAlpha = transitionEndAlpha; // final time return end params
        }
        else // nothing above works so compute
        {
            AX_INT32 animDuration = transitionDuration;

            currentAlpha = (transitionStartAlpha * animDuration + (alphaRange * curTime)) / animDuration;
        }
        
        /* fill the application current frame properties with effect current params */
        animObj->setTransitionAlpha((AX_UINT8) currentAlpha);//(currentFrameProp->alpha * currentAlpha)/alphaRange;
        errorCode = AX_OK;
    }
    else if(userTran == AX_TRUE)
    {
        animObj->setTransitionAlpha(transitionEndAlpha);
    }
    AXSys::pfExclusiveUnLock();
    return errorCode;

}

void AXAnimator::setAnimTransitionEnd()
{
    isTransitionStarted = AX_FALSE;
}

void AXAnimator::setCurrentOSTime(AX_TIME time)
{
	currentOSTime = time;
}

AX_TIME AXAnimator::getCurrentOSTime()
{
	return currentOSTime;
}

AX_BOOL AXAnimator::getKillFlag()
{
    return killAnimator;
}

#ifdef ENABLE_UNIT_TEST_CASE
void AXAnimator::setAnimObj(AXAbstractAnimation *panimObj)
{
    animObj = panimObj;
}
#endif /* ENABLE_UNIT_TEST_CASE */

