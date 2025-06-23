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
*  Task/Module Name    :  Basic Animation Module                              *
*  File Name           :  nativebasicanimation.cpp                            *
*  Author              :  Vamsi Krishna Palla                                 *
*  Originated          :                                                      *
*  Description         :  Interface to deal with Basic Animation module       *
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

#include "dv3animhost.h"
#include "axtype.h"
#include "axcompositetype.hpp"
#include "axaniminterface.h"
#include "nativeanimatorimpl.h"
#include "natplane.h"
#include "applog.h"

#define MASK_ALPHA_COMPONENT 0XFF000000
#define MASK_RED_COMPONENT 0X00FF0000
#define MASK_GREEN_COMPONENT 0X0000FF00
#define MASK_BLUE_COMPONENT 0X000000FF

#define EXTRACT_ALPHA_COMPONENT_FROM_COLOR 24
#define EXTRACT_RED_COMPONENT_FROM_COLOR 16
#define EXTRACT_GREEN_COMPONENT_FROM_COLOR 8
#define EXTRACT_BLUE_COMPONENT_FROM_COLOR 0

/********************************************************/
/***************Basic Animation**************************/
/********************************************************/

static jint parseEffects(NatEnv *env, AX_ANIMATION_CONFIGURATION *animConfig, jobject jeffectsList)
{
    jint status = JNI_ERROR;
    jsize listSize = NAT_GET_ARRAY_LEN(env, jeffectsList);
    AX_EFFECT_LIST listEffect = animConfig->listEffect;
    jint effectIndex = 0;
    for(effectIndex = 0; effectIndex < listSize; effectIndex++)
    {
        jobject element =  NAT_GET_OBJECTARRAY_ELEMENT(env, jeffectsList, effectIndex);
        JNI_ANIMATION_EFFECT_OBJREF jeffect = (JNI_ANIMATION_EFFECT_OBJREF)NAT_GET_OBJREF(env, element);
        AX_ERROR_CODE errorCode = AX_ERROR;
        jint type;
        if(jeffect == NULL)
        {
            return errorCode;
        }
        type = NAT_GET_INT(env, jeffect, type);
        switch(type)
        {
            case AX_ANIMATION_EFFECT_MOVE:
            {
                JNI_MOVE_EFFECT *jniMoveEffect = (JNI_MOVE_EFFECT*)jeffect;
                AX_POSITION startPos, endPos;

                startPos.xPos = animConfig->outputStartX;
                startPos.yPos = animConfig->outputStartY;

                endPos.xPos = NAT_GET_INT(env, jniMoveEffect, endx);
                endPos.yPos = NAT_GET_INT(env, jniMoveEffect, endy);

                errorCode = AX_SetMoveEffect(listEffect, startPos, endPos);

                if(errorCode == AX_OK)
                {
                    status = JNI_OK;
                }
            }
            break;

            case AX_ANIMATION_EFFECT_FADE:
            {
                JNI_FADE_EFFECT *jniFadeEffect = (JNI_FADE_EFFECT*)jeffect;
                jint startAlpha = NAT_GET_INT(env, jniFadeEffect, startAlpha);
                jint endAlpha = NAT_GET_INT(env, jniFadeEffect, endAlpha);
                errorCode = AX_SetFadeEffect(listEffect, (AX_UINT8)startAlpha, (AX_UINT8)endAlpha);

                if(errorCode == AX_OK)
                {
                    status = JNI_OK;
                }
            }
            break;

            case AX_ANIMATION_EFFECT_CLIP:
            {
                JNI_CLIP_EFFECT *jniClipEffect = (JNI_CLIP_EFFECT*)jeffect;
                AX_RECT startClipRect, endClipRect;
                jobject rect1 = NAT_GET_OBJECT(env, jniClipEffect, startClipArea, "Ljava/awt/Rectangle;");
                jobject rect2 = NAT_GET_OBJECT(env, jniClipEffect, endClipArea, "Ljava/awt/Rectangle;");                
                JNI_DAVINCI_RECT_OBJREF startClipArea = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, rect1);
                JNI_DAVINCI_RECT_OBJREF endClipArea = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, rect2);

                startClipRect.x = (AX_INT32)NAT_GET_INT(env, startClipArea, x);
                startClipRect.y = (AX_INT32)NAT_GET_INT(env, startClipArea, y);
                startClipRect.width = (AX_INT32)NAT_GET_INT(env, startClipArea, width);
                startClipRect.height = (AX_INT32)NAT_GET_INT(env, startClipArea, height);

                endClipRect.x = (AX_INT32)NAT_GET_INT(env, endClipArea, x);
                endClipRect.y = (AX_INT32)NAT_GET_INT(env, endClipArea, y);
                endClipRect.width = (AX_INT32)NAT_GET_INT(env, endClipArea, width);
                endClipRect.height = (AX_INT32)NAT_GET_INT(env, endClipArea, height);

                errorCode = AX_SetClipEffect(listEffect, startClipRect, endClipRect);

                if(errorCode == AX_OK)
                {
                    status = JNI_OK;
                }
            }
            break;

            case AX_ANIMATION_EFFECT_RECTANGLE:
            {
                JNI_RECTANGLE_EFFECT *jniRectangleEffect = (JNI_RECTANGLE_EFFECT*)jeffect;
                jobject rect1 = NAT_GET_OBJECT(env, jniRectangleEffect, startDestRect, "Ljava/awt/Rectangle;");
                jobject rect2 = NAT_GET_OBJECT(env, jniRectangleEffect, endDestRect, "Ljava/awt/Rectangle;");
                jobject color1 = NAT_GET_OBJECT(env, jniRectangleEffect, startColor, "Ljava/awt/Color;");
                jobject color2 = NAT_GET_OBJECT(env, jniRectangleEffect, endColor, "Ljava/awt/Color;");
                JNI_DAVINCI_RECT_OBJREF startDestRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, rect1);
                JNI_DAVINCI_RECT_OBJREF endDestRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, rect2);
                JNI_COLOR_OBJREF startColor = (JNI_COLOR_OBJREF)NAT_GET_OBJREF(env, color1);
                JNI_COLOR_OBJREF endColor = (JNI_COLOR_OBJREF)NAT_GET_OBJREF(env, color2);
                AX_COLOR_RECT startColRect, endColRect;

                startColRect.color = (NAT_GET_INT(env, startColor, a) << EXTRACT_ALPHA_COMPONENT_FROM_COLOR & MASK_ALPHA_COMPONENT)
                                        | (NAT_GET_INT(env, startColor, r) << EXTRACT_RED_COMPONENT_FROM_COLOR & MASK_RED_COMPONENT)
                                        | (NAT_GET_INT(env, startColor, g) << EXTRACT_GREEN_COMPONENT_FROM_COLOR & MASK_GREEN_COMPONENT)
                                        | (NAT_GET_INT(env, startColor, b) & MASK_BLUE_COMPONENT);

                startColRect.rect.x = (AX_INT32)NAT_GET_INT(env, startDestRect, x);
                startColRect.rect.y = (AX_INT32)NAT_GET_INT(env, startDestRect, y);
                startColRect.rect.width = (AX_INT32)NAT_GET_INT(env, startDestRect, width);
                startColRect.rect.height = (AX_INT32)NAT_GET_INT(env, startDestRect, height);

                endColRect.color = (NAT_GET_INT(env, endColor, a) << EXTRACT_ALPHA_COMPONENT_FROM_COLOR & MASK_ALPHA_COMPONENT)
                                        | (NAT_GET_INT(env, endColor, r) << EXTRACT_RED_COMPONENT_FROM_COLOR & MASK_RED_COMPONENT)
                                        | (NAT_GET_INT(env, endColor, g) << EXTRACT_GREEN_COMPONENT_FROM_COLOR & MASK_GREEN_COMPONENT)
                                        | (NAT_GET_INT(env, endColor, b) & MASK_BLUE_COMPONENT);

                endColRect.rect.x = (AX_INT32)NAT_GET_INT(env, endDestRect, x);
                endColRect.rect.y = (AX_INT32)NAT_GET_INT(env, endDestRect, y);
                endColRect.rect.width = (AX_INT32)NAT_GET_INT(env, endDestRect, width);
                endColRect.rect.height = (AX_INT32)NAT_GET_INT(env, endDestRect, height);

                errorCode = AX_SetRectangleEffect(listEffect, startColRect, endColRect);

                if(errorCode == AX_OK)
                {
                    status = JNI_OK;
                }
            }
            break;

            case AX_ANIMATION_EFFECT_WINDOW:
            {
                JNI_WINDOW_EFFECT *jniWindowEffect = (JNI_WINDOW_EFFECT*)jeffect;
                jobject dstRect1 = NAT_GET_OBJECT(env, jniWindowEffect, startDestWindow, "Ljava/awt/Rectangle;");
                jobject dstRect2 = NAT_GET_OBJECT(env, jniWindowEffect, endDestWindow, "Ljava/awt/Rectangle;");
                jobject srcRect1 = NAT_GET_OBJECT(env, jniWindowEffect, startSourceWindow, "Ljava/awt/Rectangle;");
                jobject srcRect2 = NAT_GET_OBJECT(env, jniWindowEffect, endSourceWindow, "Ljava/awt/Rectangle;");
                JNI_DAVINCI_RECT_OBJREF startDestWindow = (JNI_DAVINCI_RECT_OBJREF )NAT_GET_OBJREF(env, dstRect1);
                JNI_DAVINCI_RECT_OBJREF startSourceWindow = (JNI_DAVINCI_RECT_OBJREF )NAT_GET_OBJREF(env, srcRect1);
                JNI_DAVINCI_RECT_OBJREF endDestWindow = (JNI_DAVINCI_RECT_OBJREF )NAT_GET_OBJREF(env, dstRect2);
                JNI_DAVINCI_RECT_OBJREF endSourceWindow = (JNI_DAVINCI_RECT_OBJREF )NAT_GET_OBJREF(env, srcRect2);
                AX_WINDOW_PROPERTIES start, end;

                start.dstRect.x = (AX_INT32)NAT_GET_INT(env, startDestWindow, x);
                start.dstRect.y = (AX_INT32)NAT_GET_INT(env, startDestWindow, y);
                start.dstRect.width = (AX_INT32)NAT_GET_INT(env, startDestWindow, width);
                start.dstRect.height = (AX_INT32)NAT_GET_INT(env, startDestWindow, height);

                start.srcRect.x = (AX_INT32)NAT_GET_INT(env, startSourceWindow, x);
                start.srcRect.y = (AX_INT32)NAT_GET_INT(env, startSourceWindow, y);
                start.srcRect.width = (AX_INT32)NAT_GET_INT(env, startSourceWindow, width);
                start.srcRect.height = (AX_INT32)NAT_GET_INT(env, startSourceWindow, height);

                end.dstRect.x = (AX_INT32)NAT_GET_INT(env, endDestWindow, x);
                end.dstRect.y = (AX_INT32)NAT_GET_INT(env, endDestWindow, y);
                end.dstRect.width = (AX_INT32)NAT_GET_INT(env, endDestWindow, width);
                end.dstRect.height = (AX_INT32)NAT_GET_INT(env, endDestWindow, height);

                end.srcRect.x = (AX_INT32)NAT_GET_INT(env, endSourceWindow, x);
                end.srcRect.y = (AX_INT32)NAT_GET_INT(env, endSourceWindow, y);
                end.srcRect.width = (AX_INT32)NAT_GET_INT(env, endSourceWindow, width);
                end.srcRect.height = (AX_INT32)NAT_GET_INT(env, endSourceWindow, height);

                errorCode = AX_SetWindowEffect(listEffect, start, end);

                if(errorCode == AX_OK)
                {
                    status = JNI_OK;
                }
            }
            break;
            case AX_ANIMATION_EFFECT_MULTIFRAME:
            {
                jint sourceeffectIndex = 0;
                JNI_MULTIFRAME_EFFECT *jniMultiframeEffect = (JNI_MULTIFRAME_EFFECT*)jeffect;

                jobject sourceList = NAT_GET_OBJECT(env, jniMultiframeEffect, sourceList, "Lcom/nds/core/daVinci/animation/AnimationSource;");
                jsize anmationSourceCount = NAT_GET_ARRAY_LEN(env, sourceList);

                if(anmationSourceCount > 0)
                {
                    AX_IMAGE_STRUCT *srcImageFrame = APIMalloc ( sizeof(AX_IMAGE_STRUCT) * anmationSourceCount);

                    for(sourceeffectIndex = 0; sourceeffectIndex < anmationSourceCount; sourceeffectIndex++)
                    {
                        
                        jobject rectangle = 0;
                        JNI_DAVINCI_RECT_OBJREF inputRect = (JNI_DAVINCI_RECT_OBJREF)NULLVAL;

                        jobject sourceObject = NAT_GET_OBJECTARRAY_ELEMENT(env, sourceList, sourceeffectIndex);
                        JNI_ANIMATION_SOURCE_OBJREF jAnimationSource = (JNI_ANIMATION_SOURCE_OBJREF)NAT_GET_OBJREF(env, sourceObject);
                        
                        jobject canvasObject = NAT_GET_OBJECT(env, jAnimationSource, canvasObj, "Lcom/nds/cor/daVinci/Canvas;");
                        GET_JNI_CANVAS_OBJPTR(canvasObject, bitmapBuffer);

                        rectangle = (jobject)NAT_GET_OBJECT(env, jAnimationSource, srcArea, "Ljava/awt/Rectangle;");
                        inputRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, rectangle);

                        IF_JNI_CANVAS_INVALID(bitmapBuffer)
                        {
                            AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:parseEffects(): AX_ANIMATION_EFFECT_MULTIFRAME failed, invalid source"));
                            break;
                        }

                        if(inputRect != NULL)
                        {
                            DavinciCanvas *canvas = (DavinciCanvas *)GET_DAVINCI_CANVAS_REF(bitmapBuffer);


                            APIDavinci_GetRealCanvasDimensions(canvas, (LONG *)&srcImageFrame[sourceeffectIndex].bitmapWidth, (LONG *)&srcImageFrame[sourceeffectIndex].bitmapHeight);

                            srcImageFrame[sourceeffectIndex].bitmap = canvas;
                            srcImageFrame[sourceeffectIndex].inputRect.x = NAT_GET_INT(env, inputRect, x);
                            srcImageFrame[sourceeffectIndex].inputRect.y = NAT_GET_INT(env, inputRect, y);
                            srcImageFrame[sourceeffectIndex].inputRect.width = NAT_GET_INT(env, inputRect, width);
                            srcImageFrame[sourceeffectIndex].inputRect.height = NAT_GET_INT(env, inputRect, height);
                            srcImageFrame[sourceeffectIndex].pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
                        }
                        else
                        {
                            AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:parseEffects(): AX_ANIMATION_EFFECT_MULTIFRAME failed, invalid source"));
                            break;
                        }
                    }

                    errorCode = AX_SetMultiFrameEffect(listEffect, srcImageFrame, sourceeffectIndex);

                    if(errorCode == AX_OK)
                    {
                        status = JNI_OK;
                    }

                    APIFree(srcImageFrame);
                }
                else
                {
                    AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:parseEffects(): AX_ANIMATION_EFFECT_MULTIFRAME failed, animation source count is 0"));
                }
            }
            break;

            default:
                AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:parseEffects(): effect[%X] is notsupported", type));
        }
    }
    return status;
}

