/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include "usb_helper_tst_common.h"

int main (int argc, char **argv) {
	if (argc>2 || (argc==2 && strcmp(argv[1], "-i")!=0)){
		USBH_TST_INFO(("ERROR: Usage: usb_helper_tst_process [-i]"));
		return -1;
	}
 
	/* initialize the CUnit test registry */
	if (CUE_SUCCESS != CU_initialize_registry())
		return CU_get_error();

	if (argc<=1){
		/* Automaticly run all tests using the basic interface */
		USBH_TST_INFO(("Automated CUNIT run...\n"));

		/* register the automatic tests */
		USB_HELPER_TEST_addSuite_0("Basic functionality - Automatic", 4, 0,1,2,4);

        CU_basic_set_mode(CU_BRM_VERBOSE);
        CU_basic_run_tests();
        CU_basic_show_failures(CU_get_failure_list());
	}
	else {
		USBH_TST_INFO(("Interactive CUNIT run...\n"));

		/* register all the tests suites */
		USB_HELPER_TEST_addSuite_0("Basic functionality - Manual", 5, 0,1,2,3,4);

        CU_basic_set_mode(CU_BRM_VERBOSE);
        CU_basic_run_tests();
        CU_basic_show_failures(CU_get_failure_list());

		/* use the console interface */
        //CU_console_run_tests();

        /* Run all tests using the curses interface */
        //CU_curses_run_tests();
	}

	/* Clean up registry and return */
	CU_cleanup_registry();
	return CU_get_error();
}
