/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP agent init functionality
	Created		: 03/03/2010
******************************************************************************/
#include "snmp_init.h"
#include "snmp_conf.h"
#include "snmp_data_m.h"
#include "snmp_pack_struct.h"

/******************************************************************************
 * Public functions
 *****************************************************************************/

/**
 * @brief Initializes the agent
 */
int snmp_init(){
	snmp_data_m_init();
	if(snmp_conf_parse_file()){
		return -1;
	}
	if (snmp_struct_init() != 0) return -1;
	return 0;
}

