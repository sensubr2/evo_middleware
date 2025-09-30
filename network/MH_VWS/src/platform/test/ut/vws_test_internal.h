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

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vws_common.h"
#include "vws_platform.h"
#include "vwss_sp.h"
#include "vws_json.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ccs.h"
#ifdef ENABLE_REF_API_SUPPORT
#include "vwss_sp_ref_devices.h"
#endif

#define TEST_BOQUET_ID (0xDBDB)

extern DIAG_LOG_uiSegmentId_t   g_vws_cuint_logging_id;

extern void CoreDebug(const char *msg_str, ...);

extern BOOLEAN g_locked_chn_post_status;

#define VWS_MAX_CLIENTS          10

#define VWS_CUNIT_EVENT         (0x49000000 + 0x35)
#define VWS_CUNIT_Trigger_SUITE (0x49000000 + 0x36)

#define CUNIT_DSA_SUITE_REGISTER(cunit_suite_no,suite_num) \
                snprintf(cunit_suite_no,sizeof(cunit_suite_no),"test_reports/suite_%d",suite_num);

void ProcessCunitListener(void *data);
void VWS_Test_Harness_cunit_application(USHORT n_suites, USHORT suite_from, USHORT suite_to);
void DSA_Run_Tests(void);
void DSA_Set_Result_Format(char* test_suite_no);
BOOLEAN addTestSuite_DSA_Test_Harness(USHORT n_suites, USHORT suite_from, USHORT suite_to);

void * VWS_CUNIT_Task(void * payload);

CU_ErrorCode VWS_CUNIT_Suite1(void);

/* CCS API Test Cases */
void Test_01_01_CCS(void);
void Test_01_02_CCS(void);
void Test_01_03_CCS(void);
void Test_01_04_CCS(void);
void Test_01_05_CCS(void);
void Test_01_06_CCS(void);
void Test_01_07_CCS(void);
void Test_01_08_CCS(void);
void Test_01_09_CCS(void);
void Test_01_10_CCS(void);
void Test_01_11_CCS(void);
void Test_01_12_CCS(void);
void Test_01_13_CCS(void);
void Test_01_14_CCS_should_getAudioTracksList(void);
void Test_01_15_CCS_should_not_getAudioTracksList(void);
void Test_01_16_CCS(void);

/*Peripherals API Test Cases*/
void Test_01_01_SP_PERIPHERALS(void);

#ifdef ENABLE_REF_API_SUPPORT
/* REF DEVICES API Test Cases */
void Test_REF_DEVICES_COMMON_INVALID_PARAMS(void);
void Test_REF_DEVICES_COMMON_INVALID_PATHS(void);
void Test_REF_DEVICES_COMMON_INVALID_HTTP_METHODS(void);
void Test_REF_DEVICES_DEVICES(void);
void Test_REF_DEVICES_DEVICE_ID(void);
void Test_REF_DEVICES_PLAYOUT(void);
void Test_REF_DEVICES_VOLUME(void);
void Test_REF_DEVICES_SPEED(void);
void Test_REF_DEVICES_AUDIOTRACK_CHANGE(void);


