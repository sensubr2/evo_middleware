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
*  Description         :  Common header for JavaScript DOM interface
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   gibsonw  $$Date:   Apr 07 2004 11:03:38  $
*
******************************************************************************/

#ifndef _JSDOM_H
#define _JSDOM_H

/* JS DOM context wrapper */
typedef struct jsdom_context
{
    DOM_CONTEXT *context;
    UBYTE *buffer;
    USHORT bufferMaxLen;
    USHORT refCount;
} JSDOM_CONTEXT;

extern void FreeJSDomContextWrapper(JSDOM_CONTEXT *wrapper);

#endif
