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
*  Task/Module Name    :  Javascript Events Header
*  File Name           :  jsevent.h
*  Author              :  Steve Taylor
*
*  Description         :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   TAYLORST  $$Date:   Jun 22 2001 15:00:04  $
*
******************************************************************************/

#ifndef _JSEVENT_H
#define _JSEVENT_H

extern JSObject *InitJSEventClass(JSContext *cx, JSObject *obj);
extern JSObject *CreateEventObject(JSContext *cx, JSObject *obj, ULONG event, BROWSER_EVENT_HANDLER *handler);

#endif /* _JSEVENT_H */

