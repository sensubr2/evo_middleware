#ifndef __PVR_VOD_POSTER_DLD_TEST_INTERNAL_H__
#define __PVR_VOD_POSTER_DLD_TEST_INTERNAL_H__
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

/* Threadpool Includes */
#include "threadpool_api.h"

#include "dp_api.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vws_common.h"
#include "vws_json.h"

#include "dp_cfg.h"
#include "dpa_json.h"
#include "dp_log.h"

void Test_01_SendVodPosterDldReqInDisconnectedAndPVRMode(void);
void Test_02_SendVodPosterDldReqInConnectedAndLIVEMode(void);
void Test_03_SendVodPosterDldReqInDisconnectedAndLIVEMode(void);
void Test_04_SendVodPosterDldReqInConnectedAndPVRMode(void);
void Test_05_SendPendingVodPosterDldReqInConnectedAndPVRMode(void);
void Test_06_SendMultiplePendingVodPosterDldReqInConnectedAndPVRMode(void);
void Test_07_VodPosterDldErrorAndResetMediaUrlInDB(void);
void Test_08_SwitchToTLCModeDuringPosterDownloadInBG(void);
void Test_09_SwitchToLIVEModeDuringPosterDownloadInBG(void);
void Test_10_MultipleVodPosterDownloadRequests(void);
void Test_11_SwitchToTLCModeDuringMultiplePosterDownload(void);
void Test_12_SwitchToLIVEModeDuringMultiplePosterDownload(void);
void Test_13_FirstDownloadFailedDuringMultiplePendingDownloadRequests(void);
#endif
