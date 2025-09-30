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
*  Task/Module Name    :  List of Javascript Events
*  File Name           :  events.c
*  Author              :  Steve Taylor
*
*  Description         :  This module lists Core events which may be passed 
*                      :  to the HTML/Javascript 'applications'
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.43  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:26:58  $
*
******************************************************************************/
#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apievent.h"

#include "jsapi.h"

#include "frame.h"
#include "browser.h"
#include "actobj.h"
#include "events.h"
#include "payload.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#ifdef INCLUDE_XTV
#include "jsxtv.h"
#endif

BROWSER_EVENT_HANDLER jsEvents[] =
{
#ifdef INCLUDE_XTV
   {EV_XTV_SEGMENT_START,       EVENT_MASK_NONE,        TRUE,   (UBYTE *)"START_SEGMENT",    NULL,                   Create_XTVSegmentEventObj, FALSE},
   {EV_XTV_SEGMENT_END,         EVENT_MASK_NONE,        TRUE,   (UBYTE *)"END_SEGMENT",      NULL,                   Create_XTVSegmentEventObj, FALSE},
#endif
/* 'standard' browser events: */
   {EV_IR_KEY_SELECT,           EVENT_MASK_NONE,        TRUE,   (UBYTE *)"CLICK",            Browser_HandleKeyPress, Create_StandardJSEventObj, TRUE},
   {EV_KEY,                     EV_KEY_MASK,            TRUE,   (UBYTE *)"KEYPRESS",         Browser_HandleKeyPress, Create_StandardJSEventObj, TRUE},
   {EV_BROWSER_ONLOAD,          EV_BROWSER_MASK,        FALSE,  (UBYTE *)"LOAD",             NULL,                   Create_StandardJSEventObj, FALSE},
   {EV_BROWSER_ONUNLOAD,        EV_BROWSER_MASK,        FALSE,  (UBYTE *)"UNLOAD",           NULL,                   Create_StandardJSEventObj, FALSE},
#ifdef FORMS_INCLUDED
   {EV_BROWSER_ONRESET,         EV_BROWSER_MASK,        FALSE,  (UBYTE *)"RESET",            FormEvent,              Create_StandardJSEventObj, FALSE},
   {EV_BROWSER_ONSUBMIT,        EV_BROWSER_MASK,        FALSE,  (UBYTE *)"SUBMIT",           FormEvent,              Create_StandardJSEventObj, FALSE},
#endif
   {EV_BROWSER_ONCHANGE,        EV_BROWSER_MASK,        FALSE,  (UBYTE *)"CHANGE",           NULL,                   Create_StandardJSEventObj, FALSE},
   {EV_BROWSER_ONFOCUS,         EV_BROWSER_MASK,        FALSE,  (UBYTE *)"FOCUS",            NULL,                   Create_StandardJSEventObj, FALSE},
   {EV_BROWSER_ONBLUR,          EV_BROWSER_MASK,        FALSE,  (UBYTE *)"BLUR",             NULL,                   Create_StandardJSEventObj, FALSE},

/* NDS extension browser events: */
	/* onTrigger is used for OFS startpage trigger events (and extensible for other future triggers) */
   {EV_BROWSER_ONTRIGGER,		EV_BROWSER_MASK,        TRUE,	(UBYTE *)"TRIGGER",          NULL,                   Create_TriggerJSEventObj, TRUE},

/* LEAVE THIS ALONE... */
   {EV_NONE,                    EVENT_MASK_NONE,        FALSE,  (UBYTE *)"",                 NULL,                   NULL, FALSE}
};

