/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
   

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif


/* project include files */
#include "xtvfsapi.h"
#include "xtvser_common.h"
#include "xtvhd.h"
#include "xtvhdtests.h"
#include "alarm.h"
#include "SMARTSupport.h"
#include "test_auxiliaries.h"
//#include "TestXtvfs.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int	s_wait_flag[2];		/* Array of 2 for 2 disks */
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
void testCB(char* 	ppart_id,	int		test_id,void	*outParams)
{
	int int_drive_letter = 0;

	int_drive_letter = (int) (pc_byte2upper(ppart_id[0]) - 'A');
	CU_ASSERT_FATAL(int_drive_letter<2);

	printf(" \nXTVFS:: testCB: ppart_id = %s, test_id = %d, outParams = 0x%x, int_drive_letter=%d\n", 
				ppart_id, test_id, int_drive_letter);
	
	s_wait_flag[int_drive_letter] = 1;
}

void asyncAbortTestCB(char* 	ppart_id,	int		test_id,int	*pres)
{
	int int_drive_letter = 0;

	int_drive_letter = (int) (pc_byte2upper(ppart_id[0]) - 'A');
	CU_ASSERT_FATAL(int_drive_letter<2);

	printf(" \nXTVFS:: Abort Async CB: ppart_id = %s, test_id = %d, res = 0x%x, int_drive_letter=%d\n", 
				ppart_id, test_id, *pres, int_drive_letter);
	
	s_wait_flag[int_drive_letter] = 1;
}



#ifndef MOR_TEST
/*===========================================================================*/
/* Windows support  */
void sleep(int sec)
{
	X_NDS_OS_Time_Delay(sec * X_NDS_OS_Time_Tick_Per_Sec());
}
#endif
/*===========================================================================*/
XBOOL DefaultEmulationDispatcher(XMSG *msg);

static void alarm_callback(ALARM_REL *DST_timer)
{
  printf("in alarm_callback\n");
}

static void alarm_two_callback(ALARM_REL *DST_timer)
{
  printf("in alarm_two_callback\n");
}

