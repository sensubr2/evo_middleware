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
//BRB commemnted for testing => 
#if 0
 #include "api_cmm.h"
#endif /* #if 0 */

/* VMEngine specific headers */
#include "nat.h"
#include "vm_defs.h"
#include "startup.h"
#include "load.h"
#include "natutil.h"
#include "nds_comm.h"

#include "axtype.h"
#include "ax3dtype.hpp"
#include "ax3daniminterface.h"

#include "api_ieng.h"
#include "api_dvci.h"
#include "apiinit.h"
#include "davinciapi.h"
#include "natdavinci.h"
#include "natdata_mchai.h"

#include "axtype.h"
#include "axcompositetype.hpp"
#include "axaniminterface.h"
#include "nativeanimatorimpl.h"
#include "nativeanim3d.h"


#ifdef DAVINCI_AX_DEBUG_ENABLE
#define DAVINCI_AX_DEBUG(x) PDdbg_msg x
#else
#define DAVINCI_AX_DEBUG(x)
#endif

extern int CollapseJavaStringToANSI( void *env, jstring javaString );
extern void* APIMalloc(size_t size);
extern void APIFree(void* ptr);

/*can be used in future so should not be deleted */
#if 0
static jint  DeserializeThreeDAnimSrc(void* env, JNI_3D_ANIMATION_CONFIGURATION *jAnimConfiguration, AX_3D_ANIMATION_CONFIGURATION *axSceneConfig)
{
    jobject *j3DAnimSrcArray = NULL;
    jsize srcListSize = 0;
    jint status = JNI_OK;
    jint srcCnt = 0;
    JNI_3D_ANIMATION_SRC *jni3DAnimSrc = NULL;

	if(jAnimConfiguration->j3DAnimSrcList != 0)
	{
        srcListSize = JARRAY_LEN(env, jAnimConfiguration->j3DAnimSrcList);
        DAVINCI_AX_DEBUG((" DeserializeThreeDAnimSrc.....j3DAnimSrcListSize[%d]\n", srcListSize));

        j3DAnimSrcArray = (jobject*)(JARRAY_OBJREF_DATA(env, jAnimConfiguration->j3DAnimSrcList));

        if ((j3DAnimSrcArray != NULL) && (srcListSize > 0))
        {
            axSceneConfig->srcTexMapList.size = srcListSize;
            axSceneConfig->srcTexMapList.map = (AX_TEXT_MAP*)APIMalloc(sizeof(AX_TEXT_MAP) * srcListSize);
            if(axSceneConfig->srcTexMapList.map != NULL)
            {
                for(srcCnt = 0; srcCnt < srcListSize; srcCnt++)
                {
                    jni3DAnimSrc = (JNI_3D_ANIMATION_SRC*)(GET_OBJPTR (env, j3DAnimSrcArray[srcCnt]));

                    CollapseJavaStringToANSI(env,jni3DAnimSrc->animationName);
                	strcpy((char *)axSceneConfig->srcTexMapList.map[srcCnt].planeID, (char *)tempStringBuffer);
                	axSceneConfig->srcTexMapList.map[srcCnt].texID = jni3DAnimSrc->texID;
            	 	DAVINCI_AX_DEBUG(("BRB: DeserializeThreeDAnimSrc(): planeID[%d]=[%s] texID[%d] \n",srcCnt, axSceneConfig->srcTexMapList.map[srcCnt].planeID, jni3DAnimSrc->texID));
                }
            }
            else
            {
                DAVINCI_AX_DEBUG(("BRB: DeserializeThreeDAnimSrc(): Failed to allocate size[%d]\n",(sizeof(AX_TEXT_MAP) * srcListSize) ));
            }
        }
        else
        {
        	DAVINCI_AX_DEBUG(( "BRB: DeserializeThreeDAnimSrc(): NO dynamic Tex map list associated with the Anim cfg !!!\n"));
        }
    }
    return status;
}
#endif

