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


class BasicAnimTC3
{
    public:
    BasicAnimTC3():retSuccess(AX_OK), retFailure(AX_ERROR)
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
        AX_CreateEffectList(&effectList);
        
        AX_SetFadeEffect(effectList, 200, 200);
        config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
        config.duration = 1000;
        config.listEffect = effectList;
        config.loopCount = 0;
        config.loopPlayMode = AX_NO_LOOP_PLAY;

        AX_ConfigureBasicAnimation(animObj, config);
        AX_CreateAnimator(&animPlayer, animClient, animObj);
        AX_StartAnimator(animPlayer);
    }

    ~BasicAnimTC3()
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


BMOCK_TEST(BasicAnimTC3, tc0)
{
    AX_BOOL activeStatus = AX_FALSE;

    BMOCK_REPLAY;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 200, 200);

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

BMOCK_TEST(BasicAnimTC3, tc1)
{
    AX_BOOL activeStatus = AX_FALSE;

    BMOCK_REPLAY;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 100, 255);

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

BMOCK_TEST(BasicAnimTC3, tc2)
{
    AX_BOOL activeStatus = AX_FALSE;

    BMOCK_REPLAY;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 100, 100);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_FALSE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC3, tc3)
{
    AX_BOOL activeStatus = AX_FALSE;

    BMOCK_REPLAY;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 100, 150);

    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE;
    config.duration = 1000;
    config.listEffect = effectList;
    config.loopCount = 0;
    config.loopPlayMode = AX_NO_LOOP_PLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ReConfigureBasicAnimation(animObj, config, AX_FALSE));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));    
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}