/**
 @brief   Run a Disk Self Test on the hard drive.
 		  For the PC/MOR environment only.
 @return  Always 1
 @ingroup General_Tests
*/
int DSTExecutionTest(void)
{
  	unsigned long i ; 
	ALARM_REL test_alarm;
	ALARM_REL test_alarm2;
	XSTATUS stat;
	int	res;
	XTIME time_test;
	XHddTest_ShortTestResult testRes;
	int		ppartno = 0;
	char	ppath[] = "a:/";
	
	s_wait_flag[ppartno] = 0;		
	i = 0;

	GMS_Init(); 
	for (i=0; i < 2 ; i++) {
		sleep(1) ; 
	}
	GMS_RegisterDispatcherFunc(DefaultEmulationDispatcher); 
	for (i=0; i < 2 ; i++) {
		sleep(1) ; 
	}
	ALARM_Init(); 
	for (i=0; i < 2 ; i++) {
		sleep(1) ; 
	}
	printf("DST Test Started!\n"); 
	testRes.Size = sizeof(XHddTest_ShortTestResult);
	
	printf("\nsend async DST command\n");
	stat = XTVFS_TestExecuteOnDisk (ppath, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	while (s_wait_flag[ppartno] == 0) {
		sleep(2);
	}
	sleep(2);
	printf("\nsend async DST command and test async abort\n");
	s_wait_flag[ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (ppath, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	stat =  XTVFS_TestAbortAsynch(ppath, XHDDTEST_SHORT_DST_INTERRUPTIVE, &res,  (XTVFS_TestAbortCallback)(asyncAbortTestCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	while (s_wait_flag[ppartno] == 0) {
		printf("\nwaiting for async abort\n");
		sleep(2);
	}
	sleep(2);
	printf("\nsend async DST command and test abort\n");
	s_wait_flag[ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (ppath, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	stat = XTVFS_TestAbort(ppath, &res);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	while (s_wait_flag[ppartno] == 0) {
		printf("\nwaiting for abort\n");
		sleep(2);
	}
	sleep(2);
	printf("\nsend async DST command + emulate timeout\n");
	s_wait_flag[ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (ppath, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	SMARTSupport_test_time_out(5, 0);	/* set timeout value to trigger on regular operation */
	while (s_wait_flag[ppartno] == 0) {
		sleep(2);
	}
	printf("\n++++++++++++++++++++++++++++++\n");
	printf(  "+  DST command test finished +\n");
	printf(  "++++++++++++++++++++++++++++++\n");
  return 1 ; 
}
/**
 @brief  Same as DST_ExecutionTest but for multi disk environment.
 		  For the PC/MOR environment only.
 @return  Always 1
 @ingroup General_Tests
*/
int DSTExecutionMultiDisksTest(void)
{
	unsigned long i ; 
	ALARM_REL test_alarm;
	ALARM_REL test_alarm2;
	XSTATUS stat;
	XTVFSSTATUS status;
	int	res;
	XTIME time_test;
	XHddTest_ShortTestResult testRes;
	char	internal_path[] = "a:/";
	char	external_path[] = "b:/";
	int		internal_ppartno = 0, exterrnal_ppartno = 1;
	char *		DeviceName2;	
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	i = 0;

	GMS_Init(); 
	for (i=0; i < 2 ; i++) {
		sleep(1) ; 
	}
	GMS_RegisterDispatcherFunc(DefaultEmulationDispatcher); 
	for (i=0; i < 2 ; i++) {
		sleep(1) ; 
	}
	ALARM_Init(); 
	for (i=0; i < 2 ; i++) {
		sleep(1) ; 
	}
	
	/* Bind & mount the external disk */
	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();	
	status = XTVFS_Bind(DeviceName2,DeviceName2,"b:",-1); 
	CU_ASSERT(XTVFS_SUCCEED == status) ; 
	status = XTVFS_Mount("b:"); 
	CU_ASSERT(XTVFS_SUCCEED == status) ; 

	printf("DST Test Started!\n"); 
	testRes.Size = sizeof(XHddTest_ShortTestResult);
	printf("\n1. send async DST command to A and B in parallel:\n");
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	/* wait for both disk to finish */
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		sleep(2);
	}
	sleep(2);
	printf("\n2. send async DST command and test async abort\n");
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	stat =  XTVFS_TestAbortAsynch(internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, &res,  (XTVFS_TestAbortCallback)(asyncAbortTestCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat =  XTVFS_TestAbortAsynch(external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, &res,  (XTVFS_TestAbortCallback)(asyncAbortTestCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		printf("\nwaiting for async abort\n");
		sleep(2);
	}
	sleep(2);
	printf("\n3. send async DST command and test abort\n");
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	stat = XTVFS_TestAbort(internal_path, &res);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestAbort(external_path, &res);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		printf("\nwaiting for abort\n");
		sleep(2);
	}
	sleep(2);
	printf("\n4. send async DST command + emulate timeout\n");
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	SMARTSupport_test_time_out(5, 0);	/* set timeout value to trigger on regular operation */
	SMARTSupport_test_time_out(5, 1);	/* set timeout value to trigger on regular operation */
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		sleep(2);
	}
	sleep(2);
	/* Combine different actions on both disks */
	/*-----------------------------------------*/
	printf("\n5. send async DST command to A and B in parallel and then test async abort to B:\n");
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	sleep(2);
	stat =  XTVFS_TestAbortAsynch(external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, &res,  (XTVFS_TestAbortCallback)(asyncAbortTestCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	/* wait for both disk to finish */
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		sleep(2);
	}
	sleep(2);
	
	printf("\n6. send async DST command to A and B in parallel and then test sync abort to B:\n");
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	sleep(2);
	stat = XTVFS_TestAbort(external_path, &res);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	/* wait for both disk to finish */
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		sleep(2);
	}
	sleep(2);
	printf("\n7. send async DST command to A and B in parallel and then test async abort to A: and test sync abort to B:\n");
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	sleep(2);
	stat =  XTVFS_TestAbortAsynch(internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, &res,  (XTVFS_TestAbortCallback)(asyncAbortTestCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestAbort(external_path, &res);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	/* wait for both disk to finish */
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		sleep(2);
	}
	sleep(2);
	printf("\n8. send async DST command to A and B in parallel + emulate timeout on B:\n");
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	sleep(2);
	SMARTSupport_test_time_out(5, 1);	/* set timeout value to trigger on regular operation */
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	/* wait for both disk to finish */
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		sleep(2);
	}
	sleep(2);
	printf("\n9. send async DST command to A and B in parallel and then test async abort to A: and emulate timeout on B:\n");
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	sleep(2);
	stat =  XTVFS_TestAbortAsynch(internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, &res,  (XTVFS_TestAbortCallback)(asyncAbortTestCB));
	CU_ASSERT(stat == XTVFS_SUCCEED);
	SMARTSupport_test_time_out(5, 1);	/* set timeout value to trigger on regular operation */
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	/* wait for both disk to finish */
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		sleep(2);
	}
	sleep(2);
	printf("\n10. send async DST command to A and B in parallel and then test sync abort to A: and emulate timeout on B:\n");
	s_wait_flag[internal_ppartno] = 0;
	s_wait_flag[exterrnal_ppartno] = 0;
	sleep(2);
	stat = XTVFS_TestExecuteOnDisk (internal_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	stat = XTVFS_TestExecuteOnDisk (external_path, XHDDTEST_SHORT_DST_INTERRUPTIVE, NULL, &testRes, (XTVFS_TestCallback)(testCB));
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	sleep(2);
	stat = XTVFS_TestAbort(internal_path, &res);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	SMARTSupport_test_time_out(5, 1);	/* set timeout value to trigger on regular operation */
	CU_ASSERT(stat == XTVFS_SUCCEED);
	sleep(2);
	/* wait for both disk to finish */
	while (s_wait_flag[internal_ppartno] == 0 | s_wait_flag[exterrnal_ppartno] == 0) {
		sleep(2);
	}
	sleep(2);
	printf("\n++++++++++++++++++++++++++++++\n");
	printf(  "+  DST command test finished +\n");
	printf(  "++++++++++++++++++++++++++++++\n");
		
  return 1 ; 
}