void Test_REF_DEVICES_POSITION(void);
void Test_REF_DEVICES_PLAYSESSIONS(void);
void Test_REF_DEVICES_PLAYSESSIONID_KEEPALIVE(void);
void Test_REF_DEVICES_SESSION_ID(void);
void Test_REF_DEVICES_APPLICATIONS(void);
void Test_REF_DEVICES_APPLICATION_ID(void);
void Test_REF_DEVICES_KEY(void);
void Test_REF_DEVICES_DIALOGUE(void);
void Test_REF_DEVICES_SETTINGS(void);
void Test_REF_DEVICES_SETTING_NAME_FTISETUPDONE(void);
void Test_REF_DEVICES_SETTING_NAME_LNB(void);
void Test_REF_DEVICES_SETTING_NAME_VIDEO_OUTPUT_SETTINGS(void);
void Test_REF_DEVICES_SETTING_NAME_DISPLAY(void);
void Test_REF_DEVICES_SETTING_NAME_TUNERS(void);
void Test_REF_DEVICES_SETTING_NAME_TUNER_ID(void);
void Test_REF_DEVICES_SETTING_NAME_NETWORKS(void);
void Test_REF_DEVICES_SETTING_NAME_ENTRYPOINTS(void);
void Test_REF_DEVICES_SETTING_TUNE_TO_ENTRYPOINT(void);
void Test_REF_DEVICES_SETTING_SET_ENTRYPOINT_ID(void);
void Test_REF_DEVICES_SETTING_SET_FTISETUPDONE(void);
void Test_REF_PLATFORM_COMMON_INVALID_HTTP_METHODS(void);
void Test_REF_PLATFORM_COMMON_INVALID_PARAMS(void);
void Test_REF_DEVICES_SETTING_NAME_ETHERNET_CONN_INFO(void);
void Test_REF_DEVICE_STATUS(void);
void Test_REF_DEVICE_QUOTA(void);
void Test_REF_DEVICES_SETTING_GET_NETWORK(void);
void Test_REF_DEVICES_SETTING_NAME_ADULTFILTERINGENABLED(void);
void Test_REF_DEVICES_DEVICE_QUOTA(void);
void Test_REF_DEVICES_SETTING_NAME_AUDIO_OUTPUT_SETTINGS(void);
void Test_REF_DEVICES_SETTING_NETWORK_PREFERENCE(void);
void Test_REF_DEVICES_SETTING_ACTIVE_LNB_MODE(void);
void Test_REF_DEVICES_SETTING_DEVICE_MODE(void);
void Test_REF_DEVICE_SETTING_LOCAL_PVR_ENABLE_STATUS(void);
void Test_REF_DEVICES_SETTING_NAME_DEPLOYMENT_MODE(void);

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
void Test_REF_DEVICES_WIFI_OPERATING_STATUS(void);
void Test_REF_DEVICES_WIFI_ACCESS_POINTS(void);
void Test_REF_DEVICES_WIFI_SCANNING(void);
void Test_REF_DEVICES_SETTING_CONNECT_TO_WIFI_AP(void);
void Test_REF_DEVICES_SETTING_DISCONNECT_FROM_WIFI_AP(void);
void Test_REF_DEVICES_SETTING_GET_NETWORK_WIFI_ACCESSPOINTS(void);
void Test_REF_DEVICES_SETTING_GET_NETWORK_WIFI(void);
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */

#ifdef FEATURE_WIFI_AP_SUPPORT
void Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS(void);
void Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_OPSTATUS_PUT(void);
void Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAMS(void);
void Test_REF_DEVICES_SETTING_WIFI_GWACCESSPOINT_CONFIG_PARAMS_PUT(void);
#endif /*FEATURE_WIFI_AP_SUPPORT*/

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
void Test_REF_DEVICES_SETTING_DHCPSERVER(void);
void Test_REF_DEVICES_SETTING_DHCPSERVER_PUT(void);
void Test_REF_DEVICES_SETTING_NETWORK_PREFERENCE_PUT(void);
#endif /*FEATURE_HMC_NWMGR_SUPPORTED*/

void Test_REF_DEVICES_SETTING_NAME_USERBAND(void);

#ifdef FEATURE_BMAIL
void Test_REF_DEVICES_BMAILMESSAGES_GET(void);
void Test_REF_DEVICES_BMAILMESSAGES_UPDATE_BMAIL_ID(void);
void Test_REF_DEVICES_BMAILMESSAGES_DELETE_BMAIL_ID(void);
#endif

#ifdef FEATURE_IP_SUPPORT
void Test_REF_MIDDLEWARE_PING_API_REQUEST(void);
#endif /* FEATURE_IP_SUPPORT */

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
void Test_REF_MIDDLEWARE_BOOTSTRAP_API_REQUEST(void);
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */

void Test_REF_MIDDLEWARE_SERVICE_LIST_STATUS_API_REQUEST(void);

void Test_REF_MIDDLEWARE_CONNECTION_STATE_API_REQUEST(void);

