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
*  Task/Module Name    :  Pararllel Animation                                 *
*  File Name           :  nativeparallelanimation.cpp                         *
*  Author              :  Vamsi Krishna Palla                                 *
*  Originated          :                                                      *
*  Description         :  Interface to deal with Parallel Animation module    *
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

/******************* Parallel Animation *******************/

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_ParallelAnimation_natCreate(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;
    if(jthis != (jobject)NULL)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULL)
        {
            AX_PARALLEL_ANIMATION axParallelAnimation = NULL;

            AX_CreateParallelAnimation(&axParallelAnimation);

            if(axParallelAnimation != NULL)
            {
                JNI_ANIMATION *jniAnimation = (JNI_ANIMATION *)APIMalloc(sizeof(JNI_ANIMATION));

                if(jniAnimation != NULL)
                {
                    memset(jniAnimation, 0 , sizeof(JNI_ANIMATION));
                    jthis = NAT_SET_PERSIST_OBJECT(env, jthis);
                    jniAnimation->javaabstractanimationObj = (int)jthis;
                    jniAnimation->nativeabstractanimationObj = (int)axParallelAnimation;
					jniAnimation->isAnimationDestroyed = NAT_FALSE;					

                    NAT_SET_INT(env,jAbstractAnimation, nativeUserData,(int)jniAnimation);

                    AX_SetAnimUserData(axParallelAnimation, jniAnimation);

                    status = JNI_OK;
                }
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natCreate(): failed!!! status - %X, jAbstractAnimation [%X]", (int)status, (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natCreate(): failed!!! status - %X, jthis [%X]", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:ParallelAnimation:natCreate(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_ParallelAnimation_natAdd(NatEnv *env, jobject jthis, jobject janimObj)
{
    jint status = JNI_ERROR;

    if((jthis != (jobject)NULL) && (janimObj != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jParallelAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, janimObj);

        if((jAbstractAnimation != NULL) && (jParallelAnimation != NULL))
        {

            JNI_ANIMATION *jniParallelAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jParallelAnimation, nativeUserData);


            JNI_ANIMATION *jniAbstractAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_PARALLEL_ANIMATION axParallelAnimation = (AX_PARALLEL_ANIMATION)jniParallelAnimation->nativeabstractanimationObj;
            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jniAbstractAnimation->nativeabstractanimationObj;

            if((axParallelAnimation != NULL) && (axAbstractAnimation != NULL))
            {
                status = AX_AddToParallelAnimation(axParallelAnimation, axAbstractAnimation);
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natAdd():1 Failed!!! status[%X], axParallelAnimation[%X], axAbstractAnimation[%X]\n",
                                        (int)status, (int)axParallelAnimation, (int)axAbstractAnimation));
            }

        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natAdd():1 Failed!!! status[%X], jAbstractAnimation[%X], jParallelAnimation[%X]\n",
                                    (int)status, (int)jAbstractAnimation, (int)jParallelAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natAdd():2 Failed!!! status[%X], jthis[%X], janimObj[%X]\n",
                                    (int)status, (int)jthis, (int)janimObj));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:ParallelAnimation:natAdd(): status - %X", (int)status));

    return status;
}


NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_ParallelAnimation_natRemove(NatEnv *env, jobject jthis, jobject janimObj)
{
    jint status = JNI_ERROR;

    if((jthis != (jobject)NULL) && (janimObj != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jParallelAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, janimObj);

        if((jAbstractAnimation != NULL) && (jParallelAnimation != NULL))
        {

            JNI_ANIMATION *jniParallelAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jParallelAnimation, nativeUserData);


            JNI_ANIMATION *jniAbstractAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            AX_PARALLEL_ANIMATION axParallelAnimation = (AX_PARALLEL_ANIMATION)jniParallelAnimation->nativeabstractanimationObj;
            AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jniAbstractAnimation->nativeabstractanimationObj;

            if((axParallelAnimation != NULL) && (axAbstractAnimation != NULL))
            {
                status = AX_RemoveFromParallelAnimation(axParallelAnimation, axAbstractAnimation);
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natRemove():1 Failed!!! status[%X], axParallelAnimation[%X], axAbstractAnimation[%X]\n",
                                        (int)status, (int)axParallelAnimation, (int)axAbstractAnimation));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natRemove():1 Failed!!! status[%X], jAbstractAnimation[%X], jParallelAnimation[%X]\n",
                                    (int)status, (int)jAbstractAnimation, (int)jParallelAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natRemove():2 Failed!!! status[%X], jthis[%X], janimObj[%X]\n",
                            (int)status, (int)jthis, (int)janimObj));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:ParallelAnimation:natRemove(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_ParallelAnimation_natAddWithZIndex(NatEnv *env, jobject jthis, jobject janimObj, jint zIndex)
{
    jint status = JNI_ERROR;

    if((jthis != (jobject)NULL) && (janimObj != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jParallelAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, janimObj);
        if((jAbstractAnimation != NULL) && (jParallelAnimation != NULL))
        {

			JNI_ANIMATION *jniParallelAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jParallelAnimation, nativeUserData);


			JNI_ANIMATION *jniAbstractAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

			AX_PARALLEL_ANIMATION axParallelAnimation = (AX_PARALLEL_ANIMATION)jniParallelAnimation->nativeabstractanimationObj;
			AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION)jniAbstractAnimation->nativeabstractanimationObj;
			if((axParallelAnimation != NULL) && (axAbstractAnimation != NULL))
			{
				status = AX_AddWithZIndexToParallelAnimation(axParallelAnimation, axAbstractAnimation, zIndex);

			}
			else
			{
				AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natAddWithZIndex():1 Failed!!! status[%X], axParallelAnimation[%X], axAbstractAnimation[%X]\n",
					(int)status, (int)axParallelAnimation, (int)axAbstractAnimation));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natAddWithZIndex():1 Failed!!! status[%X], jAbstractAnimation[%X], jParallelAnimation[%X]\n",
				(int)status, (int)jAbstractAnimation, (int)jParallelAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natAddWithZIndex():2 Failed!!! status[%X], jthis[%X], janimObj[%X]\n",
			(int)status, (int)jthis, (int)janimObj));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:ParallelAnimation:natAddWithZIndex(): status - %X, zIndex %d", (int)status, (int)zIndex));

    return status;
}

#if 0
NATEXPORT jint NATCALL Java_com_nds_core_animation_ParallelAnimation_natGetNumberOfAnimations(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;
    jint count = 0;
    if(jthis != (jobject)NULL)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jParallelAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jParallelAnimation != NULL)
        {

		JNI_ANIMATION *jniParallelAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jParallelAnimation, nativeUserData);

		AX_PARALLEL_ANIMATION axParallelAnimation = (AX_PARALLEL_ANIMATION)jniParallelAnimation->nativeabstractanimationObj;
		if(axParallelAnimation != NULL)
		{
            /*VKP:: Native call:: ...could not find the corresponding native call, the following code has been written
            with an assumtion: There is a native method getNumberOfAnimations in AXParallelAnimation class
			status = axParallelAnimation->getNumberOfAnimations(&count);
			*/
		}
		else
		{
			AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natGetNumberOfAnimations():1 Failed!!! status[%X], axParallelAnimation[%X]\n",
				(int)status, (int)axParallelAnimation));
		}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natGetNumberOfAnimations():1 Failed!!! status[%X], jParallelAnimation[%X]\n",
				(int)status, (int)jParallelAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:ParallelAnimation:natGetNumberOfAnimations():2 Failed!!! status[%X], jthis[%X]\n",
			(int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:ParallelAnimation:natGetNumberOfAnimations(): status - %X, no.of Animations [%d]", (int)status, (int)count));
    return count;
}
#endif

