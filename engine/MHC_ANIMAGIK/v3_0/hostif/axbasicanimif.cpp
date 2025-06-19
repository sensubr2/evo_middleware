/*****************************************************************************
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
 *  Description         :  Implementation for host interaction
 *  File Name           :  axhostinterface.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "axinterpolator.hpp"
#include "aximage.hpp"
#include "axanimatorstate.hpp"
#include "axclient.hpp"
#include "nativeanimobject.hpp"
#include "axabstractanimation.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "dynamicarray.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axbasicanimation.hpp"
#include "axanimator.hpp"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "axlogger.hpp"

/***************************************************************************************************************************
 *
 *  Function Name : AX_GetAnimationCurrentBounds
 *
 *  Description   : API to get the current animation boundary area. 
 *
 *  Parameters    :
 *                  <IN>   animObj : Animation object.
 *                  <IN>   currentBounds  : current animation boundary area.
 *
 *  Returns       : Returns AX_ERROR_CODE
 * 
 **************************************************************************************************************************/
AX_ERROR_CODE AX_GetAnimationCurrentBounds(_in_ AX_BASIC_ANIMATION animObj, _in_ AX_RECT *currentBounds)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));
    
    if((animObj != NULL) && (currentBounds != NULL))
    {
        errorCode = reinterpret_cast<AXBasicAnimation *>(animObj)->getAnimationCurrentBounds(currentBounds);
        
        DBG((CVR_MJR, MOD_IF, " CurrentBounds[%d %d %d %d] errorCode[%d]\n", 
                                                currentBounds->x,
                                                currentBounds->y,
                                                currentBounds->width,
                                                currentBounds->height, 
                                                errorCode));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input param Error\n"));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_IF, " Exit\n"));
    
    return errorCode;	
}

