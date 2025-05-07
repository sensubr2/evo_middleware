/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : DLD
*  File Name        : NDLDTASK.C
*  Author           : Paul Gallienne
*  Originated       :
*
*  Description      :  Foreground Download Task. Receives and acts on
*                      events from CA.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:   prathimak  $$Date:   Aug 07 2007 11:06:36  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

#ifdef DEBUG
#include "assert.h"
#endif
#include <stdlib.h>
/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdisys.h"
#include "hdivideo.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "apidbm.h"
#include "apihdtv.h"
#include "apiinit.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apirtc.h"
#include "apiofs.h"
#include "locator.h"
#include "apigui.h"
#include "api_ffs.h"

/* XTV includes */
#include "xtv1_037.h"

/*CASM includes*/
#include "xt_t048.h"
#include "apicagen.h"
#include "ca_crypto.h"

/* Nvram includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Intermodule includes */
#include "coretask.h"
#include "coreid.h"
#include "rtc.h"
#include "svmevent.h"
#include "nvmcore.h"
#include "database.h"
#include "xconn.h"
#include "core_cfg.h"
#include "dldevent.h"
#include "dldcore.h"
#include "coredbg.h"
#include "dvb.h"
#include "dbm_if.h"
#include "provmgr.h"
#include "coresock.h"
#include "cmi_cmm.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "sysutils.h"
#ifndef HYBRID_FDCA_USED
#include "client_cfg.h"
#endif

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

/* Intramodule includes */
#include "ndldver.h"
#include "ndldfdca.h"
#include "ndldflsh.h"
#include "ndlderr.h"
#include "ndldcrc.h"
#include "ndldtask.h"
#include "ndldend.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
#include "ndldmgw.h"
#endif
#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
#include "ndldipc.h"
#endif

#ifdef SONY_TV_ENHANCED_MODE_FIX
#include "ed_edid.h"
#include "hdtv.h"
#endif

#undef DLD_TRACE

#ifndef ENABLE_SAFEC_LIB_SUPPORT
#define strncpy_s(dest, dmax, src, n)           strncpy(dest, src, n)
#define memcpy_s(dest, dmax, src, n)            memcpy(dest, src, n)
#define memset_s(s, smax, c, n)                 memset(s, c, n)
#endif

#define STOP_PLAYBACK_WAIT_TIME      (500) /* 5 seconds */
#define STOP_PVR_OPERATION_WAIT_TIME (300)
#define STREAMING_TRANSFER_DELAY_TIME (3000)

#define DLD_WRITE_MAX_WAIT_TIME    (100)

#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
/*Application id handling for PACE BL*/
#define INVALID_APPLICATION_ID       (0)
/*Considering the valid application ids as greater than 0*/
#define VALID_APPLICATION_ID(app_id) (app_id > INVALID_APPLICATION_ID)
#endif

#define MAX_NUMBER_OF_TPS            (5)  /* Maximum number of third
                                           * party softwares that can
                                           * be upgraded in the system
                                           */

#define DLD_WAIT_TICKS      (5)
#define DLD_TRY_TIMES       (3)
#define ONE_SECOND          (100)

#define STRING_TO_ULONG(s,p,base)               strtoul(s,p,base)
#define HEX_BASE                                (16)

extern CORE_CONFIG_PARAMS core_config_params;

#ifdef HYBRID_FDCA_USED
extern UBYTE f_hybrid_fdca_combination;
#endif /* HYBRID_FDCA_USED */

/*
** As per STA-7950, video scan rate value must be specify the scan rate
** in multiples of 0.01 Hz.
*/
#define FDCA_REFRESH_RATE_25HZ       (2500)
#define FDCA_REFRESH_RATE_50HZ       (5000)
#define FDCA_REFRESH_RATE_30HZ       (3000)
#define FDCA_REFRESH_RATE_60HZ       (6000)
#define FDCA_REFRESH_RATE_29_97HZ    (2997)
#define FDCA_REFRESH_RATE_59_94HZ    (5994)
#define FDCA_REFRESH_RATE_24HZ       (2400)
#define FDCA_REFRESH_RATE_23_976HZ   (2398)

/* As per STA-7950, AV port values are define below */
#define FDCA_AV_PORT_DVI             (0x01)
#define FDCA_AV_PORT_HDMI            (0x02)
#define FDCA_AV_PORT_RGBHV           (0x04)
#define FDCA_AV_PORT_YPbPr           (0x08)
#define FDCA_AV_PORT_RCA_COMP        (0x10) /* SD */
#define FDCA_AV_PORT_SVIDEO          (0x20)

/* As per STA-7950, scan mode values are define below */
#define FDCA_SCAN_MODE_INTERLACED    (0x00)
#define FDCA_SCAN_MODE_PROGRESSIVE   (0x01)

/* FDCA SD screen resolution for PAL mode */
#define FDCA_SD_PAL_SCREEN_WIDTH   (720)
#define FDCA_SD_PAL_SCREEN_HEIGHT  (576)

/* FDCA SD screen resolution for NTSC mode */
#define FDCA_SD_NTSC_SCREEN_WIDTH  (720)
#define FDCA_SD_NTSC_SCREEN_HEIGHT (480)

#define MAX_NUM_SSU_LINKAGE          (5)
#define NULL_CONSUMER_XCONNECTION    STARTUP_XCONNECTION

#define FDCA_DEFAULT_DOWNLOAD_TIMEOUT    (5)/*Value Derived from GET IPTV */
#define INVALID_FDCA_TAG        (0xFF)
#define NUM_BYTES_IPV4          (4)

#define NUM_WORD_SIZE            (4)

#define MAX_STB_PROP_DATA_LENGTH    (255)

#define ASCII_ZERO               '0'

#define MOCA_CRYPTO_PASSWORD_LENGTH         (16U)
#define MOCA_CRYPTO_PASSWORD_START_OFFSET   (1)

typedef enum moca_crypto_operation
{
    MOCA_CRYPTO_OPERATION_ENCRYPT,
    MOCA_CRYPTO_OPERATION_DECRYPT
}MOCA_CRYPTO_OPERATION;


/* Extern functions used in this file */
extern STATUS GetDeliveryDescriptor(SERVICE_REF *transport_ref, DELIVERY_DESC *delivery);
extern void GetCurrentDeliveryTag ( UBYTE* delivery_tag );
extern UBYTE ConvertCoreDelTagToApiDelTag(UBYTE core_tag);
extern STATUS UpdateLNBAndDiseqcParamsInFDCA(DELIVERY_DESC *delivery_desc);
extern STATUS SSU_UpdateDownloadTuningTable(DLD_TUNING_TABLE_ENTRY* dld_tuning_table, USHORT tuning_table_size);
extern STATUS GetSTBOpMode(OPERATING_MODES *mode);
extern UBYTE ConvertApiDelTagToCoreTag(UBYTE api_tag);
extern BOOLEAN DeliveryEquivalent(DELIVERY_DESC *delivery_a, DELIVERY_DESC *delivery_b);
extern void UpdateFreqInFDCAFromNITSuppSection(SERVICE_REF *transport_ref, DELIVERY_DESC *delivery_desc);
extern STATUS GetFrontendTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types);
#ifdef FDCA_MULTIPLE_LNB_SUPPORT
extern void UpdateIFForNorthSouth(DLD_DELIVERY_DESC *delivery_des);
#endif /* FDCA_MULTIPLE_LNB_SUPPORT */
#ifdef ENABLE_MEDIA_GATEWAY
extern void HNSMS_IsValidSessionAvailable(BOOLEAN *is_session_valid);
#endif

extern BOOLEAN GetLnb22KHzToneAppPreference(void);
#ifndef HYBRID_FDCA_USED
extern STATUS STORAGE_IsSuperLNBModeActive(_out_ BOOLEAN *is_super_lnb_active);
#endif

extern STATUS GetNITLinkageDescriptor(USHORT network_id,
                               UBYTE        linkage_type,
                               UBYTE*       private_data_buffer,
                               USHORT*      private_data_len,
                               SERVICE_REF* linkage_service);

/* Function prototypes */
STATUS ConvertAPIDiSEqCModeToFDCADiSEqCMode(DISEQC_SWITCH_MODE diseqc_mode, UBYTE *fd_diseqc_mode);
STATUS UpdateFdcaByCheckingDownloadTuningTable(void);
STATUS CheckDownloadTuningTableNextEntry(void);
STATUS ClearDownloadTuningTable(void);
STATUS StartDownloadTuningTableUpdateTimer(ULONG delay);
STATUS ClearDownloadTuningTableUpdateTimer(void);
STATUS SetMoCAFDCAParameters(FDCA_MOCA *moca_fdca_params);
STATUS GetMoCAFDCAParameters(FDCA_MOCA *moca_fdca_params);

/* Static function prototypes */
static void ActionMoCAUpdateParams(DLD_PL_MoCA_UPDATE_PARAMS *moca_params);
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
static void ActionWiFiUpdateParams(WIFI_PARAMS *wifi_params);
#endif
static void CancelDownload(void);
static void InitiateDownload(DOWNLOAD_EMM *payload);
static void ForceDownload(BOOLEAN use_current_emm, DOWNLOAD_EMM *payload, DLD_PL_PERSISTENT_DOWNLOAD *persistent_emm);
static void SyncTask(void);
static BOOLEAN IsNewEmm(DOWNLOAD_EMM *emm);
static void NewNormalDldAvailable(USHORT dld_type);
static void ActionNewStandbyMode(DLD_PL_NEW_STANDBY_MODE *new_standby);
static void ActionImmediateDownload( DLD_PL_IMMEDIATE *payload );
static void ActionStartDldTimerElapsed(void);
static void ActivateNormalFgDownload(void);
static void ActionNewDeliveryDesc(DLD_PL_NEW_DELIVERY_DESC *new_delivery_desc);
static void ActionNewLnbConfig(DLD_PL_NEW_LNB_CONFIG *new_lnb_config);
static void ActionNewLnbExConfig(DLD_PL_NEW_LNB_CONFIG_EX *new_lnb_config);
static void ActionNewComp625Std(DLD_PL_NEW_COMP_STD *new_composite_standard);
static void ActionNewComp525Std(DLD_PL_NEW_COMP_STD *new_composite_standard);
static void ActionNewChannelNumber(DLD_PL_NEW_CHANNEL_NUMBER *new_channel_number);
static void ActionNewChannelMode(DLD_PL_NEW_CHANNEL_MODE *new_channel_mode);
static void ActionNewNit(DLD_PL_NEW_NIT *new_nit);
static void ActionMFNBestFreqUpdate(DLD_PL_MFN_BEST_FREQ *best_freq);
void GetTerrestrialDLDServRef(SERVICE_REF *dld_serv_ref);
static void ActionSetDeliveryType(DLD_PL_NEW_DELIVERY_TYPE *new_delivery_type);
static STATUS StartDldTimer(DLD_DIAG_TYPE dld_type,ULONG delay);
static STATUS ClearDldTimer(void);
static void InitDldTask(void);
static void ActionNewConfigDoc(void);
static BOOLEAN CheckNewDeliveryDescForStorage(UBYTE new_delivery_tag);
static UBYTE ConvertFrontendTypeToFDCATag(FRONTEND_TYPE front_end_types);

/* ULive01505101 : Supporting IP multicast software download through OCT */
#ifdef OCT_USED
static void ActionDLDNewOct(void);
static STATUS ProcessSWDownloadDescriptors(UBYTE *p_section);
static void RetrieveIpInfoAndTimeOut(
                                UBYTE *p_section,
                                USHORT *bits_processed,
                                DLD_DELIVERY_DESC *delivery,
                                UBYTE *source_address_included);
static void RetrieveIPAddress(
                      UBYTE  address_type,
                      UBYTE  *p_section,
                      USHORT *bits_processed,
                      UBYTE  *ip_address);
static BOOLEAN CheckDescAgainstSTBIdentification(
                             UBYTE  *p_section,
                             USHORT  end_of_desc,
                             USHORT *bits_processed);
static STATUS UpdateDldDeliveryTag(UBYTE *delivery_desc_tag);
#endif /* defined OCT_USED */

void UpdateFdcaDiseqc(UBYTE diseqc_port, UBYTE polarisation, UBYTE lnb_band_selection);
static BOOLEAN IsSoftwareUpdateRequired(ULONG tps_id, ULONG tps_current_version, UBYTE *pimg_address);
static STATUS GetSoftwareDownloadMode(UBYTE user_acceptance, SW_DWLD_MODE* mode);
static STATUS CheckForDownloadConfirmation(DOWNLOAD_EMM *payload, PL_DLD_CONFIRM_DOWNLOAD *confirm_download_payload);
#ifdef HYBRID_FDCA_USED
static UBYTE ConvertFDCADelTagToFDCADelBitMask(UBYTE tag);
static BOOLEAN IsValidHybridFdcaCombinationSet(void);
#endif /* HYBRID_FDCA_USED */
static UBYTE ConvertApiTagToFDCATag(UBYTE api_tag);

#ifdef CORE_FDCA_SET_SD_RES_FOR_ALL_PORTS
static STATUS SetSDResForAllPortsinFDCA(DLD_FDCA *fdca);
#endif /* FDCA_MULTIPLE_LNB_SUPPORT */
#ifdef ENABLE_FTM_SUPPORT
static void ActionFTMCommandParams(DLD_PL_FTM_CMD_PARAMS *new_ftm_params);
#endif

static void WriteActivationByteAndVersionToFdca(USHORT downloadtype, USHORT software_version);
static UBYTE GetLoaderActivationByte(UBYTE activation_type);
static STATUS MoCAPerformCryptoOperation(MOCA_CRYPTO_OPERATION operation_type, UBYTE *moca_in_password, UBYTE *moca_out_password);

/* Function exposed */
BOOLEAN ForcedDldImminent(void);

#ifdef ENABLE_BAT_SSU_DBG
void PrintDownloadTuningTable(void);
#endif /* ENABLE_BAT_SSU_DBG */

/* Static data elements */
/* currently saved emm */
static DOWNLOAD_EMM f_current_emm =
    {
        {0, 0, 0, 0, 0},
        0,
        INVALID_DOWNLOAD_TYPE,
        0,
        0,
        0
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
        ,INVALID_APPLICATION_ID
#endif
    };

/* currently saved emm for BL2 */
static DOWNLOAD_EMM f_current_emm_bl2 =
    {
        {0, 0, 0, 0, 0},
        0,
        INVALID_DOWNLOAD_TYPE,
        0,
        0,
        0
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
        ,INVALID_APPLICATION_ID
#endif
    };

/* currently saved emm for BL2 CFG*/
static DOWNLOAD_EMM f_current_emm_bl2cfg =
    {
        {0, 0, 0, 0, 0},
        0,
        INVALID_DOWNLOAD_TYPE,
        0,
        0,
        0
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
        ,INVALID_APPLICATION_ID
#endif
    };

/* currently saved emm for BL3*/
static DOWNLOAD_EMM f_current_emm_bl3 =
    {
        {0, 0, 0, 0, 0},
        0,
        INVALID_DOWNLOAD_TYPE,
        0,
        0,
        0
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
        ,INVALID_APPLICATION_ID
#endif
    };


typedef enum
{
    NORMAL,
    RUNNING,
    COMPLETE
}TUNE_SCAN_STATE;

typedef struct tune_scan_object
{
    USHORT current_index;
    TUNE_SCAN_STATE scan_state;
}TUNE_SCAN_OBJ;

/*CQ 862382:	Updating the modified best frequency in the FDCA for terrestrial spoofing parameters when the original best frequency is down */
static SERVICE_REF f_dld_ser_ref;
static FDLD_INIT_STATE f_init_state = NORMAL_DLD_NOT_AVAILABLE;
static ULONG f_fdld_timer_handle;
static ULONG f_dld_tng_table_update_timer_handle;
static BOOLEAN f_ForcedDldImminent = FALSE;
static BOOLEAN f_Bat_Acquired = FALSE;
static BOOLEAN f_Nit_Acquired = FALSE;

DLD_TUNING_TABLE_ENTRY download_tuning_table[MAX_NUM_SSU_LINKAGE];

TUNE_SCAN_OBJ scan_object =
{
    0,                  /*current_index*/
    NORMAL             /*scan_state*/
};

#ifndef HYBRID_FDCA_USED
static SERVICE_REF f_Super_LNB_TS_Ref = {0, 0, 0};
#endif

/* Non-static data elements */
OS_EVENT *DLD_EV_QUEUE;
OS_EVENT *playback_sem;

#ifdef CORE_DLD_DBG
static void PrintDownloadEMM(DOWNLOAD_EMM *dldemm);
static void PrintFDCAStructure(void);

void PrintDownloadEMM(DOWNLOAD_EMM *dldemm)
{
     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDownloadEMM", "DLD_TRACE Download_type: %u, high_priority: %u, new_ird_core_version: %u",
                    dldemm->download_type,
                    dldemm->high_priority,
                    dldemm->new_ird_core_version));

#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDownloadEMM", "DLD_TRACE Application ID: %u",dldemm->application_id));
#endif

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDownloadEMM", "DLD_TRACE receiver_id.driver_version: %u, receiver_id.hardware_id: %u, receiver_id.ird_core_version: %u, receiver_id.manufacturer_id: %u receiver_id.model_id: %u",
                    dldemm->receiver_id.driver_version,
                    dldemm->receiver_id.hardware_id,
                    dldemm->receiver_id.ird_core_version,
                    dldemm->receiver_id.manufacturer_id,
                    dldemm->receiver_id.model_id));
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintDownloadEMM", "DLD_TRACE switch_on_completion: %u, user_acceptance: %u",
                    dldemm->switch_on_completion,
                    dldemm->user_acceptance));
}
void PrintFDCAStructure(void)
{
    DLD_FDCA curr_fdca;
    UBYTE fdca_bytes[256]     = {0};
    USHORT i = 0;

#ifdef DEBUG_FDCA
    assert(ReadFdca(&curr_fdca) == OK);
#else
    if (ReadFdca(&curr_fdca) != OK)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintFDCAStructure", " Read FDCA returns error"));
    }
#endif
#ifndef ENABLE_BSLCOMM_DEVICE_SUPPORT
    if(NVM_ReadDataFromCoreArea(NVM_FDCA_BASE, NVM_FDCA_LENGTH, &fdca_bytes[0]) == OK)
    {
        for (i = 0; i < NVM_FDCA_LENGTH; i++)
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintFDCAStructure", "%03d => %03d [%02X] ", i, fdca_bytes[i], fdca_bytes[i]));
        }
    }
#else
    DebugFdca();
#endif
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PrintFDCAStructure", " "));
}

#endif

/***************************************************************************
Function Name   : ForegroundDownloadMode
Description     : Determine download type
Pre             : None
Post            : None
Parameters      : Pointer to receiver information is returned
Global Effects  :
Returns         : None
***************************************************************************/
BOOLEAN ForegroundDownloadMode(void)
{
    return(TRUE);
}

/***************************************************************************
Function Name   : IsNewEmm
Description     : Check if the emm is not same as current emm.
Pre             : None
Post            : start dld emm stored if valid
Parameters      : start_payload (IN) - start dld emm to be stored
Global Effects  : start dld emm stored if valid
Returns         : TRUE if start dld emm was stored (valid), FALSE otherwise
***************************************************************************/
static BOOLEAN IsNewEmm(DOWNLOAD_EMM *emm)
{
    BOOLEAN ret;

#ifdef CORE_DLD_DBG
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNewEmm", "DLD_TRACE IsNewEmm() called\n"));

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNewEmm", "\nDLD_TRACE Current EMM for Main Software is:"));
    PrintDownloadEMM(&f_current_emm);

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNewEmm", "\nDLD_TRACE Current EMM for BL2 is:"));
    PrintDownloadEMM(&f_current_emm_bl2);

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNewEmm", "\nDLD_TRACE Current EMM for BL2 CFG is:"));
    PrintDownloadEMM(&f_current_emm_bl2cfg);

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNewEmm", "\nDLD_TRACE Current EMM for BL3 is:"));
    PrintDownloadEMM(&f_current_emm_bl3);

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNewEmm", "\nDLD_TRACE New EMM received is:"));
    PrintDownloadEMM(emm);
#endif

    /* Check for the download type */
    if (emm->download_type == THIRD_LOADER_DOWNLOAD_TYPE)
    {
        /* Check RX_IDENT for BL3 */
        ret = (f_current_emm_bl3.receiver_id.manufacturer_id != emm->receiver_id.manufacturer_id);
        ret = ret || (f_current_emm_bl3.receiver_id.model_id != emm->receiver_id.model_id);
        ret = ret || (f_current_emm_bl3.receiver_id.hardware_id != emm->receiver_id.hardware_id);
        ret = ret || (f_current_emm_bl3.receiver_id.driver_version != emm->receiver_id.driver_version);
        ret = ret || (f_current_emm_bl3.receiver_id.ird_core_version != emm->receiver_id.ird_core_version);

        /* Check rest of structure for BL3 */
        ret = ret || (f_current_emm_bl3.new_ird_core_version != emm->new_ird_core_version);
        ret = ret || (f_current_emm_bl3.download_type != emm->download_type);
        ret = ret || (f_current_emm_bl3.user_acceptance != emm->user_acceptance);
        ret = ret || (f_current_emm_bl3.switch_on_completion != emm->switch_on_completion);
        ret = ret || (f_current_emm_bl3.high_priority != emm->high_priority);
    }
    else if (emm->download_type == SECOND_LOADER_DOWNLOAD_TYPE)
    {
        /* Check RX_IDENT for BL2 */
        ret = (f_current_emm_bl2.receiver_id.manufacturer_id != emm->receiver_id.manufacturer_id);
        ret = ret || (f_current_emm_bl2.receiver_id.model_id != emm->receiver_id.model_id);
        ret = ret || (f_current_emm_bl2.receiver_id.hardware_id != emm->receiver_id.hardware_id);
        ret = ret || (f_current_emm_bl2.receiver_id.driver_version != emm->receiver_id.driver_version);
        ret = ret || (f_current_emm_bl2.receiver_id.ird_core_version != emm->receiver_id.ird_core_version);

        /* Check rest of structure for BL2 */
        ret = ret || (f_current_emm_bl2.new_ird_core_version != emm->new_ird_core_version);
        ret = ret || (f_current_emm_bl2.download_type != emm->download_type);
        ret = ret || (f_current_emm_bl2.user_acceptance != emm->user_acceptance);
        ret = ret || (f_current_emm_bl2.switch_on_completion != emm->switch_on_completion);
        ret = ret || (f_current_emm_bl2.high_priority != emm->high_priority);
    }
    else if (emm->download_type == BL2CFG_DOWNLOAD_TYPE)
    {
        /* Check RX_IDENT for BL2 CFG */
        ret = (f_current_emm_bl2cfg.receiver_id.manufacturer_id != emm->receiver_id.manufacturer_id);
        ret = ret || (f_current_emm_bl2cfg.receiver_id.model_id != emm->receiver_id.model_id);
        ret = ret || (f_current_emm_bl2cfg.receiver_id.hardware_id != emm->receiver_id.hardware_id);
        ret = ret || (f_current_emm_bl2cfg.receiver_id.driver_version != emm->receiver_id.driver_version);
        ret = ret || (f_current_emm_bl2cfg.receiver_id.ird_core_version != emm->receiver_id.ird_core_version);

        /* Check rest of structure for BL2 CFG */
        ret = ret || (f_current_emm_bl2cfg.new_ird_core_version != emm->new_ird_core_version);
        ret = ret || (f_current_emm_bl2cfg.download_type != emm->download_type);
        ret = ret || (f_current_emm_bl2cfg.user_acceptance != emm->user_acceptance);
        ret = ret || (f_current_emm_bl2cfg.switch_on_completion != emm->switch_on_completion);
        ret = ret || (f_current_emm_bl2cfg.high_priority != emm->high_priority);
    }
    else
    {
        /* Check RX_IDENT for Main Software Download */
        ret = (f_current_emm.receiver_id.manufacturer_id != emm->receiver_id.manufacturer_id);
        ret = ret || (f_current_emm.receiver_id.model_id != emm->receiver_id.model_id);
        ret = ret || (f_current_emm.receiver_id.hardware_id != emm->receiver_id.hardware_id);
        ret = ret || (f_current_emm.receiver_id.driver_version != emm->receiver_id.driver_version);
        ret = ret || (f_current_emm.receiver_id.ird_core_version != emm->receiver_id.ird_core_version);

        /* Check rest of structure of Main Software Download */
        ret = ret || (f_current_emm.new_ird_core_version != emm->new_ird_core_version);
        ret = ret || (f_current_emm.download_type != emm->download_type);
        ret = ret || (f_current_emm.user_acceptance != emm->user_acceptance);
        ret = ret || (f_current_emm.switch_on_completion != emm->switch_on_completion);
        ret = ret || (f_current_emm.high_priority != emm->high_priority);
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNewEmm", "DLD_TRACE IsNewEmm() returns: %u", ret));
    return(ret);
}

/***************************************************************************
Function Name   : SyncTask
Description     : Synchronises the download task
Pre             : Operating System running
Post            : Task synchronised
Parameters      : None
Global Effects  : Semaphore 'task_sync_sem'
Returns         : None
***************************************************************************/
static void SyncTask(void)
{
    UBYTE os_err;

    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(task_sync_sem);
}

/***************************************************************************
Function Name   : InitDldTask
Description     : Initialise the download task
Pre             : Micro-controller initialised
Post            :
Parameters      :
Global Effects  :
Returns         : None
***************************************************************************/
static void InitDldTask(void)
{
    UBYTE *flash_header_addr = NULL;
    FLASH_HDR flash_hdr = {0};
    BOOLEAN valid_flash_hdr = FALSE;
    BOOLEAN is_flash_hdr_fdca_valid = FALSE;
    DLD_FDCA fdca = {0};
    USHORT bytes_used = 0;
    UBYTE fdca_block_from_flash[NVM_FDCA_LENGTH] = {0};
    UBYTE fdca_block_from_nvram[NVM_FDCA_LENGTH] = {0};
    ULONG flash_crc = 0;
    ULONG nvram_crc = 0;
    BOOLEAN flash_header_device_supported = TRUE;
#ifdef HYBRID_FDCA_USED
    BOOLEAN valid_hybrid_combination = FALSE;
#endif


#ifdef ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
    flash_header_device_supported = FALSE;
#endif

    /* If fdca corrupt fix it with last_dld_fdca from flash header if valid */
#ifdef HYBRID_FDCA_USED
    valid_hybrid_combination =  IsValidHybridFdcaCombinationSet();

    if ((TRUE == valid_hybrid_combination) && (ReadFdca(&fdca) != OK))
#else /* !HYBRID_FDCA_USED*/

    if (ReadFdca(&fdca) != OK)
#endif
    {
        if(TRUE == flash_header_device_supported)
        {
            /* FDCA is corrupted, so read it from flash header */
            GetSoftwareFlashAddr(&flash_header_addr);
            valid_flash_hdr = ValidFlashHeader(flash_header_addr, &flash_hdr);

        if ( (valid_flash_hdr) && IsFlashHeaderFdcaValid(&flash_header_addr[FDCA_START_OFFSET_IN_FLASH_HEADER], flash_hdr.last_dld_fdca.crc))
        {
            is_flash_hdr_fdca_valid = TRUE;
        }
        /* If MRS flash header or FDCA copy is not valid then the FDCA copy will be taken from
           BL2 flash header as both contains the same copy of FDCA */
        if (is_flash_hdr_fdca_valid != TRUE)
        {
            if (GetBL2FlashAddr(&flash_header_addr) == OK)
            {
                valid_flash_hdr = ValidFlashHeader(flash_header_addr, &flash_hdr);
                if ( (valid_flash_hdr) && IsFlashHeaderFdcaValid(&flash_header_addr[FDCA_START_OFFSET_IN_FLASH_HEADER], flash_hdr.last_dld_fdca.crc))
                {
                    is_flash_hdr_fdca_valid = TRUE;
                }
            }
        }

        if (is_flash_hdr_fdca_valid == TRUE)
        {

#ifndef ENABLE_BSLCOMM_DEVICE_SUPPORT
            /*
              * This is added to set the defualt value to 0xFF as the Loader always keeps FDCA default unused values as oxFF,
              * we should not over write this with 0x00 hence the DEFAULT_FDCA_BYTE is defined as 0xFF and set to the
              * FDCA block.
              */
            memset_s(&fdca_block_from_flash, NVM_FDCA_LENGTH, DEFAULT_FDCA_BYTE, NVM_FDCA_LENGTH);

            FdcaToBytes(&flash_hdr.last_dld_fdca, &fdca_block_from_flash[0], &bytes_used);

            CalculateCrc(&fdca_block_from_flash[0], (ULONG)NVM_FDCA_LENGTH-4, &flash_crc);

            (void)memcpy_s(&fdca, sizeof(DLD_FDCA), &flash_hdr.last_dld_fdca, sizeof(DLD_FDCA));
#endif

#ifdef CORE_FDCA_SET_SD_RES_FOR_ALL_PORTS
                (void)SetSDResForAllPortsinFDCA(&fdca);
#endif
                /* Update Flash Header Contents into FDCA */
                (void)WriteFdca(&fdca);

                /* validate the fdca by doing crc check */
                if (NVM_ReadDataFromCoreArea(NVM_FDCA_BASE, NVM_FDCA_LENGTH, &fdca_block_from_nvram[0]) == OK)
                {
                    CalculateCrc(&fdca_block_from_nvram[0], (ULONG)NVM_FDCA_LENGTH-4, &nvram_crc);

                    if (flash_crc != nvram_crc)
                    {
                        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "InitDldTask", "CRC Check Failed !!! "));
                    }
                }
                else
                {
                    DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "InitDldTask", "NVRAM Read Failed !!! "));
                }
            }
        }
        else
        {
            /* Read FDCA failure - since Flash header device is not supported, FDCA cannot be read from FH as well */
            DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "InitDldTask", "Read FDCA failure - since Flash header device is not supported, FDCA cannot be read from FH as well"));
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "InitDldTask", "Read FDCA Success !!! "));
#ifdef CORE_FDCA_SET_SD_RES_FOR_ALL_PORTS
        if(OK == SetSDResForAllPortsinFDCA(&fdca))
        {
            (void)WriteFdca(&fdca);
        }
#endif

    }
/*Reg. handle to get NULL consumer update from SVM, required for IP Client software download*/
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
    DLDMGW_Init();
#endif

    /* Create sem */
    playback_sem = OSSemCreate(0);

    /* Initialize software download EMM persistence */
    APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INIT, NULL);
}

#ifdef HYBRID_FDCA_USED
/***************************************************************************
Function Name   : IsValidHybridFdcaCombinationSet
Description     : This function checks combination is valid or not
Parameters:     : void
Returns         : TRUE - combination is valid
                  FALSE - combination is invalid
***************************************************************************/
static BOOLEAN IsValidHybridFdcaCombinationSet(void)
{
    UBYTE fdca_delivery_bit_mask = f_hybrid_fdca_combination; /* no of delivery desc supported */
    UBYTE no_of_del_desc_types_supported = 0;
    BOOLEAN valid_combination = TRUE;
    USHORT divide_by_zero = 0;

    while (fdca_delivery_bit_mask != 0)
    {
        no_of_del_desc_types_supported += (fdca_delivery_bit_mask & 0x01);
        fdca_delivery_bit_mask = fdca_delivery_bit_mask >> 1;
    }

    if ( (f_hybrid_fdca_combination == 0) ||
         (no_of_del_desc_types_supported > MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA) ||
         ( (f_hybrid_fdca_combination & FDCA_DELIVERY_IPTV_BIT_MASK) &&
         ( (f_hybrid_fdca_combination) & (~FDCA_DELIVERY_IPTV_BIT_MASK) ) ) )
    {
        valid_combination = FALSE;
        DLD_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "InitDldTask", "Not a valid Hybdrid Combination Set - Box Crashes !!! "));

        /* Not a valid combination ,so let the box crash at this point itself */
        divide_by_zero = 10/0;
    }

    return valid_combination;
}

/***************************************************************************
Function Name   : ConvertFDCADelTagToFDCADelBitMask
Description     : This function converts delivery tag to delivery mask
Parameters:     : [IN] tag     delivery tag
Returns         : delivery_mask
***************************************************************************/
static UBYTE ConvertFDCADelTagToFDCADelBitMask(UBYTE tag)
{
    UBYTE delivery_mask = 0;

    switch(tag)
    {
        case FD_DELIVERY_TAG_SATELLITE:
            delivery_mask = FDCA_DELIVERY_SATELLITE_BIT_MASK;
            break;

        case FD_DELIVERY_TAG_CABLE:
            delivery_mask = FDCA_DELIVERY_CABLE_BIT_MASK;
            break;

        case FD_DELIVERY_TAG_TERRESTRIAL:
            delivery_mask = FDCA_DELIVERY_TERRESTRIAL_BIT_MASK;
            break;

        case FD_DELIVERY_TAG_IPTV:
            delivery_mask = FDCA_DELIVERY_IPTV_BIT_MASK;
            break;

        case FD_DELIVERY_TAG_IP_MULTICAST:
            delivery_mask = FDCA_DELIVERY_IP_MULTICAST_BIT_MASK;
            break;

        case FD_DELIVERY_TAG_IMLM:
            delivery_mask = FDCA_DELIVERY_IMLM_BIT_MASK;
            break;

        case FD_DELIVERY_TAG_TFTP:
            delivery_mask = FDCA_DELIVERY_TFTP_BIT_MASK;
            break;

        default:
            break;
    }

    return delivery_mask;
}
#endif /* HYBRID_FDCA_USED */

/***************************************************************************
Function Name   : IsDownloadEMMValid
Description     : This function checks the validity of the download EMM
				  by comparing the download version mention in the EMM
				  against the existing versions of the images (BL2/MRS/BL3). The
				  download is considered valid if the versions differ, indicating
				  new version of MRS/BL2/BL3
Parameters:     : [IN] DOWNLOAD_EMM* payload => The download EMM
				  [OUT] BOOLEAN *flash_hdr_valid => TRUE if MRS flash header
				  	    is valid else FALSE
 				  [OUT] BOOLEAN *bl2_flash_hdr_valid => TRUE if BL2 flash header
				  	    is valid else FALSE
				  [OUT] BOOLEAN *bl2cfg_flash_hdr_valid => TRUE if BL2 CFG flash header
				  	    is valid else FALSE
				  [OUT] BOOLEAN *bl3_flash_hdr_valid => TRUE if BL3 flash header
				  	    is valid else FALSE
				  [OUT] USHORT *mrs_sversion => Returns the existing MRS version
				  [OUT] USHORT *bl2_sversion => Returns the existing BL2 version
				  [OUT] USHORT *bl2cfg_sversion => Returns the existing BL2CFG version
				  [OUT] USHORT *bl3_sversion => Returns the existing BL3 version

Global Effects  :
Returns         : TRUE if the download EMM is valid else FALSE
***************************************************************************/
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
static BOOLEAN IsDownloadEMMValid(DOWNLOAD_EMM* payload,BOOLEAN *flash_hdr_valid,
                                  BOOLEAN *bl2_flash_hdr_valid,BOOLEAN *bl2cfg_flash_hdr_valid,BOOLEAN *bl3_flash_hdr_valid,
                                  USHORT *bl2_sversion,USHORT *mrs_sversion, USHORT *bl2cfg_sversion, USHORT *bl3_sversion)
#else
static BOOLEAN IsDownloadEMMValid(DOWNLOAD_EMM* payload,BOOLEAN *flash_hdr_valid,
                                  BOOLEAN *bl2_flash_hdr_valid,USHORT *bl2_sversion,USHORT *mrs_sversion)
