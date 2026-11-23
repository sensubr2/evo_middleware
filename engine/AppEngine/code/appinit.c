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
*  Task/Module Name    :  Application Initialize                              *
*  File Name           :  AppInit.c                                           *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Utilities                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.17  $$Author:   raghug  $$Date:     Sep 3 2007 10:48:00   $ *
*                                                                             *
******************************************************************************/
#include "type.h"
#include "device.h"

#if (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING  \
 || defined FEATURE_CHANNEL_LOGO)
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>
#endif /* (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO) */

/* XTV includes */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaci.h"
#include "apiinit.h"
#include "apidbm.h"
#include "api_eve.h"
#include "apigui.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "api_upnp.h"
#include "cfg.h"
#include "apievent.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apidev.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "apixdbg.h"

#include "apioig.h"
#include "apierror.h"
#include "apiplay.h"
#include "apicdb.h"
#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
#include "mspif.h"
#endif

/* CMCF Inc */
#if (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING \
 || defined FEATURE_CHANNEL_LOGO)
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#endif /* (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO */

#ifdef FEATURE_IP_SUPPORT
#include "appip.h"
#endif /* FEATURE_IP_SUPPORT */

/* APPMGR header files */
#include "appmgrevent.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine includes */
#include "appbase.h"
#include "istorage.h"
#include "respool.h"
#include "appinit.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "favourites.h"
#include "blocked.h"
#ifdef FEATURE_BMAIL
#include "bmail.h"
#endif /* FEATURE_BMAIL */
#include "cam.h"
#include "parental.h"
#include "videoguard.h"
#include "onsim.h"
#include "system.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvappinit.h"
#include "pinman.h"
#include "streamstate.h"
#include "tpsvcaquisition.h"

#ifdef FEATURE_IP_SUPPORT
#include "ip.h"
#endif /* FEATURE_IP_SUPPORT */

#ifdef FEATURE_MOCA_SUPPORT
#include "moca_api.h"
#include "moca.h"
#endif /* FEATURE_MOCA_SUPPORT */

#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
#include "session.h"
#endif
#include "advsearch.h"
#include "azlisting.h"
#include "extevtsearch.h"
#include "textrev.h"
#include "appevent.h"
#include "purchase.h"
#ifdef FEATURE_BISS
#include "stream.h"
#include "data2ird.h"
#include "biss.h"
#endif /* FEATURE_BISS */
#include "xtveim.h"
#include "xtvrcm.h"
#include "xtvsignup.h"
#ifdef FEATURE_TARGETTED_PUSH
#include "xtvpush.h"
#endif /* FEATURE_TARGETTED_PUSH */
#include "xtvseries.h"
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
#include "switchback.h"
#endif

#ifdef FEATURE_HOUSEKEEPING
#include "housekeeping.h"
#endif


#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif
#include "onstore.h"
#include "autofav.h"
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "profile.h"
#include "servicequery.h"
#endif

#ifdef FEATURE_PROMO_EX_SUPPORT
#include "promostore.h"
#include "promoinfo.h"
#endif

#ifdef FEATURE_MEDIA_EXTENDER
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "dlna.h"
#endif

#ifdef FEATURE_DAI_SDK
#include "dai-sdk-api.h"
#endif

/* BEGIN_IRIS_CLIENT */
/* PURPOSE: To handle Init/Shutdown of IRIS-EVO_IMPL and IRIS-SDK Client */
#ifdef IRIS_CLIENT
#include "iris-impl-api.h"
#endif
/* END_IRIS_CLIENT */


#if (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING \
 || defined FEATURE_CHANNEL_LOGO)
#include "apimdm.h"
#endif /* (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO) */

#ifdef FEATURE_RICH_METADATA
#ifdef ENABLE_EMD_SUPPORT
#include "dp_mdm.h"
#else
#include "mdm.h"
#endif /*ENABLE_EMD_SUPPORT*/
#endif /* FEATURE_RICH_METADATA */

