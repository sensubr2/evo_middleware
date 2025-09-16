/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Hook for bridge functions
*  Task/Module Name    :
*  File Name           :  BridgeHookMacro.h
*  Author              :
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Dkharito $$Date: 7/08/03 5:17p $
*
******************************************************************************/
#ifndef _H_BRIDGEHOOKMACRO
#define _H_BRIDGEHOOKMACRO

#ifdef ONBRIDGE_CONFIG_HOOK_ACTIVE

#ifdef DEF_N_FUNC
#undef DEF_N_FUNC
#endif /*DEF_N_FUNC*/

#define DEF_N_FUNC(name) name##_id,

enum _PE_oHookFuncEnum{
	BRIDGE_HOOK_NOTIFICATION,
	#include "totndef.h"		/* Service and user Native code functions */
	FUNC_TABLE_SIZE
}PE_oHookFuncEnum;

#undef DEF_N_FUNC

/* Macros for calls to hook functions */

#define BRIDGE_HOOK_REQUEST(x)  TESTAPP_BridgeHookHandleRequest x
#define BRIDGE_HOOK_RESPONSE(x) TESTAPP_BridgeHookHandleResponse x
#define BRIDGE_HOOK_NOTIFICATION(x) TESTAPP_BridgeHookHandleNotification x

XSTATUS TESTAPP_BridgeHookHandleRequest(XULONG funcNum,const char *format, ...);
XSTATUS TESTAPP_BridgeHookHandleResponse(XULONG funcNum,XSTATUS nres,const char *format, ...);
XSTATUS TESTAPP_BridgeHookHandleNotification(XMSG *msg);

#else /*not ONBRIDGE_CONFIG_HOOK_ACTIVE*/

/* Macros for calls to hook functions are set to nothing if not(ONBRIDGE_CONFIG_HOOK_ACTIVE)*/
#define BRIDGE_HOOK_REQUEST(x)
#define BRIDGE_HOOK_RESPONSE(x)
#define BRIDGE_HOOK_NOTIFICATION(x)

#endif /*ONBRIDGE_CONFIG_HOOK_ACTIVE*/

#endif /* _H_BRIDGEHOOKMACRO */
