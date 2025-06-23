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
*  Task/Module Name    :  Animator Module                                     *
*  File Name           :  nativeanimator.cpp                                  *
*  Author              :  Vamsi Krishna Palla                                 *
*  Originated          :                                                      *
*  Description         :  Interface to deal with animator module              *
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


/*****************************************/
/************** Animator *****************/
/*****************************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natCreate(NatEnv *env , jobject jthis, jobject jabstractanimation)
{
    jint status = JNI_ERROR;

    if((jthis != 0) && (jabstractanimation != 0))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jabstractanimation);
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);

        if((jAbstractAnimation  != NULL) && (jniAnimator != NULL))
        {

			JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

			if(jAnimation != NULL)
			{
	            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION )jAnimation->nativeabstractanimationObj;
				if(axAbstractAnimation != NULL)
				{
                    AX_ANIMATOR axAnimator = NULL;

                    AX_CreateAnimator(&axAnimator, (AX_CLIENT_HANDLE)animClient, axAbstractAnimation);

		            if(axAnimator != NULL)
		            {
                        NAT_SET_INT(env, jniAnimator, nativeUserData, (int)axAnimator);
		                status = JNI_OK;
		            }
				}
				else
				{
		            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natCreate(): Failed!!!  status - %X, axAbstractAnimation[%X]", (int)status, (int)axAbstractAnimation));
				}
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natCreate(): Failed!!!  status - %X, jAbstractAnimation[%X],  jniAnimator[%X]",
                                (int)status, (int)jAbstractAnimation, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natCreate(): Failed!!!  status - %X, jthis[%X],  jabstractanimation[%X]",
                                (int)status, (int)jthis, (int)jabstractanimation));
    }

    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natCreate(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natDestroy(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator ,nativeUserData);
			if(axAnimator != NULL)
			{
            	status = AX_DestroyAnimator(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natDestroy(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natDestroy(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natDestroy(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natDestroy(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natHide(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
			if(axAnimator != NULL)
			{
            	status = AX_HideAnimator(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natHide(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natHide(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natHide(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natHide(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natPause(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
			if(axAnimator != NULL)
			{
	            status = AX_PauseAnimator(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natPause(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natPause(): Failed!!!  status - %X, jniAnimator[%X ]",
                                (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natPause(): Failed!!!  status - %X, jthis[%X]  ",
                            (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natPause(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natRestart(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
			if(axAnimator != NULL)
			{
	            status = AX_RestartAnimator(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natRestart(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natRestart(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natRestart(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natRestart(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natResume(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
			if(axAnimator != NULL)
			{
	            status = AX_ResumeAnimator(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natResume(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natResume(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natResume(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natResume(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natShow(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
			if(axAnimator != NULL)
			{
	            status = AX_ShowAnimator(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natShow(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natShow(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natShow(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natShow(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natStart(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
			if(axAnimator != NULL)
			{
	            status = AX_StartAnimator(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natStart(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natStart(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natStart(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natStart(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natStop(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
			if(axAnimator != NULL)
			{
	            status = AX_StopAnimator(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natStop(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natStop(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natStop(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natStop(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natdisplayIntialFrame(NatEnv * env, jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
			if(axAnimator != NULL)
			{
	            status = AX_DisplayInitialFrame(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:displayIntialFrame(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:displayIntialFrame(): Failed!!!  status - %X, jniAnimator[%X ]",
                                (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:displayIntialFrame(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:displayIntialFrame(): status - %X", (int)status));

    return status;
}


NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natReverse(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
			if(axAnimator != NULL)
			{
	            status = AX_ReverseAnimator(axAnimator);
			}
			else
			{
	            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natReverse(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natReverse(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natReverse(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natReverse(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natDoTansitionEffect(NatEnv *env , jobject jthis, jint duration, jint startAlpha, jint endAlpha)
{
    jint status = JNI_ERROR;

    if(jthis != (jobject)NULL)
    {
        JNI_ANIMATOR *jniAnimator = (JNI_ANIMATOR *)NAT_GET_OBJREF(env, jthis);
        if(jniAnimator != NULL)
        {
            AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);
            if(axAnimator != NULL)
            {
                status = AX_DoTansitionEffect(axAnimator, duration, (AX_UINT8)startAlpha, (AX_UINT8)endAlpha);
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natDoTansitionEffect(): Failed!!!  status - %X, axAnimator[%X ]", (int)status, (int)axAnimator));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natDoTansitionEffect(): Failed!!!  status - %X, jniAnimator[%X ]", (int)status, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natDoTansitionEffect(): Failed!!!  status - %X, jthis[%X]  ", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natDoTansitionEffect(): status - %X", (int)status));

    return status;
}


/*****************************************************************************
* Function Name :   Java_com_nds_core_daVinci_animation_AnimatorImpl_natDestroyAnimation
* Description   :   To destroy the running animation from the animator.
* Parameters    :   @jthis - Animator Instance
*                   @jAbsAnimToDel - Animation object to destroy.
* Returns       :   JNI_OK - on Success
*                   JNI_ERROR - If the animation has been already destroyed or it is not a part of the Animator.
* Logic         :   Invoks the AX_DestroyAnimationInAnimator to destroy the animation.
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_AnimatorImpl_natDestroyAnimation(NatEnv *env , jobject jthis, jobject jAbsAnimToDel)
{
    jint status = JNI_ERROR;

    if((jthis != 0) && (jAbsAnimToDel != 0))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF)NAT_GET_OBJREF(env, jAbsAnimToDel);
        JNI_ANIMATOR_OBJREF jniAnimator = (JNI_ANIMATOR_OBJREF)NAT_GET_OBJREF(env, jthis);

        if((jAbstractAnimation  != NULL) && (jniAnimator != NULL))
        {
            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *)NAT_GET_INT(env, jAbstractAnimation, nativeUserData);
            if(jAnimation != NULL)
            {
                AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION )jAnimation->nativeabstractanimationObj;
                if(axAbstractAnimation != NULL)
                {
                    AX_ANIMATOR axAnimator = (AX_ANIMATOR)NAT_GET_INT(env, jniAnimator, nativeUserData);

                    if(axAnimator != NULL)
                    {
                        status = AX_DestroyAnimationInAnimator(axAnimator, axAbstractAnimation);
                        if(status == AX_OK)
                        {
                            status = JNI_OK;                        
                        }
                        else
                        {
                            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:AX_DestroyAnimationInAnimator(): Failed!!!  status - %X, axAbstractAnimation[%X]", (int)status, (int)axAbstractAnimation));
                        }
                    }
                }
                else
                {
                    AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natCreate(): Failed!!!  status - %X, axAbstractAnimation[%X]", (int)status, (int)axAbstractAnimation));
                }
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natCreate(): Failed!!!  status - %X, jAbstractAnimation[%X],  jniAnimator[%X]",
                                (int)status, (int)jAbstractAnimation, (int)jniAnimator));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:AnimatorImpl:natCreate(): Failed!!!  status - %X, jthis[%X],  jAbsAnimToDel[%X]",
                                (int)status, (int)jthis, (int)jAbsAnimToDel));
    }

    DAVINCI_AX_DEBUG(("[JNIAX]:AnimatorImpl:natCreate(): status - %X", (int)status));

    return status;
}


