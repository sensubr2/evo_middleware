/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* urcm include files */
#include "urcm.h"

/* project include files */
#include "xdebug_ng.h"
#include "apitype.h"
#include "content_util.h"
#include "ucos.h"

#include "xtvtypes.h"
#include "rcm.h"
#include "x37_rcm.h"
#include "x37_init.h"

/* test utilities include files */
#include "CUnit.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(URCM_CUNIT)
XDEBUG_DEFINE_FILE("ucos_test_cunit", URCM_CUNIT)

#define URCM_CHECK_CONFLICT_SYNCH_1	"[1.1] Check conflict synch live test case without conflict"
#define URCM_CHECK_CONFLICT_SYNCH_2	"[1.2] Check conflict synch live test case with conflict"
#define URCM_CHECK_CONFLICT_3		"[1.3] Check conflict record test case without conflict"
#define URCM_CHECK_CONFLICT_4		"[1.4] Check conflict record test case with conflict"
#define URCM_CHECK_CONFLICT_5		"[1.5] Check conflict remind test case with conflict"
#define URCM_CHECK_CONFLICT_6		"[1.6] Check conflict disk save test case with conflict"
#define URCM_CHECK_CONFLICT_7		"[1.7] Check conflict TBR test case with conflict"
#define URCM_GET_CONFLICT_SETS_8	"[1.8] Get conflict sets tuner predicted test case"
#define URCM_GET_CONFLICT_SETS_9	"[1.9] Get conflict sets tuner predicted start test case"
#define URCM_GET_CONFLICT_SETS_10	"[1.10] Get conflict sets disk save case"
#define URCM_GET_CONFLICT_SETS_11	"[1.11] Get conflict sets live tuner immdiate test case"
#define URCM_GET_CONFLICT_SETS_12	"[1.12] Get conflict sets record tuner immdiate test case"
#define URCM_GET_CONFLICT_SETS_13	"[1.13] Get conflict sets disk immdiate test case"
#define URCM_GET_CONFLICT_ITEMS_14	"[1.14] Get conflict items tuner predicted test case"
#define URCM_GET_CONFLICT_ITEMS_15	"[1.15] Get conflict items live tuner immdiate test case"
#define URCM_GET_CONFLICT_ITEMS_16	"[1.16] Get conflict items record tuner immdiate test case"
#define URCM_RESOLVE_CONFLICT_17	"[1.17] Resolve conflict tuner predicted test case"
#define URCM_RESOLVE_CONFLICT_18	"[1.18] Resolve conflict live tuner immdiate test case"
#define URCM_RESOLVE_CONFLICT_19	"[1.19] Resolve conflict record tuner immdiate test case"
#define URCM_CHECK_CONFLICT_20		"[1.20] Check conflict live test case with conflict"
#define URCM_GET_CONFLICT_ITEMS_21	"[1.21] Get conflict items record tuner immdiate test case with zero items"
#define URCM_RESOLVE_CONFLICT_22	"[1.22] Resolve conflict record tuner immdiate test case with already resolved"
#define URCM_CHECK_CONFLICT_23		"[1.23] Check conflict PDL test case with conflict"

#define URCM_XTV_MODE_TRANSIT_98	"[1.98] Test XTV mode transition for dvr lite"
#define URCM_TEST_DATA_STRUCT_LAST	"[1.99] Test URCM data structures"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
int isToReturnConflict = 0;
int isCallbackRcvd = 0;
int isResolved = 0;

XRCM_NOTIFY_CALLBACK immConflictCallback = NULL;

const XRCM_CONFLICT_HANDLE tuner_imm_conf_hndl = 1234;
const XRCM_CONFLICT_HANDLE disk_imm_conf_hndl = 1235;

XINIT_MODE_BITMASK sys_mode = XINIT_MODE_FULL_PVR;
XINIT_COMMAND_FUNCS	xinit_callback;