#if ((defined FEATURE_METADATA_IMAGE_CACHING) || (defined FEATURE_CHANNEL_LOGO))
#include "imagecaching.h"
#endif /* (defined FEATURE_METADATA_IMAGE_CACHING) || (defined FEATURE_CHANNEL_LOGO) */

#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif

#ifdef FEATURE_GLOBAL_SEARCH
#include "gsa_api.h"
#include "globalsearch.h"
#endif /* FEATURE_GLOBAL_SEARCH */

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */
#include "wifi.h"

/* FEATURE_REMOTEDIAG_PANORAMA headers */
#include "remoteaction.h"
#include "remotediag.h"

#include "xtvdevicevalidation.h"
#ifdef RETURN_PATH_SUPPORTED
#include "states.h"
#endif /* RETURN_PATH_SUPPORTED */

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "db_client_api.h"
#include "dbsadapter.h"
#else
#include "sdbmadapter.h"
#endif

#include "storageutilinit.h"
#include "context.h"
#ifdef ENABLE_REENTRANT
#include "appeng_mutex.h"
#endif /* ENABLE_REENTRANT */

#ifdef FEATURE_CHINESE_INPUT_METHOD
#include "ChinesePinyinTrie.h"
#include "ChinesePinyinAPI.h"
#endif

#ifdef FEATURE_GPRS_PROXIMITY
#include "gprs.h"
#endif

#ifdef FEATURE_HEP_BILL_ON_VIEW
#include "billonview.h"
#endif

#ifdef FEATURE_DATA_RETRIEVER
#include "pcdbif_rmd.h"
#include "dataretriever.h"
#endif

#include "mediaplayer.h"

#ifdef ENABLE_HTTP_SERVER
#include "httpserver.h"
#endif

#ifdef FEATURE_SECTION_FILTER_SUPPORT
#include "apisectn.h"
#include "sectionfilter.h"
#endif
#include "timebasedblock.h"
#include "applog.h"

#if (defined FEATURE_CONTENT_STREAMING) || (defined FEATURE_MEDIA_GATEWAY_CLIENT) || (defined ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT)
#include "uplayerclientinit.h"
#endif /* FEATURE_CONTENT_STREAMING or FEATURE_MEDIA_GATEWAY_CLIENT*/

#ifdef ENABLE_UPNP_CLIENT
#include "upnpclient.h"
#endif

#ifdef FEATURE_USB_MEDIAPLAYBACK_SUPPORT
#include "devicecontentlisting.h"
#endif

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
extern STATUS APPENGRPCSERVER_Init(void);
#endif

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
extern STATUS APPURCM_Init(void);
#endif
#endif

#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
#include "mgwclient.h"
#endif

#ifdef ALIGN_WITH_OVP
#include "cloud_sync.h"
#include "device_activation.h"
#endif

#if (defined ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT && defined FEATURE_DISK_SPINDOWN)
#include "pmm_mgw.h"
#endif

#ifdef FEATURE_MHC_SUPPORT
#include "mhcclient.h"
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
#include "caservicemapping.h"
#endif

#if ((defined FEATURE_PRE_INTEGRATED_OTT_APPS) && (defined FEATURE_PROVISION_SUPPORT))
#include "preintottapp.h"
#endif

#ifdef FEATURE_TEVEL_SENSOR_SUPPORT
#include "ddadata.h"
#endif /* ENABLE_TEVEL_SENSOR */

#include "commercialicon.h"

#ifdef FEATURE_HDMI_CEC_SUPPORT
#include "hdmicec.h"
#endif /* FEATURE_HDMI_CEC_SUPPORT */

#ifdef DROID_DEBUG
#include "droidqtest.h"
#endif

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
#include "subscribermanagement.h"
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */

#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_APPINIT_DBG(params)

#else
    #define EPGE_DBG(params)