void Test_REF_DEVICES_ME_SETTINGS(void);
void Test_REF_DEVICES_SETTINGS_SIGNAL_MONITOR(void);
void Test_REF_DEVICES_ME_SETTINGS_FRONTPANEL(void);
void Test_REF_DEVICES_SETTING_NAME_PVR_SETTINGS(void);
void Test_REF_DEVICES_SETTING_NAME_STANDBY_SETTINGS(void);

#ifdef FEATURE_BLUETOOTH
void Test_REF_DEVICES_BLUETOOTH_START_SCAN(void);
void Test_REF_DEVICES_BLUETOOTH_CANCEL_SCAN(void);

void Test_REF_DEVICES_BLUETOOTH_DEVICE_LIST(void);

void Test_REF_DEVICES_BLUETOOTH_PAIR_DEVICE(void);

void Test_REF_DEVICES_BLUETOOTH_CANCEL_PAIRING(void);
void Test_REF_DEVICES_BLUETOOTH_REMOVE_CONNECTED_DEVICE(void);
void Test_REF_DEVICES_BLUETOOTH_CONNECT_DEVICE(void);
void Test_REF_DEVICES_BLUETOOTH_DISCONNECT_DEVICE(void);
#endif

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
void Test_REF_MIDDLEWARE_DBINFO_API_REQUEST(void);
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
void Test_REF_MIDDLEWARE_TIME_API_REQUEST(void);
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */

/* REF LIBRARY API Test Cases */
void Test_01_01_REF_LIB(void);
void Test_01_02_REF_LIB(void);
void Test_01_03_REF_LIB(void);
void Test_01_04_REF_LIB(void);
void Test_01_05_REF_LIB(void);
void Test_01_06_REF_LIB(void);
void Test_01_07_REF_LIB(void);
void Test_01_08_REF_LIB(void);
void Test_01_09_REF_LIB(void);
void Test_01_10_REF_LIB(void);
void Test_01_11_REF_LIB(void);
void Test_01_12_REF_LIB(void);
void Test_01_13_REF_LIB(void);
void Test_01_14_REF_LIB(void);
void Test_01_15_REF_LIB(void);
void Test_01_16_REF_LIB(void);
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
void Test_01_17_REF_LIB(void);
#endif
void Test_01_18_REF_LIB(void);
void Test_01_19_REF_LIB(void);
void Test_01_20_REF_LIB(void);
void Test_01_21_REF_LIB(void);
void Test_01_22_REF_LIB(void);
void Test_01_23_REF_LIB(void);
void Test_01_24_REF_LIB(void);
void Test_01_25_REF_LIB(void);
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
void Test_01_26_REF_LIB(void);
void Test_01_27_REF_LIB(void);
#endif
void Test_01_28_REF_LIB(void);
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
void Test_01_29_REF_LIB(void);
#endif
void Test_01_30_REF_LIB(void);
void Test_01_31_REF_LIB(void);
void Test_01_32_REF_LIB(void);
void Test_01_33_REF_LIB(void);
void Test_01_34_REF_LIB(void);
void Test_01_35_REF_LIB(void);

/* HTTP METHOD NOT ALLOWED - 405 tests for planner API */
void TEST_02_01_REF_LIB_PLANNER(void);
void TEST_02_02_REF_LIB_PLANNER(void);
void TEST_02_03_REF_LIB_PLANNER(void);

/*REF LIBRARY API - season booking*/
void Test_03_01_REF_LIB_Season_Booking(void);
void Test_03_02_REF_LIB_Season_Booking(void);
void Test_03_03_REF_LIB_Season_Booking(void);

/*REF LIBRARY API - season delete*/
void Test_04_01_REF_LIB(void);
void Test_04_02_REF_LIB(void);

/*REF LIBRARY API - stop recording*/
void Test_05_01_REF_LIB(void);

/*REF LIBRARY API - Delete Reminders*/
void Test_06_01_REF_LIB(void);
void Test_06_02_REF_LIB(void);
void Test_06_03_REF_LIB(void);

