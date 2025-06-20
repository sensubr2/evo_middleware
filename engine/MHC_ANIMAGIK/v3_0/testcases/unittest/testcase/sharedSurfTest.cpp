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

class SharedSurfTest 
{
	public:
	SharedSurfTest():retSuccess(AX_OK), retFailure(AX_ERROR)
	{
		AXHost_InitAnimEngine(renderImage,
                            (AX_FUNPTR_MALLOC)PU_MALLOC,
                            (AX_FUNPTR_FREE)PU_FREE,
                            (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                            (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                            1,
                            AX_TRUE,
                            AX_TRUE, getDestnParam);
		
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

	
	}

	~SharedSurfTest()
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
	AX_COLOR_RECT startClrRect;
	AX_COLOR_RECT endClrRect;

	void * Opmem;
    AX_IMAGE_HANDLE planeToRender;

};


BMOCK_TEST(SharedSurfTest, CreateAnimator)
{	
	AX_BOOL activeStatus = AX_FALSE;
	AX_RECT rect;
    AX_IMAGE_STRUCT dstImage = { 0 };
	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(NULL, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(NULL));
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(NULL, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(&client));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	
	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateBasicAnimation(&animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);


	BOOST_CHECK_NO_THROW(retSuccess = AX_SetRectangleEffect(effectList, startClrRect,endClrRect));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	BOOST_CHECK_NO_THROW(retSuccess = AX_SetClipEffect(effectList, startClipRect, endClipRect));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);
	
	config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
	config.duration = 10000;
	config.listEffect = effectList;
	config.loopCount = 0;
	config.loopPlayMode = AX_NO_LOOP_PLAY;

    dstImage.bitmapHeight = 576;
    dstImage.bitmapWidth = 720;
    dstImage.inputRect.x = dstImage.inputRect.y = 0;
    dstImage.inputRect.width = 720;

    dstImage.inputRect.height = 576;

    dstImage.imageHandle = planeToRender;
    config.dstImage = dstImage;


	BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	BOOST_CHECK_NO_THROW(retSuccess = AX_GetBasicAnimConfig(animObj, &config));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);


	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	BOOST_CHECK_NO_THROW(retSuccess = AX_GetConfigAnimation(animator, &animConfigObj));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(animObj, animConfigObj);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	BOOST_CHECK_NO_THROW(retSuccess = AX_DisplayInitialFrame(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimZIndex(animObj, 2));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_ShowAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_PauseAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_DoTansitionEffect(animator, 100, 0, 0xFF));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_SetBasicAnimBoundary(animObj, startClrRect.rect));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_GetDirtyRect(NULL, &rect));
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_GetDirtyRect(client, NULL));
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_GetDirtyRect(client, &rect));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animator));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_FALSE);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_DestroyAnimationClient(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BMOCK_VERIFY;
}


BMOCK_TEST(SharedSurfTest, BAFailed)
{	

	//Opmem = malloc(sizeof(AXBasicAnimation));
	//BMOCK_EXPECT_RETURN(Opmem, PU_MALLOC(sizeof(AXBasicAnimation)));

	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateBasicAnimation(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
	
	BMOCK_VERIFY;
}

#if 1
BMOCK_TEST(SharedSurfTest, AnimatorFailed)
{	
	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(&client));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, NULL, NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(NULL, NULL, NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_ShowAnimator(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_PauseAnimator(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_DisplayInitialFrame(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_RestartAnimator(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AX_ReverseAnimator(NULL));	
	BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_DestroyAnimationClient(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BMOCK_VERIFY;
}

BMOCK_TEST(SharedSurfTest, AbstractAnim)
{
	AX_BOOL activeStatus = AX_FALSE;
	AX_ANIM_STATE state;
	AX_INT32 zIndex = 0;
	AX_INT32 animTag = 0;
	void * userData = 0;
	AX_INT32 userDataVal = 0;
	AX_RECT clipRect = { 100, 100, 100, 100};
	AX_RECT forClipRectValidation = { 100, 100, 100, 100};
	BMOCK_REPLAY;

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(&client));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateBasicAnimation(&animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_SetRectangleEffect(effectList, startClrRect,endClrRect));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
	config.duration = 10;
	config.listEffect = effectList;
	config.loopCount = 0;
	config.loopPlayMode = AX_NO_LOOP_PLAY;
	
	BOOST_CHECK_NO_THROW(retSuccess = AX_ConfigureBasicAnimation(animObj, config));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&animator, client, animObj));	
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimator(animator));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimState(animObj, &state));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(state, AX_ANIM_STATE_DESTROYED);

	zIndex = 10;

	BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimZIndex(animObj, zIndex));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimZIndex(animObj, &zIndex));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(zIndex, 10);

	animTag = 10;

	BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimTag(animObj, animTag));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimTag(animObj, &animTag));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(animTag, 10);

	userData = &userDataVal;

	BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimUserData(animObj, userData));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimUserData(animObj, &userData));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	//BOOST_CHECK_EQUAL(userData, &userDataVal);

	BOOST_CHECK_NO_THROW(retSuccess = AX_SendAnimToBack(animObj));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_BringAnimToFront(animObj));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimClipArea(animObj, clipRect));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimClipArea(animObj, &clipRect));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);	
	//BOOST_CHECK_EQUAL(forClipRectValidation, clipRect);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_IsActiveAnimationsAvailable(client, &activeStatus));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);
	BOOST_CHECK_EQUAL(activeStatus, AX_TRUE);


	BOOST_CHECK_NO_THROW(retSuccess = AXHost_RenderAnimationObjects(client, planeToRender));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_AdvanceRefreshCycle(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BOOST_CHECK_NO_THROW(retSuccess = AXHost_DestroyAnimationClient(client));
	BOOST_CHECK_EQUAL(retSuccess, AX_OK);

	BMOCK_VERIFY;
}
#endif
