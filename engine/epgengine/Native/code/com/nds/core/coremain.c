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
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  coremain.c
*  Author              :  Steve Coul
*  Originated          :
*
*  Description         :  Native method implementation for com.nds.core.CoreMain class
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   wilsonj  $$Date:   May 15 2003 12:15:20  $
*
******************************************************************************/
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"

#endif
#include "type.h"
#include "apitype.h"
#include "natdata.h"
#include "nds_comm.h"
#ifndef FEATURE_STANDARD_JNI
#include "startup.h"
#endif
#include "nat.h"
#include "applog.h"

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#ifndef WIN32
#include "appbase.h"
#include "memcfg.h"
#include "nvram.h"
#include "apidld.h"
#include "system.h"
#endif /*WIN32*/
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
#ifdef FEATURE_MCHAI_DEBUGGER
#include <string.h>
#include "apirtc.h"
#include "xtv1_037.h"

#include "memcfg.h"
#include "natutil.h"
#include "appbase.h"
#endif
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_COREMAIN_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*

  A finalizer object is defined within CoreMain, and looks like :-

                final
                class FinalizerObject
                {
                    CoreApp app     =   null;

                    public
                    void run()
                    {
                        if ( app != null ) app.stop();
                        System.exit(0);
                    }

                    protected
                    FinalizerObject( CoreApp app )
                    {
                        this.app = app;
                    }

                }

  Please note the deliberate call to System.exit() after running a stop method.

  This is absolutely required. If the termination is happening as a result of
  a call to system.exit() ( or similar ) within an event handler such as BACK_KEY,
  then what happens is that, APPMGR calls hide, which calls platform shutdown, which
  calls our finalizer object. The stack frames and call history of the rest of the original
  handler are still on the stack, so our STOP method is invoked, then we return to the
  original exit handler code etc - but we may of released objects required by that routine.

  Net result - crash. By putting the call to system.exit() within our finalizer object,
  the callmethod primitive below will return directly after our shutdown routine because
  MC_EXIT_CALLED is set in the VM. This ignores previous call history, and allows us to
  continue shutting down the platform.

  Sorry - it's a little complicated.

  */

static
NAT_METHOD callbackMeth = NULLVAL;

static
jobject     callbackObj         =   0;

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
static NatEnv *gEnv = NULL;


static jobject	 	applicationHideListenerCallbackObj		= 0;
static jobject	 	applicationShowListenerCallbackObj		= 0;
NAT_METHOD		applicationHideListenerCallbackMeth        =  NULLVAL;
NAT_METHOD		applicationShowListenerCallbackMeth	=  NULLVAL;
static jobject	 	applicationPauseListenerCallbackObj		= 0;
static jobject	 	applicationResumeListenerCallbackObj		= 0;
NAT_METHOD		applicationPauseListenerCallbackMeth        =  NULLVAL;
NAT_METHOD		applicationResumeListenerCallbackMeth	=  NULLVAL;
static jobject	 	applicationReplaceFailedListenerCallbackObj		= 0;
NAT_METHOD		applicationReplaceFailedListenerCallbackMeth	=  NULLVAL;
#endif
#ifdef FEATURE_MCHAI_DEBUGGER
static
jobject	 	appicationStartListenerCallbackObj		= 0;
static
NAT_METHOD appicationStartListenerCallbackMeth	=  NULLVAL;
static BOOLEAN f_mode = FALSE;
static BOOLEAN AppStartPending = FALSE;
static NatEnv* gJEnv_mcd = NULL;
#endif

