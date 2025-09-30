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

#include "hotplug_helper_tst_common.h"
#include "nds/xhotplug.h"
#include <poll.h>
#include <sched.h>

int main (int argc, char **argv) {

	int fd = 0;
	int res = 0;
	struct pollfd fds[2]; 
	XHotplugEvent hotplug_event;
	char devName[NDS_MAX_DEV_LENGTH];

	if (argc == 2)
		res = xhotplug_initialise(atoi(argv[1]));
	else
		res = xhotplug_initialise(0);

	fd = xhotplug_open_event_queue();

	res = xhotplug_subscribe_events(fd,/* XHOTPLUG_EVENT_DEVICE_PLUGGED |*/ XHOTPLUG_EVENT_DEVICE_UNPLUGGED);
	
	fds[0].fd = STDIN_FILENO;
	fds[0].events = POLLIN;	
	
	fds[1].fd = fd;
	fds[1].events = POLLIN;

	while (1){
		printf("HOTPLUG TEST: waiting for device notification. Press anykey to terminate test\n");
		//select (fd+1,&fdSet,NULL,NULL,NULL);
		poll(fds, 2, -1);
		
		if (fds[0].revents != 0){
			break;
		}
		hotplug_event.device.name = devName;
		hotplug_event.device.length = NDS_MAX_DEV_LENGTH;
		res = xhotplug_get_event(fd,&hotplug_event);

		if (res == -1){
			printf("HOTPLUG TEST: xhotplug_get_event returned error: %d\n",res);
		}
		else{
			printf("HOTPLUG TEST: got device:0x%x ,event:0x%x, name:%s, length=%d\n",
																	hotplug_event.device_type,
																	hotplug_event.event,
																	hotplug_event.device.name,
																	hotplug_event.device.length);
		}
	}
	xhotplug_close_event_queue(fd);
	xhotplug_terminate();
	
	return 0;
	//if (argc>2 || (argc==2 && strcmp(argv[1], "-i")!=0)){
	//	HOTPLUGH_TST_INFO(("ERROR: Usage: hotplug_helper_tst_process [-i]"));
	//	return -1;
	//}
 //
	///* initialize the CUnit test registry */
	//if (CUE_SUCCESS != CU_initialize_registry())
	//	return CU_get_error();

	//CU_set_output_filename("~/tmp");
	//if (argc<=1){
	//	/* Automaticly run all tests using the basic interface */
	//	HOTPLUGH_TST_INFO(("Automated CUNIT run...\n"));

	//	/* register the automatic tests */
	//	HOTPLUG_HELPER_TEST_addSuite_0("Basic functionality - Automatic", ALL_SUITE_TESTS);

 //       CU_automated_run_tests();
	//}
	//else {
	//	HOTPLUGH_TST_INFO(("Interactive CUNIT run...\n"));

	//	/* register all the tests suites */
	//	HOTPLUG_HELPER_TEST_addSuite_0("Basic functionality - Manual", ALL_SUITE_TESTS);

	//	/* use the console interface */
 //       //CU_console_run_tests();

 //       /* Run all tests using the curses interface */
 //       //CU_curses_run_tests();
	//}

	///* Clean up registry and return */
	//CU_cleanup_registry();
	//return CU_get_error();
}
