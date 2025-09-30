/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#ifndef KDG_DCF_CFG_H
#define KDG_DCF_CFG_H

#include "dcf.h"


#define CWMP_EVENT_CODE_M_X_KABELDEUTSCHLAND_COM_Command (CWMP_EVENT_CODE_METHOD_PREFIX+100)

void restoreLoggingInterval(void* data);
void notifyCounterChange(void* data);
PANMW_STAT PROJ_DS_Reboot(void);

#endif /* #ifndef KDG_DCF_CFG_H */