#endif
UBYTE    g_purchase_comp_id = INVALID_COMP_ID;   /*Purchase  & NatPurchase component id */
UBYTE    g_storage_comp_id = INVALID_COMP_ID;   /*storage component id */
UBYTE    g_gsearch_comp_id = INVALID_COMP_ID;   /*global search component id */
UBYTE    g_gsearchreq_comp_id = INVALID_COMP_ID;   /*global search request component id */
UBYTE    g_mdm_comp_id = INVALID_COMP_ID;   /*metadata MDM  & NatMDM component id */
UBYTE    g_appm_comp_id = INVALID_COMP_ID;   /*AppManager component id */

UBYTE    g_transportStream_comp_id = INVALID_COMP_ID;   /*transport Stream component id */
UBYTE    g_player_comp_id = INVALID_COMP_ID;   /*Player component id */
UBYTE    g_ip_comp_id = INVALID_COMP_ID;   /*IP component id */
UBYTE    g_xtvsignup_comp_id = INVALID_COMP_ID;   /*XTVSignup component id */
UBYTE    g_dlna_comp_id = INVALID_COMP_ID;   /*DLNA & NatDLNA component id */
UBYTE    g_plug_comp_id = INVALID_COMP_ID;   /*pluggable Device component id */
UBYTE    g_xdev_comp_id = INVALID_COMP_ID;   /*XTV Device validation component id */
UBYTE    g_push_vod_comp_id = INVALID_COMP_ID;   /*XPush & VOD component id */
UBYTE    g_dvbsi_comp_id = INVALID_COMP_ID;   /*DVB SI component id */
UBYTE    g_dcssprgm_comp_id = INVALID_COMP_ID; /*DCSS component id */

static void APPINIT_InitGlobals(void);
static void SCROLLING_FP_Init(void);

/*
    Function to call all other functions required to initalise the
    EPG engine

    NOTE:
    THIS IS CALLED DURING TASK INITIALISATION, do not initialise things that
    require the task to be running.

*/
STATUS APPINIT_Init( void )
{
    EPGE_ENTRY_DBG((" APPINIT_Init"));
#ifdef WIN32
    /* Required for Windows Simulation, to load the functions through DLL */
    init_clientDLL();
#endif
    APPINIT_InitGlobals();
    /* Inform core about schedule requirement */
    DVBSIM_Init();

#ifdef ENABLE_REENTRANT
    /* Initialize/create a mutex for synchronizing the appeng apis while accessing from different task */
    APPENGMUTEX_Initialise();
#endif /* ENABLE_REENTRANT */

    EPGE_EXIT_DBG((" APPINIT_Init"));
    return OK;
}

/*
    This function is called once the tasks are all running but before the
    VM has been initialised.
 */
