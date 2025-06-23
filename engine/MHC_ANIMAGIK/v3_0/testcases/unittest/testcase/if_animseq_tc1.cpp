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


class SeqAnimationTC1
{
        

    public:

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
        
        SeqAnimationTC1():retSuccess(AX_OK)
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

        ~SeqAnimationTC1()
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
        AX_ANIMATOR animator;
        void * Opmem;
        AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(SeqAnimationTC1, tc0)
{
    AX_PARALLEL_ANIMATION  seqAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateSequentialAnimation(&seqAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    AX_DisposeAnimObj(animObj);

    AX_DisposeAnimObj(seqAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC1, tc1)
{
    AX_PARALLEL_ANIMATION  seqAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateSequentialAnimation(&seqAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(animObj1, AX_ANIM_STATE_ACTIVATED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    AX_DisposeAnimObj(animObj);
    AX_DisposeAnimObj(animObj1);

    AX_DisposeAnimObj(seqAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC1, tc2)
{
    AX_PARALLEL_ANIMATION  seqAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateSequentialAnimation(&seqAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_ACTIVATED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(animObj);

    AX_DisposeAnimObj(seqAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC1, tc3)
{
    AX_PARALLEL_ANIMATION  seqAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateSequentialAnimation(&seqAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);    

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(seqAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC1, tc4)
{
    AX_PARALLEL_ANIMATION  seqAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateSequentialAnimation(&seqAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);    

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animObj1, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimZIndex(animObj1, 1);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animObj, 10));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimZIndex(animObj, 10);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animObj2, 5));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    
    AX_DisposeAnimObj(seqAnimObj);

    BMOCK_VERIFY;
}


BMOCK_TEST(SeqAnimationTC1, tc5)
{
    AX_PARALLEL_ANIMATION  seqAnimObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateSequentialAnimation(&seqAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);    

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animObj1, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
        
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animObj, 2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animObj2, 3));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(seqAnimObj);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC1, tc6)
{
    AX_PARALLEL_ANIMATION  seqAnimObj = NULL;
    AX_BASIC_ANIMATION animBasicObj[3];

    BMOCK_REPLAY;

    for (int loopCnt = 0; loopCnt < 3; loopCnt++)
    {
        AX_CreateBasicAnimation(&animBasicObj[loopCnt]);
        createConfiguration(animBasicObj[loopCnt]);
    }

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateSequentialAnimation(&seqAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);    

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animObj1, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
        
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animObj, 2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animObj2, 3));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    for (int loopCnt = 0; loopCnt < 3; loopCnt++)
    {
        AX_AddWithZIndexToSequentialAnimation(seqAnimObj, animBasicObj[loopCnt], loopCnt);
    }
    
    AX_DisposeAnimObj(seqAnimObj);

    BMOCK_VERIFY;
}



/*TODO: Need to write testcases for adding the animations in different states*/


