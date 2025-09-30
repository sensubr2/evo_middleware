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
*  Task/Module Name    :  List of Javascript Events Header file
*  File Name           :  events.h
*  Author              :  Steve Taylor
*
*  Description         :  This module lists Core events which may be passed 
*                      :  to the HTML/Javascript 'applications'
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   TAYLORST  $$Date:   Jan 29 2002 16:00:52  $
*
******************************************************************************/

#ifndef _EVENTS_H
#define _EVENTS_H

#define MASK_EVENT(e, m)    (e | (~m))

#define EV_BROWSER                  (EV_APPLICATION | 0x100)
#define EV_BROWSER_MASK             (EV_APPLICATION_MASK | 0x1ff)
/* Application defined events: */
#define EV_BROWSER_ONLOAD           (EV_BROWSER + 0x01)
#define EV_BROWSER_ONUNLOAD         (EV_BROWSER + 0x02)
#define EV_BROWSER_ONRESET          (EV_BROWSER + 0x03)
#define EV_BROWSER_ONSUBMIT         (EV_BROWSER + 0x04)
#define EV_BROWSER_ONCHANGE         (EV_BROWSER + 0x05)
#define EV_BROWSER_ONFOCUS          (EV_BROWSER + 0x06)
#define EV_BROWSER_ONBLUR           (EV_BROWSER + 0x07)
#define EV_BROWSER_ONTRIGGER		(EV_BROWSER + 0x08)

typedef struct browser_event_handler_t
{
    const uint32 uint32Event;       /* The core event */
    const uint32 uint32EventMask;   /* The core event mask */
    const BOOLEAN bSendToAll;  /* Whether the event should be sent to all frames, or just the current frame/branch */
    const UBYTE *const szUppercaseEventName;   /* The 'name' of the event in uppercase (e.g. CLICK, KEYPRESS) */
    STATUS (*BrowserHandler)(ULONG event, ULONG eventMask, void *payload); /* If non-NULL, call this browser event handler on non-handled event */
    JSObject *(*CreateJSEventObj)(JSContext *cx, JSObject *obj, ULONG event, struct browser_event_handler_t *handler, void *payload); /* If non-NULL, call this to create a JS Event object */
    const BOOLEAN bAllowOverrideDefaultHandler; /* Can the JS event handler over-ride the default handler 
                                                   for this event ? (Some events MUST still be processed 
                                                   by default handler) */
} BROWSER_EVENT_HANDLER;

typedef struct javascript_captured_events_t
{
    BROWSER_EVENT_HANDLER *handled_event;
    UBYTE *szTempScript;
    struct javascript_captured_events_t *next;
} JAVASCRIPT_CAPTURED_EVENTS;

extern BROWSER_EVENT_HANDLER jsEvents[];

#endif /* _EVENTS_H */

