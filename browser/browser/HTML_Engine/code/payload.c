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
*  Task/Module Name    :  Create Javascript Event Payloads
*  File Name           :  payload.c
*  Author              :  Steve Taylor
*
*  Description         :  This module creates Javascript Event objects for handling
*                      :  events in the HTML/Javascript 'applications'
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.33  $$Author:   TAYLORST  $$Date:   Jan 29 2002 16:00:50  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"

#include "jsapi.h"

#include "events.h"
#include "jsevent.h"
#include "payload.h"

/* -------------------------- */
/* 'standard' browser events: */
/* -------------------------- */

/*****************************************************************************
*
* Function Name :   Create_StandardJSEventObj
* Description   :   Create a JS Event object for the event with no extra properties
*
* Parameters    :   
* Changes       :
* Returns       :   JS Event object
*
*****************************************************************************/
JSObject *Create_StandardJSEventObj(JSContext *cx, JSObject *obj, ULONG event, BROWSER_EVENT_HANDLER *handler, void *payload)
{
    JSObject *jsEventObj = CreateEventObject(cx, obj, event, handler);
    return jsEventObj;
}

/*****************************************************************************
*
* Function Name :   Create_TriggerJSEventObj
* Description   :   Create a JS Event object for the trigger event
*
* Parameters    :   
* Changes       :
* Returns       :   JS Event object
*
*****************************************************************************/
JSObject *Create_TriggerJSEventObj(JSContext *cx, JSObject *obj, ULONG event, 
									BROWSER_EVENT_HANDLER *handler, void *payload)
{
    JSObject *jsEventObj = CreateEventObject(cx, obj, event, handler);
	jsval value;

	/* payload is a start-page URL... */
    value = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, payload));

	/* ... set this as the href property of the event object */
	JS_SetProperty(cx, jsEventObj, "href", &value);

    return jsEventObj;
}
