/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Diagnostic Module                                   *
*  File Name           :  Diagnostics.c                                       *
*  Author              :  Raghu Gundurao                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with core stub                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.16  $$Author:   raghug  $$Date:   May 14 2007 07:37:16  $ *
*                                                                             *
******************************************************************************/
#include<stdio.h>
#include <time.h>
#include <string.h>

/* System common headers */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apigui.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apidld.h"
#include "locator.h"
#ifdef FEATURE_SWM_SUPPORT
#include "apiftm.h"
#endif
#include "apidld.h"

/* CMDC */
 #include "cmdc_api_pb.h"

/* DRMA */
#ifdef FEATURE_DRM_SUPPORT
#include "vgc_drm.h"
#endif

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"


/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MDM Specific includes. */
#include "apimdm.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "parental.h"
#include "videoguard.h"
#include "corestubs.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "diagnostics.h"
#include "applog.h"
#include "simonitoring.h"
#include "system.h"
#include "remotebook.h"
#include "onsim.h"
#include "housekeeping.h"
#include "dlna.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "imagecaching.h"
#include "clientdef.h"


/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/*JSON Parsing */
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "systemstring.h"

#ifdef FEATURE_NETFLIX_APP
#include "netflix_vgcdrm.h"
#include "netflixutil.h"
#endif

#ifdef FEATURE_APPSTORE
/* MHC_ACM includes*/
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#endif

#ifdef FEATURE_PERSIST_CRITICAL_ERROR
#include "diag_error_logging.h"
#endif

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#include "preintottapputil.h"
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

#ifdef ENABLE_FP_MONITORING
#include "fpmonitor.h"
#endif

#ifdef ENABLE_VG_SESSION_SUPPORT
#include "vgc_api.h"
#endif

#include "provision_api.h"

/* generalization of debug macro for this file specific macro */
#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_DIAGNOSTICS_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#define MAX_LENGTH_OF_MANIFEST_JSON_FILE    512
#define MAX_LENGTH_OF_VERSION    12
#define VER_MEM_ALLOC_FN                    APIMalloc
#define VER_MEM_FREE_FN                     APIFree
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

#define APPENG_DIAG_COMP_NAME               ("ENG_DIAG")

#ifdef ENABLE_ANDROID_SUPPORT
#define	ANDROID_PLATFORM_TEMP_ID		"111"
#define	ANDROID_PLATFORM_TEMP_ID_LENGTH		3
#define	ANDROID_PLATFORM_TEMP_ID_MAX_LENGTH	5
#endif

/* constants defined */
#define MONTH_STRING_LENGTH (3)
#define DAY_STRING_LENGTH   (2)
#define YEAR_STRING_LENGTH  (4)
#define SEPERATOR_LENGTH    (1)
#define DATE_STRING_LENGTH  (SEPERATOR_LENGTH + SEPERATOR_LENGTH + MONTH_STRING_LENGTH + SEPERATOR_LENGTH + DAY_STRING_LENGTH + SEPERATOR_LENGTH + YEAR_STRING_LENGTH + SEPERATOR_LENGTH + SEPERATOR_LENGTH)
#define DECIMAL_BASE        (10)
#define MONTHS              (12)
#define BANK1               (1)
#define MEGA_HERTZ          (1000000)

#ifdef MHC_HTTP_LIBCURL_ENABLED
#include "curl/curl.h"
#endif

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
typedef struct _MANIFEST_VERSION{
UBYTE driver_version[MAX_LENGTH_OF_VERSION];
UBYTE mrs_version[MAX_LENGTH_OF_VERSION];
UBYTE ott_version[MAX_LENGTH_OF_VERSION];
}MANIFEST_VERSION;
#endif

#ifndef SAFEC_LIB_SUPPORT
#define strncpy_s(dest, dmax, src, n) strncpy(dest, src, n)
#define strnlen_s(s, max) strnlen(s, max)
#define memcpy_s(dest, dmax, src, n) memcpy(dest, src, n)
#define memset_s(s, smax, c, n) memset(s, c, n)
#define strtok_s(s1, s1max, s2, p) strtok(s1, s2)
#define rsize_t size_t
#endif
#define ISDIGIT(c) (((c) >= '0') && ((c) <= '9'))

/*******************************************************************************************
                                EXTERN FUNCTIONS
 *******************************************************************************************/

extern char *GetMHCoreiEngineRcsId(void);
extern char* GetMHCoreiEngRcsId (void);
extern char* GetMHCoreEPGEngineRcsId (void);
extern char* GetMHCoreVMEngineRcsId (void);
extern char* GetMHCoreBrowserRcsId (void);
extern char *GetMHCoreAppmgrRcsId(void);
extern char* GetMHCoreAppManagerRcsId (void);
extern char* GetMHCoreApplicationRcsId (void);
extern char* GetMHCoreCASMRcsId (void);
extern char* GetMHCoreAppEngineRcsId (void);
extern char* GetReceiverSwVersion (void);
extern char* JavaEpg_GetVersion(void);
extern char* ReceiverSoftware_GetVersion(void);
extern char* GetMHCoreRcsId(void);
extern char* GetHDI2CDI_ShimRcsId(void);
extern char* GetMHCoreGraphicsInfrRcsId(void);
extern char* GetMHCoreXtvserRcsId(void);
extern char* GetPSCLiteRcsId(void);
extern char *GetMhcAcmRcsId(void);
#ifdef FEATURE_NETFRONT_BROWSER
extern char* GetMHCoreNetFrontBrowserRcsId(void);
#endif /*FEATURE_NETFRONT_BROWSER*/

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
extern STATUS MHSI_CC_Get_Diagnostic_info(USHORT type,
                 UBYTE *diaginfo_buffer, USHORT buffer_size);
#endif

/*******************************************************************************************
                                    STATIC Global Variables
*****************************************************************************************/

static ULONG f_cmdc_usertag = 0;
static CMDCServerStatusCallback f_cmdc_server_status_callback = NULL;
static CMDC_API_Client_Handle f_cmdc_client_handle = CMDC_API_INVALID_HANDLE;
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
static SYSTEMUTIL_CTX_Context  f_ver_sysutil_context = NULL;
#endif

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static void
    GetVersionFromNumber (USHORT version_number, DIAGNOSTICS_VERSION* version);

static void
    GetCADiagnosticsData (const UBYTE* data, UBYTE* string);

static void
    GetDownloadError (DLD_ERROR dld_error, DOWNLOAD_ERROR* error);

static STATUS
    GetTimeFromString     (UBYTE* string, struct tm* diag_time);

static STATUS
    GetDiagnosticsFromString(const UBYTE* version_string, DIAGNOSTICS_SOFTWARE* diagnostics_software);

static ULONG
    GetLongFromTime      (struct tm* diag_time);

static BOOLEAN
    isRcsIdValid(_in_ const UBYTE* version_string);

#ifdef FEATURE_IP_CMDC_CLIENT
static void CMDCHealthStatusCallback(CMDC_API_Server_Status_t  CMDCServerStatus, uint32_t userTag);
#endif /* FEATURE_IP_CMDC_CLIENT */


#ifdef FEATURE_SWM_SUPPORT
static STATUS MapSwmTunerStateToAppTunerState(_in_out_ ULONG *tuner_state);
#endif

static void GetSubstring(_in_ UBYTE* ca_stb_id, _in_ USHORT start_position, _in_ USHORT length,_out_ UBYTE* substring);
static USHORT GetCheckDigitUsingLuhnAlgorithm(_in_ UBYTE* string_data);
static void ConvertHexStringToByteArray(_in_ UBYTE *hex_string,_in_ USHORT hex_string_len,_out_ UBYTE *byte_array);
static STATUS UpdateCaStbIdWithPrefix(_in_ CA_STB_IDENTITY ca_stb_identity, _in_ UBYTE* prefix, _out_ UBYTE* ca_stb_id);

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
static STATUS ParseManifestJsonAndExtractVersion(char *file, MANIFEST_VERSION *version);
static USHORT ReadbufferFromFile(const char *file_path, char *buffer, int size);
#endif

/*********************External Functions exposed*****************************/

#ifdef FEATURE_PROXIMITY_SUPPORT
STATUS ENGAPIDiagnosticsGetProximityData(_out_ void* proximity_data)
{
    STATUS status = ERROR;
    USHORT count = 0;
    PROXIMITY_DIAGNOSTICS_DATA* prox_diag_data = (PROXIMITY_DIAGNOSTICS_DATA*)proximity_data;

    if (NULL == proximity_data)
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetProximityData: NULL input!!!"));
        return status;
    }

    if (GCA_OK == APICaProximityDiagnosticGetData(prox_diag_data))
    {
        status = OK;
        EPGE_DBG(("ENGAPIDiagnosticsGetProximityData: Printing Proximtiy Diagmostic."));
        EPGE_DBG(("Proximity State: [%s]",
            ((prox_diag_data->proximity_state == PROXIMITY_STATE_ENABLED) ? "ENABLED" : "DISABLED")));
        EPGE_DBG(("Number of Devices in HH: [%d]", prox_diag_data->num_of_devices));
        for (count = 0; count < prox_diag_data->num_of_devices; count++)
        {
            EPGE_DBG(("Device %d Info:", (count + 1)));
            EPGE_DBG(("\t DeviceID: [%s]",
                prox_diag_data->device_info[count].device_id));
            EPGE_DBG(("\t Last Test Time: [%u]",
                prox_diag_data->device_info[count].last_test_time));
            EPGE_DBG(("\t Last Successful Test Time: [%u]",
                prox_diag_data->device_info[count].last_successful_test_time));
            EPGE_DBG(("\t Last RTT: [%u]",
                prox_diag_data->device_info[count].last_rtt));
            EPGE_DBG(("\t Last Reported Proximity Status: [%u]",
                prox_diag_data->device_info[count].last_reported_proximity_status));
            EPGE_DBG(("\t Extra Info: [%s]",
                prox_diag_data->device_info[count].extra_info));
        }
    }

    return status;
}

#endif /* FEATURE_PROXIMITY_SUPPORT */

/*    Gets the DRMA Diagnostics data  */
STATUS ENGAPIDiagnosticsGetDRMADiagnostics(_out_ DIAGNOSTICS_DRMA *drma_data)
{
    STATUS  status                                              = OK;
#ifdef FEATURE_DRM_SUPPORT
    UBYTE   version_string[VGC_DRM_VERSION_STRING_SIZE]         = {0};
    UBYTE   timestamp_string[VGC_DRM_TIMESTAMP_STRING_SIZE]     = {0};
    VGC_DRM_HANDLE obj_Handle                                   = {0};

    /* Get DRMA version string */
    if(drma_data != NULL && (VGC_DRM_STATUS_OK == VGC_DRM_Maintenance_CreateObject(&obj_Handle)))
    {
        if(VGC_DRM_STATUS_OK != VGC_DRM_Maintenance_GetVersionString(obj_Handle,version_string,timestamp_string))
        {
            status = ERROR;
            EPGE_DBG(("NOTICE:Failed to get DRMA Version"));
        }
        else
        {
            memcpy_s((void *)drma_data->DRMAVersionString,VGC_DRM_VERSION_STRING_SIZE,
                   (const void *)version_string, VGC_DRM_VERSION_STRING_SIZE);

            /* Destroy VGC_DRM_Maintenance Object */
            if(VGC_DRM_STATUS_OK != VGC_DRM_Maintenance_DestroyObject (obj_Handle))
            {
                EPGE_DBG(("NOTICE:Failed to Destroy DRMA Object"));
            }
        }
    }
    else {
        status = ERROR;
        EPGE_DBG(("NOTICE:Failed to Create DRMA Object"));
    }
#endif

    return status;
}

