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
*  Task/Module Name    :  Abstract Animation Module                           *
*  File Name           :  nativeabstractanimation.cpp                         *
*  Author              :  Vamsi Krishna Palla                                 *
*  Originated          :                                                      *
*  Description         :  Interface to deal with Abstract Animation module    *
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
#include "load.h"
#endif
#include "natutil.h"
#include "nds_comm.h"

#include "axtype.h"

#include "api_ieng.h"
#include "api_dvci.h"
#include "apiinit.h"
#include "davinciapi.h"
#include "natdavinci.h"


#include "axtype.h"
#include "axcompositetype.hpp"
#include "axaniminterface.h"
#include "nativeanimatorimpl.h"
#include "dv3animhost.h"
#include "natplane.h"
#include "applog.h"

//extern "C" Globals *g_mchai_gp;

static jobject f_AnimationStatusCallbackObj = 0;
static NAT_METHOD f_AnimationStatusCallbackMeth  = NULLVAL;
static void addObjectToDestroyedAnimList(JNI_ANIMATION *jniObject, JNI_ANIMATION **jniAnimList);
static void clearDestroyedAnimList(JNI_ANIMATION *jniAnimList);
static void NotifyJava_AnimationStatusHandler(AX_ABSTRACT_ANIMATION axAbstractAnimation, AX_ANIM_STATE animation_state, AX_BOOL auto_status_update);
DavinciAnimHandle animClient;
NatEnv *animGlobalEnv = NULLVAL;
JNI_ANIMATION *currentDestroyedAnimList = NULL;
jint destroyedAnimationCount = 0;
void
com_nds_core_epg_graphics_animation_startup(void)
{
    daVinci3_GetAnimClient(DEFAULT_WINDOW_MANAGER_CLIENT_ID, &animClient);
    AX_SetAnimCallback((AX_STATUS_CALLBACK)NotifyJava_AnimationStatusHandler);
}

void 
com_nds_core_epg_graphics_animation_shutdown(void)
{
	if(currentDestroyedAnimList != NULL)
	{
		AX_DEBUG_ERROR(("\n[JNIAX]:Animation Shut down, Animation list [%x], Anim Object count[%d]\n",currentDestroyedAnimList, destroyedAnimationCount));
		clearDestroyedAnimList(currentDestroyedAnimList);
	}
	else
	{
		DAVINCI_AX_DEBUG(("\n[JNIAX]:Animation Shut down, Animation list is empty nothing to destroy.\n"));
	}
    /* Reset java listeners */
    f_AnimationStatusCallbackObj = 0;
    f_AnimationStatusCallbackMeth = 0;
    animGlobalEnv = NULLVAL;

	destroyedAnimationCount = 0;
	currentDestroyedAnimList = NULL;
}

static void addObjectToDestroyedAnimList(JNI_ANIMATION *jniObject, JNI_ANIMATION **jniAnimList)
{
	AX_DEBUG_ERROR(("\n[JNIAX]:AbstractAnimation:addObjectToDestroyedAnimList(): input jniObject(%X), jniAnimList(%X)\n",
									jniObject,
									jniAnimList));

    if((jniObject != NULL) && (jniAnimList != NULL) )
    {
        if(*jniAnimList != NULL)
        {
            jniObject->next = (*jniAnimList);
            *jniAnimList = jniObject;
        }
        else
        {
            *jniAnimList = jniObject;
            jniObject->next = NULL;
        }
    }
    else
    {
        AX_DEBUG_ERROR(("\n[JNIAX]:AbstractAnimation:addObjectToDestroyedAnimList(): invalid input jniObject(%X), jniAnimList(%X)\n",
                                jniObject,
                                jniAnimList));
    }
}