static USHORT testIndex = 0;
static ULONG conflictMask = 0;
static URCM_CONFLICT_NOTIFICATION conflictNotification = 0;
static URCM_TARGET target;
static URCM_CONFLICT_INITIATOR gInitiator;
static UBYTE cid[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
static int num_calls = 0;
static int num_call_backs = 0;

 /*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void URCM_TEST_AddSuite_Init(void);
static int PreTest(void);
static int PostTest(void);
static void URCM_TEST_CheckConflictSynch(void);
static void URCM_TEST_CheckConflict(void);
static void URCM_TEST_GetConflictSets(void);
static void URCM_TEST_RegisterImmListener(void);
static void URCM_TEST_SendConflictNote(void);
static void URCM_TEST_GetConflictItems(void);
static void URCM_TEST_ResolveConflict(void);
static void URCM_TEST_DataStruct(void);

#ifdef FEATURE_USB_XTVLITE
static void URCM_TEST_XTVModeTransit(void);
#endif

static URCM_STATUS ImmConfListener(URCM_CONFLICT_INITIATOR *initiator,ULONG conflict_mask,URCM_CONFLICT_NOTIFICATION  conflict_notification );
static URCM_STATUS CheckConflictCallback(URCM_RESPONSE *response,URCM_TARGET_CONFLICT_STATUS *targets,USHORT no_of_targets);
static URCM_STATUS GetConflictSetsCallback(URCM_RESPONSE *response,URCM_CONFLICTED_SET *conflict_sets,USHORT no_of_sets);
static URCM_STATUS GetConflictItemsCallback(URCM_RESPONSE *response,URCM_CONFLICTED_ITEM *conflict_items,USHORT no_of_items);
static URCM_STATUS ResolveConflictCallback(URCM_RESPONSE *response,URCM_CONFLICT_STATUS conflict_status);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo checkConflictSynchTest[] = {
	{"Initialize",URCM_Init},
	{"Check conflict synch",URCM_TEST_CheckConflictSynch},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo checkConflictTest[] = {
	{"Initialize",URCM_Init},
	{"Check conflict",URCM_TEST_CheckConflict},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo getConflictSetsTest[] = {
	{"Initialize",URCM_Init},
	{"Get conflict sets",URCM_TEST_GetConflictSets},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo getConflictSetsLiveImmTest[] = {
	{"Initialize",URCM_Init},
	{"Get conflict sets",URCM_TEST_GetConflictSets},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo getConflictSetsRecImmTest[] = {
	{"Initialize",URCM_Init},
	{"Register imm listener",URCM_TEST_RegisterImmListener},
	{"Send conflict note open ",URCM_TEST_SendConflictNote},
	{"Get conflict sets",URCM_TEST_GetConflictSets},
	{"Send conflict note update",URCM_TEST_SendConflictNote},
	{"Send conflict note resolve",URCM_TEST_SendConflictNote},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo getConflictSetsDiskImmTest[] = {
	{"Initialize",URCM_Init},
	{"Register imm listener",URCM_TEST_RegisterImmListener},
	{"Send conflict note open ",URCM_TEST_SendConflictNote},
	{"Send conflict note resolve",URCM_TEST_SendConflictNote},
	{"Get conflict sets",URCM_TEST_GetConflictSets},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo getConflictItemTest[] = {
	{"Initialize",URCM_Init},
	{"Get conflict items",URCM_TEST_GetConflictItems},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo getConflictItemsLiveImmTest[] = {
	{"Initialize",URCM_Init},
	{"Get conflict items",URCM_TEST_GetConflictItems},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo getConflictItemsRecImmTest[] = {
	{"Initialize",URCM_Init},
	{"Register imm listener",URCM_TEST_RegisterImmListener},
	{"Send conflict note open ",URCM_TEST_SendConflictNote},
	{"Get conflict items",URCM_TEST_GetConflictItems},
	{"Send conflict note update",URCM_TEST_SendConflictNote},
	{"Send conflict note resolve",URCM_TEST_SendConflictNote},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo getConflictItemsRecImmTest1[] = {
	{"Initialize",URCM_Init},
	{"Register imm listener",URCM_TEST_RegisterImmListener},
	{"Send conflict note open ",URCM_TEST_SendConflictNote},
	{"Send conflict note resolve",URCM_TEST_SendConflictNote},
	{"Get conflict items",URCM_TEST_GetConflictItems},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo resolveConflictTest[] = {
	{"Initialize",URCM_Init},
	{"Resolve conflict",URCM_TEST_ResolveConflict},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo resolveConflictLiveImmTest[] = {
	{"Initialize",URCM_Init},
	{"Resolve conflict",URCM_TEST_ResolveConflict},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo resolveConflictRecImmTest[] = {
	{"Initialize",URCM_Init},
	{"Register imm listener",URCM_TEST_RegisterImmListener},
	{"Send conflict note open",URCM_TEST_SendConflictNote},
	{"Resolve conflict",URCM_TEST_ResolveConflict},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo resolveConflictRecImmTest1[] = {
	{"Initialize",URCM_Init},
	{"Register imm listener",URCM_TEST_RegisterImmListener},
	{"Send conflict note open ",URCM_TEST_SendConflictNote},
	{"Send conflict note resolve",URCM_TEST_SendConflictNote},
	{"Resolve conflict",URCM_TEST_ResolveConflict},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

static CU_TestInfo dataStructTest[] = {
	{"Initialize",URCM_Init},
	{"Register imm listener",URCM_TEST_RegisterImmListener},
	{"Test data struct",URCM_TEST_DataStruct},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};

#ifdef FEATURE_USB_XTVLITE
static CU_TestInfo xtvModeTransitTest[] = {
	{"Initialize",URCM_Init},
	{"Resolve conflict",URCM_TEST_XTVModeTransit},
	{"Terminate",URCM_Term},
	CU_TEST_INFO_NULL
};
#endif

static CU_SuiteInfo SuitesArray[] = {
	{URCM_CHECK_CONFLICT_SYNCH_1, PreTest, PostTest, checkConflictSynchTest},
	{URCM_CHECK_CONFLICT_SYNCH_2, PreTest, PostTest, checkConflictSynchTest},
	{URCM_CHECK_CONFLICT_3, PreTest, PostTest, checkConflictTest},
	{URCM_CHECK_CONFLICT_4, PreTest, PostTest, checkConflictTest},
	{URCM_CHECK_CONFLICT_5, PreTest, PostTest, checkConflictTest},
	{URCM_CHECK_CONFLICT_6, PreTest, PostTest, checkConflictTest},
	{URCM_CHECK_CONFLICT_7, PreTest, PostTest, checkConflictTest},
	{URCM_GET_CONFLICT_SETS_8, PreTest, PostTest, getConflictSetsTest},
	{URCM_GET_CONFLICT_SETS_9, PreTest, PostTest, getConflictSetsTest},
	{URCM_GET_CONFLICT_SETS_10, PreTest, PostTest, getConflictSetsTest},
	{URCM_GET_CONFLICT_SETS_11, PreTest, PostTest, getConflictSetsLiveImmTest},
	{URCM_GET_CONFLICT_SETS_12, PreTest, PostTest, getConflictSetsRecImmTest},
	{URCM_GET_CONFLICT_SETS_13, PreTest, PostTest, getConflictSetsDiskImmTest},
	{URCM_GET_CONFLICT_ITEMS_14, PreTest, PostTest, getConflictItemTest},
	{URCM_GET_CONFLICT_ITEMS_15, PreTest, PostTest, getConflictItemsLiveImmTest},
	{URCM_GET_CONFLICT_ITEMS_16, PreTest, PostTest, getConflictItemsRecImmTest},
	{URCM_RESOLVE_CONFLICT_17, PreTest, PostTest, resolveConflictTest},
	{URCM_RESOLVE_CONFLICT_18, PreTest, PostTest, resolveConflictLiveImmTest},
	{URCM_RESOLVE_CONFLICT_19, PreTest, PostTest, resolveConflictRecImmTest},
	{URCM_CHECK_CONFLICT_20, PreTest, PostTest, checkConflictTest},
	{URCM_GET_CONFLICT_ITEMS_21, PreTest, PostTest, getConflictItemsRecImmTest1},
	{URCM_RESOLVE_CONFLICT_22, PreTest, PostTest, resolveConflictRecImmTest1},
	{URCM_CHECK_CONFLICT_23, PreTest, PostTest, checkConflictTest},
#ifdef FEATURE_USB_XTVLITE
	{URCM_XTV_MODE_TRANSIT_98, PreTest, PostTest, xtvModeTransitTest},
#endif
	/*{URCM_TEST_DATA_STRUCT_LAST, PreTest, PostTest, dataStructTest},*/
	CU_SUITE_INFO_NULL
};



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

