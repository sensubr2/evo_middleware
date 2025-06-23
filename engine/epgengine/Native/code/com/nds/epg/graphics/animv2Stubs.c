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
#include "nat.h"
#include "vm_defs.h"
#include "startup.h"
#include "load.h"
//#include "jni.h"
#include "natutil.h"
#include "nds_comm.h"

#include "api_ieng.h"
#include "api_dvci.h"
#include "apiinit.h"
#include "davinciapi.h"
#include "natdavinci.h"
#include "natdata_mchai.h"

/* stubs AE in native layer on disabling FEATURE_ANIMAGIK */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natCreateAnimation(NatEnv *env, jobject jthis, jobject jAnimObj)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natReConfigureAnimation(NatEnv *env, jobject jthis, jobject jAnimObj, jboolean arg1)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natStartAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natStopAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natPauseAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natResumeAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natDestroyAnimation(NatEnv *env, jobject jthis, jint jAnimTag, jobject jAppDestCanvas)
    {
        return JNI_ERROR;
    }
/* destroy all existing animations */
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natDestroyAllAnimation(NatEnv *env, jclass thisClass)
    {
        return JNI_ERROR;
    }

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationStatusLisenter(NatEnv *env, jclass thisClass, jobject jAnimationStatusCallBack)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationBoundary(NatEnv *env, jclass thisClass, jint animTag, jobject jBoundaryRect)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationStatus(NatEnv *env, jclass thisClass, jint aniStatusMask)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natGetAnimationZIndex(NatEnv *env, jobject jthis, jobject jAnimObj)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natGetAnimationCurrentBounds(NatEnv *env, jobject jthis,  jint jAnimatioTag, jobject jCurrentBound)
    {
        return JNI_ERROR;
    }
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSetAnimationZIndex(NatEnv *env, jobject jthis, jobject jAnimObj, jint jgroupIndex)
 {
    return JNI_ERROR;
 }

 NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natSendToBack(NatEnv *env, jobject jthis, jobject jAnimObj)
{
    return JNI_ERROR;
}

 NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natBringToFront(NatEnv *env, jobject jthis, jobject jAnimObj)
{
    return JNI_ERROR;
}

/*Animation group*/
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natCreateAnimationGroup(NatEnv *env , jobject jthis, jobject jAnimGrpObj)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natAddAnimation(NatEnv *env , jobject jthis, jint jGroupID, jobject jAnimObj)
{
    return JNI_ERROR;
}
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natgetCount(NatEnv *env , jobject jthis, jint jGroupID, jobject jAnimationCount)
{
    return JNI_ERROR;
}
NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natRemoveAnimation(NatEnv *env , jobject jthis, jint jGroupID, jobject jAnimObj)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natRemoveAllAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natSetGroupZIndex(NatEnv *env , jobject jthis, jint jGroupID, jint jGrpNewIndex)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natSendToBack(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natBringToFront(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natStartAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natPauseAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natResumeAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natStopAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natDestroyAnimation(NatEnv *env , jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natDisposeGroup(NatEnv *env , jobject jthis, jobject jAnimGrpObj)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natHideAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_Animation_natShowAnimation(NatEnv *env, jobject jthis, jint jAnimTag)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natHideAnimation(NatEnv *env, jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

NATEXPORT jint NATCALL Java_com_nds_core_epg_graphics_animation_AnimationGroup_natShowAnimation(NatEnv *env, jobject jthis, jint jGroupID)
{
    return JNI_ERROR;
}

