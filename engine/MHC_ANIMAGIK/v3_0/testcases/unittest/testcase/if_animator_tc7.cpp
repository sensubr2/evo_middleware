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


class PLAYERTC7
{
private:
    void createConfiguration(AX_BASIC_ANIMATION  obj)
    {
        AX_RECT startClipRect = {0};
        AX_RECT endClipRect = {0};
        AX_COLOR_RECT startClrRect = {0};
        AX_COLOR_RECT endClrRect = {0};
        AX_ANIMATION_CONFIGURATION config;
        AX_EFFECT_LIST effectList;

        /*Prepare the clip effect*/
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


        /*Effect List*/
        AX_CreateEffectList(&effectList);

        /*Set the effect to the list*/
        AX_SetRectangleEffect(effectList, startClrRect,endClrRect);

        config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
        config.duration = 1000;
        config.listEffect = effectList;
        config.loopCount = 0;
        config.loopPlayMode = AX_NO_LOOP_PLAY;

    
        /*Configure the animation object*/
        AX_ConfigureBasicAnimation(obj, config);
    }

    public:
    PLAYERTC7():retSuccess(AX_OK), retFailure(AX_ERROR)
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
        

        AXHost_SetDefaultAnimDestination(animDest);
        /*Creating the animation object*/    
        AX_CreateBasicAnimation(&animObj);

        AX_CreateBasicAnimation(&animObj1);
        
        createConfiguration(animObj);
        createConfiguration(animObj1);
        
        /*Animator creation*/
        AX_CreateAnimator(&animator, client, animObj);        
    }

    ~PLAYERTC7()
    {
        AX_DestroyAnimator(animator);        
        if(animObj1 != NULL)
            AX_DisposeAnimObj(animObj1);
        AXHost_AdvanceRefreshCycle(client);
        AXHost_RenderAnimationObjects(client, planeToRender);
        AXHost_AdvanceRefreshCycle(client);
        
        AXHost_DestroyAnimationClient(client);
        AXHost_ShutdownAnimEngine();
    }
    AX_ERROR_CODE retSuccess;
    AX_ERROR_CODE retFailure;
    AXSys *sys;
    AX_BASIC_ANIMATION animObj;
    AX_BASIC_ANIMATION animObj1;

    AX_CLIENT_HANDLE client;
    AX_ANIMATOR animator;
    void * Opmem;
    AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(PLAYERTC7, tc0)
{
    AX_ANIMATOR *nullPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(nullPlayer, NULL));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC7, tc0_1)
{
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animator, NULL));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC7, tc0_2)
{
    AX_ANIMATOR *nullPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(nullPlayer, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}


BMOCK_TEST(PLAYERTC7, tc1)
{
    BMOCK_REPLAY;

    AX_SetAnimState(animObj, AX_ANIM_STATE_INVALID);
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animator, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC7, tc2)
{
    BMOCK_REPLAY;

    AX_SetAnimState(animObj, AX_ANIM_STATE_CONFIGURED);
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animator, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC7, tc3)
{
    BMOCK_REPLAY;

    AX_SetAnimState(animObj, AX_ANIM_STATE_ACTIVATED);
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animator, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC7, tc4)
{
    BMOCK_REPLAY;

    AX_SetAnimState(animObj, AX_ANIM_STATE_STARTED);
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animator, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC7, tc5)
{
    BMOCK_REPLAY;

    AX_SetAnimState(animObj, AX_ANIM_STATE_PAUSED);
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animator, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC7, tc6)
{
    BMOCK_REPLAY;

    AX_SetAnimState(animObj, AX_ANIM_STATE_STOPPED);
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animator, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC7, tc7)
{
    BMOCK_REPLAY;

    AX_SetAnimState(animObj, AX_ANIM_STATE_DESTROYED);
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animator, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC7, tc8)
{
    BMOCK_REPLAY;

    AX_DestroyAnimator(animator);
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animator, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}


/*TODO: Need to check for all possibilities and enhance the same*/

