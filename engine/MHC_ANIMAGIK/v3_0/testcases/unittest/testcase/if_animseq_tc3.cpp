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

static void A3_StatusCallBack ( AX_ABSTRACT_ANIMATION animation_tag, AX_ANIM_STATE animation_state, AX_BOOL auto_status_update)
{

}

class SeqAnimationTC3
{
    public:
        void createConfiguration(AX_BASIC_ANIMATION  obj)
        {
            AX_ANIMATION_CONFIGURATION config;
            AX_EFFECT_LIST effectList;
            AX_IMAGE_STRUCT dstImage = { 0 };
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
            
            dstImage.bitmapHeight = 576;
            dstImage.bitmapWidth = 720;
            dstImage.inputRect.x = dstImage.inputRect.y = 0;
            dstImage.inputRect.width = 720;
            dstImage.inputRect.height = 576;
            dstImage.imageHandle = 100;
            config.dstImage = dstImage;

            /*Configure the animation object*/
            AX_ConfigureBasicAnimation(obj, config);
        }

    public:
        SeqAnimationTC3():retSuccess(AX_OK), animObj2(NULL), animObj1(NULL), animObj(NULL)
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
            AX_SetAnimCallback(A3_StatusCallBack);
            AXHost_CreateAnimationClient(&animClient);

            AX_IMAGE_STRUCT animDest;
            AX_RECT ipRect = {0, 0, 720, 576};

            animDest.bitmapWidth = 720;
            animDest.bitmapHeight = 576;
            animDest.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
            animDest.bitmap = NULL;
            animDest.inputRect = ipRect;


            AXHost_SetDefaultAnimDestination(animDest);
            /*Creating the animation object*/    
            /*AX_CreateBasicAnimation(&animObj);

            AX_CreateBasicAnimation(&animObj1);
            AX_CreateBasicAnimation(&animObj2);*/
            
            /*createConfiguration(animObj);
            createConfiguration(animObj1);
            createConfiguration(animObj2);*/

            AX_CreateSequentialAnimation(&seqAnimObj);

            AX_CreateAnimator(&animPlayer, animClient, seqAnimObj);
        }

        ~SeqAnimationTC3()
        {
            AX_DestroyAnimator(animPlayer);


            AXHost_AdvanceRefreshCycle(animClient);
            AXHost_RenderAnimationObjects(animClient, planeToRender);
            AXHost_AdvanceRefreshCycle(animClient);
        


            AXHost_DestroyAnimationClient(animClient);
            AXHost_ShutdownAnimEngine();
        }
        AX_ERROR_CODE retSuccess;
        AXSys *sys;
        AX_BASIC_ANIMATION animObj;
        AX_BASIC_ANIMATION animObj1;
        AX_BASIC_ANIMATION animObj2;
        AX_ABSTRACT_ANIMATION animConfigObj;
        AX_CLIENT_HANDLE animClient;
        AX_ANIMATOR animPlayer;
        void * Opmem;
        AX_IMAGE_HANDLE planeToRender;
        AX_SEQUENTIAL_ANIMATION  seqAnimObj;
        
};

BMOCK_TEST(SeqAnimationTC3, tc0)
{    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DisplayInitialFrame(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_DisposeAnimObj(animObj);
    AX_DisposeAnimObj(animObj1);
    AX_DisposeAnimObj(animObj2);

    BMOCK_VERIFY;
}


BMOCK_TEST(SeqAnimationTC3, tc1)
{
    
    BMOCK_REPLAY;
    
    BOOST_CHECK_NO_THROW(retSuccess = AX_DisplayInitialFrame(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);

    AX_DisposeAnimObj(animObj);
    AX_DisposeAnimObj(animObj1);
    AX_DisposeAnimObj(animObj2);

    BMOCK_VERIFY;
}


BMOCK_TEST(SeqAnimationTC3, tc2)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj2);   

    AX_DisplayInitialFrame(animPlayer);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(animPlayer, animObj2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc3)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj2);   

    AX_DisplayInitialFrame(animPlayer);

    BOOST_CHECK_NO_THROW(retSuccess = AX_PauseAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc4)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj2);   

    AX_StartAnimator(animPlayer);

    BOOST_CHECK_NO_THROW(retSuccess = AX_PauseAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc5)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj2);   

    AX_StartAnimator(animPlayer);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc6)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj2);   

    AX_StartAnimator(animPlayer);
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AX_PauseAnimator(animPlayer);
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc7)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj2);   

    AX_DisplayInitialFrame(animPlayer);
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc8)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    /*AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj2);   */

    BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc9)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj2);   

    BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    BMOCK_VERIFY;
}
BMOCK_TEST(SeqAnimationTC3, tc10)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_DESTROYED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ShowAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);
    
    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_STARTED);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc11)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    /*AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj2);   */

    BOOST_CHECK_NO_THROW(retSuccess = AX_ShowAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StopAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc12)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_DESTROYED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);
    
    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_STARTED);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc13)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_STOPPED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_HideAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc14)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_DESTROYED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ReverseAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_ERROR);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc15)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_STOPPED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ReverseAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc16)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_DESTROYED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc17)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_PAUSED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_ResumeAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc18)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_STOPPED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc19)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_DESTROYED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_StartAnimator(animPlayer));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc20)
{    
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(seqAnimObj, animObj);   
    AX_AddToSequentialAnimation(seqAnimObj, animObj1);   
    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(seqAnimObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_SetAnimState(seqAnimObj, AX_ANIM_STATE_DESTROYED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RemoveFromSequentialAnimation(seqAnimObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc21)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   

    AX_CreateSequentialAnimation(&tSeqObj);

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RemoveFromSequentialAnimation(tSeqObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    AX_DisposeAnimObj(tSeqObj);
    AX_DisposeAnimObj(animObj1);
    AX_DisposeAnimObj(animObj);

    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc22)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);
    
    AX_CreateSequentialAnimation(&tSeqObj);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   


    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RemoveFromSequentialAnimation(tSeqObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DisposeAnimObj(tSeqObj);
    AX_DisposeAnimObj(animObj1);

    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc23)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    AX_ANIMATOR tanimPlayer = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);
    
    AX_CreateSequentialAnimation(&tSeqObj);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   


    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RemoveFromSequentialAnimation(tSeqObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_CreateAnimator(&tanimPlayer, animClient, tSeqObj);

    AX_StartAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RemoveFromSequentialAnimation(tSeqObj, tSeqObj));
    BOOST_CHECK_EQUAL(retSuccess, AX_BAD_PARAM);

    AX_DestroyAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc24)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    AX_ANIMATOR tanimPlayer = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);
    
    AX_CreateSequentialAnimation(&tSeqObj);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_CreateAnimator(&tanimPlayer, animClient, tSeqObj);

    AX_StartAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RemoveFromSequentialAnimation(tSeqObj, animObj1));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DestroyAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc25)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    AX_SEQUENTIAL_ANIMATION tSeqObj1 = NULL;
    AX_ANIMATOR tanimPlayer = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);
    
    AX_CreateSequentialAnimation(&tSeqObj);
    AX_CreateSequentialAnimation(&tSeqObj1);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj1, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);
    AX_AddToSequentialAnimation(tSeqObj, tSeqObj1);   

    AX_CreateAnimator(&tanimPlayer, animClient, tSeqObj);

    AX_StartAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    BOOST_CHECK_NO_THROW(retSuccess = AX_RemoveFromSequentialAnimation(tSeqObj1, animObj2));
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_DestroyAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    

    BMOCK_VERIFY;
}