#endif
{
    UBYTE *flash_header_addr;
    FLASH_HDR flash_hdr;
    UBYTE *bl2_flash_header_addr;
    FLASH_HDR bl2_flash_hdr;
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    UBYTE *bl2cfg_flash_header_addr;
    FLASH_HDR bl2cfg_flash_hdr;
#endif
    BOOLEAN download_valid = FALSE;
    BOOLEAN flash_header_valid = FALSE;
    BOOLEAN bl2_flash_header_valid = FALSE;

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    BOOLEAN bl2cfg_flash_header_valid = FALSE;
    BOOLEAN bl3_flash_header_valid = FALSE;
#endif

    /* Only download if software different from currently in flash */
    GetSoftwareFlashAddr(&flash_header_addr);
    /* Flash header validity check is done*/
    flash_header_valid = ValidFlashHeader(flash_header_addr, &flash_hdr);

    if(((payload->download_type == MAIN_RESIDENT_SOFTWARE_DOWNLOAD_TYPE) || (payload->download_type == DISASTER_MAIN_SOFTWARE_DOWNLOAD_TYPE)) &&
#ifdef ALLOW_INCREMENTAL_SIGNING_VERSION_ONLY
        (payload->new_ird_core_version > flash_hdr.software_version_id)&&
#else
        (payload->new_ird_core_version != flash_hdr.software_version_id)&&
#endif

        (flash_header_valid))
    {
        if(mrs_sversion != NULL)
        {
            *mrs_sversion = flash_hdr.software_version_id;
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsDownloadEMMValid","DLD_TRACE FLASH Header Values for Main Software version: %u",*mrs_sversion));
        }
        download_valid = TRUE;
    }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    else if(payload->download_type == BL2CFG_DOWNLOAD_TYPE)
    {
            /*If seperate flash header is not present for BL2, fetch the BL2 version from common flash header*/
            if((flash_header_valid) &&
                (payload->new_ird_core_version != flash_hdr.software_version_id_bl2cfg))
            {
                if(bl2cfg_sversion != NULL)
                {
                    *bl2cfg_sversion = flash_hdr.software_version_id_bl2cfg;
                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsDownloadEMMValid","DLD_TRACE FLASH Header Values for BL2cCFG: %u",*bl2cfg_sversion));
                }
                download_valid = TRUE;
            }
    }
    else if(payload->download_type == THIRD_LOADER_DOWNLOAD_TYPE)
    {
        /*If seperate flash header is not present for BL3, fetch the BL3 version from common flash header*/
        if((flash_header_valid) &&
           (payload->new_ird_core_version != flash_hdr.software_version_id_bl3))
        {
            if(bl3_sversion != NULL)
            {
                *bl3_sversion = flash_hdr.software_version_id_bl3;
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsDownloadEMMValid","DLD_TRACE FLASH Header Values for BL3: %u",*bl3_sversion));
            }
            download_valid = TRUE;
        }
    }
#endif
    else if(payload->download_type == SECOND_LOADER_DOWNLOAD_TYPE)
    {
        if(GetBL2FlashAddr(&bl2_flash_header_addr) == OK)
        {
            bl2_flash_header_valid = ValidFlashHeader(bl2_flash_header_addr, &bl2_flash_hdr);
            if(bl2_flash_header_valid == TRUE)
            {
#ifdef ALLOW_INCREMENTAL_SIGNING_VERSION_ONLY
                if(payload->new_ird_core_version > bl2_flash_hdr.software_version_id)
#else
                if(payload->new_ird_core_version != bl2_flash_hdr.software_version_id)
#endif
                {
                    if(bl2_sversion != NULL)
                    {
                        *bl2_sversion = bl2_flash_hdr.software_version_id;
                        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsDownloadEMMValid","DLD_TRACE FLASH Header Values for BL2: %u",*bl2_sversion));
                    }
                    download_valid = TRUE;
                }
            }
            else
            {
                /*This else part is for mrsr 3-1 requirement in HDI-DSN-172*/
                download_valid = TRUE;
                /*Making this True forcefully as we have to initiate the download even if flash header is invalid*/
                bl2_flash_header_valid = TRUE;
            }
        }
        else
        {
            /*If seperate flash header is not present for BL2, fetch the BL2 version from common flash header*/
            if((flash_header_valid) &&
               (payload->new_ird_core_version != flash_hdr.software_version_id_bl2))
            {
                if(bl2_sversion != NULL)
                {
                    *bl2_sversion = flash_hdr.software_version_id_bl2;
                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsDownloadEMMValid","DLD_TRACE FLASH Header Values for BL2: %u",*bl2_sversion));
                }
                download_valid = TRUE;
            }
        }
    }


    if(flash_hdr_valid != NULL)
    {
        *flash_hdr_valid = flash_header_valid;
    }

    if(bl2_flash_hdr_valid != NULL)
    {
        *bl2_flash_hdr_valid = bl2_flash_header_valid;
    }

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    if(bl2cfg_flash_hdr_valid != NULL)
    {
        *bl2cfg_flash_hdr_valid = bl2cfg_flash_header_valid;
    }
    if(bl3_flash_hdr_valid != NULL)
    {
        *bl3_flash_hdr_valid = bl3_flash_header_valid;
    }
#endif



    return download_valid;
}

/***************************************************************************
Function Name   : GetLoaderActivationByte
Description     : Calculate the Activation byte and return
Parameters      : payload (IN) - activation_type
Global Effects  :
Returns         : UBYTE
***************************************************************************/
static UBYTE GetLoaderActivationByte(UBYTE activation_type)
{
    UBYTE generic_activation_byte = DLD_ACTIVATE_DLD;

    switch(activation_type)
    {
        case DLD_INIT_NONE:
            generic_activation_byte = generic_activation_byte | DLD_INIT_NONE;
            break;

        case DLD_INIT_AUTO:
            generic_activation_byte = generic_activation_byte | DLD_INIT_AUTO;
            break;

        case DLD_INIT_MANUAL:
            generic_activation_byte = generic_activation_byte | DLD_INIT_MANUAL;
            break;

        case DLD_INIT_FORCED_NORMAL:
            generic_activation_byte = generic_activation_byte | DLD_INIT_FORCED_NORMAL;
            break;

        case DLD_INIT_APP_NORMAL:
            generic_activation_byte = generic_activation_byte | DLD_INIT_APP_NORMAL;
            break;

        case DLD_INIT_FORCED_STANDBY:
#ifndef DLD_STANDBY_LOADER_NOT_SUPPORTED
            generic_activation_byte = generic_activation_byte | DLD_INIT_FORCED_STANDBY;
#else
            generic_activation_byte = generic_activation_byte | DLD_INIT_FORCED_NORMAL;
#endif /* DLD_STANDBY_LOADER_NOT_SUPPORTED */
            break;

        case DLD_INIT_APP_STANDBY:
#ifndef DLD_STANDBY_LOADER_NOT_SUPPORTED
            generic_activation_byte = generic_activation_byte | DLD_INIT_APP_STANDBY;
#else
            generic_activation_byte = generic_activation_byte | DLD_INIT_FORCED_NORMAL;
#endif /* DLD_STANDBY_LOADER_NOT_SUPPORTED */
            break;

        default : /* 0x00-0x06, 0x0e-0x0f reserved */
            break;
    }

    return generic_activation_byte;
}

static void ForceDownload(BOOLEAN use_current_emm, DOWNLOAD_EMM *payload, DLD_PL_PERSISTENT_DOWNLOAD *persistent_emm)
{
    DLD_FDCA fdca;
    OPERATING_MODES op_mode;
    UBYTE generic_activation_byte;
    STATUS status,status_pvr_stop;
    UBYTE err;
#if defined (NO_DISEQC_LOADER) && defined (HYBRID_FDCA_USED)
    UBYTE delivery_tag_index = 0;
#endif /* HYBRID_FDCA_USED && NO_DISEQC_LOADER */
#ifdef SONY_TV_ENHANCED_MODE_FIX
    VIDEO_MODE mode = {0};
#endif
    SVM_PL_SYNC_RETURN returned_payload = {0};
    ULONG ret_ev;

    /*
    ** Set flag so new Xconnections are not started
    ** while we wait to close the current ones
    */
    f_ForcedDldImminent = TRUE;

    /*
    ** Try to close current playback and then other xconn's
    ** We are not really worried if this actually happens
    ** cos' we are gonna have to do a forced dld anyway...
    */
#ifndef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
    status = App_StopPlayback();
#ifdef ENABLE_MEDIA_GATEWAY
    /*Stops all Pvr Operations */
    status_pvr_stop=App_StopAllPvrOperations();
#endif
    if (status == OK
#ifdef ENABLE_MEDIA_GATEWAY
        || status_pvr_stop == OK
#endif
        )
    {
        /*
        ** wait for EPG to stop playback.
        ** Sem posted back in APIConfirmPlaybackStopped()
        */
        OSSemPend(playback_sem, STOP_PLAYBACK_WAIT_TIME, &err);
    }

    /*
    ** Stop all XConnections - Playback should be stopped already but it can't hurt to stop everything
    ** Only need to stop and not free as we are about to reset the STB
    */
    StopRecXConnections();

    /* Delay 2 sec to allow PSC to handle stop xconns */
    OSTimeDly(200);

#else /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
     /* App task has to stop all live and recordings. Plus tata speific logic to tune to
        home tp service on both the tuners */
    OSQEasyPostSync(NULL,
                    0,
                    APP_EV_QUEUE,
                    DLD_TASK,
                    APP_TASK,
                    EV_FORCED_SOFTWARE_DOWNLOAD,
                    &ret_ev,
                    &returned_payload,
                    sizeof(returned_payload));
    OSTimeDly(800);
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
    if (use_current_emm == TRUE && payload != NULL)
    {
        /* Update diagnostics*/
        if(payload->download_type == SECOND_LOADER_DOWNLOAD_TYPE)
        {
            SetDiagnosticStatus(DLD_DIAG_BL2,DLD_RUNNING);
            SetDiagnosticVersion(DLD_DIAG_BL2,f_current_emm_bl2.new_ird_core_version);
        }
        else if(payload->download_type == THIRD_LOADER_DOWNLOAD_TYPE)
        {
            SetDiagnosticStatus(DLD_DIAG_BL3,DLD_RUNNING);
            SetDiagnosticVersion(DLD_DIAG_BL3,f_current_emm_bl3.new_ird_core_version);
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ForceDownload", "\nSetDiagnosticStatus DLD_RUNNING version[0x%04X]",f_current_emm_bl3.new_ird_core_version));
        }
        else if(payload->download_type == BL2CFG_DOWNLOAD_TYPE)
        {
            SetDiagnosticStatus(DLD_DIAG_BL2CFG,DLD_RUNNING);
            SetDiagnosticVersion(DLD_DIAG_BL2CFG,f_current_emm_bl2cfg.new_ird_core_version);
        }
        else
        {
            SetDiagnosticStatus(DLD_DIAG_MRS,DLD_RUNNING);
            SetDiagnosticVersion(DLD_DIAG_MRS,f_current_emm.new_ird_core_version);
        }
     }

    /* Set parameters for foreground download software */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    ReadFdca(&fdca);
#endif

#ifdef SONY_TV_ENHANCED_MODE_FIX
    /*
     * If STB resolution is set to AUTO/4K and TV setting is enhanced mode then loader screens are not being shown during download.
     * To fix above issue, we are setting 1080 resolution before rebooting STB to take download.
     * This will not change MW resolution set in NVRAM. https://jira01.engit.synamedia.com/browse/IPDTH-48911
    */
    if ( (fdca.horz_resolution == 1920) &&
         (fdca.vert_resolution == 1080) )
    {
        mode.resolution = DR_1920X1080I;
        mode.refresh_rate = RF_50HZ;
        HDTVSetResolution((DEVICE_NO)0,HDMI,mode,FALSE);
    }
#endif

    /* Check for the current standby mode */
    (void)GetSTBOpMode(&op_mode);
    if (op_mode == STANDBY_MODE)
    {
        generic_activation_byte = GetLoaderActivationByte(DLD_INIT_FORCED_STANDBY);
    }
    else
    {
        generic_activation_byte = GetLoaderActivationByte(DLD_INIT_FORCED_NORMAL);
    }

    /* Update fdca based on current EMM stored in ram */
    if (use_current_emm == TRUE && payload != NULL)
    {
        /* Update FDCA for Main Software download */
        if(f_current_emm.download_type != INVALID_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader1 = f_current_emm.new_ird_core_version;
            fdca.activation_byte_loader1 = generic_activation_byte;
        }

        /* Update FDCA for BL2 download */
        if(f_current_emm_bl2.download_type != INVALID_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader2 = f_current_emm_bl2.new_ird_core_version;
            fdca.activation_byte_loader2 = generic_activation_byte;
        }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
        /* Update FDCA for BL3 download */
        if(f_current_emm_bl3.download_type != INVALID_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader4 = f_current_emm_bl3.new_ird_core_version;
            fdca.activation_byte_loader4 = generic_activation_byte;
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ForceDownload", "\nfdca.sw_upgrade_version_loader4[0x%04X]",fdca.sw_upgrade_version_loader4));
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ForceDownload", "\nfdca.activation_byte_loader4[0x%04X]",fdca.activation_byte_loader4));
        }
        /* Update FDCA for BL2 CFG download */
        if(f_current_emm_bl2cfg.download_type != INVALID_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader3 = f_current_emm_bl2cfg.new_ird_core_version;
            fdca.activation_byte_loader3 = generic_activation_byte;
        }
#endif
    }
    /* Update fdca based on persistent EMM stored in flash */
    else if (persistent_emm != NULL)
    {
        /* Update FDCA for Main Software download */
        if(persistent_emm->emm_params.dl_emm_info[SW_DWLD_PRIMARY].dl_sw_type != INVALID_DOWNLOAD_TYPE &&
            persistent_emm->emm_params.dl_emm_info[SW_DWLD_PRIMARY].dl_sw_type == MAIN_RESIDENT_SOFTWARE_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader1 = persistent_emm->emm_params.dl_emm_info[SW_DWLD_PRIMARY].dl_sw_version;
            fdca.activation_byte_loader1 = generic_activation_byte;
        }

        /* Update FDCA for BL2 download */
        if(persistent_emm->emm_params.dl_emm_info[SW_DWLD_SECONDARY].dl_sw_type != INVALID_DOWNLOAD_TYPE &&
            persistent_emm->emm_params.dl_emm_info[SW_DWLD_SECONDARY].dl_sw_type == SECOND_LOADER_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader2 = persistent_emm->emm_params.dl_emm_info[SW_DWLD_SECONDARY].dl_sw_version;
            fdca.activation_byte_loader2 = generic_activation_byte;
        }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
        /* Update FDCA for BL3 download */
        if(persistent_emm->emm_params.dl_emm_info[SW_DWLD_BL3].dl_sw_type != INVALID_DOWNLOAD_TYPE &&
            persistent_emm->emm_params.dl_emm_info[SW_DWLD_BL3].dl_sw_type == THIRD_LOADER_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader4 = persistent_emm->emm_params.dl_emm_info[SW_DWLD_BL3].dl_sw_version;
            fdca.activation_byte_loader4 = generic_activation_byte;
        }

        /* Update FDCA for BL2 CFG download */
        if(persistent_emm->emm_params.dl_emm_info[SW_DWLD_BL2CFG].dl_sw_type != INVALID_DOWNLOAD_TYPE &&
            persistent_emm->emm_params.dl_emm_info[SW_DWLD_BL2CFG].dl_sw_type == BL2CFG_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader3 = persistent_emm->emm_params.dl_emm_info[SW_DWLD_BL2CFG].dl_sw_version;
            fdca.activation_byte_loader3 = generic_activation_byte;
        }
#endif
    }

#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
    if (use_current_emm == TRUE && payload != NULL)
    {
        /*CQ1299961: Update FDCA for application id*/
        if(VALID_APPLICATION_ID(payload->application_id))
        {
            fdca.application_id = payload->application_id;
        }
    }
#endif
    /* Clear the download EMM info from persistence */
    if (APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INFO_REMOVE, NULL) != OK)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ForceDownload", "Software download EMM persistence is either not present or remove failed"));
    }
    /* Update FDCA with activation byte */
    WriteFdca(&fdca);

#ifdef NO_DISEQC_LOADER
#error
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    ReadFdca(&fdca);
#endif
#ifdef HYBRID_FDCA_USED
    while(delivery_tag_index < MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA)
    {
        if( (f_hybrid_fdca_combination & FDCA_DELIVERY_SATELLITE_BIT_MASK) &&
            (FD_DELIVERY_TAG_SATELLITE == fdca.delivery[delivery_tag_index].tag) )
        {
            DldRequestSatLock(&fdca.delivery[delivery_tag_index]);
            OSTimeDly(DLD_FDCA_RESET_TIME);
            break;
        }
        delivery_tag_index++;
    }
#else /* !HYBRID_FDCA_USED */
    if ( fdca.delivery.tag == DT_SAT_DELIVERY_SYSTEM )
    {
        DldRequestSatLock(&fdca.delivery);
        OSTimeDly(DLD_FDCA_RESET_TIME);
    }
#endif /* HYBRID_FDCA_USED */
#endif /* NO_DISEQC_LOADER */
    if(UpdateFdcaByCheckingDownloadTuningTable() != OK)
    {
        /* Repeatedly try to reset */
        for(;;)
        {
#ifdef CORE_DLD_DBG
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "DLD_TRACE: Updated FDCA values before Reset:"));
            PrintFDCAStructure();
#endif
            HDIResetSTB();
            OSTimeDly(DLD_RESET_TIME * OS_TICK);
        }

    /* Should never get here */
    }
}

/***************************************************************************
Function Name   : CancelDownload
Description     : Cancel the previous request to initate sw download
Pre             :
Post            :
Parameters      : None
Global Effects  : Cancels the alarm to download software
Returns         : None
***************************************************************************/
static void CancelDownload(void)
{
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CancelDownload", "f_init_state = %d", f_init_state));

    /* Cancel the timer */
    (void)TimerClearTimerEx(DLD_TASK, f_fdld_timer_handle);

    /* Go back one state to indicate a new normal dld is available */
    f_init_state = NORMAL_DLD_NOT_AVAILABLE;

    /* Update diagnostics */
    if(f_current_emm_bl2.download_type != INVALID_DOWNLOAD_TYPE)
    {
        SetDiagnosticStatus(DLD_DIAG_BL2,DLD_IDLE);
        memset_s((void*)&f_current_emm_bl2, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
        f_current_emm_bl2.download_type= INVALID_DOWNLOAD_TYPE;
    }
    else if(f_current_emm_bl2cfg.download_type != INVALID_DOWNLOAD_TYPE)
    {
        SetDiagnosticStatus(DLD_DIAG_BL2CFG,DLD_IDLE);
        memset_s((void*)&f_current_emm_bl2cfg, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
        f_current_emm_bl2cfg.download_type = INVALID_DOWNLOAD_TYPE;
    }
    else if(f_current_emm_bl3.download_type != INVALID_DOWNLOAD_TYPE)
    {
        SetDiagnosticStatus(DLD_DIAG_BL3, DLD_IDLE);
        memset_s((void*)&f_current_emm_bl3, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
        f_current_emm_bl3.download_type = INVALID_DOWNLOAD_TYPE;
    }
    else
    {
        SetDiagnosticStatus(DLD_DIAG_MRS,DLD_IDLE);
        memset_s((void*)&f_current_emm, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
        f_current_emm.download_type = INVALID_DOWNLOAD_TYPE;
    }

    return;
}

/***************************************************************************
Function Name   : InitiateDownload
Description     : If 'forced' and suitable - trigger now
                  If 'normal' and suitable - begin normal dld ini' sequence
Pre             :
Post            :
Parameters      : payload (IN) - EMM payload indicating download required
Global Effects  : Modifies FDCA, Reset STB
Returns         : None
***************************************************************************/
static void InitiateDownload(DOWNLOAD_EMM *payload)
{
    BOOLEAN flash_header_valid = FALSE;
    BOOLEAN bl2_flash_header_valid = FALSE;
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    BOOLEAN bl2cfg_flash_header_valid = FALSE;
    BOOLEAN bl3_flash_header_valid = FALSE;
#endif
    BOOLEAN download_valid = FALSE;
    USHORT software_version = 0;
    USHORT bl2_software_version = 0;
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    USHORT bl2cfg_software_version = 0;
    USHORT bl3_software_version = 0;
#endif
    DOWNLOAD_EMM_OPERATION_PARAM emm_info = {0};

    if(IsNewEmm(payload))
    {
         DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "DLD_TRACE Received new emm"));
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
         download_valid = IsDownloadEMMValid(payload,&flash_header_valid,&bl2_flash_header_valid,&bl2cfg_flash_header_valid,&bl3_flash_header_valid,
                                             &bl2_software_version,&software_version,&bl2cfg_software_version,&bl3_software_version);
        if((TRUE == flash_header_valid)||(TRUE == bl2_flash_header_valid)||(TRUE == bl2cfg_flash_header_valid)||bl3_flash_header_valid)
#else
         download_valid = IsDownloadEMMValid(payload,&flash_header_valid,&bl2_flash_header_valid,
                                             &bl2_software_version,&software_version);

        if((TRUE == flash_header_valid)||(TRUE == bl2_flash_header_valid))
#endif
        {
            if(download_valid == TRUE)
            {
                /* Keep copy to compare with next time based on the download type */
                if (payload->download_type == SECOND_LOADER_DOWNLOAD_TYPE)
                {
                    (void)memcpy_s((void*)&f_current_emm_bl2, sizeof(DOWNLOAD_EMM), (void*)payload, sizeof(DOWNLOAD_EMM));
                }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
                else if(payload->download_type == BL2CFG_DOWNLOAD_TYPE)
                {
                    (void)memcpy_s((void*)&f_current_emm_bl2cfg, sizeof(DOWNLOAD_EMM), (void*)payload, sizeof(DOWNLOAD_EMM));
                }
                else if(payload->download_type == THIRD_LOADER_DOWNLOAD_TYPE)
                {
                    (void)memcpy_s((void*)&f_current_emm_bl3, sizeof(DOWNLOAD_EMM), (void*)payload, sizeof(DOWNLOAD_EMM));
                }
#endif
                else
                {
                    (void)memcpy_s((void*)&f_current_emm, sizeof(DOWNLOAD_EMM), (void*)payload, sizeof(DOWNLOAD_EMM));
                }

                /* Persist software download EMM info */
                emm_info.emm_info_save.dl_sw_type = payload->download_type;
                emm_info.emm_info_save.dl_sw_version = payload->new_ird_core_version;
                if (APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INFO_SAVE, &emm_info) != OK)
                {
                    DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"InitiateDownload", "Failed to save software download EMM"));
                }
#ifdef CORE_DLD_DBG
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "DLD_TRACE: version mismatch, update current emm values."));

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "\nDLD_TRACE Updated EMM for Main Software is:"));
                PrintDownloadEMM(&f_current_emm);

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "\nDLD_TRACE Updated EMM for BL2 is:"));
                PrintDownloadEMM(&f_current_emm_bl2);

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "\nDLD_TRACE Updated EMM for BL2 CFG is:"));
                PrintDownloadEMM(&f_current_emm_bl2cfg);

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "\nDLD_TRACE Updated EMM for BL3:"));
                PrintDownloadEMM(&f_current_emm_bl3);

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "\nDLD_TRACE Current FDCA raw values:"));
                PrintFDCAStructure();
#endif

#ifdef EMM_SWITCH_ON_COMPLETION_USED
                /* Read switch_on_complete and set the value of user_acceptance to relavent value
                   this is only for viasat */
                if (payload->switch_on_completion == 0x03)
                {
                    payload->user_acceptance = 1;
                }
#endif

                /* Check for forced download */
                if(!payload->user_acceptance)
                {
                    ForceDownload(TRUE, payload, NULL);
                }
                else /* New normal download is available */
                {
                    NewNormalDldAvailable(payload->download_type);
                }
            }
            else
            {
                /* Update the current emm copies based on download type */
                if (payload->download_type == SECOND_LOADER_DOWNLOAD_TYPE)
                {
                    /* Update diagnostics */
                    DldError(DLD_DIAG_BL2,DLD_ALREADY_IN_FLASH);
                    SetDiagnosticStatus(DLD_DIAG_BL2,DLD_ABORTED);
                    f_current_emm_bl2.download_type = INVALID_DOWNLOAD_TYPE;
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
                    f_current_emm_bl2.application_id = INVALID_APPLICATION_ID;
#endif
                }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
                else if (payload->download_type == THIRD_LOADER_DOWNLOAD_TYPE)
                {
                    /* Update diagnostics */
                    DldError(DLD_DIAG_BL3,DLD_ALREADY_IN_FLASH);
                    SetDiagnosticStatus(DLD_DIAG_BL3,DLD_ABORTED);
                    f_current_emm_bl3.download_type = INVALID_DOWNLOAD_TYPE;
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
                    f_current_emm_bl3.application_id = INVALID_APPLICATION_ID;
#endif
                }
                else if (payload->download_type == BL2CFG_DOWNLOAD_TYPE)
                {
                    /* Update diagnostics */
                    DldError(DLD_DIAG_BL2CFG, DLD_ALREADY_IN_FLASH);
                    SetDiagnosticStatus(DLD_DIAG_BL2CFG, DLD_ABORTED);
                    f_current_emm_bl2cfg.download_type = INVALID_DOWNLOAD_TYPE;
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
                    f_current_emm_bl2cfg.application_id = INVALID_APPLICATION_ID;
#endif
                }
#endif
                else
                {
                    /* Update diagnostics */
                    DldError(DLD_DIAG_MRS,DLD_ALREADY_IN_FLASH);
                    SetDiagnosticStatus(DLD_DIAG_MRS,DLD_ABORTED);
                    f_current_emm.download_type = INVALID_DOWNLOAD_TYPE;
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
                    f_current_emm.application_id = INVALID_APPLICATION_ID;
#endif
                }

#ifdef CORE_DLD_DBG
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "DLD_TRACE: version matched, updated current emm values."));

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "\nDLD_TRACE Updated EMM for Main Software is:"));
                PrintDownloadEMM(&f_current_emm);

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "\nDLD_TRACE Updated EMM for BL2 is:"));
                PrintDownloadEMM(&f_current_emm_bl2);

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "\nDLD_TRACE Updated EMM for BL2 CFG is:"));
                PrintDownloadEMM(&f_current_emm_bl2cfg);
#endif
            }
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitiateDownload", "DLD_TRACE FLASH Header Values are not valid"));
        }
    }
    else
    {
        /* If no persistence data availabe due to expiry, save new EMM info in to persistence */
        if(APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INFO_AVAILABLE_STATUS, &emm_info) == OK && emm_info.emm_available_status == FALSE)
        {
            /* Persist software download EMM info */
            emm_info.emm_info_save.dl_sw_type = payload->download_type;
            emm_info.emm_info_save.dl_sw_version = payload->new_ird_core_version;
            if (APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INFO_SAVE, &emm_info) != OK)
            {
                DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"InitiateDownload", "Failed to save software download EMM"));
            }
        }
    }
}

/***************************************************************************
Function Name   : NewNormalDldAvailable
Description     : A new normal dld is available which will be triggered when
                  the box is placed into standby for some target period of time.
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_STANDBY_MODE indicating standby mode
Global Effects  : changes f_ndld_initialisation_state
Returns         : None
***************************************************************************/
static void NewNormalDldAvailable(USHORT dld_type)
{
    OPERATING_MODES present_standby_mode;

    /* Update diagnostics */
    if(dld_type == SECOND_LOADER_DOWNLOAD_TYPE)
    {
        SetDiagnosticStatus(DLD_DIAG_BL2,DLD_WAIT_USER);
    }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    else if(dld_type == THIRD_LOADER_DOWNLOAD_TYPE)
    {
        SetDiagnosticStatus(DLD_DIAG_BL3,DLD_WAIT_USER);
    }
    else if(dld_type == BL2CFG_DOWNLOAD_TYPE)
    {
        SetDiagnosticStatus(DLD_DIAG_BL2CFG,DLD_WAIT_USER);
    }
#endif
    else
    {
        SetDiagnosticStatus(DLD_DIAG_MRS,DLD_WAIT_USER);
    }

    /* If received a new emm while start dld timer already running, clear that timer */
    if(f_init_state == NORMAL_DLD_AWAITING_START_EVENT)
    {
        /*Clear timer*/
        ClearDldTimer();
    }

    if (dld_type == SECOND_LOADER_DOWNLOAD_TYPE)
    {
        SetDiagnosticVersion(DLD_DIAG_BL2,f_current_emm_bl2.new_ird_core_version);
    }
    else if (dld_type == THIRD_LOADER_DOWNLOAD_TYPE)
    {
        SetDiagnosticVersion(DLD_DIAG_BL3,f_current_emm_bl3.new_ird_core_version);
    }
    else if(dld_type == BL2CFG_DOWNLOAD_TYPE)
    {
        SetDiagnosticVersion(DLD_DIAG_BL2CFG,f_current_emm_bl2cfg.new_ird_core_version);
    }
    else
    {
        SetDiagnosticVersion(DLD_DIAG_MRS,f_current_emm.new_ird_core_version);
    }

    /* Determine standby mode */
    (void)GetSTBOpMode(&present_standby_mode);

    /* If in standby mode */
    if(present_standby_mode ==  STANDBY_MODE)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewNormalDldAvailable", "DLD_TRACE Box is in Standby, Download for Curr Download Type: 0x%04X",
                f_current_emm.download_type));
        /* Start the timer to FDLD activation */
        StartDldTimer(DLD_DIAG_MRS,core_config_params.software_download_delay_time);
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewNormalDldAvailable", "DLD_TRACE Box is Running, Set Download Flag for Curr Download Type: 0x%04X",
                f_current_emm.download_type));

        /* Set state to indicate new dld available */
        f_init_state = NORMAL_DLD_AVAILABLE;
    }
}

/***************************************************************************
Function Name   : StartDldTimer
Description     : Start timer to FDLD ctivation
Pre             :
Post            :
Parameters:     : none
Global Effects  : changes f_ndld_initialisation_state
Returns         : OK, TIMER_NOT_SET
***************************************************************************/
STATUS StartDldTimer(DLD_DIAG_TYPE dld_type,ULONG delay)
{
    STATUS timer_set;

    /* Start timer - count down to FDLD */
    timer_set = TimerSetTimerEx(&f_fdld_timer_handle, delay,
                              DLD_EV_QUEUE, DLD_TASK, DLD_TASK, DLD_EV_TIMER_ELAPSED);
    /* If timer ok */
    if(timer_set == OK)
    {
        /* Change state to indicate now awaiting FDLD start timer event */
        f_init_state = NORMAL_DLD_AWAITING_START_EVENT;
    }
    else
    {
        /* Update diagnostics */
        DldError(dld_type,DLD_TIMER_NOT_AVAILABLE);
    }

    return (timer_set);
}

/***************************************************************************
Function Name   : StartDownloadTuningTableUpdateTimer
Description     : Start timer to DLD tuning table update
Pre             :
Post            :
Parameters:     : none
Global Effects  : changes f_ndld_initialisation_state
Returns         : OK, TIMER_NOT_SET
***************************************************************************/
STATUS StartDownloadTuningTableUpdateTimer(ULONG delay)
{
    STATUS timer_set;
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StartDownloadTuningTableUpdateTimer", "Entry"));
    ClearDownloadTuningTableUpdateTimer();
    /* Start timer - count down to FDLD */
    timer_set = TimerSetTimerEx(&f_dld_tng_table_update_timer_handle, delay,
                              DLD_EV_QUEUE, DLD_TASK, DLD_TASK, DLD_EV_UPDATE_DLD_TUNING_TABLE);
    return (timer_set);
}

/***************************************************************************
Function Name   : ClearDldTimer
Description     : Clear timer to FDLD activation
Pre             :
Post            :
Parameters:     : none
Global Effects  : changes f_ndld_initialisation_state
Returns         : OK, TIMER_NOT_SET
***************************************************************************/
STATUS ClearDldTimer(void)
{
    /* Clear Timer */
    (void)TimerClearTimerEx(DLD_TASK, f_fdld_timer_handle);

    /* Go back one state to indicate a new normal dld is available */
    f_init_state = NORMAL_DLD_AVAILABLE;

    return (OK);
}

/***************************************************************************
Function Name   : ClearDownloadTuningTableUpdateTimer
Description     : Clear timer to DLD tuning table update
Pre             :
Post            :
Parameters:     : none
Global Effects  : changes f_ndld_initialisation_state
Returns         : OK, TIMER_NOT_SET
***************************************************************************/
STATUS ClearDownloadTuningTableUpdateTimer(void)
{
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ClearDownloadTuningTableUpdateTimer", "Entry"));
    /* Clear Timer */
    (void)TimerClearTimerEx(DLD_TASK, f_dld_tng_table_update_timer_handle);
    return (OK);
}

/***************************************************************************
Function Name   : ActionNewStandbyMode
Description     : Handle for msg from SVM indicating standby mode change
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_STANDBY_MODE indicating standby mode
Global Effects  : changes f_ndld_initialisation_state
Returns         : None
***************************************************************************/
static void ActionNewStandbyMode(DLD_PL_NEW_STANDBY_MODE* new_standby)
{
#ifdef FDCA_256
    DLD_FDCA fdca;

    /* Read the current fdca values */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    ReadFdca(&fdca);
#endif

    /* Is there a change in system op mode value? */
    if(new_standby->mode != fdca.sys_op_mode)
    {
        /* Update the new system op mode */
        fdca.sys_op_mode = new_standby->mode;

        /* Update fdca */
        WriteFdca(&fdca);
    }
#endif /* FDCA_256 */

    if(new_standby->mode == STANDBY_MODE)
    {
        /* If a new normal dld is available and box has now been placed into standby*/
        if(f_init_state == NORMAL_DLD_AVAILABLE)
        {
         DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewStandbyMode",
                  "DLD_TRACE Box went to standby, Start timer for Curr Download Type: 0x%04X, timer:%d",
                  f_current_emm.download_type, core_config_params.software_download_delay_time));
            /* Start the timer to FDLD activation */
            if(f_current_emm.download_type != INVALID_DOWNLOAD_TYPE)
            {
                StartDldTimer(DLD_DIAG_MRS,core_config_params.software_download_delay_time);
            }
            else if (f_current_emm_bl2cfg.download_type != INVALID_DOWNLOAD_TYPE)
            {
                StartDldTimer(DLD_DIAG_BL2CFG,core_config_params.software_download_delay_time);
            }
            else if (f_current_emm_bl3.download_type != INVALID_DOWNLOAD_TYPE)
            {
                StartDldTimer(DLD_DIAG_BL3,core_config_params.software_download_delay_time);
            }
            else
            {
                StartDldTimer(DLD_DIAG_BL2,core_config_params.software_download_delay_time);
            }
        }

        /* Write to NVRAM this new state */
        SetNvStartupOperatingMode(STANDBY_MODE);
    }
    else
    {
        /* If awaiting FDLD start timer event and box brought out of standby mode */
        if(f_init_state == NORMAL_DLD_AWAITING_START_EVENT)
        {
            /* Clear Timer */
            ClearDldTimer();
        }

        if(new_standby->mode == NORMAL_MODE)
        {
            /* Write to NVRAM this new state */
            SetNvStartupOperatingMode(NORMAL_MODE);
        }
    }
}

