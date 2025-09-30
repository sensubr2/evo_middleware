/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Stub implementation of SNMP platform abstraction
	Created		: 03/03/2010
******************************************************************************/
#ifndef _PANORAMA_

#include "snmp_platf_abs.h"
#include "util_trace.h"

/**
 * @brief Operations to be executed before sending a trap
 */
void 	snmp_platf_pre_trap_ops		(int trap_type){
	;
}

/**
 * @brief Operations to be executed after sending a trap
 */
void 	snmp_platf_post_trap_ops	(int trap_type){
	;
}

/**
 * @brief Operations to be executed before parsing config file
 */
void	snmp_platf_pre_conf_file_parse		(){
	;
}

/**
 * @brief Operations to be executed after parsing config file
 */
void snmp_platf_post_conf_file_parse () {
	;
}

/**
 * @brief
 */
int snmp_platf_set_threshold (int param_id, int index, char op, int threshold_val){
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "[STUB] Set threshold : "
			"param: %d, index: %d, op: %d, value: %d", param_id, index, op, threshold_val);
	return 0;
}

/**
 *
 */
void snmp_platf_set_threshold_interval(int interval){
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "[STUB] Set threshold interval to %d", interval);
}

int	snmp_platf_is_trap_allowed(int trap_type)
{
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "[STUB] snmp_platf_is_trap_allowedl returns 1");
	return 1;
}

#endif // _PANORAMA_
