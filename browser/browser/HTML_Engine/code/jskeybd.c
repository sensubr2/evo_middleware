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
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript Keyboard object implementation
*  File Name           :  jskeybd.c
*  Author              :  James Wilson
*
*  Description         :  This module implements the Javascript Keyboard object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:02  $
*
******************************************************************************/

#include "brow_cfg.h"

/*jscript include:*/
#include "jsapi.h"
#include "jsstr.h"
#include "jsobj.h"
#include "jsfun.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "apiofs.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "brow_lib.h"
#include "frame.h"
#include "browser.h"
#include "javascr.h"
#include "jskeybd.h"

enum link_tinyid
{
	kbd_PROP_KEYBOARDS		= -1,
	kbd_PROP_MAPPINGS		= -2,
	kbd_PROP_CURRENT_KEYBOARD = -3,
	kbd_PROP_CURRENT_MAPPING  = -4
};

static JSBool kbd_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool kbd_selectKeyboard(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool kbd_selectMapping(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSPropertySpec jsKeyboardStaticProperties[] = {
    {"keyboards",		kbd_PROP_KEYBOARDS,	    JSPROP_ENUMERATE | JSPROP_READONLY, kbd_getProperty, NULL},
    {"mappings",		kbd_PROP_MAPPINGS,	    JSPROP_ENUMERATE | JSPROP_READONLY, kbd_getProperty, NULL},
    {"currentKeyboard", kbd_PROP_CURRENT_KEYBOARD, JSPROP_ENUMERATE | JSPROP_READONLY, kbd_getProperty, NULL},
    {"currentMapping",  kbd_PROP_CURRENT_MAPPING,  JSPROP_ENUMERATE | JSPROP_READONLY, kbd_getProperty, NULL},
    {0}
};

static JSFunctionSpec jsKeyboardStaticMethods[] = {
    {"selectKeyboard", kbd_selectKeyboard, 0, 0, 0},
    {"selectMapping",  kbd_selectMapping,  0, 0, 0},
    {0}
};

static JSClass jsKeyboardClass = {
    "Keyboard",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

static JSObject *jsKeyboardProto=NULL;

/*****************************************************************************
*
* Function Name :   kbd_getProperty
* Description   :   Called when the javascript interpreter gets a property
*					of the Keyboard object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool kbd_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	JSBool  jsbRetVal=JS_TRUE;
    JSObject *keyboards_array;
    JSObject *keyboard_mappings_array;
    STATUS  status;
    JSString *js_str;
    static  jsval str_jsval;
    ISO639  language;
    char    tmp_str[4];
    UBYTE   numberKeyboards;
    const   APPMGR_KEYBOARD **keyboards;
    const   APPMGR_KEYBOARD *keyboard;
    UBYTE   i;

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot)
        {
			case kbd_PROP_KEYBOARDS:
                /* Create the Keyboard.keyboards array */
                keyboards_array = JS_NewArrayObject( cx, 0, NULL);
                if (keyboards_array != NULL)
                {
                    status = APPMGREnquireKeyboards(&keyboards, &numberKeyboards);
                    if (status == OK)
                    {
                        if (JS_SetArrayLength(cx, keyboards_array, numberKeyboards) == JS_TRUE)
                        {
                            for (i=0; i < numberKeyboards; i++)
                            {
                                js_str = JS_NewStringCopyZ(cx, (char *)keyboards[i]->keyboardName);
                                str_jsval = STRING_TO_JSVAL(js_str);
                                JS_SetElement(cx, keyboards_array, i, &str_jsval);
                            }
                        }
                        *vp = OBJECT_TO_JSVAL(keyboards_array);
                    }
                }
                jsbRetVal=JS_TRUE;
				break;
			case kbd_PROP_MAPPINGS:
                /* Create the Keyboard.mappings array */
                keyboard_mappings_array = JS_NewArrayObject( cx, 0, NULL);
                if (keyboard_mappings_array != NULL)
                {
                    status = APPMGREnquireCurrentKeyboard (&keyboard, &language);
                    if (status == OK)
                    {
                        if (JS_SetArrayLength(cx, keyboard_mappings_array, keyboard->numLanguages) == JS_TRUE)
                        {
                            for (i=0; i < keyboard->numLanguages; i++)
                            {
                                tmp_str[0] = keyboard->mappings[i]->language.lang[0];
                                tmp_str[1] = keyboard->mappings[i]->language.lang[1];
                                tmp_str[2] = keyboard->mappings[i]->language.lang[2];
                                tmp_str[3] = '\0';
                                js_str = JS_NewStringCopyZ(cx, tmp_str);
                                str_jsval = STRING_TO_JSVAL(js_str);
                                JS_SetElement(cx, keyboard_mappings_array, i, &str_jsval);
                            }
                        }
                        *vp = OBJECT_TO_JSVAL(keyboard_mappings_array);
                    }
                }
                jsbRetVal=JS_TRUE;
				break;
			case kbd_PROP_CURRENT_KEYBOARD:
                status = APPMGREnquireCurrentKeyboard (&keyboard, &language);
                if (status == OK)
                {
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)keyboard->keyboardName));
                    jsbRetVal=JS_TRUE;
                }
				break;
			case kbd_PROP_CURRENT_MAPPING:
                status = APPMGREnquireCurrentKeyboard (&keyboard, &language);
                if (status == OK)
                {
                    tmp_str[0] = language.lang[0];
                    tmp_str[1] = language.lang[1];
                    tmp_str[2] = language.lang[2];
                    tmp_str[3] = '\0';
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, tmp_str));
                    jsbRetVal=JS_TRUE;
                }
				break;
            default:
                break;
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }

    return(jsbRetVal);
}


static JSBool kbd_selectKeyboard(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS  status;
    JSBool  jsbRetVal=JS_FALSE;
    JSString *str=NULL;

	if ((argc==1) && JSVAL_IS_STRING(argv[0]))
	{
		str = JS_ValueToString(cx, argv[0]);
		if (str != NULL)
		{
            status = APPMGRSelectKeyboard((UBYTE *)JS_GetStringBytes(str));
            if (status == OK)
            {
                jsbRetVal=JS_TRUE;
            }
        }
    }
    return jsbRetVal;
}

static JSBool kbd_selectMapping(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS  status;
    JSBool  jsbRetVal=JS_FALSE;
    JSString *str=NULL;

	if ((argc==1) && JSVAL_IS_STRING(argv[0]))
	{
		str = JS_ValueToString(cx, argv[0]);
		if (str != NULL)
		{
            if (JS_GetStringLength(str) >= 3)
            {
                UBYTE  *ubp = (UBYTE *)JS_GetStringBytes(str);
                ISO639 language;
                language.lang[0] = ubp[0];
                language.lang[1] = ubp[1];
                language.lang[2] = ubp[2];
                status = APPMGRSelectKeyboardLanguage (language);
                if (status == OK)
                {
                    jsbRetVal=JS_TRUE;
                }
            }
        }
    }
    return jsbRetVal;
}

JSObject *InitJSKeyboardClass(JSContext *cx, JSObject *obj)
{
    jsKeyboardProto = JS_InitClass(cx, obj, NULL, &jsKeyboardClass, NULL, 0,
		                           NULL, NULL,  /* instance p,m*/
                                   jsKeyboardStaticProperties, jsKeyboardStaticMethods /* static p,m */);
    return jsKeyboardProto;
}
