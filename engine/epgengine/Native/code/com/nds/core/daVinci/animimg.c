/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTv Engine
*  Task/Module Name    :  VM Native code wrappers
*  File Name           :  animImg.c
*  Author              :  Amit Sharma
*  Originated          :  9th April 2006
*  Description         :  This file contains functions implementation of Listener
*                         for the Callback from the core for Animated Image
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   amits  $$Date:   Mar 30 2007 19:27:50  $
*
******************************************************************************/
#include "natdata.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "type.h"
#include "apitype.h"
#include "nds_comm.h"
#include "apigui.h"
#include "apigfx.h"
#include "api_dvci.h"
#include "api_cmm.h"
#include "nat.h"
#include "applog.h"

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#include "gre_misc.h"
#endif
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_ANIMIMG_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static jobject  listenerObj = 0;     /* The Java listener object ID */
static NAT_METHOD methp      = NULLVAL;
static NatEnv* gJEnv = NULL;

/***************************************************************************************************
 *
 * Function name : Java_com_nds_core_daVinci_AnimatedImageHandler_nativeInstallAnimatedImageListener
 *
 * Description   : Native implementation of installAnimatedImageListener
 *
 ***************************************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_daVinci_AnimatedImageHandler_nativeInstallAnimatedImageListener(NatEnv *env , jclass thisClass, jobject listener)
{
    NAT_CLASSREF clsp;
	i16 firstMethodIndx = 0;

    EPGE_ENTRY_DBG(("daVinci_AnimatedImageHandler_nativeInstallAnimatedImageListener"));
	if(listener != 0)
	{

		clsp = NAT_GET_OBJCLASSREF(env, listener);

		if(clsp != NULL)
		{
		    listenerObj = listener;
#ifndef FEATURE_STANDARD_JNI
		    firstMethodIndx = clsp->first_method_index;
#endif
			methp = NAT_GET_METHOD(env, clsp, firstMethodIndx, "callbackMethod", "(II)V");
			gJEnv = env;
		}
		else
		{
			EPGE_DBG(("Java_com_nds_core_daVinci_AnimatedImageHandler_nativeInstallAnimatedImageListener: Class pointer is NULL"));
		}
    }
    else
    {
        listenerObj = 0;
        methp      = NULLVAL;
		gJEnv = NULL;
    }

    EPGE_EXIT_DBG(("daVinci_AnimatedImageHandler_nativeInstallAnimatedImageListener"));
}

/***************************************************************************************************
 *
 * Function name : com_nds_core_daVinci_shutdown
 *
 * Description   : UnInstall callback Notification when Platform shut down
 *
 ***************************************************************************************************/
void com_nds_core_daVinci_shutdown(void)
{

    listenerObj = 0;

    methp = NULLVAL;
    gJEnv = NULL;
    EPGE_ENTRY_DBG(("daVinci_shutdown"));

    /* Remove all the Images from list and free the memory */

    APIDavinci_RemoveAllAnimImage();

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
	APIDavinci_ShutDown();/*Fusion-Graphics related cleanup done here*/
#endif
    EPGE_EXIT_DBG(("daVinci_shutdown"));

}

/***************************************************************************************************
 *
 * Function name : ImageStateChangedHandler
 *
 * Description   : Image state change handler function.
 *
 * Parameter     : event - IMAGE_DECODED_STATUS
 *                 payload - PL_IMAGE_DECODED_STATUS
 *
 * Returns       : OK or ERROR.
 *
 ***************************************************************************************************/
STATUS ImageStateChangedHandler(ULONG event, void *payload)
{
    PL_IMAGE_DECODED_STATUS *payloadPtr = (PL_IMAGE_DECODED_STATUS *)payload;
    EPGE_ENTRY_DBG(("ImageStateChangedHandler"));

    if ( (payloadPtr != NULL) && (payloadPtr->image_type == GIF_IMAGE) && (payloadPtr->image_tag != NULL))
    {

        if (methp != NULLVAL )
        {
#ifdef ENABLE_LP64_SUPPORT
            CALL_VOID_METHOD_NPARAMS(gJEnv, methp, listenerObj, 0, 2,
                (jint)((uintptr_t)payloadPtr->image_tag - (uintptr_t)APIGetMallocBufferBase()), (jint)payloadPtr->status);
#else
            CALL_VOID_METHOD_NPARAMS(gJEnv, methp, listenerObj, 0, 2, (jint)payloadPtr->image_tag, (jint)payloadPtr->status);
#endif
        }
    }

    EPGE_EXIT_DBG(("ImageStateChangedHandler"));

    return STATUS_DEFER_DEFAULT;
}
