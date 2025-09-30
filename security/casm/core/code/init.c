/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Generic CA Interface
*  Task/Module Name    :    CA Initialiseation and Configuration
*  File Name           :    ca_init.c
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    This file contains the CASM configuration
*                      :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.24  $$Author:   prakashk  $$Date:   Dec 13 2006 17:04:38  $
*
******************************************************************************/
/*Introduced to remove the PC LINT warnings*/
#if CORE >= 40
#define CORE_4_USED
#endif

#include "n3t008.h"

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* Verifier includes */
#include "_n3t008.h"
#include "n3t009.h"
#ifdef POWER_MGR_SUPPORT
#include "n3t008.h"
#endif

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#ifdef CORE_4_USED
#include "apixdbg.h"
#endif

/* Intermodule includes*/
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "ca_core.h"
#include "gca_int.h"
#include "can3app.h"
#include "pmtclass.h"
#include "caoshndl.h"

#ifndef MOR_MAKEFILE_COMPILATION
#include "bld_opt.h"
#endif /* MOR_MAKEFILE_COMPILATION */
#include "casm_ev.h"
#ifdef CI_SUPPORT
#include "ci_ca.h"
#endif /*CI_SUPPORT*/
#ifdef CORE_4_USED
#include "coredbg.h"
#endif
#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#endif
#ifdef GPRSM_USED
#include "api_gprsmm.h"
#include "gprsm_mgr_interface.h"
#endif/*GPRSM_USED*/
#ifdef ENABLE_HEP_SUPPORT
/*lint -e10*/
/*lint -e19*/
#include "cmdc_hep_api.h"
/*lint +e19*/
/*lint +e10*/
#include "hepc_session.h"
#include "hepc_common.h"
#endif /*ENABLE_HEP_SUPPORT*/

#include "cautil.h"

/* HDI includes */
#include "hdiboot.h"
#include "hdisys.h"

#ifdef VG_SESSION_SUPPORT
#include "vg_cadrm_api.h"
#include "vg_session.h"
#endif

#ifdef ENABLE_VGC_SUPPORT
#include "vgc_init.h"
#endif

#include "systemconfig.h"
#ifdef VG_SESSION_SUPPORT
#ifdef ENABLE_VGC_SESSION_INTERFACE
#include "netutils.h"
#include "pal_network.h"
#endif
#endif

#ifdef ENABLED_WATER_MARKING_SUPPORT
#include "system_common.h"
#include "wm_api.h"
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef COVERT_FP_EX
#include "covertfpapp.h"
#include "fprnt.h"
#endif

#ifdef ENABLE_SEPARATE_VERIFIER_NVRAM
typedef enum tagVerifierNvramPartnType
{
    VERIFIER_NVRAM_PARTN_TYPE_INVLAID,
    VERIFIER_NVRAM_PARTN_TYPE_DEVICE,
    VERIFIER_NVRAM_PARTN_TYPE_PATH,
    VERIFIER_NVRAM_PARTN_TYPE_HEADER,
    VERIFIER_NVRAM_PARTN_TYPE_MAX
}VERIFIER_NVRAM_PARTN_TYPE;

#define SYSTEMCOMMON_CONFIG_FILE            "systemcommon.cfg"

#define NVRAM_SYSTEMCOMMON_CONFIG_FILE_SECTION    "NVRAM_MAP_CONF"

#define NVRAM_SYSTEMCOMMON_CONFIG_FILE_PATH_D     "NVRAM_PATH_D"
#define NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_ID_D      "NVRAM_PARTITION_ID_D"
#define NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_TYPE_D   "NVRAM_PARTITION_TYPE_D"
#define NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_SIZE_D   "NVRAM_PARTITION_SIZE_D"

#define NVRAM_SYSTEMCOMMON_CONFIG_FILE_PATH_P    "NVRAM_PATH_P"
#define NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_ID_P     "NVRAM_PARTITION_ID_P"
#define NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_TYPE_P    "NVRAM_PARTITION_TYPE_P"
#define NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_SIZE_P   "NVRAM_PARTITION_SIZE_P"

#define NVRAM_SYSTEMCOMMON_CONFIG_HEADER_PARTITION_ID      "HEADER_PARTITION_ID"
#define NVRAM_SYSTEMCOMMON_CONFIG_HEADER_PARTITION_TYPE   "HEADER_PARTITION_TYPE"
#define NVRAM_SYSTEMCOMMON_CONFIG_HEADER_PARTITION_SIZE   "HEADER_PARTITION_SIZE"
#define NVRAM_SYSTEMCOMMON_CONFIG_HEADER_PARTITION_PATH     "HEADER_PARTITION_PATH"

#define NVRAM_DEFAULT_HEADER_PARTITION_ID          1
#define NVRAM_DEFAULT_HEADER_PARTITION_TYPE        'D'
#define NVRAM_DEFAULT_HEADER_PARTITION_SIZE        512
#define NVRAM_DEFAULT_HEADER_PARTITION_PATH        "/dev/nds/nvram1"

#define NVRAM_MAX_PATH_LENGTH 256

#define VER_NVM_PARTN_FILE_INFO_MAX_SIZE    (256)
#endif

#define CA_IDENT_NUMBER_OFFSET  4
#define MIN_BUF_SIZE            8
#define DEFAULT_DESC_LENGTH     6
#define MIN_BUF_SIZE_NVRAM_INFO     82
#define STB_DEPLOYMENT_MODE_DESC_DATA_SIZE    1
#define STB_DEPLOYMENT_MODE_BUFF_SIZE    3
#ifdef POWER_MGR_SUPPORT
#define DEFAULT_SHUTDOWN_TYPE     (0)
#endif

#define KEEP_ALIVE_TEST_DATA_DESC_LENGTH (10)

extern OS_EVENT *CASM_EV_QUEUE;

/* each verifier version may need initialisation in differant ways */
extern OS_EVENT *ca_sem;

#ifdef VG_SESSION_SUPPORT
extern OS_EVENT *vgv_sync_sem;
#endif

/* Semaphore used to make SAC session creation as sync */
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
extern OS_EVENT *g_sac2_session_sync_sem;
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */

/* CQ857462: Add support for new verifier interface in CASM. This new semaphore is required to pend
* until we recieve the call X_SetCaProperties with PROP_VER_RUN_STATUS from the verifier
*/
#ifdef SUPPORT_CA_PROPERTIES_INTERFACE
OS_EVENT *run_verifier_sem;
#endif /* SUPPORT_CA_PROPERTIES_INTERFACE */

#ifdef ENABLE_LP64_SUPPORT
NDS_STATUS GetIrdIdentifier(X_RX_IDENTIFIER *ird_ident);
#endif

#ifdef VG_SESSION_SUPPORT
#ifdef ENABLE_VGC_SESSION_INTERFACE
static void CA_RegisterForNWNotification(void);
static STATUS NWIPStatusCallback(LONG interface_type,SHORT new_status);
#endif
#endif

typedef enum IrdExtendedIdentifierType
{
    EXTENDED_IDENTIFIER_BL2,
    EXTENDED_IDENTIFIER_BL2CFG,
    EXTENDED_IDENTIFIER_BL3
}EXTENDED_IDENTIFIER_TYPE;


extern void CASM_TimeAvailable(const NDS_TIME *nds_time);
/*CQ:863468*/
NDS_STATUS GetIrdExtendedIdentifierByType(EXTENDED_IDENTIFIER_TYPE type, X_RX_IDENTIFIER *ird_ident);
/*CQ:895880*/
static USHORT GetCALabelPrefix(NDS_BYTE *ca_pref_buf, int buffer_size, ULONG *ca_pref_len);

static void ExtractKeepAliveTestDataDesc(UBYTE* payload_ptr, ULONG* bytes_processed, KEEP_ALIVE_TEST_DATA* keep_alive_data);

extern void GenerateKeepAliveTestDataDescriptor(UBYTE* buff, ULONG buff_length, ULONG *bytes_copied);

#ifdef ENABLE_SEPARATE_VERIFIER_NVRAM
static NDS_STATUS GetNvramMapInfo(NDS_BYTE* buf,int buf_size, int *actual_data_len);

static NDS_STATUS ReadVerNvmPartitionInfo(SYSTEMCONFIG_HANDLE systemcommon_conf_file,
        VERIFIER_NVRAM_PARTN_TYPE partn_type, NDS_BYTE* data_buffer, ULONG *bytes_to_be_copied);

static NDS_STATUS GetVerNvmDefaultHeaderValues(NDS_BYTE* data_buffer,ULONG *bytes_to_be_copied);
#endif

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
extern BOOLEAN CheckUsbCamPresence(void);
#endif

#if defined(NVRAM_MAP_PATCH) || defined(DBS_NVRAM_MAP_PATCH)
extern void InitialiseNVM(void);
#endif

#if CORE >= 40
UBYTE casm_comp_id;
#endif

#ifdef POWER_MGR_SUPPORT
static POWER_MGR_RET_STATUS PowerMgr_CasmCallback(POWER_STATES power_state, POWER_MGR_CLIENT_ID client_id);
#endif

static UBYTE ConvertStbDeploymentModeToJupiterOperationMode(CA_DEPLOYMENT_MODE deploymentMode);



/****************************************************************************
 *
 *  Function Name : CA_Initialise
 *  Description   : This function is called to initialise the CASM and
 *                : the verifier
 *
 *  Parameters    : ULONG core_version      IN
 *                : ULONG *ca_version       OUT
 *
 *  Changes       : ca_version
 *  Returns       : int
 *
 ******************************************************************************/
