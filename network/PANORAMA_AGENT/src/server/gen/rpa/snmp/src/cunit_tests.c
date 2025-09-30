/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: CUnit tests
	Created		: 22/02/2010
******************************************************************************/
#ifdef _TEST_

#include <stdio.h>
#include "CUnit/Basic.h"
#include "CUnit/Console.h"
#include "CUnit/Automated.h"
#include "CUnit/CUCurses.h"   /* only on systems having curses */
#include "snmp_conf.h"
#include "util_str.h"
#include "util_net.h"
#include "ber.h"
#include "snmp_sec.h"
#include "snmp_data_m.h"
#include "snmp_pack_struct.h"

int 	init_suite_snmp_conf			(void) { return 0; }
int 	clean_suite_snmp_conf			(void) { return 0; }
int 	init_suite_snmp_pack_struct		(void) { return 0; }
int 	clean_suite_snmp_pack_struct	(void) { return 0; }
int 	init_suite_util_str				(void) { return 0; }
int 	clean_suite_util_str			(void) { return 0; }
int 	init_suite_util_net				(void) { return 0; }
int 	clean_suite_util_net			(void) { return 0; }
int 	init_suite_ber					(void) { return 0; }
int 	clean_suite_ber					(void) { return 0; }
int 	init_suite_sec					(void) { return 0; }
int 	clean_suite_sec					(void) { return 0; }
int 	init_suite_oid					(void) { return 0; }
int 	clean_suite_oid					(void) { return 0; }

/**
 *
 */
int main()
{
	//TESTS
	CU_TestInfo 	snmp_conf_tests[] = {
		{"split_param_and_index", 	test_split_to_param_name_and_index	},
		{"handle_threshold_op", 	test_handle_threshold_op  			},
		{"snmp_conf_parse_line",	test_snmp_conf_parse_line			},
		{"handle_setting",			test_handle_setting					},
		CU_TEST_INFO_NULL
	};

	CU_TestInfo 	snmp_pack_struct_tests[] = {
		{"init_dest_dns", 	test_init_dest_dns 	},
		{"init_dest_ip", 	test_init_dest_ip 	},
		CU_TEST_INFO_NULL
	};

	CU_TestInfo 	util_str_tests[] = {
		{"str_extract_word_from_string", 	test_str_extract_word_from_string	},
		{"str_set_typed_value",				test_str_set_typed_value			},
		{"str_itoa",						test_str_itoa						},
		CU_TEST_INFO_NULL
	};

	CU_TestInfo 	util_net_tests[] = {
		{"net_conv_str_to_bytes", 			test_net_conv_str_to_bytes			},
		{"net_conv_int_to_bytes_var_size", 	test_net_conv_int_to_bytes_var_size	},
		{"net_conv_int_to_bytes_fix_size", 	test_net_conv_int_to_bytes_fix_size	},
		{"net_conv_bytes_to_int", 			test_net_conv_bytes_to_int			},
		CU_TEST_INFO_NULL
	};


	CU_TestInfo 	ber_tests[] = {
		{"ber_encode_oid_item", 	test_ber_encode_oid_item	},
		{"ber_encode_oid",			test_ber_encode_oid			},
		{"ber_encode_int",			test_ber_encode_int			},
		CU_TEST_INFO_NULL
	};

	CU_TestInfo 	sec_tests[] = {
		{"get_session_key", 		test_get_session_key	},
		{"encrypt_aes",				test_encrypt_aes		},
		{"pub_encrypt_rsa",			test_pub_encrypt_rsa	},
		{"sec_secure_packet", 		test_sec_secure_packet	},
		CU_TEST_INFO_NULL
	};

	CU_TestInfo 	oid_tests[] = {
		{"oid_get_param_index", 	test_oid_get_param_index},
		CU_TEST_INFO_NULL
	};


	//SUITES
	CU_SuiteInfo 	suites[] = {
		{"snmp_conf", 			init_suite_snmp_conf, 			clean_suite_snmp_conf, 			snmp_conf_tests			},
		{"snmp_pack_struct", 	init_suite_snmp_pack_struct, 	clean_suite_snmp_pack_struct, 	snmp_pack_struct_tests	},
		{"util_str", 			init_suite_util_str, 			clean_suite_util_str, 			util_str_tests			},
		{"util_net", 			init_suite_util_net, 			clean_suite_util_net, 			util_net_tests			},
		{"ber", 				init_suite_ber, 				clean_suite_ber, 				ber_tests				},
		{"sec", 				init_suite_sec, 				clean_suite_sec, 				sec_tests				},
		{"oid", 				init_suite_oid, 				clean_suite_oid, 				oid_tests				},
		CU_SUITE_INFO_NULL
	};

	/* initialize the CUnit test registry */
	if (CUE_SUCCESS != CU_initialize_registry()){
		return CU_get_error();
	}

	if (CUE_SUCCESS != CU_register_suites(suites)) {
		CU_cleanup_registry();
		return CU_get_error();
	}


   /* Run all tests using the curses interface */
   /* (only on systems having curses) */
   CU_curses_run_tests();

   /* Clean up registry and return */
   CU_cleanup_registry();
   return CU_get_error();
}

#endif //_TEST_
