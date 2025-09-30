/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP agent time utilities
	Created		: 23/01/2010
******************************************************************************/
#include <unistd.h>
#include <stdio.h>
#include <time.h>
#include "snmp_pack_struct.h"
#include "snmp_conf.h"
#include "utils.h"
#include "util_trace.h"

static time_t 	s_time_last_trap = 0;

/**
 * @brief Checks if minimum time between 2 traps has elapsed
 * @return true if trap can be sent, 0 otherwise
 */
int snmp_time_allow_trap(){
	time_t curr_time = PANOS_TIME_GetTime();

	TRACE(TRACE_INFO, __FILE__, __LINE__, "curr_time=%d last_trap=%d diff=%d min_diff=%d",
		curr_time, s_time_last_trap, curr_time - s_time_last_trap, snmp_conf_get_min_trap_interval());

	if ( (curr_time - s_time_last_trap) > snmp_conf_get_min_trap_interval()){
		s_time_last_trap = curr_time;
		return TRUE;
	}
	return FALSE;
}

#ifdef _SIMULATOR_

/**
 * @brief Used for testing
 */
void send_traps(){
	snmp_struct_send_trap(TRAP_PERIODIC);
	sleep(3);
}

#endif // _SIMULATOR_