int CA_Initialise(ULONG core_version, ULONG *ca_version)
{
    ULONG verifier_version;
    ULONG software_version_id = 0;
    NDS_STATUS status = NOT_OK;
    FLASH_DESCP* flash_desc = NULL;
    UBYTE* flash_addr = NULL;


    if(core_version == CA_WRAPPER_V_1_0)
    {
        /* create service descrambling semaphore */
        ca_sem = OSSemCreate(1);

        /* creation of SAC session sync semaphore */
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
        g_sac2_session_sync_sem = OSSemCreate(0);
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */

#ifndef ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
        /*
           Get pointer to writable flash area so we can find out IRD software
           version, get this from the flash descriptor
        */

        flash_desc = (FLASH_DESCP *)(void*)CORE_GetWpFlashAddr(WP_FLASH_DESCP);
        if(NULL != flash_desc)
        {
            flash_addr = (UBYTE*) flash_desc->start_write_area;

            if(NULL != flash_addr)
            {
               software_version_id = (USHORT) ((USHORT)flash_addr[0] << 8) | (USHORT)flash_addr[1];
            }

         }
#else
        flash_addr = (FLASH_DESCP *)(void*)CORE_GetWpFlashAddr(WP_FLASH_DESC_FROM_VI);
        if(NULL != flash_addr)
        {
            software_version_id = (USHORT) ((USHORT)flash_addr[0] << 8) | (USHORT)flash_addr[1];
        }
#endif /* ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED */
        /* HDICA_Init() call is not handled in few of the chipset drivers
            on their init call. If and only if those driver support is not
            available now, this feature shall be enabled by Integrator, so that
            CASM shall call this function on it's initialize */
#ifdef CASM_CONFIG_HDICA_INIT_SUPPORT
        HDICA_Init();
#endif

#ifdef CI_SUPPORT
        CamInit();
#endif /*CI_SUPPORT*/
        /* create the CASM interface task */
        CreateCasmTask();
/* CQ857462: Add support for new verifier interface in CASM. This new semaphore is required to pend
* until we recieve the call X_SetCaProperties with PROP_VER_RUN_STATUS from the verifier
*/
#ifdef SUPPORT_CA_PROPERTIES_INTERFACE
        if((run_verifier_sem = OSSemCreate(0)) == NULL)
        {
            CASM_DBG((CORE_SEVERITY_FATAL,
              INS_FILE_LINE,
              "CA_Initialise()",
              "UNEXPECTED - run_verifier_sem creation failed"));
        }
#endif /* SUPPORT_CA_PROPERTIES_INTERFACE */

#ifndef VG_SESSION_SUPPORT
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_Initialise()", "X_InitVerifier"));
        /* initialise verifier */
        if(X_InitVerifier((USHORT)software_version_id, &verifier_version) == OK)
        {
            /* Copy verifier version returned by verifier */
            *ca_version = verifier_version;
#if defined(NVRAM_MAP_PATCH) || defined(DBS_NVRAM_MAP_PATCH)
            InitialiseNVM();
#endif
#ifdef NORTH_AMERICAN_CABLE
            /* Only required for North American Cable */
            /* Register STB control message handler (for CF-T122) with the Verifier */
            X_RegisterSTBControlMessageClient(STBControlMessageHandler);
#endif
            status = OK;
        }
        else
        {
            *ca_version = 0;
        }
#else
        verifier_version = verifier_version; /*To avoid lint warning*/
        status = OK;
#endif /*VG_SESSION_SUPPORT*/
    }

#ifdef MONITOR_SUBSCRIPTION_STATUS
    /*
        Register for timer events with RTC so that
        we get to know when TDT arrives
    */
    (void)CORE_RegisterNotifyTimeAvailable(CASM_TimeAvailable);
#endif /*MONITOR_SUBSCRIPTION_STATUS*/

#if CORE >= 40
    (void)APIRegisterCompXDebug("CASM", &casm_comp_id, TRUE, CORE_NORMAL_DBG , NULL, NULL);
#endif

#ifdef POWER_MGR_SUPPORT
    (void)PowerManager_RegisterCallback(POWER_MGR_CLIENT_CASM, PowerMgr_CasmCallback);
#endif /* POWER_MGR_SUPPORT */

#ifdef ENABLE_HEP_SUPPORT
    status = (NDS_STATUS)HepcInit();
#endif

#ifdef COVERT_FP_EX
    CovertfpInit();
#endif

    return(status);
}



#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)

/*******************************************************************************
 *
 *  Function Name : UsbCamInit
 *  Description   : Initialise USB CAM .
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
HDI_STATUS UsbCamInit(void)
{
    HDI_STATUS status = NOT_OK;
    BOOLEAN cam_enabling_nvram_status = FALSE;

    if(CheckUsbCamPresence() == TRUE)
    {
        /* Let's check in NVRAM if the CAM is enabled or not */
        cam_enabling_nvram_status = CheckCamEnablingStatus();
        /* Set the global variable about the CAM status */
        SetCamStatus(cam_enabling_nvram_status);
        EnableCam(cam_enabling_nvram_status);
        status=OK;
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UsbCamInit()", "Completed status  %d ",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : UsbCamUnInit
 *  Description   : UnInitialise USB CAM .
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
HDI_STATUS UsbCamUnInit(void)
{
    HDI_STATUS status=NOT_OK;

    if(CheckUsbCamPresence() == FALSE)
    {
        /* Set the global variable about the CAM status */
        SetCamStatus(FALSE);
        SetCamCaForCam(FALSE); //This will set to TRUE on 3rd party serive tune if USB CAM present
        EnableCam(FALSE);
        status=OK;
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UsbCamUnInit()", "Completed status %d",status));
    return status;
}

#endif


/****************************************************************************
 *
 *  Function Name : CA_SetOperatingMode
 *  Description   : This function is used to inform the verifier of the
 *                : current operating mode of the Core.
 *
 *  Parameters    : OPERATING_MODES operating_mode      IN
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void CA_SetOperatingMode(OPERATING_MODES operating_mode)
{/* This function is not called from core when transcoding feature(s) enabled. */

#ifndef ENABLE_VGC_SESSION_INTERFACE
    X_SetStandbyStatus((NDS_BYTE)operating_mode);

    if(operating_mode != NORMAL_MODE)
    {
      CaN3AppEnteredStandby();
    }
#endif /*ENABLE_VGC_SESSION_INTERFACE*/
}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : PowerMgr_CasmCallback
 *  Description   : Informs the Verifier of the current mode for all the modes.
 *                  Only for shutdown mode asks Verifier to deallocate OS resources
 *                  of the Verifier tasks followed by destroying the tasks. CQ1282138
 *
 *  Parameters    : power_state IN
 *                  POWER_MGR_CLIENT_ID IN
 *  Changes       :
 *  Returns       : POWER_MGR_STAT_OK for all cases except shutdown mode where
 *                  return status of verifier shutdown is passed.
 *
 ******************************************************************************/
static POWER_MGR_RET_STATUS PowerMgr_CasmCallback(POWER_STATES power_state, POWER_MGR_CLIENT_ID client_id)
{
    POWER_MGR_RET_STATUS ret_stat = POWER_MGR_STAT_OK;

    if (POWER_MGR_CLIENT_CASM != client_id)
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PowerMgr_CasmCallback", \
                        "wrong client ID: client_id %d", client_id));
        return POWER_MGR_STAT_NOT_OK;
    }

#ifndef  VG_SESSION_SUPPORT
    switch(power_state)
    {
        case STANDBY_TO_SHUTDOWN:
            ret_stat = (POWER_MGR_RET_STATUS)X_ShutDownVerifier (SHUTDOWN_POWER_OFF);
            break;
        case STANDBY_TO_SUSPEND:
            ret_stat = (POWER_MGR_RET_STATUS)X_SetStandbyStatus(STANDBY_PASSIVE_SUSPEND);
            break;
        case SUSPEND_TO_STANDBY:
        case SUSPEND_TO_NORMAL:
            ret_stat = (POWER_MGR_RET_STATUS)X_SetStandbyStatus(STANDBY_PASSIVE_RESUME);
            break;
        default:
            ret_stat = POWER_MGR_STAT_INVALID_PARAM;
            break;
    }
#endif /* VG_SESSION_SUPPORT */

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PowerMgr_CasmCallback", \
                        "mode %d, ret_stat = %d", power_state, ret_stat));
    return ret_stat;
}
#endif