static  jint deserialiseBasiAnimationConfiguration(NatEnv *env, JNI_ANIMATION_CONFIGURATION *jAnimConfiguration, AX_ANIMATION_CONFIGURATION *axAnimationConfiguration)
{
    jint status = JNI_OK;
    AX_IMAGE_STRUCT planeObject = { 0 };
    AX_IMAGE_STRUCT srcObj = { 0 };
    jobject plane = 0;
    jobject effectList = 0;
    jobject animSource = (jobject)NAT_GET_OBJECT(env, jAnimConfiguration, source, "Lcom/nds/core/daVinci/animation/AnimationSource;");
    jobject animDest = (jobject)NAT_GET_OBJECT(env, jAnimConfiguration, destination, "Lcom/nds/core/daVinci/animation/AnimationDestination;");
    JNI_ANIMATION_SOURCE_OBJREF jAnimationSource = (JNI_ANIMATION_SOURCE_OBJREF)NAT_GET_OBJREF(env , animSource);
    JNI_ANIMATION_DESTINATION_OBJREF jAnimDest = (JNI_ANIMATION_DESTINATION_OBJREF)NAT_GET_OBJREF(env , animDest);

    if(jAnimationSource != NULL)
    {
        jobject canvasObject = (jobject)NAT_GET_OBJECT(env, jAnimationSource, canvasObj, "Lcom/nds/cor/daVinci/Canvas;");
        GET_JNI_CANVAS_OBJPTR(canvasObject, bitmapBuffer);
        
        jobject rectangle = (jobject)NAT_GET_OBJECT(env, jAnimationSource, srcArea, "Ljava/awt/Rectangle;");
        JNI_DAVINCI_RECT_OBJREF inputRect = (JNI_DAVINCI_RECT_OBJREF )NAT_GET_OBJREF(env, rectangle);

        IF_JNI_CANVAS_INVALID(bitmapBuffer)
        {
            AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:deserialiseBasiAnimationConfiguration failed, invalid source"));
        }
        else if (inputRect != NULL)
        {
            DavinciCanvas *canvas = (DavinciCanvas *)GET_DAVINCI_CANVAS_REF(bitmapBuffer);

            APIDavinci_GetRealCanvasDimensions(canvas, (LONG *)&srcObj.bitmapWidth, (LONG *)&srcObj.bitmapHeight);

            srcObj.bitmap = canvas;
            srcObj.inputRect.x = NAT_GET_INT(env, inputRect, x);
            srcObj.inputRect.y = NAT_GET_INT(env, inputRect, y);
            srcObj.inputRect.width = NAT_GET_INT(env, inputRect, width);
            srcObj.inputRect.height = NAT_GET_INT(env, inputRect, height);
            srcObj.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
        }
    }
    if (jAnimDest != NULL)
    {
       plane = (jobject)NAT_GET_OBJECT(env, jAnimDest, planeObj, "Lcom/nds/core/daVinci/planemanager/Plane;");
    }    

    if((jAnimDest != NULL) && (plane != 0))
    {
        JNI_PLANE_OBJREF planeObjectReference = NULL;
        jint disposed = 0;
        jint id = 0;

        planeObjectReference = (JNI_PLANE_OBJREF)NAT_GET_OBJREF(env, plane);
        disposed = NAT_GET_INT(env, planeObjectReference, disposed);
        id = NAT_GET_INT(env, planeObjectReference, id);
        if (planeObjectReference != NULL && disposed == 0) 
        {
            planeObject = davinciAnimagik_ConvertPlaneToAnimImage((void *)id);
        }    
    }
    else
    {
        planeObject = davinciAnimagik_ConvertPlaneToAnimImage(NULL);
    }

    axAnimationConfiguration->dstImage = planeObject;
    axAnimationConfiguration->duration = NAT_GET_INT(env, jAnimConfiguration, duration);
    axAnimationConfiguration->loopCount = NAT_GET_INT(env, jAnimConfiguration, loopCount);
    axAnimationConfiguration->loopPlayMode = (AX_ANIM_LOOP_PLAY_MODE)NAT_GET_INT(env, jAnimConfiguration, loopPlay);
    axAnimationConfiguration->outputHeight = NAT_GET_INT(env, jAnimConfiguration, outputStartheight);
    axAnimationConfiguration->outputWidth = NAT_GET_INT(env, jAnimConfiguration, outputStartWidth);
    axAnimationConfiguration->outputStartX = NAT_GET_INT(env, jAnimConfiguration, outputStartX);
    axAnimationConfiguration->outputStartY = NAT_GET_INT(env, jAnimConfiguration, outputStartY);
    axAnimationConfiguration->progressionType = (AX_ANIMATION_PROGRESSION_TYPE)NAT_GET_INT(env, jAnimConfiguration, progressionType);
    axAnimationConfiguration->retainFrame = (AX_BOOL)NAT_GET_INT(env, jAnimConfiguration, retainLastFrame);
    axAnimationConfiguration->srcImage = srcObj;

    AX_CreateEffectList(&axAnimationConfiguration->listEffect);

    effectList = NAT_GET_OBJECT(env, jAnimConfiguration, effectsList, "Lcom/com/nds/core/daVinci/animation/AbstractEffect");
    status = parseEffects(env, axAnimationConfiguration, effectList);
    if(status != JNI_OK)
    {
        AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natConfigure():deserialiseBasiAnimationConfiguration failed!!! "));
    }

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_BasicAnimation_natConfigure(NatEnv *env , jobject jthis, jobject jconfig)
{
    jint status = JNI_ERROR;
    if((jthis != (jobject)NULL) && (jconfig != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_ANIMATION_CONFIGURATION_OBJREF jAnimConfiguration = (JNI_ANIMATION_CONFIGURATION_OBJREF)NAT_GET_OBJREF(env, jconfig);

        if((jAbstractAnimation != NULL) && (jAnimConfiguration != NULL))
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            if(jAnimation != NULL)
            {
                AX_BASIC_ANIMATION basicAnimation = (AX_BASIC_ANIMATION)jAnimation->nativeabstractanimationObj;
                AX_ANIMATION_CONFIGURATION axAnimationConfiguration = { {0}, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, {0} };

                if(basicAnimation != NULL)
                {
                    status = deserialiseBasiAnimationConfiguration(env, jAnimConfiguration, &axAnimationConfiguration);
                    if(status == JNI_OK)
                    {
                        status = AX_ConfigureBasicAnimation(basicAnimation, axAnimationConfiguration);
                        jAnimation->jconfigurationObj = (jint)jconfig;
                        AX_SetAnimUserData(basicAnimation, jAnimation);
                    }
                    else
                    {
                        AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natConfigure():deserialiseBasiAnimationConfiguration failed!!! status - %X",
                            (int)status));
                    }
                }
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natConfigure(): failed!!! status - %X, jAbstractAnimation [%X], jAnimConfiguration [%X]",
                (int)status, (int)jAbstractAnimation, (int)jAnimConfiguration));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natConfigure(): failed!!! status - %X, jthis [%X], jconfig [%X]",
            (int)status, (int)jthis, (int)jconfig));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:BasicAnimation:natConfigure(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_BasicAnimation_natCreate(NatEnv *env , jobject jthis)
{
    jint status = JNI_ERROR;

    if(jthis != 0)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);

        animGlobalEnv = env;
        if(jAbstractAnimation != NULL)
        {
            AX_BASIC_ANIMATION axBasicAnimation = NULL;

            AX_CreateBasicAnimation(&axBasicAnimation);
            if(axBasicAnimation != NULL)
            {
                JNI_ANIMATION *jniAnimation = (JNI_ANIMATION *)APIMalloc(sizeof(JNI_ANIMATION));

                if(jniAnimation != NULL)
                {
                    memset(jniAnimation, 0, sizeof(JNI_ANIMATION));
                    jthis = NAT_SET_PERSIST_OBJECT(env, jthis);
                    jniAnimation->javaabstractanimationObj = (int)jthis;
                    jniAnimation->nativeabstractanimationObj = (int)axBasicAnimation;
					jniAnimation->isAnimationDestroyed = NAT_FALSE;
                    jniAnimation->next = NULL;
                    NAT_SET_INT( env, jAbstractAnimation, nativeUserData, (int)jniAnimation);
                    AX_SetAnimUserData(axBasicAnimation, jniAnimation);

                    status = JNI_OK;
                }
            }
            else
            {
                AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natCreate(): failed!!! status - %X", (int)status));
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natCreate(): failed!!! status - %X, jAbstractAnimation [%X]", (int)status, (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natCreate(): failed!!! status - %X, jthis [%X]", (int)status, (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:BasicAnimation:natCreate(): status - %X", (int)status));
    return status;
}

NATEXPORT jobject NATCALL Java_com_nds_core_daVinci_animation_BasicAnimation_natGetCurrentConfig(NatEnv *env , jobject jthis)
{
    jobject jAnimationConfiguration = (jobject)NULL;

    if(jthis != (jobject)NULL)
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);

        if(jAbstractAnimation != NULL)
        {
            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);
            if(jAnimation != NULL)
            {
                jAnimationConfiguration = (jobject)(jAnimation->jconfigurationObj);
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natGetCurrentConfig(): failed !!!!!, jAbstractAnimation [%X]",
                (int)jAbstractAnimation));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natGetCurrentConfig(): failed !!!!!, jthis [%X]",
             (int)jthis));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:BasicAnimation:natGetCurrentConfig():  jAnimationConfiguration[%X]",
                            (int)jAnimationConfiguration));
    return jAnimationConfiguration;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_BasicAnimation_natReConfigure(NatEnv *env , jobject jthis, jobject jconfig, jboolean startFromCurrentFrame)
{
    jint status = JNI_ERROR;
    if((jthis != (jobject)NULL) && (jconfig != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        JNI_ANIMATION_CONFIGURATION_OBJREF jAnimConfiguration = (JNI_ANIMATION_CONFIGURATION_OBJREF)NAT_GET_OBJREF(env, jconfig);
        if((jAbstractAnimation != NULL) && (jAnimConfiguration != NULL))
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);
            if(jAnimation != NULL)
            {
                AX_BASIC_ANIMATION basicAnimation = (AX_BASIC_ANIMATION)jAnimation->nativeabstractanimationObj;
                AX_ANIMATION_CONFIGURATION axAnimationConfiguration = { {0}, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, {0} };
                if(basicAnimation != NULL)
                {
                    status = deserialiseBasiAnimationConfiguration(env, jAnimConfiguration, &axAnimationConfiguration);
                    if(status == JNI_OK)
                    {
                        status = AX_ReConfigureBasicAnimation(basicAnimation, axAnimationConfiguration, (AX_BOOL)startFromCurrentFrame);
                        jAnimation->jconfigurationObj = (jint)jconfig;
                        AX_SetAnimUserData(basicAnimation, jAnimation);
                    }
                    else
                    {
                        AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natReConfigure():deserialiseBasiAnimationConfiguration failed status - %X",
                            (int)status));
                    }
                }
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natReConfigure(): failed status - %X, jAbstractAnimation [%X], jAnimConfiguration [%X]",
                (int)status, (int)jAbstractAnimation, (int)jAnimConfiguration));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natReConfigure(): failed status - %X, jthis [%X], jconfig [%X]",
            (int)status, (int)jthis, (int)jconfig));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:BasicAnimation:natReConfigure(): status - %X", (int)status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_BasicAnimation_natSetLastFrameCache(NatEnv *env , jobject jthis, jobject lastFrameCache)
{
    jint status = JNI_ERROR;

    if((jthis != (jobject)NULL) && (lastFrameCache != (jobject)NULL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);
        
        GET_JNI_CANVAS_OBJPTR(lastFrameCache, jniLastFrameCacheRef);

        if(jAbstractAnimation != NULL)
        {
            IF_JNI_CANVAS_INVALID(jniLastFrameCacheRef)
            {
                AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natSetLastFrameCache failed, invalid source"));
            }
            else
            {

                JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);
                if(jAnimation != NULL)
                {
                    AX_BASIC_ANIMATION basicAnimation = (AX_BASIC_ANIMATION)jAnimation->nativeabstractanimationObj;
                    DavinciCanvas  *davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniLastFrameCacheRef);
                    AX_IMAGE_STRUCT imageInfo = { 0 };
                    if((basicAnimation != NULL) && (davinciCanvasReference != NULL))
                    {
                        APIDavinci_GetRealCanvasDimensions(davinciCanvasReference, (LONG *)&imageInfo.bitmapWidth, (LONG *)&imageInfo.bitmapHeight);

                        imageInfo.bitmap = davinciCanvasReference;
                        imageInfo.inputRect.x = 0;
                        imageInfo.inputRect.y = 0;
                        imageInfo.inputRect.width = imageInfo.bitmapWidth;
                        imageInfo.inputRect.height = imageInfo.bitmapHeight;
                        imageInfo.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;

                        status = AX_SetLastFrameCacheCanvas(basicAnimation, &imageInfo);
                    }
                }
            }
        }
        else
        {
            AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natSetInitialFrameBackground():1 Failed!!! jAbstractAnimation[%X], jniLastFrameCacheRef[%X]\n",
                (int)jthis, (int)lastFrameCache));
        }
    }
    else
    {
        AX_DEBUG_ERROR(("[JNIAX]:BasicAnimation:natSetInitialFrameBackground():2 Failed!!! jthis[%X], lastFrameCache[%X]\n",
            (int)jthis, (int)lastFrameCache));
    }
    DAVINCI_AX_DEBUG(("[JNIAX]:BasicAnimation:natSetLastFrameCache(): status - %X", (int)status));

    return status;
}


