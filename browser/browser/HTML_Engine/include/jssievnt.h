/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  ServiceEvent() class implementation
*  File Name           :  JsSiEvnt.h
*  Author              :  Simon King
*  Originated          :  Steve Coul
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   jonesch  $$Date:   Dec 07 2005 10:06:24  $
*
******************************************************************************/

#ifndef __JSSIEVNT_H__
#define __JSSIEVNT_H__

/* ************************************************************************ */

#define SERVICE_REF_NAME "serviceRef"

extern JSObject *InitJSServiceEventClass( JSContext *cx, JSObject *obj );
extern JSObject *CreateJSServiceEventObject( JSContext *cx, SERVICE_REF ref, GENRE_SCH_GRID_EVENT *grid_event);
extern STATUS GetJSServiceEventToBook(SERVICE_REF **service_ref, USHORT *event_id);

/* ************************************************************************ */

#endif /* __JSSIEVNT_H__ */

/* ***************************************************************************

  E N D   O F   S O U R C E

*************************************************************************** */