/****************************************************************************
 *
 *  Function Name : ExtractKeepAliveTestDataDesc
 *  Description   : This function extracts keep alive test data descriptor
 *
 *  Parameters    : [IN]     UBYTE* payload_ptr        : descriptor payload
 *                  [IN/OUT] ULONG* bytes_processed    : bytes processed in the payload
 *                  [OUT]    KEEP_ALIVE_TEST_DATA* keep_alive_data : parsed descriptor
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static void ExtractKeepAliveTestDataDesc(UBYTE* payload_ptr, ULONG* bytes_processed, KEEP_ALIVE_TEST_DATA* keep_alive_data)
{
    keep_alive_data->request_id = GetULongFromBigEndienDesc(&payload_ptr[* bytes_processed]);
    bytes_processed += 4;
    /*Ignore test_result_bitmap as it is not valid in this case*/
    bytes_processed += 4;
}
/****************************************************************************
 *
 *  Function Name : CA_SetUnfreezeMode
 *  Description   : This function is used to unfreeze the verifier when the
 *                : Xconnection is being destroyed.
 *
 *  Parameters    : TAG connection IN
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
#ifdef CI_BCM7325_SUPPORT
void CA_SetUnfreezeMode(TAG connection)
{
        if (IsSlotRouted(0))
        {
            (void)CamUnRouting(connection);
        }
}
#endif

/*
    Though Verifier team requested to keep PROP_VER_KEEP_ALIVE_TEST_ID open for all projects,
    Currently these changes are kept under CASM_CONFIG_ENABLE_KEEP_ALIVE_SUPPORT.
    While making this open,
    below compile time macro (SUPPORT_CA_PROPERTIES_INTERFACE || CASM_CONFIG_ENABLE_KEEP_ALIVE_SUPPORT)
    shall be removed.
*/
#if defined(SUPPORT_CA_PROPERTIES_INTERFACE) || defined(CASM_CONFIG_ENABLE_KEEP_ALIVE_SUPPORT) || defined(COVERT_FP_EX)
/******************************************************************************
 *
 *  Function Name : X_SetCaProperties
 *  Description   : This is a generic function to set verifier data such as CAS ID,
 *                  chip ID, Card ID etc.
 *                  Note:Currently added support for PROP_VER_RUN_STATUS only
 *  Parameters    : [IN PARAMS]property_id,property_length,property_buf
 *                  [IN OUT PARAM]response_length
 *                  [OUT PARAM]response_buf
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
/* CQ857462: Add support for new verifier interface in CASM. */
NDS_STATUS X_SetCaProperties(int property_id,
                                int property_length,
                                unsigned char * property_buf,
                                int * response_length,
                                unsigned char * response_buf)
{
    NDS_STATUS  ret_status = NDS_PROP_NOT_SUPPORTED;

#ifdef SUPPORT_CA_PROPERTIES_INTERFACE
#ifdef CA_DEBUG
    unsigned char debug_text[128];
#endif /* CA_DEBUG */
#ifdef GPRSM_USED
        PL_GPRS_STATUS event_payload;
#endif/*GPRSM_USED*/
#endif /* SUPPORT_CA_PROPERTIES_INTERFACE */

    ULONG bytes_processed = 0;
    UBYTE desc_tag = 0;
    UBYTE desc_len = 0;
    CASM_PL_KEEP_ALIVE_TEST_REQUEST casm_pld;

    (void)property_length;
    (void *)property_buf;
    (void *)response_length;
    (void *)response_buf;

    switch (property_id)
    {
#ifdef SUPPORT_CA_PROPERTIES_INTERFACE
/* Once the verifier calls this function with the property PROP_VER_RUN_STATUS,
this signals it is safe to call any verifier function. */

        case PROP_VER_RUN_STATUS:
            /* this will be sent only once */
            OSSemPost(run_verifier_sem);
            ret_status  = OK;
#ifdef CA_DEBUG
            {
                sprintf((char *)&debug_text[0], "GCA: Got PROP_VER_RUN_STATUS");
                CaDebugPrintLine(&debug_text[0]);
            }
#endif /* CA_DEBUG */
            break;

#ifdef GPRSM_USED
        case 0x80000001: /*Tag will be used during unit testing*/
        {
            /* where:   property_id = 0x80000001 ("send report"). */
            /* to send the station data from the Verifier to GPRS module */
            /* CASM will post internal event to CASM to free verifier task */
            OSQPostPayload(CASM_EV_QUEUE, CA_EV_SEND_REPORT_DATA, property_buf, property_length);
            ret_status  = OK;
        }
        break;

        case 0x80000002: /*Tag will be used during unit testing*/
        {
            /* where:   property_id = 0x80000002 ("shared key seed"). */
            /* to deliver the seed for the shared key generation from the Verifier to GPRS module */
            if(property_length >= GPRSM_SEED_MIN_BUF_SIZE)
            {
                if((property_buf[0] == "0x0B") && (property_buf[1] == GPRSM_SEED_DEFAULT_DATA_LENGTH))
                {
                    ret_status = GPRSMM_SeedEmbed(property_buf+2); /*point to the byte of STB Chip ID*/

                    /* Verifier Seed Embed is successful, Notify Eninge that GPRSM is active now */
                    if(ret_status == OK)
                    {
                        event_payload.gprs_status= GPRS_STATUS_ACTIVE;
                        (void)CaOsEventSendToApp((ULONG)EV_GPRS_STATUS, (void*)&event_payload, sizeof(event_payload));
                    }
                }
                else
                {
                    ret_status = NOT_OK;
                }
            }
            else
            {
                ret_status = NOT_OK;
            }
        }
        break;

        case 0x80000003:
        {
            /* where:   property_id = 0x80000003 ("encrypted session key") */
            /* This key should be used by GPRSM Manager to get the station list query, IMEI query, GPRSM SW version query. */
            if(property_length >= GPRSM_ENCRYPTED_SESSION_KEY_MIN_BUF_SIZE)
            {
                if((property_buf[0] == "0x07") && (property_buf[1] == GPRSM_ENCRYPTED_SESSION_KEY_DEFAULT_DATA_LENGTH))/*"Encrypted session key" tag = 0x07*/
                {
                    ret_status = GPRSMM_SetEncryptedSessionKey(property_buf+2); /*point to the byte of the encrypted session key*/
                }
                else
                {
                    ret_status = NOT_OK;
                }
            }
            else
            {
                ret_status = NOT_OK;
            }
        }
        break;
#endif/*GPRSM_USED*/
#endif /* SUPPORT_CA_PROPERTIES_INTERFACE */

        case PROP_VER_KEEP_ALIVE_TEST_ID:
        {
            bytes_processed = 0;
            ret_status = STATUS_FAIL;
            ExtractDescHeader(property_buf, (unsigned int *)&bytes_processed, &desc_tag, &desc_len);
            if(desc_tag == T008_PROP_VER_PROP_VER_KEEP_ALIVE_TEST_DATA_TAG)
            {
                ExtractKeepAliveTestDataDesc(property_buf, &bytes_processed, &(casm_pld.test_data));
                if(OK == SendCasmEvent(CASM_EV_KEEP_ALIVE_TEST_REQUEST, &casm_pld, sizeof(casm_pld)))
                {
                    ret_status = STATUS_OK;
                }
            }
        }
        break;
#if defined(ENABLED_WATER_MARKING_SUPPORT)

        /* Handling dynamic Watermarking trigger from HE*/
        case PROP_VER_WATERMARK_CONTROL_ID:
        {
            bytes_processed = 0;
            desc_tag = 0;
            desc_len = 0;
            ExtractDescHeader(property_buf,(unsigned int *)&bytes_processed, &desc_tag, &desc_len);
            if(desc_tag == PROP_VER_WATERMARK_CONTROL_TAG) /* Validate the TLV TAG  0x01*/
            {
                if(desc_len == PROP_VER_WM_CONTROL_TAG_DATA_LENGTH) /* Validate the TAG DATA LENGTH  0x01*/
                {
                    if(property_buf[2] == SET_RWM_MODE_ON)
                    {
                        ret_status = WaterMark_API_Set_Watermarking_Model(WM_MODE_RWM);
                    }
                    else if(property_buf[2] == SET_RWM_MODE_OFF)
                    {
                        ret_status = WaterMark_API_Set_Watermarking_Model(WM_MODE_CIVOL);
                    }
                    else
                    {
                        /*invalid mode type*/
                        ret_status = NOT_OK;
                    }
                }
                else
                {
                    /*Property buffer length is invalid*/
                    ret_status = NOT_OK;
                }
            }
            else
            {
                /*Invalid TLV TAG*/
                ret_status = NOT_OK;
            }
        }
        break;
#endif /*ENABLED_WATER_MARKING_SUPPORT*/
#ifdef  COVERT_FP_EX
        case PROP_VER_FINGERPRINT_REQUEST:
        {
            if ((property_buf != NULL) && ( response_length != NULL))
            {
                CovertfpDisplay(property_length , property_buf , response_length , response_buf);
            }
            break;
        }
#endif
        default:
            /* Nothing to do */
            break;
    }

    return(ret_status);
}
#endif /* defined(SUPPORT_CA_PROPERTIES_INTERFACE) || defined(CASM_CONFIG_ENABLE_KEEP_ALIVE_SUPPORT) */


void CA_RunVerifier(void)
{

#ifdef FIX_FOR_DELAYED_VGSS_INIT
/*Posting Event to Casm Queue for initializing the verifier for squencing initialization */

    OSQEasyPost(NULL,
                0,
                CASM_EV_QUEUE,
                CORE_TASK_UNKNOWN,
                CASM_TASK,
                CASM_EV_RUN_VERIFIER);
#else
    Action_CA_RunVerifier();
#endif
}

void Action_CA_RunVerifier(void)
{
#if defined(SUPPORT_CA_PROPERTIES_INTERFACE) || defined(VG_SESSION_SUPPORT)
    UBYTE err;
#endif /* SUPPORT_CA_PROPERTIES_INTERFACE */

#ifdef VG_SESSION_SUPPORT
#ifdef ENABLE_VGC_SESSION_INTERFACE
        /* Send Message to Verifier Control Server to initialize VGV & DRM Server*/
        APIMW_SendVGVInitRequestToVerifierProcess();
        OSSemPend(vgv_sync_sem, OS_NO_TIMEOUT, &err);

        VGSS_InitFreeCASessionObjects();
        VGSS_Initialize();
        /* Register for NW state updates so that the same can be sent to DSAM in CA process*/
        CA_RegisterForNWNotification();
#else
        VGSS_InitFreeCASessionObjects();
        /* Initialize VG Session and VG DRM libraries */
        VGSS_Initialize();

#ifdef ENABLE_VGC_SUPPORT
        /* Initialize VGC component libraries */
        VGC_Initialize();
#endif

        OSSemPend(vgv_sync_sem, OS_NO_TIMEOUT, &err);
#endif /*ENABLE_VGC_SESSION_INTERFACE*/
#endif /* VG_SESSION_SUPPORT */

    CORE_InitialiseAntiTaping();
    CaApi_SetCustomerId(CUSTOMER_ID);

#ifndef VG_SESSION_SUPPORT
    X_RunVerifier();
#endif /*VG_SESSION_SUPPORT*/

/* CQ857462: Add support for new verifier interface in CASM. After we call X_RunVerifier,
* we will be pending on this semaphore until recieve the call X_SetCaProperties with PROP_VER_RUN_STATUS from verifier.
* Then only we will proceed further.
*/
#ifdef SUPPORT_CA_PROPERTIES_INTERFACE
    OSSemPend(run_verifier_sem, OS_NO_TIMEOUT, &err);
#endif /* SUPPORT_CA_PROPERTIES_INTERFACE */
    CaN3AppInitGlue();

#if (!defined (ENABLE_DRMSAC_SUPPORT) && defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT))
    VGDRM_Support_InitMaintenanceObject();
#endif /* !ENABLE_DRMSAC_SUPPORT && ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
}

NDS_STATUS GetIrdExtendedIdentifierByType(EXTENDED_IDENTIFIER_TYPE type, X_RX_IDENTIFIER *ird_ident)
{
    NDS_STATUS status = OK;
    UBYTE *ptr_stb_bca_addr;
    USHORT bits_processed = 0;
    UBYTE* flash_addr = NULL;
    FLASH_DESCP* flash_desc = NULL;

    /* Get the BCA address */
    ptr_stb_bca_addr = (UBYTE *)CORE_GetWpFlashAddr(WP_STB_BCA_ADDR);

    /* Get the manufacture ID */
    ird_ident->receiver_type.manufacturer_id = ReadUbyte(ptr_stb_bca_addr, &bits_processed);

    /* Skip model ID dedicated for NDS FGDL */
    bits_processed+= CA_BITS_IN_BYTE;

    /* Read the hardware type and BCA version */
    ird_ident->receiver_type.hardware_type = ReadUbyte(ptr_stb_bca_addr, &bits_processed);
    ird_ident->auxilary_version = ReadUbyte(ptr_stb_bca_addr, &bits_processed);

    /* Skip all other byts to read model type for BL2 */
#if (BCA_SIZE == 512)
    if(type == EXTENDED_IDENTIFIER_BL2)
    {
        bits_processed+= CA_BITS_IN_BYTE * 407;
    }
    else if(type == EXTENDED_IDENTIFIER_BL2CFG)
    {
        bits_processed+= CA_BITS_IN_BYTE * 408;
    }
    else if(type == EXTENDED_IDENTIFIER_BL3)
    {
        bits_processed+= CA_BITS_IN_BYTE * 409;
    }
#else
    if(type == EXTENDED_IDENTIFIER_BL2)
    {
        bits_processed+= CA_BITS_IN_BYTE * 182;
    }
    else if(type == EXTENDED_IDENTIFIER_BL2CFG)
    {
        bits_processed+= CA_BITS_IN_BYTE * 183;
    }
    else if(type == EXTENDED_IDENTIFIER_BL3)
    {
        bits_processed+= CA_BITS_IN_BYTE * 184;
    }
#endif
    ird_ident->receiver_type.model_type = ReadUbyte(ptr_stb_bca_addr, &bits_processed);

#ifndef ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
    /*
    ** Get pointer to writable flash area to we can find out IRD software
    ** version, get this from the flash descriptor
    */
    flash_desc = (FLASH_DESCP *)(void*)CORE_GetWpFlashAddr(WP_BL2_FLASH_DESCP);
    if(flash_desc == NULL)
    {
        flash_desc = (FLASH_DESCP *)(void*)CORE_GetWpFlashAddr(WP_FLASH_DESCP);
        flash_addr = (UBYTE*) flash_desc->start_write_area;
        ird_ident->ird_core_version = (USHORT) ((USHORT)flash_addr[521] << 8) | (USHORT)flash_addr[522];
    }
    else
    {
        flash_addr = (UBYTE*) flash_desc->start_write_area;
        ird_ident->ird_core_version = (USHORT) ((USHORT)flash_addr[0] << 8) | (USHORT)flash_addr[1];
    }
#else
    flash_addr =  (UBYTE*)CORE_GetWpFlashAddr(WP_FLASH_DESC_FROM_VI);
    ird_ident->ird_core_version = (USHORT) ((USHORT)flash_addr[2] << 8) | (USHORT)flash_addr[3];
#endif /* ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED */

#ifdef CA_DEBUG
    {
        unsigned char debug_text[128];
        sprintf((char *)&debug_text[0], "GCA: X_GetIrdExtendedIdentifier");
        CaDebugPrintLine(&debug_text[0]);
    }
#endif /* CA_DEBUG */

    return(status);
}
/******************************************************************************
 *
 *  Function Name : X_GetIrdExtendedIdentifier
 *  Description   : This function gets the IRD hardware and software
 *                : verification from the IRD for BL2
 *
 *  Parameters    : X_RX_IDENTIFIER *ird_ident
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_GetIrdExtendedIdentifier(X_RX_IDENTIFIER *ird_ident)
{
    EXTENDED_IDENTIFIER_TYPE type = EXTENDED_IDENTIFIER_BL2;
    return GetIrdExtendedIdentifierByType(type, ird_ident);
}

NDS_STATUS GetIrdIdentifier(X_RX_IDENTIFIER *ird_ident)
{
    NDS_STATUS status = OK;
    UBYTE *ptr_stb_bca_addr;
    USHORT bits_processed = 0;
    UBYTE* flash_addr = NULL;
    FLASH_DESCP* flash_desc = NULL;

    ptr_stb_bca_addr = (UBYTE *)CORE_GetWpFlashAddr(WP_STB_BCA_ADDR);

    ird_ident->receiver_type.manufacturer_id = ReadUbyte(ptr_stb_bca_addr, &bits_processed);
    ird_ident->receiver_type.model_type = ReadUbyte(ptr_stb_bca_addr, &bits_processed);
    ird_ident->receiver_type.hardware_type = ReadUbyte(ptr_stb_bca_addr, &bits_processed);

    /* is this the correct version ?? */
    ird_ident->auxilary_version = ReadUbyte(ptr_stb_bca_addr, &bits_processed);

#ifndef ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
    /*
        Get pointer to writable flash area to we can find out IRD software
        version, get this from the flash descriptor
    */
    flash_desc = (FLASH_DESCP *)(void*)CORE_GetWpFlashAddr(WP_FLASH_DESCP);
    flash_addr = (UBYTE*) flash_desc->start_write_area;
    ird_ident->ird_core_version = (USHORT) ((USHORT)flash_addr[0] << 8) | (USHORT)flash_addr[1];
#else
    flash_addr = (FLASH_DESCP *)(void*)CORE_GetWpFlashAddr(WP_FLASH_DESC_FROM_VI);
    if(NULL != flash_addr)
    {
        ird_ident->ird_core_version = (USHORT) ((USHORT)flash_addr[0] << 8) | (USHORT)flash_addr[1];
    }
#endif /* ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED */


#ifdef CA_DEBUG
    {
        unsigned char debug_text[128];
        sprintf((char *)&debug_text[0], "GCA: Get IRD Identifier");
        CaDebugPrintLine(&debug_text[0]);
    }
#endif /* CA_DEBUG */

    return(status);
}


/****************************************************************************
 *
 *  Function Name : X_GetSTBProperties
 *  Description   : This is a general purpose function to get the boot loader data invoked by verifier
 *
 *
 *  Parameters    : int request_id
                    NDS_BYTE * buf
                    int buf_size
                    int * actual_data_len
 *
 *  Changes       : NDS_BYTE* buf
                    int * actual_data_len

 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
 /*CQ791250*/


