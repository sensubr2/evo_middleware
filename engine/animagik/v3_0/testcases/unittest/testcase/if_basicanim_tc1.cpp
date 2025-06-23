#include "stdafx.h"
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "axinterpolator.hpp"
#include "nativeanimobject.hpp"
#include "axclient.hpp"
#include "aximage.hpp"
#include "axaniminterface.h"
#include "axhostinterface.h"
#include "dynamicarray.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "axbasicanimation.hpp"
#include "axabstracteffect.hpp"
#include "axanimatorstate.hpp"
#include "axanimator.hpp"
#include "axutil.hpp"
#include "axhost.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"


static AX_ERROR_CODE renderImage(AX_BLIT_STRUCT* aeBlitStructArray, AX_UINT8 numOfOps)
{
    return AX_OK;
}

static void unLockAnim( void)
{

}

static AX_ERROR_CODE lockAnim( void)
{
    return AX_OK;

}

static AX_UINT32 OSTimeGet(void)
{
    static AX_UINT32 counterMs = 10;

    counterMs += counterMs;
    
    return counterMs;
}


static void* PU_MALLOC(AX_UINT32 size)
{
    void * ptr = malloc(size);

    return ptr;
}

static void PU_FREE(void *ptr)
{
    free(ptr);
}

static AX_ERROR_CODE getDestnParam ( AX_IMAGE_HANDLE destPlaneObj, AX_RECT *outParams)
{
    outParams->x = 0;
    outParams->y = 0;
    outParams->width = 720;
    outParams->height = 576;

    return AX_OK;
}



