/*****************************************************************************
*  Copyright (c) 1997,1998  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript XTV API Interface Header
*  File Name           :  jsxtv.h
*  Author              :  Peter Gibbs
*
*  Description         :  This module handles the interface between Javascript
*                      :  and the XTV API
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   GIBBSP  $$Date:   Mar 31 2000 09:43:24  $
*
******************************************************************************/
#ifndef _JSXTV_H
#define _JSXTV_H

#include "brow_cfg.h"

#ifdef INCLUDE_XTV

extern JSObject *InitialiseJS_XTV(JSContext *cx, JSObject *obj);

/* Event handlers */
extern JSObject *Create_XTVSegmentEventObj(JSContext *cx, JSObject *obj, ULONG event, BROWSER_EVENT_HANDLER *handler, void *payload);


#endif /* INCLUDE_XTV */

#endif /* _JSXTV_H */
