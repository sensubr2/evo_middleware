/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

*/
/*****************************************************************************\
  \Implementation details: 

    Project:		XTV 
	Module:			XTVFS
	File:			SMARTSupport.c
	Author:			Danny Shavit
	Date:			11/10/2009
 
	Description:	Low level HD interface Linux User space implementation
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>


/* project include files */
#include "xtvtypes.h"
#include "xtvfs.h"
#include "xtvdisk.h"
#include "xtvhd.h"
#include "xtvfs_xdebug.h"
#include "xtvhdtests.h"
#include "xtvfs_ATA_Wrapper_low.h"
#include "xtvser_common.h"
#include "alarm.h"
#include "xtvfstask.h"
#include "msd_internal.h"
#include "SMARTSupport.h"
#include "xporting.h"
#include "inout.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("SMARTSupport.c",XFS)

#ifndef NULL
#define NULL 0
#endif

typedef enum _DST_STATE {
	E_DST_STATE_UNDEF = 0,
	E_DST_STATE_IDLE,
	E_DST_STATE_IN_PROGRESS,
	E_DST_STATE_ABORTING,
	E_DST_STATE_LAST
} DST_STATE;

typedef enum _DST_EVENT {
	E_DST_EVENT_UNDEF = 0,
	E_DST_EVENT_EXEC_TEST_CMD,
	E_DST_EVENT_ABORT_CMD,
	E_DST_EVENT_ABORT_ASYNC_CMD,
	E_DST_EVENT_TIMER_MSG,
	E_DST_EVENT_ABORT_MSG,
	E_DST_EVENT_LAST
} DST_EVENT;

typedef enum _DST_TIMER {
	E_DST_TIMER_UNDEF = 0,
	E_DST_TIMER_NOT_READY,
	E_DST_TIMER_READY,
	E_DST_TIMER_TIMEOUT,
	E_DST_TIMER_ERROR,
	E_DST_TIMER_LAST
} DST_TIMER;


/* Value used for self test execution status byte (byte 363) */
#define DST_EXECUTION_STATUS_COMPLETED_NO_ERROR 0
#define DST_EXECUTION_STATUS_ABORTED 1
#define DST_EXECUTION_STATUS_RESET 2
#define DST_EXECUTION_STATUS_IN_PROGRESS 0xf

/* timer for the DST status check operation */
#define DST_STATUS_CHECK_INTERVAL		5000
#define DST_STATUS_CHECK_INTERVAL_SEC 	(DST_STATUS_CHECK_INTERVAL/1000)
#define DST_STATUS_CHECK_TIMEOUT_SEC 	180
#define DST_STATUS_CHECK_TIMEOUT 		(DST_STATUS_CHECK_TIMEOUT_SEC/DST_STATUS_CHECK_INTERVAL_SEC)

/*! @brief Structure to carry DST test parameters
 */
typedef struct DST_object_
{
	int	ppartno;			/*!< @brief identify the HDD being tested, to be used in callback */
	int test_id;			/*!< @brief identify the test being executed, to be used in callback
								test are definded by XHddTest_TestType  enum*/
	ALARM_REL DST_timer;	/*!< @brief timer object to be used for check DST status alarm */
	int DST_current_state;	/*!< @brief states are defined by DST_STATE enum */
	XHddLowTestCallback callback;		/*!< @brief callback address to be used upon end of asynchronous DST execution */
	XHddLowTestAbortCallback abortCallback;		/*!< @brief callback address to be used upon end of asynchronous DST termination */
	void *outParams;		/*!< @brief output parameter structure pointer be used upon end of asynchronous DST execution */
	int timeout_count;		/*!< @brief conter used to count the number of timer alarm occurances. 
									When count raech DST_STATUS_CHECK_TIMEOUT, then timeout occured */
} DST_object;  

typedef struct DST_params_
{
	int	ppartno;			/*!< @brief identify the HDD being tested, to be used in callback */
	int test_id;			/*!< @brief identify the test being executed, to be used in callback
								test are definded by XHddTest_TestType  enum*/
	XHddLowTestCallback callback;		/*!< @brief callback address to be used upon end of asynchronous DST execution */
	XHddLowTestAbortCallback abortCallback;		/*!< @brief callback address to be used upon end of asynchronous DST termination */
	void *outParams;		/*!< @brief output parameter structure pointer be used upon end of asynchronous DST execution */
} DST_params;  


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static DST_object s_current_DST[MAX_NUM_PHYS_PARTS];
static int s_DST_object_initialized = 0;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static XSTATUS DST_Fsm(DST_object *pDSTObject, int DST_current_event, DST_params *params);

