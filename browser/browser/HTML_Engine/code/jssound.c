/*****************************************************************************
*  Copyright (c) 1997-2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IEngine
*  Task/Module Name    :  JavaScript Audio Support
*  File Name           :  JsSoundClip.c
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
*  Description         :  Methods for and construction of class
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   hallc  $$Date:   Nov 26 2004 10:08:10  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "api_ieng.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apisvm.h"

#include "jsapi.h"

#include "frame.h"
#include "browser.h"
#include "page.h"
#include "contobj.h"
#include "sndclip.h"

#include "javascr.h"

/*jscript include:*/
#include "jsobj.h"

#ifdef JS_SOUNDCLIP_SUPPORTED

enum SOUNDFILE_TYPE
{
    SOUNDFILE_TYPE_MPEG1_PES                            = -1,
    SOUNDFILE_TYPE_MPEG2_PES                            = -2,
    SOUNDFILE_TYPE_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF    = -3
};

static JSObject *jsSoundClipProto=NULL;

static JSBool SoundClip(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSClass jsSoundClipClass = {
    "SoundClip", 
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


static JSBool soundclip_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);

static JSPropertySpec jsSoundClipProperties[] = {
    {"loadstatus",	                      1,                                                JSPROP_ENUMERATE|JSPROP_READONLY, soundclip_GetLoadStat,       NULL},
    {"handle",	                          1,                                                JSPROP_ENUMERATE|JSPROP_READONLY, soundclip_GetPlayHandle,       NULL},
	{0} };

static JSPropertySpec jsSoundClipStaticProperties[] = {
    {"MPEG1_PES",                         SOUNDFILE_TYPE_MPEG1_PES,                         JSPROP_PERMANENT|JSPROP_READONLY, soundclip_GetStaticProperty, NULL},
    {"MPEG2_PES",                         SOUNDFILE_TYPE_MPEG2_PES,                         JSPROP_PERMANENT|JSPROP_READONLY, soundclip_GetStaticProperty, NULL},
    {"PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF", SOUNDFILE_TYPE_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF, JSPROP_PERMANENT|JSPROP_READONLY, soundclip_GetStaticProperty, NULL},
	{0} };


/*****************************************************************************
*****************************************************************************/

static JSBool soundclip_play(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbRetVal=JS_FALSE;

	FRAME *frame = JS_GetPrivate( cx, obj );
	if ( frame )
	{
		SoundClip_Play( frame, obj );
		jsbRetVal = JS_TRUE;
	}

    return(jsbRetVal);
}

/*****************************************************************************
*****************************************************************************/

static JSBool soundclip_play_looped(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbRetVal=JS_FALSE;

	FRAME *frame = JS_GetPrivate( cx, obj );
	if ( frame )
	{
		SoundClip_Play_Looped( frame, obj );
		jsbRetVal = JS_TRUE;
	}

    return(jsbRetVal);
}

/*****************************************************************************
*****************************************************************************/

static JSBool soundclip_stop(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbRetVal=JS_FALSE;

	FRAME *frame = JS_GetPrivate( cx, obj );
	if ( frame )
	{
		SoundClip_Stop( frame, obj );
		jsbRetVal = JS_TRUE;
	}

    return(jsbRetVal);
}

/*****************************************************************************
*
* Description   : Load the given soundclip.  From javascript, syntax is one of
*                 
*                   clip.load(file)
*                   clip.load(file,type)
*                 
*                 where type is the value of one of the static properties
*                 
* Parameters    : cx      javascript context
*                 obj     javascript soundclip object
*                 argc    number of parameters
*                 argv    values of parameters
*                 rval    return value
*                 
* Returns       : JS_TRUE if called correctly, else JS_FALSE
*
*****************************************************************************/

static JSBool soundclip_load(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSString *str;

    JSBool ret = JS_FALSE;

    if((argc >= 1) && (argc <= 2) &&
       JSVAL_IS_STRING(argv[0]) &&
       ((argc == 1) || JSVAL_IS_INT(argv[1])))
    {
        AUDIO_DATA_FORMAT type = AUDIO_DATA_FORMAT_INVALID; /* will autodetect MP1/2 if no valid type given */
        ret = JS_TRUE;
        if(argc == 2) switch(JSVAL_TO_INT(argv[1]))
        {
        case SOUNDFILE_TYPE_MPEG1_PES:
            type = AUDIO_DATA_FORMAT_MPEG1_PES;
            break;

        case SOUNDFILE_TYPE_MPEG2_PES:
            type = AUDIO_DATA_FORMAT_MPEG2_PES;
            break;

        case SOUNDFILE_TYPE_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF:
            type = AUDIO_DATA_FORMAT_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF;
            break;

        default:
            ret = JS_FALSE; /* type was given, but not recognised, so give up */
            break;
        }

        if(ret)
        {
            str = JS_ValueToString(cx, argv[0]);
            if(str)
            {
			    FRAME *frame;

                UBYTE newURL[MAX_HREF + 1];

                frame = JS_GetPrivate(cx, obj);
                if(frame)
                {
                    ResolveURL(frame, (UBYTE *)JS_GetStringBytes(str), newURL);

                    if(newURL[0])
                    {
                        SoundClip_ChangeSrc(frame, obj, newURL, type);
                    }
                }
            }
        }
    }

    *rval = BOOLEAN_TO_JSVAL(ret);

    return ret;
}

/*****************************************************************************
*
* Description   : Set the src property.  This is equivalent to the
*                 single-parameter version of load(), so it just calls that.
*                 
* Parameters    : cx      javascript context
*                 obj     javascript soundclip object
*                 id      "src"
*                 vp      value being set for src property
*                 
* Returns       : JS_TRUE if called correctly, else JS_FALSE
*
*****************************************************************************/

static JSBool soundclip_setSrc(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    jsval rval;
    JSBool ret = soundclip_load(cx, obj, 1, vp, &rval);
    return ret;
}

/*****************************************************************************
*
* Description   : Return a static property for an audio encoding
*                 
* Parameters    : cx      javascript context
*                 obj     javascript object
*                 id      static property name
*                 vp      returned value of property
*                 
* Returns       : JS_TRUE
*
*****************************************************************************/

static JSBool soundclip_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    *vp = JSVAL_NULL;
    if(JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch(slot)
        {
        case SOUNDFILE_TYPE_MPEG1_PES:
        case SOUNDFILE_TYPE_MPEG2_PES:
        case SOUNDFILE_TYPE_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF:
            *vp = INT_TO_JSVAL(slot);
            break;
        }
    }

    return JS_TRUE;
}

