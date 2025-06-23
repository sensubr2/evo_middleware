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


static void* A3_MALLOC(AX_UINT32 size)
{
    void * ptr = malloc(size);

    return ptr;
}

static void A3_FREE(void *ptr)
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


class BasicAnimTC4
{
    public:
    BasicAnimTC4():retSuccess(AX_OK), retFailure(AX_ERROR)
    {
        AXHost_InitAnimEngine(renderImage,
                            (AX_FUNPTR_MALLOC)A3_MALLOC,
                            (AX_FUNPTR_FREE)A3_FREE,
                            (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                            (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                            1,
                            AX_FALSE,
                            AX_FALSE, getDestnParam);
        
        AXOSHost_setOSFunctionality(OSTimeGet, 10);
        AX_SetAnimCallback(NULL);

        AX_IMAGE_STRUCT animDest;
        AX_RECT ipRect = {0, 0, 720, 576};

        animDest.bitmapWidth = 720;
        animDest.bitmapHeight = 576;
        animDest.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
        animDest.bitmap = NULL;
        animDest.inputRect = ipRect;


        AXHost_SetDefaultAnimDestination(animDest);
        startClipRect.x = 0;
        startClipRect.y = 0;
        startClipRect.width = 100;
        startClipRect.height = 100;

        endClipRect.x = 0;
        endClipRect.y = 0;
        endClipRect.width = 100;
        endClipRect.height = 100;

        startClrRect.rect = startClipRect;
        startClrRect.color = 0xFF00FF00;

        endClrRect.rect = startClipRect;
        endClrRect.color = 0xFF00FFFF;
    
        planeToRender = 100;
        AXHost_CreateAnimationClient(&animClient);    
        AX_CreateBasicAnimation(&animObj);

        AX_CreateAnimator(&animPlayer, animClient, animObj);
    }

    ~BasicAnimTC4()
    {
        AX_DestroyAnimator(animPlayer);

        AXHost_AdvanceRefreshCycle(animClient);
        AXHost_RenderAnimationObjects(animClient, planeToRender);
        AXHost_AdvanceRefreshCycle(animClient);
        AXHost_DestroyAnimationClient(animClient);
        AXHost_ShutdownAnimEngine();
    }
    
    AX_ERROR_CODE retSuccess;
    AX_ERROR_CODE retFailure;
    AXSys *sys;
    AX_BASIC_ANIMATION animObj;
    AX_ABSTRACT_ANIMATION animConfigObj;
    AX_CLIENT_HANDLE animClient;
    AX_ANIMATOR animPlayer;

    AX_ANIMATION_CONFIGURATION config;
    AX_EFFECT_LIST effectList;
    AX_RECT startClipRect;
    AX_RECT endClipRect;
    AX_COLOR_RECT startClrRect;
    AX_COLOR_RECT endClrRect;

    void * Opmem;
    AX_IMAGE_HANDLE planeToRender;
};


BMOCK_TEST(BasicAnimTC4, tc0)
{
    AX_POSITION startPos = {300, 300}, endPos = {300, 300};
    AX_IMAGE_STRUCT dstImage = { 0 };

    BMOCK_REPLAY;

    AX_CreateEffectList(&effectList);

    AX_SetMoveEffect(effectList, startPos, endPos);

    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;

    dstImage.inputRect.height = 576;

    dstImage.imageHandle = planeToRender;
    
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    config.dstImage = dstImage;

    AX_ConfigureBasicAnimation(animObj, config);
    
    AX_StartAnimator(animPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AX_CreateEffectList(&effectList);
    AX_SetMoveEffect(effectList, startPos, endPos);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC4, tc1)
{
    AX_POSITION startPos = {0, 0}, endPos = {300, 300};

    BMOCK_REPLAY;
    AX_CreateEffectList(&effectList);

    AX_SetMoveEffect(effectList, startPos, endPos);
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;

    AX_ConfigureBasicAnimation(animObj, config);
    
    AX_StartAnimator(animPlayer);

    AX_CreateEffectList(&effectList);
    
    endPos.xPos = 250;
    endPos.yPos = 250;
    AX_SetMoveEffect(effectList, startPos, endPos);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC4, tc2)
{
    AX_RECT startPos = {300, 300, 300, 300}, endPos = {300, 300, 300, 300};

    BMOCK_REPLAY;

    AX_CreateEffectList(&effectList);

    AX_SetClipEffect(effectList, startPos, endPos);
    
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;

    AX_ConfigureBasicAnimation(animObj, config);
    
    AX_StartAnimator(animPlayer);

    AX_CreateEffectList(&effectList);
    AX_SetClipEffect(effectList, startPos, endPos);
    
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC4, tc3)
{
    AX_RECT startPos = {300, 300, 300, 300}, endPos = {300, 300, 300, 300};
    
    BMOCK_REPLAY;
    AX_CreateEffectList(&effectList);

    AX_SetClipEffect(effectList, startPos, endPos);
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;

    AX_ConfigureBasicAnimation(animObj, config);
    
    AX_StartAnimator(animPlayer);

    AX_CreateEffectList(&effectList);
    
    endPos.x= 250;
    endPos.y = 250;
    
    AX_SetClipEffect(effectList, startPos, endPos);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC4, tc4)
{
    AX_WINDOW_PROPERTIES  startWindow = {{300, 300, 10, 10}, {300, 300, 300, 300}},
                          endWindow   = {{300, 300, 10, 10}, {300, 300, 300, 300}};

    BMOCK_REPLAY;

    AX_CreateEffectList(&effectList);

    AX_SetWindowEffect(effectList, startWindow, endWindow);
    
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;

    AX_ConfigureBasicAnimation(animObj, config);
    
    AX_StartAnimator(animPlayer);

    AX_CreateEffectList(&effectList);
    AX_SetWindowEffect(effectList, startWindow, endWindow);
    
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC4, tc5)
{
    AX_WINDOW_PROPERTIES  startWindow = {{300, 300, 10, 10}, {300, 300, 300, 300}},
                          endWindow   = {{300, 300, 10, 10}, {300, 300, 300, 300}};
    
    BMOCK_REPLAY;
    AX_CreateEffectList(&effectList);

    AX_SetWindowEffect(effectList, startWindow, endWindow);
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;

    AX_ConfigureBasicAnimation(animObj, config);
    
    AX_StartAnimator(animPlayer);

    AX_CreateEffectList(&effectList);
    
    endWindow.dstRect.x= 250;
    endWindow.dstRect.y = 250;
    
    AX_SetWindowEffect(effectList, startWindow, endWindow);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC4, tc6)
{
    AX_COLOR_RECT  startWindow = {{300, 300, 10, 10},0xFF00F0FF},
                   endWindow   = {{300, 300, 10, 10},0xFF00F0FF};

    BMOCK_REPLAY;

    AX_CreateEffectList(&effectList);

    AX_SetRectangleEffect(effectList, startWindow, endWindow);
    
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;

    AX_ConfigureBasicAnimation(animObj, config);
    
    AX_StartAnimator(animPlayer);

    AX_CreateEffectList(&effectList);
    AX_SetRectangleEffect(effectList, startWindow, endWindow);
    
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC4, tc7)
{
    AX_COLOR_RECT  startWindow = {{300, 300, 10, 10},0xFF00F0FF},
                   endWindow   = {{300, 300, 10, 10},0xFF00F0FF};
    
    BMOCK_REPLAY;
    AX_CreateEffectList(&effectList);

    AX_SetRectangleEffect(effectList, startWindow, endWindow);
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;

    AX_ConfigureBasicAnimation(animObj, config);
    
    AX_StartAnimator(animPlayer);

    AX_CreateEffectList(&effectList);
    
    endWindow.rect.x= 250;
    endWindow.rect.y = 250;
    
    AX_SetRectangleEffect(effectList, startWindow, endWindow);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_TRUE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}