static NatEnv* gJEnv = NULL;
NATEXPORT void NATCALL Java_com_nds_core_CoreMain_setLauncherFinalizerObject( NatEnv *env , jclass thisClass, jobject jApp, jobject jAppFinal )
{
    i16 firstMethodIndx = 0;
    NAT_CLASSREF clsp =  NAT_GET_OBJCLASSREF(env, jAppFinal);
	if(clsp != NULLVAL)
	{
	    EPGE_ENTRY_DBG(("CoreMain_setLauncherFinalizerObject "));
	    callbackObj   = jAppFinal;
#ifndef FEATURE_STANDARD_JNI
	    firstMethodIndx = clsp->first_method_index;
#endif
	    callbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "run", "()V");
		gJEnv = env;
	}
	else
	{
		EPGE_DBG(("Java_com_nds_core_CoreMain_setLauncherFinalizerObject: Call back will fail as the Class pointer is NULL"));
	}
    EPGE_EXIT_DBG(("CoreMain_setLauncherFinalizerObject "));
}

void com_nds_core_coremain_startup( void )
{
    EPGE_ENTRY_DBG(("coremain_startup "));

    callbackMeth = NULLVAL;

    EPGE_EXIT_DBG(("coremain_startup "));

}

void com_nds_core_coremain_shutdown( void )
{
    EPGE_ENTRY_DBG(("coremain_shutdown "));

    if ( callbackMeth != NULLVAL )
    {
	CALL_VOID_METHOD_NPARAMS_NO_RETURNCHECK(gJEnv, callbackMeth, callbackObj, 1, 1 ,callbackObj);
    }

    EPGE_EXIT_DBG(("coremain_shutdown "));

}

NATEXPORT void NATCALL Java_com_nds_core_CoreMain_registerVersion(NatEnv *env , jclass thisClass, jstring major, jstring mid, jstring minor)
{
    /* JamesW note - this method not currently used by the native code, other than to
       print a debug message for QC purposes (this version must match the classes.zip
       from the iADK distribution). In the future, this method may be used to dynamically
       alter the behaviour of native mathods where an improvement is required yet the
       interface cannot be broken and backwards compatability must be maintained.
       (basically, a back door!) */

    EPGE_ENTRY_DBG(("CoreMain_registerVersion "));

    EPGE_DBG((VM_PUBLIC_NAME" : CoreMain starting up. FDR built against classes.zip :-\r\n"));

    CollapseJavaStringToANSI( env, major );
    EPGE_DBG((VM_PUBLIC_NAME" :     Major version = %s\r\n", tempStringBuffer));

    CollapseJavaStringToANSI( env, mid );
    EPGE_DBG((VM_PUBLIC_NAME" :     Mid version   = %s\r\n", tempStringBuffer));

    CollapseJavaStringToANSI( env, minor );
    EPGE_DBG((VM_PUBLIC_NAME" :     Minor version = %s\r\n\r\n", tempStringBuffer));

    EPGE_EXIT_DBG(("CoreMain_registerVersion "));

}


NATEXPORT jboolean NATCALL Java_com_nds_core_CoreMain_natIsJEPGinTransitToUnFreeze(NatEnv *env, jclass thisClass)
    {
#ifndef FEATURE_STANDARD_JNI
	MCHAI_STATE mchai_state                 = MCHAI_STATE_SHUTDOWN;
        BOOLEAN     is_jepg_transit_to_unfreeze = FALSE;

        EPGE_ENTRY_DBG(("CoreMain_natIsJEPGinTransitToUnFreeze "));

        mchai_state = MicroChai_GetCurrentState();

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
        if (mchai_state == MCHAI_STATE_EPG_UNFREEZE_MODE)
        {
            is_jepg_transit_to_unfreeze = TRUE;
        }
#endif

        EPGE_DBG(("CoreMain_natIsJEPGinTransitToUnFreeze -> mchai_state = %d, is_jepg_transit_to_unfreeze = %d ", mchai_state, is_jepg_transit_to_unfreeze));

        EPGE_EXIT_DBG(("CoreMain_natIsJEPGinTransitToUnFreeze "));

        return (jboolean)is_jepg_transit_to_unfreeze;
#else
	return 0;
#endif
    }

