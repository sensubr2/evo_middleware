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


class PLAYERTC1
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
	PLAYERTC1():retSuccess(AX_OK), retFailure(AX_ERROR)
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

	~PLAYERTC1()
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
	AX_ABSTRACT_ANIMATION animConfigObj;
	AX_CLIENT_HANDLE client;
	AX_ANIMATOR animator;

	AX_ANIMATION_CONFIGURATION config;
	AX_EFFECT_LIST effectList;
	AX_RECT startClipRect;
	AX_RECT endClipRect;
	AX_COLOR_RECT startClrRect;
	AX_COLOR_RECT endClrRect;

	void * Opmem;
    AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(PLAYERTC1, invalid_param_1)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR *nullPlayer = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(nullPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC1, invalid_param_2)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR returnPlayer = NULL;
    AX_CLIENT_HANDLE nullClient = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&returnPlayer, nullClient, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    BOOST_CHECK_EQUAL(returnPlayer, (void *)NULL);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC1, invalid_param_3)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR returnPlayer = NULL;
    AX_ABSTRACT_ANIMATION nullAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&returnPlayer, client, nullAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    BOOST_CHECK_EQUAL(returnPlayer, (void *)NULL);

    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC1, invalid_param_all)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR *nullPlayer = NULL;
    AX_ABSTRACT_ANIMATION nullAnimObj = NULL;
    AX_CLIENT_HANDLE nullClient = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(nullPlayer, nullClient, nullAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(nullPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

/*

TODO: Animation state has to be validated before creating the animator instance
BMOCK_TEST(PLAYERTC1, animObj_invalid)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR returnPlayer = NULL;

    BMOCK_REPLAY;

    AX_SetAnimState(animObj1, AX_ANIM_STATE_INVALID);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&returnPlayer, client, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    BOOST_CHECK_EQUAL(returnPlayer, (void *)NULL);

    BMOCK_VERIFY;
}
*/
BMOCK_TEST(PLAYERTC1, animObj_configured)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR returnPlayer = NULL;

    BMOCK_REPLAY;

    AX_SetAnimState(animObj1, AX_ANIM_STATE_CONFIGURED);
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&returnPlayer, client, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(returnPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(PLAYERTC1, animObj_started)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR returnPlayer = NULL;

    BMOCK_REPLAY;

    AX_SetAnimState(animObj1, AX_ANIM_STATE_STARTED);
    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&returnPlayer, client, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(returnPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}


BMOCK_TEST(PLAYERTC1, animObj_in_group)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR returnPlayer = NULL;
    AX_PARALLEL_ANIMATION groupAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&groupAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(groupAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&returnPlayer, client, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(returnPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    animObj1 = NULL;

    AX_DisposeAnimObj(groupAnimObj);

    BMOCK_VERIFY;
}


BMOCK_TEST(PLAYERTC1, animObj_already_player)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR returnPlayer = NULL, errorPlayer = NULL;


    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&returnPlayer, client, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&errorPlayer, client, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(returnPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
   
    BMOCK_VERIFY;
}



