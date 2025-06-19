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


class ParallelAnimationTC2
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

/*Destination Image*/            
            config.dstImage.bitmapWidth = 720;
            config.dstImage.bitmapHeight = 576;
            config.dstImage.inputRect.x = 0;
            config.dstImage.inputRect.y = 0;
            config.dstImage.inputRect.width = 720;
            config.dstImage.inputRect.height = 576;
            config.dstImage.paletteData = NULL;
            config.dstImage.userData = (void *)planeToRender;
            config.dstImage.bitmap = NULL;
            config.dstImage.imageHandle = (AX_IMAGE_HANDLE)planeToRender;
            


            /*Configure the animation object*/
            AX_ConfigureBasicAnimation(obj, config);
        }

    public:
        ParallelAnimationTC2():retSuccess(AX_OK)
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
            AX_CreateBasicAnimation(&animObj2);
            
            createConfiguration(animObj);
            createConfiguration(animObj1);
            createConfiguration(animObj2);
        }

        ~ParallelAnimationTC2()
        {            
            AXHost_DestroyAnimationClient(client);
            AXHost_ShutdownAnimEngine();
        }
        AX_ERROR_CODE retSuccess;
        AXSys *sys;
        AX_BASIC_ANIMATION animObj;
        AX_BASIC_ANIMATION animObj1;
        AX_BASIC_ANIMATION animObj2;
        AX_ABSTRACT_ANIMATION animConfigObj;
        AX_CLIENT_HANDLE client;
        AX_ANIMATOR animPlayer;
        void * Opmem;
        AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(ParallelAnimationTC2, tc0)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    AX_DisposeAnimObj(animObj);

    AX_DisposeAnimObj(parallelAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(ParallelAnimationTC2, tc1)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(animObj1, AX_ANIM_STATE_ACTIVATED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    AX_DisposeAnimObj(animObj);
    AX_DisposeAnimObj(animObj1);

    AX_DisposeAnimObj(parallelAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(ParallelAnimationTC2, tc2)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(parallelAnimObj, AX_ANIM_STATE_ACTIVATED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(animObj);

    AX_DisposeAnimObj(parallelAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(ParallelAnimationTC2, tc3)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);    

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(parallelAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(ParallelAnimationTC2, tc4)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);    

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToParallelAnimation(parallelAnimObj, animObj1, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimZIndex(animObj1, 1);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToParallelAnimation(parallelAnimObj, animObj, 10));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimZIndex(animObj, 10);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToParallelAnimation(parallelAnimObj, animObj2, 5));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    
    AX_DisposeAnimObj(parallelAnimObj);

    BMOCK_VERIFY;
}


BMOCK_TEST(ParallelAnimationTC2, tc5)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);    

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToParallelAnimation(parallelAnimObj, animObj1, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AX_SetAnimZIndex(animObj1, 1);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToParallelAnimation(parallelAnimObj, animObj, 2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimZIndex(animObj, 2);

    AX_SetAnimZIndex(animObj2, 3);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToParallelAnimation(parallelAnimObj, animObj2, 3));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(parallelAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(ParallelAnimationTC2, tc6)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;
    AX_PARALLEL_ANIMATION  subParallelAnimObj = NULL;


    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SendAnimToBack(animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_BringAnimToFront(subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(parallelAnimObj);
    parallelAnimObj = NULL;


    BMOCK_VERIFY;
}

BMOCK_TEST(ParallelAnimationTC2, tc7)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;
    AX_PARALLEL_ANIMATION  subParallelAnimObj = NULL;


    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SendAnimToBack(animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_BringAnimToFront(subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(parallelAnimObj);
    parallelAnimObj = NULL;


    BMOCK_VERIFY;
}

/*Clip Test for Entire Parallel Animation*/
BMOCK_TEST(ParallelAnimationTC2, tc8)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;
    AX_PARALLEL_ANIMATION  subParallelAnimObj = NULL;
    AX_RECT rect = { 0, 0, 100, 100 };

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimClipArea(parallelAnimObj, rect));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(parallelAnimObj);
    parallelAnimObj = NULL;


    BMOCK_VERIFY;
}

/*Clip Test for sub Animation*/
BMOCK_TEST(ParallelAnimationTC2, tc9)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;
    AX_PARALLEL_ANIMATION  subParallelAnimObj = NULL;
    AX_RECT rect = { 0, 0, 100, 100 };

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimClipArea(subParallelAnimObj, rect));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(parallelAnimObj);
    parallelAnimObj = NULL;


    BMOCK_VERIFY;
}

/*Clip Test for sub sub Animation*/
BMOCK_TEST(ParallelAnimationTC2, tc10)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;
    AX_PARALLEL_ANIMATION  subParallelAnimObj = NULL;
    AX_RECT rect = { 0, 0, 100, 100 };

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(subParallelAnimObj, animObj2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, subParallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimClipArea(animObj2, rect));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(parallelAnimObj);
    parallelAnimObj = NULL;


    BMOCK_VERIFY;
}

/*Clip Test for Parallel Animation without Any animation object*/
BMOCK_TEST(ParallelAnimationTC2, tc11)
{
    AX_PARALLEL_ANIMATION  parallelAnimObj = NULL;
    AX_PARALLEL_ANIMATION  subParallelAnimObj = NULL;
    AX_RECT rect = { 0, 0, 100, 100 };
    AX_RECT outRect = { 0 };


    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&parallelAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimClipArea(parallelAnimObj, rect));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToParallelAnimation(parallelAnimObj, animObj2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimClipArea(animObj2, &outRect));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    BOOST_CHECK_EQUAL(outRect.x, 0);
    BOOST_CHECK_EQUAL(outRect.y, 0);
    BOOST_CHECK_EQUAL(outRect.width, 720);
    BOOST_CHECK_EQUAL(outRect.height, 576);
    
    AX_DisposeAnimObj(parallelAnimObj);
    parallelAnimObj = NULL;


    BMOCK_VERIFY;
}


/*TODO: Need to write testcases for adding the animations in different states*/


