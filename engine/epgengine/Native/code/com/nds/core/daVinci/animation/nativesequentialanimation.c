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
*  Task/Module Name    :  sequential Animation                                *
*  File Name           :  nativesequentialanimation.cpp                       *
*  Author              :  Vamsi Krishna Palla                                 *
*  Originated          :                                                      *
*  Description         :  Interface to deal with sequential Animation module  *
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

/******************* Sequential Animation *******************/

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_SequentialAnimation_natCreate(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;
    if(jthis != (jobject)NULL)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jAbstractAnimation != NULL)
        {
            AX_SEQUENTIAL_ANIMATION axSequentialAnimation = NULL;

            AX_CreateSequentialAnimation(&axSequentialAnimation);

            if(axSequentialAnimation != NULL)
            {
                JNI_ANIMATION *jniAnimation = (JNI_ANIMATION *)APIMalloc(sizeof(JNI_ANIMATION));

                if(jniAnimation != NULL)
                {
                    memset(jniAnimation, 0 , sizeof(JNI_ANIMATION));
                    jthis = NAT_SET_PERSIST_OBJECT(env, jthis);
                    jniAnimation->javaabstractanimationObj = (int)jthis;
                    jniAnimation->nativeabstractanimationObj = (int)axSequentialAnimation;
					jniAnimation->isAnimationDestroyed = NAT_FALSE;					

                    NAT_SET_INT(env,jAbstractAnimation, nativeUserData,(int)jniAnimation);

                    AX_SetAnimUserData(axSequentialAnimation, jniAnimation);

                    status = JNI_OK;
                }
            }
        }
		else
		{
		        AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natCreate(): failed!!! status - %X, jAbstractAnimation [%X]", (int)status, (int)jAbstractAnimation));
		}
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natCreate(): failed!!! status - %X, jthis [%X]", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:SequentialAnimation:natCreate(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_SequentialAnimation_natAdd(NatEnv *env, jobject jthis, jobject janimObj)
{
    jint status = JNI_ERROR;

    if((jthis != (jobject)NULL) && (janimObj != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jSequentialAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, janimObj);
        if((jAbstractAnimation != NULL) && (jSequentialAnimation != NULL))
        {

			JNI_ANIMATION *jniSequentialAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jSequentialAnimation, nativeUserData);

			JNI_ANIMATION *jniAbstractAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

			AX_SEQUENTIAL_ANIMATION axSequentialAnimation = (AX_SEQUENTIAL_ANIMATION )jniSequentialAnimation->nativeabstractanimationObj;
			AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_SEQUENTIAL_ANIMATION )jniAbstractAnimation->nativeabstractanimationObj;
			if((axSequentialAnimation != NULL) && (axAbstractAnimation != NULL))
			{
				status = AX_AddToSequentialAnimation(axSequentialAnimation, axAbstractAnimation);
			}
			else
			{
				AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natAdd():1 Failed!!! status[%X], axSequentialAnimation[%X], axAbstractAnimation[%X]\n",
					(int)status, (int)axSequentialAnimation, (int)axAbstractAnimation));
			}

        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natAdd():1 Failed!!! status[%X], jAbstractAnimation[%X], jSequentialAnimation[%X]\n",
				(int)status, (int)jAbstractAnimation, (int)jSequentialAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natAdd():2 Failed!!! status[%X], jthis[%X], janimObj[%X]\n",
			(int)status, (int)jthis, (int)janimObj));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:SequentialAnimation:natAdd(): status - %X", (int)status));

    return status;
}


NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_SequentialAnimation_natRemove(NatEnv *env, jobject jthis, jobject janimObj)
{
    jint status = JNI_ERROR;

    if((jthis != (jobject)NULL) && (janimObj != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jSequentialAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, janimObj);
        if((jAbstractAnimation != NULL) && (jSequentialAnimation != NULL))
        {

			JNI_ANIMATION *jniSequentialAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jSequentialAnimation, nativeUserData);


			JNI_ANIMATION *jniAbstractAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

			AX_SEQUENTIAL_ANIMATION axSequentialAnimation = (AX_SEQUENTIAL_ANIMATION )jniSequentialAnimation->nativeabstractanimationObj;
			AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION )jniAbstractAnimation->nativeabstractanimationObj;

			if((axSequentialAnimation != NULL) && (axAbstractAnimation != NULL))
			{
				status = AX_RemoveFromSequentialAnimation(axSequentialAnimation, axAbstractAnimation);
			}
			else
			{
				AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natRemove():1 Failed!!! status[%X], axSequentialAnimation[%X], axAbstractAnimation[%X]\n",
					(int)status, (int)axSequentialAnimation, (int)axAbstractAnimation));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natRemove():1 Failed!!! status[%X], jAbstractAnimation[%X], jSequentialAnimation[%X]\n",
				(int)status, (int)jAbstractAnimation, (int)jSequentialAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natRemove():2 Failed!!! status[%X], jthis[%X], janimObj[%X]\n",
			(int)status, (int)jthis, (int)janimObj));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:SequentialAnimation:natRemove(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_SequentialAnimation_natAddWithZIndex(NatEnv *env, jobject jthis, jobject janimObj, jint zIndex)
{
    jint status = JNI_ERROR;

    if((jthis != (jobject)NULL) && (janimObj != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jSequentialAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, janimObj);
        if((jAbstractAnimation != NULL) && (jSequentialAnimation != NULL))
        {

			JNI_ANIMATION *jniSequentialAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jSequentialAnimation, nativeUserData);


			JNI_ANIMATION *jniAbstractAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

			AX_SEQUENTIAL_ANIMATION axSequentialAnimation = (AX_SEQUENTIAL_ANIMATION )jniSequentialAnimation->nativeabstractanimationObj;
			AX_ABSTRACT_ANIMATION axAbstractAnimation = (AX_ABSTRACT_ANIMATION )jniAbstractAnimation->nativeabstractanimationObj;
			if((axSequentialAnimation != NULL) && (axAbstractAnimation != NULL))
			{
	            status = AX_AddWithZIndexToSequentialAnimation(axSequentialAnimation, axAbstractAnimation, zIndex);

			}
			else
			{
				AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natAddWithZIndex():1 Failed!!! status[%X], axSequentialAnimation[%X], axAbstractAnimation[%X]\n",
					(int)status, (int)axSequentialAnimation, (int)axAbstractAnimation));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natAddWithZIndex():1 Failed!!! status[%X], jAbstractAnimation[%X], jSequentialAnimation[%X]\n",
				(int)status, (int)jAbstractAnimation, (int)jSequentialAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natAddWithZIndex():2 Failed!!! status[%X], jthis[%X], janimObj[%X]\n",
			(int)status, (int)jthis, (int)janimObj));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:SequentialAnimation:natAddWithZIndex(): status - %X, zIndex %d", (int)status, (int)zIndex));

    return status;
}
#if 0
NATEXPORT jint NATCALL Java_com_nds_core_animation_SequentialAnimation_natGetNumberOfAnimations(NatEnv *env, jobject jthis)
{
    jint status = JNI_ERROR;
    jint count = 0;
    if(jthis != (jobject)NULL)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jSequentialAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        if(jSequentialAnimation != NULL)
        {

			JNI_ANIMATION *jniSequentialAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jSequentialAnimation, nativeUserData);

			AX_SEQUENTIAL_ANIMATION axSequentialAnimation = (AX_SEQUENTIAL_ANIMATION )jniSequentialAnimation->nativeabstractanimationObj;
			if(axSequentialAnimation != NULL)
			{
				//status = axSequentialAnimation->getNumberOfAnimations(&count);

			}
			else
			{
				AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natGetNumberOfAnimations():1 Failed!!! status[%X], axSequentialAnimation[%X]\n",
					(int)status, (int)axSequentialAnimation));
			}
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natGetNumberOfAnimations():1 Failed!!! status[%X], jSequentialAnimation[%X]\n",
				(int)status, (int)jSequentialAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:SequentialAnimation:natGetNumberOfAnimations():2 Failed!!! status[%X], jthis[%X]\n",
			(int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:SequentialAnimation:natGetNumberOfAnimations(): status - %X, no.of Animations [%d]", (int)status, (int)count));
    return count;
}

#endif

