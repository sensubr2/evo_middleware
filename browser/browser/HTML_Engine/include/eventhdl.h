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
*  Task/Module Name    :  Javascript Event Handler Header
*  File Name           :  eventhdl.h
*  Author              :  Steve Taylor
*
*  Description         :  This module handles Core events which may be passed 
*                      :  to the HTML/Javascript 'applications'
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   TAYLORST  $$Date:   Jun 22 2001 14:59:10  $
*
******************************************************************************/

#ifndef _EVENTHDL_H
#define _EVENTHDL_H

extern STATUS JavascriptEventHandler(ULONG event, void *payload);

extern STATUS FireJavascriptEvent(ULONG event, void *payload);
extern JSBool RouteEvent(JSContext *cx, struct frame_t *StartFrame, BOOLEAN bTryCurrentFrame, ULONG ulEvent, 
						 BROWSER_EVENT_HANDLER *h, void *payload);
extern STATUS AddBrowserCapturedEventToList(UBYTE *szEventName, UBYTE *szScript, struct javascript_captured_events_t **pJavascriptCapturedEvents);
extern STATUS AddJavascriptCapturedEventToList(struct javascript_captured_events_t **pJavascriptCapturedEvents, 
											   ULONG ulMaskedEventID, BROWSER_EVENT_HANDLER *browserEventHandler, UBYTE *szScript);
extern STATUS RemoveJavascriptCapturedEventFromList(struct javascript_captured_events_t **pJavascriptCapturedEvents, ULONG ulMaskedEventID);
extern void ClearJavascriptCapturedEventsList(struct javascript_captured_events_t *javascriptCapturedEvents);
extern STATUS CompileBrowserCapturedEvents(JSContext *cx, JSObject *jsObject, struct javascript_captured_events_t *javascriptCapturedEvents);

#endif /* _EVENTHDL_H */