static void TriggerDSTStatusCheck(ALARM_REL *DST_timer);

/*****************************************************************************\
  \Functions
\*****************************************************************************/

static void DSTObjectInit(DST_object *pDST_object)
{
	int i = 0;

	/* We do initialization in critical section to avoid from DST of other disk to 
       run without (or in the middle) initialization. */	
	X_NDS_OS_Enter_Critical();
	if (!s_DST_object_initialized){
		for (i=0; i<MAX_NUM_PHYS_PARTS; i++){
			s_current_DST[i].ppartno = i;
			s_current_DST[i].DST_current_state = E_DST_STATE_IDLE;
		}
		s_DST_object_initialized = 1;
	}
	X_NDS_OS_Exit_Critical();	
}

XTVFSSTATUS  XHddLowTestExecuteOnDiskPassThrough (
		int				ppartno,
		int					test,
		void				*inParams,
		void				*outParams,
		XHddLowTestCallback	callback
		)
{
	DST_params params;
	XSTATUS status = X_ERROR;

 	XDEBUG_DEFINE_FUNC(XHddLowTestExecuteOnDiskPassThrough);

	XDEBUG_LOW_REPORT_3(0u,"Enter: test = %d, inParams = 0x%p, outParams = 0x%p\n",
						test, inParams, outParams);
	
	/* defualt size for error code */
	XERR_CHECK_RAISE(outParams!=NULL,status,XSTATUS_PARAM_ERROR);
	switch (test)
	{
		case XHDDTEST_TESTS_SUPPORTED:
			/* report the supportted tests */
			XDEBUG_ASSERT(XHDDTEST_END_FIELD_OFFSET(XHddTest_SupportedTests, SupportedTest) <= (((XHddTest_SupportedTests *)outParams)->Size));
			((XHddTest_SupportedTests *)outParams)->Size = XHDDTEST_END_FIELD_OFFSET(XHddTest_SupportedTests, SupportedTest);
			((XHddTest_SupportedTests *)outParams)->ResultCode = XHDDTEST_TEST_NO_ERROR;
			((XHddTest_SupportedTests *)outParams)->SupportedTest = XHDDTEST_TESTS_SUPPORTED |
				/* XHDDTEST_SHORT_TEST |*/ XHDDTEST_SHORT_DST_INTERRUPTIVE;
		break;
		case XHDDTEST_SHORT_DST_INTERRUPTIVE:
			/* perfrom asynchronous DST */
			XDEBUG_ASSERT(XHDDTEST_END_FIELD_OFFSET(XHddTest_ShortTestResult, Interpretation) <= (((XHddTest_ShortTestResult *)outParams)->Size));
			XERR_CHECK_RAISE(callback!=NULL,status,XSTATUS_PARAM_ERROR);
			/* start the test */
			params.ppartno = ppartno;
			params.outParams = outParams;  /* to be used for callback */
			params.callback = callback;
			params.test_id = test;
			status = DST_Fsm(&s_current_DST[ppartno], E_DST_EVENT_EXEC_TEST_CMD, &params);
			XERR_GO_P(status, XSTATUS_OK);
		break;
		default:
			/* test not supportted */
			 XERR_RAISE(status, XSTATUS_PARAM_ERROR);
		break;
	}
	status = XSTATUS_OK; 
XDEBUG_EXIT_POINT

	XDEBUG_LOW_REPORT_1(0u,"Exit: status = %d\n", status);
	return status;
}

XTVFSSTATUS  XHddLowTestAbortPassThrough(
		int					ppartno,	/* in, The number of  partition on the disk that should be checked */
		int						*result		/* out, result code, XHddTest_AbortResult */
		)
{
	DST_params params;
	XSTATUS status=X_ERROR;

 	XDEBUG_DEFINE_FUNC(XHddLowTestAbortPassThrough);

	XDEBUG_LOW_REPORT_1(0u,"Enter: result=%p\n",result);

	XERR_CHECK_RAISE(result!=NULL,status,XSTATUS_PARAM_ERROR);
	params.ppartno = ppartno;
	status = DST_Fsm(&s_current_DST[ppartno], E_DST_EVENT_ABORT_CMD, &params);
	XERR_GO_P(status, XSTATUS_OK);
	*result = XHDDTEST_ABORTED;

	status = XSTATUS_OK; 
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"Exit: status=%d \n", status);
	if (status == XSTATUS_IN_USE) {
		*result = XHDDTEST_ABORT_IN_PROCESS;
	}
	else if (status != XSTATUS_OK) {
		*result = XHDDTEST_NOT_ABORTED;
	}
	return status;
}


