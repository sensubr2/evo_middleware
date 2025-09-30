/*
	Copyright (c) NDS Limited 2009
	P R O P R I E T A R Y  & C O N F I D E N T I A L
	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#include <semaphore.h>
#include <pthread.h>
#include "CUnit.h"
#include "Automated.h"

#include "dcf.h"
#include "pan_params.h"
#include "pan_test_common.h"
#include "pan_mt.h"
#include "panmw.h"

#define PRINT(p) DIAG_LOG_ERROR(PanTestDiagSegment, p)

/* tests */
static void getParamTests(void);
static void getParamErrorTests(void);
static void setParamTests(void);
static void setParamErrorTests(void);
static void driverThresholdTest(void);
static void panThresholdTest(void);

/* local funcs */
static bool isAsyncParam(PAN_PARAM param);
static bool isErrParam(PAN_PARAM param);
static void rpaGet(void *data);
static void rpaNewTrap(void *data);
static void rpaDeleteTrap(void *data);
static void rpaNewThreshold(void *data);
static void trapCb(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH);

/* local objects */
typedef struct rpaNewThresholdData_tag{
	DCF_TRAP_h	trapH;
	PAN_PARAM	param;
	DCF_THRESHOLD_RELATION relation;
	PAN_PARAM_VAL val;
}rpaNewThresholdData;

static CU_TestInfo testArray[] = {
	{ "get param", getParamTests },
	{ "get param error", getParamErrorTests },
	{ "set param", setParamTests },
	{ "set param error", setParamErrorTests },
	{ "driver threshold test", driverThresholdTest },
	{ "pan threshold test", panThresholdTest },
	CU_TEST_INFO_NULL,
};

CU_SuiteInfo dcfSuites[] = {
	{ "basic DCF tests", emptySuitInit, emptySuitTerm, testArray },
	CU_SUITE_INFO_NULL,
};

static struct TEST_DATA{
	PAN_PARAM param;
	char *strParamVal;
} testData;

static struct PARAM_VALUES{
	PAN_PARAM_VAL values[PAN_PARAM_LAST];
	pthread_mutex_t lock;
} paramValues = { .lock = PTHREAD_MUTEX_INITIALIZER };

void PAN_TEST_addSuite_dcf (const char *suiteName)
{
   if (CU_register_suites(dcfSuites) != CUE_SUCCESS) {
		fprintf(stderr, "failed registering DCF suite\n");
   }
}

static void getParamTests(void)
{
	PANMW_REQ_H reqH;
	PAN_PARAM_VAL val;

	/* verify sync string param */
	testData.param = PAN_PARAM_S_VAL_SYNC;
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaGet, NULL), PAN_STATUS_OK);
	/* waiting for test ended message */
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, 0U, &reqH);

	/* verify async string param */
	testData.param = PAN_PARAM_S_VAL_ASYNC;
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaGet, NULL), PAN_STATUS_OK);
	/* waiting for async getParam message */
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, sizeof(reqH), &reqH);
	testData.strParamVal = "PAN_PARAM_S_VAL_ASYNC";
	val.string = testData.strParamVal;
	PANMW_M2P_GetParam_Response(reqH, &val);
	/* waiting for test ended message */
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, 0U, &reqH);
}

static void getParamErrorTests(void)
{
	PANMW_REQ_H reqH;

	/* verify sync param */
	testData.param = PAN_PARAM_U_VAL_ERR_SYNC;
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaGet, NULL), PAN_STATUS_OK);
	/* waiting for test ended message */
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, 0U, &reqH);

	/* verify async param */
	testData.param = PAN_PARAM_U_VAL_ERR_ASYNC;
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaGet, NULL), PAN_STATUS_OK);
	/* waiting for async getParam message */
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, sizeof(reqH), &reqH);
	PANMW_M2P_Failure_Response(reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
	/* waiting for test ended message */
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, 0U, &reqH);
}

static void setParamTests(void)
{
}

static void setParamErrorTests(void)
{

}

