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
 *  Description         :  Implementation for basic animation
 *  File Name           :  AXBasicAnimation.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/

#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "axinterpolator.hpp"
#include "nativeanimobject.hpp"
#include "axaniminterface.h"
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
#include "axutil.hpp"
#include "axhost.hpp"
#include "axsys.hpp"
#include "ax3dtype.hpp"
#include "ax3dsys.hpp"
#include "ax3dabsanimcfg.hpp"
#include "ax3dbasicanim.hpp"
#include "ax3drender.hpp"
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
static AX_UINT32 threeDAnimTag = 0x0800; 

#define ASSIGN_AND_INCREMENT_3DBASIC_ANIM_COUNTER tag = threeDAnimTag; threeDAnimTag++;                                                                                                                    
#else
#define ASSIGN_AND_INCREMENT_3DBASIC_ANIM_COUNTER 
#endif /* AX_V3_DEBUG */

AX3DBasicAnimation::AX3DBasicAnimation()
{
    DBG((CVR_API, MOD_ANIM, "3DBA Constructor Enter\n"));
    newConfigStartFromCurrentFrame = AX_FALSE;
    animator = NULL;
    isVisible = AX_TRUE;
    isNewConfigAdded = AX_FALSE;
    parentAnimObj = NULL;
    ASSIGN_AND_INCREMENT_3DBASIC_ANIM_COUNTER;
    DBG((CVR_API, MOD_ANIM, "3DBA Constructor Exit\n"));
}

AX_ERROR_CODE AX3DBasicAnimation::configure(AX3DSceneAnimCfg config)
{
    DBG((CVR_API, MOD_ANIM, "3DBA Configure Enter\n"));
    AXSys::pfExclusiveLock();
   
    currentConfig = config;
    objState = AX_ANIM_STATE_CONFIGURED;

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "3DBA Configure Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AX3DBasicAnimation::reconfigure(AX3DSceneAnimCfg pnewConfig, AX_BOOL startFromCurrentFrame)
{
    DBG((CVR_API, MOD_ANIM, "3DBA ReConfigure Enter\n"));
    AXSys::pfExclusiveLock();
    
    //[PU COMMENT] TODO: Call 3D Host Interface
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "3DBA ReConfigure Exit\n"));
    return AX_ERROR;
}