/***************************************************************************
Function Name   : ActionStartDldTimerElapsed
Description     : Starts dld if box has maintained standby state
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         : None
***************************************************************************/
static void ActionStartDldTimerElapsed(void)
{
    BOOLEAN dldWindowAvailable;
    NDS_TIME dldWindowNdsTime, currentNdsTime;
    STATUS status = ERROR;
    TIME_STAMP dldWindowTime, currentTime;
#ifdef ENABLE_MEDIA_GATEWAY
    BOOLEAN isAnyStreamingOrTransferSessions = FALSE;
#endif

    /* If box has been in standby for the entire time period */
    if(f_init_state == NORMAL_DLD_AWAITING_START_EVENT)
    {
        status = App_InDownloadWindow(&dldWindowAvailable);
#ifdef ENABLE_MEDIA_GATEWAY
        if (status == OK)
        {
            /*Check for any Live/Content Streaming or Trnsfer Sessions */
            HNSMS_IsValidSessionAvailable(&isAnyStreamingOrTransferSessions);
        }
#endif
        if ((status == OK) && (dldWindowAvailable == TRUE)
#ifdef ENABLE_MEDIA_GATEWAY
            && (isAnyStreamingOrTransferSessions == FALSE)
#endif
            )
        {
#ifdef ENABLE_MEDIA_GATEWAY
            status=App_StopAllPvrOperations();
            if(status==OK)
            {
                /*Wait for all PVR operation to stop */
                OSTimeDly(STOP_PVR_OPERATION_WAIT_TIME);
            }
#endif
            /* Start the dld */
            ActivateNormalFgDownload();
        }
        else
        {
            if ((status == OK) && (dldWindowAvailable == FALSE))
            {
                /* Get next window time */
                status = App_NextDownloadWindow(&dldWindowNdsTime);
                if (status == OK)
                {
                    dldWindowTime = ConvertNdsTimeToTimeStamp(&dldWindowNdsTime);
                    status = GetUtcNdsCurrentTime(&currentNdsTime);
                    if (status == OK)
                    {
                        /* Start a new dld timer to timeout at next dld window time */
                        currentTime = ConvertNdsTimeToTimeStamp(&currentNdsTime);
                        if(f_current_emm_bl2.download_type != INVALID_DOWNLOAD_TYPE)
                        {
                             status = StartDldTimer(DLD_DIAG_BL2,(dldWindowTime - currentTime) * TIMER_TICKS_PER_SEC);
                        }
                        else if(f_current_emm_bl2cfg.download_type != INVALID_DOWNLOAD_TYPE)
                        {
                             status = StartDldTimer(DLD_DIAG_BL2CFG,(dldWindowTime - currentTime) * TIMER_TICKS_PER_SEC);
                        }
                        else if(f_current_emm_bl3.download_type != INVALID_DOWNLOAD_TYPE)
                        {
                             status = StartDldTimer(DLD_DIAG_BL3,(dldWindowTime - currentTime) * TIMER_TICKS_PER_SEC);
                        }
                        else
                        {
                             status = StartDldTimer(DLD_DIAG_MRS,(dldWindowTime - currentTime) * TIMER_TICKS_PER_SEC);
                        }
                    }
                }
            }
#ifdef ENABLE_MEDIA_GATEWAY
            else if((status == OK) && (isAnyStreamingOrTransferSessions == TRUE))
            {
                /* Start timer to timeout  */
                if(f_current_emm_bl2.download_type != INVALID_DOWNLOAD_TYPE)
                {
                     status = StartDldTimer(DLD_DIAG_BL2,STREAMING_TRANSFER_DELAY_TIME);
                }
                else if(f_current_emm_bl2cfg.download_type != INVALID_DOWNLOAD_TYPE)
                {
                     status = StartDldTimer(DLD_DIAG_BL2CFG,STREAMING_TRANSFER_DELAY_TIME);
                }
                else if(f_current_emm_bl3.download_type != INVALID_DOWNLOAD_TYPE)
                {
                     status = StartDldTimer(DLD_DIAG_BL3,STREAMING_TRANSFER_DELAY_TIME);
                }
                else
                {
                     status = StartDldTimer(DLD_DIAG_MRS,STREAMING_TRANSFER_DELAY_TIME);
                }
            }
#endif
        }

        /* If we fail at any point then just start dld anyway */
        if (status != OK)
        {
         DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartDldTimerElapsed", "DLD_TRACE Box is in Standby, Start Download for Curr Download Type: 0x%04X",
                    f_current_emm.download_type));
            ActivateNormalFgDownload();
        }
    }
}

/***************************************************************************
Function Name   : ActivateFgNormalDownload
Description     : Place box into reset and begin Foreground Download
Pre             : None
Post            : None
Parameters:     : None
Global Effects  : STB Reset, FDCA activation byte modified
Returns         : error status or not at all (resets STB)
***************************************************************************/
static void ActivateNormalFgDownload(void)
{
    FLASH_HDR flash_hdr;
    UBYTE *flash_header_addr;
    FLASH_HDR bl2_flash_hdr;
    UBYTE *bl2_flash_header_addr;
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    FLASH_HDR bl2cfg_flash_hdr;
    UBYTE *bl2cfg_flash_header_addr;
#endif
    BOOLEAN download_valid = FALSE;
    DLD_FDCA fdca;
#ifdef SONY_TV_ENHANCED_MODE_FIX
    VIDEO_MODE mode = {0};
#endif

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActivateNormalFgDownload", "DLD_TRACE Box is in Standby, ActivateNormalFgDownload() called for Curr Download Type: 0x%04X",
                    f_current_emm.download_type));
    GetSoftwareFlashAddr(&flash_header_addr);
    ValidFlashHeader(flash_header_addr, &flash_hdr);

    /* Only bother downloading if we haven't got this version */
    if((f_current_emm.download_type != INVALID_DOWNLOAD_TYPE) &&
        (f_current_emm.new_ird_core_version != flash_hdr.software_version_id))
    {
        download_valid = TRUE;
    }
    else
    {
        if(f_current_emm_bl2.download_type != INVALID_DOWNLOAD_TYPE)
        {
            if(GetBL2FlashAddr(&bl2_flash_header_addr) == OK)
            {
                if(ValidFlashHeader(bl2_flash_header_addr, &bl2_flash_hdr) == TRUE)
                {
                    if(f_current_emm_bl2.new_ird_core_version != bl2_flash_hdr.software_version_id)
                    {
                        download_valid = TRUE;
                    }
                }
                else
                {
                    /*For MRSR 3-1 req in FGDL spec*/
                    download_valid = TRUE;
                }
            }
            else
            {
                if(f_current_emm_bl2.new_ird_core_version != flash_hdr.software_version_id_bl2)
                {
                    download_valid = TRUE;
                }
            }
        }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
        else if(f_current_emm_bl2cfg.download_type != INVALID_DOWNLOAD_TYPE)
        {
            if(f_current_emm_bl2cfg.new_ird_core_version != flash_hdr.software_version_id_bl2cfg)
            {
                download_valid = TRUE;
            }
        }
        else if(f_current_emm_bl3.download_type != INVALID_DOWNLOAD_TYPE)
        {
            if(f_current_emm_bl3.new_ird_core_version != flash_hdr.software_version_id_bl3)
            {
                download_valid = TRUE;
            }
        }
#endif
    }

    if(download_valid == TRUE)
    {
        /* Update diagnostics */
        if(f_current_emm_bl2.download_type != INVALID_DOWNLOAD_TYPE)
        {
            SetDiagnosticStatus(DLD_DIAG_BL2,DLD_RUNNING);
        }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
        else if(f_current_emm_bl2cfg.download_type != INVALID_DOWNLOAD_TYPE)
        {
            SetDiagnosticStatus(DLD_DIAG_BL2CFG,DLD_RUNNING);
        }
        else if(f_current_emm_bl3.download_type != INVALID_DOWNLOAD_TYPE)
        {
            SetDiagnosticStatus(DLD_DIAG_BL3,DLD_RUNNING);
        }
#endif
        else
        {
            SetDiagnosticStatus(DLD_DIAG_MRS,DLD_RUNNING);
        }

        /* Get current fdca */
#ifdef DEBUG_FDCA
        assert(ReadFdca(&fdca) == OK);
#else
        ReadFdca(&fdca);
#endif

#ifdef SONY_TV_ENHANCED_MODE_FIX
        /*
         * If STB resolution is set to AUTO/4K and TV setting is enhanced mode then loader screens are not being shown during download.
         * To fix above issue, we are setting 1080 resolution before rebooting STB to take download.
         * This will not change MW resolution set in NVRAM. https://jira01.engit.synamedia.com/browse/IPDTH-48911
        */
        if ( (fdca.horz_resolution == 1920) &&
             (fdca.vert_resolution == 1080) )
        {
            mode.resolution = DR_1920X1080I;
            mode.refresh_rate = RF_50HZ;
            HDTVSetResolution((DEVICE_NO)0,HDMI,mode,FALSE);
        }
#endif

        /* Update FDCA */
        if(f_current_emm.download_type != INVALID_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader1 = f_current_emm.new_ird_core_version;
            fdca.activation_byte_loader1 = GetLoaderActivationByte(DLD_INIT_APP_STANDBY);
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
            /*Update application id to FDCA*/
            if(VALID_APPLICATION_ID(f_current_emm.application_id))
            {
                fdca.application_id = f_current_emm.application_id;
            }
#endif
        }

        /* Update FDCA for BL2 download */
        if(f_current_emm_bl2.download_type != INVALID_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader2 = f_current_emm_bl2.new_ird_core_version;
            fdca.activation_byte_loader2 = GetLoaderActivationByte(DLD_INIT_APP_STANDBY);
             DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActivateNormalFgDownload", "BL2 version[0x%04X], activation byte[0x%04X]",
                      fdca.sw_upgrade_version_loader2,fdca.activation_byte_loader2 ));
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
            /*Update application id to FDCA*/
            if(VALID_APPLICATION_ID(f_current_emm_bl2.application_id))
            {
                fdca.application_id = f_current_emm_bl2.application_id;
            }
#endif
        }

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
        /* Update FDCA for BL2 CFG download */
        if(f_current_emm_bl2cfg.download_type != INVALID_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader3 = f_current_emm_bl2cfg.new_ird_core_version;
            fdca.activation_byte_loader3 = GetLoaderActivationByte(DLD_INIT_APP_STANDBY);
             DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActivateNormalFgDownload", "BL2CFG version[0x%04X], activation byte[0x%04X]",
                      fdca.sw_upgrade_version_loader3,fdca.activation_byte_loader3 ));
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
            /*Update application id to FDCA*/
            if(VALID_APPLICATION_ID(f_current_emm_bl2cfg.application_id))
            {
                fdca.application_id = f_current_emm_bl2cfg.application_id;
            }
#endif
        }

        /* Update FDCA for BL3 download */
        if(f_current_emm_bl3.download_type != INVALID_DOWNLOAD_TYPE)
        {
            fdca.sw_upgrade_version_loader4 = f_current_emm_bl3.new_ird_core_version;
            fdca.activation_byte_loader4 = GetLoaderActivationByte(DLD_INIT_APP_STANDBY);
             DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActivateNormalFgDownload", "BL3 version[0x%04X], activation byte[0x%04X]",
                      fdca.sw_upgrade_version_loader4,fdca.activation_byte_loader4 ));
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
            /*Update application id to FDCA*/
            if(VALID_APPLICATION_ID(f_current_emm_bl3.application_id))
            {
                fdca.application_id = f_current_emm_bl3.application_id;
            }
#endif
        }
#endif
        /* Clear the download EMM info from persistence */
        if (APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INFO_REMOVE, NULL) != OK)
        {
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActivateNormalFgDownload", "Software download EMM persistence is either not present or remove failed"));
        }
        /* Commit FDCA to NVRAM*/
        WriteFdca(&fdca);
        if(UpdateFdcaByCheckingDownloadTuningTable() != OK)
        {
             DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActivateNormalFgDownload", "DLD_TRACE Box is in Standby, Reboot box to Download for Curr Download Type: 0x%04X",
                      f_current_emm.download_type));
            /* Try to reset box */
            for(;;)
            {
#ifdef CORE_DLD_DBG
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActivateNormalFgDownload", "DLD_TRACE ActivateNormalFgDownload() Updated FDCA values before Reset:"));
                PrintFDCAStructure();
#endif
                HDIResetSTB();
                OSTimeDly(DLD_RESET_TIME * OS_TICK);
            }
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActivateNormalFgDownload", "DLD_TRACE Box is in Standby, Version Matched for Curr Download Type: 0x%04X",
                 f_current_emm.download_type));
        /* Reset state to indicate normal dld not available */
        f_init_state = NORMAL_DLD_NOT_AVAILABLE;

        /* Update diagnostics */
        if(f_current_emm_bl2.download_type != INVALID_DOWNLOAD_TYPE)
        {
            DldError(DLD_DIAG_BL2,DLD_ALREADY_IN_FLASH);
            SetDiagnosticStatus(DLD_DIAG_BL2,DLD_ABORTED);
        }
        else if(f_current_emm_bl2cfg.download_type != INVALID_DOWNLOAD_TYPE)
        {
            DldError(DLD_DIAG_BL2CFG,DLD_ALREADY_IN_FLASH);
            SetDiagnosticStatus(DLD_DIAG_BL2CFG,DLD_ABORTED);
        }
        else if(f_current_emm_bl3.download_type != INVALID_DOWNLOAD_TYPE)
        {
            DldError(DLD_DIAG_BL3,DLD_ALREADY_IN_FLASH);
            SetDiagnosticStatus(DLD_DIAG_BL3,DLD_ABORTED);
        }
        else
        {
            DldError(DLD_DIAG_MRS,DLD_ALREADY_IN_FLASH);
            SetDiagnosticStatus(DLD_DIAG_MRS,DLD_ABORTED);
        }
    }
}

/***************************************************************************
Function Name   : ActionNewDeliveryDesc
Description     : Handle for msg from SVM indicating delivery desc change
Pre             :
Post            :
Parameters      : payload (IN) - DLD_PL_NEW_DELIVERY_DESC
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewDeliveryDesc(DLD_PL_NEW_DELIVERY_DESC *pl_new_delivery_desc)
{
    DLD_FDCA fdca;
    DLD_DELIVERY_DESC *new_delivery_desc = NULL;
    STATUS status = OK;
#ifdef HYBRID_FDCA_USED
    UBYTE delivery_tag_index = 0;
    UBYTE new_del_mask = 0;
    UBYTE update_traversed_del_mask = 0;
    UBYTE temp_del_mask = 0;
#endif /* HYBRID_FDCA_USED */

    if(pl_new_delivery_desc != NULL)
    {
        if((status = CMIMemoryLock(pl_new_delivery_desc->new_deliv_desc_tag, (void **)&new_delivery_desc)) == OK)
        {

            /* Get current fdca */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
            (void)ReadFdca(&fdca);
#endif
#ifdef HYBRID_FDCA_USED
            new_del_mask = ConvertFDCADelTagToFDCADelBitMask(new_delivery_desc->tag);

            if(new_del_mask & f_hybrid_fdca_combination)
            {
                /* Check whether the delivery tag is already present in FDCA or not,
                    if not, then append it */
                while( (delivery_tag_index < MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA) )
                {
                    if( fdca.delivery[delivery_tag_index].tag == new_delivery_desc->tag)
                    {
                        /* If different from what already in FDCA */
                        if( memcmp( (void*)&(fdca.delivery[delivery_tag_index]), (void*)new_delivery_desc, sizeof(DLD_DELIVERY_DESC) ) != 0)
                        {
                            /* Rewrite delivery_desc field */
                            (void)memcpy_s((void*)&(fdca.delivery[delivery_tag_index]), sizeof(DLD_DELIVERY_DESC), (void*)new_delivery_desc, sizeof(DLD_DELIVERY_DESC));
                            /* Commit new fdca to NVRAM */
                            (void)WriteFdca(&fdca);
                        }
                        break;
                    }
                    else
                    {
                        temp_del_mask = ConvertFDCADelTagToFDCADelBitMask(fdca.delivery[delivery_tag_index].tag);

                        if( ( temp_del_mask & f_hybrid_fdca_combination) &&
                            ((update_traversed_del_mask & temp_del_mask) == 0) )
                        {/* Comes here in case of, present delivery tag does not match with incoming
                            delivery tag, but present delivery tag is supported and not yet traversed
                            through it(not repeated) */
                            update_traversed_del_mask = update_traversed_del_mask | temp_del_mask;

                            delivery_tag_index++;
                        }
                        else
                        {/* Either delivery tag present is not supported or it is a repeated entry */
                            /* Over write (append) delivery_desc field */
                            (void)memcpy_s((void*)&(fdca.delivery[delivery_tag_index]), sizeof(DLD_DELIVERY_DESC), (void*)new_delivery_desc, sizeof(DLD_DELIVERY_DESC));
                            /* Commit new fdca to NVRAM */
                            (void)WriteFdca(&fdca);

                            break;
                        }
                    }
                }
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionNewDeliveryDesc", "ERROR: Not supported, combination supported 0x%x  new_del_tag_mask 0x%x",
                    f_hybrid_fdca_combination, new_del_mask));
            }

#else /* !HYBRID_FDCA_USED */
            /* If different from what already in FDCA and if the preferred delivery tag is set by the project and its
               same as the new delivery desc tag */
            if( (memcmp( (void*)&fdca.delivery, (void*)new_delivery_desc, sizeof(DLD_DELIVERY_DESC) ) != 0) &&
                (TRUE == CheckNewDeliveryDescForStorage(new_delivery_desc->tag)))
            {
#ifdef OCT_USED
        /* If current FDCA structure's tag is FD_DELIVERY_TAG_IPTV, then
                 * it might be having the the delivery desriptor params for both
                 * TFTF and IP MULTICAST. So to prevent the ovrriden of valid TFTP
                 * values present in the FDCA we should check for the delivery tag
                 * already present in the current FDCA.

                 * The same check is not required if HYBRID_FDCA_USED switch is
                 * enabled. This is because when HYBRID_FDCA_COMBINATION is defined
                 * as FDCA_DELIVERY_IPTV_BIT_MASK then any of the combinations are
                 * not possible with the IPTV delivery tag. So HYBRID_FDCA_USED
                 * case is also will be same like non HYBRID FDCA.
                 */
                if(FD_DELIVERY_TAG_IPTV == fdca.delivery.tag)
                {
                    if(new_delivery_desc->network.ip.ip_nw_delivery_type==FD_IP_NETWORK_DELIVERY_TYPE_UNICAST)
                    {
                        memcpy_s(&fdca.delivery.network.ip.unicast_delivery,
                                 sizeof(DLD_UNICAST_DELIVERY),
                                 &new_delivery_desc->network.ip.unicast_delivery,
                                 sizeof(DLD_UNICAST_DELIVERY));
                    }
                    else if(new_delivery_desc->network.ip.ip_nw_delivery_type==FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST)
                    {
                        memcpy_s(&fdca.delivery.network.ip.multicast_delivery,
                                sizeof(DLD_MULTICAST_DELIVERY),
                                 &new_delivery_desc->network.ip.multicast_delivery,
                                 sizeof(DLD_MULTICAST_DELIVERY));
                    }
                }
                else
#endif
                {
                    /* Rewrite delivery_desc field */
                    memcpy_s(&fdca.delivery, sizeof(DLD_DELIVERY_DESC), new_delivery_desc, sizeof(DLD_DELIVERY_DESC));
                }

                /* Commit new fdca to NVRAM */
                (void)WriteFdca(&fdca);
            }

#endif /* HYBRID_FDCA_USED */

            (void)CMIMemoryUnlock(pl_new_delivery_desc->new_deliv_desc_tag);
            (void)CMIMemoryRelease(&pl_new_delivery_desc->new_deliv_desc_tag);
        }
        else
        {
            (void)CMIMemoryRelease(&pl_new_delivery_desc->new_deliv_desc_tag);

            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewDeliveryDesc", "CMIMemoryLock Failed!!! with status = %d\n",
            status));
        }
    }
    else
    {
        status = NOT_OK;

        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewDeliveryDesc", "Payload is NULL!!!\n"));
    }
}

/*******************************************************************************
 *
 *  Function Name : CheckNewDeliveryDescForStorage
 *  Description   : Checks whether the delivery desc is to be stored in FDCA or not.
 *
 *  Parameters    : new_delivery_tag -
 *                  delivery_tag_in_fdca -
 *  Returns       : BOOLEAN store_in_fdca
 *
 ******************************************************************************/
static BOOLEAN CheckNewDeliveryDescForStorage(_in_ UBYTE new_delivery_tag)
{
    STATUS status = ERROR;
    FRONTEND_TYPE front_end_types[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED] = {0};
    UBYTE pref_delivery_tag = FD_DELIVERY_TAG_SATELLITE;
    UBYTE num_of_frontend_types = 0;
    BOOLEAN store_in_fdca = FALSE;

#ifdef ENABLE_IP_CLIENT_ONEWAY

    if (new_delivery_tag == FD_DELIVERY_TAG_TFTP){
        store_in_fdca = TRUE;
    }
#else
    status = GetFrontendTypes(front_end_types, &num_of_frontend_types);
    if (OK == status)
    {
        if (num_of_frontend_types == 1)
        {
            if ((IP_FRONTEND == front_end_types[0]) && ((new_delivery_tag == FD_DELIVERY_TAG_IP_MULTICAST)
                || (new_delivery_tag == FD_DELIVERY_TAG_IPTV) || (new_delivery_tag == FD_DELIVERY_TAG_TFTP)))
            {
                store_in_fdca = TRUE;
            }
            else if ((OTT_FRONTEND == front_end_types[0]) && (new_delivery_tag == FD_DELIVERY_TAG_IPTV))
            {
                store_in_fdca = TRUE;
            }
            else if ((new_delivery_tag == ConvertFrontendTypeToFDCATag(front_end_types[0])))
            {
                store_in_fdca = TRUE;
            }
        }
        else
        {
            CLIENT_GetFDCAPreferredDeliveryTag(&pref_delivery_tag);
            if (pref_delivery_tag == new_delivery_tag)
            {
                store_in_fdca = TRUE;
            }
        }
    }
#endif /*ENABLE_IP_CLIENT_ONEWAY*/
    return store_in_fdca;
}

/*******************************************************************************
 *
 *  Function Name : ConvertFrontendTypeToFDCATag
 *  Description   : Converts the FrontEnd Type to respective FDCA tag for download.
 *                  IPTV and IP_MULTICAST Tags are not handled because if the frontend
 *                  type is IP_FRONTEND, there is no way to decide which FDCA tag to
 *                  be used
 *
 *  Parameters    : front_end_types - frontend type to be converted to FDCA tag
 *  Returns       : UBYTE - FDCA tag
 *
 ******************************************************************************/
static UBYTE ConvertFrontendTypeToFDCATag(_in_ FRONTEND_TYPE front_end_types)
{
    UBYTE fdca_tag = INVALID_FDCA_TAG;

    switch(front_end_types)
    {
        case SATELLITE_FRONTEND:
             fdca_tag = FD_DELIVERY_TAG_SATELLITE;
             break;
        case CABLE_FRONTEND:
             fdca_tag = FD_DELIVERY_TAG_CABLE;
             break;
        case TERRESTRIAL_FRONTEND:
             fdca_tag = FD_DELIVERY_TAG_TERRESTRIAL;
             break;
        default:
             DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ConvertFrontendTypeToFDCATag", "frontendType passed is %d",front_end_types));
             break;
    }

    return(fdca_tag);
}

/*******************************************************************************
 *
 *  Function Name : ConvertApiTagToFDCATag
 *  Description   : Converts the API tag to reqpective FDCA tag for download.
 *
 *  Parameters    : api_tag - api tag to be converted to FDCA tag
 *  Returns       : UBYTE - FDCA tag
 *
 ******************************************************************************/
static UBYTE ConvertApiTagToFDCATag(UBYTE api_tag)
{
    UBYTE fdca_tag = INVALID_FDCA_TAG;

    switch(api_tag)
    {
        case SC_SATELLITE_DELIVERY_TAG:
        case SATELLITE_DELIVERY_TAG:
             fdca_tag = FD_DELIVERY_TAG_SATELLITE;
             break;
        case SC_CABLE_DELIVERY_TAG:
        case CABLE_DELIVERY_TAG:
             fdca_tag = FD_DELIVERY_TAG_CABLE;
             break;
        case TERRESTRIAL_DELIVERY_TAG:
        case T2_TERRESTRIAL_DELIVERY_TAG:
             fdca_tag = FD_DELIVERY_TAG_TERRESTRIAL;
             break;
             /* SC_SATELLITE_DELIVERY_TAG and SC_CABLE_DELIVERY_TAG not considered as of now */
        case IP_DELIVERY_TAG:
        case IP_UNICAST_DELIVERY_TAG:
             fdca_tag = FD_DELIVERY_TAG_IPTV;
             break;
        default:
             DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ConvertApiTagToFDCATag", "Invalid tag passed\n"));
             break;
    }

    return(fdca_tag);
}

/*******************************************************************************
 *
 *  Function Name : ConvertFDCATagToApiTag
 *  Description   : Converts the FDCA tag to reqpective API tag for download.
 *
 *  Parameters    : fdca_tag - fdca tag to be converted to API tag
 *  Returns       : UBYTE - API tag
 *
 ******************************************************************************/
UBYTE ConvertFDCATagToApiTag(UBYTE fdca_tag)
{
    UBYTE api_tag = SATELLITE_DELIVERY_TAG;

    switch(fdca_tag)
    {
        case FD_DELIVERY_TAG_SATELLITE:
            api_tag = SATELLITE_DELIVERY_TAG;
            break;
        case FD_DELIVERY_TAG_CABLE:
            api_tag = CABLE_DELIVERY_TAG;
            break;
        case FD_DELIVERY_TAG_TERRESTRIAL:
            api_tag = TERRESTRIAL_DELIVERY_TAG;
            break;
        case FD_DELIVERY_TAG_IPTV:
        case FD_DELIVERY_TAG_IP_MULTICAST:
        case FD_DELIVERY_TAG_TFTP:
            api_tag = IP_DELIVERY_TAG;
            break;

        /* SC_SATELLITE_DELIVERY_TAG, SC_CABLE_DELIVERY_TAG  and
         * T2_TERRESTRIAL_DELIVERY_TAG not considered as of now
         */
        default:
            /* api_tag is initialised with SATELLITE_DELIVERY_TAG */
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ConvertFDCATagToApiTag",
                "Invalid/Unhandled tag 0x%x passed\n",api_tag));
            break;
    }
    return(api_tag);
}

/***************************************************************************
*Function Name  : IsTerrestrialTag
*Description    : Returns TRUE if the tag is terrestrial
*Parameters :
*                   (IN) : tag
*                   (OUT): none
*Returns        :BOOLEAN
****************************************************************************/
BOOLEAN IsTerrestrialTag(UBYTE tag)
{
    BOOLEAN terrestrial_tag = FALSE;

    if((tag == (UBYTE)TERRESTRIAL_DELIVERY_TAG) ||
       (tag == (UBYTE)T2_TERRESTRIAL_DELIVERY_TAG))
    {
        terrestrial_tag = TRUE;
    }
    return terrestrial_tag;
}

/***************************************************************************
*Function Name  : ConvertTerrestrialApiDeliveryToDLDDelivery
*Description    : Converts api Delivery To Download DLD Delivery format
*Parameters :
*                   (IN) : destination delivery: *dld_delivery;
*                           source delivery: *delivery
*                   (OUT): *dld_delivery
*Returns        :None
****************************************************************************/
void ConvertTerrestrialApiDeliveryToDLDDelivery(DLD_DELIVERY_DESC *dld_delivery, DELIVERY_DESC *delivery)
{
    FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertTerrestrialApiDeliveryToDLDDelivery", "delivery->tag=%d", delivery->tag));
    if(delivery->tag == (UBYTE)T2_TERRESTRIAL_DELIVERY_TAG)
    {
        dld_delivery->tag = (UBYTE)FD_DELIVERY_TAG_TERRESTRIAL;
        dld_delivery->network.terrestrial.frequency                 = delivery->network.t2_terrestrial.frequency;
        dld_delivery->network.terrestrial.bandwidth                 = delivery->network.t2_terrestrial.bandwidth;
        dld_delivery->network.terrestrial.hierarchy_info            = 0;
        dld_delivery->network.terrestrial.code_rate_lo              = 0;
        dld_delivery->network.terrestrial.code_rate_hi              = 0;
        dld_delivery->network.terrestrial.constellation               = 0;
        dld_delivery->network.terrestrial.guard_interval            = delivery->network.t2_terrestrial.guard_interval;
        dld_delivery->network.terrestrial.transmission_mode     = delivery->network.t2_terrestrial.transmission_mode;
        dld_delivery->network.terrestrial.other_frequency_flag  = delivery->network.t2_terrestrial.other_frequency_flag;
        dld_delivery->network.terrestrial.modulation_system     = (UBYTE)FD_MODULATION_SYSTEM_TYPE_DVB_T2;
        dld_delivery->network.terrestrial.plp_id                        = delivery->network.t2_terrestrial.plp_id;
        dld_delivery->network.terrestrial.signalling_format         = delivery->network.t2_terrestrial.siso_miso;
    }
    else if (delivery->tag == (UBYTE)TERRESTRIAL_DELIVERY_TAG)
    {
        dld_delivery->tag = (UBYTE)FD_DELIVERY_TAG_TERRESTRIAL;
        dld_delivery->network.terrestrial.frequency             = delivery->network.terrestrial.frequency;
        dld_delivery->network.terrestrial.bandwidth             = delivery->network.terrestrial.bandwidth;
        dld_delivery->network.terrestrial.hierarchy_info        = delivery->network.terrestrial.hierarchy_info;
        dld_delivery->network.terrestrial.code_rate_lo          = delivery->network.terrestrial.code_rate_lo;
        dld_delivery->network.terrestrial.code_rate_hi          = delivery->network.terrestrial.code_rate_hi;
        dld_delivery->network.terrestrial.constellation           = delivery->network.terrestrial.constellation;
        dld_delivery->network.terrestrial.guard_interval        = delivery->network.terrestrial.guard_interval;
        dld_delivery->network.terrestrial.transmission_mode     = delivery->network.terrestrial.transmission_mode;
        dld_delivery->network.terrestrial.other_frequency_flag = delivery->network.terrestrial.other_frequency_flag;
        dld_delivery->network.terrestrial.modulation_system = (UBYTE)FD_MODULATION_SYSTEM_TYPE_DVB_T;
        dld_delivery->network.terrestrial.plp_id                    = 0;
        dld_delivery->network.terrestrial.signalling_format     = 0;
    }

    FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConvertTerrestrialApiDeliveryToDLDDelivery",
        "Fre=0x%x Bw=%d Const=%d hierarchy_info=%d code_rate_hi=%d code_rate_lo=%d guard_interval=%d Tras_mod=%d offlag=%d mod_sys=%d plp_id=%d sig_format=%d",
        dld_delivery->network.terrestrial.frequency,
        dld_delivery->network.terrestrial.bandwidth,
        dld_delivery->network.terrestrial.constellation,
        dld_delivery->network.terrestrial.hierarchy_info,
        dld_delivery->network.terrestrial.code_rate_hi,
        dld_delivery->network.terrestrial.code_rate_lo,
        dld_delivery->network.terrestrial.guard_interval,
        dld_delivery->network.terrestrial.transmission_mode,
        dld_delivery->network.terrestrial.other_frequency_flag,
        dld_delivery->network.terrestrial.modulation_system,
        dld_delivery->network.terrestrial.plp_id,
        dld_delivery->network.terrestrial.signalling_format));
}

/***************************************************************************
*Function Name  : ConvertTerrestrialDldDeliveryToApiDelivery
*Description    : Converts DLD Delivery format To api Delivery format
*Parameters :
*                   (IN) : *dld_delivery;
*                   (OUT): *delivery
*Returns        :STATUS
****************************************************************************/
STATUS ConvertTerrestrialDldDeliveryToApiDelivery(DLD_DELIVERY_DESC *dld_delivery, DELIVERY_DESC *delivery)
{
    STATUS status = OK;

	if(FD_MODULATION_SYSTEM_TYPE_DVB_T == dld_delivery->network.terrestrial.modulation_system)
	{
		delivery->tag = (UBYTE)TERRESTRIAL_DELIVERY_TAG;

		delivery->network.terrestrial.frequency				= dld_delivery->network.terrestrial.frequency           ;
		delivery->network.terrestrial.bandwidth				= dld_delivery->network.terrestrial.bandwidth           ;
		delivery->network.terrestrial.hierarchy_info		= dld_delivery->network.terrestrial.hierarchy_info      ;
		delivery->network.terrestrial.code_rate_lo			= dld_delivery->network.terrestrial.code_rate_lo        ;
		delivery->network.terrestrial.code_rate_hi			= dld_delivery->network.terrestrial.code_rate_hi        ;
		delivery->network.terrestrial.constellation			= dld_delivery->network.terrestrial.constellation       ;
		delivery->network.terrestrial.guard_interval		= dld_delivery->network.terrestrial.guard_interval      ;
		delivery->network.terrestrial.transmission_mode		= dld_delivery->network.terrestrial.transmission_mode   ;
		delivery->network.terrestrial.other_frequency_flag	= dld_delivery->network.terrestrial.other_frequency_flag;
	}
	else if(FD_MODULATION_SYSTEM_TYPE_DVB_T2 == dld_delivery->network.terrestrial.modulation_system)
	{
		delivery->tag = (UBYTE)T2_TERRESTRIAL_DELIVERY_TAG;

		delivery->network.t2_terrestrial.frequency				= dld_delivery->network.terrestrial.frequency           ;
		delivery->network.t2_terrestrial.plp_id					= dld_delivery->network.terrestrial.plp_id              ;
		delivery->network.t2_terrestrial.bandwidth				= dld_delivery->network.terrestrial.bandwidth           ;
		delivery->network.t2_terrestrial.siso_miso				= dld_delivery->network.terrestrial.signalling_format   ;
		delivery->network.t2_terrestrial.guard_interval			= dld_delivery->network.terrestrial.guard_interval      ;
		delivery->network.t2_terrestrial.transmission_mode		= dld_delivery->network.terrestrial.transmission_mode   ;
		delivery->network.t2_terrestrial.other_frequency_flag	= dld_delivery->network.terrestrial.other_frequency_flag;
	}
	else
	{
		DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ConvertTerrestrialDldDeliveryToApiDelivery",
		    "Invalid modulation_system = %d\n",dld_delivery->network.terrestrial.modulation_system));
		status = NOT_OK;
	}
    return status;
}

/***************************************************************************
Function Name   : GetApiDeliveryDescriporFromDldDescriptor
Description     : Filling DELIVERY_DESC from DLD_DELIVERY_DESC
Pre             :
Post            :
Parameters      : *dld_delivery (IN)  - DLD_DELIVERY_DESC
                  *api_delivery (OUT) - DELIVERY_DESC
Returns         : STATUS
***************************************************************************/
STATUS GetApiDeliveryDescriporFromDldDescriptor(DLD_DELIVERY_DESC* dld_delivery, DELIVERY_DESC *api_delivery)
{
    STATUS status = OK;

    switch(dld_delivery->tag)
    {
        case FD_DELIVERY_TAG_IPTV: /* In case of IPTV, only multcast address is considered */
        case FD_DELIVERY_TAG_IP_MULTICAST:
            if(dld_delivery->network.ip.ip_nw_delivery_type==FD_IP_NETWORK_DELIVERY_TYPE_UNICAST)
            {
#if 0
                memcpy(
                    api_delivery->network.ip.ip_delivery_param.ip_unicast_delivery.unicast_dld_url,
                    dld_delivery->network.ip.unicast_delivery.unicast_dld_url,
                    DLD_UNICAST_URL_LENGTH);
#endif
            }
            else
            {
                api_delivery->network.ip.address_type = ADDRESS_TYPE_IP_ADDRESS;
                api_delivery->network.ip.port = dld_delivery->network.ip.multicast_delivery.port_no;
                /* Since Stream type info is not available in DLD_DELIVERY_DESC, zero is filled */
                api_delivery->network.ip.stream_type = 0;

                if(IPV4_ADDRESS_TYPE == dld_delivery->network.ip.multicast_delivery.ip_address_type)
                {
                    api_delivery->network.ip.address.ip_address.type = IPV4_ADDRESS_TYPE;
                    memcpy(&api_delivery->network.ip.address.ip_address.address.IPv4_Address,
                        dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v4_address,
                        sizeof(api_delivery->network.ip.address.ip_address.address.IPv4_Address));
                }
                else if(IPV6_ADDRESS_TYPE == dld_delivery->network.ip.multicast_delivery.ip_address_type)
                {
                    api_delivery->network.ip.address.ip_address.type = IPV6_ADDRESS_TYPE;
                    memcpy(api_delivery->network.ip.address.ip_address.address.IPv6_Address,
                        dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v6_address,
                        sizeof(api_delivery->network.ip.address.ip_address.address.IPv6_Address));
                }
                else
                {
                    DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetApiDeliveryDescriporFromDldDescriptor",
                        "Invalid multicast_delivery ip_address_type = %d\n",dld_delivery->network.ip.multicast_delivery.ip_address_type));
                    status = NOT_OK;
                }
            }
            /* Fill API delivery Tag */
            api_delivery->tag = (UBYTE)IP_DELIVERY_TAG;
            break;

        case FD_DELIVERY_TAG_TFTP:
            api_delivery->network.ip.address_type = ADDRESS_TYPE_IP_ADDRESS;
            api_delivery->network.ip.port = dld_delivery->network.ip.tftp_delivery.port_no;
            /* Since Stream type info is not available in DLD_DELIVERY_DESC, zero is filled */
            api_delivery->network.ip.stream_type = 0;

            if(IPV4_ADDRESS_TYPE == dld_delivery->network.ip.tftp_delivery.ip_address_type)
            {
                api_delivery->network.ip.address.ip_address.type = IPV4_ADDRESS_TYPE;
                memcpy(&api_delivery->network.ip.address.ip_address.address.IPv4_Address,
                    dld_delivery->network.ip.tftp_delivery.tftp_server_address.ip_v4_address,
                    sizeof(api_delivery->network.ip.address.ip_address.address.IPv4_Address));
            }
            else if(IPV6_ADDRESS_TYPE == dld_delivery->network.ip.tftp_delivery.ip_address_type)
            {
                api_delivery->network.ip.address.ip_address.type = IPV6_ADDRESS_TYPE;
                memcpy(api_delivery->network.ip.address.ip_address.address.IPv6_Address,
                    dld_delivery->network.ip.tftp_delivery.tftp_server_address.ip_v6_address,
                    sizeof(api_delivery->network.ip.address.ip_address.address.IPv6_Address));
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetApiDeliveryDescriporFromDldDescriptor",
                    "Invalid tftp_delivery ip_address_type = %d \n",dld_delivery->network.ip.tftp_delivery.ip_address_type));
                status = NOT_OK;
            }
            /* Fill API delivery Tag */
            api_delivery->tag = (UBYTE)IP_DELIVERY_TAG;
            break;

        case FD_DELIVERY_TAG_SATELLITE:
        case FD_DELIVERY_TAG_IMLM: /* Satellite Mobile Tuning Extensions */
            /* Convert FDCA delivery desc tag to API delivery desc tag value */
            api_delivery->tag = (UBYTE)ConvertFDCATagToApiTag(dld_delivery->tag);
            (void)memcpy_s((void*)&api_delivery->network.satellite, sizeof(SATELLITE_DELIVERY), (void*)&dld_delivery->network.satellite, sizeof(SATELLITE_DELIVERY));
            break;

        case FD_DELIVERY_TAG_CABLE:
            /* Convert FDCA delivery desc tag to API delivery desc tag value */
            api_delivery->tag = (UBYTE)ConvertFDCATagToApiTag(dld_delivery->tag);
            (void)memcpy_s((void*)&api_delivery->network.cable, sizeof(CABLE_DELIVERY), (void*)&dld_delivery->network.cable, sizeof(CABLE_DELIVERY));
            break;

        case FD_DELIVERY_TAG_TERRESTRIAL:
            status = ConvertTerrestrialDldDeliveryToApiDelivery(dld_delivery,api_delivery);
            if(OK != status)
            {
                DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetApiDeliveryDescriporFromDldDescriptor",
                    "ConvertTerrestrialDldDeliveryToApiDelivery Failed with status = 0x%x\n", status));
            }
            break;

        default:
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetApiDeliveryDescriporFromDldDescriptor",
                "Invalid/Unhandled tag 0x%x passed\n",dld_delivery->tag));
            status = NOT_OK;
            break;
    }
    return status;
}

