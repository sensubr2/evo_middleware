/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript iVG object header file
*  File Name           :  jsivg.h
*  Author              :  Simon King
*
*  Description         :  Header file for use by modules that implement the
*                         Javascript iVG object
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   gibsonw  $$Date:   Jan 16 2003 17:52:08  $
*
******************************************************************************/

#ifndef _JSIVG_H
#define _JSIVG_H

extern JSObject *InitJSiVGUserProfileClass(JSContext *cx, JSObject *obj);
extern JSObject *CreateJSiVGUserProfileClass(JSContext *cx, JSObject *obj);

extern JSObject *InitJSiVGBmailClass(JSContext *cx, JSObject *obj);
extern JSObject *CreateJSiVGBmailClass(JSContext *cx, JSObject *obj);

/* Used for debugging only */
extern char *DebugiVGErrorCodeString(int code);

#endif /* _JSIVG_H */