NDS_STATUS X_GetSTBProperties(int request_id, NDS_BYTE* buf, int buf_size, int *actual_data_len)
{
    USHORT index_byte = 0;/*its total bytes*/
    X_RX_IDENTIFIER ird_ident;
    NDS_STATUS status = NDS_PROP_NOT_AVAILABLE;
    NDS_BYTE ca_pref_buf[MAX_STB_PROPERTY_LENGTH] = {0};
    USHORT i = 0;
    ULONG ca_prefix_length = 0;
    ULONG actual_length = 0;
    EXTENDED_IDENTIFIER_TYPE type;

#ifdef GPRSM_USED
    UBYTE gprsm_id_data[GPRSM_ID_DEFAULT_DATA_LENGTH] = {0};
    SMART_CARD_AUTHORISE_STATUS smartcard_authorise_status = SMARTCARD_NOT_INITIALIZED;
#endif/*GPRSM_USED*/

    if( buf != NULL && actual_data_len != NULL)
    {
        *actual_data_len = 0;
        switch(request_id)
        {
#ifdef ENABLE_SEPARATE_VERIFIER_NVRAM
             case PROP_VER_GET_NVRAM_MAPPING_INFO_ID:
             {
                if( buf_size >= MIN_BUF_SIZE_NVRAM_INFO )
                {
                    status = GetNvramMapInfo(buf,buf_size,actual_data_len);
                }
                else
                {
                    status = NDS_NO_SUFFICIENT_MEMORY;
                }
            }
            break;
#endif /*ENABLE_SEPARATE_VERIFIER_NVRAM*/

            case PROP_VER_BL2_IDENTIFIER:
            case PROP_VER_BL2CONFIGRATOR_IDENTIFIER:
            case PROP_VER_BL3_IDENTIFIER:
            {
                if( buf_size >= MIN_BUF_SIZE )
                {
                    status = OK;
                    if(request_id == PROP_VER_BL2_IDENTIFIER)
                    {
                        type = EXTENDED_IDENTIFIER_BL2;
                        buf[index_byte++] = PROP_VER_BL2_IDENTIFIER;
                    }
                    else if(request_id == PROP_VER_BL3_IDENTIFIER)
                    {
                        type = EXTENDED_IDENTIFIER_BL3;
                        buf[index_byte++] = PROP_VER_BL3_IDENTIFIER;
                    }
                    else
                    {
                        type = EXTENDED_IDENTIFIER_BL2CFG;
                        buf[index_byte++] = PROP_VER_BL2CONFIGRATOR_IDENTIFIER;
                    }
                    (void)GetIrdExtendedIdentifierByType(type, &ird_ident);
                    buf[index_byte++] = DEFAULT_DESC_LENGTH; /*length of the data*/
                    /*Filling the default descriptor length to 6*/
                    buf[index_byte++] = ird_ident.receiver_type.manufacturer_id;
                    buf[index_byte++] = ird_ident.receiver_type.model_type;
                    buf[index_byte++] = ird_ident.receiver_type.hardware_type;
                    buf[index_byte++] = ird_ident.auxilary_version;
                    buf[index_byte++] = (UBYTE)((ird_ident.ird_core_version & 0xFF00) >> 8 );
                    buf[index_byte] = (UBYTE)(ird_ident.ird_core_version & 0x00FF ); /* for two bytes*/
                    *actual_data_len = index_byte + 1;
                }
                else
                {
                    status = NDS_NO_SUFFICIENT_MEMORY;
                }
            }
            break;

            case PROP_VER_STB_OPERATION_MODE:
            {
              CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,  "X_GetSTBProperties PROP_VER_STB_OPERATION_MODE",
              "g_deployment_mode %d",CaGetDeploymetMode()));
               if( buf_size >= STB_DEPLOYMENT_MODE_BUFF_SIZE)
                {
                    index_byte = 0;
                    status = OK;
                    buf[index_byte++] = STB_OPERATION_MODE_008_DESCRIPTOR_TAG;
                    buf[index_byte++] = STB_DEPLOYMENT_MODE_DESC_DATA_SIZE;
                    buf[index_byte++] = ConvertStbDeploymentModeToJupiterOperationMode(CaGetDeploymetMode());
                   *actual_data_len = index_byte;
                }
                else
                {
                    status = NDS_NO_SUFFICIENT_MEMORY;
                }
            }
            break;
            /*CQ:895880:New property for getting the CA label prefix for True Vision*/
            case PROP_VER_GET_CA_LABEL_PREFIX:
            {
                if( buf_size >= MIN_CA_PREFIX_BUF_SIZE )
                {
                    status = GetCALabelPrefix(ca_pref_buf, buf_size, &ca_prefix_length);

                    if(status == OK)
                    {
                        /*Subtracting the null character from the length returned by the driver*/
                        ca_prefix_length -= 1;
                        buf[index_byte++] = T008_PROP_CA_LABEL_PREFIX_TAG;
                        buf[index_byte++] = ((UBYTE)ca_prefix_length + CA_PREFIX_FORMAT_INDICATOR_LEN);
                        buf[index_byte++] = CA_PREFIX_FORMAT_INDICATOR;
                        /*CQ:1270863*/
                        for(i = 0; i < ca_prefix_length && i < MAX_STB_PROPERTY_LENGTH; i++)
                        {
                            buf[index_byte++] = ca_pref_buf[i];
                        }
                        *actual_data_len = index_byte;
                    }
                    else
                    {
                        status = NDS_PROP_NOT_AVAILABLE;
                    }
                }
                else
                {
                    status = NDS_NO_SUFFICIENT_MEMORY;
                }
            }
            break;

            case PROP_VER_IRD_IDENTIFIER:
            {
                if( buf_size >= MIN_BUF_SIZE )
                {
                    status = OK;
                    (void)GetIrdIdentifier(&ird_ident);
                    buf[index_byte++] = PROP_VER_IRD_IDENTIFIER;
                    buf[index_byte++] = DEFAULT_DESC_LENGTH; /*length of the data*/
                    /*Filling the default descriptor length to 6*/
                    buf[index_byte++] = ird_ident.receiver_type.manufacturer_id;
                    buf[index_byte++] = ird_ident.receiver_type.model_type;
                    buf[index_byte++] = ird_ident.receiver_type.hardware_type;
                    buf[index_byte++] = ird_ident.auxilary_version;
                    buf[index_byte++] = (UBYTE)((ird_ident.ird_core_version & 0xFF00) >> 8 );
                    buf[index_byte] = (UBYTE)(ird_ident.ird_core_version & 0x00FF ); /* for two bytes*/
                    *actual_data_len = index_byte + 1;
                }
                else
                {
                    status = NDS_NO_SUFFICIENT_MEMORY;
                }
            }
            break;


            case PROP_VER_STB_NDS_PERSONALIZATION_DATA:
            {
                /* Retireve actual data */
                status = HDIGetSTBProperty(
                    STB_PROPERTY_NDS_PERSONALISATION_DATA,
                    buf_size,
                    buf,
                    &actual_length );

                if ( status == OK )
                {
                    /* Retrieve data success */
                    *actual_data_len = actual_length;
                }
            }
            break;

            case PROP_VER_BL1_IDENTIFIER:
                status = NDS_PROP_NOT_SUPPORTED;
            break;

#ifdef ENABLED_WATER_MARKING_SUPPORT
            case PROP_VER_PRESENTATION_SESSION_ID:
            {
                status = WaterMark_API_GetPresentationID(buf, buf_size, actual_data_len);
            }
            break;
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef GPRSM_USED
            case 0x80000004:/*Tag will be used during unit testing*/
            {   /* GPRSM: where:    property_id = 0x80000004 ("get GPRSM ID"), convert preperty_id to enum tag */
                if((buf_size >= GPRSM_ID_MIN_BUF_SIZE) && (buf != NULL))
                {
                    status = GPRSMM_PollGPRSMID(gprsm_id_data, sizeof(gprsm_id_data));
                    if(status == OK)
                    {
                        index_byte = 0;
                        buf[index_byte++] = (0x02); /* Tag "SGSM chip data" tag = 0x02 GPRSM_SGSM_CHIP_DATA_TAG*/
                        buf[index_byte++] = GPRSM_ID_DEFAULT_DATA_LENGTH; /*length of the data*/

                        /* Filling the GPRSM ID descriptor length to 7 */
                        for(i = 0; i<GPRSM_ID_DEFAULT_DATA_LENGTH; i++)
                        {
                            buf[index_byte++] = gprsm_id_data[i];
                        }

                        *actual_data_len = index_byte;
                    }
                    else
                    {
                        status = NDS_PROP_NOT_AVAILABLE;

                    }
                }
                else
                {
                    status = NDS_NO_SUFFICIENT_MEMORY;
                }
            }
            break;
#endif/*GPRSM_USED*/

#ifdef GPRSM_USED
            case 0x80000000:/*Tag will be used during unit testing*/
            {   /* GPRSM: where:    property_id = 0x80000000 ("get station control data"), convert preperty_id to enum tag */
                /* How to check the NDS_NO_SUFFICIENT_MEMORY */
                if((buf_size >= GPRSM_STATIONLIST_MIN_BUF_SIZE) && (buf != NULL))
                {
                    if(GPRSMM_GetSmartCardAuthoriseStatus(&smartcard_authorise_status) == OK)
                    {
                        /* Without receiving "CA_EV_CA_MODULE_CONFIG" with descriptor "Viewing Card Config Descriptor (0x03)", Core should send (Bit4 = 1 GPRSM response timeout) in X_GetSTBProperties  */
                        if(smartcard_authorise_status == SMARTCARD_NOT_INITIALIZED)
                        {
                            index_byte = 0;
                            buf[index_byte++] = (0x01); /* Action request" tag = 0x01, GPRSM_ACTION_REQUEST_TAG */
                            buf[index_byte++] = 1;/*Length of Action Btye: Bitmap*/
                            buf[index_byte++] = (0x10); /* Action: Bitmap, Bit4 = 1 GPRSM response timeout */

                            *actual_data_len = index_byte;
                            status = OK;
                        }
                        else
                        {
                            index_byte = 0;
                            buf[index_byte++] = (0x03); /* Stations List" tag = 0x03, GPRSM_STATIONLIST_REQUEST_TAG */

                            /* Get Nb of stations + Stations IDs from GPRSManager */
                            status = GPRSMM_GetStationList((UBYTE*)&buf[index_byte+1], &i);

                            buf[index_byte++] = i;/*Length of (Nb of stations + Stations IDs)*/
                            *actual_data_len = i + index_byte;
                            status = OK;
                        }
                    }

                }
                else
                {
                    status = NOT_OK;
                }
            }
            break;
#endif/*GPRSM_USED*/

            case PROP_VER_KEEP_ALIVE_TEST_ID:
            {
                if(buf_size >= KEEP_ALIVE_TEST_DATA_DESC_LENGTH)
                {
                    GenerateKeepAliveTestDataDescriptor(buf, buf_size, (ULONG*)actual_data_len);
                }
                status = STATUS_OK;
            }
            break;

#ifdef COVERT_FP_EX
            /* Get STB resolution */
            case PROP_VER_GET_GRAPHICAL_LAYER_PROPERTIES:
            {
                status = CovertfpGetOSDInputDimension(buf, buf_size,actual_data_len);
                CASM_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PROP_VER_GET_GRAPHICAL_LAYER_PROPERTIES status=%d",status));
            }
            break;
#endif
            default:
                status = NDS_PROP_NOT_AVAILABLE;
            break;
        }
    }
    else if( buf == NULL && actual_data_len != NULL)
    {
        if(request_id == PROP_VER_BL2_IDENTIFIER || request_id == PROP_VER_IRD_IDENTIFIER)
        {
            status = OK;
            *actual_data_len = MIN_BUF_SIZE;
        }
        else
        {
            status = NDS_PROP_NOT_SUPPORTED;
            *actual_data_len = 0;
        }
    }
    else
    {
        status = NDS_NO_SUFFICIENT_MEMORY;
    }
    return status ;
}