/*REF LIBRARY API - pause PDL asset*/
void Test_07_01_REF_LIB(void);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
/* Transcode booking for booking type as vod */
void Test_07_02_REF_LIB(void);
#endif

/* Delete recordings and retain season bookings */
void Test_08_01_REF_LIB(void);
void Test_08_02_REF_LIB(void);
void Test_08_03_REF_LIB(void);
void Test_08_04_REF_LIB(void);

#ifdef ENABLE_SYNC_AND_GO
/* Update Transcode Queue Position */
void Test_09_01_REF_LIB(void);
void Test_09_02_REF_LIB(void);
void Test_09_03_REF_LIB(void);
void Test_09_04_REF_LIB(void);
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
void Test_09_05_REF_LIB(void);
void Test_09_06_REF_LIB(void);
void Test_09_07_REF_LIB(void);
void Test_09_08_REF_LIB(void);
void Test_09_09_REF_LIB(void);
void Test_09_10_REF_LIB(void);
void Test_09_11_REF_LIB(void);
#endif
#endif


/* TBR bookings REF API test cases */
void Test_10_01_REF_LIB_TBR(void);
void Test_10_02_REF_LIB_TBR(void);
void Test_10_03_REF_LIB_TBR(void);
void Test_10_04_REF_LIB_TBR(void);
void Test_10_05_REF_LIB_TBR(void);
void Test_10_06_REF_LIB_TBR(void);
void Test_10_07_REF_LIB_TBR(void);
void Test_10_08_REF_LIB_TBR(void);
void Test_10_09_REF_LIB_TBR(void);
void Test_10_10_REF_LIB_TBR(void);
void Test_10_11_REF_LIB_TBR(void);
void Test_10_12_REF_LIB_TBR(void);
void Test_10_13_REF_LIB_TBR(void);
void Test_10_14_REF_LIB_TBR(void);
void Test_10_15_REF_LIB_TBR(void);

/* VOD bookings REF API test cases */
void Test_11_01_REF_LIB_VOD(void);
void Test_11_02_REF_LIB_VOD(void);
void Test_11_03_REF_LIB_VOD(void);

/* Credential API test cases */
void Test_01_01_REF_HOUSEHOLD(void);
void Test_01_02_REF_HOUSEHOLD(void);
void Test_01_03_REF_HOUSEHOLD(void);

/*Ref planner notification*/
void Test_01_REF_Planner_Notification(void);
void Test_02_REF_Planner_Notification(void);
void Test_03_REF_Planner_Notification(void);
void Test_04_REF_Planner_Notification(void);
void Test_05_REF_Planner_Notification(void);
void Test_06_REF_Planner_Notification(void);
#ifdef ENABLE_SYNC_AND_GO
void Test_07_REF_Planner_Notification(void);
void Test_08_REF_Planner_Notification(void);
void Test_09_REF_Planner_Notification(void);
#endif

/*Ref volume change notification*/
void Test_01_REF_Volume_Notification(void);
void Test_02_REF_Volume_Notification(void);