/*    Gets the CURL related data  */
STATUS ENGAPIDiagnosticsGetCURLData(_out_ DIAGNOSTICS_CURL_DATA* curl_data)
{
    STATUS status                         = OK;
#ifdef MHC_HTTP_LIBCURL_ENABLED
    curl_version_info_data* cur_data_model  = NULL;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetCURLDataModel"));

    if(curl_data != NULL)
    {
        cur_data_model = curl_version_info(CURLVERSION_NOW);
    }

    if(curl_data == NULL || cur_data_model == NULL)
    {
        status = ERROR;
        EPGE_ERROR_DBG(("NOTICE:Failed to get CURL Data Model! curl_data = %d, cur_data_model = %d",curl_data,cur_data_model));
    }
    else {
        if(OK !=  memset_s((void *)curl_data, sizeof(curl_data), 0, sizeof(curl_data)))
        {
            status = ERROR;
            EPGE_ERROR_DBG(("Failed to set curl_data to null"));
        }
        else {
            memcpy_s((void *)curl_data->curl_version_string,
                     MAX_CURL_VERSION_STRING_LEN,
                     (const void*)cur_data_model->version, MAX_CURL_VERSION_STRING_LEN);
            memcpy_s((void*)curl_data->ssl_version_string,
                     MAX_CURL_VERSION_STRING_LEN,
                     (const void*)cur_data_model->ssl_version, MAX_CURL_VERSION_STRING_LEN);
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetCURLDataModel status=%d",status));
#endif

    return status;
}

/*    Gets the CA diagnostics related data  */
STATUS
    ENGAPIDiagnosticsGetCADiagnostics(_out_ DIAGNOSTICS_CA* ca_diagnostics)
    {
        STATUS status                           = OK;
        USHORT ca_version                       = 0;
        UBYTE  data[MAX_CA_DIAG_STRING_LENGTH]  = {0};
        USHORT card_version                     = 0;
        ULONG  card_id                          = 0;
        UBYTE  card_checkDigit                  = 0;
        USHORT bouquet_id                       = 0;
        UBYTE  card_authorised                  = 0;
        MASTER_CARD_DETAIL master_card_detail   = {0};
#ifdef ENABLE_VG_SESSION_SUPPORT
        ULONG  vgvVersionStrLen                 = VERSION_STRING_SIZE;
        UBYTE  vgvVersion[VERSION_STRING_SIZE]  = {0};
#endif /* ENABLE_VG_SESSION_SUPPORT */
        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetCADiagnostics"));

        if(NULL != ca_diagnostics)
        {
            /* Get the CA Version   */
            if( GCA_OK == APICaGetCaApiVersion(&ca_version) )
            {
                GetVersionFromNumber(ca_version, &(ca_diagnostics->CAVersion));
                memcpy((void *)ca_diagnostics->CAVersionString,
                       (const void*)ca_diagnostics->CAVersion.id, VERSION_ID_STRING_LENGTH);
            }
            else
            {
                status = ERROR;
                EPGE_DBG(("NOTICE:Failed to get CaAPI Version!"));
            }


            /* Get the card version and CA Diagnostics data*/
            if(GCA_OK == APICaDiagnosticGetData((UBYTE *)&data, &card_version))
            {
                GetCADiagnosticsData((const UBYTE*)data, (UBYTE*)&(ca_diagnostics->CADiagnosticsData));
                GetVersionFromNumber(card_version, &(ca_diagnostics->cardVersion));

                memcpy((void *)ca_diagnostics->cardVersionString,
                       (const void *)ca_diagnostics->cardVersion.id, VERSION_ID_STRING_LENGTH);
            }
            else
            {
                status = ERROR;
                EPGE_DBG(("NOTICE:Failed to get CaDiagnosticsData!"));
            }

            /* Get the card ID */
            if( OK == VIDEOGUARD_GetSmartCardID(&card_id) )
            {
                ca_diagnostics->cardID = card_id;
            }
            else
            {
                status = ERROR;
                EPGE_DBG(("NOTICE:Failed to get Smart CardID!"));
            }
            if( OK == VIDEOGUARD_GetSmartCardIDCheckDigit(&card_checkDigit))
            {
                ca_diagnostics->cardIDCheckdigit=card_checkDigit;
            }
            else
            {
                status = ERROR;
                EPGE_DBG(("NOTICE:Failed to get Smart CardID CheckDigit!"));
            }

            /* Get the Card Authorisation Status */
            if( OK == VIDEOGUARD_GetCardAuthorisationStatus(&card_authorised) )
            {
                ca_diagnostics->cardAuthorised = card_authorised;
            }
            else
            {
                status = ERROR;
                EPGE_DBG(("NOTICE:Failed to get smart card authorisation status!"));
            }

            if(OK== VIDEOGUARD_GetBouquetID(&bouquet_id))
            {
                ca_diagnostics->bouquetID =(USHORT) bouquet_id;
            }

            if (OK == VIDEOGUARD_GetMasterSmartCardIDDetails(&master_card_detail))
            {
                ca_diagnostics->masterCardID = master_card_detail.card_id;
                ca_diagnostics->masterCardIDCheckdigit = master_card_detail.check_digit;
            }
            else
            {
                status = ERROR;
                EPGE_DBG(("NOTICE:Failed to get Master CardID CheckDigit!"));
            }

#ifdef ENABLE_VG_SESSION_SUPPORT
            if (GCA_OK == APIVGVDiagnosticGetData(&vgvVersionStrLen, &vgvVersion,VGC_API_DIAG_INFO_VERSION_PROPERTY_DATA))
            {
                memcpy((void *)ca_diagnostics->vgvVersion,
                    (void *)vgvVersion, vgvVersionStrLen);
            }
            else
            {
                status = ERROR;
                EPGE_DBG(("NOTICE:Failed to get VGV Version"));
            }
#endif /* ENABLE_VG_SESSION_SUPPORT */
        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetCADiagnostics status=%d",status));

        return status;

    }

/*  Get the Driver diagnostics related data  */

STATUS
    ENGAPIDiagnosticsGetDriverDiagnostics(_out_ DIAGNOSTICS_DRIVER* driver_diagnostics)
    {
        STATUS              status         = ERROR  ;
        const UBYTE*        driver_version = NULL   ;

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetDriverDiagnostics"));

        if(NULL != driver_diagnostics)
        {
            status = APIEnquireDriverVersion(&driver_version);
            if(status == OK)
            {
                DIAGNOSTICS_GetVersionFromString(driver_version, &(driver_diagnostics->driverVersion));

                memcpy((void *)driver_diagnostics->driverVersionString,
                       (const void *)driver_version, VERSION_STRING_SIZE);
            }
            else
            {
                EPGE_DBG(("NOTICE:Failed to get Driver Version!"));
            }
        }
        else
        {
            EPGE_DBG(("NOTICE:NULL driver_diagnostics variable address!"));
        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetDriverDiagnostics status=%d",status));

        return status;
    }

/*     Get the Hardware diagnostics related data */

STATUS
    ENGAPIDiagnosticsGetHardwareDiagnostics(_out_ DIAGNOSTICS_HARDWARE* hardware_diagnostics)
    {
        STATUS       status   = ERROR   ;
        STB_IDENTITY_EX identity_ex = {{0},0};

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetHardwareDiagnostics"));

        if(NULL != hardware_diagnostics)
        {
            status = APIEnquireSTBIdentityEx(&identity_ex);
            EPGE_DBG(("ENGAPIDiagnosticsGetHardwareDiagnostics: APIEnquireSTBIdentityEx: status = %d",status));
            if (status == OK)
            {
                hardware_diagnostics->hardwareID      = identity_ex.identity.hardware_id;
                hardware_diagnostics->manufacturerID  = identity_ex.identity.manufacturer_id;
                hardware_diagnostics->serialNumber    = identity_ex.identity.serial_no;
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
                memcpy_s(hardware_diagnostics->serialnumberarray,SERIAL_NUMBER_STRING_SIZE,identity_ex.serial_number ,SERIAL_NUMBER_STRING_SIZE);
#endif
                hardware_diagnostics->STBModel        = identity_ex.identity.model_id;
                hardware_diagnostics->software_version_id_bl2 = identity_ex.software_version_id_bl2;
                hardware_diagnostics->model_id_bl2 = identity_ex.model_id_BL2;
                hardware_diagnostics->is_valid_bl2 = identity_ex.is_valid_bl2;
            }
        }
        else
        {
            EPGE_DBG(("NOTICE:NULL hardware_diagnostics variable address!"));
        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetHardwareDiagnostics status=%d",status));

        return status;
    }

/*     Get the Loader delivery descriptor */

STATUS
    ENGAPIDiagnosticsGetLoaderDeliveryDescriptor(_in_ SRC_TYPE_FOR_FDCA_INFO src_type, _out_ DLD_FDCA_INFO *fdca_info)
    {
        STATUS  status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetLoaderDeliveryDescriptor"));

        if(NULL != fdca_info)
        {
            status = APIGetFDCAInfo(FDCA_DELIVERY_DESC, src_type, fdca_info);
            EPGE_DBG(("ENGAPIDiagnosticsGetLoaderDeliveryDescriptor: APIGetFDCAInfo: status = %d",status));
        }
        else
        {
            EPGE_ERROR_DBG(("NOTICE:NULL delivery_desc_info variable address!"));
        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetLoaderDeliveryDescriptor status=%d",status));

        return status;
    }

/*  Get the Software diagnostics related data.   */

STATUS
    ENGAPIDiagnosticsGetSoftwareDiagnostics(_out_ DIAGNOSTICS_SOFTWARE* software_diagnostics,
        _in_ DIAGNOSTICS_COMPONENT_TYPE component_id )
    {
        STATUS       status                           = ERROR   ;
        UBYTE        version[VERSION_STRING_SIZE]     = {0}     ;
        UBYTE*       ptr_version                      = NULL    ;
        BOOLEAN      valid                            = FALSE   ;
        USHORT       length                           = 0;

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetSoftwareDiagnostics"));

        if(NULL != software_diagnostics)
        {
            switch (component_id)
            {
                case IENGINE:
                        ptr_version = (UBYTE*)GetMHCoreiEngineRcsId();
                        break;

                case VMENGINE:
                        ptr_version = (UBYTE*)GetMHCoreVMEngineRcsId();
                        break;

                case HTMLENGINE:
                        ptr_version = (UBYTE*)GetMHCoreBrowserRcsId();
                        break;

                case APPMGR:
                        ptr_version = (UBYTE*)GetMHCoreAppmgrRcsId();
                        break;

                case APPLICATION:
                        ptr_version = (UBYTE*) GetMHCoreApplicationRcsId();
                        break;

                case CASM:
                        ptr_version = (UBYTE*) GetMHCoreCASMRcsId();
                        break;

                case APPENGINE:
                        ptr_version = (UBYTE*) GetMHCoreAppEngineRcsId();
                        break;

                case MIDDLEWARE:
                        ptr_version = (UBYTE*)GetMHCoreRcsId();
                        break;

                case RECVSOFTWARE:
                        /*  ptr_version = (UBYTE*) ReceiverSoftware_GetVersion();   */
                        ptr_version = (UBYTE*) GetReceiverSwVersion();
                        break;

                case HDI2CDISHIM:
                        ptr_version = (UBYTE*) GetHDI2CDI_ShimRcsId();
                        break;

                case GRAPHICS:
                        ptr_version = (UBYTE*) GetMHCoreGraphicsInfrRcsId();
                        break;

                case VERIFIER_GLUE:
                        /* Initialisng ptr_version with dummy version string for Verifier Glue*/
                        /* should be replaced with api call after Verifier Glue provides an api for same */
                        ptr_version = (UBYTE*)"@@VERIFIER_GLUE@ObjectVer@1.0.0@PACE_BCM_MIPS4K_LNUX_VIASAT_01@debug@Nov 14 2007 12:33:38@";
                        break;

                case XTV:
                    #ifdef STB_PVR
                        ptr_version = (UBYTE*) GetMHCoreXtvserRcsId();
                    #else
                        ptr_version = (UBYTE*) GetPSCLiteRcsId();
                    #endif
                        break;

                case NETFRONT_BROWSER:
#ifdef FEATURE_NETFRONT_BROWSER
                        ptr_version = (UBYTE *)GetMHCoreNetFrontBrowserRcsId();
#endif /*FEATURE_NETFRONT_BROWSER*/
                        break;

                case EPGENGINE:
                        ptr_version = (UBYTE*)GetMHCoreEPGEngineRcsId();
                        break;
#ifdef FEATURE_APPSTORE
                case ACM:

                         ptr_version = (UBYTE*)GetMhcAcmRcsId();
                        break;
#endif /* FEATURE_APPSTORE */

                default:
                        EPGE_ERROR_DBG(("Unknown Component ID = %d",component_id));
                        break;
            }

            if(ptr_version != NULL)
            {
                APIStrLen(ptr_version, &length);

                if (length >= VERSION_STRING_SIZE)
                {
                    length = (VERSION_STRING_SIZE - 1);
                }

                strncpy_s((char *)version, (rsize_t)VERSION_STRING_SIZE,
                    (const char *)ptr_version,
                    strnlen_s((const char *)ptr_version, (rsize_t)length));

                valid = isRcsIdValid ((const UBYTE*) ptr_version) ;
                if (valid && (version != NULL) )
                {
                    status = GetDiagnosticsFromString( version, software_diagnostics);
                }

                /* Get Version Byte Array */
                memcpy((void *)software_diagnostics->componentVersionByteArray,
                    (const void *)ptr_version, length);
                status = OK;

            }



        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetSoftwareDiagnostics status=%d",status));

        return status;
    }

/*  Get the Software Download diagnostics data. */

STATUS
    ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(_out_ DIAGNOSTICS_SOFTWARE_DOWNLOAD* download_diagnostics,
        _in_ UBYTE downloadSoftwareID)
    {
        STATUS          status      = ERROR ;
        DLD_DIAGNOSTIC  diagnostics = {0};

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics"));

        if(NULL != download_diagnostics)
        {
            status = APIGetDownloadDiagnostic(downloadSoftwareID, &diagnostics);

            if(status == OK)
            {
                download_diagnostics->downloadStatus      = diagnostics.current_status;
                download_diagnostics->percentageCompleted = diagnostics.percentage_dld;
                download_diagnostics->startTime           = GetLongFromTime(&diagnostics.start_time);
                download_diagnostics->endTime             = GetLongFromTime(&diagnostics.end_time);
                GetDownloadError(diagnostics.last_dld_error, &(download_diagnostics->error));
                download_diagnostics->newVersion          = diagnostics.new_version;
            }
            else
            {
                EPGE_DBG(("NOTICE:Failed to get Download Diagnostics!"));
            }
        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics status=%d",status));
        return status;
    }
STATUS
    ENGAPIDiagnosticsGetTunerSignalStrengthCapability(_in_ FRONTEND_TYPE front_end_type,
        _in_ DEVICE_NO tuner_id, _out_ RF_STRENGTH_CAPABILITY *rf_strength_capability)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetTunerSignalStrengthCapability"));
        EPGE_DBG(("ENGAPIDiagnosticsGetTunerSignalStrengthCapability "\
                   "frontEndType = %d,tuner=%d", front_end_type, tuner_id));

        if(NULL != rf_strength_capability)
        {
            status = APIGetRfSignalStrengthCapability(front_end_type,tuner_id, rf_strength_capability);

            EPGE_DBG(("APIGetTunerStatusEx status = %d, signal_strength_max =%d,"\
                " signal_strength_min:%d", status, rf_strength_capability->signal_strength_max,
                rf_strength_capability->signal_strength_min));
        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetTunerSignalStrengthCapability status=%d",status));
        return status;
    }

STATUS
    ENGAPIDiagnosticsGetTunerSignalQuality(_in_ FRONTEND_TYPE front_end_type,
                        _in_ DEVICE_NO tuner_id, _out_ UBYTE *signal_strength,
                       _out_ UBYTE *signal_margin, _out_ uint32_t *bit_error_rate)
    {
        STATUS status = ERROR;
        SIGNAL_QUALITY_XT signal_quality = {0};

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetTunerSignalQuality"));
        EPGE_DBG(("ENGAPIDiagnosticsGetTunerSignalQuality "\
                   "frontEndType = %d,tuner=%d", front_end_type, tuner_id));

        if ((NULL != signal_strength) && (NULL != signal_margin) &&
           (NULL != bit_error_rate))
        {
            status = APIGetTunerSignalQuality(front_end_type,tuner_id,
                                             &signal_quality);
            if (OK == status)
            {
                *signal_strength = signal_quality.signal_level;
                *signal_margin  = signal_quality.signal_margin;
                *bit_error_rate  = TRANSPORTSTREAM_GetBitErrorRate(
                                              signal_quality.error_count,
                                              signal_quality.error_window);

                EPGE_DBG(("APIGetTunerSignalQuality status = %d, signal_strength =%d,"\
                    " signal_margin =%d, bit_error_rate =%lu", status, *signal_strength,
                    *signal_margin,*bit_error_rate));
            }
            else
            {
                EPGE_DBG(("Failed to get tuner signal quality"));
            }
        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetTunerSignalQuality status=%d",status));
        return status;
    }


/*  Get the Tuning status of the given tuner */

STATUS
    ENGAPIDiagnosticsGetTuningStatus (_in_ FRONTEND_TYPE front_end_type,_in_ DEVICE_NO tuner_id,
        _out_ TUNING_STATUS* tuning_status)
    {
        STATUS          status              = ERROR;
        TUNER_STATUS    core_tuner_status   = TUNER_NOT_USED;

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetTuningStatus"));
        EPGE_DBG(("ENGAPIDiagnosticsGetTuningStatus frontEndType = %d,tuner=%d",front_end_type,tuner_id));
        if(NULL != tuning_status)
        {
            status = APIGetTunerStatusEx(front_end_type,tuner_id, &core_tuner_status);
            EPGE_DBG(("APIGetTunerStatusEx status = %d,core_tuner_status=%d",status,core_tuner_status));
            if(status == OK)
            {
                switch(core_tuner_status)
                {
                    case TUNER_LOCKED:
                        *tuning_status = TUNING_STATUS_LOCKED;
                        break;

                    case TUNER_NOT_LOCKED:
                        *tuning_status = TUNING_STATUS_NOT_LOCKED;
                        break;

                    case TUNER_NOT_USED:
                        *tuning_status = TUNING_STATUS_NOT_AVAILABLE;
                        break;

                    case TUNER_NON_EXISTENT:
                        *tuning_status = TUNING_STATUS_TUNER_NON_EXISTENT;

                    default:
                        status = ERROR;
                        break;
                }
            }
            else
            {
               EPGE_ERROR_DBG(("APIGetTunerStatusEx status = %d",status));
            }
            EPGE_DBG(("ENGAPIDiagnosticsGetTuningStatus status = %d,tuning_status=%d",status,*tuning_status));
        }
        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetTuningStatus status=%d",status));
        return status;
    }

/* Get frontend signal info */
STATUS ENGAPIDiagnosticsGetFrontEndSignalInfo (_out_ TUNER_STATUS *tuner_stat,
                                               _out_ UBYTE *signal_strength,
                                               _out_ UBYTE *signal_margin,
                                               _out_ USHORT *cnr)
{
    STATUS status = ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    API_DEVICE_INFO device_info  = {NULL};
    API_TUNER_INFO tuner_info    = {0};
    SIGNAL_QUALITY_XT signal_quality = {0};
    FRONTEND_TYPE type = INVALID_FRONTEND;
    DEVICE_NO device_num = 0;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetFrontEndSignalInfo"));

    if ((NULL != tuner_stat) && (NULL != signal_strength) &&
        (NULL != signal_margin) && (NULL != cnr))
    {
        status = APIGetXConnectionByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
        EPGE_DBG(("XCONNTYPE_LIVE_VIEWING[status=%d]", status));
        if (OK != status)
        {
            status = APIGetXConnectionByType(&xconnection, XCONNTYPE_NULL_CONSUMER);
            EPGE_DBG(("XCONNTYPE_NULL_CONSUMER[status=%d]", status));
        }
        /* Get device info and signalquality */
        if ((OK ==status) && (XCONNECTION_INVALID != xconnection))
        {
            device_info.tuner_info = &tuner_info;
            if (OK == (status = APIGetDeviceInfoByXconnection(xconnection,
                                             DEVICE_TUNER, &device_info)))
            {
                type = tuner_info.tuner_type;
                device_num = tuner_info.tuner_device_num;
                if (OK != (status = APIGetTunerStatusEx(type, device_num,
                                                        tuner_stat)))
                {
                    EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetFrontEndSignalInfo:ERROR:"
                                    "APIGetTunerStatusEx:status[%d] ",status));
                }
                else if (OK != (status = APIGetTunerSignalQuality(type, device_num,
                                                            &signal_quality)))
                {
                     EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetFrontEndSignalInfo:ERROR:"
                     "ENGAPIDiagnosticsGetTunerSignalQuality:status[%d] ",status));
                }
                else
                {
                    *signal_strength = signal_quality.signal_level;
                    *signal_margin = signal_quality.signal_margin;
                    *cnr = signal_quality.carrier_noise;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetFrontEndSignalInfo:ERROR:"
                           "APIGetDeviceInfoByXconnection:status[%d] ",status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetFrontEndSignalInfo:ERROR:"
                                 "APIGetXConnectionByType:status[%d] ",status));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetFrontEndSignalInfo status=%d",status));
    return status;
}

/*  Get the Status diagnostics data. */

STATUS
    ENGAPIDiagnosticsGetOriginalReleaseNumber (_out_ ULONG* releaseNum)
    {
        STATUS          status      =   ERROR;
        STB_IDENTITY    identity    =   {0};

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetOriginalReleaseNumber"));

        /* Get the original release number  */
        status = APIEnquireSTBIdentity(&identity);
        if (status == OK)
        {
            *releaseNum = identity.core_version;
        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetOriginalReleaseNumber status=%d",status));

        return status;
    }

#ifdef FEATURE_AMS
STATUS ENGAPIDiagnosticsGetAMSVersion (_out_ UBYTE* amsVersion)
{
    STATUS status = ERROR;
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {{0}};
    DIAGNOSTICS_VERSION versionNum = {0};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetAMSVersion"));

    if(amsVersion != NULL)
    {
        /* Get the AMS componenet Version number    */
        status = APIGetDiagnosticParameter(AMS_VERSION_NUMBER, &diagnostic_parameter);
        if (status == OK)
        {
            memcpy((void *)amsVersion, (const void*)diagnostic_parameter.ams_version_str, VERSION_ID_STRING_LENGTH);
            EPGE_DBG(("ENGAPIDiagnosticsGetAMSVersion: amsVersion = %s", amsVersion));
        }
        EPGE_DBG(("ENGAPIDiagnosticsGetAMSVersion: APIGetDiagnosticParameter return status = %d", status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetAMSVersion: Invalid Input"));
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetAMSVersion"));

    return status;
}

STATUS ENGAPIDiagnosticsGetAMSInfo (_out_ AMS_DIAGNOSTICS_INFO *ams_info)
{
    STATUS status = ERROR;
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetAMSInfo"));

    if(NULL != ams_info)
    {
        /* Get the AMS information */
        status = APIGetDiagnosticParameter(AMS_DIAG_INFO, &diagnostic_parameter);

        EPGE_DBG(("ENGAPIDiagnosticsGetAMSInfo: APIGetDiagnosticParameter return status = %d", status));

        if(OK == status)
        {
            ams_info->last_forwarded_time   = diagnostic_parameter.ams_diagnostic_info.last_callback_time;
            ams_info->enable_status         = diagnostic_parameter.ams_diagnostic_info.ams_status;
            ams_info->last_forwarded_status = diagnostic_parameter.ams_diagnostic_info.last_callback_status;
        }
    }
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetAMSInfo"));

    return status;
}

#endif /*FEATURE_AMS */

STATUS
    ENGAPIDiagnosticsGetNwDevInfo(_out_ NETWORK_DEVICE_INFO *nw_dev_info)
{
    STATUS status = ERROR;
    ULONG count = USB_GSM_APN;
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {{0}};
    USB_DONGLE_MODEM_INFO *modem_information = NULL;
    USB_GSM_CONFIG_TYPE config_type = USB_GSM_APN;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetNwDevInfo"));

    if(NULL != nw_dev_info)
    {
        /* Get the network device related diagnostics information */
        status = APIGetDiagnosticParameter(NW_DEV_INFO, &diagnostic_parameter);

        EPGE_DBG(("ENGAPIDiagnosticsGetNwDevInfo: APIGetDiagnosticParameter return status = %d", status));

        if(OK == status)
        {
            nw_dev_info->device_type = diagnostic_parameter.nw_device_info.device_type;
            nw_dev_info->dongle_sub_type = diagnostic_parameter.nw_device_info.dongle_sub_type;
            nw_dev_info->is_active = diagnostic_parameter.nw_device_info.is_active;

            if(NW_DEVICE_DONGLE_SUB_TYPE_MODEM == nw_dev_info->dongle_sub_type)
            {
                /* structure assignment to minimize the dereference effort */
                modem_information = &nw_dev_info->device_info.usb_modem_info;

                modem_information->vendor_id = \
                       diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.vendor_id;
                modem_information->product_id = \
                       diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.product_id;

                for (count = USB_GSM_APN; count <= USB_GSM_DIAL_STRING; count++)
                {
                    config_type = diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.config.config_array[count].config_type;

                    if (config_type >= USB_GSM_APN && config_type <= USB_GSM_DIAL_STRING)
                    {
                        modem_information->config.config_array[config_type].config_type = config_type;

                        modem_information->config.config_array[config_type].config_length = \
                            diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.config.config_array[count].config_length;

                        memcpy(modem_information->config.config_array[config_type].config_string,
                               diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.config.config_array[count].config_string,
                               modem_information->config.config_array[config_type].config_length);
                    }
                }
            }
#ifdef ENABLE_CDC_ETHERNET_DIAGNOSTICS_SUPPORT
            else if(NW_DEVICE_DONGLE_SUB_TYPE_ETHERNET == nw_dev_info->dongle_sub_type)
            {
                /* structure assignment to minimize the dereference effort */
                modem_information = &nw_dev_info->device_info.usb_modem_info;

                modem_information->vendor_id = \
                       diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.vendor_id;
                modem_information->product_id = \
                       diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.product_id;
                for (count = USB_GSM_APN; count <= USB_GSM_DIAL_STRING; count++)
                {
                    config_type = diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.config.config_array[count].config_type;
                    if (config_type >= USB_GSM_APN && config_type <= USB_GSM_DIAL_STRING)
                    {
                        modem_information->config.config_array[config_type].config_type = config_type;
                        modem_information->config.config_array[config_type].config_length = \
                            diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.config.config_array[count].config_length;
                        memcpy(modem_information->config.config_array[config_type].config_string,
                               diagnostic_parameter.nw_device_info.device_info.dongle_modem_info.config.config_array[count].config_string,
                               modem_information->config.config_array[config_type].config_length);
                    }
                }
            }
#endif
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetNwDevInfo"));
    return status;
}

STATUS
    ENGAPIDiagnosticsGetBouquetName(_in_ USHORT bouquet_id, _out_ UBYTE* Bouquet_Name,_in_ UBYTE max_size)
    {
        STATUS              status          = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetBouquetName"));

       status = APIBouquetName(bouquet_id, Bouquet_Name, max_size);

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetBouquetName status=%d",status));

       return status;
    }


#ifdef ENABLE_VG_SESSION_SUPPORT

STATUS ENGAPIDiagnosticsVGVGetCallbackInfo(_in_out_ ULONG *vgv_info_str_len ,_out_ UBYTE* vgv_callback_info)
{
    STATUS              status          = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsVGVGetCallbackInfo"));
    if((vgv_callback_info != NULL)&&(vgv_info_str_len != NULL))
    {
         status = APIVGVDiagnosticGetData (vgv_info_str_len,vgv_callback_info,(ULONG)VGC_API_DIAG_INFO_EXTENDED_VERSION_PROPERTY_DATA);
    }
   EPGE_EXIT_DBG(("ENGAPIDiagnosticsVGVGetCallbackInfo status=%d",status));
   return status;
}

#endif



/*  Get the Callback related data. */
STATUS
    ENGAPIDiagnosticsGetCallbackInfo(_in_ CALLBACK_INFO callback_info_type, _out_ ULONG* callback_info)
    {
        STATUS                  status                  = ERROR;
        DIAGNOSTIC_PARAMETER    diagnostic_parameter    = {{0}};

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetCallbackInfo"));

        if (callback_info != NULL)
        {
            switch (callback_info_type)
            {
               case CB_INFO_TYPE_TIME:
               {
                    /* Get the callback time (will be given as UTC format) from CORE */
                    status = APIGetDiagnosticParameter(LAST_REPORTBACK_TIME, &diagnostic_parameter);

                    if (status == OK)
                    {
                        /* Convert the UTC time to time offset in seconds after 01-JAN-1970 */
                        APINdsTimeToAnsiTimeType (&diagnostic_parameter.last_reportback_time, callback_info);
                    }
                    break;
               }

               case CB_INFO_TYPE_STATUS:
               {
                    /* Get the Calback status */
                    status = APIGetDiagnosticParameter(LAST_REPORTBACK_STATUS, &diagnostic_parameter);

                    if (status == OK)
                    {
                        *callback_info = (ULONG)diagnostic_parameter.last_reportback_status;
                    }
                    break;
               }

               default:
                    EPGE_ERROR_DBG(("Unknown callback type = %d",callback_info_type));
                    break;
            }
        }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetCallbackInfo status=%d",status));
        return status;
    }

/* Extract the substring from the start_position till the length mentioned */
static void GetSubstring(_in_ UBYTE* ca_stb_id, _in_ USHORT start_position, _in_ USHORT length,_out_ UBYTE* substring)
{
    int indx = 0;

    for (indx = 0 ; indx < length ; indx++)
   {
      *(substring + indx) = *(ca_stb_id + start_position - 1);
      ca_stb_id++;
   }

   *(substring + indx) = '\0';
}

/* Retrieve the unique check digit based on Lunh's Algorithm for the string data */
static USHORT GetCheckDigitUsingLuhnAlgorithm(_in_ UBYTE* string_data)
{
    char char_data[CA_STB_MAX_DATA_LENGTH];
    USHORT hex_data[CA_STB_MAX_DATA_LENGTH];
    SHORT indx = 0;
    USHORT sum = 0,
           check_digit = 0,
           current_digit = 0,
           multilpier = VALUE_TWO;

    EPGE_ENTRY_DBG(("GetCheckDigitUsingLuhnAlgorithm"));

    /* Conver the character array datya to hex data before appying the Lunh's algorithm */
    for (indx = 0; indx < strlen((char *)string_data); indx++)
    {
        char_data[indx] = string_data[indx];
        hex_data[indx] = char_data[indx] - '0';
    }
    /* Lunhn's algorithm to retrieve the unique check digit */
    for(indx = (strlen((char *)string_data) - 1); indx >=0; indx--)
    {
         current_digit = hex_data[indx];
         current_digit = current_digit * multilpier;
         if(current_digit < DECIMAL_BASE_VALUE)
         {
            sum = sum + current_digit;
         }
         else
         {
             sum = sum + ((current_digit % DECIMAL_BASE_VALUE) + VALUE_ONE);
         }
         multilpier = ((multilpier == VALUE_ONE) ? VALUE_TWO : VALUE_ONE);
    }
    check_digit = ((DECIMAL_BASE_VALUE - (sum % DECIMAL_BASE_VALUE)) % DECIMAL_BASE_VALUE);

    EPGE_EXIT_DBG(("GetCheckDigitUsingLuhnAlgorithm check_digit=%d",check_digit));
    return check_digit;
}

/* Convert the HEX format string to Byte Array */
static void ConvertHexStringToByteArray(_in_ UBYTE *hex_string,_in_ USHORT hex_string_len,_out_ UBYTE *byte_array)
{
    USHORT byte_array_index = 0;
    USHORT hex_index = 0;
    USHORT temp_buff_index = 0;
    UBYTE  temp_buff[VALUE_TWO] = {0};
    USHORT byte_array_len = hex_string_len/VALUE_TWO;

    EPGE_ENTRY_DBG(("ConvertHexStringToByteArray"));

    if (hex_string != NULL && byte_array != NULL && hex_string_len != 0 && byte_array_len != 0)
    {
        for(byte_array_index = 0, hex_index =0;
            byte_array_index < byte_array_len && hex_index < hex_string_len;
            byte_array_index++)
        {
            temp_buff[0] = hex_string[hex_index++];
            temp_buff[1] = hex_string[hex_index++];

            for(temp_buff_index = 0; temp_buff_index < 2; temp_buff_index++)
            {
                /* only 0 to 9, a to f and A to F need to be considered since input is hex string */
                if ('0' <= temp_buff[temp_buff_index] && temp_buff[temp_buff_index] <= '9')
                    temp_buff[temp_buff_index] = temp_buff[temp_buff_index] - '0';
                else if('A' <= temp_buff[temp_buff_index] && temp_buff[temp_buff_index] <= 'F')
                    temp_buff[temp_buff_index] = temp_buff[temp_buff_index] - ('A' - DECIMAL_BASE_VALUE);
                else if('a' <= temp_buff[temp_buff_index] && temp_buff[temp_buff_index] <= 'f')
                    temp_buff[temp_buff_index] = temp_buff[temp_buff_index] - ('a' - DECIMAL_BASE_VALUE);
                else
                    temp_buff[temp_buff_index] = 0;
            }

            byte_array[byte_array_index] = temp_buff[0]*HEX_BASE_VALUE + temp_buff[1];
        }
    }
    EPGE_EXIT_DBG(("ConvertHexStringToByteArray"));
}

/* Modify the STB ID with prefixing the original STB Id with prefix value
 * as mentioned in Client config and appending with the Unique check digit
 * Eg: Ca STB Id : 6553525512408653
 *   After applying logic for Substring(2552124086) and Prefix(12111) : 121112551240865
 *   Unique check digit apended makes the ca stb id: 1211125512408657
 */

static STATUS
    UpdateCaStbIdWithPrefix(_in_ CA_STB_IDENTITY ca_stb_identity,_in_ UBYTE* prefix, _out_ UBYTE* ca_stb_id)
    {

        STATUS status  = ERROR;
        UBYTE  sub_string[CA_STB_MAX_DATA_LENGTH] = {0},
               stb_id_string[CA_STB_MAX_DATA_LENGTH] = {0};
        USHORT loop_index = 0,
               hexnum = 0,
               start_position = 0,
               end_position = 0;

        EPGE_ENTRY_DBG(("UpdateCaStbIdWithPrefix"));

        /* convert the byte array to String */
        while (loop_index < ca_stb_identity.numOfDigits)
        {
            stb_id_string[loop_index] = ((ca_stb_identity.CA_STB_ID[(loop_index / 2)] & 0xF0) >> 4 )+ '0';
            loop_index++;
            if (loop_index == ca_stb_identity.numOfDigits)
            {
                break;
            }

            stb_id_string[loop_index] = (ca_stb_identity.CA_STB_ID[(loop_index/2)] & 0x0F) + '0';
            loop_index++;
            if (loop_index == ca_stb_identity.numOfDigits)
            {
                break;
            }
        }
        stb_id_string[loop_index] = '\0';

        /* Ignore the first 'n' digits in the string and use the prefix value instead */
        start_position = strlen((char *)prefix) + 1;
        end_position = strlen((char *)stb_id_string) - start_position;

        GetSubstring(stb_id_string,start_position,end_position,sub_string);
        memset(stb_id_string, 0, CA_STB_MAX_DATA_LENGTH);

        snprintf((char *)stb_id_string, CA_STB_MAX_DATA_LENGTH, "%s%s", prefix,sub_string);
        memset(sub_string, 0, CA_STB_MAX_DATA_LENGTH);

        /* Using the Lunh's algortithm retrieve the unique check digit and append it to the Stb Id string */
        hexnum = GetCheckDigitUsingLuhnAlgorithm(stb_id_string);
        snprintf((char *) sub_string, sizeof(sub_string), "%s%u", stb_id_string,hexnum);

        /* convert the string to byte array */
        ConvertHexStringToByteArray(sub_string, strlen((char *)sub_string), ca_stb_id);
        status = OK;

        EPGE_EXIT_DBG(("UpdateCaStbIdWithPrefix status=%d",status));
        return status;
    }

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetCaStbId                             */
/*                                                                       */
/* Description:  Gets the CA_STB_ID (Descriptor 0x53) from CASM.         */
/*                                                                       */
/* Returns:                                                              */
/*  OK       If successful                                               */
/*  ERROR    otherwise.                                                  */
/*                                                                       */
/* Parameters:                                                           */
/*  UBYTE*  OUT   caStbId                                                */
/*  ULONG*  OUT   num_valid_bytes                                        */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetCaStbId(_out_ UBYTE* ca_stb_id, _out_ ULONG* num_valid_bytes)
    {
        STATUS  status  = ERROR;
        CA_STB_IDENTITY ca_stb_identity = {{0}};
        UBYTE stb_id_prefix[CA_STB_MAX_DATA_LENGTH];

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetCaStbId"));
        if( (ca_stb_id != NULL) && (num_valid_bytes != NULL) )
        {
            if ( APICaGetCaSTBID(&ca_stb_identity) == GCA_OK)
            {
                /* Each byte contains 2 hexadecimal digits */
                if( !(ca_stb_identity.numOfDigits % 2) )
                {
                    *num_valid_bytes = (ULONG)(ca_stb_identity.numOfDigits)/2;
                }
                else
                {
                    *num_valid_bytes = (((ULONG)ca_stb_identity.numOfDigits)/2)+1;
                }

                status = CLIENT_GetSTBIdPrefixValue(stb_id_prefix);
                if(status == OK)
                {
                    status = UpdateCaStbIdWithPrefix(ca_stb_identity, stb_id_prefix,ca_stb_id);
                }
                else
                {
                    /* Copy CA_STB_ID into byte array to be returned to Native layer */
                    memcpy(ca_stb_id, ca_stb_identity.CA_STB_ID, (size_t)*num_valid_bytes);
                    status = OK;
                }
                EPGE_DBG(("NOTICE:CA_STB_ID: %s",ca_stb_id));
            }
        }
        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetCaStbId status=%d",status));
        return status;
    }

STATUS
    ENGAPIDiagnosticsGetCaChipId(_out_ UBYTE* ca_chip_id,_out_ ULONG* number_of_valid_bytes)
    {
        STATUS  status  = ERROR;
        CA_STB_IDENTITY_EX ca_stb_identity_ex = {{0}};
        BOOLEAN checkdigit_used = FALSE;

        EPGE_ENTRY_DBG(("\n ENGAPIDiagnosticsGetCaChipId"));

        if( (ca_chip_id != NULL) && (number_of_valid_bytes != NULL))
        {
#ifndef ENABLE_ANDROID_SUPPORT
            if ( APICaGetCaSTBIDEx(&ca_stb_identity_ex) == GCA_OK)
            {
                /* Each byte contains 2 hexadecimal digits */
                if( !(ca_stb_identity_ex.num_chip_digits % 2) )
                {
                    *number_of_valid_bytes = (ULONG)(ca_stb_identity_ex.num_chip_digits)/2;
                }
                else
                {
                    *number_of_valid_bytes = (((ULONG)ca_stb_identity_ex.num_chip_digits)/2)+1;
                }

                checkdigit_used = CLIENT_GetChipCheckDigitIsEnabled();
                if(checkdigit_used)
                {
                    /*Adding Check Digit*/
                    ca_chip_id[*number_of_valid_bytes] = ca_stb_identity_ex.chip_checkdigit;
                    *number_of_valid_bytes = *number_of_valid_bytes + 1;
                }

                /* Copy CA_STB_ID into byte array to be returned to Native layer */
                memcpy(ca_chip_id, ca_stb_identity_ex.ca_chip_id, (size_t)*number_of_valid_bytes);
                EPGE_DBG(("\n ca_chip_id: %s",ca_chip_id));
                EPGE_DBG(("\n num_chip_id_digits:%d",ca_stb_identity_ex.num_chip_digits));
                status = OK;
            }
#else
			/* Following code is added as temporary workaround because the driver is not yet supporing to fetch chip ID*/
			strcpy_s((char*)ca_chip_id, ANDROID_PLATFORM_TEMP_ID_MAX_LENGTH, ANDROID_PLATFORM_TEMP_ID);
			*number_of_valid_bytes = ANDROID_PLATFORM_TEMP_ID_LENGTH;
			status = OK;
#endif
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetCaChipId: Invalid Parameter"));
        }


        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetCaChipId status=%d",status));
        return status;
    }

STATUS
    ENGAPIDiagnosticsGetNumberOfTSinTable(
        _in_ SUB_TABLE_TYPE table_type, _out_ USHORT* number_of_ts)
    {
        STATUS                  status                  = ERROR;
        DIAGNOSTIC_PARAMETER    diagnostic_parameter    = {{0}};

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetNumberOfTSinTable"));


            switch (table_type)
            {
               case SUB_TABLE_TYPE_NIT:
               {
                    /* Get the numbner of TS present in NIT  from CORE */
                    status = APIGetDiagnosticParameter(DVBSI_NO_OF_TS_IN_NIT, &diagnostic_parameter);
                    if (status == OK)
                    {
                       *number_of_ts = (USHORT)diagnostic_parameter.dvbsi_no_of_ts_in_nit;
                    }
               }
               break;

               case SUB_TABLE_TYPE_BAT:
               {
                    /*  Get the numbner of TS present in BAT  from CORE*/
                    status = APIGetDiagnosticParameter(DVBSI_NO_OF_TS_IN_BAT, &diagnostic_parameter);

                     if (status == OK)
                    {
                       *number_of_ts = (USHORT)diagnostic_parameter.dvbsi_no_of_ts_in_bat;
                    }
               }
               break;

               default:
                    EPGE_ERROR_DBG(("Unknown Table type = %d",table_type));
                    break;
            }

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetNumberOfTSinTable status=%d",status));
        return status;
    }


STATUS
    ENGAPIDiagnosticsGetTableVersion(_in_ SUB_TABLE_TYPE table_type, LOCATOR *evt_loc, _out_ UBYTE* version_number)
{
    TABLE_PARAMS table_params   = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetTableVersion"));

    switch(table_type)
    {
        case SUB_TABLE_TYPE_NIT:
            {
                /*  Gets the broadcaster's network_id.*/
                status = ENGAPIStorageGetNetworkId(&(table_params.network_id));
                if(status == OK)
                {
                    /*  Gets the broadcaster NIT table version.*/
                status = APIGetTableVersion(NIT, &table_params, version_number, XCONNECTION_INVALID);
                }
            }
            break;

        case SUB_TABLE_TYPE_BAT:
            {
                /*  Get the current bouquet id */
                status = VIDEOGUARD_GetBouquetID(&(table_params.bouquet_id));
                if(status == OK)
                {
                    /*  Gets the BAT table version.*/
                    status = APIGetTableVersion(BAT, &table_params, version_number, XCONNECTION_INVALID);
                }
            }
            break;

        default:
            /*  Given table type's version retreival isnot supported.*/
            EPGE_ERROR_DBG(("Unknown table type = %d", table_type));
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetTableVersion status = %d",status));
    return status;
}


STATUS
    ENGAPIDiagnosticsGetModemDiagnosticsInfo(_in_ USHORT diag_info_type, _out_ MODEM_DIAGNOSTICS_INFO* diag_info)
{
    STATUS                  status                  = ERROR;
    DIAGNOSTIC_PARAMETER    diagnostic_parameter    = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetModemDiagnosticsInfo"));

    if (diag_info != NULL)
    {
        /* Get the Modem diagnostics information */
        status = APIGetDiagnosticParameter((DIAGNOSTIC_TYPE)diag_info_type, &diagnostic_parameter);
    }
    if(status == OK)
    {
         switch(diag_info_type)
        {
            case DOCSIS_DS_CHANNEL_FREQ:
            case DOCSIS_US_CHANNEL_FREQ:
            {
                diag_info->diag_info_long = diagnostic_parameter.cable_ts_frequency;
            }
            break;

            case DOCSIS_DS_SYMBOL_RATE:
            case DOCSIS_US_SYMBOL_RATE:
            {
                diag_info->diag_info_long = diagnostic_parameter.cable_symbol_rate;
            }
            break;

            case DOCSIS_DS_QAM_MODE:
            {
                diag_info->diag_info_int    = (USHORT)diagnostic_parameter.cable_qam_modulation_mode;
            }
            break;

            case DOCSIS_DS_SNR:
            {
                diag_info->diag_info_int    = (USHORT)diagnostic_parameter.power_DBMv;
            }
            break;

            case DOCSIS_DS_SIGNAL_LOCK:
            {
                diag_info->diag_info_int    = (USHORT)diagnostic_parameter.lock_status;
            }
            break;

            case DOCSIS_DS_PACKET_SYNC:
            {
                diag_info->diag_info_int    = (USHORT)diagnostic_parameter.lock_status;
            }
            break;

            case DOCSIS_US_TX_POWER:
            {
                diag_info->diag_info_int    = (USHORT)diagnostic_parameter.power_DBMv;
            }
            break;

            case DOCSIS_US_MODULATION_PROFILE:
            {
                diag_info->diag_info_long   = diagnostic_parameter.cable_modulation_profile;
            }
            break;

            case DOCSIS_US_UCID:
            {
                diag_info->diag_info_long   = diagnostic_parameter.ucid;
            }
            break;
            default:
                EPGE_ERROR_DBG(("Unknown Modem Diagnostics type "));
            status = ERROR;
            break;
        }

    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetModemDiagnosticsInfo status=%d",status));
    return status;
}

STATUS
    ENGAPIDiagnosticsGetSTBProperty(_in_ int stb_property,_out_ UBYTE *data,_out_ ULONG *length)
    {
        USHORT max_length = MAX_STB_PROP_DATA_LENGTH;
        STATUS status= ERROR;

        if((data!=NULL) && (length!=NULL))
        {
            status = APIGetSTBProperty((ULONG)stb_property, max_length, data,length);
            if(status!=OK)
            {
                EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetSTBProperty:Failed to get STB property: Ret status[%d]stb_property[%d],max_length[%d],length[%d],data[%s]",status,stb_property,max_length,length,data));
                status= ERROR;
            }
        }
        return status;
    }

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
STATUS
    ENGAPIDiagnosticsGetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
    {
        STATUS                  status      = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetDUDiagnostics"));

#ifdef FEATURE_TRANSIENT_DU_TARGETING
    {
        extern NVRAM_DU_DIAGNOSTICS     g_du_diag;
        memcpy(nvram_du_diag, &g_du_diag, sizeof(NVRAM_DU_DIAGNOSTICS));
         status = OK;
    }
#else
        status = STORAGE_GetDUDiagnostics(nvram_du_diag);
#endif
        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetDUDiagnostics"));

        return status;
    }
#endif

#ifdef FEATURE_HDSUPPORT
STATUS
    ENGAPIDiagnosticsGetEDIDDiagnostics(_out_ DIAGNOSTIC_PARAMETER* diagnostic_parameter)
    {
        STATUS                  status      = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetEDIDDiagnostics"));

     status = APIGetDiagnosticParameter(EEDID_DIAGNOSTICS, diagnostic_parameter);

        EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetEDIDDiagnostics"));

        return status;
    }
#endif

#ifdef FEATURE_HDMI_CEC_SUPPORT
STATUS
    ENGAPIGetHDMICECDiagInfo(_out_ HDMI_CEC_DIAGS *p_diag_info)
    {
        STATUS status = ERROR;
        DIAGNOSTIC_PARAMETER diagnostic_parameter = {{0}};

        EPGE_ENTRY_DBG(("ENGAPIGetHDMICECDiagInfo"));

        if (p_diag_info != NULL)
        {
            status = APIGetDiagnosticParameter(HDMI_CEC_DIAGNOSTICS,
                &diagnostic_parameter);
            if (status == OK)
            {
                p_diag_info->cec_opcode =
                    diagnostic_parameter.hdmi_cec_diags.cec_opcode;
                p_diag_info->cec_write_error_status =
                    diagnostic_parameter.hdmi_cec_diags
                        .cec_write_error_status;
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIGetHDMICECDiagInfo: APIGetDiagnosticParameter failed status=%d", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIGetHDMICECDiagInfo: NULL p_diag_info"));
        }

        EPGE_EXIT_DBG(("ENGAPIGetHDMICECDiagInfo"));

        return status;
    }
#endif /* FEATURE_HDMI_CEC_SUPPORT */

#ifdef ENABLE_FP_MONITORING
STATUS ENGAPIDiagnosticsGetFPMonitorDiagInfo(_out_ FP_MONITOR_DIAGNOSTICS_INFO *p_diag_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetFPMonitorDiagInfo"));

    if (p_diag_info != NULL)
    {
        status = ENGAPIFPMonitorGetDiagnosticsInfo(p_diag_info);
        EPGE_DBG(("ENGAPIDiagnosticsGetFPMonitorDiagInfo: status=%d", status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetFPMonitorDiagInfo: NULL p_diag_info"));
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetFPMonitorDiagInfo"));

    return status;
}
#endif /* ENABLE_FP_MONITORING */

STATUS ENGAPIDiagnosticsGetABRStreamingDiagnostics(_out_ CORE_ABR_DIAGNOSTIC_INFO *abr_diagnostics)
{
    UBYTE reserved = 0;
    STATUS status = ERROR;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XCONNECTION xconnection = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetABRStreamingDiagnostics"));

    if(abr_diagnostics != NULL)
    {

    status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
    EPGE_DBG(("ENGAPIDiagnosticsGetABRStreamingDiagnostics:ENGAPIStreamStateGetCurrentDecoderInfo:"
        "status[%d],xconnection[%ld],stream_type[%d]",status, xconnection, stream_type));

        if(status == OK)
        {
            status = APIGetABRDiagnosticParameter(xconnection, (void *)abr_diagnostics, reserved);
            EPGE_DBG(("ENGAPIDiagnosticsGetABRStreamingDiagnostics:APIGetABRDiagnosticParameter:status[%d]",status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetABRStreamingDiagnostics:ERROR:"
                "ENGAPIStreamStateGetCurrentDecoderInfo:status[%d] ",status));
        }
    }
    EPGE_DBG(("ENGAPIDiagnosticsGetABRStreamingDiagnostics::status[%d],",status));
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetABRStreamingDiagnostics"));
    return status;
}

#ifdef FEATURE_DRM_SUPPORT

STATUS ENGAPIDiagnosticsGetDRMDiagnostics( _out_ CADRM_DIAGNOSTIC_PARAMETER* diagnostic )
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetDRMDiagnostics"));

    if ( diagnostic != NULL)
    {
            status = APICaDrmGetDiagnosticParam( CADRM_DIAGNOSTIC_TYPE_SAC_STATUS, diagnostic);
            EPGE_DBG(("ENGAPIDiagnosticsGetABRStreamingDiagnostics: "
                "APICaDrmGetDiagnosticParam: status = %u, sac_error_type = %u",status, diagnostic->sgw_sac_info->sac_error_type));
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetDRMDiagnostics::status[%d],",status));
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetDRMDiagnostics"));
    return status;
}

STATUS ENGAPIDiagnosticsGetDRMDeviceID(_out_ UBYTE* device_id)
{
    STATUS status = ERROR;
    USHORT device_id_len = VGDRM_DEVICE_ID_LENGTH;

    if (GCA_OK == APIDRMGetDRMDeviceId(device_id, &device_id_len))
    {
        status = OK;
        EPGE_DBG(("Device ID Length: %d", device_id_len));
        EPGE_DBG(("Device ID %s ", device_id));
    }
    EPGE_DBG(("ENGAPIDiagnosticsGetDRMDeviceID status=%d",status));

    return status;
}

STATUS ENGAPIDiagnosticsGetDRMDomainId(_out_ UBYTE *domain_id, _in_out_ USHORT *domain_id_len)
{
    STATUS status = ERROR;

    if (GCA_OK == APIDRMGetDomainId(domain_id, domain_id_len))
    {
        status = OK;
        EPGE_DBG(("Domain ID Len: %d", *domain_id_len));
    }
    EPGE_DBG(("ENGAPIDiagnosticsGetDomainId status=%d",status));

    return status;
}


STATUS ENGAPIDiagnosticsGetDRMActivationStatus(_out_ int* activation_status)
{
    STATUS status = ERROR;

    if (GCA_OK == APIDRMGetActivationStatus(activation_status))
    {
        status = OK;
        EPGE_DBG(("Activation status: %d", *activation_status));
    }
    EPGE_DBG(("ENGAPIDiagnosticsGetDRMDeviceID status=%d",status));

    return status;
}

STATUS ENGAPIDiagnosticsGetDRMReceptionData(_out_ unsigned int* reception_type, _out_ unsigned int* reception_timedate)
{
    STATUS status = ERROR;

    if (GCA_OK == APIDRMGetReceptionData(reception_type, reception_timedate))
    {
        status = OK;
        EPGE_DBG(("Reception type: %d Reception TimeDate : 0x%x", *reception_type, *reception_timedate));
    }
    EPGE_DBG(("ENGAPIDiagnosticsGetDRMReceptionData status=%d",status));

    return status;
}

#endif /* FEATURE_DRM_SUPPORT */

#ifdef FEATURE_DEBUG_DIAGNOSTICS
STATUS ENGAPIDiagnosticsGetFeatureDiagnosticInfo(_in_ ULONG feature_id,
                            _in_out_ UBYTE * diaginfo_buffer, _in_ USHORT buffer_size)
{
    STATUS status = ERROR;

    if (diaginfo_buffer != NULL)
    {
        switch(feature_id)
        {
#ifdef FEATURE_RICH_METADATA
            case DIAG_FEATURE_ID_THUMBNAIL:
                status = ENGAPIMDMGetDiagnosticInfo(feature_id, diaginfo_buffer, buffer_size);
                break;
#endif /* FEATURE_RICH_METADATA */
            case DIAG_FEATURE_ID_CAL:
                status = APIGetFeatureDiagnosticsInfo(FEATURE_ID_CAL, buffer_size, diaginfo_buffer);
                break;
            case DIAG_FEATURE_ID_HTTP:
                status = APIGetFeatureDiagnosticsInfo(FEATURE_ID_HTTP, buffer_size, diaginfo_buffer);
                break;
            case DIAG_FEATURE_ID_MEDIA_CONN_INFO:
                status = APIGetFeatureDiagnosticsInfo(FEATURE_ID_MEDIA_CONN_INFO, buffer_size, diaginfo_buffer);
                break;
            case DIAG_FEATURE_ID_HYBRID_INFO:
                status = APIGetFeatureDiagnosticsInfo(FEATURE_ID_HYBRID_INFO, buffer_size, diaginfo_buffer);
                break;
            case DIAG_FEATURE_ID_EIT_INFO:
                status = APIGetFeatureDiagnosticsInfo(FEATURE_ID_EIT_INFO, buffer_size, diaginfo_buffer);
                break;
            case DIAG_FEATURE_ID_DSMCC:
                status = APIGetFeatureDiagnosticsInfo(FEATURE_ID_DSMCC, buffer_size, diaginfo_buffer);
                break;
#ifdef FEATURE_IP_SUPPORT
            case DIAG_FEATURE_ID_IFACE_STATISTICS:
                status = APIGetFeatureDiagnosticsInfo(FEATURE_ID_IFACE_STATISTICS, buffer_size, diaginfo_buffer);
                break;
#endif /* FEATURE_IP_SUPPORT */
            case DIAG_FEATURE_ID_AMS:
                status = APIGetFeatureDiagnosticsInfo(FEATURE_ID_AMS, buffer_size, diaginfo_buffer);
                break;
            case DIAG_FEATURE_ID_AV_OUTPUT:
                status = APIGetFeatureDiagnosticsInfo(FEATURE_ID_AV_OUTPUT, buffer_size, diaginfo_buffer);
                break;

            case DIAG_FEATURE_ID_SERVICE_TUNE_INFO:
                status = ENGAPITransportStreamGetServiceTuneDiagnosticsInfo(buffer_size, diaginfo_buffer);
                break;
#ifdef STB_PVR
            case DIAG_FEATURE_ID_DISK:
                status = XTVCONTROL_GetFeatureDiagnosticsInfo(DIAGNOSTIC_FEATURE_DISK_INFO, diaginfo_buffer, buffer_size);
                break;
            case DIAG_FEATURE_ID_CATALOG:
                status = XTVCONTROL_GetFeatureDiagnosticsInfo(DIAGNOSTIC_FEATURE_BOOKING_INFO, diaginfo_buffer, buffer_size);
                break;
            case DIAG_FEATURE_ID_SIGNUP_INFO:
                status = XTVCONTROL_GetFeatureDiagnosticsInfo(DIAGNOSTIC_FEATURE_SIGNUP_INFO, diaginfo_buffer, buffer_size);
                break;
            case DIAG_FEATURE_ID_SUPPRESSION_DB:
                status = XTVCONTROL_GetFeatureDiagnosticsInfo(DIAGNOSTIC_FEATURE_SUPPRESS_INFO, diaginfo_buffer, buffer_size);
                break;
#endif /* STB_PVR */
#ifdef FEATURE_APPSTORE
            case DIAG_FEATURE_ID_APPSTORE_INFO:
                status = AppCatalog_GetDiagnosticsInfo(diaginfo_buffer, buffer_size);
                break;
#endif /* FEATURE_APPSTORE */
#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
            case DIAG_FEATURE_ID_MHSI_INFO:
               status = MHSI_CC_Get_Diagnostic_info(0x1,diaginfo_buffer, buffer_size);
               break;
#endif
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
            case DIAG_FEATURE_ID_CHANNEL_SUBSCRIPTION:
               status =  CASERVICEMAPPING_GetDiagnosticInfo(diaginfo_buffer, buffer_size);
               break;
#endif
            case DIAG_FEATURE_ID_FALLBACK_TS_SCAN:
               status = TRANSPORTSTREAM_GetDiagInfoForTSScan(diaginfo_buffer, buffer_size);
               break;

            default:
                EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetFeatureDiagnosticInfo Invalid featureID [%d]",feature_id));
                break;
        }
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetFeatureDiagnosticInfo::status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetFeatureDiagnosticInfo"));
    return status;
}
#endif

STATUS ENGAPIDiagnosticsGetMhsiDiagnosticInfo(_out_ UBYTE   *diaginfo_buffer,
                                              _in_ USHORT   buffer_size)
{
    STATUS status = ERROR;

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
    USHORT  buffer_filled = 0;

    if ((NULL != diaginfo_buffer) && (buffer_size > 0))
    {
        status = MHSI_API_GetDiagnosticsInfo(diaginfo_buffer, buffer_size);

        /* Fill Service logo collection details */
        APIStrLen(diaginfo_buffer, &buffer_filled);
        if (buffer_filled < buffer_size)
        {
            (void)APIMDMGetDiagnosticsPosterAcquitionInfo((diaginfo_buffer + (buffer_filled - 1)), /* -1 is for ingore NULL */
                                            (buffer_size - buffer_filled));
        }
    }
#endif /* FEATURE_MHSI_DIAGNOSTICS_INFO */
    return status;
}

#ifdef FEATURE_PERSIST_CRITICAL_ERROR
STATUS ENGAPIDiagnosticsGetCriticalError (_out_ UBYTE*** critical_error, _out_ USHORT* count)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetCriticalError"));

    if(critical_error != NULL && count != NULL)
    {
          status = DiagErrorLogging_GetCriticalError(critical_error, count);
           EPGE_DBG(("ENGAPIDiagnosticsGetCriticalError: STORAGE_GetCriticalError return count =%d status = %d",
                *count, status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetCriticalError: Invalid Input"));
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetCriticalError"));

    return status;
}

STATUS ENGAPIDiagnosticsGetNumCriticalErrors(_out_ USHORT* num)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetNumCriticalErrors"));

    if(num != NULL)
    {
#ifdef MAX_CRITICAL_ERRORS
        status = DiagErrorLogging_GetNumErrors(num);
#endif
    }

      EPGE_DBG(("ENGAPIDiagnosticsGetNumCriticalErrors: num=%d, status = %d", num, status));
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetNumCriticalErrors"));
    return status;
}

#endif /*FEATURE_PERSIST_CRITICAL_ERROR */

#ifdef FEATURE_SWM_SUPPORT
STATUS ENGAPIDiagnosticsGetSwmDiagnostics(_out_ DIAGNOSTICS_SWM *swm_info)
{
    STATUS status = ERROR;
    FTM_SYSTEM_INFO ftm_info = {0};
    FTM_CONNECTION_STATUS ftm_connection_status = FTM_IS_DISCONNECTED;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetSwmDiagnostics"));

    if (NULL == swm_info)
    {
        EPGE_DBG(("ENGAPIDiagnosticsGetSwmDiagnostics: NULL parameter"));
        return ERROR;
    }

    if (FTM_STATUS_OK == APIFTMGetConnectionStatus(&ftm_connection_status))
    {
        swm_info->detected = (USHORT)ftm_connection_status;

        if ((ftm_connection_status == FTM_IS_CONNECTED) &&
            (FTM_STATUS_OK == APIFTMGetAvailable(&ftm_info)))
        {
            if (BANK1 == ftm_info.bank_in_use)
            {
                swm_info->firmware_version = ftm_info.bank_1_version;
            }
            else
            {
                swm_info->firmware_version = ftm_info.bank_2_version;
            }
            status = OK;
        }
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetSwmDiagnostics: status = %d, detected = %d, firmware_version = %u",
        status, swm_info->detected,swm_info->firmware_version));
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetSwmDiagnostics"));

    return status;
}

STATUS ENGAPIDiagnosticsGetSWMTunerInfo(_in_ DEVICE_NO tuner_id,
    _out_ SWM_TUNER_STATE_INFO *tuner_state_info)
{
    STATUS status = ERROR;
    FTM_TUNER_STATE_INFO tuner_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetSWMTunerInfo"));

    if (NULL == tuner_state_info || tuner_id > EPGE_MAX_NUM_TUNERS)
    {
        EPGE_DBG(("ENGAPIDiagnosticsGetSWMTunerInfo: BAD parameter"));
        return ERROR;
    }
    if (FTM_STATUS_OK == APIFTMGetTunerStateInformation(tuner_id, &tuner_info))
    {
        tuner_state_info->tuner_state = tuner_info.tuner_state;
        /* Convert frequency to MHz units */
        tuner_state_info->channel_frequency = tuner_info.channel_frequency/MEGA_HERTZ;
        status = MapSwmTunerStateToAppTunerState(&(tuner_state_info->tuner_state));
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetSWMTunerInfo: status = %d, tuner_id = %u, tuner_state = %u, channel_frequency = %u",
        status, tuner_id, tuner_state_info->tuner_state, tuner_state_info->channel_frequency));
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetSWMTunerInfo"));

    return status;
}
#endif /* FEATURE_SWM_SUPPORT */
#ifdef FEATURE_MEDIA_GATEWAY

 STATUS ENGAPIDiagnosticsGetMediaGatewayDiagnostics(_out_ MEDIAGATEWAY_DIAG_INFO *mgw_diag_info)
 {
    STATUS status = ERROR;
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {0};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetMediaGatewayDiagnostics"));

    if (mgw_diag_info == NULL)
    {
      EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetMediaGatewayDiagnostics"));
      return status;
    }

    status = APIGetDiagnosticParameter(MGW_STB_SERVER_HOSTING_STATUS, &diagnostic_parameter);
    if (status == OK)
    {
        mgw_diag_info->hosting_status = diagnostic_parameter.mgw_server_hosting_status;
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetMediaGatewayDiagnostics: status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetMediaGatewayDiagnostics"));
    return status;

 }

STATUS ENGAPIDiagnosticsGetNumConnectedClient(_in_ USHORT type,_out_ USHORT *number_connected_client)
 {
    STATUS status = ERROR;

    DIAGNOSTIC_PARAMETER diagnostic_parameter = {0};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetNumConnectedClient"));

    if (number_connected_client== NULL)
    {
      EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetNumConnectedClient %d",status));
      return status;
    }
    diagnostic_parameter.diag_remote_client.type = type;
    diagnostic_parameter.diag_remote_client.num_client_connected = number_connected_client;
    diagnostic_parameter.diag_remote_client.remote_client_info = NULL;

    status = APIGetDiagnosticParameter(GW_NUM_CLIENT_CONNECTED, &diagnostic_parameter);
    if (status == OK)
    {
        EPGE_DBG((" ENGAPIDiagnosticsGetNumConnectedClient : Number of client connected %d ",*number_connected_client));
    }

    EPGE_DBG(("ENGAPIDiagnosticsGetNumConnectedClient status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetNumConnectedClient"));
    return status;

 }
STATUS ENGAPIDiagnosticsGetConnectedClientList(_in_ USHORT type,_in_out_ USHORT *number_connected_client,_out_ REMOTE_CLIENT_INFO * gw_remote_client_info)
 {
    STATUS status = ERROR;

    DIAGNOSTIC_PARAMETER diagnostic_parameter = {0};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetConnectedClientList"));

    if ((number_connected_client== NULL) || (gw_remote_client_info== NULL))
    {
      EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetConnectedClientList : parameter  is NULL : exiting  gw_remote_client_info %x number_connected_client %x",gw_remote_client_info,number_connected_client));
      return status;
    }

    diagnostic_parameter.diag_remote_client.type = type;
    diagnostic_parameter.diag_remote_client.num_client_connected = number_connected_client;
    diagnostic_parameter.diag_remote_client.remote_client_info = gw_remote_client_info;

    status = APIGetDiagnosticParameter(GW_REMOTE_CLIENT_INFO, &diagnostic_parameter);

    EPGE_DBG(("ENGAPIDiagnosticsGetConnectedClientList: status = %d", status));

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetConnectedClientList"));
    return status;
}


STATUS ENGAPIDiagnosticsGetMGWClientLocator(_in_ UBYTE *dev_name,_out_ LOCATOR *locat)
{
    STATUS status = ERROR;
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {0};
    REMOTE_CLIENT_INFO gw_remote_client_info;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetMGWClientLocator"));

    if ((dev_name== NULL) || (locat== NULL))
    {
      EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetMGWClientLocator : parameter is NULL : exiting  dev_name %x locat %x",dev_name,locat));
      return status;
    }

    diagnostic_parameter.diag_remote_client.remote_client_info = &gw_remote_client_info;
    strcpy( diagnostic_parameter.diag_remote_client.remote_client_info->dev_name, dev_name);

    status = APIGetDiagnosticParameter(GW_REMOTE_CLIENT_LOCATOR_INFO, &diagnostic_parameter);

    EPGE_DBG(("ENGAPIDiagnosticsGetMGWClientLocator: status = %d", status));

    *locat = diagnostic_parameter.remote_client_locator_info;

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetMGWClientLocator"));
    return status;
}

#endif /*FEATURE_MEDIA_GATEWAY*/


STATUS ENGAPIDiagnosticsGetFrontEndSourceType(_in_ SOURCE_CONNECTION_TYPE source_connection_type ,_out_ ULONG *front_end_source)
{
    STATUS status = ERROR;

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
    DIAGNOSTIC_PARAMETER diagnostic_parameter = {0};

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetFrontEndSourceType"));
    if(front_end_source != NULL)
    {
        switch(source_connection_type)
        {
            case SOURCE_CONNECTION_TYPE_SI:
                    status = APIGetDiagnosticParameter(ACTIVE_SOURCE_CONNECTION_TYPE_SI,&diagnostic_parameter);
                    break;
            case SOURCE_CONNECTION_TYPE_HYBRID_SERVICE:
                    status = APIGetDiagnosticParameter(ACTIVE_SOURCE_CONNECTION_TYPE_HYBRID_SERVICE,&diagnostic_parameter);
                    break;
            default:
                    EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetFrontEndSourceType Invalid media conn type"));
                    break;
        }
        if(OK != status)
        {
            EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetFrontEndSourceType is failed"));
        }
        else
        {
            *front_end_source = diagnostic_parameter.front_end_source;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetFrontEndSourceType"));
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

    return status;
}

#ifdef FEATURE_NETFLIX_APP
/* This check is added since not all projects have enabled SafeC Library */
/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetNetflixDiagnostics
 *
 *  Description : Get the Netflix App Diagnostics info
 *
 *  Parameters  : _out_ netflix_info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetNetflixDiagnostics(_out_ DIAGNOSTICS_NETFLIX *netflix_info)
{
    STATUS status = NOT_OK;
    STATUS ret_status = ERROR;
    ULONG esn_length = 0;
    ULONG version_length = 0;
    errno_t err_status = EINVAL;
    UBYTE esn_no[ENG_MAX_NETFLIX_ESN_LENGTH];
    UBYTE netflix_sw_ver[ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH];

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics"));

    if((NULL != netflix_info) && (NULL != netflix_info->esn_number) &&
       (NULL != netflix_info->netflix_version))
    {
        err_status = memset_s((void *)esn_no, (rsize_t)ENG_MAX_NETFLIX_ESN_LENGTH, 0, (rsize_t)ENG_MAX_NETFLIX_ESN_LENGTH);

        if(EOK == err_status)
        {
            status = ENGAPINFXUTIL_GetESNLength(&esn_length);
            EPGE_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Get ESN Length status = %d esn length = %lu",
                       status, esn_length));

            if((OK == status) && (0 < esn_length) && (ENG_MAX_NETFLIX_ESN_LENGTH >= esn_length))
            {
                status = ENGAPINFXUTIL_GetESN(esn_no, esn_length);

                if(OK == status)
                {
                    err_status = memcpy_s((void *)netflix_info->esn_number,
                                          (rsize_t)ENG_MAX_NETFLIX_ESN_LENGTH,
                                          (const void*)esn_no, (rsize_t)esn_length);

                    if(EOK == err_status)
                    {
                        netflix_info->esn_number[esn_length] = '\0';
                        EPGE_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Got ESN = %s", netflix_info->esn_number));

                        err_status = memset_s((void *)netflix_sw_ver,
                                              (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH,
                                              0,
                                              (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH);

                        if(EOK == err_status)
                        {
                            status = ENGAPINFXUTIL_GetNetflixSWVersion(netflix_sw_ver);

                            if(OK == status)
                            {
                                version_length = strlen((char *)netflix_sw_ver);

                                if((0 < version_length) && (ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH > version_length))
                                {
                                    err_status = memcpy_s((void *)netflix_info->netflix_version,
                                                          (rsize_t)ENG_MAX_NETFLIX_NRDP_SDK_VERSION_LENGTH,
                                                          (const void*)netflix_sw_ver,
                                                          (rsize_t)version_length);

                                    if(EOK == err_status)
                                    {
                                        netflix_info->netflix_version[version_length] = '\0';
                                        ret_status = OK;
                                        EPGE_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Got Netflix Version = %s",
                                                   netflix_info->netflix_version));
                                    }
                                    else
                                    {
                                        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Memcpy Failed for netflix_version"));
                                    }
                                }
                                else
                                {
                                    EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Invalid Netflix Version Length"));
                                }
                            }
                            else
                            {
                                EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Failed to get Netflix Version"));
                            }
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Memset Failed for netflix_sw_ver"));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Memcpy Failed for esn_number"));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Failed to get ESN"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Invalid ESN Length (or) Failed to get ESN Length"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Memset Failed for esn_no"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics: Invalid Input Parameter"));
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetNetflixDiagnostics"));
    return ret_status;
}
#endif /* FEATURE_NETFLIX_APP */


#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetPreIntOTTAppCount
 *
 *  Description : Get the Pre-Integrated OTT Application Count
 *
 *  Parameters  : [OUT] p_ottapps_count: Indicates Pre-Integrated OTT App Count
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDiagnosticsGetPreIntOTTAppCount(_out_ UBYTE* p_ottapps_count)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetPreIntOTTAppCount: Entry"));

    /* Validate Input Parameters */
    if (NULL == p_ottapps_count)
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetPreIntOTTAppCount Invalid Output Parameter"));
    }
    else
    {
        status = ENGAPIPreIntOTTAppUtilGetPreIntOTTAppCount(p_ottapps_count);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("Failed to Get Pre-Integrated OTT App Count. Status[%d]", status));
            status = ERROR;
        }
        else
        {
            EPGE_DBG(("Successfully got Pre-Integrated OTT App Count[%d]", *p_ottapps_count));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetPreIntOTTAppCount"));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetPreIntOTTAppInfo
 *
 *  Description : Get the Pre-Integrated OTT Application Diagnostics info
 *
 *  Parameters  : [IN]  ottapp_index: Indicates Index of Pre-Integrated OTT App
 *              : [OUT] p_ottapp_diag_info: Indicates Pre-Integrated OTT App Diagnostics Info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDiagnosticsGetPreIntOTTAppInfo(_in_ UBYTE ottapp_index,
                                            _out_ PREINTOTTAPPS_DIAG_INFO* p_ottapp_diag_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetPreIntOTTAppInfo: Entry"));

    if (NULL == p_ottapp_diag_info)
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetPreIntOTTAppInfo Invalid Output Parameter"));
    }
    else if (EPGE_MAX_PRE_INT_OTT_APPLICATION <= ottapp_index)
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetPreIntOTTAppInfo Invalid OTT App Index:[%d]", ottapp_index));
    }
    else
    {
        status = ENGAPIPreIntOTTAppUtilGetPreIntOTTAppDiagInfo(ottapp_index, p_ottapp_diag_info);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("Failed to get Diag Info for Pre-Integrated OTT App Index:[%d] with Status[%d]",
                            ottapp_index, status));
            status = ERROR;
        }
        else
        {
            EPGE_DBG(("Diag Info for Pre-Integrated OTT App Index:[%d] Name:[%s] Ver:[%s] Metadata:[%s]",
                       ottapp_index, p_ottapp_diag_info->app_name, p_ottapp_diag_info->app_version,
                       p_ottapp_diag_info->app_metadata));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetPreIntOTTAppInfo"));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsSetPreIntOTTAppCount
 *
 *  Description : Set the Pre-Integrated OTT Application Count
 *
 *  Parameters  : [IN] ottapps_count: Indicates Pre-Integrated OTT App Count
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDiagnosticsSetPreIntOTTAppCount(_in_ UBYTE ottapps_count)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppCount: Entry"));

    if ((EPGE_MAX_PRE_INT_OTT_APPLICATION < ottapps_count) || (0 == ottapps_count))
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppCount Invalid OTT Apps Count:[%d]", ottapps_count));
    }
    else
    {
        status = ENGAPIPreIntOTTAppUtilSetPreIntOTTAppCount(ottapps_count);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("Failed to Set Pre-Integrated OTT App Count to [%d] with Status[%d]",
                            ottapps_count, status));
            status = ERROR;
        }
        else
        {
            EPGE_DBG(("Successfully set Pre-Integrated OTT App Count to [%d]", ottapps_count));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppCount"));
    return status;
}

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsSetPreIntOTTAppInfo
 *
 *  Description : Set Pre-Integrated OTT Application Diagnostics info
 *
 *  Parameters  : [IN] ottapp_index: Indicates Index of Pre-Integrated OTT App
 *              : [IN] p_ottapp_diag_info: Indicates Pointer to Pre-Integrated OTT App Diagnostics Info
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIDiagnosticsSetPreIntOTTAppInfo(_in_ UBYTE ottapp_index,
                                            _in_ const PREINTOTTAPPS_DIAG_INFO *const p_ottapp_diag_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppInfo: Entry"));

    if (NULL == p_ottapp_diag_info)
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppInfo Invalid Input Parameter"));
    }
    else if (EPGE_MAX_PRE_INT_OTT_APPLICATION <= ottapp_index)
    {
        EPGE_ERROR_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppInfo Invalid OTT App Index:[%d]", ottapp_index));
    }
    else
    {
        status = ENGAPIPreIntOTTAppUtilSetPreIntOTTAppDiagInfo(ottapp_index, p_ottapp_diag_info);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("Failed to Set Pre-Integrated OTT App Diag Info with Status[%d] for Index:[%d]",
                            status, ottapp_index));
            status = ERROR;
        }
        else
        {
            EPGE_DBG(("Successfully set Pre-Integrated OTT App Diag Info for Index:[%d]", ottapp_index));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsSetPreIntOTTAppInfo"));
    return status;
}


STATUS ENGAPIDiagnosticsCheckOTTBundleCompatibility(_out_ BOOLEAN *ottapplaunch_status)
{
    STATUS      status                              = ERROR;
    DIAGNOSTICS_DRIVER      driver_diagnostics      = {{0}};
    MANIFEST_VERSION        *manifest_version       = NULL;
    UBYTE   *std_driver_version                     = NULL;
    UBYTE    buffer[MAX_LENGTH_OF_MANIFEST_JSON_FILE]={0};
    UBYTE    *file_path = "/OTT/Apps/bundledapps/manifest.json";
    ULONG length = 0,size=MAX_LENGTH_OF_MANIFEST_JSON_FILE;
    int str_operation_ret_status = EOK;

    EPGE_DBG(("ENGAPIDiagnosticsCheckOTTBundleCompatibility .."));

    if (ottapplaunch_status != NULL)
    {
        if(OK != ReadbufferFromFile(file_path,buffer,(int)size))            /*read the driver version form flash*/
        {
            EPGE_ERROR_DBG(("ReadbufferFromFile failed.."));
        }
        else
        {
            manifest_version = (MANIFEST_VERSION*)APIMalloc(sizeof(MANIFEST_VERSION));
            if (NULL != manifest_version)
           {
                if (OK != ParseManifestJsonAndExtractVersion(buffer,manifest_version))      /*read the version from manifest*/
                {
                    EPGE_ERROR_DBG(("ParseManifestJsonAndExtractVersion failed.."));
                }
                else
                {
                    if (OK == ENGAPIDiagnosticsGetDriverDiagnostics(&driver_diagnostics))
                    {
                        std_driver_version = strtok((char *)driver_diagnostics.driverVersionString, "@");
                        EPGE_DBG(("std_driver_version =[ %s ]",std_driver_version));

                        if(ERR_IS_OK(strcmp_s((char*)manifest_version->driver_version, MAX_LENGTH_OF_VERSION,
                        (const char *) std_driver_version, &str_operation_ret_status)) && (!str_operation_ret_status))  /*Comparing only driver version as of now */
                        {
                            *ottapplaunch_status = TRUE;
                            status = OK;
                            EPGE_DBG(("Both driver_version are same.Lauch the Bundle App"));
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("Comparesion of Both Driver versions Failed driver_version =[%s] manifest=[%s]",
                            (const char *)driver_diagnostics.driverVersionString,manifest_version->driver_version));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ERROR ENGAPIDiagnosticsGetDriverDiagnostics failed"));
                    }
                }
                APIFree(manifest_version);
                manifest_version = NULL;
            }
        }
        EPGE_DBG(("Returning App Lauch is alllowed =%d",*ottapplaunch_status));
    }
    return status;  /*return the allowLauch status */
}

/******************************************************************************
 *  Function    : ENGAPIDiagnosticsGetPreIntOTTAppProvStatus
 *
 *  Description : Provides provision status for given OTT App.
 *
 *  Parameters  : ottapp_index, ottapp_prov_info.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
  *****************************************************************************/
STATUS ENGAPIDiagnosticsGetPreIntOTTAppProvStatus(_in_ UBYTE* ottapp_name,
                                            _out_ UBYTE* ottapp_provision_info)
{
    STATUS ret_status = ERROR;
    ottapp_prov_info prov_info = {0};
    PROVISION_STATUS prov_stat = PROVISION_STATUS_FAILED;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsGetPreIntOTTAppProvStatus: Entry"));

    if ((ottapp_name != NULL) && (ottapp_provision_info != NULL))
    {
#ifdef FEATURE_PROVISION_SUPPORT
        prov_stat = APIProvisionGetStatus(ottapp_name, &prov_info);

        if (prov_stat == PROVISION_STATUS_SUCCESS)
        {
            if (EOK == memcpy_s((void*)(ottapp_provision_info),
                                  (rsize_t)ENG_MAX_SIZE_PROV_STATUS_INFO,
                                  prov_info.error_code,
                                  (rsize_t)sizeof(prov_info.error_code)))
            {
                ret_status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("ERROR ENGAPIDiagnosticsGetPreIntOTTAppProvStatus : Failed to copy errorcode[safec]"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR ENGAPIDiagnosticsGetPreIntOTTAppProvStatus : Failed to get the error code from prov module"));
        }
#endif
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR ENGAPIDiagnosticsGetPreIntOTTAppProvStatus : Input Param error"));
    }

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsGetPreIntOTTAppProvStatus: Exit"));
    return ret_status;
}

#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

/****************Functions Internal To AppEngine ******************************/


/****************************Static Functions *************************************/

/* Static Function Definitions */

/*
   Function to get the version string(id) from the version number. Assuming that the fist
   byte represents the version and the second one represents the revsion. The version date
   will be null.
*/
static void
    GetVersionFromNumber(_in_ USHORT version_number,
        _out_  DIAGNOSTICS_VERSION* version)
    {
        UBYTE  main_version_str[VERSION_ID_STRING_LENGTH]   = {0}   ;
        UBYTE  sub_version_str[VERSION_ID_STRING_LENGTH]    = {0}   ;
        USHORT version_byte                                 = 0     ;

        if(NULL != version)
        {
            /* Get the version - The first byte */
            version_byte = (version_number & 0xFF00)>>8;
            APPBASE_Itoa(version_byte, main_version_str, DECIMAL_BASE);
            /* Get the revision - The second byte   */
            version_byte = (version_number & 0x00FF);
            APPBASE_Itoa(version_byte, sub_version_str, DECIMAL_BASE);

            if((strlen((char *)main_version_str) + strlen((char *)sub_version_str) +  3) < VERSION_ID_STRING_LENGTH)
            {

                snprintf((char *)version->id,VERSION_ID_STRING_LENGTH,"%s.%s.0",(const char *)main_version_str,(const char *)sub_version_str);
            }
        }

        /* The version date will be null    */
    }

/*
    Function to get the CA Diagnostics data
*/
static void
    GetCADiagnosticsData(_in_ const UBYTE* data,
        _out_  UBYTE* string)
    {
        if(string != NULL)
        {
            memcpy((void *)string,(const void*) data, MAX_CA_DIAG_STRING_LENGTH);
        }
    }

/*
    Function to get the version structure from the version string.
    assumes the standard format of version is received always. e.g. given below
*/
STATUS DIAGNOSTICS_GetVersionFromString(_in_ const UBYTE* version_string,
        _out_ DIAGNOSTICS_VERSION* version)
{
    STATUS status = ERROR;
    UBYTE temp_string[VERSION_STRING_SIZE]  = {0}   ;
    UBYTE *ptr                              = NULL  ;

        struct tm diag_time = {0};

    if((NULL != version_string) && (NULL != version))
    {
        strncpy((char *)temp_string, (const char*)version_string, VERSION_STRING_SIZE);
        temp_string[VERSION_STRING_SIZE - 1] = '\0';

        /* Get the version from the string*/
        ptr = (UBYTE *)strtok((char *)temp_string, (const char *)"@");
        ptr = (UBYTE *)strtok(NULL, (const char *)"@");
        ptr = (UBYTE *)strtok(NULL, (const char *)"@");

        if(ptr != NULL)
        {
            while(*ptr == ' ')
            {
                ptr++;
            }
            strncpy((void *)version->id, (const void*)ptr, VERSION_ID_STRING_LENGTH);
            (version->id)[VERSION_ID_STRING_LENGTH-1] = '\0';
        }


        /* GET the __DATE__ from the string */
        ptr = (UBYTE *)strtok(NULL, (const char *)"@"); /*product */
        ptr = (UBYTE *)strtok(NULL, (const char *)"@"); /*Date */
        ptr = (UBYTE *)strtok(NULL, (const char *)"@");

        if(ptr != NULL)
        {
            while(*ptr == ' ')
            {
                ptr++;
            }
            /* Get the date from the string */
            if (GetTimeFromString(ptr, &diag_time) == OK)
                version->date = GetLongFromTime(&diag_time);
        }
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("DIAGNOSTICS_GetVersionFromString: Invalid Input"));
    }
    return status;
}

STATUS DIAGNOSTICS_GetSprintReleaseFromString(_in_ const UBYTE* version_string,
        _out_ UBYTE* version)
{
    STATUS status                           = ERROR;
    UBYTE temp_string[VERSION_STRING_SIZE]  = {0}   ;
    UBYTE *ptr                              = NULL  ;
    rsize_t ver_token_len                   = VERSION_STRING_SIZE;
    rsize_t sp_token_len                    = VERSION_ID_STRING_LENGTH;
    char* ver_p2str                         = NULL;
    char* sp_p2str                          = NULL;

    if((NULL != version_string) && (NULL != version))
    {
        strncpy_s((char *)temp_string, VERSION_STRING_SIZE, (const char*)version_string, strnlen_s((const char *)version_string, VERSION_STRING_SIZE));
        temp_string[VERSION_STRING_SIZE - 1] = '\0';

        /* Get the version from the string*/
        /* e.g. 22.1.6(SFH1)#22.2.3.CI.988#NARMADA */
        ptr = (UBYTE*)strtok_s((char *)temp_string, (rsize_t *)&ver_token_len, (const char *)"#",&ver_p2str);
        ptr = (UBYTE*)strtok_s(NULL, (rsize_t *)&ver_token_len, (const char *)"#",&ver_p2str);

        if (ptr != NULL)
        {
            /* CI/CTAP handling in sprint release version */
            /* e.g. 22.2.3.CI.988 or 21.4.6.14.CTAP.21.4.6.30 */
            ptr = (UBYTE*)strtok_s((char *)ptr, (rsize_t *)&sp_token_len, (const char *)"C", &sp_p2str);
            if (ptr != NULL && ISDIGIT(ptr[0]))
            {
                strncpy_s((char *)version, VERSION_ID_STRING_LENGTH, (const char *)ptr, VERSION_ID_STRING_LENGTH);
                /* 22.2.3. => 22.2.3*/
                version[strnlen_s((const char *)version, VERSION_ID_STRING_LENGTH) - 1] = '\0';
                status = OK;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DIAGNOSTICS_GetSprintReleaseFromString: Invalid Input"));
    }
    return status;
}

static BOOLEAN
    isRcsIdValid(_in_ const UBYTE* version_string)
    {
        BOOLEAN     valid                               = FALSE ;
        USHORT      count                               = 0     ;
        UBYTE       temp_string[VERSION_STRING_SIZE]    = {0}   ;
        UBYTE       *ptr                                = NULL  ;

        strncpy((char *)temp_string, (const char*)version_string, VERSION_STRING_SIZE);
        temp_string[VERSION_STRING_SIZE - 1] = '\0';
        ptr = (UBYTE *)strtok((char *)temp_string, (const char *)"@");

        while(ptr)
        {
            count++;
            ptr = (UBYTE *)strtok(NULL, (const char *)"@");
        }

        valid = (count == VERSION_ID_COMPONENT_COUNT) ? TRUE : FALSE;

        return valid ;
    }

/*
    Function to get the procType, buildType and Date in String from the version string.
    assumes the standard format of version is received always. e.g. given below

*/

static STATUS
    GetDiagnosticsFromString(_in_ const UBYTE* version_string,
        _out_ DIAGNOSTICS_SOFTWARE* diagnostics_software)
    {
        UBYTE       temp_string[VERSION_STRING_SIZE]    = {0}   ;
        UBYTE       *ptr                                = NULL  ;
        struct tm   ansi_time                           = {0}   ;

        if (version_string != NULL)
        {
            strncpy((char *)temp_string, (const char*)version_string, VERSION_STRING_SIZE);
            temp_string[VERSION_STRING_SIZE - 1] = '\0';

            /* Get Version Byte Array */
            memcpy((void *)diagnostics_software->componentVersionByteArray,
                    (const void *)version_string, VERSION_STRING_SIZE);

            /* Get Component Name from rcsId string */
            ptr = (UBYTE *)strtok((char *)temp_string, (const char *)"@");
            if (ptr != NULL)
            {
                strcpy ((char*) diagnostics_software->componentName, (const char*) ptr );
            }
            else
            {
                strcpy ((char*) diagnostics_software->componentName, (const char*) "N/A" );
            }

            ptr = (UBYTE *)strtok(NULL, (const char *)"@");

            /* Get Version ID from rcsId string */
            ptr = (UBYTE *)strtok(NULL, (const char *)"@");
            if (ptr != NULL)
            {
                strcpy ((char*) diagnostics_software->componentVersionID, (const char*) ptr );
            }
            else
            {
                strcpy ((char*) diagnostics_software->componentVersionID, (const char*) "N/A" );
            }

            /* Get Proc Type from rcsId string */
            ptr = (UBYTE *)strtok(NULL, (const char *)"@");
            if (ptr != NULL)
            {
                strcpy ((char*) diagnostics_software->componentProcType, (const char*) ptr );
            }
            else
            {
                strcpy ((char*) diagnostics_software->componentProcType, (const char*) "N/A" );
            }

            /* Get Build type (Product/Debug) from rcsId string */
            ptr = (UBYTE *)strtok(NULL, (const char *)"@");
            if (ptr != NULL)
            {
                strcpy ((char*) diagnostics_software->componentBuildType, (const char*) ptr );
            }
            else
            {
                strcpy ((char*) diagnostics_software->componentBuildType, (const char*) "N/A" );
            }

            /* Get date from rscId string */
            ptr = (UBYTE *)strtok(NULL, (const char *)"@");
            if (ptr != NULL)
            {
                if (GetTimeFromString(ptr, &ansi_time) == OK)
                {
                    diagnostics_software->componentVersionDate = GetLongFromTime(&ansi_time);
                }
            }
        } /* version_string != NULL */

        return OK;
    }

/*
    Converts the time string (given by __DATE__ macro) to struct tm
*/

static STATUS
    GetTimeFromString(_in_ UBYTE* string, _out_ struct tm* diag_time)
    {
        STATUS  status      = ERROR ;
        UBYTE*  month       = NULL  ;
        UBYTE*  day         = NULL  ;
        UBYTE*  year        = NULL  ;
        UBYTE   date [DATE_STRING_LENGTH] = {0};
        USHORT  month_index     = 0     ;
        ULONG   temp        = 0     ;
        UBYTE month_array[MONTHS][MONTH_STRING_LENGTH+1] =
            {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul","Aug", "Sep","Oct", "Nov", "Dec"};

        if (string != NULL)
        {
            strncpy((char *)date, (const char*)string, DATE_STRING_LENGTH);
            date [DATE_STRING_LENGTH - 1] = '\0';
            month = (UBYTE*) strtok((char *)date, (const char *)" ");
            day   = (UBYTE*) strtok(NULL, (const char *)" ");
            year  = (UBYTE*) strtok(NULL, (const char *)" ");

            if(month!=NULL && day!=NULL && year!=NULL)
            {
                /* Get the month */
                for(month_index = 0; month_index < MONTHS; month_index++)
                {
                    if(strncmp((const char*)month, (const char *)(month_array[month_index]), MONTH_STRING_LENGTH) == 0)
                    {
                        diag_time->tm_mon = month_index;
                        break;
                    }
                }

                /* Get the day */
                APPBASE_Atoi((UBYTE *)day, (ULONG *)&temp);
                diag_time->tm_mday = (USHORT)temp;

                /* Get the year */
                APPBASE_Atoi((UBYTE *)year, (ULONG *)&temp);
                diag_time->tm_year = (USHORT)(temp - 1900);

                status = OK;
            }
        }
        return status;
    }


/*
    Get a long value from time value given by struct tm
*/
static ULONG
    GetLongFromTime(_in_   struct tm* diag_time)
    {
        ULONG long_time = 0;
        NDS_TIME nds_time = {0};
        STATUS status = NOT_OK;

        status = APIConvertAnsiTimeToNdsTime(diag_time, &nds_time);
        if(status == OK)
        {
            APINdsTimeToAnsiTimeType((const NDS_TIME *)&nds_time, &long_time);
        }
        return long_time;
    }


/*
    Convert the DLD_ERROR to DOWNLOAD_ERROR structure
*/
static void
    GetDownloadError(_in_ DLD_ERROR dld_error,
        _out_ DOWNLOAD_ERROR* error)
    {
        if(error!= NULL)
        {
            error->errorLevel  = dld_error.error_level;
            error->errorNumber = dld_error.error_number;
            error->errorType   = dld_error.error_type;
            error->errorCount  = dld_error.error_count;

            if(error->errorText != NULL)
            {
                memcpy((void *)error->errorText, (const void*)dld_error.error_comment, (DLD_MAX_ERR_COMMENT+1));
            }
        }
    }

#ifdef FEATURE_SWM_SUPPORT
static STATUS MapSwmTunerStateToAppTunerState(_in_out_ ULONG *tuner_state)
{
    STATUS status = OK;

    switch(*tuner_state)
    {
        case FTM_TUNER_STATE_UNINITIALISED:
              *tuner_state = REGISTRATION_IN_PROGRESS;
              break;
        case FTM_TUNER_STATE_REGISTERED:
            *tuner_state = TUNER_REGISTERED;
            break;
        case FTM_TUNER_STATE_FAILED:
        case FTM_TUNER_STATE_NOT_USED:
            *tuner_state = FAILED;
            break;
        case FTM_TUNER_STATE_NO_MORE_ADDRESS:
            *tuner_state = NO_MORE_ADDRESS;
            break;
        default:
            EPGE_DBG(("MapSwmTunerStateToAppTunerState: Unhandled state"));
            *tuner_state = FAILED;
            status = ERROR;
            break;
    }
    return status;
}
#endif /* FEATURE_SWM_SUPPORT */

/* This API creates a file, writes a string into it and reboots the box.
The file path, string to be written in the file, mode in which file has to be opened
and delay before rebooting the box, will be picked up from client.h for the project. */

void ENGAPICreateAutoHwTestFileAndReboot()
{
    FILE *fptr = NULL;
    STATUS status = ERROR;
    AUTO_HW_TEST_SETTINGS auto_hw_test_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPICreateAutoHwTestFileAndReboot"));

    status = CLIENT_GetDeafultAutoHWTestSettings(&auto_hw_test_settings);
    if(status == OK)
    {
        fptr = fopen(auto_hw_test_settings.file_path, auto_hw_test_settings.mode);
        if (fptr != NULL)
        {
            fprintf(fptr, "%s", auto_hw_test_settings.file_text);
            fclose(fptr);
            OSTimeDly(auto_hw_test_settings.delay);
            HDIResetSTB();
        }
        else
        {
            EPGE_DBG(("Error opening file!"));
        }
     }

    EPGE_DBG(("ENGAPICreateAutoHwTestFileAndReboot: Exit status [%d]\n", status));
    EPGE_EXIT_DBG(("ENGAPICreateAutoHwTestFileAndReboot"));
}

#ifdef FEATURE_IP_CMDC_CLIENT

STATUS ENGAPIDiagnosticsRequestCMDCServerStatus(_in_ CMDCServerStatusCallback handler, _out_ ULONG *req_handle)
{
    STATUS status = ERROR;
    SYSTEM_STATUS system_status = CMDC_API_STATUS_OK;
    CMDC_API_CMDCHealthStatusCb cmdc_health_status_clbk = CMDCHealthStatusCallback;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsRequestCMDCServerStatus"));

    EPGE_DBG(("ENGAPIDiagnosticsRequestCMDCServerStatus: Parameter: handler = [%p] ", handler));

    /* Request CMDC Server Status only if the notification handler is valid */
    if (NULL != handler)
    {
        f_cmdc_server_status_callback = handler;
        f_cmdc_usertag++;


        /* Registering Client with CMDC */
        if (CMDC_API_INVALID_HANDLE == f_cmdc_client_handle)
        {
            system_status = CMDC_API_Register_Client(
                               (char *)APPENG_DIAG_COMP_NAME,
                               &f_cmdc_client_handle);

            EPGE_DBG(("ENGAPIDiagnosticsRequestCMDCServerStatus: CMDC_API_Register_Client(APPENG_DIAG_COMP_NAME)"
                    " returned f_cmdc_client_handle [%u]", f_cmdc_client_handle));
        }

        if (CMDC_API_STATUS_OK == system_status)
        {
            system_status = CMDC_API_CMDCServerHealth(
                                f_cmdc_client_handle,
                                cmdc_health_status_clbk,
                                f_cmdc_usertag);

            EPGE_DBG(("ENGAPIDiagnosticsRequestCMDCServerStatus: CMDC_API_CMDCServerHealth()"
                            " returned system_status [%u]", system_status));

            if (CMDC_API_STATUS_OK == system_status)
            {
                status = OK;
                *req_handle = f_cmdc_usertag;
            }
        }
    }
    EPGE_DBG(("ENGAPIDiagnosticsRequestCMDCServerStatus: Exit status [%d]\n", status));

    EPGE_EXIT_DBG(("ENGAPIDiagnosticsRequestCMDCServerStatus"));
    return status;
}

STATUS ENGAPIDiagnosticsCancelCMDCServerStatusRequest(_in_ ULONG req_handle)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDiagnosticsCancelCMDCServerStatusRequest"));
    EPGE_DBG(("ENGAPIDiagnosticsCancelCMDCServerStatusRequest: req_handle [%u],"
        " f_cmdc_usertag [%u]", req_handle, f_cmdc_usertag));

    /* CMDC request usertag is given to EPG as request handle.
            So, comparing if the cancel request is for active CMDC request.*/
    if (req_handle == f_cmdc_usertag)
    {
        /* There's no provision from CMDC to cancel / stop the Server Health Status request.
                   So, active request's usertag is incremented, so that the response for last request will be ignored.*/
        f_cmdc_usertag++;
        f_cmdc_server_status_callback = NULL;
        status = OK;
    }

    EPGE_EXIT_DBG(("CMDCHealthStatusCallback"));
    return status;
}

void CMDCHealthStatusCallback(CMDC_API_Server_Status_t CMDCServerStatus, uint32_t userTag)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("CMDCHealthStatusCallback"));

    EPGE_DBG(("CMDCHealthStatusCallback: userTag [%u], f_cmdc_usertag [%u]", userTag, f_cmdc_usertag));
    /* There is a possibility of race consdition, as f_cmdc_usertag is being checked here in CMDC task context,
            which can get updated in AppTask context on other requests. But, it is considered OK,
            as the server staus is not specific to Clients / request.*/
    if (userTag == f_cmdc_usertag)
    {
        status = APISendSelfEvent(AP_EV_MISC_CMDC_SERVER_STATUS, &CMDCServerStatus, sizeof(CMDC_API_Server_Status_t));
    }
    EPGE_EXIT_DBG(("CMDCHealthStatusCallback"));
}

#endif /* FEATURE_IP_CMDC_CLIENT */


void DIAGNOSTICS_Handler(_in_ ULONG event, _in_ void *payload)
{
#ifdef FEATURE_IP_CMDC_CLIENT
    CMDC_API_Server_Status_t cmdc_server_status = CMDC_SERVER_STATUS_UNDEF;
#endif /* FEATURE_IP_CMDC_CLIENT */

    if (payload != NULL)
    {
        EPGE_DBG(("DIAGNOSTICS_Handler: event [%u]", event));
        switch (event)
        {
        case AP_EV_MISC_CMDC_SERVER_STATUS:
#ifdef FEATURE_IP_CMDC_CLIENT
            cmdc_server_status = *((CMDC_API_Server_Status_t*)payload);
            /* Process callback if a valid notification handler exisits */
            if ((f_cmdc_server_status_callback != NULL))
            {
                f_cmdc_server_status_callback((UBYTE)cmdc_server_status);
            }
#endif /* FEATURE_IP_CMDC_CLIENT */
            break;

        default:
            break;
        }
    }
}

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
static STATUS ParseManifestJsonAndExtractVersion(_in_ char *buffer,_out_ MANIFEST_VERSION *version)
{
    STATUS                  status      = ERROR;
    SYSTEMUTIL_JSON_Item    json_root   = NULL;
    SYSTEMUTIL_JSON_Item    json_obj    = NULL;
    UBYTE               *driver_vers    = NULL;
    UBYTE                    *mrs_vers  = NULL;
    UBYTE                    *ott_vers  = NULL;

    EPGE_DBG(("ParseManifestJsonAndExtractVersion "));

    if (NULL == f_ver_sysutil_context)
    {
        /* Create once and don't destory */
        SYSTEMUTIL_CTX_ContextCreate(&f_ver_sysutil_context,
             (SYSTEMUTIL_CTX_AllocMemFunc)VER_MEM_ALLOC_FN, (SYSTEMUTIL_CTX_FreeMemFunc) VER_MEM_FREE_FN, NULL, NULL);
        EPGE_DBG(("SYSTEMUTIL_CTX_ContextCreate"));
    }

    if (NULL != f_ver_sysutil_context)
    {
        if (!(json_root = SYSTEMUTIL_JSON_Parse((const char*)buffer, f_ver_sysutil_context)))
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", buffer, f_ver_sysutil_context));
        }
        else
        {
            EPGE_DBG(("SYSTEMUTIL_JSON_Parse: [%s]", SYSTEMUTIL_JSON_Print(json_root, f_ver_sysutil_context)));
            memset(version, 0x0, (sizeof(MANIFEST_VERSION)));

            json_obj = SYSTEMUTIL_JSON_Object_GetItem(json_root, "driver-version");
            if(NULL != json_obj)
            {
                driver_vers = SYSTEMUTIL_JSON_Item_GetString(json_obj);
                if(NULL != driver_vers)
                {
                    strncpy((char *)version->driver_version,driver_vers,strlen(driver_vers));
                    version->driver_version[strlen(driver_vers)]='\0';
                    EPGE_DBG(("Driver  version is %s",version->driver_version));
                    status = OK;
                }
            }

            json_obj = SYSTEMUTIL_JSON_Object_GetItem(json_root, "mrs-version");
            if(NULL != json_obj)
            {
                mrs_vers= SYSTEMUTIL_JSON_Item_GetString(json_obj);
                if(NULL != mrs_vers)
                {
                    strncpy((char *)version->mrs_version,mrs_vers,strlen(mrs_vers));
                    version->mrs_version[strlen(mrs_vers)]='\0';
                    EPGE_DBG(("MRS  version is %s",version->mrs_version));
                    status = OK;
                }
            }

            json_obj = SYSTEMUTIL_JSON_Object_GetItem(json_root, "package-version");
            if(NULL != json_obj)
            {
                ott_vers= SYSTEMUTIL_JSON_Item_GetString(json_obj);
                if(NULL != ott_vers)
                {
                    strncpy((char *)version->ott_version,ott_vers,strlen(ott_vers));
                    version->ott_version[strlen(ott_vers)]='\0';
                    EPGE_DBG(("OTT  version is %s",version->ott_version));
                    status = OK;
                }
            }
        }
    }

    /* Destroy JSON items */
    if(json_root != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root);
        f_ver_sysutil_context = NULL;
    }
    EPGE_DBG(("ParseManifestJsonAndExtractVersion : status[ 0x%x]", status));
    return status;
}

static USHORT ReadbufferFromFile(const char *file_path, char *buffer, int size)
{
    USHORT  status = -1;
    FILE    *fp = NULL;
    size_t  bytes_read = 0;
    int     fseek_status = -1;

    EPGE_DBG(("ReadbufferFromFile, file_path = %s\n", file_path));

    fp = fopen(file_path, "r");
    if(fp != NULL)
    {
        EPGE_DBG(("ReadbufferFromFile, fopen fp = 0x%x\n", fp));

        fseek_status = fseek(fp, 0, 0);
        EPGE_DBG(("ReadbufferFromFile, fseek fseek_status = %d\n", fseek_status));

        bytes_read = fread(buffer, size,(size_t) 1, fp);
        EPGE_DBG(("ReadbufferFromFile, fread bytes_read = %d\nbuffer=\n%s\n", bytes_read,buffer));
        status = fclose(fp);
        EPGE_DBG(("ReadbufferFromFile, fclose status = %d\n", status));
    }
    else
    {
        EPGE_ERROR_DBG(("ReadbufferFromFile, fopen failed, status = %d\n", status));
    }
    return status;
}

#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */
