
/* *************************************************************************************************************************
 *
 *  Copyright (c) 2011  : NDS France
 *
 *  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without whose prior written permission its contents must not be
 *  published, adapted or reproduced in any form or disclosed or issued to any third party.
 *
 * *************************************************************************************************************************
 *
 *  Project Name		   : Fusion Home Network Media Services
 *  Task/Module Name	   : UPnP Timer Porting layer
 *  File Name			   : osport_timer.c
 *  Author				   : ADE
 *	Comment				   : This is a file containing mappings to SYSTEMALARM functions.
 * *********************************************************************************************************************** */

#include "osport.h"

SYSTEM_STATUS osport_alarm_init(void)
{
	SYSTEM_STATUS l_ret = SYSTEMALARM_Init();
	return l_ret;
}

SYSTEM_STATUS osport_alarm_term(void)
{
	SYSTEM_STATUS l_ret = SYSTEMALARM_Term();
	return l_ret;
}

SYSTEM_STATUS osport_alarm_set(const osport_alarm_info_t *info, osport_alarm_hdl_t *handle)
{
	SYSTEM_STATUS l_ret = SYSTEMALARM_Set( (SYSTEMALARM_ALARM_INFO *) info, (SYSTEMALARM_ALARM_HANDLE *) handle);
	return l_ret;
}


SYSTEM_STATUS osport_alarm_cancel(osport_alarm_hdl_t handle)
{
	SYSTEM_STATUS l_ret = SYSTEMALARM_Cancel( (SYSTEMALARM_ALARM_HANDLE) handle);
	return l_ret;
}