static void driverThresholdTest(void)
{
	DCF_TRAP_h trapH;
	DCF_TRAP_h actualTrapH;
	rpaNewThresholdData thrData;

	DIAG_DECLARE_FUNCTION("driverThresholdTest");

	PRINT(("~~~~ start"));

	PRINT(("creating new trap"));
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaNewTrap, NULL), PAN_STATUS_OK);
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, sizeof(trapH), &trapH);
	CU_ASSERT_NOT_EQUAL_FATAL(trapH, DCF_TRAP_NULL);

	thrData.trapH = trapH;
	thrData.param = PAN_PARAM_U_THRESHOLD_DRIVER;
	thrData.val.uint32 = PAN_PARAM_U_THRESHOLD_DRIVER;

	PRINT(("creating new driver threshold"));
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaNewThreshold, &thrData), PAN_STATUS_OK);
	/* waiting for completion */
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, 0U, NULL);
	PRINT(("threshold created, waiting for trap callback"));
	PANMW_M2P_NotifyDriverThresholdCrossed(PAN_PARAM_U_THRESHOLD_DRIVER, NULL);
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, sizeof(actualTrapH), &actualTrapH);
	PRINT(("callback signalled"));
	CU_ASSERT_EQUAL(actualTrapH, trapH);
	PRINT(("removing trap"));
	CU_ASSERT_EQUAL(PAN_MT_CallByVal(rpaDeleteTrap, &trapH, sizeof(trapH)), PAN_STATUS_OK);
	PRINT(("~~~~ end"));
}