void APPINIT_Startup()
{
    EPGE_ENTRY_DBG((" APPINIT_Startup "));

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
    APPENGRPCSERVER_Init();
#endif

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    MEDIAPLAYER_Init();
#endif

    /* Flash Mapper for ONS has to be run before calling persistent store
       init because reset settings other network servives will try to write
       the flash file, since the mapper is not executed, write will fail and
       other network service will not be reset - To avoid this, run flash
       mapper before all inits */
    ONSTORE_RunFlashMapper();

    /* Initilaise the storageutil component*/
    STORAGEUTILINIT_Initialise();

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    /* Inform core about NVRAM requirement */
    STORAGE_ApplicationNVRAMRequest();
#endif

    STORAGE_Init();

#if defined RETURN_PATH_SUPPORTED
    APPSTATE_SetupReturnPath();
#endif /* RETURN_PATH_SUPPORTED */

#ifdef FEATURE_PROMO_EX_SUPPORT
    PROMOSTORE_Init();
#endif

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    PSCAdapter_Init();         /* PSC Lite depends on STORAGE_Init() */
#ifdef ENABLE_EMD_SUPPORT
    DPAdapter_Init();
#endif
#endif

    CONTEXT_Init();

#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
    PPMAPP_Init();
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    APPURCM_Init();
#endif
#endif

#ifdef FEATURE_XTV_TWO_STEP_INIT
    XTVAPPINIT_Init ();
#else
    XTVAPPINIT_InitialiseXTV();  /* Depends on PSCAdaptor_Init() (Zapper) */

#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
    SESSION_Initialize();
#endif /* FEATURE_IP_PDL || FEATURE_SYNC_AND_GO*/
#endif /* FEATURE_XTV_TWO_STEP_INIT*/

    XTVEIM_Init();

#if (defined FEATURE_CONTENT_STREAMING) || (defined FEATURE_MEDIA_GATEWAY_CLIENT) || (defined ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT)
    UPLAYERCLIENTINIT_Init();
#endif /* FEATURE_CONTENT_STREAMING  or FEATURE_MEDIA_GATEWAY_CLIENT*/

    SYSTEM_Init();
    TRANSPORTSTREAM_Init();    /* Depends on XTV_Init() */

#if ((defined FEATURE_METADATA_IMAGE_CACHING) || (defined FEATURE_CHANNEL_LOGO))
        IMAGECACHING_Init();
#endif /*defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO*/

    VIDEOGUARD_Init();

#ifdef ENABLE_EMD_SUPPORT
    DBSAdapter_SetStorageConfigParams();
#else
    SDBMAdapter_SetStorageConfigParams();
#endif
    /* To register Appengine Sub-Components with XDebug */
#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
    STREAM_RegisterForXDebug();
    XTVEIM_RegisterForXDebug();
    XTVSIM_RegisterForXDebug();
    APPDebugRegisterCompXDebug("PURC:EPGE", &g_purchase_comp_id);
    APPDebugRegisterCompXDebug("STOR:EPGE", &g_storage_comp_id);
    APPDebugRegisterCompXDebug("GSRC:EPGE", &g_gsearch_comp_id);
    APPDebugRegisterCompXDebug("GSRR:EPGE", &g_gsearchreq_comp_id);
    APPDebugRegisterCompXDebug("MDMU:EPGE", &g_mdm_comp_id);
    APPDebugRegisterCompXDebug("APPM:EPGE", &g_appm_comp_id);
    APPDebugRegisterCompXDebug("TRST:EPGE", &g_transportStream_comp_id);
    APPDebugRegisterCompXDebug("PLYR:EPGE", &g_player_comp_id);
    APPDebugRegisterCompXDebug("IPLG:EPGE", &g_ip_comp_id);
    APPDebugRegisterCompXDebug("XSIN:EPGE", &g_xtvsignup_comp_id);
    APPDebugRegisterCompXDebug("DLNA:EPGE", &g_dlna_comp_id);
    APPDebugRegisterCompXDebug("PLUG:EPGE", &g_plug_comp_id);
    APPDebugRegisterCompXDebug("XDEV:EPGE", &g_xdev_comp_id);
    APPDebugRegisterCompXDebug("PUVD:EPGE", &g_push_vod_comp_id);
    APPDebugRegisterCompXDebug("DVBS:EPGE", &g_dvbsi_comp_id);
    APPDebugRegisterCompXDebug("DCSS:EPGE", &g_dcssprgm_comp_id);
#endif

    #ifdef FEATURE_BISS
        #ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
            BISS_RegisterForXDebug();
        #endif
    #endif

#ifdef FEATURE_BMAIL
    BMAIL_Init();
#endif
#ifdef FEATURE_PROMO_EX_SUPPORT
    PROMOINFO_Init();
#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    BLOCKED_Init();
    FAVOURITES_Init();
    PROFILE_Init();
#ifdef FEATURE_SKIPPED_SERVICE
    SKIPPEDSERVICE_Init();
#endif /* FEATURE_SKIPPED_SERVICE */
#endif

    if (ONSIM_IsOtherNetworkServicesSupported() == FALSE)
    {
#ifdef FEATURE_FFS
        /* Clear the Other Network Service Info which would have been initialised in ONSTORE_RunFlashMapper*/
        ENGAPIOnSimResetOtherNetworkServices();
#endif
    }
    else
    {
        /* Run Onsim_Init only for projects supporting Other Network Services */
        ONSIM_Init();
    }

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    SERVICEQUERY_Init();
#endif

#ifdef FEATURE_PLUGGABLE_DEVICE
    PLUGGABLEDEVICE_Init();
#endif

#ifdef FEATURE_CAM
    CAM_Init();
#endif

#ifdef FEATURE_IP_SUPPORT
    IP_Initialize();
#endif

#ifdef FEATURE_ADVANCE_SEARCH
    ADVANCE_SEARCH_Init();
#endif

#ifdef FEATURE_AUTO_FAVOURITES
    AUTOFAVOURITES_Init();
#endif

#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
    STATISTICS_ENGINE_Init();
#endif

#ifdef FEATURE_MEDIA_EXTENDER
    DLNA_Init();
#endif

#if (defined ALIGN_WITH_OVP)
    DeviceActivation_Init();
    CloudSync_Init();
#endif

#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
    MGWCLIENT_Init();
#endif

#ifdef FEATURE_RICH_METADATA
#ifdef ENABLE_EMD_SUPPORT
    DP_RMD_Init();
#else
    MDM_Init();
#endif  /* ENABLE_EMD_SUPPORT */
#endif /* FEATURE_RICH_METADATA */

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    WIFI_Init();
#endif

    PINMAN_Init();

#ifdef FEATURE_AMS
        AMSDATA_Init();
#endif /* FEATURE_AMS */

#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
    /*call init function for enhanced key functionality*/
    APPMGREvent_InitEnhancedKeyConfigMap();
#endif

    PARENTAL_Init();

#ifdef ENGINE_AIT_SUPPORT_ENABLED
    AITHANDLER_Init();
#endif

#ifdef FEATURE_CHINESE_INPUT_METHOD
    ENGAPIPinyinIMEInitPinyin();
#endif

#ifdef FEATURE_DATA_RETRIEVER
    /* Initializing Data Retriever module */
    DATARETRIEVER_Init();
#endif

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
    SWITCHBACK_Init();
#endif

#ifdef ENABLE_HTTP_SERVER
    HTTPSERVER_Client_Init();
#endif

#ifdef FEATURE_DUPM_SUPPORT
    UPM_Init();
#endif /* FEATURE_DUPM_SUPPORT */

#ifdef FEATURE_HEP_BILL_ON_VIEW
    BILLONVIEW_Init();
#endif

#ifdef ENABLE_UPNP_CLIENT
    UPNPCLIENT_Init();
#endif

#ifdef FEATURE_REMOTEDIAG_PANORAMA
    REMOTEDIAG_Init();
#endif /* FEATURE_REMOTEDIAG_PANORAMA */

#ifdef FEATURE_USB_MEDIAPLAYBACK_SUPPORT
    DeviceContentListing_Init();
#endif



#if (defined ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT && defined FEATURE_DISK_SPINDOWN)
        /* Create a client with Deviceman. This is used to mark the usage of HDD when we initiate the download so that
                HDD spin down is not done while IPC SW download.  */
    PMMMGW_Init();
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    HMC_NWMGR_Init();
#endif

#ifdef FEATURE_MHC_SUPPORT
     MHCCLIENT_Init();
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
 CASERVICEMAPPING_Init();
 #endif

#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
  OWR_Init();
#endif

#ifdef FEATURE_DAI_SDK
        DAI_SDK_API_RunLevelRequest (E_DAI_SDK_RUN_LEVEL_REQUEST_STATE_ACTIVE);
#endif /* FEATURE_DAI_SDK */

/* BEGIN_IRIS_CLIENT */
/* PURPOSE: To handle Init/Shutdown of IRIS-EVO_IMPL and IRIS-SDK Client */
#ifdef IRIS_CLIENT
    (void)IRIS_IMPL_API_InitSDK();
#endif
/* END_IRIS_CLIENT */

#if defined (FEATURE_PRE_INTEGRATED_OTT_APPS)
     PREINTOTTAPP_Init();
#endif

#ifdef FEATURE_TEVEL_SENSOR_SUPPORT
    DDADATA_Init();
#endif /* ENABLE_TEVEL_SENSOR */

    SCROLLING_FP_Init();

    COMMERCIAL_ICON_Init();

#ifdef FEATURE_HDMI_CEC_SUPPORT
    HDMI_CEC_Init();
#endif /* FEATURE_HDMI_CEC_SUPPORT */

#ifdef DROID_DEBUG
    ENGAPIDroidQTestInit();
#endif

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
    SUBSCRIBERMANAGEMENT_Init();
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */

    EPGE_EXIT_DBG((" APPINIT_Startup "));
}