AX_ERROR_CODE AX3DBasicAnimation::start()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "3DBA User Start Enter\n"));

    AXSys::pfExclusiveLock();

    errorCode = start(parentAnimObj);

    if(errorCode != AX_OK)
    {
        DBG((CVR_MJR, MOD_ANIM, "AX3DBasicAnimation::start() : Invalid objState "));
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "3DBA User Start Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX3DBasicAnimation::start(AXAbstractAnimation *parentAnimation)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "3DBA Internal Start Enter\n"));

    if ((objState == AX_ANIM_STATE_CONFIGURED)
                || (objState == AX_ANIM_STATE_ACTIVATED)
                || (objState == AX_ANIM_STATE_STOPPED))
    {
        objState = AX_ANIM_STATE_STARTED;

        if(AX3DSys::pfConfigure3DAnimation != NULL)
        {
            AX_3D_ANIMATION_CONFIGURATION configToPass = { 0 };

            configToPass.sceneHandle = currentConfig.sceneHandle;
            configToPass.startTime = currentConfig.startTime;
            configToPass.endTime = currentConfig.endTime;
            configToPass.loopCount = currentConfig.loopCount;
            configToPass.loopPlayMode = currentConfig.loopPlayMode;
            configToPass.srcTexMapList = currentConfig.srcTexMapList;
            
            AX3DSys::pfConfigure3DAnimation(this, configToPass);
        }        

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    DBG((CVR_API, MOD_ANIM, "3DBA Internal Start Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AX3DBasicAnimation::restart( AXAbstractAnimation *parentAnimation)
{
    DBG((CVR_API, MOD_ANIM, "3DBA Internal Restart Enter\n"));
    DBG((CVR_API, MOD_ANIM, "3DBA Internal Restart Exit\n"));

    return AX_ERROR;
}

AX_ERROR_CODE AX3DBasicAnimation::stop()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "3DBA Stop Enter\n"));
    
    AXSys::pfExclusiveLock();

    if ((objState == AX_ANIM_STATE_STARTED) || (objState == AX_ANIM_STATE_PAUSED))
    {
        objState = AX_ANIM_STATE_STOPPED;

        if(AX3DSys::pfStop3DAnimation != NULL)
        {
            AX3DSys::pfStop3DAnimation(currentConfig.sceneHandle);
        }        

        if(parentAnimObj != NULL)
        {
            parentAnimObj->notifyParent(this, &objState);
        }
        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();

    DBG((CVR_API, MOD_ANIM, "3DBA Stop Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AX3DBasicAnimation::pause()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "3DBA Pause Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_STARTED)
    {
       //[PU COMMENT] TODO: Call 3D Host Interface
        objState = AX_ANIM_STATE_PAUSED;

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "3DBA Pause Exit\n"));

    return errorCode;
}

AX_ERROR_CODE AX3DBasicAnimation::resume()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "3DBA Resume Enter\n"));

    AXSys::pfExclusiveLock();

    if(objState == AX_ANIM_STATE_PAUSED)
    {
        objState = AX_ANIM_STATE_STARTED;
       //[PU COMMENT] TODO: Call 3D Host Interface
        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "3DBA Resume Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AX3DBasicAnimation::show()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "3DBA Show Enter\n"));

    AXSys::pfExclusiveLock();

    if((objState != AX_ANIM_STATE_DESTROYED) && (isVisible != AX_TRUE))
    {
        DBG((CVR_MJR, MOD_ANIM, "Show Animation Userdata[%d]\n", tag));
        isVisible = AX_TRUE;

        if(AX3DSys::pfShow3DAnimation != NULL)
        {
            AX3DSys::pfShow3DAnimation(currentConfig.sceneHandle);
        }    
        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }
    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "3DBA Show Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AX3DBasicAnimation::hide()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "3DBA Hide Enter\n"));

    AXSys::pfExclusiveLock();

    if((objState != AX_ANIM_STATE_DESTROYED) && (isVisible != AX_FALSE))
    {
        isVisible = AX_FALSE;

        if(AX3DSys::pfHide3DAnimation != NULL)
        {
            AX3DSys::pfHide3DAnimation(currentConfig.sceneHandle);
        }        

        DBG((CVR_MJR, MOD_ANIM, "Hidden Animation Userdata[%d]\n", tag));

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_INVALID_STATE;
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "3DBA Hide Exit\n"));
    
    return errorCode;
}

AX_ERROR_CODE AX3DBasicAnimation::applyEffect()
{
    DBG((CVR_API, MOD_ANIM, "3DBA ApplyEffect Enter\n"));
    switch(objState)
    {
        case AX_ANIM_STATE_DESTROYED:
        { 
            /*Object is in zombie state*/
            animator->getClient()->setAnimDirty();
        }
        break;
    }
    DBG((CVR_API, MOD_ANIM, "3DBA ApplyEffect Exit\n"));

    return AX_OK;
}

AX_ERROR_CODE AX3DBasicAnimation::render(AX_IMAGE_HANDLE planeToRender)
{
    DBG((CVR_API, MOD_ANIM, "3DBA Render Enter\n"));
    switch(objState)
    {
        case AX_ANIM_STATE_DESTROYED:
        {
            /* Notify the callback method when the animation status changes */
            if (AXSys::pfAnimationStatusUpdate != NULL)
            {
                (AXSys::pfAnimationStatusUpdate)(this, AX_ANIM_STATE_DESTROYED, AX_FALSE);
            }
            freeResources();

            markToDestroy = AX_TRUE;

            objState = AX_ANIM_STATE_INVALID;            
        }
        break;
    }
    DBG((CVR_API, MOD_ANIM, "3DBA Render Exit\n"));

    return AX_OK;
}

AX3DAbsAnimCfg AX3DBasicAnimation::getAnimationConfig()
{
    return currentConfig;
}

AX_ERROR_CODE AX3DBasicAnimation::destroy()
{
    DBG((CVR_API, MOD_ANIM, "3DBA Destroy Enter\n"));
    
    AXSys::pfExclusiveLock();

    objState = AX_ANIM_STATE_DESTROYED;
    if(AX3DSys::pfDestroy3DAnimation != NULL)
    {
        AX3DSys::pfDestroy3DAnimation(currentConfig.sceneHandle);
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "3DBA Destroy Exit\n"));
    
    return AX_OK;
}

AX_BOOL AX3DBasicAnimation::isAnimatorInstanceAlreadyAssosiated()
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

