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

class Effects 
{
	public:
	Effects():retSuccess(AX_OK), retFailure(AX_ERROR)
	{
		AXHost_InitAnimEngine(renderImage,
                            (AX_FUNPTR_MALLOC)PU_MALLOC,
                            (AX_FUNPTR_FREE)PU_FREE,
                            (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                            (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                            1,
                            AX_FALSE,
                            AX_FALSE,getDestnParam);
		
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

		startPos.xPos = 100;
		startPos.yPos = 100;

		endPos.xPos = 200;
		endPos.yPos = 200;


		startRect.srcRect = startClipRect;
		startRect.dstRect = startClipRect;

		endRect.srcRect = startClipRect;
		endRect.dstRect = startClipRect;

		srcList.bitmapHeight = 100;
		srcList.bitmapWidth = 100;
		srcList.inputRect = startClipRect;
		srcList.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
		srcList.bitmap = NULL;	
        planeToRender = 100;
	}

	~Effects()
	{
		AXHost_ShutdownAnimEngine();
	}
	AX_ERROR_CODE retSuccess;
	AX_ERROR_CODE retFailure;
	AXSys *sys;
	AX_BASIC_ANIMATION animObj;
	AX_ABSTRACT_ANIMATION animConfigObj;
	AX_CLIENT_HANDLE client;
	AX_ANIMATOR animator;

	AX_ANIMATION_CONFIGURATION config;
	AX_EFFECT_LIST effectList;
	AX_RECT startClipRect;
	AX_RECT endClipRect;
	AX_POSITION startPos;
	AX_POSITION endPos;
	AX_WINDOW_PROPERTIES startRect;
	AX_WINDOW_PROPERTIES endRect;
	AX_IMAGE_STRUCT srcList;
	void * Opmem;
    AX_IMAGE_HANDLE planeToRender;

};


BMOCK_TEST(Effects, CreateMoveEffects)
{	
	AX_BOOL activeStatus = AX_FALSE;

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(&client));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateBasicAnimation(&animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_SetMoveEffect(effectList, startPos,endPos));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
	config.duration = 1000;
	config.listEffect = effectList;
	config.loopCount = 0;
	config.loopPlayMode = AX_NO_LOOP_PLAY;
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_DestroyAnimationClient(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BMOCK_VERIFY;
}

BMOCK_TEST(Effects, CreateWindowEffects)
{	
	AX_BOOL activeStatus = AX_FALSE;

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(&client));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateBasicAnimation(&animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_SetWindowEffect(effectList, startRect, endRect));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
	config.duration = 1000;
	config.listEffect = effectList;
	config.loopCount = 0;
	config.loopPlayMode = AX_NO_LOOP_PLAY;
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_DestroyAnimationClient(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BMOCK_VERIFY;
}

BMOCK_TEST(Effects, CreateMultiFrameEffects)
{	
	AX_BOOL activeStatus = AX_FALSE;

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(&client));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateBasicAnimation(&animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_SetMultiFrameEffect(effectList, &srcList, 1));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
	config.duration = 1000;
	config.listEffect = effectList;
	config.loopCount = 0;
	config.loopPlayMode = AX_NO_LOOP_PLAY;
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_DestroyAnimationClient(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BMOCK_VERIFY;
}


BMOCK_TEST(Effects, CreateFadeEffects)
{	
	AX_BOOL activeStatus = AX_FALSE;

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(&client));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateBasicAnimation(&animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_SetFadeEffect(effectList, 0, 200));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
	config.duration = 1000;
	config.listEffect = effectList;
	config.loopCount = 0;
	config.loopPlayMode = AX_NO_LOOP_PLAY;
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_DestroyAnimationClient(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BMOCK_VERIFY;
}