/*
This function is used to read all scrolling FP properties from client.h and set in Casm
to be used by Graphics for FP animation
*/
static void SCROLLING_FP_Init(void)
{
    FP_ANIM_PROPS fp_anim_props = {0};
    if(ERROR != CLIENT_GetFPAnimProperties(&fp_anim_props))
    {
        APISetFPAnimProperties(&fp_anim_props);
    }
    return;
}

/*
    This function is used to initialize all the Uninitialized global variables
 */
static void
    APPINIT_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" APPINIT_InitGlobals "));

#ifdef FEATURE_BISS
    BISS_InitGlobals();
#endif /* FEATURE_BISS */

#ifdef FEATURE_BMAIL
    BMAIL_InitGlobals();
#endif /* FEATURE_BMAIL */

    DVBEIM_InitGlobals();

    DVBSIM_InitGlobals();

    EXTEVTSEARCH_InitGlobals();

#ifdef FEATURE_IP_SUPPORT
    IP_InitGlobals();
#endif /* FEATURE_IP_SUPPORT */

    FAVOURITES_InitGlobals();
#ifdef FEATURE_SKIPPED_SERVICE
    SKIPPEDSERVICE_InitGlobals();
#endif /* FEATURE_SKIPPED_SERVICE */
    ONSIM_InitGlobals();

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    SERVICEQUERY_InitGlobals();
#endif

