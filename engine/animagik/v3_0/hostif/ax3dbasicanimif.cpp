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
#include "axaniminterface.h"
#include "ax3dtype.hpp"
#include "nativeanimobject.hpp"
#include "axabstractanimation.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "dynamicarray.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axbasicanimation.hpp"
#include "ax3dbasicanim.hpp"
#include "axanimator.hpp"
#include "axaniminterface.h"
#include "axsys.hpp"
#include "ax3daniminterface.h"
#include "axlogger.hpp"


AX_ERROR_CODE AX_Create3DBasicAnimation(_out_ AX_3D_BASIC_ANIMATION *animObj)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        *animObj = static_cast<AX_3D_BASIC_ANIMATION>(new AX3DBasicAnimation());

        if(*animObj != NULL)
        {
            errorCode = AX_OK;

            DBG((CVR_MJR, MOD_IF, " 3DBasicAnimation[0X%X] Tag[%d]\n",
                                            *animObj, 
                                            reinterpret_cast<AXAbstractAnimation *>(*animObj)->getUserTag()));            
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

AX_ERROR_CODE AX_Configure3DBasicAnimation(_in_ AX_3D_BASIC_ANIMATION animObj, _in_ AX_3D_ANIMATION_CONFIGURATION config)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AX3DSceneAnimCfg animConfig;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        animConfig.sceneHandle = config.sceneHandle;
        animConfig.startTime = config.startTime;
        animConfig.endTime = config.endTime;
        animConfig.loopPlayMode = config.loopPlayMode;
        animConfig.loopCount = config.loopCount;
        animConfig.srcTexMapList.map = config.srcTexMapList.map;
        animConfig.srcTexMapList.size = config.srcTexMapList.size;

        errorCode = reinterpret_cast<AX3DBasicAnimation *>(animObj)->configure(animConfig);

        DBG((CVR_MJR, MOD_IF, " SceneHdl[0X%X] StartTime[%d] EndTime[%d] LoopPlayMode[%d] LoopCount[%d] MapSize[%d] errorCode[%d]\n",
                                config.sceneHandle, config.startTime, config.endTime, 
                                config.loopPlayMode, config.loopCount, 
                                config.srcTexMapList.size, errorCode));        
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input param Error\n"));
    }

    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, "ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_ReConfigure3DBasicAnimation(_in_ AX_3D_BASIC_ANIMATION animObj, _in_ AX_3D_ANIMATION_CONFIGURATION config, _in_ AX_BOOL startFromCurFrame)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AX3DSceneAnimCfg animConfig;
    DBG((CVR_API, MOD_IF, " Enter\n"));

    if(animObj != NULL)
    {
        animConfig.sceneHandle = config.sceneHandle;
        animConfig.startTime = config.startTime;
        animConfig.endTime = config.endTime;
        animConfig.loopPlayMode = config.loopPlayMode;
        animConfig.loopCount = config.loopCount;
        animConfig.srcTexMapList.map = config.srcTexMapList.map;
        animConfig.srcTexMapList.size = config.srcTexMapList.size;

        errorCode = reinterpret_cast<AX3DBasicAnimation *>(animObj)->reconfigure(animConfig, startFromCurFrame);

        DBG((CVR_MJR, MOD_IF, " SceneHdl[0X%X] StartTime[%d] EndTime[%d] LoopPlayMode[%d] LoopCount[%d] MapSize[%d] errorCode[%d]\n",
                                config.sceneHandle, config.startTime, config.endTime, 
                                config.loopPlayMode, config.loopCount, 
                                config.srcTexMapList.size, errorCode));        
    }
    else
    {
        errorCode = AX_BAD_PARAM;
        DBG((CVR_ERR, MOD_IF, " Input param Error\n"));
    }
    
    if(errorCode != AX_OK)
    {
        DBG((CVR_ERR, MOD_IF, "ErrorCode[%d]\n", errorCode));
    }

    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

AX_ERROR_CODE AX_Get3DBasicAnimConfig(_in_ AX_3D_BASIC_ANIMATION animObj, _out_ AX_3D_ANIMATION_CONFIGURATION *config)
{
    AX_ERROR_CODE errorCode = AX_ERROR;
    AX3DSceneAnimCfg *animConfig;

    DBG((CVR_API, MOD_IF, " Enter\n"));

    
/*
    if((animObj != NULL) && (config != NULL))
    {
        animConfig = &(reinterpret_cast<AX3DBasicAnimation*>(animObj))->getAnimationConfig();

        config->startTime = animConfig.startTime

        config->sceneHandle = animConfig.sceneHandle;
        config->startTime = animConfig.startTime;
        config->endTime = animConfig.endTime;
        config->loopPlayMode = animConfig.loopPlayMode;
        config->loopCount = animConfig.loopCount;
        config->srcTexMapList.map = animConfig.srcTexMapList.map;
        config->srcTexMapList.size = animConfig.srcTexMapList.size;

        errorCode = AX_OK;
    }*/

    DBG((CVR_CTN, MOD_IF, " Unimplemented Code\n"));

    errorCode = AX_OK;
    
    DBG((CVR_API, MOD_IF, " Exit\n"));
    return errorCode;
}

