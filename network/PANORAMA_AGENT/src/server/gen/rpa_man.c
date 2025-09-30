/*
	Copyright (c) NDS Limited 2010

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

/*
	Remote Protocol Adapter Manager implementation
*/

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include <string.h>
#include "rpa_man.h"
#include "pan_common.h"

#include "panmw.h"
#include "pan_mt.h"
#include "pan_conf.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/*****************************************************************************\
  Variables
\*****************************************************************************/

/*****************************************************************************\
  Functions implementation
\*****************************************************************************/
SYSTEM_STATUS RPA_MAN_Init(void){
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	/* read the configuration and init all the needed remote protocol adapters */
	PANOS_DECLARE_FUNCTION("RPA_MAN_Init");
	PANOS_LOG_FN_ENTRY();

#ifdef PAN_TR069
	PANOS_LOG_INFO("TR-069 enabled");
	stat = TR069_RPA_Init();
	E(stat);
#endif

#ifdef PAN_SNMP
	PANOS_LOG_INFO("SNMP enabled");
	stat = SNMP_RPA_Init();
	E(stat);
#endif

	stat = PAN_STATUS_OK;

E_EXIT:

	return stat;
}

SYSTEM_STATUS RPA_MAN_Term(void){
	SYSTEM_STATUS stat = PAN_STATUS_OK;

#ifdef PAN_TR069
	stat = TR069_RPA_Term();
#endif

	return stat;
}

void PANMW_M2P_NotifyRemoteServerConnectionRequested(const char *reqStr)
{
	PANOS_DECLARE_FUNCTION("PANMW_M2P_NotifyRemoteServerConnectionRequested");
	E_CND(g_init_flag);
#if 0
	if (1)  /* (reqStr == NULL) : for future use, for now we have only one remote server */
#endif
	{
		reqStr = "";
	}

	/* call the specific remote protocol adapter to connect to its server */
#ifdef PAN_SNMP
	PAN_MT_CallByVal(SNMP_RPA_NotifyConReq, reqStr, strlen(reqStr)+1U);
#endif

#ifdef PAN_TR069
	(void)PAN_MT_CallByVal(TR069_RPA_NotifyConReq, reqStr, strlen(reqStr)+1U);
#endif

E_EXIT:
	return;
}