/***************************************************************************
Function Name   : ActionSetDeliveryType
Description     : Handle for msg from SVM indicating delivery type change
Pre             :
Post            :
Parameters      : payload (IN) - DLD_PL_NEW_DELIVERY_TYPE
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionSetDeliveryType(DLD_PL_NEW_DELIVERY_TYPE *pl_new_delivery_type)
{
#ifndef HYBRID_FDCA_USED
    DLD_FDCA *fdca;
    DLD_DELIVERY_DESC *dld_delivery_desc;
    DELIVERY_DESC *new_delivery_desc = NULL;
    STATUS ret_status = OK;
    UBYTE fdca_tag;

    if(NULL != pl_new_delivery_type)
    {
        fdca = (DLD_FDCA *) malloc(sizeof(DLD_FDCA));
        dld_delivery_desc = (DLD_DELIVERY_DESC *) malloc(sizeof(DLD_DELIVERY_DESC));
        if((ret_status = CMIMemoryLock(pl_new_delivery_type->delivery_desc_tag, (void **)&new_delivery_desc)) == OK)
        {

#ifdef DEBUG_FDCA
             assert(ReadFdca(fdca) == OK);
#else
             ReadFdca(fdca);
#endif /* Debug FDCA */

             /*Convert the API tag into its corresponding FDCA tag */
             fdca_tag = ConvertApiTagToFDCATag(new_delivery_desc->tag);

             if ((fdca->delivery.tag != fdca_tag) || \
                ((fdca_tag == FD_DELIVERY_TAG_IPTV) && \
                    (((fdca->delivery.network.ip.ip_nw_delivery_type == FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST) && (new_delivery_desc->tag == IP_UNICAST_DELIVERY_TAG)) || \
                     ((fdca->delivery.network.ip.ip_nw_delivery_type == FD_IP_NETWORK_DELIVERY_TYPE_UNICAST) && (new_delivery_desc->tag == IP_DELIVERY_TAG)))))
             {
                  switch(new_delivery_desc->tag)
                  {
                       case SATELLITE_DELIVERY_TAG:

                            memset_s((void*)dld_delivery_desc,sizeof(DLD_DELIVERY_DESC),0,sizeof(DLD_DELIVERY_DESC));

                            dld_delivery_desc->tag = fdca_tag;
                            memcpy_s((void*) &dld_delivery_desc->network.satellite, sizeof(SATELLITE_DELIVERY), (void*)&new_delivery_desc->network.satellite, sizeof(SATELLITE_DELIVERY));

                            /* Rewrite delivery_desc field */
                            memcpy_s((void*)&fdca->delivery, sizeof(DLD_DELIVERY_DESC), (void*)dld_delivery_desc, sizeof(DLD_DELIVERY_DESC));

                            /* Commit new fdca to NVRAM */
                            WriteFdca(fdca);
                            break;

                       case CABLE_DELIVERY_TAG:
                       case TERRESTRIAL_DELIVERY_TAG:
                            memset(dld_delivery_desc,0,sizeof(DLD_DELIVERY_DESC));

                            memcpy_s((void*)dld_delivery_desc,sizeof(DLD_DELIVERY_DESC),(void*)new_delivery_desc, sizeof(DLD_DELIVERY_DESC));
                            dld_delivery_desc->tag = fdca_tag;

                            /* Rewrite delivery_desc field */
                            memcpy_s((void*)&fdca->delivery, sizeof(DLD_DELIVERY_DESC), (void*)dld_delivery_desc, sizeof(DLD_DELIVERY_DESC));

                            /* Commit new fdca to NVRAM */
                            WriteFdca(fdca);
                            break;

                       case IP_DELIVERY_TAG:

                            memset_s((void*)dld_delivery_desc,sizeof(DLD_DELIVERY_DESC),0,sizeof(DLD_DELIVERY_DESC));
                            dld_delivery_desc->tag = fdca_tag;
                            dld_delivery_desc->network.ip.ip_nw_delivery_type = FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST;
                            dld_delivery_desc->network.ip.multicast_delivery.download_time_out = FDCA_DEFAULT_DOWNLOAD_TIMEOUT;
                            dld_delivery_desc->network.ip.multicast_delivery.ip_address_type = new_delivery_desc->network.ip.address_type;
                            dld_delivery_desc->network.ip.multicast_delivery.port_no = new_delivery_desc->network.ip.port;

                            if(new_delivery_desc->network.ip.address_type == IPV4_ADDRESS_TYPE)
                            {
                                  /* considering that application has converted the IP into network address format */
                                  memcpy_s(
                                    &(dld_delivery_desc->network.ip.multicast_delivery.multicast_group_address.ip_v4_address[0]),
                                    NUM_BYTES_IPV4,
                                    &(new_delivery_desc->network.ip.address.ip_address.address.IPv4_Address),
                                    NUM_BYTES_IPV4);
                            }
                            else if(new_delivery_desc->network.ip.address_type == IPV6_ADDRESS_TYPE)
                            {
                                /*IPV6 not supported as of now */
                            }

                            /* Rewrite delivery_desc field */
                            memcpy_s((void*)&fdca->delivery, sizeof(DLD_DELIVERY_DESC), (void*)dld_delivery_desc, sizeof(DLD_DELIVERY_DESC));

                            /* Commit new fdca to NVRAM */
                            WriteFdca(fdca);
                            break;

                       case IP_UNICAST_DELIVERY_TAG:

                             memset_s((void*)dld_delivery_desc,sizeof(DLD_DELIVERY_DESC),0,sizeof(DLD_DELIVERY_DESC));
                             dld_delivery_desc->tag = fdca_tag;
                             dld_delivery_desc->network.ip.ip_nw_delivery_type = FD_IP_NETWORK_DELIVERY_TYPE_UNICAST;

                             strncpy_s(
                                 (char *)dld_delivery_desc->network.ip.unicast_delivery.unicast_dld_url,
                                 DLD_UNICAST_URL_LENGTH,
                                 (char *)new_delivery_desc->network.ip_unicast_delivery.unicast_dld_url,
                                 strlen(new_delivery_desc->network.ip_unicast_delivery.unicast_dld_url));

                             /* Rewrite delivery_desc field */
                             memcpy_s((void*)&fdca->delivery, sizeof(DLD_DELIVERY_DESC), (void*)dld_delivery_desc, sizeof(DLD_DELIVERY_DESC));

                             /* Commit new fdca to NVRAM */
                             WriteFdca(fdca);
                             break;

                       default:
                             DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionSetDeliveryType", "Invalid tag passed\n"));
                             break;
                  }
             }

             CMIMemoryUnlock(pl_new_delivery_type->delivery_desc_tag);
             if(CMIMemoryRelease(&(pl_new_delivery_type->delivery_desc_tag))!= OK)
             {
                  DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionSetDeliveryType", "CMIMemoryRelease Failed!!!\n"));
             }
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionSetDeliveryType", "CMIMemoryLock Failed!!! with status = %d\n",
                     ret_status));

            if(CMIMemoryRelease(&(pl_new_delivery_type->delivery_desc_tag)) != OK)
            {
                DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionSetDeliveryType", "CMIMemoryRelease Failed!!! "));
            }
        }

        free(fdca);
        free(dld_delivery_desc);
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionSetDeliveryType", "Payload is NULL!!!\n"));
    }
#endif
}

/***************************************************************************
Function Name   : ActionNewConfigDoc
Description     : This function is called by DBMAN whenever a new configuration
                  document has been acquired arrives and it sends an event to the
                  download task to update the FDCA area with the new download
                  parameters.
Pre             :
Post            :
Parameters:     : None
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewConfigDoc(void)
{

#if (defined (ENABLE_CONFIG_DOC_SUPPORT)  && defined (IP_STACK_USED )) || (defined (CAL_CONFIG_DOC_SUPPORT) && defined (IP_STACK_USED))

    DLD_DELIVERY_DESC *new_delivery_desc = NULL;
    MEMORY_TAG new_deliv_desc_tag = NULL;
    DLD_PL_NEW_DELIVERY_DESC pl_new_deliv_desc = {0};
    PRIV_PROV_SERVER_INFO_LIST server_info_list = {0};
    PRIV_PROV_SERVER_INFO  server_info_ex[1] = {{0}};
    PRIV_PROV_SW_DLD_STREAM_INFO sw_dld_stream_info;
    PFHOSTENT host_entry;
    STB_IDENTITY identity = {0};
    ULONG ip_addr = 0;
    STATUS status = NOT_OK;
    UBYTE *ptr = NULL;
    UBYTE i = 0;

    EnquirySTBIdentity(&identity);

    if((status = CMIMemoryRequest(&new_deliv_desc_tag, NO_DISCARD, sizeof(DLD_DELIVERY_DESC))) == OK)
    {
        if((status = CMIMemoryLock(new_deliv_desc_tag, (void**)&new_delivery_desc)) == OK)
        {
            memset_s(new_delivery_desc,sizeof(DLD_DELIVERY_DESC), 0,  sizeof(DLD_DELIVERY_DESC));

#ifdef HYBRID_FDCA_USED
            if(f_hybrid_fdca_combination & FDCA_DELIVERY_IP_MULTICAST_BIT_MASK)
            {
                new_delivery_desc->tag = FD_DELIVERY_TAG_IP_MULTICAST;
            }
            else if(f_hybrid_fdca_combination & FDCA_DELIVERY_IPTV_BIT_MASK)
            {
                new_delivery_desc->tag = FD_DELIVERY_TAG_IPTV;
                new_delivery_desc->network.ip.ip_nw_delivery_type = FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST;
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionNewConfigDoc", "ERROR: Must define HYBRID_FDCA_COMBINATION 0x%x  returning",
                f_hybrid_fdca_combination));

                return;
            }

#else /* !HYBRID_FDCA_USED */
            new_delivery_desc->tag = FD_DELIVERY_TAG_IPTV;
            new_delivery_desc->network.ip.ip_nw_delivery_type = FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST;
#endif /* HYBRID_FDCA_USED */

            sw_dld_stream_info.hardware_id = identity.hardware_id;
            sw_dld_stream_info.manufacturer_id = identity.manufacturer_id;
            sw_dld_stream_info.model_id = identity.model_id;

            if((status = GetProvisionInformation(PRIV_SW_DW_NAME_TAG_INFO, &sw_dld_stream_info, TRUE)) == OK)
            {

                if(sw_dld_stream_info.group_ip_address.inet_address_family == IPV4_ADDRESS_TYPE)
                {
                    ip_addr = inet_aton((char *)sw_dld_stream_info.group_ip_address.address_type.ip_v4_address.ip_address);

                    if(ip_addr == 0)
                    {
                        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD MCAST ADDRESS is ZERO!!!\n"));
                    }

                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD MCAST ADDRESS = 0X%x\n",
                        ip_addr));

                    ptr = (UBYTE*)&ip_addr;

                       /* Copy the Multicast IPv4 address */
                       for(i = 0; i < 4; i++)
                       {
                                new_delivery_desc->network.ip.multicast_delivery.multicast_group_address.ip_v4_address[i] = ptr[i];
                       }
                }
                else if(sw_dld_stream_info.group_ip_address.inet_address_family == IPV6_ADDRESS_TYPE)
                {
                    /* Config doc currently doesn't support IPV6*/
                }

                if(sw_dld_stream_info.source_address_included)
                {
                    if(sw_dld_stream_info.source_ip_address.inet_address_family == IPV4_ADDRESS_TYPE)
                    {
                        ip_addr = inet_aton((char *)sw_dld_stream_info.source_ip_address.address_type.ip_v4_address.ip_address);

                        if(ip_addr == 0)
                        {
                            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD MCAST SRC ADDRESS is ZERO!!!\n"));
                        }

                        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD MCAST SRC ADDRESS = 0X%x\n",
                            ip_addr));

                        ptr = (UBYTE*)&ip_addr;

                           /* Copy the Multicast IPv4 address */
                           for(i = 0; i < 4; i++)
                           {
                              new_delivery_desc->network.ip.multicast_delivery.source_ip_address.ip_v4_address[i] = ptr[i];
                           }
                    }
                    else if(sw_dld_stream_info.source_ip_address.inet_address_family == IPV6_ADDRESS_TYPE)
                    {
                        /* Config doc currently doesn't support IPV6*/
                    }
                }

                new_delivery_desc->network.ip.multicast_delivery.port_no = htons(sw_dld_stream_info.group_ip_address.port_no);
                new_delivery_desc->network.ip.multicast_delivery.ip_address_type = sw_dld_stream_info.group_ip_address.inet_address_family;
                new_delivery_desc->network.ip.multicast_delivery.download_time_out = sw_dld_stream_info.group_download_timeout;

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD MCAST PORT NO = %d\n",
                        new_delivery_desc->network.ip.multicast_delivery.port_no));
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD MCAST ADDR TYPE = %d\n",
                        new_delivery_desc->network.ip.multicast_delivery.ip_address_type));
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD MCAST TIMEOUT = %d\n",
                        new_delivery_desc->network.ip.multicast_delivery.download_time_out));

                /* FIX- To take the file name for TFTP from the multicast descriptor*/
                memset_s((void *)new_delivery_desc->network.ip.tftp_delivery.filename, DLD_TFTP_FILENAME_LEN, 0, DLD_TFTP_FILENAME_LEN);
                if(sw_dld_stream_info.filename_len > DLD_TFTP_FILENAME_LEN)
                {
                    sw_dld_stream_info.filename_len = DLD_TFTP_FILENAME_LEN;

                    DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD TFTP FILENAME exceeded so truncating!!!\n"));

                }
                memcpy_s(new_delivery_desc->network.ip.tftp_delivery.filename, sw_dld_stream_info.filename_len, sw_dld_stream_info.filename, sw_dld_stream_info.filename_len);
            }

            server_info_list.oct_server_info = server_info_ex;
            server_info_list.index = 0;
            server_info_list.size = 1;

            if((status == OK) && (status = GetProvisionInformation(PRIV_SW_DW_SERVER_INFO, &server_info_list, TRUE)) == OK)
            {
                /* Qualified Domain Name - So resolve name to IP */
                ip_addr = 0;

                if((host_entry = gethostbyname((PFCHAR)server_info_list.oct_server_info[0].server)) != NULL)
                {
                    ip_addr = (host_entry->ip_addr.s_un.s_addr);
                }
                else
                {
                    DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDoc", "gethostbyname failed to resolve the TFTP Server hostname!!!\n"));

                }

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD TFTP SERVER ADDRESS = 0X%x\n",
                    ip_addr));

                ptr = (UBYTE*)&ip_addr;

                /* Copy the Multicast IPv4 address */
                for(i = 0; i < 4; i++)
                {
                    new_delivery_desc->network.ip.tftp_delivery.tftp_server_address.ip_v4_address[i] = ptr[i];
                }

                new_delivery_desc->network.ip.tftp_delivery.port_no = (USHORT)atoi((char*)server_info_list.oct_server_info[0].port);
                new_delivery_desc->network.ip.tftp_delivery.ip_address_type = IPV4_ADDRESS_TYPE;
                new_delivery_desc->network.ip.tftp_delivery.time_out = server_info_list.oct_server_info[0].timeout;
                new_delivery_desc->network.ip.tftp_delivery.retries = server_info_list.oct_server_info[0].retries;

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD TFTP SERVER PORT NO = %d\n",
                        new_delivery_desc->network.ip.tftp_delivery.port_no));
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD TFTP SERVER ADDRESS TYPE = %d\n",
                        new_delivery_desc->network.ip.tftp_delivery.ip_address_type));
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD TFTP SERVER TIMEOUT = %d\n",
                        new_delivery_desc->network.ip.tftp_delivery.time_out));
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDoc", "SW DLD TFTP SERVER RETRIES = %d\n",
                        new_delivery_desc->network.ip.tftp_delivery.retries));

            }
            pl_new_deliv_desc.new_deliv_desc_tag = new_deliv_desc_tag;
            if((status == OK) && (status = CMIMemoryUnlock(new_deliv_desc_tag) == OK))
            {
                            /* Notify that fdld delivery desc has now changed */
                             OSQEasyPost((void *)&pl_new_deliv_desc, sizeof(DLD_PL_NEW_DELIVERY_DESC),
                                 DLD_EV_QUEUE, DLD_TASK, DLD_TASK, DLD_EV_NEW_DELIVERY_DESC);
            }
            else
            {
                CMIMemoryRelease(&new_deliv_desc_tag);
            }
        }
        else
        {
            CMIMemoryRelease(&new_deliv_desc_tag);
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDoc", "CMIMemoryLock Failed!!! with status = %d\n",
                status));
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDoc", "CMIMemoryRequest Failed!!! with status = %d\n",
                status));
    }
#endif
}
/* ULive01505101 : Supporting IP multicast software download through OCT */
#ifdef OCT_USED
/***************************************************************************
Function Name   : ActionDLDNewOct
Description     : This is the handler for the event DLD_EV_NEW_OCT.
                  whenever a new version of OCT is received this will get called.
                  It sends an event to the download task to update the FDCA area
                  with the new download parameters.
Pre             :
Post            :
Parameters:     : none
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionDLDNewOct(void)
{
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    DLD_FDCA fdca;
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionDLDNewOct", "entry"));

    /*Astro: In case of hybrid mode, do not update fdca with IP del desc unless application fdca has IP tag*/
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    ReadFdca(&fdca);
#endif /* Debug FDCA */

    if((FD_DELIVERY_TAG_IP_MULTICAST != fdca.delivery.tag) &&
        (FD_DELIVERY_TAG_IPTV != fdca.delivery.tag))
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDLDNewOct",
                            "FDCA desc_tag[%d] is not IP Tag hence do not update FDCA\n",
                            fdca.delivery.tag));
        return;
    }
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

    tid_extensions.sub_table_id_mask    = EXTENSIONS_1;
    tid_extensions.table_id_extension_1 = OOB_SI_GLOBAL_REGION_ID;

    /* Open the OCT table */
    if(OpenTable(&access, OCT, 0, GetCommonXconnectionNumber()) == OK)
    {
        /* Locate the OCT subtable */
        if(OK == LocateSubTable(&access, &tid_extensions))
        {
            do
            {
                if(OK == LocateFirstSection(&access, &section))
                {
                    do
                    {
                        if(OK == ProcessSWDownloadDescriptors(section))
                        {
                            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "ActionDLDNewOct",
                                    "ProcessSWDownloadDescriptors Passed"));
                            status = OK;
                        }
                        else
                        {
                            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "ActionDLDNewOct",
                                    "ProcessSWDownloadDescriptors Failed"));
                        }
                    }while((OK != status) && (OK == LocateNextSection(&access, &section)));
                }
                else
                {
                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "ActionDLDNewOct",
                             "Can't locate first section on OCT %d",
                             tid_extensions.table_id_extension_1));
                }
            }while((OK != status) && (LocateNextSubTable(&access, &tid_extensions) == OK));
        }
        /* \close the OCT table */
        CloseTable(&access);
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ActionDLDNewOct", "Can't open OCT table"));
    }

    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionDLDNewOct","exit"));

    return;
}

/***************************************************************************
Function Name   : ProcessSWDownloadDescriptors
Description     : This parses the OCT table for the descriptor
                  NDS_IP_SW_DWNLD_GRP_DESC.
Pre             :
Post            :
Parameters:     : UBYTE *p_section - OCT section
Global Effects  :
Returns         : STATUS
***************************************************************************/
static STATUS ProcessSWDownloadDescriptors(UBYTE *p_section)
{
    DESCRIPTOR_HEAD desc          = {0, 0, 0};
    STATUS status                 = NOT_OK;
    USHORT bits_processed         = OFFSET_TO_SECTION_LENGTH * BITS_IN_BYTE;
    USHORT section_length         = 0;
    UBYTE source_address_included = 0;
    DLD_DELIVERY_DESC *delivery   = NULL;
    MEMORY_TAG new_deliv_desc_tag = NULL;
    DLD_PL_NEW_DELIVERY_DESC pl_new_deliv_desc = {0};
    BOOLEAN write_to_fdca_flag = FALSE;
    UBYTE delivery_desc_tag = FD_DELIVERY_TAG_SATELLITE;

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "ProcessSWDownloadDescriptors", "entry"));

    /* Get the section length */
    section_length = RetrieveShortFromSection(p_section, &bits_processed) & _12_BIT_LENGTH_MASK;
    section_length *= BITS_IN_BYTE;
    section_length += (BITS_IN_BYTE + BITS_IN_SHORT);

    /* determine the outer loop length of the section */
    section_length -= (OOB_CFG_HMAC_LENGTH + OOB_CFG_CRC32_LENGTH);

    bits_processed += BITS_IN_SHORT +       /* region id */
                      BITS_IN_BYTE +        /* reserved + version number + current next indicator */
                      BITS_IN_BYTE +        /* section number */
                      BITS_IN_BYTE +        /* last section number */
                      OOB_CFG_NONCE_LENGTH; /* nonce field length */

    while((bits_processed < section_length) &&
          (FALSE == write_to_fdca_flag))
    {
        /* Get the descriptor header info */
        ExtractDescriptorHeader(p_section, &bits_processed, &desc);

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ProcessSWDownloadDescriptors", "desc 0x%02x",
                desc.tag));

        switch(desc.tag)
        {
            case NDS_IP_SW_DWNLD_GRP_DESC:
            {
                status = UpdateDldDeliveryTag(&delivery_desc_tag);

                if(NOT_OK == status)
                {
                    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                             "ProcessSWDownloadDescriptors",
                             "UpdateDldDeliveryTag failed status : %d", status));
                    return (status);
                }
                /* Request for CMM memory tag */
                if(OK != (status = CMIMemoryRequest(&new_deliv_desc_tag, NO_DISCARD, sizeof(DLD_DELIVERY_DESC))))
                {
                    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                             "ProcessSWDownloadDescriptors",
                             "CMIMemoryRequest failed status : %d", status));
                    return (status);
                }
                /* lock the CMM memory tag */
                if(OK != (status = CMIMemoryLock(new_deliv_desc_tag, (void *)&delivery)))
                {
                    CMIMemoryRelease(&new_deliv_desc_tag);
                    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                             "ProcessSWDownloadDescriptors",
                             "CMIMemoryLock failed status : %d", status));
                    return (status);
                }

                memset_s(delivery, sizeof(DLD_DELIVERY_DESC), 0, sizeof(DLD_DELIVERY_DESC));
                /* Assign the tag value to new delivery desc tag */
                delivery->tag = delivery_desc_tag;
                delivery->network.ip.ip_nw_delivery_type = FD_IP_NETWORK_DELIVERY_TYPE_MULTICAST;

                RetrieveIpInfoAndTimeOut(
                                    p_section,
                                    &bits_processed,
                                    delivery,
                                    &source_address_included);

                /* Currently as per the requirement we are supporting only for IPV4 */
                if(IPV4_ADDRESS_TYPE != delivery->network.ip.multicast_delivery.ip_address_type)
                {
                    status = NOT_OK;
                    CMIMemoryRelease(&new_deliv_desc_tag);
                    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                             "ProcessSWDownloadDescriptors",
                             "Address type is IPV6"));
                    break;
                }

                if(INCLUDE_SOURCE_IP_ADDRESS == source_address_included)
                {
                    /* If source address present retrieve it */
                    RetrieveIPAddress(delivery->network.ip.multicast_delivery.ip_address_type,
                                      p_section,
                                      &bits_processed,
                                      delivery->network.ip.multicast_delivery.source_ip_address.ip_v4_address);
                }

                RetrieveIPAddress(delivery->network.ip.multicast_delivery.ip_address_type,
                                  p_section,
                                  &bits_processed,
                                  delivery->network.ip.multicast_delivery.multicast_group_address.ip_v4_address);

                /* Extract port number */
                delivery->network.ip.multicast_delivery.port_no = \
                                            RetrieveShortFromSection(
                                                               p_section,
                                                               &bits_processed);

                write_to_fdca_flag = CheckDescAgainstSTBIdentification(
                                                     p_section,
                                                     desc.end_of_descriptor,
                                                     &bits_processed);

                if(TRUE == write_to_fdca_flag)
                {
                    pl_new_deliv_desc.new_deliv_desc_tag = new_deliv_desc_tag;

                    /* Notify that dld delivery desc has now changed */

                    status = (STATUS)OSQEasyPost((void *)&pl_new_deliv_desc,
                                                 sizeof(DLD_PL_NEW_DELIVERY_DESC),
                                                 DLD_EV_QUEUE, DLD_TASK, DLD_TASK,
                                                 DLD_EV_NEW_DELIVERY_DESC);
                }

                if((NOT_OK == status) || (FALSE == write_to_fdca_flag))
                {
                    CMIMemoryRelease(&new_deliv_desc_tag);
                    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                             "ProcessSWDownloadDescriptors",
                             "status : %d, write_to_fdca_flag = %d",
                             status, write_to_fdca_flag));
                }
            }
            break;

            default:
                DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                        "ProcessSWDownloadDescriptors", "desc 0x%02x skipping unknown", desc.tag));
            break;
        }
        bits_processed = desc.end_of_descriptor;
    }

    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
             "ProcessSWDownloadDescriptors",
             "exit status : %d", status));

    return (status);
}

/***************************************************************************
Function Name   : RetrieveIpInfoAndTimeOut
Description     : This extracts three informations
                  MSB (7th bit) - address type (0 means IPV4)
                  6th bit from LSB - Source address include flag (1 means source address present)
                  6 bits from LSB - timeout value
Pre             :
Post            :
Parameters:     : [In] UBYTE *p_section - section of OCT
                  [In/Out] USHORT *bits_processed - number of bits processed
                  [Out] DLD_DELIVERY_DESC *delivery - download delivery values
Global Effects  :
Returns         : none
***************************************************************************/
static void RetrieveIpInfoAndTimeOut(
                                UBYTE *p_section,
                                USHORT *bits_processed,
                                DLD_DELIVERY_DESC *delivery,
                                UBYTE *source_address_included)
{
    UBYTE byte_data = 0;

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
             "RetrieveIpInfoAndTimeOut", "entry"));

    byte_data = RetrieveByteFromSection(p_section, bits_processed);

    delivery->network.ip.multicast_delivery.ip_address_type = \
            (byte_data & MS_1_BITS_OF_BYTE) ? 1 : 0;

    *source_address_included = (byte_data & MSB_2ND_BIT_OF_BYTE) ? 1 : 0;

    delivery->network.ip.multicast_delivery.download_time_out = \
            (byte_data & LOWER_6_BITS);

    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
             "RetrieveIpInfoAndTimeOut",
             "ip_address_type : %d, source_address_included : %d, download_time_out : %d",
             delivery->network.ip.multicast_delivery.ip_address_type,
             *source_address_included,
             delivery->network.ip.multicast_delivery.download_time_out));

    return;
}

/***************************************************************************
Function Name   : RetrieveIPAddress
Description     : This function extracts the source ip address

Pre             :
Post            :
Parameters:     : [In] UBYTE  address_type - IPV4 or IPV6
                  [In] UBYTE *p_section - section of OCT
                  [In] UBYTE  end_of_desc - end of the descriptor
                  [In/Out] USHORT *bits_processed - number of bits processed
                  [Out] DLD_DELIVERY_DESC *delivery - download delivery values
Global Effects  :
Returns         : none
***************************************************************************/
static void RetrieveIPAddress(
                      UBYTE  address_type,
                      UBYTE  *p_section,
                      USHORT *bits_processed,
                      UBYTE  *ip_address)
{
    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RetrieveIPAddress", "entry"));

    /* check whether address type is IPV4 or not,
     * if IPV4 address extract it.
     */
    if(IPV4_ADDRESS_TYPE == address_type)
    {
        /* get the ip address in ULONG format */
        memcpy_s(ip_address, IPV4_ADDR_LENGTH, p_section + (*bits_processed / BITS_IN_BYTE), IPV4_ADDR_LENGTH);

        *bits_processed += (IPV4_ADDR_LENGTH * BITS_IN_BYTE);

                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveIPAddress",
               "ip_address [%d.%d.%d.%d]",
               ip_address[0],
               ip_address[1],
               ip_address[2],
               ip_address[3]));
    }
    else
    {
        /* IPV6 is not supported */
    }

    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
             "RetrieveIPAddress", "exit"));

    return;

}

/***************************************************************************
Function Name   : CheckDescWithSTBIdentification
Description     : This function extracts the filename.
                  dld delivery desc will be updated only if manufacturer_id,
                  model_id and hardware_id gets match.
Pre             :
Post            :
Parameters:     : [In] UBYTE *p_section - section of OCT
                  [In] UBYTE  end_of_desc - end of the descriptor
                  [In/Out] USHORT *bits_processed - number of bits processed
                  [Out] BOOLEAN write_to_fdca_flag - flag which indicates whether
                        to update fdca or not
Global Effects  :
Returns         : none
***************************************************************************/
static BOOLEAN CheckDescAgainstSTBIdentification(
                             UBYTE  *p_section,
                             USHORT  end_of_desc,
                             USHORT *bits_processed)
{
    UBYTE manufacturer_id = 0;
    UBYTE model_length = 0;
    UBYTE model_id = 0;
    UBYTE hardware_id= 0;
    UBYTE filename_length = 0;
    UBYTE indx_i = 0;
    RX_TYPE rx_type;
    BOOLEAN write_to_fdca_flag = FALSE;

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
             "CheckDescAgainstSTBIdentification", "entry"));

    GetIrdType(&rx_type);
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "CheckDescAgainstSTBIdentification",
             "rx_type.hardware_id : 0x%X, rx_type.manufacturer_id : 0x%X, rx_type.model_id : 0x%X",
             rx_type.hardware_id, rx_type.manufacturer_id, rx_type.model_id));

#ifdef ENHANCED_BOOTLOADER
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "CheckDescAgainstSTBIdentification",
             "rx_type.model_id_bl2 : 0x%x", rx_type.model_id_bl2));
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
         "CheckDescAgainstSTBIdentification",
         "rx_type.model_id_bl2cfg : 0x%x", rx_type.model_id_bl2cfg));
#endif
#endif /* ENHANCED_BOOTLOADER */

    /* Extract manufacturer_id from desc */
    while ((*bits_processed < end_of_desc) &&
           (FALSE == write_to_fdca_flag))
    {
        manufacturer_id = RetrieveByteFromSection(p_section, bits_processed);
        /* Extract model_length */
        model_length    = RetrieveByteFromSection(p_section, bits_processed);

        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "CheckDescAgainstSTBIdentification",
                 "manufacturer_id : 0x%X, model_length : %d",
                 manufacturer_id, model_length));

        indx_i = 0;
        while (indx_i < model_length)
        {
            model_id        = RetrieveByteFromSection(p_section, bits_processed);
            hardware_id     = RetrieveByteFromSection(p_section, bits_processed);
            filename_length = RetrieveByteFromSection(p_section, bits_processed);
            filename_length = filename_length & LOWER_6_BITS;
            indx_i += (3 + filename_length);
            /* Ignore the filename
             * This implementation deals with only updating the IP multicast
             * delivery descriptor fields, but filename will come into picture
             * only in case TFTP delivery descriptor.
             * So we are skipping the parsing of filename.
             */
            *bits_processed += (filename_length * BITS_IN_BYTE);

            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "CheckDescAgainstSTBIdentification",
                     "model_id : 0x%X, hardware_id : 0x%X, filename_length : %d",
                     model_id, hardware_id, filename_length));
            /* check whether manufacturer_id, model_id
             * and hardware_id comes in desc are matching
             * with values stored in BCA
             */
            if((manufacturer_id == rx_type.manufacturer_id) &&
#ifndef ENHANCED_BOOTLOADER
               (model_id == rx_type.model_id) &&
#else
               ((model_id == rx_type.model_id) ||
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
               (model_id == rx_type.model_id_bl2) ||
               (model_id == rx_type.model_id_bl2cfg)) &&
#else
               (model_id == rx_type.model_id_bl2)) &&
#endif
#endif /* ENHANCED_BOOTLOADER */
               (hardware_id == rx_type.hardware_id))
            {
                write_to_fdca_flag = TRUE;
                break;
            }
        }
    }

    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
             "CheckDescAgainstSTBIdentification", "exit"));

    return (write_to_fdca_flag);
}

/***************************************************************************
Function Name   : UpdateDldDeliveryTag
Description     : This function updates the delivery tag
Pre             :
Post            :
Parameters:     : [Out]UBYTE *delivery_desc_tag - delivery tag
Global Effects  :
Returns         : none
***************************************************************************/
static STATUS UpdateDldDeliveryTag(UBYTE *delivery_desc_tag)
{
    STATUS status = OK;

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
             "UpdateDldDeliveryTag", "entry"));

#ifdef HYBRID_FDCA_USED
    if(f_hybrid_fdca_combination & FDCA_DELIVERY_IP_MULTICAST_BIT_MASK)
    {
        *delivery_desc_tag = FD_DELIVERY_TAG_IP_MULTICAST;
    }
    else
    {
        status = NOT_OK;
        return (status);
    }
#else /* !HYBRID_FDCA_USED */
    *delivery_desc_tag = FD_DELIVERY_TAG_IP_MULTICAST;
#endif /* HYBRID_FDCA_USED */

    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
             "UpdateDldDeliveryTag", "delivery_desc_tag : %d, status : %d",
             *delivery_desc_tag, status));

    return (status);
}
#endif /* OCT_USED */

/***************************************************************************
Function Name   : ActionNewLnbConfig
Description     : Handle for msg from SVM indicating lnb change
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_LNB_CONFIG
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewLnbConfig(DLD_PL_NEW_LNB_CONFIG *new_lnb_config)
{
    DLD_FDCA fdca;
    DLD_LNB_CONFIG new_lnb;

    /* Get current fdca */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    ReadFdca(&fdca);