void main(void)
{	
	XDEBUG_DEFINE_FUNC("main")

	XDEBUG_LOW_REPORT_0(0u,"************Start URCM unit-test*******************");

	/* initialize the CUnit test registry */
	CU_initialize_registry();// == CUE_SUCCESS);

	/* register tests suites */
	URCM_TEST_AddSuite_Init(); 
	
	/* Run all tests using the automated interface */ 
	CU_set_output_filename("./URCM"); //ConfigureOutput(); 
	CU_list_tests_to_file();
	CU_automated_run_tests();
	
	XDEBUG_LOW_REPORT_2(0u,"\n*** %d/%d TEST(S) FAILED ***", CU_get_number_of_tests_failed(), CU_get_number_of_tests_run());
	
	/* End - Cleanup */
 	CU_cleanup_registry();
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static void URCM_TEST_AddSuite_Init(void)
{
	CU_register_suites(SuitesArray); 
}

static int PreTest(void)
{

	XDEBUG_DEFINE_FUNC("PreTest")

	testIndex++;

	XDEBUG_LOW_REPORT_1(0u,"Start of URCM Test: %d",testIndex);

	switch(testIndex)
	{
		case 1:
		case 3:
			isToReturnConflict = 0;
			break;
		
		default:
			isToReturnConflict = 1;
			break;
	}

	return 0;
}

static int PostTest(void)
{

	isToReturnConflict = 0;
	conflictMask = 0;
	isCallbackRcvd = 0;
	immConflictCallback = NULL;
	conflictNotification = 0;
	isResolved = 0;
	
	return 0;
}
static void URCM_TEST_RegisterImmListener(void)
{
	URCM_STATUS stat;
	URCM_RESOLVER_ID resolver_id = URCM_ILLEGAL_RESOLVER_ID;

	stat = URCM_RegisterImmConflictListener(&resolver_id,URCM_CONFLICT_MASK_TUNER_IMMEDIATE|URCM_CONFLICT_MASK_DISK_IMMEDIATE,ImmConfListener);

	CU_ASSERT(stat == URCM_STATUS_OK);
}

static void URCM_TEST_CheckConflictSynch(void)
{
	XDEBUG_DEFINE_FUNC("URCM_TEST_CheckConflictSynch")

	URCM_CONFLICT_INITIATOR init;
	URCM_STATUS stat;
	UBYTE cid[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "LEL";
	URCM_TARGET_CONFLICT_STATUS target_status;
	USHORT num;
	URCM_TARGET target;
	
	init.request_type = URCM_REQUEST_TYPE_LIVE;
	init.content_identifier = cid;
	init.content_identifier_len = 3;
	init.request_info.context_id = 1;
		
	target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
	target.target_identifier_len = 0;
	
	init.target = &target;

	target_status.target = &target;

	stat = URCM_CheckConflictSynch(&init,&target_status,&num);

	CU_ASSERT(stat == URCM_STATUS_OK);
	
	if(1 == testIndex)
	{
		CU_ASSERT(target_status.conflict_mask == 0);
	}
	else if(2 == testIndex)
	{
		CU_ASSERT(target_status.conflict_mask == URCM_CONFLICT_MASK_TUNER_IMMEDIATE);
	}
}

static void URCM_TEST_CheckConflict(void)
{
	XDEBUG_DEFINE_FUNC("URCM_TEST_CheckConflict")

	URCM_CONFLICT_INITIATOR init;
	URCM_STATUS stat;
	UBYTE cid[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "LEL";
	URCM_TARGET target;
	int counter = 20;

	switch(testIndex)
	{
		case 3:
		case 4:
			init.request_type = URCM_REQUEST_TYPE_RECORD;
			break;
			

		case 5:
			init.request_type = URCM_REQUEST_TYPE_REMIND;
			break;
			
		case 6:
			init.request_type = URCM_REQUEST_TYPE_QUOTA_TRANSFER;
			init.request_info.quota_id = 1;
			break;
			
		case 7:
			init.request_type = URCM_REQUEST_TYPE_TBR;
			init.request_info.tbr_info.start_time = 11122;
			init.request_info.tbr_info.duration= 600;
			break;
			
		case 20:
			init.request_type = URCM_REQUEST_TYPE_LIVE;
			init.request_info.context_id = 1;
			break;	
			
		case 23:
			strcpy(cid,"VAC");
			init.request_type = URCM_REQUEST_TYPE_PDL;
			init.request_info.exp_size = 100;
			break;		
			
		default:
			init.request_type = URCM_REQUEST_TYPE_RECORD;
			break;
	}
	
	
	init.content_identifier = cid;
	init.content_identifier_len = 3;
		
	target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
	target.target_identifier_len = 0;
	
	init.target = &target;

	isCallbackRcvd = 0;

	stat = URCM_CheckConflict(&init,CheckConflictCallback,1234);

	CU_ASSERT(stat == URCM_STATUS_OK);

	while ( --counter )
	{
		if (isCallbackRcvd)
			break;
		
		OSTimeDly (200);
	}

	
	CU_ASSERT(isCallbackRcvd);

	switch(testIndex)
	{
		case 3:
			CU_ASSERT(conflictMask == 0);
			break;
			
		case 4:
		case 7:
			CU_ASSERT(conflictMask == (URCM_CONFLICT_MASK_TUNER_PREDICTED | URCM_CONFLICT_MASK_DISK_PREDICTED));
			break;

		case 5:
			CU_ASSERT(conflictMask == (URCM_CONFLICT_MASK_TUNER_PREDICTED | URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME));
			break;
			
		case 6:
			CU_ASSERT(conflictMask == URCM_CONFLICT_MASK_DISK_SAVE);
			break;

		case 20:
			CU_ASSERT(conflictMask == URCM_CONFLICT_MASK_TUNER_IMMEDIATE);
			break;
			
		case 23:
			CU_ASSERT(conflictMask == URCM_CONFLICT_MASK_DISK_PREDICTED);
			break;	
				
		default:
			CU_ASSERT(conflictMask == 0);
			break;
	}

	
}

static URCM_STATUS CheckConflictCallback(URCM_RESPONSE *response,URCM_TARGET_CONFLICT_STATUS *targets,USHORT no_of_targets)
{

	XDEBUG_DEFINE_FUNC("CheckConflictCallback")

	XDEBUG_LOW_REPORT_0(0u,"Called");

	
	CU_ASSERT(response->req_status == URCM_STATUS_OK);

	conflictMask = targets[0].conflict_mask;

	isCallbackRcvd = 1;
	num_call_backs++;

	return 0;
}

static void URCM_TEST_GetConflictSets(void)
{
	XDEBUG_DEFINE_FUNC("URCM_TEST_GetConflictSets")

	URCM_CONFLICT_INITIATOR init;
	URCM_CONFLICT_INITIATOR *pInit;
	URCM_STATUS stat;
	UBYTE cid[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "LEL";
	URCM_TARGET target;
	int conflict;
	int counter = 20;

	pInit = &init; 
	
	switch(testIndex)
	{
		case 8:
			init.request_type = URCM_REQUEST_TYPE_RECORD;
			conflict = URCM_CONFLICT_MASK_TUNER_PREDICTED;
			break;

		case 9:
			init.request_type = URCM_REQUEST_TYPE_REMIND;
			conflict = URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME;
			break;
			
		case 10:
			init.request_type = URCM_REQUEST_TYPE_QUOTA_TRANSFER;
			conflict = URCM_CONFLICT_MASK_DISK_SAVE;
			init.request_info.quota_id = 1;
			break;

		case 11:
			init.request_type = URCM_REQUEST_TYPE_LIVE;
			conflict = URCM_CONFLICT_MASK_TUNER_IMMEDIATE;
			init.request_info.context_id = 1;
			break;
		
		case 12:
		case 13:
				pInit = &gInitiator;
				conflict = conflictMask;
				break;
			
		default:
			init.request_type = URCM_REQUEST_TYPE_RECORD;
			conflict = URCM_CONFLICT_MASK_TUNER_PREDICTED;
			break;
	}
	
	
	init.content_identifier = cid;
	init.content_identifier_len = 3;
		
	target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
	target.target_identifier_len = 0;
	
	init.target = &target;

	isCallbackRcvd = 0;

	stat = URCM_GetConflictSets(pInit,conflict,GetConflictSetsCallback,1234);

	CU_ASSERT(stat == URCM_STATUS_OK);

	while ( --counter )
	{
		if (isCallbackRcvd)
			break;
		
		OSTimeDly (200);
	}

	CU_ASSERT(isCallbackRcvd);

	
}

static URCM_STATUS GetConflictSetsCallback(URCM_RESPONSE *response,URCM_CONFLICTED_SET *conflict_sets,USHORT no_of_sets)
{

	XDEBUG_DEFINE_FUNC("GetConflictSetsCallback")

	XDEBUG_LOW_REPORT_0(0u,"Called");

	
	CU_ASSERT(response->req_status == URCM_STATUS_OK);

	if(testIndex == 13)
	{
		CU_ASSERT(no_of_sets == 0);
	}
	else 
	{
		CU_ASSERT(no_of_sets == 3);
	}
	
	isCallbackRcvd = 1;
	num_call_backs++;

	return 0;
}

static void URCM_TEST_SendConflictNote(void)
{
	XDEBUG_DEFINE_FUNC("URCM_TEST_SendConflictNote")

	URCM_STATUS stat;
	int counter = 20;
	static int notification = E_XRCM_NOTIFY_CONFLICT_OPENED;
	int conf_hndle =0;

	if(testIndex == 13)
		conf_hndle = disk_imm_conf_hndl;
	else 
		conf_hndle = tuner_imm_conf_hndl;

	isCallbackRcvd = 0;

	stat = immConflictCallback(notification,conf_hndle);

	CU_ASSERT(stat == URCM_STATUS_OK);

	while ( --counter )
	{
		if (isCallbackRcvd)
			break;
		
		OSTimeDly (200);
	}

	CU_ASSERT(isCallbackRcvd);

	switch(notification)
	{
		case E_XRCM_NOTIFY_CONFLICT_OPENED:
					
					CU_ASSERT(conflictNotification == URCM_CONFLICT_NOTIFICATION_OPENED);
					break;

		case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
					
					CU_ASSERT(conflictNotification == URCM_CONFLICT_NOTIFICATION_RESOLVED);
					break;

		case E_XRCM_NOTIFY_CONFLICT_UPDATED:
					
					CU_ASSERT(conflictNotification == URCM_CONFLICT_NOTIFICATION_UPDATED);
					break;

		default:
			break;
			
	}

	if(conf_hndle == disk_imm_conf_hndl)
	{
		CU_ASSERT(conflictMask == URCM_CONFLICT_MASK_DISK_IMMEDIATE);
	}
	else 
	{
		CU_ASSERT(conflictMask == URCM_CONFLICT_MASK_TUNER_IMMEDIATE);
	}

	if ((testIndex == 12)||(testIndex == 16))
	{
		if (notification == E_XRCM_NOTIFY_CONFLICT_OPENED)
			notification = E_XRCM_NOTIFY_CONFLICT_UPDATED;
		else if(notification == E_XRCM_NOTIFY_CONFLICT_UPDATED)
			notification = E_XRCM_NOTIFY_CONFLICT_RESOLVED;
		else
			notification = E_XRCM_NOTIFY_CONFLICT_OPENED;
	}

	if((testIndex == 13) || (testIndex == 21)||(testIndex == 22))
	{
		if (notification == E_XRCM_NOTIFY_CONFLICT_OPENED)
			notification = E_XRCM_NOTIFY_CONFLICT_RESOLVED;
		else
			notification = E_XRCM_NOTIFY_CONFLICT_OPENED;
	}
	
}

static URCM_STATUS ImmConfListener(URCM_CONFLICT_INITIATOR *initiator,ULONG conflict_mask,URCM_CONFLICT_NOTIFICATION  conflict_notification )
{

	XDEBUG_DEFINE_FUNC("ImmConfListener")

	XDEBUG_LOW_REPORT_0(0u,"Called");

	memcpy((void*)cid,initiator->content_identifier,initiator->content_identifier_len);

	gInitiator.content_identifier = cid;

	gInitiator.content_identifier_len = initiator->content_identifier_len;

	gInitiator.request_type = initiator->request_type;

	target.target_identifier_len = initiator->target->target_identifier_len;

	target.target_type= initiator->target->target_type;

	gInitiator.target = &target;
	
	conflictMask = conflict_mask;
	
	conflictNotification = conflict_notification;

	isCallbackRcvd = 1;
	num_call_backs++;

	return 0;
}

static void URCM_TEST_GetConflictItems(void)
{
	XDEBUG_DEFINE_FUNC("URCM_TEST_GetConflictItems")

	URCM_CONFLICT_INITIATOR init;
	URCM_CONFLICT_INITIATOR *pInit;
	URCM_STATUS stat;
	UBYTE cid[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "LEL";
	URCM_TARGET target;
	int conflict;
	int counter = 20;

	pInit = &init; 
	
	switch(testIndex)
	{
		case 14:
			init.request_type = URCM_REQUEST_TYPE_RECORD;
			conflict = URCM_CONFLICT_MASK_TUNER_PREDICTED;
			break;

		case 15:
			init.request_type = URCM_REQUEST_TYPE_LIVE;
			conflict = URCM_CONFLICT_MASK_TUNER_IMMEDIATE;
			init.request_info.context_id = 1;
			break;
		
		case 16:
		case 21:
				pInit = &gInitiator;
				conflict = conflictMask;
				break;
			
		default:
			init.request_type = URCM_REQUEST_TYPE_RECORD;
			conflict = URCM_CONFLICT_MASK_TUNER_PREDICTED;
			break;
	}
	
	
	init.content_identifier = cid;
	init.content_identifier_len = 3;
		
	target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
	target.target_identifier_len = 0;
	
	init.target = &target;

	isCallbackRcvd = 0;

	stat = URCM_GetConflictItems(pInit,conflict,GetConflictItemsCallback,1234);

	CU_ASSERT(stat == URCM_STATUS_OK);

	while ( --counter )
	{
		if (isCallbackRcvd)
			break;
		
		OSTimeDly (200);
	}

	CU_ASSERT(isCallbackRcvd);

	
}

static URCM_STATUS GetConflictItemsCallback(URCM_RESPONSE *response,URCM_CONFLICTED_ITEM *conflict_items,USHORT no_of_items)
{

	XDEBUG_DEFINE_FUNC("GetConflictItemsCallback")

	XDEBUG_LOW_REPORT_0(0u,"Called");

	
	CU_ASSERT(response->req_status == URCM_STATUS_OK);

	if(testIndex == 21)
	{
		CU_ASSERT(no_of_items == 0);
	}
	else 
	{
		CU_ASSERT(no_of_items == 4);
	}
	
	isCallbackRcvd = 1;
	num_call_backs++;
	
	return 0;
}

static void URCM_TEST_ResolveConflict(void)
{
	XDEBUG_DEFINE_FUNC("URCM_TEST_ResolveConflict")

	URCM_CONFLICT_INITIATOR init;
	URCM_CONFLICT_INITIATOR *pInit;
	URCM_STATUS stat;
	UBYTE cid[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "LEL";
	URCM_TARGET target;
	int conflict;
	int counter = 20;
	URCM_CONFLICTED_SET set;
	URCM_CONFLICTED_ITEM items[3];
	UBYTE content_ids[3][MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
		
	pInit = &init; 
	
	switch(testIndex)
	{
		case 17:
			isResolved = 0;
			init.request_type = URCM_REQUEST_TYPE_RECORD;
			conflict = URCM_CONFLICT_MASK_TUNER_PREDICTED;
			break;

		case 18:
			isResolved = 1;
			init.request_type = URCM_REQUEST_TYPE_LIVE;
			conflict = URCM_CONFLICT_MASK_TUNER_IMMEDIATE;
			init.request_info.context_id = 1;
			break;
		
		case 19:
		case 22:
				isResolved = 1;
				pInit = &gInitiator;
				conflict = conflictMask;
				break;
			
		default:
			isResolved = 0;
			init.request_type = URCM_REQUEST_TYPE_RECORD;
			conflict = URCM_CONFLICT_MASK_TUNER_PREDICTED;
			break;
	}
	
	
	init.content_identifier = cid;
	init.content_identifier_len = 3;
		
	target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
	target.target_identifier_len = 0;
	
	init.target = &target;
		
	strcpy(content_ids[0],"LEL");
	strcpy(content_ids[1],"PEP");
	strcpy(content_ids[2],"PEP");

	items[0].content_identifier = content_ids[0];
	items[0].content_identifier_len = 3;
	items[0].item_type = URCM_REQUEST_TYPE_LIVE;

	items[1].content_identifier = content_ids[1];
	items[1].content_identifier_len = 3;
	items[1].item_type = URCM_REQUEST_TYPE_RECORD;

	items[2].content_identifier = content_ids[2];
	items[2].content_identifier_len = 3;
	items[2].item_type = URCM_REQUEST_TYPE_REMIND;
	
	set.target = &target;
	set.conflict_items = items;
	set.no_of_items = 3;
	
	isCallbackRcvd = 0;

	stat = URCM_ResolveConflict(pInit,conflict,&set,1,ResolveConflictCallback,1234);

	CU_ASSERT(stat == URCM_STATUS_OK);

	while ( --counter )
	{
		if (isCallbackRcvd)
			break;
		
		OSTimeDly (200);
	}

	CU_ASSERT(isCallbackRcvd);

	
}

static URCM_STATUS ResolveConflictCallback(URCM_RESPONSE *response,URCM_CONFLICT_STATUS conflict_status)
{

	XDEBUG_DEFINE_FUNC("ResolveConflictCallback")

	XDEBUG_LOW_REPORT_0(0u,"Called");

	
	CU_ASSERT(response->req_status == URCM_STATUS_OK);

	switch(testIndex)
	{
		case 17:
			CU_ASSERT(conflict_status == URCM_CONFLICT_STATUS_NOT_RESOLVED);
			break;

		case 18:
			CU_ASSERT(conflict_status == URCM_CONFLICT_STATUS_ALREADY_RESOLVED);
			break;
			
		case 19:
			CU_ASSERT(conflict_status == URCM_CONFLICT_STATUS_RESOLVED);
			break;
			
		case 22:
			CU_ASSERT(conflict_status == URCM_CONFLICT_STATUS_ALREADY_RESOLVED);
			break;
			

		default:
			CU_ASSERT(conflict_status == URCM_CONFLICT_STATUS_NOT_RESOLVED);
			break;
	}

	isCallbackRcvd = 1;
	num_call_backs++;

	return 0;
}

#ifdef FEATURE_USB_XTVLITE
static void URCM_TEST_XTVModeTransit(void)
{
	URCM_STATUS stat;

	stat = URCM_XWrap_ValidateRequest(URCM_REQUEST_TYPE_RECORD);

	CU_ASSERT(stat == URCM_STATUS_OK);

	stat = (URCM_STATUS)xinit_callback.entering_mode_func(XINIT_MODE_LIVE_ONLY,0);

	OSTimeDly (200);
	
	stat = URCM_XWrap_ValidateRequest(URCM_REQUEST_TYPE_RECORD);

	CU_ASSERT(stat != URCM_STATUS_OK);

	stat = (URCM_STATUS)xinit_callback.entering_mode_func(XINIT_MODE_FULL_PVR,0);

	OSTimeDly (200);

	stat = URCM_XWrap_ValidateRequest(URCM_REQUEST_TYPE_RECORD);

	CU_ASSERT(stat == URCM_STATUS_OK);
	
}
#endif

static void URCM_TEST_DataStruct(void)
{
	XDEBUG_DEFINE_FUNC("URCM_TEST_DataStruct")

	URCM_CONFLICT_INITIATOR init;
	URCM_STATUS stat;
	UBYTE cid[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "LEL";
	URCM_TARGET target;
	URCM_CONFLICTED_SET set;
	URCM_CONFLICTED_ITEM items[3];
	UBYTE content_ids[3][MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
	int i;
	int counter = 20;

	
	init.content_identifier = cid;
	init.content_identifier_len = 3;	
	target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
	target.target_identifier_len = 0;	
	init.target = &target;

	strcpy(content_ids[0],"LEL");
	strcpy(content_ids[1],"PEP");
	strcpy(content_ids[2],"PEP");

	items[0].content_identifier = content_ids[0];
	items[0].content_identifier_len = 3;
	items[0].item_type = URCM_REQUEST_TYPE_LIVE;

	items[1].content_identifier = content_ids[1];
	items[1].content_identifier_len = 3;
	items[1].item_type = URCM_REQUEST_TYPE_RECORD;

	items[2].content_identifier = content_ids[2];
	items[2].content_identifier_len = 3;
	items[2].item_type = URCM_REQUEST_TYPE_REMIND;
	
	set.target = &target;
	set.conflict_items = items;
	set.no_of_items = 3;

	init.request_type = URCM_REQUEST_TYPE_RECORD;	

	num_calls = 0;
	num_call_backs = 0;

	for(i=0;i<2;i++)
	{
		stat = immConflictCallback(E_XRCM_NOTIFY_CONFLICT_OPENED,1234+i);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;
	}

	for(i=0;i<2;i++)
	{
		stat = URCM_CheckConflict(&init,CheckConflictCallback,100);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;
		
		stat = URCM_GetConflictSets(&init,URCM_CONFLICT_MASK_TUNER_PREDICTED,GetConflictSetsCallback,1234);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;

		stat = URCM_GetConflictItems(&init,URCM_CONFLICT_MASK_TUNER_PREDICTED,GetConflictItemsCallback,1234);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;
		
		stat = URCM_ResolveConflict(&init,URCM_CONFLICT_MASK_TUNER_PREDICTED,&set,1,ResolveConflictCallback,1234);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;
	}

	
	init.request_type = URCM_REQUEST_TYPE_LIVE;

	for(i=0;i<3;i++)
	{
	
		init.request_info.context_id = i+10;
		stat = URCM_CheckConflict(&init,CheckConflictCallback,200);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;

		init.request_info.context_id = i+10;
		stat = URCM_GetConflictSets(&init,URCM_CONFLICT_MASK_TUNER_IMMEDIATE,GetConflictSetsCallback,1234);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;

		init.request_info.context_id = i+20;
		stat = URCM_GetConflictItems(&init,URCM_CONFLICT_MASK_TUNER_IMMEDIATE,GetConflictItemsCallback,1234);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;
		
		init.request_info.context_id = i+20;
		stat = URCM_ResolveConflict(&init,URCM_CONFLICT_MASK_TUNER_IMMEDIATE,&set,1,ResolveConflictCallback,1234);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;

	}

	while ( --counter )
	{
		if (num_calls == num_call_backs)
			break;
		
		OSTimeDly (200);
	}

	CU_ASSERT(num_calls == num_call_backs);

	
	num_calls = 0;
	num_call_backs = 0;

	for(i=0;i<2;i++)
	{
		stat = immConflictCallback(E_XRCM_NOTIFY_CONFLICT_RESOLVED,1234+i);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;

		init.request_info.context_id = i+30;
		stat = URCM_CheckConflict(&init,CheckConflictCallback,200);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;

		stat = immConflictCallback(E_XRCM_NOTIFY_CONFLICT_OPENED,1234+i);
		CU_ASSERT(stat == URCM_STATUS_OK);
		num_calls++;
	}

	counter = 10;
	
	while ( --counter )
	{
		if (num_calls == num_call_backs)
			break;
		
		OSTimeDly (200);
	}

	CU_ASSERT(num_calls == num_call_backs);

}

