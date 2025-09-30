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

#ifndef EVOLUTION_DCF_CFG_H
#define EVOLUTION_DCF_CFG_H

#include "dcf.h"
#include "pan_db.h"

#define VIRTUAL_PARAM_U_VOD_TOTAL_FAILURES			  ((PAN_PARAM)(7U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ)))
#define VIRTUAL_PARAM_B_VOD_FAILURE_THRESHOLD_CROSSED   ((PAN_PARAM)(8U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ)))
#define VIRTUAL_PARAM_U_VOD_FAILURE_THRESHOLD		   ((PAN_PARAM)(9U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ)))
#define VIRTUAL_PARAM_S_PRODUCT_CLASS				   ((PAN_PARAM)(10U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ)))
#define VIRTUAL_PARAM_S_DEVICE_SUMMARY				  ((PAN_PARAM)(11U | DCF_DS_ID_2_PAN_PARAM(DCF_DS_ID_PROJ)))
/*explicit conversions added in order to avoid MISRA warnings*/

#define X_NDS_COM_RESET_EVENT (CWMP_EVENT_CODE_METHOD_PREFIX+100)
#define X_NDS_COM_UNEXPECTED_SHUTDOWN_EVENT (CWMP_EVENT_CODE_METHOD_PREFIX+101)

#endif /* #ifndef EVOLUTION_DCF_CFG_H */
