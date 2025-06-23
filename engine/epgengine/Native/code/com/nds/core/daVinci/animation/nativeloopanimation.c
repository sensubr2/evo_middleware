/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Delay Animation                                     *
*  File Name           :  nativedelayedanimation.cpp                          *
*  Author              :  Vamsi Krishna Palla                                 *
*  Originated          :                                                      *
*  Description         :  Interface to deal with Delay Aanimation module      *
*                      :                                                      *
*******************************************************************************/
/*****************************************************Includes********************************************/

/* System common headers */
#include "stdio.h"
#include "stdlib.h"
#include <string.h>
#include "type.h"
#include "device.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"


/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "startup.h"
#endif
//#include "jni.h"
#include "natutil.h"
#include "nds_comm.h"


#include "api_ieng.h"
#include "api_dvci.h"
#include "apiinit.h"
#include "davinciapi.h"
#include "natdavinci.h"


#include "axtype.h"
#include "axcompositetype.hpp"
#include "axaniminterface.h"
#include "nativeanimatorimpl.h"
#include "applog.h"

/***********************************/
/*********DelayedAnimation**********/
/***********************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_LoopAnimation_natConfigure(NatEnv *env , jobject jthis, jobject janimObj, jint jloopCnt)
{
    jint status = JNI_ERROR;

    if((jthis != 0) && (janimObj != 0))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jloopAnim = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, janimObj);

        if((jAbstractAnimation != NULL) && (jloopAnim != NULL))
        {

            JNI_ANIMATION *jniLoopAnim = (JNI_ANIMATION *) NAT_GET_INT(env, jloopAnim, nativeUserData);


            JNI_ANIMATION *jniAbstractAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            if((jniLoopAnim != NULL) && (jniAbstractAnimation != NULL))
            {
                AX_LOOP_ANIMATION loopAnimObj = (AX_LOOP_ANIMATION)jniLoopAnim->nativeabstractanimationObj;
                AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jniAbstractAnimation->nativeabstractanimationObj;

                status = AX_ConfigureLoopAnimation(loopAnimObj, axAbstractAnimation, jloopCnt);
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natConfigure():deserialiseBasiAnimationConfiguration failed!!! status - %X, jniLoopAnim[%X], jniAbstractAnimation[%X]",
                    (int)jniLoopAnim, (int)jniAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:DelayedAnimation:natConfigure():1 Failed!!! jAbstractAnimation[%X]\n", (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:DelayedAnimation:natConfigure():2 Failed!!! jthis[%X], janimObj[%X]\n",(int)jthis, (int)janimObj));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:DelayedAnimation:natConfigure(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_LoopAnimation_natCreate(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != 0)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULL)
        {
            AX_LOOP_ANIMATION axLoopAnim = NULL;

            AX_CreateLoopAnimation(&axLoopAnim);

            if(axLoopAnim != NULL)
            {
                JNI_ANIMATION *jniAnimation = (JNI_ANIMATION *)APIMalloc(sizeof(JNI_ANIMATION));

                if(jniAnimation != NULL)
                {
                    memset(jniAnimation, 0 , sizeof(JNI_ANIMATION));
                    jthis = NAT_SET_PERSIST_OBJECT(env, jthis);
                    jniAnimation->javaabstractanimationObj = (int)jthis;
                    jniAnimation->nativeabstractanimationObj = (int)axLoopAnim;
					jniAnimation->isAnimationDestroyed = NAT_FALSE;					

                    NAT_SET_INT(env,jAbstractAnimation, nativeUserData,(int)jniAnimation);

                    AX_SetAnimUserData(axLoopAnim, jniAnimation);
                    status = JNI_OK;
                }
            }

        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:DelayedAnimation:natCreate():1 Failed!!! jAbstractAnimation[%X]\n", (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:DelayedAnimation:natCreate():2 Failed!!! jthis[%X]\n",(int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:DelayedAnimation:natCreate(): status - %X", (int)status));

    return status;
}

/*PU-1445-Testing*/
#if 0
NATEXPORT jobject NATCALL Java_com_nds_core_animation_DelayedAnimation_natGetAnimation(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;
    jobject jAnimationObject = NULL;

    if(jthis != NULL)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULL)
        {
            AX_ABSTRACT_ANIMATION axAbstarctAnimation;
#ifndef FEATURE_STANDARD_JNI
            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *)jAbstractAnimation->nativeUserData;
#else
            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);
#endif
            AXDelayedAnimation *delayAnimation = (AXDelayedAnimation *)jAnimation->nativeabstractanimationObj;
            axAbstarctAnimation = delayAnimation->getAnimation();
            jAnimation = (JNI_ANIMATION *)(axAbstarctAnimation->getUserData());
            jAnimationObject = (jobject)jAnimation->javaabstractanimationObj;
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:DelayedAnimation:natGetAnimation():1 Failed!!! jAbstractAnimation[%X]\n", (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:DelayedAnimation:natGetAnimation():2 Failed!!! jthis[%X]\n", (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:DelayedAnimation:natGetAnimation(): status - %X", (int)status));
    return jAnimationObject;
}

#endif /* #if 0 */