BMOCK_TEST(SeqAnimationTC3, tc26)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    AX_ANIMATOR tanimPlayer = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);
    
    AX_CreateSequentialAnimation(&tSeqObj);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_CreateAnimator(&tanimPlayer, animClient, tSeqObj);

    AX_StartAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AX_SetAnimState(tSeqObj, AX_ANIM_STATE_DESTROYED);

    BOOST_CHECK_NO_THROW(retSuccess = AX_DestroyAnimationInAnimator(tanimPlayer, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_INVALID_STATE);

    animObj2 = NULL;
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AX_DestroyAnimator(tanimPlayer);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc27)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    AX_ANIMATOR tanimPlayer = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);
    
    AX_CreateSequentialAnimation(&tSeqObj);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_CreateAnimator(&tanimPlayer, animClient, tSeqObj);

    AX_StartAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    
    AX_DestroyAnimator(tanimPlayer);

    BMOCK_VERIFY;
}


BMOCK_TEST(SeqAnimationTC3, tc28)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    AX_ANIMATOR tanimPlayer = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);
    
    AX_CreateSequentialAnimation(&tSeqObj);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_CreateAnimator(&tanimPlayer, animClient, tSeqObj);

    AX_RestartAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    
    AX_DestroyAnimator(tanimPlayer);

    BMOCK_VERIFY;
}


BMOCK_TEST(SeqAnimationTC3, tc29)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    AX_ANIMATOR tanimPlayer = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);
    
    AX_CreateSequentialAnimation(&tSeqObj);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_CreateAnimator(&tanimPlayer, animClient, tSeqObj);

    AX_RestartAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AX_DestroyAnimationInAnimator(tanimPlayer, animObj);
    


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    
    AX_DestroyAnimator(tanimPlayer);

    BMOCK_VERIFY;
}

BMOCK_TEST(SeqAnimationTC3, tc30)
{    
    AX_SEQUENTIAL_ANIMATION tSeqObj = NULL;
    AX_ANIMATOR tanimPlayer = NULL;
    BMOCK_REPLAY;
    
    /*Creating the animation object*/    
    AX_CreateBasicAnimation(&animObj);
    AX_CreateBasicAnimation(&animObj1);
    AX_CreateBasicAnimation(&animObj2);

    createConfiguration(animObj);
    createConfiguration(animObj1);
    createConfiguration(animObj2);
    
    AX_CreateSequentialAnimation(&tSeqObj);

    AX_AddToSequentialAnimation(tSeqObj, animObj);   
    AX_AddToSequentialAnimation(tSeqObj, animObj1);   

    BOOST_CHECK_NO_THROW(retSuccess = AX_AddToSequentialAnimation(tSeqObj, animObj2));  
    BOOST_CHECK_EQUAL(retSuccess, AX_OK);

    AX_CreateAnimator(&tanimPlayer, animClient, tSeqObj);

    AX_StartAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AX_RestartAnimator(tanimPlayer);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    AX_DestroyAnimationInAnimator(tanimPlayer, animObj);
    


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

        AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);


    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);
    
    AXHost_AdvanceRefreshCycle(animClient);
    AXHost_RenderAnimationObjects(animClient, planeToRender);

    
    AX_DestroyAnimator(tanimPlayer);

    BMOCK_VERIFY;
}