static void clearDestroyedAnimList(JNI_ANIMATION *jniAnimList)
{
    JNI_ANIMATION *currentObject = jniAnimList;
    JNI_ANIMATION *jAnimation = NULL;
    while(currentObject != NULL)
    {
		AX_DEBUG_ERROR(("\n[JNIAX]:AbstractAnimation:clearDestroyedAnimList(): free jniObject(%X), jniAnimList(%X)\n",
										currentObject,
										jniAnimList));
    
        jAnimation = currentObject;
        currentObject = currentObject->next;
        APIFree((void*)(jAnimation));
    }
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AbstractAnimation_natBringToFront(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;
    AX_ERROR_CODE errCode = AX_ERROR;

    if(jthis != 0)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULLVAL)
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jAnimation->nativeabstractanimationObj;

            if(axAbstractAnimation != NULLVAL)
            {
                errCode = AX_BringAnimToFront(axAbstractAnimation);
                if(errCode == AX_OK)
                {
                    status = JNI_OK;
                }
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natBringToFront(): Failed!!!  status - %X, axAbstractAnimation [%X]",
                    (int)status, (int)jAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natBringToFront(): Failed!!!  status - %X, jAbstractAnimation [%X]",
                (int)status, (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natBringToFront(): Failed!!!  status - %X, jthis [%X]",
            (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AbstractAnimation:natBringToFront(): status - %X", (int)status));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AbstractAnimation_natGetZIndex(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;
    jint zIndex = INVALID_Z_INDEX;
    AX_ERROR_CODE errCode = AX_ERROR;

    if(jthis != 0)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULLVAL)
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jAnimation->nativeabstractanimationObj;

            if(axAbstractAnimation != NULLVAL)
            {
                errCode = AX_GetAnimZIndex(axAbstractAnimation, (AX_INT32 *)&zIndex);
                if(errCode == AX_OK)
                {
                    status = JNI_OK;
                }
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natGetZIndex(): Failed!!!  status - %X, axAbstractAnimation [%X]",
                    (int)status, (int)jAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natGetZIndex(): Failed!!!  status - %X, jAbstractAnimation [%X]",
                (int)status, (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natGetZIndex(): Failed!!!  status - %X, jthis [%X]",
            (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AbstractAnimation:natGetZIndex(): status - %X", (int)status));
    return zIndex;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AbstractAnimation_natSendToBack(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;
    AX_ERROR_CODE errCode = AX_ERROR;

    if(jthis != 0)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULLVAL)
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jAnimation->nativeabstractanimationObj;

            if(axAbstractAnimation != NULLVAL)
            {
                errCode = AX_SendAnimToBack(axAbstractAnimation);
                if(errCode == AX_OK)
                {
                    status = JNI_OK;
                }
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSendToBack(): Failed!!!  status - %X, axAbstractAnimation [%X]",
                    (int)status, (int)jAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSendToBack(): Failed!!!  status - %X, jAbstractAnimation [%X]",
                (int)status, (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSendToBack(): Failed!!!  status - %X, jthis [%X]",
            (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AbstractAnimation:natSendToBack(): status - %X", (int)status));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AbstractAnimation_natSetAnimationBoundary(NatEnv *env , jclass jthis, jobject jboundaryRect)
{
    jint status = JNI_ERROR;
    if((jthis != (jclass)0) && (jboundaryRect != 0))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_DAVINCI_RECT_OBJREF jRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, jboundaryRect);
        if((jAbstractAnimation != NULLVAL) && (jRect != NULLVAL))
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_BASIC_ANIMATION axAbstractAnimation = (AX_BASIC_ANIMATION)jAnimation->nativeabstractanimationObj;
            if(axAbstractAnimation != NULLVAL)
            {
                AX_RECT rect;

                rect.x = NAT_GET_INT(env, jRect, x);
                rect.y = NAT_GET_INT(env, jRect, y);
                rect.width = NAT_GET_INT(env, jRect, width);
                rect.height = NAT_GET_INT(env, jRect, height);
                status = AX_SetBasicAnimBoundary(axAbstractAnimation, rect);
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSetAnimationBoundary(): Failed!!!  status - %X, axAbstractAnimation [%X]",
                    (int)status, (int)jAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSetAnimationBoundary(): Failed!!!  status - %X, jAbstractAnimation [%X], jRect [%d, %d, %d, %d]",
                (int)status, (int)jAbstractAnimation, (int)NAT_GET_INT(env, jRect, x), (int)NAT_GET_INT(env, jRect, y), (int)NAT_GET_INT(env, jRect, width), (int)NAT_GET_INT(env, jRect, height)));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSetAnimationBoundary(): Failed!!!  status - %X, jthis [%X], jboundaryRect[%X] ",
            (int)status, (int)jthis, (int)jboundaryRect));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AbstractAnimation:natSetAnimationBoundary(): status - %X", (int)status));
    return status;
}
/*
This function is responsible for
1. Posting animation events to AppQueue, if events are registered
2. Jni objects are added to a linked-list on animation Destroy, and they will be freed once the list size exceed "DESTROYED_ANIMATION_THRESHOLD"
3. Clearing persistence flag of java animation objects. on animation Destroy.

Note: Application has to destroy all animation objects before VMShut down, otherwise there will be a memory leak at JAVA level
since the persitancy of JAVA object will not be cleared so the JAVA object will not be considered for syatem gc.

*/
static void NotifyJava_AnimationStatusHandler(AX_ABSTRACT_ANIMATION axAbstractAnimation, AX_ANIM_STATE animation_state, AX_BOOL auto_status_update)
{
    if(axAbstractAnimation != NULLVAL)
    {
        JNI_ANIMATION *jniAbstractAnimation = NULL;
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = NULLVAL;
        if(animGlobalEnv != NULL)
        {
            AX_GetAnimUserData(axAbstractAnimation, (void**)&jniAbstractAnimation);
            if(jniAbstractAnimation != NULL)
            {
                if(animation_state == AX_ANIM_STATE_DESTROYED)
                {
                    if(jniAbstractAnimation->jconfigurationObj != 0)
                    {
                        JNI_ANIMATION_CONFIGURATION_OBJREF javaConfig = (JNI_ANIMATION_CONFIGURATION_OBJREF)NAT_GET_OBJREF(animGlobalEnv, (jobject)(jniAbstractAnimation->jconfigurationObj));
                        jobject animDest = (jobject)NAT_GET_OBJECT(animGlobalEnv, javaConfig, destination, "Lcom.nds.core.daVinci.animation.AnimationDestination;");

                        JNI_ANIMATION_DESTINATION_OBJREF jAnimDest = (JNI_ANIMATION_DESTINATION_OBJREF)NAT_GET_OBJREF(animGlobalEnv, animDest);
                        AX_IMAGE_STRUCT planeObj = { 0 };
                        jobject jPlane = 0;
                        if(jAnimDest != NULLVAL) 
                        {
                            jPlane = NAT_GET_OBJECT(animGlobalEnv, jAnimDest, planeObj, "Lcom.nds.core.daVinci.planemanager.Plane;");
                            if(jPlane != 0)
                            {
                                JNI_PLANE_OBJREF planeObjectReference = NULLVAL;

                                planeObjectReference = (JNI_PLANE_OBJREF) NAT_GET_OBJREF(animGlobalEnv, jPlane);
                                if (planeObjectReference != NULLVAL) 
                                {
                                    jint jdisposed = NAT_GET_INT(animGlobalEnv, planeObjectReference, disposed);
                                    jint jid = NAT_GET_INT(animGlobalEnv, planeObjectReference, id);
                                    if(jdisposed == 0)
                                        planeObj = davinciAnimagik_ConvertPlaneToAnimImage((void *)jid);
                                }    
                            }
                        }
                    }
                }    
                jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(animGlobalEnv, jniAbstractAnimation->javaabstractanimationObj);
                if(jAbstractAnimation != NULLVAL)
                {
                    jint jPerObjListener = NAT_GET_INT(animGlobalEnv, jAbstractAnimation, perObjListener);
                    jint jEventMask = NAT_GET_INT(animGlobalEnv, jAbstractAnimation, evMsk);

                    NAT_SET_INT(animGlobalEnv, jAbstractAnimation, currentStatus, animation_state);
                    /* 1. Posting animation events to AppQueue, if events are registered*/
                    if((animation_state & AX_ANIM_STATE_DESTROYED) || ((jPerObjListener != 0) && (jEventMask & animation_state)))
                    {
                        PL_ANIMATION_STATUS payload = {0};
                        jint isRequiredToPostAnimEvent = NAT_FALSE;
                        payload.animation_state = animation_state;
                        payload.animation_tag = (ULONG)jniAbstractAnimation;
                        if((jPerObjListener != 0) && (jEventMask & animation_state))
                        {
                            isRequiredToPostAnimEvent = AX_TRUE;
                        }
                        if(animation_state & AX_ANIM_STATE_DESTROYED)
                        {
                            destroyedAnimationCount++;
                            /*This flag "isAnimationDestroyed" is used to supress processing of animation events(in Animation_Handler) from AppQueue,
                            if the animation is already destroyed.*/
                            jniAbstractAnimation->isAnimationDestroyed = NAT_TRUE;
                            /*2. Jni objects are added to a linked-list on animation Destroy, and 
                            they will be freed once the list size exceed "DESTROYED_ANIMATION_THRESHOLD"
                            In detail:
                            The JNI object cannot be freed here since It is required to derefer the JNI object in "Animation_Handler", while processing animation event from AppQueue.
                            There is a chance that some events(like stop/oob) of this animation can be still in AppQueue even after animation is destroyed.
                            So we post the "CLEAR_DESTROYED_ANIMATION_LIST" event to Appqueue to make sure all the events of the animations in the list are processed(or not pending),
                            befrore freeing the JNI animtions in the list.
                            */
                            isRequiredToPostAnimEvent = NAT_FALSE;
                            addObjectToDestroyedAnimList(jniAbstractAnimation, &currentDestroyedAnimList);
                            if(destroyedAnimationCount >= DESTROYED_ANIMATION_THRESHOLD)
                            {
                                isRequiredToPostAnimEvent = AX_TRUE;
                                payload.animation_state = CLEAR_DESTROYED_ANIMATION_LIST; /*0X8000*/
                                destroyedAnimationCount = 0;
                                currentDestroyedAnimList = NULLVAL;
                                DAVINCI_AX_DEBUG(("[JNIAX]:NotifyJava_AnimationStatusHandler:CLEAR_DESTROYED_ANIMATION_LIST [%X], javaAnimObj [%X], JniObject[%X] \n",
                                                    payload.animation_state,
                                                    (int)jniAbstractAnimation->javaabstractanimationObj,
                                                    (int)jniAbstractAnimation));
                            }
                            /*3. Clearing persistence flag of java animation objects. on animation Destroy.*/
                            NAT_SET_INT(animGlobalEnv, jAbstractAnimation, nativeUserData, 0);
                            NAT_CLEAR_PERSIST_OBJECT(animGlobalEnv, jniAbstractAnimation->javaabstractanimationObj);
                            DAVINCI_AX_DEBUG(("[JNIAX]:NotifyJava_AnimationStatusHandler():AX_ANIM_STATE_DESTROYED, clear persitant flag of javaAnimObj [%X], JniObject[%X] \n",
                                                    (int)jniAbstractAnimation->javaabstractanimationObj,
                                                    (int)jniAbstractAnimation));
                            /*********************************************************/
                        }
                        if(isRequiredToPostAnimEvent == NAT_TRUE)
                        {
                            DAVINCI_AX_DEBUG(("[JNIAX]:NotifyJava_AnimationStatusHandler:sending event to (Appqueue)AppTask:animation_state [%X], javaObject[%X], nativeObject[%X], jniObject[%X]",
                            (int)payload.animation_state,
                            (int)jniAbstractAnimation->javaabstractanimationObj,
                            (int)axAbstractAnimation,
                            (int)payload.animation_tag));
                            APISendSelfEvent(EV_ANIMATION_STATUS, &payload, sizeof(PL_ANIMATION_STATUS));
                        }
                    }
                  }
                  else
                  {
                        AX_DEBUG_ERROR(("[JNIAX]:NotifyJava_AnimationStatusHandler:Failed:jAbstractAnimation [%X]", (int)jAbstractAnimation));
                  }
            }
            else
            {
                DAVINCI_AX_DEBUG(("[JNIAX]:NotifyJava_AnimationStatusHandler:Failed:No user data specified. Assuming Appmgr Animation"));
            }
        }
        else
        {
            /* On VM shut down, clearing JNI object, but the JAVA object can not be cleared and it will be a memory leak*/
            if(animation_state == AX_ANIM_STATE_DESTROYED)
            {
                AX_GetAnimUserData(axAbstractAnimation, (void **)&jniAbstractAnimation);
                DAVINCI_AX_DEBUG(("[JNIAX]:NotifyJava_AnimationStatusHandler():EPG Shutdown, clear jniAbstractAnimation %X, JAVA memory leak!!!!!!\n", jniAbstractAnimation));
                if(jniAbstractAnimation != 0)
                {
                    APIFree((void*)(jniAbstractAnimation));
                    jniAbstractAnimation = 0;
                }
            }
            
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:NotifyJava_AnimationStatusHandler:Failed:axAbstractAnimation [%X]", (int)axAbstractAnimation));
    }
}


STATUS Animation_Handler(_in_ ULONG event, _in_ void *payload)
{
    i32 callback_ret = 0;
    PL_ANIMATION_STATUS *payload_info = (PL_ANIMATION_STATUS *)payload;

    if ((payload_info != NULLVAL) &&
        (payload_info->animation_tag != 0))
    {
        JNI_ANIMATION *jniAbstractAnimation = (JNI_ANIMATION *)payload_info->animation_tag;
        if(payload_info->animation_state == CLEAR_DESTROYED_ANIMATION_LIST)/*0X8000*/
        {
            DAVINCI_AX_DEBUG(("[JNIAX]:Animation_Handler:Animation_Handler , javaObject[%X], JNIObject [%X]  ",
            jniAbstractAnimation->javaabstractanimationObj,
            payload_info->animation_tag));
            clearDestroyedAnimList(jniAbstractAnimation);
        }
        else if(f_AnimationStatusCallbackMeth != NULLVAL)
        {
            if(jniAbstractAnimation->isAnimationDestroyed == NAT_FALSE)
            {
                /* Call the callback method of the object registered earlier */
                callback_ret = CallVoidMethod(f_AnimationStatusCallbackMeth,
                                                f_AnimationStatusCallbackObj,
                                                0x00000001,   /* refs mask */
                                                2,   /* num params */
                                                (jobject) jniAbstractAnimation->javaabstractanimationObj,
                                                (jint) payload_info->animation_state);
                CheckCallVoidMethodReturn(callback_ret);
                DAVINCI_AX_DEBUG(("[JNIAX]:Animation_Handler: Event [%X] sent to Application, javaObject[%X], JNIObject [%X]  ",
                payload_info->animation_state,
                jniAbstractAnimation->javaabstractanimationObj,
                payload_info->animation_tag));
            }
            else
            {
                DAVINCI_AX_DEBUG(("[JNIAX]:Animation_Handler: Ignoring the event %X , javaObject[%X], JNIObject [%X]  ",
                payload_info->animation_state,
                jniAbstractAnimation->javaabstractanimationObj,
                payload_info->animation_tag));
            }
         }
        else
        {
            DAVINCI_AX_DEBUG(("[JNIAX]:Animation_Handler:failed!!! f_AnimationStatusCallbackMeth[%X]", (int)f_AnimationStatusCallbackMeth));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("\n[JNIAX]:Animation_Handler: failed!!! payload_info[%X],, JNIObject[%X]",
                        (int)payload_info, (int)(payload_info->animation_tag)));
    }
	return JNI_OK;
}

JNIAX_ANIMATION_CALLBACK JNIAX_getAnimationCallback(void)
{
    return NotifyJava_AnimationStatusHandler;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AbstractAnimation_natSetAnimationStatusLisenter(NatEnv *env, jclass jthis, jobject jAnimationStatusCallBack)
{
    NAT_CLASSREF clsp = NULLVAL;
    jint status = JNI_ERROR;
    jint meth_index = 0;
    if ((env != NULLVAL) && (jAnimationStatusCallBack != 0) )
    {
         clsp = NAT_GET_OBJCLASSREF(env, jAnimationStatusCallBack);
         f_AnimationStatusCallbackObj = jAnimationStatusCallBack;
        #ifndef FEATURE_STANDARD_JNI
         meth_index =  clsp->first_method_index;
        #endif
         f_AnimationStatusCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "animationStatusEvent", "(Lcom/nds/core/daVinci/animation/AbstractAnimation;I)V");
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSetAnimationStatusLisenter(): Failed!!!  status - %X, env[%X], jthis [%X], jboundaryRect[%X] ",
            (int)status, (int)env, (int)jthis, (int)jAnimationStatusCallBack));
    }
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AbstractAnimation_natSetZIndex(NatEnv *env, jobject jthis, jint jzindex)
{
    jint status = JNI_ERROR;
    AX_ERROR_CODE errCode = AX_ERROR;

    if(jthis != 0)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULLVAL)
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jAnimation->nativeabstractanimationObj;
            if(axAbstractAnimation != NULLVAL)
            {
                errCode = AX_SetAnimZIndex(axAbstractAnimation, jzindex);

                if(errCode == AX_OK)
                {
                    status  = JNI_OK;
                }

            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSetZIndex(): Failed!!!  status - %X, axAbstractAnimation [%X]",
                    (int)status, (int)jAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSetZIndex(): Failed!!!  status - %X, jAbstractAnimation [%X]",
                (int)status, (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:natSetZIndex(): Failed!!!  status - %X, jthis [%X]",
            (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AbstractAnimation:natSendToBack(): status - %X", (int)status));
    return status;
}


NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AbstractAnimation_natGetClipArea(NatEnv * env, jobject jthis, jobject jClipRect)
{
    jint status = JNI_ERROR;
    AX_ERROR_CODE errCode = AX_ERROR;

    if(jthis != 0)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULLVAL)
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jAnimation->nativeabstractanimationObj;
            JNI_DAVINCI_RECT_OBJREF clipArea = NULLVAL;

            if(axAbstractAnimation != NULLVAL)
            {
                AX_RECT rect = { 0 };

                clipArea = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, jClipRect);

                errCode = AX_GetAnimClipArea(axAbstractAnimation, &rect);

                if(errCode == AX_OK)
                {
                    NAT_SET_INT(env, clipArea, x, rect.x);
                    NAT_SET_INT(env, clipArea, y, rect.y);
                    NAT_SET_INT(env, clipArea, width, rect.width);
                    NAT_SET_INT(env, clipArea, height, rect.height);
                    status  = JNI_OK;
                }
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:getClipArea(): Failed!!!  status - %X, axAbstractAnimation [%X]",
                    (int)status, (int)jAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:getClipArea(): Failed!!!  status - %X, jAbstractAnimation [%X]",
                (int)status, (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:getClipArea(): Failed!!!  status - %X, jthis [%X]",
            (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AbstractAnimation:getClipArea(): status - %X", (int)status));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AbstractAnimation_natGetStatus(NatEnv * env, jobject jthis)
{
    jint status = JNI_ERROR;
    AX_ANIM_STATE animStatus = 0;
    AX_ERROR_CODE errCode = AX_ERROR;

    if(jthis != 0)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULLVAL)
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jAnimation->nativeabstractanimationObj;

            if(axAbstractAnimation != NULLVAL)
            {
                errCode = AX_GetAnimState(axAbstractAnimation, &animStatus);

                if(errCode == AX_OK)
                {
                    status  = JNI_OK;
                }
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:getClipArea(): Failed!!!  status - %X, axAbstractAnimation [%X]",
                    (int)status, (int)jAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:getClipArea(): Failed!!!  status - %X, jAbstractAnimation [%X]",
                (int)status, (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:getClipArea(): Failed!!!  status - %X, jthis [%X]",
            (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AbstractAnimation:getClipArea(): status - %X", (int)status));
    return (jint)animStatus;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AbstractAnimation_natSetClipArea(NatEnv * env, jobject jthis, jobject jclip)
{
    jint status = JNI_ERROR;
    AX_ERROR_CODE errCode = AX_ERROR;

    if((jthis != 0) && (jclip != 0))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_DAVINCI_RECT_OBJREF jRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, jclip);
        if((jAbstractAnimation != NULLVAL) && (jRect != NULLVAL))
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jAnimation->nativeabstractanimationObj;
            if(axAbstractAnimation != NULLVAL)
            {
                AX_RECT rect = { 0 };

                rect.x = NAT_GET_INT(env, jRect, x);
                rect.y = NAT_GET_INT(env, jRect, y);
                rect.width = NAT_GET_INT(env, jRect, width);
                rect.height= NAT_GET_INT(env, jRect, height);

                errCode = AX_SetAnimClipArea(axAbstractAnimation, rect);

                if(errCode == AX_OK)
                {
                    status = JNI_OK;
                }
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:setClipArea(): Failed!!!  status - %X, axAbstractAnimation [%X]",
                    (int)status, (int)jAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:setClipArea(): Failed!!!  status - %X, jAbstractAnimation [%X], jRect [%d, %d, %d, %d]",
                (int)status, (int)jAbstractAnimation, (int)NAT_GET_INT(env, jRect, x), (int)NAT_GET_INT(env, jRect, y), (int)NAT_GET_INT(env, jRect, width), (int)NAT_GET_INT(env, jRect, height)));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AbstractAnimation:setClipArea(): Failed!!!  status - %X, jthis [%X], jboundaryRect[%X] ",
            (int)status, (int)jthis, (int)jclip));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AbstractAnimation:setClipArea(): status - %X", (int)status));
    return status;

}