/*CQ:895880:New property for getting the CA label prefix for True Vision*/
/****************************************************************************
 *
 *  Function Name : GetCALabelPrefix
 *  Description   : This returns the CA lable prefix
 *
 *  Parameters    : NDS_BYTE *ca_pref_buf, int buffer_size, ULONG *ca_pref_len
 *
 *  Changes       : NDS_BYTE *ca_pref_buf, ULONG *ca_pref_len
 *  Returns       : void
 *
 ******************************************************************************/
static USHORT GetCALabelPrefix(NDS_BYTE *ca_pref_buf, int buffer_size, ULONG *ca_pref_len)
{
    HDI_STATUS status = NOT_OK;

    status = HDIGetSTBProperty((ULONG)STB_PROPERTY_OPERATOR_SN,(ULONG)buffer_size, ca_pref_buf, ca_pref_len);
    if(OK != status)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetCALabelPrefix","HDI status=%d",status));
        }
    return status;
}
/****************************************************************************
 *
 *  Function Name : CA_NewInteractiveState
 *  Description   : This posts a message to the CASM when a inter.app starts or ends.
 *
 *  Parameters    : state, new interactive state (running or not)
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void CA_NewInteractiveState(BOOLEAN state)
{
    OSQEasyPost(&state,
                sizeof(state),
                CASM_EV_QUEUE,
                CORE_TASK_UNKNOWN,
                CASM_TASK,
                CA_EV_INTAPP);
    /* Error check not done as it this fails the system can't do much. */
}

/****************************************************************************
 *
 *  Function Name : CA_NewFullScreenState
 *  Description   : This posts a message to the CASM when there is change in
 *                  EPG screen state.
 *
 *  Parameters    : state, new full screen state (video or full screen EPG )
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
/* CQ 795489 */
void CA_NewFullScreenState(BOOLEAN state)
{
    OSQEasyPost(&state,
                sizeof(state),
                CASM_EV_QUEUE,
                CORE_TASK_UNKNOWN,
                CASM_TASK,
                CA_EV_FULL_SCREEN_STATE);
    /* Error check not done as, if this fails the system can't do much. */
}

/****************************************************************************
 *
 *  Function Name : CA_CIEnableStatus
 *  Description   : This posts a message to the CASM during init to enable the
 *                    CAM
 *
 *  Parameters    : state
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void CA_CIEnableStatus(BOOLEAN state)
{
#ifdef   CI_SUPPORT
    OSQEasyPost(&state,
                sizeof(state),
                CASM_EV_QUEUE,
                CORE_TASK_UNKNOWN,
                CASM_TASK,
                CA_EV_INT_CAM_ENABLE);
    /* Error check not done as it this fails the system can't do much. */
#endif   /* CI_SUPPORT */
}


/****************************************************************************
 *
 *  Function Name : CASM_TimeAvailable
 *  Description   : This posts a message to the CASM task after getting TDT
 *                  this would help casm to get subscription expiry time for
 *                  comparision
 *
 *  Parameters    : const NDS_TIME *nds_time:- Time after getting TDT
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/

/*
    We dont need nds_time here just the call back function prototype
    requires the same.
*/
void CASM_TimeAvailable(const NDS_TIME *nds_time)
{
    nds_time = nds_time;
    (void)OSQEasyPost(NULL, 0, CASM_EV_QUEUE, OSGetTaskID(), CASM_TASK, CA_EV_TDT_AVAILABLE);

}

 #ifdef ENABLE_SEPARATE_VERIFIER_NVRAM
/****************************************************************************
 *
 *  Function Name : ReadPartitionInfo
 *  Description   : This returns the status of data read from config file
 *
 *  Parameters    : (IN PARAM)systemcommon_conf_file
 *                          variable having config handle
 *
 *                         (IN PARAM)partn_type
 *                          variable to identify the partition type  (can be 'D'(Device) or 'P'(Folder) or 'H'(header))
 *
 *                         (IN OUT PARAM)data_buffer
 *                         temporary data buf will be assigned descriptor tag,descriptor length and descriptor data.
 *                         descriptor data will include nvram partition and header details.
 *
 *                         1 byte - partition id
 *                         1 byte - partition type (can be 'F' (File) 'D' (Device) or 'P' Folder)
 *                         4 bytes - partition size
 *                         4 bytes - partition path length
 *                         path length bytes - partition path
 *
 *                          OR
 *
 *                        1 byte - header partition id
 *                        1 byte - hrader partition type
 *                        4 bytes - header partition size
 *                        4 bytes - header partition path length
 *                        path length bytes - header partition path
 *
 *.........................(IN_OUT PARAM)bytes_to_be_copied
 *                          total number of bytes read and to be copied inside the buffer
 *
 *
 *  Changes       : data_buffer
 *                        bytes_to_be_copied
 *  Returns       : status
 *
 ******************************************************************************/
static NDS_STATUS ReadVerNvmPartitionInfo(SYSTEMCONFIG_HANDLE systemcommon_conf_file,
                VERIFIER_NVRAM_PARTN_TYPE partn_type, NDS_BYTE* data_buffer, ULONG *bytes_to_be_copied)
{
    NDS_STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_NOT_OK;

    ULONG count = 0;
    ULONG descriptor_length = 0;
    USHORT bytes_copied = 0;
    UBYTE tag_value = 0;
    UBYTE desc_len_index =0;

    uint32_t partition_id = 0;
    uint32_t partition_size = 0;
    uint32_t prt_path_length = NVRAM_MAX_PATH_LENGTH;
    uint32_t partition_type_length=1;

    const char *partition_id_tag = NULL;
    const char *partition_type_tag = NULL;
    const char *partition_size_tag = NULL;
    const char *partition_path_tag = NULL;
    char partition_type[1] = {0}; /*(can be 'F' (File) or 'D' (Device) or 'P' Folder)*/
    char partition_path[NVRAM_MAX_PATH_LENGTH]={0};

/* Reset the input buffer and out size of bytes_to_be_copied regardless of valid partition found or not from .cfg file*/
    memset(data_buffer, 0x00, VER_NVM_PARTN_FILE_INFO_MAX_SIZE);
    (*bytes_to_be_copied) = 0;

    switch(partn_type)
    {
        case VERIFIER_NVRAM_PARTN_TYPE_DEVICE:
            {
                 partition_id_tag = NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_ID_D;
                 partition_type_tag = NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_TYPE_D;
                 partition_size_tag = NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_SIZE_D;
                 partition_path_tag = NVRAM_SYSTEMCOMMON_CONFIG_FILE_PATH_D;
                 tag_value = T008_PROP_PARTITION_INFO_TAG;
            }
            break;

        case VERIFIER_NVRAM_PARTN_TYPE_PATH:
            {
                 partition_id_tag = NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_ID_P;
                 partition_type_tag = NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_TYPE_P;
                 partition_size_tag = NVRAM_SYSTEMCOMMON_CONFIG_FILE_PARTITION_SIZE_P;
                 partition_path_tag = NVRAM_SYSTEMCOMMON_CONFIG_FILE_PATH_P;
                 tag_value = T008_PROP_PARTITION_INFO_TAG;
            }
            break;

        case VERIFIER_NVRAM_PARTN_TYPE_HEADER:
            {
                 partition_id_tag = NVRAM_SYSTEMCOMMON_CONFIG_HEADER_PARTITION_ID;
                 partition_type_tag = NVRAM_SYSTEMCOMMON_CONFIG_HEADER_PARTITION_TYPE;
                 partition_size_tag = NVRAM_SYSTEMCOMMON_CONFIG_HEADER_PARTITION_SIZE;
                 partition_path_tag = NVRAM_SYSTEMCOMMON_CONFIG_HEADER_PARTITION_PATH;
                 tag_value = T008_PROP_HEADER_INFO_TAG;
            }
            break;

        default :
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadPartitionInfo()","Bad parameter"));
            break;
    }

    /* Writing the header info in the byte array */
    data_buffer[bytes_copied++] = tag_value;

    /*Skipping 2 bytes for descriptor length(updated at the end of descriptor data) */
    desc_len_index = bytes_copied;
    bytes_copied = bytes_copied + 2;

    do
    {
        /* Get the NVRAM PARTITION ID */
        sys_status =  SYSTEMCONFIG_GetIntegerValue(systemcommon_conf_file,
                                     NVRAM_SYSTEMCOMMON_CONFIG_FILE_SECTION,
                                     partition_id_tag,
                                     &partition_id);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadVerNvmPartitionInfo","Read NVRAM id status=%d",sys_status));
            break;
        }

        /* Get the NVRAM PARTITION TYPE*/
        sys_status = SYSTEMCONFIG_GetStringValue(systemcommon_conf_file,
                                     NVRAM_SYSTEMCOMMON_CONFIG_FILE_SECTION,
                                     partition_type_tag,
                                     &partition_type_length,
                                     partition_type);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
             CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadVerNvmPartitionInfo","Read NVRAM  type status=%d",sys_status));
             break;
        }

        /* Get the NVRAM PARTITION SIZE*/
        sys_status =  SYSTEMCONFIG_GetIntegerValue(systemcommon_conf_file,
                                     NVRAM_SYSTEMCOMMON_CONFIG_FILE_SECTION,
                                     partition_size_tag,
                                     &partition_size);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadVerNvmPartitionInfo","Read NVRAM partition size status=%d",sys_status));
             break;
        }

        /* Get the NVRAM PARTITION PATH*/
        sys_status = SYSTEMCONFIG_GetStringValue(systemcommon_conf_file,
                                     NVRAM_SYSTEMCOMMON_CONFIG_FILE_SECTION,
                                     partition_path_tag,
                                     &prt_path_length,
                                     partition_path);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNvramMapInfo","Read NVRAM_D Path status=%d",sys_status));
            break;
        }

        /* All required information are read, copy to input data buffer */
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            data_buffer[bytes_copied++] = (UBYTE)partition_id;

            data_buffer[bytes_copied++] = (UBYTE)partition_type[0];

            data_buffer[bytes_copied++] = (UBYTE)((partition_size >> 24) & 0xFF);
            data_buffer[bytes_copied++] = (UBYTE)((partition_size >> 16) & 0xFF);
            data_buffer[bytes_copied++] = (UBYTE)((partition_size >> 8) & 0xFF);
            data_buffer[bytes_copied++] = (UBYTE)((partition_size >> 0) & 0xFF);

            data_buffer[bytes_copied++] = (UBYTE)(((prt_path_length+1) >> 24) & 0xFF);
            data_buffer[bytes_copied++] = (UBYTE)(((prt_path_length+1) >> 16) & 0xFF);
            data_buffer[bytes_copied++] = (UBYTE)(((prt_path_length+1) >> 8) & 0xFF);
            data_buffer[bytes_copied++] = (UBYTE)(((prt_path_length+1) >> 0) & 0xFF);

            for(count = 0; count < prt_path_length; count++)
            {
                data_buffer[bytes_copied++] = partition_path[count];
            }

            data_buffer[bytes_copied++] = '\0';
            descriptor_length = (bytes_copied -3);
            data_buffer[desc_len_index++] = (UBYTE)((descriptor_length >> 8) & 0xFF);
            data_buffer[desc_len_index++] = (UBYTE)((descriptor_length >> 0) & 0xFF);

            (*bytes_to_be_copied) = bytes_copied;
            status = OK;
        }
    }while(FALSE);

    return status;

}