/* REF user profile API Test Cases */
void Test_01_01_PUT_REF_USER_PROF_DPA(void);
void Test_01_02_PUT_REF_USER_PROF_DPA(void);
void Test_01_03_PUT_REF_USER_PROF_DPA(void);
void Test_01_04_PUT_REF_USER_PROF_DPA(void);
void Test_01_05_PUT_REF_USER_PROF_DPA(void);
void Test_01_06_PUT_REF_USER_PROF_DPA(void);
void Test_01_07_PUT_REF_USER_PROF_DPA(void);
void Test_01_08_PUT_REF_USER_PROF_DPA(void);
void Test_01_09_PUT_REF_USER_PROF_DPA(void);
void Test_01_10_GET_REF_USER_PROF_DPA(void);
void Test_01_11_GET_REF_USER_PROF_DPA(void);
void Test_01_12_GET_REF_USER_PROF_DPA(void);
void Test_01_13_GET_REF_USER_PROF_DPA(void);
void Test_01_14_GET_REF_USER_PROF_DPA(void);
void Test_01_15_POST_REF_USER_PROF_DPA(void);
void Test_01_16_POST_REF_USER_PROF_DPA(void);
void Test_01_17_POST_REF_USER_PROF_DPA(void);
void Test_01_18_DELETE_REF_USER_PROF_DPA(void);
void Test_01_19_DELETE_REF_USER_PROF_DPA(void);
void Test_01_20_DELETE_REF_USER_PROF_DPA(void);
void Test_01_21_PUT_REF_USER_PROF_LOCK_DPA(void);
void Test_01_22_PUT_REF_USER_PROF_LOCK_DPA(void);
void Test_01_23_PUT_REF_USER_PROF_LOCK_DPA(void);
void Test_01_24_PUT_REF_USER_PROF_LOCK_DPA(void);
void Test_01_25_PUT_REF_USER_PROF_LOCK_DPA(void);
void Test_01_26_DELETE_REF_USER_PROF_LOCK_DPA(void);
void Test_01_27_DELETE_REF_USER_PROF_LOCK_DPA(void);
void Test_01_28_DELETE_REF_USER_PROF_LOCK_DPA(void);
void Test_01_29_POST_REF_USER_PROF_LOCK_DPA(void);
void Test_01_30_POST_REF_USER_PROF_LOCK_DPA(void);
void Test_01_31_POST_REF_USER_PROF_LOCK_DPA(void);
void Test_01_32_POST_REF_USER_PROF_LOCK_DPA(void);
void Test_01_33_POST_REF_USER_PROF_LOCK_DPA(void);
void Test_01_34_GET_REF_USER_PROF_SETTING_NAME_DPA(void);
void Test_01_35_PATCH_REF_USER_PROF_SETTING_DPA(void);
void Test_01_36_PUT_REF_USER_PROF_SETTING_DPA(void);
void Test_01_37_POST_REF_USER_PROF_LOCK_SYNC_DPA(void);

/* REF playout notification */
void Test_01_REF_Playout_Notification(void);
void Test_02_REF_Playout_Notification(void);

#ifdef ENABLE_VWS_MEMORY_PROFILING
/* REF API Memory Usage Test Cases */
void Test_REF_TEST_MEMORY_USAGE(void);
#endif
#ifdef FEATURE_PRIVATE_REF_API
void Test_REF_PRIVATE_DATE_AND_TIME_INFORMATION(void);
void Test_REF_PRIVATE_DIRECTORY_DB_NAMES(void);
#endif /* FEATURE_PRIVATE_REF_API */
#endif

/* PPS API Test Cases */
void Test_01_01_PPS(void);
void Test_01_02_PPS(void);
#ifdef ENABLE_RCE_SUPPORT
void Test_01_03_PPS(void);/* pps test case for RCE feature (bookmark) */
#endif
void Test_01_04_PPS(void);
void Test_01_05_PPS(void);
void Test_01_06_PPS(void);
void Test_01_07_PPS(void);
void Test_01_08_PPS(void);
void Test_01_09_PPS(void);
void Test_01_10_PPS(void);
void Test_01_11_PPS(void);
void Test_01_12_PPS(void);
void Test_01_13_PPS(void);
void Test_01_14_PPS(void);
void Test_01_15_PPS(void);
void Test_01_16_PPS(void);
void Test_01_17_PPS(void);
void Test_01_18_PPS(void);
void Test_01_19_PPS(void);
void Test_01_20_PPS(void);
void Test_01_21_PPS(void);
void Test_01_22_PPS(void);
void Test_01_23_PPS(void);
void Test_01_24_PPS(void);
void Test_01_25_PPS(void);
void Test_01_26_PPS(void);

#ifdef ENABLE_SYNC_AND_GO
void Test_01_27_PPS(void);
void Test_01_28_PPS(void);
void Test_01_29_PPS(void);
void Test_01_30_PPS(void);
void Test_01_31_PPS(void);
void Test_01_32_PPS(void);
void Test_01_33_PPS(void);
void Test_01_34_PPS(void);
void Test_01_41_PPS(void);
void Test_01_42_PPS(void);
void Test_01_43_PPS(void);
#endif
void Test_01_35_PPS(void);
void Test_01_36_PPS(void);
void Test_01_37_PPS(void);
void Test_01_38_PPS(void);
void Test_01_39_PPS(void);
void Test_01_40_PPS(void);