NATEXPORT jboolean NATCALL Java_com_nds_core_FinalizerObject_natIsJEPGinTransitToFreeze(NatEnv *env, jclass thisClass)
    {
#ifndef FEATURE_STANDARD_JNI
        MCHAI_STATE mchai_state                 = MCHAI_STATE_SHUTDOWN;
        BOOLEAN     is_jepg_transit_to_freeze   = FALSE;

        EPGE_ENTRY_DBG(("FinalizerObject_natIsJEPGinTransitToFreeze "));

        mchai_state = MicroChai_GetCurrentState();

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
        if ((mchai_state == MCHAI_STATE_EPG_UNFREEZE_MODE) || (mchai_state == MCHAI_STATE_EPG))
        {
            is_jepg_transit_to_freeze = TRUE;
        }
#endif

        EPGE_DBG(("FinalizerObject_natIsJEPGinTransitToFreeze -> mchai_state = %d, is_jepg_transit_to_freeze = %d ", mchai_state, is_jepg_transit_to_freeze));

        EPGE_EXIT_DBG(("FinalizerObject_natIsJEPGinTransitToFreeze "));

        return (jboolean)is_jepg_transit_to_freeze;
#else
	return 0;
#endif
    }


#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
NATEXPORT void NATCALL Java_com_nds_core_CoreMain_natSetApplicationHideListenerCallBack(NatEnv * env, jclass jThis, jobject callbackObject)
{
	int meth_index= 0;
	if(env && callbackObject)
	{
		NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULLVAL)
		{
			applicationHideListenerCallbackObj = callbackObject;
			gEnv = env;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			applicationHideListenerCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index,"ApplicationHideListenerCallback","()V");
			applicationHideListenerCallbackObj = NAT_SET_PERSIST_OBJECT(env, applicationHideListenerCallbackObj);
		}
	}
}


NATEXPORT void NATCALL Java_com_nds_core_CoreMain_natSetApplicationShowListenerCallBack(NatEnv * env, jclass jThis, jobject callbackObject)
{
	int meth_index= 0;
	if(env && callbackObject)
	{
		NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULLVAL)
		{
			applicationShowListenerCallbackObj = callbackObject;
			gEnv = env;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			applicationShowListenerCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index,"ApplicationShowListenerCallback","()V");
			applicationShowListenerCallbackObj = NAT_SET_PERSIST_OBJECT(env, applicationShowListenerCallbackObj);
		}
	}
}


NATEXPORT void NATCALL Java_com_nds_core_CoreMain_natSetApplicationPauseListenerCallBack(NatEnv * env, jclass jThis, jobject callbackObject)
{
	int meth_index= 0;
	if(env && callbackObject)
	{
		NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULLVAL)
		{
			applicationPauseListenerCallbackObj = callbackObject;
			gEnv = env;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			applicationPauseListenerCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index,"ApplicationPauseListenerCallback","()V");
			applicationPauseListenerCallbackObj = NAT_SET_PERSIST_OBJECT(env, applicationPauseListenerCallbackObj);
		}
	}
}


NATEXPORT void NATCALL Java_com_nds_core_CoreMain_natSetApplicationResumeListenerCallBack(NatEnv * env, jclass jThis, jobject callbackObject)
{
	int meth_index= 0;
	if(env && callbackObject)
	{
		NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULLVAL)
		{
			applicationResumeListenerCallbackObj = callbackObject;
			gEnv = env;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			applicationResumeListenerCallbackMeth = NAT_GET_METHOD(env, clsp,meth_index,"ApplicationResumeListenerCallback","()V");
			applicationResumeListenerCallbackObj = NAT_SET_PERSIST_OBJECT(env, applicationResumeListenerCallbackObj);
		}
	}
}