#endif


    /*
      * If is different from what already in FDCA (ULive02383216)
      * In the LNB Structure the member sw_point is not used by the Loader in Bytes to FDCA and FDCA to Bytes conversion.
      * So we are changing this and added new structure DLD_LNB_CONFIG with out sw_point member.
      * comparing only the required members.
      */

	/*
	  * Copying the values read from new LNB config to Local Structure of DLD_FDCA
	  */
	new_lnb.lo1 = new_lnb_config->lnb.lo1;
	new_lnb.lo2 = new_lnb_config->lnb.lo2;
	new_lnb.invert = new_lnb_config->lnb.invert;
	new_lnb.polarisation_mode = new_lnb_config->lnb.polarisation_mode;


	/*
	 * Comparing the entire members of the Local Structure DLD_FDCA with the values read from FDCA with the new LNB config.
	 * The new Local structure will ignore the sw_point member as this not used in FDCA.
	 */
    if( memcmp( (void*)&fdca.lnb, (void*)&new_lnb, sizeof(DLD_LNB_CONFIG) ) != 0)
    {
        /* Rewrite Lnb field */
        /* Correcting the source and length to be copied as per CDSL OSC error fix */
        memcpy_s((void*)&fdca.lnb, sizeof(DLD_LNB_CONFIG), (void*)&new_lnb, sizeof(DLD_LNB_CONFIG));

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
}


/***************************************************************************
Function Name   : ActionNewLnbExConfig
Description     : Handle for msg from SVM indicating lnb change
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_LNB_CONFIG_EX
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewLnbExConfig(DLD_PL_NEW_LNB_CONFIG_EX *new_lnb_config)
{
    DLD_FDCA fdca;
    DLD_LNB_CONFIG new_lnb = {0};

    /* Get current fdca */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    ReadFdca(&fdca);
#endif


    /*
      * If is different from what already in FDCA (ULive02383216)
      * In the LNB Structure the member sw_point is not used by the Loader in Bytes to FDCA and FDCA to Bytes conversion.
      * So we are changing this and added new structure DLD_LNB_CONFIG with out sw_point member.
      * comparing only the required members.
      */

    /*
      * Copying the values read from new LNB config to Local Structure of DLD_FDCA
      */
    new_lnb.lo1 = new_lnb_config->lnb_ex.lo1;
    new_lnb.lo2 = new_lnb_config->lnb_ex.lo2;
    new_lnb.invert = new_lnb_config->lnb_ex.invert;
    new_lnb.polarisation_mode = new_lnb_config->lnb_ex.polarisation_mode;
    new_lnb.switch_point = new_lnb_config->lnb_ex.sw_point;

    /* Based on 22KHZ prefrence, tone mode is set as ON or OFF. Auto mode is not considered as of now */
    if (new_lnb_config->lnb_ex.lnb_22khz_tone == LNB_22KHZ_TONE_INVALID)
    {
        if(TRUE == GetLnb22KHzToneAppPreference())
        {
            new_lnb.tone_mode = LNB_TONE_MODE_22KHZ_ON;
        }
        else
        {
            new_lnb.tone_mode = LNB_TONE_MODE_22KHZ_OFF;
        }
    }
    else if (new_lnb_config->lnb_ex.lnb_22khz_tone == LNB_22KHZ_TONE_ON)
    {
        new_lnb.tone_mode = LNB_TONE_MODE_22KHZ_ON;
    }
    else
    {
        new_lnb.tone_mode = LNB_TONE_MODE_22KHZ_OFF;
    }

    new_lnb.orbital_position = new_lnb_config->lnb_ex.orbital_position;
    new_lnb.west_east_flag = new_lnb_config->lnb_ex.west_east_flag;

    /*
     * Comparing the entire members of the Local Structure DLD_FDCA with the values read from FDCA with the new LNB config.
     * The new Local structure will ignore the sw_point member as this not used in FDCA.
     */
    if( memcmp( (void*)&fdca.lnb, (void*)&new_lnb, sizeof(DLD_LNB_CONFIG) ) != 0)
    {
        /* Rewrite Lnb field */
        /* Correcting the source and length to be copied as per CDSL OSC error fix */
        memcpy_s((void*)&fdca.lnb, sizeof(DLD_LNB_CONFIG), (void*)&new_lnb, sizeof(DLD_LNB_CONFIG));

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
}

/***************************************************************************
Function Name   : ActionNewComp625Std
Description     : Handle for msg from SVM indicating 625 Composite Video change
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_COMP_STD
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewComp625Std(DLD_PL_NEW_COMP_STD *new_composite_standard)
{
    DLD_FDCA fdca;

    /* Get current fdca */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    ReadFdca(&fdca);
#endif

#ifdef FDCA_256
    /* If different from what already in FDCA */
    if(new_composite_standard->composite_standard != fdca.video_std)
    {
        fdca.video_std = new_composite_standard->composite_standard;
#ifdef CORE_FDCA_SET_SD_RES_FOR_ALL_PORTS
        (void)SetSDResForAllPortsinFDCA(&fdca);
#endif
        /* Commit new fdca to NVRAM */
        (void)WriteFdca(&fdca);
    }
#else /* ! FDCA_256 */
    /* If different from what already in FDCA */
    if(new_composite_standard->composite_standard != fdca.video_std_625)
    {
        fdca.video_std_625 = new_composite_standard->composite_standard;

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
#endif /* FDCA_256 */
}

/***************************************************************************
Function Name   : ActionNewComp525Std
Description     : Handle for msg from SVM indicating 525 Composite Video change
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_COMP_STD
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewComp525Std(DLD_PL_NEW_COMP_STD *new_composite_standard)
{
    DLD_FDCA fdca;

    /* Get current fdca */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    ReadFdca(&fdca);
#endif

#ifdef FDCA_256
    /* If different from what already in FDCA */
    if(new_composite_standard->composite_standard != fdca.video_std)
    {
        fdca.video_std = new_composite_standard->composite_standard;
#ifdef CORE_FDCA_SET_SD_RES_FOR_ALL_PORTS
        (void)SetSDResForAllPortsinFDCA(&fdca);
#endif
        /* Commit new fdca to NVRAM */
        (void)WriteFdca(&fdca);
    }
#else /* ! FDCA_256 */
    /* If different from what already in FDCA */
    if(new_composite_standard->composite_standard != fdca.video_std_525)
    {
        fdca.video_std_525 = new_composite_standard->composite_standard;

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
#endif /* FDCA_256 */
}

/***************************************************************************
Function Name   : ActionNewChannelNumber
Description     : Handle for msg from SVM indicating new channel number
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_CHANNEL_NUMBER
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewChannelNumber(DLD_PL_NEW_CHANNEL_NUMBER *new_channel_number)
{
    DLD_FDCA fdca;

    /* Get current fdca */
#ifdef DEBUG_FDCA
        assert(ReadFdca(&fdca) == OK);
#else
        ReadFdca(&fdca);
#endif

    /* If different from what already in FDCA */
    if(new_channel_number->channel_number != fdca.channel_number)
    {
        /* Rewrite channel number field */
        fdca.channel_number = new_channel_number->channel_number;

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
}

/***************************************************************************
Function Name   : ActionNewResolution
Description     : Handle for new video params
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_RESOLUTION
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewResolution(DLD_PL_NEW_RESOLUTION *new_resolution)
{
#ifndef CORE_FDCA_SET_SD_RES_FOR_ALL_PORTS
    DLD_FDCA fdca;

    /*
    ** NOTE: No need to reset AV Port bit when Main image reserve / remove any port
    */

    /* Get current fdca */
#ifdef DEBUG_FDCA
        assert(ReadFdca(&fdca) == OK);
#else
        ReadFdca(&fdca);
#endif

    /* If different from what already in FDCA */
    if( (new_resolution->horz_resolution != fdca.horz_resolution) ||
        (new_resolution->vert_resolution != fdca.vert_resolution) ||
        (new_resolution->scan_mode!= fdca.scan_mode) ||
        (new_resolution->scan_rate != fdca.scan_rate) )
    {
        /* Update fdca field */
        fdca.horz_resolution = new_resolution->horz_resolution;
        fdca.vert_resolution = new_resolution->vert_resolution;
        fdca.scan_mode = new_resolution->scan_mode;
        fdca.scan_rate = new_resolution->scan_rate;

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
#endif
}

/***************************************************************************
Function Name   : ActionNewRegionId
Description     : Handle for new region id
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_REGION_ID
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewRegionId(DLD_PL_NEW_REGION_ID *new_region_id)
{
    DLD_FDCA fdca;

    /* Get current fdca */
#ifdef DEBUG_FDCA
            assert(ReadFdca(&fdca) == OK);
#else
            ReadFdca(&fdca);
#endif

    /* If different from what already in FDCA */
    if((new_region_id->region_id != fdca.region_id))
    {
        /* Update fdca field */
        fdca.region_id = new_region_id->region_id;

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
}

#ifdef ENABLE_FTM_SUPPORT
static void ActionFTMCommandParams(DLD_PL_FTM_CMD_PARAMS *new_ftm_params)
{
    DLD_FDCA fdca;

    /* Get current fdca */
#ifdef DEBUG_FDCA
            assert(ReadFdca(&fdca) == OK);
#else
            ReadFdca(&fdca);
#endif
    /* If different from what already in NVRAM */
    if (new_ftm_params->port_number != fdca.diseqc_str[0])
    {
        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionFTMCommandParams","FDCA - Updating FTM port number info in FDCA %d",
                        new_ftm_params->port_number));

        /* Store SWM Port No. in diseqc_str[0] place */
        fdca.diseqc_str[0] = new_ftm_params->port_number;

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
    else
    {
        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionFTMCommandParams","FDCA - No Change in FTM port number info band %d",
            new_ftm_params->port_number));
    }
}
#endif

/***************************************************************************
Function Name   : ActionNewSatCRParams
Description     : Handle for new SatCR Params
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_SATCR_PARAMS
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewSatCRParams(DLD_PL_NEW_SATCR_PARAMS *new_satcr_params)
{
    DLD_FDCA fdca;
    ULONG user_band_freq;

    /* Get current fdca */
#ifdef DEBUG_FDCA
            assert(ReadFdca(&fdca) == OK);
#else
            ReadFdca(&fdca);
#endif



    /* Get the User Band Frequecny */
    GetUlongFromFourUbytes(fdca.diseqc_str[1], fdca.diseqc_str[2], fdca.diseqc_str[3],
                           fdca.diseqc_str[4], &user_band_freq);

    /* If different from what already in NVRAM */
    if ((new_satcr_params->user_band != (USHORT)(fdca.diseqc_str[0])) ||
        (new_satcr_params->user_band_freq != user_band_freq) )
    {
        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewSatCRParams","FDCA - Updating SATCR user band info in FDCA band %d band freq %ld",
                        new_satcr_params->user_band,
                        new_satcr_params->user_band_freq ));

        /* Store User Band in diseqc_str[0] place */
        fdca.diseqc_str[0] = (UBYTE)new_satcr_params->user_band;

        /* Store the user band frequency in next four bytes in big endian format */
        PutUlongIntoFourUbytes(new_satcr_params->user_band_freq, &fdca.diseqc_str[1],
                               &fdca.diseqc_str[2], &fdca.diseqc_str[3], &fdca.diseqc_str[4]);

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
    else
    {
        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewSatCRParams","FDCA - No Change in FDCA SATCR user band info band %d band freq %ld",
                        new_satcr_params->user_band,
                        new_satcr_params->user_band_freq ));
    }
}


/***************************************************************************
 Function Name  : ActionDiSEqCSwitchModeParams
 Description    : Handle for DiSEqC Switch Mode change.
 Pre            :
 Post           :
 Parameters:    : payload (IN) - DLD_PL_DISEQC_SWITCH_MODE_PARAMS
 Global Effects : changes NVRAM FDCA
 Returns:       : None
 ***************************************************************************/

static void ActionDiSEqCSwitchModeParams(DLD_PL_DISEQC_SWITCH_MODE_PARAMS *diseqc_switch_mode_params)
{
    DLD_FDCA fdca;

    /* Get current fdca */
#ifdef DEBUG_FDCA
            assert(ReadFdca(&fdca) == OK);
#else
            ReadFdca(&fdca);
#endif

    /* If different from what already in NVRAM */
    if(diseqc_switch_mode_params->diseqc_mode != fdca.diseqc_mode)
     {
        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDiSEqCSwitchModeParams","FDCA - Updating DiSEqC switch mode in FDCA %d", diseqc_switch_mode_params->diseqc_mode));

        /* Update fdca field */
        fdca.diseqc_mode = diseqc_switch_mode_params->diseqc_mode;

        WriteFdca(&fdca);
    }
    else
    {
        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDiSEqCSwitchModeParams","FDCA - No Change in FDCA DiSEqC switch mode %d", diseqc_switch_mode_params->diseqc_mode));
    }
}


/***************************************************************************
 * Function Name  : ConvertAPIDiSEqCModeToFDCADiSEqCMode
 * Description    : To covert API DiSEqC switch mode to FDCA DiSEqC switch mode
 * Pre            :
 * Post           :
 * Parameters:    : IN - API diseqc_switch_mode
 *                  OUT - FDCA diseqc_mode
 * Global Effects :
 * Returns:       : STATUS
 ***************************************************************************/
STATUS ConvertAPIDiSEqCModeToFDCADiSEqCMode(DISEQC_SWITCH_MODE diseqc_mode, UBYTE *fd_diseqc_mode)
{
    STATUS status = OK;

    /* convert API diseqc switch mode to FDCA diseqc switch mode */
    switch (diseqc_mode)
    {
        case SWITCH_MODE_NONE :
            *fd_diseqc_mode = FD_NONE;
        break;

        case SWITCH_MODE_DISEQC :
            *fd_diseqc_mode = FD_DISEQC;
        break;

        case SWITCH_MODE_SATCR :
            *fd_diseqc_mode = FD_SATCR;
        break;

        case SWITCH_MODE_FTM :
            *fd_diseqc_mode = FD_SWM;
        break;

        case SWITCH_MODE_EN50607 :
            *fd_diseqc_mode = FD_SATCR_EN50607;
        break;

        default:
            *fd_diseqc_mode = FD_NONE;
            status = ERROR;
    }
    return status;
}


/***************************************************************************
Function Name   : ActionDiSEqCCommandParams
Description     : Handle for msg from SVM indicating diseqc command change
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_DISEQC_CMD_PARAMS
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionDiSEqCCommandParams(DLD_PL_DISEQC_CMD_PARAMS *diseqc_command_params)
{
    UpdateFdcaDiseqc(diseqc_command_params->diseqc_port,
                    diseqc_command_params->polarisation,
                    diseqc_command_params->lnb_band_selection);
}

/*************************************************************************
*   Function name  :ActionImmediateDownload
*
*   Description: This function is called as a response to
*                event DLD_EV_IMMEDIATE posted by the application
*
*   Parameters: Input: DLD_PL_IMMEDIATE structure payload.
*               output: none.
*
*   Returns: none.
**************************************************************************/
static void ActionImmediateDownload(DLD_PL_IMMEDIATE *payload)
{
    DOWNLOAD_EMM self_emm;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionImmediateDownload", " "));

    self_emm.high_priority = (UBYTE)HIGH_PRIORITY_DLD;
    self_emm.switch_on_completion = (UBYTE)SWITCH_ON_COMPLETION_TRUE;

    if ( payload->sw_dwld_type == SW_DWLD_PRIMARY )
    {
        self_emm.download_type = MAIN_RESIDENT_SOFTWARE_DOWNLOAD_TYPE;
        self_emm.user_acceptance = (UBYTE)IMMEDIATE_COMMENCEMENT;
    }
    else if ( payload->sw_dwld_type == SW_DWLD_SECONDARY )
    {
        self_emm.download_type = SECOND_LOADER_DOWNLOAD_TYPE;
        self_emm.user_acceptance = IMMEDIATE_COMMENCEMENT;
    }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    else if ( payload->sw_dwld_type == SW_DWLD_BL2CFG )
    {
        self_emm.download_type = BL2CFG_DOWNLOAD_TYPE;
        self_emm.user_acceptance = IMMEDIATE_COMMENCEMENT;
      }
#endif
    else if ( payload->sw_dwld_type == SW_DWLD_PRIMARY_ON_STANDBY )
    {
        self_emm.download_type = MAIN_RESIDENT_SOFTWARE_DOWNLOAD_TYPE;
        self_emm.user_acceptance = GET_USER_PERMISSION;
      }

    self_emm.new_ird_core_version = payload->sw_version_to_download;

    self_emm.receiver_id.manufacturer_id = 0;
    self_emm.receiver_id.model_id = 0;
    self_emm.receiver_id.hardware_id = 0;
    self_emm.receiver_id.driver_version = 0;
    self_emm.receiver_id.ird_core_version = 0;
#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
    self_emm.application_id = INVALID_APPLICATION_ID;
#endif

    InitiateDownload(&self_emm);

}

/*************************************************************************
*   Function name  :ActionDownloadFromPersistent
*
*   Description: This function is called as a response to
*                event DLD_EV_IMMEDIATE posted by the application
*
*   Parameters: Input: DLD_PL_IMMEDIATE structure payload.
*               output: none.
*
*   Returns: none.
**************************************************************************/
static void ActionDownloadFromPersistent(DLD_PL_PERSISTENT_DOWNLOAD *payload)
{
    ForceDownload(FALSE, NULL, payload);
}

/*************************************************************************
*   Function name:  ActionDLDNewBat
*
*   Description:    This function is called as a response to
*                   event DLD_EV_NEW_BAT posted by the Database Manager
*
*   Parameters:     Input: DLD_PL_NEW_BAT structure payload.
*                   output: none.
*
*   Returns:        none.
**************************************************************************/
static void ActionDLDNewBat(const DLD_PL_NEW_BAT *payload)
{
    STATUS status = NOT_OK;

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
    if(payload->bouquet_id != SSU_BAT_ID)
    {
        DLDMGW_TableAcquried(BAT, (void*)payload);
    }
#endif

    if((TRUE == IsSsuSignalingBATEnabled()) && (payload->bouquet_id == SSU_BAT_ID))
    {
        BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionDLDNewBat", "Entry"));
        (void)ClearDownloadTuningTableUpdateTimer();
        (void)ClearDownloadTuningTable();
        f_Bat_Acquired = TRUE;
        if(TRUE == f_Nit_Acquired)
        {
            status = SSU_UpdateDownloadTuningTable(download_tuning_table, (sizeof(download_tuning_table)/sizeof(DLD_TUNING_TABLE_ENTRY)));
            if(status != OK)
            {
                (void)StartDownloadTuningTableUpdateTimer(ONE_SECOND);
            }
        }
    }
}


/*************************************************************************
*   Function name:  ActionDLDUpdateDownloadTuningTable
*
*   Description:    This function is called as a response to
*                   event DLD_EV_UPDATE_DLD_TUNING_TABLE posted by
*                   the Download Task itself
*   Parameters:     Input: None
*                   output: none.
*
*   Returns: none.
**************************************************************************/
static void ActionDLDUpdateDownloadTuningTable()
{
    STATUS status = NOT_OK;
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionDLDUpdateDownloadTuningTable", "Entry"));
    status = SSU_UpdateDownloadTuningTable(download_tuning_table, MAX_NUM_SSU_LINKAGE);
    if(status != OK)
    {
        (void)StartDownloadTuningTableUpdateTimer(ONE_SECOND);
    }
}

/*************************************************************************
*   Function name  :ActionDLDUpdateDownloadTuningTable
*
*   Description: This function is called as a response to
*                event DLD_EV_STOP_DLD_TUNING_TABLE_UPDATE posted by
*                the APP Task. Update is stopped by stopping the timer
*   Parameters: Input: None
*               output: none.
*
*   Returns: none.
**************************************************************************/
static void ActionDLDStopDownloadTuningTableUpdate()
{
    (void)ClearDownloadTuningTableUpdateTimer();
}
/*************************************************************************
*   Function name  :ActionDLDFrontEndLocked
*
*   Description: This function is called as a response to
*                event DLD_EV_FRONT_END_LOCKED posted by the Service Monitor
*
*   Parameters: Input: DLD_PL_FRONT_END_LOCKED structure payload.
*               output: none.
*
*   Returns: none.
**************************************************************************/

static void ActionDLDFrontEndLocked(const DLD_PL_FRONT_END_LOCKED *payload)
{
    DLD_FDCA fdca;
    DELIVERY_DESC delivery;
    DELIVERY_DESC fdca_delivery;
#ifdef HYBRID_FDCA_USED
    UBYTE delivery_tag_index = 0;
    UBYTE new_del_mask = 0;
    UBYTE update_traversed_del_mask = 0;
    UBYTE temp_del_mask = 0;
    UBYTE temp_new_del_tag = 0;
#endif /* HYBRID_FDCA_USED */

    (void)memset_s((void*)&fdca_delivery, sizeof(DELIVERY_DESC), 0, sizeof(DELIVERY_DESC));

    /* Get current fdca */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    (void)ReadFdca(&fdca);
#endif
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionDLDFrontEndLocked", "Entry"));
    /* If different from what already in FDCA */

    (void)memcpy_s((void *)&delivery, sizeof(DELIVERY_DESC), (void *)&download_tuning_table[scan_object.current_index].delivery, sizeof(DELIVERY_DESC));
#ifdef HYBRID_FDCA_USED
            temp_new_del_tag = ConvertCoreDelTagToApiDelTag(delivery.tag);

            /* value of SC_SATELLITE_DELIVERY_TAG collides with value of FD_DELIVERY_TAG_IPTV,
            resolve such conflicts. And here we do not support IP_TV or/and IP_MULTICAST here */
            temp_new_del_tag = ConvertApiTagToFDCATag(temp_new_del_tag);

            new_del_mask = ConvertFDCADelTagToFDCADelBitMask(temp_new_del_tag);

            if(new_del_mask & f_hybrid_fdca_combination)
            {
                /* Check whether the delivery tag is already present in FDCA or not,
                    if not, then append it */
                while(delivery_tag_index < MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA)
                {
                    /* Convert api to core tag only for comparision */
                    if( fdca.delivery[delivery_tag_index].tag == temp_new_del_tag)
                    {
                        (void)memcpy_s((void*)&fdca_delivery, sizeof(DELIVERY_DESC), (void*)&fdca.delivery[delivery_tag_index], sizeof(DELIVERY_DESC));
                        fdca_delivery.tag = ConvertApiDelTagToCoreTag(fdca_delivery.tag);
                        break;
                    }
                    else
                    {
                        temp_del_mask = ConvertFDCADelTagToFDCADelBitMask(fdca.delivery[delivery_tag_index].tag);

                        if( ( temp_del_mask & f_hybrid_fdca_combination) &&
                            ((update_traversed_del_mask & temp_del_mask) == 0) )
                        {/* Comes here in case of, present delivery tag does not match with incoming
                            delivery tag, but present delivery tag is supported and not yet traversed
                            through it(not repeated), hence increament the loop */
                            update_traversed_del_mask = update_traversed_del_mask | temp_del_mask;

                            delivery_tag_index++;
                        }
                        else
                        {/* Either delivery tag present is not supported or it is a repeated entry */
                            /* Over write (append) delivery_desc field */
                            break;
                        }
                    }
                }

                if(DeliveryEquivalent(&fdca_delivery, &delivery) != TRUE)
                {
                    /* Delivery tag must be converted from DVB value to the value to store in FDCA */
                    delivery.tag = ConvertCoreDelTagToApiDelTag (delivery.tag);

                    delivery.tag = ConvertApiTagToFDCATag(delivery.tag);

                    (void)memcpy_s((void*)&(fdca.delivery[delivery_tag_index]), sizeof(DELIVERY_DESC), (void*)&delivery, sizeof(DELIVERY_DESC));

                    /* Commit new fdca to NVRAM */
                    (void)WriteFdca(&fdca);
                }
            }
            else
            {
                FDCA_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionDLDFrontEndLocked", "ERROR: Not supported, combination supported 0x%x  new_del_tag_mask 0x%x",
                    f_hybrid_fdca_combination, new_del_mask));
            }

#else /* !HYBRID_FDCA_USED */
    if (fdca.delivery.tag == SATELLITE_DELIVERY_TAG)
    {
        /*convert api to core tag only for comparision*/
        fdca_delivery.tag = ConvertApiDelTagToCoreTag(fdca.delivery.tag);
        (void)memcpy_s((void *)&fdca_delivery.network.satellite , sizeof(SATELLITE_DELIVERY), (void *)&fdca.delivery.network.satellite, sizeof(SATELLITE_DELIVERY));
    }
    else
    {
        (void)memcpy_s((void *)&fdca_delivery , sizeof(DELIVERY_DESC), (void *)&fdca.delivery, sizeof(DELIVERY_DESC));
        /*convert api to core tag only for comparision*/
        fdca_delivery.tag = ConvertApiDelTagToCoreTag(fdca_delivery.tag);
    }

    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionDLDFrontEndLocked", "Delivery from FDCA: {0x%X 0x%X 0x%X 0x%X 0x%X}",
           fdca.delivery.network.cable.frequency,
           fdca.delivery.network.cable.symbol_rate,
           fdca.delivery.network.cable.modulation,
           fdca.delivery.network.cable.FEC_inner,
           fdca.delivery.network.cable.FEC_outer));

    if(DeliveryEquivalent(&fdca_delivery, &delivery) != TRUE)
    {

        /* Rewrite delivery_desc field */
        BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionDLDFrontEndLocked", "New Delivery: {0x%X 0x%X 0x%X 0x%X 0x%X}",
                   delivery.network.cable.frequency,
                   delivery.network.cable.symbol_rate,
                   delivery.network.cable.modulation,
                   delivery.network.cable.FEC_inner,
                   delivery.network.cable.FEC_outer));

        /* Delivery tag must be converted from DVB value to the value to store in FDCA */
        delivery.tag = ConvertCoreDelTagToApiDelTag (delivery.tag);
        if(IsTerrestrialTag(delivery.tag) == TRUE)
        {
            /*ULive01280861*/
            ConvertTerrestrialApiDeliveryToDLDDelivery(&fdca.delivery, &delivery);
        }
        else if (delivery.tag == SATELLITE_DELIVERY_TAG)
        {
            fdca.delivery.tag = delivery.tag;
            (void)memcpy_s((void*)&fdca.delivery.network.satellite, sizeof(SATELLITE_DELIVERY), (void*)&delivery.network.satellite, sizeof(SATELLITE_DELIVERY));
        }
        else
        {
            (void)memcpy_s((void*)&fdca.delivery, sizeof(DELIVERY_DESC), (void*)&delivery, sizeof(DELIVERY_DESC));
        }

#ifdef CQ626551
        /*This hard coding is done for TC and should be removed once proper fix is available*/
        fdca.delivery.network.cable.FEC_inner = DVB_FEC_INNER_NONE;
        fdca.delivery.network.cable.FEC_outer = DVB_FEC_OUTER_RS;

        BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionDLDFrontEndLocked", "Before Writefdca: {0x%X 0x%X 0x%X 0x%X 0x%X}",
               fdca.delivery.network.cable.frequency,
               fdca.delivery.network.cable.symbol_rate,
               fdca.delivery.network.cable.modulation,
               fdca.delivery.network.cable.FEC_inner,
               fdca.delivery.network.cable.FEC_outer));
#endif
        /* Commit new fdca to NVRAM */
        (void)WriteFdca(&fdca);
    }
#endif /* HYBRID_FDCA_USED */
    /* Repeatedly try to reset */
    for(;;)
    {
#ifdef CORE_DLD_DBG
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDLDFrontEndLocked", "DLD_TRACE: Updated FDCA values before Reset:"));
        PrintFDCAStructure();
#endif
        (void)HDIResetSTB();
        OSTimeDly(DLD_RESET_TIME * OS_TICK);
    }

    /* Should never get here */
}

/*************************************************************************
*   Function name  :ActionDLDFrontEndNotLocked
*
*   Description: This function is called as a response to
*                event DLD_EV_FRONT_END_NOT_LOCKED posted by the Service Monitor
*
*   Parameters: Input: payload.
*               output: none.
*
*   Returns: none.
**************************************************************************/

static void ActionDLDFrontEndNotLocked(void *payload)
{
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionDLDFrontEndNotLocked", "Entry"));
    (void)CheckDownloadTuningTableNextEntry();
}

/***************************************************************************
Function Name   : ActionDiSEqCCommandParams
Description     : To update diseqc commands in FDCA
Pre             :
Post            :
Parameters:     : payload (IN) - diseqc_port, polarisation and lnb_band_selection
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
void UpdateFdcaDiseqc(UBYTE diseqc_port, UBYTE polarisation, UBYTE lnb_band_selection)
{
#ifndef FDCA_32
    DLD_FDCA fdca;
    UBYTE new_diseqc10_byte;

    /* Get current fdca */
#ifdef DEBUG_FDCA
            assert(ReadFdca(&fdca) == OK);
#else
            ReadFdca(&fdca);
#endif

#ifdef FDCA_256
    if((fdca.diseqc_mode != FD_SATCR) && (fdca.diseqc_mode != FD_SATCR_EN50607))
#endif /* FDCA_256 */
    {
        if(diseqc_port != SELECT_LNB_NONE)
        {
#ifdef PORT_GROUP_COMMAND_USED
            FrameDiseqc10SwitchCmdDataByte(&new_diseqc10_byte,
                                            polarisation,
                                            lnb_band_selection,
                                            diseqc_port);

            FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateFdcaDiseqc","FDCA - Command new %d old %d",
                        new_diseqc10_byte,
                        fdca.diseqc_str[4]));

            /*if(fdca.diseqc_str[4] != new_diseqc10_byte)*/
            /* Removed the "if" condition to allow the boxes in field also to get updated with this new address byte value.
               This is because if the box in field has a match in data byte value, modified address byte value will not be changed
            */
            {
                fdca.diseqc_str[0] = 0x41; /* Length and Repeat */
                fdca.diseqc_str[1] = 0xE0; /* Framing byte */
                fdca.diseqc_str[2] = 0x10; /* Address byte */
                fdca.diseqc_str[3] = 0x38; /* Diseqc command */
                fdca.diseqc_str[4] = new_diseqc10_byte; /* data byte */
                fdca.diseqc_str[5] = 0x00; /* NULL byte - MUST */
            }
#else /* ! PORT_GROUP_COMMAND_USED */
            /* first command - select DiSEqC switch(1x4) option */
            fdca.diseqc_str[0] = 0x31;
            fdca.diseqc_str[1] = 0xE0;
            fdca.diseqc_str[2] = 0x00;

            /* A and B */
            if((diseqc_port == SELECT_LNB_A) || (diseqc_port == SELECT_LNB_B))
            {
                fdca.diseqc_str[3] = 0x23;
            }
            else /* C or D */
            {
                fdca.diseqc_str[3] = 0x27;
            }

            /* second command - select DiSEqC switch(1x4) satellite position */
            fdca.diseqc_str[4] = 0x31;
            fdca.diseqc_str[5] = 0xE0;
            fdca.diseqc_str[6] = 0x00;

            /* A and C */
            if((diseqc_port == SELECT_LNB_A) || (diseqc_port == SELECT_LNB_C))
            {
                fdca.diseqc_str[7] = 0x22;
            }
            else /* B or D */
            {
                fdca.diseqc_str[7] = 0x26;
            }

            /* third command - select polarisation */
            fdca.diseqc_str[8] = 0x31;
            fdca.diseqc_str[9] = 0xE0;
            fdca.diseqc_str[10] = 0x00;

            if(polarisation == DVB_POLARISATION_H ||
                polarisation == DVB_POLARISATION_CL) /* polarisation */
            {
                fdca.diseqc_str[11] = 0x25; /* polarisation - H */
            }
            else
            {
                fdca.diseqc_str[11] = 0x21;    /* polarisation - V */
            }

            /* fourth command - select LNB (L/H) band */
            fdca.diseqc_str[12] = 0x31;
            fdca.diseqc_str[13] = 0xE0;
            fdca.diseqc_str[14] = 0x00;

            if(lnb_band_selection == TRUE) /* 22khz */
            {
                fdca.diseqc_str[15] = 0x24; /* 22khz tone ON */
            }
            else
            {
                fdca.diseqc_str[15] = 0x20;    /* 22khz tone OFF */
            }

            fdca.diseqc_str[16] = 0x00;    /* NULL byte - MUST */
#endif /* PORT_GROUP_COMMAND_USED */

#ifdef FDCA_256
            /* CQ 885199 - DisEqc mode is not updated in FDCA if DisEqc port changed from NONE to others */
            fdca.diseqc_mode = FD_DISEQC;
#endif /* FDCA_256 */

        }
        else /* buffer reset; i.e., no need to send any command */
        {
            FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateFdcaDiseqc","FDCA - Updating DiSEqC Commands to 0"));

#ifdef FDCA_256
            /* CQ 885199 - DisEqc mode is not updated in FDCA if DisEqc port is selected as NONE */
            fdca.diseqc_mode = FD_NONE;
#endif /* FDCA_256 */

            fdca.diseqc_str[0] = 0x00; /* Length and Repeat */
            fdca.diseqc_str[1] = 0x00; /* Framing byte */
            fdca.diseqc_str[2] = 0x00; /* Address byte */
            fdca.diseqc_str[3] = 0x00; /* Diseqc command */
            fdca.diseqc_str[4] = 0x00; /* Data unused */
        }
    }

#ifdef FDCA_256
	FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateFdcaDiseqc","fdca.diseqc_mode : 0x%x",fdca.diseqc_mode));
#endif /* FDCA_256 */

    /* Write the modified FDCA */
    WriteFdca(&fdca);
#endif /* ! FDCA_32 */
}


/***************************************************************************
Function Name   : ActionNewChannelMode
Description     : Handle for msg from SVM indicating channelmode change
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_NEW_CHANNEL_MODE
Global Effects  : changes NVRAM FDCA
Returns         : None
***************************************************************************/
static void ActionNewChannelMode(DLD_PL_NEW_CHANNEL_MODE *new_channel_mode)
{
    DLD_FDCA fdca;

    /* Get current fdca */
#ifdef DEBUG_FDCA
            assert(ReadFdca(&fdca) == OK);
#else
            ReadFdca(&fdca);
#endif

    /* If different from what already in FDCA */
    if(new_channel_mode->channel_mode != fdca.channel_mode)
    {
        /* Rewrite channel mode field */
        fdca.channel_mode = new_channel_mode->channel_mode;

        /* Commit new fdca to NVRAM */
        WriteFdca(&fdca);
    }
}


/*CQ 856558:Updating the best frequency during download spoofing*/
/***************************************************************************
Function Name   : ActionMFNBestFreqUpdate
Description     : Handles the msg for the updation of the best frequency
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_MFN_BEST_FREQ
Global Effects  : changes NVRAM FDCA frequency
Returns         : None
***************************************************************************/
static void ActionMFNBestFreqUpdate(DLD_PL_MFN_BEST_FREQ *best_freq)
{
    DLD_FDCA fdca;
    STATUS status = NOT_OK;

#ifdef HYBRID_FDCA_USED
    UBYTE delivery_tag_index = 0;
#endif /* HYBRID_FDCA_USED && NO_DISEQC_LOADER */

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionMFNBestFreqUpdate", "Best freq received %d", best_freq->mfn_best_freq));

    /* Get current fdca */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    ReadFdca(&fdca);
#endif

#ifdef HYBRID_FDCA_USED

    while(delivery_tag_index < MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA)
    {
        if((FD_DELIVERY_TAG_TERRESTRIAL == fdca.delivery[delivery_tag_index].tag) && (FDCA_DELIVERY_TERRESTRIAL_BIT_MASK & f_hybrid_fdca_combination))
        {
            if(fdca.delivery[delivery_tag_index].network.terrestrial.frequency != best_freq->mfn_best_freq)
            {
                /*update the best frequency*/
                fdca.delivery[delivery_tag_index].network.terrestrial.frequency = best_freq->mfn_best_freq;
                /* Commit new fdca to NVRAM */
                status = WriteFdca(&fdca);
                if(status != OK)
                {
                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionMFNBestFreqUpdate", "Updating FDCA failed"));
                }
                else
                {
                    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionMFNBestFreqUpdate", "Updated FDCA freq %d", fdca.delivery[delivery_tag_index].network.terrestrial.frequency));
                }
            }
            break;
        }
        delivery_tag_index++;
    }

#else /* !HYBRID_FDCA_USED */

    if(fdca.delivery.tag == FD_DELIVERY_TAG_TERRESTRIAL)
    {
        if(fdca.delivery.network.terrestrial.frequency != best_freq->mfn_best_freq)
        {
            /*update the best frequency*/
            fdca.delivery.network.terrestrial.frequency = best_freq->mfn_best_freq;
            /* Commit new fdca to NVRAM */
            status = WriteFdca(&fdca);
            if(status != OK)
            {
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionMFNBestFreqUpdate", "Updating FDCA failed"));
            }
            else
            {
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionMFNBestFreqUpdate", "Updated FDCA freq %d", fdca.delivery.network.terrestrial.frequency));
            }
         }
    }

#endif /* HYBRID_FDCA_USED */

}

