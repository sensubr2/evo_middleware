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

AX_UINT32 resetTime = 0;

static AX_UINT32 OSTimeGet(void)
{
    static AX_UINT32 counterMs = 10;

    if(resetTime == 1)
    {
        counterMs = 10;
        resetTime = 0;
    }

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

static void A3_StatusCallBack ( AX_ABSTRACT_ANIMATION animation_tag, AX_ANIM_STATE animation_state, AX_BOOL auto_status_update)
{

}


class BasicAnimTC8
{
    public:
    BasicAnimTC8():retSuccess(AX_OK), retFailure(AX_ERROR)
    {
        AX_POSITION startPos = {300, 300}, endPos = {300, -300};
        AX_IMAGE_STRUCT dstImage = { 0 };

        resetTime = 1;
        AXHost_InitAnimEngine(renderImage,
                            (AX_FUNPTR_MALLOC)A3_MALLOC,
                            (AX_FUNPTR_FREE)A3_FREE,
                            (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                            (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                            1,
                            AX_FALSE,
                            AX_FALSE, getDestnParam);
        
        AXOSHost_setOSFunctionality(OSTimeGet, 10);
        AX_SetAnimCallback(A3_StatusCallBack);

        AX_IMAGE_STRUCT animDest;
        AX_RECT ipRect = {0, 0, 720, 576};

        animDest.bitmapWidth = 720;
        animDest.bitmapHeight = 576;
        animDest.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
        animDest.bitmap = NULL;
        animDest.inputRect = ipRect;

        AXHost_SetDefaultAnimDestination(animDest);
        AXHost_CreateAnimationClient(&animClient);    
    }

    ~BasicAnimTC8()
    {
        AXHost_AdvanceRefreshCycle(animClient);
        AXHost_RenderAnimationObjects(animClient, planeToRender);
        AXHost_AdvanceRefreshCycle(animClient);
        AXHost_DestroyAnimationClient(animClient);
        AXHost_ShutdownAnimEngine();
        resetTime = 0;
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

BMOCK_TEST(BasicAnimTC8, tc1)
{
    AX_BASIC_ANIMATION basicAnimObj = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };
    AX_IMAGE_STRUCT srcImage = { 0 };
    AX_ANIMATION_CONFIGURATION animConfig = { 0 };
    AX_EFFECT_LIST effectList = NULL;
    AX_ANIMATOR animator = NULL;
    
    BMOCK_REPLAY;

    AX_CreateBasicAnimation(&basicAnimObj);

    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = planeToRender;

    srcImage.bitmapHeight = 576;
    srcImage.bitmapWidth = 720;
    srcImage.inputRect.x = srcImage.inputRect.y = 100;
    srcImage.inputRect.width = 100;
    srcImage.inputRect.height = 100;
    srcImage.imageHandle = planeToRender;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 0, 255);

    animConfig.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE_LINEAR_DECELERATE;
    animConfig.duration = 100000;
    animConfig.listEffect = effectList;
    animConfig.loopCount = 0;
    animConfig.loopPlayMode = AX_NO_LOOP_PLAY;
    animConfig.dstImage = dstImage;
    animConfig.srcImage = srcImage;
    animConfig.outputStartX = 100;
    animConfig.outputStartY = 100;
    animConfig.outputWidth = 100;
    animConfig.outputHeight = 100;
    animConfig.retainFrame = AX_TRUE;

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(basicAnimObj, animConfig));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, animClient, basicAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AX_DestroyAnimator(animator);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC8, tc2)
{
    AX_BASIC_ANIMATION basicAnimObj = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };
    AX_IMAGE_STRUCT srcImage = { 0 };
    AX_ANIMATION_CONFIGURATION animConfig = { 0 };
    AX_EFFECT_LIST effectList = NULL;
    AX_ANIMATOR animator = NULL;
    
    BMOCK_REPLAY;

    AX_CreateBasicAnimation(&basicAnimObj);

    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = planeToRender;

    srcImage.bitmapHeight = 576;
    srcImage.bitmapWidth = 720;
    srcImage.inputRect.x = srcImage.inputRect.y = 100;
    srcImage.inputRect.width = 100;
    srcImage.inputRect.height = 100;
    srcImage.imageHandle = planeToRender;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 0, 255);

    animConfig.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE;
    animConfig.duration = 100000;
    animConfig.listEffect = effectList;
    animConfig.loopCount = 0;
    animConfig.loopPlayMode = AX_NO_LOOP_PLAY;
    animConfig.dstImage = dstImage;
    animConfig.srcImage = srcImage;
    animConfig.outputStartX = 100;
    animConfig.outputStartY = 100;
    animConfig.outputWidth = 100;
    animConfig.outputHeight = 100;
    animConfig.retainFrame = AX_TRUE;

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(basicAnimObj, animConfig));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, animClient, basicAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AX_DestroyAnimator(animator);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC8, tc3)
{
    AX_BASIC_ANIMATION basicAnimObj = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };
    AX_IMAGE_STRUCT srcImage = { 0 };
    AX_ANIMATION_CONFIGURATION animConfig = { 0 };
    AX_EFFECT_LIST effectList = NULL;
    AX_ANIMATOR animator = NULL;
    
    BMOCK_REPLAY;

    AX_CreateBasicAnimation(&basicAnimObj);

    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = planeToRender;

    srcImage.bitmapHeight = 576;
    srcImage.bitmapWidth = 720;
    srcImage.inputRect.x = srcImage.inputRect.y = 100;
    srcImage.inputRect.width = 100;
    srcImage.inputRect.height = 100;
    srcImage.imageHandle = planeToRender;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 0, 255);

    animConfig.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE;
    animConfig.duration = 100000;
    animConfig.listEffect = effectList;
    animConfig.loopCount = 0;
    animConfig.loopPlayMode = AX_NO_LOOP_PLAY;
    animConfig.dstImage = dstImage;
    animConfig.srcImage = srcImage;
    animConfig.outputStartX = 100;
    animConfig.outputStartY = 100;
    animConfig.outputWidth = 100;
    animConfig.outputHeight = 100;
    animConfig.retainFrame = AX_TRUE;

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(basicAnimObj, animConfig));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, animClient, basicAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AX_DestroyAnimator(animator);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC8, tc4)
{
    AX_BASIC_ANIMATION basicAnimObj = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };
    AX_IMAGE_STRUCT srcImage = { 0 };
    AX_ANIMATION_CONFIGURATION animConfig = { 0 };
    AX_EFFECT_LIST effectList = NULL;
    AX_ANIMATOR animator = NULL;
    
    BMOCK_REPLAY;

    AX_CreateBasicAnimation(&basicAnimObj);

    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = planeToRender;

    srcImage.bitmapHeight = 576;
    srcImage.bitmapWidth = 720;
    srcImage.inputRect.x = srcImage.inputRect.y = 100;
    srcImage.inputRect.width = 100;
    srcImage.inputRect.height = 100;
    srcImage.imageHandle = planeToRender;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 0, 255);

    animConfig.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    animConfig.duration = 100000;
    animConfig.listEffect = effectList;
    animConfig.loopCount = 0;
    animConfig.loopPlayMode = AX_NO_LOOP_PLAY;
    animConfig.dstImage = dstImage;
    animConfig.srcImage = srcImage;
    animConfig.outputStartX = 100;
    animConfig.outputStartY = 100;
    animConfig.outputWidth = 100;
    animConfig.outputHeight = 100;
    animConfig.retainFrame = AX_TRUE;

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(basicAnimObj, animConfig));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, animClient, basicAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AX_DestroyAnimator(animator);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC8, tc5)
{
    AX_BASIC_ANIMATION basicAnimObj = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };
    AX_IMAGE_STRUCT srcImage = { 0 };
    AX_ANIMATION_CONFIGURATION animConfig = { 0 };
    AX_EFFECT_LIST effectList = NULL;
    AX_ANIMATOR animator = NULL;
    AX_UINT32 intLoopCount = 0;

    
    BMOCK_REPLAY;

    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = planeToRender;

    srcImage.bitmapHeight = 576;
    srcImage.bitmapWidth = 720;
    srcImage.inputRect.x = srcImage.inputRect.y = 100;
    srcImage.inputRect.width = 100;
    srcImage.inputRect.height = 100;
    srcImage.imageHandle = planeToRender;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 0, 255);

    animConfig.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    animConfig.duration = 100;
    animConfig.listEffect = effectList;
    animConfig.loopCount = 0;
    animConfig.loopPlayMode = AX_LOOP_PLAY_FORWARD;
    animConfig.dstImage = dstImage;
    animConfig.srcImage = srcImage;
    animConfig.outputStartX = 100;
    animConfig.outputStartY = 100;
    animConfig.outputWidth = 100;
    animConfig.outputHeight = 100;
    animConfig.retainFrame = AX_TRUE;

    AX_CreateBasicAnimation(&basicAnimObj);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(basicAnimObj, animConfig));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, animClient, basicAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    for (intLoopCount = 0; intLoopCount < 30000; intLoopCount++)
    {
        AXHost_AdvanceRefreshCycle(animClient);
        AXHost_RenderAnimationObjects(animClient, planeToRender);
    }

    AX_DestroyAnimator(animator);

    BMOCK_VERIFY;
}
#if 0
BMOCK_TEST(BasicAnimTC8, tc6)
{
    AX_BASIC_ANIMATION basicAnimObj = NULL;
    AX_IMAGE_STRUCT dstImage = { 0 };
    AX_IMAGE_STRUCT srcImage = { 0 };
    AX_ANIMATION_CONFIGURATION animConfig = { 0 };
    AX_EFFECT_LIST effectList = NULL;
    AX_ANIMATOR animator = NULL;
    
    BMOCK_REPLAY;

    AX_CreateBasicAnimation(&basicAnimObj);

    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;
    dstImage.inputRect.height = 576;
    dstImage.imageHandle = planeToRender;

    srcImage.bitmapHeight = 576;
    srcImage.bitmapWidth = 720;
    srcImage.inputRect.x = srcImage.inputRect.y = 100;
    srcImage.inputRect.width = 100;
    srcImage.inputRect.height = 100;
    srcImage.imageHandle = planeToRender;

    AX_CreateEffectList(&effectList);
    AX_SetFadeEffect(effectList, 0, 255);

    animConfig.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_MAX;
    animConfig.duration = 100000;
    animConfig.listEffect = effectList;
    animConfig.loopCount = 0;
    animConfig.loopPlayMode = AX_NO_LOOP_PLAY;
    animConfig.dstImage = dstImage;
    animConfig.srcImage = srcImage;
    animConfig.outputStartX = 100;
    animConfig.outputStartY = 100;
    animConfig.outputWidth = 100;
    animConfig.outputHeight = 100;
    animConfig.retainFrame = AX_TRUE;

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(basicAnimObj, animConfig));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, animClient, basicAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AX_DestroyAnimator(animator);

    BMOCK_VERIFY;
}
#endif
