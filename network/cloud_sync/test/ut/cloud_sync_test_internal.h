#ifndef __CLOUD_SYNC_TEST_INTERNAL_H__
#define __CLOUD_SYNC_TEST_INTERNAL_H__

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
#include "systemutil_json.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "memman.h"
#include "locator.h"

#include "type.h"
#include "xtvtypes.h"
#include "device.h"
#include "xtv1_037.h"

#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicdb.h"
#include "apidbm.h"
#include "apievent.h"
#include "memcfg.h"

#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "content_util.h"
#include "apippm.h"

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "vwss_sp_common.h"


#define TEST_BOQUET_ID (0xDBDB)

extern DIAG_LOG_uiSegmentId_t   g_cloud_sync_cuint_logging_id;

extern void CoreDebug(const char *msg_str, ...);

void Test_01_01_REF_LPS(void);
void Test_01_02_REF_LPS(void);

void Test_01_03_REF_LPS(void);
/* Cloud sync API tests */
void Test_01_Cloud_Sync_Create_Session(void);
void Test_02_Cloud_Sync_Register_Notif_Handler(void);
void Test_03_Cloud_Sync_Validate_Conn_Status_Notif_Handler(void);
void Test_04_Cloud_Sync_Validate_Pvr_Mode_Change_Notif_Handler(void);
void Test_05_Cloud_Sync_Validate_SendRequest(void);
/* Cloud vod dld sync API tests */
void Test_01_Cloud_Vod_Dld_Sync_Deleted_Enteries(void);
#endif
