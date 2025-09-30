/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP platform abstraction
	Created		: 03/03/2010
******************************************************************************/
#ifndef _SNMP_PLATF_ABS_H_
#define _SNMP_PLATF_ABS_H_

#include <stdlib.h>

void 	snmp_platf_pre_trap_ops				();
void 	snmp_platf_post_trap_ops			();
void	snmp_platf_pre_conf_file_parse		();
void 	snmp_platf_post_conf_file_parse 	();
int 	snmp_platf_set_threshold			(int param_id, int index, char op, int threshold_val);
void 	snmp_extract_params					(int trap_type);
int 	snmp_platf_get_param_value			(int param_id, char* buf, size_t buf_max_size);
void 	snmp_platf_set_threshold_interval	(int interval);
int		snmp_platf_is_trap_allowed			(int trap_type);

#endif /* _SNMP_PLATF_ABS_H_ */
