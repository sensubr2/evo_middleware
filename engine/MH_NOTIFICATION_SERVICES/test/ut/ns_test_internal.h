#ifndef __VWS_TEST_INTERNAL_H__
#define __VWS_TEST_INTERNAL_H__

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ucos.h>
#include <semaphore.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "memman.h"
#include "locator.h"

#include "type.h"
#include "xtvtypes.h"
#include "device.h"

#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicdb.h"
#include "apidbm.h"
#include "apievent.h"

/* VWSS includes */
#include "tms_msg_target_ids.h"
#include "ns.h"

/* Test Functions */
void Test_01_01_NS_API_SignalLockEvent(void);
void Test_01_02_NS_API_SignalLostEvent(void);
void Test_01_03_NS_API_ServiceListUpdateEvent(void);
void Test_01_04_NS_API_ScheduleListUpdateEvent(void);
void Test_01_05_NS_API_PFUpdateEvent(void);
void Test_01_06_NS_API_NetworkStatusEvent(void);
void Test_01_07_NS_API_CaStatusEvent(void);
void Test_01_01_NS_API_ITVTriggerEvent(void);

void Test_01_01_NS_PPMReminderEvent(void);
void Test_01_01_NS_CMAFWebIntentEvent(void);
void Test_01_01_tms_ipChange(void);
void Test_01_02_tms_createAccount(void);
#ifdef ENABLE_REF_API_SUPPORT
void Test_01_REF_Playout_Error_Notification(void);
#endif

/* Test Utils Functions */
void NS_TestUtil_SendSignalLockEvent(void);
void NS_TestUtil_SendSignalLostEvent(void);
void NS_TestUtil_SendServiceListUpdate(void);
void NS_TestUtil_SendNetworkConnectedEvent(void);
void NS_TestUtil_SendNetworkNotConnectedEvent(void);
void NS_TestUtil_SendScheduleListUpdate(void);
void NS_TestUtil_SendPFUpdate(void);
void NS_TestUtil_SendReminderNotification(void);
void NS_TestUtil_SendCaStatusOSD4Event(void);
void NS_TestUtil_SendCaStatusClearEvent(void);
void NS_TestUtil_SendItvTriggerEvent(void);

CU_SuiteInfo* get_ns_api_tests(void);
CU_SuiteInfo* get_ns_ppm_tests(void);
CU_SuiteInfo* get_ns_cmaf_tests(void);
CU_SuiteInfo* get_ns_tms_tests(void);
#ifdef ENABLE_REF_API_SUPPORT
CU_SuiteInfo* get_ref_api_tests(void);
#endif

#endif /* __VWS_TEST_INTERNAL_H__ */