/****************************************************************************
 *
 *  Function Name : GetVerDefaultHeaderValues
 *  Description   : This returns the status of data read from config file
 *
 *  Parameters    : (IN OUT PARAM)data_buffer
 *                         temporary data buf will be assigned descriptor tag,descriptor length and descriptor data.
 *                         descriptor data will include  header details.
 *
 *                        1 byte - header partition id
 *                        1 byte - hrader partition type (can be 'F' (File) 'D' (Device) or 'P' Folder)
 *                        4 bytes - header partition size
 *                        4 bytes - header partition path length
 *                        path length bytes - header partition path
 *
 *                         (IN OUT PARAM)data_buffer
 *.........................(IN OUT PARAM)bytes_to_be_copied
 *
 *  Changes       : data_buffer
 *                       bytes_to_be_copied
 *  Returns       : status
 *
 ******************************************************************************/
static NDS_STATUS GetVerNvmDefaultHeaderValues(NDS_BYTE* data_buffer,ULONG *bytes_to_be_copied)
{

    NDS_STATUS status = OK;

    USHORT bytes_copied = 0;
    ULONG descriptor_length = 0;
    UBYTE desc_len_index =0;
    uint32_t default_header_path_length = (sizeof(NVRAM_DEFAULT_HEADER_PARTITION_PATH));


/* Reset the input buffer and out size of bytes_to_be_copied regardless of valid partition found or not from .cfg file*/
    memset(data_buffer, 0x00, VER_NVM_PARTN_FILE_INFO_MAX_SIZE);
    (*bytes_to_be_copied) = 0;

    /* Writing the header info in the byte array */
    data_buffer[bytes_copied++]=T008_PROP_HEADER_INFO_TAG;
    desc_len_index=bytes_copied;
    bytes_copied=bytes_copied+2;  /* Skipping 2 bytes  for descriptor length(updated at the end of descriptor data) */

    data_buffer[bytes_copied++] = NVRAM_DEFAULT_HEADER_PARTITION_ID;
    data_buffer[bytes_copied++] = NVRAM_DEFAULT_HEADER_PARTITION_TYPE;

    data_buffer[bytes_copied++] = (UBYTE)((NVRAM_DEFAULT_HEADER_PARTITION_SIZE >> 24) & 0xFF);
    data_buffer[bytes_copied++] = (UBYTE)((NVRAM_DEFAULT_HEADER_PARTITION_SIZE >> 16) & 0xFF);
    data_buffer[bytes_copied++] = (UBYTE)((NVRAM_DEFAULT_HEADER_PARTITION_SIZE >> 8) & 0xFF);
    data_buffer[bytes_copied++] = (UBYTE)((NVRAM_DEFAULT_HEADER_PARTITION_SIZE >> 0) & 0xFF);

    data_buffer[bytes_copied++] = (UBYTE)((default_header_path_length >> 24) & 0xFF);
    data_buffer[bytes_copied++] = (UBYTE)((default_header_path_length >> 16) & 0xFF);
    data_buffer[bytes_copied++] = (UBYTE)((default_header_path_length >> 8) & 0xFF);
    data_buffer[bytes_copied++] = (UBYTE)((default_header_path_length >> 0) & 0xFF);

    strncpy(&data_buffer[bytes_copied],NVRAM_DEFAULT_HEADER_PARTITION_PATH,default_header_path_length);
    bytes_copied += default_header_path_length;

    data_buffer[bytes_copied++] = '\0';

    descriptor_length = (bytes_copied - 3);
    data_buffer[desc_len_index++] = (UBYTE)((descriptor_length >> 8) & 0xFF);
    data_buffer[desc_len_index++] = (UBYTE)((descriptor_length >> 0) & 0xFF);

    (*bytes_to_be_copied) = bytes_copied;

    return status;

}

/****************************************************************************
 *
 *  Function Name : GetNvramMapInfo
 *  Description   : This returns all information of NVRAM
 *
 *  Parameters    : (IN OUT PARAM)buf
 *                         buf will be assigned descriptor tag,descriptor length and descriptor data.
 *                         descriptor data will include nvram partition and header details.
 *
 *                         1 byte - partition id
 *                         1 byte - partition type (can be 'F' (File) 'D' (Device) or 'P' Folder)
 *                         4 bytes - partition size
 *                         4 bytes - partition path length
 *                         path length bytes - partition path
 *
 *                        1 byte - header partition id
 *                        1 byte - hrader partition type (can be 'F' (File) 'D' (Device) or 'P' Folder)
 *                        4 bytes - header partition size
 *                        4 bytes - header partition path length
 *                        path length bytes - header partition path
 *
 *                         (IN OUT PARAM)actual_data_len
 *.........................(IN PARAM)buf_size
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static NDS_STATUS GetNvramMapInfo(NDS_BYTE* buf_in,int buf_size_in, int *actual_data_len)
{
    static NDS_BYTE data_buffer[VER_NVM_PARTN_FILE_INFO_MAX_SIZE] = {0};
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE  systemcommon_conf_file = SYSTEMCONFIG_HANDLE_INVALID;
    VERIFIER_NVRAM_PARTN_TYPE nv_partion_type = VERIFIER_NVRAM_PARTN_TYPE_INVLAID;
    ULONG bytes_to_be_copied = 0, buffer_free_size = 0, buf_copy_idx = 0;
    NDS_STATUS status = NOT_OK;
    UBYTE load_default_hdr_req = TRUE;

    buffer_free_size = buf_size_in;
    buf_copy_idx = (*actual_data_len);

    do
    {
        sys_status = SYSTEMCONFIG_OpenFile(SYSTEMCOMMON_CONFIG_FILE, &systemcommon_conf_file);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNvramMapInfo","Open the SYSTEMCOMMON config file status=%d",sys_status));
            break;
        }

        nv_partion_type = VERIFIER_NVRAM_PARTN_TYPE_DEVICE;
        status = ReadVerNvmPartitionInfo(systemcommon_conf_file, nv_partion_type, data_buffer, &bytes_to_be_copied);
        status = ((OK == status) && (bytes_to_be_copied < buffer_free_size))? OK: NOT_OK;
        if(OK == status)
        {
            memcpy((buf_in + buf_copy_idx), data_buffer, bytes_to_be_copied);
            buffer_free_size -= bytes_to_be_copied;
            buf_copy_idx += bytes_to_be_copied;
        }

        nv_partion_type = VERIFIER_NVRAM_PARTN_TYPE_PATH;
        status = ReadVerNvmPartitionInfo(systemcommon_conf_file, nv_partion_type, data_buffer, &bytes_to_be_copied);
        status = ((OK == status) && (bytes_to_be_copied < buffer_free_size))? OK: NOT_OK;
        if(OK == status)
        {
            memcpy((buf_in + buf_copy_idx), data_buffer, bytes_to_be_copied);
            buffer_free_size -= bytes_to_be_copied;
            buf_copy_idx += bytes_to_be_copied;
        }

        nv_partion_type = VERIFIER_NVRAM_PARTN_TYPE_HEADER;
        status = ReadVerNvmPartitionInfo(systemcommon_conf_file, nv_partion_type, data_buffer, &bytes_to_be_copied);
        status = ((OK == status) && (bytes_to_be_copied < buffer_free_size))? OK: NOT_OK;
        if(OK == status)
        {
            memcpy((buf_in + buf_copy_idx), data_buffer, bytes_to_be_copied);
            buffer_free_size -= bytes_to_be_copied;
            buf_copy_idx += bytes_to_be_copied;
            load_default_hdr_req = FALSE;
        }

        if(load_default_hdr_req)
        {
                status = GetVerNvmDefaultHeaderValues(data_buffer, &bytes_to_be_copied);
                status = ((OK == status) && (bytes_to_be_copied < buffer_free_size))? OK: NOT_OK;
                if(OK == status)
                {
                    memcpy((buf_in + buf_copy_idx), data_buffer, bytes_to_be_copied);
                    buffer_free_size -= bytes_to_be_copied;
                    buf_copy_idx += bytes_to_be_copied;
                    load_default_hdr_req = FALSE;
                }
        }

        if((OK == status) && (buf_copy_idx))
        {
            (*actual_data_len) = buf_copy_idx;
        }
    }while(FALSE);

    /* error in opening the config file */
    if(systemcommon_conf_file != SYSTEMCONFIG_HANDLE_INVALID)
    {
        SYSTEMCONFIG_CloseFile(systemcommon_conf_file);
    }

    return status;
}
#endif /*ENABLE_SEPARATE_VERIFIER_NVRAM*/
#ifdef VG_SESSION_SUPPORT
#ifdef ENABLE_VGC_SESSION_INTERFACE
/****************************************************************************
 *
 *  Function Name : CA_RegisterForNWNotification
 *  Description   : This registers for NW status updates with NetUtil
 *
 *
 *  Parameters    : void
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
static void CA_RegisterForNWNotification(void)
{
    STATUS status = NOT_OK;
    ULONG cb_handle;
    static BOOLEAN set_flag = FALSE;

    if (FALSE == CLIENT_GetGreenFactoryConfig())
    {
        status = NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, (NU_IP_STATUS_CB)NWIPStatusCallback, &cb_handle);
        if(OK != status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,  "CA_RegisterForNWNotification",
              "Failed to Register with NetUtils for NW IP Status update notifications [%d]", status));
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : NWIPStatusCallback
 *  Description   : Callback function invoked when network state changes
 *                  This sends the new NW state update to CA process
 *  Parameters    : void *
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS NWIPStatusCallback(LONG interface_type,SHORT new_status)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SHORT nw_state = NETWORK_STATE_UNDEFINED;


    if(NU_IF_TYPE_ETHERNET_0 == interface_type)
    {
        switch(new_status)
        {
            case NU_IP_EV_IPADDR_NEW_IP:
            case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            case NU_IP_EV_IPADDR_OK:
                    nw_state = NETWORK_STATE_UP;
                    break;

            case NU_IP_EV_CARRIER_LOST:
                    nw_state = NETWORK_STATE_DOWN;
                    break;

            default:
                break;
        }
        /* Send NW status Message to Verifier Control Server, which will send it to CA process*/
        status = APIMW_SendNWStatusToVerifierControlServer(nw_state);
        if(OK != status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,  "NWIPStatusCallback",
              "Sending NW state to CA process failed: [%d]", status));
        }
    }
	return (STATUS)status;
}
#endif
#endif
/*Restore the lint levels*/