static void panThresholdTest(void)
{
	DCF_TRAP_h trapH;
	DCF_TRAP_h actualTrapH;
	rpaNewThresholdData thrData;
	SYSTEM_STATUS stat;

	DIAG_DECLARE_FUNCTION("panThresholdTest");

	PRINT(("~~~~ start"));

	PRINT(("creating new trap"));
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaNewTrap, NULL), PAN_STATUS_OK);
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, sizeof(trapH), &trapH);
	CU_ASSERT_NOT_EQUAL_FATAL(trapH, DCF_TRAP_NULL);

	/* create threshold on PAN_PARAM_U_THRESHOLD_PAN */
	pthread_mutex_lock(&paramValues.lock);
	paramValues.values[PAN_PARAM_U_THRESHOLD_PAN].uint32 = 0U;
	pthread_mutex_unlock(&paramValues.lock);

	thrData.trapH = trapH;
	thrData.param = PAN_PARAM_U_THRESHOLD_PAN;
	thrData.val.uint32 = 5U;
	thrData.relation = DCF_THRESHOLD_RELATION_EQ;

	PRINT(("creating PAN threshold PAN_PARAM_U_THRESHOLD_PAN != 5"));
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaNewThreshold, &thrData), PAN_STATUS_OK);
	/* waiting for completion */
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, 0U, NULL);

	PRINT(("sleeping 5 sec to verify no threshold is accepted"));
	sleep(5);

	CU_ASSERT_EQUAL_FATAL(PAN_Test_VerifyEmptyQueue(&PanTestItcQueueHandle), 0);
	PRINT(("changing value to 5"));
	pthread_mutex_lock(&paramValues.lock);
	paramValues.values[PAN_PARAM_U_THRESHOLD_PAN].uint32 = 5U;
	pthread_mutex_unlock(&paramValues.lock);

	PRINT(("waiting for trap"));
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, sizeof(actualTrapH), &actualTrapH);
	PRINT(("callback signalled"));
	CU_ASSERT_EQUAL(actualTrapH, trapH);

	PRINT(("removing trap"));
	CU_ASSERT_EQUAL(PAN_MT_CallByVal(rpaDeleteTrap, &trapH, sizeof(trapH)), PAN_STATUS_OK);

	PRINT(("creating new trap"));
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaNewTrap, NULL), PAN_STATUS_OK);
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, sizeof(trapH), &trapH);
	CU_ASSERT_NOT_EQUAL_FATAL(trapH, DCF_TRAP_NULL);

	PRINT(("setting value to -15"));
	/* create threshold on PAN_PARAM_I_THRESHOLD_PAN */
	pthread_mutex_lock(&paramValues.lock);
	paramValues.values[PAN_PARAM_I_THRESHOLD_PAN].int32 = -15;
	pthread_mutex_unlock(&paramValues.lock);

	thrData.trapH = trapH;
	thrData.param = PAN_PARAM_I_THRESHOLD_PAN;
	thrData.val.int32 = 0;
	thrData.relation = DCF_THRESHOLD_RELATION_GT;

	PRINT(("creating PAN threshold PAN_PARAM_I_THRESHOLD_PAN <= 0"));
	CU_ASSERT_EQUAL(PAN_MT_CallByRef(rpaNewThreshold, &thrData), PAN_STATUS_OK);
	/* waiting for completion */
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, 0U, NULL);

	PRINT(("sleeping 5 sec to verify no threshold is accepted"));
	sleep(5);

	CU_ASSERT_EQUAL_FATAL(PAN_Test_VerifyEmptyQueue(&PanTestItcQueueHandle), 0);

	PRINT(("changing value to 0"));
	pthread_mutex_lock(&paramValues.lock);
	paramValues.values[PAN_PARAM_I_THRESHOLD_PAN].int32 = 0;
	pthread_mutex_unlock(&paramValues.lock);

	PRINT(("sleeping 5 sec to verify no threshold is accepted"));
	sleep(5);

	CU_ASSERT_EQUAL_FATAL(PAN_Test_VerifyEmptyQueue(&PanTestItcQueueHandle), 0);

	PRINT(("changing value to 15"));
	pthread_mutex_lock(&paramValues.lock);
	paramValues.values[PAN_PARAM_I_THRESHOLD_PAN].int32 = 15;
	pthread_mutex_unlock(&paramValues.lock);

	PRINT(("waiting for trap"));
	PAN_Test_ReadEvent(&PanTestItcQueueHandle, 1U, sizeof(actualTrapH), &actualTrapH);
	PRINT(("callback signalled"));
	CU_ASSERT_EQUAL(actualTrapH, trapH);

	PRINT(("changing value to 0"));
	pthread_mutex_lock(&paramValues.lock);
	paramValues.values[PAN_PARAM_I_THRESHOLD_PAN].int32 = 0;
	pthread_mutex_unlock(&paramValues.lock);

	PRINT(("sleeping 5 sec to verify no threshold is accepted"));
	sleep(5);

	CU_ASSERT_EQUAL_FATAL(PAN_Test_VerifyEmptyQueue(&PanTestItcQueueHandle), 0);

	PRINT(("removing trap"));
	CU_ASSERT_EQUAL(PAN_MT_CallByVal(rpaDeleteTrap, &trapH, sizeof(trapH)), PAN_STATUS_OK);

	PRINT(("~~~~ end"));
}

static bool isAsyncParam(PAN_PARAM param)
{
	bool rv;

	switch(param)
	{
	case PAN_PARAM_S_VAL_ASYNC:
	case PAN_PARAM_U_VAL_ERR_ASYNC:
		rv = true;
		break;
	default:
		rv = false;
		break;
	}

	return rv;
}

static bool isErrParam(PAN_PARAM param)
{
	bool rv;

	switch(param)
	{
	case PAN_PARAM_U_VAL_ERR_SYNC:
	case PAN_PARAM_U_VAL_ERR_ASYNC:
		rv = true;
		break;
	default:
		rv = false;
		break;
	}

	return rv;
}

