/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaErr.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Error Handling and debug
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.3  $$Author:   DuplockP  $$Date:   Mar 04 2003 11:47:42  $
*
******************************************************************************/
#ifdef CA_DEBUG
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

/* General includes */
#include "type.h"
#include "caerr.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"

/* Intramodule includes */
#include "_n3t008.h"
#include "ca_core.h"

extern void CaOutputDebug(unsigned char *text);

void CaAssert(USHORT error)
{
  unsigned char error_buffer[64];
  
  sprintf((char*)&error_buffer[0], "GCA: APP Error : 0x%X", error);
#ifndef VERIFIER_DEBUG
  CaOutputDebug(&error_buffer[0]);
#endif
}

void CaInfo(const char *msg_str, ...)
{
    unsigned char error_buffer[256];
    va_list argptr;
    UBYTE str_len;

    va_start(argptr, msg_str);
    str_len = vsprintf((char*)error_buffer, msg_str, argptr);
    va_end(argptr);
#ifndef VERIFIER_DEBUG
    CaOutputDebug(error_buffer);
#endif
}

#else
static char dummy;
#endif /*CA_DEBUG*/

