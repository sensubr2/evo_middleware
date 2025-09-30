/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP trap agent main file
	Created		: 20/01/2010
******************************************************************************/
#ifdef _TEST_

#include <stdio.h>
#include <string.h>
#include "snmp_main.h"
#include "snmp_pack_struct.h"
#include "snmp_conf.h"
#include "snmp_data_m.h"
#include "snmp_time.h"
#include "util_trace.h"
#include "snmp_sec.h"
#include "snmp_init.h"
#include "util_rnd.h"
#include "util_sock.h"


#ifdef _PANORAMA_

#include "stub_panorama.h"
#include "rpa_man.h"

int main(){

	SNMP_RPA_Init();
	//SNMP_RPA_NotifyConReq(NULL);

	return 0;
}
#endif // _PANORAMA_


#ifdef _SIMULATOR_



int main(){
	int 	i;
	char	tmp		[256];

	TRACE(TRACE_INFO, __FILE__, __LINE__, "%s", "SNMP agent running");
	/*
	sock_get_1st_host_addr_by_name	("www.nds.com", S_TCP, "80", tmp);
	printf("IP = %s \n", tmp);
	*/
	if (snmp_init() != 0){
		return -1;
	}
	for(i=0 ; ; i++){
		send_traps();
		if (i%3 == 0){
			snmp_conf_parse_file();
			//dump_param_threshold_tab();
		}
	}
	return 0;
}

#endif // _SIMULATOR_


#endif // _TEST_

