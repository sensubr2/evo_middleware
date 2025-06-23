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
*  Description	       :  Implementation for the base animation class.
*  File Name           :  axabstractanimation.cpp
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
#include "axabstractanimation.hpp"
#include "axanimatorstate.hpp"
#include "axtransitioncontroller.hpp"
#include "axanimator.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

AXAbstractAnimation::AXAbstractAnimation()
{
    ZIndex = 0;
    objState = AX_ANIM_STATE_INVALID;
    parentAnimObj = NULL;
    userInfo = NULL;
    markToRemove = AX_FALSE;
    modifiedClip = clipArea = AXSys::getAnimDestination().getInputRect(); 
    markToDestroy = AX_FALSE;
}

AX_ANIM_STATE AXAbstractAnimation::getState()
{
    return objState;
}

#ifdef ENABLE_UNIT_TEST_CASE
void AXAbstractAnimation::setState(AX_ANIM_STATE animState)
{
    objState = animState;
}
#endif /* ENABLE_UNIT_TEST_CASE */

AX_INT32 AXAbstractAnimation::getZIndex()
{
    return ZIndex;
}

void AXAbstractAnimation::freeResources()
{
    if((parentAnimObj == NULL) && (animator != NULL))
    {
        DBG((CVR_MJR, MOD_ANIM, "Set Animator NULL Tag[0x%x]\n", tag));
        markToDestroy = AX_TRUE;
        animator = NULL;
    }
}

void AXAbstractAnimation::setZIndex(AX_INT32 newZIndex)
{
    AXSys::pfExclusiveLock();

    if(parentAnimObj != NULL)
    {
        parentAnimObj->setZIndex(this, newZIndex);
    }
    else if (animator != NULL)
    {
         /*
         TODO: Need to check
         Modifed from AXAnimator::rearrange to animator->rearrange
         As the rearrange method is static, not able to use clientID inside this funciton
         */
        animator->rearrange(animator, newZIndex, AX_REARRANGE_THROUGH_SETZINDEX, &newZIndex);
    }
    this->ZIndex = newZIndex;

    AXSys::pfExclusiveUnLock();
}

AX_INT32 AXAbstractAnimation::getUserTag()
{
    return tag;
}

AXRect AXAbstractAnimation::getFinalClip()
{
    return modifiedClip;
}

AXRect AXAbstractAnimation::getClipArea()
{
    return clipArea;
}

void AXAbstractAnimation::setUserData(void* userInfo)
{
    this->userInfo = userInfo;
}

void* AXAbstractAnimation::getUserData()
{
    return userInfo;
}

void AXAbstractAnimation::setUserTag(AX_UINT32 tag)
{
    this->tag = tag;
}

AXAnimator* AXAbstractAnimation::getAnimatorInstance()
{
    return animator;
}

void AXAbstractAnimation::sendToBack()
{
    AX_INT32 modifiedZIndex = 0;
    AXSys::pfExclusiveLock();

    if(parentAnimObj != NULL)
    {
        parentAnimObj->sendToBack(this, &modifiedZIndex);
    }
    else if(animator != NULL)
    {
         /*
         TODO: Need to check
         Modifed from AXAnimator::rearrange to animator->rearrange
         As the rearrange method is static, not able to use clientID inside this funciton
         */
        animator->rearrange(animator, 0, AX_REARRANGE_THROUGH_SENDTOBACK, &modifiedZIndex);
    }

    this->ZIndex = modifiedZIndex;

    AXSys::pfExclusiveUnLock();
}

void AXAbstractAnimation::bringToFront()
{
    AX_INT32 modifiedZIndex = 0;
    AXSys::pfExclusiveLock();

    if(parentAnimObj != NULL)
    {
        parentAnimObj->bringToFront(this, &modifiedZIndex);
    }
    else if(animator != NULL)
    {
        /*
         TODO: Need to check
         Modifed from AXAnimator::rearrange to animator->rearrange
         As the rearrange method is static, not able to use clientID inside this funciton
         */
        animator->rearrange(animator, 0, AX_REARRANGE_THROUGH_BRINGTOFRONT, &modifiedZIndex);
    }

    this->ZIndex = modifiedZIndex;

    AXSys::pfExclusiveUnLock();
}

AX_ERROR_CODE AXAbstractAnimation::reverse()
{
    /*Do Nothing*/
    return AX_OK;
}

AX_ERROR_CODE AXAbstractAnimation::setTransitionAlpha(AX_UINT8 curAlpha)
{
    /*Do Nothing*/
    return AX_OK;
}


void AXAbstractAnimation::reset()
{
    parentAnimObj = NULL;
    animator = NULL;
    setClipArea(&clipArea);
    /*Reset the anim state to configure so that it can be added again*/
    objState = AX_ANIM_STATE_CONFIGURED;
}

AX_BOOL AXAbstractAnimation::getMarktoDestroyFlag()
{
    return markToDestroy;
}

AXAbstractAnimation::~AXAbstractAnimation()
{
    DBG((CVR_API, MOD_ANIM, "Destructor Enter\n"));
    DBG((CVR_FRQ, MOD_ANIM, "Destructor Tag[0x%x]\n", tag));
    DBG((CVR_API, MOD_ANIM, "Destructor Exit\n"));
}


