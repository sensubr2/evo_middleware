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
*  Task/Module Name    :  Create Javascript Event Payloads header file
*  File Name           :  payload.h
*  Author              :  Steve Taylor
*
*  Description         :  This module creates Javascript Event objects for handling
*                      :  events in the HTML/Javascript 'applications'
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   TAYLORST  $$Date:   Jan 29 2002 16:00:52  $
*
******************************************************************************/

#ifndef __PAYLOAD_H
#define __PAYLOAD_H

/* 'standard' browser events: */
extern JSObject *Create_StandardJSEventObj(JSContext *cx, JSObject *obj, ULONG event, 
										   struct browser_event_handler_t *handler, void *payload);

/* NDS extension browser events */
extern JSObject *Create_TriggerJSEventObj(JSContext *cx, JSObject *obj, ULONG event, 
										   struct browser_event_handler_t *handler, void *payload);

#endif /* __PAYLOAD_H */
