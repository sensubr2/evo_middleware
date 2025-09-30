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
#include <nds/xhotplug.h>
#include <poll.h>

static void hotplugHelperTest0_0(void);
static void hotplugHelperTest0_1(void);
static void hotplugHelperTest0_99(void);

static int hotplugHelperTestSuiteInit_0(void);
static int hotplugHelperTestSuiteCleanup_0(void);

static uint32_t numDevices = 0;

static const CU_TestInfo hotplugHelperTestSuiteTestsArray_0[] = {
	{ "[0.0] xhotplug_initialise", hotplugHelperTest0_0 },
	
	{ "[0.1] xhotplug_initialise: waiting for deive plug-in and plug-out notifications  ", hotplugHelperTest0_1 },

	{ "[0.99] xhotplug_terminate", hotplugHelperTest0_99 }
};

static void hotplugHelperTest0_0(void){
	CU_ASSERT_FATAL(xhotplug_initialise(5)==0);
}
static void hotplugHelperTest0_1(void){

	int fd = 0;
	struct pollfd fds[2]; 
	XHotplugEvent hotplug_event;
	char devName[NDS_MAX_DEV_LENGTH];

	HOTPLUGH_TST_INFO(("hotplugHelperTest0_1: started"));
	fd = xhotplug_open_event_queue();
	CU_ASSERT_FATAL(fd >=0);
	
	CU_ASSERT_FATAL( xhotplug_subscribe_events(fd, XHOTPLUG_EVENT_DEVICE_PLUGGED | XHOTPLUG_EVENT_DEVICE_UNPLUGGED) == 0 );
	
	fds[0].fd = STDIN_FILENO;
	fds[0].events = POLLIN;	
	
	fds[1].fd = fd;
	fds[1].events = POLLIN;

	while (1){
		HOTPLUGH_TST_INFO(("waiting for device notification."));
		HOTPLUGH_TST_INFO(("Press anykey to terminate current test"));
		//select (fd+1,&fdSet,NULL,NULL,NULL);
		poll(fds, 2, -1);
		
		if (fds[0].revents != 0){
			HOTPLUGH_TST_INFO(("terminating current test"));
			break;
		}

		HOTPLUGH_TST_INFO(("got device notification"));
		hotplug_event.device.name = devName;
		hotplug_event.device.length = NDS_MAX_DEV_LENGTH;
		
		CU_ASSERT_FATAL( xhotplug_get_event(fd,&hotplug_event) == 0 );
		HOTPLUGH_TST_INFO(("HOTPLUG TEST: got device:0x%x ,event:0x%x, name:%s, length=%d",
															hotplug_event.device_type,
																	hotplug_event.event,
																	hotplug_event.device.name,
																	hotplug_event.device.length));
	}
	xhotplug_close_event_queue(fd);

	HOTPLUGH_TST_INFO(("hotplugHelperTest0_1: ended"));
}


static void hotplugHelperTest0_99(void){
	xhotplug_terminate();
}




static int hotplugHelperTestSuiteInit_0(void){
	return 0; /* SUCCESS */
}
static int hotplugHelperTestSuiteCleanup_0(void){
	return 0; /* SUCCESS */
}

void HOTPLUG_HELPER_TEST_addSuite_0(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, hotplugHelperTestSuiteInit_0, hotplugHelperTestSuiteCleanup_0); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(hotplugHelperTestSuiteTestsArray_0)/sizeof(hotplugHelperTestSuiteTestsArray_0[0])); i++){
            CU_add_test(pSuite, hotplugHelperTestSuiteTestsArray_0[i].pName, hotplugHelperTestSuiteTestsArray_0[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, hotplugHelperTestSuiteTestsArray_0[testNumber].pName, hotplugHelperTestSuiteTestsArray_0[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}