static void rpaGet(void *data)
{
	PAN_PARAM_VAL val;
	char strVal[PAN_PARAM_MAX_STRLEN];
	SYSTEM_STATUS stat;
    PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;

	val.string = strVal;

	stat = DCF_GetParamVal(testData.param, iVec, &val);

	if(isErrParam(testData.param))
	{
	    CU_ASSERT_NOT_EQUAL(stat, PAN_STATUS_OK);
	}
	else
	{
	    CU_ASSERT_EQUAL(stat, PAN_STATUS_OK);
	    /* currently only string param return value */
	    if(testData.strParamVal)
	    {
		CU_ASSERT_EQUAL(strcmp(testData.strParamVal, val.string), 0);
	    }
	}

	/* send test ended message */
	SYSTEMITC_API_PostEvent(&PanTestItcQueueHandle,	1U, NULL, 0U);
}

static void rpaNewTrap(void *data)
{
	DCF_TRAP_h trapH = DCF_TRAP_NULL;
	CU_ASSERT_EQUAL(DCF_TRAP_New(trapCb, &trapH), PAN_STATUS_OK);
	CU_ASSERT_NOT_EQUAL(trapH, DCF_TRAP_NULL);
	SYSTEMITC_API_PostEvent(&PanTestItcQueueHandle,	1U, &trapH, sizeof(trapH));
}

static void rpaDeleteTrap(void *data)
{
    DCF_TRAP_h trapH;
    memcpy(&trapH, data, sizeof(trapH));
    DCF_TRAP_Delete(*(DCF_TRAP_h*)data);
}

static void rpaNewThreshold(void *data)
{
	rpaNewThresholdData *thrData = (rpaNewThresholdData *)data;
	static int init = 1;
	
	if(init)
	{
		PAN_CONF_SetDefaultPullInterval(1U);
		init = 0;
	}

	CU_ASSERT_EQUAL(DCF_TRAP_AddThresholdConstraint(thrData->trapH, thrData->param, NULL,
		thrData->relation, &(thrData->val)), PAN_STATUS_OK);
	SYSTEMITC_API_PostEvent(&PanTestItcQueueHandle,	1U, NULL, 0U);
}

static void trapCb(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH)
{
	SYSTEMITC_API_PostEvent(&PanTestItcQueueHandle,	1U, &trapH, sizeof(trapH));
}

/* TEMP TEMP TEMP - PANMW implementations */

void PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PAN_PARAM_VAL val;

	if(isAsyncParam(param))
	{
		SYSTEMITC_API_PostEvent(&PanTestItcQueueHandle,	1U, &reqH, sizeof(reqH));
	}
	else if(isErrParam(param))
	{
		PANMW_M2P_Failure_Response(reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
	}
	else if(param == PAN_PARAM_S_VAL_SYNC)
	{
		testData.strParamVal = "PAN_PARAM_S_VAL_SYNC";
		val.string = testData.strParamVal;
		PANMW_M2P_GetParam_Response(reqH, &val);
	}
	else if(param == PAN_PARAM_U_AGG_BASE)
	{
		static uint32_t aggVal = 0U;

		val.uint32 = aggVal;
		aggVal += 15U;
		PANMW_M2P_GetParam_Response(reqH, &val);
	}
	else
	{
		pthread_mutex_lock(&(paramValues.lock));
		val = paramValues.values[param];
		pthread_mutex_unlock(&(paramValues.lock));

		PANMW_M2P_GetParam_Response(reqH, &val);
	}
}

void PANMW_P2M_SetParam(PANMW_REQ_H reqH, PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pVal)
{

}

PANMW_STAT PANMW_P2M_EnableDriverThreshold(PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pThresholdVal)
{
	PANMW_STAT stat = PANMW_STAT_NOT_SUPPORTED;
	DIAG_DECLARE_FUNCTION("PANMW_P2M_EnableDriverThreshold");
	PRINT(("param=%u", param));
	if(param == PAN_PARAM_U_THRESHOLD_DRIVER)
	{
		CU_ASSERT_EQUAL(pThresholdVal->uint32, PAN_PARAM_U_THRESHOLD_DRIVER);
		stat = PANMW_STAT_OK;
	}

	return stat;
}

void PANMW_P2M_DisableDriverThreshold(PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec)
{
	DIAG_DECLARE_FUNCTION("PANMW_P2M_DisableDriverThreshold");
	PRINT(("param=%u", param));
}