XTVFSSTATUS XHddLowTestAbortAsynchPassThrough(
		int					ppartno,	/* in, The number of  partition on the disk that should be checked */
		int						test_id,	/* in, test ID, XHddTest_TestType */
		int						*abortResult,/* in, pointer received from XTVFS_TestAbortAsynch, filled with the abort result 
								                 (i.e. one of the values of XHddTest_AbortResult) */
		XHddLowTestAbortCallback callback    /* function to be called on abort end */
		)
{
	DST_params params;
	XSTATUS status=X_ERROR;

 	XDEBUG_DEFINE_FUNC(XHddLowTestAbortAsynchPassThrough);

	XDEBUG_LOW_REPORT_3(0u,"Enter: test=%d, abortResult=%p, callback=%p\n", test_id, abortResult, callback);

	XERR_CHECK_RAISE(abortResult!=NULL,status,XSTATUS_PARAM_ERROR);
	XERR_CHECK_RAISE(callback!=NULL,status,XSTATUS_PARAM_ERROR);
	params.ppartno = ppartno;
	params.abortCallback = callback;
	status = DST_Fsm(&s_current_DST[ppartno], E_DST_EVENT_ABORT_ASYNC_CMD, &params);
	XERR_GO_P(status, XSTATUS_OK);
	*abortResult = XHDDTEST_ABORTED;

	status = XSTATUS_OK; 
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"Exit: status=%d \n", status);
	if (status == XSTATUS_IN_USE) {
		*abortResult = XHDDTEST_ABORT_ERROR;
	}
	else if (status != XSTATUS_OK) {
		*abortResult = XHDDTEST_NOT_ABORTED;
	}
	return status;
}



/*===========================================================================*/


/*===========================================================================*/
static void HandleTimerMsg(void* data) 
/*!<
  \Description: Creates a trigger for a random seek message 
    \Parameters:  

  \Returns: XSTATUS the status of the opertion 
\*---------------------------------------------------------------------------*/
{
	int ppartno = *(int*)data;
	
	DST_Fsm(&s_current_DST[ppartno], E_DST_EVENT_TIMER_MSG, NULL);
}

static void HandleAbortMsg(void* data)
/*!<
  \Description: Creates a trigger for a random seek message 
    \Parameters:  

  \Returns: XSTATUS the status of the opertion 
\*---------------------------------------------------------------------------*/
{
	int ppartno = *(int*)data;

	DST_Fsm(&s_current_DST[ppartno], E_DST_EVENT_ABORT_MSG, NULL);
}

static XSTATUS ScheduleDSTStatusCheck(DST_object * pDST_obj)
{
	XSTATUS status;

	/* CancelTimer */
	ALARM_ClearREL(&pDST_obj->DST_timer);
	pDST_obj->DST_timer.milli = DST_STATUS_CHECK_INTERVAL;
	pDST_obj->DST_timer.repeat = XFALSE;
	pDST_obj->DST_timer.timer_proc = (ALARM_REL_PROC)TriggerDSTStatusCheck;
	pDST_obj->DST_timer.userdata = &(pDST_obj->ppartno);
	status = ALARM_SetREL(&pDST_obj->DST_timer);
	return status;
}


/*===========================================================================*/
static void TriggerDSTStatusCheck(ALARM_REL *DST_timer) 
/*!<
  \Description: Creates a trigger for a random seek message 
    \Parameters:  
  \- RS_timer		in , a timer 

  \Returns: XSTATUS the status of the opertion 
\*---------------------------------------------------------------------------*/
{
	/* pass to XTVFS_TASK_CallMe: the callback function, the callback data, the size of the data and the containerID.
	userdata holds the ppartno which is used as data to the callback and also as the containerID for XTVFS_TASK_CallMe*/
	XTVFS_TASK_CallMe((XTVFS_TASK_CALLBACK_FUNC)HandleTimerMsg, DST_timer->userdata, sizeof(int), *(int*)(DST_timer->userdata));
}