NATEXPORT void NATCALL Java_com_nds_core_CoreMain_natSetApplicationReplaceFailedListenerCallBack(NatEnv * env, jclass jThis, jobject callbackObject)
{
	int meth_index= 0;
	if(env && callbackObject)
	{
		NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULLVAL)
		{
			applicationReplaceFailedListenerCallbackObj = callbackObject;
			gEnv = env;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			applicationReplaceFailedListenerCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index,"ApplicationReplaceFailedListenerCallback","()V");
			applicationReplaceFailedListenerCallbackObj = NAT_SET_PERSIST_OBJECT(env, applicationReplaceFailedListenerCallbackObj);
		}
	}
}
#endif

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
NATEXPORT void NATCALL Java_com_nds_core_CoreMain_natResetSpecialKeyHandler(NatEnv * env, jclass jThis)
{
	EPGE_ENTRY_DBG(("Java_com_nds_core_CoreMain_natResetApplicationKeyHandler "));
#ifndef WIN32
	ENGAPISystemResetSpecialKeyHandler();
#endif /*WIN32*/
	EPGE_EXIT_DBG(("Java_com_nds_core_CoreMain_natResetApplicationKeyHandler "));

}

void NotifyJava_ApplicationPause(void)
{
	if (applicationPauseListenerCallbackMeth != NULLVAL)
	{
		EPGE_DBG(("NotifyJava_ApplicationPause Entered \n"));
		CALL_VOID_METHOD_0PARAM(gEnv,applicationPauseListenerCallbackMeth, applicationPauseListenerCallbackObj);
	}
}

void NotifyJava_ApplicationResume(void)
{
	if (applicationResumeListenerCallbackMeth != NULLVAL)
	{
		EPGE_DBG(("NotifyJava_ApplicationResume Entered \n"));
		CALL_VOID_METHOD_0PARAM(gEnv,applicationResumeListenerCallbackMeth, applicationResumeListenerCallbackObj);
	}
}



void NotifyJava_ApplicationHide(void)
{
	if (applicationHideListenerCallbackMeth != NULLVAL)
	{
		EPGE_DBG(("NotifyJava_ApplicationHide Entered \n"));
		CALL_VOID_METHOD_0PARAM(gEnv, applicationHideListenerCallbackMeth, applicationHideListenerCallbackObj);
	}
}

void NotifyJava_ApplicationShow(void)
{
	if (applicationShowListenerCallbackMeth != NULLVAL)
	{
		EPGE_DBG(("NotifyJava_ApplicationShow Entered \n"));
		CALL_VOID_METHOD_0PARAM(gEnv, applicationShowListenerCallbackMeth, applicationShowListenerCallbackObj);
	}
}

void NotifyJava_ReplaceApplicationFailed(void)
{
	if (applicationReplaceFailedListenerCallbackMeth != NULLVAL)
	{
		EPGE_DBG(("NotifyJava_ReplaceApplicationFailed Entered \n"));
		CALL_VOID_METHOD_0PARAM(gEnv,applicationReplaceFailedListenerCallbackMeth, applicationReplaceFailedListenerCallbackObj);
	}
}
#endif/* FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION */

#ifdef FEATURE_MCHAI_DEBUGGER

NATEXPORT jboolean NATCALL Java_com_nds_core_CoreMain_isDebugMode(NatEnv * env , jclass jThis)
{
	return (jboolean)f_mode;
}
NATEXPORT void NATCALL Java_com_nds_core_CoreMain_natSetAppicationStartListenerCallBack(NatEnv * env, jclass jThis, jobject callbackObject)
{
	i16 firstMethodIndx = 0;

	if(env && callbackObject)
	{
		NAT_CLASSREF clsp =  NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULLVAL)
		{
			appicationStartListenerCallbackObj = callbackObject;
#ifndef FEATURE_STANDARD_JNI
			firstMethodIndx = clsp->first_method_index;
#endif
			appicationStartListenerCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "AppicationStartListenerCallback", "()V");
			appicationStartListenerCallbackObj = NAT_SET_PERSIST_OBJECT((Globals *)env, appicationStartListenerCallbackObj) ;
			gJEnv_mcd = env;

			EPGE_RAW_DBG(("**********************************************************************\n"));
			EPGE_RAW_DBG(("**************APP loading deferred. Connect from Eclipse ********************\n"));
			EPGE_RAW_DBG(("**********************************************************************\n"));
		}
		else
		{
			EPGE_DBG(("Java_com_nds_core_CoreMain_natSetAppicationStartListenerCallBack:Call back will fail as the Class pointer is NULL"));
		}
	}
}
#else
NATEXPORT jboolean NATCALL Java_com_nds_core_CoreMain_isDebugMode(NatEnv * env , jclass jThis)
{
	return (jboolean)0;
}
NATEXPORT void NATCALL Java_com_nds_core_CoreMain_natSetAppicationStartListenerCallBack(NatEnv * env, jclass jThis, jobject callbackObject)
{
	return;
}
#endif
#ifdef FEATURE_MCHAI_DEBUGGER
static TIMEUTIL_TIMER timer1;