/*Basic Animation*/
AX_ERROR_CODE AX_CreateBasicAnimation(_out_ AX_BASIC_ANIMATION *animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;

    DBG((CVR_API, MOD_IF, " Enter\n"));
    
    if(animObj != NULL)
    {
        *animObj = static_cast<AX_BASIC_ANIMATION>(new AXBasicAnimation());

        if(*animObj != NULL)
        {
            errorCode = AX_OK;

            DBG((CVR_MJR, MOD_IF, " BasicAnimation[0X%X] Tag[%d]\n",
                                            *animObj, 
                                            reinterpret_cast<AXBasicAnimation *>(*animObj)->getUserTag()));            
        }
        else
        {
            errorCode = AX_ERROR_NO_MEM;
            DBG((CVR_ERR, MOD_IF, " Object Creation Failed\n"));
        }

    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input param Error\n"));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_ConfigureBasicAnimation(_in_ AX_BASIC_ANIMATION animObj, _in_ AX_ANIMATION_CONFIGURATION config)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXAnimationConfiguration animConfig;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));
    if((animObj != NULL) 
            && (config.listEffect != NULL) 
            && (config.duration > 0) 
            && (config.dstImage.imageHandle != 0))
    {
        animConfig.listEffect = reinterpret_cast<AXEffectList*> (config.listEffect);
        if(animConfig.listEffect->isEmpty() != AX_TRUE)
        {
            animConfig.srcImage.setParams(config.srcImage);
            animConfig.dstImage.setParams(config.dstImage);
            animConfig.duration = config.duration;
            animConfig.loopCount = config.loopCount;
            animConfig.loopPlayMode = config.loopPlayMode;
            animConfig.outputStartX = config.outputStartX;
            animConfig.outputStartY = config.outputStartY;
            animConfig.outputStartWidth = config.outputWidth;
            animConfig.outputStartHeight = config.outputHeight;
            animConfig.progressionType = config.progressionType;
            animConfig.retainFrame = config.retainFrame;

            errorCode = reinterpret_cast<AXBasicAnimation *>(animObj)->configure(animConfig);

            DBG((CVR_MJR, MOD_IF, " animObj[0x%X] duration[%d] loopCount[%d] loopPlayMode[%d] Display[%d %d %d %d] Progression[%d] RetainFrame[%d]\n",
                                    animObj, animConfig.duration, animConfig.loopCount,
                                    animConfig.loopPlayMode, animConfig.outputStartX, animConfig.outputStartY,
                                    animConfig.outputStartWidth, animConfig.outputStartHeight,
                                    animConfig.progressionType, animConfig.retainFrame));
        }
        else
        {
            errorCode = AX_BAD_PARAM;
            DBG((CVR_ERR, MOD_IF, " Effect List is Empty\n"));
        }
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " CONFIG ERROR animObj[%p] EffectList[%p] Duration[%d] destImageHandle[%p]\n",
                                animObj, config.listEffect,
                                config.duration, config.dstImage.imageHandle));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, "ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_ReConfigureBasicAnimation(_in_ AX_BASIC_ANIMATION animObj, _in_ AX_ANIMATION_CONFIGURATION config, _in_ AX_BOOL startFromCurFrame)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXAnimationConfiguration animConfig;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) 
            && (config.listEffect != NULL) 
            && (config.duration > 0)
            && (config.dstImage.imageHandle != 0))
    {
        animConfig.listEffect = reinterpret_cast<AXEffectList*> (config.listEffect);
        if(animConfig.listEffect->isEmpty() != AX_TRUE)
        {
            animConfig.srcImage.setParams(config.srcImage);
            animConfig.dstImage.setParams(config.dstImage);
            animConfig.duration = config.duration;

            animConfig.loopCount = config.loopCount;
            animConfig.loopPlayMode = config.loopPlayMode;
            animConfig.outputStartX = config.outputStartX;
            animConfig.outputStartY = config.outputStartY;
            animConfig.outputStartWidth = config.outputWidth;
            animConfig.outputStartHeight = config.outputHeight;
            animConfig.progressionType = config.progressionType;
            animConfig.retainFrame = config.retainFrame;

            errorCode = reinterpret_cast<AXBasicAnimation *>(animObj)->reconfigure(animConfig, startFromCurFrame);

            DBG((CVR_MJR, MOD_IF, " animObj[0x%X] duration[%d] loopCount[%d] loopPlayMode[%d] Display[%d %d %d %d] Progression[%d] RetainFrame[%d]\n",
                                    animObj, animConfig.duration, animConfig.loopCount,
                                    animConfig.loopPlayMode, animConfig.outputStartX, animConfig.outputStartY,
                                    animConfig.outputStartWidth, animConfig.outputStartHeight,
                                    animConfig.progressionType, animConfig.retainFrame));
        }
        else
        {
            errorCode = AX_BAD_PARAM;
            DBG((CVR_ERR, MOD_IF, " Effect List is Empty\n"));
        }
        
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " RECONFIG ERROR animObj[%p] EffectList[%p] Duration[%d] destImageHandle[%p]\n",
                                animObj, config.listEffect,
                                config.duration, config.dstImage.imageHandle));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_SetLastFrameCacheCanvas(_in_ AX_BASIC_ANIMATION animObj, _in_ AX_IMAGE_STRUCT *lastFrameToCache)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXImage cacheCanvas;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && lastFrameToCache != NULL)
    {
        cacheCanvas.setParams(*lastFrameToCache);

        errorCode = reinterpret_cast<AXBasicAnimation *>(animObj)->setLastFrameCache(&cacheCanvas);

        DBG((CVR_MJR, MOD_IF, " animObj[0x%X] \n", animObj));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " animObj[%p] lastFrameToCache[%p] \n",
                                animObj, lastFrameToCache));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_MJR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_GetBasicAnimConfig(_in_ AX_BASIC_ANIMATION animObj, _out_ AX_ANIMATION_CONFIGURATION *config)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXAnimationConfiguration animConfig;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    if((animObj != NULL) && (config != NULL))
    {
        animConfig = reinterpret_cast<AXBasicAnimation *>(animObj)->getAnimationConfig();

        DBG((CVR_MJR, MOD_IF, " animObj[0x%X] duration[%d] loopCount[%d] loopPlayMode[%d] Display[%d %d %d %d] Progression[%d] RetainFrame[%d]\n",
                                    animObj, animConfig.duration, animConfig.loopCount,
                                    animConfig.loopPlayMode, animConfig.outputStartX, animConfig.outputStartY,
                                    animConfig.outputStartWidth, animConfig.outputStartHeight,
                                    animConfig.progressionType, animConfig.retainFrame));

        config->dstImage.bitmapWidth = animConfig.dstImage.getBitmapWidth();
        config->dstImage.bitmapHeight = animConfig.dstImage.getBitmapHeight();
        config->dstImage.inputRect.x = animConfig.dstImage.getInputRect().x;
        config->dstImage.inputRect.y = animConfig.dstImage.getInputRect().y;
        config->dstImage.inputRect.width = animConfig.dstImage.getInputRect().width;
        config->dstImage.inputRect.height = animConfig.dstImage.getInputRect().height;
        config->dstImage.pixelFormat = animConfig.dstImage.getPixelFormat();
        config->dstImage.bitmap = animConfig.dstImage.getBitmapBuffer();
        config->dstImage.paletteData = animConfig.dstImage.getPaletteData();
        config->dstImage.userData = animConfig.dstImage.getUserData();
        config->dstImage.imageHandle = animConfig.dstImage.getImageHandle();

        config->srcImage.bitmapWidth = animConfig.srcImage.getBitmapWidth();
        config->srcImage.bitmapHeight = animConfig.srcImage.getBitmapHeight();
        config->srcImage.inputRect.x = animConfig.srcImage.getInputRect().x;
        config->srcImage.inputRect.y = animConfig.srcImage.getInputRect().y;
        config->srcImage.inputRect.width = animConfig.srcImage.getInputRect().width;
        config->srcImage.inputRect.height = animConfig.srcImage.getInputRect().height;
        config->srcImage.pixelFormat = animConfig.srcImage.getPixelFormat();
        config->srcImage.bitmap = animConfig.srcImage.getBitmapBuffer();
        config->srcImage.paletteData = animConfig.srcImage.getPaletteData();
        config->srcImage.userData = animConfig.srcImage.getUserData();
        config->srcImage.imageHandle = animConfig.srcImage.getImageHandle();

        config->duration = animConfig.duration;
        config->listEffect = static_cast<AX_EFFECT_LIST>(animConfig.listEffect);
        config->loopCount = animConfig.loopCount;
        config->loopPlayMode = animConfig.loopPlayMode;
        config->outputStartX = animConfig.outputStartX;
        config->outputStartY = animConfig.outputStartY;
        config->outputWidth = animConfig.outputStartWidth;
        config->outputHeight = animConfig.outputStartHeight;
        config->progressionType = animConfig.progressionType;
        config->retainFrame = animConfig.retainFrame;

        errorCode = AX_OK;
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " animObj[%p] config[%p] \n",
                                                    animObj, config));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_SetBasicAnimBoundary(_in_ AX_BASIC_ANIMATION animObj, _in_ AX_RECT boundary)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AXRect boundRect(boundary);
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        errorCode = reinterpret_cast<AXBasicAnimation *>(animObj)->setAnimationBoundary(boundRect);

        DBG((CVR_MJR, MOD_IF, " animObj[0x%X] BoundRect[%d %d %d %d] errorCode[%d]\n", 
                                            animObj, boundRect.x, boundRect.y,
                                            boundRect.width, boundRect.height, errorCode));
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input param Error\n"));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, " ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