/* UPM API Test Cases */
void Test_01_01_UPM(void);
void Test_01_02_UPM(void);
void Test_01_03_UPM(void);
void Test_01_04_UPM(void);
void Test_01_05_UPM(void);
void Test_01_06_UPM(void);
void Test_01_07_UPM(void);
void Test_01_08_UPM(void);
void Test_01_09_UPM(void);
void Test_01_10_UPM(void);
void Test_01_11_UPM(void);
void Test_01_12_UPM(void);
void Test_01_13_UPM(void);
void Test_01_14_UPM(void);
void Test_01_15_UPM(void);
void Test_01_16_UPM(void);
void Test_01_17_UPM(void);
void Test_01_18_UPM(void);
void Test_01_19_UPM(void);
void Test_01_20_UPM(void);
void Test_01_21_UPM(void);
void Test_01_22_UPM(void);
void Test_01_23_UPM(void);
void Test_01_24_UPM(void);
void Test_01_25_UPM(void);
void Test_01_26_UPM(void);
void Test_01_27_UPM(void);
void Test_01_28_UPM(void);
void Test_01_29_UPM(void);
void Test_01_30_UPM(void);
void Test_01_31_UPM(void);
void Test_01_32_UPM(void);
void Test_01_33_UPM(void);
void Test_01_34_UPM(void);
void Test_01_35_UPM(void);
void Test_01_36_UPM(void);
void Test_01_37_UPM(void);
void Test_01_38_UPM(void);
void Test_01_39_UPM(void);
void Test_01_40_UPM(void);
void Test_01_41_UPM(void);
void Test_01_42_UPM(void);
void Test_01_43_UPM(void);

/* JSPA API Test Cases */
void Test_01_01_JSPA(void);
void Test_01_02_JSPA(void);
void Test_01_03_JSPA(void);
void Test_01_04_JSPA(void);
void Test_01_05_JSPA(void);
void Test_01_06_JSPA(void);
void Test_01_07_JSPA(void);
void Test_01_08_JSPA(void);
void Test_01_09_JSPA(void);
void Test_01_10_JSPA(void);
void Test_01_11_JSPA(void);
void Test_01_12_JSPA(void);
void Test_01_13_JSPA(void);
void Test_01_14_JSPA(void);
void Test_01_15_JSPA(void);
void Test_01_16_JSPA(void);
void Test_01_17_JSPA(void);
void Test_01_18_JSPA(void);
void Test_01_19_JSPA(void);
void Test_01_20_JSPA(void);
void Test_01_21_JSPA(void);
void Test_01_22_JSPA(void);
void Test_01_23_JSPA(void);
void Test_01_24_JSPA(void);
void Test_01_25_JSPA(void);
void Test_01_26_JSPA(void);
void Test_01_27_JSPA(void);
void Test_01_28_JSPA(void);
void Test_01_29_JSPA(void);
void Test_01_30_JSPA(void);
void Test_01_31_JSPA(void);
void Test_01_32_JSPA(void);
void Test_01_33_JSPA(void);
void Test_01_34_JSPA(void);
void Test_01_35_JSPA(void);
void Test_01_36_JSPA(void);
void Test_01_37_JSPA(void);
void Test_01_38_JSPA(void);
void Test_01_39_JSPA(void);
void Test_01_40_JSPA(void);
void Test_01_41_JSPA(void);
void Test_01_42_JSPA(void);
/* JSPA CMAF API Test cases */
void Test_01_43_JSPA(void);
void Test_01_44_JSPA(void);
void Test_01_45_JSPA(void);
void Test_01_46_JSPA(void);
void Test_01_47_JSPA(void);
#endif /* __VWS_TEST_INTERNAL_H__ */

