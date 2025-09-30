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
*  Description         :  Header for JavaScript DOM Document object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   GIBSONW  $$Date:   Jan 08 2002 14:05:04  $
*
******************************************************************************/

#ifndef _JSDDOC_H
#define _JSDDOC_H

extern STATUS HandleJSDomDataReadyEvent(DOM_CONTEXT *context);
extern STATUS HandleJSDomDataNotFoundEvent(DOM_CONTEXT *context);
extern STATUS HandleJSDomContentChangedEvent(DOM_CONTEXT *context);
extern STATUS HandleJSDomDocumentChangedEvent(DOM_CONTEXT *context);
extern STATUS HandleJSDomOutOfMemoryEvent(DOM_CONTEXT *context);

#endif
