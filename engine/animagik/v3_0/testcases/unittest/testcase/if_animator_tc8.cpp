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


class PLAYERTC8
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
    PLAYERTC8():retSuccess(AX_OK), retFailure(AX_ERROR)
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
        
        createConfiguration(animObj);
    }

    ~PLAYERTC8()
    {
        if(animObj != NULL)
            AX_DisposeAnimObj(animObj);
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

    AX_CLIENT_HANDLE client;
    AX_ANIMATOR animator;
    void * Opmem;
    AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(PLAYERTC8, tc0)
{
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc1)
{
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc2)
{
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc3)
{
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ShowAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc4)
{
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_PauseAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc5)
{
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc6)
{
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc7)
{
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisplayInitialFrame(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc8)
{
    AX_ANIMATOR animPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animPlayer, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc9)
{
    AX_ANIMATOR animPlayer = NULL;
    AX_ABSTRACT_ANIMATION pAnimObj = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetConfigAnimation(animPlayer, &pAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    BOOST_CHECK_EQUAL((void *)NULL, pAnimObj);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc9_1)
{
    AX_ANIMATOR animPlayer = NULL;
    AX_ABSTRACT_ANIMATION pAnimObj = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetConfigAnimation(animPlayer, &pAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    BOOST_CHECK_EQUAL(animObj, pAnimObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc9_2)
{
    AX_ANIMATOR animPlayer = NULL;
    AX_ABSTRACT_ANIMATION pAnimObj = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetConfigAnimation(NULL, &pAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    BOOST_CHECK_EQUAL((void *)NULL, pAnimObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc9_3)
{
    AX_ANIMATOR animPlayer = NULL;
    AX_ABSTRACT_ANIMATION *pAnimObj = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetConfigAnimation(animPlayer, pAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    BOOST_CHECK_EQUAL((void *)NULL, pAnimObj);
    
    BMOCK_VERIFY;
}


BMOCK_TEST(PLAYERTC8, tc10)
{
    AX_ANIMATOR animPlayer = NULL;
    AX_ABSTRACT_ANIMATION pAnimObj = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc11)
{
    AX_ANIMATOR animPlayer = NULL;
    AX_ABSTRACT_ANIMATION pAnimObj = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimationObjectForAnimator(animPlayer, NULL);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ReverseAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc12)
{
    AX_ANIMATOR animPlayer = NULL;
    AX_ABSTRACT_ANIMATION pAnimObj = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_SetAnimationObjectForAnimator(animPlayer, animObj);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC8, tc13)
{
    AX_ANIMATOR animPlayer = NULL;
    AX_ABSTRACT_ANIMATION pAnimObj = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

