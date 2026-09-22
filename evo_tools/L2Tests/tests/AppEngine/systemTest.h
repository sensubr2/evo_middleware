/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#ifndef SYSTEM_TEST_H
#define SYSTEM_TEST_H

#include "core_4_0CommonMock.h"
#include "Client_CfgCommonMock.h"
#include "AppEngineClientdefMock.h"
#include "storage_utilCommonMock.h"
#include "AppEngineCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <nds/xstd.h>

#include "type.h"
#include "device.h"

/*HDI includes*/
#include "hditype.h"
#include "hdievent.h"

#ifdef FEATURE_EPG_ADS
#include "dltypes.h"
#include "dynamiclite.h"
#endif

#include "xtv1_037.h"
#include "x37_init.h"

#if ((defined FEATURE_LIVE_DB_SUPPORT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
#include "pcdbif.h"
#endif

#ifdef FEATURE_CONTENT_STREAMING
#include "uplayer.h"
#endif

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
#include "apigfx.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apihdtv.h"
#include "apidld.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiusrio.h"
#include "apirtc.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"
#include "apimodem.h"
#include "apinvram.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "content_util.h"
#include "ucos.h"
#undef ERR_NO_CARRIER
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif

#ifdef ALIGN_WITH_OVP
#include "vg_dsam.h"
#include "vgc_dsam.h"
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*msp header*/
#include "msptypes.h"
#include "mspif.h"
#include "api_upnp.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/* Girgit */
#include "gimtypes.h"

/*appmgr header files*/
#include "appmgr.h"
#include "appmgrevent.h"

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "parental.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "blocked.h"
#include "videoguard.h"
#include "context.h"
#include "system.h"
#include "stream.h"
#include "usermonitoring.h"
#include "favourites.h"
#include "onsim.h"
#include "hidef.h"
#include "purchase.h"
#include "xtvsim.h"
#include "autofav.h"
#include "swdownload.h"
#include "remotercsaction.h"
#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE) || defined(FEATURE_AUTO_FAVOURITES)
#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#include "preintottapp.h"
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */
#include "timebasedblock.h"
#include "appip.h"
#include "appevent.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "xtvmanrec.h"
#include "pmm.h"
#include "housekeeping.h"
#include "ip.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "switchback.h"
#include "clientdef.h"

#include "apidev.h"
#include "pluggabledevice.h"
#include "apihash.h"
#ifdef FEATURE_DYNAMIC_RETURNPATH
#include "wifi.h"
#endif /* FEATURE_DYNAMIC_RETURNPATH */

#ifdef FEATURE_UPNP_MEDIASERVER
#include "remoteaction.h"
#include "remotecdsaction.h"
#endif /*FEATURE_UPNP_MEDIASERVER*/

#ifdef FEATURE_LUMINOSITY_CONTROL
#include "luminosity.h"
#endif
#ifdef ENABLE_UPNP_CLIENT
#include "upnpclient.h"
#endif

#include "ppm.h"
#if (defined FEATURE_SYNC_AND_GO && defined FEATURE_UNIFIED_PLANNER_SUPPORT)
#include "ppm_requestor.h"
#endif
/*LPS*/
#include "lpsapi_util.h"
/* For Logger */
#include "applog.h"

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#include "vwss_sp_ccs_notification.h"
#ifdef ENABLE_REF_API_SUPPORT
#include "vwss_sp.h"
#include "vwss_sp_common.h"
#include "systemutil_json.h"
#include "vwss_sp_ref_devices.h"
#include "appeng_tms.h"
#endif /* ENABLE_REF_API_SUPPORT */
#endif

#if defined(FEATURE_METADATA_IMAGE_CACHING) || defined(FEATURE_ENC)
/* CMCF Inc */
#include "systemtime.h"
#include "systemlocator.h"

/* MDM Specific includes. */
#include "apimdm.h"
#endif

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
#include "mgwclient.h"
#endif

#ifdef ALIGN_WITH_OVP
#include "cloud_sync.h"
#endif


#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
#include "caservicemapping.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_sanity_check_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#ifdef ENABLE_FP_MONITORING
#include "fpmonitor.h"
#endif /* ENABLE_FP_MONITORING */

#ifndef LISTENR_TYPE_HDMI
#define LISTENR_TYPE_HDMI 0x00000000
#endif

#ifndef HDMI_DVI_HOTPLUG_DISCONNECTED
#define HDMI_DVI_HOTPLUG_DISCONNECTED 0x00000001
#endif

typedef STATUS (*HDMIEventHandler)(ULONG listener_type, ULONG event);

void ENGAPISystemRegisterHDMIEventHandler(HDMIEventHandler handler);
STATUS SYSTEM_HDMIEventHandler(_in_ ULONG event, _in_ void *payload);

#ifdef __cplusplus
}
#endif

#include <gmock/gmock.h>
#include <gtest/gtest.h>

class AppEngineSystemMultiMock : public Core_4_0CommonMock,
                                 public core_4_0Client_cfgMock,
                                 public AppEngineClientdefMock,
                                 public storage_utilCommonMock,
                                 public AppEngineCommonMock
{
public:
    AppEngineSystemMultiMock();
    ~AppEngineSystemMultiMock() override;
};

class AppEngineSystemTest : public EvoBaseFixture<AppEngineSystemMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    Core_4_0CommonMock &GetCoreMock();
    core_4_0Client_cfgMock &GetClientCfgMock();
    AppEngineClientdefMock &GetClientdefMock();
    storage_utilCommonMock &GetStorageMock();
    void SetUpFPMonitorMocks(const UBYTE *nit_data, size_t nit_size);
    void ApplySanctionState();
    void ClearSanctionState();
    void ExpectMuteToggleFlow(BOOLEAN initially_muted);
    void ExpectVolumeChangeFlow(APP_KEY_STATE key_state, BYTE current_level);

    static STATUS CaptureHdmiEvent(ULONG listener_type, ULONG event);

    static ULONG s_callback_count;
    static ULONG s_last_listener_type;
    static ULONG s_last_event;
};

#endif /* SYSTEM_TEST_H */