class BasicAnimTC1
{
    private:
    void createConfiguration(AX_BASIC_ANIMATION  obj)
    {
        AX_ANIMATION_CONFIGURATION config;
        AX_EFFECT_LIST effectList;
    
        planeToRender = 100;

        /*Effect List*/
        AX_CreateEffectList(&effectList);

        /*Set the effect to the list*/
        AX_SetFadeEffect(effectList, 0, 255);

        config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
        config.duration = 1000;
        config.listEffect = effectList;
        config.loopCount = 0;
        config.loopPlayMode = AX_NO_LOOP_PLAY;

    
        /*Configure the animation object*/
        AX_ConfigureBasicAnimation(obj, config);
    }
    public:
    BasicAnimTC1():retSuccess(AX_OK)
    {
        AXHost_InitAnimEngine(renderImage,
                            (AX_FUNPTR_MALLOC)PU_MALLOC,
                            (AX_FUNPTR_FREE)PU_FREE,
                            (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                            (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                            1,
                            AX_FALSE,
                            AX_FALSE, getDestnParam);
        
        AXOSHost_setOSFunctionality(OSTimeGet, 10);
        AX_SetAnimCallback(NULL);
        AXHost_CreateAnimationClient(&client);

        AX_IMAGE_STRUCT animDest;
        AX_RECT ipRect = {0, 0, 720, 576};

        animDest.bitmapWidth = 720;
        animDest.bitmapHeight = 576;
        animDest.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
        animDest.bitmap = NULL;
        animDest.inputRect = ipRect;
        planeToRender = 100;

        AXHost_SetDefaultAnimDestination(animDest);

        AX_CreateBasicAnimation(&animObj);
        
        createConfiguration(animObj);
    }

    ~BasicAnimTC1()
    {        
        if(animObj != NULL)
            AX_DisposeAnimObj(animObj);
        AXHost_DestroyAnimationClient(client);
        AXHost_ShutdownAnimEngine();
    }
    AX_ERROR_CODE retSuccess;
    AXSys *sys;
    AX_BASIC_ANIMATION animObj;
    AX_CLIENT_HANDLE client;
    AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(BasicAnimTC1, tc0)
{
    AX_RECT currentBounds = { 0 };
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimationCurrentBounds(animObj, &currentBounds));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc1)
{    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimationCurrentBounds(animObj, NULL));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc2)
{
    AX_RECT currentBounds = { 0 };
    AX_BASIC_ANIMATION animObj = NULL;
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimationCurrentBounds(animObj, &currentBounds));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc2_1)
{
    AX_RECT currentBounds = { 0 };
    AX_ANIM_STATE state = AX_ANIM_STATE_INVALID;
    
    BMOCK_REPLAY;
    AX_GetAnimState(animObj, &state);
    AX_SetAnimState(animObj, AX_ANIM_STATE_INVALID);
    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimationCurrentBounds(animObj, &currentBounds));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    AX_SetAnimState(animObj, state);
    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc2_2)
{
    AX_RECT currentBounds = { 0 };
    AX_ANIM_STATE state = AX_ANIM_STATE_INVALID;
    
    BMOCK_REPLAY;
    AX_GetAnimState(animObj, &state);
    AX_SetAnimState(animObj, AX_ANIM_STATE_DESTROYED);
    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimationCurrentBounds(animObj, &currentBounds));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    AX_SetAnimState(animObj, state);
    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc3)
{
    AX_RECT currentBounds = { 0 };
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(animObj, AX_ANIM_STATE_DESTROYED);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc4)
{
    AX_RECT currentBounds = { 0 };
    AX_RECT boundary = { 0, 0, 100, 100};
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetBasicAnimBoundary(NULL, boundary));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc5)
{
    AX_RECT currentBounds = { 0 };
    AX_RECT boundary = { 0, 0, 100, 100};
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetBasicAnimBoundary(animObj, boundary));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc6)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 100;
    
    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc7)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };

    /*Effect List*/
    AX_CreateEffectList(&effectList);

    /*Set the effect to the list*/
    AX_SetFadeEffect(effectList, 0, 255);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 0;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 0;
    config.dstImage = dstImage;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc8)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };

    /*Effect List*/
    AX_CreateEffectList(&effectList);

    /*Set the effect to the list*/
    AX_SetFadeEffect(effectList, 0, 255);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 0;
    config.dstImage = dstImage;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc9)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 100;
    
    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc10)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };

    /*Effect List*/
    AX_CreateEffectList(&effectList);

    /*Set the effect to the list*/
    AX_SetFadeEffect(effectList, 0, 255);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 0;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 0;
    config.dstImage = dstImage;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc11)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };

    /*Effect List*/
    AX_CreateEffectList(&effectList);

    /*Set the effect to the list*/
    AX_SetFadeEffect(effectList, 0, 255);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 0;
    config.dstImage = dstImage;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc12)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };

    /*Effect List*/
    AX_CreateEffectList(&effectList);

    /*Set the effect to the list*/
    AX_SetFadeEffect(effectList, 0, 255);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 0;
    config.dstImage = dstImage;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(NULL, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc13)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };

    /*Effect List*/
    AX_CreateEffectList(&effectList);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 100;
    config.dstImage = dstImage;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc14)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };
    AX_ANIMATION_CONFIGURATION returnConfig = { 0 };

    /*Effect List*/
    AX_CreateEffectList(&effectList);
    /*Set the effect to the list*/
    AX_SetFadeEffect(effectList, 0, 255);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 100;
    config.dstImage = dstImage;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetBasicAnimConfig(animObj, &returnConfig));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_EQUAL(returnConfig.loopPlayMode, config.loopPlayMode);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc15)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };
    AX_ANIMATION_CONFIGURATION returnConfig = { 0 };

    /*Effect List*/
    AX_CreateEffectList(&effectList);
    /*Set the effect to the list*/
    AX_SetFadeEffect(effectList, 0, 255);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 100;
    config.dstImage = dstImage;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetBasicAnimConfig(NULL, &returnConfig));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc16)
{
    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };
    AX_ANIMATION_CONFIGURATION returnConfig = { 0 };

    /*Effect List*/
    AX_CreateEffectList(&effectList);
    /*Set the effect to the list*/
    AX_SetFadeEffect(effectList, 0, 255);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = 100;
    config.dstImage = dstImage;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetBasicAnimConfig(animObj, NULL));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC1, tc17)
{
    AX_IMAGE_STRUCT *lastFrameToCache = NULL;

    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_SetLastFrameCacheCanvas(animObj, lastFrameToCache));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}


BMOCK_TEST(BasicAnimTC1, tc18)
{
    AX_IMAGE_STRUCT lastFrameToCache = { 0 };
    
    BMOCK_REPLAY;
    
    /*Configure the animation object*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_SetLastFrameCacheCanvas(NULL, &lastFrameToCache));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