void AX3DBasicAnimation::sendToBack(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    /*Do nothing*/
}

void AX3DBasicAnimation::bringToFront(AXAbstractAnimation *childAnim, AX_INT32 *modifiedZIndex)
{
    /*Do nothing*/
}

void AX3DBasicAnimation::notifyParent(AXAbstractAnimation *animObj, AX_ANIM_STATE * state)
{
    return;
}

void AX3DBasicAnimation::setZIndex(AXAbstractAnimation *animObj, AX_INT32 zOrderIndex)
{
    /*Do Nothing*/
}

void AX3DBasicAnimation::setAnimatorInstance(AXAnimator *animatorObj)
{
    animator = animatorObj;
}

AX_UINT32 AX3DBasicAnimation::getDuration()
{
    return 0;
}

AX_ERROR_CODE AX3DBasicAnimation::dispose()
{
    DBG((CVR_API, MOD_ANIM, "3DBA Dispose Enter\n"));
    DBG((CVR_API, MOD_ANIM, "3DBA Dispose Exit\n"));

    return AX_OK;
}


void AX3DBasicAnimation::setClipArea(AXRect *clipArea)
{
    DBG((CVR_API, MOD_ANIM, "3DBA SetClipArea Enter\n"));
    DBG((CVR_API, MOD_ANIM, "3DBA SetClipArea Exit\n"));
}

void AX3DBasicAnimation::delegateClip()
{
    DBG((CVR_API, MOD_ANIM, "3DBA DelegateClip Enter\n"));
    DBG((CVR_API, MOD_ANIM, "3DBA DelegateClip Exit\n"));
}

AX_ERROR_CODE AX3DBasicAnimation::displayIntialFrame()
{
    AX_ERROR_CODE returnCode = AX_INVALID_STATE;
    DBG((CVR_API, MOD_ANIM, "3DBA DisplayInitialFrame Enter\n"));

    if(AX_ANIM_STATE_CONFIGURED == objState)
    {
        AXSys::pfExclusiveLock();

        objState = AX_ANIM_STATE_ACTIVATED;
        //[PU COMMENT] TODO: Call 3D Host Interface
        AXSys::pfExclusiveUnLock();
    }
    DBG((CVR_API, MOD_ANIM, "3DBA DisplayInitialFrame Exit\n"));

    return returnCode;
}

AX_BOOL AX3DBasicAnimation::isActive()
{
    AX_BOOL activeStatus = AX_FALSE;

    AXSys::pfExclusiveLock();

    activeStatus = AX_TRUE;
    
    AXSys::pfExclusiveUnLock();

    return activeStatus;
}

AX_ERROR_CODE AX3DBasicAnimation::restart()
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    DBG((CVR_API, MOD_ANIM, "3DBA User Restart Enter\n"));

    AXSys::pfExclusiveLock();

    errorCode = restart(parentAnimObj);

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "3DBA User Restart Exit\n"));

    return errorCode;
}

void AX3DBasicAnimation::callbackFromHost(AX_ANIM_STATE animState)
{    
    DBG((CVR_API, MOD_ANIM, "3DBA CallbackFromHost Enter\n"));

    AXSys::pfExclusiveLock();
    objState = animState;

    /* Notify the callback method when the animation status changes */
    if (AXSys::pfAnimationStatusUpdate != NULL)
    {
        DBG((CVR_MJR, MOD_ANIM, "User Notification ObjState[%d] Tag[0x%x]\n", objState, tag));
        (AXSys::pfAnimationStatusUpdate)(this, objState, AX_FALSE);
    }

    if(parentAnimObj != NULL)
    {
        DBG((CVR_MJR, MOD_ANIM, "Parent Notification ObjState[%d] Tag[0x%x]\n", objState, tag));
        parentAnimObj->notifyParent(this, &objState);
    }

    AXSys::pfExclusiveUnLock();
    DBG((CVR_API, MOD_ANIM, "3DBA CallbackFromHost Exit\n"));
}

AX3DBasicAnimation::~AX3DBasicAnimation()
{
    DBG((CVR_API, MOD_ANIM, "3DBA Destructor Enter\n"));
    DBG((CVR_API, MOD_ANIM, "3DBA Destructor Exit\n"));
}

void AX3DBasicAnimation::doClearFrame()
{
    reset();
}

AX_ERROR_CODE AX3DBasicAnimation::terminate(AXAbstractAnimation *pAnimObj)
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


