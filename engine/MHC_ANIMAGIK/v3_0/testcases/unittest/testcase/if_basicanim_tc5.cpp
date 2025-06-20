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

static void A3_StatusCallBack ( AX_ABSTRACT_ANIMATION animation_tag, AX_ANIM_STATE animation_state, AX_BOOL auto_status_update)
{

}


class BasicAnimTC5
{
    public:
    BasicAnimTC5():retSuccess(AX_OK), retFailure(AX_ERROR)
    {
        AX_POSITION startPos = {300, 300}, endPos = {300, 300};
        AX_IMAGE_STRUCT dstImage = { 0 };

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

        dstImage.bitmapHeight = 576;
        dstImage.bitmapWidth = 720;
        dstImage.inputRect.x = dstImage.inputRect.y = 0;
        dstImage.inputRect.width = 720;
        dstImage.inputRect.height = 576;
        dstImage.imageHandle = planeToRender;
    
        AX_CreateBasicAnimation(&animObj);
        
        AX_CreateEffectList(&effectList);
        AX_SetMoveEffect(effectList, startPos, endPos);

        config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE;
        config.duration = 1000;
        config.listEffect = effectList;
        config.loopCount = 0;
        config.loopPlayMode = AX_NO_LOOP_PLAY;
        config.dstImage = dstImage;

        planeToRender = 100;
        AXHost_CreateAnimationClient(&animClient);    
        
        AX_CreateBasicAnimation(&animObj);
        AX_ConfigureBasicAnimation(animObj, config);
        AX_CreateAnimator(&animPlayer, animClient, animObj);
    }

    ~BasicAnimTC5()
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


BMOCK_TEST(BasicAnimTC5, tc0)
{
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(animObj, AX_ANIM_STATE_PAUSED);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC5, tc1)
{
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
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
    

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC5, tc2)
{
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_HideAnimator(animPlayer);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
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
    

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC5, tc3)
{
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DisplayInitialFrame(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_HideAnimator(animPlayer);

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
    

    BMOCK_VERIFY;
}

BMOCK_TEST(BasicAnimTC5, tc4)
{
    BMOCK_REPLAY;
    
    planeToRender = 100;

    AX_StartAnimator(animPlayer);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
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
    

    BMOCK_VERIFY;
}
