/*****************************************************************************
*  Copyright (c) 1995  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 1.0
*  Task/Module Name    :  Service Monitor
*  File Name           :  apisvm.c
*  Author              :  John Wood
*  Originated          :  11/01/95
*
*  Description         :  source file for the API functions relating to
*                      :  the Service Monitor Task.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.120  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:32  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h> /* for memcpy */
#include <stdio.h> /*For snprintf */
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdinvram.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdiusrio.h"
#include "hdisys.h"
#include "hdiipstr.h"
#ifdef CDI
#include "hdishim_av.h"
#include "shimip.h"
#include "hdishim_common.h"
#ifdef ENABLE_RF_RCU_SUPPORT
#include "hdishim_rf4ce.h"
#endif
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidev.h"
#include "apigui.h"
#include "apigfx.h"
#include "apihdtv.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apicc.h"
#include "apicontext.h"
#ifdef ENABLE_CONFIG_DOC_SUPPORT    /* ULive01481504 */
#include "apievent.h"
#include "apidbm.h"
#endif
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apirtc.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "dldevent.h"
#include "dvb.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "strlib.h"
#include "cmi_cmm.h"
#include "netutils.h"
#include "ip_util.h"
#include "power_mgr.h"
#include "dbm_svm.h"

#ifdef ENABLE_WIFI_SUPPORT
#include "trwifidev.h"
#endif
#include "rtc.h"
#include "oob.h"
#include "cal_sienq.h"
#ifdef CLOSED_CAPTIONS_USED
#include "ccfont.h"
#include "cctypes.h"
#include "gfxwrap.h"
#endif /* CLOSED_CAPTIONS_USED */
#if(defined ENABLE_USB_XTVLITE_SUPPORT || defined ENABLE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
#include "osw_iface.h"
#include "osw_pnp.h"
#endif
#if defined(ENABLE_CENTER_CUT_MODE) || defined (CORE_STEREOSCOPIC_3D_SUPPORT) || defined (HDTV)
#include "ed_edid.h"
#include "hdtv.h"
#endif /*ENABLE_CENTER_CUT_MODE*/

#ifdef ENABLE_PING_UTIL
#include "utilevent.h"
#endif /*ENABLE_PING_UTIL */

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_common.h"
#include "svmhnsm.h"
#endif
/* Intramodule includes */
#include "svmcmpnt.h"
#include "svmar.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svmopctl.h"
#include "res_mang.h"
#include "servctrl.h"
#include "svmnvram.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "compctrl.h"
#include "svmerrs.h"
#include "svmvideo.h"
#include "svmaudio.h"
#include "stepscan.h"
#include "hdwrctrl.h"
#include "eitscan.h"
#include "ipsthdlr.h"
#include "nwplbsi.h"
#include "nwctrl.h"
#include "svmcontext.h"
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#include "svmhybrid.h"
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
#include "null_cons_desc.h"

#include "type2str.h"
#if defined(ENABLE_REF_API_SUPPORT) && defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT)
#include "vwss_sp_ref_volume_notification.h"
#endif
#include "xsystem_mode.h"

#define API_TIMEOUT 150 /* 1.5 SECONDS */
#define SHIFT_8_BITS    (8)
#define INVALID_DISPLAY_MODE    (-1)
#define DUMMY_TASK      (0xFF)
#define CORE_NVRAM_UBYTE_MAX 0xFF
#define CORE_NVRAM_ULONG_MAX 0xFFFFFFFF
#ifdef FEATURE_DEBUG_DIAGNOSTICS
#define DIAGNOSTICS_RESERVED_LENGTH (54)
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#define API_SVM_MIN_WAIT_TIME   300
#define AUDIO_ENCODED_MPEG      (0x00000001U)
#define AUDIO_ENCODED_DVD_LPCM  (0x00010000U)

/*kept the maximum timeout as 10s to provide enough time to close all the devices*/
#define HDW_CTRL_MSG_SYNC_POST_TIMEOUT 1000

/*xsystem mode switching timeout*/
#define SWITCH_XSYSTEM_MODE_TIMEOUT 1000

/*kept the maximum timeout as 10s to provide enough time to close the devices*/
#define AUDIO_RESOURCE_ACQ_REL_TIMEOUT 1000

typedef struct home_ts__semaphore
{
    OS_EVENT *semaphore;
    BOOLEAN initialised;    /* ensures semaphore created only once */
    UBYTE locked;            /* to know if semaphore is already locked */
    UBYTE task_id;            /* to allow the same task calling lock several times */
}HOME_TS_SEMAPHORE;

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
USHORT f_current_Installation_Mode = INVALID_MODE;
#endif


/* ULive01121467 */
VIDEO_STOP_MODES f_default_video_stop_mode = FZ_BLACK;

/* global variables */
SERVICE_REF registered_home_ts[MAX_NUM_OF_HOME_TS_REGISTERED] = {{0,0,0}};
UBYTE num_of_ts_id_registered = 0;

#ifdef HOME_TS_MON_ENHANCEMENT
/*This is a variable accessed by multiple tasks. So has to be accessed after obtaining lock*/
BOOLEAN home_ts_monitoring_running = FALSE;
#endif /* HOME_TS_MON_ENHANCEMENT */
extern USHORT null_network_id;
extern USHORT null_ts_id;
extern XLOCATOR xc_null_src_xlocator;
extern XLOCATOR xc_null_dest_xlocator;
extern ISO639 NO_LANGUAGE;

#ifdef HOME_TS_MON_ENHANCEMENT
/* semaphore structure */
static HOME_TS_SEMAPHORE hts_sync = {
    NULL,
    FALSE,
    0,
    0
};
#endif

#ifndef AR_BACKWARD_COMPATIBILITY
static BOOLEAN f_video_plane_enabled = FALSE;
STATUS ControlVideoPlane(DEVICE_NO decoder, VIDEO_PLANE_CONTROL video_plane_ctrl);
#endif /*AR_BACKWARD_COMPATIBILITY*/

/* Event handler structure */
typedef struct ip_stream_type_handler
{
    ULONG stream_type;
    STATUS (*Handler)(void *payload);
}IP_STREAM_TYPE_HANDLER;

static STATUS ActionCMDCDataHandler(void *payload);
static STATUS ActionSIDataHandler(void *payload);
static STATUS ActionOIGDataHandler(void *payload);

static STATUS DHCP_Registration(void);

static void DisableEitServicesByDevileryType(EIT_LIST_TYPE eit_list_type);

static IP_STREAM_TYPE_HANDLER svm_ip_stream_type_handler[] =
{
    {IP_STREAM_TYPE_CMDC_DATA, ActionCMDCDataHandler},
    {IP_STREAM_TYPE_SI_DATA, ActionSIDataHandler},
    {IP_STREAM_TYPE_OIG_DATA, ActionOIGDataHandler},
    {IP_STREAM_TYPE_INVALID, NULL}
};

static DELIVERY_DESC manual_tune_deliv_desc;
#ifndef ENABLE_IP_MPF_SUPPORT
STATUS SetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type);
STATUS GetNetworkParameters(NETWORK_PARAMETERS *net_params, NW_DEV_TYPE nw_dev_type);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
STATUS SetNetworkParametersEx(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type, NW_DEV_TYPE nw_dev_type);
#endif
#endif /* ENABLE_IP_MPF_SUPPORT */
/* Function prototypes */
extern STATUS NetworkInterfaceReset(UBYTE *iface_name);

#ifdef  ENABLE_SUBT_SUPPORT
static BOOLEAN IsSubCCPrefValid(SUBTITLE_USER_PREF sub_user_pref);
static STATUS EnquireCurrentSubtitleInfo( XCONNECTION     xconnection,
                                             SUBTITLE_INFO * subtitle_info
                                           );
#endif /* ENABLE_SUBT_SUPPORT */
static STREAM_ENCODING_TYPE ConvertStreamType(UBYTE dvb_stream_type, COMPONENT_TYPE comp_type);
static void RegisterSIMonitoringTS(SERVICE_REF *service_ref, UBYTE num_of_ts);
STATUS ConvertApiFecInnerToHdiFecRates(UBYTE fec_inner, FEC_RATES *fec_rate);
STATUS ConvertApiFecRatesToHdiSpreadingFactor(UBYTE spreading_factor, FEC_RATES *fec_rate);
STATUS ConvertApiQamToHdiQamType(UBYTE modulation, CABLE_QAM_MODE *qam);
STATUS SvmGetManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc);
STATUS ConvertHdiPolarisationToApiPolarisation(POLARISATION polarize, UBYTE *polarization);
STATUS HomeTSStatusGetLock(void);
STATUS HomeTSStatusFreeLock(void);
#ifdef ENABLE_SATCR_SUPPORT
extern STATUS SetSatCRUserBandInfo(SATCR_USERBAND_INFO *satcr_ub_info, USHORT network_id);
#endif /* ENABLE_SATCR_SUPPORT */

static DISPLAY_MODE f_current_display_mode = (DISPLAY_MODE)INVALID_DISPLAY_MODE;
static STATUS ConvertApiFrontEndTypeToCoreFrontEndType(RF_FRONT_ENDS *rf_frontend,
                                                      FRONTEND_TYPE frontend_type);

#ifdef ENABLE_USB_FRONTEND_SUPPORT
STATUS ConvertAPIFrontEndModeToCoreMode(PNP_TUNER_MODE api_fe_mode,ULONG *core_fe_mode);
extern STATUS XCCheckTunerExists(PRODUCER_DEV_TYPE desc_type);
#endif
#ifdef CORE_FUTURE_USE
static STATUS APIEnquirySTBIdentity(STB_IDENTITY *identity);
#endif /* CORE_FUTURE_USE */

#ifndef AR_BACKWARD_COMPATIBILITY
STATUS APIGetVideoPlaneEnableStatus(BOOLEAN *video_plane_enabled);
#endif

#ifdef CDI
HDI_STATUS HDISHIM_SetSatSingleRFInletMode(BOOLEAN bSingleRFInletModeFlag);
#endif

#ifdef ENABLE_PING_UTIL
static USHORT GetUniquePingHandle(void);
#endif /* ENABLE_PING_UTIL */

/* CQ955935 */
static STATUS MapCoreSTBPropertyToHDIProperty(ULONG property, ULONG *hdi_property);

#ifdef ENABLE_CAL_SUPPORT
/* CQ1266623 */
#define CAL_MAX_PORT_STR_LEN (6)

extern void ConvertInetToAscii(ULONG ip_addr, UBYTE *ip_addr_string);

typedef void (*CreateURL)(DELIVERY_DESC *tuning_data, UBYTE *server_loc);
static STATUS CreateAndSetCMDCServerLocation(DELIVERY_DESC *tuning_data);
static void ConstructCMDCServerAddress_IPAddress(DELIVERY_DESC *tuning_data, UBYTE *server_loc);
static void ConstructCMDCServerAddr_Hostname(DELIVERY_DESC *tuning_data, UBYTE *server_loc);
static STATUS ConstructCMDCServerURLFromDelivery(DELIVERY_DESC *tuning_data, MEMORY_TAG tag) ;

static CreateURL f_URLCreation_Delegate[]={
                                       ConstructCMDCServerAddress_IPAddress,
                                       ConstructCMDCServerAddr_Hostname
                                       };

static STATUS CreateAndSetCMDCServerLocation(DELIVERY_DESC *tuning_data);
extern STATUS Cal_GetRestartCatchupCapabilities(RESTART_CATCHUP_PROPERTY req_type, void* req_obj, void* resp_obj);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
extern void Cal_GetLastInBandEventListCacheTime(UBYTE *diagnostics_info, USHORT buffer_size);
extern void Cal_GetEventListCacheInfo(UBYTE *diagnostics_info, USHORT buffer_size);
extern void GetLastServiceListCacheTime(UBYTE *diagnostics_info, USHORT buffer_size);
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
#endif /*ENABLE_CAL_SUPPORT*/

#ifdef ENABLE_NWFILE_PLAYBACK
static STATUS SVMABRGetDiagnosticParameter(XCONNECTION xconn , void* diagnostic_info );

extern NWF_DIAG_ERROR_INFO nwf_diagnotics_val;
#endif /*ENABLE_NWFILE_PLAYBACK*/

static STATUS HandleSelectOverrideLanguage(XCONNECTION xconn, ISO639 *language,
                                 COMPONENT_OVERRIDE_SELECTION_INFO *info);

/* ULive01121467 */
VIDEO_STOP_MODES GetCurrentDefaultFreezeFrameMode(void);

/*ULive01292475 [Onsite 3.0 ] STB Doesn't acquire  Service group Discovery on Autoscan .*/
STATUS  StopServiceGroupDiscoveryConnection(void);
extern STATUS FreeSGDConnection(void);
extern BOOLEAN IsSGDConnectionActive(void);

/* ULive01481504 */
/* This feature looks like it could be enabled for all projects that are using ENABLE_CONFIG_DOC_SUPPORT, however,
this is not actually happening based on this define alone, its also being controlled from ipstdhdlr's svm_ip_stream_type_handler */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
#ifdef CORE_CONFIG_IP_SERVICE_LIST_TIMEOUT
#define OIG_SERVICE_LIST_TIMEOUT CORE_CONFIG_IP_SERVICE_LIST_TIMEOUT  /* in ticks */
#else
#define OIG_SERVICE_LIST_TIMEOUT (5*50)
#endif

typedef void (*SERVICE_LIST_TIMEDOUT_CB)(void);

static ULONG f_oig_si_service_list_timer_id = INVALID_TIMER_ID;
static SERVICE_LIST_TIMEDOUT_CB f_oig_si_service_list_timeout_cb = NULL;

static void SetOIGSiServiceListTimer(void);
static ULONG SetOIGSiTimer(ULONG delay, ULONG msg_ev);
static void HandleOIGSiServiceListTimeOut(void);
void RemoveOIGSiServiceListTimer(void);
static void SetOIGSiServiceListTimerId(ULONG timer_id);
void ServiceListOIGSiAcqTimedOut(void);
static void SetOIGSiServiceListTimeoutCB(SERVICE_LIST_TIMEDOUT_CB callback);
extern USHORT DBM_GetBouquetId(void);
extern OS_EVENT* GetDestinationAppQueue(void);
#endif

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
extern BOOLEAN CORE_IsBoxInIPMultiCastOTTMode(void);
#define CORE_EV_IPMC_SERVICE_LIST_TIMED_OUT    0x00000036UL
#ifdef CAL_CONFIG_DOC_SUPPORT
extern void SetConfigDocTimer(ULONG delay, ULONG msg_ev);
#endif/*CAL_CONFIG_DOC_SUPPORT*/
#endif /*FEATURE_UNIFIED_PROFILE_SUPPORT*/


static STATUS IsValidInputParams(NETWORK_SEARCH_CONFIG *config);

static STATUS StartTuningMonitoring ( TUNING_MONITORING_INFO* tuning_mon_info,
                                     XCONNECTION* xconnection );

#ifdef FEATURE_DEBUG_DIAGNOSTICS
static STATUS FillServiceListandEventListCacheInfo(UBYTE *diagnostics_info, USHORT buffer_size);
#ifdef IP_STACK_USED
extern FetchIfaceStatisticsDiagnosticInfo(UBYTE * buf,USHORT buffer_size);
#endif
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern DIAG_HANDLER_STATUS EthernetNetworkInfoDiagHandlerEx(DIAGNOSTIC_TYPE diagnostic_type,
                                                            DIAGNOSTIC_PARAMETER* diagnostic_parameter,NW_DEV_TYPE nw_dev_type);
#endif
#ifdef FEATURE_MTBF_SUPPORT
extern BOOLEAN g_mail_led_indicator_status;
#endif
static STATUS FetchAmsDiagnosticInfo(UBYTE * buf,USHORT buffer_size);

STATUS SvmSetManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc);

extern HDI_STATUS SHIM_HDIGetSignalBERXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no,
        uint32_t *error_count_p, uint32_t *count_window_p, FEC_RATES *locked_fec_rate);
/*******************************************************************************
 *
 *  Function Name : APICurrentServiceStatus
 *  Description   : Obtain the current service and the status of the service
 *
 *  Parameters    : OUT: service, status
 *  Changes       : service, status
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APICurrentServiceStatus(SERVICE_REF *service, SERVICE_STATUS *status, XCONNECTION xconnection)
{
    STATUS out_status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICurrentServiceStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((service == NULL) || (status == NULL))
    {
        out_status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)XCGetLock();
        (void)XCGetCurrentServiceRef(xconnection, service);
        if (XCGetCurrentServiceStatus(xconnection, status) == OK)
        {
            out_status = OK;
        }
        (void)XCFreeLock();
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICurrentServiceStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, out_status));

    return(out_status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetTunerStatus
 *  Description   : Returns status of the given tuner
 *
 *  Parameters    : OUT: tuner_status
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIGetTunerStatus(DEVICE_NO tuner_no, TUNER_STATUS *tuner_status)
{
    XCONNECTION xconnection;
    CORE_CONNECTION *pcc;
    HARDWARE_STATE current_hardware_state;
    STATUS out_status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTunerStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (tuner_status == NULL)
    {
        out_status = ILLEGAL_PARAMETER ;
    }
    else if (tuner_no >= (XCGetNumberOfSatFrontends() + XCGetNumberOfCableFrontends() + XCGetNumberOfDTTFrontends()))  /* valid tuner numbers are 0 or 1 */
    {
        out_status = ILLEGAL_PARAMETER;
        *tuner_status = TUNER_NOT_USED;
    }

    else
    {
        (void)XCGetLock();
        if (XCCheckTunerUsed(tuner_no, &xconnection) != OK)
        {
            *tuner_status = (TUNER_STATUS)TUNER_NOT_USED;
            out_status = OK;
        }
        else
        {
            if (XCGetCoreConnection(xconnection, &pcc) == OK)
            {
                out_status = OK;
/*CQ 01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
                if (((XC_FRONTEND_PRODUCER *)(pcc->pprod))->prod_dev_state == PROD_DEV_EXT_DISCONNECTED)
                {
                    /*Tuner is used in the xconnection but is disconnected. This can happen in case
                      of external tuners.*/
                    *tuner_status = TUNER_NON_EXISTENT;
                }
                else
#endif /* ENABLE_USB_FRONTEND_SUPPORT*/
                {
                    EnquireCurrentHardwareControlState(pcc,&current_hardware_state);
                    if (current_hardware_state == HS_SIGNAL_LOCKED)
                    {
                        *tuner_status = TUNER_LOCKED;
                    }
                    else
                    {
                        *tuner_status = TUNER_NOT_LOCKED;
                    }
                }
            }
        }
        (void)XCFreeLock();
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTunerStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, out_status));

    return(out_status);
}

STATUS APIGetRfSignalStrengthCapability(FRONTEND_TYPE frontend_type,
                    DEVICE_NO tuner_no, RF_STRENGTH_CAPABILITY *rf_strength_cap)
{
    RF_STRENGTH_CAPS strength_caps_p = {0xFF, 0xFF};
    RF_FRONT_ENDS type = (RF_FRONT_ENDS)0;
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetRfSignalStrengthCapability",\
                        "Called by task=%03lu", CORE_GET_TASK_ID));

    if (rf_strength_cap != NULL)
    {
        if(OK == ConvertApiFrontEndTypeToCoreFrontEndType(&type, frontend_type))
        {
            /* Synch call to SHIM for retrieving the tuner capabilities.
               SHIM will get this info from their cache */
            if (OK == HDIGetRfSignalStrengthCapXt(type, tuner_no, &strength_caps_p))
            {
                rf_strength_cap->signal_strength_min = strength_caps_p.signal_strength_min;
                rf_strength_cap->signal_strength_max = strength_caps_p.signal_strength_max;
                status = OK;
            }
        }

        API_SERVMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APIGetRfSignalStrengthCapability",\
                   "signal_strength_min[%d], signal_strength_max[%d]", rf_strength_cap->signal_strength_min,\
                   rf_strength_cap->signal_strength_max));
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetRfSignalStrengthCapability",\
                        "Status = 0x%X", status));

    return status;
}

STATUS APIGetTunerSignalQuality(FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no,
                               SIGNAL_QUALITY_XT *signal_quality)
{
    RF_FRONT_ENDS type = (RF_FRONT_ENDS)0;
    STATUS status = NOT_OK;
    XCONNECTION xconnection;
    CORE_CONNECTION *pcc = NULL;
    FEC_RATES lfec_rate=FEC_NONE;
    UBYTE cnr = 0;
    HDI_STATUS hdi_status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTunerSignalQuality",\
                        "Called by task=%03lu", CORE_GET_TASK_ID));

    if (NULL == signal_quality)
    {
        status = ILLEGAL_PARAMETER ;
    }
    else if (tuner_no >= (XCGetNumberOfSatFrontends() + XCGetNumberOfCableFrontends() +
             XCGetNumberOfDTTFrontends()))  /* valid tuner numbers are 0 or 1 */
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)XCGetLock();
        if (XCCheckTunerUsed(tuner_no, &xconnection) == OK)
        {
            if (XCGetCoreConnection(xconnection, &pcc) == OK)
            {
                if (OK == ConvertApiFrontEndTypeToCoreFrontEndType(&type, frontend_type))
                {
                    signal_quality->xconnection = pcc->xconnection;
                    /* Synch call to SHIM for retrieving the tuner signal strength.
                       SHIM will get this info from their cache */
                    hdi_status = HDIGetRfSignalStrengthXt(type, tuner_no,
                                       &signal_quality->signal_level);
                    /* Intializing signal level with zero on failure */
                    if (OK != hdi_status)
                    {
                        signal_quality->signal_level = 0;
                    }
                    else
                    {
                        status = OK;
                    }
                    /* Calculate the BER */
                    hdi_status = SHIM_HDIGetSignalBERXt(type,
                                   tuner_no, &signal_quality->error_count,
                                   &signal_quality->error_window, &lfec_rate);
                    /* Intializing signal margin, error count and window with zero on failure */
                    if (OK != hdi_status)
                    {
                        signal_quality->signal_margin = 0;
                        signal_quality->error_count = 0;
                        signal_quality->error_window = 0;
                    }
                    else
                    {
                        /* Calculate SNR as a measure of signal quality */
                        signal_quality->signal_margin = CalculateSNRmargin(pcc,
                                              signal_quality->error_count,
                                              signal_quality->error_window,
                                              lfec_rate);
                        status = OK;
                    }
                    /* Get CNR value */
                    hdi_status = HDIGetRfCNRXt(type, tuner_no, &cnr);
                    if (OK == hdi_status)
                    {
                        signal_quality->carrier_noise = cnr;
                        status = OK;
                    }
                    else
                    {
                        /* Intializing signal carrier noise with zero on failure */
                        signal_quality->carrier_noise = 0;
                        /* If CNR feature not supported returning status OK */
                        if (FEATURE_NOT_SUPPORTED == hdi_status)
                        {
                            status = OK;
                        }
                    }
                }
            }
        }
        (void)XCFreeLock();
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTunerSignalQuality",\
                                                     "Status = 0x%X", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetTunerStatusEx
 *  Description   : Returns status of the given tuner, takes tuner number and
 *                  type as input.
 *
 *  Parameters    : OUT: tuner_status
 *                : IN:
 *                    tuner_no: Type DEVICE_NO
 *                    frontend_type: type FRONTEND_TYPE
 *  Changes       :
 *  Returns       : OK - If all input parameters are correct
 *                  ILLEGAL_PARAMETER - If there is NULL parameter as input or
 *                  wrong input
 *
 ******************************************************************************/
STATUS APIGetTunerStatusEx(FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, TUNER_STATUS *tuner_status)
{
    XCONNECTION xconnection;
    CORE_CONNECTION *pcc;
    HARDWARE_STATE current_hardware_state;
    STATUS out_status = ERROR;
    PRODUCER_DEV_TYPE  prod_type;
    DEVICE_NO tuner_id;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTunerStatusEx", "Called by task=%03lu", CORE_GET_TASK_ID));

        do{
        if ( (tuner_status == NULL) ||
            (NOT_OK == ConvertApiFrontEndTypeToCoreType(&prod_type, frontend_type)) ||
            (NOT_OK == ConvertApiTunerNoToCoreTunerNo(prod_type, tuner_no, &tuner_id)) )
            {
                out_status = ILLEGAL_PARAMETER;
                *tuner_status = TUNER_NOT_USED;
                break;
            }

            *tuner_status = TUNER_NOT_USED;

            (void)XCGetLock();

        if (XCCheckFrontEndUsed(prod_type, tuner_id, &xconnection) != OK)
            {
                out_status = OK;
                (void)XCFreeLock();
                break;
            }

            if (XCGetCoreConnection(xconnection, &pcc) == OK)
            {
                out_status = OK;
/*CQ 01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
                if (((XC_FRONTEND_PRODUCER *)(pcc->pprod))->prod_dev_state == PROD_DEV_EXT_DISCONNECTED)
                {
                    /*Tuner is used in the xconnection but is disconnected. This can happen in case
                      of external tuners.*/
                    *tuner_status = TUNER_NON_EXISTENT;
                }
                else
#endif
                {
                    EnquireCurrentHardwareControlState(pcc,&current_hardware_state);

                    if (current_hardware_state == HS_SIGNAL_LOCKED)
                    {
                        *tuner_status = TUNER_LOCKED;
                    }
                    else
                    {
                        *tuner_status = TUNER_NOT_LOCKED;
                    }
                }

            }
            (void)XCFreeLock();


        }while(FALSE);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTunerStatusEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, out_status));

    return(out_status);
}

/*******************************************************************************
 *
 *  Function Name : ConvertApiFrontEndTypeToCoreFrontEndType
 *  Description   : Converts from API frontend type to Core RF_FRONT_ENDS
 *
 *  Parameters    : OUT: RF_FRONT_ENDS : Core frontend type
 *                : IN: frontend_type - API frontend type
 *
 *  Changes       :
 *  Returns       : OK if given producer type is correct
 *                : NOT_OK if frontype is not available or invalid
 *
 ******************************************************************************/
static STATUS ConvertApiFrontEndTypeToCoreFrontEndType(RF_FRONT_ENDS *rf_frontend,
                                                  FRONTEND_TYPE frontend_type)
{
    STATUS status = OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetRfSignalStrengthCapability",\
                                            "frontend_type[%d]", frontend_type));

    switch(frontend_type)
    {
        case SATELLITE_FRONTEND:
            *rf_frontend = SATELLITE;
            break;

        case CABLE_FRONTEND:
            *rf_frontend = CABLE;
            break;

        case TERRESTRIAL_FRONTEND:
            *rf_frontend = TERRESTRIAL;
            break;

        case IP_FRONTEND:
        case NWF_FRONTEND:
        default:
            status = NOT_OK;
            break;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetRfSignalStrengthCapability",\
                                     "rf_frontend[%d] Status[0x%X]", *rf_frontend, status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConvertApiFrontEndTypeToCoreType
 *  Description   : Converts from API frontend type to Core frontend type
 *
 *  Parameters    : OUT: prod_type : Core producer type
 *                : IN: frontend_type - API frontend type
 *
 *  Changes       :
 *  Returns       : OK if given producer type is correct
 *                : NOT_OK if frontype is not available or invalid
 *
 ******************************************************************************/
STATUS ConvertApiFrontEndTypeToCoreType(PRODUCER_DEV_TYPE* prod_type, FRONTEND_TYPE frontend_type)
{
    STATUS ret_status = OK;

    switch(frontend_type)
    {
        case SATELLITE_FRONTEND:
        *prod_type = PDT_SATFRONTEND;
        break;

        case CABLE_FRONTEND:
        *prod_type = PDT_CABLEFRONTEND;
        break;

        /* GET - IP CQ1134276*/
        case IP_FRONTEND:
/* GET 1280907, check for Memory frontend also */
/*OTT CA CQ 1495068*/
#if defined(IPSERVICE_ON_MEMORY_FRONTEND)||defined(ENABLE_ABR_LIVE_STREAMING)

         /* ASTRO 01476750*/
         *prod_type = PDT_MEMORYFRONTEND;
#else
         *prod_type = PDT_IPFRONTEND;
#endif /* IPSERVICE_ON_MEMORY_FRONTEND */
        break;

        case NWF_FRONTEND:
         /* IPTV using Network File Playback as producer are
            considered as Memory Frontend */
         *prod_type = PDT_MEMORYFRONTEND;
        break;
        /* GET - IP CQ1134276*/

        case TERRESTRIAL_FRONTEND:
         *prod_type = PDT_DTTVFRONTEND;
        break;

        case INVALID_FRONTEND:
        default:/*-lint fallthrough intentional*/
        *prod_type = PDT_UNSPECIFIED;
        ret_status = NOT_OK;
    }

    return ret_status;
}

#ifdef ENABLE_USB_FRONTEND_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ConvertAPIFrontEndModeToCoreMode
 *  Description   : This function converts the API frontend mode to Core mode
 *
 *  Parameters    : IN :PNP_TUNER_MODE api_fe_mode
 *                  OUT:ULONG *core_fe_mode
 *
 *  Returns       : STATUS  NOT_OK  if invalid input or null ouput pointer. Ok otherwise
 *
 ******************************************************************************/
STATUS ConvertAPIFrontEndModeToCoreMode(PNP_TUNER_MODE api_fe_mode,ULONG *core_fe_mode)
{
    STATUS status = NOT_OK;

    if(core_fe_mode != NULL)
    {
        *core_fe_mode =0;

        if (api_fe_mode & TUNER_MODE_SAT_DVB_S)
        {
            *core_fe_mode |= XC_FRONTEND_DVB_S;
        }

        if (api_fe_mode & TUNER_MODE_SAT_DVB_S2)
        {
            *core_fe_mode |= XC_FRONTEND_DVB_S2;
        }

        if (api_fe_mode & TUNER_MODE_TERR_DVB_T)
        {
            *core_fe_mode |= XC_FRONTEND_DVB_T;
        }

        if (api_fe_mode & TUNER_MODE_TERR_DVB_T2)
        {
            *core_fe_mode |= XC_FRONTEND_DVB_T2;
        }

        if (api_fe_mode & TUNER_MODE_TERR_DVB_ATSC)
        {
            *core_fe_mode |= XC_FRONTEND_DVB_ATSC;
        }

        if (*core_fe_mode != 0)
        {
            status = OK;
        }
    }

    return(status);
}
#endif
/*******************************************************************************
 *
 *  Function Name : APICurrentComponentStatus
 *  Description   : Obtain the current status of one of the components of the
 *                  current service
 *  Parameters    : IN: component_type OUT: service, component_status
 *  Changes       : service, component_status
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APICurrentComponentStatus(SERVICE_REF *service, COMPONENT_TYPE component_type,
                                 COMPONENT_STATUS *component_status, XCONNECTION xconnection)
{
    STATUS status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICurrentComponentStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    (void)XCGetLock();

    if ((service == NULL) ||
        (component_status == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else if ((XCGetComponentStatus(component_type, xconnection, component_status) == OK) &&
             (XCGetCurrentServiceRef(xconnection, service) == OK))
    {
        status = OK;
    }

    (void)XCFreeLock();

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICurrentComponentStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APISelectComponent
 *  Description   : Select a service component. Replace currently running
 *                  component with specified component.
 *
 *  Parameters    : IN: service_ref, component_tag
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISelectComponent(const SERVICE_REF *service_ref, UBYTE component_tag, XCONNECTION xconnection)
{
    SVM_PL_SELECT_COMPONENT payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status, status = SERVICE_FAILURE;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISelectComponent", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* reject call if performing a step scan */
    if ( StepScan_IsSearching() == TRUE )
    {
        status = SEARCH_IN_PROGRESS;
    }
    else
    {
        /*
         * MUST wait for PMT to arrive before we can select component tag!
         * This follows the Core 3.1 implementation...
         */

        post_status = PendPMTSemaphore(API_TIMEOUT);

        if (post_status == OK)
        {
            /* Setup payload */
            payload.xconnection = xconnection;
            payload.service_ref.service_id = service_ref->service_id;
            payload.service_ref.transport_stream_id = service_ref->transport_stream_id;
            payload.service_ref.original_network_id = service_ref->original_network_id;
            payload.tag = component_tag;

            /* Post message */
            post_status = OSQEasyPostSync(&payload,
                                          sizeof(SVM_PL_SELECT_COMPONENT),
                                          SVM_EV_QUEUE,
                                          SVM_TASK,
                                          SVM_TASK,
                                          SVM_EV_SELECT_COMPONENT,
                                          &ret_ev,
                                          &returned_payload,
                                          sizeof(returned_payload));

            if (post_status == OK)
            {
                switch(returned_payload.status)
                {
                    case OK:
                            status = OK;
                        break;
                    case PID_NOT_PRESENT:
                            status = COMPONENT_UNAVAILABLE;
                        break;
                    default:
                            /* status remains set to SERVICE_FAILURE */
                        break;
                }
            }
            PostPMTSemaphore();
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISelectComponent", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APISetSubtitleUserPref
 *  Description   : Based on the Subtitle menu settings , Engine will call this API to set the
 *                       User preference of the Subtitle[NONE, SUBTITLE, CLOSED CAPTION or BOTH]
 *
 *  Parameters    : sub_user_pref [IN]
 *                         xconnection []
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS APISetSubtitleUserPref( SUBTITLE_USER_PREF sub_user_pref,
                                  XCONNECTION xconnection
                                )
{
#ifdef ENABLE_SUBT_SUPPORT
    ULONG  ret_ev;
    STATUS app_status = NOT_OK;
    STATUS status     = NOT_OK;

    SVM_PL_SYNC_RETURN ret_pl;
    SVM_PL_CHOSEN_SUBTITLES_CC_PREF payload;

    if (!IsSubCCPrefValid(sub_user_pref))
    {
        /* Not valid pref value */
        return (ILLEGAL_PARAMETER);
    }

    payload.xconnection   = xconnection;
    payload.sub_user_pref = sub_user_pref;

    /* Post event to SVM Task */
    status = OSQEasyPostSync( &payload, sizeof(SVM_PL_CHOSEN_SUBTITLES_CC_PREF),
                              SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                              SVM_EV_CHOSEN_SUBTITLES_CC_PREF,
                              &ret_ev, &ret_pl, sizeof(ret_pl)
                            );

    if (status == OK)
    {
        app_status = ret_pl.status;
    }

    return (app_status);
#else /* !ENABLE_SUBT_SUPPORT */
    return (ILLEGAL_FEATURE);
#endif /* ENABLE_SUBT_SUPPORT */
}

/*******************************************************************************
 *  Function Name : APIDisplaySubtitles
 *  Description   : function used to switch on and off subtitles
 *                  [use TRUE and FALSE for subtitles_on]
 *  Parameters    : IN: subtitles_on
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIDisplaySubtitles(BOOLEAN subtitles_on, XCONNECTION xconnection)
{
#ifdef ENABLE_SUBT_SUPPORT
    STATUS status;
    STATUS api_status = ERROR;
    ULONG ret_ev;
    SVM_PL_SYNC_RETURN ret_pl;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIDisplaySubtitles", "Called by task=%03lu", CORE_GET_TASK_ID));

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APIDisplaySubtitles","  subtitles_on: %d", subtitles_on));

    if (subtitles_on == TRUE)
    {
        SVM_PL_ACTIVATE_SUBTITLES payload;

        payload.xconnection = xconnection;
        status = OSQEasyPostSync(&payload, sizeof(SVM_PL_ACTIVATE_SUBTITLES), SVM_EV_QUEUE,
            APP_TASK, SVM_TASK, SVM_EV_ACTIVATE_SUBTITLES, &ret_ev, &ret_pl, sizeof(ret_pl));
    }
    else
    {
        SVM_PL_DEACTIVATE_SUBTITLES payload;

        payload.xconnection = xconnection;
        status = OSQEasyPostSync(&payload, sizeof(SVM_PL_DEACTIVATE_SUBTITLES), SVM_EV_QUEUE,
            APP_TASK, SVM_TASK, SVM_EV_DEACTIVATE_SUBTITLES, &ret_ev, &ret_pl, sizeof(ret_pl));

    }

    if (status == OK)
    {
        api_status = ret_pl.status;
        if (api_status == NOT_OK)
        {
            api_status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDisplaySubtitles", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, api_status));

    return (api_status);
#else /* !ENABLE_SUBT_SUPPORT */
    return (ILLEGAL_FEATURE);
#endif /* ENABLE_SUBT_SUPPORT */

}

/*******************************************************************************
 *
 *  Function Name : APIDisplayTeletext
 *  Description   : function used to start and stop teletext
 *                  [use TRUE and FALSE for teletext_on]
 * Parameters:
 *        BOOLEAN      IN : TRUE to enable teletext, FALSE to disable
 *        TAG  IN : the OSD tag inwhich the teletext bitmap to be drawn
 *                      (For enabling teletext this parameter needs to be valid. For disabling it may be set to NULL)
 *        XCONNECTION  IN : The live xconnection number
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIDisplayTeletext(BOOLEAN teletext_on, TAG osd_tag, XCONNECTION xconnection)
{
   #ifdef ENABLE_STB_TTXT_SUPPORT
    STATUS status = NOT_OK;
    STATUS api_status = ERROR;
    ULONG ret_ev;
    SVM_PL_SYNC_RETURN ret_pl = {0};

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIDisplayTeletext", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((TRUE == teletext_on) && (NULL != osd_tag) && (XCONNECTION_INVALID != xconnection))
    {
        SVM_PL_TELETEXT payload;

        payload.xconnection = xconnection;
        payload.osd_tag = osd_tag;
        status = OSQEasyPostSync(&payload, sizeof(SVM_PL_TELETEXT), SVM_EV_QUEUE,
            APP_TASK, SVM_TASK, SVM_EV_ACTIVATE_TELETEXT, &ret_ev, &ret_pl, sizeof(ret_pl));
    }
    else if ((FALSE == teletext_on) && (XCONNECTION_INVALID != xconnection))
    {
        SVM_PL_TELETEXT payload;

        payload.xconnection = xconnection;
        status = OSQEasyPostSync(&payload, sizeof(SVM_PL_TELETEXT), SVM_EV_QUEUE,
            APP_TASK, SVM_TASK, SVM_EV_DEACTIVATE_TELETEXT, &ret_ev, &ret_pl, sizeof(ret_pl));
    }

    if (status == OK)
    {
        api_status = ret_pl.status;
        if (api_status == NOT_OK)
        {
            api_status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDisplayTeletext", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, api_status));

    return (api_status);
#else /*!ENABLE_STB_TTXT_SUPPORT*/

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIDisplayTeletext", "Feature not supported, Called by task=%03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
#endif /*ENABLE_STB_TTXT_SUPPORT*/
}

/*******************************************************************************
 *
 *  Function Name : APISetTeletextTransparencyLevel
 *  Description   : function used to set the transparancey level of the Teletext image on osd
 *
 * Parameters:
 *        UBYTE      IN : the level of transparency.
 *                      Valid range from 0x00 to 0xFF (where 0x00 - fully transparent, 0xFF - Opaque)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetTeletextTransparencyLevel(UBYTE transparency_level)
{
#ifdef ENABLE_STB_TTXT_SUPPORT
    STATUS status;
    STATUS api_status = ERROR;
    ULONG ret_ev;
    SVM_PL_SYNC_RETURN ret_pl;
    SVM_PL_SET_TELETEXT_TRANSPARENCY payload;

    payload.transparency_level = transparency_level;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetTeletextTransparencyLevel", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = OSQEasyPostSync(&payload, sizeof(SVM_PL_SET_TELETEXT_TRANSPARENCY), SVM_EV_QUEUE,
                APP_TASK, SVM_TASK, SVM_EV_SET_TELETEXT_TRANSPARENCY, &ret_ev, &ret_pl, sizeof(ret_pl));

    if (status == OK)
    {
        api_status = ret_pl.status;
        if (api_status == NOT_OK)
        {
            api_status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetTeletextTransparencyLevel", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, api_status));

    return (api_status);
#else /*!ENABLE_STB_TTXT_SUPPORT*/

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetTeletextTransparencyLevel", "Feature not supported, Called by task=%03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
#endif /*ENABLE_STB_TTXT_SUPPORT*/
}

/*******************************************************************************
 *
 *  Function Name : APISendTeletextKey
 *  Description   : function used to send keys to teletext module
 *
 *  Parameters    : IN: The App key event which is to be passed to the teletext module
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APISendTeletextKey(ULONG key_to_send)
{
#ifdef ENABLE_STB_TTXT_SUPPORT
    STATUS status;
    STATUS api_status = ERROR;
    ULONG ret_ev;
    SVM_PL_SYNC_RETURN ret_pl;
    SVM_PL_TELETEXT_KEY payload;

    payload.teletext_key = key_to_send;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISendTeletextKey", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = OSQEasyPostSync(&payload, sizeof(SVM_PL_TELETEXT_KEY), SVM_EV_QUEUE,
                APP_TASK, SVM_TASK, SVM_EV_SEND_TELETEXT_KEY, &ret_ev, &ret_pl, sizeof(ret_pl));

    if (status == OK)
    {
        api_status = ret_pl.status;
        if (api_status == NOT_OK)
        {
            api_status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISendTeletextKey", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (api_status);
#else /*!ENABLE_STB_TTXT_SUPPORT*/

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISendTeletextKey", "Feature not supported, Called by task=%03lu", CORE_GET_TASK_ID));

    return FEATURE_NOT_SUPPORTED;
#endif /*ENABLE_STB_TTXT_SUPPORT*/
}

/*******************************************************************************
 *
 *  Function Name : APISetAudioPreferenceLanguage
 *  Description   : API shell function which posts an event into the SVM queue
 *                  for selection of the first audio language
 *  Parameters    : lang
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APISetAudioPreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
    SVM_PL_CHOSEN_AUDIO_LANG   payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status;
    STATUS return_to_app_status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAudioPreferenceLanguage", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ( ( lang == NULL ) ||
         ( (UBYTE)preference >= (UBYTE)DEFAULT_LANG ) )
    {
        return_to_app_status = ILLEGAL_PARAMETER;
    }
    else
    {
        /* Set payload information */
        payload.preference_level = preference;
        payload.lang_selected = *lang;

        IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetAudioPreferenceLanguage", "lang_selected %c%c%c", lang->lang[0], lang->lang[1], lang->lang[2]));

        /* Post message */
        post_status = OSQEasyPostSync( &payload,
                                       sizeof(SVM_PL_CHOSEN_AUDIO_LANG),
                                       SVM_EV_QUEUE,
                                       SVM_TASK,
                                       SVM_TASK,
                                       SVM_EV_CHOSEN_AUDIO_LANG,
                                       &ret_ev,
                                       &returned_payload,
                                       sizeof(returned_payload));

        if (post_status == OK)
        {
            return_to_app_status = returned_payload.status;
            if (return_to_app_status == NOT_OK)
            {
                return_to_app_status = ERROR;
            }
        }

        IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetAudioPreferenceLanguage", "lang_selected %c%c%c, return status=%d", lang->lang[0], lang->lang[1], lang->lang[2], return_to_app_status));
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAudioPreferenceLanguage", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, return_to_app_status));

    return(return_to_app_status);
}

/*******************************************************************************
 *
 *  Function Name : APITriggerStreamRefresh
 *  Description   : API shell function which calls HDISHIM_TriggerRefreshStream()
 *                  for flushing a component CDI/MS
 *                  To be only used for NON TS/Frame Injection usecases
 *
 *  Parameters    : component_type
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APITriggerStreamRefresh(COMPONENT_TYPE component_type)
{
    HDI_STATUS hdi_status;
    CORE_CONNECTION            *pcc;
    /*ULive01708188: During FTI xconnection is not created. Store the preference in NVRAM and return OK*/
    STATUS                     status = OK;
    SHIM_STREAM_TYPE           stream_type = SHIM_STREAM_TYPE_AUDIO;
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APITriggerStreamRefresh", "Called by task=%03lu", CORE_GET_TASK_ID));
    if(OK == XCGetDefaultContextPcc(&pcc))
    {
        if(component_type == CT_VIDEO)
        {
            stream_type = SHIM_STREAM_TYPE_VIDEO;
        }
        hdi_status = HDISHIM_TriggerRefreshStream(pcc->xconnection,stream_type);
        status = ConvertHDIAPIStatus(STAT_USRIO, hdi_status);
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APITriggerStreamRefresh", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIUpdateAudioEncodingFormat
 *  Description   : API shell function which posts an event into the SVM queue
 *                  for configuring the Audio Decoder to an Encoding Format
 *                  To be only used for NON TS/Frame Injection usecases
 *  Parameters    : encoding_format
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIUpdateAudioEncodingFormat(ULONG encoding_format)
{
    STATUS post_status = OK;
    STATUS return_to_app_status = ERROR;
    SVM_PL_SET_AUDIO_ENCODING_FORMAT payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG return_event;
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIUpdateAudioEncodingFormat", "Called by task=%03lu", CORE_GET_TASK_ID));
    if((encoding_format < AUDIO_ENCODED_MPEG)||(encoding_format > AUDIO_ENCODED_DVD_LPCM))
    {
        return_to_app_status = ILLEGAL_PARAMETER;
    }
    else
    {
        payload.encoding_format = encoding_format;
        post_status = OSQEasyPostSync(&payload,
                                 sizeof(SVM_PL_SET_AUDIO_ENCODING_FORMAT),
                                 SVM_EV_QUEUE,
                                 SVM_TASK,
                                 SVM_TASK,
                                 SVM_EV_SET_AUDIO_ENCODING_FORMAT,
                                 &return_event,
                                 &returned_payload,
                                 sizeof(SVM_PL_SYNC_RETURN));
        if (post_status == OK)
        {
            return_to_app_status = returned_payload.status;
            if (return_to_app_status == NOT_OK)
            {
                return_to_app_status = ERROR;
            }
        }
        API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAudioPreferenceLanguage", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, return_to_app_status));
    }
    return return_to_app_status;
}

/*******************************************************************************
 *
 *  Function Name : APISelectOverrideLanguage
 *  Description   : API shall function which posts an event into the SVM queue
 *                  for selection of the audio language depending on its index
 *  Parameters    : lang
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISelectOverrideLanguage(ISO639 *language,
                                 COMPONENT_OVERRIDE_SELECTION_INFO *info)
{
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISelectOverrideLanguage", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = HandleSelectOverrideLanguage(XCONNECTION_INVALID, language, info);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISelectOverrideLanguage", "Called by task=%03lu status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APISelectOverrideLanguageEx
 *  Description   : API function exposed to Application to set a override language
 *                  through indexing or by indicating the type using xconnection
 *  Parameters    : xconn, *language, *info
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISelectOverrideLanguageEx(XCONNECTION xconn, ISO639 *language,
                                 COMPONENT_OVERRIDE_SELECTION_INFO *info)
{
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISelectOverrideLanguageEx", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = HandleSelectOverrideLanguage(xconn, language, info);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISelectOverrideLanguageEx", "Called by task=%03lu status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

static STATUS HandleSelectOverrideLanguage(XCONNECTION xconn, ISO639 *language,
                                 COMPONENT_OVERRIDE_SELECTION_INFO *info)

{
    STATUS status = NOT_OK;
    SVM_PL_OVERRIDE_AUDIO_LANG payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG return_event;

    if ( ( language != NULL ) &&
         ( info != NULL ) )
    {
        /* For indexing based selection of the audio */
        if (LanguageEquivalent(language, &NO_LANGUAGE) == TRUE)
        {
            payload.type = COMPONENT_OVERRIDE_SELECTION_BY_INDEX;
        }
        else
        {
            payload.type = info->comp_override_sel_type;
        }

        payload.xconn = xconn;
        payload.lang_selected = *language;

        switch ( (int)info->comp_type )
        {
            case CT_AUDIO:
            {
                switch( payload.type )
                {
                    case COMPONENT_OVERRIDE_SELECTION_BY_INDEX:
                    {
                        payload.value.index = info->value.index;
                        break;
                    }
                    case COMPONENT_OVERRIDE_SELECTION_BY_TYPE:
                    {
                        if ( (UBYTE)info->value.audio_comp_type <= (UBYTE)MPEG_FOUR_AAC_AUDIO )
                        {
                            payload.value.comp_type = info->value.audio_comp_type;
                        }
                        else
                        {
                            status = ILLEGAL_PARAMETER;
                        }

                        break;
                    }
                    case COMPONENT_OVERRIDE_SELECTION_NONE:
                    {
                        /* ULive01502972 */
                        break;
                    }
                    default:
                    {
                        status = ILLEGAL_PARAMETER;
                        break;
                    }
                }

                if ( status != ILLEGAL_PARAMETER )
                {
                    status = OSQEasyPostSync(&payload,
                                             sizeof(SVM_PL_OVERRIDE_AUDIO_LANG),
                                             SVM_EV_QUEUE,
                                             SVM_TASK,
                                             SVM_TASK,
                                             SVM_EV_OVERRIDE_AUDIO_LANG,
                                             &return_event,
                                             &returned_payload,
                                             sizeof(SVM_PL_SYNC_RETURN));
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleSelectOverrideLanguage", "Illegal parameters!" ));
                }

                break;
            }
            case CT_SUBTITLES:
            {
                status = ILLEGAL_FEATURE;
                break;
            }
            default:
            {
                status = ILLEGAL_PARAMETER;
                break;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : APIEnquireAudioPreferenceLanguage
 *  Description   : Obtain particular preference language for audio.
 *  Parameters    : None.
 *  Changes       : None.
 *  Returns       : Language and indication of retrieval success.
 *
 ******************************************************************************/

STATUS APIEnquireAudioPreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireAudioPreferenceLanguage", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (lang == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetAudioPref(preference, lang);

        /* In case value is not cached, return from CORE NVRAM */
        if( CORE_NVRAM_UBYTE_MAX == lang->lang[0] &&
            CORE_NVRAM_UBYTE_MAX == lang->lang[1] &&
            CORE_NVRAM_UBYTE_MAX == lang->lang[2]
          )
        {
            status = ConvertHDIAPIStatus(STAT_NVRAM, GetNvAudioPref(preference, lang));
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireAudioPreferenceLanguage", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status ;
}

/*******************************************************************************
 *
 *  Function Name : APISetSubtitlePreferenceLanguage
 *  Description   : API shall function which posts an event into the SVM queue
 *                  for selection of a particular subtitles language
 *  Parameters    : lang
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APISetSubtitlePreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
#ifdef ENABLE_SUBT_SUPPORT
    SVM_PL_CHOSEN_SUBTITLES_LANG   payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status;
    STATUS app_status = ERROR;
    SUBTITLE_INFO sub_info = {STANDARD_NONE, SUBTITLE_TYPE_NONE};

    API_SERVMON_DBG(( CORE_SEVERITY_ENTRY,                 \
                        INS_FILE_LINE,                       \
                        "APISetSubtitlePreferenceLanguage",  \
                        "Called by task=%03lu",              \
                        CORE_GET_TASK_ID                     \
                        ));

    if (NULL == lang)
    {
        app_status = ILLEGAL_PARAMETER;
        return (app_status);
    }

    /* Set payload information */
    payload.preference_level = preference;
    payload.lang_selected = *lang;
    payload.subtitle_info = sub_info;

    API_SERVMON_DBG(( CORE_SEVERITY_NONE,                               \
                      INS_FILE_LINE,                                    \
                      "[IEX_LOGGER]APISetSubtitlePreferenceLanguage",   \
                      "lang_selected %c%c%c",                           \
                      lang->lang[0],                                    \
                      lang->lang[1],                                    \
                      lang->lang[2]                                     \
                    ));

        /* Post message */
    post_status = OSQEasyPostSync( &payload,
                                   sizeof(SVM_PL_CHOSEN_SUBTITLES_LANG),
                                   SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                                   SVM_EV_CHOSEN_SUBTITLES_LANG,
                                   &ret_ev, &returned_payload,
                                   sizeof(returned_payload)
                                 );
    if (post_status == OK)
    {
        app_status = returned_payload.status;
        if (app_status == NOT_OK)
        {
            app_status = ERROR;
        }
    }

    API_SERVMON_DBG(( CORE_SEVERITY_NONE,                            \
                        INS_FILE_LINE,                                 \
                        "[IEX_LOGGER]APISetSubtitlePreferenceLanguage", \
                        "lang_selected %c%c%c, return status=%d",       \
                        lang->lang[0],                                  \
                        lang->lang[1],                                  \
                        lang->lang[2],                                  \
                        app_status                                      \
                        ));

    API_SERVMON_DBG(( CORE_SEVERITY_EXIT,                            \
                        INS_FILE_LINE,                                 \
                        "APISetSubtitlePreferenceLanguage",            \
                        "Called by task=%03lu Status = 0x%X",          \
                        CORE_GET_TASK_ID,                              \
                        app_status                                     \
                        ));

    return (app_status);
#else /* !ENABLE_SUBT_SUPPORT */
    return (ILLEGAL_FEATURE);
#endif /* ENABLE_SUBT_SUPPORT */
}

/*******************************************************************************
 *
 *  Function Name : APISetSubtitlePreferenceLanguageEx
 *  Description   : API shall posts an event into the SVM queue
 *                  for selection of a particular subtitles language
 *  Parameters    : lang
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APISetSubtitlePreferenceLanguageEx( LANG_PREF preference,
                                                  ISO639 * lang,
                                                  XCONNECTION xconnection,
                                                  SUBTITLE_INFO * subtitle_info
                                                )
{
#ifdef ENABLE_SUBT_SUPPORT
    ULONG    ret_ev      = 0;
    STATUS   post_status = NOT_OK;
    STATUS   app_status  = NOT_OK;

    SVM_PL_CHOSEN_SUBTITLES_LANG   payload;
    SVM_PL_SYNC_RETURN             returned_payload;


    API_SERVMON_DBG(( CORE_SEVERITY_ENTRY, INS_FILE_LINE,         \
                      "APISetSubtitlePreferenceLanguage",         \
                      "Called by task=%03lu", CORE_GET_TASK_ID    \
                   ));

    if( (NULL == lang) || (subtitle_info == NULL) )
    {
        return (ILLEGAL_PARAMETER);
    }

    /* Set payload information */
    payload.preference_level = preference;
    payload.lang_selected    = *lang;
    payload.subtitle_info    = *subtitle_info;

    API_SERVMON_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,              \
                      "[IEX_LOGGER]APISetSubtitlePreferenceLanguage", \
                      "lang_selected %c%c%c", lang->lang[0],          \
                      lang->lang[1], lang->lang[2]                    \
                   ));

    /* Post message */
    post_status = OSQEasyPostSync( &payload,
                                   sizeof(SVM_PL_CHOSEN_SUBTITLES_LANG),
                                   SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                                   SVM_EV_CHOSEN_SUBTITLES_LANG,
                                   &ret_ev, (void *)&returned_payload,
                                   sizeof(returned_payload)
                                 );

    if(OK == post_status)
    {
        app_status = returned_payload.status;
    }

#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
    ISO639 lang_to_store    = {{0}};
    STATUS xconn_status     = NOT_OK;
    STATUS ret_status       = NOT_OK;
    SERVICE_REF service_ref = {0};
    COMPONENT_OVERRIDE_TYPE override_type = {0};
    XCONNTYPE xconn_type;

    if (OVERRIDE_LANG != preference)
    {
        return (app_status);
    }

    xconn_status  = XCGetXconnType(xconnection,  &xconn_type);
    ret_status    = XCGetServiceRef(xconnection, &service_ref);
    lang_to_store = *lang;

    if ( (app_status   != OK)   ||
         (xconn_status != OK)   ||
         (ret_status   != OK)   ||
         (xconn_type   == XCONNTYPE_PLAYBACK)
       )
    {
        return (app_status);
    }

    ret_status = SetOverrideDataForService( CT_SUBTITLES,
                                            &service_ref,
                                            &override_type,
                                            &lang_to_store,
                                            subtitle_info
                                          );
#endif

    API_SERVMON_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
                      "[IEX_LOGGER]APISetSubtitlePreferenceLanguage",   \
                      "lang_selected %c%c%c, return status=%d",         \
                      lang->lang[0], lang->lang[1], lang->lang[2],      \
                      app_status                                        \
                   ));

    API_SERVMON_DBG(( CORE_SEVERITY_EXIT, INS_FILE_LINE,                \
                      "APISetSubtitlePreferenceLanguage",               \
                      "Called by task=%03lu Status = 0x%X",             \
                      CORE_GET_TASK_ID, app_status                      \
                   ));

    return (app_status);
#else /* !ENABLE_SUBT_SUPPORT */
    return (ILLEGAL_FEATURE);
#endif /* ENABLE_SUBT_SUPPORT */

}

/*******************************************************************************
 *
 *  Function Name : APISetSubtitleTypePreference
 *  Description   : The API will post an event to the SVM queue to set the user
 *                  subtitle type preference.
 *  Parameters    : SUBTITLE_TYPE_PREF subtitle_type
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APISetSubtitleTypePreference(SUBTITLE_TYPE_PREF subtitle_type)
{
#ifdef ENABLE_SUBT_SUPPORT
    SVM_PL_CHOSEN_SUBTITLES_TYPE   payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status;
    STATUS return_to_app_status = ERROR;


    /* Set payload information */
    payload.sub_type_pref = subtitle_type;

    /* Post message */
    post_status = OSQEasyPostSync(&payload, sizeof(SVM_PL_CHOSEN_SUBTITLES_TYPE), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
        SVM_EV_CHOSEN_SUBTITLES_TYPE, &ret_ev, &returned_payload, sizeof(returned_payload));

    if (post_status == OK)
    {
        return_to_app_status = returned_payload.status;
        if (return_to_app_status == NOT_OK)
        {
            return_to_app_status = ERROR;
        }
    }

    return(return_to_app_status);
#else /* !ENABLE_SUBT_SUPPORT */
    return (ILLEGAL_FEATURE);
#endif /* ENABLE_SUBT_SUPPORT */

}

/*******************************************************************************
 *
 *  Function Name : APIEnquireSubtitlePreferenceLanguage
 *  Description   : Obtain a particular preference language for subtitles.
 *  Parameters    : None.
 *  Changes       : None.
 *  Returns       : Language and indication of retrieval success.
 *
 ******************************************************************************/

STATUS APIEnquireSubtitlePreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
#ifdef ENABLE_SUBT_SUPPORT
    STATUS func_status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireSubtitlePreferenceLanguage", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (lang == NULL)
    {
        func_status = ILLEGAL_PARAMETER;
    }
    else
    {
        func_status = GetSubtitlesPref(preference, lang) ;

        /* In case value is not cached, return from CORE NVRAM */
        if( CORE_NVRAM_UBYTE_MAX == lang->lang[0] &&
            CORE_NVRAM_UBYTE_MAX == lang->lang[1] &&
            CORE_NVRAM_UBYTE_MAX == lang->lang[2]
          )
        {
            func_status = ConvertHDIAPIStatus(STAT_NVRAM, GetNvSubtitlesPref(preference, lang));
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireSubtitlePreferenceLanguage", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, func_status));

    return func_status;
#else /* !ENABLE_SUBT_SUPPORT */
    return (ILLEGAL_FEATURE);
#endif /* ENABLE_SUBT_SUPPORT */

}

/* *********************************************************************
    Public API functions for Closed captions
 **********************************************************************/
/****************************************************************************
 *
 *  Function Name : APICCaptionSetFonts
 *  Description   : Sets the fonts that closed captions must use for display.
 *                  The structure passed contains 8 font styles.
 *                  All CORE_FONTS passes in this structure are automatically
 *                  registered for use with the CORE GUI font engine.
 *
 *  Arguments In  : default_font        The default font style
 *                  font1               Font style 1
 *                  font2               Font style 2
 *                  font3               Font style 3
 *                  font4               Font style 4
 *                  font5               Font style 5
 *                  font6               Font style 6
 *                  font7               Font style 7
 *
 *  Modifies      : Internal list of CC font mappings.
 *
 *  Returns       : OK      Fonts accepted.
 *                      ILLEGAL_PARAMETER         one or few of the input parameters are NULL.
 *                      ILLEGAL_FEATURE             Closed Captions are not enabled.
 *                      NOT_OK                            Setting of the fonts failed.
 *
 ******************************************************************************/
  /* ULive01713769 : The function is modified to hold the whole configuration values set from engine */
STATUS APICCaptionSetFonts(CLIENT_FONT_EX *default_font, CLIENT_FONT_EX *font1,
                              CLIENT_FONT_EX *font2, CLIENT_FONT_EX *font3,
                              CLIENT_FONT_EX *font4, CLIENT_FONT_EX *font5,
                              CLIENT_FONT_EX *font6, CLIENT_FONT_EX *font7)
{
    STATUS ret_status = ILLEGAL_FEATURE;
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY,                                             \
                    INS_FILE_LINE,                                                   \
                    "APICCaptionSetFonts",                                           \
                    "default_font 0x%08x, font1 0x%08x, font2 0x%08x, font3 0x%08x", \
                    default_font, font1, font2, font3));

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY,                                             \
                    INS_FILE_LINE,                                                   \
                    "APICCaptionSetFonts",                                           \
                    "font4 0x%08x, font5 0x%08x, font6 0x%08x, font7 0x%08x",        \
                    font4, font5, font6, font7));

#ifdef CLOSED_CAPTIONS_USED
    /* Handled by the internal cc font sub-system */
    if((NULL != default_font) &&
       (NULL != font1) &&
       (NULL != font2) &&
       (NULL != font3) &&
       (NULL != font4) &&
       (NULL != font5) &&
       (NULL != font6) &&
       (NULL != font7))
    {
        ret_status = ccFontSetFonts(default_font, font1, font2, font3, font4, font5, font6, font7);
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }
#endif /* CLOSED_CAPTIONS_USED */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT,                                             \
                    INS_FILE_LINE,                                                   \
                    "APICCaptionSetFonts",                                           \
                    "ret_status = 0x%x",                                             \
                    ret_status));

    return ret_status;
}

/*********************************************************************
 * Function: APICCaptionSetConfigParam
 * Description: Set overrides for closed caption rendering
 *              Currently this function doesnt support overriding of pensize, font and borderstyle
 *              Even if application sets the remaining overriding params,
 *              it will not get into effect. In Future , we can extend the functionality of this
 *              API to support pensize, font and borderstyle overriding params.
 * Returns:
 *           OK
 *           ILLEGAL_FEATURE
 *           ILLEGAL_PARAMETER
 *           NOT_OK
 *
 * Parameters:
 *      APICC_CONFIG_PARAMS      IN : Closed Caption override params
 *********************************************************************/
STATUS APICCaptionSetConfigParam(APICC_CONFIG_PARAMS * params)
{
    STATUS ret_status = ILLEGAL_FEATURE;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY,                                             \
                    INS_FILE_LINE,                                                   \
                    "APICCaptionSetConfigParam",                                     \
                    "params 0x%08x", params));

#ifdef CLOSED_CAPTIONS_USED
    if(params != NULL)
    {
        if((ret_status = (STATUS)CCS_ClientGraphics_SetDisplayAttributes(params)) != OK)
        {
            ret_status = NOT_OK;
        }
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }
#endif /* CLOSED_CAPTIONS_USED */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT,                                             \
                    INS_FILE_LINE,                                                   \
                    "APICCaptionSetConfigParam",                                           \
                    "ret_status = 0x%x",                                             \
                    ret_status));

    return ret_status;
}
/*******************************************************************************
 *
 *  Function Name : APIEnquireCurrentAudioLanguage
 *  Description   : Get the current audio language
 *
 *  Parameters    : lang
 *  Changes       : lang
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIEnquireCurrentAudioLanguage(LANG_PREF *preference, ISO639 *lang, XCONNECTION xconnection)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireCurrentAudioLanguage", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((preference == NULL) ||
        (lang == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)XCGetLock();
        status = XCGetAudioLang(xconnection, preference, lang);
        (void)XCFreeLock();
        if (status == NOT_OK)
        {
            status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireCurrentAudioLanguage", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIEnquireCurrentAudioType
 *  Description   : Get the current audio type
 *
 *  Parameters    : audio_type
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIEnquireCurrentAudioType(USHORT *audio_type, XCONNECTION xconnection)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireCurrentAudioType", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (audio_type == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)XCGetLock();
        status = XCGetAudioType(xconnection, audio_type);
        (void)XCFreeLock();
        if (status == NOT_OK)
        {
            status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireCurrentAudioType", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIEnquireCurrentSubtitleLanguage
 *  Description   : Get the current subtitles language
 *
 *  Parameters    : lang
 *  Changes       : lang
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIEnquireCurrentSubtitleLanguage(LANG_PREF *preference, ISO639 *lang, XCONNECTION xconnection)
{
#ifdef ENABLE_SUBT_SUPPORT

    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireCurrentSubtitleLanguage", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((preference == NULL) ||
        (lang == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)XCGetLock();
        status = XCGetSubtitleLang(xconnection, preference, lang);
        (void)XCFreeLock();
        if (status == NOT_OK)
        {
            status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireCurrentSubtitleLanguage", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
#else /* ! ENABLE_SUBT_SUPPORT */
    return(ILLEGAL_FEATURE);
#endif /* ENABLE_SUBT_SUPPORT */

}

/*******************************************************************************
 *
 *  Function Name : APIGetCurrentSubtitleInfo
 *  Description   : Get the current subtitle info
 *
 *  Parameters    : *preference, *lang, *subtitle_info, xconnection
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetCurrentSubtitleInfo( LANG_PREF *preference,
                                    ISO639 *lang,
                                    SUBTITLE_INFO * subtitle_info,
                                    XCONNECTION xconnection
                                    )
{
#ifdef ENABLE_SUBT_SUPPORT

    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetCurrentSubtitleInfo", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((preference == NULL) ||
        (lang == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)XCGetLock();
        status  = XCGetSubtitleLang(xconnection, preference, lang);
        status |= EnquireCurrentSubtitleInfo(xconnection, subtitle_info);
        (void)XCFreeLock();
        if (status == NOT_OK)
        {
            status = ERROR;
        }
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetCurrentSubtitleInfo", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
#else /* ! ENABLE_SUBT_SUPPORT */
    return(ILLEGAL_FEATURE);
#endif /* ENABLE_SUBT_SUPPORT */
}

#ifdef ENABLE_SUBT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : IsSubCCPrefValid
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static BOOLEAN IsSubCCPrefValid(SUBTITLE_USER_PREF sub_user_pref)
{
    BOOLEAN ret_status = FALSE;

    if( (sub_user_pref >= PREF_ENABLE_NONE) &&
        (sub_user_pref <= PREF_ENABLE_SUB_CLOSED_CAPTION)
      )
    {
        ret_status = TRUE;
    }

   return (ret_status);
}

static STATUS EnquireCurrentSubtitleInfo( XCONNECTION     xconnection,
                                             SUBTITLE_INFO * subtitle_info
                                           )
{
    CORE_CONNECTION * pcc;
    MODULE * subtitles_mod;
    STATUS status = NOT_OK;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        /*
         * Allow this only if xconnection has a decoder associated and
         * if it is totally configured
         */

        dec_cons = XCGetDecoderConsumer(pcc);
        if ((dec_cons != NULL) && (pcc->state > XC_PENDING))
        {
            subtitles_mod = dec_cons->modules[CT_SUBTITLES];

            if (ComponentState(subtitles_mod) != CS_NOT_RUNNING)
            {
                /*CQ:1277469:PIP Enabling multiple decoder based component control*/
                *subtitle_info  = subtitles_mod->extra_module_data.subtitles_data->language_data->current_subtitle_info;
                status = OK;
            }
            else
            {
                status = NOT_OK;
            }
            status = (status == OK) ? OK : SUBTITLES_NOT_IN_USE;
        }
    }
    return status;
}
#endif /* ENABLE_SUBT_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : APISetFrontEndTypes
 *  Description   : This API will be used to set number of frontend types used
 *                  in the selected mode of STB operation
 *
 *  Parameters    : [IN] FRONTEND_TYPE *frontend_type - array of frontend types
 *                  [IN] UBYTE num_of_frontend_types - number of frontend types
 *

 *  Returns       : STATUS: OK - Success
 *                          ILLEGAL_PARAMETER - On parameter check failure
 *
 *  Comments      : This API should be called once on every mode change,
 *                  before calling  APIManualTune() first time, after mode change.
 *
 ******************************************************************************/
STATUS APISetFrontEndTypes(FRONTEND_TYPE *frontend_type, UBYTE num_of_frontend_types)
{
    SVM_PL_REGISTER_FRONT_END_TYPES   payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status;
    STATUS return_to_app_status = ERROR;

    /* Set payload information */
    payload.frontend_type = frontend_type;
    payload.num_of_frontend_types = num_of_frontend_types;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetFrontEndTypes",
        "num_of_frontend_types = %d",num_of_frontend_types));

    /* Post message */
    /*CSCva71895 OSQEasyPostSync changed to OSQEasyPostSyncTimeout with infinite timeout value making APISetFrontEndTypes to returns
      after the complete processing is done*/
    post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_REGISTER_FRONT_END_TYPES), SVM_EV_QUEUE,APP_TASK, SVM_TASK,
                                                    SVM_EV_REGISTER_FRONT_END_TYPES, &ret_ev, &returned_payload, sizeof(returned_payload), OS_NO_TIMEOUT);

    if (post_status == OK)
    {
        return_to_app_status = returned_payload.status;
        if (return_to_app_status == NOT_OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetFrontEndTypes",
                "return_to_app_status = 0x%x",num_of_frontend_types));

            return_to_app_status = ERROR;
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetFrontEndTypes",
            "OSQEasyPostSync is failed with [0x%x] while posting SVM_EV_REGISTER_FRONT_END_TYPES",
            post_status));
    }

    return(return_to_app_status);
}

/*******************************************************************************
 *
 *  Function Name : APISetInstallationMode
 *  Description   : This API will be used to set installation mode
 *                  selected during the FTI
 *
 *  Parameters    : [IN] USHORT installationMode  - Mode of Installation
 *                  INSTALLATION_MODE enum has the different type of modes,
                    & it is defined in apisvm.h
 *  Returns       : STATUS: OK - Success
 *                          ILLEGAL_PARAMETER - On parameter check failure
 *
 *  Comments      : This API should be called once on every installation mode change
 *                   during FTI & bootup .
 *
 ******************************************************************************/
STATUS APISetInstallationMode(USHORT installation_Mode )
{
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    STATUS status = NOT_OK;

        switch (installation_Mode)
        {
            case SATELLITE_MODE:
            case CABLE_MODE:
            case IP_MODE:
            case TERRESTRIAL_MODE:
            case SAT_OTT_MODE:
            case IPMC_OTT_MODE:
            case IPMC_MODE:
            case INVALID_MODE:
                f_current_Installation_Mode = installation_Mode;
                status = OK;
                break;
            default:
                status = ILLEGAL_PARAMETER;
                break;
        }

    return status;
#else
    return ILLEGAL_FEATURE;
#endif

}

/*******************************************************************************
 *
 *  Function Name : APIGetInstallationMode
 *  Description   : This API will be used to get the current installation mode
 *
 *  Parameters    : [OUT] USHORT *installation_Mode - current installated mode,
                      INSTALLATION_MODE enum has the different type of modes
 *                    & it is defined in apisvm.h
 *
 *  Returns       : STATUS: OK - Success
 *                  ILLEGAL_PARAMETER - On parameter check failure
 *
 *  Comments      : This API should is used to get the current Installation mode
 *
 ******************************************************************************/
STATUS APIGetInstallationMode(USHORT* installation_Mode)
{
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    STATUS ret_status = ILLEGAL_PARAMETER;

    if ( NULL != installation_Mode )
    {
        *installation_Mode =  GetInstallationMode();
        ret_status = OK;
    }

    return ret_status;
#else
    return ILLEGAL_FEATURE;
#endif
}

/*******************************************************************************
 *
 *  Function Name : APIGetFrontEndTypes
 *  Description   : This API will be used to get the number of frontend types
 *                  used in the selected mode of STB operation.
 *
 *  Parameters    : [OUT] FRONTEND_TYPE *frontend_type - array of frontendtypes
 *                  [OUT] UBYTE *num_of_frontend_types - number of frontendtypes
 *
 *  Returns       : STATUS: OK - Success
 *                          ILLEGAL_PARAMETER - On parameter check failure
 *
 *  Comments      : APISetFrontEndTypes should be called first, before calling this API
 *
 ******************************************************************************/
STATUS APIGetFrontEndTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    if ((NULL != frontend_type) && (NULL != num_of_frontend_types))
    {
        ret_status = GetFrontendTypes(frontend_type,num_of_frontend_types);
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : IsMultiFrontEndEnabled
 *  Description   : Checks and gives whether mulitple front ends are enabled
 *
 *  Parameters    : None
 *
 *  Returns       : [OUT] BOOLEAN - TRUE  - mulitple front ends are enabled
 *                                  FALSE - single front end is enabled
 *
 ******************************************************************************/
BOOLEAN IsMultiFrontEndEnabled(void)
{
    BOOLEAN is_multi_front_end_enabled = FALSE;
    STATUS ret_status = OK;
    FRONTEND_TYPE frontend_type[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED];
    UBYTE num_of_frontend_types = 0;

    ret_status = GetFrontendTypes(frontend_type, &num_of_frontend_types);
    if(OK == ret_status)
    {
        is_multi_front_end_enabled = (num_of_frontend_types == 1) ? FALSE : TRUE;
    }

    return is_multi_front_end_enabled;
}

static STATUS ActionCMDCDataHandler(void *payload)
{
    STATUS status=ERROR;

#ifdef ENABLE_CAL_SUPPORT
    DELIVERY_DESC *delivery_data = payload;
    status = CreateAndSetCMDCServerLocation(delivery_data);
    if (OK == status)
    {
        status = DHCP_Registration();

    /*ULive01750017*/
        Cal_SetServiceListTimer();

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
        /* Config doc timer is triggered to post timeout notifcation for IPMC BAT in case of
           no IP acquired */
        if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
        {
#ifdef CAL_CONFIG_DOC_SUPPORT
            SetConfigDocTimer(CAL_SERVICE_LIST_TIMEOUT, CORE_EV_IPMC_SERVICE_LIST_TIMED_OUT);
#endif/*CAL_CONFIG_DOC_SUPPORT*/
        }
#endif/*FEATURE_UNIFIED_PROFILE_SUPPORT*/

    }
#endif
    return status;
}

static STATUS ActionSIDataHandler(void *payload)
{
    STATUS status=ERROR;

#ifdef ENABLE_CAL_SUPPORT
    status = DHCP_Registration();
    /*ULive01750017*/
    Cal_SetServiceListTimer();
#else
#ifdef IP_STACK_USED
    status = DHCP_Registration();
    /* Get the current IP status */
    status |= SvmIpStatusHandlerGetIPStatus();
#endif
#endif
    return status;
}

static STATUS ActionOIGDataHandler(void *payload)
{
    STATUS status=ERROR;

#ifdef IP_STACK_USED
    status = DHCP_Registration();
    /* Get the current IP status */
    status |= SvmIpStatusHandlerGetIPStatus();
/* ULive01481504 */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
    /* Set the timer for ServiceList (NIT BAT) acquisition */
    /* This will later be used to notify app */
    SetOIGSiServiceListTimer();
#endif

#endif

    return status;
}

STATUS InvokeIPHandlersOnManualTune(DELIVERY_DESC * delivery_data)
{
    STATUS status = ERROR;
    IP_STREAM_TYPE_HANDLER *ip_handler;

    ip_handler = svm_ip_stream_type_handler;
    while(ip_handler->Handler)
    {
        if( ip_handler->stream_type == delivery_data->network.ip.stream_type )
        {
            status = (*ip_handler->Handler)(delivery_data);
            break;
        }
        else
        {
            ip_handler++;
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "InvokeIPHandlersOnManualTune",\
        "Status = 0x%X", status));

    return status;
}

static void DisableEitServicesByDevileryType(EIT_LIST_TYPE eit_list_type)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DisableEitServicesByDevileryType",\
        "eit_list_type: [%d]", eit_list_type));

    /* Disabling the acquistion of EITSC for all services of eit_list_type */
    (void)DBMAN_DisableAllEitServices(EIT_SCHED, eit_list_type);
    if(EIT_LIST_TYPE_IP != eit_list_type)
    {
        (void)DBMAN_DisableAllEitServices(EIT_REF, eit_list_type);
    }
}

/*******************************************************************************
 *
 *  Function Name : APIManualTune
 *  Description   : Manual tune to a transport stream
 *
 *  Parameters    : IN: tuning_data
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIManualTune(DELIVERY_DESC *tuning_data, XCONNECTION xconnection)
{
    SVM_PL_MANUAL_TUNE   payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status;
    STATUS return_to_app_status = ERROR;
    static DELIVERY_DESC delivery_data = {0};
    UBYTE descriptor_tag = 0;
    EIT_LIST_TYPE eit_list_type = EIT_LIST_TYPE_NONE;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIManualTune", "xconn: %d", xconnection));

    /* reject call if performing a step scan */
    /* CQ1266623 */
    descriptor_tag = GetNULLConsDesTagInAPIDesTagFormat();

#ifdef THIRD_PARTY
    SvmSetManualTuneDeliveryDesc(tuning_data);
#endif
    if (( StepScan_IsSearching() == TRUE ) &&  (tuning_data->tag  == descriptor_tag))
    {
        return_to_app_status = SEARCH_IN_PROGRESS;
    }
    else
    {
        if(TRUE == IsSsuSignalingBATEnabled())
        {
            post_status = OSQEasyPost(NULL, 0, DLD_EV_QUEUE, APP_TASK, DLD_TASK, DLD_EV_STOP_DLD_TUNING_TABLE_UPDATE);
            if(post_status != OK)
            {
                BAT_SSU_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIManualTune", "Failed to post DLD_EV_STOP_DLD_TUNING_TABLE_UPDATE"));
            }
        }

        /* copy out the delivery descriptor for modification */
        (void)memcpy (&delivery_data, tuning_data, sizeof (DELIVERY_DESC));

        /*CQ1140120 moved here to have the payload with proper xconnection value in case destroy null consumer happens*/
        /* set xconnection in message payload */
        payload.xconnection = xconnection;

        switch (delivery_data.tag)
        {
            default:
            case SATELLITE_DELIVERY_TAG:
                delivery_data.tag = (UBYTE)DT_SAT_DELIVERY_SYSTEM;
                eit_list_type = EIT_LIST_TYPE_SATELLITE;
                break;
            case CABLE_DELIVERY_TAG:
                delivery_data.tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
                eit_list_type = EIT_LIST_TYPE_CABLE;
                break;
            case TERRESTRIAL_DELIVERY_TAG:
                delivery_data.tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;
                eit_list_type = EIT_LIST_TYPE_TERRESTRIAL;
                break;
            /* DVB _SC extensions */
            case SC_SATELLITE_DELIVERY_TAG:
                delivery_data.tag = (UBYTE)DT_SC_SAT_DELIVERY_SYSTEM;
                eit_list_type = EIT_LIST_TYPE_SATELLITE;
                break;
            case SC_CABLE_DELIVERY_TAG:
                delivery_data.tag = (UBYTE)DT_SC_CABLE_DELIVERY_SYSTEM;
                eit_list_type = EIT_LIST_TYPE_CABLE;
                break;
            case IP_DELIVERY_TAG:
                delivery_data.tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
                eit_list_type = EIT_LIST_TYPE_IP;
            break;
            case T2_TERRESTRIAL_DELIVERY_TAG:
                delivery_data.tag = (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
                eit_list_type = EIT_LIST_TYPE_TERRESTRIAL;
                break;
            case ISDBTb_DELIVERY_TAG:
                XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"APIManualTune", "ISDBTb DELIVERY is not supported"));
                return_to_app_status = ERROR;
                return(return_to_app_status);
        }

        XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"APIManualTune",\
            "Calling Disable EIT for All services of eit_list_type %d", eit_list_type));
        /* Disabling the acquistion of EITSC for all services of eit_list_type */
        /* CQ1491349: When change the entry point (in satellite mode), the schedule is not re-acquired.*/
        DisableEitServicesByDevileryType(eit_list_type);

        /* point to the new data */
        payload.delivery = delivery_data;
        if(delivery_data.tag == (UBYTE)DT_IP_DELIVERY_SYSTEM)
        {
            /* CQ1266623, handle different clients separately */
            SvmStoreIPManualTuneDeliveryDesc(tuning_data);
        }

        /* Post message */
        /*CQ897090 OSQEasyPostSync changed to OSQEasyPostSyncTimeout with infinite timeout value making APIManualTune to returns
          after the complete processing is done*/
        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_MANUAL_TUNE), SVM_EV_QUEUE,SVM_TASK, SVM_TASK,
            SVM_EV_MANUAL_TUNE, &ret_ev, &returned_payload, sizeof(returned_payload), OS_NO_TIMEOUT);
        if (post_status == OK)
        {
             return_to_app_status = returned_payload.status;
        }

        return_to_app_status = ConvertHDIAPIStatus(STAT_FRONT, return_to_app_status);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIManualTune", "Status = 0x%X", return_to_app_status));

    return(return_to_app_status);
}

/*******************************************************************************
 *
 *  Function Name : APIRegisterAlternateTunerDeliveryDescriptor
 *  Description   : Registers the delivery descriptor for the alterante front end
 *
 *  Parameters    : IN: DELIVERY_DESC *delivery_desc
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIRegisterAlternateFrontEndDeliveryDescriptor(DELIVERY_DESC *delivery_desc)
{
    delivery_desc = delivery_desc; /* Pclint */
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    DELIVERY_DESC payload;
    STATUS post_status = ERROR;

    if (delivery_desc != NULL)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRegisterAlternateFrontEndDeliveryDescriptor", "delivery_desc:tag[%d]", delivery_desc->tag));

        payload = *delivery_desc;
        payload.tag = MapAPIToDVBDescriptorTag(delivery_desc->tag);

        post_status = OSQEasyPost(&payload, sizeof(DELIVERY_DESC), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                        SVM_EV_REG_DELIVERY_DESC);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRegisterAlternateFrontEndDeliveryDescriptor", "Status = 0x%X", post_status));

    return(post_status);
#else
    return (ILLEGAL_FEATURE);
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
}

/*******************************************************************************
 *
 *  Function Name : APIResetFrontEndInfoBySourceConnectionType
 *  Description      : This function is called by the application to reset the front end type used
 *                         by MW to default one or client defined, based on source connection type
 *                         passed.
 *
 *  Parameters      : IN: SOURCE_CONNECTION_TYPE source_connection
 *  Changes          :
 *  Returns           : STATUS
 *
 ******************************************************************************/
STATUS APIResetFrontEndInfoBySourceConnectionType(SOURCE_CONNECTION_TYPE source_connection)
{
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    STATUS status = NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIResetFrontEndInfoBySourceConnectionType", "source_connection = %d", source_connection));

    switch(source_connection)
    {
        case SOURCE_CONNECTION_TYPE_HYBRID_SERVICE:
            status = ResetHybridServiceFrontEndInfo();
            break;

        case SOURCE_CONNECTION_TYPE_SI:
            status = ResetNullConsFrontEndInfo();
            break;

        default:
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIResetFrontEndInfoBySourceConnectionType", "Source connection type passed is not handled"));
            break;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIResetFrontEndInfoBySourceConnectionType", "Status = 0x%X", status));

    return status;
#else
    return (ILLEGAL_FEATURE);
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
}

#ifdef ENABLE_CAL_SUPPORT

/******************************************************************************
 *
 *  Function Name : ConstructCMDCServerURLFromDelivery
 *  Description   : Constructs the CMDC server URL from the Delivery Descriptor passed
 *
 *  Params        : [IN] DELIVERY_DESC *tuning_data, MEMORY_TAG tag
 *  Changes       : Constructs URL in the location pointed by CMI tag
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS ConstructCMDCServerURLFromDelivery(DELIVERY_DESC *tuning_data, MEMORY_TAG tag)
{
    UBYTE *server_loc;

       STATUS status = NOT_OK;

    if (OK == CMIMemoryLock(tag,(void **) &server_loc))
    {
        if ((ADDRESS_TYPE_IP_ADDRESS == tuning_data->network.ip.address_type) ||
              (ADDRESS_TYPE_DOMAIN_NAME == tuning_data->network.ip.address_type))
        {
            (*f_URLCreation_Delegate[tuning_data->network.ip.address_type])(tuning_data, server_loc);

            status = OK;
        }

        (void)CMIMemoryUnlock(tag);
    }
    else
    {
        CAL_MSG((CORE_SEVERITY_CAUTION,
                  INS_FILE_LINE,
                  "ConstructCMDCServerURLFromDelivery",
                  "CMI Memory Lock Failed"));
    }
    return status;
}

static void ConstructCMDCServerAddress_IPAddress(DELIVERY_DESC *tuning_data, UBYTE *server_loc)
{
    ULONG offset;
    UBYTE temp_buffer[CAL_MAX_PORT_STR_LEN+1] = {0};

    memset((char *)server_loc, 0, CMDC_MAX_SERVER_URL_LEN);
    /*IPV4 address passed from the application is in Network Byte Order */
    offset = snprintf((char *)server_loc, CMDC_MAX_SERVER_URL_LEN,"http://");

    ConvertInetToAscii(tuning_data->network.ip.address.ip_address.address.IPv4_Address, &server_loc[offset]);
    /*Add port*/
    (void) snprintf((char *)temp_buffer ,CAL_MAX_PORT_STR_LEN+1,":%u",tuning_data->network.ip.port);
    (void) strcat ((char *)server_loc ,(char *)temp_buffer);

}

static void ConstructCMDCServerAddr_Hostname(DELIVERY_DESC *tuning_data, UBYTE *server_loc)
{
    ULONG offset;

    memset((char *)server_loc, 0, CMDC_MAX_SERVER_URL_LEN);

    offset = snprintf((char *)server_loc, CMDC_MAX_SERVER_URL_LEN,"http://");

    (void)strncpy((char *)(server_loc+offset), (char *)(tuning_data->network.ip.address.host_name) ,MAX_IP_DELIVERY_NAME_LENGTH);
    /*Add Port*/
    (void) snprintf((char *)(server_loc + strlen((char*)server_loc)) ,CMDC_MAX_SERVER_URL_LEN- strlen((char *)server_loc) ,":%u",tuning_data->network.ip.port);

}

static STATUS CreateAndSetCMDCServerLocation(DELIVERY_DESC *tuning_data)
{
       MEMORY_TAG cmdc_server_tag;
       DBM_PL_CMDC_SERVER_URL  url_payload;
       STATUS ret_status = NOT_OK;

    /*Create and Set the CMDC server location */
    if (OK == CMIMemoryRequest(&cmdc_server_tag, NO_DISCARD, CMDC_MAX_SERVER_URL_LEN))
    {
        ret_status = ConstructCMDCServerURLFromDelivery(tuning_data, cmdc_server_tag);

        if (OK == ret_status)
        {
             url_payload.serv_tag = cmdc_server_tag;

             (void)OSQEasyPost((void *)&url_payload,
                                  sizeof(url_payload),
                                  DBM_EV_QUEUE,
                                  APP_TASK,
                                  DBM_TASK,
                                  DBM_EV_CMDC_SERVER_URL);
        }
    }
    else
    {
        API_SERVMON_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "APIManualTune",
                        "CMIMemoryRequest failed"));
    }
    return ret_status;
}

#endif /* ENABLE_CAL_SUPPORT */

static STATUS DHCP_Registration(void)
{
    STATUS status = ERROR;

    /* register for DHCP notification to get further updates */
    status = SvmIpStatusHandlerRegisterDhcpNotification();
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "DHCP_Registration",
            "SvmIpStatusHandlerRegisterDhcpNotification status =%d",
            status));


    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetDeliveryDescByXconnection
 *  Description   : Gets the delivery descriptor based on input xconnection
 *
 *  Parameters    : IN: Xconnection
 *                : OUT: delivery* delivery descriptor corresponding to this
 *                :      xconnection would be copied into this
 *  Changes       :
 *  Returns       : STATUS
 *                : ILLEGAL_PARAMETER :- If Null pointer input or
 *                                       invalid xconnection or
 *                                       xconn type playback is given
 *                : NOT_OK : If we not able to get type from xconnection or
 *                           or delivery descriptors from xconnection
 *                : OK : If everything goes well
 *
 ******************************************************************************/
STATUS APIGetDeliveryDescByXconnection(DELIVERY_DESC* delivery, XCONNECTION xconnection)
{
    STATUS ret_status = NOT_OK;
    XCONNTYPE conn_type;

    if((NULL == delivery) ||
       (XCONNECTION_INVALID == xconnection))
    {
        ret_status = ILLEGAL_PARAMETER;
    }
    else
    {
        ret_status = XCGetXconnType(xconnection,&conn_type);

        if((OK == ret_status) && (XCONNTYPE_PLAYBACK == conn_type))
        {
            ret_status = ILLEGAL_PARAMETER;

            API_SERVMON_DBG((CORE_SEVERITY_EXIT,
                             INS_FILE_LINE,
                             "APIGetDeliveryDescByXconnection",
                             "Called by task=%03lu Status = 0x%X R- Playback doesnt have delivery",
                             CORE_GET_TASK_ID,
                             ret_status));
        }
        else if((ret_status = XCGetDeliveryDesc(xconnection,delivery))== OK)
        {
             /*If we were successful convert the tag to what api understands
            before give it to application*/
            delivery->tag = ConvertCoreDelTagToApiDelTag(delivery->tag);

        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeliveryDescByXconnection", "Called by task=%03lu return Status = 0x%X ", CORE_GET_TASK_ID, ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : APISet525LineCompStd
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 *******************************************************************                                                                                                                                        ***********/

STATUS APISet525LineCompStd (VIDEO_STANDARDS std)
{
    SVM_PL_NEW_COMPOSITE_STD    payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status ,status;
    STATUS return_to_app_status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISet525LineCompStd", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* Set payload information */
    payload.video_standard = std;
    payload.line_standard = dls_525_line;

    /* Post message */
    post_status = OSQEasyPostSync(&payload, sizeof(SVM_PL_NEW_COMPOSITE_STD), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
         SVM_EV_NEW_COMPOSITE_STD, &ret_ev, &returned_payload, sizeof(returned_payload));

    if (post_status == OK)
    {
         return_to_app_status = returned_payload.status;
    }
    status = ConvertHDIAPIStatus(STAT_VIDEO, return_to_app_status);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISet525LineCompStd", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGet525LineCompStd
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIGet525LineCompStd (VIDEO_STANDARDS *std)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGet525LineCompStd", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (std == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = Get525LineCompStd(std);

        /* In case value is not cached, return from CORE NVRAM */
        /* PC-Lint: std is converted to ULONG pointer before comparison */
        if(CORE_NVRAM_ULONG_MAX == (*(ULONG*)std))
        {
            status = ConvertHDIAPIStatus(STAT_NVRAM, GetNv525LineCompStd(std));
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGet525LineCompStd", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISet625LineCompStd


 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS APISet625LineCompStd (VIDEO_STANDARDS std)
{
    SVM_PL_NEW_COMPOSITE_STD    payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status ,status;
    STATUS return_to_app_status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISet625LineCompStd", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* Set payload information */
    payload.video_standard = std;
    payload.line_standard = dls_625_line;

    /* Post message */
    post_status = OSQEasyPostSync(&payload, sizeof(SVM_PL_NEW_COMPOSITE_STD), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
         SVM_EV_NEW_COMPOSITE_STD, &ret_ev, &returned_payload, sizeof(returned_payload));

    if (post_status == OK)
    {
         return_to_app_status = returned_payload.status;
    }
    status = ConvertHDIAPIStatus(STAT_VIDEO, return_to_app_status);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISet625LineCompStd", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGet625LineCompStd
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIGet625LineCompStd (VIDEO_STANDARDS *std)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGet625LineCompStd", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (std == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = Get625LineCompStd(std);

        /* In case value is not cached, return from CORE NVRAM */
        /* PC-Lint: std is converted to ULONG pointer before comparison */
        if(CORE_NVRAM_ULONG_MAX == *((ULONG *)std))
        {
            status = ConvertHDIAPIStatus(STAT_NVRAM, GetNv625LineCompStd(std));
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGet625LineCompStd", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APIEnquireVideoParameters
 *  Description   :
 *
 *  Parameters    : VIDEO_CONFIG *vc
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 ******************************************************************************/

STATUS APIEnquireVideoParameters (VIDEO_CONFIG *vc, XCONNECTION xconnection)
{
    STATUS status ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireVideoParameters", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (vc == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)XCGetLock();
        status = ConvertHDIAPIStatus(STAT_VIDEO, EnquireVideoParameters(vc, xconnection));
        (void)XCFreeLock();
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireVideoParameters", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetLineStandard
 *  Description   :
 *
 *  Parameters    : BOOLEAN allow_625, BOOLEAN allow_525
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, NVRAM_FAILURE
 ******************************************************************************/

STATUS APISetLineStandard (BOOLEAN allow_625, BOOLEAN allow_525)
{
    STATUS status ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetLineStandard", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_VIDEO, SetAllowedLineStandards(allow_625, allow_525));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetLineStandard", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetLineStandard
 *  Description   :
 *
 *  Parameters    : BOOLEAN *allowed_625, BOOLEAN *allowed_525
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 ******************************************************************************/

STATUS APIGetLineStandard (BOOLEAN *allowed_625, BOOLEAN *allowed_525)
{
    STATUS status ;
    UBYTE  mask;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetLineStandard", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((allowed_625 == NULL) ||
        (allowed_525 == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetAllowedLineStandards(&mask);

        /* In case value is not cached, return from CORE NVRAM */
        if( CORE_NVRAM_UBYTE_MAX != mask)
        {
            status = GetLineStandard(allowed_625, allowed_525);
        }
        else
        {
            status = ConvertHDIAPIStatus(STAT_NVRAM, GetNvLineStandard(allowed_625, allowed_525));
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetLineStandard", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetDefLineStandard
 *  Description   :
 *
 *  Parameters    : DEF_LINE_STD def_standard
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, NVRAM_FAILURE
 ******************************************************************************/

STATUS APISetDefLineStandard (DEF_LINE_STD def_standard)
{
    STATUS ret_status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDefLineStandard", "Called by task=%03lu", CORE_GET_TASK_ID));

    ret_status = SetDefLineStandard(def_standard);

    return(ret_status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetDefLineStandard
 *  Description   :
 *
 *  Parameters    : DEF_LINE_STD *def_standard
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 ******************************************************************************/

STATUS APIGetDefLineStandard (DEF_LINE_STD *def_standard)
{
    STATUS status ;
    UBYTE  mask;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDefLineStandard", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (def_standard == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetAllowedLineStandards(&mask);

        /* In case value is not cached, return from CORE NVRAM */
        if( CORE_NVRAM_UBYTE_MAX != mask)
        {
            status = GetDefLineStandard(def_standard);
        }
        else
        {
            status = ConvertHDIAPIStatus(STAT_NVRAM, GetNvDefLineStandard(def_standard));
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDefLineStandard", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetEmailIndicator
 *  Description   :
 *
 *  Parameters    : BOOLEAN on
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APISetEmailIndicator (BOOLEAN on_off)
{
    STATUS status ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetEmailIndicator", "Called by task=%03lu", CORE_GET_TASK_ID));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetEmailIndicator", "EmailIndicator %d", on_off));

    status = ConvertHDIAPIStatus(STAT_USRIO,HDIActivateFrontPanelLED(MAIL_LED,on_off));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetEmailIndicator", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetEmailIndicator", "EmailIndicator %d, return status=%d", on_off, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APISetFrontPanelBreathIndicator
 *  Description   : Converts the API indicator to the HDI equivalent and then
 *                  calls the HDI functon to turn the indicator on or off.
 *
 *  Parameters    : UBYTE indicator, BOOLEAN on
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

#ifdef FP_LED_BREATH_SUPPORT
STATUS APISetFrontPanelBreathIndicator(UBYTE indicator, BOOLEAN on)
{
    /* Initialise hdi_indicator to default value. */
    LED_TYPE hdi_indicator;
    STATUS status = OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetFrontPanelBreathIndicator", "Called by task=%03lu", CORE_GET_TASK_ID));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetFrontPanelBreathIndicator", "indicator 0x%x", indicator));

    /* Convert API indicator to HDI equivalent, then call the HDI function. */
    switch(indicator)
    {
        case(INDICATOR_POWERUP):
        {
            hdi_indicator = HDI_LED_POWERING_UP;
        }
        break;

        default:
            status = NOT_OK;
        break;
    }

    if( status == OK)
        status = ConvertHDIAPIStatus(STAT_USRIO,HDISHIM_SetLEDBreathing(hdi_indicator ,on));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetFrontPanelBreathIndicator", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetFrontPanelBreathIndicator", "indicator 0x%x,  return status=%d", indicator, status));

    return(status);
}
#endif /* FP_LED_BREATH_SUPPORT */


/*******************************************************************************
 *
 *  Function Name : APISetFrontPanelIndicator
 *  Description   : Converts the API indicator to the HDI equivalent and then
 *                  calls the HDI functon to turn the indicator on or off.
 *
 *  Parameters    : UBYTE indicator, BOOLEAN on
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APISetFrontPanelIndicator(UBYTE indicator, BOOLEAN on)
{
    /* Initialise hdi_indicator to default value. */
    LED_TYPE hdi_indicator = COMMAND_LED;
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetFrontPanelIndicator", "Called by task=%03lu", CORE_GET_TASK_ID));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetFrontPanelIndicator", "indicator 0x%x", indicator));

    /* Convert API indicator to HDI equivalent, then call the HDI function. */
    switch(indicator)
    {
        case(INDICATOR_MAIL):
        {
            hdi_indicator = MAIL_LED;
#ifdef FEATURE_MTBF_SUPPORT
            on = g_mail_led_indicator_status;
#endif
        }
        break;

        case(INDICATOR_USER_1):
        {
            hdi_indicator = PRIVATE_LED_0;
        }
        break;

        case(INDICATOR_USER_2):
        {
            hdi_indicator = PRIVATE_LED_1;
        }
        break;

        case(INDICATOR_USER_3):
        {
            hdi_indicator = PRIVATE_LED_2;
        }
        break;

        case(INDICATOR_USER_4):
        {
            hdi_indicator = PRIVATE_LED_3;
        }
        break;

        case(INDICATOR_USER_5):
        {
            hdi_indicator = PRIVATE_LED_4;
        }
        break;

        case(INDICATOR_USER_6):
        {
            hdi_indicator = PRIVATE_LED_5;
        }
        break;

        case(INDICATOR_USER_7):
        {
            hdi_indicator = PRIVATE_LED_6;
        }
        break;

        case(INDICATOR_USER_8):
        {
            hdi_indicator = PRIVATE_LED_7;
        }
        break;

        case(INDICATOR_USER_9):
        {
            hdi_indicator = PRIVATE_LED_8;
        }
        break;

        case(INDICATOR_USER_10):
        {
            hdi_indicator = PRIVATE_LED_9;
        }
        break;

        case(INDICATOR_USER_11):
        {
            hdi_indicator = PRIVATE_LED_10;
        }
        break;

        case(INDICATOR_USER_12):
        {
            hdi_indicator = PRIVATE_LED_11;
        }
        break;

        case(INDICATOR_COMMAND):
        {
            hdi_indicator = COMMAND_LED;
        }
        break;

        case(INDICATOR_STANDBY):
        {
            hdi_indicator = STANDBY_LED;
        }
        break;

        case(INDICATOR_ALARM):
        {
            hdi_indicator = ALARM_LED;
        }
        break;

        case(INDICATOR_RECORD):
        {
            hdi_indicator = RECORD_LED;
        }
        break;

        case(INDICATOR_PLAY):
        {
            hdi_indicator = PLAY_LED;
        }
        break;

        case(INDICATOR_ONLINE):
        {
            hdi_indicator = ONLINE_LED;
        }
        break;

        case(INDICATOR_FASTFORWARD):
        {
            hdi_indicator = FASTFORWARD_LED;
        }
        break;

        case(INDICATOR_REWIND):
        {
            hdi_indicator = REWIND_LED;
        }
        break;

        default:
        break;
    }
    status = ConvertHDIAPIStatus(STAT_USRIO,HDIActivateFrontPanelLED(hdi_indicator ,on));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetFrontPanelIndicator", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetFrontPanelIndicator", "indicator 0x%x,  return status=%d", indicator, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetFrontPanelIndicatorEx
 *  Description   : Converts the API indicator to the HDI equivalent and then
 *                  calls the HDI functon to turn the indicator on or off.
 *                  Additionally it also set the color of front panel indicator.
 *
 *  Parameters    : UBYTE indicator, BOOLEAN on, unsigned int color
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APISetFrontPanelIndicatorEx(UBYTE indicator, BOOLEAN on, uint32_t color)
{
    /* Initialise hdi_indicator to default value. */
    LED_TYPE hdi_indicator = COMMAND_LED;
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetFrontPanelIndicatorEx", "Called by task=%03lu", CORE_GET_TASK_ID));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetFrontPanelIndicatorEx", "indicator 0x%x color 0x%x", indicator, color));

    /* Convert API indicator to HDI equivalent, then call the HDI function. */
    switch(indicator)
    {
        case(INDICATOR_MAIL):
        {
            hdi_indicator = MAIL_LED;
#ifdef FEATURE_MTBF_SUPPORT
            on = g_mail_led_indicator_status;
#endif
        }
        break;

        case(INDICATOR_USER_1):
        {
            hdi_indicator = PRIVATE_LED_0;
        }
        break;

        case(INDICATOR_USER_2):
        {
            hdi_indicator = PRIVATE_LED_1;
        }
        break;

        case(INDICATOR_USER_3):
        {
            hdi_indicator = PRIVATE_LED_2;
        }
        break;

        case(INDICATOR_USER_4):
        {
            hdi_indicator = PRIVATE_LED_3;
        }
        break;

        case(INDICATOR_USER_5):
        {
            hdi_indicator = PRIVATE_LED_4;
        }
        break;

        case(INDICATOR_USER_6):
        {
            hdi_indicator = PRIVATE_LED_5;
        }
        break;

        case(INDICATOR_USER_7):
        {
            hdi_indicator = PRIVATE_LED_6;
        }
        break;

        case(INDICATOR_USER_8):
        {
            hdi_indicator = PRIVATE_LED_7;
        }
        break;

        case(INDICATOR_USER_9):
        {
            hdi_indicator = PRIVATE_LED_8;
        }
        break;

        case(INDICATOR_USER_10):
        {
            hdi_indicator = PRIVATE_LED_9;
        }
        break;

        case(INDICATOR_USER_11):
        {
            hdi_indicator = PRIVATE_LED_10;
        }
        break;

        case(INDICATOR_USER_12):
        {
            hdi_indicator = PRIVATE_LED_11;
        }
        break;

        case(INDICATOR_COMMAND):
        {
            hdi_indicator = COMMAND_LED;
        }
        break;

        case(INDICATOR_STANDBY):
        {
            hdi_indicator = STANDBY_LED;
        }
        break;

        case(INDICATOR_ALARM):
        {
            hdi_indicator = ALARM_LED;
        }
        break;

        case(INDICATOR_RECORD):
        {
            hdi_indicator = RECORD_LED;
        }
        break;

        case(INDICATOR_PLAY):
        {
            hdi_indicator = PLAY_LED;
        }
        break;

        case(INDICATOR_ONLINE):
        {
            hdi_indicator = ONLINE_LED;
        }
        break;

        case(INDICATOR_FASTFORWARD):
        {
            hdi_indicator = FASTFORWARD_LED;
        }
        break;

        case(INDICATOR_REWIND):
        {
            hdi_indicator = REWIND_LED;
        }
        break;

        default:
        break;
    }
    status = ConvertHDIAPIStatus(STAT_USRIO,HDIActivateFrontPanelLEDEx(hdi_indicator ,on, color));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetFrontPanelIndicatorEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetFrontPanelIndicatorEx", "indicator 0x%x, color 0x%x, return status=%d", indicator, color, status));

    return(status);
}


#ifdef ENABLE_FP_LED_MULTIBLINK
/*******************************************************************************
 *
 *  Function Name : APISetMultiBlinkFPIndicator
 *  Description   : This function blink the mentioned front panel indicator multiple time based on the input.
 *                  Also it converts the API indicator to the HDI equivalent LED type & then calls HDI api.
 *
 *  Parameters    : Defines for Front Pannel Indicators need to be passed.
 *  Changes       : Multi blink support added for front panel indicators.
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS APISetMultiBlinkFPIndicator(UBYTE indicator, UBYTE no_of_times)
{
    /* Initialise hdi_indicator to default value. */
    LED_TYPE hdi_indicator;
    STATUS status = OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetMultiBlinkFPIndicator", "Called by task=%03lu", CORE_GET_TASK_ID));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetMultiBlinkFPIndicator", "indicator 0x%x", indicator));

    /* Convert LED indicator type id to HDI equivalent, then call the HDI function. */
    switch(indicator)
    {
        case(INDICATOR_COMMAND):
            hdi_indicator = COMMAND_LED;
        break;

        case(INDICATOR_USER_2):
            hdi_indicator = PRIVATE_LED_1;
        break;

        default:
            status = NOT_OK;
        break;
    }

    if(status == OK)
    status = SHIM_MultiBlinkLED(hdi_indicator, no_of_times);
    else
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"APISetMultiBlinkFPIndicator failed", "invalid indicator 0x%x,  return status=%d", indicator, status));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetMultiBlinkFPIndicator", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]APISetMultiBlinkFPIndicator", "indicator 0x%x,  return status=%d", indicator, status));

    return(status);
}
#endif /* ENABLE_FP_LED_MULTIBLINK */

/*******************************************************************************
 *
 *  Function Name : APISetStandby
 *  Description   : Also sets video standard if entering normal operating mode.

 *
 *  Parameters    : OPERATING_MODES standby
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/

STATUS APISetStandby (OPERATING_MODES standby)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetStandby", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_DRIVE, SetSTBOpMode(standby, 0));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetStandby", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetStandby
 *  Description   :
 *
 *  Parameters    : standby
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIGetStandby (OPERATING_MODES *standby)
{
    STATUS status ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetStandby", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (standby == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetSTBOpMode(standby);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetStandby", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

 /*******************************************************************************
 *
 *  Function Name : APISetConfigLNB
 *  Description   : Set NVRAM with new LNB configuration and post SVM event to
 *                  enact LNB change
 *
 *  Parameters    : LNB_CONFIG config
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, NVRAM_FAILURE
 *
 ******************************************************************************/

STATUS APISetConfigLNB (LNB_CONFIG config)
{
    SVM_PL_NEW_LNB_CONFIG new_config;
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetConfigLNB", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* reject call if performing a step scan */
    if ( StepScan_IsSearching() == TRUE )
    {
        status = SEARCH_IN_PROGRESS;
    }
    else
    {

        status = SetNvConfigLNB( config );

        /* Send SVM_EV_NEW_LNB_CONFIG event */

        new_config.config = config;
        (void)OSQEasyPostDlyLoop(&new_config, sizeof(SVM_PL_NEW_LNB_CONFIG),
                           SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                           SVM_EV_NEW_LNB_CONFIG, 1, 0);

        status = ConvertHDIAPIStatus(STAT_NVRAM, status);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetConfigLNB", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetConfigLNB
 *  Description   : Retrieve current LNB configuration from NVRAM
 *
 *  Parameters    : LNB_CONFIG *config
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIGetConfigLNB (LNB_CONFIG *config)
{
    STATUS status ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetConfigLNB", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (config == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = ConvertHDIAPIStatus(STAT_NVRAM, GetNvConfigLNB(config));
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetConfigLNB", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetCompositeVideoOutput
 *  Description   : Retrieves UHF/VHF channel mode and number for remodulator
 *                  RF-output
 *
 *  Parameters    : UHF_CH_NUM *mode, UBYTE *channel_number
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIGetCompositeVideoOutput( CHANNEL_MODE *mode, UBYTE *channel_number )
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetCompositeVideoOutput", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((mode == NULL) ||
        (channel_number == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetChannelMode(mode);
        status = GetChannelNumber(channel_number);

        /* In case value is not cached, return from CORE NVRAM */
        /* PC-Lint: mode is converted to ULONG pointer before comparison */
        if( (CORE_NVRAM_ULONG_MAX == *((ULONG *)mode)) && (CORE_NVRAM_UBYTE_MAX == *channel_number) )
        {
            if ((status = GetNvChannelMode(mode)) == OK)
            {
                status = GetNvChannelNumber(channel_number);
            }

            status = ConvertHDIAPIStatus(STAT_NVRAM, status);
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetCompositeVideoOutput", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetCompositeVideoOutput
 *  Description   : Sets the UHF output for the RF output of the remodulator
 *
 *  Parameters    : UHF_CH_NUM mode, UBYTE channel_number
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/

STATUS APISetCompositeVideoOutput( CHANNEL_MODE channel_mode, UBYTE channel_number)
{
    STATUS status, ret_status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetCompositeVideoOutput", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = SetCompositeVideoOutput( channel_mode, channel_number);
    ret_status = ConvertHDIAPIStatus(STAT_SCART, status);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetCompositeVideoOutput", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(ret_status);
}


/*******************************************************************************
 *
 *  Function Name : APIEnableComponent
 *  Description   : Active or de-activate decoding of specified component
 *
 *  Parameters    : COMPONENT_TYPE component, BOOLEAN enable
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIEnableComponent(COMPONENT_TYPE component, BOOLEAN enable, XCONNECTION xconnection)
{
    SVM_PL_ENABLE_COMPONENT payload;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnableComponent", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* set-up payload */
    payload.xconnection = xconnection;
    payload.component_type = component;
    payload.enable = enable;

    /* post message */
    (void)OSQEasyPost(&payload, sizeof(SVM_PL_ENABLE_COMPONENT), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                SVM_EV_ENABLE_COMPONENT);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnableComponent", "Called by task=%03lu", CORE_GET_TASK_ID));

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : APIStartVideoDecoding
 *  Description   : Activate video ES decoding.
 *
 *  Parameters    : None.
 *  Changes       : None.
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIStartVideoDecoding(XCONNECTION xconnection)
{
    SVM_PL_START_VIDEO_DECODING payload;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIStartVideoDecoding", "Called by task=%03lu", CORE_GET_TASK_ID));

    payload.xconnection = xconnection;

    (void)OSQEasyPost(&payload, sizeof(SVM_PL_START_VIDEO_DECODING), SVM_EV_QUEUE, APP_TASK,
            SVM_TASK, SVM_EV_START_VIDEO_DECODING);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIStartVideoDecoding", "Called by task=%03lu", CORE_GET_TASK_ID));

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : APIStopVideoDecoding
 *  Description   : Halt video ES decoding.
 *
 *  Parameters    : VIDEO_STOP_MODES mode
 *  Changes       : None.
 *  Returns       : OK, ERROR
 *
 ******************************************************************************/

STATUS APIStopVideoDecoding(VIDEO_STOP_MODES mode, XCONNECTION xconnection)
{
    STATUS status;
    SVM_PL_STOP_VIDEO_DECODING payload;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIStopVideoDecoding", "Called by task=%03lu", CORE_GET_TASK_ID));

    payload.xconnection = xconnection;
    payload.stop_mode = mode;
    /* Note; go ahead and halt video even if failed to set stop mode */

    status = OSQEasyPost(&payload, sizeof(SVM_PL_STOP_VIDEO_DECODING), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                         SVM_EV_STOP_VIDEO_DECODING);

    status = (status == OK) ? OK : ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIStopVideoDecoding", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return( status );
}


/*******************************************************************************
 *
 *  Function Name : APISetDefaultFreezeFrameMode
 *  Description   : Updates stop mode used when not decoding video ES.
 *
 *  Parameters    : VIDEO_STOP_MODES mode
 *  Changes       : Stop mode held in NVRAM.
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, NVRAM_FAILURE.
 *
 ******************************************************************************/

STATUS APISetDefaultFreezeFrameMode(VIDEO_STOP_MODES mode)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDefaultFreezeFrameMode", "Called by task=%03lu", CORE_GET_TASK_ID));
    /* To remove Lint warning */
    f_default_video_stop_mode = f_default_video_stop_mode;

    if((status = ConvertHDIAPIStatus(STAT_VIDEO, SetFreezeFrameMode(mode))) == OK)
    {
        /* ULive01121467 */
        f_default_video_stop_mode = mode;
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDefaultFreezeFrameMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}
/*******************************************************************************
 *
 *  Function Name : APISetVideoStopMode
 *  Description   : This API is used to set the stop mode to be used when decoding
 *                  of video is stopped for the particular xconnection.
 *
 *  Parameters    : VIDEO_STOP_MODES stop_mode, Xconnection xconn
 *  Changes       : None
 *  Returns       : OK, NOT_OK , ILLEGAL_PARAMETER, ILLEGAL_FEATURE.
 *
 ******************************************************************************/

STATUS APISetVideoStopMode(VIDEO_STOP_MODES stop_mode, XCONNECTION xconn)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY,
                     INS_FILE_LINE,
                     "APISetVideoStopMode",
                     "Called with stop mode = %u Xconnection = %u", stop_mode, xconn));

    /* Get the pcc for the xconnection */
    status = XCGetCoreConnection(xconn, &pcc);

    /* Consider only xconn types which can have decoder as a consumer */
    if((OK == status) &&
       ((XCONNTYPE_LIVE_VIEWING == pcc->conn_type) ||
       (XCONNTYPE_PLAYBACK == pcc->conn_type) ||
       (XCONNTYPE_VOD_PLAYBACK == pcc->conn_type) ||
       (XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE == pcc->conn_type) ||
       (XCONNTYPE_NETWORK_FILE_PLAYBACK == pcc->conn_type))
       )
    {
        /* Set the video stop mode for the xconnection */
        status = SetXconnVideoStopMode(stop_mode, pcc);
    }
    else
    {
        if(NULL != pcc)
        {
            /* The xconnection passed doesn't have decoder as a consumer */
            status = ILLEGAL_FEATURE;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT,
                     INS_FILE_LINE,
                     "APISetVideoStopMode",
                     "Returns status = %d",status));


    return status;
}
/*******************************************************************************
 *
 *  Function Name : APIGetDefaultFreezeFrameMode
 *  Description   : Obtain stop mode used when not decoding video ES.
 *
 *  Parameters    : VIDEO_STOP_MODES *mode
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 *******************************************************************************/

STATUS APIGetDefaultFreezeFrameMode(VIDEO_STOP_MODES *mode)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDefaultFreezeFrameMode", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (mode == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetFreezeFrameMode(mode);

        /* In case value is not cached, return from CORE NVRAM */
        /* PC-Lint: mode is converted to ULONG pointer before comparison */
        if(CORE_NVRAM_ULONG_MAX == *((ULONG *)mode))
        {
            status = ConvertHDIAPIStatus(STAT_NVRAM, GetNvFreezeFrameMode(mode));
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDefaultFreezeFrameMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIRequestSignalQualityEvents
 *  Description   : Application interface to enable/disable receipt of Signal
 *                  Quality events by posting SVM_EV_ACTIVATE_SIGNAL_LEVEL event
 *
 *  Parameters    : BOOLEAN enable
 *  Changes       : None.
 *  Returns       : OK, ERROR
 *
 ******************************************************************************/

STATUS APIRequestSignalQualityEvents(BOOLEAN enable, XCONNECTION xconnection)
{
    STATUS status;
    SVM_PL_ACTIVATE_SIGNAL_LEVEL payload ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRequestSignalQualityEvents", "Called by task=%03lu", CORE_GET_TASK_ID));

/*CQ 01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    /*Check if the tuner used in the xconn is connected. (It may be disconnected if it is an
      external (USB) tuner )*/
    if (XCCheckTunerConnectivityForXconn(xconnection) != OK)
    {
        status = ERROR;
    }
    else
#endif
    {
        /* forward request to service monitor */
        payload.xconnection  = xconnection;
        payload.is_enabled = enable ;

        status = OSQEasyPost(&payload , sizeof(SVM_PL_ACTIVATE_SIGNAL_LEVEL),
                             SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                             SVM_EV_ACTIVATE_SIGNAL_LEVEL) ;

        if (status != OK )
        {
            status = ERROR;
        }

        API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRequestSignalQualityEvents", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetSkew
 *  Description   : used to configure the mechanical polariser
 *
 *  Parameters    : UBYTE skew
 *  Changes       : None.
 *  Returns       : OK, ERROR, ILLEGAL_FEATURE
 *
 *******************************************************************************/

STATUS APISetSkew( UBYTE skew )
{
    skew = skew; /* to avoid warnings */
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetSkew", "Called by task=%03lu", CORE_GET_TASK_ID));

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : APIStoreHorizPeak
 *  Description   : used to configure the mechanical polariser
 *
 *  Parameters    : UBYTE horizontal_ref skew
 *  Changes       : None
 *  Returns       : OK, ERROR, ILLEGAL_FEATURE
 *
 *******************************************************************************/

STATUS APIStoreHorizPeak( UBYTE horizontal_ref )
{
    horizontal_ref = horizontal_ref; /* to avoid warnings */
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIStoreHorizPeak", "Called by task=%03lu", CORE_GET_TASK_ID));

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : APIStoreVerticalPeak
 *  Description   : used to configure the mechanica polariser
 *
 *  Parameters    : UBYTE vertical_ref
 *  Changes       : None.
 *  Returns       : OK, ERROR, ILLEGAL_FEATURE
 *
 *******************************************************************************/

STATUS APIStoreVerticalPeak( UBYTE vertical_ref )
{
    vertical_ref = vertical_ref; /* to avoid warnings */
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIStoreVerticalPeak", "Called by task=%03lu", CORE_GET_TASK_ID));

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : APIEnquireAudioLimits
 *  Description   :
 *
 *  Parameters    : BYTE *min_level BYTE *max_level BOOLEAN *balance
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIEnquireAudioLimits(BYTE *min_level,BYTE *max_level,BOOLEAN *balance)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireAudioLimits", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((min_level == NULL) ||
        (max_level == NULL) ||
        (balance == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        EnquireAudioLimits(min_level, max_level, balance);
        status = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireAudioLimits", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status) ;
}

STATUS APIIsPassThroughAudioOnHDMI (BOOLEAN *is_pass_through_audio)
{
    STATUS status = OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIIsPassThroughAudioOnHDMI", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (is_pass_through_audio == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        *is_pass_through_audio = HDISHIM_IsPassThroughAudioOnHDMI();
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIIsPassThroughAudioOnHDMI", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetVolume
 *  Description   :
 *
 *  Parameters    : BYTE left_level, BYTE right_level
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIGetVolume (BYTE *left_level,BYTE *right_level)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetVolume", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((left_level == NULL) ||
        (right_level == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetCurrentVolume(left_level, right_level);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetVolume", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetVolume
 *  Description   :
 *
 *  Parameters    : UBYTE volume_level
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/

STATUS APISetVolume (BYTE left_level,BYTE right_level)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetVolume", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_AUDIO, SetCurrentVolume(left_level,right_level));

#if defined(ENABLE_REF_API_SUPPORT) && defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT)
    if (status == OK)
    {
        /*Based on notification type VWS API will get current mute status using APIGetMuteStatus()*/
        VWSS_SP_Ref_NotifyVolumeState(left_level, right_level, 0, SP_REF_NOTIFICATION_TYPE_VOLUME_CHANGE);
    }
#endif
#ifdef ENABLE_VC_SUPPORT
    if (status == OK)
    {
        VC_NotifyVolumeChange(left_level, right_level, FALSE);
    }
#endif

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetVolume", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetDefaultVolume
 *  Description   :
 *
 *  Parameters    : UBYTE *volume_level
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIGetDefaultVolume (BYTE *left_level,BYTE *right_level)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDefaultVolume", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((left_level == NULL) ||
        (right_level == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetDefaultVolume(left_level, right_level);

        /* In case value is not cached, return from CORE NVRAM */
        if((CORE_NVRAM_UBYTE_MAX  == (UBYTE)*left_level) && (CORE_NVRAM_UBYTE_MAX   == (UBYTE)*right_level))
        {
            status = ConvertHDIAPIStatus(STAT_NVRAM, GetDefaultVolumeLevels(left_level, right_level));
        }
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDefaultVolume", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetDefaultVolume
 *  Description   :
 *
 *  Parameters    : UBYTE volume_level
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, NVRAM_FAILURE.
 *
 ******************************************************************************/

STATUS APISetDefaultVolume(BYTE left_level,BYTE right_level)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDefaultVolume", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_NVRAM, SetDefaultVolumeLevels(left_level,right_level));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDefaultVolume", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetMuteStatus
 *  Description   :
 *
 *  Parameters    : BOOLEAN mute - TRUE audio muted, FALSE audio not muted
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APISetMuteStatus (BOOLEAN mute)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetMuteStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_AUDIO, SetMuteStatus(mute));

#if defined(ENABLE_REF_API_SUPPORT) && defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT)
    if (status == OK)
    {
        /*Based on notification type VWS API will get current volume level using APIGetVolume()*/
        VWSS_SP_Ref_NotifyVolumeState(0, 0, mute, SP_REF_NOTIFICATION_TYPE_MUTE_STATE_CHANGE);
    }
#endif
#ifdef ENABLE_VC_SUPPORT
    if (status == OK)
    {
        VC_NotifyVolumeChange(0, 0, mute);
    }
#endif


    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetMuteStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetMuteStatus
 *  Description   :
 *
 *  Parameters    : BOOLEAN mute - TRUE audio muted, FALSE audio not muted
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIGetMuteStatus (BOOLEAN *mute)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetMuteStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (mute == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetMuteStatus(mute);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetMuteStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APISetDigitalMuteStatus
 *  Description   : This API is used to set the digital mute status to TRUE/FALSE.
 *
 *  Parameters    : BOOLEAN digital_mute - TRUE audio muted, FALSE audio not muted
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APISetDigitalMuteStatus (BOOLEAN digital_mute)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDigitalMuteStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_AUDIO, SetDigitalMuteStatus(digital_mute));

#if defined(ENABLE_REF_API_SUPPORT) && defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT)
    if (status == OK)
    {
        /*Based on notification type VWS API will get current volume level using APIGetVolume()*/
        VWSS_SP_Ref_NotifyVolumeState(0, 0, digital_mute, SP_REF_NOTIFICATION_TYPE_MUTE_STATE_CHANGE);
    }
#endif
#ifdef ENABLE_VC_SUPPORT
    if (status == OK)
    {
        VC_NotifyVolumeChange(0, 0, digital_mute);
    }
#endif

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDigitalMuteStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetDigitalMuteStatus
 *  Description   : This API is used to get the previous digital mute status
 *
 *  Parameters    : BOOLEAN *digital_mute - TRUE audio muted, FALSE audio not muted
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIGetDigitalMuteStatus (BOOLEAN *digital_mute)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDigitalMuteStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (digital_mute == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetDigitalMuteStatus(digital_mute);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDigitalMuteStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetAudioRouting
 *  Description   :
 *
 *  Parameters    : audio_route
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIGetAudioRouting (AUDIO_ROUTING *ar)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAudioRouting", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (ar == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetAudioRouting(ar);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAudioRouting", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetAudioRouting
 *  Description   :
 *
 *  Parameters    : audio_route
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/

STATUS APISetAudioRouting(AUDIO_ROUTING ar)
{
    STATUS status;

    (void)SetUserPreferredAudioRouting(ar);

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAudioRouting", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_AUDIO,SetAudioRouting(ar));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAudioRouting", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalSupport
 * Description: Returns audio decoder capabilities:
 *                Dolby Digital decoder is present
 *                IEC 958 (S/P DIF) output support
 *                Dolby digital decoder operational mode switching support
 * Returns:
 *         OK
 *
 * Parameters:
 *      BOOLEAN*         OUT : TRUE if Dolby Digital decoder is supported
 *      IEC958_SUPPORT*  OUT : IEC 958 support
 *      BOOLEAN*         OUT : TRUE if Dolby Digital decoder operational
 *                             mode switching is supported
 *****************************************************************************/
STATUS APIGetDolbyDigitalSupport(BOOLEAN *dd_decoder_present,
                                  IEC958_SUPPORT *iec_958_support,
                                  OPMODE_SUPPORT *op_mode_switching)
{
    STATUS ret_status = ILLEGAL_PARAMETER;
    DIGITAL_AUDIO_PORT_INFO audio_iec958_info;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDolbyDigitalSupport", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((dd_decoder_present != NULL) && (iec_958_support != NULL) && (op_mode_switching != NULL))
    {
        *dd_decoder_present = GetDolbyDigitalDecoderSupport();

        if ( GetDigitalAudioInterfaceCapab())
        {
            GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_iec958_info);
            if (TRUE == audio_iec958_info.output_inuse)
            {
                switch(audio_iec958_info.output_format)
                {
                    case DIGITAL_AUDIO_FORMAT_FIXED_PCM:
                    {
                        *iec_958_support = FIXED_PCM;
                    }
                    break;

                    case DIGITAL_AUDIO_FORMAT_SWITCHABLE:
                    {
                        *iec_958_support = SWITCHABLE;
                    }
                    break;

                    case DIGITAL_AUDIO_FORMAT_NO_SUPPORT:
                    default:
                    {
                        *iec_958_support = NO_IEC958;
                    }
                    break;
                }
            }
            else
            {
                *iec_958_support = NO_IEC958;
            }
        }
        else
        {
            *iec_958_support    = GetIEC958Support();
        }

        *op_mode_switching  = GetDDOperationalModeSwitchingSupport();
        ret_status = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDolbyDigitalSupport", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalInfo
 * Description: Returns audio decoder capabilities:
 *                Dolby Digital decoder is present
 *                for audio output HDMI,SPDIF etc support
 *                Dolby digital decoder operational mode switching support
 * Returns:
 *         OK
 *
 * Parameters:
 *      BOOLEAN*         OUT : TRUE if Dolby Digital decoder is supported
 *      IEC958_SUPPORT*  OUT : DIGITAL_AUDIO_OUTPUT_FORMAT
 *      BOOLEAN*         OUT : TRUE if Dolby Digital decoder operational
 *                             mode switching is supported
 *                       IN : audio_output type
 *****************************************************************************/
STATUS APIGetDolbyDigitalInfo(DIGITAL_AUDIO_OUTPUT_TYPE audio_output , BOOLEAN *dd_decoder_present,
                              DIGITAL_AUDIO_OUTPUT_FORMAT *audio_format, OPMODE_SUPPORT *op_mode_switching)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    if(TRUE == (GetDigitalAudioInterfaceCapab()))
    {
         DIGITAL_AUDIO_PORT_INFO audio_port_info;

         API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDolbyDigitalInfo", "Called by task=%03lu", CORE_GET_TASK_ID));

         if ((dd_decoder_present != NULL) && (audio_format != NULL) && (op_mode_switching != NULL))
         {
             *dd_decoder_present = GetDolbyDigitalDecoderSupport();
             GetAudioPortInfo(audio_output ,&audio_port_info);
             *audio_format = audio_port_info.output_format;
             *op_mode_switching  = GetDDOperationalModeSwitchingSupport();
             ret_status = OK;
         }

         API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDolbyDigitalInfo", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));
    }
    else
    {
        if(audio_output == DIGITAL_AUDIO_IEC958_OUTPUT)
        {
            ret_status = APIGetDolbyDigitalSupport(dd_decoder_present,
                                  (IEC958_SUPPORT *)audio_format,
                                  op_mode_switching);
        }
        else
        {
            ret_status = ILLEGAL_FEATURE;
        }
    }
    return ret_status;
}

/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalEnableStatus
 * Description: Gets the audio stream selection method
 * Returns:
 *         OK
 * Parameters:
 *      DOLBYDIGITAL_STATUS*    OUT : Current audio stream selection method
 *
 ******************************************************************************/
STATUS APIGetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS *dd_status)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDolbyDigitalEnableStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (dd_status != NULL)
    {
        *dd_status = GetDolbyDigitalEnableStatus();
        ret_status = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDolbyDigitalEnableStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return ret_status;
}


/*******************************************************************************
 *
 * Function:    APISetDolbyDigitalEnableStatus
 * Description: Sets the audio stream selection method out of items in
 *                  DOLBYDIGITAL_STATUS:
 *                  DD_PREFERRED     - Use DD, else MPEG audio
 *                  DD_NOT_PREFERRED - Use MPEG audio, else DD
 *                  DD_NEVER         - Do NOT use DD audio
 *                  DD_ONLY          - Only use DD audio
 * Returns:
 *         OK
 * Parameters:
 *      DOLBYDIGITAL_STATUS     IN : Audio stream selection method to set
 *
 ******************************************************************************/
STATUS APISetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS dd_status)
{
    STATUS ret_status = ILLEGAL_PARAMETER;
    DIGITAL_AUDIO_PORT_INFO audio_iec958_info;
    BOOLEAN switchable_source = FALSE;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDolbyDigitalEnableStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if(dd_status == DD_AND_MPEG)
    {
        if ( GetDigitalAudioInterfaceCapab())
        {
            GetAudioPortInfo(DIGITAL_AUDIO_IEC958_OUTPUT,&audio_iec958_info);
            if ( TRUE == audio_iec958_info.output_inuse)
            {
                if ( DIGITAL_AUDIO_FORMAT_SWITCHABLE == audio_iec958_info.output_format )
                {
                    switchable_source = TRUE;
                }
            }
        }
        else if (GetIEC958Support() == SWITCHABLE)
        {
            switchable_source = TRUE;
        }

        if ((GetDolbyDigitalDecoderSupport() == TRUE) || (TRUE != switchable_source))
        {
            ret_status = ERROR;
        }
    }

    if ((ret_status != ERROR ) && (dd_status >= DD_PREFERRED) && (dd_status <= DD_AND_MPEG))
    {
        /* Set the desired Dolby Digital Selection Scheme */
        SetDolbyDigitalEnableStatus (dd_status);

        /* Inform Service Monitor that a Dolby Digital preference has changed */
        (void)OSQEasyPost(NULL, 0, SVM_EV_QUEUE, APP_TASK, SVM_TASK, SVM_EV_AC3_PREFERENCE_CHANGE);

        ret_status = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDolbyDigitalEnableStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 * Function:    APISetAudioPreference
 * Description: Sets the desired audio preference
 *                  AUDIO_PREFERENCE:
 *                  AUDIO_LANGUAGE_PREFERRED_OVER_TYPE - User selected audio
 *                      language takes preference over audio type
 *                  AUDIO_TYPE_PREFERRED_OVER_LANGUAGE - Audio type (Dolby/PCM)
 *                      takes priority over user set audio language
 *
 * Returns:
 *              OK
 * Parameters:
 *              aud_preference     IN : Audio preference selected
 *
 ******************************************************************************/
STATUS APISetAudioPreference(AUDIO_PREFERENCE aud_preference)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAudioPreference", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((aud_preference <= AUDIO_TYPE_PREFERRED_OVER_LANGUAGE))
    {
        APISetCoreConfigParam(SELECT_AUDIO_PREFERENCE, (TAG)aud_preference);

        /* Inform Service Monitor that a audio preference has changed */
        (void)OSQEasyPost(NULL, 0, SVM_EV_QUEUE, APP_TASK, SVM_TASK, SVM_EV_AC3_PREFERENCE_CHANGE);

        ret_status = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAudioPreference", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 * Function:    APIGetAudioPreference
 * Description: Gets the audio preference
 * Returns:
 *         OK
 * Parameters:
 *      aud_preference*    OUT : Current Audio preference set
 *
 ******************************************************************************/
STATUS APIGetAudioPreference(AUDIO_PREFERENCE *aud_preference)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAudioPreference", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (aud_preference != NULL)
    {
        *aud_preference = GetAudioTypePreference();
        ret_status = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAudioPreference", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalOperationalMode
 * Description: Gets the Dolby Digital decoder current operational mode
 * Returns:
 *         OK
 * Parameters:
 *      DOLBYDIGITAL_OPMODE*    OUT : Dolby Digital decoder current
 *                                    operational mode
 *
 ******************************************************************************/
STATUS APIGetDolbyDigitalOperationalMode(DOLBYDIGITAL_OPMODE *dd_opmode)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDolbyDigitalOperationalMode", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (dd_opmode != NULL)
    {
        *dd_opmode = GetDolbyDigitalOperationalMode();
        ret_status = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDolbyDigitalOperationalMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return ret_status;
}


/*******************************************************************************
 *
 * Function:    APISetDolbyDigitalOperationalMode
 * Description: Sets the Dolby Digital decoder operational mode out of items in
 *                  DOLBYDIGITAL_OPMODE:
 *                  OPMODE_LINE - Line output
 *                  OPMODE_RF   - RF output
 * Returns:
 *         OK                - On success
 *         NOT_OK            - if feature is not supported
 *         ILLEGAL_PARAMETER - if given parameter is invalid
 * Parameters:
 *      DOLBYDIGITAL_OPMODE   IN : Dolby Digital decoder
 *                                 operational mode to set
 *
 ******************************************************************************/
STATUS APISetDolbyDigitalOperationalMode(DOLBYDIGITAL_OPMODE dd_opmode)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDolbyDigitalOperationalMode", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((dd_opmode >= OPMODE_LINE_MONO) && (dd_opmode <= OPMODE_RF))
    {
        /* Set the desired Dolby Digital Selection Scheme */
        SetDolbyDigitalOperationalMode (dd_opmode);

        /* Inform Service Monitor that a Dolby Digital preference has changed */
        (void)OSQEasyPost(NULL, 0, SVM_EV_QUEUE, APP_TASK, SVM_TASK, SVM_EV_AC3_PREFERENCE_CHANGE);

        ret_status = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDolbyDigitalOperationalMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : APISetDigitalAudioOutputPreference
 *  Description   : Sets the SPDIF and HDMI  output preference
 *  Parameters    : IN - IDIGITAL_AUDIO_FORMAT_PREFERNCE
 *                : IN - DIGITAL_AUDIO_OUTPUT
 *  Changes       : None.
 *  Returns       : OK/ILLEGAL_FEATURE/ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_OUTPUT_TYPE audio_output ,DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference)
{
    STATUS retStatus = ILLEGAL_PARAMETER;
#ifdef ENABLE_AUTO_EDID_SUPPORT
    DOLBYDIGITAL_STATUS dd_status = DD_NOT_PREFERRED;
    USHORT user_pref_format = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
#endif

    if(TRUE == (GetDigitalAudioInterfaceCapab()))
    {
        DIGITAL_AUDIO_PORT_INFO audio_iec958_info,audio_hdmi_info;

        API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDigitalAudioOutputPreference", "Called by task=%03lu", CORE_GET_TASK_ID));
        /*CQ 980273:Digital Dolby Plus audio pass through for digital audio ports*/
        if((audio_preference == DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF) ||
           (audio_preference == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF)||
           (audio_preference == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF))
        {
            if(audio_output == DIGITAL_AUDIO_HDMI_OUTPUT)
            {
                GetAudioPortInfo(audio_output,&audio_hdmi_info);
#ifdef ENABLE_AUTO_EDID_SUPPORT
                if(IsAutoEdidModeEnabled() == TRUE)
                {
                    GetEdidAudioPref(&dd_status,&user_pref_format);
                    audio_hdmi_info.user_pref_format = user_pref_format;
                    /* Set the desired Dolby Digital Selection Scheme */
                    SetDolbyDigitalEnableStatus (dd_status);
                }
                else
#endif
                {
                    audio_hdmi_info.user_pref_format = audio_preference;
#ifndef ENABLE_AUTO_EDID_SUPPORT
                    /* Fix for Jira-ID EVOFOUBEIN-664 If AUTO_EDID is disabled and the EPG selection is set to STEREO for HDMI,
					core was not saving the user selection in f_dd_enable_status through SetDolbyDigitalEnableStatus.
					Because of this, during PID selection from the PMT, preference is always given to DD_PREFERRED. */
                    if (audio_preference == DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF)
                    {
                        API_SERVMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "APISetDigitalAudioOutputPreference", "audio_preference PCM case, update to DD_NOT_PREFERRED" ));
                        SetDolbyDigitalEnableStatus(DD_NOT_PREFERRED);
                    }
                    else
                    {
                        API_SERVMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "APISetDigitalAudioOutputPreference", "audio_preference DD case, update to DD_PREFERRED"));
                        SetDolbyDigitalEnableStatus(DD_PREFERRED);
                    }
#endif /* ifndef ENABLE_AUTO_EDID_SUPPORT */
                }
                audio_hdmi_info.enabled = TRUE;
                audio_hdmi_info.output_type = audio_output;
                audio_hdmi_info.output_inuse = TRUE;
                SetAudioPortInfo(audio_hdmi_info);
                retStatus = OK;
                (void)OSQEasyPost(NULL, 0, SVM_EV_QUEUE, APP_TASK, SVM_TASK, SVM_EV_AC3_PREFERENCE_CHANGE);
            }
            else if(audio_output == DIGITAL_AUDIO_IEC958_OUTPUT)
            {
                if(audio_preference == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF)
                {
                    retStatus = ILLEGAL_FEATURE;
                }
                else
                {
                    GetAudioPortInfo(audio_output,&audio_iec958_info);
                    audio_iec958_info.user_pref_format = audio_preference;
                    audio_iec958_info.enabled = TRUE;
                    audio_iec958_info.output_type = audio_output;
                    audio_iec958_info.output_inuse = TRUE;
                    SetAudioPortInfo(audio_iec958_info);
                    retStatus = OK;
                }
                (void)OSQEasyPost(NULL, 0, SVM_EV_QUEUE, APP_TASK, SVM_TASK, SVM_EV_AC3_PREFERENCE_CHANGE);
            }
        }
        API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDigitalAudioOutputPreference", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, retStatus));
    }
    else
    {
        if(audio_output == DIGITAL_AUDIO_IEC958_OUTPUT)
        {
           retStatus = APISetIEC958OutputPreference((IEC958_OUTPUT_PREF)audio_preference);
        }
        else
        {
           retStatus = ILLEGAL_FEATURE;
        }
    }
    return retStatus;
}

/******************************************************************************
 *  Function Name : APISetIEC958OutputPreference
 *  Description   : Sets the IEC 958 output preference
 *  Parameters    : IN - IEC958_OUTPUT_PREF iec958OutputPref
 *  Changes       : None.
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APISetIEC958OutputPreference(IEC958_OUTPUT_PREF iec958OutputPref)
{
    STATUS retStatus = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetIEC958OutputPreference", "Called by task=%03lu", CORE_GET_TASK_ID));

    /*This is done for backward compatibilty. Setting this to FALSE will always call OLD shim/hdi calls*/
    SetDigitalAudioInterfaceCapab(FALSE);

    if ( iec958OutputPref == DECODED_PCM_PREF || iec958OutputPref == UNDECODED_AC3_PREF )
    {
        /* Update IEC958 output preference in Service Monitor */
        SetIEC958OutputPref(iec958OutputPref);

        /* Inform Service Monitor that a Dolby Digital preference has changed */
        (void)OSQEasyPost(NULL, 0, SVM_EV_QUEUE, APP_TASK, SVM_TASK, SVM_EV_AC3_PREFERENCE_CHANGE);

        retStatus = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetIEC958OutputPreference", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, retStatus));

    return retStatus;
}


/*******************************************************************************
 *
 *  Function Name : APIGetIEC958OutputPreference
 *  Description   : Gets the IEC 958 output preference
 *  Parameters    : OUT - IEC958_OUTPUT_PREF iec958OutputPref
 *  Changes       : None.
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIGetIEC958OutputPreference(IEC958_OUTPUT_PREF * iec958OutputPref)
{
    STATUS retStatus = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetIEC958OutputPreference", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ( iec958OutputPref != NULL )
    {
        GetIEC958OutputPref(iec958OutputPref);
        retStatus = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetIEC958OutputPreference", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, retStatus));

    return retStatus;
}


/*******************************************************************************
 *
 *  Function Name : APIBleep
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/

STATUS APIBleep(_in_ UBYTE duration)
{
    STATUS func_status ,status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIBleep", "Called by task=%03lu", CORE_GET_TASK_ID));

    func_status = CallBleep(duration);

    status = ConvertHDIAPIStatus(STAT_USRIO,func_status);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIBleep", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIEnquireSTBIdentity
 *  Description   :
 *
 *  Parameters    : STB_IDENTITY *identity
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS APIEnquireSTBIdentity(STB_IDENTITY *identity)
{
    STATUS status ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireSTBIdentity", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (identity == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = EnquirySTBIdentity(identity);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireSTBIdentity", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

#ifdef CORE_FUTURE_USE
/* For backwards compatibility with old Core1.5 API */
static STATUS APIEnquirySTBIdentity(STB_IDENTITY *identity)
{
    STATUS status ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquirySTBIdentity", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (identity == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = EnquirySTBIdentity(identity);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquirySTBIdentity", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}
#endif /* CORE_FUTURE_USE */

/*******************************************************************************
 *
 *  Function Name : APIEnquireSTBIdentityEx
 *  Description   : This function enquires about the STB identity information.
 *
 *  Parameters    : STB_IDENTITY_EX *identity_ex
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS APIEnquireSTBIdentityEx (STB_IDENTITY_EX *identity_ex)
{
    STATUS status ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireSTBIdentityEx", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (identity_ex == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = EnquirySTBIdentityEx(identity_ex);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireSTBIdentityEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIEnquireDriverVersion
 *  Description   :
 *
 *  Parameters    : UBYTE **driver_version
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS APIEnquireDriverVersion(const UBYTE **driver_version)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnquireDriverVersion", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (driver_version == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = EnquireDriverVersion(driver_version);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnquireDriverVersion", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetStartupOperatingMode
 *  Description   : Determine whether the STB should startup in standby or normal
 *
 *  Parameters    : OPERATING_MODES *operationg_mode
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetStartupOperatingMode(OPERATING_MODES *operating_mode)
{
    STATUS status = OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetStartupOperatingMode", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (operating_mode == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        if(ForegroundDownloadMode() != FALSE)
        {
            /*In FDLD box, we support writing last standby state to NVRAM*/
            status = GetNvStartupOperatingMode(operating_mode);
        }
        else
        {
            /*In BDLD box, we do not yet support writing last standby state to NVRAM*/
            *operating_mode = NORMAL_MODE;
        }

        status = ConvertHDIAPIStatus(STAT_NVRAM, status);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetStartupOperatingMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISetScartPin8
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/
STATUS APISetScartPin8 (SCART_PIN8_LEVELS vcr_pin8_level, SCART_PIN8_LEVELS tv_pin8_level)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetScartPin8", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_USRIO, HDISetScartPin8(vcr_pin8_level,tv_pin8_level));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetScartPin8", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetScartPin8
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIGetScartPin8 (SCART_PIN8_LEVELS *vcr_pin8_level, SCART_PIN8_LEVELS *tv_pin8_level)
{
    vcr_pin8_level = vcr_pin8_level;    /*PCLint 715 resolved*/
    tv_pin8_level = tv_pin8_level;

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetScartPin8", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* we dont need to do this yet */
    return (ILLEGAL_FEATURE);
}


/*******************************************************************************
 *
 *  Function Name : APISetScartVideoFormat
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/
STATUS APISetScartVideoFormat (SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetScartVideoFormat", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_USRIO, ScartSetVideoFormat(vcr_video_format, tv_video_format));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetScartVideoFormat", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetScartVideoFormat
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetScartVideoFormat (SCART_VIDEO_FORMATS *vcr_video_format, SCART_VIDEO_FORMATS *tv_video_format)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetScartVideoFormat", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((vcr_video_format == NULL) ||
        (tv_video_format == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = ConvertHDIAPIStatus(STAT_NVRAM, GetNvScartVideoFormat(vcr_video_format, tv_video_format));
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetScartVideoFormat", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGenerateIRMouseCommand
 *  Description   : Passes IR Mouse commands to the drivers.
 *
 *
 *  Parameters    : IR_DEVICE_TYPE device_code, type of remote device to control
 *                    USHORT manufacturer_code,     manufacturer device identifier
 *                    IR_COMMAND command            the command to send
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/

STATUS APIGenerateIRMouseCommand (IR_DEVICE_TYPE device_code, USHORT manufacturer_code, IR_COMMAND command)
{
    device_code = device_code; /* to avoid warnings */
    manufacturer_code = manufacturer_code;
    command = command;
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGenerateIRMouseCommand", "Called by task=%03lu", CORE_GET_TASK_ID));

    return (ILLEGAL_FEATURE);
}

/*******************************************************************************
 *
 *  Function Name : APIGetPnPDeviceInfo
 *  Description   : This API is to be called to get the information of the
 *                  plug and play device connected to the Set top box.
 *
 *  Parameters    : PNP_DEVICE_INFO *pnp_dev_info,pointer to device information structure
 *                  USHORT *num_of_device, number of devices
 *  Changes       :
 *  Returns       : ILLEGAL_FEATURE
 *
 ******************************************************************************/

STATUS APIGetPnPDeviceInfo (PNP_DEVICE_INFO *pnp_dev_info,USHORT *num_of_device)
{
    pnp_dev_info = pnp_dev_info;    /*PCLint 715 resolved*/
    num_of_device = num_of_device;

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetPnPDeviceInfo", "Called by task=%03lu", CORE_GET_TASK_ID));

    return (ILLEGAL_FEATURE);
}

/*******************************************************************************
 *
 *  Function Name : APIGetPnPDeviceInfoList
 *  Description   : This API is to be called to get the information of the
 *                  plug and play device connected to the Set top box.
 *
 *  Parameters    : PNP_DEVICE_INFO_EX *pnp_dev_info,pointer to device information structure
 *                  USHORT *num_of_device, number of devices
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/
STATUS APIGetPnPDeviceInfoList (PNP_DEVICE_INFO_EX *pnp_dev_info,USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetPnPDeviceInfoList", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((pnp_dev_info != NULL) && (num_of_device != NULL) && (*num_of_device)!=0)
    {
        ret_status = CoreGetPnPDeviceInfo(pnp_dev_info,num_of_device, bus_type, device_type);
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetPnPDeviceInfoList", "Called by task=%03lu", CORE_GET_TASK_ID));

    return (ret_status);
}

/*******************************************************************************
 *
 *  Function Name : ConvertHDIAPIStatus
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS ConvertHDIAPIStatus(STATUS_LEVEL stat_level,HDI_STATUS status)
{
    STATUS  retstat = ERROR;

    switch(status)
    {
        case OK:
                    retstat = OK;
                    break;
        case FEATURE_NOT_SUPPORTED:
        case FEATURE_NOT_IMPLEMENTED:
        case HARDWARE_RESTRICTION:
                    retstat = ILLEGAL_FEATURE;
                    break;
        case PARAMETER_ERROR:
                    retstat = ILLEGAL_PARAMETER;
                    break;
        default:
                switch (stat_level)
                {
                    case STAT_VIDEO:
                    case STAT_AUDIO:
                    case STAT_NVRAM:
                                    if (status == NVRAM_WRITE_FAIL)
                                        retstat = NVRAM_FAILURE;
                                    break;
                    case STAT_USRIO:
                    case STAT_SCART:
                    case STAT_DRIVE:
                    case STAT_FRONT:
                    case STAT_ROUTE:
                    default:
                            break;

                 }
                 break;
    }
    return(retstat);
}


/*******************************************************************************
 *
 *  Function Name : ConvertApiFecRatesToHdiSpreadingFactor
 *  Description   : It converts the spreading factor sent by EPG / sent thro'
 *                  NIT to the FEC Rate which the HDI can comprehend.
 *  Parameters    : spreading_factor [IN] - Spreading factor
 *                  *fec_rate [IN/OUT] - Allocated pointer as input and this
 *                                       function will populate with the corresponding
 *                                       FEC value which is understood by driver
 *  Changes       :
 *  Returns       : OK - Success
 *                  ILLEGAL_PARAMETER - If parameter is not correct
 *
 ******************************************************************************/
STATUS ConvertApiFecRatesToHdiSpreadingFactor(UBYTE spreading_factor, FEC_RATES *fec_rate)
{
    STATUS status = OK;

    if ((fec_rate == NULL) || (spreading_factor > DVB_FEC_INNER_1_4) || (spreading_factor < DVB_FEC_INNER_1_2))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(spreading_factor)
        {
            case DVB_FEC_INNER_1_2:
                *fec_rate = FEC_2_3;
                break;

            case DVB_FEC_INNER_2_3:
                *fec_rate = FEC_3_4;
                break;

            case DVB_FEC_INNER_3_4:
                *fec_rate = FEC_5_6;
                break;

            case DVB_FEC_INNER_5_6:
                *fec_rate = FEC_7_8;
                break;

            case DVB_FEC_INNER_7_8:
                *fec_rate = FEC_1_3;
                break;

            case DVB_FEC_INNER_1_3:
                *fec_rate = FEC_1_4;
                break;

            case DVB_FEC_INNER_1_4:
                *fec_rate = FEC_2_4;
                break;

            default:
                status = ERROR;
                *fec_rate = FEC_2_3;
                break;

        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ConvertApiFecInnerToHdiFecRates
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertApiFecInnerToHdiFecRates(UBYTE fec_inner, FEC_RATES *fec_rate)
{
    STATUS status = OK;

    if (fec_rate == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(fec_inner)
        {
            case DVB_FEC_INNER_1_2:
                *fec_rate = FEC_1_2;
            break;
            case DVB_FEC_INNER_2_3:
                *fec_rate = FEC_2_3;
            break;
            case DVB_FEC_INNER_3_4:
                *fec_rate = FEC_3_4;
            break;
            case DVB_FEC_INNER_5_6:
                *fec_rate = FEC_5_6;
            break;
            case DVB_FEC_INNER_7_8:
                *fec_rate = FEC_7_8;
            break;
            case DVB_FEC_INNER_1_3:
                *fec_rate = FEC_1_3;
            break;
            case DVB_FEC_INNER_1_4:
                *fec_rate = FEC_1_4;
            break;
            case DVB_FEC_INNER_2_4:
                *fec_rate = FEC_2_4;
            break;
            case DVB_FEC_INNER_2_5:
                *fec_rate = FEC_2_5;
            break;
            case DVB_FEC_INNER_3_5:
                *fec_rate = FEC_3_5;
            break;
            case DVB_FEC_INNER_4_5:
                *fec_rate = FEC_4_5;
            break;
            case DVB_FEC_INNER_8_9:
                *fec_rate = FEC_8_9;
            break;
            case DVB_FEC_INNER_9_10:
                *fec_rate = FEC_9_10;
            break;
            case DVB_FEC_INNER_NONE:
                *fec_rate = FEC_NONE;
            break;
            case DVB_FEC_INNER_AUTO:
                *fec_rate = FEC_AUTO;
            break;

            /* HDI does not accept DVB_FEC_INNER_UNDEFINED */
            default:
                status = ERROR;
                *fec_rate = FEC_1_2;
            break;
        }
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ConvertApiPolarisationToHdiPolarisation
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertApiPolarisationToHdiPolarisation(UBYTE polarisation, POLARISATION *polarise)
{
    STATUS status = OK;

    if (polarise == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(polarisation)
        {
            case DVB_POLARISATION_H:
                *polarise = HORIZONTAL;
            break;
            case DVB_POLARISATION_V:
                *polarise = VERTICAL;
            break;
            case DVB_POLARISATION_CL:
                *polarise = LHCP;
            break;
            case DVB_POLARISATION_CR:
                *polarise = RHCP;
            break;
            default:
                status = ERROR;
                *polarise = HORIZONTAL;
            break;
        }
    }
    return(status);
}



/*******************************************************************************
 *
 *  Function Name : ConvertApiQamToHdiQamType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertApiQamToHdiQamType(UBYTE modulation, CABLE_QAM_MODE *qam)
{
    STATUS status = OK;

    if (qam == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(modulation)
        {
            case DVB_QAM16:
                *qam = CABLE_QAM16;
            break;
            case DVB_QAM32:
                *qam = CABLE_QAM32;
            break;
            case DVB_QAM64:
                *qam = CABLE_QAM64;
            break;
            case DVB_QAM128:
                *qam = CABLE_QAM128;
            break;
            case DVB_QAM256:
                *qam = CABLE_QAM256;
            break;
            case DVB_QAM_UNDEFINED:
                *qam = CABLE_QAM_UNKNOWN;
            break;
            default:
                *qam = CABLE_QAM_UNKNOWN;
                status = ERROR;
            break;
        }
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ConvertApiFecOuterToHdiFecOuter
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertApiFecOuterToHdiFecOuter(UBYTE fec_outer, FEC_OUTERS *fec_out)
{
    STATUS status = OK;

    if (fec_out == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(fec_outer)
        {
            case DVB_FEC_OUTER_NONE:
                *fec_out = OUTERS_NO_FEC;
            break;
            case DVB_FEC_OUTER_RS:
                *fec_out = OUTERS_REED_SOLOMON;
            break;
            /* Not suppoerted by HDI */
            default:
                status = ERROR;
                *fec_out = OUTERS_REED_SOLOMON;
            break;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ConvertHdiPolarisationToApiPolarisation
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertHdiPolarisationToApiPolarisation(POLARISATION polarise, UBYTE *polarisation)
{
    STATUS status = OK;

    if (polarisation == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(polarise)
        {
            case HORIZONTAL:
                *polarisation = DVB_POLARISATION_H;
            break;
            case VERTICAL:
                *polarisation = DVB_POLARISATION_V;
            break;
            case LHCP:
                *polarisation = DVB_POLARISATION_CL;
            break;
            case RHCP:
                *polarisation = DVB_POLARISATION_CR;
            break;
            default:
                status = ERROR;
                *polarisation = DVB_POLARISATION_H;
            break;
        }
    }
    return(status);
}




/*******************************************************************************
 *
 *  Function Name : ConvertHdiQamTypeToApiQam
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertHdiQamTypeToApiQam(QAM_TYPE qam, UBYTE *modulation)
{
    STATUS status = OK;

    if (modulation == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(qam)
        {
            case QAM16:
                *modulation = DVB_QAM16;
            break;
            case QAM32:
                *modulation = DVB_QAM32;
            break;
            case QAM64:
                *modulation = DVB_QAM64;
            break;
            case QAM128:
                *modulation = DVB_QAM128;
            break;
            case QAM256:
                *modulation = DVB_QAM256;
            break;
            case QAM_UNKNOWN:
                *modulation = DVB_QAM_UNDEFINED;
            break;
            default:
                *modulation = DVB_QAM_UNDEFINED;
                status = ERROR;
            break;
        }
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ConvertHdiFecOuterToApiFecOuter
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertHdiFecOuterToApiFecOuter(FEC_OUTERS fec_out, UBYTE *fec_outer)
{
    STATUS status = OK;

    if (fec_outer == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(fec_out)
        {
            case OUTERS_NO_FEC:
                *fec_outer = DVB_FEC_OUTER_NONE;
            break;
            case OUTERS_REED_SOLOMON:
                *fec_outer = DVB_FEC_OUTER_RS;
            break;
            /* Not suppoerted by HDI */
            default:
                status = ERROR;
                *fec_outer = DVB_FEC_OUTER_RS;
            break;
        }
    }
    return(status);
}



/*******************************************************************************
 *
 *  Function Name : ConvertHdiFecRatesToApiFecInner
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertHdiFecRatesToApiFecInner(FEC_RATES fec_rate, UBYTE *fec_inner)
{
    STATUS status = OK;

    if (fec_inner == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(fec_rate)
        {
            case FEC_1_2:
                *fec_inner = DVB_FEC_INNER_1_2;
            break;
            case FEC_2_3:
                *fec_inner = DVB_FEC_INNER_2_3;
            break;
            case FEC_3_4:
                *fec_inner = DVB_FEC_INNER_3_4;
            break;
            case FEC_5_6:
                *fec_inner = DVB_FEC_INNER_5_6;
            break;
            case FEC_7_8:
                *fec_inner = DVB_FEC_INNER_7_8;
            break;
            case FEC_1_3:
                *fec_inner = DVB_FEC_INNER_1_3;
            break;
            case FEC_1_4:
                *fec_inner = DVB_FEC_INNER_1_4;
            break;
            case FEC_2_4:
                *fec_inner = DVB_FEC_INNER_2_4;
            break;
            case FEC_2_5:
                *fec_inner = DVB_FEC_INNER_2_5;
            break;
            case FEC_3_5:
                *fec_inner = DVB_FEC_INNER_3_5;
            break;
            case FEC_4_5:
                *fec_inner = DVB_FEC_INNER_4_5;
            break;
            case FEC_8_9:
                *fec_inner = DVB_FEC_INNER_8_9;
            break;
            case FEC_9_10:
                *fec_inner = DVB_FEC_INNER_9_10;
            break;
            case FEC_NONE:
                *fec_inner = DVB_FEC_INNER_NONE;
            break;
            case FEC_AUTO:
                *fec_inner = DVB_FEC_INNER_AUTO;
            break;

            /* HDI does not accept DVB_FEC_INNER_UNDEFINED */
            default:
                status = ERROR;
                *fec_inner = DVB_FEC_INNER_NONE;
            break;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : StartTuningMonitoring
 *  Description      : Will enable EPG to monitor signal strength
 *
 *  Parameters      : IN  : tuning monitor info
 *                        : OUT: xconnection
 *  Changes         :
 *  Returns            : STATUS OK (always)
 *
 ******************************************************************************/
static STATUS StartTuningMonitoring(TUNING_MONITORING_INFO *tuning_mon_info,
                                       XCONNECTION* xconnection )
{
    STATUS                   ret_status          = ERROR;
    STATUS                   post_status         = NOT_OK;
    ULONG                    ret_ev              = 0;
    PRODUCER_DEV_TYPE        prod_type           = PDT_UNSPECIFIED;
    SVM_PL_TUNING_MONITORING payload;
    SVM_PL_SYNC_RETURN       returned_payload;

   *xconnection      = XCONNECTION_INVALID;

#ifdef CDI
    payload.mon_info = *((SVM_TUNING_MONITORING_INFO*)tuning_mon_info);
#else /* HDI */
    payload.mon_info.tuning_mon_param_type = tuning_mon_info->tuning_mon_param_type;
    payload.mon_info.tuner_info            = tuning_mon_info->tuner_info;
#endif

    /* Making OSQ Post sync call with Indefinite timeout value instead of 300 ticks for start tuning monitoring,
    since sometimes OSQ post call is failed with timeout error & monitoring is not started for some tuners */
    post_status = OSQEasyPostSyncTimeout(
                        &payload,
                        sizeof(SVM_PL_TUNING_MONITORING),
                        SVM_EV_QUEUE,
                        APP_TASK,
                        SVM_TASK,
                        SVM_EV_TUNING_MONITORING,
                        &ret_ev,
                        &returned_payload,
                        sizeof(returned_payload),
                        OS_NO_TIMEOUT);
    if (OK == post_status)
    {
        ret_status = (returned_payload.status) ? ERROR : OK;

        if (OK == ret_status)
        {
            prod_type = ConvertAPIFETypeToCoreFEType (tuning_mon_info->tuner_info.tuner_type);
            XCGetLock();
            /* Get X-Connection Number */
            if (XCCheckFrontEndUsed(prod_type, tuning_mon_info->tuner_info.tuner_no, xconnection) != OK)
            {
                ret_status = ERROR;
            }
            (void)XCFreeLock();
        }
    }

    return(ret_status);
}

/*******************************************************************************
 *
 *  Function Name : APIStartTuningMonitoring
 *  Description      : Will enable EPG to monitor signal strength
 *
 *  Parameters      : IN  : tuning monitor info
 *                        : OUT: xconnection
 *  Changes         :
 *  Returns            : STATUS OK/Error/ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIStartTuningMonitoring(const TUNING_MONITORING_INFO* tuning_mon_info,
                                    XCONNECTION* xconnection )
{
    STATUS                   api_status          = ERROR;
    TUNING_MONITORING_INFO   new_tuning_mon_info;
    PRODUCER_DEV_TYPE           prod_type;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIStartTuningMonitoring", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((tuning_mon_info == NULL) || (xconnection == NULL) ||
        (tuning_mon_info->tuning_mon_param_type == TUNING_MONITORING_PARAM_TYPE_DELIVERY_DESC) ||
         (tuning_mon_info->tuner_info.tuner_type == IP_FRONTEND) ||  tuning_mon_info->tuner_info.tuner_type == NWF_FRONTEND)
    {
        api_status = ILLEGAL_PARAMETER;
    }
    else
    {
        new_tuning_mon_info = *tuning_mon_info;

        /*  If the tuner type is invalid we should get home network tuner type from null consumer descriptor tag */
        if(INVALID_FRONTEND == tuning_mon_info->tuner_info.tuner_type)
        {
            new_tuning_mon_info.tuner_info.tuner_type = ConvertCoreDelTagToAPIFEType(GetNULLConsumerDescriptorTagForTunerMon());
        }

        ConvertApiFrontEndTypeToCoreType(&prod_type, new_tuning_mon_info.tuner_info.tuner_type);
        if(OK == ConvertApiTunerNoToCoreTunerNo(prod_type, tuning_mon_info->tuner_info.tuner_no, &(new_tuning_mon_info.tuner_info.tuner_no)))
        {
            api_status = StartTuningMonitoring(&new_tuning_mon_info, xconnection);
        }
        else
        {
            api_status = ILLEGAL_PARAMETER;
        }

    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIStartTuningMonitoring", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, api_status));

    return (api_status);
}


/*******************************************************************************
 *
 *  Function Name : APIEndTuningMonitoring
 *  Description   : Destroy xconnection created for the tuner monitoring purposes only
 *
 *  Parameters    : IN: xconnection
 *
 *  Changes       :
 *  Returns       : STATUS OK, ERROR
 *
 ******************************************************************************/

STATUS APIEndTuningMonitoring(XCONNECTION xconnection)
{
    SVM_PL_END_TUNING_MONITORING payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS status = ERROR;
    STATUS post_status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEndTuningMonitoring", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* Setup payload */
    payload.xconnection = xconnection;

    /* Post message */
    /* Making OSQ Post sync call with Indefinite timeout value for stop tuning monitoring,
    since sometimes OSQ post call is failed with timeout error & monitoring is not started for some tuners */
    post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_END_TUNING_MONITORING), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                                  SVM_EV_END_TUNING_MONITORING, &ret_ev,  &returned_payload,  sizeof(returned_payload),
                                  OS_NO_TIMEOUT);

    if (post_status == OK)
    {
        status = returned_payload.status;
        if (status == NOT_OK)
        {
            status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEndTuningMonitoring", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetXConnectionType
 *  Description   : returns xconnection type  in API format
 *
 *  Parameters    : IN: xconnection OUT:ptr to the xconn type
 *
 *  Changes       :
 *  Returns       : STATUS OK, ERROR
 *
 ******************************************************************************/
STATUS APIGetXConnectionType(XCONNECTION xconnection, XCONNTYPE *conn_type)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetXConnectionType", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (conn_type == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = XCGetXconnType(xconnection, conn_type);
        if (status == NOT_OK)
        {
            status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetXConnectionType", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetXConnectionByType
 *  Description   : returns xconnection
 *
 *  Parameters    : IN: xconnection type in APP format OUT:ptr to the xconn
 *
 *  Changes       :
 *  Returns       : STATUS OK, ERROR
 ******************************************************************************/

STATUS APIGetXConnectionByType(XCONNECTION *xconnection, XCONNTYPE conn_type)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetXConnectionByType", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (xconnection == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)XCGetLock();    /* Called by other tasks, we need to lock */
        status = XCGetXconnByType (xconnection, conn_type);
        (void)XCFreeLock();
        if (status == NOT_OK)
        {
            status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetXConnectionByType", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIGetDiagnosticParameter
 *  Description   : This function gets the diagnostic parameter specified by
 *                    the diagnostic_type argument.
 *
 *  Arguments In  : diagnotic_type    - The type of diagnostic parameter to get
 *
 *  Modifies      : diagnostic_parameter    - The returned parameter
 *  Returns       : OK if successful, CALLING_PARAMETER_ERROR if undefined
 *                    diagnostic type or ERROR if parameter could not be obtained.
 *
 ******************************************************************************/
STATUS APIGetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDiagnosticParameter", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (diagnostic_parameter == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        /* Now we make the real call to the diagnostics - wrapper layer */

        status = COREGetDiagnosticParameter(diagnostic_type, diagnostic_parameter);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDiagnosticParameter", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/****************************************************************************
 *
 *  Function Name : APIGetDiagnosticParameterEx
 *  Description   : This function gets the diagnostic parameter specified by
 *                  the diagnostic_type argument and the Network Device type.
 *
 *  Arguments In  : diagnotic_type    - The type of diagnostic parameter to get
 *                : nw_dev_type       - The Network Device type.
 *
 *  Modifies      : diagnostic_parameter    - The returned parameter
 *  Returns       : OK if successful, CALLING_PARAMETER_ERROR if undefined
 *                    diagnostic type or ERROR if parameter could not be obtained.
 *
 ******************************************************************************/
STATUS APIGetDiagnosticParameterEx(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter,ULONG nw_dev_type)
{
    STATUS status = ERROR;
    NW_DEV_TYPE nw_device = (NW_DEV_TYPE)nw_dev_type;
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDiagnosticParameterEx", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (diagnostic_parameter == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }

    else if (nw_device == INVALID_DEV)
    {   /* For preserving legacy support, we send nw_dev_type as 0x7F (Invalid Device Type) */
        /* Now we make the real call to the diagnostics - wrapper layer */

        status = COREGetDiagnosticParameter(diagnostic_type, diagnostic_parameter);
    }
    else
    {   /* With EWC support we have Network Device Type parameter to retrive dignostics information per interface (Ethernet or Wi-fi) */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        status = EthernetNetworkInfoDiagHandlerEx(diagnostic_type, diagnostic_parameter,nw_device);
#else
        if ((nw_device == ETHERNET_DEV) || (nw_device == MOCA_DEV) || (nw_device == BRIDGE_DEV))
        {
            status = COREGetDiagnosticParameter(diagnostic_type, diagnostic_parameter);
        }
#endif
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDiagnosticParameterEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/****************************************************************************
 *
 *  Function Name : APIGetFeatureDiagnosticsInfo
 *  Description   : This function gets the diagnostic info for the feature specified by
 *                    the feature_id argument.
 *
 *  Arguments In  : feature_id : The feature to get diagnostic info.
 *                          buffer_size : The output buffer size.
 *
 *  Modifies      : diagnostics_info    - The returned parameter
 *  Returns       : OK if successful, ILLEGAL_PARAMETER if diagnostics_info is not allocated memory
 *                      or buffer_size is zero, ERROR if improper feature_id.
 *
 ******************************************************************************/
STATUS APIGetFeatureDiagnosticsInfo(DIAGNOSTIC_FEATURE_ID feature_id,
    USHORT buffer_size, UBYTE *diagnostics_info)
{
    STATUS status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetFeatureDiagnosticsInfo", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ( (NULL == diagnostics_info) || (0 == buffer_size))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch (feature_id)
        {
            case FEATURE_ID_CAL:
                status = FillServiceListandEventListCacheInfo(diagnostics_info, buffer_size);
                break;

#ifdef HTTPC_USED
            case FEATURE_ID_HTTP:
                status  = FetchHttpDiagnosticInfo(diagnostics_info,buffer_size);
                break;
#endif

#ifdef DSMCC_USED
            case FEATURE_ID_DSMCC:
                status  = FetchDSMCCDiagnosticInfo(diagnostics_info,buffer_size);
                break;
#endif

            case FEATURE_ID_MEDIA_CONN_INFO:
                status = FetchMediaConnDiagnosticInfo(diagnostics_info, buffer_size);
                break;

            case FEATURE_ID_AMS:
                status = FetchAmsDiagnosticInfo(diagnostics_info, buffer_size);
                break;

            case FEATURE_ID_IFACE_STATISTICS:
#ifdef IP_STACK_USED
                status = FetchIfaceStatisticsDiagnosticInfo(diagnostics_info, buffer_size);
#endif
                break;

#ifdef HDTV
            case FEATURE_ID_AV_OUTPUT:
                /* Currently only HDTV related diagnostics is implemented. Later this can be extended to all ports. */
                status = HDTVAvOutputDiag(diagnostics_info, buffer_size);
                break;
#endif /*HDTV*/

            default:
                break;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetFeatureDiagnosticsInfo", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

/****************************************************************************
 *
 *  Function Name : APIGetABRDiagnosticParameter
 *  Description   : This function gets the diagnostic parameter specified by
 *                    the diagnostic_type argument.
 *
 *  Arguments In  : diagnotic_type    - The type of diagnostic parameter to get
 *
 *  Modifies      : xconn    - xconnection for which diagnostics info is to be returned
 *  Returns       : OK if successful, CALLING_PARAMETER_ERROR if undefined
 *                    diagnostic type or ERROR if parameter could not be obtained.
 *
 *     ULive01157600: CLONE of 1273177: [PTM] Core and Engine Diagnostics enhancements
 ******************************************************************************/
STATUS APIGetABRDiagnosticParameter(XCONNECTION xconn , void* diagnostic_info , UBYTE res)
{
    STATUS status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetABRDiagnosticParameter", "Called by task=%03lu", CORE_GET_TASK_ID));

    res = res;

    if (diagnostic_info != NULL)
    {
        /* Now we make the real call to the diagnostics - wrapper layer */
#ifdef ENABLE_NWFILE_PLAYBACK
        status = SVMABRGetDiagnosticParameter(xconn, diagnostic_info );
#endif /*ENABLE_NWFILE_PLAYBACK*/
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetABRDiagnosticParameter", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/***********************************************************************
 *
 *  Function Name : APISetDiagnosticParameter
 *  Description   : This function sets the diagnostic parameter
 *                  specified by the diagnostic_type argument.
 *
 *  Arguments In  : diagnostic_type - The type of diagnostic parameter
 *                                    to set.
 *
 *  Modifies      : None.
 *  Returns       : OK if successful,
 *                  ILLEGAL_PARAMETER if undefined diagnostic type
 *                  or NOT_OK if parameter could not be set.
 *
 ***********************************************************************/
STATUS APISetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDiagnosticParameter", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (diagnostic_parameter == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch((int)diagnostic_type)
        {
            case VOD_STB_CATALOGUE_ID:
            /*lint -fallthrough*/
            case VOD_SERVICE_GROUP_ID:
            /*lint -fallthrough*/
            case DOCSIS_DS_CHANNEL_FREQ:
            {

                status = SetDiagnosticParameter(diagnostic_type, diagnostic_parameter);
            }
            break;
            default:
            break;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDiagnosticParameter", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/******************************************************************************
*  Function Name : APIEnableIRReceiverPower
*  Description   : Allows the application to control the dc power, which is
*                  output on the STB second RF output to the IR receiver (TV Link).
*
*  Parameters    : enabled  TRUE to enable dc power, FALSE to disable.
*  Changes       : NONE
*  Returns       : OK
*                  ERROR
*                  ILLEGAL_FEATURE
*                  ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APIEnableIRReceiverPower(BOOLEAN enabled)
{
    HDI_STATUS hdi_status;
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnableIRReceiverPower", "Called by task=%03lu", CORE_GET_TASK_ID));

    hdi_status = HDISetIRReceiverPower(enabled);
    status = ConvertHDIAPIStatus(STAT_USRIO, hdi_status);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnableIRReceiverPower", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

#ifndef ENABLE_IP_MPF_SUPPORT
/******************************************************************************
*
 *  Function Name : APIDHCPControlEnable
 *  Description   : This API disables or enables DHCP. In case of a disable
 *                  request this function will apply the static network parameters
 *                  set through the prior API call APISetNetworkParameters to the
 *                  TCP/IP stack. In case the static network parameters are not set
 *                  through a prior call to APISetNetworkParameters this function
 *                  will fail returning an error ERR_NO_NETWORK_PARAMETERS. In case
 *                  of an enable it will close and re-open the interface to acquire
 *                  the network parameters dynamically through DHCP.
 *  Input Params  : state - TRUE/FALSE
 *  Output Params :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIDHCPControlEnable(BOOLEAN state)
{
    STATUS status;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIDHCPControlEnable","Start"));

#if ((defined (TRECK_USED) && !defined (CDI)) || defined (TRECK_DHCP_CLIENT_CDI))

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIDHCPControlEnable", "Called by task=%03lu", CORE_GET_TASK_ID));
    status = DHCPControlEnable(state);
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDHCPControlEnable", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

#else

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIDHCPControlEnable", "Called by task=%03lu", CORE_GET_TASK_ID));
    status = ILLEGAL_FEATURE;

#endif
    return (status);
}

/******************************************************************************
 *
 *  Function Name : APISetNetworkParameters
 *  Description   : This API allows the user to set the network parameters to be
 *                  applied when APIDHCPControlEnable is called.
 *  Input Params  : net_params - ip, gateway, subnet settings.
                    interface_type - The interface to apply the settings to.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type)
{
    STATUS status;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetNetworkParameters","Start"));

#if ((defined (TRECK_USED) && !defined (CDI)) || defined (TRECK_DHCP_CLIENT_CDI))

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetNetworkParameters", "Called by task=%03lu", CORE_GET_TASK_ID));
    status = SetNetworkParameters(net_params, interface_type);
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetNetworkParameters", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

#else

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetNetworkParameters", "Called by task=%03lu", CORE_GET_TASK_ID));
    status = ILLEGAL_FEATURE;

#endif
    return (status);
}

/******************************************************************************
*
 *  Function Name : APIDHCPControlEnableEx
 *  Description   : This API disables or enables DHCP. In case of a disable
 *                  request this function will apply the static network parameters
 *                  set through the prior API call APISetNetworkParameters to the
 *                  TCP/IP stack. In case the static network parameters are not set
 *                  through a prior call to APISetNetworkParameters this function
 *                  will fail returning an error ERR_NO_NETWORK_PARAMETERS. In case
 *                  of an enable it will close and re-open the interface to acquire
 *                  the network parameters dynamically through DHCP.
 *  Input Params  : state - TRUE/FALSE
 *                       dev_type : Ethernet/Wifi
 *  Output Params :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIDHCPControlEnableEx(BOOLEAN state, ULONG dev_type)
{
    STATUS status;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIDHCPControlEnableEx", "Called by task=%03lu", CORE_GET_TASK_ID));
    status = DHCPControlEnableEx(state,(NW_DEV_TYPE) dev_type);
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDHCPControlEnableEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

#else

    status = ILLEGAL_FEATURE;
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIDHCPControlEnableEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

#endif
    return (status);
}


/******************************************************************************
 *
 *  Function Name : APISetNetworkParametersEx
 *  Description   : This API allows the user to set the network parameters to be
 *                  applied when APIDHCPControlEnable is called.
 *  Input Params  : net_params - ip, gateway, subnet settings.
                    interface_type - The interface to apply the settings to.
                    nw_dev_type - the NW device type Ethernet/WIFI/USB
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetNetworkParametersEx(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type, ULONG nw_dev_type)
{
    STATUS status;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetNetworkParametersEx", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = SetNetworkParametersEx(net_params, interface_type,(NW_DEV_TYPE) nw_dev_type);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetNetworkParametersEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

#else

    status = ILLEGAL_FEATURE;
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetNetworkParametersEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

#endif
    return (status);
}
#endif /* ENABLE_IP_MPF_SUPPORT */

/*****************************************************************
*
*  Function Name    : InvalidateCurrentDisplyMode
*  Description      : Invalidate curent display mode settings
*  Parameters       : None
*  Changes          : None
*  Returns          : OK
*                     ERROR
*                     ILLEGAL_PARAMETER
*
*******************************************************************/
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS InvalidateCurrentDisplyMode(DEVICE_NO decoder)
{
    STATUS status = OK;
    /* This function is introduced for WSS. When we have to enable WSS, we should not configure
     * display mode also. It is up to TV to handle aspect ratio change */
    status = HDIEnableLetterboxModeXt(decoder, FALSE);
    status |= HDIEnablePillarBoxModeXt(decoder, FALSE);
    /* Next time APISetDisplayMode is called,  */
    f_current_display_mode = (DISPLAY_MODE)INVALID_DISPLAY_MODE;
    return (status);
}

/*ULive01292475 [Onsite 3.0 ] STB Doesnt acquire  Service group Discovery on Autoscan .*/
/****************************************************************************
 *
 *  Function Name   : StopServiceGroupDiscoveryConnection
 *  Description     : Stops the Service Group Discovery XConnection if it is active
 *
 *  Arguments In    : None
 *
 *  Modifies        : Nothing.
 *
 *  Returns         : OK or NOT_OK
 *
 *
 ******************************************************************************/

STATUS  StopServiceGroupDiscoveryConnection(void)
{
    STATUS status = OK;

    if(IsSGDConnectionActive())
    {
        status = FreeSGDConnection();
    }

    return status;
}
/****************************************************************************
 *
 *  Function Name   : APIStopCoreInternalXconn
 *  Description     : Stops the CORE internal xconnections
 *
 *  Arguments In    : None
 *
 *  Modifies        : Nothing.
 *
 *  Returns         : OK - Successful call.
 *                      It returns OK,  If none of the CORE internal connections are active
 *                                  If all the internal connections that are active are closed
 *
 *                 NOT_OK - failure
 *                      It returns NOT_OK if any of the xconnections failed to stop
 *
 *
 ******************************************************************************/
STATUS APIStopCoreInternalXconn (void)
{
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIStopCoreInternalXconn", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = StopServiceGroupDiscoveryConnection();

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIStopCoreInternalXconn", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}
/****************************************************************************
 *
 *  Function Name : APISetNetworkSearchTable
 *  Description   : Starts the step scan search
 *
 *  Arguments In  : table_entries - number of delivery descriptors in table
 *                  search_table  - delivery descriptor table
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                    SEARCH_IN_PROGRESS if a step scan is currently being performed.
 *                  NO_NETWORK_ID if a network id has not been set
 *                  ILLEGAL_PARAMETER
 *                  ERROR
 *
 ******************************************************************************/

STATUS  APISetNetworkSearchTable(const USHORT table_entries, const DELIVERY_DESC *search_table)
{
    SVM_PL_STEP_SCAN_START_SEARCH payload;
    SVM_PL_SYNC_RETURN returned_payload;
#ifdef THIRD_PARTY_SERVICES
    DBM_PL_SYNC_RETURN dbm_ret_pl; /* CQ 872249 Corrected the Return payload based on return event */
#endif
    ULONG ret_ev;
    STATUS post_status;
    STATUS return_to_app_status = ILLEGAL_PARAMETER;
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    PRODUCER_DEV_TYPE core_del_desc_tag = PDT_UNSPECIFIED;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetNetworkSearchTable", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ( table_entries != 0 && search_table != NULL )
    {
        /* parameters OK so assume ERROR for now */
        return_to_app_status = ERROR;

/*CQ 01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
        core_del_desc_tag = ConvertApiDelTagToCoreProdDevType(search_table->tag);

        if (OK != XCCheckTunerExists(core_del_desc_tag))
        {
            /*tuner does not exist, it may be detached in case of external USB tuner*/
           return_to_app_status = TUNER_NOT_AVAILABLE;
        }
        else
#endif
        {
#ifdef THIRD_PARTY_SERVICES
            /* check network id has been set by querying DB manager */
            post_status = OSQEasyPostSync(NULL, 0, DBM_EV_QUEUE, SVM_TASK, DBM_TASK,
                             DBM_EV_IS_NETWORK_ID_SET, &ret_ev, &dbm_ret_pl, sizeof(dbm_ret_pl));/* CQ 872249 Corrected the Return payload based on return event */
            if (post_status == OK)
            {
                if (dbm_ret_pl.status == OK)/* CQ 872249 Corrected the Return payload based on return event */
                {
                    /* network id has been set so continue */
                    /* Setup payload */
#endif
                    if(TRUE == IsSsuSignalingBATEnabled())
                    {
                        post_status = OSQEasyPost(NULL, 0, DLD_EV_QUEUE, APP_TASK, DLD_TASK, DLD_EV_STOP_DLD_TUNING_TABLE_UPDATE);
                        if(post_status != OK)
                        {
                            BAT_SSU_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetNetworkSearchTable", "Failed to post DLD_EV_STOP_DLD_TUNING_TABLE_UPDATE"));
                        }
                    }
                    payload.xconnection = (XCONNECTION)NULL_CONSUMER_XCONNECTION;
                    payload.num_entries = table_entries;
                    payload.search_table = search_table;

                    /* Post message */
#ifdef ENABLE_SATCR_SUPPORT
                    /* This event posts to SVM task, which in turn, posts to SATCR task, with indefinite time out; while channel change request
                       is made. In case of collision with third or fourth User Band(UB), the delay introduced, which is a function of UB is quite large.
                       SATCR task is blocked because of the delay. The return status for OSQ sync post returns NOT OK; which in turn sends error to
                       application; thus, indicating the TS lock did not happen.
                       Though the TS locking happens after SATCR task is unblocked, no services are seen on screen. */
                    post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_STEP_SCAN_START_SEARCH), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                                     SVM_EV_STEP_SCAN_START_SEARCH, &ret_ev, &returned_payload, sizeof(returned_payload), OS_NO_TIMEOUT);
#else
                    post_status = OSQEasyPostSync(&payload, sizeof(SVM_PL_STEP_SCAN_START_SEARCH), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                                     SVM_EV_STEP_SCAN_START_SEARCH, &ret_ev, &returned_payload, sizeof(returned_payload));
#endif
                    if (post_status == OK)
                    {
                           return_to_app_status = returned_payload.status;
                    }
                    else
                    {
                        return_to_app_status = ERROR;
                    }
#ifdef THIRD_PARTY_SERVICES
                }
                else
                {
                    /* network id has not been set */
                    return_to_app_status = NO_NETWORK_ID;
                }

            } /* end if post status is ok */
#endif
        }
    } /* end if params are ok */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetNetworkSearchTable", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, return_to_app_status));

    return(return_to_app_status);
}


/****************************************************************************
 *
 *  Function Name : APIAbortNetworkSearch
 *  Description   : Aborts the step scan search in progress
 *
 *  Arguments In  : None.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                    NETWORK_SEARCH_NOT_IN_PROGRESS
 *                  ERROR
 *
 ******************************************************************************/

STATUS  APIAbortNetworkSearch(void)
{
    STATUS return_to_app_status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIAbortNetworkSearch", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* Post message */
    return_to_app_status = OSQEasyPost(NULL, 0, SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                         SVM_EV_ABORT_STEP_SCAN_SEARCH);

    if(return_to_app_status != OK)
    {
        return_to_app_status = ERROR;
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIAbortNetworkSearch", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, return_to_app_status));

    return(return_to_app_status);

}


/****************************************************************************
 *
 *  Function Name : APISetDiSEqCSwitchMode
 *  Description   : To set the DiSEqC switch mode ( NONE, DISEQC, SATCR )
 *
 *  Arguments In  : DiSEqC switch mode
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : TRUE if succesful
 *                  FALSE if failed
 *                  ILLEGAL_PARAMETER if value is wrong
 ******************************************************************************/
STATUS APISetDiSEqCSwitchMode(DISEQC_SWITCH_MODE diseqc_mode)
{
    STATUS status;
#ifdef CDI
/*CQ 865931: Issue with Diseq command when changed from 2LNB to 1LNB on GTSATCR switch's Legacy port*/
/*For sending a NULL diseq command when single LNB setup is selected by user.
    SHIM interprets this NULL command by erasing the stored diseqc command for the selected device number
    In case when the signal is unlocked, Diseqc commands are not sent by SHIM*/
    DEVICE_NO device_no;
    DEVICE_NO max_device_no = XCGetNumberOfConnectedSatFrontends();
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDiSEqCSwitchMode", "Called by task=%03lu", CORE_GET_TASK_ID));

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetDiSEqCSwitchMode", "DISEQC - Set DISEQC switch mode %d", diseqc_mode ));

    if(diseqc_mode > SWITCH_MODE_EN50607)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = (STATUS)SetDiSEqCSwitchMode(diseqc_mode);
    }

#ifdef CDI
    /* CQ 668847 Fix : In Evolution, we support single RF inlet. This is to avoid using power splitter outside the box
       in case of SATCR which could give two RFs to connect PVR STB. In case of Single RF inlet mode, only one RF is connected
       to the Tuner but shim will short the tuner input internally. Core always calls HDISHIM_SetSatSingleRFInletMode with TRUE for SATCR.
       Based on the Shim configuration set by the project, shim will take care whether to short the tuner input internally or not */

    if((diseqc_mode == SWITCH_MODE_SATCR) || (diseqc_mode == SWITCH_MODE_EN50607))
    {
        (void)HDISHIM_SetSatSingleRFInletMode(TRUE);
    }
    else
    {
        (void)HDISHIM_SetSatSingleRFInletMode(FALSE);
    }

    if(diseqc_mode == SWITCH_MODE_NONE)
    {
        for(device_no = 0;device_no < max_device_no; device_no++)
        {
/*Sending NULL DiseqC command in case when single LNB is selected, this indicates SHIM not to send
    the previously stored Diseqc command in case there is no signal*/
            HDISendDiseqcCommandXt(device_no,0,NULL,NULL);
        }
    }

#endif /* CDI */


    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDiSEqCSwitchMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}


/****************************************************************************
 *
 *  Function Name : APISetSatCRUserBandInfo
 *  Description   : To set user band and user band frequency for a tuner
 *
 *  Arguments In  : Tuner Device ID, User Band amd User Band Frequency.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  ILLEGAL_FEATURE
 *                  ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetSatCRUserBandInfo(DEVICE_NO tuner_device_id, USHORT user_band, ULONG user_band_freq)
{
    STATUS      status = ILLEGAL_PARAMETER;
    SATCR_USERBAND_INFO satcr_ub_info;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSatCRUserBandInfo", "Called by task=%03lu", CORE_GET_TASK_ID));

    satcr_ub_info.tuner_device_id = tuner_device_id;
    satcr_ub_info.user_band = user_band;
    satcr_ub_info.user_band_freq = user_band_freq;
    satcr_ub_info.satcr_no = 0;

    status = APISetSatCRUserBandInfoEx(&satcr_ub_info, 0);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetSatCRUserBandInfo", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/****************************************************************************
 *
 *  Function Name : APISetSatCRUserBandInfoEx
 *  Description   : To set user band and user band frequency for a tuner
 *
 *  Arguments In  : Tuner Device ID, User Band amd User Band Frequency.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  ILLEGAL_FEATURE
 *                  ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetSatCRUserBandInfoEx(SATCR_USERBAND_INFO *satcr_ub_info, USHORT network_id)
{
    STATUS status = ILLEGAL_PARAMETER;
#ifdef ENABLE_SATCR_SUPPORT
    DEVICE_NO   tuner_id;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSatCRUserBandInfoEx", "Called by task=%03lu", CORE_GET_TASK_ID));

#ifdef ENABLE_SATCR_SUPPORT
    if (NULL == satcr_ub_info)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        if(OK == ConvertApiTunerNoToCoreTunerNo(PDT_SATFRONTEND, satcr_ub_info->tuner_device_id, &tuner_id))
        {
    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetSatCRUserBandInfoEx", "SATCR - Set Satcr User Band Info Tuner ID %d User Band %d User Band Freq %ld Port %d",
                    tuner_id,
                satcr_ub_info->user_band,
                satcr_ub_info->user_band_freq,
                satcr_ub_info->satcr_no));
/*CQ 01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
            if (XCCheckTunerIDConnected(tuner_id, PDT_SATFRONTEND) == NOT_OK)
    {
        status = TUNER_NOT_AVAILABLE;
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetSatCRUserBandInfo", "SATCR - TUNER_NOT_AVAILABLE" ));
    }
    else
#endif
    {
        status = SetSatCRUserBandInfo(satcr_ub_info, network_id);
    }
    }
    }
#else
    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetSatCRUserBandInfoEx", "SATCR - ILLEGAL_FEATURE" ));

    status = ILLEGAL_FEATURE;
#endif /* ENABLE_SATCR_SUPPORT */
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetSatCRUserBandInfoEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return status;
}

/****************************************************************************
 *
 *  Function Name : APISetSatCRUserBandConfigType
 *  Description   : To set user band config type choosen by user for a particular box.
 *
 *  Arguments In  : User band config set (Box1, Box2, Box3 & etc).
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  ILLEGAL_FEATURE
 *                  ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetSatCRUserBandConfigType(ULONG ub_set_used)
{
    STATUS status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSatCRUserBandConfigType", "Called by task=%03lu", CORE_GET_TASK_ID));

#ifdef ENABLE_SATCR_SUPPORT
    if (0 != ub_set_used)
    {
        status = SetSatCRUserBandConfigType(ub_set_used);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#else
    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISetSatCRUserBandConfigType", "SATCR - ILLEGAL_FEATURE" ));

    status = ILLEGAL_FEATURE;
#endif /* ENABLE_SATCR_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetSatCRUserBandConfigType", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return status;
}

/****************************************************************************
 *
 *  Function Name : APISetLNB22KHz
 *  Description   : To Enable/Disable 22KHz tone generation based on user preference
 *
 *  Arguments In  : b22KHzflag.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  NOT_OK failure.
 *
 ******************************************************************************/
STATUS APISet22KHzTone (const BOOLEAN b22KHzflag)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISet22KHzTone", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = SetLnb22KHzToneAppPreference((BOOLEAN)b22KHzflag);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISet22KHzTone", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/****************************************************************************
 *
 *  Function Name : APISetLNBPower
 *  Description   : To set the LNB power
 *
 *  Arguments In  : lnb_no: Chosen LNB to control power
 *                : lnb_power: TRUE/FALSE
 *                : polarisation_mode: Modes at which LNB operating.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  ERROR: On Post failure
 *                  NOT_OK: Can be from returned_payload
 *                  SEARCH_IN_PROGRESS
 *
 ******************************************************************************/
STATUS APISetLNBPower(UBYTE lnb_no, BOOLEAN lnb_power, POLARISATION_MODES polarisation_mode)
{
    STATUS status = ERROR;
    SVM_PL_LNB_POWER_CONFIG lnb_power_ctrl;
    ULONG ret_ev;
    SVM_PL_SYNC_RETURN returned_payload;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetLNBPower", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* reject call if performing a step scan */
    if (StepScan_IsSearching() == TRUE)
    {
        status = SEARCH_IN_PROGRESS;
    }
    else
    {
        /* Send SVM_EV_NEW_LNB_CONFIG_EX event */
        lnb_power_ctrl.lnb_no = lnb_no;
        lnb_power_ctrl.lnb_power = lnb_power;
        lnb_power_ctrl.polarisation_mode = polarisation_mode;

        status = OSQEasyPostSync(&lnb_power_ctrl, sizeof(SVM_PL_LNB_POWER_CONFIG),
                                SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                                SVM_EV_LNB_POWER_CTRL, &ret_ev,
                                &returned_payload, sizeof(returned_payload));
        if (status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = ERROR;
        }
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetLNBPower", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}


/****************************************************************************
 *
 *  Function Name : APISetConfigLNBEx
 *  Description   : To set the LNB configuration
 *
 *  Arguments In  : LNB Number, LNB configuration
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  ERROR
 *                  INVALID_PARAMETER
 *                  SEARCH_IN_PROGRESS
 *
 ******************************************************************************/
STATUS APISetConfigLNBEx(UBYTE lnb_number, LNB_CONFIG_EX lnb_config_ex)
{
    SVM_PL_NEW_LNB_CONFIG_EX new_lnb_config_ex;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetConfigLNBEx", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* reject call if performing a step scan */
    if (StepScan_IsSearching() == TRUE)
    {
        status = SEARCH_IN_PROGRESS;
    }
    else
    {
        /* Send SVM_EV_NEW_LNB_CONFIG_EX event */
        new_lnb_config_ex.lnb_number    = lnb_number;
        new_lnb_config_ex.lnb_config_ex = lnb_config_ex;

        /* This event handling posting 'n'(no: of tuners) sync calls and due to system load, it took more than a second
         * especially with SATCR tuning, thereby this fuction returns failure - which resulted in no signal  */
        status = OSQEasyPostSyncTimeout(&new_lnb_config_ex, sizeof(SVM_PL_NEW_LNB_CONFIG_EX),
                                SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
                                SVM_EV_NEW_LNB_CONFIG_EX, &ret_ev,
                                &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);

        if ( status == OK )
        {
            status = returned_payload.status;
        }
        else
        {
            status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetConfigLNBEx", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/****************************************************************************
 *
 *  Function Name : APIGetLastPcrAndPts
 *  Description   : To get the video/audio PTS and PCR
 *
 *  Arguments In  : Xconnection, component type
 *
 *  Arguments Out  :video/audio pts,pcr
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *              NOT_OK
 *                          INVALID_PARAMETER
 *
 *
 ******************************************************************************/
STATUS APIGetLastPcrAndPts(XCONNECTION xconnection, COMPONENT_TYPE component, APP_PTS *pts, APP_PCR *pcr)
{

    PTS last_pts = { {0} };
    PCR last_pcr;
    HDI_STATUS status = NOT_OK;
    CORE_CONNECTION *pcc;
    XCONNTYPE xconn_type;
    XCONNID xconn_id = E_XCONNID_UNDEF;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetLastPcrAndPts", "Called by task=%03lu", CORE_GET_TASK_ID));

    if(XCGetXconnType(xconnection, &xconn_type) == OK)
    {
        /* ULive01170731-OTT VOD development in CORE */
        (void)XCGetXconnId(xconnection, &xconn_id);

        if(pcr == NULL && pts == NULL)
        {
            status = INVALID_PARAMETER;
        }
        else if((xconn_type == XCONNTYPE_LIVE_VIEWING)||
                (xconn_type == XCONNTYPE_PLAYBACK)||
                (xconn_type == XCONNTYPE_VOD_PLAYBACK)||
                (xconn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)||
                (xconn_id == GetXconnIdForAbrVod()))
        {       /* ULive01170731-OTT VOD development in CORE */

            /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
            if((XCGetCoreConnection(xconnection, &pcc) == OK)&& (pcc->pcons != NULL))
            {

                if (pts != NULL)
                {
                    if (component == CT_VIDEO)
                    {
                        status = HDIGetVideoPTSXt(pcc->pcons->cons_device.dev_no, &last_pts);
                    }
                    else if (component == CT_AUDIO)
                    {
                        status = HDIGetAudioPTSXt(pcc->pcons->cons_device.dev_no, &last_pts);
                    }
                    else
                    {
                        status = FEATURE_NOT_SUPPORTED;
                    }
                    if (status == OK)
                    {
                        (void)memcpy(pts->value, last_pts.pts_value, MAX_NO_OF_PTS_BYTES);
                    }
                }
                else
                {
                    status = OK;
                }
                if (pcr != NULL && status == OK)
                {
                    status = HDIGetPcrXt(pcc->pcons->cons_device.dev_no, &last_pcr);
                    if (status == OK)
                    {
                        (void)memcpy(pcr->value, last_pcr.pcr_value, MAX_NO_OF_PCR_BYTES);
                    }
                }
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetLastPcrAndPts", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetTemperatureWarning
 *  Description   : Gets the current temperature warning state
 *
 *  Parameters    : OUT BOOLEAN *warning_on (TRUE/FALSE)
 *
 *  Changes       : none
 *  Returns       : OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetTemperatureWarning(BOOLEAN *warning_on)
{
#ifndef TEMPERATURE_CONTROL

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetTemperatureWarning", "Called by task=%03lu", CORE_GET_TASK_ID));

    return (ILLEGAL_FEATURE);
#else
    STATUS api_status = ILLEGAL_PARAMETER;
    SVM_PL_GET_TEMPERATURE_WARNING_STATE payload = {0};
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    TEMP_WARNING_STATES temp_warn_state = TEMP_WARNING_OFF;

    if (warning_on != NULL)
    {
        /* CQ780403: Output parmeter warning_on was not getting updated properly
         * since OSQEasyPostSync will cache the payload and that buffer only will
         * get modified in the event handling function .So we changed the payload
         * member as a pointer */
        payload.current_warning_state = &temp_warn_state;
        payload.device_no = 0; /*Default value is zero(only one device supported so far)*/
        payload.device_type = DEVICE_HARD_DISK_DRIVE;

        API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTemperatureWarning", "Called by task=%03lu", CORE_GET_TASK_ID));

        if(OSQEasyPostSyncTimeout( &payload,
                                    sizeof(SVM_PL_GET_TEMPERATURE_WARNING_STATE),
                                    SVM_EV_QUEUE,
                                    APP_TASK,
                                    SVM_TASK,
                                    SVM_EV_GET_TEMPERATURE_WARNING,
                                    &ret_ev,
                                    &returned_payload,
                                    sizeof(SVM_PL_SYNC_RETURN),
                                    OS_NO_TIMEOUT) == OK)
        {
            api_status = returned_payload.status;
            if(temp_warn_state != TEMP_WARNING_OFF)
            {
                *warning_on = TRUE;
            }
            else
            {
                *warning_on = FALSE;
            }
        }

        if (api_status != OK)
        {
            api_status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTemperatureWarning", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, api_status));

    return (api_status);
#endif /* TEMPERATURE_CONTROL */
}
/*******************************************************************************
 *
 *  Function Name : APIGetDeviceTemperatureState
 *  Description   : Gets the current temperature warning state
 *
 *  Parameters    : OUT TEMP_WARNING_STATES *current_warning_state
 *                  IN  API_DEVICE_TYPE     device_type
 *                  IN  DEVICE_NO           device_no
 *
 *  Changes       : current_warning_state
 *  Returns       : OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetDeviceTemperatureState(API_DEVICE_TYPE device_type,DEVICE_NO device_no,TEMP_WARNING_STATES *current_warning_state)
{
#ifndef TEMPERATURE_CONTROL
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetDeviceTemperatureState", "Called by task=%03lu", CORE_GET_TASK_ID));
    return (ILLEGAL_FEATURE);
#else
    STATUS api_status = ILLEGAL_PARAMETER;
    SVM_PL_GET_TEMPERATURE_WARNING_STATE payload = {0};
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeviceTemperatureState", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (current_warning_state != NULL)
    {
        /* CQ780403: Output parmeter current_warning_state was not getting updated properly
         * since OSQEasyPostSync/OSQEasyPostSyncTimeout will cache the payload and
         * that buffer only will get modified in the event handling function .
         * So we changed the payload member as a pointer */
        payload.current_warning_state = current_warning_state;
        payload.device_type = device_type;
        payload.device_no = device_no;

        /* CQ780403: OSQEasyPostSync is changed to OSQEasyPostSyncTimeout with  OS_NO_TIMEOUT
         * as it should not get timed out at all since we expected to get the value
         * updated in the passed address*/
        if(OSQEasyPostSyncTimeout( &payload,
                                    sizeof(SVM_PL_GET_TEMPERATURE_WARNING_STATE),
                                    SVM_EV_QUEUE,
                                    APP_TASK,
                                    SVM_TASK,
                                    SVM_EV_GET_TEMPERATURE_WARNING,
                                    &ret_ev,
                                    &returned_payload,
                                    sizeof(SVM_PL_SYNC_RETURN),
                                    OS_NO_TIMEOUT) == OK)
        {
            api_status = returned_payload.status;
        }

        if (api_status != OK)
        {
            api_status = ERROR;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeviceTemperatureState", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, api_status));

    return (api_status);
#endif /* TEMPERATURE_CONTROL */
}

/*******************************************************************************
 *
 *  Function Name : APIGetDeviceTemperature
 *  Description      : Gets the specified device's temperature.
 *
 *  Parameters     : IN - API_DEVICE_TYPE device
 *              IN - API_DEVICE_NUMBER device_number
 *              OUT - API_DEVICE_TEMPERATURE *temperature
 *  Returns          : OK or ILLEGAL_PARAMETER
 *
 *****************************************************************************/
STATUS APIGetDeviceTemperature(API_DEVICE_TYPE device, API_DEVICE_NUMBER device_number, API_DEVICE_TEMPERATURE *temperature )
{
#ifndef TEMPERATURE_CONTROL

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetDeviceTemperature", "Called by task=%03lu", CORE_GET_TASK_ID));

    return (ILLEGAL_FEATURE);
#else
    STATUS status = ILLEGAL_PARAMETER;
    DIAGNOSTIC_INFO diag_info;
    HDI_TEMPERATURE_EXCEEDED temp;
    HDI_DEVICE_TYPE hdi_device_type = HDI_RF_FRONT; /* Initialise to an invalid value */


    diag_info.diagnostic_type.temperature_information_p = &temp;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeviceTemperature", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (temperature != NULL)
    {
        status = OK;

        /*map to HDI device types!*/
        switch (device)
        {
            case DEVICE_HARD_DISK_DRIVE:
            {
                hdi_device_type = HDI_HDD;
                break;
            }

            case DEVICE_BOARD:
            {
                hdi_device_type = HDI_CPU;
                break;
            }

            case DEVICE_TUNER:
            case DEVICE_LNB_OUTPUT:
            {
                hdi_device_type = HDI_RF_FRONT;
                break;
            }

            default:
            {
                status = ILLEGAL_PARAMETER;
                break;
            }
        }

        if (status == OK)
        {

            if (HDIDiagnosticsControl( HDI_GET_TEMPERATURE,
                                       hdi_device_type,
                                       (DEVICE_NO) device_number,
                                       &diag_info) == OK)
            {
                *temperature = temp.temperature;
            }
            else
            {
                status = ILLEGAL_PARAMETER;
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeviceTemperature", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
#endif /* TEMPERATURE_CONTROL */
}

/*******************************************************************************
 *
 *  Function Name : APIResetSTB
 *  Description      : Does the hardware reset of the STB.
 *
 *  Parameters     : None
 *
 *  Returns          : None
 *
 *****************************************************************************/
void APIResetSTB()
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIResetSTB", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = HDIResetSTB();

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIResetSTB", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    status = status; /* For the sake of PCLint */
}

/*******************************************************************************
 *
 *  Function Name : APIGetDecodingComponentsInfo
 *  Description      : to get the details about the components that are being decoded in the
 *                          currently tuned service
 *
 *  Parameters     : XCONNECTION xconnection (IN): The xconnection number associated with
 *                              the current service that is being viewed live.
 *
 *                   DECODING_COMP_INFO *pdec_info (OUT): A valid pointer is given as input
 *                              & the function updates the components Info in this structure
 *
 *  Returns        : OK - On success
 *                   ILLEGAL_PARAMETER - If the function arguements are not as expected.
 *                   NOT_OK - If the function faces some error
 *
 *****************************************************************************/
STATUS APIGetDecodingComponentsInfo (XCONNECTION xconnection,
                                                                  DECODING_COMP_INFO *pdec_info)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc;
    MODULE **cons_modules;
    USHORT pid = INVALID_PID;
    ULONG count = 0;
    COMPONENT_TYPE ctype;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDecodingComponentsInfo", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((xconnection == XCONNECTION_INVALID) || (NULL == pdec_info))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {

       /* Fill all the component info in array to default values */
        for (count = 0; count < MAX_DECODING_COMPONENTS; count++)
        {
            pdec_info->comp_info[count].comp_pid = INVALID_PID;
            pdec_info->comp_info[count].stream_type = ST_UNKNOWN_STREAM;
        }
        count = 0;  /* Resetting to use it again while updating the comp info in array */
        status = XCGetCoreConnection(xconnection, &pcc);

        if((status == OK) && (pcc != NULL))
        {
            /* XConnection number given is valid & proceeding further to get the components
              * info only if the connection type is either live viewing or playback */

            dec_cons = XCGetDecoderConsumer(pcc);
            if(NULL != dec_cons)
            {
                cons_modules = dec_cons->modules;
                for (ctype=CT_VIDEO; ctype <    CT_PRIVATE_TRIGGER; ctype++)
                {
                    /* CT_DATA component type is not processed as it is not required for the app. */
                    if (ctype != CT_DATA)
                    {
                        cons_modules[ctype]->method->update->pids.Get(
                                        cons_modules[ctype],
                                        XCGetServiceId(pcc),
                                        &pid);

                        if (INVALID_PID!= pid)
                        {
                            pdec_info->comp_info[count].comp_pid = pid;
                            pdec_info->comp_info[count].stream_type =
                            ConvertStreamType(cons_modules[ctype]->stream_type, ctype);
                            pdec_info->comp_info[count].comp_type = ctype;
                            count++;
                        }
                    }
                }  /* End of for Loop */

                (void)ExtractPcrPid(XCGetServiceId(pcc), &(pdec_info->pcr_pid), xconnection);
            }
            else
            {
                status = NOT_OK;
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDecodingComponentsInfo", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConvertStreamType
 *  Description      : An internal function to convert the stream type given as input in DVB format
 *                          to a data type which is exposed to the application
 *
 *  Parameters     : UBYTE dvb_stream_type (IN): DVB Stream type
 *                         COMPONENT_TYPE comp_type (IN): The component type
 *
 *  Returns          : Returns the STREAM_ENCODING_TYPE which is a customized data type that
 *                         will tell the application about the stream type of the component.
 *
 *****************************************************************************/
static STREAM_ENCODING_TYPE ConvertStreamType(UBYTE dvb_stream_type,
                                                                                           COMPONENT_TYPE comp_type)
{
    STREAM_ENCODING_TYPE stream_type = ST_UNKNOWN_STREAM;

    switch(dvb_stream_type)
    {
        case MPEG_1_VIDEO:
            stream_type = ST_MPEG_1_VIDEO;
            break;

        case MPEG_2_VIDEO:
            stream_type = ST_MPEG_2_VIDEO;
            break;

        case MPEG_4_VIDEO:
            stream_type = ST_MPEG_4_VIDEO;
            break;

        case MPEG_4_PART2_VIDEO:
            stream_type = ST_MPEG_4_PART2_VIDEO;
            break;

        case HEVC_VIDEO:
            stream_type = ST_HEVC_VIDEO;
            break;

        case MPEG_1_AUDIO:
            stream_type = ST_MPEG_1_AUDIO;
            break;

        case MPEG_2_AUDIO:
            stream_type = ST_MPEG_2_AUDIO;
            break;

        case MPEG_2_AAC_AUDIO:
            stream_type = ST_MPEG_2_AAC_AUDIO;
            break;

        case MPEG_4_AUDIO:
            stream_type = ST_MPEG_4_AUDIO;
            break;

        case MPEG_4_AAC_AUDIO:
            stream_type = ST_MPEG_4_AAC_AUDIO;
            break;

        case DSMCC_DATA:
            stream_type = ST_DSMCC_DATA;
            break;

        case STREAM_PRIVATE_DATA:
            if (comp_type == CT_AUDIO)
            {
                stream_type = ST_AC3_AUDIO;
            }
            else if (comp_type == CT_SUBTITLES)
            {
                stream_type = ST_SUBTITLES_STREAM;
            }
            else if (comp_type == CT_TELETEXT)
            {
                stream_type = ST_TELETEXT_STREAM;
            }
            break;

        case STREAM_ATSC_AC3:
            stream_type = ST_AC3_AUDIO;
            break;

        default:
            stream_type = ST_UNKNOWN_STREAM;
            break;
    }
    return stream_type;
}

/*******************************************************************************
 *
 *  Function Name : APIGetCopyProtectionInfo
 *  Description   : Gets the copy protection information applied for the currently
 *                  decoding event[live, VOD playback or Disk playback].
 *
 *  Parameters:   : IN  : XCONNECTION xconnection
 *                  OUT : ULONG *copy_protection_info
 *
 *  Changes       :
 *  Returns       : OK                           On Success
 *                  INVALID_PARAMETER            When copy_protection_info is equal to NULL,
 *                                               if xconnection invalid
 *                                               if xconnection is not a decoder using xconnection
 *
 ******************************************************************************/
 STATUS APIGetCopyProtectionInfo(XCONNECTION xconnection, ULONG *copy_protection_info)
 {
    STATUS status = INVALID_PARAMETER;
    CORE_CONNECTION *pcc;
    BOOLEAN b_anti_taping;
    CONSUMER_DEV_TYPE cons_dev_type;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetCopyProtectionInfo", "Called by task=%03lu", CORE_GET_TASK_ID));

    if(copy_protection_info != NULL)
    {
        if (XCGetCoreConnection(xconnection, &pcc) == OK)
        {
            ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
            {
#ifdef HDTV
                /*Return copy protection and anti-taping info for both main & pip*/
                *copy_protection_info = (ULONG)GetHDCPEnableData();
#endif
                b_anti_taping = GetMVAntiTapingData();
                *copy_protection_info = *copy_protection_info | (((ULONG)b_anti_taping) << SHIFT_8_BITS);
                status = OK;
            }
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetCopyProtectionInfo", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
 }

/*******************************************************************************
 *
 *  Function Name : APIRequestSignalQualityEventsXt
 *  Description   : Application interface to enable/disable receipt of Extended Signal
 *                  Quality events by posting SVM_EV_ACTIVATE_SIGNAL_LEVEL_XT event to SVM task
 *
 *  Parameters    : BOOLEAN state [IN]:Specifies whether a signal quality event has to be
 *                                                       generated or not
 *  Changes       : None.
 *  Returns       : OK, ERROR
 *
 ******************************************************************************/

STATUS APIRequestSignalQualityEventsXt(BOOLEAN state, XCONNECTION xconnection)
{
    STATUS status;
    SVM_PL_ACTIVATE_SIGNAL_LEVEL_XT payload ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRequestSignalQualityEventsXt", "Called by task=%03lu", CORE_GET_TASK_ID));

/*CQ 01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
    /*Check if the tuner used in the xconn is connected. (It may be disconnected if it is an
      external (USB) tuner )*/
    if (XCCheckTunerConnectivityForXconn(xconnection) != OK)
    {
        status = ERROR;
    }
    else
#endif
    {
        /* forward request to service monitor */
        payload.xconnection  = xconnection;
        payload.is_enabled = state ;

        status = OSQEasyPost(&payload , sizeof(SVM_PL_ACTIVATE_SIGNAL_LEVEL_XT),
                             SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                             SVM_EV_ACTIVATE_SIGNAL_LEVEL_XT) ;

        if (status != OK )
        {
            status = ERROR;
        }

        API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRequestSignalQualityEventsXt", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    }

    return(status);
}

#ifdef HOME_TS_MON_ENHANCEMENT
/*******************************************************************************
 *
 *  Function Name : HomeTSStatusGetLock
 *  Description   : Controls the semaphore that protects access to the
 *                  home_ts_monitoring_running variable.
 *
 *  Parameters    : none
 *  Changes       : hts_sync.
 *  Returns       : OK: always.
 *
 ******************************************************************************/
STATUS HomeTSStatusGetLock(void)
{
    UBYTE task_id;
    UBYTE err;

    /* create and initialise the semaphore only once */
    if (hts_sync.initialised == FALSE)
    {
        hts_sync.semaphore = OSSemCreate(1);
        hts_sync.initialised = TRUE;
    }

    task_id = OSGetTaskID();

    if(hts_sync.locked)
    {
        if(task_id == hts_sync.task_id)
        {
            hts_sync.locked++;
            return(OK);    /* semaphore already locked by this task */
        }
    }

    /* semaphore locked by other task, we have to wait */
    OSSemPend(hts_sync.semaphore, 0, &err);
    hts_sync.locked++;
    hts_sync.task_id = task_id;

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : HomeTSStatusFreeLock
 *  Description   : releases the semaphore which protects access to the
 *                  home_ts_monitoring_running
 *
 *  Parameters    : none
 *  Changes       : hts_sync
 *  Returns       : OK: always.
 *
 ******************************************************************************/
STATUS HomeTSStatusFreeLock(void)
{
    UBYTE task_id;

    task_id = OSGetTaskID();

    if(hts_sync.locked)
    {
        if(hts_sync.task_id == task_id)
        {
            hts_sync.locked--;
            if(hts_sync.locked == 0)
            {
                hts_sync.task_id = 0; /* used as an invalid task_id */
                OSSemPost (hts_sync.semaphore);
            }
        }
    }

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : SetHomeTSMonitoringStatus
 *  Description   : Sets the status of home_ts_monitoring_running
 *
 *  Parameters    : none
 *  Changes       : xc_sync
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
STATUS SetHomeTSMonitoringStatus(BOOLEAN hts_status)
{
    HomeTSStatusGetLock();
    if(home_ts_monitoring_running != hts_status)
    {
       home_ts_monitoring_running = hts_status;
    }
    HomeTSStatusFreeLock();
    return OK;
}
#endif /* HOME_TS_MON_ENHANCEMENT */


/*******************************************************************************
 *
 *  Function Name : GetHomeTSMonitoringStatus
 *  Description   : Gets the status of home_ts_monitoring_running
 *
 *  Parameters    : none
 *  Changes       : xc_sync
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
BOOLEAN GetHomeTSMonitoringStatus(void)
{
    BOOLEAN ret_status = TRUE;

    /* CQ781524: CLONE of 675342: Scheduled recording xconnection should be
     * preferred over LIVE for SI monitoring. */
#ifdef HOME_TS_MON_ENHANCEMENT
    HomeTSStatusGetLock();
    ret_status = home_ts_monitoring_running;
    HomeTSStatusFreeLock();
#endif /* HOME_TS_MON_ENHANCEMENT */
    return ret_status;
}


/*******************************************************************************
 *  Function Name : APIRegisterSIMonitoringTS
 *  Description   : this function is called by the application to provide core
 *                  with the set of ts_id and network_id on which SI Monitoring
 *                  should be done.
 *  Parameters:   : IN: *service_ref : pointer to the array of structure filled
 *                                     with ts_id and network_id.
 *                      num_of_ts    : size of the array which is equal to the
 *                                     number of transponders that are registered.
 *                      resreved     : reserved for future use.
 *
 *  Changes       : registered_home_ts structure is updated with the input id.
 *  Returns       : OK                           On Success
 *                  PARAMETER_ERROR              NULL pointer is passed as input
 ******************************************************************************/
STATUS APIRegisterSIMonitoringTS (SERVICE_REF *service_ref, UBYTE num_of_ts, ULONG reserved)
{
    STATUS status = NOT_OK;

    reserved = reserved; /* To avoid compilation warning */
    if ( (service_ref != NULL) && (num_of_ts > 0) && (num_of_ts <= MAX_NUM_OF_HOME_TS_REGISTERED))
    {
      /* There should be atleast one tranponder to be registered.
       * Also the number of transponders that can be registered must be less than
       * or equal to the limit Core is able to handle i.e., MAX_NUM_OF_HOME_TS_REGISTERED
       * Else do not enter this loop */
        RegisterSIMonitoringTS(service_ref, num_of_ts);
#ifdef HOME_TS_MON_ENHANCEMENT
        (void)SetHomeTSMonitoringStatus(TRUE);
#endif /* HOME_TS_MON_ENHANCEMENT */
        OSQEasyPost(NULL, 0, SVM_EV_QUEUE, APP_TASK, SVM_TASK, SVM_EV_REGISTER_SI_MONITORING_TS);
        status = OK;
    }
    else
    {
        status = INVALID_PARAMETER;
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : RegisterSIMonitoringTS
 *  Description   : this function is called register the set of ts_id and
 *                  network_id on which SI Monitoring used within Core.
 *  Parameters:   : IN: *service_ref : pointer to the array of structure filled
 *                                     with ts_id and network_id.
 *                      num_of_ts    : size of the array which is equal to the
 *                                     number of transponders that are registered.
 *  Changes       : registered_home_ts structure is updated with the input id.
 *  Returns       :
 ******************************************************************************/
static void RegisterSIMonitoringTS(SERVICE_REF *service_ref, UBYTE num_of_ts)
{
    UBYTE i = 0;
    DELIVERY_DESC delivery = { 0 };
    SERVICE_REF ts_ref;

    num_of_ts_id_registered = 0;
    for (i = 0; i < num_of_ts; i++)
    {
        registered_home_ts[i].transport_stream_id = service_ref[i].transport_stream_id;
        registered_home_ts[i].original_network_id = service_ref[i].original_network_id;
        num_of_ts_id_registered++;
    }

}
#ifdef HOME_TS_MON_ENHANCEMENT
/*******************************************************************************
 *  Function Name : StartSIMonitoringOnHomeTS
 *  Description   : This function starts the SI monitoring on Home TS
 *
 *  Parameters:   : none
 *
 *
 *
 *  Changes       : home_ts_monitoring_running
 *  Returns       :
 ******************************************************************************/
void StartSIMonitoringOnHomeTS(void)
{
    if((num_of_ts_id_registered > 0) && (TRUE != GetHomeTSMonitoringStatus()))
    {
        SetHomeTSMonitoringStatus(TRUE);

        /*CQ 766142 - [India] Message - 381 (OTA download trigger) not seen
             while in VOD asset playback is in progress and 1SR is active in background */

        OSQEasyPost(NULL, 0, SVM_EV_QUEUE, DUMMY_TASK, SVM_TASK, SVM_EV_UPDATE_COMMON_XCONN);
    }
}

/*******************************************************************************
 *  Function Name : StopSIMonitoringOnHomeTS
 *  Description   : This function stops the SI monitoring on Home TS
 *
 *  Parameters:   : none
 *
 *
 *
 *  Changes       : home_ts_monitoring_running
 *  Returns       :
 ******************************************************************************/
void StopSIMonitoringOnHomeTS(void)
{
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
        STATUS status = ERROR;
        USHORT installation_Mode = INVALID_MODE;
#endif

    if(FALSE != GetHomeTSMonitoringStatus())
    {
        SetHomeTSMonitoringStatus(FALSE);

#if defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
        status = APIGetInstallationMode(&installation_Mode);
        if( (OK == status) && (IPMC_OTT_MODE != installation_Mode) )
        {
            OSQEasyPost(NULL, 0, SVM_EV_QUEUE, DUMMY_TASK, SVM_TASK, SVM_EV_CHECK_NULL_CONSUMER);
        }
#elif !defined(COMMON_XCONNECTION_ENHANCEMENT)
        /* No need to destroy NULL consumer in case of COMMON_XCONNECTION_ENHANCEMENT */
        OSQEasyPost(NULL, 0, SVM_EV_QUEUE, DUMMY_TASK, SVM_TASK, SVM_EV_CHECK_NULL_CONSUMER);
#endif
    }
}
#endif /* HOME_TS_MON_ENHANCEMENT */
/*******************************************************************************
 *
 *  Function Name : APIGetSTBProperty
 *  Description   : Gets the properties of STB.
 *
 *  Parameters:   : ULONG property: Property in question.
 *                : ULONG max_length: maximum capacity of *data buffer
 *                : UBYTE *data: Driver fills data here
 *                : ULONG *actual_length: Actual data size.
 *  Changes       : *data, *actual_length
 *  Returns       : OK                           On Success
 *                : NOT_OK                       On Failure
 *                : FEATURE_NOT_SUPPORTED        If API is not supported
 *                : PARAMETER_ERROR              If the property is not supported or
 *                :                              if one of the passed parameter is NULL
 *
 ******************************************************************************/
STATUS APIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length)
{
   STATUS status = PARAMETER_ERROR;
   ULONG hdi_property = 0;

   /* CQ955935 : should map API property to HDI property before using it */

   if ((data != NULL) && (actual_length != NULL))
   {
      status = MapCoreSTBPropertyToHDIProperty(property,&hdi_property);

      if(OK == status)
      {
          status = HDIGetSTBProperty(hdi_property, max_length, data, actual_length);

          if ((status != OK) && (status != FEATURE_NOT_SUPPORTED) && (status != PARAMETER_ERROR))
          {
             /* In case the return value of the HDI function is NOT_OK or HARDWARE_RESTRICTION */
             status = NOT_OK;
          }
      }
   }
   return (status);
}

/*******************************************************************************
 *
 * Function Name : MapCoreSTBPropertyToHDIProperty
 * Description   : This function is used to convert Core STB property to HDI property.
 *
 * Parameters    : INPUT property: contains core STB property
 *                       OUTPUT *hdi_property: contains hdi property
 * Changes        : none
 * Returns         : returns status
 *                       OK on success
 *                       PARAMETER_ERROR on fail to map the property
 * CQ955935
 ******************************************************************************/
static STATUS MapCoreSTBPropertyToHDIProperty(ULONG property, ULONG *hdi_property)
{
    STATUS status = OK;

    switch(property)
    {
        case PROPERTY_MANUFACTURER_NAME:
            *hdi_property = STB_PROPERTY_MANUFACTURER_NAME;
            break;

        case PROPERTY_MANUFACTURER_ID:
            *hdi_property = STB_PROPERTY_MANUFACTURER_ID;
            break;

        case PROPERTY_MODEL_NAME:
            *hdi_property = STB_PROPERTY_MODEL_NAME;
            break;

        case PROPERTY_MODEL_TYPE:
            *hdi_property = STB_PROPERTY_MODEL_TYPE;
            break;

        case PROPERTY_MODEL_VER:
            *hdi_property = STB_PROPERTY_MODEL_VER;
            break;

        case PROPERTY_HW_TYPE:
            *hdi_property = STB_PROPERTY_HW_TYPE;
            break;

        case PROPERTY_STB_ID:
            *hdi_property = STB_PROPERTY_STB_ID;
            break;

        case PROPERTY_FUSION_OS_PROFILE:
            *hdi_property = STB_PROPERTY_FUSION_OS_PROFILE;
            break;

        case PROPERTY_FUSION_OS_PROFILE_VER:
            *hdi_property = STB_PROPERTY_FUSION_OS_PROFILE_VER;
            break;

        case PROPERTY_FUSION_OS_SW_VER:
            *hdi_property = STB_PROPERTY_FUSION_OS_SW_VER;
            break;

        case PROPERTY_COUNTRY:
            *hdi_property = STB_PROPERTY_COUNTRY;
            break;

        case PROPERTY_RTE_SW_VER:
            *hdi_property = STB_PROPERTY_RTE_SW_VER;
            break;

        case PROPERTY_OPERATOR_SN:
            *hdi_property = STB_PROPERTY_OPERATOR_SN;
            break;

        case PROPERTY_CWE_PERSONALIZATION_DATA:
            *hdi_property = STB_PROPERTY_NDS_PERSONALISATION_DATA;
            break;

        case PROPERTY_BSL2_MODEL_TYPE:
            *hdi_property = STB_PROPERTY_BSL2_MODEL_TYPE;
            break;

        case PROPERTY_BSL2_SW_VER:
            *hdi_property = STB_PROPERTY_BSL2_SW_VER;
            break;

        case PROPERTY_BSL2_CONFIG_MODEL_TYPE:
            *hdi_property = STB_PROPERTY_BSL2_CONFIG_MODEL_TYPE;
            break;

        case PROPERTY_BSL2_CONFIG_SW_VER:
            *hdi_property = STB_PROPERTY_BSL2_CONFIG_SW_VER;
            break;

        case PROPERTY_BSL3_MODEL_TYPE:
            *hdi_property = STB_PROPERTY_BSL3_MODEL_TYPE;
            break;

        case PROPERTY_BSL3_SW_VER:
            *hdi_property = STB_PROPERTY_BSL3_SW_VER;
            break;

        case PROPERTY_SECONDARY_RTE_MODEL_TYPE:
            *hdi_property = STB_PROPERTY_SECONDARY_RTE_MODEL_TYPE;
            break;

        case PROPERTY_SECONDARY_RTE_SW_VER:
            *hdi_property = STB_PROPERTY_SECONDARY_RTE_SW_VER;
            break;

        default:
            status = PARAMETER_ERROR;
            break;

    }

    return(status);
}



/*******************************************************************************
 *
 * Function Name : APIGet22KHzToneStatus
 * Description   : This API is used to get whether the 22KHz tone generation is
 *                 enabled (or) disabled for the given xconnection.
 *
 * Parameters    : xconnection: Valid Xconnection number
 *                 *pb22KHzflag: An allocated pointer as input, which will be
 *                              updated as follows:
 *                       TRUE - If 22KHz is enabled
 *                       FALSE - If 22KHz is not enabled.
 * Changes       :
 * Returns       : OK - Success
 *                 INVALID_PARAMETERS - If the pointer "pb22KHzflag" is not
 *                  allocated (or) an invalid xconnection is given as input.
 *
 ******************************************************************************/
STATUS APIGet22KHzToneStatus (XCONNECTION xconnection, BOOLEAN *pb22KHzflag)
{
    STATUS status = INVALID_PARAMETER;
    CORE_CONNECTION *pcc;
    XC_FRONTEND_PRODUCER *pprod;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGet22KHzToneStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (pb22KHzflag != NULL)
    {
        /* Get the Core connection structure corresponding to the given xcon */
        status = XCGetCoreConnection(xconnection, &pcc);
        if (status == OK)
        {
            pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
            /* 22KHz tone is a valid attribute of Satellite Front end devices only.
             * Tuner will not be used while in Playback.
             * Tuner would hav not been configured yet for xconnection states <= XC_PENDING
             */

            if ((PDT_SATFRONTEND == pprod->prod.selected_fe) &&
                ((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) || (pcc->conn_type == XCONNTYPE_LIVE_PAUSE_RECORD) ||
                 (pcc->conn_type == XCONNTYPE_NULL_CONSUMER)  ||(pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD ||
                 (pcc->conn_type == XCONNTYPE_TUNING_MONITORING))) &&
                (pcc->state > XC_PENDING))
            {
                *pb22KHzflag = pprod->current_service.tuner_params.tone_on;
                status = OK;
            }
            else
            {
                status = INVALID_PARAMETER;
            }
        }
        else
        {
            status = INVALID_PARAMETER;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGet22KHzToneStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 * Function Name : ConvertDVBFecInnerToCoreFecInner
 * Description   : This function is used to convert SI FEC inner value to Core FEC inner value.
 *
 * Parameters    : fec_inner: SI FEC inner
 * Changes       : none
 * Returns       : returns core FEC inner value
 *
 ******************************************************************************/
UBYTE ConvertDVBFecInnerToCoreFecInner(UBYTE fec_inner)
{
    UBYTE core_fec_inner;

    switch(fec_inner)
    {
         case DVB_FEC_INNER_1_2:
             core_fec_inner = DVB_FEC_INNER_1_2;
         break;
         case DVB_FEC_INNER_2_3:
             core_fec_inner = DVB_FEC_INNER_2_3;
         break;
         case DVB_FEC_INNER_3_4:
             core_fec_inner = DVB_FEC_INNER_3_4;
         break;
         case DVB_FEC_INNER_5_6:
             core_fec_inner = DVB_FEC_INNER_5_6;
         break;
         case DVB_FEC_INNER_7_8:
             core_fec_inner = DVB_FEC_INNER_7_8;
         break;
         case DVB_FEC_INNER_1_3:
             core_fec_inner = DVB_FEC_INNER_8_9;
         break;
         case DVB_FEC_INNER_1_4:
             core_fec_inner = DVB_FEC_INNER_3_5;
         break;
         case DVB_FEC_INNER_2_4:
             core_fec_inner = DVB_FEC_INNER_4_5;
         break;
         case DVB_FEC_INNER_2_5:
             core_fec_inner = DVB_FEC_INNER_9_10;
         break;
         case DVB_FEC_INNER_3_5:
             core_fec_inner = DVB_FEC_INNER_3_5;
         break;
         case DVB_FEC_INNER_4_5:
             core_fec_inner = DVB_FEC_INNER_4_5;
         break;
         case DVB_FEC_INNER_8_9:
             core_fec_inner = DVB_FEC_INNER_8_9;
         break;
         case DVB_FEC_INNER_9_10:
             core_fec_inner = DVB_FEC_INNER_9_10;
         break;
         case DVB_FEC_INNER_NONE:
             core_fec_inner = DVB_FEC_INNER_NONE;
         break;
         case DVB_FEC_INNER_AUTO:
             core_fec_inner = DVB_FEC_INNER_AUTO;
         break;

         default:
             core_fec_inner = DVB_FEC_INNER_UNDEFINED;
         break;
    }
    return core_fec_inner;
}
/*******************************************************************************
 *
 *  Function Name : SvmStoreIPManualTuneDeliveryDesc
 *  Description   : This function stores the delivery descriptor passed to
 *                  ApiManualTune
 *
 *  Parameters:   : IN  : DELIVERY_DESC *delivery_desc
 *
 *  Changes       : Will change the cached manual tune delivery descriptor
 *
 *  Returns       : OK      : Success
 *                  NOT_OK  : Failure
 *
 ******************************************************************************/
STATUS SvmStoreIPManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc)
{
    STATUS status = NOT_OK;

    if(delivery_desc != NULL)
    {

        memcpy((void*)&manual_tune_deliv_desc, (void *)delivery_desc, sizeof(DELIVERY_DESC));

        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SvmSetManualTuneDeliveryDesc
 *  Description   : This function returns the delivery descriptor that was passed
 *                  to ApiManualTune
 *
 *  Parameters:   : IN  : DELIVERY_DESC *delivery_desc
 *
 *  Changes       :
 *  Returns       : OK      : Success
 *                  NOT_OK  : Failure
 *
 ******************************************************************************/
STATUS SvmSetManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc)
{
    STATUS status = NOT_OK;
    if(delivery_desc != NULL)
    {
        memcpy((void*)&manual_tune_deliv_desc, (void *)delivery_desc, sizeof(DELIVERY_DESC));
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SvmGetManualTuneDeliveryDesc
 *  Description   : This function returns the delivery descriptor that was passed
 *                  to ApiManualTune
 *
 *  Parameters:   : IN  : DELIVERY_DESC *delivery_desc
 *
 *  Changes       :
 *  Returns       : OK      : Success
 *                  NOT_OK  : Failure
 *
 ******************************************************************************/
STATUS SvmGetManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc)
{
    STATUS status = NOT_OK;

    if(delivery_desc != NULL)
    {
        memcpy((void*)delivery_desc, (void *)&manual_tune_deliv_desc, sizeof(DELIVERY_DESC));
        status = OK;
    }

    return status;
}


/*******************************************************************************
 *
 * Function Name : APISetTSBufferInputThreshold
 * Description   : This API will be used by the Engine to set the higher and the
 *                  lower threshold of the TS buffer levels in the Front-End.
 *
 * Parameters    : xconnection (IN): Valid Xconnection number. If set invalid xcon
 *                              number, Core will set the default params
 *                 high_threshold (IN): The higher threshold level of the TS buffer
 *                  level that will be stored in the front-end. The level is
 *                  mentioned in terms of number of seconds
 *                 low_threshold (IN): The lower threshold level of the TS buffer
 *                  level that will be stored in the front-end. The level is
 *                  mentioned in terms of number of seconds
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *
 ******************************************************************************/

STATUS APISetTSBufferInputThreshold (XCONNECTION xconnection, ULONG high_threshold, ULONG low_threshold)
{

    STATUS status = NOT_OK;
    CORE_CONNECTION *pccon;
    DEVICE_NO device_no = 0;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetTSBufferInputThreshold", "Called by task=%03lu, high_t - %d, low_t - %d",
        CORE_GET_TASK_ID, high_threshold, low_threshold));

    if (high_threshold > low_threshold)
    {
        if (xconnection == XCONNECTION_INVALID)
        {
            device_no = 0;
            status = OK;
        }
        else if (OK == (XCGetCoreConnection(xconnection, &pccon)))
        {
            if(pccon->pprod->selected_fe == PDT_SATFRONTEND)
            {
                device_no = pccon->pprod->prod_device.dev_no;
                status = OK;
            }
        }
    }

    if (status == OK)
    {
        status = HDISetTsBufferInputThresholdXt( SATELLITE, device_no, high_threshold, low_threshold);
        if (status != OK)
        {
            status = NOT_OK;
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetTSBufferInputThreshold", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}


/*******************************************************************************
 *
 * Function Name : APIGetTSBufferLevel
 * Description   : This API will be used by the Engine to get the TS buffer
 *                  level of the Front-End.
 *
 * Parameters    : xconnection (IN): Valid Xconnection number
 *                 pbufferlevel (OUT): An allocated pointer of type ULONG is given as
 *                  input and Core will update the pointer with the current TS
 *                  buffer level in the front-end. The TS Buffer level is in
 *                  terms of seconds.
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_PARAMETER - Unallocated arg as input
 *
 ******************************************************************************/

STATUS APIGetTSBufferLevel (XCONNECTION xconnection, ULONG *pbufferlevel)
{

    STATUS status = NOT_OK;
    CORE_CONNECTION *pccon;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTSBufferLevel", "Called by task=%03lu, xconnection - %d",
        CORE_GET_TASK_ID, xconnection));

    if ((pbufferlevel!=NULL) && (OK == (XCGetCoreConnection(xconnection, &pccon))))
    {
        if((pccon->pprod->selected_fe == PDT_SATFRONTEND)&& (pccon->conn_type != XCONNTYPE_PLAYBACK))
        {
            status = HDIGetTsBufferLevelXt(SATELLITE, pccon->pprod->prod_device.dev_no, pbufferlevel);
            if (status != OK)
            {
                status = NOT_OK;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTSBufferLevel", "Called by task=%03lu Status = 0x%X",
        CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 * Function Name : APIGetNumOfDevices
 * Description   : This function returns the number of devices supported for
 *                 the mentioned device type.
 *
 * Parameters    : device_name (IN): Device Type
 *                 p_num_devices (OUT): Instances of the device
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_PARAMETER - Invalid Output parameter - p_num_devices
 *                 ILLEGAL_FEATURE - Invalid Device Name
 ******************************************************************************/
STATUS APIGetNumOfDevices (DEVICE_NAME device_name, DEVICE_NO *p_num_devices)
{
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetNumOfDevices", "DEVICE_NAME=%d",device_name ));

    if(p_num_devices == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetNumOfDevices(device_name, p_num_devices);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetNumOfDevices", " Status = 0x%X", status));

    return status;
}

/*******************************************************************************
 *
 * Function Name : APIGetDeviceCapability
 * Description   : This function returns the device capability for the given
 *                 device type and device instance.
 *
 * Parameters    : device_name (IN): Device Type
 *                 device_no (IN): Instances of the device
 *                 p_capability (OUT): Device specific information
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_PARAMETER - Invalid Output parameter - p_capability
 *                 ILLEGAL_FEATURE - Invalid Device Name / Device No
 ******************************************************************************/
STATUS APIGetDeviceCapability (DEVICE_NAME device_name, DEVICE_NO device_no, DEVICE_CAPABILITY *p_capability)
{
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeviceCapability", "DEVICE_NAME=%d DEVICE_NO:%d", device_name,device_no));

    if(p_capability == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetDeviceCapability(device_name, device_no, p_capability);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeviceCapability", "Status = 0x%X",status));

    return status;
}

/*******************************************************************************
 *
 * Function Name : APIDisplayFrontPanelText
 * Description   : This function is used display some text on the Front panel
 *                 Text Display device
 *
 * Parameters    : device_no (IN): Instances of the device
 *                 p_fptext (IN): Text Information
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_PARAMETER - Invalid Output parameter - p_fptext
 *                 ILLEGAL_FEATURE - Invalid Parameters
 ******************************************************************************/
STATUS APIDisplayFrontPanelText (DEVICE_NO device_no, FP_TEXT_INFO *p_fptext)
{
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIDisplayFrontPanelText", "DEVICE_NO:%d Text Info Ptr: %d ",
        device_no,p_fptext));

    if(p_fptext == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = DisplayFrontPanelText(device_no, p_fptext);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDisplayFrontPanelText", "Status = 0x%X",status));

    return status;
}

/*******************************************************************************
 *
 * Function Name : APIClearFrontPanelText
 * Description   : This function is used to clear the entire display on the
 *                 Front panel Text Display device
 *
 * Parameters    : device_no (IN): Instances of the device
 *
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_FEATURE - Invalid Parameters
 ******************************************************************************/
STATUS APIClearFrontPanelText (DEVICE_NO device_no)
{
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIClearFrontPanelText", "DEVICE_NO:%d", device_no));

    status = ClearFrontPanelText(device_no);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDisplayFrontPanelText", "Status = 0x%X",status));

    return status;
}

/*******************************************************************************
 *
 * Function Name : APITestMassStorageDevice
 * Description   : This function is to request the throughput of the connected device.
 *
 * Parameters    : device_no (IN): Instances of the device
 *                 test_type (IN): MSTG_TEST_TYPE
 *                 *request_id (out)
 *
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 *                 ILLEGAL_FEATURE - Invalid Parameters
 ******************************************************************************/
STATUS APITestMassStorageDevice (UBYTE device_no, MSTG_TEST_TYPE test_type, UBYTE *request_id)
{
#if(defined ENABLE_USB_XTVLITE_SUPPORT || defined ENABLE_HDD_EXTENDER_SUPPORT)
   STATUS status = NOT_OK;

   if (request_id != NULL)
   {
       if(OSWTestPnPMassStorageDevice (device_no, (OSW_PNP_MSD_TEST_TYPE)test_type, request_id) == OK)
       {
           status = OK;
       }
       else
       {
          status = NOT_OK;
       }
   }
   API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APITestMassStorageDevice", "Called by task=%03lu Status = 0x%X",
       CORE_GET_TASK_ID, status));
#else
    STATUS status = ILLEGAL_FEATURE;
#endif
   return (status);

}

#ifdef CORE_DVRLITE_DBG
/*******************************************************************************
 *
 * Function Name : TestAPIGetPNPDeviceInfo
 * Description   : This function is used for debug.
 *
 * Parameters    :
 *
 * Changes       :
 * Returns       :
 *
 ******************************************************************************/
void TestAPIGetPNPDeviceInfo()
{
    PNP_DEVICE_INFO_EX pnp_dev_info;
    USHORT num_of_device=1;

    APIGetPnPDeviceInfoList(&pnp_dev_info, &num_of_device, 0, 0xFFFF);
}
#endif /*CORE_DVRLITE_DBG*/

/*******************************************************************************
 *
 * Function Name : APIEitscScanControl
 * Description   : This API handles the EIT-SC scan start and stop.
 *
 * Parameters    : EITSC_SCAN_START
 *                 EITSC_SCAN_STOP
 *
 * Changes       :
 * Returns       : OK - successful call
 *                 NOT_OK - Failure case
 *                 ILLEGAL_PARAMETER - Unknown command is passed
 *
 *
 ******************************************************************************/
STATUS APIEitscScanControl(EITSC_SCAN_COMMAND eitsc_scan_cmd)
{
    STATUS status = NOT_OK;
#ifdef EITSC_SCAN_SUPPORT

    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIEitscScanControl","scan_cmd=%d",eitsc_scan_cmd));
    switch(eitsc_scan_cmd)
    {
        case EITSC_SCAN_START:
        status = EitscScan_Start();
        break;

        case EITSC_SCAN_STOP:
        status = EitscScan_Stop();
        break;

        default:
        status = ILLEGAL_PARAMETER;
        break;

    }
#else
    status = ILLEGAL_FEATURE;
#endif /*EITSC_SCAN_SUPPORT*/
    return status;
}

#ifdef ENABLE_CENTER_CUT_MODE
/*****************************************************************
*
*  Function Name : GetCurrentDisplayMode
*  Description   : Used to get the curent display mode settings
*  Parameters    : *display_mode - current display mode settings
*  Changes       :
*  Returns       :
*
*
******************************************************************************/
void GetCurrentDisplayMode(DISPLAY_MODE *display_mode)
{
    *display_mode = f_current_display_mode;
}
#endif /*ENABLE_CENTER_CUT_MODE*/

#ifdef ENABLE_PING_UTIL
/*******************************************************************************
 *
 * Function Name : GetUniquePingHandle
 * Description   : This returns a unique ping handle.
 *
 * Parameters    :  None.
 *
 *
 * Changes       :
 * Returns       : USHORT - unique ping handle.
 *
 ******************************************************************************/
static USHORT GetUniquePingHandle(void)
{
    /* the client handle that is returned for the ping request */
    static USHORT ping_handle = 1;

    return(ping_handle++);
}
#endif /* ENABLE_PING_UTIL */

/*******************************************************************************
 *
 * Function Name : PingRemoteHost
 * Description   : This function do an ICMP PING to a remote host
 *
 * Parameters    : in - remote_address
 *                        IP address or FQDN of the remote host which needs to be Pinged.
 *                 in - timeout
 *                       timeout in seconds.
 *                 in - max_retries
 *                       Maximum retries which the STB should perform to PING the remote server.
 *                 in - ping_callback_fn
 *                       Application callback function.
 *                 out - ping_handle
 *                        pointer to ping_handle,this handle will be returned to the application for identifying the response.
 * Changes       :
 * Returns       : OK - successful call
 *                 NOT_OK - failed to post an event to Utiltask
                            or failed to allocate memory
 *                 ILLEGAL_PARAMETER - If illegal parameters are supplied.
 *
 *
 ******************************************************************************/
STATUS PingRemoteHost(const BYTE* remote_address,
                         USHORT  timeout,
                         USHORT max_retries,
                         PINGFNCLBK ping_callback_fn,
                         PING_HANDLE *ping_handle,
                         ULONG network_device_type)
{
    STATUS ret_status = ILLEGAL_FEATURE;

#ifdef ENABLE_PING_UTIL

    UTIL_PL_PING_REQUEST payload;
    BYTE *hostname;
    BOOLEAN flag = FALSE;

    UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "PingRemoteHost", "Called by task=%03lu", CORE_GET_TASK_ID));

    if((NULL == remote_address) || ('\0' == remote_address[0])
        || (NULL == ping_handle) || (NULL == ping_callback_fn)
        || (0 == timeout))
    {
        UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PingRemoteHost", "Invalid parameters sent"));
        ret_status = ILLEGAL_PARAMETER;
    }
    else
    {
         UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PingRemoteHost", "Called for hostname = %s , timeout = %d ,  retries = %d , network device type = %d\n",
                                        (char*)remote_address,timeout,max_retries,network_device_type));
         do
         {
              ret_status = CMIMemoryRequest(&payload.remote_host_tag,NO_DISCARD,MAX_HOSTNAME_LEN);

              if(ret_status == OK)
              {
                  ret_status = CMIMemoryLock(payload.remote_host_tag, (void**)&hostname);

                  if(ret_status == OK)
                  {
                       (void)memset(hostname, 0, MAX_HOSTNAME_LEN);
                        strncpy((char *)hostname, (char *)remote_address,(MAX_HOSTNAME_LEN-1));

                       (void)CMIMemoryUnlock(payload.remote_host_tag);

                        payload.timeout = timeout;
                        payload.max_retries = max_retries;
                        payload.ping_callback_fn = ping_callback_fn;
                        payload.network_device_type = (NW_DEV_TYPE)network_device_type;

                        payload.ping_handle = *ping_handle = GetUniquePingHandle();

                       if ((ret_status = OSQEasyPost(&payload, sizeof(payload), UTIL_EV_QUEUE, OSGetTaskID(), UTIL_TASK, UTIL_EV_START_PING))!= OS_NO_ERR)
                       {
                            ret_status = NOT_OK;

                            if(CMIMemoryRelease(&(payload.remote_host_tag)) !=  OK)
                            {
                                UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PingRemoteHost","Failed to release memory"));
                            }
                            break;
                       }
                       else
                       {
                            ret_status = OK;
                            UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PingRemoteHost successfully posted","status =%d",ret_status));
                       }
                  }
                  else
                  {
                       UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PingRemoteHost ","CMI Memory Lock Failed"));

                       if(CMIMemoryRelease(&(payload.remote_host_tag)) != OK)
                       {
                            UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PingRemoteHost","Failed to release memory"));
                       }
                       break;
                  }
              }
              else
              {
                   UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PingRemoteHost ","CMI Memory Request Failed"));
              }
         }while(flag);
    }
#endif /*ENABLE_PING_UTIL */

    UTIL_PING_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "PingRemoteHost", "Return status = %d", ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 * Function Name : APIPingRemoteHost
 * Description   : This API shall do an ICMP PING to a remote host
 *
 * Parameters    : in - remote_address
 *                        IP address or FQDN of the remote host which needs to be Pinged.
 *                 in - timeout
 *                       timeout in seconds.
 *                 in - max_retries
 *                       Maximum retries which the STB should perform to PING the remote server.
 *                 in - ping_callback_fn
 *                       Application callback function.
 *                 out - ping_handle
 *                        pointer to ping_handle,this handle will be returned to the application for identifying the response.
 * Changes       :
 * Returns       : OK - successful call
 *                 NOT_OK - failed to post an event to Utiltask
                            or failed to allocate memory
 *                 ILLEGAL_PARAMETER - If illegal parameters are supplied.
 *
 *
 ******************************************************************************/
STATUS APIPingRemoteHost(const BYTE* remote_address,
                         USHORT  timeout,
                         USHORT max_retries,
                         PINGFNCLBK ping_callback_fn,
                         PING_HANDLE *ping_handle)
{
    STATUS status = NOT_OK;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIPingRemoteHost","Start"));
    /*Device Any is passed by projects which are not specific on any specific
      device type (wifi,ethernet etc) and want to rely on active
      interface device type to ping*/
    status = PingRemoteHost(remote_address, timeout, max_retries,
                        ping_callback_fn, ping_handle,DEVICE_ANY);
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPingRemoteHost", "Status = 0x%X", status));

    return status;
}


/*******************************************************************************
 *
 * Function Name : APIPingRemoteHostEx
 * Description   : This API shall do an ICMP PING to a remote host
 *
 * Parameters    : in - remote_address
 *                        IP address or FQDN of the remote host which needs to be Pinged.
 *                 in - timeout
 *                       timeout in seconds.
 *                 in - max_retries
 *                       Maximum retries which the STB should perform to PING the remote server.
 *                 in - nw_device_type
 *                       nw_device_type can be ethernet, wifi etc
 *                 in - ping_callback_fn
 *                       Application callback function.
 *                 out - ping_handle
 *                        pointer to ping_handle,this handle will be returned to the application for identifying the response.
 * Changes       :
 * Returns       : OK - successful call
 *                 NOT_OK - failed to post an event to Utiltask
                            or failed to allocate memory
 *                 ILLEGAL_PARAMETER - If illegal parameters are supplied.
 *
 *
 ******************************************************************************/
STATUS APIPingRemoteHostEx(const BYTE* remote_address,
                         USHORT  timeout,
                         USHORT max_retries,
                         ULONG nw_device_type,
                         PINGFNCLBK ping_callback_fn,
                         PING_HANDLE *ping_handle)
{
    STATUS status = NOT_OK;

    status = PingRemoteHost(remote_address, timeout, max_retries,
                        ping_callback_fn, ping_handle,nw_device_type);
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPingRemoteHost", "nw_device_type = %d Status = 0x%X", nw_device_type,status));

    return status;
}


/*******************************************************************************
 *
 * Function Name :  APISetNetworkSearchConfiguration
 * Description   :  This API is used to set the configuration required for
 *                  performing a step scan.
 *
 * Parameters    :  config - Pointer to a structure which contains the network
 *                  search configuration
 *
 * Changes       :
 * Returns       :  OK - successful call
 *                  ILLEGAL_PARAMETER - NULL Pointer is passed
 ******************************************************************************/
STATUS APISetNetworkSearchConfiguration(NETWORK_SEARCH_CONFIG *config)
{
    STATUS status = ILLEGAL_PARAMETER;

    /* CQ768978: to configure list of tables to be scheduled, from engine during stepscan */
    if (IsValidInputParams(config) == OK)  /*CQ01491405*/
    {
        status = SetNetworkSearchConfiguration(config);
    }

    return status;
}

/*******************************************************************************
 *
 * Function Name :  IsValidInputParams
 * Description   :  This function validates the service list buffer set by Engine for performing a step scan.
 *
 * Parameters    :  config - Pointer to a structure which contains the network
 *                         search configuration
 *
 * Returns       :  OK - successful call
 *                  NOT_OK - NULL Pointer or service list buffer is passed
 ******************************************************************************/
static STATUS IsValidInputParams(NETWORK_SEARCH_CONFIG *config)
{
    STATUS status = OK;

    if (config == NULL)
    {
        status = NOT_OK;
    }
    else if ((config->tag == STEP_SCAN_SERV_LIST_BUFF_TAG) && (config->type.serv_list_buff_info == NULL))
    {
        status = NOT_OK;
    }

    return status;
}

/*********************************************************************
 * Function: APIEnquireCurrentAudioIndex

 ************************************************************************/
 /*!
 *
 * \brief      To be used only with valid xconnection number.
 *             This function enquires about the audio index currently
 *             selcted based on the PMT
 *
 * \param[in]  xconnection     The xconnection for which the service
 *                             audio language information is required.
 * \param[out] audio_index     Pointer to hold the index
 *
 * \return     OK
 *             AUDIO_NOT_IN_USE
 *             ERROR
 *
 *********************************************************************/
STATUS APIEnquireCurrentAudioIndex(XCONNECTION xconnection,USHORT *audio_index)
{
    STATUS status = ILLEGAL_PARAMETER;

    if ( ( audio_index != NULL ) &&
         ( xconnection != XCONNECTION_INVALID ) )

    {
        (void)XCGetLock();
        status = XCGetAudioIndex(xconnection, audio_index);
        (void)XCFreeLock();
        if (status != OK)
        {
            status = AUDIO_NOT_IN_USE;
        }
        else
        {
            AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APIEnquireCurrentAudioIndex",
                        "audio_index:%d", *audio_index ));
        }
    }

    AUDIO_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APIEnquireCurrentAudioIndex",
                                                "Exit:: status:%d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APISetDisplayType
 *  Description   :
 *
 *  Parameters    : TV_ASPECT_RATIOS display_type
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APISetDisplayType (TV_ASPECT_RATIOS display_type)
{
    STATUS status ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDisplayType", "Called by task=%03lu", CORE_GET_TASK_ID));

    status = ConvertHDIAPIStatus(STAT_VIDEO, SetDisplayType(display_type));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDisplayType", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetDisplayType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIGetDisplayType (TV_ASPECT_RATIOS *display_type)
{
    STATUS status;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDisplayType", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (display_type == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = ConvertHDIAPIStatus(STAT_NVRAM, GetNvDisplayType(display_type));
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDisplayType", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *  Function Name : APISetAspectRatioAndDisplayFormat
 *  Description      :  This API is used to set the aspect ratio of a particular video output group.
 *                           It is also used to set the preferred Display format to be used in case the
 *                           decoded video's aspect ratio does not match the set aspect ratio. This API
 *                           can be used to set preferred as well as override settings.
 *
 *  Parameters      : video_out_group_id [in] - Indicates the  group of video output port for
 *                                                                 which the settings have to be applied
 *                           df_type [in]  -  Indicates to which slot the aspect ratio and display
 *                                                  format applies to.
 *                           aspect_ratio [in] - Aspect ratio for all the display devices connected to
 *                                                       the video_output_group.
 *                           display_format [in] - Display format to be used in case the decoded video
 *                                                          aspect ratio does not match the aspect ratio of
 *                                                          the video_output_group
 *                           override type[in] - The type of override to be applied. See data type
 *                                                      DF_OVERRIDE_TYPE for further details
 *  Return value     : OK
 *                            ERROR
 *                            ILLEGAL_PARAMTER
 *
 *******************************************************************************/
STATUS APISetAspectRatioAndDisplayFormat (UBYTE video_out_group_id,
              DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio,
              DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type)
{
    /* Variable to store return value */
    STATUS RetVal = OK;
    /* Local variable to traverse inside for loop */
    UBYTE PortIndex = 0;
    /* Local variable to store port number */
    UBYTE PortNo = 0;
    /* Local variable to store available ports */
    USHORT PortsConnected = 0;
    /* Boolean variable to store the op window enable state */
   BOOLEAN OPWindowEnabled = FALSE;
    /* Boolean variable to store the ip window enable state */
   BOOLEAN IPWindowEnabled = FALSE;
   SVMAR_MODE_OF_DISPLAY_SETTINGS DispSettings = {FALSE, TV_4_3, DF_PASS_THROUGH, OVERRIDE_CURRENT_SERVICE};
   SVMAR_DF_SETTINGS_TYPE df_settings_type  = SVMAR_DF_TYPE_OVERRIDE;
   /* CQ887605 - [IL] TV setup not saved */
   BOOLEAN settings_applied = FALSE;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : APISetAspectRatioAndDisplayFormat",
    "START : aspect_ratio : %d display_format : %d ",aspect_ratio, display_format));

    do
    {
        /* Validate input parameters */
        if ((SD_VIDEO_OUTPUT_GROUP_ID != video_out_group_id) &&
             (HD_VIDEO_OUTPUT_GROUP_ID != video_out_group_id))
        {
            RetVal = ILLEGAL_PARAMETER;

            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APISetAspectRatioAndDisplayFormat",
            "ERROR : Invalid video output group id"));
            /* break from the do - while loop */
            break;
        }/* end if */

        if ((display_format < DF_PASS_THROUGH) ||
             ((DF_TYPE_OVERRIDE == df_type) &&  (display_format > DF_INVALID_FORMAT)) ||
             ((DF_TYPE_PREFERRED == df_type) &&  (display_format >= DF_INVALID_FORMAT)) /* CQ881807*/
#ifndef CDI
             || (DF_CENTER_CUT_TO_14_9_AND_BLACK_BARS == display_format) /* Not supported in HDI */
#endif
            )
        {
            /* If parameters are illegal, return error */
            RetVal = ILLEGAL_PARAMETER;
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APISetAspectRatioAndDisplayFormat",
            "ERROR : Illegal DISPLAY FORMAT : %d",display_format));
            /* break from the do-while loop */
            break;
        } /* end if */

        /* CQ881807 - DF_INVALID_FORMAT API introduced to disable the override
             by app*/
        if ((display_format == DF_INVALID_FORMAT) && (DF_TYPE_OVERRIDE == df_type))
        {
            if (TRUE == SVMAR_IsOverrideModeSet((UBYTE)video_out_group_id))
            {
                AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "AR : APISetAspectRatioAndDisplayFormat",
                "Resetting the override settings : %d",display_format));
                 SVMAR_DisableOverRide_DispSettings();
            }
            else
            {
                AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "AR : APISetAspectRatioAndDisplayFormat",
                "override settings are already reset for this video output group"));
            }
            break;
        }

        /* Fixing the DROID Issue - Parameter check for aspect ratio */
        if((aspect_ratio != TV_4_3) && (aspect_ratio != TV_16_9) &&
           (aspect_ratio != TV_ALL_RATIOS))
        {
            /* If parameters are illegal, return error */
            RetVal = ILLEGAL_PARAMETER;
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APISetAspectRatioAndDisplayFormat",
            "ERROR : Illegal ASPECT RATIO %d",aspect_ratio));
            /* break from the do-while loop */
            break;
        }

        /* If display mode is not corresponding to the aspect ratio,
           return illegal parameter */
        if ((DF_TYPE_PREFERRED != df_type) && (DF_TYPE_OVERRIDE != df_type))
        {
            RetVal = ILLEGAL_PARAMETER;
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APISetAspectRatioAndDisplayFormat", "ERROR : Illegal disp mode"));
            /* break from the do-while loop */
            break;
        } /* end if */

        /* If display mode is not corresponding to the aspect ratio,
           return illegal parameter */
        if (((TV_4_3 == aspect_ratio) && (DF_PILLAR_BOX == display_format)) ||
            ((TV_16_9 == aspect_ratio) && (DF_LETTER_BOX == display_format)))
        {
            RetVal = ILLEGAL_PARAMETER;
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APISetAspectRatioAndDisplayFormat", "ERROR : Illegal parameter"));
            /* break from the do-while loop */
            break;
        } /* end if */

        if (DF_TYPE_PREFERRED == df_type)
        {
           df_settings_type = SVMAR_DF_TYPE_PREFERRED;
        }

        /* If type is override and override mode is not set, no need to compare with existing values */
        if(((DF_TYPE_OVERRIDE == df_type) && (TRUE == SVMAR_IsOverrideModeSet(video_out_group_id))) ||
            (DF_TYPE_PREFERRED == df_type))
        {
            /* if required settings are already applied , ignore it */
            RetVal = SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (
                    video_out_group_id, df_settings_type, &DispSettings);

            if ((OK == RetVal) && (DispSettings.aspect_ratio == aspect_ratio) &&
               (DispSettings.display_format == display_format))
            {
                AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "AR : APISetAspectRatioAndDisplayFormat",
                "Given aspect ratio setting is already done"));
                /* break from the do-while loop */
                break;
            }
        }

        /* Override has more priority than prefered settings ,
           if override mode is set, dont apply the preferred settings but we
           should store the preferred settings in the cache. Later when
           channel change happens apply cached preferred settings */

        if((df_type == DF_TYPE_OVERRIDE) ||
           (FALSE == SVMAR_IsOverrideModeSet(video_out_group_id)))
        {
          /* Get the ports capability of this video output video group */
          SVMAR_GetPortsCapability(video_out_group_id, &PortsConnected);

          OPWindowEnabled = SVMAR_IsIOWindowEnabled(video_out_group_id, OUTPUT_WINDOW);
          IPWindowEnabled = SVMAR_IsIOWindowEnabled(video_out_group_id, INPUT_WINDOW);

          AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
          "AR : APISetAspectRatioAndDisplayFormat",
              "IP Window state : %d, OP Window state : %d AR Config Param : %d",
              IPWindowEnabled, OPWindowEnabled, GetARConfigParam()));

          if (((FALSE == OPWindowEnabled) && (FALSE == IPWindowEnabled)) ||
              (((TRUE == OPWindowEnabled) || (TRUE == IPWindowEnabled)) && (TRUE == GetARConfigParam())))
          {
              /* Apply the display fromat settings to all the available ports */
              for (PortIndex = 0; PortIndex < MAX_AV_PORTS ; PortIndex++)
              {
                  PortNo = (UBYTE)(1 << PortIndex);

                  if (PortsConnected & PortNo)
                  {
                      RetVal = SVMAR_Apply_AspectRatio_DisplayFormat(
                            video_out_group_id, PortIndex, aspect_ratio, display_format);

                      if (OK != RetVal)
                      {
                          AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "AR : APISetAspectRatioAndDisplayFormat",
                                "ERROR : Setting display format failed"));
                      }/* end if */
                      else
                      {
                        /* CQ887605 - [IL] TV setup not saved */
                        settings_applied = TRUE;
                      }
                  }/* end if */
              }/* end for loop */

              if(settings_applied == TRUE)
              {
                /* CQ887605 - [IL] TV setup not saved */
                /*
                 * Return OK status to engine even if any one port aspect setting succeed
                 * in a blender. Other EPG will not save the modified values.
                 */
                  RetVal = OK;
              }
          }/* end if */
        }
        /* Cache the display settings */
        SVMAR_Store_AspectRatio_DisplayFormat (video_out_group_id,
                                                    df_type, aspect_ratio, display_format, override_type);

    }while(0);/* end do -while */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : APISetAspectRatioAndDisplayFormat", "Status : %x",RetVal));

    return RetVal;

}

/*******************************************************************************
 *  Function Name : APIGetAspectRatioAndDisplayFormat
 *  Description      : This API is used to get the aspect ratio and the display format used for a
 *                          particular video output group. This API can be used to get both the preferred
 *                          and the overridden settings.
 *
 *  Parameters      : video_out_group_id [in] - Indicates the  group of video output port from
 *                                                                 which the settings have to be copied
 *                           df_type [in]  - Indicates from which slot the aspect ratio and display
 *                                                  format has to be copied
 *                           aspect_ratio [out] - Pointer to the variable where the current aspect ratio
 *                                                        for all the display devices connected to the
 *                                                        video_output_group should be copied
 *                           display_format [out] - Pointer to the variable where the display format
 *                                                            of the video_output_group should be copied
 *                           override type[out] - Pointer to the variable where the override type
 *                                                         should be copied
 *
 *  Return value     : OK
 *                            ERROR
 *                            ILLEGAL_PARAMTER
 *
 *******************************************************************************/
STATUS APIGetAspectRatioAndDisplayFormat (UBYTE video_out_group_id,
            DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS *aspect_ratio,
            DISPLAY_FORMAT *display_format, DF_OVERRIDE_TYPE* override_type)

{
    /* Variable to store return value */
    STATUS RetVal = ILLEGAL_PARAMETER;
    /* structure to store preferred/override display settings */
    SVMAR_MODE_OF_DISPLAY_SETTINGS DispSettings = {FALSE, TV_4_3, DF_PASS_THROUGH, OVERRIDE_CURRENT_SERVICE};
    SVMAR_DF_SETTINGS_TYPE eCore_df_settings_type = SVMAR_DF_TYPE_OVERRIDE;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : APIGetAspectRatioAndDisplayFormat", "START"));

    do
    {
        /* Validate input parameters */
        if ((SD_VIDEO_OUTPUT_GROUP_ID != video_out_group_id) &&
             (HD_VIDEO_OUTPUT_GROUP_ID != video_out_group_id))
        {
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APIGetAspectRatioAndDisplayFormat",
            "ERROR : Invalid video output group id"));
            /* break from the do - while loop */
            break;
        }/* end if */

      /* If display mode is not corresponding to the aspect ratio, return illegal parameter */
      if ((DF_TYPE_PREFERRED == df_type) || (DF_TYPE_OVERRIDE == df_type))
      {
          /* Validate input parameter */
          if ((NULL != aspect_ratio) && (NULL != display_format))
          {
              if (DF_TYPE_PREFERRED == df_type)
              {
                  eCore_df_settings_type = SVMAR_DF_TYPE_PREFERRED;
              }

              RetVal = SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (
                              video_out_group_id, eCore_df_settings_type, &DispSettings);

              if (OK == RetVal)
              {
                  *aspect_ratio = DispSettings.aspect_ratio;
                  *display_format = DispSettings.display_format;

                  if ((DF_TYPE_OVERRIDE == df_type) && (NULL != override_type))
                  {
                      *override_type = DispSettings.OverrideType;
                  }/* end if */
              }/* end if */
          }/* end if */
      }
      else
      {
          AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
          "AR : APIGetAspectRatioAndDisplayFormat", "ERROR : Illegal disp mode"));
      }
    }while(0);

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : APIGetAspectRatioAndDisplayFormat", "Status : %x",RetVal));

    return RetVal;
}
/*******************************************************************************
 *  Function Name : APIGetCurrentDisplayFormat
 *  Description      : This API is used to get the currently applied aspect ratio and the display
 *                           format used for a particular video output group.
 *
 *  Parameters      : video_out_group_id [in] - Indicates the  group of video output port from
 *                                                                 which the settings have to be copied
 *                           aspect_ratio [out] - Pointer to the variable where the current aspect ratio
 *                                                        for all the display devices connected to the
 *                                                        video_output_group should be copied
 *                           display_format [out] - Pointer to the variable where the display format of
 *                                                            the video_output_group should be copied
 *
 *  Return value     : OK
 *                            ERROR
 *                            ILLEGAL_PARAMTER
 *
 *******************************************************************************/
STATUS APIGetCurrentDisplayFormat (UBYTE video_out_group_id,
                                                                     TV_ASPECT_RATIOS *aspect_ratio,
                                                                     DISPLAY_FORMAT *display_format)
{
    /* Variable to store return value */
    STATUS RetVal = NOT_OK;
    /* structure to store current display settings */
    SVMAR_MODE_OF_DISPLAY_SETTINGS DispSettings = {FALSE, TV_4_3, DF_PASS_THROUGH, OVERRIDE_CURRENT_SERVICE};

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : APIGetCurrentDisplayFormat", "VOPID : %d", video_out_group_id));


    /* In input parameteers are not valid, return error */
    if ((NULL != aspect_ratio) &&  (NULL != display_format))
    {

        RetVal = SVMAR_Get_Preferred_OverRide_Active_DisplaySettings (
                        video_out_group_id, SVMAR_GET_CURRENT_DF_TYPE, &DispSettings);

        /* update the return values in case of success only */
        if (OK == RetVal)
        {
           *aspect_ratio = DispSettings.aspect_ratio;
           *display_format = DispSettings.display_format;
        } /* end if */

    }/* end if */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : APIGetCurrentDisplayFormat", "Status : %x",RetVal));

    return RetVal;
}

/*******************************************************************************
*
*  Function Name :  APISetOutputVideoWindowXt
*  Description   :  Function to set the output window with the given dimensions
*
*  Parameters      : video_out_group_id [in] - The id of the video group to which the output video
*                                                                window has to be applied
*                           x[in] - horizontal value of top left corner of output window in pixels
*                           y[in] - vertical value of top left corner of output window in rows
*                           width[in] - width of output window in pixels
*                           height[in] - height of output window in rows
*  Returns        :  status
*                      OK                - success
*                      ILLEGAL_PARAMETER - invalid parameter passed
*                      ERROR             - failure
*
******************************************************************************/
STATUS APISetOutputVideoWindowXt (UBYTE video_out_group_id,
                                                                       USHORT x,
                                                                       USHORT y,
                                                                       USHORT width,
                                                                       USHORT height)
{
    /* Variable to store return value */
    STATUS RetVal = OK;
    /* pointer to get the output window parameters */
    SVMAR_IO_WINDOW_PARAMS IOWindowParams = {0};

    AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
    "AR : APISetOutputVideoWindowXt",
    "VOPID : %d OP Params : x : %d , y: %d, width = %d, height = %d ",
    video_out_group_id, x, y, width, height));

    do
    {
        if ((SD_VIDEO_OUTPUT_GROUP_ID != video_out_group_id) &&
             (HD_VIDEO_OUTPUT_GROUP_ID != video_out_group_id))
        {
            RetVal = ILLEGAL_PARAMETER;

            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APISetOutputVideoWindowXt", "ERROR : Invalid parameter"));
            /* break from the do - while loop */
            break;
        }/* end if */

        /* Get the current op window params which is set */
        SVMAR_GetIOWindowParams(video_out_group_id, OUTPUT_WINDOW, &IOWindowParams);

        /* If the given dimensons are set already, return OK */
        if ((x == IOWindowParams.x_position) && (y == IOWindowParams.y_position) &&
             (width == IOWindowParams.width) && (height == IOWindowParams.height))
        {
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APISetOutputVideoWindowXt", " The given dimension is already set"));
            break;
        }/* end if */

        /* store the output window params */
        SVMAR_StoreIOWindowParams(video_out_group_id, OUTPUT_WINDOW, x, y, width, height);

        /* Set the output window set & enable states */
        SVMAR_StoreIOWindowSetState(video_out_group_id, OUTPUT_WINDOW, TRUE);
        SVMAR_StoreIOWindowEnableState(video_out_group_id, OUTPUT_WINDOW, FALSE);

        AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "AR : APISetOutputVideoWindowXt",
        "OP window params are set successfully : x : %d y : %d width : %d height : %d ",
        x, y, width, height));

    }while(0);

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : APISetOutputVideoWindowXt", "Status : %d", RetVal));


    return RetVal;

}

/*******************************************************************************
*
*  Function Name :  APISetInputVideoWindowXt
*  Description   :  This API is used to set the input video window for a particular video output group.
*                        This window determines the area of input video to be selected for display.
*
*  Parameters      : video_out_group_id [in] - The id of the video group to which the input
*                                                                 video window has to be applied
*                           horz_ratio[in] - Horizontal point in the incoming video which corresponds to the
*                                     top left hand corner of the area to be displayed.
*                           vert_ratio[in] - Vertical point in the incoming video which corresponds to
*                                                  the top left hand corner of the area to be displayed.
*                           width[in] - Width of the area in percentage of input video size
*                           height[in] - Height of the area in percentage of input video size
*
*  Returns       :  status
*                      OK                - success
*                      ILLEGAL_PARAMETER - invalid parameter passed
*                      ERROR             - failure
*
******************************************************************************/
STATUS APISetInputVideoWindowXt (UBYTE video_out_group_id,
                                                                       USHORT horz_ratio,
                                                                       USHORT vert_ratio,
                                                                       USHORT width_ratio,
                                                                       USHORT height_ratio)
{
    /* Variable to store return value */
    STATUS RetVal = OK;
    /* pointer to get the input window parameters */
    SVMAR_IO_WINDOW_PARAMS IOWindowParams = {0};

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : APISetInputVideoWindowXt", "VOPID : %d", video_out_group_id));

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AR : APISetInputVideoWindowXt",
    "IP Params : horz_ratio : %d , vert_ratio: %d, width_ratio = %d, height_ratio = %d ",
    horz_ratio, vert_ratio, width_ratio, height_ratio));

    do
    {
        if (((SD_VIDEO_OUTPUT_GROUP_ID != video_out_group_id) &&
            (HD_VIDEO_OUTPUT_GROUP_ID != video_out_group_id)) ||
              (horz_ratio >= FULL_WIDTH) ||(vert_ratio >= FULL_HEIGHT) ||
              (width_ratio > FULL_WIDTH) ||(height_ratio > FULL_HEIGHT) )
        {
            RetVal = ILLEGAL_PARAMETER;

            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APISetInputVideoWindowXt", "ERROR : Invalid parameter"));
            /* break from the do -while loop */
            break;
        }/* end if */

        /* Get the current ip window params which is set*/
        SVMAR_GetIOWindowParams(video_out_group_id, INPUT_WINDOW, &IOWindowParams);

        /* If the given dimensons are set already, return OK */
        if ((horz_ratio == IOWindowParams.x_position) && (vert_ratio == IOWindowParams.y_position) &&
             (width_ratio == IOWindowParams.width) && (height_ratio == IOWindowParams.height))
        {
            AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "AR : APISetOutputVideoWindowXt", " The given dimension is already set"));
            break;
        }/* end if */

        /* store the input window params */
        SVMAR_StoreIOWindowParams(video_out_group_id, INPUT_WINDOW, horz_ratio, vert_ratio, width_ratio, height_ratio);

        /* Store the input window set & enable states */
        SVMAR_StoreIOWindowSetState(video_out_group_id, INPUT_WINDOW, TRUE);
        SVMAR_StoreIOWindowEnableState(video_out_group_id, INPUT_WINDOW, FALSE);

        AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "AR : APISetInputVideoWindowXt",
        "IP window params are set successfully : horz_ratio : %d vert_ratio : %d width_ratio : %d height_ratio : %d ",
        horz_ratio, vert_ratio, width_ratio, height_ratio));

    }while(0);/* end do -while loop */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : APISetInputVideoWindowXt", "Status : %d", RetVal));


    return RetVal;

}

/*******************************************************************************
*
*  Function Name : APIEnableIOVideoWindows
*  Description   : This routine allows the application to individually enable/disable the input and
*                        output video windows for a particular video output group.
*
*  Parameters      : video_out_group_id [in] - type of video output group
*
*                           input_enable[in] -  TRUE enables the input window
*                                                       FALSE disables the input window
*
*                           output_enable[in] - TRUE enables the output window
*                                                        FALSE disables the output window
*
*  Returns       : STATUS
*                      OK                - success
*                      ILLEGAL_PARAMETER - invalid parameter passed
*                      ERROR             - failure
******************************************************************************/
STATUS APIEnableIOVideoWindowsXt(UBYTE video_op_group_id,
                                                          BOOLEAN input_enable, BOOLEAN output_enable)
{
    /* Variable to store return value */
    STATUS RetVal = OK;
    /* Local variable to store available ports */
    USHORT PortsConnected = 0;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "AR : APIEnableIOVideoWindowsXt",
    "VOPID : %d ip window enable = %d op window enable = %d",
    video_op_group_id, input_enable, output_enable));

    do
    {
        /* Validate input parameters */
        if ((SD_VIDEO_OUTPUT_GROUP_ID != video_op_group_id) &&
             (HD_VIDEO_OUTPUT_GROUP_ID != video_op_group_id))
        {
            RetVal = ILLEGAL_PARAMETER;

            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APISetOutputVideoWindowXt",
            "ERROR : Invalid video output group id"));
            /* break from the do - while loop */
            break;
        }/* end if */

        /* If application is trying to enable the input window without setting it, throw an error */
        if ((TRUE == input_enable) && (FALSE == SVMAR_IsIOWindowSet(
                                                                         video_op_group_id, INPUT_WINDOW)))
        {
             AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
             "AR : APIEnableIOVideoWindowsXt", "ERROR : Input window is not set"));
             RetVal = INPUT_WINDOW_NOT_SET;
             /* break from the do - while loop */
             break;
        }/* end if */

        /* If application is trying to enable the output window without setting it, throw an error */
        if ((TRUE == output_enable) && (FALSE == SVMAR_IsIOWindowSet (
                                                                            video_op_group_id, OUTPUT_WINDOW)))
        {
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APIEnableIOVideoWindowsXt", "ERROR : Output window is not set"));
            RetVal = OUTPUT_WINDOW_NOT_SET;
            /* break from the do - while loop */
            break;
         }/* end if */

        /* get the ports capabilities */
        SVMAR_GetPortsCapability(video_op_group_id,&PortsConnected);

        AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
         "AR : APIEnableIOVideoWindowsXt", "Ports available : %x",PortsConnected));

        if (output_enable != SVMAR_IsIOWindowEnabled(video_op_group_id, OUTPUT_WINDOW))
        {
          /* Handle output window */
          if (OK != SVMAR_HandleOutputWindow (video_op_group_id,
                                                                      PortsConnected, output_enable))
          {
              AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "AR : APIEnableIOVideoWindowsXt", "ERROR : handling output window failed"));
          }/* end if */
        }

        if (input_enable == SVMAR_IsIOWindowEnabled(video_op_group_id, INPUT_WINDOW))
        {
            AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "AR : APIEnableIOVideoWindowsXt",
            "The required IP window enable state is already done : Reqd state is : %d current state is : %d",
            input_enable,SVMAR_IsIOWindowEnabled(video_op_group_id, INPUT_WINDOW)));

            /* Break from do - while loop */
            break;
        }/* end if */

        /* Handle input window */
        if (OK != SVMAR_HandleInputWindow (video_op_group_id,
                                                                  PortsConnected, input_enable))
        {
            AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "AR : APIEnableIOVideoWindowsXt", "ERROR : handling Input window failed"));
            RetVal = ERROR;
        }/* end if */
    }while(0);/* end do while */

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : APIEnableIOVideoWindowsXt", "Status : %d", RetVal));

    return RetVal;

}

/*******************************************************************************
 *
 *  Function Name : APIGetVideoOutputGroups
 *  Description   : This API is used to get list of the available video output
 *                  groups and the ports connected to each video output group.
 *
 *  Parameters    : pVideo_output_groups[out] - Pointer to the data structure to which the
 *                         video output group details have to be copied
 *  Returns       : STATUS
 *                      OK
 *                      ILLEGAL_PARAMTER
 ******************************************************************************/
STATUS APIGetVideoOutputGroups (
             AVAILABLE_VIDEO_OUTPUT_GROUPS* pVideo_output_groups)
{
    /* Variable to store return value */
    STATUS RetVal = ILLEGAL_PARAMETER;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : APIGetVideoOutputGroups", "START"));

    /* If there is no data to update, return ERROR */
    if (NULL != pVideo_output_groups)
    {
        SVMAR_GetVideoOutputGroups(pVideo_output_groups);
        RetVal = OK;
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : APIGetVideoOutputGroups", "Status : %d", RetVal));

    return RetVal;
}

/******************************************************************************
 * Function Name: APIMoveOutputVideoWindowXt
 *
 * Description   : This routine is similar to  APISetOutputVideoWindow. The extra
 *                      parameter is to control the speed of moving the window.  When
 *                      output windows are not enabled, this command's behaviour is
 *                      identical to APISetOutputVideoWindow.  When output windowing
 *                      is enabled the window is moved in N stepsto the specified
 *                      position and size.  Unlike the input window, the output window
 *                      parameters are specified in absolute values.
 *
 * param[in]  .        x - horizontal value of top left corner of output window in pixels
 *                      y - vertical value of top left corner of output window in pixels
 *                      width - width of output window in pixels
 *                      height - height of output window in pixels
 *                      steps - Number of steps (frames ) to execute the move.
 *
 * return     .       status
 *                     OK                - success
 *                     ILLEGAL_PARAMETER - invalid parameter passed
 *                     ERROR             - failure
 *
 ******************************************************************************/
STATUS APIMoveOutputVideoWindowXt (UBYTE video_output_group_id,
                     USHORT x, USHORT y, USHORT width, USHORT height,  USHORT steps )
{
    /* Variable to store return value */
    STATUS RetVal = OK;
    /* Local variable to traverse inside for loop */
    UBYTE PortIndex = 0;
    /* Local variable to store available ports */
    USHORT PortsConnected = 0;
    /* Local variable to store port number */
    UBYTE PortNo = 0;
    /* Local variable to store the return value */
    HDI_STATUS hdi_status = OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    if ((SD_VIDEO_OUTPUT_GROUP_ID != video_output_group_id) &&
         (HD_VIDEO_OUTPUT_GROUP_ID != video_output_group_id))
    {
        RetVal = ILLEGAL_PARAMETER;
        AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
        "AR : APIMoveOutputVideoWindowXt", "ERROR : Invalid parameter"));
    }/* end if */

    if(OK == RetVal)
    {
        SVMAR_StoreIOWindowParams(video_output_group_id,
                                  OUTPUT_WINDOW, x, y, width, height);

        /* get the ports capabilities */
        SVMAR_GetPortsCapability (video_output_group_id,&PortsConnected);


        /* Apply the display fromat settings to all the available ports */
        for (PortIndex = 0; PortIndex < MAX_AV_PORTS ; PortIndex++)
        {
            PortNo = (UBYTE)(1 << PortIndex);

            if (PortsConnected & PortNo)
            {
                 hdi_status = HDIMoveHDOutputVideoWindowXt(
                                      decoder, (AV_PORT)PortIndex,
                                       x, y, width, height,steps);

                if((FEATURE_NOT_SUPPORTED == hdi_status) &&
                                         (SD_VIDEO_OUTPUT_GROUP_ID == video_output_group_id))
                {
                    hdi_status = HDIMoveOutputVideoWindowXt (decoder,
                                      x, y, width, height, steps);
                    if(OK != hdi_status)
                    {
                        AR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "AR : APIMoveOutputVideoWindowXt",
                            "ERROR : HDI call failed"));
                    }/* end if */
                }/* end if */
            }/* end if */
        }/* end for loop */
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : APIMoveOutputVideoWindowXt", "END : Return Val : %d",RetVal));

    return RetVal;

}

#ifndef AR_BACKWARD_COMPATIBILITY
/*** CQ762707 ***/
/******************************************************************************
 * Function Name: ControlVideoPlane
 *
 *
 * Description    This routine allows to control whether the video plane
 *                is enabled or disabled. If the video plane is enabled
 *                then its contents should be used when the various image
 *                planes are combined to form the final image.
 *
 * Parameters .   video_plane_ctrl[in] - VIDEO_PLANE_ENABLE enables the video plane
 *                                       VIDEO_PLANE_DISABLE disables the video plane
 *                                       VIDEO_PLANE_FORCE_DISABLE forcibly disables the video plane
 *                                       VIDEO_PLANE_RESTORE restores video plane
 * return     .   status
 *                OK                - success
 *                NOT_OK            - failure
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS ControlVideoPlane(DEVICE_NO decoder, VIDEO_PLANE_CONTROL video_plane_ctrl)
{
    BOOLEAN video_plane_enabled = FALSE;
    HDI_STATUS hdi_status = OK;
    UBYTE err;

    OSSemPend(video_plane_ctrl_sem, 0, &err);

    switch(video_plane_ctrl)
    {
        case VIDEO_PLANE_ENABLE:
        video_plane_enabled = TRUE;
        break;

        case VIDEO_PLANE_DISABLE:
        case VIDEO_PLANE_FORCE_DISABLE:
        video_plane_enabled = FALSE;
        break;

        case VIDEO_PLANE_RESTORE:
        video_plane_enabled = f_video_plane_enabled;
        break;

        default: /*Lint fallthrough intentional*/
        hdi_status = NOT_OK;
        break;
    }

    AR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE," AR : ControlVideoPlane","Enabling video plane : %s", (video_plane_enabled==TRUE)?"TRUE":"FALSE"));

    if(hdi_status == OK)
    {
        hdi_status = HDIEnableVideoPlaneXt(decoder, video_plane_enabled);
    }

    if((hdi_status == OK)&&(video_plane_ctrl != VIDEO_PLANE_FORCE_DISABLE)
       &&(video_plane_ctrl != VIDEO_PLANE_RESTORE))
    {
        f_video_plane_enabled = video_plane_enabled;
    }

    OSSemPost(video_plane_ctrl_sem);

    return hdi_status;
}

/******************************************************************************
 * Function Name: APIEnableVideoPlane
 *
 *
 * Description          This routine allows the application to control whether the
 *                      video plane is enabled or disabled. If the video plane
 *                      is enabled then its contents should be used when the various
 *                      image planes are combined to form the final image.
 *
 * Parameters .        video_plane_enabled [in] - TRUE enables the video plane
 *                                                FALSE disables the video plane
 * return     .         status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/

STATUS APIEnableVideoPlane(BOOLEAN video_plane_enabled)
{
    STATUS RetVal = OK;
    HDI_STATUS hdi_status = OK;
    VIDEO_PLANE_CONTROL video_plane_ctrl;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : APIEnableVideoPlane ", "START"));


    if ((video_plane_enabled != TRUE) && (video_plane_enabled != FALSE))
    {
        RetVal = ILLEGAL_PARAMETER;
    }
    else
    {
        /*** CQ762707 ***/
        if(video_plane_enabled == TRUE)
        {
            video_plane_ctrl = VIDEO_PLANE_ENABLE;
        }
        else
        {
            video_plane_ctrl = VIDEO_PLANE_DISABLE;
        }
        hdi_status = ControlVideoPlane(decoder, video_plane_ctrl);
        if(hdi_status != OK)
        {
            RetVal = ERROR;
        }
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "AR : APIEnableVideoPlane ", "END : %d",RetVal));

    return RetVal;

}

/******************************************************************************
 * Function Name: APIGetVideoPlaneEnableStatus
 *
 *
 * Description          This routine allows the application to control whether the
 *                      video plane is enabled or disabled. If the video plane
 *                      is enabled then its contents should be used when the various
 *                      image planes are combined to form the final image.
 *
 * Parameters .        video_plane_enabled [out] - status of video plane to
 *                                                 be returned
 * return     .         status
 *                      OK                - success
 *
 ******************************************************************************/
STATUS APIGetVideoPlaneEnableStatus(BOOLEAN *video_plane_enabled)
{

    STATUS RetVal = ILLEGAL_PARAMETER;

    AR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                       "AR : APIGetVideoPlaneEnableStatus", "START"));

    if (NULL != video_plane_enabled)
    {
        *video_plane_enabled = f_video_plane_enabled;
        RetVal = OK;
    }

    AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "AR : APIGetVideoPlaneEnableStatus", "END : VideoPlane status : %d",f_video_plane_enabled));

    return RetVal;
}

/*****************************************************************************
*
* Function Name : APISetBackground
* Description   : Sets the colour of the background plane. This colour is
*                 stored and used when disabling the pillar/letter box bars.
*
* Arguments     : IN: colour_p - OSDYUVCOLOUR colour to set
* Modifies      : f_bg_plane_colour
* Returns       : OK
*                 ERROR
*                 ILLEGAL_PARAMETER
*
*****************************************************************************/
STATUS APISetBackground (OSDYUVCOLOUR *colour_p)
{
    STATUS RetVal = OK;
    YUV_COLOUR hdi_yuv_colour = {0};
    HDI_STATUS hdi_status = OK;
    DEVICE_NO decoder;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    decoder=GetDefaultContextDecoder();

    if (colour_p == NULL)
    {
        RetVal = ILLEGAL_PARAMETER;
    }
    else
    {
        hdi_yuv_colour.y = colour_p->y;
        hdi_yuv_colour.u = colour_p->u;
        hdi_yuv_colour.v = colour_p->v;
        hdi_status = HDISetBackgroundXt(decoder, &hdi_yuv_colour);
        if(OK != hdi_status)
        {
            AR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "AR : APISetBackground", "HDI Set Back Ground failed"));
        }

    }
    return RetVal;
}

#else

/**************************** DEPRECATED APIS *********************************/

/* As a part of refactoring aspect ratio , these are the API's to be deprecated */

/******************************************************************************
*
*
*  Function Name    : APISetDisplayMode
*  Description      : used to define how video should be displayed when aspect
*                     ratio does not match with display device.
*  Parameters       : display_mode - defines how to format content on display
*  Changes          : none
*  Returns          : OK
*                     ERROR
*                     ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APISetDisplayMode (DISPLAY_MODE display_mode)
{
    HDI_STATUS status = OK;
#ifdef ENABLE_CENTER_CUT_MODE
    VIDEO_STATUS video_status;
#endif /*ENABLE_CENTER_CUT_MODE*/
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetDisplayMode", "Called by task=%03lu", CORE_GET_TASK_ID));

    /* This check is for error handling. If WSS is set, don't set display mode */
    if (IsWideScreenSignalingEnabled() == FALSE)
    {
#ifdef ENABLE_CENTER_CUT_MODE
        /* setting input window with full screen */
        status = HDISetHDInputVideoWindowXt(decoder, SD, 0, 0, FULL_WIDTH, FULL_HEIGHT);
#endif /*ENABLE_CENTER_CUT_MODE*/

        if (f_current_display_mode != display_mode)
        {
            switch (display_mode)
            {
                case PILLARBOX:
                    status = HDIEnablePillarBoxModeXt(decoder, TRUE);
                    break;

                case LETTERBOX:
                    status = HDIEnableLetterboxModeXt(decoder, TRUE);
                    break;

                case HORIZ_EXPANSION:
                    status = HDIEnablePillarBoxModeXt (decoder, FALSE);
                    status |= HDISetManualPanXt(decoder, 50);
                    status |= HDIEnableManualPanningXt(decoder, FALSE);
                    break;

                case HORIZ_COMPRESSION:
                    status = HDIEnableLetterboxModeXt(decoder, FALSE);
                    status |= HDISetManualPanXt(decoder, 50);
                    status |= HDIEnableManualPanningXt(decoder, FALSE);
                    break;

                case HORIZ_PAN_SCAN:
                    status = HDIEnableLetterboxModeXt(decoder, FALSE);
                    status |= HDISetManualPanXt(decoder, 50);
                    status |= HDIEnableManualPanningXt(decoder, TRUE);
                    break;

                case VERT_PAN_SCAN:
                    status = HDIEnablePillarBoxModeXt (decoder, FALSE);
                    status |= HDISetManualPanXt(decoder, 50);
                    status |= HDIEnableManualPanningXt(decoder, TRUE);
                    break;

#ifdef ENABLE_CENTER_CUT_MODE
                case CENTER_CUT_MODE:
                    /* This condition check is added for not to apply center cut mode
                     * in pig window through TV settings as per Astro requirement.
                     * if GFX_IsVideoOutputWindowEnabled() is FALSE, Video is in Full Screen,
                     * if its TRUE, Video is in pig window.
                     */
                    if (GFX_IsVideoOutputWindowEnabled() == FALSE)
                    {
                        /* get current status of video decoder (video is 16:9 or 4:3) */
                        status = HDIGetVideoStatusXt(decoder, &video_status);

                        /* applying center cut mode on user setting, only if source video is 16:9 */
                        if (video_status.pel_aspect_ratio == AR16_9)
                        {
                            /* center cut mode applied */
                            EnableCenterCutMode(decoder);
                        }
                    }
                    break;
#endif /*ENABLE_CENTER_CUT_MODE*/

                default:
                    status = HDIEnableLetterboxModeXt(decoder, FALSE);
                    status |= HDIEnablePillarBoxModeXt(decoder, FALSE);
                    break;
            }
            f_current_display_mode = display_mode;
        }
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetDisplayMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*****************************************************************
*
*
*  Function Name    : APIGetDisplayMode
*  Description      : Used to get the curent display mode settings
*  Parameters       : *display_mode - current display mode settings
*  Changes          : *display_mode
*  Returns          : OK
*                     ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APIGetDisplayMode (DISPLAY_MODE *display_mode)
{
    STATUS  status  = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDisplayMode", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (display_mode != NULL)
    {
        *display_mode = f_current_display_mode;
        status  = OK;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDisplayMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

#endif /* AR_BACKWARD_COMPATIBILITY */

/*******************************************************************************
 *
 * Function Name :  APISelectAndStoreOverrideLanguage
 * Description   :  The API can be used to enable/disable a service to
 *                  override a particular language.
 *                  1. During enable, the API has 2-step action:
 *                  a. To override the current decoding audio/subtitle with
 *                  requested one.
 *                  b. To remember the overridden language for this particular
 *                  service for future use when we tune back to same service.
 *
 *                  2. During disable, Application calls the API with override
 *                  selection as none. COMPONENT_OVERRIDE_SELECTION_NONE option
 *                  within the structure COMPONENT_OVERRIDE_SELECTION_INFO
 *                  can be used for this purpose.
 *
 * Parameters    :  xconnection        required xconnection value
 *               :  serv_lang_pref     pointer to structure with service reference
 *                                     & the ISO language code.
 *
 * Changes       :
 * Returns       :  OK                 successful set of audio language.
 *                  ILLEGAL_PARAMETER  when the parameter is wrong
 *                  ILLEAGAL_FEATURE   if the feature is not supported
 *
 ******************************************************************************/
STATUS APISelectAndStoreOverrideLanguage( XCONNECTION xconnection,
                                          SERVICE_OVERRIDE_LANGAUGE_PREFERENCE *serv_lang_pref,
                                          COMPONENT_OVERRIDE_SELECTION_INFO *info )
{
    STATUS status = ILLEGAL_FEATURE;

#if defined (CACHE_OVERRIDE_LANGAUGE_PER_SERVICE) || defined (FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE)

    ISO639 language_to_store = { { 0, 0, 0 } };
    LANG_PREF preference = DEFAULT_LANG;
    STATUS xconn_status = NOT_OK;
    XCONNTYPE xconn_type;
    COMPONENT_OVERRIDE_TYPE override_type = { 0 };
    SUBTITLE_INFO subtitle_info = {STANDARD_NONE, SUBTITLE_TYPE_NONE};

    if ( ( info != NULL ) &&
         ( serv_lang_pref != NULL ) )
    {
        API_SERVMON_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APISelectAndStoreOverrideLanguage",
                          "[%d %d %d] lang:%c%c%c; comp:%d; override_sel_type:%d",
                          serv_lang_pref->service_ref.service_id,
                          serv_lang_pref->service_ref.transport_stream_id,
                          serv_lang_pref->service_ref.original_network_id,
                          serv_lang_pref->override_lang.lang[0],
                          serv_lang_pref->override_lang.lang[1],
                          serv_lang_pref->override_lang.lang[2],
                          info->comp_type, info->comp_override_sel_type ));

        xconn_status = XCGetXconnType(xconnection, &xconn_type);

        if ( info->comp_override_sel_type != COMPONENT_OVERRIDE_SELECTION_NONE )
        {
            /* If the override selection is not NONE, this is a enable case. */
            if ( info->comp_type == CT_AUDIO )
            {
                status = APISelectOverrideLanguage(&(serv_lang_pref->override_lang), info);

                if ( LanguageEquivalent(&(serv_lang_pref->override_lang), &NO_LANGUAGE ) == FALSE )
                {
                    language_to_store = serv_lang_pref->override_lang;
                }
                else
                {
                    (void)XCGetAudioLang(xconnection, &preference, &language_to_store);
                }

                (void)XCGetAudioType( xconnection, ((USHORT*)((void*)&(override_type.audio_type))) );
            }
            else if ( info->comp_type == CT_SUBTITLES )
            {
                status = APISetSubtitlePreferenceLanguage(OVERRIDE_LANG, &(serv_lang_pref->override_lang) );
                language_to_store = serv_lang_pref->override_lang;
            }
            else
            {
                status = ILLEGAL_PARAMETER;
            }
        }
        else
        {
            /* This means Application wants to remove the overriding for the given
             * service for the particular component. so Assume status OK. */
            status = OK;
        }

        if ( ( status == OK ) && ( xconn_status == OK ) && ( xconn_type != XCONNTYPE_PLAYBACK ) )
        {
            /* This means either the override, if requested, is successful
             * or application has asked to remove the override(above else case).
             * So store the language for the given service. */
#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
            status = SetOverrideDataForService( info->comp_type,
                                                &(serv_lang_pref->service_ref),
                                                &override_type,
                                                &language_to_store,
                                                &subtitle_info
                                              );
#else /* FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE */
            if( info->comp_type == CT_AUDIO )
            {
                status = SetOverrideAudioDataForService( &(serv_lang_pref->service_ref),
                                                    &override_type,
                                                    &language_to_store);
            }
#endif
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#endif

    API_SERVMON_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APISelectAndStoreOverrideLanguage",
                              "Exit status:%d", status ));

    return ( status );
}

/*******************************************************************************
*
* Function Name :  APIResetAllOverridenLanguages
* Description   :  If FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE is enabled,
*                  delete the stored preference for all services and reset the RAM cache.
*Parameters    :  None
*
* Changes       :
* Returns       :  OK                 successful set of audio language.
*                  ILLEAGAL_FEATURE   if the feature is not supported
*
******************************************************************************/
STATUS APIResetAllOverridenLanguages(void)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE
    status =  ResetOverrideAudioDataInFlash();
#endif
    return status;
}

/*** CQ855711 ***/
/*******************************************************************************
 *
 *  Function Name : APISetNumberOfTuners
 *  Description   : This API is used to set number of tuners for particular
 *                  frontend type. Need to be called at the bootup before
 *                  initiating any xconnection related operation in degraded
 *                  mode(at present).
 *
 * Parameters    :  frontend_type - Type of Frontend.
 *                  num_of_tuners - Total number of tuner to be set.
 *
 * Changes       :
 * Returns       :  OK - successful call
 *                  ILLEGAL_PARAMETER - If number of tuners passed is equal to
 *                                      0 or greater total frontends present or
 *                                      Invalid frontend type is passed.
 ******************************************************************************/
STATUS APISetNumberOfTuners(FRONTEND_TYPE frontend_type, UBYTE num_of_tuners)
{
    STATUS status = OK;
    PRODUCER_DEV_TYPE  prod_type;
#ifndef ENABLE_USB_FRONTEND_SUPPORT
    UBYTE num_of_driver_tuners;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetNumberOfTuners", "Called by task=%03lu frontend_type %lu num_of_tuners %d",
                        CORE_GET_TASK_ID, frontend_type, num_of_tuners));

    if(num_of_tuners == 0)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        if(OK == ConvertApiFrontEndTypeToCoreType(&prod_type,frontend_type))
        {
#ifndef ENABLE_USB_FRONTEND_SUPPORT /* CQ01301110 : for external tuner support, dont restrict the API as the tuner can be attached at any time*/
        /* CQ ULive01254225 Allow Engine to dynamically configure the number of tuners set with CORE*/
            num_of_driver_tuners = XCGetNumberOfFrontendsSetByDriver(prod_type);

            if (num_of_tuners > num_of_driver_tuners)
            {
                     status = ILLEGAL_PARAMETER;
            }
            else
#endif
            {
            (void)XCSetCoreNumberofTuners(prod_type, num_of_tuners);

            }
        }
        else
        {
            status = ILLEGAL_PARAMETER;
        }
     }

   API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetNumberOfTuners", "Called by task=%03lu Status = 0x%X",
                        CORE_GET_TASK_ID, status));

    return(status);
}

/*CQ01301110*/
/*******************************************************************************
*
 *  Function Name : APIGetNumberOfTuners
 *  Description   : This API is used to get number of active and total tuners for particular
 *                  frontend type.
 *
 * Parameters    :  IN  : frontend_type - Type of Frontend.
 *                         OUT : num_of_tuners -  number of tuners set by APISetNumberOfTuners. If not set
 *                                                   by the API, will return total number of tuners..
 *                         OUT :total_num_tuners - total number of tuners of frontend type.
 *
 * Returns       :  OK - successful call
 *                  ILLEGAL_PARAMETER  null pointer input or invalid frontend type.
 *
 ******************************************************************************/
STATUS APIGetNumberOfTuners(FRONTEND_TYPE frontend_type, UBYTE *num_active_tuners , UBYTE *total_num_tuners  )
{
    STATUS status = OK;
    PRODUCER_DEV_TYPE  prod_type;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetNumberOfTuners", "Called by task=%03lu frontend_type %lu ",
                        CORE_GET_TASK_ID, frontend_type));

    if((INVALID_FRONTEND == frontend_type) ||(num_active_tuners == NULL) || (total_num_tuners == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = ConvertApiFrontEndTypeToCoreType(&prod_type,frontend_type);
        XCGetNumberOfTuners(prod_type, num_active_tuners, total_num_tuners);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetNumberOfTuners", "Called by task=%03lu Status = 0x%X",
                        CORE_GET_TASK_ID, status));

    return(status);
}

/* CQ 884558 */
/*******************************************************************************
 *
 * Function Name :  APIGetServiceStatusInfo
 * Description   :  This API is used to get the reasons for service
 *                  unavailable status
 *
 * Parameters    :  in -  xconnection : xconnection number
 *                  in -  service status which we posted to engine.
 *                  out - serv_status_info - will be updated with reasons
 *                        for the service  unavailable status
 *
 * \return       :  OK - Success
 *                  ILLEGAL PARAMETER -  1) If NULL Pointer is passed
 *                                       2) If invalid status is passed other
 *                                          than status SS_SERVICE_UNAVAILABLE
 *                                       3) If xconnection is invalid
 *
 ******************************************************************************/

STATUS APIGetServiceStatusInfo(XCONNECTION xconnection,
                                SERVICE_STATUS service_status,
                                SERVICE_STATUS_ADDITIONAL_INFO *service_status_info)
{
    STATUS ret_status = ILLEGAL_PARAMETER;
    CORE_CONNECTION *pcc = NULL;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "APIGetServiceStatusInfo", "xconn: %d service status : %d", xconnection, service_status));

    /* Validate input parameters */
    if ((NULL != service_status_info) && (OK == XCGetCoreConnection(xconnection, &pcc)))
    {
        /* Later this can be extended to other service status, so going with switch case */
        switch(service_status)
        {
            /* if the status is only SS_SERVICE_UNAVAILABLE return OK */
            case SS_SERVICE_UNAVAILABLE:
            {
                service_status_info->serv_status_info.serv_unavailable_info.reason = \
                   pcc->service_state.serv_status_additional_info.serv_status_info.serv_unavailable_info.reason;
                ret_status = OK;
            }
            break;

            /* ULive01267003 */
            /* if the status is only SS_AWAITING_SIGNAL_LOCK update reason & return OK */
            case SS_AWAITING_SIGNAL_LOCK:
            {
                service_status_info->serv_status_info.service_awaiting_lock_info.reason = \
                   pcc->service_state.serv_status_additional_info.serv_status_info.service_awaiting_lock_info.reason;
                ret_status = OK;
            }
            break;


            case SS_NO_SIGNAL_LOCK:
            {
                service_status_info->serv_status_info.service_tune_failed_info.tune_failed_reason = \
                   pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason;
                ret_status = OK;
            }
            break;
            default:
                break;

        } /* end switch */

    }/* end if */

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "APIGetServiceStatusInfo", "Called by task=%03lu return status : 0x%x", CORE_GET_TASK_ID,ret_status));

    return ret_status;
}


/*******************************************************************************
 *
 * Function Name :  APISelectOverrideLanguageInAdvance
 *
 * Description   :  1) This API is used by the Application to call the Core for storing
 *                  the override languageof a specified component type. Till now we
 *                  are remembering preference language in core and overridden language
 *                  in EPG engine. So in Review buffer playback, Component PID will be
 *                  selected initially with preference settings in Core and then second
 *                  time with override language.
 *
 *                  2) From now, while destroying Xconnection EPG Engine has to call this
 *                  API with overriden information. Where core will store this overriden
 *                  information which is used by next decoder Xconnection.
 *
 * Parameters    :  in -  xconnection : xconnection number
 *                  in -  info : component override selection info
 *                               for which the language should be set
 *                  in - language : overridden language for the specified
 *                                  component
 *                  in - next_xconn_type : upcoming Xconnection type
 *
 * Return        :  OK - Success
 *                  ILLEGAL PARAMETER - One or more parameters is erroneous.
 *
 ******************************************************************************/
STATUS APISelectOverrideLanguageInAdvance(XCONNECTION xconnection, COMPONENT_OVERRIDE_SELECTION_INFO *info, ISO639 *language, XCONNTYPE next_xconn_type)
{
    STATUS    status = ILLEGAL_PARAMETER;
    SUBTITLE_INFO subtitle_info = {STANDARD_NONE, SUBTITLE_TYPE_NONE};

    /* While API was introduced, we used xconnection for validation check, but for
    CQ981890 it is not required. So we are not using the parameter xconnection as of
    now in API and is kept for future reference */

    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISelectOverrideLanguageInAdvance",
                     "xconn: %d, next_xconn_type: %d",xconnection,next_xconn_type));

    if((XCONNTYPE_LIVE_VIEWING == next_xconn_type) ||
       (XCONNTYPE_PLAYBACK == next_xconn_type) ||
       (XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE == next_xconn_type))
    {
        if((NULL != language) && (NULL != info))
        {
            API_SERVMON_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APISelectOverrideLanguageInAdvance",
                            " lang:%c%c%c; comp:%d; override_sel_type:%d",
                            language->lang[0],
                            language->lang[1],
                            language->lang[2],
                            info->comp_type, info->comp_override_sel_type ));
            status = StoreAdvanceOverrideLanguage(language, info, &subtitle_info, next_xconn_type);
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISelectOverrideLanguageInAdvance",
                     "Return_Status: %d",status));

    return status;
}


/*******************************************************************************
 *
 * Function Name :  APISelectOverrideLanguageInAdvanceEx
 *
 * Description   :  1) This API is used by the Application to call the Core for storing
 *                  the override languageof a specified component type. Till now we
 *                  are remembering preference language in core and overridden language
 *                  in EPG engine. So in Review buffer playback, Component PID will be
 *                  selected initially with preference settings in Core and then second
 *                  time with override language.
 *
 *                  2) From now, while destroying Xconnection EPG Engine has to call this
 *                  API with overriden information. Where core will store this overriden
 *                  information which is used by next decoder Xconnection.
 *
 * Parameters    :  in -  xconnection : xconnection number
 *                  in -  info : component override selection info
 *                               for which the language should be set
 *                  in - language : overridden language for the specified
 *                                  component
 *                  in - subtitle_info : subtitle standard and subtitle type
 *                  in - next_xconn_type : upcoming Xconnection type
 *
 * Return        :  OK - Success
 *                  ILLEGAL PARAMETER - One or more parameters is erroneous.
 *
 ******************************************************************************/
STATUS APISelectOverrideLanguageInAdvanceEx( XCONNECTION xconnection,
                                                      COMPONENT_OVERRIDE_SELECTION_INFO *info,
                                                      ISO639 *language,
                                                      SUBTITLE_INFO * subtitle_info,
                                                      XCONNTYPE next_xconn_type
                                                    )
{
    STATUS    status = ILLEGAL_PARAMETER;
    /*
         * While API was introduced, we used xconnection for validation
         * check, but for CQ981890 it is not required. So we are not
         * using the parameter xconnection as of now in API and is kept
         * for future reference
    */

    if( (NULL == language) || (NULL == info) )
    {
        /* ILLEGAL_PARAMETER */
        return status;
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_ENTRY, INS_FILE_LINE,       \
                       "APISelectOverrideLanguageInAdvance",     \
                       "xconn: %d, next_xconn_type: %d",         \
                       xconnection,next_xconn_type               \
                    ));

    if( (XCONNTYPE_LIVE_VIEWING == next_xconn_type) ||
        (XCONNTYPE_PLAYBACK     == next_xconn_type) ||
        (XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE     == next_xconn_type) ||
        (XCONNTYPE_NETWORK_FILE_PLAYBACK == next_xconn_type)
      )
    {
        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,                \
                          "APISelectOverrideLanguageInAdvance",             \
                          " lang:%c%c%c; comp:%d; override_sel_type:%d",    \
                          language->lang[0],                                \
                          language->lang[1],                                \
                          language->lang[2],                                \
                          info->comp_type, info->comp_override_sel_type     \
                       ));

        status = StoreAdvanceOverrideLanguage( language,
                                               info,
                                               subtitle_info,
                                               next_xconn_type
                                             );
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_ENTRY, INS_FILE_LINE,    \
                       "APISelectOverrideLanguageInAdvance",  \
                       "Return_Status: %d",status             \
                    ));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APIGetDeviceInfoByXconnection
 *  Description   : Gets the device info based on input xconnection and device
 *                  type such as tuner.
 *                   1. Tuner device number is returned for requested tuner.
 *
 *  Parameters    : IN: Xconnection
 *                  IN: device_type
 *                : OUT: device_info  Requested info queried based on device type.
 *
 *  Returns       : STATUS:
 *                : ILLEGAL_PARAMETER :- If Null pointer input or
 *                                       invalid xconnection or
 *                                       invalid device type is given.
 *                : OK : If required device info can be obtained.
 *
 ******************************************************************************/
STATUS APIGetDeviceInfoByXconnection(XCONNECTION xconnection, API_DEVICE_TYPE device_type, API_DEVICE_INFO *device_info)
{
    STATUS status = ILLEGAL_PARAMETER;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeviceInfo", "Called by task=%03lu, xconn %u, device type %u",
                                        CORE_GET_TASK_ID, xconnection, device_type));

    if((XCONNECTION_INVALID != xconnection) && (NULL != device_info))
    {
        switch (device_type)
        {
            case DEVICE_TUNER:
                if(NULL != device_info->tuner_info)
                {
                    (void)XCGetLock();

                    device_info->tuner_info->tuner_device_num = GetFrontEndID(xconnection);
                    status = OK;
#ifdef CDI
                    status = GetTunerInfoByXconn(xconnection, &device_info->tuner_info->tuner_type,
                                                &device_info->tuner_info->tuner_sub_type);
#endif

                    (void)XCFreeLock();
                }
                else
                {
                    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetDeviceInfo", "tuner_device_num NULL."));
                }
                break;

            /* Application can query for info regarding other xconnection related devices in future.  */
            default:
                API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetDeviceInfo", "Incorrect device type."));
                break;
        }
    }
    else
    {
        API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetDeviceInfo", "Incorrect input parameter."));
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeviceInfo", "Called by task=%03lu return status = 0x%X ", CORE_GET_TASK_ID, status));
    return (status);
}

/*******************************************************************************
 *
 * Function Name :  APIGetRestartCatchupCapabilities
 *
 * Description   :  1) This API will be used to get restart-tv capabilities, for input event or service.
 *
 * Parameters    :  in -  req_type :Type of request, request can be any one of,
                              RESTART_SERVICE_AVAILABILITY
 *                             RESTART_EVENT_AVAILABILITY,
 *                             CATCH_UP_AVAILABLITY,
 *                             RESTART_SERVICE_URL,
 *                              RESTART_EVENT_URL
 *
 *                          in -  req_obj : It can be a dvb event reference or service reference
 *
 *                          in - resp_obj : If the request type is,
 *                            1.    RESTART_SERVICE_AVAILABILITY, then the response contains,
 *                            availability field and url length and
 *                            window depth
 *                            2.  RESTART_EVENT_AVAILABILITY, then the response contains,
 *                            availability field and url length
 *                            3.  CATCH_UP_AVAILABLITY Meant for future usage
 *                            4.  RESTART_SERVICE_URL,response contains url
 *                            5.  RESTART_EVENT_URL , response contains url
 *
 * Return        :  OK - Success
 *                  ILLEGAL PARAMETER - One or more parameters is erroneous.
 *
 ******************************************************************************/
#if 0
STATUS APIGetRestartCatchupCapabilities(RESTART_CATCHUP_PROPERTY req_type, void* req_obj, void* resp_obj)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

    return ret_status;
}
#endif



/*******************************************************************************
 *
 * Function Name :  APIGetRestartCatchupCapabilities
 * Description   :
 *
 * Parameters    :
 *
 * \return       :
 *
 ******************************************************************************/
STATUS APIGetRestartCatchupCapabilities(RESTART_CATCHUP_PROPERTY req_type, void* req_obj, void* resp_obj)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

    if((NULL != resp_obj) && (NULL != req_obj))
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)

        CAL_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "APIGetRestartCatchupCapabilities",
                  ""));

        ret_status = Cal_GetRestartCatchupCapabilities(req_type, req_obj, resp_obj);
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
    }

    return ret_status;
}


/******************************************************************************
 * Function: APISetNWFPlbDeliveryParameters
 ******************************************************************************/
 /*!
 *
 * \brief       This function has to be called by the Application to register
 *              delivery parameters for IP related features and Cable VOD.
 *
 * \param[in]   service_ref - #SERVICE_REF of the service that has to be registered.
 * \param[in]   delivery_params - #IP_DELIVERY_DESC_EX - The actual tuning parameters.
 *
 * \param[out]
 *
 * \return      #OK                - Success Scenario
 *              #ERROR             - When registration fails for some reason
 *              #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *
 ******************************************************************************/
STATUS APISetNWFPlbDeliveryParameters(
            SERVICE_REF *service_ref,
            IP_DELIVERY_DESC_EX *delivery_params )
{
    STATUS status = ILLEGAL_FEATURE;
    UBYTE err = OS_TIMEOUT;

    do
    {
        if ( ( service_ref == NULL ) || ( delivery_params == NULL ) )
        {
            status = ILLEGAL_PARAMETER;
            break;
        }

        switch ( delivery_params->del_type )
        {
            case HTTP_TS_PLAYBACK:
            case HTTP_NONTS_PLAYBACK:
            case HTTP_NONTS_PLAYBACK_SECURE:
            case HTTP_ABR_PLAYBACK:
            case HTTP_ABR_VOD_PLAYBACK:
            case IP_UDP_PLAYBACK:
                  /*ULive01728230*/
                NWF_LIST_SEM_PEND(err);

                if (OS_NO_ERR == err)
                {
                    if ( SetNwfDeliveryParams( service_ref, delivery_params) == OK )
                    {
                        status = OK;
                    }
                    else
                    {
                        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APISetNetworkFilePlaybackDeliveryParameters",
                                           "Else Case Return ERRROR" ));
                        status = ERROR;
                    }

                    NWF_LIST_SEM_POST();
                }

                break;

            case IP_MULTICAST_PLAYBACK:
                 delivery_params->delivery_prop.cable_plbk_property.tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
                 XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APISetNWFPlbDeliveryParameters",
                                   "Del Type:%d", delivery_params->del_type ));
                  /*ULive01728230*/
                 NWF_LIST_SEM_PEND(err);

                 if (OS_NO_ERR == err)
                 {
                     if ( SetNwfDeliveryParams( service_ref, delivery_params) == OK )
                     {
                         status = OK;
                     }
                     else
                     {
                         XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APISetNWFPlbDeliveryParameters",
                                           "Else Case Return ERRROR" ));
                         status = ERROR;
                     }

                     NWF_LIST_SEM_POST();
                 }

                 break;

            case CABLE_PLAYBACK:
                delivery_params->delivery_prop.cable_plbk_property.tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APISetNWFPlbDeliveryParameters",
                                   "Del Type:%d", delivery_params->del_type ));
                 /*ULive01728230*/
                NWF_LIST_SEM_PEND(err);

                if (OS_NO_ERR == err)
                {
                    if ( SetNwfDeliveryParams( service_ref, delivery_params) == OK )
                    {
                        status = OK;
                    }
                    else
                    {
                        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APISetNWFPlbDeliveryParameters",
                                           "ERRROR-Unable To set params" ));
                        status = ERROR;
                    }

                    NWF_LIST_SEM_POST();
                }

                break;

            default:
                status = ILLEGAL_PARAMETER;
                break;


        }
    } while ( 0 );

    return ( status );
}

/******************************************************************************
 * Function: APIClearNWFPlbDeliveryParameters
 ******************************************************************************/
 /*!
 *
 * \brief      This API has to be called by Application the data that was
 *             registered via #APISetNWFPlbDeliveryParameters.
 *
 * \param[in]  service_ref - #SERVICE_REF that was registered.
 *
 * \prama[out] None.
 *
 * \return     #OK                - The registration is successfully cleared.
 *             #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *             #ERROR             - When clearing the params fails for some reason
 *
 ******************************************************************************/
STATUS APIClearNWFPlbDeliveryParameters ( SERVICE_REF *service_ref )
{
    STATUS status = ILLEGAL_FEATURE;
    UBYTE err = OS_TIMEOUT;

    do
    {
        if ( service_ref == NULL )
        {
            status = ILLEGAL_PARAMETER;
            break;
        }
        /*ULive01728230*/
        NWF_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            if ( ClearNwfDeliveryParams( service_ref ) == OK )
            {
                status = OK;
            }
            else
            {
                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "APIClearNWFPlbDeliveryParameters",
                                   "ERRROR to clear params" ));
                status = ERROR;
            }

            NWF_LIST_SEM_POST();
        }

    } while ( 0 );

    return ( status );
}

/* ULive01121467 */
/******************************************************************
*
*  Function Name : GetCurrentDefaultFreezeFrameMode
*  Description   : Used to get the curent default freeze frame mode
*  Parameters    :
*  Changes       :
*  Returns       : curent default freeze frame mode
*
*
******************************************************************************/
VIDEO_STOP_MODES GetCurrentDefaultFreezeFrameMode(void)
{
    return(f_default_video_stop_mode);
}

/********************************************************************************************************
 *  Function Name : APIWifiGetParam
 ********************************************************************************************************/
/*!
 * \brief     This API is used to get the Wifi info.
 *            This API is used to Get the device capabilities, Get scan result numbers, Get scan results,
 *            Get AP info, Get WPS Credentials and Generated WPS device PWD
 *            This is a synchronous API
 *
 * \param[in] - UBYTE               device_number
 * \param[in] - WIFI_GET_PARAM_TYPE get_param_type
 * \param[in/out] - WIFI_GET_PARAM *get_param
 * \return     #OK                - Parameter retrieval is successful
 *             #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *             #ERROR             - When retrieving the params it fails for some reason
 *
 ********************************************************************************************************/
STATUS APIWifiGetParam(UBYTE device_number, WIFI_GET_PARAM_TYPE get_param_type, WIFI_GET_PARAM *get_param)
{
    STATUS status = STATUS_NOT_HANDLED;
#ifdef ENABLE_WIFI_SUPPORT
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIWifiGetParam",
        "Enter : Called by task=%03lu", CORE_GET_TASK_ID));

    status = WifiGetParam(device_number, get_param_type, get_param);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIWifiGetParam",
        "Exit : Called by task=%03lu Status : %d", status, CORE_GET_TASK_ID));
#else
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIWifiGetParam",
        "Not supported", CORE_GET_TASK_ID));
#endif
    return (status);
}

/************************************************************************************
 *  Function Name : APIWifiSetParam
 ************************************************************************************/
/*!
 * \brief     This API is used to Set the Wifi info.
 *            This API is used to set Wifi Power Mode and to configure the interface.
 *            This is a synchronous API
 * \param[in]  - UBYTE               device_number.
 * \param[in]  - WIFI_SET_PARAM_TYPE set_param_type
 * \param[in]  - WIFI_SET_PARAM *set_param
 * \param[out] - none
 * \return     #OK                - Parameter configuration is successful
 *             #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *             #ERROR             - When configuring the params it fails for some reason
 *
 ************************************************************************************/
STATUS APIWifiSetParam(UBYTE device_number, WIFI_SET_PARAM_TYPE set_param_type, WIFI_SET_PARAM *set_param)
{
    STATUS status = ILLEGAL_PARAMETER;
#ifdef ENABLE_WIFI_SUPPORT
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIWifiSetParam",
        "Enter : Called by task=%03lu", CORE_GET_TASK_ID));

    status = WifiSetParam(device_number, set_param_type, set_param);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIWifiSetParam",
        "Exit : Called by task=%03lu Status : %d", status, CORE_GET_TASK_ID));
#else
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIWifiSetParam",
        "Not supported", CORE_GET_TASK_ID));
#endif
    return (status);
}

/********************************************************************************************************
 *  Function Name : APIWifiPerformOperation
 ********************************************************************************************************/
/*!
 * \brief     This API is used to Perform different operations. This API is used to Perform start scanning,
 *            abort scanning, connect to AP, disconnect to AP,initiate WPS registration and cancel WPS registration.
 *            CANCEL_SCAN, DISCONNECT and CANCEL_WPS_REGISTRATION are synchronous operations
 *            START_SCAN, CONNECT and START_WPS_REGISTRATION are asynchronous operations
 *            START_SCAN operation give EV_WIFI_DEVICE_SCAN_STATUS with status of SCAN_COMPLETED or SCAN_TIMEOUT
 *            CONNECT operation give EV_WIFI_AP_CONNECTION_STATUS with status of
 *            CONNECT_ESTABLISHED or CONNECT_DROPPED or CONNECT_TIMEOUT
 *            START_WPS_REGISTRATION operation give EV_WIFI_WPS_REGISTRATION_STATUS with status of
 *            REGISTRATION_SUCCESS or REGISTRATION_FAILED or PBC_SESSIONS_DETECTED or INVALID_PIN or REGISTRATION_TIMEOUT
 *
 * \param[in]  - UBYTE .............. device_number
 * \param[in]  - WIFI_OPERATION_TYPE  operation_type
 * \param[in]  - WIFI_OPERATION_PARAM *operation_param
 * \param[out] - none
 * \return     #OK                - Initiation of operation is successful
 *             #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *             #ERROR             - When initiating the operation it fails for some reason
 *
 *******************************************************************************************************/
STATUS APIWifiPerformOperation(UBYTE device_number, WIFI_OPERATION_TYPE operation_type, WIFI_OPERATION_PARAM *operation_param)
{
    STATUS status = ILLEGAL_PARAMETER;
#ifdef ENABLE_WIFI_SUPPORT
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIWifiPerformOperation",
        "Enter : Called by task=%03lu", CORE_GET_TASK_ID));

    status = WifiPerformOperation(device_number, operation_type, operation_param);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIWifiPerformOperation",
        "Exit : Called by task=%03lu Status : %d", status, CORE_GET_TASK_ID));
#else
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIWifiPerformOperation",
        "Not supported", CORE_GET_TASK_ID));
#endif
    return (status);
}

/******************************************************************************
 * Function: APIConfigureSoundMixWeightWithAudioDecoder
 ******************************************************************************/
 /*!
 *
 * \brief       This API is used to configure the mixing weights of audio decoder
 *              output and PCM player output run time at the audio mixer level.
 *
 * \param[in]   API_SOUND_DEVICE_CONFIG sound_device_config -  sound_device_config
 *              structure which contains sound device number and Weight of the sound
 *              device output to be heard.The valid range is 0 to 100.
 *
 *
 * \return     OK - Success
 *             NOT_OK - Execution Failure
 *             ILLEGAL_PARAMETER - Parameter check failure
 *             ILLEGAL_FEATURE - If karaoke application is not supported
 *              & for hdi boxes
 *             Note: API returns the above values as returned by HDISHIM calls
 *
 ******************************************************************************/
STATUS APIConfigureSoundMixWeightWithAudioDecoder(API_SOUND_DEVICE_CONFIG sound_device_config )
{
    STATUS status = ILLEGAL_FEATURE;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder(); /* This will be presently for main decoder */
#ifdef CDI
    PCMPLAYER_DESC pcmplayer_list = {0};

    pcmplayer_list.device_no = sound_device_config.device_no;
    pcmplayer_list.pcmPlayerWeight = sound_device_config.sound_device_weight;
    /* Main context decoder is the audio decoder no. */
    status = ConvertHDIAPIStatus(STAT_USRIO, HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(decoder, pcmplayer_list));
#endif

    return (status);
}

/******************************************************************************
 * Function: APIEnableSoundMixing
 ******************************************************************************/
 /*!
 *
 * \brief       This API is used to start /stop processing the incoming audio from
 *              sound device and mixing it with the audio from audio decoder at the
 *              audio mixer level.
 *
 * \param[in]   DEVIC_NO device_num - Device Number of sound device
 * \param[in]   BOOLEAN enable - If TRUE, start sound mixing
 *              If FALSE , stop sound mixing
 *
 * \return      OK - Execution succeeded.
 *              NOT_OK - Execution Failure
 *              PARAMETER_ERROR - Invalid Parameter
 *              ILLEGAL_FEATURE - If karaoke application is not supported
 *              & for hdi boxes
 *              Note: API returns the above values as returned by HDISHIM calls
 *
 ******************************************************************************/
STATUS APIEnableSoundMixing (DEVICE_NO device_num, BOOLEAN enable )
{
    STATUS status = ILLEGAL_FEATURE;

#ifdef CDI
    status = ConvertHDIAPIStatus(STAT_USRIO, HDISHIM_EnablePCMMixing(device_num ,enable));
#endif
    return (status);
}

/******************************************************************************
 * Function: APISetSoundDeviceSilenceThreshold
 ******************************************************************************/
 /*!
 *
 * \brief       This API is used to to configure the silence threshold
 *              for the sound device
 *
 * \param[in]   DEVIC_NO device_num - Device Number of Sound Device
 * \param[in]   BYTE threshold_value - threshold_value can range from
 *              [-120 to 0dB]
 *
 * \return      OK - Execution succeeded.
 *              NOT_OK - Execution Failure
 *              PARAMETER_ERROR - Invalid Parameter
 *              ILLEGAL_FEATURE - If karaoke application is not supported
 *              and for hdi boxes
 *              Note: API returns the above values as returned by HDISHIM calls
 *
 ******************************************************************************/
STATUS APISetSoundDeviceSilenceThreshold (DEVICE_NO device_num, BYTE threshold_value )
{
    STATUS status = ILLEGAL_FEATURE;

#ifdef CDI
    status = ConvertHDIAPIStatus(STAT_USRIO, HDISHIM_SetPcmSilenceThreshold(device_num ,threshold_value));
#endif
    return (status);
}
/******************************************************************************
*
*
*  Function Name : APIConfigure3DSignalling
*  Description   : This will signal the 3D status to HDMI device connected.
*
*  Parameters    : IN: hdmi_config.
*                : IN: hdmi_device_no.
*
*  Returns       : STATUS:
*                : OK     : Successful.
*                : NOT_OK : Not successful.
*                : ILLEGAL_PARAMETER : Illegal parameter
******************************************************************************/
 STATUS APIConfigure3DSignalling (DEVICE_NO hdmi_device_no, HDMI_EXTENDED_CONFIG *hdmi_config)
 {
#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
    STATUS status = NOT_OK;
    HDMI_VIDEO_FORMAT           video_format;
    SVM_PL_3D_SIGNALLING_STATE  payload;
    SVM_PL_SYNC_RETURN          returned_payload;
    ULONG                      return_event;
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIConfigure3DSignalling", "Called by task=%03lu",CORE_GET_TASK_ID));

    if(hdmi_config != NULL )
    {
        video_format = GetHdmiVideoFormat();
        if (hdmi_config->hdmi_video_format != video_format)
        {
            payload.hdmi_config.hdmi_video_format   =   hdmi_config->hdmi_video_format;
            payload.hdmi_config.hdmi_3D_structure   =   hdmi_config->hdmi_3D_structure;
            payload.hdmi_config.hdmi_3D_ext_data    =   hdmi_config->hdmi_3D_ext_data;
            payload.hdmi_config.hdmi_vic            =   hdmi_config->hdmi_vic;
            payload.update_cache_data               =   TRUE;
            status = OSQEasyPostSyncTimeout(&payload,
                                     sizeof(SVM_PL_3D_SIGNALLING_STATE),
                                     SVM_EV_QUEUE,
                                     APP_TASK,
                                     SVM_TASK,
                                     SVM_EV_3D_SIGNALLING_STATE,
                                     &return_event,
                                     &returned_payload,
                                     sizeof(SVM_PL_SYNC_RETURN),
                                     OS_NO_TIMEOUT);
            if(status == OK)
            {
                status = returned_payload.status;
            }
        }
        else
        {
            status = OK;    /*CQ:1262630*/
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIConfigure3DSignalling", "Called by task=%03lu return status = 0x%X ", CORE_GET_TASK_ID, status));
    return (status);
#else
    return FEATURE_NOT_SUPPORTED;
#endif
 }

/******************************************************************************
*
*
*  Function Name : APIGet3DCapabalities
*  Description   : This is used to get the 3D capabilities before configuring
*                  the signalling of the 3D status to HDMI device connected.
*
*  Parameters    : OUT: hdmi_3D_vsi_caps - structure defining HDMI 3D capabilities.
*                : IN:  hdmi_device_no
*
*  Returns       : STATUS:
*                : OK     : Successful call.
*                : NOT_OK : Not Successful.
*                : ILLEGAL_PARAMETER : Illegal parameter
*
******************************************************************************/
 STATUS APIGet3DCapabilities (DEVICE_NO hdmi_device_no, HDMI_3D_VSI_CAPS *hdmi_3D_vsi_caps)
 {
#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
    STATUS status = NOT_OK;
    HDI_DEVICE_CAPABILITY hdmi_device_capability = {0};

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGet3DCapabalities", "Called by task=%03lu",CORE_GET_TASK_ID));
    if(hdmi_3D_vsi_caps != NULL)
    {
        status = HDIGetDeviceCapability((HDI_DEVICE_NAME)DEVICE_HDMI,0,&hdmi_device_capability);
        if(status == OK)
        {
            hdmi_3D_vsi_caps->hdmi_3D_structure = hdmi_device_capability.device_info.hdmi_info_v2.hdmi_vsi_caps.hdmi_3d_Structure;
            hdmi_3D_vsi_caps->hdmi_3D_ext_data  = hdmi_device_capability.device_info.hdmi_info_v2.hdmi_vsi_caps.hdmi_3D_ext_data;
            hdmi_3D_vsi_caps->hdmi_vic          = hdmi_device_capability.device_info.hdmi_info_v2.hdmi_vsi_caps.hdmi_vic;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGet3DCapabalities", "Called by task=%03lu return status = 0x%X ", CORE_GET_TASK_ID, status));
    return (status);
#else
    return FEATURE_NOT_SUPPORTED;
#endif
 }

/******************************************************************************
*
*
*  Function Name : APISetSPD
*  Description   : This will sets the vendor & product description details
                of the
*                  HDMI port.
*
*  Parameters    : IN: pointer to HDMI_SPD
*                : IN: hdmi_device_no
*
*  Returns       : STATUS:
*                : OK     : Successful call.
*                : NOT_OK : Not Successful.
*                : ILLEGAL_PARAMETER : Illegal parameter
*
******************************************************************************/
 STATUS APISetSPD (DEVICE_NO hdmi_device_no, HDMI_SPD *hdmi_spd)
 {
#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
    STATUS status = NOT_OK;
    HDI_HDMI_SPD_INFO hdi_hdmi_spd ;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSPD", "Called by task=%03lu",CORE_GET_TASK_ID));
    if(hdmi_spd != NULL)
    {
        memcpy(&hdi_hdmi_spd,hdmi_spd,sizeof(HDI_HDMI_SPD_INFO));
        status = HDISetHDMISpd(0,&hdi_hdmi_spd);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetSPD", "Called by task=%03lu return status = 0x%X ", CORE_GET_TASK_ID, status));
    return (status);
#else
    return FEATURE_NOT_SUPPORTED;
#endif
 }

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/******************************************************************************
*
*
*  Function Name : FillServiceListandEventListCacheInfo
*  Description   : This will set the Service List and Event List Cache Info
*
*  Parameters    : IN: USHORT buffer_size
*                : OUT: UBYTE *diagnostics_info
*
*  Returns       : STATUS:
*                : OK     : Successful call.
*                : NOT_OK : Not Successful.
*
******************************************************************************/
static STATUS FillServiceListandEventListCacheInfo(UBYTE *diagnostics_info, USHORT buffer_size)
{
    STATUS status = NOT_OK;

#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)

    snprintf((char *)diagnostics_info, buffer_size, "****CMDC SI INFO START****\r\n");

    /* (buffer_size - DIAGNOSTICS_RESERVED_LENGTH) is done to reserve space for
        filling "****CAL CMDC SI INFO END****\r\n" into the output buffer.
        This is done to make sure atleast "****CAL CMDC SI INFO START****\r\n"
        and "****CAL CMDC SI INFO END****\r\n" are always written into the
        buffer. This start and end is used to differentiate the dignostics info
        given by various components.
    */
    if (((buffer_size - DIAGNOSTICS_RESERVED_LENGTH) - strlen((char *)diagnostics_info)))
    {
        Cal_GetLastInBandEventListCacheTime(diagnostics_info + strlen((char *)diagnostics_info),
            ((buffer_size - DIAGNOSTICS_RESERVED_LENGTH) - strlen((char *)diagnostics_info)));

        if (((buffer_size - DIAGNOSTICS_RESERVED_LENGTH) - strlen((char *)diagnostics_info)))
        {
            GetLastServiceListCacheTime(diagnostics_info + strlen((char *)diagnostics_info),
                ((buffer_size - DIAGNOSTICS_RESERVED_LENGTH) - strlen((char *)diagnostics_info)));

            if (((buffer_size - DIAGNOSTICS_RESERVED_LENGTH) - strlen((char *)diagnostics_info)))
            {
                Cal_GetEventListCacheInfo(diagnostics_info + strlen((char *)diagnostics_info),
                    ((buffer_size - DIAGNOSTICS_RESERVED_LENGTH) - strlen((char *)diagnostics_info)));
            }
        }
    }

    snprintf((char *)(diagnostics_info + strlen((char *)diagnostics_info)), (buffer_size - strlen((char *)diagnostics_info)), "****CMDC SI INFO END****\r\n");

    diagnostics_info[buffer_size - 1] = '\0';

    status = OK;

#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */

    return status;
}
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef ENABLE_NWFILE_PLAYBACK
/****************************************************************************
 *
 *  Function Name : SVMABRGetDiagnosticParameter
 *  Description   : This function gets the diagnostic parameter specified by
 *                    the xconnection
 *
 *  Arguments In  : xconn    - xconn for which diagnostics are to be retrieved
 *
 *  Modifies      : diagnostic_parameter    - The returned parameter
 *  Returns       : OK if successful, CALLING_PARAMETER_ERROR if undefined
 *                    diagnostic type or ERROR if parameter could not be obtained.
 *
 *  ULive01157600: CLONE of 1273177: [PTM] Core and Engine Diagnostics enhancements
 ******************************************************************************/
static STATUS SVMABRGetDiagnosticParameter(XCONNECTION xconn , void* diagnostic_info )
{
    STATUS ret_status = ERROR;
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;

    if((xconn == XCONNECTION_INVALID)||
       (OK != XCGetNwProducerSubTypeByXconn(xconn,&nw_prod_sub_type)))
    {
        ret_status = ERROR;
    }
    else
    {
        /*OK we are having proper xconnection and its network file playback*/
        /* ULive01170731 */
        if((nw_prod_sub_type != HTTP_ABR_PLAYBACK)&&(nw_prod_sub_type != HTTP_ABR_VOD_PLAYBACK)
#ifdef ENABLE_MPEG_DASH
        &&(nw_prod_sub_type != HTTP_NONTS_PLAYBACK)&&(nw_prod_sub_type != HTTP_NONTS_PLAYBACK_SECURE)
#endif /*ENABLE_MPEG_DASH*/
        )
        {
            ret_status = ERROR;
        }
        else
        {
            ret_status = OK;

            /*lock the semaphore and copy data from nwf_diagnotics_val to application memory*/
            ABRDiagSemPend();

            memcpy((void*)diagnostic_info,
                   (const void*)&nwf_diagnotics_val.abr_diag_info[0].diag_error_informations,
                   sizeof(CORE_ABR_DIAGNOSTIC_INFO));

            /*unlock the semaphore*/
            ABRDiagSemPost();
        }
    }

    return(ret_status);
}

#endif /*ENABLE_NWFILE_PLAYBACK*/

/* ULive01481504 */
#ifdef ENABLE_CONFIG_DOC_SUPPORT
/*****************************************************************
*  Function Name    : SetOIGSiServiceListTimeoutCB
*  Description      : sets the call back function to be called when
*                     service list time out happens.
*  Parameters       : [IN] : SERVICE_LIST_TIMEDOUT_CB callback
*  Changes          : none
*  Returns          : none
*
******************************************************************/
static void SetOIGSiServiceListTimeoutCB(SERVICE_LIST_TIMEDOUT_CB callback)
{
    f_oig_si_service_list_timeout_cb = callback;
}

/*****************************************************************
*  Function Name    : SetOIGSiServiceListTimerId
*  Description      : sets the timer Id of the timer that is used
*                     for service list time out.
*  Parameters       : ULONG timer_id
*  Changes          : none
*  Returns          : none
*
******************************************************************/
static void SetOIGSiServiceListTimerId(ULONG timer_id)
{
    f_oig_si_service_list_timer_id = timer_id;
}

/*****************************************************************
*  Function Name    : RemoveOIGSiServiceListTimer
*  Description      : clears the Serv List timer if set earlier
*                     and resets the global variable used to store it.
*  Parameters       : none
*  Changes          : none
*  Returns          : none
*
******************************************************************/
void RemoveOIGSiServiceListTimer(void)
{
    if(INVALID_TIMER_ID != f_oig_si_service_list_timer_id)
    {
        /* Reset service list timer, if already set */
        TimerClearTimerEx(DBM_TASK, f_oig_si_service_list_timer_id);
        f_oig_si_service_list_timer_id = INVALID_TIMER_ID ;
        f_oig_si_service_list_timeout_cb = NULL;
    }
}

/*****************************************************************
*  Function Name    : HandleOIGSiServiceListTimeOut
*  Description      : on expiry of the sevice List timer,
*                     get the current boquet id and post event
*                     EV_SERVICE_LIST_ACQUISITION_STATUS to APP, with status as
*                     SERVICE_LIST_ACQ_STATUS_TIMEOUT
*  Parameters       : none
*  Changes          : none
*  Returns          : none
*
******************************************************************/
static void HandleOIGSiServiceListTimeOut(void)
{
    STATUS ret_status = NOT_OK;
    PL_SERVICE_LIST_ACQUIRED serv_list_acq_payload = {0};
    USHORT current_bouquet_id = DBM_GetBouquetId();

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "HandleOIGSiServiceListTimeOut ",
                     "Service list: NIT and BAT timed out bouquet_id %u",
                     current_bouquet_id));

    serv_list_acq_payload.bouquet_id = current_bouquet_id;
    serv_list_acq_payload.frontend_delivery_tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
    serv_list_acq_payload.ip_delivery_stream_type = IP_STREAM_TYPE_OIG_DATA;
    serv_list_acq_payload.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_TIMEOUT;

    ret_status = OSQEasyPostDlyLoop(&serv_list_acq_payload,
                                    sizeof(PL_SERVICE_LIST_ACQUIRED),
                                    GetDestinationAppQueue(),
                                    DBM_TASK,
                                    DESTINATION_TASK,
                                    EV_SERVICE_LIST_ACQUISITION_STATUS,
                                    5,
                                    3);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_CAUTION,
                 INS_FILE_LINE,
                 "HandleOIGSiServiceListTimeOut",
                 "Posting EV_SERVICE_LIST_ACQUISITION_STATUS status = %u",
                 ret_status));

}

/*****************************************************************
*  Function Name    : SetOIGSiTimer
*  Description      : Sets a timer for the given delay.
*                     On expiry, the given msg_ev will be posted to
*                     DBM_TASK
*  Parameters       : [IN]: ULONG delay, ULONG msg_ev
*  Changes          : none
*  Returns          : ULONG timerId
*
******************************************************************/
static ULONG SetOIGSiTimer(ULONG delay, ULONG msg_ev)
{
    ULONG timerId = INVALID_TIMER_ID;

    if(OK != TimerSetTimerEx(&timerId,
                              delay,
                              DBM_EV_QUEUE,
                              DBM_TASK,
                              DBM_TASK,
                              msg_ev))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CAUTION,
                         INS_FILE_LINE,
                         "SetOigSiTimer",
                         "ERROR: in setting timer"));
    }

    return timerId;
}

/*****************************************************************
*  Function Name    : SetOIGSiServiceListTimer
*  Description      : Set service list timer and also update the CB function to
*                          be called on service list timeout .
*  Parameters       : none
*  Changes          : none
*  Returns          : none
*
******************************************************************/
static void SetOIGSiServiceListTimer(void)
{
    ULONG service_list_timer_id = INVALID_TIMER_ID;

    service_list_timer_id = SetOIGSiTimer(OIG_SERVICE_LIST_TIMEOUT,
                                          DBM_EV_OIG_SI_SERVICELIST_ACQUISTION_TIMEDOUT);

    /* Set servicelist timeout CB. HandleOIGSiServiceListTimeOut will be called when DBMAN gets
           the event DBM_EV_OIG_SI_SERVICELIST_ACQUISTION_TIMEDOUT. This callback function
           pointer is stored in the global f_oig_si_service_list_timeout_cb */
    SetOIGSiServiceListTimeoutCB(HandleOIGSiServiceListTimeOut);

    SetOIGSiServiceListTimerId(service_list_timer_id);
}

/*****************************************************************
*  Function Name    : ServiceListOIGSiAcqTimedOut
*  Description      : calls the service list timeout cb function that
*                     would have been set during the set timer function
*                     for service list, then clears timer and registered callback.
*  Parameters       : none
*  Changes          : none
*  Returns          : none
*
******************************************************************/
void ServiceListOIGSiAcqTimedOut(void)
{

    if(NULL != f_oig_si_service_list_timeout_cb)
    {
        (*f_oig_si_service_list_timeout_cb)();
        f_oig_si_service_list_timeout_cb = NULL;
        f_oig_si_service_list_timer_id = INVALID_TIMER_ID;
    }
}
#endif

/****************************************************************************
 *
 *  Function Name : APIRemoteActionUpdateError
 *  Description   : Updates the remote action errors to the corresponding
 *                  component
 *
 *  Arguments In  : feature_id  - Feature ID corresponds to remote action.
 *                  identifier  - Remote Action Identifier
 *                  error_code  - Error Code
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  ERROR
 *                  ILLEGAL_FEATURE
 *
 ******************************************************************************/
STATUS APIRemoteActionUpdateError (FEATURE_ID feature_id, REMOTE_ACTION_IDENTIFIER *identifier, ULONG error_code)
{
#ifdef ENABLE_CONTENT_STREAMING
    STATUS  ret_status = NOT_OK;
    SVM_PL_REMOTE_ACTION_ERROR  error;

    error.error_code    = error_code;
    error.feature_id    = feature_id;
    error.identifier    = *identifier;

    ret_status  = OSQEasyPost(
                    &error,
                    sizeof(SVM_PL_REMOTE_ACTION_ERROR),
                    SVM_EV_QUEUE,
                    APP_TASK,
                    SVM_TASK,
                    SVM_EV_REMOTE_ACTION_ERROR);

    return ret_status;
#else
    feature_id = feature_id;
    identifier = identifier;
    error_code = error_code;

    return ILLEGAL_FEATURE;
#endif /* ENABLE_CONTENT_STREAMING */
}

/******************************************************************************
 * Function: GetComponentEsInfo
 ******************************************************************************/
 /*!
 *
 * \brief       This function gets the ES information for a given type of component
 *              i.e., Audio, Video or other. It provides all the available modules
 *              for the given type.
 *
 * \param[in]     xconnection       The xconnection for which the PMT data is requested.
 * \param[in]     comp_type         The component type for which data is requested.
 * \param[in/out] num_of_modules    The number of modules' data expected is given as input;
 *                                  If the API request is successful, then upon return
 *                                  this variable will be filled with the actual number
 *                                  of modules' information returned.
 * \param[out]    info              This is filled with the information as available in PMT
 *                                  if the API request is succesful. The size of this array
 *                                  of structure when the API is called must be equeal to
 *                                  the input value of #num_of_modules.
 *
 * \return      OK                  If successful
 *              ERROR               If inputs are valid, but something else is wrong.
 *              ILLEGAL_PARAMETER   If inputs are invalid (NULL pointer/enum out of value)
 *
 ******************************************************************************/
static STATUS GetComponentEsInfo( XCONNECTION xconnection, ES_COMPONENT comp_type,
                                  MODULE_ES_INFO* info, UBYTE *num_of_modules )
{
    SERVICE_REF serv_ref;
    STATUS status = NOT_OK;
    XC_PMT_TABLE_ACCESS pmt_access;
    UBYTE *section_data = NULL;
    DB_ACCESS_CONTROL pmt_db_access;
    UBYTE max_audio = 0, max_video = 0, max_es_module = 0;
    AUDIO_COMPONENT_IN_PMT audio_info[MAXIMUM_AUDIO_IN_SINGLE_PMT + 1]; /* +1 to prevent PC-Lint warnings */
    VIDEO_COMPONENT_IN_PMT video_info[MAXIMUM_VIDEO_IN_SINGLE_PMT + 1]; /* +1 to prevent PC-Lint warnings */

    if ( ( status = XCGetServiceRef(xconnection,&serv_ref)) == OK )
    {
        if ( ( status = XCGetPmtContext(xconnection,&pmt_access) ) == OK )
        {
            status = (*(pmt_access.Lock))(xconnection, &section_data, &pmt_db_access, serv_ref.service_id);

            if ( section_data != NULL )
            {
                switch ( comp_type )
                {
                    case ES_COMPONENT_AUDIO:
                    {
                        max_audio = ( ( *num_of_modules > MAXIMUM_AUDIO_IN_SINGLE_PMT ) ? MAXIMUM_AUDIO_IN_SINGLE_PMT : *num_of_modules ) ;

                        *num_of_modules = 0;    /* reset it so that it can be filled as output */
                        ParsePMTForAudioComponents(section_data, &audio_info[0], num_of_modules, max_audio );

                        for ( max_audio = 0; max_audio < *num_of_modules; max_audio++ )
                        {
                            info[max_audio].es_pid                  = audio_info[max_audio].pid;
                            info[max_audio].module_type.audio_type  = audio_info[max_audio].type;
                            info[max_audio].component_tag           = audio_info[max_audio].component_tag;
                            memcpy(&(info[max_audio].language[0]),&(audio_info[max_audio].language.lang[0]),3);
                        }
                    }
                        break;

                    case ES_COMPONENT_VIDEO:
                    {
                        max_video = ( ( *num_of_modules > MAXIMUM_VIDEO_IN_SINGLE_PMT ) ? MAXIMUM_VIDEO_IN_SINGLE_PMT : *num_of_modules ) ;

                        *num_of_modules = 0;    /* reset it so that it can be filled as output */
                        ParsePMTForVideoComponents(section_data, &video_info[0], num_of_modules, max_video);

                        for ( max_video = 0; max_video < *num_of_modules; max_video++ )
                        {
                            info[max_video].es_pid                 = video_info[max_video].pid;
                            info[max_video].module_type.video_type = video_info[max_video].type;
                            info[max_video].component_tag          = video_info[max_video].component_tag;
                        }
                    }
                        break;

                    case ES_COMPONENT_OTHERS:
                    {
                        max_es_module = *num_of_modules;
                        *num_of_modules = 0;    /* reset it so that it can be filled as output */
                        ParsePMTForESComponents(section_data, info, num_of_modules, max_es_module);
                    }
                        break;

                    default:
                        status = NOT_OK;
                        break;
                }

                (*(pmt_access.Unlock))(xconnection, &pmt_db_access);
            }
            else
            {
                status = DB_SECTION_UNAVAILABLE;
            }
        }
        else
        {
            status = DB_SUB_TABLE_UNAVAILABLE;
        }

    }
    else
    {
        status = INVALID_XCONNECTION;
    }

    ES_INFO_DBG(( CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetComponentEsInfo", "Exit status:%d", status ));

    return ( status );
}

#ifdef CORE_ES_INFO_DBG
void Test_APIGetComponentEsInfo( void )
{
    STATUS status;
    UBYTE test_no = 0;
    MODULE_ES_INFO info[5];
    UBYTE num_of_instances = 5;

    test_no++;
    status = APIGetComponentEsInfo( 100, 1, NULL, &num_of_instances );
    printf("Test %d status:%d\n", test_no, status );    // NULL input

    test_no++;
    status = APIGetComponentEsInfo( 100, 51, &info[0], &num_of_instances );
    printf("Test %d status:%d\n", test_no, status );    // invalid module type

    test_no++;
    status = APIGetComponentEsInfo( 0, 1, &info[0], &num_of_instances );
    printf("Test %d status:%d\n", test_no, status );    // invalid xconnection

    test_no++;
    status = APIGetComponentEsInfo( 100, 1, &info[0], &num_of_instances );
    printf("Test %d status:%d\n", test_no, status );    // non existent xconnection

    test_no++;
    status = APIGetComponentEsInfo( 100, 1, &info[0], NULL );
    printf("Test %d status:%d\n", test_no, status );    // NULL input

    {
        UBYTE mod_num = 0, debug_count = 0;

        for ( mod_num = ES_COMPONENT_VIDEO; mod_num < ES_COMPONENT_INVALID; mod_num++ )
        {
            test_no++;
            num_of_instances = 5;
            memset(&info[0],0x00, (5 * (sizeof(MODULE_ES_INFO))));

            status = APIGetComponentEsInfo( XCGetLiveXconnectionValue(), mod_num, &info[0], &num_of_instances );
            printf("Test %d/%d status:%d, num_of_instances:%d\n\n", test_no, mod_num, status, num_of_instances );    // proper set of input

            if ( status == OK )
            {
                for ( debug_count = 0; debug_count < num_of_instances; debug_count++)
                {
                    printf("Data:%d %d %d %c%c%c\n", info[debug_count].es_pid, info[debug_count].module_type.audio_type,info[debug_count].component_tag,
                    info[debug_count].language[0],info[debug_count].language[1],info[debug_count].language[2]);
                }
            }
        }
    }
}
#endif

/******************************************************************************
 * Function: APIGetComponentEsInfo
 ******************************************************************************/
 /*!
 *
 * \brief       This function gets the ES information for a given type of component
 *              i.e., Audio, Video or other. It provides all the available modules
 *              for the given type.
 *
 * \param[in]     xconnection       The xconnection for which the PMT data is requested.
 * \param[in]     comp_type         The component type for which data is requested.
 * \param[in/out] num_of_modules    The number of modules' data expected is given as input;
 *                                  If the API request is successful, then upon return
 *                                  this variable will be filled with the actual number
 *                                  of modules' information returned.
 * \param[out]    info              This is filled with the information as available in PMT
 *                                  if the API request is succesful. The size of this array
 *                                  of structure when the API is called must be equeal to
 *                                  the input value of #num_of_modules.
 *
 * \return      OK                  If successful
 *              ERROR               If inputs are valid, but something else is wrong.
 *              ILLEGAL_PARAMETER   If inputs are invalid (NULL pointer/enum out of value)
 *
 ******************************************************************************/
STATUS APIGetComponentEsInfo( XCONNECTION xconnection, ES_COMPONENT comp_type, MODULE_ES_INFO* info, UBYTE *num_of_modules )
{
    STATUS status = ILLEGAL_PARAMETER;

    if ( ( xconnection != XCONNECTION_INVALID ) &&
         ( info != NULL ) && ( num_of_modules != NULL ) &&
         ( ( comp_type > ES_COMPONENT_NONE ) && ( comp_type < ES_COMPONENT_INVALID ) ) )
    {
        ES_INFO_DBG(( CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetComponentEsInfo", "xconn:%d; module:%d; num:%d",
                      xconnection, comp_type, *num_of_modules ));

        status = GetComponentEsInfo( xconnection, comp_type, info, num_of_modules );

        if ( status != OK )
        {
            ES_INFO_DBG(( CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIGetComponentEsInfo", "something went wrong in PMT parsing" ));
            *num_of_modules = 0;
            status = ERROR;
        }
    }
    else
    {
        ES_INFO_DBG(( CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIGetComponentEsInfo", "Invalid Parameters" ));
    }

    return ( status );
}

/******************************************************************************
* Function: APISetWatermarkingData
******************************************************************************/
/*!
*
* \brief             This API will set the smart card ID with the lower layer.
*                       The feature is used to trace the illegal video distributers.
*                       Application should call this API as soon as a valid smart card
*                       is inserted or present.
*                       Please see APIEnableWatermarking() for more details.
*
* \param            IN: watermarking_data.
*
* \return       : STATUS:
*                : OK     : Successful call.
*                : NOT_OK  : Not Successful.
*                : FEATURE_NOT_SUPPORTED : If the feature is not supported
*
******************************************************************************/
STATUS APISetWatermarkingData(WATERMARKING_DATA *watermarking_data)
{
    STATUS status = FEATURE_NOT_SUPPORTED;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
    SHIM_WATERMARK_PAYLOAD watermarking_payload = {0};
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetWatermarkingData", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (NULL != watermarking_data)
    {
        watermarking_payload.low = watermarking_data->low;
        watermarking_payload.high= watermarking_data->high;
        status = ConvertHDIAPIStatus(STAT_VIDEO, HDISHIM_SetWatermarkingPayload(&watermarking_payload));
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetWatermarkingData", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#else /* !FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */
    status = FEATURE_NOT_SUPPORTED;
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetWatermarkingData", "Feature not supported, Called by task=%03lu", CORE_GET_TASK_ID));
#endif /* FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */

    return status;
}

/******************************************************************************
* Function: APIEnableWatermarking
******************************************************************************/
/*!
*
* \brief             This API will enable or disable watermarking with the lower layer.
*                       The feature is used to trace the illegal video distributers.
*                       When the content(as of now PDL) is played out STB will add the Card ID
*                       with each Audio/Video frame. Prior to this call Card ID needs to be
*                       set with lower layer by using APISetWatermarkingData().
*
* \param            IN: xconn:  Decoders xconnection number. From this decoder will be extracted.
*                        IN: enabled: Boolean value which enables/disables watermarking. At the time of
*                       playback start enable will be TRUE and at the time of Stop it should be FALSE.
*
* \return       : STATUS:
*                : OK     : Successful call.
*                : NOT_OK  : Not Successful.
*                : FEATURE_NOT_SUPPORTED : If the feature is not supported
*
******************************************************************************/
STATUS APIEnableWatermarking(XCONNECTION xconn, BOOLEAN enabled)
{
    STATUS status = FEATURE_NOT_SUPPORTED;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
    DEVICE_NO demux_device = 0;
    DEVICE_NO prod_device = 0;
    DEVICE_NO cons_device = 0;
    PRODUCER_DEV_TYPE prod_type = PDT_UNSPECIFIED;
    CONSUMER_DEV_TYPE cons_type = CDT_UNSPECIFIED;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnableWatermarking", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (OK == (COREResolveXconnectionXt(xconn, &demux_device, &prod_type, &prod_device, &cons_type, &cons_device)))
    {
        status = ConvertHDIAPIStatus(STAT_VIDEO, HDISHIM_EnableWatermarkingContent(cons_device, enabled));
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIEnableWatermarking","status(%d) enabled (%d)", status, enabled));
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIEnableWatermarking", "Not able to detect the Decoder!" ));
    }
#else /* !FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */
    status = FEATURE_NOT_SUPPORTED;
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIEnableWatermarking", "Feature not supported, Called by task=%03lu", CORE_GET_TASK_ID));
#endif /* FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */

    return status;
}
/******************************************************************************
* Function: APIDataServiceAction
******************************************************************************/
/*!
*
* \brief    Initiates data service actions
*           DATA_SERVICE_ACTION_TYPE_ENABLE  :
*                   Service id of this service type shall be identified from SDTA/SDT
*                   PMT collection shall be triggered in this service in common xconn
*                   PMT shall be notified to MHC
*           DATA_SERVICE_ACTION_TYPE_DISABLE :
*                   PMT collection shall be stopped in this service
*
* \param            IN: ds_action       : data service action
*                   IN: ds_action_param : data service action param
*
* \return       : STATUS:
*                : OK                : Successful call
*                : INVALID_PARAMETER : If input parameters are not valid
*                : NOT_OK            : Not Successful
*
******************************************************************************/
STATUS APIDataServiceAction(DATA_SERVICE_ACTION_TYPE ds_action, DATA_SERVICE_ACTION_PARAM *ds_action_param)
{
    STATUS status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_DATA_SERVICE
    DBM_PL_DATA_SERVICE_ENABLE payload = { 0 };
#endif /* ENABLE_DATA_SERVICE */

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIDataServiceAction", "Called by task %03lu", CORE_GET_TASK_ID));

#ifdef ENABLE_DATA_SERVICE
    switch(ds_action)
    {
        case DATA_SERVICE_ACTION_TYPE_ENABLE:
        {
            /* Valid service type should be given */
            if((DATA_SERVICE_PARAM_TYPE_SERVICE_TYPE == ds_action_param->ds_param_type) &&
               (INVALID_SERVICE != *(ds_action_param->ds_param.service_type)))
            {
                payload.enable_flag = TRUE;
                payload.service_type = *(ds_action_param->ds_param.service_type);
                status = OK;
            }
            break;
        }
        case DATA_SERVICE_ACTION_TYPE_DISABLE:
        {
            /* Valid service type should be given */
            if((DATA_SERVICE_PARAM_TYPE_SERVICE_TYPE == ds_action_param->ds_param_type) &&
                (INVALID_SERVICE != *(ds_action_param->ds_param.service_type)))
            {
                payload.enable_flag = FALSE;
                payload.service_type = *(ds_action_param->ds_param.service_type);
                status = OK;
            }
            break;
        }
        default:
        {
            /* Invalid action type */
            break;
        }
    }

    if(OK == status)
    {
        /* Valid arguments given, post to DBM */
        status = OSQEasyPost(&payload,
                    sizeof(payload),
                    DBM_EV_QUEUE,
                    0xFF,
                    DBM_TASK,
                    DBM_EV_DATA_SERVICE_ENABLE);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#endif /* ENABLE_DATA_SERVICE */

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDataServiceAction", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/******************************************************************************
 * Function: APIRegisterNotificationHandlerCB
 ******************************************************************************/
 /*!
 *  Function Name       . APIRegisterNotificationHandlerCB
 *  \brief              . This API will be used by Application to set the
 *                        middleware notfication callback handler function.
 *
 *                        API Behaviour for following sequential calls
 *                        ============================================
 *                        APIRegisterNotificationHandlerCB("C_NAME", (EM1 | EM2), clbk_fn);     : New client registeration
 *                              clbf_fn is registered for events EM1 and EM2
 *
 *                        APIRegisterNotificationHandlerCB("C_NAME", (EM3), clbk_fn);           : Update for events
 *                              clbf_fn is registered for three events EM1, EM2 and EM3
 *
 *                        APIRegisterNotificationHandlerCB("C_NAME", (EM1), NULL);              : Deregisteration for event EM1
 *                              clbf_fn is deregistered for EM1, therefore only EM2 and EM3 are notified
 *
 *                        APIRegisterNotificationHandlerCB("C_NAME", (EM2|EM3), NULL);          : Complete client deregisteration
 *                              clbf_fn is deregistered for EM2 & EM3, since clinet "C_NAME" is no more
 *                              registered for any events, core deletes internal client referance.
 *
 *
 *  \param[in]      client      - String carrying client name.
 *  \param[in]      event_mask  - events to be notified to the handler.
 *                                Only Content streaming related events will
 *                                be notified.
 *
 *  \param[in]      nofity_cb   - The function pointer of the callback function.
 *
 *
 *  \return         STATUS        ILLEGAL_FEATURE/ ILLEGAL_PARAMETER /
 *                                STATUS_NOT_HANDLED / OK
 *
 *
 ******************************************************************************/
STATUS APIRegisterNotificationHandlerCB(const UBYTE* client,
                    ULONG event_mask, FP_CORE_NOTIFICATION_HANDLER_CB notify_cb)
{
    STATUS status = ILLEGAL_FEATURE;
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    SVM_PL_CORE_NOTIFICATION_CLBK payload = { 0 };
    ULONG ret_event = 0;                               /* No significance */
    SVM_PL_SYNC_RETURN ret_pl = { 0 };
    ULONG client_len = 0;

    payload.client = client;
    payload.event_mask = event_mask;
    payload.notify_cb = notify_cb;

    client_len = strlen((char *) client);
    if ((client == NULL) || (client_len > MAX_NOTIFICATION_CLIENT_NAME_LENGTH)
            || (client_len == 0))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = OSQEasyPostSync(&payload,
                                 sizeof(SVM_PL_CORE_NOTIFICATION_CLBK),
                                 SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                                 SVM_EV_SET_CORE_NOTIFICATION_CLBK, &ret_event,
                                 &ret_pl, sizeof(SVM_PL_SYNC_RETURN));

        if (status == OK)
        {
            status = ret_pl.status;
        }
    }
#else
    /* avoid compiler warnings */
    client = client;
    event_mask = event_mask;
    notify_cb = notify_cb;
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIRegisterNotificationHandlerCB",
                     "caller task=[%03lu], status = [%d]", CORE_GET_TASK_ID, status));

    return (status);
}

/******************************************************************************
* Function: APIEnableHeartbeatOperation
******************************************************************************/
/*!
*
* \brief             This API will initiate the heartbeat operation with the gateway router as per the application request.
*
* \param            IN: enabled: Boolean value which enables/disables heartbeat operation
*
* \return       : STATUS:
*                : OK                : Successful call
*                : FEATURE_NOT_SUPPORTED : If Heartbeat feature is not defined
*
******************************************************************************/
STATUS APIEnableHeartbeatOperation(BOOLEAN enabled)
{
    STATUS status = FEATURE_NOT_SUPPORTED;

#ifdef ENABLE_IP_HEARTBEAT_SUPPORT
    status = EnableHeartbeatOperation(enabled);
#endif
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIEnableHeartbeatOperation",
                     "enabled=[%d], status = [%d]", enabled, status));

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIPnPSetDeviceUsage
 *
 ******************************************************************************/
/*!
 *  \brief         This API is used to set the device usage
 *                 1. PNP_DEVICE_USAGE_TYPE_PVR:
 *                      CORE notifies XTV that the device is connected which was deferred
 *                 2. PNP_DEVICE_USAGE_TYPEE_MEDIA_PLAYBACK:
 *                          Device is mounted for media playback usage
 *
 *  \param[in]      pnp_device_usage_type - Usage of device connected
 *  \param[in]      device_number - device
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIPnPSetDeviceUsage(PNP_DEVICE_USAGE_TYPE pnp_device_usage_type, UBYTE device_number)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPnPSetDeviceUsage", "Called by task=%03lu", CORE_GET_TASK_ID));

    switch(pnp_device_usage_type)
    {
        case PNP_DEVICE_USAGE_TYPE_PVR:
        {
#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
            ret_status = CorePnPNotifyDeviceConnectedIsPVR(device_number);
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */
        }
        break;

        case PNP_DEVICE_USAGE_TYPE_MEDIA_PLAYBACK:
        {
#ifdef ENABLE_USB_MEDIAPLAYBACK_SUPPORT
            ret_status = CorePnPMountMediaPlaybackDevice(device_number);
#endif /* ENABLE_USB_MEDIAPLAYBACK_SUPPORT */
        }
        break;

        default:
        {
            ret_status = ILLEGAL_PARAMETER;
        }
        break;
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPnPSetDeviceUsage", "pnp_device_usage_type=[%d] device_number=[%d], status = [%d]", pnp_device_usage_type, device_number, ret_status));

    return (ret_status);
}

/****************************************************************************
 *
 *  Function Name : APIPnPGetDevicePartitionType
 *
 ******************************************************************************/
/*!
 *  \brief         This API is used to retrieve the device partition type
 *
 *
 *  \param[in]      UBYTE ..............    device_number
 *  \param[out]     PNP_PARTITION_TYPE .....partition_type
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/
STATUS APIPnPGetDevicePartitionType( UBYTE device_number , PNP_PARTITION_TYPE *partition_type)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPnPCheckDevicePartitionType", "Called by task=%03lu", CORE_GET_TASK_ID));

#ifdef ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV
    if (partition_type != NULL)
    {
        ret_status = CorePnPCheckDevicePartitionType(device_number,partition_type);
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }
#endif /* ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPnPCheckDevicePartitionType", "device_number=[%d], status = [%d]", device_number, ret_status));

    return (ret_status);
}

/****************************************************************************
 *
 *  Function Name : APIPnPUnmountDevice
 *
 ******************************************************************************/
/*!
 *  \brief         This API is used to unmount the mediaplayback device
 *
 *  \param[in]      device_number - device number which has to be unmounted
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIPnPUnmountDevice(UBYTE device_number)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPnPUnmountDevice", "Called by task=%03lu", CORE_GET_TASK_ID));

#ifdef ENABLE_USB_MEDIAPLAYBACK_SUPPORT
    ret_status = CorePnPUnMountDevice(device_number);
#endif /* ENABLE_USB_MEDIAPLAYBACK_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPnPUnmountDevice", "device_number=[%d], status = [%d]", device_number, ret_status));

    return (ret_status);
}

/****************************************************************************
 *
 *  Function Name : APIConnectToGateway
 *
 ******************************************************************************/
/*!
 *  \brief         This API is used to connect to the MGW
 *
 *
 *  \param[in]      UBYTE ..............    device_udn
 *  \param[in]      FP_GATEWAY_STATUS_HANDLER_CB ..............    notify_cb
 *  \param[out]     STATUS .....return status
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/
STATUS APIConnectToGateway(const UBYTE* device_udn,
                                 FP_GATEWAY_STATUS_HANDLER_CB notify_cb)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    if((device_udn != NULL) && (notify_cb != NULL))
    {
        /*Current use case callback is directly given to HNSMC as BMS is part of HNSM
        and HNSMC will notify to Engine .In future callback shall be stored
        in "core notify" module  to decide either BMS or XMPP*/
        ret_status = RegisterForServiceListUpdate(device_udn, notify_cb);
    }
    else
    {
        ret_status = ILLEGAL_PARAMETER;
    }
#endif /* ENABLE_DEFER_DEVICE_NOTIFIACTION_STATUS_TO_XTV */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIConnectToGateway", "status = [%d]", ret_status));

    return ret_status;
}
#ifdef FEATURE_GENIE_SUPPORT
/******************************************************************************
* Function: APIGetXconnDetailsById
******************************************************************************/
/*!
*
* \brief  This API gets Xconn details of a given xconn id
*
* \param    IN : XCONNECTION xconn: Xconn id
*           OUT: XCONN_DETAILS *xconn_details : Xconn details
* \return   : STATUS:
*           : OK if successful else NOT_OK/FEATURE_NOT_SUPPORTED
*
******************************************************************************/
STATUS APIGetXconnDetailsById(XCONNECTION xconn, XCONN_DETAILS *xconn_details)
{
    STATUS status = FEATURE_NOT_SUPPORTED;

    status = XCGetXconnDetailsById(xconn, xconn_details);

    return status;
}

/******************************************************************************
* Function: APIGetRecordXconnIdByServRef
******************************************************************************/
/*!
*
* \brief  This API gets Record Xconn Id of a given Service ref
*
* \param    IN : SERVICE_REF *serv_ref : service reference
*           OUT: XCONNECTION xconn: Xconn id
* \return   : STATUS:
*           : OK if successful else NOT_OK/FEATURE_NOT_SUPPORTED
*
******************************************************************************/
STATUS APIGetRecordXconnIdByServRef(SERVICE_REF *serv_ref, XCONNECTION *xconn)
{
    STATUS status = FEATURE_NOT_SUPPORTED;

    status = XCGetRecordXconnIdByServRef(serv_ref, xconn);

    return status;
}
#endif /* FEATURE_GENIE_SUPPORT */

/******************************************************************************
* Function: APIGetCommonXconnId
******************************************************************************/
/*!
*
* \brief  This API gets Common Xconn details
*
* \param    OUT: XCONN_DETAILS *xconn_details : Xconn details
* \return   : STATUS:
*           : OK if successful else NOT_OK/FEATURE_NOT_SUPPORTED
*
******************************************************************************/
STATUS APIGetCommonXconnId(XCONNECTION *xconn)
{
    *xconn = GetCommonXconnectionNumber();
    return OK;
}


/******************************************************************************
* Function: APIEnableAudioSync
******************************************************************************/
/*!
*
* \brief  This API shall be called to enable/disable Audio sync
*
* \param    IN : BOOLEAN enable : flag to mention enable/disbale
*
* \return   : STATUS:
*           : OK if successful else ERROR
*
******************************************************************************/
STATUS APIEnableAudioSync(BOOLEAN enable)
{
    STATUS RetVal = OK;
    HDI_STATUS hdi_status = OK;

    DEVICE_NO decoder=GetDefaultContextDecoder();

    if ( enable == TRUE )
    {
        hdi_status = HDIEnableClockSyncDecoderLock(decoder);
    }
    else
    {
        hdi_status = HDIDisableClockSyncDecoderLock(decoder);
    }

    if(hdi_status != OK)
    {
        RetVal = ERROR;
    }

    return RetVal;
}

/********************************************************************************************************
 *  Function Name : APIRf4cePerformScan
 ********************************************************************************************************/
/*!
 * \brief     This API is used to start scanning for initiating the pairing process with a new RF Remote device.
 *
 * \param[in]   profile_id   - RF4CE Profile for which device scan is to be initiated
 * \param[in]   scan_timeout - Duration for which Scan for RF Device will be active
 *
 *  \return        STATUS
 *                 OK, ERROR, FEATURE_NOT_SUPPORTED
 *
 *******************************************************************************************************/
STATUS APIRf4cePerformScan(USHORT profile_type, USHORT scan_timeout)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4cePerformScan", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_RF_RCU_SUPPORT
    ret_status = HDISHIM_RFStartScanForRemotes(profile_type, scan_timeout);
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4cePerformScan", "profile_type=[%d], scan_timeout=[%d] status = [%d]", profile_type, scan_timeout, ret_status));

    return (ret_status);
}

/********************************************************************************************************
 *  Function Name : APIRf4ceSetPairingStatus
 ********************************************************************************************************/
/*!
 * \brief     This API is used to set the Pairing Status of an RF4CE MSO Device provided after EPG
               Validation.
 *
 * \param[in]  rfRemote_handle  - Device handle for Active Remote whose Pairing status is determined.
 * \param[in]  pairing_status -  Status of pairing (Success,Abort,Full Abort,Failure)
 *
 *  \return        STATUS
 *                 OK, ERROR, FEATURE_NOT_SUPPORTED
 *
 *******************************************************************************************************/

STATUS APIRf4ceSetPairingStatus(USHORT rfRemote_handle,UBYTE pairing_status)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceSetPairingStatus", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_MSO_VALIDATION_SUPPORT
    ret_status = HDISHIM_RFSetPairingStatus(rfRemote_handle, pairing_status);
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceSetPairingStatus", "rfRemote_handle=[%d] pairing_status=[%d] status = [%d]",rfRemote_handle, pairing_status, ret_status));

    return (ret_status);
}

/********************************************************************************************************
 *  Function Name : APIRf4ceGetActiveHandle
 ********************************************************************************************************/
/*!
 * \brief     This API is used to obtain the Handle of the RF device which the user is currently using.
 *            Application can specify the profile id of the device for which it is requesting the handle.
 *
 * \param[in]   profile_id      - RF4CE Profile to which the remote belongs
 * \param[out]  rfRemote_handle - pointer to Device handle for Active Remote
 *
 *  \return        STATUS
 *                 OK, ERROR, FEATURE_NOT_SUPPORTED
 *
 *******************************************************************************************************/
STATUS APIRf4ceGetActiveHandle(USHORT profile_id, USHORT* rfRemote_handle)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceGetActiveHandle", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_RF_RCU_SUPPORT
    ret_status = HDISHIM_RFGetCurrentActiveHandle(profile_id, rfRemote_handle);
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceGetActiveHandle", "profile_type=[%d] status = [%d]", profile_id, ret_status));

    return (ret_status);
}

/********************************************************************************************************
 *  Function Name : APIRf4ceGetBatteryLevel
 ********************************************************************************************************/
/*!
 * \brief     This API is used to get the battery level in percentage of the RF device for the handle specified.
 *
 *
 * \param[in]    rfRemote_handle - Device handle of the device whose battery level is requested.
 * \param[out]   battery_level   - Pointer to the Battery level in percentage.
 *
 *  \return        STATUS
 *                 OK, ERROR, FEATURE_NOT_SUPPORTED
 *
 *******************************************************************************************************/
STATUS APIRf4ceGetBatteryLevel(USHORT rfRemote_handle, USHORT* battery_level)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceGetBatteryLevel", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_RF_RCU_SUPPORT
    ret_status = HDISHIM_RFGetBatteryLevel(rfRemote_handle,battery_level);
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceGetBatteryLevel", "profile_type=[%d] status = [%d]", rfRemote_handle, ret_status));

    return (ret_status);
}

/******************************************************************************
 *  Function Name : APIRf4ceGetNumPairedDevice
 ******************************************************************************/
/*!
 * \brief     This API is used to get the number of RF4CE paired device.
 *
 *
 * \param[in]    None.
 * \param[out]   num_remote   - Pointer to the number of remote paired as return.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceGetNumPairedDevice(USHORT *num_remote)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_RF_RCU_SUPPORT
    HDI_STATUS hdi_status = NOT_OK;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceGetNumPairedDevice", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_RF_RCU_SUPPORT
    if (num_remote == NULL)
    {
        ret_status = ILLEGAL_PARAMETER;
    }
    else
    {
        hdi_status = HDISHIM_RFGetNumPairedDevice(num_remote);
        if (OK == hdi_status)
        {
            ret_status = OK;
        }
        else
        {
            ret_status = NOT_OK;
        }
    }
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceGetNumPairedDevice", "num_remote[%d] status[%d]", *num_remote,ret_status));

    return (ret_status);
}

/******************************************************************************
 *  Function Name : APIRf4ceGetPairedDeviceList
 ******************************************************************************/
/*!
 * \brief     This API is used to get the paired RF4CE device list.
 *
 *
 * \param[in_out]   num_device   - Pointer to the number of RF device.
 * \param[out]      rf_device   -  Pointer to the paired RF device list.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceGetPairedDeviceList(RF4CE_DEVICE *rf_device, USHORT *num_device)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_RF_RCU_SUPPORT
    HDI_STATUS hdi_status = OK;
    HDISHIM_RF_REMOTE *rf_remote = NULL;
    USHORT device_loop = 0;
    MEMORY_TAG paired_device_tag;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceGetPairedDeviceList", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_RF_RCU_SUPPORT
    if ((NULL == rf_device) || (num_device == NULL))
    {
        ret_status = ILLEGAL_PARAMETER;
    }
    else if (OK == CMIMemoryRequest(&paired_device_tag, NO_DISCARD,
                                (*num_device * sizeof(HDISHIM_RF_REMOTE))))
    {
        ret_status = CMIMemoryLock(paired_device_tag, (void **) &rf_remote);
        if ((OK == ret_status) && (NULL != rf_remote))
        {
            memset(rf_remote, 0x00, *num_device * sizeof(HDISHIM_RF_REMOTE));
            hdi_status = HDISHIM_RFGetPairedDeviceList(rf_remote, num_device);
            if (OK == hdi_status)
            {
                for (device_loop = 0; device_loop < *num_device; device_loop ++)
                {
                    rf_device[device_loop].device_handle = rf_remote[device_loop].handle;
                    memcpy(rf_device[device_loop].address,
                        rf_remote[device_loop].address,
                        MAX_RF4CE_DEVICE_ADDRESS_LENGTH);
                }
                ret_status = OK;
            }
            else
            {
                ret_status = NOT_OK;
            }
            (void)CMIMemoryUnlock(paired_device_tag);
        }
        CMIMemoryRelease(paired_device_tag);
    }
    else
    {
        ret_status = NOT_OK;
    }
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceGetPairedDeviceList", "status[%d]",ret_status));

    return (ret_status);
}

/******************************************************************************
 *  Function Name : APIRf4ceUnPairDevice
 ******************************************************************************/
/*!
 * \brief     This API is used to Unpair the RF4CE device.
 *
 *
 * \param[in]    rf_device   -  Pointer to the paired RF4CE device.
 * \param[out]   None.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceUnPairDevice(RF4CE_DEVICE *rf_device)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_RF_RCU_SUPPORT
    HDI_STATUS hdi_status = OK;
    HDISHIM_RF_REMOTE rf_remote = {0};
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceUnPairDevice", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_RF_RCU_SUPPORT
    if (rf_device == NULL)
    {
        ret_status = ILLEGAL_PARAMETER;
    }
    else
    {
        rf_remote.handle = rf_device->device_handle;
        memcpy((char *)rf_remote.address,
                rf_device->address,
                MAX_RF4CE_DEVICE_ADDRESS_LENGTH);
        hdi_status = HDISHIM_RF_UnPairDevice(&rf_remote);
        if (OK == hdi_status)
        {
            ret_status = OK;
        }
        else
        {
            ret_status = NOT_OK;
        }
    }
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceUnPairDevice", "status[%d]",ret_status));

    return (ret_status);
}

/******************************************************************************
 *  Function Name : APIRf4ceGetNetworkInfo
 ******************************************************************************/
/*!
 * \brief     This API is used to get the network info of the RF4CE Control device
 *
 *
 * \param[in]   None

 * \param[out]  RF4CE_CONTROL_NETWORK_INFO *
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceGetNetworkInfo(RF4CE_CONTROL_NETWORK_INFO * network_info)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_RF_RCU_SUPPORT
    HDI_STATUS hdi_status = NOT_OK;
    HDISHIM_RF4CECtrlNetworkInfo hdi_nw_info = {{0}};
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceGetNetworkInfo", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_RF_RCU_SUPPORT
    if (network_info != NULL)
    {
        hdi_status = HDISHIM_GetRF4CENetworkInfo(&hdi_nw_info);
        if (OK == hdi_status)
        {
            network_info->panID = hdi_nw_info.panID;
            network_info->shortAddress = hdi_nw_info.shortAddress;
            memcpy(network_info->address, hdi_nw_info.address, RF4CE_DEVICE_ADDRESS_LENGTH);

            API_SERVMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APIRf4ceGetNetworkInfo",\
                   "panID[%d], shortAddress[%d]", network_info->panID, network_info->shortAddress));

            ret_status = OK;
        }
        else
        {
            API_SERVMON_DBG((CORE_SEVERITY_ERROR, INS_FILE_LINE, "HDISHIM_GetRF4CENetworkInfo call failed hdi_status %d",hdi_status));
            ret_status = NOT_OK;
        }

    }
    else
    {
        API_SERVMON_DBG((CORE_SEVERITY_ERROR, INS_FILE_LINE, "Illegal Parameter"));

        ret_status = ILLEGAL_PARAMETER;
    }
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceGetNetworkInfo", "status[%d]",ret_status));

    return (ret_status);
}


/******************************************************************************
 *  Function Name : APIRf4ceGetAgilityInfo
 ******************************************************************************/
/*!
 * \brief     This API is used to get the agility info of the RF4CE channels
 *
 *
 * \param[in]   none.

 * \param[out]   RF4CE_CONTROL_AGILITY *.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceGetAgilityInfo(RF4CE_CONTROL_AGILITY *agility_info)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_RF_RCU_SUPPORT
    HDI_STATUS hdi_status = NOT_OK;
    HDISHIM_RF4CECtrlAgility hdi_agility_info = {0};
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceGetAgilityInfo", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_RF_RCU_SUPPORT
    if (agility_info == NULL)
    {
        API_SERVMON_DBG((CORE_SEVERITY_ERROR, INS_FILE_LINE, "Illegal Parameter"));
        ret_status = ILLEGAL_PARAMETER;
    }
    else
    {
        hdi_status = HDISHIM_GetRF4CEAgilityInfo(&hdi_agility_info);
        if (OK == hdi_status)
        {
            agility_info->agilityThreshold = hdi_agility_info.agilityThreshold;
            agility_info->transmitFailures = hdi_agility_info.transmitFailures;
            agility_info->currentChan = hdi_agility_info.currentChan;
            agility_info->bkChan1 = hdi_agility_info.bkChan1;
            agility_info->transmitFailureBkChan1 = hdi_agility_info.transmitFailureBkChan1;
            agility_info->bkChan2 = hdi_agility_info.bkChan2;
            agility_info->transmitFailureBkChan2 = hdi_agility_info.transmitFailureBkChan2;

            API_SERVMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APIRf4ceGetAgilityInfo",\
                                       "agilityThreshold[%d], transmitFailures[%d] bkChan1[%d] transmitFailureBkChan1[%d]",
                                       agility_info->agilityThreshold, agility_info->transmitFailures,
                                       agility_info->bkChan1, agility_info->transmitFailureBkChan1));

            API_SERVMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APIRf4ceGetAgilityInfo",\
                                       "bkChan2[%d] transmitFailureBkChan2[%d] currentChan[%d]",
                                       agility_info->bkChan2, agility_info->transmitFailureBkChan2,  agility_info->currentChan));

            ret_status = OK;
        }
        else
        {
            API_SERVMON_DBG((CORE_SEVERITY_ERROR, INS_FILE_LINE, "HDISHIM_GetRF4CEAgilityInfo call failed hdi_status %d", hdi_status));
            ret_status = NOT_OK;
        }
    }
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceGetAgilityInfo", "status[%d]",ret_status));

    return (ret_status);
}


/******************************************************************************
 *  Function Name : APIRf4ceGetDiagnosticsInfo
 ******************************************************************************/
/*!
 * \brief     This API is used to get the diagnostic details of the RF4CE device.
 *
 *
 * \param[in]    rf_device   -  Pointer to the paired RF4CE device.

 * \param[out]   RF4CE_DEVICE_DIAG_INFO.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceGetDiagnosticsInfo(RF4CE_DEVICE *rf_device,RF4CE_DEVICE_DIAG_INFO *diag_info )
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_RF_RCU_SUPPORT
    HDI_STATUS hdi_status = NOT_OK;
    HDISHIM_RF4CE_DEVICE_DIAGNOSTIC_INFO dev_diagnostic;
    ULONG loop = 0;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceGetDiagnosticsInfo", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_RF_RCU_SUPPORT

    if ((NULL == rf_device) || (NULL == diag_info))
    {
        API_SERVMON_DBG((CORE_SEVERITY_ERROR, INS_FILE_LINE, "Illegal Parameter"));
        ret_status = ILLEGAL_PARAMETER;
    }
    else
    {
        memset((void*)&dev_diagnostic,0,sizeof(dev_diagnostic));
        memcpy((char *)dev_diagnostic.address,
                rf_device->address,
                MAX_RF4CE_DEVICE_ADDRESS_LENGTH);
        hdi_status = HDISHIM_GetRF4CE_DeviceDiagnosticInfo(&dev_diagnostic);
        if (OK == hdi_status)
        {
            diag_info->numSupportedProfiles = dev_diagnostic.pairingdeviceInfo.numSupportedProfiles;
            diag_info->sourceNetworkAddress = dev_diagnostic.pairingdeviceInfo.sourceNetworkAddress;
            diag_info->destinationNetworkAddress = dev_diagnostic.pairingdeviceInfo.destinationNetworkAddress;
            diag_info->link_quality = dev_diagnostic.Link_Quality.linkQuality;
            memcpy(diag_info->profileIds,dev_diagnostic.pairingdeviceInfo.profileIds,dev_diagnostic.pairingdeviceInfo.numSupportedProfiles);

            API_SERVMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APIRf4ceGetDiagnosticsInfo",\
                                       "Handle[0x%X] numSupportedProfiles[%d], link_quality[%d]",
                                       rf_device->device_handle,diag_info->numSupportedProfiles, diag_info->link_quality));

            ret_status = OK;

        }
        else
        {
            API_SERVMON_DBG((CORE_SEVERITY_ERROR, INS_FILE_LINE, "HDISHIM_GetRF4CE_DeivceDiagnosticInfo call failed hdi_status %d",hdi_status));
            ret_status = NOT_OK;
        }
    }
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceGetDiagnosticsInfo", "status[%d]",ret_status));

    return (ret_status);
}

/******************************************************************************
 *  Function Name : APIRf4ceResetControlDevice
 ******************************************************************************/
/*!
 * \brief     This API is used to reset the RF4CE control device(STB).
 *             If the input is TRUE, the control device will be reset and also the driver NVRAM will be cleared.ie pairing table info will be cleared.
 *             If the input is FALSE, the control device will be reset and the pairing table will not be changed.
 *
 *
 * \param[in]    reset - TRUE/FALSE - reset the RF4CE control device.
 *
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceResetControlDevice(BOOLEAN reset)
{
    STATUS ret_status = FEATURE_NOT_SUPPORTED;
#ifdef ENABLE_RF_RCU_SUPPORT
    HDI_STATUS hdi_status = NOT_OK;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRf4ceResetControlDevice", "Called by task=%03lu ", CORE_GET_TASK_ID));
#ifdef ENABLE_RF_RCU_SUPPORT

    hdi_status = HDISHIM_ResetRF4CEDevice(reset);
    if (OK != hdi_status)
    {
        API_SERVMON_DBG((CORE_SEVERITY_ERROR, INS_FILE_LINE, "HDISHIM_ResetRF4CEDevice call failed hdi_status %d",hdi_status));
        ret_status = NOT_OK;
    }
    else
    {
        ret_status = OK;
        API_SERVMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "HDISHIM_ResetRF4CEDevice",
                                   "reset[%d]", reset));
    }
#endif /* ENABLE_RF_RCU_SUPPORT */

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRf4ceResetControlDevice", "status[%d]",ret_status));

    return (ret_status);
}


/******************************************************************************
 * Function: FetchAmsDiagnosticInfo
 ******************************************************************************/
 /*!
 *
 * \brief       This function gets the Diagnostic information for AMS module.
 *
 * \param[out]  buf                 Buffer holding the AMS information is filled and sent.
 * \param[in]   buffer_size         Maximum buffer size for the data to be filled.
 *
 * \return      OK                  If successful
 *              ERROR               If inputs are valid, but something else is wrong.
 *
 ******************************************************************************/
static STATUS FetchAmsDiagnosticInfo(UBYTE * buf,USHORT buffer_size)
{
    STATUS status = ERROR;
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {{0}};

    BYTE *buffer = NULL;
    ULONG bytes_written = 0;

    XTIME diag_time = {0,0};
    XUCHAR time_str[25];

    /* Null check is not done for input argument since it is assumed that caller is sending non-null value */
    buffer=(BYTE *)buf;
    memset(buffer,0x0,buffer_size);

    status = APIGetDiagnosticParameter(AMS_DIAG_INFO, &diagnostic_parameter);
    if(OK == status)
    {
        if(TRUE == diagnostic_parameter.ams_diagnostic_info.ams_status)
        {
            bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"AMS : Enabled\n");
        }
        else
        {
            bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"AMS : Disabled\n");
        }


        if(TRUE == diagnostic_parameter.ams_diagnostic_info.last_callback_status)
        {
            bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"Last AMS Forward Status : SUCCESS\n");
        }
        else
        {
            bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"Last AMS Forward Status : FAIL\n");
        }

        bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"Last AMS Forward Time : ");
        diag_time.time = diagnostic_parameter.ams_diagnostic_info.last_callback_time;
        TYPE2STR_Xtime(diag_time, (XUCHAR*)time_str);
        bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,time_str);
        bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"\n");
        bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"AMS Forward Frequency : %d Secs\n", diagnostic_parameter.ams_diagnostic_info.forward_recurrence);
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "FetchAmsDiagnosticInfo", "status = [%d]", status));
    return status;
}

#ifdef WIFI_DEFER_RESET
void APIWifiResetParam(UBYTE device_number)
{
        WifiResetParam(device_number);
}
#endif

void APISetNetflixOutputCopyProtection(BOOLEAN IsBestEffort, BOOLEAN is_best_effort_analog)
{
    SVM_PL_NETFLIX_BLOCK hdcp_payload = {0};
    /*enabling hdcp by default for all netflix playbacks.*/
    hdcp_payload.hdcp_enable = 1;
    hdcp_payload.isBestEffort = IsBestEffort;
    hdcp_payload.is_best_effort_analog = is_best_effort_analog;
    API_SERVMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "APISetNetflixOutputCopyProtection", "Posting SVM_EV_NETFLIX_COPY_PROTECTION to SVM_TASK is_best_effort_analog[%d]", is_best_effort_analog));
    OSQEasyPost(&hdcp_payload, sizeof(SVM_PL_NETFLIX_BLOCK), SVM_EV_QUEUE, OSGetTaskID(),
                            SVM_TASK, SVM_EV_NETFLIX_COPY_PROTECTION);

}

/******************************************************************************
 * Function: APIInterfaceReset
 ******************************************************************************/
 /*!
 *
 * \brief       This function init network reset for a specific interface.
 *
 * \param[out]  NONE.
 * \param[in]   interface to be reset.
 *
 * \return      OK                  If successful
 *              ERROR               If inputs are valid, but something else is wrong.
 *
 ******************************************************************************/

STATUS APIInterfaceReset(UBYTE *iface_name)
{
    STATUS status = NOT_OK;
#if ((defined (TRECK_USED) && !defined (CDI)) || defined (TRECK_DHCP_CLIENT_CDI))
    status = NetworkInterfaceReset(iface_name);
#else
    status = ILLEGAL_FEATURE;
    API_SERVMON_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIInterfaceReset", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIControlHardwareDevices
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 *******************************************************************                                                                                                                                        ***********/

STATUS APIControlHardwareDevices(HDW_CTRL_ACTION action_req)
{
    SVM_PL_HDW_CTRL_ACTION    payload;
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;
    STATUS post_status ,status;
    STATUS return_to_app_status = ERROR;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIControlHardwareDevices", "Called by task=%03lu action_req = %d", CORE_GET_TASK_ID, action_req));

    /* Set payload information */
    payload.dev_action = action_req;

    /*
     * IPDTH-21380 - On exit from OTT App, ENGAPISystemOpenAllMediaDevice() calls APIControlHardwareDevices(HDW_CTRL_ACTION_OPEN_MEDIA_DEVICES).
     * Previously, APIControlHardwareDevices() posts SVM_EV_HDW_CTRL_ACTION message
     * via OSQEasyPostSync() which has a default timeout of 100ticks (OS_SYNC_POST_TIMEOUT).
     * SHIMDEVSHARE_ReopenDevices() gets called from ActionControlHardwareDevices() under case HDW_CTRL_ACTION_OPEN_MEDIA_DEVICES:
     * If SHIMDEVSHARE_ReopenDevices() takes > 100ticks, then OSQEasyPostSync(SVM_EV_HDW_CTRL_ACTION) gets timed out
     * before SHIMDEVSHARE_ReopenDevices() actually returns. Thus APIControlHardwareDevices() returns NOT_OK.
     * From ENGAPISystemOpenAllMediaDevice(), ENGAPIPREINTOTTAPP_ApplyOTTCacheSettings() gets called to save the volume/mute changes done in OTT App.
     * Also, ENGAPIPREINTOTTAPP_ApplyOTTCacheSettings() gets called only if APIControlHardwareDevices() returns OK.
     * To avoid this, OSQEasyPostSyncTimeout() is now called with HDW_CTRL_MSG_SYNC_POST_TIMEOUT to ensure
     * all cdi devices are reopened before the specified timeout and SHIMDEVSHARE_ReopenDevices() return Ok.
     */
	/* Post message */
    post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_HDW_CTRL_ACTION), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
         SVM_EV_HDW_CTRL_ACTION, &ret_ev, &returned_payload, sizeof(returned_payload), HDW_CTRL_MSG_SYNC_POST_TIMEOUT);

    if (post_status == OK)
    {
         return_to_app_status = returned_payload.status;
    }
    status = ConvertHDIAPIStatus(STAT_DRIVE, return_to_app_status);

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIControlHardwareDevices","post_status = %u return_to_app_status = %u status = %u", post_status, return_to_app_status, status));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIControlHardwareDevices", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIXSwitchSystemModeExternal
 *  Description   : Switching SystemMode Helper to external app mode
 *
 *  Parameters    : none
 *  Changes       : Switching the systemmode helper to external mode
 *  Returns       : STATUS : OK : audio resource enabled
 *                           NOT_OK : error in re-enabling the audio resource
 *                           ILLEGAL_FEATURE : action not supported
 *
 *******************************************************************************************/

STATUS APIXSwitchSystemModeExternal(void)
{
        SVM_PL_SWITCH_XSYSTEM_MODE    payload = { 0xFF };
        SVM_PL_SYNC_RETURN returned_payload = { ERROR };
        ULONG ret_ev = ERROR;
        STATUS post_status = ERROR,status = ERROR;
        STATUS return_to_app_status = ERROR;


        API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIXSwitchSystemModeExternal", "Called by task=%03lu ", CORE_GET_TASK_ID));

        /* Set payload information */
        payload.system_mode = XSYSTEM_EXTERNAL_APP_MODE;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_SWITCH_XSYSTEM_MODE), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
             SVM_EV_SWITCH_XSYSTEM_MODE, &ret_ev, &returned_payload, sizeof(returned_payload), SWITCH_XSYSTEM_MODE_TIMEOUT);

        if (post_status == OK)
        {
             return_to_app_status = returned_payload.status;
        }

        status = ConvertHDIAPIStatus(STAT_DRIVE, return_to_app_status);

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIXSwitchSystemModeExternal","post_status = %u return_to_app_status = %u status = %u", post_status, return_to_app_status, status));

        API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIXSwitchSystemModeExternal", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

        return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIXSwitchSystemModeApp
 *  Description   : Switching SystemMode Helper to app mode
 *
 *  Parameters    : none
 *  Changes       : Switching the systemmode helper to App mode
 *  Returns       : STATUS : OK : audio resource enabled
 *                           NOT_OK : error in re-enabling the audio resource
 *                           ILLEGAL_FEATURE : action not supported
 *
 *******************************************************************************************/

STATUS APIXSwitchSystemModeApp(void)
{
    SVM_PL_SWITCH_XSYSTEM_MODE    payload = { 0xFF };
    SVM_PL_SYNC_RETURN returned_payload = { ERROR };
    ULONG ret_ev = ERROR;
    STATUS post_status = ERROR,status = ERROR;
    STATUS return_to_app_status = ERROR;

        API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIXSwitchSystemModeApp", "Called by task=%03lu ", CORE_GET_TASK_ID));

        /* Set payload information */
        payload.system_mode = XSYSTEM_APP_MODE;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_SWITCH_XSYSTEM_MODE), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
             SVM_EV_SWITCH_XSYSTEM_MODE, &ret_ev, &returned_payload, sizeof(returned_payload), SWITCH_XSYSTEM_MODE_TIMEOUT);

        if (post_status == OK)
        {
             return_to_app_status = returned_payload.status;
        }

        status = ConvertHDIAPIStatus(STAT_DRIVE, return_to_app_status);

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIXSwitchSystemModeApp","post_status = %u return_to_app_status = %u status = %u", post_status, return_to_app_status, status));

        API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIXSwitchSystemModeApp", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

        return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIReacquireAudioResources
 *  Description   : Interface to enable the audio resource, it will re-acquire the
 *                  audio resources and re-start the audio decoding only if was
 *                  previously freed by APIReleaseAudioResources
 *
 *  Parameters    : none
 *  Changes       : re-acquires the audio resources and resumes audio decoding
 *  Returns       : STATUS : OK : audio resource enabled
 *                           NOT_OK : error in re-enabling the audio resource
 *                           ILLEGAL_FEATURE : action not supported
 *
 ********************************************************************************                                                                                                                                        ***********/

STATUS APIReacquireAudioResources(void)
{
    SVM_PL_SYNC_RETURN returned_payload;
    STATUS post_status = NOT_OK;
    STATUS status = NOT_OK;
    ULONG ret_ev;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIReacquireAudioResources", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
    /* Post message */
    post_status = OSQEasyPostSyncTimeout(NULL, 0, SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
         SVM_EV_AUDIO_RESOURCE_REACQUIRE, &ret_ev, &returned_payload, sizeof(returned_payload), AUDIO_RESOURCE_ACQ_REL_TIMEOUT);

    if (post_status == OK)
    {
         status = returned_payload.status;
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIReacquireAudioResources","post_status = %u status = %u ", post_status, status));
#else
    status = ILLEGAL_FEATURE;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIReacquireAudioResources", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIReleaseAudioResources
 *  Description   : Interface to free the audio resource, it will stop the
 *                  audio decoding and release the audio resources.
 *
 *  Parameters    : none
 *  Changes       : stops the audio decoding and releases the audio resources
 *  Returns       : STATUS : OK : audio resource released
 *                           NOT_OK : error in releasing the audio resource
 *                           ILLEGAL_FEATURE : action not supported
 *
 ********************************************************************************                                                                                                                                        ***********/

STATUS APIReleaseAudioResources(void)
{
    SVM_PL_SYNC_RETURN returned_payload;
    STATUS post_status = NOT_OK;
    STATUS status = NOT_OK;
    ULONG ret_ev;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIReleaseAudioResources", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
    /* Post message */
    post_status = OSQEasyPostSyncTimeout(NULL, 0, SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
         SVM_EV_AUDIO_RESOURCE_RELEASE, &ret_ev, &returned_payload, sizeof(returned_payload), AUDIO_RESOURCE_ACQ_REL_TIMEOUT);

    if (post_status == OK)
    {
         status = returned_payload.status;
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIReleaseAudioResources","post_status = %u status = %u ", post_status, status));
#else
    status = ILLEGAL_FEATURE;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIReleaseAudioResources", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetAudioResourcesReleaseStatus
 *  Description   : Interface to get the audio resource released status
 *
 *  Parameters .  : is_released [out] - status of audio resource release
 *
 *  Changes       : none
 *  Returns       : STATUS : OK : ENABLE_AUDIO_RESOURCES_RELEASE enabled
 *                           ILLEGAL_FEATURE : ENABLE_AUDIO_RESOURCES_RELEASE not enabled
 *
 ******************************************************************************/
STATUS APIGetAudioResourcesReleaseStatus(BOOLEAN *is_released)
{
    STATUS status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAudioResourcesReleaseStatus", "Called by task=%03lu ", CORE_GET_TASK_ID));

#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
    *is_released = IsAudioResourcesReleased();
    status = OK;
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIGetAudioResourcesReleaseStatus","is_released = %u", *is_released));
#else
    status = ILLEGAL_FEATURE;
#endif

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetAudioResourcesReleaseStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/******************************************************************************
*  Function Name  : APISetHDCPCopyProtection
*  Description    : Enables or disables HDCP(High bandwidth Digital Content Protection)
*  Parameters     : XCONNECTION xconnection(IN): Xconn id
*                   BOOLEAN enable_hdcp(IN) :HDCP protection enable or disable
*  Returns        : None
*
******************************************************************************/
void APISetHDCPCopyProtection(XCONNECTION xconnection, BOOLEAN enable_hdcp)
{
#ifdef HDTV
    SVM_PL_CCI_BLOCK hdcp_payload = {0};
    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetHDCPCopyProtection", "Called by task=%03lu ", CORE_GET_TASK_ID));

    hdcp_payload.xconn = xconnection;
    hdcp_payload.hdcp_enable = enable_hdcp;
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APISetHDCPCopyProtection", "Posting SVM_EV_CCI_COPY_PROTECTION to SVM_TASK enable_hdcp[%d]", enable_hdcp));
    /* Post message */
    OSQEasyPost(&hdcp_payload, sizeof(SVM_PL_CCI_BLOCK), SVM_EV_QUEUE, APP_TASK,
                                SVM_TASK, SVM_EV_CCI_COPY_PROTECTION);

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetHDCPCopyProtection", "Called by task=%03lu ", CORE_GET_TASK_ID));
#endif /* HDTV */
}

/******************************************************************************
*  Function Name : APIConfigureCompositePort
*  Description   : Enables or disables composite video and audio
*  Parameters    : BOOLEAN enable_composite(IN) :enable or disable composite port
*  Returns       : STATUS : OK : on Success
 *                          NOT_OK : on Failure
*
******************************************************************************/
STATUS APIConfigureCompositePort(BOOLEAN enable_composite)
{
    STATUS ret_status = NOT_OK;
    HDI_STATUS hdi_status = NOT_OK;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIConfigureCompositePort", "Called by task=%03lu ", CORE_GET_TASK_ID));

    /* Configure Video for composite */
    hdi_status = HDISHIM_ConfigureDencOutput(enable_composite);
    if(OK != hdi_status)
    {
        API_SERVMON_DBG((CORE_SEVERITY_ERROR, INS_FILE_LINE, "HDISHIM_ConfigureDencOutput call failed hdi_status %d",hdi_status));
        ret_status = NOT_OK;
    }
    else
    {
        /* Configure Audio for composite */
        hdi_status = HDISHIM_ConfigureAudioOutput(enable_composite);
        if(OK != hdi_status)
        {
            API_SERVMON_DBG((CORE_SEVERITY_ERROR, INS_FILE_LINE, "HDISHIM_ConfigureAudioOutput call failed hdi_status %d",hdi_status));
            ret_status = NOT_OK;
        }
        else
        {
            ret_status = OK;
            API_SERVMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "HDISHIM_ConfigureAudioOutput",
                                   "enable_composite[%d]", enable_composite));
        }
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIConfigureCompositePort", "status[%d]",ret_status));

    return (ret_status);
}

/****************************************************************************
 *
 *  Function Name : APIEnableGFXClients
 *  Description   : Enables/Disables the graphics operations from MW clients like
 *                  Covert/Overt Finger Print, Subtitle, Teletext etc.
 *
 *  Arguments In  : gfx_actions_enable       TRUE: enable GFX Client actions,
 *                                           FALSE: disable GFX Client actions
 *  Modifies      : Resumes or Suspends Graphics actions from MW Graphics clients
 *
 *  Returns       : STATUS : OK if able to Resumes or Suspends Graphics actions
 *                           NOT_OK : if not able to Resumes or Suspends Graphics actions
 *
 ******************************************************************************/
STATUS APIEnableGFXClients(BOOLEAN gfx_actions_enable)
{
    SVM_PL_CONTROL_GFX_CLIENTS    payload = {FALSE};
    SVM_PL_SYNC_RETURN returned_payload = {NOT_OK};
    STATUS post_status = NOT_OK;
    STATUS status  = NOT_OK;
    ULONG ret_ev = 0;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIEnableGFXClients", "Called by task=%03lu gfx_clients_enable = %d", CORE_GET_TASK_ID, gfx_actions_enable));

    /* Set payload information */
    payload.enable = gfx_actions_enable;

    /* Post message */
    post_status = OSQEasyPostSync(&payload, sizeof(SVM_PL_CONTROL_GFX_CLIENTS), SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
         SVM_EV_CONTROL_GFX_CLIENTS, &ret_ev, &returned_payload, sizeof(returned_payload));

    if ( (post_status == OK) &&
         (returned_payload.status == OK) )
    {
         status = returned_payload.status;
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIEnableGFXClients","post_status = %u return status = %u", post_status, status));

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIEnableGFXClients", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/******************************************************************************/
/*!
 *  brief               This function is used to play the pcm data through PCM player
 *  param[in]           pcm_play_data               PCM data
 *  return              STATUS
 *                        OK                         Play successful.
 *                        FEATURE_NOT_SUPPORTED      Feature is not supported.
 *
 ******************************************************************************/
STATUS APIPcmPlayerInjectData(PCM_AUDIO_DATA pcm_data)
{
    STATUS status = FEATURE_NOT_SUPPORTED;
    PCM_Data pcmData;

    pcmData.channels = pcm_data.channels;
    pcmData.length = pcm_data.length;
    pcmData.pcmBuffer = pcm_data.pcm_buffer;
    pcmData.sampleRate = pcm_data.sample_rate;
    pcmData.sampleSize = pcm_data.sample_size;

    status = HDISHIM_PcmPlayerInjectData(&pcmData);

    return status;
}

/******************************************************************************/
/*!
 *  brief               This function is used to stop the pcm data being played
 *  param[in]           inject_mode = TRUE, stop the pcm data injection
                        FALSE, stop player
 *  return              STATUS
 *                        OK                         Play successful.
 *                        FEATURE_NOT_SUPPORTED      Feature is not supported.
 *
 ******************************************************************************/
STATUS APIPcmPlayerStopInjectingData(void)
{
    STATUS status = FEATURE_NOT_SUPPORTED;
    status = HDISHIM_PcmPlayerStopInjectingData();
    return status;
}

