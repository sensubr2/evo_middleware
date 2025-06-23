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


class PLAYERTC1NM
{
private:
    public:
    PLAYERTC1NM()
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

    ~PLAYERTC1NM()
    {
        
    }
};

BMOCK_TEST(PLAYERTC1NM, invalid_param_1)
{
    AX_BOOL activeStatus = AX_FALSE;
    AX_ANIMATOR nullPlayer = NULL;
    AX_CLIENT_HANDLE client = (AX_CLIENT_HANDLE)0x1000;
    AX_BASIC_ANIMATION animObj;
    AX_ERROR_CODE retSuccess;

    BMOCK_REPLAY;
    AXHost_CreateAnimationClient(&client);
    AX_CreateBasicAnimation(&animObj);
    
    AXHost_DestroyAnimationClient(client);
    AXHost_ShutdownAnimEngine();
    AXHost_InitAnimEngine(renderImage,
                        (AX_FUNPTR_MALLOC)PU_NO_MALLOC,
                        (AX_FUNPTR_FREE)PU_FREE,
                        (AX_FUNPTR_ANIMATION_LOCK )lockAnim,
                        (AX_FUNPTR_ANIMATION_UNLOCK )unLockAnim,
                        1,
                        AX_FALSE,
                        AX_FALSE, getDestnParam);

    BOOST_CHECK_NO_THROW(retSuccess = AX_CreateAnimator(&nullPlayer, client, animObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    AX_DisposeAnimObj(animObj);

    BMOCK_VERIFY;
}

