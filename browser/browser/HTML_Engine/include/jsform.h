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
*  Task/Module Name    :  Form handler header file
*  File Name           :  jsform.h
*  Author              :  
*  Originated          :  Ben Ross
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   TAYLORST  $$Date:   Jun 22 2001 14:59:40  $
*
******************************************************************************/

#ifndef _JSFORM_H
#define _JSFORM_H

#ifdef FORMS_INCLUDED

extern JSObject *AddJSFormObject( JSContext *cx, FRAME *frame, UBYTE *form_name, UBYTE *form_action, UBYTE *form_target, FORM_TAG data);
extern JSObject *AddJSControlObject( JSContext *cx, FRAME *frame, UBYTE *form_name, FORM_TAG data, USHORT cix);
extern JSObject *AddJSEntryObjects( JSContext *cx, FRAME *frame, UBYTE *form_name, FORM_TAG data, JSObject *control_obj, USHORT cix);

#endif /* FORMS_INCLUDED */

#endif /* _JSFORM_H */