/*===========================================================================*/
static XSTATUS GetDSTStatus(int *pres, int ppartno)
/*!<
  \Description: sends a message that can be processed by the deletion task, of
				type random seek  
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;
	XTVFSSTATUS status2;
	unsigned char tmp;
	unsigned char buf[512];
	MSD_DEVICE_ID msd_dev_id;

	XDEBUG_DEFINE_FUNC(GetDSTStatus);

	status = XSTATUS_OK; 
	XDEBUG_LOW_REPORT_1(0u, "enter: pres=0x%p\n",pres);
	/* send command to drive */
	status2 = XtvfsGetDeviceName(ppartno, 512, buf);
	XERR_GO_P(status2, XTVFS_SUCCEED);	/* abort if fatal error */
	status = MSD_HIGH_GetIdFromString(buf, &msd_dev_id);
	XERR_GO_P(status, XSTATUS_OK);	/* abort if fatal error */
	status = ATA_EXEC_SMART(msd_dev_id, buf, F_ATA_FLAGS_DATA_IN_CMD, SMART_READ_DATA, 1, 0);
	XERR_GO_P(status, XSTATUS_OK);	/* abort if fatal error */
	tmp = buf[362] & 0x7f;
	XDEBUG_LOW_REPORT_1(0u, "Off-line data collection status byte=0x%x\n",tmp);
	tmp = buf[363] & 0xf;
	if (tmp) {
		XDEBUG_LOW_REPORT_1(0u, "Precent of self test remaining is %d \n",tmp*10);
	}
	tmp = buf[363] & 0xf0;
	*pres = tmp>>4;
	status = XSTATUS_OK; 
	
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_2(0u, "Exit: status=%d, res=0x%x \n", status, *pres);
	return status;
}
/*===========================================================================*/
static DST_TIMER CheckDSTStatus(DST_object * pDST_obj)
/*!<
  \Description: sends a message that can be processed by the deletion task, of
				type random seek  
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;
	int test_stat;
	DST_TIMER res = E_DST_TIMER_ERROR;

	XDEBUG_DEFINE_FUNC(ExecDSTStatusCheck);

	status = GetDSTStatus(&test_stat, pDST_obj->ppartno);
	XERR_GO_P(status, XSTATUS_OK);
	if(test_stat != 0xf) {
		/* DST is finished */
		res = E_DST_TIMER_READY;
	}
	else {
		/* DST did not finish yet */
		/* check timeout  */
		if (--pDST_obj->timeout_count > 0) {
			res = E_DST_TIMER_NOT_READY;
		}
		else {
			/* timeout situation, need to abort */
			res = E_DST_TIMER_TIMEOUT;
		}
	}

XDEBUG_EXIT_POINT
	return res;
}
static void AbortDSTTimeout(DST_object * pDST_obj)
{
	MSD_DEVICE_ID msd_dev_id;
	char	str[MSD_INTERNAL_DEVICE_NAME_BUFFER];
	XSTATUS status;
	XTVFSSTATUS status2;

	XDEBUG_DEFINE_FUNC(AbortDSTTimeout);
	
	/* CancelTimer */
	ALARM_ClearREL(&pDST_obj->DST_timer);
	/* send SMART_ABORT_DST command to abort the DST test */
	status2 = XtvfsGetDeviceName(pDST_obj->ppartno, MSD_INTERNAL_DEVICE_NAME_BUFFER, str);
	XERR_GO_P(status2, XTVFS_SUCCEED);	/* abort if fatal error */
	status = MSD_HIGH_GetIdFromString(str, &msd_dev_id);
	XERR_GO_P(status, XSTATUS_OK);	/* abort if fatal error */
	status = ATA_EXEC_SMART(msd_dev_id, NULL, F_ATA_FLAGS_DATA_NONE, SMART_IMMEDIATE_OFFLINE, 0, SMART_ABORT_DST);
	((XHddTest_ShortTestResult *)pDST_obj->outParams)->Size = XHDDTEST_END_FIELD_OFFSET(XHddTest_ShortTestResult, Interpretation);
	((XHddTest_ShortTestResult *)pDST_obj->outParams)->Interpretation = XHDDTEST_INTERP_MAJOR_ERRORS;
	((XHddTest_ShortTestResult *)pDST_obj->outParams)->ResultCode = XHDDTEST_TEST_FATAL_ERROR;
	/* TimeoutCB */
	pDST_obj->callback(pDST_obj->ppartno,pDST_obj->test_id,pDST_obj->outParams);

XDEBUG_EXIT_POINT
	return;
}