#ifdef FEATURE_HOUSEKEEPING
    HOUSEKEEPING_InitGlobals();
#endif

#ifdef FEATURE_XTV_TWO_STEP_INIT
    XTVAPPINIT_InitGlobals();
#endif/*FEATURE_XTV_TWO_STEP_INIT*/

#ifdef FEATURE_GIRGIT_1_0
    RESPOOL_InitGlobals();
#endif

    XTVEIM_InitGlobals();
    XTVSIM_InitGlobals();

#ifdef FEATURE_PROMO_EX_SUPPORT
    PROMOSTORE_InitGlobals();
#endif

#ifdef FEATURE_MEDIA_EXTENDER
    DLNA_InitGlobals();
#endif

#ifdef FEATURE_GLOBAL_SEARCH
    GLOBALSEARCH_InitGlobals();
#endif

#ifdef FEATURE_RICH_METADATA
#ifdef ENABLE_EMD_SUPPORT
    DP_RMD_InitGlobals();
#else
    MDM_InitGlobals();
#endif  /* ENABLE_EMD_SUPPORT */
#endif /* FEATURE_RICH_METADATA */

    STORAGE_InitGlobal();

#if ((defined FEATURE_METADATA_IMAGE_CACHING) || (defined FEATURE_CHANNEL_LOGO))
    IMAGECACHING_InitGlobals();
#endif /*(defined FEATURE_METADATA_IMAGE_CACHING) || (defined FEATURE_CHANNEL_LOGO)*/

#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
    XTVDEVICEVALIDATION_InitGlobals();
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */

    CONTEXT_InitGlobals();

#ifdef FEATURE_GPRS_PROXIMITY
    GPRS_InitGlobals();
#endif

#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
        TPSVCACQ_InitGlobals();
#endif

#ifdef FEATURE_SECTION_FILTER_SUPPORT
    SECTIONFILTER_InitGlobals();
#endif

#ifdef FEATURE_TIME_BASED_BLOCK
    TIMEBASEDBLOCK_InitGlobals();
#endif

    Purchase_InitGlobals();

#ifdef ENABLE_UPNP_CLIENT
    UPNPCLIENT_InitGlobals();
#endif

EPGE_EXIT_DBG((" APPINIT_InitGlobals "));
}

