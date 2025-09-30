/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP Panorama stub
	Created		: 02/03/2010
******************************************************************************/
#ifdef _PANORAMA_STUB_

#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "stub_panorama.h"
#include "pan_api.h"
#include "snmp_main.h"
#include "snmp_data_m.h"
#include "snmp_os_abs.h"
#include "snmp_extract_params.h"
#include "util_trace.h"
#include "utils.h"
#include "ber.h"

/**
 *
 */
SYSTEM_STATUS 	PAN_MT_DelayedCallByRef	(PAN_MT_CB cb, void *data, uint32_t delayMs, PAN_MT_DELAY_H *pDelayH){
	sleep(delayMs/1000/60);
	return cb();
}

/**
 *
 */
SYSTEM_STATUS 	PAN_MT_DelayedCallCancel	(PAN_MT_DELAY_H delayH){
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "Aborting delayed call with id %d", delayH);
	return 0;
}

/**
 *
 */
SYSTEM_STATUS 	PAN_TRAP_New	(PAN_TRAP_CB cb, PAN_TRAP_H *pTrapH){
	TRACE(TRACE_INFO, __FILE__, __LINE__, "Created new Panorama trap with id %d", *pTrapH);
	return 0;
}

/**
 *
 */
SYSTEM_STATUS 	PAN_TRAP_Delete		(PAN_TRAP_H trapH){
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "Deleted Panorama trap with id %d", trapH);
	return 0;
}

/**
 *
 */
SYSTEM_STATUS 	PAN_TRAP_AddThresholdConstraint(PAN_TRAP_H 			trapH,
												PAN_PARAM 			param,
												int32_t 			instanceIndexes[],
												PAN_TRAP_RELATION 	relation,
												PAN_PARAM_VAL* 		pThresholdVal){
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "Added threshold for param id = %d, with op=%d and value=%d", param, relation, pThresholdVal->uint32);
	return 0;
}

/**
 *
 */
SYSTEM_STATUS 	DCF_GetParamVal		(PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal){
	int 	rc;
	char	buf[SNMP_TLV_VALUE_MAX_SIZE+1];
	char 	data_type;

	if ( (rc = sim_get_param_value(param, buf, SNMP_TLV_VALUE_MAX_SIZE)) != 0){
		return -1;
	}
	data_type = snmp_data_m_get_data_type(param);
	switch(data_type){
		case BER_INTEGER :
			pParamVal->int32 = atoi(buf);
			break;
		case BER_OCTET_STR :
			strcpy(pParamVal->string, buf);
			break;
		default:
			TRACE(TRACE_WARN, __FILE__, __LINE__, "Received parameter with unrecognized data type. Ignoring");
			return -1;
	}
	return 0;
}

/**
 *
 */
PAN_STAT	PAN_CONF_SetDefaultPullInterval (uint32_t secs){
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "Set threshold interval to %d", secs);
	return 0;
}

/**
 *
 */
void * MEMMAN_API_AllocStatic (uint32_t size){
	return malloc(size);
}

/**
 *
 */
SYSTEM_STATUS MEMMAN_API_FreeStatic (void * ptr){
	free(ptr);
	return 0;
}

#endif // _PANORAMA_STUB_