/*****************************************************************************
*****************************************************************************/

static JSBool SoundClip(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbRetVal=JS_TRUE;

    if (!JS_InstanceOf(cx, obj, &jsSoundClipClass, argv))
    {
        /* constructor call should follow 'new', but this one didn't */
        jsbRetVal=JS_FALSE;
    }
    else
    {
        FRAME *frame = GetCurrentFrame();

        /* Save a pointer to the current frame in the private data of the object */
        JS_SetPrivate(cx, obj, frame);

        /* add a new property to the image object named 'src' */
        JS_DefineProperty( cx, obj, "src", JSVAL_VOID, NULL, soundclip_setSrc, JSPROP_PERMANENT);

		/* Define load() Method: alternative to setting src property, in order to specify format */
		JS_DefineFunction( cx, obj, "load", soundclip_load, 2, 0 );

		/* Define Play() Method */
		JS_DefineFunction( cx, obj, "play", soundclip_play, 0, 0 );

		/* Define Play() Method */
		JS_DefineFunction( cx, obj, "play_looped", soundclip_play_looped, 0, 0 );

		/* Define Stop() Method */
		JS_DefineFunction( cx, obj, "stop", soundclip_stop, 0, 0 );

		/* Create Sound Object */
		SoundClip_Create( frame, obj );
    }
    
    return(jsbRetVal);
}

/*****************************************************************************
*****************************************************************************/

JSObject *InitJSSoundClipClass(JSContext *cx, JSObject *obj)
{
    jsSoundClipProto = JS_InitClass(cx, obj, NULL, &jsSoundClipClass, SoundClip, 0,
		                        jsSoundClipProperties, NULL, jsSoundClipStaticProperties, NULL);

    return jsSoundClipProto;
}


#endif

/*****************************************************************************
*****************************************************************************/
