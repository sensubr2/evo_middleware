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


class DelayAnimationTC1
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
        DelayAnimationTC1():retSuccess(AX_OK)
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
            //AX_CreateAnimator(&animator, client, animObj);		
        }

        ~DelayAnimationTC1()
        {
            //AX_DestroyAnimator(animator);        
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

BMOCK_TEST(DelayAnimationTC1, tc0)
{
    AX_DELAYED_ANIMATION *nullAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(nullAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc1)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc2)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);


    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc3)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, NULL, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc4)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj, -1));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc5)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj, 1000));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc6)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj1, 1000));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc7)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetStartDelay(delayAnimObj, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc8)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetStartDelay(delayAnimObj, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc9)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetStartDelay(delayAnimObj, 1000));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc10)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj, 100));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_BringAnimToFront(animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc11)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj, 100));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SendAnimToBack(animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc12)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj, 100));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SendAnimToBack(animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc13)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;
    AX_RECT animRect = { 0, 0, 100, 100 };

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj, 100));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimClipArea(delayAnimObj, animRect));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc14)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;
    AX_RECT animRect = { 0, 0, 100, 100 };
    AX_PARALLEL_ANIMATION pAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&pAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj, 100));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(pAnimObj, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

        /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, pAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);    


    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimClipArea(pAnimObj, animRect));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}


BMOCK_TEST(DelayAnimationTC1, tc15)
{
    AX_DELAYED_ANIMATION delayAnimObj = NULL;
    AX_RECT animRect = { 0, 0, 100, 100 };
    AX_PARALLEL_ANIMATION pAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&pAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(delayAnimObj, animObj, 100));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(pAnimObj, delayAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

        /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, pAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);    

    AX_StartAnimator(animator);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ReverseAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc16)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    AX_BASIC_ANIMATION bAnimObj = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc17)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    AX_BASIC_ANIMATION bAnimObj = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
/*    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK); 
*/    

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc18)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    AX_BASIC_ANIMATION bAnimObj = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK); 
  

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc19)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    AX_BASIC_ANIMATION bAnimObj = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK); 
  

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);


    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc20)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    AX_BASIC_ANIMATION bAnimObj = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK); 
  

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ShowAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc21)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    AX_BASIC_ANIMATION bAnimObj = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc22)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    AX_BASIC_ANIMATION bAnimObj = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BOOST_CHECK_NO_THROW(retSuccess = AX_ShowAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc23)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK); 
    

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);    
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc24)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK); 
    

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_PauseAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);    
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc25)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    AX_PauseAnimator(animPlayer);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);    
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc26)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_PauseAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);    
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc27)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisplayInitialFrame(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc28)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(loopAnimObj, AX_ANIM_STATE_PAUSED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc29)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(loopAnimObj, AX_ANIM_STATE_STARTED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_PauseAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc30)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(loopAnimObj, AX_ANIM_STATE_ACTIVATED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}


BMOCK_TEST(DelayAnimationTC1, tc31)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK); 

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(loopAnimObj, AX_ANIM_STATE_PAUSED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc32)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

/*
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK); 
*/    

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(loopAnimObj, AX_ANIM_STATE_PAUSED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

BMOCK_TEST(DelayAnimationTC1, tc33)
{
    AX_DELAYED_ANIMATION loopAnimObj = NULL;    
    AX_ANIMATOR animPlayer = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

/*
    BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureDelayedAnimation(loopAnimObj, animObj1, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK); 
*/    

    /*Animator creation*/
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, loopAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    
    AXHost_AdvanceRefreshCycle(client);
    AXHost_RenderAnimationObjects(client, planeToRender);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj1 = NULL;

    BMOCK_VERIFY;
}

/*TODO: Need to write testcases for adding the animations in different states*/