/****************************************************************************
 *
 *  Function Name : CaSetDeploymentModeToVerifier
 *  Description   : This function update the deployment Mode with verifier
 *
 *  Parameters    : deploymentMode
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/

GCA_STATUS CaSetDeploymentModeToVerifier(CA_DEPLOYMENT_MODE deploymentMode)
{
    GCA_STATUS status                = GCA_OK;
    NDS_UBYTE *oper_op_data      = NULL;
    NDS_ULONG oper_op_data_size  = 0;
    NDS_UBYTE inp_stb_mode_data[STB_DEPLOYMENT_MODE_BUFF_SIZE] = {0};
    UBYTE indx = 0;

    CASM_DBG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "CaSetDeploymentModeToVerifier()",
                              "deploymentMode %d",deploymentMode));

    /*  X_PerformVerifierOperation will set the deployment Mode with verifier  */
    inp_stb_mode_data[indx++] = STB_OPERATION_MODE_008_DESCRIPTOR_TAG;
    inp_stb_mode_data[indx++] = STB_DEPLOYMENT_MODE_DESC_DATA_SIZE;
    inp_stb_mode_data[indx++] = ConvertStbDeploymentModeToJupiterOperationMode(deploymentMode);
    if (OK != X_PerformVerifierOperation((NDS_ULONG)VOP_SET_STB_OPERATION_MODE,
                                          inp_stb_mode_data,
                                         (NDS_ULONG)sizeof(inp_stb_mode_data),
                                          oper_op_data,
                                          &oper_op_data_size))
    {
        status = GCA_ACTION_FAILED;
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : ConvertStbDeploymentModeToJupiterOperationMode
 *  Description   : Converts the STB Deployment Mode  to Verifier Operation Mode
 *
 *  Parameters    : STB DeploymentMode
 *  Returns       : Jupiter Operation Mode
 *
 ******************************************************************************/

UBYTE ConvertStbDeploymentModeToJupiterOperationMode(CA_DEPLOYMENT_MODE deploymentMode)
{
    UBYTE caOperationMode = STB_OPERATION_MODE_DTH;
    switch(deploymentMode)
   {
       case CA_DEPLOYMENT_MODE_DTH:
       {
          caOperationMode = STB_OPERATION_MODE_DTH;
          break;
       }
       case CA_DEPLOYMENT_MODE_IPMDU:
       {
          caOperationMode = STB_OPERATION_MODE_IP_MULTICAST;
          break;
       }
       case CA_DEPLOYMENT_MODE_UNICAST:
       {
          caOperationMode = STB_OPERATION_MODE_IP_UNICAST;
          break;
       }
       default:
          break;
   }

   return caOperationMode;
}

#ifdef COVERT_FP_EX
/****************************************************************************
 *
 *  Function Name : CA_UpdateInputResolution
 *  Description   : This posts a message to the CASM when a inter.app starts or ends
                    to update CFP resolution accordingly.
 *
 *  Parameters    : state, new interactive state (running or not)
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void CA_UpdateInputResolution()
{
    OSQEasyPost(NULL,
                0,
                CASM_EV_QUEUE,
                CORE_TASK_UNKNOWN,
                CASM_TASK,
                CASM_EV_INPUT_RESOLUTION_UPDATE);
    /* Error check not done as it this fails the system can't do much. */
}
#endif

/*******************************************************************************
 *
 *  Function Name :CA_EnableCovertFP
 *  Description   :Enables/Disables the graphics operations for CovertFP
 *
 *  Parameters    :enable  TRUE: enable GFX actions,
 *                         FALSE: disable GFX actions
 *  Changes       :Resumes or Suspends Graphics actions for CovertFP
 *  Returns       :OK if success
 *                 NOT_OK if failure
 *
 ******************************************************************************/
int CA_EnableCovertFP(BOOLEAN enable)
{
#ifdef COVERT_FP_EX
    PL_CASM_SYNC_RETURN return_payload = {0};
    ULONG return_event = 0;
    CA_PL_ENABLE_COVERT_FP payload = {0};
#endif /* COVERT_FP_EX */
    STATUS status = OK;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CA_EnableCovertFP", "ENTRY enable %d", enable));
#ifdef COVERT_FP_EX
    payload.enable_covertfp = enable;
    status = OSQEasyPostSyncTimeout(&payload,
                                    sizeof(CA_PL_ENABLE_COVERT_FP),
                                    CASM_EV_QUEUE,
                                    OSGetTaskID(),
                                    CASM_TASK,
                                    CASM_EV_ENABLE_COVERT_FP,
                                    &return_event,
                                    &return_payload,
                                    sizeof(return_payload),
                                    OS_NO_TIMEOUT);

    if(OK == status)
    {
        if(OK != return_payload.status)
        {
            status = NOT_OK;
        }
    }
    else
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL,
                  INS_FILE_LINE,
                  "CA_EnableCovertFP",
                  "FAILED to post CASM_EV_ENABLE_COVERT_FP event"));
    }
#endif /* COVERT_FP_EX */
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CA_EnableCovertFP", "EXIT status %d ", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name :CA_EnableOvertFP
 *  Description   :Enables/Disables the graphics operations for OvertFP
 *
 *  Parameters    :enable  TRUE: enable GFX actions,
 *                         FALSE: disable GFX actions
 *  Changes       :Resumes or Suspends Graphics actions for OvertFP
 *  Returns       :OK if success
 *                 NOT_OK if failure
 *
 ******************************************************************************/
int CA_EnableOvertFP(BOOLEAN enable)
{
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
    PL_CASM_SYNC_RETURN return_payload = {0};
    ULONG return_event = 0;
    CA_PL_ENABLE_OVERT_FP payload = {0};
#endif /* ENABLE_NEW_FINGER_PRINT_HANDLING */
    STATUS status = OK;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CA_EnableOvertFP", "ENTRY enable %d", enable));
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
    payload.enable_overtfp = enable;
    status = OSQEasyPostSyncTimeout(&payload,
                                    sizeof(CA_PL_ENABLE_OVERT_FP),
                                    CASM_EV_QUEUE,
                                    OSGetTaskID(),
                                    CASM_TASK,
                                    CASM_EV_ENABLE_OVERT_FP,
                                    &return_event,
                                    &return_payload,
                                    sizeof(return_payload),
                                    OS_NO_TIMEOUT);

    if(OK == status)
    {
        if(OK != return_payload.status)
        {
            status = NOT_OK;
        }
    }
    else
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL,
                  INS_FILE_LINE,
                  "CA_EnableOvertFP",
                  "FAILED to post CASM_EV_ENABLE_OVERT_FP event"));
    }
#endif /* ENABLE_NEW_FINGER_PRINT_HANDLING */
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CA_EnableOvertFP", "EXIT status %d ", status));
    return status;
}

/****************************************************************************
 *
 *  Function Name : CA_FPResolutionUpdate()
 *  Description   : This posts a message to the CASM when there is a resolution
 *                  change due to iTV launch
 *
 *  Parameters    : none
 *
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void CA_FPResolutionUpdate()
{
    OSQEasyPost(NULL,
                0,
                CASM_EV_QUEUE,
                CORE_TASK_UNKNOWN,
                CASM_TASK,
                CASM_EV_FP_RESOLUTION_UPDATE);
    /* Error check not done as it this fails the system can't do much. */
}


