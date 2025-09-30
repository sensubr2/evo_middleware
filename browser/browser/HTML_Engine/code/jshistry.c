/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript History object
*  File Name           :  jshistry.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript history object
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   WILSONJ  $$Date:   Jul 24 2001 15:29:12  $
*
******************************************************************************/

#include <time.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"

#include "jsapi.h"

#include "frame.h"
#include "history.h"
#include "javascr.h"

/*jscript include:*/
#include "jsapi.h"
#include "jsobj.h"

static JSFunctionSpec jsHistoryMethods[] = {    
    {"back",            goback,           0, 0, 0},
    {0}
};

static JSClass jsHistoryClass = {
    "HISTORY", 
    0,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   goback
* Description   :   Request that the Browser goes back in the history list
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
JSBool goback(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    History_GoBack();

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   CreateJSHistoryObject
* Description   :   Create the Javascript history object
*
* Parameters    :
* Changes       :
* Returns       :   JS history object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSHistoryObject(JSContext *cx, JSObject *proto_obj)
{
    JSObject *jsobjHistory;

    jsobjHistory = JS_DefineObject(cx, proto_obj, "HISTORY", &jsHistoryClass, NULL, 0);

    if (jsobjHistory)
    {
        JS_DefineFunctions(cx, jsobjHistory, jsHistoryMethods);
    }

    return jsobjHistory;
}

