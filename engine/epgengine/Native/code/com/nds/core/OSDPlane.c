/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  
*  Task/Module Name    :  VM native methods
*  File Name           :  OSDPlane.c
*  Author              :  Bonnie M
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.OSDPlane native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
******************************************************************************/
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif
#include "type.h"
#include "apitype.h"
#include "natdata.h"
#include "com_nds.h"

#include "apigui.h"
#include "apigfx.h"
#include "nat.h"
#include "api_dvci.h"
#include "natdavinci.h"

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VIDEO_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
static NatEnv* gEnv = NULL;

#include "gre_misc.h"

static
jobject		callbackObj			=	0;

static
FDMethod	*callbackMeth		=	NULL;
#endif

 /*! \brief  holds payload of the status message(Transition status) */
typedef struct pl_transition_status
{
    LONG status;
} PL_TRANSITION_STATUS;
/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_OSDPlane_onScreenLock
 *  Description   : Native method implementation for Com::nds::core::OSDPlane::freeze()
 *
 *  Arguments     : env					Java context
 *
 *	Returns		  : MC_TRUE if success
 *					MC_FALSE if failure
 *
 ******************************************************************************/
NATEXPORT jboolean NATCALL Java_com_nds_core_OSDPlane_stopOSDComposition(NatEnv *env , jclass thisclass)
{
	jboolean rc = NAT_FALSE;
    STATUS status = OK;
	
	EPGE_ENTRY_DBG(("Java_com_nds_core_OSDPlane_stopOSDComposition"));
	status = APIDavinci_OnscreenLock(0);
	if(status == OK)
	{
		rc = NAT_TRUE;
	}
	raiseExceptionWithMsg(env, status, (u8 *)"Java_com_nds_core_OSDPlane_stopOSDComposition");
    EPGE_DBG(("Java_com_nds_core_OSDPlane_stopOSDComposition -> status = %d, rc = %d", status, rc));
	EPGE_EXIT_DBG(("Java_com_nds_core_OSDPlane_stopOSDComposition"));
	return rc;
	
}
/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_OSDPlane_onScreenUnlock
 *  Description   : Native method implementation for Com::nds::core::OSDPlane::unfreeze()
 *
 *  Arguments     : env		-			Java context
 *
 *	Returns		  : MC_TRUE if success
 *					MC_FALSE if failure
 *
 ******************************************************************************/
NATEXPORT jboolean NATCALL Java_com_nds_core_OSDPlane_resumeOSDComposition(NatEnv *env, jclass thisclass)
{
	jboolean rc = NAT_FALSE;
    STATUS status = OK;
	
	EPGE_ENTRY_DBG(("Java_com_nds_core_OSDPlane_resumeOSDComposition"));
	status = APIDavinci_OnscreenUnlock();
	if(status == OK)
	{
		rc = NAT_TRUE;
	}
	raiseExceptionWithMsg(env, status, (u8 *)"exception in Java_com_nds_core_OSDPlane_resumeOSDComposition");
    EPGE_DBG(("Java_com_nds_core_OSDPlane_resumeOSDComposition -> status = %d, rc = %d", status, rc));
	EPGE_EXIT_DBG(("Java_com_nds_core_OSDPlane_resumeOSDComposition"));
	return rc;
	
}
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_OSDPlane_natApplyTransition
 *  Description   : Native method implementation for Com::nds::core::OSDPlane::applyTransition()
 *
 *  Arguments     : env		-			Java context
 *
 *	Returns		  : 1 if success
 *					-1 if failure
 *
 ******************************************************************************/


NATEXPORT jint NATCALL Java_com_nds_core_OSDPlane_natApplyTransition(NatEnv* env, jclass thisClass, jint startAlpha, jint endAlpha, jint duration)
{
	STATUS status = ERROR;

	status = APIApplyFadeTransition(startAlpha, endAlpha, duration);

	gEnv = env;

	return ((status == OK) ? 1 : -1);
}

NATEXPORT void NATCALL Java_com_nds_core_OSDPlane_natSetListener( NatEnv *env , jclass thisClass, jobject callbackObject )
{
	int meth_index = 0;
	NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env,callbackObject);
	gEnv = env;
#ifndef FEATURE_STANDARD_JNI
		meth_index = clsp->first_method_index;
#endif
	callbackObj	  =	callbackObject;
	callbackMeth = NAT_GET_METHOD(env, clsp, meth_index,"event","(I)V");
}

STATUS OSDPlaneTransitionHandler(ULONG event, void *payload)
{
	PL_TRANSITION_STATUS *pl = (PL_TRANSITION_STATUS*)payload;

	EPGE_ENTRY_DBG(("OSDPlaneTransitionHandler"));

	if	( NULL != pl )
	{
		if ( ( callbackObj != NULL ) && ( callbackMeth != NULL ) )
		{
			CALL_VOID_METHOD_NPARAMS(gEnv,
						   callbackMeth,
						   callbackObj,
						   0,   /* refs mask */
						   1,   /* num params */
						   (int)pl->status );
		}
	}

	EPGE_EXIT_DBG(("OSDPlaneTransitionHandler"));

	return OK;
}
#endif
