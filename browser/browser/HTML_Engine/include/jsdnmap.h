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
*  Task/Module Name    :  JavaScript DOM interface
*  File Name           :  jsdom.h
*  Author              :  Will Gibson
*
*  Description         :  Header for JavaScript DOM Namednodemap object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   GIBSONW  $$Date:   Nov 21 2001 17:03:22  $
*
******************************************************************************/

#ifndef _JSDNMAP_H
#define _JSDNMAP_H

extern JSObject *CreateJSDOMNamedNodeMapObject(JSContext *cx, JSDOM_CONTEXT *jsDomCx, DOM_NAMEDNODEMAP *namednodemap);

#endif
