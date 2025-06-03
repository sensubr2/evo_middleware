/*
 * Copyright (c) Synamedia Limited 2024
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * periodicrebootMock.h
 * ============================
 *
 * @Author - Sajith Kumar
 * @Created date - 21-03-2025
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for periodicreboot.c file. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef PERIODICREBOOT_MOCK_HEADER
#define PERIODICREBOOT_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original periodicreboot.c file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif


#include <time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "type.h"
#include "device.h"

/* XTV includes  */
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apidld.h"
#include "appmgr.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "transportstream.h"
#include "istorage.h"
#include "system.h"
#include "appevent.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvappinit.h"
#include "periodicreboot.h"
#include "streamstate.h"

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */

/* For Logger */
#include "appenglog.h"


/* Copied from the Actual Source file.
   Number of seconds to delay the STB reboot to ensure the persistent data is preserved */
#ifndef STB_ZAPPER
    #define PERIODIC_REBOOT_TIME_DLY            (300)
#else
    #define PERIODIC_REBOOT_TIME_DLY            (100)
#endif

/* Number of seconds to check periodic reboot condition before MPRT */
#define PERIODIC_REBOOT_INTERVAL_CHECK          (300)

/* number of seconds to check periodic reboot condition on MPRT */
#define PERIODIC_REBOOT_INTERVAL_CHECK_ON_MPRT  (60)
/* Copy from Source File Ends */

#define TEST_LAST_AUDIO_OUTPUT_LEVEL                            (75)
#define TEST_LAST_TUNED_CHANNEL                                 (100)
#define TEST_LAST_REBOOT_TIME                                   (10000)
#define TEST_MAX_CHANNEL                                        (1000)
#define TEST_LAST_VIEWED_POSITION                               (150)
#define TEST_PERIODIC_REBOOT_CONTROL_STATUS_OUT_OFF_RANGE       (99)

typedef enum  _PERIODIC_REBOOT_CONTROL_STATUS
{
    PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE = 0,   /* when user presses any key to dismiss the reboot.*/
    PERIODIC_REBOOT_CONTROL_STATUS_AUTO_SNOOZE = 1,     /* when EPG is in non-presentable state.his happens when Text OSD is already displayed which is priority*/
    PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT = 2,         /* when user does not respond.This will enable the reboot to happen*/
}PERIODIC_REBOOT_CONTROL_STATUS;

BOOLEAN APPBASE_IsBoxWithinOperatingPeriod(_in_ ULONG start_time, _in_ ULONG end_time);
void OSTimeDly(USHORT ticks);

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class AppEngine_periodicRebootMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_periodicRebootMock(){}

    /* Mock APIs */
    MOCK_METHOD(STATUS, CLIENT_GetDefaultPeriodicRebootSettings, (PERIODIC_REBOOT_SETTINGS *settings), ());
    MOCK_METHOD(STATUS, APISetCoreConfigParam, (CORE_CONFIG_PARAM param, TAG config_data), ());
    MOCK_METHOD(STATUS, ENGAPIAppBaseGetCurrentUTCTimeAsLong, (ULONG *ansi_time), ());
    MOCK_METHOD(void, APIResetSTB, (), ());
    MOCK_METHOD(STATUS, TIMEUTIL_ClearTimer, (TIMEUTIL_TIMER *timer), ());
    MOCK_METHOD(ULONG,     APPBASE_ConvertHoursToSeconds, (USHORT hours), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetPeriodicRebootInfo, (STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutPeriodicRebootInfo, (STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info), ());
    MOCK_METHOD(USHORT, CLIENT_GetInvalidPseudoChannelNumber, (), ());
    MOCK_METHOD(ULONG, APPBASE_GetTimeFromBootup, (), ());
    MOCK_METHOD(BOOLEAN, APPBASE_IsSystemTimeAvailable, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetSTBOpertingMode, (OPERATING_MODES *stbMode), ());
    MOCK_METHOD(BOOLEAN, APPBASE_IsBoxWithinOperatingPeriod, (ULONG start_time, ULONG end_time), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamStateGetCurrentDecoderInfo, (XCONNECTION * xconnection, STREAM_TYPE * stream_type), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamStateGetPlayPosition, (XCONNECTION xconnection, LONG *position), ());
    MOCK_METHOD(STATUS, ENGAPIStreamStateGetCurrentDecoderLocator, (LOCATOR *locator), ());
    MOCK_METHOD(XSTATUS, ENGAPIXtvEimSetXTVLastPlaybackPosition, (LOCATOR *event_locator, XULONG last_playback_position), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetMuteState, (BOOLEAN *is_mute), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetAudioVolume, (USHORT *percentage_level), ());
    MOCK_METHOD(STATUS, APIGetTicksSinceLastKeyPress, (ULONG *num_ticks), ());
    MOCK_METHOD(STATUS, XTVEIM_GetCurrentXTVEventInfo, (XTV_EVENT_FILTER *xtv_filter, BOOLEAN *event_scheduled, _out_ ULONG *duration_to_start, ULONG *event_duration), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetBookedProgramAlertTime, (  USHORT* booked_program_alert_time), ());
    MOCK_METHOD(void, OSTimeDly, (USHORT ticks), ());
    MOCK_METHOD(STATUS, TIMEUTIL_SetTimer, (TIMEUTIL_TIMER *timer), ());
    MOCK_METHOD(APPLICATION_TYPE, ENGAPIStatesGetApplicationType, (), ());
    MOCK_METHOD(STATUS, APISendSelfEvent, (ULONG event, void *payload, int payload_length), ());
#ifdef FEATURE_AMS
    MOCK_METHOD(STATUS, AMSDATA_PostBootUpData, (AMS_BOOTUP_DATA *bootup_data), ());
#endif
#ifdef FEATURE_XTV_TWO_STEP_INIT
    MOCK_METHOD(ENGINE_SYSTEM_STATE, SYSTEM_GetEngineState, (), ());
#endif
#ifdef SAFEC_LIB_SUPPORT
    MOCK_METHOD(errno_t, memcpy_s, (void *dest, rsize_t destsz, const void *src, rsize_t count), ());
    MOCK_METHOD(errno_t, strcpy_s, (char *dest, rsize_t dmax, const char *src), ());
    MOCK_METHOD(errno_t, memcmp_s, (const void *dest, rsize_t destsz, const void *src, rsize_t count, int *diff), ());
    MOCK_METHOD(errno_t,memset_s, (void *s, rsize_t smax, int c, rsize_t n),());
    MOCK_METHOD(size_t, strnlen_s, (const char *str, size_t maxlen), ());
    MOCK_METHOD(errno_t, strstr_s, (char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring), ());
    MOCK_METHOD(errno_t, strncpy_s, (char *dest, rsize_t destsz, const char *src, rsize_t count), ());
#endif /* SAFEC_LIB_SUPPORT */
};

#endif /* PERIODICREBOOT_MOCK_HEADER */