NATEXPORT jint NATCALL Java_com_nds_core_daVinci_animation_BasicAnimation_natGetAnimationCurrentBounds(NatEnv *env, jobject jthis, jobject jBoundaryRect)
{
    jint status = JNI_ERROR;

    if((jthis != (jobject)NULL) && (jBoundaryRect !=  (jobject)NULLVAL))
    {
        JNI_ABSTRACT_ANIMATION_OBJREF jAbstractAnimation = (JNI_ABSTRACT_ANIMATION_OBJREF )NAT_GET_OBJREF(env, jthis);

        JNI_DAVINCI_RECT_OBJREF jRect = (JNI_DAVINCI_RECT_OBJREF)NAT_GET_OBJREF(env, jBoundaryRect);
        
        if((jAbstractAnimation != NULL) && (jRect != NULL))
        {

            JNI_ANIMATION *jAnimation = (JNI_ANIMATION *) NAT_GET_INT(env, jAbstractAnimation, nativeUserData);

            if(jAnimation != NULL)
            {
                AX_BASIC_ANIMATION basicAnimation = (AX_BASIC_ANIMATION)jAnimation->nativeabstractanimationObj;
                if(basicAnimation != NULL)
                {
                    AX_RECT rect;
                    /* get current frame */    
                    status = AX_GetAnimationCurrentBounds(basicAnimation, &rect);
                    NAT_SET_INT(env, jRect, x, rect.x);
                    NAT_SET_INT(env, jRect, y, rect.y);
                    NAT_SET_INT(env, jRect, width, rect.width);
                    NAT_SET_INT(env, jRect, height, rect.height);
                    status = (status == AX_OK) ? JNI_OK : JNI_ERROR;
                }
            }
        }        
    }    
    return status;
}


