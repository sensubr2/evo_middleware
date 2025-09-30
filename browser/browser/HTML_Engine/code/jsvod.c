/*****************************************************************************
*  Copyright (c) 2002-2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IEngine (Browser)
*  Task/Module Name    :  JavaScript VOD Support
*  File Name           :  JSVod.c
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   kavithap  $$Date:   Dec 26 2005 14:35:58  $
*
******************************************************************************/

#include <string.h>
#include <stdarg.h>

#include "brow_cfg.h"

#ifdef JSVOD_SUPPORTED

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"

#include "apiofs.h"
#include "apigui.h"		/* #include'd for brow_lib.h */
#include "api_ieng.h"

#include "jsapi.h"

#include "frame.h"
#include "contobj.h"
#include "browser.h"

#include "javascr.h"

#include "jsobj.h"
#include "jsfun.h"

#include "brow_lib.h"

#include "apievent.h"
#include "device.h"
#include "apisienq.h"
#include "apisvm.h"
#include "api_ca.h"
#include "appmgr.h"
#include "n3t309.h"
#include "itv_ivg.h"
#include "api_vod.h"
#include "apividod.h"
#include "jsvod.h"

/* ***************************************************************************

  DEFINES

*************************************************************************** */
#define MAX_NODE_ID_LEN (20)

#if defined(_ICC) && defined(DEBUG) && defined(REPORT_WARNINGS)
#define JSVOD_ERRORS
#endif

#if defined(REPORT_WARNINGS) && defined(WIN32)
#define	JSVOD_ERRORS
#endif
#ifdef JSVOD_ERRORS
#define MAX_ERR_TEXT    (256)

#endif


/* ***************************************************************************

  Enums

*************************************************************************** */

typedef enum
{
	VOD_PROP_ONSESSIONCREATE,
	VOD_PROP_ONSESSIONEND,
	VOD_PROP_ONVODSESSIONERROR,
	VOD_PROP_ONINTERNALERROR,
	VOD_PROP_ONVODSTREAMERROR,
	VOD_PROP_ONVODSPEEDCHANGE,
	VOD_PROP_ONVODPOSITIONCHANGE,
	VOD_PROP_ONVODMODECHANGE,
	VOD_PROP_STREAM,
	VOD_PROP_MODE,
	VOD_PROP_POSITION,
	VOD_PROP_SPEEDNUMERATOR,
	VOD_PROP_SPEEDDENOMINATOR
} PropId;

/* ***************************************************************************

  Data

*************************************************************************** */

#ifdef JSVOD_ERRORS
static UBYTE f_errorBuffer[ MAX_ERR_TEXT ];
extern void Browser_ReportWarning(char *fmt, ...);
#endif

/**
 * The one - the only - VOD Object, created on first request from JS.
 */
static JSObject *f_vod_obj = NULL;

/**
 * The VOD.stream Object, created at the same time has the VOD object
 * but never given over to JS. The only way to get this object is through
 * the VOD objects "stream" property.
 */
static JSObject *f_vod_stream_obj = NULL;

/**
 * Registered JS event handler function references.
 */
static jsval f_handler_onSessionCreate = (jsval)0;
static jsval f_handler_onSessionEnd = (jsval)0;
static jsval f_handler_onVodSessionError = (jsval)0;
static jsval f_handler_onInternalError = (jsval)0;
static jsval f_handler_onVodStreamError = (jsval)0;
static jsval f_handler_onVodSpeedChange = (jsval)0;
static jsval f_handler_onVodPositionChange = (jsval)0;
static jsval f_handler_onVodModeChange = (jsval)0;

/**
 * Flag set on successful session create, and cleared on session close.
 * Indicates that f_serviceRef has valid tuning parameters for an
 * active VOD session (and hence the tune() method can work).
 */
static BOOLEAN f_serviceRefValid = FALSE;

/**
 * Current session service.
 */
static SERVICE_REF f_serviceRef;

/* ***************************************************************************

  Local Prototypes

  This breaks coding standard (draftC) 2.3.1 Layout of source files, but the
  data structures for Javascript classes required these prototypes, so I've
  moved them up to here. (SJC)

*************************************************************************** */

