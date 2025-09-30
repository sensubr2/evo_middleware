#include <CUnit.h>
#ifdef CUNIT_USE_BASIC
#include "Basic.h"
#else   /* CUNIT_USE_BASIC */
#include "Automated.h"
#endif  /* CUNIT_USE_BASIC */


#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <ucos.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman.h"

#include "vwsd.h"
#include "vwsd_common.h"
#include "vwsd_init.h"
#include <fcntl.h>
#include <unistd.h>
#include <nds/xnet.h>

#define VWSD_MAX_PAYLOAD_SIZE       (255)

void testcase1(void);
void testcase2(void);
void testcase3(void);
void testcase4(void);
void testcase5(void);
void testcase6(void);
void testcase7(void);
void testcase8(void);
void testcase9(void);
void testcase10(void);

int initVWSDSuite(void);
int termVWSDSuite(void);



CU_TestInfo vwsd_test_suites[] = {
		{"\n 01 - VWSD - Test Create Service\n", testcase1},
		{"\n 02 - VWSD - Test Start Service\n", testcase2},
		{"\n 03 - VWSD - Test Stop Service\n", testcase3},
		{"\n 04 - VWSD - Test setting video scape URL\n", testcase4},
		{"\n 05 - VWSD - TEST STOP STATE HADNLER  - VWSD_EV_CREATE_SERVICE event in stop state.\n", testcase5},
		{"\n 06 - VWSD - TEST RUNNING STATE HADNLER	- VWSD_EV_CREATE_SERVICE event in Running state\n", testcase6},
		{"\n 07 - VWSD - TEST STOP STATE HADNLER  - VWSD_EV_CREATE_SERVICE event in stop state, SSM UPNP in error statee\n", testcase7},
		{"\n 08 - VWSD - TEST RUNNING STATE HADNLER  - VWSD_EV_CREATE_SERVICE event in running state, SSM UPNP in error state\n", testcase8},
		{"\n 09 - VWSD - TEST RUNNING STATE HADNLER  - VWSD_EV_START_SERVICE event in running state, SSM UPNP in error state\n", testcase9},
		{"\n 10 - VWSD - TEST RUNNING STATE HADNLER  - VWSD_EV_STOP_SERVICE event in running state, SSM UPNP in error state\n", testcase10},
        CU_TEST_INFO_NULL
    };

CU_SuiteInfo * get_vwsd_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[VWSD : Basic]", initVWSDSuite, termVWSDSuite, vwsd_test_suites};
    return &this_suit_info;
}

SYSTEM_STATUS testCreateService(void)
{
	SYSTEM_STATUS ret_status = 0;
	ret_status = VWSD_HandleCreateService();
	CU_ASSERT_EQUAL(ret_status,VWSD_SERVICE_STATUS_OK); 
	return ret_status;
}


SYSTEM_STATUS testStartService(void)
{
	SYSTEM_STATUS ret_status = 0;
	ret_status = VWSD_StartService();
	CU_ASSERT_EQUAL(ret_status,VWSD_SERVICE_STATUS_OK); 
	return ret_status;
}

SYSTEM_STATUS testStopService(void)
{
	SYSTEM_STATUS ret_status = 0;
	ret_status = VWSD_StopService();
	CU_ASSERT_EQUAL(ret_status,VWSD_SERVICE_STATUS_OK);
	return ret_status;
}

int testcaseSetVideoscapeUrl(void)
{
	SYSTEM_STATUS ret_status = 0;
	
	ret_status = VWSD_API_SetVideoScapeURL();
	CU_ASSERT_EQUAL(ret_status,VWSD_API_STATUS_OK);
	return ret_status;
}

VWSD_STATUS testStateHandler(VWSDState rstate, VWSD_Events rEvents, void *event_payload, uint32_t pLen)
{
	VWSD_STATUS ret_status = 0;
	if (rstate == VWSD_STATE_STOPPED)
	{
		ret_status = Test_StopStateHandler(rEvents,event_payload,pLen);
	}
	else if (rstate == VWSD_STATE_RUNNING)
	{
		ret_status = Test_RunningStateHandler(rEvents,event_payload,pLen);
	}	
	return ret_status;
}


void testcase1(void)
{
	/*Simple create service*/
	VWSD_STATUS ret_status = VWSD_SERVICE_STATUS_NOT_OK;
	ret_status = testCreateService();
	CU_ASSERT_EQUAL(ret_status, VWSD_SERVICE_STATUS_OK)
	return;
}

void testcase2(void)
{
	/*Simple start service*/
	VWSD_STATUS ret_status = VWSD_SERVICE_STATUS_NOT_OK;
	ret_status = testStartService();
	CU_ASSERT_EQUAL(ret_status, VWSD_SERVICE_STATUS_OK)
	return;
}