/*===========================================================================*/
static void AbortDSTAsync(DST_object * pDST_obj)
/*!<
  \Description: send Abort command to the disk 
	Return success even if the disk failed. No resaon to cause the upper 
		layet to continue waiting.

  \Returns:  
\*---------------------------------------------------------------------------*/
{
	int res;
	MSD_DEVICE_ID msd_dev_id;
	char	str[MSD_INTERNAL_DEVICE_NAME_BUFFER];
	XSTATUS status;
	XTVFSSTATUS status2;
	XDEBUG_DEFINE_FUNC(AbortDSTAsync);

	/* send SMART_ABORT_DST command to abort the DST test*/
	status2 = XtvfsGetDeviceName(pDST_obj->ppartno, MSD_INTERNAL_DEVICE_NAME_BUFFER, str);
	XERR_GO_P(status2, XTVFS_SUCCEED);	/* abort if fatal error */
	status = MSD_HIGH_GetIdFromString(str, &msd_dev_id);
	XERR_GO_P(status, XSTATUS_OK);	/* abort if fatal error */
	status = ATA_EXEC_SMART(msd_dev_id, NULL, F_ATA_FLAGS_DATA_NONE, SMART_IMMEDIATE_OFFLINE, 0, SMART_ABORT_DST);
	res = XHDDTEST_ABORTED;
	/* AbortAsyncCB */
	pDST_obj->abortCallback(pDST_obj->ppartno,pDST_obj->test_id,&res);

XDEBUG_EXIT_POINT
	return;
}

static void SendAbortAsyncMSG(DST_object * pDST_obj) 
/*!<
  \Description: Creates a trigger for a random seek message 
    \Parameters:  
  \- RS_timer		in , a timer 

  \Returns: XSTATUS the status of the opertion 
\*---------------------------------------------------------------------------*/
{
	/* CancelTimer */
	ALARM_ClearREL(&pDST_obj->DST_timer);
	/* pass to XTVFS_TASK_CallMe: the callback function, the callback data, the size of the data and the containerID.*/
	XTVFS_TASK_CallMe((XTVFS_TASK_CALLBACK_FUNC)HandleAbortMsg, &pDST_obj->ppartno, sizeof(pDST_obj->ppartno), pDST_obj->ppartno);
}