static JSBool JSvodGetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSvodSetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSvodStartSession(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSvodStopSession(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSvodTune(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSvodStreamPause(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSvodStreamResume(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSvodStreamPlay(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSvodStreamJump(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSFunctionSpec jsVodStaticMethods[] = {
	{"startSession",			JSvodStartSession,			1, 0, 0},
	{"stopSession",				JSvodStopSession,			0, 0, 0},
	{"tune",					JSvodTune,					0, 0, 0},
    {0}
};

static JSPropertySpec jsVodStaticProperties[] = {
	{"onSessionCreate",		VOD_PROP_ONSESSIONCREATE,	JSPROP_ENUMERATE,					JSvodGetProperty, JSvodSetProperty },
	{"onSessionEnd",		VOD_PROP_ONSESSIONEND,		JSPROP_ENUMERATE,					JSvodGetProperty, JSvodSetProperty },
	{"onVodSessionError",	VOD_PROP_ONVODSESSIONERROR,	JSPROP_ENUMERATE,					JSvodGetProperty, JSvodSetProperty },
	{"onInternalError",		VOD_PROP_ONINTERNALERROR,	JSPROP_ENUMERATE,					JSvodGetProperty, JSvodSetProperty },
    {"stream",				VOD_PROP_STREAM,			JSPROP_ENUMERATE | JSPROP_READONLY, JSvodGetProperty, NULL },
    {0}
};

static JSClass vod_class = {
    "VOD",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

static JSFunctionSpec jsVodStreamStaticMethods[] = {
	{"pause",				JSvodStreamPause,			1, 0, 0},
	{"resume",				JSvodStreamResume,			3, 0, 0},
	{"play",				JSvodStreamPlay,			4, 0, 0},
	{"jump",				JSvodStreamJump,			4, 0, 0},
    {0}
};

static JSPropertySpec jsVodStreamStaticProperties[] = {
	{"onVodStreamError",	VOD_PROP_ONVODSTREAMERROR,		JSPROP_ENUMERATE,					JSvodGetProperty, JSvodSetProperty },
	{"onVodSpeedChange",	VOD_PROP_ONVODSPEEDCHANGE,		JSPROP_ENUMERATE,					JSvodGetProperty, JSvodSetProperty },
	{"onVodPositionChange",	VOD_PROP_ONVODPOSITIONCHANGE, 	JSPROP_ENUMERATE,					JSvodGetProperty, JSvodSetProperty },
	{"onVodModeChange",		VOD_PROP_ONVODMODECHANGE,		JSPROP_ENUMERATE,					JSvodGetProperty, JSvodSetProperty },
    {"mode",				VOD_PROP_MODE,					JSPROP_ENUMERATE|JSPROP_READONLY,	JSvodGetProperty, NULL },
    {"position",			VOD_PROP_POSITION,				JSPROP_ENUMERATE|JSPROP_READONLY,	JSvodGetProperty, NULL },
    {"speedNumerator",		VOD_PROP_SPEEDNUMERATOR,		JSPROP_ENUMERATE|JSPROP_READONLY,	JSvodGetProperty, NULL },
    {"speedDenominator",	VOD_PROP_SPEEDDENOMINATOR,		JSPROP_ENUMERATE|JSPROP_READONLY,	JSvodGetProperty, NULL },
    {0}
};

static JSClass vodstream_class = {
    "VOD_STREAM",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/****************************************************************************
 *
 *  Function Name : WriteLn
 *  Description   : Called by the if JS_ERRORS is defined to output various
 *                  warning, errors and debug messages.
 *
 *  Arguments     : fmt					String format.
 *                  ...					Variable args for printf style output.
 *  Modifies      : Nothing.
 *
 *  Returns       : Nothing.
 *
 ******************************************************************************/
#ifdef JSVOD_ERRORS
static void WriteLn(char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vsprintf((char *)f_errorBuffer, (const char*)fmt, args);
	va_end(args);

    Browser_ReportWarning((char *)f_errorBuffer);
}
#endif

/****************************************************************************
 *
 *  Function Name : JSvodSetProperty
 *  Description   : Called by JavaScript to set a writeable property in either
 *                  the VOD object or VOD.stream.
 *
 *  Arguments     : cx				JavaScript Context.
 *                  obj             JavaScript Object Reference.
 *                  id              Property Id to set.
 *                  vp				Pointer to value to set.
 *  Modifies      :
 *
 *  Returns       : JS_TRUE or JS_FALSE depending on success.
 *
 ******************************************************************************/
static JSBool JSvodSetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool rc = JS_FALSE;

	if (JSVAL_IS_FUNCTION(cx,*vp))
	{
		if (JSVAL_IS_INT(id))
		{
			jsint slot = JSVAL_TO_INT(id);
			switch (slot)
			{
			case VOD_PROP_ONSESSIONCREATE:
				f_handler_onSessionCreate = *vp;
				rc = JS_TRUE;
				break;
			case VOD_PROP_ONSESSIONEND:
				f_handler_onSessionEnd = *vp;
				rc = JS_TRUE;
				break;
			case VOD_PROP_ONVODSESSIONERROR:
				f_handler_onVodSessionError = *vp;
				rc = JS_TRUE;
				break;
			case VOD_PROP_ONINTERNALERROR:
				f_handler_onInternalError = *vp;
				rc = JS_TRUE;
				break;
			case VOD_PROP_ONVODSTREAMERROR:
				f_handler_onVodStreamError = *vp;
				rc = JS_TRUE;
				break;
			case VOD_PROP_ONVODSPEEDCHANGE:
				f_handler_onVodSpeedChange = *vp;
				rc = JS_TRUE;
				break;
			case VOD_PROP_ONVODPOSITIONCHANGE:
				f_handler_onVodPositionChange = *vp;
				rc = JS_TRUE;
				break;
			case VOD_PROP_ONVODMODECHANGE:
				f_handler_onVodModeChange = *vp;
				rc = JS_TRUE;
				break;
			default:
				rc = JS_FALSE;
				break;
			}
		}
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : JSvodGetProperty
 *  Description   : Called by JavaScript to get a readable property in either
 *                  the VOD object or VOD.stream.
 *
 *  Arguments     : cx				JavaScript Context.
 *                  obj             JavaScript Object Reference.
 *                  id              Property Id to set.
 *                  vp				Pointer to value retrieval.
 *  Modifies      : Contents of vp.
 *
 *  Returns       : JS_TRUE or JS_FALSE depending on success.
 *
 ******************************************************************************/
static JSBool JSvodGetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool rc = JS_FALSE;
	BOOLEAN	stream_valid = FALSE;
	UBYTE stream_mode = LSC_MODE_OPEN;
	ULONG stream_position = 0;
	SHORT stream_numerator = 0;
	USHORT stream_denominator = 0;

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot)
		{
		case VOD_PROP_ONSESSIONCREATE:
			*vp = f_handler_onSessionCreate;
			rc = JS_TRUE;
			break;
		case VOD_PROP_ONSESSIONEND:
			*vp = f_handler_onSessionEnd;
			rc = JS_TRUE;
			break;
		case VOD_PROP_ONVODSESSIONERROR:
			*vp = f_handler_onVodSessionError;
			rc = JS_TRUE;
			break;
		case VOD_PROP_ONINTERNALERROR:
			*vp = f_handler_onInternalError;
			rc = JS_TRUE;
			break;
		case VOD_PROP_ONVODSTREAMERROR:
			*vp = f_handler_onVodStreamError;
			rc = JS_TRUE;
			break;
		case VOD_PROP_ONVODSPEEDCHANGE:
			*vp = f_handler_onVodSpeedChange;
			rc = JS_TRUE;
			break;
		case VOD_PROP_ONVODPOSITIONCHANGE:
			*vp = f_handler_onVodPositionChange;
			rc = JS_TRUE;
			break;
		case VOD_PROP_ONVODMODECHANGE:
			*vp = f_handler_onVodModeChange;
			rc = JS_TRUE;
			break;
		case VOD_PROP_STREAM:
			/* return value for APIVOD_GetStreamState() since in all cases, even call failure,
			   the stream_valid parameter will be setup correctly */
			APIVOD_GetStreamState(&stream_valid, &stream_mode, &stream_position, &stream_numerator, &stream_denominator);
			if (stream_valid == TRUE)
			{
				*vp = OBJECT_TO_JSVAL(f_vod_stream_obj);
			} else {
#ifdef JSVOD_ERRORS
				WriteLn("VOD.stream - attempt to access property when there is no stream - return null.\n");
#endif
				*vp = OBJECT_TO_JSVAL(0);
			}
			rc = JS_TRUE;
			break;
		case VOD_PROP_MODE:
			/* return value for APIVOD_GetStreamState() since in all cases, even call failure,
			   the stream_valid parameter will be setup correctly */
			APIVOD_GetStreamState(&stream_valid, &stream_mode, &stream_position, &stream_numerator, &stream_denominator);
			if (stream_valid == TRUE)
			{
				*vp = INT_TO_JSVAL(stream_mode);
			} else {
				*vp = INT_TO_JSVAL(0);
			}
			rc = JS_TRUE;
			break;
		case VOD_PROP_POSITION:
			/* return value for APIVOD_GetStreamState() since in all cases, even call failure,
			   the stream_valid parameter will be setup correctly */
			APIVOD_GetStreamState(&stream_valid, &stream_mode, &stream_position, &stream_numerator, &stream_denominator);
			if (stream_valid == TRUE)
			{
				*vp = INT_TO_JSVAL(stream_position);
			} else {
				*vp = INT_TO_JSVAL(0);
			}
			rc = JS_TRUE;
			break;
		case VOD_PROP_SPEEDNUMERATOR:
			/* return value for APIVOD_GetStreamState() since in all cases, even call failure,
			   the stream_valid parameter will be setup correctly */
			APIVOD_GetStreamState(&stream_valid, &stream_mode, &stream_position, &stream_numerator, &stream_denominator);
			if (stream_valid == TRUE)
			{
				*vp = INT_TO_JSVAL(stream_numerator);
			} else {
				*vp = INT_TO_JSVAL(0);
			}
			rc = JS_TRUE;
			break;
		case VOD_PROP_SPEEDDENOMINATOR:
			/* return value for APIVOD_GetStreamState() since in all cases, even call failure,
			   the stream_valid parameter will be setup correctly */
			APIVOD_GetStreamState(&stream_valid, &stream_mode, &stream_position, &stream_numerator, &stream_denominator);
			if (stream_valid == TRUE)
			{
				*vp = INT_TO_JSVAL(stream_denominator);
			} else {
				*vp = INT_TO_JSVAL(0);
			}
			rc = JS_TRUE;
			break;
		default:
			rc = JS_FALSE;
			break;
		}
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : JSvodStartSession
 *  Description   : Implements the startSession method of the VOD object.
 *
 *
 *  Arguments     : cx				JavaScript Context.
 *                  obj             JavaScript Object Reference.
 *                  argc			Number of arguments passed to method.
 *                  argv			Array of JavaScript arguments.
 *					rval			Pointer to return result store.
 *  Modifies      : Contents of rval.
 *
 *  Returns       : JS_TRUE or JS_FALSE depending parameter validation.
 *
 ******************************************************************************/
static JSBool JSvodStartSession(JSContext *cx, JSObject *obj, uintN argc,
								 jsval *argv, jsval *rval)
{
	UBYTE* param1 = NULL;
	UBYTE* param2 = NULL;
	JSBool rc = JS_FALSE;

	if (argc == 2)
	{
		if (JSVAL_IS_STRING(argv[0]))
		{
			if (JSVAL_IS_STRING(argv[1]))
			{
				STATUS status = ERROR;
				JSString* str1 = JS_ValueToString(cx, argv[0]);
				JSString* str2 = JS_ValueToString(cx, argv[1]);

				param1 = (UBYTE*)JS_GetStringBytes(str1);
				param2 = (UBYTE*)JS_GetStringBytes(str2);

				status = APIVOD_SetTuningParameters(param2);

				if (status == OK )
				{
					status = APIVOD_StartSession(param1);
				}

				*rval = ((status == OK) ? JS_TRUE : JS_FALSE);

				rc = JS_TRUE;
			}
#ifdef JSVOD_ERRORS
			else {
				WriteLn("Failed to call VOD.startSession() - Parameter 1 must be a string.\n");
			}
#endif
		}
#ifdef JSVOD_ERRORS
		else {
			WriteLn("Failed to call VOD.startSession() - Parameter 2 must be a string.\n");
		}
#endif
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("Failed to call VOD.startSession() - Must be called with 2 parameters.\n");
	}
#endif

	return rc;
}

/****************************************************************************
 *
 *  Function Name : JSvodStopSession
 *  Description   : Implements the stopSession method of the VOD object.
 *
 *
 *  Arguments     : cx				JavaScript Context.
 *                  obj             JavaScript Object Reference.
 *                  argc			Number of arguments passed to method.
 *                  argv			Array of JavaScript arguments.
 *					rval			Pointer to return result store.
 *  Modifies      : Contents of rval.
 *
 *  Returns       : JS_TRUE or JS_FALSE depending parameter validation.
 *
 ******************************************************************************/
static JSBool JSvodStopSession(JSContext *cx, JSObject *obj, uintN argc,
								jsval *argv, jsval *rval)
{
	JSBool rc = JS_FALSE;

	if (argc == 1)
	{
		/* Not checking return result here, if we couldn't stop the session
		   there's not much we can do except wait for the DVA module to
		   timeout of it's own accord. */
		STATUS status = APIVOD_EndSession( (UBYTE)JSVAL_TO_INT(argv[0]));
		*rval = ((status == OK) ? JS_TRUE : JS_FALSE);
		rc = JS_TRUE;
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("Failed to call VOD.stopSession() - Must be called with 0 parameters.\n");
	}
#endif
	return rc;
}

/****************************************************************************
 *
 *  Function Name : JSvodTune
 *  Description   : Implements the tune method of the VOD object.
 *
 *
 *  Arguments     : cx				JavaScript Context.
 *                  obj             JavaScript Object Reference.
 *                  argc			Number of arguments passed to method.
 *                  argv			Array of JavaScript arguments.
 *					rval			Pointer to return result store.
 *  Modifies      : Contents of rval.
 *
 *  Returns       : JS_TRUE or JS_FALSE depending parameter validation.
 *
 ******************************************************************************/
static JSBool JSvodTune(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,
						 jsval *rval)
{
	JSBool rc = JS_FALSE;
    TAG xConnection;

	if ( argc == 0)
	{
		if (f_serviceRefValid == TRUE)
		{
            APPMGRGetCurrentXConnection (&xConnection);
            if (APPMGRServiceSelectService(&f_serviceRef, xConnection) == OK)
			{
				*rval = JS_TRUE;
				rc = JS_TRUE;
			}
#ifdef JSVOD_ERRORS
			else {
				WriteLn("Failed to call VOD.tune() - Attempt to tune failed\n");
			}
#endif
		}
#ifdef JSVOD_ERRORS
		else {
			WriteLn("Failed to call VOD.tune() - No service reference has been set by a succesful session start.\n");
		}
#endif
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("Failed to call VOD.tune() - Must be called with no parameters\n");
	}
#endif
	return rc;
}

/****************************************************************************
 *
 *  Function Name : JSvodStreamPause
 *  Description   : Implements the pause method of the VOD.stream object.
 *
 *
 *  Arguments     : cx				JavaScript Context.
 *                  obj             JavaScript Object Reference.
 *                  argc			Number of arguments passed to method.
 *                  argv			Array of JavaScript arguments.
 *					rval			Pointer to return result store.
 *  Modifies      : Contents of rval.
 *
 *  Returns       : JS_TRUE or JS_FALSE depending parameter validation.
 *
 ******************************************************************************/
static JSBool JSvodStreamPause(JSContext *cx, JSObject *obj, uintN argc,
								jsval *argv, jsval *rval)
{
	ULONG param1 = 0;
	JSBool rc = JS_FALSE;

	if (argc == 1)
	{
		rc = JS_ValueToECMAInt32(cx, argv[0], (int32 *)&param1);
		if (rc == JS_TRUE)
		{
			STATUS status = APIVOD_StreamPause(param1);
			*rval = ((status == OK) ? JS_TRUE : JS_FALSE);
		}
#ifdef JSVOD_ERRORS
		else {
			WriteLn("Failed to call VOD.pause() - Parameter 1 must represent a number.\n");
		}
#endif
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("Failed to call VOD.pause() - Must be called with 1 parameter.\n");
	}
#endif

	return rc;
}

/****************************************************************************
 *
 *  Function Name : JSvodStreamResume
 *  Description   : Implements the resume method of the VOD.stream object.
 *
 *
 *  Arguments     : cx				JavaScript Context.
 *                  obj             JavaScript Object Reference.
 *                  argc			Number of arguments passed to method.
 *                  argv			Array of JavaScript arguments.
 *					rval			Pointer to return result store.
 *  Modifies      : Contents of rval.
 *
 *  Returns       : JS_TRUE or JS_FALSE depending parameter validation.
 *
 ******************************************************************************/
static JSBool JSvodStreamResume(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,
		  					    jsval *rval)
{
	int32 param1 = 0;
	int32 param2 = 0;
	int32 param3 = 0;
	JSBool rc = JS_FALSE;

	if (argc == 3)
	{
		rc = JS_ValueToECMAInt32(cx, argv[0], (int32 *)&param1);
		if (rc == JS_TRUE)
		{
			rc = JS_ValueToECMAInt32(cx, argv[1], (int32 *)&param2);
			if (rc == JS_TRUE)
			{
				rc = JS_ValueToECMAInt32(cx, argv[2], (int32 *)&param3);
				if (rc == JS_TRUE)
				{
					STATUS status = APIVOD_StreamResume((ULONG)param1, (SHORT)param2, (USHORT)param3);
					*rval = ((status == OK) ? JS_TRUE : JS_FALSE);
				}
#ifdef JSVOD_ERRORS
				else {
					WriteLn("Failed to call VOD.resume() - Parameter 3 must represent a number.\n");
				}
#endif
			}
#ifdef JSVOD_ERRORS
			else {
				WriteLn("Failed to call VOD.resume() - Parameter 2 must represent a number.\n");
			}
#endif
		}
#ifdef JSVOD_ERRORS
		else {
			WriteLn("Failed to call VOD.resume() - Parameter 1 must represent a number.\n");
		}
#endif
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("Failed to call VOD.resume() - Must be called with 3 parameters.\n");
	}
#endif
	return rc;
}

/****************************************************************************
 *
 *  Function Name : JSvodStreamPlay
 *  Description   : Implements the play method of the VOD.stream object.
 *
 *
 *  Arguments     : cx				JavaScript Context.
 *                  obj             JavaScript Object Reference.
 *                  argc			Number of arguments passed to method.
 *                  argv			Array of JavaScript arguments.
 *					rval			Pointer to return result store.
 *  Modifies      : Contents of rval.
 *
 *  Returns       : JS_TRUE or JS_FALSE depending parameter validation.
 *
 ******************************************************************************/
JSBool JSvodStreamPlay(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	int32 param1 = 0;
	int32 param2 = 0;
	int32 param3 = 0;
	int32 param4 = 0;
	JSBool rc =	JS_FALSE;

	if (argc == 4)
	{
		rc = JS_ValueToECMAInt32(cx, argv[0], (int32 *)&param1);
		if (rc == JS_TRUE)
		{
			rc = JS_ValueToECMAInt32(cx, argv[1], (int32 *)&param2);
			if (rc == JS_TRUE)
			{
				rc = JS_ValueToECMAInt32(cx, argv[2], (int32 *)&param3);
				if (rc == JS_TRUE)
				{
					rc = JS_ValueToECMAInt32(cx, argv[3], (int32 *)&param4);
					if (rc == JS_TRUE)
					{
						STATUS status = APIVOD_StreamPlay((ULONG)param1, (ULONG)param2, (SHORT)param3, (USHORT)param4);
						*rval = ((status == OK) ? JS_TRUE : JS_FALSE);
					}
#ifdef JSVOD_ERRORS
					else {
						WriteLn("Failed to call VOD.play() - Parameter 4 must represent a number.");
					}
#endif
				}
#ifdef JSVOD_ERRORS
				else {
					WriteLn("Failed to call VOD.play() - Parameter 3 must represent a number.");
				}
#endif
			}
#ifdef JSVOD_ERRORS
			else {
				WriteLn("Failed to call VOD.play() - Parameter 2 must represent a number.");
			}
#endif
		}
#ifdef JSVOD_ERRORS
		else {
			WriteLn("Failed to call VOD.play() - Parameter 1 must represent a number.");
		}
#endif
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("Failed to call VOD.play() - must be called with 4 arguments.\n");
	}
#endif
	return rc;
}

/****************************************************************************
 *
 *  Function Name : JSvodStreamJump
 *  Description   : Implements the jump method of the VOD.stream object.
 *
 *
 *  Arguments     : cx				JavaScript Context.
 *                  obj             JavaScript Object Reference.
 *                  argc			Number of arguments passed to method.
 *                  argv			Array of JavaScript arguments.
 *					rval			Pointer to return result store.
 *  Modifies      : Contents of rval.
 *
 *  Returns       : JS_TRUE or JS_FALSE depending parameter validation.
 *
 ******************************************************************************/
static
JSBool JSvodStreamJump(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,
						jsval *rval)
{
	int32 param1 = 0;
	int32 param2 = 0;
	int32 param3 = 0;
	int32 param4 = 0;
	JSBool rc = JS_FALSE;

	if (argc == 4)
	{
		rc = JS_ValueToECMAInt32(cx, argv[0], (int32 *)&param1);
		if (rc == JS_TRUE)
		{
			rc = JS_ValueToECMAInt32(cx, argv[1], (int32 *)&param2);
			if (rc == JS_TRUE)
			{
				rc = JS_ValueToECMAInt32(cx, argv[2], (int32 *)&param3);
				if (rc == JS_TRUE)
				{
					rc = JS_ValueToECMAInt32(cx, argv[3], (int32 *)&param4);
					if (rc == JS_TRUE)
					{
						STATUS status = APIVOD_StreamJump((ULONG)param1, (ULONG)param2, (SHORT)param3, (USHORT)param4);
						*rval = ((status == OK) ? JS_TRUE : JS_FALSE);
					}
#ifdef JSVOD_ERRORS
					else {
						WriteLn("Failed to call VOD.jump() - Parameter 4 must represent a number.");
					}
#endif
				}
#ifdef JSVOD_ERRORS
				else {
					WriteLn("Failed to call VOD.jump() - Parameter 3 must represent a number.");
				}
#endif
			}
#ifdef JSVOD_ERRORS
			else {
				WriteLn("Failed to call VOD.jump() - Parameter 2 must represent a number.");
			}
#endif
		}
#ifdef JSVOD_ERRORS
		else {
			WriteLn("Failed to call VOD.jump() - Parameter 1 must represent a number.");
		}
#endif
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("Failed to call VOD.jump() - must be called with 4 arguments.\n");
	}
#endif
	return rc;
}

/****************************************************************************
 *
 *  Function Name : HandleOnSessionStart
 *  Description   : Handle an incoming EV_VOD_ON_SESSION_START event.
 *
 *
 *  Arguments     : pl				Event Payload.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS HandleOnSessionStart(PL_VOD_ONSESSIONSTART *pl)
{
	jsval handler = f_handler_onSessionCreate;
	jsval rval = 0;

	f_serviceRefValid = TRUE;
	f_serviceRef.original_network_id = pl->original_network_id;
	f_serviceRef.transport_stream_id = pl->transport_stream_id;
	f_serviceRef.service_id			 = pl->service_id;

	if (handler != 0)
	{
		CallJSFunctionValue(NULL, g_JavascriptContext, f_vod_obj, handler, 0, NULL, &rval);
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("onSessionStart() event for VOD occured, there is no handler\n");
	}
#endif
	return OK;
}

/****************************************************************************
 *
 *  Function Name : HandleOnSessionEnd
 *  Description   : Handle an incoming EV_VOD_ON_SESSION_END event.
 *
 *
 *  Arguments     : pl				Event Payload.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS HandleOnSessionEnd(void)
{
	jsval handler = f_handler_onSessionEnd;
	jsval rval = 0;

	f_serviceRefValid = FALSE;

	if (handler != 0)
	{
		CallJSFunctionValue(NULL, g_JavascriptContext, f_vod_obj, handler, 0, NULL, &rval);
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("onSessionEnd() event for VOD occured, there is no handler\n");
	}
#endif
	return OK;
}

/****************************************************************************
 *
 *  Function Name : HandleOnInternalError
 *  Description   : Handle an incoming EV_VOD_ON_INTERNAL_ERROR event.
 *
 *
 *  Arguments     : pl				Event Payload.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS HandleOnInternalError(PL_VOD_ON_INTERNAL_ERROR *pl)
{
	jsval handler = f_handler_onInternalError;
	jsval rval = 0;
	jsval argv[2] = { 0,0 };
	if (handler != 0)
	{
		argv[0] = INT_TO_JSVAL(pl->code);
		argv[1]	= STRING_TO_JSVAL(JS_NewStringCopyZ( g_JavascriptContext, (char*)(pl->string)));
		CallJSFunctionValue(NULL, g_JavascriptContext, f_vod_obj, handler, 2, argv, &rval);
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("onInternalError() event for VOD occured, there is no handler\n");
	}
#endif
	return OK;
}

/****************************************************************************
 *
 *  Function Name : HandleOnSessionError
 *  Description   : Handle an incoming EV_VOD_ON_SESSION_ERROR event.
 *
 *
 *  Arguments     : pl				Event Payload.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS HandleOnSessionError(PL_VOD_ON_SESSION_ERROR *pl)
{
	jsval handler = f_handler_onVodSessionError;
	jsval rval = 0;
	jsval argv[2] = {0,0};
	if (handler != 0)
	{
		argv[0] = INT_TO_JSVAL(pl->code);
		argv[1]	= STRING_TO_JSVAL(JS_NewStringCopyZ( g_JavascriptContext, (char*)(pl->string)));
		CallJSFunctionValue(NULL, g_JavascriptContext, f_vod_obj, handler, 2, argv, &rval);
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("onVodSessionError() event for VOD occured, there is no handler\n");
	}
#endif
	return OK;
}

/****************************************************************************
 *
 *  Function Name : HandleOnStreamError
 *  Description   : Handle an incoming EV_VOD_ON_STREAM_ERROR event.
 *
 *
 *  Arguments     : pl				Event Payload.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS HandleOnStreamError(PL_VOD_ON_STREAM_ERROR *pl)
{
	jsval handler = f_handler_onVodStreamError;
	jsval rval = 0;
	jsval argv[2] = {0,0};
	if (handler != 0)
	{
		argv[0] = INT_TO_JSVAL(pl->code);
		argv[1]	= STRING_TO_JSVAL(JS_NewStringCopyZ( g_JavascriptContext, (char*)(pl->string)));
		CallJSFunctionValue(NULL, g_JavascriptContext, f_vod_obj, handler, 2, argv, &rval);
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("onVodStreamError() event for VOD occured, there is no handler\n");
	}
#endif
	return OK;
}

/****************************************************************************
 *
 *  Function Name : HandleOnStreamSpeedChange
 *  Description   : Handle an incoming EV_VOD_ON_STREAM_SPEED_CHANGE ERROR event.
 *
 *
 *  Arguments     : pl				Event Payload.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS HandleOnStreamSpeedChange(PL_VOD_ONSTREAMSPEEDCHANGE *pl)
{
	jsval handler = f_handler_onVodSpeedChange;
	jsval rval = 0;
	if (handler != 0)
	{
		CallJSFunctionValue(NULL, g_JavascriptContext, f_vod_obj, handler, 0, NULL, &rval);
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("onVodSpeedChange() event for VOD occured, there is no handler\n");
	}
#endif
	return OK;
}

/****************************************************************************
 *
 *  Function Name : HandleOnStreamPositionChange
 *  Description   : Handle an incoming EV_VOD_ON_STREAM_POSITION_CHANGE ERROR event.
 *
 *
 *  Arguments     : pl				Event Payload.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS HandleOnStreamPositionChange(PL_VOD_ONSTREAMPOSITIONCHANGE *pl)
{
	jsval handler = f_handler_onVodPositionChange;
	jsval rval = 0;
	if (handler != 0)
	{
		CallJSFunctionValue(NULL, g_JavascriptContext, f_vod_obj, handler, 0, NULL, &rval);
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("onVodPositionChange() event for VOD occured, there is no handler\n");
	}
#endif
	return OK;
}

/****************************************************************************
 *
 *  Function Name : HandleOnStreamModeChange
 *  Description   : Handle an incoming EV_VOD_ON_STREAM_MODE_CHANGE ERROR event.
 *
 *
 *  Arguments     : pl				Event Payload.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS HandleOnStreamModeChange(PL_VOD_ONSTREAMMODECHANGE *pl)
{
	jsval handler = f_handler_onVodModeChange;
	jsval rval = 0;
	if (handler != 0)
	{
		CallJSFunctionValue(NULL, g_JavascriptContext, f_vod_obj, handler, 0, NULL, &rval);
	}
#ifdef JSVOD_ERRORS
	else {
		WriteLn("onVodModeChange() event for VOD occured, there is no handler\n");
	}
#endif
	return OK;
}

/****************************************************************************
 *
 *  Function Name : JSVOD_BrowserEvent
 *  Description   : Handle incoming VOD events (The event handler has made
 *                  sure this routine only gets events in the EV_VOD range -
 *                  so if I don't handle it - it should never of got here, and
 *                  is an error.
 *
 *  Arguments     : ev				Event Code.
 *                  payload			Event Payload.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if handled, ERROR otherwise.
 *
 ******************************************************************************/

STATUS JSVOD_BrowserEvent(ULONG ev, void *payload)
{
	STATUS rc = ERROR;
	if (f_vod_obj != NULL)		/* only attempt events if VOD is present */
	{
		switch(ev)
		{
		case EV_VOD_ON_SESSION_START:
			rc = HandleOnSessionStart((PL_VOD_ONSESSIONSTART*)payload);
			break;
		case EV_VOD_ON_SESSION_END:
			rc = HandleOnSessionEnd();
			break;
		case EV_VOD_ON_INTERNAL_ERROR:
			rc = HandleOnInternalError((PL_VOD_ON_INTERNAL_ERROR*)payload);
			break;
		case EV_VOD_ON_SESSION_ERROR:
			rc = HandleOnSessionError((PL_VOD_ON_SESSION_ERROR*)payload);
			break;
		case EV_VOD_ON_STREAM_ERROR:
			rc = HandleOnStreamError((PL_VOD_ON_STREAM_ERROR*)payload);
			break;
		case EV_VOD_ON_STREAM_SPEED_CHANGE:
			rc = HandleOnStreamSpeedChange((PL_VOD_ONSTREAMSPEEDCHANGE*)payload);
			break;
		case EV_VOD_ON_STREAM_POSITION_CHANGE:
			rc = HandleOnStreamPositionChange((PL_VOD_ONSTREAMPOSITIONCHANGE*)payload);
			break;
		case EV_VOD_ON_STREAM_MODE_CHANGE:
			rc = HandleOnStreamModeChange((PL_VOD_ONSTREAMMODECHANGE*)payload);
			break;
		default:
#ifdef JSVOD_ERRORS
			WriteLn("Unknown event passed into JSVOD_BrowserEvent - ignoring\n");
#endif
			break;
		}
	}
	return rc;
}

/****************************************************************************
 *
 *  Function Name : CreateJSVODObject
 *  Description   : Called once per active JS session, attempts to configure
 *					VOD and on success creates the Global VOD object.
 *
 *  Arguments     : cx				Javascript Context
 *                  obj				Javascript Object Reference
 *  Modifies      : Nothing.
 *
 *  Returns       : Either a JS object, or NULL on error.
 *
 ******************************************************************************/
JSObject *CreateJSVODObject(JSContext *cx, JSObject *obj)
{
	STATUS status = ERROR;
	int ivg_status;
	ISO639 lang = { {'e', 'n', 'g'} };
	UBYTE cardid[4] = { 0,0,0,0 };
	int len = 4;			/* int because of the iVG interface */
	UBYTE cardId[12] = {0,0,0,0,0,0,0,0,0,0,0,0};
	UBYTE nodeGroupId[MAX_NODE_ID_LEN+1];
    char appId[APP_ID_DESCRIPTOR_LEN];

	f_serviceRefValid = FALSE;

	/* Get current language for VOD configuration */
	APPMGRGetISO639Language(&lang);

    /* Get the application ID */
    APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

	/* Get CardId as a hex string for VOD configuration */
	ivg_status = IVG_GETUSERPROFILE(appId, NULL, IVG_PROPERTY_CARD_ID, &len, cardid);

	if (ivg_status == IVG_STATUS_OK)
	{
		sprintf((char*)cardId,"%02X%02X%02X%02X", cardid[0], cardid[1], cardid[2], cardid[3]);

		status = APIGetVodNodeGroupId(nodeGroupId, MAX_NODE_ID_LEN);

		if (status == OK)
		{
			/*
			   Try setting up VOD - I know the parameters are valid, so if this fails it's because
			   VOD is not supported, in which case no JS objects are created.
			 */

			status = APIVOD_Configure(nodeGroupId, cardId, &lang);
			if (status == OK)
			{

#ifdef JSVOD_ERRORS
				WriteLn("VOD Configured. Node Group = %s, Client = %s, Lang = %c%c%c\n", nodeGroupId, cardId, lang.lang[0], lang.lang[1], lang.lang[2] );
#endif
				f_vod_obj = JS_DefineObject(cx, obj, "VOD", &vod_class, NULL, 0);
				if (f_vod_obj!=NULL)
				{
					JS_DefineProperties(cx, f_vod_obj, jsVodStaticProperties);
					JS_DefineFunctions(cx, f_vod_obj, jsVodStaticMethods);
				}
			}
			else
			{
#ifdef JSVOD_ERRORS
				WriteLn("Not creating the VOD JSobject - VOD Not Supported\n");
#endif
			}
		} /* APIGetVodNodeGroupId: if(status == OK) */
		else
		{
#ifdef JSVOD_ERRORS
			WriteLn("Not creating the VOD JSobject - Unable to acquire Node Group Id\n");
#endif
		}
	} /* if (ivg_status == IVG_STATUS_OK) */
	else
	{
#ifdef JSVOD_ERRORS
		WriteLn("Not creating the VOD JSobject - iVG Error: Unable to acquire Card Id\n");
#endif
	}

    return f_vod_obj;
}

/****************************************************************************
 *
 *  Function Name : CreateJSVODStreamObject
 *  Description   : Called once per active JS session, and only when the VOD
 *					object has been created, this creates the Global
 *                  VOD Stream object.
 *
 *  Arguments     : cx				Javascript Context
 *                  obj				Javascript Object Reference
 *  Modifies      : Nothing.
 *
 *  Returns       : Either a JS object, or NULL on error.
 *
 ******************************************************************************/
JSObject *CreateJSVODStreamObject(JSContext *cx, JSObject *obj)
{
    f_vod_stream_obj = JS_DefineObject(cx, obj, "VOD_STREAM", &vodstream_class, NULL, 0);
	if (f_vod_stream_obj!=NULL)
	{
        JS_DefineProperties(cx, f_vod_stream_obj, jsVodStreamStaticProperties);
        JS_DefineFunctions(cx, f_vod_stream_obj, jsVodStreamStaticMethods);
	}
    return f_vod_stream_obj;
}

/* ***************************************************************************

  E N D   O F   S O U R C E

*************************************************************************** */

#endif