void testcase3(void)
{
	/*Simple stop service*/
	
	VWSD_STATUS ret_status = VWSD_SERVICE_STATUS_NOT_OK;
	ret_status = testStopService();
	CU_ASSERT_EQUAL(ret_status, VWSD_SERVICE_STATUS_OK)
	return;	
}

void testcase4(void)
{
	/*SET video scape URL to ssmupnp*/
	SYSTEM_STATUS ret_status = VWSD_API_STATUS_NOT_OK;
	ret_status = testcaseSetVideoscapeUrl();
	CU_ASSERT_EQUAL(ret_status, VWSD_API_STATUS_OK)
	return;		
		
}

void testcase5(void)
{
	/*TEST STOP STATE HADNLER  - VWSD_EV_CREATE_SERVICE event in stop state. */
	setReturnStatus(SSM_STATUS_OK);
	CU_ASSERT_EQUAL(VWSD_TASK_STATUS_OK , testStateHandler(VWSD_STATE_STOPPED,VWSD_EV_CREATE_SERVICE,NULL,0));
}

void testcase6(void)
{
	/*TEST RUNNING STATE HADNLER  - VWSD_EV_CREATE_SERVICE event in Running state. */
	setReturnStatus(SSM_STATUS_OK);
	CU_ASSERT_EQUAL(VWSD_TASK_STATUS_NOT_OK , testStateHandler(VWSD_STATE_RUNNING,VWSD_EV_CREATE_SERVICE,NULL,0));
}


void testcase7(void)
{
	/*TEST STOP STATE HADNLER  - VWSD_EV_CREATE_SERVICE event in stop state, SSM UPNP in error state */
	setReturnStatus(SSM_UPNP_STATUS_ERROR);
	CU_ASSERT_EQUAL(VWSD_TASK_STATUS_NOT_OK , testStateHandler(VWSD_STATE_STOPPED,VWSD_EV_CREATE_SERVICE,NULL,0));
}

void testcase8(void)
{
	/*TEST RUNNING STATE HADNLER  - VWSD_EV_CREATE_SERVICE event in running state, SSM UPNP in error state */
	char         event_payload[VWSD_MAX_PAYLOAD_SIZE];
	uint32_t     payload_size = VWSD_MAX_PAYLOAD_SIZE;
	setReturnStatus(SSM_UPNP_STATUS_ERROR);
	CU_ASSERT_EQUAL(VWSD_TASK_STATUS_NOT_OK , testStateHandler(VWSD_STATE_RUNNING,VWSD_EV_CREATE_SERVICE,&event_payload,payload_size));
}

void testcase9(void)
{
	/*TEST RUNNING STATE HADNLER  - VWSD_EV_START_SERVICE event in running state, SSM UPNP in error state */
	char              event_payload[VWSD_MAX_PAYLOAD_SIZE];
	uint32_t          payload_size = VWSD_MAX_PAYLOAD_SIZE;	
	
	setReturnStatus(SSM_UPNP_STATUS_ERROR);
	CU_ASSERT_EQUAL(VWSD_TASK_STATUS_NOT_OK , testStateHandler(VWSD_STATE_RUNNING,VWSD_EV_START_SERVICE,&event_payload,payload_size));
}

void testcase10(void)
{
	/*TEST RUNNING STATE HADNLER  - VWSD_EV_STOP_SERVICE event in running state, SSM UPNP in error state */
	char              event_payload[VWSD_MAX_PAYLOAD_SIZE];
	uint32_t          payload_size = VWSD_MAX_PAYLOAD_SIZE;	
	setReturnStatus(SSM_UPNP_STATUS_ERROR);
	CU_ASSERT_EQUAL(VWSD_TASK_STATUS_OK , testStateHandler(VWSD_STATE_RUNNING,VWSD_EV_STOP_SERVICE,&event_payload,payload_size));
}


int initVWSDSuite(void)
{
    
	int ret = 0;

	printf("initVWSDSuite\r\n");
	CMCF_Mutex_Init();

	VWSD_API_RunLevelRequest(VWSD_RUN_LEVEL_START,0);
	printf("VWSD_RUN_LEVEL_START done\n");
	VWSD_API_RunLevelRequest(VWSD_RUN_LEVEL_INITIALISE,0);
	printf("VWSD_RUN_LEVEL_INIT done\n");
	VWSD_API_RunLevelRequest(VWSD_RUN_LEVEL_PREPARE,0);
	printf("VWSD_RUN_LEVEL_PREPARE done\n");
	VWSD_API_RunLevelRequest(VWSD_RUN_LEVEL_ACTIVE,0);
	printf("VWSD_RUN_LEVEL_ACTIVE done\n");   
    return 0;
}


int termVWSDSuite(void)
{
	 VWSD_CMC_Terminate();

     return 0;
}

