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
*  Task/Module Name    :  ServiceEnquiry() class implementation
*  File Name           :  JsSiEnq.h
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
*  $Revision:   1.3  $$Author:   jonesch  $$Date:   Dec 07 2005 10:06:46  $
*
******************************************************************************/

#ifndef __JSSIENQ_H__
#define __JSSIENQ_H__

/* ************************************************************************ */

#define MAX_SIENQ_TEXT_LEN   (255)   /* Generic buffers for description, service name, etc */

#define LAST_PSEUDO_CHANNEL     (1999)
#define FIRST_PSEUDO_CHANNEL    (1)

extern UBYTE g_temp_sienq_buffer[];

extern JSObject *InitJSServiceEnquiryClass( JSContext *cx, JSObject *obj );

/*  Allocate a new JavaScript string object based on the supplied string
    params:
        cx  : IN : JavaScript context
        src : IN : Pointer to source data for string. May have a DVB prefix 
    return new JavaScript string ID or JSVAL_NULL on error
*/
extern jsval    allocateJavaScriptString(JSContext *cx, UBYTE *src);

STATUS BrowserBooking_HandleBookingReminderSignal(ULONG interface_identifier, void *params);
STATUS JavaScriptHandleBookingReminder(void);

/* ************************************************************************ */

#endif /* __JSSIENQ_H__ */

/* ***************************************************************************

  E N D   O F   S O U R C E

*************************************************************************** */