void CoreMainStartTimer(int seconds);
void CoreMain_EnableDebugging(BOOLEAN mode);
void checkForAppLaunchPending(void);
void ApplicationStartTimerProc (TIMEUTIL_TIMER *timer);
void SetAppLaunchPendingFlag(BOOLEAN mode);

static void NotifyJava_AppicationStart(void)
{

	static BOOLEAN callback = FALSE;
	if (appicationStartListenerCallbackMeth != NULLVAL && callback == FALSE)
	{
		callback = TRUE;
		EPGE_DBG(("NotifyJava_AppicationStart Entered \n"));
		EPGE_RAW_DBG(("**********************************************\n"));
		EPGE_RAW_DBG(("**************LOADING APP********************\n"));
		EPGE_RAW_DBG(("**********************************************\n"));
		CALL_VOID_METHOD_0PARAM(gJEnv_mcd, appicationStartListenerCallbackMeth, appicationStartListenerCallbackObj);
	}
}
void ApplicationStartTimerProc (TIMEUTIL_TIMER *timer)
{
   	NotifyJava_AppicationStart();
	TIMEUTIL_ClearTimer(&timer1);
}
void CoreMainStartTimer(int seconds)
{
    EPGE_DBG(("StartTimer called for %d seconds ",seconds));
    if (seconds >= 0)
    {
        timer1.delay = (ULONG) seconds;
        timer1.timer_proc = ApplicationStartTimerProc;
        TIMEUTIL_SetTimer(&timer1);
    }
}
void CoreMain_EnableDebugging(BOOLEAN mode)
{
	if(mode)
	{
		if(AppStartPending)
		{
			AppStartPending = FALSE;
			f_mode = TRUE;
		}
	}
	else
	{
		f_mode = FALSE;
	}
}


/* IMP: this API is invoked by other components (MHDK) also in 
    order to halt an app (itv app / epg) launch for the purpose of debugging */
void SetAppLaunchPendingFlag(BOOLEAN mode)
{
	EPGE_DBG(("SetAppLaunchPendingFlag - %d", mode));
	AppStartPending = mode;
}


/* If cmd line arg '-javadebug' is specified while loading the image,
   this method pends the epg loading until a remote connection is made from eclipse.
   If no cmd arg specified, do load EPG normally */
void checkForAppLaunchPending(void)
{
	ULONG argcount = 0;
	ULONG count = 0;
	UBYTE** cmd_line_arg = NULL;
	APIGetCommandLineArguments(&argcount, &cmd_line_arg);

	EPGE_DBG(("checkForAppLaunchPending: count = %d", argcount));

	if(argcount >1)
	{
		for (count = 1; count < argcount; count++)
		{
			EPGE_DBG(("checkForAppLaunchPending: cmd_line_arg[%d] = %s\n", count, cmd_line_arg[count]));

			if(0 == strcmp(cmd_line_arg[count], "-javadebug"))
			{
				SetAppLaunchPendingFlag(TRUE);
				break;
			}
		}
	}
	else
	{
		EPGE_DBG(("checkForAppLaunchPending: no cmd line arg"));
	}
}
#endif
