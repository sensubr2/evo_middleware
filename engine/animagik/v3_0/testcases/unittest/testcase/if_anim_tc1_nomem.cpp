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

static void* PU_NO_MALLOC(AX_UINT32 size)
{
    return NULL;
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


class ANIMTC1NM
{
private:
    public:
    ANIMTC1NM()
    {
        AXHost_InitAnimEngine(renderImage,
                            (AX_FUNPTR_MALLOC)PU_MALLOC,
                            (AX_FUNPTR_FREE)PU_FREE,
                            (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                            (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                            1,
                            AX_FALSE,
                            AX_FALSE, getDestnParam);

    }

    ~ANIMTC1NM()
    {
        
    }
};

BMOCK_TEST(ANIMTC1NM, BA_NULL)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR nullPlayer = NULL;
    AX_CLIENT_HANDLE client = (AX_CLIENT_HANDLE)0x1000;
    AX_BASIC_ANIMATION animObj;
    AX_ERROR_CODE retSuccess;

    BMOCK_REPLAY;

    AXHost_ShutdownAnimEngine();

    AXHost_InitAnimEngine(renderImage,
                        (AX_FUNPTR_MALLOC)PU_NO_MALLOC,
                        (AX_FUNPTR_FREE)PU_FREE,
                        (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                        (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                        1,
                        AX_FALSE,
                        AX_FALSE, getDestnParam);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateBasicAnimation(&animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR_NO_MEM);
    AXHost_ShutdownAnimEngine();

    BMOCK_VERIFY;
}

BMOCK_TEST(ANIMTC1NM, PA_NULL)
{
    AX_PARALLEL_ANIMATION pAnimObj;
    AX_ERROR_CODE retSuccess;

    BMOCK_REPLAY;

    AXHost_ShutdownAnimEngine();

    AXHost_InitAnimEngine(renderImage,
                        (AX_FUNPTR_MALLOC)PU_NO_MALLOC,
                        (AX_FUNPTR_FREE)PU_FREE,
                        (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                        (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                        1,
                        AX_FALSE,
                        AX_FALSE, getDestnParam);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateParallelAnimation(&pAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR_NO_MEM);
    AXHost_ShutdownAnimEngine();

    BMOCK_VERIFY;
}

BMOCK_TEST(ANIMTC1NM, SA_NULL)
{
    AX_SEQUENTIAL_ANIMATION sAnimObj;
    AX_ERROR_CODE retSuccess;

    BMOCK_REPLAY;

    AXHost_ShutdownAnimEngine();

    AXHost_InitAnimEngine(renderImage,
                        (AX_FUNPTR_MALLOC)PU_NO_MALLOC,
                        (AX_FUNPTR_FREE)PU_FREE,
                        (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                        (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                        1,
                        AX_FALSE,
                        AX_FALSE, getDestnParam);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateSequentialAnimation(&sAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR_NO_MEM);
    AXHost_ShutdownAnimEngine();

    BMOCK_VERIFY;
}

BMOCK_TEST(ANIMTC1NM, DA_NULL)
{
    AX_DELAYED_ANIMATION dAnimObj;
    AX_ERROR_CODE retSuccess;

    BMOCK_REPLAY;

    AXHost_ShutdownAnimEngine();

    AXHost_InitAnimEngine(renderImage,
                        (AX_FUNPTR_MALLOC)PU_NO_MALLOC,
                        (AX_FUNPTR_FREE)PU_FREE,
                        (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                        (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                        1,
                        AX_FALSE,
                        AX_FALSE, getDestnParam);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateDelayedAnimation(&dAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR_NO_MEM);
    AXHost_ShutdownAnimEngine();

    BMOCK_VERIFY;
}

BMOCK_TEST(ANIMTC1NM, LA_NULL)
{
    AX_LOOP_ANIMATION lAnimObj;
    AX_ERROR_CODE retSuccess;

    BMOCK_REPLAY;

    AXHost_ShutdownAnimEngine();

    AXHost_InitAnimEngine(renderImage,
                        (AX_FUNPTR_MALLOC)PU_NO_MALLOC,
                        (AX_FUNPTR_FREE)PU_FREE,
                        (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                        (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                        1,
                        AX_FALSE,
                        AX_FALSE, getDestnParam);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateLoopAnimation(&lAnimObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR_NO_MEM);
    AXHost_ShutdownAnimEngine();

    BMOCK_VERIFY;
}



