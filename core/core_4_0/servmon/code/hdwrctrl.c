/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : HARDWARE CONTROL
*  File Name        : hdwrctrl.c
*  Author           : DMV
*  Originated       : 30/01/96 18:30:49
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.112  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:42  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdbool.h"
#endif

#ifdef CDI
#include <unistd.h>
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdifront.h"
#include "hx_vcr.h"
/* GET - IP CQ1134276 */
#include "hdiipstr.h"
#include "hdivideo.h"

#ifdef CDI
#include "hdishim_pvr.h"
#include "hdishim_common.h"
#include "shimip.h"
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apihdtv.h"
#include "apierror.h"
#include "api_cmm.h"
#include "apiplay.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apisienq.h"

#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "apirtc.h"

/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "svmevent.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dvb.h"
#include "rtc.h"
#include "diagerror.h"
#include "core_cfg.h"
#include "coredbg.h"
#include "dldevent.h"
#include "netutils.h"
#include "dldcore.h"
#include "hnsm_common.h"
#include "nwctrl.h"
#include "dbconfig.h"

#if (((defined(IP_VOD_PLAYER_USED)) || (defined (ENABLE_HTTP_PLAYER))) && defined(CDI))
#include "cmi_cmm.h"
#include "play.h"
#endif
#include "svmdiags.h"
#ifdef SERVICE_GRP_DISCOVERY
#include "servgrp.h"
#endif /* SERVICE_GRP_DISCOVERY */

/* Intramodule includes */
#include "svmcmpnt.h"
#include "svmerrs.h"
#include "apihdtv.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svmmain.h"
#include "svmnvram.h"
#include "res_mang.h"
#include "fro_prod.h"
#include "stepscan.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "dbm_if.h"
#include "coresock.h"
#include "eitscan.h"
#include "diagerror.h"
#include "svmconfigtable.h"
#ifdef ENABLE_SATCR_SUPPORT
#include "satcr.h"
#endif
#include "svmmhsi.h"
#ifdef ENABLE_MHC_SDLM_CLIENT
#include "svmsdlm.h"
#endif /* ENABLE_MHC_SDLM_CLIENT */

#ifdef ENABLE_NWFILE_PLAYBACK
#include "nwf_prod.h"
#endif


#ifdef ENABLE_MEDIA_GATEWAY
#include "svmhnsm.h"
#endif

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#include "svmhybrid.h"
#endif
#include "svmenc.h"
#ifdef ENABLE_FEATURE_IBSI_RMD
#include "svmrmd.h"
#endif
#ifdef ENABLE_HOME_TS_UPDATE
#include "svmhtupdate.h"
#endif

#ifdef ENABLE_DAI_SDK_SESSION
#include "api_dai_sdk.h"
#endif
#include "xsystem_mode.h"
#include "shim_init.h"

#define  EXTENDED_LNB_CONFIG_SUPPORTED
#ifdef ENABLE_SATCR_SUPPORT
#ifndef LOADER_SATCR_USER_BAND_FREQ_MULTIPLICATION_FACTOR
    /*
     * CQ492759 NDS loader
     * Only Astro and Viasat will override this macro because Astro and Viasat
     * loader expects user_band_freq in KHz(Note: irrespective of NDS or Third party loader
     * these two projects have to override(add in project defines.mk) this value as 1)
     *
     * All other the projects should NOT specify this value in defines.mk and other projects
     * should use the default value 10.
     * Example:
     * When user band frequency is 1210000 KHz,
     * 1. If multiplication factor is 10, the frequency stored in FDCA 121000 (multiples of 10 KHz)
     *    - For all projects (except Viasat, Astro)
     *
     * 2. If multiplication factor is 1, the frequency stored in FDCA 1210000 KHz
     *    Note: Only for Astro and Viasat(irrespective of NDS and Non NDS loader)
     */
#define LOADER_SATCR_USER_BAND_FREQ_MULTIPLICATION_FACTOR (10)
#endif /*LOADER_SATCR_USER_BAND_FREQ_MULTIPLICATION_FACTOR*/
#endif

#ifdef ENABLE_FTM_SUPPORT
#include "apiftm.h"
#include "ftm.h"
#endif


#ifdef CORE_APP_PERFORMANCE_SYS_LOGS
#include <syslog.h>

#define CORE_APP_PERFORMANCE_MIL_SYS_LOGS(fmt, rest...)    syslog(LOG_INFO, "MIL " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define CORE_APP_PERFORMANCE_MIL_SYS_LOGS(fmt, rest...)
#endif


extern STATUS ConvertApiFecRatesToHdiSpreadingFactor(UBYTE spreading_factor, FEC_RATES *fec_rate);
extern BOOLEAN IsHomeNetwork(USHORT ts_network_id);
extern HDI_STATUS RefHDIGetVideoStatus(VIDEO_STATUS *v_status_p);

/* MFN related defined */
#define MFN_BEST_FREQ_INDEX          (0)
#define MAX_SIZE_BY_SINGLE_BYTE      (256) /* Size is of 1 byte. So, 2^8 = 256. */
#define MAX_NUM_FREQ_IN_FLD          (MAX_SIZE_BY_SINGLE_BYTE / (sizeof(ULONG))) /* Size of Freq is ULONG. So, 256/4 = 64. */


/* modulation defines for the private satellite delivery descriptor */

#define QPSK                        1
#define BPSK                        2
#define MOD_8PSK                    2  /* BPSK is used in DVB-S and MOD_8PSK used in DVB-S2 */
#define QPSK_SPECTRUM_INVERT        17
#define BPSK_SPECTRUM_INVERT        18

/* masks to allowing piggy-backing on xconn notify_client UBYTE */
#define NOTIFY_PSC_TRUE_MASK        0x01
#define TUNE_ERROR_SENT_MASK        0x02

#define ORBITAL_POSITION_INVALID            0xFFFF
#define ORBITAL_POSITION_NOT_USED_IN_LNB    0xFFFE

#define MAX_SIZE_BY_SINGLE_BYTE      (256) /* Size is of 1 byte. So, 2^8 = 256. */
#define MAX_NUM_FREQ_IN_FLD          (MAX_SIZE_BY_SINGLE_BYTE / (sizeof(ULONG))) /* Size of Freq is ULONG. So, 256/4 = 64. */


#define OSC_FREQ_LO1 9750000 /*in KHZ*/
#define OSC_FREQ_LO2   10600000/*in KHZ*/
#define SW_POINT  11701000 /*in KHZ*/
/* LNB_LOWER_FREQUENCY = minimum of non zero frequencies */
#define LNB_LOWER_FREQUENCY(freq1, freq2)( ( ( (freq1) < (freq2) && (freq1) ) || (!freq2)) ? (freq1) : (freq2) )
/* LNB_HIGHER_FREQUENCY = maximum of two frequencies where max possible value is
0xFFFF for freq2. freq1 cannot be greater than or equal to 0xFFFF */
#define LNB_HIGHER_FREQUENCY(freq1, freq2)( ( ((freq1) > (freq2) && (freq1 < 0xFFFF)) || (freq2==0xFFFF)) ? (freq1) : (freq2) )

/* GET IP CQ1134276 */
#define NUM_OF_BYTES_IN_IPV4        4

#ifndef MW_MAX_TUNERS
#define MAX_SAT_FE          4      /* It has to taken from Engine Client Config */
#else
#define MAX_SAT_FE MW_MAX_TUNERS
#endif

LNB_PARAMS_EX lnb_params_ex [ NUMBER_OF_LNBS_SUPPORTED ] =
{
    {(UBYTE)LNB_TYPE_UNKNOWN, 0, 0, 0, 0, (BOOLEAN)0, 0, 0, (UBYTE)SELECT_LNB_NONE,0,(POLARISATION_MODES)0, LNB_22KHZ_TONE_INVALID},
    {(UBYTE)LNB_TYPE_UNKNOWN, 0, 0, 0, 0, (BOOLEAN)0, 0, 0, (UBYTE)SELECT_LNB_NONE,0,(POLARISATION_MODES)0, LNB_22KHZ_TONE_INVALID},
    {(UBYTE)LNB_TYPE_UNKNOWN, 0, 0, 0, 0, (BOOLEAN)0, 0, 0, (UBYTE)SELECT_LNB_NONE,0,(POLARISATION_MODES)0, LNB_22KHZ_TONE_INVALID},
    {(UBYTE)LNB_TYPE_UNKNOWN, 0, 0, 0, 0, (BOOLEAN)0, 0, 0, (UBYTE)SELECT_LNB_NONE,0,(POLARISATION_MODES)0, LNB_22KHZ_TONE_INVALID}
};

static BOOLEAN f_all_devices_closed = FALSE;

LNB_FOR_TUNER lnb_selected_for_tuner [ MAX_SAT_FE ] = {{INVALID_DEVICE, NUMBER_OF_LNBS_SUPPORTED},
                                                       {INVALID_DEVICE, NUMBER_OF_LNBS_SUPPORTED},
                                                       {INVALID_DEVICE, NUMBER_OF_LNBS_SUPPORTED},
                                                       {INVALID_DEVICE, NUMBER_OF_LNBS_SUPPORTED}};
BOOLEAN multiple_lnb_support;

#ifdef CORE_CONFIG_TABLE_ARRAY
extern STATUS CLIENT_GetIptvCommonTableList(USHORT **table_array_ptr, USHORT *table_array_size);
#endif

UBYTE GetDiseqcDataByteByProd(DEVICE_NO prod_dev_no);
void SetLNBNoForProd(DEVICE_NO prod_dev_no, UBYTE lnb);
void SetDiseqcDataByteForProd(DEVICE_NO prod_dev_no, UBYTE databyte);

/* LNB configuration is common for all frontends */
LNB_PARAMS xc_lnb_config = {
    0,        /* LO1 */
    0,        /* LO2 */
    0,        /* Switch point */
    FALSE    /* Inverts spectrum */
};

/* the following static const types defined for signal margin calculation */

typedef struct
{
    USHORT start_x;
    USHORT start_y;
    USHORT gradient;
} LINE;

#ifdef MFN_SCAN
/* In pvr mode we have 2 xconnection for each service i.e live & RB
   So making array of this CURRENT_TS_MFN_LIST */
typedef struct current_ts_mfn_list
{
  SERVICE_REF service_ref;
  DELIVERY_DESC current_ts_delivery;
  BOOLEAN select_best_freq;
  USHORT current_freq_index;
  USHORT num_of_freq;
  XCONNECTION xconn;
  ULONG freq_list[MAX_NUM_FREQ_IN_FLD];
}CURRENT_TS_MFN_LIST;

static CURRENT_TS_MFN_LIST f_current_ts_info[MAX_XCONNECTIONS];
#endif

static const LINE approx_line[7] =
{/* start_x     start_y     gradient    */
     {0,        0x13A8,     0x075},
     {20,        0x12BE,     0x0AD},
     {40,        0x1164,     0x103},
     {60,        0x0F5E,     0x189},
     {80,        0x0C4B,     0x25D},
    {100,        0x0792,     0x3AA},
    {NOT_USED,   0x003F,     NOT_USED}
};

static const UBYTE log_base_2[8] =
{
    /* log(1.000) x 0x100 */    0x00,
    /* log(1.125) x 0x100 */    0x2C,
    /* log(1.250) x 0x100 */    0x52,
    /* log(1.375) x 0x100 */    0x76,
    /* log(1.500) x 0x100 */    0x96,
    /* log(1.625) x 0x100 */    0xB3,
    /* log(1.750) x 0x100 */    0xCF,
    /* log(1.875) x 0x100 */    0xE8
};

static const UBYTE minimum_snr[13] =
{
    /* FEC_1_2 */ 45,
    /* FEC_2_3 */ 50,
    /* FEC_3_4 */ 55,
    /* FEC_5_6 */ 60,
    /* FEC_7_8 */ 64,
/* The below values are required for DVB S2 QPSK FEC support*/
    /*FEC_1_3 */  5,
    /*FEC_1_4 */  7,
    /*FEC_2_4 */  0,
    /*FEC_2_5 */  7,
    /*FEC_3_5 */  14,
    /*FEC_4_5 */  26,
    /*FEC_8_9 */  37,
    /*FEC_9_10 */ 38
}; /* DVB defined values for min Eb/No for FEC rates to achieve a QEF signal */

/* TUNE qualifier*/
ULONG current_tune_qualifier = 0;

/* LNB - DiSEqC1.0 - configuration backup */

DISEQC_FOR_TUNER diseqc10_switch_databyte [ MAX_SAT_FE ] =  {{INVALID_DEVICE, 0 },
                                                            {INVALID_DEVICE, 0 },
                                                            {INVALID_DEVICE, 0 },
                                                            {INVALID_DEVICE, 0 }};
DISEQC_SWITCH_MODE diseqc_switch_mode;
DELIVERY_DESC download_tp_delivery_desc;
USHORT download_tp_orbital_position = ORBITAL_POSITION_INVALID;
UBYTE download_tp_west_east_flag;
UBYTE download_tp_orbital_position_updated_by_ssu = (UBYTE)FALSE;

extern SVM_TIMER svm_timers_array[MAX_TIMERS_SVM];

BOOLEAN g_22KHzOnOffFlag = TRUE; /* Set to TRUE for automatic inclusion of High LO */
extern OS_EVENT *g_lnb22khzflag_mutex;

extern XC_IPFE_PRODUCER xc_ip_frontends[CORE_MAX_NUM_NW_FE];
extern XC_NWFILE_PRODUCER xc_mem_frontends[CORE_MAX_NUM_NW_FE];
extern XC_FRONTEND_PRODUCER xc_rf_frontends[CORE_MAX_NUM_RF_FE];

#ifdef CDI
LONG global_socket_desc = -1; /* This will contain the scoket descriptor used for all xconnection. */
#endif

/* function prototypes */
ULONG ConvertBCD(ULONG BCD_value);
static void EnterSignalLocked(CORE_CONNECTION *pcc);
static void EnterSignalNotLocked(CORE_CONNECTION *pcc);
static void EnterNoSignalLock(CORE_CONNECTION *pcc);
static void ReturnNoSignalLock(CORE_CONNECTION *pcc);
static STATUS MFN_FrontEndLocked(XCONNECTION xconnection);
static STATUS MFN_TryNextBestFrequency(CORE_CONNECTION *pcc);
static BOOLEAN IsMFNAvailableForCurrentTS(XCONNECTION xconn);


static BOOLEAN IsMFNTuneInProgress(XCONNECTION xconn);
#ifdef MFN_SCAN
static STATUS MFN_GetFreeSlotOfXconn(CURRENT_TS_MFN_LIST **current_ts_info_ptr);
static STATUS MFN_LocateSlotOfXconn(XCONNECTION xconn,CURRENT_TS_MFN_LIST **current_ts_info_ptr);
#endif


#ifdef ENABLE_NWFILE_PLAYBACK
static HDI_STATUS RequestNwFileLock_Generic(XC_NWFILE_PRODUCER *nw_prod);
static HDI_STATUS RequestNwFileLock_Multicast(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
static void NotifyNewTransportStreamEvent(CORE_CONNECTION *pcc, ULONG event);

#endif

static void SetTuneRequestState(XC_FRONTEND_PRODUCER * pprod, TUNE_REQUEST_STATE current_state);
static void SetHardwareState(XC_FRONTEND_PRODUCER * pprod, HARDWARE_STATE current_state);
static void SetInternalStates(CORE_CONNECTION *pcc);

static HDI_STATUS RequestIPLock(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
static HDI_STATUS RequestSatGenericLock(XC_FRONTEND_PRODUCER *pprod, DELIVERY_DESC *delivery); /* RAYSAT_TUNING_SUPPORT */
static HDI_STATUS RequestSatLock(XC_FRONTEND_PRODUCER *pprod, DELIVERY_DESC *delivery,  TRANSPORT_REF *transport_ref, XCONNECTION xconn);
static HDI_STATUS RequestCableLock(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
static HDI_STATUS RequestDTTVLock(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
static HDI_STATUS RequestATSCTerrestrialLock(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery);
static STATUS CheckForValidIF(ULONG local_osc_freq, ULONG signal_freq);

static HDI_STATUS SetupLnb(XC_FRONTEND_PRODUCER *pprod,
                            ULONG signal_frequency,
                            UBYTE polarisation,
                            ULONG *local_osc_frequency,
                            LNB_PARAMS_EX *lnb_config);

STATUS ConvertApiQamToHdiQamType(UBYTE modulation, CABLE_QAM_MODE *qam);
HDI_STATUS SendDiseqcCommand(DEVICE_NO tuner_id,
                                ULONG selected_lnb,
                                BOOLEAN activate22KHztone,
                                UBYTE polarisation);

extern STATUS ConvertAPIDiSEqCModeToFDCADiSEqCMode(DISEQC_SWITCH_MODE diseqc_mode, UBYTE *fd_diseqc_mode);

DISEQC_SWITCH_MODE GetDiSEqCSwitchMode(void);
static STATUS ActionIPFrontEndStatus(XCONNECTION xconnection);
STATUS UpdateLNBParamsInFDCA(UBYTE lnb_number);
STATUS UpdateDiSEqCInfoInFDCA(UBYTE diseqc_port, UBYTE polarisation, UBYTE lnb_band_selection);
STATUS UpdateLNBAndDiseqcParamsInFDCA(DELIVERY_DESC *delivery_desc);
void UpdateFreqInFDCAFromNITSuppSection(SERVICE_REF *transport_ref, DELIVERY_DESC *delivery_desc);
extern void GetTerrestrialDLDServRef(SERVICE_REF *dld_serv_ref);

#ifdef CDI
extern BOOLEAN IsIpAddressAcquired(void);

static void PrepareIP_FilterList(IP_ADDRESS_FILTER_LIST *ip_filter_list,
                          IP_ADDRESS_DESC *stream_info);
static STATUS ValidateProducer(XCONNECTION xconn, CORE_CONNECTION **pcc);

static STATUS JoinMulticastAddressMemoryFrontend(LONG socket_desc, BYTE* ip_address);
static STATUS JoinMulticastAddressIPFrontend(LONG socket_desc, BYTE* ip_address);
STATUS DropMulticastAddressMemoryFrontend(LONG socket_desc, BYTE* ip_address);
STATUS DropMulticastAddressIPFrontend(LONG socket_desc, BYTE* ip_address);

static STATUS CheckAndCreateGlobalSocket(void);
static BOOLEAN CompareStreamInfo(IP_STREAM_INFORMATION *temp_ip_stream_info,IP_STREAM_INFORMATION *ip_stream_info);

static HDI_STATUS RemoveGroup(DEVICE_NO device_no,
                                 DropMulticastAddress cb_func,
                                 IP_STREAM_INFORMATION *ip_stream_info,
                                 IP_DELIVERY *ip_delivery_desc_ptr,
                                 SHORT *free_index);

static HDI_STATUS RemoveGroupFromFrontend(DEVICE_NO device_no,
                                        DropMulticastAddress cb_func,
                                        IP_ADDRESS_DESC *stream_info);

static HDI_STATUS AddGroupToFrontend(DEVICE_NO device_no,
                                          JoinMulticastAddress cb_func,
                                          IP_ADDRESS_DESC *stream_info);

static SHORT FindIPStreamwithStreamingId(IP_STREAM_INFORMATION *temp_ip_stream_info,UBYTE stream_type);
static SHORT FindFreeIPStreamSlot(IP_STREAM_INFORMATION *ip_stream_info);

static void AddStreamToXconnectionToProd(CORE_CONNECTION *pcc,
                                                IP_STREAM_INFORMATION *prod_stream_info,
                                                IP_STREAM_INFORMATION* ip_stream_info,
                                                JoinMulticastAddress cb_func);


static void RemoveSpecificIPStreamFromXconnectionFromProd(CORE_CONNECTION *pcc,
                                                                      UBYTE stream_type,
                                                                      IP_STREAM_INFORMATION *ip_stream_info,
                                                                      DropMulticastAddress cb_func);

static STATUS RemoveAllStreamFromXconnectionFromProd(CORE_CONNECTION *pcc,
                                                                IP_STREAM_INFORMATION *ip_stream_info,
                                                                DropMulticastAddress cb_func);

static STATUS RemoveAllStreamFromProducer (void);
static STATUS AddAllStreamToProducer (void);
static STATUS AddAllStreamInfoToProd(DEVICE_NO device_no,
                                                                      PRODUCER_DEV_TYPE prd_dev_type,
                                                                      IP_STREAM_INFORMATION *ip_stream_info,
                                                                      JoinMulticastAddress cb_func);

static STATUS RemoveAllStreamInfoFromProd (DEVICE_NO device_no,
                                                                                    IP_STREAM_INFORMATION * prod_stream_info,
                                                                                    DropMulticastAddress cb_func);

static STATUS FrontendRequestIPLock(DEVICE_NO device_no,
                                                                      IP_ADDRESS_DESC *stream_info,
                                                                      ACTION_TYPE action);

static STATUS GetMulticastAddrInfo(XCONNECTION xconnection, UBYTE stream_type, IPADDRESS_AND_PORT *multicast_addr);
#endif

static DTTV_CARRIER_MODE DTTVConvertApiToHdiCarrierMode(UBYTE transmission_mode);
static DTTV_GUARD_INTERVAL DTTVConvertApiToHdiGuardInterval(UBYTE guard_interval);

#ifndef ENABLE_ISDBTb_SUPPORT
static DTTV_BANDWIDTH DTTVConvertApiToHdiBandwidth(UBYTE bandwidth);
static DTTV_QAM_MODE DTTVConvertApiToHdiQam(UBYTE constellation);
static DTTV_CODE_RATE DTTVConvertApiToHdiCodeRate(UBYTE code_rate_hi);
static DTTV_HIERARCHY DTTVConvertApiToHdiHierarchy(UBYTE hierarchy_info);
static DTTV_IN_OUT_MODE DTTVConvertApiToHdiIoMode(UBYTE in_out_mode);
#endif /*! ENABLE_ISDBTb_SUPPORT */

static STATUS ProcessDigialTuneFrontEndLockedLevel1(CORE_CONNECTION *pcc);

extern STATUS ConvertApiFecInnerToHdiFecRates(UBYTE fec_inner, FEC_RATES *fec_rate);

static void HandleTuneRequestFailure(CORE_CONNECTION *pcc, HDI_STATUS tune_status);

#if ((defined (ENABLE_NWFILE_PLAYBACK))&&(defined (CDI)))
static void UpdateNwrkCtrlServiceStatus(CORE_CONNECTION *pcc, ULONG nw_plb_status);
static void PostIPDisconnectedEvent(XCONNECTION xconn, ULONG event);

#endif /* ((defined (ENABLE_NWFILE_PLAYBACK))&&(defined (CDI))) */

static void NotifyNewTransportStreamEvent_IPMulticast(CORE_CONNECTION *pcc, ULONG event);
static void NotifyNewTransportStreamEvent_NwfTS(CORE_CONNECTION *pcc, ULONG event);
#ifdef ENABLE_SATCR_SUPPORT
static UBYTE GetAttachedSatcrNo(DEVICE_NO dev_no);
#endif /* ENABLE_SATCR_SUPPORT */
#ifdef FDCA_MULTIPLE_LNB_SUPPORT
void UpdateIFForNorthSouth(DELIVERY_DESC *delivery_desc);
#endif /* FDCA_MULTIPLE_LNB_SUPPORT */
#ifdef ENABLE_FTM_SUPPORT
static STATUS UpdateFTMInfoInFDCA(UBYTE port_number);
#endif

void NewTransportStreamforAllXconn(void);

/*******************************************************************************
 *
 *  Function Name : InitialiseHardwareControl
 *  Description   : Initialises LNB for given tuner
 *  Parameters    :    DEVICE_NO index
 *  Changes       :
 *  Returns       :    OK, NOT_OK
 *
 ******************************************************************************/
HDI_STATUS InitialiseHardwareControl(DEVICE_NO indx)
{
    LNB_CONFIG stored_config;
    HDI_STATUS status = NOT_OK;
    UBYTE index = 0;

    for(index = 0;index < MAX_SAT_FE;index++)
    {
        lnb_selected_for_tuner[index].lnb_no = NUMBER_OF_LNBS_SUPPORTED;
        lnb_selected_for_tuner[index].tuner_id = INVALID_DEVICE;
    }
    if (GetNvConfigLNB(&stored_config) == OK)
    {
        /* Update the stored lnb config in this file, NVRAM storage in MHz,
        * to be converted into KHz */
        xc_lnb_config.lo1 = (ULONG)(LNB_LOWER_FREQUENCY(stored_config.lo1, stored_config.lo2) * 1000);
        xc_lnb_config.lo2 = (ULONG)(LNB_HIGHER_FREQUENCY (stored_config.lo1, stored_config.lo2) * 1000);
        xc_lnb_config.switch_point = (ULONG)stored_config.sw_point * 1000;
        xc_lnb_config.inverts_spectrum = stored_config.invert;

        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitialiseHardwareControl", "TUNE_DBG - Init HW lo1 %d lo2 %d sw %d inv %d indx %d pol mode %d",
                    xc_lnb_config.lo1,
                    xc_lnb_config.lo2,
                    xc_lnb_config.switch_point,
                    xc_lnb_config.inverts_spectrum,
                    indx,
                    stored_config.polarisation_mode));

        /* Change polarisation mode used by HDI drivers */
        status = HDISelectLnbPolarisationControlXt( SATELLITE, indx,
            stored_config.polarisation_mode );

        if (status == OK)
        {
            /* set defaults - on startup the drivers should have already done this */
            status = HDIActivateLnb22KHzToneXt(SATELLITE, indx, FALSE);
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : BcdToBinary
 *  Description   : Converts from the ULONG BCD format used in delivery
 *                    descriptors to the pure binary format used by the HDI.
 *  Parameters    : BCD value to convert
 *  Changes       :
 *  Returns       : Binary version of the BCD value
 *
 ******************************************************************************/

static ULONG BcdToBinary(ULONG BcdValue)
{
    ULONG    multiplier, result;
    /*
     * Convert four bits (one BCD digit) at a time.
     */
    result = 0L; multiplier = 1L;
    while ( BcdValue )
    {
        result += multiplier * (BcdValue & 0xF);
        multiplier *= 10L;
        BcdValue >>= 4;
    }
    return result;
}

/*******************************************************************************
 *
 *  Function Name : DecimalToBCD
 *  Description   : Converts from the ULONG decimal format used in CABLE_PARAMS
 *                 to the BCD value used by the delivery descriptor
 *  Parameters    : decimal value to convert
 *  Changes       :
 *  Returns       : BCD value
 *
 ******************************************************************************/
static ULONG DecimalToBCD(ULONG decimal)
{
    ULONG bcd_val = 0;
    UBYTE digit;
    ULONG divider = 10000000;

    /* relies on remainder of division being discarded! */
    while (divider)
    {
        digit = (UBYTE)(decimal / divider);
        decimal -= digit * divider;
        bcd_val <<=  4;
        bcd_val += digit;
        divider /= 10L;
    }
    return bcd_val;
}


#ifdef CDI
/*******************************************************************************
 *
 *  Function Name : PrepareIP_FilterList
 *  Description   : Prepares IP Filter list from stream_info, supports only IPV4
 *  Parameters    : [OUT]IP_ADDRESS_FILTER_LIST * : pointer to IP filter list
 *                  [IN] IP_ADDRESS_DESC * : pointer to stream info
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void PrepareIP_FilterList(IP_ADDRESS_FILTER_LIST *ip_filter_list,
                          IP_ADDRESS_DESC *stream_info)
{
    UBYTE *temp = NULL;
    struct in_addr ip_address = {0};


    if(stream_info->address_mask & IP_ADDRESS_SRC)
    {
        ip_filter_list->ip_address.ipv4_list[0].mask = IP_FILTER_MASK_SRC;
        ip_address.s_addr = inet_aton((char *)stream_info->src_ip_info.address_type.ip_v4_address.ip_address);
        temp = (UBYTE*)&ip_address.s_addr;
        memcpy(ip_filter_list->ip_address.ipv4_list[0].src_ip_addr, temp, NUM_OF_BYTES_IN_IPV4);

        ip_filter_list->ip_address.ipv4_list[0].src_port_num =
            stream_info->src_ip_info.port_no;
    }
    else
    if(stream_info->address_mask & IP_ADDRESS_DST)
    {
        ip_filter_list->ip_address.ipv4_list[0].mask = IP_FILTER_MASK_DST;
        ip_address.s_addr = inet_aton((char *)stream_info->dest_ip_info.address_type.ip_v4_address.ip_address);
        temp = (UBYTE*)&ip_address.s_addr;
        memcpy(ip_filter_list->ip_address.ipv4_list[0].dst_ip_addr, temp, NUM_OF_BYTES_IN_IPV4);

        ip_filter_list->ip_address.ipv4_list[0].dst_port_num =
            stream_info->dest_ip_info.port_no;
    }

}

/*******************************************************************************
 *
 *  Function Name : JoinMulticastAddressMemoryFrontend
 *  Description   : dummy function
 *  Returns       : None
 *
 ******************************************************************************/

static STATUS JoinMulticastAddressMemoryFrontend(LONG socket_desc, BYTE* ip_address)
{

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : JoinMulticastAddressIPFrontend
 *  Description      : joins the multicast membership
 *  Parameters     :  LONG: socket_descriptor
 *                          BYTE *: IP address to be joined
 *  Changes         :
 *  Returns          :  OK/ERROR if not joined
 *
 ******************************************************************************/

static STATUS JoinMulticastAddressIPFrontend(LONG socket_desc, BYTE* ip_address)
{
    struct ip_mreq multicast_options = {{0}};
    STATUS        status = OK;

#ifdef TRECK_USED
    if((TRUE == IsIpAddressAcquired()) &&      /* Need to add the membership only if IP is acquired by STB */
       (TRUE == IsMultiCastIPAddress(ip_address)))
    {
        /* Convert the multicast IP address to network format. */
        multicast_options.imr_multiaddr.s_addr = inet_addr((char *)ip_address);

        /* This is just to configure it to the BOX IP address */
        multicast_options.imr_interface.s_addr = htonl(INADDR_ANY);

        /* Join to the multicast group. */
        if( (setsockopt (socket_desc, IPPROTO_IP, IPO_ADD_MEMBERSHIP,(PFCCHAR)&multicast_options, sizeof(struct ip_mreq)) == -1) )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"JoinMulticastAddress", "Error In joining the multicast group IP= %s",ip_address));
            status = ERROR;
        }
    }
#endif

    return status;

}

/*******************************************************************************
 *
 *  Function Name : DropMulticastAddressMemoryFrontend
 *  Description   : dummy function
 *  Returns       : None
 *
 ******************************************************************************/

STATUS DropMulticastAddressMemoryFrontend(LONG socket_desc, BYTE* ip_address)
{
    return OK;
}


/*******************************************************************************
 *
 *  Function Name  : DropMulticastAddressIPFrontend
 *  Description       : drops the multicast membership
 *  Parameters       :  LONG: socket_descriptor
 *                            BYTE *: IP address to be dropped
 *  Changes           :
 *  Returns             : OK/ERROR if not dropped
 *
 ******************************************************************************/

STATUS DropMulticastAddressIPFrontend(LONG socket_desc, BYTE* ip_address)
{
    struct ip_mreq multicast_options = {{0}};
    STATUS        status = OK;

#ifdef TRECK_USED
    if(IsMultiCastIPAddress(ip_address) == TRUE)
    {
        /* Convert the multicast IP address to network format. */
        multicast_options.imr_multiaddr.s_addr = inet_addr((char *)ip_address);

        /* This is just to configure it to the BOX IP address */
        multicast_options.imr_interface.s_addr = htonl(INADDR_ANY);

        /* Join to the multicast group. */
        if( (setsockopt (socket_desc, IPPROTO_IP, IPO_DROP_MEMBERSHIP,(PFCCHAR)&multicast_options, sizeof(struct ip_mreq)) == -1) )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"DropMulticastAddress", "Error In droping the multicast group IP= %s",ip_address));
            status = ERROR;

        }
    }
#endif
    return status;

}

/*******************************************************************************
 *
 *  Function Name : FindIPStreamwithStreamingId
 *  Description      : This function checks the stream type of the address being passed
 *                          in the producer array, if matches gives the index to which new address
 *                          will be overwritten
 *
 *  Parameters    : IP_STREAM_INFORMATION *- ip_stream_info pointer contains group info of producer
 *                         UBYTE - stream_type of the stream info
 *
 *  Changes       :
 *  Returns         : SHORT - stream_index points to the entry to which new address will be added
 *
 ******************************************************************************/

static SHORT FindIPStreamwithStreamingId(IP_STREAM_INFORMATION *temp_ip_stream_info,UBYTE stream_type)
{
    SHORT ip_stream_info_index = 0;
    SHORT ret_stream_index = -1;
    for(ip_stream_info_index=0; ip_stream_info_index < MAX_IP_STREAM_INFO; ip_stream_info_index++)
    {
        if(temp_ip_stream_info[ip_stream_info_index].stream_type == stream_type)
        {
            ret_stream_index = ip_stream_info_index;
            break;
        }
    }

    return ret_stream_index;
}

/*******************************************************************************
 *
 *  Function Name : FindFreeIPStreamSlot
 *  Description      : This function  gives index to which new address will be added.
 *
 *  Parameters    : [IN]IP_STREAM_INFORMATION *- ip_stream_info pointer contains group info of producer
 *
 *  Changes        :
 *  Returns         : SHORT - stream_index points to the entry to which new address will be added
 *
 ******************************************************************************/

static SHORT FindFreeIPStreamSlot(IP_STREAM_INFORMATION *ip_stream_info)
{
    return FindIPStreamwithStreamingId(ip_stream_info,IP_STREAM_TYPE_INVALID);
}

/*******************************************************************************
 *
 *  Function Name : RemoveGroup
 *  Description      : This function checks the stream type of the address being passed
 *                          in the producer array, if matches gives the index to which new address
 *                          will be overwritten else gives index to which new address will be added.
 *
 *  Parameters    : [IN]XCONNECTION - contains xconnection to which group is added.
 *                         [IN]DropMulticastAddress - cb_func which is called to drop the membership
 *                         [IN]IP_STREAM_INFORMATION *- ip_stream_info pointer contains group info of producer
 *                         [IN]IP_DELIVERY *- ip_delivery_desc_ptr pointer contains new address
 *                         [OUT] SHORT *- free_index pointer points to the entry to which new address will be added
 *  Changes       :
 *  Returns       : HDI_STATUS - OK/NOT_OK
 *
 ******************************************************************************/
static HDI_STATUS RemoveGroup(DEVICE_NO device_no,
                              DropMulticastAddress cb_func,
                              IP_STREAM_INFORMATION *ip_stream_info,
                              IP_DELIVERY *ip_delivery_desc_ptr,
                              SHORT *free_index)
{
    SHORT temp_ip_stream_index = -1;
    HDI_STATUS ret_status = OK;

    temp_ip_stream_index = FindIPStreamwithStreamingId(ip_stream_info,ip_delivery_desc_ptr->stream_type);

    if(-1 != temp_ip_stream_index)
    {
        ret_status = RemoveGroupFromFrontend(device_no, cb_func, &ip_stream_info[temp_ip_stream_index].ip_desc);
    }
    else
    {
        temp_ip_stream_index = FindFreeIPStreamSlot(ip_stream_info);
        if(-1 == temp_ip_stream_index)
        {
            ret_status = NOT_OK;

        }
    }
    *free_index = temp_ip_stream_index;
    XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"RemoveGroup","RemoveGroupFromFrontend function returns with status %d ",ret_status ));
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name   : FrontendRequestIPLock
 *  Description        : This function adds/remove the group information from the front end
 *
 *  Parameters        : DEVICE_NO - contains producer device number .
 *                             stream_info - pointer to IP_ADDRESS_DESC contains group info.
 *                             action - Action type tells Add/Remove
 *  Changes            :
 *  Returns              : HDI_STATUS - OK on successful Add/remove of group,
 *                             NOT_OK on failure of Add/remove of group.
 *
 ******************************************************************************/
static USHORT FrontendRequestIPLock(DEVICE_NO device_no,
                                              IP_ADDRESS_DESC *stream_info,
                                              ACTION_TYPE action)
{
    USHORT status = NOT_OK;
    IP_ADDRESS_FILTER_LIST ip_filter_list;

    memset(&ip_filter_list, 0, sizeof(ip_filter_list));

    if( (stream_info->dest_ip_info.inet_address_family == IPV4_ADDRESS_TYPE) ||
        (stream_info->src_ip_info.inet_address_family == IPV4_ADDRESS_TYPE) )
    {
        ip_filter_list.list_num = 1;
        ip_filter_list.version  = IP_VERSION_4;

        PrepareIP_FilterList(&ip_filter_list, stream_info);

        XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE,
                                            INS_FILE_LINE,
                                            "FrontendRequestIPLock",
                                            "IP Adress : %s Port_NO: %d  ",
                                            stream_info->dest_ip_info.address_type.ip_v4_address.ip_address,
                                            stream_info->dest_ip_info.port_no
                                            ));

        /* In accordance to HDI4 IP Frontend specification */
       /* CR 1273069 - IP PVR - Demux Sharing support */
        status = HDIRequestIPLockXt(device_no,action,&ip_filter_list);

        XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE,
                                          INS_FILE_LINE,
                                          "FrontendRequestIPLock",
                                          "HDIRequestIPLockXt function call returned, status is %u",
                                          status));
    }
    else
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL,
                          INS_FILE_LINE,
                          "FrontendRequestIPLock",
                          "Invalid Address type"));

    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : AddGroupToFrontend
 *  Description      : This function add the group information to the front end
 *                           device and add this multicast address to the membership
 *  Parameters    :  DEVICE_NO - contains producer device number .
 *                          JoinMulticastAddress - cb_func to join multicast group
 *                          IP_ADDRESS_DESC * - pointer to stream_info structure contains group info.
 *  Changes        :
 *  Returns         : HDI_STATUS - OK on successful addition of group,
 *                         NOT_OK on failure of addition of group.
 *
 ******************************************************************************/
static HDI_STATUS AddGroupToFrontend(DEVICE_NO device_no,
                                                                        JoinMulticastAddress cb_func,
                                                                        IP_ADDRESS_DESC *stream_info)
{
    HDI_STATUS status = NOT_OK;

    if( cb_func(global_socket_desc, stream_info->dest_ip_info.address_type.ip_v4_address.ip_address) != OK )
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL,
                        INS_FILE_LINE,
                        "AddGroupToFrontend",
                        "Error In joining the multicast group IP= %s",
                        stream_info->dest_ip_info.address_type.ip_v4_address.ip_address));

    }
    else
    {
        /* CR 1273069 - IP PVR - Demux Sharing support */
        status = FrontendRequestIPLock(device_no, stream_info, ADD);
        if( status != OK )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL,
                        INS_FILE_LINE,
                        "AddGroupToFrontend",
                        "Error In FrontendRequestIPLock IP= %s",
                        stream_info->dest_ip_info.address_type.ip_v4_address.ip_address));
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : RemoveGroupFromFrontend
 *  Description        : This function remove the group information from the front end
 *
 *  Parameters        : XCONNECTION - contains xconnection to which group should be removed.
 *                             DropMulticastAddress - cb_func to drop the multicast membership
 *                            IP_ADDRESS_DESC * - pointer to stream_info structure contains group info.
 *  Changes            :
 *  Returns              : HDI_STATUS - OK on successful remove of group,
 *                             NOT_OK on failure of remove of group.
 *
 ******************************************************************************/
static HDI_STATUS RemoveGroupFromFrontend(DEVICE_NO device_no,
                                                                            DropMulticastAddress cb_func,
                                                                            IP_ADDRESS_DESC *stream_info)
{
    HDI_STATUS  status = NOT_OK;

    if ( cb_func(global_socket_desc, stream_info->dest_ip_info.address_type.ip_v4_address.ip_address) != OK )
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                            "RemoveGroupFromFrontend",
                                            "Error In removing the multicast group IP= %s",
                                            stream_info->dest_ip_info.address_type.ip_v4_address.ip_address));
    }
    else
    {
        /* GET - IP  CQ1134276 */
        /* CR 1273069 - IP PVR - Demux Sharing support */
        status = FrontendRequestIPLock(device_no, stream_info, REMOVE);
        if( status != OK )
        {
             XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL,
                      INS_FILE_LINE,
                      "RemoveGroupFromFrontend",
                      "Error In FrontendRequestIPLock IP= %s",
                      stream_info->dest_ip_info.address_type.ip_v4_address.ip_address));
        }
    }
    return (status);
}

/* GET - IP  CQ1134276 */
/*******************************************************************************
 *
 *  Function Name : GetMulticastAddrInfo
 *  Description   : This function gets the currently tuned service multicast address information
 *                   based on xconnection.
 *
 *  Parameters    : IN xconnection - xconnection of which the av service belongs to
 *                : IN stream_type - A/V type
 *                : OUT multicast_addr - multicast details
 *
 *  Returns STATUS      :
 *        OK                       Success
 *        ERROR                 Error
 ******************************************************************************/

static STATUS GetMulticastAddrInfo(XCONNECTION xconnection, UBYTE stream_type, IPADDRESS_AND_PORT *multicast_addr)
{
    STATUS ret_val = ERROR;
    SHORT ip_stream_info_index = 0;
    IP_STREAM_INFORMATION *temp_ip_stream_info = NULL;
    CORE_CONNECTION *pcc = {0};
    XC_IPFE_PRODUCER *ip_fe_prod = NULL;
    XC_NWFILE_PRODUCER *nw_fe_prod = NULL;
    /*1471245 */
    do
    {
        /* get the core conection to cross check whether this is added to Front End */
        if(XCGetCoreConnection(xconnection, &pcc) != OK )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," GetMulticastAddr","XCGetCoreConnection Function Call Failed"));
            break;
        }

        if( pcc->pprod->selected_fe == PDT_IPFRONTEND )
        {
            ip_fe_prod = (XC_IPFE_PRODUCER *)pcc->pprod;
            temp_ip_stream_info = ip_fe_prod->ip_stream_info;
        }
        else
        if(pcc->pprod->selected_fe == PDT_MEMORYFRONTEND )
        {
            nw_fe_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;
            temp_ip_stream_info = nw_fe_prod->nwf_src_details.ip_stream_info;
        }

        if(NULL != temp_ip_stream_info)
        {
            /* Parse through the array and update the list if it does not exist.*/
            for(ip_stream_info_index = 0; ip_stream_info_index < MAX_IP_STREAM_INFO; ip_stream_info_index++)
            {
                /* Check whether the stream is updated */
                if(temp_ip_stream_info->stream_type == stream_type)
                {
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE," GetMulticastAddr", \
                          "request Group in the Front End device group list = %s stream Type = %d", \
                           temp_ip_stream_info->ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address,temp_ip_stream_info->stream_type));

                    if(temp_ip_stream_info->ip_desc.dest_ip_info.inet_address_family == IPV4_ADDRESS_TYPE)
                    {
                        multicast_addr->ipaddr.type = IPV4_ADDRESS_TYPE;
                        multicast_addr->ipaddr.address.IPv4_Address = inet_addr((char *)temp_ip_stream_info->ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address);
                        multicast_addr->port = temp_ip_stream_info->ip_desc.dest_ip_info.port_no;
                        ret_val = OK;
                    }

                    break;
                }
                temp_ip_stream_info++;
            }
        }
    }while(FALSE);

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetMulticastAddrParam
 *  Description   : This function gets the currently tuned service multicast address information
 *                   based on diagnostic parameter values.
 *
 *  Parameters    : IN/Out diagnostic_parameter
 *
 *  Returns STATUS      :
 *        OK                       Success
 *        ERROR                 Error
 ******************************************************************************/

STATUS GetMulticastAddrParam(DIAGNOSTIC_PARAMETER *diagnostic_parameter)
{
    return(GetMulticastAddrInfo(diagnostic_parameter->multicast_group_info.xconnection,
                                diagnostic_parameter->multicast_group_info.ip_stream_type,
                                &diagnostic_parameter->multicast_group_info.multicast_addr));
}


/*******************************************************************************
 *
 *  Function Name  : CompareStreamInfo
 *  Description       : This function compares the given stream info with the stream info
 *                            present in the producer
 *
 *  Parameters      : temp_ip_stream_info - pointer to IP_STREAM_INFORMATION
 *                          ip_stream_info - pointer to IP_STREAM_INFORMATION
 *
 *  Changes         :
 *  Returns           : None
 *
 ******************************************************************************/
static BOOLEAN CompareStreamInfo(IP_STREAM_INFORMATION *temp_ip_stream_info,IP_STREAM_INFORMATION *ip_stream_info)
{
    BOOLEAN ret_val = FALSE;

    /* Compare all the parameters */
    /* CR1273069 - Removed conditon for comparing stream type , as ASTRO will have same
    multicast IP for both SI and EMM */
    if(( temp_ip_stream_info->ip_desc.address_mask & ip_stream_info->ip_desc.address_mask) &&
        ( ( (temp_ip_stream_info->ip_desc.address_mask & IP_ADDRESS_DST ) &&
        ( temp_ip_stream_info->ip_desc.dest_ip_info.port_no == ip_stream_info->ip_desc.dest_ip_info.port_no ) &&
        ( ( temp_ip_stream_info->ip_desc.dest_ip_info.inet_address_family == IPV4_ADDRESS_TYPE ) &&
        ( strcmp((const char*)temp_ip_stream_info->ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address,
        (const char*)ip_stream_info->ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address) == 0 ) ) )
        ||
        ( ( temp_ip_stream_info->ip_desc.address_mask & IP_ADDRESS_SRC ) &&
        ( temp_ip_stream_info->ip_desc.src_ip_info.port_no  == ip_stream_info->ip_desc.src_ip_info.port_no ) &&
        ( ( temp_ip_stream_info->ip_desc.src_ip_info.inet_address_family == IPV4_ADDRESS_TYPE ) &&
        ( strcmp((const char*)temp_ip_stream_info->ip_desc.src_ip_info.address_type.ip_v4_address.ip_address,(const char*)ip_stream_info->ip_desc.src_ip_info.address_type.ip_v4_address.ip_address ) == 0 ) )
        ) )
        )
    {
        ret_val = TRUE;
    }
    return ret_val;

}

/*******************************************************************************
 *
 *  Function Name  : FindMatchingStreamType
 *  Description       : This function compares the given stream info with the stream info
 *                            present in the producer
 *
 *  Parameters      : temp_ip_stream_info - pointer to IP_STREAM_INFORMATION
 *                          ip_stream_info - pointer to IP_STREAM_INFORMATION
 *
 *  Changes         :
 *  Returns           : TRUE/FALSE
 *
 ******************************************************************************/

static BOOLEAN FindMatchingStreamType(IP_STREAM_INFORMATION *prod_stream_info, IP_STREAM_INFORMATION* ip_stream_info)
{
    SHORT ip_stream_info_index = 0;
    BOOLEAN ip_stream_match_found = FALSE;
    IP_STREAM_INFORMATION *temp_ip_stream_info = prod_stream_info;

    for(ip_stream_info_index = 0; ip_stream_info_index < MAX_IP_STREAM_INFO; ip_stream_info_index++)
    {

        if( CompareStreamInfo(temp_ip_stream_info,ip_stream_info)== TRUE )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," AddStreamToXconnectionToProd","request Group is already added"));
            ip_stream_match_found = TRUE;
            break;
        }
        temp_ip_stream_info++;
    }

    return ip_stream_match_found;

}

/*******************************************************************************
 *
 *  Function Name  : FindFreeSlot
 *  Description    : This function finds the free slot availaible in stream info
 *                    of producer
 *
 *  Parameters     : prod_stream_info - pointer to IP_STREAM_INFORMATION of producer
 *
 *
 *  Changes        :
 *  Returns        : free_index
 *
 ******************************************************************************/

static SHORT FindFreeSlot(IP_STREAM_INFORMATION *prod_stream_info)
{
    SHORT ip_stream_info_index = 0;
    IP_STREAM_INFORMATION *temp_ip_stream_info = prod_stream_info;
    SHORT free_index = -1;

    for(ip_stream_info_index = 0; ip_stream_info_index < MAX_IP_STREAM_INFO; ip_stream_info_index++)
    {
        if(temp_ip_stream_info->stream_type == IP_STREAM_TYPE_INVALID)

        {
            free_index = ip_stream_info_index;
            break;
        }
        temp_ip_stream_info++;
    }
    return free_index;
}

/*******************************************************************************
 *
 *  Function Name : AddStreamToXconnection
 *  Description      : This function add the group information to the xconnection.
 *
 *  Parameters     : xconnection - contains xconnection to which group should be added.
 *                          ip_stream_info - pointer to IP_STREAM_INFORMATION contains group info.
 *  Changes         :
 *  Returns           :  None
 *
 ******************************************************************************/

void AddStreamToXconnection(XCONNECTION xconnection,
                                   IP_STREAM_INFORMATION *ip_stream_info,
                                   BOOLEAN join_to_multicast)
{
    CORE_CONNECTION *pcc = {0};
    XC_IPFE_PRODUCER *ip_fe_prod = NULL;
    /* GET - IP  CQ1134276 */
    XC_NWFILE_PRODUCER *nw_fe_prod = NULL;

    join_to_multicast = join_to_multicast; /*To remove Lint warning 715*/


    if( ValidateProducer(xconnection, &pcc) == OK )
    {
        /* GET - IP  CQ1134276 */
        if(pcc->pprod->selected_fe == PDT_IPFRONTEND )
        {
            ip_fe_prod = (XC_IPFE_PRODUCER *)pcc->pprod;
            AddStreamToXconnectionToProd(pcc, ip_fe_prod->ip_stream_info, ip_stream_info, JoinMulticastAddressIPFrontend);
        }
        else
        if(pcc->pprod->selected_fe == PDT_MEMORYFRONTEND )
        {
            nw_fe_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;
            AddStreamToXconnectionToProd(pcc, nw_fe_prod->nwf_src_details.ip_stream_info, ip_stream_info, JoinMulticastAddressMemoryFrontend);
        }

    }
}

/*****************************************************************************************
 *
 *  Function Name : AddStreamToXconnectionToProd
 *  Description      : This function add the group information to the IP FE producer stream info
 *
 *  Parameters     : xconnection - contains xconnection to which group should be added.
 *                          prod_stream_info - pointer to IP_STREAM_INFORMATION contains group info of producer
 *                          ip_stream_info - pointer to IP_STREAM_INFORMATION contains group info to be added
 *                          JoinMulticastAddress - cb_func to join the multicast group
 *  Changes        :
 *  Returns         : None
 *
 *******************************************************************************************/
static void AddStreamToXconnectionToProd(CORE_CONNECTION *pcc,
                                                 IP_STREAM_INFORMATION *prod_stream_info,
                                                 IP_STREAM_INFORMATION* ip_stream_info,
                                                 JoinMulticastAddress cb_func)
{

    BOOLEAN ip_stream_match_found = FALSE;
    SHORT free_index = -1;

    ip_stream_match_found = FindMatchingStreamType(prod_stream_info, ip_stream_info);
    free_index = FindFreeSlot(prod_stream_info);


    /* It is required to add this Group to front end device */
    if(ip_stream_match_found != TRUE && free_index != -1 )
    {

        XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                            " AddStreamToXconnectionToProd",
                                            "  multicast_ip_address: %s port_number: %d ",
                                            ip_stream_info->ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address,
                                            ip_stream_info->ip_desc.dest_ip_info.port_no));

        if(AddGroupToFrontend(pcc->pprod->prod_device.dev_no, cb_func, &ip_stream_info->ip_desc) != OK)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," AddStreamToXconnectionToProd","AddGroupToIPFrontEnd function call failed"));

        }
        else
        {
            (void)memcpy(&prod_stream_info[free_index].ip_desc,&ip_stream_info->ip_desc,sizeof(IP_ADDRESS_DESC));
            prod_stream_info[free_index].stream_type = ip_stream_info->stream_type;
        }

    }
}

/*******************************************************************************
 *
 *  Function Name : ValidateProducer
 *  Description   : This function validates the producer
 *
 *  Parameters    : XCONNECTION - xconn contains xconnection number
 *                        CORE_CONNECTION : **pcc
 *
 *  Changes       : None
 *  Returns       : None
 *
 *
 ******************************************************************************/
static STATUS ValidateProducer(XCONNECTION xconn, CORE_CONNECTION **pcc)
{
    STATUS status = NOT_OK;

    if(XCGetCoreConnection(xconn, pcc) == OK )
    {
        if( (*pcc)->pprod != NULL )
        {
            status = OK;
        }
    }
    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     " ValidateProducer",
                     "status is %u", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RemoveSpecificIPStreamFromXconnection
 *  Description   : This function remove the specific group information from the xconnection
 *
 *  Parameters    : xconnection - contains xconnection from which group should be removed.
 *                   UBYTE : stream_type (matching stream types will be removed)
 *                   remove_from_multicast  - flag to remove multicast
 *  Changes       : None
 *  Returns       : None
 *
 *
 ******************************************************************************/

void RemoveSpecificIPStreamFromXconnection(XCONNECTION xconnection, UBYTE stream_type,BOOLEAN remove_from_multicast)
{
    CORE_CONNECTION *pcc = {0};
    XC_IPFE_PRODUCER *ip_fe_prod = NULL;
    /* GET - IP  CQ1134276 */
    XC_NWFILE_PRODUCER *nw_fe_prod = NULL;

    remove_from_multicast = remove_from_multicast; /*To remove Lint warning 715*/

    if( ValidateProducer(xconnection, &pcc) == OK )
    {
        /* GET - IP  CQ1134276 */
        if( pcc->pprod->selected_fe == PDT_IPFRONTEND)
        {
            ip_fe_prod = (XC_IPFE_PRODUCER *)pcc->pprod;
            RemoveSpecificIPStreamFromXconnectionFromProd(pcc, stream_type, ip_fe_prod->ip_stream_info, DropMulticastAddressIPFrontend);
        }
        else
        if( pcc->pprod->selected_fe == PDT_MEMORYFRONTEND )
        {
            nw_fe_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;
            RemoveSpecificIPStreamFromXconnectionFromProd(pcc, stream_type, nw_fe_prod->nwf_src_details.ip_stream_info, DropMulticastAddressMemoryFrontend);
        }
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " RemoveSpecificIPStreamFromXconnnection",
                    "Producer type is %u", pcc->pprod->selected_fe));
    }


}

/*******************************************************************************
 *
 *  Function Name : RemoveSpecificIPStreamFromXconnectionFromProd
 *  Description   : This function remove the specific group information from the xconnection of type IP FE producer
 *
 *  Parameters    : xconnection - contains xconnection from which group should be removed.
 *                         UBYTE : stream_type (matching stream types will be removed)
 *                         IP_STREAM_INFORMATION * - pointer to stream_info of producer
 *                         DropMulticastAddress - cb_func to drop the membership
 *  Changes       : None
 *  Returns       : None
 *
 *
 ******************************************************************************/

static void RemoveSpecificIPStreamFromXconnectionFromProd(CORE_CONNECTION *pcc,
                                                                       UBYTE stream_type,
                                                                       IP_STREAM_INFORMATION *ip_stream_info,
                                                                       DropMulticastAddress cb_func)
{
    SHORT ip_stream_info_index = 0;
    IP_STREAM_INFORMATION *temp_ip_stream_info = ip_stream_info;

    for(ip_stream_info_index = 0; ip_stream_info_index < MAX_IP_STREAM_INFO; ip_stream_info_index++)
    {
        /* Check whether the stream is updated */
        if(temp_ip_stream_info->stream_type == stream_type)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                                                INS_FILE_LINE,
                                                " RemoveSpecificIPStreamFromXconnectionFromProd",
                                                "multicast_ip_address = %s stream port_number: %d Type = %d",
                                                temp_ip_stream_info->ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address,
                                                temp_ip_stream_info->ip_desc.dest_ip_info.port_no,
                                                temp_ip_stream_info->stream_type));

            if(RemoveGroupFromFrontend(pcc->pprod->prod_device.dev_no, cb_func, &temp_ip_stream_info->ip_desc) != OK )
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                                    " RemoveSpecificIPStreamFromXconnectionFromProd",
                                                    "Error in removing the group"));

                break;
            }
            else
            {
                memset(&ip_stream_info[ip_stream_info_index],0,sizeof(IP_STREAM_INFORMATION));

            }

        }
        temp_ip_stream_info++;
    }
}

/*******************************************************************************
 *
 *  Function Name : RemoveAllStreamFromXconnection
 *  Description   : This function remove all stream group information
 *                  from the xconnection
 *  Parameters    : xconnection - contains xconnection from which group should be removed.
 *
 *  Changes       :
 *  Returns       : STATUS - OK on successful remove of ALL group from xconnection,
 *                  ERROR on failure of remove of any group from xconnection.
 *
 ******************************************************************************/
STATUS RemoveAllStreamFromXconnection(CORE_CONNECTION *pcc)
{
    STATUS ret_val = OK;
    XC_IPFE_PRODUCER *ip_fe_prod = NULL;
    XC_NWFILE_PRODUCER *nw_fe_prod = NULL;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                                         INS_FILE_LINE,
                                         " RemoveAllStreamFromXconnection",
                                         "producer type is %u",
                                         pcc->pprod->selected_fe));

    if( pcc->pprod->selected_fe == PDT_IPFRONTEND )
    {
        ip_fe_prod = (XC_IPFE_PRODUCER *)pcc->pprod;
        ret_val = RemoveAllStreamFromXconnectionFromProd(pcc,
                                                         ip_fe_prod->ip_stream_info,
                                                         DropMulticastAddressIPFrontend);
    }
    else
    if( pcc->pprod->selected_fe == PDT_MEMORYFRONTEND )
    {
        nw_fe_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;
        ret_val = RemoveAllStreamFromXconnectionFromProd(pcc,
                                                         nw_fe_prod->nwf_src_details.ip_stream_info,
                                                         DropMulticastAddressMemoryFrontend);
    }


    return ret_val;
}


/*******************************************************************************
 *
 *  Function Name : RemoveAllStreamFromXconnectionFromProd
 *  Description   : This function remove all stream group information
 *                        from the xconnection of typeIP FE Producer
 *  Parameters    : xconnection - contains xconnection from which group should be removed.
 *                         IP_STREAM_INFORMATION * - pointer to stream_info of producer
 *                         DropMulticastAddress - cb_func to drop the membership
 *
 *  Changes       :
 *  Returns       : STATUS - OK on successful remove of ALL group from xconnection,
 *                      ERROR on failure of remove of any group from xconnection.
 *
 ******************************************************************************/
static STATUS RemoveAllStreamFromXconnectionFromProd( CORE_CONNECTION *pcc,
                                                                  IP_STREAM_INFORMATION *ip_stream_info,
                                                                  DropMulticastAddress cb_func)
{
    STATUS ret_val = OK;
    SHORT ip_stream_info_index = 0;
    IP_STREAM_INFORMATION *temp_ip_stream_info = ip_stream_info;

    for (ip_stream_info_index = 0; ip_stream_info_index < MAX_IP_STREAM_INFO; ip_stream_info_index++)
    {
        /* Check whether the stream is updated */
        if (temp_ip_stream_info->stream_type != IP_STREAM_TYPE_INVALID)
        {
            if (RemoveGroupFromFrontend(pcc->pprod->prod_device.dev_no, cb_func, &temp_ip_stream_info->ip_desc) != OK )
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RemoveAllStreamFromXconnectionFromProd", "Error in removing the group"));
            }
            else
            {

                XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                                    " RemoveAllStreamFromXconnectionFromProd ",
                                                    " [%d] -- multicast_ip_address: %s port_number: %d ",
                                                    ip_stream_info_index,
                                                    temp_ip_stream_info->ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address,
                                                    temp_ip_stream_info->ip_desc.dest_ip_info.port_no));

                ret_val = OK;
            }
        }
        memset(&ip_stream_info[ip_stream_info_index], 0, sizeof(IP_STREAM_INFORMATION));
        temp_ip_stream_info++;
    }
    return ret_val;
}


/*******************************************************************************
 *
 *  Function Name : RemoveAllStreamInfoFromProd
 *  Description      : This function will remove all stream group information
 *                          from  Producer
 *
 *  Parameters     : DEVICE_NO - Producer device number
 *                          IP_STREAM_INFORMATION * : Pointer to stream_info of Producer
 *                          DropMulticastAddress : cb_func to drop the multicast membership
 *
 *  Changes        :
 *  Returns          :   STATUS - OK on successful remove of ALL group from all xconnection,
 *                          ERROR on failure of remove of any group from any xconnection.
 *
 ******************************************************************************/
  /* CR 1273069 - IP PVR - Demux Sharing support */
static STATUS RemoveAllStreamInfoFromProd(DEVICE_NO device_no,
                                                                                  IP_STREAM_INFORMATION *prod_stream_info,
                                                                                  DropMulticastAddress cb_func)
{
    STATUS ret_val = OK;
    SHORT ip_stream_info_index = 0;
    IP_STREAM_INFORMATION *temp_ip_stream_info = prod_stream_info;

    for(ip_stream_info_index = 0; ip_stream_info_index < MAX_IP_STREAM_INFO; ip_stream_info_index++)
    {
        /* Check whether the stream is updated */
        if(temp_ip_stream_info->stream_type != IP_STREAM_TYPE_INVALID)
        {

            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                " RemoveAllStreamInfoFromProd",
                                                " multicast ip address : %s  port_no: %d ",
                                                  temp_ip_stream_info->ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address,
                                                  temp_ip_stream_info->ip_desc.dest_ip_info.port_no));

            if(RemoveGroupFromFrontend (device_no, cb_func, &temp_ip_stream_info->ip_desc) != OK  )
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                                    " RemoveAllStreamInfoFromProd",
                                                        "Error in removing the group"));
            }
        }

        temp_ip_stream_info++;

    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : AddStreamOfAllXconnection
 *  Description   :  This function will add all stream group information
 *                          to Producer
 *  Parameters     : DEVICE_NO - Producer device number
 *                          IP_STREAM_INFORMATION * : Pointer to stream_info of Producer
 *                          JoinMulticastAddress : cb_func to join the multicast membership
 *
 *  Changes       :
 *  Returns       : STATUS - OK on successful add of ALL group from all xconnection,
 *                  ERROR on failure of add of any group to any xconnection.
 *
 ******************************************************************************/
  /* CR 1273069 - IP PVR - Demux Sharing support */
static STATUS AddAllStreamInfoToProd (DEVICE_NO device_no,
                                                                      PRODUCER_DEV_TYPE prd_dev_type,
                                                                IP_STREAM_INFORMATION *ip_stream_info,
                                                                JoinMulticastAddress cb_func)
{
    USHORT    ip_stream_info_index, stream_info_index = 0;
    STATUS status, ret_val = OK;
    IP_STREAM_INFORMATION *temp_ip_stream_info = ip_stream_info;
    XC_NWFILE_PRODUCER *nw_fe_prod = NULL;
    XC_IPFE_PRODUCER *ip_fe_prod = NULL;
    CORE_CONNECTION *pcc = NULL;
    XCONNECTION xconn_list[MAX_XCONNECTIONS] = {0}; /*a tuner can be used in live,rec and tuning monitoring*/
    UBYTE xconn_loop_idx = 0;
    UBYTE num_xconn = 0;
    XCONNECTION xconnection = XCONNECTION_INVALID;

    if(PDT_IPFRONTEND == prd_dev_type)
    {
    for(ip_stream_info_index = 0; ip_stream_info_index<MAX_IP_STREAM_INFO;ip_stream_info_index++)
    {
        if( temp_ip_stream_info->stream_type != IP_STREAM_TYPE_INVALID)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                " AddAllStreamInfoToProd",
                                                " multicast ip address : %s  port_no: %d ",
                                                  temp_ip_stream_info->ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address,
                                                  temp_ip_stream_info->ip_desc.dest_ip_info.port_no));

            if( AddGroupToFrontend(device_no, cb_func, &temp_ip_stream_info->ip_desc) != OK )
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," AddAllStreamInfoToProd","Error in Adding the group"));
                ret_val = ERROR;
                break;
            }
        }
        temp_ip_stream_info++;
    }
    }

    else if(PDT_MEMORYFRONTEND == prd_dev_type)
    {
        XCGetLock();
        status = XCGetFrontendXconnList(PDT_MEMORYFRONTEND,device_no,&num_xconn,xconn_list);
        XCFreeLock();
        if((status == OK) && (num_xconn >0))
        {
            for (xconn_loop_idx = 0; xconn_loop_idx < num_xconn ; xconn_loop_idx++)
            {
                xconnection = xconn_list[xconn_loop_idx];

                XCGetLock();
                status = XCGetCoreConnection(xconnection, &pcc);
                XCFreeLock();
                if (status == OK)
                {
                    nw_fe_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;
                    if(NULL != nw_fe_prod)
                    {
                        if( AddGroupToFrontend(device_no, cb_func, &nw_fe_prod->nwf_src_details.ip_stream_info[pcc->ip_strm_info_indx].ip_desc) != OK )
                        {
                            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," AddAllStreamInfoToProd","Error in Adding the group"));
                        }
                    }
                }
            }
        }
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamforAllXconn
 *  Description   :  Post DBM_EV_NEW_TRANSPORT_STREAM Event to DB MAN Task
                           for the XConn associated with the producer.
 *  Parameters     : None
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void NewTransportStreamforAllXconn(void)
{

    XC_NWFILE_PRODUCER *nw_fe_prod = NULL;
    CORE_CONNECTION *pcc[MAX_XCONNECTIONS] = {0};
    USHORT core_conn_list_size = MAX_XCONNECTIONS;
    SHORT xconn_ip_str_index = 0;
    STATUS status = NOT_OK;

    do
    {
        XCGetLock();
        status= XCGetCoreConnectionList(&pcc, &core_conn_list_size);
        XCFreeLock();
        if(status != OK)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," NewTransportStreamforAllXconn","XCGetCoreConnectionList function call failed"));
            break;
        }
        for(xconn_ip_str_index = 0; xconn_ip_str_index < core_conn_list_size; xconn_ip_str_index++)
        {
             nw_fe_prod = (XC_NWFILE_PRODUCER *)pcc[xconn_ip_str_index]->pprod;
            if((XCONNTYPE_NULL_CONSUMER != pcc[xconn_ip_str_index]->conn_type) && (IP_STREAM_TYPE_AV == nw_fe_prod->nwf_src_details.ip_stream_info[pcc[xconn_ip_str_index]->ip_strm_info_indx].stream_type))
            {
                SetInternalStates(pcc[xconn_ip_str_index]);
                NotifyNewTransportStreamEvent_IPMulticast(pcc[xconn_ip_str_index], DBM_EV_NEW_TRANSPORT_STREAM);
            }
        }
    }while(FALSE);
}

/*******************************************************************************
 *
 *  Function Name : RemoveAllStreamFromProducer
 *  Description      : This function remove all stream group information
 *                          from the producer
 *  Parameters     : NONE
 *
 *  Changes         : NONE
 *  Returns           : STATUS - OK on successful remove of ALL group from producer,
 *                          ERROR on failure of remove of any group from producer.
 *
 ******************************************************************************/
 /* CR 1273069 - IP PVR - Demux Sharing support */
static STATUS RemoveAllStreamFromProducer (void )
{
    STATUS ret_val = OK;
    UBYTE  i  = 0;
    ULONG num_nwf_frontends = 0;
    ULONG num_ip_frontends = 0;

    num_nwf_frontends = XCGetNumberOfNwfFrontends();
    num_ip_frontends = XCGetNumberOfIPFrontends();

    for (i=0; i < num_ip_frontends; i++)
    {

    (void) RemoveAllStreamInfoFromProd (xc_ip_frontends[i].prod.prod_device.dev_no,
                                        xc_ip_frontends[i].ip_stream_info,
                                        DropMulticastAddressIPFrontend);
    }

    for (i=0; i< num_nwf_frontends;i++)
    {
        (void) RemoveAllStreamInfoFromProd (xc_mem_frontends[i].prod.prod_device.dev_no,
                                            xc_mem_frontends[i].nwf_src_details.ip_stream_info,
                                            DropMulticastAddressMemoryFrontend);
    }

    return ret_val;
}


/*******************************************************************************
 *
 *  Function Name : AddAllStreamToProducer
 *  Description      : This function will add all stream group information
 *                          to frontend (IPFrontEnd or MemoryFrontEnd)
 *  Parameters     :  None
 *
 *  Changes         : None
 *  Returns           : STATUS - OK on successful add of ALL IP stream to Producer,
 *                           ERROR on failure of add of any group to producer.
 *
 ******************************************************************************/
 /* CR 1273069 - IP PVR support using memory front end */
static STATUS AddAllStreamToProducer(void )
{
    STATUS ret_val = OK;
    UBYTE  i  = 0;
    ULONG num_ip_frontends = 0;
    ULONG num_nwf_frontends = 0;

    num_ip_frontends = XCGetNumberOfIPFrontends();
    num_nwf_frontends = XCGetNumberOfNwfFrontends();

    for (i=0; i < num_ip_frontends; i++)
    {
        if(OK == CheckAndCreateGlobalSocket())
        {
            ret_val = AddAllStreamInfoToProd (xc_ip_frontends[i].prod.prod_device.dev_no,
                                                                    PDT_IPFRONTEND,
                                              xc_ip_frontends[i].ip_stream_info,
                                              JoinMulticastAddressIPFrontend);
            if (ret_val != OK)
                break;
        }
    }

    for (i=0; i < num_nwf_frontends; i++)
    {
        ret_val = AddAllStreamInfoToProd (xc_mem_frontends[i].prod.prod_device.dev_no,
                                                                PDT_MEMORYFRONTEND,
                                          xc_mem_frontends[i].nwf_src_details.ip_stream_info,
                                          JoinMulticastAddressMemoryFrontend);
        if (ret_val != OK)
            break;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CheckAndCreateGlobalSocket
 *  Description      :    This function will create global socket descriptor if it is invalid
 *
 *  Parameters     : None
 *
 *  Changes         : None
 *  Returns          : STATUS - OK on successful creation of socket,
 *                         ERROR on failure
 *
 ******************************************************************************/

static STATUS CheckAndCreateGlobalSocket(void)
{
    STATUS ret_val = OK;

    if( global_socket_desc == -1 )
    {
        global_socket_desc = socket(AF_INET, SOCK_DGRAM, 0);

        if( global_socket_desc == -1 )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," CheckAndCreateGlobalSocket","Error In creating the socket\n"));
            ret_val = ERROR;
        }
    }

    return ret_val;

}

/***************************************************************************
 Name:          ActionIpFrontEndLocked
 Function:      Acts upon receipt of HDISHIM_EV_IP_FRONT_END_LOCKED event.
                Payload contains Tag identifying the xconnection information along
                with IP_NetSrc for which lock is achieved.
 Parameters:    *payload - This contains the IP_NetSrc and xconnection info.
 Changes:       Hardware state
 Returns:       STATUS.
 ***************************************************************************/
STATUS ActionIPFrontEndLocked(void *payload)
{
    CORE_CONNECTION *pcc = {0};
    STATUS status = NOT_OK;
    DELIVERY_DESC    delivery_desc;

    if (XCGetCoreConnection(((HDISHIM_PL_IP_FRONT_END_LOCKED*)payload)->xconnection,&pcc) == OK)
    {
        if ((pcc->pprod != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            && (TRUE == XCIsXconnProdOnReqFE(pcc->xconnection, PDT_IPFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
            )
        {
            if( (((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state != HS_SIGNAL_LOCKED)
              ||(pcc->service_state.status == SS_AWAITING_SIGNAL_LOCK)
              || (pcc->service_state.status == SS_NO_SIGNAL_LOCK))
            {
                /* CQ902200 */
                XCGetLock();
                ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_LOCKED;
                XCFreeLock();

                if ( StepScan_IsSearchStarted() == TRUE )
                {
                    /* drivers don't return locked params, so set descriptor to invalid */
                    delivery_desc.tag = (UBYTE)DT_FORBIDDEN;
                    StepScan_FrontEndLocked(&delivery_desc, payload);
                }
                else
                {
                    EnterSignalLocked(pcc);
                }
                status = OK;
            }
        }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionIPFrontEndLocked", "Frontend is null or changed for conn %d hence not processing locked event",pcc->xconnection));
        }
    }
    return status;
}

/***************************************************************************
 Name:          ActionIPFrontEndNotLocked
 Function:      Acts upon receipt of SVM_EV_IP_FRONT_END_NOT_LOCKED event.
                Stores satellite lock status and if applicable the reason for
                failing to lock - this is passed in *payload.
 Parameters:    None.
 Changes:
 Returns:       None.
 ***************************************************************************/

STATUS ActionIPFrontEndNotLocked(void *payload)
{
    CORE_CONNECTION *pcc = NULL;
    XCONNECTION xconnection = ((HDISHIM_PL_IP_FRONT_END_NOT_LOCKED *)payload)->xconnection;
    ULONG lock_fail_reason = (ULONG)((HDISHIM_PL_IP_FRONT_END_NOT_LOCKED *)payload)->lock_failure_reason;
    DIAG_ERROR_INFO error_info = {0};
    STATUS status = OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef BOOTUP_PROFILING_ENABLED
    BOOTUP_DBG((INS_FILE_LINE, "ActionIPFrontEndNotLocked","IPFrontEndLock Failed for XCONN:%ld\n",xconnection));
#endif

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionIPFrontEndNotLocked", "ActionIPFrontEndNotLocked FOR conn %d",xconnection));

    if ((XCGetCoreConnection(xconnection, &pcc) == OK))
    {
        if((pcc->pprod != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        && (TRUE == XCIsXconnProdOnReqFE(pcc->xconnection, PDT_IPFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
        )
        {
            if((SHIM_IP_LOCK_FAILURES)lock_fail_reason == SHIM_IP_ETH_DOWN)
            {
                error_info.error_code = NETWORK_COMM_NETWORK_LINK_DOWN;
                StoreDiagErrorInfo(NETWORK_COMM, &error_info, 1);
            }
            /* CQ902200 */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_NOT_LOCKED;
            XCFreeLock();

            if ( StepScan_IsSearchStarted() == TRUE )
            {
                StepScan_FrontEndNotLocked(payload);
            }
            else
            {
                EnterSignalNotLocked(pcc);
                /* Stop xconnection and send notifications to PSC */
                /* xconn is running */
                if (pcc->state > XC_ESTABLISHED)
                {
                    XCStopXconnection(pcc, XC_CONFIGURED);

                    if (pcc->notify_client)
                    {
#ifdef ENABLE_MHC_SUPPORT
                        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                        {
                            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                            {
                                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pcc->xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                            }
                        }
#else
                        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                        {
                            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                        }
#endif
                    }
                }
                /* xconn waiting for PMT */
                else if(pcc->state == XC_CONFIGURED)
                {
                    /* Only want to send this notification once - the PSC is very fussy. Normally, when
                    the signal is restored, the handler for the incoming PMT will set the state to
                    XC_ESTABLISHED, preventing this else condition from running again. However, in the
                    case of a rapid sequence of locked/not_locked events this function could be hit
                    multiple times with XC_CONFIGURED state and so the second bit of notify_psc is used
                    to indicate if a tune error notification has already been sent */

                    if((pcc->notify_client & NOTIFY_PSC_TRUE_MASK) && !(pcc->notify_client & TUNE_ERROR_SENT_MASK))
                    {
#ifdef ENABLE_MHC_SUPPORT
                        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                        {
                            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                            {
                                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                            }
                        }
#else
                        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                        {
                            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                        }
#endif
                        pcc->notify_client |= TUNE_ERROR_SENT_MASK;  /* Set second bit */
                    }
                }
                /* xconn already had PMT but not yet running */
                else if (pcc->state == XC_ESTABLISHED)
                {
                    pcc->state = XC_CONFIGURED;
                }
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            XCCheckCommonXconnOnSignalLoss(xconnection);
#endif
            }
            if(SHIM_IP_ETH_CONNECTION_ERROR == (SHIM_IP_LOCK_FAILURES)lock_fail_reason)
            {
                /*Destroy the socket connection and create new socket */
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionIPFrontEndNotLocked", "Socket Connection Error. New Implemetation required to destroy and Create Socket"));
            }
        }
        else
        {
            status = NOT_OK;
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionIPFrontEndNotLocked", "Frontend is null or changed for conn %d hence not processing locked event",pcc->xconnection));
        }
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionIPRenewMulticastGroup
 *  Description   :  Called upon SVM_EV_IPFE_RENEW_GROUPS from DBMAN.
 *  Parameters    :     None
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS IPFrontendRenewMulticastGroup(void)
{
    STATUS ret_val = OK;

     /* CQ780198: Whenever there is a change in IP Address, we need to */
     /* remove the older multicast and re-join (setsockopt needs to be called again) */

        /* If we try to remove a group and fail, in this case, its ok */
    /* CR 1273069 - IP PVR - Demux Sharing support */
    ret_val = RemoveAllStreamFromProducer();

    XCONN_LEVEL2_DBG((CORE_SEVERITY_WARNING,
                                  INS_FILE_LINE,
                                  "IPFrontendRenewMulticastGroup",
                                  "RemoveStreamOfAllXconnection return_value = %d \n", ret_val));

    /* CR 1273069 - IP PVR - Demux Sharing support */
    ret_val = AddAllStreamToProducer();

    XCONN_LEVEL2_DBG((CORE_SEVERITY_WARNING,
                                  INS_FILE_LINE,
                                  "IPFrontendRenewMulticastGroup",
                                  "AddStreamOfAllXconnection return_value = %d \n", ret_val));

    return ret_val;
}

#endif

/* GET - IP  CQ1134276 */
/******************************************************************************
 *
 *  Function Name : StopNwfPlayback
 *  Description   : This function should be called to stop the NW file playback for
 *                        all active Xconnection, used only in IPTV
 *
 *
 *  Input Params  : None
 *  Output Params :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

void StopNwfPlayback(void)
{
#ifdef ENABLE_NWFILE_PLAYBACK
    CORE_CONNECTION *pcc[MAX_XCONNECTIONS] = {0};
    USHORT core_conn_list_size = MAX_XCONNECTIONS;
    SHORT xconn_ip_str_index = 0;


    do
    {
        if(XCGetCoreConnectionList(pcc, &core_conn_list_size) != OK)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," StopNwfPlayback","XCGetCoreConnectionList function call failed"));
            break;
        }
        for(xconn_ip_str_index = 0; xconn_ip_str_index < core_conn_list_size; xconn_ip_str_index++)
        {
            /* Call NWPbStopPlay for all active Xconnection */
            NWPbStopPlay(pcc[xconn_ip_str_index]);

        }
    }while(FALSE);


#endif
}

/* GET - IP  CQ1134276 */
/******************************************************************************
 *
 *  Function Name : StartNwfPlayback
 *  Description   : This function should be called to start the NW File playback for all
 *                        active Xconnection, used only in IPTV
 *
 *  Input Params  : None
 *  Output Params :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

void StartNwfPlayback(void)
{
#ifdef ENABLE_NWFILE_PLAYBACK
    CORE_CONNECTION *pcc[MAX_XCONNECTIONS] = {0};
    USHORT core_conn_list_size = MAX_XCONNECTIONS;
    SHORT xconn_ip_str_index = 0;

    do
    {
        if(XCGetCoreConnectionList(pcc, &core_conn_list_size) != OK)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," StartNwfPlayback","XCGetCoreConnectionList function call failed"));
            break;
        }
        for(xconn_ip_str_index = 0; xconn_ip_str_index < core_conn_list_size; xconn_ip_str_index++)
        {
            /* Call NWPbStartPlay for all active Xconnection */
            NWPbStartPlay(pcc[xconn_ip_str_index]);
        }
    }while(FALSE);
#endif
}


/* GET - IP  CQ1134276 */
/******************************************************************************
 *
 *  Function Name : SignalLossNwfPlayback
 *  Description   : This function should be called when carrier state is lost in IPTV
 *                        It post a payload containing SVM_IP_DISCONNECTED for all active Xconnections
 *
 *  Input Params  : None
 *  Output Params :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

void SignalLossNwfPlayback(void)
{
#ifdef ENABLE_NWFILE_PLAYBACK
    CORE_CONNECTION *pcc[MAX_XCONNECTIONS] = {0};
    USHORT core_conn_list_size = MAX_XCONNECTIONS;
    SHORT xconn_ip_str_index = 0;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;


    do
    {
        if(XCGetCoreConnectionList(pcc, &core_conn_list_size) != OK)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE," SignalLossNwfPlayback","XCGetCoreConnectionList function call failed"));
            break;
        }
        for(xconn_ip_str_index = 0; xconn_ip_str_index < core_conn_list_size; xconn_ip_str_index++)
        {
            if((OK == XCGetNwProducerSubType(pcc[xconn_ip_str_index], &nw_prod_sub_type)) &&
                (IP_MULTICAST_PLAYBACK == nw_prod_sub_type))
            {
                PostIPDisconnectedEvent(pcc[xconn_ip_str_index]->xconnection,(ULONG)SVM_IP_DISCONNECTED);

            }
        }
    }while(FALSE);
#endif
}

#ifdef ENABLE_NWFILE_PLAYBACK

/******************************************************************************
 *
 *  Function Name : PostIPDisconnectedEvent
 *  Description   :    It post a payload containing SVM_IP_DISCONNECTED for a given Xconnection
 *
 *  Input Params  : Xconnection, event
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void PostIPDisconnectedEvent(XCONNECTION xconn, ULONG event)
{

    SVM_PL_PLAYER_EVENT_HANDLER ev_handler_payload;

    ev_handler_payload.xconnection = xconn;
    ev_handler_payload.event = event;
    ev_handler_payload.pl_tag = NULL;

    if (( OSQEasyPost(&ev_handler_payload,
                       sizeof(ev_handler_payload),
                       SVM_EV_QUEUE,
                       OSGetTaskID(),
                       SVM_TASK,
                       SVM_EV_NW_PB_EVENT_HANDLER_IP_MULTICAST)) != OK )
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL,
                        INS_FILE_LINE,
                        "PostIPDisconnectedEvent",
                        "Failed posting SVM_IP_DISCONNECTED"));
    }

}



/*******************************************************************************
 *
 *  Function Name : RequestNwFileLock_Generic
 *  Description   : Calls HDI functions to establish initiate Play from Network File.
 *  Parameters    : XC_NWFILE_PRODUCER * - pointer to Network File Playback producer
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

static HDI_STATUS RequestNwFileLock_Generic(XC_NWFILE_PRODUCER *nw_prod)
{
    HDI_STATUS hdi_status = NOT_OK;

    hdi_status = HDIStartPlayXt( nw_prod->nwfile_play_tag );

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestNwFileLock_Generic", "hdi_status %u", hdi_status));

    return hdi_status;
}

/*******************************************************************************
 *
 *  Function Name : RequestNwFileLock_Multicast
 *  Description   : Calls HDI functions to establish initiate Play from Network File.
 *  Parameters    : delivery - contains descriptor information
 *                  *pcc - contains core connection information.
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

static HDI_STATUS RequestNwFileLock_Multicast(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)
{
    XC_NWFILE_PRODUCER *nw_prod = NULL;
    HDI_STATUS hdi_status = NOT_OK;

    /* GET - IP  CQ1134276 */
    SHORT free_index = -1;
    IP_DELIVERY *ip_delivery_desc_ptr = NULL;
    IP_ADDRESS_DESC ip_desc = {0};
    struct in_addr IPAddr;

    nw_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;
    /* Only for IPTV we need to call RequestIPLock Via AddGroupToMemoryFrontend */

    do
    {
        ip_delivery_desc_ptr = &delivery->network.ip;
        if( ip_delivery_desc_ptr->address.ip_address.type != IPV4_ADDRESS_TYPE )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RequestNwFileLock_Multicast", "ERROR unknown IP-Address type"));

            break; /* Break from here since it is of unknown protcol format. */
        }

        ip_desc.address_mask = IP_ADDRESS_DST;
        ip_desc.dest_ip_info.port_no = ip_delivery_desc_ptr->port;
        ip_desc.dest_ip_info.inet_address_family = ip_delivery_desc_ptr->address.ip_address.type;
        IPAddr.s_addr = ip_delivery_desc_ptr->address.ip_address.address.IPv4_Address;
        strcpy((char*)ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address,(const char*)inet_ntoa(IPAddr));

        /* Check for the previous list that is added to the device if so remove it */
        hdi_status = RemoveGroup(pcc->pprod->prod_device.dev_no, DropMulticastAddressMemoryFrontend, &(nw_prod->nwf_src_details.ip_stream_info[0]), ip_delivery_desc_ptr, &free_index);


        if( OK == hdi_status )
        {
            memcpy(&nw_prod->nwf_src_details.ip_stream_info[free_index].ip_desc,&ip_desc,sizeof(IP_ADDRESS_DESC));
            nw_prod->nwf_src_details.ip_stream_info[free_index].stream_type = ip_delivery_desc_ptr->stream_type;
            pcc->ip_strm_info_indx = free_index;
            /* CR 1273069 - IP PVR - Demux Sharing support */
            if(AddGroupToFrontend(pcc->pprod->prod_device.dev_no, JoinMulticastAddressMemoryFrontend, &ip_desc) != OK)
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RequestNwFileLock_Multicast","AddGroupToFrontend function call failed"));
                hdi_status = NOT_OK;
                break;
            }
            hdi_status = HDIStartPlayXt( nw_prod->nwfile_play_tag );
        }
    }while(FALSE);

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestNwFileLock_Multicast", "hdi_status %u", hdi_status));

    if(OK != hdi_status)
    {
        HandleTuneRequestFailure(pcc, hdi_status);
    }

    /* Since request ip multicast address is stored in tuner variables, once ip acquired, IPManualTune() shall
    take care of remove & join to those multicast addresses if AddGroupToFrontend() fails now. NewTransportStream_Multicast
    is taking care of calling SetInternalStates() to set HS_AWAITING_SIGNAL_LOCK only if status is OK.So always this function
    is mocked to send status OK even in hdi failures.*/

    return OK;
}
#endif

/*******************************************************************************
 *
 *  Function Name : RequestIPLock
 *  Description   :     Calls HDI functions to establish initiate Play from IPFE
 *  Parameters    :  delivery - contains descriptor information
 *                          *pcc - contains core connection information.
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

static HDI_STATUS RequestIPLock(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)
{
    HDI_STATUS        hdi_status = NOT_OK;
#if (defined (CDI) && defined (IP_STACK_USED))
    XC_IPFE_PRODUCER *ip_fe_prod = NULL;
    SHORT free_index = -1;
    IP_DELIVERY *ip_delivery_desc_ptr = NULL;
    IP_ADDRESS_DESC ip_desc = {0};
    struct in_addr dnsAddr;
    XCONNECTION  common_xconn = XCONNECTION_INVALID;    /* Astro: EMM monitoring issue */
    XC_STATE_MACHINE xc_state = XC_AVAILABLE;

    ip_fe_prod = (XC_IPFE_PRODUCER *)pcc->pprod;

    do
    {
        ip_delivery_desc_ptr = &delivery->network.ip;

        if( ip_delivery_desc_ptr->address.ip_address.type != IPV4_ADDRESS_TYPE )

        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RequestIPLock", "ERROR unknown IP-Address type"));

            break; /* Break from here since it is of unknown protcol format. */
        }

        ip_desc.address_mask = IP_ADDRESS_DST;
        ip_desc.dest_ip_info.port_no = ip_delivery_desc_ptr->port;
        ip_desc.dest_ip_info.inet_address_family = ip_delivery_desc_ptr->address.ip_address.type;
        dnsAddr.s_addr = ip_delivery_desc_ptr->address.ip_address.address.IPv4_Address;
        strcpy((char*)ip_desc.dest_ip_info.address_type.ip_v4_address.ip_address,(const char*)inet_ntoa(dnsAddr));

        /* If the specific stream exist then we need to remove that. */
        if(CheckAndCreateGlobalSocket() == ERROR)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RequestIPLock","error In creating the socket\n"));
            break;

        }

        /* Check for the previous list that is added to the device if so remove it */
        hdi_status = RemoveGroup(pcc->pprod->prod_device.dev_no, DropMulticastAddressIPFrontend, &ip_fe_prod->ip_stream_info[0], ip_delivery_desc_ptr, &free_index);

        if( OK == hdi_status )
        {
            /* ULive01724036: [ASTRO_5C_IPPVR] STB fails to recieve EMM after long run */
            if(NULL_CONSUMER_XCONNECTION == pcc->xconnection)
            {
                common_xconn = GetCommonXconnectionNumber();
                if ((XCONNECTION_INVALID != common_xconn) && (OK == XCIsValid(common_xconn, &xc_state)))
                {
                     RemoveSpecificIPStreamFromXconnection(common_xconn,IP_STREAM_TYPE_SI_DATA,FALSE);
                     RemoveSpecificIPStreamFromXconnection(common_xconn,IP_STREAM_TYPE_CA_DATA,FALSE);
                }
            }
            /* CR 1273069 - IP PVR - Demux Sharing support */
            memcpy(&ip_fe_prod->ip_stream_info[free_index].ip_desc,&ip_desc,sizeof(IP_ADDRESS_DESC));
            ip_fe_prod->ip_stream_info[free_index].stream_type = ip_delivery_desc_ptr->stream_type;
            pcc->ip_strm_info_indx = free_index;
            if(AddGroupToFrontend(pcc->pprod->prod_device.dev_no, JoinMulticastAddressIPFrontend,&ip_desc) != OK)
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RequestIPLock","AddGroupToFrontEnd function call failed"));
                hdi_status = NOT_OK;
                break;
            }

            /* It is required to un-register callback with the DBMAN for any
                update of SI and CA. The intention of having it here is,
                if there is unlock we will deschedule it and schdeule it when there
                is lock notification. */
            XCGetLock();
            ip_fe_prod->current_service.hardware_state = HS_AWAITING_SIGNAL_LOCK;
            XCFreeLock();

            UpdateServiceStatus(pcc);
        }

    }while(FALSE);/* To Stop for the first time itself */

    if(OK != hdi_status)
    {
        HandleTuneRequestFailure(pcc, hdi_status);
    }

#endif /* #ifdef (defined (CDI) && defined (IP_STACK_USED)) */

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestIPLock", "hdi_status %u", hdi_status));

    return(hdi_status);
}


/*******************************************************************************
 *
 *  Function Name : RequestCableLock
 *  Description   : Calls HDI functions to establish cable signal lock with
 *                  modulation and rate parmeters set in cable_signal struct
 *                  - informs dbman of a new transport stream
 *  Parameters    : delivery
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

static HDI_STATUS RequestCableLock(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)
{

    HDI_STATUS          hdi_status;
    DVB_CABLE_PARAMS    cableparams;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestCableLock","fre=%x, Sym_rate:%x, QAM: %d, FEC_I:%d FEC_O:%d",
                                                                    delivery->network.cable.frequency,
                                                                    delivery->network.cable.symbol_rate,
                                                                    delivery->network.cable.modulation,
                                                                    delivery->network.cable.FEC_inner,
                                                                    delivery->network.cable.FEC_outer));
    /* Frequency in the delivery desc is in 100 Hz, drivers expect in kHz. */
    cableparams.frequency = BcdToBinary(delivery->network.cable.frequency)/10L;

    if(delivery->network.cable.symbol_rate == SYMBOL_RATE_UNKNOWN)
    {
        cableparams.symbol_rate = SYMBOL_RATE_UNKNOWN;
    }
    else
    {
        /* Symbol rate in del. desc. is in 100 sym, drivers expect in  ksym. */
        cableparams.symbol_rate = BcdToBinary(delivery->network.cable.symbol_rate)/10L;
    }

    (void)ConvertApiQamToHdiQamType(delivery->network.cable.modulation, &cableparams.cable_qam_mode);
    (void)ConvertApiFecInnerToHdiFecRates(delivery->network.cable.FEC_inner, &cableparams.code_rate);
    (void)ConvertApiFecOuterToHdiFecOuter(delivery->network.cable.FEC_outer, &cableparams.outer_coding);

    hdi_status = HDIRequestCableLockXt(pcc->pprod->prod_device.dev_no, &cableparams);

    return(hdi_status);
}

/*******************************************************************************
 *
 *  Function Name : RequestSatGenericLock
 *  Description   : Calls HDI functions to establish satellite signal lock with
 *                  modulation and rate parmeters set in satellite_generic struct
 *                  - informs dbman of a new transport stream
 *  Parameters    : *pprod[IN]    - Pointer to the frontend producer
 *                  *delivery[IN] - Pointer to the delivery descriptor
 *  Changes       :
 *  Returns       : FEATURE_NOT_SUPPORTED - Feature not supported
 *                  OK - Success
 *
 ******************************************************************************/
static HDI_STATUS RequestSatGenericLock(XC_FRONTEND_PRODUCER *pprod, DELIVERY_DESC *delivery)
{
    HDI_STATUS hdi_status;
    DIGITAL_TUNE_REQUEST tune_params;
    DVB_SATELLITE_GENERIC_REQUEST sat_gen_request;

    /* CoreDebug("RequestSatGenericLock: tag: %d \n",delivery->tag); */

    if ((DESCRIPTOR_TAGS)delivery->tag != DT_SAT_DELIVERY_SYSTEM)
    {
        return FEATURE_NOT_SUPPORTED;
    }

    tune_params.mode = DVB_SATELLITE_GENERIC;


    /* convert delivery descriptor frequency in BCD into binary/decimal */
    /* Note: frequency is 32 bit BCD with decimal point after 3rd digit (GHz) */
    /* in order to store frequency in MHz, we need to /100,00 x 1,000,000 which equates to x100 */
    sat_gen_request.frequency = (ConvertBCD(delivery->network.satellite.frequency) * 10);

    /*
     * Update modulation from delivery descriptor
     */
    sat_gen_request.modulation = (SAT_MODULATION)delivery->network.satellite.modulation;

    /* Note: symbol rate is 28-bit BCD with decimal point  after 3rd digit (Mc/s) */
    /* place decimal after 3rd digit and then convert to units of 1Mcps */
    sat_gen_request.symbol_rate =
                                 (ConvertBCD(delivery->network.satellite.symbol_rate) * 100);


    /* Conversion from Spreading Factor to FEC Code rate of HDI. For Raysat project, the Spreading
     * factor is signalled in the FEC_inner field of private_satellite_delivery_system descriptor.
     * The valid values for Spreading factor are 1 to 7 that will be passed to driver in the
     * code_rate field.
     */
    (void)ConvertApiFecRatesToHdiSpreadingFactor(delivery->network.satellite.FEC_inner,
             &(sat_gen_request.code_rate));

    ConvertApiPolarisationToHdiPolarisation(delivery->network.satellite.polarisation,
                                                 &(sat_gen_request.polarisation));

    /* Orbital Position is passed as a 4 digit BCD where decimal point occurs after 3 digits
     * from application and this is converted to decimal before passing to HDI
     */
    sat_gen_request.orbital_position =
                       ConvertBCD(delivery->network.satellite.orbital_position);

    sat_gen_request.west_east_flag =
                       (SATELLITE_WEST_EAST_FLAG)delivery->network.satellite.west_east_flag;

    /* Not known about its usage as HDI spec doesnt explain, but works with value 0 as input */
    sat_gen_request.tune_request = (TAG)NULL;

    tune_params.digital_type.sat_generic_request = &sat_gen_request;

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatGenericLock","TUNE_DBG - Tuner ID %d Freq %ld modulation %d code rate %d symrate %ld pol %d orb_pos %d w_e_flag %d",
                    pprod->prod.prod_device.dev_no,
                    tune_params.digital_type.sat_generic_request->frequency,
                    tune_params.digital_type.sat_generic_request->modulation,
                    tune_params.digital_type.sat_generic_request->code_rate,
                    tune_params.digital_type.sat_generic_request->symbol_rate,
                    tune_params.digital_type.sat_generic_request->polarisation,
                    tune_params.digital_type.sat_generic_request->orbital_position,
                    tune_params.digital_type.sat_generic_request->west_east_flag));

    hdi_status = HDIRequestDigitalLockXt( pprod->prod.prod_device.dev_no, &tune_params);
    if (hdi_status == OK)
    {
        /* modify global copy of tuning parameters */
        XCGetLock();
        pprod->current_service.tuner_params.modulation_params.frequency =
                        tune_params.digital_type.sat_generic_request->frequency;
        pprod->current_service.tuner_params.modulation_params.modulation =
                        tune_params.digital_type.sat_generic_request->modulation;
        pprod->current_service.tuner_params.rate_params.code_rate =
                        tune_params.digital_type.sat_generic_request->code_rate;
        pprod->current_service.tuner_params.rate_params.symbol_rate =
                        tune_params.digital_type.sat_generic_request->symbol_rate;
        XCFreeLock();
    }

    return hdi_status;
}


/*******************************************************************************
 *
 *  Function Name : RequestSatLock
 *  Description   : Calls HDI functions to establish satellite signal lock with
 *                  modulation and rate parmeters set in satellite_signal struct
 *                  - informs dbman of a new transport stream
 *  Parameters    :*pprod, *delivery, *transport_ref, xconn
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static HDI_STATUS RequestSatLock(XC_FRONTEND_PRODUCER *pprod, DELIVERY_DESC *delivery,  TRANSPORT_REF *transport_ref, XCONNECTION xconn)
{
    HDI_STATUS hdi_status = NOT_OK;
    ULONG signal_frequency = 0;
    ULONG local_osc_frequency = 0;
    ULONG dev_caps = 0;
    MODULATION_PARAMS modulation = {0};
    MODULATION_PARAMS_EX modulation_ex = {SAT_DVB_S};
    RATE_PARAMS rate = {0};
    BOOLEAN inverted_spectrum = FALSE;
    LNB_PARAMS_EX lnb_config = {0};
#ifdef ENABLE_SATCR_SUPPORT
    POLARISATION temp_polarisation;
    SATCR_LNB_PARAMS lnb_params = {0};
    SATCR_PL_TUNE_REQUEST pl_tune_request = {0};
    SATCR_PL_SYNC_RETURN  ret_pl = {NOT_OK};
    ULONG  ret_ev = 0;
    ULONG  selected_lnb = (ULONG)SELECT_LNB_NONE;
    ULONG  msg_event = 0;
    STATUS post_status = NOT_OK;
    BOOLEAN is_home_network = FALSE;
    UBYTE lnb_no;
#endif /* ENABLE_SATCR_SUPPORT */
#ifdef ENABLE_FTM_SUPPORT
    FTM_TRANSPONDER_CONFIG ftm_config;
    FTM_STATUS ftm_status;
#endif
    CORE_CONNECTION * pcc = NULL;
    (void)transport_ref;

    dev_caps = pprod->prod.prod_device.dev_capability;

    if (OK != (hdi_status = GetLNBParams(pprod->prod.prod_device.dev_no, &lnb_config, delivery)))
    {
        return hdi_status;
    }

    /* Check if the current TS request for DVB-S2 and frontend supports only DVB-S */
    if (    (GET_MODULATION_SYSTEM(delivery->network.satellite.modulation) == DVB_SYSTEM_DVB_S2) &&
        !(dev_caps & XC_FRONTEND_DVB_S2))
    {
        /* Return feature not supported */
        return FEATURE_NOT_SUPPORTED;
    }

    /* convert delivery descriptor frequency in BCD into binary/decimal */
    /* Note: frequency is 32 bit BCD with decimal point after 3rd digit (GHz) */
    /* in order to store frequency in KHz, we need to /100,000 x 1,000,000 which equates to x10 */
    signal_frequency = (ConvertBCD(delivery->network.satellite.frequency) * 10);

    hdi_status = SetupLnb(pprod, signal_frequency, delivery->network.satellite.polarisation, &local_osc_frequency, &lnb_config);
    if(hdi_status == OK)
    {
        /* L-Band tuning frequency is LNB lo frequency subtracted from actual signal frequency */
        /* L-band frequency must always be positive */
        /* IF signal_freq is lower than LNB lo frequency, THEN invert modulation sense */
        if (signal_frequency < local_osc_frequency)
        {
            /* signal_frequency is lower than LNB local oscillator frequency, */
            /* so need to invert modulation sense */
            inverted_spectrum = (BOOLEAN)!lnb_config.inverts_spectrum;
            modulation.frequency = (local_osc_frequency - signal_frequency);
        }
        else
        {
            modulation.frequency = (signal_frequency - local_osc_frequency);
            inverted_spectrum = lnb_config.inverts_spectrum;
        }

        /* Retrieve DVB System ie., DVB-S or DVB-S2 */
        if (GET_MODULATION_SYSTEM(delivery->network.satellite.modulation) == DVB_SYSTEM_DVB_S2)
        {
            /* Set the modulation system to DVB-S2 */
            modulation_ex.mod_sys = SAT_DVB_S2;

            /*
            Boolean spect_invert is used to determine whether modulation to be
            inverted/non_inverted
            */
            switch(GET_MODULATION_TYPE(delivery->network.satellite.modulation))
            {
                case QPSK:
                    modulation.modulation = inverted_spectrum ? QPSK_SPECT_INV : QPSK_SPECT_NON_INV;
                    break;
                case MOD_8PSK:
                    modulation.modulation = inverted_spectrum ? SAT_8PSK_SPECT_INV : SAT_8PSK_SPECT_NON_INV;
                    break;
                default:
                    /* TODO: AUTO modulation for DVB-S2 is not support by the HDI interface. */
                    break;
            }

            switch (GET_ROLL_OFF_FACTOR(delivery->network.satellite.modulation))
            {
                case DVB_ROLL_OFF_0_20:
                    modulation_ex.rolloff = ROLLOFF_0_20;
                    break;

                case DVB_ROLL_OFF_0_25:
                    modulation_ex.rolloff = ROLLOFF_0_25;
                    break;

                case DVB_ROLL_OFF_0_35:
                    modulation_ex.rolloff = ROLLOFF_0_35;
                    break;

                default:
                    modulation_ex.rolloff = ROLLOFF_AUTO;
                    break;
            }
        }
        else
        {
            /* Set the DVB system to DVB-S */
            modulation_ex.mod_sys = SAT_DVB_S;

            /* Roll factor for DVB-S modulation */
            modulation_ex.rolloff = ROLLOFF_0_35;

            /*
            Boolean spect_invert is used to determine whether modulation to be
            inverted/non_inverted
            */
            switch(delivery->network.satellite.modulation)
            {
                case QPSK:
                    modulation.modulation = inverted_spectrum ? QPSK_SPECT_INV : QPSK_SPECT_NON_INV;
                    break;
                case QPSK_SPECTRUM_INVERT:
                    modulation.modulation = inverted_spectrum ? QPSK_SPECT_NON_INV : QPSK_SPECT_INV;
                    /*Somebody removed this break unintentionally, adding it again*/
                    break;
                    /* An inverted spectrum is not relevant to the following BPSK modulation schemes */
                case BPSK:
                    modulation.modulation = BPSK_TYPE_1;
                    break;
                case BPSK_SPECTRUM_INVERT:
                    modulation.modulation = BPSK_TYPE_2;
                    break;
                default:
                    /* need to assign a modulation scheme, arbitrarily choose QPSK */
                    modulation.modulation = inverted_spectrum ? QPSK_SPECT_INV : QPSK_SPECT_NON_INV;
                    break;
            }
        }

        /* Fill DVB-S2 structure as required in case of DVB-S2 supported frontend */
        modulation_ex.modulation = modulation.modulation;
        modulation_ex.frequency = modulation.frequency;

        /* Note: symbol rate is 28-bit BCD with decimal point  after 3rd digit (Msymbols/s) */
        /* place decimal after 3rd digit and then convert to units of 10 symbols per second */
        /* / 10,000(3rd digit) * (Msym/s) / 10 */
        rate.symbol_rate = (ConvertBCD(delivery->network.satellite.symbol_rate) * 10);

        (void)ConvertApiFecInnerToHdiFecRates(delivery->network.satellite.FEC_inner, &(rate.code_rate));

        /* This code is added to override the default FEC value if the FEC Auto mode is set as TRUE
         * by the Application */
        if (GetFECmode() == TRUE)
        {
            rate.code_rate = FEC_AUTO;
        }

        /* rate_params_index currently not used, arbitrarly set to zero */
        rate.rate_params_index = 0;
#ifdef ENABLE_SATCR_SUPPORT
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock", "GetDiSEqCSwitchMode() = %u",GetDiSEqCSwitchMode()));
        if ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())
            || (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
        {
            ConvertApiPolarisationToHdiPolarisation(delivery->network.satellite.polarisation,
                                                         &temp_polarisation);
            lnb_params.Polarization = (UBYTE)temp_polarisation;

            if (local_osc_frequency == lnb_config.lo2)
            {
                lnb_params.LNB_band = 1;
            }
            else
            {
                lnb_params.LNB_band = 0;
            }
            if(multiple_lnb_support)
            {
                lnb_no = GetLNBNoByProd(pprod->prod.prod_device.dev_no);
                selected_lnb = lnb_params_ex[lnb_no].diseqc_port_mapped;
            }
            else
            {
                selected_lnb = (ULONG)SELECT_LNB_NONE;
            }
            switch (selected_lnb)
            {
                case SELECT_LNB_B:
                {
                    lnb_params.Satellite_position = 1;
                }
                break;

                case SELECT_LNB_A:
                default:
                {
                    lnb_params.Satellite_position = 0;
                }
                break;
            }
            lnb_params.satcr_no = GetAttachedSatcrNo(pprod->prod.prod_device.dev_no);
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock", "TUNE_DBG SATCR - TUNING Tuner ID %d LOC OSC FREQ %ld IF Freq %ld  mod_sys %d modulation %d roll %d rate %d symrate %ld Satellite Pos %d Pol %d Band %d satcr_no %d",
                        pprod->prod.prod_device.dev_no,
                        local_osc_frequency,
                        modulation.frequency,
                        modulation_ex.mod_sys,
                        modulation_ex.modulation,
                        modulation_ex.rolloff,
                        rate.code_rate,
                        rate.symbol_rate,
                        lnb_params.Satellite_position,
                        lnb_params.Polarization,
                        lnb_params.LNB_band,
                        lnb_params.satcr_no));

            pl_tune_request.device_no      = pprod->prod.prod_device.dev_no;
            pl_tune_request.lnb_params     = lnb_params;
            pl_tune_request.modulation_ex  = modulation_ex;
            pl_tune_request.rate           = rate;
            pl_tune_request.frontend_caps  = dev_caps;
            pl_tune_request.xconn          = xconn;

            /* CQ01254096*/
            is_home_network = IsHomeNetwork(transport_ref->original_network_id);

            /* Check if the n/w id is of home network. If home n/w, request for TS lock is done. Else power off command is used before TS lock of third party service. */
            if(TRUE == is_home_network)
            {
                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock","post SATCR_EV_NEW_HOME_TS_TUNE_REQUEST for xconn %d", pl_tune_request.xconn));
                msg_event = SATCR_EV_NEW_HOME_TS_TUNE_REQUEST;
            }
            else
            {
                msg_event = SATCR_EV_NEW_TS_THIRD_PARTY_TUNE_REQUEST;
            }
            post_status = OSQEasyPostSyncTimeout(&pl_tune_request,
                        sizeof(SATCR_PL_TUNE_REQUEST),
                        SATCR_EV_QUEUE,
                        SVM_TASK,
                        SATCR_TASK,
                        msg_event,
                        &ret_ev,
                        (void *)&ret_pl,
                        sizeof(ret_pl),
                        OS_NO_TIMEOUT);

            hdi_status = ret_pl.status;
            TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock","SATCR - OSQEasyPostSyncTimeout return status %d", post_status));
        }
        else
#endif /* ENABLE_SATCR_SUPPORT */
        {
#ifdef ENABLE_FTM_SUPPORT
            if (GetDiSEqCSwitchMode() == SWITCH_MODE_FTM)
            {
                ftm_config.core_tuner_id = (UBYTE)pprod->prod.prod_device.dev_no;
                ftm_config.signal_frequency = modulation.frequency * 1000;
                ftm_config.polarisation = delivery->network.satellite.polarisation;
                ftm_config.tone_control = pprod->current_service.tuner_params.tone_on;

                ftm_status = FTMRequestTransponder(&ftm_config);

                if(FTM_STATUS_OK == ftm_status)
                {
                    /*
                    * Drivers expect frequency in units of KHz.
                    */
                    modulation.frequency = ftm_config.channel_frequency/1000;
                    modulation_ex.frequency = ftm_config.channel_frequency/1000;
                    hdi_status = OK;
                }
                else
                {
                    hdi_status = OK;
                }

            }
#endif
            if (hdi_status == OK)
            {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock","TUNE_DBG - TUNING - Tuner ID %d LOC OSC FREQ %ld IF Freq %ld mod_sys %d modulation %d roll %d rate %d symrate %ld rateparam %d",
                                pprod->prod.prod_device.dev_no,
                                local_osc_frequency,
                                modulation_ex.frequency,
                                modulation_ex.mod_sys,
                                modulation_ex.modulation,
                                modulation_ex.rolloff,
                                rate.code_rate,
                                rate.symbol_rate,
                                rate.rate_params_index));

                /*If tune req is set as TRUE actual request to SHIM then prev and curr del desc are same. Hence generate the handle exactly before request sat lock*/
                if((TRUE == StepScan_IsSearching()) && (TRUE == StepScan_GetTuneReqStatus()))
                {
                    (void)XCGetCoreConnection(xconn, &pcc);
                    /*Generate the new handle only if the handle is illegal in case of same entry point is tuned again during scan*/
                    if((NULL != pcc) && (XCONNECTION_HANDLE_ILLEGAL == pcc->xconn_handle))
                    {
                        pcc->xconn_handle = XCGenerateXconnHandle();
                        if(OK != HDISHIMSetXconnHandle(pprod->prod.selected_fe, pprod->prod.prod_device.dev_no, pcc->xconnection, pcc->xconn_handle))
                        {
                            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock",
                                                            "xconn[%lu] is not sharing the devivce no[%lu] or xconn_handle is not valid\n",
                                                            pcc->xconnection, pcc->pprod->prod_device.dev_no));
                        }
                        else
                        {
                            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock",
                                                                                                                        "xconn_handle[%lu] for index[%u]",
                                                                                                                        pcc->xconn_handle));
                        }
                    }
                }

            /* Interface below support both DVB-S and DVB-S2 modulation */
            if (dev_caps & XC_FRONTEND_DVB_S2)
            {
                hdi_status = HDIRequestSatLockXtEx(pprod->prod.prod_device.dev_no, &modulation_ex, &rate);
                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock","TUNE_DBG - HDIRequestSatLockXtEx return status %d", hdi_status));
            }
            else
            {
                hdi_status = HDIRequestSatLockXt(pprod->prod.prod_device.dev_no, &modulation, &rate);
                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock","TUNE_DBG - HDIRequestSatLockXt return status %d", hdi_status));
            }
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestSatLock","CCA  conn 0"));
        }
        }

        if (hdi_status == OK)
        {
            /* modify global copy of tuning parameters */
            XCGetLock();
            memcpy(&pprod->current_service.tuner_params.modulation_params, &modulation, sizeof(MODULATION_PARAMS)) ;
            memcpy(&pprod->current_service.tuner_params.rate_params, &rate, sizeof(RATE_PARAMS));
            XCFreeLock();
        }
    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"RequestSatLock","XCONN_DBG - at[%u] RequestSatLock staus %d", OSTimeGet(), hdi_status));
    return(hdi_status);
}

/*******************************************************************************
 *
 *  Function Name : RequestDTTVLock
 *  Description   : Calls HDI functions to establish terrestrial signal lock with
 *                  modulation  parmeters set in dttv_modulation_params struct
 *                  - informs dbman of a new transport stream
 *  Parameters    : None
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
static HDI_STATUS RequestDTTVLock(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)
{
    HDI_STATUS hdi_status = NOT_OK;
    DIGITAL_TUNE_REQUEST modlulation_param;
#ifndef ENABLE_ISDBTb_SUPPORT
    DTTV_MODULATION_PARAMS modulation;
    DVB_T2_TUNE_REQUEST t2_modulation;
#else
    ISDBT_TUNE_REQUEST isdb_t_modulation = {0};
#endif /*! ENABLE_ISDBTb_SUPPORT */

    /* set the modulation frequency
     * pass the frequency strate through and make the drivers x10
     */
#ifndef ENABLE_ISDBTb_SUPPORT
    if(delivery->tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM)
    {
        modlulation_param.digital_type.dvb_request = &modulation;
        modlulation_param.mode = DVB_TERRESTRIAL;

        modulation.frequency        = delivery->network.terrestrial.frequency;
        modulation.carrier_mode     = DTTVConvertApiToHdiCarrierMode(delivery->network.terrestrial.transmission_mode);
        modulation.bandwidth        = DTTVConvertApiToHdiBandwidth(delivery->network.terrestrial.bandwidth);
        modulation.guard            = DTTVConvertApiToHdiGuardInterval(delivery->network.terrestrial.guard_interval);
        modulation.qam_mode         = DTTVConvertApiToHdiQam(delivery->network.terrestrial.constellation);
        modulation.code_rate        = DTTVConvertApiToHdiCodeRate(delivery->network.terrestrial.code_rate_hi);
        modulation.hierarchy        = DTTVConvertApiToHdiHierarchy(delivery->network.terrestrial.hierarchy_info);
        modulation.spectrum_mode    = DTTV_SPECTRUM_AUTO;
        modulation.stream_hierarchy = HIGH_PRIORITY_STREAM;
        modulation.tune_request     = (TAG)pcc->xconnection;

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestDTTVLock",
                    "DVB-T Tune param fre=0x%x bw=%d hierarchy_info = %d code_rate = %d constellation = %d",
                    modulation.frequency,
                    modulation.bandwidth,
                    modulation.hierarchy,
                    modulation.code_rate,
                    modulation.qam_mode));

    }
    else if(delivery->tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM)
    {
        modlulation_param.digital_type.dvb_t2_request = &t2_modulation;
        modlulation_param.mode      = DVB_T2_TERRESTRIAL;

        t2_modulation.frequency     = delivery->network.t2_terrestrial.frequency;
        t2_modulation.carrier_mode  = DTTVConvertApiToHdiCarrierMode(delivery->network.t2_terrestrial.transmission_mode);
        t2_modulation.bandwidth     = DTTVConvertApiToHdiBandwidth(delivery->network.t2_terrestrial.bandwidth);
        t2_modulation.guard         = DTTVConvertApiToHdiGuardInterval(delivery->network.t2_terrestrial.guard_interval);
        t2_modulation.io_mode       = DTTVConvertApiToHdiIoMode(delivery->network.t2_terrestrial.siso_miso);
        t2_modulation.tune_type     = GetDigitalTuneType(pcc);
        t2_modulation.papr_mode     = PAPR_AUTO;
        t2_modulation.pilot         = PILOT_AUTO;
        t2_modulation.ext_carrier   = CARRIER_MODE_AUTO;
        t2_modulation.const_rotation= CONSTELLATION_AUTO;
        t2_modulation.spectrum      = DTTV_SPECTRUM_AUTO;
        t2_modulation.plp_type      = TUNER_TPS_DVBT2_PLP_TYPE_AUTO;
        t2_modulation.plp_id        = delivery->network.t2_terrestrial.plp_id;

        /* Increment dttv qualifier, it should never be ZERO */
        current_tune_qualifier += 1;
        if(current_tune_qualifier == 0)
        {
            current_tune_qualifier = 1;
        }
        t2_modulation.tune_request  = (TAG)current_tune_qualifier;

        XCGetLock();
        ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->tune_request_qualifier = current_tune_qualifier;
        XCFreeLock();

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestDTTVLock",
                    "DVB-T2 Tune param fre=0x%x bw=%d carrier_mode=%d plp_id=%d guard=%d io_mode=%d tune_type=%d tune_request=%d",
                    t2_modulation.frequency,
                    t2_modulation.bandwidth,
                    t2_modulation.carrier_mode,
                    t2_modulation.plp_id,
                    t2_modulation.guard,
                    t2_modulation.io_mode,
                    t2_modulation.tune_type,
                    t2_modulation.tune_request));
    }
#else
    if(delivery->tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
    {
        modlulation_param.digital_type.isdbt_request = &isdb_t_modulation;
        modlulation_param.mode = ISDB_TERRESTRIAL;
        isdb_t_modulation.frequency    = delivery->network.isdb_tb_delivery.frequency;
        isdb_t_modulation.guard        = DTTVConvertApiToHdiGuardInterval(delivery->network.isdb_tb_delivery.guard_interval);
        isdb_t_modulation.carrier_mode = DTTVConvertApiToHdiCarrierMode(delivery->network.isdb_tb_delivery.transmission_mode);
        isdb_t_modulation.bandwidth    = BANDWIDTH_6MHZ;
        isdb_t_modulation.spectrum     = DTTV_SPECTRUM_AUTO;
        isdb_t_modulation.tune_request = (TAG)current_tune_qualifier;

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestDTTVLock",
                    "ISDBTb Tune param fre=0x%x guard=%d carrier_mode=%d bandwidth = %d spectrum=%d tunereq = %d",
                    isdb_t_modulation.frequency,
                    isdb_t_modulation.guard,
                    isdb_t_modulation.carrier_mode,
                    isdb_t_modulation.bandwidth,
                    isdb_t_modulation.spectrum,
                    isdb_t_modulation.tune_request));
    }
#endif /*! ENABLE_ISDBTb_SUPPORT */

    /* HDI_EV_DTTV_FRONT_END_LOCKED_XT posted from HDI to SVM QUEUE when/if successful */
    hdi_status = HDIRequestDigitalLockXt(pcc->pprod->prod_device.dev_no, &modlulation_param);

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestDTTVLock","hdi_status = %d ",hdi_status));

    return(hdi_status);
}

/*******************************************************************************
 *  *CQ771834: Changes for ATSC terrestrial (CJH)*
 *
 *  Function Name   : RequestATSCTerrestrialLock
 *  Description     : Calls HDI functions to establish ATSC terrestrial signal lock
 *  Parameters      : CORE_CONNECTION, *delivery
 *  Changes         :
 *  Returns         : HDI_STATUS
 *
 ******************************************************************************/
static HDI_STATUS RequestATSCTerrestrialLock(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)
{
    HDI_STATUS hdi_status = OK;
    ATSC_TUNE_REQUEST atsc_request = {0};
    DIGITAL_TUNE_REQUEST modlulation_param;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestATSCTerrestrialLock", "RequestATSCTerrestrialLock >> fre=%x, Mod:%d"
        ,delivery->network.atsc_terrestrial_delivery.frequency
        ,delivery->network.atsc_terrestrial_delivery.modulation ));

    /* set the modulation frequency */
    modlulation_param.digital_type.atsc_request = &atsc_request;
    modlulation_param.mode = ATSC_TERRESTRIAL;
    atsc_request.frequency = BcdToBinary(delivery->network.atsc_terrestrial_delivery.frequency)/10L;

    /* set the carrier mode */
    switch(delivery->network.atsc_terrestrial_delivery.modulation)
    {
        case ATSC_TRANSMISSION_SCTE_MODE_1:
            atsc_request.modulation = SCTE_MODE_1;
            break;
        case ATSC_TRANSMISSION_SCTE_MODE_2:
            atsc_request.modulation = SCTE_MODE_2;
            break;
        case ATSC_TRANSMISSION_ATSC_8VSB:
            atsc_request.modulation = ATSC_8VSB;
            break;
        case ATSC_TRANSMISSION_ATSC_16VSB:
            atsc_request.modulation = ATSC_16VSB;
            break;
        default:
            break;
    }

    hdi_status = HDIRequestDigitalLockXt(pcc->pprod->prod_device.dev_no,&modlulation_param);
    return(hdi_status);
}

/*******************************************************************************
 *
 *  Function Name : FrameDiseqc10SwitchCmdDataByte
 *  Description   : Frames the DiSEqC port group-0 (i.e., 1x4 switch)
 *                  command databyte for the given LNB configurations
 *  Parameters    :

 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS FrameDiseqc10SwitchCmdDataByte( UBYTE *data_byte,
                                                ULONG polarisation,
                                                BOOLEAN activate_22khz,
                                                ULONG diseqc10_switch)
{
    STATUS status = OK;

    if (data_byte != NULL)
    {
        *data_byte = (UBYTE)0xF0; /* set higher nibble to reset prev. values */

        /*
         * NOTE: in the data byte lower four bits
         * B0 => LNB band selection(22khz required/not)
         * B1 => Polarisation seleection
         * B2B3 => DiSEqC1.0 (Committed switch) selection
         */

        /* set bit-0 */
        if (activate_22khz == TRUE)
        {
            /* LNB high band selection */
            *data_byte |= 0x01; /*xxxx xxx1*/
        }
        else
        {
            /* LNB low band selection */
            *data_byte |= 0x00; /*xxxx xxx0*/
        }

        /* set bit-1 */
        switch(polarisation)
        {
            case DVB_POLARISATION_V:
            case DVB_POLARISATION_CR:
                *data_byte |= 0x00; /*xxxx xx0x*/
                break;

            case DVB_POLARISATION_H:
            case DVB_POLARISATION_CL:
                *data_byte |= 0x02; /*xxxx xx1x*/
                break;

            default:
                status = ERROR;
                break;
        }

        /* set bits-2&3 */
        switch((SELECT_LNB_AB)diseqc10_switch)
        {
            case SELECT_LNB_A:
                *data_byte |= 0x00; /*xxxx 00xx*/
                break;

            case SELECT_LNB_B:
                *data_byte |= 0x04; /*xxxx 01xx*/
                break;

            case SELECT_LNB_C:
                *data_byte |= 0x08; /*xxxx 10xx*/
                break;

            case SELECT_LNB_D:
                *data_byte |= 0x0C; /*xxxx 11xx*/
                break;

            default:
                status = ERROR;
                break;
        }
    }
    else
    {
        status = ERROR;
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : SetLnb22KHzToneAppPreference
 *  Description   : This caches the 22Khz enable/disable preference set by
 *                : application.
 *
 *  Arguments In  : lnb22khzflag.
 *
 *  Modifies      : g_22KHzOnOffFlag.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SetLnb22KHzToneAppPreference(BOOLEAN lnb22khzflag)
{
   UBYTE os_err = OS_NO_ERR;
   STATUS status = OK;
   OSSemPend(g_lnb22khzflag_mutex, OS_NO_TIMEOUT, &os_err);
   g_22KHzOnOffFlag = lnb22khzflag;
   os_err |= (UBYTE)OSSemPost(g_lnb22khzflag_mutex);
   if (os_err != OS_NO_ERR)
   {
      status = NOT_OK;
   }
   return(status);
}


/****************************************************************************
 *
 *  Function Name : GetLnb22KHzToneAppPreference
 *  Description   : This returns the 22Khz enable/disable preference set by
 *                : application.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN GetLnb22KHzToneAppPreference(void)
{
   UBYTE os_err = OS_NO_ERR;
   BOOLEAN lnb22khzflag;
   OSSemPend(g_lnb22khzflag_mutex, OS_NO_TIMEOUT, &os_err);
   lnb22khzflag = g_22KHzOnOffFlag;
   os_err = (UBYTE)OSSemPost(g_lnb22khzflag_mutex);
   return(lnb22khzflag);
}


/*******************************************************************************
 *
 *  Function Name : SetupLnb
 *  Description   : Calls HDI functions to establish LNB
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static HDI_STATUS SetupLnb(XC_FRONTEND_PRODUCER *pprod,
                            ULONG signal_frequency,
                            UBYTE polarisation,
                            ULONG *local_osc_frequency,
                            LNB_PARAMS_EX *lnb_config)
{
    HDI_STATUS  hdi_status = OK;
    ULONG       switch_point;
    ULONG       min_frequency;
    ULONG       max_frequency;
    BOOLEAN     activate22KHztone;
    ULONG       selected_lnb;
    DEVICE_NO   tuner_id = 0;
    BOOLEAN     is_diseqc_used = FALSE;
    POLARISATION temp_polarisation;
    UBYTE lnb_no;
    DISEQC_SWITCH_MODE switch_mode = GetDiSEqCSwitchMode();

    tuner_id = pprod->prod.prod_device.dev_no;
#ifdef FEATURE_DUAL_SATCR
    if (GetDiSEqCSwitchMode() == SWITCH_MODE_SATCR)
    {
    hdi_status = HDISHIM_AttachLNB( tuner_id, GetAttachedSatcrNo(tuner_id));
    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetupLnb","HDISHIM_AttachLNB tuner_id %d status %d", tuner_id, hdi_status));
    }
#endif
    lnb_no = GetLNBNoByProd(tuner_id);
    /*ULive01750831 - LNB power control from application layer*/
    hdi_status = HDISelectLnbPolarisationControlXt(SATELLITE, tuner_id,
                    lnb_params_ex[lnb_no].polarisation_mode);
    switch (lnb_config->lnb_type)
    {
        case LNB_TYPE_NORTH :
            if(polarisation == DVB_POLARISATION_H)
            {
                if (signal_frequency >= lnb_config->switch_point)
                {
                *local_osc_frequency = lnb_config->lo2;
                }
                else
                {
                *local_osc_frequency = lnb_config->lo1;
                }
            }
            else if(polarisation == DVB_POLARISATION_V)
            {
                *local_osc_frequency = lnb_config->lo3;
            }
            activate22KHztone = FALSE;
            break;
        case LNB_TYPE_SOUTH :
            if(polarisation == DVB_POLARISATION_H)
            {
                *local_osc_frequency = lnb_config->lo1;
            }
            else
            {
                *local_osc_frequency = lnb_config->lo2;
            }
            activate22KHztone = FALSE;
        break;
        case LNB_TYPE_DIGITAL_NORTH:
             *local_osc_frequency = CLIENT_GetDigitalLnbValues(signal_frequency,LNB_TYPE_DIGITAL_NORTH,polarisation);
            activate22KHztone = FALSE;
        break;
        case LNB_TYPE_DIGITAL_SOUTH:
            *local_osc_frequency = CLIENT_GetDigitalLnbValues(signal_frequency,LNB_TYPE_DIGITAL_SOUTH,polarisation);
            activate22KHztone = FALSE;
        break;
        case LNB_TYPE_UNIVERSAL:
        case LNB_TYPE_VH:
        case LNB_TYPE_C_BAND:
        default:
            (void)GetRfRange((ULONG)pprod->prod.selected_fe, tuner_id, &min_frequency, &max_frequency);
            switch_point = CalculateSwitchPoint(min_frequency, signal_frequency, lnb_config);

            if (signal_frequency >= switch_point)
            {
                /* KHz frequency of LNB local oscillator */
                *local_osc_frequency = lnb_config->lo2;
                activate22KHztone = (lnb_config->lnb_22khz_tone != LNB_22KHZ_TONE_INVALID) ?
                    lnb_config->lnb_22khz_tone : GetLnb22KHzToneAppPreference();
            }
            else
            {
                *local_osc_frequency = lnb_config->lo1;
                activate22KHztone = (lnb_config->lnb_22khz_tone != LNB_22KHZ_TONE_INVALID) ?
                    lnb_config->lnb_22khz_tone : FALSE;
            }
        break;
     }

#ifdef ENABLE_SATCR_SUPPORT
    if ((SWITCH_MODE_SATCR == switch_mode)
        || (SWITCH_MODE_EN50607 == switch_mode))
    {
        /* deactivate 22KHz tone Fore SATCR */
        activate22KHztone = FALSE;

        /* DO NOT MAKE HDI CALL UNLESS A CHANGE IS NECESSARY */
        if(activate22KHztone != pprod->current_service.tuner_params.tone_on)
        {
            hdi_status = HDIActivateLnb22KHzToneXt(SATELLITE, tuner_id,activate22KHztone);
            if(hdi_status == OK )
            {
                XCGetLock();
                pprod->current_service.tuner_params.tone_on = activate22KHztone;
                XCFreeLock();
            }
        }
    }
    else
#endif /* ENABLE_SATCR_SUPPORT */
    {
        if (multiple_lnb_support)
        {
            selected_lnb = lnb_params_ex[lnb_no].diseqc_port_mapped;

            if ((ULONG)SELECT_LNB_NONE != selected_lnb)
            {
                is_diseqc_used = TRUE;
            }
        }
        else
        {
            selected_lnb = (ULONG)SELECT_LNB_NONE;
            is_diseqc_used = FALSE;
        }

        /* setting diseqc commands for low/high band and HORIZONTAL/VERTICAL polarisation */
        if(is_diseqc_used == TRUE)
        {
            SendDiseqcCommand ( tuner_id,
                                selected_lnb,
                                activate22KHztone,
                                polarisation);
        }
        else
        {
            /* reset value, when no need to send any commands */
            SetDiseqcDataByteForProd(tuner_id, 0);
        }

#if (defined (CORE_SUPRESS_TONE_VOLTAGE_SIGNAL) || defined (ENABLE_FTM_SUPPORT))
        if ((switch_mode == SWITCH_MODE_DISEQC) ||
            (switch_mode == SWITCH_MODE_FTM))
        {
            /*
            * ULive01743195:-Voltage Control Signaling should be sent prior to
            * sending DiSEqC Command.
            */
            XCGetLock();
            pprod->current_service.tuner_params.tone_on = activate22KHztone;
            XCFreeLock();
        }
        else
#endif /* (defined (CORE_SUPRESS_TONE_VOLTAGE_SIGNAL) || defined (ENABLE_FTM_SUPPORT)) */
        {

            /* only interested in lsb of polarisation byte - circular polarisation NOT allowed */
            /* Set LNB polarisation to either HORIZONTAL or VERTICAL */
            /* DO NOT MAKE HDI CALL UNLESS A CHANGE IS NECESSARY */
            /* if (polarisation != tuner_params.polarisation) */
            if((ConvertApiPolarisationToHdiPolarisation(polarisation,&temp_polarisation)) == OK)
            {
                hdi_status = HDISetLnbPolarisationXt(SATELLITE, tuner_id,temp_polarisation);

                if ( hdi_status == POLARISATION_CONTROL_DISABLED )
                {
                    /* This is to prevent core from deleting the null consumer
                     * xconnection.
                     * If we return NOT_OK, we think there are no resources
                     * available and hence we delete the null consumer xconnection.
                     * If there is a single LNB for more than one box, this will
                     * occur as a problem.
                     *
                     */
                    hdi_status = OK;
                }

                else if(hdi_status == OK)
                {
                    /* activate/deactivate 22KHz tone to select LNB local oscillator */
                    /* DO NOT MAKE HDI CALL UNLESS A CHANGE IS NECESSARY */

                    /*CQ1504348 - Unable to watch the AV for NSS satellite services while tuning from Thaicom C band satellite services */
                    if((GetTunerLoopThroughStatus() == TRUE) ||
                       (activate22KHztone != pprod->current_service.tuner_params.tone_on))
                    {
                        hdi_status = HDIActivateLnb22KHzToneXt(SATELLITE, tuner_id,
                            activate22KHztone);
                        if(hdi_status == OK )
                        {
                            XCGetLock();
                            pprod->current_service.tuner_params.tone_on = activate22KHztone;
                            XCFreeLock();
                        }
                    }
                }
            }
        }
    }
    return(hdi_status);
}

/*******************************************************************************
 *
 *  Function Name : ReAdjustLNB
 *  Description   : Call from core itself to establish LNB
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS ReAdjustLNB(XC_FRONTEND_PRODUCER *pprod, DELIVERY_DESC *delivery, XCONNECTION xconn)
{
    HDI_STATUS hdi_status = NOT_OK;
    ULONG local_osc_frequency = 0;
    ULONG signal_frequency = 0;
    LNB_PARAMS_EX lnb_config = {0};

    if(OK != (hdi_status = GetLNBParams(pprod->prod.prod_device.dev_no, &lnb_config, delivery)))
    {
        return hdi_status;
    }

    /* convert delivery descriptor frequency in BCD into binary/decimal */
    /* Note: frequency is 32 bit BCD with decimal point after 3rd digit (GHz) */
    /* in order to store frequency in KHz, we need to /100,000 x 1,000,000 which equates to x10 */
    signal_frequency = (ConvertBCD(delivery->network.satellite.frequency) * 10);

    hdi_status = SetupLnb(pprod, signal_frequency, delivery->network.satellite.polarisation, &local_osc_frequency, &lnb_config);

    return hdi_status;
}

/*******************************************************************************
 *
 *  Function Name : GetDeliveryDescTagFromProdType
 *  Description   : Call from core itself to get the front end tag value
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
UBYTE GetDeliveryDescTagFromProdType(ULONG prod_type)
{
    UBYTE delivery_tag = 0;
#ifndef ENABLE_ISDBTb_SUPPORT
    DIGITAL_FRONTEND_CAPS digital_capability_p = {0,{0}};
#endif /* !ENABLE_ISDBTb_SUPPORT */

    /* Fill in the tag to request the proper delivery descriptor */
    switch(prod_type)
    {
        case PDT_CABLEFRONTEND:
            delivery_tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
            break;
        case PDT_DTTVFRONTEND:
#ifndef ENABLE_ISDBTb_SUPPORT
       /* If drivers are capable of DVBT2 then give preference to DVBT2 */
        (void)HDIGetDigitalLockCapability(&digital_capability_p);

        if(digital_capability_p.front_end_supported & DVB_T2_TERRESTRIAL_SUPPORTED)
        {
            delivery_tag = (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
        }
        else
        {
            delivery_tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;
        }
#else
        delivery_tag = (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM;
#endif /* !ENABLE_ISDBTb_SUPPORT */
        break;

        case PDT_MEMORYFRONTEND:
        case PDT_IPFRONTEND:
            delivery_tag = DT_IP_DELIVERY_SYSTEM;
        break;

        default:
        case PDT_SATFRONTEND:
            delivery_tag = (UBYTE)DT_SAT_DELIVERY_SYSTEM;
            break;
    }

    return delivery_tag;
}

/*******************************************************************************
 *
 *  Function Name : CurrentTransportRef
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

BOOLEAN GetCurrentTransportRef(CORE_CONNECTION *pcc, TRANSPORT_REF *transport_ref)
{
    XC_FRONTEND_PRODUCER *pprod = NULL;
    XC_IPFE_PRODUCER    *iprod = NULL;
    BOOLEAN ts_valid = FALSE;

    if (pcc->pprod != NULL)
    {
        if(XCONNTYPE_VOD_PLAYBACK == pcc->conn_type)
        {
                iprod = (XC_IPFE_PRODUCER *)(pcc->pprod);
                transport_ref->transport_stream_id = iprod->current_service.transport_stream_id;
                transport_ref->original_network_id = iprod->current_service.original_network_id;
                transport_ref->valid = iprod->current_service.tsref_valid;
                ts_valid = iprod->current_service.tsref_valid;
        }
        else
        {
               pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
               transport_ref->transport_stream_id = pprod->current_service.transport_stream_id;
               transport_ref->original_network_id = pprod->current_service.original_network_id;
               transport_ref->valid = pprod->current_service.tsref_valid;
               ts_valid = pprod->current_service.tsref_valid;
        }
    }
    return (ts_valid);
}


/*******************************************************************************
 *
 *  Function Name : GetCurrentDelivery
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void GetCurrentDelivery(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)
{
    *delivery = ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.delivery;
    return;
}


/******************************************************************************
 *
 *  Function Name : IsTerrestrialService
 *  Description   : This fucntion will check if the service using the xconnection
 *                  is a terrestrial service.
 *
 *  Parameters    : IN : XCONNECTION xconnection
 *  Returns       : TRUE - if service is terrestrial, FALSE otherwise
 *
 *****************************************************************************/
BOOLEAN IsTerrestrialService(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc = NULL;
    DELIVERY_DESC current_delivery = {0};
    BOOLEAN ret_val = FALSE;

    XCGetLock();
    /* get core_connection */
    if(OK == XCGetCoreConnection (xconnection, &pcc))
    {
        /* get the delivery Descriptor */
        GetCurrentDelivery(pcc, &current_delivery);
    }
    XCFreeLock();

#ifndef ENABLE_ISDBTb_SUPPORT
    if((current_delivery.tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM)||
       (current_delivery.tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM))
#else
            if (current_delivery.tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
#endif /* !ENABLE_ISDBTb_SUPPORT */
    {
        ret_val = TRUE;
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : TransportRef
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void TransportRef(CORE_CONNECTION *pcc, USHORT ts_id, USHORT on_id)
{
    XC_FRONTEND_PRODUCER * pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

    XCGetLock();
    pprod->current_service.transport_stream_id = ts_id;
    pprod->current_service.original_network_id = on_id;
    pprod->current_service.tsref_valid = TRUE;
    XCFreeLock();
}

/***************************************************************************
 Name:          ActionDigitalTuneFrontEndLocked
 Function:      Acts upon receipt of HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT.
                Payload contains Tag identifying rate parameter set for which
                lock was achieved.
 Parameters:    *payload[IN] - Pointer to the payload containing the data
                               sent alongwith the front end locked event
 Changes:       Hardware state, timeout counts etc.
 Returns:       OK - Success.
                NOT_OK - Failure
 ***************************************************************************/
STATUS ActionDigitalTuneFrontEndLocked(void *payload)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    DELIVERY_DESC    delivery_desc;
    XC_FRONTEND_PRODUCER *pprod = NULL;
    HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT *pld = NULL;

    pld = (HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT *)payload;

    if (XCGetCoreConnection(((HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT *)payload)->xconnection,
                            &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
            /* CQ902200 */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_LOCKED;
            XCFreeLock();
        }
    }

    /* if performing step scan then inform step scan object */
    if ( StepScan_IsSearchStarted() == TRUE )
    {
        /* drivers don't return locked params, so set descriptor to invalid */
        delivery_desc.tag = (UBYTE)DT_FORBIDDEN;
        StepScan_FrontEndLocked(&delivery_desc, payload);

        status = OK;
    }
    else if( EitscScan_IsRunning() == TRUE )
    {
        status = EitscScan_FrontEndLocked();
    }
    else if(IsMFNTuneInProgress(pld->xconnection) == TRUE)
    {
       status = MFN_FrontEndLocked(((HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT *)payload)->xconnection);
    }
    else
    {

        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDigitalTuneFrontEndLocked","CCA  conn %d",
                        ((HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT *)payload)->xconnection));

        PERF_DBG(("\n>%lu:PERF_DBG> ActionDigitalTuneFrontEndLocked CHAN_CHANGE_ANALYSIS  conn %lu \n",
            OSTimeGet(),(ULONG)(((HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT *)payload)->xconnection)));

        if (XCGetCoreConnection(((HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT *)payload)->xconnection, &pcc) == OK)
        {
            XCGetLock();
            pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
            XCFreeLock();

            if((GetDigitalTuneType(pcc) == DIGITAL_TUNE_L1) && ((ULONG)pld->tag == pprod->tune_request_qualifier))
            {
                status = ProcessDigialTuneFrontEndLockedLevel1(pcc);
            }
            else if (pcc->pprod != NULL)
            {
                EnterSignalLocked(pcc);
                status = OK;
            }
        }
    }

    return(status);

}

/***************************************************************************
 Name:          MFN_FrontEndLocked
 Function:
 Changes:
 ***************************************************************************/
static STATUS MFN_FrontEndLocked(XCONNECTION xconn)
{
    STATUS status = OK;

#ifdef MFN_SCAN
    CORE_CONNECTION *pcc = NULL;
    XC_FRONTEND_PRODUCER * pfp;
    PL_MFN_ALTERNATE_FREQUENCY_LOCKED new_locked_frequency_payload = {0, 0, 0};
    PL_MFN_ALTERNATE_FREQUENCY_LOCKED_EX new_locked_frequency_payload_ex = {0, 0, {0}};
    DLD_PL_MFN_BEST_FREQ dld_new_freq;
    SERVICE_REF dld_ref = {0, 0, 0};
    CURRENT_TS_MFN_LIST *current_ts_info_ptr = NULL;

    if (XCGetCoreConnection(xconn, &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
             pfp = (XC_FRONTEND_PRODUCER *)pcc->pprod;

             if(OK == MFN_LocateSlotOfXconn(xconn,&current_ts_info_ptr))
             {

                if((current_ts_info_ptr->service_ref.transport_stream_id == pfp->current_service.transport_stream_id)&&
                    (current_ts_info_ptr->service_ref.original_network_id == pfp->current_service.original_network_id))
              {
                    if(((current_ts_info_ptr->current_freq_index) == MFN_BEST_FREQ_INDEX)
                          ||(current_ts_info_ptr->select_best_freq == TRUE))
                   {
                      /* reset all */
                      /* Shud we reset on Channel change - before tuning?? */
                        memset(current_ts_info_ptr, 0, sizeof(CURRENT_TS_MFN_LIST));

                      XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "MFN_FrontEndLocked",
                                        "Notifying APP of new delivery parameter"));

#ifndef ENABLE_ISDBTb_SUPPORT
                      if(pfp->current_service.delivery.tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM)
                      {
                          new_locked_frequency_payload_ex.network_id = pfp->current_service.original_network_id;
                          new_locked_frequency_payload_ex.transport_stream_id = pfp->current_service.transport_stream_id;
                          memcpy(&new_locked_frequency_payload_ex.delivery, &pfp->current_service.delivery, sizeof(DELIVERY_DESC));

                          new_locked_frequency_payload_ex.delivery.tag = ConvertCoreDelTagToApiDelTag(new_locked_frequency_payload_ex.delivery.tag);
                          (void)OSQEasyPost(&new_locked_frequency_payload_ex,
                                            sizeof(PL_MFN_ALTERNATE_FREQUENCY_LOCKED_EX),
                                            APP_EV_QUEUE,
                                            OSGetTaskID(),
                                            APP_TASK,
                                            EV_MFN_ALTERNATE_FREQUENCY_LOCKED_EX);
                      }
                      else
                      {
                          new_locked_frequency_payload.network_id = pfp->current_service.original_network_id;
                          new_locked_frequency_payload.transport_stream_id = pfp->current_service.transport_stream_id;
                          /*
                            ToDo we need to get the frequency based on frontend type, now we assume
                            MFN is there only for terrestrial network
                          */
                          new_locked_frequency_payload.frequency_locked = pfp->current_service.delivery.network.terrestrial.frequency;

                          /*Notify app of new frequency for this network*/
                          (void)OSQEasyPost(&new_locked_frequency_payload,
                                                        sizeof(PL_MFN_ALTERNATE_FREQUENCY_LOCKED),
                                                        APP_EV_QUEUE,
                                                        OSGetTaskID(),
                                                        APP_TASK,
                                                        EV_MFN_ALTERNATE_FREQUENCY_LOCKED);
                      }
#else
                      if(pfp->current_service.delivery.tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
                      {
                          new_locked_frequency_payload_ex.network_id = pfp->current_service.original_network_id;
                          new_locked_frequency_payload_ex.transport_stream_id = pfp->current_service.transport_stream_id;
                          memcpy(&new_locked_frequency_payload_ex.delivery, &pfp->current_service.delivery, sizeof(DELIVERY_DESC));

                          new_locked_frequency_payload_ex.delivery.tag = ConvertCoreDelTagToApiDelTag(new_locked_frequency_payload_ex.delivery.tag);
                          (void)OSQEasyPost(&new_locked_frequency_payload_ex,
                                            sizeof(PL_MFN_ALTERNATE_FREQUENCY_LOCKED_EX),
                                            APP_EV_QUEUE,
                                            OSGetTaskID(),
                                            APP_TASK,
                                            EV_MFN_ALTERNATE_FREQUENCY_LOCKED_EX);
                      }

#endif /* !ENABLE_ISDBTb_SUPPORT */

                      EnterSignalLocked(pcc);

                    /*CQ 862382: Updating the modified best frequency in the FDCA for terrestrial spoofing parameters when the original best frequency is down */
                      GetTerrestrialDLDServRef(&dld_ref);
                      if(((dld_ref.original_network_id == new_locked_frequency_payload.network_id)&&
                        (dld_ref.transport_stream_id == new_locked_frequency_payload.transport_stream_id)) ||
                        ((dld_ref.original_network_id == new_locked_frequency_payload_ex.network_id)&&
                        (dld_ref.transport_stream_id == new_locked_frequency_payload_ex.transport_stream_id)))
                        {
                         dld_new_freq.mfn_best_freq = new_locked_frequency_payload.frequency_locked;
                         DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MFN_FrontEndLocked", "Best freq %x", dld_new_freq.mfn_best_freq));
                         OSQEasyPost((void *)&dld_new_freq, sizeof(DLD_PL_MFN_BEST_FREQ), DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_UPDATE_MFN_BEST_FREQ);
                        }

                   }
                    else if(current_ts_info_ptr->select_best_freq == FALSE)
                   {
                        current_ts_info_ptr->select_best_freq = TRUE;
                      /*
                       Freq index put to number of freq - 1 so that the call to MFN_TryNextBestFrequency
                       increments it again and it will finally wrap to 0 to scan the best frequency
                      */
                        current_ts_info_ptr->current_freq_index = current_ts_info_ptr->num_of_freq - 1;
                      MFN_TryNextBestFrequency(pcc);
                   }
              }
         }
     }
    }
#endif
    return status;
}

/***************************************************************************
 Name:          IsMFNAvailableForCurrentTS

 Parameters:    XCONNECTION xconn

 Changes:
 Returns:       TRUE - if Freq List Desc found. and MFN is supported else
                returns false
 ***************************************************************************/
static BOOLEAN IsMFNAvailableForCurrentTS(XCONNECTION xconn)
{
    BOOLEAN is_mfn_found = FALSE;

#ifdef MFN_SCAN
    CURRENT_TS_MFN_LIST *current_ts_info_ptr = NULL;
    CORE_CONNECTION *pcc = NULL;
    XC_FRONTEND_PRODUCER *pfp;
    if (XCGetCoreConnection(xconn, &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
           pfp = (XC_FRONTEND_PRODUCER *)pcc->pprod;

            if(OK == MFN_LocateSlotOfXconn(xconn ,&current_ts_info_ptr))
            {
                ;/* Do nothing */
            }
            else
            {
                if(OK == MFN_GetFreeSlotOfXconn(&current_ts_info_ptr))
                {
                    ;/* Do nothing */
                }
                else
                {
                    return is_mfn_found;
                }
            }

           /* Get Freq List for this ts_id */
           if( (current_ts_info_ptr->service_ref.transport_stream_id != pfp->current_service.transport_stream_id)
               && (current_ts_info_ptr->service_ref.original_network_id != pfp->current_service.original_network_id))
           {
                /* reset all */
                memset(current_ts_info_ptr, 0, sizeof(CURRENT_TS_MFN_LIST));

                /* Update service ref */
                current_ts_info_ptr->service_ref.transport_stream_id = pfp->current_service.transport_stream_id;
                current_ts_info_ptr->service_ref.original_network_id = pfp->current_service.original_network_id;
                current_ts_info_ptr->service_ref.service_id = XCGetServiceId(pcc);
                current_ts_info_ptr->xconn = xconn;

                /* Update default delivery */
                GetCurrentDelivery(pcc, &current_ts_info_ptr->current_ts_delivery);

                /* Update freq list */
                GetFreqListForCurrentDelivery(&current_ts_info_ptr->service_ref,
                                     &current_ts_info_ptr->current_ts_delivery,
                                     &current_ts_info_ptr->num_of_freq,
                                     current_ts_info_ptr->freq_list);

                 if(current_ts_info_ptr->num_of_freq != 0)
                 {
                      is_mfn_found = TRUE;
                 }
                 else
                 {
                      /*Clear everything in case MFN was not found for this TS*/
                      MFN_ClearCurrentTSInfo(xconn);
                 }

           }
           else
           {
                 if(current_ts_info_ptr->num_of_freq != 0)
                 {
                      is_mfn_found = TRUE;
                 }
           }
        }
    }
#endif /*MFN_SCAN*/
    return is_mfn_found;
}


/***************************************************************************
 Name:          IsMFNTuneInProgress

 Parameters:    none

 Changes:
 Returns:       TRUE - if MFN tuning is in progress.
                FALSE - otherwise.
 ***************************************************************************/
static BOOLEAN IsMFNTuneInProgress(XCONNECTION xconn)
{
    BOOLEAN in_progress = FALSE;

#ifdef MFN_SCAN
    CURRENT_TS_MFN_LIST *current_ts_info_ptr = NULL;

    /* Will be reset on - a) channel change b) best freq locked */
    if(OK == MFN_LocateSlotOfXconn(xconn ,&current_ts_info_ptr))
{
        if(current_ts_info_ptr->num_of_freq != 0)
         {
            in_progress = TRUE;
         }
        }
        else
        {
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsMFNTuneInProgress", "Not able to locate Xconnection %d", xconn));
        }
#endif /*MFN_SCAN*/

    return in_progress;
    }


/***************************************************************************
 Name:          ActionDigitalTuneFrontEndNotLocked
 Function:      Acts upon receipt of HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT.
                Stores satellite lock status and if applicable the reason for
                failing to lock - this is passed in *payload.
 Parameters:    *payload[IN] - Pointer to the payload containing the data
                               sent alongwith the front end not locked event
 Changes:       Hardware state, timeout counts etc.
 Returns:       OK - Success.
                NOT_OK - Failure
 ***************************************************************************/
STATUS ActionDigitalTuneFrontEndNotLocked(void *payload)
{
    /* EITHER */
    /* 2 seconds have elapsed since issue of HDIRequestDigitalLockXt without achieving a stable lock, */
    /* OR */
    /* front end has gone from a stable lock to a not locked state */
    /* A stable lock is defined as signal lock having been achieved for a minimum of 100ms */

    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    XCONNECTION xconnection = ((HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT *)payload)->xconnection;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

     XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDigitalTuneFrontEndNotLocked","CCA  conn %d",
                                ((HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT *)payload)->xconnection));

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
            /* CQ902200 */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_NOT_LOCKED;
            XCFreeLock();
        }
    }

    /* if performing step scan then inform step scan object */
    if ( StepScan_IsSearchStarted() == TRUE )
    {
        StepScan_FrontEndNotLocked(payload);
        status = OK;
    }
    else if(EitscScan_IsRunning() == TRUE)
    {
        status = EitscScan_FrontEndNotLocked( );
    }
    else if(IsMFNAvailableForCurrentTS(xconnection) == TRUE)
    {
        if(XCGetCoreConnection(xconnection, &pcc) == OK)
        {
            MFN_TryNextBestFrequency(pcc);
            status = OK;
        }
    }
    else
    {
        if(XCGetCoreConnection(xconnection, &pcc) == OK)
        {
            if (pcc->pprod != NULL)
            {
                EnterSignalNotLocked(pcc);
                status = OK;
            }
        }

        /* Stop xconnection and send notifications to PSC */
        if(status == OK)
        {
            /* xconn is running */
            if (pcc->state > XC_ESTABLISHED)
            {
                XCStopXconnection(pcc, XC_CONFIGURED);

                if(pcc->notify_client)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDigitalTuneFrontEndNotLocked", "Notify (stop) error tune failed (front end lost lock) %d", xconnection));
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                       if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                       {
                           (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pcc->xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                       }
                    }
#else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                    }
#endif
                }
            }
            /* xconn waiting for PMT */
            else if (pcc->state == XC_CONFIGURED)
            {
                /* Only want to send this notification once - the PSC is very fussy. Normally, when
                the signal is restored, the handler for the incoming PMT will set the state to
                XC_ESTABLISHED, preventing this else condition from running again. However, in the
                case of a rapid sequence of locked/not_locked events this function could be hit
                multiple times with XC_CONFIGURED state and so the second bit of notify_psc is used
                to indicate if a tune error notification has already been sent */

                if ((pcc->notify_client & NOTIFY_PSC_TRUE_MASK) && !(pcc->notify_client & TUNE_ERROR_SENT_MASK))
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDigitalTuneFrontEndNotLocked", "Notify (conn) error tune failed %d", xconnection));
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                        {
                            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                        }
                    }
#else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                    }
#endif
                    pcc->notify_client |= TUNE_ERROR_SENT_MASK;  /* Set second bit */
                }
            }
            /* xconn already had PMT but not yet running */
            else if (pcc->state == XC_ESTABLISHED)
            {
                pcc->state = XC_CONFIGURED;
            }
        }
    }
    return(status);
}


/***************************************************************************
 Name:          ActionSatFrontEndLocked
 Function:      Acts upon receipt of SVM_EV_SAT_FRONT_END_LOCKED event.
                Payload contains Tag identifying rate parameter set for which
                lock was achieved.
 Parameters:    None.
 Changes:       Hardware state, timeout counts etc.
 Returns:       None.
 ***************************************************************************/

STATUS ActionSatFrontEndLocked(void *payload)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    DELIVERY_DESC    delivery_desc;
    TUNE_REQUEST_STATE      tune_request_state;

XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "ActionSatFrontEndLocked",
                      "ActionSatFrontEndLocked FOR xconn %d",
                      ((HDI_PL_SAT_FRONT_END_LOCKED_XT *)payload)->xconnection));

    /* CQ 672237 - Handling tune request faliure of satellite */
    if (XCGetCoreConnection(((HDI_PL_SAT_FRONT_END_LOCKED_XT *)payload)->xconnection,
                            &pcc) == OK)
    {
        if ((pcc->pprod != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            && (TRUE == XCIsXconnProdOnReqFE(pcc->xconnection, PDT_SATFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
            )
        {
#ifdef ENABLE_FTM_SUPPORT
            if(GetDiSEqCSwitchMode() == SWITCH_MODE_FTM)
            {
                (void)FTMWaitForTransponderCommandComplete();

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSatFrontEndLocked",
                    "Signal locked on tuner %d canceling FTM connection check", pcc->pprod->prod_device));

                FTMStopFTMSwitchConnectionCheck();
            }

            if( (GetDiSEqCSwitchMode() != SWITCH_MODE_FTM) ||
                ((GetDiSEqCSwitchMode() == SWITCH_MODE_FTM) && (FTMIsTunerRegistered(pcc->pprod->prod_device.dev_no) == TRUE)) )
            {
#endif
            tune_request_state  = ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.tune_request_state;

            if (tune_request_state == TUNE_REQUEST_SUCCEED)
            {
                /* CQ902200 */
                XCGetLock();
                ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_LOCKED;
                XCFreeLock();

                /* if performing step scan then inform step scan object */
                if ( StepScan_IsSearchStarted() == TRUE )
                {
                    /* drivers don't return locked params, so set descriptor to invalid */
                    delivery_desc.tag = (UBYTE)DT_FORBIDDEN;
                    StepScan_FrontEndLocked(&delivery_desc, payload);
                    status = OK;
                }
                else if(IsDownloadTuningTableScanRunning() == TRUE)
                {
                   (void)OSQEasyPost (NULL, 0, DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_FRONT_END_LOCKED);
                }
                else if( EitscScan_IsRunning() == TRUE )
                {
                    status = EitscScan_FrontEndLocked();
                }
                else
                {
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSatFrontEndLocked","CCA  conn %d",
                                            ((HDI_PL_SAT_FRONT_END_LOCKED_XT *)payload)->xconnection));

                    PERF_DBG(("\n>%lu:PERF_DBG> ActionSatFrontEndLocked CCA  conn %lu \n",
                        OSTimeGet(),(ULONG)(((HDI_PL_SAT_FRONT_END_LOCKED_XT *)payload)->xconnection)));

                    EnterSignalLocked(pcc);
                    status = OK;

                }
            }
            else
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSatFrontEndLocked","CCA LOCKED EVENT not Processed conn %d for tuner :%d",
                                        ((HDI_PL_SAT_FRONT_END_LOCKED_XT *)payload)->xconnection, pcc->pprod->prod_device.dev_no));

            }
#ifdef ENABLE_FTM_SUPPORT
            }
            else
            {
                if(GetDiSEqCSwitchMode() == SWITCH_MODE_FTM)
                {

                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSatFrontEndLocked",
                        "FrontEnd not being locked due to FTM not being correctly configured!"));

                    FTMTransitionFTMStateRestart();
                }
            }
#endif
        }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSatFrontEndLocked", "Frontend is null or changed for conn %d hence not processing locked event",pcc->xconnection));
        }
    }

    return(status);
}


#if ((defined (ENABLE_NWFILE_PLAYBACK))&&(defined (CDI)))
/***************************************************************************
* Name:          NwfPlbkFrontendLocked
* Function:      Acts upon receipt of SHIM_IP_EVENT_LOCKED event.
*                notifies dbman about the changed TS status
* Parameters:    void* payload - This contains lock status, failure reason
*                if lock failed and xconnection info.
* Changes:       Hardware state
* Returns:       ERROR for failure or OK incase of success.
 ***************************************************************************/
STATUS NwfPlbkFrontendLocked(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc = {0};
    STATUS ret_status = ERROR;
    DELIVERY_DESC    delivery_desc;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "ActionNwFrontEndLocked",
                      "ActionNwFrontEndLocked FOR xconn %d",
                      xconnection));

    if (XCGetCoreConnection(xconnection,&pcc) == OK)
    {
        if ((pcc->pprod != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            && (TRUE == XCIsXconnProdOnReqFE(pcc->xconnection, PDT_MEMORYFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
            )
        {
            if( (((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state != HS_SIGNAL_LOCKED) ||
                (pcc->service_state.status == SS_AWAITING_SIGNAL_LOCK) ||
                (pcc->service_state.status == SS_NO_SIGNAL_LOCK) )
            {
                /* CQ902200 */
                XCGetLock();
                ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_LOCKED;
                XCFreeLock();
                if ( StepScan_IsSearchStarted() == TRUE )
                {
                    /* drivers don't return locked params, so set descriptor to invalid */
                    delivery_desc.tag = (UBYTE)DT_FORBIDDEN;
                    StepScan_FrontEndLocked(&delivery_desc, NULL);
                }
                else
                {
                    EnterSignalLocked(pcc);
                }
                ret_status = OK;
            }
            else
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "ActionNwFrontEndLocked",
                                  "pcc->service_state.status = %d,hardware_state = %d",
                                  pcc->service_state.status,
                                  ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state));

            }
        }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNwFrontEndLocked", "Frontend is null or changed for conn %d hence not processing locked event",pcc->xconnection));
        }
    }

    return ret_status;
}

/***************************************************************************
* Name:          HandleStreamFromVerticalDeviceNwPlbFrontEndNotLocked
* Function:      Acts upon receipt of unlocked event from MGW via HNSM
* Parameters:    pcc: ciore connecion struct
* Changes:       None
* Returns:       Nonr.
 ***************************************************************************/
static void HandleStreamFromVerticalDeviceNwPlbFrontEndNotLocked(CORE_CONNECTION *pcc, ULONG nw_plb_status)
{
#ifdef  ENABLE_MEDIA_GATEWAY_CLIENT
    XCONN_CONNECT_RESULT xconn_connect_reason;
    /* xconn is running */
    /*Donot stop the xconneciton if streaming from vertical device*/
    if (pcc->state > XC_ESTABLISHED)
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "HandleStreamFromVerticalDeviceNwPlbFrontEndNotLocked",
                      "NotLcoekd received when xconnection 0x[%x] is running; Will not stiop it",
                      pcc->xconnection));
        /*On signal loss disable services to avoid AV freeze*/
        DisableService(pcc);
    }
    /* xconn waiting for PMT */
    else if(pcc->state == XC_CONFIGURED)
    {
        /* Only want to send this notification once - the PSC is very fussy. Normally, when
        the signal is restored, the handler for the incoming PMT will set the state to
        XC_ESTABLISHED, preventing this else condition from running again. However, in the
        case of a rapid sequence of locked/not_locked events this function could be hit
        multiple times with XC_CONFIGURED state and so the second bit of notify_psc is used
        to indicate if a tune error notification has already been sent */

        ConvertNwPlbHNSMErrCodetoConnectErrCode((HNSM_MGW_STATUS)nw_plb_status, &xconn_connect_reason);

        if((pcc->notify_client & NOTIFY_PSC_TRUE_MASK) && !(pcc->notify_client & TUNE_ERROR_SENT_MASK))
        {
            NotifyXconnConnStatus(pcc, xconn_connect_reason);
            pcc->notify_client |= TUNE_ERROR_SENT_MASK;  /* Set second bit */
        }
    }
    /* xconn already had PMT but not yet running */
    else if (pcc->state == XC_ESTABLISHED)
    {
        pcc->state = XC_CONFIGURED;
    }
#endif
}


/***************************************************************************
* Name:          HandleGeneralNwPlbFrontEndNotLocked
* Function:      Acts upon receipt of SHIM_IP_EVENT_LOCKED event.
*                notifies dbman about the changed TS status
* Parameters:    void* payload - This contains lock status, failure reason
*                if lock failed and xconnection info.
* Changes: None
* Returns: None.
 ***************************************************************************/
static void HandleGeneralNwPlbFrontEndNotLocked(CORE_CONNECTION *pcc, ULONG nw_plb_status)
{
    XCONN_CONNECT_RESULT xconn_connect_reason;
    XCONN_STOP_RESULT xconn_stop_reason;
        /* xconn is running */
        if (pcc->state > XC_ESTABLISHED)
        {
            (void)XCStopXconnection(pcc, XC_CONFIGURED);
            NwFileProducerStopRun(pcc->pprod); /* ULive01718646 */
        ConvertSHIMErrCodetoStopErrCode((SHIM_MS_STATUS)nw_plb_status,
            &xconn_stop_reason);

            NotifyXconnStopStatus(pcc, xconn_stop_reason);
        }
        /* xconn waiting for PMT */
        else if(pcc->state == XC_CONFIGURED)
        {
            /* Only want to send this notification once - the PSC is very fussy. Normally, when
            the signal is restored, the handler for the incoming PMT will set the state to
            XC_ESTABLISHED, preventing this else condition from running again. However, in the
            case of a rapid sequence of locked/not_locked events this function could be hit
            multiple times with XC_CONFIGURED state and so the second bit of notify_psc is used
            to indicate if a tune error notification has already been sent */

        ConvertNwPlbShimErrCodetoConnectErrCode(
                    (SHIM_MS_STATUS)nw_plb_status,
                    &xconn_connect_reason);

            if((pcc->notify_client & NOTIFY_PSC_TRUE_MASK) && !(pcc->notify_client & TUNE_ERROR_SENT_MASK))
            {
                NotifyXconnConnStatus(pcc, xconn_connect_reason);
                pcc->notify_client |= TUNE_ERROR_SENT_MASK;  /* Set second bit */
            }
        }
        /* xconn already had PMT but not yet running */
        else if (pcc->state == XC_ESTABLISHED)
        {
            pcc->state = XC_CONFIGURED;
        }
    }

/***************************************************************************
* Name:          HandleNwPlbFrontEndNotLockedOnXconnState
* Function: Hnadles NOt locked event based on xconnection state
* Parameters:pcc: Core connections trcutre
*                   nw_plb_status: plb status as notified
* Changes:
* Returns:
 ***************************************************************************/
static void HandleNwPlbFrontEndNotLockedOnXconnState(CORE_CONNECTION *pcc, ULONG nw_plb_status)
{

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "HandleNwPlbFrontEndNotLockedOnXconnState",
                      "Xconn state = 0x[%x]",
                      pcc->state));

    /*For stream from vertical device playback, xconn states to be handled differently*/
    if(((XC_NWFILE_PRODUCER *)(pcc->pprod))->plbk_type == STREAM_FROM_VERTICAL_DEVICE_PLAYBACK)
    {
        HandleStreamFromVerticalDeviceNwPlbFrontEndNotLocked(pcc, nw_plb_status);
    }
    else
    {
        HandleGeneralNwPlbFrontEndNotLocked(pcc, nw_plb_status);
    }
}


/***************************************************************************
* Name:         NwfPlbkFrontEndNotLocked
* Function:     Acts upon receipt of SHIM_IP_EVENT_UNLOCKED/HNSM unlocked event
*               event.notifies dbman about the changed TS status
* Parameters:   void* payload - This contains lock status, failure reason
*               if lock failed and xconnection info.
* Changes:      Hardware state
* Returns:      NOT_OK for failure or OK incase of success.
****************************************************************************/
STATUS NwfPlbkFrontEndNotLocked(void *payload)
{
    XCONNECTION xconnection =  ((NW_PLB_FRONTEND_STATUS*)payload)->xconnection;
    CORE_CONNECTION *pcc = NULL;
    STATUS ret_status = NOT_OK;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "NwfPlbkFrontEndNotLocked",
                      "ActionNwFrontEndNotLocked FOR conn %d",xconnection));

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if ((pcc->pprod != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            && (TRUE == XCIsXconnProdOnReqFE(pcc->xconnection, PDT_MEMORYFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
            )
        {
            /* CQ902200 */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_NOT_LOCKED;
            ((XC_NWFILE_PRODUCER *)(pcc->pprod))->notify_pmt_complete = FALSE;
            ((XC_NWFILE_PRODUCER *)(pcc->pprod))->nw_pb_ca_status_request = TRUE;
            XCFreeLock();
            if ( StepScan_IsSearchStarted() == TRUE )
            {
                StepScan_FrontEndNotLocked(payload);
            }
            else
            {
                EnterSignalNotLocked(pcc);
            }
            ret_status = OK;
        }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNwFrontEndNotLocked", "Frontend is null or changed for conn %d hence not processing locked event",pcc->xconnection));
        }
    }
    /* Stop xconnection and send notifications to PSC */
    if (ret_status == OK)
    {
        UpdateNwrkCtrlServiceStatus(pcc, (((NW_PLB_FRONTEND_STATUS*)payload)->nw_plb_status));

        HandleNwPlbFrontEndNotLockedOnXconnState(pcc, ((NW_PLB_FRONTEND_STATUS*)payload)->nw_plb_status);

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        XCCheckCommonXconnOnSignalLoss(xconnection);
#endif
    }
    return ret_status;
}


/***************************************************************************
* Name:          HandleGeneralNwPlbUnderflow
* Function:      Acts upon receipt of SHIM_IP_EVENT_LOCKED event.
*                notifies dbman about the changed TS status
* Parameters: pcc: core conneciton struct
*                   nw_plb_status: plb status as notified
* Changes:       whether to notify client
* Returns:       None
 ***************************************************************************/
static void HandleGeneralNwPlbUnderflow(CORE_CONNECTION *pcc, ULONG nw_plb_status)
{
    XCONN_STOP_RESULT xconn_stop_reason;
    XCONN_CONNECT_RESULT xconn_connect_reason;

    /* xconn is running */
    if (pcc->state > XC_ESTABLISHED)
    {
        (void)XCStopXconnection(pcc, XC_CONFIGURED);
        ConvertSHIMErrCodetoStopErrCode((SHIM_MS_STATUS)nw_plb_status, &xconn_stop_reason);

        NotifyXconnStopStatus(pcc, xconn_stop_reason);
    }
    /* xconn waiting for PMT */
    else if(pcc->state == XC_CONFIGURED)
    {
        /* Only want to send this notification once - the PSC is very fussy. Normally, when
        the signal is restored, the handler for the incoming PMT will set the state to
        XC_ESTABLISHED, preventing this else condition from running again. However, in the
        case of a rapid sequence of locked/not_locked events this function could be hit
        multiple times with XC_CONFIGURED state and so the second bit of notify_psc is used
        to indicate if a tune error notification has already been sent */

        ConvertNwPlbShimErrCodetoConnectErrCode((SHIM_MS_STATUS)nw_plb_status,&xconn_connect_reason);

        if((pcc->notify_client & NOTIFY_PSC_TRUE_MASK) && !(pcc->notify_client & TUNE_ERROR_SENT_MASK))
        {
            NotifyXconnConnStatus(pcc, xconn_connect_reason);
            pcc->notify_client |= TUNE_ERROR_SENT_MASK;  /* Set second bit */
        }
    }
    /* xconn already had PMT but not yet running */
    else if (pcc->state == XC_ESTABLISHED)
    {
        pcc->state = XC_CONFIGURED;
    }
}

/***************************************************************************
* Name:          HandleNwPlbUnderflowOnXconnState
* Function:      Acts upon receipt of underflow event.
* Parameters: pcc: core conneciton struct
*                   nw_plb_status: plb status as notified
* Changes:       nONE
* Returns:       nONE
 ***************************************************************************/
static void HandleNwPlbUnderflowOnXconnState(CORE_CONNECTION *pcc, ULONG nw_plb_status)
{

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "HandleNwPlbUnderflowOnXconnState",
                      "Xconns tate = 0x[%x]",
                      pcc->state));

    HandleGeneralNwPlbUnderflow(pcc, nw_plb_status);
}


/* GET - IP  CQ1134276 */
/***************************************************************************
* Name:         NwPlbFrontEndUnderflow
* Function:     Acts upon receipt of SHIM_IP_ITEM_EVENT_UNDERFLOW
*               event.notifies dbman about the changed TS status
* Parameters:   void* payload - This contains lock status, failure reason
*               if lock failed and xconnection info.
* Changes:      Hardware state
* Returns:      NOT_OK for failure or OK incase of success.
****************************************************************************/
STATUS NwPlbFrontEndUnderflow(void *payload)
{
    XCONNECTION xconnection =  ((NW_PLB_FRONTEND_STATUS*)payload)->xconnection;
    CORE_CONNECTION *pcc = NULL;
    STATUS ret_status = OK;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "NwPlbFrontEndUnderflow",
                      "NwPlbFrontEndUnderflow FOR conn %d",xconnection));

    if ((XCGetCoreConnection(xconnection, &pcc) == OK))
    {
        if((pcc->pprod != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            && (TRUE == XCIsXconnProdOnReqFE(pcc->xconnection, PDT_MEMORYFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
        )
        {
            /* CQ902200 */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_NOT_LOCKED;
            ((XC_NWFILE_PRODUCER *)(pcc->pprod))->notify_pmt_complete = FALSE;
            XCFreeLock();
            if ( StepScan_IsSearchStarted() == TRUE )
            {
                StepScan_FrontEndNotLocked(payload);
            }
            else
            {
                EnterSignalNotLocked(pcc);
                /* Stop xconnection and send notifications to PSC */
                UpdateNwrkCtrlServiceStatus(pcc, ((NW_PLB_FRONTEND_STATUS*)payload)->nw_plb_status);
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                                                  INS_FILE_LINE,
                                                  "NwPlbFrontEndUnderflow",
                                                  "pcc->state %d",pcc->state));

                HandleNwPlbUnderflowOnXconnState(pcc, ((NW_PLB_FRONTEND_STATUS*)payload)->nw_plb_status);
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
                XCCheckCommonXconnOnSignalLoss(xconnection);
#endif
                }
        }
        else
        {
            ret_status = NOT_OK;
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NwPlbFrontEndUnderflow", "Frontend is null or changed for conn %d hence not processing locked event",pcc->xconnection));
        }
    }
    else
    {
        ret_status = NOT_OK;
    }

    return ret_status;
}

/*******************************************************************************
*  Function Name : NotifyXconnStopStatus
*  Description   :    Notifies the Xconnection stop status to client handlers
*
*  Parameters    :   [IN]CORE_CONNECTION * : pointer to core connection structure
*                           [IN]XCONN_CONNECT_RESULT : Xconnection result
*  Changes       :    None
*  Returns       :     None
* *****************************************************************************/

void NotifyXconnStopStatus(CORE_CONNECTION *pcc, XCONN_STOP_RESULT result_elem)
{

    if(pcc->notify_client != (UBYTE)FALSE)
    {
#ifdef ENABLE_MHC_SUPPORT
        UBYTE client_index;

        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
             if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
             {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)
                       (pcc->xconnection, result_elem);
             }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)
                   (pcc->xconnection, result_elem);
        }
#endif
    }
}


/*******************************************************************************
 *
 *  Function Name : UpdateNwrkCtrlServiceStatus
 *  Description   : Converts SHIM Error codes to service error code.
 *                  used for errorhandling called by NwfPlbkFrontEndNotLocked
 *                  function.
 *
 *  Parameters    : [IN]SHIM_MS_STATUS status

 *                  [OUT]CORE_CONNECTION *pcc(with mapped errorcodes.)
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void UpdateNwrkCtrlServiceStatus(CORE_CONNECTION *pcc,
                                           ULONG nw_plb_status)
{
    (void)XCGetLock();

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "UpdateNwrkCtrlServiceStatus",
                      "Netwerok playback status received as %d for playback type 0x[%x]",
                      nw_plb_status,
                      ((XC_NWFILE_PRODUCER *)(pcc->pprod))->plbk_type));

    /*For stream from vertical device playback, playback status is received from HNSM instead of SHIM*/
    if(((XC_NWFILE_PRODUCER *)(pcc->pprod))->plbk_type == STREAM_FROM_VERTICAL_DEVICE_PLAYBACK)
    {
        switch((HNSM_MGW_STATUS)nw_plb_status)
        {
            case HNSM_MGW_STATUS_SIGNAL_LOCKED:
            {
            }
            break;

            case HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED:
            {
                pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
                pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_MGW_SIGNAL_LOSS;
            }
            break;

            default:
            break;

        }
    }
    else
    {
        switch((SHIM_MS_STATUS)nw_plb_status)
  {
        case SHIM_MS_STATUS_ABR_PMT_IS_NOT_AVAILABLE:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_UNAVAILABLE;
            pcc->service_state.serv_status_additional_info.serv_status_info.serv_unavailable_info.reason = SERVICE_STATUS_INFO_PMT_NOT_AVAILABLE;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_HTTP_REQUEST_TIMED_OUT;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_IP_CONNECT_REQ_FAILED;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_CONNECTION_REFUSED;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_HTTP_BAD_SYNTAX;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_HTTP_PROTO_NOT_SUPPORTED;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_CONTENT_NOT_FOUND;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_INVALID_URL;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason =  SERVICE_TUNE_ERROR_HTTP_OBJECT_REDIRECTED;
        }

        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_INTERNAL:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_HTTP_INTERNAL_ERROR;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_HTTP_SERVER_ERROR;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_HTTP_ACCESS_FORBIDDEN;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_NAME_LOOKUP_FAILED;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_HTTP_CONTENT_GONE;
        }
        break;

        case SHIM_MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_UNSPECIFIED_IP_ERROR;
        }
        break;

        case SHIM_MS_STATUS_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE;
        }
        break;

        case SHIM_MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED;
        }
        break;

        case SHIM_MS_STATUS_ABR_META_DATA_IS_NOT_AVAILABLE:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE;
        }
        break;

        case SHIM_MS_STATUS_ERROR:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_UNKNOWN;
        }
        break;

        default:
        {
            pcc->service_state.serv_status_additional_info.tag = SERVICE_TUNE_FAILED;
            pcc->service_state.serv_status_additional_info.serv_status_info.service_tune_failed_info.tune_failed_reason = SERVICE_TUNE_ERROR_UNKNOWN;
        }
        break;

/*Related to */
    }
    }



    (void)XCFreeLock();

}


#endif /*((defined (ENABLE_NWFILE_PLAYBACK))&&(defined (CDI)))*/

/*******************************************************************************
*  Function Name : NotifyXconnConnStatus
*  Description   :    Notifies the Xconnection connection status to client handlers
*
*  Parameters    :   [IN]CORE_CONNECTION * : pointer to core connection structure
*                           [IN]XCONN_CONNECT_RESULT : Xconnection result
*  Changes       :    None
*  Returns       :     None
* *****************************************************************************/

void NotifyXconnConnStatus(CORE_CONNECTION *pcc, XCONN_CONNECT_RESULT result_elem)
{
    if(pcc->notify_client != (UBYTE)FALSE)
    {
#ifdef ENABLE_MHC_SUPPORT
        UBYTE client_index;

        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, result_elem);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,result_elem);
        }
#endif
    }

}

/***************************************************************************
 Name:          ActionIPFrontEndStatus
 Function:      IP Lock is considered to be achieved after HDIStartPlayXt().
 Parameters:    None.
 Changes:       Hardware state, timeout counts etc.
 Returns:       None.
 ***************************************************************************/

static STATUS ActionIPFrontEndStatus(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;
    DBM_PL_NEW_TS_STATUS new_ts_status = {0};

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
            /* update the hardware state */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_LOCKED;
            XCFreeLock();
            /* state has changed so update Service Status */
            UpdateServiceStatus(pcc);

            /* send event to db manager */

            new_ts_status.ts_status = TRANSPORT_STREAM_ACTIVE;
            new_ts_status.xconnection = pcc->xconnection;

            XCSendEventFromProducer(
                pcc->xconnection,
                &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
                DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                DBM_EV_NEW_TS_STATUS, 1, 0);

            status = OK;
        }
    }

    return(status);
}


/***************************************************************************
 Name:          ActionCloseSNTPSockets
 Function:      This function closes all the SNTP related sockets.
 Parameters:    None.
 Changes:       None.
 Returns:       OK on success. NOT_OK on failure.
 ***************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
STATUS ActionCloseSNTPSockets(void *payload)
{
    STATUS status = OK;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,  INS_FILE_LINE,
                                           "-> ActionCloseSNTPSockets",
                                           "Entry"));
    payload = payload; /* lint */

#ifdef SNTPC_USED
    /* Trigger closing of SNTP sockets */
    status = RtcCloseSNTPSockets();
#endif

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,  INS_FILE_LINE,
                                           "<- ActionCloseSNTPSockets",
                                           "Exit status=%d", status));
    return(status);
}



/***************************************************************************
 Name:          ActionSatFrontEndNotLocked
 Function:      Acts upon receipt of SVM_EV_SAT_FRONT_END_NOT_LOCKED event.
                Stores satellite lock status and if applicable the reason for
                failing to lock - this is passed in *payload.
 Parameters:    None.
 Changes:
 Returns:       None.
 ***************************************************************************/

STATUS ActionSatFrontEndNotLocked(void *payload)
{
    /* EITHER */
    /* 2 seconds have elapsed since issue of HDIRequestSatLock without achieving a stable lock, */
    /* OR */
    /* front end has gone from a stable lock to a not locked state */
    /* A stable lock is defined as signal lock having been achieved for a minimum of 100ms */

    /* retain reason for failing to lock, this should at some stage be posted to the application */
    /* tuner_params.sat_lock_failure_reason = ((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)
                                              ->sat_lock_failure_reason; */

    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    XCONNECTION xconnection = ((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)->xconnection;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif
    TUNE_REQUEST_STATE      tune_request_state;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSatFrontEndNotLocked","CCA  conn %d", xconnection));
    /* CQ 672237 - Handling tune request faliure of satellite */
    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if ((pcc->pprod != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            && (TRUE == XCIsXconnProdOnReqFE(pcc->xconnection, PDT_SATFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
            )
        {
#ifdef ENABLE_FTM_SUPPORT
            /* tell FTM to go to idle as we have lost lock*/
            if(GetDiSEqCSwitchMode() == SWITCH_MODE_FTM)
            {
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSatFrontEndNotLocked",
                    "FTM detected - need to check the FTM state machine as we have lost lock"));
                 FTMCheckFTMSwitchConnection(pcc->pprod->prod_device.dev_no);
            }
#endif
            tune_request_state  = ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.tune_request_state;

            /* This condition is to ignore the driver events while we simulating the Tune Request failure */
            if ((tune_request_state != TUNE_REQUEST_FAILED) ||
                (((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)->sat_lock_failure_reason == SAT_LNB_FAULT))
            {
#ifdef BOOTUP_PROFILING_ENABLED
    BOOTUP_DBG((INS_FILE_LINE, "ActionSatFrontEndNotLocked","SatFrontEndLock Failed for XCONN:%ld\n",xconnection));
#endif
#ifdef SNTPC_USED
                CheckAndStartTimeClient();
#endif
                /* CQ902200 */
                XCGetLock();
                ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_NOT_LOCKED;
                XCFreeLock();

                /* if performing step scan then inform step scan object */
                if ( StepScan_IsSearchStarted() == TRUE )
                {
                    StepScan_FrontEndNotLocked(payload);
                    status = OK;
                }
                else if(IsDownloadTuningTableScanRunning() == TRUE)
                {
                   (void)OSQEasyPost(NULL, 0, DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_FRONT_END_NOT_LOCKED);
                   status = OK;
                }
                else if(EitscScan_IsRunning() == TRUE)
                {
                    status = EitscScan_FrontEndNotLocked( );
                }
                else
                {

                    EnterSignalNotLocked(pcc);
                    status = OK;

                    /* Stop xconnection and send notifications to PSC */
                    /* xconn is running */
                    /*ULive02245751: we should not stop the Live to vertical Xconnection on signal loss */
                    if (pcc->state > XC_ESTABLISHED &&
                       ((pcc->conn_type != XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)&&
                        (pcc->conn_type != XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE)))
                    {
#ifdef ENABLE_DAI_SDK_SESSION
                        (void)XCONN_GetDAISessionCallback(&callback);
                        if((callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING) && (pcc->notify_client))
                        {
                            data.xconn = xconnection;
                            data.failure_type = E_XCONN_DAI_SESSION_FAILURE_TYPE_SIGNAL_LOSS;
                            callback(E_XCONN_DAI_SESSION_EVENT_ON_FAILURE, data);
                        }
#endif

                        /* BEGIN_IRIS_LIVE */
                        /* PURPOSE: To notify SIGNAL_LOSS XCONN event */
#ifdef IRIS_LIVE
                        XCON_IRIS_HandleSignalLoss(pcc);
#endif
                        /* END_IRIS_LIVE */

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
#ifdef ENABLE_PMT_CACHING_SUPPORT
                        if(pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
                        {
                            DBM_EV_SIGNAL_STATUS signal_state = {0};
                            signal_state.signal_status = SIGNAL_STATUS_SIGNAL_NOT_LOCKED;

                            XCSendEventFromProducer(
                                            pcc->xconnection,
                                            &signal_state, sizeof(DBM_EV_SIGNAL_STATUS),
                                            DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                                            DBM_EV_SIGNAL_LOCK_STATUS, 1, 0);
                        }
#endif
/* END_IRIS_LIVE_PMT_CACHE */

                        XCStopXconnection(pcc, XC_CONFIGURED);

                        if (pcc->notify_client)
                        {
                         XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSatFrontEndNotLocked", "Notify (stop) error tune failed (front end lost lock) %d", xconnection));
#ifdef ENABLE_MHC_SUPPORT
                            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                            {
                                if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                                {
                                    (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pcc->xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                                }
                            }
#else
                            if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                            {
                                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                            }
#endif
                        }
                    }
                    /* xconn waiting for PMT */
                    else if (pcc->state == XC_CONFIGURED)
                    {
                        /* Only want to send this notification once - the PSC is very fussy. Normally, when
                        the signal is restored, the handler for the incoming PMT will set the state to
                        XC_ESTABLISHED, preventing this else condition from running again. However, in the
                        case of a rapid sequence of locked/not_locked events this function could be hit
                        multiple times with XC_CONFIGURED state and so the second bit of notify_psc is used
                        to indicate if a tune error notification has already been sent */

                        if ((pcc->notify_client & NOTIFY_PSC_TRUE_MASK) && !(pcc->notify_client & TUNE_ERROR_SENT_MASK))
                        {
                         XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSatFrontEndNotLocked", "Notify (conn) error tune failed %d", xconnection));
#ifdef ENABLE_MHC_SUPPORT
                            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                            {
                                if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                                {
                                    (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                                }
                            }
#else
                            if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                            {
                                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                            }
#endif
                            pcc->notify_client |= TUNE_ERROR_SENT_MASK;  /* Set second bit */
                        }
                    }
                    /* xconn already had PMT but not yet running */
                    else if (pcc->state == XC_ESTABLISHED)
                    {
                        pcc->state = XC_CONFIGURED;
                    }

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
                    XCCheckCommonXconnOnSignalLoss(xconnection);
#endif
#ifdef ENABLE_HOME_TS_UPDATE
                    XCCheckHomeTsOnSignalLoss(xconnection);
#endif
                }
            }
            else
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "ActionSatFrontEndNotLocked",
                        "NOT_LOCKED event not processed conn %d for tuner :%d",
                        xconnection, pcc->pprod->prod_device.dev_no));
            }
        }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSatFrontEndNotLocked", "Frontend is null or changed for conn %d hence not processing locked event",pcc->xconnection));
        }
    }
    return(status);
}

#ifdef ENABLE_KAROKE_ZERO_TOLERANCE_FIX
/***************************************************************************
 Name           : ActionSatFrontEndNoSignal
 DEscription    : Acts upon receipt of HDI_EV_SAT_FRONT_END_NO_SIGNAL event.
                    Notifies Signal loss to XTV
 Parameters     : HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT * payload.
 Changes        :
 Returns        : OK or NOT_OK.
 ***************************************************************************/
STATUS ActionSatFrontEndNoSignal(void *payload)
{
    XCONN_EXT_INFO xconn_ext_info;
    STATUS ret_status = NOT_OK;

    xconn_ext_info.INFO.evt_result = XCONN_EVENT_SIGNAL_LOSS;

    if( XSTATUS_OK == X48_SetXconnExtendedInfo (
                        ((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)->xconnection,
                        XCONN_EVENT_EXT_INFO, &xconn_ext_info))
    {
        ret_status = OK;
    }

    return ret_status;
}
#endif /* ENABLE_KAROKE_ZERO_TOLERANCE_FIX */

/***************************************************************************
 Name:          ActionDTTVFrontEndLocked
 Function:      Acts upon receipt of SVM_EV_DTTV_FRONT_END_LOCKED event.
                Payload contains Tag identifying rate parameter set for which
                lock was achieved.
 Parameters:    None.
 Changes:       Hardware state, timeout counts etc.
 Returns:       None.
 ***************************************************************************/
STATUS ActionDTTVFrontEndLocked(void *payload)
{
    /* Payload contains locked_rate TAG to rate parameter set with which signal lock achieved */
    /* tuner_params.locked_rate = ((HDI_PL_DTTV_FRONT_END_LOCKED_XT *)payload)->locked_rate; */
    /* locked_rate has since been removed from tuner_params */

    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    DELIVERY_DESC   delivery_desc;

    if (XCGetCoreConnection(((HDI_PL_DTTV_FRONT_END_LOCKED_XT *)payload)->xconnection, &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
            /* CQ902200 */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_LOCKED;
            XCFreeLock();
        }
    }

    /* if performing step scan then inform step scan object */
    if ( StepScan_IsSearchStarted() == TRUE )
    {
        /* drivers don't return locked params, so set descriptor to invalid */
        delivery_desc.tag = (UBYTE)DT_FORBIDDEN;
        StepScan_FrontEndLocked(&delivery_desc, payload);
        status = OK;
    }
    else if(IsDownloadTuningTableScanRunning() == TRUE)
    {
       (void)OSQEasyPost (NULL, 0, DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_FRONT_END_LOCKED);
       status = OK;
    }
    else if( EitscScan_IsRunning() == TRUE )
    {
        status = EitscScan_FrontEndLocked();
    }
    else
    {
        if (XCGetCoreConnection(((HDI_PL_DTTV_FRONT_END_LOCKED_XT *)payload)->xconnection,
                &pcc) == OK)
        {
            EnterSignalLocked(pcc);
            status = OK;
        }
    }

    return(status);
}

 /***************************************************************************
 Name:          ActionDTTVFrontEndNotLocked
 Function:      Acts upon receipt of SVM_EV_DTTV_FRONT_END_NOT_LOCKED event.
                Stores terrestrial lock status and if applicable the reason for
                failing to lock - this is passed in *payload.
 Parameters:    None.
 Changes:
 Returns:       None.
 ***************************************************************************/

STATUS ActionDTTVFrontEndNotLocked(void *payload)
{
    /* EITHER */
    /* 2 seconds have elapsed since issue of HDIRequestDTTVLock without achieving a stable lock, */
    /* OR */
    /* front end has gone from a stable lock to a not locked state */
    /* A stable lock is defined as signal lock having been achieved for a minimum of 100ms */

    /* retain reason for failing to lock, this should at some stage be posted to the application */
    /* tuner_params.sat_lock_failure_reason = ((HDI_PL_DTTV_FRONT_END_NOT_LOCKED_XT *)payload)
                                              ->sat_lock_failure_reason; */

    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    XCONNECTION xconnection = ((HDI_PL_DTTV_FRONT_END_NOT_LOCKED_XT *)payload)->xconnection;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
            /* CQ902200 */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_NOT_LOCKED;
            XCFreeLock();
        }
    }

    /* if performing step scan then inform step scan object */
    if ( StepScan_IsSearchStarted() == TRUE )
    {
        StepScan_FrontEndNotLocked(payload);
        status = OK;
    }
    else if(IsDownloadTuningTableScanRunning() == TRUE)
    {
       (void)OSQEasyPost(NULL, 0, DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_FRONT_END_NOT_LOCKED);
       status = OK;
    }
    else if(EitscScan_IsRunning() == TRUE)
    {
        status = EitscScan_FrontEndNotLocked( );
    }
    else
    {

        if (XCGetCoreConnection(xconnection, &pcc) == OK)
        {
            EnterSignalNotLocked(pcc);
            status = OK;
        }


        /* Stop xconnection and send notifications to PSC */
        if (status == OK)
        {
            if (pcc->state > XC_ESTABLISHED)
            {
                XCStopXconnection(pcc, XC_CONFIGURED);

            if (pcc->notify_client)
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pcc->xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                    }
                }
#else
                if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                }
#endif
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDTTVFrontEndNotLocked", "Notify (stop) error DTT tune failed %d", xconnection));
                }
            }
        /* else Xconnection is not running so we do not notify this error */
        }
    }

    return(status);
}


 /***************************************************************************
 Name:          ActionCableFrontEndLocked
 Function:
 Parameters:    payload.
 Changes:
 Returns:       OK.
 ***************************************************************************/

STATUS ActionCableFrontEndLocked(void *payload)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    DELIVERY_DESC   delivery_desc;
    HDI_PL_CABLE_FRONT_END_LOCKED_XT *locked_params;

    locked_params = payload;

    if (XCGetCoreConnection(((HDI_PL_CABLE_FRONT_END_LOCKED_XT *)payload)->xconnection,
            &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
            /* CQ902200 */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_LOCKED;
            XCFreeLock();
        }
    }

    /* if performing step scan then inform step scan object */
    if ( StepScan_IsSearchStarted() == TRUE )
    {
        delivery_desc.tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
        delivery_desc.network.cable.frequency = DecimalToBCD(locked_params->cable_params.frequency * 10L);
        delivery_desc.network.cable.symbol_rate = DecimalToBCD(locked_params->cable_params.symbol_rate * 10L);

        (void)ConvertHdiQamTypeToApiQam((QAM_TYPE)locked_params->cable_params.cable_qam_mode, &delivery_desc.network.cable.modulation);
        (void)ConvertHdiFecRatesToApiFecInner(locked_params->cable_params.code_rate, &delivery_desc.network.cable.FEC_inner);
        (void)ConvertHdiFecOuterToApiFecOuter(locked_params->cable_params.outer_coding, &delivery_desc.network.cable.FEC_outer);

        StepScan_FrontEndLocked(&delivery_desc, payload);
        status = OK;
    }
    else if(IsDownloadTuningTableScanRunning() == TRUE)
    {
       (void)OSQEasyPost (NULL, 0, DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_FRONT_END_LOCKED);
       status = OK;
    }
    else if( EitscScan_IsRunning() == TRUE )
    {
        status = EitscScan_FrontEndLocked();
    }
    else
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCableFrontEndLocked","CCA ActionCableFrontEndLocked conn %d",
                                ((HDI_PL_CABLE_FRONT_END_LOCKED_XT *)payload)->xconnection));

        PERF_DBG(("\n>%lu:PERF_DBG> AActionCableFrontEndLocked CCA ActionCableFrontEndLocked conn %lu \n",
            OSTimeGet(),(ULONG)(((HDI_PL_CABLE_FRONT_END_LOCKED_XT *)payload)->xconnection)));

        if (XCGetCoreConnection(((HDI_PL_CABLE_FRONT_END_LOCKED_XT *)payload)->xconnection,
                &pcc) == OK)
        {
            EnterSignalLocked(pcc);
            status = OK;
        }
    }

    return(status);
}

 /***************************************************************************
 Name:          ActionCableFrontEndNotLocked
 Function:
 Parameters:    payload.
 Changes:
 Returns:       OK.
 ***************************************************************************/

STATUS ActionCableFrontEndNotLocked(void *payload)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    XCONNECTION xconnection = ((HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT *)payload)->xconnection;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef SERVICE_GRP_DISCOVERY
    BOOLEAN vod_serv_reference = FALSE;
    SERVICE_REF service_ref;
#endif /* SERVICE_GRP_DISCOVERY */

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCableFrontEndNotLocked","CCA ActionCableFrontEndNotLocked conn %d", xconnection));

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
#ifdef SNTPC_USED    /* CQ992955 */
            CheckAndStartTimeClient();
#endif /* SNTPC_USED */
            /* CQ902200 */
            XCGetLock();
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_SIGNAL_NOT_LOCKED;
            XCFreeLock();
        }
    }

    /* if performing step scan then inform step scan object */
    if ( StepScan_IsSearchStarted() == TRUE )
    {
        StepScan_FrontEndNotLocked(payload);
        status = OK;
    }
    else if(IsDownloadTuningTableScanRunning() == TRUE)
    {
       (void)OSQEasyPost(NULL, 0, DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_FRONT_END_NOT_LOCKED);
       status = OK;
    }
    else if(EitscScan_IsRunning() == TRUE)
    {
        status = EitscScan_FrontEndNotLocked( );
    }
    else
    {
        if (XCGetCoreConnection(xconnection, &pcc) == OK)
        {
             /* If a Cable VOD project use RJ45(eth0) as return path with RF disconnected
                or EQAM down and SGD is intiated by Application then Core should notify
                Application about Service group discovery failure as tuning fails */
#ifdef SERVICE_GRP_DISCOVERY
            if(XCONNTYPE_LIVE_VIEWING == pcc->conn_type)
            {
                GetCurrentServiceRef(pcc, &service_ref);

                if((OK == CheckIfSerRefereciIsVODRef(&service_ref,&vod_serv_reference))&&
                   (TRUE == vod_serv_reference))
                {
                    ServiceGroupDiscvryTuneFailed();
                }
            }
#endif /* SERVICE_GRP_DISCOVERY */

            EnterSignalNotLocked(pcc);
            status = OK;
        }

        /* Stop xconnection and send notifications to PSC */
        if (status == OK)
        {
            if (pcc->state > XC_ESTABLISHED)
            {
                XCStopXconnection(pcc, XC_CONFIGURED);

                if (pcc->notify_client)
                {
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                        {
                            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                        }
                    }
#else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                    }
#endif
#ifdef BOOTUP_PROFILING_ENABLED
                    BOOTUP_DBG((INS_FILE_LINE, "ActionCableFrontEndNotLocked","ScableFrontEndLock Failed for XCONN:%ld\n",xconnection));
#endif

                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCableFrontEndNotLocked", "Notify (stop) error cable tune failed %d", xconnection));
                }
            }
            /* Service Group Discovery */
            else if(pcc->state == XC_CONFIGURED)
            {
                if (pcc->notify_client)
                {
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                        {
                            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                        }
                    }
#else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                    }
#endif
                }
            }
            /* else Xconnection is not running so we do not notify this error */

        }
    }

    return(status);
}

/***************************************************************************
 Name:          ActionAnalogueFrontEndLocked
 Function:
 Parameters:    payload.
 Changes:
 Returns:       OK.
 ***************************************************************************/
STATUS ActionAnalogueFrontEndLocked(void *payload)
{
    payload = payload; /*To remove Lint warning 715*/
    return OK; /* not supported currently - may remain as a stub */
}

/***************************************************************************
 Name:    ActionAnalogueFrontEndNotLocked
 Function:
 Parameters:    payload.
 Changes:
 Returns:       OK.
 ***************************************************************************/
STATUS ActionAnalogueFrontEndNotLocked(void *payload)
{
    payload = payload; /*To remove Lint warning 715*/
    return OK; /* not supported currently - may remain as a stub */
}
/***************************************************************************
 Name:          ActionSignalLevelRequest
 Function:      Routine to enable/disable sending signal quality events to
                Application.
 Parameters:    Indication of whether enabling or disabling events.
 Changes:       Signal quality structure
 Returns:       Success
 ***************************************************************************/

STATUS ActionSignalLevelRequest(void *payload)
{
    SVM_PL_ACTIVATE_SIGNAL_LEVEL *request;
    STATUS api_status = NOT_OK;
    STATUS timer_status;
    ULONG TimerId = 0;
    CORE_CONNECTION *pcc;
    UBYTE slot;
    XC_FRONTEND_PRODUCER *pprod;


    if ((XCGetCoreConnection(((SVM_PL_ACTIVATE_SIGNAL_LEVEL *)payload)->xconnection,
            &pcc) == OK) &&
            (pcc->pprod != NULL) /* FE already asigned */
            )
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

        request = (SVM_PL_ACTIVATE_SIGNAL_LEVEL *)payload;

        if ((request->is_enabled == TRUE) &&
            (pprod->current_service.signal_quality_enabled == FALSE))
        {
            for (slot = 0; slot < MAX_TIMERS_SVM; slot++)
            {
                if (!svm_timers_array[slot].in_use)
                {
                   break;
                }
            }

            if (slot < MAX_TIMERS_SVM)
            {
                /* Set timer for first signal quality event */
                timer_status = TimerSetTimerEx(&TimerId, HALF_SECOND, SVM_EV_QUEUE,
                    SVM_TASK, OSGetTaskID(), SVM_EV_SEND_SIGNAL_LEVEL);

                if (timer_status == OK)
                {
                    svm_timers_array[slot].timer_id = TimerId;
                    svm_timers_array[slot].xconnection = ((SVM_PL_ACTIVATE_SIGNAL_LEVEL *)payload)->xconnection;
                    svm_timers_array[slot].in_use = TRUE;

                    /* enable request for signal quality posting to application */
                    XCGetLock();
                    pprod->current_service.signal_quality_enabled = TRUE;
                    XCFreeLock();

                    api_status = OK;
                }
            }
        }
        else if ((request->is_enabled == FALSE) &&
            (pprod->current_service.signal_quality_enabled == TRUE))
        {
            XCGetLock();
            pprod->current_service.signal_quality_enabled = FALSE;
            XCFreeLock();
            /* let existing timer timeout on its own, i.e. no need to TimerClearTimerEx */

            api_status = OK;
        }
    }


    return(api_status);
}

/***************************************************************************
 Name:          ActionSignalQuality
 Function:      Routine to handle receipt of Signal Quality Requests
                (signal strength & BER)
 Parameters:    Signal quality structure & xconnection
 Changes:       Signal quality structure
 Returns:       Success
 ***************************************************************************/
STATUS ActionSignalQuality(void* payload)   /*  signal strength & BER */
{

    CORE_CONNECTION *pcc = NULL;
    RF_FRONT_ENDS front_end;
    XC_FRONTEND_PRODUCER * pprod = NULL;
    STATUS status = OK;
    FEC_RATES lfec_rate=FEC_NONE;
#ifdef ACTUAL_CNR
    USHORT cnr = 0;
    RF_CNR_CAPS cnr_caps = {0};
#else
    UBYTE cnrByte = 0;
#endif

    if ((SVM_PL_SIGNAL_XCONN *)payload == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        if (XCGetCoreConnection(((SVM_PL_SIGNAL_XCONN *)payload)->xconnection, &pcc) == OK)
        {
            pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

            if (pprod->current_service.delivery.tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM)
            {
                front_end = TERRESTRIAL;
            }
            else if (pprod->current_service.delivery.tag == (UBYTE)DT_CABLE_DELIVERY_SYSTEM)
            {
                front_end = CABLE;
            }
            else
            {
                front_end = SATELLITE;
            }

            /* Calculate the signal strength */
            status = HDIGetRfSignalStrengthXt(front_end, pcc->pprod->prod_device.dev_no,
                &(((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->signal_level));

            if (status == OK)
            {
                /* Calculate the BER */
                status = SHIM_HDIGetSignalBERXt(front_end, pcc->pprod->prod_device.dev_no,
                    &(((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->error_count),
                    &(((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->error_window), &lfec_rate);
                /* Calculate SNR as a measure of signal quality */
                (((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->signal_margin) =
                                             CalculateSNRmargin(pcc,
                     ((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->error_count,
                     ((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->error_window, lfec_rate);

            }
            ((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->carrier_noise = 255;
#ifndef ACTUAL_CNR
            status = HDIGetRfCNRXt(front_end, pcc->pprod->prod_device.dev_no, &cnrByte);
            if(status == OK)
            {
                ((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->carrier_noise = cnrByte;
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXtSignalLevelStatus","HDIGetRfCNRXt FAIL: status %x ",status));
            }

#else
            status = HDIGetRfCNRCapabilityXt(front_end, pcc->pprod->prod_device.dev_no, &cnr_caps);
            if(status == OK)
            {
                status = HDIGetRfCNRXtEx(front_end, pcc->pprod->prod_device.dev_no, &cnr);

                if (status == OK)
                {
                    /* As per the CDI spec a scale factor value 0 shall mean the raw CNR value in DB */
                    /* are multiplied by 256 before being reported, for any other value cnr scale factor */
                    /* is considered. CNR is given to EPG in units of 10 DB */
                    /*CSCuy17200-changed the data type of CNR to USHORT as value given by MW is in multiples of 10dB and can exceed 255*/
                    if (cnr_caps.cnr_scale_factor == 0)
                    {
                        ((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->carrier_noise = ((cnr * TEN_DB) / CNR_SCALE_FACTOR_ZERO);
                    }
                    else
                    {
                        ((SVM_PL_SIGNAL_XCONN *)payload)->signal_quality->carrier_noise = ((cnr * TEN_DB) / (cnr_caps.cnr_scale_factor));
                    }
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXtSignalLevelStatus","HDIGetRfCNRXtEx FAIL: status %x ",status));
                }
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXtSignalLevelStatus","HDIGetRfCNRCapabilityXt FAIL: status %x ",status));
            }
#endif

        }
    }
    return(status);
}


/***************************************************************************
 Name:          ActionSignalLevelStatus
 Function:      Routine to handle receipt of Signal Level request events
                 from API (or timer).
 Parameters:    Signal level
 Changes:       Signal quality structures
 Returns:       Success
 ***************************************************************************/

STATUS ActionSignalLevelStatus(void *payload)   /* No payload */
{
    PL_SIGNAL_QUALITY signal_quality = { /* error_count  */ 1, /* error_window  */ 1,
                                         /* signal_level */ 0, /* signal_margin */ 0 } ;
    ULONG timer_id;
    EV_PL_TIMER_TIMEOUT *timer_timeout_pld ;
    CORE_CONNECTION *pcc;
    RF_FRONT_ENDS front_end;
    UBYTE slot;
    XC_FRONTEND_PRODUCER * pprod;
    STATUS status = OK;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    FEC_RATES lfec_rate = FEC_NONE;

    timer_timeout_pld = payload;
    timer_id = timer_timeout_pld->TimerId;

    for (slot = 0; slot < MAX_TIMERS_SVM; slot++) /* find out for which xconnection timer has expired */
    {
        if (svm_timers_array[slot].in_use && (svm_timers_array[slot].timer_id == timer_id))
        {
            xconnection = svm_timers_array[slot].xconnection;
            svm_timers_array[slot].in_use = FALSE;
            break;
        }
    }

    if (slot == MAX_TIMERS_SVM) /* service monitor does not keep track on this timer - some error here */
    {
        return NOT_OK;
    }

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

        if (pprod->current_service.signal_quality_enabled == TRUE)
        {
#ifndef ENABLE_ISDBTb_SUPPORT
            if ((pprod->current_service.delivery.tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM) ||
                (pprod->current_service.delivery.tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM))
#else
            if (pprod->current_service.delivery.tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
#endif /* !ENABLE_ISDBTb_SUPPORT */
                front_end = TERRESTRIAL;
            else if (pprod->current_service.delivery.tag == (UBYTE)DT_CABLE_DELIVERY_SYSTEM)
                front_end = CABLE;
            else
                front_end = SATELLITE;

            /* Get signal strength */
            status = HDIGetRfSignalStrengthXt(front_end, pcc->pprod->prod_device.dev_no,
                &signal_quality.signal_level);

            if (status == OK)
            {
                signal_quality.xconnection = pcc->xconnection;

                status = SHIM_HDIGetSignalBERXt(front_end, pcc->pprod->prod_device.dev_no,
                    &signal_quality.error_count, &signal_quality.error_window, &lfec_rate);

                signal_quality.signal_margin = CalculateSNRmargin(pcc, signal_quality.error_count,
                    signal_quality.error_window, lfec_rate);
                OSQEasyPostDlyLoop( &signal_quality, sizeof(PL_SIGNAL_QUALITY),
                    APP_EV_QUEUE, SVM_TASK, APP_TASK, EV_SIGNAL_QUALITY,
                    SVM_API_WAIT_TICKS, SVM_API_TRY_TIMES );
            }
/*CQ01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
            if (status != HDISHIM_ERR_FRONTEND_NOT_AVAILABLE)
#endif
            {
                /* Set timer for next signal quality event regardless of whether we succeeded in posting */
                /* last event; need to address return status of the TimerSetTimerEx function at some stage */
                for (slot = 0; slot < MAX_TIMERS_SVM; slot++)
                {
                    if (!svm_timers_array[slot].in_use)
                    {
                       break;
                    }
                }

                if (slot < MAX_TIMERS_SVM)
                {

                    if (TimerSetTimerEx(&timer_id, HALF_SECOND, SVM_EV_QUEUE, SVM_TASK,
                        OSGetTaskID(), SVM_EV_SEND_SIGNAL_LEVEL) == OK)
                    {

                        /*  there is no timer running for the given xconnection AND free slot is avialable */
                        svm_timers_array[slot].timer_id = timer_id;
                        svm_timers_array[slot].xconnection = xconnection;
                        svm_timers_array[slot].in_use = TRUE;
                    }
                    else
                    {
                        status = NOT_OK;
                    }
                }
                else
                {
                    status = NOT_OK;
                }
            }
/*CQ01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
            else
            {
                status = NOT_OK;
            }
#endif
        }
    }
    return(status);
}

/***************************************************************************
 Name:          ActionXtSignalLevelRequest
 Function:      Routine to enable/disable sending extended signal quality events to
                Application.
 Parameters:    Indication of whether enabling or disabling events.
 Changes:
 Returns:       OK / NOT_OK
 ***************************************************************************/

STATUS ActionXtSignalLevelRequest(void *payload)
{
    CORE_CONNECTION *pcc;
    XC_FRONTEND_PRODUCER *pprod;
    SVM_PL_ACTIVATE_SIGNAL_LEVEL_XT *prequest;
    STATUS api_status = NOT_OK;
    STATUS timer_status;
    ULONG timer_id = 0;
    UBYTE slot;

    if ((XCGetCoreConnection(((SVM_PL_ACTIVATE_SIGNAL_LEVEL_XT *)payload)->xconnection,
            &pcc) == OK) &&
            (pcc->pprod != NULL) /* FE already asigned */
            )
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

        prequest = (SVM_PL_ACTIVATE_SIGNAL_LEVEL_XT *)payload;

        if ((prequest->is_enabled == TRUE) &&
            (pprod->current_service.signal_quality_enabled == FALSE))
        {
            for (slot = 0; slot < MAX_TIMERS_SVM; slot++)
            {
                if (!svm_timers_array[slot].in_use)
                {
                   break;
                }
            }

            if (slot < MAX_TIMERS_SVM)
            {
                /* Set timer for first signal quality event */
                timer_status = TimerSetTimerEx(&timer_id, TIMEOUT_IMMEDIATE, SVM_EV_QUEUE,
                    SVM_TASK, OSGetTaskID(), SVM_EV_SEND_SIGNAL_LEVEL_XT);

                if (timer_status == OK)
                {
                    svm_timers_array[slot].timer_id = timer_id;
                    svm_timers_array[slot].xconnection = ((SVM_PL_ACTIVATE_SIGNAL_LEVEL_XT *)payload)->xconnection;
                    svm_timers_array[slot].in_use = TRUE;

                    /* enable request for signal quality posting to application */
                    XCGetLock();
                    pprod->current_service.signal_quality_enabled = TRUE;
                    XCFreeLock();

                    api_status = OK;
                }
            }
        }
        else if ((prequest->is_enabled == FALSE) &&
            (pprod->current_service.signal_quality_enabled == TRUE))
        {
            XCGetLock();
            pprod->current_service.signal_quality_enabled = FALSE;
            XCFreeLock();
            /* let existing timer timeout on its own, i.e. no need to TimerClearTimerEx */

            api_status = OK;
        }
    }

    return(api_status);
}


/***************************************************************************
 Name:          ActionXtSignalLevelStatus
 Function:      Routine to handle receipt of Extended Signal Level request events
                 from API (or timer).
 Parameters:    Signal level
 Changes:
 Returns:       OK / NOT_OK
 ***************************************************************************/

STATUS ActionXtSignalLevelStatus(void *payload)   /* No payload */
{
    PL_SIGNAL_QUALITY_XT signal_quality = { /* error_count  */ 1, /* error_window  */ 1,
                                         /* signal_level */ 0, /* signal_margin */ 0, /* CNR */ 0,
                                         /* invalid xconnection */ XCONNECTION_INVALID, /* Reserved */ 0} ;
    ULONG timer_id;
    EV_PL_TIMER_TIMEOUT *timer_timeout_pld ;
    CORE_CONNECTION *pcc;
    RF_FRONT_ENDS front_end;
    UBYTE slot;
    XC_FRONTEND_PRODUCER * pprod;
    STATUS status = OK;
    XCONNECTION xconnection = 0;
    FEC_RATES lfec_rate = FEC_NONE;
/*CSCuy17200-changed the data type of CNR to USHORT as value given by MW is in multiples of 10dB and can exceed 255*/
#ifdef ACTUAL_CNR
    USHORT cnr = 0;
    RF_CNR_CAPS cnr_caps = {0};
#else
    UBYTE cnrByte = 0;
#endif /* ACTUAL_CNR */

    timer_timeout_pld = payload;
    timer_id = timer_timeout_pld->TimerId;

    for (slot = 0; slot < MAX_TIMERS_SVM; slot++) /* find out for which xconnection timer has expired */
    {
        if (svm_timers_array[slot].in_use && (svm_timers_array[slot].timer_id == timer_id))
        {
            xconnection = svm_timers_array[slot].xconnection;
            svm_timers_array[slot].in_use = FALSE;
            break;
        }
    }

    if (slot == MAX_TIMERS_SVM) /* service monitor does not keep track on this timer - some error here */
    {
        return NOT_OK;
    }


    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

        if (pprod->current_service.signal_quality_enabled == TRUE)
        {

#ifndef ENABLE_ISDBTb_SUPPORT
            if ((pprod->current_service.delivery.tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM) ||
               (pprod->current_service.delivery.tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM))
#else
            if (pprod->current_service.delivery.tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
#endif /* !ENABLE_ISDBTb_SUPPORT */
                front_end = TERRESTRIAL;
            else if (pprod->current_service.delivery.tag == (UBYTE)DT_CABLE_DELIVERY_SYSTEM)
                front_end = CABLE;
            else
                front_end = SATELLITE;

            /* Get signal strength */
            status = HDIGetRfSignalStrengthXt(front_end, pcc->pprod->prod_device.dev_no,
                &signal_quality.signal_level);

            if (status == OK)
            {
                signal_quality.xconnection = pcc->xconnection;

                status = SHIM_HDIGetSignalBERXt(front_end, pcc->pprod->prod_device.dev_no,
                    &signal_quality.error_count, &signal_quality.error_window, &lfec_rate);

                signal_quality.signal_margin = CalculateSNRmargin(pcc, signal_quality.error_count,
                    signal_quality.error_window, lfec_rate);
#ifndef ACTUAL_CNR
                status = HDIGetRfCNRXt(front_end, pcc->pprod->prod_device.dev_no, &cnrByte);
                signal_quality.carrier_noise = cnrByte;
#else
                status = HDIGetRfCNRXtEx(front_end, pcc->pprod->prod_device.dev_no, &cnr);
                status = HDIGetRfCNRCapabilityXt(front_end, pcc->pprod->prod_device.dev_no, &cnr_caps);
                if (status == OK)
                {
                    /* As per the CDI spec a scale factor value 0 shall mean the raw CNR value in DB */
                    /* are multiplied by 256 before being reported, for any other value cnr scale factor */
                    /* is considered. CNR is given to EPG in units of 10 DB */
                    /*CSCuy17200-changed the data type of CNR to USHORT as value given by MW is in multiples of 10dB and can exceed 255*/
                    if (cnr_caps.cnr_scale_factor == 0)
                    {
                        signal_quality.carrier_noise = ((cnr * TEN_DB) / CNR_SCALE_FACTOR_ZERO);
                    }
                    else
                    {
                        signal_quality.carrier_noise = ((cnr * TEN_DB) / (cnr_caps.cnr_scale_factor));
                    }
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXtSignalLevelStatus","HDIGetRfCNRCapabilityXt FAIL: status %x ",status));
                }
#endif
                OSQEasyPostDlyLoop( &signal_quality, sizeof(PL_SIGNAL_QUALITY_XT),
                    APP_EV_QUEUE, SVM_TASK, APP_TASK, EV_SIGNAL_QUALITY_XT,
                    SVM_API_WAIT_TICKS, SVM_API_TRY_TIMES );
            }
/*CQ01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
            if (status != HDISHIM_ERR_FRONTEND_NOT_AVAILABLE)
#endif
            {
                /* Set timer for next signal quality event regardless of whether we succeeded in posting */
                /* last event; need to address return status of the TimerSetTimerEx function at some stage */
                for (slot = 0; slot < MAX_TIMERS_SVM; slot++)
                {
                    if (!svm_timers_array[slot].in_use)
                    {
                       break;
                    }
                }

                if (slot < MAX_TIMERS_SVM)
                {

                    if (TimerSetTimerEx(&timer_id, HALF_SECOND, SVM_EV_QUEUE, SVM_TASK,
                        OSGetTaskID(), SVM_EV_SEND_SIGNAL_LEVEL_XT) == OK)
                    {

                        /*  there is no timer running for the given xconnection AND free slot is avialable */
                        svm_timers_array[slot].timer_id = timer_id;
                        svm_timers_array[slot].xconnection = xconnection;
                        svm_timers_array[slot].in_use = TRUE;
                    }
                    else
                    {
                        status = NOT_OK;
                    }
                }
                else
                {
                    status = NOT_OK;
                }
            }
/*CQ01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
            else
            {
                /*External tuner has been plugged out when tuning monitoring is in progress.
                So we dont set the timer and return NOT_OK*/
                status = NOT_OK;
            }
#endif
        }
    }

    return(status);
}


/***************************************************************************
 Name:          CalculateSwitchPoint
 Function:      This function calculates the switch point based on:
                (1) the minimum L-band frequency that tuner is capable of tuning
                    to (min_tuner_frequency)
                (2) local ocscillator frequencies (lo1) and (lo2)
                (3) Transmitted signal frequency
 Parameters:    Frequency of signal in KHz.
 Changes:       None.
 Returns:       A (KHz) ULONG to be used in the LO frequency switch point test.
 ***************************************************************************/

ULONG CalculateSwitchPoint(ULONG min_tuner_frequency, ULONG signal_frequency, LNB_PARAMS_EX *lnb_config)
{
    /*
     * tuner_params contains two local oscillator frequencies lo1 and lo2.
     * these values have been stored so that lo2 > lo1 i.e. lo2 contains the greater frequency
     * CalculateSwitchPoint assumes that lo1 contains the smaller local oscillator frequency
     */

    ULONG sw_point; /* switch point returned */

    if (lnb_config->switch_point == 0) /* indicates whether core is to calculate switch point */
    {
     /* calculate switch point based on:
        (1) the minimum L-band frequency tuner can effectively tune (this is hardware specific)
        (2) local ocscillator frequencies (lo1) and (lo2)
        (3) Transmitted signal frequency */

         /* FIRST, CHECK FOR LO1=LO2 - this probably means we do not have a dual band LNB */
        if (lnb_config->lo1 == lnb_config->lo2)
        {
            /*
             * set sw_point artificially high in order to force selection of lo1 (lowest frequency oscillator).
             * addition of this if clause will stop the incorrect selection of a non-
             * existent hi-band local oscillator in a single oscillator LNB
             */
             sw_point = 0x55555555;
             /*
              * changed from

                sw_point = 0xFFFFFFFF;

              * to eliminate possibility of overflow/underflow in an unsigned long int (ULONG)
              */
        }

        /* NON-INVERTED SIGNAL */
        else if (signal_frequency >= (lnb_config->lo2 + min_tuner_frequency))
        {
            sw_point = min_tuner_frequency + lnb_config->lo2;
        }

        /* INVERTED SIGNAL */
        else if (signal_frequency <= (lnb_config->lo1 - min_tuner_frequency))
        {
            sw_point = lnb_config->lo1 - min_tuner_frequency;
        }

        /* in 99% of all cases, CalculateSwitchPoint will not get to here */

        /* SIGNALS IN RANGE (tuner_params.lo1 - min_tuner_frequency) > signal_frequency < (tuner_params.lo2 + min_tuner_frequency) */
        /* use either LO1 or LO2 depending on how close signal frequency is to either local oscillator frequencies */
        /* checking for signals situated close to lo1 */
        else if (signal_frequency < (lnb_config->lo1 + min_tuner_frequency))
        {
            /* arbitrarliy set sw_point to 0x00 in order to force selection of lo2 (highest frequency oscillator) */
            sw_point = 0;
        }
        else /* could continue to make explicit range checks (i.e. for signals situated close to lo2) */
             /* but this will not offer any real benefit over the following */
        {
            /* set sw_point artificially high in order to force selection of lo1 */
            sw_point = 0x55555555; /* unsigned max ulong value */
        }
    }
    else /* do not re-calculate switch point - use value passed across API */
    {
        sw_point = lnb_config->switch_point;
    }


    return(sw_point);
}


/***************************************************************************
 Name:          CalculateSNRmargin
 Function:      Calculates signal to noise margin (Eb/No) given a bits in
                error count (error_count) over a window size of (error_window)
 Parameters:    error_count, error_count
 Changes:       Signal quality structure
 Returns:       UBYTE of SNR margin in tenths of DB's. i.e. 9.1dB returned as 91.
 ***************************************************************************/

UBYTE CalculateSNRmargin(CORE_CONNECTION *pcc, uint32_t error_count, uint32_t error_window, FEC_RATES fec)
{
    uint32_t ber = 0;
    uint32_t shift_reg = 0;
    uint32_t mask = 0;
    uint32_t y_pos = 0;
    uint32_t x_offset = 0;
    UBYTE power_of_2 = 0;
    UBYTE remainder = 0;
    UBYTE snr = 0;
    UBYTE count = 0;
    XC_FRONTEND_PRODUCER * pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

    if (error_window == 0)
    {
        snr = 0;    /* In case error window is zero, let snr be zero. */
    }
    else if (error_count == 0)
    {
        snr = 0xFF; /* SNR in this case cannot be determined so return high value */
    }
    else
    {
        while (error_window & 0xFFFF0000)
        {
           /*
            * Note: on each iteration of this loop there is a possibility of losing
            *       precision. However for real-time integer division it is beneficial to
            *       squeeze the error_window into a 16-bit word and discard l.s.b's.
            */

            count++;
            error_window = error_window >> 1;
        }

       /*
        * scale up error count for maximum accuracy -
        * retain order (number) of shift(s) in count
        */

        while (!(error_count & 0x80000000) && (count < 23))
        {
            count++;
            error_count = error_count << 1;
        }

        if(error_window != 0)
        {
            ber = error_count / error_window; /* units of ber are scaled by 2^count */
        }

        /* need to decide which binary decade ber falls in */
        shift_reg = ber;
        power_of_2  = 0;
        mask = 1;
        while (shift_reg > 1)
        {
            shift_reg = shift_reg >> 1;
            mask = mask << 1;
            power_of_2 += 1;
        }

        mask = (mask - 1) >> 4; /* for rounding up purposes */

        /* if after rounding up we have increased the power_of_2 */
        /* i.e. addition has brought about overflow into a higher m.s.b */

        if ( ((ber = ber + mask) >> power_of_2) > 0x01 )
            power_of_2++;  /* increment power_of_2 */

        /* retain 3 next most significant bits */
        remainder = (UBYTE)(( ber >> (power_of_2 - 3) ) & 0x07);
        /*
         * normalise power_of_2 so that ber is in effect scaled by 2^23 -
         * lookup table is based on this scaling
         */
        power_of_2 = power_of_2 + 23 - count;
        /* index into log_base_2 lookup array with range 0 - 7 */
        y_pos = (power_of_2 << 8) | log_base_2[remainder];

        count = 0;
        while (y_pos < approx_line[count+1].start_y)
        {
            if (++count == 5) break; /* if SNR > 10.0dB we need to exit this loop with count = 5 */
        }

        y_pos = approx_line[count].start_y > y_pos ?
                approx_line[count].start_y - y_pos : 0;

        x_offset = ((y_pos * 10) << 8) / approx_line[count].gradient;

        /* finally shift back down to units of 10xdBs and add relevant x_start */
        /* adding 0x7F to round up if necessary */
        snr = (UBYTE)(((x_offset + 0x7F) >> 8) + approx_line[count].start_x);
        if ((pprod->current_service.tuner_params.rate_params.code_rate == FEC_AUTO)
            && (fec >= FEC_1_2) && (fec <= FEC_9_10) )
        {
            snr = snr > minimum_snr[fec] ? snr - minimum_snr[fec] : 0;
        }
        /* calculate SNR margin given current FEC rate */
        else if ((pprod->current_service.tuner_params.rate_params.code_rate >= FEC_1_2)
                && (pprod->current_service.tuner_params.rate_params.code_rate <= FEC_9_10))
        {
            snr = snr > minimum_snr[pprod->current_service.tuner_params.rate_params.code_rate] ?
                  snr - minimum_snr[pprod->current_service.tuner_params.rate_params.code_rate] : 0;
        }
        else
        {
            snr = 0;
        }
    }

    return(snr);
}

/*******************************************************************************
 *
 *  Function Name : ActionNewLnbConfig
 *  Description   : Handler for a new Lnb configuration sent across the API
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/


STATUS ActionNewLnbConfig(void *payload)
{
    SVM_PL_NEW_LNB_CONFIG *lnb_config = (SVM_PL_NEW_LNB_CONFIG *)payload;
    HDI_STATUS hdi_status = OK;
    XC_FRONTEND_PRODUCER * pprod;
    int i,j;
    BOOLEAN lnbcontrol = FALSE;

    /* Store values in global variable. Application passes MHz, to be stored in KHz */
    xc_lnb_config.lo1 = (ULONG)LNB_LOWER_FREQUENCY(lnb_config->config.lo1, lnb_config->config.lo2) * 1000;
    xc_lnb_config.lo2 = (ULONG)LNB_HIGHER_FREQUENCY(lnb_config->config.lo1, lnb_config->config.lo2) * 1000;
    xc_lnb_config.switch_point = (ULONG)lnb_config->config.sw_point * 1000;;
    xc_lnb_config.inverts_spectrum = lnb_config->config.invert;

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewLnbConfig", "TUNE_DBG - Set LNB lo1 %d lo2 %d sw %d inv %d pol mode %d",
                xc_lnb_config.lo1,
                xc_lnb_config.lo2,
                xc_lnb_config.switch_point,
                xc_lnb_config.inverts_spectrum,
                lnb_config->config.polarisation_mode));

    for (i=0; i<CORE_MAX_NUM_RF_FE; i++)
    {
        pprod = &xc_rf_frontends[i];

        lnbcontrol = IsLNBPresent(xc_rf_frontends[i].prod.prod_device.dev_sub_type, i);

        /* if no lnb present do not call drivers */
        if (lnbcontrol
#ifdef ENABLE_USB_FRONTEND_SUPPORT   /*CQ01121241*/
            && ((pprod->prod_dev_state == PROD_DEV_INT) ||(pprod->prod_dev_state == PROD_DEV_EXT_CONNECTED) )
#endif
            )

        {
            /* Change polarisation mode used by HDI drivers */
            hdi_status = HDISelectLnbPolarisationControlXt(SATELLITE, xc_rf_frontends[i].prod.prod_device.dev_no,
                lnb_config->config.polarisation_mode);

            /* Now Tune and UpdateLnbFreq again if not in STARTUP state */
            if ((pprod->prod.prod_device.dev_state != DEVICE_UNALLOCATED) &&
                (pprod->current_service.hardware_state != HS_STARTUP))
            {
                for (j=0; j<MAX_XCONN_SHARING_PRODUCER ; j++)
                {
                    if (pprod->prod.pcc[j] != NULL)
                    {
                        hdi_status = NewTransportStream(pprod->prod.pcc[j], &pprod->current_service.delivery,
                            pprod->current_service.transport_stream_id,
                            pprod->current_service.original_network_id,
                            pprod->current_service.tsref_valid );
                    }
                }
            }
        }
    }

    return(hdi_status);
}


/*******************************************************************************
 *
 *  Function Name : ActionRestoreLnbConfig
 *  Description   : Handler for a new Lnb configuration sent across the API
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionRestoreLnbConfig(void *payload)
{
    SVM_PL_RESTORE_LNB_CONFIG *lnb_config = (SVM_PL_RESTORE_LNB_CONFIG *)payload;
    XC_FRONTEND_PRODUCER * pprod;
    UBYTE i;
    UBYTE j;

    /* Update tuners with new values and re-configure tuning parameters if frontend in use */
    for (i = 0u; i < CORE_MAX_NUM_RF_FE; i++)
    {
        pprod = &xc_rf_frontends[i];

        /* Now Tune and UpdateLnbFreq again if not in STARTUP state */
        if ((pprod->prod.prod_device.dev_no == lnb_config->frontend) &&
            (pprod->prod.prod_device.dev_state != DEVICE_UNALLOCATED) &&
            (pprod->current_service.hardware_state != HS_STARTUP))
        {
            /* Look for a valid CORE_CONNECTION */
            j = 0u;
            while ((j < MAX_XCONN_SHARING_PRODUCER) &&
                   (pprod->prod.pcc[j] == NULL))
            {
                j++;
            }
            if (j < MAX_XCONN_SHARING_PRODUCER)
            {
                (void) NewTransportStream(pprod->prod.pcc[j],
                                          &pprod->current_service.delivery,
                                          (USHORT)pprod->current_service.transport_stream_id,
                                          pprod->current_service.original_network_id,
                                          pprod->current_service.tsref_valid);
            }
        }
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStream
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS NewTransportStream(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery,
                          USHORT ts_id, USHORT on_id, BOOLEAN ts_ref_valid)
{
    HDI_STATUS tuning_status = NOT_OK;
    DBM_PL_NEW_TRANSPORT_STREAM new_ts;
    XC_FRONTEND_PRODUCER * pprod=NULL;
#ifdef THIRD_PARTY_SERVICES
    USHORT original_nw_id;
#endif

/* CQ1291112 */
#ifdef CORE_CONFIG_TABLE_ARRAY
TABLE_PARAM table_param;
#endif /* CORE_CONFIG_TABLE_ARRAY */

    TRANSPORT_REF ts_ref = {0};
    BOOLEAN handle_tune_failure = FALSE;

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
    XCGetLock();
    pprod->current_service.tune_request_state = TUNE_REQUEST_NOT_MADE;
    XCFreeLock();
    /* Request lock dependent on delivery tag */
    switch(delivery->tag)
    {
#ifndef ENABLE_ISDBTb_SUPPORT
        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
#else
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
#endif /* !ENABLE_ISDBTb_SUPPORT */
            tuning_status = RequestDTTVLock(pcc, delivery);      /* DVB_T */
            break;
        /*CQ771834: Changes for ATSC terrestrial (CJH)*/
        case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
            tuning_status = RequestATSCTerrestrialLock(pcc, delivery);      /* ATSC_T */
            break;

        case DT_CABLE_DELIVERY_SYSTEM:
            tuning_status = RequestCableLock(pcc, delivery);        /* DVB_C */
            break;

        case DT_IP_STREAM:
            {
                tuning_status = RequestIPLock(pcc, delivery);
            }
            break;

        case DT_SAT_DELIVERY_SYSTEM:
        default:
            if(PDT_IPFRONTEND == pcc->pprod->selected_fe)
            {
                if(TRUE == StepScan_IsSearchStarted())
                {
                    /*We initiate Req IP lock in NUll consumer creation during front end config hence no need to call IP lock again.*/
                    tuning_status = OK;
                }
                else
                {
                    /*We should never end up calling RequestIPLock even if scanning is not initiated as it is taken care in front end config.
                    Need to check is there any use case which calls IP lock here without calling it in front end config*/
                    tuning_status = RequestIPLock(pcc, delivery);
                }
            }
#ifdef ENABLE_NWFILE_PLAYBACK
            else if(PDT_MEMORYFRONTEND == pcc->pprod->selected_fe)
            {
                if(TRUE == StepScan_IsSearchStarted())
                {
                    /*We initiate Req IP lock in NUll consumer creation during front end config hence no need to call IP lock again.*/
                    tuning_status = OK;
                }
                else
                {
                    /*We should never end up calling RequestNwFileLock_Multicast even if scanning is not initiated as it is taken care in front end config.
                    and always NewTransportStream_Multicast should initate request nwf multicast lock.*/
                    tuning_status = RequestNwFileLock_Multicast(pcc, delivery);
                }
            }
#endif
            else
            {
                if (IsSatGenericTuningEnabled() == TRUE) /* RAYSAT_TUNING_SUPPORT */
                {
                    tuning_status = RequestSatGenericLock(pprod, delivery);        /* DVB_Satellite Generic */
                }
                else
                {
                    ts_ref.original_network_id = on_id;
                    ts_ref.transport_stream_id = ts_id;
                    ts_ref.valid = ts_ref_valid;
                    tuning_status = RequestSatLock(pprod, delivery, &ts_ref, pcc->xconnection);        /* DVB_S */
                }
            }
            break;
    }
    /* CQ1128165: If tuning failed with reason FEATURE_NOT_SUPPORTED we need to simulate it as signal
    not locked */
    if((DT_SAT_DELIVERY_SYSTEM == (DESCRIPTOR_TAGS)delivery->tag) &&
        (tuning_status == FEATURE_NOT_SUPPORTED))
    {
        handle_tune_failure = TRUE;
    }
#ifdef CORE_HANDLE_INVALID_LNB_CONFIG
    /* CQ 672237 - Handling tune request faliure of satellite */
    if((DT_SAT_DELIVERY_SYSTEM == (DESCRIPTOR_TAGS)delivery->tag) &&
        (tuning_status == PARAMETER_ERROR || tuning_status == HARDWARE_RESTRICTION || tuning_status == NOT_OK))
    {
        handle_tune_failure = TRUE;
    }
#endif
    if(tuning_status == OK || handle_tune_failure == TRUE )
    {
        XCGetLock();
        pprod->current_service.hardware_state = HS_AWAITING_SIGNAL_LOCK;
        if (tuning_status == OK)
        {
            pprod->current_service.tune_request_state   = TUNE_REQUEST_SUCCEED;
        }

        /* CQ780842: Copy the actual ts_ref_valid into pcc at
              this point itself since its used in further flow. */
        pprod->current_service.tsref_valid = ts_ref_valid;
        XCFreeLock();

        UpdateServiceStatus(pcc);

        XCGetLock();
        /* update delivery descriptor in XC_FRONTEND_PRODUCER */
        memcpy(&pprod->current_service.delivery, delivery, sizeof(DELIVERY_DESC));

        if (ts_ref_valid)
        {
            pprod->current_service.transport_stream_id = ts_id;
            pprod->current_service.original_network_id = on_id;
        }
        XCFreeLock();

        /* send event to db manager informing it of a NEW TRANSPORT STREAM */
#ifdef THIRD_PARTY_SERVICES
        original_nw_id = ExtractNetworkIdFromNitTable();
        if((original_nw_id != on_id) &&
           (ts_ref_valid == FALSE) &&
           (original_nw_id != 0) &&
           (StepScan_IsSearchStarted() == TRUE))
        {
            new_ts.transport.transport_stream_id = ts_id;
            new_ts.transport.original_network_id = on_id;
        }
        else
#endif
        {
            new_ts.transport.transport_stream_id = pprod->current_service.transport_stream_id;
            new_ts.transport.original_network_id = pprod->current_service.original_network_id;
        }
        new_ts.transport.valid = pprod->current_service.tsref_valid;
        new_ts.xconnection = pcc->xconnection;

        /* CQ1266623 */
#ifdef CORE_CONFIG_TABLE_ARRAY
        memset(&table_param,0, sizeof(TABLE_PARAM));
        new_ts.deschedule_required = FALSE;
        if((PDT_MEMORYFRONTEND == pcc->pprod->selected_fe) || ( PDT_IPFRONTEND == pcc->pprod->selected_fe))
        {
            (void)FindTableArrayOnIPFrontend(pcc, &table_param);
            new_ts.deschedule_required = TRUE;
        }
        else
        {
            (void)FindTableArrayOnSatelliteFrontend(pcc, &table_param);
            if( (FALSE == new_ts.transport.valid) || (TRUE == EitscScan_IsRunning()) )
            {
                new_ts.deschedule_required = TRUE;
            }
        }
        /* update in the producer, so that it can be used for sharing Xconnection */
        pprod->prod.table_param.table_array_ptr = table_param.table_array_ptr;
        pprod->prod.table_param.table_array_size = table_param.table_array_size;

        /* table_array_ptr contains table_set which shall be used in ProcessNewTransportStream */
        new_ts.table_param.table_array_ptr = table_param.table_array_ptr;
        new_ts.table_param.table_array_size = table_param.table_array_size;
#endif /* CORE_CONFIG_TABLE_ARRAY */

            /* we don't call directly the OS function because we should check if this
            frontend is assigned to an active xconnection or to a pending one */
            XCSendEventFromProducer(pcc->xconnection,
                            &new_ts, sizeof(DBM_PL_NEW_TRANSPORT_STREAM),
                            DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                            DBM_EV_NEW_TRANSPORT_STREAM, 1, 0);

        if(delivery->tag == (UBYTE)DT_IP_STREAM)
        {
            ActionIPFrontEndStatus(pcc->xconnection);
        }
    }

    if(TRUE == StepScan_IsSearchStarted())
    {
        /* CQ966435: TC faced an issue with not locked event received twice within
         *      two secs. Hence, the active timer of previous TP would be
         *      considered as the timer for the current TP and scan would not proceed.
         *      Hence, clearing the timer of previous TP while new TP is tuned to.*/
         Stepscan_ClearTimer();
        /* CQ902200 - Since new TP is requested to be tuned to -
         *            Reset the hardware state to awaiting signal lock. */
        Stepscan_SetHardwareState(HS_AWAITING_SIGNAL_LOCK);
        /*Only in case of stepscan irrespective of CORE_HANDLE_INVALID_LNB_CONFIG, tuning failure should be notified to step scan module for that index.*/
        if((tuning_status == PARAMETER_ERROR || tuning_status == HARDWARE_RESTRICTION || tuning_status == NOT_OK))
        {
            handle_tune_failure = TRUE;
        }
    }

    /* CQ 672237 - Handling tune request faliure of satellite */
    if(handle_tune_failure == TRUE)
    {
        HandleTuneRequestFailure(pcc, tuning_status);
        tuning_status = OK;
    }
    return(tuning_status);
}

#ifdef ENABLE_NWFILE_PLAYBACK

/*******************************************************************************
 *
 *  Function Name : NewTransportStream_TS
 *  Description      : NewTransportStream for TS Playback
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                          DELIVERY_DESC * : pointer to delivery descriptor
 *  Returns          : tuning_status
 *
 ******************************************************************************/
STATUS NewTransportStream_TS(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)
{
    HDI_STATUS tuning_status = NOT_OK;
    XC_FRONTEND_PRODUCER * pprod=NULL;


    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

    SetTuneRequestState(pprod,TUNE_REQUEST_NOT_MADE);
    /* Request lock dependent on delivery tag */
    tuning_status = RequestNwFileLock_Generic((XC_NWFILE_PRODUCER *)pprod);

    if(tuning_status == OK )
    {
        SetInternalStates(pcc);

        NotifyNewTransportStreamEvent_NwfTS(pcc, DBM_EV_NEW_TRANSPORT_STREAM);

    }
    return(tuning_status);
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStream_NonTS
 *  Description      : NewTransportStream for Non Playback
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                           DELIVERY_DESC * : pointer to delivery descriptor
 *  Returns          : tuning_status
 *
 ******************************************************************************/
STATUS NewTransportStream_NonTS(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)
{
    XC_FRONTEND_PRODUCER * pprod=NULL;

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

    SetTuneRequestState(pprod,TUNE_REQUEST_NOT_MADE);

    SetInternalStates(pcc);

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStream_Abr
 *  Description      : NewTransportStream for Abr Playback
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                          DELIVERY_DESC * : pointer to delivery descriptor
 *  Returns          : tuning_status
 *
 ******************************************************************************/
STATUS NewTransportStream_Abr(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)

{

    XC_FRONTEND_PRODUCER * pprod=NULL;

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

    SetTuneRequestState(pprod,TUNE_REQUEST_NOT_MADE);

    SetInternalStates(pcc);

#ifdef ENABLE_IP_ABR_SCRAMBLED
    /* ULive01483162:[OTT CA] AV loss is observed on OTT Service (Chunks are
    getting decoded but AV is not seen) - Recovery - Standby In & Out */
    CA_StartSession((TAG)pcc->xconnection, XCONNECTION_INVALID, SESSION_TYPE_OTT);
#endif /* ENABLE_IP_ABR_SCRAMBLED */

    NotifyNewTransportStreamEvent(pcc, DBM_EV_NWF_PLBK_NEW_TRANSPORT_STREAM);

    return OK;

}


/*******************************************************************************
 *
 *  Function Name : NewTransportStream_Multicast
 *  Description      : NewTransportStream for IPTV
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                          DELIVERY_DESC * : pointer to delivery descriptor
 *  Returns          : tuning_status
 *
 ******************************************************************************/

STATUS NewTransportStream_Multicast(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)

{
    HDI_STATUS tuning_status = NOT_OK;
    XC_FRONTEND_PRODUCER * pprod=NULL;

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

    SetTuneRequestState(pprod,TUNE_REQUEST_NOT_MADE);

    if(TRUE == StepScan_IsSearchStarted())
    {
        /* CQ966435: TC faced an issue with not locked event received twice within
         *      two secs. Hence, the active timer of previous TP would be
         *      considered as the timer for the current TP and scan would not proceed.
         *      Hence, clearing the timer of previous TP while new TP is tuned to.*/
         Stepscan_ClearTimer();
        /* CQ902200 - Since new TP is requested to be tuned to -
         *            Reset the hardware state to awaiting signal lock. */
        Stepscan_SetHardwareState(HS_AWAITING_SIGNAL_LOCK);
    }

    tuning_status = RequestNwFileLock_Multicast(pcc, delivery);

    if(tuning_status == OK )
    {
        SetInternalStates(pcc);

        /* CQ1465851 */
        NotifyNewTransportStreamEvent_IPMulticast(pcc, DBM_EV_NEW_TRANSPORT_STREAM);

    }

    return(tuning_status);
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStream_Unicast
 *  Description      : NewTransportStream for IP VOD Playback
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                           DELIVERY_DESC * : pointer to delivery descriptor
 *  Returns          : tuning_status
 *
 ******************************************************************************/
STATUS NewTransportStream_Unicast(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery)

{
    HDI_STATUS tuning_status = NOT_OK;
    XC_FRONTEND_PRODUCER * pprod=NULL;

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

    SetTuneRequestState(pprod,TUNE_REQUEST_NOT_MADE);

    tuning_status = RequestNwFileLock_Generic((XC_NWFILE_PRODUCER*)pcc->pprod);

    if(tuning_status == OK )
    {
        SetInternalStates(pcc);

        NotifyNewTransportStreamEvent(pcc, DBM_EV_NEW_TRANSPORT_STREAM);

    }

    return(tuning_status);
}

#endif
/*****************/
/*END HERE */

/*******************************************************************************
 *
 *  Function Name : SetInternalStates
 *  Description      : NewTransportStream for TS Playback
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *  Returns          : None
 *
 ******************************************************************************/

static void SetInternalStates(CORE_CONNECTION *pcc)
{

    SetHardwareState((XC_FRONTEND_PRODUCER *)pcc->pprod, HS_AWAITING_SIGNAL_LOCK);

    SetTuneRequestState((XC_FRONTEND_PRODUCER *)pcc->pprod,TUNE_REQUEST_SUCCEED);

    UpdateServiceStatus(pcc);
}

/*******************************************************************************
 *
 *  Function Name : SetTuneRequestState
 *  Description      : Sets the tune request state of current service in the producer
 *
 *  Parameters     : XC_FRONTEND_PRODUCER * : pointer to frontend producer
 *                           TUNE_REQUEST_STATE  : tune request state
 *  Returns          : None
 *
 ******************************************************************************/
static void SetTuneRequestState(XC_FRONTEND_PRODUCER * pprod, TUNE_REQUEST_STATE current_state)
{
    XCGetLock();
    pprod->current_service.tune_request_state = current_state;
    XCFreeLock();
}

/*******************************************************************************
 *
 *  Function Name : SetHardwareState
 *  Description      : Sets the tune request state of current service in the producer
 *
 *  Parameters     : XC_FRONTEND_PRODUCER * : pointer to frontend producer
 *                          HARDWARE_STATE  : hardware  state
 *  Returns          : None
 *
 ******************************************************************************/

static void SetHardwareState(XC_FRONTEND_PRODUCER * pprod, HARDWARE_STATE current_state)
{
     XCGetLock();
     pprod->current_service.hardware_state = current_state;
     XCFreeLock();
}

/*******************************************************************************
 *
 *  Function Name : NotifyNewTransportStreamEvent
 *  Description      : Post an event to DBM_TASK
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                           ULONG : event
 *  Returns          : None
 *
 ******************************************************************************/
static void NotifyNewTransportStreamEvent(CORE_CONNECTION *pcc, ULONG event)
{
    XC_FRONTEND_PRODUCER * pprod=NULL;
    DBM_PL_NEW_TRANSPORT_STREAM new_ts;

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);


    new_ts.transport.transport_stream_id = pprod->current_service.transport_stream_id;
    new_ts.transport.original_network_id = pprod->current_service.original_network_id;
    new_ts.transport.valid = pprod->current_service.tsref_valid;
    new_ts.xconnection = pcc->xconnection;


       /* we don't call directly the OS function because we should check if this
            frontend is assigned to an active xconnection or to a pending one */
     XCSendEventFromProducer(pcc->xconnection,
                            &new_ts, sizeof(DBM_PL_NEW_TRANSPORT_STREAM),
                            DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                            event, 1, 0);
}


/*******************************************************************************
 *
 *  Function Name : NotifyNewTransportStreamEvent_IPMulticast used in IPTV
 *  Description      : Post an event to DBM_TASK
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                           ULONG : event
 *  Returns          : None
 *
 ******************************************************************************/
static void NotifyNewTransportStreamEvent_IPMulticast(CORE_CONNECTION *pcc, ULONG event)
{
    XC_FRONTEND_PRODUCER * pprod=NULL;
    DBM_PL_NEW_TRANSPORT_STREAM new_ts;

    /* CQ1291112 */
#ifdef CORE_CONFIG_TABLE_ARRAY
        TABLE_PARAM table_param;
#endif /* CORE_CONFIG_TABLE_ARRAY */

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);


    new_ts.transport.transport_stream_id = pprod->current_service.transport_stream_id;
    new_ts.transport.original_network_id = pprod->current_service.original_network_id;
    new_ts.transport.valid = pprod->current_service.tsref_valid;
    new_ts.xconnection = pcc->xconnection;

    /* CQ1291112 */
#ifdef CORE_CONFIG_TABLE_ARRAY
    memset(&table_param,0, sizeof(TABLE_PARAM));

    (void)FindTableArrayOnIPFrontend(pcc, &table_param);
    /* update in the producer, so that it can be used for sharing Xconnection */
    pprod->prod.table_param.table_array_ptr = table_param.table_array_ptr;
    pprod->prod.table_param.table_array_size = table_param.table_array_size;

    /* ulive01465851*/
    UpdateNewTs(&new_ts,&table_param);
#endif

       /* we don't call directly the OS function because we should check if this
            frontend is assigned to an active xconnection or to a pending one */
     XCSendEventFromProducer(pcc->xconnection,
                            &new_ts, sizeof(DBM_PL_NEW_TRANSPORT_STREAM),
                            DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                            event, 1, 0);
}

/*******************************************************************************
 *
 *  Function Name : NotifyNewTransportStreamEvent_NwfTS used in TS playback
 *  Description      : Post an event to DBM_TASK
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                           ULONG : event
 *  Returns          : None
 *
 ******************************************************************************/
static void NotifyNewTransportStreamEvent_NwfTS(CORE_CONNECTION *pcc, ULONG event)
{
    XC_FRONTEND_PRODUCER * pprod=NULL;
    DBM_PL_NEW_TRANSPORT_STREAM new_ts;

    /* CQ1291112 */
#ifdef CORE_CONFIG_TABLE_ARRAY
        TABLE_PARAM table_param;
#endif /* CORE_CONFIG_TABLE_ARRAY */

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);


    new_ts.transport.transport_stream_id = pprod->current_service.transport_stream_id;
    new_ts.transport.original_network_id = pprod->current_service.original_network_id;
    new_ts.transport.valid = pprod->current_service.tsref_valid;
    new_ts.xconnection = pcc->xconnection;

    /* ulive01465851, TS playback with config table array support*/
#ifdef CORE_CONFIG_TABLE_ARRAY
    memset(&table_param,0, sizeof(TABLE_PARAM));
    (void)FindTableArrayOnMemoryFrontendForTS(&table_param);
    pprod->prod.table_param.table_array_ptr = table_param.table_array_ptr;
    pprod->prod.table_param.table_array_size = table_param.table_array_size;

    UpdateNewTs(&new_ts,&table_param);
#endif

       /* we don't call directly the OS function because we should check if this
            frontend is assigned to an active xconnection or to a pending one */
     XCSendEventFromProducer(pcc->xconnection,
                            &new_ts, sizeof(DBM_PL_NEW_TRANSPORT_STREAM),
                            DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                            event, 1, 0);
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamIPFrontend_Dummy
 *  Description      : NewTransportStream for IPFrontend for dummy Playback
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                          DELIVERY_DESC * : pointer to delivery descriptor
 *  Returns          : tuning_status
 *
 ******************************************************************************/
STATUS NewTransportStreamIPFrontend_Dummy (CORE_CONNECTION *pcc,DELIVERY_DESC *delivery)
{
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamIPFrontend_Multicast
 *  Description      : NewTransportStream for IPFrontend for Multicast Playback
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                          DELIVERY_DESC * : pointer to delivery descriptor
 *  Returns          : tuning_status
 *
 ******************************************************************************/
STATUS NewTransportStreamIPFrontend_Multicast (CORE_CONNECTION *pcc,DELIVERY_DESC *delivery)
{
    STATUS status = NOT_OK;
    XC_FRONTEND_PRODUCER *pprod = NULL;

    pprod = (XC_FRONTEND_PRODUCER *)pcc->pprod;

    SetTuneRequestState(pprod,TUNE_REQUEST_NOT_MADE);

    if(TRUE == StepScan_IsSearchStarted())
    {
        /* CQ966435: TC faced an issue with not locked event received twice within
         *      two secs. Hence, the active timer of previous TP would be
         *      considered as the timer for the current TP and scan would not proceed.
         *      Hence, clearing the timer of previous TP while new TP is tuned to.*/
         Stepscan_ClearTimer();
        /* CQ902200 - Since new TP is requested to be tuned to -
         *            Reset the hardware state to awaiting signal lock. */
        Stepscan_SetHardwareState(HS_AWAITING_SIGNAL_LOCK);
    }

    status = RequestIPLock(pcc, delivery);

    if (OK == status)
    {
        SetInternalStates(pcc);

        /* CQ1291112 */
        NotifyNewTransportStreamEvent_IPMulticast(pcc, DBM_EV_NEW_TRANSPORT_STREAM);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamIPFrontend_UDP
 *  Description      : NewTransportStream for IPFrontend for IP VOD Playback
 *
 *  Parameters     : CORE_CONNECTION * : pointer to core connection
 *                          DELIVERY_DESC * : pointer to delivery descriptor
 *  Returns          : tuning_status
 *
 ******************************************************************************/
STATUS NewTransportStreamIPFrontend_UDP (CORE_CONNECTION *pcc,DELIVERY_DESC *delivery)
{
    STATUS status = NOT_OK;
    XC_FRONTEND_PRODUCER *pprod = NULL;

    pprod = (XC_FRONTEND_PRODUCER *)pcc->pprod;

    SetTuneRequestState(pprod,TUNE_REQUEST_NOT_MADE);

    status = RequestIPLock(pcc, delivery);

    if (OK == status)
    {
        SetInternalStates(pcc);

        NotifyNewTransportStreamEvent(pcc, DBM_EV_NEW_TRANSPORT_STREAM);
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : UpdateIPTVConfigTableArray
 *  Description      :
 *
 *  Parameters     : TABLE_PARAM * : table_param
 *  Returns          : None
 *
 ******************************************************************************/
void UpdateIPTVConfigTableArray(TABLE_PARAM *table_param)
{
    STATUS status = ERROR;

#ifdef CORE_CONFIG_TABLE_ARRAY
    memset(table_param,0, sizeof(TABLE_PARAM));
    if(TRUE == StepScan_IsSearchStarted())
    {
        GetStepScanTableArray(table_param);
        status = OK;
    }
    else
    {
    status = CLIENT_GetIptvCommonTableList(&table_param->table_array_ptr, &table_param->table_array_size);
    }
#endif
    if(OK != status)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateIPTVConfigTableArray", "CLIENT_GetIptvCommonTableList failed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateTSConfigTableArray
 *  Description      :
 *
 *  Parameters     : TABLE_PARAM * : table_param
 *  Returns          : None
 *
 ******************************************************************************/

void UpdateTSConfigTableArray(TABLE_PARAM *table_param)
{
#ifdef CORE_CONFIG_TABLE_ARRAY
    table_param->table_array_ptr = NULL;
    table_param->table_array_size = 0;
#endif
}

/*******************************************************************************
 *
 *  Function Name : UpdateNewTs
 *  Description      :
 *
 *  Parameters     : DBM_PL_NEW_TS_STATUS *new_ts
 *                 TABLE_PARAM * : table_param
 *  Returns          : None
 *
 ******************************************************************************/

void UpdateNewTs(DBM_PL_NEW_TRANSPORT_STREAM *new_ts,TABLE_PARAM *table_param)
{
#ifdef CORE_CONFIG_TABLE_ARRAY
    new_ts->table_param.table_array_ptr = table_param->table_array_ptr;
    new_ts->table_param.table_array_size = table_param->table_array_size;
    new_ts->deschedule_required = FALSE;

    if( (FALSE == new_ts->transport.valid) || (TRUE == EitscScan_IsRunning()))
    {
        new_ts->deschedule_required = TRUE;
    }
#endif
}

/*******************************************************************************
 *
 *  Function Name : EnterSignalNotLocked
 *  Description   : called after getting Frontend not locked notification
 *
 *  Parameters    : CORE_CONNECTION * : Pointer to Core Connection structure
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void EnterSignalNotLocked(CORE_CONNECTION *pcc)
{
    DBM_PL_NEW_TS_STATUS new_ts_status;
    BOOLEAN notify_no_signal_lock = TRUE;

    /* EITHER */
    /* 2 seconds have elapsed since issue of HDIRequestSatLock without achieving a stable lock, */
    /* OR */
    /* front end has gone from a stable lock to a not locked state */
    /* A stable lock is defined as signal lock having been achieved for a minimum of 100ms */

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnterSignalNotLocked", "TUNE_DBG - Signal Not Locked Tuner ID %d status %d", pcc->pprod->prod_device.dev_no , pcc->service_state.status));

    /* This function will inform CoreDiag of the tuner state change */
    NotifyTunerStateChanged (pcc->pprod->selected_fe, pcc->pprod->prod_device.dev_no, TUNER_NOT_LOCKED);

    switch(pcc->service_state.status)
    {
        case SS_STARTUP:
        case SS_NO_SIGNAL_LOCK:
                    notify_no_signal_lock = FALSE;
                    break;                /* do nothing */

        case SS_AWAITING_SIGNAL_LOCK:    /* 2 seconds have elapsed in this state */
                    EnterNoSignalLock(pcc);
                    break;

        case SS_NO_SERVICE_SELECTED:            /* we have lost signal lock */
        case SS_AWAITING_SERVICE_INFORMATION:
        case SS_SERVICE_UNAVAILABLE:
        case SS_SERVICE_RUNNING:
                    ReturnNoSignalLock(pcc);
                    break;
        case SS_DELIVERY_NOT_FOUND_IN_NIT:
            /* CQ780842: Handle this case by sending appropriate ts_status to DBM. */
                    new_ts_status.ts_status = TRANSPORT_STREAM_INACTIVE;
                    new_ts_status.xconnection = pcc->xconnection;

                    XCSendEventFromProducer(
                        pcc->xconnection,
                        &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
                        DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                        DBM_EV_NEW_TS_STATUS, 1, 0);
                    break;
        default:
                    break;
    }

    /* CR2245751 */
#ifdef ENABLE_MEDIA_GATEWAY
    if((pcc->conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) &&
       (notify_no_signal_lock == TRUE))
    {
        SendSignalStatusToClientVerticalDevice(pcc->xconnection, HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED);

    }
#endif

#ifdef ENABLE_MHSI_SUPPORT
    /* Suspend MHSI on signal not locked */
    SVM_MHSI_HandleSignalStatus(pcc->xconnection, SVM_MHSI_SIGNAL_STATUS_SIGNAL_NOT_LOCKED);
#endif

#ifdef ENABLE_MHC_SDLM_CLIENT
    /* Suspend SDLM on signal not locked */
    SVM_SDLM_HandleSignalStatus(pcc->xconnection, SVM_SDLM_SIGNAL_STATUS_SIGNAL_NOT_LOCKED);
#endif /* ENABLE_MHC_SDLM_CLIENT */

#ifdef ENABLE_ENC_SUPPORT
    /* Suspend ENC on signal not locked */
    SVM_ENC_HandleSignalStatus(pcc->xconnection, SVM_ENC_SIGNAL_STATUS_NOT_LOCKED);
#endif
#ifdef ENABLE_FEATURE_IBSI_RMD
    SVM_RMD_HandleSignalStatus(pcc->xconnection, SVM_RMD_SIGNAL_STATUS_NOT_LOCKED);
#endif
}

/*******************************************************************************
 *
 *  Function Name : EnterNoSignalLock
 *  Description   : called from EnterSignalNotLocked to update the service status
 *
 *  Parameters    : CORE_CONNECTION * : Pointer to Core Connection structure
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void EnterNoSignalLock(CORE_CONNECTION *pcc)
{
    /* RATE_PARAMS alternative_rate; */

    /* failed to gain lock within 2 seconds of HDIRequestSatLock call */
    /* CQ902200 - Updation of hardware state is moved to handler functions of
     *            HDI_EV_*_NOT_LOCKED events.*/

    UpdateServiceStatus(pcc);
}


/*******************************************************************************
 *
 *  Function Name : EnterSignalLocked
 *  Description   : called after getting Frontend  locked notification
 *
 *  Parameters    : CORE_CONNECTION * : Pointer to Core Connection structure
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void EnterSignalLocked(CORE_CONNECTION *pcc)
{
    DBM_PL_NEW_TS_STATUS new_ts_status;
    XCONNTYPE xconn_type;
#ifdef ENABLE_NWFILE_PLAYBACK
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;
#endif /* ENABLE_NWFILE_PLAYBACK */

    /* CQ902200 - Updation of hardware state is moved to handler functions of
     *            HDI_EV_*_LOCKED events.*/

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnterSignalLocked", "TUNE_DBG - Signal Locked Tuner ID %d", pcc->pprod->prod_device.dev_no ));
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 11", "Signal locked for xconn %u", pcc->xconnection));

     /* This function will inform CoreDiag of the tuner state change */
    NotifyTunerStateChanged (pcc->pprod->selected_fe, pcc->pprod->prod_device.dev_no,TUNER_LOCKED);

    /* state has changed so update Service Status */
    UpdateServiceStatus(pcc);

     /* CR2245751 */
#ifdef ENABLE_MEDIA_GATEWAY
    if (XCONNTYPE_LIVE_TO_VERTICAL_DEVICE == pcc->conn_type)
    {
        SendSignalStatusToClientVerticalDevice(pcc->xconnection, HNSM_MGW_STATUS_SIGNAL_LOCKED);
    }
#endif

    /* send event to db manager */

    new_ts_status.ts_status = TRANSPORT_STREAM_ACTIVE;
    new_ts_status.xconnection = pcc->xconnection;


#ifdef ENABLE_NWFILE_PLAYBACK
    (void)XCGetNwProducerSubType(pcc, &nw_prod_sub_type);
    /* In case of ABR we do not schedule any subtable, hence do
       not post DBM_EV_NEW_TS_STATUS to DBMAN */
    if((nw_prod_sub_type != HTTP_ABR_PLAYBACK) && (nw_prod_sub_type != HTTP_ABR_VOD_PLAYBACK))
#endif /* ENABLE_NWFILE_PLAYBACK */
    {
        XCSendEventFromProducer(
            pcc->xconnection,
            &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
            DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
            DBM_EV_NEW_TS_STATUS, 1, 0);
    }

    (void)XCGetXconnType(pcc->xconnection,&xconn_type);

    /* Not to call XCFrontendSelectService for xconn type XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE
     * as it disables and enables the service which is not required */

    if ((pcc->state > XC_PENDING) && ((xconn_type != XCONNTYPE_NULL_CONSUMER) && (xconn_type != XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)))
    {
/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
    /*
     * For the better channel change performance enabled PMT caching in DAI ON build
     * XCFrontendSelectService called as part of xconnection creation, again called from here
     * after signal is locked. but when PMT cache support is available PMT notification sent immediately
     * after first select service call. Component will be started with cached pid. Calling second
     * select service from here will stop and start component again. As per understanding select
     * should be called once we signal locked state. But to get better performance we are keeping
     * first select service alone as part of xconnection create i.e before signal locked.
     */
#ifdef ENABLE_PMT_CACHING_SUPPORT
        if( pcc->config_service_requested == XTRUE)
        {
            pcc->config_service_requested = XFALSE;
        }
        else
#endif /* ENABLE_PMT_CACHING_SUPPORT */
        {
            XCFrontendSelectService(pcc);
        }
/* END_IRIS_LIVE_PMT_CACHE */
    }

    if (xconn_type == XCONNTYPE_NULL_CONSUMER)
    {
        CONSUMER_CLASS *cons_class;

        /* Change xconnection to ESTABLISHED (to send Connected notification) */
        /* We have to simulate the PMT arrival. It doesn't affect because a
        null-consumer doesn't have to program PIDs of elementary streams, it
        is used just for PSI-SI tables */
        if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type,
                                     &cons_class))
        {
            cons_class->cons_notify_new_pmt(pcc->pcons);
        }
    }

#ifdef ENABLE_MHSI_SUPPORT
    /* We are resuming MHSI on signal lock */
    SVM_MHSI_HandleSignalStatus(pcc->xconnection, SVM_MHSI_SIGNAL_STATUS_SIGNAL_LOCKED);
#endif

#ifdef ENABLE_MHC_SDLM_CLIENT
    SVM_SDLM_HandleSignalStatus(pcc->xconnection, SVM_SDLM_SIGNAL_STATUS_SIGNAL_LOCKED);
#endif /* ENABLE_MHC_SDLM_CLIENT */

#ifdef ENABLE_ENC_SUPPORT
    /* Suspend ENC on signal not locked */
    SVM_ENC_HandleSignalStatus(pcc->xconnection, SVM_ENC_SIGNAL_STATUS_LOCKED);
#endif
#ifdef ENABLE_FEATURE_IBSI_RMD
    SVM_RMD_HandleSignalStatus(pcc->xconnection, SVM_RMD_SIGNAL_STATUS_LOCKED);
#endif
}



static void ReturnNoSignalLock(CORE_CONNECTION *pcc)
{
    /* we have lost a stable signal lock */

    DBM_PL_NEW_TS_STATUS new_ts_status;
    SERVICE_REF current_service;
    DELIVERY_DESC new_delivery;
    XC_FRONTEND_PRODUCER * pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

       /* sending event to db manager informing of loss of sat front end lock */

    new_ts_status.ts_status = TRANSPORT_STREAM_INACTIVE;
    new_ts_status.xconnection = pcc->xconnection;

    XCSendEventFromProducer(
        pcc->xconnection,
        &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
        DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
        DBM_EV_NEW_TS_STATUS, 1, 0);

    EnterNoSignalLock(pcc);  /* will place hardware state machine in SIGNAL_NOT_LOCKED state */

    /* Check to see if the Delivery Descriptor being used by Service Monitor */
    /* has not been changed in the NIT */

    /* Attempt to get the latest version of the delivery descriptor if possible */
    /* and if it is different to the one in use, update the one in use and switch */
    /* transport streams */

    GetCurrentServiceRef(pcc, &current_service);
    GetCurrentServiceId(pcc, &current_service.service_id);

    if (current_service.service_id != INVALID_SERVICE)
    {
        /* set the delivery tag dependent on the front end supported */
        new_delivery.tag = pprod->current_service.delivery.tag;


        if (LookupDeliveryDescriptor(&current_service, &new_delivery) == OK)
        {
            /*CQ1504348 - Unable to watch the AV for NSS satellite services while tuning from Thaicom C band satellite services */
            if(((GetTunerLoopThroughStatus() == TRUE)
                &&(DeliveryEquivalent(&pprod->current_service.delivery, &new_delivery) == FALSE))
            /* check if delivery is the same */
#ifndef THIRD_PARTY_SERVICES
                ||(DeliveryEquivalent(&pprod->current_service.delivery, &new_delivery) == FALSE)
#endif /* !THIRD_PARTY_SERVICES */
              )
               {
                   /* Re-tuning Transport streams */
                   NewTransportStream(pcc, &new_delivery,
                                      pprod->current_service.transport_stream_id,
                                   pprod->current_service.original_network_id,
                                   pprod->current_service.tsref_valid);
            }
        }
    }
}


void EnquireCurrentHardwareControlState(CORE_CONNECTION *pcc,
    HARDWARE_STATE *current_hardware_state)
{
    *current_hardware_state = ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state;
}


ULONG ConvertBCD(ULONG BCD_value)
{
    ULONG accumulator = 0;
    ULONG pow_10 = 1;    /* first power of ten */

    while (BCD_value > 0)
    {
        accumulator += (BCD_value & 0xF) * pow_10;
        BCD_value >>= 4; /* next nibble */
        pow_10 *= 10;    /* next power of ten */
    }

    /* return calculated result */
    return(accumulator);
}


BOOLEAN DeliveryEquivalent(DELIVERY_DESC *delivery_a, DELIVERY_DESC *delivery_b)
{
    BOOLEAN equiv = FALSE;

    switch (delivery_a->tag)
    {
    case DT_SAT_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.satellite.frequency       == delivery_b->network.satellite.frequency) &&
            (delivery_a->network.satellite.symbol_rate     == delivery_b->network.satellite.symbol_rate) &&
            (delivery_a->network.satellite.orbital_position == delivery_b->network.satellite.orbital_position) &&
            (delivery_a->network.satellite.modulation      == delivery_b->network.satellite.modulation) &&
            (delivery_a->network.satellite.FEC_inner       == delivery_b->network.satellite.FEC_inner) &&
            (delivery_a->network.satellite.west_east_flag  == delivery_b->network.satellite.west_east_flag) &&
            (delivery_a->network.satellite.polarisation    == delivery_b->network.satellite.polarisation)  )
        {
            equiv = TRUE;
        }
        break;

    case DT_CABLE_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.cable.frequency       == delivery_b->network.cable.frequency) &&
            (delivery_a->network.cable.symbol_rate     == delivery_b->network.cable.symbol_rate) &&
            (delivery_a->network.cable.modulation      == delivery_b->network.cable.modulation) &&
            (delivery_a->network.cable.FEC_inner       == delivery_b->network.cable.FEC_inner) &&
            (delivery_a->network.cable.FEC_outer       == delivery_b->network.cable.FEC_outer)
            )
        {
            equiv = TRUE;
        }
        break;

    case DT_IP_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.ip.port == delivery_b->network.ip.port) &&
            (delivery_a->network.ip.stream_type == delivery_b->network.ip.stream_type)&&
            (delivery_a->network.ip.address_type == delivery_b->network.ip.address_type))
        {
                  if(ADDRESS_TYPE_IP_ADDRESS == delivery_a->network.ip.address_type)
                  {
                    if(delivery_a->network.ip.address.ip_address.type == delivery_b->network.ip.address.ip_address.type)
                    {
                       if(IPV4_ADDRESS_TYPE == delivery_a->network.ip.address.ip_address.type)
                       {
                           if(delivery_a->network.ip.address.ip_address.address.IPv4_Address == delivery_b->network.ip.address.ip_address.address.IPv4_Address)
                           {
                              XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DeliveryEquivalent", "TRUE"));
                              equiv = TRUE;
                           }
                       }
                       else
                       {
                           XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"DeliveryEquivalent", "ERROR IP-Address type Not Supported"));
                       }
                    }
                  }
                  else if((ADDRESS_TYPE_DOMAIN_NAME == delivery_a->network.ip.address_type)&&
                      (!strcmp((char *)delivery_a->network.ip.address.host_name,(char *)delivery_b->network.ip.address.host_name) ))
                  {
                      equiv = TRUE;
                  }
        }
        break;

#ifndef ENABLE_ISDBTb_SUPPORT
    case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.t2_terrestrial.frequency          == delivery_b->network.t2_terrestrial.frequency) &&
            (delivery_a->network.t2_terrestrial.bandwidth          == delivery_b->network.t2_terrestrial.bandwidth) &&
            (delivery_a->network.t2_terrestrial.plp_id             == delivery_b->network.t2_terrestrial.plp_id) &&
            (delivery_a->network.t2_terrestrial.siso_miso          == delivery_b->network.t2_terrestrial.siso_miso) &&
            (delivery_a->network.t2_terrestrial.guard_interval     == delivery_b->network.t2_terrestrial.guard_interval) &&
            (delivery_a->network.t2_terrestrial.transmission_mode  == delivery_b->network.t2_terrestrial.transmission_mode) &&
            (delivery_a->network.t2_terrestrial.other_frequency_flag  == delivery_b->network.t2_terrestrial.other_frequency_flag))
        {
            equiv = TRUE;
        }
        break;

    case DT_TERRESTRIAL_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.terrestrial.frequency          == delivery_b->network.terrestrial.frequency) &&
            (delivery_a->network.terrestrial.bandwidth          == delivery_b->network.terrestrial.bandwidth) &&
            (delivery_a->network.terrestrial.hierarchy_info     == delivery_b->network.terrestrial.hierarchy_info) &&
            (delivery_a->network.terrestrial.code_rate_lo       == delivery_b->network.terrestrial.code_rate_lo) &&
            (delivery_a->network.terrestrial.code_rate_hi       == delivery_b->network.terrestrial.code_rate_hi) &&
            (delivery_a->network.terrestrial.constellation      == delivery_b->network.terrestrial.constellation) &&
            (delivery_a->network.terrestrial.guard_interval     == delivery_b->network.terrestrial.guard_interval) &&
            (delivery_a->network.terrestrial.transmission_mode  == delivery_b->network.terrestrial.transmission_mode)  )
        {
            equiv = TRUE;
        }
        break;

#else
    case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
        if ((delivery_a->tag == delivery_b->tag) &&
            (delivery_a->network.isdb_tb_delivery.frequency            == delivery_b->network.isdb_tb_delivery.frequency) &&
            (delivery_a->network.isdb_tb_delivery.area_code            == delivery_b->network.isdb_tb_delivery.area_code) &&
            (delivery_a->network.isdb_tb_delivery.guard_interval       == delivery_b->network.isdb_tb_delivery.guard_interval) &&
            (delivery_a->network.isdb_tb_delivery.transmission_mode    == delivery_b->network.isdb_tb_delivery.transmission_mode))
        {
            equiv = TRUE;
        }
        break;
#endif /* !ENABLE_ISDBTb_SUPPORT */

    case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
        if((delivery_a->tag == delivery_b->tag) &&
           (delivery_a->network.atsc_terrestrial_delivery.frequency == delivery_b->network.atsc_terrestrial_delivery.frequency) &&
           (delivery_a->network.atsc_terrestrial_delivery.modulation == delivery_b->network.atsc_terrestrial_delivery.modulation))
        {
            equiv = TRUE;
        }
        break;

    default:
        break;

    }

    return (equiv);
}


/****************************************************************************
 *
 *  Function Name : SendDiseqcCommand
 *  Description   : To Send DiSEqC command
 *
 *  Parameters    : In - Tuner ID, LNB Selected, Band Selection, Polarisation
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  INVALID_PARAMETER
 *
 ******************************************************************************/
HDI_STATUS SendDiseqcCommand(DEVICE_NO tuner_id,
                                ULONG selected_lnb,
                                BOOLEAN activate22KHztone,
                                UBYTE polarisation)

{
#ifdef PORT_GROUP_COMMAND_USED
    UBYTE   diseqc_cmd[4] = {0xE0,0x10,0x38,0xF0};
#else
    UBYTE   diseqc_cmd[3] = {0xE0,0x10};
#endif
    UBYTE       diseqc_databyte;
    UBYTE       prev_diseqc_databyte;
    HDI_STATUS  hdi_status = OK;

    /* frame & keep backup of LNB cfg byte */
    (void)FrameDiseqc10SwitchCmdDataByte(
            &diseqc_databyte,
            polarisation,
            activate22KHztone,
            selected_lnb);

    prev_diseqc_databyte = GetDiseqcDataByteByProd(tuner_id);

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendDiseqcCommand", "TUNE_DBG DISEQC - Selected Port %d Cur DiSEqC Cmd %d Pre DiSEqC cmd %d Tuner ID %d",
                        selected_lnb,
                        diseqc_databyte,
                        prev_diseqc_databyte,
                        tuner_id));

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]SendDiseqcCommand", "TUNE_DBG DISEQC - Selected Port %d Cur DiSEqC Cmd %d Pre    DiSEqC cmd %d Tuner ID %d",
                        selected_lnb,
                        diseqc_databyte,
                        prev_diseqc_databyte,
                        tuner_id));

    /* CQ 772072 - Diseq command to be sent on every channel change */
#ifndef ENABLE_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG
    if (diseqc_databyte != prev_diseqc_databyte)
#endif /* !ENABLE_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG */
    {
        SetDiseqcDataByteForProd(tuner_id, diseqc_databyte);

#ifdef PORT_GROUP_COMMAND_USED
        diseqc_cmd[3] = diseqc_databyte;

        hdi_status = HDISendDiseqcCommandXt(tuner_id, 4, diseqc_cmd, NULL);
#else
        /* sending DiSEqC switch port selection command */
        switch (selected_lnb)
        {
            case SELECT_LNB_A:
            case SELECT_LNB_B:
            {
                diseqc_cmd[2] = 0x23;
                HDISendDiseqcCommandXt(tuner_id, 3, diseqc_cmd, NULL);

                if((ULONG)selected_lnb & 0x01)
                {
                    diseqc_cmd[2] = 0x26;
                }
                else
                {
                    diseqc_cmd[2] = 0x22;
                }
                HDISendDiseqcCommandXt(tuner_id, 3, diseqc_cmd, NULL);
            }
            break;

            case SELECT_LNB_C:
            case SELECT_LNB_D:
            {
                diseqc_cmd[2] = 0x27;
                HDISendDiseqcCommandXt(tuner_id, 3, diseqc_cmd, NULL);

                if((ULONG)selected_lnb & 0x01)
                {
                    diseqc_cmd[2] = 0x26;
                }
                else
                {
                    diseqc_cmd[2] = 0x22;
                }
                HDISendDiseqcCommandXt(tuner_id, 3, diseqc_cmd, NULL);
            }
            break;
        }

        if((polarisation == DVB_POLARISATION_H) || (polarisation == DVB_POLARISATION_CL))
        {
            diseqc_cmd[2] = 0x25;
        }
        else
        {
            diseqc_cmd[2] = 0x21;
        }

        hdi_status = HDISendDiseqcCommandXt(tuner_id, 3, diseqc_cmd, NULL);

        if(hdi_status == OK)
        {
            if(activate22KHztone == TRUE)
            {
                diseqc_cmd[2] = 0x24;
            }
            else
            {
                diseqc_cmd[2] = 0x20;
            }

            hdi_status = HDISendDiseqcCommandXt(tuner_id, 3, diseqc_cmd, NULL);
        }
#endif
    }

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]SendDiseqcCommand", "return status=%d", hdi_status));

    return hdi_status;
}


#ifdef ENABLE_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG
/*******************************************************************************
 *
 *  Function Name : ResendDiseqcCommand
 *  Description   : Is called to send diseqc commands on every channel change
 *                  CQ 772072 - Diseq command to be sent on every channel change
 *
 *  Parameters    : [IN] XC_FRONTEND_PRODUCER *pprod,
 *                  [IN] DELIVERY_DESC *delivery
 *  Changes       :
 *  Returns       : OK on success
 *                  NOT_OK on failure
 *
 ******************************************************************************/
HDI_STATUS ResendDiseqcCommand(XC_FRONTEND_PRODUCER *pprod, DELIVERY_DESC *delivery)
{
    HDI_STATUS hdi_status = NOT_OK;
    LNB_PARAMS_EX lnb_config = {0};
    DEVICE_NO tuner_id = 0;
    ULONG switch_point;
    ULONG signal_frequency = 0;
    ULONG min_frequency = 0;
    ULONG max_frequency = 0;
    BOOLEAN activate22KHztone;
    ULONG selected_lnb;
    UBYTE polarisation;
    UBYTE lnb_no;

#ifdef ENABLE_SATCR_SUPPORT
    if(GetDiSEqCSwitchMode() != SWITCH_MODE_SATCR)
#endif /* ENABLE_SATCR_SUPPORT */
    {
        tuner_id = pprod->prod.prod_device.dev_no;
        lnb_no = GetLNBNoByProd(tuner_id);
        if(OK == (hdi_status = GetLNBParams(tuner_id, &lnb_config, delivery)))
        {
            if (multiple_lnb_support)
            {
                selected_lnb = lnb_params_ex[lnb_no].diseqc_port_mapped;

                if ((ULONG)SELECT_LNB_NONE != selected_lnb)
                {
                    /* convert delivery descriptor frequency in BCD into binary/decimal */
                    /* Note: frequency is 32 bit BCD with decimal point after 3rd digit (GHz) */
                    /* in order to store frequency in KHz, we need to /100,000 x 1,000,000 which equates to x10 */
                    signal_frequency = (ConvertBCD(delivery->network.satellite.frequency) * 10);

                    (void)GetRfRange((ULONG)pprod->prod.selected_fe, tuner_id, &min_frequency, &max_frequency);
                    switch_point = CalculateSwitchPoint(min_frequency, signal_frequency, &lnb_config);

                    if (signal_frequency >= switch_point)
                    {
                        /* KHz frequency of LNB local oscillator */
                        activate22KHztone = GetLnb22KHzToneAppPreference();
                    }
                    else
                    {
                        activate22KHztone = FALSE;
                    }

                    polarisation = delivery->network.satellite.polarisation;

                    /* setting diseqc commands for low/high band and HORIZONTAL/VERTICAL polarisation */
                    hdi_status = SendDiseqcCommand ( tuner_id,
                                        selected_lnb,
                                        activate22KHztone,
                                        polarisation);
                }
                else
                {
                    hdi_status = NOT_OK;
                }
            }
            else
            {
                hdi_status = NOT_OK;
            }
        }
    }

    return hdi_status;
}
#endif /* ENABLE_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG */


#ifdef ENABLE_SATCR_SUPPORT
/****************************************************************************
 *
 *  Function Name : SetSatCRUserBandInfo
 *  Description   : To set user band and user band frequency and satcr number for a tuner
 *                  In case of multiple satcr devices, we will set the user band and frequency
 *                  of Tuner 0 corresponding to satcr device which is connected to home satellite.
 *                  This can be determined by the network_id.
 *
 *  Arguments In  : Tuner Device ID, User Band amd User Band Frequency.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  FEATURE_NOT_SUPPORTED
 *                  FEATURE_NOT_IMPLEMENTED
 *                  HARDWARE_RESTRICTION
 *                  PARAMETER_ERROR
 *                  HDI_USER_BAND_INFO_NOT_SET
 *
 ******************************************************************************/
STATUS SetSatCRUserBandInfo(SATCR_USERBAND_INFO *satcr_ub_info, USHORT network_id)
{
    DLD_PL_NEW_SATCR_PARAMS dld_new_satcr_params;
    SATCR_PL_USER_BAND_INFO ub_info = {0};
    SATCR_PL_SYNC_RETURN  ret_pl = {NOT_OK};
    ULONG  ret_ev = 0;
    STATUS post_status = NOT_OK;
    STATUS status = OK;

    ub_info.tuner_device_id = satcr_ub_info->tuner_device_id;
    ub_info.user_band       = satcr_ub_info->user_band;
    ub_info.user_band_freq  = satcr_ub_info->user_band_freq;
    ub_info.satcr_no = satcr_ub_info->satcr_no;
    network_id = network_id; /* pclint */
    post_status = OSQEasyPostSyncTimeout(&ub_info,
                        sizeof(SATCR_PL_USER_BAND_INFO),
                        SATCR_EV_QUEUE,
                        SVM_TASK,
                        SATCR_TASK,
                        SATCR_EV_SET_USER_BAND_INFO,
                        &ret_ev,
                        (void *)&ret_pl,
                        sizeof(ret_pl),
                        OS_NO_TIMEOUT);

    TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetSatCRUserBandInfo","OSQEasyPostSyncTimeout return status %d", post_status));
    status = ret_pl.status;
    /* Update tuner 0 SatCR user band info in FDCA when the switch mode is SatCR */


    if ((satcr_ub_info->tuner_device_id == 0) && (status == OK)
#ifdef FEATURE_DUAL_SATCR
        && (IsHomeNetwork(network_id)) && (RF_PORT_0 == satcr_ub_info->satcr_no)
#endif
        )
    {
        if((GetDiSEqCSwitchMode() == SWITCH_MODE_SATCR)
            || (GetDiSEqCSwitchMode() == SWITCH_MODE_EN50607))
        {
            dld_new_satcr_params.user_band = satcr_ub_info->user_band;
            dld_new_satcr_params.user_band_freq = DecimalToBCD((satcr_ub_info->user_band_freq)/LOADER_SATCR_USER_BAND_FREQ_MULTIPLICATION_FACTOR);

            /* Notify FDLD support task that SatCR parameters has changed */
            OSQEasyPost((void *)&dld_new_satcr_params, sizeof(DLD_PL_NEW_SATCR_PARAMS),
                        DLD_EV_QUEUE, APP_TASK, DLD_TASK, DLD_EV_NEW_SATCR_PARAMS);
        }
        else
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetSatCRUserBandInfo", "TUNE_DBG SATCR - User Band Info Not Set in FDCA, because switch mode is Non-SATCR" ));
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"SetSatCRUserBandInfo", "exit ret stat %d", status));
    return (status);
}

/****************************************************************************
 *
 *  Function Name : GetAttachedSatcrNo
 *  Description   : In case of multiple satcr's , get the satcr device number
 *                  connected to the tuner.
 *
 *  Arguments In  : Payload contains LNB number and LNB config
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  INVALID_PARAMETER
 *
 ******************************************************************************/
static UBYTE GetAttachedSatcrNo(DEVICE_NO dev_no)
{
    UBYTE satcr_num = 0;

#if (defined FEATURE_DUAL_SATCR) || ( defined COEXIST_SATCR4UB_AND_SATCR24UB)
    UBYTE lnb_no =0;

    if(multiple_lnb_support)
    {
        lnb_no = GetLNBNoByProd(dev_no);
        satcr_num = lnb_params_ex[lnb_no].diseqc_satcr_no;
    }
#endif
    return(satcr_num);
}

STATUS SetSatCRUserBandConfigType(ULONG ub_set_used)
{
    STATUS status = ILLEGAL_PARAMETER;
    SATCR_PL_UB_CONFIG_SET ub_set_info = {0};

    status = (OS_STATUS) OSQEasyPost((void *)&ub_set_info, sizeof(SATCR_PL_UB_CONFIG_SET),
                SATCR_EV_QUEUE, APP_TASK, SATCR_TASK, SATCR_EV_UB_CONFIG_SET);

    return status;

}
#endif /* ENABLE_SATCR_SUPPORT */


/****************************************************************************
 *
 *  Function Name : ActionSetLNBPower
 *  Description   : To set the LNB power
 *
 *  Arguments In  : Payload contains tuner id, lnb_power and polarisation_mode
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  NOT_OK if action fails
 *
 ******************************************************************************/

STATUS ActionSetLNBPower(void *payload)
{
    HDI_STATUS hdi_status = NOT_OK;
    STATUS status = NOT_OK;
    SVM_PL_LNB_POWER_CONFIG *lnb_ctrl_pld = (SVM_PL_LNB_POWER_CONFIG *)payload;
    DELIVERY_DESC delivery_descriptor = {0};
    LNB_PARAMS_EX lnb_config = {0};
    XCONNECTION xconnection = XCONNECTION_INVALID;
    CORE_CONNECTION *pcc;

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSetLNBPower",
                                            "Called by task=%03lu", CORE_GET_TASK_ID));

    xconnection = GetXconnByLnbNo(lnb_ctrl_pld->lnb_no);
    if (xconnection == INVALID_XCONNECTION)
    {
        API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSetLNBPower",\
                                "Failed to get associated tuner with LNB: %d",lnb_ctrl_pld->lnb_no));
        return status;
    }

    status = XCGetCoreConnection(xconnection, &pcc);
    if (status == OK)
    {
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetLNBPower",\
                                    "TUNE_DBG - Config LNB Power lnb_number %d Tuner_id:%d Polarisation mode:%d \
                                    requested lnb_power %d xconnection:%d",
                                    lnb_ctrl_pld->lnb_no,
                                    pcc->pprod->prod_device.dev_no,
                                    lnb_ctrl_pld->polarisation_mode,
                                    lnb_ctrl_pld->lnb_power,
                                    xconnection));
        /* Update the lnb_params_ex with Polarisation_mode */
        lnb_params_ex[lnb_ctrl_pld->lnb_no].polarisation_mode = lnb_ctrl_pld->polarisation_mode;
        if(lnb_ctrl_pld->lnb_power == TRUE)
        {
            status = XCGetDeliveryDesc(xconnection,&delivery_descriptor);
            if (status == OK)
            {
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetLNBPower","TUNE_DBG - polarisation: %d",
                                               delivery_descriptor.network.satellite.polarisation));
                /* Update the lnb_params_ex with Polarisation_mode */
                hdi_status = HDISelectLnbPolarisationControlXt(SATELLITE, pcc->pprod->prod_device.dev_no,
                                lnb_ctrl_pld->polarisation_mode);
                if (hdi_status == OK)
                {
                    /* HDI Call to set LNB Power to last Known Value */
                    hdi_status = HDISetLnbPolarisationXt(SATELLITE, pcc->pprod->prod_device.dev_no,
                                                            delivery_descriptor.network.satellite.polarisation);
                }
            }
        }
        else
        {
            /* HDI Call to set LNB Power OFF */
            hdi_status = HDISelectLnbPolarisationControlXt(SATELLITE, pcc->pprod->prod_device.dev_no,
                                    NO_POLARISATION_CONTROL);
        }
        /* Return status is based on hdi_status */
        if (hdi_status != OK)
        {
            TUNE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,"ActionSetLNBPower",\
                                            "TUNE_DBG - hdi_status failed hence returning NOT_OK"));
            status = NOT_OK;
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ActionSetLNBPower", "exit ret stat %d", status));
    return status;
}

/****************************************************************************
 *
 *  Function Name : ActionNewLnbConfigEx
 *  Description   : To set the LNB configuration
 *
 *  Arguments In  : Payload contains LNB number and LNB config
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  INVALID_PARAMETER
 *
 ******************************************************************************/
STATUS ActionNewLnbConfigEx(void *payload)
{
    SVM_PL_NEW_LNB_CONFIG_EX *svm_pl_lnb_config_ex = (SVM_PL_NEW_LNB_CONFIG_EX *)payload;
    LNB_CONFIG_EX   lnb_config_ex;
    XC_FRONTEND_PRODUCER *pprod;
    HDI_STATUS hdi_status = OK;
    int i,j;
    UBYTE lnb_number;
    BOOLEAN lnbcontrol = FALSE;
    UBYTE lnb_no;

    lnb_config_ex = svm_pl_lnb_config_ex->lnb_config_ex;
    multiple_lnb_support = TRUE;

    lnb_number = svm_pl_lnb_config_ex->lnb_number;

    if (lnb_number >= NUMBER_OF_LNBS_SUPPORTED)
    {
        return INVALID_PARAMETER;
    }
    lnb_params_ex[lnb_number].lo1                   = (ULONG)LNB_LOWER_FREQUENCY(lnb_config_ex.lo1, lnb_config_ex.lo2) * 1000;;
    lnb_params_ex[lnb_number].lo2                   = (ULONG)LNB_HIGHER_FREQUENCY(lnb_config_ex.lo1, lnb_config_ex.lo2) * 1000;
    lnb_params_ex[lnb_number].lo3                   = (ULONG)lnb_config_ex.lo3 * 1000;
    lnb_params_ex[lnb_number].lnb_type              = lnb_config_ex.lnb_type;
    lnb_params_ex[lnb_number].switch_point          = (ULONG)lnb_config_ex.sw_point * 1000;
    lnb_params_ex[lnb_number].inverts_spectrum      = lnb_config_ex.invert;
    lnb_params_ex[lnb_number].orbital_position      = lnb_config_ex.orbital_position;
    lnb_params_ex[lnb_number].west_east_flag        = lnb_config_ex.west_east_flag;
    lnb_params_ex[lnb_number].diseqc_port_mapped    = lnb_config_ex.diseqc_port_mapped;
    lnb_params_ex[lnb_number].polarisation_mode     = lnb_config_ex.polarisation_mode;
    lnb_params_ex[lnb_number].diseqc_satcr_no       = lnb_config_ex.diseqc_satcr_no;
    lnb_params_ex[lnb_number].lnb_22khz_tone        = lnb_config_ex.lnb_22khz_tone;

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewLnbConfigEx", "TUNE_DBG - Config LNB Ex lnb_number %d lnb lo1 %ld lo2 %ld lo3 %d lnb_type %ld sw %ld inv %d orb %d w_e %d DiSEqC Port %d diseqc_satcr_no %u lnb_22khz_tone %d",
                    lnb_number,
                    lnb_params_ex[lnb_number].lo1,
                    lnb_params_ex[lnb_number].lo2,
                    lnb_params_ex[lnb_number].lo3,
                    lnb_params_ex[lnb_number].lnb_type,
                    lnb_params_ex[lnb_number].switch_point,
                    lnb_params_ex[lnb_number].inverts_spectrum,
                    lnb_params_ex[lnb_number].orbital_position,
                    lnb_params_ex[lnb_number].west_east_flag,
                    lnb_params_ex[lnb_number].diseqc_port_mapped,
                    lnb_params_ex[lnb_number].diseqc_satcr_no,
                    lnb_params_ex[lnb_number].lnb_22khz_tone));

    /* Update FDCA LNB and DiSEqC info when Home Transponder LNB is changing */
    /* application not using orbital position and west east flag so always update lnb in FDCA */
    if(download_tp_orbital_position == ORBITAL_POSITION_NOT_USED_IN_LNB)
    {
        UpdateLNBAndDiseqcParamsInFDCA(&download_tp_delivery_desc);
    }
    else if(download_tp_orbital_position != ORBITAL_POSITION_INVALID)
    {
        if((lnb_config_ex.orbital_position == download_tp_orbital_position) &&
            (lnb_config_ex.west_east_flag == download_tp_west_east_flag))
        {
            UpdateLNBAndDiseqcParamsInFDCA(&download_tp_delivery_desc);
        }
    }

    for (i=0; i < CORE_MAX_NUM_RF_FE; i++)
    {
        pprod = &xc_rf_frontends[i];

        lnbcontrol = IsLNBPresent(xc_rf_frontends[i].prod.prod_device.dev_sub_type,i);

        lnb_no = GetLNBNoByProd(xc_rf_frontends[i].prod.prod_device.dev_no);
        /* if no lnb present do not call drivers */
        if (( lnbcontrol && ( lnb_number == lnb_no ) )
#ifdef ENABLE_USB_FRONTEND_SUPPORT   /*CQ 01121241*/
            && ((pprod->prod_dev_state == PROD_DEV_INT) ||(pprod->prod_dev_state == PROD_DEV_EXT_CONNECTED))
#endif
         )
        {
            /* Change polarisation mode used by HDI drivers */
            hdi_status = HDISelectLnbPolarisationControlXt(SATELLITE, xc_rf_frontends[i].prod.prod_device.dev_no,
                            lnb_config_ex.polarisation_mode);

            /* Now Tune and UpdateLnbFreq again if not in STARTUP state */
            if ((pprod->prod.prod_device.dev_state != DEVICE_UNALLOCATED) &&
                (pprod->current_service.hardware_state != HS_STARTUP))
            {
                for (j=0; j<MAX_XCONN_SHARING_PRODUCER ; j++)
                {
                    if (pprod->prod.pcc[j] != NULL)
                    {
                        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewLnbConfigEx", "TUNE_DBG - Calling NewTransportStream tuner ID %d LNB number %d",
                                        xc_rf_frontends[i].prod.prod_device.dev_no,
                                        lnb_number ));
                        hdi_status = NewTransportStream(pprod->prod.pcc[j], &pprod->current_service.delivery,
                                                        pprod->current_service.transport_stream_id,
                                                        pprod->current_service.original_network_id,
                                                        pprod->current_service.tsref_valid );
                    }
                }
            }
        }
    }

    return(hdi_status);
}

/*CQ1732044 - [Truevison Phase 5 live] Truncated Satellite name is seen in Channel List Screen*/
/*This function should be moved to common core util file once it is introduced*/
/****************************************************************************
 *
 *  Function Name : APICheckForValidIF
 *  Description   : This function is used to check the given frequency falls in the
 *                  IF range (950 MHZ to 2150 MHZ) or not.
 *
 *  Arguments In  : local_osc_freq - It tells the LNB Oscillator frequency.
 *                                   In case of C band LNB, this function will be
 *                                   called only once, since C band LNB has only
 *                                   one oscillator (5150 MHZ). For KU band,
 *                                   this function will be called twice with
 *                                   low band Oscillator (9750 MHZ) and high band oscillator.
 *
 *                  signal_freq    - Given Tuning frequency.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK - Given frequency is valid one.
 *                  NOT_OK - Invalid frequency given.
 *
 ******************************************************************************/
STATUS APICheckForValidIF(ULONG local_osc_freq, ULONG signal_freq)
{
    return(CheckForValidIF(local_osc_freq, signal_freq));
}


/****************************************************************************
 *
 *  Function Name : CheckForValidIF
 *  Description   : This function is used to check the given frequency falls in the
 *                  IF range (950 MHZ to 2150 MHZ) or not.
 *
 *  Arguments In  : local_osc_freq - It tells the LNB Oscillator frequency.
 *                                   In case of C band LNB, this function will be
 *                                   called only once, since C band LNB has only
 *                                   one oscillator (5150 MHZ). For KU band,
 *                                   this function will be called twice with
 *                                   low band Oscillator (9750 MHZ) and high band oscillator.
 *
 *                  signal_freq    - Given Tuning frequency.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK - Given frequency is valid one.
 *                  NOT_OK - Invalid frequency given.
 *
 ******************************************************************************/
static STATUS CheckForValidIF(ULONG local_osc_freq, ULONG signal_freq)
{
    STATUS status = NOT_OK;
    ULONG intermediate_freq;
    ULONG min_frequency = 0;
    ULONG max_frequency = 0;

    (void)GetRfRange((ULONG)PDT_SATFRONTEND, 0, &min_frequency, &max_frequency);

    if(signal_freq < local_osc_freq)
    {
        intermediate_freq = local_osc_freq - signal_freq;
    }
    else
    {
        intermediate_freq = signal_freq - local_osc_freq;
    }

    if((min_frequency <= intermediate_freq) && (intermediate_freq <= max_frequency))
    {
       status = OK;
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : GetLNBNumber
 *  Description   : To find and get the LNB number from orbital position and west east flag
 *
 *  Arguments In  : orbital position, west east flag
 *  Modifies      : LNB number
 *
 *  Returns       : OK - succesful
 *                  NOT_OK - lnb not found
 *                  LNB_NOT_MAPPED - LNBs present but not matching with given orb_position
 *                  and we_flag i.e application not setting orb_position and we_flag in LNB
 *
 ******************************************************************************/
STATUS GetLNBNumber(USHORT orb_position, UBYTE we_flag, ULONG frequency, UBYTE *lnb_number)
{
    STATUS status = NOT_OK;
    UBYTE loop;
    UBYTE valid_lnbs_present = 0;
    UBYTE   first_valid_lnb = NUMBER_OF_LNBS_SUPPORTED;

    for(loop=0; loop<NUMBER_OF_LNBS_SUPPORTED; loop++)
    {
        if(lnb_params_ex[loop].lo1 != 0)
        {
            valid_lnbs_present++;

            if (first_valid_lnb == NUMBER_OF_LNBS_SUPPORTED)
            {
                first_valid_lnb = loop;
            }

            if((orb_position == lnb_params_ex[loop].orbital_position) &&
                (we_flag == lnb_params_ex[loop].west_east_flag))
            {
                if(CheckForValidIF(lnb_params_ex[loop].lo1,frequency) == OK )
                {
                    *lnb_number = loop;
                    break;
                }
                else if((lnb_params_ex[loop].lo1 != lnb_params_ex[loop].lo2) &&
                        (CheckForValidIF(lnb_params_ex[loop].lo2,frequency) == OK ))
                {
                    *lnb_number = loop;
                    break;
                }
            }
        }
    }

    if(loop < NUMBER_OF_LNBS_SUPPORTED)
    {
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLNBNumber", "TUNE_DBG - LNB No %d", *lnb_number ));
        status = OK;
    }
    else
    {
        *lnb_number = first_valid_lnb;

        if(valid_lnbs_present > 0)
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLNBNumber", "TUNE_DBG - LNB No %d valid_lnbs_present %d", *lnb_number, valid_lnbs_present ));
            status = LNB_NOT_MAPPED;
        }
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : GetNumOfValidLNBs
 *  Description   : To find the total valid LNB's present
 *
 *  Arguments In  : none
 *  Modifies      : LNB number
 *
 *  Returns       : OK - succesful
 *                : NOT_OK - lnb not found
 *
 ******************************************************************************/
STATUS GetNumOfValidLNBs(UBYTE *total_lnb_present)
{
    STATUS status = NOT_OK;
    UBYTE loop;
    UBYTE  total_lnbs = 0;

    for(loop=0; loop<NUMBER_OF_LNBS_SUPPORTED; loop++)
    {
        if(lnb_params_ex[loop].lo1 != 0)
        {
            total_lnbs++;
        }
    }

    *total_lnb_present = total_lnbs;

    if(total_lnbs > 0)
    {
        status = OK;
    }

    TUNE_DEBUG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTotalNumOfLNBValid","TUNE_DBG - valid_lnbs_present %d", total_lnbs ));

    return status;

}

/****************************************************************************
 *
 *  Function Name : GetLNBParams
 *  Description   : To Get the LNB PARAM for a tuner
 *
 *  Parameters    : In - Tuner ID, Delevery Descriptor
 *                : Out - LNB Params for the tuner
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  INVALID_PARAMETER
 *
 ******************************************************************************/
STATUS GetLNBParams(DEVICE_NO tuner_device_id, LNB_PARAMS_EX *lnb_param, DELIVERY_DESC *delivery)
{
    STATUS status=OK;
    USHORT orbital_position;
    UBYTE west_east_flag;
    UBYTE selected_lnb;

    orbital_position = delivery->network.satellite.orbital_position;
    west_east_flag = delivery->network.satellite.west_east_flag;

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLNBParams", "TUNE_DBG - Tuner ID %d Fre %ld Orb Posi %d w_e %d",
                tuner_device_id,
                (ConvertBCD(delivery->network.satellite.frequency) * 10),
                orbital_position,
                west_east_flag));

    if(multiple_lnb_support)
    {
         if (tuner_device_id >= XC_MAX_NUM_PRODUCERS)
        {
            status = INVALID_PARAMETER;
        }
        else
        {
            status = GetLNBNumber(orbital_position,
                                    west_east_flag,
                                    (ConvertBCD(delivery->network.satellite.frequency) * 10),
                                    &selected_lnb);
            if (status != NOT_OK)
            {
                SetLNBNoForProd(tuner_device_id, selected_lnb);

                *lnb_param = lnb_params_ex[selected_lnb];

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLNBParams", "TUNE_DBG - LNB Found LNB Number %d", selected_lnb ));
                status = OK;
            }
            else
            {
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLNBParams", "TUNE_DBG - LNB Not Found" ));
                status = NOT_OK;
            }
        }
    }
    else
    {
     lnb_param ->lo1               = xc_lnb_config.lo1;
     lnb_param ->lo2               = xc_lnb_config.lo2;
     lnb_param ->switch_point      = xc_lnb_config.switch_point;
     lnb_param ->inverts_spectrum  = xc_lnb_config.inverts_spectrum;
    }

    return status;
}

/*CQ1489956-Implementation of Multi-switch handling in Core for TrueVision project*/
/****************************************************************************
 *
 *  Function Name : GetLNBNoByProd
 *  Description   : To Get the LNB No for a tuner
 *
 *  Parameters    : In - Tuner ID
 *                : Out - LNB No for the tuner
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  INVALID_PARAMETER
 *
 ******************************************************************************/
UBYTE GetLNBNoByProd(DEVICE_NO prod_dev_no)
{
    UBYTE lnb_no = NUMBER_OF_LNBS_SUPPORTED;
    UBYTE idx;

    for(idx= 0 ; idx < MAX_SAT_FE; idx++)
    {
        if( lnb_selected_for_tuner[idx].tuner_id == prod_dev_no)
        {
            lnb_no = lnb_selected_for_tuner[idx].lnb_no;
            break;
        }
    }
    return(lnb_no);
}

/****************************************************************************
 *
 *  Function Name : SetLNBNoForProd
 *  Description   : To Set the LNB No for a tuner
 *
 *  Parameters    : In - Tuner ID
 *
 *
 *  Modifies      : lnb_selected_for_tuner.
 *
 *  Returns       : void
 *
 ******************************************************************************/
void SetLNBNoForProd(DEVICE_NO prod_dev_no, UBYTE lnb)
{
    UBYTE idx;

    for(idx = 0 ; idx < MAX_SAT_FE; idx++)
    {
        if( lnb_selected_for_tuner[idx].tuner_id == prod_dev_no)
        {
            lnb_selected_for_tuner[idx].lnb_no = lnb;
            break;
        }
    }
    if(idx == MAX_SAT_FE)
    {
        for(idx = 0 ; idx < MAX_SAT_FE; idx++)
        {
            if( lnb_selected_for_tuner[idx].tuner_id == INVALID_DEVICE)
            {
                lnb_selected_for_tuner[idx].tuner_id = prod_dev_no;
                lnb_selected_for_tuner[idx].lnb_no = lnb;
                break;
            }
        }
    }

}

/****************************************************************************
 *
 *  Function Name : GetXconnByLnbNo
 *  Description   : Get assocaited xconnection for a LNB No.
 *
 *  Parameters    : In - LNB No
 *                : Out - Xconnection associated with tuner id
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : xconnection: on successful
 *                  MAX_SAT_FE : If not success
 *
 ******************************************************************************/
XCONNECTION GetXconnByLnbNo(UBYTE lnb_no)
{
    XCONNECTION xconnection = INVALID_XCONNECTION;
    DEVICE_NO tuner_id = MAX_SAT_FE;
    UBYTE idx;
    STATUS status = NOT_OK;

    for(idx= 0 ; idx < MAX_SAT_FE; idx++)
    {
        if( lnb_selected_for_tuner[idx].lnb_no == lnb_no)
        {
            (void)XCGetLock();
            status = XCCheckTunerUsed(lnb_selected_for_tuner[idx].tuner_id,&xconnection);
            (void)XCFreeLock();
            if(status == OK)
            {
                break;
            }
        }
    }
    return(xconnection);
}

/****************************************************************************
 *
 *  Function Name : GetDiseqcDataByteByProd
 *  Description   : To Get the Diseqc Databyte for a tuner
 *
 *  Parameters    : In - Tuner ID
 *                : Out - LNB No for the tuner
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  INVALID_PARAMETER
 *
 ******************************************************************************/
UBYTE GetDiseqcDataByteByProd(DEVICE_NO prod_dev_no)
{
    UBYTE diseqc_databyte = 0;
    UBYTE idx;

    for(idx= 0 ; idx < MAX_SAT_FE; idx++)
    {
        if( diseqc10_switch_databyte[idx].tuner_id == prod_dev_no)
        {
            diseqc_databyte = diseqc10_switch_databyte[idx].diseqc_databyte;
            break;
        }
    }
    return(diseqc_databyte);
}

/****************************************************************************
 *
 *  Function Name : SetLNBNoForProd
 *  Description   : To Set the LNB No for a tuner
 *
 *  Parameters    : In - Tuner ID
 *
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : void
 *
 ******************************************************************************/
void SetDiseqcDataByteForProd(DEVICE_NO prod_dev_no, UBYTE databyte)
{
    UBYTE idx;

    for(idx = 0 ; idx < MAX_SAT_FE; idx++)
    {
        if( diseqc10_switch_databyte[idx].tuner_id == prod_dev_no)
        {
            diseqc10_switch_databyte[idx].diseqc_databyte = databyte;
            break;
        }
    }
    if(idx == MAX_SAT_FE)
    {
        for(idx = 0 ; idx < MAX_SAT_FE; idx++)
        {
            if( diseqc10_switch_databyte[idx].tuner_id == INVALID_DEVICE)
            {
                diseqc10_switch_databyte[idx].tuner_id = prod_dev_no;
                diseqc10_switch_databyte[idx].diseqc_databyte = databyte;
                break;
            }
        }
    }

}
/****************************************************************************
 *
 *  Function Name : SetDiSEqCSwitchMode
 *  Description   : To set the DiSEqC switch mode ( NONE, DISEQC, SATCR )
 *
 *  Arguments In  : DiSEqC switch mode
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : TRUE
 *
 ******************************************************************************/
BOOLEAN SetDiSEqCSwitchMode(DISEQC_SWITCH_MODE diseqc_md)
{
    OS_STATUS               os_status = OK;
    SVM_PL_SET_DISEQC_MODE  pld_diseqc_mode;
    ULONG                   ret_ev;
    SVM_PL_SYNC_RETURN      returned_payload;

    pld_diseqc_mode.diseqc_mode = diseqc_md;
    os_status = OSQEasyPostSyncTimeout((void *)&pld_diseqc_mode,
                            sizeof(SVM_PL_SET_DISEQC_MODE),
                            SVM_EV_QUEUE,
                            APP_TASK,
                            SVM_TASK,
                            SVM_EV_SET_DISEQC_MODE,
                            &ret_ev,
                            &returned_payload,
                            sizeof(SVM_PL_SYNC_RETURN),
                            OS_NO_TIMEOUT);
    if (os_status != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetDiSEqCSwitchMode",
                            "SUSPICIOUS!!! OSQEasyPostSyncTimeout failed with status = %d",os_status));
    }

    return TRUE;
}

/***************************************************************************
 Name:          ActionSetDiSEqCSwitchMode
 Function:      sending a sync event from App to SATCR task to reset the timers
                when diseqc mode is changed by the user.
 Parameters:    void *payload
 Changes:
 Returns:       STATUS
 ***************************************************************************/

STATUS ActionSetDiSEqCSwitchMode(void *payload)
{
    STATUS                              ret_status = OK;
    OS_STATUS                           os_status = OK;
    DLD_PL_DISEQC_SWITCH_MODE_PARAMS    dld_diseqc_switch_mode_params = {0};
    UBYTE                               fdca_diseqc_mode;
#ifdef ENABLE_SATCR_SUPPORT
    ULONG                               ret_ev;
    SATCR_PL_SYNC_RETURN                returned_payload;

    os_status = OSQEasyPostSyncTimeout(NULL,
                            0,
                            SATCR_EV_QUEUE,
                            APP_TASK,
                            SATCR_TASK,
                            SATCR_EV_SET_DISEQC_MODE,
                            &ret_ev,
                            &returned_payload,
                            sizeof(SATCR_PL_SYNC_RETURN),
                            OS_NO_TIMEOUT);
    if (os_status != OK)
    {
        ret_status = NOT_OK;
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetDiSEqCSwitchMode",
                            "SUSPICOUS!!! OSQEasyPostSyncTimeout failed with status = %d",os_status));
    }
#endif /* #ifdef ENABLE_SATCR_SUPPORT */

    diseqc_switch_mode = ((SVM_PL_SET_DISEQC_MODE*)(payload))->diseqc_mode;

    /* when DiSEqC switch mode is changed update the FDCA diseqc mode */
    ConvertAPIDiSEqCModeToFDCADiSEqCMode(diseqc_switch_mode, &fdca_diseqc_mode);
    dld_diseqc_switch_mode_params.diseqc_mode = fdca_diseqc_mode;

    /* Notify FDLD support task that SatCR parameters has changed */
    os_status = OSQEasyPost((void *)&dld_diseqc_switch_mode_params, sizeof(DLD_PL_DISEQC_SWITCH_MODE_PARAMS),
                                DLD_EV_QUEUE, APP_TASK, DLD_TASK, DLD_EV_DISEQC_SWITCH_MODE_PARAMS);

    if (os_status != OK)
    {
        ret_status = NOT_OK;
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSetDiSEqCSwitchMode",
                            "SUSPICOUS!!! OSQEasyPost failed with status = %d",os_status));
    }

    return ret_status;
}


/****************************************************************************
 *
 *  Function Name : GetDiSEqCSwitchMode
 *  Description   : To Get DiSEqC switch mode
 *
 *  Arguments In  : void
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : DiSEqC switch mode ( NONE, DISEQC, SATCR )
 *
 ******************************************************************************/
DISEQC_SWITCH_MODE GetDiSEqCSwitchMode(void)
{
    return diseqc_switch_mode;
}


/****************************************************************************
 *
 *  Function Name : UpdateLNBAndDiseqcParamsInFDCAFromNewNIT
 *  Description   : Store home transponder orbital position and west east flag
 *                  Update LNB params and DiSEqC commands in FDCA when we get
 *                  home tp NIT
 *  Arguments In  : DELIVERY_DESC delivery
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK - successful
 *                  NOT_OK - failure
 *
 ******************************************************************************/
STATUS UpdateLNBAndDiseqcParamsInFDCAFromNewNIT(DELIVERY_DESC *delivery)
{
    DELIVERY_DESC current_delivery;
    STATUS status = NOT_OK;
    UBYTE           lnb_number;

    if(multiple_lnb_support)
    {
        /* update download tp lnb and diseqc params in fdca only if it is not updated by SSU */
        if(download_tp_orbital_position_updated_by_ssu == (UBYTE)FALSE)
        {
            memcpy(&current_delivery, delivery, sizeof(DELIVERY_DESC));

            if(current_delivery.tag == (UBYTE)DT_SAT_DELIVERY_SYSTEM)
            {

                /* if orbital pos and w_e flag are same in both LNB and delivery desc then update
                * download_tp_orbital_position and download_tp_west_east_flag.
                * This will be used to update FDCA LNB when ever LNB info changed by user.
                * if comparion fails means application using single lnb and also not giving orb position
                * and we flag, so when ever lnb is updated we have to update LNB FDCA
                */

                if(GetLNBNumber(
                            current_delivery.network.satellite.orbital_position,
                            current_delivery.network.satellite.west_east_flag,
                            (ConvertBCD(delivery->network.satellite.frequency) * 10),
                            &lnb_number) == OK)
                {
                    download_tp_orbital_position = current_delivery.network.satellite.orbital_position;
                    download_tp_west_east_flag = current_delivery.network.satellite.west_east_flag;
                }
                else
                {
                    download_tp_orbital_position = ORBITAL_POSITION_NOT_USED_IN_LNB;
                }

                FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateLNBAndDiseqcParamsInFDCAFromNewNIT", "FDCA - Updating download tp Orbital Pos %d w_e_flag %d from NIT",
                            download_tp_orbital_position,
                            download_tp_west_east_flag));

                /* copy home tp delivery descriptor */
                (void)memcpy(&download_tp_delivery_desc, &current_delivery, sizeof(DELIVERY_DESC));

                status = UpdateLNBAndDiseqcParamsInFDCA(&current_delivery);
            }
        }
    }
    return status;
}



/****************************************************************************
 *
 *  Function Name : UpdateLNBAndDiseqcParamsInFDCAFromSSU
 *  Description   : Store home transponder orbital position and west east flag
 *                  Update LNB params and DiSEqC commands in FDCA when we get
 *                  SSU delivery descriptor
 *  Arguments In  : DELIVERY_DESC delivery_desc
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK - successful
 *                  NOT_OK - failure
 *
 ******************************************************************************/
STATUS UpdateLNBAndDiseqcParamsInFDCAFromSSU(DELIVERY_DESC *delivery_desc)
{
    UBYTE selected_lnb;
    STATUS status = NOT_OK;

    if(multiple_lnb_support)
    {
        if(delivery_desc->tag == (UBYTE)DT_SAT_DELIVERY_SYSTEM)
        {
            download_tp_orbital_position_updated_by_ssu = (UBYTE)TRUE;

            status = GetLNBNumber(delivery_desc->network.satellite.orbital_position,
                                    delivery_desc->network.satellite.west_east_flag,
                                    (ConvertBCD(delivery_desc->network.satellite.frequency) * 10),
                                    &selected_lnb);

            /* update download_tp_orbital_position and download_tp_west_east_flag
             * only if we get LNB for orbital position and west east flag
             */
            if(status == OK)
            {
                download_tp_orbital_position = delivery_desc->network.satellite.orbital_position;
                download_tp_west_east_flag = delivery_desc->network.satellite.west_east_flag;
            }
            else if (status == LNB_NOT_MAPPED)
            {
                download_tp_orbital_position = ORBITAL_POSITION_NOT_USED_IN_LNB;
            }
            else
            {
                /* this will never come */
                FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateLNBAndDiseqcParamsInFDCAFromSSU", "FDCA - LNB Not found Orbital Pos %d w_e_flag %d",
                            delivery_desc->network.satellite.orbital_position,
                            delivery_desc->network.satellite.west_east_flag));
            }

            FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateLNBAndDiseqcParamsInFDCAFromSSU", "FDCA - Updating download tp Orbital Pos %d w_e_flag %d from SSU",
                        download_tp_orbital_position,
                        download_tp_west_east_flag));

            /* copy ssu tp delivery descriptor */
            (void)memcpy(&download_tp_delivery_desc, delivery_desc, sizeof(DELIVERY_DESC));

            UpdateLNBAndDiseqcParamsInFDCA(delivery_desc);
        }
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : UpdateLNBAndDiseqcParamsInFDCA
 *  Description   : To update LNB Params and DiSEqC commands in FDCA
 *
 *  Arguments In  : DELIVERY_DESC delivery_desc
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK - successful
 *                  NOT_OK - failure
 *
 ******************************************************************************/
STATUS UpdateLNBAndDiseqcParamsInFDCA(DELIVERY_DESC *delivery_desc)
{
    LNB_PARAMS_EX lnb_param;
    ULONG signal_frequency, switch_point;
    UBYTE lnb_band_selection, selected_lnb;
    STATUS status = NOT_OK;
    ULONG min_frequency = 0;
    ULONG max_frequency = 0;
#ifdef FDCA_MULTIPLE_LNB_SUPPORT
    UBYTE polarisation = 0;
    UBYTE lnb_type = 0;
    ULONG intermediate_freq =0;
    ULONG local_osc_frequency = 0;
#endif
#ifdef ENABLE_FTM_SUPPORT
    UBYTE ftm_port = 0;
#endif

    if(multiple_lnb_support)
    {
        if(delivery_desc->tag == (UBYTE)DT_SAT_DELIVERY_SYSTEM)
        {
            status = GetLNBNumber(delivery_desc->network.satellite.orbital_position,
                                    delivery_desc->network.satellite.west_east_flag,
                                    (ConvertBCD(delivery_desc->network.satellite.frequency) * 10),
                                    &selected_lnb);

            if(status != NOT_OK)
            {
                status = UpdateLNBParamsInFDCA(selected_lnb);

                if((GetDiSEqCSwitchMode() != SWITCH_MODE_SATCR)
                    && (GetDiSEqCSwitchMode() != SWITCH_MODE_EN50607))
                {
                    lnb_param.lo1               = lnb_params_ex[selected_lnb].lo1;
                    lnb_param.lo2               = lnb_params_ex[selected_lnb].lo2;
                    lnb_param.switch_point      = lnb_params_ex[selected_lnb].switch_point;
                    lnb_param.inverts_spectrum  = lnb_params_ex[selected_lnb].inverts_spectrum;
                    lnb_param.lnb_22khz_tone    = lnb_params_ex[selected_lnb].lnb_22khz_tone;

                    signal_frequency = (ConvertBCD(delivery_desc->network.satellite.frequency) * 10);


                    (void)GetRfRange((ULONG)PDT_SATFRONTEND, 0, &min_frequency, &max_frequency);
                    /* use tuner 0 min frequency */
                    switch_point = CalculateSwitchPoint(min_frequency,
                                                        signal_frequency,
                                                        &lnb_param);
#ifdef FDCA_MULTIPLE_LNB_SUPPORT
                    lnb_type = lnb_params_ex[selected_lnb].lnb_type;
                    polarisation = delivery_desc->network.satellite.polarisation;
                    signal_frequency = (ConvertBCD(delivery_desc->network.satellite.frequency) * 10);
                    if((lnb_type == LNB_TYPE_NORTH) || (lnb_type == LNB_TYPE_SOUTH) ||\
                        (lnb_type == LNB_TYPE_DIGITAL_NORTH) ||(lnb_type == LNB_TYPE_DIGITAL_SOUTH) )
                    {
                        switch(lnb_type)
                        {
                            case LNB_TYPE_NORTH :
                            if(polarisation == DVB_POLARISATION_H)
                            {
                            if (signal_frequency >= lnb_params_ex[selected_lnb].switch_point)
                            {
                                local_osc_frequency = lnb_params_ex[selected_lnb].lo2;
                            }
                            else
                            {
                                local_osc_frequency =lnb_params_ex[selected_lnb].lo1;
                            }
                            }
                            else if(polarisation == DVB_POLARISATION_V)
                            {
                                local_osc_frequency = lnb_params_ex[selected_lnb].lo3;
                            }
                            break;
                            case LNB_TYPE_SOUTH :
                            if(polarisation == DVB_POLARISATION_H)
                            {
                                local_osc_frequency = lnb_params_ex[selected_lnb].lo1;
                            }
                            else
                            {
                                local_osc_frequency = lnb_params_ex[selected_lnb].lo2;
                            }
                            break;
                            case LNB_TYPE_DIGITAL_NORTH:
                            lnb_params_ex[selected_lnb].lo1= CLIENT_GetDigitalLnbValues(signal_frequency,lnb_params_ex[selected_lnb].lnb_type,polarisation);
                            local_osc_frequency = lnb_params_ex[selected_lnb].lo1;
                            break;
                            case LNB_TYPE_DIGITAL_SOUTH:
                            lnb_params_ex[selected_lnb].lo1 = CLIENT_GetDigitalLnbValues(signal_frequency,lnb_params_ex[selected_lnb].lnb_type,polarisation);
                            local_osc_frequency = lnb_params_ex[selected_lnb].lo1;
                            break;
                            default:
                            break;
                        }
                        if(signal_frequency < local_osc_frequency)
                        {
                            intermediate_freq = local_osc_frequency - signal_frequency;
                        }
                        else
                        {
                            intermediate_freq = signal_frequency -local_osc_frequency;
                        }
                        if(intermediate_freq +OSC_FREQ_LO1 > SW_POINT)
                        {
                            lnb_band_selection = (UBYTE)TRUE;
                        }
                        else
                        {
                            lnb_band_selection = (UBYTE)FALSE;
                        }
                    }
                    else
#endif
                if (lnb_param.lnb_22khz_tone != LNB_22KHZ_TONE_INVALID)
                {
                    lnb_band_selection = (UBYTE)lnb_param.lnb_22khz_tone;
                }
                else
                {
                    if(signal_frequency >= switch_point)
                    {
                        /* KHz frequency of LNB local oscillator */
                        lnb_band_selection = (UBYTE)TRUE;
                    }
                    else
                    {
                        lnb_band_selection = (UBYTE)FALSE;
                    }
                }
#ifdef ENABLE_FTM_SUPPORT
                    if(GetDiSEqCSwitchMode() == SWITCH_MODE_FTM)
                    {
                        ftm_port = FTMGetPortNumber(delivery_desc->network.satellite.polarisation,
                                        lnb_band_selection);
                        status = UpdateFTMInfoInFDCA(ftm_port);
                    }
                    else
#endif
                    {
                    status = UpdateDiSEqCInfoInFDCA( lnb_params_ex[selected_lnb].diseqc_port_mapped,
                                                    delivery_desc->network.satellite.polarisation,
                                                    lnb_band_selection);
                    }
                }
            }
            else
            {
                FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateLNBAndDiseqcParamsInFDCA", "FDCA - LNB Not Found to update LNB and DISEQC info in FDCA, orb pos %d we_flag %d",
                            delivery_desc->network.satellite.orbital_position,
                            delivery_desc->network.satellite.west_east_flag));
            }
        }
    }
    return status;
}


/****************************************************************************
 *
 *  Function Name : UpdateLNBParamsInFDCA
 *  Description   : To update LNB Params in FDCA
 *
 *  Arguments In  : lnb number
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK - successful
 *                  NOT_OK - failure
 *
 ******************************************************************************/
STATUS UpdateLNBParamsInFDCA(UBYTE lnb_number)
{
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    DLD_PL_NEW_LNB_CONFIG_EX new_lnb_config_ex;
#else
    DLD_PL_NEW_LNB_CONFIG new_lnb_config;
#endif
    STATUS status = NOT_OK;

    if(multiple_lnb_support)
    {
        if(lnb_number < NUMBER_OF_LNBS_SUPPORTED)
        {
#ifdef FDCA_MULTIPLE_LNB_SUPPORT
        if(lnb_params_ex[lnb_number].lnb_type == LNB_TYPE_NORTH || lnb_params_ex[lnb_number].lnb_type == LNB_TYPE_SOUTH ||\
           lnb_params_ex[lnb_number].lnb_type == LNB_TYPE_DIGITAL_NORTH || lnb_params_ex[lnb_number].lnb_type == LNB_TYPE_DIGITAL_SOUTH)
           {
                new_lnb_config.lnb.lo1 =  OSC_FREQ_LO1/1000;
                new_lnb_config.lnb.lo2 =  OSC_FREQ_LO2/ 1000;
                new_lnb_config.lnb.sw_point = SW_POINT / 1000;
                new_lnb_config.lnb.invert =  FALSE;
                new_lnb_config.lnb.polarisation_mode = 3;
            }
            else
#endif
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
            {
                new_lnb_config_ex.lnb_ex.lo1 = lnb_params_ex[lnb_number].lo1 / 1000;
                new_lnb_config_ex.lnb_ex.lo2 = lnb_params_ex[lnb_number].lo2 / 1000;
                new_lnb_config_ex.lnb_ex.sw_point = lnb_params_ex[lnb_number].switch_point / 1000;
                new_lnb_config_ex.lnb_ex.invert = lnb_params_ex[lnb_number].inverts_spectrum;
                new_lnb_config_ex.lnb_ex.polarisation_mode = lnb_params_ex[lnb_number].polarisation_mode;
                new_lnb_config_ex.lnb_ex.orbital_position = lnb_params_ex[lnb_number].orbital_position;
                new_lnb_config_ex.lnb_ex.west_east_flag = lnb_params_ex[lnb_number].west_east_flag;
                new_lnb_config_ex.lnb_ex.lnb_22khz_tone = lnb_params_ex[lnb_number].lnb_22khz_tone;
            }

            FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateLNBParamsInFDCA", "FDCA - lo1 %d lo2 %d sw_point %d invert %d pol mode %d orb_pos %d w_e_flag %d 22KhzTone %d",
                            new_lnb_config_ex.lnb_ex.lo1,
                            new_lnb_config_ex.lnb_ex.lo2,
                            new_lnb_config_ex.lnb_ex.sw_point,
                            new_lnb_config_ex.lnb_ex.invert,
                            new_lnb_config_ex.lnb_ex.polarisation_mode,
                            new_lnb_config_ex.lnb_ex.orbital_position,
                            new_lnb_config_ex.lnb_ex.west_east_flag,
                            new_lnb_config_ex.lnb_ex.lnb_22khz_tone));

            OSQEasyPost((void *)&new_lnb_config_ex, sizeof(DLD_PL_NEW_LNB_CONFIG_EX),
                        DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_NEW_LNB_CONFIG_EX);
#else
            {
            new_lnb_config.lnb.lo1 = lnb_params_ex[lnb_number].lo1 / 1000;
            new_lnb_config.lnb.lo2 = lnb_params_ex[lnb_number].lo2 / 1000;
            new_lnb_config.lnb.sw_point = lnb_params_ex[lnb_number].switch_point / 1000;
            new_lnb_config.lnb.invert = lnb_params_ex[lnb_number].inverts_spectrum;
            new_lnb_config.lnb.polarisation_mode = lnb_params_ex[lnb_number].polarisation_mode;
            }
            FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateLNBParamsInFDCA", "FDCA - lo1 %d lo2 %d sw_point %d invert %d pol mode %d",
                            new_lnb_config.lnb.lo1,
                            new_lnb_config.lnb.lo2,
                            new_lnb_config.lnb.sw_point,
                            new_lnb_config.lnb.invert,
                            new_lnb_config.lnb.polarisation_mode));
            OSQEasyPost((void *)&new_lnb_config, sizeof(DLD_PL_NEW_LNB_CONFIG),
                        DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_NEW_LNB_CONFIG);
#endif
            status = OK;
        }
        else
        {
            FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateLNBParamsInFDCA","FDCA - Invlaid LNB number", lnb_number));

            status = INVALID_PARAMETER;
        }
    }
    return status;
}


/****************************************************************************
 *
 *  Function Name : UpdateDiSEqCInfoInFDCA
 *  Description   : To update DiSEqC commands in FDCA
 *
 *  Arguments In  : diseqc_port - DiSEqC Port Mapped
 *                  polarisation - H/V
 *                  lnb_ban_selection - High/Low
 *  Modifies      : Nothing.
 *
 *  Returns       : void
 *
 ******************************************************************************/
STATUS UpdateDiSEqCInfoInFDCA(UBYTE diseqc_port, UBYTE polarisation, UBYTE lnb_band_selection)
{
    DLD_PL_DISEQC_CMD_PARAMS diseqc_cmd_params;
    STATUS status = NOT_OK;

    if(multiple_lnb_support)
    {
        diseqc_cmd_params.diseqc_port           = diseqc_port;
        diseqc_cmd_params.polarisation          = polarisation;
        diseqc_cmd_params.lnb_band_selection    = lnb_band_selection;

        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateDiSEqCInfoInFDCA", "FDCA - diseqc_port %d pol %d band %d",
                    diseqc_port,
                    polarisation,
                    lnb_band_selection));

        OSQEasyPost((void *)&diseqc_cmd_params, sizeof(DLD_PL_DISEQC_CMD_PARAMS),
                    DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_DISEQC_CMD_PARAMS);

        status = OK;
    }
    return status;
}

/*CQ 856558:Updating the best frequency during download spoofing*/
/****************************************************************************
 *
 *  Function Name : UpdateFreqInFDCAFromNITSuppSection
 *  Description   : To update MFN best frequency in the FDCA
 *
 *  Arguments In  : DELIVERY_DESC delivery_desc
 *                          SERVICE_REF transport_ref
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : Nothing.
 *
 *
 ******************************************************************************/
void UpdateFreqInFDCAFromNITSuppSection(SERVICE_REF *transport_ref, DELIVERY_DESC *delivery_desc)
{

    ULONG freq_list[MAX_NUM_FREQ_IN_FLD] = {0};
    USHORT num_of_freq = 0;
    DLD_PL_MFN_BEST_FREQ freq;

    GetFreqListForCurrentDelivery(transport_ref, delivery_desc, &num_of_freq, freq_list);

    if(num_of_freq != 0)
    {
        freq.mfn_best_freq = freq_list[0];
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateFreqInFDCAFromNITSuppSection", "Best freq %d", freq_list[0]));
        OSQEasyPost((void *)&freq, sizeof(DLD_PL_MFN_BEST_FREQ), DLD_EV_QUEUE, DLD_TASK, DLD_TASK, DLD_EV_UPDATE_MFN_BEST_FREQ);
    }
}


/****************************************************************************
 *
 *  Function Name : DldRequestSatLock
 *  Description   : To request sat lock from initiate download.
 *
 *  Arguments In  : delivery descriptor - DELIVERY_DESC
 *
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : hdi status
 *
 ******************************************************************************/
HDI_STATUS DldRequestSatLock(DELIVERY_DESC *delivery)
{
    HDI_STATUS hdi_status = OK;
    TRANSPORT_REF ts_ref = {0};
    ULONG rf_indx;

    ts_ref.original_network_id = 0;
    ts_ref.transport_stream_id = 0;
    ts_ref.valid = FALSE;

    hdi_status  = RESGetSatProdForDld(&rf_indx);
    if(hdi_status == OK)
    {
        hdi_status = RequestSatLock(&xc_rf_frontends[rf_indx], delivery, &ts_ref, XCONNECTION_INVALID);
    }

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DldRequestSatLock","Return hdi_status %d",hdi_status));
    return hdi_status;
}

/****************************************************************************
 *
 *  Function Name : DldRequestCableLock
 *  Description   : To request sat lock from initiate download.
 *
 *  Arguments In  : delivery descriptor - DELIVERY_DESC
 *
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : hdi status
 *
 ******************************************************************************/
HDI_STATUS DldRequestCableLock(const DELIVERY_DESC *delivery)
{
    HDI_STATUS hdi_status = NOT_OK;
    DVB_CABLE_PARAMS cableparams;
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DldRequestCableLock", "Delivery {0x%X 0x%X 0x%X 0x%X 0x%X}",
                                                        delivery->network.cable.frequency,
                                                        delivery->network.cable.symbol_rate,
                                                        delivery->network.cable.modulation,
                                                        delivery->network.cable.FEC_inner,
                                                        delivery->network.cable.FEC_outer));
    cableparams.frequency = BcdToBinary(delivery->network.cable.frequency)/10L;

    if(delivery->network.cable.symbol_rate == SYMBOL_RATE_UNKNOWN)
    {
        cableparams.symbol_rate = SYMBOL_RATE_UNKNOWN;
    }
    else
    {
        /* Symbol rate in del. desc. is in 100 sym, drivers expect in  ksym. */
        cableparams.symbol_rate = BcdToBinary(delivery->network.cable.symbol_rate)/10L;
    }

    (void)ConvertApiQamToHdiQamType(delivery->network.cable.modulation, &cableparams.cable_qam_mode);
    (void)ConvertApiFecInnerToHdiFecRates(delivery->network.cable.FEC_inner, &cableparams.code_rate);
    (void)ConvertApiFecOuterToHdiFecOuter(delivery->network.cable.FEC_outer, &cableparams.outer_coding);
    (void)HDIDeactivateRfFrontEndXt(XCONNECTION_INVALID, CABLE, 0);
    (void)HDIActivateRfFrontEndXt(XCONNECTION_INVALID, CABLE, 0);
    hdi_status = HDIRequestCableLockXt(0, &cableparams);
    return hdi_status;
}

/***************************************************************************
 Name:          TuneNextLinkageDesc

 Parameters:    Input - XCONNECTION xconnection

 Description    If NIT has multiple linkgae descriptors for service group
                discovery, try tuning the next linkage descriptor if tuning
                for current linkage descriptor fails
 Changes:
 Returns:       OK - Success.
                NOT_OK - Failure
 ***************************************************************************/

STATUS TuneNextLinkageDesc(XCONNECTION xconnection)  /* Service Group Discovery */
{
    STATUS status = NOT_OK;
    SERVICE_REF service_ref;
    DELIVERY_DESC delivery;
    CORE_CONNECTION *pcc = NULL;
    XC_FRONTEND_PRODUCER *pfp = NULL;

    if((status = XCGetCoreConnection(xconnection, &pcc)) == OK)
    {
        delivery.tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;

        if((status = GetNextLinkageDeliveryDesc(&delivery, &service_ref)) == OK)
        {
           if (pcc->pprod != NULL)
           {
               pfp = (XC_FRONTEND_PRODUCER *)pcc->pprod;
               (void)XCGetLock();
               pfp->current_service.tsref_valid = TRUE;
               pcc->tuned_service_id = service_ref.service_id;
               pfp->current_service.transport_stream_id = service_ref.transport_stream_id;
               pfp->current_service.original_network_id = service_ref.original_network_id;
               (void)XCFreeLock();
           }
           status = NewTransportStream(pcc, &delivery, service_ref.transport_stream_id, service_ref.original_network_id, TRUE);
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TuneNextLinkageDesc", "status %d", status));

    return status;
}

/***************************************************************************
 Name:          HandleTuneRequestFailure

 Parameters:    Input - CORE_CONNECTION *pcc  & tune_status

 Description    This function handles the tune request failure with reasons
                PARAMETER_ERROR,HARDWARE_RESTRICTION and NOT_OK by posting
                HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT as it won't be posted by
                driver for the above specified reasons.Currently handling
                only satellile tune request failure.
                Note:Cable,Terrestrial & SATCR cases are not handled.

 Changes:       tune_request_state -> TUNE_REQUEST_FAILED

 Returns:       none
 ***************************************************************************/
static void HandleTuneRequestFailure (CORE_CONNECTION *pcc, HDI_STATUS tune_status)
{
    STATUS  status = OK;
    TUNED_SERVICE_INFO  *current_service;
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT          sat_msg;
    HDISHIM_PL_IP_FRONT_END_NOT_LOCKED ip_msg;
    tune_status = tune_status;/* To resolve PC Lint err */

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleTuneRequestFailure", "SERIOUS!!!! TUNE_DBG - Tune Request Tuner ID %d Failed with %u Xconnection:%d", pcc->pprod->prod_device.dev_no, tune_status,pcc->xconnection));
    /* CQ 672237 - If we entered wrong parameter for HDIRequestsatLock it will return parameter and keep the
     * old lock as it is. So we need to handle tune request failure else we will be getting AV on same TS
     * even with wrong LNB and on TS hop we will get blue screen.
     */

    current_service = &((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service;

    XCGetLock();
    current_service->tune_request_state = TUNE_REQUEST_FAILED;
    XCFreeLock();

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleTuneRequestFailure", "Front End %d", pcc->pprod->selected_fe));

    if(PDT_SATFRONTEND == pcc->pprod->selected_fe)
    {
        if(TRUE == StepScan_IsSearching())
        {
            /*This set handle has to be done in general for all types of xconn. when it is made generic, this code has to be removed.*/
            if(FALSE == StepScan_GetTuneReqStatus())
            {
                StepScan_SetTuneReqStatus(TRUE);
                pcc->xconn_handle = XCGenerateXconnHandle();
                if(OK != HDISHIMSetXconnHandle(pcc->pprod->selected_fe, pcc->pprod->prod_device.dev_no, pcc->xconnection, pcc->xconn_handle))
                {
                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleTuneRequestFailure",
                                    "xconn[%lu] is not sharing the devivce no[%lu] or xconn_handle is not valid\n",
                                    pcc->xconnection, pcc->pprod->prod_device.dev_no));
                }
                else
                {
                    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleTuneRequestFailure","xconn_handle[%lu]", pcc->xconn_handle));
                }
            }
        }
    sat_msg.xconnection = pcc->xconnection;
        sat_msg.xconn_handle = pcc->xconn_handle;
    sat_msg.sat_lock_failure_reason = SAT_LNB_FAULT;
    status = OSQEasyPost(
                                &sat_msg,
                                sizeof(sat_msg),
                                SVM_EV_QUEUE,
                                OSGetTaskID(),
                                SVM_TASK,
                                HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT);
    }
    else if (PDT_IPFRONTEND == pcc->pprod->selected_fe)
    {
        ip_msg.xconnection = pcc->xconnection;
        ip_msg.lock_failure_reason =SHIM_IP_ETH_CONNECTION_ERROR;
        status = OSQEasyPost(
                            &ip_msg,
                            sizeof(ip_msg),
                            SVM_EV_QUEUE,
                            OSGetTaskID(),
                            SVM_TASK,
                            HDI_EV_IP_FRONT_END_NOT_LOCKED_XT);
    }
#ifdef ENABLE_NWFILE_PLAYBACK
    else if (PDT_MEMORYFRONTEND == pcc->pprod->selected_fe)
    {
        PostIPDisconnectedEvent(pcc->xconnection, (ULONG)SHIM_IP_EVENT_TYPE_CONNECTION_ERROR);
    }
#endif /*ENABLE_NWFILE_PLAYBACK*/

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleTuneRequestFailure", "returns with %u", status));
    status = status;/* To resolve PC Lint err */
}
/****************************************************************************
 *
 *  Function Name : GetTunerFrequency
 *  Description   : To get the frequency of the tuner specified by the number
 *                  and front end type
 *
 *  Arguments In  : tuner_id - tuner number
 *                  type - tuner front end type
 *  Arguments Out : frequency - frequency of the requested tuner
 *
 *  Returns       : OK
 *                     NOT_OK
 *
 ******************************************************************************/
STATUS GetTunerFrequency(ULONG tuner_id, PRODUCER_DEV_TYPE  type, ULONG *frequency)
{
    DELIVERY_DESC delivery_descriptor;
    STATUS status = ILLEGAL_PARAMETER;
    XCONNECTION xcon = 0;
    if (NULL != frequency)
    {
        (void)XCGetLock();
        status = XCCheckFrontEndUsed(type,tuner_id,&xcon);
        (void)XCFreeLock();
        if (status == OK)
        {
            if((status = XCGetDeliveryDesc(xcon,&delivery_descriptor))== OK)
            {
                /*convert the tag to the frequency to be accessed*/
                switch (delivery_descriptor.tag)
                {

                    case DT_SAT_DELIVERY_SYSTEM:
                        /* fall through */
                    case DT_SC_SAT_DELIVERY_SYSTEM:
                        /* Frequence for satellite systems */
                        *frequency = delivery_descriptor.network.satellite.frequency;
                        break;
                    case DT_CABLE_DELIVERY_SYSTEM:
                        /* fall through */
                    case DT_SC_CABLE_DELIVERY_SYSTEM:
                        /* Frequence for cable systems */
                        *frequency = delivery_descriptor.network.cable.frequency;
                        break;
                    case DT_TERRESTRIAL_DELIVERY_SYSTEM:
                        /* Frequence for terristerial systems */
                        *frequency = delivery_descriptor.network.terrestrial.frequency;
                        break;
                    default:
                        status = NOT_OK;
                        break;

                }
            }
        }
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : GetNumberOfTuners
 *  Description   : To get the number of tuners
 *
 *  Arguments In  : None
 *  Arguments Out : tuner_number - number of tuners
 *
 *  Returns       : OK
 *                  ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS GetNumberOfTuners(LONG *tuner_number)
{
    STATUS status = OK;
    if (NULL == tuner_number)
    {
        status = ILLEGAL_PARAMETER ;
    }
    else
    {
    /*Get the total number of tuners*/
        *tuner_number = (XCGetNumberOfSatFrontends() +
                         XCGetNumberOfCableFrontends() +
                         XCGetNumberOfDTTFrontends() +
                         XCGetNumberOfNwfFrontends() +
                         XCGetNumberOfIPFrontends());
    }
    return (status);
}


/****************************************************************************
 *
 *  Function Name : GetPolarisationAndFrequencyBand
 *  Description   : This returns the polarisation and LNB parameters
                    corresponding to the tuner.
 *  Arguments In  : tuner_id - tuner number
 *                  type - tuner front end type
 *  Arguments Out : polarisation - polarisation type
                    local_osc_frequency - frequency of the local oscillator
 *                  lnb_config - lnb parameters
 *  Returns       : OK
                    NOT_OK
 *
 ******************************************************************************/
STATUS GetPolarisationAndLocalOscFrequency (ULONG tuner_id,PRODUCER_DEV_TYPE  type,
                        UBYTE *polarisation, ULONG* local_osc_frequency,LNB_PARAMS_EX* lnb_config )
{
    CORE_CONNECTION *pcc = NULL;
    ULONG signal_frequency;
    ULONG min_frequency;
    ULONG max_frequency;
    ULONG switch_point;
    XCONNECTION xconnection = 0;
    DELIVERY_DESC delivery_descriptor;
    XC_FRONTEND_PRODUCER *pprod = NULL;
    STATUS status = NOT_OK;

    (void)XCGetLock();
    status = XCCheckFrontEndUsed(type,tuner_id,&xconnection);
    (void)XCFreeLock();

    if (status == OK)
    {
        status = XCGetCoreConnection(xconnection, &pcc);
        if (status == OK)
        {
            status = XCGetDeliveryDesc(xconnection,&delivery_descriptor);
            if (status == OK)
            {
                pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
                status = GetLNBParams(pprod->prod.prod_device.dev_no, lnb_config, &delivery_descriptor);
                if (status == OK)
                {
                    *polarisation = delivery_descriptor.network.satellite.polarisation;
                    signal_frequency = (ConvertBCD(delivery_descriptor.network.satellite.frequency) * 10);
                    switch (lnb_config->lnb_type)
                    {
                        case LNB_TYPE_NORTH :
                        if(*polarisation == DVB_POLARISATION_H)
                        {
                        if (signal_frequency >= lnb_config->switch_point)
                        {
                            *local_osc_frequency = lnb_config->lo2;
                        }
                        else
                        {
                            *local_osc_frequency = lnb_config->lo1;
                        }
                        }
                        else if(*polarisation == DVB_POLARISATION_V)
                        {
                        *local_osc_frequency = lnb_config->lo3;
                        }
                        break;
                        case LNB_TYPE_SOUTH :
                        if(*polarisation == DVB_POLARISATION_H)
                        {
                        *local_osc_frequency = lnb_config->lo1;
                        }
                        else
                        {
                        *local_osc_frequency = lnb_config->lo2;
                        }
                        break;
                        case LNB_TYPE_DIGITAL_NORTH:
                        *local_osc_frequency= CLIENT_GetDigitalLnbValues(signal_frequency,LNB_TYPE_DIGITAL_NORTH,polarisation);
                        break;
                        case LNB_TYPE_DIGITAL_SOUTH:
                        *local_osc_frequency = CLIENT_GetDigitalLnbValues(signal_frequency,LNB_TYPE_DIGITAL_SOUTH,polarisation);
                        break;
                        case LNB_TYPE_UNIVERSAL:
                        case LNB_TYPE_VH:
                        case LNB_TYPE_C_BAND:
                        default:

                    (void)GetRfRange((ULONG)pprod->prod.selected_fe, pprod->prod.prod_device.dev_no, &min_frequency, &max_frequency);
                    switch_point = CalculateSwitchPoint(min_frequency, signal_frequency, lnb_config);
                    if (signal_frequency >= switch_point)
                    {
                        /* KHz frequency of LNB local oscillator */
                        *local_osc_frequency = lnb_config->lo2;
                    }
                    else
                    {
                        *local_osc_frequency = lnb_config->lo1;
                        }
                    }
                }
            }
        }
    }
    return status;
}


/****************************************************************************
 *
 *  Function Name : GetLnb22khzToneSelection
 *  Description   : To find tuned frequency fall in High band range or Low band range
 *
 *  Arguments In  : None
 *  Arguments Out : UBYTE lnb_number, ULONG frequency
 *
 *  Returns       : TRUE - Frequency fall in High Band signal
 *                  FALSE - Frequency fall in Low Band signal
 *
 ******************************************************************************/
UBYTE GetLnb22khzToneSelection(UBYTE lnb_number, ULONG frequency)
{
    UBYTE lnb_22khz_tone = (UBYTE)FALSE;

    if((lnb_number < NUMBER_OF_LNBS_SUPPORTED) &&
       (CheckForValidIF(lnb_params_ex[lnb_number].lo1,frequency) != OK) &&
       (lnb_params_ex[lnb_number].lo1 != lnb_params_ex[lnb_number].lo2) &&
       (CheckForValidIF(lnb_params_ex[lnb_number].lo2,frequency) == OK))
    {
        lnb_22khz_tone = (UBYTE)TRUE;
    }

    return lnb_22khz_tone;
}


/****************************************************************************
 *
 *  Function Name : NotifyTunerStateChanged
 *  Description   : The definition of this function is taken from core_diag.c if
                    the remote debugging compilation switch(REMOTE_PANORAMA) is on.
 *                  Else this is taken as a stub function
 *  Arguments In  : type - tuner type
                    number - tuner id
                    status - tuner status
 *  Arguments Out : None
 *
 *  Returns       : None
 *
 ******************************************************************************/
#ifndef REMOTE_PANORAMA
void NotifyTunerStateChanged (PRODUCER_DEV_TYPE type,DEVICE_NO number,TUNER_STATUS status )
{

}
#endif
/*******************************************************************************
 *
 *  Function Name : DTTVConvertApiToHdiCarrierMode
 *  Description   : converts API to HDI carrier mode
 *
 *  Parameters    : carrier_mode
 *
 *  Changes       : none
 *  Returns       : DTTV_CARRIER_MODE
 *
 ******************************************************************************/
static DTTV_CARRIER_MODE DTTVConvertApiToHdiCarrierMode(UBYTE transmission_mode)
{
    DTTV_CARRIER_MODE carrier_mode;

    switch(transmission_mode)
    {
#ifndef ENABLE_ISDBTb_SUPPORT
        case DVB_TRANSMISSION_MODE_2K:
            carrier_mode = TWO_K_OFDM;
            break;
        case DVB_TRANSMISSION_MODE_8K:
            carrier_mode = EIGHT_K_OFDM;
            break;
        case DVB_TRANSMISSION_MODE_4K:
            carrier_mode = FOUR_K_OFDM;
            break;
        case DVB_TRANSMISSION_MODE_1K:
            carrier_mode = ONE_K_OFDM;
            break;
        case DVB_TRANSMISSION_MODE_16K:
            carrier_mode = SIXTEEN_K_OFDM;
            break;
        case DVB_TRANSMISSION_MODE_32K:
            carrier_mode = THIRTY_TWO_K_OFDM;
            break;
        case DVB_TRANSMISSION_MODE_AUTO:
        default:
            carrier_mode = AUTO_OFDM;
            break;
#else
        case ISDB_TERRESTRIAL_BRAZIL_TRANSMISSION_MODE_1:
            carrier_mode = ISDBT_MODE_1;
            break;
        case ISDB_TERRESTRIAL_BRAZIL_TRANSMISSION_MODE_2:
            carrier_mode = ISDBT_MODE_2;
            break;
        case ISDB_TERRESTRIAL_BRAZIL_TRANSMISSION_MODE_3:
             carrier_mode = ISDBT_MODE_3;
             break;
        default:
             carrier_mode = AUTO_OFDM;
             break;
#endif /*! ENABLE_ISDBTb_SUPPORT */
    }
    return carrier_mode;
}


/*******************************************************************************
 *
 *  Function Name : DTTVConvertApiToHdiGuardInterval
 *  Description   : converts HDI to API guard interval
 *
 *  Parameters    : guard
 *
 *  Changes       : none
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static DTTV_GUARD_INTERVAL DTTVConvertApiToHdiGuardInterval(UBYTE guard_interval)
{
    DTTV_GUARD_INTERVAL guard;

    switch(guard_interval)
    {
        case DVB_GUARD_1_32:
            guard = PACKET_1_32;
            break;
        case DVB_GUARD_1_16:
            guard = PACKET_1_16;
            break;
        case DVB_GUARD_1_8:
            guard = PACKET_1_8;
            break;
        case DVB_GUARD_1_4:
            guard = PACKET_1_4;
            break;
        case DVB_GUARD_1_128:
            guard = PACKET_1_128;
            break;
        case DVB_GUARD_19_128:
            guard = PACKET_19_128;
            break;
        case DVB_GUARD_19_256:
            guard = PACKET_19_256;
            break;
        case DVB_GUARD_AUTO:
        default:
            guard = PACKET_AUTO;
            break;
    }

    return guard;
}


#ifndef ENABLE_ISDBTb_SUPPORT
/*******************************************************************************
 *
 *  Function Name : DTTVConvertApiToHdiBandwidth
 *  Description      : converts API to HDI carrier mode
 *
 *  Parameters      : carrier_mode
 *
 *  Changes          : none
 *  Returns           : DTTV_BANDWIDTH
 *
 ******************************************************************************/
static DTTV_BANDWIDTH DTTVConvertApiToHdiBandwidth(UBYTE bandwidth)
{
    DTTV_BANDWIDTH hdi_bandwidth;

    switch(bandwidth)
    {
        case DVB_BANDWIDTH_5MHZ:
            hdi_bandwidth = BANDWIDTH_5MHZ;
            break;

        case DVB_BANDWIDTH_6MHZ:
            hdi_bandwidth = BANDWIDTH_6MHZ;
            break;

        case DVB_BANDWIDTH_7MHZ:
            hdi_bandwidth = BANDWIDTH_7MHZ;
            break;

        case DVB_BANDWIDTH_8MHZ:
            hdi_bandwidth = BANDWIDTH_8MHZ;
            break;

        case DVB_BANDWIDTH_10MHZ:
            hdi_bandwidth = BANDWIDTH_10MHZ;
            break;

        case DVB_BANDWIDTH_1_712MHZ:
            hdi_bandwidth = BANDWIDTH_1_712MHZ;
            break;

        default:
            hdi_bandwidth = BANDWIDTH_AUTO;
            break;
    }

    return hdi_bandwidth;
}


/*******************************************************************************
 *
 *  Function Name : DTTVConvertApiToHdiQam
 *  Description   : converts api to hdi qam
 *
 *  Parameters    : guard
 *
 *  Changes       : none
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static DTTV_QAM_MODE DTTVConvertApiToHdiQam(UBYTE constellation)
{
    DTTV_QAM_MODE qam_mode;

    switch(constellation)
    {
        case DVB_CONST_QPSK:
            qam_mode = MOD_4QAM;
            break;
        case DVB_CONST_16QAM:
            qam_mode = MOD_16QAM;
            break;
        case DVB_CONST_64QAM:
            qam_mode = MOD_64QAM;
            break;
        case DVB_CONST_AUTO:
        default:
            qam_mode = MOD_AUTO_QAM;
            break;
    }

    return qam_mode;
}

/*******************************************************************************
 *
 *  Function Name : DTTVConvertApiToHdiCodeRate
 *  Description   : converts API to HDI code rate
 *
 *  Parameters    : code_rate_hi
 *
 *  Changes       : none
 *  Returns       : DTTV_CODE_RATE
 *
 ******************************************************************************/
static DTTV_CODE_RATE DTTVConvertApiToHdiCodeRate(UBYTE code_rate_hi)
{
    DTTV_CODE_RATE code_rate;

    switch(code_rate_hi)
    {
        case DVB_FEC_INNER_1_2:
            code_rate = CODE_RATE_1_2;
            break;
        case DVB_FEC_INNER_2_3:
            code_rate = CODE_RATE_2_3;
            break;
        case DVB_FEC_INNER_3_4:
            code_rate = CODE_RATE_3_4;
            break;
        case DVB_FEC_INNER_5_6:
            code_rate = CODE_RATE_5_6;
            break;
        case DVB_FEC_INNER_7_8:
            code_rate = CODE_RATE_7_8;
            break;
    case DVB_FEC_INNER_AUTO:
        default:
            code_rate = CODE_RATE_AUTO;
            break;
    }

    return code_rate;
}

/*******************************************************************************
 *
 *  Function Name : DTTVConvertApiToHdiHierarchy
 *  Description   : converts API to HDI hierarchy
 *
 *  Parameters    : code_rate_hi
 *
 *  Changes       : none
 *  Returns       : DTTV_CODE_RATE
 *
 ******************************************************************************/
static DTTV_HIERARCHY DTTVConvertApiToHdiHierarchy(UBYTE hierarchy_info)
{
    DTTV_HIERARCHY hierarchy;

    switch(hierarchy_info)
    {
        case DVB_NON_HIERARCHICAL:
            hierarchy = NON_HIERARCHICAL;
            break;
        case DVB_HIERARCHY_ALPHA_ONE:
            hierarchy = HIERARCHY_ALPHA_ONE;
            break;
        case DVB_HIERARCHY_ALPHA_TWO:
            hierarchy = HIERARCHY_ALPHA_TWO;
            break;
        case DVB_HIERARCHY_ALPHA_FOUR:
            hierarchy = HIERARCHY_ALPHA_FOUR;
            break;
    case DVB_HIERARCHY_AUTO:
        default:
            hierarchy = HIERARCHY_AUTO;
            break;
    }

    return hierarchy;
}

/*******************************************************************************
 *
 *  Function Name : DTTVConvertApiToHdiIoMode
 *  Description   : converts API to HDI io mode
 *
 *  Parameters    : in_out_mode
 *
 *  Changes       : None
 *  Returns       : DTTV_IN_OUT_MODE
 *
 ******************************************************************************/
static DTTV_IN_OUT_MODE DTTVConvertApiToHdiIoMode(UBYTE in_out_mode)
{
    DTTV_IN_OUT_MODE io_mode;

    switch(in_out_mode)
    {
        case DVB_SISO:
            io_mode = SISO;
            break;

        case DVB_MISO:
            io_mode = MISO;
            break;

    case DVB_IO_AUTO:
        default:
            io_mode = IN_OUT_MODE_AUTO;
            break;
    }
    return io_mode;
}
#endif /*! ENABLE_ISDBTb_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : SetDigitalTuneType
 *  Description   :
 *
 *  Parameters    : tune_type
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void SetDigitalTuneType(CORE_CONNECTION *pcc, DIGITAL_TUNE_TYPE tune_type)
{
    XC_FRONTEND_PRODUCER * pprod=NULL;

    if(pcc!= NULL)
    {
            pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
            pprod->digital_tune_type = tune_type;
    }
}

#ifdef CORE_DVBT2_SUPPORT
/*******************************************************************************
 *
 *  Function Name : GetDigitalTuneType
 *  Description   : Gets the digital tune type
 *
 *  Parameters    : none
 *
 *  Changes       : None
 *  Returns       : DIGITAL_TUNE_TYPE
 *
 ******************************************************************************/
DIGITAL_TUNE_TYPE GetDigitalTuneType(CORE_CONNECTION *pcc)
{
    XC_FRONTEND_PRODUCER * pprod=NULL;
    DIGITAL_TUNE_TYPE digital_tune_type = DIGITAL_TUNE_ALL;

    if(pcc != NULL)
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
        digital_tune_type = pprod->digital_tune_type;
    }
    return(digital_tune_type);
}

/*******************************************************************************
 *
 *  Function Name : GetDigitalTunePlpList
 *  Description   :
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
STATUS GetDigitalTunePlpList(CORE_CONNECTION *pcc, PLP_INFO *plp_info)
{
    HDI_STATUS status = OK;
    DIGITAL_TUNE_MODE mode = DVB_T2_TERRESTRIAL;
    DIGITAL_LOCK_STATUS digital_status = DIGITAL_FRONT_END_NOT_LOCKED;

    status = HDIGetDigitalTunePlpListXt(mode, pcc->pprod->prod_device.dev_no, &digital_status, plp_info);
    if((status != OK) || (digital_status != DIGITAL_FRONT_END_LOCKED))
    {
        status = NOT_OK;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDigitalTunePlpList",
                                        "num_plp=%d num_common_plp=%d",
                                        plp_info->num_plp,plp_info->num_common_plp));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDigitalTunePlpList","status=%d",status ));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetDigitalTuneTps
 *  Description   :
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
STATUS GetDigitalTuneTps(CORE_CONNECTION *pcc, DIGITAL_TUNE_TPS *tps_info)
{
    STATUS status = OK;

    status = HDIGetDigitalTuneTpsXt(DVB_T2_TERRESTRIAL, pcc->pprod->prod_device.dev_no, tps_info);
    if(tps_info->mode != DVB_T2_TERRESTRIAL)
    {
        status = NOT_OK;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDigitalTuneTps","status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsTuneRequestDvbT2Level1
 *  Description   :
 *
 *  Parameters    : tune_type
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
BOOLEAN IsTuneRequestDvbT2Level1(const DELIVERY_DESC *delivery)
{
    BOOLEAN level1_tune_request = FALSE;

    if((delivery->tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM) ||
    (delivery->tag == (UBYTE)T2_TERRESTRIAL_DELIVERY_TAG) )
    {
        if(delivery->network.t2_terrestrial.plp_id == DVBT2_PLP_ID_UNKNOWN)
        {
            level1_tune_request = TRUE;
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsTuneRequestDvbT2Level1","level1_tune_request=%d", level1_tune_request));
    return (level1_tune_request);
}

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamLevel1
 *  Description   :
 *
 *  Parameters    : pcc, delivery descriptor
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS NewTransportStreamLevel1(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery, USHORT ts_id, USHORT on_id, BOOLEAN ts_ref_valid)
{
    HDI_STATUS tuning_status = NOT_OK;
    XC_FRONTEND_PRODUCER * pprod=NULL;

    if(delivery->tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM)
    {
        SetDigitalTuneType(pcc, DIGITAL_TUNE_L1);
        tuning_status = RequestDTTVLock(pcc, delivery);
    }

    if(tuning_status == OK)
    {
        /* update delivery descriptor in XC_FRONTEND_PRODUCER */
        XCGetLock();
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
        memcpy(&pprod->current_service.delivery, delivery, sizeof(DELIVERY_DESC));
        XCFreeLock();
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewTransportStreamLevel1","tuning_status=%d", tuning_status));
    return tuning_status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessDigialTuneFrontEndLockedLevel1
 *  Description   :
 *
 *  Parameters    : void
 *
 *  Returns       : none
 *
 ******************************************************************************/
static STATUS ProcessDigialTuneFrontEndLockedLevel1(CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;
    PLP_INFO plp_info = {0};
    DIGITAL_TUNE_TPS tps_info;
    DELIVERY_DESC delivery = {0};

    if(pcc != NULL)
    {
        if(GetDigitalTunePlpList(pcc, &plp_info) == OK)
        {
            status = GetDigitalTuneTps(pcc, &tps_info);
            if(status == OK)
            {
                XCGetLock();
                /*get delivery desc*/
                memcpy(&delivery, &((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.delivery, sizeof(DELIVERY_DESC));
                XCFreeLock();
                /* Plp list will contain first common_plp then followed by data plps. So first data plp index is equal to num_common_plp in the list */
                delivery.network.t2_terrestrial.plp_id          = plp_info.plp_ids[plp_info.num_common_plp];
                delivery.network.t2_terrestrial.siso_miso       = DTTVConvertHDIToApiIOMode(tps_info.tps.dvbt2.io_mode);
                delivery.network.t2_terrestrial.guard_interval  = DTTVConvertHDIToApiGuardInterval(tps_info.tps.dvbt2.guard);
                delivery.network.t2_terrestrial.transmission_mode = DTTVConvertHDIToApiCarrierMode(tps_info.tps.dvbt2.carrier_mode);

                SetDigitalTuneType(pcc, DIGITAL_TUNE_PLP);
                status = NewTransportStream(pcc, &delivery, 0, 0, FALSE);
                SetDigitalTuneType(pcc, DIGITAL_TUNE_ALL);
            }
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessDigialTuneFrontEndLockedLevel1","status=%d", status));
    return status;
}

#else /*CORE_DVBT2_SUPPORT*/
BOOLEAN IsTuneRequestDvbT2Level1(const DELIVERY_DESC *delivery)
{
    return FALSE;
}

STATUS NewTransportStreamLevel1(CORE_CONNECTION *pcc, DELIVERY_DESC *delivery, USHORT ts_id, USHORT on_id, BOOLEAN ts_ref_valid)
{
    return NOT_OK;
}

static STATUS ProcessDigialTuneFrontEndLockedLevel1(CORE_CONNECTION *pcc)
{
    return NOT_OK;
}

DIGITAL_TUNE_TYPE GetDigitalTuneType(CORE_CONNECTION *pcc)
{
    return (DIGITAL_TUNE_ALL);
}
#endif /*CORE_DVBT2_SUPPORT*/

void MFN_ClearCurrentTSInfo(XCONNECTION xconn)
{
#ifdef MFN_SCAN
    CURRENT_TS_MFN_LIST *current_ts_info_ptr = NULL;

    if(OK == MFN_LocateSlotOfXconn(xconn ,&current_ts_info_ptr))
    {
       memset(current_ts_info_ptr, 0, sizeof(CURRENT_TS_MFN_LIST));
    }
    else
    {
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MFN_ClearCurrentTSInfo", "Not able to locate Xconnection %d", xconn));
    }
#endif
}

#ifdef MFN_SCAN
/***************************************************************************
 Name:          MFN_LocateSlotOfXconn

 Parameters:    XCONNECTION xconn
                CURRENT_TS_MFN_LIST **current_ts_info_ptr

 Description    If the current Service has MFN support ie additional frequencies,
                and if the xconn of the current service match with global MFN list
                information than return an pointer to found slot containing information
                of current xconn.
 Changes:
 Returns:       OK - Success.
                NOT_OK - Failure
 ***************************************************************************/
static STATUS MFN_LocateSlotOfXconn(XCONNECTION xconn,CURRENT_TS_MFN_LIST **current_ts_info_ptr)
{
    STATUS status = NOT_OK;
    USHORT itr_j;

    for(itr_j = 0;itr_j < MAX_XCONNECTIONS;itr_j++)
    {
        if(f_current_ts_info[itr_j].xconn == xconn)
        {
             *current_ts_info_ptr = &f_current_ts_info[itr_j];
             status = OK;
             break;
        }
    }
    return status;
}

/***************************************************************************
 Name:          MFN_GetFreeSlotOfXconn

 Parameters:    CURRENT_TS_MFN_LIST **current_ts_info_ptr

 Description    If the current Service has MFN support ie additional frequencies,
                and if the xconn of the current service match with global MFN list
                information than return an pointer to found slot to hold information
                of current xconn.
 Changes:
 Returns:       OK - Success.
                NOT_OK - Failure
 ***************************************************************************/
static STATUS MFN_GetFreeSlotOfXconn(CURRENT_TS_MFN_LIST **current_ts_info_ptr)
{
    STATUS status = NOT_OK;
    USHORT itr_j;
    for(itr_j = 0;itr_j < MAX_XCONNECTIONS;itr_j++)
    {
        if(f_current_ts_info[itr_j].xconn == XCONNECTION_INVALID)
        {
             *current_ts_info_ptr = &f_current_ts_info[itr_j];
             status = OK;
             break;
        }
    }
    return status;
}

/***************************************************************************
 Name:          MFN_DestroySlotOfXconnection

 Parameters:    XCONNECTION xconnection

 Description    This function try to clear the slot containing
                the MFN information for specified xconnection.

 Changes:
 Returns:       Void
 ***************************************************************************/
void MFN_DestroySlotOfXconnection(XCONNECTION xconnection)
{
   MFN_ClearCurrentTSInfo(xconnection);
}

#endif /*MFN_SCAN*/

/***************************************************************************
 Name:          MFN_TryNextBestFrequency

 Parameters:    CORE_CONNECTION *pcc

 Description    If the current Service has MFN support ie additional
                frequencies, try the next best frequency if the current
                frequency fails
 Changes:
 Returns:       OK - Success.
                NOT_OK - Failure
 ***************************************************************************/
static STATUS MFN_TryNextBestFrequency(CORE_CONNECTION *pcc)
{
   STATUS ret_status = NOT_OK;
#ifdef MFN_SCAN
   XC_FRONTEND_PRODUCER *pfp;
   DELIVERY_DESC delivery;
   TRANSPORT_REF ts_ref;
   CURRENT_TS_MFN_LIST *current_ts_info_ptr = NULL;

   if (pcc->pprod != NULL)
   {
     pfp = (XC_FRONTEND_PRODUCER *)pcc->pprod;


     if(OK == MFN_LocateSlotOfXconn(pcc->xconnection ,&current_ts_info_ptr))
     {
        if((current_ts_info_ptr != NULL ) &&  (current_ts_info_ptr->num_of_freq != 0))
        {
                current_ts_info_ptr->current_freq_index++;


             /* Wrap around & try again next time. */
                if(current_ts_info_ptr->current_freq_index == current_ts_info_ptr->num_of_freq)
         {
                    current_ts_info_ptr->current_freq_index = MFN_BEST_FREQ_INDEX;

               /* Update any HW or SS status */
               XCGetLock();
               ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.hardware_state = HS_ATTEMPTING_ALTERNATE_FREQ;
               XCFreeLock();

               /* Update service status to App */
               UpdateServiceStatus(pcc);
         }
             /* Try tuning here. */

         delivery = pfp->current_service.delivery;
         ts_ref.transport_stream_id = pfp->current_service.transport_stream_id;
         ts_ref.original_network_id = pfp->current_service.original_network_id;
         ts_ref.valid = pfp->current_service.tsref_valid;
                delivery.network.terrestrial.frequency = current_ts_info_ptr->freq_list[current_ts_info_ptr->current_freq_index];

         ret_status = TuneToTransportStream(&delivery,pcc->xconnection,&ts_ref);

        }
        else
        {
            /*MFN is not there for this frequency better return OK*/
            ret_status = OK;
        }
    }
    }
#endif
   return ret_status;
}

#ifdef FDCA_MULTIPLE_LNB_SUPPORT
void UpdateIFForNorthSouth(DELIVERY_DESC *delivery_desc)
{
    ULONG signal_frequency;
    UBYTE selected_lnb;
    STATUS status = NOT_OK;
    UBYTE lnb_type = 0;
    ULONG intermediate_freq =0;
    ULONG local_osc_frequency = 0;
    UBYTE polarisation = 0;
        if(delivery_desc->tag == SATELLITE_DELIVERY_TAG)
        {
        status = GetLNBNumber(delivery_desc->network.satellite.orbital_position,
        delivery_desc->network.satellite.west_east_flag,
        (ConvertBCD(delivery_desc->network.satellite.frequency) * 10),
        &selected_lnb);

        /* use tuner 0 min frequency */
        if(status == OK)
        {
        lnb_type = lnb_params_ex[selected_lnb].lnb_type;
        polarisation = delivery_desc->network.satellite.polarisation;
        signal_frequency = (ConvertBCD(delivery_desc->network.satellite.frequency) * 10);

        if((lnb_type == LNB_TYPE_NORTH) || (lnb_type == LNB_TYPE_SOUTH) || (lnb_type == LNB_TYPE_DIGITAL_NORTH) || (lnb_type == LNB_TYPE_DIGITAL_SOUTH))
        {
        switch(lnb_type)
            {
            case LNB_TYPE_NORTH :
            {
            if(polarisation == DVB_POLARISATION_H)
            {
            if (signal_frequency >= lnb_params_ex[selected_lnb].switch_point)
            {
            local_osc_frequency = lnb_params_ex[selected_lnb].lo2;
            }
            else
            {
            local_osc_frequency =lnb_params_ex[selected_lnb].lo1;
            }
            }
            else if(polarisation == DVB_POLARISATION_V)
            {
            local_osc_frequency = lnb_params_ex[selected_lnb].lo3;
            }
            }
            break;
            case LNB_TYPE_SOUTH :
            {
            if(polarisation == DVB_POLARISATION_H)
            {
            local_osc_frequency = lnb_params_ex[selected_lnb].lo1;
            }
            else
            {
            local_osc_frequency = lnb_params_ex[selected_lnb].lo2;
            }
            }
            break;
            case LNB_TYPE_DIGITAL_NORTH:
            local_osc_frequency= CLIENT_GetDigitalLnbValues(signal_frequency,lnb_type,polarisation);
            break;
            case LNB_TYPE_DIGITAL_SOUTH:
            local_osc_frequency = CLIENT_GetDigitalLnbValues(signal_frequency,lnb_type,polarisation);
            break;
            default:
            break;
            }
        if(signal_frequency <local_osc_frequency)
        {
        intermediate_freq =local_osc_frequency - signal_frequency;
        }
        else
        {
        intermediate_freq = signal_frequency - local_osc_frequency;
        }
        if(intermediate_freq +OSC_FREQ_LO1 > SW_POINT)
        {
        signal_frequency = intermediate_freq +OSC_FREQ_LO2;
        }
        else
        {
        signal_frequency = intermediate_freq +OSC_FREQ_LO1;
        }
        delivery_desc->network.satellite.frequency = DecimalToBCD(signal_frequency/10);
        }
        }
        }
}
#endif

#ifdef ENABLE_FTM_SUPPORT

/****************************************************************************
 *
 *  Function Name : UpdateFTMInfoInFDCA
 *  Description   : To update FTM commands in FDCA
 *
 *  Arguments In  : port number - FTM port number
 *  Modifies      : Nothing.
 *
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS UpdateFTMInfoInFDCA(UBYTE port_number)
{
    DLD_PL_FTM_CMD_PARAMS ftm_cmd_params;
    STATUS status = NOT_OK;

    if(multiple_lnb_support)
    {
        ftm_cmd_params.port_number = port_number;

        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateFTMInfoInFDCA", "FDCA - ftm port %d ",
                    port_number));

        OSQEasyPost((void *)&ftm_cmd_params, sizeof(DLD_PL_FTM_CMD_PARAMS),
                    DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_FTM_CMD_PARAMS);

        status = OK;
    }

    return status;
}
#endif

STATUS ActionControlHardwareDevices(void *payload)
{
    SVM_PL_HDW_CTRL_ACTION *svm_pl_hdwctrl_action = (SVM_PL_HDW_CTRL_ACTION *)payload;
    LNB_CONFIG_EX   lnb_config_ex;
    XC_FRONTEND_PRODUCER *pprod;
    HDI_STATUS hdi_status = NOT_OK;
    STATUS status = OK;
    VIDEO_STATUS vid_status = {0};

    if (payload == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch (svm_pl_hdwctrl_action->dev_action)
        {
            case HDW_CTRL_ACTION_CLOSE_MEDIA_DEVICES:
            {
                f_all_devices_closed = TRUE;
                hdi_status = RefHDIGetVideoStatus(&vid_status);
                if((OK == hdi_status) && (VIDEO_STOPPED == vid_status.state))
                {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionControlHardwareDevices","Processing HDW_CTRL_ACTION_CLOSE_MEDIA_DEVICES"));
                CORE_APP_PERFORMANCE_MIL_SYS_LOGS("SHIMDEVSHARE_CloseDevices time[%u] IN",OSTimeGet());
                hdi_status = SHIMDEVSHARE_CloseDevices();
                CORE_APP_PERFORMANCE_MIL_SYS_LOGS("SHIMDEVSHARE_CloseDevices time[%u] hdi_status:0x%X OUT",OSTimeGet(),hdi_status);
            }
                else
                {
                    status = STATUS_NOT_HANDLED;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionControlHardwareDevices","Failed-Decoder Device Must Stopped Before Doing This"));
                }
            }
            break;

            case HDW_CTRL_ACTION_OPEN_MEDIA_DEVICES:
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionControlHardwareDevices","Processing HDW_CTRL_ACTION_OPEN_MEDIA_DEVICES"));
                CORE_APP_PERFORMANCE_MIL_SYS_LOGS("SHIMDEVSHARE_ReopenDevices time[%u] IN",OSTimeGet());
                hdi_status = SHIMDEVSHARE_ReopenDevices();
                CORE_APP_PERFORMANCE_MIL_SYS_LOGS("SHIMDEVSHARE_ReopenDevices time[%u] hdi_status:0x%X OUT",OSTimeGet(),hdi_status);
                f_all_devices_closed = FALSE;

            }
            break;

            case HDW_CTRL_ACTION_CLOSE_BLENDER_DEVICES:
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionControlHardwareDevices","Processing HDW_CTRL_ACTION_CLOSE_BLENDER_DEVICES"));
                hdi_status = SHIMDEVSHARE_BlenderRelease();
            }
            break;

            case HDW_CTRL_ACTION_OPEN_BLENDER_DEVICES:
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionControlHardwareDevices","Processing HDW_CTRL_ACTION_OPEN_BLENDER_DEVICES"));
                hdi_status = SHIMDEVSHARE_BlenderReInit();
            }
            break;

            default:
            {
                hdi_status = ILLEGAL_PARAMETER;
            }
            break;
        }
    }

    if(status == OK)
    {
        status = (STATUS)hdi_status;
    }

    return status;
}


STATUS SwitchXSystemMode(void *payload)
{
    SVM_PL_SWITCH_XSYSTEM_MODE *svm_switch_xsystem_mode  = (SVM_PL_SWITCH_XSYSTEM_MODE *)payload;
    HDI_STATUS hdi_status = NOT_OK;

    STATUS status = OK;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SwitchXSystemMode","switching xsystem mode"));


    if (payload == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        CORE_APP_PERFORMANCE_MIL_SYS_LOGS("SwitchXSystemMode mode:%s time[%u] IN",
                (svm_switch_xsystem_mode->system_mode == XSYSTEM_APP_MODE)? "XSYSTEM_APP_MODE" : "XSYSTEM_EXTERNAL_APP_MODE",OSTimeGet());

        hdi_status = HDISHIM_SwitchXsystemMode(svm_switch_xsystem_mode->system_mode);

        CORE_APP_PERFORMANCE_MIL_SYS_LOGS("SwitchXSystemMode mode:%s ret_val:0x%x time[%u] OUT",
                (svm_switch_xsystem_mode->system_mode == XSYSTEM_APP_MODE)? "XSYSTEM_APP_MODE" : "XSYSTEM_EXTERNAL_APP_MODE",hdi_status,OSTimeGet());

        if (hdi_status != OK)
        {
            status = STATUS_NOT_HANDLED;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SwitchXSystemMode","HDISHIM_SwitchXsystemMode to %d failed",svm_switch_xsystem_mode->system_mode));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SwitchXSystemMode","HDISHIM_SwitchXsystemMode to %d passed",svm_switch_xsystem_mode->system_mode));
        }
   }

    return status;
}

BOOLEAN IsAllMediaDevicesClosed(void)
{
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsAllMediaDevicesClosed",
        "f_all_devices_closed:%d",f_all_devices_closed));
    return f_all_devices_closed;
}
