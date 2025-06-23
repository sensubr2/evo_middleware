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


class AbsAnimTC1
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
        AX_SetFadeEffect(effectList, 0, 255);

        config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
        config.duration = 1000;
        config.listEffect = effectList;
        config.loopCount = 0;
        config.loopPlayMode = AX_NO_LOOP_PLAY;

    
        /*Configure the animation object*/
        AX_ConfigureBasicAnimation(obj, config);
    }
    public:
    AbsAnimTC1():retSuccess(AX_OK)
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

        AX_CreateBasicAnimation(&animObj);
        
        createConfiguration(animObj);
    }

    ~AbsAnimTC1()
    {        
        if(animObj != NULL)
            AX_DisposeAnimObj(animObj);
        AXHost_DestroyAnimationClient(client);
        AXHost_ShutdownAnimEngine();
    }
    AX_ERROR_CODE retSuccess;
    AXSys *sys;
    AX_BASIC_ANIMATION animObj;
    AX_CLIENT_HANDLE client;
    AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(AbsAnimTC1, tc0)
{
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimTag(animObj, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc1)
{
    AX_ABSTRACT_ANIMATION animObj = NULL;
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimTag(animObj, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc2)
{
    AX_ABSTRACT_ANIMATION animObj = NULL;
    AX_INT32 tag = 0;
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimTag(animObj, &tag));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc3)
{
    AX_INT32 tag = 0;
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimTag(animObj, 1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimTag(animObj, &tag));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    BOOST_CHECK_EQUAL(tag, 1);

    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc3_1)
{
    AX_INT32 *tag = NULL;
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimTag(animObj, tag));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc4)
{
    void* useData = NULL;
    
    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimUserData(animObj, useData));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc5)
{
    void* useData = (void*)0x1000;
    AX_ABSTRACT_ANIMATION animObj = NULL;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimUserData(animObj, useData));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc6)
{
    void* useData = (void*)0x1000;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimUserData(animObj, useData));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc7)
{
    void* useData = NULL;

    BMOCK_REPLAY;
    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimUserData(animObj, (void*)0x1000));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimUserData(animObj, &useData));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    BOOST_CHECK_EQUAL(useData, (void*)0x1000);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc8)
{
    void* useData = NULL;
    AX_ABSTRACT_ANIMATION animObj = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimUserData(animObj, &useData));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc9)
{
    void** useData = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimUserData(animObj, useData));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc10)
{
    AX_RECT clipArea = {0, 0, 100, 100};
    AX_ABSTRACT_ANIMATION animObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimClipArea(animObj, clipArea));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc11)
{
    AX_RECT clipArea = {0, 0, 100, 100};

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimClipArea(animObj, clipArea));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc12)
{
    AX_RECT *clipArea = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimClipArea(animObj, clipArea));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc13)
{
    AX_RECT clipArea = { 0 };
    AX_ABSTRACT_ANIMATION animObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimClipArea(animObj, &clipArea));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc14)
{
    AX_RECT clipArea = { 0 };
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimClipArea(animObj, &clipArea));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc15)
{
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    animObj = NULL;
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc16)
{
    AX_ABSTRACT_ANIMATION animObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_DisposeAnimObj(animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc17)
{
    AX_ABSTRACT_ANIMATION animObj = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimState(animObj, AX_ANIM_STATE_STOPPED));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc18)
{
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimState(animObj, AX_ANIM_STATE_STOPPED));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc19)
{
    AX_ANIM_STATE *animState = NULL;
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimState(animObj, animState));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc20)
{
    AX_ABSTRACT_ANIMATION animObj = NULL;
    AX_ANIM_STATE  animState;
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimState(animObj, &animState));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc21)
{
    AX_ANIM_STATE  animState;
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimState(animObj, &animState));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc22)
{
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimZIndex(animObj, 10));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc23)
{
    AX_ABSTRACT_ANIMATION animObj = NULL;
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SetAnimZIndex(animObj, 10));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc24)
{
    AX_INT32 *zIndex = NULL;
    
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimZIndex(animObj, zIndex));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc25)
{
    AX_ABSTRACT_ANIMATION animObj = NULL;
    AX_INT32 zIndex;
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimZIndex(animObj, &zIndex));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc26)
{
    AX_INT32 zIndex;
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_GetAnimZIndex(animObj, &zIndex));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc27)
{
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_BringAnimToFront(animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc28)
{
    AX_ABSTRACT_ANIMATION animObj = NULL;
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_BringAnimToFront(animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc29)
{
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SendAnimToBack(animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    BMOCK_VERIFY;
}

BMOCK_TEST(AbsAnimTC1, tc30)
{
    AX_ABSTRACT_ANIMATION animObj = NULL;
    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AX_SendAnimToBack(animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    BMOCK_VERIFY;
}



/*
TODO: 
1. Need to write tc for all states
2. Need to write tc zIndex

*/
