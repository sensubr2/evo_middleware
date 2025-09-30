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
*  Task/Module Name    :  Javascript iVG Purchase Option object header file
*  File Name           :  jsivgpo.h
*  Author              :  Will Gibson
*
*  Description         :  Header file for use by module that implements the
*                         Javascript iVG Purchase Option object
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   gibsonw  $$Date:   Sep 09 2002 15:54:22  $
*
******************************************************************************/

#ifndef _JSIVGPO_H
#define _JSIVGPO_H

extern JSObject *InitJSiVGPurchOptClass(JSContext *cx, JSObject *obj);
extern JSObject *CreateJSiVGPurchaseOption(JSContext *cx, ULONG requestHandle, UBYTE optionIndex);

#endif /* _JSIVGPO_H */
