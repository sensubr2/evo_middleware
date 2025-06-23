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


class EffectTC
{
    public:
    EffectTC():retSuccess(AX_OK)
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

        AX_IMAGE_STRUCT animDest;
        AX_RECT ipRect = {0, 0, 720, 576};

        animDest.bitmapWidth = 720;
        animDest.bitmapHeight = 576;
        animDest.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
        animDest.bitmap = NULL;
        animDest.inputRect = ipRect;


        AXHost_SetDefaultAnimDestination(animDest);
    }

    ~EffectTC()
    {
        AXHost_ShutdownAnimEngine();
    }
    AX_ERROR_CODE retSuccess;
    AXSys *sys;
    AX_CLIENT_HANDLE client;

    void * Opmem;
    AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(EffectTC, tc0)
{
    AX_EFFECT_LIST *nullEffectList = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(nullEffectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc1)
{
    AX_EFFECT_LIST effectList = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc2)
{
    AX_EFFECT_LIST effectList = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetFadeEffect(effectList, 0, 255));

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc3)
{
    AX_EFFECT_LIST effectList = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetFadeEffect(effectList, 0, 255));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc4)
{
    AX_EFFECT_LIST effectList = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetFadeEffect(effectList, 0, 255));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc5)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_POSITION startPos = {0, 0}, endPos = {300, 300};

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetMoveEffect(effectList, startPos, endPos));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc6)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_POSITION startPos = {0, 0}, endPos = {300, 300};
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetMoveEffect(effectList, startPos, endPos));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc7)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_RECT startPos = {0, 0, 300, 300}, endPos = {300, 300, 300, 300};

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetClipEffect(effectList, startPos, endPos));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc8)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_RECT startPos = {0, 0, 300, 300}, endPos = {300, 300, 300, 300};
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetClipEffect(effectList, startPos, endPos));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc9)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_WINDOW_PROPERTIES  startWindow = {{0, 0, 300, 300},{0, 0, 300, 300}},
                          endWindow   = {{300, 300, 10, 10}, {300, 300, 300, 300}};
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetWindowEffect(effectList, startWindow, endWindow));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc10)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_WINDOW_PROPERTIES  startWindow = {{0, 0, 300, 300},{0, 0, 300, 300}},
                          endWindow   = {{300, 300, 10, 10}, {300, 300, 300, 300}};
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetWindowEffect(effectList, startWindow, endWindow));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc11)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_COLOR_RECT  startWindow = {{0, 0, 300, 300},0xFF00F0F0},
                   endWindow   = {{300, 300, 10, 10},0xFF00F0FF};
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetRectangleEffect(effectList, startWindow, endWindow));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc12)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_COLOR_RECT  startWindow = {{0, 0, 300, 300},0xFF00F0F0},
                   endWindow   = {{300, 300, 10, 10},0xFF00F0FF};
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetRectangleEffect(effectList, startWindow, endWindow));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc13)
{
    AX_EFFECT_LIST effectList = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetMultiFrameEffect(effectList, NULL, 10));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc14)
{
    AX_EFFECT_LIST effectList = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetMultiFrameEffect(effectList, NULL, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc15)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT srcImageFrames = {0};
    AX_RECT inputRect = {0, 0, 300, 300};

    srcImageFrames.bitmapHeight = 100;
    srcImageFrames.bitmapWidth = 100;
    srcImageFrames.inputRect = inputRect;
    srcImageFrames.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
    srcImageFrames.bitmap = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetMultiFrameEffect(effectList, &srcImageFrames, 0));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc16)
{
    AX_EFFECT_LIST effectList = NULL;
    AX_IMAGE_STRUCT srcImageFrames = {0};
    AX_RECT inputRect = {0, 0, 300, 300};

    srcImageFrames.bitmapHeight = 100;
    srcImageFrames.bitmapWidth = 100;
    srcImageFrames.inputRect = inputRect;
    srcImageFrames.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
    srcImageFrames.bitmap = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateEffectList(&effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetMultiFrameEffect(effectList, &srcImageFrames, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);


    BMOCK_VERIFY;
}

BMOCK_TEST(EffectTC, tc17)
{
    AX_EFFECT_LIST effectList = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyEffectList(effectList));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);


    BMOCK_VERIFY;
}


