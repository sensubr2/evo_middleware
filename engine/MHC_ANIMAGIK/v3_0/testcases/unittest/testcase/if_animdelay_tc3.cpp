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
#include "mocks.h"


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

class DelayAnimationTC3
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
            AX_SetFadeEffect(effectList, 0, 0);

            config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
            config.duration = 1000;
            config.listEffect = effectList;
            config.loopCount = 0;
            config.loopPlayMode = AX_NO_LOOP_PLAY;


            /*Configure the animation object*/
            AX_ConfigureBasicAnimation(obj, config);
        }

    public:
        DelayAnimationTC3():retSuccess(AX_OK)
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
            AX_SetAnimCallback(A3_StatusCallBack);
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

        ~DelayAnimationTC3()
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
        AXSys *sys;
        AX_BASIC_ANIMATION animObj;
        AX_BASIC_ANIMATION animObj1;
        AX_ABSTRACT_ANIMATION animConfigObj;
        AX_CLIENT_HANDLE client;
        AX_ANIMATOR animator;
        void * Opmem;
        AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(DelayAnimationTC3, tc1)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisplayInitialFrame(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC3, tc2)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC3, tc3)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC3, tc4)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ShowAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC3, tc5)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(delayAnimObj, AX_ANIM_STATE_PAUSED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}