/*CQ 862382: Updating the modified best frequency in the FDCA for terrestrial spoofing parameters when the original best frequency is down */
/***************************************************************************
Function Name   : GetTerrestrialDLDServRef
Description     : Provides the terrestrial download service reference
Pre             :
Post            :
Parameters:     : payload (IN) - SERVICE_REF
Global Effects  :
Returns         : None
***************************************************************************/
void GetTerrestrialDLDServRef(SERVICE_REF *dld_serv_ref)
{
    if(dld_serv_ref != NULL)
    {
        *dld_serv_ref = f_dld_ser_ref;
    }
}

/***************************************************************************
Function Name   : ActionNewNit
Description     : Handle for msg from DBM indicating new NIT arrival
Pre             :
Post            :
Parameters:     : payload (IN) - PL_NEW_NIT_SUB_TABLE
Global Effects  : changes NVRAM FDCA with delivery descriptor signalled in
                  Linkage descriptor type 0x09
Returns         : None
***************************************************************************/
static void ActionNewNit(DLD_PL_NEW_NIT *new_nit)
{
    DLD_PL_NEW_DELIVERY_DESC pl_new_delivery_desc;
    DLD_DELIVERY_DESC *new_delivery_desc = NULL;
    MEMORY_TAG new_delivery_desc_tag = NULL;
    DB_ACCESS_CONTROL access;
    SERVICE_REF transport_ref = {0, 0, 0};
    DELIVERY_DESC delivery_descriptor = {0, {{0}}};
    ULONG oui = 0;
    STATUS status = ERROR;
    RX_TYPE stb_bca = {0};
    USHORT home_network_id;
    UBYTE *section;
    UBYTE fdca_lnb_diseqc_updated_by_ssu = FALSE;
    USHORT bits_processed = 0;

    /* Locate NIT sub-table based on Network ID */
    if(new_nit != NULL)
    {
        BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewNit", "NewNit 0x%x", new_nit->network_id));

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
        DLDMGW_TableAcquried(NIT, (void*)new_nit);
#endif

        f_Nit_Acquired = TRUE;
        if(IsSsuSignalingBATEnabled() == TRUE)
        {
            if(TRUE == f_Bat_Acquired)
            {
                status = SSU_UpdateDownloadTuningTable(download_tuning_table, (sizeof(download_tuning_table)/sizeof(DLD_TUNING_TABLE_ENTRY)));
                if(status != OK)
                {
                    StartDownloadTuningTableUpdateTimer(ONE_SECOND);
                }
            }
        }
        else if(IsDownloadSpoofingEnabled() == TRUE)
        {
            if(InitTableAccess(&access, &section, NIT, new_nit->network_id, XCONNECTION_INVALID) == OK)
            {
                oui = GetOuiForSsuProvider ();
                GetIrdType (&stb_bca);

                do
                {
                    if(NitProcessSsuLinkageDescriptor (section, oui, stb_bca, &transport_ref, &bits_processed) == OK)
                    {
#ifndef HYBRID_FDCA_USED
                        (void)memcpy_s((void*)&f_Super_LNB_TS_Ref, sizeof(SERVICE_REF), (void*)&transport_ref, sizeof(SERVICE_REF));
#endif
                        /*
                                             ** NIT can have multiple delivery system descriptors, look currently tuned
                                             ** one to pick the proper one.
                                             */
                        delivery_descriptor.tag  = new_nit->delivery.tag;

                        /*ULive01280861*/
                        /*If terrestrial descriptor, give preference to get DVB-T2 params*/
                        if((delivery_descriptor.tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM) ||
                            (delivery_descriptor.tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM))
                        {
                            delivery_descriptor.tag = (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
                            status = GetDeliveryDescriptor(&transport_ref, &delivery_descriptor);
                            if(status != OK)
                            {
                                /*If DVBT2 parameters are not available then get DVB-T params*/
                                delivery_descriptor.tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;
                                status = GetDeliveryDescriptor(&transport_ref, &delivery_descriptor);
                            }
                        }
                        else
                        {
                            status = GetDeliveryDescriptor(&transport_ref, &delivery_descriptor);
                        }

                        if (status == OK)
                        {
                            UpdateLNBAndDiseqcParamsInFDCAFromSSU(&delivery_descriptor);
                            fdca_lnb_diseqc_updated_by_ssu = TRUE;

                            /* Delivery tag must be converted from DVB value to the value to store in FDCA */
                            delivery_descriptor.tag = ConvertCoreDelTagToApiDelTag (delivery_descriptor.tag);

#ifdef HYBRID_FDCA_USED
                            /* We are not expecting sc values i.e SC_SATELLITE_DELIVERY_TAG and SC_CABLE_DELIVERY_TAG */
                            delivery_descriptor.tag = ConvertApiTagToFDCATag(delivery_descriptor.tag);

                            if( (delivery_descriptor.tag == FD_DELIVERY_TAG_IPTV) ||
                                (delivery_descriptor.tag == FD_DELIVERY_TAG_IP_MULTICAST) ||
                                (delivery_descriptor.tag == FD_DELIVERY_TAG_IMLM))
                            {
                                /* These descriptors are not supposed to come through NIT */
                                continue;
                            }
#else /* !HYBRID_FDCA_USED */
                            if(delivery_descriptor.tag == IP_DELIVERY_TAG)
                            {
                                continue;
                            }
#endif /* HYBRID_FDCA_USED */
                            else
                            {

                                if(CMIMemoryRequest(&new_delivery_desc_tag, NO_DISCARD, sizeof(DLD_DELIVERY_DESC)) == OK)
                                {
                                    if(CMIMemoryLock(new_delivery_desc_tag, (void **)&new_delivery_desc) == OK)
                                    {
                                        (void)memset_s(new_delivery_desc, sizeof(DLD_DELIVERY_DESC), 0,  sizeof(DLD_DELIVERY_DESC));
                                        if(IsTerrestrialTag(delivery_descriptor.tag) == TRUE)
                                        {
                                            /*ULive01280861*/
                                            ConvertTerrestrialApiDeliveryToDLDDelivery(new_delivery_desc, &delivery_descriptor);
                                        }
                                        else if (delivery_descriptor.tag == SATELLITE_DELIVERY_TAG)
                                        {
                                            new_delivery_desc->tag = delivery_descriptor.tag;
                                            (void)memcpy_s((void*)&new_delivery_desc->network.satellite, sizeof(SATELLITE_DELIVERY), (void*)&delivery_descriptor.network.satellite, sizeof(SATELLITE_DELIVERY));
                                        }
                                        else
                                        {
                                           (void)memcpy_s((void*)new_delivery_desc, sizeof(DELIVERY_DESC), (void*)&delivery_descriptor, sizeof(DELIVERY_DESC));
                                        }

                                        if(CMIMemoryUnlock(new_delivery_desc_tag) == OK)
                                        {
                                            pl_new_delivery_desc.new_deliv_desc_tag = new_delivery_desc_tag;
#ifdef FDCA_MULTIPLE_LNB_SUPPORT
                                            UpdateIFForNorthSouth(new_delivery_desc);
#endif


                                            /* Notify that fdld delivery desc has now changed */
                                            (void)OSQEasyPost((void *)&pl_new_delivery_desc, sizeof(DLD_PL_NEW_DELIVERY_DESC),
                                                DLD_EV_QUEUE, DLD_TASK, DLD_TASK, DLD_EV_NEW_DELIVERY_DESC);

/*CQ 856558: Updating the best frequency during download spoofing*/
#ifdef MFN_SCAN

                                            if((delivery_descriptor.tag == (UBYTE)TERRESTRIAL_DELIVERY_TAG) ||
                                            (delivery_descriptor.tag == (UBYTE)FD_DELIVERY_TAG_TERRESTRIAL) ||
                                            (delivery_descriptor.tag == (UBYTE)T2_TERRESTRIAL_DELIVERY_TAG))
                                            {
                                                /*CQ 862382: Updating the modified best frequency in the FDCA for terrestrial spoofing parameters when the original best frequency is down */
                                                (void)memset_s((void*)&f_dld_ser_ref, sizeof(SERVICE_REF), 0,  sizeof(SERVICE_REF));
                                                (void)memcpy_s((void*)&f_dld_ser_ref, sizeof(SERVICE_REF), (void*)&transport_ref, sizeof(SERVICE_REF));
                                                /*Converting the API tag to Core Tag*/
                                                delivery_descriptor.tag = ConvertApiDelTagToCoreTag(delivery_descriptor.tag);
                                                UpdateFreqInFDCAFromNITSuppSection(&transport_ref, &delivery_descriptor);
                                            }

#endif
                                        }
                                        else
                                        {
                                            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewNit", "CMIMemoryUnlock Failed!!!\n"));
                                        }
                                    }
                                    else
                                    {
                                        (void)CMIMemoryRelease(&new_delivery_desc_tag);
                                        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewNit", "CMIMemoryLock Failed!!!\n"));
                                    }
                                }
                                else
                                {
                                    DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewNit", "CMIMemoryRequest Failed!!!\n"));
                                }
                            }
                        }
                       break;
                    }
                    /* Reseting to 0 to parse the next section */
                    bits_processed = 0;
                    status = LocateNextSection(&access, &section);
                } while (status == OK);

                (void)CloseTable(&access);
            }
        }

        if(fdca_lnb_diseqc_updated_by_ssu == FALSE)
        {
            home_network_id = ExtractNetworkIdFromNitTable();

            /* if network_id is same as home network id or home network id is reserved(0)
             * then update LNB and DiSEqC info in FDCA
             */
            if((home_network_id == new_nit->network_id) ||
                (home_network_id == 0))
            {
                (void)UpdateLNBAndDiseqcParamsInFDCAFromNewNIT(&new_nit->delivery);
            }
        }
    }
}

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE dld_events[DLD_MAX_EVENT+1];
EVENT_PROFILING dld_event_profile = {
                                        "DownloadTask",
                                        DLD_MAX_EVENT,
                                        0,
                                        dld_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

/*********************************************************
*  Function Name : APICancelSoftwareDownload
*  Description   : This API is called to cancel software
                    download
*
*  Parameters    : input : none
*                output: none.
*
*  Returns       : OK, NOT_OK
*********************************************************/

STATUS APICancelSoftwareDownload(void)
{
    STATUS status= NOT_OK;

    status = OSQPostPayload( DLD_EV_QUEUE,
                      DLD_EV_CANCEL_DOWNLOAD,
                      NULL,
                      0);

    return (status);
}


/*********************************************************
*  Function Name : APIInitiateSoftwareDownload
*  Description   : This API is called to initiate software
                    download on selected mode
*
*  Parameters    : input : dwldtype: Download Type
*                           sw_dwld_version: version id number
                            user_acceptance: Immediate/standby
*                output: none.
*
*  Returns       : OK, NOT_OK, FEATURE_NOT_SUPPORTED
*********************************************************/

STATUS APIInitiateSoftwareDownload( const SW_DWLD_TYPE  dwldtype, const USHORT sw_dwld_version, SW_DWLD_MODE sw_dwld_mode )
{
    STATUS status= NOT_OK;
    DOWNLOAD_EMM self_emm = {0};
    STB_IDENTITY_EX identity_ex = {0};
    const UBYTE* driver_version = NULL;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIInitiateSoftwareDownload", " "));

    self_emm.high_priority = (UBYTE)HIGH_PRIORITY_DLD;
    self_emm.switch_on_completion = (UBYTE)SWITCH_ON_COMPLETION_TRUE;

    status = APIEnquireSTBIdentityEx(&identity_ex);
    if (status == OK)
    {
        self_emm.receiver_id.manufacturer_id = identity_ex.identity.manufacturer_id;
        self_emm.receiver_id.model_id = identity_ex.identity.model_id;
        self_emm.receiver_id.hardware_id = identity_ex.identity.hardware_id;
    }

    switch(dwldtype)
    {
        case SW_DWLD_PRIMARY:
            self_emm.download_type = MAIN_RESIDENT_SOFTWARE_DOWNLOAD_TYPE;
            self_emm.receiver_id.ird_core_version = identity_ex.identity.core_version;
            break;

        case SW_DWLD_SECONDARY:
            self_emm.download_type = SECOND_LOADER_DOWNLOAD_TYPE;
            self_emm.receiver_id.ird_core_version = identity_ex.software_version_id_bl2;
            break;

        case SW_DWLD_BL2CFG:
            self_emm.download_type = BL2CFG_DOWNLOAD_TYPE;

            status = APIGetSTBProperty(PROPERTY_BSL2_CONFIG_SW_VER, MAX_STB_PROP_DATA_LENGTH, &data[0], &length);
            if(status == OK)
            {
                self_emm.receiver_id.ird_core_version = (USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
            }
            break;

        case SW_DWLD_BL3:
            self_emm.download_type = THIRD_LOADER_DOWNLOAD_TYPE;

            status = APIGetSTBProperty(PROPERTY_BSL3_SW_VER, MAX_STB_PROP_DATA_LENGTH, &data[0], &length);
            if(status == OK)
            {
                self_emm.receiver_id.ird_core_version = (USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
            }
            break;
    }
    self_emm.user_acceptance = (sw_dwld_mode == SW_DWLD_FORCED) ? IMMEDIATE_COMMENCEMENT:GET_USER_PERMISSION;
    self_emm.new_ird_core_version = sw_dwld_version;

    status = APIEnquireDriverVersion(&driver_version);
    if(status == OK)
    {
        self_emm.receiver_id.driver_version = driver_version;
    }

#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
   self_emm.application_id = INVALID_APPLICATION_ID;
#endif

    status = OSQPostPayload( DLD_EV_QUEUE,
                      DLD_EV_INITIATE_DOWNLOAD,
                      &self_emm,
                      sizeof(self_emm));
    return (status);
}

/*********************************************************
*  Function Name : APIInitiateManualDownload
*  Description   : This API is called by the application to initiate
                   software download on selection by the user through the Menu.
*
*  Parameters    : input : dwldtype: Download Type
*                           sw_dwld_version: version id number
*                output: none.
*
*  Returns       : OK, NOT_OK, FEATURE_NOT_SUPPORTED
*********************************************************/

STATUS APIInitiateManualDownload( const SW_DWLD_TYPE  dwldtype, const USHORT sw_dwld_version )
{
    STATUS status= NOT_OK;
    DLD_PL_IMMEDIATE payload = { 0, 0, 0 };

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIInitiateManualDownload",
             "dwldtype %d, sw_dwld_version %d",dwldtype, sw_dwld_version));
    payload.sw_version_to_download = sw_dwld_version;
    payload.sw_dwld_type = (UBYTE)dwldtype;

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    if(( dwldtype == SW_DWLD_PRIMARY ) || ( dwldtype == SW_DWLD_SECONDARY ) || ( dwldtype == SW_DWLD_BL2CFG))
#else
    if(( dwldtype == SW_DWLD_PRIMARY ) || ( dwldtype == SW_DWLD_SECONDARY ))
#endif
    {
        status = OSQPostPayload( DLD_EV_QUEUE,
                          DLD_EV_IMMEDIATE,
                          &payload,
                          sizeof(payload));
    }
    return (status);
}


/*********************************************************
*  Function Name : APIInitiateDownloadFromPersistent
*  Description   : This API is called by the application to initiate
                   software download by using the persisted EMM info.
*
*  Parameters    : input : PERSISTENT_DOWNLOAD_EMM_INFO: emm info
*                output: none.
*
*  Returns       : OK, NOT_OK, FEATURE_NOT_SUPPORTED
*********************************************************/

STATUS APIInitiateDownloadFromPersistent(PERSISTENT_DOWNLOAD_EMM_INFO *emm_info)
{
    STATUS status= NOT_OK;
    DLD_PL_PERSISTENT_DOWNLOAD payload;

    if (NULL == emm_info)
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"APIInitiatePersistentDownload",
                 "EMM info cannot be NULL"));
        return ERROR;
    }

    /* Copy persistent download EMM info to download task payload*/
    (void)memcpy_s((void*)&payload.emm_params, sizeof(PERSISTENT_DOWNLOAD_EMM_INFO), (void*)emm_info, sizeof(PERSISTENT_DOWNLOAD_EMM_INFO));
    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIInitiatePersistentDownload",
             "Initiating persistence download"));

    status = OSQPostPayload( DLD_EV_QUEUE,
                          DLD_EV_PERSISTENT_DOWNLOAD,
                          &payload,
                          sizeof(payload));
    return (status);
}

/**************************************************************************
* Function Name : APIIsThirdPartySWDldRequired
* Description   : This API is used to determine whether there is an upgrade
*                 to the existing version of the third party software
*
* Parameters    : input: tps_id: Identifier for the Third Party Software Component
*
*                       current_version: The software version that is currently
*                                               stored in the NVRAM (EPG / EPGE)
*                                               corresponding to "tps_id"
*
* Returns       : OK
*                 NOT_OK
*
******************************************************************************/
STATUS APIIsThirdPartySWDldRequired (ULONG tps_id, ULONG current_version)
{
    HDI_STATUS status = NOT_OK;
    BOOLEAN update_status = FALSE;
    UBYTE *pimage_address = NULL;

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"APIIsThirdPartySWDldRequired",
             "3rd Party SW id - 0x%X, Current_Version - 0x%X", tps_id, current_version));
    status = HDIGetDeviceSoftwareAddress((void **)&pimage_address);
    if ((status != OK) || (pimage_address == NULL))
    {
        status = NOT_OK;
    }
    else
    {
        update_status = IsSoftwareUpdateRequired(tps_id, current_version, pimage_address);
        if (update_status)
        {
            status = OK;
        }
        else
        {
            status = NOT_OK;
        }
    }

    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"APIIsThirdPartySWDldRequired","ret_Stat - %d", status));

    return (STATUS)status;
}

/**************************************************************************
* Function Name : APIInitiateThirdPartySWDld
* Description   : This API is used to initiate the download of a newer
*                      version of the third party software
*
* Parameters    : input: tps_id: Identifier for the Third Party Software Component
*
*                  device_id: Device Id that needs to be upgraded
*
* Returns       : OK
*                 NOT_OK
*
******************************************************************************/
STATUS APIInitiateThirdPartySWDld(ULONG tps_id, ULONG device_id)
{
    HDI_STATUS status = NOT_OK;
    UBYTE *pimage_address = NULL;
    ULONG number_of_softwares = 0;
    UBYTE bytes_processed = 0;
    ULONG tps_count = 0;
    THIRD_PARTY_SW_ATTRIBUTES tps_def = {0};

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"APIInitiateThirdPartySWDld",
             "3rd Party SW id - 0x%X, device_id - 0x%X", tps_id, device_id));

    status = HDIGetDeviceSoftwareAddress((void **)&pimage_address);
    if ((status != OK) || (pimage_address == NULL))
    {
        status = NOT_OK;
    }
    else
    {
        number_of_softwares = GetULongFromBuffer(pimage_address, &bytes_processed );

        for (tps_count = 0; tps_count < number_of_softwares; tps_count++)
        {
            tps_def.tps_id = GetULongFromBuffer(pimage_address, &bytes_processed );
            tps_def.release_date = GetULongFromBuffer(pimage_address, &bytes_processed );
            tps_def.new_version = GetULongFromBuffer(pimage_address, &bytes_processed );
            tps_def.image_size = GetULongFromBuffer(pimage_address, &bytes_processed );
            tps_def.pimage_location = (UBYTE *)GetULongFromBuffer(pimage_address, &bytes_processed );
            tps_def.image_crc = GetULongFromBuffer(pimage_address, &bytes_processed );

            if (tps_id == tps_def.tps_id)
            {
                DLD_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"APIInitiateThirdPartySWDld", "TPS found, new_version - 0x%X, img_location - 0x%X",
                    tps_def.new_version, tps_def.pimage_location));
                status = OK;
                break;
            }
        }

    }

    if (status == OK)
    {
        status = HDIUpdateDeviceSoftware(device_id, 0, tps_def.pimage_location, tps_def.image_size, tps_def.new_version);
        if (status != OK)
        {
            status = NOT_OK;
        }
    }
    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"APIInitiateThirdPartySWDld",
             "status - 0x%X", status));

    return (STATUS)status;
}

/**************************************************************************
* Function Name : APIGetThirdPartySWInfo
* Description   : This API is used to get the details of the third party
*                      software that was downloaded by a previous call to
*                      APIInitiateThirdPartySWDld()
*
* Parameters    : input: tps_id - Id for the Third Party Software(TPS) Component
*
*                 output: pswinfo - Pointer to the software info structure
*
* Returns       : OK      on success
*                 NOT_OK   on failure
*                 ILLEGAL_PARAMETER Illegal pointer passed as input
******************************************************************************/
STATUS APIGetThirdPartySWInfo (ULONG tps_id, THIRD_PARTY_SW_INFO *pswinfo)
{
    STATUS status = NOT_OK;
    UBYTE *pimage_address = NULL;
    ULONG number_of_softwares = 0;
    UBYTE bytes_processed = 0;
    ULONG tps_count = 0;
    ULONG tps_id_from_header = 0;

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"APIGetThirdPartySWInfo",
             "3rd Party SW id - 0x%X", tps_id));

    if ((tps_id == 0) || (pswinfo == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = HDIGetDeviceSoftwareAddress((void **)&pimage_address);
        if ((status != OK) || (pimage_address == NULL))
        {
            status = NOT_OK;
        }
        else
        {
            number_of_softwares = GetULongFromBuffer(pimage_address, &bytes_processed );

            for (tps_count = 0; tps_count < number_of_softwares; tps_count++)
            {
                tps_id_from_header = GetULongFromBuffer(pimage_address, &bytes_processed );

                if (tps_id == tps_id_from_header)
                {
                    pswinfo->software_release_date = GetULongFromBuffer(pimage_address, &bytes_processed);
                    pswinfo->software_version = GetULongFromBuffer(pimage_address, &bytes_processed);
                    status = OK;
                    break;
                }
                else
                {
                    bytes_processed += 20; /* Skip 20 bytes to get to the next loop in the flash header
                                              containing the info about the third party software */
                }
            }

        }

        DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"APIGetThirdPartySWInfo",
                 "3rd Party SW Version - 0x%X, Release Date - 0x%X, Return Status - 0x%X",
                 pswinfo->software_version, pswinfo->software_release_date, status));
    }

    return status;
}

/***************************************************************************
Function Name   : APISetDownloadWiFiParameters
Description     : Function to update WiFi params in FDCA
Pre             :
Post            :
Parameters:     : payload (IN) - WIFI_PARAMS
Global Effects  : changes the WIFI params
Returns         : STATUS: OK If success
                                      NOT_OK if failed
***************************************************************************/

STATUS APISetDownloadWiFiParameters(WIFI_PARAMS *wifi_params)
{
    STATUS status = ILLEGAL_FEATURE;
    OS_STATUS os_status = OS_FAILURE;
    ULONG ret_ev = 0;
    DLD_PL_SYNC_RETURN  ret_pl = {0};

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"APISetDownloadWiFiParameters", " "));

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT

    if(NULL != wifi_params)
    {
        os_status = OSQEasyPostSyncTimeout((void *) wifi_params,
                                           sizeof(WIFI_PARAMS),
                                           DLD_EV_QUEUE,
                                           APP_TASK,
                                           DLD_TASK,
                                           DLD_EV_WIFI_PARAMETERS,
                                           &ret_ev,
                                           &ret_pl,
                                           sizeof(DLD_PL_SYNC_RETURN),
                                           DLD_WRITE_MAX_WAIT_TIME);
        if(OS_NO_ERR == os_status)
        {
            status = ret_pl.status;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#endif

    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"APISetDownloadWiFiParameters",
                    "status - 0x%X", status));
    return status;

}

/***************************************************************************
Function Name   : APISetMoCAParameters
Description     : Function to update MOCA params
Pre             :
Post            :
Parameters:     : payload (IN) - MOCA_PARAMS
Global Effects  : changes the MoCA params
Returns         : STATUS: OK If success
                                      NOT_OK if failed
                                      ILLEGAL_FEATURE when ENABLE_MOCA_SUPPORT not defined
                                      ILLEGAL_PARAMETER for Illegal pointer passed as input
***************************************************************************/

STATUS APISetMoCAParameters(MOCA_PARAMS *moca_params)
{
    STATUS status = ILLEGAL_FEATURE;

#ifdef ENABLE_MOCA_SUPPORT
    FDCA_MOCA moca_fdca_params = {0};
    UBYTE moca_encrypt_password[MOCA_CRYPTO_PASSWORD_LENGTH] = {0};

    if((moca_params == NULL) || \
       ((moca_params->fdca.password_length != 0) &&(moca_params->fdca.password_length < MOCA_PASSWORD_LENGTH_MIN)) || \
       (moca_params->fdca.password_length > FDCA_MOCA_PASSWORD_SIZE))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        moca_fdca_params.frequency = moca_params->fdca.frequency;
        moca_fdca_params.lof = moca_params->fdca.lof;
        moca_fdca_params.password_length = moca_params->fdca.password_length;
        if(moca_fdca_params.password_length > 0)
        {
            /* Append leading zeros which needed by FDCA */
            (void)memset_s(moca_fdca_params.password,FDCA_MOCA_PASSWORD_SIZE,ASCII_ZERO,(FDCA_MOCA_PASSWORD_SIZE - moca_params->fdca.password_length));
            (void)memcpy_s(&moca_fdca_params.password[(FDCA_MOCA_PASSWORD_SIZE - moca_params->fdca.password_length)],\
                            moca_params->fdca.password_length,
                            moca_params->fdca.password,
                            moca_params->fdca.password_length);
        }

        /*Encrypt the Password before storing in FDCA
              *moca_fdca_params.password contains 17 Bytes of Password contents out of this Byte[1] to Byte[16] will be encrypted and Stored in FDCA */
        status = MoCAPerformCryptoOperation(MOCA_CRYPTO_OPERATION_ENCRYPT,
                                            &moca_fdca_params.password[MOCA_CRYPTO_PASSWORD_START_OFFSET],
                                            (UBYTE *)&moca_encrypt_password);
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MoCAPerformCryptoOperation",
                 "status = %d ", status));
        (void)memcpy_s(&moca_fdca_params.password[MOCA_CRYPTO_PASSWORD_START_OFFSET],\
                            MOCA_CRYPTO_PASSWORD_LENGTH,
                            moca_encrypt_password,
                            MOCA_CRYPTO_PASSWORD_LENGTH);

        status = SetMoCAFDCAParameters(&moca_fdca_params);
    }
#endif
    return status;
}

/***************************************************************************
Function Name   : APIGetMoCAParameters
Description     : Function to Read MOCA params
Pre             :
Post            :
Parameters:     : payload (OUT) - MOCA_PARAMS
Returns         : STATUS: OK If success
                                      NOT_OK if failed
                                      ILLEGAL_FEATURE when ENABLE_MOCA_SUPPORT not defined
                                      ILLEGAL_PARAMETER for Illegal pointer passed as input
***************************************************************************/
STATUS APIGetMoCAParameters(MOCA_PARAMS *moca_params)
{
    STATUS status = ILLEGAL_FEATURE;

#ifdef ENABLE_MOCA_SUPPORT
    USHORT password_count = 0;
    FDCA_MOCA moca_fdca_params = {0};
    ULONG password_length = 0;
    UBYTE moca_decrypt_password[MOCA_CRYPTO_PASSWORD_LENGTH] = {0};

    if(moca_params == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetMoCAFDCAParameters(&moca_fdca_params);
        if(OK == status)
        {
            moca_params->fdca.frequency = moca_fdca_params.frequency;
            moca_params->fdca.lof = moca_fdca_params.lof;
            moca_params->fdca.password_length = moca_fdca_params.password_length;
            moca_params->is_password_valid = FALSE;

            /* Password will be valid when non 0xFF present */
            for(password_count = 0; password_count < FDCA_MOCA_PASSWORD_SIZE; password_count++)
            {
                if(moca_fdca_params.password[password_count] != 0xFF)
                {
                    moca_params->is_password_valid = TRUE;
                    break;
                }
            }
            /*To retrieve the Last saved password when user changes the MoCA \
            Encryption mode in Application from Disable to Enable */
            if (moca_fdca_params.password_length == 0)
            {
                password_length = FDCA_MOCA_PASSWORD_SIZE;
            }
            else if ((moca_fdca_params.password_length < MOCA_PASSWORD_LENGTH_MIN) ||
                     (moca_fdca_params.password_length > FDCA_MOCA_PASSWORD_SIZE))
            {
                moca_params->is_password_valid = FALSE;
                moca_params->fdca.password_length = 0;
                password_length = 0;
            }
            else
            {
                password_length = moca_fdca_params.password_length;
            }
            /* If password is valid, then Decrypt the Encrypted contents stored in FDCA. Byte[1] to Byte[16] stored in FDCA is used for Decryption */
            if(moca_params->is_password_valid == TRUE)
            {
                /* Decrypt the Encrypted Bytes stored in FDCA */
                status = MoCAPerformCryptoOperation(MOCA_CRYPTO_OPERATION_DECRYPT,
                                                    &moca_fdca_params.password[MOCA_CRYPTO_PASSWORD_START_OFFSET],
                                                    (UBYTE *)&moca_decrypt_password);
                DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MoCAPerformCryptoOperation",
                        "status = %d ", status));
                memcpy_s(&moca_fdca_params.password[MOCA_CRYPTO_PASSWORD_START_OFFSET],
                         MOCA_CRYPTO_PASSWORD_LENGTH,
                         moca_decrypt_password,
                         MOCA_CRYPTO_PASSWORD_LENGTH);
                memcpy_s(moca_params->fdca.password,
                         FDCA_MOCA_PASSWORD_SIZE,
                         &moca_fdca_params.password[FDCA_MOCA_PASSWORD_SIZE - password_length],
                         password_length);
            }
        }
    }
#endif
    return status;
}

/**************************************************************************
* Function Name : IsSoftwareUpdateRequired
* Description   : This internal func will get the third party software's
*                   image header from the drivers and check whether a
*                   newer version of the software specified by "tps_id"
*                   is available or not
*
* Parameters    : input:
*                 tps_id - Id for the Third Party Software Component
*                 tps_current_version - Current version of the third party component
*                 pimg_address - The pointer containing the header info
*
*
* Returns       : TRUE - If software upgrade is required
*                 FASLE - If software upgrade not required.
******************************************************************************/

static BOOLEAN IsSoftwareUpdateRequired(ULONG tps_id, ULONG tps_current_version, UBYTE *pimg_address)
{
    BOOLEAN update = FALSE;
    ULONG number_of_softwares = 0;
    UBYTE bytes_processed  = 0;
    ULONG tps_count = 0;
    THIRD_PARTY_SW_ATTRIBUTES tps_attr;

    /* Retrieving the Number of third party softwares available for download */
    number_of_softwares = GetULongFromBuffer(pimg_address, &bytes_processed );
    DLD_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"IsSoftwareUpdateRequired","number of tps in image_addr = %d", number_of_softwares));

    for (tps_count = 0; tps_count < number_of_softwares; tps_count++)
    {
        tps_attr.tps_id = GetULongFromBuffer(pimg_address, &bytes_processed );
        tps_attr.release_date = GetULongFromBuffer(pimg_address, &bytes_processed );
        tps_attr.new_version = GetULongFromBuffer(pimg_address, &bytes_processed );
        tps_attr.image_size = GetULongFromBuffer(pimg_address, &bytes_processed );
        tps_attr.pimage_location = (UBYTE *)GetULongFromBuffer(pimg_address, &bytes_processed );
        tps_attr.image_crc = GetULongFromBuffer(pimg_address, &bytes_processed );
        DLD_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"IsSoftwareUpdateRequired",
            "image_crc = 0x%X, tps_id_from_image = %d,release_date = 0x%X, new_version = 0x%X, image_size = %d, pimage_location = 0x%X",
            tps_attr.image_crc, tps_attr.tps_id, tps_attr.release_date, tps_attr.new_version, tps_attr.image_size, tps_attr.pimage_location));

        if ((tps_id == tps_attr.tps_id) && (tps_current_version != tps_attr.new_version))
        {
            update = TRUE;
            break;
        }
    }

    return update;
}

/***************************************************************************
Function Name   : GetSoftwareDownloadMode
Description     : Maps the appropriate Software download mode
Parameters:     : UBYTE mode, SW_DWLD_MODE* mode
Returns         : STATUS
***************************************************************************/
static STATUS GetSoftwareDownloadMode(UBYTE user_acceptance, SW_DWLD_MODE* mode)
{
    STATUS status = OK;

    switch(user_acceptance)
    {
        case IMMEDIATE_COMMENCEMENT:
            *mode = SW_DWLD_FORCED;
        break;

        case GET_USER_PERMISSION:
            *mode = SW_DWLD_NORMAL;
        break;

        default:
            status = NOT_OK;
        break;
   }

   return status;

}

/***************************************************************************
Function Name   : CheckForDownloadConfirmation
Description     : Checks if an event has to be posted to application (to get user's
                : permission for software update)
Pre             :
Post            :
Parameters:     : DOWNLOAD_EMM *payload
Global Effects  :
Returns         : None
***************************************************************************/
static STATUS CheckForDownloadConfirmation(DOWNLOAD_EMM *payload, PL_DLD_CONFIRM_DOWNLOAD *confirm_download_payload)
{
    BOOLEAN flash_header_valid = FALSE;
    BOOLEAN bl2_flash_header_valid = FALSE;
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    BOOLEAN bl2cfg_flash_header_valid = FALSE;
    BOOLEAN bl3_flash_header_valid = FALSE;
#endif

    USHORT bl2_software_version = 0;
    USHORT software_version = 0;
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    USHORT bl2cfg_software_version = 0;
    USHORT bl3_software_version = 0;
#endif
    STATUS status = NOT_OK;
    BOOLEAN download_valid = FALSE;

    if( ( IsNewEmm(payload)) &&
        ( core_config_params.user_confirm_download == TRUE ) &&
        ( confirm_download_payload != NULL ))
    {
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
        download_valid = IsDownloadEMMValid(payload,&flash_header_valid,&bl2_flash_header_valid,&bl2cfg_flash_header_valid,&bl3_flash_header_valid,
                                            &bl2_software_version,&software_version,&bl2cfg_software_version,&bl3_software_version);


        if((flash_header_valid == TRUE) ||(bl2_flash_header_valid == TRUE) ||(bl2cfg_flash_header_valid == TRUE))
#else
        download_valid = IsDownloadEMMValid(payload,&flash_header_valid,&bl2_flash_header_valid,
                                            &bl2_software_version,&software_version);

        if((flash_header_valid == TRUE) ||(bl2_flash_header_valid == TRUE))
#endif
        {
            if(download_valid == TRUE)
            {
                status = GetSoftwareDownloadMode(payload->user_acceptance, &(confirm_download_payload->download_mode));

				/* Take a Copy of EMM only if really User Acceptance is Required  */
                /* If User Acceptance is not Requried then do not take copy of the EMM */
#ifdef EMM_SWITCH_ON_COMPLETION_USED
                if (confirm_download_payload->download_mode == SW_DWLD_NORMAL)
                {
#endif
                     /* Keep copy to compare with next time based on the download type */
                    if (payload->download_type == SECOND_LOADER_DOWNLOAD_TYPE)
                    {
                        confirm_download_payload->download_type = SW_DWLD_SECONDARY;
                       (void)memcpy_s((void*)&f_current_emm_bl2, sizeof(DOWNLOAD_EMM), (void*)payload, sizeof(DOWNLOAD_EMM));
                        confirm_download_payload->current_version = bl2_software_version;
                    }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
                    else if (payload->download_type == BL2CFG_DOWNLOAD_TYPE)
                    {
                        confirm_download_payload->download_type = SW_DWLD_BL2CFG;
                       (void)memcpy_s((void*)&f_current_emm_bl2cfg, sizeof(DOWNLOAD_EMM), (void*)payload, sizeof(DOWNLOAD_EMM));
                        confirm_download_payload->current_version = bl2cfg_software_version;
                    }
#endif
                    else
                    {
                        confirm_download_payload->download_type = SW_DWLD_PRIMARY;
                        confirm_download_payload->current_version = software_version;
                       (void)memcpy_s((void*)&f_current_emm, sizeof(DOWNLOAD_EMM), (void*)payload, sizeof(DOWNLOAD_EMM));
                    }
                    confirm_download_payload->new_version = payload->new_ird_core_version;
#ifdef EMM_SWITCH_ON_COMPLETION_USED
                }
#endif
            }
        }
    }
    return (status);
}



/***************************************************************************
Function Name   : WriteActivationByteAndVersionToFdca
Description     : Writes the Activation Byte and Software Version to the FDCA.
Pre             :
Post            :
Parameters      : payload (IN) - downloadtype, the Type of Download i.e SECOND_LOADER_DOWNLOAD_TYPE or MAIN_RESIDENT_SOFTWARE_DOWNLOAD_TYPE
			    payload (IN) - software_version, the version of the software for download.
Global Effects  : Modifies FDCA, with Activation Byte and New Software Version to be downloaded.
Returns         : None
***************************************************************************/
void WriteActivationByteAndVersionToFdca(USHORT download_type, USHORT software_version)
{
    DLD_FDCA fdca;
    UBYTE generic_activation_byte = 0;

    if (ReadFdca(&fdca) == OK)
    {
        generic_activation_byte = GetLoaderActivationByte(DLD_INIT_APP_NORMAL);
        if (download_type == SECOND_LOADER_DOWNLOAD_TYPE)
        {
            fdca.activation_byte_loader2 = generic_activation_byte;
            fdca.sw_upgrade_version_loader2 = software_version;
        }
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
        else if (download_type == BL2CFG_DOWNLOAD_TYPE)
        {
            fdca.activation_byte_loader3 = generic_activation_byte;
            fdca.sw_upgrade_version_loader3 = software_version;
        }
#endif
        else
        {
            fdca.activation_byte_loader1 = generic_activation_byte;
            fdca.sw_upgrade_version_loader1 = software_version;
        }

        if (WriteFdca(&fdca) != OK)
        {
            DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"WriteActivationByteAndVersionToFdca", "WriteFdca() Failed !!!\n"));
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"WriteActivationByteAndVersionToFdca","act_byte:%u,software_version:%u download_type=%u",
                generic_activation_byte,
                software_version,
                download_type));
        }
    }
    else
    {
        DLD_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"WriteActivationByteAndVersionToFdca", "ReadFdca() Failed !!!\n"));
    }
}




/***************************************************************************
Function Name   : DownloadTask
Description     : Handles download events
Pre             :
Post            :
Parameters:     : pdata (IN) - not used
Global Effects  : Modifies FDCA, Reset STB
Returns         : None
***************************************************************************/
void DownloadTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    void *dld_payload;
    ULONG dld_event;
    PL_DLD_CONFIRM_DOWNLOAD confirm_download_payload;
    DLD_PL_SYNC_RETURN sync_return;
    OS_STATUS os_status;

    /* Initialise and clear all diagnostics */
    InitDldDiagnostics();

    /* Start the Download OS Task in a synchronised manner */
    SyncTask();

    /* Initialise Dldstore vars from flash and Non Volatile Mem */
    InitDldTask();

    /* Once the download task starts, it is there forever */
    for (;;)
    {
        msg = OSQPend(DLD_EV_QUEUE, OS_NO_TIMEOUT, &err);

        if(msg != NULL)
        {
            dld_event = msg->msg_ev;
            dld_payload = msg->msg_pl;

            /* Used for event profiling */
            EVENT_TRACE_SET_IN_TIME(dld_event_profile, dld_event);

            switch(dld_event)
            {
                case DLD_EV_INSTRUCT_DLD:
                   if (( CheckForDownloadConfirmation((DOWNLOAD_EMM*)(dld_payload), &confirm_download_payload) == OK)
#ifndef EMM_SWITCH_ON_COMPLETION_USED
                       )
#else
                        /* Viasat Requirement is to Present OSD only if User_Acceptance is Required  */
                        /* If User Acceptance is not set in EMM, then OSD should not be displayed */
                        /* Using the already existing Viasat FD to realize this behvaiour  */
                       && (confirm_download_payload.download_mode == SW_DWLD_NORMAL))
#endif  /*  EMM_SWITCH_ON_COMPLETION_USED */
                   {

                        /* Viasat wants the Feature of Download to Happen even when the STB is rebooted */
                        /* Use the existing Viasat FD to enable this feature */
#ifdef EMM_SWITCH_ON_COMPLETION_USED
                         WriteActivationByteAndVersionToFdca( ((DOWNLOAD_EMM*)dld_payload)->download_type, ((DOWNLOAD_EMM*)dld_payload)->new_ird_core_version);
#endif   /*  EMM_SWITCH_ON_COMPLETION_USED   */


                        /* Post an event to application with download type, download version and download mode in payload.
                                           * It is application's responsibility to call APIInitiateManualDownload to start download.
                                           */
                         os_status = OSQEasyPostDlyLoop(&confirm_download_payload,
                                            sizeof(PL_DLD_CONFIRM_DOWNLOAD),
                                            APP_EV_QUEUE,
                                            DLD_TASK,
                                            APP_TASK,
                                            EV_USER_CONFIRM_DOWNLOAD,
                                            DLD_WAIT_TICKS,
                                            DLD_TRY_TIMES);
                         /* Set the Diagnostics status */
                         if(os_status == OK)
                         {
                            DOWNLOAD_EMM* dld_emm = (DOWNLOAD_EMM*)(dld_payload);

                            if(dld_emm->download_type == SECOND_LOADER_DOWNLOAD_TYPE)
                            {
                                SetDiagnosticStatus(DLD_DIAG_BL2,DLD_WAIT_USER);
                                SetDiagnosticVersion(DLD_DIAG_BL2,f_current_emm_bl2.new_ird_core_version);
                            }
                            else if(dld_emm->download_type == BL2CFG_DOWNLOAD_TYPE)
                            {
                                SetDiagnosticStatus(DLD_DIAG_BL2CFG,DLD_WAIT_USER);
                                SetDiagnosticVersion(DLD_DIAG_BL2CFG,f_current_emm_bl2cfg.new_ird_core_version);
                            }
                            else
                            {
                                SetDiagnosticStatus(DLD_DIAG_MRS,DLD_WAIT_USER);
                                SetDiagnosticVersion(DLD_DIAG_MRS,f_current_emm.new_ird_core_version);
                            }
                         }
                   }
                   else
                   {
                      InitiateDownload((DOWNLOAD_EMM*)(dld_payload));
                   }
                   break;

                case DLD_EV_NEW_STANDBY_MODE:
                    ActionNewStandbyMode((DLD_PL_NEW_STANDBY_MODE*)(dld_payload));
                    sync_return.status = OK;
                    break;

                case DLD_EV_TIMER_ELAPSED:
                    ActionStartDldTimerElapsed();
                    break;

                case DLD_EV_NEW_DELIVERY_DESC:
                    ActionNewDeliveryDesc((DLD_PL_NEW_DELIVERY_DESC*)(dld_payload));
                    break;

                case DLD_EV_SET_DELIVERY_TYPE:
                     ActionSetDeliveryType((DLD_PL_NEW_DELIVERY_TYPE*)(dld_payload));
                     break;

                case DLD_EV_NEW_LNB_CONFIG:
                    ActionNewLnbConfig((DLD_PL_NEW_LNB_CONFIG*)(dld_payload));
                    break;

                case DLD_EV_NEW_LNB_CONFIG_EX:
                    ActionNewLnbExConfig((DLD_PL_NEW_LNB_CONFIG_EX*)(dld_payload));
                    break;

                case DLD_EV_NEW_625_COMP_STD:
                    ActionNewComp625Std((DLD_PL_NEW_COMP_STD*)(dld_payload));
                    break;

                case DLD_EV_NEW_525_COMP_STD:
                    ActionNewComp525Std((DLD_PL_NEW_COMP_STD*)(dld_payload));
                    break;

                case DLD_EV_NEW_CHANNEL_NUMBER:
                    ActionNewChannelNumber((DLD_PL_NEW_CHANNEL_NUMBER*)(dld_payload));
                    break;

                case DLD_EV_NEW_CHANNEL_MODE:
                    ActionNewChannelMode((DLD_PL_NEW_CHANNEL_MODE*)(dld_payload));
                    break;

                case DLD_EV_NEW_NIT:
                    ActionNewNit((DLD_PL_NEW_NIT*)(dld_payload));
                    break;
                case DLD_EV_NEW_CONFIG_DOC:
                    ActionNewConfigDoc();
                    break;
                case DLD_EV_NEW_RESOLUTION:
                    ActionNewResolution((DLD_PL_NEW_RESOLUTION*)(dld_payload));
                    break;

                case DLD_EV_NEW_REGION_ID:
                    ActionNewRegionId((DLD_PL_NEW_REGION_ID*)(dld_payload));
                    break;

                case DLD_EV_NEW_SATCR_PARAMS:
                    ActionNewSatCRParams((DLD_PL_NEW_SATCR_PARAMS*)(dld_payload));
                    break;

                case DLD_EV_DISEQC_SWITCH_MODE_PARAMS:
                    ActionDiSEqCSwitchModeParams((DLD_PL_DISEQC_SWITCH_MODE_PARAMS*)(dld_payload));
                    break;

                case DLD_EV_DISEQC_CMD_PARAMS:
                    ActionDiSEqCCommandParams((DLD_PL_DISEQC_CMD_PARAMS*)(dld_payload));
                    break;

#ifdef ENABLE_FTM_SUPPORT
                case DLD_EV_FTM_CMD_PARAMS:
                    ActionFTMCommandParams((DLD_PL_FTM_CMD_PARAMS*)(dld_payload));
                    break;
#endif
                case DLD_EV_IMMEDIATE:
                     ActionImmediateDownload((DLD_PL_IMMEDIATE*)dld_payload);
                     break;

                 case DLD_EV_INITIATE_DOWNLOAD:
                    /* Cancel any previous download */
                    CancelDownload();
                    InitiateDownload((DOWNLOAD_EMM*)(dld_payload));
                    break;

                 case DLD_EV_PERSISTENT_DOWNLOAD:
                     ActionDownloadFromPersistent((DLD_PL_PERSISTENT_DOWNLOAD*)dld_payload);
                     break;

                 case DLD_EV_CANCEL_DOWNLOAD:
                    CancelDownload();
                    break;

                 case DLD_EV_NEW_BAT:
                    ActionDLDNewBat((DLD_PL_NEW_BAT *)dld_payload);
                    break;

                 case DLD_EV_FRONT_END_LOCKED:
                    ActionDLDFrontEndLocked((DLD_PL_FRONT_END_LOCKED *)dld_payload);
                    break;

                case DLD_EV_FRONT_END_NOT_LOCKED:
                    ActionDLDFrontEndNotLocked(dld_payload);
                    break;

                case DLD_EV_UPDATE_DLD_TUNING_TABLE:
                    ActionDLDUpdateDownloadTuningTable();
                    break;
                case DLD_EV_STOP_DLD_TUNING_TABLE_UPDATE:
                    ActionDLDStopDownloadTuningTableUpdate();
                    break;
                case DLD_EV_UPDATE_MFN_BEST_FREQ:
                    ActionMFNBestFreqUpdate((DLD_PL_MFN_BEST_FREQ *)(dld_payload));
                    break;
                /* ULive01505101 - Supporting IP multicast software download through OCT */
#ifdef OCT_USED
                case DLD_EV_NEW_OCT:
                    ActionDLDNewOct();
                    break;
#endif /*OCT_USED */
                case DLD_EV_MoCA_UPDATE_PARAMS:
                    ActionMoCAUpdateParams((DLD_PL_MoCA_UPDATE_PARAMS *)dld_payload);
                    break;
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
                case DLD_EV_WIFI_PARAMETERS:
                    ActionWiFiUpdateParams((WIFI_PARAMS *)dld_payload);
                    break;
#endif
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
                case DLD_EV_INSTRUCT_IPC_SW_DLD:
                    DLDMGW_ParseIpcDldEmm((DOWNLOAD_EMM*)(dld_payload));
                    break;
                case DLD_EV_NULL_CONSUMER_UPDATE:
                    DLDMGW_HandleNullConsumerUpdate(dld_payload);
                    break;
                case DLD_EV_START_IPC_SOFTWARE_DOWNLOAD:
                    DLDMGW_StartDownload();
                    break;
                case DLD_EV_MHC_AC_ACQUIRED:
                    DLDMGW_AcAcquired(dld_payload);
                    break;
                case DLD_EV_MHC_MODULE_ACQUIRED:
                    DLDMGW_ModuleAcquired(dld_payload);
                    break;
                case DLD_EV_MHC_RETRY_MODULE_ACQUISITION:
                    DLDMGW_ModuleAcquisitionFailed(dld_payload);
                    break;
#ifdef FEATURE_DISK_SPINDOWN
                case DLD_EV_HDD_READY:
                    DLDMGW_ModuleAcquisitionOnHddReady();
                    break;
#endif
#endif
#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
                case DLD_EV_NEW_IPC_SOFTWARE_DOWNLOAD:
                    DLDIPC_InitiateIpcSwDld(dld_payload);
                    break;
#endif
                default:
                    {
                        DOWNLOAD_EMM* dld_emm = (DOWNLOAD_EMM*)(dld_payload);

                        if(dld_emm->download_type == SECOND_LOADER_DOWNLOAD_TYPE)
                        {
                            DldError(DLD_DIAG_BL2,DLD_UNEXPECTED_EVENT);
                        }
                        else if(dld_emm->download_type == BL2CFG_DOWNLOAD_TYPE)
                        {
                            DldError(DLD_DIAG_BL2CFG,DLD_UNEXPECTED_EVENT);
                        }
                        else if(dld_emm->download_type == THIRD_LOADER_DOWNLOAD_TYPE)
                        {
                            DldError(DLD_DIAG_BL3,DLD_UNEXPECTED_EVENT);
                        }
                        else
                        {
                            DldError(DLD_DIAG_MRS,DLD_UNEXPECTED_EVENT);
                        }
                    }
                    break;
            }

            /* If using a pending mailbox then get the function status and */
            /* return it to the APPLICATION */
            if (msg->mailbox)
            {
                OSSyncResponse(&sync_return, sizeof(sync_return), msg->mailbox, DLD_TASK, 0, DLD_EV_SYNC_RETURN, msg->mb_count);
            }

            OSFreeMsgBuffer(msg);
            /* Used for event profiling */
            EVENT_TRACE_SET_OUT_TIME(dld_event_profile);
        }
    }
}

/***************************************************************************
Function Name   : APIConfirmPlaybackStopped
Description     : Called by the Application into the Core to confirm that the
                  playback has stopped and all housekeeping associated with
                  stopping playback is complete.
Pre            :
Post           :
Parameters:    :
Global Effects :
Returns        : None
***************************************************************************/
void APIConfirmPlaybackStopped(void)
{
    /* Allow Forced dld to continue now the EPG has stopped playback connections */
    OSSemPost(playback_sem);
}

/***************************************************************************
Function Name   : ForcedDldImminent
Description     : Called from service monitor when a new xconnection needs
                  to be configured.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         : BOOLEAN - TRUE if a forced dld is about to start
***************************************************************************/
BOOLEAN ForcedDldImminent(void)
{
    return (f_ForcedDldImminent);
}

/***************************************************************************
Function Name   : GetFdcaResolution
Description     : Function to get the current resolution from FDCA.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         :
***************************************************************************/
STATUS GetFdcaResolution(FDCA_RESOLUTION *resolution)
{
    STATUS status = NOT_OK;
    DLD_FDCA fdca;

    /*
    ** NOTE: No need to reset AV Port bit when Main image reserve / remove any port
    */

    if (resolution != NULL) {
        #ifdef DEBUG_FDCA
                assert(ReadFdca(&fdca) == OK);
        #else
                ReadFdca(&fdca);
        #endif

        switch (fdca.scan_rate)
        {
            case FDCA_REFRESH_RATE_25HZ:
                resolution->scan_rate = RF_25HZ;
                break;

            case FDCA_REFRESH_RATE_50HZ:
                resolution->scan_rate = RF_50HZ;
                break;

            case FDCA_REFRESH_RATE_30HZ:
                resolution->scan_rate = RF_30HZ;
                break;

            case FDCA_REFRESH_RATE_60HZ:
                resolution->scan_rate = RF_60HZ;
                break;

            case FDCA_REFRESH_RATE_29_97HZ:
                resolution->scan_rate = RF_29_97HZ;
                break;

            case FDCA_REFRESH_RATE_59_94HZ:
                resolution->scan_rate = RF_59_94HZ;
                break;

            case FDCA_REFRESH_RATE_24HZ:
                resolution->scan_rate = RF_24HZ;
                break;

            case FDCA_REFRESH_RATE_23_976HZ:
                resolution->scan_rate = RF_23_976HZ;
                break;

            default:
                /* This case should never come */
                resolution->scan_rate = RF_PASS_THROUGH;
                break;
        }

        /* As per STA-7950, convert the scan mode. */
        switch (fdca.scan_mode)
        {
            case FDCA_SCAN_MODE_PROGRESSIVE:
                resolution->scan_mode = PROGRESSIVE;
                break;

            case FDCA_SCAN_MODE_INTERLACED:
            default:
                resolution->scan_mode = INTERLACED;
        }

        resolution->horz_resolution = fdca.horz_resolution;
        resolution->vert_resolution = fdca.vert_resolution;

        status = OK;
    }

    return status;
}

/***************************************************************************
Function Name   : SetFdcaResolution
Description     : Function to set the current resolution in FDCA.
Pre             :
Post            :
Parameters:     :
Global Effects  :
Returns         :
***************************************************************************/
STATUS SetFdcaResolution(FDCA_RESOLUTION *resolution)
{
    STATUS status = NOT_OK;
    DLD_PL_NEW_RESOLUTION resolution_payload;

    /*
    ** NOTE: No need to reset AV Port bit when Main image reserve / remove any port
    */

    /*
    ** As per STA-7950, video scan rate value must be specify the scan rate
    ** in multiples of 0.01 Hz
    */
    switch (resolution->scan_rate)
    {
        case RF_25HZ:
            resolution_payload.scan_rate = FDCA_REFRESH_RATE_25HZ;
            break;

        case RF_50HZ:
            resolution_payload.scan_rate = FDCA_REFRESH_RATE_50HZ;
            break;

        case RF_30HZ:
            resolution_payload.scan_rate = FDCA_REFRESH_RATE_30HZ;
            break;

        case RF_60HZ:
            resolution_payload.scan_rate = FDCA_REFRESH_RATE_60HZ;
            break;

        case RF_29_97HZ:
            resolution_payload.scan_rate = FDCA_REFRESH_RATE_29_97HZ;
            break;

        case RF_59_94HZ:
            resolution_payload.scan_rate = FDCA_REFRESH_RATE_59_94HZ;
            break;

        case RF_24HZ:
            resolution_payload.scan_rate = FDCA_REFRESH_RATE_24HZ;
            break;

        case RF_23_976HZ:
            resolution_payload.scan_rate = FDCA_REFRESH_RATE_23_976HZ;
            break;

        case RF_PASS_THROUGH:
        default:
            resolution_payload.scan_rate = FDCA_REFRESH_RATE_50HZ;
            break;
    }

    /* As per STA-7950, convert the scan mode. */
    switch (resolution->scan_mode)
    {
        case PROGRESSIVE:
            resolution_payload.scan_mode = FDCA_SCAN_MODE_PROGRESSIVE;
            break;

        case INTERLACED:
        default:
            resolution_payload.scan_mode = FDCA_SCAN_MODE_INTERLACED;
    }

    resolution_payload.horz_resolution = resolution->horz_resolution;
    resolution_payload.vert_resolution = resolution->vert_resolution;

    /* Notify FDLD support task that video parameters has changed */
    if (OSQEasyPost((void *)&resolution_payload, sizeof(DLD_PL_NEW_RESOLUTION),
                     DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_NEW_RESOLUTION) != OS_NO_ERR)
    {
        status = NOT_OK;
    }

    return status;
}

/***************************************************************************
 Function Name  : GetSoftwareVersionNumber
 Description    : gets software version number present in the flash based on
                : software type(main or bl2 software).
 Pre            :
 Post           :
 Parameters:    : SOFTWARE_VERSION *psoftware_version (pointer to psoftware_version)
                : BL2_FLASH_HEADER_STATUS *bl2_flash_header_status=> returns the status
                                                                     of BL2 flash header.
                  NOTE: 'bl2_flash_header_status' is added to satisfy the MRSR 3-1
                        requirement in HDI-DSN-172. This may be passed as NULL in cases
                        where BL2 version number/validity doesn't make sense.
 Global Effects :
 Returns:       : BOOLEAN   TRUE if flash header validation passes.
                            FASLE if flash header validation fails.
 ***************************************************************************/
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
BOOLEAN GetSoftwareVersionNumber(SOFTWARE_VERSION *psoftware_version,BL2_FLASH_HEADER_STATUS *bl2_flash_header_status,BL2CFG_FLASH_HEADER_STATUS *bl2cfg_flash_header_status)
#else
BOOLEAN GetSoftwareVersionNumber(SOFTWARE_VERSION *psoftware_version,BL2_FLASH_HEADER_STATUS *bl2_flash_header_status)
#endif
{
    UBYTE *flash_header_addr = NULL;
    FLASH_HDR flash_hdr = {0};
    BOOLEAN flash_header_valid = FALSE;
    UBYTE *bl2_flash_header_addr = NULL;
    FLASH_HDR bl2_flash_hdr = {0};
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    UBYTE *bl2cfg_flash_header_addr = NULL;
    FLASH_HDR bl2cfg_flash_hdr = {0};
#endif
    if(psoftware_version != NULL)
    {
        GetSoftwareFlashAddr(&flash_header_addr);

        flash_header_valid = ValidFlashHeader(flash_header_addr, &flash_hdr);
        if(flash_header_valid == TRUE)
        {
            psoftware_version->main_software_version = flash_hdr.software_version_id;
        }
        else
        {
            /* flash header validation failed */
            BAT_SSU_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetSoftwareVersionNumber",
                "ERROR: mrs flash header validation failed"));
        }
#ifdef ENHANCED_BOOTLOADER
        if(flash_header_valid == TRUE)
        {
            if(GetBL2FlashAddr(&bl2_flash_header_addr) == OK)
            {
                if(ValidFlashHeader(bl2_flash_header_addr, &bl2_flash_hdr) == TRUE)
                {
                    psoftware_version->bl2_software_version = bl2_flash_hdr.software_version_id;
                    if(bl2_flash_header_status != NULL)
                    {
                        /*BL2 flash header is present and is also valid*/
                        *bl2_flash_header_status = BL2_FLASH_HEADER_PRESENT_VALID;
                    }
                }
                else
                {
                    /*This else part is for mrsr 3-1 requirement in HDI-DSN-172*/
                    /*Even if the flash header for BL2 is invalid, the download of BL2 should be supported*/
                    if(bl2_flash_header_status != NULL)
                    {
                        /*BL2 flash header is present and but invalid*/
                        *bl2_flash_header_status = BL2_FLASH_HEADER_PRESENT_INVALID;
                    }
                }
            }
            else
            {
                /*BL2 flash header is not present*/
                *bl2_flash_header_status = BL2_FLASH_HEADER_NOT_PRESENT;
                psoftware_version->bl2_software_version = flash_hdr.software_version_id_bl2;
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
                /*BL2 CFG flash header is not present*/
                *bl2cfg_flash_header_status = BL2CFG_FLASH_HEADER_NOT_PRESENT;
                psoftware_version->bl2cfg_software_version = flash_hdr.software_version_id_bl2cfg;
#endif
            }
        }
#endif
    }

    BAT_SSU_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetSoftwareVersionNumber",
        "flash_header_valid: %d", flash_header_valid));

    return (flash_header_valid);
}

/***************************************************************************
Function Name  : FGDLNewConfigDoc
Description    : This function would be called whwnever a new version of
                 configuration document has been arrived.
Pre            :
Post           :
Parameters:    :
Global Effects :
Returns:       :
***************************************************************************/
void FGDLNewConfigDoc(void)
{
   OSQEasyPost(NULL, 0, DLD_EV_QUEUE, OSGetTaskID(), DLD_TASK, DLD_EV_NEW_CONFIG_DOC);
}

#ifdef TEST_FDCA

#include "hdifront.h"

/***************************************************************************
Function Name  : TestApp
Description    : To test different function pertaining to DLD_FDCA structure
Pre            :
Post           :
Parameters:    :
Global Effects :
Returns:       :
***************************************************************************/
void TestApp(void)
{
    /***local declaration *****/
    DLD_FDCA fdcaval,rfdcaval;
    USHORT loop;

    typedef struct {
        USHORT value;
        char *string;
    }testdld;

    typedef struct {
        UBYTE value;
        char * string;
    }testdldbyte;


    USHORT arraylength;
    LNB_CONFIG arraylnb[]= {
                            {3000, 1233, 3333, FALSE,0 }
                           };

    /********************** DLD_FDCA strcut with read and write****************************/
    /*====initialization of values for the elements in the structure DLD_FDCA====*/

    SATELLITE_DELIVERY stlt_delv = {
            1000,       //frequency;
            21,         //symbol_rate;
            2,          //orbital_position;
            2,          //modulation;
            FEC_3_4,    //FEC_inner;
            0,          //west_east_flag;
            0           //polarisation;
        };

    DELIVERY_DESC delv_desc;

    delv_desc.tag=FD_DELIVERY_TAG_SATELLITE;
    delv_desc.network.satellite=stlt_delv;

    fdcaval.activation_byte_loader1 = GetLoaderActivationByte(DLD_INIT_AUTO);
    fdcaval.sw_upgrade_version_loader1=2000;
    fdcaval.lnb=arraylnb[0];
    fdcaval.delivery=delv_desc;

    fdcaval.video_std =CS_PAL_BG;

    fdcaval.video_std_625 =CS_PAL_BG;
    fdcaval.video_std_525=CS_PAL_BG;

    fdcaval.channel_mode=EUR_UHF;
    fdcaval.channel_number=0x45;

    for(loop=0;loop<DISEQC_SIZE;loop++)
        fdcaval.diseqc_str[loop]=0x45;

    fdcaval.version_number=0x45;
    fdcaval.activation_byte_loader2=0x45;
    fdcaval.region_id=33333;
    fdcaval.sys_op_mode=NORMAL_MODE;
    fdcaval.av_port=0x12; /* SD and HDMI is set */
    fdcaval.horz_resolution=720;
    fdcaval.vert_resolution=576;
    fdcaval.scan_rate=5000;
    fdcaval.scan_mode=(UBYTE)PROGRESSIVE;
    fdcaval.diseqc_mode=FD_DISEQC;
    fdcaval.sw_upgrade_version_loader2=3333;

    for(loop=0;loop<93;loop++)
        fdcaval.reserved2[loop]=0x30;

    fdcaval.crc =3333;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","****** Starting the FDCA test. *******\n"));

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","1. Verify the Write FDCA call"));

    WriteFdca(&fdcaval);
#if 0
   /* Values Initialized and set through WRITEFDCA.*/
   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","delv_desc.tag=%d,Satellite value set::frequency=%d symbol_rate=%d,orbital_position=%d,modulation=%c,FEC_inner=%c,west_east_flag=%c,polarisation=%c",
              stlt_delv.frequency,stlt_delv.symbol_rate,stlt_delv.orbital_position,stlt_delv.modulation,
                  stlt_delv.FEC_inner,stlt_delv.west_east_flag,stlt_delv.polarisation));
   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp"," activation_byte_=%d,sw_upgrade_version_loader1=%d,crc=%d, video_std_625=%d,video_std_525=%d,channel_mode=%d,channel_number=%x",
               fdcaval.activation_byte_loader1,fdcaval.sw_upgrade_version_loader1,fdcaval.delivery=delv_desc,fdcaval.crc,
               fdcaval.video_std_625,fdcaval.video_std_525, fdcaval.channel_mode,fdcaval.channel_number));

   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","video_std=%d,version_number=%d,activation_byte_loader2=%d,region_id=%d,sys_op_mode=%d,horz_resolution=%d,vert_resolution=%d,"
         "scan_rate=%d,scan_mode=%d,diseqc_mode=%d,sw_upgrade_version_loader2=%d,sw_upgrade_version_loader2=%d,reserved2=%d",
      fdcaval.video_std,fdcaval.version_number,fdcaval.activation_byte_loader2,fdcaval.region_id,fdcaval.sys_op_mode,
      fdcaval.av_port,fdcaval.horz_resolution,fdcaval.vert_resolution,fdcaval.scan_rate,fdcaval.scan_mode,fdcaval.diseqc_mode,
      fdcaval.sw_upgrade_version_loader2,fdcaval.reserved2[0]));
#endif

#ifdef DEBUG_FDCA
    assert(ReadFdca(&rfdcaval) == OK);
#else
    ReadFdca(&rfdcaval);
#endif

#if 0
   /*Values Read from READFDCA*/
   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","delv_desc.tag=%d,Satellite value read::frequency=%d symbol_rate=%d,orbital_position=%d,modulation=%c,FEC_inner=%c,west_east_flag=%c,polarisation=%c",
               rfdcaval.delivery.network.satellite.frequency,rfdcaval.delivery.network.satellite.symbol_rate,rfdcaval.delivery.network.satellite.orbital_position,rfdcaval.delivery.network.satellite.modulation,
                  rfdcaval.delivery.network.satellite.FEC_inner,rfdcaval.delivery.network.satellite.west_east_flag,rfdcaval.delivery.network.satellite.polarisation));
   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp"," activation_byte_loader1=%d,sw_upgrade_version_loader1=%d,crc=%d, video_std_625=%d,video_std_525=%d,channel_mode=%d,channel_number=%x",
         rfdcaval.activation_byte_loader1,rfdcaval.sw_upgrade_version_loader1,
         rfdcaval.crc, rfdcaval.video_std_625,rfdcaval.video_std_525, rfdcaval.channel_mode,rfdcaval.channel_number));

   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","video_std=%d,version_number=%d,activation_byte_loader2=%d,region_id=%d,sys_op_mode=%d,horz_resolution=%d,vert_resolution=%d,"
         "scan_rate=%d,scan_mode=%d,diseqc_mode=%d,sw_upgrade_version_loader2=%d,sw_upgrade_version_loader2=%d,reserved2=%d",
      rfdcaval.video_std,rfdcaval.version_number,rfdcaval.activation_byte_loader2,rfdcaval.region_id,rfdcaval.sys_op_mode,
      rfdcaval.av_port,rfdcaval.horz_resolution,rfdcaval.vert_resolution,rfdcaval.scan_rate,rfdcaval.scan_mode,rfdcaval.diseqc_mode,
      rfdcaval.sw_upgrade_version_loader2,rfdcaval.reserved2[0]));
#endif

  /*Comparing the Written and Read FDCA structure values*/
    if((memcmp((void *)&fdcaval,(void *)&rfdcaval,sizeof(DLD_FDCA))==0))
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","\t\tFDCA Read/Write Test PASS"));
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","\t\tFDCA Read/Write Test FAILED"));
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","****** FDCA test Ends. *******\n"));
        return;
    }

    /***************OPERATING MODES****************************/
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","2. OPERATING MODES TEST"));

    testdld opmode[]=
        {
        {NORMAL_MODE ,"NORAML_MODE"},
        {STANDBY_MODE,"STANDBY_MODE" },
        {SHUTDOWN_MODE,"SHUTDOWN_MODE"}
        };

    arraylength=sizeof(opmode)/sizeof(testdld);

    OPERATING_MODES returnval;


    for(loop=0;loop<arraylength;loop++)
    {
        SetNvStartupOperatingMode(opmode[loop].value);
        OSTimeDly(250);
        GetNvStartupOperatingMode(&returnval);
        if( returnval == opmode[loop].value )
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","\t\tTest '%s' Value Set %d, Value Read %d :PASS",
                            opmode[loop].string, opmode[loop].value, returnval));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","\t\tTest '%s' Value Set %d, Value Read %d :FAILED",
                            opmode[loop].string, opmode[loop].value, returnval));
        }
    }


   /*******************CHANNEL NUMBER ************************/

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","3. CHANNEL NUMBER TEST"));

    UBYTE  channelnum[]={0x15,0x16,0x17,0x45,0x3B};

    UBYTE returnchanval;

    arraylength=sizeof(channelnum)/sizeof(UBYTE);

    for(loop=0;loop<arraylength;loop++)
    {
        SetChannelNumber(channelnum[loop]);
        OSTimeDly(250);
        GetChannelNumber(&returnchanval);
        if(returnchanval == channelnum[loop] )
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","Value Set %d, Value Read %d :PASS",
                                channelnum[loop], returnchanval));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","Value Set %d, Value Read %d :FAILED",
                                channelnum[loop], returnchanval));
        }
    }



   /*********************CHANNEL MODES*************************/



    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","4. CHANNEL MODE TEST"));

    testdld channelmode[]={
        {EUR_UHF,"EUR_UHF"},
        {CHI_UHF,"CHI_UHF"},
        {USA_UHF,"USA_UHF"},
        {JAP_UHF,"JAP_UHF"},
        {AUS_UHF,"AUS_UHF"},
        {JAP_VHF,"JAP_VHF"}
        };

    CHANNEL_MODE retvalchanmode;

    arraylength=sizeof(channelmode)/sizeof(testdld);
    for(loop=0;loop<arraylength;loop++)
    {
        SetChannelMode(channelmode[loop].value);
        OSTimeDly(250);
        GetChannelMode(&retvalchanmode);
        if(retvalchanmode == channelmode[loop].value )
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","Channel mode=%s ::PASS ::received value=%d",channelmode[loop].string,retvalchanmode));
        else
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","Channel mode =%s ::FAIL and received value=%d",channelmode[loop].string,retvalchanmode));
    }



  /***********************  VideoStd Test***************************/

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","5. VideoStd  TEST"));
    testdld  VideoStdArr[]={
        {CS_PAL_BG   ,"CS_PAL_BG"},
        {CS_PAL_I     ,"CS_PAL_I"},
        {CS_PAL_N     ,"CS_PAL_N"},
        {CS_SECAM     ,"CS_SECAM"},
        {CS_NTSC_625 ,"CS_NTSC_625"},
        {CS_NTSC_M     ,"CS_NTSC_M"},
        {CS_PAL_M     ,"CS_PAL_M"},
        {CS_SECAM_M     ,"CS_SECAM_M"},
        {CS_PAL_525     ,"CS_PAL_525"},
        {CS_PAL_DK     ,"CS_PAL_DK"},
        {CS_PAL_H     ,"CS_PAL_H"}
        {CS_SECAM_BG     ,"CS_SECAM_BG"},
        {CS_SECAM_DK     ,"CS_SECAM_DK"},
        } ;

    VIDEO_STANDARDS retvalvideostd;

    arraylength=sizeof(VideoStdArr)/sizeof(testdld);

    for(loop=0;loop<arraylength;loop++)
    {
        /****525VideoStd**************/
        Set525LineCompStd(VideoStdArr[loop].value);
        OSTimeDly(100);
        Get525LineCompStd(&retvalvideostd);

        if(retvalvideostd == VideoStdArr[loop].value)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","525VideoStd ::PASS ::value set %s and recieved value=%d",VideoStdArr[loop].string,retvalvideostd));
        else
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","525VideoStd ::FAIL :: value set %s and recieved value=%d",VideoStdArr[loop].string,retvalvideostd));

        /****625VideoStd**************/
        Set625LineCompStd(VideoStdArr[loop].value);
        OSTimeDly(100);
        Get625LineCompStd(&retvalvideostd);

        if( retvalvideostd == VideoStdArr[loop].value )
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","625VideoStd ::PASS :: value set %s and recieved value=%d",VideoStdArr[loop].string,retvalvideostd));
        else
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","625VideoStd  ::FAIL::  value set %s and recieved value=%d",VideoStdArr[loop].string,retvalvideostd));
    }



    /***********************LNB CONFIG ***************************/
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","6. LNB CONFIG  TEST"));

    LNB_CONFIG lnbArr[] ={
        {1000,11660,500,FALSE,0},
        {1000,11660,500,TRUE,0},
        {1000,11660,500,TRUE,1},
        {1000,11660,500,TRUE,2},
        {1000,11660,500,TRUE,3},
        };


    LNB_CONFIG retvallnb;

    arraylength=sizeof(lnbArr)/sizeof(LNB_CONFIG);

    for(loop=0;loop<arraylength;loop++)
    {
        SetNvConfigLNB(lnbArr[loop]);
        OSTimeDly(100);
        GetNvConfigLNB(&retvallnb);
        if(memcmp((void *)&retvallnb,(void *)&lnbArr[loop],sizeof(LNB_CONFIG))==0 )
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","LNB Config ::PASS ::set value:lo1=%d lo2=%d,sw_point=%d,"
            "invert=%d,polmode=%d, and received value :lo1=%d lo2=%d,sw_point=%d,invert=%d,polmode=%d ",
            lnbArr[loop].lo1,lnbArr[loop].lo2,lnbArr[loop].sw_point,lnbArr[loop].invert,lnbArr[loop].polarisation_mode,
            retvallnb.lo1,retvallnb.lo2,retvallnb.sw_point,retvallnb.invert,retvallnb.polarisation_mode));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp"," LNB Config::FAIL ::set value:lo1=%d lo2=%d,sw_point=%d,"
            "invert=%d,polmode=%d, and received value :lo1=%d lo2=%d,sw_point=%d,invert=%d,polmode=%d ",
            lnbArr[loop].lo1,lnbArr[loop].lo2,lnbArr[loop].sw_point,lnbArr[loop].invert,lnbArr[loop].polarisation_mode,
            retvallnb.lo1,retvallnb.lo2,retvallnb.sw_point,retvallnb.invert,retvallnb.polarisation_mode));
        }
    }


    /***********************ACTIVATION BYTE***************************/
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","7. ACTIVATION BYTE TEST"));

    testdldbyte ActByteArrMsn[]={
    /* Activation Control (MSN) */
        {DLD_NO_ACTIVATE_DLD,"DLD_NO_ACTIVATE_DLD"},
        {DLD_ACTIVATE_DLD   ,"DLD_ACTIVATE_DLD"}
                        };

    testdldbyte ActByteArrLsn[]={
        {DLD_INIT_NONE,"DLD_INIT_NONE"},
        {DLD_INIT_AUTO,"DLD_INIT_AUTO"},
        {DLD_INIT_MANUAL,"DLD_INIT_MANUAL"},
        {DLD_INIT_MANUAL,"DLD_INIT_MANUAL"},
        {DLD_INIT_APP_NORMAL,"DLD_INIT_APP_NORMAL"},
        {DLD_INIT_FORCED_STANDBY,"DLD_INIT_FORCED_STANDBY"},
        {DLD_INIT_APP_STANDBY,"DLD_INIT_APP_STANDBY"}
                            };

    DLD_FDCA wfdca,rfdca;
    USHORT loop1;

#ifdef DEBUG_FDCA
    assert(ReadFdca(&wfdca) == OK);
#else
    ReadFdca(&wfdca);
#endif

    arraylength = sizeof(ActByteArrMsn)/sizeof(testdldbyte);
    USHORT arraylength1=sizeof(ActByteArrLsn)/sizeof(testdldbyte);
    for(loop=0;loop<arraylength;loop++)
    {
        for(loop1=0;loop1<arraylength1;loop1++)
        {

            wfdca.activation_byte_loader1=(ActByteArrMsn[loop].value|ActByteArrLsn[loop1].value);
            WriteFdca(&wfdca);

#ifdef DEBUG_FDCA
            assert(ReadFdca(&rfdca) == OK);
#else
            ReadFdca(&rfdca);
#endif

            if(rfdca.activation_byte_loader1==wfdca.activation_byte_loader1)
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","Activation byte:PASS ::value passed=(%s|%s) and value read %x",
                                                   ActByteArrMsn[loop].string,ActByteArrLsn[loop1].string,rfdca.activation_byte_loader1));
            else
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","Activation byte:FAIL::value passed=(%s|%s) and value read %x",
                                                   ActByteArrMsn[loop].string,ActByteArrLsn[loop1].string,rfdca.activation_byte_loader1));

           }
     }

    /***********************DELIVERY DESCRIPTOR***************************/
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","8. DELIVERY DESCRIPTOR TEST"));

    DELIVERY_DESC SatDelDesc,CabDelDesc,retvaldesc;
    SATELLITE_DELIVERY SatDelvDesc[]={ {100,21.702,2,2,FEC_3_4,0,0}};
    CABLE_DELIVERY CabDelvDesc[]={{1000,21.702,QAM16,FEC_1_2,OUTERS_NO_FEC},
                                    {1000,21.702,QAM16,FEC_2_3,OUTERS_REED_SOLOMON}};

    arraylength=sizeof(SatDelvDesc)/sizeof(SATELLITE_DELIVERY);

    for(loop=0;loop<arraylength;loop++)
    {
        SatDelDesc.tag=FD_DELIVERY_TAG_SATELLITE;
        SatDelDesc.network.satellite=SatDelvDesc[loop];
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","Satellite value set::frequency=%d symbol_rate=%d,orbital_position=%d,modulation=%x,FEC_inner=%x,west_east_flag=%x,polarisation=%x",
                       SatDelvDesc[loop].frequency,SatDelvDesc[loop].symbol_rate,SatDelvDesc[loop].orbital_position,SatDelvDesc[loop].modulation,
                          SatDelvDesc[loop].FEC_inner,SatDelvDesc[loop].west_east_flag,SatDelvDesc[loop].polarisation));
        APISetDownloadDeliveryDesc(&SatDelDesc);
        OSTimeDly(100);
        APIGetDownloadDeliveryDesc(&retvaldesc);
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","Satellite value read::frequency=%d symbol_rate=%d,orbital_position=%d,modulation=%x,FEC_inner=%x,west_east_flag=%x,polarisation=%x",
                       retvaldesc.network.satellite.frequency,retvaldesc.network.satellite.symbol_rate,retvaldesc.network.satellite.orbital_position,retvaldesc.network.satellite.modulation,
                          retvaldesc.network.satellite.FEC_inner,retvaldesc.network.satellite.west_east_flag,retvaldesc.network.satellite.polarisation));
        if(memcmp((void *)&retvaldesc,(void *)&SatDelDesc,sizeof(DELIVERY_DESC))==0)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp"," Satellite Delivey Desc:PASS"));
        else
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp"," Satellite Delivey Desc:FAIL"));
    }


    arraylength=sizeof(CabDelvDesc)/sizeof(CABLE_DELIVERY);
    for(loop=0;loop<arraylength;loop++)
    {
        CabDelDesc.tag=FD_DELIVERY_TAG_CABLE;
        CabDelDesc.network.cable=CabDelvDesc[loop];
        APISetDownloadDeliveryDesc(&CabDelDesc);
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","CABLE value set::frequency=%d symbol_rate=%d,modulation=%x,FEC_inner=%x,FEC_OUTER=%x",
                                                                CabDelvDesc[loop].frequency,CabDelvDesc[loop].symbol_rate,CabDelvDesc[loop].modulation,
                                                                                                CabDelvDesc[loop].FEC_inner,CabDelvDesc[loop].FEC_outer));
        OSTimeDly(100);
        APIGetDownloadDeliveryDesc(&retvaldesc);
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","CABLE value read::frequency=%d symbol_rate=%d,modulation=%x,FEC_inner=%x,FEC_OUTER=%x",
                                            retvaldesc.network.cable.frequency,retvaldesc.network.cable.symbol_rate,retvaldesc.network.cable.modulation,
                                                                                    retvaldesc.network.cable.FEC_inner,retvaldesc.network.cable.FEC_outer));
        if(memcmp((void *)&retvaldesc,(void *)&CabDelDesc,sizeof(DELIVERY_DESC))==0)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp"," Cable Delivey Desc:PASS"));
        else
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp"," Cable Delivey Desc:FAIL"));
    }

    /**********************VideoParams**************************/

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","9. VideoParams TEST"));
    testdldbyte video_scan_modeArr[]=
    {
        {PROGRESSIVE,"PROGRESSIVE"},
        {INTERLACED,"INTERLACED"}
    };

    testdldbyte avportArr[]=
    {
    /*
       {DVI,"DVI"},
          {HDMI ,"HDMI"},
       {RGBHV,"RGBHV"},
       {YPrPb,"YPrPb"}, */
       {SD,"SD"}
       };

    HD_RESOLUTION HDreslnArr={720,576,3000};
    DLD_FDCA rdfdca;
    arraylength = sizeof(avportArr)/sizeof(testdldbyte);
    for(loop=0;loop<arraylength;loop++)
    {
        UpdateHdtvResolution(HDreslnArr,avportArr[loop].value,PROGRESSIVE,3);
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","VideoParams:Values set::horizontal=%d,vertical=%d,scan_rate=%d scan_mode=PROGRESSIVE,av_port=%s",HDreslnArr.horizontal,HDreslnArr.vertical,HDreslnArr.scan_rate,avportArr[loop].string));

        OSTimeDly(100);

#ifdef DEBUG_FDCA
        assert(ReadFdca(&rdfdca) == OK);
#else
        ReadFdca(&rdfdca);
#endif

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","VideoParams:Values  read::horizontal=%d,vertical=%d,scan_rate=%d,av_port=%d",rdfdca.horz_resolution,rdfdca.vert_resolution,rdfdca.scan_rate,rdfdca.av_port));

        if(rdfdca.horz_resolution == HDreslnArr.horizontal &&
            rdfdca.scan_mode==1 && rdfdca.vert_resolution==HDreslnArr.vertical
            && rdfdca.scan_rate==HDreslnArr.scan_rate)
        {
           CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","VideoParams:PASS"));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","VideoParams:FAIL"));
        }

        UpdateHdtvResolution(HDreslnArr,avportArr[loop].value,INTERLACED,3);
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","VideoParams:Values set::horizontal=%d,vertical=%d,scan_rate=%d scan_mode=INTERLACED,av_port=%s",HDreslnArr.horizontal,HDreslnArr.vertical,HDreslnArr.scan_rate,avportArr[loop].string));

        OSTimeDly(100);

#ifdef DEBUG_FDCA
        assert(ReadFdca(&rdfdca) == OK);
#else
        ReadFdca(&rdfdca);
#endif

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","VideoParams:Values  read::horizontal=%d,vertical=%d,scan_rate=%d,av_port=%d",rdfdca.horz_resolution,rdfdca.vert_resolution,rdfdca.scan_rate,rdfdca.av_port));
        if(rdfdca.horz_resolution == HDreslnArr.horizontal &&
            rdfdca.scan_mode==0 && rdfdca.vert_resolution==HDreslnArr.vertical
            && rdfdca.scan_rate==HDreslnArr.scan_rate)
        {
           CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","VideoParams:PASS"));
        }
        else
        {
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","VideoParams:FAIL"));
        }

    }



   /************************DISEQC_MODE******************************/

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","10. DISEQC_MODE TEST"));

    testdld DiseqcArr[]={
            {FD_NONE,"NONE"},
            {FD_DISEQC,"DISEQC"},
            {FD_SATCR,"SATCR"}
                        };
     DLD_FDCA tempfdca;
     arraylength= sizeof(DiseqcArr)/sizeof(testdld);

    for(loop=0;loop<arraylength;loop++)
    {
        fdcaval.diseqc_mode=DiseqcArr[loop].value;

        WriteFdca(&fdcaval);
        OSTimeDly(100);

#ifdef DEBUG_FDCA
        assert(ReadFdca(&tempfdca) == OK);
#else
        ReadFdca(&tempfdca);
#endif

        if(fdcaval.diseqc_mode==tempfdca.diseqc_mode)
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","DISEQC_MODE PASS: set value=%s,received value =%d",DiseqcArr[loop].string,tempfdca.diseqc_mode));
        else
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","DISEQC_MODE FAIL: set value=%s,received value =%d",DiseqcArr[loop].string,tempfdca.diseqc_mode));
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TestApp","****** FDCA test Ends. *******\n"));
}
#endif /* TEST_FDCA */

/***************************************************************************
 Function Name  :   ClearDownloadTuningTable
 Description    :   Clears all the entries in the Download Tuning Table
 Parameters:    :   None
 Returns:       :   OK

 ***************************************************************************/
STATUS ClearDownloadTuningTable(void)
{
    (void)memset(download_tuning_table, 0, sizeof(download_tuning_table));
    return OK;
}
/***************************************************************************
 Function Name  :   UpdateFdcaFromDownloadTuningTable
 Description    :   Tries to tune to the first valid entry in the
                    Download tuning table.
 Parameters:    :   None
 Returns:       :   OK - if Tune request was accepted
                    ERROR - If no valid entries
 ***************************************************************************/
STATUS UpdateFdcaByCheckingDownloadTuningTable(void)
{
    STATUS ret_status = ERROR;
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateFdcaByCheckingDownloadTuningTable", "Entry"));

    for(scan_object.current_index = 0; scan_object.current_index < MAX_NUM_SSU_LINKAGE; scan_object.current_index++)
    {
        if(TRUE == download_tuning_table[scan_object.current_index].used)
        {
            scan_object.scan_state = RUNNING;
            ret_status = (STATUS)DldRequestCableLock(&download_tuning_table[scan_object.current_index].delivery);
            if(OK == ret_status)
            {
                break;
            }
        }
    }
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateFdcaByCheckingDownloadTuningTable", "returns: %d", ret_status));
    return ret_status;
}

/***************************************************************************
 Function Name  : IsDownloadTuningTableScanRunning
 Description    : Returns the status if Download Tuning Table Scan
 Parameters:    : None
 Global Effects :
 Returns:       : TRUE - If scan is running
                  FALSE - If scan is not running
 ***************************************************************************/
BOOLEAN IsDownloadTuningTableScanRunning(void)
{
    BOOLEAN ret_val = FALSE;
    if(scan_object.scan_state == RUNNING)
    {
        ret_val = TRUE;
    }
    return ret_val;
}

/***************************************************************************
 Function Name  : CheckDownloadTuningTableNextEntry
 Description    : Tries to tune to the next valid entry after
                  scan_object.current_index
 Parameters:    : None
 Returns:       : STATUS
 ***************************************************************************/
STATUS CheckDownloadTuningTableNextEntry(void)
{
    STATUS status = ERROR;

    scan_object.current_index++;
    while(scan_object.current_index < MAX_NUM_SSU_LINKAGE)
    {
        if(download_tuning_table[scan_object.current_index].used == TRUE)
        {
            status = (STATUS)DldRequestCableLock(&download_tuning_table[scan_object.current_index].delivery);
            if(OK == status)
            {
                break;
            }
        }
        scan_object.current_index++;
    }
    if(scan_object.current_index >= MAX_NUM_SSU_LINKAGE)
    {
        scan_object.scan_state = COMPLETE;
        /*We have tried all the valid entries in the table and couldn't succeed in tuning.
       There is nothing else to do other than trying the download with the Delivery_desc that is already there in the FDCA*/
        /* Try to reset box */
        for(;;)
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckDownloadTuningTableNextEntry", "DLD_TRACE CheckDownloadTuningTableNextEntry() Updated FDCA values before Reset:"));
            HDIResetSTB();
            OSTimeDly(DLD_RESET_TIME * OS_TICK);
        }

    }
    return status;
}

#ifdef ENABLE_BAT_SSU_DBG
/***************************************************************************
 Function Name  : PrintDownloadTuningTable
 Description    : Prints the extries in the Download Tuning Table
 Pre            :
 Post           :
 Parameters:    : None
 Global Effects : None
 Returns:       : None
 ***************************************************************************/
void PrintDownloadTuningTable(void)
{
    USHORT i;
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintDownloadTuningTable", "Entry"));
    for(i = 0; i< MAX_NUM_SSU_LINKAGE; i++)
    {
        if(download_tuning_table[i].used == TRUE)
        {
            BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PrintDownloadTuningTable", "Slot[%d] Serv_ref: {0x%X 0x%X 0x%X} Delivery {0x%X 0x%X 0x%X}", i,
                        download_tuning_table[i].linkage_service.service_id,
                        download_tuning_table[i].linkage_service.transport_stream_id,
                        download_tuning_table[i].linkage_service.original_network_id,
                        download_tuning_table[i].delivery.network.cable.frequency,
                        download_tuning_table[i].delivery.network.cable.symbol_rate,
                        download_tuning_table[i].delivery.network.cable.modulation));
        }
    }
}
#endif /* ENABLE_BAT_SSU_DBG */

/************************************************************************************
 Function Name  : APIUpdateSoftwareDownloadInfo
 Description       : This function takes the appropriate action depending on the
                           action type specified by the Application.
                           As of now this API supports clearing of the EMM Download Structure -
                           Primary and/or Secondary.
  Parameters:     : SW_DWLD_ACTION action,
                           void * p_action_data
 Global Effects   :  None
 Returns:           : OK,
                           ILLEGAL_PARAMETER.
 ************************************************************************************/
STATUS APIUpdateSoftwareDownloadInfo (SW_DWLD_ACTION action, void * p_action_data)
{
    STATUS status = OK;
    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"APIUpdateSoftwareDownloadInfo",
                 "action - 0x%X", action));

    if(p_action_data == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        switch(action)
        {
            case SW_DWLD_CLEAR_ALL_CACHED_INFO:
                memset_s((void*)&f_current_emm, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
                memset_s((void*)&f_current_emm_bl2, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
                memset_s((void*)&f_current_emm_bl2cfg, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
                f_current_emm.download_type = INVALID_DOWNLOAD_TYPE;
                f_current_emm_bl2.download_type= INVALID_DOWNLOAD_TYPE;
                f_current_emm_bl2cfg.download_type = INVALID_DOWNLOAD_TYPE;
            break;

            case SW_DWLD_CLEAR_PRIMARY_CACHED_INFO:
                memset_s((void*)&f_current_emm, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
                f_current_emm.download_type = INVALID_DOWNLOAD_TYPE;
            break;

            case SW_DWLD_CLEAR_SECONDARY_CACHED_INFO:
                memset_s((void*)&f_current_emm_bl2, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
                f_current_emm_bl2.download_type= INVALID_DOWNLOAD_TYPE;
            break;

            case SW_DWLD_CLEAR_BL2CFG_CACHED_INFO:
                memset_s((void*)&f_current_emm_bl2cfg, sizeof(DOWNLOAD_EMM), 0, sizeof(DOWNLOAD_EMM));
                f_current_emm_bl2cfg.download_type= INVALID_DOWNLOAD_TYPE;
            break;

            default:
                status = ILLEGAL_PARAMETER ;
        }
    }
    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"APIUpdateSoftwareDownloadInfo",
                    "status - 0x%X", status));

    return(status);
}
/* CQ 1289977: Set the SD resolution in FDCA for all ports */
#ifdef CORE_FDCA_SET_SD_RES_FOR_ALL_PORTS
/************************************************************************************
 Function Name  : SetSDResForAllPortsinFDCA
 Description    : This function calculates the SD resolution based on line statndard
                  and update it in FDCA irrespective of port connectivity.

 Parameters:    : DLD_FDCA

 Changes        :  fdca
 Returns:       : None
 ************************************************************************************/
static STATUS SetSDResForAllPortsinFDCA(DLD_FDCA *fdca)
{
    STATUS      status = OK;
    DLD_FDCA    new_resolution = {0};
    BOOLEAN     is_525_line_std = FALSE;
    BOOLEAN     is_625_line_std = FALSE;

    CheckLineStandard(fdca->video_std,&is_525_line_std,&is_625_line_std);
    if(is_525_line_std)
    {
        new_resolution.horz_resolution = FDCA_SD_NTSC_SCREEN_WIDTH;
        new_resolution.vert_resolution = FDCA_SD_NTSC_SCREEN_HEIGHT;
        new_resolution.scan_mode = FDCA_SCAN_MODE_INTERLACED;
        new_resolution.scan_rate = FDCA_REFRESH_RATE_60HZ;
    }
    else if(is_625_line_std)
    {
        new_resolution.horz_resolution = FDCA_SD_PAL_SCREEN_WIDTH;
        new_resolution.vert_resolution = FDCA_SD_PAL_SCREEN_HEIGHT;
        new_resolution.scan_mode = FDCA_SCAN_MODE_INTERLACED;
        new_resolution.scan_rate = FDCA_REFRESH_RATE_50HZ;
    }
    else
    {
        status = NOT_OK;
    }

    /* If different from what already in FDCA */
    if( status == OK &&
        ( (new_resolution.horz_resolution != fdca->horz_resolution) ||
        (new_resolution.vert_resolution != fdca->vert_resolution) ||
        (new_resolution.scan_mode != fdca->scan_mode) ||
        (new_resolution.scan_rate != fdca->scan_rate) )
       )
    {
        /* Update fdca field */
        fdca->horz_resolution = new_resolution.horz_resolution;
        fdca->vert_resolution = new_resolution.vert_resolution;
        fdca->scan_mode = new_resolution.scan_mode;
        fdca->scan_rate = new_resolution.scan_rate;
    }
    else
    {
        status = NOT_OK;
    }
    return status;
}
#endif

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
/***************************************************************************
Function Name   : ActionWiFiUpdateParams
Description     : Update WiFi pamas in FDCA
Pre             :
Post            :
Parameters:     : payload (IN) - WIFI_PARAMS
Global Effects  : changes NVRAM FDCA with WiFi params
Returns         : None
***************************************************************************/
static void ActionWiFiUpdateParams(WIFI_PARAMS *wifi_params)
{
    DLD_FDCA fdca = {0};
    USHORT bytes = 0;
    int i;

#ifdef FDCA_256
    /* Get current fdca */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    (void)ReadFdca(&fdca);
#endif

    memcpy_s(&fdca.network_configuration[bytes], FDCA_WIFI_AP_NAME_MAX_LEN, wifi_params->ssid_name, FDCA_WIFI_AP_NAME_MAX_LEN);

    bytes += FDCA_WIFI_AP_NAME_MAX_LEN;
    memcpy_s(&fdca.network_configuration[bytes], FDCA_WIFI_ENCRYPTION_KEY_MAX_LEN, wifi_params->ssid_key, FDCA_WIFI_ENCRYPTION_KEY_MAX_LEN);

    bytes += FDCA_WIFI_ENCRYPTION_KEY_MAX_LEN;
    memcpy_s(&fdca.network_configuration[bytes], FDCA_WIFI_AP_MAC_ADDR_MAX_LEN, wifi_params->mac, FDCA_WIFI_AP_MAC_ADDR_MAX_LEN);

    bytes += FDCA_WIFI_AP_MAC_ADDR_MAX_LEN;
    fdca.network_configuration[bytes] = wifi_params->connection_type;

    bytes += 1;
    fdca.network_configuration[bytes] = wifi_params->encryption_type;

    /* Commit new fdca to NVRAM */
    (void)WriteFdca(&fdca);
#endif /* FDCA_256 */
}
#endif

/***************************************************************************
Function Name   : ActionMoCAUpdateParams
Description     : Update MoCA pamas in FDCA
Pre             :
Post            :
Parameters:     : payload (IN) - DLD_PL_MoCA_UPDATE_PARAMS
Global Effects  : changes NVRAM FDCA with MoCA params
Returns         : None
***************************************************************************/
static void ActionMoCAUpdateParams(DLD_PL_MoCA_UPDATE_PARAMS *moca_params)
{
    DLD_FDCA fdca;
    USHORT bytes = 0;

#ifdef FDCA_256

    /* Get current fdca */
#ifdef DEBUG_FDCA
    assert(ReadFdca(&fdca) == OK);
#else
    (void)ReadFdca(&fdca);
#endif

    bytes = FDCA_MOCA_UPDATE_PARAMS_OFFSET; /* Jump to the offset where MoCA configuration present */

    /* Store the MoCA Frequecny */
    PutUlongIntoFourUbytes(moca_params->fdca_moca_params.frequency,
                           &fdca.reserved2[bytes],
                           &fdca.reserved2[bytes+1],
                           &fdca.reserved2[bytes+2],
                           &fdca.reserved2[bytes+3]);
    bytes+=NUM_WORD_SIZE;

    /* Store the MoCA Frequecny */
    PutUlongIntoFourUbytes(moca_params->fdca_moca_params.lof,
                           &fdca.reserved2[bytes],
                           &fdca.reserved2[bytes+1],
                           &fdca.reserved2[bytes+2],
                           &fdca.reserved2[bytes+3]);
    bytes+=NUM_WORD_SIZE;
    /* Store the Password Length */
    PutUlongIntoFourUbytes(moca_params->fdca_moca_params.password_length,
                           &fdca.reserved2[bytes],
                           &fdca.reserved2[bytes+1],
                           &fdca.reserved2[bytes+2],
                           &fdca.reserved2[bytes+3]);

    if(moca_params->fdca_moca_params.password_length > 0)
    {
        /* Store the Password data */
        bytes+=NUM_WORD_SIZE;
        memcpy_s(&(fdca.reserved2[bytes]),
               FDCA_MOCA_PASSWORD_SIZE,
               moca_params->fdca_moca_params.password,
               FDCA_MOCA_PASSWORD_SIZE);
    }
    /* Commit new fdca to NVRAM */
    (void)WriteFdca(&fdca);
#endif /* FDCA_256 */
}

/***************************************************************************
Function Name   : SetMoCAConfigParams
Description     :     Function to update MOCA config params
Pre             :
Post            :
Parameters:     : payload (IN) - FDCA_MOCA
Global Effects  : changes NVRAM FDCA with MoCA params
Returns         : STATUS: OK If success
                                  NOT_OK if failed
***************************************************************************/

STATUS SetMoCAFDCAParameters(FDCA_MOCA *moca_fdca_params)
{
    STATUS status = NOT_OK;
    OS_STATUS os_status = OS_FAILURE;
    DLD_PL_MoCA_UPDATE_PARAMS moca_params;
    ULONG ret_ev = 0;
    DLD_PL_SYNC_RETURN  ret_pl = {0};

    DLD_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"SetMoCAFDCAParameters", " "));

    if(NULL != moca_fdca_params)
    {
        memset_s((void*)&moca_params, sizeof(DLD_PL_MoCA_UPDATE_PARAMS), 0, sizeof(DLD_PL_MoCA_UPDATE_PARAMS));
        moca_params.fdca_moca_params.frequency = moca_fdca_params->frequency;
        moca_params.fdca_moca_params.lof = moca_fdca_params->lof;
        moca_params.fdca_moca_params.password_length = moca_fdca_params->password_length;

        if(moca_fdca_params->password_length  > 0 && moca_fdca_params->password_length <= FDCA_MOCA_PASSWORD_SIZE)
        {
            memcpy_s(moca_params.fdca_moca_params.password, FDCA_MOCA_PASSWORD_SIZE, moca_fdca_params->password, FDCA_MOCA_PASSWORD_SIZE);
        }
        os_status = OSQEasyPostSyncTimeout((void *)&moca_params,
                                           sizeof(DLD_PL_MoCA_UPDATE_PARAMS),
                                           DLD_EV_QUEUE,
                                           APP_TASK,
                                           DLD_TASK,
                                           DLD_EV_MoCA_UPDATE_PARAMS,
                                           &ret_ev,
                                           &ret_pl,
                                           sizeof(DLD_PL_SYNC_RETURN),
                                           DLD_WRITE_MAX_WAIT_TIME);
        if(OK == os_status)
        {
            status = ret_pl.status;
        }
    }
    DLD_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"SetMoCAFDCAParameters",
                    "status - 0x%X", status));
    return status;
}

/***************************************************************************
Function Name   : GetMoCAFDCAParameters
Description     :     Function to Read MOCA config params
Pre             :
Post            :
Parameters:     : payload (OUT) - FDCA_MOCA
Returns         : STATUS: OK If success
                                      NOT_OK if failed
***************************************************************************/
STATUS GetMoCAFDCAParameters(FDCA_MOCA *moca_fdca_params)
{
    STATUS status = NOT_OK;
    DLD_FDCA fdca;
    USHORT bytes = 0;

    if (NULL != moca_fdca_params)
    {
#ifdef FDCA_256
        /* Get current fdca */
#ifdef DEBUG_FDCA
        assert(ReadFdca(&fdca) == OK);
#else
        (void)ReadFdca(&fdca);
#endif
        bytes = FDCA_MOCA_UPDATE_PARAMS_OFFSET; /* Jump to the offset where MoCA configuration present */

        /* Restrive the MoCA Frequecny */
        GetUlongFromFourUbytes(fdca.reserved2[bytes],
                               fdca.reserved2[bytes+1],
                               fdca.reserved2[bytes+2],
                               fdca.reserved2[bytes+3],
                               &moca_fdca_params->frequency);
        bytes+=NUM_WORD_SIZE;
        /* Restrive  the MoCA Frequecny */
        GetUlongFromFourUbytes(fdca.reserved2[bytes],
                               fdca.reserved2[bytes+1],
                               fdca.reserved2[bytes+2],
                               fdca.reserved2[bytes+3],
                               &moca_fdca_params->lof);
        bytes+=NUM_WORD_SIZE;
        /* Restrive the Password Length */
        GetUlongFromFourUbytes(fdca.reserved2[bytes],
                               fdca.reserved2[bytes+1],
                               fdca.reserved2[bytes+2],
                               fdca.reserved2[bytes+3],
                               &moca_fdca_params->password_length);
        bytes+=NUM_WORD_SIZE;

        /* Restrive the Password data */
        if(moca_fdca_params->password_length >= 0)
        {
            memcpy_s(moca_fdca_params->password, FDCA_MOCA_PASSWORD_SIZE, &(fdca.reserved2[bytes]), FDCA_MOCA_PASSWORD_SIZE);
        }
        status = OK;
#endif /* FDCA_256 */
    }
return status;
}

STATUS MoCAPerformCryptoOperation(
                                MOCA_CRYPTO_OPERATION operation_type,
                                UBYTE           *moca_in_password,
                                UBYTE           *moca_out_password)
{
    STATUS status  = NOT_OK;
    CLIENT_CRYPTO_SEED_KEY_PAIR moca_seed_key_pair = {0};
    CASM_CRYPTO_APPKEY_CONTROL_INFO ctrl_info = {0};
    CASM_CRYPTO_DATA_INFO data_info = {0};
    CASM_CRYPTO_APPKEY_KEY_DATA app_key_set = {0};
    ULONG output_data_size = MOCA_CRYPTO_PASSWORD_LENGTH;

    moca_seed_key_pair.type = CRYPTO_SEED_KEY_PAIR_TYPE_MOCA;

    /*Fetch the Client.h details for MOCA SEED and KEY used for Crypto operation*/
    status = CLIENT_GetCryptoSeedKeyPair(&moca_seed_key_pair);

    if(status == OK)
    {
        /*Populate the Control info parameter for Casm API*/
        ctrl_info.operation_type = (operation_type == MOCA_CRYPTO_OPERATION_ENCRYPT)? \
            CASM_CRYPTO_OPERATION_TYPE_MINI_ENCRYPT: CASM_CRYPTO_OPERATION_TYPE_MINI_DECRYPT;

        ctrl_info.key_data = &app_key_set;
        ctrl_info.key_data->key_type = CASM_CRYPTO_OPERATION_KEY_TYPE_CLEAR;

        ctrl_info.key_data->key_set.key_seed_data_set.seed_length = \
                                            moca_seed_key_pair.seed_length;
        ctrl_info.key_data->key_set.key_seed_data_set.seed_data = moca_seed_key_pair.seed_data;

        ctrl_info.key_data->key_set.key_seed_data_set.key_length = \
                                            moca_seed_key_pair.key_length;
        ctrl_info.key_data->key_set.key_seed_data_set.key_data = moca_seed_key_pair.key_data;

        /*Populate the data info parameter for Casm API*/
        data_info.input_data_size = MOCA_CRYPTO_PASSWORD_LENGTH;
        data_info.input_data = moca_in_password;

        data_info.output_data_size = &output_data_size;
        data_info.output_data = moca_out_password;

        status = CA_PerformCryptoOnAppKey(&ctrl_info, &data_info);
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MoCAPerformCryptoOperation",
                 "status = %d ", status));
    }
    return status;
}
#ifndef HYBRID_FDCA_USED
/***************************************************************************
Function Name  : WriteFdca_SuperLNB
Description    : Saves FDCA to NV memory
Pre            : Paramter must not be NULL pointer.
Post           :
Parameters     :
                (IN) : *fdca - Pointer to FDCA structure which needs to be saved to NV memory.
Returns        :
                OK - For no errors.
                Error Code - As returned from HDI or Core call.
****************************************************************************/
STATUS WriteFdca_SuperLNB(DLD_FDCA *fdca)
{
    STATUS status = ERROR;
    BOOLEAN is_super_lnb_active = FALSE;
    TRANSPORT_REF hopping_transport_ref= {0};
    DELIVERY_DESC delivery= {0};
    SERVICE_REF transport_ref = {0, 0, 0};
    SERVICE_REF service_ref = {0, 0, 0};
    UBYTE         buffer[HOPPING_TRANSPONDER_NIT_LINKAGE_DESC_LENGTH] = {0};
    USHORT      length = HOPPING_TRANSPONDER_NIT_LINKAGE_DESC_LENGTH;
    USHORT  network_id = 0;
    UBYTE hopping_transponder_linkage = 0;
    TABLE_TYPE_LINKAGE_DESC table_type = TABLE_TYPE_NIT;

    status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);

    /* Setting LNB Config values from client.h default values, if lnb mode is SuperLNB */
    if ((OK == status) && (TRUE == is_super_lnb_active))
    {
        status = CLIENT_GetLinkageTypePerFeature(table_type, LINKAGE_DESC_DATA_HOPPING_TRANSPONDER, &hopping_transponder_linkage);

        if(status == OK)
        {
            network_id = ExtractNetworkIdFromNitTable();
            
            status = GetNITLinkageDescriptor(network_id, hopping_transponder_linkage, buffer, &length, &service_ref);
            
            if(status == OK)
            {
                hopping_transport_ref.transport_stream_id = buffer[0];

#ifdef SAFEC_LIB_SUPPORT
                (void)memcpy_s((void*)&transport_ref, sizeof(SERVICE_REF), (void*)&f_Super_LNB_TS_Ref, sizeof(SERVICE_REF));
#else
                memcpy((void*)&transport_ref, (void*)&f_Super_LNB_TS_Ref, sizeof(SERVICE_REF));
#endif

                if(transport_ref.transport_stream_id != hopping_transport_ref.transport_stream_id)
                {
                    /*Get the tuning parama of hopping TS and write to loader.The download is available in linkage_service which mostly will be home ts,
                    We are writing hooping TS tuning params to FDCA, Since the loader code will be getting always NIT1 from hopping TS.Hopping TS has actually NIT2 data in NIT1.
                    Since we cannot modify this for HOME TS. So we have choosen a Hopping TS where NIT1 will have NIT2 data.
                    Loader will tune to hopping TS on boot up and collect NIT1. THen it will parse NIT1 descriptor to get the TS where download is available, which will be new GSAT satellite.
                    Then it will tune to the GSAT satellite freq using NIT1(which was available in hopping ts)*/

                    delivery.tag = (UBYTE)DT_SAT_DELIVERY_SYSTEM;
                    transport_ref.transport_stream_id = hopping_transport_ref.transport_stream_id;
                    (void)GetDeliveryDescriptor(&transport_ref, &delivery);

                    fdca->delivery.network.satellite.frequency      = delivery.network.satellite.frequency;
                    fdca->delivery.network.satellite.symbol_rate        = delivery.network.satellite.symbol_rate;
                    fdca->delivery.network.satellite.orbital_position   = delivery.network.satellite.orbital_position;
                    fdca->delivery.network.satellite.modulation     = delivery.network.satellite.modulation;
                    fdca->delivery.network.satellite.FEC_inner      = delivery.network.satellite.FEC_inner;
                    fdca->delivery.network.satellite.west_east_flag     = delivery.network.satellite.west_east_flag;
                    fdca->delivery.network.satellite.polarisation       = delivery.network.satellite.polarisation;
                    status = OK;
                }
            }
        }
    }
    return status;
}
#endif



