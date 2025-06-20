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


class HostTC
{
    public:
    HostTC():retSuccess(AX_OK)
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

    ~HostTC()
    {
        AXHost_ShutdownAnimEngine();
    }
    AX_ERROR_CODE retSuccess;
    AXSys *sys;
    AX_CLIENT_HANDLE client;

    void * Opmem;
    AX_IMAGE_HANDLE planeToRender;
};

BMOCK_TEST(HostTC, tc0)
{
    AX_CLIENT_HANDLE *nullClientHandle = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(nullClientHandle));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

BMOCK_TEST(HostTC, tc1)
{
    AX_CLIENT_HANDLE clientHandle = NULL;
    AX_CLIENT_HANDLE errorClientHandle = NULL;

    BMOCK_REPLAY;

    BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(&clientHandle));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    /*Only one shoule be created*/
    BOOST_CHECK_NO_THROW(retSuccess = AXHost_CreateAnimationClient(&errorClientHandle));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    BOOST_CHECK_NO_THROW(retSuccess = AXHost_DestroyAnimationClient(clientHandle));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AXHost_DestroyAnimationClient(errorClientHandle));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    BMOCK_VERIFY;
}