static  jint deserialise3DBasiAnimationConfiguration(NatEnv *env, JNI_3D_ANIMATION_CONFIGURATION *jAnimConfiguration, AX_3D_ANIMATION_CONFIGURATION *ax3dConfig)
{
    jint status = JNI_OK;
	JNI_SCENE *jniScnObj = (JNI_SCENE*)NAT_GET_OBJREF(env,jAnimConfiguration->sceneHdl);

    DAVINCI_AX_DEBUG(("BRB::=> deserialise3DBasiAnimationConfiguration : Entry\n"));

	if(jniScnObj != NULL)
	{
	    //DeserializeThreeDAnimSrc(env, jAnimConfiguration, axAnimationConfiguration);

	    ax3dConfig->startTime = jAnimConfiguration->startMarker;
	    ax3dConfig->endTime = jAnimConfiguration->endMarker;
	    ax3dConfig->sceneHandle = jniScnObj->jScnHandle;
	    ax3dConfig->loopPlayMode = (AX_ANIM_LOOP_PLAY_MODE) jAnimConfiguration->loopPlayMode;
	    ax3dConfig->loopCount = (AX_INT32) jAnimConfiguration->loopCount;

        DAVINCI_AX_DEBUG(( "BRB::=> deserialise3DBasiAnimationConfiguration sTime[%d], eTime[%d] sceneHdl[%d] loopPlayMode[%d] loopCount[%d] \n",
                                	ax3dConfig->startTime,
                                	ax3dConfig->endTime,
                                	ax3dConfig->sceneHandle,
                                	ax3dConfig->loopPlayMode,
                                	ax3dConfig->loopCount));
	}
	else
	{
		DAVINCI_AX_DEBUG(( "BRB::=> deserialise3DBasiAnimationConfiguration jniScnObj NULL \n"));
	}
  	DAVINCI_AX_DEBUG(("BRB::=> deserialise3DBasiAnimationConfiguration : Exit\n"));
    return status;
}


NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_ThreeDAnimation_natConfigure(NatEnv *env , jobject jthis, jobject jconfig)
{
    jint status = JNI_ERROR;
	DAVINCI_AX_DEBUG(( "Java_com_nds_core_daVinci_animation_ThreeDAnimation_natConfigure: Entry\n"));
    if((jthis != (jobject)NULL) && (jconfig != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION *jAbstractAnimation = (JNI_ABSTRACT_ANIMATION *)NAT_GET_OBJREF(env, jthis);
        JNI_3D_ANIMATION_CONFIGURATION *jAnimConfiguration = (JNI_3D_ANIMATION_CONFIGURATION *)NAT_GET_OBJREF(env, jconfig);

		 DAVINCI_AX_DEBUG(( "BRB::=> ThreeDAnimation_natConfigure 2 jAnimConfiguration[0x%x] configType[%d] j3DAnimSrcList[0x%x] sceneHdl[0x%x] startMarker[%u] endMarker[%u] loopPlayMode[%u] loopCount[%u] \n", jAnimConfiguration,
			jAnimConfiguration->configType,
		    jAnimConfiguration->j3DAnimSrcList,
		    jAnimConfiguration->sceneHdl,
		    jAnimConfiguration->startMarker,
		    jAnimConfiguration->endMarker,
		    jAnimConfiguration->loopPlayMode,
		    jAnimConfiguration->loopCount));

        if((jAbstractAnimation != NULL) && (jAnimConfiguration != NULL))
        {
            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *)jAbstractAnimation->nativeUserData;

            if(jAnimation != NULL)
            {
                AX_3D_BASIC_ANIMATION ax3DbasAnim = ( AX_3D_BASIC_ANIMATION)jAnimation->nativeabstractanimationObj;
               AX_3D_ANIMATION_CONFIGURATION sceneAnimCfg;

                if(ax3DbasAnim != NULL)
                {
                    status = deserialise3DBasiAnimationConfiguration(env, jAnimConfiguration, &sceneAnimCfg);
                    if(status == JNI_OK)
                    {
	                    status = AX_Configure3DBasicAnimation(ax3DbasAnim,sceneAnimCfg);
                        jAnimation->jconfigurationObj = (jint)jconfig;
						AX_SetAnimUserData(ax3DbasAnim,jAnimation);
                    }
                    else
                    {
                        DAVINCI_AX_DEBUG(( "[JNIAX]:ThreeDAnimation_natConfigure():deserialiseBasiAnimationConfiguration failed!!! status - %X",
                            (int)status));
                    }
                }
            }
        }
        else
        {
     	   DAVINCI_AX_DEBUG(( "[JNIAX]:ThreeDAnimation_natConfigure(): failed!!! status - %X, jAbstractAnimation [%X], jAnimConfiguration [%X]",
                (int)status, (int)jAbstractAnimation, (int)jAnimConfiguration));
        }
    }
    else
    {
        DAVINCI_AX_DEBUG(( "[JNIAX]:ThreeDAnimation_natConfigure(): failed!!! status - %X, jthis [%X], jconfig [%X]",
            (int)status, (int)jthis, (int)jconfig));
    }
    DAVINCI_AX_DEBUG(( "[JNIAX]:ThreeDAnimation_natConfigure(): status - %X: Exit", (int)status));
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_ThreeDAnimation_natCreate(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;
	 DAVINCI_AX_DEBUG(( "Java_com_nds_core_daVinci_animation_ThreeDAnimation_natCreate : Entry  \n"));
    if(jthis != (jobject)NULL)
    {
        JNI_ABSTRACT_ANIMATION *jAbstractAnimation = (JNI_ABSTRACT_ANIMATION *)NAT_GET_OBJREF(env, jthis);

        animGlobalEnv = env;
        if(jAbstractAnimation != NULL)
        {
            AX_3D_BASIC_ANIMATION ax3DAnim = NULL;

            AX_Create3DBasicAnimation(&ax3DAnim);
            
            if(ax3DAnim != NULL)
            {
                JNI_ANIMATION *jniAnimation = (JNI_ANIMATION *)APIMalloc(sizeof(JNI_ANIMATION));

                if(jniAnimation != NULL)
                {
                    memset(jniAnimation, 0, sizeof(JNI_ANIMATION));
                    jthis = NAT_SET_PERSIST_OBJECT(env, jthis);
                    jniAnimation->javaabstractanimationObj = (int)jthis;
                    jniAnimation->nativeabstractanimationObj = (int)ax3DAnim;
                    jAbstractAnimation->nativeUserData = (int)jniAnimation;
                    AX_SetAnimUserData(ax3DAnim, jniAnimation);

                    status = JNI_OK;
                }
            }
            else
            {
				 DAVINCI_AX_DEBUG(( "[JNIAX]:ThreeDAnimation:natCreate(): failed!!! status - %X", (int)status));
            }
        }
        else
        {
            DAVINCI_AX_DEBUG(( "[JNIAX]:ThreeDAnimation:natCreate(): failed!!! status - %X, jAbstractAnimation [%X]", (int)status, (int)jAbstractAnimation));
        }
    }
    else
    {
	   DAVINCI_AX_DEBUG(( "[JNIAX]:ThreeDAnimation:natCreate(): failed!!! status - %X, jthis [%X]", (int)status, (int)jthis));
    }

    
    DAVINCI_AX_DEBUG(( "Java_com_nds_core_daVinci_animation_ThreeDAnimation_natCreate: status - %X : Exit", (int)status));
    return status;
}

NATEXPORT jobject NATCALL Java_com_nds_core_daVinci_animation_ThreeDAnimation_natGetCurrentConfig(NatEnv *env , jobject jthis)
{
	// DUMMY currently

	return 0;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_ThreeDAnimation_natReConfigure(NatEnv *env , jobject jthis, jobject jconfig, jboolean startFromCurrentFrame)
{
    jint status = JNI_ERROR;
    
    if((jthis != 0) && (jconfig != 0))
    {
        JNI_ABSTRACT_ANIMATION *jAbstractAnimation = (JNI_ABSTRACT_ANIMATION *)NAT_GET_OBJREF(env, jthis);
        JNI_3D_ANIMATION_CONFIGURATION *jAnimConfiguration = (JNI_3D_ANIMATION_CONFIGURATION *)NAT_GET_OBJREF(env, jconfig);

        if((jAbstractAnimation != NULL) && (jAnimConfiguration != NULL))
        {
            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *)jAbstractAnimation->nativeUserData;
			if(jAnimation != NULL)
			{
	            AX_3D_BASIC_ANIMATION ax3DAnim = (AX_3D_BASIC_ANIMATION)jAnimation->nativeabstractanimationObj;
                AX_3D_ANIMATION_CONFIGURATION sceneAnimCfg;
                
				if(ax3DAnim != NULL)
				{
		            status = deserialise3DBasiAnimationConfiguration(env, jAnimConfiguration, &sceneAnimCfg);
		            if(status == JNI_OK)
		            {
		                status = AX_ReConfigure3DBasicAnimation(ax3DAnim, sceneAnimCfg, (AX_BOOL)startFromCurrentFrame);
						jAnimation->jconfigurationObj = (jint)jconfig;
						AX_SetAnimUserData(ax3DAnim,jAnimation);
		            }
		            else
		            {
		                DAVINCI_AX_DEBUG(( "Java_com_nds_core_daVinci_animation_ThreeDAnimation_natReConfigure failed status - %X",
		                    (int)status));
		            }
				}
        	}
        }
        else
        {
            DAVINCI_AX_DEBUG(( "[JNIAX]:BasicAnimation:natReConfigure(): failed status - %X, jAbstractAnimation [%X], jAnimConfiguration [%X]",
                (int)status, (int)jAbstractAnimation, (int)jAnimConfiguration));
        }
    }
    else
    {
       DAVINCI_AX_DEBUG(( "[JNIAX]:BasicAnimation:natReConfigure(): failed status - %X, jthis [%X], jconfig [%X]",
            (int)status, (int)jthis, (int)jconfig));
    }
    DAVINCI_AX_DEBUG(( "Java_com_nds_core_daVinci_animation_ThreeDAnimation_natReConfigure(): status - %X: Exit", (int)status));

    return status;
}






