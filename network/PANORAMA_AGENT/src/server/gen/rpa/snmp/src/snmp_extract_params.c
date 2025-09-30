/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP extract parameters from device
	Created		: 20/01/2010
******************************************************************************/
#include <string.h>
#include <stdio.h>
#include "snmp_pack_struct.h"
#include "snmp_platf_abs.h"
#include "snmp_data_m.h"
#include "snmp_main.h"
#include "util_trace.h"

/**
 * Fake values used for testing
 */
char* param_stub_val_tab[] = {
	"test",		//1.1
	"test",
	"test",
	"test",
	"test",		//1.5
	"test",
	"test",
	"test",
	"test",
	"test",		//1.10
	"test",
	"test",
	"test",
	"test",
	"test",		//1.15
	"test",
	"test",
	"test",
	"test",
	"test",		//2.1
	"123",
	"test",
	"test",
	"test",		//2.5
	"123",
	"123",
	"123",
	"123",
	"123",		//2.10
	"123",
	"123",
	"123",
	"123",
	"123",		//2.15
	"123",
	"123",
	"123",
	"123",
	"123",		//2.20
	"123",
	"123",
	"123",
	"123",
	"123",		//2.25
	"123",
	"123",
	"123",		//3.1
	"123",
	"123",
	"123",
	"123",		//3.5
	"123",
	"123",
	"123",
	"123",
	"123",		//3.10
	"123",
	"123",
	"123",
	"123",
	"123",		//3.15
	"123",
	"123",
	"123",
	"123",
	"123",		//3.20
	"123",
	"123",
	"123",
	"123",
	"123",		//3.25
	"123",
	"123",
	"123",
	"123",
	"123",		//3.30
	"123",
	"123",
	"123",
	"123",
	"123",		//3.35
	"123",
	"123",
	"123",
	"123",
	"123",		//3.40
	"123"
};

/******************************************************************************
 * Public functions
 *****************************************************************************/

/**
 * @brief Extracts parameters from underlying platform
 * @note Populates the SNMP packet structure
 */
void snmp_extract_params(int trap_type){
	int 	oid_tlv_index 	= snmp_struct_get_first_param_index();
	int 	param_stub_id 	= 0;
	char	buf [SNMP_TLV_VALUE_MAX_SIZE+1];
	int		rc;

	while(oid_tlv_index != -1){
		if((trap_type == TRAP_BOOT) && !snmp_data_m_param_in_boot_trap(param_stub_id))
		{
			TRACE(TRACE_DEBUG, __FILE__, __LINE__, "param=%u is excluded from boot trap",
				snmp_data_m_oid_get_param_id(param_stub_id));
			rc = 1;
		}
		else
		{
			rc = snmp_platf_get_param_value (param_stub_id, buf, SNMP_TLV_VALUE_MAX_SIZE);
		}
		if (rc != 0){
			snmp_struct_deactivate_varbind(oid_tlv_index);
		}
		else{
			snmp_struct_set_oid_value (oid_tlv_index, snmp_data_m_get_data_type(param_stub_id), buf);
		}
		oid_tlv_index = snmp_struct_get_next_param_index(oid_tlv_index);
		param_stub_id++;
	}
}

/**
 * @brief Extracts one parameter (stub)
 * @param [in] param_id parameter identifier
 * @param [out] buf buffer to store the parameter's value
 * @param [in] buf_size effective (excluding nul termination) maximum size of dest buffer
 * @return 0 if value extracted successfully, -1 otherwise
 */
int sim_get_param_value(int param_id, char* buf, size_t buf_max_size){
	//start test
	if (strcmp(param_stub_val_tab[param_id], "not_avalable") == 0){
		return -1;
	}
	//end test
	strncpy(buf, param_stub_val_tab[param_id], buf_max_size);
	return 0;
}

/******************************************************************************
 * Private functions
 *****************************************************************************/

#ifndef _PANORAMA_

/**
 * Wrapper
 */
int snmp_platf_get_param_value(int param_id, char* buf, size_t buf_max_size){
	return sim_get_param_value(param_id, buf, buf_max_size);
}

#endif // _PANORAMA_
