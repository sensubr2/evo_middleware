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
 *  Description         :  Class represents the implementation for computing and rendering.
 *  File Name           :  axrender.cpp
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
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "aximage.hpp"
#include "dynamicarray.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "axbasicanimation.hpp"
#include "axabstracteffect.hpp"
#include "axanimatorstate.hpp"
#include "axanimator.hpp"
#include "axutil.hpp"
#include "axhost.hpp"
#include "axrenderlist.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"
#include "axhostinterface.h"


AX_UINT32 AXRenderView::getCurrentOSTime()
{
    return curOSTime;
}

AXRenderView::AXRenderView(AXClient *client)
{
    clientContext = client;
    animatorList = new AXAnimatorList();
    curOSTime = 0;
}

AX_ERROR_CODE AXRenderView::addToAnimatorList(AXAnimator *playerObj)
{
    AX_INT32 listSize = 0, count = 0;
    AXAnimator *animatorIterObj = NULL;
    AXAbstractAnimation *argAnimObj = NULL,
                        *animIterObj = NULL;
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    if((playerObj == NULL) && (playerObj->getAnimationObj()->getMarktoDestroyFlag() == AX_TRUE))
    {
        return errorCode;
    }
    
    listSize = animatorList->getSize();

    if(listSize == 0)
    {
        DBG((CVR_MJR, MOD_ANIM, " CNT:0 configTag[%x] \n", playerObj->getAnimationObj()->tag));

        animatorList->push_back(playerObj);
    }
    else
    {
        AX_INT32 argZIndex = 0;
        
        argAnimObj = playerObj->getAnimationObj();
        argZIndex = argAnimObj->getZIndex();
        
        while(count < listSize)
        {
            animatorIterObj = animatorList->getData(count);
            animIterObj = animatorIterObj->getAnimationObj();
        /*
             * Scenario where the animation has been deleted in apptask, 
             * but refresh task has not been triggered to clean it up
             */
            if((animIterObj->getMarktoDestroyFlag() != AX_TRUE) && (animIterObj->getZIndex() > argZIndex))
            {
                break;
            }
            count++;
        }
        DBG((CVR_MJR, MOD_ANIM, " CNT:%d configTag[%x] \n", count, playerObj->getAnimationObj()->tag));
        animatorList->add(count, playerObj);
    }
    errorCode = AX_OK;

    return errorCode;
}

AX_ERROR_CODE AXRenderView::clearPlane()
{
    AXSys *initInfo = clientContext->axSys;
    AXImage destDefaultPlane = initInfo->getAnimDestination();
    AXSys::pfExclusiveLock();

    AXRect prevClearRect(clientContext->getCurrentDirtyRect());

    initInfo->getHostRender()->clearAnimPlane(&destDefaultPlane, &prevClearRect,
                                            initInfo->isClearAnimBufRequired());

    AXSys::pfExclusiveUnLock();
    return AX_OK;
}

AX_ERROR_CODE AXRenderView::displayRenderList(AX_IMAGE_HANDLE planeToRender)
{
    AXAnimator* animatorIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AXSys *initInfo = clientContext->axSys;

    AXSys::pfExclusiveLock();

    if(animatorList != NULL)
    {
        listSize = animatorList->getSize();
        if(listSize != 0)
        {
            while(count < listSize)
            {
                animatorIterObj = animatorList->getData(count);
                if( animatorIterObj->getAnimationObj()->getMarktoDestroyFlag() != AX_TRUE)
                {
                    animatorIterObj->getAnimationObj()->render(planeToRender);
                }
                count++;
            }
        }
    }
    AXSys::pfExclusiveUnLock();
    return AX_OK;
}

AX_ERROR_CODE AXRenderView::computeRenderList()
{
    AXAnimator* animatorIterObj = NULL;
    AX_INT32 listSize = 0, count = 0;
    AXRect tempRect;
    AX_BOOL isActiveAnim = AX_FALSE;

    AXSys::pfExclusiveLock();

    if(animatorList != NULL)
    {
        listSize = animatorList->getSize();
        if(listSize != 0)
        {
            while(count < listSize)
            {
                animatorIterObj = animatorList->getData(count);
                
                if((animatorIterObj->getAnimationObj()->getMarktoDestroyFlag() == AX_TRUE) 
                                && (animatorIterObj->getKillFlag() == AX_TRUE))
                {
                    AXAbstractAnimation * iterObj = animatorIterObj->getAnimationObj();

                    /*Remove the object from the list before destroying it*/
                    animatorList->remove(animatorIterObj);

                    /*Destroy the animation object */
                    DBG((CVR_MJR, MOD_ANIM, "Object Destroyed Tag[%d]\n", iterObj->tag));        
                    delete iterObj;
                    iterObj = NULL;

                    DBG((CVR_MJR, MOD_ANIM, "Animator(Player) Destroyed Tag[%p]\n", animatorIterObj)); 
                    /*Destroy the Player(Animator) object */
                    delete animatorIterObj;
                    animatorIterObj = NULL;
                    
                    listSize = animatorList->getSize();
                    count = 0;
                }
                else
                {
                    count++;
                }
            }

            clientContext->setCurrentDirtyRect(tempRect);

            curOSTime = AXSys::pfOSTime();

            count = 0;
            while(count < listSize)
            {
                animatorIterObj = animatorList->getData(count);
                if(animatorIterObj->getAnimationObj()->getMarktoDestroyFlag() != AX_TRUE)
                {
                    animatorIterObj->getAnimationObj()->applyEffect();
                }
                animatorIterObj->applyTransEffect();
                count++;
            }

            tempRect = clientContext->getCurrentDirtyRect();

            AXRect prevRect(clientContext->getPrevDirtyRect());

            AXUtil::updateDirtyRect(this, &prevRect);
            clientContext->setPrevDirtyRect(tempRect);
        }
    }

    AXSys::pfExclusiveUnLock();
    return AX_OK;
}

AXRenderView::~AXRenderView()
{
    curOSTime = 0;
    clientContext = NULL;
    delete animatorList;
    animatorList = NULL;    
}

AXClient *AXRenderView::getClientContext()
{
    return clientContext;
}