/*---------------------------------------------------------------------------*/
static void AbortDST(DST_object * pDST_obj)
{
	MSD_DEVICE_ID msd_dev_id;
	char	str[MSD_INTERNAL_DEVICE_NAME_BUFFER];
	XSTATUS status;
	XTVFSSTATUS status2;

	XDEBUG_DEFINE_FUNC(AbortDST);

	/* CancelTimer */
	ALARM_ClearREL(&pDST_obj->DST_timer);
	/* send SMART_ABORT_DST command to abort the DST test*/
	status2 = XtvfsGetDeviceName(pDST_obj->ppartno, MSD_INTERNAL_DEVICE_NAME_BUFFER, str);
	XERR_GO_P(status2, XTVFS_SUCCEED);	/* abort if fatal error */
	status = MSD_HIGH_GetIdFromString(str, &msd_dev_id);
	XERR_GO_P(status, XSTATUS_OK);	/* abort if fatal error */
	status = ATA_EXEC_SMART(msd_dev_id, NULL, F_ATA_FLAGS_DATA_NONE, SMART_IMMEDIATE_OFFLINE, 0, SMART_ABORT_DST);
	((XHddTest_ShortTestResult *)pDST_obj->outParams)->Size = XHDDTEST_END_FIELD_OFFSET(XHddTest_ShortTestResult, Interpretation);
	((XHddTest_ShortTestResult *)pDST_obj->outParams)->Interpretation = XHDDTEST_INTERP_MAJOR_ERRORS;
	((XHddTest_ShortTestResult *)pDST_obj->outParams)->ResultCode = XHDDTEST_TEST_ABORTED;
	/* AbortCB */
	pDST_obj->callback(pDST_obj->ppartno,pDST_obj->test_id,pDST_obj->outParams);

XDEBUG_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static void DST_Completed(DST_object * pDST_obj)
{
	/* DST finished */
	/* CancelTimer */
	ALARM_ClearREL(&pDST_obj->DST_timer);
	/* out param was initialezed to no error */
	/* FinishedCB */
	((XHddTest_ShortTestResult *)pDST_obj->outParams)->Size = XHDDTEST_END_FIELD_OFFSET(XHddTest_ShortTestResult, Interpretation);
	((XHddTest_ShortTestResult *)pDST_obj->outParams)->Interpretation = XHDDTEST_INTERP_NO_ERROR;
	((XHddTest_ShortTestResult *)pDST_obj->outParams)->ResultCode = XHDDTEST_TEST_NO_ERROR;
	pDST_obj->callback(pDST_obj->ppartno,pDST_obj->test_id,pDST_obj->outParams);
}

/*---------------------------------------------------------------------------*/
static XSTATUS StartDST(DST_object * pDST_obj)
{
	int DSTStat; /* execution status */
	int DST_started = 0;	/* to be used to stop HDD in  case of error */
	MSD_DEVICE_ID msd_dev_id;
	char	str[MSD_INTERNAL_DEVICE_NAME_BUFFER];
	XSTATUS status = X_ERROR;
	XTVFSSTATUS status2;

	XDEBUG_DEFINE_FUNC(StartDST);
	/* send command to drive */
	status2 = XtvfsGetDeviceName(pDST_obj->ppartno, MSD_INTERNAL_DEVICE_NAME_BUFFER, str);
	XERR_GO_P(status2, XTVFS_SUCCEED);	/* abort if fatal error */	
	status = MSD_HIGH_GetIdFromString(str, &msd_dev_id);
	XERR_GO_P(status, XSTATUS_OK);	/* abort if fatal error */
	status = ATA_EXEC_SMART(msd_dev_id, NULL, F_ATA_FLAGS_DATA_NONE, SMART_IMMEDIATE_OFFLINE, 0, SMART_SHORT_DST_INTERRUPTIVE);
	XERR_GO_P(status, XSTATUS_OK);
	DST_started = 1;
	/* check that DST started */
	status =  GetDSTStatus(&DSTStat, pDST_obj->ppartno);
	XERR_GO_P(status, XSTATUS_OK);
	/* Check if DST start running */
	XERR_CHECK_RAISE(DSTStat == DST_EXECUTION_STATUS_IN_PROGRESS, status, X_ERROR);
	/* schedule the next DST status check */
	status = ScheduleDSTStatusCheck(pDST_obj);
	XERR_GO_P(status, XSTATUS_OK);
	/* set up timeout measurment */
	pDST_obj->timeout_count = DST_STATUS_CHECK_TIMEOUT;

	status = XSTATUS_OK; 
XDEBUG_EXIT_POINT
	if (DST_started && status != XSTATUS_OK) {
		/* send SMART_ABORT_DST command to abort the DST test, TBD get dirve num from ppartno */
		ATA_EXEC_SMART(msd_dev_id, NULL, F_ATA_FLAGS_DATA_NONE, SMART_IMMEDIATE_OFFLINE, 0, SMART_ABORT_DST);
	}
	return status;
}

/*---------------------------------------------------------------------------*/
static XSTATUS DST_Fsm(DST_object *pDSTObject, int DST_current_event, DST_params * params) 
{
	XSTATUS status; 
	int  timerRes;

	XDEBUG_DEFINE_FUNC(DST_Fsm);

	status = X_ERROR;


	XDEBUG_LOW_REPORT_2(0u,"Enter: state = %d, event = %d\n", pDSTObject->DST_current_state, DST_current_event);

	OS_CLAIM_DRIVE_IO(pDSTObject->ppartno)

	/* We ask here about s_DST_object_initialized to avoid 
	getting into critical section (inside DSTObjectInit) with no need */
	if (!s_DST_object_initialized) {
		DSTObjectInit(pDSTObject);
	}
	switch (pDSTObject->DST_current_state) {
		case E_DST_STATE_IDLE:
			switch (DST_current_event) {
				case E_DST_EVENT_EXEC_TEST_CMD:
					/* start DST test */
					pDSTObject->ppartno = params->ppartno;
					pDSTObject->outParams = params->outParams;  /* to be used for callback */
					pDSTObject->callback = params->callback;
					pDSTObject->test_id = params->test_id;
					status = StartDST(pDSTObject);
					XERR_GO_P(status, XSTATUS_OK);
					XDEBUG_LOW_REPORT_0(0u, "======== IDLE ==>> ACTIVE\n");
					pDSTObject->DST_current_state = E_DST_STATE_IN_PROGRESS; 
					break ; 
				case E_DST_EVENT_TIMER_MSG:
					/* probably last scheduled check from previous command */
					/* JUST   IGNORE */
					XDEBUG_LOW_REPORT_0(0u,
						"======== E_DST_EVENT_TIMER_MSG during IDLE, ignored\n");
					break ; 

				case E_DST_EVENT_ABORT_CMD:
				case E_DST_EVENT_ABORT_ASYNC_CMD:
				case E_DST_EVENT_ABORT_MSG:
				default:
					XDEBUG_ASSERT_ZERO("DST Illegal state transition\n");
					XERR_RAISE(status, X_ERROR);
					break;
			}
		break;
		case E_DST_STATE_IN_PROGRESS:
			switch (DST_current_event) {
				case E_DST_EVENT_ABORT_CMD:
					XERR_CHECK_RAISE(params->ppartno == pDSTObject->ppartno,status,XSTATUS_PARAM_ERROR);
					AbortDST(pDSTObject);
					XDEBUG_LOW_REPORT_0(0u, "=ABORT=== ACTIVE ==>> IDLE\n");
					pDSTObject->DST_current_state = E_DST_STATE_IDLE; 
					break;
				case E_DST_EVENT_ABORT_ASYNC_CMD:
					XERR_CHECK_RAISE(params->ppartno == pDSTObject->ppartno,status,XSTATUS_PARAM_ERROR);
					pDSTObject->abortCallback = params->abortCallback;
					SendAbortAsyncMSG(pDSTObject);
					XDEBUG_LOW_REPORT_0(0u, "======== ACTIVE ==>> ABORTING\n");
					pDSTObject->DST_current_state = E_DST_STATE_ABORTING; 
					break;
				case E_DST_EVENT_TIMER_MSG:
					/*schdule next DST status check */
					timerRes = CheckDSTStatus(pDSTObject);
					switch (timerRes) {
						case E_DST_TIMER_NOT_READY:
							status = ScheduleDSTStatusCheck(pDSTObject);
						break;
						case E_DST_TIMER_READY:
							DST_Completed(pDSTObject);
							XDEBUG_LOW_REPORT_0(0u, "======== ACTIVE ==>> IDLE\n");
							pDSTObject->DST_current_state = E_DST_STATE_IDLE; 
						break;
						case E_DST_TIMER_TIMEOUT:
							AbortDSTTimeout(pDSTObject);
							XDEBUG_LOW_REPORT_0(0u, "=TIMEOUT= ACTIVE ==>> IDLE\n");
							pDSTObject->DST_current_state = E_DST_STATE_IDLE; 
						break;
					}
					break;
				case E_DST_EVENT_EXEC_TEST_CMD:
					XERR_RAISE(status, XSTATUS_IN_USE);
					break;
				case E_DST_EVENT_ABORT_MSG:
					XERR_RAISE(status, X_ERROR);
					break ; 
				default:
					XDEBUG_ASSERT_ZERO("DST Illegal state transition\n");
					break ; 
			}
		break;
		case E_DST_STATE_ABORTING:
			switch (DST_current_event) {
				case E_DST_EVENT_ABORT_MSG:
					XDEBUG_LOW_REPORT_0(0u, "======== ABORTING ==>> IDLE;\n");
					AbortDSTAsync(pDSTObject);
					pDSTObject->DST_current_state = E_DST_STATE_IDLE; 
					break ; 
				case E_DST_EVENT_TIMER_MSG:
					/* probably last scheduled check */
					/* JUST   IGNORE */
					XDEBUG_LOW_REPORT_0(0u,
						"======== E_DST_EVENT_TIMER_MSG during ABORTING, ignored\n");
					break ; 
				case E_DST_EVENT_EXEC_TEST_CMD:
				case E_DST_EVENT_ABORT_ASYNC_CMD:
				case E_DST_EVENT_ABORT_CMD:
					XERR_RAISE(status, XSTATUS_IN_USE);
					break ; 
				default:
					XDEBUG_ASSERT_ZERO("DST Illegal state transition\n");
					break ; 
			}
		break; 
		default:
				XDEBUG_ASSERT_ZERO("DST Illegal state transition\n");
			break ; 
	}
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT

	OS_RELEASE_DRIVE_IO(pDSTObject->ppartno)

	XDEBUG_LOW_REPORT_2(0u,"Exit: status = %d, state=%d\n", status, pDSTObject->DST_current_state);
	
	return status ; 
}
#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
void SMARTSupport_test_time_out(int short_timeout, int ppartno);

void SMARTSupport_test_time_out(int short_timeout, int ppartno)
{
	XDEBUG_DEFINE_FUNC(test_time_out);
	
	s_current_DST[ppartno].timeout_count = short_timeout;
	XDEBUG_LOW_REPORT_2(0u, "default timeout value is %d, setting to %d\n", DST_STATUS_CHECK_TIMEOUT, short_timeout);
}
#endif

/*!<
  \Description: Retrieve S.M.A.R.T Attributes
    \Parameters:

    \ pBuf  out,  buffer containing smart attributes after executing ATA Commands.

    Output buffer is as follows:
    i.  2 bytes : Version
    ii. 12 bytes: Each Smart configuration data.
        Example:
             Considering HDD Temparature:
        1.  1 byte: ID of the configuration: Example: 0xC2 as the HDD Temp
        2.  2 byte: flags which tell offline or online
        3.  1 byte: Normalized Value
        4.  1 byte: Worst Value
        5.  6 Byte: Raw Value: Example: 1 byte for 0xC2 as the current HDD temp
        6.  1 byte: vendor define
    iii.    There are 30 such smart configuration attribute.

  \Returns: XSTATUS the status of the opertion
\*---------------------------------------------------------------------------*/
#undef FNAME_
#define FNAME_ "GetSMARTAttributes"
#undef FTIME_
#define FTIME_ GetSMARTAttributes##_Time_

XSTATUS  GetSMARTAttributes(
    char *pBuf /* out, Buffer containing smart attributes */
    )
{
    XDEBUG_DEFINE_FUNC(GetSMARTAttributes);
    XSTATUS         status = XSTATUS_ERROR;
    XTVFSSTATUS     xtvfs_status = XTVFS_ERROR;
    MSD_DEVICE_ID   msd_dev_id = 0;
    int             ppartno = 0; /* in, The number of  partition on the disk */
    unsigned long   FTIME_=0;

    if(pBuf != NULL)
    {
        memset(pBuf, 0x00, 512); /* ATA_EXEC_SMART populates 512 bytes */

        for(ppartno = 0; ppartno < MAX_NUM_PHYS_PARTS; ppartno++)
        {
            /*ppart is not opened ,go to the next one*/
            if(!IS_OPEN_PPART(ppartno)) {
                continue;
            }

            xtvfs_status = XtvfsGetDeviceName(ppartno, 512, pBuf);
            XDEBUG_LOW_REPORT_3(0u,"XtvfsGetDeviceName returns ppartno: %d, device name:[%s], Status: [%d]", ppartno, pBuf, xtvfs_status);
            XERR_GO_P(xtvfs_status, XTVFS_SUCCEED);  /* abort if fatal error */

            status = MSD_HIGH_GetIdFromString(pBuf, &msd_dev_id);
            XDEBUG_LOW_REPORT_2(0u,"MSD_HIGH_GetIdFromString returns device Id:[%d], Status: [%d]", msd_dev_id, status);
            XERR_GO_P(status, XSTATUS_OK);  /* abort if fatal error */

            In(ppartno);
            status = ATA_EXEC_SMART(msd_dev_id, pBuf, F_ATA_FLAGS_DATA_IN_CMD, SMART_READ_DATA, 1, 0);
            Out(ppartno,FNAME_,  FTIME_);

            XDEBUG_LOW_REPORT_1(0u,"ATA_EXEC_SMART returns Status: [%d]", status);
            XERR_GO_P(status, XSTATUS_OK);  /* abort if fatal error */
            break;
        }
    }

XDEBUG_EXIT_POINT
    XDEBUG_LOW_REPORT_1(0u, "Exit: status=%d", status);
    return status;
}
